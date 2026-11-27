// SunturnSkyRig.h - the whole outdoor lighting rig, driven by one FSunturnSkyState per frame.
//
// Creates and owns (as components of the director actor):
//   - sun and moon directional lights (lux; both feed the sky atmosphere: index 0 and 1)
//   - sky atmosphere (the sky colour itself)
//   - sky light with real-time capture (ambient light from that sky)
//   - exponential height fog with volumetric fog (haze, light shafts)
//   - volumetric clouds, only if the engine's default cloud material loads (else none)
//   - an unbound post-process component (auto exposure clamp + bias, colour grade, bloom,
//     vignette, grain; Lumen on/off for the F2 quality presets; optional painterly material)
// Apply() writes every value every frame. Nothing else in the shell touches these components.
#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "UObject/ObjectPtr.h"

#include "Shell/SunturnFrame.h"

#include "SunturnSkyRig.generated.h"

class AActor;
class FSunturnDiagnostics;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UMaterialInterface;
class UPostProcessComponent;
class USceneComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;
class USunturnAssetLibrary;
class UVolumetricCloudComponent;

UCLASS()
class USunturnSkyRig : public UObject
{
	GENERATED_BODY()

public:
	// bSafeMode (-SunturnSafe): no optional enhancement layers (painterly post material).
	void Create(AActor* InHost, USceneComponent* InAttachParent, USunturnAssetLibrary* InLibrary,
		FSunturnDiagnostics* InDiagnostics, bool bSafeMode);

	void Apply(const FSunturnSkyState& Sky);

	// F2 quality presets: Lumen GI + reflections, or screen-space fallbacks.
	void SetLumenEnabled(bool bEnabled);
	bool IsLumenEnabled() const { return bLumen; }

	bool HasClouds() const { return Cloud != nullptr; }
	bool HasPainterly() const { return bPainterlyActive; }

	void DescribeForReport(TArray<FString>& OutLines) const;

private:
	void ApplyPostProcess(const FSunturnSkyState& Sky);

	UPROPERTY()
	TObjectPtr<AActor> Host;

	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> SunLight;

	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> MoonLight;

	UPROPERTY()
	TObjectPtr<USkyAtmosphereComponent> Atmosphere;

	UPROPERTY()
	TObjectPtr<USkyLightComponent> SkyLight;

	UPROPERTY()
	TObjectPtr<UExponentialHeightFogComponent> Fog;

	UPROPERTY()
	TObjectPtr<UVolumetricCloudComponent> Cloud;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> CloudMaterial;

	UPROPERTY()
	TObjectPtr<UPostProcessComponent> Post;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> PainterlyMaterial;

	FSunturnDiagnostics* Diag = nullptr;
	bool bLumen = true;
	bool bPainterlyActive = false;
	FSunturnSkyState LastSky;   // for the report
	float LastSunIntensity = 0.0f;
	FLinearColor AppliedSkyLuminanceFactor = FLinearColor(1.0f, 1.0f, 1.0f);   // the engine default
	// The engine default (SkyAtmosphereComponent.cpp:108-109: Earth's 0.005802, 0.013558, 0.0331 per km over B).
	FLinearColor AppliedRayleigh = FLinearColor(0.175287f, 0.409607f, 1.0f);
};
