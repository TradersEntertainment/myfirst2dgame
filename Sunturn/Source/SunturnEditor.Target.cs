// Editor target: this is what Visual Studio builds when you press "Local Windows Debugger"
// with the "Development Editor" configuration.
using UnrealBuildTool;
using System.Collections.Generic;

public class SunturnEditorTarget : TargetRules
{
	public SunturnEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Sunturn");
	}
}
