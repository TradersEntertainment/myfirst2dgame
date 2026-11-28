// SunturnSkelTest.cpp - EXPERIMENT, see SunturnSkelTest.h. Not part of the game.
#include "Shell/SunturnSkelTest.h"

#include "CoreMinimal.h"
#include "Animation/AnimationAsset.h"
#include "Animation/Skeleton.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/EngineTypes.h"
#include "Engine/Scene.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ReferenceSkeleton.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/WeakObjectPtrTemplates.h"

#include "Shell/SunturnDiagnostics.h"
#include "Shell/SunturnFiles.h"
#include "Shell/SunturnFrame.h"

#include "Core/st_json.h"

#include <cstddef>

namespace
{
	const TCHAR* const DefaultMesh = TEXT("/Game/Sunturn/Gen/Exp/woman_fbx/rigged_export.rigged_export");

	// Per-frame cost of the pose update (pose and dump modes), averaged and logged every two seconds.
	double CostSum = 0.0;
	int32 CostFrames = 0;
	double CostSumAll = 0.0;
	int32 CostFramesAll = 0;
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

	// ---- dump mode: the core's per-frame bone transforms ("sunturn-engine-pose/1") ----
	struct FDump
	{
		bool bLoaded = false;
		float Fps = 60.0f;
		int32 NumBones = 0;
		int32 NumFrames = 0;
		TArray<FString> Names;
		TArray<int32> Parents;          // dump indices, -1 = the component
		TArray<float> Bones;            // NumFrames * NumBones * 7: parent-relative t (cm) and q, UE axes
		TArray<FVector> Actor;          // root motion per frame (cm)
		TArray<FString> Clip;
		TArray<bool> Frozen;
		TArray<FString> Events;
		FQuat ActorRotation = FQuat::Identity;
		TArray<int32> MeshIndex;        // dump bone -> mesh bone (INDEX_NONE if missing)
		TArray<FTransform> RefComp;     // mesh bone -> component-space reference transform
		TArray<int32> DumpOf;           // mesh bone -> dump bone (INDEX_NONE: kept at the reference pose)
		TArray<FTransform> Comp;        // scratch: mesh bone -> component-space transform this frame
		TArray<FVector> CorePos;        // scratch: dump bone -> component-space position
		TArray<FQuat> CoreRot;          // scratch: dump bone -> component-space rotation (core frame)
		FVector Offset = FVector(-300.0, 200.0, 0.0);   // where frame 0's actor position is put (cm)
		float Scale = 1.0f;
	};
	FDump Dump;

	struct FShot
	{
		int32 Frame = 0;
		FString Name;
		bool bGameCamera = false;
		bool bMirror = false;
	};
	TArray<FShot> Shots;
	bool bBurst = false;
	int32 ShotIndex = 0;
	int32 HoldTicks = 0;
	bool bShotRequested = false;
	const int32 HoldTicksBeforeCapture = 45;   // let the temporal upscaler settle on the held pose
	const float BurstStartSeconds = 8.0f;      // the level, shaders and exposure settle first
	int32 CurrentFrame = 0;
	bool bGameCamera = false;
	bool bMirror = false;
	int32 LastLoggedFrame = -1;

	// A test fill light on the camera side (the probe's sun is always behind the play plane, so a side view is
	// backlit). Owned by the director actor (created with it as outer); moved with the figure.
	TWeakObjectPtr<UPointLightComponent> FillLight;
	const FVector FillOffset(0.0, 450.0, 160.0);   // cm from the figure: toward the camera, a little above

	FString Lower(const FString& S)
	{
		return S.ToLower();
	}

