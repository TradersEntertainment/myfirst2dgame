// _stub/math.h - core math types (handwritten; members limited to the facts entries FVector,
// FVector2D, FRotator, FQuat, FTransform, FLinearColor, FColor, FVector4, FBoxSphereBounds and
// FMath in docs/ue_api_facts.json; the Round 7 additions are marked). UE5 large-world types are double; FLinearColor is float.
// FVector2f / FVector3f are not in the facts and are therefore not declared at all.
//
// PC rounds 9 and 11 (marked "round 9" / "round 11"): members the PC-written shell code calls and the real
// build compiled. The PC reports quote no engine declaration for them, so each is declared in the ONE call
// form that compiled (facts: "VERIFIED call form"): no default argument, no further overload.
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

	FVector(double InX, double InY, double InZ);
	explicit FVector(double InF);   // Round 7 (KNOWN): uniform, e.g. FVector(double(Scale))
	static const FVector ZeroVector;
	static const FVector OneVector;
	static const FVector YAxisVector;   // Round 7 (KNOWN)
	static const FVector ZAxisVector;   // Round 7 (KNOWN)
	FRotator Rotation() const;
	FVector GetSafeNormal(double Tolerance = stub_def<double>()) const;
	FString ToString() const;
	double Size() const;
	FVector operator+(const FVector& V) const;
	FVector operator-(const FVector& V) const;
	FVector operator-() const;
	FVector operator*(double Scale) const;
};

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
	template <class T>
	static T DegreesToRadians(T const& DegVal);
	template <class T>
	static T RadiansToDegrees(T const& RadVal);
	static bool IsNaN(float A);
	static bool IsFinite(float A);
};
