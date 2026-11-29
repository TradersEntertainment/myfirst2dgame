# The heroine's body, stage 2 — progress (she stands in the game: one skeletal mesh posed by the lab's numbers)

Brief: `docs/handoff/briefs/body_stage2_in_engine.md`. Working copy: `/home/user/wt/east` (base 5a66de5). Machine rules:
JOBS=2, everything under `nice -n 10`, Blender 2 threads, one at a time. Own work folders:
`BODY_WORK=/tmp/sunturn_body_work_stage2` on every pipeline/body command (the animator runs the same scripts for the
same tag in /tmp/sunturn_body_work), builds of my own under `/tmp/sunturn_stage2_*`.

## Step 0 — read (done)
Read whole: the brief, `body__stage1_PROGRESS.md`, the wear study's shell paragraph (3c) and its three test poses,
`sunturn_setup/` (config, scan, importer, discover, runner with run_blocking, manifest, cards' kit lines, ueutil),
`SunturnSkelTest.{h,cpp}`, the skeletal entries of `docs/ue_api_facts.json` (AssetImportTask round 7 / 11 notes,
UPoseableMeshComponent, USkinnedMeshComponent, FReferenceSkeleton, USkeletalMesh, FTransform / FQuat call forms),
PC round 11's report (`pc_runs/2026-11-27/motion1/REPORT.md`: the FBX route, 112 bones with the armature bone), the
probe's feel-lab code in `SunturnProbeDemo.cpp` (LoadFeelLab, PlaceFeelBackdrop, DrawFeelLab), the director's tick,
`SunturnAssetLibrary`, `SunturnSpace.h`, the demo Makefile, the gate, `tools/version.py cook-check`.

What is VERIFIED for a skinned figure (facts, rounds 7 and 11), and what this stage therefore reuses:
- a skinned **FBX** through `AssetImportTask` with the project's default Interchange stack makes `<name>` SkeletalMesh,
  `<name>_Skeleton`, `<name>_PhysicsAsset`, material instances and textures; bone names kept; a metre FBX gets one
  extra root bone (the armature node, scale 100);
- a skinned **meshopt + quantised GLB** imports NOTHING (a GLTFCore ensure); a plain GLB of a skin: never tried;
- `UPoseableMeshComponent` + `SetSkinnedAssetAndUpdate` + `BoneSpaceTransforms` + `MarkRefreshTransformDirty`; the
  pose written against the mesh's own parents (`Comp.GetRelativeTransform(ParentComp)`), ~10 us a frame.

## Step 1 — her export, recipe of stage 1 (done, 2026-11-29)
`BODY_WORK=/tmp/sunturn_body_work_stage2`, from the working copy:
1. `nice -n 10 /opt/sunturn/venv/bin/python pipeline/body/wear.py rest --tag r3_e --source pipeline/_explore/lale_round3/r3_e/rigged_2k.glb`
   (meshopt decoded by cozykit's Node tool: 57 026 triangles, 33 540 vertices, textures NormalGL_ PNG, Color_ JPEG,
   ORM_ JPEG, 2048 px; scale 1.66; hip_h 0.8592, ankle_h 0.1524).
2. `nice -n 10 /opt/sunturn/venv/bin/python pipeline/body/rig_extras.py --tag r3_e`: `pipeline/body/rest_r3_e.json`
   (80 bones, NO skirt block, no hair: skirt_rule between_legs front 0 / back 1, free hair 0 - as the director said),
   `pipeline/body/out/r3_e/r3_e_body.glb` (3 199 060 bytes) + `manifest.json`, `previews/character/body/stage1_weights_r3_e.png`
   (looked at: grey everywhere, no skirt colours; A-pose; the long coat open in front; the ponytail sculpted to the head).
3. measures.py / reach.py: her measures (thigh 0.379, lab shin 0.328, ankle 0.152, hips 0.214 apart, arms 0.228 /
   0.190, shoulders 0.285 apart); with her measures in the lab: drop 0 everywhere, standing shortfalls 0, legs 0 in
   every strip; arms short up to 5.6 cm in the strips and 13 cm at #1082 (the lab's own grip beyond its arm, as h1).

## Item 1a — her body into the project's source assets (done)
`pipeline/cozykit/body.py` (new; the kit's road for a skinned figure): `BODY_WORK=/tmp/sunturn_body_work_stage2
/opt/sunturn/venv/bin/python -m cozykit.body ship --tag r3_e` (from pipeline/, 1.4 s) writes
- `Sunturn/SourceAssets/bodies/body_r3_e.glb` (3 199 060 bytes): the glTF exactly as rig_extras.py exported it
  (route "glb"; checked: no meshopt / quantisation / Draco, the skin's 80 joints are the rest file's 80 bones);
- `Sunturn/SourceAssets/bodies/body_r3_e.fbx` (4 089 516 bytes): the same rig from `<BODY_WORK>/r3_e_rig.blend`,
  written by Blender with PC round 11's FBX settings (build_rig.py: axis_forward -Y, axis_up Z, apply_unit_scale,
  FBX_SCALE_NONE, no leaf bones, textures embedded after unpacking) (route "fbx");
- `Sunturn/SourceAssets/bodies/body_r3_e.asset.json` (cozykit-body/1): both routes with bytes and SHA-1, the route
  order (fbx, glb), the armature's name (`rig`: Interchange makes it an extra root bone, round 11), every bone with its
  parent in rest order, the chains (skirt / hair: none for r3_e), triangles 57 026, materials, textures, the rest file
  and its SHA-1;
- `Sunturn/Content/Sunturn/Data/body/rest_r3_e.json` (byte copy of `pipeline/body/rest_r3_e.json`) and
  `Sunturn/Content/Sunturn/Data/body.json` (`{"format": "sunturn-body/1", "tag": "r3_e", "asset": "body_r3_e",
  "rest": "body/rest_r3_e.json", "rest_source": "pipeline/body/rest_r3_e.json"}`).
`python -m cozykit.body check`: every route against its sidecar (bytes, SHA-1, 8 MB), the GLB's skin against the
bones, the rest file's SHA-1, the Data copy byte-equal: ok.
Checked the FBX by importing it back into Blender (scratch script): objects `body` + `rig`, 80 bones, every bone head
within 0.001 mm of the rest file (scene = Blender (x, z, y)), images Color_ and NormalGL_ embedded, one Principled
material with its normal map. NOT carried by the FBX: the ORM picture (roughness / metallic; Blender's FBX writer has
no channel-packed map) - the FBX route gives her base colour and normal, the GLB route all three (as the kit's).

## Item 1b — the editor setup imports her as a skeletal mesh (done; runs only on the PC)
`Sunturn/Content/Python/sunturn_setup/`:
- `config.py`: `BODY_ROOT = /Game/Sunturn/Gen/Body` (under Gen: cooked by DirectoriesToAlwaysCook, kept by the
  friends' cook as Gen/Kit is), `BODY_DIR = "bodies"`, `BODY_ROUTES = ("fbx", "glb")`; `Paths.body_source_dir`.
- `scan.py`: `scan_bodies`: `SourceAssets/bodies/<id>.fbx|.glb` -> one source of kind "body" per id, its routes in the
  fixed order; state key `bodies/<id>`; the hash covers every route's bytes.
- `importer.py`: `BodyJob(MeshJob)`: one strategy per route, named after it (`fbx`, then `glb`); each an
  `AssetImportTask` with the project's DEFAULT Interchange stack and no options (our pipeline forces static meshes;
  the default stack is the one that made a SkeletalMesh from a skinned FBX in rounds 7 and 11); done when a
  SkeletalMesh is in `Gen/Body/<id>/` and stood still; a route that leaves none gives way to the next, the folder
  cleared first; `MeshJob.poll` reads the class it waits for from `want_class` (StaticMesh as before).
- `bodies.py` (new): picks the SkeletalMesh, describes it (`path`, `route`, `bones`, `skeleton`), logs
  `body <id>: route <r> made a SkeletalMesh with <n> bones (<path>); skeleton ...; <k> textures (...), <m> materials (...); lit`,
  how the bones were counted, what the folder holds; clears the sRGB of her NormalGL_ / ORM_ pictures by the kit's rule.
  The bone count is asked through `unreal.AnimPoseExtensions` (NOT verified: added to docs/ue_api_facts.json as an
  UNSURE editor_python entry, used inside a try whose fallback says "bones unknown"; the game logs the verified count).
- `manifest.py`: an optional `"skeletal": {"<id>": {"path", "route", "bones", "skeleton"}}`, written only when a body
  was imported (without one the manifest keeps its exact keys); validated.
- `runner.py`: the kind "body" through scan, carried entries, the kept entry of a failed re-import, the partial and
  final manifests, the details file (`"skeletal"`), and one line per body at scan (`body <id>: routes fbx (...), glb
  (...) (tried in this order)[; up to date]`); the summary adds `, 1 skeletal (<id>)` only when there is one.
- `tools/version.py cook-check` also checks the `skeletal` paths are cooked (Paketle.bat runs it).
Tests: `pipeline/tests/test_setup.py` 83 OK (77 before + 6 `BodyTests`: no body -> no section; the FBX route first;
the GLB when the FBX makes no SkeletalMesh; neither -> one error, no section; a changed file imports again; the
blocking run). The strict fake gained `Skeleton`, `SkeletalMesh` (skeleton read-only) and a skinned import (the
layout rounds 7 and 11 saw for an FBX; assumed the same for a skinned GLB).

## Item 2 — which figure the game wears is data (done)
`Sunturn/Content/Sunturn/Data/body.json` (written by `cozykit.body ship`) names tag, asset, rest file (relative to
Data) and the rest file's source (relative to the repository). `Shell/Demo/st_lab_wear.{h,cpp}` (new, portable):
`parse_lab_wear`, `lab_wear_body` (the one decision: worn only when the data file reads, the rest file parses and the
engine has her mesh; otherwise `set_body(nullptr)`: no body, pass O's measures), `lab_part_drawn_with_body` (with her
body the shell keeps only the pole's parts of the lab's pose: Pole and Brass tints, which are the pole's alone).
The suite proves `Data/body/rest_r3_e.json` byte-equal to `pipeline/body/rest_r3_e.json` (wear_tests data_file).

## Item 3 — the lab hands the shell her pose (done)
`st_feel_lab.{h,cpp}` (NOT st_lab_figure / st_lab_body: the animator's files are untouched):
- `FeelLab::set_body(const BodyRest*, why)`: her measures (`set_figure_measures(figure_measures_of(rest))`), her rest
  kept, her bone names in rest order; null: no body, `FigureMeasures()` (pass O) again; refused (nothing changed) over
  `lab_body_max_bones` = 256 bones;
- `FeelLab::step_body(springs)`: the calls of feel_tool dump-bones in the same order (body_solve on the exact frames with
  the lab figure's leg and ankle, body_skirt_step at |vel.x| and the airborne flag with st::body_step_dt, body_hair_apply
  along the lab's braid lowered by the drop); run at the end of EVERY step (a hit-stop included), and without the
  springs at a restart and in set_body; the springs restart where the figure is placed afresh (E, a void cut's return:
  `body_restart_`, as the lab's coat);
- `LabWorldView::body` (`LabBodyView`: count, the pelvis bone's head, per bone the change from rest as w, x, y, z
  floats; 4 112 bytes) filled by `world_view` in phase A and B; `body_bone_names()` gives the fixed order.
Every bone of the rest file is listed (a bone that only rides its parent carries its parent's change): nothing depends
on the number of chains; the animator's extra chains arrive with a re-exported rest file and need no code here.
Budgets (B-030): LabWorldView 16 044 -> 20 156 bytes, FeelLab 44 200 bytes (both plain state of the probe, which the
director keeps after all its UPROPERTYs; the new UPROPERTY `Body` sits with the others before the plain state).

## Item 4 — the shell poses one skeletal mesh (built; not run: Unreal cannot run here)
- `Shell/SunturnBody.{h,cpp}` (new): `Spawn` (a `UPoseableMeshComponent` exactly as SunturnSkelTest's pose/dump mode
  makes one) and `Apply` (each frame: the name map once per revision; component space parent first: a listed bone =
  (Q_U x its reference component rotation, its place carried by its parent, its reference scale), any other bone
  follows its parent at its reference; `BoneSpaceTransforms[b] = Comp[b].GetRelativeTransform(Comp[parent])` against
  the mesh's own parents (round 11: absorbs the FBX armature bone with scale 100); `MarkRefreshTransformDirty`; the
  component at the lab's pelvis less the pelvis bone's component offset; hidden in a frame without her). Logs the
  mesh's bones, the names found / missing, the reference pose of six bones (the axes check) and the cost every 600
  frames. Switches for the PC round only: `-SunturnBodyYaw=<deg>` (0), `-SunturnBodyRest` (the unposed mesh).
- `SunturnFrame.h`: `FSunturnBodyState` (shown, asset id, names with a revision, pelvis, deltas) in `FSunturnFrame`.
- `SunturnAssetLibrary`: reads the optional `"skeletal"` section; `ResolveSkeletal(id)` (LoadObject<USkeletalMesh>,
  kept by a UPROPERTY map, no placeholder).
- `SunturnProbe.h` / `SunturnProbeDemo.cpp`: LoadFeelLab reads `body.json` and her rest file; PlaceFeelBackdrop (after
  the manifest, also on F5) decides through `lab_wear_body` with `ResolveSkeletal(asset) != nullptr`; DrawFeelLab fills
  the world view first, draws only the pole's parts of the pose when her body is shown, and writes `Out.Body`.
- `SunturnDirector.{h,cpp}`: `UPROPERTY TObjectPtr<UPoseableMeshComponent> Body` (beside SkelTest, before the plain
  state), `ApplyBody()` after `ApplyDynamics` (both the live and the replay path): spawned once, the first frame with her.
- Fallback: with the asset missing (or no body.json, or a broken rest file) the lab is never given a body: the pose,
  the world view and the digest are those of before, step for step (wear_tests fallback).
- `bash native/mock_compile.sh` on the four changed files: all PASS in the four modes, uht_lint 0 errors.

### The Unreal calls this pass adds (each with the place whose pattern it follows)
C++ (all compiled by the mock against the facts' stubs; none run):
| call | where | pattern |
|---|---|---|
| `NewObject<UPoseableMeshComponent>(Host)` | SunturnBody.cpp Spawn | SunturnSkelTest.cpp Spawn (pose / dump mode) |
| `SetMobility(EComponentMobility::Movable)`, `SetupAttachment(Parent)`, `RegisterComponent()`, `SetSkinnedAssetAndUpdate(Mesh, true)` | Spawn | SunturnSkelTest.cpp Spawn |
| `SetRelativeRotation(FRotator(0.0, Yaw, 0.0))`, `SetRelativeLocation(FVector)` | Spawn, Apply | SunturnSkelTest.cpp Spawn / Update |
| `SetCollisionEnabled(ECollisionEnabled::NoCollision)` | Spawn | SunturnScenery.cpp:275 (there on a UStaticMeshComponent; here on a UPoseableMeshComponent: a UPrimitiveComponent member, NEW on this class) |
| `SetVisibility(bool)` | Spawn, Apply | SunturnScenery.cpp:314 (there on a UStaticMeshComponent; NEW on this class) |
| `GetSkinnedAsset()->GetRefSkeleton()`, `GetRefBonePose()`, `GetNum()`, `GetParentIndex()`, `FindBoneIndex(FName(*Name))`, `GetBoneName(i).ToString()` | Apply, PrepareMap | SunturnSkelTest.cpp PrepareDump / Update |
| `BoneSpaceTransforms[i] = ...`, `MarkRefreshTransformDirty()` | Apply | SunturnSkelTest.cpp ApplyDumpFrame |
| `FTransform * FTransform`, `GetRelativeTransform`, `GetLocation`, `GetRotation`, `GetScale3D`, `FTransform(FQuat, FVector, FVector)` | Apply, PrepareMap | SunturnSkelTest.cpp PrepareDump / ApplyDumpFrame |
| `FQuat * FQuat`, `FQuat::RotateVector`, `FQuat(FVector::ZAxisVector, rad)`, `FQuat::Identity`, `FMath::DegreesToRadians` | Spawn, Apply | SunturnSkelTest.cpp RotateBone / ApplyDumpFrame / FDump |
| `GetRotation().Rotator().ToString()`, `GetLocation().ToString()`, `GetScale3D().ToString()` | PrepareMap (log) | SunturnSkelTest.cpp PrepareDump |
| `TArray::Init(INDEX_NONE, N)`, `SetNum` | PrepareMap | SunturnSkelTest.cpp PrepareDump |
| `FVector - FVector` | Apply | SunturnCameraRig.cpp:31 |
| `FPlatformTime::Seconds()` | Apply (cost line) | SunturnSkelTest.cpp Update |
| `FParse::Value(FCommandLine::Get(), ...)` + `SunturnFiles::ParseFloat`; `FParse::Param(FCommandLine::Get(), ...)` | Spawn | SunturnSkelTest.cpp ReadFloat; SunturnDirector.cpp (SunturnNoHud) |
| `LoadObject<USkeletalMesh>(nullptr, *Path, nullptr, LOAD_NoWarn \| LOAD_Quiet)` | SunturnAssetLibrary ResolveSkeletal | SunturnSkelTest.cpp Spawn |
| `Mesh->GetPathName()` | Spawn (log) | SunturnSkelTest.cpp (Anim->GetPathName()) |
| `UPROPERTY() TObjectPtr<UPoseableMeshComponent> Body` | SunturnDirector.h | SunturnDirector.h SkelTest |
| `UPROPERTY() TMap<FString, TObjectPtr<USkeletalMesh>> Skeletals` | SunturnAssetLibrary.h | its own Meshes / Textures maps |
| `FPaths::FileExists`, `FFileHelper::LoadFileToArray` | SunturnProbeDemo.cpp LoadFeelLab | SunturnAssetLibrary.cpp LoadManifest; SunturnProbeDemo.cpp (feel.json) |
Editor Python:
| call | where | status |
|---|---|---|
| `AssetImportTask` with no options through `AssetTools.import_asset_tasks` for a skinned .fbx / .glb | importer.BodyJob | the existing make_task / run_task (VERIFIED for a skinned FBX: rounds 7, 11); for a skinned GLB never seen |
| `isinstance(x, unreal.SkeletalMesh)`, `x.get_editor_property("skeleton")` | bodies.describe_skeletal | facts: SkeletalMesh (python), skeleton read-only VERIFIED |
| `unreal.AnimPoseExtensions.get_reference_pose(skeleton)`, `.get_bone_names(pose)` | bodies.bone_count | NEW, UNSURE (facts entry added as UNSURE), inside a try; fallback "bones unknown" |
| `EditorAssetLibrary.save_loaded_asset`, the registry listing, the kit's sRGB rule | bodies.after_body_import | existing, VERIFIED |

## Item 5 — two reference stills for the PC (done; looked at)
`pipeline/cozykit/body_pcref.py` (new, bpy): poses her rig the way SunturnBody.cpp poses the mesh (the pelvis' place
and each bone's change from rest alone, parent first) - NOT from the solve's positions - and renders with Cycles (2
threads, 32 samples), **in Blender with real depth**, through the lab's camera of that step, a plain studio light, her
alone with the lab's pole. Data: `feel_tool dump-bones <showpiece> --from 1 --to 128 --body Data/body/rest_r3_e.json`
(the suite proves these are the world view's numbers). Run: `BODY_WORK=/tmp/sunturn_body_work_stage2
/opt/sunturn/venv/bin/python pipeline/cozykit/body_pcref.py --tag r3_e --dump <bones.json> --out
previews/character/body/r3_e --rest-step 1 --steps 126,128` (6 min).
In `previews/character/body/r3_e/`: `pcref_rest.jpg` (every change the identity, the pelvis where the lab's is at step 1:
the unposed mesh, upright, facing +X; her soles 2.6 cm under the lab's standing lane, because the idle's pelvis is lower
than her rest pelvis), `pcref_126.jpg` (the first strike's contact), `pcref_128.jpg` (the mark `s1_contact_2`, the
nearest the PC can hold: two steps later, frozen), each a close-up through the lab's camera (3x, a window of the
1920 x 1080 frame round her) and `_game.jpg` (the whole frame), the Unreal-axes place and change of pelvis, head and
hand_r written under each, `pcref_numbers.json`. The check written beside the posed ones: posed from the changes alone
every bone is within 0.018 mm (126) / 0.013 mm (128) of the solve's own bone (the root bone left out: no skin).
The draft tool's pictures (draw_breath.py --body, **painter's order: her sprite pasted over the street, not a depth
test; not for judging her against the lane**): `pcref_126_128_draft.jpg` (steps 126 and 128: the pole's head on the
lamp, the free arm thrown back) and `pcref_step1_draft.jpg` (step 1 as the solve poses her; the draft tool cannot draw
the unposed mesh).
Looked at: rest upright, A-pose, facing +X (screen right), the coat long; 126 / 128 the long bow, right hand forward on
the pole near its upper third, left arm back, the trailing leg long, the pole's foot below and behind; no torn limb.

Drafts at five showpiece marks for the PC (draw_breath.py --body, painter's order): `previews/character/body/r3_e/marks/
{s1_contact_2,s2_vault_bow,s2_bar,s3_answer_12,s3_landing_10}_draft.jpg` (looked at as one sheet: posed, the pole in
her hands at contacts, no torn limb).

## Item 6 — tests and data (done)
`native/demo/test_wear.cpp`, target `wear_tests` (Makefile: built and run in every configuration, after body stage 1's
checks): data_file (body.json -> r3_e, the rest copy byte-equal, the sidecar's bones and both routes with their bytes),
view_equals_solve (the showpiece, every step, her body and h1 with a 24-bone skirt: the world view equals the
solve + springs + braid computed apart, bit for bit; hit-stop steps included; the digest kept), fallback (mesh missing,
no data file, worn then gone: pose parts, world view and digest equal a lab never given a body, every step of record A;
pass O's measures; a broken rest file refused), digests_with_body (the four records to 687493cdf1204f21,
e8476e68a6db4556, 34c1bfed92fb8254, 8425b391d40eb753 with her body worn), parts_with_body (the parts the shell keeps =
ids 36..42 exactly, every step), limits (257 bones refused; budgets over the showpiece with her body: world parts 63 / 96,
glows 188 / 256, lights 6 / 8, bones 80 / 256). 6 tests, 86 checks.
- `nice -n 10 make -C native/demo test JOBS=2`: **green in gcc17, gcc20, clang17, clang20, asan** (2 min 45 s); the
  four digests unchanged (also the stage-1 lines with her measures); pops ceilings green (the game's records still
  replay with pass O's figure in the suite).
- `make -C native/demo probe_feel`: regenerated, byte-identical to the committed file.
- `bash native/mock_compile.sh` (all shell files): all passed, uht_lint 0 errors.
- `pipeline/tests/test_setup.py`: 83 OK.

## Items 7, 8 — PC brief and final report (written)
`docs/handoff/briefs/feel_lab_pc_roundBody.md` (silent-path line and capture-proof rule copied word for word from
roundKit), `docs/handoff/reports/body__stage2_final.md`.

## The gate (done)
`GATE_JOBS=2 GATE_TMP=/tmp/sunturn_stage2_gate bash tools/ci/gate.sh` (working-tree mode, HEAD 93c085a): all twelve
steps green, 538 s.

## Repair round (2026-11-29, after the two reviewers' nine findings)
1. [wrong at run time] invisible when the mesh loads but cannot be posed: REPAIRED. `SunturnBody::Apply` returns bool
   (false: frame shows her but no component / mesh, no pelvis or none of the lab's names, or BoneSpaceTransforms still
   unsized after 60 frames); `ASunturnDirector::ApplyBody` calls the new `FSunturnProbe::RefuseBody(Diag)` when the frame
   shows her and nothing was posed (Spawn null included): `FeelLab.set_body(nullptr)`, FeelBodyAsset emptied, revision
   bumped, one warning `feel lab: body: <asset> not posable, the capsule figure (pass O's measures)`. Pure C++.
2. [risk] pose one frame late: REPAIRED. `Component->AddTickPrerequisiteActor(Host)` after RegisterComponent in Spawn;
   facts: UActorComponent member added as KNOWN (UNSURE members are not declared by the stubs, so the mock would fail;
   the call form is AActor's VERIFIED one). The PC brief also asks whether hand_r leads or trails the shaft at s2_bar.
3. [project rule] materials: option (a). FBX stays first (the verified route); `cards.set_body_normal_flip` (shared
   `_set_normal_flip` with the kit's); `bodies.texture_summary` replaces the constant "lit" (`colour / normal / ORM
   yes|no`); the missing ORM written as a known weakness in the final report; the PC brief asks for `flip_green` and a
   look at the normal map (question 5). test_setup BodyTests: the FBX line says ORM no, the glb line ORM yes, the flip
   helper sets her one NormalGL_. 83 OK.
4. [project rule] the PC brief's silent import line: now roundKit's text word for word.
5. [risk] add/add conflicts with feel-j on pipeline/body/{rest_r3_e.json,out/r3_e/*}: not repairable here without
   touching the animator's copy or breaking `wear_tests` data_file; written in the final report's "weak" with the
   re-run recipe for after the merge (director decides the owner).
6. [nit, one line] §3.1 of the PC brief: the reference is step 1, the engine's still step 0. Done.
Also: the stub `Components/ActorComponent.h` forward-declares `AActor` (gen_stubs.py), needed by item 2.
Checks: native test green in five configurations (digests unchanged); mock compile all passed; test_setup 83 OK;
probe_feel byte-identical; gate (working tree, HEAD 0c0af14) green except `snapshot` (uncommitted repair: by design).
7, 8, 9 [nits]: not repaired (not one line: a new test case; a 6-minute re-render; a file feel-j also tracks); noted in
   the final report.

## Next (not mine)
The two reviewers; then the PC round `feel_lab_pc_roundBody.md`. When the animator's pass is merged: re-run the recipe
for r3_e, then `python -m cozykit.body ship --tag r3_e` (same BODY_WORK) and the suite: nothing in the code changes.
