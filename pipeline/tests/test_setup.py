# -*- coding: utf-8 -*-
"""End-to-end tests of the Unreal editor setup package against the strict fake.

Run:  /opt/sunturn/venv/bin/python pipeline/tests/test_setup.py
  or  python -m pytest pipeline/tests/test_setup.py   (if pytest is installed)

Nothing here touches Unreal; the fake `unreal` module (pipeline/tests/fake_unreal)
implements only API listed in docs/UE_API_FACTS.md and raises AttributeError on
anything else.
"""
import ast
import importlib
import io
import json
import os
import re
import shutil
import struct
import sys
import subprocess
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, "..", ".."))
PY_DIR = os.path.join(REPO, "Sunturn", "Content", "Python")
PKG_DIR = os.path.join(PY_DIR, "sunturn_setup")
FAKE_DIR = os.path.join(HERE, "fake_unreal")
CAL_DIR = os.path.join(REPO, "Sunturn", "SourceAssets", "meshes", "cal")
FACTS_JSON = os.path.join(REPO, "docs", "ue_api_facts.json")
SCRATCH = "/tmp/sunturn-setup"

sys.dont_write_bytecode = True        # keep Content/Python free of __pycache__

for p in (FAKE_DIR, PY_DIR):
    if p not in sys.path:
        sys.path.insert(0, p)

import unreal  # noqa: E402  (the fake)

SIM = unreal._sim
SUMMARY_RE = re.compile(r"Sunturn setup finished: (\d+) meshes, (\d+) sounds, (\d+) errors")


def _no_constants(name):
    raise ValueError("non-standard JSON constant %s (the C++ reader is a strict RFC 8259 parser)" % name)


def strict_json_loads(text):
    """json.loads as strict as Core/st_json: NaN / Infinity / -Infinity are rejected."""
    return json.loads(text, parse_constant=_no_constants)


# ---------------------------------------------------------------------------
# Fixtures
# ---------------------------------------------------------------------------

def _write_dummy_glb(path, materials, size=(1.0, 1.0, 1.0)):
    """A tiny valid GLB: one primitive per material, a box-ish bounds."""
    sx, sy, sz = size
    gltf = {"asset": {"version": "2.0"},
            "materials": [{"name": m} for m in materials],
            "accessors": [], "meshes": [{"name": os.path.splitext(os.path.basename(path))[0], "primitives": []}]}
    for i, _m in enumerate(materials):
        gltf["accessors"].append({"count": 3, "type": "VEC3", "componentType": 5126,
                                  "min": [-sx / 2, 0.0, -sz / 2], "max": [sx / 2, sy, sz / 2]})
        gltf["meshes"][0]["primitives"].append({"attributes": {"POSITION": i}, "material": i})
    js = json.dumps(gltf).encode("utf-8")
    js += b" " * ((4 - len(js) % 4) % 4)
    data = struct.pack("<4sII", b"glTF", 2, 12 + 8 + len(js)) + struct.pack("<II", len(js), 0x4E4F534A) + js
    with open(path, "wb") as fh:
        fh.write(data)


# the rework's generated street pieces, by country (set env, Gen/Env); pk_mem_* is the memory dungeons' (set mem, Gen/Mem)
GEN_ENV_PREFIXES = ("pk_ege_", "pk_kap_", "pk_jpn_", "pk_prg_", "pk_kzy_")


def _write_generated_glb(path, slots=("opaque",), size=(1.0, 1.0, 1.0)):
    """A tiny GLB as cozykit.ingest writes a generated piece: its slots, and per slot the generator's three pictures
    named <asset id>_<slot>_base / _orm / _normal (the glTF image names the importer gives the textures)."""
    _write_dummy_glb(path, list(slots), size)
    aid = os.path.splitext(os.path.basename(path))[0]
    with open(path, "rb") as fh:
        raw = fh.read()
    clen = struct.unpack_from("<I", raw, 12)[0]
    gltf = json.loads(raw[20:20 + clen].decode("utf-8"))
    gltf["images"] = [{"name": "%s_%s_%s" % (aid, s, kind)} for s in slots for kind in ("base", "orm", "normal")]
    js = json.dumps(gltf).encode("utf-8")
    js += b" " * ((4 - len(js) % 4) % 4)
    with open(path, "wb") as fh:
        fh.write(struct.pack("<4sII", b"glTF", 2, 12 + 8 + len(js)) + struct.pack("<II", len(js), 0x4E4F534A) + js)


def _cal_sidecars():
    out = {}
    if os.path.isdir(CAL_DIR):
        for name in sorted(os.listdir(CAL_DIR)):
            if name.endswith(".asset.json"):
                with io.open(os.path.join(CAL_DIR, name), encoding="utf-8") as fh:
                    d = json.load(fh)
                if os.path.isfile(os.path.join(CAL_DIR, d.get("file", ""))):
                    out[d["assetId"]] = d
    return out


CAL = _cal_sidecars()
USING_REAL_CAL = bool(CAL)


def _place_mesh(object_path, slots=("opaque",)):
    """A StaticMesh another tool imported (a townsperson, a hero building): in the project, listed by the registry."""
    mesh = unreal.StaticMesh()._place(object_path)
    mesh._visible = True
    mesh._dirty = False
    mesh._bmin = (-50.0, -50.0, 0.0)
    mesh._bmax = (50.0, 50.0, 100.0)
    mesh.set_editor_property("static_materials", [
        unreal.StaticMaterial(material_interface=None, material_slot_name=unreal._Name(s),
                              imported_material_slot_name=unreal._Name(s)) for s in slots])
    return mesh


def _entry(object_path, slots=("opaque",)):
    """The manifest entry another tool wrote for such a mesh."""
    return {"path": object_path, "slots": list(slots), "bounds_cm": [-50.0, -50.0, 0.0, 50.0, 50.0, 100.0]}


def _purge_modules():
    for name in list(sys.modules):
        if name == "sunturn_setup" or name.startswith("sunturn_setup.") or name == "init_unreal":
            del sys.modules[name]


class SetupTestBase(unittest.TestCase):
    def setUp(self):
        os.makedirs(SCRATCH, exist_ok=True)
        self.tmp = tempfile.mkdtemp(prefix="t_", dir=SCRATCH)
        # Windows-like project location with spaces and Turkish characters.
        self.project = os.path.join(self.tmp, "Kullanıcılar", "Ömer Çağrı", "Belgeler",
                                    "Unreal Projects", "Sunturn Oyun")
        engine = os.path.join(self.tmp, "Program Files", "Epic Games", "UE_5.8", "Engine", "Binaries", "Win64")
        os.makedirs(engine)
        SIM.reset(project_dir=self.project, engine_dir=engine)
        # engine content the setup reads (pass K: the card material's default picture)
        unreal._Texture2D()._place("/Engine/EngineResources/DefaultTexture.DefaultTexture")
        self._make_sources()
        _purge_modules()
        self.pkg = importlib.import_module("sunturn_setup")
        self.cfg = importlib.import_module("sunturn_setup.config")

    def tearDown(self):
        _purge_modules()
        shutil.rmtree(self.tmp, ignore_errors=True)

    # -- source tree --------------------------------------------------------
    def _make_sources(self):
        src = os.path.join(self.project, "SourceAssets")
        mesh_dir = os.path.join(src, "meshes", "cal")
        os.makedirs(mesh_dir)
        if USING_REAL_CAL:
            for aid, d in CAL.items():
                shutil.copyfile(os.path.join(CAL_DIR, d["file"]), os.path.join(mesh_dir, d["file"]))
            self.mesh_ids = sorted(CAL)
        else:   # colleague's calibration assets not there yet: temporary dummies
            self.mesh_ids = ["cal_axes", "cal_board", "cal_cube"]
            for aid in self.mesh_ids:
                _write_dummy_glb(os.path.join(mesh_dir, aid + ".glb"), ["opaque", "emit_test"])
        audio = os.path.join(src, "audio")
        files = {"sfx/sfx_click.wav": None, "sfx/sfx_bell.wav": None, "loops/loop_fire.wav": None,
                 "music/mus_theme.ogg": None, "ambience/amb_wind.ogg": None}
        for rel in files:
            path = os.path.join(audio, *rel.split("/"))
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "wb") as fh:
                fh.write(b"RIFF....WAVEfmt " + rel.encode("utf-8"))
        manifest = {"version": 1, "sounds": [
            {"id": "sfx_click", "loop": False}, {"id": "sfx_bell", "loop": False},
            {"id": "loop_fire", "loop": True}, {"id": "mus_theme", "loop": True}]}
        with io.open(os.path.join(audio, "audio_manifest.json"), "w", encoding="utf-8") as fh:
            json.dump(manifest, fh)
        self.audio_ids = ["amb_wind", "loop_fire", "mus_theme", "sfx_bell", "sfx_click"]
        os.makedirs(os.path.join(self.project, "Content", "Sunturn", "Data"))

    def path(self, *parts):
        return os.path.join(self.project, *parts)

    # -- running --------------------------------------------------------------
    def run_setup(self, force=False, dt=1.0 / 60.0, max_ticks=50000):
        started = self.pkg.run(force=force)
        self.assertTrue(started)
        used = SIM.run_until_idle(max_ticks=max_ticks, dt=dt)
        self.assertLess(used, max_ticks, "setup did not finish")
        self.assertEqual(SIM.callback_errors, [], "a tick callback raised")
        self.assertEqual(SIM.dialogs, 0, "something would have opened a dialog")
        self.assertEqual(SIM.progress_dialogs, 0, "a progress window would have popped up (first launch must be calm)")
        return self.manifest()

    def write_probe(self, ambience=None, ui_sounds=None):
        """A minimal Content/Sunturn/Data/probe.json (only the keys the setup reads)."""
        data = {"version": 1, "ambience": ambience or {}, "ui_sounds": ui_sounds or {}}
        with io.open(self.path("Content", "Sunturn", "Data", "probe.json"), "w", encoding="utf-8") as fh:
            json.dump(data, fh)

    def manifest(self):
        # Parsed as strictly as the C++ shell parses it (no NaN / Infinity).
        with io.open(self.path("Content", "Sunturn", "Data", "gen_manifest.json"), encoding="utf-8") as fh:
            return strict_json_loads(fh.read())

    def write_manifest(self, data=None, meshes=None, audio=None, errors=None):
        """gen_manifest.json as another tool (or a restored copy) left it: a whole manifest, or one made of the parts."""
        if data is None:
            data = {"version": 1, "engine_version": "5.8.4", "generated_at": "2026-12-01T22:00:00+00:00",
                    "meshes": meshes or {}, "audio": audio or {}, "enhancements": {}, "errors": errors or []}
        with io.open(self.path("Content", "Sunturn", "Data", "gen_manifest.json"), "w", encoding="utf-8") as fh:
            json.dump(data, fh, indent=2)

    def log_text(self):
        with io.open(self.path("Saved", "Logs", "SunturnSetup.log"), encoding="utf-8") as fh:
            return fh.read()

    def summary(self):
        m = SUMMARY_RE.findall(self.log_text())
        self.assertTrue(m, "summary line missing")
        return tuple(int(x) for x in m[-1])

    def assertValidManifest(self, m):
        problems = importlib.import_module("sunturn_setup.manifest").validate(m)
        self.assertEqual(problems, [])
        # body stage 2: "skeletal" only when a body was imported (BodyTests); every other manifest keeps these keys
        self.assertEqual(set(m) - {"skeletal"}, {"version", "engine_version", "generated_at", "meshes", "audio",
                                                 "enhancements", "errors"})
        for bid, e in m.get("skeletal", {}).items():
            self.assertTrue(e["path"].startswith("/Game/Sunturn/Gen/Body/%s/" % bid))
            self.assertIn(e["route"], ("fbx", "glb"))
        self.assertEqual(m["version"], 1)
        self.assertRegex(m["engine_version"], r"^\d+\.\d+\.\d+$")
        self.assertRegex(m["generated_at"], r"^\d{4}-\d\d-\d\dT\d\d:\d\d:\d\d")
        for aid, e in m["meshes"].items():
            self.assertEqual(set(e), {"path", "slots", "bounds_cm"})
            name = e["path"].rsplit("/", 1)[-1]
            pkg, obj = name.split(".")
            self.assertEqual(pkg, obj)
            root = ("/Game/Sunturn/Gen/Backdrops/" if aid.startswith("bkd_") else
                    "/Game/Sunturn/Gen/CombatFx/" if aid.startswith("pk_fx_") else
                    "/Game/Sunturn/Gen/Props/" if aid.startswith("pk_prop_") else
                    "/Game/Sunturn/Gen/Foes/" if aid.startswith("pk_foe_") or aid.startswith("pk_keeper") else
                    "/Game/Sunturn/Gen/Mem/" if aid.startswith("pk_mem_") else
                    "/Game/Sunturn/Gen/Env/" if aid.startswith(GEN_ENV_PREFIXES) else
                    "/Game/Sunturn/Gen/Kit/" if aid.startswith("pk_") else "/Game/Sunturn/Gen/Meshes/")
            self.assertTrue(e["path"].startswith(root + "%s/" % aid))
        for aid, e in m["audio"].items():
            self.assertEqual(set(e), {"path"})
            self.assertTrue(e["path"].startswith("/Game/Sunturn/Gen/Audio/"))


# ---------------------------------------------------------------------------
# Happy path and incremental behaviour
# ---------------------------------------------------------------------------

class HappyPathTests(SetupTestBase):
    def test_end_to_end(self):
        m = self.run_setup()
        self.assertValidManifest(m)
        self.assertEqual(sorted(m["meshes"]), self.mesh_ids)
        self.assertEqual(sorted(m["audio"]), self.audio_ids)
        self.assertEqual(m["errors"], [])
        self.assertEqual(m["engine_version"], "5.8.4")
        self.assertEqual(self.summary(), (len(self.mesh_ids), len(self.audio_ids), 0))
        # The summary is the last line, and the line before it tells a PIE player to press F5.
        lines = self.log_text().rstrip("\n").splitlines()
        self.assertRegex(lines[-1], SUMMARY_RE)
        self.assertIn("F5", lines[-2])
        # Slots and bounds come from the real asset (checked against the sidecars).
        for aid, d in CAL.items():
            e = m["meshes"][aid]
            self.assertEqual(sorted(e["slots"]), sorted(d["materials"]), aid)
            smin, smax = d["bounds"]["min"], d["bounds"]["max"]
            # S -> U: U = 100 * (S.x, -S.z, S.y)  (TECH_SPEC §3)
            want = [100 * smin[0], -100 * smax[2], 100 * smin[1], 100 * smax[0], -100 * smin[2], 100 * smax[1]]
            for got, exp in zip(e["bounds_cm"], want):
                self.assertAlmostEqual(got, exp, delta=1.0, msg="%s bounds %s vs %s" % (aid, e["bounds_cm"], want))
        # Meshes were cleaned up after the default-stack import.
        for aid, e in m["meshes"].items():
            mesh = unreal.EditorAssetLibrary.load_asset(e["path"])
            self.assertFalse(mesh._nanite, aid)
            self.assertFalse(mesh._collision, aid)
        # Loop flags: from the audio manifest, else from the folder name.
        loops = dict((aid, unreal.EditorAssetLibrary.load_asset(e["path"]).get_editor_property("looping"))
                     for aid, e in m["audio"].items())
        self.assertEqual(loops, {"amb_wind": True, "loop_fire": True, "mus_theme": True,
                                 "sfx_bell": False, "sfx_click": False})
        # Everything got saved.
        self.assertIn("/Game/Sunturn/Gen", SIM.saved_dirs)
        self.assertFalse(any(a._dirty for p, a in SIM.assets.items() if p.startswith("/Game/Sunturn/Gen/")))
        # State + details files exist and are UTF-8 JSON.
        for name in ("SunturnImportState.json", "SunturnSetupDetails.json"):
            with io.open(self.path("Saved", name), encoding="utf-8") as fh:
                json.load(fh)

    def test_enhancements(self):
        m = self.run_setup()
        enh = m["enhancements"]
        self.assertEqual(enh["glow"], {"ok": True, "path": "/Game/Sunturn/Gen/Materials/M_Sunturn_Glow.M_Sunturn_Glow"})
        self.assertEqual(enh["tint_opaque"]["ok"], True)
        # pass K: the backdrop cards' fallback material
        self.assertEqual(enh["card"], {"ok": True, "path": "/Game/Sunturn/Gen/Materials/M_Sunturn_Card.M_Sunturn_Card"})
        card = unreal.EditorAssetLibrary.load_asset(enh["card"]["path"])
        self.assertIs(card.get_editor_property("blend_mode"), unreal.BlendMode.BLEND_MASKED)
        self.assertIs(card.get_editor_property("shading_model"), unreal.MaterialShadingModel.MSM_UNLIT)
        self.assertEqual(card.get_editor_property("opacity_mask_clip_value"), 0.5)
        self.assertEqual(sorted(str(n) for n in unreal.MaterialEditingLibrary.get_scalar_parameter_names(card)),
                         ["EmissiveStrength"])
        self.assertEqual(sorted(str(n) for n in unreal.MaterialEditingLibrary.get_vector_parameter_names(card)),
                         ["EmissiveFactor"])
        self.assertEqual(card._outputs["MP_OPACITY_MASK"][1], "A")
        self.assertIn("MP_EMISSIVE_COLOR", card._outputs)
        for stub in ("wind_foliage", "water", "sky_dome", "particles", "painterly_post"):
            self.assertEqual(enh[stub], {"ok": False, "path": "", "note": "not built yet"})
        glow = unreal.EditorAssetLibrary.load_asset(enh["glow"]["path"])
        self.assertIs(glow.get_editor_property("blend_mode"), unreal.BlendMode.BLEND_ADDITIVE)
        self.assertIs(glow.get_editor_property("shading_model"), unreal.MaterialShadingModel.MSM_UNLIT)
        self.assertTrue(glow.get_editor_property("used_with_instanced_static_meshes"))
        self.assertEqual(sorted(str(n) for n in unreal.MaterialEditingLibrary.get_scalar_parameter_names(glow)),
                         ["Intensity"])
        self.assertEqual(sorted(str(n) for n in unreal.MaterialEditingLibrary.get_vector_parameter_names(glow)),
                         ["Color"])
        # Radial falloff: brightest in the centre, zero at the edges, symmetric.
        centre = SIM.evaluate(glow, "MP_EMISSIVE_COLOR", (0.5, 0.5))
        mid = SIM.evaluate(glow, "MP_EMISSIVE_COLOR", (0.75, 0.5))
        edge = SIM.evaluate(glow, "MP_EMISSIVE_COLOR", (1.0, 0.5))
        corner = SIM.evaluate(glow, "MP_EMISSIVE_COLOR", (0.0, 0.0))
        self.assertAlmostEqual(centre[0], 1.0 * 4.0, places=5)          # Color.r * Intensity
        self.assertGreater(mid[0], 0.0)
        self.assertLess(mid[0], centre[0])
        self.assertEqual(edge, (0.0, 0.0, 0.0))
        self.assertEqual(corner, (0.0, 0.0, 0.0))
        self.assertAlmostEqual(SIM.evaluate(glow, "MP_EMISSIVE_COLOR", (0.25, 0.5))[0], mid[0], places=6)
        tint = unreal.EditorAssetLibrary.load_asset(enh["tint_opaque"]["path"])
        self.assertIs(tint.get_editor_property("blend_mode"), unreal.BlendMode.BLEND_OPAQUE)
        self.assertEqual(SIM.evaluate(tint, "MP_ROUGHNESS", (0, 0)), 0.8)
        self.assertEqual(len(SIM.evaluate(tint, "MP_BASE_COLOR", (0, 0))), 3)

    def test_incremental_rerun_imports_nothing(self):
        first = self.run_setup()
        SIM.import_calls[:] = []
        n_assets = len(SIM.assets)
        second = self.run_setup()
        self.assertEqual(SIM.import_calls, [])
        self.assertEqual(len(SIM.assets), n_assets)
        self.assertEqual(first["meshes"], second["meshes"])
        self.assertEqual(first["audio"], second["audio"])
        self.assertEqual(first["enhancements"], second["enhancements"])
        self.assertIn("nothing to import", self.log_text())
        self.assertIn("enhancement glow up to date", self.log_text())
        self.assertTrue(os.path.isfile(self.path("Saved", "Logs", "SunturnSetup-prev.log")))

    def test_changed_file_is_reimported(self):
        self.run_setup()
        SIM.import_calls[:] = []
        target = self.mesh_ids[-1]
        with open(self.path("SourceAssets", "meshes", "cal", target + ".glb"), "ab") as fh:
            fh.write(b"\0\0\0\0")                       # bytes after the GLB end: new hash, same content
        with open(self.path("SourceAssets", "audio", "sfx", "sfx_bell.wav"), "ab") as fh:
            fh.write(b"x")
        m = self.run_setup()
        self.assertEqual(sorted(stem for _s, stem in SIM.import_calls), sorted([target, "sfx_bell"]))
        self.assertEqual(m["errors"], [])
        self.assertEqual(sorted(m["meshes"]), self.mesh_ids)
        self.assertIn("changed", self.log_text())

    def test_force_reimports_everything(self):
        self.run_setup()
        SIM.import_calls[:] = []
        m = self.run_setup(force=True)
        self.assertEqual(len(SIM.import_calls), len(self.mesh_ids) + len(self.audio_ids))
        self.assertEqual(m["errors"], [])
        self.assertEqual(sorted(m["meshes"]), self.mesh_ids)

    def test_asset_deleted_in_editor_is_reimported(self):
        m = self.run_setup()
        aid = self.mesh_ids[0]
        unreal.EditorAssetLibrary.delete_directory("/Game/Sunturn/Gen/Meshes/" + aid)
        SIM.import_calls[:] = []
        m2 = self.run_setup()
        self.assertEqual([s for _x, s in SIM.import_calls], [aid])
        self.assertEqual(m2["meshes"][aid]["slots"], m["meshes"][aid]["slots"])

    def test_removed_source_drops_entry_and_broken_manifest_recovers(self):
        self.run_setup()
        os.remove(self.path("SourceAssets", "audio", "sfx", "sfx_click.wav"))
        with io.open(self.path("Content", "Sunturn", "Data", "gen_manifest.json"), "w", encoding="utf-8") as fh:
            fh.write("{ broken")
        m = self.run_setup()
        self.assertValidManifest(m)
        self.assertNotIn("sfx_click", m["audio"])
        self.assertEqual(sorted(m["meshes"]), self.mesh_ids)     # rebuilt from the state records
        self.assertEqual(m["errors"], [])

    def test_paths_with_non_ascii_and_spaces(self):
        cfg = self.cfg.resolve_paths()
        self.assertEqual(os.path.normpath(cfg.project_dir), os.path.normpath(self.project))
        self.assertIn("Ömer Çağrı", cfg.manifest_path)
        self.run_setup()
        self.assertTrue(os.path.isfile(cfg.log_path))
        self.assertIn(u"Kullanıcılar", self.log_text())          # logged as UTF-8, no mojibake

    def test_status_and_double_start(self):
        self.assertTrue(self.pkg.run())
        self.assertFalse(self.pkg.run())                         # already running
        self.assertTrue(self.pkg.status()["running"])
        SIM.run_until_idle()
        st = self.pkg.status()
        self.assertEqual(st["phase"], "done")
        self.assertFalse(st["running"])
        self.assertRegex(st["summary"], SUMMARY_RE)

    def test_reentrant_tick_during_import(self):
        SIM.pump_during_import = True
        m = self.run_setup()
        self.assertEqual(m["errors"], [])
        self.assertEqual(len(SIM.import_calls), len(self.mesh_ids) + len(self.audio_ids))

    def test_async_completion_of_assettools_import(self):
        SIM.delay["assettools_default"] = 7                   # assets appear 7 ticks later
        m = self.run_setup()
        self.assertEqual(m["errors"], [])
        self.assertEqual(sorted(m["meshes"]), self.mesh_ids)
        self.assertEqual(sorted(m["audio"]), self.audio_ids)


