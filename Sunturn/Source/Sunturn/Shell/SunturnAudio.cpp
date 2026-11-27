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
			Comp->FadeIn(1.5f, Gain);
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
			Comp->AdjustVolume(0.25f, Gain);
			*LastGain = Gain;
		}
	}
}

void USunturnAudio::PlayUi(const FString& SoundId)
{
	if (Library == nullptr || Host == nullptr)
	{
		return;
	}
	USoundBase* Sound = Library->ResolveSound(SoundId);
	if (Sound != nullptr)
	{
		UGameplayStatics::PlaySound2D(Host.Get(), Sound);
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
