// Switch and test pieces of the shared surface layer (Pipeline/Surface/surfaces.py). Nothing here acts without -LitTest.
// As start words or console steps:  -Truth=1 / surface.Truth 1      the builders' colours read as the screen colours they are
//   -Calm=1 / surface.Calm 1          painted steel: relief of flaking paint only where it flakes
//   surface.Lamp X Y Z [candela] [radius]                           one plain white lamp with shadows, to see from which side relief is lit
//   surface.Stand Props/P_lockers X Y Z Yaw [R G B]                 one model of the game on that spot, in its own paint; without words the spot is cleared
//   surface.Card X Y Z Yaw                                          a grey card: left half by vertex colour 128, right half .502 above and .216 below
#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/PointLight.h"
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
namespace SurfaceTest{
static bool On(){static const bool Is=FParse::Param(FCommandLine::Get(),TEXT("LitTest"));return Is;}
static void Set(UWorld* W,const TCHAR* Name,float V){
 if(!On()||!W)return;auto Look=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Night/Surface/Look.Look"),nullptr,LOAD_NoWarn);
 if(auto Now=Look?W->GetParameterCollectionInstance(Look):nullptr)Now->SetScalarParameterValue(Name,V);UE_LOG(LogTemp,Display,TEXT("SURFACE %s %.2f %s"),Name,V,Look?TEXT("set"):TEXT("has no collection yet"));
}
static double Num(const TArray<FString>& A,int32 i,double Else=0){return A.IsValidIndex(i)?FCString::Atod(*A[i]):Else;}
static FVector Place(const TArray<FString>& A){return FVector(Num(A,0),Num(A,1),Num(A,2));}
static FAutoConsoleCommandWithWorldAndArgs TruthStep(TEXT("surface.Truth"),TEXT("0 or 1"),FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A,UWorld* W){Set(W,TEXT("Truth"),float(Num(A,0,1)));}));
static FAutoConsoleCommandWithWorldAndArgs CalmStep(TEXT("surface.Calm"),TEXT("0 or 1"),FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A,UWorld* W){Set(W,TEXT("Spare"),float(Num(A,0,1)));}));
static FAutoConsoleCommandWithWorldAndArgs LampStep(TEXT("surface.Lamp"),TEXT("X Y Z candela radius"),FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A,UWorld* W){
 if(!On()||!W)return;static TWeakObjectPtr<APointLight> Lamp;if(Lamp.IsValid())Lamp->Destroy();if(A.Num()<3)return;
 auto L=W->SpawnActor<APointLight>(Place(A),FRotator::ZeroRotator);if(!L)return;Lamp=L;auto C=L->PointLightComponent.Get();C->SetMobility(EComponentMobility::Movable);C->SetIntensityUnits(ELightUnits::Candelas);C->SetIntensity(float(Num(A,3,60)));C->SetAttenuationRadius(float(Num(A,4,600)));C->SetSourceRadius(1);C->SetVolumetricScatteringIntensity(0);C->SetCastShadows(true);
}));
static FAutoConsoleCommandWithWorldAndArgs CardStep(TEXT("surface.Card"),TEXT("X Y Z yaw"),FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A,UWorld* W){
 if(!On()||!W||A.Num()<3)return;auto Look=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Surface/M_Card.M_Card"),nullptr,LOAD_NoWarn);if(!Look){UE_LOG(LogTemp,Warning,TEXT("SURFACE no M_Card"));return;}
 auto H=W->SpawnActor<AActor>();if(!H)return;auto M=NewObject<UProceduralMeshComponent>(H);H->SetRootComponent(M);M->RegisterComponent();const FVector N(-1,0,0);const FColor G(128,128,128);
 M->CreateMeshSection(0,{FVector(0,-20,-20),FVector(0,20,-20),FVector(0,-20,20),FVector(0,20,20)},{0,1,2,2,1,3},{N,N,N,N},{FVector2D(0,1),FVector2D(1,1),FVector2D(0,0),FVector2D(1,0)},{G,G,G,G},TArray<FProcMeshTangent>(),false);
 M->SetMaterial(0,Look);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);H->SetActorLocationAndRotation(Place(A),FRotator(0,Num(A,3),0));
}));
static FAutoConsoleCommandWithWorldAndArgs StandStep(TEXT("surface.Stand"),TEXT("model X Y Z yaw r g b"),FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A,UWorld* W){
 if(!On()||!W)return;static TWeakObjectPtr<AActor> Old;if(Old.IsValid())Old->Destroy();if(A.Num()<5)return;
 FString Name=A[0];int32 Cut;const FString Leaf=Name.FindLastChar(TCHAR('/'),Cut)?Name.Mid(Cut+1):Name;auto Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Night/%s.%s"),*Name,*Leaf),nullptr,LOAD_NoWarn);if(!Mesh){UE_LOG(LogTemp,Warning,TEXT("SURFACE no model %s"),*Name);return;}
 auto H=W->SpawnActor<AActor>();if(!H)return;Old=H;auto C=NewObject<UInstancedStaticMeshComponent>(H);C->SetMobility(EComponentMobility::Movable);H->SetRootComponent(C);C->SetStaticMesh(Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->NumCustomDataFloats=3;C->RegisterComponent();
 H->SetActorLocationAndRotation(FVector(Num(A,1),Num(A,2),Num(A,3)),FRotator(0,Num(A,4),0));const FLinearColor T(FColor(uint8(Num(A,5,150)),uint8(Num(A,6,146)),uint8(Num(A,7,136))));const float Data[3]={T.R,T.G,T.B};C->SetCustomData(C->AddInstance(FTransform::Identity),MakeArrayView(Data,3),true);
 UE_LOG(LogTemp,Display,TEXT("SURFACE stands %s"),*Name);
}));
struct FStart{FStart(){FWorldDelegates::OnWorldInitializedActors.AddLambda([](const FActorsInitializedParams& P){float V=0;if(!On()||!P.World||!P.World->IsGameWorld())return;if(FParse::Value(FCommandLine::Get(),TEXT("-Truth="),V))Set(P.World,TEXT("Truth"),V);if(FParse::Value(FCommandLine::Get(),TEXT("-Calm="),V))Set(P.World,TEXT("Spare"),V);});}};
static FStart Start;
}
