using UnrealBuildTool;
public class Demo_005EditorTarget : TargetRules {
 public Demo_005EditorTarget(TargetInfo target):base(target){
 Type=TargetType.Editor;
 DefaultBuildSettings=BuildSettingsVersion.V5;
 IncludeOrderVersion=EngineIncludeOrderVersion.Unreal5_6;
 ExtraModuleNames.Add("Demo_005");
 }
}
