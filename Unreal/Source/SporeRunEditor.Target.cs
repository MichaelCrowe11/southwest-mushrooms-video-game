using UnrealBuildTool;
public class SporeRunEditorTarget : TargetRules {
 public SporeRunEditorTarget(TargetInfo Target) : base(Target) {
  Type = TargetType.Editor;
  DefaultBuildSettings = BuildSettingsVersion.V8;
  IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
  ExtraModuleNames.Add("SporeRun");
 }
}
