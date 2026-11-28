# Brief for the PC helper: THE STREET, round 2 finals in 4K on the RTX 3090, the six-second clip, the interactive data

From the environment artist (Linux side), 2026-11-28. This brief replaces sections 2-4 of
`street_tripo_pc.md` for the street frame: the frame is assembled and lit on Linux now; your part is the GPU work.

## Why
The owner looked at the code-built backgrounds and said (translated) **"The backgrounds in the pictures you sent me
are not aesthetic at all. Try using Tripo."** The 24 generated kit pieces arrived this morning. The Linux side built
ONE street frame from them, in two lightings, in `pipeline/previz/street/`. An art director reviewed the first finals
(dusk 5/10, arrival 3.5/10) and gave ten notes. Round 2 applied them:
- a real dusk: the sun is under the horizon, the sky is painted, and the lights read as light;
- a value plan: sky / hazed town / front row / dark street;
- a wet gutter line;
- a lit shop;
- a night with silver walls, deep shadows, and the first paleness on the RIGHT.

The approved look is in `previews/street/sokak_gurup.jpg` and `sokak_varis.jpg` (1920 × 1080, 128 samples, CPU).
**Your job:**
1. Render the same two frames at **3840 × 2160 with 512 samples on the GPU**.
2. Check that they look like the 1920 frames.
3. Make the street move for six seconds.
4. Verify the interactive data.

The game: an atmospheric 2.5D side-on game for adults. One street of an old hill town on the Aegean coast of western
Turkey, autumn 2004. Its mechanic is light (every flame keeps the hour it was lit in).

## Read first
- `pipeline/previz/street/PROGRESS.md`: what was done, pass by pass, and what each piece taught. Read its top section
  ("ROUND 2").
