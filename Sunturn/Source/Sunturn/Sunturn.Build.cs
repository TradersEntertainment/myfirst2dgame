// Build rules for the one runtime module "Sunturn".
//
// The module folder holds two kinds of code:
//   Core/   portable C++ (standard library only, no Unreal headers), written and tested elsewhere
//   Shell/  Unreal glue (the only place Unreal headers appear)
// UnrealBuildTool compiles every .cpp below this folder, both kinds alike. The shell already
// uses one core file: Shell/SunturnFiles.cpp reads JSON with Core/st_json.h (so no engine JSON
// module is needed).
using System.IO;
using UnrealBuildTool;

public class Sunturn : ModuleRules
{
	public Sunturn(ReadOnlyTargetRules Target) : base(Target)
	{
		// No precompiled header: every .cpp includes exactly the headers it uses. Core files
		// therefore never see an Unreal header, and a missing include shows up here, not later.
		PCHUsage = PCHUsageMode.NoPCHs;

		// No unity blobs: each .cpp is compiled on its own (core and shell never share a
		// translation unit, so names cannot collide and missing includes cannot hide).
		bUseUnity = false;

		// C++20 (the core is written to compile as C++17 and C++20).
		CppStandard = CppStandardVersion.Cpp20;

		// Lets shell code write #include "Shell/SunturnDirector.h" and, later,
		// #include "Core/st_game.h" (paths relative to this folder).
		PrivateIncludePaths.Add(ModuleDirectory);

		// Exceptions and RTTI stay OFF (engine default) - the core is written without them.

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine",   // UObject, actors, components, canvas, audio
			"InputCore",                       // FKey / EKeys (keyboard and gamepad polling)
			"SlateCore"                        // FSlateFontInfo (TTF fonts for the canvas HUD)
		});
	}
}
