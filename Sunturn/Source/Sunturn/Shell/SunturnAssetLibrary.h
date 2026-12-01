// SunturnAssetLibrary.h - finds Unreal assets for Sunturn asset ids, never guessing names.
//
// Source of truth: Content/Sunturn/Data/gen_manifest.json, written by the editor import script
// (Content/Python). For a mesh id the library tries, in order:
//   1. the object path written in the manifest,
//   2. the folder convention /Game/Sunturn/Gen/Meshes/<id>/<id>.<id>,
//   3. a visible placeholder: an engine basic shape (a cube unless told otherwise).
// Ids that start with "shape_" (shape_cube, shape_sphere, shape_cylinder, shape_cone,
// shape_plane) are the engine's basic shapes themselves; the probe builds its stand-ins from them.
//
// Every loaded object is kept alive by UPROPERTY maps (otherwise the garbage collector would
// free it). Hits and misses are counted for the F1 overlay and the F9 report. For each mesh the
// library also lists the material slot names and discovers material parameter names, so the
// shell can find the emissive controls of emit_* slots without hard-coding Epic's names.
#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "UObject/ObjectPtr.h"

#include "Shell/SunturnSpace.h"

#include "SunturnAssetLibrary.generated.h"

class FSunturnDiagnostics;
class UAnimSequence;
class UMaterialInterface;
class USkeletalMesh;
class USoundBase;
class UStaticMesh;
class UTexture2D;

// What the library knows about one mesh id (plain data, no UObject pointers).
struct FSunturnMeshInfo
{
	FString Source;                    // "manifest", "convention", "engine", "placeholder", "none"
	FString ObjectPath;                // what was actually loaded
	bool bPlaceholder = false;         // true: the real asset is missing, a stand-in is shown
	bool bCenteredPivot = false;       // engine shapes have their pivot in the middle
	FSunturnVecS NativeSizeM = FSunturnVecS(1.0f, 1.0f, 1.0f);  // size of the mesh at scale 1
	FSunturnVecS PlaceholderSizeM = FSunturnVecS(1.0f, 1.0f, 1.0f);  // stand-in size (placeholders only)
	TArray<FString> SlotNames;         // material slot names (opaque, foliage, emit_window ...)
	TArray<FString> MaterialPaths;     // per slot
	TArray<FString> ScalarParams;      // discovered parameter names (all slots)
	TArray<FString> VectorParams;
	TArray<FString> TextureParams;
	TArray<FString> EmissiveScalarNames;   // scalar parameters that look like emissive strength
	TArray<float> EmissiveScalarBase;      // their authored values
	TArray<FString> EmissiveVectorNames;   // vector parameters that look like emissive colour
	TArray<FLinearColor> EmissiveVectorBase;
};

// Result of a mesh lookup (a copy, safe to keep while the library keeps changing).
struct FSunturnMeshRef
{
	UStaticMesh* Mesh = nullptr;       // may be nullptr if even the placeholder failed to load
	FSunturnMeshInfo Info;
};

UCLASS()
class USunturnAssetLibrary : public UObject
{
	GENERATED_BODY()

public:
	void Init(FSunturnDiagnostics* InDiagnostics);

	// Reads gen_manifest.json from DataDir (a missing manifest is normal before the first import).
	// Also forgets every cached lookup so F5 picks up newly imported assets.
	void LoadManifest(const FString& DataDir);

	// Placeholder size (metres, S) to use when the real asset is missing. The probe registers
	// the sizes of the calibration assets so the stand-in boxes have the right size.
	void SetPlaceholderSize(const FString& AssetId, const FSunturnVecS& SizeM);

	FSunturnMeshRef ResolveMesh(const FString& AssetId);
	USoundBase* ResolveSound(const FString& SoundId);
	UTexture2D* ResolveTexture(const FString& ImageId);
	// Body stage 2: a skinned figure the manifest lists in "skeletal" (gen_manifest.json, written by the setup's
	// body import). nullptr when it is not listed or its path does not load (no convention, no placeholder: the
	// feel lab then draws its capsule figure).
	USkeletalMesh* ResolveSkeletal(const FString& AssetId);

