# Kare takımı / frames kit — `pipeline/_explore/lale_surreal/kit`

**Türkçe özet.** Dört tasarımcının Lale'si ve gerçekçi karşılaştırma ("h") birebir aynı sekiz resimde
yargılansın diye yazıldı. Tasarımcı yalnızca figürünü kuran bir `build(pose)` fonksiyonu verir; takım
sokağı, ışığı, kamerayı, sahne nesnelerini (fener, kaplumbağa, sırık, kibrit) ekler ve aynı adlarla aynı
boyutta sekiz kare + bir temas sayfası yazar. Takımın kendisi figüre ışık vermez: her ışık sahnede
görünen bir kaynaktan (fener, ay, gök, atölye lambaları, kibrit, mum) gelir.

## The call

```python
import sys
sys.path.insert(0, '<repo>/pipeline/_explore/lale_surreal')        # the folder that holds kit/
from kit import frames, joints

def build(pose):            # 'stand' | 'run' | 'jump' | 'strike' | 'kneel' | 'turn'
    J = joints.pose_joints(pose)                # where our skeleton's joints are in this pose
    ...                                         # create your Blender objects (meshes, curves, armature...)
    if 'pole_butt' in J:
        frames.pole_prop(J['pole_butt'], J['pole_tip'])       # optional: the kit's pole
    return {}                                   # optional keys below

frames.render_all(build, {'id': 'a_cut_paper', 'label': 'A — kesik kağıt / cut paper'},
                  '<repo>/previews/character/surreal/a_cut_paper', quality='draft')   # or 'final'
```

Run it with the project's Python (bpy is a module there), from `pipeline/_explore/lale_surreal`:
`nice -n 10 /opt/sunturn/venv/bin/python -m <your_package>.<your_script>`. Examples: `kit/mannequin.py`
(the proof figure) and `kit/baseline.py` (the realistic baseline posed through the studio).

`build(pose)` is called once per picture, **in a fresh scene** (Blender factory settings, Cycles set up,
nothing else in it). Every object it creates is the figure; the kit parents the top-level ones to an empty
`figure_root` (it turns that empty for the turnaround and the head). Lights you create (a flame in your
pole's cup) stay and render. Name prop objects `pole*`, `match*`, `lantern*` or `candle*` so the height
measurement leaves them out.

Optional return keys: `'match': (x, y, z)` the match flame in the kneel (default: the joint table's
`match_flame`); `'match_stick': False` (you model the stick; the kit adds only the flame and its light);
`'lantern': (x, y)` the ground lantern's base (default the table's); `'exclude_from_silhouette': [objects]`.

`key`: a short ASCII id, or a dict `{'id', 'label', 'kneel_props': ['lantern'] | ['lantern', 'tortoise'] | [],
'lantern_lit': True}`. Default: the lantern only, its candle lit small (0.2 W) — the tortoise is optional
because the strangers remembered the tortoise and not her.

## Axes and units (the kit's world = Blender's world)

| | |
|---|---|
| 1 unit | 1 metre |
| +Z | up; the ground is the plane z = 0 (her soles on it, except in the jump) |
| +X | the way she faces and runs (to the right of the game camera) |
| +Y | her **left**, away from the game camera; the street wall's face is at y = +1.10 |
| −Y | her right; the game camera sits on −Y looking +Y, so it sees her **right** side |
| origin | the point between her feet |
| scene space (TECH_SPEC) | scene (x, y, z) = kit (x, z, y); Unreal = 100·(x, −y_kit, z) |

Height 1.66 m (LALE.md). The game camera is ART_DIRECTION 6.1's: 21 m away, 2.6 m high, looking at 1.9 m,
vertical FOV 24.7°, 1.6 m look-ahead (she stands left of centre); at 1080 lines a 1.66 m figure is
**194 px** (measured on the mannequin: 193.7 px).

## The poses and the joint helper (`joints.py`, no bpy)

