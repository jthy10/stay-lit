#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Animation/AnimInstance.h"
#include "Engine/NetSerialization.h"
#include "Infected.generated.h"
class USkeletalMeshComponent;class UCapsuleComponent;class ARunner;class AField;

// Everything the pose needs for one frame. Written on the game thread, read by the worker.
struct FInfectedPose {
 int32 Clip=-1,Old=-1,Upper=-1;
 float Frame=0,OldFrame=0,Fade=1,UpperFrame=0,UpperWeight=0;
 FQuat4f Torso=FQuat4f::Identity,Skull=FQuat4f::Identity;
 float Jaw=.1f,Girth=1,Limbs=1,Hang[2]={0,0};
 bool Plant=false;float Step=.016f;
 // Survivors on the title screen: both hands go to these places, measured from the chest.
 bool Hold=false;FVector Hand[2]={FVector::ZeroVector,FVector::ZeroVector};FQuat Palm[2]={FQuat::Identity,FQuat::Identity};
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
namespace Night {
enum EMood:uint8 {Lying,Waiting,Feeding,Roaming,Alert,Searching,Hunting,Striking,Staggered,Rising,Moods};
enum EKind:int32 {Shambler,Limper,Walker,Jogger,Brute,Sprinter,Crawler,KindCount};
// A healthy person made from one of the scanned bodies, and where their chest is right now.
bool MakePerson(USkeletalMeshComponent* Mesh,int32 Body,const FLinearColor& Cloth);
FTransform ChestOf(const USkeletalMeshComponent* Mesh);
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
 bool Active() const {return Health>0&&Mood>=Night::Alert;}
 FVector Chest() const;
 FVector SkullPoint() const;
 bool Horde=false,Rendered=false;float Age=0,Down=0;
 float Pace=0,LastTravel=0,Stuck=0;
 uint8 Shown=255;
 friend class ARunner;friend class AField;
private:
 struct FSpring {FVector3f At=FVector3f::ZeroVector,Speed=FVector3f::ZeroVector;void Run(float D,float K,float C){Speed+=(-At*K-Speed*C)*D;At+=Speed*D;}};
 UPROPERTY() TArray<TObjectPtr<class UMaterialInstanceDynamic>> Skins;
 FVector Seen=FVector::ZeroVector,SeenSpeed=FVector::ZeroVector,Goal=FVector::ZeroVector,Heading=FVector::ZeroVector,Push=FVector::ZeroVector,Mark=FVector::ZeroVector;
 TWeakObjectPtr<AActor> Prey;
 FVector Landing=FVector::ZeroVector;float Apex=0;bool Climbing=false,Ledge=false;
 float Rise=0;
 float Hold=0,Notice=0,Poll=0,Steer=0,Cool=0,Lost=0,Fall=0,Shock=0,LegHurt[2]={0,0},ArmHurt[2]={0,0},Voice=2,Still=0,Bias=0,Lean=0,Leg=80,Fade=.3f,Reach=1;
 float FeedTurn=1,Twitch=0;bool Struck=false,Loud=false;
 int32 Gait[3]={0,0,0};// stroll, travel, stand
 FSpring Torso,Skull;
 void Think(float D,AField* S);
 void Act(float D,AField* S);
 void Scale(float D);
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
};
