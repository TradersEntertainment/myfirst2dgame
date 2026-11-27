// SunturnModule.cpp - the game module itself.
// IMPLEMENT_PRIMARY_GAME_MODULE registers the module "Sunturn" with the engine. The default
// implementation (FDefaultGameModuleImpl) is all a game module needs.
#include "Shell/SunturnLog.h"

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogSunturn);

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, Sunturn, "Sunturn");
