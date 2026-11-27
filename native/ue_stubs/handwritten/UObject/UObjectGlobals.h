// UObject/UObjectGlobals.h - NewObject, LoadObject, StaticLoadObject, Cast, IsValid, LOAD_*
// (facts entry "UObjectGlobals"; UNSURE StaticFindObject is not declared). Handwritten.
#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

class UPackageMap;
class FLinkerInstancingContext;

enum ELoadFlags
{
	LOAD_None = 0,
	LOAD_NoWarn = 0x00000010,
	LOAD_Quiet = 0x00002000,
};

// Facts: NewObject (VERIFIED in its three-argument form: NewObject<UFont>(this, NAME_None, RF_Transient)
// compiled with UE 5.8.4). Not a catch-all: exactly (Outer, Name, Flags); EObjectFlags is in ObjectMacros.h.
template <class T>
T* NewObject(UObject* Outer, FName Name = NAME_None, EObjectFlags Flags = RF_NoFlags)
{
	static_assert(std::is_base_of_v<UObject, T>, "NewObject<T>: T must be a UObject class");
	(void)Outer;
	(void)Name;
	(void)Flags;
	return nullptr;
}

template <class T>
T* LoadObject(UObject* Outer, const TCHAR* Name, const TCHAR* Filename = nullptr, uint32 LoadFlags = LOAD_None,
	UPackageMap* Sandbox = nullptr)
{
	static_assert(std::is_base_of_v<UObject, T>, "LoadObject<T>: T must be a UObject class");
	(void)Outer;
	(void)Name;
	(void)Filename;
	(void)LoadFlags;
	(void)Sandbox;
	return nullptr;
}

UObject* StaticLoadObject(UClass* Class, UObject* InOuter, const TCHAR* Name, const TCHAR* Filename = nullptr,
	uint32 LoadFlags = LOAD_None, UPackageMap* Sandbox = nullptr, bool bAllowObjectReconciliation = true,
	const FLinkerInstancingContext* InstancingContext = nullptr);

// Cast works without RTTI in the engine (UClass checks). Both sides must be UObject classes.
template <class To, class From>
To* Cast(From* Src)
{
	static_assert(std::is_base_of_v<UObject, To>, "Cast<To>: To must be a UObject class");
	static_assert(std::is_base_of_v<UObject, std::remove_cv_t<From>>, "Cast<To>(From*): From must be a UObject class");
	(void)Src;
	return nullptr;
}

bool IsValid(const UObject* Test);
