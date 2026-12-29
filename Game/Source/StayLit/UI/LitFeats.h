#pragma once
#include "CoreMinimal.h"
class ARunner;
// Achievements. The rules and the save file are in Feats.inl; the screens and the pop-up only read what is here.
namespace Lit {
enum class ETier:uint8 {Bronze,Silver,Gold,Blackout};
enum class EFeatGroup:uint8 {Killing,Precision,Arsenal,Survival,Challenge,Places,Team,Groups};
struct FFeat {
 FName Id;                 // never rename one: it is the key in the save file
 FString Name,Line;        // "DOUBLE TAP", "Kill 2 infected with one shot."
 EFeatGroup Group=EFeatGroup::Killing;ETier Tier=ETier::Bronze;
 int32 Goal=1;             // progress needed; 1 shows no bar
 bool Secret=false;        // name and line stay hidden until earned
 FName Icon;               // Content/Ward/UI/Feats/<Icon>.png, white on clear
};
const TArray<FFeat>& Feats();
int32 FeatCount(int32 Index);          // progress so far, at most Goal
bool FeatDone(int32 Index);
FDateTime FeatWhen(int32 Index);       // when it was earned
int32 FeatPoints(ETier Tier);          // 10, 25, 50, 100
int32 FeatScore();int32 FeatScoreMost();
FString FeatTitle();                   // survivor title for that score
FString FeatTitleNext(int32& Need);    // next title and the points still needed; empty at the top
const TCHAR* FeatGroupName(EFeatGroup G);
// The challenges this match can still earn, for the tablet: name, "wave 3 of 5", and whether it was broken.
struct FFeatRun {int32 Feat=0;FString Now;bool Broken=false;};
TArray<FFeatRun> FeatRuns(const ARunner* P);
// Newly earned, oldest first. The pop-up takes one at a time.
bool TakeFeat(int32& Index);
// Big moments: "TRIPLE KILL", "COLLATERAL x3". The HUD shows the newest one.
struct FCallout {FString Text;int32 Level=1;double At=-100;}; // Level 1-5, At in FPlatformTime::Seconds
FCallout LastCallout();
}
