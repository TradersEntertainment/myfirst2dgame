#!/usr/bin/env python3
"""Generate the mock-compile stub include tree for the Unreal shell.

Input:  docs/ue_api_facts.json (side == "cpp" entries) + native/ue_stubs/handwritten/
Output: native/ue_stubs/include/      (engine-path headers: CoreMinimal.h, GameFramework/HUD.h ...)
        native/ue_stubs/include/uht/  (empty-ish X.generated.h for every shell header that has one)

Rules (see README.md):
  * Only VERIFIED and KNOWN members are declared. UNSURE members are listed in a comment and left
    out, so shell code that depends on them fails to compile here.
  * Headers do not include more of each other than the engine's must (a base class header, a header
    whose enum / struct is needed by value). Everything else is forward-declared, so a .cpp that
    forgets an include fails.
  * Default arguments that are not plain literals become stub_def<T>() so the stubs need not
    declare engine constants that the facts do not list.
  * Members with "deprecated": "<version>" (UE_DEPRECATED in the real engine) are declared
    [[deprecated]]; mock_compile.sh makes every use an error (-Werror=deprecated-declarations).
  * UNSURE members with "candidate": "<tag>" (engine API the shell reaches only behind a requires-check,
    feel lab phase 0) are declared inside #ifdef STUB_CANDIDATE_<TAG>: only mock_compile.sh's candidate
    runs ("cand-a", "cand-b") see them, so each requires-guarded branch compiles; normal runs compile the
    fallback.

Usage: gen_stubs.py [--repo DIR] [--out DIR] [--quiet]
"""

import argparse
import json
import os
import re
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_REPO = os.path.abspath(os.path.join(HERE, "..", ".."))

# ----------------------------------------------------------------------------------------------
# Header layout. Every engine header the shell may include. "classes": facts entries whose
# members are generated into this header (in order). "includes": real dependencies (base class,
# by-value members, enums in signatures). "pre"/"post": extra code (helper base classes that are
# not in the facts but must exist for the inheritance chain; they declare no members).
# Headers with "hand" just include a handwritten file under handwritten/.
# ----------------------------------------------------------------------------------------------

CORE_WRAPPERS = {
    # path: (handwritten include, facts entries it implements)
    "Containers/UnrealString.h": ("_stub/string.h", ["FString"]),
    "Containers/Array.h": ("_stub/containers.h", ["TArray"]),
    "Containers/Map.h": ("_stub/containers.h", ["TMap"]),
    "Containers/Set.h": ("_stub/containers.h", ["TSet"]),
    "Templates/Tuple.h": ("_stub/containers.h", ["TPair"]),
    "UObject/NameTypes.h": ("_stub/string.h", ["FName"]),
    "Internationalization/Text.h": ("_stub/string.h", ["FText"]),
    "Math/Vector.h": ("_stub/math.h", ["FVector"]),
    "Math/Vector2D.h": ("_stub/math.h", ["FVector2D"]),
    "Math/Rotator.h": ("_stub/math.h", ["FRotator"]),
    "Math/Quat.h": ("_stub/math.h", ["FQuat"]),
    "Math/TransformNonVectorized.h": ("_stub/math.h", ["FTransform"]),
    "Math/Color.h": ("_stub/math.h", ["FLinearColor", "FColor"]),
    "Math/Vector4.h": ("_stub/math.h", ["FVector4"]),
    "Math/BoxSphereBounds.h": ("_stub/math.h", ["FBoxSphereBounds"]),
    "Math/UnrealMathUtility.h": ("_stub/math.h", ["FMath"]),
    "Templates/SharedPointer.h": ("_stub/sharedptr.h", ["TSharedPtr", "TSharedRef", "MakeShared"]),
    "Misc/Char.h": ("_stub/char.h", ["FChar"]),
    "Misc/CoreMiscDefines.h": ("_stub/base.h", ["CoreMiscDefines"]),   # INDEX_NONE (Round 7)
    # v1.0 sprint (2026-12-01): UE_BUILD_SHIPPING; FIntPoint (settings screen), FMatrix / FRotationMatrix (the staff)
    "Misc/Build.h": ("_stub/base.h", ["BuildMacros"]),
    "Math/IntPoint.h": ("_stub/math.h", ["FIntPoint"]),
    "Math/Matrix.h": ("_stub/math.h", ["FMatrix"]),
    "Math/RotationMatrix.h": ("_stub/math.h", ["FRotationMatrix"]),
}

# CoreMinimal.h pulls in the core containers, strings, math and shared pointers (as the engine's
# does). It does NOT pull in logging, paths, files, JSON, UObject or StringConv (stricter case).
COREMINIMAL_INCLUDES = [
    "_stub/base.h", "Containers/UnrealString.h", "Containers/Array.h", "Containers/Map.h",
    "Containers/Set.h", "Templates/Tuple.h", "UObject/NameTypes.h", "Internationalization/Text.h",
    "Math/Vector.h", "Math/Vector2D.h", "Math/Rotator.h", "Math/Quat.h",
    "Math/TransformNonVectorized.h", "Math/Color.h", "Math/Vector4.h", "Math/BoxSphereBounds.h",
    "Math/UnrealMathUtility.h", "Templates/SharedPointer.h", "Misc/Char.h", "Misc/CoreMiscDefines.h",
    "Misc/Build.h", "Math/IntPoint.h", "Math/Matrix.h", "Math/RotationMatrix.h",
]

# Handwritten headers at real engine paths (copied verbatim) and the facts entries they implement.
HANDWRITTEN_REAL = {
    "Logging/LogMacros.h": ["Logging"],
    "Containers/StringConv.h": ["StringConv"],
    "UObject/ObjectMacros.h": ["UObjectMacros"],
    "UObject/ObjectPtr.h": ["TObjectPtr"],
    "UObject/WeakObjectPtrTemplates.h": ["TWeakObjectPtr"],
    "UObject/UObjectGlobals.h": ["UObjectGlobals"],
    "Modules/ModuleManager.h": ["ModuleManager"],
}

ENGINE_UCLASS = "STUB_ENGINE_UCLASS"

