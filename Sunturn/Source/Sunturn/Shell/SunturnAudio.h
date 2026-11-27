// SunturnAudio.h - ambience beds (non-positional looping sounds) and UI one-shots.
//
// Each bed is one UAudioComponent addressed by its sound id. The frame gives a target gain per
// bed; the component fades toward it (AdjustVolume, which never stops the sound - FadeOut
// would). A sound that is missing from the import is logged once and stays silent.
#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "UObject/ObjectPtr.h"

#include "Shell/SunturnFrame.h"

#include "SunturnAudio.generated.h"

class AActor;
class FSunturnDiagnostics;
class UAudioComponent;
class USceneComponent;
class USunturnAssetLibrary;

UCLASS()
class USunturnAudio : public UObject
{
	GENERATED_BODY()

public:
	void Init(AActor* InHost, USceneComponent* InAttachParent, USunturnAssetLibrary* InLibrary, FSunturnDiagnostics* InDiagnostics);

	void ApplyAmbience(const TArray<FSunturnAmbience>& Beds);

	// Plays a UI sound once (silently does nothing when the sound is missing).
	void PlayUi(const FString& SoundId);

	// Stops and forgets every bed (F5).
	void Clear();

	int32 GetPlayingCount() const;

private:
	UPROPERTY()
	TObjectPtr<AActor> Host;

	UPROPERTY()
	TObjectPtr<USceneComponent> AttachParent;

	UPROPERTY()
	TObjectPtr<USunturnAssetLibrary> Library;

	UPROPERTY()
	TMap<FString, TObjectPtr<UAudioComponent>> BedComponents;

	TMap<FString, float> BedGains;    // last gain requested per bed
	FSunturnDiagnostics* Diag = nullptr;
};
