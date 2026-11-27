// SunturnDirector.cpp - see SunturnDirector.h.
#include "Shell/SunturnDirector.h"

#include "CoreMinimal.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/EngineTypes.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"       // IFileManager::Copy (the -SunturnShotName copy)
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/EngineVersion.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UObject/UObjectGlobals.h"

#include "Shell/SunturnAssetLibrary.h"
#include "Shell/SunturnAudio.h"
#include "Shell/SunturnCameraRig.h"
#include "Shell/SunturnFiles.h"
#include "Shell/SunturnHUD.h"
#include "Shell/SunturnPlayerController.h"
#include "Shell/SunturnProbeSky.h"
#include "Shell/SunturnScenery.h"
#include "Shell/SunturnSkelTest.h"
#include "Shell/SunturnSkyRig.h"

namespace
{
	// F2 cycles through these. Scalability levels: 0 Low, 1 Medium, 2 High, 3 Epic.
	struct FQualityPreset
	{
		int32 Level;
		bool bLumen;
		const TCHAR* Name;
	};

	const FQualityPreset QualityPresets[] = {
		{3, true, TEXT("Epic + Lumen")},
		{2, true, TEXT("High + Lumen")},
		{3, false, TEXT("Epic, Lumen off")},
		{1, false, TEXT("Medium, Lumen off")},
		{0, false, TEXT("Low, Lumen off")},
	};
	const int32 NumQualityPresets = int32(sizeof(QualityPresets) / sizeof(QualityPresets[0]));
}

ASunturnDirector::ASunturnDirector()
{
	PrimaryActorTick.bCanEverTick = true;

	// Constructor-only calls: CreateDefaultSubobject + SetupAttachment.
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SceneRoot->SetMobility(EComponentMobility::Movable);   // movable children need a movable parent
	SetRootComponent(SceneRoot);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetMobility(EComponentMobility::Movable);
	Camera->SetupAttachment(SceneRoot);
}

USunturnAssetLibrary* ASunturnDirector::GetAssetLibrary() const
{
	return AssetLibrary.Get();
}

void ASunturnDirector::SetFontStatus(const ASunturnHUD& Hud)
{
	FontLines.Reset();
	Hud.GetFontStatus(FontLines);
}

