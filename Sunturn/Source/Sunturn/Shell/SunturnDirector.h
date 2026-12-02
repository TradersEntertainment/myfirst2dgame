// SunturnDirector.h - the one actor that runs the game on the Unreal side.
//
// Spawned by ASunturnGameMode::StartPlay. It owns every shell subsystem and ticks them in a
// fixed order each frame:
//   1. input   (from ASunturnPlayerController, polled this frame)
//   2. shell keys F1 / F2 / F5 / F9
//   3. simulation: today the probe (SunturnProbe), later the portable core -> FSunturnFrame
//   4. apply the frame: scenery, local lights, ambience, sky rig, camera rig
//   5. UI draw list (drawn later in the frame by ASunturnHUD)
// It is also the player's view target: the engine renders through its camera component.
#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "GameFramework/Actor.h"
#include "UObject/ObjectPtr.h"
#include "UObject/WeakObjectPtrTemplates.h"

#include "Shell/SunturnDiagnostics.h"
#include "Shell/SunturnFrame.h"
#include "Shell/SunturnProbe.h"

#include "SunturnDirector.generated.h"

class APlayerController;
class ASunturnHUD;
class ASunturnPlayerController;
class UCameraComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPoseableMeshComponent;
class USceneComponent;
class USkinnedMeshComponent;
class UStaticMeshComponent;
class USunturnAssetLibrary;
class USunturnAudio;
class USunturnCameraRig;
class USunturnScenery;
class USunturnSkyRig;

UCLASS()
class ASunturnDirector : public AActor
{
	GENERATED_BODY()

public:
	ASunturnDirector();

	virtual void Tick(float DeltaSeconds) override;

	// ---- for the HUD ----
	const TArray<FSunturnUiCmd>& GetUiList() const { return Frame.Ui; }
	USunturnAssetLibrary* GetAssetLibrary() const;
	FSunturnDiagnostics& GetDiagnostics() { return Diagnostics; }
	void SetFontStatus(const ASunturnHUD& Hud);

protected:
	virtual void BeginPlay() override;
	// Puts the engine's scalability back as it was before F2 (in Play-in-Editor the editor
	// viewport shares those settings and would otherwise stay at the last F2 choice).
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void BindPlayerController();
	void HandleShellKeys(const FSunturnInput& Input);
	void WriteReportAndScreenshot();
	void UpdateAutoShot();
	void CycleQuality();
	// The AYARLAR screen's settings (the probe's revision): sound levels always; the window mode and the quality
	// when they change, never in a verification run (-RenderOffScreen, -SunturnShot, a replay).
	void ApplyUserSettings();
	void ReloadData();
	void BuildUi();
	// KF1 (probe_kf1.json): reads -SunturnCam= / -SunturnCamLook= / -SunturnCamFov= / -SunturnKf1*= once,
	// and hands them to the probe after every load (F5 reloads the file).
	void ReadKf1Switches();
	void ApplyKf1Switches();
	FSunturnDiagContext MakeDiagContext() const;
	// Ends the game through the engine's quit (the unattended quit, the end of a replay, Esc).
	void QuitThroughEngine(const FString& Why);
	// The light maquette's glow quads and motes (SunturnDirectorDemo.cpp).
	void ApplyDemoVisuals();
	void ClearDemoVisuals();
	// Body stage 2: the heroine's skeletal mesh, posed by the feel lab (Shell/SunturnBody.h).
	void ApplyBody(float DeltaSeconds);
	// The replay of the scripted play-through (-SunturnDemoReplay=<file>, -SunturnDemoReplayKeys;
	// SunturnDirectorDemo.cpp): one recorded update per rendered frame, a still picture and a capture
	// at every mark, the quit at the end.
	void UpdateDemoReplay(float DeltaSeconds, const FSunturnInput& Input, ASunturnPlayerController* Controller);
	void NoteReplayMarks();
	void HandOverReplayKeys(ASunturnPlayerController* Controller);
	// True while a mark's picture stands still (no update is stepped and no levels are handed over).
	bool IsReplayHolding() const;
	void RequestReplayCapture(const TArray<FString>& Names);
	void UpdateReplayCapture();

	// ---- components made in the constructor ----
	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY()
	TObjectPtr<UCameraComponent> Camera;

	// ---- subsystems (UObjects created in BeginPlay, kept alive by these UPROPERTYs) ----
	UPROPERTY()
	TObjectPtr<USunturnAssetLibrary> AssetLibrary;

	UPROPERTY()
	TObjectPtr<USunturnScenery> Scenery;

	UPROPERTY()
	TObjectPtr<USunturnSkyRig> SkyRig;

	UPROPERTY()
	TObjectPtr<USunturnCameraRig> CameraRig;

	UPROPERTY()
	TObjectPtr<USunturnAudio> Audio;

	// EXPERIMENT (-SunturnSkelTest=pose|anim, Shell/SunturnSkelTest.cpp); null unless the switch is given.
	UPROPERTY()
	TObjectPtr<USkinnedMeshComponent> SkelTest;

	// Body stage 2 (Shell/SunturnBody.h): her posed mesh; made the first time a frame has her body, null before.
	// (Kept with the other UPROPERTYs before the plain state: docs/BUGS.md B-030.)
	UPROPERTY()
	TObjectPtr<UPoseableMeshComponent> Body;

	// 3D clock & lantern staff locked onto Lale's live hand bone (kept before plain state: B-030).
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> BodyStaff;

	// ---- the light maquette's visuals (UPROPERTYs kept before the large plain state: see below) ----
	UPROPERTY()
	TMap<int32, TObjectPtr<UStaticMeshComponent>> DemoGlowComps;

