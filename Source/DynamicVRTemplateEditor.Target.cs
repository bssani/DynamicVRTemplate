using UnrealBuildTool;

public class DynamicVRTemplateEditorTarget : TargetRules
{
	public DynamicVRTemplateEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("DynamicVRTemplate");
		ExtraModuleNames.Add("DynamicVRTemplateEditorTools");
	}
}
