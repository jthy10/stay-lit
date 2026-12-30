#include "Drops.h"
#include "Components/PointLightComponent.h"
#include "Net/UnrealNetwork.h"
ADrop::ADrop(){PrimaryActorTick.bCanEverTick=true;bReplicates=true;Core=CreateDefaultSubobject<USceneComponent>(TEXT("Core"));SetRootComponent(Core);}
void ADrop::BeginPlay(){Super::BeginPlay();if(Kind>=0)Dress();}
void ADrop::Tick(float D){Super::Tick(D);Age+=D;}
void ADrop::Dress(){}
void ADrop::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const{Super::GetLifetimeReplicatedProps(OutLifetimeProps);DOREPLIFETIME(ADrop,Kind);}
