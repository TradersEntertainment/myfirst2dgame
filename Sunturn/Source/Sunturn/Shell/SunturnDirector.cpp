// SunturnDirector.cpp - see SunturnDirector.h.
#include "Shell/SunturnDirector.h"

#include "CoreMinimal.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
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
#include "Shell/SunturnBody.h"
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

#if !UE_BUILD_SHIPPING
	// -SunturnMacroHand (not in Shipping): the camera at hand's length from her right fist (the grip of her staff), on
	// the fist's own side of her body: when she faces left her right fist is on the far side, and the camera goes round
	// to it. Every length is scaled with her picture (SunturnBody::PictureScale). -SunturnMacroHandPose=idle,run,jump,strike
	// (any of them, in that order or another) takes one still per named moment, macro_hand_<moment>.png beside the
	// screenshots, the first time her state shows it, then ends the game: the PC's stills of the grip (REWORK_2026_12.md
	// section 14, verify_hand_grip_macro.png), whoever drives her (a replay, or the hands).
	struct FMacroHandStills
	{
		TArray<FString> Poses;
		int32 Next = 0;
		float HeldSeconds = 0.0f;
		float WaitedSeconds = 0.0f;
		bool bDone = false;
	};
	FMacroHandStills MacroHandStills;

	struct FMacroHandView
	{
		FSunturnVecS Grip;
		FSunturnVecS Eye;
		float Distance = 0.86f;
		bool bFarSide = false;
	};

	FMacroHandView MacroHandViewOf(const UStaticMeshComponent& Staff, const FSunturnBodyState& Body)
	{
		FMacroHandView View;
		const FVector GripUE = Staff.GetRelativeLocation();
		View.Grip = FSunturnVecS(float(GripUE.X / 100.0), float(GripUE.Z / 100.0), float(-GripUE.Y / 100.0));
		const float Scale = SunturnBody::PictureScale();
		const float Face = (Body.Facing < 0) ? -1.0f : 1.0f;
		// her fist's depth from her body's line (S: +Z away from the camera); level with it, her facing decides
		const float Depth = View.Grip.Z - Body.FeetPos.Z;
		View.bFarSide = Depth > 0.01f || (Depth >= -0.01f && Face < 0.0f);
		View.Distance = 0.86f * Scale;
		View.Eye = FSunturnVecS(View.Grip.X + Face * 0.14f * Scale, View.Grip.Y + 0.05f * Scale,
			View.Grip.Z + (View.bFarSide ? View.Distance : -View.Distance));
		return View;
	}

	// The moment a still waits for: idle (standing, not striking, for 0.6 s), run (at 85 % of her run speed or more for
	// 0.3 s), jump (rising faster than 2 m/s, no plant or strike), strike (the core's sweep from its fifth step).
	bool MacroHandMoment(const FString& Pose, const FSunturnBodyState& Body, float& OutHoldSeconds)
	{
		const float Scale = SunturnBody::PictureScale();
		OutHoldSeconds = 0.0f;
		if (Pose == TEXT("idle"))
		{
			OutHoldSeconds = 0.6f;
			return Body.bGrounded && !Body.bStriking && !Body.bPlantOrVault && Body.SpeedX < 0.2f * Scale;
		}
		if (Pose == TEXT("run"))
		{
			OutHoldSeconds = 0.3f;
			return Body.bGrounded && !Body.bStriking && Body.SpeedX >= 0.85f * Body.RunSpeed;
		}
		if (Pose == TEXT("jump"))
		{
			return !Body.bGrounded && !Body.bStriking && !Body.bPlantOrVault && Body.VelY > 2.0f;
		}
		if (Pose == TEXT("strike"))
		{
			return Body.bStriking && Body.StrikeStep >= 5;
		}
		return false;
	}
