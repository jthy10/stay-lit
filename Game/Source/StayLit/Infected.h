#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Animation/AnimInstance.h"
#include "Engine/NetSerialization.h"
#include "LongNight.h"
#include "Holding.h"
#include "Infected.generated.h"
class USkeletalMeshComponent;class UCapsuleComponent;class ARunner;class AField;namespace Night {struct FBeastPose;struct FClimber;}

// Everything the pose needs for one frame. Written on the game thread, read by the worker.
struct FInfectedPose {
 int32 Clip=-1,Old=-1,Upper=-1;
 float Frame=0,OldFrame=0,Fade=1,UpperFrame=0,UpperWeight=0;
 FQuat4f Torso=FQuat4f::Identity,Skull=FQuat4f::Identity;
 float Jaw=.1f,Girth=1,Limbs=1,Hang[2]={0,0};
 bool Plant=false,OneLeg=false;float Step=.016f; // OneLeg: all but the right leg is folded away, for a player looking along it in a slide
 // Survivors on the title screen: both hands go to these places, measured from the chest.
 // Steady measures them along Aim instead, so a gun stays on target while the chest moves.
 bool Steady=false;FQuat Aim=FQuat::Identity;float Drop=0; // Drop: how far the hips are lowered over planted feet
 // Survivors: Veer turns the legs further than the hips (degrees), Stretch lengthens the stride, Loose (0 to 1) is a slide: no foot
 // stays where it is and an ankle may lie on its side, Grip is how far a planted foot may be from where the body wants it.
 float Veer=0,Stretch=1,Loose=0,Grip=18;
 uint8 Hands=3; // which of the two: 1 the left, 2 the right
 bool Hold=false;FVector Hand[2]={FVector::ZeroVector,FVector::ZeroVector};FQuat Palm[2]={FQuat::Identity,FQuat::Identity};
 Night::FHolding Grips; // which fingers close round what: nothing until somebody fills it
 TSharedPtr<Night::FBeastPose,ESPMode::ThreadSafe> Beast; // Patient Zero on all fours, laid over everything else (Beast.h)
};
UCLASS(Transient,NotBlueprintable)
class UInfectedAnim : public UAnimInstance {
 GENERATED_BODY()
public:
 FInfectedPose Want;
protected:
 virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
};
// Where a bullet went in, in the character's rest pose, so the wound stays on the body.
USTRUCT()
struct FWoundMark {
 GENERATED_BODY()
 UPROPERTY() FVector_NetQuantize10 Point=FVector::ZeroVector;
 UPROPERTY() uint8 Size=0;
};
class ARunner;
namespace Night {
// TAP TO FIGHT FREE, for every boss that gets hold of somebody: BossKit.inl. Every press of the jump key counts, not every hop.
constexpr int32 TapAct=208;void TapStart(const ARunner* R);void Tapped(const ARunner* R);int32 Taps(const ARunner* R);bool TapFree(const ARunner* R,float First,float Fall);void TapWatch(ARunner* R);void Pinned(const ARunner* R);bool IsPinned(const ARunner* R);
enum EMood:uint8 {Lying,Waiting,Feeding,Roaming,Alert,Searching,Hunting,Striking,Staggered,Rising,Moods};
enum EKind:int32 {Shambler,Limper,Walker,Jogger,Brute,Sprinter,Crawler,Screamer,Bloater,Titan,KindCount};
// What a special one is doing right now. Replicated, so every machine can show the wind-up.
enum ETrick:uint8 {NoTrick,Calling,Swelling,Charging,Slamming,Volleying,Raging};
enum EPerk:int32 {FastHands=1,BodyArmor=2,QuickFeet=4,SecondWind=8,FieldMedic=16,Scavenger=32,DeepPockets=64};
// AField::Effect kinds. To is where a lob lands, Size its flight time; otherwise Size is a radius.
enum EEffect:uint8 {FxLob,FxSplash,FxPool,FxBurst,FxScream,FxSlam,FxFire,FxNuke,FxShock,FxChiefIn,FxChiefDown,FxPickup,FxMark,FxStrike,FxBlink,FxDark}; /* the last four are the Motorman's: a mark on the floor (To is one centimetre above At for each hundredth of a second it waits), the strike, him leaving At for To, the lights going */ int32 BossMoves(int32 Map);uint8 BossMove(int32 Map,int32 Turn);inline float RingTime(int32 k){return (k/2)*2.1f+(k%2)*.95f;}constexpr float RingPace=950,StokeShare=.04f; /* StokeShare: how much of his health breaks the Foreman's furnace */ // which ETrick a boss does on each turn (Bosses.inl)
enum ENote:uint8 {NotePickup,NoteWind,NoteDragged};
// A healthy person made from one of the scanned bodies, and where their chest is right now.
bool MakePerson(USkeletalMeshComponent* Mesh,int32 Body,const FLinearColor& Cloth);
FTransform ChestOf(const USkeletalMeshComponent* Mesh);
// The four playable survivors: two men, then two women.
constexpr int32 LookCount=4;
bool MakeSurvivor(USkeletalMeshComponent* Mesh,int32 Look);
enum ELimb:uint8 {LeftLeg=1,RightLeg=2,Legless=4,LeftArm=8,RightArm=16};
}
UCLASS()
class AHollow : public AActor {
 GENERATED_BODY()
public:
 AHollow();
 virtual void BeginPlay() override;
 virtual void Tick(float Dt) override;
 virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
 static void Preload(UObject* Owner,TArray<TObjectPtr<UObject>>& Keep);
 UPROPERTY() TObjectPtr<UCapsuleComponent> Hull;
 UPROPERTY() TObjectPtr<USkeletalMeshComponent> Mesh;
 UPROPERTY(ReplicatedUsing=Make) int32 Kind=-1;
 UPROPERTY(Replicated) int32 Variation=0;
 UPROPERTY(Replicated) int32 Health=62;
 int32 Worth=0; // team points its death paid; the player who did it gets the same
 UPROPERTY(ReplicatedUsing=Tricked) uint8 Trick=0; // ETrick
 UPROPERTY(Replicated) int32 Full=0; // health it started with, for the boss bar
 UFUNCTION() void Tricked();
 UPROPERTY(ReplicatedUsing=Marked) uint8 Elite=0; // Night::EElite: what is special about this one beyond its kind
 UFUNCTION() void Marked();
 UPROPERTY(Replicated) FVector_NetQuantize Sight=FVector::ZeroVector;UPROPERTY(Replicated) uint8 Stance=0; // where a boss with a gun is aiming, and what he is doing with it
 UPROPERTY() TObjectPtr<class UStaticMeshComponent> Weapon;
 UPROPERTY(Replicated) uint8 Ride=0;UPROPERTY(Replicated) FVector_NetQuantize Grip=FVector::ZeroVector;float Dash=0;bool Tied=false,Thumped=false;bool RideStep(float D,AField* S); // chasing or hanging on to the train (Train.inl)
 UPROPERTY(ReplicatedUsing=Moved) uint8 Mood=Night::Waiting;
 UPROPERTY(Replicated) uint8 Take=0; // which attack, stagger or get-up
 UPROPERTY(ReplicatedUsing=Lamed) uint8 Limbs=0;
 UPROPERTY(ReplicatedUsing=ShowWounds) TArray<FWoundMark> Wounds;
 UPROPERTY(Replicated) FVector_NetQuantize Impact=FVector::ZeroVector;
 UPROPERTY(Replicated) uint8 ImpactPart=0;
 UFUNCTION() void Make();
 UFUNCTION() void Moved();
 UFUNCTION() void Lamed();
 UFUNCTION() void ShowWounds();
 UFUNCTION(NetMulticast,Unreliable) void Flinch(uint8 Part,FVector_NetQuantizeNormal Way,uint8 Force);
 void Hit(int32 Damage,FVector Way,uint8 Part=2);
 // Damage from one bullet, by body part. Returns what it struck for the blood effects.
 uint8 Shot(const FHitResult& H,const FVector& Way,int32 Tool,float Damage,bool& Head,float Distance);
 void Hear(const FVector& Point,float Loudness);
 void Rouse(const FVector& Point,bool Known);
 void Become(uint8 Next,float Hold=0);
 static void ClimbDrill(UWorld* W,float D);static void ClimbShots(UWorld* W,class APlayerController* PC,AHollow* Z,int32 Part); // -ClimbTest
 void Shove(const FVector& By){Push+=By;} TWeakObjectPtr<ARunner>& Killer(){return Bane;} bool Active() const {return Health>0&&Mood>=Night::Alert;} AActor* Hunts() const {return Prey.Get();}
 FVector Chest() const;
 FVector SkullPoint() const;
 bool Horde=false,Rendered=false;float Age=0,Down=0;
 float Pace=0,LastTravel=0,Stuck=0;
 uint8 Shown=255;
 friend class ARunner;friend class AField;friend struct FStage; friend struct FBossKit;
 bool Heavy() const {return Kind==Night::Brute||Kind==Night::Titan;}
 bool Motorman() const {return Kind==Night::Titan&&Variation==4;} bool Special() const {return Kind>=Night::Screamer;}
private:
 struct FSpring {FVector3f At=FVector3f::ZeroVector,Speed=FVector3f::ZeroVector;void Run(float D,float K,float C){Speed+=(-At*K-Speed*C)*D;At+=Speed*D;}};
 UPROPERTY() TArray<TObjectPtr<class UMaterialInstanceDynamic>> Skins;
 FVector Seen=FVector::ZeroVector,SeenSpeed=FVector::ZeroVector,Goal=FVector::ZeroVector,Heading=FVector::ZeroVector,Push=FVector::ZeroVector,Mark=FVector::ZeroVector;
 TWeakObjectPtr<AActor> Prey;
 FVector Landing=FVector::ZeroVector;float Apex=0;bool Climbing=false,Ledge=false;
 float Rise=0;
 float Hold=0,Notice=0,Poll=0,Steer=0,Cool=0,Lost=0,Fall=0,Shock=0,LegHurt[2]={0,0},ArmHurt[2]={0,0},Voice=2,Still=0,Bias=0,Lean=0,Stoop=0,Leg=80,Fade=.3f,Reach=1;
 float FeedTurn=1,Twitch=0;bool Struck=false,Loud=false;
 int32 Gait[3]={0,0,0};// stroll, travel, stand
 FSpring Torso,Skull;
 void Think(float D,AField* S);
 void Act(float D,AField* S);
 void Scale(float D);
 // One behind the other on a ladder. Room: how far above this one the next is on the same way up; Queued: how long it has waited for that already; Await: stands at the foot until then.
 double Room_(const FVector& To,double Top,float* Pace_=nullptr) const;float Queued=0,Await=0;
 // The climb as one sees it: hand over hand on the rungs (ClimbHollow.inl, ClimbLook.h). Rungs: this body is climbing now.
 TSharedPtr<Night::FClimber> Climber;bool Rungs(float D,float Lift);void Scaled(float D);void ClimbMeasure(float D);void ClimbTold();
 // Notices when this one is getting nowhere and frees it. Closest is the shortest route to the prey so far.
 void Watch(float D,AField* S);bool Hop(AField* S);void Settle();
 FVector Anchor=FVector::ZeroVector,PreyAt=FVector::ZeroVector,Caught=FVector::ZeroVector;float Idle=0,Laps=0,Watched=0,Retry=0;uint16 Closest=MAX_uint16;uint8 Rung=0;bool Noted=false;
 bool Hanging() const;bool Clear(const FVector& To) const;
 FVector Feet() const;
 void Walk(const FVector& Way,float Speed,float D,AField* S);
 void Animate(float D);
 void Speak(float D);
 void Collapse();
 void Lower();
 float Natural(int32 Clip) const;
 int32 PickClip(float Speed) const;
 float Swift(bool Stroll) const;
 bool Sees(const ARunner* R) const;
 // ---- specials (Specials.inl) and bosses (Bosses.inl)
 float TrickFor=0,TrickCool=3,TrickSeen=0,Haste=0;int32 TrickStep=0;FVector TrickAt=FVector::ZeroVector;TWeakObjectPtr<ARunner> Bane; // Bane: who struck last
 bool SpecialStep(float D,AField* S); // server: true when it has taken over from Act for this frame
 void SpecialDress();                 // everyone: size and colours, at the end of Make
 void SpecialLook(float D);           // everyone: wind-ups, glow and sound, at the end of Animate
 void SpecialDeath(AField* S);        // server: at the moment of death
 bool TitanStep(float D,AField* S);void TitanDress();void TitanLook(float D);void TitanDeath(AField* S);bool Wrath=false;uint8 TitanSeen=0;int32 NextMove=0;float EmberFor=0,Crash=0;TArray<TPair<FVector,float>> Embers;
 void CallDown(const FVector& At,float Wait,AField* S);void StepStrikes(AField* S);float NextStrike=5,Scrape=0;int32 Landed=0;TArray<TPair<int32,const void*>> Settled;TMap<const void*,float> Burnt;int32 Tread=-1; // the Motorman's strikes from above, held in Embers with the time each one lands
 // ---- big ones under a low ceiling: how much room there is above, and how far down they have gone (0 to 1)
 void Duck(float D,bool Up,bool Near);float Room=9999,RoomPoll=0,Crouch=0;
};
