#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MenuStage.generated.h"
class ARunner;class AField;class AHollow;class UCameraComponent;class USkeletalMeshComponent;class UPointLightComponent;class USpotLightComponent;
// The live scene behind the title screens: a corner of the chosen district, a burning barrel,
// survivors, and infected a long way off.
UCLASS()
class AMenuStage : public AActor {
 GENERATED_BODY()
public:
 enum EShot:uint8 {Camp,Squad,Bench,Clear,Mirror,Pair}; // Mirror: you, head to toe. Pair: Fields and Tompkins
 struct FMate {bool In=false,Ready=false;int32 Look=-1;}; // Look: -1 when nobody has told us
 AMenuStage();
 virtual void Tick(float D) override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 void Build(ARunner* Owner,int32 Map);
 void Show(EShot To);
 void Muster(const TArray<FMate>& Who);
 void Exhibit(int32 Which);         // loadout piece, as ULitUI::Item
 void Spin(FVector2D By);
 FVector Crown(int32 i) const;      // just above a survivor's head, or above an open place
 int32 District=-1,Item=-1,Own=-1;EShot Shot=Camp;
private:
 static constexpr int32 Mates=8; // the squad; after them come Fields and Tompkins
 struct FSurvivor {TWeakObjectPtr<USkeletalMeshComponent> Mesh;TWeakObjectPtr<USceneComponent> Gun;FTransform Hold;float Seed=0,In=0,Gaze=0;int32 Look=-1,Weapon=5;bool Want=false,Ready=false,Held=false;FVector At;float Yaw=0;};
 struct FLurker {TWeakObjectPtr<AHollow> Body;FVector At,Way;float Frame=0,Speed=0;};
 void Recruit(int32 i,int32 Look,int32 Weapon);
 void Dress(int32 i,int32 Look);
 void Carry(FSurvivor& S,int32 Look);
 void Place(int32 i,const FVector& At,float Yaw);
 void Pose(FSurvivor& S,float D);
 void Frame(float D);
 FVector Out(double Along,double Right,double Up=0) const;
 UPROPERTY() TObjectPtr<UCameraComponent> Eye;
 UPROPERTY() TObjectPtr<AField> Set;
 UPROPERTY() TObjectPtr<USceneComponent> Piece;
 UPROPERTY() TObjectPtr<USceneComponent> Fire;
 UPROPERTY() TObjectPtr<UPointLightComponent> Glow;
 UPROPERTY() TObjectPtr<USpotLightComponent> Rim;
 UPROPERTY() TObjectPtr<USpotLightComponent> Face;
 UPROPERTY() TObjectPtr<USpotLightComponent> Lights[3];
 TWeakObjectPtr<ARunner> Mine;
 TArray<FSurvivor> Crew;TArray<FLurker> Far;
 FVector Mark=FVector::ZeroVector;float Heading=0,Clock=0;FVector2D Angle=FVector2D(-28,6),Push=FVector2D::ZeroVector;
 FVector CamAt=FVector::ZeroVector;FRotator CamTurn=FRotator::ZeroRotator;
};
