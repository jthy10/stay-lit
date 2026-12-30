#pragma once
#include "CoreMinimal.h"
class ARunner;
// Permanent progress. The rules and the save file are in Career.inl; the screens only read what is here.
namespace Lit {
constexpr int32 CareerTop=50;          // the last level
enum ECareerPick:int32 {Finishes,Titles,Pistols,CareerPicks};
struct FUnlock {FString Name,Line;int32 Level=1;FName Feat;FLinearColor Tone=FLinearColor::Black,Second=FLinearColor::Black;}; // Feat: earned by an achievement instead of a level
int64 CareerTotal();
int32 CareerLevel();
int64 CareerNeeds(int32 Level);        // total XP at which a level starts
float CareerPart();                    // how far through this level, 0 to 1
int64 CareerGained();                  // this match
int32 CareerCount(ECareerPick P);
const FUnlock& CareerItem(ECareerPick P,int32 i);
bool CareerOpen(ECareerPick P,int32 i);
int32 CareerChosen(ECareerPick P);
void CareerChoose(ECareerPick P,int32 i);
FString CareerNext();                  // "Level 9: ARCTIC", or empty at the end
TArray<FString> CareerNews();          // unlocked by levels gained this match
FString CareerBadge(const ARunner* P); // "LV 7  NIGHT SHIFT", of any survivor
}
