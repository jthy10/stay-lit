#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GunFX.generated.h"
namespace Night { enum EChip:int32 {ChipPlaster,ChipWood,ChipGlass,ChipChina,ChipDown,ChipMetal,ChipLid,ChipKinds}; bool Hosting(); void NoteSkin(const AActor* Town,int32 Material,const TArray<FVector>& P,const TArray<FVector>& N,const TArray<int32>& I); } // what the town's walls are drawn with, see GunFX.cpp
class UProceduralMeshComponent;class UPointLightComponent;class UDecalComponent;class UAudioComponent;class UStaticMeshComponent;class USoundBase;class USoundAttenuation;class UMaterialInstanceDynamic;

// What a bullet met. Chosen on the server so both players see and hear the same thing.
enum class ESurface:uint8 {Stone,Metal,Dirt,Wood,Glass,Flesh,Head,None,Steel,Snow,Gravel,Water}; inline FVector LobPoint(const FVector& From,const FVector& To,float T){return FMath::Lerp(From,To,double(T))+FVector(0,0,4*T*(1-T)*(40+.08*FVector::Dist(From,To)));} // the path of a lob, the same on every machine

// Local gunfire presentation: recorded shots with room or street tails, muzzle flash and smoke,
// ejected cases, impacts and blood. Everything is pooled, and nothing here affects play.
UCLASS(NotPlaceable,Transient)
class AGunFX : public AActor {
 GENERATED_BODY()
public:
 AGunFX();
 static AGunFX* Get(const UObject* World);
 virtual void Tick(float D) override;
 void Fire(int32 Tool,const FVector& Muzzle,const FVector& Way,bool Mine,bool Indoor,int32 Side=0); // Side: which starting pistol
 void Eject(int32 Tool,const FVector& Port,const FVector& Right,const FVector& Carried);
 void Wisp(const FVector& Muzzle,float Strength); void Scuff(const FVector& At,const FVector& Along,float Strength); // dust and grit from under someone who slides
 void Blaze(const FVector& Body);void Jolt(const FVector& From,const FVector& To); // someone on fire; an arc between two bodies
 void Steam(const FVector& Vent,const FVector& Way,float Strength);
 void Trace(const FVector& From,const FVector& To,int32 Tool);
 void Strike(const FVector& Point,const FVector& Normal,const FVector& Way,ESurface Surface,bool Quiet=false);
 void Blood(const FVector& Point,const FVector& Way,ESurface Part,float Amount,bool Quiet=false);
 void Pool(const FVector& Floor);void Embers(const FVector& Point,float Strength);
 void Cue(const FString& Name,float Volume=1,float Pitch=1);
 void At(const FString& Name,const FVector& Point,float Volume=1,float Pitch=1,int32 Reach=1);
 FString Vary(const TCHAR* Name,int32 Count);
 // Loads every sound up front, so nothing stalls the first time it is heard.
 void Warm();
 void Show(uint8 Kind,const FVector& A,const FVector& B,float Size);void Aim(const FVector& From,int32 Tool);void Stick(USceneComponent* Host,const FVector& Point,const FVector& Normal,ESurface Surface,float Thick,float Cap);void Glimmer(const FVector& P,const FLinearColor& C,float Watts,float Radius,float Fog=1);void Hush();void Wipe();FVector Overhead(const FVector& P) const;bool Wet=false; // rain on the ground: low hits throw water
 // ---- things that blow up and break (BlastFX.inl, called from Breakage.inl)
 void Explode(const FVector& Mid,uint8 Seed);void DrumLeft(int32 Which,const FVector& Foot,bool Gone);void DrumBurns(int32 Which,const FVector& Foot,const FVector& Leak,float Since,float D);
 void Chips(int32 Kind,const FVector& P,const FVector& Way,int32 Count,float Speed,float Size,const FVector& Spread,const FQuat& Q); // pieces that fly, fall and lie about: Night::EChip
 void Crack(USceneComponent* Host,const FVector& P,const FVector& N,float Size);void Tear(USceneComponent* Host,const FVector& P,const FVector& N,int32 Hits);void Leak(const FVector& P,const FVector& N,float Seconds);void Plaster(const FVector& P,const FVector& N,float Amount,bool Quiet);
private:
 friend struct FBlasts;
 struct FMote {FVector P,V;float Age=0,Life=1,Size=1,Grow=0,Turn=0,Spin=0,Drag=0,Fall=0,Seed=0;FColor C;bool Streak=false;}; friend struct FBossKit;friend struct FFires;
 struct FCase {FVector P,V;FRotator R;FVector Spin;float Age=99;int32 Bounces=0;bool Shell=false,Rest=true;};
 struct FMark {float Age=0,Grow=0,Size=0;};
 enum {Smoke,Flame,Spark,Drop,Kinds};
 TArray<FMote> Motes[Kinds];bool Shown[Kinds]={};
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Sheets[4];
 UPROPERTY() TObjectPtr<UPointLightComponent> Lights[2];
 float Glow[2]={},Power[2]={};
 TArray<FCase> Cases;UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> CaseMeshes;int32 NextCase=0;
 UPROPERTY() TArray<TObjectPtr<UDecalComponent>> Marks;TArray<FMark> MarkState;int32 NextMark[2]={};
 UPROPERTY() TMap<FString,TObjectPtr<USoundBase>> Library;
 UPROPERTY() TObjectPtr<USoundAttenuation> Reaches[3];
 UPROPERTY() TObjectPtr<UAudioComponent> Tails[2];
 TMap<FString,int32> Last;
 USoundBase* Sound(const FString& Name);
 struct FArc {FVector From,To;float Age=0,Flight=1;bool Fire=false;};struct FVat {FVector P;float Age=0,Radius=0,Fume=0;int32 Mark=-1;bool Fire=false;};struct FGlow {FVector P;FLinearColor C;float Watts=0,Radius=0,Age=0,Life=0,Fog=1;};struct FOmen {FVector P,Roof;float Age=0,Life=1,Radius=0,Next=0;};TArray<FOmen> Omens;TArray<FArc> Arcs;TArray<FVat> Vats;TArray<FGlow> Glows,Asks;TArray<UPointLightComponent*> Lamps;void Flare(const FVector& P,const FLinearColor& C,float Watts,float Radius,float Life);void StepHazards(float D,const FVector& Eye);void Emit(int32 Kind,const FMote& M);
 void Burn(const FVector& Point,float Size,int32 Around=0);void Scar(const FVector& Point,const FVector& Normal,const FVector& Way,int32& Kind);
 void Mark(bool Red,const FVector& Point,const FVector& Normal,float Size,const FLinearColor& Tone,float Grow=0);
 void DrawSheet(int32 Kind,const FVector& Eye,const FRotator& Look);
};
