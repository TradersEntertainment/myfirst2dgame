# -*- coding: utf-8 -*-
"""A STRICT fake of the Unreal Editor `unreal` Python module (test use only).

Only the subset of the API used by Sunturn/Content/Python is implemented, and
every implemented public name carries a comment naming the docs/UE_API_FACTS.md
(and ue_api_facts.json) entry that justifies it. Anything else does not exist:
  * a missing module attribute / class / method -> AttributeError (plain Python)
  * get/set_editor_property with an unlisted name -> AttributeError
So the tests fail if the setup package uses API that is not in the verified facts.

Simulation features (controlled by the test through `_sim`, which the package
must never touch):
  * a content tree + asset registry (new assets show up in the registry one tick
    after creation, or at once after scan_paths_synchronous)
  * the mesh folder layout a real UE 5.8.4 Interchange import produced (default,
    see docs/handoff/pc_runs/2026-11-27/REPORT.md section 5 item 10) or the older
    flat layout (`_sim.mesh_layout = "flat"`, a test option only)
  * imports that complete N ticks later (per strategy), strategies that raise,
    imports that never complete, files that produce no StaticMesh, created asset
    names that differ from the file name, OGG not supported by SoundFactory
  * Windows-like project paths with spaces and non-ASCII characters, reported
    relative to a fake engine binary folder (like the real Paths.project_dir())
  * a tick pump that calls registered post-tick callbacks (optionally re-entrant
    during an import, like the real editor pumping Slate)
  * dialog detection: anything that would open a modal dialog increments
    _sim.dialogs (non-automated import, create_asset over an existing asset)
"""
import io
import json
import os
import struct

# ===========================================================================
# Simulation state (test-only; not part of the Unreal API)
# ===========================================================================


class _Sim(object):
    def __init__(self):
        self.reset()

    def reset(self, project_dir=None, engine_dir=None):
        self.project_dir = project_dir or os.path.abspath("FakeProject")
        self.engine_bin_dir = engine_dir or os.path.join(os.path.dirname(self.project_dir),
                                                         "Epic Games", "UE_5.8", "Engine", "Binaries", "Win64")
        # The owner's PC, 2026-11-27: Engine 5.8.4, Changelist 58902052 (REPORT.md section 2).
        self.engine_version = "5.8.4-58902052+++UE5+Release-5.8"
        self.assets = {}                  # object path -> _Asset
        self.dirs = set()
        self.pending = []                 # scheduled import completions
        self.callbacks = {}               # handle -> callable
        self.next_handle = 1
        self.output_log = []              # (level, text)
        self.callback_errors = []
        self.dialogs = 0
        self.tick_count = 0
        self.registry_loading_ticks = 0
        # import behaviour -------------------------------------------------
        self.delay = {"assettools_default": 0, "assettools_override": 0, "interchange_async": 3}
        self.raise_in = {}                # strategy -> set of stems ("*" = all)
        self.never_complete = {}          # strategy -> set of stems
        self.no_static_mesh = set()       # stems that import without a StaticMesh
        self.rename = {}                  # stem -> created asset name
        self.extra_mesh = set()           # stems that create a second (smaller) StaticMesh
        self.default_nanite = True        # meshes from the default stack come with Nanite on
        # Extensions as the real SoundFactory listed them on 5.8.4 (SunturnSetup.log of
        # 2026-11-27: "SoundFactory formats: wav, aif, aiff, ogg, flac, opus, mp3"). Only the
        # part before ";" was logged; the descriptions after it are made up and unused.
        self.soundfactory_formats = ["wav;Wave Audio File", "aif;Audio Interchange File",
                                     "aiff;Audio Interchange File", "ogg;OGG Vorbis bitstream format",
                                     "flac;FLAC Audio File", "opus;OPUS Audio File", "mp3;MP3 Audio File"]
        self.default_audio_exts = ("wav",)   # extensions the no-factory path can import
        self.pump_during_import = False
        self.fail_delete_dirs = set()
        self.fail_create = set()          # asset names create_asset refuses
        self.compile_errors = {}          # material asset name -> [errors]
        self.recompile_returns_none = False
        self.missing_props = set()        # (class name, property) pairs that "do not exist"
        self.cancel_after_frames = None
        self.slow_frames = 0
        self.import_calls = []            # (strategy, stem)
        self.saved_dirs = []
        self.deleted = []
        # added by the 2026-11-27 fix pass ------------------------------------
        self.is_editor = True             # False = a -game / standalone process (unreal.is_editor())
        self.scan_calls = []              # every scan_paths_synchronous call: list of paths
        self.progress_dialogs = 0         # ScopedSlowTask.make_dialog / make_dialog_delayed calls
        self.no_import_hints = False      # imports leave imported_object_paths empty
        self.registry_needs_scan = False  # new assets stay unlisted until scan_paths_synchronous
        self.bad_audio = set()            # sound stems that no importer can decode (nothing created)
        # added by the 2026-11-27 reality pass (first real editor run) -------------
        # "ue58": what Interchange really created on 5.8.4 for a file X imported to
        #         <dest> = /Game/Sunturn/Gen/Meshes/X:
        #           <dest>/X/StaticMeshes/X        the mesh
        #           <dest>/X/Materials/<glTF material name>
        #           <dest>/X/Textures/<glTF image name>
        # "flat": everything directly in <dest> (MI_<slot>, T_<stem>_<i>, <stem>); the layout
        #         this fake used before the real run. Kept as an explicit test option only.
        self.mesh_layout = "ue58"
        self.bounds_override = {}         # stem -> (bmin, bmax) in cm; lets a test inject NaN / inf
        # added by the Round 3 gate catch-up (REPORT.md R3.3) --------------------------------
        self.load_calls = []              # every EditorAssetLibrary.load_asset path (normalised)
        self.mi_updates = []              # every MaterialEditingLibrary.update_material_instance path
        self.fail_mi_update = set()       # object paths whose update_material_instance raises
        self.engine_content_writes = []   # set_editor_property on a material outside /Game/ (must stay empty)
        # added by stage 2 of the play line (the blocking run for -run=pythonscript) ------------------
        self.wait_for_completion_calls = 0
        # added by body stage 2 (a skinned figure: SourceAssets/bodies/<id>.fbx | .glb) --------------------
        self.no_skeletal_ext = set()      # file extensions ("fbx", "glb") whose import leaves no SkeletalMesh
        self.body_bones = 81              # bones of the simulated SkeletalMesh (80 + the FBX armature node)

    # -- helpers used by tests -------------------------------------------
    def tick(self, n=1, dt=1.0 / 60.0):
        for _ in range(n):
            self.tick_count += 1
            if self.registry_loading_ticks > 0:
                self.registry_loading_ticks -= 1
            still = []
            for p in self.pending:
                p["ticks"] -= 1
                if p["ticks"] <= 0:
                    p["fn"]()
                else:
                    still.append(p)
            self.pending = still
            if not self.registry_needs_scan:
                for a in self.assets.values():
                    a._visible = True
            self._call_callbacks(dt)

    def _call_callbacks(self, dt):
        for handle, fn in list(self.callbacks.items()):
            if handle not in self.callbacks:
                continue
            try:
                fn(dt)
            except Exception as exc:  # the real editor logs and carries on
                import traceback
                self.callback_errors.append("%s: %s\n%s" % (type(exc).__name__, exc, traceback.format_exc()))

    def run_until_idle(self, max_ticks=20000, dt=1.0 / 60.0):
        """Tick until no callbacks are registered. Returns ticks used."""
        used = 0
        while self.callbacks and used < max_ticks:
            self.tick(1, dt)
            used += 1
        return used

    def assets_under(self, folder):
        return sorted(p for p in self.assets if p.startswith(folder.rstrip("/") + "/"))


