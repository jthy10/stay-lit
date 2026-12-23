#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/BoxComponent.h"
namespace Night {
// Walkability of a finished district. Distances are measured from a goal outwards, so
// any number of infected chasing the same survivor share one search.
struct FTownNav {
 static constexpr int N=320;
 static constexpr double Size=75;
 static constexpr uint16 Far=MAX_uint16;
 struct FRoute{TArray<uint16> Cost;int32 Goal=-1;double Time=-100;};
 TArray<uint8> Shut;
 TMap<TWeakObjectPtr<const AActor>,FRoute> Routes;
 static int Axis(double V){return FMath::Clamp(int(FMath::FloorToInt((V+12000)/Size)),0,N-1);}
 static int Cell(const FVector& P){return Axis(P.Y)*N+Axis(P.X);}
 static FVector2D Centre(int C){return FVector2D((C%N+.5)*Size-12000,(C/N+.5)*Size-12000);}
 // Raised districts have open drops, so there a cell also needs a floor under it.
 void Build(AActor* Owner,bool NeedFloor=false){
  Shut.Init(NeedFloor?1:0,N*N);
  TArray<UBoxComponent*> Boxes;Owner->GetComponents(Boxes);
  if(NeedFloor)for(auto B:Boxes){
   const FVector P=B->GetComponentLocation(),H=B->GetUnscaledBoxExtent();
   if(B->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block||FMath::Min(H.X,H.Y)<60||P.Z+H.Z<-60||P.Z+H.Z>34)continue;
   const FVector X=B->GetForwardVector(),Y=B->GetRightVector();
   const double Rx=FMath::Abs(X.X)*H.X+FMath::Abs(Y.X)*H.Y,Ry=FMath::Abs(X.Y)*H.X+FMath::Abs(Y.Y)*H.Y;
   for(int j=Axis(P.Y-Ry);j<=Axis(P.Y+Ry);j++)for(int i=Axis(P.X-Rx);i<=Axis(P.X+Rx);i++){
    const FVector2D C=Centre(j*N+i);const FVector D(C.X-P.X,C.Y-P.Y,0);
    if(FMath::Abs(D|X)<=H.X&&FMath::Abs(D|Y)<=H.Y)Shut[j*N+i]=0;
   }
  }
  for(auto B:Boxes){
   if(B->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block)continue;
   const FVector P=B->GetComponentLocation(),H=B->GetUnscaledBoxExtent()+FVector(38,38,0);
   if(P.Z+H.Z<34||P.Z-H.Z>165)continue; // floors, kerbs and anything overhead
   const FVector X=B->GetForwardVector(),Y=B->GetRightVector();
   const double Rx=FMath::Abs(X.X)*H.X+FMath::Abs(Y.X)*H.Y,Ry=FMath::Abs(X.Y)*H.X+FMath::Abs(Y.Y)*H.Y;
   for(int j=Axis(P.Y-Ry);j<=Axis(P.Y+Ry);j++)for(int i=Axis(P.X-Rx);i<=Axis(P.X+Rx);i++){
    const FVector2D C=Centre(j*N+i);const FVector D(C.X-P.X,C.Y-P.Y,0);
    if(FMath::Abs(D|X)<H.X&&FMath::Abs(D|Y)<H.Y)Shut[j*N+i]=1;
   }
  }
 }
 int Open(int C) const{
  if(!Shut[C])return C;
  for(int Ring=1;Ring<4;Ring++)for(int j=-Ring;j<=Ring;j++)for(int i=-Ring;i<=Ring;i++){
   const int X=C%N+i,Y=C/N+j;if(FMath::Max(FMath::Abs(i),FMath::Abs(j))==Ring&&X>=0&&Y>=0&&X<N&&Y<N&&!Shut[Y*N+X])return Y*N+X;}
  return -1;
 }
 void Search(int Goal,TArray<uint16>& Cost) const{
  Cost.Init(Far,N*N);if(Goal<0)return;
  TArray<int32> Bucket[16];Bucket[0].Add(Goal);Cost[Goal]=0;int Waiting=1;
  for(int D=0;Waiting>0&&D<60000;D++){
   auto Now=MoveTemp(Bucket[D&15]);Bucket[D&15].Reset();Waiting-=Now.Num();
   for(int C:Now){
    if(Cost[C]!=D)continue;const int X=C%N,Y=C/N;
    for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
     if(!i&&!j)continue;const int A=X+i,B=Y+j;if(A<0||B<0||A>=N||B>=N)continue;const int Q=B*N+A;
     if(Shut[Q]||(i&&j&&(Shut[Y*N+A]||Shut[B*N+X])))continue;
     const int K=D+(i&&j?7:5);if(K<Cost[Q]){Cost[Q]=K;Bucket[K&15].Add(Q);Waiting++;}
    }
   }
  }
 }
 const TArray<uint16>& Route(const AActor* Goal,const FVector& Point,double Time){
  FRoute& Q=Routes.FindOrAdd(Goal);const int C=Open(Cell(Point));
  if(Q.Cost.IsEmpty()||(C>=0&&C!=Q.Goal&&Time-Q.Time>.3)){Q.Goal=C;Q.Time=Time;Search(C,Q.Cost);}
  return Q.Cost;
 }
 bool Sight(FVector2D A,FVector2D B) const{
  const int Steps=FMath::CeilToInt(FVector2D::Distance(A,B)/36);
  for(int i=1;i<=Steps;i++){const FVector2D P=FMath::Lerp(A,B,double(i)/Steps);if(Shut[Cell(FVector(P,0))])return false;}
  return true;
 }
 // Next point to walk towards; false when no route is known.
 bool Next(const TArray<uint16>& Cost,const FVector& From,FVector& Out) const{
  int C=Open(Cell(From));if(C<0||Cost[C]==Far)return false;
  const FVector2D Start(From.X,From.Y);FVector2D Best=Centre(C);
  for(int Step=0;Step<11;Step++){
   int Pick=C;const int X=C%N,Y=C/N;
   for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){const int A=X+i,B=Y+j;if(A<0||B<0||A>=N||B>=N)continue;const int Q=B*N+A;if(Cost[Q]<Cost[Pick]&&!(i&&j&&(Shut[Y*N+A]||Shut[B*N+X])))Pick=Q;}
   if(Pick==C)break;C=Pick;
   if(Step>0&&!Sight(Start,Centre(C)))break;
   Best=Centre(C);
  }
  Out=FVector(Best,From.Z);return true;
 }
};
}
