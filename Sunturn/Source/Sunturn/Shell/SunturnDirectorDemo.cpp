// SunturnDirectorDemo.cpp - the director's part of the light maquette: glow quads (lit windows, the
// flames' glass and candle cores) and the motes, as the probe describes them each frame
// (FSunturnProbe::GetDemoGlows / GetDemoMotes).
//
// Glow quads are engine planes turned to face the camera with a dynamic instance of the glow
// enhancement material (M_Sunturn_Glow: Color, Intensity) when the manifest lists it; without it
// they are small spheres with the tint material in the glow colour (a bright tint, never black).
// Motes: one instanced group per hour band, rebuilt every frame (at most 256 instances in all).
// The replay of the scripted play-through (-SunturnDemoReplay=<file>): one recorded update per rendered
// frame; at every mark the picture stands still, is captured with the F9 path ("shot showui") and the
// engine's ScreenShotNNNNN.png is copied to replay_<nn>_<name>.png beside it; the quit at the end.
// A feel lab record (-SunturnProbeFile=probe_lab -SunturnDemoReplay=<file>: the lab's records play on the lab's own strip;
// a combat chapter's record on its own probe, probe_feel for chapter I's) plays through the same
// path: one recorded body step per rendered frame; with -SunturnDemoReplayKeys its levels go through
// the controller's feel-lab key reading (Space, J, S, K, E stand-ins).
// Only engine API the shell already uses. Status: compiles against the stubs, unverified.
#include "Shell/SunturnDirector.h"

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/EngineTypes.h"
#include "HAL/FileManager.h"       // IFileManager::Copy (the replay captures' names)
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Paths.h"
#include "UObject/UObjectGlobals.h"

#include "Shell/SunturnAssetLibrary.h"
#include "Shell/SunturnDiagnostics.h"
#include "Shell/SunturnPlayerController.h"
#include "Shell/SunturnProbe.h"
#include "Shell/SunturnSpace.h"
#include "Shell/Demo/st_demo.h"
#include "Shell/Demo/st_feel_lab.h"

namespace
{
	// Parameter names of the enhancement materials (Content/Python/sunturn_setup/materials.py).
	const TCHAR* const GlowColorParameter = TEXT("Color");
	const TCHAR* const GlowIntensityParameter = TEXT("Intensity");
	const TCHAR* const TintColorParameter = TEXT("BaseColor");

	// The transform of a glow (quad facing the camera, or a small sphere without the glow material).
	FTransform GlowTransform(const FSunturnVecS& Pos, float SizeX, float SizeY, bool bQuad, float AngleDeg = 0.0f)
	{
		FSunturnXformS X;
		X.Pos = Pos;
		if (bQuad)
		{
			// An engine plane is 1 m square and faces +Y in S; pitched -90 degrees it faces the camera (-Z).
			// Stage 2: a glow with an angle is turned about the view axis afterwards (its SizeX along the angle).
			X.Rot = AngleDeg != 0.0f ? FSunturnProbe::MakeGlowRotation(AngleDeg) : FSunturnProbe::MakeRotation(0.0f, -90.0f, 0.0f);
			X.Scale = FSunturnVecS(SizeX, 1.0f, SizeY);
		}
		else
		{
			// A glow with an angle (a spark's streak) turns its ellipsoid the same way: +X toward +Y.
			if (AngleDeg != 0.0f)
			{
				X.Rot = FSunturnProbe::MakeRotation(0.0f, 0.0f, AngleDeg);
			}
			X.Scale = FSunturnVecS(0.6f * SizeX, 0.6f * SizeY, 0.6f * FMath::Min(SizeX, SizeY));
		}
		return SunturnSpace::Transform(X);
	}

	// The replay's timing at a mark (real seconds; the game is not stepped meanwhile).
	const float ReplayHoldSeconds = 1.5f;        // the picture stands still ...
	const float ReplayShotAfterSeconds = 1.0f;   // ... and is captured after this (exposure, Lumen, TAA settle)
	const float ReplayCopyAfterSeconds = 1.0f;   // the engine writes the PNG after the frame: copy it later
	const float ReplayCaptureGiveUpSeconds = 10.0f;
	const int32 ReplayCaptureWindow = 32;        // ScreenShot numbers watched after the first free one

	// Where the engine's "shot" command writes its Index-th picture (FPaths::ScreenShotDir()).
	FString ScreenShotPath(int32 Index)
	{
		return FPaths::Combine(FSunturnDiagnostics::GetScreenshotDir(), FString::Printf(TEXT("ScreenShot%05d.png"), Index));
	}

