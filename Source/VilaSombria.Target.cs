using UnrealBuildTool;

public class VilaSombriaTarget : TargetRules
{
    public VilaSombriaTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("VilaSombria");
    }
}
