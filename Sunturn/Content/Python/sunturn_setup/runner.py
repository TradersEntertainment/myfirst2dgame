# -*- coding: utf-8 -*-
"""The tick-driven state machine that runs the whole setup.

Phases (one or a few steps per editor tick, the editor stays responsive):

  wait_registry  wait until the asset registry finished its first scan
  scan           hash SourceAssets, compare with Saved/SunturnImportState.json
  import         a few import jobs per tick; asynchronous ones are polled.
                 Order: meshes, then the sounds probe.json plays, then the rest.
                 gen_manifest.json is also written during this phase (after the
                 meshes, after the probe sounds, every N sounds), so the game
                 can be tried early; a progress line appears every few seconds.
  discover       assemble manifest entries (fresh imports + verified old ones)
  manifest       write gen_manifest.json (meshes are usable even if later
                 phases crash the editor)
  materials      build enhancement materials, one per tick
  manifest2      write gen_manifest.json again, now with the enhancements
  save           save everything under /Game/Sunturn/Gen, state + details files
  finish         summary line, unregister the tick callback

Public: start(force=False), run_blocking(force=False), status(). Running again is
always safe: unchanged files are skipped, the manifest is rebuilt from what really exists.

run_blocking (stage 2 of the play line, after PC round O): the same phases, driven
start to end in ONE call by a loop instead of the editor's tick, for the command-line
commandlet (UnrealEditor-Cmd.exe <project> -run=pythonscript -script="..."), which
never ticks. Asynchronous strategies need ticks, so a blocking run skips them (the
synchronous AssetTools strategies come first anyway). It ends with one fixed line:

    SunturnSetup: blocking run done, N imported, M failed
"""
from __future__ import annotations

import time

import unreal

from . import config, discover, importer, manifest, materials, scan
from .fileio import write_json_atomic
from .log import LOG
from .ueutil import asset_exists, asset_registry

# Wall clock used for the tick time budget and the progress lines (the tests
# replace it with a fake clock).
_now = time.monotonic
# Pause between two polls of a waiting import in a blocking run (the tests replace it).
_sleep = time.sleep


