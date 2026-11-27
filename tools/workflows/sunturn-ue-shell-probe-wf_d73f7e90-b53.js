export const meta = {
  name: 'sunturn-ue-shell-probe',
  description: 'Verified Unreal API facts, UE5 project scaffold with a self-diagnosing shell probe, editor import script, calibration assets, mock compile and adversarial review',
  phases: [
    { title: 'Facts', detail: 'verify the engine API surface against Epic reference; build calibration assets', model: 'opus' },
    { title: 'Scaffold', detail: 'UE5 project + shell probe (C++) and editor import script (Python)', model: 'opus' },
    { title: 'Verify', detail: 'stub-header mock compile and three adversarial reviews', model: 'opus' },
    { title: 'Fix', detail: 'apply confirmed findings, re-verify', model: 'opus' },
  ],
}

const REPO = '/home/user/myfirst2dgame'

const PREAMBLE = `
You are a senior Unreal Engine 5 engineer on SUNTURN (Gündöndü), a cozy 2.5D side-scrolling adventure shipping as
a UE5 C++ project. CRITICAL CONTEXT: Unreal Engine cannot be installed or run on this machine. The project owner
(a beginner, Turkish-speaking, on Windows) will compile and run it on their PC. Nothing you write for Unreal can be
compiled or executed here, so every mistake costs a slow human round-trip. Precision and conservatism beat
cleverness. If you are not sure an engine API exists with that exact name and signature, do not use it — find a
verified alternative.

FIRST read in full: ${REPO}/docs/TECH_SPEC.md (binding), then ${REPO}/docs/GAME_BIBLE.md and
${REPO}/docs/ART_DIRECTION.md for context. Obey TECH_SPEC §11 working agreements: write only inside the
directories named in your task, never run state-changing git commands, report honestly what you verified.
`

