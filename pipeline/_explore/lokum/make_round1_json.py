"""Writes lokum_round1.json (the generation set of LOKUM.md 8.3). Edit the prompts here, run, commit both.
Prompts carry no names (ART_DIRECTION 11.1); each <= 1024 characters (checked)."""
import json
from pathlib import Path

ART_NEG_CORE = ("cartoon, toy, cute, chibi, stylized, figurine, miniature, clay, plasticine, plastic, glossy, shiny, "
           "saturated colours, neon, fantasy, magical glow, big head, big eyes, smiling face, rounded bevels, thick "
           "outlines, pristine, brand new, symmetrical perfection, ground plane, text, logo")
# the tortoise must not stand on a plinth; the lantern HAS a base tray, so its negative omits "base, pedestal"
ART_NEG = ART_NEG_CORE + ", base, pedestal"
TORT_NEG = ART_NEG + (", spikes, spiky legs, studded legs, conical spurs on the front legs, thorny scales, sulcata, "
                      "African spurred tortoise, leopard tortoise, leopard pattern, spots, star pattern, pyramiding, "
                      "lumpy shell, bumpy raised scutes, wet look, varnished, long claws, talons, webbed feet, flippers, "
                      "aquatic turtle, head stripes, catchlight, upright neck, head held high, standing upright on hind legs, bipedal, lantern, "
                      "strap, harness, saddle, candle, bell, objects on the shell, rider, moss, cracks, wounds, scars")
TAIL = ("Life-size, the shell 38 cm long; naturalistic, real-world proportions, field-guide accuracy; low matte "
        "sheen, muted earth colours; seen from the side, its head facing right, one animal, no base")
SETTINGS = {
    "tool": "tripo_text_to_model", "family": "hd",
    "model_version": "newest HD version the server lists at call time (v3.1-20260211 was the newest on 2026-11-27)",
    "texture": True, "pbr": True, "texture_quality": "detailed", "delight": True, "quad": False,
    "face_limit": 36000,
    "face_limit_why": "creature budget 40k (TECH_SPEC 6.2) minus 10 % for the generator's overshoot; the harness, saddle, bell and lantern are separate objects with their own budget",
    "then": "no auto-rig: the rig is our own quadruped (LOKUM.md 9; phase 2). Export GLB only (no engine import this round)."}
CHECK = [
    "B8.3 forelegs: large FLAT overlapping scales lying like tiles; any stud, cone or spike standing off the skin = out (look at the preview's front legs first).",
    "B8.1 dome: height / carapace length 0.42-0.48, highest behind the middle, sides falling away (not a box).",
    "B8.6 head: small, blunt, horny beak, dark eye, no white, no smile, no catchlight; neck forward and level, not upright.",
    "B8.7 shell: flat worn scutes, smooth areolae, faded growth rings; no pyramids, no lumps.",
    "B8.4 claws: five front, four hind, short and dark.",
    "B8.2 one undivided supracaudal over the tail (look from behind).",
    "B8.5 a small conical tubercle behind each thigh (nice to have; we can add it).",
    "B8.11 stance: on four straight legs, the plastron clear of the ground (a gap under the shell).",
    "Nothing fused on the shell (no lantern, strap, saddle, candle, moss).",
    "Gloss and colour (B8.8, B8.9) are judged after our re-grade; note them, do not reject for them alone."]
