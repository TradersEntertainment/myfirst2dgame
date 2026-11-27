// Game target: builds Sunturn as a standalone game (used for packaging / "Standalone Game").
using UnrealBuildTool;
using System.Collections.Generic;

public class SunturnTarget : TargetRules
{
	public SunturnTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Sunturn");
	}
}
