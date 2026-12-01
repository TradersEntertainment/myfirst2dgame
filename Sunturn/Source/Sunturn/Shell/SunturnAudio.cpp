// SunturnAudio.cpp - see SunturnAudio.h.
#include "Shell/SunturnAudio.h"

#include "CoreMinimal.h"
#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"
#include "UObject/UObjectGlobals.h"

#include "Shell/SunturnAssetLibrary.h"
#include "Shell/SunturnDiagnostics.h"

void USunturnAudio::Init(AActor* InHost, USceneComponent* InAttachParent, USunturnAssetLibrary* InLibrary, FSunturnDiagnostics* InDiagnostics)
{
	Host = InHost;
	AttachParent = InAttachParent;
	Library = InLibrary;
	Diag = InDiagnostics;
}

void USunturnAudio::ApplyAmbience(const TArray<FSunturnAmbience>& Beds)
{
	if (Host == nullptr || AttachParent == nullptr || Library == nullptr)
	{
		return;
	}
	for (const FSunturnAmbience& Bed : Beds)
	{
		const float Gain = FMath::Clamp(Bed.Gain, 0.0f, 2.0f);
		const TObjectPtr<UAudioComponent>* Found = BedComponents.Find(Bed.SoundId);
		UAudioComponent* Comp = (Found != nullptr) ? Found->Get() : nullptr;
		if (Comp == nullptr)
		{
			if (Found != nullptr)
			{
				continue;   // creation failed before (sound missing): stay silent, do not retry
			}
			USoundBase* Sound = Library->ResolveSound(Bed.SoundId);
			if (Sound == nullptr)
			{
				BedComponents.Add(Bed.SoundId, nullptr);
				continue;
			}
			// Imported waves are not looping unless the editor script set it. Runtime fallback:
			if (USoundWave* Wave = Cast<USoundWave>(Sound))
			{
				Wave->bLooping = true;
			}
			Comp = NewObject<UAudioComponent>(Host.Get());
			if (Comp == nullptr)
			{
				continue;
			}
			Comp->SetAutoActivate(false);
			Comp->bAllowSpatialization = false;   // a bed is everywhere, not at a position
			Comp->bIsUISound = false;             // pauses with the game
			Comp->SetupAttachment(AttachParent.Get());
			Comp->RegisterComponent();
			Comp->SetSound(Sound);
			Comp->FadeIn(1.5f, Gain * EffectsGain());
			BedComponents.Add(Bed.SoundId, Comp);
			BedGains.Add(Bed.SoundId, Gain);
			if (Diag != nullptr)
			{
				Diag->Info(FString::Printf(TEXT("ambience bed %s started"), *Bed.SoundId));
			}
			continue;
		}
		float* LastGain = BedGains.Find(Bed.SoundId);
		if (LastGain != nullptr && FMath::Abs(*LastGain - Gain) > 0.01f)
		{
			// AdjustVolume ramps without stopping the sound (FadeOut would stop it).
			Comp->AdjustVolume(0.25f, Gain * EffectsGain());
			*LastGain = Gain;
		}
	}
}

void USunturnAudio::PlayUi(const FString& SoundId)
{
	PlayOneShot(SoundId, 1.0f, 1.0f);
}

void USunturnAudio::PlayOneShot(const FString& SoundId, float Volume, float Pitch)
{
	if (Library == nullptr || Host == nullptr || SoundId.IsEmpty())
	{
		return;
	}
	const float Scaled = FMath::Clamp(Volume, 0.0f, 2.0f) * EffectsGain();
	if (Scaled <= 0.001f)
	{
		return;   // the effects (or master) level is at zero
	}
	USoundBase* Sound = Library->ResolveSound(SoundId);
	if (Sound != nullptr)
	{
		UGameplayStatics::PlaySound2D(Host.Get(), Sound, Scaled, FMath::Clamp(Pitch, 0.4f, 2.5f));
	}
}

float USunturnAudio::EffectsGain() const
{
	return FMath::Clamp(MasterBus, 0.0f, 1.0f) * FMath::Clamp(EffectsBus, 0.0f, 1.0f);
}