class _Progress(object):
    """Optional ScopedSlowTask around one tick's import work (never required).

    No progress WINDOW is opened (no make_dialog): the first launch must stay
    calm, and the Output Log gets a progress line every few seconds instead.
    Without a window there is no Cancel button, so cancelled() is normally False.
    """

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
        self.blocking = False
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
        self.fresh = {"mesh": {}, "audio": {}, "body": {}}      # imported in this run (body: body stage 2)
        self.carried = {"mesh": {}, "audio": {}, "body": {}}    # up to date, entry from manifest or state
        self.failed = {"mesh": set(), "audio": set(), "body": set()}
        self.kept = set()                           # failed ids whose previous asset was kept
        self.first_sounds = []                      # sound ids probe.json plays (imported early)
        self.rest_audio_done = 0
        self.last_progress = 0.0                    # wall clock of the last import log line
        self.started_at = _now()                    # wall clock of start() (for the summary line)
        self.details = {"meshes": {}, "audio": {}, "skeletal": {}}
        self.meshes = {}
        self.audio = {}
        self.bodies = {}                            # body stage 2: gen_manifest.json "skeletal"
        self.enh = {}
        self.enh_todo = []
        self.engine_version = "unknown"
        self.fatal_count = 0
        self.wait_logged = False

    # ------------------------------------------------------------------ API
    def start(self, force=False):
        if not self._begin(force, blocking=False):
            return False
        try:
            self.handle = unreal.register_slate_post_tick_callback(self._tick)
        except Exception as exc:
            LOG.error("could not register tick callback: %s" % exc)
            self.phase = "done"
            return False
        return True

    def run_blocking(self, force=False):
        """The whole setup in one call, no tick callback (the commandlet path).

        Returns the number of failed imports plus setup errors (0 = clean), or -1 if it
        did not start. The last log line is always
        "SunturnSetup: blocking run done, N imported, M failed"."""
        if not self._begin(force, blocking=True):
            LOG.info("SunturnSetup: blocking run done, 0 imported, 0 failed (not started)")
            return -1
        LOG.info("blocking run: no editor tick; every phase runs in this call (asynchronous imports skipped)")
        try:
            reg = asset_registry()
            if bool(reg.is_loading_assets()):
                LOG.info("waiting for the asset registry (wait_for_completion)...")
                reg.wait_for_completion()
        except Exception as exc:
            LOG.warn("asset registry wait failed (%s); continuing" % exc)
        steps = 0
        while self.phase != "done" and steps < config.BLOCKING_MAX_STEPS:
            steps += 1
            waiting = bool(self.queue) and self.phase == "import" and self.queue[0].phase == "wait"
            if waiting:
                _sleep(config.BLOCKING_POLL_S)
            self._tick(config.BLOCKING_POLL_S)
        if self.phase != "done":
            self.errors.append("blocking run stopped after %d steps in phase %s" % (steps, self.phase))
            LOG.error(self.errors[-1])
            self.queue = []
            self.phase = "finish"
            self._tick(0.0)
        imported = sum(len(v) for v in self.fresh.values())
        failed = sum(len(v) for v in self.failed.values())
        self.blocking = False
        line = "SunturnSetup: blocking run done, %d imported, %d failed" % (imported, failed)
        if failed or self.errors:
            LOG.warn(line + " (%d setup errors)" % len(self.errors))
        else:
            LOG.info(line)
        return failed + len(self.errors)

    def _begin(self, force, blocking):
        if self.handle is not None or self.blocking or self.phase not in ("idle", "done"):
            LOG.warn("setup already running (phase %s); not started again" % self.phase)
            return False
        if not _running_in_editor():
            # A -game / standalone process: AssetTools & co. do not work there and
            # a run would overwrite a good manifest with an empty one.
            LOG.warn("not the editor (-game / standalone): setup not started")
            return False
        self._reset()                               # also sets started_at
        self.force = bool(force)
        self.paths = config.resolve_paths(LOG.warn)
        LOG.begin(self.paths.log_path)
        self.engine_version = manifest.engine_version_string()
        LOG.info("Sunturn setup %s starting (force=%s, engine %s)" % (
            config.PACKAGE_VERSION, self.force, self.engine_version))
        for key in ("project_dir", "source_dir", "manifest_path", "state_path", "log_path"):
            LOG.info("  %-13s %s" % (key, getattr(self.paths, key)))
        importer.reset_caches()
        self.blocking = bool(blocking)
        self.phase = "wait_registry"
        return True

    def status(self):
        return {
            "phase": self.phase,
            "running": self.handle is not None or self.blocking,
            "blocking": self.blocking,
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
        if self.busy or (self.handle is None and not self.blocking):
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
        if loading and self.blocking:
            LOG.warn("asset registry still loading after wait_for_completion; continuing (blocking run)")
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
        todo = scan.plan_imports(files, self.state, self.force, asset_exists)
        # Files that are up to date keep their entry: from the previous manifest when
        # it agrees with the state record, else rebuilt from the state record (the
        # manifest may be missing them after an interrupted first run).
        queued = set(f.rel for f in todo)
        for f in files:
            if f.rel in queued:
                continue
            entry = self._entry_from_record(f)
            if entry is None:
                f.reason = "asset could not be described"
                todo.append(f)
            else:
                self.carried[f.kind][f.id] = entry
        self.first_sounds = scan.priority_sound_ids(p, LOG)
        todo = scan.order_jobs(todo, self.first_sounds)
        n_mesh = sum(1 for f in files if f.kind == "mesh")
        n_body = sum(1 for f in files if f.kind == "body")
        LOG.info("found %d meshes and %d sounds in %s; %d to import" % (
            n_mesh, len(files) - n_mesh - n_body, p.source_dir, len(todo)))
        for f in files:
            if f.kind == "body":
                LOG.info("body %s: routes %s (tried in this order)%s" % (
                    f.id, ", ".join("%s (%s)" % (r, path.replace("\\", "/").rsplit("/", 1)[-1]) for r, path in f.routes),
                    "" if f in todo else "; up to date"))
        if self.first_sounds and todo:
            LOG.info("import order: meshes, then the probe sounds (%s), then the other sounds"
                     % ", ".join(self.first_sounds))
        for f in todo:
            prev_path = ""
            if f.kind == "audio":
                rec = self.state["files"].get(f.rel) or {}
                prev_path = rec.get("path") or (self.prev["audio"].get(f.id) or {}).get("path") or ""
            job = importer.make_job(f, prev_path)
            job.blocking = self.blocking            # a blocking run skips the asynchronous strategy
            self.queue.append(job)
        self.jobs_total = len(self.queue)
        if not self.queue:
            LOG.info("nothing to import: everything is up to date")
        self.last_progress = _now()
        self.phase = "import"

    @staticmethod
    def _section(kind):
        """The manifest section of a source kind."""
        return {"mesh": "meshes", "audio": "audio", "body": "skeletal"}[kind]

    def _describe_body(self, f, path, route):
        from . import bodies
        if not path:
            return None
        entry, _details, err = bodies.describe_skeletal(path, route)
        if err:
            LOG.warn("body %s: %s; importing it again" % (f.id, err))
            return None
        return entry

    def _entry_from_record(self, f):
        """Manifest entry for an up-to-date file, or None if it cannot be described."""
        rec = self.state["files"].get(f.rel) or {}
        path = rec.get("path") or ""
        old = ((self.prev or {}).get(self._section(f.kind)) or {}).get(f.id)
        if isinstance(old, dict) and old.get("path") == path and path:
            return old
        if f.kind == "audio":
            return {"path": path} if path else None
        if f.kind == "body":
            return self._describe_body(f, path, rec.get("route") or "")
        entry, _details, err = discover.describe_mesh(path)
        if err:
            LOG.warn("mesh %s: %s; importing it again" % (f.id, err))
            return None
        LOG.info("mesh %s: manifest entry rebuilt from the import state (%s)" % (f.id, path))
        return entry

    def _phase_import(self, dt):
        if not self.queue:
            self.phase = "discover"
            return
        started = 0
        t0 = _now()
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
                        # At least one new job per tick, then stop at the job or time budget.
                        if started >= 1 and (started >= config.IMPORTS_PER_TICK
                                             or _now() - t0 > config.TICK_TIME_BUDGET_S):
                            break
                        started += 1
                        job.started_at = _now()        # wall clock, for the heartbeat line
                        progress.frame("%s %s" % (job.kind, job.src.id))
                    job.stepped_tick = self.tick_no
                    job.step(0.0)
                if job.done:
                    self.queue.pop(0)
                    self._job_finished(job)
        if not self.queue:
            self.phase = "discover"
            return
        # Heartbeat: only when the import log has been silent for PROGRESS_INTERVAL_S
        # (every finished file logs a line and resets last_progress). The time shown
        # is wall clock since the job started - the real 2026-11-27 log showed
        # "(soundfactory, 0 s)" from the editor-tick sum, which read as "stuck".
        now = _now()
        if now - self.last_progress >= config.PROGRESS_INTERVAL_S:
            head = self.queue[0]
            what = head.strategy if head.phase in ("start", "wait") and head.strategy else head.phase
            running = max(0.0, now - getattr(head, "started_at", now))
            LOG.info("import progress: %d/%d done; still working on %s %s (%s, %.0f s)" % (
                self.jobs_done, self.jobs_total, head.kind, head.src.id, what, running))
            self.last_progress = now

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
            if src.kind == "body":
                self.state["files"][src.rel]["route"] = job.entry.get("route", "")
            bucket = self._section(src.kind)
            d = dict(job.details or {})
            d["source"] = src.rel
            self.details[bucket][src.id] = d
        else:
            # The state record is kept: next run, plan_imports retries the file
            # anyway when the record's asset is gone or the bytes changed.
            self.failed[src.kind].add(src.id)
            self.errors.append(job.error or "%s %s: import failed" % (src.kind, src.id))
            LOG.error(self.errors[-1])
        scan.save_state(self.paths.state_path, self.state, LOG)
        if self.jobs_done % config.PROGRESS_EVERY == 0 or self.jobs_done == self.jobs_total:
            LOG.info("import progress: %d/%d" % (self.jobs_done, self.jobs_total))
        # The job just logged its own result line: the log is not silent.
        self.last_progress = _now()
        self._maybe_write_partial_manifest(job)

    def _group(self, job):
        """0 = mesh (or body), 1 = a sound probe.json plays, 2 = any other sound."""
        if job.kind in ("mesh", "body"):
            return 0
        return 1 if job.src.id in self.first_sounds else 2

    def _maybe_write_partial_manifest(self, job):
        """Write gen_manifest.json while importing, so the game can be tried early."""
        if not self.queue:
            return                            # the discover phase writes the full one next
        group = self._group(job)
        if group == 2:
            self.rest_audio_done += 1
        due = self._group(self.queue[0]) != group or (
            group == 2 and self.rest_audio_done % config.MANIFEST_EVERY_AUDIO == 0)
        if not due:
            return
        meshes, audio, bodies = self._assemble(final=False)
        m = manifest.build(meshes, audio, dict((self.prev or {}).get("enhancements") or {}),
                           self.errors, self.engine_version, bodies)
        # One log line (the real log had two per intermediate manifest).
        manifest.write(self.paths.manifest_path, m, LOG,
                       note="intermediate, %d/%d imports done; in Play press F5 to load what is ready"
                       % (self.jobs_done, self.jobs_total))

    def _kept_entry(self, f):
        """For a failed import: the previous entry, if its asset still exists."""
        prev = self.prev or {}
        old = (prev.get(self._section(f.kind)) or {}).get(f.id)
        if isinstance(old, dict) and old.get("path") and asset_exists(old["path"]):
            return old
        rec = (self.state or {}).get("files", {}).get(f.rel) or {}
        path = rec.get("path") or ""
        if not path or not asset_exists(path):
            return None
        if f.kind == "audio":
            return {"path": path}
        if f.kind == "body":
            return self._describe_body(f, path, rec.get("route") or "")
        entry, _details, err = discover.describe_mesh(path)
        return None if err else entry

    def _assemble(self, final):
        """Manifest entries for every source file that has a usable asset."""
        prev = self.prev or {}
        meshes, audio, bodies = {}, {}, {}
        for f in self.files:
            target = {"mesh": meshes, "audio": audio, "body": bodies}[f.kind]
            if f.id in self.fresh[f.kind]:
                target[f.id] = self.fresh[f.kind][f.id]
            elif f.id in self.carried[f.kind]:
                target[f.id] = self.carried[f.kind][f.id]
            elif f.id in self.failed[f.kind]:
                # Keep a previous asset that still works (e.g. a failed re-import
                # that could not remove it); otherwise the shell shows a placeholder.
                if not final:
                    continue
                entry = self._kept_entry(f)
                if entry is not None:
                    target[f.id] = entry
                    if f.id not in self.kept:
                        self.kept.add(f.id)
                        LOG.warn("%s %s: import failed, kept the previous asset %s" % (f.kind, f.id, entry["path"]))
            elif not final:
                # Still queued: the previous manifest entry (if any) is still the best answer.
                old = (prev.get(self._section(f.kind)) or {}).get(f.id)
                if isinstance(old, dict) and old.get("path"):
                    target[f.id] = old
        return meshes, audio, bodies

    def _phase_discover(self, dt):
        prev = self.prev or {"meshes": {}, "audio": {}, "enhancements": {}, "skeletal": {}}
        present = {"mesh": set(), "audio": set(), "body": set()}
        for f in self.files:
            present[f.kind].add(f.id)
        meshes, audio, bodies = self._assemble(final=True)
        self._allow_instancing(meshes)
        for kind, old in (("mesh", prev["meshes"]), ("audio", prev["audio"]), ("body", prev.get("skeletal") or {})):
            gone = sorted(set(old) - present[kind])
            if gone:
                LOG.info("%d %s entries dropped (source file removed): %s" % (
                    len(gone), kind, ", ".join(gone[:10]) + (" ..." if len(gone) > 10 else "")))
        self.meshes, self.audio, self.bodies = meshes, audio, bodies
        self.phase = "manifest"

    def _allow_instancing(self, meshes):
        """Instanced-mesh usage on the material instances of every mesh in the manifest.

        Meshes imported by an older setup (skipped as up to date) need it too. A mesh whose
        instances all have it is marked in its import-state record ("instancing_done" = the
        mesh path), so later editor starts skip it instead of loading every mesh. The mark goes
        away with the record when the file is imported again; a missing, unreadable or older
        state file simply has no marks, and every mesh is checked once more."""
        records = {}
        for f in self.files:
            if f.kind == "mesh":
                rec = (self.state or {}).get("files", {}).get(f.rel)
                if isinstance(rec, dict):
                    records[f.id] = rec
        checked = skipped = changed = incomplete = 0
        for mid, entry in sorted(meshes.items()):
            path = entry.get("path") if isinstance(entry, dict) else None
            if not path:
                continue
            rec = records.get(mid)
            if rec is not None and rec.get("instancing_done") == path and rec.get("path") == path:
                skipped += 1
                continue
            n_changed, complete = importer.instancing_pass(path)
            checked += 1
            changed += n_changed
            if not complete:
                incomplete += 1
            if rec is not None and rec.get("path") == path:
                if complete:
                    rec["instancing_done"] = path
                else:
                    rec.pop("instancing_done", None)
        LOG.info("instancing: %d meshes checked, %d skipped (marked), %d material instances changed, %d incomplete"
                 % (checked, skipped, changed, incomplete))

    def _write_manifest(self, enhancements):
        m = manifest.build(self.meshes, self.audio, enhancements, self.errors, self.engine_version, self.bodies)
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
            "meshes": self.details["meshes"], "audio": self.details["audio"], "skeletal": self.details["skeletal"]})
        if err:
            LOG.warn("details file not written: %s" % err)
        self.phase = "finish"

    def _phase_finish(self, dt):
        if self.jobs_total:
            LOG.info(u"Oyun Play (PIE) içinde açıksa F5'e basın ya da Stop ve tekrar Play: yeni varlıklar yüklenir."
                     u" / If the game is running in Play (PIE), press F5 or Stop and Play again to load the new assets.")
        # Keep the start of this line unchanged: docs/KURULUM.md and the shell's
        # "assets missing" hint tell the owner to look for "Sunturn setup finished".
        self.summary = "Sunturn setup finished: %d meshes, %d sounds, %d errors%s (%.0f s)" % (
            len(self.meshes), len(self.audio), len(self.errors),
            (", %d skeletal (%s)" % (len(self.bodies), ", ".join(sorted(self.bodies)))) if self.bodies else "",
            max(0.0, _now() - self.started_at))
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


def _running_in_editor():
    """unreal.is_editor() (VERIFIED). If the call itself fails, assume the editor:
    this package is only ever started from the editor's Python."""
    try:
        return bool(unreal.is_editor())
    except Exception as exc:
        LOG.warn("unreal.is_editor() failed (%s); assuming the editor" % exc)
        return True


RUNNER = Runner()


def start(force=False):
    """Start the setup (returns at once; work happens on editor ticks)."""
    return RUNNER.start(force)


def run_blocking(force=False):
    """The whole setup in one call (the commandlet path, no editor tick)."""
    return RUNNER.run_blocking(force)


def status():
    return RUNNER.status()