# ---------------------------------------------------------------------------
# Failure modes
# ---------------------------------------------------------------------------

class FailureTests(SetupTestBase):
    def details(self):
        with io.open(self.path("Saved", "SunturnSetupDetails.json"), encoding="utf-8") as fh:
            return json.load(fh)

    def test_strategy_raises_then_next_strategy_works(self):
        aid = self.mesh_ids[0]
        SIM.raise_in["assettools_default"] = {aid}
        m = self.run_setup()
        self.assertEqual(m["errors"], [])
        self.assertEqual(self.details()["meshes"][aid]["strategy"], "assettools_override")
        self.assertIn("raised RuntimeError", self.log_text())

    def test_all_strategies_raise(self):
        aid = self.mesh_ids[1]
        for s in ("assettools_default", "assettools_override", "interchange_async"):
            SIM.raise_in[s] = {aid}
        m = self.run_setup()
        self.assertNotIn(aid, m["meshes"])
        self.assertEqual(len(m["errors"]), 1)
        self.assertIn(aid, m["errors"][0])
        self.assertIn("assettools_default: raised", m["errors"][0])
        self.assertIn("interchange_async: raised", m["errors"][0])
        self.assertEqual(self.summary(), (len(self.mesh_ids) - 1, len(self.audio_ids), 1))
        # Next run retries only the failed one and succeeds once the cause is gone.
        SIM.raise_in.clear()
        SIM.import_calls[:] = []
        m2 = self.run_setup()
        self.assertEqual([s for _x, s in SIM.import_calls], [aid])
        self.assertEqual(m2["errors"], [])
        self.assertIn(aid, m2["meshes"])

    def test_import_never_completes_then_interchange_async_succeeds(self):
        aid = self.mesh_ids[0]
        SIM.never_complete["assettools_default"] = {aid}
        SIM.never_complete["assettools_override"] = {aid}
        SIM.delay["interchange_async"] = 25
        m = self.run_setup(dt=0.5)
        self.assertEqual(m["errors"], [])
        self.assertEqual(self.details()["meshes"][aid]["strategy"], "interchange_async")
        self.assertIn("timed out", self.log_text())

    def test_import_never_completes_anywhere(self):
        aid = self.mesh_ids[0]
        for s in ("assettools_default", "assettools_override", "interchange_async"):
            SIM.never_complete[s] = {aid}
        m = self.run_setup(dt=0.5)
        self.assertNotIn(aid, m["meshes"])
        self.assertEqual(len(m["errors"]), 1)
        self.assertIn("timed out", m["errors"][0])
        self.assertIn("nothing appeared", m["errors"][0])

    def test_file_without_static_mesh(self):
        aid = self.mesh_ids[0]
        SIM.no_static_mesh = {aid}
        m = self.run_setup(dt=0.5)
        self.assertNotIn(aid, m["meshes"])
        self.assertEqual(len(m["errors"]), 1)
        self.assertIn("without a StaticMesh", m["errors"][0])
        # Leftovers of the failed attempts were cleaned between strategies: what is left is
        # the materials / textures of the last attempt only (no mesh, no duplicates).
        left = SIM.assets_under("/Game/Sunturn/Gen/Meshes/" + aid)
        self.assertTrue(left)
        self.assertTrue(all(SIM.assets[p]._CLASS in ("MaterialInstanceConstant", "Texture2D") for p in left))
        self.assertEqual(len(left), len(set(p.rsplit("/", 1)[-1] for p in left)))

    def test_created_names_differ_from_file_names(self):
        aid = self.mesh_ids[-1]
        SIM.rename = {aid: "SM_Imported_Thing", "sfx_bell": "SW_Bell_01"}
        SIM.extra_mesh = {aid}
        m = self.run_setup()
        self.assertEqual(m["meshes"][aid]["path"],
                         "/Game/Sunturn/Gen/Meshes/%s/%s/StaticMeshes/SM_Imported_Thing.SM_Imported_Thing" % (aid, aid))
        self.assertEqual(m["audio"]["sfx_bell"]["path"], "/Game/Sunturn/Gen/Audio/SW_Bell_01.SW_Bell_01")
        self.assertEqual(m["errors"], [])

    def test_created_names_differ_in_the_flat_layout(self):
        # The older flat layout (everything directly in the asset folder) still works.
        SIM.mesh_layout = "flat"
        aid = self.mesh_ids[-1]
        SIM.rename = {aid: "SM_Imported_Thing"}
        SIM.extra_mesh = {aid}
        m = self.run_setup()
        self.assertEqual(m["meshes"][aid]["path"],
                         "/Game/Sunturn/Gen/Meshes/%s/SM_Imported_Thing.SM_Imported_Thing" % aid)
        self.assertEqual(m["errors"], [])

    def test_ogg_not_supported(self):
        with open(self.path("SourceAssets", "audio", "ambience", "amb_rain.ogg"), "wb") as fh:
            fh.write(b"OggS rain")
        SIM.soundfactory_formats = ["wav;Wave Audio File"]
        SIM.default_audio_exts = ("wav",)
        m = self.run_setup(dt=0.5)
        oggs = ("amb_rain", "amb_wind", "mus_theme")
        for aid in oggs:
            self.assertNotIn(aid, m["audio"])
        self.assertEqual(len(m["errors"]), 3)
        self.assertTrue(all(".wav twin" in e for e in m["errors"]))
        self.assertIn("soundfactory: skipped", m["errors"][0])
        # Two .ogg files failed while SoundFactory does not list .ogg: the format itself is
        # unsupported, so the third is not tried (saves the timeouts on 40+ files).
        ogg_calls = [x for _s, x in SIM.import_calls if x in oggs]
        self.assertEqual(ogg_calls, ["amb_rain", "amb_wind"])
        self.assertIn("could not be imported", m["errors"][2])
        self.assertIn("mus_theme", m["errors"][2])

    def test_one_bad_ogg_does_not_disable_the_other_oggs(self):
        # F18: one undecodable .ogg must not silence every other .ogg of the run.
        SIM.bad_audio = {"amb_wind"}                     # the first .ogg in the queue
        m = self.run_setup(dt=0.5)
        self.assertNotIn("amb_wind", m["audio"])
        self.assertIn("mus_theme", m["audio"])
        self.assertEqual(len(m["errors"]), 1)
        self.assertIn("amb_wind", m["errors"][0])

    def test_one_bad_ogg_with_default_importer_only(self):
        # SoundFactory lacks .ogg but the default importer reads it: a single bad file
        # followed by a good one must not trip the breaker either.
        SIM.soundfactory_formats = ["wav;Wave Audio File"]
        SIM.default_audio_exts = ("wav", "ogg")
        SIM.bad_audio = {"amb_wind"}
        m = self.run_setup(dt=0.5)
        self.assertIn("mus_theme", m["audio"])
        self.assertEqual(len(m["errors"]), 1)

    def test_ogg_through_default_importer(self):
        SIM.soundfactory_formats = ["wav;Wave Audio File"]
        SIM.default_audio_exts = ("wav", "ogg")
        m = self.run_setup()
        self.assertEqual(m["errors"], [])
        self.assertEqual(self.details()["audio"]["mus_theme"]["strategy"], "assettools_default")

    def test_wav_twin_wins(self):
        twin = self.path("SourceAssets", "audio", "music", "mus_theme.wav")
        with open(twin, "wb") as fh:
            fh.write(b"RIFF twin")
        m = self.run_setup()
        self.assertEqual(m["errors"], [])
        self.assertIn(("assettools_default", "mus_theme"), [(s, x) for s, x in SIM.import_calls])
        self.assertIn("ignoring twin", self.log_text())

    def test_duplicate_mesh_id(self):
        other = self.path("SourceAssets", "meshes", "zzz")
        os.makedirs(other)
        shutil.copyfile(self.path("SourceAssets", "meshes", "cal", self.mesh_ids[0] + ".glb"),
                        os.path.join(other, self.mesh_ids[0] + ".glb"))
        m = self.run_setup()
        self.assertEqual(len(m["errors"]), 1)
        self.assertIn("appears twice", m["errors"][0])

    def test_folder_cannot_be_cleared(self):
        self.run_setup()
        aid = self.mesh_ids[0]
        SIM.fail_delete_dirs = {"/Game/Sunturn/Gen/Meshes/" + aid}
        m = self.run_setup(force=True)
        self.assertEqual(m["errors"], [])
        self.assertIn(aid, m["meshes"])
        self.assertIn("could not be cleared", json.dumps(self.details()["meshes"][aid]))

    def test_material_failure_is_isolated(self):
        SIM.compile_errors = {"M_Sunturn_Glow": ["[SM6] error X3004: undeclared identifier"]}
        m = self.run_setup()
        self.assertFalse(m["enhancements"]["glow"]["ok"])
        self.assertEqual(m["enhancements"]["glow"]["path"], "")
        self.assertTrue(m["enhancements"]["tint_opaque"]["ok"])
        self.assertEqual(len(m["errors"]), 1)
        self.assertIn("enhancement glow failed", m["errors"][0])
        self.assertEqual(sorted(m["meshes"]), self.mesh_ids)
        # Fixed next time: rebuilt in place (no create_asset over the existing one -> no dialog).
        SIM.compile_errors = {}
        m2 = self.run_setup()
        self.assertTrue(m2["enhancements"]["glow"]["ok"])
        self.assertEqual(m2["errors"], [])

    def test_create_asset_refused(self):
        SIM.fail_create = {"M_Sunturn_TintOpaque"}
        m = self.run_setup()
        self.assertFalse(m["enhancements"]["tint_opaque"]["ok"])
        self.assertTrue(m["enhancements"]["glow"]["ok"])

    def test_old_engine_asset_data_and_missing_pipeline_props(self):
        SIM.missing_props = {("AssetData", "asset_class_path"),
                             ("InterchangeGenericAssetsPipeline", "asset_type_sub_folders"),
                             ("ImportAssetParameters", "replace_existing")}
        SIM.recompile_returns_none = True
        SIM.raise_in["assettools_default"] = set(self.mesh_ids)    # meshes must go through Interchange
        SIM.raise_in["assettools_override"] = set(self.mesh_ids)
        m = self.run_setup(dt=0.5)
        self.assertEqual(m["errors"], [])
        self.assertEqual(sorted(m["meshes"]), self.mesh_ids)
        self.assertTrue(m["enhancements"]["glow"]["ok"])

    def test_user_cancel(self):
        SIM.cancel_after_frames = 2
        m = self.run_setup()
        self.assertTrue(any("cancelled" in e for e in m["errors"]))
        SIM.cancel_after_frames = None
        m2 = self.run_setup()
        self.assertEqual(m2["errors"], [])
        self.assertEqual(sorted(m2["audio"]), self.audio_ids)

    def test_failed_reimport_keeps_the_working_asset(self):
        # F21 (second part): a failed re-import must not drop an asset that still works.
        first = self.run_setup()
        aid = self.mesh_ids[0]
        SIM.fail_delete_dirs = {"/Game/Sunturn/Gen/Meshes/" + aid}     # old mesh stays in place
        for s in ("assettools_default", "assettools_override", "interchange_async"):
            SIM.raise_in[s] = {aid}
        m = self.run_setup(force=True)
        self.assertEqual(m["meshes"][aid], first["meshes"][aid])
        self.assertEqual(len(m["errors"]), 1)
        self.assertIn("kept the previous asset", self.log_text())

    def test_unreal_paths_fail_falls_back_to_package_location(self):
        cfg = self.cfg
        orig = unreal.Paths.project_dir
        try:
            unreal.Paths.project_dir = staticmethod(lambda: (_ for _ in ()).throw(RuntimeError("boom")))
            p = cfg.resolve_paths()
        finally:
            unreal.Paths.project_dir = orig
        self.assertEqual(os.path.normpath(p.project_dir), os.path.normpath(os.path.join(PY_DIR, "..", "..")))


# ---------------------------------------------------------------------------
# Interrupted runs, ordering, cost (findings F16, F17)
# ---------------------------------------------------------------------------

