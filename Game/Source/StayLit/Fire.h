#pragma once
#include "CoreMinimal.h"
// Real flames, on the ground and on bodies. All of it is drawn only: what burns whom is decided by whoever calls. See Fire.inl.
class AGunFX;class AHollow;
namespace Night {
enum EFlame {FlameTongue,FlameRow,FlameLow,FlameTall,FlameLick}; // what Look may be; -1 chooses by height
bool FireReady();                                                                          // false without Content/Ward/Fire.bin: the old sprites are used then
void FirePatch(AGunFX* F,const FVector& Floor,float Radius,float Left);                    // burning ground, for as long as it hurts
void FireTongue(AGunFX* F,const FVector& Base,float High,float Life=.4f,const FVector& Drift=FVector::ZeroVector,int32 Look=-1); // one lick, High cm tall, standing on Base
void FireHold(AGunFX* F,const void* Who,int32 Slot,const FVector& Base,float High,float Trail=1,int32 Look=-1,float Wide=0); // a flame that stays as long as it is asked for, and trails behind what moves
void FireBody(AHollow* Z,AGunFX* F,float Size,float Heat);                                 // someone who is alight: back, shoulders, head, arms and legs
void FireSpark(AGunFX* F,const FVector& P,const FVector& V,float Life);                    // one glowing flake on the hot air
void FireHush();                                                                           // out at once, marks and all
void FireWarm(AGunFX* F);
}
