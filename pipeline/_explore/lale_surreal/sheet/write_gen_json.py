"""Writes docs/design/character/lale_surreal_gen.json (prompt lengths counted here, not by hand).

    /opt/sunturn/venv/bin/python pipeline/_explore/lale_surreal/sheet/write_gen_json.py
"""
import json
from pathlib import Path

REPO = Path(__file__).resolve().parents[4]
OUT = REPO / 'docs' / 'design' / 'character' / 'lale_surreal_gen.json'

NEG_HEAD = ("cartoon, cute, chibi, toy, doll, figurine, mannequin, egg head, blank face, no mouth, big head, big eyes, "
            "anime, smiling, make-up, lipstick, glamour, porcelain skin, glossy, plastic, vinyl, chrome, polished, "
            "pastel, saturated colours, glow, emissive, glowing eyes, mask, hood, cowl, helmet hair, bowl cut, fringe, "
            "bangs, headscarf, turban, hat, cap, long thin neck, tube neck, ears sticking out, noise texture, wood grain, "
            "bark texture, faceted low-poly, mosaic, text, logo, base, pedestal, bust plinth")
NEG_HAND = ("cartoon, cute, toy, doll, mannequin, claw, talons, spidery fingers, splayed fingers, fused fingers, mitten "
            "hand, extra fingers, missing thumb, rubber, glossy, plastic, chrome, glow, emissive, painted nails, ring, "
            "jewellery, glove, noise texture, wood grain, text, logo, base, pedestal")
NEG_COAT = ("cartoon, cute, toy, doll, figurine, crinoline, ball gown, dress, skirt, cape, cloak, robe, hood, cowl, "
            "flying scarf, military greatcoat, double-breasted, two rows of buttons, epaulettes, frock coat, tailcoat, "
            "stand collar, mandarin collar, braided trim, fur trim, fantasy, armour, glow, emissive, glossy, plastic, "
            "rigid cone, pristine, text, logo, base, pedestal")

SETTINGS = {
    'tool': 'tripo_text_to_model',
    'family': 'hd',
    'model_version': 'the newest HD version the server lists at call time; record it',
    'texture': True,
    'pbr': True,
    'texture_quality': 'detailed',
    'delight': True,
    'quad': False,
    'face_limit': 30000,
    'seeds': 'if the tool offers model_seed / texture_seed, use 301, 302, 303, 304, 305 in the order of the list; '
             'otherwise leave them unset and record that',
    'then': 'NO rig (these are sculpt references, not bodies). tripo_export_model to GLB only (texture_size 2048).',
}