V = [
    {"id": "trt_r1_a", "name_tr": "Saha rehberi", "name_en": "Field guide",
     "idea": "The anatomy in plain real-animal words, no species name: the baseline.",
     "why": "The eval: the generator drifts to cartoon unless the vocabulary is naturalistic; set 3 showed it reaches for spiky sulcata legs when told only 'a tortoise'. Every field mark is described, none is named.",
     "prompt": ("An old land tortoise, a large old male, standing on four straight legs with the shell lifted clear of the "
                "ground, head stretched forward and level, held low, mouth closed. High rounded domed shell, highest behind "
                "the middle, the sides falling away smoothly, the rear rim slightly flared; smooth flat worn scutes "
                "polished by age, faded growth rings, dark seams, a single undivided scute over the tail; horn and "
                "olive-brown with faded dark blotches. Front legs covered with large smooth flat overlapping scales lying "
                "like roof tiles, five short blunt dark claws; round columnar elephant-like hind feet with four claws; a "
                "small conical horn tubercle behind each thigh. Small blunt head, horny beak, dark eyes under heavy lids, "
                "loose wrinkled neck skin. Nothing on the shell. ") + TAIL},
    {"id": "trt_r1_b", "name_tr": "Adıyla", "name_en": "The named species",
     "idea": "The same animal named by its scientific name, with naturalist vocabulary for the field marks.",
     "why": "Named by the scientific name only (the English common name contains the word that pulls the generator toward the African spurred species; every field mark is a tubercle, never a spur). If the generator knows the species, the name pulls the right shell, scales and colour at once; the field marks keep it from the young yellow-and-black western look.",
     "prompt": ("A tortoise, Testudo graeca, the large Anatolian form, an old male: a high rounded carapace "
                "about 45 percent as high as long, highest behind the middle, a slightly flared rear rim, a long narrow "
                "nuchal scute and a single undivided supracaudal; flat vertebral and pleural scutes worn smooth, the "
                "areolae polished, growth rings faded; dull horn-olive with faded dark blotches at the seams. Forelimbs "
                "with rows of large flat overlapping osteoderm scales lying like tiles, five short dark claws; columnar "
                "elephantine hind feet, four claws; one conical tubercle on the back of each thigh. Blunt head with a "
                "weakly hooked horny beak, dark eyes, heavy lids. Standing on straight legs, plastron clear of the "
                "ground, neck extended forward and level. Nothing on the shell. ") + TAIL},
    {"id": "trt_r1_c", "name_tr": "Yaşlı erkek", "name_en": "The very old male",
     "idea": "Wear first: a shell faded and worn almost smooth by seventy years, darker and more uniform, the rear rim blunt and flared.",
     "why": "Age is the brief's second test (no pyramiding, smoothed scutes, faded rings); asking for it first may also suppress the generator's sculpted lumps.",
     "prompt": ("A very old land tortoise, more than seventy years old, a big heavy male, standing on four straight legs, "
                "the shell lifted clear of the ground, head stretched forward and low, mouth closed. The high rounded "
                "shell is worn almost smooth by age: flat scutes with their growth rings faded away on top, the crown "
                "faintly polished, the seams darker and slightly grooved, the front edge scuffed, the rear rim blunt and "
                "slightly flared, one undivided scute over the tail; faded to one dull horn-olive colour with old dark "
                "blotches. Front legs armoured with large flat overlapping scales like worn roof tiles, short blunt dark "
                "claws, five; round columnar hind feet; a small conical horn tubercle behind each thigh. Small blunt head, "
                "worn horny beak, dark sunken eyes under heavy lids, loose folded neck skin. Nothing on the shell. ") + TAIL},
]
LANTERN = {
    "id": "lan_r1_body", "name_en": "The lantern body (fallback)",
    "idea": "Only if the set-3 lantern cannot be re-graded: the brass body with EMPTY pane openings (no glass, no candle) so our glass, candle and ring are separate.",
    "prompt": ("A small old hand-made square candle lantern of tinned brass, 8 cm square and 16 cm tall to the top of "
               "its ring: a flat square base tray with a low raised lip and no feet, four thin square corner posts, empty "
               "pane openings with no glass, a four-sided hood pierced with a ring of round vent holes, a short chimney, "
               "and a round carrying ring hinged in two small ears on top; one side is a small hinged door with a simple "
               "latch. Hammer marks, dark tarnished brass with a brown-olive patina, crisp straight edges, the carrying "
               "ring rubbed bright. A real working object from an Aegean village, museum object, matte; seen from the "
               "front, one object, no stand"),
    "negative_prompt": ART_NEG_CORE + (", stand, plinth, display stand, glass, candle, flame, glow, ornate, filigree, coloured glass, star cut-outs, feet, legs, "
                                  "chains, hook, polished gold, new shiny brass, melted edges, soft edges"),
    "settings": dict(SETTINGS, face_limit=10800, face_limit_why="small prop budget 12k minus 10 %",
                     then="export GLB only"),
    "what_to_check": ["Empty pane openings (no glass, no candle): the glass is ours.",
                      "Straight crisp posts and edges, no melting.",
                      "Tarnish that survives our re-grade: brass L about 0.48, C <= 0.06 except the ring.",
                      "No feet; a flat tray.",
                      "The ring separate enough to cut off and re-hinge (or absent: we build it)."],
    "when": "Run it in the same session (it is cheap); used only if the set-3 lantern fails the re-grade (LOKUM.md 4.1)."}
