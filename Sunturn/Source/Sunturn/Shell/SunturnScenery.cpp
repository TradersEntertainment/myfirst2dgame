// SunturnScenery.cpp - see SunturnScenery.h.
#include "Shell/SunturnScenery.h"

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/MeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/EngineTypes.h"
#include "Engine/Scene.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectGlobals.h"

#include "Shell/SunturnAssetLibrary.h"
#include "Shell/SunturnDiagnostics.h"
#include "Shell/SunturnFiles.h"
#include "Shell/SunturnSpace.h"

namespace
{
	// Stand-in boxes for MISSING assets get this pink so they are impossible to overlook.
	const TCHAR* const PlaceholderTint = TEXT("#C8508C");

	// The engine's BasicShapeMaterial exposes a vector parameter for its colour.
	const TCHAR* const ShapeColorParameter = TEXT("Color");

	// Colour parameter of our tint_opaque material (Content/Python/sunturn_setup/materials.py).
	const TCHAR* const TintColorParameter = TEXT("BaseColor");

	// Emissive controls of the glTF materials Interchange creates (KHR_materials_emissive_strength
	// arrives as EmissiveStrength; round 5, docs/handoff/pc_runs/2026-11-27/REPORT.md R5).
	const TCHAR* const EmissiveColorParameter = TEXT("EmissiveFactor");
	const TCHAR* const EmissiveStrengthParameter = TEXT("EmissiveStrength");
	// Ruling 30: the glTF material's base colour factor (a part's tint; the name is the glTF importer's, UNVERIFIED on
	// an imported part: the PC round reports the parameters each part's slots list, logged once per asset).
	const TCHAR* const BaseColorFactorParameter = TEXT("BaseColorFactor");

	// "glass" matches "glass" and "glass_mend"; "emit_fire" matches only "emit_fire" (and "emit_fire_*").
	bool SlotMatches(const FString& SlotName, const FString& Wanted)
	{
		return SlotName.Equals(Wanted) || SlotName.StartsWith(Wanted + TEXT("_"));
	}
}

void USunturnScenery::Init(AActor* InHost, USceneComponent* InAttachParent, USunturnAssetLibrary* InLibrary, FSunturnDiagnostics* InDiagnostics)
{
	Host = InHost;
	AttachParent = InAttachParent;
	Library = InLibrary;
	Diag = InDiagnostics;
}

FTransform USunturnScenery::MakeTransform(const FSunturnXformS& Xform, const FSunturnMeshInfo& Info) const
{
	FSunturnXformS Final = Xform;
	if (Info.bPlaceholder)
	{
		// A 1 m cube stretched to the size the real asset would have.
		Final.Scale = FSunturnVecS(Xform.Scale.X * Info.PlaceholderSizeM.X,
			Xform.Scale.Y * Info.PlaceholderSizeM.Y, Xform.Scale.Z * Info.PlaceholderSizeM.Z);
	}
	if (Info.bCenteredPivot)
	{
		// Engine shapes have their pivot in the middle; Sunturn assets stand on their origin.
		// Lift by half the (scaled) height along the object's own up axis.
		const float HalfHeight = 0.5f * Info.NativeSizeM.Y * Final.Scale.Y;
		const FSunturnVecS Lift = SunturnSpace::Rotate(Xform.Rot, FSunturnVecS(0.0f, HalfHeight, 0.0f));
		Final.Pos = FSunturnVecS(Xform.Pos.X + Lift.X, Xform.Pos.Y + Lift.Y, Xform.Pos.Z + Lift.Z);
	}
	return SunturnSpace::Transform(Final);
}