	bool LoadDump(const FString& Path, FSunturnDiagnostics& Diag)
	{
		st::json::Value Root;
		FString Error;
		if (!SunturnFiles::LoadJsonFile(Path, Root, Error))
		{
			Diag.Warn(FString::Printf(TEXT("skeltest dump: %s %s"), *Path, *Error));
			return false;
		}
		Dump = FDump();
		Dump.Fps = FMath::Max(1.0f, SunturnFiles::GetNumber(&Root, "fps", 60.0f));
		SunturnFiles::GetStringArray(&Root, "bones", Dump.Names);
		Dump.NumBones = Dump.Names.Num();
		if (const st::json::Value* Parents = SunturnFiles::GetArrayField(&Root, "parents"))
		{
			for (std::size_t Index = 0; Index < Parents->size(); ++Index)
			{
				Dump.Parents.Add(int32(Parents->at(Index).as_float(-1.0f)));
			}
		}
		if (const st::json::Value* Rot = SunturnFiles::GetArrayField(&Root, "actor_rotation"))
		{
			if (Rot->size() == 4)
			{
				Dump.ActorRotation = FQuat(Rot->at(0).as_float(0.0f), Rot->at(1).as_float(0.0f), Rot->at(2).as_float(0.0f),
					Rot->at(3).as_float(1.0f)).GetNormalized();
			}
		}
		const st::json::Value* Frames = SunturnFiles::GetArrayField(&Root, "frames");
		if (Dump.NumBones == 0 || Dump.Parents.Num() != Dump.NumBones || Frames == nullptr)
		{
			Diag.Warn(FString::Printf(TEXT("skeltest dump: %s has %d bones, %d parents, frames %s"), *Path, Dump.NumBones,
				Dump.Parents.Num(), Frames != nullptr ? TEXT("yes") : TEXT("missing")));
			return false;
		}
		const int32 Stride = Dump.NumBones * 7;
		for (std::size_t Index = 0; Index < Frames->size(); ++Index)
		{
			const st::json::Value* F = &Frames->at(Index);
			const st::json::Value* B = SunturnFiles::GetArrayField(F, "bones");
			if (B == nullptr || int32(B->size()) != Stride)
			{
				Diag.Warn(FString::Printf(TEXT("skeltest dump: frame %d has %d numbers, expected %d - stopping there"), int32(Index),
					B != nullptr ? int32(B->size()) : 0, Stride));
				break;
			}
			for (std::size_t K = 0; K < B->size(); ++K)
			{
				Dump.Bones.Add(B->at(K).as_float(0.0f));
			}
			FSunturnVecS A;
			SunturnFiles::GetVec3(F, "actor", A);
			Dump.Actor.Add(FVector(double(A.X), double(A.Y), double(A.Z)));   // already cm, UE axes
			Dump.Clip.Add(SunturnFiles::GetString(F, "clip", FString()));
			Dump.Frozen.Add(SunturnFiles::GetBool(F, "frozen", false));
			TArray<FString> Ev;
			SunturnFiles::GetStringArray(F, "events", Ev);
			Dump.Events.Add(FString::Join(Ev, TEXT(" ")));
		}
		Dump.NumFrames = Dump.Actor.Num();
		Dump.bLoaded = Dump.NumFrames > 0;
		Diag.Info(FString::Printf(TEXT("skeltest dump: %s: %d bones, %d frames at %.0f Hz (%.2f s), actor rotation (%.4f, %.4f, %.4f, %.4f)"),
			*Path, Dump.NumBones, Dump.NumFrames, Dump.Fps, float(Dump.NumFrames) / Dump.Fps, Dump.ActorRotation.X, Dump.ActorRotation.Y,
			Dump.ActorRotation.Z, Dump.ActorRotation.W));
		return Dump.bLoaded;
	}