void ASunturnDirector::BeginPlay()
{
	Super::BeginPlay();

	bSafeMode = FParse::Param(FCommandLine::Get(), TEXT("SunturnSafe"));
	Diagnostics.Info(FString::Printf(TEXT("Sunturn shell starting, engine %s%s"),
		*FEngineVersion::Current().ToString(), bSafeMode ? TEXT(", safe mode (-SunturnSafe)") : TEXT("")));

	// -SunturnProbeFile=<name>: load Content/Sunturn/Data/<name>.json instead of probe.json.
	// Only a-z, 0-9 and _ are accepted (a plain file name, never a path).
	FString ProbeFileText;
	const bool bProbeFileGiven = FParse::Value(FCommandLine::Get(), TEXT("SunturnProbeFile="), ProbeFileText);
	if (bProbeFileGiven)
	{
		bool bNameOk = !ProbeFileText.IsEmpty();
		for (const TCHAR Ch : ProbeFileText)
		{
			bNameOk = bNameOk && ((Ch >= TEXT('a') && Ch <= TEXT('z')) || (Ch >= TEXT('0') && Ch <= TEXT('9')) || Ch == TEXT('_'));
		}
		if (bNameOk)
		{
			ProbeFile = ProbeFileText;
			Diagnostics.Info(FString::Printf(TEXT("-SunturnProbeFile=%s"), *ProbeFileText));
		}
		else
		{
			Diagnostics.Warn(FString::Printf(TEXT("-SunturnProbeFile=%s ignored (use only a-z, 0-9, _) - loading probe.json"), *ProbeFileText));
		}
	}

	// The light maquette: -SunturnDemo runs it (with probe_demo.json unless a probe file is named),
	// -SunturnDemoState=<name> starts in an authored state, -SunturnNoHud draws no HUD at all.
	const bool bForceDemo = FParse::Param(FCommandLine::Get(), TEXT("SunturnDemo"));
	FString DemoStateText;
	const bool bDemoStateGiven = FParse::Value(FCommandLine::Get(), TEXT("SunturnDemoState="), DemoStateText);
	// -SunturnDemoReplay=<file>: the maquette plays the recorded play-through from Data/<file> by itself
	// and checks itself (brief demo1_replay.md); -SunturnDemoReplayKeys sends it through the player
	// controller's key reading; -SunturnDemoReplayDelay=<s> waits that long for the level first.
	FString ReplayFileText;
	const bool bReplayGiven = FParse::Value(FCommandLine::Get(), TEXT("SunturnDemoReplay="), ReplayFileText);
	bool bReplayNameOk = bReplayGiven && !ReplayFileText.IsEmpty() && !ReplayFileText.Contains(TEXT(".."));
	for (const TCHAR Ch : ReplayFileText)
	{
		bReplayNameOk = bReplayNameOk && (FChar::IsAlnum(Ch) || Ch == TEXT('_') || Ch == TEXT('.') || Ch == TEXT('-'));
	}
	if (bReplayGiven && !bReplayNameOk)
	{
		Diagnostics.Warn(FString::Printf(TEXT("-SunturnDemoReplay=%s ignored (a plain file name in Content/Sunturn/Data: A-Z, a-z, 0-9, _ . -)"), *ReplayFileText));
	}
	bReplayKeys = FParse::Param(FCommandLine::Get(), TEXT("SunturnDemoReplayKeys"));
	FString ReplayDelayText;
	if (FParse::Value(FCommandLine::Get(), TEXT("SunturnDemoReplayDelay="), ReplayDelayText))
	{
		float Parsed = 0.0f;
		if (SunturnFiles::ParseFloat(ReplayDelayText, Parsed))
		{
			ReplayStartAt = FMath::Max(Parsed, 0.0f);
		}
		else
		{
			Diagnostics.Warn(FString::Printf(TEXT("-SunturnDemoReplayDelay=%s is not a number"), *ReplayDelayText));
		}
	}
	if ((bForceDemo || bDemoStateGiven || bReplayNameOk) && !bProbeFileGiven)
	{
		ProbeFile = TEXT("probe_demo");
	}
	Probe.SetForceDemo(bForceDemo || bReplayNameOk);
	if (bDemoStateGiven)
	{
		if (Probe.SetDemoState(DemoStateText))
		{
			Diagnostics.Info(FString::Printf(TEXT("-SunturnDemoState=%s"), *DemoStateText));
		}
		else
		{
			Diagnostics.Warn(FString::Printf(TEXT("-SunturnDemoState=%s is not a state (start t0d t1 t2 t0n t3 t4 t6 foil)"), *DemoStateText));
		}
	}
	bNoHud = FParse::Param(FCommandLine::Get(), TEXT("SunturnNoHud"));

	// ---- 1. data folder (TECH_SPEC 9.3 item 1) ----
	DataDir = SunturnFiles::DataDir();
	bDataDirFound = FPaths::DirectoryExists(DataDir);
	if (bDataDirFound)
	{
		Diagnostics.Info(FString::Printf(TEXT("data folder: %s"), *FPaths::ConvertRelativePathToFull(DataDir)));
	}
	else
	{
		Diagnostics.Error(FString::Printf(TEXT("data folder NOT FOUND: %s"), *FPaths::ConvertRelativePathToFull(DataDir)));
	}

	// ---- 2. subsystems (outer = this actor) ----
	AssetLibrary = NewObject<USunturnAssetLibrary>(this);
	Scenery = NewObject<USunturnScenery>(this);
	SkyRig = NewObject<USunturnSkyRig>(this);
	CameraRig = NewObject<USunturnCameraRig>(this);
	Audio = NewObject<USunturnAudio>(this);
	if (AssetLibrary == nullptr || Scenery == nullptr || SkyRig == nullptr || CameraRig == nullptr || Audio == nullptr)
	{
		Diagnostics.Error(TEXT("could not create the shell subsystems"));
		return;
	}
	AssetLibrary->Init(&Diagnostics);
	Scenery->Init(this, SceneRoot.Get(), AssetLibrary.Get(), &Diagnostics);
	CameraRig->Init(Camera.Get());
	Audio->Init(this, SceneRoot.Get(), AssetLibrary.Get(), &Diagnostics);

	// ---- 3. manifest + probe scene (TECH_SPEC 9.3 item 2: a missing manifest still boots) ----
	if (bDataDirFound)
	{
		AssetLibrary->LoadManifest(DataDir);
		Probe.Load(DataDir, ProbeFile, Diagnostics);
		Probe.RegisterPlaceholders(*AssetLibrary.Get());
		if (bReplayNameOk && Probe.LoadDemoReplay(DataDir, ReplayFileText, Diagnostics))
		{
			Diagnostics.Info(FString::Printf(TEXT("-SunturnDemoReplay=%s%s: starts %.1f s after the level begins"), *ReplayFileText,
				bReplayKeys ? TEXT(" -SunturnDemoReplayKeys") : TEXT(""), double(ReplayStartAt)));
		}
	}

	// EXPERIMENT: -SunturnSkelTest=pose|anim spawns a skinned test figure (see SunturnSkelTest.h).
	FString SkelMode;
	if (FParse::Value(FCommandLine::Get(), TEXT("SunturnSkelTest="), SkelMode))
	{
		SkelTest = SunturnSkelTest::Spawn(this, SceneRoot.Get(), SkelMode, Diagnostics);
	}

	// The sky rig reads the manifest (optional enhancement materials), so it comes after it.
	SkyRig->Create(this, SceneRoot.Get(), AssetLibrary.Get(), &Diagnostics, bSafeMode);

	// ---- 4. command line: -SunturnHour=<h> (parsed with our locale-proof parser) ----
	FString HourText;
	if (FParse::Value(FCommandLine::Get(), TEXT("SunturnHour="), HourText))
	{
		float Parsed = 0.0f;
		if (SunturnFiles::ParseFloat(HourText, Parsed))
		{
			Probe.SetHour(Parsed);
			Diagnostics.Info(FString::Printf(TEXT("-SunturnHour=%s"), *HourText));
		}
		else
		{
			Diagnostics.Warn(FString::Printf(TEXT("-SunturnHour=%s is not a number"), *HourText));
		}
	}

	// -SunturnShot=<s>: press "F9" by itself <s> seconds after this BeginPlay (counted in Tick).
	FString ShotText;
	if (FParse::Value(FCommandLine::Get(), TEXT("SunturnShot="), ShotText))
	{
		float Parsed = 0.0f;
		if (SunturnFiles::ParseFloat(ShotText, Parsed))
		{
			bShotPending = true;
			ShotAtSeconds = FMath::Max(Parsed, 0.0f);
			Diagnostics.Info(FString::Printf(TEXT("-SunturnShot=%s"), *ShotText));
		}
		else
		{
			Diagnostics.Warn(FString::Printf(TEXT("-SunturnShot=%s is not a number"), *ShotText));
		}
	}
	// -SunturnShotName=<tag>: also keep a copy as Saved/SunturnDiagnostics-<tag>.txt.
	// Only letters, digits and _ are accepted, so the tag is always a safe file name.
	FString TagText;
	if (FParse::Value(FCommandLine::Get(), TEXT("SunturnShotName="), TagText))
	{
		bool bTagOk = !TagText.IsEmpty();
		for (const TCHAR Ch : TagText)
		{
			bTagOk = bTagOk && (FChar::IsAlnum(Ch) || Ch == TEXT('_'));
		}
		if (bTagOk)
		{
			ShotTag = TagText;
		}
		else
		{
			Diagnostics.Warn(FString::Printf(TEXT("-SunturnShotName=%s ignored (use only A-Z, a-z, 0-9, _)"), *TagText));
		}
	}
	// -SunturnShotQuit: end the game about 3 seconds after the capture.
	bShotQuit = FParse::Param(FCommandLine::Get(), TEXT("SunturnShotQuit"));
	if (bShotQuit)
	{
		QuitReason = TEXT("-SunturnShotQuit: ending the game");
	}

	UGameUserSettings* UserSettings = UGameUserSettings::GetGameUserSettings();
	const int32 StartLevel = (UserSettings != nullptr) ? UserSettings->GetOverallScalabilityLevel() : -1;
	StartScalabilityLevel = StartLevel;
	QualityText = FString::Printf(TEXT("start (scalability %d) + Lumen"), StartLevel);

	// ---- 5. the player controller may not exist yet; Tick keeps trying ----
	BindPlayerController();
}

