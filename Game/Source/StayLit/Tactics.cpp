// See Tactics.h. Server only.
#include "Tactics.h"
#include "Ward.h"
#include "Infected.h"
#include "TownNav.h"
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "HAL/PlatformTime.h"
#include "Misc/CoreDelegates.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
namespace Night {
TAutoConsoleVariable<int32> OperatorRules(TEXT("lit.Operator"),0,TEXT("1: the Operator fights like a soldier, from cover. 0: his duel as in v0.32.2. From 8 on only in these towns, added up: 8 Skybreak, 16 Harrow Street, 32 Pinewood, 64 Rockledge, 256 hotel")),OperatorHands(TEXT("lit.OperatorHands"),0,TEXT("1: he may also throw somebody to the ground. Needs lit.Operator 1"));
const TCHAR* GoalName(uint8 Goal){static const TCHAR* N[]={TEXT("nothing"),TEXT("hold"),TEXT("press"),TEXT("flank"),TEXT("fall back"),TEXT("load"),TEXT("hunt"),TEXT("rush"),TEXT("sneak"),TEXT("strike")};return N[FMath::Min<int32>(Goal,Goals-1)];}
// A line for an eye or a bullet. Fences and railings are mostly air, as they are for everybody's shots.
static bool LineShut(const UWorld* W,const FVector& A,const FVector& B){
 FCollisionQueryParams Skip;FHitResult H;for(int32 i=0;i<6;i++){if(!W->LineTraceSingleByObjectType(H,A,B,FCollisionObjectQueryParams(ECC_WorldStatic),Skip))return false;if(!H.GetComponent()||!H.GetComponent()->ComponentHasTag(TEXT("Thin")))return true;Skip.AddIgnoredComponent(H.GetComponent());}return true;
}
static FVector SoleAt(const ARunner* R){return R->GetActorLocation()-FVector(0,0,R->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());}
// A door of the story that is still shut, though the ways are planned as if it were open.
static bool DoorShut(const AField* S,const FVector& A,const FVector& B){
 for(const auto& G:S->Gates)if(const auto C=G.Value.Get())if(FMath::LineBoxIntersection(C->Bounds.GetBox().ExpandBy(40),A+FVector(0,0,60),B+FVector(0,0,60),B-A))return true;return false;}
// How far he has to walk to a place, in centimetres, or -1 when he cannot get there. It is the way he would take next, so looking it up costs nothing extra.
static double WayTo(AHollow* Z,AField* S,const FVector& P){
 auto Nav=S->TownNav.Get();FVector F=Z->GetActorLocation()-FVector(0,0,Z->Hull->GetScaledCapsuleHalfHeight());if(!DoorShut(S,F,P)&&Nav->Sight(F,P))return FVector::Dist2D(F,P);
 Nav->Routes.FindOrAdd(Z).Time=-100;const auto& C=Nav->Route(Z,P,Z->GetWorld()->GetTimeSeconds());Nav->Routes.FindOrAdd(Z).Time=-100;const int32 i=Nav->Find(F);if(!C.IsValidIndex(i)||C[i]==FTownNav::Far)return -1;const double Long=C[i]*FTownNav::Unit;
 if(S->Gates.Num())for(int32 n=0;n<200;n++){FTownNav::FStep Go;if(!Nav->Next(C,F,Go))break;if(DoorShut(S,F,Go.To))return -1;if(Go.To.Equals(F,1))break;F=Go.To;}
 return Long;}
static bool Stands(const ARunner* R){return R&&R->Life>0&&R->GetController();}
// ---- cover
FCoverMap& FCoverMap::Of(AField* S){static TMap<TWeakObjectPtr<AField>,TUniquePtr<FCoverMap>> Maps;for(auto It=Maps.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();auto& Q=Maps.FindOrAdd(S);if(!Q)Q=MakeUnique<FCoverMap>();return *Q;}
void FCoverMap::Step(UWorld* W,const FTownNav& Nav,const FVector& Near,int32 Most){
 if(Whose!=&Nav||Floors!=Nav.Nodes.Num()){ // another town: every second place beside a wall or an edge is worth a look, the nearest first
  Whose=&Nav;Floors=Nav.Nodes.Num();All.Reset();Cells.Reset();Ask.Reset();Next=0;
  for(int32 i=0;i<Floors;i++){const auto& Q=Nav.Nodes[i];const int32 X=Q.Cell%FTownNav::N,Y=Q.Cell/FTownNav::N;if(((X+Y)&1)||Q.Slope)continue;if(Q.Next[1]<0||Q.Next[3]<0||Q.Next[4]<0||Q.Next[6]<0)Ask.Add(i);}
  Ask.Sort([&](int32 A,int32 B){return FVector::DistSquared(Nav.Point(A),Near)<FVector::DistSquared(Nav.Point(B),Near);});
 }
 for(int32 n=0;n<Most&&Next<Ask.Num();n++,Next++){
  FCover C;C.P=Nav.Point(Ask[Next]);
  for(int32 d=0;d<8;d++){const FVector Way=FRotator(0,d*45,0).Vector();const auto Shut=[&](double High,double Far){return LineShut(W,C.P+FVector(0,0,High),C.P+FVector(0,0,High)+Way*Far);};
   if(!Shut(55,120)||!Shut(95,120))continue;if(Shut(150,130)){if(Shut(195,140))C.High|=1<<d;}else if(!Shut(158,420))C.Low|=1<<d;}
  if(C.Low|C.High){const int32 k=All.Add(C);Cells.FindOrAdd(FIntPoint(FMath::FloorToInt32(C.P.X/Grid),FMath::FloorToInt32(C.P.Y/Grid))).Add(k);}
 }
}
// ---- what he knows
void FFighter::Sense(AHollow* Z,AField* S,float D){
 const float Now=Z->GetWorld()->GetTimeSeconds();const FVector Me=Z->GetActorLocation(),Eyes=Me+FVector(0,0,70),Ahead=Z->GetActorForwardVector();Known.RemoveAll([](const FKnown& K){return !Stands(K.Who.Get());});
 for(TActorIterator<ARunner> R(Z->GetWorld());R;++R)if(Stands(*R)&&!Of(*R)){auto& K=Known.AddDefaulted_GetRef();K.Who=*R;K.Shots=R->Shots;K.At=SoleAt(*R);}
 Unseen+=D;Pain*=FMath::Exp(-.45f*D);if((Look-=D)>0)return;Look=.1f;
 for(auto& K:Known){
  const auto R=K.Who.Get();const FVector T=R->GetActorLocation(),Foot=SoleAt(R);const double Gap=FVector::Dist(T,Me);
  const bool Line=Gap<4200&&(!LineShut(Z->GetWorld(),Eyes,T+FVector(0,0,R->bIsCrouched?24:60))||!LineShut(Z->GetWorld(),Eyes,T));
  K.See=Line&&(K.See||Gap<380||(Ahead|(T-Me).GetSafeNormal())>-.2);
  const bool Heard=(R->Shots!=K.Shots&&Gap<3800)||(Gap<900&&R->GetVelocity().Size2D()>480);K.Shots=R->Shots;
  if(K.See){K.At=Foot;K.V=R->GetVelocity()*FVector(1,1,0);K.SeenAt=K.HeardAt=Now;K.Ever=true;K.Seek=false;}
  else if(Heard&&Now-K.HeardAt>.5f){const double Off=Temper.Error*FMath::Clamp(Gap/900,.4,2.5);K.At=Foot+FVector(FMath::FRandRange(-Off,Off),FMath::FRandRange(-Off,Off),0);K.V=FVector::ZeroVector;K.HeardAt=Now;K.Ever=true;} // about there
  if(FVector::DistSquared2D(K.Camp,Foot)>260*260){K.Camp=Foot;K.CampFor=0;}else K.CampFor+=.1f;
  const bool Watched=Line&&(R->GetControlRotation().Vector()|(Me-T).GetSafeNormal())>.55;K.SeesMe=Watched?K.SeesMe+.1f:0;if(Watched)Unseen=0;
 }
}
ARunner* FFighter::Choose(AHollow* Z,AField* S){
 const float Now=Z->GetWorld()->GetTimeSeconds();ARunner* Best=nullptr;double Least=1e18;
 for(const auto& K:Known){const auto R=K.Who.Get();const double Gap=FVector::Dist(K.At,Z->GetActorLocation());
  const double V=Gap*.35+(K.See?0:450)+FMath::Min(30.f,Now-K.HeardAt)*40-FMath::Min(30.f,Now-K.Shot)*45-(R==Target.Get()?200:0)+(R->Bot?220:0);if(V<Least){Least=V;Best=R;}} // whoever he has shot at the longest ago comes next: nobody gets all of it
 return Best;
}
bool FFighter::Hides(const UWorld* W,const FVector& P,const FVector& Eyes,bool Low) const{return LineShut(W,Eyes,P+FVector(0,0,Low?58:60))&&LineShut(W,Eyes,P+FVector(0,0,Low?98:150));}
bool FFighter::Spot(AHollow* Z,AField* S,const FKnown& K,double Around,bool Away,FVector& Hidden,FVector& Out,bool& Low,int32& Which){
 auto R=K.Who.Get();auto Nav=S->TownNav.Get();if(!R||!Nav)return false;const UWorld* W=Z->GetWorld();const FVector Me=Z->GetActorLocation()-FVector(0,0,Z->Hull->GetScaledCapsuleHalfHeight()),T=K.At,Eyes=T+FVector(0,0,R->bIsCrouched?115:160);
 const double Here=FVector::Dist2D(Me,T);const float Bear=(Me-T).Rotation().Yaw;struct FPick {double V;FCover C;bool L;};TArray<FPick,TInlineAllocator<64>> Best;
 FCoverMap::Of(S).Each(Me,Away?2300:1900,[&](const FCover& C){
  const double G=FVector::Dist2D(C.P,T),Go=FVector::Dist2D(C.P,Me);if(G<Temper.Near*(Around>0?.75:1)||G>Temper.Far||FMath::Abs(C.P.Z-T.Z)>330)return;
  const int32 d=FCoverMap::From(T-C.P);const uint8 Bit=uint8(1<<d);const bool H=(C.High&Bit)!=0,L=!H&&(C.Low&Bit)!=0;if(!H&&!L)return;
  const double Round=FMath::Abs(FMath::FindDeltaAngleDegrees(Bear,float((C.P-T).Rotation().Yaw)));
  double V=(H?90:0)-FMath::Abs(G-Temper.Want)*.55-Go*.34-FMath::Abs(C.P.Z-T.Z)*.5;V-=Around>0?FMath::Abs(Round-85)*7:Round*1.6;
  if(Away)V+=(G-Here)*.9;if(FVector::DistSquared2D(C.P,Past)<200*200)V-=420;if(FMath::PointDistToSegment(T,Me,C.P)<380)V-=700; // not right past them
  for(const auto& O:Known)if(O.Who!=K.Who){const double Q=FVector::Dist2D(O.At,C.P);if(Q<520)V-=800;else if(Q<2400&&!((C.High|C.Low)&(1<<FCoverMap::From(O.At-C.P))))V-=190;}
  Best.Add({V+FMath::FRandRange(0.,70.),C,L});});
 Best.Sort([](const FPick& A,const FPick& B){return A.V>B.V;});const auto& Fare=Nav->Route(R,SoleAt(R),W->GetTimeSeconds());
 int32 Ways=0;const auto Reach=[&](const FVector& P){if(++Ways>4)return false;const double L=WayTo(Z,S,P);return L>=0&&L<FVector::Dist2D(P,Me)*2+700;};
 for(int32 n=0,Looked=0;n<Best.Num()&&Looked<9&&Ways<4;n++){
  const auto& Q=Best[n];const FVector P=Q.C.P;const int32 i=Nav->Find(P,1,60);if(!Fare.IsValidIndex(i)||Fare[i]==FTownNav::Far||Fare[i]*FTownNav::Unit>FVector::Dist2D(P,T)*2.6+900)continue;Looked++; // only where the crew can come as well
  if(!Hides(W,P,Eyes,Q.L))continue;FCollisionQueryParams Mine(NAME_None,false,Z);if(W->OverlapBlockingTestByChannel(P+FVector(0,0,97),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(35,87),Mine))continue;
  if(Q.L){if(LineShut(W,P+FVector(0,0,158),T+FVector(0,0,100))||!Reach(P))continue;Hidden=Out=P;Low=true;Which=0;return true;}
  const FVector Side_=FVector::CrossProduct(FVector::UpVector,(T-P).GetSafeNormal2D());const int32 First=FMath::RandBool()?1:-1;
  for(const int32 s:{First,-First})for(const double Off:{80.,120.,160.}){const FVector O=P+Side_*(s*Off);if(!Nav->Sight(P,O))break;if(LineShut(W,O+FVector(0,0,155),T+FVector(0,0,100)))continue;if(!Reach(P))goto Other;Hidden=P;Out=O;Low=false;Which=s;return true;}
  Other:;
 }
 return false;
}
// ---- what he wants
// Every goal has a weight made of what he knows. The heaviest that can be planned is taken. Change the numbers here to change his mind.
void FFighter::Decide(AHollow* Z,AField* S){
 auto R=Choose(Z,S);Target=R;if(!R){Goal=GoalNone;Pause=.5f;return;}const FKnown K=*Of(R);const double Now=Z->GetWorld()->GetTimeSeconds();const FVector Me=Z->GetActorLocation();
 const double Gap=FVector::Dist2D(K.At,Me);const float Lost=K.See?0:float(Now-K.HeardAt),Left=float(Z->Health)/FMath::Max(1,Z->Full);const bool Near=Gap<Temper.Near*.75;
 float W[Goals]={};
 W[GoalHold]=42+(K.See?14:0);
 W[GoalLoad]=Rounds<Temper.Burst?92:Rounds<Temper.Mag/2&&Covered&&!K.See?50:0;
 W[GoalFallBack]=Pain>.075f?84:Near&&Left>.35f?64:0;
 W[GoalPress]=!K.See&&K.Ever&&Lost<7&&Covered&&Rounds>=Temper.Long&&Now-Pressed>9?66:0;
 W[GoalFlank]=Now-Flanked>11?(K.CampFor>7?74:Stays>=2?66:Left<.66f?52:30):0;
 W[GoalHunt]=!K.Ever?70:K.See?6:K.Seek||Lost>7?72:22+6*Lost;
 W[GoalRush]=Temper.Rushes&&Now-Rushed>Temper.RushRest&&K.See&&Gap<1000?(Left<.66f?58:20)+26*Temper.Bold:0;
 W[GoalSneak]=Temper.Sneaks&&Now-Snuck>Temper.SneakRest&&Unseen>Temper.SneakAfter&&K.Ever&&Gap>450&&Gap<2800?78:0;
 for(int32 g=1;g<Goals;g++)if(W[g]>0)W[g]+=FMath::FRandRange(0.f,14.f)-(g==Last&&g!=GoalHold?9:0);
 if(Wish){W[Wish]+=500;Wish=GoalNone;}
 for(int32 Try=0;Try<7;Try++){int32 g=0;for(int32 i=1;i<Goals;i++)if(W[i]>W[g])g=i;if(!g)break;W[g]=0;if(!Plan(Z,S,uint8(g)))continue;
  Last=Goal;Goal=uint8(g);Chosen[g]++;Order.Call=Goal;At=0;if(g!=GoalHold)Stays=0;UE_LOG(LogTemp,Verbose,TEXT("TACTICS %s, %.0f away, seen %d, %d rounds"),GoalName(Goal),Gap,int32(K.See),Rounds);return;}
 Goal=GoalNone;Steps.Reset();Pause=.4f;
}
bool FFighter::Plan(AHollow* Z,AField* S,uint8 Want){
 auto R=Target.Get();auto KP=Of(R);auto Nav=S->TownNav.Get();if(!KP||!Nav)return false;auto& K=*KP;Steps.Reset();const UWorld* W=Z->GetWorld();const double Now=W->GetTimeSeconds();const FVector Me=Z->GetActorLocation()-FVector(0,0,Z->Hull->GetScaledCapsuleHalfHeight()),Eyes=K.At+FVector(0,0,160);
 const auto Settle=[&](double Around,bool Away){FVector H,O;bool L;int32 w;if(!Spot(Z,S,K,Around,Away,H,O,L,w))return false;Past=Nest;Nest=H;OutAt=O;LowCover=L;Side=w;Covered=false;Bare=0;Stays=0;Add(StepGo,0,0,H,FVector::Dist2D(H,Me)>380||Around>0||Away);return true;};
 const auto Shots=[&](int32 Count,bool Small_=false){Add(StepOut,0,0,FVector::ZeroVector,Small_);Add(StepFire,0,Count,FVector::ZeroVector,Small_);Add(StepIn);};const float Rest=Temper.Hide;
 const auto Here=[&]{Nest=OutAt=Me;Covered=LowCover=false;Side=0;}; // shoots from where he stands
 switch(Want){
 case GoalHold:{
  bool Good=Covered&&Stays<3&&FVector::Dist2D(Nest,K.At)>Temper.Near*.7&&Hides(W,Nest,Eyes,LowCover)&&!LineShut(W,OutAt+FVector(0,0,155),K.At+FVector(0,0,100));
  // Somebody badly hurt gets more time because he changes his place after every burst, not because he waits longer.
  if(Good&&Mercy>1.2f&&Stays>=1)Good=!Settle(0,false);
  else if(!Good&&!Settle(0,false)){ // nothing to hide behind: a place with a view, a burst, and on again
   if(!K.See)return false;FVector P=Me;double Top=-1e9;for(int32 i=0;i<24;i++){const int32 n=Nav->Find(K.At+FRotator(0,(Me-K.At).Rotation().Yaw+FMath::FRandRange(-75.f,75.f),0).Vector()*FMath::FRandRange(Temper.Near,Temper.Want*1.3),1,300);if(n<0)continue;const FVector Q=Nav->Point(n);if(FMath::Abs(Q.Z-K.At.Z)>250||!Nav->Sight(Me,Q)||DoorShut(S,Me,Q)||LineShut(W,Q+FVector(0,0,155),K.At+FVector(0,0,100)))continue;const double Go=FVector::Dist2D(Q,Me),V=-FMath::Abs(Go-420)-FMath::Abs(FVector::Dist2D(Q,K.At)-Temper.Want)*.4;if(V>Top){Top=V;P=Q;}}
   if(Top<-1e8){if(Goal==GoalHold||FVector::Dist2D(Me,K.At)>Temper.Far||LineShut(W,Me+FVector(0,0,155),K.At+FVector(0,0,100)))return false;Here();Shots(Temper.Burst);return true;} // across a yard or from another floor: a burst from here, next time he comes
   Here();Nest=OutAt=P;Add(StepGo,0,0,P,false);Shots(Temper.Burst);return true;}
  Stays++;const int32 Times=Good?1:FMath::RandRange(1,2);for(int32 i=0;i<Times;i++){Add(StepHide,FMath::FRandRange(Rest*.6f,Rest*1.5f));Shots(Temper.Burst);}return true;}
 case GoalPress:Pressed=Now;Add(StepOut);Add(StepAlong,0,Temper.Long);Add(StepIn);Add(StepHide,Rest*.6f);return true;
 case GoalFlank:if(!Settle(1,false))return false;Flanked=Now;Add(StepHide,.35f);Shots(Temper.Burst);return true;
 case GoalFallBack:if(Rounds<Temper.Mag/2&&K.See&&FVector::Dist2D(K.At,Me)<900&&Pain<.05f&&FMath::RandBool()){Here();Shots(4,true);}if(!Settle(0,true))return Steps.Num()>0;if(Rounds<Temper.Mag)Add(StepLoad,Temper.Load);else Add(StepHide,Rest*1.3f);return true;
 case GoalLoad:if(K.See&&FVector::Dist2D(K.At,Me)<(Covered?1100:950)&&FMath::FRand()<.75f){if(!Covered)Here();Shots(5,true);}if(!Covered)Settle(0,true);Add(StepLoad,Temper.Load);return true;
 case GoalHunt:{int32 n=Nav->Find(K.At,4);
  const auto To=[&](int32 i){return i>=0&&WayTo(Z,S,Nav->Point(i))>=0;};if(!To(n)&&!To(n=Nav->Find(SoleAt(R),5)))return false;Covered=false;Add(StepGo,K.See?2.5f:25,0,Nav->Point(n),FVector::Dist2D(K.At,Me)>1500||K.Seek);if(!K.See)Add(StepScan,.8f);return true;}
 case GoalRush:Rushed=Now;Covered=false;Add(StepCharge,5);return true;
 case GoalSneak:Snuck=Now;Covered=false;Add(StepStalk,15);return true;
 }
 return false;
}
// ---- what he does about it
void FFighter::Run(AHollow* Z,AField* S,float D){
 const FStep Q=Steps[0];const bool Begins=At<=0;At+=D;const UWorld* W=Z->GetWorld();const float Now=W->GetTimeSeconds();const FVector Me=Z->GetActorLocation()-FVector(0,0,Z->Hull->GetScaledCapsuleHalfHeight());auto R=Target.Get();auto K=Of(R);
 if(!K){Drop(.3f);return;}const double Gap=FVector::Dist(K->At,Me);Order.Look=K->At+FVector(0,0,R->bIsCrouched?90:115);if(Begins){GoFrom=Me;GoStuck=0;}
 // False when he has hardly moved for over a second.
 const auto Go=[&](const FVector& P,float Speed){Order.Moves=true;Order.Go=P;Order.Speed=Speed;if((GoStuck+=D)>1.3f){const bool Held=FVector::DistSquared2D(GoFrom,Me)<45*45;GoStuck=0;GoFrom=Me;if(Held){UE_LOG(LogTemp,Display,TEXT("TACTICS no way on at %s, %s"),*Me.ToCompactString(),GoalName(Goal));return false;}}return true;};
 switch(Q.What){
 case StepGo:{
  const double Far=FVector::Dist2D(Me,Q.P);const bool Hunts=Goal==GoalHunt;if(Far<55){Covered=!Hunts&&Nest.Equals(Q.P,5)&&(LowCover||!OutAt.Equals(Nest,1));Next();break;}
  if(Hunts&&K->See&&(Q.For<=0||Q.For>10)){Drop(0);break;}
  if(Hunts&&Far<170&&GoStuck>.4f&&Z->LastTravel<60){Next();break;} // as near as he gets
  if(At>(Q.For>0?Q.For:11)||!Go(Q.P,!Q.Fast?Temper.Walk:Far>700?Temper.Sprint:Temper.Run)){Barred();break;}
  if(Q.Fast||!K->See)Order.Look=FVector::ZeroVector;
  if(Hunts&&!K->See&&Far<450)Order.Look=Me+FRotator(0,(Q.P-Me).Rotation().Yaw+60*FMath::Sin(Now*4.2f),0).Vector()*900+FVector(0,0,110);break;} // he looks round as he comes in
 case StepHide:{
  Order.Small=LowCover;const FVector Eyes=R->GetActorLocation()+FVector(0,0,R->bIsCrouched?30:62);Bare=K->See&&!Hides(W,Me,Eyes,LowCover)?Bare+D:0;
  if(Bare>.7f){Covered=false;Stays=9;Drop(.05f);break;}if(At>FMath::Min(Q.For*Mercy,1.9f))Next();break;} // they have come round his cover
 case StepOut:{
  Order.Peek=Side;Order.Pistol=Q.Fast;const double Far=FVector::Dist2D(Me,OutAt);if(!Stepped&&Far>26&&At<1.6f){Order.Moves=true;Order.Go=OutAt;Order.Speed=300;break;}
  if(!Stepped){ // only so many at one survivor at a time: the others wait for their turn
   static TMap<TWeakObjectPtr<ARunner>,TMap<const FFighter*,double>> Taken;auto& All=Taken.FindOrAdd(R);int32 Others=0;for(const auto& O:All)Others+=O.Key!=this&&Now-O.Value<1.6&&O.Value<=Now;
   if(Others>=Temper.Turns&&At<4){Order.Small=LowCover;break;}All.Add(this,Now);Stepped=true;Wind=0;}
  Wind+=D;Order.Aims=true;Order.Lead=FMath::Clamp(Wind/Temper.Lead,0.f,1.f);
  
  const bool Blind=Steps.Num()>1&&Steps[1].What==StepAlong;
  if(!K->See&&!Blind&&Wind>.35f){if(Now-K->SeenAt<6&&K->Ever&&Rounds>=Temper.Burst&&!Q.Fast&&Steps.Num()>1){Steps[1].What=StepAlong;Steps[1].Count=FMath::Min(Temper.Long,Rounds);Pressed=Now;}else{if(Wind>1.2f)Back();break;}}
  if(Order.Lead>=1){K->Shot=Now;Next();}break;}
 case StepFire:case StepAlong:
  Order.Peek=Side;Order.Aims=Order.Fires=true;Order.Lead=1;Order.Along=Q.What==StepAlong;Order.Pistol=Q.Fast;if(Fired>=Q.Count||(Rounds<=0&&!Q.Fast)||At>4||(Pain>.10f&&Fired>3)){Order.Fires=false;Next();}break;
 case StepIn:{
  const double Far=FVector::Dist2D(Me,Nest);if(Far<30||At>1.6f||Nest.IsZero()){Next();break;}Order.Moves=true;Order.Go=Nest;Order.Speed=330;break;}
 case StepLoad:Order.Small=true;Order.Loads=true;if(At>Q.For){Rounds=Temper.Mag;Next();}break;
 case StepScan:{
  if(Begins)GoFrom.X=Z->GetActorRotation().Yaw;Order.Look=Me+FRotator(0,GoFrom.X+75*FMath::Sin(At*2*PI/FMath::Max(.5f,Q.For)),0).Vector()*900+FVector(0,0,110);
  if(K->See)Drop(0);else if(At>Q.For){K->HeardAt=Now;K->Seek=true;K->At=SoleAt(R)+FVector(FMath::FRandRange(-350.f,350.f),FMath::FRandRange(-350.f,350.f),0);Next();}break;} // he works out roughly where they went
 case StepCharge:
  if(At>Q.For||(!K->See&&Now-K->SeenAt>1.5f)||!Go(K->At,Temper.Sprint)){Drop(.2f);break;}Order.Close=K->See&&Gap<330;if(Pain>.09f)Drop(.1f);break;
 case StepStalk:{
  const FVector Behind=K->At-R->GetControlRotation().Vector().GetSafeNormal2D()*220;const bool Creeps=Gap<850;auto Nav=S->TownNav.Get();int32 n=Nav->Find(Gap<420?K->At:Behind,2,90);{const auto& Fare=Nav->Route(R,SoleAt(R),Now);if(!Fare.IsValidIndex(n)||Fare[n]==FTownNav::Far||Fare[n]*FTownNav::Unit>700)n=Nav->Find(K->At,2,90);}
  if(At>Q.For||K->SeesMe>.35f){if(K->SeesMe>.35f&&Gap<700)Rushed=-99;Drop(.05f);break;} // caught at it: then quickly
  if(n>=0){const auto& C=Nav->Route(Z,Nav->Point(n),Now);const int32 i=Nav->Find(Me);if(C.IsValidIndex(i)&&C[i]==FTownNav::Far&&!Nav->Sight(Me,Nav->Point(n)))n=Nav->Find(SoleAt(R),5);} // not behind them then, but straight to them
  if(!K->See&&FVector::Dist2D(Me,K->At)<130){Goal=GoalHunt;Steps.Reset();Add(StepScan,.8f);At=0;break;} // they are not here any more
  if(n<0||!Go(Nav->Point(n),Gap<330?Temper.Run:Creeps?Temper.Creep:Temper.Run)){Drop(0);break;}Order.Small=Creeps&&Gap>300;Order.Close=Gap<340&&K->See;break;}
 }
}
void FFighter::Think(AHollow* Z,AField* S,float D){
 const uint64 Began=FPlatformTime::Cycles64();Order=FOrder();
 if(S->TownNav.IsValid()&&S->TownNav->Nodes.Num()){
  auto& Map=FCoverMap::Of(S);if(!Map.Ready())Map.Step(Z->GetWorld(),*S->TownNav,Z->GetActorLocation(),12);
  Sense(Z,S,D);Alive+=D;if(Steps.Num()&&!Stands(Target.Get()))Drop(.2f);
  // Somebody has come right up to him: hands first, whatever he was about to do. Only loading goes on.
  ARunner* Beside=nullptr;for(const auto& K:Known)if(K.See&&FVector::Dist(K.Who->GetActorLocation(),Z->GetActorLocation())<205)Beside=K.Who.Get();
  if(Beside&&Step()!=StepLoad&&!Wish&&!(Goal==GoalFallBack&&Steps.Num())){if(Goal!=GoalStrike){Last=Goal;Goal=GoalStrike;Chosen[Goal]++;Order.Call=Goal;Steps.Reset();}Target=Beside;Order.Look=Beside->GetActorLocation()+FVector(0,0,30);Order.Close=true;Covered=false;}
  else{
   if(Goal==GoalStrike){Goal=GoalNone;Pause=0;}if(!Steps.Num()&&(Pause-=D)<=0)Decide(Z,S);
   if(Steps.Num())Run(Z,S,D);else if(auto K=Of(Target.Get()))Order.Look=K->At+FVector(0,0,110);
  }
  Spent[Goal]+=D;if(Covered&&Steps.Num()&&(Steps[0].What==StepHide||Steps[0].What==StepLoad))HidFor+=D;
 }
 const double Ms=FPlatformTime::ToMilliseconds64(FPlatformTime::Cycles64()-Began);Cost+=Ms;Dearest=FMath::Max(Dearest,Ms);Frames++;
}
bool OperatorOn(int32 Map){const int32 V=OperatorRules.GetValueOnGameThread();return V>0&&(V<8||(Map>=0&&Map<16&&(V&(1<<Map))));}
float OperatorShare(int32 Map){return OperatorOn(Map)?.75f:1.f;}
}
// For -OpGuest (OperatorTest.inl): brings him into a hosted match as soon as a guest is there. The staging commands work in a match of one's own only.
static struct FOpGuestBoss {FOpGuestBoss(){FCoreDelegates::OnPostEngineInit.AddLambda([]{if(FParse::Param(FCommandLine::Get(),TEXT("OpGuest"))&&FParse::Param(FCommandLine::Get(),TEXT("LitTest")))FWorldDelegates::OnWorldTickStart.AddLambda([](UWorld* W,ELevelTick,float){
 static bool Done=false;if(Done||!W||!W->IsGameWorld()||W->GetNetMode()!=NM_ListenServer||W->GetTimeSeconds()<20)return;auto S=W->GetGameState<AField>();if(!S||S->District<0||!S->TownNav.IsValid())return;
 ARunner* Host=nullptr;int32 Here=0;for(TActorIterator<ARunner> R(W);R;++R)if(R->GetController()){Here++;if(R->IsLocallyControlled())Host=*R;}if(Here<2||!Host)return;
 const int32 n=S->TownNav->Find(Host->GetActorLocation()+FVector(700,0,-90),12,400);if(n<0)return;Done=true;
 if(auto Z=S->Spawn(S->TownNav->Point(n),Night::Titan,Night::Hunting,true)){Z->Variation=3;Z->Make();Z->Full=Z->Health=8800;S->Chief=Z;UE_LOG(LogTemp,Display,TEXT("OPGUEST the Operator comes, %d here"),Here);}
});});}} OpGuestBoss;