bool USunturnScenery::ApplyTint(UMeshComponent* Component, const FString& TintHex, bool bStandIn, bool bTintInstancesMade)
{
	if (Component == nullptr || TintHex.IsEmpty())
	{
		return false;
	}
	FColor Srgb;
	if (!SunturnFiles::ParseHexColor(TintHex, Srgb))
	{
		if (Diag != nullptr)
		{
			Diag->Warn(FString::Printf(TEXT("bad tint colour '%s' (expected #RRGGBB)"), *TintHex));
		}
		return false;
	}
	// FLinearColor(FColor) converts sRGB to linear, which is what material parameters expect.
	const FLinearColor Linear(Srgb);
	// Stand-ins (engine shapes, missing-asset boxes): the engine's BasicShapeMaterial ignores
	// colour, so use our own tint_opaque material (built by the editor setup, listed in the
	// manifest, usable on instanced meshes) with one dynamic instance per material slot.
	UMaterialInterface* TintMaterial = (bStandIn && Library != nullptr) ? Library->LoadEnhancement(TEXT("tint_opaque")) : nullptr;
	if (TintMaterial != nullptr)
	{
		for (int32 Slot = 0; Slot < Component->GetNumMaterials(); ++Slot)
		{
			// The repair after the integration's review (finding 10): a component whose slots already hold this material's
			// instances (an earlier tint of the same stand-in box: a hit's flash changes it every few frames) gets its own
			// instance back, as ApplyPartLook's call without a source does; only the first tint makes them, with the tint
			// material as their parent.
			UMaterialInstanceDynamic* Mid = bTintInstancesMade ? Component->CreateDynamicMaterialInstance(Slot)
				: Component->CreateDynamicMaterialInstance(Slot, TintMaterial);
			if (Mid != nullptr)
			{
				Mid->SetVectorParameterValue(FName(TintColorParameter), Linear);
			}
		}
		return true;
	}
	// Otherwise (no tint_opaque yet, or a real asset): the old way, grey if ignored.
	// Creates a dynamic material instance on every slot (kept alive by the component itself).
	// Unknown parameter names are ignored silently by the engine.
	Component->SetVectorParameterValueOnMaterials(FName(ShapeColorParameter),
		FVector(double(Linear.R), double(Linear.G), double(Linear.B)));
	return false;
}

int32 USunturnScenery::ApplySlotEmission(UMeshComponent* Component, const FSunturnMeshInfo& Info, const FString& AssetId,
	const TArray<FSunturnSlotEmission>& Emission)
{
	int32 SlotsSet = 0;
	if (Component == nullptr)
	{
		return 0;
	}
	for (const FSunturnSlotEmission& Entry : Emission)
	{
		if (Entry.AssetId != AssetId)
		{
			continue;
		}
		int32 Matched = 0;
		// Info.SlotNames follows the mesh's static materials, so the index is the component's material index.
		for (int32 Slot = 0; Slot < Info.SlotNames.Num() && Slot < Component->GetNumMaterials(); ++Slot)
		{
			if (!SlotMatches(Info.SlotNames[Slot], Entry.Slot))
			{
				continue;
			}
			UMaterialInstanceDynamic* Mid = Component->CreateDynamicMaterialInstance(Slot);
			if (Mid == nullptr)
			{
				continue;
			}
			Mid->SetVectorParameterValue(FName(EmissiveColorParameter), Entry.Color);
			Mid->SetScalarParameterValue(FName(EmissiveStrengthParameter), FMath::Max(0.0f, Entry.Nits));
			++Matched;
			if (Diag != nullptr)
			{
				Diag->Info(FString::Printf(TEXT("slot emission: %s slot %d '%s' EmissiveFactor (%.3f, %.3f, %.3f) EmissiveStrength %.2f (material %s)"),
					*AssetId, Slot, *Info.SlotNames[Slot], Entry.Color.R, Entry.Color.G, Entry.Color.B, Entry.Nits,
					Info.MaterialPaths.IsValidIndex(Slot) ? *Info.MaterialPaths[Slot] : TEXT("?")));
			}
		}
		if (Matched == 0 && Diag != nullptr)
		{
			Diag->Warn(FString::Printf(TEXT("slot emission: %s has no slot '%s' (slots: %s)"), *AssetId, *Entry.Slot,
				*FString::Join(Info.SlotNames, TEXT(", "))));
		}
		SlotsSet += Matched;
	}
	return SlotsSet;
}

