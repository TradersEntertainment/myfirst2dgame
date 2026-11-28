# PC round 11: Lale's core motion dump on her skinned FBX in the real engine

Brief: `docs/handoff/briefs/lale_motion_pc_round.md`. Files: `pipeline/_explore/lale/motion/lale_draft_rigged.fbx`,
`lale_motion_test_01.engine.json`. PC: UE 5.8.4, RTX 3090.

**Sahip için:** Lale'nin çekirdekte hesaplanan koşusu, zıplaması, inişi ve vuruşu gerçek motorda, derili
modelinde oynadı. Kemikler doğru yerde, deri patlamıyor, palto bacakların üstünde açılıyor; ayna (X = −1)
sorunsuz. Kayıt: `lale_motion_engine.mp4`.

## Result

- **The core's 111-joint pose plays unchanged on the engine's skinned mesh:**
  - every dump bone maps by name (none missing);
  - the reference pose sits where the brief says, with no import rotation;
  - no exploded or stray vertices in any captured frame;
  - writing the pose costs **about 10 µs per frame** for all 112 bones.
- **The motion reads as the Blender strips do.** Run: the coat opens round the leading thigh and parts at the
  vent; the braid loop hangs back over the scarf; the pole is low behind. Jump: knees drawn, the bell open.
  Landing: feet first, then the hem, then the deep compression. Strike: wind-up, the long contact line, the
  held hit-stop.
- **Mirroring with relative scale X = −1 renders correctly**: normals, winding and shadows are fine.
- **Seen:**
  - a pop of the pole shortly after the walk starts;
  - the strike's wind-up arrives within 2–3 frames;
  - the coat panels fly almost horizontal at the jump's peak (frame 270);
  - the draft coat material imports near-black and glossy, which hides folds.

## 1. Import

- **How:** a headless `AssetImportTask` (Interchange, the project's default stack) into the git-ignored
  `/Game/Sunturn/Gen/Exp/LaleMotion/`, in 25 s. The script's report is `import_report.txt`.
- **Created:** `lale_draft_rigged` (SkeletalMesh), `_Skeleton`, `_PhysicsAsset`, 9 material instances and 2
  textures.
- **Bones: 112, not 111.** Interchange adds the FBX armature node as a bone, **`lale_rig`**, the parent of
  `root`, with **scale 100** (the FBX is in metres). Every other name is exactly the dump's `bones` (all
  lowercase).
- **Size:** bounds origin z 87.5 cm, extent z 90 cm (the pole and coat included). Run with
  `-SunturnSkelScale=1`.
- **Material slots:** `astro_chain, astro_brass, bag_canvas, bag_leather, tripo_material_…, lale_hair,
  lale_wick, lale_trouser_repair, pole_iron, pole_ash, pole_brass`. The two `bag_*` slots are hidden at run
  time (`ShowMaterialSection`).
- **Import warning** (one, Turkish locale):
  `LogInterchangeEngine: Warning: [lale_draft_rigged.fbx: '', Unknown] BindPose matris oluşturma, FbxCluster ve FbxPose'dan 2 farklı matris aldı.`
  ("BindPose matrix creation got 2 different matrices from FbxCluster and FbxPose"). The skin shows no
  visible offset from it.
- **Reference pose, component space, from the mesh's own reference** (`skeltest_log.txt`):

| bone | brief | engine |
|---|---|---|
| `head` | (1, 0, 147) | (0.97, −0.32, 146.87) |
| `hand_l` | (+52, −2, 100) | (51.02, −1.67, 99.74) |
| `hand_r` | (−52, −1, 99) | (−51.64, −1.04, 98.99) |
| `foot_l` | (+8, −5, 13) | (8.11, −4.86, 12.65) |

So her front is UE +Y and her left UE +X: **no import rotation G** is needed.

## 2. What I built (experiment only: `Shell/SunturnSkelTest.*` and a small hook in the director)

**`-SunturnSkelTest=dump -SunturnSkelDump=<full path>`** reads the JSON with the core's reader
(`st::json`). It checks for 7 × 111 numbers per frame (479 frames at 60 Hz) and maps the names once
(`FindBoneIndex`).

**Each frame:**
1. Compose the core's component-space chain: `pos_b = pos_p + q_p·t_b`, `q_b = q_p·q_local`.
2. Bone b in component space = (`pos_b`, `q_b · Rb`, the reference scale). `Rb` is the bone's
   component-space rotation in the reference pose.
