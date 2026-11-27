// SunturnCameraRig.h - drives the director's camera component from FSunturnCameraState.
//
// TECH_SPEC 8: position + look-at target, VERTICAL field of view (converted to Unreal's
// horizontal one from the real viewport aspect every frame), physically based depth of field
// (focus distance, f-stop, large virtual sensor -> miniature look).
//
// The camera component itself is created in the director's constructor (the safest place);
// the director actor is the player's view target, and because it has a camera component the
// engine renders through it (AActor::bFindCameraComponentWhenViewTarget, default true).
#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "UObject/ObjectPtr.h"

#include "Shell/SunturnFrame.h"

#include "SunturnCameraRig.generated.h"

class APlayerController;
class UCameraComponent;

UCLASS()
class USunturnCameraRig : public UObject
{
	GENERATED_BODY()

public:
	void Init(UCameraComponent* InCamera);

	// PlayerController may be nullptr (not spawned yet): 16:9 is assumed for the field of view.
	void Apply(const FSunturnCameraState& State, APlayerController* PlayerController);

	float GetLastHorizontalFov() const { return LastHorizontalFov; }
	int32 GetViewportX() const { return ViewportX; }
	int32 GetViewportY() const { return ViewportY; }

private:
	UPROPERTY()
	TObjectPtr<UCameraComponent> Camera;

	float LastHorizontalFov = 0.0f;
	int32 ViewportX = 0;
	int32 ViewportY = 0;
};
