// SunturnSkelTest.cpp - EXPERIMENT, see SunturnSkelTest.h. Not part of the game.
#include "Shell/SunturnSkelTest.h"

#include "CoreMinimal.h"
#include "Animation/AnimationAsset.h"
#include "Animation/Skeleton.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ReferenceSkeleton.h"
#include "UObject/UObjectGlobals.h"

#include "Shell/SunturnDiagnostics.h"
#include "Shell/SunturnFiles.h"

namespace
{
	const TCHAR* const DefaultMesh = TEXT("/Game/Sunturn/Gen/Exp/woman_fbx/rigged_export.rigged_export");

	// Per-frame cost of the pose update (pose mode), averaged and logged every two seconds.
	double CostSum = 0.0;
	int32 CostFrames = 0;
	float NextCostLog = 2.0f;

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

	// Rotates one bone (parent-relative transform) about an axis of its own frame.
	void RotateBone(UPoseableMeshComponent& Pose, const FReferenceSkeleton& Ref, const TCHAR* Bone, const FVector& Axis, float Degrees)
	{
		const int32 Index = Ref.FindBoneIndex(FName(Bone));
		if (Index == INDEX_NONE || !Pose.BoneSpaceTransforms.IsValidIndex(Index))
		{
			return;
		}
		FTransform& Local = Pose.BoneSpaceTransforms[Index];
		Local.SetRotation(Local.GetRotation() * FQuat(Axis, FMath::DegreesToRadians(Degrees)));
	}
}

