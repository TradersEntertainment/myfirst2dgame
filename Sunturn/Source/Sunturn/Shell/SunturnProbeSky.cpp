// SunturnProbeSky.cpp - see SunturnProbeSky.h.
#include "Shell/SunturnProbeSky.h"

#include "CoreMinimal.h"

#include "Shell/SunturnSpace.h"

#include <cmath>

namespace
{
	// One number per channel per mood key. Colours are linear RGB.
	enum EChannel
	{
		ChSunLux, ChMoonLux, ChSunR, ChSunG, ChSunB,
		ChSkyLight, ChSkyTintR, ChSkyTintG, ChSkyTintB,
		ChFogDensity, ChFogFalloff, ChFogR, ChFogG, ChFogB, ChFogVolumetric,
		ChCloud, ChStars, ChExposureBias, ChTemperature, ChSaturation, ChContrast,
		ChShadowR, ChShadowG, ChShadowB, ChHighR, ChHighG, ChHighB,
		ChBloom, ChVignette, ChGrain, ChLamp,
		ChCount
	};

	struct FMoodKey
	{
		float Hour;
		const TCHAR* Name;     // English: F1 overlay / diagnostics only
		const TCHAR* NameTr;   // Turkish, lower case: what the player sees on the dial
		float V[ChCount];
	};

