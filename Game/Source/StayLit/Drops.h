#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Drops.generated.h"
// A pickup left by a kill. The server decides who gets it; every machine draws it. Written up in Upgrades.inl.
namespace Night { enum EDrop:int32 {MaxAmmo,DoubleDamage,DoubleCash,Nuke,DropCount}; }
UCLASS(Transient,NotBlueprintable)
class ADrop : public AActor {
 GENERATED_BODY()
public:
 ADrop();
 virtual void BeginPlay() override;
 virtual void Tick(float D) override;
 virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
 UPROPERTY(ReplicatedUsing=Dress) int32 Kind=-1;
 UFUNCTION() void Dress();
 UPROPERTY() TObjectPtr<USceneComponent> Core;
 UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> Parts;
 UPROPERTY() TObjectPtr<class UPointLightComponent> Lamp;
 float Age=0;static constexpr float Stay=25; // seconds before it is gone; it blinks at the end
};
