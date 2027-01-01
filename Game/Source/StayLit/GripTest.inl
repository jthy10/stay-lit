// -GripDump=<file>: puts people, guns and ways to carry them together without a picture, writes every bone to the file and leaves.
// Pipeline/Grips draws it with the real skin and measures it. Included by Mocap.cpp.
#include "Misc/CoreDelegates.h"
#include "Misc/CommandLine.h"
#include "HAL/PlatformMisc.h"
struct FGripDump {
 FGripDump(){FCoreDelegates::OnFEngineLoopInitComplete.AddRaw(this,&FGripDump::Run);}
 void Run(){
  FString File;if(!FParse::Value(FCommandLine::Get(),TEXT("GripDump="),File))return;FString Out=TEXT("[");auto Anim=NewObject<UInfectedAnim>(NewObject<USkeletalMeshComponent>(GetTransientPackage()));bool First=true;
  const auto Num=[](const FTransform& T){const FVector P=T.GetLocation();const FQuat Q=T.GetRotation();return FString::Printf(TEXT("[%.3f,%.3f,%.3f,%.5f,%.5f,%.5f,%.5f]"),P.X,P.Y,P.Z,Q.X,Q.Y,Q.Z,Q.W);};
  for(const TCHAR* Path:{TEXT("/Game/Night/Cast/SK_Fields.SK_Fields"),TEXT("/Game/Night/Cast/SK_Tompkins.SK_Tompkins"),TEXT("/Game/Night/Survivors/SK_Man1.SK_Man1"),TEXT("/Game/Night/Survivors/SK_Woman1.SK_Woman1"),TEXT("/Game/Night/Infected/Police_Male_06.Police_Male_06")}){
   auto Mesh=LoadObject<USkeletalMesh>(nullptr,Path);const auto Rig=FRig::For(Mesh);if(!Rig){UE_LOG(LogTemp,Error,TEXT("GRIP no rig %s"),Path);continue;}const auto& R=*Rig;
   for(int32 Look:{5,3,2,21,22,23,4,0})for(int32 Pose=0;Pose<7;Pose++){
    if(!GripOf(Look,1,R))continue;const uint8 Stance=Pose<5?uint8(Pose):uint8(StanceAim);const float Tilt=Pose==5?-40.f:Pose==6?40.f:0.f;const bool Long=Look==3||Look==5;
    FInfectedProxy P(Anim);P.Rig=Rig;auto& W=P.Want;W.Step=1;W.Clip=ClipNamed(TEXT("Soldier_Ready"));W.Upper=W.Clip;W.UpperWeight=.86f;W.Steady=true;W.Aim=FQuat(FRotator(Tilt,0,0));W.Jaw=0;
    const bool Aims=Stance==StanceAim;const float Blade=Aims?(Long?34.f:14.f):Stance==StanceEasy?6.f:12.f;const FQuat4f Chest(FRotator3f(Tilt*.55f,Blade,0)),Face(FRotator3f(Tilt*.85f-2,0,Aims&&Long?5:0));W.Torso=Chest;W.Skull=Face*Chest.Inverse();
    const FTransform Hold=Carriage(Look,Stance,R.Name.Contains(TEXT("Woman")));TakeGun(W,R,Hold,Look);W.Grips.Pull=Pose==0?1:0;FInfectedProxy::FBones C;if(!P.Figure(C))continue;
    const FTransform Gun=GunInHand(R,Look,FTransform::Identity)*C[R.Bone[SHandR]];
    Out+=FString::Printf(TEXT("%s\n{\"who\":\"%s\",\"look\":%d,\"pose\":%d,\"face\":%.2f,\"gun\":%s,\"bones\":["),First?TEXT(""):TEXT(","),*R.Name,Look,Pose,R.Face.Rotator().Yaw,*Num(Gun));First=false;
    for(int32 i=0;i<C.Num();i++)Out+=FString::Printf(TEXT("%s[\"%s\",%d,%s,%s]"),i?TEXT(","):TEXT(""),*Mesh->GetRefSkeleton().GetBoneName(i).ToString(),R.Parent[i],*Num(C[i]),*Num(R.Rest[i]));Out+=TEXT("]}");
   }
  }
  FFileHelper::SaveStringToFile(Out+TEXT("\n]\n"),*File);UE_LOG(LogTemp,Display,TEXT("GRIP dump written to %s"),*File);FPlatformMisc::RequestExit(false);
 }
};
static FGripDump GripDump;
