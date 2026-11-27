// SunturnSkyRig.cpp - see SunturnSkyRig.h.
#include "Shell/SunturnSkyRig.h"

#include "CoreMinimal.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/EngineTypes.h"
#include "Engine/Scene.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "UObject/UObjectGlobals.h"

#include "Shell/SunturnAssetLibrary.h"
#include "Shell/SunturnDiagnostics.h"
#include "Shell/SunturnSpace.h"

namespace
{
	// Auto exposure clamp in EV100 (needs r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange,
	// set in DefaultEngine.ini). Noon at 10 lux is about EV100 3.7, a lantern-lit night about -2.
	// The clamp is deliberately narrow: night stays darker than day but never goes black, and a
	// 4x error in absolute light levels cannot blow the picture out (TECH_SPEC 7).
	const float ExposureMinEv100 = -0.5f;
	const float ExposureMaxEv100 = 4.0f;

	// Engine content path of the default volumetric cloud material. Not guaranteed (UNSURE in
	// docs/UE_API_FACTS.md); when it does not load the rig simply has no clouds.
	const TCHAR* const DefaultCloudMaterialPath =
		TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst");

	// Twilight: Unreal's sky atmosphere only glows after sunset if the sun light keeps some
	// intensity while it is below the horizon. The planet itself blocks that light from the
	// ground (atmospheric transmittance is zero through the planet), so this lights the SKY only.
	// The core's SunLux (0 at blue hour, TECH_SPEC 7) stays what the scene receives.
	const float TwilightSkyLux = 2.5f;

	float SmoothStep01(float Edge0, float Edge1, float X)
	{
		const float T = FMath::Clamp((X - Edge0) / (Edge1 - Edge0), 0.0f, 1.0f);
		return T * T * (3.0f - 2.0f * T);
	}

	FVector4 Uniform4(float Overall)
	{
		return FVector4(1.0, 1.0, 1.0, double(Overall));
	}

	// The sun's and moon's share of the volumetric fog: derived from FogVolumetric unless a fixed look sets it.
	float DirectionalVolumetric(const FSunturnSkyState& Sky)
	{
		return (Sky.DirectionalVolumetric >= 0.0f) ? FMath::Min(Sky.DirectionalVolumetric, 16.0f)
			: 2.0f * FMath::Clamp(Sky.FogVolumetric, 0.0f, 1.0f);
	}
}

