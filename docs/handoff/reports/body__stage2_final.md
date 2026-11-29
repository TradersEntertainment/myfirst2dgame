# The heroine's body, stage 2 — she stands in the game as one posed skeletal mesh (final report)

**Sahibine (Türkçe):**
1. Seçtiğiniz Lale (r3_e) artık oyunun bir varlığı: iskeletiyle birlikte motora iki yoldan (FBX önce, glTF sonra)
   girecek; laboratuvar her adımda onun duruşunu hesaplayıp oyuna veriyor, oyun kapsül kuklanın yerine onu çiziyor.
   Sırık, alevi ve kurdele olduğu gibi kaldı; hiçbir kural, vuruş noktası ve dört kaydın hiçbiri değişmedi.
2. Bedeni motora girmezse, ya da girip de oynatılamazsa, oyun eskisi gibi kapsül kuklayı çizer (testle kanıtlandı). Paltonun etekleri ve at kuyruğu
   için henüz kemik yok (animatör öğretiyor); geldiğinde yeniden dışa aktarılınca kod değişmeden çalışır.
3. Hiçbiri motorda çalışmadı: PC turu (`feel_lab_pc_roundBody.md`) önce iki fotoğrafla yönleri kanıtlayacak (dik mi,
   sağa mı bakıyor, ayakları taşta mı), zip ancak o doğru görünürse hazırlanacak.

From the body stage-2 engineer, 2026-11-29. Brief `docs/handoff/briefs/body_stage2_in_engine.md`. Progress log
`body__stage2_PROGRESS.md` (every step, every command). PC brief `docs/handoff/briefs/feel_lab_pc_roundBody.md`.

