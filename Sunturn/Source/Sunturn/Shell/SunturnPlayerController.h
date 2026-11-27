// SunturnPlayerController.h - reads the keyboard / gamepad / mouse wheel by POLLING.
//
// No input assets, no ini mappings, no Enhanced Input: every frame PlayerTick() asks the engine
// "is this key down / was it just pressed" (TECH_SPEC 9.2) and fills a plain FSunturnInput.
// The director takes it once per frame with ConsumeInput(); key presses ("edges") and wheel
// notches are collected until then, so nothing is lost if the director ticks first.
//
// The controller also remembers which actor is the director, so the HUD can find the UI list.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "UObject/WeakObjectPtrTemplates.h"

#include "Shell/SunturnFrame.h"

#include "SunturnPlayerController.generated.h"

class ASunturnDirector;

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

protected:
	virtual void BeginPlay() override;

private:
	void PollInput();

	FSunturnInput Pending;
	TWeakObjectPtr<AActor> DirectorActor;   // weak: the controller never keeps the director alive
	bool bDebugKeysChecked = false;
	bool bInteractLatch = false;    // E / X went down since the last ConsumeInput
	bool bCompanionLatch = false;   // Q / Y went down since the last ConsumeInput
	FString DebugKeysNote;
};