void USunturnScenery::ApplyStatics(const TArray<FSunturnPlacement>& Statics, const TArray<FSunturnSlotEmission>& Emission, uint32 Revision)
{
	if (bStaticsBuilt && Revision == AppliedRevision)
	{
		return;   // nothing changed since the last build
	}
	if (Host == nullptr || AttachParent == nullptr || Library == nullptr)
	{
		return;
	}
	for (const auto& Pair : StaticGroups)
	{
		UInstancedStaticMeshComponent* Old = Pair.Value.Get();
		if (Old != nullptr)
		{
			Old->DestroyComponent();
		}
	}
	StaticGroups.Empty();
	StaticGroupAsset.Empty();
	StaticGroupHidden.Empty();
	StaticInstanceCount = 0;

	// Group placements: one instanced component per (asset, tint, shadow flag).
	TMap<FString, TArray<FTransform>> GroupTransforms;
	TMap<FString, int32> GroupExample;   // index of one placement of the group
	for (int32 Index = 0; Index < Statics.Num(); ++Index)
	{
		const FSunturnPlacement& Placement = Statics[Index];
		const FSunturnMeshRef Ref = Library->ResolveMesh(Placement.AssetId);
		if (Ref.Mesh == nullptr)
		{
			continue;
		}
		const FString Key = Placement.AssetId + TEXT("|") + Placement.TintHex + (Placement.bCastShadows ? TEXT("|s") : TEXT("|n"));
		TArray<FTransform>* List = GroupTransforms.Find(Key);
		if (List == nullptr)
		{
			GroupTransforms.Add(Key, TArray<FTransform>());
			GroupExample.Add(Key, Index);
			List = GroupTransforms.Find(Key);
		}
		if (List != nullptr)
		{
			List->Add(MakeTransform(Placement.Xform, Ref.Info));
		}
	}

	for (const auto& Pair : GroupTransforms)
	{
		const int32* ExampleIndex = GroupExample.Find(Pair.Key);
		if (ExampleIndex == nullptr || !Statics.IsValidIndex(*ExampleIndex))
		{
			continue;
		}
		const FSunturnPlacement& Example = Statics[*ExampleIndex];
		const FSunturnMeshRef Ref = Library->ResolveMesh(Example.AssetId);
		if (Ref.Mesh == nullptr)
		{
			continue;
		}
		// Runtime component recipe: NewObject -> Movable -> attach -> register -> mesh.
		UInstancedStaticMeshComponent* Ism = NewObject<UInstancedStaticMeshComponent>(Host.Get());
		if (Ism == nullptr)
		{
			continue;
		}
		Ism->SetMobility(EComponentMobility::Movable);
		Ism->SetupAttachment(AttachParent.Get());
		Ism->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Ism->SetCastShadow(Example.bCastShadows);
		Ism->RegisterComponent();
		Ism->SetStaticMesh(Ref.Mesh);
		Ism->AddInstances(Pair.Value, false);
		FString Tint = Example.TintHex;
		if (Tint.IsEmpty() && Ref.Info.bPlaceholder)
		{
			Tint = PlaceholderTint;
		}
		ApplyTint(Ism, Tint, Ref.Info.bPlaceholder || Ref.Info.bCenteredPivot);
		if (Emission.Num() > 0 && !Ref.Info.bPlaceholder)
		{
			ApplySlotEmission(Ism, Ref.Info, Example.AssetId, Emission);
		}
		StaticGroups.Add(Pair.Key, Ism);
		StaticGroupAsset.Add(Pair.Key, Example.AssetId);
		StaticInstanceCount += Pair.Value.Num();
	}

	AppliedRevision = Revision;
	bStaticsBuilt = true;
	if (Diag != nullptr)
	{
		Diag->Info(FString::Printf(TEXT("statics built: %d placements in %d instanced groups (revision %u)"),
			StaticInstanceCount, StaticGroups.Num(), Revision));
	}
}

