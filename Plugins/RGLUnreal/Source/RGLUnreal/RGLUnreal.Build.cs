using System.IO;
using UnrealBuildTool;

public class RGLUnreal : ModuleRules
{
    public RGLUnreal(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "DeveloperSettings",
            "Projects",
            "UMG"
        });

        PrivateDependencyModuleNames.AddRange(new[]
        {
            "RenderCore",
            "Slate",
            "SlateCore"
        });

        if (Target.bBuildEditor)
        {
            PrivateDependencyModuleNames.Add("UnrealEd"); // Headless sensor and Scene PIE automation.
        }

        if (Target.Platform != UnrealTargetPlatform.Win64)
        {
            throw new BuildException("RGLUnreal currently supports Win64 only.");
        }

        string ThirdPartyRoot = Path.Combine(PluginDirectory, "Source", "ThirdParty", "RGL");
        string IncludeDir = Path.Combine(ThirdPartyRoot, "include");
        string LibraryPath = Path.Combine(ThirdPartyRoot, "lib", "Win64", "RobotecGPULidar.lib");
        string DllPath = Path.Combine(ThirdPartyRoot, "bin", "Win64", "RobotecGPULidar.dll");

        PublicSystemIncludePaths.Add(IncludeDir);
        PublicAdditionalLibraries.Add(LibraryPath);
        PublicDelayLoadDLLs.Add("RobotecGPULidar.dll");

        RuntimeDependencies.Add(
            "$(TargetOutputDir)/RobotecGPULidar.dll",
            DllPath,
            StagedFileType.NonUFS);

        PublicDefinitions.Add("RGL_UNREAL_WITH_RGL=1");
    }
}
