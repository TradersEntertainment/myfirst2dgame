// SunturnSpace.h - the ONLY place in the shell that converts scene space S to Unreal space U.
//
// TECH_SPEC section 3 (memorise this):
//   Scene space S:   metres; +X = screen right, +Y = up, +Z = depth INTO the screen.
//                    The camera sits at negative Z looking toward +Z.
//   Unreal space U:  centimetres; U = 100 * (S.x, -S.z, S.y).
//                    So +U.X is screen right, the camera sits at +U.Y looking toward -U.Y.
//   Quaternion:      q_U = (q.x, -q.z, q.y, q.w)
//   Scale:           (s.x, s.z, s.y)
//   Yaw only:        FRotator(Pitch 0, Yaw -theta, Roll 0); at theta = 0 an asset faces the camera.
//
// Every S value in the shell uses the small types below (FSunturnVecS ...) so that S and U
// numbers can never be mixed by accident: there is no implicit conversion between them.
// The portable core has the same helpers (st::to_ue_*), unit-tested; these mirror them.
#pragma once

#include "CoreMinimal.h"

#include <cmath>

// A position, direction or scale in scene space S (metres).
struct FSunturnVecS
{
	float X = 0.0f;
	float Y = 0.0f;
	float Z = 0.0f;

	FSunturnVecS() = default;
	FSunturnVecS(float InX, float InY, float InZ) : X(InX), Y(InY), Z(InZ) {}
};

// A rotation in scene space S (unit quaternion x, y, z, w).
struct FSunturnQuatS
{
	float X = 0.0f;
	float Y = 0.0f;
	float Z = 0.0f;
	float W = 1.0f;

	FSunturnQuatS() = default;
	FSunturnQuatS(float InX, float InY, float InZ, float InW) : X(InX), Y(InY), Z(InZ), W(InW) {}
};

// A full placement in scene space S.
struct FSunturnXformS
{
	FSunturnVecS Pos;
	FSunturnQuatS Rot;
	FSunturnVecS Scale = FSunturnVecS(1.0f, 1.0f, 1.0f);
};

namespace SunturnSpace
{
	// ---- S -> U ----

	// Position: metres in S -> centimetres in U.
	inline FVector Position(const FSunturnVecS& S)
	{
		return FVector(100.0 * double(S.X), -100.0 * double(S.Z), 100.0 * double(S.Y));
	}

	// Direction (no 100x scaling). Use for light directions and look vectors.
	inline FVector Direction(const FSunturnVecS& S)
	{
		return FVector(double(S.X), -double(S.Z), double(S.Y));
	}

	// Scale factors (unit-less): (s.x, s.z, s.y).
	inline FVector Scale(const FSunturnVecS& S)
	{
		return FVector(double(S.X), double(S.Z), double(S.Y));
	}

	// Rotation: q_U = (q.x, -q.z, q.y, q.w). The basis change has determinant +1, so the
	// rotation angle is unchanged and only the axis is remapped.
	inline FQuat Rotation(const FSunturnQuatS& Q)
	{
		FQuat Result(double(Q.X), -double(Q.Z), double(Q.Y), double(Q.W));
		Result.Normalize();
		return Result;
	}

	// Yaw-only rotation (degrees, +theta turns the front toward screen right).
	inline FRotator YawRotator(float YawDeg)
	{
		return FRotator(0.0, -double(YawDeg), 0.0);
	}

	inline FTransform Transform(const FSunturnXformS& X)
	{
		return FTransform(Rotation(X.Rot), Position(X.Pos), Scale(X.Scale));
	}

	// ---- helpers that stay in S (plain maths, no engine calls) ----

	// The S quaternion of a yaw of YawDeg degrees about +Y. Positive yaw turns the front (-Z)
	// toward +X, which is a rotation of -YawDeg in the usual right-hand formula.
	inline FSunturnQuatS YawQuat(float YawDeg)
	{
		const float HalfRad = -0.5f * YawDeg * 3.14159265f / 180.0f;
		return FSunturnQuatS(0.0f, std::sin(HalfRad), 0.0f, std::cos(HalfRad));
	}

	// v' = q v q* (q must be unit length).
	inline FSunturnVecS Rotate(const FSunturnQuatS& Q, const FSunturnVecS& V)
	{
		// t = 2 * cross(q.xyz, v); v' = v + w * t + cross(q.xyz, t)
		const float Tx = 2.0f * (Q.Y * V.Z - Q.Z * V.Y);
		const float Ty = 2.0f * (Q.Z * V.X - Q.X * V.Z);
		const float Tz = 2.0f * (Q.X * V.Y - Q.Y * V.X);
		return FSunturnVecS(
			V.X + Q.W * Tx + (Q.Y * Tz - Q.Z * Ty),
			V.Y + Q.W * Ty + (Q.Z * Tx - Q.X * Tz),
			V.Z + Q.W * Tz + (Q.X * Ty - Q.Y * Tx));
	}

	inline FSunturnVecS Normalized(const FSunturnVecS& V)
	{
		const float Len = std::sqrt(V.X * V.X + V.Y * V.Y + V.Z * V.Z);
		if (Len < 1e-6f)
		{
			return FSunturnVecS(0.0f, 1.0f, 0.0f);
		}
		return FSunturnVecS(V.X / Len, V.Y / Len, V.Z / Len);
	}

	// ---- field of view ----

	// The core gives a VERTICAL field of view. UCameraComponent::FieldOfView is HORIZONTAL.
	// hfov = 2 * atan(tan(vfov / 2) * aspect). 24.7 deg vertical at 16:9 -> 42.536 deg.
	inline float HorizontalFovDeg(float VerticalFovDeg, double Aspect)
	{
		const double SafeAspect = (Aspect > 0.1 && Aspect < 10.0) ? Aspect : (16.0 / 9.0);
		const double HalfV = 0.5 * double(VerticalFovDeg) * 3.14159265358979 / 180.0;
		const double HalfH = std::atan(std::tan(HalfV) * SafeAspect);
		return static_cast<float>(2.0 * HalfH * 180.0 / 3.14159265358979);
	}
}