// ---------------------------------------------------------------- Facts
const FACTS_PROMPT = PREAMBLE + `
## Your task: build the verified API reference the whole Unreal shell will be written against

Produce:
  1. ${REPO}/docs/UE_API_FACTS.md   — human-readable reference (long is fine; organised and precise)
  2. ${REPO}/docs/ue_api_facts.json — machine-readable version (see format below) used to generate stub headers

### Sources
(a) Epic's Unreal Python API reference is static HTML and reachable with curl, e.g.
    https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MaterialEditingLibrary
    (currently documents UE 5.8). Each class page lists properties, methods, base classes and the C++ module and
    header file. Python names mirror the reflected C++ names: a UPROPERTY FogDensity is fog_density, a bool
    bEnableVolumetricFog is enable_volumetric_fog (verify the exact spelling each time), a BlueprintCallable
    UFUNCTION SetFogDensity is set_fog_density. Beware ScriptName/K2_ renames (K2_SetWorldLocation appears as
    set_world_location; the plain C++ SetWorldLocation overload is what C++ code calls).
    Download the pages you need into /tmp/sunturn-apifacts/ and extract with a small parser script (keep the
    script in /tmp, not in the repo). Work out the index / URL pattern for classes, structs and enums yourself.
    Be polite: fetch each page once, cache on disk, small pauses.
(b) Your own knowledge of the Unreal C++ API for things that are not reflected (templates, core types, macros,
    non-UFUNCTION methods, build system). Prefer API that has been stable since UE 4.2x through UE 5.8.
The C++ API reference pages on dev.epicgames.com are behind a JavaScript challenge and the engine source is
private — do not waste time on them.

### Confidence labels (use on every item)
VERIFIED  — name seen in the Python reference (give the python name you matched)
KNOWN     — non-reflected but long-stable and you are highly confident of the exact signature
UNSURE    — anything else: document a safer alternative or a runtime-discovery strategy; shell code must not
            depend on UNSURE items without a fallback
Also record version notes wherever something changed between UE 5.3 and 5.8 (renames, deprecations, type changes
such as FVector2D to FVector2f, float to double).

### Coverage (the engine surface the shell and the editor script will touch)
Runtime C++ (for each: header include path, module, base class, the members we will call with exact C++ names,
parameter lists and units):
- Core: FString, FName, FText basics; UTF8_TO_TCHAR / TCHAR_TO_UTF8; FPaths (ProjectDir, ProjectContentDir,
  ProjectSavedDir, ConvertRelativePathToFull); FFileHelper (LoadFileToString, SaveStringToFile incl. UTF-8
  encoding option); IFileManager / IPlatformFile existence checks and directory creation; FCommandLine and
  FParse::Param / FParse::Value; FDateTime::Now; UE_LOG with a custom log category; FMath; TArray, TMap, TSet,
  TObjectPtr, TWeakObjectPtr; FVector, FVector2D, FRotator, FQuat, FTransform, FLinearColor, FColor.
- Json module: FJsonObject, FJsonValue, FJsonSerializer, TJsonReaderFactory, TJsonWriterFactory.
- UObject / framework: UCLASS / GENERATED_BODY / UPROPERTY rules; AActor (constructor subobjects,
  CreateDefaultSubobject, SetRootComponent, PrimaryActorTick, BeginPlay, Tick, EndPlay); NewObject for runtime
  components + RegisterComponent + AttachToComponent rules; UWorld::SpawnActor and FActorSpawnParameters;
  AGameModeBase (class defaults, StartPlay); APlayerController (IsInputKeyDown, WasInputKeyJustPressed,
  GetInputAnalogKeyState, GetMousePosition, SetViewTarget / SetViewTargetWithBlend, SetInputMode,
  bShowMouseCursor, ConsoleCommand, GetViewportSize); EKeys names for keyboard, mouse wheel and gamepad;
  AHUD (DrawHUD, Canvas member) and UCanvas (SizeX/SizeY, DrawItem, K2_DrawTexture etc.), FCanvasTextItem,
  FCanvasTileItem, FCanvasLineItem, FCanvasBoxItem, blend modes; FSlateFontInfo constructed from a TTF file path
  (legacy font-name constructor) and its LetterSpacing; measuring text; UGameplayStatics (GetPlayerController,
  PlaySound2D, SpawnSound2D, SpawnSoundAtLocation, GetRealTimeSeconds); UGameUserSettings scalability API;
  UKismetSystemLibrary::ExecuteConsoleCommand / QuitGame; GEngine->AddOnScreenDebugMessage; FApp / FEngineVersion.
- Scene: USceneComponent (SetWorldLocationAndRotation, SetWorldTransform, SetRelativeTransform, SetVisibility,
  SetMobility, SetHiddenInGame); UStaticMeshComponent (SetStaticMesh, SetMaterial, CreateDynamicMaterialInstance,
  SetCastShadow, SetCollisionEnabled, GetMaterialSlotNames, GetNumMaterials, bounds scale);
  UInstancedStaticMeshComponent (AddInstance, AddInstances, UpdateInstanceTransform, BatchUpdateInstancesTransforms,
  ClearInstances, GetInstanceCount, MarkRenderStateDirty, per-instance custom data);
  UStaticMesh (GetStaticMaterials, GetBounds, GetMaterialIndex); UMaterialInterface;
  UMaterialInstanceDynamic (Create, SetScalarParameterValue, SetVectorParameterValue, SetTextureParameterValue,
  GetAllScalarParameterInfo / GetAllVectorParameterInfo / GetAllTextureParameterInfo for runtime discovery);
  LoadObject / StaticLoadObject / FSoftObjectPath::TryLoad; UTexture2D.
- Lighting and atmosphere: ULightComponentBase / ULightComponent (SetIntensity, SetLightColor, SetTemperature,
  bUseTemperature, SetCastShadows, SetVolumetricScatteringIntensity, SetIndirectLightingIntensity),
  UDirectionalLightComponent (atmosphere sun light flag and index, light shaft bloom / occlusion settings,
  dynamic shadow distance, source angle / soft source angle, forward shading priority), ULocalLightComponent
  (IntensityUnits / SetIntensityUnits with ELightUnits, attenuation radius), UPointLightComponent
  (source radius, soft source radius), USpotLightComponent (cone angles), USkyLightComponent (real-time capture,
  SetIntensity, SetLightColor, source type, RecaptureSky, lower hemisphere), USkyAtmosphereComponent (every
  setter we might animate: Rayleigh / Mie scale and colours, absorption, multi-scattering, sky luminance factor,
  height fog contribution, aerial perspective), UExponentialHeightFogComponent (density, height falloff,
  inscattering colour, directional inscattering, start distance, max opacity, volumetric fog enable + scattering
  distribution + albedo + emissive + extinction scale + view distance, second fog data), UVolumetricCloudComponent
  (layer heights, material, how to load the engine default cloud material and whether that path is stable),
  UPostProcessComponent (bUnbound, Settings, blend weight / priority) and FPostProcessSettings (every field with
  its bOverride_ flag we will drive: auto exposure method / bias / min / max / speed, physical-camera exposure
  flag, bloom, depth of field focal distance / f-stop / sensor width / min f-stop / blade count, colour grading
  global saturation / contrast / gamma / gain / offset and shadows / highlights variants, white temperature and
  tint, vignette, film grain, tone curve / filmic settings, ambient occlusion, Lumen final gather quality, motion
  blur amount, WeightedBlendables for post-process materials), UCameraComponent (FieldOfView is horizontal —
  document how to convert from a vertical FOV at a given aspect; aspect ratio constraint; PostProcessSettings;
  PostProcessBlendWeight; projection mode), view target behaviour of an actor with a camera component.
- Audio: UAudioComponent (SetSound, Play, Stop, FadeIn, FadeOut, AdjustVolume, SetVolumeMultiplier,
  SetPitchMultiplier, bIsUISound, bAllowSpatialization, attenuation overrides, IsPlaying, looping behaviour of
  imported USoundWave and how to force looping at runtime), USoundBase, USoundWave.
- Console variables we may set at runtime (names and meaning): r.ScreenPercentage, r.DynamicGlobalIlluminationMethod,
  r.ReflectionMethod, r.Lumen.*, r.Shadow.Virtual.*, r.DepthOfFieldQuality, r.BloomQuality, r.VolumetricFog*,
  r.Tonemapper*, sg.* scalability groups, t.MaxFPS; and how to set them from C++ (IConsoleManager).
Build system and config:
- Templates, with every line justified: .uproject (modules, plugins PythonScriptPlugin and EditorScriptingUtilities,
  empty EngineAssociation behaviour), Target.cs for Game and Editor (BuildSettingsVersion.Latest,
  EngineIncludeOrderVersion.Latest), Build.cs (dependencies, PCHUsageMode.NoPCHs, bUseUnity = false; say exactly
  which warnings are errors under the latest build settings — shadowing, undefined identifiers in #if, format
  string validation in UE_LOG — and any others you know), IMPLEMENT_PRIMARY_GAME_MODULE, module API macro,
  the rule that X.generated.h is the last include, where headers may live when the module has no Public/Private
  folders, how a module can contain plain C++ files that use the std library with exceptions and RTTI disabled.
- Config ini keys for: default maps (/Engine/Maps/Entry), global default game mode, Lumen GI and reflections,
  virtual shadow maps, mesh distance fields, static lighting off, extended luminance range / auto exposure
  defaults, anti-aliasing method, DX12 / SM6, motion blur off, and packaging settings that stage a raw
  directory as non-UFS files. Mark each key VERIFIED / KNOWN / UNSURE.
Editor Python (for the import script):
- Startup: how and when Content/Python/init_unreal.py runs; unreal.register_slate_post_tick_callback /
  unregister; asset registry readiness; unreal.ScopedSlowTask; logging; unreal.Paths; unreal.SystemLibrary
  (engine version); saving packages.
- Import: unreal.AssetImportTask (all properties), AssetToolsHelpers.get_asset_tools().import_asset_tasks,
  how glTF/GLB goes through Interchange and what that means for automated / synchronous behaviour;
  unreal.InterchangeManager scripted API (create_source_data, import_asset / async variants, ImportAssetParameters,
  override pipelines), unreal.InterchangeGenericAssetsPipeline and its mesh / material / texture sub-pipelines
  (the properties that control: combining meshes, collision generation, Nanite, vertex colour handling, normals,
  material import and material instance parents, use source name for asset). Audio import of .wav and .ogg.
  Write two complete alternative import recipes and a verification recipe that does not assume asset names.
- Discovery: AssetRegistry (get_assets_by_path, AssetData fields in UE 5.1+ such as asset_class_path), 
  EditorAssetLibrary (does_asset_exist, list_assets, load_asset, save_asset, delete, make_directory),
  StaticMesh python API (bounds, static_materials / material slot names), StaticMeshEditorSubsystem.
- Materials: MaterialFactoryNew, MaterialInstanceConstantFactoryNew, AssetTools.create_asset,
  MaterialEditingLibrary (create_material_expression, connect_material_expressions, connect_material_property,
  recompile_material, set_material_instance_*), unreal.Material properties (blend_mode, shading_model, two_sided,
  material_domain, blendable location for post-process), the MaterialExpression classes we need with their
  input / output pin names (Custom incl. how to add inputs and set code and output type, Time, Constant,
  Constant3Vector, ScalarParameter, VectorParameter, TextureSampleParameter2D, TextureCoordinate, VertexColor,
  WorldPosition, CameraPositionWS, ObjectPositionWS, PerInstanceRandom, SceneTexture and its scene_texture_id
  enum, ScreenPosition, Multiply, Add, Subtract, LinearInterpolate, Sine, Panner, Fresnel, DepthFade, Noise,
  ComponentMask, AppendVector, OneMinus, Saturate, Power), and the MaterialProperty enum names.
  Explain the known trick for reading SceneTexture in a Custom node of a post-process material.
- Epic's glTF material instances created by Interchange: what you know about their parent material paths and
  parameter names (base colour, emissive, emissive strength, roughness, metallic, alpha cutoff). This cannot be
  verified here — label it UNSURE and specify the runtime discovery the shell must do instead.

### JSON format (docs/ue_api_facts.json)
{ "engine_docs_version": "5.8",
  "classes": [ { "name": "UExponentialHeightFogComponent", "kind": "class|struct|enum|namespace",
                 "module": "Engine", "include": "Components/ExponentialHeightFogComponent.h", "base": "USceneComponent",
                 "members": [ { "cpp": "void SetFogDensity(float Value)", "name": "SetFogDensity",
                                "kind": "method|property|enumerator|static", "type": "float",
                                "python": "set_fog_density", "confidence": "VERIFIED", "note": "" } ] } ],
  "cvars": [ ... ], "ini_keys": [ ... ] }
Every member the shell is allowed to use must appear here; the stub headers for the mock compile are generated
from this file, so a member missing here will fail the mock compile.

### Quality bar
- Spot-check yourself: for at least 40 members spread across classes, re-open the downloaded page and confirm
  the spelling. List the spot-checks at the end of the MD.
- Write a section "Things that look right but are wrong" with at least 15 concrete traps relevant to this
  project (e.g. FieldOfView is horizontal; bool property prefixes; FVector is double precision in UE5; UE_LOG
  format strings need *FString and exact integer types; GENERATED_BODY access level; components created at
  runtime need RegisterComponent; SetMobility before attachment; MIDs must be kept in UPROPERTY fields; etc.).
- Only write inside ${REPO}/docs/ (the two files above) and /tmp/sunturn-apifacts/.

Final answer: a short summary (what is covered, counts per confidence label, the riskiest UNSURE items and your
recommended fallback for each).
`

