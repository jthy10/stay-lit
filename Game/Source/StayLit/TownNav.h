#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/BoxComponent.h"
namespace Night {
// A scripted move the walking rules cannot make: a ladder, or a climb through a broken window.
struct FHop {FVector A,B;double Apex=0;bool Both=false;};
// Walkability of a finished district on every level. Each grid cell holds one node per floor,
// so basements, stairways, upper storeys and roofs share one search. Distances are measured
// from a goal outwards, so any number of infected chasing one survivor share the result.
struct FTownNav {
 static constexpr int N=480;
 static constexpr double Size=50,Half=12000;
 static constexpr double Unit=Size/5;        // centimetres walked per step of cost
 static constexpr uint16 Far=MAX_uint16;
 static constexpr double StepUp=50,Head=172,Deepest=1000;
 enum EMove:uint8 {Walk,Drop,Climb};
 struct FNode {int32 Cell;float Z;bool Slope;int32 Next[8];};
 struct FLink {int32 From,To;uint16 Cost;uint8 Move;float Apex;};
 struct FRoute {TArray<uint16> Cost;int32 Goal=-1;double Time=-100;};
 TArray<FNode> Nodes;
 TArray<int32> First;                        // first node of each cell; First[c+1] ends it
 TArray<FLink> Links;
 TArray<int32> Into,IntoFirst,OutOf,OutFirst; // links by destination and by origin
 TMap<TWeakObjectPtr<const AActor>,FRoute> Routes;
 static int Axis(double V){return FMath::Clamp(int(FMath::FloorToInt((V+Half)/Size)),0,N-1);}
 static int Cell(const FVector& P){return Axis(P.Y)*N+Axis(P.X);}
 static FVector2D Centre(int C){return FVector2D((C%N+.5)*Size-Half,(C/N+.5)*Size-Half);}
 FVector Point(int Node) const{return FVector(Centre(Nodes[Node].Cell),Nodes[Node].Z);}
 // Offsets in the order used by FNode::Next; opposite directions sum to 7.
 static FIntPoint Way(int D){static const FIntPoint W[8]={{-1,-1},{0,-1},{1,-1},{-1,0},{1,0},{-1,1},{0,1},{1,1}};return W[D];}

