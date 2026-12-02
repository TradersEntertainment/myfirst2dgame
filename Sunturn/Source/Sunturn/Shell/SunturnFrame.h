// SunturnFrame.h - plain data that flows through the shell once per frame.
//
// These structs mirror the portable core's st::InputState and st::FrameView (Core/st_frame.h,
// Core/st_platform.h). Today the temporary probe (SunturnProbe) fills them; later the director
// will fill them from the core's FrameView instead, and the subsystems that consume them
// (sky rig, scenery, camera rig, HUD, audio) stay exactly as they are.
//
// They are plain C++ structs (not USTRUCTs): they hold no UObject pointers, so the garbage
// collector does not need to know about them.
#pragma once

#include "CoreMinimal.h"

#include "Shell/SunturnSpace.h"

// ---------------------------------------------------------------------------------------------
// Input (mirrors st::InputState plus the shell-only debug keys F1/F2/F5/F9)
// ---------------------------------------------------------------------------------------------
struct FSunturnInput
{
	float MoveX = 0.0f;        // -1..1 (A/D, arrows, left stick X)
	float MoveY = 0.0f;        // -1..1 (W/S, arrows, left stick Y), +1 = up
	bool bHurry = false;       // Shift / right trigger
	bool bPadWalk = false;     // right trigger only: the feel lab's walk (rework 15.6: the keyboard's Shift is the dash there)
	bool bDashPressed = false; // edge: Left Shift went down (rework 15.6: the feel lab's dash; kept until consumed)
	bool bAstrolabe = false;   // Tab held / left trigger held
	float TurnAxis = 0.0f;     // -1..1 continuous hour turning (LB/RB, or A/D while Tab is held)
	float TurnNotches = 0.0f;  // mouse wheel notches since the last frame (+ = forward in time)
	bool bGamepad = false;     // last input came from a gamepad
	bool bInteract = false;    // E / gamepad X held (a press shorter than a frame still shows for one frame)
	bool bCompanion = false;   // Q / gamepad Y held (same)

	// Edges: true once when the key went down (kept until the director consumes them).
	bool bToggleOverlay = false;  // F1
	bool bCycleQuality = false;   // F2
	bool bReloadData = false;     // F5 (also the feel lab's "reload feel.json")
	bool bWriteReport = false;    // F9

