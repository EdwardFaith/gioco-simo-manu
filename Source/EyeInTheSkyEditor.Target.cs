// EYE IN THE SKY - target dell'editor
using UnrealBuildTool;

public class EyeInTheSkyEditorTarget : TargetRules
{
	public EyeInTheSkyEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("EyeInTheSky");
	}
}