## What the shell does now (ten lines)
1. At load, the probe reads `Data/body.json` (the figure: `r3_e`, asset `body_r3_e`, rest file `body/rest_r3_e.json`) and the rest file's text.
2. After the manifest, it asks the asset library for the `"skeletal"` mesh `body_r3_e` (LoadObject<USkeletalMesh>, kept by a UPROPERTY map).
3. `stdemo::lab_wear_body` decides: data file read, rest file parsed, mesh loaded -> `FeelLab::set_body` (her measures; her pose every step); else no body, pass O's measures.
4. Every lab step (a hit-stop included) the lab solves her bones, steps her coat's springs and her braid (none on r3_e yet).
5. `DrawFeelLab` fills the world view first; with her body shown it draws, of the lab's pose, only the pole's parts.
6. It writes `Frame.Body`: shown, asset id, bone names (only when they change), her pelvis, each bone's change from rest (scene space).
7. The director makes one `UPoseableMeshComponent` (SunturnBody::Spawn, SunturnSkelTest's way) the first frame she is shown, its tick ordered after the director's.
8. Each frame SunturnBody::Apply maps the names once, composes the reference pose parent first, turns each listed bone's reference component rotation by the lab's change (in Unreal's axes), carries every position from its parent.
9. It writes every bone against the mesh's own parent (the FBX's armature bone included), marks the pose dirty, and puts the component so her pelvis bone is where the lab's pelvis is.
10. Without her mesh, nothing of this runs: the capsules are drawn as before; if the mesh is not made or cannot be posed (no `pelvis`, none of the lab's names), `FSunturnProbe::RefuseBody` takes her body off and the next frame draws the capsules; `-SunturnBodyRest` / `-SunturnBodyYaw=` are for the PC round's axes stills only.

## What stands where
| item | where | state |
|---|---|---|
| 0 her export | recipe of stage 1 with `BODY_WORK=/tmp/sunturn_body_work_stage2`: `pipeline/body/rest_r3_e.json` (80 bones, no skirt, no braid), `pipeline/body/out/r3_e/` (GLB 3.2 MB + manifest), `previews/character/body/stage1_weights_r3_e.png` | done, looked at |
| 1 her body as an asset | `pipeline/cozykit/body.py` (`ship`, `check`); `Sunturn/SourceAssets/bodies/body_r3_e.{fbx,glb,asset.json}` (4.1 / 3.2 MB) | built; `check` ok; the FBX re-imported into Blender: 80 bones within 0.001 mm |
| 1 the import | `sunturn_setup`: `config.py` (`BODY_ROOT` `/Game/Sunturn/Gen/Body`, `BODY_ROUTES` fbx, glb), `scan.py` (`scan_bodies`), `importer.py` (`BodyJob`), `bodies.py` (new), `manifest.py` (`"skeletal"`), `runner.py`; `tools/version.py` cook-check | fake-unreal tests 83 OK (6 new `BodyTests`) |
| 2 the data file | `Data/body.json`, `Data/body/rest_r3_e.json`; `Shell/Demo/st_lab_wear.{h,cpp}` | byte-equal copy proved by `wear_tests` |
| 3 the lab's pose | `st_feel_lab.{h,cpp}`: `set_body`, `step_body`, `LabBodyView` in `LabWorldView`, `body_bone_names` | `wear_tests` |
| 4 the shell | `SunturnBody.{h,cpp}` (new), `SunturnDirector.{h,cpp}`, `SunturnProbe.h`, `SunturnProbeDemo.cpp`, `SunturnAssetLibrary.{h,cpp}`, `SunturnFrame.h` | mock compile green; not run |
| 5 reference stills | `pipeline/cozykit/body_pcref.py`; `previews/character/body/r3_e/pcref_{rest,126,128}{,_game}.jpg`, `pcref_numbers.json`, drafts `pcref_126_128_draft.jpg`, `pcref_step1_draft.jpg`, `marks/<mark>_draft.jpg` | looked at |
| 6 tests | `native/demo/test_wear.cpp` (target `wear_tests` in every configuration); `pipeline/tests/test_setup.py` `BodyTests`; fake `unreal` gains `Skeleton`, `SkeletalMesh`, a skinned import | green |
| 7 PC brief | `docs/handoff/briefs/feel_lab_pc_roundBody.md` | written |
| facts | `docs/ue_api_facts.json`: `unreal.AnimPoseExtensions` added as UNSURE (editor Python, bone count only, with a fallback); `UActorComponent::AddTickPrerequisiteActor` added as KNOWN (repair round) | |

## Every Unreal call this pass adds, with the place whose pattern it follows
C++ (compiled by the mock against the facts' stubs; none has run):
- `NewObject<UPoseableMeshComponent>(Host)`, `SetMobility(EComponentMobility::Movable)`, `SetupAttachment`, `RegisterComponent`,
  `SetSkinnedAssetAndUpdate(Mesh, true)`, `SetRelativeRotation(FRotator(0.0, Yaw, 0.0))`, `SetRelativeLocation` — SunturnSkelTest.cpp Spawn / Update.
- `SetCollisionEnabled(ECollisionEnabled::NoCollision)` — SunturnScenery.cpp:275 (there on a UStaticMeshComponent; on a
  UPoseableMeshComponent it is the same UPrimitiveComponent member, **new on this class**).
- `SetVisibility(bool)` — SunturnScenery.cpp:314 (there on a UStaticMeshComponent; **new on this class**).
- `Component->AddTickPrerequisiteActor(Host)` (repair round) — SunturnDirector.cpp BindPlayerController
  (`AddTickPrerequisiteActor(Controller)`, there AActor's, VERIFIED); **on UActorComponent new on this project**: in the
  facts as KNOWN, not UNSURE, because the stubs leave UNSURE members undeclared and the mock compile would then fail;
  the same name and call form as the actor's, long-stable in the engine. The PC round's first build confirms it.
- `GetSkinnedAsset()->GetRefSkeleton()`, `FReferenceSkeleton::GetRefBonePose / GetNum / GetParentIndex / FindBoneIndex(FName(*s)) / GetBoneName`,
  `BoneSpaceTransforms[i] = ...`, `MarkRefreshTransformDirty()` — SunturnSkelTest.cpp PrepareDump / ApplyDumpFrame.
- `FTransform * FTransform`, `GetRelativeTransform`, `GetLocation`, `GetRotation`, `GetScale3D`, `FTransform(FQuat, FVector, FVector)`,
  `FQuat * FQuat`, `FQuat::RotateVector`, `FQuat(FVector::ZAxisVector, rad)`, `FQuat::Identity`, `FMath::DegreesToRadians`,
  `Rotator().ToString()`, `FVector::ToString()`, `TArray::Init`, `SetNum` — SunturnSkelTest.cpp.
- `FVector - FVector` — SunturnCameraRig.cpp:31. `FPlatformTime::Seconds()` — SunturnSkelTest.cpp Update.
- `FParse::Value(FCommandLine::Get(), ...)` + `SunturnFiles::ParseFloat`; `FParse::Param(FCommandLine::Get(), ...)` — SunturnSkelTest.cpp ReadFloat; SunturnDirector.cpp (`SunturnNoHud`).
- `LoadObject<USkeletalMesh>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet)`, `GetPathName()` — SunturnSkelTest.cpp Spawn.
- `UPROPERTY() TObjectPtr<UPoseableMeshComponent> Body` (director, before the plain state: B-030) — SunturnDirector.h `SkelTest`;
  `UPROPERTY() TMap<FString, TObjectPtr<USkeletalMesh>> Skeletals` (library) — its own `Meshes` / `Textures` maps.
- `FPaths::FileExists`, `FFileHelper::LoadFileToArray` — SunturnAssetLibrary.cpp LoadManifest; SunturnProbeDemo.cpp (feel.json).
Editor Python:
- an `AssetImportTask` with no options for a skinned `.fbx` / `.glb` (the existing `make_task` / `run_task`) — VERIFIED for a
  skinned FBX in rounds 7 and 11; a skinned non-meshopt GLB has never been imported on the engine.
- `isinstance(m, unreal.SkeletalMesh)`, `m.get_editor_property("skeleton")` — facts VERIFIED (SkeletalMesh python, skeleton read-only).
- **`unreal.AnimPoseExtensions.get_reference_pose(skeleton)` / `.get_bone_names(pose)` — NOT verified (UNSURE in the facts),
  only for the bone count of the setup's log line, inside a try; fallback "bones unknown" (the game logs the verified count).**

## Where her staff with a clock would hook in (next stage)
The pole is the lab's (`LabTint::Pole` / `Brass` parts, ids 36..42, `lab_part_drawn_with_body`). A staff mesh would be a
second component beside `Body` in SunturnBody (or a static mesh placement in `DrawFeelLab`) placed on the lab's pole line
(`FigureSkeleton::pole_foot` / `pole_tip`, which the world view could hand over as it hands the pelvis), and
`lab_part_drawn_with_body` would then keep nothing of the pole. Nothing of that is built.

## The repair round (2026-11-29, after the two reviewers)
- A mesh that loads but cannot be posed no longer leaves her invisible: `SunturnBody::Apply` returns whether it posed
  her; when it did not (or Spawn made nothing) the director calls `FSunturnProbe::RefuseBody`, which takes the lab's
  body off (`set_body(nullptr)`, pass O's measures), bumps the revision, logs `feel lab: body: <asset> not posable, the
  capsule figure (pass O's measures)`; the next frame draws the capsules.
- Her pose is refreshed after the director writes it: `AddTickPrerequisiteActor(Host)` in Spawn.
- Materials: FBX kept first; `texture_summary` in the setup's line; `cards.set_body_normal_flip`; the PC brief asks for
  `flip_green` and her normal map's look (question 5). Two new checks in `BodyTests` (83 tests still: inside the two
  existing route tests).
- The mock's stub `Components/ActorComponent.h` now forward-declares `AActor` (as the real header does;
  `native/ue_stubs/gen_stubs.py`), needed by the new facts member.
- Checks of the repair round: `make -C native/demo test JOBS=2` green in gcc17, gcc20, clang17, clang20, asan (the four
  digests unchanged; `wear_tests` 6 / 86 in each); `bash native/mock_compile.sh` all passed, uht_lint 0 errors;
  `test_setup.py` 83 OK; `probe_feel` regenerated, byte-identical; the gate in working-tree mode
  (`GATE_JOBS=2 GATE_TMP=/tmp/sunturn_body_repair_gate`, HEAD 0c0af14, 532 s): core, mock, mock-selftest, setup, data,
  sim-check, sim-clips, solve, assets, toolchain and tree green; `snapshot` RED only because the repair is not yet
  committed (it lists exactly the seven changed Source / native files; agents do not commit: the workflow's snapshot
  commit turns it green).
- The PC brief's silent import line is roundKit's word for word; §3.1 says the rest reference is step 1, the engine's
  still step 0; a "not posable" branch in §3; question 4 asks whether `hand_r` leads or trails the shaft at `s2_bar`.

## Checks (2026-11-29)
- `nice -n 10 make -C native/demo test JOBS=2`: green in gcc17, gcc20, clang17, clang20, asan (2 min 45 s); `wear_tests`
  6 tests / 86 checks in each; the four digests 687493cdf1204f21, e8476e68a6db4556, 34c1bfed92fb8254, 8425b391d40eb753
  unchanged, with and without her body worn.
- `make -C native/demo probe_feel`: regenerated, byte-identical to the committed file.
- `bash native/mock_compile.sh`: all passed (every shell file, four modes), uht_lint 0 errors.
- `pipeline/tests/test_setup.py`: 83 OK. `python -m cozykit.body check`: ok.
- Gate, working-tree mode (`GATE_JOBS=2 GATE_TMP=/tmp/sunturn_stage2_gate bash tools/ci/gate.sh`, HEAD 93c085a: the
  workflow's own wip snapshot of this tree): all twelve steps green, 538 s.

## Unverified until the PC round
- Every line of the shell and of the editor's body import: nothing ran in Unreal.
- Which route makes her SkeletalMesh (FBX expected; the skinned GLB has never been tried on the engine), its bone count
  (81 expected with the FBX's armature bone), her materials (the FBX carries base colour and normal only, no ORM).
- The axes: that the mesh's component space is Unreal = 100 (x, -z, y) of her rest file (round 11 says so for a Blender
  FBX with the same settings; the PC brief's two stills and six reference-pose numbers prove it or not).
- Whether `SetCollisionEnabled` and `SetVisibility` behave on a UPoseableMeshComponent as on a static mesh (they are
  UPrimitiveComponent / USceneComponent members; the mock declares them there).
- The skinned mesh's bounds: the component moves with her pelvis, but a limb far from her reference pose could be
  culled at the frame's edge (no bounds scale is set: no verified call for it).
- Whether `unreal.AnimPoseExtensions` exists in 5.8.4's Python.
- `UActorComponent::AddTickPrerequisiteActor` (compiled only by the mock) and whether her hands then stay on the pole at
  the run's speed (the PC brief asks whether `hand_r` leads or trails the shaft at `s2_bar`).
- The refusal path (`RefuseBody`): pure C++ over the lab's own `set_body(nullptr)`, whose "worn then gone" case
  `wear_tests` proves; the shell's call of it has not run.
- Whether the FBX route flips her OpenGL-green normal picture (the PC brief asks for the logged `flip_green` value; the
  fallback `cards.set_body_normal_flip(True)` exists).
- Her look at the game's size against the dusk (round 11 needed a fill light: the sun is behind the play plane).

## What is weak
- Her coat has no bones: the recipe found no skirt on r3_e, so the long coat moves only with her legs and hips through
  the generator's skin; in the vault and the lunge it may stretch or show the legs through it (the PC brief asks).
- The pops ceilings are exceeded with her measures (stage 1's finding, unchanged): with her body worn the lab's figure
  takes her measures, and its single-step pops rise above pass N's ceilings; the animator's motion pass repairs that.
- Her arms fall short of the lab's grips by up to 5.6 cm in the strips (13 cm at #1082): hands near, not on, the pole.
- **Her materials fall short of brief item 1 ("lit materials from her own textures, as the kit's") on the FBX route,
  which is first.** Chosen in the repair round (option a of the reviewers): the FBX stays first because it is the only
  verified skinned import (rounds 7, 11), and a glTF tried first could make a mesh whose joints the lab cannot find. Known
  weakness: the FBX carries no ORM picture (Blender's FBX writer has no channel-packed map), so her roughness and metal
  are the importer's defaults and her brass may not read as metal; the setup's line now says what it found
  (`colour yes, normal yes, ORM no (...)`) instead of a constant "lit". Her NormalGL_ picture is OpenGL-green; the
  kit's flip came from the glTF translator, the FBX route may not flip it: `cards.set_body_normal_flip(True)` (walks
  Gen/Body as `set_kit_normal_flip` walks Gen/Kit) is the fallback, and the PC brief asks for the logged value. A later
  pass can bind the ORM picture to her material instance by hand (the GLB carries it) or try the glTF route first.
- **Merging with the animator's working copy (`feel-j`) conflicts** on `pipeline/body/rest_r3_e.json`,
  `pipeline/body/out/r3_e/manifest.json` and `r3_e_body.glb`: both branches add them with different content (feel-j's
  rest file is 31 067 bytes, this one 21 615). Before merging, the director decides which side owns them (feel-j's,
  the animator's directory, is the natural owner); then re-run `BODY_WORK=... python -m cozykit.body ship --tag r3_e`
  (the Data copy, the sidecar, both routes), `body_pcref.py` (the reference stills and their numbers) and the suite
  (`wear_tests` data_file catches a stale copy). The same 3.2 MB GLB is in git twice (`pipeline/body/out/r3_e/` and
  `SourceAssets/bodies/`); feel-j tracks the recipe's out/ folder too, so it is kept.
- The reference stills' number panels are padded to 1300 px and their first line is cut (a reviewer's nit, not repaired:
  the panel is baked into the render, a fix needs a 6-minute re-render); the PC helper crops them.
- `wear_tests` view_equals_solve does not exercise a spring restart (E, a void cut): the showpiece has none (a nit, not
  repaired in this round).
- `SunturnBody` keeps its mapping at namespace scope (as SunturnSkelTest does): one body per process.
- A change of figure needs a restart of the game (F5 re-decides the lab's body, the mesh is made once).
