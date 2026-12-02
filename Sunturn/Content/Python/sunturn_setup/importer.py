# -*- coding: utf-8 -*-
"""Import ONE mesh or ONE sound, across several editor ticks.

How an import job works (all waiting happens across ticks, never in a loop):

  prepare  -> clear the destination so we can recognise what the import creates
  start    -> run the current strategy (one engine call; it may finish at once
              or keep working in the background)
  wait     -> every tick: ask the asset registry what is in the destination.
              Done when a StaticMesh / SoundWave is there and the folder content
              stayed the same for a couple of polls. Timed out -> next strategy.
  done / failed

Mesh strategies, tried in order (config.MESH_STRATEGIES):
  assettools_default   AssetImportTask through AssetTools, project default
                       Interchange glTF stack (Epic's stock glTF materials)
  assettools_override  same, with our own InterchangeGenericAssetsPipeline
                       (no collision, no Nanite, keep normals, ignore vertex colour)
  interchange_async    InterchangeManager.scripted_import_asset_async with the
                       same pipeline; completion detected by polling

Body strategies (body stage 2, BodyJob): one per file of the figure, named after its route, in the order of
config.BODY_ROUTES (fbx, glb); each an AssetImportTask with the project's default Interchange stack; done when a
SkeletalMesh is in the folder (bodies.py describes it and logs the route and the bone count).

Sound strategies (config.AUDIO_STRATEGIES):
  soundfactory         AssetImportTask + SoundFactory (classic WAV importer);
                       skipped for .ogg if the factory does not list "ogg"
  assettools_default   AssetImportTask without factory (engine picks importer)
A sound is found through the path the import task reports (checked with
does_asset_exist), else in the audio folder listing without a forced rescan;
only a sound that stays invisible gets an occasional rescan (config).

Every task is "automated" (no dialogs). If that flag cannot be set we refuse to
import rather than risk a modal dialog.
"""
from __future__ import annotations

import os

import unreal

from . import config
from .discover import (MESH_CLASS, SOUND_CLASS, classes_summary, describe_mesh,
                       list_audio_folder, list_folder, pick_sound, pick_static_mesh)
from .log import LOG
from .ueutil import asset_exists, enum_value, getp, load, setp, setp_checked, to_str


class ImportRefused(Exception):
    """A strategy decided not to run (e.g. format not supported)."""


# ---------------------------------------------------------------------------
# Building blocks
# ---------------------------------------------------------------------------

def make_task(filename, dest, factory=None, options=None):
    """An automated AssetImportTask (facts §6.3, all properties VERIFIED)."""
    task = unreal.AssetImportTask()
    if not setp(task, "filename", filename) or not setp(task, "destination_path", dest):
        raise RuntimeError("could not set filename/destination_path on AssetImportTask")
    if not setp_checked(task, "automated", True):
        raise ImportRefused("AssetImportTask.automated could not be set; refusing (a dialog could open)")
    setp(task, "replace_existing", True)
    setp(task, "replace_existing_settings", True)
    setp(task, "save", True)
    setp(task, "async_", False)              # Python name has a trailing underscore
    if factory is not None and not setp(task, "factory", factory):
        raise RuntimeError("could not set AssetImportTask.factory")
    if options is not None and not setp(task, "options", options):
        raise RuntimeError("could not set AssetImportTask.options")
    return task


def run_task(task):
    """AssetTools.import_asset_tasks([task]) and the reported object paths."""
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    tools.import_asset_tasks([task])
    paths = getp(task, "imported_object_paths", default=None, quiet=True) or []
    return [to_str(p) for p in paths]


