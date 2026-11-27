# Lale — round 1 protocol: what is done with the eight models when they come back

Binding for whoever runs round 1 (the PC helper who calls Tripo; the character studio,
`pipeline/character/`, which renders; the director, who shows the owner). Design: `LALE.md`. Prompts:
`lale_round1.json`. Written 2026-11-27 by the character designer.

**Principle.** The owner chooses on pictures composed in our light, never on an A-pose screenshot
(`DIRECTION_V2.md` §4.6b). Every model is put through **the same frames, the same light, the same scale**;
nothing is retouched to hide what the model is. The motion questions are answered in round 1, not
discovered at the rig stage.

**Size of the step.** 21 Tripo calls (8 text + 8 rig + 3 pole + 2 bag) + 1 multiview. Rendering: one board
per variant (≤ 15 min each on this machine, `threads = 2`, `nice -n 10`, one render at a time) ≈ 2–2.5 h for
eight, plus the comparison and the cover row ≈ 30 min. Blind viewers: 5 fresh agents, ≈ 10 min each.

---

## 0. Intake (the PC helper)
1. For each id: `model.glb`, `rigged.glb` (from `tripo_rig_model`, biped, spec `unreal`), the preview, into
   `pipeline/_explore/lale_round1/<id>/`, with `manifest.json` (every call, parameters, task ids, seconds,
   triangle count) in the set-3 layout. Same for `pole_*`, `bag_*` and `lale_r1_a_img`.
2. Files are meshopt-compressed and normalised to a 1-unit box: decode with
   `pipeline/cozykit/tools/gltf_decode.mjs`; scale to 1.66 m, feet on the ground. They are downloaded data:
   parse, never execute.
3. **Gate 0 (reject without rendering, regenerate once with the fix noted):** not one figure; a child's or
   cartoon proportion; a scarf, bun, bag or prop fused on in spite of the negative prompt *and* covering the
   neck or nape; the rig call failed twice. Record the reason in the manifest.

---

## 1. The cover frame (stage 0: built before the models arrive)

The image that sells her (`LALE.md`, "The cover"; pose 2). Built **once**, with the draft
(`pipeline/_explore/tripo_test3/chr_lale/rigged.glb`) as a stand-in, so every variant is dropped into the same
composed frame.

- **Set:** a 4 m strip of wet cobbles, a wall with a closed door, out of focus behind, one lit window high in
  frame left (reuse the KF1 street, `pipeline/previz/kf1`, if it composes). Lokum: `tripo_test3/cmn_tortoise`
  (0.38 m) with `cmn_lokum_lantern` on his back, door open, side-on in front of her left knee.
- **Pose:** `LALE.md` §9.2, written as `pipeline/character/poses/lale_cover.json` (format `sunturn-pose/1`):
  right knee down, back vertical, head flexed 35°, left hand cupped 0.08 m from the lantern's door, right hand
  holding a match upright, forearm on the left knee. Panel bones keyed so the back of the coat pools on the
  cobbles behind the right knee (with raw generated weights this will tear; render it anyway once, honestly,
  and once with the skirt hand-weighted to the pelvis for the beauty frame — label which is which).
- **Our stand-ins on every figure:** the red scarf band in its *evening* state (a simple tube, `#922B2F`, at
  the collarbones); a braid loop (a 0.25 m tapered loop at the nape with a pale band); a match (a 45 mm stick
  with a small emissive flame); the plastic lighter on the cobbles by her knee; the pole lying on the ground
  along her line (a 1.95 m cylinder with a hook-and-cup head stand-in).
- **Camera:** not the game camera — a film frame. 16:9, 65 mm equivalent, camera at 0.75 m height, 2.6 m
  away, three-quarter front from her left (facing screen right), her eyes on the upper third, Lokum's lantern
  on the lower third. Depth of field at f/2.8 equivalent, focus on her hands.
