#pragma once
#include "CoreMinimal.h"
// What the big moments in FeatScreens.inl are drawn and played with.
#include "AudioDevice.h"
#include "Containers/Ticker.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/PackageName.h"
#include "Rendering/RenderingCommon.h"
#include "Rendering/SlateRenderer.h"
#include "Sound/AudioSettings.h"
#include "Sound/SoundClass.h"
class ARunner;class AField;class ULitUI;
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
// Step: this kill reached one of the counts that earn a riff. Count: which kill of the chain it was, for the chugs in between.
struct FCallout {FString Text;int32 Level=1;double At=-100;bool Step=false;int32 Count=0;}; // Level 1-5, At in FPlatformTime::Seconds
FCallout NowCallout();
// The cinematic moments: achievements and medals share one queue, so they never overlap. Called every frame by ULitUI::Announce.
// Size 1 is a short strip above the fight. 2 is an achievement: a card at the side in a fight, the middle of the screen in a quiet
// moment. 3 takes the whole screen, and only when nothing is close; in a fight it shows its card first and the rest after the wave.
struct FMoment {int32 Size=1;FString Over,Name,Line;FName Icon;int32 Plate=4;const TCHAR* Sting=TEXT("");int32 Feat=-1;uint8 Kind=255;double At=0;bool Late=false;}; // Late: it waited behind a scene and is shown in the order it came
// Whether a sound may play now. The riff plays once at a time and takes over from the cut; the cut waits for the riff to end, and 12 seconds after the last cut.
struct FVoiceRule {
 double RiffEnds=-1e9,CutAt=-1e9;static constexpr double Gap=12;
 bool May(bool Riff,double Now) const {return Now>=RiffEnds&&(Riff||Now-CutAt>=Gap);}
 bool Ask(bool Riff,double Now,double Long){if(!May(Riff,Now))return false;if(Riff)RiffEnds=Now+Long;else CutAt=Now;return true;}
};
bool TakeMoment(FMoment& Out);          // medals, oldest first
void StageStep(ULitUI* U,ARunner* P,AField* S,float D,TArray<int32>& Waiting);
// While a scene plays nothing pops up (SceneQuiet.inl).
bool SceneHold(const ARunner* P,const AField* S);void HudHold(ARunner* P);bool HudRelease(ARunner* P,bool Title,TArray<FString>& Levels);
bool StageUp();                         // something is on: the layer above the match is drawn
}
