using UnrealBuildTool;
public class SporeRun : ModuleRules {
 public SporeRun(ReadOnlyTargetRules Target) : base(Target) {
  PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore"});
 }
}