void ASunturnDirector::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// The feel lab's session record: written now, so a quit (Esc) keeps the last seconds and a
	// session shorter than its 10 s autosave still leaves a file (does nothing outside the lab).
	Probe.FlushFeelSession();
	if (bQualityChanged && StartScalabilityLevel >= 0)
	{
		UGameUserSettings* UserSettings = UGameUserSettings::GetGameUserSettings();
		if (UserSettings != nullptr)
		{
			UserSettings->SetOverallScalabilityLevel(StartScalabilityLevel);
			UserSettings->ApplyNonResolutionSettings();
			Diagnostics.Info(FString::Printf(TEXT("quality restored to scalability %d (as before F2)"), StartScalabilityLevel));
		}
	}
	Super::EndPlay(EndPlayReason);
}

void ASunturnDirector::BindPlayerController()
{
	APlayerController* Controller = BoundController.Get();
	if (Controller == nullptr)
	{
		Controller = UGameplayStatics::GetPlayerController(this, 0);
		if (Controller == nullptr)
		{
			return;   // not spawned yet - try again next frame
		}
		BoundController = Controller;
		// Tick after the controller, so this frame's input is already polled.
		AddTickPrerequisiteActor(Controller);
		ASunturnPlayerController* SunturnController = Cast<ASunturnPlayerController>(Controller);
		if (SunturnController != nullptr)
		{
			SunturnController->SetDirector(this);
			Diagnostics.Info(TEXT("player controller bound"));
		}
		else
		{
			Diagnostics.Error(TEXT("player controller is not ASunturnPlayerController - no input, no HUD (check GlobalDefaultGameMode)"));
		}
	}
	// We are the camera. Re-assert it if anything else took the view.
	if (Controller->GetViewTarget() != this)
	{
		Controller->SetViewTarget(this);
	}
}

void ASunturnDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (AssetLibrary == nullptr || Scenery == nullptr || SkyRig == nullptr || CameraRig == nullptr || Audio == nullptr)
	{
		return;
	}
	ElapsedSeconds += DeltaSeconds;
	if (DeltaSeconds > 1e-4f)
	{
		const float Fps = 1.0f / DeltaSeconds;
		SmoothedFps = (SmoothedFps <= 0.0f) ? Fps : FMath::Lerp(SmoothedFps, Fps, 0.05f);
	}

	// 1. input
	BindPlayerController();
	APlayerController* Controller = BoundController.Get();
	FSunturnInput Input;
	ASunturnPlayerController* SunturnController = Cast<ASunturnPlayerController>(Controller);
	if (SunturnController != nullptr)
	{
		Input = SunturnController->ConsumeInput();
		// Esc ends the game (the same engine quit as the unattended runs).
		if (SunturnController->ConsumeEscape())
		{
			QuitThroughEngine(TEXT("Esc: ending the game"));
		}
	}

	// 2. shell keys (and the automatic F9 of -SunturnShot)
	HandleShellKeys(Input);
	UpdateAutoShot();

	// 3. simulation -> frame, 4. apply
	Frame.Rumble = FSunturnRumbleState();   // the simulation sets the motor levels each frame (feel lab)
	if (bDataDirFound)
	{
		if (Probe.HasDemoReplay())
		{
			UpdateDemoReplay(DeltaSeconds, Input, SunturnController);   // the record drives the game
		}
		else
		{
			Probe.Update(DeltaSeconds, Input, Frame);
		}
		Scenery->ApplyStatics(Frame.Statics, Frame.StaticRevision);
		Scenery->ApplyDynamics(Frame.Dynamics);
		Scenery->ApplyLights(Frame.Lights);
		ApplyDemoVisuals();
		Audio->ApplyAmbience(Frame.Ambience);
	}
	else
	{
		// No data: no scene. Keep a calm noon sky so the message stays readable.
		float Lamp = 0.0f;
		float Daylight = 1.0f;
		SunturnProbeSky::Evaluate(12.0f, Frame.Sky, Lamp, Daylight);
	}
	SkyRig->Apply(Frame.Sky);
	if (SkelTest != nullptr)
	{
		SunturnSkelTest::Update(SkelTest.Get(), ElapsedSeconds, Diagnostics);   // EXPERIMENT
	}
	CameraRig->Apply(Frame.Camera, Controller);
	if (SunturnController != nullptr)
	{
		SunturnController->SetMotorLevels(Frame.Rumble.Low, Frame.Rumble.High);   // 0 / 0 stops the motors
	}

	// 5. UI
	BuildUi();
}

