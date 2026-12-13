using UnrealBuildTool;
public class RobotLearningEditor : ModuleRules {
 public RobotLearningEditor(ReadOnlyTargetRules Target) : base(Target) { PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs; PrivateDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","RobotLearning","UnrealEd","BlueprintGraph","Kismet","KismetCompiler","AssetRegistry","LearningAgents","LearningAgentsTraining"}); }
}