class ResumeAndCostTests(SetupTestBase):
    def _state_records(self):
        try:
            with io.open(self.path("Saved", "SunturnImportState.json"), encoding="utf-8") as fh:
                return json.load(fh)["files"]
        except (IOError, OSError, ValueError):
            return {}

    def test_interrupted_run_resumes_without_reimporting(self):
        # F16: the owner closes the editor in the middle of the first import.
        self.assertTrue(self.pkg.run())
        want = len(self.mesh_ids) + 2
        for _ in range(5000):
            SIM.tick()
            if len(self._state_records()) >= want:
                break
        done = sorted(r["id"] for r in self._state_records().values())
        self.assertGreaterEqual(len(done), want)
        self.assertLess(len(done), len(self.mesh_ids) + len(self.audio_ids))
        # "Close the editor": callbacks gone, Python state gone, no manifest on disk.
        SIM.callbacks.clear()
        _purge_modules()
        manifest_path = self.path("Content", "Sunturn", "Data", "gen_manifest.json")
        if os.path.exists(manifest_path):
            os.remove(manifest_path)
        self.pkg = importlib.import_module("sunturn_setup")
        SIM.import_calls[:] = []
        m = self.run_setup()
        again = sorted(x for _s, x in SIM.import_calls)
        self.assertEqual(sorted(set(again) & set(done)), [], "finished files were imported again")
        self.assertEqual(sorted(m["meshes"]), self.mesh_ids)
        self.assertEqual(sorted(m["audio"]), self.audio_ids)
        self.assertEqual(m["errors"], [])
        self.assertValidManifest(m)

    def test_mesh_is_saved_right_after_its_cleanup(self):
        # An interrupted run trusts meshes as they are on disk: collision / Nanite
        # clean-ups must already be saved when the mesh job finishes.
        self.assertTrue(self.pkg.run())
        mesh = None
        for _ in range(5000):
            SIM.tick()
            done = [r for r in self._state_records().values() if r["kind"] == "mesh"]
            if done:
                mesh = unreal.EditorAssetLibrary.load_asset(done[0]["path"])
                break
        SIM.callbacks.clear()
        self.assertIsNotNone(mesh)
        self.assertFalse(mesh._nanite)
        self.assertFalse(mesh._dirty, "mesh not saved after its clean-up")

    def test_probe_sounds_first_and_manifest_written_early(self):
        # F17: meshes, then the sounds probe.json plays, then the rest.
        self.write_probe(ambience={"day": "mus_theme", "night": "missing_id"}, ui_sounds={"select": "sfx_click"})
        self.assertTrue(self.pkg.run())
        manifest_path = self.path("Content", "Sunturn", "Data", "gen_manifest.json")
        early = None
        for _ in range(5000):
            SIM.tick()
            calls = [x for _s, x in SIM.import_calls]
            if early is None and os.path.exists(manifest_path):
                early = (list(calls), self.manifest())
            if not SIM.callbacks:
                break
        self.assertIsNotNone(early, "no manifest was ever written")
        calls_then, m_then = early
        self.assertEqual(sorted(m_then["meshes"]), self.mesh_ids)       # written right after the meshes
        self.assertLess(len(m_then["audio"]), len(self.audio_ids))       # ... before all sounds were done
        order = [x for _s, x in SIM.import_calls]
        self.assertEqual(order[:len(self.mesh_ids)], self.mesh_ids)
        self.assertEqual(order[len(self.mesh_ids):len(self.mesh_ids) + 2], ["mus_theme", "sfx_click"])
        self.assertEqual(sorted(self.manifest()["audio"]), self.audio_ids)
        self.assertEqual(self.manifest()["errors"], [])

    def test_audio_polls_do_not_rescan_the_audio_folder(self):
        # F17: no forced registry rescan of the flat audio folder per sound.
        def audio_scans():
            return [c for c in SIM.scan_calls if any(p.rstrip("/").endswith("/Gen/Audio") for p in c)]
        self.run_setup()                                   # the import task reports the paths
        self.assertEqual(audio_scans(), [])
        SIM.no_import_hints = True                         # ... and when it does not
        SIM.scan_calls[:] = []
        m = self.run_setup(force=True)
        self.assertEqual(sorted(m["audio"]), self.audio_ids)
        self.assertEqual(audio_scans(), [])

    def test_audio_found_without_hints_through_fallback_rescan(self):
        # If the engine reports no imported paths and the registry lists new assets only
        # after a scan, the occasional fallback rescan still finds every sound.
        SIM.no_import_hints = True
        SIM.registry_needs_scan = True
        m = self.run_setup()
        self.assertEqual(sorted(m["audio"]), self.audio_ids)
        self.assertEqual(m["errors"], [])

    def test_progress_line_every_few_seconds_during_a_long_wait(self):
        runner = importlib.import_module("sunturn_setup.runner")
        clock = {"t": 1000.0}

        def fake_now():
            clock["t"] += 0.05
            return clock["t"]
        orig = runner._now
        runner._now = fake_now
        try:
            aid = self.mesh_ids[0]
            SIM.never_complete["assettools_default"] = {aid}
            self.run_setup(dt=0.5)
        finally:
            runner._now = orig
        self.assertIn("still working on mesh %s" % self.mesh_ids[0], self.log_text())


# ---------------------------------------------------------------------------
# The shape a real Unreal Editor 5.8.4 produced (docs/handoff/pc_runs/2026-11-27)
# ---------------------------------------------------------------------------

class RealEngineShapeTests(SetupTestBase):
    def details(self):
        with io.open(self.path("Saved", "SunturnSetupDetails.json"), encoding="utf-8") as fh:
            return json.load(fh)

    def test_default_layout_is_the_one_seen_on_ue_5_8_4(self):
        m = self.run_setup()
        self.assertEqual(m["errors"], [])
        details = self.details()
        for aid in self.mesh_ids:
            base = "/Game/Sunturn/Gen/Meshes/%s/%s" % (aid, aid)
            self.assertEqual(m["meshes"][aid]["path"], "%s/StaticMeshes/%s.%s" % (base, aid, aid))
            # One material per glTF material, named after it, in Materials/.
            for slot in m["meshes"][aid]["slots"]:
                self.assertIn("%s/Materials/%s.%s" % (base, slot, slot), SIM.assets)
            # The default stack worked for every mesh (no fallback strategy needed).
            self.assertEqual(details["meshes"][aid]["strategy"], "assettools_default")
        if "cal_board" in CAL:
            self.assertEqual(m["meshes"]["cal_board"]["slots"], ["opaque", "emit_test", "foliage"])
            tex = sorted(p for p in SIM.assets_under("/Game/Sunturn/Gen/Meshes/cal_board/cal_board/Textures"))
            self.assertEqual(tex, ["/Game/Sunturn/Gen/Meshes/cal_board/cal_board/Textures/%s.%s" % (n, n)
                                   for n in ("cal_board_basecolor", "cal_board_leaf", "cal_board_mr")])
        # SoundFactory lists .ogg on 5.8.4, so every .ogg goes through it.
        self.assertIn("SoundFactory formats: wav, aif, aiff, ogg, flac, opus, mp3", self.log_text())
        for aid in self.audio_ids:
            self.assertEqual(details["audio"][aid]["strategy"], "soundfactory", aid)

    def test_changed_mesh_replaces_the_whole_asset_folder(self):
        self.run_setup()
        aid = self.mesh_ids[-1]
        folder = "/Game/Sunturn/Gen/Meshes/" + aid
        old = set(SIM.assets_under(folder))
        self.assertGreater(len(old), 1)
        # New content: a single, differently named material, no textures.
        _write_dummy_glb(self.path("SourceAssets", "meshes", "cal", aid + ".glb"), ["fresh_paint"])
        SIM.deleted[:] = []
        m = self.run_setup()
        self.assertEqual(m["errors"], [])
        self.assertEqual(m["meshes"][aid]["slots"], ["fresh_paint"])
        base = "%s/%s" % (folder, aid)
        self.assertEqual(sorted(SIM.assets_under(folder)),
                         sorted(["%s/StaticMeshes/%s.%s" % (base, aid, aid),
                                 "%s/Materials/fresh_paint.fresh_paint" % base]))
        self.assertEqual(sorted(SIM.deleted), sorted(old))          # every old asset, nothing else

    def test_slots_and_bounds_from_the_nested_mesh(self):
        m = self.run_setup()
        for aid, d in CAL.items():
            self.assertEqual(sorted(m["meshes"][aid]["slots"]), sorted(d["materials"]))
        for aid, e in m["meshes"].items():
            b = e["bounds_cm"]
            self.assertTrue(all(b[i] <= b[i + 3] for i in range(3)), aid)
            self.assertGreater(b[3] - b[0], 0.0, aid)


# ---------------------------------------------------------------------------
# Instanced-mesh usage on imported material instances (PC run Round 3, REPORT.md R3.3)
# ---------------------------------------------------------------------------

ISM_BIT = 1 << 7          # EMaterialUsage::MATUSAGE_InstancedStaticMeshes = 7 (MaterialInterface.h, 5.8.4)


class InstancingTests(SetupTestBase):
    def imported_mis(self):
        return sorted(p for p, a in SIM.assets.items()
                      if isinstance(a, unreal.MaterialInstanceConstant) and p.startswith("/Game/Sunturn/Gen/Meshes/"))

    def flags(self, path):
        bpo = SIM.assets[path].get_editor_property("base_property_overrides")
        return (bpo.get_editor_property("override_usage_flags"), bpo.get_editor_property("usage_flags"))

    def mesh_loads(self):
        return [p for p in SIM.load_calls if "/StaticMeshes/" in p]

    def state(self):
        with io.open(self.path("Saved", "SunturnImportState.json"), encoding="utf-8") as fh:
            return json.load(fh)

    def write_state(self, data):
        with io.open(self.path("Saved", "SunturnImportState.json"), "w", encoding="utf-8") as fh:
            json.dump(data, fh)

    def test_import_layout_and_parent_as_on_ue_5_8_4(self):
        m = self.run_setup()
        for aid in self.mesh_ids:
            for slot in m["meshes"][aid]["slots"]:
                path = "/Game/Sunturn/Gen/Meshes/%s/%s/Materials/%s.%s" % (aid, aid, slot, slot)
                mi = SIM.assets[path]
                self.assertIsInstance(mi, unreal.MaterialInstanceConstant)
                self.assertEqual(mi.get_editor_property("parent").get_path_name(),
                                 "/InterchangeAssets/gltf/MaterialInstances/MI_Default_Opaque.MI_Default_Opaque")
        # The struct fields are reached only through get/set_editor_property, like on 5.8.4.
        bpo = SIM.assets[self.imported_mis()[0]].get_editor_property("base_property_overrides")
        self.assertNotIn("usage_flags", dir(bpo))
        self.assertNotIn("override_usage_flags", dir(bpo))

    def test_flags_set_on_first_import(self):
        self.run_setup()
        mis = self.imported_mis()
        self.assertGreaterEqual(len(mis), len(self.mesh_ids))
        log = self.log_text()
        for p in mis:
            mask, flags = self.flags(p)
            self.assertTrue(mask & ISM_BIT and flags & ISM_BIT, p)
            # The other bits the import left (Nanite override etc.) are kept.
            self.assertEqual(mask & ~ISM_BIT, unreal.IMPORTED_OVERRIDE_USAGE_FLAGS, p)
            self.assertEqual(flags & ~ISM_BIT, unreal.IMPORTED_USAGE_FLAGS, p)
            self.assertTrue(SIM.assets[p]._updated, "update_material_instance not called after the change: " + p)
            self.assertFalse(SIM.assets[p]._dirty, "material instance not saved: " + p)
            self.assertIn("instanced-mesh usage set on %s" % p, log)
        self.assertEqual(sorted(SIM.mi_updates), mis)          # once each, nothing else
        self.assertEqual(SIM.engine_content_writes, [])

    def test_idempotent_on_the_second_run(self):
        self.run_setup()
        before = dict((p, self.flags(p)) for p in self.imported_mis())
        SIM.mi_updates[:] = []
        self.run_setup()
        self.assertEqual(SIM.mi_updates, [])
        self.assertEqual(dict((p, self.flags(p)) for p in self.imported_mis()), before)
        self.assertEqual(self.log_text().count("instanced-mesh usage set on"), 0)

    def test_direct_call_is_idempotent(self):
        m = self.run_setup()
        importer = importlib.import_module("sunturn_setup.importer")
        SIM.mi_updates[:] = []
        for e in m["meshes"].values():
            self.assertEqual(importer.allow_instancing(e["path"]), 0)
        self.assertEqual(SIM.mi_updates, [])

    def test_only_game_assets_are_touched(self):
        m = self.run_setup()
        importer = importlib.import_module("sunturn_setup.importer")
        aid = self.mesh_ids[0]
        mesh = SIM.assets[m["meshes"][aid]["path"]]
        slots = mesh.get_editor_property("static_materials")
        plugin_mi = slots[0].get_editor_property("material_interface").get_editor_property("parent")
        self.assertFalse(plugin_mi.get_path_name().startswith("/Game/"))
        before = (plugin_mi.get_editor_property("base_property_overrides").get_editor_property("usage_flags"))
        # A slot that points straight at engine plugin content, and one with a plain Material (not an instance).
        plain = unreal.Material()._place("/Game/Sunturn/Gen/Materials/M_Plain.M_Plain")
        slots[0].set_editor_property("material_interface", plugin_mi)
        extra = unreal.StaticMaterial(material_interface=plain, material_slot_name="plain",
                                      imported_material_slot_name="plain")
        mesh.set_editor_property("static_materials", slots + [extra])
        SIM.mi_updates[:] = []
        self.assertEqual(importer.allow_instancing(m["meshes"][aid]["path"]), 0)
        self.assertEqual(SIM.mi_updates, [])
        self.assertEqual(SIM.engine_content_writes, [])
        self.assertEqual(plugin_mi.get_editor_property("base_property_overrides").get_editor_property("usage_flags"),
                         before)

    def test_one_failing_material_does_not_stop_the_others(self):
        # First find the paths the import will create, then make one of them fail.
        aid = self.mesh_ids[0]
        self.run_setup()
        mis_of_first = [p for p in self.imported_mis() if "/Meshes/%s/" % aid in p]
        bad = mis_of_first[0]
        # Start over with a fresh import (force) so the fix runs again, now with one failure.
        SIM.fail_mi_update.add(bad)
        SIM.mi_updates[:] = []
        m = self.run_setup(force=True)
        self.assertEqual(sorted(m["meshes"]), self.mesh_ids)           # the import itself still succeeds
        good = [p for p in self.imported_mis() if p != bad]
        self.assertEqual(sorted(SIM.mi_updates), good)                 # every other instance was fixed
        log = self.log_text()
        self.assertIn("could not set the instanced-mesh usage on %s" % bad, log)
        for p in good:
            self.assertIn("instanced-mesh usage set on %s" % p, log)
        # The mesh with the failure is not marked as done ...
        rec = [r for r in self.state()["files"].values() if r["id"] == aid][0]
        self.assertNotIn("instancing_done", rec)
        others = [r for r in self.state()["files"].values() if r["kind"] == "mesh" and r["id"] != aid]
        self.assertTrue(all(r.get("instancing_done") == r["path"] for r in others))
        # ... and its old flags were put back (the save phase must not save it looking done) ...
        mask, flags = self.flags(bad)
        self.assertFalse(mask & ISM_BIT or flags & ISM_BIT)
        # ... so the next start loads only that mesh again and fixes the instance.
        SIM.fail_mi_update.clear()
        SIM.mi_updates[:] = []
        SIM.load_calls[:] = []
        self.run_setup()
        self.assertEqual(SIM.mi_updates, [bad])
        self.assertEqual(sorted(set(self.mesh_loads())), [rec["path"]])
        rec = [r for r in self.state()["files"].values() if r["id"] == aid][0]
        self.assertEqual(rec.get("instancing_done"), rec["path"])

    def test_state_marks_meshes_so_later_starts_do_not_load_them(self):
        m = self.run_setup()
        recs = [r for r in self.state()["files"].values() if r["kind"] == "mesh"]
        self.assertEqual(len(recs), len(self.mesh_ids))
        for r in recs:
            self.assertEqual(r.get("instancing_done"), r["path"])
        SIM.load_calls[:] = []
        self.run_setup()
        self.assertEqual(self.mesh_loads(), [], "an up-to-date, marked mesh was loaded on editor start")
        self.assertEqual(sorted(self.manifest()["meshes"]), sorted(m["meshes"]))

    def test_older_state_without_marks_is_fixed_once_then_marked(self):
        self.run_setup()
        st = self.state()
        for r in st["files"].values():
            r.pop("instancing_done", None)          # a state file written before Round 3
        self.write_state(st)
        # Pretend the meshes were imported before the fix: bit 7 clear again.
        for p in self.imported_mis():
            mi = SIM.assets[p]
            mi.set_editor_property("base_property_overrides", unreal.MaterialInstanceBasePropertyOverrides(
                override_usage_flags=unreal.IMPORTED_OVERRIDE_USAGE_FLAGS, usage_flags=unreal.IMPORTED_USAGE_FLAGS))
        SIM.mi_updates[:] = []
        SIM.import_calls[:] = []
        SIM.load_calls[:] = []
        self.run_setup()
        self.assertEqual(SIM.import_calls, [])                         # nothing re-imported
        self.assertEqual(sorted(SIM.mi_updates), self.imported_mis())  # but every instance fixed
        self.assertEqual(len(set(self.mesh_loads())), len(self.mesh_ids))
        for r in self.state()["files"].values():
            if r["kind"] == "mesh":
                self.assertEqual(r.get("instancing_done"), r["path"])
        SIM.load_calls[:] = []
        self.run_setup()
        self.assertEqual(self.mesh_loads(), [])

    def test_missing_or_broken_state_file_is_safe(self):
        self.run_setup()
        for content in (None, "{ not json"):
            p = self.path("Saved", "SunturnImportState.json")
            if content is None:
                os.remove(p)
            else:
                with io.open(p, "w", encoding="utf-8") as fh:
                    fh.write(content)
            m = self.run_setup()
            self.assertEqual(m["errors"], [])
            self.assertEqual(sorted(m["meshes"]), self.mesh_ids)
            for path in self.imported_mis():
                mask, flags = self.flags(path)
                self.assertTrue(mask & ISM_BIT and flags & ISM_BIT, path)
            for r in self.state()["files"].values():
                if r["kind"] == "mesh":
                    self.assertEqual(r.get("instancing_done"), r["path"])

    def test_mark_is_dropped_when_the_mesh_is_reimported(self):
        self.run_setup()
        target = self.mesh_ids[-1]
        _write_dummy_glb(self.path("SourceAssets", "meshes", "cal", target + ".glb"), ["fresh_paint"])
        SIM.mi_updates[:] = []
        self.run_setup()
        fresh = "/Game/Sunturn/Gen/Meshes/%s/%s/Materials/fresh_paint.fresh_paint" % (target, target)
        self.assertEqual(SIM.mi_updates, [fresh])
        self.assertTrue(self.flags(fresh)[1] & ISM_BIT)
        rec = [r for r in self.state()["files"].values() if r["id"] == target][0]
        self.assertEqual(rec.get("instancing_done"), rec["path"])

    def test_engine_without_material_instance_constant_is_tolerated(self):
        # c98ec65: an engine whose Python module lacks MaterialInstanceConstant -> nothing changed, no mark.
        saved = unreal.MaterialInstanceConstant
        try:
            del unreal.MaterialInstanceConstant
            m = self.run_setup()
        finally:
            unreal.MaterialInstanceConstant = saved
        self.assertEqual(m["errors"], [])
        self.assertEqual(SIM.mi_updates, [])
        for r in self.state()["files"].values():
            if r["kind"] == "mesh":
                self.assertNotIn("instancing_done", r)


# ---------------------------------------------------------------------------
# Non-finite numbers (release-gate finding: the C++ reader rejects NaN / Infinity)
# ---------------------------------------------------------------------------