HEADERS = {
    # ---- Core ----
    "Misc/Paths.h": dict(classes=["FPaths"]),
    "Misc/FileHelper.h": dict(classes=["FFileHelper"], fwd=["class IFileManager"],
                              pre="enum class EHashOptions : uint8;\n"),
    "HAL/FileManager.h": dict(classes=["ECopyResult", "EFileRead", "EFileWrite", "IFileManager"],
                              fwd=["class FCopyProgress"]),
    "HAL/PlatformFileManager.h": dict(classes=["IPlatformFile"]),
    "HAL/PlatformTime.h": dict(classes=["FPlatformTime"]),   # Round 7 (FPlatformTime::Seconds, KNOWN)
    "Misc/CommandLine.h": dict(classes=["FCommandLine"]),
    "Misc/Parse.h": dict(classes=["FParse"]),
    "Misc/DateTime.h": dict(classes=["FDateTime"]),
    "Misc/App.h": dict(classes=["FApp"]),
    "Misc/EngineVersion.h": dict(classes=["FEngineVersion"], pre="enum class EVersionComponent : uint8;\n"),
    "HAL/IConsoleManager.h": dict(classes=["EConsoleVariableFlags", "IConsoleVariable", "IConsoleManager"]),
    # ---- Json ----
    "Dom/JsonValue.h": dict(classes=["FJsonValue"], fwd=["class FJsonObject"]),
    "Dom/JsonObject.h": dict(classes=["FJsonObject"], includes=["Dom/JsonValue.h"]),
    "Serialization/JsonReader.h": dict(classes=["TJsonReaderFactory"], template_hand="json_reader"),
    "Serialization/JsonWriter.h": dict(classes=["TJsonWriterFactory"], template_hand="json_writer"),
    "Serialization/JsonSerializer.h": dict(classes=["FJsonSerializer"],
                                           includes=["Dom/JsonObject.h", "Serialization/JsonReader.h",
                                                     "Serialization/JsonWriter.h"]),
    # ---- CoreUObject ----
    "UObject/Object.h": dict(classes=["UObject"], includes=["UObject/ObjectMacros.h"]),
    "UObject/SoftObjectPath.h": dict(classes=["FSoftObjectPath"], fwd=["class UObject", "class FUObjectSerializeContext"]),
    # ---- Engine: types ----
    "Engine/EngineTypes.h": dict(classes=["ESpawnActorCollisionHandlingMethod", "EBlendMode", "EComponentMobility",
                                          "ECollisionEnabled", "EEndPlayReason", "EDynamicGlobalIlluminationMethod",
                                          "EReflectionMethod", "FAttachmentTransformRules"]),
    "Engine/Scene.h": dict(classes=["ELightUnits", "EAutoExposureMethod", "EBloomMethod", "FWeightedBlendable",
                                    "FWeightedBlendables", "FPostProcessSettings"],
                           includes=["UObject/ObjectPtr.h", "Engine/EngineTypes.h"], fwd=["class UObject"],
                           pre="class IBlendableInterface;\n" + "template <class InterfaceType>\nclass TScriptInterface\n{\npublic:\n"
                               "\tTScriptInterface(UObject* Object);\n"
                               "\ttemplate <class U, class = std::enable_if_t<std::is_convertible_v<U*, UObject*>>>\n"
                               "\tTScriptInterface(U* Object);\n};\n"),
    "BatchedElements.h": dict(classes=["ESimpleElementBlendMode"]),
    "Camera/CameraTypes.h": dict(classes=["ECameraProjectionMode"]),
    "Camera/PlayerCameraManager.h": dict(classes=["EViewTargetBlendFunction"]),
    "InputCoreTypes.h": dict(classes=["FKey", "EKeys"]),
    # ---- Engine: actors / framework ----
    "Engine/EngineBaseTypes.h": dict(classes=["FActorTickFunction", "FActorComponentTickFunction"]),
    "Components/ActorComponent.h": dict(classes=["UActorComponent"], includes=["UObject/Object.h", "Engine/EngineBaseTypes.h"],
                                        fwd=["class AActor"]),
    "Components/SceneComponent.h": dict(classes=["USceneComponent"],
                                        includes=["Components/ActorComponent.h", "Engine/EngineTypes.h"],
                                        fwd=["struct FHitResult"], pre="enum class ETeleportType : uint8;\n"),
    "GameFramework/Actor.h": dict(classes=["AActor"],
                                  includes=["UObject/Object.h", "Engine/EngineTypes.h", "Engine/EngineBaseTypes.h"],
                                  fwd=["class USceneComponent", "class UActorComponent", "class UWorld"]),
    "Engine/World.h": dict(classes=["FActorSpawnParameters", "UWorld"],
                           includes=["UObject/Object.h", "Engine/EngineTypes.h"],
                           fwd=["class AActor", "class APlayerController"]),
    "GameFramework/GameModeBase.h": dict(classes=["AGameModeBase"], includes=["GameFramework/Actor.h"],
                                         fwd=["class APlayerController", "class AHUD", "class APawn"],
                                         pre="SUBCLASSOF\nclass AInfo : public AActor\n{\n\tSTUB_ENGINE_UCLASS(AInfo, AActor)\n};\n"),
    # EDynamicForceFeedbackAction lives in PlayerController.h (Python page, feel lab phase 0). FLatentActionInfo is
    # only the parameter type of the reflected latent PlayDynamicForceFeedback overload (helper, no facts members);
    # FDynamicForceFeedbackHandle (typedef uint64) is declared always: the native overload that returns it was
    # VERIFIED from the 5.8.4 headers in PC round A (2026-11-28), so the facts no longer guard it as a candidate.
    "GameFramework/PlayerController.h": dict(classes=["FInputModeGameOnly", "EDynamicForceFeedbackAction",
                                                      "APlayerController"],
                                             includes=["GameFramework/Actor.h", "Camera/PlayerCameraManager.h",
                                                       "UObject/ObjectPtr.h"],
                                             fwd=["struct FKey", "class UPlayerInput"],
                                             pre="struct FViewTargetTransitionParams\n{\n\tFViewTargetTransitionParams();\n};\n"
                                                 "struct FInputModeDataBase\n{\n};\n"
                                                 "struct FLatentActionInfo\n{\n\tFLatentActionInfo();\n};\n"
                                                 "typedef uint64 FDynamicForceFeedbackHandle;\n"
                                                 "class AController : public AActor\n{\n\tSTUB_ENGINE_UCLASS(AController, AActor)\n};\n"),
    "GameFramework/PlayerInput.h": dict(classes=["FKeyBind", "UPlayerInput"],
                                        includes=["UObject/Object.h", "InputCoreTypes.h"]),
    "GameFramework/HUD.h": dict(classes=["AHUD"], includes=["GameFramework/Actor.h", "UObject/ObjectPtr.h"],
                                fwd=["class UCanvas", "class UFont", "class UTexture", "class APlayerController"]),
    # EWindowMode (v1.0 sprint): the Python reference names GameUserSettings.h (the reflected mirror); the C++ enum is in
    # ApplicationCore's GenericPlatform/GenericWindow.h (5.1 API reference), which the real header includes (by-value
    # return / parameter type): declared here, without a fixed underlying type (ENUMS).
    "GameFramework/GameUserSettings.h": dict(classes=["EWindowMode", "UGameUserSettings"], includes=["UObject/Object.h"]),
    "Engine/Engine.h": dict(classes=["GEngine"], includes=["UObject/Object.h"],
                            fwd=["class UFont", "class UGameUserSettings"]),
    "Kismet/GameplayStatics.h": dict(classes=["UGameplayStatics"], includes=["UObject/Object.h"],
                                     fwd=["class APlayerController", "class USoundBase", "class UAudioComponent",
                                          "class USoundConcurrency", "class USoundAttenuation", "class AActor"],
                                     pre="BLUEPRINT_FUNCTION_LIBRARY"),
    "Kismet/KismetSystemLibrary.h": dict(classes=["EQuitPreference", "UKismetSystemLibrary"],
                                         includes=["UObject/Object.h"], fwd=["class APlayerController"],
                                         pre="BLUEPRINT_FUNCTION_LIBRARY"),
    # ---- Engine: canvas / fonts ----
    "Engine/Canvas.h": dict(classes=["UCanvas"], includes=["UObject/Object.h", "Engine/EngineTypes.h"],
                            fwd=["class FCanvasItem", "class UTexture", "class UFont"]),
    "CanvasItem.h": dict(classes=["FCanvasItem", "FCanvasTextItem", "FCanvasTileItem", "FCanvasLineItem",
                                  "FCanvasBoxItem"], includes=["BatchedElements.h"],
                         fwd=["class UFont", "class FTexture", "struct FSlateFontInfo"]),
    # Fonts: real 5.8.4 layout (docs/handoff/pc_runs/2026-11-27/REPORT.md, sections 5 and R3.2).
    # SlateFontInfo.h needs CompositeFont.h (EFontHinting by value in its signatures,
    # TSharedPtr<const FCompositeFont>). FStandaloneCompositeFont also derives from FGCObject
    # (UObject/GCObject.h, CoreUObject): abstract, with its two pure virtuals (facts entry FGCObject,
    # internal only), which FStandaloneCompositeFont overrides.
    "UObject/GCObject.h": dict(classes=["FGCObject"], fwd=["class FReferenceCollector"]),
    "Fonts/CompositeFont.h": dict(classes=["EFontHinting", "EFontLoadingPolicy", "FCompositeFont",
                                           "FStandaloneCompositeFont"],
                                  includes=["UObject/GCObject.h"]),
    "Fonts/SlateFontInfo.h": dict(classes=["FFontOutlineSettings", "FSlateFontInfo"],
                                  includes=["UObject/ObjectPtr.h", "Fonts/CompositeFont.h"],
                                  fwd=["class UObject"]),
    "Fonts/FontMeasure.h": dict(classes=["FSlateFontMeasure"]),
    # Run-time UFont (Round 3): EFontCacheType is declared in Font.h itself (lines 17-25).
    "Engine/Font.h": dict(classes=["EFontCacheType", "UFont"], includes=["UObject/Object.h", "Fonts/CompositeFont.h"]),
    # ---- Engine: components ----
    "Components/PrimitiveComponent.h": dict(classes=["UPrimitiveComponent"], includes=["Components/SceneComponent.h"],
                                            fwd=["class UMaterialInterface", "class UMaterialInstanceDynamic"]),
    "Components/MeshComponent.h": dict(classes=["UMeshComponent"], includes=["Components/PrimitiveComponent.h"],
                                       fwd=["class UMaterialInterface"]),
    "Components/StaticMeshComponent.h": dict(classes=["UStaticMeshComponent"], includes=["Components/MeshComponent.h"],
                                             fwd=["class UStaticMesh"]),
    "Components/InstancedStaticMeshComponent.h": dict(classes=["UInstancedStaticMeshComponent"],
                                                      includes=["Components/StaticMeshComponent.h"]),
    "Components/LightComponentBase.h": dict(classes=["ULightComponentBase"], includes=["Components/SceneComponent.h"]),
    "Components/LightComponent.h": dict(classes=["ULightComponent"], includes=["Components/LightComponentBase.h"]),
    "Components/DirectionalLightComponent.h": dict(classes=["UDirectionalLightComponent"],
                                                   includes=["Components/LightComponent.h"]),
    "Components/LocalLightComponent.h": dict(classes=["ULocalLightComponent"],
                                             includes=["Components/LightComponent.h", "Engine/Scene.h"]),
    "Components/PointLightComponent.h": dict(classes=["UPointLightComponent"], includes=["Components/LocalLightComponent.h"]),
    "Components/SpotLightComponent.h": dict(classes=["USpotLightComponent"], includes=["Components/PointLightComponent.h"]),
    "Components/SkyLightComponent.h": dict(classes=["ESkyLightSourceType", "USkyLightComponent"],
                                           includes=["Components/LightComponentBase.h"]),
    "Components/SkyAtmosphereComponent.h": dict(classes=["USkyAtmosphereComponent"], includes=["Components/SceneComponent.h"]),
    "Components/ExponentialHeightFogComponent.h": dict(classes=["FExponentialHeightFogData", "UExponentialHeightFogComponent"],
                                                       includes=["Components/SceneComponent.h"]),
    "Components/VolumetricCloudComponent.h": dict(classes=["UVolumetricCloudComponent"],
                                                  includes=["Components/SceneComponent.h", "UObject/ObjectPtr.h"],
                                                  fwd=["class UMaterialInterface"]),
    "Components/PostProcessComponent.h": dict(classes=["UPostProcessComponent"],
                                              includes=["Components/SceneComponent.h", "Engine/Scene.h"]),
    "Camera/CameraComponent.h": dict(classes=["UCameraComponent"],
                                     includes=["Components/SceneComponent.h", "Engine/Scene.h", "Camera/CameraTypes.h"],
                                     pre="enum EAspectRatioAxisConstraint : int32;\n"),
    "Sound/SoundAttenuation.h": dict(classes=["FSoundAttenuationSettings"], pre="enum class EAttenuationDistanceModel : uint8;\n"),
    "Components/AudioComponent.h": dict(classes=["EAudioFaderCurve", "UAudioComponent"],
                                        includes=["Components/SceneComponent.h", "Sound/SoundAttenuation.h",
                                                  "UObject/ObjectPtr.h"],
                                        fwd=["class USoundBase"]),
    # ---- Engine: assets ----
    "Sound/SoundBase.h": dict(classes=["USoundBase"], includes=["UObject/Object.h"]),
    "Sound/SoundWave.h": dict(classes=["USoundWave"], includes=["Sound/SoundBase.h"]),
    "Engine/StaticMesh.h": dict(classes=["FStaticMaterial", "UStaticMesh"], includes=["UObject/Object.h", "UObject/ObjectPtr.h"],
                                fwd=["class UMaterialInterface", "struct FBox"], pre="STREAMABLE_RENDER_ASSET"),
    # ---- Engine: skinned meshes and animation (PC Round 7, REPORT.md "API facts (UE 5.8.4) for the Linux gate") ----
    # Stricter than the engine where the report is silent: SkinnedAsset.h / SkeletalMesh.h do not provide
    # FReferenceSkeleton (include ReferenceSkeleton.h), the component headers do not provide the assets.
    # Animation/AnimationAsset.h only forward-declares USkeleton, exactly like the real 5.8.4 header: the first
    # Round 7 build failed with C2027 "use of undefined type 'USkeleton'" without Animation/Skeleton.h.
    "ReferenceSkeleton.h": dict(classes=["FReferenceSkeleton"]),
    "Engine/SkinnedAsset.h": dict(classes=["USkinnedAsset"], includes=["UObject/Object.h"],
                                  fwd=["struct FReferenceSkeleton", "class USkeleton"], pre="STREAMABLE_RENDER_ASSET"),
    "Engine/SkeletalMesh.h": dict(classes=["USkeletalMesh"], includes=["Engine/SkinnedAsset.h"]),
    "Animation/Skeleton.h": dict(classes=["USkeleton"], includes=["UObject/Object.h"], fwd=["struct FReferenceSkeleton"]),
    # v1.0 sprint (2026-12-01): sampling Lale's imported clips. FAnimExtractContext's header is Epic's API reference's
    # (Animation/AnimationAsset.h, reached through AnimSequence.h as in the real build); its constructor takes exactly a
    # double time here (EXACT_MEMBERS). FSkeletonPoseBoneIndex is only forward-declared by AnimSequence.h (a by-value
    # parameter): BoneIndices.h provides it, as SunturnBody.cpp includes.
    "Animation/AnimationAsset.h": dict(classes=["FAnimExtractContext", "UAnimationAsset"], includes=["UObject/Object.h"],
                                       fwd=["class USkeleton"]),
    "Animation/AnimSequenceBase.h": dict(classes=["UAnimSequenceBase"], includes=["Animation/AnimationAsset.h"]),
    "Animation/AnimSequence.h": dict(classes=["UAnimSequence"], includes=["Animation/AnimSequenceBase.h"],
                                     fwd=["struct FSkeletonPoseBoneIndex"]),
    "BoneIndices.h": dict(classes=["FSkeletonPoseBoneIndex"]),
    "Components/SkinnedMeshComponent.h": dict(classes=["EBoneSpaces", "USkinnedMeshComponent"],
                                              includes=["Components/MeshComponent.h"], fwd=["class USkinnedAsset"]),
    "Components/PoseableMeshComponent.h": dict(classes=["UPoseableMeshComponent"],
                                               includes=["Components/SkinnedMeshComponent.h"]),
    "Components/SkeletalMeshComponent.h": dict(classes=["USkeletalMeshComponent"],
                                               includes=["Components/SkinnedMeshComponent.h"], fwd=["class UAnimationAsset"]),
    "Materials/MaterialParameters.h": dict(classes=["FMaterialParameterInfo"],
                                           pre="enum EMaterialParameterAssociation : int32;\n"),
    "Materials/MaterialInterface.h": dict(classes=["UMaterialInterface"], includes=["UObject/Object.h", "Engine/EngineTypes.h"],
                                          fwd=["class UMaterial"]),
    "Materials/MaterialInstance.h": dict(classes=["FScalarParameterValue", "FVectorParameterValue", "FTextureParameterValue",
                                                  "UMaterialInstance"],
                                         includes=["Materials/MaterialInterface.h", "Materials/MaterialParameters.h",
                                                   "UObject/ObjectPtr.h"],
                                         fwd=["class UTexture"]),
    "Materials/MaterialInstanceDynamic.h": dict(classes=["UMaterialInstanceDynamic"], includes=["Materials/MaterialInstance.h"],
                                                fwd=["class UTexture"]),
    "Engine/Texture2D.h": dict(classes=["UTexture2D"], includes=["UObject/Object.h"], fwd=["class FTextureResource"],
                               pre="class UTexture : public UObject\n{\n\tSTUB_ENGINE_UCLASS(UTexture, UObject)\n};\n"),
    "TextureResource.h": dict(classes=["FTexture", "FTextureResource"]),
    "ImageUtils.h": dict(classes=["FImageUtils"], fwd=["class UTexture2D"]),
    "DynamicRHI.h": dict(classes=["RHI"]),
    # ---- force feedback, path (b) (feel lab phase 0): VERIFIED since push 862dbf3, so every run declares these;
    # IInputInterface::SetForceFeedbackChannelValues is REQUIRES_GUARDED (hidden in the fallback run, B-025). ----
    "GenericPlatform/IInputInterface.h": dict(classes=["FForceFeedbackValues", "IInputInterface"]),
    "GenericPlatform/GenericApplication.h": dict(classes=["GenericApplication"], fwd=["class IInputInterface"]),
    "Application/SlateApplicationBase.h": dict(classes=["FSlateApplicationBase"], fwd=["class GenericApplication"]),
}