3. Write `BoneSpaceTransforms[b] = Comp_b.GetRelativeTransform(Comp_parent)` against the **mesh's own parent**.
4. `MarkRefreshTransformDirty()`.

**Why step 3 is against the mesh's parent:** the brief's per-bone formula assumes `root`'s parent is the
component, but here it is the scale-100 `lale_rig`. This is the brief's "equivalent check" form, and it
absorbs that extra bone (kept at its reference). It needs no import rotation, because none was found.

**Root motion:**
- The component sits at `(−300, 200, 0)` cm + `actor` of the frame: the probe offset, 2 m nearer the camera
  than round 7, in front of the gallery's path.
- Rotation = `actor_rotation` (yaw −90); SkelTest's own yaw 90 is not applied.
- She travels across the scene and the camera follows her.

**Cameras (the probe's camera is replaced while the experiment runs):**
- **Close:** 6.2 m in front of her at mid-height. It rises with the jump. Vertical FOV 24.7° and f/8, so
  she is about 660 px tall.
- **Game:** the probe's own framing (16 m, 2.6 m high, FOV 24.7°), following her along x.

**`-SunturnSkelBurst=stills|flip`** holds each listed frame for 45 ticks, so the temporal upscaler settles,
then captures it through the replay's capture path (`skel_<what>_<frame>.png`). The game quits at the end.
Without it, the motion loops in real time (frame i at t = i/60, the last held 0.5 s).

**A test fill light, 150 cd** (`-SunturnSkelFill=`, 0 = none). It sits on the camera side, 4.5 m from her, no
shadows. The probe's sun is always behind the play plane (`SunturnProbeSky.cpp:170`, z = +0.42), so a side
view of her is backlit at every hour.
- **Run 1** (default probe scene, noon): she passed behind a foreground column in frames 180 and 185, and
  she was a silhouette.
- **Run 2** (the gallery at 16:00): still a silhouette.
- **Final run** (gallery, noon, fill): the light shows as a bright pool on the grass in the wide stills.

**Scene:** `-SunturnProbeFile=probe_gallery -SunturnHour=12 -SunturnNoHud`.

**Build:** 0 errors, 0 warnings, after each change.

## 3. Captures

The close-ups are 100 % crops (800×820) of 1920×1080 frames; the wide stills are full frames.

| # | files | what I see |
|---|---|---|
| 1 run, frames 180–220 every 5th | `run_180…220.jpg`, `sheet_run.jpg` | **No stray or exploded vertices.** The coat opens at the front round the leading thigh, and the back tails part at the vent (185, 190, 205). The braid loop hangs back over the red scarf. The pole is in the right hand, the brass (flame) end low behind. Feet: the contact frames put the boot on its shadow (195, 215); the flight frames are clear of the ground. The poses match `lale_strip_run.png` frame for frame. |
| 2 jump apex, 258 and 270 | `jump_258.jpg`, `jump_270.jpg` | 258: knees drawn, the coat bell open, the braid lifted, nothing through the legs. **270: the coat's panels fly almost horizontal, like wings**, which is stronger than the strips suggest. |
| 3 landing, 275–285 every frame | `land_275…285.jpg`, `sheet_jump_land.jpg` | Feet down first (275–276); the hem comes down over 276–279; deep compression 280–285 with the head dipping late. No coat panel visibly inside a thigh. The back panel bunches behind the calves in the crouch. |
| 4 strike, 377–385 every frame | `strike_377…385.jpg`, `sheet_strike.jpg` | 377: the run stance. 378–380: wind-up, the pole raised behind her head (it passes beside the head, not through it). 381–384: the long contact line, both hands on the shaft, **the hit-stop holds exactly**. 385 still looks like the hold. |
| wide, one of each | `wide_run_200.jpg`, `wide_jump_264.jpg`, `wide_land_280.jpg`, `wide_strike_382.jpg`, `sheet_wide.jpg` | The game camera: every pose reads at game size. The jump clears about a metre. The fill light's pool is visible on the grass. |
| 5 the whole 8 s | `lale_motion_engine.mp4` (1280×720, 18 s = two loops), `recording_clip_changes.jpg`, `sheet_flip_every10.jpg` (every 10th frame) | See section 4. |
| 6 mirror, frame 200 at relative scale **X = −1** | `mirror_200.jpg`, `mirror_ref_200.jpg`, `sheet_mirror.jpg` | **It renders correctly:** shading and normals right, nothing inside-out, the ground shadow present. You see her other side (the astrolabe disc now behind her), still facing the direction of travel. **The mirror is free in 5.8.4**; no mirrored skeleton asset is needed. |

## 4. The recording and the clip changes

- **How it was recorded:**
  - **ffmpeg's `gdigrab` (GDI) cannot read the D3D12 game window:** it delivered one stale frame for 18 s.
  - **`ddagrab` (Desktop Duplication) works**: about 56 fps of real time.
  - The ffmpeg used is `imageio-ffmpeg` 9.0.2, installed into the project-local `.render-venv`; nothing
    system-wide.
- **Privacy:** Desktop Duplication grabs the whole screen. The raw file was **cropped to the game window**
  (1920×1080 at 0,0) and scaled to 1280×720. Its edges hold only scene pixels (checked). The full-screen
  file was deleted.
- **What it shows** (the strips: one row per clip change, the distinct frames around it, about 38 per
  second):
  - **walk (t 0.80):** the body is continuous, but **the pole pops**. Shortly after the walk starts it
    flicks from the vertical idle hold to a low diagonal and back to vertical (also in the flip book: frames
    50 → 60 → 70). The flick lasts only a frame or two, so it reads as a pop of the prop.
  - **run (2.30), jump (3.91), run (4.94):** no visible pop.
  - **stop (5.98) → strike (6.28):** the wind-up arrives within 2–3 frames (377 → 379). At 60 fps it
    reads as a snap; whether it is intended is the animator's call.
  - **idle (6.56):** the pole swings from the contact line back to vertical within about 0.17 s; no pop.
  - **"Jelly" after the stop:** nothing visible at this size. The coat and braid settle without a
    noticeable wobble.
- The log's clip-change times lead the video by about 0.3 s (ffmpeg's first frame came after I noted the
  start time); the strips use the video's own times.

