// SunturnBody.cpp - see SunturnBody.h. Every engine call here follows SunturnSkelTest.cpp (PC rounds 7 and 11).
#include "Shell/SunturnBody.h"

#include "CoreMinimal.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/EngineTypes.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ReferenceSkeleton.h"
#include "UObject/UObjectGlobals.h"

#include "Shell/SunturnDiagnostics.h"
#include "Shell/SunturnFiles.h"
#include "Shell/SunturnFrame.h"
#include "Shell/SunturnSpace.h"

namespace
{
	// The mapping of the frame's bones onto the mesh, made once per name list (SunturnSkelTest's FDump).
	struct FBodyMap
	{
		bool bReady = false;
		uint32 Revision = 0xFFFFFFFFu;
		int32 NumBones = 0;             // the mesh's
		TArray<int32> FrameOf;          // mesh bone -> frame bone (INDEX_NONE: follows its parent at its reference)
		TArray<FTransform> RefComp;     // mesh bone -> component-space reference transform
		TArray<FTransform> Comp;        // scratch: mesh bone -> component-space transform this frame
		int32 Pelvis = INDEX_NONE;      // the mesh's pelvis bone
		FQuat Yaw = FQuat::Identity;    // -SunturnBodyYaw (G) and its inverse
		FQuat YawInverse = FQuat::Identity;
		bool bRestOnly = false;         // -SunturnBodyRest: every bone at its reference (the PC brief's rest still)
		bool bVisible = false;
		int32 UnsizedFrames = 0;        // frames whose BoneSpaceTransforms did not match the mesh's bones
	};
	FBodyMap Map;

	// Per-frame cost of the pose write, averaged and logged every 600 frames (SunturnSkelTest's cost line).
	double CostSum = 0.0;
	int32 CostFrames = 0;

	float ReadFloat(const TCHAR* Key, float Default)
	{
		FString Text;
		float Value = Default;
		if (FParse::Value(FCommandLine::Get(), Key, Text))
		{
			SunturnFiles::ParseFloat(Text, Value);
		}
		return Value;
	}

	void PrepareMap(const FReferenceSkeleton& Ref, const FSunturnBodyState& Body, FSunturnDiagnostics& Diag)
	{
		const TArray<FTransform>& RefPose = Ref.GetRefBonePose();
		const int32 N = Ref.GetNum();
		Map.NumBones = N;
		Map.RefComp.SetNum(N);
		for (int32 Index = 0; Index < N; ++Index)
		{
			const int32 Parent = Ref.GetParentIndex(Index);
			Map.RefComp[Index] = (Parent == INDEX_NONE) ? RefPose[Index] : RefPose[Index] * Map.RefComp[Parent];
		}
		Map.Comp = Map.RefComp;
		Map.FrameOf.Init(INDEX_NONE, N);
		FString Missing;
		int32 Found = 0;
		for (int32 J = 0; J < Body.BoneNames.Num(); ++J)
		{
			const int32 M = Ref.FindBoneIndex(FName(*Body.BoneNames[J]));
			if (M == INDEX_NONE)
			{
				Missing += (Missing.IsEmpty() ? TEXT("") : TEXT(", ")) + Body.BoneNames[J];
			}
			else
			{
				Map.FrameOf[M] = J;
				++Found;
			}
		}
		FString Extra;
		for (int32 M = 0; M < N; ++M)
		{
			if (Map.FrameOf[M] == INDEX_NONE)
			{
				const FTransform& T = Map.RefComp[M];
				Extra += FString::Printf(TEXT("%s%s (follows its parent; reference location %s scale %s)"), Extra.IsEmpty() ? TEXT("") : TEXT(", "),
					*Ref.GetBoneName(M).ToString(), *T.GetLocation().ToString(), *T.GetScale3D().ToString());
			}
		}
		Map.Pelvis = Ref.FindBoneIndex(FName(TEXT("pelvis")));
		Map.Revision = Body.NamesRevision;
		Map.bReady = Map.Pelvis != INDEX_NONE && Found > 0;
		Diag.Info(FString::Printf(TEXT("body: mesh %d bones, the lab names %d, %d found; lab bones not in the mesh: %s; mesh bones the lab does not name: %s"),
			N, Body.BoneNames.Num(), Found, Missing.IsEmpty() ? TEXT("none") : *Missing, Extra.IsEmpty() ? TEXT("none") : *Extra));
		// The reference pose in component space: the PC brief's axes check (her up is +Z, her front +X, her left -Y).
		for (const TCHAR* Name : { TEXT("pelvis"), TEXT("head"), TEXT("thigh_l"), TEXT("thigh_r"), TEXT("hand_r"), TEXT("foot_l") })
		{
			const int32 M = Ref.FindBoneIndex(FName(Name));
			if (M != INDEX_NONE)
			{
				Diag.Info(FString::Printf(TEXT("body: reference pose %s at %s cm (component space), rotation %s"), Name,
					*Map.RefComp[M].GetLocation().ToString(), *Map.RefComp[M].GetRotation().Rotator().ToString()));
			}
		}
		if (!Map.bReady)
		{
			Diag.Warn(TEXT("body: the mesh has no pelvis bone or none of the lab's bones: not posed"));
		}
	}
}