	// The recorded input as the keys that would give it: A / D carry move_x, Tab the astrolabe, and the
	// turn beyond what Tab + A / D gives stands in for the shoulders (0 in the scripted play-through).
	FSunturnReplayKeys ToReplayKeys(int32 Serial, const stdemo::Input& In)
	{
		FSunturnReplayKeys Keys;
		Keys.Serial = Serial;
		Keys.MoveX = In.move_x;
		Keys.bHurry = In.hurry;
		Keys.bAstrolabe = In.astrolabe;
		Keys.ExtraTurn = In.turn_axis - (In.astrolabe ? FMath::Clamp(In.move_x, -1.0f, 1.0f) : 0.0f);
		Keys.TurnNotches = In.turn_notches;
		Keys.bInteract = In.interact;
		Keys.bCompanion = In.companion;
		return Keys;
	}

	// A feel lab step's input as the keys that would give it: A / D carry move, Shift the walk, and the
	// held levels of jump / strike / down / cap / hands (a press is the level rising, so a recorded
	// press counts as held for that step).
	FSunturnReplayKeys ToFeelReplayKeys(int32 Serial, const stdemo::LabInput& In)
	{
		FSunturnReplayKeys Keys;
		Keys.Serial = Serial;
		Keys.MoveX = In.move;
		Keys.bHurry = In.walk;
		Keys.bJump = In.jump_held || In.jump_pressed;
		Keys.bStrike = In.strike_held || In.strike_pressed;
		Keys.bDown = In.down;
		Keys.bCap = In.cap_held || In.cap_pressed;
		Keys.bHands = In.hands_held || In.hands_pressed;
		return Keys;
	}

	// The glow material's look, or the bright-tint fallback.
	void SetGlowLook(UMaterialInstanceDynamic* Mid, bool bGlow, const FLinearColor& Color, float Intensity)
	{
		if (Mid == nullptr)
		{
			return;
		}
		if (bGlow)
		{
			Mid->SetVectorParameterValue(FName(GlowColorParameter), Color);
			Mid->SetScalarParameterValue(FName(GlowIntensityParameter), Intensity);
		}
		else
		{
			Mid->SetVectorParameterValue(FName(TintColorParameter), Color);
		}
	}
}

void ASunturnDirector::ClearDemoVisuals()
{
	for (const auto& Pair : DemoGlowComps)
	{
		UStaticMeshComponent* Comp = Pair.Value.Get();
		if (Comp != nullptr)
		{
			Comp->DestroyComponent();
		}
	}
	for (int32 Index = 0; Index < DemoMoteComps.Num(); ++Index)
	{
		UInstancedStaticMeshComponent* Comp = DemoMoteComps[Index].Get();
		if (Comp != nullptr)
		{
			Comp->DestroyComponent();
		}
	}
	DemoGlowComps.Empty();
	DemoGlowMids.Empty();
	DemoMoteComps.Empty();
	DemoMoteMids.Empty();
	DemoGlowApplied.Empty();
}