## 5. Cost

`skeltest dump: 112 bones written, 9.7 us per frame` (average over 9,912 frames; single frames 6.4–11.1 µs).
That covers the whole write: the chain, the relative transforms and `MarkRefreshTransformDirty`. The engine's
skinning is not included.

## 6. Engine facts for the Linux gate (UE 5.8.4)

- `ENGINE_API void USkinnedMeshComponent::ShowMaterialSection(int32 MaterialID, int32 SectionIndex, bool bShow, int32 LODIndex)`,
  `Engine/Classes/Components/SkinnedMeshComponent.h:2181`; `ShowAllMaterialSections(int32 LODIndex)` `:2185`.
  - The implementation (`SkinnedMeshComponent.cpp:4035-4068`) hides by **material index** (`MaterialID`).
    `SectionIndex` is only used to route through the LOD's `LODMaterialMap` when one exists.
  - It works on a `UPoseableMeshComponent`.
- **A component created with `NewObject<…>(OwnerActor)` is added to the owner's owned components** in
  `UActorComponent::PostInitProperties` (`Engine/Private/Components/ActorComponent.cpp:597-601`), so the
  actor keeps it alive. The fill light relies on this.
- **Interchange FBX:** the armature node becomes an extra root bone (`lale_rig`), carrying the unit scale
  (100 for a metre FBX). Drivers must take local transforms against the mesh's own parents.
  - `FTransform`: component = `Local * ParentComp`, and local = `Comp.GetRelativeTransform(ParentComp)`.
    Both handle that scale.
- **Negative relative scale (X = −1) on a skinned or poseable mesh renders correctly** in 5.8.4 (winding,
  normals, shadows).
- **Screen recording of a D3D12 window:** `gdigrab` fails (stale frame); `ddagrab` (Desktop Duplication)
  works.
- **APIs already VERIFIED and reused:** `BoneSpaceTransforms`, `MarkRefreshTransformDirty`,
  `GetRefBonePose`, `GetParentIndex`, `FindBoneIndex`, `GetMaterialSlotNames`, `GetMaterialIndex`, and the
  scenery's point-light recipe.

## 7. Changes

- **`Shell/SunturnSkelTest.h/.cpp`:**
  - the dump mode, the burst and the follow cameras;
  - the fill light;
  - `Update` gained the capture arguments, and `OverrideCamera` is new.
- **`Shell/SunturnDirector.h/.cpp`:** the experiment's burst uses `RequestReplayCapture` /
  `UpdateReplayCapture`, plus a quit when the burst ends and the camera override. All of it runs only with
  `-SunturnSkelTest`.
- No core change.
- The project-local `.render-venv` gained `imageio-ffmpeg` (not committed).
