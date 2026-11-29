# Feel lab round Body (the heroine's body in the game): PC report, 2026-11-29

**Sahip için (Türkçe):**
1. Kadın kahraman artık oyunda kendi bedeniyle duruyor: dik, sağa bakıyor, ayakları taşın üstünde; ilk vuruşta direği lambaya uzatan uzun eğilişi Blender'daki referansla aynı.
2. İçeri alma ekransız ve temiz; derlemede tek bir isim çakışması çıktı, bir kelimelik düzeltmeyle geçti.
3. **Zip hazır:** `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_ad245f0.zip` (365 MB). Başka bir klasöre aç, `Sunturn.exe`'ye çift tıkla. Yalnızca senin bakman için; eski zip'lerin hepsi artık `GONDERME_…` adını taşıyor.

**This push: items 1 and 2 of the director's list (the import and the axes).** The rest follows in later pushes.
HEAD before this push was `51fd4cd`. Every start used the silent path (hidden, off-screen, `-nosound`); the
watchdog never fired. No Python or Blender process of the other helper was running before any GPU start.

## 1. The headless import: the FBX route made the SkeletalMesh

`run_blocking()`, hidden, under the watchdog (clean): exit 0, 21 s. The body's lines, in order:

```
body body_r3_e: routes fbx (body_r3_e.fbx), glb (body_r3_e.glb) (tried in this order)
body body_r3_e (bodies/body_r3_e): strategy fbx (new)
body body_r3_e: route fbx made a SkeletalMesh with 104 bones (/Game/Sunturn/Gen/Body/body_r3_e/body_r3_e.body_r3_e); skeleton /Game/Sunturn/Gen/Body/body_r3_e/body_r3_e_Skeleton.body_r3_e_Skeleton; 2 textures (Color_01a22802-5c9c-7981-b2be-b3e75176d6b1, NormalGL_01a22802-5c9c-7981-b2be-b3e75176d6b1), 1 materials (tripo_material_01a22802-5c9c-7981-b2be-b3e75176d6b1); colour yes, normal yes, ORM no (roughness and metal: the importer's defaults)
body body_r3_e: bone count AnimPoseExtensions.get_bone_names(get_reference_pose(skeleton))
body body_r3_e: in the folder: MaterialInstanceConstant x1, PhysicsAsset x1, SkeletalMesh x1, Skeleton x1, Texture2D x2
kit textures body_r3_e: NormalGL_01a22802-5c9c-7981-b2be-b3e75176d6b1 (compression TC_NORMALMAP, srgb False, flip_green False; wanted TC_NORMALMAP, srgb False, flip_green True)
body body_r3_e (bodies/body_r3_e): imported as /Game/Sunturn/Gen/Body/body_r3_e/body_r3_e.body_r3_e by route fbx
manifest written: ...gen_manifest.json (158 meshes, 239 sounds, 3 of 8 enhancements built, 0 errors, skeletal body_r3_e)
Sunturn setup finished: 158 meshes, 239 sounds, 0 errors, 1 skeletal (body_r3_e) (4 s)
SunturnSetup: blocking run done, 1 imported, 0 failed
```

