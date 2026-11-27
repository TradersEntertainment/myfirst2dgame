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
#pragma once

#include "CoreMinimal.h"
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

protected:
	virtual void BeginPlay() override;

private:
	void PollInput();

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
};