_sim = _Sim()


# ===========================================================================
# Property machinery (the strictness lives here)
# ===========================================================================

class _Name(str):
    """Stands in for unreal.Name (str() gives the text)."""


class _EditorProps(object):
    _PROPS = {}            # name -> default value or zero-arg factory
    _READONLY = ()
    _UNAME = "?"

    def __init__(self, *args, **kwargs):
        self._values = {}
        for name, default in self._PROPS.items():
            self._values[name] = default() if callable(default) else default
        names = list(self._PROPS)
        for i, value in enumerate(args):
            self._values[names[i]] = value
        for k, v in kwargs.items():
            self._check(k)
            self._values[k] = v

    def _check(self, name):
        if name not in self._PROPS or (self._UNAME, name) in _sim.missing_props:
            raise AttributeError("%s has no editor property '%s' (not in the fake / not in the facts)"
                                 % (self._UNAME, name))

    # facts: unreal._ObjectBase.get_editor_property VERIFIED
    def get_editor_property(self, name):
        self._check(name)
        value = self._values[name]
        return list(value) if isinstance(value, list) else value

    # facts: unreal._ObjectBase.set_editor_property VERIFIED (raises on unknown/readonly)
    def set_editor_property(self, name, value, notify_mode=None):
        self._check(name)
        if name in self._READONLY:
            raise Exception("Property '%s' for attribute '%s' on '%s' is read-only" % (name, name, self._UNAME))
        self._values[name] = list(value) if isinstance(value, list) else value


class _Object(_EditorProps):
    _UNAME = "Object"

    def __init__(self, *args, **kwargs):
        _EditorProps.__init__(self, *args, **kwargs)
        self._path = "/Engine/Transient.%s_%d" % (type(self).__name__, id(self) % 100000)

    # facts: unreal._ObjectBase.get_name VERIFIED
    def get_name(self):
        return self._path.rsplit(".", 1)[-1]

    # facts: unreal._ObjectBase.get_path_name VERIFIED
    def get_path_name(self):
        return self._path


class _Struct(_EditorProps):
    _UNAME = "StructBase"

    def __eq__(self, other):
        return type(self) is type(other) and self._values == other._values

    def __ne__(self, other):
        return not self.__eq__(other)

    __hash__ = None


class _EnumMember(object):
    def __init__(self, enum_name, name):
        self._enum = enum_name
        self._name = name

    def __repr__(self):
        return "<%s.%s>" % (self._enum, self._name)


def _enum(enum_name, members):
    attrs = dict((m, _EnumMember(enum_name, m)) for m in members)
    return type(enum_name, (object,), attrs)


# ===========================================================================
# Module functions
# ===========================================================================

def log(msg):                      # facts: unreal (module) log VERIFIED
    _sim.output_log.append(("info", str(msg)))


def log_warning(msg):              # facts: unreal (module) log_warning VERIFIED
    _sim.output_log.append(("warning", str(msg)))


def log_error(msg):                # facts: unreal (module) log_error VERIFIED
    _sim.output_log.append(("error", str(msg)))


def register_slate_post_tick_callback(callable_):   # facts: unreal (module) register_slate_post_tick_callback VERIFIED
    handle = _sim.next_handle
    _sim.next_handle += 1
    _sim.callbacks[handle] = callable_
    return handle


def unregister_slate_post_tick_callback(handle):    # facts: unreal (module) unregister_slate_post_tick_callback VERIFIED
    _sim.callbacks.pop(handle, None)


def is_editor():                                   # facts: unreal (module) is_editor VERIFIED (python-api/module/unreal: "tells if the editor is running or not")
    return bool(_sim.is_editor)


def get_editor_subsystem(type_):                    # facts: unreal (module) get_editor_subsystem VERIFIED
    if type_ is StaticMeshEditorSubsystem:
        return _SMES
    raise AttributeError("fake has no subsystem %r" % (type_,))


# ===========================================================================
# Structs
# ===========================================================================

class Vector(_Struct):             # facts: FVector (python Vector) x/y/z VERIFIED
    _UNAME = "Vector"
    _PROPS = {"x": 0.0, "y": 0.0, "z": 0.0}


class LinearColor(_Struct):        # facts: FLinearColor python LinearColor(r,g,b,a=0.0) VERIFIED (added 2026-11-27)
    _UNAME = "LinearColor"
    _PROPS = {"r": 0.0, "g": 0.0, "b": 0.0, "a": 0.0}


class BoxSphereBounds(_Struct):    # facts: FBoxSphereBounds origin/box_extent/sphere_radius VERIFIED
    _UNAME = "BoxSphereBounds"
    _PROPS = {"origin": None, "box_extent": None, "sphere_radius": 0.0}


class SoftObjectPath(_Struct):     # facts: FSoftObjectPath python SoftObjectPath(path_string) VERIFIED (added)
    _UNAME = "SoftObjectPath"
    _PROPS = {}

    def __init__(self, path_string=""):
        _Struct.__init__(self)
        self._text = path_string


class TopLevelAssetPath(_Struct):  # facts: unreal.TopLevelAssetPath package_name/asset_name VERIFIED
    _UNAME = "TopLevelAssetPath"
    _PROPS = {"package_name": _Name("/Script/Engine"), "asset_name": _Name("None")}


class AssetData(_Struct):          # facts: unreal.AssetData package_name/package_path/asset_name/asset_class_path/asset_class VERIFIED
    _UNAME = "AssetData"
    _PROPS = {"package_name": _Name("None"), "package_path": _Name("None"), "asset_name": _Name("None"),
              "asset_class_path": None, "asset_class": _Name("None")}


class StaticMaterial(_Struct):     # facts: FStaticMaterial material_interface/material_slot_name/imported_material_slot_name VERIFIED
    _UNAME = "StaticMaterial"
    _PROPS = {"material_interface": None, "material_slot_name": _Name("None"),
              "imported_material_slot_name": _Name("None")}


class MeshNaniteSettings(_Struct):  # facts: unreal.MeshNaniteSettings.enabled VERIFIED (added 2026-11-27)
    _UNAME = "MeshNaniteSettings"
    _PROPS = {"enabled": False}


class MaterialInstanceBasePropertyOverrides(_Struct):
    # facts: unreal.MaterialInstanceBasePropertyOverrides override_usage_flags / usage_flags VERIFIED
    # (checked on UE 5.8.4 with a headless -run=pythonscript, REPORT.md R3.3). Plain ints, reached only
    # through get/set_editor_property (they do not appear in dir(); _EditorProps exposes no attributes).
    _UNAME = "MaterialInstanceBasePropertyOverrides"
    _PROPS = {"override_usage_flags": 0, "usage_flags": 0}

    def _copy(self):
        return MaterialInstanceBasePropertyOverrides(**self._values)


class MaterialParameterInfo(_Struct):   # facts: FMaterialParameterInfo (python MaterialParameterInfo) name VERIFIED
    _UNAME = "MaterialParameterInfo"
    _PROPS = {"name": _Name("None")}


class ScalarParameterValue(_Struct):    # facts: FScalarParameterValue parameter_info / parameter_value VERIFIED
    _UNAME = "ScalarParameterValue"
    _PROPS = {"parameter_info": None, "parameter_value": 0.0}


class MaterialStatistics(_Struct):  # facts: unreal.MaterialStatistics.num_pixel_shader_instructions VERIFIED
    _UNAME = "MaterialStatistics"
    _PROPS = {"num_pixel_shader_instructions": 0}


