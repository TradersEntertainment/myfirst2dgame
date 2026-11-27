# Report: review:runtime (shell verification workflow, step 1)

## Summary

I reviewed whether the shell boots and shows the right picture on the first Play-in-Editor in Unreal 5.8. I read TECH_SPEC sections 3, 7, 8, 9 and 11; every file under Shell/; the three Config ini files; probe.json; the calibration report; and cal_scene_expected.jpg. I fetched and cached Epic Python reference pages under /tmp/sunturn-review-boot/ (PlayerInput, KeyBind, InputSettings, PostProcessSettings and others). I wrote a small projection script, /tmp/sunturn-review-boot/proj.py. It uses the same camera, FOV and row-jitter hash as the probe. Its projections land within a few pixels of the reference picture (board centre (640, 391) against about (640, 390); the z = −3 cube top at (954, 521)). Nothing was compiled and Unreal was not run. I edited no repository file.

I found no blocker inside my lens. I traced the spawn and possession sequence and the view-target logic and found nothing that would crash or show the wrong camera. Two of the findings below change what the owner sees: the F1/F2/F5 keys, and the night brightness.

CHECKED AND CORRECT (please do not "fix" these):
- **Boot order.** PIE spawns the controller and HUD at login, before world BeginPlay. With DefaultPawnClass = nullptr, RestartPlayer finds no pawn class, calls FailedToSpawnPawn and leaves the controller inactive. So no DefaultPawn and no SpectatorPawn appear, and WASD does not fly an engine camera. GameMode::StartPlay spawns the director after the world has begun play, so its BeginPlay runs at once and the controller already exists. BindPlayerController sets the view target. bAutoManageActiveCameraTarget = false stops SetPawn(null) and AutoManageActiveCameraTarget from taking the view back, and Tick re-asserts it anyway. AActor::CalcCamera finds the director's active UCameraComponent (bFindCameraComponentWhenViewTarget).
- **Input and tick order.** AddTickPrerequisiteActor(Controller) makes the director tick after PlayerTick. WasInputKeyJustPressed reads EventCounts, which persist until the next ProcessInputStack, so edges survive long frames. A press and release inside one frame still counts. The Pending edges are kept until ConsumeInput.
- **Object lifetime.** All runtime components are created with NewObject(director), made movable, attached and registered, and held in UPROPERTY TObjectPtr maps. Meshes, sounds, textures and materials are held in UPROPERTY maps. No raw UObject pointers outlive a frame.
- **Failure paths.** Every failed asset lookup is cached (meshes as placeholders; FailedTextures; null ambience entries), so there are no repeated synchronous loads in Tick. Loads happen only on the first frame and on F5. Clear followed by a revision bump correctly rebuilds statics after F5.
- **Scene-to-Unreal maths** (checked by hand):
  - Position (x, y, z) maps to 100·(x, −z, y).
  - Quaternion test: 90° about S+X maps (0, 1, 0) to (0, 0, 1). The code's q_U = (0.707, 0, 0, 0.707) maps U(0, 0, 1) to (0, −1, 0), which equals U of S(0, 0, 1). Correct.
  - Rotation about S+Z by α checked with Rodrigues: it matches U about −Y.
  - YawQuat uses −θ/2, so the front (−Z) turns toward +X. FRotator(0, −θ, 0) turns U+Y (the front after glTF import) to (sinθ, cosθ).
  - Camera: Look = (0, −1600, −100) cm gives yaw −90° and pitch −3.58°. Forward is −U.Y and the right vector is (−sin yaw, cos yaw) = +U.X, so +X is screen right and Z is up.
  - FTransform(Rot, Trans, Scale) argument order is right. Scale (sx, sz, sy) is right.
  - The engine Plane with scale [900, 1, 460] becomes U (900, 460, 1) and covers S z from −30 to 430. Its native height 0 means no lift.