def make_generic_pipeline():
    """Our Interchange pipeline with the import settings we want (facts §6.2).

    Every setting is optional: a property missing in this engine version only
    produces a warning in the log.
    """
    p = unreal.InterchangeGenericAssetsPipeline()
    setp(p, "use_source_name_for_asset", True)
    setp(p, "asset_type_sub_folders", False, quiet=True)     # late addition
    setp(p, "import_offset_uniform_scale", 1.0, quiet=True)
    cm = getp(p, "common_meshes_properties", default=None)
    if cm is not None:
        v = enum_value("InterchangeForceMeshType", "IFMT_STATIC_MESH")
        if v is not None:
            setp(cm, "force_all_mesh_as_type", v)
        v = enum_value("InterchangeVertexColorImportOption", "IVCIO_IGNORE")
        if v is not None:
            setp(cm, "vertex_color_import_option", v)     # never tint by vertex colour
        setp(cm, "recompute_normals", False)               # keep the exported normals
        setp(cm, "import_lods", False)
    mp = getp(p, "mesh_pipeline", default=None)
    if mp is not None:
        setp(mp, "import_static_meshes", True)
        setp(mp, "combine_static_meshes", False, quiet=True)   # deprecated in 5.8
        setp(mp, "build_nanite", False)
        if not setp(mp, "collision", False, quiet=True):
            setp(mp, "import_collision", False)
        setp(mp, "generate_lightmap_u_vs", False)
    mat = getp(p, "material_pipeline", default=None)
    if mat is not None:
        setp(mat, "import_materials", True)
        v = enum_value("InterchangeMaterialImportOption", "IMPORT_AS_MATERIAL_INSTANCES")
        if v is not None:
            setp(mat, "material_import", v)
        v = enum_value("InterchangeMaterialSearchLocation", "LOCAL")
        if v is not None:
            setp(mat, "search_location", v)
        tex = getp(mat, "texture_pipeline", default=None, quiet=True)
        if tex is not None:
            setp(tex, "import_textures", True)
    return p


def clear_folder(dest):
    """Delete everything in one of OUR mesh folders. Returns True if now empty."""
    before = list_folder(dest)
    if not before:
        return True
    try:
        ok = unreal.EditorAssetLibrary.delete_directory(dest)
    except Exception as exc:
        LOG.warn("delete_directory(%s) failed: %s" % (dest, exc))
        ok = False
    after = list_folder(dest)
    if after:
        LOG.warn("%s still holds %s after delete (delete returned %r)" % (dest, classes_summary(after), ok))
        return False
    LOG.info("cleared %s (%s)" % (dest, classes_summary(before)))
    return True


# EMaterialUsage::MATUSAGE_InstancedStaticMeshes = 7 (Engine/Public/Materials/MaterialInterface.h, UE 5.8).
ISM_USAGE_BIT = 1 << 7


def allow_instancing(object_path):
    """Let every imported material instance of this mesh draw on instanced static meshes.

    Returns how many material instances were changed (see instancing_pass)."""
    return instancing_pass(object_path)[0]


def instancing_pass(object_path):
    """Let every imported material instance of this mesh draw on instanced static meshes.

    The glTF import makes MaterialInstanceConstants in OUR folder whose parent is engine plugin
    content (/InterchangeAssets/gltf/...) without the "instanced static meshes" usage. The game
    then draws the Default Material on the shell's instanced scenery. Since UE 5.x a material
    instance can override usage flags itself (MaterialInstanceBasePropertyOverrides:
    bOverride_UsageFlags / UsageFlags, Python names override_usage_flags / usage_flags), which
    gives it its own shaders. Only /Game/ instances are touched. Idempotent.

    Returns (changed, complete): how many materials were changed (and saved), and whether every
    /Game/ material instance of the mesh now has the usage (False when the mesh did not load, this
    engine's Python has no MaterialInstanceConstant, or one material failed). The runner remembers
    complete meshes in the import state so later editor starts do not load them again."""
    mesh = load(object_path)
    mic_class = getattr(unreal, "MaterialInstanceConstant", None)
    if mesh is None or mic_class is None:
        return 0, False
    changed = 0
    failed = 0
    for slot in getp(mesh, "static_materials", default=None, quiet=True) or []:
        mi = getp(slot, "material_interface", default=None, quiet=True)
        if mi is None or not isinstance(mi, mic_class):
            continue
        path = mi.get_path_name()
        if not path.startswith("/Game/"):
            continue
        original = None
        try:
            bpo = mi.get_editor_property("base_property_overrides")
            mask = int(bpo.get_editor_property("override_usage_flags"))
            flags = int(bpo.get_editor_property("usage_flags"))
            if (mask & ISM_USAGE_BIT) and (flags & ISM_USAGE_BIT):
                continue
            original = mi.get_editor_property("base_property_overrides")     # a copy, for the undo below
            bpo.set_editor_property("override_usage_flags", mask | ISM_USAGE_BIT)
            bpo.set_editor_property("usage_flags", flags | ISM_USAGE_BIT)
            mi.set_editor_property("base_property_overrides", bpo)
            unreal.MaterialEditingLibrary.update_material_instance(mi)
            unreal.EditorAssetLibrary.save_loaded_asset(mi, False)
            changed += 1
            LOG.info("instanced-mesh usage set on %s" % path)
        except Exception as exc:
            failed += 1
            LOG.warn("could not set the instanced-mesh usage on %s: %s" % (path, exc))
            # Put the old flags back, so the instance does not look done (and get saved that way
            # by the save phase) when the update did not go through; the next start tries again.
            if original is not None:
                try:
                    mi.set_editor_property("base_property_overrides", original)
                except Exception as exc2:
                    LOG.warn("could not restore the usage flags of %s: %s" % (path, exc2))
    return changed, failed == 0