PRE_SNIPPETS = {
    "SUBCLASSOF": ("template <class T>\nclass TSubclassOf\n{\npublic:\n\tTSubclassOf();\n\tTSubclassOf(UClass* From);\n};\n"),
    "BLUEPRINT_FUNCTION_LIBRARY": ("#ifndef STUB_BLUEPRINT_FUNCTION_LIBRARY\n#define STUB_BLUEPRINT_FUNCTION_LIBRARY\n"
                                   "class UBlueprintFunctionLibrary : public UObject\n{\n"
                                   "\tSTUB_ENGINE_UCLASS(UBlueprintFunctionLibrary, UObject)\n};\n#endif\n"),
    # Base of UStaticMesh and USkinnedAsset (not in the facts; declares no member). Guarded: both headers define it.
    "STREAMABLE_RENDER_ASSET": ("#ifndef STUB_STREAMABLE_RENDER_ASSET\n#define STUB_STREAMABLE_RENDER_ASSET\n"
                                "class UStreamableRenderAsset : public UObject\n{\n"
                                "\tSTUB_ENGINE_UCLASS(UStreamableRenderAsset, UObject)\n};\n#endif\n"),
}

# Facts base -> stub base where the facts name an intermediate class the stubs model differently.
BASE_OVERRIDE = {
    "UObject": None,
    "FCanvasTextItem": "FCanvasItem",
    "FCanvasTileItem": "FCanvasItem",
    "FCanvasLineItem": "FCanvasItem",
    "FCanvasBoxItem": "FCanvasItem",
    "FTextureResource": "FTexture",
    "FActorTickFunction": None,             # FTickFunction is not modelled (bCanEverTick declared directly)
    "FActorComponentTickFunction": None,
    "UGameplayStatics": "UBlueprintFunctionLibrary",
    "UKismetSystemLibrary": "UBlueprintFunctionLibrary",
}

