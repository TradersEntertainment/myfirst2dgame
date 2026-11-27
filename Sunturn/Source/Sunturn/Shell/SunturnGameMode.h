// SunturnGameMode.h - the game mode named in Config/DefaultEngine.ini (GlobalDefaultGameMode).
//
// It only sets the class defaults (our player controller and HUD, no pawn) and spawns the
// director when play starts. Everything else is the director's job.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"

#include "SunturnGameMode.generated.h"

UCLASS()
class ASunturnGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASunturnGameMode();

	virtual void StartPlay() override;
};