	// Hours must be ascending in [0, 24); the table wraps around midnight.
	// Exposure bias (EV, positive = brighter) is applied AFTER the auto-exposure clamp of the sky
	// rig (EV100 -0.5 .. 4). Night and blue hour are therefore NOT brightened: the clamp alone
	// keeps them dark but readable, and the lanterns dominate (ART_DIRECTION). A positive night
	// bias would lift night back to almost daytime brightness.
	//            sun   moon  sunR  sunG  sunB  sky   tintR tintG tintB fogD   fogF  fogR  fogG  fogB  vol   cloud stars bias  tempK   sat   con   shR   shG   shB   hiR   hiG   hiB   bloom vign  grain lamp
	const FMoodKey MoodKeys[] = {
		{ 0.0f, TEXT("night"), TEXT("gece"),
			{ 0.0f, 0.25f, 1.0f, 0.6f, 0.4f, 1.8f, 0.60f, 0.70f, 1.00f, 0.025f, 0.20f, 0.010f, 0.015f, 0.035f, 0.35f, 0.25f, 1.0f, -0.3f, 6000.0f, 0.85f, 1.00f, 0.000f, 0.004f, 0.020f, 0.00f, 0.00f, 0.00f, 0.60f, 0.35f, 0.08f, 1.0f } },
		{ 4.6f, TEXT("blue hour"), TEXT("mavi saat"),
			{ 0.0f, 0.15f, 1.0f, 0.6f, 0.4f, 1.6f, 0.65f, 0.75f, 1.00f, 0.030f, 0.22f, 0.050f, 0.080f, 0.170f, 0.40f, 0.30f, 0.5f, 0.0f, 6200.0f, 0.95f, 1.00f, 0.004f, 0.004f, 0.018f, 0.00f, 0.00f, 0.00f, 0.55f, 0.32f, 0.06f, 1.0f } },
		{ 5.7f, TEXT("dawn"), TEXT("\u015Fafak"),
			{ 1.5f, 0.03f, 1.0f, 0.62f, 0.42f, 1.2f, 1.00f, 0.85f, 0.88f, 0.050f, 0.35f, 0.420f, 0.380f, 0.450f, 0.60f, 0.30f, 0.1f, 0.2f, 6900.0f, 1.05f, 1.00f, 0.010f, 0.000f, 0.020f, 0.02f, 0.01f, 0.00f, 0.50f, 0.30f, 0.05f, 0.5f } },
		{ 8.0f, TEXT("morning"), TEXT("sabah"),
			{ 6.0f, 0.0f, 1.0f, 0.90f, 0.78f, 1.0f, 1.00f, 0.98f, 1.00f, 0.030f, 0.25f, 0.400f, 0.450f, 0.550f, 0.40f, 0.30f, 0.0f, 0.0f, 6600.0f, 1.05f, 1.02f, 0.010f, 0.000f, 0.020f, 0.01f, 0.005f, 0.00f, 0.40f, 0.28f, 0.05f, 0.0f } },
		{ 12.5f, TEXT("noon"), TEXT("\u00F6\u011Fle"),
			{ 10.0f, 0.0f, 1.0f, 0.97f, 0.92f, 1.0f, 1.00f, 1.00f, 1.00f, 0.015f, 0.20f, 0.450f, 0.550f, 0.700f, 0.20f, 0.35f, 0.0f, -0.2f, 6500.0f, 1.00f, 1.03f, 0.008f, 0.000f, 0.020f, 0.00f, 0.00f, 0.00f, 0.35f, 0.25f, 0.04f, 0.0f } },
		{ 16.8f, TEXT("golden hour"), TEXT("alt\u0131n saat"),
			{ 4.0f, 0.0f, 1.0f, 0.72f, 0.42f, 1.0f, 1.00f, 0.92f, 0.85f, 0.025f, 0.22f, 0.550f, 0.420f, 0.300f, 0.50f, 0.30f, 0.0f, 0.0f, 7200.0f, 1.12f, 1.04f, 0.012f, 0.000f, 0.022f, 0.03f, 0.015f, 0.00f, 0.45f, 0.30f, 0.05f, 0.1f } },
		{ 18.3f, TEXT("dusk"), TEXT("alacakaranl\u0131k"),
			{ 1.2f, 0.03f, 1.0f, 0.50f, 0.32f, 1.2f, 0.95f, 0.80f, 0.85f, 0.030f, 0.25f, 0.400f, 0.250f, 0.250f, 0.60f, 0.30f, 0.1f, 0.2f, 7000.0f, 1.10f, 1.02f, 0.012f, 0.000f, 0.025f, 0.02f, 0.01f, 0.00f, 0.50f, 0.32f, 0.06f, 0.7f } },
		{ 19.2f, TEXT("blue hour"), TEXT("mavi saat"),
			{ 0.0f, 0.12f, 1.0f, 0.5f, 0.3f, 1.6f, 0.65f, 0.75f, 1.00f, 0.030f, 0.22f, 0.060f, 0.090f, 0.180f, 0.40f, 0.30f, 0.4f, 0.0f, 6200.0f, 0.95f, 1.00f, 0.004f, 0.004f, 0.018f, 0.00f, 0.00f, 0.00f, 0.55f, 0.32f, 0.06f, 1.0f } },
		{ 21.0f, TEXT("night"), TEXT("gece"),
			{ 0.0f, 0.25f, 1.0f, 0.6f, 0.4f, 1.8f, 0.60f, 0.70f, 1.00f, 0.025f, 0.20f, 0.010f, 0.015f, 0.035f, 0.35f, 0.25f, 1.0f, -0.3f, 6000.0f, 0.85f, 1.00f, 0.000f, 0.004f, 0.020f, 0.00f, 0.00f, 0.00f, 0.60f, 0.35f, 0.08f, 1.0f } },
	};

	const int32 NumKeys = int32(sizeof(MoodKeys) / sizeof(MoodKeys[0]));

	// Key index with wrap-around (works for negative i too).
	int32 WrapIndex(int32 I)
	{
		return ((I % NumKeys) + NumKeys) % NumKeys;
	}

	// The hour of key I on an unrolled time line (key NumKeys is key 0 of the next day).
	float UnrolledHour(int32 I)
	{
		const int32 Day = (I >= 0) ? (I / NumKeys) : -((-I + NumKeys - 1) / NumKeys);
		return MoodKeys[WrapIndex(I)].Hour + 24.0f * float(Day);
	}

	float KeyValue(int32 I, int32 Channel)
	{
		return MoodKeys[WrapIndex(I)].V[Channel];
	}

	// Slope of segment I -> I+1.
	float Secant(int32 I, int32 Channel)
	{
		const float Span = UnrolledHour(I + 1) - UnrolledHour(I);
		return (KeyValue(I + 1, Channel) - KeyValue(I, Channel)) / FMath::Max(Span, 1e-4f);
	}