def post_import_mesh_fixups(object_path):
    """Optional clean-ups on the imported mesh: no collision, no Nanite.

    Matters for the default glTF stack, whose settings we do not control.
    facts: StaticMeshEditorSubsystem.remove_collisions / get_nanite_settings /
    set_nanite_settings, MeshNaniteSettings.enabled (all VERIFIED)."""
    mesh = load(object_path)
    if mesh is None:
        return
    try:
        sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    except Exception as exc:
        LOG.warn("StaticMeshEditorSubsystem unavailable: %s" % exc)
        return
    if sub is None:
        return
    try:
        sub.remove_collisions(mesh)
    except Exception as exc:
        LOG.warn("remove_collisions(%s) failed: %s" % (object_path, exc))
    try:
        nanite = sub.get_nanite_settings(mesh)
        if nanite is not None and getp(nanite, "enabled", default=False, quiet=True):
            if setp(nanite, "enabled", False):
                sub.set_nanite_settings(mesh, nanite, True)
                LOG.info("Nanite turned off on %s" % object_path)
    except Exception as exc:
        LOG.warn("Nanite settings of %s not changed: %s" % (object_path, exc))
    allow_instancing(object_path)
    # Save now (not only at the end of the run): if the editor is closed in the
    # middle of the import, the next run trusts this mesh as it is on disk.
    # facts: EditorAssetLibrary.save_loaded_asset (VERIFIED)
    try:
        unreal.EditorAssetLibrary.save_loaded_asset(mesh, True)
    except Exception as exc:
        LOG.warn("save_loaded_asset(%s) failed: %s" % (object_path, exc))


_SOUND_FORMATS = {}


def soundfactory_formats():
    """Lower-case extensions SoundFactory says it imports (cached)."""
    if "list" in _SOUND_FORMATS:
        return _SOUND_FORMATS["list"]
    exts = []
    try:
        fac = unreal.SoundFactory()
        for entry in getp(fac, "formats", default=None) or []:
            ext = to_str(entry).split(";")[0].strip().lower().lstrip(".")
            if ext:
                exts.append(ext)
    except Exception as exc:
        LOG.warn("could not read SoundFactory formats: %s" % exc)
    _SOUND_FORMATS["list"] = exts
    LOG.info("SoundFactory formats: %s" % (", ".join(exts) or "(unknown)"))
    return exts


def reset_caches():
    _SOUND_FORMATS.clear()


# ---------------------------------------------------------------------------
# Jobs
# ---------------------------------------------------------------------------