void ASunturnDirector::ApplyDemoVisuals()
{
	if (!Probe.IsDemo() || AssetLibrary.Get() == nullptr || SceneRoot.Get() == nullptr)
	{
		if (DemoGlowComps.Num() > 0 || DemoMoteComps.Num() > 0)
		{
			ClearDemoVisuals();
		}
		return;
	}
	UMaterialInterface* GlowMaterial = AssetLibrary->LoadEnhancement(TEXT("glow"));
	UMaterialInterface* TintMaterial = AssetLibrary->LoadEnhancement(TEXT("tint_opaque"));
	const bool bGlow = GlowMaterial != nullptr;
	if (bGlow != bDemoUsesGlow)
	{
		ClearDemoVisuals();   // the manifest changed (F5): rebuild with the other look
		bDemoUsesGlow = bGlow;
	}
	UMaterialInterface* LookMaterial = bGlow ? GlowMaterial : TintMaterial;
	const FSunturnMeshRef Shape = AssetLibrary->ResolveMesh(bGlow ? FString(TEXT("shape_plane")) : FString(TEXT("shape_sphere")));
	if (Shape.Mesh == nullptr)
	{
		return;
	}

	// ---- glow quads (stable ids) ----
	TSet<int32> Seen;
	for (const FSunturnGlowState& Glow : Probe.GetDemoGlows())
	{
		Seen.Add(Glow.Id);
		const TObjectPtr<UStaticMeshComponent>* Found = DemoGlowComps.Find(Glow.Id);
		UStaticMeshComponent* Comp = (Found != nullptr) ? Found->Get() : nullptr;
		if (Comp == nullptr)
		{
			Comp = NewObject<UStaticMeshComponent>(this);
			if (Comp == nullptr)
			{
				continue;
			}
			Comp->SetMobility(EComponentMobility::Movable);
			Comp->SetupAttachment(SceneRoot.Get());
			Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Comp->SetCastShadow(false);
			Comp->RegisterComponent();
			Comp->SetStaticMesh(Shape.Mesh);
			DemoGlowComps.Add(Glow.Id, Comp);
			DemoGlowMids.Add(Glow.Id, (LookMaterial != nullptr) ? Comp->CreateDynamicMaterialInstance(0, LookMaterial) : nullptr);
		}
		const bool bVisible = Glow.Intensity > 0.001f && Glow.SizeX > 0.001f;
		Comp->SetVisibility(bVisible);
		if (!bVisible)
		{
			continue;
		}
		Comp->SetWorldTransform(GlowTransform(Glow.Pos, Glow.SizeX, Glow.SizeY, bGlow, Glow.AngleDeg));
		// Parameters only when they changed (a dynamic instance per quad, made once).
		const FLinearColor Key(Glow.Color.R, Glow.Color.G, Glow.Color.B, Glow.Intensity);
		const FLinearColor* Applied = DemoGlowApplied.Find(Glow.Id);
		const bool bChanged = Applied == nullptr || FMath::Abs(Applied->R - Key.R) > 0.002f ||
			FMath::Abs(Applied->G - Key.G) > 0.002f || FMath::Abs(Applied->B - Key.B) > 0.002f ||
			FMath::Abs(Applied->A - Key.A) > 0.01f;
		if (bChanged)
		{
			const TObjectPtr<UMaterialInstanceDynamic>* Mid = DemoGlowMids.Find(Glow.Id);
			SetGlowLook((Mid != nullptr) ? Mid->Get() : nullptr, bGlow, Glow.Color, Glow.Intensity);
			DemoGlowApplied.Add(Glow.Id, Key);
		}
	}
	for (const auto& Pair : DemoGlowComps)
	{
		UStaticMeshComponent* Comp = Pair.Value.Get();
		if (Comp != nullptr && !Seen.Contains(Pair.Key))
		{
			Comp->SetVisibility(false);
		}
	}

	// ---- motes: one instanced group per band ----
	const TArray<FSunturnMoteGroup>& Groups = Probe.GetDemoMotes();
	while (DemoMoteComps.Num() < Groups.Num())
	{
		UInstancedStaticMeshComponent* Ism = NewObject<UInstancedStaticMeshComponent>(this);
		if (Ism == nullptr)
		{
			return;
		}
		Ism->SetMobility(EComponentMobility::Movable);
		Ism->SetupAttachment(SceneRoot.Get());
		Ism->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Ism->SetCastShadow(false);
		Ism->RegisterComponent();
		Ism->SetStaticMesh(Shape.Mesh);
		DemoMoteComps.Add(Ism);
		DemoMoteMids.Add((LookMaterial != nullptr) ? Ism->CreateDynamicMaterialInstance(0, LookMaterial) : nullptr);
	}
	for (int32 Band = 0; Band < Groups.Num() && Band < DemoMoteComps.Num(); ++Band)
	{
		UInstancedStaticMeshComponent* Ism = DemoMoteComps[Band].Get();
		if (Ism == nullptr)
		{
			continue;
		}
		const FSunturnMoteGroup& Group = Groups[Band];
		Ism->ClearInstances();
		if (Group.Pos.Num() == 0)
		{
			continue;
		}
		TArray<FTransform> Transforms;
		Transforms.Reserve(Group.Pos.Num());
		for (int32 Index = 0; Index < Group.Pos.Num(); ++Index)
		{
			const float Size = Group.Size.IsValidIndex(Index) ? Group.Size[Index] : 0.05f;
			// A soft glow quad needs about twice the visible dust size to show its falloff.
			const float Quad = bGlow ? 2.0f * Size : Size;
			Transforms.Add(GlowTransform(Group.Pos[Index], Quad, Quad, bGlow));
		}
		Ism->AddInstances(Transforms, false);
		if (DemoMoteMids.IsValidIndex(Band))
		{
			SetGlowLook(DemoMoteMids[Band].Get(), bGlow, Group.Color, Group.Intensity);
		}
	}
}