`joints.pose_joints(pose, height=1.66)` returns `{name: (x, y, z)}` in kit axes. Names are our rig's
(`Sunturn/Content/Sunturn/Data/rigs/lale_draft.json`, 111 joints): `pelvis spine_01..05 neck_01 neck_02 head
clavicle_* upperarm_* lowerarm_* hand_* thigh_* calf_* foot_* ball_* braid_01..04 strand_l/r_01..02
coat_fl/fr/bl/br_01..04 bag_01..02 astro_chain astro_disc watch`, plus `head_top`, `toe_l/r`, `grip_l/r`
(palm centres, 7.5 cm beyond the wrist), and per pose `pole_butt pole_tip pole_cup`, `lantern` (base
centre), `match_flame`. `joints.BONES` lists (parent, child) pairs for a stick figure;
`joints.report()` lists unreachable targets (none at present); `joints.dump(path)` writes all six poses to
JSON for work outside Python. `joints.rest_joints()` gives all 111 rest joints.

**Where the numbers come from:** the rest skeleton is the draft rig (converted: kit = (−z, x, y) of the
file). The six poses are a **hand-measured table** (`joints.POSES`) solved on those bone lengths: pelvis
position, a forward bow of the upper body about the pelvis, a head pitch, two-bone IK for each limb to a
wrist / ankle target with an elbow / knee pole, a toe pitch, a backward swing of the braid and of the four
coat chains and an outward swing of the coat (open coat). The studio's pose files
(`pipeline/character/poses/`) were read for the stand, the jump and the kneel and adapted; they are written
for the generator's rig, a 2.4 m pole and an overhead strike, so the run and the strike are new.
**Caution:** the draft rig's arms are short (upper arm 0.239 m, forearm 0.209 m; shoulders at 1.27 m) — the
kneel needs a 55° bow and a 5 cm shoulder protraction to reach a lantern on the ground.

| pose | what it is |
|---|---|
| `stand` | at rest, weight even, the pole upright in her right hand, its butt on the ground by her right foot |
| `turn` | the neutral stand of the turnaround: arms hanging a hand away from the coat, no pole |
| `run` | the **passing** pose of a run to the right: right (near) leg under her, the left foot passing high behind the right knee, a 12° lean, right arm forward carrying the pole tip-up (22°), left arm back; braid swung back 28°, coat 22° |
| `jump` | the apex: knees drawn up and forward (pelvis at 1.15 m, ankles at 0.67–0.73 m), toes down, pole forward tip-up (38°), left arm back and up, coat open (28° out, 25° back), braid lifting (65°) |
| `strike` | a horizontal sweep at a lamp: a long lunge, left foot forward, both hands near the butt, the pole level at about 1.3 m and crossing a little towards her left |
| `kneel` | on the right knee, left foot planted forward, bowed 55° from the hips over a small lantern on the ground in front of the left foot (at x 0.54, y −0.04); the right hand brings the match to the lantern's open door, the left hand cups the lantern; the pole lies on the ground on her left |

The motion bones (braid 4, strands 4, coat 16, bag 2, astrolabe 2, watch 1) are in the table with their
pose swing, so a designer can hang the braid loop, the coat panels, the bag and the astrolabe where they
will be moved, and say how each is used.

## Props (`frames.py`)

- `pole_prop(butt, tip, cup=True, lit=False, flame_w=0.6)` — a 1.80 m wooden shaft, brass ferrule and a
  small brass flame cup at the tip; `lit=True` adds a small flame **with its point light** (the flame is
  the visible sun of its pool). Returns `{'objects', 'cup', 'lights'}`. Use it or replace it.
- `lantern_prop(base, lit=True, candle_w=0.8)` — a small square tin-and-glass lantern (0.11 m wide,
  0.22 m tall), its door open towards her, a candle inside. The cover adds it itself (0.2 W).
- `tortoise_prop(at, facing_deg)` — the test tortoise at 0.38 m with **no** lantern on him, beside her
  knee, watching. Only with `kneel_props: ['lantern', 'tortoise']`. Needs Node and the cozykit decoder
  (`SUNTURN_TRIPO_TOOLS`), like the studio.
- `match_prop(flame_at, towards, stick=True, watts=0.5)` — the lit match the cover places.
- also `flame()`, `wall_lamp()`, `mat_flat()`, `mat_emit()`, `hex_lin()` for designers who need them.

## The eight frames (identical for everyone)

