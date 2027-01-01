#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "Story.h"
#include "Folk.generated.h"
// The people who are with the player: the partner of a solo game (his body is an ARunner, his head is APartnerMind, see
// Partner.inl) and those who carry no gun (AFolk): the families, the pilot. Everything is decided on the server.
#define FOLK_READY
class AField;class ARunner;class AHollow;struct FInfectedPose;
namespace Night {
struct FTownNav;struct FFaceWant;
// How someone gets along the town's own routes: what is under way, and how long it has not been working.
struct FStride {
 TArray<uint16> Field;int32 Goal=-1;       // steps to a place of their own, counted from the place outwards
 FVector Head=FVector::ZeroVector,Was=FVector::ZeroVector,Landing=FVector::ZeroVector,Slip=FVector::ZeroVector;
 double Apex=0;float Poll=0,Jam=0,Slipping=0,Sum=0;bool Climbing=false,Lost=false,Drop=false;
};
// Whoever the infected may go for: a survivor or one of the families.
bool PreyLives(const ACharacter* C);
bool PreyBites(const ACharacter* C);                       // may be struck right now
void PreyStruck(ACharacter* C,int32 Damage,const FVector& From);
ACharacter* FolkNear(const AHollow* Z,double Crew,bool Seen); // the one of the families this one goes for, or null. Crew: how far the nearest survivor is
// Posture, head and face of a survivor in the campaign, called by ARunner::Embody just before the hands take the gun.
void Leisure(ARunner* R,FInfectedPose& W,FTransform& Hold,float D);
}
// Stands in for the player behind the partner.
UCLASS()
class APartnerMind : public AController {
 GENERATED_BODY()
public:
 APartnerMind();
 virtual void Tick(float D) override;
 struct FFoe {TWeakObjectPtr<AHollow> Z;double Mine=0,His=0,Kin=1e9,High=0;float Since=0,Lost=9;bool Clear=false,Behind=false;};
 // What the test reads.
 int32 Catches=0,Jams=0,Revives=0,Mercies=0;float Apart=0,WorstApart=0;double Shots=0;
 bool Leading=false,Aiding=false;
 float Share() const;                                    // his part of the crew's kills, 0 to 1
private:
 friend struct FPartnerTest;
 TArray<FFoe> Foes;TWeakObjectPtr<AHollow> Mark;TWeakObjectPtr<ARunner> Lead;Night::FStride Stride;
 TArray<uint16> Road;FVector RoadTo=FVector::ZeroVector;  // steps to where the story leads
 FVector Spot=FVector::ZeroVector,Stood=FVector::ZeroVector,Wander=FVector::ZeroVector,Drum=FVector::ZeroVector;bool HasSpot=false,Sprint=false,Head=false,Firm=false;
 float Survey=0,Plan=0,Fuse=0,Ponder=0,React=0,Steady=0,Seed=0,Linger=0,Calm=0,Lonely=0,Ease=0,EaseFor=0,DrumFor=0,DrumNext=8,Swap=0,Turn=0,Wedge=0,Hoot=0,Shy=0,ShyFor=0,WardFor=0,Hush=0,Bold=0;bool Unseen=false;
 int32 Burst=0,Glances=0,Base=0,HisBase=0;FRotator Look=FRotator::ZeroRotator;FVector2D Speed=FVector2D::ZeroVector;uint8 Was=1;
 void Watch(ARunner* B,ARunner* P,AField* S,float D);
 void Choose(ARunner* B,ARunner* P,AField* S);
 void Shoot(ARunner* B,ARunner* P,AField* S,float D);
 void Arm(ARunner* B,AField* S,double Gap);
 void Go(ARunner* B,ARunner* P,AField* S,float D);
 bool FindSpot(ARunner* B,ARunner* P,AField* S,bool Fight,FVector& Out);
 bool Catch(ARunner* B,ARunner* P,AField* S,bool Blunt);
 void Talk(ARunner* B,ARunner* P,AField* S,float D);
 void Leisured(ARunner* B,ARunner* P,AField* S,float D);
 void Clear_(ARunner* B,bool Off);                       // not drawn while the eyes are inside him
};
// Someone without a gun.
UCLASS()
class AFolk : public ACharacter {
 GENERATED_BODY()
public:
 AFolk();
 virtual void Tick(float D) override;
 virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
 enum EDoing:uint8 {Standing,Following,Cowering,Waiting,Sheltering,Resting};
 UPROPERTY(Replicated) uint8 Who=0;                      // Story::EWho
 UPROPERTY(Replicated) uint8 Doing=Standing;
 UPROPERTY(Replicated) uint8 Fear=0;                     // 0 to 255
 UPROPERTY(Replicated) TObjectPtr<AFolk> Hand;           // the grown-up whose hand a child holds
 // ---- server
 static AFolk* Place(AField* S,uint8 Who,FVector P,float Yaw);    // P on the floor. Moves the one who is there already
 static void Gather(AField* S,FVector P,float Yaw);               // the four of the families, close together
 static void Step(AField* S,float D);                              // the campaign calls this every frame: brings, hides and takes away whoever the story needs
 static void Clear(UWorld* W);                                    // the four go; whoever else was placed stays
 static void Shelter(UWorld* W,FVector P);                        // they go there and stay down
 static void Order(UWorld* W,ARunner* By);                        // stay here, or come along
 static float Danger(const UWorld* W);                            // how many infected are upon them
 static bool Staying(const UWorld* W);
 bool Kin() const {return Who>=Story::Claire&&Who<=Story::Danny;} bool Child() const {return Who==Story::Mia||Who==Story::Danny;}
 void Struck(const FVector& From);
 FVector Soles() const;
 float Grabbed=0;                                                 // seconds since an infected had hold of one, counting down
 int32 Catches=0;float Apart=0;
private:
 Night::FStride Stride;FVector Refuge=FVector::ZeroVector,Threat=FVector::ZeroVector;bool Stay=false,Hides=false;float Poll=0,Near=9999,Quiet=9,Crouched=0,Lonely=0,Walls=0;
 void Think(float D,AField* S);
 // ---- everyone
 bool Dressed=false;float Life=0,Startle=0,Low=0,Scare=0,Turned=0,Pace=0,Glance=0,GlanceFor=0;FVector At=FVector::ZeroVector,Gaze=FVector::ZeroVector;TMap<TWeakObjectPtr<ARunner>,int32> Heard;
 void Pose(float D);
};
