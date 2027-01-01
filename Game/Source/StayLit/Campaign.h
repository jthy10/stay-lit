#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Controller.h"
#include "Story.h"
#include "Campaign.generated.h"
class AField;class ARunner;class AHollow;class UCanvas;
static bool StoryCue(ARunner* P,AField* S,const FString& Verb,const FString& Value);
// The rules of the campaign: five chapters, each a list of beats played one after the other. The server decides, everybody
// can read where the story stands. The rules themselves are in Campaign.inl (part of Ward.cpp, next to the waves and the
// train they use); the chapters and the save file are in Campaign.cpp.
namespace Story {
enum EKind:uint8 {
 KScene,   // a cutscene, Scene
 KWave,    // Size infected of strength Hard, then it is quiet
 KBoss,    // the boss of this town, with Size others around him
 KRest,    // nothing comes for Secs seconds, or until everyone is ready; the crate is open
 KReach,   // walk to Mark. A few follow if Size is set
 KUse,     // press Use at Mark
 KEscort,  // a wave with the families in the middle of it
 KStand,   // hold on for Secs seconds against everything
 KRide,    // the train: get on, ride (Scene plays in the tunnel), get off in the next chapter
 KFade,    // black, and the next chapter
 KEnd};    // credits, then the menu
struct FBeat {
 uint8 Kind=KRest;const TCHAR *Task=TEXT(""),*Note=TEXT(""); // what to do, in plain words, and one line of help
 FString Mark;                                                // where: a place the map builder named
 uint8 Scene=0;int32 Size=0,Hard=1;float Secs=0;
 const TCHAR* Opens=TEXT("");                                 // the door that opens as this beat begins
 uint8 Gives=0;                                               // a weapon slot everyone owns once this beat is over
 int32 Floor=0;                                               // the tower only
};
const TArray<FBeat>& Beats(int32 Chapter);
const TCHAR* ChapterName(int32 Chapter);  // the place, as on the title card
const TCHAR* ChapterLine(int32 Chapter);  // one line under it, for the card and the menu
int32 BeatOf(int32 Chapter,uint8 Scene);  // where in a chapter a scene plays, or -1
int32 GunsBy(int32 Chapter,int32 Beat);   // the weapon slots the story has handed out by then, one bit each
// What a player has when the story picks up again. One for each player, taken as every beat begins.
struct FKit {int32 Owned=5,Cash=0,Perks=0,PerkRanks=0,Forge=0,Mods=0,Loads=0,Rank=0,Shells=0,Carbine=0,Cells=0;};
// Saved/Campaign.txt on the player's own PC: how far they came, and where to carry on.
struct FSave {
 bool Any=false;                          // there is something to continue
 int32 Chapter=0,Beat=0,Reached=0,Pieces=0,Who=Fields,Difficulty=1,Played=0,Wins=0,Left=0;FKit Kit; // Left: in the last stand, the seconds that were left as its push began. Played in seconds, Wins: how often it was finished
};
FString Place(const FSave& S);            // the task it goes on with, for the menu
// What the menu chose. Filled in before the match starts, read by the server as the town is built.
struct FStart {bool On=false;int32 Chapter=0,Beat=0;uint8 Who=Fields;bool Continue=false;};
FStart& Start();
bool On(const UObject* Any);              // a campaign match is running
void Restart(ARunner* By);                // back to the checkpoint, from the pause menu: solo or the host
FSave& Saved();                           // read once, then kept
void CopySave();                          // Campaign.txt to a dated copy beside it, before a friend's match may change it
bool Reread();                            // tests only: from the file again, as after a new start of the game
void Save();                              // writes it, unless this is a test run
// ---- spoken lines, from StoryLines.inl
struct FLine {const TCHAR *Id,*Who,*Text;float Secs;};
const FLine* LineOf(FName Id);
const TCHAR* Speaker(uint8 Who);          // the name a subtitle shows
uint8 WhoIs(const TCHAR* Name);           // fields, tompkins, claire ... to EWho; 0 for a voice without a face
}
namespace StoryHud {
// One subtitle, centred, its lower edge at BottomY (a share of the height). Who is Story::EWho, or 0 for a voice without a face.
void Subtitle(UCanvas* Canvas,uint8 Who,const FString& Text,float Alpha,float BottomY);
}
UCLASS()
class ACampaign : public AActor {
 GENERATED_BODY()
public:
 ACampaign();
 virtual void Tick(float D) override;
 virtual void EndPlay(const EEndPlayReason::Type Why) override;
 virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
 static ACampaign* Of(const UObject* Any);
 // ---- where the story stands, on every machine
 UPROPERTY(Replicated) uint8 Chapter=0;
 UPROPERTY(Replicated) uint8 Beat=0;
 UPROPERTY(Replicated) uint8 Turn=0;                      // another number for every beat begun and every new try
 UPROPERTY(Replicated) FVector_NetQuantize Spot=FVector::ZeroVector; // where the task leads, on the floor; zero for nowhere
 UPROPERTY(Replicated) float Left=-1;                     // seconds of a countdown, -1 without one
 UPROPERTY(Replicated) float Press=0;                     // the stand: how hard it is pushing, 0 to 1
 UPROPERTY(Replicated) float Kin=1;                       // how safe the families are, 0 to 1. At 0 the crew starts again
 UPROPERTY(Replicated) bool Halted=false;                   // the stand: none of the players is on the roof, so its clock stands still
 UPROPERTY(Replicated) FString Waiter;                    // somebody is at the goal and waits for somebody else who is far from it: both names, or empty
 UPROPERTY(Replicated) FString Behind;
 UPROPERTY(Replicated) bool Fetching=false;                 // the one who is waited for is brought along within ten seconds
 UPROPERTY(Replicated) bool Families=false;               // they walk with the crew
 UPROPERTY(Replicated) uint8 Pieces=0;                    // Story::EPiece, found so far
 UPROPERTY(Replicated) uint8 Piece=0;                     // the one just picked up, for the scene SPart
 UPROPERTY(Replicated) uint8 Ready=0;                     // how many want to go on, and out of how many players
 UPROPERTY(Replicated) uint8 Players=1;
 UPROPERTY(Replicated) uint8 Veil=0;                      // the picture is black or going black: 1 the crew fell, 2 on the way to the next chapter
 UPROPERTY(Replicated) FVector_NetQuantize Crate=FVector::ZeroVector; // a crate the story put somewhere; zero for the one at the start
 UPROPERTY(Replicated) uint8 Scene=0;                     // Story::EScene while a scene runs
 UPROPERTY(Replicated) double SceneAt=0;                  // server time it began
 bool Paused() const {return Scene||Veil;}                // nobody plays, nothing hurts, no clock runs
 static constexpr uint8 Aboard=255;                       // Beat while the train is between two chapters
 const Story::FBeat& Now() const;
 bool Fighting() const;
 bool Opened(FName Gate) const;
 bool Wants(const ARunner* Who) const;                    // standing where Use does something
 uint8 PieceNear(const FVector& P) const;                 // Story::EPiece, or 0
 // ---- server
 void Begin(int32 InBeat);                                // once the town stands
 void Enter(int32 Which,bool Again=false);
 void Advance();
 void SceneDone(uint8 Scene,bool Skipped);
 void Fell(const TCHAR* Why);                             // everybody is down, or the families were lost
 void Used(ARunner* Who,int32 Act);                       // 211 use, 212 ready
 // Said in play by whoever it belongs to: sound at the speaker, a subtitle for those near, and the mouth.
 UFUNCTION(NetMulticast,Unreliable) void Say(FName Line,AActor* By);
 bool Bark(const TCHAR* Kind,float Gap=7,AActor* By=nullptr); // server: picks who says it. False while somebody still talks
 double SaidAt=-99;float SaidFor=0;FName SaidLine;TWeakObjectPtr<AActor> SaidBy; // the last line, for the subtitle and the face
 int32 Need=0;                                            // server: how many this wave brings
 double Since=0;                                          // when this beat began, by this machine's own clock
static constexpr float TitleFrom=.8f,TitleFor=5; // the title of a chapter: when it comes after the first scene, and how long it stands
private:
 float Whole=1; // how long the stand was when it began
 int32 Titled=-1; // the chapter whose title has been shown
public: int32 Pushed=-1;int32 Milder() const;
private: struct FLost {FVector At=FVector::ZeroVector;float Blind=0,Still=0,Bite=0,Out=0;int32 Had=0,Hid=0;bool Struck=false,Moved=false;};TMap<TWeakObjectPtr<AHollow>,FLost> Lost;float NetPoll=0;bool Netted=false;void StepNet(float D); // the net for the last one or two of a wave
 void StepFree(float D); // the net for somebody who pushes on and gets nowhere
 float Scare=0,Peace=99; // the stand: the push that goes on; how long something has been at the families, and how long nothing was
public:
 float BeatFor=0;int32 Resume=0; // how long the task has gone on; a saved stand goes on with so many seconds left
 float Astray=0; // the stand: for how long every player has been further down than the floor under the roof. Server only
 float Flow=1; // the stand: how many may be out at once, against a wave of the same number. Server only
private:
 friend bool StoryCue(ARunner* P,AField* S,const FString& Verb,const FString& Value);
 friend struct FTaleTest;friend struct FStorySeen;
 struct FHold {Story::FKit Kit;FVector P=FVector::ZeroVector;float Yaw=0;};
 bool Going=false,Again_=false;struct FIdle {FVector P;FRotator Aim;int32 Shots;float For;FVector Base=FVector::ZeroVector;float Held=0,Shove=0;int32 Fired=0;FVector Ring=FVector::ZeroVector;float Toil=0;};TMap<TWeakObjectPtr<ARunner>,FIdle> Idler; // since when each has not moved, and where
 float VeilFor=0,SceneFor=0,Near=0,Later=0,BotIn=0;int32 Part=0,Tries=0;FString LaterKind;double Hushed=0;
 TMap<TWeakObjectPtr<ARunner>,FHold> Kept;TSet<TWeakObjectPtr<ARunner>> Yes;uint8 KeptPieces=0;TMap<FName,double> SaidWhen;TSet<TWeakObjectPtr<ARunner>> Met;
 int32 SeenTurn=-1;float SaveIn=-1;bool Froze=false,Held=false,Told=false,Wrote=false;TWeakObjectPtr<ARunner> Hand,Led;float Over=0; // Hand: who pressed the key for the scene that begins now. Over: how long the last beat has been on
 TArray<TWeakObjectPtr<AHollow>> Still;FDelegateHandle OnDone,OnEvent;
 void Crew(float D);void StepBeat(float D);void StepRide(float D);void StepVeil(float D);void StepKin(float D);
 void Gather(const FString& Mark);void Keep();void Restore();void Clear();void Fight(int32 Size,int32 Hard,bool Boss);void Play(uint8 What);void Arrive();
 void Show(float D);void Freeze(bool On);void HoldFeet(bool On);
 void OnScene(AField* S,uint8 What,bool Skipped);void OnNews(AField* S,FName What);
public:
 void Cross();                                            // the next chapter, as its town goes up
 Story::FKit First;                                       // what everybody starts with
};
// Stands in for the player behind the partner until Folk.h has the real one (APartnerMind).
UCLASS()
class AStoryHand : public AController {
 GENERATED_BODY()
};