class ImportAssetParameters(_Struct):  # facts: unreal.ImportAssetParameters (all listed fields) VERIFIED
    _UNAME = "ImportAssetParameters"
    _PROPS = {"is_automated": False, "replace_existing": False, "override_pipelines": list,
              "destination_name": "", "force_show_dialog": False}


# ===========================================================================
# Enums
# ===========================================================================

# facts: unreal.InterchangeEnums (each member VERIFIED)
InterchangeForceMeshType = _enum("InterchangeForceMeshType", ["IFMT_NONE", "IFMT_STATIC_MESH"])
InterchangeVertexColorImportOption = _enum("InterchangeVertexColorImportOption", ["IVCIO_REPLACE", "IVCIO_IGNORE"])
InterchangeMaterialImportOption = _enum("InterchangeMaterialImportOption",
                                        ["IMPORT_AS_MATERIALS", "IMPORT_AS_MATERIAL_INSTANCES"])
InterchangeMaterialSearchLocation = _enum("InterchangeMaterialSearchLocation", ["LOCAL", "ALL_ASSETS"])
# facts: unreal.MaterialEnums (each member VERIFIED)
MaterialProperty = _enum("MaterialProperty", ["MP_BASE_COLOR", "MP_EMISSIVE_COLOR", "MP_OPACITY", "MP_OPACITY_MASK",
                                              "MP_ROUGHNESS", "MP_METALLIC", "MP_SPECULAR", "MP_NORMAL",
                                              "MP_WORLD_POSITION_OFFSET", "MP_AMBIENT_OCCLUSION"])
BlendMode = _enum("BlendMode", ["BLEND_OPAQUE", "BLEND_MASKED", "BLEND_TRANSLUCENT", "BLEND_ADDITIVE"])
MaterialShadingModel = _enum("MaterialShadingModel", ["MSM_UNLIT", "MSM_DEFAULT_LIT", "MSM_TWO_SIDED_FOLIAGE"])
MaterialDomain = _enum("MaterialDomain", ["MD_SURFACE", "MD_POST_PROCESS", "MD_VOLUME"])


# ===========================================================================
# Paths / system
# ===========================================================================

def _rel_to_engine(path):
    rel = os.path.relpath(path, _sim.engine_bin_dir).replace(os.sep, "/")
    return rel.rstrip("/") + "/"


class Paths(object):               # facts: unreal.Paths VERIFIED
    @staticmethod
    def project_dir():             # facts: Paths.project_dir VERIFIED (real one is relative to the engine binaries)
        return _rel_to_engine(_sim.project_dir)

    @staticmethod
    def project_saved_dir():       # facts: Paths.project_saved_dir VERIFIED
        return _rel_to_engine(os.path.join(_sim.project_dir, "Saved"))

    @staticmethod
    def project_log_dir():         # facts: Paths.project_log_dir VERIFIED
        return _rel_to_engine(os.path.join(_sim.project_dir, "Saved", "Logs"))

    @staticmethod
    def convert_relative_path_to_full(path, base_path=""):   # facts: Paths.convert_relative_path_to_full VERIFIED
        base = base_path or _sim.engine_bin_dir
        full = path if os.path.isabs(path) else os.path.join(base, path)
        return os.path.normpath(full).replace(os.sep, "/") + "/"


class SystemLibrary(object):       # facts: unreal.SystemLibrary VERIFIED
    @staticmethod
    def get_engine_version():      # facts: SystemLibrary.get_engine_version VERIFIED
        return _sim.engine_version


class ScopedSlowTask(object):      # facts: unreal.ScopedSlowTask(work, desc='', enabled=True) VERIFIED (added)
    def __init__(self, work, desc="", enabled=True):
        self._work = work
        self._frames = 0

    def __enter__(self):           # facts: ScopedSlowTask context manager (class page __enter__) VERIFIED
        return self

    def __exit__(self, *exc):      # facts: ScopedSlowTask __exit__ VERIFIED
        return False

    def make_dialog(self, can_cancel=False, allow_in_pie=False):    # facts: ScopedSlowTask.make_dialog VERIFIED
        _sim.progress_dialogs += 1    # a visible progress window: the first launch must stay calm

    def make_dialog_delayed(self, delay, can_cancel=False, allow_in_pie=False):  # facts: make_dialog_delayed VERIFIED (added)
        _sim.progress_dialogs += 1    # shows a window whenever one tick is slower than `delay`

    def enter_progress_frame(self, work=1.0, desc=""):   # facts: ScopedSlowTask.enter_progress_frame VERIFIED
        self._frames += 1
        _sim.slow_frames += 1

    def should_cancel(self):       # facts: ScopedSlowTask.should_cancel VERIFIED
        return _sim.cancel_after_frames is not None and _sim.slow_frames >= _sim.cancel_after_frames


# ===========================================================================
# Assets
# ===========================================================================

class _Asset(_Object):
    _CLASS = "Object"

    def _place(self, object_path):
        self._path = object_path
        self._visible = False
        self._dirty = True
        _sim.assets[object_path] = self
        _sim.dirs.add(object_path.rsplit("/", 1)[0])
        return self


class Material(_Asset):            # facts: unreal.Material (python) + properties VERIFIED
    _UNAME = "Material"
    _CLASS = "Material"
    _PROPS = {"blend_mode": BlendMode.BLEND_OPAQUE, "shading_model": MaterialShadingModel.MSM_DEFAULT_LIT,
              "two_sided": False, "material_domain": MaterialDomain.MD_SURFACE, "blendable_location": None,
              "opacity_mask_clip_value": 0.3333, "used_with_instanced_static_meshes": False,
              "is_sky": False, "disable_depth_test": False}

    def __init__(self, *a, **k):
        _Asset.__init__(self, *a, **k)
        self._expressions = []
        self._links = []                  # (from, out, to, input)
        self._outputs = {}                # MaterialProperty member name -> (expr, out)


# The flags the real 5.8.4 import left on every imported instance before the fix (REPORT.md R3.3):
# override_usage_flags = 262144 (bit 18, Nanite), usage_flags = 38010881. Bit 7 (instanced static
# meshes) is clear in both.
IMPORTED_OVERRIDE_USAGE_FLAGS = 262144
IMPORTED_USAGE_FLAGS = 38010881


class MaterialInstanceConstant(_Asset):
    # facts: unreal.MaterialInstanceConstant parent / base_property_overrides VERIFIED (R3.3). Created by
    # imports only (one per glTF material); the package reaches the class with getattr for isinstance.
    _UNAME = "MaterialInstanceConstant"
    _CLASS = "MaterialInstanceConstant"
    # The rework's effects: scalar_parameter_values (facts: UMaterialInstance::ScalarParameterValues VERIFIED, the
    # overridden scalars Interchange set), where KHR_materials_emissive_strength arrives as EmissiveStrength (round 5).
    _PROPS = {"parent": None,
              "base_property_overrides": MaterialInstanceBasePropertyOverrides,
              "scalar_parameter_values": list}

    def get_editor_property(self, name):
        value = _Asset.get_editor_property(self, name)
        # A struct property comes back as a COPY (as in the real editor): changing the copy changes
        # nothing until it is written back with set_editor_property.
        return value._copy() if isinstance(value, MaterialInstanceBasePropertyOverrides) else value

    def set_editor_property(self, name, value, notify_mode=None):
        if name == "base_property_overrides" and not isinstance(value, MaterialInstanceBasePropertyOverrides):
            raise TypeError("base_property_overrides needs a MaterialInstanceBasePropertyOverrides")
        if not self._path.startswith("/Game/"):
            _sim.engine_content_writes.append((self._path, name))
        _Asset.set_editor_property(self, name, value._copy() if hasattr(value, "_copy") else value, notify_mode)
        self._dirty = True
        self._updated = False             # needs update_material_instance to take effect