class NonFiniteTests(SetupTestBase):
    def test_manifest_write_refuses_nan_and_keeps_the_old_file(self):
        manifest = importlib.import_module("sunturn_setup.manifest")
        log = importlib.import_module("sunturn_setup.log").LOG
        path = self.path("Content", "Sunturn", "Data", "gen_manifest.json")
        good = manifest.build({}, {}, {}, [], "5.8.4")
        self.assertTrue(manifest.write(path, good, log))
        with io.open(path, encoding="utf-8") as fh:
            before = fh.read()
        bad = manifest.build({"cal_cube": {"path": "/Game/Sunturn/Gen/Meshes/cal_cube/cal_cube.cal_cube",
                                           "slots": ["opaque"],
                                           "bounds_cm": [float("nan"), 0.0, 0.0, 1.0, float("inf"), 1.0]}},
                             {}, {}, [], "5.8.4")
        self.assertIn("meshes.cal_cube.bounds_cm not finite", manifest.validate(bad))
        self.assertFalse(manifest.write(path, bad, log))           # a normal write error, no exception
        self.assertTrue(any("ERROR" in l and "could not write manifest" in l for l in log.lines))
        with io.open(path, encoding="utf-8") as fh:
            self.assertEqual(fh.read(), before)                    # the last good manifest stays
        self.assertFalse(os.path.exists(path + ".tmp"))

    def test_non_finite_bounds_become_zero_with_a_warning(self):
        aid = self.mesh_ids[0]
        nan, inf = float("nan"), float("inf")
        SIM.bounds_override = {aid: ((-50.0, nan, 0.0), (50.0, 20.0, inf))}
        m = self.run_setup()                                       # strict parse inside
        self.assertEqual(m["errors"], [])
        b = m["meshes"][aid]["bounds_cm"]
        self.assertEqual(b, [-50.0, 0.0, 0.0, 50.0, 0.0, 0.0])
        warn = [l for l in self.log_text().splitlines() if " WARN " in l and "non-finite" in l]
        self.assertTrue(warn)
        self.assertIn(aid, warn[0])
        self.assertValidManifest(m)

    def test_nan_in_a_previous_manifest_is_repaired(self):
        first = self.run_setup()
        aid = self.mesh_ids[0]
        path = self.path("Content", "Sunturn", "Data", "gen_manifest.json")
        with io.open(path, encoding="utf-8") as fh:
            data = json.load(fh)
        data["meshes"][aid]["bounds_cm"][1] = float("nan")        # as an older version could write it
        with io.open(path, "w", encoding="utf-8") as fh:
            fh.write(json.dumps(data))
        SIM.import_calls[:] = []
        m = self.run_setup()                                       # strict parse inside
        self.assertEqual(SIM.import_calls, [])                     # re-described, not re-imported
        self.assertEqual(m["meshes"][aid], first["meshes"][aid])
        self.assertEqual(m["errors"], [])


# ---------------------------------------------------------------------------
# What the log says (review of the first real log, 2026-11-27)
# ---------------------------------------------------------------------------

class LogReviewTests(SetupTestBase):
    def _with_clock(self, step, fn):
        runner = importlib.import_module("sunturn_setup.runner")
        clock = {"t": 1000.0}

        def fake_now():
            clock["t"] += step
            return clock["t"]
        orig = runner._now
        runner._now = fake_now
        try:
            return fn()
        finally:
            runner._now = orig

    def test_no_heartbeat_while_files_keep_finishing(self):
        # Real log: "still working on audio X (soundfactory, 0 s)" right after X started,
        # while other lines were appearing every second. The heartbeat is for silence only.
        self._with_clock(0.5, self.run_setup)
        self.assertNotIn("still working on", self.log_text())

    def test_heartbeat_reports_wall_clock_time_of_the_job(self):
        aid = self.mesh_ids[0]
        SIM.never_complete["assettools_default"] = {aid}
        self._with_clock(0.05, self.run_setup)
        hits = re.findall(r"still working on mesh %s \(assettools_default, (\d+) s\)" % aid, self.log_text())
        self.assertTrue(hits)
        self.assertGreaterEqual(int(hits[0]), 4)                  # ~5 s of wall clock, not "0 s"

    def test_intermediate_manifest_is_one_line(self):
        self.write_probe(ambience={"day": "mus_theme"}, ui_sounds={"select": "sfx_click"})
        self.run_setup()
        lines = self.log_text().splitlines()
        inter = [l for l in lines if "intermediate" in l]
        self.assertTrue(inter)
        for l in inter:
            self.assertIn("manifest written", l)
            self.assertIn("F5", l)

    def test_final_manifest_line_counts_built_enhancements(self):
        self.run_setup()
        written = [l for l in self.log_text().splitlines() if "manifest written" in l]
        self.assertIn("3 of 8 enhancements built", written[-1])

    def test_summary_tells_the_duration(self):
        self.run_setup()
        last = self.log_text().rstrip("\n").splitlines()[-1]
        self.assertRegex(last, SUMMARY_RE)
        self.assertRegex(last, r"errors \(\d+ s\)$")


# ---------------------------------------------------------------------------
# init_unreal.py
# ---------------------------------------------------------------------------

class InitUnrealTests(SetupTestBase):
    def test_schedules_and_waits_for_registry(self):
        SIM.registry_loading_ticks = 200
        importlib.import_module("init_unreal")
        self.assertEqual(len(SIM.callbacks), 1)
        SIM.tick(150)
        self.assertFalse(os.path.exists(self.path("Saved", "Logs", "SunturnSetup.log")))
        used = SIM.run_until_idle()
        self.assertLess(used, 20000)
        self.assertEqual(SIM.callback_errors, [])
        self.assertGreaterEqual(SIM.tick_count, 200)
        m = self.manifest()
        self.assertEqual(sorted(m["meshes"]), self.mesh_ids)

    def test_package_import_failure_is_logged(self):
        sys.modules["sunturn_setup"] = None             # makes "import sunturn_setup" raise ImportError
        try:
            importlib.import_module("init_unreal")
            SIM.run_until_idle(max_ticks=500)
        finally:
            del sys.modules["sunturn_setup"]
        self.assertEqual(SIM.callback_errors, [])
        self.assertEqual(SIM.callbacks, {})
        self.assertTrue(any(lvl == "error" and "could not be imported" in t for lvl, t in SIM.output_log))
        self.assertFalse(os.path.exists(self.path("Content", "Sunturn", "Data", "gen_manifest.json")))

    def test_register_failure_does_not_raise(self):
        orig = unreal.register_slate_post_tick_callback
        try:
            unreal.register_slate_post_tick_callback = lambda cb: (_ for _ in ()).throw(RuntimeError("no slate"))
            importlib.import_module("init_unreal")        # must not raise
        finally:
            unreal.register_slate_post_tick_callback = orig
        self.assertTrue(any(lvl == "error" and "could not schedule" in t for lvl, t in SIM.output_log))

    def test_without_unreal_module(self):
        saved = sys.modules.get("unreal")
        sys.modules["unreal"] = None
        try:
            importlib.import_module("init_unreal")        # outside the editor: silently nothing
        finally:
            sys.modules["unreal"] = saved

    def test_not_scheduled_outside_the_editor(self):
        # F21: a -game / standalone process must never run the setup.
        SIM.is_editor = False
        importlib.import_module("init_unreal")
        self.assertEqual(SIM.callbacks, {})
        self.assertTrue(any("not the editor" in t for _l, t in SIM.output_log))
        self.assertFalse(self.pkg.run())                  # also refused by hand
        self.assertEqual(SIM.callbacks, {})
        self.assertFalse(os.path.exists(self.path("Content", "Sunturn", "Data", "gen_manifest.json")))

    def test_disabled_by_environment(self):
        os.environ["SUNTURN_SETUP_DISABLE"] = "1"
        try:
            importlib.import_module("init_unreal")
        finally:
            del os.environ["SUNTURN_SETUP_DISABLE"]
        self.assertEqual(SIM.callbacks, {})

    def test_setup_crash_inside_tick_is_contained(self):
        importlib.import_module("init_unreal")
        runner = importlib.import_module("sunturn_setup.runner")
        orig = runner.Runner._phase_discover
        runner.Runner._phase_discover = lambda self, dt: 1 / 0
        try:
            SIM.run_until_idle()
        finally:
            runner.Runner._phase_discover = orig
        self.assertEqual(SIM.callback_errors, [])
        self.assertIn("setup phase discover crashed", self.log_text())
        self.assertGreaterEqual(self.summary()[2], 1)


# ---------------------------------------------------------------------------
# Static checks
# ---------------------------------------------------------------------------

def _package_sources():
    files = [os.path.join(PY_DIR, "init_unreal.py")]
    files += sorted(os.path.join(PKG_DIR, n) for n in os.listdir(PKG_DIR) if n.endswith(".py"))
    return files


def _facts_python_names():
    """Top-level unreal.<Name> names documented in ue_api_facts.json."""
    with io.open(FACTS_JSON, encoding="utf-8") as fh:
        facts = json.load(fh)
    names = set()
    for c in facts["classes"]:
        if c.get("side") == "editor_python":
            n = c["name"]
            if n.startswith("unreal.") and not n.startswith("unreal._"):
                names.add(n[len("unreal."):].split(" ")[0])
            for mem in c["members"]:
                for txt in (mem.get("cpp", ""), mem.get("python", "")):
                    for hit in re.findall(r"unreal\.([A-Za-z_][A-Za-z0-9_]*)", txt):
                        names.add(hit)
                    hit = re.match(r"([A-Z][A-Za-z0-9]+)\.", txt or "")
                    if hit:
                        names.add(hit.group(1))
        if c.get("python"):
            names.add(c["python"])
    for c in facts["classes"]:
        if c["name"] == "unreal (module)":
            for mem in c["members"]:
                names.add(mem["name"])
    return names


class KitPieceTests(SetupTestBase):
    """Stage 2 of the play line from generated pieces: the kit (SourceAssets/meshes/kit) imports into a folder of its
    own (Gen/Kit, which the friends' cook keeps), with the importer's own lit materials, and logs one line per piece."""

    KIT = os.path.join(REPO, "Sunturn", "SourceAssets", "meshes", "kit")

    def test_piece_imports_into_kit(self):
        pieces = sorted(f for f in os.listdir(self.KIT) if f.endswith(".glb") and f.startswith("pk_post_full"))
        self.assertTrue(pieces, "no pk_post_full_* piece in the repository")
        dst = self.path("SourceAssets", "meshes", "kit")
        os.makedirs(dst)
        shutil.copyfile(os.path.join(self.KIT, pieces[0]), os.path.join(dst, pieces[0]))
        aid = pieces[0][:-4]
        m = self.run_setup()
        self.assertValidManifest(m)
        self.assertTrue(m["meshes"][aid]["path"].startswith("/Game/Sunturn/Gen/Kit/%s/" % aid))
        self.assertEqual(SIM.assets_under("/Game/Sunturn/Gen/Meshes/" + aid), [])
        log = self.log_text()
        self.assertRegex(log, r"kit piece %s: \d+ textures .*materials .*; lit" % aid)
        for cal in self.mesh_ids:
            self.assertTrue(m["meshes"][cal]["path"].startswith("/Game/Sunturn/Gen/Meshes/%s/" % cal))
        # the data textures: sRGB cleared and saved, compression / flip read and logged beside the wanted values
        self.assertRegex(log, r"kit textures %s: NormalGL_\S+ \(compression TC_DEFAULT, srgb False, flip_green False "
                              r"\(srgb set False\); wanted TC_NORMALMAP, srgb False, flip_green True\)" % aid)
        self.assertRegex(log, r"ORM_\S+ \(compression TC_DEFAULT, srgb False, flip_green False \(srgb set False\); "
                              r"wanted TC_MASKS, srgb False, flip_green False\)")
        tex = [p for p in SIM.assets_under("/Game/Sunturn/Gen/Kit/" + aid) if "/Textures/" in p]
        self.assertTrue(tex)
        for p in tex:
            name = p.rsplit("/", 1)[-1]
            want_srgb = not (name.startswith("NormalGL_") or name.startswith("ORM_"))
            self.assertEqual(SIM.assets[p].get_editor_property("srgb"), want_srgb, name)
        cards = importlib.import_module("sunturn_setup.cards")
        n = sum(1 for p in tex if p.rsplit("/", 1)[-1].startswith("NormalGL_"))
        self.assertEqual(cards.set_kit_normal_flip(True), n)
        for p in tex:
            if p.rsplit("/", 1)[-1].startswith("NormalGL_"):
                self.assertIs(SIM.assets[p].get_editor_property("flip_green_channel"), True)

    def _add_kit_piece(self):
        pieces = sorted(f for f in os.listdir(self.KIT) if f.endswith(".glb") and f.startswith("pk_post_full"))
        dst = self.path("SourceAssets", "meshes", "kit")
        os.makedirs(dst)
        shutil.copyfile(os.path.join(self.KIT, pieces[0]), os.path.join(dst, pieces[0]))
        return pieces[0][:-4]


class BlockingRunTests(KitPieceTests):
    """Stage 2 (after PC round O): run_blocking imports start to end in ONE call with no tick callback, for the
    commandlet (UnrealEditor-Cmd -run=pythonscript), which never ticks. Its log ends with one fixed line."""

    LAST_RE = re.compile(r"SunturnSetup: blocking run done, (\d+) imported, (\d+) failed")

    def setUp(self):
        KitPieceTests.setUp(self)
        self.runner = importlib.import_module("sunturn_setup.runner")
        self.sleeps = []
        self._orig_sleep = self.runner._sleep
        self.runner._sleep = self.sleeps.append

    def tearDown(self):
        self.runner._sleep = self._orig_sleep
        KitPieceTests.tearDown(self)

    def _last_line(self):
        lines = [ln for ln in self.log_text().splitlines() if ln.strip()]
        self.assertTrue(lines)
        m = self.LAST_RE.search(lines[-1])
        self.assertIsNotNone(m, "last log line is not the blocking summary: %r" % lines[-1])
        return int(m.group(1)), int(m.group(2))

    def test_piece_imports_into_kit(self):
        pass        # the ticked path's test (KitPieceTests); here only the blocking run

    def test_blocking_run_imports_everything_in_one_call(self):
        aid = self._add_kit_piece()
        SIM.registry_loading_ticks = 50          # the commandlet's registry still loading: wait_for_completion
        ticks_before = SIM.tick_count
        rc = self.pkg.run_blocking()
        self.assertEqual(rc, 0)
        self.assertEqual(SIM.tick_count, ticks_before, "a blocking run must not need an editor tick")
        self.assertEqual(SIM.callbacks, {}, "a blocking run registers no tick callback")
        self.assertEqual(SIM.wait_for_completion_calls, 1)
        self.assertEqual(SIM.dialogs, 0)
        m = self.manifest()
        self.assertValidManifest(m)
        n = len(self.mesh_ids) + 1 + len(self.audio_ids)
        self.assertEqual(self._last_line(), (n, 0))
        self.assertTrue(m["meshes"][aid]["path"].startswith("/Game/Sunturn/Gen/Kit/%s/" % aid))
        self.assertEqual(self.summary(), (len(self.mesh_ids) + 1, len(self.audio_ids), 0))
        self.assertIn("kit textures %s:" % aid, self.log_text())
        self.assertEqual(self.pkg.status()["phase"], "done")
        self.assertFalse(self.pkg.status()["running"])
        # again: nothing to import, still one call, the same last line
        self.assertEqual(self.pkg.run_blocking(), 0)
        self.assertEqual(self._last_line(), (0, 0))
        # and the ticked run still works after it
        self.run_setup()
        self.assertEqual(self.summary()[2], 0)

    def test_blocking_run_skips_the_async_strategy(self):
        self._add_kit_piece()
        SIM.never_complete = {"assettools_default": {"cal_board"}, "assettools_override": {"cal_board"}}
        rc = self.pkg.run_blocking()
        self.assertGreater(rc, 0)
        self.assertNotIn(("interchange_async", "cal_board"), SIM.import_calls)
        self.assertIn("asynchronous import needs editor ticks (blocking run)", self.log_text())
        self.assertEqual(self._last_line()[1], 1)
        self.assertTrue(self.sleeps, "a waiting import is polled with a pause")
        self.assertNotIn("cal_board", self.manifest()["meshes"])
        self.assertEqual(SIM.callbacks, {})

    def test_blocking_run_refused_while_the_ticked_run_runs(self):
        self.assertTrue(self.pkg.run())
        self.assertEqual(self.pkg.run_blocking(), -1)
        self.assertEqual(self._last_line(), (0, 0))
        SIM.run_until_idle()
        self.assertEqual(self.summary()[2], 0)


