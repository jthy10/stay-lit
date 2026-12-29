using UnrealBuildTool;
public class StayLit:ModuleRules{
 public StayLit(ReadOnlyTargetRules Target):base(Target){
 PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
 PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","InputCore","ApplicationCore","ProceduralMeshComponent","NetCore","PhysicsCore","RHI","RenderCore","Slate","SlateCore","ImageCore","MeshDescription","StaticMeshDescription","Json","HTTP"});
 }
}

