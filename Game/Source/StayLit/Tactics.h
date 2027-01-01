#pragma once
#include "CoreMinimal.h"
#include "LongNight.h"
#include "OperatorGround.h"
#include "HAL/IConsoleManager.h"
class ARunner;class AHollow;class AField;class USceneComponent;
// How a fighter with a head on his shoulders fights: what he knows, where there is cover, what he wants, and the steps that get him there. It is not
// tied to the Operator. Whoever owns an FFighter calls Think once a frame on the server and does what Order says; walking, shooting and drawing stay his.
// After F.E.A.R. (Orkin, "Three States and a Plan"): goals with a weight, each of them a short row of steps, and he says what he is about to do.
// Three rules keep it fair. What he knows is a memory with an error, not the truth. Before every shot there is a wind-up that can be seen.
// And only so many of his kind may attack one survivor at a time (Turns).
namespace Night {
extern TAutoConsoleVariable<int32> OperatorRules,OperatorHands; // lit.Operator, lit.OperatorHands
struct FTownNav;
// Places behind something solid, found once for each map and a few of them every frame. One bit for each of eight directions something may come from.
struct FCover {FVector P=FVector::ZeroVector;uint8 Low=0,High=0;}; // Low: hides him on his knees, and he can shoot over it. High: hides him standing, and he has to step out
struct FCoverMap {
 static FCoverMap& Of(AField* S);
 void Step(UWorld* W,const FTownNav& Nav,const FVector& Near,int32 Most);
 template<class F> void Each(const FVector& P,double Far,F&& Do) const {
  const int32 R=FMath::CeilToInt32(Far/Grid),X=FMath::FloorToInt32(P.X/Grid),Y=FMath::FloorToInt32(P.Y/Grid);
  for(int32 j=-R;j<=R;j++)for(int32 i=-R;i<=R;i++)if(auto Q=Cells.Find(FIntPoint(X+i,Y+j)))for(const int32 k:*Q)if(FVector::DistSquared(All[k].P,P)<Far*Far)Do(All[k]);}
 static int32 From(const FVector& Way){return FMath::RoundToInt32(FRotator::ClampAxis(Way.Rotation().Yaw)/45)%8;}
 TArray<FCover> All;int32 Next=0;TArray<int32> Ask;bool Ready() const {return Floors>0&&Next>=Ask.Num();}
private:
 static constexpr double Grid=400;TMap<FIntPoint,TArray<int32>> Cells;int32 Floors=0;const FTownNav* Whose=nullptr;
};
enum EGoal:uint8 {GoalNone,GoalHold,GoalPress,GoalFlank,GoalFallBack,GoalLoad,GoalHunt,GoalRush,GoalSneak,GoalStrike,Goals};
enum EFightStep:uint8 {StepGo,StepHide,StepOut,StepFire,StepAlong,StepIn,StepLoad,StepScan,StepCharge,StepStalk};
const TCHAR* GoalName(uint8 Goal);
// What he remembers of one survivor.
struct FKnown {
 TWeakObjectPtr<ARunner> Who;FVector At=FVector::ZeroVector,V=FVector::ZeroVector,Camp=FVector::ZeroVector;
 float SeenAt=-99,HeardAt=-99,Shot=-99,Held=-999,CampFor=0,SeesMe=0;bool See=false,Ever=false,Seek=false;int32 Shots=0; // Seek: he has looked where they were last, and they were not there
};
// What kind of fighter he is. Another boss gets other numbers.
struct FTemper {
 double Near=620,Want=1150,Far=2600;float Walk=245,Run=470,Sprint=640,Creep=190;      // how far away he likes to be, and how fast he goes
 float Lead=.6f,Hide=1.1f,Error=90;int32 Burst=6,Long=14,Mag=30;                         // wind-up before a shot, how long he stays down, how wrong he may be about a place, rounds
 float Load=2.3f,Bold=0,RushRest=16,SneakRest=20,SneakAfter=5;bool Rushes=true,Sneaks=true; // Bold 0 to 1: how willing to come close
 int32 Turns=1;
};
// What he wants to do in this frame.
struct FOrder {
 FVector Go=FVector::ZeroVector,Look=FVector::ZeroVector;float Speed=0,Peek=0;bool Moves=false,Small=false,Aims=false,Fires=false,Loads=false,Along=false,Close=false,Pistol=false;float Lead=0; // Lead: 0 to 1, how far the wind-up has come. Close: near enough for his hands
 uint8 Call=0; // he has just made up his mind: the new goal, for one frame, so that somebody can hear it
};
struct FFighter {
 FTemper Temper;float Mercy=1; // over 1: he waits that much longer behind cover, because they are badly hurt
 FOrder Order;TArray<FKnown> Known;TWeakObjectPtr<ARunner> Target;
 uint8 Goal=GoalNone,Last=GoalNone,Wish=GoalNone;int32 Rounds=30; // Wish: what he shall do next if it can be done at all
 void Think(AHollow* Z,AField* S,float D);
 void Hurt(float Share){Pain+=Share;PainEver+=Share;}
 void Drop(float Rest=.3f){const uint8 Call=Order.Call;Steps.Reset();At=0;Fired=0;Stepped=false;Pause=Rest;Order=FOrder();Order.Call=Call;} // lets go of the plan, for example after a fight on the ground
 void Back(){while(Steps.Num()&&Steps[0].What!=StepIn)Steps.RemoveAt(0);At=0;Fired=0;Stepped=false;} // out of the line of fire, whatever he was about to do
 void Barred(){Past=Nest;Nest=FVector::ZeroVector;Covered=false;Drop(0);} // no way leads there
 void Used(uint8 What,double Now){if(What==GoalRush)Rushed=Now;else if(What==GoalSneak)Snuck=Now;}
 FKnown* Of(const ARunner* R){return Known.FindByPredicate([&](const FKnown& K){return K.Who.Get()==R;});}
 bool InCover() const {return Covered;}float StepFor() const {return At;}uint8 Step() const {return Steps.Num()?Steps[0].What:uint8(255);}
 // For tests: how long in each goal, how often chosen, seconds behind cover, and what the thinking costs.
 float Spent[Goals]={};int32 Chosen[Goals]={};float HidFor=0,Alive=0;double Cost=0,Dearest=0;int32 Frames=0;
private:
 struct FStep {uint8 What=StepHide;FVector P=FVector::ZeroVector;float For=0;int32 Count=0;bool Fast=false;};
 TArray<FStep,TInlineAllocator<12>> Steps;float At=0,Pause=0,Pain=0,PainEver=0,Look=0,Unseen=0,Bare=0,GoStuck=0,Wind=0;int32 Fired=0,Stays=0,Side=0;double Rushed=-99,Snuck=-99,Flanked=-99,Pressed=-99;bool Covered=false,LowCover=false,Stepped=false;
 FVector Nest=FVector::ZeroVector,OutAt=FVector::ZeroVector,Past=FVector::ZeroVector,GoFrom=FVector::ZeroVector;
 void Sense(AHollow* Z,AField* S,float D);void Decide(AHollow* Z,AField* S);bool Plan(AHollow* Z,AField* S,uint8 Want);void Run(AHollow* Z,AField* S,float D);ARunner* Choose(AHollow* Z,AField* S);
 // The best place to fight one survivor from. Around: 0 from wherever, 1 from another side of them. Away: further off than now.
 bool Spot(AHollow* Z,AField* S,const FKnown& K,double Around,bool Away,FVector& Hidden,FVector& Out,bool& Low,int32& Which);
 bool Hides(const UWorld* W,const FVector& P,const FVector& Eyes,bool Low) const;
 void Next(){if(Steps.Num())Steps.RemoveAt(0);At=0;Fired=0;Stepped=false;GoStuck=0;}
 void Add(uint8 What,float For=0,int32 Count=0,const FVector& P=FVector::ZeroVector,bool Fast=false){FStep Q;Q.What=What;Q.For=For;Q.Count=Count;Q.P=P;Q.Fast=Fast;Steps.Add(Q);}
public:
 void Shot_(){Fired++;Rounds--;} // the owner tells of every round he fires
};
}