// ---------------------------------------------------------------- Calibration assets
const CALIB_PROMPT = `
You are a technical artist on SUNTURN (Gündöndü), a UE5 game whose art is generated with Blender Python.
FIRST read in full ${REPO}/docs/TECH_SPEC.md (binding; especially §2 environment, §3 coordinates, §6.1 mesh
asset contract, §11 working agreements) and skim ${REPO}/docs/ART_DIRECTION.md.

## Your task: the CALIBRATION asset set
Unreal cannot run here; the owner will send us one screenshot of a calibration scene so we can diagnose axis,
scale, colour, alpha, emissive and material problems of the glTF import in one round. Build these assets with
bpy (/opt/sunturn/venv/bin/python, Blender 5.3 — its API differs from 4.x in places; inspect instead of guessing):

1. cal_board — a free-standing sign board, 2.0 m wide x 1.5 m tall x 0.10 m thick on two short feet, origin on
   the ground at the footprint centre, FRONT facing -Y in Blender. Materials (names matter, see §6.1):
   - "opaque": one baked 1024x1024 base-colour texture (and a metallic-roughness texture, needed here) covering:
     FRONT face: large readable text "ÖN · FRONT" and a line of Turkish glyphs "ğ ü ş ı ö ç İ Ğ Ü Ş Ö Ç";
       an arrow labelled "+X  SAĞ / RIGHT" pointing toward +X; an arrow labelled "+Y  YUKARI / UP" pointing up;
       a ruler along the bottom edge with ticks every 10 cm and labels every 50 cm (0 at the board centre);
       a six-patch colour chart with their sRGB hex codes printed under each patch
       (#FF0000 #00FF00 #0000FF #808080 #E0A040 #283C78) and a ten-step grey ramp from 0 % to 100 %;
       a row of roughness patches (0.1, 0.5, 0.9) and one metallic brass patch, labelled.
     BACK face: large text "ARKA · BACK" (must read correctly when seen from behind).
   - "emit_test": a 20 cm square on the front, emissive warm white, KHR_materials_emissive_strength = 10, label
     next to it in the texture "EMIT 10".
   - "foliage": a 30 cm leaf-shaped card standing on the top edge: alphaMode MASK (cutoff 0.5), doubleSided,
     green leaf painted in its texture with transparent surroundings.
2. cal_axes — an axis gizmo at true scale: a 10 cm grey cube at the origin and three 1 m arrows with cone tips:
   red along scene +X (right), green along scene +Y (up), blue along scene +Z (depth, AWAY from the camera, i.e.
   Blender +Y). Single material "opaque" with a small baked colour texture. Origin at the cube centre on the
   ground plane (cube sits on the ground).
3. cal_stairs — a depth staircase to judge depth of field and fog: five 0.5 m cubes with large baked numerals
   1–5 on their fronts, to be instanced at different depths by the scene (so: ONE cube asset whose texture shows a
   checker plus the text "1 m" scale bar is enough; name it cal_cube). Material "opaque".

Use PIL to paint the textures (pick a font that contains the Turkish glyphs — download an OFL TTF such as Noto
Sans or DejaVu from raw.githubusercontent.com if the system has none; keep the font file out of the repo).

Export each asset per TECH_SPEC §6.1 to ${REPO}/Sunturn/SourceAssets/meshes/cal/<assetId>.glb with a sidecar
<assetId>.asset.json next to it (bounds in scene space metres, triangle count, material slots, category
"calibration"). Then VERIFY by importing every .glb into a fresh scene and (a) checking programmatically: exactly
one mesh, mesh name equals the asset id, no vertex colour attribute, material names, texture sizes, front
direction, bounds; (b) rendering previews with Cycles (CPU, 2 threads, <= 64 samples) to
${REPO}/previews/assets/cal/<assetId>.jpg and LOOKING at them with the Read tool: the text must be crisp and
un-mirrored, arrows must point where the labels say, the leaf must be cut out, the emissive must glow.
Render one extra image previews/assets/cal/cal_scene_expected.jpg showing the three assets arranged exactly as the
Unreal probe will place them (board at scene (0, 0, 3), axes at scene (-2.5, 0, 0), cubes at scene x = 2.5 and
depths z = -3, 0, 4, 12, 40) through the game camera of TECH_SPEC §8 — this is the reference picture the owner's
screenshot will be compared with.

Keep the generator script at ${REPO}/pipeline/assets/cal/build_cal.py (re-runnable, no absolute scratch paths
baked in other than the repo root derived from __file__). Write only inside:
${REPO}/pipeline/assets/cal/, ${REPO}/Sunturn/SourceAssets/meshes/cal/, ${REPO}/previews/assets/cal/, /tmp/sunturn-cal/.
No state-changing git commands.

Final answer: list of files, triangle counts and file sizes, exactly what you verified programmatically and what
you saw in each preview, and any Blender 5.3 glTF exporter quirks future artists must know (exact operator
arguments that worked).
`

