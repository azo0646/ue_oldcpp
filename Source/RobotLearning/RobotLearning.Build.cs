using UnrealBuildTool;
public class RobotLearning : ModuleRules {
 public RobotLearning(ReadOnlyTargetRules Target) : base(Target) { PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs; PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","InputCore","LearningAgents","LearningAgentsTraining"}); }
}
