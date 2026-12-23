using UnrealBuildTool;
public class StayLitTarget:TargetRules{
 public StayLitTarget(TargetInfo t):base(t){
 Type=TargetType.Game;
 DefaultBuildSettings=BuildSettingsVersion.Latest;
 IncludeOrderVersion=EngineIncludeOrderVersion.Latest;
 ExtraModuleNames.Add("StayLit");
 }
}
