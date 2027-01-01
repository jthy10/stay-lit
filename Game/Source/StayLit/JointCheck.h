#pragma once
#include "CoreMinimal.h"
#include "Mocap.h"
// -JointTest: every body on the captured skeleton is measured in every frame, and what a person's joints cannot do is counted and written
// to the log (JOINT ...) every ten seconds and at the end. Costs nothing without the switch.
namespace Night {
struct FJointWatch {FQuat Was[Slots];FVector Foot[2];bool Seen=false,Down[2]={false,false};};
bool JointTest();
void JointNote(const FString& Who,const TCHAR* What,double By,const FString& Where=FString());  // one fault: what, and how far over
void JointTime(uint64 Cycles,int32 Put); // what the hinges cost
void JointCheck(const FString& Who,const FTransform* C,const FRig& R,FJointWatch& W,float Step,bool Cut);
void JointReport();
}
