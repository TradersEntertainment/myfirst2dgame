# Report: Linux gate catch-up after PC round 3 (single agent, 2026-11-27)

The director re-ran all three checks after the agent finished; the numbers below are from that re-run.

## Final check lines
- `bash native/mock_compile.sh`: `mock_compile: all passed`. All 15 files pass the 4 runs (clang++/g++ × wide/format).
  Lint: `uht_lint: 0 error(s), 8 warning(s)` (5 gc-safety notes, 3 UNSURE ini lines — by design).
- `bash native/mock_compile.sh --selftest`: `selftest: 17 / 17 injected errors caught`.
- `/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py`: `Ran 70 tests` / `OK` (59 before).

## 1. Facts added or corrected (`docs/ue_api_facts.json`, `docs/UE_API_FACTS.md`)
New entries are tagged `[real build 2026-11-27, round 3]` and carry the engine file and line.
- **UFont**: `UCLASS(MinimalAPI)` (Font.h:109-110) plus the full run-time font recipe; `FontCacheType` is a public
  UPROPERTY (line 116); new `FCompositeFont& GetMutableInternalCompositeFont()` (line 207), VERIFIED;
  `GetCompositeFont` behaviour from Font.cpp:419-426 recorded as a note.
- New enum entry `EFontCacheType::Runtime` (Font.h:17-25), VERIFIED; the `uint8` underlying type is KNOWN.
- `FCompositeFont` file constructor (CompositeFont.h:442), VERIFIED.
- `FSlateFontInfo(const UObject*, const float, const FName& = NAME_None, const FFontOutlineSettings& = ...)`
  (SlateFontInfo.h:236): was UNSURE with 3 parameters, now VERIFIED with 4.
- `FCanvasTextItem` Slate overload (CanvasItem.h:514): KNOWN → VERIFIED. It draws when `FontObject` is a run-time
  UFont; it still draws nothing with a font info built from a file only. `DrawnSize` is the line height,
  1.21–1.44× the em.
- `NewObject`: KNOWN → VERIFIED. New `RF_Transient` (VERIFIED) and `RF_NoFlags` (KNOWN).
- `CreateDynamicMaterialInstance` corrected to `virtual ... SourceMaterial = NULL` (PrimitiveComponent.h:1629).
- `SetVectorParameterValue(FName, FLinearColor)`: by value (MaterialInstanceDynamic.h:109).
- New `UMeshComponent::GetNumMaterials()` (MeshComponent.h:118). BasicShapeMaterial `Color` marked as having no effect.
- New entry `FGCObject`: KNOWN, internal only.
- New Python entries `unreal.MaterialInstanceConstant` and `unreal.MaterialInstanceBasePropertyOverrides`:
  `base_property_overrides`, `parent`, `override_usage_flags`, `usage_flags` (not visible in `dir()`); pre-fix
  values 262144 / 38010881; usage bit 7 = `EMaterialUsage::MATUSAGE_InstancedStaticMeshes`; the plugin parent
  path `/InterchangeAssets/gltf/MaterialInstances/MI_Default_Opaque`.
- **Ray tracing**: new cvar `r.RayTracing`, VERIFIED (default 0, DeferredShadingRenderer.cpp:278-279);
  `r.Lumen.HardwareRayTracing`: KNOWN → VERIFIED, with the correction that the round-2 value 1 was only the C++
  default — hardware ray tracing was never active. Ini table: `r.RayTracing=False` and
  `r.Lumen.HardwareRayTracing=False`, VERIFIED.
- `real_builds`: new Round 3 record, including the `-unattended` behaviour.
- Marked "not used by the shell since Round 3": `FStandaloneCompositeFont` and the composite-font `FSlateFontInfo`
  constructor. Nothing was deleted.
- Counts now: 784 / 354 / 19 = 1157 members, 40 cvars, 60 ini lines, 218 types.

