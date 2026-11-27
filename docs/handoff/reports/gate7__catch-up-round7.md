# Report: Linux gate catch-up after PC round 7 (single agent, 2026-11-27)

## Final check lines
- `bash native/mock_compile.sh`: `mock_compile: all passed`. All 18 shell files pass the 4 runs (clang++/g++ × wide/format;
  the 2 files with `requires` also pass the fallback run). `SunturnSkelTest.cpp`: PASS PASS PASS PASS.
  Lint: `uht_lint: 0 error(s), 10 warning(s)`. **No new warning**: 5 gc-safety notes, 2 system headers (`<string>`,
  `<vector>` in `SunturnProbeDemo.cpp`, there before this round), 3 UNSURE ini lines — the same 10 as before the round.
  Before: `uht_lint: 7 error(s), 10 warning(s)` and `mock_compile: FAILED (4 compile runs failed, lint rc=1)`.
- `bash native/mock_compile.sh --selftest`: `selftest: 21 / 21 injected errors caught` (17 before).
- `/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py`: `Ran 70 tests` / `OK` (unchanged).

Facts counts (members VERIFIED / KNOWN / UNSURE = total; cvars; ini lines; types):
- before: 784 / 354 / 19 = 1157; 40 cvars; 60 ini lines; 218 types; 4 deprecated members; 2 `real_builds` records.
- after: 814 / 367 / 25 = 1206; 40 cvars; 60 ini lines; 234 types; 6 deprecated members; 3 `real_builds` records.
Nothing was corrected, downgraded or removed; everything is additive.

## 1. Facts added (`docs/ue_api_facts.json`, mirrored in `docs/UE_API_FACTS.md` §2d, §10 tables, §10g, §11)
All tagged `[real build 2026-11-27, round 7]`, with engine file and line as the PC report gives them.

VERIFIED (declaration quoted with file and line; "called" = the round-7 shell code compiled a call):
- `EBoneSpaces` (new enum, `Components/SkinnedMeshComponent.h`): `WorldSpace`, `ComponentSpace` — `:135-147`;
  `LocalSpace` is commented out in the engine and does not exist here.
- `USkinnedMeshComponent` (new): `virtual SetSkinnedAssetAndUpdate(USkinnedAsset*, bool bReinitPose = true)` `:1208`
  (called), `GetSkinnedAsset() const` `:1223` (called), `GetBoneLocation(FName, EBoneSpaces::Type = WorldSpace) const`
  `:2014` (called).
- `UPoseableMeshComponent : USkinnedMeshComponent` (new) `PoseableMeshComponent.h:17`: `BoneSpaceTransforms` `:28`
  (written), `SetBoneTransformByName(FName, const FTransform&, EBoneSpaces::Type)` `:34`,
  `RefreshBoneTransforms(FActorComponentTickFunction* = NULL)` `:64`, `MarkRefreshTransformDirty()` `:77` (called).
- `USkeletalMeshComponent` (new): `PlayAnimation(UAnimationAsset*, bool bLooping)` `:1258` (called).
- `USkinnedAsset` (new, `Engine/SkinnedAsset.h`): `virtual const FReferenceSkeleton& GetRefSkeleton() const` `:57` (called).
- `FReferenceSkeleton` (new, `ReferenceSkeleton.h:99`): `GetNum` `:245`, `GetRefBonePose` `:267`, `FindBoneIndex(const FName&)`
  `:315`, `GetBoneName(const int32)` `:346` (all called), `GetParentIndex(const int32)` `:351`.
- `UAnimationAsset` (new, `Animation/AnimationAsset.h`): `USkeleton* GetSkeleton() const` `:1187` (called), with the new
  JSON field `"result_include": "Animation/Skeleton.h"`.
