// SunturnBody.cpp - see SunturnBody.h.
// Drives Lale's skeletal mesh from real imported UAnimSequence clips (blended smoothly in C++ with upper-body strike
// layering, front-facing camera yaw pivot, exact ground feet anchoring, closed-fist finger curl, and 0-frame-lag
// 3D clock & lantern staff lock). Gracefully falls back to procedural FeelLab deltas if clips are not present.
#include "Shell/SunturnBody.h"

#include "CoreMinimal.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "BoneIndices.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/EngineTypes.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ReferenceSkeleton.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/WeakObjectPtrTemplates.h"

#include "Shell/SunturnAssetLibrary.h"
#include "Shell/SunturnDiagnostics.h"
#include "Shell/SunturnFiles.h"
#include "Shell/SunturnFrame.h"
#include "Shell/SunturnSpace.h"

namespace
{
	enum class EAnimId : int32
	{
		Idle = 0,
		Walk,
		Run,
		Sprint,
		Jump,
		DoubleJump,
		Fall,
		Land,
		Strike,
		Mantle,
		Count
	};

	static const TCHAR* GAnimSuffix[int32(EAnimId::Count)] = {
		TEXT("Anim_Lale_Idle"),
		TEXT("Anim_Lale_Walk"),
		TEXT("Anim_Lale_Run"),
		TEXT("Anim_Lale_Sprint"),
		TEXT("Anim_Lale_Jump"),
		TEXT("Anim_Lale_DoubleJump"),
		TEXT("Anim_Lale_Fall"),
		TEXT("Anim_Lale_Land"),
		TEXT("Anim_Lale_Strike"),
		TEXT("Anim_Lale_Mantle"),
	};

	struct FHandBones
	{
		int32 UpperArm = INDEX_NONE;
		int32 Hand = INDEX_NONE;
		int32 LowerArm = INDEX_NONE;
		TArray<int32> UpperArmSubtree;
		TArray<int32> LowerArmSubtree;
		TArray<int32> HandSubtree;
		TArray<int32> FingerSubtree; // all descendants strictly under Hand (reset to RefPose before gripping)
		int32 Fingers[4][3] = {
			{ INDEX_NONE, INDEX_NONE, INDEX_NONE },
			{ INDEX_NONE, INDEX_NONE, INDEX_NONE },
			{ INDEX_NONE, INDEX_NONE, INDEX_NONE },
			{ INDEX_NONE, INDEX_NONE, INDEX_NONE }
		};
		int32 Thumb[3] = { INDEX_NONE, INDEX_NONE, INDEX_NONE };
	};

	void CollectSubtree(const FReferenceSkeleton& Ref, int32 RootIdx, TArray<int32>& Out)
	{
		Out.Reset();
		if (RootIdx == INDEX_NONE)
		{
			return;
		}
		const int32 N = Ref.GetNum();
		for (int32 M = 0; M < N; ++M)
		{
			int32 Cur = M;
			while (Cur != INDEX_NONE)
			{
				if (Cur == RootIdx)
				{
					Out.Add(M);
					break;
				}
				Cur = Ref.GetParentIndex(Cur);
			}
		}
	}

	void RotateBoneSubtreeComp(const TArray<int32>& Subtree, int32 PivotIdx, const FQuat& DeltaQ, TArray<FTransform>& Comp)
	{
		const int32 N = Comp.Num();
		if (PivotIdx == INDEX_NONE || PivotIdx >= N)
		{
			return;
		}
		const FVector Pivot = Comp[PivotIdx].GetLocation();
		for (const int32 B : Subtree)
		{
			if (B < 0 || B >= N)
			{
				continue;
			}
			const FVector Rel = Comp[B].GetLocation() - Pivot;
			Comp[B].SetLocation(Pivot + DeltaQ.RotateVector(Rel));
			Comp[B].SetRotation((DeltaQ * Comp[B].GetRotation()).GetNormalized());
		}
	}