## 2. Stub and lint changes
- `gen_stubs.py`: new header `UObject/GCObject.h` (`FGCObject` abstract with `AddReferencedObjects` and
  `GetReferencerName` pure virtual); `Fonts/CompositeFont.h` includes it and `FStandaloneCompositeFont` overrides
  both; `EFontCacheType` generated into `Engine/Font.h`; the Slate `FCanvasTextItem` overload removed from
  `REQUIRES_GUARDED` because the HUD now calls it directly.
- Handwritten stubs: `ObjectMacros.h` defines `EObjectFlags` with only `RF_NoFlags` and `RF_Transient`;
  `NewObject` takes exactly `(Outer, Name, Flags = RF_NoFlags)`. Nothing catch-all was added.
- `selftest.sh`: fixed the stale anchor of `deprecated-engine-api`; new cases `newobject-wrong-arguments`,
  `newobject-too-many-arguments`, `font-object-constructor-wrong-type`.
- No lint code change was needed: the ini errors went away once the facts had the two lines.

## 3. Python changes and tests (59 → 70)
- Fake `unreal`: public `MaterialInstanceConstant` (its `base_property_overrides` comes back as a copy; the int
  flags are reachable only through get/set_editor_property); imported instances start with 262144 / 38010881, one
  per glTF material under `<id>/<id>/Materials/`; new `MaterialInstanceBasePropertyOverrides` struct and
  `MaterialEditingLibrary.update_material_instance` with failure injection; recorders for loads, updates and
  writes to engine content.
- 11 new tests (`InstancingTests`): layout and parent; flags set on first import; no change on the second run;
  only `/Game/` touched; one failing material does not stop the others; state mark handling; an engine without
  `MaterialInstanceConstant` is tolerated.
- The static check now also catches `getattr(unreal, "X")` names against the facts.
- **Package bug found by a test, fixed minimally:** `importer.py` wrote the flags back before
  `update_material_instance`; if the update raised, the instance looked fixed and nothing ever retried it. It now
  puts the original struct back on failure.
- `importer.instancing_pass()` returns `(changed, complete)`; `runner._allow_instancing` stores
  `"instancing_done": <mesh path>` in the mesh's `Saved/SunturnImportState.json` record and skips marked meshes.

## 4. Shell change (Turkish-first dial)
- `SunturnProbeSky.cpp`: new `NameTr` field in `FMoodKey`; Turkish names (gece, mavi saat, şafak, sabah, öğle,
  altın saat, alacakaranlık); new `MoodNameTr()`. `SunturnProbeUi.cpp:210` draws it on the dial.
  `SunturnDiagnostics.cpp`: the F1 hour line keeps the English name in brackets.
- hand.ttf has ş/ğ/ı/ö; "alacakaranlık" measures 124 px at 26 px, inside the 200 px dial.
- **Not built by the real engine yet.**

## 5. What the agent saw in the five round-3 pictures (next to `previews/assets/cal/cal_scene_expected.jpg`)
- Matches the reference: board, axes and cube row positions; red/green/blue axes; checkered, labelled cubes;
  exactly 4 cubes visible (z = −3, 0, 4, 12; z = 40 is behind the board in the reference too); all text crisp TTF;
  stand-ins have colour.
- Still off: depth of field strongly blurs everything behind the board; golden hour is a dim red-brown scene with
  near-black crowns; blue hour only slightly lighter than night; night has no stars and the emissive square is white
  with almost no bloom; dawn is a murky pink-violet haze; the "Kalite / Quality" line overlaps the right end of the
  title plate in all five.
- Written up in `docs/SHELL_PROBE_STATUS.md` §6b, together with the standing rule "catch the Linux gate up after
  every PC round".

## Not verified
- Nothing Unreal-side ran here. The shell change and the Python changes (flag roll-back, state mark) are not
  built or run on the real engine yet.
- `FGCObject`'s pure virtuals, the `EFontCacheType` underlying type, `EObjectFlags` living in `ObjectMacros.h`,
  the `RF_Transient` value and `UMeshComponent::GetNumMaterials` being an override are KNOWN, not quoted.
- `SunturnHUD.cpp:10` still has a stale comment "// FStandaloneCompositeFont".
