// SunturnAssetLibrary.cpp - see SunturnAssetLibrary.h.
#include "Shell/SunturnAssetLibrary.h"

#include "CoreMinimal.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstance.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Paths.h"
#include "Sound/SoundBase.h"
#include "UObject/UObjectGlobals.h"

#include "Shell/SunturnDiagnostics.h"
#include "Shell/SunturnFiles.h"

#include "Core/st_json.h"

#include <cstddef>

namespace
{
	// Engine basic shapes (pivot in the centre, 100 cm across). They exist in every engine
	// install under /Engine/BasicShapes/.
	FString ShapeObjectPath(const FString& AssetId)
	{
		if (AssetId == TEXT("shape_cube"))     { return TEXT("/Engine/BasicShapes/Cube.Cube"); }
		if (AssetId == TEXT("shape_sphere"))   { return TEXT("/Engine/BasicShapes/Sphere.Sphere"); }
		if (AssetId == TEXT("shape_cylinder")) { return TEXT("/Engine/BasicShapes/Cylinder.Cylinder"); }
		if (AssetId == TEXT("shape_cone"))     { return TEXT("/Engine/BasicShapes/Cone.Cone"); }
		if (AssetId == TEXT("shape_plane"))    { return TEXT("/Engine/BasicShapes/Plane.Plane"); }
		return FString();
	}

	const TCHAR* ShapeMaterialPath = TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");

	bool LooksLikeEmissiveScalar(const FString& ParamName)
	{
		const FString Lower = ParamName.ToLower();
		return Lower.Contains(TEXT("emissive")) &&
			(Lower.Contains(TEXT("strength")) || Lower.Contains(TEXT("intensity")) || Lower.Contains(TEXT("scale")));
	}

	bool LooksLikeEmissiveVector(const FString& ParamName)
	{
		const FString Lower = ParamName.ToLower();
		return Lower.Contains(TEXT("emissive")) &&
			(Lower.Contains(TEXT("factor")) || Lower.Contains(TEXT("color")) || Lower.Contains(TEXT("colour")));
	}

	void AddUniqueName(TArray<FString>& List, const FString& Value)
	{
		if (!List.Contains(Value))
		{
			List.Add(Value);
		}
	}

	FString JoinNames(const TArray<FString>& List)
	{
		FString Out;
		for (int32 Index = 0; Index < List.Num(); ++Index)
		{
			if (Index > 0)
			{
				Out += TEXT(", ");
			}
			Out += List[Index];
		}
		return Out;
	}

	// The manifest lists slots either as plain strings ["opaque","emit_window"] or as objects
	// [{"slot":"opaque","scalars":[...],"vectors":[...],"textures":[...]}]. Both are accepted.
	void ReadSlotsAndParams(const st::json::Value& Entry, FString& OutSlots, FString& OutParams)
	{
		TArray<FString> SlotNames;
		TArray<FString> ParamNames;
		const st::json::Value* Slots = SunturnFiles::GetArrayField(&Entry, "slots");
		if (Slots != nullptr)
		{
			for (std::size_t Index = 0; Index < Slots->size(); ++Index)
			{
				const st::json::Value& Item = Slots->at(Index);
				if (Item.is_string())
				{
					SlotNames.Add(SunturnFiles::Utf8ToString(Item.as_string()));
				}
				else if (Item.is_object())
				{
					FString SlotName = SunturnFiles::GetString(&Item, "slot", FString());
					if (SlotName.IsEmpty())
					{
						SlotName = SunturnFiles::GetString(&Item, "name", FString(TEXT("?")));
					}
					SlotNames.Add(SlotName);
					TArray<FString> Names;
					SunturnFiles::GetStringArray(&Item, "scalars", Names);
					for (const FString& N : Names) { AddUniqueName(ParamNames, N); }
					SunturnFiles::GetStringArray(&Item, "vectors", Names);
					for (const FString& N : Names) { AddUniqueName(ParamNames, N); }
				}
			}
		}
		OutSlots = JoinNames(SlotNames);
		OutParams = JoinNames(ParamNames);
	}