void ASunturnDirector::HandleShellKeys(const FSunturnInput& Input)
{
	const bool bAnyKey = Input.bToggleOverlay || Input.bCycleQuality || Input.bReloadData || Input.bWriteReport;
	if (bAnyKey && Audio != nullptr && !Probe.GetUiSelectSound().IsEmpty())
	{
		Audio->PlayUi(Probe.GetUiSelectSound());
	}
	if (Input.bToggleOverlay)
	{
		Diagnostics.ToggleOverlay();
	}
	if (Input.bCycleQuality)
	{
		CycleQuality();
	}
	if (Input.bReloadData)
	{
		ReloadData();
	}
	if (Input.bWriteReport)
	{
		WriteReportAndScreenshot();
	}
}

void ASunturnDirector::WriteReportAndScreenshot()
{
	// 1. Screenshot: the engine's own "shot showui" console command (the same command Epic's
	//    F9 debug key runs). The engine saves it at the end of this frame as
	//    Saved/Screenshots/<platform>/ScreenShotNNNNN.png.
	UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("shot showui"), BoundController.Get());
	bScreenshotRequested = true;

	// 2. The text report (it says where both files are).
	FString ReportPath;
	const bool bOk = Diagnostics.WriteReport(MakeDiagContext(), ReportPath);

	// 3. A short notice on screen (Turkish first). It appears half a second later, so it is
	//    not in the screenshot itself, and stays for ten seconds.
	const FString ShotDir = FSunturnDiagnostics::GetScreenshotDir();
	NoticeLines.Reset();
	if (bOk)
	{
		NoticeLines.Add(FString(TEXT("Rapor yaz\u0131ld\u0131: ")) + ReportPath);
		NoticeLines.Add(FString(TEXT("Ekran g\u00F6r\u00FCnt\u00FCs\u00FC: bu klas\u00F6rdeki en yeni ScreenShot dosyas\u0131: ")) + ShotDir);
		NoticeLines.Add(FString(TEXT("Report written: ")) + ReportPath);
		NoticeLines.Add(FString(TEXT("Screenshot: the newest ScreenShot file in ")) + ShotDir);
	}
	else
	{
		NoticeLines.Add(FString(TEXT("Rapor yaz\u0131lamad\u0131: ")) + ReportPath);
		NoticeLines.Add(TEXT("Proje klas\u00F6r\u00FCn\u00FCn yaz\u0131labilir oldu\u011Funu kontrol edin (OneDrive / salt okunur de\u011Fil) ve F9'a tekrar bas\u0131n."));
		NoticeLines.Add(FString(TEXT("Could not write the report: ")) + ReportPath);
		NoticeLines.Add(TEXT("Check that the project folder is writable (not read-only, not syncing) and press F9 again."));
	}
	NoticeShowAt = ElapsedSeconds + 0.5f;
	NoticeHideAt = ElapsedSeconds + 10.5f;
}

void ASunturnDirector::UpdateAutoShot()
{
	// ElapsedSeconds is the sum of Tick's DeltaSeconds since BeginPlay.
	if (bShotPending && ElapsedSeconds >= ShotAtSeconds)
	{
		bShotPending = false;
		Diagnostics.Info(TEXT("-SunturnShot: automatic F9"));
		WriteReportAndScreenshot();   // exactly what F9 does
		if (!ShotTag.IsEmpty())
		{
			const FString ReportPath = FSunturnDiagnostics::GetReportPath();
			const FString TagPath = FPaths::Combine(FPaths::GetPath(ReportPath), FString::Printf(TEXT("SunturnDiagnostics-%s.txt"), *ShotTag));
			if (IFileManager::Get().Copy(*TagPath, *ReportPath) != COPY_OK)
			{
				Diagnostics.Warn(FString::Printf(TEXT("could not copy the report to %s"), *TagPath));
			}
		}
		if (bShotQuit)
		{
			QuitAtSeconds = ElapsedSeconds + 3.0f;   // leave time for the screenshot to be saved
		}
	}
	if (QuitAtSeconds >= 0.0f && ElapsedSeconds >= QuitAtSeconds)
	{
		QuitAtSeconds = -1.0f;
		QuitThroughEngine(QuitReason.IsEmpty() ? FString(TEXT("ending the game")) : QuitReason);
	}
}

void ASunturnDirector::QuitThroughEngine(const FString& Why)
{
	Diagnostics.Info(Why);
	// The feel lab's session record, before the engine's quit (Esc, -SunturnShotQuit, a finished
	// replay): EndPlay writes it again if anything changed; a session of any length leaves a file.
	Probe.FlushFeelSession();
	// The engine's "quit" command. In Play-in-Editor it only ends the Play session
	// (ULocalPlayer::HandleExitCommand closes the PIE viewport), never the editor. It carries no exit
	// code: a replay's result is its "replay finished: ... RESULT" log line.
	UKismetSystemLibrary::QuitGame(this, BoundController.Get(), EQuitPreference::Quit, false);
}