float USunturnAudio::MusicGain() const
{
	// The tracks are mixed loud; under the beds they sit at about a third.
	const float MusicBase = 0.34f;
	return MusicBase * FMath::Clamp(MasterBus, 0.0f, 1.0f) * FMath::Clamp(MusicBus, 0.0f, 1.0f);
}

void USunturnAudio::SetBusGains(float InMaster, float InMusic, float InEffects)
{
	if (FMath::IsNearlyEqual(InMaster, MasterBus) && FMath::IsNearlyEqual(InMusic, MusicBus) && FMath::IsNearlyEqual(InEffects, EffectsBus))
	{
		return;
	}
	MasterBus = FMath::Clamp(InMaster, 0.0f, 1.0f);
	MusicBus = FMath::Clamp(InMusic, 0.0f, 1.0f);
	EffectsBus = FMath::Clamp(InEffects, 0.0f, 1.0f);
	for (const auto& Pair : BedComponents)
	{
		UAudioComponent* Comp = Pair.Value.Get();
		const float* Requested = BedGains.Find(Pair.Key);
		if (Comp != nullptr && Requested != nullptr)
		{
			Comp->AdjustVolume(0.2f, *Requested * EffectsGain());
		}
	}
	UAudioComponent* Current = (bMusicOnA ? MusicA : MusicB).Get();
	if (Current != nullptr && Current->IsPlaying())
	{
		Current->AdjustVolume(0.2f, MusicGain());
	}
}

UAudioComponent* USunturnAudio::MakeMusicComponent()
{
	if (Host == nullptr || AttachParent == nullptr)
	{
		return nullptr;
	}
	UAudioComponent* Comp = NewObject<UAudioComponent>(Host.Get());
	if (Comp == nullptr)
	{
		return nullptr;
	}
	Comp->SetAutoActivate(false);
	Comp->bAllowSpatialization = false;
	Comp->bIsUISound = true;               // the music goes on behind the menus
	Comp->SetupAttachment(AttachParent.Get());
	Comp->RegisterComponent();
	return Comp;
}

void USunturnAudio::SetMusic(const FString& SoundId, float FadeSeconds)
{
	if (SoundId == MusicId || Library == nullptr)
	{
		return;
	}
	MusicId = SoundId;
	const float Fade = FMath::Max(0.1f, FadeSeconds);
	UAudioComponent* Outgoing = (bMusicOnA ? MusicA : MusicB).Get();
	if (Outgoing != nullptr && Outgoing->IsPlaying())
	{
		Outgoing->FadeOut(Fade, 0.0f);   // FadeOut stops the old track at the end of the fade
	}
	if (SoundId.IsEmpty())
	{
		return;
	}
	USoundBase* Sound = Library->ResolveSound(SoundId);
	if (Sound == nullptr)
	{
		if (Diag != nullptr)
		{
			Diag->Warn(FString::Printf(TEXT("music %s missing (silent)"), *SoundId));
		}
		return;
	}
	if (USoundWave* Wave = Cast<USoundWave>(Sound))
	{
		Wave->bLooping = true;   // a theme loops until the scene asks for another
	}
	bMusicOnA = !bMusicOnA;
	TObjectPtr<UAudioComponent>& Slot = bMusicOnA ? MusicA : MusicB;
	if (Slot == nullptr)
	{
		Slot = MakeMusicComponent();
	}
	UAudioComponent* Incoming = Slot.Get();
	if (Incoming == nullptr)
	{
		return;
	}
	Incoming->Stop();
	Incoming->SetSound(Sound);
	Incoming->FadeIn(Fade, MusicGain());
	if (Diag != nullptr)
	{
		Diag->Info(FString::Printf(TEXT("music %s"), *SoundId));
	}
}

void USunturnAudio::Clear()
{
	for (const auto& Pair : BedComponents)
	{
		UAudioComponent* Comp = Pair.Value.Get();
		if (Comp != nullptr)
		{
			Comp->Stop();
			Comp->DestroyComponent();
		}
	}
	BedComponents.Empty();
	BedGains.Empty();
}

int32 USunturnAudio::GetPlayingCount() const
{
	int32 Count = 0;
	for (const auto& Pair : BedComponents)
	{
		const UAudioComponent* Comp = Pair.Value.Get();
		if (Comp != nullptr && Comp->IsPlaying())
		{
			++Count;
		}
	}
	return Count;
}
