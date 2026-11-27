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
class UCameraComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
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
	void ReloadData();
	void BuildUi();
	FSunturnDiagContext MakeDiagContext() const;
	// The light maquette's glow quads and motes (SunturnDirectorDemo.cpp).
	void ApplyDemoVisuals();
	void ClearDemoVisuals();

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
	float SmoothedFps = 0.0f;
	TArray<FString> FontLines;

	// ---- the light maquette (-SunturnProbeFile=probe_demo, -SunturnDemo, -SunturnDemoState=, -SunturnNoHud) ----
	bool bNoHud = false;                 // -SunturnNoHud: no HUD at all (stills)

	UPROPERTY()
	TMap<int32, TObjectPtr<UStaticMeshComponent>> DemoGlowComps;

	UPROPERTY()
	TMap<int32, TObjectPtr<UMaterialInstanceDynamic>> DemoGlowMids;

	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> DemoMoteComps;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> DemoMoteMids;

	TMap<int32, FLinearColor> DemoGlowApplied;   // colour + intensity last sent (A = intensity)
	bool bDemoUsesGlow = false;                  // the glow material was found when the visuals were made
};