	// Loads and caches a UAnimSequence by full Unreal object path so it stays GC-rooted at runtime.
	UAnimSequence* ResolveAnimSequence(const FString& ObjectPath);

	// Engine material used for stand-in shapes (tinted through its "Color" parameter).
	UMaterialInterface* GetShapeMaterial();

	// Optional enhancement material from the manifest ("enhancements": {"painterly_post": {...}}).
	// Returns nullptr when absent, not ok, or not loadable.
	UMaterialInterface* LoadEnhancement(const FString& EnhancementName);

	// ---- diagnostics ----
	bool HasManifest() const { return bManifestFound && bManifestParsed; }
	bool IsManifestFileFound() const { return bManifestFound; }
	int32 GetHits() const { return Hits; }
	int32 GetMisses() const { return Misses; }
	const TArray<FString>& GetMissingIds() const { return MissingIds; }
	bool IsAssetMissing(const FString& AssetId) const;
	bool HasManifestMesh(const FString& AssetId) const { return ManifestMeshPaths.Contains(AssetId); }   // pass K
	FString GetManifestSummary() const;
	void DescribeForReport(TArray<FString>& OutLines) const;

private:
	UStaticMesh* LoadMeshPath(const FString& ObjectPath) const;
	void DescribeMesh(UStaticMesh* Mesh, const FString& AssetId, FSunturnMeshInfo& Info) const;
	void AddMissing(const FString& Id);

	FSunturnDiagnostics* Diag = nullptr;

	// ---- manifest content ----
	bool bManifestFound = false;
	bool bManifestParsed = false;
	FString ManifestError;
	FString ManifestEngineVersion;
	FString ManifestGeneratedAt;
	int32 ManifestVersion = 0;
	TMap<FString, FString> ManifestMeshPaths;        // asset id -> object path
	TMap<FString, FString> ManifestMeshSlots;        // asset id -> "slot1,slot2" as written
	TMap<FString, FString> ManifestMeshParams;       // asset id -> "name1,name2" (optional extra)
	TMap<FString, FString> ManifestAudioPaths;       // sound id -> object path
	TMap<FString, FString> ManifestTexturePaths;     // image id -> object path (optional section)
	TMap<FString, FString> ManifestEnhancementPaths; // name -> object path (only entries with ok=true)
	TMap<FString, FString> ManifestSkeletalPaths;    // body stage 2: asset id -> object path ("skeletal", optional)
	TArray<FString> ManifestErrors;

	TMap<FString, FSunturnVecS> PlaceholderSizes;

	// ---- cache (plain info + GC-visible object references) ----
	TMap<FString, FSunturnMeshInfo> MeshInfos;

	UPROPERTY()
	TMap<FString, TObjectPtr<UStaticMesh>> Meshes;

	UPROPERTY()
	TMap<FString, TObjectPtr<USoundBase>> Sounds;

	UPROPERTY()
	TMap<FString, TObjectPtr<UTexture2D>> Textures;

	UPROPERTY()
	TMap<FString, TObjectPtr<UMaterialInterface>> Materials;

	UPROPERTY()
	TMap<FString, TObjectPtr<USkeletalMesh>> Skeletals;   // body stage 2

	UPROPERTY()
	TMap<FString, TObjectPtr<UAnimSequence>> AnimSequences;

	TSet<FString> FailedSounds;      // ids already reported missing (log once)
	TSet<FString> FailedTextures;
	TSet<FString> FailedSkeletals;   // body stage 2 (log once)
	TSet<FString> FailedAnims;
	TArray<FString> MissingIds;
	int32 Hits = 0;
	int32 Misses = 0;
};