class ReworkSetTests(SetupTestBase):
    """The rework of 1 December (REWORK_2026_12 section 16): the combat effects (SourceAssets/meshes/combatfx, pk_fx_*)
    import into Gen/CombatFx and the props (SourceAssets/meshes/props, pk_prop_*) into Gen/Props, one folder per asset,
    both under the cooked Gen (only Gen/Meshes and Gen/Exp are never cooked), with the glTF importer's own materials;
    one log line per asset names its textures and slots, an emit_* slot with the EmissiveStrength it arrived with."""

    MESHES = os.path.join(REPO, "Sunturn", "SourceAssets", "meshes")
    FX = ("pk_fx_slash_arc", "pk_fx_smoke_orb", "pk_fx_saw_wheel")     # one light, one light + lit, one lit
    PROPS = ("pk_prop_crate", "pk_prop_pogo_bulb")

    def _add(self, set_name, ids):
        src = os.path.join(self.MESHES, set_name)
        dst = self.path("SourceAssets", "meshes", set_name)
        os.makedirs(dst, exist_ok=True)
        for aid in ids:
            self.assertTrue(os.path.isfile(os.path.join(src, aid + ".glb")),
                            "%s.glb is not in the repository (python -m cozykit.fxprops)" % aid)
            shutil.copyfile(os.path.join(src, aid + ".glb"), os.path.join(dst, aid + ".glb"))

    def _nits(self, set_name, aid, slot):
        """The emissive strength (nits) an emit slot carries in the repository's GLB (KHR_materials_emissive_strength)."""
        with open(os.path.join(self.MESHES, set_name, aid + ".glb"), "rb") as fh:
            raw = fh.read()
        n = struct.unpack_from("<I", raw, 12)[0]
        js = json.loads(raw[20:20 + n].decode("utf-8"))
        mat = [m for m in js["materials"] if m.get("name") == slot][0]
        return float(mat["extensions"]["KHR_materials_emissive_strength"]["emissiveStrength"])

    def test_roots_by_set(self):
        cfg = self.cfg
        self.assertEqual(cfg.mesh_root_for("combatfx"), "/Game/Sunturn/Gen/CombatFx")
        self.assertEqual(cfg.mesh_root_for("props"), "/Game/Sunturn/Gen/Props")
        self.assertEqual(cfg.mesh_root_for("foes"), "/Game/Sunturn/Gen/Foes")
        self.assertEqual(cfg.mesh_root_for("kit"), "/Game/Sunturn/Gen/Kit")
        self.assertEqual(cfg.mesh_root_for("bkd"), "/Game/Sunturn/Gen/Backdrops")
        self.assertEqual(cfg.mesh_root_for("cal"), "/Game/Sunturn/Gen/Meshes")
        self.assertEqual(cfg.mesh_root_for("tripo_foes"), "/Game/Sunturn/Gen/Meshes")
        roots = cfg.mesh_roots()
        self.assertEqual(roots[0], cfg.MESH_ROOT)
        self.assertEqual(len(set(roots)), len(roots))
        for root in roots:
            self.assertTrue(root.startswith(cfg.GEN_ROOT + "/"))

    def test_both_roots_are_cooked(self):
        """Gen is always cooked; the new roots must not fall under a folder that is never cooked."""
        with io.open(os.path.join(REPO, "Sunturn", "Config", "DefaultGame.ini"), encoding="utf-8") as fh:
            ini = fh.read()
        always = re.findall(r'^\+DirectoriesToAlwaysCook=\(Path="([^"]+)"\)', ini, re.M)
        never = re.findall(r'^\+DirectoriesToNeverCook=\(Path="([^"]+)"\)', ini, re.M)
        for root in (self.cfg.COMBATFX_ROOT, self.cfg.PROPS_ROOT, self.cfg.FOES_ROOT):
            self.assertTrue(any(root == a or root.startswith(a + "/") for a in always), (root, always))
            self.assertFalse(any(root == n or root.startswith(n + "/") for n in never), (root, never))
        self.assertIn(self.cfg.MESH_ROOT, never)      # the default import folder never ships

    def test_effects_and_props_import_into_their_roots(self):
        self._add("combatfx", self.FX)
        self._add("props", self.PROPS)
        m = self.run_setup()
        self.assertValidManifest(m)
        self.assertEqual(self.summary()[2], 0)
        log = self.log_text()
        for aid in self.FX:
            self.assertTrue(m["meshes"][aid]["path"].startswith("/Game/Sunturn/Gen/CombatFx/%s/" % aid))
            self.assertEqual(SIM.assets_under("/Game/Sunturn/Gen/Meshes/" + aid), [])
            self.assertRegex(log, r"combatfx %s: \d+ textures \(.*\), materials " % aid)
        for aid in self.PROPS:
            self.assertTrue(m["meshes"][aid]["path"].startswith("/Game/Sunturn/Gen/Props/%s/" % aid))
            self.assertEqual(SIM.assets_under("/Game/Sunturn/Gen/Meshes/" + aid), [])
            self.assertRegex(log, r"props %s: \d+ textures \(.*\), materials " % aid)
        for cal in self.mesh_ids:
            self.assertTrue(m["meshes"][cal]["path"].startswith("/Game/Sunturn/Gen/Meshes/%s/" % cal))
        # the slots arrive as authored; an emit_* slot keeps the nits the file carries (EmissiveStrength)
        self.assertEqual(m["meshes"]["pk_fx_slash_arc"]["slots"], ["emit_slash"])
        self.assertEqual(m["meshes"]["pk_fx_smoke_orb"]["slots"], ["opaque_smoke", "emit_core"])
        self.assertEqual(m["meshes"]["pk_prop_crate"]["slots"], ["opaque_wood", "opaque_iron"])
        self.assertRegex(log, r"combatfx pk_fx_slash_arc: 1 textures \(pk_fx_slash_arc_light(\.pk_fx_slash_arc_light)?\), "
                              r"materials emit_slash \(parent \S+, emissive, EmissiveStrength %s\)"
                              % re.escape("%.1f" % self._nits("combatfx", "pk_fx_slash_arc", "emit_slash")))
        self.assertRegex(log, r"combatfx pk_fx_smoke_orb: .*materials opaque_smoke \(parent \S+\), emit_core "
                              r"\(parent \S+, emissive, EmissiveStrength %s\)"
                              % re.escape("%.1f" % self._nits("combatfx", "pk_fx_smoke_orb", "emit_core")))
        self.assertRegex(log, r"props pk_prop_pogo_bulb: .*emit_bulb \(parent \S+, emissive, EmissiveStrength %s\)"
                              % re.escape("%.1f" % self._nits("props", "pk_prop_pogo_bulb", "emit_bulb")))
        self.assertNotRegex(log, r"combatfx pk_fx_saw_wheel: .*emissive")
        # bounds: the saw wheel stands 1.4 m across the tooth tips, its axle at the origin (UE cm, x and z)
        b = m["meshes"]["pk_fx_saw_wheel"]["bounds_cm"]
        self.assertAlmostEqual(b[3] - b[0], 140.0, delta=1.0)
        self.assertAlmostEqual(b[5] - b[2], 140.0, delta=1.0)
        # a second run imports nothing (incremental like every set) and keeps the routes
        SIM.import_calls[:] = []
        second = self.run_setup()
        self.assertEqual(SIM.import_calls, [])
        self.assertEqual(second["meshes"], m["meshes"])
        self.assertIn("nothing to import", self.log_text())

    def test_blocking_run_routes_the_sets_too(self):
        self._add("combatfx", ("pk_fx_shock_ring",))
        self._add("props", ("pk_prop_arena_gate",))
        runner = importlib.import_module("sunturn_setup.runner")
        orig = runner._sleep
        runner._sleep = lambda _s: None
        try:
            self.assertEqual(self.pkg.run_blocking(), 0)
        finally:
            runner._sleep = orig
        m = self.manifest()
        self.assertValidManifest(m)
        self.assertTrue(m["meshes"]["pk_fx_shock_ring"]["path"].startswith("/Game/Sunturn/Gen/CombatFx/pk_fx_shock_ring/"))
        self.assertTrue(m["meshes"]["pk_prop_arena_gate"]["path"].startswith("/Game/Sunturn/Gen/Props/pk_prop_arena_gate/"))

    def test_a_cut_part_imports_into_foes(self):
        """The parts splitter's output (set foes: pk_foe_<kind>_<part>, pk_keeper<n>_<part>) goes to Gen/Foes, cooked."""
        sys.path.insert(0, os.path.join(REPO, "pipeline"))
        try:
            from cozykit import parts
        finally:
            sys.path.remove(os.path.join(REPO, "pipeline"))
        work = os.path.join(self.tmp, "cut")
        os.makedirs(work)
        src = os.path.join(work, "synthetic_moth.glb")
        with open(src, "wb") as fh:
            fh.write(parts.synthetic("moth", "-z", "+y", normal=True)[0])     # facing the camera, with a normal map
        ids, errors = parts.split(src, parts.load_spec("moth"), None, work, {"wing_root": 0.12}, preview=False,
                                  catalog=False, log=lambda *_a: None, front="-z", up="+y")
        self.assertEqual(errors, [])
        self.assertEqual(ids, ["pk_foe_moth_wing_l", "pk_foe_moth_wing_r", "pk_foe_moth_body"])
        dst = self.path("SourceAssets", "meshes", "foes")
        os.makedirs(dst)
        for aid in ids:
            shutil.copyfile(os.path.join(work, "Sunturn", "SourceAssets", "meshes", "foes", aid + ".glb"),
                            os.path.join(dst, aid + ".glb"))
        m = self.run_setup()
        self.assertValidManifest(m)
        log = self.log_text()
        for aid in ids:
            self.assertTrue(m["meshes"][aid]["path"].startswith("/Game/Sunturn/Gen/Foes/%s/" % aid))
            self.assertRegex(log, r"foes %s: 2 textures" % aid)
            self.assertEqual(SIM.assets_under("/Game/Sunturn/Gen/Meshes/" + aid), [])
            # the generator's normal map is data, as the kit's: named NormalGL_* by the splitter, its sRGB cleared
            self.assertRegex(log, r"foes textures %s: NormalGL_moth_1 \(compression \S+, srgb False, flip_green \S+ "
                                  r"\(srgb set False\); wanted TC_NORMALMAP, srgb False, flip_green True\)" % aid)
        # the generator's material arrives as the contract's slot (cozykit.parts renames it into the vocabulary)
        self.assertEqual(m["meshes"]["pk_foe_moth_body"]["slots"], ["opaque"])
        self.assertEqual(m["meshes"]["pk_foe_moth_wing_l"]["slots"], ["opaque"])
        # ruling 30: every part's opaque slot gets its emissive add at import (the factor black at rest; this fake's glTF
        # instance has no emissive picture parameter, so only the factor is set, and the line says so)
        for aid in ids:
            self.assertRegex(log, r"foes emissive add %s: opaque \(EmissiveFactor black\)" % aid)
        mesh = unreal.EditorAssetLibrary.load_asset(m["meshes"]["pk_foe_moth_body"]["path"])
        mi = mesh.get_editor_property("static_materials")[0].get_editor_property("material_interface")
        black = mi._vector_params["EmissiveFactor"]
        self.assertEqual(black, unreal.LinearColor(0.0, 0.0, 0.0, 1.0))

    def test_the_emissive_add_sets_the_white_picture_where_the_instance_has_one(self):
        """Ruling 30, the other branch: an instance whose parent has the EmissiveTexture parameter gets the engine's white
        square there (the shell's factor then adds light alone); a missing white square is said in the line."""
        unreal._Texture2D()._place("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture")
        lib = unreal.MaterialEditingLibrary
        before = lib.get_texture_parameter_names
        lib.get_texture_parameter_names = staticmethod(lambda material: [unreal._Name("BaseColorTexture"), unreal._Name("EmissiveTexture")])
        try:
            dst = self.path("SourceAssets", "meshes", "foes")
            os.makedirs(dst)
            _write_dummy_glb(os.path.join(dst, "pk_foe_crow_head.glb"), ["opaque", "emit_glow"])
            m = self.run_setup()
        finally:
            lib.get_texture_parameter_names = before
        log = self.log_text()
        self.assertRegex(log, r"foes emissive add pk_foe_crow_head: opaque \(EmissiveFactor black, EmissiveTexture white\); "
                              r"emit_glow \(an emit slot: kept\)")
        mesh = unreal.EditorAssetLibrary.load_asset(m["meshes"]["pk_foe_crow_head"]["path"])
        mats = mesh.get_editor_property("static_materials")
        self.assertIs(mats[0].get_editor_property("material_interface")._texture_params["EmissiveTexture"],
                      unreal.EditorAssetLibrary.load_asset("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"))
        self.assertFalse(hasattr(mats[1].get_editor_property("material_interface"), "_vector_params"))

    def test_manifest_check_knows_the_new_roots(self):
        man = importlib.import_module("sunturn_setup.manifest")
        good = {"version": 1, "engine_version": "5.8.4", "generated_at": "2026-12-01T12:00:00+00:00",
                "meshes": {"pk_fx_ember": {"path": "/Game/Sunturn/Gen/CombatFx/pk_fx_ember/pk_fx_ember.pk_fx_ember",
                                           "slots": ["opaque_coal", "emit_ember"], "bounds_cm": [0, 0, 0, 1, 1, 1]},
                           "pk_prop_barrel": {"path": "/Game/Sunturn/Gen/Props/pk_prop_barrel/pk_prop_barrel.pk_prop_barrel",
                                              "slots": ["opaque_wood", "opaque_iron"], "bounds_cm": [0, 0, 0, 1, 1, 1]}},
                "audio": {}, "enhancements": {}, "errors": []}
        self.assertEqual(man.validate(good), [])
        bad = json.loads(json.dumps(good))
        bad["meshes"]["pk_fx_ember"]["path"] = "/Game/Elsewhere/pk_fx_ember/pk_fx_ember.pk_fx_ember"      # never cooked
        self.assertEqual(len(man.validate(bad)), 1)
        bad["meshes"]["pk_fx_ember"]["path"] = "/Game/Sunturn/Gen/Meshes/other/pk_fx_ember.pk_fx_ember"   # not its folder
        self.assertEqual(len(man.validate(bad)), 1)
        # a cooked home another tool made (the townspeople in Gen/TripoNpcs): the setup keeps such an entry, so it is valid
        kept = json.loads(json.dumps(good))
        kept["meshes"]["pk_npc_ege"] = {"path": "/Game/Sunturn/Gen/TripoNpcs/pk_npc_ege/pk_npc_ege.pk_npc_ege",
                                        "slots": ["opaque"], "bounds_cm": [0, 0, 0, 1, 1, 1]}
        self.assertEqual(man.validate(kept), [])


class GenRoundTests(SetupTestBase):
    """The rework's generation round A (docs/design/env/rework_generation_plan.json, docs/handoff/briefs/
    rework_gen_roundA_pc.md): the generated street pieces (set env) import into Gen/Env and the memory dungeons' (set mem)
    into Gen/Mem, one folder per piece, both cooked; their normal and ORM pictures (cozykit.ingest's names
    <id>_<slot>_normal / _orm) are data. The round's props keep their ids and their set: a generated pk_prop_crate.glb in
    meshes/props replaces the code-built one in its own folder Gen/Props/pk_prop_crate/, and a run of the round's named
    sets (props, env, mem) touches nothing else (tools/manifest_guard.py agrees)."""

    def setUp(self):
        SetupTestBase.setUp(self)
        self.runner = importlib.import_module("sunturn_setup.runner")
        self._orig_sleep = self.runner._sleep
        self.runner._sleep = lambda _s: None

    def tearDown(self):
        self.runner._sleep = self._orig_sleep
        SetupTestBase.tearDown(self)

    def _piece(self, set_name, aid, slots=("opaque",)):
        folder = self.path("SourceAssets", "meshes", set_name)
        os.makedirs(folder, exist_ok=True)
        _write_generated_glb(os.path.join(folder, aid + ".glb"), slots)

    def test_roots_of_the_new_sets(self):
        cfg = self.cfg
        self.assertEqual(cfg.mesh_root_for("env"), "/Game/Sunturn/Gen/Env")
        self.assertEqual(cfg.mesh_root_for("mem"), "/Game/Sunturn/Gen/Mem")
        self.assertEqual(cfg.mesh_folder("env", "pk_ege_balcony"), "/Game/Sunturn/Gen/Env/pk_ege_balcony")
        self.assertEqual(cfg.mesh_folder("mem", "pk_mem_beams"), "/Game/Sunturn/Gen/Mem/pk_mem_beams")
        roots = cfg.mesh_roots()
        self.assertIn(cfg.ENV_ROOT, roots)
        self.assertIn(cfg.MEM_ROOT, roots)
        self.assertEqual(len(set(roots)), len(roots))
        with io.open(os.path.join(REPO, "Sunturn", "Config", "DefaultGame.ini"), encoding="utf-8") as fh:
            ini = fh.read()
        always = re.findall(r'^\+DirectoriesToAlwaysCook=\(Path="([^"]+)"\)', ini, re.M)
        never = re.findall(r'^\+DirectoriesToNeverCook=\(Path="([^"]+)"\)', ini, re.M)
        for root in (cfg.ENV_ROOT, cfg.MEM_ROOT):
            self.assertTrue(any(root == a or root.startswith(a + "/") for a in always), (root, always))
            self.assertFalse(any(root == n or root.startswith(n + "/") for n in never), (root, never))
            self.assertTrue(cfg.is_cooked_path(root + "/pk_x/pk_x.pk_x"))

    def test_generated_pieces_import_into_their_roots(self):
        self._piece("env", "pk_ege_balcony")
        self._piece("mem", "pk_mem_beams")
        self._piece("mem", "pk_mem_clockwork_wall_end")         # a slice the cut step made: a piece of its own
        m = self.run_setup()
        self.assertValidManifest(m)
        self.assertEqual(self.summary()[2], 0)
        log = self.log_text()
        for set_name, root, aid in (("env", "Env", "pk_ege_balcony"), ("mem", "Mem", "pk_mem_beams"),
                                    ("mem", "Mem", "pk_mem_clockwork_wall_end")):
            self.assertTrue(m["meshes"][aid]["path"].startswith("/Game/Sunturn/Gen/%s/%s/" % (root, aid)), aid)
            self.assertEqual(SIM.assets_under("/Game/Sunturn/Gen/Meshes/" + aid), [])
            self.assertEqual(m["meshes"][aid]["slots"], ["opaque"])
            self.assertRegex(log, r"%s %s: 3 textures \(.*\), materials opaque \(parent \S+\)" % (set_name, aid))
            # the generator's normal and ORM maps are data: their sRGB cleared, the wanted settings logged
            self.assertRegex(log, r"%s textures %s: %s_opaque_normal \(compression \S+, srgb False, flip_green \S+ "
                                  r"\(srgb set False\); wanted TC_NORMALMAP, srgb False, flip_green True\), "
                                  r"%s_opaque_orm \(compression \S+, srgb False, flip_green \S+ \(srgb set False\); "
                                  r"wanted TC_MASKS, srgb False, flip_green False\)\n" % (set_name, aid, aid, aid))
            # the colour picture keeps its sRGB
            names = self._names("/Game/Sunturn/Gen/%s/%s" % (root, aid))
            self.assertIn(aid + "_opaque_base", names)
            base = names[aid + "_opaque_base"]
            self.assertIsNot(unreal.EditorAssetLibrary.load_asset(base).get_editor_property("srgb"), False)

    @staticmethod
    def _names(folder):
        """{asset name: object path} of every asset under a folder of the fake project."""
        out = {}
        for p in SIM.assets_under(folder):
            name = p.rsplit("/", 1)[-1].split(".", 1)[0]
            out[name] = p if "." in p.rsplit("/", 1)[-1] else "%s.%s" % (p, name)
        return out

    def test_a_generated_prop_replaces_the_code_built_one_in_its_folder(self):
        # the project as the PC has it: the code-built crate imported, a townsperson another tool imported
        folder = self.path("SourceAssets", "meshes", "props")
        os.makedirs(folder)
        shutil.copyfile(os.path.join(ReworkSetTests.MESHES, "props", "pk_prop_crate.glb"),
                        os.path.join(folder, "pk_prop_crate.glb"))
        shutil.copyfile(os.path.join(ReworkSetTests.MESHES, "props", "pk_prop_barrel.glb"),
                        os.path.join(folder, "pk_prop_barrel.glb"))
        m0 = self.run_setup()
        old = m0["meshes"]["pk_prop_crate"]
        self.assertTrue(old["path"].startswith("/Game/Sunturn/Gen/Props/pk_prop_crate/"))
        self.assertEqual(old["slots"], ["opaque_wood", "opaque_iron"])
        npc = "/Game/Sunturn/Gen/TripoNpcs/pk_npc_ege/StaticMeshes/pk_npc_ege.pk_npc_ege"
        _place_mesh(npc)
        m0["meshes"]["pk_npc_ege"] = _entry(npc)
        self.write_manifest(m0)
        backup = os.path.join(self.tmp, "gen_manifest_before.json")
        shutil.copyfile(self.path("Content", "Sunturn", "Data", "gen_manifest.json"), backup)
        # the code-built crate's two painted pictures (its glTF image names)
        self.assertTrue({"pk_prop_crate_wood", "pk_prop_crate_iron"} <= set(self._names("/Game/Sunturn/Gen/Props/pk_prop_crate")))
        # round A: the generated crate under the same id (cozykit.ingest wrote it over the code-built one), two pieces
        _write_generated_glb(os.path.join(folder, "pk_prop_crate.glb"))
        self._piece("env", "pk_ege_balcony")
        self._piece("mem", "pk_mem_floor")
        SIM.import_calls[:] = []
        self.assertEqual(self.pkg.run_blocking(sets=["props", "env", "mem"]), 0)
        m = self.manifest()
        self.assertEqual(importlib.import_module("sunturn_setup.manifest").validate(m), [])
        # the crate imported again ("changed"), into its own folder; the barrel unchanged; the pieces new
        self.assertEqual(sorted(s for _x, s in SIM.import_calls), ["pk_ege_balcony", "pk_mem_floor", "pk_prop_crate"])
        crate = m["meshes"]["pk_prop_crate"]
        self.assertTrue(crate["path"].startswith("/Game/Sunturn/Gen/Props/pk_prop_crate/"))
        self.assertEqual(crate["slots"], ["opaque"])
        self.assertEqual(m["meshes"]["pk_prop_barrel"], m0["meshes"]["pk_prop_barrel"])
        self.assertEqual(m["meshes"]["pk_npc_ege"], _entry(npc))
        # the folder was emptied and filled again: the code-built crate's pictures are gone, the generator's are there
        names = set(self._names("/Game/Sunturn/Gen/Props/pk_prop_crate"))
        self.assertFalse({"pk_prop_crate_wood", "pk_prop_crate_iron"} & names, sorted(names))
        self.assertTrue({"pk_prop_crate_opaque_base", "pk_prop_crate_opaque_orm", "pk_prop_crate_opaque_normal"} <= names,
                        sorted(names))
        log = self.log_text()
        self.assertIn("cleared /Game/Sunturn/Gen/Props/pk_prop_crate (", log)
        self.assertIn("mesh pk_prop_crate (meshes/props/pk_prop_crate.glb): strategy assettools_default (changed)", log)
        self.assertRegex(log, r"props textures pk_prop_crate: pk_prop_crate_opaque_normal \(.*wanted TC_NORMALMAP.*\), "
                              r"pk_prop_crate_opaque_orm \(.*wanted TC_MASKS")
        self.assertIn("only the sets env, mem, props: 3 imported, 1 already in place", log)
        # the guard of the round: only the named sets' entries changed
        p = subprocess.run([sys.executable, "-I", ManifestGuardTests.TOOL, "--before", backup,
                            "--after", self.path("Content", "Sunturn", "Data", "gen_manifest.json"),
                            "--sets", "props,env,mem", "--source", self.path("SourceAssets", "meshes")],
                           capture_output=True, text=True, encoding="utf-8")
        self.assertEqual(p.returncode, 0, p.stdout + p.stderr)
        self.assertIn("3 entries of the named sets changed", p.stdout)
        self.assertIn("meshes.pk_prop_crate changed", p.stdout)