#endif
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
#if !UE_BUILD_SHIPPING
	// -SunturnReplayStills=<step>:<name>,... (the rework's PC round): during a replay, a still after that many recorded
	// steps, held and captured as a mark's is, copied to <name>.png (names: A-Z, a-z, 0-9, _)
	FString StillsText;
	// bShouldStopOnSeparator = false: by default FParse::Value ends the value at a comma (Misc/Parse.h:71; PC round 9)
	if (FParse::Value(FCommandLine::Get(), TEXT("SunturnReplayStills="), StillsText, false))
	{
		TArray<FString> Items;
		StillsText.ParseIntoArray(Items, TEXT(","), true);
		for (const FString& Item : Items)
		{
			TArray<FString> Pair;
			Item.ParseIntoArray(Pair, TEXT(":"), true);
			float StepValue = -1.0f;
			bool bNameOk = Pair.Num() == 2 && !Pair[1].IsEmpty();
			if (Pair.Num() == 2)
			{
				for (const TCHAR Ch : Pair[1])
				{
					bNameOk = bNameOk && (FChar::IsAlnum(Ch) || Ch == TEXT('_'));
				}
			}
			if (bNameOk && SunturnFiles::ParseFloat(Pair[0], StepValue) && StepValue >= 0.0f)
			{
				ReplayStillSteps.Add(FMath::RoundToInt(StepValue));
				ReplayStillNames.Add(Pair[1]);
				Diagnostics.Info(FString::Printf(TEXT("-SunturnReplayStills: a still at step %d as %s.png"), FMath::RoundToInt(StepValue), *Pair[1]));
			}
			else
			{
				Diagnostics.Warn(FString::Printf(TEXT("-SunturnReplayStills: '%s' ignored (<step>:<name>, the name A-Z, a-z, 0-9, _)"), *Item));
			}
		}
	}
#endif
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
#if !UE_BUILD_SHIPPING
	bMacroHandCam = FParse::Param(FCommandLine::Get(), TEXT("SunturnMacroHand"));
	// -SunturnMacroHandPose=idle,run,jump,strike: the macro camera (implied) and one still per named moment, then the end.
	FString MacroPoseText;
	// bShouldStopOnSeparator = false: by default FParse::Value ends the value at a comma (Misc/Parse.h:71; PC round 9)
	if (FParse::Value(FCommandLine::Get(), TEXT("SunturnMacroHandPose="), MacroPoseText, false))
	{
		TArray<FString> MacroParts;
		MacroPoseText.ToLower().ParseIntoArray(MacroParts, TEXT(","), true);
		for (const FString& Part : MacroParts)
		{
			const FString Pose = Part.TrimStartAndEnd();
			if (Pose == TEXT("idle") || Pose == TEXT("run") || Pose == TEXT("jump") || Pose == TEXT("strike"))
			{
				MacroHandStills.Poses.Add(Pose);
			}
			else
			{
				Diagnostics.Warn(FString::Printf(TEXT("-SunturnMacroHandPose: %s is not a moment (idle, run, jump, strike)"), *Pose));
			}
		}
		bMacroHandCam = true;
		Diagnostics.Info(FString::Printf(TEXT("-SunturnMacroHandPose=%s: %d still(s) of her grip, then the game ends"), *MacroPoseText,
			MacroHandStills.Poses.Num()));
	}
	FString ViewXText;
	if (FParse::Value(FCommandLine::Get(), TEXT("SunturnViewX="), ViewXText) && SunturnFiles::ParseFloat(ViewXText, ViewXOverrideM))
	{
		bViewXOverride = true;
	}