	// Calls Visit(Id, Entry) for every "<id>": { ... } member of a manifest section such as
	// "meshes": { "cal_board": { "path": ... } }. Members that are not objects are skipped.
	template <typename FVisitor>
	void ForEachEntry(const st::json::Value* Section, FVisitor&& Visit)
	{
		if (Section == nullptr)
		{
			return;
		}
		for (std::size_t Index = 0; Index < Section->size(); ++Index)
		{
			const st::json::Member& Item = Section->member(Index);
			if (Item.value.is_object())
			{
				Visit(SunturnFiles::Utf8ToString(Item.key), Item.value);
			}
		}
	}
}

void USunturnAssetLibrary::Init(FSunturnDiagnostics* InDiagnostics)
{
	Diag = InDiagnostics;
}

void USunturnAssetLibrary::LoadManifest(const FString& DataDir)
{
	// Forget everything: F5 must pick up assets imported while the game was running.
	bManifestFound = false;
	bManifestParsed = false;
	ManifestError = FString();
	ManifestEngineVersion = FString();
	ManifestGeneratedAt = FString();
	ManifestVersion = 0;
	ManifestMeshPaths.Empty();
	ManifestMeshSlots.Empty();
	ManifestMeshParams.Empty();
	ManifestAudioPaths.Empty();
	ManifestTexturePaths.Empty();
	ManifestEnhancementPaths.Empty();
	ManifestSkeletalPaths.Empty();
	ManifestErrors.Reset();
	MeshInfos.Empty();
	Meshes.Empty();
	Sounds.Empty();
	Textures.Empty();
	Materials.Empty();
	Skeletals.Empty();
	AnimSequences.Empty();
	FailedSounds.Empty();
	FailedTextures.Empty();
	FailedSkeletals.Empty();
	FailedAnims.Empty();
	MissingIds.Reset();
	Hits = 0;
	Misses = 0;

	const FString ManifestPath = DataDir / TEXT("gen_manifest.json");
	st::json::Value Root;
	FString Error;
	bManifestFound = FPaths::FileExists(ManifestPath);
	if (!SunturnFiles::LoadJsonFile(ManifestPath, Root, Error))
	{
		ManifestError = Error;
		if (Diag != nullptr)
		{
			if (bManifestFound)
			{
				Diag->Error(FString::Printf(TEXT("gen_manifest.json is %s - assets fall back to placeholders"), *Error));
			}
			else
			{
				Diag->Warn(TEXT("gen_manifest.json not found: the editor import (Content/Python) has not run yet"));
			}
		}
		return;
	}
	bManifestParsed = true;
	ManifestVersion = static_cast<int32>(SunturnFiles::GetNumber(&Root, "version", 0.0f));
	ManifestEngineVersion = SunturnFiles::GetString(&Root, "engine_version", FString(TEXT("?")));
	ManifestGeneratedAt = SunturnFiles::GetString(&Root, "generated_at", FString(TEXT("?")));
	SunturnFiles::GetStringArray(&Root, "errors", ManifestErrors);

	// Manifest contract (version 1, written by Content/Python/sunturn_setup):
	// "meshes": { "<id>": { "path": "...", "slots": [...], "bounds_cm": [...] } }
	ForEachEntry(SunturnFiles::GetObjectField(&Root, "meshes"), [this](const FString& Id, const st::json::Value& Entry)
	{
		const FString ObjectPath = SunturnFiles::GetString(&Entry, "path", FString());
		if (!ObjectPath.IsEmpty())
		{
			ManifestMeshPaths.Add(Id, ObjectPath);
		}
		FString SlotText;
		FString ParamText;
		ReadSlotsAndParams(Entry, SlotText, ParamText);
		ManifestMeshSlots.Add(Id, SlotText);
		ManifestMeshParams.Add(Id, ParamText);
	});

	// "audio": { "<id>": { "path": "..." } }   and an optional "textures" with the same shape.
	ForEachEntry(SunturnFiles::GetObjectField(&Root, "audio"), [this](const FString& Id, const st::json::Value& Entry)
	{
		const FString ObjectPath = SunturnFiles::GetString(&Entry, "path", FString());
		if (!ObjectPath.IsEmpty())
		{
			ManifestAudioPaths.Add(Id, ObjectPath);
		}
	});
	ForEachEntry(SunturnFiles::GetObjectField(&Root, "textures"), [this](const FString& Id, const st::json::Value& Entry)
	{
		const FString ObjectPath = SunturnFiles::GetString(&Entry, "path", FString());
		if (!ObjectPath.IsEmpty())
		{
			ManifestTexturePaths.Add(Id, ObjectPath);
		}
	});
	// Body stage 2: "skeletal": { "<id>": { "path": "...", "route": "fbx", "bones": 81 } } (optional: only with a body).
	ForEachEntry(SunturnFiles::GetObjectField(&Root, "skeletal"), [this](const FString& Id, const st::json::Value& Entry)
	{
		const FString ObjectPath = SunturnFiles::GetString(&Entry, "path", FString());
		if (!ObjectPath.IsEmpty())
		{
			ManifestSkeletalPaths.Add(Id, ObjectPath);
			if (Diag != nullptr)
			{
				Diag->Info(FString::Printf(TEXT("manifest: skeletal %s at %s (route %s, %.0f bones as the editor counted them; -1: not counted)"),
					*Id, *ObjectPath, *SunturnFiles::GetString(&Entry, "route", FString(TEXT("?"))),
					double(SunturnFiles::GetNumber(&Entry, "bones", -1.0f))));
			}
		}
	});

	// "enhancements": { "<name>": { "ok": true, "path": "..." } } - only ok entries are kept.
	// Names in the contract: glow, tint_opaque, painterly_post, particles, sky_dome, water, wind_foliage.
	ForEachEntry(SunturnFiles::GetObjectField(&Root, "enhancements"), [this](const FString& Id, const st::json::Value& Entry)
	{
		const bool bOk = SunturnFiles::GetBool(&Entry, "ok", false);
		const FString ObjectPath = SunturnFiles::GetString(&Entry, "path", FString());
		if (bOk && !ObjectPath.IsEmpty())
		{
			ManifestEnhancementPaths.Add(Id, ObjectPath);
		}
	});

	if (Diag != nullptr)
	{
		Diag->Info(GetManifestSummary());
		for (const FString& Line : ManifestErrors)
		{
			Diag->Warn(FString(TEXT("import error (from manifest): ")) + Line);
		}
	}
}

