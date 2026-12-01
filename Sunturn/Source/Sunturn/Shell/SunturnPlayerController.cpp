// SunturnPlayerController.cpp - see SunturnPlayerController.h.
#include "Shell/SunturnPlayerController.h"

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"   // IsGamePaused (the motors stop while paused)
#include "Misc/App.h"                 // FApp::HasFocus, behind a requires-check
#include "UObject/UObjectGlobals.h"   // Cast<>

// Force-feedback path (b) (feel lab phase 0): the platform input interface, reached through SlateCore's
// application base. Its members were VERIFIED from the 5.8.4 headers (docs/ue_api_facts.json); the headers are
// still included only when they exist and the requires-check below still decides whether the calls compile.
#if __has_include("Application/SlateApplicationBase.h") && __has_include("GenericPlatform/GenericApplication.h") && \
	__has_include("GenericPlatform/IInputInterface.h")
#include "Application/SlateApplicationBase.h"
#include "GenericPlatform/GenericApplication.h"
#include "GenericPlatform/IInputInterface.h"
namespace SunturnRumble
{
	using FInputApp = FSlateApplicationBase;
	using FInputValues = FForceFeedbackValues;
}
#else
namespace SunturnRumble
{
	struct FNoInputApp
	{
	};
	struct FNoInputValues
	{
	};
	using FInputApp = FNoInputApp;
	using FInputValues = FNoInputValues;
}
#endif

#include "Shell/SunturnDirector.h"
#include "Shell/SunturnLog.h"

#include "Core/st_body.h"   // st::stick_in_down_cone: the one down cone, tested natively (ACTION 2.2)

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

// ---- rumble: two motor levels per frame through whichever force-feedback call this engine build has ----
// Both paths were VERIFIED from the 5.8.4 headers (docs/ue_api_facts.json); TECH_SPEC 9.6 still keeps them behind
// a requires-check in a template-dependent context, in this order: (a) the native PlayDynamicForceFeedback
// overload with a handle, (b) IInputInterface::SetForceFeedbackChannelValues, else nothing is sent (silent
// fallback). native/mock_compile.sh compiles (a) in the normal runs and the silent fallback in its "fallback"
// run, which hides both entry points (B-025); its self-test re-models "(b) alone" with a controller type.
namespace SunturnRumble
{
	enum class EPath : uint8
	{
		None,
		DynamicForceFeedback,   // candidate (a)
		InputInterface          // candidate (b)
	};

	// (a) APlayerController::PlayDynamicForceFeedback(Intensity, Duration, LeftLarge, LeftSmall, RightLarge,
	// RightSmall, Action, Handle) returning a handle. The uint64 handle argument rules out the reflected latent
	// overload (whose last parameter is an FLatentActionInfo).
	template <typename ControllerT>
	constexpr bool HasDynamicForceFeedback()
	{
		return requires (ControllerT& C, uint64 Handle) {
			static_cast<uint64>(C.PlayDynamicForceFeedback(0.5f, -1.0f, true, false, true, false,
				EDynamicForceFeedbackAction::Update, Handle));
		};
	}

	// (b) FSlateApplicationBase::Get().GetPlatformApplication()->GetInputInterface()->
	// SetForceFeedbackChannelValues(ControllerId, FForceFeedbackValues).
	template <typename AppT, typename ValuesT>
	constexpr bool HasInputInterfaceChannels()
	{
		return requires (ValuesT& Values, int32 ControllerId) {
			ValuesT{};
			static_cast<bool>(AppT::IsInitialized());
			AppT::Get().GetPlatformApplication().Get()->GetInputInterface()->SetForceFeedbackChannelValues(ControllerId, Values);
			Values.LeftLarge = 0.0f;
			Values.LeftSmall = 0.0f;
			Values.RightLarge = 0.0f;
			Values.RightSmall = 0.0f;
		};
	}

	template <typename ControllerT, typename AppT, typename ValuesT>
	constexpr EPath SelectPath()
	{
		if constexpr (HasDynamicForceFeedback<ControllerT>())
		{
			return EPath::DynamicForceFeedback;
		}
		else if constexpr (HasInputInterfaceChannels<AppT, ValuesT>())
		{
			return EPath::InputInterface;
		}
		else
		{
			return EPath::None;
		}
	}

