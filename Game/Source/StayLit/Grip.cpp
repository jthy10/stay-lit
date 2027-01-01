// Which hand lies where on which gun, and where the gun is carried. See Grip.h. The numbers come from Pipeline/Grips.
#include "Grip.h"
#include "Infected.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Components/MeshComponent.h"
#include "Components/SkinnedMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkinnedAsset.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "UnrealEngine.h"
#include "Misc/App.h"
namespace Night {
struct FGripRow {const TCHAR* Who;int32 Look,Side;/* 0 left, 1 right, 2 left, gone round to the side */float P[3],Q[4],Turn[15][4],Pull[3][4];bool Trigger;};
static const FGripRow Rows[]={
#include "GripPoints.inl"
};
bool NewGrips(){FString Show;static const bool On=!FParse::Param(FCommandLine::Get(),TEXT("OldGrips"))&&(FParse::Param(FCommandLine::Get(),TEXT("NewGrips"))||!FParse::Value(FCommandLine::Get(),TEXT("GripShow="),Show));return On;} // the grip test shows the old ones unless it is told otherwise
static int32 SlotOfLook(int32 Look){const int32 t=Look==Rung?9:Look>20&&Look<24?Look-15:Look>=0&&Look<6?Look:-1;return t<FRig::Things?t:-1;} // 0 to 5, then the three other pistols at 6 to 8, the rung at 9
static_assert(FRig::Things>9,"every gun needs its place");
// A person who was solved gets their own numbers. Everybody else gets those of Fields, drawn in or out to the length of their hand.
void FillGrips(FRig& R){
 for(auto& G:R.Grips)for(auto& H:G)H=FGrip();if(!NewGrips()||R.Finger[0][2][0]<0||R.Finger[1][2][0]<0)return;
 for(int32 Pass=0;Pass<2;Pass++)for(const auto& W:Rows){
  const bool Own=R.Name==W.Who;if(Pass?!Own:FCString::Strcmp(W.Who,TEXT("SK_Fields"))!=0)continue;const int32 t=SlotOfLook(W.Look);if(t<0)continue;auto& G=R.Grips[t][W.Side];
  G.Known=true;G.Trigger=W.Trigger;G.P=FVector(W.P[0],W.P[1],W.P[2]);G.Q=FQuat(W.Q[0],W.Q[1],W.Q[2],W.Q[3]).GetNormalized();
  for(int32 i=0;i<15;i++){G.Turn[i]=FQuat4f(W.Turn[i][0],W.Turn[i][1],W.Turn[i][2],W.Turn[i][3]);G.Turn[i].Normalize();}for(int32 i=0;i<3;i++){G.Pull[i]=FQuat4f(W.Pull[i][0],W.Pull[i][1],W.Pull[i][2],W.Pull[i][3]);G.Pull[i].Normalize();}
  if(!Own){const double Long=FVector::Dist(R.Rest[R.Finger[W.Side==1][2][0]].GetLocation(),R.Rest[R.Bone[W.Side==1?SHandR:SHandL]].GetLocation());G.P+=G.Q.RotateVector(FVector(0,W.Side==1?1:-1,0)*(9.5-Long)*.84);}
 }
}
const FGrip* GripOf(int32 Look,int32 Side,const FRig& R){const int32 t=SlotOfLook(Look);return t>=0&&R.Grips[t][Side].Known?&R.Grips[t][Side]:nullptr;}
// Away from the shoulder the front hand goes round to the side of the fore-end: underneath, the forearm would have to turn further than it can.
// It is solved there as well, and on the way between the two it goes along the round of the gun.
float GoneRound(const FTransform& Hold,int32 Look){return Look==3||Look==5?FMath::SmoothStep(4.f,64.f,FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(float(Hold.GetRotation().GetAxisX().X),-1.f,1.f)))):0.f;}
FGrip FrontGrip(int32 Look,const FRig& R,float Round){
 const auto Under=GripOf(Look,0,R);if(!Under)return FGrip();FGrip G=*Under;if(Round<=0||(Look!=3&&Look!=5))return G;const auto Side=GripOf(Look,2,R);
 const FVector Axis(0,0,Look==5?5.65:1.8);const FQuat All(FVector::ForwardVector,FMath::DegreesToRadians(-44.)),Now(FVector::ForwardVector,FMath::DegreesToRadians(-44.*Round));FVector P=G.P-Axis;
 if(Side){P=FMath::Lerp(P,All.UnrotateVector(Side->P-Axis),double(Round));G.Q=FQuat::Slerp(G.Q,All.Inverse()*Side->Q,Round);for(int32 i=0;i<15;i++)G.Turn[i]=FQuat4f::Slerp(G.Turn[i],Side->Turn[i],Round);}
 G.P=Axis+Now.RotateVector(P);G.Q=(Now*G.Q).GetNormalized();return G;
}
// At the start of a map the streamer reaches the hands last, and for some seconds cloth and glove look like rubber.
void KeepSharp(USceneComponent* View){
 if(!View||!FApp::CanEverRender())return;TArray<USceneComponent*> All;View->GetChildrenComponents(true,All);int32 New=0;double Cost=0;static double Whole=0;
 const auto Keep=[&](UStreamableRenderAsset* A){if(!A||A->bForceMiplevelsToBeResident)return;A->bForceMiplevelsToBeResident=true;New++;if(const auto T=Cast<UTexture2D>(A))Cost+=T->CalcTextureMemorySizeEnum(TMC_AllMipsBiased)/1048576.;};
 for(const auto C:All)if(const auto M=Cast<UMeshComponent>(C)){TArray<UTexture*> Of;M->GetUsedTextures(Of,GetCachedScalabilityCVars().MaterialQualityLevel);for(const auto T:Of)Keep(Cast<UTexture2D>(T));
  if(const auto K=Cast<USkinnedMeshComponent>(M))Keep(K->GetSkinnedAsset());else if(const auto X=Cast<UStaticMeshComponent>(M))Keep(X->GetStaticMesh());}
 if(New){Whole+=Cost;UE_LOG(LogTemp,Display,TEXT("SHARP hands and gun: %d more kept in full, %.1f MB, together %.1f MB"),New,Cost,Whole);}
}
FVector StockOf(int32 Look){return Look==5?FVector(-32.8,0,1.5):Look==3?FVector(-33,0,-1.5):FVector::ZeroVector;}
static double LineOf(int32 Look){return Look==5?11.3:Look==3?8.6:Look==4?10:6.4;}
FVector SightOf(int32 Look){return FVector(-8,0,LineOf(Look));}
FTransform Carriage(int32 Look,uint8 Stance,bool Small){
 const double Near=Small?.90:1;const bool Long=Look==3||Look==5;
 if(!Long){
  switch(Stance){case StanceLow:return FTransform(FRotator(-32,-4,0),FVector(41*Near,3,-34*Near));case StanceRun:return FTransform(FRotator(-20,-10,0),FVector(36*Near,3,-27*Near));case StanceEasy:return FTransform(FRotator(-42,-4,0),FVector(37*Near,3,-35*Near));case StanceHigh:return FTransform(FRotator(24,-10,0),FVector(30*Near,5,6));}
  if(Look==4)return FTransform(FQuat::Identity,FVector(54*Near,5,Small?13:14)); // a deep grip: held as high as a pistol it bends the wrists to their end
  return FTransform(FQuat::Identity,FVector(54*Near,3,Small?18:20));
 }
 // The place of the butt and the way the gun points; the grip follows from the two.
 FRotator Way(0,0,4);FVector Butt(1,12,15);
 switch(Stance){case StanceLow:Way=FRotator(-28,-52,14);Butt=FVector(8,17,0);break;case StanceRun:Way=FRotator(-20,-62,10);Butt=FVector(9,19,-2);break;case StanceEasy:Way=FRotator(-38,-58,14);Butt=FVector(8,18,-1);break;case StanceHigh:Way=FRotator(40,-42,0);Butt=FVector(13,17,-16);break;}
 if(Small)Butt=FVector(Butt.X,Butt.Y*.88,Butt.Z*.9);const FQuat Q(Way);return FTransform(Q,Butt-Q.RotateVector(StockOf(Look)));
}
void TakeGun(FInfectedPose& W,const FRig& R,const FTransform& Hold,int32 Look,float Away,const FVector& Aside){
 W.Hold=true;auto& G=W.Grips;{const float Keep=G.Sunk;G=FHolding();G.Sunk=Keep;}const float Off=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(float(Hold.GetRotation().GetAxisX().X),-1.f,1.f))); // how far the gun points away from the aim
 const bool Long=Look==3||Look==5;
 for(int32 s=0;s<2;s++)if(const auto H=GripOf(Look,s,R)){G.Thing[s]=Look;W.Hand[s]=Hold.TransformPosition(H->P);W.Palm[s]=Hold.GetRotation()*H->Q;}
 if(Long){G.Butt=Hold.TransformPosition(StockOf(Look));G.Round=GoneRound(Hold,Look);G.Shoulder=1-G.Round;G.Cheek=1-FMath::SmoothStep(4.f,30.f,Off);G.Pole[1].Y=FMath::Lerp(.15,-.1,double(G.Shoulder)); // the trigger elbow hangs
  if(G.Thing[0]>=0){const FGrip H=FrontGrip(Look,R,G.Round);W.Hand[0]=Hold.TransformPosition(H.P);W.Palm[0]=Hold.GetRotation()*H.Q;}}
 else if(Look==0){G.Pole[0]=FVector(-.1,-.5,-1);G.Pole[1]=FVector(-.3,.45,-1);} // the pickaxe has no sights
 else{G.Cheek=.45f*(1-FMath::SmoothStep(4.f,30.f,Off));G.Pole[0]=FVector(-.1,-.75,-1);G.Pole[1]=FVector(-.1,.75,-1);}
 G.Sight=Hold.TransformPosition(SightOf(Look));
 if(Away>0){
  // The elbow turns along with the arm on its way to the pouch: with a fixed direction it would flip where the arm points the same way. There the hand hangs from the forearm.
  const FVector Top(-2,-17,14),From=(W.Hand[0]-Top).GetSafeNormal();W.Hand[0]=FMath::Lerp(W.Hand[0],Aside,double(Away));
  G.Pole[0]=FQuat::FindBetweenNormals(From,(W.Hand[0]-Top).GetSafeNormal()).RotateVector(G.Pole[0].GetSafeNormal())+FVector(0,-.5,0)*Away;G.Free[0]=.7f*Away*FMath::SmoothStep(6.,20.,-Aside.Z);
  for(float& V:G.Shut[0])V=1-.75f*FMath::Sin(Away*UE_PI);}
}
FTransform GunInHand(const FRig& R,int32 Look,FTransform Else){
 const auto H=GripOf(Look,1,R);if(!H)return Else;const FQuat Turn=H->Q*R.Grasp[1]*R.Face.Inverse()*R.Rest[R.Bone[SHandR]].GetRotation();return FTransform::Identity.GetRelativeTransform(FTransform(Turn,H->P));
}
}
