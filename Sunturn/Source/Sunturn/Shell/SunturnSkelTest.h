// SunturnSkelTest.h - EXPERIMENT (PC round 7, character feasibility). Not part of the game.
//
// Off unless the command line has -SunturnSkelTest=<mode>:
//   pose  a UPoseableMeshComponent whose bones are set from code every frame (the core's future path:
//         the engine only skins); a few bones swing by a sine so the result is visible in captures.
//   anim  a USkeletalMeshComponent playing one engine animation sequence with PlayAnimation
//         (single-node instance, no Animation Blueprint).
// Options: -SunturnSkelMesh=<object path> (default: the imported Tripo test woman),
//          -SunturnSkelAnim=<object path> (anim mode), -SunturnSkelYaw=<deg> (default 90),
//          -SunturnSkelScale=<s> (default 1.66: the test mesh is 1 m tall).
// It logs bone count, the first bone names and, in pose mode, the cost of the per-frame update.
#pragma once

#include "CoreMinimal.h"

class AActor;
class FSunturnDiagnostics;
class USceneComponent;
class USkinnedMeshComponent;

namespace SunturnSkelTest
{
	// Creates the test component (or returns nullptr and logs why). Mode is "pose" or "anim".
	USkinnedMeshComponent* Spawn(AActor* Host, USceneComponent* Parent, const FString& Mode, FSunturnDiagnostics& Diag);

	// Pose mode: sets the bones for TimeSeconds. Anim mode: nothing (the engine plays the clip).
	void Update(USkinnedMeshComponent* Component, float TimeSeconds, FSunturnDiagnostics& Diag);
}