	// Monotone tangent at key I (Fritsch-Butland / Brodlie): zero at local extrema, so the
	// curve never overshoots a key value (no negative lux, no exposure wobble).
	float Tangent(int32 I, int32 Channel)
	{
		const float D0 = Secant(I - 1, Channel);
		const float D1 = Secant(I, Channel);
		if (D0 * D1 <= 0.0f)
		{
			return 0.0f;
		}
		const float H0 = UnrolledHour(I) - UnrolledHour(I - 1);
		const float H1 = UnrolledHour(I + 1) - UnrolledHour(I);
		const float W1 = 2.0f * H1 + H0;
		const float W2 = H1 + 2.0f * H0;
		return (W1 + W2) / (W1 / D0 + W2 / D1);
	}

	// Segment index K (0..NumKeys-1, unrolled) whose span contains Hour.
	int32 FindSegment(float Hour)
	{
		int32 Found = NumKeys - 1;   // after the last key: segment last -> first of next day
		for (int32 K = 0; K < NumKeys; ++K)
		{
			if (Hour >= MoodKeys[K].Hour)
			{
				Found = K;
			}
		}
		if (Hour < MoodKeys[0].Hour)
		{
			Found = -1;   // before the first key: the segment from yesterday's last key
		}
		return Found;
	}

	float Evaluate1(float Hour, int32 Segment, int32 Channel)
	{
		const float H0 = UnrolledHour(Segment);
		const float H1 = UnrolledHour(Segment + 1);
		const float Span = FMath::Max(H1 - H0, 1e-4f);
		float LocalHour = Hour;
		if (LocalHour < H0)
		{
			LocalHour += 24.0f;
		}
		const float T = FMath::Clamp((LocalHour - H0) / Span, 0.0f, 1.0f);
		const float T2 = T * T;
		const float T3 = T2 * T;
		const float P0 = KeyValue(Segment, Channel);
		const float P1 = KeyValue(Segment + 1, Channel);
		const float M0 = Tangent(Segment, Channel) * Span;
		const float M1 = Tangent(Segment + 1, Channel) * Span;
		return (2.0f * T3 - 3.0f * T2 + 1.0f) * P0 + (T3 - 2.0f * T2 + T) * M0 +
			(-2.0f * T3 + 3.0f * T2) * P1 + (T3 - T2) * M1;
	}

	float SmoothStep01(float Edge0, float Edge1, float X)
	{
		const float T = FMath::Clamp((X - Edge0) / (Edge1 - Edge0), 0.0f, 1.0f);
		return T * T * (3.0f - 2.0f * T);
	}
}

