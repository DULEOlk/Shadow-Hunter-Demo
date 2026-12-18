using UnrealBuildTool;
public class Demo_005 : ModuleRules {
 public Demo_005(ReadOnlyTargetRules target):base(target){
 PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
 PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore"});
 }
}
