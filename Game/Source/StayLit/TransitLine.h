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
constexpr int32 LineOrder[LineStops]={6,4,5,3}; // the order the train calls: Rockledge, Harrow Street, Pinewood, Skybreak, and back
struct FLineStop {FVector At;float Yaw;int32 Side;float Back,Ahead;FVector Stairs;}; // Back and Ahead: portals on -X and +X. Stairs: world point at the top of the way down
inline const FLineStop& StopOf(int32 District){
 static const FLineStop Harrow={FVector(0,955,0),0,-1,0,5600,FVector(-400,640,0)};
 static const FLineStop Rockledge={FVector(1750,3300,-760),180,1,2900,2900,FVector(1750,1213,12)};
 static const FLineStop Pinewood={FVector(430,-3300,-800),0,1,2900,2900,FVector(430,-1159,14)};
 static const FLineStop Skybreak={FVector(-2340,-3387,-800),0,1,2900,0,FVector(-2340,-1404,0)};
 static const FLineStop Meridian={FVector(0,-9000,-760),0,1,2900,2900,FVector(0,-6928,0)}; // under the hotel, only in the campaign
 return District==8?Meridian:District==4?Harrow:District==5?Pinewood:District==3?Skybreak:Rockledge;
}
inline int32 LineIndex(int32 District){for(int32 i=0;i<LineStops;i++)if(LineOrder[i]==District)return i;return 0;}
// The stop after this one, counted in LineOrder. Towns: stops cleared so far. It turns back at both ends.
inline int32 LineNext(int32 District,int32 Towns){const int32 i=LineIndex(District);return i<=0?1:i>=LineStops-1?i-1:Towns%(2*LineStops-2)<LineStops-1?i+1:i-1;}
// The track itself still runs Harrow Street, Rockledge, Pinewood, Skybreak, and so do its signs: Harrow Street is a dead end behind Rockledge, and
// between Harrow Street and Pinewood the train passes Rockledge without stopping. These say which way it moves along the track, 1 is away from Harrow Street.
inline int32 TrackPlace(int32 District){return District==4?0:District==6?1:District==5?2:3;}
inline int32 LineWay(int32 From,int32 To){return TrackPlace(To)>TrackPlace(From)?1:-1;}
// How the empty train comes in to fetch everyone: already facing the next stop, unless the track ends behind it.
inline int32 FaceWay(int32 District,int32 Next){const int32 W=LineWay(District,Next);const auto& S=StopOf(District);return (W>0?S.Back:S.Ahead)>0?W:-W;}
inline int32 CallWay(int32 District,int32 Towns){return FaceWay(District,LineOrder[LineNext(District,Towns)]);}
}
