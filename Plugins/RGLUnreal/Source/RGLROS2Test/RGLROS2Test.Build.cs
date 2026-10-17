using UnrealBuildTool;

public class RGLROS2Test : ModuleRules
{
    public RGLROS2Test(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PrivateDependencyModuleNames.AddRange(new[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "RGLUnreal"
        });
    }
}