// ---------------------------------------------------------------- Scaffold C++
const CPP_PROMPT = PREAMBLE + `
Then read ${REPO}/docs/UE_API_FACTS.md and ${REPO}/docs/ue_api_facts.json completely. They are the verified API
surface. You may use ONLY engine API listed there as VERIFIED or KNOWN. If you need something that is missing,
verify it yourself against Epic's Python reference (curl works on
https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/<Name>), add it to both facts files
with the right label, and only then use it. UNSURE items require a fallback path in code.

## Your task: the UE5 project scaffold and the SHELL PROBE
The portable game core does not exist yet (another team is writing it). You build the Unreal project and the
long-lived shell subsystems, driven for now by a small self-contained "probe" so the owner can compile and run
something today and send back diagnostics. The probe exercises exactly the engine features the final game will
use. Later the probe's driver is replaced by the core's FrameView; the subsystems you write stay.

### Deliver (write only inside ${REPO}/Sunturn/ except SourceAssets/ and Content/Python/, which belong to others)
1. Project files: Sunturn/Sunturn.uproject; Source/Sunturn.Target.cs; Source/SunturnEditor.Target.cs;
   Source/Sunturn/Sunturn.Build.cs; Config/DefaultEngine.ini, DefaultGame.ini, DefaultInput.ini (minimal),
   DefaultEditor.ini only if needed. Follow TECH_SPEC §9.1 and §9.5 and the templates in UE_API_FACTS.md.
   The Core folder (Source/Sunturn/Core/) will later hold portable std-only C++ — make sure Build.cs settings
   allow that (no PCH, no unity, std headers fine). Do not put anything in Core/.
2. Shell code in Source/Sunturn/Shell/ (suggested files; keep each class small and single-purpose):
   - SunturnModule.cpp               module implementation + log category (LogSunturn)
   - SunturnGameMode.h/.cpp          class defaults; spawns the director in StartPlay
   - SunturnPlayerController.h/.cpp  polls keys/gamepad into a plain FSunturnInput struct (TECH_SPEC §9.2); no
                                     input assets, no ini mappings
   - SunturnSpace.h                  the ONLY place that converts scene space S to Unreal space (TECH_SPEC §3):
                                     position, quaternion, scale, yaw, and vertical-to-horizontal FOV
   - SunturnAssetLibrary.h/.cpp      reads Content/Sunturn/Data/gen_manifest.json with the Json module (format
                                     below), resolves asset id -> UStaticMesh / USoundBase with fallbacks (manifest
                                     path, then the convention /Game/Sunturn/Gen/Meshes/<id>/<id>, then an engine
                                     basic-shape placeholder), keeps everything alive via UPROPERTY, counts hits
                                     and misses, lists material slot names and discovers material parameter names
   - SunturnSkyRig.h/.cpp            an actor component (or a plain helper owned by the director — choose the
                                     safest) that creates and owns: sun and moon directional lights, sky
                                     atmosphere, sky light with real-time capture, exponential height fog with
                                     volumetric fog, optional volumetric cloud (only if the default cloud
                                     material loads), an unbound post-process component. One function
                                     Apply(const FSunturnSkyState&) sets everything every frame. FSunturnSkyState
                                     mirrors FrameView.sky from TECH_SPEC §4.2 with the units of §7.
   - SunturnScenery.h/.cpp           static placements as one UInstancedStaticMeshComponent per asset; dynamic
                                     props as individual components addressed by stable id; local lights
                                     (point / spot in candela) addressed by stable id
   - SunturnCameraRig.h/.cpp         camera component driven by position / look-at / vertical FOV / focus
                                     distance / f-stop / sensor width (TECH_SPEC §8), becomes the view target
   - SunturnHUD.h/.cpp               AHUD that renders a UI draw list (rect, rounded rect approximated, line,
                                     arc approximated by segments, image, text with font id / size / colour /
                                     alignment / letter spacing) expressed in a virtual 1920x1080 canvas, scaled
                                     with letterboxing to the real viewport; fonts loaded from TTF files in
                                     Content/Sunturn/Data/fonts via Slate font info; falls back to the engine
                                     font if a TTF is missing
   - SunturnDiagnostics.h/.cpp       F1 overlay text, F9 report writer (TECH_SPEC §9.3 item 4)
   - SunturnDirector.h/.cpp          the actor that owns all of the above and ticks them
   - SunturnProbe.h/.cpp             the temporary driver: builds the probe scene and produces the per-frame
                                     state that the core will later produce
3. Fonts: download OFL fonts with full Turkish coverage as static TTF files into Content/Sunturn/Data/fonts/
   with their licence texts: title.ttf (an elegant display serif, e.g. Cormorant Garamond SemiBold), ui.ttf
   (a friendly sans, e.g. Nunito SemiBold), hand.ttf (a handwriting face, e.g. Patrick Hand or Caveat).
   raw.githubusercontent.com/google/fonts works with curl. If only a variable font exists, instance it to a
   static TTF with fontTools (/opt/sunturn/venv/bin/python). Verify with fontTools that every one of
   ğ ü ş ı ö ç İ Ğ Ü Ş Ö Ç â î û and the punctuation · — … is present; keep the files reasonably small.
4. A plain data file Content/Sunturn/Data/probe.json (the probe scene description: the placements listed below),
   read at runtime with the Json module, to prove file loading from the content directory works.

### The probe scene (everything in scene space S, converted only through SunturnSpace.h)
- Sky rig driven by a small built-in mood table over 24 hours (dawn, morning, noon, golden hour, dusk, blue
  hour, night) interpolated smoothly; sun on a tilted arc that reads well in side view; moon opposite; values per
  TECH_SPEC §7 (sun 10 lux at noon, auto exposure with a narrow clamp and a per-mood bias, exposure never black
  or blown out). Tab + A/D (or mouse wheel, or gamepad LB/RB) turns the hour continuously through 24 h.
- Ground: a large engine plane with a tinted dynamic material instance; a strip marking the walking path.
- Stand-ins from engine basic shapes: a capsule-ish "Lale" (1.25 m) that walks with A/D (Shift = hurry) along X,
  a small "Lokum" sphere following with lag and carrying a 12 cd warm point light, a lantern post with a 20 cd
  light that fades in at dusk, rows of shapes in each depth layer (fore, play, near, mid, far) to show depth of
  field and fog, one emissive stand-in if any emissive-capable engine material is VERIFIED/KNOWN (else skip).
- Calibration assets if the manifest has them: cal_board at S(0, 0, 3) yaw 0, cal_axes at S(-2.5, 0, 0),
  cal_cube at x = 2.5 and depths z = -3, 0, 4, 12, 40. If missing, engine-shape placeholders with a visible
  on-screen note that the import has not run (TECH_SPEC §9.3 items 1–2, messages in Turkish first, then English).
- Camera per TECH_SPEC §8 following the stand-in with damping and look-ahead.
- HUD via the draw list: a title card "SUNTURN · GÜNDÖNDÜ" in the title font with wide letter spacing, the line
  of Turkish test glyphs, the hour as an arc with a sun/moon dot, a colour-bar strip (pure R, G, B, mid grey,
  marigold #E0A040, indigo #283C78 with hex labels), key help in Turkish, and the F1 overlay (fps, engine
  version, hour, manifest summary, missing asset count, last log lines).
- Keys: F1 overlay, F2 cycle quality (scalability levels and Lumen on/off), F5 reload probe.json and manifest,
  F9 write Saved/SunturnDiagnostics.txt. Command line: -SunturnSafe, -SunturnHour=<h>.

### gen_manifest.json (written by the editor import script, read by SunturnAssetLibrary)
{ "version": 1, "engine_version": "5.x.y", "generated_at": "ISO time",
  "meshes": { "<assetId>": { "path": "/Game/Sunturn/Gen/Meshes/<assetId>/<Name>.<Name>",
                             "slots": ["opaque","emit_window"], "bounds_cm": [minx,miny,minz,maxx,maxy,maxz] } },
  "audio":  { "<id>": { "path": "/Game/Sunturn/Gen/Audio/<...>.<...>" } },
  "enhancements": { "<name>": { "ok": true, "path": "/Game/Sunturn/Gen/Materials/..." } },
  "errors": [ "..." ] }

### Rules that matter because nobody can compile this for you
- Every .cpp includes exactly the headers it needs (NoPCHs, non-unity): CoreMinimal.h first where appropriate,
  own header first in its .cpp, X.generated.h last in headers. No monolithic Engine.h.
- No variable shadowing anywhere (it is a hard error). UE_LOG format strings must match argument types exactly.
- Hold every UObject you create or load in a UPROPERTY field or a registered component. Null-check everything
  that comes from loading. Never dereference GEngine / GetWorld() results without checks.
- Components created outside constructors: NewObject with the actor as outer, set mobility, attach, register.
- Keep C++ plain: no lambdas capturing UObjects in delegates, no async, no timers, no subsystems, no interfaces,
  no templates of your own, no macros of your own. Tick-driven and explicit.
- Deprecated API is forbidden where a non-deprecated equivalent has existed since UE 5.3.
- Windows paths may contain non-ASCII characters (the owner's user name may contain Turkish letters).
- Comment the non-obvious. The owner is a beginner who will read this code.

### Self-review before you finish (mandatory, write the results into your final answer)
Go through every file again, line by line, as if you were the MSVC compiler and then the Unreal Header Tool:
list each engine symbol you used with the header you included for it and its label in the facts file.
Then go through as the engine at runtime: what is the first frame? who creates what, in which order, what if
the player controller does not exist yet, what if the manifest is missing, what if a font is missing?

Final answer: files written, the symbol table summary (count per confidence label), every UNSURE dependency with
its fallback, and the three things you think are most likely to fail on the owner's machine and why.
`

