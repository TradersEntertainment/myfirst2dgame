// SunturnDirectorDemo.cpp - the director's part of the light maquette: glow quads (lit windows, the
// flames' glass and candle cores) and the motes, as the probe describes them each frame
// (FSunturnProbe::GetDemoGlows / GetDemoMotes).
//
// Glow quads are engine planes turned to face the camera with a dynamic instance of the glow
// enhancement material (M_Sunturn_Glow: Color, Intensity) when the manifest lists it; without it
// they are small spheres with the tint material in the glow colour (a bright tint, never black).
// Motes: one instanced group per hour band, rebuilt every frame (at most 256 instances in all).
// Only engine API the shell already uses. Status: compiles against the stubs, unverified.
#include "Shell/SunturnDirector.h"

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/EngineTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/UObjectGlobals.h"

#include "Shell/SunturnAssetLibrary.h"
#include "Shell/SunturnProbe.h"
#include "Shell/SunturnSpace.h"

namespace
{
	// Parameter names of the enhancement materials (Content/Python/sunturn_setup/materials.py).
	const TCHAR* const GlowColorParameter = TEXT("Color");
	const TCHAR* const GlowIntensityParameter = TEXT("Intensity");
	const TCHAR* const TintColorParameter = TEXT("BaseColor");

	// The transform of a glow (quad facing the camera, or a small sphere without the glow material).
	FTransform GlowTransform(const FSunturnVecS& Pos, float SizeX, float SizeY, bool bQuad)
	{
		FSunturnXformS X;
		X.Pos = Pos;
		if (bQuad)
		{
			// An engine plane is 1 m square and faces +Y in S; pitched -90 degrees it faces the camera (-Z).
			X.Rot = FSunturnProbe::MakeRotation(0.0f, -90.0f, 0.0f);
			X.Scale = FSunturnVecS(SizeX, 1.0f, SizeY);
		}
		else
		{
			X.Scale = FSunturnVecS(0.6f * SizeX, 0.6f * SizeY, 0.6f * FMath::Min(SizeX, SizeY));
		}
		return SunturnSpace::Transform(X);
	}

	// The glow material's look, or the bright-tint fallback.
	void SetGlowLook(UMaterialInstanceDynamic* Mid, bool bGlow, const FLinearColor& Color, float Intensity)
	{
		if (Mid == nullptr)
		{
			return;
		}
		if (bGlow)
		{
			Mid->SetVectorParameterValue(FName(GlowColorParameter), Color);
			Mid->SetScalarParameterValue(FName(GlowIntensityParameter), Intensity);
		}
		else
		{
			Mid->SetVectorParameterValue(FName(TintColorParameter), Color);
		}
	}
}

void ASunturnDirector::ClearDemoVisuals()
{
	for (const auto& Pair : DemoGlowComps)
	{
		UStaticMeshComponent* Comp = Pair.Value.Get();
		if (Comp != nullptr)
		{
			Comp->DestroyComponent();
		}
	}
	for (int32 Index = 0; Index < DemoMoteComps.Num(); ++Index)
	{
		UInstancedStaticMeshComponent* Comp = DemoMoteComps[Index].Get();
		if (Comp != nullptr)
		{
			Comp->DestroyComponent();
		}
	}
	DemoGlowComps.Empty();
	DemoGlowMids.Empty();
	DemoMoteComps.Empty();
	DemoMoteMids.Empty();
	DemoGlowApplied.Empty();
}