- **Route: fbx** (the glb route was not needed). **The engine's bone count: 104** = the file's 103 plus the armature's
  own bone `rig` (the brief's table said 80 + 1; the file in this pull has 103: the game logs `skirt yes, braid bones 2`).
- **ORM no**, as expected for the FBX route: her roughness and metal are the importer's defaults.
- **Her NormalGL_ picture has `flip_green False`** (the kit's rule wants True). Whether that shows is section 6
  question 5 (next push).
- The material instance's parent path is not printed by the setup; I will give it in the next push if I can read it
  without the editor.

**Build:** first attempt **failed**, one error (unity build):
`Engine\Source\Runtime\Core\Public\Templates\Atomic.h(295,21): error C4459: declaration of 'Map' hides global declaration`,
with the note `Shell\SunturnBody.cpp(39,11): see declaration of 'anonymous-namespace'::Map'`. **Fix (separate commit):**
the file-scope `FBodyMap Map;` in `SunturnBody.cpp` renamed `BodyMap`, every use with it (a pure rename, no number or
rule changed). Second build: **Succeeded, 0 errors, 0 warnings**, 24 s.

## 2. The axes: right, no yaw needed

Both replays of the showpiece: **RESULT OK**, 29 marks, 128/128, digest `8425b391d40eb753`.

The game's lines (both starts; the rest start adds the `-SunturnBodyRest` note):
```
feel lab: body.json names r3_e (asset body_r3_e, rest file .../Data/body/rest_r3_e.json: 33405 bytes)
feel lab: body: the lab wears r3_e (body_r3_e, 103 bones, skirt yes, braid bones 2); her measures in the lab
body: body_r3_e, mesh /Game/Sunturn/Gen/Body/body_r3_e/body_r3_e.body_r3_e, 104 bones (rig, root, pelvis, spine_01, spine_02, spine_03 ...), yaw 0 (-SunturnBodyYaw)
body: mesh 104 bones, the lab names 103, 103 found; lab bones not in the mesh: none; mesh bones the lab does not name: rig (follows its parent; reference location X=0.000 Y=0.000 Z=0.000 scale X=100.000 Y=100.000 Z=100.000)
```
(The rest file is 33405 bytes, not the brief's 21615: the newer export.)

**The reference pose: every bone within 0.1 cm of the table.**

| bone | expected | engine |
|---|---|---|
| pelvis | 2.3, -0.3, 87.2 | 2.270, -0.324, 87.215 |
| head | 3.6, -0.3, 148.8 | 3.566, -0.324, 148.816 |
| thigh_l | 2.3, -11.3, 85.9 | 2.270, -11.348, 85.918 |
| thigh_r | 2.3, 10.1, 85.9 | 2.270, 10.051, 85.918 |
| hand_r | -2.2, 37.8, 96.8 | -2.238, 37.787, 96.768 |
| foot_l | -1.0, -25.0, 15.2 | -0.973, -24.965, 15.238 |

**The rest still** (`body_rest.jpg`, `body_rest_vs.jpg`, engine left):
- She **stands upright**, head up, **facing +X** (screen right): we see her side, the face and the coat's buttoned
  front toward the right, the hair's bun behind.
- The A-pose of the unposed mesh: arms hanging slightly out, the pole beside her. The same figure as `pcref_rest.jpg`.
- **Her soles stand on the lane's slabs**, at the stone's top or just under its edge; not floating.

**The posed still** (`body_128.jpg`, `body_128_vs.jpg`: engine | `pcref_128` | `pcref_126`):
- **The reference's long bow:** body leaning forward, **the right hand forward and high on the pole at the lamp**,
  the left arm thrown back, the trailing leg long behind, the coat flying back.
- **The pole's head is at the lamp,** the flame and its sparks there.
- One difference: the reference's pole is drawn bent; the engine's is straight (the game's own pole).

**No `-SunturnBodyYaw` start was needed.**

## The owner's zip (made first, at the director's request)

**`C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_ad245f0.zip`, 365.0 MB (382,784,329 bytes), build `0.1.0+ad245f0`.
For the owner's eyes only.** The staged folder is 488 MB.

- **Before the cook:**
  - `git status` showed no tracked change.
  - `Gen/Meshes` (349 files) and the 11 `mus_*.uasset` went out to `.render-scratch/Body_out/` and came back; the
    counts match (349, 11).
  - `Gen/Backdrops`, `Gen/Kit` and the new `Gen/Body` (6 files) stayed in.
- **The pack:** `Paketle.bat arkadas`: **BASARILI**, BuildCookRun 141.34 s.
- **One warning from the pack, which I judge a false alarm:**
  - **The warning:** `UYARI: bazi dosyalar pisirilmemis olabilir` (some files may not be cooked).
  - **What the check says:** `SunturnCookCheck.txt` reads `408 string-loaded paths ..., 408 missing from
    Saved\Cooked\Windows`. That is every path, including ones the container plainly holds.
  - **Why it is wrong:** `Saved\Cooked\Windows\Sunturn\Content` holds only shader archives (no loose `.uasset`
    files), so the check found nothing to compare against.
  - **The container listing below** shows that the paths it named are inside: the ambience, the sound effects,
    `BasicShapes` and the body. Only `mus_` and `Gen/Meshes` are absent, and that is by design.
  - I did not change the checker; the director may want to look at it.
- **Proof table** (`UnrealPak -List` over `Sunturn-Windows.utoc`, `.pak` and `global.utoc`):

  | string | count |
  |---|---:|
  | `mus_` | 0 |
  | `Characters/` | 0 |
  | `Mannequin` | 0 |
  | `T_UE_Logo` | 0 |
  | `Gen/Exp` | 0 |
  | `Gen/Meshes` | 0 |
  | `Plugins/NNE` | 0 |
  | onnxruntime / DirectML files | 0 |
  | `Gen/Backdrops/bkd_gurup_` | 24 |
  | `Gen/Backdrops/bkd_serit_` | 152 |
  | `Gen/Kit/pk_` | 536 |
  | **`Gen/Body/`** | **8** (her mesh, skeleton, physics asset, material, and colour and normal textures, with their two `.ubulk` files) |
  | `M_Sunturn_Card` | 1 |
  | the Interchange glTF parents `MI_Default_*` | 6 |
  | `Gen/Audio/amb_` / `Gen/Audio/sfx_` | 46 / 178 |
  | `BasicShapes` | 11 |

- **Renamed:** `Gundondu_0.1.0_38dff7e.zip` → `GONDERME_Gundondu_0.1.0_38dff7e.zip`. The only zip without
  `GONDERME_` is the new one.
- **Not done:** the packaged exe's smoke test needs the screen.

## Measured since part 1

**The four replays: all RESULT OK.**

| replay | events | digest | marks | first `bones written` line (us per frame) |
|---|---|---|---|---|
| A | 137/137 | `687493cdf1204f21` | 17 | 31.8 |
| B | 95/95 | `e8476e68a6db4556` | 19 | 32.0 |
| goal | 50/50 | `34c1bfed92fb8254` | 8 | 27.6 |
| showpiece (both starts) | 128/128 | `8425b391d40eb753` | 29 | 30.4 |

Each `bones written` figure covers 104 bones, averaged over 600 frames. Later lines in the runs read 13 to 35 us.

## Part 3: the rest of the round

All starts were silent; the watchdog never fired. All full log lines are in `body_lines.txt`.

### The material

- **Her one material instance:** `tripo_material_01a22802-...`.
  - Its parent is **`/InterchangeAssets/Materials/FBXLegacyPhongSurfaceMaterial`**: the FBX route's legacy Phong
    surface, not the glTF `MI_Default_*`. I read this from the asset file's strings; no editor was opened.
  - It is cooked: the container listing has
    `Engine/Plugins/Interchange/Assets/Content/Materials/FBXLegacyPhongSurfaceMaterial.uasset`.
- **Colour yes, normal yes, ORM no.**
- **What it looks like:**
  - The coat reads as matt green cloth, the boots as dark leather.
  - **The shoulder plate (brass) reads as dull grey-green, not as metal.** It has no warm highlight under the lamp
    (`body_rest_vs.jpg`, `nm_crop` below). This is the expected weakness of no ORM.

### The frame rate: median 101.9 (three starts), beside round Kit2's 104.7

| start | fps |
|---|---:|
| `Body_start_1` | 107.9 |
| `Body_start_2` | 101.9 |
| `Body_start_3` | **41.5** |
| `Body_start_4` (extra, for information) | 103.7 |

- **Start 3 is an outlier.** Right after it, `nvidia-smi` showed the GPU at 33 % with the game closed: the owner's
  own desktop (browsers, the NeoWall live wallpaper).
- **My reading (unverified):** start 3 shared the GPU with his work. Start 4, with nothing changed, read 103.7.
- **The body's cost is small:** 104 bones written at **13-35 us per frame** (the first line of each start reads
  about 30 us; round 11 saw about 10 us).
- Each start's `feel lab: body` lines are the same as section 3's, plus `kit: 134 of 134 ...` and
  `kit: 25 moving pieces ...`.

### The fallback: works

- **The test:** in `gen_manifest.json` the key `"body_r3_e"` inside `"skeletal"` was renamed to `"body_r3_e_off"`;
  one start.
- **The log:** `feel lab: body: body_r3_e is not imported (gen_manifest.json "skeletal" does not list it): the
  capsule figure, pass O's measures`. There is **no** `body: body_r3_e, mesh ...` line.
- **The still** (`Body_fallback.jpg`): the pale capsule figure, with its red scarf and the pole carried across.
- **Afterwards:** the key was put back by restoring the backup. The file's sha256 is the same before and after
  (`6566e4c3ee3d8306...`). The file is not tracked by git, so `git diff` cannot show it.

### The stills at the marks

`body_<mark>.jpg` puts the engine crop (left) beside the draft. The full frames are `body_engine_<mark>.jpg`.

**A trap I avoided:** the screenshot folder still held same-named `replay_07_s2_bar.png` and
`replay_13_s3_answer_12.png` from round O (capsules, pale shapes). This run's marks are `replay_11_s2_bar` and
`replay_18_s3_answer_12`, and I used only those.

1. **Does she read against the dusk?**

   | still | her coat's patch | beside it |
   |---|---:|---:|
   | `Body_start_1.jpg` | **21.7** (columns 946-972, rows 610-700) | the lit lane under the lamp nearest her: **69.6** (columns 1000-1080, rows 750-762) |
   | `s3_answer_12` | **31.6** (columns 1062-1095, rows 505-585) | the lit plaster wall right of her: **38.6**; the dark stair under her: **15.2** (there is no lane beside her there) |

   All values are the mean of R, G and B, 0-255.
   - **On the street at the start, her coat is a third of the lane's brightness.** She reads as a dark-green
     silhouette against the lit door and stone, with her face, hands and hair picking up the lamp.
   - On the stair she is close to the wall's brightness.
   - **My view:** at the start she would gain from a fill light of her own, as in round 11. That is the director's
     call.
2. **Coat and hair** (`s2_vault_bow`, `s3_landing_10`):
   - **The coat folds with her legs.** There are no long spikes or stretched sheets, and no legs showing through.
   - **One dark slit** shows in the coat's skirt at the vault and the contact (left of the hip). The same slit is in
     Blender's `pcref_128.jpg`, so it belongs to the mesh, not to the engine.
   - **The ponytail and bun ride the head** in every still.
   - **No capsule piece is drawn anywhere** while she is worn.
3. **Her hands at the pole:**
   - **`s1_contact_2`:** the right hand holds the pole's head at the lamp (it reads as gripping it). The left arm is
     thrown back and open.
   - **`s2_bar`:** she is crouched high at the pole's head, with the flame by her head and the right hand at the head
     of the pole. **The shaft below her is too dark to see at this frame**, so I cannot say whether the hand is
     within a hand's width of it. In the draft the shaft is lit and runs through her hands.
   - **`s3_answer_12`:** the right hand is on the shaft, and the pole runs from it to the struck post; the left arm
     is raised high. This matches the draft.
4. **Torn, flipped, popping:**
   - No limb bent backwards and no hand inside out, in any still.
   - **`s3_landing_10` differs from its draft in shape.** The engine shows a **deep crouch on one knee**, both hands
     forward. The draft shows a **long standing lunge**.
   - There is also a pale puff (the landing's dust) at her knee.
   - Whether `hand_r` leads or trails along the run cannot be judged from one held still: the mark holds the
     picture still. It needs the screen or a burst.
5. **The normal map** (`flip_green False`):
   - Seen 4× in `s1_contact_2` and in `s3_answer_12`, the coat's upper faces (arm, shoulder, back) are lit from
     above and from the lamp's side. **Nothing looks lit from below.**
   - **But the folds and seams are only a few pixels at the game's size,** so I cannot tell the normal map's own
     direction from them.
   - **I did not run the flip test**, since the brief asks for it only if she looks lit from below.

## Not done

- **The screen items** (the packaged exe's smoke test, live play) wait for ten idle minutes or the owner's words.
- **Commits from me in this round:** the rename fix `cb89631` and this report's three pushes.
- **Left untracked:** the FBX import wrote its embedded pictures to `Sunturn/SourceAssets/bodies/body_r3_e.fbm/`. I did not commit or delete them; the director may want `*.fbm/` ignored.
- **Nothing is running.**