	// The path this build compiled (logged at BeginPlay; the mock-compile self-test proves which one each
	// candidate set selects).
	constexpr EPath CompiledRumblePath = SelectPath<APlayerController, FInputApp, FInputValues>();

	// (a) One motor pair (large = low motor, or small = high motor) through its own handle: Start once, Update
	// every frame, Stop at 0. A negative duration plays until stopped (Python reference of the latent overload).
	// A handle is replaced only by a non-zero return, so an Update that returns 0 never orphans the action.
	template <typename ControllerT>
	void SendDynamic(ControllerT& Controller, uint64& Handle, float Level, bool bLargeMotors)
	{
		if constexpr (HasDynamicForceFeedback<ControllerT>())
		{
			const bool bSmallMotors = !bLargeMotors;
			if (Level <= 0.0f)
			{
				if (Handle != 0)
				{
					static_cast<void>(Controller.PlayDynamicForceFeedback(0.0f, 0.0f, bLargeMotors, bSmallMotors, bLargeMotors,
						bSmallMotors, EDynamicForceFeedbackAction::Stop, Handle));
					Handle = 0;
				}
				return;
			}
			const uint64 Returned = static_cast<uint64>(Controller.PlayDynamicForceFeedback(Level, -1.0f, bLargeMotors,
				bSmallMotors, bLargeMotors, bSmallMotors,
				Handle == 0 ? EDynamicForceFeedbackAction::Start : EDynamicForceFeedbackAction::Update, Handle));
			if (Returned != 0)
			{
				Handle = Returned;
			}
		}
		else
		{
			static_cast<void>(Controller);
			static_cast<void>(Level);
			static_cast<void>(bLargeMotors);
			Handle = 0;
		}
	}

	// (b) All four channels at once (large = low motor, small = high motor). False when nothing was sent.
	template <typename AppT, typename ValuesT>
	bool SendChannels(int32 ControllerId, float Low, float High)
	{
		if constexpr (HasInputInterfaceChannels<AppT, ValuesT>())
		{
			if (!AppT::IsInitialized())
			{
				return false;
			}
			auto* Platform = AppT::Get().GetPlatformApplication().Get();
			if (Platform == nullptr)
			{
				return false;
			}
			auto* Input = Platform->GetInputInterface();
			if (Input == nullptr)
			{
				return false;
			}
			ValuesT Values{};
			Values.LeftLarge = Low;
			Values.RightLarge = Low;
			Values.LeftSmall = High;
			Values.RightSmall = High;
			Input->SetForceFeedbackChannelValues(ControllerId, Values);
			return true;
		}
		else
		{
			static_cast<void>(ControllerId);
			static_cast<void>(Low);
			static_cast<void>(High);
			return false;
		}
	}

	// Whether the game window has focus (candidate "app_focus"); unknown -> assume it has (pause and EndPlay
	// still stop the motors).
	template <typename AppT>
	bool AppHasFocus()
	{
		if constexpr (requires { static_cast<bool>(AppT::HasFocus()); })
		{
			return static_cast<bool>(AppT::HasFocus());
		}
		else
		{
			return true;
		}
	}

	constexpr int32 WatchdogTicks = 6;   // no level for this many PlayerTicks: stop (the director stopped feeding)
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
	UE_LOG(LogSunturn, Log, TEXT("rumble: force-feedback path '%s' compiled in (UNVERIFIED until the feel lab phase-0 PC round)"),
		GetRumblePathName());
}

void ASunturnPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopMotorsBecause(TEXT("end of play"));
	Super::EndPlay(EndPlayReason);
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

	// ---- rumble: pause, focus loss and the watchdog stop the motors ----
	++RumbleTick;
	const bool bPausedNow = UGameplayStatics::IsGamePaused(this);
	const bool bFocusNow = SunturnRumble::AppHasFocus<FApp>();
	const bool bBlockedNow = bPausedNow || !bFocusNow;
	if (bBlockedNow != bRumbleBlocked)
	{
		// Logged on every change, so a PC run can tell "no level arrived" from "levels were held at 0".
		UE_LOG(LogSunturn, Log, TEXT("rumble: %s (paused %d, focus %d)"),
			bBlockedNow ? TEXT("held at 0") : TEXT("allowed again"), bPausedNow ? 1 : 0, bFocusNow ? 1 : 0);
	}
	bRumbleBlocked = bBlockedNow;
	if (bMotorsRunning)
	{
		++RumbleOnTicks;
		if (bRumbleBlocked)
		{
			StopMotorsBecause(bPausedNow ? TEXT("game paused") : TEXT("window lost focus"));
		}
		else if (RumbleTick - RumbleLevelTick > SunturnRumble::WatchdogTicks)
		{
			StopMotorsBecause(TEXT("no level for 6 ticks (watchdog)"));
		}
	}
}