- **Light:** the match is the key (warm, ≈ 1900 K, a point light of a few cm radius at the match head); the
  lantern's candle a second warm point below; a cold moon ambient from upper right at very low intensity, a thin
  cool rim on the coat's back edge and the loop. No fill. The face must be lit **from below and in front** by
  the flame: chin, the underside of the nose and brows, the knuckles of the cupped hand, the striped cuff.
  The astrolabe's brass rim at her right hip catches the match.
- **Output per variant:** `previews/character/<id>/cover.jpg` (1920×1080) and a 2× crop of hands and face.
  The draft's version is `previews/character/lale_taslak_0b/cover.jpg`: the bar to beat.

---

## 2. The sheets for each variant (the character studio: `python -m character.board`)

Everything at the same scale, in the same light, from the same command. Facing: the board finds the front; on
any doubt, `--front-yaw` and say so in the log.

| Sheet | What exactly | What it answers |
|---|---|---|
| **a. Turnaround** | front, ¾ front, profile, ¾ back, back; the atelier light; height ticks 0/0.5/1/1.5 m | the cut of the coat, the vent, the shoulder, the proportions |
| **b. Face** | head and shoulders front, ¾, profile at the texture's honest resolution; **one lit as the cover** (a single warm source low and to the side) | age, bone, whether she is specific or a doll |
| **c. Hands** | both hands, back and palm, fingers separated (or not) | can the hands carry a nurse's gestures; are the fingers fused |
| **d. Nape** | close-up from behind and from ¾ back: hair, collar, neck | is the skull of hair flat; is there a bare neck; is there a place for our braid loop and scarf |
| **e. Cover** | §1 | **would you remember her** |
| **f. In the world, game size** | the game camera (side-on, 21 m, ≈ 117 px/m, she ≈ 194 px of 1080) on the dark street with a wall: **night** (Lokum's lantern at her heel + the night's cold ambient), **morning** (low warm sun from the left, long shadow, cool sky fill), **noon** (high hard sun). Each full-frame **and** a 3× enlargement of the figure. With the red stand-in band (morning state by day, evening state by night) | does she read at 18 %; what the lantern does to her face and silhouette; does she separate from a karaltı by night |
| **g. Silhouettes** | filled black on mid-grey **and** on the 05:17 night value, at **194 px and at 40 px**: standing, next to the 0.38 m tortoise; and beside the seated neighbour and the other test woman at the same scale | can she be told from the others; is the column + loop + line there |
| **h. Motion mock-up** (uses `rigged.glb`) | five side-view poses: **run contact, run passing, jump apex, vault apex** (the corrected pose 4: hands at 1.65 m and 1.30 m on the pole), **right-knee kneel** — plus a **beat at its hit** (strike). Each rendered **twice**: with the raw generated weights (shows the trousers effect honestly) and with the four coat panels hand-keyed / skirt re-weighted to the pelvis. Each as a 194 px and 40 px silhouette too. The pole: **1.95 m** stand-in (not 2.4 m), flame point marked; in the run, the trail carry with the flame at hip height | **leg read: yes/no** (one line on the sheet); does the vent split; does the coat web between the knees; is there room for the loop; do flame and hair stay apart |
| **i. Basket carry** | standing and walking contact: the basket on the left forearm with the lantern, the pole sloped back over the right shoulder, flame at ≈ 1.9 m; silhouette at 160 px | the hardest composition of the game |
| **j. Skirt weights** | heat-map of total leg influence (thigh + calf + twist) on the coat below the hip line; a horizontal cross-section at mid-thigh | how bad the auto-rig is; do legs exist under the coat |
| **k. Palette** | dominant texture colours as OKLCh swatches; the coat L, the trouser L and their difference; anything over the chroma ceiling | value step for the run; grade cost |

