# Feel lab round Kit (the generated pieces stand in the game): PC report, 2026-11-29

**Sahip için (Türkçe):**
1. **Bu turda yeni zip yok.** Taş duvar oyunda bozuk görünüyor: yolun altındaki duvar neredeyse siyah, üstünde tek tük taşlar var. Önceki kartlardan daha kötü. Senin zip'in hâlâ `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_978e0bf.zip`.
2. İçeri alma (bu sefer ekranı hiç açmadan), derleme ve dört kayıt temiz.
3. Demirler iyi: direkler dik ve koyu demir, fenerlerin içinde alev görünüyor, beyaz kutular yok, yolun üstü eski taş plakalar gibi. Kıvılcımlar artık çizgi gibi.

**Changed in this round:** nothing committed except this report and its stills. No configuration, facts, data or code
file. `gen_manifest.json` was edited for the fallback test and restored byte for byte from a backup; it is not tracked
in git. HEAD is `47c7a77` (with the kit's `2e79d93` and the body's `348c760`).
- Every start used the silent path (hidden, off-screen, `-nosound`); the watchdog never fired.
- Before each start I checked that no Python or Blender render of the other helper was running; none was.

## The import, headless (the new `run_blocking()`): it works

`UnrealEditor-Cmd.exe Sunturn.uproject -run=pythonscript -script="import sunturn_setup; sunturn_setup.run_blocking()" -unattended -nosplash -nosound`,
hidden, under the watchdog (which stayed clean), exit 0, **53 s** in all.

- **The log's last two lines:**
  - `Sunturn setup finished: 157 meshes, 239 sounds, 0 errors (39 s)`
  - **`SunturnSetup: blocking run done, 50 imported, 0 failed`**
- **Also in the log:** `blocking run: no editor tick; every phase runs in this call (asynchronous imports skipped)`
  and `found 157 meshes and 239 sounds ...; 50 to import`.
- **Counts:** 50 `kit piece` lines, 50 `kit textures` lines, and 50 `imported as /Game/Sunturn/Gen/Kit/pk_<id>/...`
  lines.
- **The four named pieces** (full lines in `import_lines.txt`):

  | piece | textures | slots | bounds (cm) |
  |---|---|---|---|
  | `pk_post_full_a` | **6** | `['opaque_iron', 'opaque_bracket']` | -37.5..47.7 × -37.9..37.9 × 0..260 |
  | `pk_lantern_a` | **3** | `opaque_iron` | |
  | `pk_bell` | 3 | `opaque_bronze` | |
  | `pk_wall_garden_my` | 3 | `opaque_stone` | |

- **The parent material:** `/InterchangeAssets/gltf/MaterialInstances/MI_Default_Opaque.MI_Default_Opaque`. Every
  piece is reported `lit (base colour, normal, metallic-roughness)`.
- **The data textures, as read:** every `NormalGL_*` is `compression TC_NORMALMAP, srgb False, flip_green True`
  (as wanted). Every `ORM_*` is `compression TC_DEFAULT, srgb False` (wanted `TC_MASKS`; `TC_DEFAULT` is acceptable
  per the brief).

## Build

**Succeeded, 0 errors, 0 warnings**, 31 s. **`st_lab_body.cpp` compiled under MSVC with no diagnostic.** No fix.

## The three starts

- **The `feel lab:` lines,** in every start:
  - `kit: 134 of 134 pieces drawn as meshes; the ground complete (its cards hidden)`;
  - `kit: 25 moving pieces drawn as meshes by the lab`;
  - `42 backdrop cards behind the strip, 0 skipped (goal end hour 20.60)`.
  - No warning.
- **Frame rate:** **106.6, 94.7, 101.5; median 101.5** against round O's 118.1. That is about 14 % lower.

## Section 3: the axes are right

From `Kit_start_1.jpg` and `Kit_post1_axes_crop.jpg`:
- **Post 1 stands upright**, its foot on the lane's stone (neither floating nor sunk), with the lantern and finial
  on top.
