#pragma once
#include "CoreMinimal.h"
namespace Night {
// What the hands of a body hold, beside where they are: written on the game thread, read where the pose is made.
struct FHolding {
 int16 Thing[2]={-1,-1};                                                            // left, right: which grip (see Grip.h), -1 none
 float Shut[2][5]={{1,1,1,1,1},{1,1,1,1,1}},Pull=0;                                 // each finger from the thumb on: 0 open, 1 closed round it. Pull: first finger on the trigger
 FVector Pole[2]={FVector(0,-.35,-1),FVector(-.45,.30,-1)};                         // where the elbows like to be, seen from the chest
 float Round=0;                                                                     // how far the front hand of a long gun has gone round to the side of it, 0 to 1
 float Free[2]={0,0};                                                               // 1: the hand hangs from the forearm instead of keeping its own turn
 FVector Butt=FVector::ZeroVector;float Shoulder=0;                                 // where the butt of a long gun is, measured as the hands are, and how much it belongs to the shoulder
 FVector Sight=FVector::ZeroVector;float Cheek=0,Sunk=0;                                 // a point on the line of sight above the grip, and how far the head comes down to it. Sunk: how far the gun is lowered, smoothed once more
};
}
