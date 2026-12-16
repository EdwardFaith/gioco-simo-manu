// EYE IN THE SKY - target di gioco (standalone)
using UnrealBuildTool;

public class EyeInTheSkyTarget : TargetRules
{
	public EyeInTheSkyTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("EyeInTheSky");
	}
}