# Enum shapes (not derivable from the Python reference; C++ spelling per facts notes / section 7.17).
ENUMS = {
    "ESpawnActorCollisionHandlingMethod": ("class", "uint8"),
    "EViewTargetBlendFunction": ("plain", "int32"),
    "ESimpleElementBlendMode": ("plain", "int32"),
    "EBlendMode": ("plain", "int32"),
    "EQuitPreference": ("namespace", "int32"),
    "EConsoleVariableFlags": ("plain", "int32"),
    "EComponentMobility": ("namespace", "int32"),
    "ECollisionEnabled": ("namespace", "int32"),
    "EEndPlayReason": ("namespace", "int32"),
    "ELightUnits": ("class", "uint8"),
    "ESkyLightSourceType": ("plain", "int32"),
    "EAutoExposureMethod": ("plain", "int32"),
    "EBloomMethod": ("plain", "int32"),
    "EDynamicGlobalIlluminationMethod": ("namespace", "int32"),
    "EReflectionMethod": ("namespace", "int32"),
    "ECameraProjectionMode": ("namespace", "int32"),
    "EAudioFaderCurve": ("class", "uint8"),
    "EFontHinting": ("class", "uint8"),
    "ECopyResult": ("plain", "int32"),       # HAL/FileManager.h, unscoped (COPY_OK = 0x00)
    "EFileRead": ("plain", "int32"),
    "EFileWrite": ("plain", "int32"),
    "EFontLoadingPolicy": ("class", "uint8"),
    "EFontCacheType": ("class", "uint8"),   # Engine/Font.h:17-25 (5.8.4); uint8 KNOWN
    "EBoneSpaces": ("namespace", "int32"),  # SkinnedMeshComponent.h:135-147 (5.8.4): enum Type : int, no LocalSpace
    "EDynamicForceFeedbackAction": ("namespace", "int32"),  # PlayerController.h:69 (round-6 prose): enum Type : int
    # v1.0 sprint: EWindowMode::Type compiled. No fixed underlying type (None): the 5.1 API reference shows a plain
    # "enum Type" in GenericPlatform/GenericWindow.h and 5.8.4's header is unquoted, so the stricter shape is modelled
    # (an enum without a fixed type cannot be list-initialised from an int: self-test window-mode-brace-from-int).
    "EWindowMode": ("namespace", None),
    # nested in other entries
    "EAttachmentRule": ("class", "uint8"),
    "FFileHelper::EEncodingOptions": ("class", "uint8"),
}