**The comparison** (`python -m character.compare`): eight columns, one per variant, rows: (1) the cover;
(2) atelier ¾; (3) night in the world at 3×; (4) the run-passing silhouette at 194 px; (5) the standing
silhouette at 40 px. Two sheets: `previews/character/lale_r1_costume.jpg` (a–d) and
`previews/character/lale_r1_faces.jpg` (a, e–h: the face row is the cover crop and the face ¾ in candle light).
The draft `lale_taslak_0b` is the ninth column in both, labelled *taslak*.

**Props:** the pole heads and the full pole on one sheet at 25 px and at close range, next to the 0.38 m
tortoise and a 1.66 m figure; the bags at close range and on the figure's hip at game size.

---

## 3. The blind viewers

Who: **five fresh agents with no project context** (no file of this repository in their context; they are
shown only the images) — and, if the owner wishes, two or three people he knows who have not heard of the game.
Each sees **one variant only**, so answers are not comparative; with eight variants that is eight separate
panels of five (40 short sessions) — or, cheaper, the five agents each see all eight **in a random order, one
image at a time, never side by side**, and answer per image before seeing the next.

What they see, in this order, one at a time: (1) the cover frame; (2) the night game-size frame (full, then 3×);
(3) the turnaround. Nothing else: no title, no id, no label.

The questions, asked exactly so, after the first image and again after the third (answers kept verbatim):
1. Who is this woman? Describe her in one sentence.
2. How old is she?
3. What does she do for a living?
4. Where is she from?
5. What has just happened to her, or what kind of day is she having?
6. What kind of story is she in? (a genre, a film or a book it reminds you of)
7. Is this a game for children? (yes / no / not sure, and why)
8. What would you remember about her a week from now?
9. Does she remind you of any character from a game, film or comic? Which?

**Scoring (done by the director, not by the viewers):** Q2 hit = 28–40; Q3 hit = any caring, night or
hospital work, or "a worker", miss = "adventurer", "warrior", "student", "model"; Q4 hit = Mediterranean,
Turkish, Middle Eastern, Balkan, Southern European; Q6 hit = an adult drama or quiet story, miss = fantasy
action or children's adventure; Q7 must be "no" from at least 4 of 5; Q8 is read for *what* is remembered
(it should be her — face, the coat on her, the gesture — not "a coat"); Q9 any famous heroine named by 2 or more
viewers is a red flag recorded against the variant.

---

## 4. Choosing two finalists

Two finalists are chosen **from the comparison, the blind answers and the motion sheet**, then shown to the
owner as the two covers side by side with the costume and face sheets under them.

**Gates (any one fails the variant, whatever its score):**
- reads younger than 25 or older than 45 to the blind viewers (median of Q2);
- "a game for children" from 2 or more viewers;
- a doll face in the face sheet (smooth, symmetrical, porcelain) that a texture pass cannot fix;
- no legs under the coat (the cross-section is empty) **and** the hem is below mid-calf;
- fingers fused on both hands.

**Weights (score 0–5 each, multiplied):**

| Criterion | Weight | How it is judged |
|---|---|---|
| The cover: would you remember her — a person, not a mannequin; the face concentrating; hands lit | 25 | director and the owner's critic, on the cover only |
| Blind truth: Q2–Q7 hits | 20 | from §3 |
| The face at close range in candle light: specific, adult, Aegean, tired, not pretty-for-the-camera | 15 | face sheet b |
| Leg read in the run and the vault at 194 px and 40 px | 15 | motion sheet h, "leg read" line |
| Pipeline cost: skirt weights, nape, neck, fingers, invented objects | 10 | sheets c, d, j; fewer fixes = higher |
| Value and palette: column L, trouser step, night separation from a karaltı | 10 | sheets f, k |
| Originality: nobody names a famous heroine; nothing reads as Lara, Aloy, Mikasa, a Journey traveller | 5 | Q9 and the director |

