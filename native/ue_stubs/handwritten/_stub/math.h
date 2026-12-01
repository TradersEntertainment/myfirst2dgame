// _stub/math.h - core math types (handwritten; members limited to the facts entries FVector,
// FVector2D, FRotator, FQuat, FTransform, FLinearColor, FColor, FVector4, FBoxSphereBounds,
// FIntPoint, FMatrix, FRotationMatrix and FMath in docs/ue_api_facts.json; the Round 7 additions are marked).
// UE5 large-world types are double; FLinearColor is float.
// FVector2f / FVector3f are not in the facts and are therefore not declared at all.
//
// PC rounds 9 and 11 (marked "round 9" / "round 11"): members the PC-written shell code calls and the real
// build compiled. The PC reports quote no engine declaration for them, so each is declared in the ONE call
// form that compiled (facts: "VERIFIED call form"): no default argument, no further overload. The v1.0 sprint
// (2026-12-01, commit a7e4c95, marked "v1.0") added more of the same kind, with FIntPoint, FMatrix and
// FRotationMatrix.
#pragma once

#include "_stub/base.h"
#include "_stub/string.h"

struct FRotator;
struct FQuat;
struct FColor;

struct FVector
{
	double X;
	double Y;
	double Z;

	FVector();   // v1.0 (SunturnBody.cpp:205): components uninitialised - assign before reading
	FVector(double InX, double InY, double InZ);
	explicit FVector(double InF);   // Round 7 (KNOWN): uniform, e.g. FVector(double(Scale))
	static const FVector ZeroVector;
	static const FVector OneVector;
	static const FVector XAxisVector;   // v1.0 (SunturnBody.cpp:1158)
	static const FVector YAxisVector;   // Round 7 (KNOWN)
	static const FVector ZAxisVector;   // Round 7 (KNOWN)
	bool IsNearlyZero() const;          // v1.0 (SunturnBody.cpp:199): no tolerance argument in the facts
	static FVector CrossProduct(const FVector& A, const FVector& B);   // v1.0 (SunturnBody.cpp:227)
	static double DotProduct(const FVector& A, const FVector& B);      // v1.0 (SunturnBody.cpp:1149)
	FRotator Rotation() const;
	FVector GetSafeNormal(double Tolerance = stub_def<double>()) const;
	FString ToString() const;
	double Size() const;
	FVector operator+(const FVector& V) const;
	FVector operator-(const FVector& V) const;
	FVector operator-() const;
	FVector operator*(double Scale) const;
};

// v1.0 (SunturnBody.cpp:235): 0.5 * (A + B). A double scale on the left only (stub_detail::exactly<double>); the
// engine's is believed to be a template over any arithmetic type, which no real build has shown.
template <stub_detail::exactly<double> T>
FVector operator*(T Scale, const FVector& V);

struct FVector2D
{
	double X;
	double Y;

	FVector2D();  // components uninitialised
	FVector2D(double InX, double InY);
	static const FVector2D UnitVector;
	FVector2D operator+(const FVector2D& V) const;
	FVector2D operator-(const FVector2D& V) const;
};

struct FRotator
{
	double Pitch;
	double Yaw;
	double Roll;

	FRotator(double InPitch, double InYaw, double InRoll);
	FQuat Quaternion() const;
	FString ToString() const;   // round 11 (SunturnSkelTest.cpp:220): for logging
};

struct FQuat
{
	double X;
	double Y;
	double Z;
	double W;

	FQuat(double InX, double InY, double InZ, double InW);
	FQuat(FVector Axis, double AngleRad);   // Round 7 (KNOWN): axis-angle, radians
	static const FQuat Identity;
	FQuat operator*(const FQuat& Q) const;  // Round 7 (KNOWN)
	void Normalize(double Tolerance = stub_def<double>());
	FRotator Rotator() const;
	FQuat GetNormalized() const;            // round 11 (SunturnSkelTest.cpp:143): no tolerance argument in the facts
	FVector RotateVector(FVector V) const;  // round 11 (SunturnSkelTest.cpp:263)
	FQuat Inverse() const;                  // v1.0 (SunturnBody.cpp:1095)
	void ToAxisAndAngle(FVector& Axis, float& Angle) const;   // v1.0 (SunturnBody.cpp:207): the float angle only
	static FQuat FindBetweenNormals(const FVector& Normal1, const FVector& Normal2);   // v1.0 (SunturnBody.cpp:204)
	static FQuat FastLerp(const FQuat& A, const FQuat& B, const double Alpha);        // v1.0 (SunturnBody.cpp:310)
};

struct FTransform
{
public:
	FTransform(const FQuat& InRotation, const FVector& InTranslation, const FVector& InScale3D = stub_def<FVector>());
	FTransform(const FRotator& InRotation, const FVector& InTranslation, const FVector& InScale3D = stub_def<FVector>());
	static const FTransform Identity;
	FVector GetLocation() const;
	FQuat GetRotation() const;
	void SetRotation(const FQuat& NewRotation);   // Round 7 (KNOWN)
	// round 11 (SunturnSkelTest.cpp:194, :220, :282). A * B applies A first: component = Local * ParentComp,
	// local = Comp.GetRelativeTransform(ParentComp). Products with an FQuat or a scalar are not in the facts.
	FTransform operator*(const FTransform& Other) const;
	FVector GetScale3D() const;
	FTransform GetRelativeTransform(const FTransform& Other) const;
	void SetLocation(const FVector& Origin);   // v1.0 (SunturnBody.cpp:116)
	void NormalizeRotation();                  // v1.0 (SunturnBody.cpp:535)

protected:
	// Facts: "Private-ish in C++: use GetRotation()/SetRotation()" (protected in the engine).
	FQuat Rotation;
	FVector Translation;
	FVector Scale3D;
};