PROMPTS = [
    {
        'id': 'surr_head_a',
        'what_for': "The hybrid's head: Boya's face design (the only head strangers read as a tired adult person) as a "
                    "sculpted form, without Boya's faceted painted-wood surface. Replaces the egg head without a mouth.",
        'prompt': "a sculpted head and shoulders of a tired woman aged about thirty, carved in matte warm grey plaster, "
                  "simplified into broad smooth planes like a modern stone portrait; a long face, high flat cheekbones, "
                  "heavy straight dark brows, the left brow cut by a small scar, heavy deep-set lowered eyelids, a long "
                  "straight nose, a wide mouth with a thin upper lip and a fuller lower lip, closed; two faint vertical "
                  "lines between the brows; a strong neck of natural length; long dark hair pulled back flat from the "
                  "forehead with a centre parting, two loose strands at the temples, gathered low at the nape; head "
                  "level, chin slightly down; three-quarter view; adult proportions; serious, quiet, not pretty",
        'negative_prompt': NEG_HEAD,
    },
    {
        'id': 'surr_head_b',
        'what_for': "The same face, said harder: fewer, larger planes. If a is too realistic, b is the one to sculpt from.",
        'prompt': "a carved portrait head of a woman of thirty after a night shift, very reduced like a mid-century "
                  "sculpture: the skull, the cheek planes and the jaw as few large flat surfaces with soft edges; deep "
                  "eye sockets in shadow under heavy straight brows, heavy lids nearly closed, a long straight nose, a "
                  "wide thin closed mouth set straight, a firm rounded jaw; a neck of natural thickness; dark hair drawn "
                  "back tight with a parting into a low knot at the nape; matte unpolished stone colour, no paint, no "
                  "texture noise; front three-quarter view; adult, grave, tired",
        'negative_prompt': NEG_HEAD,
    },
    {
        'id': 'surr_hand_grip',
        'what_for': "The verb hand: one sculpted hand closed round a rod (the pole, the crank), to replace the splayed "
                    "spider fingers every direction showed.",
        'prompt': "a sculpted right hand and forearm of an adult woman, long and lean with visible tendons, closed firmly "
                  "around a straight round wooden rod three centimetres thick held diagonally; four fingers wrapped "
                  "together with their weight, the thumb over the index finger; short square unpainted nails; knuckles "
                  "a little reddened; carved in matte warm grey plaster with broad smooth planes; the wrist bare, a "
                  "rolled wool coat cuff at the forearm; side view",
        'negative_prompt': NEG_HAND,
    },
    {
        'id': 'surr_hand_open',
        'what_for': "The second state of the same hand: laid open and flat, palm down on a surface (the palm on a door), "
                    "fingers together, relaxed, with weight.",
        'prompt': "a sculpted right hand and forearm of an adult woman laid flat and still, palm down on a flat wooden "
                  "board, fingers together and relaxed, slightly curved, the thumb resting along the side; long fingers, "
                  "short square unpainted nails, visible tendons on the back of the hand; carved in matte warm grey "
                  "plaster with broad smooth planes; a rolled wool coat cuff at the forearm; three-quarter view from above",
        'negative_prompt': NEG_HAND,
    },
    {
        'id': 'surr_coat',
        'what_for': "Ters Lale's bell said as a real garment: a heavy man's wool overcoat, belted, that flares because "
                    "of its cut and weight, with folds, pockets and buttons. Cloth reference for the coat rebuild, not "
                    "a body.",
        'prompt': "a long heavy old man's wool overcoat in dark charcoal-brown, worn and second-hand, on a slender adult "
                  "female figure 1.66 m tall standing straight, arms 45 degrees down clear of the coat; single row of "
                  "four buttons, turned-down wool collar with notched lapels, soft shoulders; a cloth belt of the same "
                  "wool tied loosely at the natural waist; below the belt the coat falls in two or three deep heavy "
                  "folds and widens into a full flared hem just below the knee, thick wool at the hem, a deep back vent; "
                  "two worn patch pockets, cuffs turned back; grey trousers and plain brown low boots visible below the "
                  "hem; front view, matte",
        'negative_prompt': NEG_COAT,
    },
]