void USunturnAssetLibrary::SetPlaceholderSize(const FString& AssetId, const FSunturnVecS& SizeM)
{
	PlaceholderSizes.Add(AssetId, SizeM);
}

UStaticMesh* USunturnAssetLibrary::LoadMeshPath(const FString& ObjectPath) const
{
	if (ObjectPath.IsEmpty())
	{
		return nullptr;
	}
	// LOAD_NoWarn | LOAD_Quiet: a missing asset is an expected case here, not an error.
	return LoadObject<UStaticMesh>(nullptr, *ObjectPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
}

void USunturnAssetLibrary::AddMissing(const FString& Id)
{
	if (!MissingIds.Contains(Id))
	{
		MissingIds.Add(Id);
	}
}

FSunturnMeshRef USunturnAssetLibrary::ResolveMesh(const FString& AssetId)
{
	FSunturnMeshRef Result;
	if (const FSunturnMeshInfo* Cached = MeshInfos.Find(AssetId))
	{
		const TObjectPtr<UStaticMesh>* Found = Meshes.Find(AssetId);
		Result.Mesh = (Found != nullptr) ? Found->Get() : nullptr;
		Result.Info = *Cached;
		return Result;
	}

	FSunturnMeshInfo Info;
	UStaticMesh* Mesh = nullptr;

	const FString ShapePath = ShapeObjectPath(AssetId);
	if (!ShapePath.IsEmpty())
	{
		// An engine basic shape, used on purpose (stand-ins of the probe).
		Mesh = LoadMeshPath(ShapePath);
		Info.Source = TEXT("engine");
		Info.ObjectPath = ShapePath;
		Info.bCenteredPivot = true;
		Info.NativeSizeM = (AssetId == TEXT("shape_plane")) ? FSunturnVecS(1.0f, 0.0f, 1.0f) : FSunturnVecS(1.0f, 1.0f, 1.0f);
		if (Mesh != nullptr)
		{
			++Hits;
		}
		else
		{
			++Misses;
			AddMissing(AssetId);
			if (Diag != nullptr)
			{
				Diag->Error(FString::Printf(TEXT("engine shape %s could not be loaded (%s)"), *AssetId, *ShapePath));
			}
		}
	}
	else
	{
		// 1. manifest path
		if (const FString* ManifestPath = ManifestMeshPaths.Find(AssetId))
		{
			Mesh = LoadMeshPath(*ManifestPath);
			if (Mesh != nullptr)
			{
				Info.Source = TEXT("manifest");
				Info.ObjectPath = *ManifestPath;
			}
			else if (Diag != nullptr)
			{
				Diag->Warn(FString::Printf(TEXT("%s: manifest path did not load (%s)"), *AssetId, **ManifestPath));
			}
		}
		// 2. folder convention
		if (Mesh == nullptr)
		{
			const FString Convention = FString::Printf(TEXT("/Game/Sunturn/Gen/Meshes/%s/%s.%s"), *AssetId, *AssetId, *AssetId);
			Mesh = LoadMeshPath(Convention);
			if (Mesh != nullptr)
			{
				Info.Source = TEXT("convention");
				Info.ObjectPath = Convention;
			}
		}
		if (Mesh != nullptr)
		{
			++Hits;
			DescribeMesh(Mesh, AssetId, Info);
		}
		else
		{
			// 3. visible placeholder
			++Misses;
			AddMissing(AssetId);
			Mesh = LoadMeshPath(ShapeObjectPath(TEXT("shape_cube")));
			Info.Source = TEXT("placeholder");
			Info.ObjectPath = (Mesh != nullptr) ? FString(TEXT("/Engine/BasicShapes/Cube.Cube")) : FString(TEXT("none"));
			Info.bPlaceholder = true;
			Info.bCenteredPivot = true;
			Info.NativeSizeM = FSunturnVecS(1.0f, 1.0f, 1.0f);
			if (const FSunturnVecS* Size = PlaceholderSizes.Find(AssetId))
			{
				Info.PlaceholderSizeM = *Size;
			}
			if (Diag != nullptr)
			{
				Diag->Warn(FString::Printf(TEXT("asset %s missing - showing a placeholder box"), *AssetId));
			}
		}
	}

	MeshInfos.Add(AssetId, Info);
	Meshes.Add(AssetId, Mesh);
	Result.Mesh = Mesh;
	Result.Info = Info;
	return Result;
}

void USunturnAssetLibrary::DescribeMesh(UStaticMesh* Mesh, const FString& AssetId, FSunturnMeshInfo& Info) const
{
	if (Mesh == nullptr)
	{
		return;
	}
	// Size at scale 1, converted to metres in S: U extent (x, y, z) -> S (x, z, y).
	const FBoxSphereBounds Bounds = Mesh->GetBounds();
	Info.NativeSizeM = FSunturnVecS(
		static_cast<float>(Bounds.BoxExtent.X * 2.0 / 100.0),
		static_cast<float>(Bounds.BoxExtent.Z * 2.0 / 100.0),
		static_cast<float>(Bounds.BoxExtent.Y * 2.0 / 100.0));

	const TArray<FStaticMaterial>& StaticMaterials = Mesh->GetStaticMaterials();
	for (const FStaticMaterial& Slot : StaticMaterials)
	{
		const FString SlotName = Slot.MaterialSlotName.ToString();
		Info.SlotNames.Add(SlotName);
		UMaterialInterface* SlotMaterial = Slot.MaterialInterface;
		Info.MaterialPaths.Add(SlotMaterial != nullptr ? SlotMaterial->GetPathName() : FString(TEXT("none")));

		// Only material INSTANCES list their overridden parameters through reflected arrays.
		// Interchange creates instances of Epic's glTF materials, so this finds what was set
		// on import (e.g. an emissive strength). Plain materials give nothing - that is fine.
		UMaterialInstance* Instance = Cast<UMaterialInstance>(SlotMaterial);
		if (Instance == nullptr)
		{
			continue;
		}
		const bool bEmitSlot = SlotName.StartsWith(TEXT("emit"));
		for (const FScalarParameterValue& Param : Instance->ScalarParameterValues)
		{
			const FString ParamName = Param.ParameterInfo.Name.ToString();
			AddUniqueName(Info.ScalarParams, ParamName);
			if (bEmitSlot && LooksLikeEmissiveScalar(ParamName) && !Info.EmissiveScalarNames.Contains(ParamName))
			{
				Info.EmissiveScalarNames.Add(ParamName);
				Info.EmissiveScalarBase.Add(Param.ParameterValue);
			}
		}
		for (const FVectorParameterValue& Param : Instance->VectorParameterValues)
		{
			const FString ParamName = Param.ParameterInfo.Name.ToString();
			AddUniqueName(Info.VectorParams, ParamName);
			if (bEmitSlot && LooksLikeEmissiveVector(ParamName) && !Info.EmissiveVectorNames.Contains(ParamName))
			{
				Info.EmissiveVectorNames.Add(ParamName);
				Info.EmissiveVectorBase.Add(Param.ParameterValue);
			}
		}
		for (const FTextureParameterValue& Param : Instance->TextureParameterValues)
		{
			AddUniqueName(Info.TextureParams, Param.ParameterInfo.Name.ToString());
		}
	}

	// Names the editor script recorded (it can see parameters that are not overridden).
	if (const FString* FromManifest = ManifestMeshParams.Find(AssetId))
	{
		if (!FromManifest->IsEmpty())
		{
			TArray<FString> Names;
			FromManifest->ParseIntoArray(Names, TEXT(","), true);
			for (FString& N : Names)
			{
				N = N.TrimStartAndEnd();
				AddUniqueName(Info.ScalarParams, N);
				// Unknown authored value: 1 is the neutral guess for a strength multiplier.
				if (LooksLikeEmissiveScalar(N) && !Info.EmissiveScalarNames.Contains(N))
				{
					Info.EmissiveScalarNames.Add(N);
					Info.EmissiveScalarBase.Add(1.0f);
				}
			}
		}
	}
}

USoundBase* USunturnAssetLibrary::ResolveSound(const FString& SoundId)
{
	if (const TObjectPtr<USoundBase>* Found = Sounds.Find(SoundId))
	{
		return Found->Get();
	}
	if (FailedSounds.Contains(SoundId))
	{
		return nullptr;
	}
	USoundBase* Sound = nullptr;
	if (const FString* ManifestPath = ManifestAudioPaths.Find(SoundId))
	{
		Sound = LoadObject<USoundBase>(nullptr, **ManifestPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	if (Sound == nullptr)
	{
		const FString Convention = FString::Printf(TEXT("/Game/Sunturn/Gen/Audio/%s.%s"), *SoundId, *SoundId);
		Sound = LoadObject<USoundBase>(nullptr, *Convention, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	if (Sound == nullptr)
	{
		FailedSounds.Add(SoundId);
		++Misses;
		AddMissing(FString(TEXT("audio:")) + SoundId);
		if (Diag != nullptr)
		{
			Diag->Warn(FString::Printf(TEXT("sound %s missing (silent)"), *SoundId));
		}
		return nullptr;
	}
	++Hits;
	Sounds.Add(SoundId, Sound);
	return Sound;
}

UTexture2D* USunturnAssetLibrary::ResolveTexture(const FString& ImageId)
{
	if (const TObjectPtr<UTexture2D>* Found = Textures.Find(ImageId))
	{
		return Found->Get();
	}
	if (FailedTextures.Contains(ImageId))
	{
		return nullptr;
	}
	UTexture2D* Texture = nullptr;
	if (const FString* ManifestPath = ManifestTexturePaths.Find(ImageId))
	{
		Texture = LoadObject<UTexture2D>(nullptr, **ManifestPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	if (Texture == nullptr)
	{
		const FString Convention = FString::Printf(TEXT("/Game/Sunturn/Gen/Textures/%s.%s"), *ImageId, *ImageId);
		Texture = LoadObject<UTexture2D>(nullptr, *Convention, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	if (Texture == nullptr)
	{
		FailedTextures.Add(ImageId);
		++Misses;
		AddMissing(FString(TEXT("image:")) + ImageId);
		if (Diag != nullptr)
		{
			Diag->Warn(FString::Printf(TEXT("image %s missing (drawn as an outlined box)"), *ImageId));
		}
		return nullptr;
	}
	++Hits;
	Textures.Add(ImageId, Texture);
	return Texture;
}

USkeletalMesh* USunturnAssetLibrary::ResolveSkeletal(const FString& AssetId)
{
	if (const TObjectPtr<USkeletalMesh>* Found = Skeletals.Find(AssetId))
	{
		return Found->Get();
	}
	if (FailedSkeletals.Contains(AssetId))
	{
		return nullptr;
	}
	USkeletalMesh* Mesh = nullptr;
	if (const FString* ManifestPath = ManifestSkeletalPaths.Find(AssetId))
	{
		// LOAD_NoWarn | LOAD_Quiet: a missing asset is an expected case here (SunturnSkelTest's load).
		Mesh = LoadObject<USkeletalMesh>(nullptr, **ManifestPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (Mesh == nullptr && Diag != nullptr)
		{
			Diag->Warn(FString::Printf(TEXT("skeletal %s: manifest path did not load (%s)"), *AssetId, **ManifestPath));
		}
	}
	if (Mesh == nullptr)
	{
		FailedSkeletals.Add(AssetId);
		return nullptr;
	}
	++Hits;
	Skeletals.Add(AssetId, Mesh);
	return Mesh;
}

UAnimSequence* USunturnAssetLibrary::ResolveAnimSequence(const FString& ObjectPath)
{
	if (ObjectPath.IsEmpty())
	{
		return nullptr;
	}
	if (const TObjectPtr<UAnimSequence>* Found = AnimSequences.Find(ObjectPath))
	{
		return Found->Get();
	}
	if (FailedAnims.Contains(ObjectPath))
	{
		return nullptr;
	}
	UAnimSequence* Seq = LoadObject<UAnimSequence>(nullptr, *ObjectPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (Seq == nullptr)
	{
		FailedAnims.Add(ObjectPath);
		return nullptr;
	}
	++Hits;
	AnimSequences.Add(ObjectPath, Seq);
	return Seq;
}

UMaterialInterface* USunturnAssetLibrary::GetShapeMaterial()
{
	const FString Key = TEXT("__shape_material");
	if (const TObjectPtr<UMaterialInterface>* Found = Materials.Find(Key))
	{
		return Found->Get();
	}
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, ShapeMaterialPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (Material == nullptr && Diag != nullptr)
	{
		Diag->Warn(TEXT("BasicShapeMaterial not found - stand-ins keep their default material"));
	}
	Materials.Add(Key, Material);
	return Material;
}

UMaterialInterface* USunturnAssetLibrary::LoadEnhancement(const FString& EnhancementName)
{
	const FString Key = FString(TEXT("enh:")) + EnhancementName;
	if (const TObjectPtr<UMaterialInterface>* Found = Materials.Find(Key))
	{
		return Found->Get();
	}
	UMaterialInterface* Material = nullptr;
	if (const FString* ObjectPath = ManifestEnhancementPaths.Find(EnhancementName))
	{
		Material = LoadObject<UMaterialInterface>(nullptr, **ObjectPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (Material == nullptr && Diag != nullptr)
		{
			Diag->Warn(FString::Printf(TEXT("enhancement %s listed but not loadable (%s)"), *EnhancementName, **ObjectPath));
		}
	}
	Materials.Add(Key, Material);
	return Material;
}

bool USunturnAssetLibrary::IsAssetMissing(const FString& AssetId) const
{
	const FSunturnMeshInfo* Info = MeshInfos.Find(AssetId);
	return Info != nullptr && Info->bPlaceholder;
}

FString USunturnAssetLibrary::GetManifestSummary() const
{
	if (!bManifestFound)
	{
		return TEXT("manifest: not found (import has not run)");
	}
	if (!bManifestParsed)
	{
		return FString::Printf(TEXT("manifest: INVALID (%s)"), *ManifestError);
	}
	return FString::Printf(TEXT("manifest v%d, engine %s, %d meshes, %d sounds, %d enhancements, %d import errors"),
		ManifestVersion, *ManifestEngineVersion, ManifestMeshPaths.Num(), ManifestAudioPaths.Num(),
		ManifestEnhancementPaths.Num(), ManifestErrors.Num());
}

void USunturnAssetLibrary::DescribeForReport(TArray<FString>& OutLines) const
{
	OutLines.Add(GetManifestSummary());
	OutLines.Add(FString::Printf(TEXT("manifest generated_at: %s"), *ManifestGeneratedAt));
	OutLines.Add(FString::Printf(TEXT("lookups: %d hits, %d misses"), Hits, Misses));
	for (const FString& Line : ManifestErrors)
	{
		OutLines.Add(FString(TEXT("  import error: ")) + Line);
	}
	OutLines.Add(FString(TEXT("missing: ")) + (MissingIds.Num() > 0 ? JoinNames(MissingIds) : FString(TEXT("none"))));
	for (const auto& Pair : MeshInfos)
	{
		const FSunturnMeshInfo& Info = Pair.Value;
		OutLines.Add(FString::Printf(TEXT("mesh %s: %s %s size_m (%.2f, %.2f, %.2f)"), *Pair.Key, *Info.Source,
			*Info.ObjectPath, Info.NativeSizeM.X, Info.NativeSizeM.Y, Info.NativeSizeM.Z));
		if (Info.SlotNames.Num() > 0)
		{
			OutLines.Add(FString(TEXT("    slots: ")) + JoinNames(Info.SlotNames));
			OutLines.Add(FString(TEXT("    materials: ")) + JoinNames(Info.MaterialPaths));
			OutLines.Add(FString(TEXT("    scalar params: ")) + JoinNames(Info.ScalarParams));
			OutLines.Add(FString(TEXT("    vector params: ")) + JoinNames(Info.VectorParams));
			OutLines.Add(FString(TEXT("    texture params: ")) + JoinNames(Info.TextureParams));
			OutLines.Add(FString(TEXT("    emissive controls used: ")) + JoinNames(Info.EmissiveScalarNames) +
				TEXT(" | ") + JoinNames(Info.EmissiveVectorNames));
		}
		if (const FString* ManifestSlots = ManifestMeshSlots.Find(Pair.Key))
		{
			OutLines.Add(FString(TEXT("    manifest slots: ")) + *ManifestSlots);
		}
	}
	for (const auto& Pair : Sounds)
	{
		const USoundBase* Sound = Pair.Value.Get();
		OutLines.Add(FString::Printf(TEXT("sound %s: %s"), *Pair.Key, Sound != nullptr ? *Sound->GetPathName() : TEXT("none")));
	}
}
