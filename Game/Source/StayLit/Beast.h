#pragma once
#include "CoreMinimal.h"
#include "Mocap.h"
class UPrimitiveComponent;class AActor;
// A person's body on hands and feet: half wolf, half spider. Patient Zero moves like this (BossBeast.inl says when and why).
// Nothing here is recorded. Every hand and foot has a place on the real ground and keeps it until it is lifted, so nothing slides; spine,
// shoulder blades and head are laid over that. The game thread walks it (FBeast), the worker only bends the bones (BeastPose).
// What it is built on: a gallop is a push of both feet, a stretched flight with a hollow back, both hands landing and pulling, and a gathered
// flight with a round back while the feet come past outside the hands. Slowly it is hind foot, then the hand on the same side. In between it
// scuttles in crosswise pairs with short quick steps, as spiders do. The head stays level and quiet through all of it.
namespace Night {
enum EBeastLimb:int32 {HandL,HandR,FootL,FootR,BeastLimbs};
enum EBeastMode:uint8 {BeastProwls,BeastSniffs,BeastHolds,BeastCalls,BeastRuns,BeastCoils,BeastLands,BeastFalls};
// One finished picture of it, never changed once handed over. All of it in the world.
struct FBeastPose {
 float On=0,Jaw=.2f;FVector Hip=FVector::ZeroVector,Chest=FVector::ZeroVector,Skull=FVector::ZeroVector; // the middle of the hip joints, of the shoulder joints, and where the head would like to be
 FQuat HipQ=FQuat::Identity,ChestQ=FQuat::Identity,Head=FQuat::Identity; // Z along the spine to the head, X where the chest points; Head: X where the face points
 FVector Tip[BeastLimbs],Pole[BeastLimbs],Along[BeastLimbs],Up[BeastLimbs],Toe[2]; // wrist or ankle, where the elbow or knee goes, where fingers or toes point, back of the hand; Toe: how the toes lie
};
void BeastPose(const FBeastPose& P,TArray<FTransform,TInlineAllocator<128>>& C,const FRig& R,const FTransform& World);
struct FBeastAsk {
 FVector Ground=FVector::ZeroVector,Look=FVector::ZeroVector;float Yaw=0,On=1,Snap=9,Tilt=0,Jaw=.2f;uint8 Mode=BeastProwls;const AActor* Self=nullptr;const UWorld* World=nullptr; // Look: a place. Snap: how fast the head gets there. Tilt: how far it lies on its side
};
struct FBeastStep {int32 Limb=0;FVector P=FVector::ZeroVector,N=FVector::UpVector;float Fast=0;TWeakObjectPtr<const UPrimitiveComponent> Floor;};
struct FBeast {
 struct FLimb {FVector At=FVector::ZeroVector,N=FVector::UpVector,Way=FVector::ForwardVector,From=FVector::ZeroVector,FromN=FVector::UpVector,FromWay=FVector::ForwardVector,To=FVector::ZeroVector,ToN=FVector::UpVector,ToWay=FVector::ForwardVector;
  bool Down=true,Solo=false,Spent=false;float U=0,S=0,Hover=0,Off=0,Skid=0;FVector Stray=FVector::ZeroVector;TWeakObjectPtr<const UPrimitiveComponent> Floor;};
 FLimb L[BeastLimbs];TArray<FBeastStep> Steps; // Steps: what came down in this frame
 FVector V=FVector::ZeroVector;float Speed=0,Spin=0,Phase=0,Gallop=0,Duty=.7f;bool Live=false;
 TSharedPtr<FBeastPose,ESPMode::ThreadSafe> Step(const FBeastAsk& A,const FRig& R,float Scale,float D);
private:
 struct FStance {float Hip=52,Chest=44,HandX=20,HandY=40,FootX=18,FootY=42,Round=-12,Heel=20,Back=0;};FStance Now;
 FVector Was=FVector::ZeroVector,SkullAt=FVector::ZeroVector;FRotator Gaze=FRotator::ZeroRotator;float WasYaw=0,FrontZ=0,RearZ=0,Lean=0,Wall=0,Time=0,Lead=1,Trunk=60,Arm=64,Leg=102,Size=1,Hitch=1;
 void Aim(int32 i,const FBeastAsk& A,const FVector& G,float Yaw,float Left,float Half);
 void Land(int32 i);
};
}
class AHollow;
namespace Night {bool BeastOn();bool BeastLow(const AHollow* Z);} // BeastOn: stay.Patient, -NewPatient, -OldPatient. BeastLow: Patient Zero is down on her hands right now
