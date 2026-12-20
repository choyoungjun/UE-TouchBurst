using UnrealBuildTool;
public class TouchBurst : ModuleRules
{
    public TouchBurst(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "DeveloperSettings", "Niagara" });
        PrivateDependencyModuleNames.AddRange(new[] { "InputCore", "Slate", "SlateCore", "NiagaraCore", "RenderCore", "RHI" });
    }
}