void ASunturnPlayerController::PollInput()
{
	// ---- Esc: routed to in-game Pause/Menu in live chapters; quits cleanly when outside menu or on Quit ----
	if (WasInputKeyJustPressed(EKeys::Escape))
	{
		bEscapePressed = true;
		Pending.bMenuEscapePressed = true;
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
	// rework 15.6: in the feel lab the keyboard's Shift is the dash and only the right trigger walks; a replay of keys
	// gives its recorded walk level here (the records store the lab's inputs, so they never see a key).
	Pending.bPadWalk = bReplayKeys ? ReplayKeys.bHurry : (RightTrigger > 0.5f);
	// the dash: Left Shift, the pad's RB (design 2)
	if (!bReplayKeys && (WasInputKeyJustPressed(EKeys::LeftShift) || WasInputKeyJustPressed(EKeys::Gamepad_RightShoulder))) { Pending.bDashPressed = true; }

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

	// ---- feel lab (ACTION 2.2, phases 0 and A): new fields only; nothing above changes for the garden ----
	const float RawStickX = GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
	const float RawStickY = GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
	// Down: the stick within 35 degrees of straight down (tan 35 = 0.70), and at least half way: the core's
	// function, whose numbers the native tests pin (a 45-degree stick never plants). Up (ruling 5): the mirror cone.
	const bool bStickDown = st::stick_in_down_cone(RawStickX, RawStickY);
	const bool bStickUp = st::stick_in_down_cone(RawStickX, -RawStickY);
	// The one layout (REWORK_2026_12.md 2; docs/handoff/briefs/keys_defaults.md): one hand on W A S D and round it, the
	// other on the mouse. W is "up" and never a jump (ruling 5); Space jumps. The vault key (Left Ctrl, the middle mouse
	// button) is S held with a strike: it holds down and strike while held, and its press is a strike press. J and K keep
	// working unshown. The cap is the right mouse button (F is focus now) and the pad's LB (design 2: LB is the cap only).
	const bool bVaultKeyNow = IsInputKeyDown(EKeys::LeftControl) || IsInputKeyDown(EKeys::MiddleMouseButton);
	bool bJumpNow = IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom) || IsInputKeyDown(EKeys::SpaceBar);
	bool bStrikeNow = IsInputKeyDown(EKeys::Gamepad_FaceButton_Left) || IsInputKeyDown(EKeys::J) ||
		IsInputKeyDown(EKeys::LeftMouseButton) || bVaultKeyNow;
	bool bDownNow = bStickDown || IsInputKeyDown(EKeys::S) || bVaultKeyNow;
	bool bCapNow = IsInputKeyDown(EKeys::Gamepad_LeftShoulder) || IsInputKeyDown(EKeys::K) || IsInputKeyDown(EKeys::RightMouseButton);
	// The lab's hands come from a replay of keys only: live, E is a combat chapter's interact and the pause screen's
	// "Son fenere don" is the old back to the start (the probe builds both); R and pad B are the wave (design 2).
	bool bHandsNow = false;
	bool bPadActionPressed = WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom) ||
		WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left) || WasInputKeyJustPressed(EKeys::Gamepad_LeftShoulder);
	bool bJumpEdge = WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom) || WasInputKeyJustPressed(EKeys::SpaceBar);
	bool bStrikeEdge = WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left) || WasInputKeyJustPressed(EKeys::J) ||
		WasInputKeyJustPressed(EKeys::LeftMouseButton) || WasInputKeyJustPressed(EKeys::LeftControl) ||
		WasInputKeyJustPressed(EKeys::MiddleMouseButton);
	bool bCapEdge = WasInputKeyJustPressed(EKeys::Gamepad_LeftShoulder) || WasInputKeyJustPressed(EKeys::K) ||
		WasInputKeyJustPressed(EKeys::RightMouseButton);
	bool bHandsEdge = false;
	// The rework's verbs (design 2): up (W, the stick up), focus (F, pad Y held), the wave (R, pad B), Lokum (Q, pad LT),
	// the forge (U). The trigger and the stick give edges from their last level.
	const bool bLeftTriggerNow = LeftTrigger > 0.5f;
	bool bUpNow = IsInputKeyDown(EKeys::W) || bStickUp;
	bool bUpEdge = WasInputKeyJustPressed(EKeys::W) || (bStickUp && !bStickUpBefore);
	bool bFocusNow = IsInputKeyDown(EKeys::F) || IsInputKeyDown(EKeys::Gamepad_FaceButton_Top);
	bool bWaveEdge = WasInputKeyJustPressed(EKeys::R) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right);
	bool bLokumEdge = WasInputKeyJustPressed(EKeys::Q) || (bLeftTriggerNow && !bLeftTriggerBefore);
	bool bForgeEdge = WasInputKeyJustPressed(EKeys::U);
	bStickUpBefore = bStickUp;
	bLeftTriggerBefore = bLeftTriggerNow;
	if (bReplayKeys)
	{
		// -SunturnDemoReplayKeys: the recorded levels stand in; edges come from their changes. The rework's verbs are not
		// in a replay of keys (a combat record replays without it: docs/handoff/briefs/rework_pc_round1.md).
		bJumpNow = ReplayKeys.bJump;
		bStrikeNow = ReplayKeys.bStrike;
		bDownNow = ReplayKeys.bDown;
		bCapNow = ReplayKeys.bCap;
		bHandsNow = ReplayKeys.bHands;
		bJumpEdge = bJumpNow && !bReplayJumpPrev;
		bStrikeEdge = bStrikeNow && !bReplayStrikePrev;
		bCapEdge = bCapNow && !bReplayCapPrev;
		bHandsEdge = bHandsNow && !bReplayHandsPrev;
		bPadActionPressed = false;
		bReplayJumpPrev = bJumpNow;
		bReplayStrikePrev = bStrikeNow;
		bReplayCapPrev = bCapNow;
		bReplayHandsPrev = bHandsNow;
		bUpNow = false;
		bUpEdge = false;
		bFocusNow = false;
		bWaveEdge = false;
		bLokumEdge = false;
		bForgeEdge = false;
	}
	Pending.LabStickX = bReplayKeys ? 0.0f : RawStickX;
	Pending.LabStickY = bReplayKeys ? 0.0f : RawStickY;
	Pending.LabKeysX = KeyboardX;   // the recorded level under -SunturnDemoReplayKeys (set above)
	Pending.bJumpHeld = bJumpNow;
	Pending.bStrikeHeld = bStrikeNow;
	Pending.bDown = bDownNow;
	Pending.bCapHeld = bCapNow;
	Pending.bHandsHeld = bHandsNow;
	Pending.bBackKeyHeld = false;
	Pending.bUpHeld = bUpNow;
	Pending.bFocusHeld = bFocusNow;
	if (bJumpEdge) { Pending.bJumpPressed = true; }
	if (bStrikeEdge) { Pending.bStrikePressed = true; }
	if (bCapEdge) { Pending.bCapPressed = true; }
	if (bHandsEdge) { Pending.bHandsPressed = true; }
	if (bUpEdge) { Pending.bUpPressed = true; }
	if (bWaveEdge) { Pending.bWavePressed = true; }
	if (bLokumEdge) { Pending.bLokumCallPressed = true; }
	if (bForgeEdge) { Pending.bForgePressed = true; }
	if (bJumpEdge || bStrikeEdge || bCapEdge || bHandsEdge)
	{
		Pending.bActionGamepad = bPadActionPressed;
	}
	if (!bReplayKeys)
	{
		// Menu chapter direct selection (1-5) across all 5 countries!
		if (WasInputKeyJustPressed(EKeys::One))   { Pending.MenuChapterChoice = 1; }
		if (WasInputKeyJustPressed(EKeys::Two))   { Pending.MenuChapterChoice = 2; }
		if (WasInputKeyJustPressed(EKeys::Three)) { Pending.MenuChapterChoice = 3; }
		if (WasInputKeyJustPressed(EKeys::Four))  { Pending.MenuChapterChoice = 4; }
		if (WasInputKeyJustPressed(EKeys::Five))  { Pending.MenuChapterChoice = 5; }
		if (WasInputKeyJustPressed(EKeys::Left) || WasInputKeyJustPressed(EKeys::A) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Left)) { Pending.bNavLeftPressed = true; }
		if (WasInputKeyJustPressed(EKeys::Right) || WasInputKeyJustPressed(EKeys::D) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Right)) { Pending.bNavRightPressed = true; }
		if (WasInputKeyJustPressed(EKeys::Up) || WasInputKeyJustPressed(EKeys::W) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up)) { Pending.bNavUpPressed = true; }
		if (WasInputKeyJustPressed(EKeys::Down) || WasInputKeyJustPressed(EKeys::S) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Down)) { Pending.bNavDownPressed = true; }
		if (WasInputKeyJustPressed(EKeys::Enter)) { Pending.bConfirmPressed = true; }
		if (WasInputKeyJustPressed(EKeys::N) || WasInputKeyJustPressed(EKeys::F6)) { Pending.bSwitchChapter = true; }
		// design 2 (ruling 35): the book is Tab and the pad's View (B as before, unshown); pause is Esc and the pad's Menu;
		// interact is E and the pad's D-pad up (V as before, unshown); pad B is also "back" on a screen
		if (WasInputKeyJustPressed(EKeys::B) || WasInputKeyJustPressed(EKeys::Tab) || WasInputKeyJustPressed(EKeys::Gamepad_Special_Left)) { Pending.bBookPressed = true; }
		if (WasInputKeyJustPressed(EKeys::Gamepad_Special_Right)) { Pending.bMenuEscapePressed = true; }
		if (WasInputKeyJustPressed(EKeys::E) || WasInputKeyJustPressed(EKeys::V) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up)) { Pending.bDioramaPressed = true; }
		if (WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right)) { Pending.bPadBackPressed = true; }