# Private alias used inside the fake, so a test can delete the public name (an engine whose Python
# module has no MaterialInstanceConstant, commit c98ec65) and imports still work.
_MaterialInstanceConstant = MaterialInstanceConstant


class _Texture2D(_Asset):
    _UNAME = "Texture2D"
    _CLASS = "Texture2D"
    # Stage 2 (the kit's lit pieces): the three texture settings the setup reads for its log line and the
    # data textures' sRGB it clears. Not in the facts' class list (the setup reads them with getp / setp,
    # which never raise); defaults as a plain colour texture would come in. The enum is a string here.
    _PROPS = {"srgb": True, "compression_settings": "TextureCompressionSettings.TC_DEFAULT",
              "flip_green_channel": False}


class Skeleton(_Asset):            # facts: unreal.Skeleton (python) VERIFIED (round 7: the import's <name>_Skeleton)
    _UNAME = "Skeleton"
    _CLASS = "Skeleton"
    _PROPS = {}


class SkeletalMesh(_Asset):        # facts: unreal.SkeletalMesh (python) VERIFIED; skeleton read-only (round 7)
    _UNAME = "SkeletalMesh"
    _CLASS = "SkeletalMesh"
    _PROPS = {"skeleton": None}
    _READONLY = ("skeleton",)


class _PhysicsAsset(_Asset):       # listed by the registry only (round 7: <name>_PhysicsAsset); not a Python name used
    _UNAME = "PhysicsAsset"
    _CLASS = "PhysicsAsset"
    _PROPS = {}


class StaticMesh(_Asset):          # facts: unreal.StaticMesh (python) VERIFIED
    _UNAME = "StaticMesh"
    _CLASS = "StaticMesh"
    _PROPS = {"static_materials": list}   # facts: StaticMesh.static_materials VERIFIED
    _READONLY = ()

    def __init__(self, *a, **k):
        _Asset.__init__(self, *a, **k)
        self._bmin = (0.0, 0.0, 0.0)
        self._bmax = (0.0, 0.0, 0.0)
        self._tris = 0
        self._nanite = False
        self._collision = True

    def get_bounds(self):          # facts: StaticMesh.get_bounds VERIFIED
        o = [(self._bmin[i] + self._bmax[i]) / 2.0 for i in range(3)]
        e = [(self._bmax[i] - self._bmin[i]) / 2.0 for i in range(3)]
        return BoxSphereBounds(origin=Vector(*o), box_extent=Vector(*e),
                               sphere_radius=(e[0] ** 2 + e[1] ** 2 + e[2] ** 2) ** 0.5)

    def get_num_triangles(self, lod_index):   # facts: StaticMesh.get_num_triangles VERIFIED
        return self._tris


class SoundWave(_Asset):           # facts: unreal.SoundWave (python) looping VERIFIED; duration VERIFIED (read-only)
    _UNAME = "SoundWave"
    _CLASS = "SoundWave"
    _PROPS = {"looping": False, "duration": 1.0}
    _READONLY = ("duration",)


class MaterialFactoryNew(_Object):  # facts: unreal.MaterialFactoryNew KNOWN constructor
    _UNAME = "MaterialFactoryNew"
    _PROPS = {}


class MaterialInstanceConstantFactoryNew(_Object):   # facts: unreal.MaterialInstanceConstantFactoryNew (pass K)
    _UNAME = "MaterialInstanceConstantFactoryNew"
    _PROPS = {}


class SoundFactory(_Object):       # facts: unreal.SoundFactory formats/auto_create_cue VERIFIED
    _UNAME = "SoundFactory"
    _PROPS = {"formats": lambda: list(_sim.soundfactory_formats), "auto_create_cue": True}


# ===========================================================================
# Asset registry and editor asset library
# ===========================================================================

def _norm_obj(path):
    path = str(path)
    if "." not in path.rsplit("/", 1)[-1]:
        path = "%s.%s" % (path, path.rsplit("/", 1)[-1])
    return path


class AssetRegistry(_Object):      # facts: unreal.AssetRegistry VERIFIED
    _UNAME = "AssetRegistry"
    _PROPS = {}

    def is_loading_assets(self):   # facts: AssetRegistry.is_loading_assets VERIFIED
        return _sim.registry_loading_ticks > 0

    def wait_for_completion(self):   # facts: AssetRegistry.wait_for_completion VERIFIED
        _sim.wait_for_completion_calls += 1
        _sim.registry_loading_ticks = 0

    def scan_paths_synchronous(self, paths, force_rescan=False, ignore_deny_list_scan_filters=False):
        # facts: AssetRegistry.scan_paths_synchronous VERIFIED
        _sim.scan_calls.append([str(p) for p in paths])
        for p in paths:
            for obj in _sim.assets_under(p):
                _sim.assets[obj]._visible = True

    def get_assets_by_path(self, package_path, recursive=False, include_only_on_disk_assets=False):
        # facts: AssetRegistry.get_assets_by_path VERIFIED. Simplification: assets created in memory
        # show up one tick later (or at once after a scan), even though the 5.8 docs say UObjects
        # are included when include_only_on_disk_assets=False. Stricter than the doc, on purpose.
        base = str(package_path).rstrip("/")
        out = []
        for obj_path, a in sorted(_sim.assets.items()):
            if not a._visible:
                continue
            pkg = obj_path.split(".", 1)[0]
            folder = pkg.rsplit("/", 1)[0]
            if folder == base or (recursive and folder.startswith(base + "/")):
                fields = dict(package_name=_Name(pkg), package_path=_Name(folder),
                              asset_name=_Name(pkg.rsplit("/", 1)[-1]),
                              asset_class_path=TopLevelAssetPath(package_name=_Name("/Script/Engine"),
                                                                 asset_name=_Name(a._CLASS)),
                              asset_class=_Name(a._CLASS))
                for key in list(fields):          # simulate older/newer engines lacking a field
                    if ("AssetData", key) in _sim.missing_props:
                        del fields[key]
                out.append(AssetData(**fields))
        return out


_REGISTRY = AssetRegistry()


class AssetRegistryHelpers(object):   # facts: unreal.AssetRegistryHelpers VERIFIED
    @staticmethod
    def get_asset_registry():      # facts: AssetRegistryHelpers.get_asset_registry VERIFIED
        return _REGISTRY


class EditorAssetLibrary(object):  # facts: unreal.EditorAssetLibrary VERIFIED
    @staticmethod
    def does_asset_exist(asset_path):          # facts: does_asset_exist VERIFIED
        return _norm_obj(asset_path) in _sim.assets

    @staticmethod
    def does_directory_exist(directory_path):  # facts: does_directory_exist VERIFIED
        d = str(directory_path).rstrip("/")
        return d in _sim.dirs or bool(_sim.assets_under(d))

    @staticmethod
    def make_directory(directory_path):        # facts: make_directory VERIFIED
        _sim.dirs.add(str(directory_path).rstrip("/"))
        return True

    @staticmethod
    def delete_directory(directory_path):      # facts: delete_directory VERIFIED (force delete)
        d = str(directory_path).rstrip("/")
        if d in _sim.fail_delete_dirs:
            return False
        for p in _sim.assets_under(d):
            del _sim.assets[p]
            _sim.deleted.append(p)
        _sim.dirs.discard(d)
        return True

    @staticmethod
    def delete_asset(asset_path_to_delete):    # facts: delete_asset VERIFIED
        p = _norm_obj(asset_path_to_delete)
        if p in _sim.assets:
            del _sim.assets[p]
            _sim.deleted.append(p)
            return True
        return False

    @staticmethod
    def load_asset(asset_path):                # facts: load_asset VERIFIED
        _sim.load_calls.append(_norm_obj(asset_path))
        return _sim.assets.get(_norm_obj(asset_path))

    @staticmethod
    def save_directory(directory_path, only_if_is_dirty=True, recursive=True):   # facts: save_directory VERIFIED
        _sim.saved_dirs.append(str(directory_path))
        for p in _sim.assets_under(str(directory_path)):
            _sim.assets[p]._dirty = False
        return True

    @staticmethod
    def save_loaded_asset(asset_to_save, only_if_is_dirty=True):   # facts: save_loaded_asset VERIFIED
        asset_to_save._dirty = False
        return True


