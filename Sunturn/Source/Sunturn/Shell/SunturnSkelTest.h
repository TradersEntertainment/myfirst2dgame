// SunturnSkelTest.h - EXPERIMENT (PC round 7, character feasibility; round 11, the core's motion dump). Not
// part of the game.
//
// Off unless the command line has -SunturnSkelTest=<mode>:
//   pose  a UPoseableMeshComponent whose bones are set from code every frame (the core's future path:
//         the engine only skins); a few bones swing by a sine so the result is visible in captures.
//   anim  a USkeletalMeshComponent playing one engine animation sequence with PlayAnimation
//         (single-node instance, no Animation Blueprint).
//   dump  a UPoseableMeshComponent driven by a file of bone transforms computed by the core
//         (-SunturnSkelDump=<full path to a "sunturn-engine-pose/1" JSON>; brief lale_motion_pc_round.md):
//         every frame writes all mapped bones; the root motion moves the component.
// Options: -SunturnSkelMesh=<object path> (default: the imported Tripo test woman),
//          -SunturnSkelAnim=<object path> (anim mode), -SunturnSkelYaw=<deg> (default 90; not in dump mode),
//          -SunturnSkelScale=<s> (default 1.66: the test mesh is 1 m tall; Lale's FBX is in metres: use 1).
// Dump mode: -SunturnSkelBurst=stills|flip captures a fixed list of frames (each held still, then captured
//          as Saved/Screenshots/<platform>/skel_<what>_<frame>.png) and then asks to quit; without it the
//          motion loops in real time. -SunturnSkelCam=close|game picks the follow camera of the loop.
// It logs bone count, the first bone names and the cost of the per-frame bone write.
#pragma once

#include "CoreMinimal.h"

class AActor;
class FSunturnDiagnostics;
class USceneComponent;
class USkinnedMeshComponent;
struct FSunturnCameraState;

namespace SunturnSkelTest
{
	// Creates the test component (or returns nullptr and logs why). Mode is "pose", "anim" or "dump".
	USkinnedMeshComponent* Spawn(AActor* Host, USceneComponent* Parent, const FString& Mode, FSunturnDiagnostics& Diag);

	// Pose mode: sets the bones for TimeSeconds. Anim mode: nothing (the engine plays the clip).
	// Dump mode: the frame of the loop or of the burst. bCaptureBusy: the director is still saving the last
	// capture. OutCaptureName: a capture to take now (empty: none). bOutFinished: the burst is complete.
	void Update(USkinnedMeshComponent* Component, float TimeSeconds, bool bCaptureBusy, FString& OutCaptureName,
		bool& bOutFinished, FSunturnDiagnostics& Diag);

	// Dump mode: replaces the probe's camera with one that follows the figure. False: leave the camera alone.
	bool OverrideCamera(const USkinnedMeshComponent* Component, FSunturnCameraState& InOut);
}
