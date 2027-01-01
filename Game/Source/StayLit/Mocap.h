#pragma once
#include "CoreMinimal.h"
class USkeletalMesh;
namespace Night {
// Slots of the captured skeleton, in file order.
enum ESlot:int32 {SPelvis,SSpine,SSpine1,SSpine2,SNeck,SHead,SClavicleL,SArmL,SForearmL,SHandL,SClavicleR,SArmR,SForearmR,SHandR,SThighL,SCalfL,SFootL,SThighR,SCalfR,SFootR,Slots};
struct FClip {
 FString Name;int32 Kind=0,Frames=1;float Distance=0;
 TArray<FVector3f> Hip;TArray<uint8> Feet;TArray<FQuat4f> Turn;
 int32 Onset=0; // first frame of a left step, used to match strides when gaits change
 void Sample(float Frame,FQuat4f* Out,FVector3f& Pelvis,bool* Contact) const;
};
const TArray<FClip>& Clips();
int32 ClipNamed(const TCHAR* Name);
// One hand on one thing. P and Q: the wrist seen from the thing, Q in the canonical hand (fingers along +-y, palm to -z).
// Turn: each finger joint from the flat hand, thumb first, three to a finger. Pull: the first finger on the trigger.
struct FGrip {FVector P=FVector::ZeroVector;FQuat Q=FQuat::Identity;FQuat4f Turn[15];FQuat4f Pull[3];bool Trigger=false,Known=false;};
// How one character's skeleton maps onto the captured one.
struct FRig {
 TArray<int32> Parent;TArray<FTransform> Local,Rest;TArray<int8> Slot;
 int32 Bone[Slots];FQuat Align[Slots];FQuat Face=FQuat::Identity;int32 Jaw=-1;bool Palms=false; // Palms: it says which way its hands face
 static constexpr int32 Things=10;FGrip Grips[Things][3];FString Name; // what this one's hands do on each gun, left, right, and the left one gone round to the side; see Grip.h
 int32 Finger[2][5][3];FQuat Grasp[2]; // finger bones from the thumb on, -1 where there are none; Grasp: Align of a hand that is known to face down
 float Leg=80,Thigh=40,Calf=40,Ankle=8;
 int32 SlotOf(int32 B) const {while(B>=0&&Slot[B]<0)B=Parent[B];return B<0?0:Slot[B];}
 static TSharedPtr<FRig> For(USkeletalMesh* Mesh);
};
}