	// ---- feel lab, phases 0 and A (docs/design/ACTION.md 2.2; brief docs/handoff/briefs/feel_lab.md) ----
	// Added for the lab; nothing in the garden reads them (pad X and E still drive bInteract above).
	// Held = level this frame; Pressed = went down since the last ConsumeInput (kept until consumed).
	// The rework of 2026-12-01 (REWORK_2026_12.md 2, the one layout; rulings 5, 6, 35): W is "up" and never a jump, F is
	// focus, R the wave, U the forge; the pad follows design 2's column (A jump, X strike, RB dash, LB cap, Y focus,
	// B wave, LT Lokum, D-pad up interact, View the book, Menu pause); the rumble test page left the pad and Shipping.
	bool bJumpHeld = false;         // pad A / Space
	bool bJumpPressed = false;
	bool bStrikeHeld = false;       // pad X / J / left mouse button / the vault key (Left Ctrl, middle mouse button)
	bool bStrikePressed = false;
	bool bDown = false;             // stick within 35 deg of straight down (y <= -0.5 and |x| <= 0.7*|y|) / S / the vault key
	bool bCapHeld = false;          // pad LB / K / right mouse button (F no longer: it is focus)
	bool bCapPressed = false;
	bool bHandsHeld = false;        // only a replay of keys (-SunturnDemoReplayKeys) sets it: the lab's hands are E in a
	bool bHandsPressed = false;     // combat chapter and the pause screen's "Son fenere don" elsewhere (the probe decides)
	bool bBackKeyHeld = false;      // retired with R's hold (R is the wave): always false
	bool bUpHeld = false;           // W / the stick in the up cone (y >= 0.5 and |x| <= 0.7*y): "up" (the up-slash's aim)
	bool bUpPressed = false;        // (edge)
	bool bFocusHeld = false;        // F / pad Y held: focus, the heal
	bool bWavePressed = false;      // R / pad B (edge): the sun-crescent wave
	bool bForgePressed = false;     // U (edge): the forge's page at a lit lamp or the townsperson
	bool bPadBackPressed = false;   // pad B (edge): "back" on a screen, as Esc
	bool bActionGamepad = false;    // the last jump / strike / cap / hands press came from the pad
	int32 PresetPressed = 0;        // 1-5 when that number key went down (edge), else 0: the lab's blind choices
	bool bToggleRumblePage = false; // T (edge, never in Shipping): the rumble test page (phase 0)
	bool bNavLeftPressed = false;   // left arrow / d-pad left (edges; the rumble page's "previous")
	bool bNavRightPressed = false;  // right arrow / d-pad right ("next")
	bool bNavUpPressed = false;     // up arrow / W / d-pad up ("play all")
	bool bNavDownPressed = false;   // down arrow / S / d-pad down ("floor")
	bool bConfirmPressed = false;   // Enter (edge); confirms menu items / starts from title
	bool bSwitchChapter = false;    // N / F6 (edge): cycle chapters I -> II -> III -> IV -> V -> I
	bool bBookPressed = false;      // Tab / B / pad View (edge): toggle Book of Hours (Saat Defteri & World Atlas)
	bool bLokumCallPressed = false; // Q / pad LT (edge): Lokum (his shell in a combat chapter; the chime elsewhere)
	bool bDioramaPressed = false;   // E / V / pad D-pad up (edge): interact (talk, a seam house, a door, the bell)
	bool bMenuEscapePressed = false;// Esc / pad Menu (edge): routed to pause/menu overlay in live game (quits only on quit item)
	int32 MenuChapterChoice = 0;    // 1..5 (edge): direct chapter jump while Title / Book / Pause menu is open
	// The lab's move (ACTION 2.2): the raw stick (no per-axis deadzone; the lab's portable
	// stdemo::StickShaper applies the circular 0.30 deadzone, the length clamp and the 3-step blowback
	// filter) and the keyboard's -1 / 0 / +1, kept apart so the filter never touches a key.
	float LabStickX = 0.0f;         // raw left stick X (0 under -SunturnDemoReplayKeys)
	float LabStickY = 0.0f;         // raw left stick Y, +1 = up
	float LabKeysX = 0.0f;          // A / D / arrows (the recorded MoveX under -SunturnDemoReplayKeys)
};

// ---------------------------------------------------------------------------------------------
// Rumble: the two motor levels of this frame (mirrors st::RumbleView {low, high}, ACTION 10.1 item 10).
// The simulation fills it every frame (the director zeroes it first); the director hands it to
// ASunturnPlayerController::SetMotorLevels. 0 = off; the shell decides nothing about the levels.
// ---------------------------------------------------------------------------------------------
struct FSunturnRumbleState
{
	float Low = 0.0f;    // 0..1, the large (heavy, low-frequency) motor
	float High = 0.0f;   // 0..1, the small (thin, high-frequency) motor
};