#if !UE_BUILD_SHIPPING
		// the rumble test page (phase 0): the keyboard's T only, never the pad and never in Shipping (ruling 35)
		if (WasInputKeyJustPressed(EKeys::T)) { Pending.bToggleRumblePage = true; }
#endif
	}

	// ---- shell debug keys (non-shipping builds only: B-002) ----
#if !UE_BUILD_SHIPPING
	if (WasInputKeyJustPressed(EKeys::F1)) { Pending.bToggleOverlay = true; }
	if (WasInputKeyJustPressed(EKeys::F2)) { Pending.bCycleQuality = true; }
	if (WasInputKeyJustPressed(EKeys::F5)) { Pending.bReloadData = true; }
	if (WasInputKeyJustPressed(EKeys::F9)) { Pending.bWriteReport = true; }
#endif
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
	bReplayJumpPrev = false;
	bReplayStrikePrev = false;
	bReplayCapPrev = false;
	bReplayHandsPrev = false;
}

// ---- rumble ----

void ASunturnPlayerController::SetMotorLevels(float Low, float High)
{
	RumbleLevelTick = RumbleTick;
	// 0..1; anything not clearly above 0 (NaN included) is off.
	const float ClampedLow = Low > 0.0005f ? FMath::Min(Low, 1.0f) : 0.0f;
	const float ClampedHigh = High > 0.0005f ? FMath::Min(High, 1.0f) : 0.0f;
	if (bRumbleBlocked || (ClampedLow <= 0.0f && ClampedHigh <= 0.0f))
	{
		StopMotorsBecause(bRumbleBlocked ? TEXT("paused or unfocused") : TEXT("levels 0"));
		return;
	}
	if (!bMotorsRunning)
	{
		bMotorsRunning = true;
		RumbleOnTicks = 0;
		PeakLow = 0.0f;
		PeakHigh = 0.0f;
		UE_LOG(LogSunturn, Log, TEXT("rumble: on (low %.2f, high %.2f) via %s"), static_cast<double>(ClampedLow),
			static_cast<double>(ClampedHigh), GetRumblePathName());
	}
	SendMotors(ClampedLow, ClampedHigh);
	SentLow = ClampedLow;
	SentHigh = ClampedHigh;
	PeakLow = FMath::Max(PeakLow, ClampedLow);
	PeakHigh = FMath::Max(PeakHigh, ClampedHigh);
}

