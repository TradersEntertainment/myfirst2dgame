// SunturnBody.h - body stage 2: the heroine's body in the game, one skeletal mesh posed by the feel lab's numbers.
//
// The lab (Shell/Demo/st_feel_lab.h) solves her bones every step and hands the frame (FSunturnBodyState) her pelvis
// and each bone's change from rest, in scene space, the bones named in a fixed order. This file only applies them,
// the way SunturnSkelTest's dump mode (PC round 11) wrote a pose into a UPoseableMeshComponent:
//   - once per name list: every frame bone is found in the mesh by name (FReferenceSkeleton::FindBoneIndex) and the
//     mesh's reference pose is composed into component space (RefPose[b] * Comp[parent]);
//   - each frame, parent first: a bone the frame lists gets its reference component rotation turned by the lab's change
//     (converted to Unreal's axes by SunturnSpace::Rotation), its place carried by its parent (its reference offset);
//     a bone the frame does not list (the FBX armature's own root bone) follows its parent at its reference; every
//     BoneSpaceTransforms entry is the bone against the mesh's OWN parent (Comp.GetRelativeTransform(ParentComp));
//   - the component sits where the lab's pelvis is (Unreal = 100 (x, -z, y)): its relative location is the pelvis'
//     place less the pelvis bone's component offset.
// -SunturnBodyYaw=<deg> (default 0): a yaw of the whole mesh, for the PC round only, if the import turned her (the axes
// stills of the PC brief show it); the lab's changes are turned with it (G^-1 q G) so the pose stays the lab's.
// -SunturnBodyRest: every bone at its reference pose (the unposed mesh), only the pelvis' place from the lab: the PC
// brief's rest still (previews/character/body/<tag>/pcref_rest.jpg).
// Rework of 1 December (docs/design/REWORK_2026_12.md 3.4, 4, ruling 17): Data/body.json "picture" gives her picture's
// scale (0.78: the mesh and the staff, every component-space offset with them), the clips' own ground speeds (the run
// plays at |vx| / (ground speed x scale)), the squash and stretch of her body and the staff's carry per clip; the staff
// follows her posed fist (its axis and grip read from the hand turned fully onto it) and its lantern is read from the
// staff's sidecar copy Data/body/<staff id>.asset.json (pipeline/cozykit/staff.py).
#pragma once

#include "CoreMinimal.h"

class AActor;
class FSunturnDiagnostics;
class UPoseableMeshComponent;
class USceneComponent;
class USkeletalMesh;
class UStaticMesh;
class UStaticMeshComponent;
class USunturnAssetLibrary;
struct FSunturnBodyState;
struct FSunturnVecS;

namespace SunturnBody
{
	// Creates the posed mesh (hidden until the first frame with a body) or returns nullptr and logs why. Its tick (where
	// the engine rebuilds the skinned pose that Apply marks dirty) is ordered after the host's, so the bones of a frame
	// are shown in that frame, beside her place and the pole the same tick moved.
	UPoseableMeshComponent* Spawn(AActor* Host, USceneComponent* Parent, USkeletalMesh* Mesh, const FString& AssetId, FSunturnDiagnostics& Diag);

	// Loads the real UAnimSequence clips for this body asset (if imported under /Game/Sunturn/Gen/Body/<AssetId>/Anims/).
	void LoadAnims(USunturnAssetLibrary* Library, const FString& AssetId, FSunturnDiagnostics& Diag);

	// Creates the 3D clock & lantern staff component that locks directly onto Lale's live hand bone.
	UStaticMeshComponent* SpawnStaff(AActor* Host, USceneComponent* Parent, UStaticMesh* Mesh, const FString& AssetId, FSunturnDiagnostics& Diag);

	// Poses it from this frame's body state; hides it when the frame has no body. Also locks StaffComponent (if provided)
	// directly to Lale's hand palm bone and optionally outputs the lantern tip position in Scene space S (metres).
	bool Apply(UPoseableMeshComponent* Component, UStaticMeshComponent* StaffComponent, const FSunturnBodyState& Body,
		FSunturnDiagnostics& Diag, FSunturnVecS* OutStaffTipS = nullptr);

	// Her picture's scale (Data/body.json "picture" "scale"; 1 without it), read once: the lights that follow her are
	// lowered with it (SunturnProbeDemo.cpp).
	float PictureScale();
}