// ---------------------------------------------------------------------------------------------
// Sky (mirrors st::SkyView, TECH_SPEC 4.2 / 7). Units: lux, candela-free, linear colours.
// ---------------------------------------------------------------------------------------------
struct FSunturnSkyState
{
	float Hour = 0.0f;                       // [0, 24)
	FSunturnVecS SunDir = FSunturnVecS(0.0f, 1.0f, 0.0f);   // unit vector FROM the scene TOWARD the sun
	float SunElevationDeg = 0.0f;
	float SunLux = 0.0f;                     // stylised: noon 10, golden ~4, below horizon 0
	FLinearColor SunColor = FLinearColor(1.0f, 1.0f, 1.0f);
	float SunDiscScale = 1.0f;
	FSunturnVecS MoonDir = FSunturnVecS(0.0f, 1.0f, 0.0f);  // toward the moon
	float MoonElevationDeg = 0.0f;
	float MoonLux = 0.0f;                    // 0.15..0.3 at night
	FLinearColor MoonColor = FLinearColor(0.6f, 0.7f, 1.0f);
	float MoonPhase = 0.5f;
	FLinearColor ZenithColor = FLinearColor(0.2f, 0.35f, 0.8f);
	FLinearColor HorizonColor = FLinearColor(0.6f, 0.7f, 0.9f);
	float SkyLightIntensity = 1.0f;
	FLinearColor SkyLightTint = FLinearColor(1.0f, 1.0f, 1.0f);
	float FogDensity = 0.02f;
	float FogHeightFalloff = 0.2f;
	float FogBaseHeightM = 0.0f;
	float FogStartM = 0.0f;
	FLinearColor FogColor = FLinearColor(0.45f, 0.6f, 0.9f);
	float FogVolumetric = 0.0f;              // 0..1
	FLinearColor FogAlbedo = FLinearColor(0.9f, 0.9f, 0.9f);
	float CloudCoverage = 0.3f;
	float CloudDensity = 0.5f;
	FLinearColor CloudColor = FLinearColor(1.0f, 1.0f, 1.0f);
	float CloudSpeed = 1.0f;
	float StarVisibility = 0.0f;
	float Aurora = 0.0f;
	FLinearColor AuroraColorA = FLinearColor(0.1f, 1.0f, 0.4f);
	FLinearColor AuroraColorB = FLinearColor(0.6f, 0.2f, 1.0f);
	FSunturnVecS Wind;
	float Gust = 0.0f;
	float ExposureBiasEv = 0.0f;
	float GradeTemperatureK = 6500.0f;
	float GradeTint = 0.0f;
	float GradeSaturation = 1.0f;
	float GradeContrast = 1.0f;
	FLinearColor GradeGain = FLinearColor(1.0f, 1.0f, 1.0f);
	FLinearColor GradeShadowTint = FLinearColor(0.0f, 0.0f, 0.0f);
	FLinearColor GradeHighlightTint = FLinearColor(0.0f, 0.0f, 0.0f);
	float BloomIntensity = 0.5f;
	float BloomThreshold = 1.0f;
	float Vignette = 0.3f;
	float Grain = 0.0f;

	// ---- fixed looks (KF1, SunturnProbeKf1.cpp). The defaults keep the rig exactly as before. ----
	FLinearColor SkyLuminanceFactor = FLinearColor(1.0f, 1.0f, 1.0f);   // the visible sky's brightness (engine default white)
	FLinearColor RayleighScattering = FLinearColor(0.175287f, 0.409607f, 1.0f);   // the sky's hue (engine default, per km scale 1)
	float FogScatteringDistribution = 0.6f;     // volumetric fog phase g (-0.9..0.9); 0.6 = the rig's old fixed value
	float FogExtinctionScale = -1.0f;           // < 0: derived from FogVolumetric as before
	float DirectionalVolumetric = -1.0f;        // sun / moon volumetric scattering; < 0: derived from FogVolumetric
	bool bManualExposure = false;               // true: AEM_Manual, brightness set by ManualExposureBiasEv alone
	float ManualExposureBiasEv = 0.0f;          // EV; 0 = white point at about 1.2 nits (lens attenuation 0.65)
};

// ---------------------------------------------------------------------------------------------
// Scenery
// ---------------------------------------------------------------------------------------------

// A static placement (TECH_SPEC 4.2 chapter_static). Rebuilt only when the revision changes.
struct FSunturnPlacement
{
	FString AssetId;
	FSunturnXformS Xform;
	FString TintHex;          // "#RRGGBB" for engine stand-in shapes; empty = keep the material
	bool bCastShadows = true;
};