#endif
	ReadKf1Switches();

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
	{
		FString EarlyShotText;
		const bool bEarlyShot = FParse::Value(FCommandLine::Get(), TEXT("SunturnShot="), EarlyShotText);
		bool bSkipTitle = bEarlyShot || bReplayNameOk || bNoHud || bProbeFileGiven;
#if !UE_BUILD_SHIPPING
		if (bViewXOverride || bMacroHandCam)
		{
			bSkipTitle = true;
		}
		if (FParse::Param(FCommandLine::Get(), TEXT("SunturnShowTitle")))
		{
			bSkipTitle = false;
			Probe.SetInitialUiMode(1);
		}
		else if (FParse::Param(FCommandLine::Get(), TEXT("SunturnShowBook")))
		{
			bSkipTitle = true;
			Probe.SetInitialUiMode(2);
		}
		else if (FParse::Param(FCommandLine::Get(), TEXT("SunturnShowSettings")))
		{
			bSkipTitle = true;
			Probe.SetInitialUiMode(4);   // AYARLAR over the title screen
		}
		// -SunturnLang=en|tr: the language for this run only (verification stills); the player's file is untouched.
		FString LangText;
		if (FParse::Value(FCommandLine::Get(), TEXT("SunturnLang="), LangText))
		{
			Probe.SetForcedLanguage(LangText.Equals(TEXT("en"), ESearchCase::IgnoreCase) ? 1 : 0);
		}
		// v1.0 stills: the townsperson's talk open, each country's Time Seam moment at once, the Saatli morning at <s>.
		if (FParse::Param(FCommandLine::Get(), TEXT("SunturnNpcTalk")))
		{
			bSkipTitle = true;
			Probe.SetForcedNpcTalk(true);
		}
		if (FParse::Param(FCommandLine::Get(), TEXT("SunturnSeamFx")))
		{
			bSkipTitle = true;
			Probe.SetForcedSeamFx(true);
		}
		FString StartXText;
		float StartX = 0.0f;
		if (FParse::Value(FCommandLine::Get(), TEXT("SunturnStartX="), StartXText) && SunturnFiles::ParseFloat(StartXText, StartX))
		{
			bSkipTitle = true;
			Probe.SetForcedStartX(StartX);
		}
		FString FinaleText;
		float FinaleSeconds = 0.0f;
		if (FParse::Value(FCommandLine::Get(), TEXT("SunturnFinale="), FinaleText) && SunturnFiles::ParseFloat(FinaleText, FinaleSeconds))
		{
			bSkipTitle = true;
			Probe.SetForcedFinaleTime(FMath::Max(0.0f, FinaleSeconds));
		}
		if (FParse::Param(FCommandLine::Get(), TEXT("SunturnEnterDiorama")))
		{
			bSkipTitle = true;
			Probe.SetDemoDioramaMode(2);
		}
		else if (FParse::Param(FCommandLine::Get(), TEXT("SunturnPartDiorama")))
		{
			bSkipTitle = true;
			Probe.SetDemoDioramaMode(1);
		}
#endif
		Probe.SetSkipTitleOnBoot(bSkipTitle);
	}
	// A replay was asked for (-SunturnDemoReplay): the probe writes nothing to the owner's progress file in this run, from
	// its first load on (8.4; the repair after the integration's review: the load's first write came before the record was
	// read, and a write without the gear erased his gear). Even when the record then fails to load: a test run.
	Probe.SetReplayRequested(bReplayNameOk);
	if (bDataDirFound)
	{
		AssetLibrary->LoadManifest(DataDir);
		Probe.Load(DataDir, ProbeFile, Diagnostics);
		Probe.RegisterPlaceholders(*AssetLibrary.Get());
		Probe.PlaceFeelBackdrop(*AssetLibrary.Get(), Diagnostics);
		ApplyKf1Switches();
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
		if (Probe.IsKf1())
		{
			Diagnostics.Info(FString::Printf(TEXT("-SunturnHour=%s ignored: KF1 is a fixed frame (its hour is in the file)"), *HourText));
		}
		else if (SunturnFiles::ParseFloat(HourText, Parsed))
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
		// Outside live feel-lab chapters (or during replay), Esc still exits directly;
		// inside live chapters Esc opens the Pause Menu / closes the Book of Hours cleanly.
		if (SunturnController->ConsumeEscape() && (!Probe.IsFeelLab() || Probe.HasDemoReplay()))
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
			if (Probe.ConsumeQuitRequest())
			{
				QuitThroughEngine(TEXT("Menu quit: ending the game"));
			}
			FString NextProbeStem;
			if (Probe.ConsumeChapterSwitch(NextProbeStem))
			{
				ProbeFile = NextProbeStem;
				if (Audio != nullptr)
				{
					Audio->PlayOneShot(TEXT("tun_wind_gust_4"), 0.60f, 1.0f);   // ruling 32: the old town bell is retired
				}
				ReloadData();
				Probe.Update(0.0f, FSunturnInput(), Frame);
			}
			ApplyUserSettings();
			if (Probe.IsFeelLab() && Audio != nullptr)
			{
				for (const FSunturnSoundCue& Cue : Probe.GetFeelSoundCues())
				{
					Audio->PlayOneShot(Cue.Id, Cue.Volume, Cue.Pitch);
				}
				Audio->SetMusic(Probe.GetDesiredMusic());
			}
		}
		Scenery->ApplyStatics(Frame.Statics, Frame.StaticEmission, Frame.StaticRevision);
		Scenery->SetStaticAssetsHidden(Frame.HiddenStaticAssets);   // a region's own look (the memory dungeon: no street cards)
		Scenery->ApplyDynamics(Frame.Dynamics);
		ApplyBody(DeltaSeconds);
