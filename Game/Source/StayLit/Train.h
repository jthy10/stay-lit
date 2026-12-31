#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Train.generated.h"

namespace Night {
 enum class ERun:uint8 {Away,Coming,Open,Closing,Leaving,Tunnel};
 struct FTrainLook;
}
// The night train of Transit, see Train.inl. The server decides which part of the journey it is on and when
// that began; every machine works out from the clock where the cars are.
UCLASS()
class ATrain : public AActor {
 GENERATED_BODY()
public:
 ATrain();
 virtual void BeginPlay() override;
 virtual void Tick(float D) override;
 virtual void EndPlay(const EEndPlayReason::Type Why) override;
 virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
 static constexpr int32 Cars=3;
 UPROPERTY(ReplicatedUsing=OnRun) uint8 Run=0;     // Night::ERun
 UPROPERTY(Replicated) double Since=0;             // server time this part began
 UPROPERTY(Replicated) uint8 From=6;               // the stop it stands at or has just left
 UPROPERTY(Replicated) uint8 To=4;                 // the next one
 UPROPERTY(Replicated) int8 Way=1;                 // 1 away from Harrow Street, -1 back towards it
 UPROPERTY(Replicated) int32 Trips=0;              // rides finished
 UPROPERTY(Replicated) int32 Aboard=0;             // survivors inside while the doors are open
 UPROPERTY(Replicated) float Wait=0;               // how long the doors stay open
 UFUNCTION() void OnRun();
 UPROPERTY() TObjectPtr<USceneComponent> Base;
 UPROPERTY() TArray<TObjectPtr<USceneComponent>> Car;   // moved as one
 UPROPERTY() TArray<TObjectPtr<USceneComponent>> Shell; // what is seen; sways a little inside Car
 UPROPERTY() TArray<TObjectPtr<class UBoxComponent>> Hard;
 UPROPERTY() TArray<TObjectPtr<class UBoxComponent>> Doors;
 UPROPERTY() TArray<TObjectPtr<UObject>> Kept; UPROPERTY() TArray<TObjectPtr<UObject>> Ahead;
 Night::ERun Part() const {return Night::ERun(Run);}
 double Clock() const;                             // smoothed server time
 float Age() const;                                // seconds into this part
 bool Inside(const FVector& P,float Spare=0) const;
 bool Moving() const {return Run>=uint8(Night::ERun::Closing)||Run==uint8(Night::ERun::Coming);}
 void Call(int32 AtStop,int32 Next,int8 Way_);     // server: it is on its way in
 void Go(Night::ERun Next_);                       // server
 double Late=0;bool Synced=false;int32 Shown=-1;TSharedPtr<Night::FTrainLook> Look;
 TSet<TWeakObjectPtr<class ARunner>> Riders;
 void Seat(class ARunner* R);                      // server: puts someone inside
 void Dress(class AField* S,float D,float A,float Speed,int32 Here);
 bool There_() const {return Run!=0;}
 bool Rest() const {return Wait>35;}                 // the doors opened to let people off
 bool Carrying() const {return Riders.Num()&&(Run>=3||Run==1);}
};
