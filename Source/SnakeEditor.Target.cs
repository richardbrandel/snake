using UnrealBuildTool;
using System.Collections.Generic;

public class SnakeEditorTarget : TargetRules
{
	public SnakeEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Snake");
	}
}
