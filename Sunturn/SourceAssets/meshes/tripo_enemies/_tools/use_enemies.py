"""Check that the four combat creatures' parts are in the game's mesh manifest (the rework of 2026-12-01).

    python -I use_enemies.py --check     only report: is every part of the moth, the beetle, the crow and 05:17 Golge
                                         Bekcisi (docs/design/REWORK_2026_12.md 16: pk_foe_<kind>_<part>,
                                         pk_keeper1_<part>) in Content/Sunturn/Data/gen_manifest.json, pointing at its own
                                         mesh under /Game/Sunturn/Gen/Foes/<id>/, and is that .uasset on disk?
    python -I use_enemies.py             the same report (nothing is ever written: the editor setup owns these entries)

Exit code: 0 = every part is there, 2 = something is missing (each line says what and the fix), 1 = the command line or a
file is wrong.

Why: the creatures made on the owner's PC (pk_enemy_moth, pk_enemy_crab, pk_enemy_crow, pk_boss_warden) are split into
their moving parts by pipeline/cozykit/parts.py into SourceAssets/meshes/foes/, and the editor setup imports those
parts into the cooked folder /Game/Sunturn/Gen/Foes/ (config.py FOES_SETS). A part that is missing is drawn by the game
as a grey stand-in box (SunturnProbeCombat.cpp). Run --check before every packaging (Paketle.bat runs it next to
tripo_diorama/_tools/use_hero_buildings.py and tripo_npcs/_tools/use_npcs.py). Plain Python, no Unreal.

(The PC's combat prototype of 2026-12-01 kept an older use_enemies.py here that checked the four whole creatures in
Gen/TripoEnemies; it is kept as text in docs/handoff/wip/combat_prototype_pc.patch. This one checks the parts.)
"""
import argparse
import json
import os
import sys

TOOLS = os.path.dirname(os.path.abspath(__file__))
ROUND = os.path.dirname(TOOLS)
PROJECT = os.path.abspath(os.path.join(ROUND, "..", "..", ".."))
GEN_MANIFEST = os.path.join(PROJECT, "Content", "Sunturn", "Data", "gen_manifest.json")
PARTS_SOURCE = os.path.join(PROJECT, "SourceAssets", "meshes", "foes")
DEST_ROOT = "/Game/Sunturn/Gen/Foes/"

# design 16: the four creatures made on 2026-12-01 and their parts (the order of pipeline/cozykit/profiles/parts/*.json)
CREATURES = (
    ("pk_enemy_moth", "moth", ("pk_foe_moth_body", "pk_foe_moth_wing_l", "pk_foe_moth_wing_r")),
    ("pk_enemy_crab", "beetle", ("pk_foe_beetle_body", "pk_foe_beetle_claw_l", "pk_foe_beetle_claw_r",
                                 "pk_foe_beetle_legs_l", "pk_foe_beetle_legs_r")),
    ("pk_enemy_crow", "crow", ("pk_foe_crow_body", "pk_foe_crow_wing_l", "pk_foe_crow_wing_r", "pk_foe_crow_head")),
    ("pk_boss_warden", "keeper1", ("pk_keeper1_body", "pk_keeper1_head", "pk_keeper1_arm_r", "pk_keeper1_arm_l",
                                   "pk_keeper1_cloak")),
)


def load_json(path):
    with open(path, "rb") as fh:
        raw = fh.read()
    return json.loads(raw.decode("utf-8-sig"))


def uasset_on_disk(object_path):
    """'/Game/A/B/Name.Name' -> does Content/A/B/Name.uasset exist?"""
    if not object_path.startswith("/Game/"):
        return False
    package = object_path.split(".", 1)[0][len("/Game/"):]
    return os.path.isfile(os.path.join(PROJECT, "Content", *package.split("/")) + ".uasset")


def problems(gen):
    """[(part id, Turkish line, English line)] for every part that is not where the game loads it."""
    found = []
    meshes = gen.get("meshes") or {}
    for source, kind, parts in CREATURES:
        for part in parts:
            have = meshes.get(part)
            split = os.path.isfile(os.path.join(PARTS_SOURCE, part + ".glb"))
            if not isinstance(have, dict):
                if split:
                    found.append((part, "oyunun listesinde yok: editor kurulumunu bir kez calistirin",
                                  "not in gen_manifest.json: run the editor setup once (it imports the parts)"))
                else:
                    found.append((part, "henuz parcalara bolunmedi (%s, tur %s)" % (source, kind),
                                  "not split yet: pipeline/cozykit/parts.py split <%s.glb> %s" % (source, kind)))
                continue
            path = str(have.get("path", ""))
            if not path.startswith(DEST_ROOT + part + "/"):
                found.append((part, "yanlis yeri gosteriyor (%s)" % path,
                              "points at %s, not under %s%s/: run the editor setup once" % (path, DEST_ROOT, part)))
            elif not uasset_on_disk(path):
                found.append((part, "parcanin dosyasi diskte yok (%s)" % path,
                              "the mesh asset is not on disk (%s): run the editor setup once" % path))
    return found


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true", help="only report (the default: nothing is ever written)")
    try:
        ap.parse_args(argv)
    except SystemExit as exc:
        return 1 if exc.code else 0
    try:
        gen = load_json(GEN_MANIFEST)
    except (OSError, ValueError) as exc:
        print("HATA: gen_manifest.json okunamadi / cannot read gen_manifest.json: %s" % exc)
        return 1
    found = problems(gen)
    total = sum(len(parts) for _s, _k, parts in CREATURES)
    for part, tr, en in found:
        print("HATA %s: %s / %s" % (part, tr, en))
    if found:
        print("HATA: %d / %d yaratik parcasi oyunun listesinde yerinde degil; dort yaratik (guve, bocek, karga, "
              "05:17 Golge Bekcisi) gri yer tutucu kutu olarak gorunur. / %d of %d creature parts are not in place."
              % (len(found), total, len(found), total))
        return 2
    print("%d creature parts checked (moth, beetle, crow, keeper I), 0 errors / %d yaratik parcasi, 0 hata" % (total, total))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