// ---------------------------------------------------------------- Setup Python
const PY_PROMPT = PREAMBLE + `
Then read ${REPO}/docs/UE_API_FACTS.md and ${REPO}/docs/ue_api_facts.json completely (the Editor Python sections
are yours). Use only API listed there; when you need more, verify it against Epic's Python reference with curl
(https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/<Name>) and add it to the facts files.

## Your task: the editor-time setup package (TECH_SPEC §9.4), version 1
It runs inside the Unreal Editor's Python (3.11-ish; stdlib only — no pip packages) on the owner's Windows PC.
You cannot run Unreal here, so you ALSO build a fake unreal module and tests that exercise your logic end to end
in normal CPython.

### Deliver
A. ${REPO}/Sunturn/Content/Python/init_unreal.py — tiny, cannot fail: wraps everything in try/except, schedules
   the setup after the editor has finished loading (post-tick callback; wait for the asset registry), returns
   immediately. If the setup package fails to import, it logs clearly and does nothing else.
B. ${REPO}/Sunturn/Content/Python/sunturn_setup/ — the package:
   - config.py     paths (project dir, SourceAssets, Content/Sunturn/Data, Saved/Logs), content roots, version
   - log.py        logger that writes Saved/Logs/SunturnSetup.log (UTF-8) and unreal.log / log_warning / log_error
   - scan.py       walks SourceAssets/meshes/**/*.glb and SourceAssets/audio/**/*.(wav|ogg), sha1 per file,
                   compares with Saved/SunturnImportState.json so only new / changed files are (re)imported
   - importer.py   imports ONE mesh into /Game/Sunturn/Gen/Meshes/<assetId>/ and ONE sound into
                   /Game/Sunturn/Gen/Audio/ using automated import; at least two strategies for meshes
                   (AssetImportTask through AssetTools, and the Interchange scripted API), chosen and retried
                   defensively; handles asynchronous completion by polling across ticks with a timeout; never
                   opens a dialog; never assumes the created asset names
   - discover.py   finds what was actually created (asset registry by path and class), reads static-mesh
                   bounds and material slot names, and builds the manifest entries
   - manifest.py   writes Content/Sunturn/Data/gen_manifest.json atomically (format below), merges with the
                   previous manifest, records errors
   - materials.py  the enhancement layer scaffold: a registry of optional materials, each built by its own
                   function wrapped so that a failure is recorded in the manifest and nothing else breaks.
                   Implement the first, simplest enhancement for real now: "glow" — an unlit additive
                   translucent material with a colour parameter, an intensity parameter and a soft radial
                   falloff from UVs, and "tint_opaque" — a lit opaque material with a base-colour parameter
                   and a roughness parameter. Leave documented stubs (not created, reported as "not built yet")
                   for wind foliage, water, sky dome, particles and painterly post.
   - runner.py     the tick-driven state machine: scan -> import in small batches (a few assets per tick,
                   progress via ScopedSlowTask or log lines) -> discover -> manifest -> materials -> save ->
                   summary line "Sunturn setup finished: N meshes, M sounds, K errors". Public entry points:
                   start(force=False), status(). Re-running is always safe (idempotent).
   - __init__.py   exposes run(force=False) so the owner can type in the editor Python console:
                   import sunturn_setup; sunturn_setup.run(force=True)
C. ${REPO}/pipeline/tests/fake_unreal/unreal.py — a fake module implementing the subset of the API you use, with
   a simulated asset registry and content tree, simulated ASYNC import completion (assets appear some ticks
   later), simulated failures (a strategy that raises, an import that never completes, a file that produces no
   static mesh, names that differ from the file name), simulated Windows project paths containing non-ASCII
   characters and spaces, and a tick pump that calls registered post-tick callbacks.
   The fake must be STRICT: accessing an attribute, class, method or editor property that is not explicitly
   implemented raises AttributeError, and each implemented name carries a comment with the facts-file entry that
   justifies it. This way the tests fail if the package uses API that is not in the verified facts.
D. ${REPO}/pipeline/tests/test_setup.py — runnable with /opt/sunturn/venv/bin/python -m pytest or plain python:
   end-to-end happy path over the real calibration assets in Sunturn/SourceAssets/meshes/cal/ (produced by a
   colleague; if they are not there yet, create temporary dummy .glb files in a temp dir), incremental re-run
   (nothing re-imported), changed file re-import, each failure mode above, manifest schema check, log file
   written, init_unreal.py never raising. All tests must pass.
E. ${REPO}/docs/SETUP_SCRIPT.md — short: what the script does, how the owner re-runs it, where the log is, how
   to read the manifest, how to add a new enhancement material.

### gen_manifest.json format (shared with the C++ shell — do not change it)
{ "version": 1, "engine_version": "5.x.y", "generated_at": "ISO time",
  "meshes": { "<assetId>": { "path": "/Game/Sunturn/Gen/Meshes/<assetId>/<Name>.<Name>",
                             "slots": ["opaque","emit_window"], "bounds_cm": [minx,miny,minz,maxx,maxy,maxz] } },
  "audio":  { "<id>": { "path": "/Game/Sunturn/Gen/Audio/<...>.<...>" } },
  "enhancements": { "<name>": { "ok": true, "path": "/Game/Sunturn/Gen/Materials/..." } },
  "errors": [ "..." ] }
The asset id is the .glb file name without extension. The audio id is the file name without extension.

### Style
- Defensive everywhere: every engine call in try/except with a precise log line; verify by reading back.
- Stdlib only. Python 3.9-compatible syntax (no match statements, no PEP 604 unions in annotations at runtime).
- Explicit UTF-8 for every file read/write. Never rely on the current working directory. Windows-safe paths.
- No blocking loops waiting for the engine; all waiting happens across ticks.
- Mesh import settings to aim for when the API allows (each optional, each wrapped): do not combine meshes,
  no collision generation, no Nanite, keep imported normals, import materials and textures, do not import
  vertex colours as anything that tints the material.
- Comment the non-obvious. The owner is a beginner.

Write only inside: ${REPO}/Sunturn/Content/Python/, ${REPO}/pipeline/tests/, ${REPO}/docs/SETUP_SCRIPT.md,
the two facts files (additions only), /tmp/sunturn-setup/.

Final answer: files written, test results (paste the summary line), the list of unreal API names used with their
facts labels, and the three most likely real-world failure points on the owner's machine with what the log will
show in each case.
`