class BodyTests(SetupTestBase):
    """Body stage 2: the heroine's skinned body (SourceAssets/bodies/<id>.fbx and .glb, pipeline/cozykit/body.py) imports
    as a SkeletalMesh into Gen/Body/<id>/ (cooked; the friends' cook keeps it), its routes tried in a fixed order, the
    route and the bone count logged, and gen_manifest.json lists it in "skeletal"."""

    BODIES = os.path.join(REPO, "Sunturn", "SourceAssets", "bodies")

    def _add_body(self, routes=("fbx", "glb")):
        names = sorted(f for f in os.listdir(self.BODIES) if f.endswith(".asset.json"))
        self.assertTrue(names, "no body in Sunturn/SourceAssets/bodies (python -m cozykit.body ship)")
        bid = names[0][:-len(".asset.json")]
        dst = self.path("SourceAssets", "bodies")
        os.makedirs(dst)
        for r in routes:
            shutil.copyfile(os.path.join(self.BODIES, bid + "." + r), os.path.join(dst, bid + "." + r))
        return bid

    def test_no_body_no_skeletal_section(self):
        m = self.run_setup()
        self.assertValidManifest(m)
        self.assertNotIn("skeletal", m)
        self.assertNotIn("body ", self.log_text().replace("nobody", ""))

    def test_body_imports_as_a_skeletal_mesh_by_the_first_route(self):
        bid = self._add_body()
        m = self.run_setup()
        self.assertValidManifest(m)
        e = m["skeletal"][bid]
        self.assertEqual(e["route"], "fbx")
        self.assertEqual(e["path"], "/Game/Sunturn/Gen/Body/%s/%s.%s" % (bid, bid, bid))
        self.assertEqual(e["bones"], -1)        # the fake has no Python call that counts them: the fallback
        self.assertTrue(e["skeleton"].endswith("%s_Skeleton" % bid))
        self.assertNotIn(bid, m["meshes"])
        self.assertEqual(SIM.assets_under("/Game/Sunturn/Gen/Meshes/" + bid), [])
        self.assertEqual([c for c in SIM.import_calls if c[1] == bid], [("assettools_default", bid)])   # the FBX only
        log = self.log_text()
        self.assertIn("body %s: routes fbx (%s.fbx), glb (%s.glb) (tried in this order)" % (bid, bid, bid), log)
        self.assertRegex(log, r"body %s: route fbx made a SkeletalMesh with bones unknown \(/Game/Sunturn/Gen/Body/%s/" % (bid, bid))
        self.assertIn("body %s: bone count no Python call answered (the game logs the count at start)" % bid, log)
        self.assertRegex(log, r"kit textures %s: NormalGL_body \(compression TC_DEFAULT, srgb False" % bid)
        # what her pictures came with is read, not assumed: the FBX route carries no ORM picture
        self.assertRegex(log, r"body %s: route fbx made a SkeletalMesh .*; colour yes, normal yes, ORM no \(roughness and metal" % bid)
        self.assertRegex(log, r"kit textures %s: NormalGL_body \(.*flip_green False" % bid)
        # her normal map's green-channel fallback walks Gen/Body, as the kit's walks Gen/Kit
        cards = importlib.import_module("sunturn_setup.cards")
        self.assertEqual(cards.set_body_normal_flip(True), 1)
        normal = [p for p in SIM.assets_under("/Game/Sunturn/Gen/Body/" + bid) if p.rsplit("/", 1)[-1].startswith("NormalGL_")]
        self.assertEqual(len(normal), 1)
        self.assertIs(SIM.assets[normal[0]].get_editor_property("flip_green_channel"), True)
        self.assertEqual(cards.set_body_normal_flip(False), 1)
        self.assertEqual(self.summary()[2], 0)
        self.assertRegex(log, r"Sunturn setup finished: \d+ meshes, \d+ sounds, 0 errors, 1 skeletal \(%s\)" % bid)
        # the next start: up to date, nothing imported, the entry carried
        n_calls = len(SIM.import_calls)
        m2 = self.run_setup()
        self.assertEqual(m2["skeletal"][bid]["path"], e["path"])
        self.assertEqual(len(SIM.import_calls), n_calls)
        self.assertIn("body %s: routes fbx (%s.fbx), glb (%s.glb) (tried in this order); up to date" % (bid, bid, bid), self.log_text())

    def test_second_route_when_the_first_makes_no_skeletal_mesh(self):
        bid = self._add_body()
        SIM.no_skeletal_ext = {"fbx"}
        m = self.run_setup()
        self.assertValidManifest(m)
        self.assertEqual(m["skeletal"][bid]["route"], "glb")
        log = self.log_text()
        self.assertIn("strategy fbx failed: import finished without a SkeletalMesh", log)
        self.assertRegex(log, r"body %s: route glb made a SkeletalMesh" % bid)
        self.assertRegex(log, r"body %s: route glb made a SkeletalMesh .*; colour yes, normal yes, ORM yes\n" % bid)
        self.assertIn("by route glb (after fbx: import finished without a SkeletalMesh", log)
        self.assertEqual(self.summary()[2], 0)

    def test_no_route_makes_one(self):
        bid = self._add_body()
        SIM.no_skeletal_ext = {"fbx", "glb"}
        m = self.run_setup()
        self.assertValidManifest(m)
        self.assertNotIn("skeletal", m)
        self.assertTrue(any(bid in x and "import failed" in x for x in m["errors"]))
        self.assertEqual(self.summary()[2], 1)

    def test_a_changed_route_imports_again(self):
        bid = self._add_body()
        self.run_setup()
        n_calls = len(SIM.import_calls)
        with open(self.path("SourceAssets", "bodies", bid + ".glb"), "ab") as fh:
            fh.write(b"\0\0\0\0")
        self.run_setup()
        self.assertEqual(len(SIM.import_calls), n_calls + 1)

    def test_blocking_run_imports_the_body(self):
        bid = self._add_body()
        runner = importlib.import_module("sunturn_setup.runner")
        orig = runner._sleep
        runner._sleep = lambda _s: None
        try:
            self.assertEqual(self.pkg.run_blocking(), 0)
        finally:
            runner._sleep = orig
        m = self.manifest()
        self.assertEqual(m["skeletal"][bid]["route"], "fbx")
        self.assertIn("SunturnSetup: blocking run done, %d imported, 0 failed" % (len(self.mesh_ids) + len(self.audio_ids) + 1),
                      self.log_text())


class BackdropCardTests(SetupTestBase):
    """Pass K: the street's picture cards (SourceAssets/meshes/bkd) import into their own folder, log what
    came with them, and switch to the unlit fallback and back without a new build."""

    BKD = os.path.join(REPO, "Sunturn", "SourceAssets", "meshes", "bkd")

    def _add_card(self):
        cards = sorted(f for f in os.listdir(self.BKD) if f.endswith(".glb") and "_front_" in f)
        self.assertTrue(cards, "no bkd_*_front_* card in the repository")
        dst = self.path("SourceAssets", "meshes", "bkd")
        os.makedirs(dst)
        shutil.copyfile(os.path.join(self.BKD, cards[0]), os.path.join(dst, cards[0]))
        return cards[0][:-4]

    def test_card_imports_into_backdrops(self):
        aid = self._add_card()
        m = self.run_setup()
        self.assertValidManifest(m)
        self.assertTrue(m["meshes"][aid]["path"].startswith("/Game/Sunturn/Gen/Backdrops/%s/" % aid))
        self.assertEqual(m["meshes"][aid]["slots"], ["emit_card"])
        self.assertEqual(SIM.assets_under("/Game/Sunturn/Gen/Meshes/" + aid), [])
        log = self.log_text()
        self.assertRegex(log, r"backdrop card %s: \d+ textures .*material emit_card .*wanted compression TC_BC7" % aid)
        for cal in self.mesh_ids:
            self.assertTrue(m["meshes"][cal]["path"].startswith("/Game/Sunturn/Gen/Meshes/%s/" % cal))

    def test_fallback_switch_and_back(self):
        aid = self._add_card()
        m = self.run_setup()
        cards = importlib.import_module("sunturn_setup.cards")
        mesh = unreal.EditorAssetLibrary.load_asset(m["meshes"][aid]["path"])
        imported = mesh.get_editor_property("static_materials")[0].get_editor_property("material_interface")
        self.assertEqual(cards.use_unlit_cards(), 1)
        sm = mesh.get_editor_property("static_materials")[0]
        mi = sm.get_editor_property("material_interface")
        self.assertEqual(mi.get_path_name(), "/Game/Sunturn/Gen/Backdrops/%s/MI_%s_Card.MI_%s_Card" % (aid, aid, aid))
        self.assertEqual(mi.get_editor_property("parent").get_path_name(), m["enhancements"]["card"]["path"])
        self.assertIn("Picture", mi._texture_params)
        self.assertEqual(str(sm.get_editor_property("material_slot_name")), "emit_card")   # the game's nits still reach it
        self.assertIn(mi.get_path_name(), SIM.mi_updates)
        self.assertEqual(cards.use_unlit_cards(), 1)                                         # twice: same instance, no dialog
        self.assertEqual(SIM.dialogs, 0)
        self.assertEqual(cards.use_imported_cards(), 1)
        back = mesh.get_editor_property("static_materials")[0].get_editor_property("material_interface")
        self.assertIs(back, imported)


class UnderscoreFolderTests(SetupTestBase):
    """The PC's phase 1 round (2026-12-01): the setup's discovery walked into the git-ignored raw Tripo folder
    meshes/tripo_enemies/_raw/<task>/model.glb, logged three "mesh id 'model' appears twice" errors and imported one
    "model" into Gen/Meshes. A folder whose name starts with "_" (or ".") is never entered: meshes and audio alike (the
    audio's _archive_storybook holds the retired sounds, docs/audio/TRIAGE.md)."""

    def _raw_round(self):
        for task in ("a1b2", "c3d4", "e5f6", "g7h8"):
            folder = self.path("SourceAssets", "meshes", "tripo_enemies", "_raw", task)
            os.makedirs(folder)
            _write_dummy_glb(os.path.join(folder, "model.glb"), ["tripo_material_0"])
        tools = self.path("SourceAssets", "meshes", "tripo_enemies", "_tools")
        os.makedirs(tools)
        _write_dummy_glb(os.path.join(tools, "helper_preview.glb"), ["opaque"])
        archive = self.path("SourceAssets", "audio", "_archive_storybook", "sfx")
        os.makedirs(archive)
        with open(os.path.join(archive, "sfx_cmn_hop.wav"), "wb") as fh:
            fh.write(b"RIFF....WAVEfmt retired")

    def test_scan_skips_underscore_folders(self):
        self._raw_round()
        scan = importlib.import_module("sunturn_setup.scan")
        log = importlib.import_module("sunturn_setup.log").LOG
        paths = self.cfg.Paths(self.project, self.path("Saved"), self.path("Saved", "Logs"))
        files, errors = scan.scan_sources(paths, log)
        ids = sorted(f.id for f in files)
        self.assertEqual(errors, [])
        self.assertNotIn("model", ids)
        self.assertNotIn("helper_preview", ids)
        self.assertNotIn("sfx_cmn_hop", ids)
        self.assertEqual(sorted(f.id for f in files if f.kind == "mesh"), self.mesh_ids)

    def test_setup_run_skips_underscore_folders(self):
        self._raw_round()
        m = self.run_setup()
        self.assertValidManifest(m)
        self.assertEqual(sorted(m["meshes"]), self.mesh_ids)
        self.assertEqual(sorted(m["audio"]), self.audio_ids)
        self.assertEqual(m["errors"], [])
        self.assertEqual(self.summary(), (len(self.mesh_ids), len(self.audio_ids), 0))
        log = self.log_text()
        self.assertNotIn("appears twice", log)
        self.assertFalse(any("/model" in p for p in SIM.assets if p.startswith("/Game/Sunturn/Gen/Meshes/")))


