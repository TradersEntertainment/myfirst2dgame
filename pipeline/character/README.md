# pipeline/character — karakter stüdyosu (character studio)

**Türkçe özet.** Bu araç, dışarıda üretilmiş (Tripo) bir karakter modelini — iskeletli ya da
iskeletsiz — oyunun kendi ışığında, Blender/Cycles ile çizilmiş tek bir sunum panosuna çevirir:
dönüş (ön, üç çeyrek, profil, üç çeyrek arka, arka), yüz ve portre, ayrıntılar, oyun kamerasında gece /
sabah / öğle (tam kare ve 3× büyütme), siluetler, poz seti, palet ve — iskelet varsa — anahtar görüntü
(Lokum'un fenerini yakmak için diz çökmüş Lale). İkinci komut birçok adayı yan yana koyar. Hiçbir resim
rötuşlanmaz: modelin ne olduğu görünür.

## Commands (run from `pipeline/`)

```
/opt/sunturn/venv/bin/python -m character.board <folder-or-glb> --id <id> [--rig <rigged.glb>] [--no-rig]
    [--height 1.66] [--title "..."] [--idea "..."] [--out previews/character/<id>/] [--front-yaw DEG]
    [--poses DIR] [--draft] [--only turn,face,detail,palette,pose,sil,peers,world,key] [--compose-only]

/opt/sunturn/venv/bin/python -m character.compare <id> <id> ... --out previews/character/<name>.jpg
    [--labels "id=label,..."] [--title "..."] [--sheet costume|faces] [--rows key,turn,front,back,face,portrait,hands,nape,weights,night,sil]
```
`--sheet costume` = ROUND1_PROTOCOL sheets a–d (front, ¾, back, face ¾, hand, nape, the skirt's leg weights);
`--sheet faces` = a, e–h (the cover, the face in candle light, the face ¾, night 3×, silhouettes, ¾). Without
`--sheet`: cover, atelier ¾, night 3×, silhouettes.

## Render device, quality, Windows

| variable | default | meaning |
|---|---|---|
| `SUNTURN_RENDER_DEVICE` | `CPU` | `CPU`: 2 threads (this shared Linux machine). `GPU`: Cycles on OptiX, falling back to CUDA, HIP, Metal, oneAPI; all threads. If no GPU is found it says so in the log and renders on the CPU. |
| `SUNTURN_RENDER_QUALITY` | `1.0` | multiplies every sample count (e.g. `8` for final boards on an RTX 3090) |
| `SUNTURN_RENDER_SCALE` | `1.0` (`1.5` when the quality is above 1.5) | multiplies the board's tile sizes (turnaround, faces, portrait, details, 3× crops, poses, key image); the game-size frames (1920×1080) and the silhouettes (117 px/m) never change |
| `SUNTURN_CHARACTER_SCRATCH` | `<temp>/sunturn-character` | renders before conversion, decoded GLBs, the peers' silhouette cache |
| `SUNTURN_TRIPO_TOOLS` | `<temp>/sunturn-tripo-tools` | the Node packages of the meshopt decoder |

`<temp>` is Python's `tempfile.gettempdir()` (`/tmp` on Linux, `%TEMP%` on Windows). Paths are built with
`pathlib` / `os.path` (portable); no shell command is called; Node is found with `shutil.which('node')`.

**A Windows run needs:** Python 3.11 with `bpy` matching Blender 5.x, `numpy`, `scipy`, `pillow` (and
optionally `fontTools`); Node 18+ on `PATH`; the decoder packages:
`npm install --prefix %TEMP%\sunturn-tripo-tools @gltf-transform/core @gltf-transform/extensions @gltf-transform/functions meshoptimizer`
(or set `SUNTURN_TRIPO_TOOLS` to where they are). Then, from `pipeline\`:
```
set SUNTURN_RENDER_DEVICE=GPU
set SUNTURN_RENDER_QUALITY=8
python -m character.board ..\pipeline\_explore\lale_round1\lale_r1_g --id lale_r1_g --standins scarf,braid,lighter,pole
```
Fonts come from the repository (`pipeline/ui/fonts/ui.ttf` and `title.ttf`: EB Garamond, SIL OFL 1.1, licence
`pipeline/ui/fonts/OFL_EBGaramond.txt`), so the board's Turkish text renders the same on every machine; the
system fonts are only a fallback. Not tested on Windows here (no Windows machine): the GPU path and Windows
paths are written to the API, not proven.

- A folder is read as `model.glb` + `rigged.glb` (the rig is used when present; `--no-rig` ignores it).
- `--title` / `--idea`: default from `docs/design/character/lale_round1.json` when the id starts with a
  variant id (`v3_yabanci_a` → variant `v3_yabanci`).
- `--draft`: small sizes and few samples, for development (about 6 minutes).
- `--standins scarf,braid,lighter,pole`: the stand-ins of ROUND1_PROTOCOL §1 in the key image (a red band
  wound at the throat, a 0.25 m braid loop with a pale band at the nape, the dead plastic lighter on the
  cobbles by her knee, the 1.80 m pole lying along her line). Default `braid,lighter,pole` (the draft has its
  own scarf); the round-1 variants use all four.
- `--hours night,morning,noon`: which game-camera hours to render (the others stay from earlier runs).
- A folder may hold `rigged.glb` or `rigged_export.glb` (round 1 has only the latter); a folder without
  `model.glb` uses the rigged file for everything.
- `--only` re-renders some parts; the others stay from the last run (`parts/parts.json` keeps them);
  `--compose-only` only lays the board out again.
- Run with `nice -n 10`; the renderer uses 2 threads. One render at a time on this machine.
- Needs Node and `/tmp/sunturn-tripo-tools` to decode the generator's meshopt files (install line in
  `docs/COZYKIT.md` §4). Decoded copies are cached in `/tmp/sunturn-character/decoded/`.

Tonight's proof (see the report for the exact runs):
```
nice -n 10 /opt/sunturn/venv/bin/python -m character.board _explore/tripo_test3/chr_lale --id lale_taslak_0b \
    --title "lale_taslak_0b — taslak Lale" --idea "..."
nice -n 10 /opt/sunturn/venv/bin/python -m character.board _explore/tripo_test2/v2_woman --id v2_woman --title "..."
nice -n 10 /opt/sunturn/venv/bin/python -m character.board _explore/tripo_test3/chr_neighbour --id chr_neighbour --height 1.24 --title "..."
/opt/sunturn/venv/bin/python -m character.compare lale_taslak_0b v2_woman chr_neighbour --out ../previews/character/karsilastirma_test.jpg
```

## Outputs (`previews/character/<id>/`)

| File | What it is for |
|---|---|
| `board.jpg` (3840×2160), `board_1920.jpg` | the presentation board: what the owner sees |
| `key.jpg` (1920×1080, rigged only) | the key image: kneeling to light Lokum's lantern, a film still (`key.py`) |
| `parts/turn_*.jpg` | turnaround, atelier light, orthographic, all five at the same px/m (`parts.json` → `turnaround`) |
| `parts/face_*.jpg`, `parts/portrait.jpg` | head and shoulders front / ¾ / profile; the portrait in one low warm source |
| `parts/detail_*.jpg` | right hand, collar and scarf, coat hem and boots, back of the head |
| `parts/world_{night,morning,noon}_full.jpg` | the game camera, 1920×1080, 1:1 game size |
| `parts/world_*_3x.jpg` | the same camera at 3× focal length centred on her: rendered, not upscaled |
| `parts/pose_*.jpg`, `parts/sil_pose_*.png` | the pose set lit (atelier, ¾) and as game-size side silhouettes |
| `parts/sil_standing.png`, `sil_tortoise.png`, `peer_*.png` | silhouettes at 117 px/m (alpha PNG) |
| `parts/parts.json` | everything measured: the front and how sure, landmarks, palette, frame L values, timings, the log |

## What each picture answers

- **Turnaround** — form and material: the cut of the coat, shoulders, proportion. Light: a 2.6 m soft
  key upper-left-front (warm white), a low cool fill right, a narrow cool rim upper-right-back and a weaker
  one left-back; a dark neutral cyclorama (#2B2A29) with a soft contact shadow. Orthographic, camera tilted
  5° down, 2.0 m of height in frame for every candidate; the faint lines are 0 / 0.5 / 1 / 1.5 m, projected
  from the scene (not drawn by guess).
- **Face** — 100 mm, head and shoulders; texture shown at its own resolution, never sharpened. **Portrait**:
  the atelier lights off, one warm point light (#FFB46B) at chest height in front and to her left, a faint
  cool rim: how the game lights her.
- **Details** — located from the rig's joints (hand, neck, head); without a rig from the geometry (and the
  log says so).
- **In the world** — ART_DIRECTION 6.1's camera: 21 m, 2.6 m high, looking at 1.9 m, vertical FOV 24.7°,
  1.6 m look-ahead; she is ≈ 194 px of 1080 (18 %). A strip of andesite cobbles, a gutter, a lime-washed
  wall at 1.1 m with a damp plinth, a door recess for scale. Lokum (the test tortoise, 0.38 m) with the
  test brass lantern on his back at her feet. *Night*: the candle (point light #FFB46B) + a dark blue sky
  dome + a high moon from the right (#B7C3D9). *Morning*: sun 7° from the left (#FFB27A), sky #5D6E95 →
  #F0B48E. *Noon*: high sun (#FFF3E2), sky #5F86B8 → #C9D4DE. With a rig she stands in pose p1. OKLab L of
  every full frame is measured (`parts.json` → `world.*.oklab_L`) against ART_DIRECTION 5.4.
- **Silhouettes** — pure black, side view facing right, 117 px/m (game size at 1080p), on mid-grey and
  on the 05:17 night value (#20283A), plus 64 px and 40 px thumbnails, next to Lokum and the two other test
  figures (cached in `/tmp/sunturn-character/peers/`).
- **Poses** — `poses/*.json`, posed on the generated 80-joint rig with its generated skin weights,
  **uncorrected**: where the coat tears or swallows the legs is shown as it is.
- **Palette** — measured on the base-colour texture (area-weighted surface samples, k-means in OKLab),
  each swatch with OKLCh and its place against ART_DIRECTION 4.1's ceiling (C ≤ 0.065, accents ≤ 0.11).
- **Key image** (`key.py`) — pose `p8_diz_cokme`; night; the camera ¾ front from her left at 54° to her
  facing, 90 mm, at chest height, f/1.6 focused between her face and the flame; the lantern's flame placed on
  the lower-right third crossing, her face above it on the diagonal; lights: the match (4 W point) and the
  candle in Lokum's lantern (5 W point), a faint cold sky, a faint moon and a narrow cool rim behind her;
  the foot of a lime-washed wall 4 m behind her, out of focus; the stand-ins of ROUND1_PROTOCOL §1 when asked.
  Every figure is put in the same pose, set and light; the camera is solved per figure so that the flame and
  her head land on the same places (the frame is fixed relative to her, not in absolute pixels).

## How the front is found

- **With a rig:** the toes (foot → ball joints) and the left-right axis of the shoulders (upperarm_l −
  upperarm_r, crossed with up) must agree; confidence *high* when they agree within 20°. The geometric
  estimate is computed too and logged as a check.
- **Without a rig:** three cues scored over 72 directions — how far the soles reach beyond the ankles
  forward vs back, where the soles' centroid lies relative to the ankles', and how far the lower body sits
  ahead of the upper (decisive for a seated figure) — then the angle is refined by left-right mirror
  symmetry and snapped to the nearest 90° when within 6°. A weak tie-break prefers +X (the generator's
  usual facing). Tested on the three test figures turned to 0/90/180/270/37/137/251°: the right front every
  time, within 2°. The log states the margins; `--front-yaw` overrides.
- What it cannot know: a figure leaning or twisted so that toes and torso disagree; a model whose feet are
  hidden under a dress *and* that stands straight (then only symmetry and the weak prior are left: the log
  says *low*).

## Pose files (`sunturn-pose/1`)

The format of `pipeline/assets/chr/poses/*.json` (cozykit.prep): figure metres at `height_m`, front −Y, her
left +X, origin between the feet; `ik`, `look`, `rotate` (bone-local XYZ degrees). Targets scale with the
figure's height. This tool adds optional keys (ignored by other readers):

| key | meaning |
|---|---|
| `pelvis: {offset, turn}` | move / turn the pelvis (figure axes; degrees, X = her left, Y = her back, Z = up) |
| `turn: [[bone, [rx, ry, rz]], ...]` | turn a bone about its own joint in figure axes (in order); +rx bows forward |
| `ik[].bone` | `hand_l/r` or `foot_l/r`: the target is the wrist / ankle; `pole` is a point the elbow / knee points at (the pole angle is solved per rig) |
| `flat_feet`, `after` | feet back to their rest orientation after the leg IK; extra turns after the IK |
| `ground` | `"auto"` (lowest point on the ground) or `{"lift": m}` (airborne) |
| `props` | `{"kind": "pole", "through": "hand_r", "toward"/"away_from": "hand_l", "length": 2.4, "head_beyond": m}`, `{"kind": "match", "hand": "hand_r"}` |
| `set` | `{"kind": "tortoise", "at": [x, y], "yaw": deg}`, `{"kind": "step", "size": [w, d, h], "under": "pelvis"}` (the pelvis is solved so the seat rests on the step) |
| `view.yaw`, `name_tr`, `name_en`, `about` | the lit picture's turn; labels |

The nine poses: p1 standing (weight on the left leg, hands in pockets), p2 first step of a run, p3 middle
of a run, p4 top of a jump with the knees drawn up, p5 landing, p6/p7 two-handed overhead strike with the
2.4 m stand-in pole (wind-up / hit), p8 kneeling to light the tortoise's lantern (the key image's pose),
p9 sitting on a 0.20 m door step. The IK error of every chain is in the log (`parts.json` → `poses[].log`):
the generated arms are short (shoulder to wrist ≈ 0.45 m at 1.66 m), so some hand targets are missed by a
few centimetres.

## Time

On this machine (Cycles CPU, 2 threads, OIDN denoiser, `nice -n 10`, with other agents rendering): see
`parts.json` → `timing_s`. Measured tonight, one complete board in one run: **v2_woman (rig) 12.7 min**
(atelier 5.5, world 4.1, key 3.0); **chr_neighbour (no rig) 7.5 min**; the first complete draft-Lale run took
15.8 min with higher sample counts, which were then lowered. Round 1 was rendered in passes (cover + face;
night + poses + silhouettes; the rest): 13–19 min of rendering per variant in all. `--draft` ≈ 5–6 min. The
heavy parts are the three 1920×1080 game frames and the key image. Emissive flames and glass use
`emission_sampling = NONE` (their light comes from point lights): without that a lantern's 10k emissive
triangles became mesh lights and a frame took 6× longer.

## Measured vs judged by eye

Measured: the front and its margins; scale (height, px/m, the 18 % frame share in px); IK errors; the
palette and its chroma; the OKLab L of every game frame (mean, darkest 5 %, brightest 2 %) and its 95th
percentile chroma; render times. Judged by eye: everything about the light and the composition, whether the
coat tears, whether she reads at game size, whether a face is specific or a doll.

## Known limits

- The kit (`pipeline/cozykit`) is not changed; this package copies what it needs: the decoder is the
  kit's Node script run as is; the posing is a new solver (`pose.py`), written because `cozykit.prep.pose_figure`
  writes its solve back into the pose file and bakes the mesh, and the board needs many poses on one live rig.
- The generated skin weights are used as delivered: the coat follows the thighs; that is the point of
  showing them. No re-weighting, no cloth.
- The stand-ins (pole, match, step) are plain shapes; the tortoise and lantern are the raw test files (the
  lantern's painted-opaque glass is made to glow by a texture-brightness mask, a stand-in for the glass slot).
- The world strip is a simple set (wall, cobbles, gutter, door recess), not the KF1 street.
- Without a rig: no poses, no key image; hands and the nape are located from geometry (labelled).
- The seated neighbour's height (1.24 m crown when seated) is an estimate given on the command line.
- The ROUND1_PROTOCOL asks for more than this tool does tonight (raw vs re-weighted skirt renders, a skirt
  weight heat map, the basket carry, the stand-in scarf band and braid loop, the pole at 1.95 m); see the
  report.