- The lantern is a dark iron frame with the flame inside.
- Every other post and every bollard stands upright too.
- I did not see the bracket arm clearly at this size. The post is not edge-on or reversed.

**The normal maps** (`Kit_normals_crop.jpg`, the lane under post 1's lamp and the wall below it):
- The lane's slabs are lit on their upper faces, the right way up. **No flip was needed.**

## The ground: DEFECT, worse than the stand-ins

- **What the engine shows:** the wall under the lane from x 52.4 eastward is **a flat, nearly black face with
  separate, well-lit stones scattered over it.** It does not read as a continuous rubble wall.
- **What the drafts show:** both drafts (`previews/feel_lab/kit/frame_<x>_ground.jpg` and `kit_engine/frame_<x>.png`)
  show a dense, continuous rubble wall at every x.
- **Where:** every still and every x (54, 60, 72, 79), in `kit_<x>.jpg` (engine left, then the two drafts).
- **The numbers:** the wall patch's mean luminance is 30.3 against round O's cards' 13.5. That is higher only
  because the scattered stones are bright; the face between them is near black.
- **My reading (unverified):** the rubble's mortar and the deep faces receive almost no light. The old stone cards
  carried their own light (emissive). The kit's pieces are lit-only and have no emissive, so only the stones that
  stick out catch the lamps and the moon key. It could also be the mesh itself: the stones as separate pieces over a
  dark backing.
- **As the director said: NO ZIP this round.** Round O's zip `Gundondu_0.1.0_978e0bf.zip` stays the owner's.

## The four replays (silent)

A 137/137 `687493cdf1204f21`, B 95/95 `e8476e68a6db4556`, goal 50/50 `34c1bfed92fb8254`, showpiece 128/128
`8425b391d40eb753`. **All RESULT OK.**

## Section 5: the answers

1. **The lit lamps:** the flame shows inside the lantern's dark iron frame. **There is no white box anywhere.** The
   drafts agree.
2. **The lamps light the iron and stones:** beside a lit lamp the shaft and the lane's slabs are warmer and brighter
   than beside an unlit one (`kit_60`, `kit_54`).
3. **The ground:**
   - **The lane's top reads as worn pale slabs.** Good, and the drafts agree.
   - **The wall** is the defect above. Joins at x 62.1, 71.8, 81.5 and 91.2 cannot be judged, because the wall face
     itself is black between the stones.
4. **The strike points in the dark stretch** (`kit_b3_take_younger`, `kit_b4_iron`, `kit_60`): the posts' bars and
   crowns and the bollards' tops can be found by eye, as dark iron with the small pale patches. They are harder to
   read against the dark stair than the old pale shapes were.
5. **Sparks** (`kit_s2_bar`): **short radial streaks** round the burst. Round O had dots, so the streaks work.
6. **The bell:** not judged; I did not find it clearly in my crops.
7. **The joins:** x 52.4 at `sec14_buffer` shows a sharp change from the old card's stone (left) to the kit's dark
   wall (right). **x 93: not seen;** no replay still shows x 90-96.

## Section 6: the fallback works

- **The test:** the key `"pk_post_full_c"` renamed to `"pk_post_full_c_off"` in `gen_manifest.json`, then one start.
- **The log:** `kit: 133 of 134 pieces drawn as meshes; the ground complete (its cards hidden)`,
  `kit: not imported, drawn as the pale shapes: pk_post_full_c`, and `kit: 24 moving pieces drawn as meshes by the lab`.
- **The still** (`Kit_fallback.jpg`): post 1 is the pale shaft, cross-bar and arm. Everything else is as before.
- **Afterwards:** the key was put back by restoring the backup; the file hash matches. The file is not tracked by
  git, so `git diff` could not be used.

## Zip and screen items

- **Zip:** none (the ground defect).
- **Screen items:** not done; the owner was at the PC.

Nothing is running.