- **FOV.** 24.7° vertical at 16:9 gives 42.54° horizontal. Recomputing it from the viewport aspect every frame keeps the vertical FOV fixed under MaintainXFOV, and SetConstraintAspectRatio(false) prevents black bars.
- **Probe placements match the reference picture.** The board at S(0, 0, 3) projects to (640, 391) on a 1280×720 image. The axes base is at (385, 523). The cubes are at (954, 521), (895, 497), (786, 395) and (713, 326).
- **Exposure at noon.** About 9 lux sun plus about 2 lux sky on albedo 0.22 gives L ≈ 0.77 cd/m². That is EV100 ≈ 2.6, inside the [−0.5, 4] clamp, so noon cannot go black or blown out.
  - Fog inscattering values are in the same luminance range as the lit ground, so fog will not wash the picture out.
  - Moon and sun use atmosphere light indices 1 and 0, both flagged as atmosphere lights. The moon is 0 lux in daytime, and both its key value and its elevation gate give 0 by day.
  - The sky light is created with real-time capture before RegisterComponent, so the sky follows the hour.
  - SetVolumetricFog(true) is enough: r.VolumetricFog defaults to 1.
- **HUD.** Letterbox maths:

  | Window | UiScale | Offset |
  |---|---|---|
  | 1920×1080 | 1.0 | 0 |
  | 2560×1440 | 1.333 | 0 |
  | 1280×800 | 0.667 | 40 px top and bottom |
  | 1100×620 | 0.573 | about 0.2 px |

  Canvas sizes are physical pixels, so a DPI-scaled PIE window is fine. FLinearColor(FColor) sRGB-to-linear handling is consistent.
- **Fonts.** title.ttf, ui.ttf and hand.ttf all contain every glyph in "ğüşıöçİĞÜŞÖÇâîû·—…" (checked with fontTools). Text goes from the UTF-8 file through FUTF8ToTCHAR (BOM skipped) to FText to the canvas.
- **F9 report.** It is written with ForceUTF8WithoutBOM under ProjectSavedDir, after MakeDirectory(Tree = true).
- **Tick cost.** No per-frame component or MID recreation: tints and emissives are applied only when they change. Light and fog setters each frame are cheap, and the engine ignores unchanged values.

NOT VERIFIABLE HERE:
- The exact ini override semantics for DebugExecBindings under UEnhancedPlayerInput.
- Whether DebugExecBindings is a public C++ member.
- Whether the bias is applied after the min/max clamp (I believe it is).
- Unreal's internal derivation of the DOF focal length from FOV and sensor width.
- Whether BasicShapeMaterial's colour parameter is named "Color".

## Findings (7)

### 1. [major · confidence medium · owner cpp] F1/F2/F5 also trigger the engine's debug view modes (wireframe / unlit / shader complexity) in PIE and Development builds

- **Where:** `Sunturn/Config/DefaultInput.ini:1`
- **Detail:** SunturnPlayerController.cpp:123-125 polls F1, F2 and F5 for the overlay, quality and reload. Engine BaseInput.ini ships DebugExecBindings under [/Script/Engine.PlayerInput]: F1 'viewmode wireframe', F2 'viewmode unlit', F3 'viewmode lit', F4 'viewmode lit_detaillighting', F5 'viewmode shadercomplexity', F9 'shot showui'. They are executed for every non-shipping build, PIE included. The property exists and is reflected: the Python ref for unreal.PlayerInput lists 'debug_exec_bindings (Array[KeyBind]): Generic bindings of keys to Exec()-compatible strings for development purposes only', and the KeyBind page lists key and command. DefaultInput.ini does nothing about this.

What the owner sees:
- F1 shows the overlay AND switches to wireframe.
- F2 cycles quality AND switches to unlit. The picture goes flat, so the quality change cannot be judged.
- F5 reloads AND switches to shader complexity (a green and red picture).
- F9 writes our report plus a screenshot into Saved/Screenshots. Harmless and useful.

The view mode stays changed until F3 is pressed. Screenshots sent back after pressing F1 or F5 would look completely broken.
- **Suggested fix:** 1) DefaultInput.ini (conservative, data only). Add:
[/Script/Engine.PlayerInput]
!DebugExecBindings=ClearArray
+DebugExecBindings=(Key=F3,Command="viewmode lit")
+DebugExecBindings=(Key=F9,Command="shot showui")