FROM_IMAGE = {
    "id": "trt_r1_img", "question": "Can our own proportions (the scale drawing) steer the shell and stance better than words? (EVALUATION: the image route came out closest to the design.)",
    "how_to_make_the_images": [
        "Build a proxy in Blender from pipeline/_explore/lokum/scale_drawing.py DIMS: the carapace as a lofted dome (0.38 x 0.255 x 0.17, highest 0.165 m from the rear), 11 marginals a side and the scutes as shallow seams, legs as tapered columns with tile-scale relief on the forelegs, the head per the table; standing, plastron 0.035 m clear.",
        "Colour it with LOKUM.md 3.2 (horn-olive, dark seams, horn plastron); roughness 0.8.",
        "Render front, left side and back, orthographic, 1024 x 1024, plain mid-grey background, even neutral light, no shadows, no depth of field (EVALUATION 6: image-to-3D copies light and blur literally).",
        "Save as pipeline/_explore/lokum/round1/trt_r1_img/input/{front,left,back}.png."],
    "call": "tripo_multiview_to_model (HD, detailed texture, delight, face_limit 36000)",
    "judge_only": "shell shape, stance, leg scales; the surface detail comes from the proxy and is ours by construction.",
    "when": "only if the three input pictures exist when the PC helper reaches this step. They were NOT made on 2026-11-27: skip and say so."}
out = {
    "about": "Lokum, round 1 (LOKUM.md 8.3). Three text-to-model variants of the tortoise answering one question - which wording gives a true Testudo graeca (flat foreleg scales, a 45 % dome, an old worn shell) instead of the generator's spiky sulcata - plus a fallback lantern body and an image route. Prompts use only generic words and the species' scientific name (ART_DIRECTION 11.1): never the game's, the town's, the owner's or the animal's name. What happens with the results: LOKUM.md 8.4-8.5.",
    "what_the_generator_is_asked_for": "The animal only, standing, plastron clear, head forward and level. Never: the lantern on the shell, a strap, harness, saddle, bell, candle, flame, wax, moss, the chip. These are ours (LOKUM.md 8.2).",
    "prompt_length_note": "Every prompt is under 1024 characters (prompt_chars). If the server refuses one, shorten the TAIL clause first ('naturalistic, real-world proportions, field-guide accuracy;' can go).",
    "common": {"tail": TAIL, "negative_prompt_tortoise": TORT_NEG,
               "negative_prompt_source": "ART_DIRECTION 11.4 plus: every field mark of the wrong species (LOKUM.md 1.4), gloss, pyramiding, the cartoon face, the upright neck (EVALUATION), and every part we build ourselves."},
    "variants": [], "lantern": LANTERN, "from_image": FROM_IMAGE,
    "plan": {
        "calls": "3 text_to_model (tortoise) + 1 text_to_model (lantern body) = 4 calls; at most one retry per tortoise variant (<= 3 more); 0 rig calls; 0 exports beyond the GLB the generator returns (if the MCP needs an export call for the GLB, 4-7 exports). The image route only if its inputs exist (it does not tonight). Credits are not visible to the tools; the owner reads them in Tripo Studio.",
        "gate0_retry": "One retry with the same prompt (new seed) only if the preview shows: not one animal; studs or spikes on the forelegs; anything fused on the shell; the head raised on an upright neck; a cartoon face. Keep both files, say which is better and why.",
        "then": ["Files into pipeline/_explore/lokum/round1/<id>/ (model.glb, model_preview.webp; model_retry.glb if any) with manifest.json (every call: tool, parameters with the full prompt, task and model ids, seconds, glb_stats).",
                 "Linux side: measure_standin.py and shell_numbers.py on each; lokum_board.py on each; the B8 checklist line by line (LOKUM.md 8.4); blind viewers at game size day and night (B10); choose one."],
        "do_not": ["Put the game's, town's, owner's or animal's name into a prompt or a task name.",
                   "Ask the generator for the lantern on the shell, the harness, the bell, the candle, moss or the chip.",
                   "Use a photograph of a real tortoise from the web, another game's art or a film still as an image input.",
                   "Auto-rig the tortoise (the biped/quadruped auto-rig is not our rig)."]}}
for v in V:
    v["prompt_chars"] = len(v["prompt"])
    assert v["prompt_chars"] <= 1024, (v["id"], v["prompt_chars"])
    v["negative_prompt"] = TORT_NEG
    v["settings"] = SETTINGS
    v["what_to_check"] = CHECK
    out["variants"].append(v)
LANTERN["prompt_chars"] = len(LANTERN["prompt"])
assert LANTERN["prompt_chars"] <= 1024
Path(__file__).with_name("lokum_round1.json").write_text(json.dumps(out, indent=1, ensure_ascii=False))
for v in V + [LANTERN]:
    print(v["id"], v["prompt_chars"])
print("negative", len(TORT_NEG))
