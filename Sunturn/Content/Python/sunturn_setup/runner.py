# -*- coding: utf-8 -*-
"""The tick-driven state machine that runs the whole setup.

Phases (one or a few steps per editor tick, the editor stays responsive):

  wait_registry  wait until the asset registry finished its first scan
  scan           hash SourceAssets, compare with Saved/SunturnImportState.json
  import         a few import jobs per tick; asynchronous ones are polled
  discover       assemble manifest entries (fresh imports + verified old ones)
  manifest       write gen_manifest.json (meshes are usable even if later
                 phases crash the editor)
  materials      build enhancement materials, one per tick
  manifest2      write gen_manifest.json again, now with the enhancements
  save           save everything under /Game/Sunturn/Gen, state + details files
  finish         summary line, unregister the tick callback

Public: start(force=False), status(). Running again is always safe: unchanged
files are skipped, the manifest is rebuilt from what really exists.
"""
from __future__ import annotations

import time

import unreal

from . import config, discover, importer, manifest, materials, scan
from .fileio import write_json_atomic
from .log import LOG
from .ueutil import asset_exists, asset_registry


class _Progress(object):
    """Optional ScopedSlowTask around one tick's import work (never required)."""

    def __init__(self, work, desc):
        self.task = None
        try:
            self.task = unreal.ScopedSlowTask(work, desc)
        except Exception:
            self.task = None

    def __enter__(self):
        if self.task is not None:
            try:
                self.task.__enter__()
                if hasattr(self.task, "make_dialog_delayed"):
                    self.task.make_dialog_delayed(1.0, True)   # only shows if the tick is slow
            except Exception:
                self.task = None
        return self

    def frame(self, desc):
        if self.task is not None:
            try:
                self.task.enter_progress_frame(1.0, desc)
            except Exception:
                pass

    def cancelled(self):
        if self.task is None:
            return False
        try:
            return bool(self.task.should_cancel())
        except Exception:
            return False

    def __exit__(self, *exc):
        if self.task is not None:
            try:
                self.task.__exit__(None, None, None)
            except Exception:
                pass
        return False


