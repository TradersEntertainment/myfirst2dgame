// Modules/ModuleManager.h - FDefaultGameModuleImpl and IMPLEMENT_PRIMARY_GAME_MODULE
// (facts entry "ModuleManager", KNOWN; UE_API_FACTS.md section 3.3). Handwritten.
// Like the engine macro, the third argument goes through TEXT(), so it must be a plain "literal".
#pragma once

#include "CoreMinimal.h"

class FDefaultGameModuleImpl
{
public:
	FDefaultGameModuleImpl();
};

#define IMPLEMENT_PRIMARY_GAME_MODULE(ModuleImplClass, ModuleName, GameName) \
	[[maybe_unused]] static ModuleImplClass* stub_module_##ModuleName = nullptr; \
	TCHAR stub_GInternalProjectName_##ModuleName[64] = TEXT(GameName)