class EditorLoadingAndSavingUtils(object):   # facts: unreal.EditorLoadingAndSavingUtils VERIFIED
    @staticmethod
    def save_dirty_packages(save_map_packages, save_content_packages):   # facts: save_dirty_packages VERIFIED
        for a in _sim.assets.values():
            a._dirty = False
        return True


class StaticMeshEditorSubsystem(_Object):    # facts: unreal.StaticMeshEditorSubsystem VERIFIED
    _UNAME = "StaticMeshEditorSubsystem"
    _PROPS = {}

    def remove_collisions(self, static_mesh):      # facts: remove_collisions VERIFIED
        had = static_mesh._collision
        static_mesh._collision = False
        return had

    def get_nanite_settings(self, static_mesh):    # facts: get_nanite_settings VERIFIED
        return MeshNaniteSettings(enabled=static_mesh._nanite)

    def set_nanite_settings(self, static_mesh, nanite_settings, apply_changes=True):   # facts: set_nanite_settings VERIFIED
        static_mesh._nanite = bool(nanite_settings.get_editor_property("enabled"))


_SMES = StaticMeshEditorSubsystem()


# ===========================================================================
# Import simulation
# ===========================================================================

def _read_glb(path):
    """Minimal glTF reader: material names in slot order, UE-space bounds (cm), triangles."""
    try:
        with open(path, "rb") as fh:
            data = fh.read()
        magic, _ver, _length = struct.unpack_from("<4sII", data, 0)
        if magic != b"glTF":
            raise ValueError("not a GLB")
        clen, ctype = struct.unpack_from("<II", data, 12)
        gltf = json.loads(data[20:20 + clen].decode("utf-8"))
    except Exception:
        return {"mesh_name": None, "slots": ["opaque"], "bmin": (-50.0, -50.0, 0.0),
                "bmax": (50.0, 50.0, 100.0), "tris": 12, "images": 0}
    mats = [m.get("name") or "material%d" % i for i, m in enumerate(gltf.get("materials") or [])]
    emissive = {}
    for i, m in enumerate(gltf.get("materials") or []):
        ext = (m.get("extensions") or {}).get("KHR_materials_emissive_strength")
        if isinstance(ext, dict) and "emissiveStrength" in ext:
            emissive[mats[i]] = float(ext["emissiveStrength"])
    slots, lo, hi, tris = [], [1e30] * 3, [-1e30] * 3, 0
    acc = gltf.get("accessors") or []
    meshes = gltf.get("meshes") or []
    for mesh in meshes:
        for prim in mesh.get("primitives") or []:
            mi = prim.get("material")
            name = mats[mi] if mi is not None and mi < len(mats) else "None"
            if name not in slots:
                slots.append(name)
            pos = acc[prim["attributes"]["POSITION"]]
            for i in range(3):
                lo[i] = min(lo[i], pos["min"][i])
                hi[i] = max(hi[i], pos["max"][i])
            if "indices" in prim:
                tris += acc[prim["indices"]]["count"] // 3
            else:
                tris += pos["count"] // 3
    # glTF (x, y up, z) -> UE cm: U = 100 * (g.x, g.z, g.y)   (TECH_SPEC §3)
    bmin = (100.0 * lo[0], 100.0 * lo[2], 100.0 * lo[1])
    bmax = (100.0 * hi[0], 100.0 * hi[2], 100.0 * hi[1])
    images = gltf.get("images") or []
    return {"mesh_name": meshes[0].get("name") if meshes else None, "slots": slots or ["None"],
            "bmin": bmin, "bmax": bmax, "tris": tris, "images": len(images),
            "image_names": [im.get("name") or "" for im in images], "emissive": emissive}


def _is_skinned(path):
    """A GLB with a skin (body stage 2)."""
    try:
        with open(path, "rb") as fh:
            data = fh.read()
        clen, _ctype = struct.unpack_from("<II", data, 12)
        return bool(json.loads(data[20:20 + clen].decode("utf-8")).get("skins"))
    except Exception:
        return False


def _stem(path):
    return os.path.splitext(os.path.basename(str(path)))[0]


def _hit(table, strategy, stem):
    s = table.get(strategy) or set()
    return "*" in s or stem in s


def _mesh_layout_paths(dest, stem):
    """(mesh folder, materials folder, textures folder) for the simulated layout."""
    if _sim.mesh_layout == "flat":
        return dest, dest, dest
    if _sim.mesh_layout != "ue58":
        raise ValueError("unknown _sim.mesh_layout %r" % (_sim.mesh_layout,))
    base = "%s/%s" % (dest, stem)           # Interchange adds a folder named after the file
    return base + "/StaticMeshes", base + "/Materials", base + "/Textures"


def _create_mesh_assets(filename, dest, strategy, override):
    stem = _stem(filename)
    info = _read_glb(filename)
    created = []
    mesh_dir, mat_dir, tex_dir = _mesh_layout_paths(dest, stem)
    flat = _sim.mesh_layout == "flat"
    # Real 5.8.4 (REPORT.md R3.3): the parent of every imported instance is engine plugin content,
    # itself a material instance, not ours (never placed in the project's asset registry here).
    parent = _MaterialInstanceConstant()
    parent._path = "/InterchangeAssets/gltf/MaterialInstances/MI_Default_Opaque.MI_Default_Opaque"
    mis = []
    for slot in info["slots"]:
        # Real 5.8.4: one material per glTF material, named after it (no prefix).
        name = ("MI_%s" % slot) if flat else slot
        bpo = MaterialInstanceBasePropertyOverrides(override_usage_flags=IMPORTED_OVERRIDE_USAGE_FLAGS,
                                                    usage_flags=IMPORTED_USAGE_FLAGS)
        # round 5: KHR_materials_emissive_strength arrives as the scalar EmissiveStrength on the instance
        scalars = [ScalarParameterValue(parameter_info=MaterialParameterInfo(name=_Name("EmissiveStrength")),
                                        parameter_value=info["emissive"][slot])] if slot in info.get("emissive", {}) else []
        mi = _MaterialInstanceConstant(parent=parent, base_property_overrides=bpo,
                                       scalar_parameter_values=scalars)._place("%s/%s.%s" % (mat_dir, name, name))
        mis.append(mi)
        created.append(mi._path)
    for i in range(info["images"]):
        # Real 5.8.4: textures named after the glTF image names (cal_board_basecolor, ...).
        names = info.get("image_names") or []
        name = ("T_%s_%d" % (stem, i)) if flat else (names[i] if i < len(names) and names[i]
                                                       else "%s_%d" % (stem, i))
        t = _Texture2D()._place("%s/%s.%s" % (tex_dir, name, name))
        created.append(t._path)
    if stem in _sim.no_static_mesh:
        return created
    name = _sim.rename.get(stem, stem)
    mesh = StaticMesh()._place("%s/%s.%s" % (mesh_dir, name, name))
    mesh.set_editor_property("static_materials", [
        StaticMaterial(material_interface=mis[i], material_slot_name=_Name(s), imported_material_slot_name=_Name(s))
        for i, s in enumerate(info["slots"])])
    mesh._bmin, mesh._bmax, mesh._tris = info["bmin"], info["bmax"], info["tris"]
    if stem in _sim.bounds_override:
        mesh._bmin, mesh._bmax = _sim.bounds_override[stem]
    mesh._nanite = _sim.default_nanite and not override
    mesh._collision = not override
    created.append(mesh._path)
    if stem in _sim.extra_mesh:
        small = StaticMesh()._place("%s/%s_Part.%s_Part" % (mesh_dir, name, name))
        small._tris = 1
        created.append(small._path)
    return created