 struct FSpan {int32 Cell;float Z0,Z1;bool Floor,Slope;};
 void Build(AActor* Owner,const TArray<FHop>& Hops){
  TArray<UBoxComponent*> Boxes;Owner->GetComponents(Boxes);
  TArray<FSpan> Raw;Raw.Reserve(1<<20);
  static const FName FloorTag(TEXT("Floor"));
  for(auto B:Boxes){
   if(B->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block||B->ComponentHasTag(TEXT("Low"))||B->ComponentHasTag(TEXT("Gate")))continue;
   const bool Floor=B->ComponentHasTag(FloorTag);
   const FTransform T=B->GetComponentTransform();const FVector P=T.GetLocation(),H=B->GetUnscaledBoxExtent();
   const FVector X=T.GetUnitAxis(EAxis::X),Y=T.GetUnitAxis(EAxis::Y),Up=T.GetUnitAxis(EAxis::Z);
   const FVector2D Fx=FVector2D(X).GetSafeNormal(),Fy=FVector2D(Y).GetSafeNormal();
   const double Hx=H.X*FVector2D(X).Size(),Hy=H.Y*FVector2D(Y).Size(),Pad=36;
   const double Rx=FMath::Abs(Fx.X)*(Hx+Pad)+FMath::Abs(Fy.X)*(Hy+Pad),Ry=FMath::Abs(Fx.Y)*(Hx+Pad)+FMath::Abs(Fy.Y)*(Hy+Pad);
   for(int j=Axis(P.Y-Ry);j<=Axis(P.Y+Ry);j++)for(int i=Axis(P.X-Rx);i<=Axis(P.X+Rx);i++){
    const FVector2D D=Centre(j*N+i)-FVector2D(P);const double U=D|Fx,V=D|Fy;
    if(FMath::Abs(U)>=Hx+Pad||FMath::Abs(V)>=Hy+Pad)continue;
    double Top=P.Z+H.Z,Low=P.Z-H.Z;
    if(Up.Z<.999){ // a ramp: read the height of its upper face here
     const FVector2D Q=Fx*FMath::Clamp(U,-Hx,Hx)+Fy*FMath::Clamp(V,-Hy,Hy);
     Top=P.Z+(H.Z-(Q.X*Up.X+Q.Y*Up.Y))/Up.Z;Low=Top-2*H.Z/Up.Z;
    }
    Raw.Add({j*N+i,float(Low),float(Top),Floor&&FMath::Abs(U)<=Hx+.01&&FMath::Abs(V)<=Hy+.01,Up.Z<.999});
   }
  }
  // Counting sort by cell keeps this linear.
  TArray<int32> At;At.SetNumZeroed(N*N+1);for(const auto& S:Raw)At[S.Cell+1]++;for(int i=0;i<N*N;i++)At[i+1]+=At[i];
  TArray<FSpan> Span;Span.SetNumUninitialized(Raw.Num());{TArray<int32> Put=At;for(const auto& S:Raw)Span[Put[S.Cell]++]=S;}Raw.Empty();
  auto Clear=[&](int C,double Low,double High){for(int k=At[C];k<At[C+1];k++)if(Span[k].Z1>Low&&Span[k].Z0<High)return false;return true;};
  Nodes.Reset();First.SetNumUninitialized(N*N+1);
  for(int C=0;C<N*N;C++){
   First[C]=Nodes.Num();TArray<float,TInlineAllocator<12>> Tops;
   for(int k=At[C];k<At[C+1];k++)if(Span[k].Floor)Tops.Add(Span[k].Z1);
   Tops.Sort();const auto Sloped=[&](float Z){for(int k=At[C];k<At[C+1];k++)if(Span[k].Floor&&Span[k].Slope&&Span[k].Z1==Z)return true;return false;};float Last=-1e9f;
   for(int k=0;k<Tops.Num();k++){
    if(k+1<Tops.Num()&&Tops[k+1]-Tops[k]<StepUp)continue; // a kerb or first tread over the same floor
    if(Tops[k]-Last<1||!Clear(C,Tops[k]+StepUp,Tops[k]+Head))continue;
    FNode& Q=Nodes.AddDefaulted_GetRef();Q.Cell=C;Q.Z=Last=Tops[k];Q.Slope=Sloped(Tops[k]);for(int32& L:Q.Next)L=-1;
   }
  }
  First[N*N]=Nodes.Num();Links.Reset();
  auto Level=[&](int C,double Z,double Slack){for(int k=First[C];k<First[C+1];k++)if(FMath::Abs(Nodes[k].Z-Z)<=Slack)return k;return -1;};
  for(int I=0;I<Nodes.Num();I++){
   const int X=Nodes[I].Cell%N,Y=Nodes[I].Cell/N;const double Z=Nodes[I].Z;
   for(int D:{1,3,4,6}){const auto W=Way(D);const int A=X+W.X,B=Y+W.Y;if(A>=0&&B>=0&&A<N&&B<N){const int C=B*N+A;Nodes[I].Next[D]=Level(C,Z,StepUp);if(Nodes[I].Next[D]<0){const int Q=Level(C,Z,72);if(Q>=0&&(Nodes[I].Slope||Nodes[Q].Slope))Nodes[I].Next[D]=Q;}}}
  }
  for(int I=0;I<Nodes.Num();I++){
   const int X=Nodes[I].Cell%N,Y=Nodes[I].Cell/N;const double Z=Nodes[I].Z;
   for(int D:{0,2,5,7}){
    const auto W=Way(D);const int A=Nodes[I].Next[W.X<0?3:4],B=Nodes[I].Next[W.Y<0?1:6];if(A<0||B<0)continue;
    const int Q=Nodes[A].Next[W.Y<0?1:6];if(Q>=0&&Q==Nodes[B].Next[W.X<0?3:4]&&FMath::Abs(Nodes[Q].Z-Z)<78)Nodes[I].Next[D]=Q;
   }
   // Open edges: look a little way out for the first clear landing below.
   for(int D:{1,3,4,6}){
    if(Nodes[I].Next[D]>=0)continue;const auto W=Way(D);
    for(int k=1;k<=3;k++){
     const int A=X+W.X*k,B=Y+W.Y*k;if(A<0||B<0||A>=N||B>=N)break;const int C=B*N+A;
     if(Level(C,Z,StepUp)>=0||!Clear(C,Z+StepUp,Z+Head))break;
     int Land=-1;for(int q=First[C];q<First[C+1];q++)if(Nodes[q].Z<Z-StepUp&&Nodes[q].Z>Z-Deepest)Land=q;
     if(Land<0||!Clear(C,Nodes[Land].Z+StepUp,Z+Head))continue;
     Links.Add({I,Land,uint16(5*k+8+(Z-Nodes[Land].Z)/40),Drop,0});break;
    }
   }
  }
  for(const auto& H:Hops){
   const int A=Find(H.A,3,70),B=Find(H.B,3,70);if(A<0||B<0||A==B){UE_LOG(LogTemp,Warning,TEXT("NAV loose climb %s to %s (%d %d)"),*H.A.ToCompactString(),*H.B.ToCompactString(),A,B);continue;}
   const double Rise=FMath::Max(H.Apex,double(FMath::Max(Nodes[A].Z,Nodes[B].Z)));
   const auto Price=[&](double From){return uint16(22+FMath::Max(0.,Rise-From)/7);};
   Links.Add({A,B,Price(Nodes[A].Z),Climb,float(Rise)});if(H.Both)Links.Add({B,A,Price(Nodes[B].Z),Climb,float(Rise)});
  }
  auto Group=[&](TArray<int32>& Order,TArray<int32>& Start,bool To){
   Start.Init(0,Nodes.Num()+1);for(const auto& L:Links)Start[(To?L.To:L.From)+1]++;for(int i=0;i<Nodes.Num();i++)Start[i+1]+=Start[i];
   Order.SetNumUninitialized(Links.Num());TArray<int32> Put=Start;for(int i=0;i<Links.Num();i++)Order[Put[To?Links[i].To:Links[i].From]++]=i;
  };
  Group(Into,IntoFirst,true);Group(OutOf,OutFirst,false);Routes.Reset();
 }
 // The floor someone is standing on, or the closest one a few cells away.
 int Find(const FVector& Feet,int Reach=3,double Slack=1e9) const{
  if(First.IsEmpty())return -1;
  const int C=Cell(Feet),X=C%N,Y=C/N;int Best=-1;double Worst=1e18;
  for(int Ring=0;Ring<=Reach;Ring++){
   for(int j=-Ring;j<=Ring;j++)for(int i=-Ring;i<=Ring;i++){
    if(FMath::Max(FMath::Abs(i),FMath::Abs(j))!=Ring||X+i<0||Y+j<0||X+i>=N||Y+j>=N)continue;
    const int Q=(Y+j)*N+X+i;
    for(int k=First[Q];k<First[Q+1];k++){
     const double Up=Nodes[k].Z-Feet.Z;if(FMath::Abs(Up)>Slack)continue;
     const double Off=(Up>65?Up*4:FMath::Abs(Up))+FVector2D::Distance(Centre(Q),FVector2D(Feet));if(Off<Worst){Worst=Off;Best=k;}
    }
   }
   if(Best>=0&&Worst<Size*Ring+40)break;
  }
  return Best;
 }
 void Search(int Goal,TArray<uint16>& Cost,int Limit=60000) const{
  Cost.Init(Far,Nodes.Num());if(Goal<0)return;
  static constexpr int Slots=256;TArray<int32> Bucket[Slots];Bucket[0].Add(Goal);Cost[Goal]=0;int Waiting=1;
  for(int D=0;Waiting>0&&D<Limit;D++){
   auto& Slot=Bucket[D%Slots];
   for(int k=0;k<Slot.Num();k++){
    const int I=Slot[k];Waiting--;if(Cost[I]!=D)continue;
    auto Offer=[&](int Q,int K){if(K<Cost[Q]){Cost[Q]=uint16(K);Bucket[K%Slots].Add(Q);Waiting++;}};
    for(int W=0;W<8;W++)if(Nodes[I].Next[W]>=0)Offer(Nodes[I].Next[W],D+(W==1||W==3||W==4||W==6?5:7));
    for(int L=IntoFirst[I];L<IntoFirst[I+1];L++)Offer(Links[Into[L]].From,D+FMath::Min<int>(Links[Into[L]].Cost,Slots-1));
   }
   Slot.Reset();
  }
 }
 const TArray<uint16>& Route(const AActor* Goal,const FVector& Feet,double Time){
  FRoute& Q=Routes.FindOrAdd(Goal);const int I=Find(Feet,5);
  if(Q.Cost.Num()!=Nodes.Num()||(I>=0&&I!=Q.Goal&&Time-Q.Time>.35)){Q.Goal=I;Q.Time=Time;Search(I,Q.Cost);}
  return Q.Cost;
 }
 // Whether a straight walk along one connected floor joins two points.
 bool Sight(const FVector& From,const FVector& To) const{
  int I=Find(From,1);if(I<0)return false;
  const FVector2D A(From),B(To);const int Steps=FMath::CeilToInt(FVector2D::Distance(A,B)/20);
  for(int i=1;i<=Steps;i++){
   const int C=Cell(FVector(FMath::Lerp(A,B,double(i)/Steps),0));if(C==Nodes[I].Cell)continue;
   const int X=C%N-Nodes[I].Cell%N,Y=C/N-Nodes[I].Cell/N;if(FMath::Abs(X)>1||FMath::Abs(Y)>1)return false;
   const int K=(Y+1)*3+X+1;I=Nodes[I].Next[K>4?K-1:K];if(I<0)return false;
  }
  return FMath::Abs(Nodes[I].Z-To.Z)<78;
 }
 struct FStep {FVector To=FVector::ZeroVector;uint8 Move=Walk;double Apex=0;};
 // Next point to head for; false when no route is known.
 bool Next(const TArray<uint16>& Cost,const FVector& Feet,FStep& Out) const{
  int I=Find(Feet);if(I<0||!Cost.IsValidIndex(I)||Cost[I]==Far)return false;
  Out.Move=Walk;Out.To=Point(I);
  for(int Step=0;Step<16;Step++){
   int Pick=-1,Best=Cost[I];const FLink* Via=nullptr;
   for(int W=0;W<8;W++){const int Q=Nodes[I].Next[W];if(Q<0||Cost[Q]==Far)continue;const int K=Cost[Q]+(W==1||W==3||W==4||W==6?5:7);if(K<=Best&&Cost[Q]<Cost[I]&&(Pick<0||K<Best||Cost[Q]<Cost[Pick])){Best=K;Pick=Q;}}
   for(int L=OutFirst[I];L<OutFirst[I+1];L++){const FLink& Q=Links[OutOf[L]];if(Cost[Q.To]!=Far&&Cost[Q.To]+Q.Cost<=Cost[I]&&(Pick<0||Cost[Q.To]+Q.Cost<Best)){Best=Cost[Q.To]+Q.Cost;Pick=Q.To;Via=&Q;}}
   if(Pick<0)break;
   if(Via){if(Step==0){Out.To=Point(Pick);Out.Move=Via->Move;Out.Apex=Via->Apex;}else if(Step<3)Out.To=Point(I);break;}
   if(Step>0&&!Sight(Feet,Point(Pick)))break;
   I=Pick;Out.To=Point(I);
  }
  return true;
 }
};
}
