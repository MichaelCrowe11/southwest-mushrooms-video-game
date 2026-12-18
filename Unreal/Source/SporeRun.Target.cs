using UnrealBuildTool;
public class SporeRunTarget : TargetRules {
 public SporeRunTarget(TargetInfo Target) : base(Target) {
  Type = TargetType.Game;
  DefaultBuildSettings = BuildSettingsVersion.V5;
  ExtraModuleNames.Add("SporeRun");
 }
}