namespace SunturnProbeSky
{
	void Evaluate(float Hour, FSunturnSkyState& OutSky, float& OutLamp, float& OutDaylight)
	{
		float H = std::fmod(Hour, 24.0f);
		if (H < 0.0f)
		{
			H += 24.0f;
		}
		const int32 Segment = FindSegment(H);
		float V[ChCount];
		for (int32 Channel = 0; Channel < ChCount; ++Channel)
		{
			V[Channel] = Evaluate1(H, Segment, Channel);
		}

		// ---- sun and moon on a tilted arc ----
		// Sunrise 06:00 at screen-left, noon high, sunset 18:00 at screen-right. The constant +Z
		// part puts the sun a little BEHIND the scene, so shadows fall along the path and
		// slightly toward the camera (TECH_SPEC 7). The moon runs the opposite arc.
		const float Theta = (H - 6.0f) / 12.0f * 3.14159265f;
		const FSunturnVecS SunDir = SunturnSpace::Normalized(FSunturnVecS(-std::cos(Theta), 0.9f * std::sin(Theta), 0.42f));
		const FSunturnVecS MoonDir = SunturnSpace::Normalized(FSunturnVecS(std::cos(Theta), -0.9f * std::sin(Theta), 0.42f));
		const float SunElevation = std::asin(FMath::Clamp(SunDir.Y, -1.0f, 1.0f)) * 180.0f / 3.14159265f;
		const float MoonElevation = std::asin(FMath::Clamp(MoonDir.Y, -1.0f, 1.0f)) * 180.0f / 3.14159265f;

		OutSky = FSunturnSkyState();
		OutSky.Hour = H;
		OutSky.SunDir = SunDir;
		OutSky.SunElevationDeg = SunElevation;
		// Never light the ground from below the horizon.
		OutSky.SunLux = FMath::Max(0.0f, V[ChSunLux]) * SmoothStep01(-2.0f, 3.0f, SunElevation);
		OutSky.SunColor = FLinearColor(V[ChSunR], V[ChSunG], V[ChSunB]);
		OutSky.SunDiscScale = 1.0f;
		OutSky.MoonDir = MoonDir;
		OutSky.MoonElevationDeg = MoonElevation;
		OutSky.MoonLux = FMath::Max(0.0f, V[ChMoonLux]) * SmoothStep01(-2.0f, 3.0f, MoonElevation);
		OutSky.MoonColor = FLinearColor(0.62f, 0.72f, 1.0f);
		OutSky.MoonPhase = 0.5f;
		OutSky.SkyLightIntensity = FMath::Max(0.0f, V[ChSkyLight]);
		OutSky.SkyLightTint = FLinearColor(V[ChSkyTintR], V[ChSkyTintG], V[ChSkyTintB]);
		OutSky.ZenithColor = FLinearColor(V[ChFogR] * 0.6f, V[ChFogG] * 0.7f, V[ChFogB]);
		OutSky.HorizonColor = FLinearColor(V[ChFogR], V[ChFogG], V[ChFogB]);
		OutSky.FogDensity = FMath::Max(0.0f, V[ChFogDensity]);
		OutSky.FogHeightFalloff = FMath::Max(0.01f, V[ChFogFalloff]);
		OutSky.FogBaseHeightM = 0.0f;
		OutSky.FogStartM = 2.0f;
		OutSky.FogColor = FLinearColor(FMath::Max(0.0f, V[ChFogR]), FMath::Max(0.0f, V[ChFogG]), FMath::Max(0.0f, V[ChFogB]));
		OutSky.FogVolumetric = FMath::Clamp(V[ChFogVolumetric], 0.0f, 1.0f);
		OutSky.FogAlbedo = FLinearColor(0.9f, 0.9f, 0.95f);
		OutSky.CloudCoverage = FMath::Clamp(V[ChCloud], 0.0f, 1.0f);
		OutSky.StarVisibility = FMath::Clamp(V[ChStars], 0.0f, 1.0f);
		OutSky.ExposureBiasEv = V[ChExposureBias];
		OutSky.GradeTemperatureK = V[ChTemperature];
		OutSky.GradeTint = 0.0f;
		OutSky.GradeSaturation = V[ChSaturation];
		OutSky.GradeContrast = V[ChContrast];
		OutSky.GradeGain = FLinearColor(1.0f, 1.0f, 1.0f);
		OutSky.GradeShadowTint = FLinearColor(V[ChShadowR], V[ChShadowG], V[ChShadowB]);
		OutSky.GradeHighlightTint = FLinearColor(V[ChHighR], V[ChHighG], V[ChHighB]);
		OutSky.BloomIntensity = FMath::Max(0.0f, V[ChBloom]);
		OutSky.BloomThreshold = -1.0f;   // physically based bloom (no threshold)
		OutSky.Vignette = FMath::Clamp(V[ChVignette], 0.0f, 1.0f);
		OutSky.Grain = FMath::Clamp(V[ChGrain], 0.0f, 1.0f);
		OutSky.Wind = FSunturnVecS(1.5f, 0.0f, 0.0f);

		OutLamp = FMath::Clamp(V[ChLamp], 0.0f, 1.0f);
		OutDaylight = SmoothStep01(-6.0f, 8.0f, SunElevation);
	}

	const TCHAR* MoodName(float Hour)
	{
		float H = std::fmod(Hour, 24.0f);
		if (H < 0.0f)
		{
			H += 24.0f;
		}
		const int32 Segment = FindSegment(H);
		return MoodKeys[WrapIndex(Segment)].Name;
	}

	const TCHAR* MoodNameTr(float Hour)
	{
		float H = std::fmod(Hour, 24.0f);
		if (H < 0.0f)
		{
			H += 24.0f;
		}
		const int32 Segment = FindSegment(H);
		return MoodKeys[WrapIndex(Segment)].NameTr;
	}
}
