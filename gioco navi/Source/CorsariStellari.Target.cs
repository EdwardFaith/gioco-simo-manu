using UnrealBuildTool;
using System.Collections.Generic;

public class CorsariStellariTarget : TargetRules
{
	public CorsariStellariTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("CorsariStellari");
	}
}