- Python (new entries `unreal.IKRigController`, `unreal.IKRetargeterController`, `unreal.IKRetargetBatchOperation`,
  `unreal.Skeleton (python)`, `unreal.SkeletalMesh (python)`): `get_controller`, `set_skeletal_mesh`,
  `apply_auto_generated_retarget_definition`, `apply_auto_fbik`, `get_retarget_chains`, `get_retarget_root`; `set_ik_rig`,
  `add_default_ops`, `auto_map_chains`, `auto_align_all_bones`; `duplicate_and_retarget` (deprecated 5.8);
  `compatible_skeletons` (read/write); `skeleton` (read-only).

KNOWN (compiled in the real build, but the report quotes no line, or a part of the declaration is ours):
- `FPlatformTime::Seconds()` (new entry, `HAL/PlatformTime.h`, Core). The brief listed it as VERIFIED, but the report only
  says "measured with `FPlatformTime::Seconds`" and gives no file or line, so I kept it KNOWN. Promote it once the PC helper
  quotes the line.
- `USkeletalMeshComponent::Play(bool)` `:1276`: the report gives only the name and `(bool)`. The return type `void` is ours.
- `USkeleton` (new, `Animation/Skeleton.h`) and `USkeletalMesh` (new, `Engine/SkeletalMesh.h`): classes only, no member.
  The bases are not quoted: `UMeshComponent` for `USkinnedMeshComponent`, `USkinnedMeshComponent` for
  `USkeletalMeshComponent`, `USkinnedAsset` for `USkeletalMesh`, `UStreamableRenderAsset` for `USkinnedAsset`, `UObject`
  for `UAnimationAsset` / `USkeleton`. The compiled calls imply them.
- `CoreMiscDefines` (new entry): `INDEX_NONE`.
- Added to existing entries: `USceneComponent::SetRelativeRotation(FRotator, ...)`, `IsVisible() const`, `Bounds`;
  `FQuat(FVector Axis, double AngleRad)`, `FQuat::operator*`; `FTransform::SetRotation`; `explicit FVector(double)`,
  `FVector::YAxisVector`, `ZAxisVector`.
- Python `run_batch_retarget`: the report names it as the 5.8 replacement (`IKRetargetBatchOperation.h:194, 205`). It was not called.
- Parameter names in the new C++ declarations are mine wherever the report quotes only types. The notes say so.

UNSURE (the report gives the line but not the parameter list), so the stubs do not declare them:
- `USkinnedMeshComponent::SetSkeletalMesh`: `:1184`, `deprecated: 5.1`.
- `USkeletalMeshComponent::SetAnimationMode` `:1246` and `SetAnimation` `:1267`. The brief listed them as VERIFIED, but
  their signatures are not in the report.
- `UPoseableMeshComponent::SetBoneLocation/Rotation/ScaleByName`: `:37-43`.

Behaviour facts:
- On `unreal.AssetImportTask` (where Round 2 put the import layout): a skinned FBX imports as SkeletalMesh + `_Skeleton` +
  `_PhysicsAsset` + MIC + 4 textures, keeps its 80 bone names and logs the BindPose warning. A skinned meshopt GLB imports
  nothing (an `ensure` fires in GLTFCore). A skeleton passed in the pipeline options is ignored. The setup's runner does not
  import skinned meshes yet.
- `real_builds`: Round 7 record with 0 errors / 0 warnings after one include fix, the C2027 + C7595 first build and the
  lesson. The compiler is "not restated in the round-7 report".

## 2. Stubs, lint, self-test
- `gen_stubs.py`: 9 new headers: `Components/SkinnedMeshComponent.h`, `Components/PoseableMeshComponent.h`,
  `Components/SkeletalMeshComponent.h`, `Engine/SkinnedAsset.h`, `Engine/SkeletalMesh.h`, `ReferenceSkeleton.h`,
  `Animation/AnimationAsset.h`, `Animation/Skeleton.h`, `HAL/PlatformTime.h`. Also: `EBoneSpaces` in `ENUMS`
  (`namespace`, `int32`); `UStreamableRenderAsset` turned into a guarded `PRE_SNIPPETS` entry shared with
  `Engine/StaticMesh.h`; a `Misc/CoreMiscDefines.h` wrapper included by `CoreMinimal.h`.