	UPROPERTY()
	TMap<int32, TObjectPtr<UMaterialInstanceDynamic>> DemoGlowMids;

	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> DemoMoteComps;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> DemoMoteMids;

	// ---- plain C++ state ----
	TWeakObjectPtr<APlayerController> BoundController;
	FSunturnDiagnostics Diagnostics;
	FSunturnProbe Probe;
	FSunturnFrame Frame;
	FString DataDir;
	FString ProbeFile = TEXT("probe");   // -SunturnProbeFile=<name>: Data/<name>.json
	bool bDataDirFound = false;
	bool bSafeMode = false;
	int32 QualityPreset = -1;          // -1 = whatever the engine started with
	int32 StartScalabilityLevel = -1;  // overall level at BeginPlay (-1 = custom / unknown)
	bool bQualityChanged = false;      // F2 was pressed at least once
	FString QualityText;
	uint32 AppliedSettingsRevision = 0u;   // the probe's settings revision applied last (0 = none yet)
	int32 AppliedWindowMode = -1;
	int32 AppliedQuality = -1;
	float ElapsedSeconds = 0.0f;
	float NoticeShowAt = 0.0f;         // the F9 notice appears after the screenshot was taken
	float NoticeHideAt = 0.0f;
	TArray<FString> NoticeLines;
	bool bScreenshotRequested = false;
	// Automatic capture from the command line (-SunturnShot=<s>, -SunturnShotName=<tag>,
	// -SunturnShotQuit): the same as pressing F9 once, then optionally ending the game.
	bool bShotPending = false;
	float ShotAtSeconds = 0.0f;
	FString ShotTag;                   // empty = no extra copy of the report
	bool bShotQuit = false;
	float QuitAtSeconds = -1.0f;       // -1 = no quit planned
	FString QuitReason;                // logged when the planned quit happens
	float SmoothedFps = 0.0f;
	TArray<FString> FontLines;

	// ---- the light maquette (-SunturnProbeFile=probe_demo, -SunturnDemo, -SunturnDemoState=, -SunturnNoHud) ----
	bool bNoHud = false;                 // -SunturnNoHud: no HUD at all (stills; a KF1 letterbox stays)
	bool bMacroHandCam = false;          // -SunturnMacroHand (non-shipping only): close-up verification of closed fist grip
	bool bViewXOverride = false;         // -SunturnViewX=<m> (non-shipping only): inspect any X station along chapter
	float ViewXOverrideM = 0.0f;

	// ---- KF1 switches (kept so F5 can re-apply them) ----
	FString Kf1CameraKey;                // -SunturnCam=<key>
	bool bKf1Look = false;               // -SunturnCamLook=x,y,z (S, metres)
	FSunturnVecS Kf1Look;
	float Kf1Fov = -1.0f;                // -SunturnCamFov=<vertical degrees>
	TArray<TPair<FString, float>> Kf1Tuning;   // -SunturnKf1Ev= / Sky= / SkyLum= / Halo=
	bool bKf1Rayleigh = false;           // -SunturnKf1Rayleigh=r,g,b
	bool bSkelQuitPlanned = false;       // EXPERIMENT: the skeleton test's burst asked to quit
	bool bBodyTried = false;             // body stage 2: SunturnBody::Spawn was called (once a game)
	bool bBodyStaffTried = false;        // 3D clock staff spawn attempted
	FString BodyAssetId;                 // ... for this skeletal mesh id
	FLinearColor Kf1Rayleigh = FLinearColor(1.0f, 1.0f, 1.0f);

	// (the light maquette's UPROPERTY containers DemoGlowComps / DemoGlowMids / DemoMoteComps / DemoMoteMids are
	// declared above the plain C++ state: a reflected property's offset must fit in 16 bits, and the probe's state
	// grew past 64 KB in feel lab pass M; PC round M)
	TMap<int32, FLinearColor> DemoGlowApplied;   // colour + intensity last sent (A = intensity)
	bool bDemoUsesGlow = false;                  // the glow material was found when the visuals were made

	// ---- the replay (-SunturnDemoReplay=<file>, -SunturnDemoReplayKeys, -SunturnDemoReplayDelay=<s>) ----
	bool bReplayKeys = false;            // the recorded levels go through the player controller
	float ReplayStartAt = 10.0f;         // seconds after BeginPlay (the level, shaders and exposure settle)
	float ReplayBeganAt = 0.0f;          // when it started (for the frames-per-second line)
	float ReplayHoldUntil = -1.0f;       // a mark: the picture stands still until then
	float ReplayShotAt = -1.0f;          // ... and is captured at this time
	TArray<FString> ReplayHoldNames;     // replay_<nn>_<name>.png of the marks waiting for that capture
	TArray<FString> ReplayCaptureNames;  // a capture requested, waiting for the engine's ScreenShot file
	TArray<bool> ReplayCaptureFree;      // which ScreenShotNNNNN numbers were free when it was requested
	int32 ReplayCaptureFirst = 0;
	int32 ReplayCaptureFound = -1;
	float ReplayCaptureSince = 0.0f;
	float ReplayCaptureFoundAt = 0.0f;
	bool bReplayQuitPlanned = false;
	int32 ReplayKeyWaits = 0;            // frames the keys path waited for the controller to read the levels
	TArray<int32> ReplayStillSteps;      // -SunturnReplayStills=<step>:<name>,... (non-shipping): stills at those steps
	TArray<FString> ReplayStillNames;    // ... copied to <name>.png
};