class NeverDropOrMoveTests(SetupTestBase):
    """The PC's phase 1 round (2026-12-02): its full run of the setup dropped the townspeople's entries (their files are
    dot-files the scan skips, imported by tripo_npcs/_tools/import_tripo_npcs.py into Gen/TripoNpcs) and moved the hero
    buildings, rooms, kits and creatures that other tools had imported into cooked folders (Gen/TripoDiorama, Gen/Kit,
    Gen/TripoEnemies) into Gen/Meshes, which is never cooked; the PC had to restore the manifest from a copy. A run never
    drops an entry it did not import and never moves an id that already has a cooked home, force=True included."""

    HOME = "/Game/Sunturn/Gen/TripoDiorama/pk_dio_ege_L/StaticMeshes/pk_dio_ege_L.pk_dio_ege_L"

    def _stand_in(self):
        """The procedural stand-in of a hero building's half, in a set folder with no root of its own (Gen/Meshes)."""
        folder = self.path("SourceAssets", "meshes", "kit_scenery")
        os.makedirs(folder, exist_ok=True)
        _write_dummy_glb(os.path.join(folder, "pk_dio_ege_L.glb"), ["opaque"])

    def _valid(self, m):
        self.assertEqual(importlib.import_module("sunturn_setup.manifest").validate(m), [])

    def test_never_cooked_folders_are_the_ini_s(self):
        with io.open(os.path.join(REPO, "Sunturn", "Config", "DefaultGame.ini"), encoding="utf-8") as fh:
            ini = fh.read()
        never = re.findall(r'^\+DirectoriesToNeverCook=\(Path="([^"]+)"\)', ini, re.M)
        always = re.findall(r'^\+DirectoriesToAlwaysCook=\(Path="([^"]+)"\)', ini, re.M)
        self.assertEqual(sorted(self.cfg.NEVER_COOKED_ROOTS), sorted(n for n in never if n.startswith(self.cfg.GEN_ROOT)))
        self.assertIn(self.cfg.GEN_ROOT, always)
        self.assertTrue(self.cfg.is_cooked_path(self.HOME))
        self.assertTrue(self.cfg.is_cooked_path("/Game/Sunturn/Gen/Kit/pk_x/pk_x.pk_x"))
        self.assertFalse(self.cfg.is_cooked_path("/Game/Sunturn/Gen/Meshes/pk_x/pk_x.pk_x"))
        self.assertFalse(self.cfg.is_cooked_path("/Game/Sunturn/Gen/Exp/pk_x/pk_x.pk_x"))
        self.assertFalse(self.cfg.is_cooked_path("/Game/Elsewhere/pk_x.pk_x"))

    def test_a_cooked_home_elsewhere_is_never_moved(self):
        self._stand_in()
        _place_mesh(self.HOME)
        self.write_manifest(meshes={"pk_dio_ege_L": _entry(self.HOME)})
        for force in (False, True):
            SIM.import_calls[:] = []
            SIM.load_calls[:] = []
            m = self.run_setup(force=force)
            self._valid(m)
            self.assertEqual(m["meshes"]["pk_dio_ege_L"], _entry(self.HOME))
            self.assertNotIn("pk_dio_ege_L", [s for _x, s in SIM.import_calls])
            self.assertEqual(SIM.assets_under("/Game/Sunturn/Gen/Meshes/pk_dio_ege_L"), [])
            self.assertEqual(sorted(k for k in m["meshes"] if k != "pk_dio_ege_L"), self.mesh_ids)
            self.assertIn("1 meshes kept where they are (a cooked home of their own, made by another tool; the setup "
                          "neither imports nor moves them, even with force=True): pk_dio_ege_L "
                          "(/Game/Sunturn/Gen/TripoDiorama/pk_dio_ege_L/StaticMeshes)", self.log_text())
            self.assertNotIn(self.HOME, SIM.load_calls)     # the other tool's mesh is not loaded (no instancing pass)
            self.assertEqual(self.summary()[2], 0)

    def test_an_earlier_move_on_record_does_not_move_it_again(self):
        """The PC's way back: the manifest put back from its copy while the import state still records the stand-in that
        the bad run imported into Gen/Meshes (same bytes, asset there): the record's path must not win."""
        self._stand_in()
        first = self.run_setup()["meshes"]["pk_dio_ege_L"]["path"]     # no entry yet: the stand-in, as before
        self.assertTrue(first.startswith("/Game/Sunturn/Gen/Meshes/pk_dio_ege_L/"))
        _place_mesh(self.HOME)
        m = self.manifest()
        m["meshes"]["pk_dio_ege_L"] = _entry(self.HOME)
        self.write_manifest(m)
        SIM.import_calls[:] = []
        m2 = self.run_setup()
        self.assertEqual(m2["meshes"]["pk_dio_ege_L"], _entry(self.HOME))
        self.assertEqual(SIM.import_calls, [])

    def test_a_home_whose_asset_is_gone_is_imported_as_before(self):
        self._stand_in()
        self.write_manifest(meshes={"pk_dio_ege_L": _entry(self.HOME)})     # the asset is not in the project
        m = self.run_setup()
        self.assertTrue(m["meshes"]["pk_dio_ege_L"]["path"].startswith("/Game/Sunturn/Gen/Meshes/pk_dio_ege_L/"))
        self.assertIn("mesh pk_dio_ege_L: its manifest entry names %s, which is not in the project; importing "
                      "meshes/kit_scenery/pk_dio_ege_L.glb into /Game/Sunturn/Gen/Meshes/pk_dio_ege_L" % self.HOME,
                      self.log_text())

    def test_an_entry_in_a_never_cooked_folder_moves_to_its_set_root(self):
        """Gen/Meshes is no home: a set that has a cooked root of its own (props) is imported there, as before."""
        dst = self.path("SourceAssets", "meshes", "props")
        os.makedirs(dst)
        shutil.copyfile(os.path.join(REPO, "Sunturn", "SourceAssets", "meshes", "props", "pk_prop_crate.glb"),
                        os.path.join(dst, "pk_prop_crate.glb"))
        old = "/Game/Sunturn/Gen/Meshes/pk_prop_crate/StaticMeshes/pk_prop_crate.pk_prop_crate"
        _place_mesh(old)
        self.write_manifest(meshes={"pk_prop_crate": _entry(old)})
        m = self.run_setup()
        self.assertTrue(m["meshes"]["pk_prop_crate"]["path"].startswith("/Game/Sunturn/Gen/Props/pk_prop_crate/"))
        self.assertIn("pk_prop_crate", [s for _x, s in SIM.import_calls])

    def test_entries_without_a_source_file_are_kept(self):
        npcs = self.path("SourceAssets", "meshes", "tripo_npcs")
        os.makedirs(npcs)
        _write_dummy_glb(os.path.join(npcs, ".pk_npc_ege.glb"), ["opaque"])     # a dot-file: the scan skips it
        npc = "/Game/Sunturn/Gen/TripoNpcs/pk_npc_ege/StaticMeshes/pk_npc_ege.pk_npc_ege"
        _place_mesh(npc)
        lost = "/Game/Sunturn/Gen/Kit/pk_lost_piece/StaticMeshes/pk_lost_piece.pk_lost_piece"     # its asset is gone
        bell = "/Game/Sunturn/Gen/Audio/amb_old_bell.amb_old_bell"
        sound = unreal.SoundWave()._place(bell)
        sound._visible = True
        self.write_manifest(meshes={"pk_npc_ege": _entry(npc), "pk_lost_piece": _entry(lost)},
                            audio={"amb_old_bell": {"path": bell}})
        man = importlib.import_module("sunturn_setup.manifest")
        written = []
        orig = man.write

        def record(path, data, log, note=""):
            written.append((note, json.loads(json.dumps(data))))
            return orig(path, data, log, note)
        man.write = record
        try:
            m = self.run_setup()
        finally:
            man.write = orig
        self._valid(m)
        self.assertEqual(m["meshes"]["pk_npc_ege"], _entry(npc))
        self.assertEqual(m["meshes"]["pk_lost_piece"], _entry(lost))
        self.assertEqual(m["audio"]["amb_old_bell"], {"path": bell})
        self.assertEqual(sorted(m["meshes"]), sorted(self.mesh_ids + ["pk_lost_piece", "pk_npc_ege"]))
        # every manifest the run wrote has them, the intermediate one too (an editor closed mid-run loses nothing)
        self.assertTrue(any(note.startswith("intermediate") for note, _d in written))
        for note, data in written:
            self.assertEqual(data["meshes"]["pk_npc_ege"], _entry(npc), note)
            self.assertEqual(data["audio"]["amb_old_bell"], {"path": bell}, note)
        log = self.log_text()
        self.assertRegex(log, r"INFO  2 mesh entries kept from the previous manifest with no source file in this scan "
                              r"\(imported by another tool, or their source was removed\): pk_lost_piece, pk_npc_ege")
        self.assertRegex(log, r"WARN  1 of those mesh entries name an asset that is not in the project \(kept all the "
                              r"same; the game shows a stand-in for it\): pk_lost_piece")
        self.assertRegex(log, r"INFO  1 audio entries kept from the previous manifest")
        self.assertNotIn("dropped", log)
        self.assertEqual(self.summary(), (len(self.mesh_ids) + 2, len(self.audio_ids) + 1, 0))
        m2 = self.run_setup()                     # and the next start keeps them again
        self.assertEqual(m2["meshes"]["pk_npc_ege"], _entry(npc))
        self.assertEqual(m2["meshes"]["pk_lost_piece"], _entry(lost))


class CardMaterialTests(SetupTestBase):
    """The PC's phase 1 round (2026-12-02): its full run imported the 17 chapter cards bkd_ch* again (another tool had
    brought them in, so the setup had no record of them) and replaced their 2K card materials MI_<id>_Card with the
    importer's emit_card (an import empties the card's folder first); six cards then showed their older 1376 px
    paintings. A card with its own MI_<id>_Card is never imported again, force=True included."""

    BKD = BackdropCardTests.BKD

    def _card_on_its_material(self):
        aid = BackdropCardTests._add_card(self)
        m = self.run_setup()
        cards = importlib.import_module("sunturn_setup.cards")
        self.assertEqual(cards.use_unlit_cards(), 1)
        mesh = unreal.EditorAssetLibrary.load_asset(m["meshes"][aid]["path"])
        mi = mesh.get_editor_property("static_materials")[0].get_editor_property("material_interface")
        self.assertEqual(mi.get_path_name(), "/Game/Sunturn/Gen/Backdrops/%s/MI_%s_Card.MI_%s_Card" % (aid, aid, aid))
        return aid, m["meshes"][aid], mesh, mi

    def _forget_the_state(self):
        """As on the PC: the import state has no record of the card (another tool imported it)."""
        os.remove(self.path("Saved", "SunturnImportState.json"))

    def _slot_material(self, mesh):
        return mesh.get_editor_property("static_materials")[0].get_editor_property("material_interface")

    def test_a_card_with_its_own_material_is_never_imported_again(self):
        aid, entry, mesh, mi = self._card_on_its_material()
        SIM.import_calls[:] = []
        self.assertEqual(self.run_setup()["meshes"][aid], entry)      # an ordinary start: up to date
        self.assertEqual(SIM.import_calls, [])
        self._forget_the_state()
        with open(self.path("SourceAssets", "meshes", "bkd", aid + ".glb"), "ab") as fh:
            fh.write(b"\0\0\0\0")                                     # and the file changed
        for force, reason in ((False, "new"), (True, "forced")):
            SIM.import_calls[:] = []
            m = self.run_setup(force=force)
            self.assertNotIn(aid, [s for _x, s in SIM.import_calls])
            self.assertEqual(m["meshes"][aid], entry)
            self.assertIs(SIM.assets.get(mi.get_path_name()), mi)      # not deleted, not made anew
            self.assertIs(SIM.assets.get(entry["path"]), mesh)
            self.assertIs(self._slot_material(mesh), mi)                 # still on the card
            self.assertIn("WARN  backdrop card %s: not imported (%s) - it has its own card material %s, which an "
                          "import would replace" % (aid, reason, mi.get_path_name()), self.log_text())
            self.assertEqual(self.summary()[2], 0)
        # the way to import it all the same: the material deleted first (a force delete clears the mesh's slot)
        unreal.EditorAssetLibrary.delete_asset(mi.get_path_name())
        mats = mesh.get_editor_property("static_materials")
        mats[0].set_editor_property("material_interface", None)
        mesh.set_editor_property("static_materials", mats)
        SIM.import_calls[:] = []
        m = self.run_setup()
        self.assertIn(aid, [s for _x, s in SIM.import_calls])
        self.assertEqual(m["meshes"][aid]["slots"], ["emit_card"])

    def test_a_card_material_elsewhere_is_found_on_the_card(self):
        """The PC's 2K repair was a script of its own: its MI_<id>_Card may live outside the card's folder."""
        aid = BackdropCardTests._add_card(self)
        m = self.run_setup()
        mesh = unreal.EditorAssetLibrary.load_asset(m["meshes"][aid]["path"])
        other = "/Game/Sunturn/Gen/Cards2K/MI_%s_Card.MI_%s_Card" % (aid, aid)
        mi = unreal.MaterialInstanceConstant()._place(other)
        mi._visible = True
        mats = mesh.get_editor_property("static_materials")
        mats[0].set_editor_property("material_interface", mi)
        mesh.set_editor_property("static_materials", mats)
        self._forget_the_state()
        SIM.import_calls[:] = []
        m2 = self.run_setup(force=True)
        self.assertNotIn(aid, [s for _x, s in SIM.import_calls])
        self.assertEqual(m2["meshes"][aid], m["meshes"][aid])
        self.assertIs(self._slot_material(mesh), mi)
        self.assertIn("own card material %s" % other, self.log_text())

    def test_a_card_material_without_its_card_is_an_error_not_an_import(self):
        aid, entry, mesh, mi = self._card_on_its_material()
        unreal.EditorAssetLibrary.delete_asset(entry["path"])           # the card's mesh gone, its material there
        self._forget_the_state()
        SIM.import_calls[:] = []
        m = self.run_setup()
        self.assertNotIn(aid, [s for _x, s in SIM.import_calls])
        self.assertIs(SIM.assets.get(mi.get_path_name()), mi)
        self.assertNotIn(aid, m["meshes"])
        self.assertEqual(len(m["errors"]), 1)
        self.assertIn("backdrop card %s: it has its own card material %s but no card mesh to go with it; not imported"
                      % (aid, mi.get_path_name()), m["errors"][0])


class NamedSetsTests(SetupTestBase):
    """The director's order after the PC's phase 1 round (2026-12-02): a run of named sets imports only
    SourceAssets/meshes/<set>/ of each and merges their entries into the existing manifest; no other entry, no sound,
    no body, no enhancement material, no other asset and no card is touched. PC round 1 imports combatfx, props, foes
    and kit that way (sunturn_setup.run_blocking(sets=[...]))."""

    MESHES = ReworkSetTests.MESHES
    BKD = BackdropCardTests.BKD

    def setUp(self):
        SetupTestBase.setUp(self)
        self.runner = importlib.import_module("sunturn_setup.runner")
        self._orig_sleep = self.runner._sleep
        self.runner._sleep = lambda _s: None

    def tearDown(self):
        self.runner._sleep = self._orig_sleep
        SetupTestBase.tearDown(self)

    def _add(self, set_name, ids):
        ReworkSetTests._add(self, set_name, ids)

    def _manifest_bytes(self):
        with open(self.path("Content", "Sunturn", "Data", "gen_manifest.json"), "rb") as fh:
            return fh.read()

    def test_named_sets_merge_and_touch_nothing_else(self):
        # the project as the PC has it: a full run's manifest, a card on its own material, a townsperson another tool
        # imported, an earlier error line of a named set and one of something else
        aid = BackdropCardTests._add_card(self)
        self.run_setup()
        cards = importlib.import_module("sunturn_setup.cards")
        self.assertEqual(cards.use_unlit_cards(), 1)
        m0 = self.manifest()
        npc = "/Game/Sunturn/Gen/TripoNpcs/pk_npc_ege/StaticMeshes/pk_npc_ege.pk_npc_ege"
        _place_mesh(npc)
        m0["meshes"]["pk_npc_ege"] = _entry(npc)
        m0["errors"] = ["mesh id 'pk_fx_ember' appears twice (meshes/combatfx/pk_fx_ember.glb and "
                        "meshes/combatfx/old/pk_fx_ember.glb); second one ignored",
                        "audio amb_rain (audio/ambience/amb_rain.ogg): import failed (soundfactory: timed out)"]
        self.write_manifest(m0)
        with open(self.path("SourceAssets", "meshes", "cal", self.mesh_ids[0] + ".glb"), "ab") as fh:
            fh.write(b"\0\0\0\0")                       # a changed file outside the sets: a full run would import it
        self._add("combatfx", ("pk_fx_slash_arc", "pk_fx_ember"))
        self._add("props", ("pk_prop_crate",))
        before = dict(SIM.assets)
        saved_before = len(SIM.saved_dirs)
        SIM.import_calls[:] = []
        SIM.mi_updates[:] = []
        self.assertEqual(self.pkg.run_blocking(sets=["props", "combatfx"]), 0)
        self.assertEqual(SIM.dialogs, 0)
        m = self.manifest()
        self.assertEqual(importlib.import_module("sunturn_setup.manifest").validate(m), [])
        new = ["pk_fx_ember", "pk_fx_slash_arc", "pk_prop_crate"]
        self.assertEqual(sorted(s for _x, s in SIM.import_calls), new)
        for fx in new[:2]:
            self.assertTrue(m["meshes"][fx]["path"].startswith("/Game/Sunturn/Gen/CombatFx/%s/" % fx))
        self.assertTrue(m["meshes"]["pk_prop_crate"]["path"].startswith("/Game/Sunturn/Gen/Props/pk_prop_crate/"))
        # every other entry and section as it was; the named set's old error line gone, the other kept
        self.assertEqual(sorted(m["meshes"]), sorted(list(m0["meshes"]) + new))
        for key, value in m0["meshes"].items():
            self.assertEqual(m["meshes"][key], value, key)
        self.assertEqual(m["audio"], m0["audio"])
        self.assertEqual(m["enhancements"], m0["enhancements"])
        self.assertEqual(m["errors"], [m0["errors"][1]])
        # no other asset deleted, made anew, updated or saved; the card on its own material
        for path, obj in before.items():
            self.assertIs(SIM.assets.get(path), obj, path)
        named = ("/Game/Sunturn/Gen/CombatFx/", "/Game/Sunturn/Gen/Props/")
        self.assertEqual([p for p in SIM.mi_updates if not p.startswith(named)], [])
        self.assertEqual(sorted(SIM.saved_dirs[saved_before:]),
                         ["/Game/Sunturn/Gen/CombatFx/pk_fx_ember", "/Game/Sunturn/Gen/CombatFx/pk_fx_slash_arc",
                          "/Game/Sunturn/Gen/Props/pk_prop_crate"])
        card = unreal.EditorAssetLibrary.load_asset(m0["meshes"][aid]["path"])
        self.assertTrue(card.get_editor_property("static_materials")[0].get_editor_property("material_interface")
                        .get_path_name().endswith("/MI_%s_Card.MI_%s_Card" % (aid, aid)))
        log = self.log_text()
        self.assertIn("starting (force=False, engine 5.8.4, only the sets combatfx, props)", log)
        self.assertIn("(only meshes/combatfx, meshes/props); 3 to import", log)
        self.assertIn("enhancement materials not touched (a run of named sets)", log)
        self.assertNotIn("enhancement glow", log)
        self.assertRegex(log, r"Sunturn setup finished: %d meshes, %d sounds, 0 errors, only the sets combatfx, props: "
                              r"3 imported, 0 already in place" % (len(m["meshes"]), len(m["audio"])))
        self.assertRegex(log, r"SunturnSetup: blocking run done, 3 imported, 0 failed\n$")
        self.assertEqual(self.pkg.status()["sets"], ["combatfx", "props"])
        # again: nothing to import, the same entries
        SIM.import_calls[:] = []
        self.assertEqual(self.pkg.run_blocking(sets=["combatfx", "props"]), 0)
        self.assertEqual(SIM.import_calls, [])
        self.assertEqual(self.manifest()["meshes"], m["meshes"])
        self.assertIn("only the sets combatfx, props: 0 imported, 3 already in place", self.log_text())
        # a full run after it keeps the sets' entries, the townsperson and the card, and imports the changed file
        m3 = self.run_setup()
        self.assertEqual([s for _x, s in SIM.import_calls], [self.mesh_ids[0]])
        for key in new + ["pk_npc_ege", aid]:
            self.assertEqual(m3["meshes"][key], m["meshes"][key], key)

    def test_the_ticked_run_takes_sets_too(self):
        m0 = self.run_setup()
        self._add("props", ("pk_prop_crate",))
        SIM.import_calls[:] = []
        self.assertTrue(self.pkg.run(sets="props"))          # one name, or names separated by commas
        SIM.run_until_idle()
        self.assertEqual(SIM.callback_errors, [])
        self.assertEqual([s for _x, s in SIM.import_calls], ["pk_prop_crate"])
        m = self.manifest()
        self.assertTrue(m["meshes"]["pk_prop_crate"]["path"].startswith("/Game/Sunturn/Gen/Props/pk_prop_crate/"))
        for key, value in m0["meshes"].items():
            self.assertEqual(m["meshes"][key], value)
        self.assertEqual(m["audio"], m0["audio"])

    def test_wrong_sets_do_not_start(self):
        self.run_setup()
        raw = self._manifest_bytes()
        for bad in ([], "", ["../meshes"], ["_raw"], ["Props"], ["props", "a/b"], 5):
            self.assertEqual(self.pkg.run_blocking(sets=bad), -1, bad)
            self.assertIn("ERROR setup not started: ", self.log_text())
            self.assertEqual(self._manifest_bytes(), raw)
            self.assertEqual(self.pkg.status()["phase"], "done")
        self.assertFalse(self.pkg.run(sets=["_tools"]))
        self.assertEqual(SIM.callbacks, {})
        # the PC brief's form: one string of names separated by commas (PowerShell's quotes), sorted and made unique
        self.assertEqual(self.runner.set_names("combatfx,props, foes,kit,props"), (("combatfx", "foes", "kit", "props"), ""))
        self.assertEqual(self.runner.set_names(None), (None, ""))

    def test_a_named_set_without_its_folder(self):
        m0 = self.run_setup()
        self._add("props", ("pk_prop_crate",))
        self.assertEqual(self.pkg.run_blocking(sets=["foes", "props"]), 1)
        m = self.manifest()
        self.assertEqual(m["errors"], ["set foes: no folder meshes/foes (nothing imported for it)"])
        self.assertIn("pk_prop_crate", m["meshes"])
        for key, value in m0["meshes"].items():
            self.assertEqual(m["meshes"][key], value)
        # once the parts are there, the line goes and the parts come in
        foes = self.path("SourceAssets", "meshes", "foes")
        os.makedirs(foes)
        _write_dummy_glb(os.path.join(foes, "pk_foe_moth_body.glb"), ["opaque"])
        self.assertEqual(self.pkg.run_blocking(sets=["foes"]), 0)
        m2 = self.manifest()
        self.assertEqual(m2["errors"], [])
        self.assertTrue(m2["meshes"]["pk_foe_moth_body"]["path"].startswith("/Game/Sunturn/Gen/Foes/pk_foe_moth_body/"))
        self.assertEqual(m2["meshes"]["pk_prop_crate"], m["meshes"]["pk_prop_crate"])

    def test_a_named_set_keeps_a_cooked_home_too(self):
        """A run of named sets keeps the rules of every run: the kit set's id that another tool placed elsewhere stays."""
        kit = self.path("SourceAssets", "meshes", "kit")
        os.makedirs(kit)
        _write_dummy_glb(os.path.join(kit, "pk_light_bridge.glb"), ["opaque"])
        home = "/Game/Sunturn/Gen/TripoKit/pk_light_bridge/pk_light_bridge.pk_light_bridge"
        _place_mesh(home)
        self.write_manifest(meshes={"pk_light_bridge": _entry(home)})
        self.assertEqual(self.pkg.run_blocking(sets=["kit"]), 0)
        self.assertEqual(SIM.import_calls, [])
        self.assertEqual(self.manifest()["meshes"], {"pk_light_bridge": _entry(home)})


