#pragma once
#include "CoreMinimal.h"
// The Harrow Transit night line: what the stations, the train and the rules agree on.
//
// A stop's own space: the origin lies on the centre line of the track at platform height, where the
// middle of the stopped train comes to rest. +X runs away from Harrow Street, towards the end of the line.
// The train is three cars, 47 m end to end. Its floor is level with the platform at z 0, the track bed at
// z -120 and the rail tops at -106. Keep |y| < 176 clear from the bed up to 330 along the whole track.
// The platform edge is at |y| = 163 on the Side given, with its floor flush at z 0.
// Beyond each portal the train draws its own running tunnel: leave the opening (420 wide, 450 high from the
// bed) and nothing behind it. A portal of 0 means the track ends there.
namespace Night {
constexpr int32 TransitMap=7;      // the menu and the lobby server call the whole line district 7
constexpr int32 LineStops=4,LineRounds=3;
constexpr int32 LineOrder[LineStops]={4,6,5,3}; // Harrow Street, Blackridge, Pinewood, Skybreak
struct FLineStop {FVector At;float Yaw;int32 Side;float Back,Ahead;FVector Stairs;}; // Back and Ahead: portals on -X and +X. Stairs: world point at the top of the way down
inline const FLineStop& StopOf(int32 District){
 static const FLineStop Harrow={FVector(0,955,0),0,-1,0,5600,FVector(-400,640,0)};
 static const FLineStop Blackridge={FVector(1750,3300,-760),180,1,2900,2900,FVector(1750,1213,12)};
 static const FLineStop Pinewood={FVector(430,-3300,-800),0,1,2900,2900,FVector(430,-1159,14)};
 static const FLineStop Skybreak={FVector(-2340,-3387,-800),0,1,2900,0,FVector(-2340,-1404,0)};
 return District==4?Harrow:District==5?Pinewood:District==3?Skybreak:Blackridge;
}
inline int32 LineIndex(int32 District){for(int32 i=0;i<LineStops;i++)if(LineOrder[i]==District)return i;return 0;}
}