void USunturnScenery::SetStaticAssetsHidden(const TArray<FString>& AssetIds)
{
	// The repair after the integration's review (finding 5): a region's own look hides the street's backdrop cards (a
	// memory dungeon's) and shows them again outside it; only a change touches a component (a freshly built group is shown).
	for (const auto& Pair : StaticGroups)
	{
		UInstancedStaticMeshComponent* Ism = Pair.Value.Get();
		const FString* Asset = StaticGroupAsset.Find(Pair.Key);
		if (Ism == nullptr || Asset == nullptr)
		{
			continue;
		}
		const bool bHide = AssetIds.Contains(*Asset);
		const bool* bWasHidden = StaticGroupHidden.Find(Pair.Key);
		if ((bWasHidden != nullptr ? *bWasHidden : false) == bHide)
		{
			continue;
		}
		Ism->SetVisibility(!bHide);
		StaticGroupHidden.Add(Pair.Key, bHide);
		if (Diag != nullptr)
		{
			Diag->Info(FString::Printf(TEXT("statics: %s %s (a region's own look)"), *(*Asset), bHide ? TEXT("hidden") : TEXT("shown")));
		}
	}
}

UStaticMeshComponent* USunturnScenery::CreateProp(int32 Id, const FSunturnDynamicState& State)
{
	if (Host == nullptr || AttachParent == nullptr || Library == nullptr)
	{
		return nullptr;
	}
	const FSunturnMeshRef Ref = Library->ResolveMesh(State.AssetId);
	if (Ref.Mesh == nullptr)
	{
		return nullptr;
	}
	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(Host.Get());
	if (Comp == nullptr)
	{
		return nullptr;
	}
	Comp->SetMobility(EComponentMobility::Movable);
	Comp->SetupAttachment(AttachParent.Get());
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comp->SetCastShadow(State.bCastShadows);
	Comp->RegisterComponent();
	Comp->SetStaticMesh(Ref.Mesh);
	Props.Add(Id, Comp);
	PropAsset.Add(Id, State.AssetId);
	PropInfo.Add(Id, Ref.Info);
	PropTint.Add(Id, FString(TEXT("<unset>")));   // forces the first tint to be applied
	PropTintInstances.Add(Id, false);             // a new component: no instances of the tint material on its slots yet
	PropEmissive.Add(Id, -1.0f);                  // forces the first emissive value to be applied
	PropLook.Add(Id, FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));   // a new component: no part look applied yet
	PropLookTint.Add(Id, FLinearColor(1.0f, 1.0f, 1.0f));
	PropLookGlow.Add(Id, FLinearColor(1.0f, 1.0f, 1.0f));
	return Comp;
}

