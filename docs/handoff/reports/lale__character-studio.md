# Report: the character studio (`pipeline/character/`) and the boards of the eight round-1 candidates (single agent, 2026-11-27/28) — unchanged

## Character studio: report

The tool is built, the brief's proof is run on the three test models, and both of the director's notes are folded in. All eight round-1 variants have been put through the protocol's §2 sheets, and the two comparison sheets are made. I opened every picture named below with Read. No git command that changes state was run, I wrote only to `pipeline/character/**`, `previews/character/<my ids>/**` and `/tmp/sunturn-character/`, and no process is left running.

### Commands (run from `pipeline/`)
```
nice -n 10 /opt/sunturn/venv/bin/python -m character.board <folder-or-glb> --id <id> [--rig f] [--no-rig] [--height 1.66]
    [--title ..] [--idea ..] [--out ..] [--front-yaw DEG] [--standins scarf,braid,lighter,pole] [--hours night,morning,noon]
    [--draft] [--only turn,face,detail,palette,weights,pose,sil,peers,world,key] [--compose-only]
/opt/sunturn/venv/bin/python -m character.compare <ids..> --out ../previews/character/<name>.jpg [--sheet costume|faces] [--rows ..]
```
- **Package files:** `board.py`, `stage.py` (Blender scenes and light), `pose.py` (an IK and figure-axis pose solver), `key.py`, `palette.py`, `compose.py`, `compare.py`, `common.py`, `poses/p1…p9.json` (`sunturn-pose/1` with optional extra keys) and `README.md`.
- **Kit changes:** none. I run the kit's `gltf_decode.mjs` unchanged. The posing is my own module, because `cozykit.prep.pose_figure` writes its solve back into the pose file and bakes the mesh.
- **Note 2, device and quality:**
  - `SUNTURN_RENDER_DEVICE=GPU` tries OptiX, then CUDA, HIP, Metal and oneAPI, using all threads. The default is CPU with 2 threads.
  - `SUNTURN_RENDER_QUALITY` multiplies the sample counts.
  - `SUNTURN_RENDER_SCALE` multiplies tile sizes, and defaults to 1.5 when quality is above 1.5.
- **Windows:**
  - The scratch folders default to `tempfile.gettempdir()`, and Node is found with `shutil.which`. No shell commands are used.
  - Fonts are EB Garamond (OFL), reused by path from `pipeline/ui/fonts/`; system fonts are only a fallback.
  - The README says what a Windows run needs.
  - Not tested on Windows or on a GPU here: that code is written to the API, not proven.

### Pictures and what I saw
**`previews/character/lale_taslak_0b/`** — `board.jpg` / `board_1920.jpg`, `key.jpg`, `parts/*`. The board has:
- **Turnaround:** five views at 314 px/m, with height ticks projected from the scene.
- **Key image:** the largest picture, upper right, as you asked.
- **Night frames:** full frame and 3×.
- **Morning and noon:** full frame and 3× each.
- **Faces:** a candle portrait and three atelier views.
- **Details and the skirt's leg-weight heat map.**
- **Footer:** silhouettes at 1:1 (194 px, 64 px and 40 px, on grey and on the 05:17 night value) next to Lokum and the other figures; nine poses lit and as silhouettes; the measured palette.
- **Turkish letters:** ş ğ ı İ ö ü ç checked on the render.

Night exposure: frame mean L 0.227–0.237, against the LOOK_FRAME target of 0.20–0.26.
- **Separation:** she now stands out from the ground because of a honey pool on the wall behind her, the candle on her shins and hands, and a cool sky rim. The rim light is light-linked to her alone; my first version painted a cold wedge on the wall, which I saw and removed.
- **Weakness:** at 1:1 game size her face is still only a few warm pixels. The 3× crop is what shows the face.

**Key image (protocol §1 cover, fixed frame and light):**
- **Pose:** kneeling on the right knee, back straight and inclined from the hips.
- **Hands:** left hand cupped a hand's width above the lantern; right hand holding a modelled 4 cm match.
- **Lokum:** at her knee.
- **Camera:** ¾ front from her left at 54°, 90 mm, chest height, f/1.6. The flame sits on the lower-right third and her face above it on the diagonal.
- **Light:** the match (key) and the candle, a faint cold sky and a narrow rim.
- **Stand-ins:** a braid loop, the dead lighter, and the 1.80 m pole lying along her line (it leads the eye into the frame). The draft keeps her own scarf, so she gets no scarf band.

Passes I looked at and fixed:
- Face unlit.
- Right-hand match hidden by the fist.
- Rim light washing the cobbles.
- Gutter line across the frame.
- Cobbles reading as cracked mud.
- Scarf band reading as a neck pillow.

**Three things I had to accept and did not hide:**
1. **Camera side.** From the brief's ~45° front the kneel read as standing, because the right shin was hidden. I turned the camera to 54° so the knee-down reads, at the cost of a less frontal face.
2. **Short arms.** The generated arms are short (shoulder to wrist ≈ 0.45 m), so the match hand stops 7–12 cm short of its target. The match therefore stays at chest height over the knee instead of near the lantern.
3. **The coat skirt.** It is bound to the thighs, so it drags behind the right knee as a sheet. On several round-1 models it forms a flat pale "tray" under the right forearm. That tray is visible in the b, c and e covers and is left as it is.

**`v2_woman/board.jpg`:**
- A rust-red coat; 55 % of her surface is over the C 0.065 ceiling.
- A satchel fused to the body and a ponytail.
- One complete run took 12.7 min.