# Extra C++ base classes (the facts "base" field holds the first one only).
EXTRA_BASES = {
    "FStandaloneCompositeFont": ["FGCObject"],   # CompositeFont.h:494 (real 5.8.4 header)
}

# Engine API the shell reaches only behind a C++20 requires-check (TECH_SPEC 9.6: both branches must
# compile in the mock compile). All of it exists on UE 5.8.4, so the normal mock-compile runs take the
# "available" branch like the real build; mock_compile.sh adds one "fallback" run per file with
# -DSTUB_FALLBACK_BRANCHES, where these declarations are hidden and the fallback branch is compiled.
# (class, member name, start of the facts "cpp" string)
# Since Round 3 the Slate FCanvasTextItem overload is called unguarded (SunturnHUD.cpp has no
# requires-check any more), so it is no longer listed here.
# The two force-feedback entry points (feel lab phase 0, VERIFIED on 5.8.4 since push 862dbf3) are listed too
# (B-025): the shell asks for each behind a requires-check and falls silent without both, so the fallback run
# hides them and compiles that silent fallback (SunturnPlayerController.cpp, SunturnRumble::EPath::None).
REQUIRES_GUARDED = [
    ("FApp", "GetGraphicsRHI", "static FString GetGraphicsRHI()"),
    ("APlayerController", "PlayerInput", "TObjectPtr<UPlayerInput> PlayerInput"),
    ("APlayerController", "PlayDynamicForceFeedback", "FDynamicForceFeedbackHandle PlayDynamicForceFeedback("),
    ("IInputInterface", "SetForceFeedbackChannelValues", "virtual void SetForceFeedbackChannelValues("),
]

# C++ access levels the Python reference cannot show (from the facts notes).
ACCESS = {
    ("AActor", "BeginPlay"): "protected",   # note: "protected in AActor; override as protected"
    ("AActor", "EndPlay"): "protected",     # note: "protected; call Super::EndPlay"
    ("FKey", "KeyName"): "private",         # note: "Private in C++; use GetFName()"
    ("UStaticMesh", "StaticMaterials"): "private",  # note: "Private in C++ since 4.27"
}

# Members that are templates in C++ (the facts store the call form).
TEMPLATE_MEMBERS = {
    ("AActor", "CreateDefaultSubobject"):
        "template <class TReturnType>\n\tTReturnType* CreateDefaultSubobject(FName SubobjectName, bool bTransient = false);",
    # Real: template <typename... PathTypes> static FString Combine(PathTypes&&... InPaths). Constrained to
    # what the engine's body accepts in practice (FString-constructible parts), not a catch-all.
    ("FPaths", "Combine"):
        "template <typename... PathTypes>\n\t\trequires (sizeof...(PathTypes) > 0 && (std::is_constructible_v<FString, PathTypes&&> && ...))\n"
        "\tstatic FString Combine(PathTypes&&... InPaths);",
    ("UWorld", "SpawnActor"):
        "template <class T>\n\tT* SpawnActor(UClass* Class, FVector const& Location, FRotator const& Rotation, "
        "const FActorSpawnParameters& SpawnParameters = stub_def<FActorSpawnParameters>());",
}

# Generated members that a real build compiled in ONE argument type only ("VERIFIED call form"), where an argument of
# another type would convert silently: like FMath's call forms in handwritten/_stub/math.h, the stub takes exactly that
# type (stub_detail::exactly). (class, member name) -> (the facts "cpp" string it replaces, the declaration). gen_stubs
# stops if the facts entry no longer reads as recorded here, so a changed fact cannot leave a stale declaration behind.
EXACT_MEMBERS = {
    # v1.0 sprint: FAnimExtractContext Ctx(SampleT, false) with a double time (commit a7e4c95, SunturnBody.cpp:523). A
    # float-time constructor is KNOWN beside the double one (Epic's API reference; facts note) and no build has used it,
    # so a float time must fail here instead of promoting to double (self-test anim-extract-float-time-not-in-facts).
    ("FAnimExtractContext", "FAnimExtractContext"): (
        "FAnimExtractContext(double InCurrentTime, bool InbExtractRootMotion)",
        "template <stub_detail::exactly<double> T>\n\tFAnimExtractContext(T InCurrentTime, bool InbExtractRootMotion);"),
}

