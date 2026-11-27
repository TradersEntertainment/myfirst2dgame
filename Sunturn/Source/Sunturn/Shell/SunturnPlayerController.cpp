// SunturnPlayerController.cpp - see SunturnPlayerController.h.
#include "Shell/SunturnPlayerController.h"

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

#include "Shell/SunturnDirector.h"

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
	PollInput();
}

void ASunturnPlayerController::PollInput()
{
	// ---- walking: A/D, arrows, left stick ----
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
	const float StickX = DeadZone(GetInputAnalogKeyState(EKeys::Gamepad_LeftX), 0.2f);
	const float StickY = DeadZone(GetInputAnalogKeyState(EKeys::Gamepad_LeftY), 0.2f);
	const float LeftTrigger = GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis);
	const float RightTrigger = GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis);
	const bool bShoulderLeft = IsInputKeyDown(EKeys::Gamepad_LeftShoulder);
	const bool bShoulderRight = IsInputKeyDown(EKeys::Gamepad_RightShoulder);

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
	Pending.bHurry = IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift) || RightTrigger > 0.5f;

	// ---- astrolabe: hold Tab or the left trigger; then A/D or the stick turns the hour ----
	Pending.bAstrolabe = IsInputKeyDown(EKeys::Tab) || LeftTrigger > 0.5f;
	float Turn = 0.0f;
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

	// ---- mouse wheel: which of these reports differs between engine versions, so read both
	// the scroll "keys" and the wheel axis, and use whichever says something this frame ----
	float Notches = 0.0f;
	if (WasInputKeyJustPressed(EKeys::MouseScrollUp))
	{
		Notches += 1.0f;
	}
	if (WasInputKeyJustPressed(EKeys::MouseScrollDown))
	{
		Notches -= 1.0f;
	}
	if (Notches == 0.0f)
	{
		Notches = FMath::Clamp(GetInputAnalogKeyState(EKeys::MouseWheelAxis), -3.0f, 3.0f);
	}
	Pending.TurnNotches += Notches;

	// ---- shell keys (edges are kept until the director consumes them) ----
	if (WasInputKeyJustPressed(EKeys::F1)) { Pending.bToggleOverlay = true; }
	if (WasInputKeyJustPressed(EKeys::F2)) { Pending.bCycleQuality = true; }
	if (WasInputKeyJustPressed(EKeys::F5)) { Pending.bReloadData = true; }
	if (WasInputKeyJustPressed(EKeys::F9)) { Pending.bWriteReport = true; }
}

FSunturnInput ASunturnPlayerController::ConsumeInput()
{
	const FSunturnInput Result = Pending;
	Pending.TurnNotches = 0.0f;
	Pending.bToggleOverlay = false;
	Pending.bCycleQuality = false;
	Pending.bReloadData = false;
	Pending.bWriteReport = false;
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