**`chr_neighbour/board.jpg`** (no rig):
- Front found from geometry with high confidence; the front view does face the camera.
- She kneels on an odd comb-shaped stool.
- The "hands" detail is wrong: without a rig the outermost point found is her sleeve or elbow, not the hand. That is a known limit.
- One complete run took 7.5 min.

**`karsilastirma_test.jpg`** (draft, v2, neighbour): rows are cover crop, atelier ¾, night 3× and silhouettes. Standing at game size, the draft and v2 are nearly the same column. The neighbour is unmistakable.

**Round 1:**
- `lale_r1_a…h/` each have a full board, `key.jpg` and parts.
- `lale_r1_faces.jpg` rows: cover crop, candle face, atelier ¾ face, night 3×, silhouettes, and ¾.
- `lale_r1_costume.jpg` rows: front, ¾, back, face, hand, nape, and the skirt leg-weight map.
- The draft is the ninth column, labelled "taslak".
- Each variant took 13–19 min of rendering in all, done in passes. The a–d covers were rendered twice, after the match and scarf-band fixes.

### How the front is found
- **With a rig:** the toes (foot → ball joints) and the shoulder left–right axis must agree. They agreed within 1° on every rig tonight, so confidence is high.
- **Without a rig:** three cues decide which way she faces: how far the soles reach past the ankles forward against backward, the soles' centroid against the ankles', and the lap offset. Mirror symmetry then refines the angle.
- **Test:** the three test figures turned to 0, 90, 180, 270, 37, 137 and 251°. The correct front came back every time, within 2°.
- **Override and limits:** `--front-yaw` overrides it. Hidden feet on a straight-standing figure would drop it to "low".

### Time
- **Measured complete runs:** v2 12.7 min, neighbour 7.5 min, draft first run 15.8 min (before I lowered the samples).
- **Main costs:** the three 1920×1080 game frames (about 1.5–2.5 min each on this loaded machine) and the key image (2–4.5 min).
- **Margin:** a rigged board is under 15 min with little to spare.

### Art director's reading of the draft Lale
- **What a stranger would say she is:** a young woman, early twenties, in an old army-style greatcoat and a red scarf, a student or a traveller. Not 31, and not a nurse.
- **What works:**
  1. The value plan: a charcoal column with one red reads at 194 px and holds in candle light.
  2. The coat has weight and wear, and the boots are right.
  3. In the candle portrait and the key image there is a mood worth building on.
- **What does not work:**
  1. A porcelain, young face whose texture smears at the mouth.
  2. Mitten hands with fused fingers.
  3. A helmet of hair plus a scarf heaped like a towel, which hides the jaw and fuses at the nape. On top of that, 89 % of the skirt below the hip is fully bound to the legs, so the coat tears into trousers in every run, jump and sit.

### What the design team and the prompts should change
- **Hair:** all eight round-1 heads came back with the same short cropped helmet. From behind there is no knot, which leaves no place for the braid and gives a male read from the back and at 40 px (f worst).
  - *Prompt:* ask for "a visible small low knot or bun at the nape, hair clearly long".
- **Hands:** fingers are fused into 2–3 lumps on a, b, c and e–h. Only d has separate fingers.
  - *Prompt:* "fingers spread wide apart, each finger separate". Plan a hand fix in round 2 anyway.
- **Skirt:** 76–93 % of below-hip vertices are bound at ≥ 0.9 to the legs on every rig. That confirms protocol §5.5: re-weight the skirt to the pelvis before any motion is judged.
- **Silhouette:** the nine standing and running silhouettes are nearly identical. At game size, costume differences of this kind do not separate her. The braid loop, the pole and the scarf line must carry her read.
- **Prompt adherence:** coats came back double-breasted against the prompt. d's burgundy trousers break the value step. The scarf band at the throat (our stand-in) works as a colour point in candle light.

### My ranking of the eight (cover first)
1. **h (Sade):** the most specific adult face, stern and heavy-jawed, late 30s; holds in candle light; the cover is lit and readable.
2. **c (Uykusuz):** thinner and older; the knit and single-breasted coat are the most "hers"; the cover suffers from the coat-sheet "tray".
3. **g (Keskin):** narrow, long nose; the cover reads well; but the face is smooth and young and edges androgynous at ¾.
4. **b (Onun paltosu):** a composed, credible face in her 30s and the long coat; T-pose arms; tray artifact on the cover.
5. **a (Vardiya sonu):** a good baseline costume, groomed brows. The cover fails: the match is hidden even after the fix, so her face is dark. It needs a camera or hand pass, not a judgement.
6. **f (Sağlam):** boyish; the male read at ¾ and in silhouette is confirmed.
7. **e (Oyuk):** young, smooth, large eyes; missed "gaunt"; doll risk.
8. **d (Kendi paltosu):** a model face, a green coat and burgundy trousers. It does have the only separated fingers, which is worth noting for round 2.

### Limits of the tool
- **Generated skin weights:** used raw. The protocol's second, re-weighted "beauty" render is not built.
- **Protocol items not built:** the basket-carry sheet, the mid-thigh cross-section and the props sheet.
- **Stand-ins:** plain shapes. The lantern glass glows through a texture mask.
- **World set:** a simple strip (wall, cobbles, gutter, door recess), not the KF1 street.
- **Without a rig:** no poses and no key image, and the hand and nape are found from geometry (the neighbour's hand detail is wrong).
- **The idea line:** round-1 titles take their idea from the round-1 JSON, which is in English, so the board shows it in English. The labels are Turkish.
- **Windows and GPU:** not proven here.

