using UnrealBuildTool;

public class SeedsAndSpores : ModuleRules
{
    public SeedsAndSpores(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "ImageCore",
            "Json"
        });

        PrivateDependencyModuleNames.AddRange(new[] { "Sockets", "AssetRegistry" });
        if (Target.Platform == UnrealTargetPlatform.Android)
        {
            PrivateDependencyModuleNames.Add("ApplicationCore");
            AdditionalPropertiesForReceipt.Add("AndroidPlugin", System.IO.Path.Combine(ModuleDirectory, "GardenTouch_APL.xml"));
        }
        PrivateDependencyModuleNames.AddRange(new[] { "InputCore", "Slate", "SlateCore" });
    }
}