class _Job(object):
    kind = "?"
    strategies = ()

    def __init__(self, src):
        self.src = src
        self.phase = "prepare"
        self.index = 0
        self.attempts = []           # [(strategy, outcome text)]
        self.entry = None            # manifest entry on success
        self.details = {}
        self.error = None
        self.notes = []
        self._keep = []              # Python refs to engine objects used by a running import
        self._reset_wait()

    def _reset_wait(self):
        self.waited_s = 0.0
        self.wait_ticks = 0
        self.last_sig = None
        self.stable = 0
        self.hints = []
        self.sync = True

    @property
    def done(self):
        return self.phase in ("done", "failed")

    @property
    def label(self):
        return "%s %s (%s)" % (self.kind, self.src.id, self.src.rel)

    @property
    def strategy(self):
        return self.strategies[self.index] if self.index < len(self.strategies) else None

    # one call per tick (or several per tick while nothing is waiting)
    def step(self, dt):
        try:
            if self.phase == "prepare":
                self.prepare()
                self.phase = "start"
            elif self.phase == "start":
                self._start_current()
            elif self.phase == "wait":
                self.waited_s += max(0.0, float(dt or 0.0))
                self.wait_ticks += 1
                self.poll()
        except Exception as exc:          # a bug or an engine surprise: fail this strategy only
            LOG.exception("%s: unexpected error in phase %s" % (self.label, self.phase))
            self._strategy_failed("unexpected %s: %s" % (type(exc).__name__, exc))
        return self.done

    def _start_current(self):
        name = self.strategy
        if name is None:
            self._give_up()
            return
        self._reset_wait()
        self.before_strategy()
        LOG.info("%s: strategy %s (%s)" % (self.label, name, self.src.reason))
        try:
            getattr(self, "start_" + name)()
        except ImportRefused as exc:
            self.attempts.append((name, "skipped: %s" % exc))
            LOG.info("%s: %s skipped: %s" % (self.label, name, exc))
            self._next()
            return
        except Exception as exc:
            self._strategy_failed("raised %s: %s" % (type(exc).__name__, exc))
            return
        self.phase = "wait"
        self.poll()                       # sync strategies are often finished already

    def _next(self):
        self.index += 1
        self._keep = []
        self.phase = "start" if self.strategy is not None else "failed"
        if self.phase == "failed":
            self._give_up()

    def _strategy_failed(self, why):
        name = self.strategy or "?"
        self.attempts.append((name, why))
        LOG.warn("%s: strategy %s failed: %s" % (self.label, name, why))
        self._next()

    def _give_up(self):
        self.phase = "failed"
        tried = "; ".join("%s: %s" % a for a in self.attempts) or "no strategy available"
        self.error = "%s: import failed (%s)" % (self.label, tried)

    def _timeouts(self):
        if self.sync:
            return config.SYNC_STRATEGY_TIMEOUT_S, config.SYNC_STRATEGY_TIMEOUT_TICKS
        return config.ASYNC_STRATEGY_TIMEOUT_S, config.ASYNC_STRATEGY_TIMEOUT_TICKS

    def _timed_out(self):
        secs, ticks = self._timeouts()
        return self.waited_s >= secs and self.wait_ticks >= ticks

    def _nothing_timed_out(self):
        """A sync import call returned long ago and created nothing at all."""
        return (self.sync and self.waited_s >= config.SYNC_NOTHING_TIMEOUT_S
                and self.wait_ticks >= config.SYNC_NOTHING_TIMEOUT_TICKS)

    def _track(self, considered):
        sig = tuple(a["object_path"] for a in considered)
        if sig != self.last_sig:
            self.last_sig = sig
            self.stable = 1
        else:
            self.stable += 1

    # subclass hooks
    def prepare(self):
        pass

    def before_strategy(self):
        pass

    def poll(self):
        raise NotImplementedError