	void InitHandBones(const FReferenceSkeleton& Ref, const TCHAR* Suffix, FHandBones& Out)
	{
		Out = FHandBones();
		Out.UpperArm = Ref.FindBoneIndex(FName(*FString::Printf(TEXT("upperarm_%s"), Suffix)));
		Out.Hand = Ref.FindBoneIndex(FName(*FString::Printf(TEXT("hand_%s"), Suffix)));
		Out.LowerArm = Ref.FindBoneIndex(FName(*FString::Printf(TEXT("lowerarm_%s"), Suffix)));
		CollectSubtree(Ref, Out.UpperArm, Out.UpperArmSubtree);
		CollectSubtree(Ref, Out.LowerArm, Out.LowerArmSubtree);
		CollectSubtree(Ref, Out.Hand, Out.HandSubtree);
		Out.FingerSubtree.Reset();
		for (const int32 B : Out.HandSubtree)
		{
			if (B != Out.Hand)
			{
				Out.FingerSubtree.Add(B);
			}
		}
		static const TCHAR* FingerNames[4] = { TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky") };
		for (int32 F = 0; F < 4; ++F)
		{
			for (int32 S = 0; S < 3; ++S)
			{
				Out.Fingers[F][S] = Ref.FindBoneIndex(FName(*FString::Printf(TEXT("%s_%02d_%s"), FingerNames[F], S + 1, Suffix)));
			}
		}
		for (int32 S = 0; S < 3; ++S)
		{
			Out.Thumb[S] = Ref.FindBoneIndex(FName(*FString::Printf(TEXT("thumb_%02d_%s"), S + 1, Suffix)));
		}
	}

	// Resets the gripping hand's fingers to clean anatomical RefPose, aligns the wrist smoothly to the staff axis,
	// computes the exact hollow palm center (verified by macro render), and curls all 4 fingers + thumb around the shaft.
	bool CurlHandAndFindPalm(const FHandBones& H, bool bIsRight, bool bCurl, const FReferenceSkeleton& Ref,
		const TArray<FTransform>& RefPose, const FVector* TargetStaffZComp, TArray<FTransform>& Comp, FVector& OutPalmComp)
	{
		const int32 N = Comp.Num();
		if (H.Hand == INDEX_NONE || H.Hand >= N)
		{
			return false;
		}
		const int32 Idx1 = H.Fingers[0][0];
		const int32 Mid1 = H.Fingers[1][0];
		const int32 Mid2 = H.Fingers[1][1];
		const int32 Pnk1 = H.Fingers[3][0];
		if (Idx1 == INDEX_NONE || Mid1 == INDEX_NONE || Mid2 == INDEX_NONE || Pnk1 == INDEX_NONE ||
			Idx1 >= N || Mid1 >= N || Mid2 >= N || Pnk1 >= N)
		{
			const FVector Wrist = Comp[H.Hand].GetLocation();
			if (H.LowerArm != INDEX_NONE && H.LowerArm < N)
			{
				OutPalmComp = Wrist + (Wrist - Comp[H.LowerArm].GetLocation()).GetSafeNormal() * 12.0;
			}
			else
			{
				OutPalmComp = Wrist;
			}
			return true;
		}

		// 1. Reset finger & thumb bones strictly under Hand to clean RefPose relative to Comp[H.Hand],
		//    eliminating double-curling or inverted palm normals on animations whose hands are already curled.
		if (bCurl)
		{
			for (const int32 B : H.FingerSubtree)
			{
				if (B < 0 || B >= N)
				{
					continue;
				}
				const int32 Parent = Ref.GetParentIndex(B);
				if (Parent != INDEX_NONE && Parent < N)
				{
					Comp[B] = RefPose[B] * Comp[Parent];
				}
			}

			// 2. Align wrist smoothly so the fist bore (pinky_01 -> index_01) matches TargetStaffZComp (clamped <= 72 deg).
			if (TargetStaffZComp != nullptr && !TargetStaffZComp->IsNearlyZero())
			{
				const FVector CurKnuckle = (Comp[Idx1].GetLocation() - Comp[Pnk1].GetLocation()).GetSafeNormal();
				if (!CurKnuckle.IsNearlyZero())
				{
					FQuat AlignQ = FQuat::FindBetweenNormals(CurKnuckle, *TargetStaffZComp);
					FVector Axis;
					float AngleRad = 0.0f;
					AlignQ.ToAxisAndAngle(Axis, AngleRad);
					const float MaxWristRad = FMath::DegreesToRadians(72.0f);
					if (AngleRad > MaxWristRad)
					{
						AlignQ = FQuat(Axis, double(MaxWristRad));
					}
					if (AngleRad > 1e-3f)
					{
						RotateBoneSubtreeComp(H.HandSubtree, H.Hand, AlignQ, Comp);
					}
				}
			}
		}

		const FVector PIdx1 = Comp[Idx1].GetLocation();
		const FVector PMid1 = Comp[Mid1].GetLocation();
		const FVector PMid2 = Comp[Mid2].GetLocation();
		const FVector PPnk1 = Comp[Pnk1].GetLocation();
		const FVector FingerDir = (PMid2 - PMid1).GetSafeNormal();
		const FVector KnuckleAxis = (PIdx1 - PPnk1).GetSafeNormal();
		FVector PalmIn = FVector::CrossProduct(FingerDir, KnuckleAxis).GetSafeNormal();
		if (!bIsRight)
		{
			PalmIn = -PalmIn;
		}
		// Guaranteed inward curl axis: Cross(CurlAxis, FingerDir) == +PalmIn for both hands in every pose.
		const FVector CurlAxis = FVector::CrossProduct(FingerDir, PalmIn).GetSafeNormal();
		// Macro-verified exact shaft centerline hugged inside the curled fist (1.3 cm past knuckles, 2.3 cm into palm hollow).
		const FVector MidKnuckle = 0.5 * (PIdx1 + PPnk1);
		OutPalmComp = MidKnuckle + FingerDir * 1.65 + PalmIn * 2.35;

		if (bCurl && !CurlAxis.IsNearlyZero())
		{
			static const double BaseAngles[4] = { 62.0, 68.0, 72.0, 76.0 };
			for (int32 F = 0; F < 4; ++F)
			{
				const int32 B0 = H.Fingers[F][0];
				const int32 B1 = H.Fingers[F][1];
				const int32 B2 = H.Fingers[F][2];
				if (B0 == INDEX_NONE || B1 == INDEX_NONE || B0 >= N || B1 >= N)
				{
					continue;
				}
				const FVector P0 = Comp[B0].GetLocation();
				const FVector Off01 = Comp[B1].GetLocation() - P0;
				const FVector Off12 = (B2 != INDEX_NONE && B2 < N) ? (Comp[B2].GetLocation() - Comp[B1].GetLocation()) : FVector::ZeroVector;
				const FQuat Q1(CurlAxis, FMath::DegreesToRadians(BaseAngles[F]));
				const FQuat Q2 = FQuat(CurlAxis, FMath::DegreesToRadians(80.0)) * Q1;
				const FQuat Q3 = FQuat(CurlAxis, FMath::DegreesToRadians(54.0)) * Q2;
				Comp[B0].SetRotation(Q1 * Comp[B0].GetRotation());
				Comp[B1].SetLocation(P0 + Q1.RotateVector(Off01));
				Comp[B1].SetRotation(Q2 * Comp[B1].GetRotation());
				if (B2 != INDEX_NONE && B2 < N)
				{
					Comp[B2].SetLocation(Comp[B1].GetLocation() + Q2.RotateVector(Off12));
					Comp[B2].SetRotation(Q3 * Comp[B2].GetRotation());
				}
			}
			// Wrap thumb firmly across the front of the wooden shaft for an unmistakable closed fist grip.
			const int32 T0 = H.Thumb[0];
			const int32 T1 = H.Thumb[1];
			const int32 T2 = H.Thumb[2];
			if (T0 != INDEX_NONE && T1 != INDEX_NONE && T0 < N && T1 < N)
			{
				const FVector PT0 = Comp[T0].GetLocation();
				const FVector PT1 = Comp[T1].GetLocation();
				const FVector TOff01 = PT1 - PT0;
				const FVector TOff12 = (T2 != INDEX_NONE && T2 < N) ? (Comp[T2].GetLocation() - PT1) : FVector::ZeroVector;
				const FVector TDir = TOff01.GetSafeNormal();
				const FVector ToPalm = (OutPalmComp - PT0).GetSafeNormal();
				const FVector TAxis = FVector::CrossProduct(TDir, ToPalm).GetSafeNormal();
				if (!TAxis.IsNearlyZero())
				{
					const FQuat TQ1(TAxis, FMath::DegreesToRadians(34.0));
					const FQuat TQ2 = FQuat(TAxis, FMath::DegreesToRadians(44.0)) * TQ1;
					const FQuat TQ3 = FQuat(TAxis, FMath::DegreesToRadians(32.0)) * TQ2;
					Comp[T0].SetRotation(TQ1 * Comp[T0].GetRotation());
					Comp[T1].SetLocation(PT0 + TQ1.RotateVector(TOff01));
					Comp[T1].SetRotation(TQ2 * Comp[T1].GetRotation());
					if (T2 != INDEX_NONE && T2 < N)
					{
						Comp[T2].SetLocation(Comp[T1].GetLocation() + TQ2.RotateVector(TOff12));
						Comp[T2].SetRotation(TQ3 * Comp[T2].GetRotation());
					}
				}
			}
		}
		return true;
	}

	FTransform BlendTransformFast(const FTransform& A, const FTransform& B, float Alpha)
	{
		const double T = double(FMath::Clamp(Alpha, 0.0f, 1.0f));
		if (T <= 1e-4)
		{
			return A;
		}
		if (T >= 1.0 - 1e-4)
		{
			return B;
		}
		const FQuat QA = A.GetRotation();
		const FQuat QB = B.GetRotation();
		const FQuat Q = FQuat::FastLerp(QA, QB, T).GetNormalized();
		const FVector Loc = FMath::Lerp(A.GetLocation(), B.GetLocation(), T);
		const FVector Scl = FMath::Lerp(A.GetScale3D(), B.GetScale3D(), T);
		return FTransform(Q, Loc, Scl);
	}

	struct FAnimPlayer
	{
		TWeakObjectPtr<UAnimSequence> Clips[int32(EAnimId::Count)];
		bool bHasClips = false;

		EAnimId CurClip = EAnimId::Idle;
		float CurTime = 0.0f;
		float BlendAlpha = 1.0f;
		float BlendDuration = 0.14f;

		// Full-body or upper-body strike playback
		bool bStrikeActive = false;
		bool bStrikeUpperOnly = false;
		float StrikeTime = 0.0f;
		float StrikeWeight = 0.0f;

		// Edge trackers for crisp one-shot reactions
		bool bWasGrounded = true;
		bool bWasStriking = false;
		int32 PrevDoubleJumpSteps = 0;
		float AirElapsed = 0.0f;
		float LandTimer = 0.0f;
		bool bLandHard = false;
		float DoubleJumpTimer = 0.0f;

		// Smooth camera-facing front yaw (+22 deg right idle -> +8 right run <-> +172 left run -> +158 left idle)
		float CurrentYawDeg = 22.0f;
		bool bYawInitialized = false;

		// Smooth staff carry/swing axis & additive right-arm carry weight
		FVector SmoothedStaffZ = FVector::ZAxisVector;
		bool bStaffZInitialized = false;
		float CarryArmWeight = 1.0f;

		// Scratch local poses (mesh bone count)
		TArray<FTransform> CurLocal;
		TArray<FTransform> BlendFromLocal;
		TArray<FTransform> SampleLocal;
		TArray<FTransform> StrikeLocal;

		void ResetState()
		{
			CurClip = EAnimId::Idle;
			CurTime = 0.0f;
			BlendAlpha = 1.0f;
			BlendDuration = 0.14f;
			bStrikeActive = false;
			bStrikeUpperOnly = false;
			StrikeTime = 0.0f;
			StrikeWeight = 0.0f;
			bWasGrounded = true;
			bWasStriking = false;
			PrevDoubleJumpSteps = 0;
			AirElapsed = 0.0f;
			LandTimer = 0.0f;
			bLandHard = false;
			DoubleJumpTimer = 0.0f;
			CurrentYawDeg = 22.0f;
			bYawInitialized = false;
			SmoothedStaffZ = FVector::ZAxisVector;
			bStaffZInitialized = false;
			CarryArmWeight = 1.0f;
		}
	};

	// The mapping of the frame's bones onto the mesh, made once per name list (SunturnSkelTest's FDump).
	struct FBodyMap
	{
		bool bReady = false;
		uint32 Revision = 0xFFFFFFFFu;
		int32 NumBones = 0;             // the mesh's
		TArray<int32> FrameOf;          // mesh bone -> frame bone (INDEX_NONE: follows its parent at its reference)
		TArray<int32> SkelBoneOf;       // mesh bone -> USkeleton bone index for UAnimSequence sampling
		TArray<uint8> bUpperBody;       // 1 for spine_01 and all its descendants (upper-body strike layering)
		TArray<FTransform> RefComp;     // mesh bone -> component-space reference transform
		TArray<FTransform> Comp;        // scratch: mesh bone -> component-space transform this frame
		int32 RootBone = INDEX_NONE;    // "root"
		int32 Pelvis = INDEX_NONE;      // "pelvis"
		FHandBones RightHand;
		FHandBones LeftHand;
		FQuat Yaw = FQuat::Identity;    // -SunturnBodyYaw (G) and its inverse
		FQuat YawInverse = FQuat::Identity;
		float BaseYawDeg = 0.0f;
		bool bRestOnly = false;         // -SunturnBodyRest: every bone at its reference (the PC brief's rest still)
		bool bForceProcedural = false;  // -SunturnBodyProcedural: disable clip playback for A/B debug
		bool bVisible = false;
		bool bStaffVisible = false;
		int32 UnsizedFrames = 0;        // frames whose BoneSpaceTransforms did not match the mesh's bones
		FAnimPlayer Anim;
	};
	FBodyMap BodyMap;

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

	void PrepareMap(const USkinnedAsset* SkinnedAsset, const FSunturnBodyState& Body, FSunturnDiagnostics& Diag)
	{
		const FReferenceSkeleton& Ref = SkinnedAsset->GetRefSkeleton();
		const TArray<FTransform>& RefPose = Ref.GetRefBonePose();
		const int32 N = Ref.GetNum();
		BodyMap.NumBones = N;
		BodyMap.RefComp.SetNum(N);
		for (int32 Index = 0; Index < N; ++Index)
		{
			const int32 Parent = Ref.GetParentIndex(Index);
			BodyMap.RefComp[Index] = (Parent == INDEX_NONE) ? RefPose[Index] : RefPose[Index] * BodyMap.RefComp[Parent];
		}
		BodyMap.Comp = BodyMap.RefComp;
		BodyMap.FrameOf.Init(INDEX_NONE, N);
		BodyMap.SkelBoneOf.Init(INDEX_NONE, N);
		BodyMap.bUpperBody.Init(0, N);

		if (const USkeleton* Skel = SkinnedAsset->GetSkeleton())
		{
			const FReferenceSkeleton& SkelRef = Skel->GetReferenceSkeleton();
			for (int32 M = 0; M < N; ++M)
			{
				BodyMap.SkelBoneOf[M] = SkelRef.FindBoneIndex(Ref.GetBoneName(M));
			}
		}

		const int32 Spine01 = Ref.FindBoneIndex(FName(TEXT("spine_01")));
		for (int32 M = 0; M < N; ++M)
		{
			int32 Cur = M;
			while (Cur != INDEX_NONE)
			{
				if (Cur == Spine01)
				{
					BodyMap.bUpperBody[M] = 1;
					break;
				}
				Cur = Ref.GetParentIndex(Cur);
			}
		}

		BodyMap.Anim.CurLocal = RefPose;
		BodyMap.Anim.BlendFromLocal = RefPose;
		BodyMap.Anim.SampleLocal = RefPose;
		BodyMap.Anim.StrikeLocal = RefPose;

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
				BodyMap.FrameOf[M] = J;
				++Found;
			}
		}
		BodyMap.RootBone = Ref.FindBoneIndex(FName(TEXT("root")));
		BodyMap.Pelvis = Ref.FindBoneIndex(FName(TEXT("pelvis")));
		InitHandBones(Ref, TEXT("r"), BodyMap.RightHand);
		InitHandBones(Ref, TEXT("l"), BodyMap.LeftHand);
		BodyMap.Revision = Body.NamesRevision;
		BodyMap.bReady = BodyMap.Pelvis != INDEX_NONE && (Found > 0 || BodyMap.Anim.bHasClips);
		Diag.Info(FString::Printf(TEXT("body: mesh %d bones, lab %d (%d found), anim clips %s"),
			N, Body.BoneNames.Num(), Found, BodyMap.Anim.bHasClips ? TEXT("ACTIVE") : TEXT("procedural fallback")));
		if (!BodyMap.bReady)
		{
			Diag.Warn(TEXT("body: the mesh has no pelvis bone or none of the lab's bones: not posed"));
		}
	}

	bool SampleClipLocal(const UAnimSequence* Seq, float TimeSec, bool bLoop, const TArray<FTransform>& RefPose, TArray<FTransform>& OutLocal)
	{
		if (Seq == nullptr)
		{
			return false;
		}
		const int32 N = RefPose.Num();
		if (OutLocal.Num() != N)
		{
			OutLocal = RefPose;
		}
		const double Len = FMath::Max(1e-3, double(Seq->GetPlayLength()));
		double SampleT = double(TimeSec);
		if (bLoop)
		{
			SampleT = FMath::Fmod(SampleT, Len);
			if (SampleT < 0.0)
			{
				SampleT += Len;
			}
		}
		else
		{
			SampleT = FMath::Clamp(SampleT, 0.0, Len);
		}
		FAnimExtractContext Ctx(SampleT, false);
		Ctx.bLooping = bLoop;

		for (int32 M = 0; M < N; ++M)
		{
			if (M == 0 || M == BodyMap.RootBone || BodyMap.SkelBoneOf[M] == INDEX_NONE)
			{
				OutLocal[M] = RefPose[M];
				continue;
			}
			FTransform Atom = RefPose[M];
			Seq->GetBoneTransform(Atom, FSkeletonPoseBoneIndex(BodyMap.SkelBoneOf[M]), Ctx, false);
			Atom.NormalizeRotation();
			OutLocal[M] = Atom;
		}
		return true;
	}

	bool IsLoopingClip(EAnimId Id)
	{
		switch (Id)
		{
		case EAnimId::Idle:
		case EAnimId::Walk:
		case EAnimId::Run:
		case EAnimId::Sprint:
		case EAnimId::Fall:
			return true;
		default:
			return false;
		}
	}

	float ClipCrossfadeSeconds(EAnimId From, EAnimId To)
	{
		if (To == EAnimId::Jump || To == EAnimId::DoubleJump || To == EAnimId::Strike)
		{
			return 0.06f;
		}
		if (To == EAnimId::Land || To == EAnimId::Mantle)
		{
			return 0.08f;
		}
		if (To == EAnimId::Fall)
		{
			return (From == EAnimId::Jump || From == EAnimId::DoubleJump) ? 0.14f : 0.10f;
		}
		if (To == EAnimId::Idle)
		{
			return 0.18f;
		}
		return 0.12f;
	}

	void SwitchClip(FAnimPlayer& AP, EAnimId NewClip, float StartTime = 0.0f)
	{
		if (AP.CurClip == NewClip)
		{
			return;
		}
		AP.BlendDuration = ClipCrossfadeSeconds(AP.CurClip, NewClip);
		AP.BlendFromLocal = AP.CurLocal;
		AP.BlendAlpha = 0.0f;
		AP.CurClip = NewClip;
		AP.CurTime = StartTime;
	}

	// Evaluates our 10-clip blended animation state machine and populates BodyMap.Comp in component space.
	void EvaluateAnimatedPose(const FReferenceSkeleton& Ref, const TArray<FTransform>& RefPose, const FSunturnBodyState& Body)
	{
		FAnimPlayer& AP = BodyMap.Anim;
		const float Dt = FMath::Clamp(Body.DeltaSeconds, 0.0f, 0.05f);
		const int32 N = Ref.GetNum();

		// 1. Track edges & one-shot timers
		const bool bDoubleJumpTriggered = (Body.DoubleJumpSteps > AP.PrevDoubleJumpSteps) && (Body.DoubleJumpSteps > 10);
		AP.PrevDoubleJumpSteps = Body.DoubleJumpSteps;
		if (bDoubleJumpTriggered)
		{
			AP.DoubleJumpTimer = 0.42f;
		}
		else if (AP.DoubleJumpTimer > 0.0f)
		{
			AP.DoubleJumpTimer = FMath::Max(0.0f, AP.DoubleJumpTimer - Dt);
		}

		if (!Body.bGrounded && !Body.bMantling)
		{
			AP.AirElapsed += Dt;
		}
		else
		{
			if (!AP.bWasGrounded && Body.bGrounded)
			{
				// Trigger landing recovery only on real falls/jumps (never tiny terrain hops)
				if (AP.AirElapsed > 0.22f || Body.bLandingRecovery || Body.bHardLanding || Body.bRolling)
				{
					AP.bLandHard = Body.bHardLanding || Body.bRolling || (AP.AirElapsed > 0.65f);
					AP.LandTimer = AP.bLandHard ? 0.60f : 0.34f;
				}
			}
			AP.AirElapsed = 0.0f;
		}
		AP.bWasGrounded = Body.bGrounded;

		// Cancel landing recovery immediately when the player runs, jumps, or strikes so controls feel razor-sharp!
		if (AP.LandTimer > 0.0f)
		{
			if (!Body.bGrounded || Body.SpeedX > 1.2f || Body.bStriking)
			{
				AP.LandTimer = 0.0f;
			}
			else
			{
				AP.LandTimer = FMath::Max(0.0f, AP.LandTimer - Dt);
			}
		}

		// Strike trigger (full-body when standing still, upper-body overlay when running or airborne!)
		const bool bStrikeRising = Body.bStriking && !AP.bWasStriking;
		AP.bWasStriking = Body.bStriking;
		if (bStrikeRising && AP.Clips[int32(EAnimId::Strike)].IsValid())
		{
			AP.bStrikeActive = true;
			AP.bStrikeUpperOnly = (!Body.bGrounded || Body.SpeedX > 0.9f);
			AP.StrikeTime = 0.06f; // skip tiny initial static frame for instant slash response
			if (!AP.bStrikeUpperOnly)
			{
				SwitchClip(AP, EAnimId::Strike, 0.06f);
			}
		}
		if (AP.bStrikeActive)
		{
			const UAnimSequence* StrikeSeq = AP.Clips[int32(EAnimId::Strike)].Get();
			const float StrikeLen = (StrikeSeq != nullptr) ? StrikeSeq->GetPlayLength() : 1.0f;
			AP.StrikeTime += Dt * 2.15f; // crisp ~0.45 s heroic slash arc
			if (AP.StrikeTime >= StrikeLen - 0.04f)
			{
				AP.bStrikeActive = false;
			}
		}
		// Smooth overlay weight for upper-body run-and-slash / air-slash
		const float TargetStrikeWeight = (AP.bStrikeActive && AP.bStrikeUpperOnly) ? 1.0f : 0.0f;
		const float WeightRate = (TargetStrikeWeight > AP.StrikeWeight) ? 18.0f : 9.0f;
		AP.StrikeWeight = FMath::FInterpConstantTo(AP.StrikeWeight, TargetStrikeWeight, Dt, WeightRate);

		// 2. Choose primary base clip & playback rate
		EAnimId DesiredClip = EAnimId::Idle;
		float PlayRate = 1.0f;

		if (Body.bMantling && AP.Clips[int32(EAnimId::Mantle)].IsValid())
		{
			DesiredClip = EAnimId::Mantle;
			PlayRate = 2.0f;
		}
		else if (AP.bStrikeActive && !AP.bStrikeUpperOnly && AP.Clips[int32(EAnimId::Strike)].IsValid())
		{
			DesiredClip = EAnimId::Strike;
			PlayRate = 2.15f;
		}
		else if (!Body.bGrounded || Body.bVoidFalling)
		{
			if (AP.DoubleJumpTimer > 0.0f && AP.Clips[int32(EAnimId::DoubleJump)].IsValid())
			{
				DesiredClip = EAnimId::DoubleJump;
				PlayRate = 1.25f;
			}
			else if (Body.VelY > 1.6f && AP.Clips[int32(EAnimId::Jump)].IsValid())
			{
				DesiredClip = EAnimId::Jump;
				PlayRate = 1.0f;
			}
			else
			{
				DesiredClip = EAnimId::Fall;
				PlayRate = 1.0f;
			}
		}
		else if (AP.LandTimer > 0.0f && AP.Clips[int32(EAnimId::Land)].IsValid())
		{
			DesiredClip = EAnimId::Land;
			PlayRate = AP.bLandHard ? 1.35f : 1.85f;
		}
		else
		{
			const float Spd = Body.SpeedX;
			if (Spd < 0.25f)
			{
				DesiredClip = EAnimId::Idle;
				PlayRate = 1.0f;
			}
			else if (Spd < 3.4f)
			{
				DesiredClip = EAnimId::Walk;
				PlayRate = FMath::Clamp(Spd / 2.2f, 0.65f, 1.45f);
			}
			else if (Spd < 5.5f)
			{
				DesiredClip = EAnimId::Run;
				PlayRate = FMath::Clamp(Spd / 4.6f, 0.85f, 1.35f);
			}
			else
			{
				DesiredClip = AP.Clips[int32(EAnimId::Sprint)].IsValid() ? EAnimId::Sprint : EAnimId::Run;
				PlayRate = FMath::Clamp(Spd / 5.8f, 0.92f, 1.28f);
			}
		}

		// Force restart Jump if player re-jumps right after DoubleJump or rapid hops
		if (bDoubleJumpTriggered && DesiredClip == EAnimId::DoubleJump)
		{
			AP.BlendDuration = 0.05f;
			AP.BlendFromLocal = AP.CurLocal;
			AP.BlendAlpha = 0.0f;
			AP.CurClip = EAnimId::DoubleJump;
			AP.CurTime = 0.0f;
		}
		else
		{
			SwitchClip(AP, DesiredClip, 0.0f);
		}

		// Advance clock & blend
		AP.CurTime += Dt * PlayRate;
		if (AP.BlendAlpha < 1.0f)
		{
			AP.BlendAlpha = FMath::Min(1.0f, AP.BlendAlpha + Dt / FMath::Max(0.01f, AP.BlendDuration));
		}

		// 3. Sample active clip and crossfade from previous pose
		const UAnimSequence* ActiveSeq = AP.Clips[int32(AP.CurClip)].Get();
		if (ActiveSeq == nullptr)
		{
			ActiveSeq = AP.Clips[int32(EAnimId::Idle)].Get();
		}
		if (!SampleClipLocal(ActiveSeq, AP.CurTime, IsLoopingClip(AP.CurClip), RefPose, AP.SampleLocal))
		{
			AP.SampleLocal = RefPose;
		}

		if (AP.BlendAlpha < 1.0f && AP.BlendFromLocal.Num() == N)
		{
			// Smoothstep crossfade curve
			const float T = AP.BlendAlpha * AP.BlendAlpha * (3.0f - 2.0f * AP.BlendAlpha);
			for (int32 M = 0; M < N; ++M)
			{
				AP.CurLocal[M] = BlendTransformFast(AP.BlendFromLocal[M], AP.SampleLocal[M], T);
			}
		}
		else
		{
			AP.CurLocal = AP.SampleLocal;
		}

		// 4. Optional upper-body strike layer while running or airborne!
		if (AP.StrikeWeight > 0.01f)
		{
			if (const UAnimSequence* StrikeSeq = AP.Clips[int32(EAnimId::Strike)].Get())
			{
				if (SampleClipLocal(StrikeSeq, AP.StrikeTime, false, RefPose, AP.StrikeLocal))
				{
					const float W = AP.StrikeWeight * AP.StrikeWeight * (3.0f - 2.0f * AP.StrikeWeight);
					for (int32 M = 0; M < N; ++M)
					{
						if (BodyMap.bUpperBody[M] != 0)
						{
							AP.CurLocal[M] = BlendTransformFast(AP.CurLocal[M], AP.StrikeLocal[M], W);
						}
					}
				}
			}
		}

		// 5. Compose local transforms into component space (parent first)
		for (int32 M = 0; M < N; ++M)
		{
			const int32 Parent = Ref.GetParentIndex(M);
			BodyMap.Comp[M] = (Parent == INDEX_NONE) ? AP.CurLocal[M] : AP.CurLocal[M] * BodyMap.Comp[Parent];
		}

		// 5b. Natural lamp-lighter right-arm carry pose: lifts forearm cleanly forward of her torso so the 3D clock &
		// lantern staff stands proudly clear in front of her (never across her face!) while preserving raw mocap during Strike/Mantle.
		if (Body.bStaffShown)
		{
			float TargetCarry = 0.0f;
			if (!AP.bStrikeActive && !Body.bPlantOrVault && AP.CurClip != EAnimId::Mantle)
			{
				if (AP.CurClip == EAnimId::Idle)
				{
					TargetCarry = 1.0f;
				}
				else if (AP.CurClip == EAnimId::Walk)
				{
					TargetCarry = 0.65f;
				}
				else if (AP.CurClip == EAnimId::Land)
				{
					TargetCarry = 0.50f;
				}
				else
				{
					TargetCarry = 0.25f; // Run / Sprint / Jump / DoubleJump / Fall: let arm pump freely with gentle carry support
				}
			}
			AP.CarryArmWeight = FMath::FInterpTo(AP.CarryArmWeight, TargetCarry, Dt, 10.0f);
			if (AP.CarryArmWeight > 0.01f)
			{
				const double W = double(AP.CarryArmWeight);
				// Component space: +X forward, +Y right, +Z up. Axis (0,-1,0) swings hanging arm forward; (1,0,0) swings slightly outward.
				const FQuat QUpper = FQuat(FVector(0.0, -1.0, 0.0), FMath::DegreesToRadians(26.0 * W)) *
					FQuat(FVector(1.0, 0.0, 0.0), FMath::DegreesToRadians(10.0 * W));
				const FQuat QLower = FQuat(FVector(0.0, -1.0, 0.0), FMath::DegreesToRadians(52.0 * W));
				RotateBoneSubtreeComp(BodyMap.RightHand.UpperArmSubtree, BodyMap.RightHand.UpperArm, QUpper, BodyMap.Comp);
				RotateBoneSubtreeComp(BodyMap.RightHand.LowerArmSubtree, BodyMap.RightHand.LowerArm, QLower, BodyMap.Comp);
			}
		}

		// 6. Smooth camera-facing front yaw pivot (ALWAYS turns across +90 deg facing camera!)
		const bool bIsIdleLike = (AP.CurClip == EAnimId::Idle) && !AP.bStrikeActive;
		const float TargetYaw = (Body.Facing >= 0) ? (bIsIdleLike ? 22.0f : 8.0f) : (bIsIdleLike ? 158.0f : 172.0f);
		if (!AP.bYawInitialized)
		{
			AP.CurrentYawDeg = TargetYaw;
			AP.bYawInitialized = true;
		}
		else
		{
			AP.CurrentYawDeg = FMath::FInterpTo(AP.CurrentYawDeg, TargetYaw, Dt, 15.0f);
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
		BodyMap = FBodyMap();
		BodyMap.BaseYawDeg = YawDeg;
		BodyMap.Yaw = FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(YawDeg));
		BodyMap.YawInverse = FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(-YawDeg));
		BodyMap.bRestOnly = FParse::Param(FCommandLine::Get(), TEXT("SunturnBodyRest"));
		BodyMap.bForceProcedural = FParse::Param(FCommandLine::Get(), TEXT("SunturnBodyProcedural"));
		Component->SetRelativeRotation(FRotator(0.0, double(YawDeg), 0.0));
		Component->RegisterComponent();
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
			*Names, double(YawDeg), BodyMap.bRestOnly ? TEXT(", -SunturnBodyRest") : TEXT("")));
		return Component;
	}

	void LoadAnims(USunturnAssetLibrary* Library, const FString& AssetId, FSunturnDiagnostics& Diag)
	{
		BodyMap.Anim.ResetState();
		BodyMap.Anim.bHasClips = false;
		if (Library == nullptr || AssetId.IsEmpty() || BodyMap.bForceProcedural)
		{
			return;
		}
		int32 Loaded = 0;
		for (int32 I = 0; I < int32(EAnimId::Count); ++I)
		{
			const FString Path = FString::Printf(TEXT("/Game/Sunturn/Gen/Body/%s/Anims/%s.%s"), *AssetId, GAnimSuffix[I], GAnimSuffix[I]);
			UAnimSequence* Seq = Library->ResolveAnimSequence(Path);
			BodyMap.Anim.Clips[I] = Seq;
			if (Seq != nullptr)
			{
				++Loaded;
			}
		}
		BodyMap.Anim.bHasClips = (Loaded > 0 && BodyMap.Anim.Clips[int32(EAnimId::Idle)].IsValid());
		Diag.Info(FString::Printf(TEXT("body anims: %d/%d UAnimSequence clips loaded for %s (%s)"),
			Loaded, int32(EAnimId::Count), *AssetId, BodyMap.Anim.bHasClips ? TEXT("real animation active") : TEXT("procedural fallback")));
	}

	UStaticMeshComponent* SpawnStaff(AActor* Host, USceneComponent* Parent, UStaticMesh* Mesh, const FString& AssetId, FSunturnDiagnostics& Diag)
	{
		if (Host == nullptr || Parent == nullptr || Mesh == nullptr)
		{
			Diag.Warn(FString::Printf(TEXT("body staff: %s not spawned (no mesh)"), *AssetId));
			return nullptr;
		}
		UStaticMeshComponent* Staff = NewObject<UStaticMeshComponent>(Host);
		if (Staff == nullptr)
		{
			return nullptr;
		}
		Staff->SetMobility(EComponentMobility::Movable);
		Staff->SetupAttachment(Parent);
		Staff->SetStaticMesh(Mesh);
		Staff->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Staff->SetCastShadow(true);
		Staff->SetVisibility(false);
		Staff->RegisterComponent();
		Diag.Info(FString::Printf(TEXT("body staff: %s attached to hand bone (%s)"), *AssetId, *Mesh->GetPathName()));
		return Staff;
	}

	bool Apply(UPoseableMeshComponent* Component, UStaticMeshComponent* StaffComponent, const FSunturnBodyState& Body,
		FSunturnDiagnostics& Diag, FSunturnVecS* OutStaffTipS)
	{
		if (!Body.bShown)
		{
			if (Component != nullptr && BodyMap.bVisible)
			{
				Component->SetVisibility(false);
				BodyMap.bVisible = false;
			}
			if (StaffComponent != nullptr && BodyMap.bStaffVisible)
			{
				StaffComponent->SetVisibility(false);
				BodyMap.bStaffVisible = false;
			}
			return true;
		}
		if (Component == nullptr || Component->GetSkinnedAsset() == nullptr)
		{
			return false;
		}
		const USkinnedAsset* Skinned = Component->GetSkinnedAsset();
		const FReferenceSkeleton& Ref = Skinned->GetRefSkeleton();
		const TArray<FTransform>& RefPose = Ref.GetRefBonePose();
		if (BodyMap.Revision != Body.NamesRevision || BodyMap.NumBones != Ref.GetNum())
		{
			PrepareMap(Skinned, Body, Diag);
		}
		const int32 N = Ref.GetNum();
		if (!BodyMap.bReady)
		{
			return false;
		}
		if (Component->BoneSpaceTransforms.Num() != N || BodyMap.RefComp.Num() != N)
		{
			++BodyMap.UnsizedFrames;
			if (BodyMap.UnsizedFrames == 60)
			{
				Diag.Warn(FString::Printf(TEXT("body: the mesh's bone transforms are %d, its bones %d, for 60 frames: not posed"),
					Component->BoneSpaceTransforms.Num(), N));
			}
			return BodyMap.UnsizedFrames < 60;
		}
		BodyMap.UnsizedFrames = 0;
		const double Start = FPlatformTime::Seconds();

		const bool bUseRealAnims = BodyMap.Anim.bHasClips && !BodyMap.bRestOnly && !BodyMap.bForceProcedural;
		FQuat ActiveYaw = BodyMap.Yaw;

		if (bUseRealAnims)
		{
			EvaluateAnimatedPose(Ref, RefPose, Body);
			const float TotalYawDeg = BodyMap.BaseYawDeg + BodyMap.Anim.CurrentYawDeg;
			ActiveYaw = FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(TotalYawDeg));
			Component->SetRelativeRotation(FRotator(0.0, double(TotalYawDeg), 0.0));
		}
		else
		{
			// Legacy / procedural fallback (also used for -SunturnBodyRest)
			for (int32 M = 0; M < N; ++M)
			{
				const int32 Parent = Ref.GetParentIndex(M);
				const FTransform Carried = (Parent == INDEX_NONE) ? RefPose[M] : RefPose[M] * BodyMap.Comp[Parent];
				const int32 J = BodyMap.FrameOf[M];
				if (J == INDEX_NONE || J >= Body.Deltas.Num() || BodyMap.bRestOnly)
				{
					BodyMap.Comp[M] = Carried;
				}
				else
				{
					const FQuat Q = BodyMap.YawInverse * SunturnSpace::Rotation(Body.Deltas[J]) * BodyMap.Yaw;
					BodyMap.Comp[M] = FTransform(Q * BodyMap.RefComp[M].GetRotation(), Carried.GetLocation(), BodyMap.RefComp[M].GetScale3D());
				}
			}
		}

		// Compute THIS frame's exact StaffZ BEFORE curling & wrist-aligning so the fist aligns to StaffZ with 0-frame lag!
		FVector DesiredZ = SunturnSpace::Direction(Body.StaffDir).GetSafeNormal();
		if (DesiredZ.IsNearlyZero())
		{
			DesiredZ = FVector::ZAxisVector;
		}
		FVector StaffZ = DesiredZ;
		if (bUseRealAnims && Body.bStaffShown)
		{
			const double FaceSign = (Body.Facing >= 0) ? 1.0 : -1.0;
			FVector TargetZ = DesiredZ;
			float InterpRate = 14.0f;
			if (Body.bPlantOrVault)
			{
				TargetZ = DesiredZ;
				InterpRate = 28.0f;
			}
			else if (BodyMap.Anim.bStrikeActive)
			{
				FVector ForearmWorld = DesiredZ;
				if (BodyMap.RightHand.Hand != INDEX_NONE && BodyMap.RightHand.LowerArm != INDEX_NONE)
				{
					const FVector ForearmComp = (BodyMap.Comp[BodyMap.RightHand.Hand].GetLocation() -
						BodyMap.Comp[BodyMap.RightHand.LowerArm].GetLocation()).GetSafeNormal();
					if (!ForearmComp.IsNearlyZero())
					{
						ForearmWorld = ActiveYaw.RotateVector(ForearmComp).GetSafeNormal();
					}
				}
				TargetZ = (ForearmWorld * 0.72 + FVector(FaceSign * 0.25, 0.08, 0.35)).GetSafeNormal();
				InterpRate = 30.0f;
			}
			else
			{
				switch (BodyMap.Anim.CurClip)
				{
				case EAnimId::Idle:
					TargetZ = FVector(FaceSign * 0.20, 0.04, 0.979).GetSafeNormal();
					break;
				case EAnimId::Walk:
					TargetZ = FVector(FaceSign * 0.24, 0.08, 0.967).GetSafeNormal();
					break;
				case EAnimId::Run:
				case EAnimId::Sprint:
					TargetZ = FVector(-FaceSign * 0.26, 0.10, 0.960).GetSafeNormal();
					break;
				case EAnimId::Jump:
				case EAnimId::DoubleJump:
				case EAnimId::Fall:
					TargetZ = FVector(-FaceSign * 0.18, 0.10, 0.978).GetSafeNormal();
					break;
				case EAnimId::Land:
				case EAnimId::Mantle:
					TargetZ = FVector(FaceSign * 0.28, 0.12, 0.952).GetSafeNormal();
					break;
				default:
					TargetZ = FVector(FaceSign * 0.16, 0.06, 0.985).GetSafeNormal();
					break;
				}
			}

			if (!BodyMap.Anim.bStaffZInitialized)
			{
				BodyMap.Anim.SmoothedStaffZ = TargetZ;
				BodyMap.Anim.bStaffZInitialized = true;
			}
			else
			{
				const float Dt = FMath::Clamp(Body.DeltaSeconds, 0.0f, 0.05f);
				BodyMap.Anim.SmoothedStaffZ = FMath::VInterpTo(BodyMap.Anim.SmoothedStaffZ, TargetZ, Dt, InterpRate).GetSafeNormal();
				if (BodyMap.Anim.SmoothedStaffZ.IsNearlyZero())
				{
					BodyMap.Anim.SmoothedStaffZ = TargetZ;
				}
			}
			StaffZ = BodyMap.Anim.SmoothedStaffZ;
		}
		const FVector StaffZComp = ActiveYaw.Inverse().RotateVector(StaffZ).GetSafeNormal();

		// Reset fingers to RefPose, align wrist to StaffZComp, curl gripping hand(s) tightly, and capture exact palm center(s).
		const bool bCurlRight = bUseRealAnims ? Body.bStaffShown : Body.bStaffRightHand;
		const bool bCurlLeft = bUseRealAnims ? (Body.bStaffShown && Body.bPlantOrVault) : Body.bStaffLeftHand;
		FVector RightPalmComp = FVector::ZeroVector;
		FVector LeftPalmComp = FVector::ZeroVector;
		const bool bHasRightPalm = Body.bStaffShown && !BodyMap.bRestOnly &&
			CurlHandAndFindPalm(BodyMap.RightHand, true, bCurlRight, Ref, RefPose, &StaffZComp, BodyMap.Comp, RightPalmComp);
		const bool bHasLeftPalm = Body.bStaffShown && !BodyMap.bRestOnly &&
			CurlHandAndFindPalm(BodyMap.LeftHand, false, bCurlLeft, Ref, RefPose, &StaffZComp, BodyMap.Comp, LeftPalmComp);

		for (int32 M = 0; M < N; ++M)
		{
			const int32 Parent = Ref.GetParentIndex(M);
			Component->BoneSpaceTransforms[M] = (Parent == INDEX_NONE) ? BodyMap.Comp[M] : BodyMap.Comp[M].GetRelativeTransform(BodyMap.Comp[Parent]);
		}
		Component->MarkRefreshTransformDirty();

		// Anchor component in scene space: exact grounded boot soles for real animations, pelvis match for procedural fallback.
		FVector CompLoc;
		if (bUseRealAnims)
		{
			const FVector FeetUE = SunturnSpace::Position(Body.FeetPos);
			const FVector PelvisRefXY(BodyMap.RefComp[BodyMap.Pelvis].GetLocation().X, BodyMap.RefComp[BodyMap.Pelvis].GetLocation().Y, 0.0);
			CompLoc = FeetUE - ActiveYaw.RotateVector(PelvisRefXY);
		}
		else
		{
			CompLoc = SunturnSpace::Position(Body.Pelvis) - ActiveYaw.RotateVector(BodyMap.Comp[BodyMap.Pelvis].GetLocation());
		}
		Component->SetRelativeLocation(CompLoc);
		if (!BodyMap.bVisible)
		{
			Component->SetVisibility(true);
			BodyMap.bVisible = true;
		}

		// Lock the 3D clock & lantern staff dead-center inside her curled palm(s) with 0-frame lag.
		if (StaffComponent != nullptr)
		{
			const bool bRightActive = (bUseRealAnims ? true : Body.bStaffRightHand) && bHasRightPalm;
			const bool bLeftActive = (bUseRealAnims ? Body.bPlantOrVault : Body.bStaffLeftHand) && bHasLeftPalm;
			if (Body.bStaffShown && (bRightActive || bLeftActive))
			{
				const FVector RightPalmLoc = CompLoc + ActiveYaw.RotateVector(RightPalmComp);
				const FVector LeftPalmLoc = CompLoc + ActiveYaw.RotateVector(LeftPalmComp);
				FVector AnchorLoc = bRightActive ? RightPalmLoc : LeftPalmLoc;
				if (!bUseRealAnims && bRightActive && bLeftActive)
				{
					const FVector Between = LeftPalmLoc - RightPalmLoc;
					if (Between.Size() > 10.0)
					{
						StaffZ = Between.GetSafeNormal();
						if (FVector::DotProduct(StaffZ, DesiredZ) < 0.0)
						{
							StaffZ = -StaffZ;
						}
						AnchorLoc = FMath::Lerp(RightPalmLoc, LeftPalmLoc, 0.35);
					}
				}

				// Turn the ornate round clock face straight toward the camera (+Y in Unreal space).
				const FVector RefFront = (FMath::Abs(StaffZ.Y) < 0.94) ? FVector::YAxisVector : FVector::XAxisVector;
				const FQuat StaffQuat = FRotationMatrix::MakeFromZX(StaffZ, RefFront).ToQuat();
				StaffComponent->SetRelativeLocationAndRotation(AnchorLoc, StaffQuat);
				if (!BodyMap.bStaffVisible)
				{
					StaffComponent->SetVisibility(true);
					BodyMap.bStaffVisible = true;
				}
				if (OutStaffTipS != nullptr)
				{
					// Lantern glass center sits ~92 cm above the grip origin along local +Z.
					const FVector TipUE = AnchorLoc + StaffZ * 92.0;
					*OutStaffTipS = FSunturnVecS(float(TipUE.X / 100.0), float(TipUE.Z / 100.0), float(-TipUE.Y / 100.0));
				}
			}
			else if (BodyMap.bStaffVisible)
			{
				StaffComponent->SetVisibility(false);
				BodyMap.bStaffVisible = false;
			}
		}
		CostSum += (FPlatformTime::Seconds() - Start) * 1e6;
		++CostFrames;
		if (CostFrames == 600)
		{
			Diag.Info(FString::Printf(TEXT("body: pose write average %.1f us over 600 frames (%s)"),
				CostSum / double(CostFrames), bUseRealAnims ? TEXT("UAnimSequence blended") : TEXT("procedural")));
			CostSum = 0.0;
			CostFrames = 0;
		}
		return true;
	}
}