#if !UE_BUILD_SHIPPING
		if (bMacroHandCam && BodyStaff != nullptr && BodyStaff->IsVisible())
		{
			// -SunturnMacroHand: a soft fill from the camera's side, so that a fist on the far side of her is not black.
			const FMacroHandView View = MacroHandViewOf(*BodyStaff.Get(), Frame.Body);
			FSunturnLightState Fill;
			Fill.Id = 5199;
			Fill.Pos = View.Eye;
			Fill.Color = FLinearColor(1.0f, 0.95f, 0.88f);
			Fill.IntensityCd = 0.6f;
			Fill.RadiusM = 2.0f * View.Distance;
			Fill.SourceRadiusM = 0.1f;
			Fill.bShadows = false;
			Fill.VolumetricScattering = 0.0f;
			Frame.Lights.Add(Fill);
		}
#endif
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
		// EXPERIMENT (SunturnSkelTest.h). Its burst of captures uses the replay's capture path.
		FString CaptureName;
		bool bSkelFinished = false;
		SunturnSkelTest::Update(SkelTest.Get(), ElapsedSeconds, ReplayCaptureNames.Num() > 0, CaptureName, bSkelFinished, Diagnostics);
		if (!CaptureName.IsEmpty())
		{
			RequestReplayCapture(TArray<FString>{ CaptureName });
		}
		if (!Probe.HasDemoReplay())
		{
			UpdateReplayCapture();   // the replay calls it itself
		}
		if (bSkelFinished && !bSkelQuitPlanned)
		{
			bSkelQuitPlanned = true;
			Diagnostics.Info(TEXT("skeltest dump: burst finished"));
			QuitReason = TEXT("skeltest dump: burst finished, ending the game");
			QuitAtSeconds = ElapsedSeconds + 1.0f;
		}
		SunturnSkelTest::OverrideCamera(SkelTest.Get(), Frame.Camera);
	}
#if !UE_BUILD_SHIPPING
	if (bViewXOverride)
	{
		Frame.Camera.Pos.X = ViewXOverrideM;
		Frame.Camera.Target.X = ViewXOverrideM;
	}
	const bool bMacroFramed = bMacroHandCam && BodyStaff != nullptr && BodyStaff->IsVisible();
	FMacroHandView MacroView;
	if (bMacroFramed)
	{
		// facing-aware: on her fist's own side of her body, a little ahead of her, at hand's length scaled with her
		MacroView = MacroHandViewOf(*BodyStaff.Get(), Frame.Body);
		const float Scale = SunturnBody::PictureScale();
		Frame.Camera.Pos = MacroView.Eye;
		Frame.Camera.Target = FSunturnVecS(MacroView.Grip.X, MacroView.Grip.Y + 0.01f * Scale, MacroView.Grip.Z);
		Frame.Camera.FovVDeg = 22.0f;
		Frame.Camera.FocusDistanceM = MacroView.Distance;
		Frame.Camera.ApertureFstop = 5.6f;
	}
	// -SunturnMacroHandPose: one still per moment while the grip is framed, through the replay's capture (free when no
	// capture waits and no replay picture is held), the first time her state shows it; a moment not taken in 120 s is
	// given up (no staff, or never that state), so the run always ends.
	FMacroHandStills& Stills = MacroHandStills;
	if (Stills.Poses.Num() > 0 && !Stills.bDone)
	{
		if (!Probe.HasDemoReplay())
		{
			UpdateReplayCapture();   // the replay calls it itself
		}
		const bool bCaptureFree = ReplayCaptureNames.Num() == 0 && !(Probe.HasDemoReplay() && IsReplayHolding());
		if (Stills.Next < Stills.Poses.Num())
		{
			const FString& Pose = Stills.Poses[Stills.Next];
			float HoldSeconds = 0.0f;
			const bool bShown = bMacroFramed && MacroHandMoment(Pose, Frame.Body, HoldSeconds);
			Stills.HeldSeconds = bShown ? Stills.HeldSeconds + DeltaSeconds : 0.0f;
			Stills.WaitedSeconds += DeltaSeconds;
			if (bShown && Stills.HeldSeconds >= HoldSeconds && bCaptureFree)
			{
				RequestReplayCapture(TArray<FString>{ FString::Printf(TEXT("macro_hand_%s.png"), *Pose) });
				Diagnostics.Info(FString::Printf(TEXT("macro hand: %s (facing %s, her fist on the %s side, grip at %.2f, %.2f, %.2f m, camera %.2f m from it)"),
					*Pose, (Frame.Body.Facing < 0) ? TEXT("left") : TEXT("right"), MacroView.bFarSide ? TEXT("far") : TEXT("near"),
					double(MacroView.Grip.X), double(MacroView.Grip.Y), double(MacroView.Grip.Z), double(MacroView.Distance)));
				++Stills.Next;
				Stills.HeldSeconds = 0.0f;
				Stills.WaitedSeconds = 0.0f;
			}
			else if (Stills.WaitedSeconds > 120.0f)
			{
				Diagnostics.Warn(FString::Printf(TEXT("macro hand: no %s framed in 120 s: that still is not taken"), *Pose));
				++Stills.Next;
				Stills.HeldSeconds = 0.0f;
				Stills.WaitedSeconds = 0.0f;
			}
		}
		else if (ReplayCaptureNames.Num() == 0)
		{
			Stills.bDone = true;
			QuitReason = TEXT("-SunturnMacroHandPose: every still taken, ending the game");
			QuitAtSeconds = ElapsedSeconds + 2.0f;
		}
	}
