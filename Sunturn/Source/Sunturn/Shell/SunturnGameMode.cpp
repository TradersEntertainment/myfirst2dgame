// SunturnGameMode.cpp - see SunturnGameMode.h.
#include "Shell/SunturnGameMode.h"

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"

#include "Shell/SunturnDirector.h"
#include "Shell/SunturnHUD.h"
#include "Shell/SunturnLog.h"
#include "Shell/SunturnPlayerController.h"

ASunturnGameMode::ASunturnGameMode()
{
	PlayerControllerClass = ASunturnPlayerController::StaticClass();
	HUDClass = ASunturnHUD::StaticClass();
	// No pawn: the player is "Lale" inside the director's simulation, not an engine pawn.
	// (The engine may log once that it could not spawn a pawn - that is expected.)
	DefaultPawnClass = nullptr;
}

void ASunturnGameMode::StartPlay()
{
	Super::StartPlay();

	UWorld* const ThisWorld = GetWorld();
	if (ThisWorld == nullptr)
	{
		UE_LOG(LogSunturn, Error, TEXT("StartPlay: no world - the director was not spawned"));
		return;
	}
	FActorSpawnParameters SpawnInfo;
	SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ASunturnDirector* Director = ThisWorld->SpawnActor<ASunturnDirector>(ASunturnDirector::StaticClass(),
		FVector::ZeroVector, FRotator(0.0, 0.0, 0.0), SpawnInfo);
	if (Director == nullptr)
	{
		UE_LOG(LogSunturn, Error, TEXT("StartPlay: spawning ASunturnDirector failed"));
		return;
	}
	UE_LOG(LogSunturn, Log, TEXT("StartPlay: director spawned"));
}