| file | what |
|---|---|
| `F1_night_stand.jpg` 1920×1080 | the game camera; the street (andesite cobbles, gutter, a lime-washed wall 1.1 m behind her with a damp plinth, a door with a stone threshold for scale); one warm iron wall lamp (150 W point light at 2.55 m, 0.55 m to her front, behind her; its flame and faintly glowing glass seen) and a cool moon (#B7C3D9, high right); night sky #182033 → #4A4A62 |
| `F2_night_run.jpg` | the same frame, the run |
| `F3_day_stand.jpg` | the same framing by day: a mid-value plaster wall (#A2978A), a high sun #FFF3E2 from the upper left front, sky #5F86B8 → #C9D4DE |
| `F4_cover.jpg` **1600×2000** | the kneel from three-quarter front on her right (the match hand), 75 mm, low, f/2; the lantern (lit small) and the match flame (0.45 W) are the lights on her; a plastered wall 2.6 m behind with a louvred wooden shutter and a two-step stone step, out of focus, lit by a wall lamp out of frame on the left and a faint moon rim |
| `F5_turnaround.jpg` 1920×1080 | front, side (her right, facing right), back, three-quarter front — the `turn` pose in the atelier (dark neutral sweep, soft key upper left, cool fill, two rims); orthographic, 2.0 m of height per tile |
| `F6_head.jpg` 1920×1080 | head and shoulders three-quarter, 100 mm: **left half** the atelier's plain light, **right half** the same camera with the atelier off and one low candle-coloured flame (2.2 W, #FFB46B) in front of her below the chin, a faint cool rim |
| `F7_silhouettes.png` 1920×540 | pure black on mid-grey #808080, side view: stand, run, jump, strike, kneel at 116.9 px/m (a 1.66 m figure = 194 px), on a common ground line; below them the same row at 40 px |
| `F8_hours.jpg` 1920×1080 | the stand three times in three pools on the night street, 2.6× the game camera's focal length: **pre-dawn** (lamp glass lavender #B4A8F0; a broad soft light the sky's colour #8FA3C8), **noon** (glass white-gold #FFF2B0; a hard high white light #FFF3E2), **sunset** (glass honey #FFB347; a low amber light #FF9E5E raking from the left). The colours are MECHANIC 7.1 and ART_DIRECTION 5.2. The pool lights are stand-ins for the in-game hour pools (their direction is the hour's sun, the glass is the flame's label) |
| `sheet.jpg` 2400×940 | all eight, captions in Turkish and English (EB Garamond from `pipeline/ui/fonts`) |

`out_dir/parts/` holds the raw renders and `frames.json` (timings, the measured figure height in px,
the joint notes, the log).

## Quality, device, Windows

| | draft | final |
|---|---|---|
| render scale | 0.5 (F4 and F6 0.4), then Lanczos to the nominal sizes | 1.0 |
| samples (game / cover / atelier / head / silhouettes / hours) | 10 / 16 / 8 / 12 / 2 / 10, OIDN, 2 diffuse bounces | 256 / 512 / 192 / 256 / 32 / 256 |

`SUNTURN_RENDER_DEVICE=GPU` (OptiX, then CUDA, HIP, Metal, oneAPI; all threads) as in the character studio;
default CPU with 2 threads. `SUNTURN_RENDER_QUALITY` multiplies every sample count. Paths are `pathlib`; the
only temp folder is `tempfile.gettempdir()` (`SUNTURN_CHARACTER_SCRATCH`, `SUNTURN_TRIPO_TOOLS` override it,
as in the studio); `SUNTURN_KIT_RIG` overrides the rig JSON. On the owner's PC:
```
cd pipeline\_explore\lale_surreal
set SUNTURN_RENDER_DEVICE=GPU
python -m kit.mannequin --out ..\..\..\previews\character\surreal\_kit_check_final --quality final
```
Not run on Windows here (no Windows machine): the GPU path is written to the API, not proven.

## Stability

The scene code (street, atelier, lights, camera, materials) is **copied** from `pipeline/character/stage.py`
(2026-11-28) so that the kit does not change when the studio does. Only `baseline.py` imports the studio
(`character.stage`, `character.pose`) to load and pose the realistic model.
