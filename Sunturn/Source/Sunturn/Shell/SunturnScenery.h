// SunturnScenery.h - puts meshes and local lights into the world.
//
//  - Static placements: ONE UInstancedStaticMeshComponent per (asset, tint, shadow) group.
//    Rebuilt only when the frame's StaticRevision changes (a chapter load or F5).
//  - Dynamic props: one UStaticMeshComponent per stable id; moved every frame.
//  - Local lights: one point or spot light component per stable id, intensity in candela.
//
// All components are created at runtime with NewObject (outer = the director actor), set to
// Movable, attached to the director's root and registered. They are kept in UPROPERTY maps so
// the garbage collector sees them.
#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "UObject/ObjectPtr.h"

#include "Shell/SunturnAssetLibrary.h"
#include "Shell/SunturnFrame.h"

#include "SunturnScenery.generated.h"

class AActor;
class FSunturnDiagnostics;
class UInstancedStaticMeshComponent;
class UMeshComponent;
class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;

UCLASS()
class USunturnScenery : public UObject
{
	GENERATED_BODY()

public:
	void Init(AActor* InHost, USceneComponent* InAttachParent, USunturnAssetLibrary* InLibrary, FSunturnDiagnostics* InDiagnostics);

	// Emission: slot emissions set once on every group of that asset (KF1 runtime materials; usually empty).
	void ApplyStatics(const TArray<FSunturnPlacement>& Statics, const TArray<FSunturnSlotEmission>& Emission, uint32 Revision);
	void ApplyDynamics(const TArray<FSunturnDynamicState>& Dynamics);
	void ApplyLights(const TArray<FSunturnLightState>& Lights);

	// Destroys every component (used by F5 before everything is rebuilt).
	void Clear();

	int32 GetStaticGroupCount() const { return StaticGroups.Num(); }
	int32 GetStaticInstanceCount() const { return StaticInstanceCount; }
	int32 GetPropCount() const { return Props.Num(); }
	int32 GetLightCount() const { return LightComponents.Num(); }

private:
	// The final U transform of one placement, including the stand-in size and pivot fix.
	FTransform MakeTransform(const FSunturnXformS& Xform, const FSunturnMeshInfo& Info) const;
	// bStandIn: engine shape or missing-asset box -> drawn with our tint_opaque material.
	void ApplyTint(UMeshComponent* Component, const FString& TintHex, bool bStandIn);
	// One dynamic material per matching slot: EmissiveFactor = colour, EmissiveStrength = nits. Returns slots set.
	int32 ApplySlotEmission(UMeshComponent* Component, const FSunturnMeshInfo& Info, const FString& AssetId,
		const TArray<FSunturnSlotEmission>& Emission);
	UStaticMeshComponent* CreateProp(int32 Id, const FSunturnDynamicState& State);
	UPointLightComponent* CreateLight(const FSunturnLightState& State);
	// Ruling 30: a part's flash, tint and emit colour through one dynamic material instance per slot (the verified
	// CreateDynamicMaterialInstance, SetVectorParameterValue, SetScalarParameterValue); imported meshes only.
	void ApplyPartLook(UStaticMeshComponent* Component, const FSunturnMeshInfo& Info, const FSunturnDynamicState& State);

	UPROPERTY()
	TObjectPtr<AActor> Host;                     // the director actor (outer of every component)

	UPROPERTY()
	TObjectPtr<USceneComponent> AttachParent;    // the director's root component

	UPROPERTY()
	TObjectPtr<USunturnAssetLibrary> Library;

	FSunturnDiagnostics* Diag = nullptr;         // owned by the director (plain C++ object)

	uint32 AppliedRevision = 0;
	bool bStaticsBuilt = false;
	int32 StaticInstanceCount = 0;

	UPROPERTY()
	TMap<FString, TObjectPtr<UInstancedStaticMeshComponent>> StaticGroups;

	UPROPERTY()
	TMap<int32, TObjectPtr<UStaticMeshComponent>> Props;

	UPROPERTY()
	TMap<int32, TObjectPtr<UPointLightComponent>> LightComponents;   // spot lights derive from point lights

	// Plain bookkeeping per prop / light (no UObjects).
	TMap<int32, FString> PropAsset;
	TMap<int32, FSunturnMeshInfo> PropInfo;
	TMap<int32, FString> PropTint;
	TMap<int32, float> PropEmissive;
	TMap<int32, FLinearColor> PropLook;          // ruling 30: the applied flash, tint amount and emit flag (packed)
	TMap<int32, FLinearColor> PropLookTint;      // ... the applied tint, and (below) the emit colour
	TMap<int32, FLinearColor> PropLookGlow;
	TSet<FString> PartLookLogged;                // one log line per asset: which slots got which parameters
	TMap<int32, bool> LightIsSpot;
};