def main():
    for p in PROMPTS:
        p['prompt_chars'] = len(p['prompt'])
        p['negative_prompt_chars'] = len(p['negative_prompt'])
        p['settings'] = 'settings_text'
        assert p['prompt_chars'] < 1024, p['id']
    doc = {
        'about': "The next step of the surreal round (SURREAL.md section 6). The recommended direction is a named "
                 "combination: Ters Lale's body and bell coat, Boya's face design as marks on a sculpted head, and "
                 "Serbest's two shadows as the one surreal idea (in authored places, after an engine test). These "
                 "five generator calls are SCULPT REFERENCES only (two heads, one hand in two states, one coat): "
                 "the figure itself is built by code on the kit skeleton, as all four directions were. Nothing "
                 "here is shown to the owner directly. Then the final-quality frames of every direction on the "
                 "owner's PC GPU, through the frames kit.",
        'why_generator_at_all': "Round 1 showed that a text-to-model generator gives a stock face when asked for "
                                "realism. Here it is asked for a sculpted, reduced form, which is a different "
                                "request and untested. If the heads come back as the same stock face, the head is "
                                "sculpted by code from the Boya head (boya/geo.py) with the critics' fixes, or by a "
                                "freelance sculptor if the owner pays for one (SURREAL.md 6.3). The hands are the "
                                "weak point of every direction and the verbs of the game: they are worth a call.",
        'rules': [
            "Every prompt and negative prompt verbatim. No name of the game, the town, the owner or any character "
            "in a prompt or a task name: generic words only.",
            "Never ask the generator for the braid loop, the red band, the pole, the watch, the bag or the astrolabe: "
            "they are ours.",
            "No photograph of a real person, no other game's art, no film still as an image input.",
            "If the permission system asks again or blocks a call: stop, report the exact call and what the owner "
            "has to type. Never work around it; never use a pasted API key.",
        ],
        'settings_text': SETTINGS,
        'prompts': PROMPTS,
        'what_to_check': [
            "Head a/b: a mouth that is a mouth; lids and brows that hold shadow; a neck of natural length (shorter "
            "than every surreal build: the target is neck_01 to head about 0.10 m); hair off the forehead, NOT a "
            "bowl cut or a cap; adult, 28-40; not a doll, not a mannequin, not a stock realistic face.",
            "Hands: four separate fingers and a thumb, closed with weight round the rod / laid flat with weight; no "
            "splay, no claw, no mitten.",
            "Coat: single-breasted; the flare comes from folds and weight, not a rigid cone; the hem just below the "
            "knee with legs visible; no crinoline, no gown, no cape, no stand collar.",
            "Write per result what is usable (planes, proportions, folds) and what is not. These are references.",
        ],
        'plan': {
            'calls': "5 tripo_text_to_model + 5 tripo_export_model (GLB) + at most 2 retries (only for a head that "
                     "comes back without a mouth, with a cap of hair, or as a realistic stock face): at most 12 calls. "
                     "No rig calls.",
            'save_to': "pipeline/_explore/lale_surreal/gen/<id>/model.glb, model_preview.webp, export.glb; "
                       "files over 8 MB to pipeline/_explore/lale_surreal/gen/_big/<id>_<file>.",
            'order': "The final frames first if the GPU is free (they need no credits), then the five calls.",
        },
        'final_frames': {
            'what': "Every direction's frames F1-F8 (+ its extras) at the kit's 'final' quality (256-512 samples, "
                    "full resolution), into previews/character/surreal/final/<direction>/. The drafts are left as "
                    "they are. Then the comparison sheet is rebuilt on Linux from the final frames.",
            'env_windows': [
                "cd C:\\Sunturn\\pipeline\\_explore\\lale_surreal",
                "set SUNTURN_RENDER_DEVICE=GPU",
                "set SUNTURN_CHARACTER_SCRATCH=C:\\Sunturn\\.render-scratch\\character",
                "set SUNTURN_TRIPO_TOOLS=C:\\Sunturn\\.render-scratch\\tripo-tools",
            ],
            'commands_windows': [
                "C:\\Sunturn\\.render-venv\\Scripts\\python.exe -m sheet.final_frames ters_lale",
                "C:\\Sunturn\\.render-venv\\Scripts\\python.exe -m sheet.final_frames serbest",
                "C:\\Sunturn\\.render-venv\\Scripts\\python.exe -m sheet.final_frames boya",
                "C:\\Sunturn\\.render-venv\\Scripts\\python.exe -m sheet.final_frames mermer",
                "C:\\Sunturn\\.render-venv\\Scripts\\python.exe -m sheet.final_frames baseline",
            ],
            'check_first': "C:\\Sunturn\\.render-venv\\Scripts\\python.exe -m sheet.final_frames ters_lale --only F1 "
                           "(one frame; its log must say OptiX or CUDA, not CPU; then the rest)",
            'linux_equivalent': "cd pipeline/_explore/lale_surreal && SUNTURN_RENDER_DEVICE=GPU nice -n 10 "
                                "/opt/sunturn/venv/bin/python -m sheet.final_frames <direction>",
            'then_on_linux': "/opt/sunturn/venv/bin/python pipeline/_explore/lale_surreal/sheet/make_sheet.py "
                             "(point SRC at previews/character/surreal/final to compare the finals)",
            'note': "Final quality polishes noise and edges; it does not fix a single defect the critics named "
                    "(neck, hands, feet, cone coat, egg face). It is for the owner's eye, not for a new verdict. "
                    "The hybrid has no build yet: its frames come after the Linux build (SURREAL.md 6).",
            'order': "ters_lale, serbest first (the two the recommendation stands on), then boya, mermer, baseline.",
        },
        'do_not': [
            "Put any name of the game, the town, the owner or a character into a prompt or a task name.",
            "Render while an Unreal session is open on the GPU.",
            "Change any pipeline file. If a frame fails, report the traceback in full and go on to the next "
            "direction.",
            "Show any of this to the owner before the Linux side has put it on a sheet.",
        ],
    }
    OUT.write_text(json.dumps(doc, ensure_ascii=False, indent=1) + '\n', encoding='utf-8')
    for p in PROMPTS:
        print(p['id'], p['prompt_chars'], p['negative_prompt_chars'])


if __name__ == '__main__':
    main()
