using UnrealBuildTool;

public class FoliageMCPToolset : ModuleRules
{
    public FoliageMCPToolset(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "ToolsetRegistry" });
        PrivateDependencyModuleNames.AddRange(new[] { "Foliage", "StaticMeshEditor", "UnrealEd" });
    }
}