void ASunturnDirector::CycleQuality()
{
	QualityPreset = (QualityPreset + 1) % NumQualityPresets;
	const FQualityPreset& Preset = QualityPresets[QualityPreset];
	// Scalability through the game user settings (not raw cvars, which would override the
	// quality menu for good). Lumen on/off per view through the sky rig's post-process.
	UGameUserSettings* UserSettings = UGameUserSettings::GetGameUserSettings();
	if (UserSettings != nullptr)
	{
		UserSettings->SetOverallScalabilityLevel(Preset.Level);
		UserSettings->ApplyNonResolutionSettings();
		bQualityChanged = true;   // EndPlay puts the start level back
	}
	if (SkyRig != nullptr)
	{
		SkyRig->SetLumenEnabled(Preset.bLumen);
	}
	QualityText = Preset.Name;
	Diagnostics.Info(FString::Printf(TEXT("F2 quality: %s"), Preset.Name));
}

void ASunturnDirector::ReloadData()
{
	Diagnostics.Info(FString::Printf(TEXT("F5: reloading %s.json and gen_manifest.json"), *ProbeFile));
	bDataDirFound = FPaths::DirectoryExists(DataDir);
	if (Scenery != nullptr)
	{
		Scenery->Clear();
	}
	if (Audio != nullptr)
	{
		Audio->Clear();
	}
	ClearDemoVisuals();
	if (!bDataDirFound || AssetLibrary == nullptr)
	{
		Diagnostics.Error(TEXT("data folder still missing"));
		return;
	}
	AssetLibrary->LoadManifest(DataDir);
	Probe.Load(DataDir, ProbeFile, Diagnostics);
	Probe.RegisterPlaceholders(*AssetLibrary.Get());
}

FSunturnDiagContext ASunturnDirector::MakeDiagContext() const
{
	FSunturnDiagContext Ctx;
	Ctx.Library = AssetLibrary.Get();
	Ctx.Scenery = Scenery.Get();
	Ctx.SkyRig = SkyRig.Get();
	Ctx.Audio = Audio.Get();
	Ctx.Frame = &Frame;
	Ctx.Fps = SmoothedFps;
	Ctx.QualityText = QualityText;
	Ctx.bSafeMode = bSafeMode;
	Ctx.DataDir = DataDir;
	Ctx.bDataDirFound = bDataDirFound;
	Ctx.ProbeStatus = Probe.GetStatus();
	Ctx.FontLines = FontLines;
	if (CameraRig != nullptr)
	{
		Ctx.ViewportX = CameraRig->GetViewportX();
		Ctx.ViewportY = CameraRig->GetViewportY();
	}
	Ctx.bPlayerControllerFound = BoundController.IsValid();
	if (const ASunturnPlayerController* SunturnController = Cast<ASunturnPlayerController>(BoundController.Get()))
	{
		Ctx.DebugKeysNote = SunturnController->GetDebugKeysNote();
	}
	Ctx.bScreenshotRequested = bScreenshotRequested;
	return Ctx;
}

void ASunturnDirector::BuildUi()
{
	Frame.Ui.Reset();
	if (bNoHud)
	{
		return;   // -SunturnNoHud: stills without any HUD
	}
	FSunturnProbeUiInfo Info;
	Info.bDataDirMissing = !bDataDirFound;
	Info.bImportNotRun = (AssetLibrary != nullptr) && !AssetLibrary->HasManifest();
	if (AssetLibrary != nullptr)
	{
		for (const FString& Id : Probe.GetCalibrationIds())
		{
			if (AssetLibrary->IsAssetMissing(Id))
			{
				Info.MissingCalibration.Add(Id);
			}
		}
	}
	Info.QualityText = QualityText;
	Info.bSafeMode = bSafeMode;
	if (ElapsedSeconds >= NoticeShowAt && ElapsedSeconds < NoticeHideAt)
	{
		Info.NoticeLines = NoticeLines;
	}
	Probe.BuildUi(Info, Frame.Ui);
	if (Diagnostics.IsOverlayOn())
	{
		Diagnostics.AppendOverlay(MakeDiagContext(), Frame.Ui);
	}
}