// ---------------------------------------------------------------- Stubs / mock compile
const STUBS_PROMPT = PREAMBLE + `
Then read ${REPO}/docs/UE_API_FACTS.md and ${REPO}/docs/ue_api_facts.json, and every file under
${REPO}/Sunturn/Source/ and ${REPO}/Sunturn/Config/ and ${REPO}/Sunturn/Sunturn.uproject.

## Your task: the MOCK COMPILE harness
We cannot compile against Unreal. The next best thing: a set of stub headers that declare exactly the engine API
recorded in ue_api_facts.json (and nothing else), and a script that syntax-checks every shell .cpp against them
with clang. If the shell uses a symbol that is not in the verified facts, or uses one with a wrong signature,
or forgets an include, the mock compile fails. That is the point.

### Deliver (write only inside ${REPO}/native/ue_stubs/ and ${REPO}/native/mock_compile.sh and /tmp/sunturn-stubs/)
1. native/ue_stubs/gen_stubs.py — generates the stub include tree from docs/ue_api_facts.json into
   native/ue_stubs/include/ at the SAME include paths Unreal uses (CoreMinimal.h, Components/StaticMeshComponent.h,
   GameFramework/HUD.h, Engine/Canvas.h, Dom/JsonObject.h, ...). Hand-written support code that cannot be derived
   from the JSON (TArray / TMap / TSet / TObjectPtr / TSharedPtr templates, FString with operator* and Printf,
   TEXT, UE_LOG and log category macros with printf-format checking via a format attribute where possible,
   UCLASS / UPROPERTY / UFUNCTION / GENERATED_BODY as empty macros, Cast, NewObject, CreateDefaultSubobject,
   LoadObject, core math types, FKey / EKeys, delegates if used) lives in native/ue_stubs/handwritten/ and is
   kept MINIMAL and strict: declare only what the facts file lists as VERIFIED or KNOWN. Mirror important
   semantics that catch real bugs: FVector components are double; FVector2D vs FVector2f distinct types;
   FieldOfView float; explicit constructors where Unreal has them; const-correctness; UObject pointers not
   implicitly convertible between unrelated classes; headers do NOT transitively include each other more than
   Unreal's really do (a .cpp that forgets Components/PointLightComponent.h must fail).
   Each stub header starts with a comment naming the facts entries it came from.
2. Auto-generated empty X.generated.h files for every header in the shell that includes one.
3. native/mock_compile.sh — runs clang++ -std=c++20 -fsyntax-only -fno-exceptions -fno-rtti with
   -Wall -Wextra -Wshadow -Wundef -Werror=format -Werror=shadow -Werror=return-type on every .cpp under
   Sunturn/Source/Sunturn/Shell/ (include paths: the stub tree, Sunturn/Source/Sunturn). Prints a per-file
   PASS/FAIL table and exits non-zero on any failure. Also runs a small UHT-ish lint written in Python
   (native/ue_stubs/uht_lint.py): generated.h is the last include; UCLASS classes have GENERATED_BODY; class
   name prefix matches base (A for actors, U for objects, F for structs); UPROPERTY only on supported types;
   no UPROPERTY on std types; every UObject pointer member is a UPROPERTY; the .uproject is valid JSON with
   the module listed; Build.cs dependency modules cover every stub header's module used by the shell
   (map include -> module from the facts JSON); ini files parse.
4. Run it. For every failure decide honestly: is the SHELL wrong (then report it — do NOT edit shell code, a
   colleague will fix it) or are the stubs / facts incomplete? If the facts are incomplete, verify the missing
   API against Epic's Python reference with curl
   (https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/<Name>) before adding it to the
   facts files and regenerating; never add something to the stubs just to make the compile pass.
5. native/ue_stubs/README.md — what this is, what it can and cannot catch, how to run it.

Final answer (structured): the PASS/FAIL table, and a list of findings where the shell is wrong or relies on
unverified API (file, line, what, why, suggested fix), plus the list of facts you added with their evidence.
`