class MeshJob(_Job):
    kind = "mesh"
    strategies = config.MESH_STRATEGIES
    want_class = MESH_CLASS          # what the import must leave in the folder (body stage 2: BodyJob wants a SkeletalMesh)

    def __init__(self, src):
        _Job.__init__(self, src)
        self.dest = config.mesh_folder(src.category, src.id)   # pass K: cards in Backdrops; stage 2: the kit in Kit
        self.before = set()
        self.replace_mode = False

    def prepare(self):
        self._clear()

    def before_strategy(self):
        if self.index > 0:
            self._clear()      # remove leftovers of the failed strategy

    def _clear(self):
        if clear_folder(self.dest):
            self.before = set()
            self.replace_mode = False
        else:
            # Could not empty the folder: remember what is there, the import will
            # replace it in place (replace_existing=True).
            self.before = set(a["object_path"] for a in list_folder(self.dest))
            self.replace_mode = True
            self.notes.append("destination could not be cleared; replacing in place")
        try:
            if not unreal.EditorAssetLibrary.does_directory_exist(self.dest):
                unreal.EditorAssetLibrary.make_directory(self.dest)
        except Exception as exc:
            LOG.warn("make_directory(%s) failed (import will create it): %s" % (self.dest, exc))

    # -- strategies --
    def start_assettools_default(self):
        self.sync = True
        task = make_task(self.src.abs_path, self.dest)
        self._keep = [task]
        self.hints = run_task(task)

    def start_assettools_override(self):
        self.sync = True
        pipeline = make_generic_pipeline()
        ov = unreal.InterchangePipelineStackOverride()
        ov.add_pipeline(pipeline)
        task = make_task(self.src.abs_path, self.dest, options=ov)
        self._keep = [pipeline, ov, task]
        self.hints = run_task(task)

    def start_interchange_async(self):
        if getattr(self, "blocking", False):
            raise ImportRefused("asynchronous import needs editor ticks (blocking run)")
        self.sync = False
        im = unreal.InterchangeManager.get_interchange_manager_scripted()
        source = unreal.InterchangeManager.create_source_data(self.src.abs_path)
        if not im.can_translate_source_data(source):
            raise ImportRefused("Interchange has no translator for this file")
        params = unreal.ImportAssetParameters()
        if not setp_checked(params, "is_automated", True):
            raise ImportRefused("ImportAssetParameters.is_automated could not be set")
        setp(params, "replace_existing", True, quiet=True)    # late addition
        setp(params, "force_show_dialog", False, quiet=True)
        pipeline = make_generic_pipeline()
        try:
            arr = params.get_editor_property("override_pipelines")
            arr.append(unreal.SoftObjectPath(pipeline.get_path_name()))
            params.set_editor_property("override_pipelines", arr)
        except Exception as exc:
            LOG.warn("override pipelines not set (%s); default stack used" % exc)
        # Keep Python references until the import finished (garbage collection).
        self._keep = [im, source, params, pipeline]
        started = im.scripted_import_asset_async(self.dest, source, params)
        if not started:
            raise RuntimeError("scripted_import_asset_async returned False")

    # -- completion --
    def poll(self):
        assets = list_folder(self.dest)
        if self.replace_mode and self.sync:
            considered = assets
        else:
            considered = [a for a in assets if a["object_path"] not in self.before]
        self._track(considered)
        has_mesh = any(a["class"] == self.want_class for a in considered)
        if has_mesh and self.stable >= config.STABLE_POLLS:
            self._finish(considered)
            return
        if considered and not has_mesh:
            # Import produced something, but no mesh. If that stays unchanged
            # long enough, stop waiting early.
            limit = 10 if self.sync else 120
            if self.stable >= limit:
                self._strategy_failed("import finished without a %s (got %s)" % (self.want_class, classes_summary(considered)))
                return
        if self._timed_out() or (not considered and self._nothing_timed_out()):
            what = classes_summary(considered) if considered else "nothing appeared"
            self._strategy_failed("timed out after %.0f s / %d ticks (%s)" % (self.waited_s, self.wait_ticks, what))

    def _finish(self, considered):
        path, note = pick_static_mesh(considered, self.src.id)
        if not path:
            self._strategy_failed(note)
            return
        if note:
            self.notes.append(note)
            LOG.info("%s: %s" % (self.label, note))
        post_import_mesh_fixups(path)
        if self.src.category in config.BACKDROP_SETS:
            from . import cards
            cards.after_import(self.src.id, self.dest)
        if self.src.category in config.KIT_SETS:
            from . import cards
            cards.after_kit_import(self.src.id, self.dest)
        if self.src.category in (config.COMBATFX_SETS + config.PROPS_SETS + config.FOES_SETS + config.ENV_SETS
                                 + config.MEM_SETS):
            from . import cards
            cards.after_rework_import(self.src.id, self.dest, self.src.category)
        entry, details, err = describe_mesh(path)
        if err:
            self._strategy_failed(err)
            return
        self.entry = entry
        self.details = details or {}
        self.details["strategy"] = self.strategy
        self.details["created"] = [a["object_path"] for a in considered]
        if self.notes:
            self.details["notes"] = list(self.notes)
        self.attempts.append((self.strategy, "ok"))
        self.phase = "done"
        self._keep = []
        LOG.info("%s: imported as %s, slots %s, bounds_cm %s" %
                 (self.label, entry["path"], entry["slots"], entry["bounds_cm"]))


