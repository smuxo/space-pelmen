using UnrealBuildTool;

public class SpacePelmenTarget : TargetRules
{
    public SpacePelmenTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("SpacePelmen");
    }
}