const FINDINGS_SCHEMA = {
  type: 'object',
  properties: {
    summary: { type: 'string' },
    findings: {
      type: 'array',
      items: {
        type: 'object',
        properties: {
          file: { type: 'string' },
          line: { type: 'number' },
          severity: { type: 'string', description: 'blocker (will not compile / will not boot) | major (wrong picture or behaviour) | minor' },
          title: { type: 'string' },
          detail: { type: 'string', description: 'What is wrong, the evidence, and why you are confident' },
          fix: { type: 'string', description: 'Concrete suggested change' },
          confidence: { type: 'string', description: 'high | medium | low' },
        },
        required: ['file', 'severity', 'title', 'detail', 'fix', 'confidence'],
      },
    },
    table: { type: 'string', description: 'Optional PASS/FAIL table or other raw evidence' },
  },
  required: ['summary', 'findings'],
}

const REVIEW_COMMON = PREAMBLE + `
Then read ${REPO}/docs/UE_API_FACTS.md, ${REPO}/docs/ue_api_facts.json, and EVERY file under ${REPO}/Sunturn/
(Source, Config, Content/Python, Sunturn.uproject, Content/Sunturn/Data/probe.json) plus
${REPO}/pipeline/tests/ and ${REPO}/docs/SETUP_SCRIPT.md if present.

You are an ADVERSARIAL REVIEWER. Assume the code is wrong until you have convinced yourself otherwise. Do not
edit any file. Do not report style nits. Report only things that will actually break or visibly misbehave on the
owner's machine, each with evidence. When you doubt an engine API, check Epic's Python reference with curl
(https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/<Name>) before reporting.
Prefer fewer, well-proven findings over many guesses; mark your confidence honestly.
`

const LENSES = [
  {
    key: 'compile',
    prompt: REVIEW_COMMON + `
## Your lens: WILL IT COMPILE AND LINK in real Unreal 5.5–5.8 with MSVC (Visual Studio 2022), UHT and UBT?
Walk every file as the Unreal Header Tool, then as UnrealBuildTool, then as the MSVC compiler, then as the linker:
- .uproject / Target.cs / Build.cs correctness; module name consistency; dependency modules for every include.
- UHT rules: UCLASS/USTRUCT/GENERATED_BODY placement, generated.h last, supported UPROPERTY types, class prefixes,
  API macro, constructors, forward declarations of types used in UPROPERTY/UFUNCTION signatures.
- Includes: with NoPCHs and non-unity every .cpp must include what it uses — list each missing include.
- Signatures: every engine call against the facts files; const-correctness; FVector double vs float narrowing
  (warnings as errors?), FVector2D vs FVector2f, int32 vs size_t, TCHAR conversions, UE_LOG format/argument
  mismatches, shadowed variables (hard error), unused results of nodiscard functions, deprecated API.
- Linker: every declared function defined; no duplicate definitions; static members defined; inline vs not.
- Anything that differs between 5.5, 5.6, 5.7 and 5.8.`,
  },
  {
    key: 'runtime',
    prompt: REVIEW_COMMON + `
## Your lens: WILL IT BOOT AND SHOW THE RIGHT PICTURE on the first Play-in-Editor?
Simulate the engine frame by frame from pressing Play in the empty /Engine/Maps/Entry map:
- Who is spawned when (game mode, controller, HUD, director)? Is anything used before it exists? Is the view
  target set reliably? Does ticking start? Are runtime-created components registered, attached and movable?
  Can anything be garbage-collected while in use? Any null dereference on a missing asset / font / file?
- Scene-space to Unreal conversion (TECH_SPEC §3): verify the maths by hand with concrete vectors and a concrete
  quaternion; verify vertical-to-horizontal FOV conversion; verify the camera really looks along -Y with +X to
  the right and +Z up.
- Lighting units and exposure (TECH_SPEC §7): compute by hand the expected exposure at noon, dusk and night with
  the settings used; could the image be black, blown out or grey? Is the sky light real-time capture set up so
  the sky changes when the sun moves? Are directional lights flagged as atmosphere lights with the right index?
  Is volumetric fog actually enabled by the settings used? Depth-of-field numbers: compute the blur size in
  pixels at the foreground and far layers.
- Input: will polling work in PIE (focus, input mode)? Are "just pressed" semantics correct?
- HUD: virtual-canvas scaling and letterboxing maths at 1920x1080, 2560x1440, 1280x800 and a narrow editor
  viewport; font fallback; UTF-8 text with Turkish characters end to end.
- Failure messaging: with no manifest, with an empty manifest, with a half-finished import.
- Performance foot-guns: per-frame allocations, MarkRenderStateDirty storms, recreating MIDs every frame.`,
  },
  {
    key: 'setup',
    prompt: REVIEW_COMMON + `
## Your lens: WILL THE EDITOR PYTHON SETUP WORK on a real Windows Unreal Editor, first launch, Turkish locale?
- Does init_unreal.py run at the right time and can it ever break or hang editor startup? What happens while
  shaders compile, while the asset registry is still scanning, or if the owner presses Play during the import?
- Check every unreal.* name used against the facts files and Epic's Python reference (curl). Check editor
  property names, enum member names, argument order. The fake unreal module is only as good as its author —
  look for places where the fake is more permissive than the real API (the tests would then prove nothing).
- Interchange glTF import: is it really non-interactive? asynchronous? where do the created assets land and how
  are they named for a file with one mesh, three materials and three textures? Will discovery find the static
  mesh and nothing else? What if Interchange creates a subfolder, or names the mesh after the scene node?
- Paths: backslashes, spaces, non-ASCII user names, long paths, read-only files, the Saved directory not
  existing yet. Encoding of every open(). Locale: any float formatting or parsing that breaks with decimal commas.
- Idempotence and state file corruption. Atomic manifest write on Windows (os.replace semantics).
- Does the manifest written here match, field for field, what SunturnAssetLibrary.cpp reads? Trace one asset id
  from the .glb on disk to the UStaticMesh pointer in C++.
- Materials built with MaterialEditingLibrary: pin names, property enum names, recompile and save sequence.
Also run the Python tests yourself (/opt/sunturn/venv/bin/python -m pytest ${REPO}/pipeline/tests -q) and report.`,
  },
]

