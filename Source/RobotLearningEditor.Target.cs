using UnrealBuildTool;
public class RobotLearningEditorTarget : TargetRules {
 public RobotLearningEditorTarget(TargetInfo Target) : base(Target) { Type = TargetType.Editor; DefaultBuildSettings = BuildSettingsVersion.V5; IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_6; ExtraModuleNames.AddRange(new string[]{"RobotLearning","RobotLearningEditor"}); }
}