void USunturnSkyRig::Create(AActor* InHost, USceneComponent* InAttachParent, USunturnAssetLibrary* InLibrary,
	FSunturnDiagnostics* InDiagnostics, bool bSafeMode)
{
	Host = InHost;
	Diag = InDiagnostics;
	if (InHost == nullptr || InAttachParent == nullptr)
	{
		return;
	}

	// ---- sun: directional light, atmosphere light 0 ----
	SunLight = NewObject<UDirectionalLightComponent>(InHost);
	if (SunLight != nullptr)
	{
		SunLight->SetMobility(EComponentMobility::Movable);
		SunLight->SetupAttachment(InAttachParent);
		SunLight->SetAtmosphereSunLight(true);    // without this the sky atmosphere stays black
		SunLight->SetAtmosphereSunLightIndex(0);
		SunLight->SetLightSourceAngle(0.6f);      // degrees; slightly soft shadows
		SunLight->SetCastShadows(true);
		SunLight->SetEnableLightShaftBloom(false); // art direction: bloom on practical lights only
		// Forward shading / translucency / volumetric fog use ONE directional light. With two lit
		// directional lights of equal priority the engine prints a warning on screen every frame
		// at twilight (LightGridInjection.cpp). The sun wins; the moon keeps the default 0.
		SunLight->SetForwardShadingPriority(1);
		SunLight->SetIntensity(10.0f);
		SunLight->RegisterComponent();
	}

	// ---- moon: second directional light, atmosphere light 1 ----
	MoonLight = NewObject<UDirectionalLightComponent>(InHost);
	if (MoonLight != nullptr)
	{
		MoonLight->SetMobility(EComponentMobility::Movable);
		MoonLight->SetupAttachment(InAttachParent);
		MoonLight->SetAtmosphereSunLight(true);
		MoonLight->SetAtmosphereSunLightIndex(1);
		MoonLight->SetLightSourceAngle(0.55f);
		MoonLight->SetCastShadows(true);
		MoonLight->SetEnableLightShaftBloom(false);
		MoonLight->SetAtmosphereSunDiskColorScale(FLinearColor(0.35f, 0.4f, 0.5f));
		MoonLight->SetIntensity(0.0f);
		MoonLight->RegisterComponent();
	}

	// ---- sky atmosphere ----
	Atmosphere = NewObject<USkyAtmosphereComponent>(InHost);
	if (Atmosphere != nullptr)
	{
		Atmosphere->SetMobility(EComponentMobility::Movable);
		Atmosphere->SetupAttachment(InAttachParent);
		Atmosphere->RegisterComponent();
	}

	// ---- sky light: captures the sky in real time (fields set BEFORE registering) ----
	SkyLight = NewObject<USkyLightComponent>(InHost);
	if (SkyLight != nullptr)
	{
		SkyLight->SetMobility(EComponentMobility::Movable);
		SkyLight->SetupAttachment(InAttachParent);
		// SourceType is already SLS_CapturedScene by default (captures the scene's sky), so it is
		// not written here. Real-time capture follows the sky atmosphere as the hour turns.
		SkyLight->SetRealTimeCapture(true);
		SkyLight->RegisterComponent();
	}

	// ---- height fog with volumetric fog ----
	Fog = NewObject<UExponentialHeightFogComponent>(InHost);
	if (Fog != nullptr)
	{
		Fog->SetMobility(EComponentMobility::Movable);
		Fog->SetupAttachment(InAttachParent);
		Fog->SetVolumetricFog(true);
		Fog->RegisterComponent();
	}

	// ---- optional volumetric clouds ----
	if (bSafeMode)
	{
		if (Diag != nullptr)
		{
			Diag->Info(TEXT("safe mode: volumetric clouds and enhancement layers disabled"));
		}
	}
	else
	{
		CloudMaterial = LoadObject<UMaterialInterface>(nullptr, DefaultCloudMaterialPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (CloudMaterial != nullptr)
		{
			Cloud = NewObject<UVolumetricCloudComponent>(InHost);
			if (Cloud != nullptr)
			{
				Cloud->SetMobility(EComponentMobility::Movable);
				Cloud->SetupAttachment(InAttachParent);
				Cloud->SetMaterial(CloudMaterial);
				Cloud->RegisterComponent();
			}
		}
		else if (Diag != nullptr)
		{
			Diag->Warn(TEXT("default volumetric cloud material not found - no clouds (harmless)"));
		}
	}

	// ---- unbound post-process: affects the whole world ----
	Post = NewObject<UPostProcessComponent>(InHost);
	if (Post != nullptr)
	{
		Post->SetMobility(EComponentMobility::Movable);
		Post->SetupAttachment(InAttachParent);
		Post->bUnbound = true;
		Post->bEnabled = true;
		Post->BlendWeight = 1.0f;
		Post->Priority = 0.0f;
		Post->RegisterComponent();

		// Optional enhancement: painterly post material built by the editor script. The name is
		// the manifest key "painterly_post" (manifest contract version 1, Content/Python).
		if (!bSafeMode && InLibrary != nullptr)
		{
			PainterlyMaterial = InLibrary->LoadEnhancement(TEXT("painterly_post"));
			if (PainterlyMaterial != nullptr)
			{
				Post->Settings.WeightedBlendables.Array.Add(FWeightedBlendable(1.0f, PainterlyMaterial.Get()));
				bPainterlyActive = true;
				if (Diag != nullptr)
				{
					Diag->Info(TEXT("painterly post material enabled"));
				}
			}
		}
	}

	if (Diag != nullptr)
	{
		Diag->Info(FString::Printf(TEXT("sky rig: sun %s, moon %s, atmosphere %s, sky light %s, fog %s, clouds %s, post %s"),
			SunLight != nullptr ? TEXT("ok") : TEXT("FAILED"),
			MoonLight != nullptr ? TEXT("ok") : TEXT("FAILED"),
			Atmosphere != nullptr ? TEXT("ok") : TEXT("FAILED"),
			SkyLight != nullptr ? TEXT("ok") : TEXT("FAILED"),
			Fog != nullptr ? TEXT("ok") : TEXT("FAILED"),
			Cloud != nullptr ? TEXT("ok") : TEXT("off"),
			Post != nullptr ? TEXT("ok") : TEXT("FAILED")));
	}
}

void USunturnSkyRig::SetLumenEnabled(bool bEnabled)
{
	bLumen = bEnabled;
}

void USunturnSkyRig::Apply(const FSunturnSkyState& Sky)
{
	LastSky = Sky;

	// A directional light shines along its +X axis, i.e. AWAY from the sun.
	if (SunLight != nullptr)
	{
		const FVector ToSun = SunturnSpace::Direction(SunturnSpace::Normalized(Sky.SunDir));
		SunLight->SetWorldLocationAndRotation(FVector::ZeroVector, (-ToSun).Rotation());
		// Twilight floor: full from 16 degrees below the horizon up to 2 degrees above it,
		// gone by 8 degrees above (where the core's SunLux is already larger).
		const float Elevation = Sky.SunElevationDeg;
		const float Twilight = TwilightSkyLux * SmoothStep01(-16.0f, -4.0f, Elevation) * (1.0f - SmoothStep01(2.0f, 8.0f, Elevation));
		LastSunIntensity = FMath::Max(FMath::Max(0.0f, Sky.SunLux), Twilight);
		SunLight->SetIntensity(LastSunIntensity);
		SunLight->SetLightColor(Sky.SunColor);
		SunLight->SetVolumetricScatteringIntensity(DirectionalVolumetric(Sky));
		const float Disc = FMath::Clamp(Sky.SunDiscScale, 0.0f, 4.0f);
		SunLight->SetAtmosphereSunDiskColorScale(FLinearColor(Disc, Disc, Disc));
	}
	if (MoonLight != nullptr)
	{
		const FVector ToMoon = SunturnSpace::Direction(SunturnSpace::Normalized(Sky.MoonDir));
		MoonLight->SetWorldLocationAndRotation(FVector::ZeroVector, (-ToMoon).Rotation());
		MoonLight->SetIntensity(FMath::Max(0.0f, Sky.MoonLux));
		MoonLight->SetLightColor(Sky.MoonColor);
		MoonLight->SetVolumetricScatteringIntensity(DirectionalVolumetric(Sky));
	}
	if (Atmosphere != nullptr)
	{
		// Engine default white; only a fixed look (KF1) changes it, so the hour garden is untouched.
		const FLinearColor& Factor = Sky.SkyLuminanceFactor;
		if (!Factor.Equals(AppliedSkyLuminanceFactor))
		{
			Atmosphere->SetSkyLuminanceFactor(Factor);
			AppliedSkyLuminanceFactor = Factor;
		}
		// The sky's hue: the engine's Earth Rayleigh colour unless a fixed look asks for another (scale untouched).
		if (!Sky.RayleighScattering.Equals(AppliedRayleigh))
		{
			Atmosphere->SetRayleighScattering(Sky.RayleighScattering);
			AppliedRayleigh = Sky.RayleighScattering;
		}
	}
	if (SkyLight != nullptr)
	{
		SkyLight->SetIntensity(FMath::Max(0.0f, Sky.SkyLightIntensity));
		SkyLight->SetLightColor(Sky.SkyLightTint);
	}
	if (Fog != nullptr)
	{
		Fog->SetRelativeLocation(FVector(0.0, 0.0, 100.0 * double(Sky.FogBaseHeightM)));
		Fog->SetFogDensity(FMath::Clamp(Sky.FogDensity, 0.0f, 1.0f));
		Fog->SetFogHeightFalloff(FMath::Clamp(Sky.FogHeightFalloff, 0.001f, 2.0f));
		Fog->SetFogInscatteringColor(Sky.FogColor);
		Fog->SetStartDistance(FMath::Max(0.0f, Sky.FogStartM * 100.0f));
		// Forward scattering: halos toward lights (0.6 unless a fixed look asks for another value).
		Fog->SetVolumetricFogScatteringDistribution(FMath::Clamp(Sky.FogScatteringDistribution, -0.9f, 0.9f));
		Fog->SetVolumetricFogAlbedo(Sky.FogAlbedo.ToFColor(true));
		const float Extinction = (Sky.FogExtinctionScale >= 0.0f) ? Sky.FogExtinctionScale
			: 0.5f + 2.5f * FMath::Clamp(Sky.FogVolumetric, 0.0f, 1.0f);
		Fog->SetVolumetricFogExtinctionScale(FMath::Clamp(Extinction, 0.0f, 10.0f));
	}
	if (Cloud != nullptr)
	{
		// The default cloud material has no documented coverage parameter: show or hide only.
		Cloud->SetVisibility(Sky.CloudCoverage > 0.02f);
	}
	ApplyPostProcess(Sky);
}

void USunturnSkyRig::ApplyPostProcess(const FSunturnSkyState& Sky)
{
	if (Post == nullptr)
	{
		return;
	}
	// Every field needs its bOverride_ flag, otherwise the engine ignores it.
	FPostProcessSettings& PP = Post->Settings;

	PP.bOverride_AutoExposureMethod = true;
	PP.AutoExposureMethod = Sky.bManualExposure ? AEM_Manual : AEM_Histogram;
	PP.bOverride_AutoExposureMinBrightness = true;
	PP.AutoExposureMinBrightness = ExposureMinEv100;
	PP.bOverride_AutoExposureMaxBrightness = true;
	PP.AutoExposureMaxBrightness = ExposureMaxEv100;
	PP.bOverride_AutoExposureBias = true;
	// Manual (a fixed look): the bias alone sets the brightness. With the physical camera exposure
	// off, white is at 1.2 nits * 2^-bias (PostProcessEyeAdaptation.cpp, CalculateManualAutoExposure),
	// so a night needs a much larger bias than the histogram's +-3.
	PP.AutoExposureBias = Sky.bManualExposure ? FMath::Clamp(Sky.ManualExposureBiasEv, -15.0f, 15.0f)
		: FMath::Clamp(Sky.ExposureBiasEv, -3.0f, 3.0f);
	PP.bOverride_AutoExposureSpeedUp = true;
	PP.AutoExposureSpeedUp = 2.0f;
	PP.bOverride_AutoExposureSpeedDown = true;
	PP.AutoExposureSpeedDown = 2.0f;
	PP.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	PP.AutoExposureApplyPhysicalCameraExposure = 0;   // the f-stop must not change brightness

	PP.bOverride_WhiteTemp = true;
	PP.WhiteTemp = FMath::Clamp(Sky.GradeTemperatureK, 1500.0f, 15000.0f);
	PP.bOverride_WhiteTint = true;
	PP.WhiteTint = FMath::Clamp(Sky.GradeTint, -1.0f, 1.0f);
	PP.bOverride_ColorSaturation = true;
	PP.ColorSaturation = Uniform4(FMath::Clamp(Sky.GradeSaturation, 0.0f, 2.0f));
	PP.bOverride_ColorContrast = true;
	PP.ColorContrast = Uniform4(FMath::Clamp(Sky.GradeContrast, 0.5f, 1.5f));
	PP.bOverride_ColorGain = true;
	PP.ColorGain = FVector4(double(Sky.GradeGain.R), double(Sky.GradeGain.G), double(Sky.GradeGain.B), 1.0);
	PP.bOverride_ColorOffsetShadows = true;
	PP.ColorOffsetShadows = FVector4(double(Sky.GradeShadowTint.R), double(Sky.GradeShadowTint.G),
		double(Sky.GradeShadowTint.B), 0.0);
	PP.bOverride_ColorGainHighlights = true;
	PP.ColorGainHighlights = FVector4(1.0 + double(Sky.GradeHighlightTint.R), 1.0 + double(Sky.GradeHighlightTint.G),
		1.0 + double(Sky.GradeHighlightTint.B), 1.0);

	PP.bOverride_BloomIntensity = true;
	PP.BloomIntensity = FMath::Clamp(Sky.BloomIntensity, 0.0f, 8.0f);
	PP.bOverride_BloomThreshold = true;
	PP.BloomThreshold = Sky.BloomThreshold;
	PP.bOverride_VignetteIntensity = true;
	PP.VignetteIntensity = FMath::Clamp(Sky.Vignette, 0.0f, 1.0f);
	PP.bOverride_FilmGrainIntensity = true;
	PP.FilmGrainIntensity = FMath::Clamp(Sky.Grain, 0.0f, 1.0f);

	// Art direction: no lens flares, no chromatic aberration, no motion blur.
	PP.bOverride_LensFlareIntensity = true;
	PP.LensFlareIntensity = 0.0f;
	PP.bOverride_SceneFringeIntensity = true;
	PP.SceneFringeIntensity = 0.0f;
	PP.bOverride_MotionBlurAmount = true;
	PP.MotionBlurAmount = 0.0f;

	// Lumen on/off per view (F2). Screen-space GI / reflections are the fallback.
	PP.bOverride_DynamicGlobalIlluminationMethod = true;
	PP.DynamicGlobalIlluminationMethod = bLumen ? EDynamicGlobalIlluminationMethod::Lumen : EDynamicGlobalIlluminationMethod::ScreenSpace;
	PP.bOverride_ReflectionMethod = true;
	PP.ReflectionMethod = bLumen ? EReflectionMethod::Lumen : EReflectionMethod::ScreenSpace;
}

void USunturnSkyRig::DescribeForReport(TArray<FString>& OutLines) const
{
	OutLines.Add(FString::Printf(TEXT("components: sun %d moon %d atmosphere %d skylight %d fog %d clouds %d post %d painterly %d lumen %d"),
		SunLight != nullptr ? 1 : 0, MoonLight != nullptr ? 1 : 0, Atmosphere != nullptr ? 1 : 0,
		SkyLight != nullptr ? 1 : 0, Fog != nullptr ? 1 : 0, Cloud != nullptr ? 1 : 0, Post != nullptr ? 1 : 0,
		bPainterlyActive ? 1 : 0, bLumen ? 1 : 0));
	const FSunturnSkyState& S = LastSky;
	OutLines.Add(FString::Printf(TEXT("hour %.2f  sun dir S (%.3f, %.3f, %.3f) elev %.1f deg  %.3f lux  colour (%.2f, %.2f, %.2f)"),
		S.Hour, S.SunDir.X, S.SunDir.Y, S.SunDir.Z, S.SunElevationDeg, S.SunLux, S.SunColor.R, S.SunColor.G, S.SunColor.B));
	OutLines.Add(FString::Printf(TEXT("sun light intensity actually set: %.3f lux (core %.3f + twilight sky floor)"),
		LastSunIntensity, S.SunLux));
	OutLines.Add(FString::Printf(TEXT("moon dir S (%.3f, %.3f, %.3f) elev %.1f deg  %.3f lux"),
		S.MoonDir.X, S.MoonDir.Y, S.MoonDir.Z, S.MoonElevationDeg, S.MoonLux));
	OutLines.Add(FString::Printf(TEXT("sky light %.2f tint (%.2f, %.2f, %.2f)"),
		S.SkyLightIntensity, S.SkyLightTint.R, S.SkyLightTint.G, S.SkyLightTint.B));
	OutLines.Add(FString::Printf(TEXT("fog density %.4f falloff %.3f colour (%.3f, %.3f, %.3f) volumetric %.2f"),
		S.FogDensity, S.FogHeightFalloff, S.FogColor.R, S.FogColor.G, S.FogColor.B, S.FogVolumetric));
	OutLines.Add(FString::Printf(TEXT("exposure clamp EV100 [%.1f, %.1f] bias %.2f  grade %.0fK sat %.2f contrast %.2f  bloom %.2f vignette %.2f grain %.2f"),
		ExposureMinEv100, ExposureMaxEv100, S.ExposureBiasEv, S.GradeTemperatureK, S.GradeSaturation, S.GradeContrast,
		S.BloomIntensity, S.Vignette, S.Grain));
	OutLines.Add(FString::Printf(TEXT("exposure %s (manual bias %.2f EV)  sky luminance factor (%.3f, %.3f, %.3f)  rayleigh (%.3f, %.3f, %.3f)  fog start %.1f m, phase g %.2f, extinction %.2f, sun/moon volumetric %.2f"),
		S.bManualExposure ? TEXT("MANUAL") : TEXT("histogram"), S.ManualExposureBiasEv,
		S.SkyLuminanceFactor.R, S.SkyLuminanceFactor.G, S.SkyLuminanceFactor.B,
		S.RayleighScattering.R, S.RayleighScattering.G, S.RayleighScattering.B, S.FogStartM, S.FogScatteringDistribution,
		S.FogExtinctionScale, DirectionalVolumetric(S)));
}