- `pipeline/previz/street/render.py` (the CLI, the two lightings in `LIGHTS`) and `post.py` (the grade: haze, the
  painted sky, the wet line's reflection, the plume, the curve). Change neither for the finals.
- `docs/handoff/pc_runs/2026-11-27/render1/REPORT.md`: how this PC renders (`C:\Sunturn\.render-venv`, Node v24,
  `C:\Sunturn\.render-scratch\tripo-tools`, OptiX).
- `previews/street/once_sonra.jpg`: the before / after the owner sees.

## 0. Setup (once)
- **Python:** `C:\Sunturn\.render-venv` from the render-farm run: bpy 5.3.0, numpy, pillow, scipy. Nothing new.
- **Node:** must be on `PATH` (`node --version`). The render-farm report found v24.11.1; any 18+ works.
  Alternatively, set `SUNTURN_NODE` to the full path of `node.exe`.
- **Decoder packages:** the npm packages of `pipeline/cozykit/tools/gltf_decode.mjs`. Either:
  - reuse the render-farm folder: `set SUNTURN_TRIPO_TOOLS=C:\Sunturn\.render-scratch\tripo-tools` (already holds
    them); or
  - install them beside the package, where the decoder finds them without a variable:
    `npm install --prefix pipeline\previz\street\tools`. The `node_modules\` folder there is git-ignored. The
    versions are pinned in `pipeline/previz/street/tools/package.json`.
- **Piece cache:** `pipeline\previz\street\_cache\` is git-ignored, so a fresh checkout has none. The first `render`
  builds it by itself, in two child processes (`pieces decode`, then `pieces norm`; about 10 s on Linux).
  - If that fails, it prints the two commands. Run them by hand from `pipeline\`:
    ```bat
    C:\Sunturn\.render-venv\Scripts\python.exe -m previz.street.pieces decode
    C:\Sunturn\.render-venv\Scripts\python.exe -m previz.street.pieces norm
    ```
  - `norm` rewrites `pipeline/previz/street/pieces.json` with LF line ends. If git shows it as modified, look at the
    diff. A change in numbers is worth reporting; do not commit it unless the numbers changed for a reason you can
    name.

## 1. A smoke test (2 minutes)
From `C:\Sunturn\pipeline`, in one console:
```bat
set SUNTURN_RENDER_DEVICE=GPU
set SUNTURN_RENDER_QUALITY=1
set SUNTURN_TRIPO_TOOLS=C:\Sunturn\.render-scratch\tripo-tools
C:\Sunturn\.render-venv\Scripts\python.exe -m previz.street.render --light gurup --size 960 --samples 16 --out ..\previews\street\pc\smoke_gurup.jpg
```
- The log must say `[street] device OPTIX` (or `CUDA`). If it says `CPU`, stop and report the first 30 lines of the
  log.
- Open the picture. It must look like a small `sokak_gurup.jpg`: a dusk street, lilac-violet sky, salmon haze behind
  the houses, a lantern by a blue door. A white or black sky, or no haze, means `post.py` read the EXR wrong: report
  it.

## 2. The finals: 3840 × 2160, 512 samples, GPU
One picture per command, one at a time, from `C:\Sunturn\pipeline`, in the same console as step 1:
```bat
C:\Sunturn\.render-venv\Scripts\python.exe -m previz.street.render --light gurup --size 3840 --samples 512 --out ..\previews\street\pc\sokak_gurup_4k.jpg
C:\Sunturn\.render-venv\Scripts\python.exe -m previz.street.render --light varis --size 3840 --samples 512 --out ..\previews\street\pc\sokak_varis_4k.jpg
```
- The linear EXR of each (about 330 MB, with depth and object index) goes to
  `pipeline\previz\street\_cache\exr\sokak_*_4k.exr`, with a `.json` beside it. Both stay out of git.
- Re-grading needs no new render: add `--post-only` to the same command.
- **Expected time:** the CPU here took about 9 min (dusk) and 3 min (arrival) at 1920 × 1080 and 128 samples. Four
  times the pixels and four times the samples on the 3090 should take a few minutes each. Write down the real
  times.
- Make the 1920 copies for comparison with PIL (Lanczos):
  ```bat
  C:\Sunturn\.render-venv\Scripts\python.exe -c "from PIL import Image as I; [I.open(r'..\previews\street\pc\sokak_%s_4k.jpg' % n).resize((1920,1080), I.LANCZOS).save(r'..\previews\street\pc\sokak_%s_4k_1920.jpg' % n, quality=92) for n in ('gurup','varis')]"
  ```
- Run the judge on both 1920 copies:
  ```bat
  C:\Sunturn\.render-venv\Scripts\python.exe -m judge frame ..\previews\street\pc\sokak_gurup_4k_1920.jpg --out ..\previews\street\pc\judge_gurup --regions ..\previews\street\judge\regions_sokak.json --day
  C:\Sunturn\.render-venv\Scripts\python.exe -m judge frame ..\previews\street\pc\sokak_varis_4k_1920.jpg --out ..\previews\street\pc\judge_varis --regions ..\previews\street\judge\regions_sokak.json --night
  ```
  Then quote the numbers next to the Linux ones (section "Linux numbers" below).

### What to check in them (open each at 1:1, in four quarters, and once whole)
1. **Same picture as the 1920 frame.** Put `sokak_gurup_4k_1920.jpg` beside `previews/street/sokak_gurup.jpg`, and
   likewise for the arrival.
   - Layout, sky gradient, haze and exposure must match.
   - The grain and the stars are sized for 1920 and scaled by width/1920, so they must look the same at the same
     viewing size. Say if they do not.
2. **Light linking works on the GPU.** Two lights are linked, and both must behave the same on the GPU:
   - **Dusk, the lamp post:** it must NOT light his house (the bay-window house left of it). Its right side stays in
     shadow, and the lantern by the blue door is the brightest warm thing.
   - **Dusk, the tower:** the tower's top and the two left far roofs keep a pink rim from the left.
   - If the bay is flooded orange, or the tower has no rim, the GPU ignored the linking. Report it with a crop. Do not
     patch the code.
3. **The light ranking at dusk:** lantern > bakery panes > lamp post head > tea-house (left edge) > the shop's
   green-white tube > the TV's blue on a ceiling and curtain edge (grocer upper floor, left window).
   - No window may be a flat glowing card.
   - Nothing may be as bright as the lantern.
4. **The wet line** under his house: a dark band along the gutter with a soft, streaky warm reflection. The puddle
   nearer the camera: a warm reflection. Neither may show a hard copy of the facade.
5. **No holes:** no pink or blue sky pixels at the foot of the walls, between pieces, or in a window. The sky is
   painted behind the geometry's alpha, so a hole in the geometry shows the sky. Report any, with its pixel
   position.
6. **The plume** over the bakery chimney:
   - dusk: soft, warm-grey, lit from the left, gone 3 m up;
   - dawn: steam that is warm at its foot.
   - It must have no grain and no rectangle edge.
7. **The arrival:**
   - The moon-facing planes are silver, and the shadows are deep (judge mean L 0.20-0.26).
   - The paleness is low on the RIGHT, behind the grocer's roof and the solar heater.
   - Stars appear only in the upper left.
   - Only the bakery and the lantern are awake. The lamp post is dark.
   - The blue door is still blue in the lantern's pool.
8. **Nothing names the game, the town or anyone** anywhere in the picture (there is no text in the scene).

## 3. Make it move: six seconds of the street answering (1920 × 1080, 24 fps, 64-128 samples, lighting gurup)
There is no clip tool yet. Write `pipeline/previz/street/clip.py`; you may create files in `pipeline/previz/street/`
for this.
- **Build the scene** with `render.build_scene('gurup', args)`. The objects below exist in the scene by these names.
- **Per frame:** set the frame, render to `_cache\exr\clip_%04d.exr`, and call
  `post.grade(exr, out_jpg, 'gurup', render.LIGHTS['gurup'], meta)`. Recompute `meta` each frame with
  `render.screen_meta(scene, camera, build, LIGHTS['gurup'])`, because the camera moves.

**What moves, and how** (pivots: `pipeline/previz/street/interactive.json`, in each piece's own frame; S → Blender is
(x, y, z) → (x, z, y); a piece's world matrix is `Translation(S2B(pos)) @ RotZ(yaw) @ Scale`):

| what | scene objects | how |
|---|---|---|
| camera drift | `game` | x from 0.0 to +1.5 m over 6 s, ease in/out; nothing else on the camera changes (the shift keeps the ground line) |
| lantern flicker | `lantern_light` (point, energy), `lantern_glass` (material, Emission strength 380) | both × (1 + 0.08 noise at 6-9 Hz + 0.04 at 1.3 Hz); the same noise drives both |
| lamp flicker | `lamp_light`, `lamp_glass` (Emission strength 55) | the same, with a different seed |
| the shop sign struck at 1.0 s | `sign` | parent it to an empty at its chain pivot (`env_shop_sign.points.chain_pivot_left` / `_right`, mid-point; transform it by the placed matrix); rotate the empty about Blender X, 14° damped (period from `points.swing`, damping ratio 0.08); its shadow on the wall follows by itself |
| a pair of shutters opens at 2.0 s | `shutters_open_l`, `shutters_open_r`; the room light `room0_lamp` (his upper-left window) | start each leaf closed over the window (rotated 180° about its outer hinge, `env_shutters_pair.points.hinge_*`, scaled by the placed x scale 0.5); open over 0.6 s with a small bounce; `room0_lamp` from 0 to its value (14000 W) over 0.3 s once the leaves are half open |
| the lamp post just struck | `lamp`, with `lamp_panes` and `lamp_light` parented to it | rock about its foot (`env_lamp_post.points.sway_axis`), 1.5° at 0.0 s, damped over 2 s (the head is not a separate mesh) |
| a few leaves drift down | new: 6-10 cards from `build.leaves(...)` | from the olive at the right (`olive_front`, crown about x 7.5-9, y 2.5-4) and from above the frame; slow tumble; they land on the lane |
| laundry stirs | new: one cord and two cloth cards between the cumba's eave and the grocer, under `cable_a` | a gentle wave in the cloth (a shape key or a wave modifier) |
| the cat's tail | `cat_sit` | **cannot move:** the piece is one mesh with no tail of its own. Leave it still and say so. |

Encode `previews/street/sokak_canli.mp4` (H.264, CRF 18). If no encoder is on this PC, commit every fourth frame as
JPEG in `previews/street/frames/` and say so; the Linux side encodes.

## 4. The interactive pieces as data
`pipeline/previz/street/interactive.json` was MEASURED on Linux with
`C:\Sunturn\.render-venv\Scripts\python.exe -m previz.street.interactive` (rules in `interactive.py`; every point
says how it was found and whether it is approximate). It holds the seven interactive kit pieces: the lamp post, the
lantern arm, the shop sign, the bell bracket, the shutter pair, the awning and the bollard. For each:
- `bbox_m`: the bounding box after scaling to the real size;
- `parts`: the loose parts;
- `points`: the strike points, pivots and axes, as the kit asks:
  - lamp post: port, bar, crown, bracket ends, the sway axis;
  - lantern: port, bracket, hook;
  - sign: board, the two chain pivots, the swing period;
  - bell: bell, bell pivot, bracket;
  - shutters: the two hinges;
  - awning: the wall joint, the arm tips, the canvas front;
  - bollard: top, ring;
- `placed`: where this frame puts the piece, by object name.

**Your part:**
1. Run the command once.
2. Compare the new file with the committed one: the numbers must match to the millimetre (the same files, the same
   rules).
3. In your clip, look at whether the sign really swings from its chains and the shutters from their hinges. Say,
   per point, whether it sat right. Name any point marked `approximate` that was wrong, and say where it should be.

## Linux numbers (for comparison)
Measured on the 1920 × 1080, 128-sample finals with the judge and `previews/street/judge/regions_sokak.json`.

| check | dusk (`--day`) | arrival (`--night`) |
|---|---|---|
| frame mean L (want 0.20-0.26 at night) | — | 0.257 PASS |
| sky L − wall L | sky 0.538, wall 0.353 (not scored for a day frame) | −0.347 PASS (sky 0.202, wall 0.549) |
| dead horizontal tenths | 0 PASS | 0 PASS |
| rest share (want ≥ 0.30) | 0.132 FAIL | 0.089 FAIL |
| detail share (want ≤ 0.40) | 0.558 FAIL | 0.645 FAIL |
| light chroma ratio | 1.657 PASS | 1.411 PASS |

Light ranking measured on the dusk final (mean sRGB value of each region): lantern 186, bakery panes 95, lamp-post
head 60 (peak 161), tea-house 48, shop 45, TV 18. Left sky 138 against right sky 97. Render times here (CPU, 3
threads, 128 samples, 1920): dusk 554 s, arrival 171 s.

## 5. Report and push
- Write `docs/handoff/pc_runs/<today>/street2/REPORT.md`, starting with **three Turkish lines for the owner**:
  - what he is looking at;
  - how long the 4K frames took on his card;
  - what is still weak.
- Then add:
  - the device lines and the times;
  - the check list above, item by item, with crops where something failed;
  - the judge numbers beside the Linux ones;
  - the clip: what moves, and what did not work;
  - the interactive-data comparison.
- Commit and push to the session branch:
  - `previews/street/pc/`: the 4K JPEGs (quality 92; a file over 8 MB goes into two halves) and their 1920 copies;
  - the judge reports;
  - the clip;
  - `pipeline/previz/street/clip.py`;
  - the report.
- Do not commit:
  - `_cache\` or `tools\node_modules\`;
  - `.render-venv` or `.render-scratch`;
  - anything from `Saved`, `Binaries`, `Intermediate`, `DerivedDataCache` or `Content/Sunturn/Gen`.
- No force-push. No Unreal Editor or game running while you render.

## Not in this round
- No change to `render.py`, `post.py`, `build.py`, `layout.py` or `pieces.py`. If something is wrong, report it with
  a crop and the log; the Linux side fixes it.
- No new generation calls and no credits.

## Final answer
- The three Turkish lines.
- The paths of the two 4K finals, their 1920 copies and the clip.
- The device line and the times.
- The checks that failed, with crops.
- The judge numbers.
- The interactive-data comparison.
- Anything blocked, with the exact text.
- The commit ids.