#endif
	CameraRig->Apply(Frame.Camera, Controller);
	if (SunturnController != nullptr)
	{
		SunturnController->SetMotorLevels(Frame.Rumble.Low, Frame.Rumble.High);   // 0 / 0 stops the motors
	}

	// 5. UI
	BuildUi();
}

void ASunturnDirector::ApplyBody(float DeltaSeconds)
{
	// Body stage 2: the feel lab wears her body only when the manifest's skeletal mesh loads (the probe decided);
	// the mesh is made the first time a frame shows her and posed every frame after (hidden in a frame without her);
	// when it cannot be made or posed, the probe takes her body off and the next frame draws the capsule figure.
	if (Frame.Body.bShown && !bBodyTried && AssetLibrary != nullptr)
	{
		bBodyTried = true;
		BodyAssetId = Frame.Body.AssetId;
		Body = SunturnBody::Spawn(this, SceneRoot.Get(), AssetLibrary->ResolveSkeletal(BodyAssetId), BodyAssetId, Diagnostics);
		if (Body != nullptr)
		{
			SunturnBody::LoadAnims(AssetLibrary.Get(), BodyAssetId, Diagnostics);
		}
	}
	else if (Frame.Body.bShown && bBodyTried && Frame.Body.AssetId != BodyAssetId)
	{
		Diagnostics.Warn(FString::Printf(TEXT("body: the lab now wears %s but the game made %s: start the game again to change figures"),
			*Frame.Body.AssetId, *BodyAssetId));
		BodyAssetId = Frame.Body.AssetId;
	}
	if (Frame.Body.bShown && Frame.Body.bStaffShown && !bBodyStaffTried && AssetLibrary != nullptr && !Frame.Body.StaffAssetId.IsEmpty())
	{
		bBodyStaffTried = true;
		const FSunturnMeshRef StaffRef = AssetLibrary->ResolveMesh(Frame.Body.StaffAssetId);
		if (StaffRef.Mesh != nullptr && !StaffRef.Info.bPlaceholder)
		{
			BodyStaff = SunturnBody::SpawnStaff(this, SceneRoot.Get(), StaffRef.Mesh, Frame.Body.StaffAssetId, Diagnostics);
		}
	}
	// A mesh that loads but cannot be posed (or was not made) would leave her invisible: the capsules come back instead.
	Frame.Body.DeltaSeconds = FMath::Clamp(DeltaSeconds, 0.0f, 0.1f);
	FSunturnVecS StaffTipS;
	const bool bPosed = (Body != nullptr) && SunturnBody::Apply(Body.Get(), BodyStaff.Get(), Frame.Body, Diagnostics, &StaffTipS);
	if (bPosed && BodyStaff != nullptr && Frame.Body.bStaffShown)
	{
		Probe.SyncStaffTip(StaffTipS, Frame);
	}
	if (Frame.Body.bShown && !bPosed)
	{
		Probe.RefuseBody(Diagnostics);   // logs once: "feel lab: body: <asset> not posable, the capsule figure ..."
	}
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

void ASunturnDirector::ApplyUserSettings()
{
	const uint32 Revision = Probe.GetUserSettingsRevision();
	if (Revision == AppliedSettingsRevision)
	{
		return;
	}
	const bool bFirstApply = (AppliedSettingsRevision == 0u);
	AppliedSettingsRevision = Revision;
	const FSunturnUserSettings& S = Probe.GetUserSettings();
	if (Audio != nullptr)
	{
		Audio->SetBusGains(float(S.MasterPct) / 100.0f, float(S.MusicPct) / 100.0f, float(S.EffectsPct) / 100.0f);
	}
	// The window and the quality: never in a verification run (its command line fixes them), and at the start
	// only when the player's settings file exists (a first start keeps what the engine chose).
	FString ShotText;
	const bool bVerification = FParse::Param(FCommandLine::Get(), TEXT("RenderOffScreen"))
		|| FParse::Value(FCommandLine::Get(), TEXT("SunturnShot="), ShotText) || Probe.HasDemoReplay();
	if (bVerification || (bFirstApply && !Probe.HasUserSettingsFile()))
	{
		AppliedWindowMode = S.WindowMode;
		AppliedQuality = S.Quality;
		return;
	}
	UGameUserSettings* UserSettings = UGameUserSettings::GetGameUserSettings();
	if (UserSettings == nullptr)
	{
		return;
	}
	bool bSave = false;
	if (S.WindowMode != AppliedWindowMode)
	{
		AppliedWindowMode = S.WindowMode;
		const EWindowMode::Type Mode = (S.WindowMode == 2) ? EWindowMode::Windowed
			: (S.WindowMode == 1) ? EWindowMode::WindowedFullscreen : EWindowMode::Fullscreen;
		const FIntPoint Resolution = (S.WindowMode == 2) ? FIntPoint(1600, 900) : UserSettings->GetDesktopResolution();
		if (UserSettings->GetFullscreenMode() != Mode || UserSettings->GetScreenResolution() != Resolution)
		{
			UserSettings->SetFullscreenMode(Mode);
			UserSettings->SetScreenResolution(Resolution);
			UserSettings->ApplyResolutionSettings(false);
			bSave = true;
			Diagnostics.Info(FString::Printf(TEXT("settings: window mode %d, %dx%d"), S.WindowMode, Resolution.X, Resolution.Y));
		}
	}
	if (S.Quality != AppliedQuality)
	{
		AppliedQuality = S.Quality;
		// Epic + Lumen, High + Lumen, Medium with Lumen off (the F2 table's rows 0, 1 and 3)
		const FQualityPreset& Preset = QualityPresets[(S.Quality == 0) ? 0 : (S.Quality == 1) ? 1 : 3];
		UserSettings->SetOverallScalabilityLevel(Preset.Level);
		UserSettings->ApplyNonResolutionSettings();
		if (SkyRig != nullptr)
		{
			SkyRig->SetLumenEnabled(Preset.bLumen);
		}
		QualityText = Preset.Name;
		bSave = true;
		Diagnostics.Info(FString::Printf(TEXT("settings: quality %s"), Preset.Name));
	}
	if (bSave)
	{
		UserSettings->SaveSettings();
	}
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
	Probe.PlaceFeelBackdrop(*AssetLibrary.Get(), Diagnostics);
	ApplyKf1Switches();
}

void ASunturnDirector::ReadKf1Switches()
{
	// -SunturnCam=<key>: a camera of the file's kf1.cameras (A, B, B_moon). Letters, digits and _ only.
	FString CamText;
	if (FParse::Value(FCommandLine::Get(), TEXT("SunturnCam="), CamText))
	{
		bool bOk = !CamText.IsEmpty();
		for (const TCHAR Ch : CamText)
		{
			bOk = bOk && (FChar::IsAlnum(Ch) || Ch == TEXT('_'));
		}
		if (bOk)
		{
			Kf1CameraKey = CamText;
		}
		else
		{
			Diagnostics.Warn(FString::Printf(TEXT("-SunturnCam=%s ignored (use only A-Z, a-z, 0-9, _)"), *CamText));
		}
	}
	// Three numbers "a,b,c" (our locale-proof parser; the comma separates, the point is the decimal mark).
	auto ReadTriple = [this](const TCHAR* Switch, float (&Out)[3]) -> bool
	{
		FString Text;
		// bShouldStopOnSeparator = false: by default FParse::Value ends the value at a comma (Misc/Parse.h:71).
		if (!FParse::Value(FCommandLine::Get(), Switch, Text, false))
		{
			return false;
		}
		TArray<FString> Parts;
		Text.ParseIntoArray(Parts, TEXT(","), true);
		bool bOk = Parts.Num() == 3;
		for (int32 Index = 0; bOk && Index < 3; ++Index)
		{
			bOk = SunturnFiles::ParseFloat(Parts[Index], Out[Index]);
		}
		if (!bOk)
		{
			Diagnostics.Warn(FString::Printf(TEXT("-%s%s ignored (expected three numbers a,b,c with a decimal point)"), Switch, *Text));
		}
		return bOk;
	};
	// -SunturnCamLook=x,y,z: aim the camera at that S point (metres); the focus follows.
	float Look[3] = { 0.0f, 0.0f, 0.0f };
	if (ReadTriple(TEXT("SunturnCamLook="), Look))
	{
		bKf1Look = true;
		Kf1Look = FSunturnVecS(Look[0], Look[1], Look[2]);
	}
	// -SunturnKf1Rayleigh=r,g,b: the sky's hue (the atmosphere's Rayleigh colour).
	float Rayleigh[3] = { 0.0f, 0.0f, 0.0f };
	if (ReadTriple(TEXT("SunturnKf1Rayleigh="), Rayleigh))
	{
		bKf1Rayleigh = true;
		Kf1Rayleigh = FLinearColor(Rayleigh[0], Rayleigh[1], Rayleigh[2]);
	}
	// -SunturnCamFov=<deg> (vertical) and the tuning values (numbers, our locale-proof parser).
	struct FNumberSwitch { const TCHAR* Switch; const TCHAR* Name; };
	const FNumberSwitch Numbers[] = {
		{ TEXT("SunturnCamFov="), TEXT("fov") }, { TEXT("SunturnKf1Ev="), TEXT("ev") }, { TEXT("SunturnKf1Sky="), TEXT("sky") },
		{ TEXT("SunturnKf1SkyLum="), TEXT("skylum") }, { TEXT("SunturnKf1Halo="), TEXT("halo") } };
	for (const FNumberSwitch& Item : Numbers)
	{
		FString Text;
		if (!FParse::Value(FCommandLine::Get(), Item.Switch, Text))
		{
			continue;
		}
		float Parsed = 0.0f;
		if (!SunturnFiles::ParseFloat(Text, Parsed))
		{
			Diagnostics.Warn(FString::Printf(TEXT("-%s%s is not a number"), Item.Switch, *Text));
			continue;
		}
		if (FString(Item.Name) == TEXT("fov"))
		{
			Kf1Fov = Parsed;
		}
		else
		{
			Kf1Tuning.Add(TPair<FString, float>(FString(Item.Name), Parsed));
		}
	}
}

void ASunturnDirector::ApplyKf1Switches()
{
	if (!Probe.IsKf1())
	{
		if (!Kf1CameraKey.IsEmpty() || bKf1Look || Kf1Fov > 0.0f || Kf1Tuning.Num() > 0 || bKf1Rayleigh)
		{
			Diagnostics.Warn(TEXT("-SunturnCam / -SunturnKf1* ignored: the probe file has no kf1 block"));
		}
		return;
	}
	if (!Kf1CameraKey.IsEmpty() && !Probe.SetKf1Camera(Kf1CameraKey))
	{
		Diagnostics.Warn(FString::Printf(TEXT("-SunturnCam=%s is not a camera of the file - keeping the default"), *Kf1CameraKey));
	}
	if (bKf1Look)
	{
		Probe.SetKf1CameraLook(Kf1Look);
	}
	if (Kf1Fov > 0.0f)
	{
		Probe.SetKf1CameraFov(Kf1Fov);
	}
	for (const TPair<FString, float>& Item : Kf1Tuning)
	{
		Probe.SetKf1Tuning(*Item.Key, Item.Value);
	}
	if (bKf1Rayleigh)
	{
		Probe.SetKf1Rayleigh(Kf1Rayleigh);
	}
	Diagnostics.Info(FString::Printf(TEXT("kf1 frame: %s"), *Probe.DescribeKf1()));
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
	Ctx.ProbeStatus = Probe.IsKf1() ? Probe.GetStatus() + TEXT(" | kf1 ") + Probe.DescribeKf1() : Probe.GetStatus();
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
		Probe.AppendFrameOverlay(Frame.Ui);   // a KF1 letterbox belongs to the picture; nothing else is drawn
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
