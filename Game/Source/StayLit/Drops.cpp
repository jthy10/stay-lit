#include "Drops.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "ProceduralMeshComponent.h"
namespace Night { bool Hosting(); }
ADrop::ADrop(){
 PrimaryActorTick.bCanEverTick=true;bReplicates=true;bAlwaysRelevant=true;SetNetUpdateFrequency(5);
 Core=CreateDefaultSubobject<USceneComponent>(TEXT("Core"));SetRootComponent(Core);
}
void ADrop::BeginPlay(){Super::BeginPlay();if(Kind>=0)Dress();}
void ADrop::Tick(float D){
 Super::Tick(D);Age+=D;if(HasAuthority()&&Age>=Stay){Destroy();return;}
 if(Parts.IsEmpty()||!Parts[0])return;
 // It bobs and turns, and blinks faster and faster before it is gone.
 const float Left=Stay-Age;const bool On=Left>5||FMath::Fmod(Left,Left>2?.5f:.25f)>(Left>2?.18f:.1f);
 Parts[0]->SetRelativeLocationAndRotation(FVector(0,0,72+FMath::Sin(Age*2.4f)*7),FRotator(0,Age*95,0));
 const float Grow=FMath::Clamp(Age*4,.05f,1.f);Parts[0]->SetRelativeScale3D(FVector(Grow));
 if(Parts[0]->IsVisible()!=On)Parts[0]->SetVisibility(On);
 if(Lamp)Lamp->SetIntensity(On?2600*Grow*(.85f+.15f*FMath::Sin(Age*5)):250);
}
// A symbol a hand high, built from glowing blocks so it needs no model: a magazine, a burst, a dollar bill, a trefoil.
void ADrop::Dress(){
 if(Kind<0||Parts.Num()||Night::Hosting())return;
 static const FColor Tones[]={FColor(70,255,95),FColor(255,52,26),FColor(255,200,40),FColor(200,245,255)};const FColor Tone=Tones[FMath::Clamp(Kind,0,int32(Night::DropCount)-1)];
 TArray<FVector> P,N;TArray<int32> I;TArray<FVector2D> U;TArray<FColor> C;
 // One block: middle, whole size, and a roll within the plane of the symbol.
 const auto Block=[&](const FVector& At,const FVector& Size,float Roll,const FColor& K){
  const FQuat Q(FVector::ForwardVector,FMath::DegreesToRadians(Roll));const FVector E=Size*.5;
  for(int32 Axis=0;Axis<3;Axis++)for(int32 s:{-1,1}){
   FVector Out=FVector::ZeroVector,A=Out,B=Out;Out[Axis]=s;A[(Axis+1)%3]=1;B[(Axis+2)%3]=s;const int32 Base=P.Num();
   for(int32 c=0;c<4;c++){const double a=c==1||c==2?1:-1,b=c>1?1:-1;P.Add(At+Q.RotateVector((Out+A*a+B*b)*E));N.Add(Q.RotateVector(Out));U.Add(FVector2D(.5,.5));C.Add(FColor(uint8(K.R*.05f),uint8(K.G*.05f),uint8(K.B*.05f)));} // the material multiplies this many times over
   for(int32 k:{0,2,1,0,3,2})I.Add(Base+k);
  }};
 const FColor Pale(uint8((Tone.R+510)/3),uint8((Tone.G+510)/3),uint8((Tone.B+510)/3));
 if(Kind==Night::MaxAmmo){for(int32 i=-1;i<2;i++){Block(FVector(0,i*13,-5),FVector(9,9,28),0,Tone);Block(FVector(0,i*13,13),FVector(6,6,7),0,Pale);Block(FVector(0,i*13,18),FVector(3,3,4),0,Pale);}}
 else if(Kind==Night::DoubleDamage){for(int32 i=0;i<4;i++)Block(FVector::ZeroVector,FVector(7-i*.4,46-(i%2)*14,6),i*45.f,Tone);Block(FVector::ZeroVector,FVector(12,13,13),45,Pale);}
 else if(Kind==Night::DoubleCash){for(double z:{-17.,0.,17.})Block(FVector(0,0,z),FVector(7,24,5.5),0,Tone);Block(FVector(0,-10,8.5),FVector(7,5.5,17),0,Tone);Block(FVector(0,10,-8.5),FVector(7,5.5,17),0,Tone);Block(FVector::ZeroVector,FVector(5,4.5,48),0,Pale);}
 else{for(int32 i=0;i<3;i++){const float R=i*120.f;const FQuat Q(FVector::ForwardVector,FMath::DegreesToRadians(R));Block(Q.RotateVector(FVector(0,0,15)),FVector(6,11,11),R,Tone);Block(Q.RotateVector(FVector(0,0,22)),FVector(6,21,9),R,Tone);}Block(FVector::ZeroVector,FVector(8,9,9),45,Pale);}
 auto M=NewObject<UProceduralMeshComponent>(this);M->SetupAttachment(Core);M->SetMobility(EComponentMobility::Movable);M->RegisterComponent();
 M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCastShadow(false);M->CreateMeshSection(0,P,I,N,U,C,TArray<FProcMeshTangent>(),false);
 M->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/M_Glow.M_Glow")));M->SetRelativeLocation(FVector(0,0,72));Parts.Add(M);
 Lamp=NewObject<UPointLightComponent>(this);Lamp->SetupAttachment(Core);Lamp->SetMobility(EComponentMobility::Movable);Lamp->SetRelativeLocation(FVector(0,0,95));Lamp->RegisterComponent();
 Lamp->SetCastShadows(false);Lamp->SetLightColor(FLinearColor::FromSRGBColor(Tone));Lamp->SetAttenuationRadius(520);Lamp->SetSourceRadius(10);Lamp->SetIntensity(0);
}
void ADrop::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const{Super::GetLifetimeReplicatedProps(OutLifetimeProps);DOREPLIFETIME(ADrop,Kind);}