	// Maps the dump onto the mesh once: bone indices, reference component transforms, a consistency check.
	void PrepareDump(const FReferenceSkeleton& Ref, FSunturnDiagnostics& Diag)
	{
		const TArray<FTransform>& RefPose = Ref.GetRefBonePose();
		const int32 N = Ref.GetNum();
		Dump.RefComp.SetNum(N);
		for (int32 Index = 0; Index < N; ++Index)
		{
			const int32 Parent = Ref.GetParentIndex(Index);
			Dump.RefComp[Index] = (Parent == INDEX_NONE) ? RefPose[Index] : RefPose[Index] * Dump.RefComp[Parent];
		}
		Dump.Comp = Dump.RefComp;
		Dump.DumpOf.Init(INDEX_NONE, N);
		Dump.MeshIndex.Init(INDEX_NONE, Dump.NumBones);
		FString Missing;
		for (int32 J = 0; J < Dump.NumBones; ++J)
		{
			const int32 M = Ref.FindBoneIndex(FName(*Dump.Names[J]));
			Dump.MeshIndex[J] = M;
			if (M == INDEX_NONE)
			{
				Missing += (Missing.IsEmpty() ? TEXT("") : TEXT(", ")) + Dump.Names[J];
			}
			else
			{
				Dump.DumpOf[M] = J;
			}
		}
		FString Extra;
		for (int32 M = 0; M < N; ++M)
		{
			if (Dump.DumpOf[M] == INDEX_NONE)
			{
				const FTransform& T = Dump.RefComp[M];
				Extra += FString::Printf(TEXT("%s%s (kept at its reference: location %s rotation %s scale %s)"), Extra.IsEmpty() ? TEXT("") : TEXT(", "),
					*Ref.GetBoneName(M).ToString(), *T.GetLocation().ToString(), *T.GetRotation().Rotator().ToString(), *T.GetScale3D().ToString());
			}
		}
		Diag.Info(FString::Printf(TEXT("skeltest dump: mesh %d bones, dump %d bones; dump bones not in the mesh: %s; mesh bones not in the dump: %s"),
			N, Dump.NumBones, Missing.IsEmpty() ? TEXT("none") : *Missing, Extra.IsEmpty() ? TEXT("none") : *Extra));
		for (const TCHAR* Name : { TEXT("head"), TEXT("hand_l"), TEXT("hand_r"), TEXT("foot_l"), TEXT("pelvis"), TEXT("root") })
		{
			const int32 M = Ref.FindBoneIndex(FName(Name));
			if (M != INDEX_NONE)
			{
				Diag.Info(FString::Printf(TEXT("skeltest dump: reference pose %s at %s cm (component space), rotation %s"), Name,
					*Dump.RefComp[M].GetLocation().ToString(), *Dump.RefComp[M].GetRotation().Rotator().ToString()));
			}
		}
	}

	// Writes dump frame F into the poseable mesh. Component space: bone b = (position from the core's chain,
	// q_world_b * Rb); the local transform is taken against the mesh's own parent (which may be a bone the
	// dump does not have, kept at its reference pose).
	void ApplyDumpFrame(UPoseableMeshComponent& Pose, const FReferenceSkeleton& Ref, int32 F)
	{
		const int32 N = Ref.GetNum();
		if (!Dump.bLoaded || Pose.BoneSpaceTransforms.Num() != N || Dump.RefComp.Num() != N)
		{
			return;
		}
		F = FMath::Clamp(F, 0, Dump.NumFrames - 1);
		const float* B = Dump.Bones.GetData() + std::size_t(F) * std::size_t(Dump.NumBones) * 7u;
		Dump.CorePos.SetNum(Dump.NumBones);
		Dump.CoreRot.SetNum(Dump.NumBones);
		for (int32 J = 0; J < Dump.NumBones; ++J)
		{
			const float* V = B + J * 7;
			const FVector T(V[0], V[1], V[2]);
			const FQuat Q = FQuat(V[3], V[4], V[5], V[6]).GetNormalized();
			const int32 P = Dump.Parents[J];
			if (P < 0 || P >= J)
			{
				Dump.CorePos[J] = T;
				Dump.CoreRot[J] = Q;
			}
			else
			{
				Dump.CorePos[J] = Dump.CorePos[P] + Dump.CoreRot[P].RotateVector(T);
				Dump.CoreRot[J] = Dump.CoreRot[P] * Q;
			}
		}
		for (int32 M = 0; M < N; ++M)
		{
			const int32 J = Dump.DumpOf[M];
			if (J == INDEX_NONE)
			{
				Dump.Comp[M] = Dump.RefComp[M];
			}
			else
			{
				Dump.Comp[M] = FTransform(Dump.CoreRot[J] * Dump.RefComp[M].GetRotation(), Dump.CorePos[J], Dump.RefComp[M].GetScale3D());
			}
		}
		for (int32 M = 0; M < N; ++M)
		{
			const int32 Parent = Ref.GetParentIndex(M);
			Pose.BoneSpaceTransforms[M] = (Parent == INDEX_NONE) ? Dump.Comp[M] : Dump.Comp[M].GetRelativeTransform(Dump.Comp[Parent]);
		}
		Pose.MarkRefreshTransformDirty();
	}