void USunturnScenery::ApplyPartLook(UStaticMeshComponent* Component, const FSunturnMeshInfo& Info, const FSunturnDynamicState& State)
{
	if (Component == nullptr)
	{
		return;
	}
	// The hit's white-gold flash and a little of the tint's colour, added to the opaque slots' emissive (the editor
	// setup sets a part's emissive picture to white and its factor to black at import, so the factor alone adds light);
	// the tint also pulls the base colour factor toward it. The strengths are first guesses: the PC round tunes them.
	const float F = FMath::Clamp(State.Flash, 0.0f, 1.0f);
	const float T = FMath::Clamp(State.TintAmount, 0.0f, 1.0f);
	const FLinearColor Add(2.2f * F + 0.35f * T * State.Tint.R, 1.9f * F + 0.35f * T * State.Tint.G, 1.2f * F + 0.35f * T * State.Tint.B);
	const FLinearColor BaseFactor(FMath::Lerp(1.0f, State.Tint.R, 0.6f * T), FMath::Lerp(1.0f, State.Tint.G, 0.6f * T),
		FMath::Lerp(1.0f, State.Tint.B, 0.6f * T));
	int32 OpaqueSlots = 0;
	int32 EmitSlots = 0;
	for (int32 Slot = 0; Slot < Component->GetNumMaterials(); ++Slot)
	{
		const bool bEmitSlot = Info.SlotNames.IsValidIndex(Slot) && Info.SlotNames[Slot].StartsWith(TEXT("emit"));
		if (bEmitSlot && !State.bGlowColor)
		{
			continue;
		}
		// one dynamic instance per slot, made on the first call and handed back after (the component holds it)
		UMaterialInstanceDynamic* Mid = Component->CreateDynamicMaterialInstance(Slot);
		if (Mid == nullptr)
		{
			continue;
		}
		if (bEmitSlot)
		{
			Mid->SetVectorParameterValue(FName(EmissiveColorParameter), State.GlowColor);
			++EmitSlots;
			continue;
		}
		Mid->SetVectorParameterValue(FName(EmissiveColorParameter), Add);
		Mid->SetScalarParameterValue(FName(EmissiveStrengthParameter), 1.0f);
		Mid->SetVectorParameterValue(FName(BaseColorFactorParameter), BaseFactor);
		++OpaqueSlots;
	}
	if (Diag != nullptr && !PartLookLogged.Contains(State.AssetId))
	{
		PartLookLogged.Add(State.AssetId);
		Diag->Info(FString::Printf(TEXT("part look: %s: %d opaque slot(s) EmissiveFactor, EmissiveStrength, BaseColorFactor; %d emit slot(s) EmissiveFactor (slots %s; vector parameters %s)"),
			*State.AssetId, OpaqueSlots, EmitSlots, *FString::Join(Info.SlotNames, TEXT(", ")), *FString::Join(Info.VectorParams, TEXT(", "))));
	}
}

