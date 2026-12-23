using UnrealBuildTool;
public class StayLitEditorTarget:TargetRules{
 public StayLitEditorTarget(TargetInfo t):base(t){
 Type=TargetType.Editor;
 DefaultBuildSettings=BuildSettingsVersion.Latest;
 IncludeOrderVersion=EngineIncludeOrderVersion.Latest;
 ExtraModuleNames.Add("StayLit");
 }
}
