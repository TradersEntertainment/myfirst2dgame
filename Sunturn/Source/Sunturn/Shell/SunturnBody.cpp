// SunturnBody.cpp - see SunturnBody.h.
// Drives Lale's skeletal mesh from real imported UAnimSequence clips (blended smoothly in C++ with upper-body strike
// layering, front-facing camera yaw pivot, exact ground feet anchoring, closed-fist finger curl, and 0-frame-lag
// 3D clock & lantern staff lock). Gracefully falls back to procedural FeelLab deltas if clips are not present.
// Rework of 1 December (docs/design/REWORK_2026_12.md 3.4, 4 and ruling 17): her picture is drawn at the scale of
// Data/body.json "picture" (0.78), the run plays one to one with her speed, a hard landing squashes and a take-off
// stretches her body (never the staff), the strike and landing clips end with the core's phases, and the staff
// follows her posed hand: its axis and its grip come from the fist's own frame, the hand turned fully onto it, the
// left fist brought onto the shaft for the plant and the vault, the lantern read from the staff's sidecar.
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

	// The clips' names in Data/body.json "picture" (the suffix after Anim_Lale_).
	static const char* GBodyClipKey[int32(EAnimId::Count)] = {
		"Idle", "Walk", "Run", "Sprint", "Jump", "DoubleJump", "Fall", "Land", "Strike", "Mantle"
	};

	constexpr float BodyStepsPerSecond = 120.0f;   // the lab's step (st::body_step_dt = 1/120 s)

	// ---- her picture: Data/body.json "picture" (presentation only; no rule, record or digest reads it) ----
	struct FBodyPictureData
	{
		bool bLoaded = false;
		bool bFromFile = false;
		float Scale = 1.0f;                                  // her mesh and her staff (REWORK 3.4: 0.78)
		float LabFigureScale = 1.0f;                         // the scale the lab draws its own figure at (1 today)
		float IdleBelow = 0.25f;                             // m/s at her full size, x Scale in the game
		float GroundSpeed[int32(EAnimId::Count)] = {};       // a locomotion clip's own ground speed at her full size
		float Below[int32(EAnimId::Count)] = {};             // the speed below which that clip is chosen (full size)
		float LandEndsAbove = 1.2f;                          // a landing clip the core has finished ends above this
		float Squash = 0.92f;                                // her height on a hard landing or a roll
		int32 SquashSteps = 4;
		int32 SquashReleaseSteps = 4;
		float Stretch = 1.06f;                               // her height on a take-off
		float StretchFullVy = 12.0f;                         // m/s rising at which the stretch is full
		float CarryX[int32(EAnimId::Count)] = {};            // the staff's carry per clip: along her facing,
		float CarryY[int32(EAnimId::Count)] = {};            // toward the camera,
		float CarryZ[int32(EAnimId::Count)] = {};            // up,
		float HandShare[int32(EAnimId::Count)] = {};         // and the share of her posed hand's own direction in it
		int32 SweepSteps = 25;                               // the core's sweep (Data/feel.json strike: 3 + 8 + 14)
	};
	FBodyPictureData BodyPicture;

	void SetBodyCarry(EAnimId Id, float X, float Y, float Z, float Share)
	{
		BodyPicture.CarryX[int32(Id)] = X;
		BodyPicture.CarryY[int32(Id)] = Y;
		BodyPicture.CarryZ[int32(Id)] = Z;
		BodyPicture.HandShare[int32(Id)] = Share;
	}

	// Reads Data/body.json "picture" and the sweep's length from Data/feel.json, once a game. Without the block the
	// v1.0 sprint's numbers stand (her picture at scale 1, the sprint's clip speeds and carry).
	void LoadBodyPicture(FSunturnDiagnostics* Diag)
	{
		BodyPicture = FBodyPictureData();
		BodyPicture.bLoaded = true;
		BodyPicture.GroundSpeed[int32(EAnimId::Walk)] = 2.2f;
		BodyPicture.GroundSpeed[int32(EAnimId::Run)] = 4.6f;
		BodyPicture.GroundSpeed[int32(EAnimId::Sprint)] = 5.8f;
		BodyPicture.Below[int32(EAnimId::Walk)] = 3.4f;
		BodyPicture.Below[int32(EAnimId::Run)] = 5.5f;
		SetBodyCarry(EAnimId::Idle, 0.20f, 0.04f, 0.979f, 0.0f);
		SetBodyCarry(EAnimId::Walk, 0.24f, 0.08f, 0.967f, 0.0f);
		SetBodyCarry(EAnimId::Run, -0.26f, 0.10f, 0.960f, 0.0f);
		SetBodyCarry(EAnimId::Sprint, -0.26f, 0.10f, 0.960f, 0.0f);
		SetBodyCarry(EAnimId::Jump, -0.18f, 0.10f, 0.978f, 0.0f);
		SetBodyCarry(EAnimId::DoubleJump, -0.18f, 0.10f, 0.978f, 0.0f);
		SetBodyCarry(EAnimId::Fall, -0.18f, 0.10f, 0.978f, 0.0f);
		SetBodyCarry(EAnimId::Land, 0.28f, 0.12f, 0.952f, 0.0f);
		SetBodyCarry(EAnimId::Mantle, 0.28f, 0.12f, 0.952f, 0.0f);
		SetBodyCarry(EAnimId::Strike, 0.25f, 0.08f, 0.35f, 0.0f);

		st::json::Value Root;
		FString Error;
		const FString Path = SunturnFiles::DataDir() / TEXT("body.json");
		const st::json::Value* Pic = nullptr;
		if (SunturnFiles::LoadJsonFile(Path, Root, Error))
		{
			Pic = SunturnFiles::GetObjectField(&Root, "picture");
		}
		if (Pic != nullptr)
		{
			BodyPicture.bFromFile = true;
			BodyPicture.Scale = FMath::Clamp(SunturnFiles::GetNumber(Pic, "scale", 1.0f), 0.3f, 2.0f);
			BodyPicture.LabFigureScale = FMath::Clamp(SunturnFiles::GetNumber(Pic, "lab_figure_scale", 1.0f), 0.3f, 2.0f);
			BodyPicture.IdleBelow = SunturnFiles::GetNumber(Pic, "idle_below", BodyPicture.IdleBelow);
			BodyPicture.LandEndsAbove = SunturnFiles::GetNumber(Pic, "land_ends_above", BodyPicture.LandEndsAbove);
			BodyPicture.Squash = FMath::Clamp(SunturnFiles::GetNumber(Pic, "squash", BodyPicture.Squash), 0.5f, 1.0f);
			BodyPicture.SquashSteps = FMath::Max(0, FMath::RoundToInt(SunturnFiles::GetNumber(Pic, "squash_steps", 4.0f)));
			BodyPicture.SquashReleaseSteps = FMath::Max(1, FMath::RoundToInt(SunturnFiles::GetNumber(Pic, "squash_release_steps", 4.0f)));
			BodyPicture.Stretch = FMath::Clamp(SunturnFiles::GetNumber(Pic, "stretch", BodyPicture.Stretch), 1.0f, 1.5f);
			BodyPicture.StretchFullVy = FMath::Max(0.1f, SunturnFiles::GetNumber(Pic, "stretch_full_vy", BodyPicture.StretchFullVy));
			const st::json::Value* Clips = SunturnFiles::GetObjectField(Pic, "clips");
			const st::json::Value* Carry = SunturnFiles::GetObjectField(Pic, "staff_carry");
			for (int32 I = 0; I < int32(EAnimId::Count); ++I)
			{
				const st::json::Value* Clip = SunturnFiles::GetObjectField(Clips, GBodyClipKey[I]);
				if (Clip != nullptr)
				{
					BodyPicture.GroundSpeed[I] = FMath::Max(0.05f, SunturnFiles::GetNumber(Clip, "ground_speed", BodyPicture.GroundSpeed[I]));
					BodyPicture.Below[I] = SunturnFiles::GetNumber(Clip, "below", BodyPicture.Below[I]);
				}
				const st::json::Value* Row = SunturnFiles::GetArrayField(Carry, GBodyClipKey[I]);
				if (Row != nullptr && Row->size() >= std::size_t(4))
				{
					float V[4] = { BodyPicture.CarryX[I], BodyPicture.CarryY[I], BodyPicture.CarryZ[I], 0.0f };
					for (std::size_t K = 0; K < 4; ++K)
					{
						V[K] = Row->at(K).as_float(V[K]);
					}
					SetBodyCarry(EAnimId(I), V[0], V[1], V[2], FMath::Clamp(V[3], 0.0f, 1.0f));
				}
			}
		}
		st::json::Value Feel;
		if (SunturnFiles::LoadJsonFile(SunturnFiles::DataDir() / TEXT("feel.json"), Feel, Error))
		{
			const st::json::Value* Strike = SunturnFiles::GetObjectField(&Feel, "strike");
			const float Steps = SunturnFiles::GetNumber(Strike, "sweep_startup_steps", 3.0f) + SunturnFiles::GetNumber(Strike, "sweep_active_steps", 8.0f) +
				SunturnFiles::GetNumber(Strike, "sweep_recovery_steps", 14.0f);
			BodyPicture.SweepSteps = FMath::Max(1, FMath::RoundToInt(Steps));
		}
		if (Diag != nullptr)
		{
			if (BodyPicture.bFromFile)
			{
				Diag->Info(FString::Printf(TEXT("body picture: scale %.2f (Data/body.json); clip ground speeds Walk %.2f, Run %.2f, Sprint %.2f m/s at her full size (TO BE CONFIRMED on the PC: see 'ground speed measured'); sweep %d steps"),
					double(BodyPicture.Scale), double(BodyPicture.GroundSpeed[int32(EAnimId::Walk)]), double(BodyPicture.GroundSpeed[int32(EAnimId::Run)]),
					double(BodyPicture.GroundSpeed[int32(EAnimId::Sprint)]), BodyPicture.SweepSteps));
			}
			else
			{
				Diag->Warn(FString::Printf(TEXT("body picture: %s has no \"picture\" (%s): her picture at scale 1 with the v1.0 numbers"), *Path,
					Error.IsEmpty() ? TEXT("no block") : *Error));
			}
		}
	}

	// ---- her staff's grip: the "grip" block of the staff's sidecar, copied to Data/body/<id>.asset.json by
	// pipeline/cozykit/staff.py (scene metres at her full size; the staff is drawn at BodyPicture.Scale) ----
	struct FBodyStaffGrip
	{
		bool bFromSidecar = false;
		FVector TipLocal = FVector(0.0, 0.0, 92.0);   // the lantern, Unreal local cm (the v1.0 guess until the sidecar is read)
		double ShaftBelowCm = 80.0;                   // the butt below the grip
		double ShaftAboveCm = 28.0;                   // the wood's top (the collar) above the grip
	};
	FBodyStaffGrip BodyStaffGrip;

	void LoadBodyStaffGrip(const FString& AssetId, FSunturnDiagnostics& Diag)
	{
		BodyStaffGrip = FBodyStaffGrip();
		st::json::Value Root;
		FString Error;
		const FString Path = SunturnFiles::DataDir() / TEXT("body") / (AssetId + TEXT(".asset.json"));
		const st::json::Value* Grip = nullptr;
		if (SunturnFiles::LoadJsonFile(Path, Root, Error))
		{
			Grip = SunturnFiles::GetObjectField(&Root, "grip");
		}
		FSunturnVecS Tip;
		if (Grip != nullptr && SunturnFiles::GetVec3(Grip, "tip", Tip))
		{
			BodyStaffGrip.bFromSidecar = true;
			BodyStaffGrip.TipLocal = SunturnSpace::Position(Tip);   // S metres -> Unreal cm (the staff's local frame)
			FSunturnVecS Butt;
			FSunturnVecS ShaftTop;
			if (SunturnFiles::GetVec3(Grip, "butt", Butt))
			{
				BodyStaffGrip.ShaftBelowCm = -100.0 * double(Butt.Y);
			}
			if (SunturnFiles::GetVec3(Grip, "shaft_top", ShaftTop))
			{
				BodyStaffGrip.ShaftAboveCm = 100.0 * double(ShaftTop.Y);
			}
			Diag.Info(FString::Printf(TEXT("body staff: %s grip from %s: lantern (tip) %.1f cm up the staff, shaft %.0f cm below and %.0f cm above the grip, drawn at %.2f"),
				*AssetId, *Path, BodyStaffGrip.TipLocal.Z, BodyStaffGrip.ShaftBelowCm, BodyStaffGrip.ShaftAboveCm, double(BodyPicture.Scale)));
		}
		else
		{
			Diag.Warn(FString::Printf(TEXT("body staff: %s has no grip block (%s): the lantern assumed 92 cm up the staff"), *Path,
				Error.IsEmpty() ? TEXT("no \"grip\" \"tip\"") : *Error));
		}
	}

	FVector BodyScaleBy(const FVector& V, const FVector& S)
	{
		return FVector(V.X * S.X, V.Y * S.Y, V.Z * S.Z);
	}

	struct FHandBones
	{
		int32 UpperArm = INDEX_NONE;
		int32 Hand = INDEX_NONE;
		int32 LowerArm = INDEX_NONE;
		int32 TwistNear = INDEX_NONE;   // lowerarm_twist_02: a third of the forearm from the elbow
		int32 TwistFar = INDEX_NONE;    // lowerarm_twist_01: two thirds, near the wrist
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
		Out.TwistNear = Ref.FindBoneIndex(FName(*FString::Printf(TEXT("lowerarm_twist_02_%s"), Suffix)));
		Out.TwistFar = Ref.FindBoneIndex(FName(*FString::Printf(TEXT("lowerarm_twist_01_%s"), Suffix)));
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

	// ---- the grip (ruling 17): the staff follows her posed hand, never the other way round ----

	// A fist's frame on the shaft, component space: the bore (pinky_01 -> index_01: the shaft runs along it, toward the
	// lantern when she holds it thumb up), the palm's hollow where the shaft's axis lies (1.65 cm past the knuckles, 2.35
	// cm into the palm: the PC's macro render of the v1.0 staff; the ingested staff's shaft is 1.94 cm in radius at her
	// full size, the component's own units), the fingers' direction and the palm's inward normal.
	struct FBodyGripFrame
	{
		FVector Bore = FVector::ZeroVector;
		FVector Palm = FVector::ZeroVector;
		FVector Finger = FVector::ZeroVector;
		FVector PalmIn = FVector::ZeroVector;
	};

	// Resets the fingers strictly under the hand to their reference pose relative to the hand (a clip's own curl is
	// never curled twice, and the knuckle line is the hand's own).
	void ResetGripFingers(const FHandBones& H, const FReferenceSkeleton& Ref, const TArray<FTransform>& RefPose, TArray<FTransform>& Comp)
	{
		const int32 N = Comp.Num();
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
	}

	// False when the hand has no finger bones (then Palm is the wrist 12 cm along the forearm and Bore is zero).
	bool ReadGripFrame(const FHandBones& H, bool bIsRight, const TArray<FTransform>& Comp, FBodyGripFrame& Out)
	{
		Out = FBodyGripFrame();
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
			Out.Palm = Wrist;
			if (H.LowerArm != INDEX_NONE && H.LowerArm < N)
			{
				Out.Finger = (Wrist - Comp[H.LowerArm].GetLocation()).GetSafeNormal();
				Out.Palm = Wrist + Out.Finger * 12.0;
			}
			return false;
		}
		const FVector PIdx1 = Comp[Idx1].GetLocation();
		const FVector PPnk1 = Comp[Pnk1].GetLocation();
		Out.Finger = (Comp[Mid2].GetLocation() - Comp[Mid1].GetLocation()).GetSafeNormal();
		Out.Bore = (PIdx1 - PPnk1).GetSafeNormal();
		Out.PalmIn = FVector::CrossProduct(Out.Finger, Out.Bore).GetSafeNormal();
		if (!bIsRight)
		{
			Out.PalmIn = -Out.PalmIn;
		}
		const FVector MidKnuckle = 0.5 * (PIdx1 + PPnk1);
		Out.Palm = MidKnuckle + Out.Finger * 1.65 + Out.PalmIn * 2.35;
		return !Out.Bore.IsNearlyZero();
	}

	// Turns the hand about the wrist by Q (component space). The turn's twist about the forearm is shared by its two
	// twist bones (a third and two thirds), so the wrist's skin follows.
	void TurnGripHandBy(const FHandBones& H, const FQuat& Q, TArray<FTransform>& Comp)
	{
		const int32 N = Comp.Num();
		if (H.Hand == INDEX_NONE || H.Hand >= N)
		{
			return;
		}
		if (H.LowerArm != INDEX_NONE && H.LowerArm < N)
		{
			const FVector Fore = (Comp[H.Hand].GetLocation() - Comp[H.LowerArm].GetLocation()).GetSafeNormal();
			// the twist part of Q about the forearm (swing-twist), taken in the hemisphere W >= 0 (an angle up to pi)
			const double Hemi = (Q.W >= 0.0) ? 1.0 : -1.0;
			const double Along = Hemi * (Q.X * Fore.X + Q.Y * Fore.Y + Q.Z * Fore.Z);
			const FQuat Twist = FQuat(Fore.X * Along, Fore.Y * Along, Fore.Z * Along, Hemi * Q.W).GetNormalized();
			FVector TwistAxis = FVector::ZeroVector;
			float AngleRad = 0.0f;
			Twist.ToAxisAndAngle(TwistAxis, AngleRad);
			if (!Fore.IsNearlyZero() && AngleRad > 1e-3f)
			{
				const double Signed = (FVector::DotProduct(TwistAxis, Fore) >= 0.0) ? double(AngleRad) : -double(AngleRad);
				const int32 Shares[2] = { H.TwistNear, H.TwistFar };
				const double Parts[2] = { 1.0 / 3.0, 2.0 / 3.0 };
				for (int32 K = 0; K < 2; ++K)
				{
					const int32 B = Shares[K];
					if (B != INDEX_NONE && B < N)
					{
						const FQuat Part(Fore, Signed * Parts[K]);
						Comp[B].SetRotation((Part * Comp[B].GetRotation()).GetNormalized());
					}
				}
			}
		}
		RotateBoneSubtreeComp(H.HandSubtree, H.Hand, Q, Comp);
	}

	// Turns the hand about the wrist so that From becomes To, fully (no clamp: the fist ends on the shaft).
	void TurnGripHand(const FHandBones& H, const FVector& From, const FVector& To, TArray<FTransform>& Comp)
	{
		if (From.IsNearlyZero() || To.IsNearlyZero())
		{
			return;
		}
		TurnGripHandBy(H, FQuat::FindBetweenNormals(From.GetSafeNormal(), To.GetSafeNormal()), Comp);
	}

	// Curls the four fingers and the thumb round the shaft lying in the palm's hollow (the v1.0 angles).
	void CurlGripFingers(const FHandBones& H, const FBodyGripFrame& G, TArray<FTransform>& Comp)
	{
		const int32 N = Comp.Num();
		const FVector CurlAxis = FVector::CrossProduct(G.Finger, G.PalmIn).GetSafeNormal();
		if (CurlAxis.IsNearlyZero())
		{
			return;
		}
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
			const FVector ToPalm = (G.Palm - PT0).GetSafeNormal();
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

	// Two bones: the upper arm and the forearm turn (each by its shortest way) so that the wrist reaches WristTarget,
	// the elbow bending on the side it already bends to. Out of reach: the arm points at the target, straight.
	void ReachGripArm(const FHandBones& H, const FVector& WristTarget, TArray<FTransform>& Comp)
	{
		const int32 N = Comp.Num();
		if (H.UpperArm == INDEX_NONE || H.LowerArm == INDEX_NONE || H.Hand == INDEX_NONE || H.UpperArm >= N || H.LowerArm >= N || H.Hand >= N)
		{
			return;
		}
		const FVector Shoulder = Comp[H.UpperArm].GetLocation();
		const FVector Elbow = Comp[H.LowerArm].GetLocation();
		const FVector Wrist = Comp[H.Hand].GetLocation();
		const double A = (Elbow - Shoulder).Size();
		const double B = (Wrist - Elbow).Size();
		const FVector ToTarget = WristTarget - Shoulder;
		const double Dist0 = ToTarget.Size();
		if (A < 1.0 || B < 1.0 || Dist0 < 1.0)
		{
			return;
		}
		const FVector U = ToTarget * (1.0 / Dist0);
		const double Dist = FMath::Clamp(Dist0, FMath::Abs(A - B) + 0.5, A + B - 0.05);
		const double X = (A * A - B * B + Dist * Dist) / (2.0 * Dist);
		const double Height = double(FMath::Sqrt(float(FMath::Max(A * A - X * X, 0.0))));
		FVector Bend = (Elbow - Shoulder) - U * FVector::DotProduct(Elbow - Shoulder, U);
		if (Bend.IsNearlyZero())
		{
			// a straight arm: the elbow bends down and back (component space: +X her front, +Z up)
			Bend = FVector(-0.3, 0.0, -1.0) - U * FVector::DotProduct(FVector(-0.3, 0.0, -1.0), U);
		}
		Bend = Bend.GetSafeNormal();
		const FVector ElbowGoal = Shoulder + U * X + Bend * Height;
		RotateBoneSubtreeComp(H.UpperArmSubtree, H.UpperArm, FQuat::FindBetweenNormals((Elbow - Shoulder).GetSafeNormal(), (ElbowGoal - Shoulder).GetSafeNormal()), Comp);
		const FVector Elbow1 = Comp[H.LowerArm].GetLocation();
		const FVector Wrist1 = Comp[H.Hand].GetLocation();
		const FVector Goal = Shoulder + U * Dist;
		RotateBoneSubtreeComp(H.LowerArmSubtree, H.LowerArm, FQuat::FindBetweenNormals((Wrist1 - Elbow1).GetSafeNormal(), (Goal - Elbow1).GetSafeNormal()), Comp);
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
		int32 PrevStrikeStep = 0;   // the core's step inside its sweep last frame (a re-armed swing starts it again)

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

		// Smooth staff carry/swing aim & additive right-arm carry weight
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
			PrevStrikeStep = 0;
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
		bool bSpeedsMeasured = false;   // the locomotion clips' ground speeds were measured and logged
		// squash and stretch (her body only): the scale written last, the hard landing's age (s; < 0: none)
		FVector AppliedScale = FVector(1.0, 1.0, 1.0);
		float SquashAge = -1.0f;
		bool bSquashWasGrounded = true;
		float TwoHandWeight = 0.0f;     // 0 .. 1: both fists on the staff (the plant, the vault), eased
		FAnimPlayer Anim;
	};
	FBodyMap BodyMap;

	// Per-frame cost of the pose write, averaged and logged every 600 frames (SunturnSkelTest's cost line).
	double CostSum = 0.0;
	int32 CostFrames = 0;

#if !UE_BUILD_SHIPPING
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
#endif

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

	// The PC's confirmation of the clips' ground speeds (Data/body.json "picture" "clips"): in an in-place clip the
	// planted foot slides back at the clip's own ground speed. Sampled 60 times over each locomotion clip, the ball of
	// whichever foot is lower (within 3 cm of the lowest either reaches) is measured while it moves back; logged only.
	void MeasureClipGroundSpeeds(const FReferenceSkeleton& Ref, const TArray<FTransform>& RefPose, FSunturnDiagnostics& Diag)
	{
		const int32 Feet[2] = { Ref.FindBoneIndex(FName(TEXT("ball_l"))), Ref.FindBoneIndex(FName(TEXT("ball_r"))) };
		if (Feet[0] == INDEX_NONE || Feet[1] == INDEX_NONE)
		{
			Diag.Info(TEXT("body anims: no ball_l / ball_r bones: the clips' ground speeds are not measured"));
			return;
		}
		const int32 N = Ref.GetNum();
		const int32 Samples = 60;
		TArray<FTransform> Local = RefPose;
		TArray<FTransform> Comp = BodyMap.RefComp;
		const EAnimId Moving[3] = { EAnimId::Walk, EAnimId::Run, EAnimId::Sprint };
		for (const EAnimId Id : Moving)
		{
			const UAnimSequence* Seq = BodyMap.Anim.Clips[int32(Id)].Get();
			if (Seq == nullptr)
			{
				continue;
			}
			const double Len = FMath::Max(1e-3, double(Seq->GetPlayLength()));
			TArray<FVector> At[2];
			double Lowest = 1e9;
			for (int32 K = 0; K <= Samples; ++K)
			{
				SampleClipLocal(Seq, float(Len * double(K) / double(Samples)), true, RefPose, Local);
				for (int32 M = 0; M < N; ++M)
				{
					const int32 Parent = Ref.GetParentIndex(M);
					Comp[M] = (Parent == INDEX_NONE) ? Local[M] : Local[M] * Comp[Parent];
				}
				for (int32 F = 0; F < 2; ++F)
				{
					At[F].Add(Comp[Feet[F]].GetLocation());
					Lowest = FMath::Min(Lowest, Comp[Feet[F]].GetLocation().Z);
				}
			}
			double Sum = 0.0;
			int32 Count = 0;
			const double Step = Len / double(Samples);
			for (int32 K = 0; K < Samples; ++K)
			{
				const int32 F = (At[0][K].Z <= At[1][K].Z) ? 0 : 1;
				const double Back = -(At[F][K + 1].X - At[F][K].X) / Step;   // her front is the component's +X
				if (At[F][K].Z <= Lowest + 3.0 && Back > 0.0)
				{
					Sum += Back;
					++Count;
				}
			}
			const double Measured = (Count > 0) ? Sum / double(Count) / 100.0 : 0.0;
			Diag.Info(FString::Printf(TEXT("body anims: %s ground speed measured %.2f m/s at her full size (Data/body.json \"picture\" \"clips\" says %.2f; %d of %d samples planted; 0: the clip carries its own motion)"),
				GAnimSuffix[int32(Id)], Measured, double(BodyPicture.GroundSpeed[int32(Id)]), Count, Samples));
		}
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
		if (BodyMap.Anim.bHasClips && !BodyMap.bSpeedsMeasured)
		{
			BodyMap.bSpeedsMeasured = true;
			MeasureClipGroundSpeeds(Ref, RefPose, Diag);
		}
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

	bool IsLocomotionClip(EAnimId Id)
	{
		return Id == EAnimId::Walk || Id == EAnimId::Run || Id == EAnimId::Sprint;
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

	// Starts NewClip at StartTime with a crossfade from the pose shown, even when it is already the clip playing (a
	// re-armed swing starts the strike again).
	void RestartClip(FAnimPlayer& AP, EAnimId NewClip, float StartTime)
	{
		AP.BlendDuration = ClipCrossfadeSeconds(AP.CurClip, NewClip);
		AP.BlendFromLocal = AP.CurLocal;
		AP.BlendAlpha = 0.0f;
		AP.CurClip = NewClip;
		AP.CurTime = StartTime;
	}

	void SwitchClip(FAnimPlayer& AP, EAnimId NewClip, float StartTime = 0.0f)
	{
		if (AP.CurClip == NewClip)
		{
			return;
		}
		// Walk, run and sprint keep their stride's phase when one hands over to another (the same foot down).
		const UAnimSequence* From = AP.Clips[int32(AP.CurClip)].Get();
		const UAnimSequence* To = AP.Clips[int32(NewClip)].Get();
		if (IsLocomotionClip(AP.CurClip) && IsLocomotionClip(NewClip) && From != nullptr && To != nullptr)
		{
			const double FromLen = FMath::Max(1e-3, double(From->GetPlayLength()));
			const double Phase = FMath::Fmod(double(AP.CurTime), FromLen) / FromLen;
			StartTime = float(Phase * FMath::Max(1e-3, double(To->GetPlayLength())));
		}
		RestartClip(AP, NewClip, StartTime);
	}

	// Evaluates our 10-clip blended animation state machine and populates BodyMap.Comp in component space.
	void EvaluateAnimatedPose(const FReferenceSkeleton& Ref, const TArray<FTransform>& RefPose, const FSunturnBodyState& Body)
	{
		FAnimPlayer& AP = BodyMap.Anim;
		const float Dt = FMath::Clamp(Body.DeltaSeconds, 0.0f, 0.05f);
		const int32 N = Ref.GetNum();
		const float S = BodyPicture.Scale;   // her stride is S of the clips' own: every speed threshold is scaled with it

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

		// The landing clip holds while the core is landing (its recovery, a roll: moving or not); once the core has left
		// those phases it plays on only while she stands. A jump, a strike or a plant ends it at once (cancels show).
		if (AP.LandTimer > 0.0f)
		{
			const bool bCoreLanding = Body.bLandingRecovery || Body.bRolling;
			if (!Body.bGrounded || Body.bStriking || Body.bPlantOrVault || (!bCoreLanding && Body.SpeedX > BodyPicture.LandEndsAbove * S))
			{
				AP.LandTimer = 0.0f;
			}
			else
			{
				AP.LandTimer = FMath::Max(0.0f, AP.LandTimer - Dt);
			}
		}

		// The strike follows the core's sweep: it starts with the press (a rising edge, or a re-armed sweep whose step
		// count began again), its time is the core's step inside the sweep mapped onto the clip (a hit-stop holds it),
		// and it ends when the core leaves the sweep (a jump out of its recovery shows at once).
		// Full-body when standing still, upper-body overlay when running or airborne.
		const bool bNewSwing = Body.bStriking && (!AP.bWasStriking || Body.StrikeStep < AP.PrevStrikeStep);
		AP.bWasStriking = Body.bStriking;
		AP.PrevStrikeStep = Body.bStriking ? Body.StrikeStep : 0;
		const UAnimSequence* StrikeSeq = AP.Clips[int32(EAnimId::Strike)].Get();
		const float StrikeStart = 0.06f;   // skip tiny initial static frame for instant slash response
		if (bNewSwing && StrikeSeq != nullptr)
		{
			AP.bStrikeActive = true;
			AP.bStrikeUpperOnly = (!Body.bGrounded || Body.SpeedX > 0.9f * S);
			AP.StrikeTime = StrikeStart;
			if (!AP.bStrikeUpperOnly)
			{
				RestartClip(AP, EAnimId::Strike, StrikeStart);
			}
		}
		if (AP.bStrikeActive)
		{
			if (!Body.bStriking || StrikeSeq == nullptr)
			{
				AP.bStrikeActive = false;
			}
			else
			{
				const float Usable = FMath::Max(0.05f, StrikeSeq->GetPlayLength() - StrikeStart - 0.04f);
				const float Progress = FMath::Clamp(float(Body.StrikeStep) / float(BodyPicture.SweepSteps), 0.0f, 1.0f);
				AP.StrikeTime = StrikeStart + Progress * Usable;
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
		else if (AP.bStrikeActive && !AP.bStrikeUpperOnly && StrikeSeq != nullptr)
		{
			DesiredClip = EAnimId::Strike;
			PlayRate = 0.0f;   // its time is the core's (above)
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
			// The run one to one with her speed: rate = |vx| / (the clip's own ground speed x her scale), never clamped.
			const float Spd = Body.SpeedX;
			if (Spd < BodyPicture.IdleBelow * S)
			{
				DesiredClip = EAnimId::Idle;
				PlayRate = 1.0f;
			}
			else
			{
				if (Spd < BodyPicture.Below[int32(EAnimId::Walk)] * S)
				{
					DesiredClip = EAnimId::Walk;
				}
				else if (Spd < BodyPicture.Below[int32(EAnimId::Run)] * S)
				{
					DesiredClip = EAnimId::Run;
				}
				else
				{
					DesiredClip = AP.Clips[int32(EAnimId::Sprint)].IsValid() ? EAnimId::Sprint : EAnimId::Run;
				}
				PlayRate = Spd / (FMath::Max(0.05f, BodyPicture.GroundSpeed[int32(DesiredClip)]) * S);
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
			SwitchClip(AP, DesiredClip, DesiredClip == EAnimId::Strike ? AP.StrikeTime : 0.0f);
		}

		// Advance clock & blend
		if (AP.CurClip == EAnimId::Strike && AP.bStrikeActive)
		{
			AP.CurTime = AP.StrikeTime;
		}
		else
		{
			AP.CurTime += Dt * PlayRate;
		}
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
		if (AP.StrikeWeight > 0.01f && StrikeSeq != nullptr)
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

	// Clip path: where her right fist aims the staff (component space). The carry of the clip playing (Data/body.json
	// "picture" "staff_carry"), with the given share of the posed hand's own bore; the plant and the vault aim along the
	// lab's pole line; a strike along her forearm. Smoothed (14 / 28 / 30 per second, as in v1.0); the hand is then
	// turned fully onto it and the staff read back from the hand.
	FVector ClipGripAim(const FSunturnBodyState& Body, const FBodyGripFrame& Posed, const FQuat& ActiveYaw, const FVector& LabDirWorld)
	{
		FAnimPlayer& AP = BodyMap.Anim;
		const double FaceSign = (Body.Facing >= 0) ? 1.0 : -1.0;
		const FVector HandWorld = ActiveYaw.RotateVector(Posed.Bore).GetSafeNormal();
		FVector TargetZ = LabDirWorld;
		float InterpRate = 14.0f;
		if (Body.bPlantOrVault)
		{
			InterpRate = 28.0f;
		}
		else
		{
			const EAnimId Id = AP.bStrikeActive ? EAnimId::Strike : AP.CurClip;
			const int32 I = int32(Id);
			const FVector Carry(FaceSign * double(BodyPicture.CarryX[I]), double(BodyPicture.CarryY[I]), double(BodyPicture.CarryZ[I]));
			FVector Preferred = Carry.GetSafeNormal();
			if (AP.bStrikeActive)
			{
				FVector ForearmWorld = LabDirWorld;
				if (BodyMap.RightHand.Hand != INDEX_NONE && BodyMap.RightHand.LowerArm != INDEX_NONE)
				{
					const FVector ForearmComp = (BodyMap.Comp[BodyMap.RightHand.Hand].GetLocation() -
						BodyMap.Comp[BodyMap.RightHand.LowerArm].GetLocation()).GetSafeNormal();
					if (!ForearmComp.IsNearlyZero())
					{
						ForearmWorld = ActiveYaw.RotateVector(ForearmComp).GetSafeNormal();
					}
				}
				Preferred = (ForearmWorld * 0.72 + Carry).GetSafeNormal();
				InterpRate = 30.0f;
			}
			const double Share = double(BodyPicture.HandShare[I]);
			TargetZ = (Preferred * (1.0 - Share) + HandWorld * Share).GetSafeNormal();
			if (TargetZ.IsNearlyZero() || HandWorld.IsNearlyZero())
			{
				TargetZ = Preferred;
			}
		}
		if (TargetZ.IsNearlyZero())
		{
			TargetZ = FVector::ZAxisVector;
		}
		if (!AP.bStaffZInitialized)
		{
			AP.SmoothedStaffZ = TargetZ;
			AP.bStaffZInitialized = true;
		}
		else
		{
			const float Dt = FMath::Clamp(Body.DeltaSeconds, 0.0f, 0.05f);
			BodyMap.Anim.SmoothedStaffZ = FMath::VInterpTo(BodyMap.Anim.SmoothedStaffZ, TargetZ, Dt, InterpRate).GetSafeNormal();
			if (AP.SmoothedStaffZ.IsNearlyZero())
			{
				AP.SmoothedStaffZ = TargetZ;
			}
		}
		return ActiveYaw.Inverse().RotateVector(AP.SmoothedStaffZ).GetSafeNormal();
	}

	// A fist onto a shaft, exactly: the hand turned about the wrist so that its bore lies along Axis (a TurnWeight of the
	// way: 1 = fully), its rotation and its palm's offset from the wrist remembered, the arm bent so that the wrist lands
	// where that palm's hollow is at PalmTarget (a MoveWeight of the way from where it is), and the hand given its
	// remembered rotation back about the wrist (the arm's turn carried it along). Within her reach the palm's hollow is
	// then at the target and the bore on the axis (checked with a numpy copy of this code on r3_e's rest skeleton).
	void PlaceFistOnShaft(const FHandBones& H, bool bIsRight, const FVector& PalmTarget, const FVector& Axis, double TurnWeight, double MoveWeight,
		TArray<FTransform>& Comp, FBodyGripFrame& OutFrame)
	{
		const int32 N = Comp.Num();
		if (H.Hand == INDEX_NONE || H.Hand >= N || !ReadGripFrame(H, bIsRight, Comp, OutFrame))
		{
			return;
		}
		const FQuat Full = FQuat::FindBetweenNormals(OutFrame.Bore, Axis.GetSafeNormal());
		TurnGripHandBy(H, (TurnWeight >= 0.999) ? Full : FQuat::FastLerp(FQuat::Identity, Full, FMath::Clamp(TurnWeight, 0.0, 1.0)).GetNormalized(), Comp);
		ReadGripFrame(H, bIsRight, Comp, OutFrame);
		if (MoveWeight > 0.001)
		{
			const FQuat Keep = Comp[H.Hand].GetRotation();
			const FVector Wrist = Comp[H.Hand].GetLocation();
			const FVector Goal = OutFrame.Palm + (PalmTarget - OutFrame.Palm) * FMath::Clamp(MoveWeight, 0.0, 1.0);
			ReachGripArm(H, Goal - (OutFrame.Palm - Wrist), Comp);
			TurnGripHandBy(H, (Keep * Comp[H.Hand].GetRotation().Inverse()).GetNormalized(), Comp);
			ReadGripFrame(H, bIsRight, Comp, OutFrame);
		}
	}

	// The left fist onto the shaft (the plant and the vault, or both of the lab's hands on its pole), Weight of the way:
	// the shaft's point nearest her left shoulder (the most within her reach), kept on the wood (the sidecar's shaft) and a
	// fist's width (10 cm, the v1.0 two-palm test, at her full size: the component's own units) from the right fist; the
	// fist placed there exactly (its bore along the shaft, the way nearest its own), then curled.
	void LeftFistOntoShaft(const FReferenceSkeleton& Ref, const TArray<FTransform>& RefPose, const FVector& Grip, const FVector& Axis, double Weight,
		TArray<FTransform>& Comp)
	{
		const FHandBones& L = BodyMap.LeftHand;
		const int32 N = Comp.Num();
		if (Weight <= 0.001 || L.UpperArm == INDEX_NONE || L.LowerArm == INDEX_NONE || L.Hand == INDEX_NONE || L.UpperArm >= N || L.LowerArm >= N || L.Hand >= N)
		{
			return;
		}
		ResetGripFingers(L, Ref, RefPose, Comp);
		FBodyGripFrame G;
		if (!ReadGripFrame(L, false, Comp, G))
		{
			return;
		}
		const double Sign = (FVector::DotProduct(G.Bore, Axis) >= 0.0) ? 1.0 : -1.0;
		const double Lo = -BodyStaffGrip.ShaftBelowCm + 6.0;
		const double Hi = BodyStaffGrip.ShaftAboveCm - 4.0;
		const double Gap = 10.0;
		double T = FMath::Clamp(FVector::DotProduct(Comp[L.UpperArm].GetLocation() - Grip, Axis), Lo, Hi);
		if (FMath::Abs(T) < Gap)
		{
			T = (T >= 0.0 && Hi >= Gap) ? Gap : -Gap;
		}
		PlaceFistOnShaft(L, false, Grip + Axis * T, Axis * Sign, Weight, Weight, Comp, G);
		if (Weight >= 0.5)
		{
			CurlGripFingers(L, G, Comp);   // the fist closes half way onto the shaft, and opens half way off it
		}
	}

	// Her height's squash on a hard landing or a roll and stretch on a take-off (Data/body.json "picture"); 1: none.
	float BodySquashFactor(const FSunturnBodyState& Body)
	{
		const float Dt = FMath::Clamp(Body.DeltaSeconds, 0.0f, 0.05f);
		const bool bLanded = Body.bGrounded && !BodyMap.bSquashWasGrounded;
		BodyMap.bSquashWasGrounded = Body.bGrounded;
		if (BodyMap.bRestOnly)
		{
			return 1.0f;
		}
		if (bLanded && (Body.bHardLanding || Body.bRolling))
		{
			BodyMap.SquashAge = 0.0f;
		}
		float K = 1.0f;
		if (BodyMap.SquashAge >= 0.0f)
		{
			const float Steps = BodyMap.SquashAge * BodyStepsPerSecond;
			const float Hold = float(BodyPicture.SquashSteps);
			const float Release = float(FMath::Max(1, BodyPicture.SquashReleaseSteps));
			if (Steps < Hold)
			{
				K = BodyPicture.Squash;
				BodyMap.SquashAge += Dt;
			}
			else if (Steps < Hold + Release)
			{
				const float T = (Steps - Hold) / Release;
				K = FMath::Lerp(BodyPicture.Squash, 1.0f, T * T * (3.0f - 2.0f * T));
				BodyMap.SquashAge += Dt;
			}
			else
			{
				BodyMap.SquashAge = -1.0f;
			}
		}
		if (!Body.bGrounded && !Body.bMantling && Body.VelY > 0.0f)
		{
			K *= 1.0f + (BodyPicture.Stretch - 1.0f) * FMath::Clamp(Body.VelY / BodyPicture.StretchFullVy, 0.0f, 1.0f);
		}
		return K;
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
		BodyMap = FBodyMap();
		float YawDeg = 0.0f;
#if !UE_BUILD_SHIPPING
		// the PC rounds' test switches (HANDOFF: test switches only outside Shipping)
		YawDeg = ReadFloat(TEXT("SunturnBodyYaw="), 0.0f);
		BodyMap.bRestOnly = FParse::Param(FCommandLine::Get(), TEXT("SunturnBodyRest"));
		BodyMap.bForceProcedural = FParse::Param(FCommandLine::Get(), TEXT("SunturnBodyProcedural"));
#endif
		BodyMap.BaseYawDeg = YawDeg;
		BodyMap.Yaw = FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(YawDeg));
		BodyMap.YawInverse = FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(-YawDeg));
		LoadBodyPicture(&Diag);
		BodyMap.AppliedScale = FVector(double(BodyPicture.Scale));
		Component->SetRelativeRotation(FRotator(0.0, double(YawDeg), 0.0));
		Component->SetRelativeScale3D(BodyMap.AppliedScale);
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
		Diag.Info(FString::Printf(TEXT("body: %s, mesh %s, %d bones (%s ...), yaw %.0f (-SunturnBodyYaw), picture scale %.2f%s"), *AssetId, *Mesh->GetPathName(), Ref.GetNum(),
			*Names, double(YawDeg), double(BodyPicture.Scale), BodyMap.bRestOnly ? TEXT(", -SunturnBodyRest") : TEXT("")));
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
		if (!BodyPicture.bLoaded)
		{
			LoadBodyPicture(&Diag);
		}
		LoadBodyStaffGrip(AssetId, Diag);
		Staff->SetMobility(EComponentMobility::Movable);
		Staff->SetupAttachment(Parent);
		Staff->SetStaticMesh(Mesh);
		Staff->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Staff->SetCastShadow(true);
		Staff->SetVisibility(false);
		Staff->SetRelativeScale3D(FVector(double(BodyPicture.Scale)));   // with her, uniform: never squashed
		Staff->RegisterComponent();
		Diag.Info(FString::Printf(TEXT("body staff: %s attached to hand bone (%s), scale %.2f"), *AssetId, *Mesh->GetPathName(), double(BodyPicture.Scale)));
		return Staff;
	}

	float PictureScale()
	{
		if (!BodyPicture.bLoaded)
		{
			LoadBodyPicture(nullptr);
		}
		return BodyPicture.Scale;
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
		if (!BodyPicture.bLoaded)
		{
			LoadBodyPicture(&Diag);
		}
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

		// Her picture: S on the mesh (and the same S on every offset below), her height squashed or stretched on the
		// body alone. The palms and the staff's axis go through the same scale, so the grip never bends.
		const double S = double(BodyPicture.Scale);
		const FVector BodyScale(S, S, S * double(BodySquashFactor(Body)));
		if (FMath::Abs(BodyScale.X - BodyMap.AppliedScale.X) > 1e-6 || FMath::Abs(BodyScale.Z - BodyMap.AppliedScale.Z) > 1e-6)
		{
			Component->SetRelativeScale3D(BodyScale);
			BodyMap.AppliedScale = BodyScale;
		}

		// The grip (ruling 17), component space (her full size): the staff follows her posed hand. The right fist
		// leads: its own frame is read, the hand turned fully onto the aim (the clip's carry with the hand's share, or
		// the lab's pole line), and the staff's axis and grip are read back from the turned fist. The left fist comes
		// onto that shaft for the plant and the vault (clips) or whenever the lab holds the pole in both hands.
		FVector StaffZComp = FVector::ZAxisVector;
		FVector GripComp = FVector::ZeroVector;
		bool bGripped = false;
		if (Body.bStaffShown && !BodyMap.bRestOnly)
		{
			// the lab's pole line (its direction from the butt toward the tip)
			FVector DesiredZ = SunturnSpace::Direction(Body.StaffDir).GetSafeNormal();
			if (DesiredZ.IsNearlyZero())
			{
				DesiredZ = FVector::ZAxisVector;
			}
			const FVector LabDirWorld = DesiredZ;
			const FVector LabDirComp = ActiveYaw.Inverse().RotateVector(LabDirWorld).GetSafeNormal();
			const bool bRightGrips = bUseRealAnims ? true : Body.bStaffRightHand;
			const bool bLeftGrips = bUseRealAnims ? Body.bPlantOrVault : Body.bStaffLeftHand;
			// both fists on the staff, eased in and out (the clips' arms know nothing of the pole; the lab eases its own)
			BodyMap.TwoHandWeight = FMath::FInterpTo(BodyMap.TwoHandWeight, (bRightGrips && bLeftGrips) ? 1.0f : 0.0f,
				FMath::Clamp(Body.DeltaSeconds, 0.0f, 0.05f), 14.0f);
			if (bRightGrips)
			{
				FBodyGripFrame G;
				ResetGripFingers(BodyMap.RightHand, Ref, RefPose, BodyMap.Comp);
				const bool bFist = ReadGripFrame(BodyMap.RightHand, true, BodyMap.Comp, G);
				const FVector Aim = bUseRealAnims ? ClipGripAim(Body, G, ActiveYaw, LabDirWorld) : LabDirComp;
				if (bFist)
				{
					const int32 RightShoulder = BodyMap.RightHand.UpperArm;
					const int32 LeftShoulder = BodyMap.LeftHand.UpperArm;
					if (bUseRealAnims && BodyMap.TwoHandWeight > 0.001f && RightShoulder != INDEX_NONE && LeftShoulder != INDEX_NONE)
					{
						// a clip's right arm hangs at her side, out of the left hand's reach (the numpy check: 18 to 31 cm
						// short): for the plant and the vault her right fist comes before her chest, 22 cm ahead of her
						// shoulders' middle and 10 cm under it (her full size), so that the left fist can close on the shaft
						const FVector Chest = 0.5 * (BodyMap.Comp[RightShoulder].GetLocation() + BodyMap.Comp[LeftShoulder].GetLocation()) + FVector(22.0, 0.0, -10.0);
						PlaceFistOnShaft(BodyMap.RightHand, true, Chest, Aim, 1.0, double(BodyMap.TwoHandWeight), BodyMap.Comp, G);
					}
					else
					{
						TurnGripHand(BodyMap.RightHand, G.Bore, Aim, BodyMap.Comp);
						ReadGripFrame(BodyMap.RightHand, true, BodyMap.Comp, G);
					}
					CurlGripFingers(BodyMap.RightHand, G, BodyMap.Comp);
					StaffZComp = G.Bore;
				}
				else
				{
					StaffZComp = Aim;   // a hand without finger bones: the staff along the aim from the palm's guess
				}
				GripComp = G.Palm;
				bGripped = true;
				LeftFistOntoShaft(Ref, RefPose, GripComp, StaffZComp, double(BodyMap.TwoHandWeight), BodyMap.Comp);
			}
			else if (bLeftGrips)
			{
				// the lab holds the pole in her left hand alone: that fist leads, its bore turned onto the lab's line
				FBodyGripFrame G;
				ResetGripFingers(BodyMap.LeftHand, Ref, RefPose, BodyMap.Comp);
				const bool bFist = ReadGripFrame(BodyMap.LeftHand, false, BodyMap.Comp, G);
				if (bFist)
				{
					const double Sign = (FVector::DotProduct(G.Bore, LabDirComp) >= 0.0) ? 1.0 : -1.0;
					TurnGripHand(BodyMap.LeftHand, G.Bore, LabDirComp * Sign, BodyMap.Comp);
					ReadGripFrame(BodyMap.LeftHand, false, BodyMap.Comp, G);
					CurlGripFingers(BodyMap.LeftHand, G, BodyMap.Comp);
					StaffZComp = G.Bore * Sign;
				}
				else
				{
					StaffZComp = LabDirComp;
				}
				GripComp = G.Palm;
				bGripped = true;
			}
		}

		for (int32 M = 0; M < N; ++M)
		{
			const int32 Parent = Ref.GetParentIndex(M);
			Component->BoneSpaceTransforms[M] = (Parent == INDEX_NONE) ? BodyMap.Comp[M] : BodyMap.Comp[M].GetRelativeTransform(BodyMap.Comp[Parent]);
		}
		Component->MarkRefreshTransformDirty();

		// Anchor component in scene space: exact grounded boot soles for real animations, pelvis match for procedural
		// fallback; the component-space offsets at her scale S (the squash works about this origin: her feet). The lab's
		// pelvis belongs to the lab's figure (drawn at lab_figure_scale, 1 today): its place about her feet is brought to
		// her picture's scale, so that the lab's bones, turned on her scaled mesh, put her feet on the ground.
		FVector CompLoc;
		const FVector FeetUE = SunturnSpace::Position(Body.FeetPos);
		if (bUseRealAnims)
		{
			const FVector PelvisRefXY(BodyMap.RefComp[BodyMap.Pelvis].GetLocation().X, BodyMap.RefComp[BodyMap.Pelvis].GetLocation().Y, 0.0);
			CompLoc = FeetUE - ActiveYaw.RotateVector(PelvisRefXY * S);
		}
		else
		{
			const double ToPicture = S / double(BodyPicture.LabFigureScale);
			const FVector PelvisDrawn = FeetUE + (SunturnSpace::Position(Body.Pelvis) - FeetUE) * ToPicture;
			CompLoc = PelvisDrawn - ActiveYaw.RotateVector(BodyMap.Comp[BodyMap.Pelvis].GetLocation() * S);
		}
		Component->SetRelativeLocation(CompLoc);
		if (!BodyMap.bVisible)
		{
			Component->SetVisibility(true);
			BodyMap.bVisible = true;
		}

		// Lock the 3D clock & lantern staff dead-center inside her curled fist with 0-frame lag: its origin (the grip,
		// pipeline/cozykit/staff.py) at the palm's hollow, its local +Z along the fist's bore, its clock's face (+X)
		// toward the camera; the palm and the bore through her body's scale (squash included), the staff at S.
		if (StaffComponent != nullptr)
		{
			if (Body.bStaffShown && bGripped)
			{
				const FVector AnchorLoc = CompLoc + ActiveYaw.RotateVector(BodyScaleBy(GripComp, BodyScale));
				FVector StaffZ = ActiveYaw.RotateVector(BodyScaleBy(StaffZComp, BodyScale)).GetSafeNormal();
				if (StaffZ.IsNearlyZero())
				{
					StaffZ = FVector::ZAxisVector;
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
					// The lantern's middle, from the staff's sidecar (its local frame, her full size), at the staff's scale.
					const FVector TipUE = AnchorLoc + StaffQuat.RotateVector(BodyStaffGrip.TipLocal * S);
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