class BodyJob(MeshJob):
    """Body stage 2: one skinned figure, SourceAssets/bodies/<id>.fbx and .glb (pipeline/cozykit/body.py). Each file
    is a strategy of its own, named after its route, in the order of config.BODY_ROUTES: an AssetImportTask with the
    project's default Interchange stack (no options: a pipeline of ours would force static meshes), the import that
    made a SkeletalMesh from a skinned FBX in PC rounds 7 and 11. Done when a SkeletalMesh is in the folder and it
    stood still; a route that leaves none (or times out) gives way to the next, its leftovers cleared first."""
    kind = "body"
    want_class = "SkeletalMesh"

    def __init__(self, src):
        MeshJob.__init__(self, src)
        self.dest = "%s/%s" % (config.BODY_ROOT, src.id)
        self.route_paths = dict(src.routes)
        self.strategies = tuple(r for r, _p in src.routes)    # per figure: the routes it has, in the fixed order

    def _start_route(self, route):
        self.sync = True
        task = make_task(self.route_paths[route], self.dest)
        self._keep = [task]
        self.hints = run_task(task)

    def start_fbx(self):
        self._start_route("fbx")

    def start_glb(self):
        self._start_route("glb")

    def _finish(self, considered):
        from . import bodies
        path, note = bodies.pick_skeletal(considered, self.src.id)
        if not path:
            self._strategy_failed(note)
            return
        if note:
            self.notes.append(note)
            LOG.info("%s: %s" % (self.label, note))
        entry, details, err = bodies.describe_skeletal(path, self.strategy)
        if err:
            self._strategy_failed(err)
            return
        bodies.after_body_import(self.src.id, self.dest, self.strategy, entry, details)
        self.entry = entry
        self.details = details or {}
        self.details["strategy"] = self.strategy
        self.details["created"] = [a["object_path"] for a in considered]
        tried = ["%s: %s" % a for a in self.attempts]
        if tried:
            self.details["routes_before"] = tried
        if self.notes:
            self.details["notes"] = list(self.notes)
        self.attempts.append((self.strategy, "ok"))
        self.phase = "done"
        self._keep = []
        LOG.info("%s: imported as %s by route %s%s" % (self.label, entry["path"], self.strategy,
                                                        (" (after %s)" % "; ".join(tried)) if tried else ""))


def _object_path(path):
    """"/Game/A/B" -> "/Game/A/B.B" (imported_object_paths may hold either form)."""
    path = to_str(path)
    if not path or "." in path.rsplit("/", 1)[-1]:
        return path
    return "%s.%s" % (path, path.rsplit("/", 1)[-1])