- How strict the stubs are: `AnimationAsset.h` only forward-declares `USkeleton`. The component headers do not provide the
  asset types. `SkinnedAsset.h` / `SkeletalMesh.h` do not provide `FReferenceSkeleton`, which is stricter than the engine
  where the report is silent. `SetSkeletalMesh`, `LocalSpace` and the unquoted members are absent.
- Handwritten: `_stub/base.h` has `enum { INDEX_NONE = -1 };`. `_stub/math.h` has the six KNOWN math members listed above.
- `uht_lint.py`: new check `result-include`. A shell file that writes `Getter(...)->` for a facts member with
  `result_include` must include that header. It reports the C2027 lesson by name.
- `selftest.sh`: 4 new cases, all caught:
  - `skeleton-only-forward-declared`: `Animation/Skeleton.h` removed, so the compile fails with "member access into
    incomplete type 'USkeleton'".
  - `skeleton-include-lint`: the same mutation fails the lint with `[result-include]`.
  - `bone-space-localspace`: `SetBoneTransformByName(..., EBoneSpaces::LocalSpace)` fails with "no member named 'LocalSpace'".
  - `deprecated-setskeletalmesh`: `SetSkeletalMesh(Mesh, true)` fails with "no member named 'SetSkeletalMesh'".
- `README.md`: Round 7 modelling paragraph and the new lint check. `mock_compile.sh` is unchanged because it finds new
  files by itself.
- Setup and `pipeline/tests`: nothing changed. The round's import facts are recorded only.

## 3. For the PC helper: `SunturnSkelTest.*` (EXPERIMENT; nothing edited)
1. `BoneSpaceTransforms` is public only by the accident of its placement after `GENERATED_UCLASS_BODY()`. There is no
   parent-space alternative, because `EBoneSpaces` has no `LocalSpace`. The proper character component should touch it in
   one place, and ideally keep a compiling fallback (TECH_SPEC 9.6). One candidate is component-space
   `SetBoneTransformByName`, fed from the core's world/component joints.
2. `RotateBone` builds an `FName` and calls `FindBoneIndex` for each bone on every frame. TECH_SPEC §6.2 asks for the name
   → index mapping once, at load time.
3. `CostSum`, `CostFrames` and `NextCostLog` are mutable file-scope state:
   - all components and both modes share them;
   - `NextCostLog` drives both the anim-mode log and the pose cost log;
   - they are never reset, so a second PIE run starts with a stale `NextCostLog`.
   That state belongs to the owner (the director).
4. The placement is hard-coded in Unreal units: `FVector(-300, 50, 0)`, yaw 90, scale 1.66. This bypasses the scene →
   Unreal conversion (TECH_SPEC §3). The 1 m / ±X import of the Tripo mesh should be fixed in the pipeline, not
   compensated in the shell.
5. The default mesh path points into the git-ignored `/Game/Sunturn/Gen/Exp/`, which goes against §9.1 ("no assumptions
   about asset names"). A missing mesh gives `nullptr` and a warning, but no placeholder.
6. The shell computes the motion itself (sines). This is fine for the probe, but in the real component the joints come
   from the core (`emit_joints`).
7. Minor: `Anim->GetSkeleton()` is called twice. `TimeSeconds` is a `float` and loses precision in long sessions.

## Not settled
- No line was quoted for `FPlatformTime::Seconds`, nor for the signatures of `SetAnimationMode`, `SetAnimation`,
  `SetSkeletalMesh` and the `SetBone*ByName` variants. The class bases are not quoted either.
- The real include graph (for example, whether `SkeletalMesh.h` brings in `ReferenceSkeleton.h`) is unknown. The stubs
  take the stricter case.
- The report does not record the module or header of the Python IK classes, or how the retargeter controller was obtained.
- `real_builds` has no records for Rounds 4-6. Round 6 named `APlayerController::PlayDynamicForceFeedback`
  (`PlayerController.h:1315`). It is not in the facts and the shell does not use it, so it is outside this round.
