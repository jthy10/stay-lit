#include "JointCheck.h"
#include "Ward.h"
#include "Story.h"
#include "Grip.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EngineUtils.h"
#include "UnrealClient.h"
#include "HAL/CriticalSection.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Parse.h"
namespace Night {
struct FFault {int32 Times=0;double Worst=0;FString Where;};
static FCriticalSection Gate;static TMap<FString,FFault> Faults;static double Told=0;static int64 Bodies=0;static FString Stage; // Stage: what the picture test shows at the moment
bool JointTest(){static const bool On=[]{const bool Y=FParse::Param(FCommandLine::Get(),TEXT("JointTest"));if(Y)FCoreDelegates::OnEnginePreExit.AddStatic(&JointReport);return Y;}();return On;}
void JointNote(const FString& Who,const TCHAR* What,double By,const FString& Where){
 if(!JointTest())return;FScopeLock Lock(&Gate);auto& F=Faults.FindOrAdd(Who+TEXT(" ")+What);F.Times++;if(By>F.Worst){F.Worst=By;F.Where=Where+Stage;}
}
static uint64 Spent=0;static int64 Calls=0,Touched=0;
void JointTime(uint64 Cycles,int32 Put){FScopeLock Lock(&Gate);Spent+=Cycles;Calls++;Touched+=Put;}
void JointReport(){
 FScopeLock Lock(&Gate);if(Calls)UE_LOG(LogTemp,Display,TEXT("JOINT hinges: %.2f microseconds a body, %lld limbs put right in %lld bodies"),FPlatformTime::ToMilliseconds64(Spent)*1000/Calls,Touched,Calls);UE_LOG(LogTemp,Display,TEXT("JOINT report: %lld poses, %d kinds of fault"),Bodies,Faults.Num());Faults.ValueSort([](const FFault& A,const FFault& B){return A.Times>B.Times;});
 for(const auto& F:Faults)UE_LOG(LogTemp,Display,TEXT("JOINT %s: %d times, worst %.1f %s"),*F.Key,F.Value.Times,F.Value.Worst,*F.Value.Where);
}
void JointCheck(const FString& Who,const FTransform* C,const FRig& R,FJointWatch& W,float Step,bool Cut){
 if(!JointTest())return;
 {bool Say=false;{FScopeLock Lock(&Gate);Bodies++;const double Now=FPlatformTime::Seconds();if(Told==0)Told=Now;if(Now-Told>10){Told=Now;Say=true;}}if(Say)JointReport();}
 FQuat G[Slots];FVector P[Slots];const FQuat Back=R.Face.Inverse();
 for(int32 s=0;s<Slots;s++){const int32 B=R.Bone[s];G[s]=(Back*C[B].GetRotation()*R.Rest[B].GetRotation().Inverse()*R.Face*(s==SHandL?R.Grasp[0]:s==SHandR?R.Grasp[1]:R.Align[s]).Inverse()).GetNormalized();P[s]=Back.RotateVector(C[B].GetLocation());}
 const auto Deg=[](double X){return FMath::RadiansToDegrees(X);};
 const auto Over=[&](const TCHAR* What,double Is,double Most){if(Is>Most)JointNote(Who,What,Is-Most,FString::Printf(TEXT("(%.0f, may be %.0f)"),Is,Most));};
 const auto Part=[&](int32 A,int32 B){FQuat Q=(G[A].Inverse()*G[B]).GetNormalized();if(Q.W<0)Q=-Q;return Q;};
 const auto Swing=[&](const FQuat& Q){return Deg(Q.GetAngle());};
 // Hinges: how far, which way, and whether they bend about their own axis.
 const auto Hinge=[&](int32 A,int32 B,int32 E,const FVector& Axis,const TCHAR* Far,const TCHAR* Side,double Most){
  const FVector U=(P[B]-P[A]).GetSafeNormal(),F=(P[E]-P[B]).GetSafeNormal();const double Bend=Deg(FMath::Acos(FMath::Clamp(U|F,-1.,1.)));Over(Far,Bend,Most);if(Bend<14)return;
  const double Off=Deg(FMath::Acos(FMath::Clamp(FVector::CrossProduct(U,F).GetSafeNormal()|G[A].RotateVector(Axis),-1.,1.)));if(Off>28)JointNote(Who,Side,Off-28,FString::Printf(TEXT("(%.0f off its hinge, bent %.0f)"),Off,Bend));};
 Hinge(SArmL,SForearmL,SHandL,FVector(0,0,1),TEXT("left elbow bent too far"),TEXT("left elbow sideways"),146);Hinge(SArmR,SForearmR,SHandR,FVector(0,0,-1),TEXT("right elbow bent too far"),TEXT("right elbow sideways"),146);
 Hinge(SThighL,SCalfL,SFootL,FVector(0,1,0),TEXT("left knee bent too far"),TEXT("left knee sideways"),146);Hinge(SThighR,SCalfR,SFootR,FVector(0,1,0),TEXT("right knee bent too far"),TEXT("right knee sideways"),146);
 for(int32 s=0;s<2;s++){
  const int32 F=s?SForearmR:SForearmL,H=s?SHandR:SHandL;const FVector Out(0,s?1:-1,0);const FQuat Q=Part(F,H);const double T=FMath::UnwindRadians(Q.GetTwistAngle(Out));FQuat V=(FQuat(Out,-T)*Q).GetNormalized(); /* the forearm turns first, then the wrist bends */ if(V.W<0)V=-V;const FVector X=V.ToRotationVector();
  Over(s?TEXT("right wrist up or down"):TEXT("left wrist up or down"),FMath::Abs(Deg(X.X)),70);Over(s?TEXT("right wrist to the side"):TEXT("left wrist to the side"),FMath::Abs(Deg(X.Z)),34);Over(s?TEXT("right forearm twist at the wrist"):TEXT("left forearm twist at the wrist"),FMath::Abs(Deg(T)),85);
  const int32 K=s?SCalfR:SCalfL,A=s?SFootR:SFootL,L=s?SThighR:SThighL;Over(s?TEXT("right ankle"):TEXT("left ankle"),Swing(Part(K,A)),58);
  const FVector Leg=G[SPelvis].UnrotateVector((P[K]-P[L]).GetSafeNormal());Over(s?TEXT("right hip back"):TEXT("left hip back"),Deg(FMath::Atan2(-Leg.X,FMath::Max(.05,-Leg.Z))),38);Over(s?TEXT("right hip out"):TEXT("left hip out"),Deg(FMath::Asin(FMath::Clamp(Leg.Y*Out.Y,-1.,1.))),58);Over(s?TEXT("right hip in"):TEXT("left hip in"),Deg(FMath::Asin(FMath::Clamp(-Leg.Y*Out.Y,-1.,1.))),38);
  const FVector Arm=G[SSpine2].UnrotateVector((P[F]-P[s?SArmR:SArmL]).GetSafeNormal());Over(s?TEXT("right arm behind the back"):TEXT("left arm behind the back"),Deg(FMath::Asin(FMath::Clamp(-Arm.X,-1.,1.))),58);
  Over(s?TEXT("right foot through the floor"):TEXT("left foot through the floor"),R.Ankle*.45-P[A].Z,0);
 }
 Over(TEXT("neck"),Swing(Part(SSpine2,SNeck)),62);Over(TEXT("head on the neck"),Swing(Part(SNeck,SHead)),48);Over(TEXT("head to the chest"),Swing(Part(SSpine2,SHead)),84);
 Over(TEXT("spine 1"),Swing(Part(SPelvis,SSpine)),42);Over(TEXT("spine 2"),Swing(Part(SSpine,SSpine1)),34);Over(TEXT("spine 3"),Swing(Part(SSpine1,SSpine2)),34);
 static const int32 Above[Slots]={-1,SPelvis,SSpine,SSpine1,SSpine2,SNeck,SSpine2,SClavicleL,SArmL,SForearmL,SSpine2,SClavicleR,SArmR,SForearmR,SPelvis,SThighL,SCalfL,SPelvis,SThighR,SCalfR};
 static const TCHAR* Name[Slots]={TEXT("pelvis"),TEXT("spine 1"),TEXT("spine 2"),TEXT("spine 3"),TEXT("neck"),TEXT("head"),TEXT("left shoulder"),TEXT("left upper arm"),TEXT("left forearm"),TEXT("left hand"),TEXT("right shoulder"),TEXT("right upper arm"),TEXT("right forearm"),TEXT("right hand"),TEXT("left thigh"),TEXT("left calf"),TEXT("left foot"),TEXT("right thigh"),TEXT("right calf"),TEXT("right foot")};
 for(int32 s=1;s<Slots;s++){const FQuat Q=Part(Above[s],s);if(W.Seen&&!Cut){const double J=Deg(Q.AngularDistance(W.Was[s]))/FMath::Max(1.f,Step*30);if(J>15)JointNote(Who,*FString::Printf(TEXT("%s jumps"),Name[s]),J,FString::Printf(TEXT("(%.0f degrees in a frame)"),J));}W.Was[s]=Q;}
 W.Seen=true;
}
#include "GripShow.inl"
}