namespace SunturnBody
{
	UPoseableMeshComponent* Spawn(AActor* Host, USceneComponent* Parent, USkeletalMesh* Mesh, const FString& AssetId, FSunturnDiagnostics& Diag)
	{
		if (Host == nullptr || Parent == nullptr || Mesh == nullptr)
		{
			Diag.Warn(FString::Printf(TEXT("body: %s not spawned (no mesh)"), *AssetId));
			return nullptr;
		}
		UPoseableMeshComponent* Component = NewObject<UPoseableMeshComponent>(Host);
		if (Component == nullptr)
		{
			return nullptr;
		}
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetupAttachment(Parent);
		const float YawDeg = ReadFloat(TEXT("SunturnBodyYaw="), 0.0f);
		Map = FBodyMap();
		Map.Yaw = FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(YawDeg));
		Map.YawInverse = FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(-YawDeg));
		Map.bRestOnly = FParse::Param(FCommandLine::Get(), TEXT("SunturnBodyRest"));
		Component->SetRelativeRotation(FRotator(0.0, double(YawDeg), 0.0));
		Component->RegisterComponent();
		// The skinned pose is rebuilt in the component's own tick: after the director's, which writes it (and moves the
		// pole) each frame; otherwise her bones may show the previous frame's pose at this frame's place.
		Component->AddTickPrerequisiteActor(Host);
		Component->SetSkinnedAssetAndUpdate(Mesh, true);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetVisibility(false);
		const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton();
		FString Names;
		for (int32 Index = 0; Index < Ref.GetNum() && Index < 6; ++Index)
		{
			Names += (Index > 0 ? TEXT(", ") : TEXT("")) + Ref.GetBoneName(Index).ToString();
		}
		Diag.Info(FString::Printf(TEXT("body: %s, mesh %s, %d bones (%s ...), yaw %.0f (-SunturnBodyYaw)%s"), *AssetId, *Mesh->GetPathName(), Ref.GetNum(),
			*Names, double(YawDeg), Map.bRestOnly ? TEXT(", -SunturnBodyRest: every bone at its reference, only the pelvis' place from the lab") : TEXT("")));
		return Component;
	}

	bool Apply(UPoseableMeshComponent* Component, const FSunturnBodyState& Body, FSunturnDiagnostics& Diag)
	{
		if (!Body.bShown)
		{
			if (Component != nullptr && Map.bVisible)
			{
				Component->SetVisibility(false);
				Map.bVisible = false;
			}
			return true;
		}
		if (Component == nullptr || Component->GetSkinnedAsset() == nullptr)
		{
			return false;
		}
		const FReferenceSkeleton& Ref = Component->GetSkinnedAsset()->GetRefSkeleton();
		const TArray<FTransform>& RefPose = Ref.GetRefBonePose();
		if (Map.Revision != Body.NamesRevision || Map.NumBones != Ref.GetNum())
		{
			PrepareMap(Ref, Body, Diag);
		}
		const int32 N = Ref.GetNum();
		if (!Map.bReady)
		{
			return false;
		}
		if (Component->BoneSpaceTransforms.Num() != N || Map.RefComp.Num() != N)
		{
			++Map.UnsizedFrames;
			if (Map.UnsizedFrames == 60)
			{
				Diag.Warn(FString::Printf(TEXT("body: the mesh's bone transforms are %d, its bones %d, for 60 frames: not posed"),
					Component->BoneSpaceTransforms.Num(), N));
			}
			return Map.UnsizedFrames < 60;
		}
		Map.UnsizedFrames = 0;
		const double Start = FPlatformTime::Seconds();
		// Component space, parent first: a listed bone turned by the lab's change (q_U * reference rotation), its place
		// carried by its parent; any other bone follows its parent at its reference.
		for (int32 M = 0; M < N; ++M)
		{
			const int32 Parent = Ref.GetParentIndex(M);
			const FTransform Carried = (Parent == INDEX_NONE) ? RefPose[M] : RefPose[M] * Map.Comp[Parent];
			const int32 J = Map.FrameOf[M];
			if (J == INDEX_NONE || J >= Body.Deltas.Num() || Map.bRestOnly)
			{
				Map.Comp[M] = Carried;
			}
			else
			{
				const FQuat Q = Map.YawInverse * SunturnSpace::Rotation(Body.Deltas[J]) * Map.Yaw;
				Map.Comp[M] = FTransform(Q * Map.RefComp[M].GetRotation(), Carried.GetLocation(), Map.RefComp[M].GetScale3D());
			}
		}
		for (int32 M = 0; M < N; ++M)
		{
			const int32 Parent = Ref.GetParentIndex(M);
			Component->BoneSpaceTransforms[M] = (Parent == INDEX_NONE) ? Map.Comp[M] : Map.Comp[M].GetRelativeTransform(Map.Comp[Parent]);
		}
		Component->MarkRefreshTransformDirty();
		// Her pelvis where the lab's is: the component's place = the pelvis' place less the pelvis bone's (turned) offset.
		Component->SetRelativeLocation(SunturnSpace::Position(Body.Pelvis) - Map.Yaw.RotateVector(Map.Comp[Map.Pelvis].GetLocation()));
		if (!Map.bVisible)
		{
			Component->SetVisibility(true);
			Map.bVisible = true;
		}
		CostSum += FPlatformTime::Seconds() - Start;
		++CostFrames;
		if (CostFrames >= 600)
		{
			Diag.Info(FString::Printf(TEXT("body: %d bones written, %.1f us per frame (average of %d frames); pelvis at %s cm"), N,
				1.0e6 * CostSum / double(CostFrames), CostFrames, *SunturnSpace::Position(Body.Pelvis).ToString()));
			CostSum = 0.0;
			CostFrames = 0;
		}
		return true;
	}
}
