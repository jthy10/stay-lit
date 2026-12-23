#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/HUD.h"
#include "Ward.generated.h"

namespace Night { struct FTownNav; }
USTRUCT()
struct FPart {
 GENERATED_BODY()
 UPROPERTY() FVector Point=FVector::ZeroVector;
 UPROPERTY() int32 Kind=0; int32 Wear=0;
};
UCLASS()
class ALitMode : public AGameModeBase {
 GENERATED_BODY()
public:
 ALitMode();
 virtual void PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& UniqueId,FString& Error) override;
 virtual void RestartPlayer(AController* Player) override;
};
UCLASS()
class AField : public AGameStateBase {
 GENERATED_BODY()
public:
 AField();
 virtual void BeginPlay() override;
 virtual void Tick(float Dt) override;
 virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
 UPROPERTY(ReplicatedUsing=OnDistrict) int32 District=-1;
 UPROPERTY(Replicated) int32 Wave=0;
 UPROPERTY(Replicated) int32 HordeRemaining=0;
 UPROPERTY(Replicated) float Clock=45.f;
 UPROPERTY(Replicated) int32 Phase=0;
 UPROPERTY(Replicated) int32 HP=100;
 UPROPERTY(Replicated) int32 Grid=250;
 UPROPERTY(Replicated) int32 Kills=0;
 UPROPERTY(Replicated) int32 Scrap=8;
 UPROPERTY(Replicated) int32 Boards=16;
 UPROPERTY(Replicated) int32 Torches=6;
 UPROPERTY(Replicated) float Pulse=0;
 UPROPERTY(Replicated) bool Powered=false;
 UPROPERTY(ReplicatedUsing=BuildParts) TArray<FPart> Parts;
 UFUNCTION() void OnDistrict();
 UFUNCTION() void BuildParts();
 UFUNCTION(NetMulticast,Unreliable) void Impact(FVector_NetQuantize Origin,FVector_NetQuantize End,int32 Weapon);
 void BeginNight(int32 Which);
 void Next();
 void Network();
 UPROPERTY(Replicated) bool Marathon=false;
 UPROPERTY(Replicated) bool FriendlyFire=false;
 UPROPERTY(Replicated) int32 Difficulty=1;
 int32 HordeTarget() const {return FMath::Min(120, (Difficulty==0?9:Difficulty==1?12:Difficulty==2?17:22)+Wave*(Difficulty==0?4:Difficulty==1?6:Difficulty==2?8:10));}
 UPROPERTY(Replicated) int32 Points=0;
 UPROPERTY(Replicated) int32 Combo=0;
 UPROPERTY(Replicated) float Bonus=0;
 float Chain=0;
 UPROPERTY() TObjectPtr<class UAudioComponent> Ambience;
 UPROPERTY() TObjectPtr<class UAudioComponent> BackgroundAmbience;
 int32 Constructed=-1,Seed=0;
 float Reinforce=0,Weather=0,RoundPoll=0,PulsePoll=0;
 TArray<TWeakObjectPtr<class UPrimitiveComponent>> GridHousing;int32 GridHousingDistrict=-99;
 UPROPERTY() TObjectPtr<class UAudioComponent> ScoreMusic;
 UPROPERTY() TObjectPtr<class UAudioComponent> MenuMusic;
 float ScoreTimer=0; int32 ScorePhase=-1;
 float FlashTime=0;
 UPROPERTY() TObjectPtr<class UPointLightComponent> Flash;
 TArray<FVector> Lights;
 TSharedPtr<Night::FTownNav> TownNav;
 TWeakObjectPtr<USceneComponent> Rainfall;
 float RoofPoll=0;
 TArray<TWeakObjectPtr<USceneComponent>> Extras;
};
UCLASS()
class AHollow : public AActor {
 GENERATED_BODY()
public:
 AHollow();
 void AnimateFace(float D);
 float FaceClock=0,GroanTimer=2,RunPhase=0; bool LastWind=false;
 TArray<FVector> RestFace;
 UPROPERTY(Replicated) int32 Variation=0;
 UPROPERTY(ReplicatedUsing=Make) int32 Kind=-1;
 float SpeedVariant() const {return .79f+.055f*(Variation%9);}
 FVector NavigationHeading=FVector::ZeroVector;
 float NavigationPoll=0;
 UPROPERTY(Replicated) int32 Health=62;
 UPROPERTY(Replicated) float Wind=0;
 UFUNCTION() void Make();
 UPROPERTY() TObjectPtr<class UCapsuleComponent> Hull;
 UPROPERTY() TArray<TObjectPtr<USceneComponent>> Joints;
 virtual void BeginPlay() override;
 virtual void Tick(float Dt) override;
 virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
 UPROPERTY(Replicated) FVector Impact=FVector::ZeroVector;
 float Bias=0,Angular=0,FallAngle=0,FloorAdjust=0,Travel=1;
 FVector Push=FVector::ZeroVector,Target=FVector::ZeroVector;
 float Cool=0,Stride=0,Vertical=0,Down=0,Flinch=0,Strike=0;
 int32 PrevHealth=-1;
 void Hit(int32 Damage,FVector Direction);
};
UCLASS()
class ARunner : public ACharacter {
 GENERATED_BODY()
public:
 ARunner();
 UPROPERTY() TObjectPtr<class UCameraComponent> Eye;
 UPROPERTY() TObjectPtr<class USpotLightComponent> Lamp;
 UPROPERTY() TObjectPtr<class UPointLightComponent> WeaponFill;
 bool BlackwoodPresentation=false;
 int32 GraphicsPreset=1;
 int32 PostEffects=0x3D;
 bool ShowFPS=true;
 float GraphicsMemoryPoll=0;
 bool GraphicsMemoryReduced=false;
 float FrameSeconds=1.f/60;
 int32 FootVariant=0;
 int32 AcousticRoom=-1;
 float AcousticPoll=0;
 UPROPERTY() TObjectPtr<class UReverbEffect> RoomReverb;
 void ApplyPresentation();
 // Chest-camera rig: the weapon leads, and the camera follows with weight.
 bool FullMotion=true;
 float LensWarp=0,LeadYaw=0,LeadPitch=0,Gait=0,StrideAmount=0,Lean=0,Surge=0,LastForward=0;
 float EyeHeight=162,Dip=0,DipSpeed=0,FallSpeed=0,Trauma=0,Punch=0,PunchTarget=0,Blocked=0,LightPoll=0;
 int32 LastFootfall=0;uint8 GaitMode=0;bool Grounded=true;
 UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> LensMaterial;
 UFUNCTION(Server,Reliable) void SetGait(uint8 Mode);
 void ApplyGait(uint8 Mode);
 void ShadowLights();
 FVector2D LensPoint(FVector2D Screen,FVector2D Size) const;
 UPROPERTY() TObjectPtr<USceneComponent> View;
 UPROPERTY() TObjectPtr<USceneComponent> Body;
 UPROPERTY(Replicated) int32 Owned=47;
 UPROPERTY(Replicated) int32 Tool=2;
 UPROPERTY(Replicated) int32 Clip=12;
 UPROPERTY(Replicated) float ReloadTime=0;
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
 int RemoteTool=-1,RainLevel=15,MusicLevel=55; float FootClock=0;
 bool Endless=false,Helping=false,LastAssist=false,GuideChecked=false;
 float Immunity=0,Recovery=0;
 FString PatchPath;
 FProcHandle Patch;
 void BuildWeapon();
 void StartRoom(bool Public);
 void StopRoom();
 void ReadRoom();
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 FProcHandle Relay;
 FString Dir,Status,Invite;
 bool Joining=false,Travelled=false,Host=false;
 int32 Menu=0,Shown=-1,Choice=0,Hover=0,Sensitivity=325,AimPercent=75;
 bool MouseReady=false,WaitRelease=false,OptionsReady=false,Invert=false;
 UPROPERTY() TArray<TObjectPtr<USceneComponent>> Bones;
 float Pace=0;
 float SmoothReload=0,Step=0,Zoom=0,Kick=0,Cool=0,LocalDelay=0,DamageTime=0,SwayX=0,SwayY=0;
 int32 LastHealth=100;
 bool bRangeSpawned=false,bObserved=false;
 TArray<int32> Rounds={0,0,12,6,8,30};
};
UCLASS()
class ALitHUD: public AHUD {
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
 int32 LastGrid=-1;float AlarmUntil=-1;
 class UTexture2D* GetMapPreview(int32 ChoiceIndex);
 UPROPERTY() TArray<TObjectPtr<class UTexture2D>> MapPreviews;
 bool PreviewAttempted[4]={false,false,false,false};
};