# Facts entries that are documentation only (not C++ declarations).
SKIP_CLASSES = {"EngineContent"}

LITERAL_RE = re.compile(r"^(-?\d+(\.\d*)?f?|-?\.\d+f?|true|false|nullptr|NULL)$")


def split_top(s, sep=","):
    out, depth, cur = [], 0, []
    for ch in s:
        if ch in "(<[{":
            depth += 1
        elif ch in ")>]}":
            depth -= 1
        if ch == sep and depth == 0:
            out.append("".join(cur))
            cur = []
        else:
            cur.append(ch)
    out.append("".join(cur))
    return out


def find_param_group(decl):
    """(start, end) of the last top-level (...) group, i.e. the parameter list."""
    depth, start, last = 0, None, None
    for i, ch in enumerate(decl):
        if ch == "(":
            if depth == 0:
                start = i
            depth += 1
        elif ch == ")":
            depth -= 1
            if depth == 0:
                last = (start, i)
    return last


def rewrite_defaults(decl):
    grp = find_param_group(decl)
    if not grp:
        return decl
    a, b = grp
    inner = decl[a + 1:b]
    if "=" not in inner:
        return decl
    params = split_top(inner)
    out = []
    for p in params:
        parts = split_top(p, "=")
        if len(parts) == 1 or p.strip().startswith("operator"):
            out.append(p)
            continue
        lhs, rhs = parts[0].rstrip(), "=".join(parts[1:]).strip()
        if LITERAL_RE.match(rhs):
            if rhs == "NULL":
                rhs = "nullptr"
            out.append("%s = %s" % (lhs, rhs))
            continue
        m = re.match(r"^(.*?)([A-Za-z_]\w*)$", lhs.strip())
        typ = m.group(1).strip()
        typ = re.sub(r"\bconst\b", "", typ).replace("&", "").strip()
        typ = re.sub(r"\s+", " ", typ).replace(" *", "*")
        out.append("%s = stub_def<%s>()" % (lhs, typ))
    return decl[:a + 1] + ",".join(out) + decl[b:]


def load_facts(repo):
    with open(os.path.join(repo, "docs", "ue_api_facts.json"), encoding="utf-8") as fh:
        facts = json.load(fh)
    by_name = {}
    for c in facts["classes"]:
        if c.get("side") == "cpp":
            by_name[c["name"]] = c
    return facts, by_name


def enum_block(name, enumerators, indent=""):
    shape, under = ENUMS[name]
    short = name.split("::")[-1]
    # under None: no fixed underlying type ("enum Type", as UE4's headers wrote it): stricter than ": int", because only
    # an enum with a fixed type can be list-initialised from an integer (C++17). An enum class always has one (int).
    base = (" : %s" % under) if under else ""
    lines = []
    vals = ",\n".join("%s\t%s = %d" % (indent + ("\t" if shape == "namespace" else ""), e, i)
                      for i, e in enumerate(enumerators))
    if shape == "namespace":
        lines.append("%snamespace %s\n%s{\n%s\tenum Type%s\n%s\t{\n%s,\n%s\t};\n%s}\n" % (
            indent, short, indent, indent, base, indent, vals, indent, indent))
    elif shape == "class":
        lines.append("%senum class %s%s\n%s{\n%s,\n%s};\n" % (indent, short, base, indent, vals, indent))
    else:
        lines.append("%senum %s%s\n%s{\n%s,\n%s};\n" % (indent, short, base, indent, vals, indent))
    return "".join(lines)