	void AddRange(const TCHAR* What, int32 First, int32 Last, int32 Step, bool bGame, bool bMirrored)
	{
		for (int32 F = First; F <= Last; F += Step)
		{
			FShot Shot;
			Shot.Frame = F;
			Shot.Name = FString::Printf(TEXT("skel_%s_%03d.png"), What, F);
			Shot.bGameCamera = bGame;
			Shot.bMirror = bMirrored;
			Shots.Add(Shot);
		}
	}

	// The brief's capture list (section 4): close-ups (the figure about 660 px tall) and one game-camera still each.
	void BuildShots(const FString& Burst)
	{
		Shots.Reset();
		if (Burst.Equals(TEXT("flip"), ESearchCase::IgnoreCase))
		{
			AddRange(TEXT("flip"), 0, Dump.NumFrames - 1, 10, false, false);
			return;
		}
		AddRange(TEXT("run"), 180, 220, 5, false, false);
		AddRange(TEXT("jump"), 258, 258, 1, false, false);
		AddRange(TEXT("jump"), 270, 270, 1, false, false);
		AddRange(TEXT("land"), 275, 285, 1, false, false);
		AddRange(TEXT("strike"), 377, 385, 1, false, false);
		AddRange(TEXT("wide_run"), 200, 200, 1, true, false);
		AddRange(TEXT("wide_jump"), 264, 264, 1, true, false);
		AddRange(TEXT("wide_land"), 280, 280, 1, true, false);
		AddRange(TEXT("wide_strike"), 382, 382, 1, true, false);
		AddRange(TEXT("mirror"), 200, 200, 1, false, true);
		AddRange(TEXT("mirror_ref"), 200, 200, 1, false, false);   // the same frame unmirrored, right after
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
		const bool bDumpMode = Mode.Equals(TEXT("dump"), ESearchCase::IgnoreCase);
		if (bDumpMode)
		{
			FString DumpPath;
			if (!FParse::Value(FCommandLine::Get(), TEXT("SunturnSkelDump="), DumpPath) || !LoadDump(DumpPath, Diag))
			{
				Diag.Warn(TEXT("skeltest dump: no motion loaded (-SunturnSkelDump=<full path to the .engine.json>)"));
				return nullptr;
			}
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
		if (bDumpMode)
		{
			// The root motion starts at frame 0's actor position; two metres in front of the probe's path.
			Dump.Scale = Scale;
			Component->SetRelativeLocation(Dump.Offset + Dump.Actor[0]);
			Component->SetRelativeRotation(Dump.ActorRotation.Rotator());
		}
		else
		{
			Component->SetRelativeLocation(FVector(-300.0, 50.0, 0.0));
			Component->SetRelativeRotation(FRotator(0.0, double(Yaw), 0.0));
		}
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
			Ref.GetNum(), *Names, Scale, bDumpMode ? double(Dump.ActorRotation.Rotator().Yaw) : double(Yaw)));