// A prop that may move every frame, addressed by a stable id.
struct FSunturnDynamicState
{
	int32 Id = 0;
	FString AssetId;
	FSunturnXformS Xform;
	bool bVisible = true;
	float Emissive = 1.0f;    // multiplier on the asset's authored emit_* strength
	FString TintHex;
	bool bCastShadows = true;
	// The rework (ruling 30; SunturnProbeCombat.cpp): a foe's or a keeper's part. Flash 0..1: the hit's white-gold
	// emissive add; Tint with TintAmount 0..1: the elders' purple-gold, a guardian's own; GlowColor (bGlowColor): the
	// colour of its emit_* slots (the slash's staff level). On an imported mesh the scenery drives them through one
	// dynamic material instance per slot (the glTF material's EmissiveFactor, EmissiveStrength and BaseColorFactor; the
	// editor setup gives every part's opaque slot its emissive add at import); a stand-in box shows them in its tint.
	float Flash = 0.0f;
	FLinearColor Tint = FLinearColor(1.0f, 1.0f, 1.0f);
	float TintAmount = 0.0f;
	bool bGlowColor = false;
	FLinearColor GlowColor = FLinearColor(1.0f, 1.0f, 1.0f);
};

// A local light (point or spot), addressed by a stable id. Intensity in candela.
struct FSunturnLightState
{
	int32 Id = 0;
	bool bSpot = false;
	FSunturnVecS Pos;
	FSunturnVecS Dir = FSunturnVecS(0.0f, -1.0f, 0.0f);
	FLinearColor Color = FLinearColor(1.0f, 0.8f, 0.6f);
	float IntensityCd = 0.0f;
	float RadiusM = 8.0f;
	float InnerConeDeg = 20.0f;
	float OuterConeDeg = 35.0f;
	float SourceRadiusM = 0.05f;
	bool bShadows = false;
	float VolumetricScattering = 1.0f;   // the light's share of the volumetric fog (engine default 1)
};

// An emission set once on a material slot of every static placement of one asset (KF1 "runtime_materials").
// Slot matches the slot name exactly or as a prefix before "_" ("glass" also covers "glass_mend").
struct FSunturnSlotEmission
{
	FString AssetId;
	FString Slot;
	FLinearColor Color = FLinearColor(1.0f, 1.0f, 1.0f);   // linear
	float Nits = 0.0f;                                     // written to the slot's EmissiveStrength
};

// ---------------------------------------------------------------------------------------------
// Camera (TECH_SPEC 8)
// ---------------------------------------------------------------------------------------------
struct FSunturnCameraState
{
	FSunturnVecS Pos = FSunturnVecS(0.0f, 2.6f, -16.0f);
	FSunturnVecS Target = FSunturnVecS(0.0f, 1.6f, 0.0f);
	float FovVDeg = 24.7f;          // VERTICAL field of view
	float FocusDistanceM = 16.0f;
	float ApertureFstop = 2.8f;
	float SensorWidthMm = 300.0f;
};

// ---------------------------------------------------------------------------------------------
// Audio (non-positional beds; mirrors st::AudioLoop for the probe's needs)
// ---------------------------------------------------------------------------------------------
struct FSunturnAmbience
{
	FString SoundId;
	float Gain = 1.0f;              // linear target gain
};

// ---------------------------------------------------------------------------------------------
// UI draw list (mirrors st::UiCmd). Virtual 1920 x 1080 canvas, origin top-left, +y down.
// ---------------------------------------------------------------------------------------------
enum class ESunturnUiKind : uint8
{
	Rect,        // X,Y,W,H filled (Thickness 0) or outlined (Thickness > 0)
	RoundRect,   // + Radius
	Line,        // X,Y -> X2,Y2, Thickness
	Arc,         // centre X,Y, Radius, A0..A1 degrees (0 = +x, clockwise because y is down)
	Circle,      // centre X,Y, Radius, filled (Thickness 0) or outlined
	Image,       // ImageId in rect X,Y,W,H, tinted by Color
	Text         // Text at X,Y (Y = top of the line box), see Align
};

enum class ESunturnFont : uint8 { Title = 0, Ui = 1, Hand = 2 };
enum class ESunturnAlign : uint8 { Left, Center, Right };