void USunturnScenery::ApplyDynamics(const TArray<FSunturnDynamicState>& Dynamics)
{
	TSet<int32> Seen;
	for (const FSunturnDynamicState& State : Dynamics)
	{
		Seen.Add(State.Id);
		const TObjectPtr<UStaticMeshComponent>* Found = Props.Find(State.Id);
		UStaticMeshComponent* Comp = (Found != nullptr) ? Found->Get() : nullptr;
		const FString* CurrentAsset = PropAsset.Find(State.Id);
		if (Comp == nullptr || CurrentAsset == nullptr || *CurrentAsset != State.AssetId)
		{
			if (Comp != nullptr)
			{
				Comp->DestroyComponent();
			}
			Comp = CreateProp(State.Id, State);
			if (Comp == nullptr)
			{
				continue;
			}
		}
		const FSunturnMeshInfo* Info = PropInfo.Find(State.Id);
		if (Info == nullptr)
		{
			continue;
		}
		Comp->SetWorldTransform(MakeTransform(State.Xform, *Info));
		Comp->SetVisibility(State.bVisible);

		FString* AppliedTint = PropTint.Find(State.Id);
		if (AppliedTint != nullptr && *AppliedTint != State.TintHex)
		{
			FString Tint = State.TintHex;
			if (Tint.IsEmpty() && Info->bPlaceholder)
			{
				Tint = PlaceholderTint;
			}
			// the slots' own instances of the tint material once made (finding 10: never a new one at every tint change)
			bool* bTintInstances = PropTintInstances.Find(State.Id);
			const bool bMade = ApplyTint(Comp, Tint, Info->bPlaceholder || Info->bCenteredPivot, bTintInstances != nullptr && *bTintInstances);
			if (bTintInstances != nullptr)
			{
				*bTintInstances = *bTintInstances || bMade;
			}
			*AppliedTint = State.TintHex;
		}

		// Emissive: scale the authored strength of emit_* slots (names discovered by the library).
		float* AppliedEmissive = PropEmissive.Find(State.Id);
		if (AppliedEmissive != nullptr && FMath::Abs(*AppliedEmissive - State.Emissive) > 0.001f)
		{
			for (int32 Index = 0; Index < Info->EmissiveScalarNames.Num(); ++Index)
			{
				const float Base = Info->EmissiveScalarBase.IsValidIndex(Index) ? Info->EmissiveScalarBase[Index] : 1.0f;
				Comp->SetScalarParameterValueOnMaterials(FName(*Info->EmissiveScalarNames[Index]), Base * State.Emissive);
			}
			// Colour-type emissive controls are only used when no strength scalar exists.
			if (Info->EmissiveScalarNames.Num() == 0)
			{
				for (int32 Index = 0; Index < Info->EmissiveVectorNames.Num(); ++Index)
				{
					const FLinearColor Base = Info->EmissiveVectorBase.IsValidIndex(Index) ? Info->EmissiveVectorBase[Index] : FLinearColor(1.0f, 1.0f, 1.0f);
					Comp->SetVectorParameterValueOnMaterials(FName(*Info->EmissiveVectorNames[Index]),
						FVector(double(Base.R * State.Emissive), double(Base.G * State.Emissive), double(Base.B * State.Emissive)));
				}
			}
			*AppliedEmissive = State.Emissive;
		}

		// Ruling 30: a part's flash, tint and emit colour (imported meshes only: a stand-in shows them in its tint)
		FLinearColor* AppliedLook = PropLook.Find(State.Id);
		FLinearColor* AppliedLookTint = PropLookTint.Find(State.Id);
		FLinearColor* AppliedLookGlow = PropLookGlow.Find(State.Id);
		if (AppliedLook != nullptr && AppliedLookTint != nullptr && AppliedLookGlow != nullptr && !Info->bPlaceholder && !Info->bCenteredPivot)
		{
			const FLinearColor Look(State.Flash, State.TintAmount, State.bGlowColor ? 1.0f : 0.0f, 1.0f);
			const bool bNeutral = State.Flash <= 0.0f && State.TintAmount <= 0.0f && !State.bGlowColor;
			const bool bWasApplied = AppliedLook->A > 0.5f;
			auto Differs = [](const FLinearColor& A, const FLinearColor& B)
			{
				return FMath::Abs(A.R - B.R) > 0.01f || FMath::Abs(A.G - B.G) > 0.01f || FMath::Abs(A.B - B.B) > 0.01f;
			};
			const bool bChanged = FMath::Abs(Look.R - AppliedLook->R) > 0.02f || FMath::Abs(Look.G - AppliedLook->G) > 0.02f ||
				FMath::Abs(Look.B - AppliedLook->B) > 0.5f || Differs(State.Tint, *AppliedLookTint) || Differs(State.GlowColor, *AppliedLookGlow);
			if ((bWasApplied || !bNeutral) && bChanged)
			{
				ApplyPartLook(Comp, *Info, State);
				*AppliedLook = Look;
				*AppliedLookTint = State.Tint;
				*AppliedLookGlow = State.GlowColor;
			}
		}
	}
	// Props that the frame no longer mentions are hidden (kept for reuse).
	for (const auto& Pair : Props)
	{
		UStaticMeshComponent* Comp = Pair.Value.Get();
		if (Comp != nullptr && !Seen.Contains(Pair.Key))
		{
			Comp->SetVisibility(false);
		}
	}
}