void ASunturnDirector::ApplyDemoVisuals()
{
	if (!Probe.IsDemo() || AssetLibrary.Get() == nullptr || SceneRoot.Get() == nullptr)
	{
		if (DemoGlowComps.Num() > 0 || DemoMoteComps.Num() > 0)
		{
			ClearDemoVisuals();
		}
		return;
	}
	UMaterialInterface* GlowMaterial = AssetLibrary->LoadEnhancement(TEXT("glow"));
	UMaterialInterface* TintMaterial = AssetLibrary->LoadEnhancement(TEXT("tint_opaque"));
	const bool bGlow = GlowMaterial != nullptr;
	if (bGlow != bDemoUsesGlow)
	{
		ClearDemoVisuals();   // the manifest changed (F5): rebuild with the other look
		bDemoUsesGlow = bGlow;
	}
	UMaterialInterface* LookMaterial = bGlow ? GlowMaterial : TintMaterial;
	const FSunturnMeshRef Shape = AssetLibrary->ResolveMesh(bGlow ? FString(TEXT("shape_plane")) : FString(TEXT("shape_sphere")));
	if (Shape.Mesh == nullptr)
	{
		return;
	}

	// ---- glow quads (stable ids) ----
	TSet<int32> Seen;
	for (const FSunturnGlowState& Glow : Probe.GetDemoGlows())
	{
		Seen.Add(Glow.Id);
		const TObjectPtr<UStaticMeshComponent>* Found = DemoGlowComps.Find(Glow.Id);
		UStaticMeshComponent* Comp = (Found != nullptr) ? Found->Get() : nullptr;
		if (Comp == nullptr)
		{
			Comp = NewObject<UStaticMeshComponent>(this);
			if (Comp == nullptr)
			{
				continue;
			}
			Comp->SetMobility(EComponentMobility::Movable);
			Comp->SetupAttachment(SceneRoot.Get());
			Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Comp->SetCastShadow(false);
			Comp->RegisterComponent();
			Comp->SetStaticMesh(Shape.Mesh);
			DemoGlowComps.Add(Glow.Id, Comp);
			DemoGlowMids.Add(Glow.Id, (LookMaterial != nullptr) ? Comp->CreateDynamicMaterialInstance(0, LookMaterial) : nullptr);
		}
		const bool bVisible = Glow.Intensity > 0.001f && Glow.SizeX > 0.001f;
		Comp->SetVisibility(bVisible);
		if (!bVisible)
		{
			continue;
		}
		Comp->SetWorldTransform(GlowTransform(Glow.Pos, Glow.SizeX, Glow.SizeY, bGlow));
		// Parameters only when they changed (a dynamic instance per quad, made once).
		const FLinearColor Key(Glow.Color.R, Glow.Color.G, Glow.Color.B, Glow.Intensity);
		const FLinearColor* Applied = DemoGlowApplied.Find(Glow.Id);
		const bool bChanged = Applied == nullptr || FMath::Abs(Applied->R - Key.R) > 0.002f ||
			FMath::Abs(Applied->G - Key.G) > 0.002f || FMath::Abs(Applied->B - Key.B) > 0.002f ||
			FMath::Abs(Applied->A - Key.A) > 0.01f;
		if (bChanged)
		{
			const TObjectPtr<UMaterialInstanceDynamic>* Mid = DemoGlowMids.Find(Glow.Id);
			SetGlowLook((Mid != nullptr) ? Mid->Get() : nullptr, bGlow, Glow.Color, Glow.Intensity);
			DemoGlowApplied.Add(Glow.Id, Key);
		}
	}
	for (const auto& Pair : DemoGlowComps)
	{
		UStaticMeshComponent* Comp = Pair.Value.Get();
		if (Comp != nullptr && !Seen.Contains(Pair.Key))
		{
			Comp->SetVisibility(false);
		}
	}

	// ---- motes: one instanced group per band ----
	const TArray<FSunturnMoteGroup>& Groups = Probe.GetDemoMotes();
	while (DemoMoteComps.Num() < Groups.Num())
	{
		UInstancedStaticMeshComponent* Ism = NewObject<UInstancedStaticMeshComponent>(this);
		if (Ism == nullptr)
		{
			return;
		}
		Ism->SetMobility(EComponentMobility::Movable);
		Ism->SetupAttachment(SceneRoot.Get());
		Ism->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Ism->SetCastShadow(false);
		Ism->RegisterComponent();
		Ism->SetStaticMesh(Shape.Mesh);
		DemoMoteComps.Add(Ism);
		DemoMoteMids.Add((LookMaterial != nullptr) ? Ism->CreateDynamicMaterialInstance(0, LookMaterial) : nullptr);
	}
	for (int32 Band = 0; Band < Groups.Num() && Band < DemoMoteComps.Num(); ++Band)
	{
		UInstancedStaticMeshComponent* Ism = DemoMoteComps[Band].Get();
		if (Ism == nullptr)
		{
			continue;
		}
		const FSunturnMoteGroup& Group = Groups[Band];
		Ism->ClearInstances();
		if (Group.Pos.Num() == 0)
		{
			continue;
		}
		TArray<FTransform> Transforms;
		Transforms.Reserve(Group.Pos.Num());
		for (int32 Index = 0; Index < Group.Pos.Num(); ++Index)
		{
			const float Size = Group.Size.IsValidIndex(Index) ? Group.Size[Index] : 0.05f;
			// A soft glow quad needs about twice the visible dust size to show its falloff.
			const float Quad = bGlow ? 2.0f * Size : Size;
			Transforms.Add(GlowTransform(Group.Pos[Index], Quad, Quad, bGlow));
		}
		Ism->AddInstances(Transforms, false);
		if (DemoMoteMids.IsValidIndex(Band))
		{
			SetGlowLook(DemoMoteMids[Band].Get(), bGlow, Group.Color, Group.Intensity);
		}
	}
}
