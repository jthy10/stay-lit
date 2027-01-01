#pragma once
#include "CoreMinimal.h"
class ARunner;class USceneComponent;
namespace Night {
// Somebody lies under the Operator: whether this one does, and what they see then (BossKit.inl).
bool LiesUnder(const ARunner* R);
void GroundEyes(ARunner* R,float D,float Half,USceneComponent* Eye,FRotator& Look);
bool OperatorOn(int32 Map); // whether he fights as a soldier on this map, by lit.Operator
float OperatorShare(int32 Map); // how much of the usual life he has: less when he fights from cover, where he is hard to hit
}
