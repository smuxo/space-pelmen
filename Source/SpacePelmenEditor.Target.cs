using UnrealBuildTool;

public class SpacePelmenEditorTarget : TargetRules
{
    public SpacePelmenEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("SpacePelmen");
        if (Target.Platform == UnrealTargetPlatform.Win64 || Target.Platform == UnrealTargetPlatform.Linux)
        {
            string Editor = Target.Platform == UnrealTargetPlatform.Win64 ? "Win64/UnrealEditor-Cmd.exe" : "Linux/UnrealEditor";
            string Command = "\"$(EngineDir)/Binaries/" + Editor + "\" \"$(ProjectFile)\" -run=pythonscript -script=\"$(ProjectDir)/Tools/BuildArt.py\" -unattended -nop4 -nosplash -nullrhi -stdout -FullStdOutLogOutput";
            if (Target.Platform == UnrealTargetPlatform.Win64)
            {
                PostBuildSteps.Add("if not exist \"$(ProjectDir)/Saved/ArtReady.txt\" " + Command + " || exit /b 1");
                PostBuildSteps.Add("if not exist \"$(ProjectDir)/Saved/ArtReady.txt\" exit /b 1");
            }
            else
            {
                PostBuildSteps.Add("if [ ! -f \"$(ProjectDir)/Saved/ArtReady.txt\" ]; then " + Command + " || exit 1; fi");
                PostBuildSteps.Add("test -s \"$(ProjectDir)/Saved/ArtReady.txt\" || exit 1");
            }
        }
    }
}