class Gen:
    def __init__(self, repo, out):
        self.repo = repo
        self.out = out
        self.facts, self.by_name = load_facts(repo)
        self.unsure = []
        self.candidates = []   # (class, cpp, tag): UNSURE members declared only in a candidate run
        self.skipped = []
        self.used_entries = set()
        # Types that appear as "X()" in a default argument of a facts signature are proven
        # default-constructible by the facts themselves.
        self.default_ctor_types = set()
        for c in self.by_name.values():
            for m in c["members"]:
                for t in re.findall(r"=\s*([A-Z]\w+)\(\)", m["cpp"]):
                    self.default_ctor_types.add(t)

    def write(self, rel, text):
        path = os.path.join(self.out, rel)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="ascii") as fh:
            fh.write(text)

    # -- class body ----------------------------------------------------------------------------
    def class_code(self, entry):
        name = entry["name"]
        kind = entry["kind"]
        members = entry["members"]
        self.used_entries.add(name)
        if name in ENUMS:
            enumerators = []
            for m in members:
                if m["confidence"] == "UNSURE":
                    self.unsure.append((name, m["cpp"]))
                    continue
                enumerators.append(m["cpp"].split("::")[-1].strip())
            return enum_block(name, enumerators)
        if name == "GEngine":
            return self.gengine_code(entry)
        if name == "IPlatformFile":
            return self.platform_file_code(entry)
        if name in ("RHI",):
            for m in members:
                self.unsure.append((name, m["cpp"]))
            return "// facts entry RHI: every member is UNSURE -> nothing declared.\n"

        base = BASE_OVERRIDE.get(name, entry.get("base") or None) if name in BASE_OVERRIDE else (entry.get("base") or None)
        is_uobject = name == "UObject" or (base is not None and name[0] in "UA" and name[1:2].isupper())
        key = "struct" if kind == "struct" else "class"
        head = "%s %s" % (key, name)
        bases = ([base] if base else []) + EXTRA_BASES.get(name, [])
        if bases:
            head += " : " + ", ".join("public %s" % b for b in bases)
        body = []
        nested_enums = {}
        sections = {"public": [], "protected": [], "private": []}
        if is_uobject:
            if name == "UObject":
                body.append("public:\n\tusing ThisClass = UObject;\n\tstatic UClass* StaticClass();\n\tUObject();\n"
                            "\tvirtual ~UObject();\n\tUObject(UObject&&) = delete;\n\tUObject(const UObject&) = delete;\n")
            else:
                body.append("\t%s(%s, %s)\n" % (ENGINE_UCLASS, name, base))
        elif name in self.default_ctor_types:
            sections["public"].append("\t%s();  // default-constructible: used as a default argument in the facts" % name)
        if name == "FCanvasItem":
            sections["protected"].append("\texplicit FCanvasItem(const FVector2D& InPosition);")
        for m in members:
            cpp = m["cpp"].strip()
            if cpp.startswith("unreal.") or m["kind"] in ("macro",):
                self.skipped.append((name, cpp, "python/macro form"))
                continue
            tag = m.get("candidate")
            if tag:
                if m["confidence"] != "UNSURE" or not re.match(r"^[a-z][a-z0-9_]*$", tag):
                    raise SystemExit("gen_stubs: candidate %s::%s must be UNSURE with a snake_case tag" % (name, cpp))
                self.candidates.append((name, cpp, tag))
            elif m["confidence"] == "UNSURE":
                self.unsure.append((name, cpp))
                sections["public"].append("\t// UNSURE, not declared: %s" % cpp)
                continue
            if m["kind"] == "enumerator":
                qual = cpp.rsplit("::", 1)[0]
                if qual.startswith(name + "::"):
                    qual = qual[len(name) + 2:]
                nested_enums.setdefault(qual, []).append(cpp.split("::")[-1])
                continue
            tm = TEMPLATE_MEMBERS.get((name, m["name"]))
            ex = EXACT_MEMBERS.get((name, m["name"]))
            if tm:
                decl = tm
            elif ex:
                if cpp != ex[0]:
                    raise SystemExit("gen_stubs: EXACT_MEMBERS entry %s::%s expects the facts to read %r, they read %r"
                                     % (name, m["name"], ex[0], cpp))
                decl = ex[1]
            else:
                decl = cpp
                if "/" in decl and "operator" not in decl:
                    self.skipped.append((name, cpp, "not a declaration"))
                    continue
                decl = decl.replace("FPlatformFileManager::Get()", "Get()")
                if m["kind"] in ("method", "static", "function"):
                    decl = rewrite_defaults(decl)
                if decl.startswith("friend ") or not decl.endswith(";"):
                    decl = decl + ";"
                if m.get("deprecated"):
                    # UE_DEPRECATED(<version>, ...) in the real engine: declared [[deprecated]]; the mock
                    # compile turns every use into an error (-Werror=deprecated-declarations).
                    decl = '[[deprecated("UE_DEPRECATED(%s) in the real engine - see docs/ue_api_facts.json")]] %s' % (
                        m["deprecated"], decl)
            acc = ACCESS.get((name, m["name"]), "public")
            if any(g[0] == name and g[1] == m["name"] and cpp.startswith(g[2]) for g in REQUIRES_GUARDED):
                decl = "#ifndef STUB_FALLBACK_BRANCHES  // behind a requires-check in the shell\n\t%s\n#endif" % decl
            if tag:
                decl = ("#ifdef STUB_CANDIDATE_%s  // UNSURE candidate: declared only in the mock compile's candidate run\n"
                        "\t%s\n#endif" % (tag.upper(), decl))
            sections[acc].append("\t" + decl)
        for qual, enumerators in nested_enums.items():
            full = name + "::" + qual if (name + "::" + qual) in ENUMS else qual
            block = enum_block(full, enumerators, "\t")
            if full.startswith(name + "::"):
                sections["public"].insert(0, block.rstrip("\n"))
            else:
                body.insert(0, "@OUTSIDE@" + enum_block(full, enumerators))
        text = ""
        for b in list(body):
            if b.startswith("@OUTSIDE@"):
                text += b[len("@OUTSIDE@"):] + "\n"
                body.remove(b)
        text += head + "\n{\n" + "".join(body)
        for acc in ("public", "protected", "private"):
            if sections[acc]:
                text += "%s:\n%s\n" % (acc, "\n".join(sections[acc]))
        text += "};\n"
        return text

    def platform_file_code(self, entry):
        # The facts entry mixes FPlatformFileManager::Get / GetPlatformFile and IPlatformFile methods.
        mgr, pf = [], []
        for m in entry["members"]:
            cpp = m["cpp"]
            if m["confidence"] == "UNSURE":
                self.unsure.append(("IPlatformFile", cpp))
            elif "FPlatformFileManager::Get()" in cpp:
                mgr.append("\tstatic FPlatformFileManager& Get();")
            elif m["name"] == "GetPlatformFile":
                mgr.append("\t" + cpp + ";")
            else:
                pf.append("\tvirtual " + cpp + ";")
        return ("class IPlatformFile\n{\npublic:\n%s\n};\n\nclass FPlatformFileManager\n{\npublic:\n%s\n};\n"
                % ("\n".join(pf), "\n".join(mgr)))

    def gengine_code(self, entry):
        lines = []
        for m in entry["members"]:
            if m["confidence"] == "UNSURE":
                self.unsure.append(("GEngine", m["cpp"]))
                continue
            lines.append("\t" + rewrite_defaults(m["cpp"]) + ";")
        return ("class UEngine : public UObject\n{\n\t%s(UEngine, UObject)\npublic:\n%s\n};\n\n"
                "extern UEngine* GEngine;\n" % (ENGINE_UCLASS, "\n".join(lines)))

    # -- headers -------------------------------------------------------------------------------
    def header(self, rel, spec):
        entries = spec["classes"]
        hdr = ["// %s - GENERATED by native/ue_stubs/gen_stubs.py from docs/ue_api_facts.json. Do not edit." % rel,
               "// Facts entries: %s" % ", ".join(entries),
               "// Only VERIFIED / KNOWN members are declared; UNSURE ones appear as comments.",
               "#pragma once", "", '#include "CoreMinimal.h"']
        for inc in spec.get("includes", []):
            hdr.append('#include "%s"' % inc)
        if any(e.startswith(("U", "A")) for e in entries) or "BLUEPRINT" in spec.get("pre", ""):
            if "UObject/Object.h" not in spec.get("includes", []) and rel != "UObject/Object.h":
                pass
        hdr.append("")
        for f in spec.get("fwd", []):
            hdr.append(f + ";")
        if spec.get("fwd"):
            hdr.append("")
        pre = spec.get("pre", "")
        for key, snip in PRE_SNIPPETS.items():
            pre = pre.replace(key, snip)
        if pre:
            hdr.append(pre)
        if spec.get("template_hand"):
            hdr.append(TEMPLATE_HAND[spec["template_hand"]])
        for e in entries:
            entry = self.by_name.get(e)
            if entry is None:
                raise SystemExit("gen_stubs: facts entry %r (for %s) not found in ue_api_facts.json" % (e, rel))
            if spec.get("template_hand") and e in ("TJsonReaderFactory", "TJsonWriterFactory"):
                self.used_entries.add(e)
                continue
            hdr.append(self.class_code(entry))
        self.write(rel, "\n".join(hdr) + "\n")

    def run(self):
        if os.path.isdir(self.out):
            shutil.rmtree(self.out)
        os.makedirs(self.out)
        hand = os.path.join(HERE, "handwritten")
        for root, _dirs, files in os.walk(hand):
            for f in files:
                src = os.path.join(root, f)
                rel = os.path.relpath(src, hand)
                dst = os.path.join(self.out, rel)
                os.makedirs(os.path.dirname(dst), exist_ok=True)
                shutil.copyfile(src, dst)
        for rel, ents in HANDWRITTEN_REAL.items():
            if not os.path.exists(os.path.join(self.out, rel)):
                raise SystemExit("gen_stubs: handwritten header missing: " + rel)
            self.used_entries.update(ents)
        for rel, (inc, ents) in CORE_WRAPPERS.items():
            self.used_entries.update(ents)
            self.write(rel, "// %s - GENERATED wrapper. Facts entries: %s (handwritten in %s).\n#pragma once\n\n"
                            '#include "%s"\n' % (rel, ", ".join(ents), inc, inc))
        self.write("CoreMinimal.h", "// CoreMinimal.h - GENERATED wrapper: core containers, strings, math, shared "
                                    "pointers.\n// Not included: logging, UObject, paths, files, JSON, StringConv.\n"
                                    "#pragma once\n\n" + "".join('#include "%s"\n' % i for i in COREMINIMAL_INCLUDES))
        for rel, spec in HEADERS.items():
            self.header(rel, spec)
        for cls, mname, prefix in REQUIRES_GUARDED:
            hits = [m for m in self.by_name[cls]["members"] if m["name"] == mname and m["cpp"].strip().startswith(prefix)]
            if len(hits) != 1:
                raise SystemExit("gen_stubs: REQUIRES_GUARDED entry %s::%s matches %d facts members" % (cls, mname, len(hits)))
        missing = sorted(set(self.by_name) - self.used_entries - SKIP_CLASSES)
        if missing:
            raise SystemExit("gen_stubs: facts entries with side=cpp not mapped to any header: %s" % missing)
        return self