def _create_skeletal_assets(filename, dest):
    """A skinned figure as rounds 7 and 11 saw Interchange import one (FBX: all in the destination folder: <stem>
    SkeletalMesh, <stem>_Skeleton, <stem>_PhysicsAsset, one material instance per material, the textures). A skinned
    GLB is assumed to land the same way (not seen on a real engine)."""
    stem = _stem(filename)
    ext = os.path.splitext(filename)[1].lower().lstrip(".")
    created = []
    parent = _MaterialInstanceConstant()
    parent._path = "/InterchangeAssets/gltf/MaterialInstances/MI_Default_Opaque.MI_Default_Opaque"
    mi = _MaterialInstanceConstant(parent=parent)._place("%s/tripo_material.tripo_material" % dest)
    created.append(mi._path)
    for name in ("Color_body", "NormalGL_body") + (("ORM_body",) if ext == "glb" else ()):
        created.append(_Texture2D()._place("%s/%s.%s" % (dest, name, name))._path)
    if ext in _sim.no_skeletal_ext:
        return created
    skel = Skeleton()._place("%s/%s_Skeleton.%s_Skeleton" % (dest, stem, stem))
    created.append(skel._path)
    mesh = SkeletalMesh(skeleton=skel)._place("%s/%s.%s" % (dest, stem, stem))
    mesh._bones = _sim.body_bones
    created.append(mesh._path)
    created.append(_PhysicsAsset()._place("%s/%s_PhysicsAsset.%s_PhysicsAsset" % (dest, stem, stem))._path)
    return created


def _create_sound(filename, dest):
    stem = _stem(filename)
    name = _sim.rename.get(stem, stem)
    wave = SoundWave()._place("%s/%s.%s" % (dest, name, name))
    return [wave._path]


def _schedule(strategy, fn):
    delay = _sim.delay.get(strategy, 0)
    if delay <= 0:
        return fn()
    _sim.pending.append({"ticks": delay, "fn": fn})
    return []


class AssetImportTask(_Object):    # facts: unreal.AssetImportTask (all listed properties) VERIFIED
    _UNAME = "AssetImportTask"
    _PROPS = {"filename": "", "destination_path": "", "destination_name": "", "automated": False,
              "replace_existing": False, "replace_existing_settings": False, "save": False, "async_": False,
              "factory": None, "options": None, "imported_object_paths": list, "result": list}
    _READONLY = ("imported_object_paths", "result")


class AssetTools(_Object):         # facts: unreal.AssetTools VERIFIED
    _UNAME = "AssetTools"
    _PROPS = {}

    def import_asset_tasks(self, import_tasks):    # facts: AssetTools.import_asset_tasks VERIFIED
        for task in import_tasks:
            v = task._values
            if not v["automated"]:
                _sim.dialogs += 1                   # a real editor would show the import dialog
            filename, dest = v["filename"], v["destination_path"].rstrip("/")
            stem = _stem(filename)
            ext = os.path.splitext(filename)[1].lower().lstrip(".")
            override = v["options"] is not None
            strategy = "assettools_override" if override else "assettools_default"
            _sim.import_calls.append((strategy, stem))
            if _hit(_sim.raise_in, strategy, stem):
                raise RuntimeError("simulated importer crash for %s" % stem)
            if _sim.pump_during_import:
                _sim._call_callbacks(0.0)           # the editor pumps Slate while importing
            if not os.path.isfile(filename):
                continue
            if _hit(_sim.never_complete, strategy, stem):
                continue
            if ext == "fbx" or (ext == "glb" and _is_skinned(filename)):
                fn = (lambda f=filename, d=dest: _create_skeletal_assets(f, d))
            elif ext == "glb":
                fn = (lambda f=filename, d=dest, o=override, s=strategy: _create_mesh_assets(f, d, s, o))
            elif ext in ("wav", "ogg"):
                fac = v["factory"]
                if isinstance(fac, SoundFactory):
                    allowed = [x.split(";")[0].lower() for x in fac._values["formats"]]
                    if ext not in allowed:
                        continue                    # factory cannot import -> nothing created
                elif ext not in _sim.default_audio_exts:
                    continue
                if stem in _sim.bad_audio:
                    continue                        # undecodable file: nothing created
                fn = (lambda f=filename, d=dest: _create_sound(f, d))
            else:
                continue
            created = _schedule(strategy, fn)
            if not _sim.no_import_hints:
                task._values["imported_object_paths"] = [p.split(".")[0] for p in created]

    def create_asset(self, asset_name, package_path, asset_class, factory, calling_context="None"):
        # facts: AssetTools.create_asset VERIFIED (overwrite_existing not passed: recent versions only)
        path = "%s/%s.%s" % (str(package_path).rstrip("/"), asset_name, asset_name)
        if path in _sim.assets:
            _sim.dialogs += 1                       # the real editor may ask "overwrite?"
            return None
        if asset_name in _sim.fail_create:
            return None
        if asset_class is Material and isinstance(factory, MaterialFactoryNew):
            return Material()._place(path)
        if asset_class is _MaterialInstanceConstant and isinstance(factory, MaterialInstanceConstantFactoryNew):
            return _MaterialInstanceConstant()._place(path)   # pass K: the cards' fallback instances
        raise AttributeError("fake create_asset supports only Material + MaterialFactoryNew, MIC + its factory")


_TOOLS = AssetTools()


class AssetToolsHelpers(object):   # facts: unreal.AssetToolsHelpers VERIFIED
    @staticmethod
    def get_asset_tools():         # facts: AssetToolsHelpers.get_asset_tools VERIFIED
        return _TOOLS


# --- Interchange ----------------------------------------------------------

class InterchangeGenericCommonMeshesProperties(_Object):   # facts: unreal.InterchangeGenericCommonMeshesProperties VERIFIED
    _UNAME = "InterchangeGenericCommonMeshesProperties"
    _PROPS = {"force_all_mesh_as_type": InterchangeForceMeshType.IFMT_NONE,
              "vertex_color_import_option": InterchangeVertexColorImportOption.IVCIO_REPLACE,
              "recompute_normals": True, "recompute_tangents": True, "compute_weighted_normals": False,
              "remove_degenerates": True, "import_lods": True, "keep_sections_separate": False}


class InterchangeGenericMeshPipeline(_Object):   # facts: unreal.InterchangeGenericMeshPipeline VERIFIED
    _UNAME = "InterchangeGenericMeshPipeline"
    _PROPS = {"import_static_meshes": True, "combine_static_meshes": False, "combine_static_meshes_behavior": None,
              "collision": True, "import_collision": True, "build_nanite": True, "generate_lightmap_u_vs": True,
              "build_reversed_index_buffer": True, "distance_field_resolution_scale": 1.0,
              "generate_distance_field_as_if_two_sided": False}