class AudioJob(_Job):
    kind = "audio"
    strategies = config.AUDIO_STRATEGIES

    def __init__(self, src, previous_path=""):
        _Job.__init__(self, src)
        self.dest = config.AUDIO_ROOT
        self.previous_path = previous_path or ""
        self.before = set()

    def prepare(self):
        if self._ext() == "ogg" and _SOUND_FORMATS.get("ogg_failed"):
            # Several .ogg files in a row produced nothing AND SoundFactory does not
            # list .ogg: this engine cannot import the format. Do not spend the
            # timeouts again on every other .ogg.
            self.attempts.append(("all", "skipped: %d .ogg files in a row could not be imported and"
                                         " SoundFactory does not list .ogg - ship a .wav twin in SourceAssets"
                                  % config.OGG_FAIL_STREAK))
            self.index = len(self.strategies)
            return
        # A changed/forced sound: delete our previous asset so the new import is
        # recognisable as "new". (Only ever an asset this script created.)
        prev = self.previous_path
        if prev and prev.startswith(config.AUDIO_ROOT + "/") and asset_exists(prev):
            try:
                if unreal.EditorAssetLibrary.delete_asset(prev):
                    LOG.info("%s: removed previous %s" % (self.label, prev))
                else:
                    LOG.warn("%s: could not delete previous %s; replacing in place" % (self.label, prev))
            except Exception as exc:
                LOG.warn("%s: delete_asset(%s) failed: %s" % (self.label, prev, exc))
        try:
            if not unreal.EditorAssetLibrary.does_directory_exist(self.dest):
                unreal.EditorAssetLibrary.make_directory(self.dest)
        except Exception as exc:
            LOG.warn("make_directory(%s) failed: %s" % (self.dest, exc))

    def before_strategy(self):
        self.before = set(a["object_path"] for a in list_audio_folder(self.dest))

    def _ext(self):
        return os.path.splitext(self.src.abs_path)[1].lower().lstrip(".")

    def _give_up(self):
        _Job._give_up(self)
        if self._ext() != "ogg" or _SOUND_FORMATS.get("ogg_failed"):
            return
        # Circuit breaker for an engine that cannot import .ogg at all. One bad
        # file must not disable the others (the probe's ambience beds are .ogg),
        # so it trips only when (1) SoundFactory does not list .ogg - the format
        # itself is the problem - and (2) several .ogg files in a row produced
        # nothing. Any .ogg success resets the streak (see _finish).
        nothing = all(("skipped" in why or "nothing" in why or "no SoundWave" in why)
                      for _n, why in self.attempts)
        if not nothing or "ogg" in soundfactory_formats():
            return
        streak = _SOUND_FORMATS.get("ogg_fail_streak", 0) + 1
        _SOUND_FORMATS["ogg_fail_streak"] = streak
        if streak >= config.OGG_FAIL_STREAK:
            _SOUND_FORMATS["ogg_failed"] = True
            LOG.warn("%d .ogg files in a row produced nothing and SoundFactory does not list .ogg:"
                     " the remaining .ogg files are skipped - ship .wav twins in SourceAssets" % streak)

    def start_soundfactory(self):
        self.sync = True
        if self._ext() not in soundfactory_formats():
            raise ImportRefused("SoundFactory does not list .%s" % self._ext())
        fac = unreal.SoundFactory()
        setp(fac, "auto_create_cue", False)       # plain SoundWave, no SoundCue
        task = make_task(self.src.abs_path, self.dest, factory=fac)
        self._keep = [fac, task]
        self.hints = run_task(task)

    def start_assettools_default(self):
        self.sync = True
        task = make_task(self.src.abs_path, self.dest)
        self._keep = [task]
        self.hints = run_task(task)

    def _hinted_wave(self):
        """The one SoundWave the import task reported, if it exists. No folder listing."""
        found = []
        for h in self.hints or []:
            cand = _object_path(h)
            if cand and cand not in found and asset_exists(cand):
                obj = load(cand)
                if obj is not None and isinstance(obj, unreal.SoundWave):
                    found.append(cand)
        return found[0] if len(found) == 1 else None

    def poll(self):
        path, note = self._hinted_wave(), ""
        if not path:
            # Fallback: list the folder. Normally without a forced rescan (cheap);
            # only if the sound stays invisible, rescan every Nth poll.
            n = config.AUDIO_RESCAN_EVERY
            rescan = self.wait_ticks >= n and self.wait_ticks % n == 0
            assets = list_audio_folder(self.dest, rescan=rescan)
            path, note = pick_sound(assets, self.before, self.src.id, self.hints)
        self._track([{"object_path": path}] if path else [])
        if path and self.stable >= config.STABLE_POLLS:
            self._finish(path, note)
            return
        if self._timed_out() or (not path and self._nothing_timed_out()):
            hint = ""
            if self._ext() == "ogg":
                hint = " - this engine may not import OGG; ship a .wav twin in SourceAssets"
            self._strategy_failed("timed out after %.0f s / %d ticks (%s)%s" %
                                  (self.waited_s, self.wait_ticks, note or "no SoundWave", hint))

    def _finish(self, path, note):
        if note:
            self.notes.append(note)
            LOG.info("%s: %s" % (self.label, note))
        wave = load(path)
        if wave is None:
            self._strategy_failed("created %s but could not load it" % path)
            return
        if not isinstance(wave, unreal.SoundWave):
            self._strategy_failed("%s is not a SoundWave" % path)
            return
        looping = None
        if self.src.loop is not None:
            if setp_checked(wave, "looping", bool(self.src.loop)):
                looping = bool(self.src.loop)
                try:
                    unreal.EditorAssetLibrary.save_loaded_asset(wave, True)
                except Exception as exc:
                    LOG.warn("save_loaded_asset(%s) failed: %s" % (path, exc))
            else:
                self.notes.append("looping flag not set (the game sets it at runtime)")
        self.entry = {"path": path}
        self.details = {"strategy": self.strategy, "looping": looping}
        if self.notes:
            self.details["notes"] = list(self.notes)
        self.attempts.append((self.strategy, "ok"))
        self.phase = "done"
        self._keep = []
        if self._ext() == "ogg":
            _SOUND_FORMATS["ogg_fail_streak"] = 0        # the format works: reset the breaker
        LOG.info("%s: imported as %s" % (self.label, path))


def make_job(src, previous_path=""):
    if src.kind == "body":
        return BodyJob(src)
    if src.kind == "mesh":
        return MeshJob(src)
    return AudioJob(src, previous_path)
