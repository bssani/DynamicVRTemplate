using UnrealBuildTool;

public class DynamicVRTemplateTarget : TargetRules
{
	public DynamicVRTemplateTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("DynamicVRTemplate");
	}
}
