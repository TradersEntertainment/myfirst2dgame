// SunturnCameraRig.cpp - see SunturnCameraRig.h.
#include "Shell/SunturnCameraRig.h"

#include "CoreMinimal.h"
#include "Camera/CameraComponent.h"
#include "Engine/Scene.h"
#include "GameFramework/PlayerController.h"

#include "Shell/SunturnSpace.h"

void USunturnCameraRig::Init(UCameraComponent* InCamera)
{
	Camera = InCamera;
	if (Camera != nullptr)
	{
		// No engine black bars: the full window shows the picture.
		Camera->SetConstraintAspectRatio(false);
	}
}

void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)
{
	if (Camera == nullptr)
	{
		return;
	}

	// Position and orientation: the camera looks along its +X axis, so +X must point at the target.
	const FVector PosU = SunturnSpace::Position(State.Pos);
	const FVector TargetU = SunturnSpace::Position(State.Target);
	FVector LookU = TargetU - PosU;
	if (LookU.Size() < 1.0)
	{
		LookU = FVector(0.0, -1.0, 0.0);   // degenerate input: look into the screen
	}
	Camera->SetWorldLocationAndRotation(PosU, LookU.Rotation());

	// Field of view: the core speaks vertical, Unreal wants horizontal.
	double Aspect = 16.0 / 9.0;
	if (PlayerController != nullptr)
	{
		int32 SizeX = 0;
		int32 SizeY = 0;
		PlayerController->GetViewportSize(SizeX, SizeY);
		if (SizeX > 0 && SizeY > 0)
		{
			Aspect = double(SizeX) / double(SizeY);
			ViewportX = SizeX;
			ViewportY = SizeY;
		}
	}
	LastHorizontalFov = SunturnSpace::HorizontalFovDeg(State.FovVDeg, Aspect);
	Camera->SetFieldOfView(LastHorizontalFov);

	// Depth of field (camera post-process settings are read every frame; no setter needed).
	FPostProcessSettings& PP = Camera->PostProcessSettings;
	PP.bOverride_DepthOfFieldFocalDistance = true;
	PP.DepthOfFieldFocalDistance = FMath::Max(10.0f, State.FocusDistanceM * 100.0f);   // cm; 0 would disable DOF
	PP.bOverride_DepthOfFieldFstop = true;
	PP.DepthOfFieldFstop = FMath::Clamp(State.ApertureFstop, 0.7f, 32.0f);
	PP.bOverride_DepthOfFieldMinFstop = true;
	PP.DepthOfFieldMinFstop = FMath::Min(1.2f, PP.DepthOfFieldFstop);   // lens limit must not clamp our f-stop
	PP.bOverride_DepthOfFieldSensorWidth = true;
	PP.DepthOfFieldSensorWidth = FMath::Clamp(State.SensorWidthMm, 4.0f, 300.0f);   // mm; larger = shallower
	PP.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	PP.AutoExposureApplyPhysicalCameraExposure = 0;   // the f-stop must not change brightness
}