struct FSunturnUiCmd
{
	ESunturnUiKind Kind = ESunturnUiKind::Rect;
	float X = 0.0f;
	float Y = 0.0f;
	float W = 0.0f;
	float H = 0.0f;
	float X2 = 0.0f;
	float Y2 = 0.0f;
	float Radius = 0.0f;
	float Thickness = 0.0f;
	float A0 = 0.0f;
	float A1 = 0.0f;
	FColor Color = FColor(255, 255, 255, 255);   // sRGB, straight alpha (as in the core)
	FString ImageId;
	FString Text;
	ESunturnFont Font = ESunturnFont::Ui;
	ESunturnAlign Align = ESunturnAlign::Left;
	float SizePx = 32.0f;                         // text em size in virtual pixels
	float LetterSpacingPx = 0.0f;
};

// ---------------------------------------------------------------------------------------------
// Body stage 2: the heroine's skeletal mesh, posed by the feel lab (Shell/Demo/st_feel_lab.h LabBodyView;
// the director's SunturnBody draws it). Presentation only.
// ---------------------------------------------------------------------------------------------
struct FSunturnBodyState
{
	bool bShown = false;               // false: no body this frame (the lab's capsules are drawn; the mesh is hidden)
	FString AssetId;                   // her id in gen_manifest.json "skeletal" (body_r3_e)
	uint32 NamesRevision = 0;          // changes when AssetId / BoneNames change (they are written only then)
	TArray<FString> BoneNames;         // the lab's order (her rest file's: parents first)
	FSunturnVecS Pelvis;               // where her pelvis bone's head is (S, metres)
	TArray<FSunturnQuatS> Deltas;      // per bone of BoneNames, its change from rest (S)
	bool bStaffShown = false;          // 3D clock staff locked inside live hand palm(s)
	bool bStaffLeftHand = false;       // true when left hand grips the staff
	bool bStaffRightHand = true;       // true when right hand grips the staff
	FString StaffAssetId;              // gen_manifest.json "meshes" id (pk_staff_r3)
	FSunturnVecS StaffDir = FSunturnVecS(0.0f, 1.0f, 0.0f);   // unit direction grip -> lantern tip (S)
	// Real animation controller inputs (sampled from FeelLab every tick; presentation only).
	float DeltaSeconds = 0.0f;
	FSunturnVecS FeetPos;
	float SpeedX = 0.0f;
	float VelY = 0.0f;
	float RunSpeed = 6.0f;
	int32 Facing = 1;
	bool bGrounded = true;
	bool bMantling = false;
	bool bRolling = false;
	bool bVoidFalling = false;
	int32 DoubleJumpSteps = 0;
	bool bLandingRecovery = false;
	bool bHardLanding = false;
	bool bStriking = false;
	int32 StrikeStep = 0;
	bool bPlantOrVault = false;
};

// ---------------------------------------------------------------------------------------------
// Everything for one frame (mirrors st::FrameView)
// ---------------------------------------------------------------------------------------------
struct FSunturnFrame
{
	uint32 StaticRevision = 0;                  // changes when Statics must be rebuilt
	TArray<FSunturnPlacement> Statics;
	TArray<FSunturnSlotEmission> StaticEmission;   // applied with the statics (same revision)
	// The static placements of these assets are hidden this frame, the others shown (a region's own look: the street's
	// backdrop cards inside a memory dungeon; the repair after the integration's review). Empty: every static shown.
	TArray<FString> HiddenStaticAssets;
	TArray<FSunturnDynamicState> Dynamics;
	TArray<FSunturnLightState> Lights;
	FSunturnSkyState Sky;
	FSunturnCameraState Camera;
	TArray<FSunturnAmbience> Ambience;
	TArray<FSunturnUiCmd> Ui;
	FSunturnRumbleState Rumble;                 // zeroed by the director before each simulation step
	FSunturnBodyState Body;                     // body stage 2 (the feel lab with her body imported)
};