// ------------------------------------------------------------------------------------------------
// The replay of the scripted play-through
// ------------------------------------------------------------------------------------------------
void ASunturnDirector::UpdateDemoReplay(float DeltaSeconds, const FSunturnInput& Input, ASunturnPlayerController* Controller)
{
	const FSunturnInput Idle;   // while a replay runs the player's walking, E and Q are ignored
	if (!Probe.IsDemoReplayStarted())
	{
		// Wait until the level is ready (and, for the keys path, the player controller exists).
		const bool bReady = ElapsedSeconds >= ReplayStartAt && (!bReplayKeys || Controller != nullptr);
		if (!bReady)
		{
			Probe.Update(DeltaSeconds, Idle, Frame);
			return;
		}
		Probe.StartDemoReplay(Frame);
		ReplayBeganAt = ElapsedSeconds;
		NoteReplayMarks();
		if (Probe.IsDemoReplayFinished())
		{
			Probe.FinishDemoReplay();
		}
		if (!IsReplayHolding())
		{
			HandOverReplayKeys(Controller);   // else: when the picture's hold ends (see below)
		}
		return;
	}

	UpdateReplayCapture();
	if (ReplayHoldNames.Num() > 0 && ElapsedSeconds >= ReplayShotAt)
	{
		RequestReplayCapture(ReplayHoldNames);
		ReplayHoldNames.Reset();
	}
	if (Probe.IsDemoReplayFinished())
	{
		// The last picture stays until its capture is copied; then the unattended quit.
		if (!bReplayQuitPlanned && ElapsedSeconds >= ReplayHoldUntil && ReplayHoldNames.Num() == 0 && ReplayCaptureNames.Num() == 0)
		{
			bReplayQuitPlanned = true;
			if (Controller != nullptr)
			{
				Controller->StopReplayKeys();
			}
			QuitReason = Probe.DemoReplayPassed() ? FString(TEXT("replay finished (OK): ending the game"))
				: FString(TEXT("replay finished (FAILED): ending the game - the quit carries no exit code, the result is the log line"));
			QuitAtSeconds = ElapsedSeconds + 2.0f;
		}
		return;
	}
	if (IsReplayHolding())
	{
		return;   // a mark: the picture stands still (the game is not stepped, nothing is lost)
	}

	if (bReplayKeys)
	{
		// The levels of this update must have gone through the controller's key reading this frame.
		if (Controller == nullptr || Controller->GetReplayKeysPolled() != Probe.GetDemoReplayNextUpdate())
		{
			++ReplayKeyWaits;
			HandOverReplayKeys(Controller);
			return;
		}
		Probe.StepDemoReplay(Input, true, Frame);
	}
	else
	{
		Probe.StepDemoReplay(Idle, false, Frame);
	}
	NoteReplayMarks();
	if (Probe.IsDemoReplayFinished())
	{
		const bool bOk = Probe.FinishDemoReplay();
		const float RealSeconds = FMath::Max(ElapsedSeconds - ReplayBeganAt, 0.001f);
		const int32 Updates = Probe.GetDemoReplayNextUpdate();
		Diagnostics.Info(FString::Printf(TEXT("replay: %d updates in %.1f s of real time (%.0f per second, the still pictures included)"), Updates,
			double(RealSeconds), double(float(Updates) / RealSeconds)));
		if (bReplayKeys)
		{
			Diagnostics.Info(FString::Printf(TEXT("replay keys: %d frames waited for the controller to read the levels"), ReplayKeyWaits));
		}
		if (bOk)
		{
			Diagnostics.Info(TEXT("replay: RESULT OK"));
		}
		else
		{
			Diagnostics.Error(TEXT("replay: RESULT FAILED (see the replay lines above; the quit carries no exit code)"));
		}
		return;
	}
	// B-023: the levels of the next update are handed over only when no picture is being held. The
	// controller turns a change of level into a press on the frame it reads the levels, and the director
	// consumes (and so clears) that press every frame, also on the frames of a hold that step nothing: a
	// press on the first update after a mark was read inside the hold and lost (PC, 2026-11-28: update
	// 2218 of the feel lab's record A got the hands' level without their press). After the hold the
	// branch above hands the levels over and waits the one frame the controller needs to read them.
	if (!IsReplayHolding())
	{
		HandOverReplayKeys(Controller);
	}
}

bool ASunturnDirector::IsReplayHolding() const
{
	return ElapsedSeconds < ReplayHoldUntil || ReplayHoldNames.Num() > 0;
}

