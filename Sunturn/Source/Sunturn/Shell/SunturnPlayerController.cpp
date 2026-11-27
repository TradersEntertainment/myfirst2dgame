// SunturnPlayerController.cpp - see SunturnPlayerController.h.
#include "Shell/SunturnPlayerController.h"

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "InputCoreTypes.h"
#include "UObject/UObjectGlobals.h"   // Cast<>

#include "Shell/SunturnDirector.h"
#include "Shell/SunturnLog.h"

namespace
{
	// Analog sticks rest a little off zero; ignore tiny values.
	float DeadZone(float Value, float Zone)
	{
		if (FMath::Abs(Value) < Zone)
		{
			return 0.0f;
		}
		return Value;
	}

	// Development builds and Play-in-Editor bind F1..F5 and F9 to engine debug commands
	// (wireframe, unlit, shader complexity, screenshot). Config/DefaultInput.ini already clears
	// that list; this removes F1/F2/F5/F9 once more at run time, in case the ini did not reach
	// the player-input class in use. The list's C++ access level is not documented, so the
	// compiler is asked first (requires): if the member is not reachable this does nothing
	// and only the ini applies. ControllerT is always APlayerController.
	// Returns false when it should be tried again on a later frame (no player input yet).
	template <typename ControllerT>
	bool RemoveEngineDebugKeys(ControllerT& Controller, FString& OutNote)
	{
		if constexpr (requires (ControllerT& C, const FKeyBind& Bind) { C.PlayerInput->DebugExecBindings.Add(Bind); })
		{
			if (Controller.PlayerInput == nullptr)
			{
				OutNote = TEXT("engine debug keys: player input not created yet");
				return false;
			}
			// The keys the shell uses itself (TECH_SPEC 9.3).
			auto IsShellKey = [](const FKey& Key)
			{
				const FString KeyText = Key.GetFName().ToString();
				return KeyText == EKeys::F1.GetFName().ToString() || KeyText == EKeys::F2.GetFName().ToString() ||
					KeyText == EKeys::F5.GetFName().ToString() || KeyText == EKeys::F9.GetFName().ToString();
			};
			TArray<FKeyBind>& Bindings = Controller.PlayerInput->DebugExecBindings;
			TArray<FKeyBind> Kept;
			FString Removed;
			FString Left;
			for (const FKeyBind& Bind : Bindings)
			{
				FString& Target = IsShellKey(Bind.Key) ? Removed : Left;
				Target += Target.IsEmpty() ? FString() : FString(TEXT(" "));
				Target += Bind.Key.GetFName().ToString();
				if (!IsShellKey(Bind.Key))
				{
					Kept.Add(Bind);
				}
			}
			Bindings = Kept;
			OutNote = FString::Printf(TEXT("engine debug keys: removed [%s], left [%s] (F3 = back to the lit view)"),
				*Removed, *Left);
			return true;
		}
		else
		{
			static_cast<void>(Controller);
			OutNote = TEXT("engine debug keys: list not reachable in this engine build (only DefaultInput.ini applies)");
			return true;
		}
	}
}

ASunturnPlayerController::ASunturnPlayerController()
{
	// The director decides what the camera shows; never let the engine switch view targets.
	bAutoManageActiveCameraTarget = false;
	bShowMouseCursor = false;
}

void ASunturnPlayerController::BeginPlay()
{
	Super::BeginPlay();
	// Keys go to the game, not to UI widgets (there are none).
	SetInputMode(FInputModeGameOnly());
}

void ASunturnPlayerController::PlayerTick(float DeltaTime)
{
	// Super first: it processes this frame's input, then we read the result.
	Super::PlayerTick(DeltaTime);
	if (!bDebugKeysChecked)
	{
		// Once, as soon as the player input object exists (normally the first tick).
		APlayerController& AsEngineController = *this;
		bDebugKeysChecked = RemoveEngineDebugKeys(AsEngineController, DebugKeysNote);
		if (bDebugKeysChecked)
		{
			UE_LOG(LogSunturn, Log, TEXT("%s"), *DebugKeysNote);
		}
	}
	PollInput();
}

