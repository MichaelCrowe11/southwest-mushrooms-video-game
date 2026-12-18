using UnrealBuildTool;
public class SporeRunEditorTarget : TargetRules {
 public SporeRunEditorTarget(TargetInfo Target) : base(Target) {
  Type = TargetType.Editor;
  DefaultBuildSettings = BuildSettingsVersion.V5;
  ExtraModuleNames.Add("SporeRun");
 }
}