function fix_prompt(all_findings_json) {
  return PREAMBLE + `
Then read ${REPO}/docs/UE_API_FACTS.md, ${REPO}/docs/ue_api_facts.json, every file under ${REPO}/Sunturn/
(Source, Config, Content/Python, uproject, Content/Sunturn/Data), ${REPO}/pipeline/tests/ and ${REPO}/native/ue_stubs/.

## Your task: FIX what the verification found, then prove the tree is consistent
Below are findings from a stub-header mock compile and three independent adversarial reviewers (compile lens,
runtime lens, editor-setup lens). They may overlap and some may be wrong.
For EACH finding: check it against the code and the facts (verify engine API against Epic's Python reference with
curl when in doubt: https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/<Name>),
then either fix it properly or reject it with a one-line reason. Fix root causes, not symptoms. Keep the code
conservative and commented. When a fix needs API that is not in the facts files, verify and add it there first,
then regenerate the stubs (native/ue_stubs/gen_stubs.py).

After fixing:
- run native/mock_compile.sh until every shell file passes and the UHT-ish lint is clean;
- run /opt/sunturn/venv/bin/python -m pytest ${REPO}/pipeline/tests -q until green;
- re-read every file you touched once more as the compiler.
You may write inside ${REPO}/Sunturn/ (not SourceAssets/), ${REPO}/native/ue_stubs/, ${REPO}/native/mock_compile.sh,
${REPO}/pipeline/tests/, ${REPO}/docs/UE_API_FACTS.md, ${REPO}/docs/ue_api_facts.json, ${REPO}/docs/SETUP_SCRIPT.md.
No state-changing git commands.

Also write ${REPO}/docs/SHELL_PROBE_STATUS.md: what the probe is, what was verified here and how, the remaining
known risks ranked by likelihood, and exactly what the owner should send back (screenshot of the probe scene,
Saved/SunturnDiagnostics.txt, Saved/Logs/SunturnSetup.log, the first compiler error if the build fails).

FINDINGS (JSON):
${all_findings_json}

Final answer: for each finding: fixed / rejected + one line; final mock-compile table; pytest summary line;
remaining risks.
`
}

// ================================================================= run
phase('Facts')
log('Verifying the Unreal API surface against Epic reference; building calibration assets in parallel')
const [facts, calib] = await parallel([
  () => agent(FACTS_PROMPT, { label: 'facts:ue-api', phase: 'Facts', model: 'opus' }),
  () => agent(CALIB_PROMPT, { label: 'assets:calibration', phase: 'Facts', model: 'opus' }),
])
if (!facts) {
  log('API facts agent failed — stopping, the shell must not be written without verified facts')
  return { ok: false, stage: 'facts', calib }
}

phase('Scaffold')
log('Writing the UE5 project + shell probe (C++) and the editor setup package (Python)')
const [cpp, py] = await parallel([
  () => agent(CPP_PROMPT, { label: 'shell:cpp-probe', phase: 'Scaffold', model: 'opus' }),
  () => agent(PY_PROMPT, { label: 'shell:python-setup', phase: 'Scaffold', model: 'opus' }),
])

phase('Verify')
log('Mock compile against stub headers, then three adversarial reviews')
const stubs = await agent(STUBS_PROMPT, { label: 'verify:mock-compile', phase: 'Verify', model: 'opus', schema: FINDINGS_SCHEMA })
const reviews = await parallel(
  LENSES.map(l => () =>
    agent(l.prompt, { label: `review:${l.key}`, phase: 'Verify', model: 'opus', schema: FINDINGS_SCHEMA })
      .then(r => (r ? { lens: l.key, ...r } : null))
  )
)
const all = []
if (stubs) for (const f of stubs.findings || []) all.push({ source: 'mock-compile', ...f })
for (const r of reviews.filter(Boolean)) for (const f of r.findings || []) all.push({ source: r.lens, ...f })
log(`${all.length} findings collected (${all.filter(f => f.severity === 'blocker').length} blockers)`)

phase('Fix')
const fix = await agent(fix_prompt(JSON.stringify(all, null, 1)), { label: 'fix:apply-findings', phase: 'Fix', model: 'opus' })

return {
  ok: true,
  facts_summary: facts,
  calibration: calib,
  cpp_summary: cpp,
  python_summary: py,
  mock_compile: stubs ? { summary: stubs.summary, table: stubs.table } : null,
  review_summaries: reviews.filter(Boolean).map(r => ({ lens: r.lens, summary: r.summary, count: (r.findings || []).length })),
  findings_total: all.length,
  fix_summary: fix,
}