class InterchangeGenericTexturePipeline(_Object):   # facts: unreal.InterchangeGenericTexturePipeline VERIFIED
    _UNAME = "InterchangeGenericTexturePipeline"
    _PROPS = {"import_textures": True, "detect_normal_map_texture": True, "allow_non_power_of_two": False}


class InterchangeGenericMaterialPipeline(_Object):   # facts: unreal.InterchangeGenericMaterialPipeline VERIFIED
    _UNAME = "InterchangeGenericMaterialPipeline"
    _PROPS = {"import_materials": True,
              "material_import": InterchangeMaterialImportOption.IMPORT_AS_MATERIALS,
              "parent_material": None, "create_material_instance_for_parent": False,
              "search_location": InterchangeMaterialSearchLocation.ALL_ASSETS,
              "texture_pipeline": InterchangeGenericTexturePipeline}


class InterchangeGenericAssetsPipeline(_Object):   # facts: unreal.InterchangeGenericAssetsPipeline VERIFIED
    _UNAME = "InterchangeGenericAssetsPipeline"
    _PROPS = {"use_source_name_for_asset": False, "asset_name": "", "asset_type_sub_folders": True,
              "import_offset_uniform_scale": 1.0,
              "common_meshes_properties": InterchangeGenericCommonMeshesProperties,
              "mesh_pipeline": InterchangeGenericMeshPipeline,
              "material_pipeline": InterchangeGenericMaterialPipeline}


class InterchangePipelineStackOverride(_Object):   # facts: unreal.InterchangePipelineStackOverride VERIFIED
    _UNAME = "InterchangePipelineStackOverride"
    _PROPS = {"override_pipelines": list}

    def add_pipeline(self, pipeline_base):         # facts: InterchangePipelineStackOverride.add_pipeline VERIFIED
        self._values["override_pipelines"].append(SoftObjectPath(pipeline_base.get_path_name()))


class _InterchangeSourceData(_Object):   # returned by create_source_data; never named by the package
    _UNAME = "InterchangeSourceData"
    _PROPS = {}


class InterchangeManager(_Object):   # facts: unreal.InterchangeManager VERIFIED
    _UNAME = "InterchangeManager"
    _PROPS = {}

    @staticmethod
    def get_interchange_manager_scripted():        # facts: get_interchange_manager_scripted VERIFIED
        return _INTERCHANGE

    @staticmethod
    def create_source_data(file_name):             # facts: create_source_data VERIFIED (static)
        s = _InterchangeSourceData()
        s._file = str(file_name)
        return s

    def can_translate_source_data(self, source_data, scene_import_only=False):   # facts: can_translate_source_data VERIFIED
        return os.path.splitext(source_data._file)[1].lower() in (".glb", ".gltf", ".fbx", ".obj")

    def scripted_import_asset_async(self, content_path, source_data, import_asset_parameters):
        # facts: InterchangeManager.scripted_import_asset_async VERIFIED (True = started)
        strategy = "interchange_async"
        stem = _stem(source_data._file)
        _sim.import_calls.append((strategy, stem))
        if not import_asset_parameters.get_editor_property("is_automated"):
            _sim.dialogs += 1
        if _hit(_sim.raise_in, strategy, stem):
            raise RuntimeError("simulated Interchange failure for %s" % stem)
        if _hit(_sim.never_complete, strategy, stem):
            return True
        dest = str(content_path).rstrip("/")
        f = source_data._file
        _schedule(strategy, lambda: _create_mesh_assets(f, dest, strategy, True))
        return True


_INTERCHANGE = InterchangeManager()


# ===========================================================================
# Material editing
# ===========================================================================

class _MaterialExpression(_Object):
    _INPUTS = ()
    _OUTPUTS = ("",)


class MaterialExpressionTextureCoordinate(_MaterialExpression):   # facts: unreal.MaterialExpressionTextureCoordinate VERIFIED
    _UNAME = "MaterialExpressionTextureCoordinate"
    _PROPS = {"coordinate_index": 0, "u_tiling": 1.0, "v_tiling": 1.0}


class MaterialExpressionSubtract(_MaterialExpression):   # facts: unreal.MaterialExpressionSubtract VERIFIED (inputs A,B)
    _UNAME = "MaterialExpressionSubtract"
    _PROPS = {"const_a": 1.0, "const_b": 1.0}
    _INPUTS = ("A", "B")


class MaterialExpressionMultiply(_MaterialExpression):   # facts: unreal.MaterialExpressionMultiply VERIFIED (inputs A,B)
    _UNAME = "MaterialExpressionMultiply"
    _PROPS = {"const_a": 0.0, "const_b": 1.0}
    _INPUTS = ("A", "B")


class MaterialExpressionDotProduct(_MaterialExpression):   # facts: unreal.MaterialExpressionDotProduct VERIFIED (inputs A,B)
    _UNAME = "MaterialExpressionDotProduct"
    _PROPS = {}
    _INPUTS = ("A", "B")


class MaterialExpressionOneMinus(_MaterialExpression):   # facts: unreal.MaterialExpressionOneMinus VERIFIED (single input)
    _UNAME = "MaterialExpressionOneMinus"
    _PROPS = {}
    _INPUTS = ("Input",)


class MaterialExpressionSaturate(_MaterialExpression):   # facts: unreal.MaterialExpressionSaturate VERIFIED (single input)
    _UNAME = "MaterialExpressionSaturate"
    _PROPS = {}
    _INPUTS = ("Input",)


class MaterialExpressionPower(_MaterialExpression):   # facts: unreal.MaterialExpressionPower VERIFIED (inputs Base,Exp UNSURE)
    _UNAME = "MaterialExpressionPower"
    _PROPS = {"const_exponent": 2.0}
    _INPUTS = ("Base", "Exp")


class MaterialExpressionScalarParameter(_MaterialExpression):   # facts: unreal.MaterialExpressionScalarParameter VERIFIED
    _UNAME = "MaterialExpressionScalarParameter"
    _PROPS = {"parameter_name": _Name("None"), "default_value": 0.0,
              "use_custom_primitive_data": False, "primitive_data_index": 0}


class MaterialExpressionTextureSampleParameter2D(_MaterialExpression):
    # facts: unreal.MaterialExpressionTextureSampleParameter2D VERIFIED (parameter_name, texture, sampler_type);
    # its pins are UNSURE there: "" = RGB, then R G B A RGBA (pass K)
    _UNAME = "MaterialExpressionTextureSampleParameter2D"
    _PROPS = {"parameter_name": _Name("None"), "texture": None, "sampler_type": None}
    _INPUTS = ("UVs",)
    _OUTPUTS = ("", "R", "G", "B", "A", "RGBA")


class MaterialExpressionVectorParameter(_MaterialExpression):   # facts: unreal.MaterialExpressionVectorParameter VERIFIED
    _UNAME = "MaterialExpressionVectorParameter"
    _PROPS = {"parameter_name": _Name("None"), "default_value": lambda: LinearColor(1.0, 1.0, 1.0, 1.0)}
    _OUTPUTS = ("", "R", "G", "B", "A")


