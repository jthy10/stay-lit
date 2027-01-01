#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Animation/AnimInstance.h"
#include "Scenes.h"
#include "Cinema.generated.h"
#define CINEMA_READY
class AField;class ARunner;class AHUD;class UCanvas;class UCameraComponent;
namespace Cine { struct FPlay; }
// One frame of an actor in a cutscene, written on the game thread and read by the worker. Directions are the actor's own:
// x ahead, y right, z up, from the floor between the feet.
#define CINEMA_AWAY // ACinema::Away is there
struct FActPose {
 struct FMix {int32 Clip=-1;float Frame=0,W=1;};
 FMix Body[3],Arms[2];                                 // each laid over the ones before it; Arms only from the waist up
 FQuat4f Spine=FQuat4f::Identity;                      // bent over the hips, shared between the backbones
 bool Gazing=false;FVector Gaze=FVector::ZeroVector;float Head=0,Chest=0,Call=0; // where they look, and how much of head and chest goes along; Call: a receiver is at the ear
 float Breath=0,Nod=0,Drop=0,Jaw=0,Shrug=0,Bow=0;
 float Seat=0,Hips=0,Edge=0,Rail=0,Ring=0,Rest=0;bool Keeps=false,Legs=false;float Limp=0; // Seat: how far they sit on something measured, with the hip joints at Hips above the floor, its front edge Edge ahead of them and a rest for the feet at Rail, Ring ahead; Rest: how far the lowest part of somebody who kneels or lies has to touch the floor (below 0: only never go through it), Keeps: and then sink in as asked, Legs: knees and feet carry, whatever the hands dig in, Limp: the arms of somebody who has fallen lie down as well
 struct FHold {float W=0;bool From=false,To=false;uint8 FromSpace=0,ToSpace=0;FVector A=FVector::ZeroVector,B=FVector::ZeroVector;FQuat QA=FQuat::Identity,QB=FQuat::Identity;float Ease=0;FVector Elbow=FVector(-.4,.55,-1),Bow=FVector(.35,.5,.35);}; // Bow: to which side the way of the hand is curved. Elbow: where it hangs, for a right arm, in the chest's directions. Space: 0 the actor's own, 1 the head, 2 the chest
 FHold Hand[2];float Curl[2][5]={};FQuat4f Joint[2][5][3];float Solved[2][5]={};float Tilt=0,Crane=0;int32 Gun=-1;float Grip[2]={0,0},Round=0,Blade=0;FVector Butt=FVector::ZeroVector,Sight=FVector::ZeroVector; // Sight: the middle of its line of sight, also from the chest; Gun: the gun whose own grips count (Grip.h), Grip: how far each hand is on it, Round: how far the front one has gone round to the side; Blade: how far the chest is turned sideways behind a long gun that is up (degrees), Butt: the end of its stock, seen from the chest; Joint: the turn of every finger joint for the thing in this hand (CinemaHold.inl); Solved: how far these count instead of Curl
 FTransform Stage=FTransform::Identity;                // where the actor is on the stage, for feet that stay
 FTransform Ride=FTransform::Identity;bool Rides=false; // what they stand or sit on when it moves itself (train, helicopter): the feet stay on it and not where they were in the world
 FVector Flow=FVector::ZeroVector;bool Plant=true,Moving=false,Snap=false;float Floor[2]={0,0};float Step=.016f,Stretch=1;
 bool Headless=false;                                  // the camera is inside the head
};
UCLASS(Transient,NotBlueprintable)
class UActAnim : public UAnimInstance {
 GENERATED_BODY()
public:
 FActPose Want;FVector Sole[2]={FVector::ZeroVector,FVector::ZeroVector}; // Sole: where the feet ended up, on the stage
protected:
 virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
};
USTRUCT()
struct FSeat {
 GENERATED_BODY()
 UPROPERTY() TObjectPtr<ARunner> Runner;
 UPROPERTY() uint8 Who=0;
};
// Plays the cutscenes. The server says which one and when it began; every machine plays it from the clock, so one that
// comes late sees the same moment. Nothing in here changes the match: the rules listen to OnEvent and OnDone.
UCLASS()
class ACinema : public AActor {
 GENERATED_BODY()
public:
 ACinema();
 virtual void Tick(float D) override;
 virtual void EndPlay(const EEndPlayReason::Type Why) override;
 virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
 // ---- for the rules
 static bool Play(AField* S,uint8 Scene,ARunner* Lead);        // server
 static bool Busy(const UObject* Any);
 // Loads the people, things and sounds of a coming scene bit by bit and has their shaders made, so nobody pops in. Every machine,
 // some time before Play. False while there is no stage yet on this machine: ask again later.
 static bool Warm(AField* S,uint8 Scene);
 static ACinema* Of(const UObject* Any);
 static void Pass(ARunner* R);                                     // own machine: this player skips, from the page that Escape opens
 static void Away(ARunner* R,bool Reads);                           // server: this player has a page open (Use 214) or has closed it (215); nobody waits for them
 static void Mouths(const UObject* Any,TFunctionRef<void(uint8 Who,const FVector& At,const FVector& Way,float Out)> Each); // the living people of the scene that plays: where their breath leaves, and how hard just now (0 breathing in, 1 at the strongest)
 static uint8 RoleOf(const ARunner* R);                        // Story::EWho
 static const Cine::FScene* Sheet(const UObject* Any);          // what plays on this machine, or null
 static float Clock(const UObject* Any);                       // seconds into it as the picture has it, -1 when nothing plays
 static TMulticastDelegate<void(AField*,uint8,bool)>& OnDone();  // server: which scene, and was it skipped
 static TMulticastDelegate<void(AField*,FName)>& OnEvent();      // every machine
 // ---- hooks in ARunner and the HUD
 static bool Holds(ARunner* R,float D);
 static bool Hides(const ARunner* R);
 static void Skip(ARunner* R);                                 // server: this player wants to
 static bool Hud(AHUD* H,UCanvas* C);
 // ---- state
 UPROPERTY(Replicated) uint8 Turn=0;                           // another number for every scene started
 UPROPERTY(Replicated) uint8 Scene=0;
 UPROPERTY(Replicated) uint8 Leader=0;
 UPROPERTY(Replicated) double Since=0;                         // server time it began, 0 when nothing plays
 UPROPERTY(Replicated) uint8 Going=0;                          // the Turn whose clock runs: until then everybody waits for whoever cannot draw it yet
 UPROPERTY(Replicated) uint8 Cutoff=0;                         // the Turn that was skipped
 UPROPERTY(Replicated) uint8 Asking=0;                         // how many want to skip
 UPROPERTY(Replicated) uint8 Asked=0;                          // out of how many
 UPROPERTY(Replicated) TArray<FSeat> Seats;
 UPROPERTY() TObjectPtr<UCameraComponent> Film;
 UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> LensRain;UPROPERTY() TArray<TObjectPtr<UObject>> Kept;                 // models and sounds this scene uses
 UPROPERTY() TArray<TObjectPtr<class UAudioComponent>> Sounds;  // what is to be heard now. Nobody else holds a sound that is put somewhere in the world: without this it is cleared away in the middle of a scene
 UPROPERTY() TArray<TObjectPtr<UObject>> Early;                // the same for the scene that comes next
 TSharedPtr<Cine::FScene> Next;uint8 NextOne=0,Warmed=0;int32 NextAt=0;double HeldFrom=0;float Ahead=0;int32 Behind=0;bool Said=false;TSet<TWeakObjectPtr<ARunner>> Prepared; // what is being warmed, and how far
 TArray<TWeakObjectPtr<AActor>> Stilled;void Still(bool On);   // the infected of the game, out of sight and standing still while a scene plays
 TSharedPtr<Cine::FPlay> Now;                                  // null when nothing plays here
 double Opened=0,SkippedAt=0,BlackAt=0;bool Paged=false;TSet<TWeakObjectPtr<ARunner>> Reading;UPROPERTY(Replicated) uint8 Detail=0; // Paged, Reading: who has a page open. Detail: which of several things the scene shows
 TSet<TWeakObjectPtr<ARunner>> Wants;int32 Begun=0;float Hold=0,Prompt=0,Black=0,LensWas[5]={0,0,0,0,0};bool LensKept=false;
private:
 void Start();void Stop(bool Skipped);void WarmOne();bool Unready(bool Sharp) const;bool Waits() const;void Watch(ARunner* R);void Latecomers();void Poll();void Spare(float Seconds);
};
