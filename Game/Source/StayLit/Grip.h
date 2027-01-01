#pragma once
#include "CoreMinimal.h"
#include "Mocap.h"
struct FInfectedPose;
// How hands close round things and how guns are carried. The grips themselves are solved beforehand on the real models, skin on
// metal (Pipeline/Grips), and stand in GripPoints.inl; the game only looks them up and lays the fingers on.
namespace Night {
enum EStance:uint8 {StanceAim,StanceLow,StanceRun,StanceEasy,StanceHigh,Stances};
bool NewGrips();                                                    // on for everybody; -OldGrips brings the old hands back
void FillGrips(FRig& R);
constexpr int32 Rung=30;                                            // not a gun: a level round bar 4 cm thick as on a ladder, its middle at zero, y along it, x ahead into the ladder
const FGrip* GripOf(int32 Look,int32 Side,const FRig& R);           // Look as ARunner::GunLook(); null where nothing was solved
float GoneRound(const FTransform& Hold,int32 Look);                 // 0: the front hand lies under the fore-end, 1: at its side, because the gun points far away from the aim
FGrip FrontGrip(int32 Look,const FRig& R,float Round);              // and its grip there, fingers and all
FTransform Carriage(int32 Look,uint8 Stance,bool Small);            // where the gun is, measured from the chest along the aim
FVector StockOf(int32 Look);                                        // the middle of its butt, zero without one
FVector SightOf(int32 Look);                                        // the middle of the line of sight over it
void TakeGun(FInfectedPose& W,const FRig& R,const FTransform& Hold,int32 Look,float Away=0,const FVector& Aside=FVector::ZeroVector);
FTransform GunInHand(const FRig& R,int32 Look,FTransform Else);      // the gun seen from the right hand's bone: always the same while it is held
void KeepSharp(USceneComponent* View);                              // hands, sleeves and gun before the player's own eyes: their textures are loaded in full at once and stay so
// A hand that takes something, as FHolding::Shut wants it. Till: seconds until the palm touches the thing, below zero afterwards. Way: how
// long the hand is under way. It opens wider than the thing until two thirds of the way, comes in half closed, and once the palm is there the fingers
// close one after the other: middle, ring, first, little, the thumb last.
inline void Taking(float Till,float Way,float Shut[5]){
 static constexpr float Late[5]={.12f,.05f,0,.03f,.08f};const float T=1-FMath::Clamp(Till/FMath::Max(.05f,Way),0.f,1.f);
 for(int32 f=0;f<5;f++)Shut[f]=Till>0?(T<.66f?FMath::Lerp(.55f,0.f,FMath::SmoothStep(0.f,.66f,T)):.45f*FMath::SmoothStep(.66f,1.f,T)):FMath::Lerp(.45f,1.f,FMath::SmoothStep(0.f,.13f,-Till-Late[f]));
}
// And one that lets go: the thumb first, the middle finger last. Gone: seconds since it began; after 0.25 the hand is off the thing, and then it hangs loosely again.
inline void Leaving(float Gone,float Shut[5]){
 static constexpr float Late[5]={0,.07f,.12f,.09f,.04f};for(int32 f=0;f<5;f++)Shut[f]=FMath::Lerp(FMath::Lerp(1.f,.1f,FMath::SmoothStep(0.f,.13f,Gone-Late[f])),.55f,FMath::SmoothStep(.35f,.8f,Gone));
}
}