class MaterialEditingLibrary(object):   # facts: unreal.MaterialEditingLibrary VERIFIED
    @staticmethod
    def create_material_expression(material, expression_class, node_pos_x=0, node_pos_y=0):
        # facts: create_material_expression VERIFIED
        if not (isinstance(material, Material) and isinstance(expression_class, type)
                and issubclass(expression_class, _MaterialExpression)):
            raise TypeError("bad arguments to create_material_expression")
        e = expression_class()
        e._material = material
        material._expressions.append(e)
        return e

    @staticmethod
    def get_material_expression_input_names(material_expression):   # facts: get_material_expression_input_names VERIFIED
        return list(material_expression._INPUTS)

    @staticmethod
    def get_material_expression_output_names(material_expression):  # facts: get_material_expression_output_names VERIFIED
        return list(material_expression._OUTPUTS)

    @staticmethod
    def connect_material_expressions(from_expression, from_output_name, to_expression, to_input_name):
        # facts: connect_material_expressions VERIFIED ("" = first pin)
        if from_output_name not in from_expression._OUTPUTS:
            return False
        if not to_expression._INPUTS:
            return False
        pin = to_expression._INPUTS[0] if to_input_name == "" else to_input_name
        if pin not in to_expression._INPUTS:
            return False
        if from_expression._material is not to_expression._material:
            return False
        m = to_expression._material
        m._links = [l for l in m._links if not (l[2] is to_expression and l[3] == pin)]
        m._links.append((from_expression, from_output_name, to_expression, pin))
        return True

    @staticmethod
    def connect_material_property(from_expression, from_output_name, property_):
        # facts: connect_material_property VERIFIED (keyword property_)
        if not isinstance(property_, _EnumMember) or property_._enum != "MaterialProperty":
            return False
        if from_output_name not in from_expression._OUTPUTS:
            return False
        from_expression._material._outputs[property_._name] = (from_expression, from_output_name)
        return True

    @staticmethod
    def delete_all_material_expressions(material):   # facts: delete_all_material_expressions VERIFIED
        material._expressions = []
        material._links = []
        material._outputs = {}

    @staticmethod
    def layout_material_expressions(material):       # facts: layout_material_expressions VERIFIED
        return None

    @staticmethod
    def recompile_material(material):                # facts: recompile_material VERIFIED (None old / list 5.8)
        errs = _sim.compile_errors.get(material.get_name())
        if errs:
            return list(errs)
        return None if _sim.recompile_returns_none else []

    @staticmethod
    def set_material_instance_parent(instance, new_parent):   # facts: set_material_instance_parent VERIFIED (pass K)
        if not isinstance(instance, _MaterialInstanceConstant):
            raise TypeError("set_material_instance_parent needs a MaterialInstanceConstant")
        instance.set_editor_property("parent", new_parent)

    @staticmethod
    def set_material_instance_texture_parameter_value(instance, parameter_name, value, association=None):
        # facts: set_material_instance_texture_parameter_value VERIFIED (pass K)
        if not isinstance(instance, _MaterialInstanceConstant) or not isinstance(value, _Texture2D):
            raise TypeError("set_material_instance_texture_parameter_value: bad arguments")
        instance._texture_params = dict(getattr(instance, "_texture_params", {}))
        instance._texture_params[str(parameter_name)] = value
        instance._updated = False
        return True

    @staticmethod
    def set_material_instance_vector_parameter_value(instance, parameter_name, value, association=None):
        # facts: set_material_instance_vector_parameter_value VERIFIED (the integration's shell: ruling 30's emissive add)
        if not isinstance(instance, _MaterialInstanceConstant) or not isinstance(value, LinearColor):
            raise TypeError("set_material_instance_vector_parameter_value: bad arguments")
        instance._vector_params = dict(getattr(instance, "_vector_params", {}))
        instance._vector_params[str(parameter_name)] = value
        instance._updated = False
        return True

    @staticmethod
    def update_material_instance(instance):          # facts: MaterialEditingLibrary.update_material_instance VERIFIED
        if not isinstance(instance, _MaterialInstanceConstant):
            raise TypeError("update_material_instance needs a MaterialInstanceConstant")
        if instance.get_path_name() in _sim.fail_mi_update:
            raise RuntimeError("simulated update_material_instance failure for %s" % instance.get_path_name())
        _sim.mi_updates.append(instance.get_path_name())
        instance._updated = True

    @staticmethod
    def get_statistics(material):                    # facts: get_statistics VERIFIED
        return MaterialStatistics(num_pixel_shader_instructions=(40 if material._outputs else 0))

    @staticmethod
    def get_scalar_parameter_names(material):        # facts: get_scalar_parameter_names VERIFIED
        return MaterialEditingLibrary._params(material, MaterialExpressionScalarParameter,
                                              ["MetallicFactor", "RoughnessFactor", "EmissiveStrength"])

    @staticmethod
    def get_vector_parameter_names(material):        # facts: get_vector_parameter_names VERIFIED
        return MaterialEditingLibrary._params(material, MaterialExpressionVectorParameter,
                                              ["BaseColorFactor", "EmissiveFactor"])

    @staticmethod
    def get_texture_parameter_names(material):       # facts: get_texture_parameter_names VERIFIED
        return MaterialEditingLibrary._params(material, None, ["BaseColorTexture"])

    @staticmethod
    def _params(material, cls, mi_default):
        if isinstance(material, Material):
            if cls is None:
                return []
            return [_Name(e._values["parameter_name"]) for e in material._expressions if isinstance(e, cls)]
        return [_Name(n) for n in mi_default]


# ===========================================================================
# Test-only graph evaluator (lets tests check the glow falloff numerically)
# ===========================================================================

def _evaluate(material, property_name, uv):
    links = {}
    for f, _o, t, pin in material._links:
        links[(id(t), pin)] = f

    def vec(x):
        return x if isinstance(x, tuple) else (x,)

    def bin_op(a, b, op):
        a, b = vec(a), vec(b)
        if len(a) == 1:
            a = a * len(b)
        if len(b) == 1:
            b = b * len(a)
        r = tuple(op(x, y) for x, y in zip(a, b))
        return r[0] if len(r) == 1 else r

    def ev(e):
        def inp(pin, const_name=None):
            src = links.get((id(e), pin))
            if src is not None:
                return ev(src)
            return e._values[const_name]
        if isinstance(e, MaterialExpressionTextureCoordinate):
            return (float(uv[0]), float(uv[1]))
        if isinstance(e, MaterialExpressionSubtract):
            return bin_op(inp("A", "const_a"), inp("B", "const_b"), lambda x, y: x - y)
        if isinstance(e, MaterialExpressionMultiply):
            return bin_op(inp("A", "const_a"), inp("B", "const_b"), lambda x, y: x * y)
        if isinstance(e, MaterialExpressionDotProduct):
            return sum(vec(bin_op(inp("A"), inp("B"), lambda x, y: x * y)))
        if isinstance(e, MaterialExpressionOneMinus):
            return bin_op(1.0, inp("Input"), lambda x, y: x - y)
        if isinstance(e, MaterialExpressionSaturate):
            v = vec(inp("Input"))
            r = tuple(min(1.0, max(0.0, x)) for x in v)
            return r[0] if len(r) == 1 else r
        if isinstance(e, MaterialExpressionPower):
            ex = links.get((id(e), "Exp"))
            p = ev(ex) if ex is not None else e._values["const_exponent"]
            return bin_op(inp("Base"), p, lambda x, y: x ** y)
        if isinstance(e, MaterialExpressionScalarParameter):
            return float(e._values["default_value"])
        if isinstance(e, MaterialExpressionVectorParameter):
            c = e._values["default_value"]._values
            return (c["r"], c["g"], c["b"])
        raise ValueError("cannot evaluate %s" % type(e).__name__)

    expr, _out = material._outputs[property_name]
    return ev(expr)


_sim.evaluate = _evaluate