class ManifestGuardTests(unittest.TestCase):
    """tools/manifest_guard.py, the PC round's check after a run of named sets: with the copy of gen_manifest.json taken
    before the run, exit 0 when nothing outside the named sets changed, 2 (each change named) when something did."""

    TOOL = os.path.join(REPO, "tools", "manifest_guard.py")

    def setUp(self):
        os.makedirs(SCRATCH, exist_ok=True)
        self.tmp = tempfile.mkdtemp(prefix="guard_", dir=SCRATCH)
        self.source = os.path.join(self.tmp, "meshes")
        for set_name, ids in (("combatfx", ("pk_fx_ember",)), ("foes", ("pk_foe_moth_body", "pk_foe_moth_wing_l"))):
            os.makedirs(os.path.join(self.source, set_name))
            for aid in ids:
                _write_dummy_glb(os.path.join(self.source, set_name, aid + ".glb"), ["opaque"])
        os.makedirs(os.path.join(self.source, "foes", "_raw"))
        _write_dummy_glb(os.path.join(self.source, "foes", "_raw", "model.glb"), ["opaque"])
        self.before = {"version": 1, "engine_version": "5.8.4", "generated_at": "2026-12-02T10:00:00+00:00",
                       "meshes": {"pk_npc_ege": _entry("/Game/Sunturn/Gen/TripoNpcs/pk_npc_ege/a.a"),
                                  "pk_foe_moth_body": _entry("/Game/Sunturn/Gen/Foes/pk_foe_moth_body/a.a"),
                                  "model": _entry("/Game/Sunturn/Gen/Meshes/model/a.a")},
                       "audio": {"amb_wind": {"path": "/Game/Sunturn/Gen/Audio/amb_wind.amb_wind"}},
                       "enhancements": {"glow": {"ok": True, "path": "/Game/Sunturn/Gen/Materials/M.M"}},
                       "errors": ["an old line"]}

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def _run(self, after, sets="combatfx,foes", before=None):
        b = os.path.join(self.tmp, "before.json")
        a = os.path.join(self.tmp, "after.json")
        for path, data in ((b, self.before if before is None else before), (a, after)):
            with io.open(path, "w", encoding="utf-8", newline="\r\n") as fh:
                fh.write(data if isinstance(data, str) else json.dumps(data, indent=2))
        p = subprocess.run([sys.executable, "-I", self.TOOL, "--before", b, "--after", a, "--sets", sets,
                            "--source", self.source], capture_output=True, text=True, encoding="utf-8")
        return p.returncode, p.stdout + p.stderr

    def _after(self):
        return json.loads(json.dumps(self.before))

    def test_only_the_named_sets_changed(self):
        after = self._after()
        after["meshes"]["pk_fx_ember"] = _entry("/Game/Sunturn/Gen/CombatFx/pk_fx_ember/a.a")
        after["meshes"]["pk_foe_moth_body"] = _entry("/Game/Sunturn/Gen/Foes/pk_foe_moth_body/b.b")
        after["errors"] = []
        after["generated_at"] = "2026-12-02T11:00:00+00:00"
        rc, out = self._run(after)
        self.assertEqual(rc, 0, out)
        self.assertIn("meshes.pk_fx_ember added", out)
        self.assertIn("meshes.pk_foe_moth_body changed", out)
        self.assertIn("errors: 1 line gone", out)
        self.assertIn("TAMAM", out)
        rc, out = self._run(self._after())
        self.assertEqual(rc, 0, out)
        self.assertIn("0 entries of the named sets changed", out)

    def test_anything_outside_the_sets_stops_the_round(self):
        cases = []
        a = self._after()
        del a["meshes"]["pk_npc_ege"]
        cases.append((a, "meshes.pk_npc_ege removed"))
        a = self._after()
        a["meshes"]["pk_npc_ege"]["path"] = "/Game/Sunturn/Gen/Meshes/pk_npc_ege/a.a"
        cases.append((a, "meshes.pk_npc_ege changed (/Game/Sunturn/Gen/TripoNpcs/pk_npc_ege/a.a -> "
                         "/Game/Sunturn/Gen/Meshes/pk_npc_ege/a.a)"))
        a = self._after()
        a["meshes"]["model"]["slots"] = ["other"]           # a file under a "_" folder is not the set's
        cases.append((a, "meshes.model changed"))
        a = self._after()
        a["meshes"]["pk_kit_new"] = _entry("/Game/Sunturn/Gen/Kit/pk_kit_new/a.a")
        cases.append((a, "meshes.pk_kit_new added"))
        a = self._after()
        a["audio"] = {}
        cases.append((a, "audio.amb_wind removed"))
        a = self._after()
        a["enhancements"]["glow"]["ok"] = False
        cases.append((a, "enhancements.glow changed"))
        a = self._after()
        a["skeletal"] = {"body_r3_e": {"path": "/Game/Sunturn/Gen/Body/body_r3_e/a.a", "route": "fbx", "bones": 81}}
        cases.append((a, "skeletal.body_r3_e added"))
        a = self._after()
        a["version"] = 2
        cases.append((a, "version changed"))
        for after, line in cases:
            rc, out = self._run(after)
            self.assertEqual(rc, 2, out)
            self.assertIn(line, out)
            self.assertIn("DUR", out)

    def test_wrong_files_or_arguments(self):
        rc, out = self._run("{ broken")
        self.assertEqual(rc, 1, out)
        rc, out = self._run(self._after(), sets="")
        self.assertEqual(rc, 1, out)
        rc, out = self._run(self._after(), sets="../x")
        self.assertEqual(rc, 1, out)
        p = subprocess.run([sys.executable, "-I", self.TOOL, "--check"], capture_output=True, text=True)
        self.assertEqual(p.returncode, 1)

    def test_a_named_set_without_its_folder_is_said(self):
        after = self._after()
        rc, out = self._run(after, sets="combatfx,props")
        self.assertEqual(rc, 0, out)
        self.assertIn("set props: no folder", out)

    def test_after_a_real_run_of_named_sets(self):
        """End to end with the setup against the fake: back up, run the named sets, compare."""
        case = NamedSetsTests("test_named_sets_merge_and_touch_nothing_else")
        case.setUp()
        try:
            case.run_setup()
            npc = "/Game/Sunturn/Gen/TripoNpcs/pk_npc_ege/StaticMeshes/pk_npc_ege.pk_npc_ege"
            _place_mesh(npc)
            m0 = case.manifest()
            m0["meshes"]["pk_npc_ege"] = _entry(npc)
            case.write_manifest(m0)
            backup = os.path.join(self.tmp, "gen_manifest_before.json")
            shutil.copyfile(case.path("Content", "Sunturn", "Data", "gen_manifest.json"), backup)
            case._add("props", ("pk_prop_crate", "pk_prop_barrel"))
            self.assertEqual(case.pkg.run_blocking(sets=["props"]), 0)
            p = subprocess.run([sys.executable, "-I", self.TOOL, "--before", backup,
                                "--after", case.path("Content", "Sunturn", "Data", "gen_manifest.json"),
                                "--sets", "props", "--source", case.path("SourceAssets", "meshes")],
                               capture_output=True, text=True, encoding="utf-8")
            self.assertEqual(p.returncode, 0, p.stdout + p.stderr)
            self.assertIn("2 entries of the named sets changed", p.stdout)
            # the old full run's damage, done by hand: the guard stops it
            m = case.manifest()
            del m["meshes"]["pk_npc_ege"]
            case.write_manifest(m)
            p = subprocess.run([sys.executable, "-I", self.TOOL, "--before", backup,
                                "--after", case.path("Content", "Sunturn", "Data", "gen_manifest.json"),
                                "--sets", "props", "--source", case.path("SourceAssets", "meshes")],
                               capture_output=True, text=True, encoding="utf-8")
            self.assertEqual(p.returncode, 2, p.stdout + p.stderr)
            self.assertIn("meshes.pk_npc_ege removed", p.stdout)
        finally:
            case.tearDown()


class UseEnemiesTests(unittest.TestCase):
    """The packaging guard for the four combat creatures' parts (the owner's order: use_enemies.py --check beside
    use_hero_buildings.py and use_npcs.py; Paketle.bat runs it before packaging): 0 errors when every part of the moth, the
    beetle, the crow and keeper I is in gen_manifest.json under /Game/Sunturn/Gen/Foes/<id>/ and on disk; a clear Turkish
    line (and exit 2) when one is not."""

    TOOL = os.path.join(REPO, "Sunturn", "SourceAssets", "meshes", "tripo_enemies", "_tools", "use_enemies.py")
    PARTS = ("pk_foe_moth_body", "pk_foe_moth_wing_l", "pk_foe_moth_wing_r", "pk_foe_beetle_body", "pk_foe_beetle_claw_l",
             "pk_foe_beetle_claw_r", "pk_foe_beetle_legs_l", "pk_foe_beetle_legs_r", "pk_foe_crow_body", "pk_foe_crow_wing_l",
             "pk_foe_crow_wing_r", "pk_foe_crow_head", "pk_keeper1_body", "pk_keeper1_head", "pk_keeper1_arm_r",
             "pk_keeper1_arm_l", "pk_keeper1_cloak")

    def setUp(self):
        os.makedirs(SCRATCH, exist_ok=True)
        self.tmp = tempfile.mkdtemp(prefix="e_", dir=SCRATCH)
        self.project = os.path.join(self.tmp, "Sunturn")
        tools = os.path.join(self.project, "SourceAssets", "meshes", "tripo_enemies", "_tools")
        os.makedirs(tools)
        shutil.copyfile(self.TOOL, os.path.join(tools, "use_enemies.py"))
        self.tool = os.path.join(tools, "use_enemies.py")
        os.makedirs(os.path.join(self.project, "Content", "Sunturn", "Data"))
        os.makedirs(os.path.join(self.project, "SourceAssets", "meshes", "foes"))

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def _place(self, part, split=True, imported=True, listed=True):
        if split:
            with open(os.path.join(self.project, "SourceAssets", "meshes", "foes", part + ".glb"), "wb") as fh:
                fh.write(b"glTF")
        path = "/Game/Sunturn/Gen/Foes/%s/%s.%s" % (part, part, part)
        if imported:
            folder = os.path.join(self.project, "Content", "Sunturn", "Gen", "Foes", part)
            os.makedirs(folder, exist_ok=True)
            with open(os.path.join(folder, part + ".uasset"), "wb") as fh:
                fh.write(b"uasset")
        return (part, {"path": path, "slots": ["opaque"], "bounds_cm": [0, 0, 0, 1, 1, 1]}) if listed else None

    def _run(self, entries):
        man = {"version": 1, "meshes": dict(e for e in entries if e is not None), "audio": {}, "enhancements": {}, "errors": []}
        with io.open(os.path.join(self.project, "Content", "Sunturn", "Data", "gen_manifest.json"), "w", encoding="utf-8") as fh:
            json.dump(man, fh)
        r = subprocess.run([sys.executable, "-I", self.tool, "--check"], capture_output=True, text=True)
        return r.returncode, r.stdout

    def test_every_part_in_place(self):
        rc, out = self._run([self._place(p) for p in self.PARTS])
        self.assertEqual(rc, 0, out)
        self.assertIn("17 creature parts checked", out)
        self.assertIn("0 errors", out)

    def test_a_creature_not_split_yet_is_a_warning(self):
        # the repair after the integration's review (finding 4): the PC brief lets a creature that will not cut stay grey
        # stand-in boxes, so a creature none of whose parts is split is a Turkish warning and packaging goes on (exit 0)
        keeper = [p for p in self.PARTS if p.startswith("pk_keeper1_")]
        entries = [self._place(p) for p in self.PARTS if p not in keeper]
        entries += [self._place(p, split=False, imported=False, listed=False) for p in keeper]
        rc, out = self._run(entries)
        self.assertEqual(rc, 0, out)
        self.assertIn("UYARI pk_keeper1_cloak: henuz parcalara bolunmedi (pk_boss_warden, tur keeper1): gri yer tutucu kutu", out)
        self.assertIn("UYARI: 5 / 17 yaratik parcasi henuz bolunmedi", out)
        self.assertIn("0 errors, 5 not split yet", out)
        self.assertNotIn("HATA", out)

    def test_a_part_split_but_not_imported_stops_it(self):
        entries = [self._place(p) for p in self.PARTS[1:-5]]
        entries.append(self._place(self.PARTS[0], listed=False))                         # split, not imported
        entries += [self._place(p, split=False, imported=False, listed=False) for p in self.PARTS[-5:]]   # keeper I not split
        rc, out = self._run(entries)
        self.assertEqual(rc, 2, out)
        self.assertIn("HATA pk_foe_moth_body: oyunun listesinde yok: editor kurulumunu bir kez calistirin", out)
        self.assertIn("UYARI pk_keeper1_cloak: henuz parcalara bolunmedi (pk_boss_warden, tur keeper1)", out)
        self.assertIn("HATA: 1 / 17 yaratik parcasi", out)
        self.assertIn("UYARI: 5 / 17 yaratik parcasi henuz bolunmedi", out)

    def test_a_creature_split_only_in_part_stops_it(self):
        # the moth's body split and imported, its wings never split: the split went wrong, not "not split yet"
        entries = [self._place(p) for p in self.PARTS if not p.startswith("pk_foe_moth_wing")]
        entries += [self._place(p, split=False, imported=False, listed=False) for p in self.PARTS if p.startswith("pk_foe_moth_wing")]
        rc, out = self._run(entries)
        self.assertEqual(rc, 2, out)
        self.assertIn("HATA pk_foe_moth_wing_l: pk_enemy_moth'in oteki parcalari bolundu, bu parca yok", out)
        self.assertNotIn("UYARI", out)

    def test_a_part_listed_elsewhere_or_not_on_disk(self):
        entries = [self._place(p) for p in self.PARTS[2:]]
        wrong = self._place(self.PARTS[0])
        entries.append((wrong[0], {"path": "/Game/Sunturn/Gen/Meshes/x/x.x", "slots": [], "bounds_cm": [0, 0, 0, 1, 1, 1]}))
        entries.append(self._place(self.PARTS[1], imported=False))
        rc, out = self._run(entries)
        self.assertEqual(rc, 2, out)
        self.assertIn("pk_foe_moth_body: yanlis yeri gosteriyor", out)
        self.assertIn("pk_foe_moth_wing_l: parcanin dosyasi diskte yok", out)

    def test_no_manifest_is_a_file_error(self):
        r = subprocess.run([sys.executable, "-I", self.tool, "--check"], capture_output=True, text=True)
        self.assertEqual(r.returncode, 1)
        self.assertIn("gen_manifest.json okunamadi", r.stdout)


class StaticChecks(unittest.TestCase):
    def test_python39_syntax(self):
        for path in _package_sources():
            with io.open(path, encoding="utf-8") as fh:
                ast.parse(fh.read(), filename=path, feature_version=(3, 9))

    def test_every_unreal_name_is_in_the_facts(self):
        allowed = _facts_python_names()
        used = set()
        for path in _package_sources():
            with io.open(path, encoding="utf-8") as fh:
                src = fh.read()
            tree = ast.parse(src)
            for node in ast.walk(tree):
                if isinstance(node, ast.Attribute) and isinstance(node.value, ast.Name) \
                        and node.value.id in ("unreal", "_unreal"):
                    used.add(node.attr)
            # names reached through strings: getattr(unreal, "X"), enum_value("Enum", ...), _expr(.., "Class")
            used.update(re.findall(r'"(MaterialExpression[A-Za-z0-9]+)"', src))
            used.update(re.findall(r'getattr\((?:unreal|_unreal), "([A-Za-z0-9_]+)"', src))
            used.update(re.findall(r'enum_value\("([A-Za-z0-9]+)"', src))
            used.update(re.findall(r'_set_enum\(mat, "[a-z_]+", "([A-Za-z0-9]+)"', src))
            self.assertNotIn("_sim", src, "package must not touch the fake's test hooks")
        missing = sorted(n for n in used if n not in allowed)
        self.assertEqual(missing, [], "unreal names used but not in docs/ue_api_facts.json")
        self.assertGreater(len(used), 25)

    def test_config_assigns_each_setting_once(self):
        # F20: a setting defined twice silently ignores the first definition.
        with io.open(os.path.join(PKG_DIR, "config.py"), encoding="utf-8") as fh:
            tree = ast.parse(fh.read())
        seen = {}
        for node in tree.body:
            if isinstance(node, ast.Assign):
                for t in node.targets:
                    if isinstance(t, ast.Name):
                        seen[t.id] = seen.get(t.id, 0) + 1
        self.assertEqual(sorted(k for k, n in seen.items() if n > 1), [])

    def test_no_cwd_or_locale_dependence(self):
        for path in _package_sources():
            with io.open(path, encoding="utf-8") as fh:
                src = fh.read()
            self.assertNotIn("os.getcwd", src)
            self.assertNotIn("os.chdir", src)
            for m in re.finditer(r"(?<![\w.])open\(([^)]*)\)", src):
                args = m.group(1)
                self.assertTrue("rb" in args or "encoding" in args, "%s: open(%s) without encoding" % (path, args))


if __name__ == "__main__":
    unittest.main(verbosity=1)