struct FColor
{
	uint8 R;
	uint8 G;
	uint8 B;
	uint8 A;

	FColor();  // channels uninitialised
	FColor(uint8 InR, uint8 InG, uint8 InB, uint8 InA = 255);
};

struct FLinearColor
{
	float R;
	float G;
	float B;
	float A;

	FLinearColor();  // round 9 (SunturnProbeKf1.cpp:281): components uninitialised - assign before reading
	FLinearColor(float InR, float InG, float InB, float InA = 1.0f);
	explicit FLinearColor(const FColor& Color);
	FColor ToFColor(const bool bSRGB) const;
	bool Equals(const FLinearColor& ColorB) const;   // round 9 (SunturnSkyRig.cpp:244): no tolerance argument in the facts
	static FLinearColor MakeFromColorTemperature(float Temp);
	static const FLinearColor White;
};

// FIntPoint (Math/IntPoint.h through CoreMinimal.h; UE5: TIntPoint<int32>). v1.0 (SunturnDirector.cpp:745-746): the
// settings screen's resolution. Only the facts' members: no default constructor, no operator==.
struct FIntPoint
{
	int32 X;
	int32 Y;

	FIntPoint(int32 InX, int32 InY);
	bool operator!=(const FIntPoint& Other) const;
};

// FMatrix (Math/Matrix.h) and FRotationMatrix (Math/RotationMatrix.h), both through CoreMinimal.h (UE5: TMatrix<double>
// and TRotationMatrix<double>). v1.0 (SunturnBody.cpp:1159): FRotationMatrix::MakeFromZX(Z, X).ToQuat(). No
// constructor is in the facts, so neither can be built here except as MakeFromZX's result.
struct FMatrix
{
	FQuat ToQuat() const;

protected:
	FMatrix() = default;
};

struct FRotationMatrix : public FMatrix
{
	static FMatrix MakeFromZX(FVector const& ZAxis, FVector const& XAxis);

protected:
	FRotationMatrix() = default;
};

struct FVector4
{
	FVector4(double InX, double InY, double InZ, double InW);
};

struct FBoxSphereBounds
{
	FVector Origin;
	FVector BoxExtent;
	double SphereRadius;
};

#define UE_PI (3.1415926535897932)
// v1.0 (KNOWN): PI compiled on 5.8.4 (SunturnProbeSeams.cpp:290 and two more); its type is from memory - the old name
// of UE_PI, a float literal in the engine (the double UE_PI above is the stub's stricter model, unused by the shell).
#define PI (3.1415926535897932f)

struct FMath
{
	template <class T>
	static T Clamp(const T X, const T Min, const T Max);
	template <class T, class U>
	static T Lerp(const T& A, const T& B, const U& Alpha);
	template <class T>
	static T Min(const T A, const T B);
	template <class T>
	static T Max(const T A, const T B);
	// round 9 (SunturnProbeKf1.cpp:50): FMath::Max3(float, float, float) is the only form a real build compiled.
	// Exactly three float arguments: no implicit conversion, no mixed types (stub_detail::exactly).
	template <stub_detail::exactly<float> T>
	static float Max3(const T A, const T B, const T C);
	template <class T>
	static T Abs(const T A);
	static float Sin(float Value);
	static float Cos(float Value);
	static float Tan(float Value);
	static float Atan(float Value);
	static float Sqrt(float Value);
	// round 11 (SunturnSkelTest.cpp:535): FMath::Fmod(float, float) is the only form a real build compiled.
	template <stub_detail::exactly<float> T>
	static float Fmod(const T X, const T Y);
	// v1.0 (2026-12-01, commit a7e4c95): the call forms the sprint compiled, each with exactly the argument types it
	// used. RoundToInt(float) -> int32 (SunturnUserSettings.cpp:42; a double overload is believed to return int64 and
	// is not declared); FInterpTo / FInterpConstantTo with four floats (SunturnBody.cpp:827, :667); IsNearlyEqual with
	// two floats and no tolerance (SunturnAudio.cpp:119); Fmod with two doubles (SunturnBody.cpp:513), beside the
	// float form of round 11 - a mix of the two types matches neither.
	template <stub_detail::exactly<double> T>
	static double Fmod(const T X, const T Y);
	template <stub_detail::exactly<float> T>
	static int32 RoundToInt(const T F);
	template <stub_detail::exactly<float> T>
	static float FInterpTo(const T Current, const T Target, const T DeltaTime, const T InterpSpeed);
	template <stub_detail::exactly<float> T>
	static float FInterpConstantTo(const T Current, const T Target, const T DeltaTime, const T InterpSpeed);
	static FVector VInterpTo(const FVector& Current, const FVector& Target, float DeltaTime, float InterpSpeed);  // :1087
	template <stub_detail::exactly<float> T>
	static bool IsNearlyEqual(const T A, const T B);
	template <class T>
	static T DegreesToRadians(T const& DegVal);
	template <class T>
	static T RadiansToDegrees(T const& RadVal);
	static bool IsNaN(float A);
	static bool IsFinite(float A);
};
