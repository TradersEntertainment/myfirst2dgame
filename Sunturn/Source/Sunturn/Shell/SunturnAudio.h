// SunturnAudio.h - ambience beds (non-positional looping sounds), UI one-shots and the music bed.
//
// Each bed is one UAudioComponent addressed by its sound id. The frame gives a target gain per
// bed; the component fades toward it (AdjustVolume, which never stops the sound - FadeOut
// would). A sound that is missing from the import is logged once and stays silent.
//
// The AYARLAR screen's three levels are bus gains: master scales everything, music the music bed,
// effects the beds and the one-shots. The music bed is two components that cross-fade: one track
// loops at a time, a new id fades the old one out and the new one in.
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

	// Plays a one-shot gameplay SFX with volume and pitch modulation (silently skips if missing).
	void PlayOneShot(const FString& SoundId, float Volume = 1.0f, float Pitch = 1.0f);

	// Stops and forgets every bed (F5, a chapter switch). The music bed is left alone: it cross-fades.
	void Clear();

	int32 GetPlayingCount() const;

	// The settings screen's levels, 0..1 each. Re-applied to every playing bed and to the music at once.
	void SetBusGains(float InMaster, float InMusic, float InEffects);

	// The looping music track (a sound id; "" fades to silence). The same id again does nothing.
	void SetMusic(const FString& SoundId, float FadeSeconds = 2.5f);

	// The id of the track playing now ("" when none) for the diagnostics report.
	const FString& GetMusicId() const { return MusicId; }

private:
	UPROPERTY()
	TObjectPtr<AActor> Host;

	UPROPERTY()
	TObjectPtr<USceneComponent> AttachParent;

	UPROPERTY()
	TObjectPtr<USunturnAssetLibrary> Library;

	UPROPERTY()
	TMap<FString, TObjectPtr<UAudioComponent>> BedComponents;

	// The music bed's two components (kept with the other UPROPERTYs before the plain state: B-030).
	UPROPERTY()
	TObjectPtr<UAudioComponent> MusicA;

	UPROPERTY()
	TObjectPtr<UAudioComponent> MusicB;

	UAudioComponent* MakeMusicComponent();
	float MusicGain() const;
	float EffectsGain() const;

	TMap<FString, float> BedGains;    // last gain requested per bed (before the effects bus)
	FSunturnDiagnostics* Diag = nullptr;
	float MasterBus = 1.0f;
	float MusicBus = 0.7f;
	float EffectsBus = 1.0f;
	FString MusicId;                  // the track asked for last ("" = silence)
	bool bMusicOnA = true;            // which component carries the current track
};
