// SunturnPlayerController.h - reads the keyboard / gamepad / mouse wheel by POLLING.
//
// No input assets, no ini mappings, no Enhanced Input: every frame PlayerTick() asks the engine
// "is this key down / was it just pressed" (TECH_SPEC 9.2) and fills a plain FSunturnInput.
// The director takes it once per frame with ConsumeInput(); key presses ("edges") and wheel
// notches are collected until then, so nothing is lost if the director ticks first.
//
// The controller also remembers which actor is the director, so the HUD can find the UI list.
// Esc asks the director to end the game (ConsumeEscape). For -SunturnDemoReplayKeys the director hands
// over recorded levels (SetReplayKeys) that PollInput uses in place of the keys, at the point where
// real keys are read, so everything after the key read runs the real path.
//
// Feel lab (docs/handoff/briefs/feel_lab.md, phases 0 and A):
//   - input: the lab's fields of FSunturnInput (jump, strike, down, cap, up, the dash, focus, the wave, Lokum, the
//     forge, interact, the menus' edges; ACTION 2.2) are polled here too, in the one layout of
//     docs/design/REWORK_2026_12.md 2 (rulings 5, 6, 35): W is "up" and never a jump, Space jumps, Left Shift / RB dash,
//     the right mouse button / LB cap, F / Y focus, R / B the wave, Q / LT Lokum, E / D-pad up interact, U the forge,
//     Tab / View the book, Esc / Menu pause; Left Ctrl / the middle mouse button is the one-key vault (down + strike);
//     the rumble test page is T only, outside Shipping;
//   - rumble: SetMotorLevels(Low, High) once per frame and StopMotors(). The force-feedback call is chosen
//     at compile time by a C++20 requires-check (TECH_SPEC 9.6) between two UNVERIFIED candidates:
//     (a) APlayerController::PlayDynamicForceFeedback (native overload, two handles), (b) the platform
//     input interface's SetForceFeedbackChannelValues; with neither, a silent fallback that sends nothing.
//     GetRumblePathName() says which one this build compiled (logged at BeginPlay). The motors also stop on
//     pause, focus loss, EndPlay (quit) and when no level arrived for 6 ticks (watchdog).
#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "GameFramework/PlayerController.h"
#include "UObject/WeakObjectPtrTemplates.h"

#include "Shell/SunturnFrame.h"

#include "SunturnPlayerController.generated.h"

class ASunturnDirector;

// Recorded levels standing in for the keys while a replay runs with -SunturnDemoReplayKeys.
struct FSunturnReplayKeys
{
	int32 Serial = -1;          // the replay update these levels belong to (read back with GetReplayKeysPolled)
	float MoveX = 0.0f;         // stands in for A / D: -1..1
	bool bHurry = false;        // Shift
	bool bAstrolabe = false;    // Tab
	float ExtraTurn = 0.0f;     // stands in for LB / RB: the turn the record has beyond what Tab + A / D gives
	float TurnNotches = 0.0f;   // wheel notches
	bool bInteract = false;     // E held
	bool bCompanion = false;    // Q held
	// Feel lab levels (a record of the garden leaves them false). Edges are derived from these levels.
	bool bJump = false;         // Space / pad A held
	bool bStrike = false;       // J / pad X held
	bool bDown = false;         // S / stick down held
	bool bCap = false;          // K / pad LB held
	bool bHands = false;        // pad B held (the lab's hands: back to the start; the keyboard's R hold is not replayed as a key)
};

UCLASS()
class ASunturnPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ASunturnPlayerController();

	virtual void PlayerTick(float DeltaTime) override;

	// Returns everything gathered since the last call and clears the one-shot parts.
	FSunturnInput ConsumeInput();

	void SetDirector(ASunturnDirector* InDirector);
	ASunturnDirector* GetDirector() const;

	// What happened to the engine's debug key bindings (F1/F2/F5/F9), for the F9 report.
	const FString& GetDebugKeysNote() const { return DebugKeysNote; }

	// True once after Esc went down (the director ends the game).
	bool ConsumeEscape();

	// -SunturnDemoReplayKeys: from now on PollInput reads these levels instead of the keyboard / gamepad.
	void SetReplayKeys(const FSunturnReplayKeys& Keys);
	void StopReplayKeys();
	// The Serial of the levels the last PollInput used (-1: none).
	int32 GetReplayKeysPolled() const { return ReplayKeysPolled; }

	// ---- rumble (feel lab phase 0) ----
	// This frame's two motor levels, 0..1 (low = large / heavy motor, high = small / thin motor). Call once
	// per frame; 0 / 0 stops the motors. Levels are clamped to 0..1 and sent as they are (floors and
	// patterns are the caller's: Shell/Demo/st_rumble_page, later the core's mixer). Ignored (motors held
	// at 0) while the game is paused or the window has no focus.
	void SetMotorLevels(float Low, float High);
	// Stops both motors at once (pause, focus loss, quit; also called by the controller itself).
	void StopMotors();
	// The compiled force-feedback path: "PlayDynamicForceFeedback", "IInputInterface" or "none".
	const TCHAR* GetRumblePathName() const;
	bool AreMotorsRunning() const { return bMotorsRunning; }
	float GetSentLow() const { return SentLow; }
	float GetSentHigh() const { return SentHigh; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void PollInput();
	void SendMotors(float Low, float High);
	void StopMotorsBecause(const TCHAR* Why);

	FSunturnInput Pending;
	TWeakObjectPtr<AActor> DirectorActor;   // weak: the controller never keeps the director alive
	bool bDebugKeysChecked = false;
	bool bInteractLatch = false;    // E / X went down since the last ConsumeInput
	bool bCompanionLatch = false;   // Q / Y went down since the last ConsumeInput
	bool bEscapePressed = false;    // Esc went down since the last ConsumeEscape
	bool bReplayKeys = false;       // -SunturnDemoReplayKeys: PollInput reads ReplayKeys
	FSunturnReplayKeys ReplayKeys;
	int32 ReplayKeysPolled = -1;
	FString DebugKeysNote;

	// ---- feel lab input ----
	bool bReplayJumpPrev = false;   // -SunturnDemoReplayKeys: last recorded levels (edges come from them)
	bool bReplayStrikePrev = false;
	bool bReplayCapPrev = false;
	bool bReplayHandsPrev = false;
	bool bStickUpBefore = false;    // the rework (design 2): the stick's up cone and the left trigger at the last poll
	bool bLeftTriggerBefore = false; // (their edges are "up" pressed and Lokum)

	// ---- rumble ----
	uint64 RumbleLowHandle = 0;     // candidate (a): the action on the large motors (0: none)
	uint64 RumbleHighHandle = 0;    // candidate (a): the action on the small motors
	bool bMotorsRunning = false;    // something non-zero was sent and not stopped yet
	bool bRumbleBlocked = false;    // paused or unfocused at the last PlayerTick
	int32 RumbleTick = 0;           // PlayerTick count
	int32 RumbleLevelTick = -100;   // RumbleTick of the last SetMotorLevels
	int32 RumbleOnTicks = 0;        // ticks since the motors started (for the log)
	float SentLow = 0.0f;
	float SentHigh = 0.0f;
	float PeakLow = 0.0f;           // since the motors started (for the log)
	float PeakHigh = 0.0f;
};