class Runner(object):
    def __init__(self):
        self.handle = None
        self.phase = "idle"
        self.busy = False
        self.force = False
        self.tick_no = 0
        self.summary = ""
        self._reset()

    def _reset(self):
        self.paths = None
        self.files = []
        self.queue = []
        self.jobs_total = 0
        self.jobs_done = 0
        self.errors = []
        self.state = None
        self.prev = None
        self.fresh = {"mesh": {}, "audio": {}}
        self.failed = {"mesh": set(), "audio": set()}
        self.details = {"meshes": {}, "audio": {}}
        self.meshes = {}
        self.audio = {}
        self.enh = {}
        self.enh_todo = []
        self.engine_version = "unknown"
        self.fatal_count = 0
        self.wait_logged = False

    # ------------------------------------------------------------------ API
    def start(self, force=False):
        if self.handle is not None or self.phase not in ("idle", "done"):
            LOG.warn("setup already running (phase %s); not started again" % self.phase)
            return False
        self._reset()
        self.force = bool(force)
        self.paths = config.resolve_paths(LOG.warn)
        LOG.begin(self.paths.log_path)
        self.engine_version = manifest.engine_version_string()
        LOG.info("Sunturn setup %s starting (force=%s, engine %s)" % (
            config.PACKAGE_VERSION, self.force, self.engine_version))
        for key in ("project_dir", "source_dir", "manifest_path", "state_path", "log_path"):
            LOG.info("  %-13s %s" % (key, getattr(self.paths, key)))
        importer.reset_caches()
        self.phase = "wait_registry"
        try:
            self.handle = unreal.register_slate_post_tick_callback(self._tick)
        except Exception as exc:
            LOG.error("could not register tick callback: %s" % exc)
            self.phase = "done"
            return False
        return True

    def status(self):
        return {
            "phase": self.phase,
            "running": self.handle is not None,
            "force": self.force,
            "jobs_total": self.jobs_total,
            "jobs_done": self.jobs_done,
            "errors": list(self.errors),
            "summary": self.summary,
            "log": self.paths.log_path if self.paths else "",
        }

    # ----------------------------------------------------------------- tick
    def _tick(self, delta_seconds):
        # Imports can pump Slate and call us again from inside an import:
        # the busy flag makes that re-entrant call a no-op.
        if self.busy or self.handle is None:
            return
        self.busy = True
        self.tick_no += 1
        try:
            getattr(self, "_phase_" + self.phase)(delta_seconds)
        except Exception as exc:
            self.fatal_count += 1
            LOG.exception("setup phase %s crashed" % self.phase)
            self.errors.append("setup phase %s crashed: %s: %s" % (self.phase, type(exc).__name__, exc))
            if self.fatal_count > 3 or self.phase in ("manifest2", "save", "finish"):
                self.phase = "finish"
            elif self.phase in ("wait_registry", "scan", "import", "discover", "manifest"):
                self.queue = []
                self.phase = "discover" if self.prev is not None else "finish"
            else:
                self.phase = "manifest2"
        finally:
            self.busy = False

    # --------------------------------------------------------------- phases
    def _phase_wait_registry(self, dt):
        try:
            loading = bool(asset_registry().is_loading_assets())
        except Exception as exc:
            LOG.warn("is_loading_assets failed (%s); continuing" % exc)
            loading = False
        if loading:
            if not self.wait_logged:
                LOG.info("waiting for the asset registry to finish loading...")
                self.wait_logged = True
            return
        self.phase = "scan"

    def _phase_scan(self, dt):
        p = self.paths
        self.state = scan.load_state(p.state_path, LOG)
        self.prev = manifest.load_previous(p.manifest_path, LOG)
        files, errs = scan.scan_sources(p, LOG)
        self.errors.extend(errs)
        self.files = files
        todo = scan.plan_imports(files, self.state, self.prev, self.force, asset_exists)
        n_mesh = sum(1 for f in files if f.kind == "mesh")
        LOG.info("found %d meshes and %d sounds in %s; %d to import" % (
            n_mesh, len(files) - n_mesh, p.source_dir, len(todo)))
        for f in todo:
            prev_path = ""
            if f.kind == "audio":
                rec = self.state["files"].get(f.rel) or {}
                prev_path = rec.get("path") or (self.prev["audio"].get(f.id) or {}).get("path") or ""
            self.queue.append(importer.make_job(f, prev_path))
        self.jobs_total = len(self.queue)
        if not self.queue:
            LOG.info("nothing to import: everything is up to date")
        self.phase = "import"

    def _phase_import(self, dt):
        if not self.queue:
            self.phase = "discover"
            return
        started = 0
        t0 = time.monotonic()
        desc = "Sunturn setup: importing %d/%d" % (self.jobs_done + 1, self.jobs_total)
        with _Progress(config.IMPORTS_PER_TICK + 1, desc) as progress:
            while self.queue:
                if progress.cancelled():
                    self._cancel_remaining()
                    break
                job = self.queue[0]
                if job.phase == "wait":
                    if getattr(job, "stepped_tick", -1) == self.tick_no:
                        break                  # already polled this tick: wait for the next
                    job.stepped_tick = self.tick_no
                    job.step(dt)
                else:
                    if job.phase == "prepare":
                        if started >= config.IMPORTS_PER_TICK or time.monotonic() - t0 > config.TICK_TIME_BUDGET_S:
                            break
                        started += 1
                        progress.frame("%s %s" % (job.kind, job.src.id))
                    job.stepped_tick = self.tick_no
                    job.step(0.0)
                if job.done:
                    self.queue.pop(0)
                    self._job_finished(job)
        if not self.queue:
            self.phase = "discover"

    def _cancel_remaining(self):
        LOG.warn("import cancelled by the user; %d files left for the next run" % len(self.queue))
        for job in self.queue:
            self.failed[job.kind].add(job.src.id)
        self.errors.append("import cancelled by the user (%d files not imported)" % len(self.queue))
        self.queue = []

    def _job_finished(self, job):
        self.jobs_done += 1
        src = job.src
        if job.phase == "done" and job.entry:
            self.fresh[src.kind][src.id] = job.entry
            self.state["files"][src.rel] = {"sha1": src.sha1, "kind": src.kind, "id": src.id,
                                           "path": job.entry["path"]}
            bucket = "meshes" if src.kind == "mesh" else "audio"
            d = dict(job.details or {})
            d["source"] = src.rel
            self.details[bucket][src.id] = d
        else:
            self.failed[src.kind].add(src.id)
            self.state["files"].pop(src.rel, None)
            self.errors.append(job.error or "%s %s: import failed" % (src.kind, src.id))
            LOG.error(self.errors[-1])
        scan.save_state(self.paths.state_path, self.state, LOG)
        if self.jobs_done % config.PROGRESS_EVERY == 0 or self.jobs_done == self.jobs_total:
            LOG.info("import progress: %d/%d" % (self.jobs_done, self.jobs_total))

    def _phase_discover(self, dt):
        prev = self.prev or {"meshes": {}, "audio": {}, "enhancements": {}}
        present = {"mesh": set(), "audio": set()}
        meshes, audio = {}, {}
        for f in self.files:
            present[f.kind].add(f.id)
            target = meshes if f.kind == "mesh" else audio
            if f.id in self.fresh[f.kind]:
                target[f.id] = self.fresh[f.kind][f.id]
            elif f.id in self.failed[f.kind]:
                continue                      # error already recorded; shell shows a placeholder
            else:
                old = (prev["meshes"] if f.kind == "mesh" else prev["audio"]).get(f.id)
                if isinstance(old, dict) and old.get("path"):
                    target[f.id] = old
        for kind, old in (("mesh", prev["meshes"]), ("audio", prev["audio"])):
            gone = sorted(set(old) - present[kind])
            if gone:
                LOG.info("%d %s entries dropped (source file removed): %s" % (
                    len(gone), kind, ", ".join(gone[:10]) + (" ..." if len(gone) > 10 else "")))
        self.meshes, self.audio = meshes, audio
        self.phase = "manifest"

    def _write_manifest(self, enhancements):
        m = manifest.build(self.meshes, self.audio, enhancements, self.errors, self.engine_version)
        manifest.write(self.paths.manifest_path, m, LOG)

    def _phase_manifest(self, dt):
        # Enhancements from the previous run are kept until rebuilt below.
        prev_enh = dict((self.prev or {}).get("enhancements") or {})
        self._write_manifest(prev_enh)
        self.enh_todo = list(materials.REGISTRY)
        self.enh = {}
        self.phase = "materials"

    def _phase_materials(self, dt):
        if not self.enh_todo:
            self.phase = "manifest2"
            return
        enh = self.enh_todo.pop(0)
        prev_entry = ((self.prev or {}).get("enhancements") or {}).get(enh.name)
        entry, err = materials.build_one(enh, self.state["materials"], prev_entry, self.force)
        self.enh[enh.name] = entry
        if err:
            self.errors.append(err)

    def _phase_manifest2(self, dt):
        for enh in materials.REGISTRY:          # a crash mid-way leaves some unreported
            self.enh.setdefault(enh.name, {"ok": False, "path": "", "note": "not built (setup stopped early)"})
        self._write_manifest(self.enh)
        self.phase = "save"

    def _phase_save(self, dt):
        saved = False
        try:
            saved = bool(unreal.EditorAssetLibrary.save_directory(config.GEN_ROOT, True, True))
        except Exception as exc:
            LOG.warn("save_directory(%s) failed: %s" % (config.GEN_ROOT, exc))
        if not saved:
            try:
                saved = bool(unreal.EditorLoadingAndSavingUtils.save_dirty_packages(False, True))
            except Exception as exc:
                LOG.warn("save_dirty_packages failed: %s" % exc)
        LOG.info("assets saved" if saved else "saving reported no success (check the Content Browser)")
        if self.state is not None:
            scan.save_state(self.paths.state_path, self.state, LOG)
        err = write_json_atomic(self.paths.details_path, {
            "version": 1, "engine_version": self.engine_version,
            "meshes": self.details["meshes"], "audio": self.details["audio"]})
        if err:
            LOG.warn("details file not written: %s" % err)
        self.phase = "finish"

    def _phase_finish(self, dt):
        self.summary = "Sunturn setup finished: %d meshes, %d sounds, %d errors" % (
            len(self.meshes), len(self.audio), len(self.errors))
        if self.errors:
            LOG.warn(self.summary + " (see %s)" % (self.paths.log_path if self.paths else "the log"))
        else:
            LOG.info(self.summary)
        self._stop()

    def _phase_done(self, dt):
        self._stop()

    def _phase_idle(self, dt):
        self._stop()

    def _stop(self):
        self.phase = "done"
        handle, self.handle = self.handle, None
        if handle is not None:
            try:
                unreal.unregister_slate_post_tick_callback(handle)
            except Exception as exc:
                LOG.warn("could not unregister tick callback: %s" % exc)


RUNNER = Runner()


def start(force=False):
    """Start the setup (returns at once; work happens on editor ticks)."""
    return RUNNER.start(force)


def status():
    return RUNNER.status()