		if (bDumpMode)
		{
			PrepareDump(Ref, Diag);
			// The bag is morning-only: hide its material slots (bag_*) on this component.
			const TArray<FName> Slots = Component->GetMaterialSlotNames();
			for (const FName& Slot : Slots)
			{
				if (Lower(Slot.ToString()).StartsWith(TEXT("bag_")))
				{
					const int32 MaterialIndex = Component->GetMaterialIndex(Slot);
					Component->ShowMaterialSection(MaterialIndex, MaterialIndex, false, 0);
					Diag.Info(FString::Printf(TEXT("skeltest dump: material slot %s (index %d) hidden"), *Slot.ToString(), MaterialIndex));
				}
			}
			FString Burst;
			bBurst = FParse::Value(FCommandLine::Get(), TEXT("SunturnSkelBurst="), Burst);
			if (bBurst)
			{
				BuildShots(Burst);
				Diag.Info(FString::Printf(TEXT("skeltest dump: burst '%s', %d captures, starting %.0f s after BeginPlay"), *Burst,
					Shots.Num(), double(BurstStartSeconds)));
			}
			FString Cam;
			if (FParse::Value(FCommandLine::Get(), TEXT("SunturnSkelCam="), Cam))
			{
				bGameCamera = Cam.Equals(TEXT("game"), ESearchCase::IgnoreCase);
			}
			// -SunturnSkelFill=<cd>: the test fill light (default 150 cd; 0 = none). The scenery's light recipe.
			const float FillCd = ReadFloat(TEXT("SunturnSkelFill="), 150.0f);
			if (FillCd > 0.0f)
			{
				UPointLightComponent* Fill = NewObject<UPointLightComponent>(Host);
				if (Fill != nullptr)
				{
					Fill->SetMobility(EComponentMobility::Movable);
					Fill->SetupAttachment(Parent);
					Fill->SetIntensityUnits(ELightUnits::Candelas);
					Fill->SetUseInverseSquaredFalloff(true);
					Fill->SetIntensity(FillCd);
					Fill->SetAttenuationRadius(2500.0f);
					Fill->SetSourceRadius(40.0f);
					Fill->SetCastShadows(false);
					Fill->SetLightColor(FLinearColor(1.0f, 0.97f, 0.92f));
					Fill->SetRelativeLocation(Dump.Offset + Dump.Actor[0] + FillOffset);
					Fill->RegisterComponent();
					FillLight = Fill;
					Diag.Info(FString::Printf(TEXT("skeltest dump: test fill light %.0f cd, %s cm from the figure (camera side), no shadows"),
						double(FillCd), *FillOffset.ToString()));
				}
			}
		}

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