void ASunturnPlayerController::StopMotors()
{
	StopMotorsBecause(TEXT("StopMotors"));
}

void ASunturnPlayerController::StopMotorsBecause(const TCHAR* Why)
{
	if (!bMotorsRunning && RumbleLowHandle == 0 && RumbleHighHandle == 0)
	{
		return;
	}
	SendMotors(0.0f, 0.0f);
	if (bMotorsRunning)
	{
		UE_LOG(LogSunturn, Log, TEXT("rumble: off after %d ticks (peak low %.2f, high %.2f): %s"), RumbleOnTicks,
			static_cast<double>(PeakLow), static_cast<double>(PeakHigh), Why);
	}
	bMotorsRunning = false;
	SentLow = 0.0f;
	SentHigh = 0.0f;
}

void ASunturnPlayerController::SendMotors(float Low, float High)
{
	APlayerController& AsEngineController = *this;
	switch (SunturnRumble::CompiledRumblePath)
	{
	case SunturnRumble::EPath::DynamicForceFeedback:
		SunturnRumble::SendDynamic(AsEngineController, RumbleLowHandle, Low, true);
		SunturnRumble::SendDynamic(AsEngineController, RumbleHighHandle, High, false);
		break;
	case SunturnRumble::EPath::InputInterface:
		// Controller 0: the only local player. (The PlayerController writes these channels itself every tick
		// and may overwrite this value: see docs/handoff/briefs/feel_lab_pc_round0.md.)
		static_cast<void>(SunturnRumble::SendChannels<SunturnRumble::FInputApp, SunturnRumble::FInputValues>(0, Low, High));
		break;
	case SunturnRumble::EPath::None:
		break;
	}
}

const TCHAR* ASunturnPlayerController::GetRumblePathName() const
{
	switch (SunturnRumble::CompiledRumblePath)
	{
	case SunturnRumble::EPath::DynamicForceFeedback:
		return TEXT("PlayDynamicForceFeedback");
	case SunturnRumble::EPath::InputInterface:
		return TEXT("IInputInterface");
	case SunturnRumble::EPath::None:
		break;
	}
	return TEXT("none");
}

FSunturnInput ASunturnPlayerController::ConsumeInput()
{
	const FSunturnInput Result = Pending;
	Pending.TurnNotches = 0.0f;
	Pending.bToggleOverlay = false;
	Pending.bCycleQuality = false;
	Pending.bReloadData = false;
	Pending.bWriteReport = false;
	Pending.bJumpPressed = false;
	Pending.bStrikePressed = false;
	Pending.bCapPressed = false;
	Pending.bHandsPressed = false;
	Pending.PresetPressed = 0;
	Pending.bToggleRumblePage = false;
	Pending.bNavLeftPressed = false;
	Pending.bNavRightPressed = false;
	Pending.bNavUpPressed = false;
	Pending.bNavDownPressed = false;
	Pending.bConfirmPressed = false;
	Pending.bSwitchChapter = false;
	Pending.bBookPressed = false;
	Pending.bLokumCallPressed = false;
	Pending.bDioramaPressed = false;
	Pending.bMenuEscapePressed = false;
	Pending.bDashPressed = false;
	Pending.bUpPressed = false;
	Pending.bWavePressed = false;
	Pending.bForgePressed = false;
	Pending.bPadBackPressed = false;
	Pending.MenuChapterChoice = 0;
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