void ASunturnDirector::NoteReplayMarks()
{
	const TArray<int32>& Hit = Probe.GetDemoReplayMarksHit();
	bool bHold = false;
	for (const int32 Mark : Hit)
	{
		ReplayHoldNames.Add(FString::Printf(TEXT("replay_%02d_%s.png"), Mark, *Probe.GetDemoReplayMarkName(Mark)));
		bHold = true;
	}
	// -SunturnReplayStills=<step>:<name>,... (non-shipping; the rework's PC round): a still after that many recorded
	// steps, held and captured like a mark's, copied to <name>.png
	for (int32 Index = 0; Index < ReplayStillSteps.Num() && Index < ReplayStillNames.Num(); ++Index)
	{
		if (ReplayStillSteps[Index] == Probe.GetDemoReplayNextUpdate())
		{
			ReplayHoldNames.Add(ReplayStillNames[Index] + TEXT(".png"));
			bHold = true;
		}
	}
	if (!bHold)
	{
		return;
	}
	ReplayShotAt = ElapsedSeconds + ReplayShotAfterSeconds;
	ReplayHoldUntil = ElapsedSeconds + ReplayHoldSeconds;
}

void ASunturnDirector::HandOverReplayKeys(ASunturnPlayerController* Controller)
{
	if (!bReplayKeys || Controller == nullptr)
	{
		return;
	}
	if (Probe.IsFeelLab())
	{
		stdemo::LabInput NextStep;
		if (Probe.GetFeelReplayNextInput(NextStep))
		{
			Controller->SetReplayKeys(ToFeelReplayKeys(Probe.GetDemoReplayNextUpdate(), NextStep));
		}
		return;
	}
	stdemo::Input Next;
	if (Probe.GetDemoReplayNextInput(Next))
	{
		Controller->SetReplayKeys(ToReplayKeys(Probe.GetDemoReplayNextUpdate(), Next));
	}
}

void ASunturnDirector::RequestReplayCapture(const TArray<FString>& Names)
{
	if (ReplayCaptureNames.Num() > 0)
	{
		Diagnostics.Warn(FString::Printf(TEXT("replay capture: %s was not found in time (it is a ScreenShot file in %s)"),
			*ReplayCaptureNames[0], *FSunturnDiagnostics::GetScreenshotDir()));
	}
	// The engine names the picture ScreenShotNNNNN.png with a free number: remember which are free now.
	int32 First = 0;
	while (First < 99999 && FPaths::FileExists(ScreenShotPath(First)))
	{
		++First;
	}
	ReplayCaptureFirst = First;
	ReplayCaptureFree.Reset();
	for (int32 Offset = 0; Offset < ReplayCaptureWindow; ++Offset)
	{
		ReplayCaptureFree.Add(!FPaths::FileExists(ScreenShotPath(First + Offset)));
	}
	UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("shot showui"), BoundController.Get());
	bScreenshotRequested = true;
	ReplayCaptureNames = Names;
	ReplayCaptureSince = ElapsedSeconds;
	ReplayCaptureFound = -1;
}

void ASunturnDirector::UpdateReplayCapture()
{
	if (ReplayCaptureNames.Num() == 0)
	{
		return;
	}
	if (ReplayCaptureFound < 0)
	{
		for (int32 Offset = 0; Offset < ReplayCaptureFree.Num(); ++Offset)
		{
			if (ReplayCaptureFree[Offset] && FPaths::FileExists(ScreenShotPath(ReplayCaptureFirst + Offset)))
			{
				ReplayCaptureFound = ReplayCaptureFirst + Offset;
				ReplayCaptureFoundAt = ElapsedSeconds;
				break;
			}
		}
		if (ReplayCaptureFound < 0 && ElapsedSeconds > ReplayCaptureSince + ReplayCaptureGiveUpSeconds)
		{
			Diagnostics.Warn(FString::Printf(TEXT("replay capture: no new ScreenShot file for %s (it is the newest ScreenShot*.png in %s)"),
				*ReplayCaptureNames[0], *FSunturnDiagnostics::GetScreenshotDir()));
			ReplayCaptureNames.Reset();
		}
		return;
	}
	if (ElapsedSeconds < ReplayCaptureFoundAt + ReplayCopyAfterSeconds)
	{
		return;
	}
	const FString Source = ScreenShotPath(ReplayCaptureFound);
	for (const FString& Name : ReplayCaptureNames)
	{
		const FString Dest = FPaths::Combine(FSunturnDiagnostics::GetScreenshotDir(), Name);
		if (IFileManager::Get().Copy(*Dest, *Source) == COPY_OK)
		{
			Diagnostics.Info(FString::Printf(TEXT("replay capture: %s (from %s)"), *Dest, *Source));
		}
		else
		{
			Diagnostics.Warn(FString::Printf(TEXT("replay capture: could not copy %s to %s"), *Source, *Dest));
		}
	}
	ReplayCaptureNames.Reset();
	ReplayCaptureFound = -1;
}