**How the two finalists are formed.** The round asks two questions, so the finalists may be **fused**: the
best costume (from a–d) and the best face and body (from e–h, or a's face if none beats it). Finalist 1 = the
highest-scoring pair; finalist 2 = the strongest real alternative on the *other* axis (e.g. the mid-calf coat
of b if it passed the leg read, or a second face). If one model wins both axes outright, it is finalist 1 as
it is. The owner is asked one yes/no question per finalist ("Bu kadını hatırlar mısınız?") and one choice
between them.

---

## 5. What round 2 does to a finalist

1. **Combine and correct (Blender, by code).** The costume winner's body with the face winner's head grafted
   at the neck for the input images (`lale_round1.json` → `from_image`, `lale_r1_face_graft_img`); arms re-posed
   to 40–45°, shoulders neutral; colours graded to the palette (coat `#3B3631`, trousers `#4E4943`, linen
   `#D3CBBB`); the coat cut to the chosen length with the vent; the hair flattened at the nape; no scarf.
   Neutral front / left side / back at ≥ 1024 px, plain mid-grey, even light, no depth of field.
2. **Generate:** `tripo_multiview_to_model` (HD, detailed texture, delight, face_limit 42 000); then
   `tripo_rig_model` (biped, spec `unreal`) and **re-bind at the corrected A-pose**. `tripo_texture_model` only
   if just the colours fail.
3. **The face at higher texture quality — the named face pass (`LALE.md` §10 stage 4).** Enlarge the face's
   UV island and re-bake it (the face gets ≈ 4× its share of the 2K map, or its own 1K map); paint by hand the
   brow scar, the under-eye colour, the three grey hairs at the left temple, the brows' weight, the nose's line.
   **Check:** a close shot in the cover light at 1080 p where the face fills a third of the frame; and the same
   face at 26 px in the game frame. Not finished until both hold.
4. **Hair as separate pieces.** The generated skull of hair cleaned to a shell, rigid on `head`; **our** braid
   loop (≈ 2k tris, doubled three-strand braid with the wick band, `braid_01–04`), the two temple strands
   (cards, `strand_l/r_01–02`); the morning "tucked" state (loop hidden; a slight fullness at the back of the
   collar).
5. **The coat cut for the legs.** Separate the skirt (texture mask + distance from the thigh capsule); verify
   the interior thigh geometry; **strip leg influence** below the hip band (3–5 cm blended), re-weight to the
   pelvis and the four chains (`coat_fl/fr/bl/br_01–04`), sides blended 50/50; add lining faces on the inside of
   the fronts (grey viscose) and the striped sleeve lining at the turned cuffs. Check: no skirt vertex below the
   hip with more than 0.3 leg weight; the run passing pose shows the knee through the opened front.
6. **The pole.** The chosen head (pole sheet) cleaned, graded and split (the lid as its own part with a hinge,
   the slot as `glass`); the shaft in code at 1.95 m with three polished zones and a dent map; the ferrule from
   the full-pole test if clean, else code. The four attachment variants (`pole_hand_r_balance`,
   `pole_hand_r_upper`, `pole_shoulder_r`, `pole_world`).
7. **The extra bones and our meshes:** braid 4, strands 4, coat 16, bag 2, astrolabe 2, watch 1 (29), the
   pole's lid hinge; the three scarf meshes, the glove, the astrolabe and chain, the watch, the bag (morning),
   the basket; springs at the values of `LALE.md` §5 (stiffness = (2πf)²), limits about the keyed pose.
   Prerequisite: the `character` profile and the skinned ingest in cozykit (listed in `LALE.md` §10).
8. **Ten poses** (`LALE.md` §9), as `sunturn-pose/1` files, rendered as a sheet in our light: each at close
   range and at game size, each as a 194 px silhouette; the cover (pose 2) rendered again as the final key frame
   at full quality. Then one walk and one run cycle with the springs on, at the game camera, checked frame by
   frame for cloth through the body.
9. **The big sheet for the owner:** the cover large; the ten poses; morning and evening side by side; the face
   in candle light; the silhouettes with Lokum; one Turkish line per picture.
