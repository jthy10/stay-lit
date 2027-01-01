#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Infected.h"
#include "TownNav.h"
#include "Climb.h"
#include "LongNight.h"
#include "TransitLine.h"
#include "Story.h"
#include "Ward.generated.h"

#define NIGHT_TARGET
namespace Night {
 bool StoryAstray(const AField* S); // the last stand: every player has been away from the roof too long, so the families are open to attack
 struct FAtmosphere; struct FTownNav; bool Hosting();
 inline bool Rainy(int32 District){return District==6||District==Story::HotelMap;} // the storm hangs over the town and the city
 struct FStash {FVector P;int8 Kind=-1,Tier=-1;TWeakObjectPtr<USceneComponent> Full;};
}
USTRUCT()
struct FShotMark {
 GENERATED_BODY()
 UPROPERTY() FVector_NetQuantize Point=FVector::ZeroVector;
 UPROPERTY() FVector_NetQuantizeNormal Normal=FVector::UpVector;
 UPROPERTY() uint8 Surface=0;
};
UCLASS()
class ALitMode : public AGameModeBase {
 GENERATED_BODY()
public:
 ALitMode();
 virtual void PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& UniqueId,FString& Error) override;
 virtual void RestartPlayer(AController* Player) override;
 virtual APlayerController* Login(UPlayer* NewPlayer,ENetRole Remote,const FString& Portal,const FString& Options,const FUniqueNetIdRepl& UniqueId,FString& Error) override;
 virtual void ChangeName(AController* Other,const FString& Name,bool Changed) override;
};
UCLASS()
class ALitController : public APlayerController {
 GENERATED_BODY()
public:
 virtual void ServerExecRPC_Implementation(const FString& Msg) override;
 virtual void ServerToggleAILogging_Implementation() override;
 virtual void ServerPause_Implementation() override;
};
UCLASS()
class AField : public AGameStateBase {
 GENERATED_BODY()
public:
 AField();
 virtual void PostInitializeComponents() override;
 virtual void BeginPlay() override;
 virtual void Tick(float Dt) override;
 virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
 // Set on the copy that stands behind the title screens: scenery around Focus and nothing else.
 bool Stage=false;double Cut=0;FVector Focus=FVector::ZeroVector;
 void Scenery();
 UPROPERTY(ReplicatedUsing=OnDistrict) int32 District=-1;
 UPROPERTY(Replicated) int32 Wave=0;
 UPROPERTY(Replicated) int32 HordeRemaining=0;
 UPROPERTY(Replicated) float Clock=10.f;
 UPROPERTY(Replicated) int32 Phase=0;
 UPROPERTY(Replicated) int32 HP=100;
 UPROPERTY(Replicated) int32 Kills=0;
 UFUNCTION() void OnDistrict();
 UFUNCTION(NetMulticast,Unreliable) void Volley(ARunner* Shooter,FVector_NetQuantize Origin,uint8 Weapon,const TArray<FShotMark>& Dents);
 UFUNCTION(NetMulticast,Unreliable) void Howl(FVector_NetQuantize From);
 // Things a bullet can move, see Knock.inl. Only for show, so every machine moves its own.
 struct FLoose {TWeakObjectPtr<class UInstancedStaticMeshComponent> Set,Body;int32 Id=0;FVector P=FVector::ZeroVector,V=FVector::ZeroVector,Spin=FVector::ZeroVector,Size=FVector::OneVector,Mid=FVector::ZeroVector;FQuat Q=FQuat::Identity,Was=FQuat::Identity,Goal=FQuat::Identity;FLinearColor Tint=FLinearColor::White;float Scale=1,Age=0,Still=0,Hiss=0,FromZ=0,ToZ=0;uint8 Kind=0;int32 Bounces=0;bool Live=false,Settling=false;};
 struct FSwing {TWeakObjectPtr<class UInstancedStaticMeshComponent> Door;FTransform Hinge;FVector Size=FVector::OneVector;float Angle=0,Speed=0;int32 Hits=0;bool Live=false;};
 TArray<FLoose> Loose;TArray<FSwing> Swings;
 void Knock(const FVector& From,uint8 Weapon,const TArray<FShotMark>& Dents);
 void Shove(FLoose& L,const FVector& Way,const FVector& At,float Force);
 void StepLoose(float D);
 void Fling(const FVector& P,const FQuat& Q,const FVector& V); // the wreck of the tablet
 // Pacing: a short break to spend cash, then a wave that arrives in directed pulses.
 void Direct(float D);
 void Siege(float D);
 AHollow* Spawn(const FVector& Point,int32 Kind,uint8 Mood,bool Horde);
 int32 PickKind(bool Horde) const;
 bool Unseen(const FVector& Feet,double Min) const;
 bool FindSpawn(const FVector& Around,double Min,double Max,float Heading,FVector& Out);
 bool Relocate(AHollow* Z,bool Force=false);
 bool Reveal(AHollow* Z,const TArray<ARunner*>& For); // the last one or two that nobody finds: to where one of these players has a free line to them, outside what anybody is looking at
 void Withdraw(AHollow* Z);
 // Infected that got stuck: how many now, how often, what freed them and where it happens.
 struct FStuckSpot {FVector P;int32 Count;};struct FOwed {int32 Kind,Health;};
 TArray<FStuckSpot> StuckSpots;TArray<FOwed> Owed;int32 StuckNow=0,StuckTimes=0,StuckFreed[6]={};
 void NoteStuck(AHollow* Z,int32 Stage_,bool Freed);
 void StuckReport();
 virtual void EndPlay(const EEndPlayReason::Type Why) override;
 void Noise(const FVector& Point,float Loudness);
 void Killed(AHollow* Z);
 void Fresh();
 FVector Generator() const;
 double Closest() const {return District==6?1700:District==Story::HotelMap?700:1250;} // the tower is small rooms and stairs
 float Heat=0,Relax=0,PulseAngle=0;
 int32 PulseLeft=0,Misses=0,Spawned=0,Exposed=0;
 UPROPERTY() TArray<TObjectPtr<UObject>> Loaded;
 void BeginNight(int32 Which);
 // Matches run by the lobby server.
 UPROPERTY(Replicated) bool Public=false;
 UPROPERTY(Replicated) int32 Calls=0;
 float ReportTimer=0;bool Joined=false;
 void OpenRoom();
 void Report(float D);
 void ReturnFallen();
 void CallHorde(ARunner* Who);
 int32 Crowd() const;
 void Next();
 UPROPERTY(Replicated) bool Marathon=false;
 UPROPERTY(Replicated) bool FriendlyFire=false;
 UPROPERTY(Replicated) int32 Difficulty=1;
 int32 HordeTarget() const; // Director.inl
 UPROPERTY(Replicated) int32 Points=0;
 UPROPERTY(Replicated) int32 Combo=0;
 UPROPERTY(Replicated) float Bonus=0; // seconds of double cash left
 UPROPERTY(Replicated) float Fury=0;  // seconds of double damage left
 UPROPERTY(Replicated) TObjectPtr<AHollow> Chief; // the boss, while one is alive
 // Shown on every machine. Kind is Night::EEffect; At and To are world points, Size a radius or a flight time.
 UFUNCTION(NetMulticast,Reliable) void Effect(uint8 Kind,FVector_NetQuantize At,FVector_NetQuantize To,float Size);
 // Hazards, server only (Hazards.inl): lobbed acid, acid pools and blasts.
 struct FLob {FVector From,To;float Age=0,Flight=1,Radius=0;int32 Harm=0;bool Pool=false,Fire=false;};struct FAcid {FVector P;float Left=0,Radius=0,Tick=0;int32 Harm=0;};
 TArray<FLob> Lobs;TArray<FAcid> Acids;struct FFuse {FVector P;float Left=0;TWeakObjectPtr<ARunner> Who;TWeakObjectPtr<AHollow> From;};TArray<FFuse> Fuses;float AcidClock=0;void SpecialTest(ARunner* P,float D); // Fuses: dead bloaters about to burst
 void Lob(const FVector& From,const FVector& To,float Flight,float Radius,int32 Harm,bool Pool);
 // Hurts survivors, infected or both around a point, with cover. Kills are credited to Who when set.
 void Blast(const FVector& At,float Radius,int32 ToSurvivors,int32 ToInfected,ARunner* Who,AHollow* Skip=nullptr);
 void StepHazards(float D);void ClearHazards();
 // Reinforcements a screamer or boss calls in, out of sight. They count towards the wave.
 int32 Summon(const FVector& Near,int32 Count);int32 Extra=0; // Extra: summoned this wave
 // Bosses (BossWave.inl).
 bool BossWave(int32 W) const {return Chapter>=0?BossRound:W>0&&W%(Transit?Night::LineRounds:5)==0;}bool BossDue=false;float BossIn=0;int32 BossTries=0,ChiefHealth=0,ChiefFull=0;void BossCheck(float D);void StepBoss(float D);void ChiefFell(AHollow* Z);
 // Drops (Upgrades.inl).
 int32 DropsLeft=0;void MaybeDrop(AHollow* Z);void Collect(ARunner* Who,class ADrop* D);
 // ----
 float Chain=0;
 UPROPERTY() TObjectPtr<class UAudioComponent> Ambience;
 UPROPERTY() TObjectPtr<class UAudioComponent> BackgroundAmbience;
 int32 Constructed=-1,Seed=0,HeardWave=0;
 float Reinforce=0,Weather=0,RoundPoll=0;
 UPROPERTY() TObjectPtr<class UAudioComponent> ScoreMusic;
 UPROPERTY() TObjectPtr<class UAudioComponent> MenuMusic;
 float ScoreTimer=0; int32 ScorePhase=-1;
 TSharedPtr<Night::FTownNav> TownNav;
 // What the district builder left behind for play: climbs, ladders, good hiding places for
 // stashes, holes the infected crawl out of, and floors that must stay reachable.
 TArray<Night::FHop> Hops;
 TArray<Night::FLadder> Ladders;
 TArray<FVector> Ducks; /* pipes at head height: players crouch under them, the infected bend */ struct FLow {FBox2D Area;double Floor=0,Top=0;};TArray<FLow> Lows; // ceilings that are drawn but not solid, for anyone too tall to stand under them
 TArray<FVector> Caches,Entries,Checks;
 // Stashes refill when a wave is cleared; one bit of Looted for each that has been emptied.
 TArray<Night::FStash> Stashes;
 UPROPERTY(Replicated) uint64 Looted=0;
 // A second crate deep in the map, open from the start of every odd wave until the next even one.
 FVector Depot=FVector::ZeroVector;
 bool DepotOpen() const {return !Depot.IsZero()&&Phase<2&&Wave%2==1;}
 // The way out in Extraction: something to start first, then somewhere to reach.
 FVector Lever=FVector::ZeroVector,Exit=FVector(-1500,-1300,100);
 FString LeverName,LeverTask,ExitName=TEXT("EXIT"),ExitTask=TEXT("RUN TO THE EXIT");
 UPROPERTY(Replicated) bool Primed=false;
 bool Take(ARunner* Who,int32 Which);
 // The long night (LongNight.inl): what is different about this round, the job on offer, and the end of the line.
 UPROPERTY(Replicated) int32 Twist=0;                  // Night::ETwist, one bit each
 UPROPERTY(Replicated) uint8 Job=0;UPROPERTY(Replicated) int32 JobDone=0;UPROPERTY(Replicated) int32 JobNeed=0;UPROPERTY(Replicated) float JobLeft=0;
 UPROPERTY(Replicated) uint8 Finale=0;                 // 0 not yet, 1 under way, 2 won
 UPROPERTY(Replicated) uint8 Vote=0;                   // the crew stays on after winning
 // Two small shops far from the start, set by the map builder like Depot. Guns and their upgrades at one, perks at the other, both 20% cheaper.
 FVector Armory=FVector::ZeroVector,Clinic=FVector::ZeroVector;float ArmoryYaw=0,ClinicYaw=0;
 // The smaller maps have room for one of the two. Which one is open is drawn anew each night and at every stop of the line:
 // 1 the armory, 2 the clinic. The builder sets Spot and draws both, tagged ShopArmory and ShopClinic; ShowShop() picks.
 UPROPERTY(ReplicatedUsing=ShowShop) uint8 ShopRoll=0;FVector ShopSpot=FVector::ZeroVector;float SpotYaw=0;void RollShop();
 UFUNCTION() void ShowShop();
 // Transit (Transit.inl): three waves at a stop, the third with a boss, then the train to the next town.
 UPROPERTY(Replicated) bool Transit=false;
 UPROPERTY(Replicated) int32 Towns=0; // stops cleared so far
 UPROPERTY(Replicated) TObjectPtr<class ATrain> Train;
 float Trickle=0,LineSaid=0;int32 LineCue=0;bool Swapping=false;bool LineBusy() const;void StepLine(float D);void Chasers(int32 Part);int32 Rushed=0;void LineCleared();void ChangeTown(int32 Which);bool Demolish();
 // The campaign (Campaign.h). Chapter is -1 outside of it, and is known before a town is built: only then do the builders add what the story needs.
 UPROPERTY(Replicated) int32 Chapter=-1;
 UPROPERTY(Replicated) TObjectPtr<class ACampaign> Tale;
 UPROPERTY(Replicated) bool BossRound=false;
 UPROPERTY(Replicated) int32 StoryRoom=-1;             // in the room before the match: the chapter the host chose
 UPROPERTY(Replicated) uint8 HostWho=Story::Fields;    // who the host plays; the guest is the other one
 bool InStory() const {return Chapter>=0;}
 // Places the story needs, named by the map builders: on the floor where a person stands, Yaw where they look, On what carries it if it moves: then both are in its space (MarkAt gives the world).
 struct FMark {FVector P=FVector::ZeroVector;float Yaw=0;TWeakObjectPtr<USceneComponent> On;};TMap<FName,FMark> Marks;
 bool MarkAt(const FString& Name,FVector& P,float& Yaw);
 // Doors the story keeps shut: these parts are solid until the name is in Opened. The infected plan their ways as if they were open.
 TMultiMap<FName,TWeakObjectPtr<UPrimitiveComponent>> Gates;TSet<FName> Opened;void OpenGate(FName Name);
 TSharedPtr<Night::FAtmosphere> Air;
 void CheckRoutes();
};
UCLASS()
class ARunner : public ACharacter {
 GENERATED_BODY()
public:
 ARunner(const FObjectInitializer& Init);
 UPROPERTY() TObjectPtr<class UCameraComponent> Eye;
 // The campaign: whose body this is (Story::EWho, 0 outside of it), and whether nobody is behind it: the partner of someone who plays alone.
 // The server drives him, so the engine calls him locally controlled; Ours() is what "me" means everywhere in the game code.
 UPROPERTY(Replicated) uint8 Who=0;
 UPROPERTY(Replicated) bool Bot=false;
 UPROPERTY(Replicated) uint8 Rest=0;                   // what he does in a quiet moment (Partner.inl)
 bool Ours() const {return !Bot&&IsLocallyControlled();}
 UPROPERTY() TObjectPtr<class USpotLightComponent> Lamp;
 UPROPERTY() TObjectPtr<class UPointLightComponent> WeaponFill;
 bool BlackwoodPresentation=false;
 int32 GraphicsPreset=1;
 int32 PostEffects=0x3D;
 bool ShowFPS=true;
 float GraphicsMemoryPoll=0;
 bool GraphicsMemoryReduced=false;
 float FrameSeconds=1.f/60;
 int32 FootVariant=0;float Shaken=0; // Shaken: seconds of slow left from a scream
 int32 AcousticRoom=-1;
 float AcousticPoll=0;
 UPROPERTY() TObjectPtr<class UReverbEffect> RoomReverb;
 int32 HearRoom() const;
 void ApplyPresentation();
 // Chest-camera rig: the weapon leads, and the camera follows with weight.
 bool FullMotion=true;
 float LensWarp=0,LeadYaw=0,LeadPitch=0,Gait=0,StrideAmount=0,Lean=0,Surge=0,LastForward=0;
 float EyeHeight=162,Dip=0,DipSpeed=0,FallSpeed=0,Trauma=0,Punch=0,PunchTarget=0,Blocked=0,LightPoll=0;
 int32 LastFootfall=0;uint8 GaitMode=0;bool Grounded=true;
 UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> LensMaterial;
 UFUNCTION(Server,Reliable) void SetGait(uint8 Mode);
 // Sliding: Climb.cpp moves, Slide.inl shows it. Slide is 0, or a number that is another one for every new slide.
 UPROPERTY(Replicated) uint8 Slide=0;
 class URunnerMove* Legs() const;bool Sliding() const;
 virtual bool CanJumpInternal_Implementation() const override;
 float Skid=0,SlideAsk=0,SkidDust=0,SkidAge=9;bool SlideAir=false;uint8 SlideSeen=0,SlideCount=0;TWeakObjectPtr<class UAudioComponent> Scrape;
 void SlideStep(float D);
 // The smoke a bloater leaves (Smoke.inl): how much of it this survivor has breathed, 0 to 1, and a number that changes with every fit of coughing.
 UPROPERTY(Replicated) float Smoke=0;
 UPROPERTY(Replicated) uint8 Cough=0;
 UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Haze;
 float SmokeSeen=0,CoughAt=-1,CoughNext=0;uint8 CoughSeen=0;
 void SmokeStep(float D);bool Coughing() const {return CoughAt>=0;} // Coughing: the gun is down and one hand is at the mouth
 void ApplyGait(uint8 Mode);
 bool SolidLamps() const;void ShadowLights(AField* S=nullptr);
 FVector2D LensPoint(FVector2D Screen,FVector2D Size) const;
 UPROPERTY() TObjectPtr<USceneComponent> View;
 UPROPERTY() TObjectPtr<USceneComponent> Body;
 // One bit for each weapon slot. Everyone starts with the pickaxe and the pistol.
 UPROPERTY(Replicated) int32 Owned=5;
 // Money for the supply crate. Each survivor earns and spends their own.
 UPROPERTY(Replicated) int32 Cash=0;
 UPROPERTY(Replicated) int32 Perks=0; // Night::EPerk
 UPROPERTY(Replicated) int32 Forge=0; // Transit: how often each gun was rebuilt, four bits a slot
 int32 Tier(int32 Slot) const {return (Forge>>(Slot*4))&15;}
 // The long night: ranks past the first of each perk (four bits each, in the order of the crate), special rounds per gun
 // (four bits a slot, Night::ELoad), boons picked on the train (two bits each) and the three on offer (five bits each, 0 for none).
 UPROPERTY(Replicated) int32 PerkRanks=0;UPROPERTY(Replicated) int32 Loads=0;UPROPERTY(Replicated) int32 Boons=0;UPROPERTY(Replicated) int32 BoonOffer=0;
 UPROPERTY(Replicated) int32 Streak=0;                 // kills since last hurt
 UFUNCTION(Client,Reliable) void Medal(uint8 Kind,int32 A); // a big moment, told to one survivor (Rewards.inl)
 UPROPERTY(Replicated) uint8 Sidearms=0; // Transit: pistols bought along the line, one bit each
 UPROPERTY(Replicated) int32 Mods=0;  // one bit for each weapon slot whose special upgrade is owned
 int32 Holds(int32 Which) const {static const int32 Pistols[]={12,10,16,12};return Which!=2?Capacity(Which):Mods&4?18:Pistols[Sidearm<4?Sidearm:0];}int32 Carries(int32 Which) const {const int32 N=Which==3?64:Which==5?300:Which==4?240:0;return Perks&Night::DeepPockets?N*(6+((PerkRanks>>24)&15))/4:N;} bool Has(int32 Perk) const {return (Perks&Perk)!=0;}bool Modded(int32 Slot) const {return (Mods&(1<<Slot))!=0;}
 void Credit(AHollow* Z,bool Head); // everything a kill pays the one who made it
 // Permanent progress (Career.inl). It is kept by the player's own game and only shown to others.
 UPROPERTY(Replicated) int32 Level=1;
 UPROPERTY(Replicated) uint8 Title=0;
 UPROPERTY(Replicated) uint8 Wrap=0;  // gun finish
 UPROPERTY(Replicated) uint8 Sidearm=0; // which starting pistol
 UFUNCTION(Server,Reliable) void SetCareer(int32 InLevel,uint8 InTitle,uint8 InWrap,uint8 InSidearm);
 void CareerStep(float D);void CareerGain(int32 Amount);void TakeSidearm();uint8 NextSidearm=0;bool SidearmSet=false;int32 SentSidearm=-1,Worn=0;float CareerAt=0;TWeakObjectPtr<USceneComponent> WornOn;
 // Told to one survivor: a drop was picked up, a perk saved them. Kind is Night::ENote.
 UFUNCTION(Client,Reliable) void Note(uint8 Kind,int32 A);
 // ----
 void Earn(int32 Amount,bool Kill=false);
 // Experience: 10 for each hit, 30 for a head shot, 50 more when one bullet kills two or more.
 UPROPERTY(Replicated) int32 XP=0;
 // Tells the shooter what the shot was worth. An amount of zero only shows the hit marker.
 UFUNCTION(Client,Reliable) void Award(int32 Amount,uint8 Heads,uint8 Collaterals);
 // Achievements, see Feats.inl. The server reports what happened; the owner's game counts it.
 UFUNCTION(Client,Reliable) void Feat(uint8 Kind,int32 A,int32 B);
 int32 FeatBits=0,FeatKills=0;bool FeatIn=false;
 void FeatMark(int32 Bits);
 void FeatFresh();
 void FeatHurt();
 void FeatBuy(int32 Which);
 void FeatStep(float D);
 void FeatSave();
 struct FMedal {FString Name;float At=0;};
 TArray<FMedal> Medals;int32 XpSum=0;float XpAt=-9;
 void Buy(int32 Which);int32 Built=-1; // Built: which town this player's own game has standing, for the train
 int32 AtCrate() const; // 0 no, 1 the crate at the start, 2 the open depot
 FString LootSaid;float LootFor=0;
 UPROPERTY(Replicated) int32 Tool=2;
 UPROPERTY(Replicated) int32 Clip=12;
 UPROPERTY(Replicated) float ReloadTime=0;
 UPROPERTY(Replicated) float ReloadLength=1;
 UPROPERTY(Replicated) bool ReloadEmpty=false;
 // Spare ammunition. The pistol never runs out; the rest is bought with the gun and refilled.
 UPROPERTY(Replicated) int32 Shells=0;
 UPROPERTY(Replicated) int32 Carbine=0;
 UPROPERTY(Replicated) int32 Cells=0;
 UPROPERTY(Replicated) bool LampOn=false;
 int32* Spare(int32 Which) {return Which==3?&Shells:Which==5?&Carbine:Which==4?&Cells:nullptr;}
 static int32 Capacity(int32 Which) {static const int32 Size[]={0,0,12,6,40,30,0,0,0};return Size[Which];}
 void BeginReload();
 void StepReload(float D);
 void Hurt(int32 Damage,const FVector& From);
 void Stand(int32 Health,float Safe);
 FVector Muzzle() const;
 bool Indoors() const;
 void ReloadCues(float T,bool Mine);
 void Recoil();
 struct FSway {float At=0,Speed=0;void Run(float D,float K,float C){Speed+=(-At*K-Speed*C)*D;At+=Speed*D;}};
 FSway Back,Rise,Roll,Twist,Zap;
 float Stress=0,Steps=0,SidePunch=0,SideTarget=0,PumpClock=9,Smoulder=0,Wisp=0,SinceShot=9,LoadHand=0,LastCue=0,HitFlash=0;
 int32 Burst=0,Predicted=12;bool Pumped=true,Ejected=true,AutoFire=false;
 virtual void BeginPlay() override;
 virtual void Tick(float Dt) override;
 virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
 UFUNCTION(Server,Reliable) void Use(int32 Action,FRotator Aim);
 UFUNCTION(Server,Reliable) void SetDisplayName(const FString& RequestedName);
 UPROPERTY(Replicated) FString DisplayName=TEXT("Survivor");
 FString LocalDisplayName=TEXT("Survivor");
 TSharedPtr<class SWidget> NameEditor;
 TSharedPtr<class SEditableTextBox> NameInput;
 void OpenNameEditor();
 void CloseNameEditor(bool Save);
 int32 PreviewChoice=0;
 UPROPERTY(Replicated) int32 Life=100;
 UPROPERTY(Replicated) int32 Personal=0;
 UPROPERTY(Replicated) int32 Shots=0;
 UPROPERTY(Replicated) int32 Hits=0;
 UPROPERTY(Replicated) int32 Headshots=0;
 UPROPERTY(Replicated) int32 Eliminations=0;
 int32 Accuracy() const {return Shots?Hits*100/Shots:0;}
 int32 Rating() const {return Personal+(Shots>=5?Accuracy()*10:0)+Headshots*20;}
 UPROPERTY(Replicated) int32 Rank=0;
 UPROPERTY(Replicated) float Bleed=0;
 UPROPERTY(Replicated) float Aid=0;
 UPROPERTY() TObjectPtr<USceneComponent> Carry;
 int RemoteTool=-1,RainLevel=50,MusicLevel=55; float FootClock=0;
 bool Endless=true,Helping=false,LastAssist=false,GuideChecked=false;
 float Immunity=0,Recovery=0;bool Calling=false;
 FString PatchPath;
 FProcHandle Patch;
 void BuildWeapon();
 // First-person arms and gun, see Arsenal.inl.
 UPROPERTY() TObjectPtr<class USkeletalMeshComponent> Arms;
 UPROPERTY() TObjectPtr<USceneComponent> Haft;
 UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Tubes;
 UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> CarryTubes;
 float DrawClock=9,LoadTail=9,LastLoad=0;bool FirstShell=true,WasLoading=false,StockAway=false,ShellShown=false;
 bool BuildArms();int32 GunLook() const {return Tool==2&&Sidearm>0&&Sidearm<4?20+Sidearm:Tool;} // which model is in hand: each starting pistol has its own
 // How wide the eye sees, for the player's setting and how far the gun is raised.
 float ViewFov(float Raised) const;
 // The light on your hands and gun follows the lamps around you.
 UPROPERTY() TArray<TObjectPtr<class UPointLightComponent>> HandGlow;
 TArray<TWeakObjectPtr<class UPointLightComponent>> NearLamps;float HandPoll=0,HandWant=0,HandNow=0,HandMost=420,HandFill=0;int32 HandSurvey=0;float Gloom=0;bool Murk=false; // how dark it is here, for the reminder about the flashlight
 float Brought=0,Wish=0;                   // the gun coming up out of a sprint, and a shot asked for while it does
FLinearColor HandHue=FLinearColor::White,HandAim=FLinearColor::White;
 void LightHands(float D);
 // Letting go of the gun to fetch the tablet. Fetch counts seconds, or is -1.
 UPROPERTY() TObjectPtr<class UPoseableMeshComponent> Ghost;
 float Fetch=-1;FTransform FetchAt;TArray<TPair<FName,FTransform>> FetchArm;
 void FetchTablet(float D);
 void FetchEnd();
 void PoseArms(float T,float D);
 // Ray gun heat, 0 to 1. Burnt counts down while it is too hot to fire.
 UPROPERTY(Replicated) float Heat=0;
 UPROPERTY(Replicated) float Burnt=0;
 float HotSeen=0,SinceHeat=9,SteamClock=0;bool WasBurnt=false;
 void HeatStep(float D);
 void AddHeat();
 void ShowHeat(float D);
 void StartRoom(bool Public);
 FString Code; // an invite typed or pasted in the menu
 void StopRoom();
 void LeaveMatch();
 bool Leaving=false;float AutoLobby=1;int32 LastLeft=0;
 void ReadRoom();
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 FProcHandle Relay;
 FString Dir,Status,Invite;
 bool Joining=false,Travelled=false,Host=false;
 int32 Menu=0,Shown=-1,Choice=0,Sensitivity=325,AimPercent=75;
 bool MouseReady=false,WaitRelease=false,OptionsReady=false,Invert=false;
 // The body everyone else sees, see Survivor.inl. Figure is one of Night::LookCount, or 255 until its player has said.
 UPROPERTY(Replicated) uint8 Figure=255;
 UFUNCTION(Server,Reliable) void SetFigure(uint8 Which);
 UPROPERTY() TObjectPtr<class USkeletalMeshComponent> Suit;UPROPERTY() TObjectPtr<class USkeletalMeshComponent> Boots; // the player's own legs, seen in a slide
 struct FGuise {int32 Shown=-1,Shots=-1;float Ask=0,Hip=0,Low=0,Drop=0,Load=0,Kick=0,Fired=9,Life=0;bool Back=false,Turning=false,Set=false,Moved=false,Flew=false;
  FVector V=FVector::ZeroVector,At=FVector::ZeroVector;FVector2D Lean=FVector2D::ZeroVector;float Pace=0,Go=0,Look=0,Dip=0,Fall=0,Skid=0,Grade=0,Upper=0;};FGuise Guise;
 void Embody(float D);void SurvivorStudy(float Time);
 float SmoothReload=0,Step=0,Zoom=0,Kick=0,Cool=0,LocalDelay=0,DamageTime=0,SwayX=0,SwayY=0;
 int32 LastHealth=100;
 bool bRangeSpawned=false,bObserved=false;
 TArray<int32> Rounds={0,0,12,6,40,30,0,0,0};
};
UCLASS()
class ALitHUD: public AHUD {
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
 int32 LastCash=-1,Gain=0,LastWave=0,LastPhase=0;float GainUntil=0,BannerUntil=0;FString Banner,BannerNote;
};