void ASunturnPlayerController::PollInput()
{
	// ---- Esc: the director ends the game (the same engine quit as the unattended runs) ----
	if (WasInputKeyJustPressed(EKeys::Escape))
	{
		bEscapePressed = true;
	}

	// ---- read the keys: A/D, arrows, left stick, triggers, shoulders, Shift, Tab, wheel, E, Q ----
	float KeyboardX = 0.0f;
	if (IsInputKeyDown(EKeys::D) || IsInputKeyDown(EKeys::Right))
	{
		KeyboardX += 1.0f;
	}
	if (IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::Left))
	{
		KeyboardX -= 1.0f;
	}
	float KeyboardY = 0.0f;
	if (IsInputKeyDown(EKeys::W) || IsInputKeyDown(EKeys::Up))
	{
		KeyboardY += 1.0f;
	}
	if (IsInputKeyDown(EKeys::S) || IsInputKeyDown(EKeys::Down))
	{
		KeyboardY -= 1.0f;
	}
	float StickX = DeadZone(GetInputAnalogKeyState(EKeys::Gamepad_LeftX), 0.2f);
	float StickY = DeadZone(GetInputAnalogKeyState(EKeys::Gamepad_LeftY), 0.2f);
	float LeftTrigger = GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis);
	float RightTrigger = GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis);
	bool bShoulderLeft = IsInputKeyDown(EKeys::Gamepad_LeftShoulder);
	bool bShoulderRight = IsInputKeyDown(EKeys::Gamepad_RightShoulder);
	bool bShiftDown = IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
	bool bTabDown = IsInputKeyDown(EKeys::Tab);
	float ExtraTurn = 0.0f;
	// Mouse wheel: one notch = one scroll "key" press. (The wheel axis key is not used: its name is
	// UNSURE in docs/UE_API_FACTS.md. Tab + A/D and LB/RB also turn the hour.)
	float Notches = 0.0f;
	if (WasInputKeyJustPressed(EKeys::MouseScrollUp))
	{
		Notches += 1.0f;
	}
	if (WasInputKeyJustPressed(EKeys::MouseScrollDown))
	{
		Notches -= 1.0f;
	}
	bool bInteractNow = IsInputKeyDown(EKeys::E) || IsInputKeyDown(EKeys::Gamepad_FaceButton_Left);
	bool bCompanionNow = IsInputKeyDown(EKeys::Q) || IsInputKeyDown(EKeys::Gamepad_FaceButton_Top);
	bool bInteractPressed = WasInputKeyJustPressed(EKeys::E) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left);
	bool bCompanionPressed = WasInputKeyJustPressed(EKeys::Q) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top);

	// ---- -SunturnDemoReplayKeys: the recorded levels stand in for the keys; all below is the real path ----
	if (bReplayKeys)
	{
		KeyboardX = ReplayKeys.MoveX;
		KeyboardY = 0.0f;
		StickX = 0.0f;
		StickY = 0.0f;
		LeftTrigger = 0.0f;
		RightTrigger = 0.0f;
		bShoulderLeft = false;
		bShoulderRight = false;
		bShiftDown = ReplayKeys.bHurry;
		bTabDown = ReplayKeys.bAstrolabe;
		ExtraTurn = ReplayKeys.ExtraTurn;
		Notches = ReplayKeys.TurnNotches;
		bInteractNow = ReplayKeys.bInteract;
		bCompanionNow = ReplayKeys.bCompanion;
		bInteractPressed = false;
		bCompanionPressed = false;
		ReplayKeysPolled = ReplayKeys.Serial;
	}

	// ---- walking ----
	const bool bPadActive = StickX != 0.0f || StickY != 0.0f || LeftTrigger > 0.2f || RightTrigger > 0.2f ||
		bShoulderLeft || bShoulderRight;
	const bool bKeysActive = KeyboardX != 0.0f || KeyboardY != 0.0f;
	if (bPadActive)
	{
		Pending.bGamepad = true;
	}
	else if (bKeysActive)
	{
		Pending.bGamepad = false;
	}

	Pending.MoveX = FMath::Clamp(KeyboardX + StickX, -1.0f, 1.0f);
	Pending.MoveY = FMath::Clamp(KeyboardY + StickY, -1.0f, 1.0f);
	Pending.bHurry = bShiftDown || RightTrigger > 0.5f;

	// ---- astrolabe: hold Tab or the left trigger; then A/D or the stick turns the hour ----
	Pending.bAstrolabe = bTabDown || LeftTrigger > 0.5f;
	float Turn = ExtraTurn;
	if (bShoulderRight)
	{
		Turn += 1.0f;
	}
	if (bShoulderLeft)
	{
		Turn -= 1.0f;
	}
	if (Pending.bAstrolabe)
	{
		Turn += Pending.MoveX;
	}
	Pending.TurnAxis = FMath::Clamp(Turn, -1.0f, 1.0f);
	Pending.TurnNotches += Notches;

	// ---- E / gamepad X (interact) and Q / gamepad Y (Lokum): levels; the game tells tap from hold.
	// A press that starts and ends between two director ticks is latched so it is never lost. ----
	if (bInteractPressed)
	{
		bInteractLatch = true;
	}
	if (bCompanionPressed)
	{
		bCompanionLatch = true;
	}
	Pending.bInteract = bInteractNow || bInteractLatch;
	Pending.bCompanion = bCompanionNow || bCompanionLatch;
	if (!bReplayKeys && (IsInputKeyDown(EKeys::Gamepad_FaceButton_Left) || IsInputKeyDown(EKeys::Gamepad_FaceButton_Top)))
	{
		Pending.bGamepad = true;
	}

	// ---- shell keys (edges are kept until the director consumes them) ----
	if (WasInputKeyJustPressed(EKeys::F1)) { Pending.bToggleOverlay = true; }
	if (WasInputKeyJustPressed(EKeys::F2)) { Pending.bCycleQuality = true; }
	if (WasInputKeyJustPressed(EKeys::F5)) { Pending.bReloadData = true; }
	if (WasInputKeyJustPressed(EKeys::F9)) { Pending.bWriteReport = true; }
}

bool ASunturnPlayerController::ConsumeEscape()
{
	const bool bWas = bEscapePressed;
	bEscapePressed = false;
	return bWas;
}

void ASunturnPlayerController::SetReplayKeys(const FSunturnReplayKeys& Keys)
{
	bReplayKeys = true;
	ReplayKeys = Keys;
}

void ASunturnPlayerController::StopReplayKeys()
{
	bReplayKeys = false;
	ReplayKeys = FSunturnReplayKeys();
	ReplayKeysPolled = -1;
}

FSunturnInput ASunturnPlayerController::ConsumeInput()
{
	const FSunturnInput Result = Pending;
	Pending.TurnNotches = 0.0f;
	Pending.bToggleOverlay = false;
	Pending.bCycleQuality = false;
	Pending.bReloadData = false;
	Pending.bWriteReport = false;
	// The latch has been seen once; from now on the key's real level decides.
	bInteractLatch = false;
	bCompanionLatch = false;
	return Result;
}

void ASunturnPlayerController::SetDirector(ASunturnDirector* InDirector)
{
	DirectorActor = InDirector;
}

ASunturnDirector* ASunturnPlayerController::GetDirector() const
{
	return Cast<ASunturnDirector>(DirectorActor.Get());
}
