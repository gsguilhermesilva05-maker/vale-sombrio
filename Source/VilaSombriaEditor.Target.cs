using UnrealBuildTool;

public class VilaSombriaEditorTarget : TargetRules
{
    public VilaSombriaEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("VilaSombria");
    }
}