Keeping F3 as an escape hatch is deliberate. The same three lines may also be repeated under [/Script/EnhancedInput.EnhancedPlayerInput]: harmless if redundant, and it covers the case where the subclass section is read on its own. Unverifiable here: that the subclass CDO inherits the cleared parent array.

2) Belt and braces in C++, in ASunturnPlayerController::BeginPlay after Super (PlayerInput exists by then; it is created at SetPlayer). Include "GameFramework/PlayerInput.h":
if (PlayerInput != nullptr) { PlayerInput->DebugExecBindings.RemoveAll([](const FKeyBind& B){ return B.Key == EKeys::F1 || B.Key == EKeys::F2 || B.Key == EKeys::F4 || B.Key == EKeys::F5; }); }
Only do this if DebugExecBindings is confirmed public (medium confidence that it is). Otherwise rely on the ini.

3) Owner guide (Turkish first): "Görüntü tel kafes / düz / yeşil-kırmızı olursa F3'e basın, normal görünüme döner. If the picture turns wireframe, flat or green/red, press F3 to return to the lit view."

Alternative if the ini route fails: move the shell keys to unbound keys (for example F6/F7/F10 are free of debug bindings, though F10 and F11 have editor meanings). That changes TECH_SPEC 9.3, so prefer the ini route.

### 2. [major · confidence medium · owner cpp] Night is brightened back to almost daytime brightness: the positive night exposure bias undoes the dark night

- **Where:** `Sunturn/Source/Sunturn/Shell/SunturnProbeSky.cpp:35`
- **Detail:** The night keys (lines 35, 51) set bias +1.2 and the blue-hour keys (37, 49) set +0.9 / +0.8. Dawn and dusk use +0.4, noon −0.2. SkyRig clamps exposure to EV100 [−0.5, 4] (SunturnSkyRig.cpp:28-29). Per the Python ref for PostProcessSettings, auto_exposure_bias '1: 2x brighter'.