TEMPLATE_HAND = {
    "json_reader": (
        "template <class CharType = TCHAR>\nclass TJsonReader\n{\n};\n\n"
        "template <class CharType = TCHAR>\nclass TJsonReaderFactory\n{\npublic:\n"
        "\tstatic TSharedRef<TJsonReader<CharType>> Create(const FString& JsonString);\n};\n"),
    "json_writer": (
        "template <class CharType = TCHAR>\nclass TPrettyJsonPrintPolicy\n{\n};\n\n"
        "template <class CharType = TCHAR, class PrintPolicy = TPrettyJsonPrintPolicy<CharType>>\nclass TJsonWriter\n{\n};\n\n"
        "template <class CharType = TCHAR, class PrintPolicy = TPrettyJsonPrintPolicy<CharType>>\nclass TJsonWriterFactory\n{\npublic:\n"
        "\tstatic TSharedRef<TJsonWriter<CharType, PrintPolicy>> Create(FString* const InStream);\n};\n"),
}

# ----------------------------------------------------------------------------------------------
# X.generated.h for shell headers
# ----------------------------------------------------------------------------------------------
UTYPE_RE = re.compile(r"^\s*(UCLASS|USTRUCT)\s*\(")
DECL_RE = re.compile(r"^\s*(class|struct)\s+(?:\w+_API\s+)?(\w+)\s*(?::\s*public\s+(\w+))?")


def gen_uht(repo, out, shell=None):
    shell = shell or os.path.join(repo, "Sunturn", "Source", "Sunturn", "Shell")
    uht = os.path.join(out, "uht")
    os.makedirs(uht, exist_ok=True)
    made = []
    for f in sorted(os.listdir(shell)):
        if not f.endswith(".h"):
            continue
        path = os.path.join(shell, f)
        with open(path, encoding="utf-8", errors="replace") as fh:
            lines = fh.read().split("\n")
        base = f[:-2]
        if not any(re.search(r'#include\s+"%s\.generated\.h"' % re.escape(base), l) for l in lines):
            continue
        file_id = "FID_Shell_%s_h" % base
        defs = []
        pending = None
        current = None
        for i, l in enumerate(lines, 1):
            m = UTYPE_RE.match(l)
            if m:
                pending = m.group(1)
                continue
            if pending:
                d = DECL_RE.match(l)
                if d:
                    current = (pending, d.group(2), d.group(3))
                    pending = None
                continue
            if "GENERATED_BODY" in l and current and not l.strip().startswith("//"):
                kind, cname, cbase = current
                parts = ["public:"]
                if cbase:
                    parts.append("using Super = %s;" % cbase)
                parts.append("using ThisClass = %s;" % cname)
                if kind == "UCLASS":
                    parts.append("static UClass* StaticClass();")
                    parts.append("%s(%s&&) = delete;" % (cname, cname))
                    parts.append("%s(const %s&) = delete;" % (cname, cname))
                else:
                    parts.append("static UScriptStruct* StaticStruct();")
                parts.append("private:")
                defs.append("#define %s_%d_GENERATED_BODY %s" % (file_id, i, " ".join(parts)))
                current = None
        text = ["// %s.generated.h - GENERATED by native/ue_stubs/gen_stubs.py (stand-in for UHT output)." % base,
                "#ifdef CURRENT_FILE_ID", "#undef CURRENT_FILE_ID", "#endif",
                "#define CURRENT_FILE_ID %s" % file_id] + defs
        with open(os.path.join(uht, base + ".generated.h"), "w", encoding="ascii") as fh:
            fh.write("\n".join(text) + "\n")
        made.append(base + ".generated.h")
    return made


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", default=DEFAULT_REPO)
    ap.add_argument("--out", default=os.path.join(HERE, "include"))
    ap.add_argument("--quiet", action="store_true")
    ap.add_argument("--shell", default=None, help="shell source dir (for the .generated.h stand-ins)")
    a = ap.parse_args()
    g = Gen(a.repo, a.out).run()
    made = gen_uht(a.repo, a.out, a.shell)
    if not a.quiet:
        print("gen_stubs: %d engine headers, %d handwritten, %d .generated.h; %d UNSURE members left out"
              % (len(HEADERS) + len(CORE_WRAPPERS) + 1, len(HANDWRITTEN_REAL), len(made), len(g.unsure)))
        for c, cpp in g.unsure:
            print("  UNSURE (not declared): %s :: %s" % (c, cpp))
        for c, cpp, tag in g.candidates:
            print("  candidate %s (declared only with -DSTUB_CANDIDATE_%s): %s :: %s" % (tag, tag.upper(), c, cpp))
    return 0


if __name__ == "__main__":
    sys.exit(main())
