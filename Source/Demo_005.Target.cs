using UnrealBuildTool;
public class Demo_005Target : TargetRules {
 public Demo_005Target(TargetInfo target):base(target){
 Type=TargetType.Game;
 DefaultBuildSettings=BuildSettingsVersion.V5;
 IncludeOrderVersion=EngineIncludeOrderVersion.Unreal5_6;
 ExtraModuleNames.Add("Demo_005");
 }
}