namespace SunturnSkelTest
{
	USkinnedMeshComponent* Spawn(AActor* Host, USceneComponent* Parent, const FString& Mode, FSunturnDiagnostics& Diag)
	{
		if (Host == nullptr || Parent == nullptr)
		{
			return nullptr;
		}
		FString MeshPath = DefaultMesh;
		FParse::Value(FCommandLine::Get(), TEXT("SunturnSkelMesh="), MeshPath);
		USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *MeshPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (Mesh == nullptr)
		{
			Diag.Warn(FString::Printf(TEXT("skeltest: skeletal mesh not found: %s"), *MeshPath));
			return nullptr;
		}

		USkinnedMeshComponent* Component = nullptr;
		if (Mode.Equals(TEXT("anim"), ESearchCase::IgnoreCase))
		{
			Component = NewObject<USkeletalMeshComponent>(Host);
		}
		else
		{
			Component = NewObject<UPoseableMeshComponent>(Host);
		}
		if (Component == nullptr)
		{
			return nullptr;
		}
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetupAttachment(Parent);
		// At the probe figure's place (scene x = -3), half a metre nearer the camera; Unreal = 100*(x, -z, y).
		const float Scale = ReadFloat(TEXT("SunturnSkelScale="), 1.66f);
		const float Yaw = ReadFloat(TEXT("SunturnSkelYaw="), 90.0f);
		Component->SetRelativeLocation(FVector(-300.0, 50.0, 0.0));
		Component->SetRelativeRotation(FRotator(0.0, double(Yaw), 0.0));
		Component->SetRelativeScale3D(FVector(double(Scale)));
		Component->RegisterComponent();
		Component->SetSkinnedAssetAndUpdate(Mesh, true);

		const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton();
		FString Names;
		for (int32 Index = 0; Index < Ref.GetNum() && Index < 12; ++Index)
		{
			Names += (Index > 0 ? TEXT(", ") : TEXT("")) + Ref.GetBoneName(Index).ToString();
		}
		Diag.Info(FString::Printf(TEXT("skeltest %s: %s, %d bones (%s ...), scale %.2f, yaw %.0f"), *Mode, *MeshPath,
			Ref.GetNum(), *Names, Scale, Yaw));

		USkeletalMeshComponent* Skeletal = Cast<USkeletalMeshComponent>(Component);
		if (Skeletal != nullptr)
		{
			FString AnimPath;
			FParse::Value(FCommandLine::Get(), TEXT("SunturnSkelAnim="), AnimPath);
			UAnimationAsset* Anim = AnimPath.IsEmpty() ? nullptr : LoadObject<UAnimationAsset>(nullptr, *AnimPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
			if (Anim == nullptr)
			{
				Diag.Warn(FString::Printf(TEXT("skeltest anim: animation not found: '%s'"), *AnimPath));
			}
			else
			{
				Skeletal->PlayAnimation(Anim, true);   // single-node instance, no Animation Blueprint
				Diag.Info(FString::Printf(TEXT("skeltest anim: playing %s (skeleton %s)"), *Anim->GetPathName(),
					Anim->GetSkeleton() != nullptr ? *Anim->GetSkeleton()->GetPathName() : TEXT("none")));
			}
		}
		return Component;
	}

	void Update(USkinnedMeshComponent* Component, float TimeSeconds, FSunturnDiagnostics& Diag)
	{
		UPoseableMeshComponent* Pose = Cast<UPoseableMeshComponent>(Component);
		USkeletalMeshComponent* Skeletal = Cast<USkeletalMeshComponent>(Component);
		if (Skeletal != nullptr && TimeSeconds >= NextCostLog)
		{
			// Anim mode: where the engine puts the bones (world, cm) and the component bounds.
			NextCostLog = TimeSeconds + 2.0f;
			Diag.Info(FString::Printf(TEXT("skeltest anim: head %s pelvis %s root %s bounds origin %s extent %s visible %d"),
				*Skeletal->GetBoneLocation(FName(TEXT("head"))).ToString(), *Skeletal->GetBoneLocation(FName(TEXT("pelvis"))).ToString(),
				*Skeletal->GetBoneLocation(FName(TEXT("root"))).ToString(), *Skeletal->Bounds.Origin.ToString(),
				*Skeletal->Bounds.BoxExtent.ToString(), Skeletal->IsVisible() ? 1 : 0));
		}
		if (Pose == nullptr || Pose->GetSkinnedAsset() == nullptr)
		{
			return;
		}
		const double Start = FPlatformTime::Seconds();
		const FReferenceSkeleton& Ref = Pose->GetSkinnedAsset()->GetRefSkeleton();
		const TArray<FTransform>& RefPose = Ref.GetRefBonePose();
		if (Pose->BoneSpaceTransforms.Num() != RefPose.Num())
		{
			return;
		}
		// Every bone from the reference pose (as the core would write all 80 each frame) ...
		for (int32 Index = 0; Index < RefPose.Num(); ++Index)
		{
			Pose->BoneSpaceTransforms[Index] = RefPose[Index];
		}
		// ... then a visible motion: arms swing in opposition, the chest bends, the left hand rises.
		const float S = FMath::Sin(TimeSeconds * 2.0f);
		RotateBone(*Pose, Ref, TEXT("upperarm_l"), FVector::ZAxisVector, 35.0f * S);
		RotateBone(*Pose, Ref, TEXT("upperarm_r"), FVector::ZAxisVector, -35.0f * S);
		RotateBone(*Pose, Ref, TEXT("spine_03"), FVector::YAxisVector, 12.0f * FMath::Sin(TimeSeconds * 1.3f));
		RotateBone(*Pose, Ref, TEXT("lowerarm_l"), FVector::ZAxisVector, 45.0f + 30.0f * S);
		RotateBone(*Pose, Ref, TEXT("hand_l"), FVector::YAxisVector, 40.0f);
		Pose->MarkRefreshTransformDirty();

		CostSum += FPlatformTime::Seconds() - Start;
		++CostFrames;
		if (TimeSeconds >= NextCostLog && CostFrames > 0)
		{
			Diag.Info(FString::Printf(TEXT("skeltest pose: %d bones set, %.1f us per frame (avg of %d frames), arm swing %.0f deg"),
				RefPose.Num(), 1.0e6 * CostSum / double(CostFrames), CostFrames, 35.0f * S));
			CostSum = 0.0;
			CostFrames = 0;
			NextCostLog = TimeSeconds + 2.0f;
		}
	}
}
