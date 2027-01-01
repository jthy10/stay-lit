#pragma once
#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "GameFramework/Actor.h"
#include "Engine/NetSerialization.h"
#include "Breakage.generated.h"
#define BREAK_READY 1
#define BREAK_LINKED 1
class AField;class ARunner;class AHollow;class UPrimitiveComponent;class UStaticMeshComponent;class UProceduralMeshComponent;
// Red barrels that burn and go up, thin walls that get real holes, and small things that break (Breakage.inl). The map builders place
// them with RedBarrel, WeakWall and Fragile (BreakKit.inl); what they look like when they go is in BlastFX.inl and GunFX.cpp.
namespace Night {
struct FDrum {
 FVector P=FVector::ZeroVector;float Yaw=0;                                     // the foot of it, in the world
 TWeakObjectPtr<UPrimitiveComponent> Hull;TWeakObjectPtr<UStaticMeshComponent> Look,Wreck;
 bool Gone=false,Dressed=false;float Burn=0;FVector Leak=FVector::ZeroVector;     // what this machine shows, and where the fire comes out of it
 float Fuse=-1;int32 Back=-1;TWeakObjectPtr<ARunner> Who;                        // server: seconds until it goes, the round it is replaced in (ABreakage::Round), and whose it is
};
enum EFragile:uint8 {FTelly,FPipe,FFuse,FPane,FCushion}; // what Fragile() can be
enum EBreak:uint8 {BreakChina=5,BreakMirror,BreakPicture,BreakLamp,BreakSoft,FragileFirst=20}; // AField::FLoose::Kind of what does not simply roll away
struct FPunch {FVector2f At=FVector2f::ZeroVector;float R=4;};
struct FWeak {
 FTransform At;float W=100,H=200;int32 Front=0,Back=0;FColor TF=FColor::White,TB=FColor::White; // At: middle of the foot, front towards -Y, as the builder has it
 TWeakObjectPtr<UPrimitiveComponent> Hull;TArray<TWeakObjectPtr<UProceduralMeshComponent>> Mesh;TArray<FPunch> Holes;bool Stale=true;float Wait=0;
};
struct FBreakables {
 TWeakObjectPtr<AField> Field;int32 Town=-1;TArray<FDrum> Drums;TArray<FWeak> Walls;float Snow=0,Soot=0,Wet=0;
 void Own(AField* S);                                                            // called by the builder before anything is added: a new town starts empty
};
FBreakables& Breakables();
constexpr float DrumHurts=480,DrumKills=620;                                     // how far a barrel reaches: survivors, infected
// Server: the middles of the barrels that still stand, and how far one hurts a survivor.
void LiveBarrels(const UWorld* W,TArray<FVector>& Middles,float& Radius);
}
// What of it all is gone, the same for everybody. The server spawns one when a town with breakable things is built.
UCLASS(NotPlaceable,Transient)
class ABreakage : public AActor {
 GENERATED_BODY()
public:
 ABreakage();
 static ABreakage* Of(const UObject* Any);
 virtual void Tick(float D) override;
 virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
 UPROPERTY(Replicated) int32 Town=-1;
 UPROPERTY(Replicated) int32 Gone=0;                 // one bit for each barrel
 UPROPERTY(Replicated) int32 Alight=0;
 UPROPERTY(Replicated) TArray<uint32> Holes;         // wall 5 bits, across 9, up 9, size 9 (quarter centimetres)
 UFUNCTION(NetMulticast,Reliable) void Boom(uint8 Which,FVector_NetQuantize At,uint8 Seed);
 UFUNCTION(NetMulticast,Reliable) void Lit(uint8 Which,FVector_NetQuantize At);  // a bullet went in here, and what comes out burns
 // ---- server
 void Hurt(int32 Which,ARunner* Who,float Harm,const FVector& At);
 void Punch(int32 Wall,FVector2f At,float R);
 void Blow(int32 Which);
 int32 Booms=0,Fell=0;                               // counted for the test
private:
 struct FKick {FVector P;float Age=0;TSet<TWeakObjectPtr<AHollow>> Done;};TArray<FKick> Kicks; // bodies that are thrown, on every machine
 int32 LastWave=0,Round=0;bool Fought=false;uint32 Seen=0;float Rock=0;            // Rock: how hard the ground still shakes for whoever plays here
 void BreakTest(float D);
 void Show(float D);void Server(float D);void Throw(float D);void Restock();
};