UPointLightComponent* USunturnScenery::CreateLight(const FSunturnLightState& State)
{
	if (Host == nullptr || AttachParent == nullptr)
	{
		return nullptr;
	}
	UPointLightComponent* Light = nullptr;
	if (State.bSpot)
	{
		Light = NewObject<USpotLightComponent>(Host.Get());
	}
	else
	{
		Light = NewObject<UPointLightComponent>(Host.Get());
	}
	if (Light == nullptr)
	{
		return nullptr;
	}
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetupAttachment(AttachParent.Get());
	// Units first, then intensity (TECH_SPEC 7: local lights in candela).
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetUseInverseSquaredFalloff(true);
	Light->SetIntensity(0.0f);
	Light->RegisterComponent();
	LightComponents.Add(State.Id, Light);
	LightIsSpot.Add(State.Id, State.bSpot);
	return Light;
}

void USunturnScenery::ApplyLights(const TArray<FSunturnLightState>& Lights)
{
	TSet<int32> Seen;
	for (const FSunturnLightState& State : Lights)
	{
		Seen.Add(State.Id);
		const TObjectPtr<UPointLightComponent>* Found = LightComponents.Find(State.Id);
		UPointLightComponent* Light = (Found != nullptr) ? Found->Get() : nullptr;
		const bool* WasSpot = LightIsSpot.Find(State.Id);
		if (Light == nullptr || WasSpot == nullptr || *WasSpot != State.bSpot)
		{
			if (Light != nullptr)
			{
				Light->DestroyComponent();
			}
			Light = CreateLight(State);
			if (Light == nullptr)
			{
				continue;
			}
		}
		// A spot light shines along its +X axis: turn +X toward the S direction.
		const FVector DirectionU = SunturnSpace::Direction(SunturnSpace::Normalized(State.Dir));
		Light->SetWorldLocationAndRotation(SunturnSpace::Position(State.Pos), DirectionU.Rotation());
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(FMath::Max(0.0f, State.IntensityCd));
		Light->SetLightColor(State.Color);
		Light->SetAttenuationRadius(FMath::Max(1.0f, State.RadiusM * 100.0f));
		Light->SetSourceRadius(FMath::Max(0.0f, State.SourceRadiusM * 100.0f));
		Light->SetCastShadows(State.bShadows);
		Light->SetVolumetricScatteringIntensity(FMath::Max(0.0f, State.VolumetricScattering));   // 1 = engine default
		if (State.bSpot)
		{
			USpotLightComponent* Spot = Cast<USpotLightComponent>(Light);
			if (Spot != nullptr)
			{
				Spot->SetInnerConeAngle(State.InnerConeDeg);
				Spot->SetOuterConeAngle(State.OuterConeDeg);
			}
		}
		Light->SetVisibility(State.IntensityCd > 0.0001f);
	}
	for (const auto& Pair : LightComponents)
	{
		UPointLightComponent* Light = Pair.Value.Get();
		if (Light != nullptr && !Seen.Contains(Pair.Key))
		{
			Light->SetVisibility(false);
		}
	}
}

void USunturnScenery::Clear()
{
	for (const auto& Pair : StaticGroups)
	{
		UInstancedStaticMeshComponent* Comp = Pair.Value.Get();
		if (Comp != nullptr)
		{
			Comp->DestroyComponent();
		}
	}
	for (const auto& Pair : Props)
	{
		UStaticMeshComponent* Comp = Pair.Value.Get();
		if (Comp != nullptr)
		{
			Comp->DestroyComponent();
		}
	}
	for (const auto& Pair : LightComponents)
	{
		UPointLightComponent* Comp = Pair.Value.Get();
		if (Comp != nullptr)
		{
			Comp->DestroyComponent();
		}
	}
	StaticGroups.Empty();
	StaticGroupAsset.Empty();
	StaticGroupHidden.Empty();
	Props.Empty();
	LightComponents.Empty();
	PropAsset.Empty();
	PropInfo.Empty();
	PropTint.Empty();
	PropTintInstances.Empty();
	PropEmissive.Empty();
	PropLook.Empty();
	PropLookTint.Empty();
	PropLookGlow.Empty();
	LightIsSpot.Empty();
	bStaticsBuilt = false;
	StaticInstanceCount = 0;
}