Hand calculation:
- **Noon:** sun about 9 lux plus sky about 2 lux on the ground plane (#7A8A55, albedo about 0.22) gives L ≈ 0.77 cd/m², EV100 ≈ 2.6. Inside the clamp, so it is exposed to mid grey, then −0.2.
- **Midnight:** moon 0.25 lux at 65°, plus sky light 1.8 × a nearly black sky, gives about 0.3 lux, L ≈ 0.022 cd/m², EV100 ≈ −2.5. The −0.5 clamp leaves the frame about 2 stops under mid grey, which is the intended dark but readable night. The +1.2 bias then brightens it by 2.3×, leaving it only about 0.8 stop under mid grey.

Result: the ground is roughly sRGB 90/255 at night against roughly 110/255 at noon. Night reads as a slightly bluish overcast day, contradicting the SkyRig comment 'night stays darker than day' and the art direction (lanterns dominant at night). The lanterns raise the histogram further.

This assumes the bias is applied after the min/max clamp. That is how I understand Unreal 5 eye adaptation (compensation is a separate multiplier), but I cannot verify it here.
- **Suggested fix:** Make the night and blue-hour biases non-positive in the mood table, so the clamp alone sets the night level. For example, channel ChExposureBias:
night 1.2 → -0.3
blue hour 0.9 / 0.8 → 0.0
dawn / dusk 0.4 → 0.2

Or keep the biases and lower ExposureMinEv100 to about -2.0. Do not do both.

Whoever ports this into the core's mood keyframes must use the same sign convention (positive = brighter). Also add the measured average to the F9 report, for example the scene EV100 the clamp acted on, if it can be obtained. Otherwise state the bias and clamp, which it already does.

### 3. [major · confidence medium · owner cpp] Depth of field is practically invisible: about 2 px blur on the foreground layer at 1920 wide

- **Where:** `Sunturn/Source/Sunturn/Shell/SunturnProbe.cpp:424`
- **Detail:** The probe uses ApertureFstop = 2.8f (line 423) and SensorWidthMm = 64.0f (line 424), with focus 16.03 m. Unreal derives the focal length from the horizontal FOV and the sensor width: f = (W/2)/tan(HFOV/2) = 32/tan(21.27°) = 82.2 mm. Blur-circle diameter c = f²/(N(s−f)) · |d−s|/d. At 1920 px over 64 mm (30 px/mm) that gives:

| Layer | Distance d | Blur |
|---|---|---|
| fore, z = −5 | 11 m | 2.1 px |
| fore, z = −3.5 | 12.5 m | 1.3 px |
| mid, z = 22 | 38 m | 2.6 px |
| far, z = 180 | 196 m | 4.2 px |
| far, z = 420 | 436 m | 4.4 px |

TSR will hide most of that, so TECH_SPEC 8's 'foreground layer is clearly soft (miniature feel)' is not achieved. The F9 report will just show 'f/2.8 sensor 64 mm' and the owner's screenshot will look sharp everywhere. Blur in pixels scales with W/N. My script: /tmp/sunturn-review-boot (inline python in this review).
- **Suggested fix:** Use a larger virtual sensor (the rig already allows up to 300 mm, SunturnCameraRig.cpp clamp 4..300):
Out.Camera.SensorWidthMm = 300.0f; Out.Camera.ApertureFstop = 2.8f;
That gives about 10 px at fore z = −5, 6 px at −3.5, 12 px at mid and 20 px at far. Halving the f-stop to 1.4 doubles every value; keep DepthOfFieldMinFstop ≤ the f-stop, which the rig already does.

The previz must use the same numbers (TECH_SPEC 8). The real values belong to the core camera state; this is the probe stand-in.

### 4. [minor · confidence high · owner cpp] The owner's first screenshot cannot be compared with cal_scene_expected.jpg: the camera drifts 1.4 m right, dawn light, stand-ins in front of the calibration objects

- **Where:** `Sunturn/Content/Sunturn/Data/probe.json:4`
- **Detail:** Projected with the probe's own hash and camera (1280×720, matching the reference to a few px):

(a) **Camera drift.** CameraX starts at −3 (SunturnProbe.h:94) and LookAhead moves toward Facing*1.4 even with no input (SunturnProbe.cpp:403, Facing defaults to 1). The camera settles at x = 1.4 instead of the reference's 0. Every calibration object ends up about 120 px left of its reference position: board centre at 519 instead of 640, axes base at 242 instead of 385.

(b) **Stand-ins in front.** The fore-row cylinder lands at x = 1.35, z = −4.54 and covers screen x 597–669, y 381–626: the board's lower right. The fore sphere at x = −0.94, z = −3.57 covers x 274–392, y 520–598, right where the red +X arrow lies (y ≈ 520). A 45 cm play-row cube at x = 0.29, z = 0.92 sits in front of the board's feet. Lale (x = 0, z = 0) stands in front of the board's lower centre.

(c) **Dawn light.** start_hour 6.5 gives a sun 6° above the horizon, about 2.6 lux, from the left. The sun direction's +Z part (0.42/len) keeps it behind every front face at all hours, so the colour chart is lit only by the sky light.

The owner will report 'everything is shifted / covered / dark' when the geometry may be right.
- **Suggested fix:** For the calibration comparison:
- Start the camera exactly at x = 0 with no look-ahead until the first move. In SunturnProbe.h set CameraX = 0.0f. In Update, use `const float AheadGoal = bHasMoved ? Facing * 1.4f : 0.0f;` with `bHasMoved |= FMath::Abs(Input.MoveX) > 0.1f;`.
- In probe.json, keep the fore and play rows out of x ∈ [−4, 4]: split each row into two rows (x0 −40..−5 and 5..40), or add a `"gap": [-4, 4]` skip in ExpandRows.
- Set "start_hour": 12.5.
- Tell the owner in the guide: 'Oyunu başlatınca hiçbir tuşa basmadan F9'a basın ve ekran görüntüsünü gönderin / press F9 before touching any key and send the screenshot.' The F9 debug binding also saves the screenshot to Saved/Screenshots.

### 5. [minor · confidence medium · owner cpp] F2 changes engine-wide scalability; in PIE the editor viewport stays at that quality after Stop

- **Where:** `Sunturn/Source/Sunturn/Shell/SunturnDirector.cpp:259`
- **Detail:** CycleQuality calls UGameUserSettings::SetOverallScalabilityLevel + ApplyNonResolutionSettings. These set the global sg.* scalability console variables, which the editor's own viewport shares. The director has no EndPlay that restores them (grep shows no EndPlay in Shell/). After a PIE session where the owner pressed F2 down to 'Low, Lumen off', the editor viewport stays at Low after Stop and on the next Play. The 'start' quality reported on the next Play is then wrong too. The Lumen toggle is per post-process component and is not affected.
- **Suggested fix:** Remember the levels at BeginPlay and restore them in EndPlay. Include "Scalability.h" (Engine module):
member: Scalability::FQualityLevels StartQuality; bool bQualityChanged = false;
BeginPlay: StartQuality = Scalability::GetQualityLevels();
CycleQuality: bQualityChanged = true;
virtual void EndPlay(const EEndPlayReason::Type Reason) override { if (bQualityChanged) { Scalability::SetQualityLevels(StartQuality); } Super::EndPlay(Reason); }

If the Scalability namespace API is judged too risky, store StartLevel = GetOverallScalabilityLevel() and in EndPlay call SetOverallScalabilityLevel(StartLevel) + ApplyNonResolutionSettings(), only when StartLevel >= 0.

### 6. [minor · confidence high · owner cpp] F9 report lacks the RHI / GPU (required by TECH_SPEC 9.3) and the current view mode, the two facts most needed to explain a wrong picture from afar

- **Where:** `Sunturn/Source/Sunturn/Shell/SunturnDiagnostics.cpp:208`
- **Detail:** WriteReport prints the engine version, platform, build, console variables and so on, but no graphics RHI (DX12/DX11/Vulkan), no adapter name or driver, and no viewport view mode. TECH_SPEC 9.3 item 4 explicitly lists 'RHI'. Given the F1/F5 debug bindings above, a report saying 'view mode: wireframe' would diagnose the commonest 'broken picture' instantly. Without the GPU name we cannot tell a software or old-GPU fallback (no Lumen, no VSM) from a code bug.
- **Suggested fix:** Add after the engine line:
Lines.Add(FString::Printf(TEXT("graphics RHI: %s"), *FApp::GetGraphicsRHI()));   // #include "Misc/App.h" (Core)

GPU name: GRHIAdapterName needs the "RHI" module in Build.cs (#include "RHI.h"), so optional.

View mode: UGameViewportClient* Vp = GEngine ? GEngine->GameViewport : nullptr; then print Vp->ViewModeIndex if that member is confirmed accessible. Otherwise skip it and rely on the F9 screenshot, which shows the view mode.

### 7. [minor · confidence high · owner both] 'Import not run' message tells the owner to wait but not what to do after the setup finishes

- **Where:** `Sunturn/Source/Sunturn/Shell/SunturnProbe.cpp:178`
- **Detail:** The texts at SunturnProbe.cpp:178-181 and probe.json:16-19 say (TR and EN) 'open the Unreal Editor and wait for the Python setup to finish'. The owner reads this inside PIE, already in the editor. The shell does not poll the manifest: the placeholders stay pink until F5 (ReloadData) or Stop/Play. Nothing in the message says so. It only appears in the generic help line, which also has the F5 viewmode side effect from finding 1.
- **Suggested fix:** Change line 1 / 3 to:
"Varlıklar henüz içe aktarılmadı. Python kurulumu bitince (Output Log: 'Sunturn setup finished') F5'e basın ya da Stop ve tekrar Play."
"Assets have not been imported yet. When the Python setup has finished, press F5 or Stop and Play again."
Use the exact log phrase the Python setup really prints (check Content/Python). Update both probe.json and the built-in defaults.