	void Update(USkinnedMeshComponent* Component, float TimeSeconds, bool bCaptureBusy, FString& OutCaptureName,
		bool& bOutFinished, FSunturnDiagnostics& Diag)
	{
		OutCaptureName.Reset();
		bOutFinished = false;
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
		const FReferenceSkeleton& Ref = Pose->GetSkinnedAsset()->GetRefSkeleton();
		const TArray<FTransform>& RefPose = Ref.GetRefBonePose();
		if (Pose->BoneSpaceTransforms.Num() != RefPose.Num())
		{
			return;
		}

		if (Dump.bLoaded)
		{
			// ---- dump mode: which frame, which camera, mirrored or not ----
			if (bBurst)
			{
				if (ShotIndex >= Shots.Num())
				{
					bOutFinished = true;
				}
				else
				{
					const FShot& Shot = Shots[ShotIndex];
					CurrentFrame = Shot.Frame;
					bGameCamera = Shot.bGameCamera;
					bMirror = Shot.bMirror;
					if (TimeSeconds >= BurstStartSeconds)
					{
						if (!bShotRequested)
						{
							if (++HoldTicks >= HoldTicksBeforeCapture)
							{
								OutCaptureName = Shot.Name;
								bShotRequested = true;
								const int32 F = Shot.Frame;
								Diag.Info(FString::Printf(TEXT("skeltest dump: capture %s (frame %d, t %.3f s, clip %s%s%s%s%s)"), *Shot.Name, F,
									float(F) / Dump.Fps, *Dump.Clip[F], Dump.Frozen[F] ? TEXT(", frozen") : TEXT(""),
									Dump.Events[F].IsEmpty() ? TEXT("") : TEXT(", events "), *Dump.Events[F],
									Shot.bMirror ? TEXT(", component scale X = -1") : TEXT("")));
							}
						}
						else if (!bCaptureBusy)
						{
							++ShotIndex;
							HoldTicks = 0;
							bShotRequested = false;
						}
					}
				}
			}
			else
			{
				// The loop: frame i at t = i / fps, real time, the last held for half a second before it restarts.
				const float Period = float(Dump.NumFrames) / Dump.Fps + 0.5f;
				const float T = FMath::Fmod(TimeSeconds, Period);
				CurrentFrame = FMath::Min(int32(T * Dump.Fps), Dump.NumFrames - 1);
				if (CurrentFrame != LastLoggedFrame && CurrentFrame > 0 && Dump.Clip[CurrentFrame] != Dump.Clip[CurrentFrame - 1])
				{
					Diag.Info(FString::Printf(TEXT("skeltest dump: t %.2f s frame %d clip %s"), float(CurrentFrame) / Dump.Fps, CurrentFrame, *Dump.Clip[CurrentFrame]));
				}
				LastLoggedFrame = CurrentFrame;
			}
			const double Start = FPlatformTime::Seconds();
			ApplyDumpFrame(*Pose, Ref, CurrentFrame);
			const double Cost = FPlatformTime::Seconds() - Start;
			Pose->SetRelativeLocation(Dump.Offset + Dump.Actor[FMath::Clamp(CurrentFrame, 0, Dump.NumFrames - 1)]);
			if (UPointLightComponent* Fill = FillLight.Get())
			{
				Fill->SetRelativeLocation(Pose->GetRelativeLocation() + FillOffset);
			}
			const double S = double(Dump.Scale);
			Pose->SetRelativeScale3D(FVector(bMirror ? -S : S, S, S));
			CostSum += Cost;
			++CostFrames;
			CostSumAll += Cost;
			++CostFramesAll;
			if ((TimeSeconds >= NextCostLog || bOutFinished) && CostFrames > 0)
			{
				Diag.Info(FString::Printf(TEXT("skeltest dump: %d bones written, %.1f us per frame (avg of %d frames; %.1f us over all %d)"),
					Ref.GetNum(), 1.0e6 * CostSum / double(CostFrames), CostFrames, 1.0e6 * CostSumAll / double(FMath::Max(1, CostFramesAll)),
					CostFramesAll));
				CostSum = 0.0;
				CostFrames = 0;
				NextCostLog = TimeSeconds + 2.0f;
			}
			return;
		}

		const double Start = FPlatformTime::Seconds();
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

	bool OverrideCamera(const USkinnedMeshComponent* Component, FSunturnCameraState& InOut)
	{
		if (!Dump.bLoaded || Component == nullptr)
		{
			return false;
		}
		// The figure's place in S (metres, +X right, +Y up, +Z into the screen) from Unreal's 100*(x, -z, y).
		const FVector U = Component->GetRelativeLocation();
		const float X = float(U.X / 100.0);
		const float Y = float(U.Z / 100.0);   // the root motion's height (the jump): the close camera rises with it
		const float Z = float(-U.Y / 100.0);
		if (bGameCamera)
		{
			// The probe's game camera (16 m from the play plane, 2.6 m high), following her along X.
			InOut.Pos = FSunturnVecS(X, 2.6f, -16.0f);
			InOut.Target = FSunturnVecS(X, 1.6f, 0.0f);
			InOut.FovVDeg = 24.7f;
			InOut.FocusDistanceM = 16.0f - Z;
			InOut.ApertureFstop = 2.8f;
			InOut.SensorWidthMm = 300.0f;
		}
		else
		{
			// Close: 6.2 m in front of her, at her middle; the 1.66 m figure fills about 660 of 1080 pixels.
			InOut.Pos = FSunturnVecS(X, 1.05f + Y, Z - 6.2f);
			InOut.Target = FSunturnVecS(X, 0.92f + Y, Z);
			InOut.FovVDeg = 24.7f;
			InOut.FocusDistanceM = 6.2f;
			InOut.ApertureFstop = 8.0f;
			InOut.SensorWidthMm = 36.0f;
		}
		return true;
	}
}
