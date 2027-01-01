// What the Operator (BossOperator.inl), Patient Zero (BossPatient.inl) and the elites (Elites.inl) are built from. Included by Bosses.inl.
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UI/LitPrefs.h"
#include "Grip.h"
#include "Takes.h"
#include "Tactics.h"
#include "Camera/CameraActor.h"
// ---- what the Operator, Patient Zero and the elites share
// The order of the Stance values each of them sends, so every machine can draw and sound what the server is doing.
namespace Night {
enum EGunStance:uint8 {GunMoves,GunSeeks,GunLocks,GunFires,GunHot,GunWide,GunButt,GunSmoke}; // the Operator
enum EHuntStance:uint8 {HuntRuns,HuntOpen,HuntReaches,HuntHolds,HuntLeaps,HuntSheds,HuntGallops,HuntProwls,HuntSniffs,HuntFreezes,HuntCalls,HuntStands};         // Patient Zero
// How often this boss was met before in this match. From one on it comes back changed, and more so every time. On the line that is how often the
// train has stopped here already, or how many times it has gone the length of the line: whichever is more, so it never gets easier on the way.
// ---- held by a boss: how many presses of the jump key since he got hold. TapStart when he does (host). TapWatch every frame on the machine of whoever is held, it sends each press to the
// host. TapFree: enough? First is what it takes at once, and it gets easier by Fall with every second, so that a slow hand gets out too. Holding the key down is one press, and two
// presses closer than TapGap are one.
struct FTapped {int32 N=0;double From=-99;};static TMap<TWeakObjectPtr<const ARunner>,FTapped> TapBook;static constexpr float TapGap=.08f;
void TapStart(const ARunner* R){if(!R)return;for(auto It=TapBook.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();TapBook.Add(R,{0,R->GetWorld()->GetTimeSeconds()});}
void Tapped(const ARunner* R){if(auto T=TapBook.Find(R))if(T->N<(R->GetWorld()->GetTimeSeconds()-T->From)/TapGap+1)T->N++;} // several may arrive together when the line is slow
int32 Taps(const ARunner* R){const auto T=TapBook.Find(R);return T?T->N:0;}
bool TapFree(const ARunner* R,float First,float Fall){const auto T=TapBook.Find(R);return T&&T->N>0&&T->N>=First-Fall*(R->GetWorld()->GetTimeSeconds()-T->From);}
// Held in place right now? Pinned is said every frame by whatever holds him. Without it a change of gait (adrenaline, letting go of sprint) gave him his speed back for a frame.
static TMap<TWeakObjectPtr<const ARunner>,double> PinBook;void Pinned(const ARunner* R){if(R)PinBook.Add(R,R->GetWorld()->GetTimeSeconds());}bool IsPinned(const ARunner* R){const auto T=PinBook.Num()?PinBook.Find(R):nullptr;return T&&FMath::Abs(R->GetWorld()->GetTimeSeconds()-*T)<.1;}
void TapWatch(ARunner* R){
 const auto PC=R?Cast<APlayerController>(R->GetController()):nullptr;if(!PC||!PC->IsLocalController())return;static double Last=-99,Seen=-99,Since=0;const double Now=R->GetWorld()->GetTimeSeconds();if(Now<Last)Last=Seen=-99;
 // -PaceMash: held, he answers as a person does: the first press after .35 s, then six a second, or -PaceTaps=.
 static const bool Mash=FParse::Param(FCommandLine::Get(),TEXT("PaceMash"));if(Mash){static bool Down=false;static float Rate=0;if(!Rate){Rate=6;FParse::Value(FCommandLine::Get(),TEXT("PaceTaps="),Rate);}if(Now-Seen>.25)Since=Now;const double Beat=(Now-Since-.35)*Rate;const bool Want=Beat>=0&&FMath::Frac(Beat)<.5;
  if(Want!=Down){Down=Want;PC->InputKey(FInputKeyEventArgs::CreateSimulated(Lit::Key(Lit::Jumping),Down?IE_Pressed:IE_Released,Down?1.f:0.f));}}
 Seen=Now;if(!PC->WasInputKeyJustPressed(Lit::Key(Lit::Jumping))||Now-Last<TapGap)return;Last=Now;if(R->HasAuthority())Tapped(R);else R->Use(TapAct,FRotator::ZeroRotator);
}
int32 BossTestLap=-1; // set by -BossPace as it goes
int32 BossLap(const AField* S){
 if(BossTestLap>=0)return BossTestLap;
 static const int32 Told=[]{int32 N=-1;FParse::Value(FCommandLine::Get(),TEXT("Lap="),N);return N;}();if(Told>=0||!S)return FMath::Max(0,Told);
 if(!S->Transit)return FMath::Max(0,(S->Wave-1)/5);int32 Met=0;for(int32 i=0;i<S->Towns;i++){const int32 Turn=i%(2*LineStops-2);Met+=LineOrder[Turn<LineStops?Turn:2*LineStops-2-Turn]==S->District;}return FMath::Max(Met,S->Towns/LineStops);
}
uint8 BossSurface(const FHitResult& H); // in BossWave.inl
constexpr float WideShare=.022f,GrabShare=.025f,LoseShare=.03f; // how much of his health throws the Operator off his aim, breaks her reach, and breaks her hold
// The same for the bar on screen: what it would take right now, or nothing.
float BossShare(const AHollow* Z){return !Z||Z->Kind!=Titan?0:Z->Variation==3?(Z->Stance==GunSeeks||Z->Stance==GunLocks?WideShare:0):Z->Variation==6?(Z->Stance==HuntReaches?GrabShare:Z->Stance==HuntHolds?LoseShare:0):0;}
// 1 the Operator aims, 2 he presses, 3 he is open; 4 she reaches, 5 she holds Who, 6 she holds someone else, 7 she is open, 8 she is coming down.
uint8 BossState(const AHollow* Z,const ARunner* Who);
}
struct FMind { // kept beside the actor, so that the header stays as it is
 // both
 FVector Aim=FVector::ZeroVector,Off=FVector::ZeroVector,Spot=FVector::ZeroVector,Was=FVector::ZeroVector;TWeakObjectPtr<ARunner> Quarry;
 struct FSeen {FVector At=FVector::ZeroVector;float Since=0,Shot=-99;};TMap<TWeakObjectPtr<ARunner>,FSeen> Known;
 float Clock=0,Next=0,Sound=0;uint8 Shown=0;
 // the Operator
 TMap<TWeakObjectPtr<ARunner>,int32> Dealt;struct FCloud {FVector P;float Age=0,Next=0;};TArray<FCloud> Clouds;
 int32 Shots=0,Bursts=0;float Hot=0,Smoked=-99,Butted=-99,LastView=-99;bool Warning=false,Wide=false,Pressed=false,Close=false,Late=false;double Path=0;FVector From=FVector::ZeroVector,To=FVector::ZeroVector;
 // Patient Zero
 float Chase=0,Blind=0,Swap=0,Open=0,OpenAt=0,Reached=-99,Shed=-99,Dropped=-99,Bite=0;int32 Mashed=0,Need=0,Bites=0,Foot=0;bool Air=false,Popped=false;TWeakObjectPtr<ARunner> Held;
 // elites
 float Charge=0,Heal=0,Plate[2]={0,0};FVector Lit=FVector(1e9);bool Dressed=false;TWeakObjectPtr<UAudioComponent> Hum;TArray<TWeakObjectPtr<USceneComponent>> Parts[2];
};
namespace Night {void BossStill(AHollow* Z,float Seconds);bool BossOwn(const AHollow* Z);} // BossFree.inl. BossStill: he stands here on purpose for so long, leave him alone
struct FBossKit {
 static FMind& Of(const AHollow* Z){
  static TMap<TWeakObjectPtr<const AHollow>,TUniquePtr<FMind>> All;if(auto Found=All.Find(Z))return **Found;
  for(auto It=All.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();return *All.Add(Z,MakeUnique<FMind>());
 }
 static float Any(float A,float B){return FMath::FRandRange(A,B);}
 static FVector Sole(const ARunner* R){return R->GetActorLocation()-FVector(0,0,R->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());}
 static FVector Chest(const ARunner* R){return R->GetActorLocation()+FVector(0,0,R->bIsCrouched?5:20);}
 static bool Up(const ARunner* R){return R&&R->Life>0&&R->GetController();}
 // A straight line for a bullet or an eye. Fences and railings are mostly air, as they are for the survivors' own shots.
 static bool Ray(const UWorld* W,const FVector& A,const FVector& B,FHitResult& H){
  FCollisionQueryParams Skip;for(int32 i=0;i<8;i++){if(!W->LineTraceSingleByObjectType(H,A,B,FCollisionObjectQueryParams(ECC_WorldStatic),Skip))return false;if(!H.GetComponent()||!H.GetComponent()->ComponentHasTag(TEXT("Thin")))return true;Skip.AddIgnoredComponent(H.GetComponent());}return true;}
 static bool Plain(const UWorld* W,const FVector& A,const ARunner* R){FHitResult H;return !Ray(W,A,Chest(R),H)||!Ray(W,A,R->GetActorLocation()+FVector(0,0,R->bIsCrouched?24:62),H);}
 static bool Room(const AHollow* Z,const FVector& Floor,bool Alone=true){FCollisionQueryParams Mine(NAME_None,false,Z);if(!Alone)for(TActorIterator<ARunner> R(Z->GetWorld());R;++R)Mine.AddIgnoredActor(*R);return !Z->GetWorld()->OverlapBlockingTestByChannel(Floor+FVector(0,0,97),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(35,87),Mine);}
 static void Turn(AHollow* Z,const FVector& Way,float D,float Rate){if(!Way.IsNearlyZero())Z->SetActorRotation(FMath::RInterpTo(Z->GetActorRotation(),FRotator(0,Way.Rotation().Yaw,0),D,Rate));}
 static void Stand(AHollow* Z,uint8 Stance){if(Z->Stance!=Stance){Z->Stance=Stance;Z->ForceNetUpdate();}}
 // Along the floor, up ladders and off edges to any place, not only to whoever it hunts. False when there is no way.
 static bool Travel(AHollow* Z,AField* S,const FVector& Goal,float D,FVector& Way){
  auto Nav=S->TownNav.Get();if(!Nav)return false;
  if((Z->Steer-=D)<=0){Z->Steer=.15f;const FVector F=Z->Feet();FTownNav::FStep Go;
   if(Z->Ledge&&Z->Hanging())Z->Heading=(Z->Landing-Z->GetActorLocation()).GetSafeNormal2D();
   else if(Nav->Sight(F,Goal)){Z->Heading=(Goal-F).GetSafeNormal2D();Z->Ledge=false;}
   else if(Nav->Next(Nav->Route(Z,Goal,Z->GetWorld()->GetTimeSeconds()),F,Go)){
    Z->Heading=(Go.To-F).GetSafeNormal2D();if(Go.Move==FTownNav::Climb&&Z->Fall==0){Z->Climbing=true;Z->Landing=Go.To;Z->Apex=Go.Apex;return true;}
    Z->Ledge=Go.Move==FTownNav::Drop;if(Z->Ledge)Z->Landing=Go.To;
   }else return false;}
  Way=Z->Heading;return true;
 }
 // One floor point at most this far from a place, picked by direction and distance.
 static bool FloorAt(const FTownNav* Nav,const FVector& Near,FVector& Out){
  if(FMath::Max(FMath::Abs(Near.X),FMath::Abs(Near.Y))>FTownNav::Half-100)return false;const int32 C=FTownNav::Cell(Near),N=Nav->First[C+1]-Nav->First[C];if(N<=0)return false;Out=Nav->Point(Nav->First[C]+FMath::RandHelper(N));return true;}
 static bool Reaches(const TArray<uint16>& Cost,const FTownNav* Nav,const FVector& P,double Most){const int32 i=Nav->Find(P,1,60);return Cost.IsValidIndex(i)&&Cost[i]!=FTownNav::Far&&Cost[i]*FTownNav::Unit<Most;}
 // ---- pictures
 static void Line(AGunFX* F,const FVector& A,const FVector& B,float Size,const FColor& C,float Life=.055f){
  AGunFX::FMote M;M.P=(A+B)*.5;M.V=(B-A).GetSafeNormal()*.01;M.Life=Life;M.Size=Size;M.Grow=FMath::Max(1.f,float((B-A).Size())*.5f);M.Streak=true;M.C=C;F->Emit(AGunFX::Spark,M);}
 static void Puff(AGunFX* F,const FVector& P,const FVector& V,float Size,float Grow,float Life,const FColor& C){
  AGunFX::FMote M;M.P=P;M.V=V;M.Life=Life;M.Size=Size;M.Grow=Grow;M.Drag=1.6f;M.Turn=Any(0,360);M.Spin=Any(-14,14);M.Seed=Any(0,1);M.C=C;F->Emit(AGunFX::Smoke,M);}
 static void Hoop(AGunFX* F,const FVector& P,float R,int32 N,float Size,const FColor& C){for(int32 k=0;k<N;k++){const float A=2*PI*k/N,B=2*PI*(k+1)/N;Line(F,P+FVector(FMath::Cos(A),FMath::Sin(A),0)*R,P+FVector(FMath::Cos(B),FMath::Sin(B),0)*R,Size,C);}}
 static ARunner* Mine(const AHollow* Z){auto PC=Z->GetWorld()->GetFirstPlayerController();return PC?Cast<ARunner>(PC->GetPawn()):nullptr;}
 static double Eye(const AHollow* Z){auto PC=Z->GetWorld()->GetFirstPlayerController();return PC&&PC->PlayerCameraManager?FVector::Dist(PC->PlayerCameraManager->GetCameraLocation(),Z->GetActorLocation()):1e9;}
 static void Shake(const AHollow* Z,float Most,double Range){if(auto R=Mine(Z);R&&!Lit::Calm())R->Trauma=FMath::Max(R->Trauma,Most*FMath::Clamp(float(1.2-FVector::Dist(R->GetActorLocation(),Z->GetActorLocation())/Range),0.f,1.f));}
 // Things to wear, built from flat pieces in the rest pose and hung on one bone: forward, right and up from that bone.
 struct FGear {
  TArray<FVector> P;TArray<int32> I;TArray<FColor> C;
  void Quad(const FVector& A,const FVector& B,const FVector& D,const FVector& E,FColor T){const int32 S=P.Num();P.Append({A,B,D,E});C.Append({T,T,T,T});I.Append({S,S+1,S+2,S,S+2,S+3,S,S+2,S+1,S,S+3,S+2});}
  void Block(const FVector& Mid,const FVector& Size,FColor T){const FVector E=Size*.5;for(int32 a=0;a<3;a++)for(const int32 s:{-1,1}){FVector O(0),U(0),V(0);O[a]=E[a]*s;U[(a+1)%3]=E[(a+1)%3];V[(a+2)%3]=E[(a+2)%3];Quad(Mid+O-U-V,Mid+O+U-V,Mid+O+U+V,Mid+O-U+V,T);}}
  // A bent plate standing around the bone: half as wide as Deep and Wide say, from one angle to another, thinner towards the rim.
  void Plate(float Deep,float Wide,float From,float To,float Low,float High,float Taper,float Thick,FColor T){
   constexpr int32 N=10,K=4;const auto At=[&](int32 i,int32 k,float Out){const float A=FMath::DegreesToRadians(FMath::Lerp(From,To,float(i)/N)),V=float(k)/K,S=1-Taper*FMath::Square(2*V-1);return FVector(FMath::Cos(A)*(Deep+Out)*S,FMath::Sin(A)*(Wide+Out)*S,FMath::Lerp(Low,High,V));};
   for(int32 i=0;i<N;i++)for(int32 k=0;k<K;k++){Quad(At(i,k,Thick),At(i+1,k,Thick),At(i+1,k+1,Thick),At(i,k+1,Thick),T);if(k==0||k==K-1){const int32 e=k?K:0;Quad(At(i,e,0),At(i+1,e,0),At(i+1,e,Thick),At(i,e,Thick),T);}}
   for(const int32 i:{0,N})for(int32 k=0;k<K;k++)Quad(At(i,k,0),At(i,k,Thick),At(i,k+1,Thick),At(i,k+1,0),T);}
  USceneComponent* Hang(AHollow* Z,int32 Slot,const TCHAR* Look,const FVector& Mid){
   const auto Rig=FRig::For(Z->Mesh->GetSkeletalMeshAsset());if(!Rig||P.IsEmpty())return nullptr;const int32 Bone=Rig->Bone[Slot];TArray<FVector> Nor;TArray<FVector2D> Uv;Nor.Init(FVector::UpVector,P.Num());Uv.Init(FVector2D(.5,.5),P.Num());
   for(int32 i=0;i+3<P.Num();i+=4){FVector Q=FVector::CrossProduct(P[i+1]-P[i],P[i+2]-P[i]).GetSafeNormal();if(Q.IsZero())Q=FVector::UpVector;if((Q|(P[i]-Mid))<0)Q=-Q;for(int32 k=0;k<4;k++)Nor[i+k]=Q;}
   auto M=NewObject<UProceduralMeshComponent>(Z);M->CreateMeshSection(0,P,I,Nor,Uv,C,TArray<FProcMeshTangent>(),false);if(auto L=LoadObject<UMaterialInterface>(nullptr,Look))M->SetMaterial(0,L);
   M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetupAttachment(Z->Mesh,Z->Mesh->GetBoneName(Bone));const FTransform& Rest=Rig->Rest[Bone];M->SetRelativeTransform(FTransform(Rig->Face,Rest.GetLocation())*Rest.Inverse());M->RegisterComponent();return M;}
 };
 static constexpr const TCHAR* Solid=TEXT("/Game/Night/M_Base.M_Base");static constexpr const TCHAR* Glow=TEXT("/Game/Night/M_Glow.M_Glow");
#include "BossOperator.inl"
#include "BossPatient.inl"
#include "BossBeast.inl"
 // Whether a mark of the Motorman's may go there. Two never touch: there is always room to run between them, however many there are. And none
 // comes up close in front of someone who is running, whoever it is meant for: what is in the way is seen in time to turn, stop or slide past.
 static bool MarkFits(const AHollow* Z,const FVector& P,double Wide){
  for(const auto& E:Z->Embers)if(FMath::Abs(E.Key.Z-P.Z)<200&&FVector::Dist2D(E.Key,P)<Wide+StrikeWide+MarkLane)return false;
  if(Z->Trick==Charging&&Z->TrickStep%3&&FMath::Abs(Z->TrickAt.Z-P.Z)<200&&FVector::Dist2D(Z->TrickAt,P)<Wide+LeapWide+MarkLane)return false;
  for(TActorIterator<ARunner> R(Z->GetWorld());R;++R){const FVector V=R->GetVelocity()*FVector(1,1,0);const double Fast=V.Size();if(!Up(*R)||Fast<250||FMath::Abs(Sole(*R).Z-P.Z)>200)continue;
   const FVector W=V/Fast,To=(P-R->GetActorLocation())*FVector(1,1,0);const double Along=To|W;if(Along>20&&Along-Wide<FMath::Max(MarkAhead,Fast*.55)&&FMath::Abs(To.X*W.Y-To.Y*W.X)<Wide+60)return false;}
  return true;}
 static void Pace(AField* S,float D);static float PaceLeap(const AField* S,const AHollow* Z){return MotorKit(S,Z->Health*2<Z->Full).Mark+LeapHit;}
 // ---- BossFree.inl: a boss that gets nowhere frees himself
 static bool Free(AHollow* Z,float D,AField* S);static bool FreeSpot(AHollow* Z,AField* S,const ARunner* R,double Near,double Most,bool Hidden,FVector& Out,float& Top);static void JamTest(AField* S,float D);static void WarnTest(AField* S,float D);static void PassTest(AField* S,float D);static bool UpTo(AHollow* Z,const ARunner* R,FVector& Out,float& Top);
 // ---- Elites.inl
 static void EliteTick(AHollow* Z,float D,AField* S);static bool Covered(const AHollow* Z,uint8 Slot,const FVector& Way);static bool Armoured(AHollow* Z,uint8 Slot,const FVector& Way,float Damage);static void Clang(AHollow* Z,uint8 Slot,const FVector& Way);static void EliteDress(AHollow* Z);static void EliteEnd(AHollow* Z,AField* S);static void EliteOut(AHollow* Z);static void EliteStruck(AHollow* Z,ARunner* R,AField* S);
};
// For tests only. 0: he has shot at nobody yet, 1: he has shot at everyone, 2: one burst from overheating, 3: she starts from a jog and may do anything, 4: she is at full speed.
namespace Night {void BossTold(AHollow* Z,uint8 What);bool BeastLow(const AHollow* Z){return FBossKit::Low(Z);}}
void Night::BossTold(AHollow* Z,uint8 What){
 auto& M=FBossKit::Of(Z);if(What<2)for(TActorIterator<ARunner> R(Z->GetWorld());R;++R){auto& K=M.Known.FindOrAdd(*R);K.Shot=What?float(Z->GetWorld()->GetTimeSeconds()):-99;K.Since=Z->GetWorld()->GetTimeSeconds();}
 if(What<2)M.Bursts=0;if(What==2){M.Bursts=FBossKit::GunKit(Z).Bursts-1;for(TActorIterator<ARunner> R(Z->GetWorld());R;++R)M.Known.FindOrAdd(*R).Shot=Z->GetWorld()->GetTimeSeconds();}if(What>2&&Z->Variation==6)FBossKit::BeastTold(Z);if(What==3){M.Chase=M.Open=0;M.Reached=M.Shed=-99;}if(What==4){const auto S=Z->GetWorld()->GetGameState<AField>();M.Chase=(FBossKit::Fours(Z)?FBossKit::BeastRise:FBossKit::HuntRise)*FBossKit::HuntKit(BossLap(S)).Rise;}
}
bool Night::LiesUnder(const ARunner* R){return FBossKit::Floored(FBossKit::Sitter().Get(),R);}
// On the back, looking up at him. Gentle on purpose: the head goes down and comes up again over a third of a second, and never rolls far.
void Night::GroundEyes(ARunner* R,float D,float Half,USceneComponent* Eye,FRotator& Look){
 static float Lies=0;static TWeakObjectPtr<ARunner> Whose;if(Whose.Get()!=R){Whose=R;Lies=0;}const bool On=LiesUnder(R);Lies=FMath::FInterpConstantTo(Lies,On?1.f:0.f,D,On?3.4f:2.2f);if(Lies<=0)return;
 const float K=FMath::SmoothStep(0.f,1.f,Lies);FVector P=Eye->GetRelativeLocation();P.Z=FMath::Lerp(P.Z,double(30-Half),double(K));Eye->SetRelativeLocation(P);static FRotator Up(38,0,0);
 if(auto Z=FBossKit::Sitter().Get();On&&Z){Up=(Z->GetActorLocation()+FVector(0,0,48)-Eye->GetComponentLocation()).Rotation();Up.Pitch=FMath::Clamp(Up.Pitch,12.,48.);}
 Look=FMath::Lerp(Look.Quaternion(),FRotator(Up.Pitch+.3*FMath::Clamp(FRotator::NormalizeAxis(Look.Pitch),-20.,20.),Up.Yaw,Lit::Calm()?0:9).Quaternion(),double(K)).GetNormalized().Rotator();
}
uint8 Night::BossState(const AHollow* Z,const ARunner* Who){
 if(!Z||Z->Kind!=Titan)return 0;if(FBossKit::Soldiers(Z)){const int32 Hand=int32(Z->Grip.Y);if(Hand==FBossKit::HandOver)return FBossKit::Floored(Z,Who)?5:11;if(Hand==FBossKit::HandOpen)return 9;if(Hand==FBossKit::HandLunge)return 12;if(Hand>=FBossKit::HandJab&&Hand<=FBossKit::HandButt)return 10;}
 if(Z->Variation==3)return Z->Stance==GunHot?3:Z->Trick==Raging&&Z->Stance!=GunWide?2:Z->Stance==GunSeeks||Z->Stance==GunLocks?1:0;
 if(Z->Variation==6)return Z->Stance==HuntOpen?7:Z->Stance==HuntReaches?4:Z->Stance==HuntHolds?FBossKit::Holding(Z,Who)?5:6:Z->Stance==HuntLeaps?8:0;return 0;
}
// -BossPace: how a fight feels in numbers. One survivor runs from place to place over open floor at a sprint while the boss does what he
// likes, for -PaceFor seconds in each half of the fight, on each lap in -PaceLaps, on difficulty -PaceHard. With -PaceDodge the runner turns off
// the marks ahead and jumps the rings, as a player would. Add -UseFixedTimeStep -FPS=60 to have it run faster than the clock.
// -PaceShots looks at the Motorman all the time and takes pictures while a high ring is out.
namespace Night {void BossPace(AField* S,float D);}
void Night::BossPace(AField* S,float D){FBossKit::Pace(S,D);}
// The Motorman's numbers against each other: at the same meeting Recruit is never harder than Normal, no meeting is easier than the one before,
// and there are never more than three of anything.
static int32 KitsWrong(){
 int32 Wrong=0;const auto Say=[&](bool Good,const FString& What){Wrong+=!Good;UE_LOG(LogTemp,Display,TEXT("BOSS %s %s"),Good?TEXT("PASS"):TEXT("FAIL"),*What);};
 const auto Softer=[](const FMotorKit& A,const FMotorKit& B){return A.Fans<=B.Fans&&A.Rings<=B.Rings&&A.Leaps<=B.Leaps&&A.Falls<=B.Falls&&A.Calls<=B.Calls&&A.Rest>=B.Rest&&A.Out>=B.Out&&A.Wait>=B.Wait&&A.Beat>=B.Beat&&A.Mark>=B.Mark&&A.Gap>=B.Gap&&A.Hurry<=B.Hurry&&(A.Every==0||(B.Every>0&&A.Every>=B.Every))&&A.Joins<=B.Joins&&A.Rushes<=B.Rushes;};
 for(int32 Lap=0;Lap<4;Lap++)for(const bool Late:{false,true}){
  const FMotorKit A=MotorKit(Lap,0,Late),B=MotorKit(Lap,1,Late);const FString Where=FString::Printf(TEXT("lap %d %s half"),Lap,Late?TEXT("second"):TEXT("first"));
  Say(Softer(A,B)&&A.Rest>B.Rest,TEXT("Recruit is easier than Normal, ")+Where);
  if(Lap)for(int32 h=0;h<2;h++){const FMotorKit C=MotorKit(Lap-1,h,Late),E=MotorKit(Lap,h,Late);Say(Softer(C,E)&&C.Rest>E.Rest,FString::Printf(TEXT("%s is harder than the lap before, %s"),h?TEXT("Normal"):TEXT("Recruit"),*Where));}}
 for(int32 Lap=0;Lap<4;Lap++)for(int32 h=0;h<4;h++)for(const bool Late:{false,true}){const FMotorKit B=MotorKit(Lap,h,Late);
  Say(B.Fans<=3&&B.Rings<=3&&B.Leaps<=3&&B.Beat>B.Wait,FString::Printf(TEXT("lap %d difficulty %d, %s half, is never more than three at a time"),Lap,h,Late?TEXT("second"):TEXT("first")));}
 return Wrong;
}
void FBossKit::Pace(AField* S,float D){
 struct FLive {FVector P;double Wide;float Lands,Born;};struct FSum {int32 Moves=0,Hits=0,Marks=0,Most=0,Over=0,Inside=0,Doomed=0,Harm=0,Blows=0;double Mean=0,Close=1e9,Ahead=1e9;float Time=0,Free=0,Open=0,Calm=0;};
 static FSum N;static TArray<FLive> Live;static TArray<TPair<FVector,float>> Had;static int32 Leg=-1,Step=0,Hard=0,Bad=0;static uint8 Trick=0;static bool Blow=false,Ready=false,Dodge=false;static float At=0,For=40,GoalFor=0,Still=0;static FVector Goal=FVector::ZeroVector;static TArray<int32> Laps;
 ARunner* P=nullptr;for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(R->GetController()){P=*R;break;}auto Nav=S->TownNav.Get();if(!P||!Nav||Leg>=1000)return;At+=D;const float Now=S->GetWorld()->GetTimeSeconds();
 if(Leg<0){if(At<3)return;FParse::Value(FCommandLine::Get(),TEXT("PaceFor="),For);FParse::Value(FCommandLine::Get(),TEXT("PaceHard="),Hard);Dodge=FParse::Param(FCommandLine::Get(),TEXT("PaceDodge"));FString T=TEXT("0");FParse::Value(FCommandLine::Get(),TEXT("PaceLaps="),T,false);TArray<FString> Q;T.ParseIntoArray(Q,TEXT(","));for(auto& X:Q)Laps.Add(FCString::Atoi(*X));
  Bad+=KitsWrong();S->Marathon=true;S->Difficulty=Hard;S->Wave=4;S->Phase=0;S->Next();S->BossIn=1;Leg=0;At=0;BossTestLap=Laps[0];return;}
 S->Seed=FMath::Max(S->Seed,S->HordeTarget());S->Owed.Reset();S->Extra=0;P->Immunity=0;N.Harm+=100-P->Life;P->Life=100;
 auto Z=S->Chief.Get();TArray<AHollow*> Out;for(TActorIterator<AHollow> O(S->GetWorld());O;++O)if(*O!=Z&&(O->Kind!=Titan||IsValid(Z))&&O->Health>0)Out.Add(*O);for(auto O:Out)O->Destroy();if(!IsValid(Z)||Z->Health<=0)return;
 const bool Late=Leg%2!=0;const int32 Lap=Laps[Leg/2];Z->Health=FMath::RoundToInt(Z->Full*(Late?.45f:.9f));if(!Ready){Ready=true;N=FSum();Live.Reset();Had=Z->Embers;Trick=Z->Trick;Step=Z->TrickStep;At=0;}
 if(At<3)N=FSum(); // let him get to them first
 // ---- the runner
 const FVector Foot=Sole(P),V=P->GetVelocity()*FVector(1,1,0);const double Fast=V.Size();Still=Fast<150?Still+D:0;
 if((GoalFor-=D)<=0||FVector::Dist2D(Foot,Goal)<120||Still>.4f){
  double Best=-1e9;Still=0;GoalFor=5;for(int32 i=0;i<160&&Nav->Nodes.Num();i++){const FVector Q=Nav->Point(FMath::RandHelper(Nav->Nodes.Num()));const double G=FVector::Dist2D(Q,Foot);if(G<350||G>2600||FMath::Abs(Q.Z-Foot.Z)>300||!Nav->Sight(Foot,Q))continue;
   const double Score=FMath::Min(G,1600.)+.35*FMath::PointDistToSegment(Z->GetActorLocation(),Foot,Q)+(V.GetSafeNormal()|(Q-Foot).GetSafeNormal2D())*250+Any(0,500);if(Score>Best){Best=Score;Goal=Q;}}}
 FVector Way=(Goal-Foot).GetSafeNormal2D();
 if(Dodge){
  for(const auto& L:Live){const FVector To=(L.P-Foot)*FVector(1,1,0);const double Along=To|Way,Off=To.X*Way.Y-To.Y*Way.X;if(Now-L.Born<.25f||Along<-L.Wide||Along>L.Wide+500||FMath::Abs(Off)>L.Wide+50)continue; // a quarter of a second to see it
   const FVector Side(-Way.Y,Way.X,0);Way=To.Size()<L.Wide?(-To).GetSafeNormal():(Way*.5+Side*(Off>0?1:-1)).GetSafeNormal();break;}
  if(Z->Variation==4&&Z->Trick==Slamming)for(int32 k=0;k<8;k++){const double G=FVector::Dist2D(Foot,Z->GetActorLocation());const float In=float(Z->TrickFor-1-RingTime(k)-G/RingPace+.34);if(k>=MotorKit(S,Late).Rings)break;if(RingHigh(Lap,Late,k)){static bool Low=false;const bool Want=In>=-.1f&&In<.5f;if(Want!=Low){Low=Want;if(auto PC=Cast<APlayerController>(P->GetController()))PC->InputKey(FInputKeyEventArgs::CreateSimulated(Lit::Key(Lit::Crouching),Low?IE_Pressed:IE_Released,Low?1.f:0.f));}if(Want)break;}
   else if(In>=0&&In<.06f&&P->GetCharacterMovement()->IsMovingOnGround()&&G<RingMost)P->LaunchCharacter(FVector(0,0,730),false,true);}}
 P->GetCharacterMovement()->MaxWalkSpeed=IsPinned(P)?1:P->Shaken>0?385:700;P->AddMovementInput(Way,1);
 static const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("PaceShots"));if(Shots)if(auto PC=Cast<APlayerController>(P->GetController())){
  static int32 Frame=0,Taken=0;PC->SetControlRotation((Z->GetActorLocation()-P->Eye->GetComponentLocation()).Rotation());bool High=false;
  if(Z->Variation==4&&Z->Trick==Slamming)for(int32 k=0;k<MotorKit(S,Late).Rings;k++){const float In=Z->TrickFor-1-RingTime(k);High|=RingHigh(Lap,Late,k)&&In>-.4f&&In<.9f;}if(High&&++Frame%6==0&&Taken<16){Taken++;PC->ConsoleCommand(TEXT("shot"));}}
 // ---- what is coming down
 const auto Told=[&](const FVector& At_,double Wide,float Lands){N.Marks++;for(const auto& L:Live){const double G=FVector::Dist2D(L.P,At_);if(FMath::Abs(L.P.Z-At_.Z)<150){N.Close=FMath::Min(N.Close,G);N.Over+=G<L.Wide+Wide;}}
  if(Fast>300){const FVector W=V/Fast,To=(At_-Foot)*FVector(1,1,0);const double Along=To|W,Off=FMath::Abs(To.X*W.Y-To.Y*W.X),Edge=Along-Wide,Then=Fast*(Lands-Now);
   if(Along>0&&Off<Wide+35&&FMath::Abs(At_.Z-Foot.Z)<150){N.Ahead=FMath::Min(N.Ahead,Edge);N.Inside+=Edge<MarkAhead-20&&Along>20;}N.Doomed+=Off<Wide&&FMath::Abs(Along-Then)<Wide;}
  Live.Add({At_,Wide,Lands,Now});};
 Live.RemoveAll([&](const FLive& L){return Now>=L.Lands;});
 for(const auto& E:Z->Embers)if(!Had.Contains(E))Told(E.Key,Z->Variation==4?StrikeWide:125,E.Value);Had=Z->Embers;
 if(Z->Trick!=Trick){Trick=Z->Trick;Step=0;if(Trick)N.Moves++;}
 if(Z->TrickStep>Step){if(Z->Variation==4&&Trick==Charging){if(Z->TrickStep%3==1){N.Hits++;Told(Z->TrickAt,LeapWide,Now+PaceLeap(S,Z));}}else if(!(Z->Variation==4&&Trick==Volleying))N.Hits+=Z->TrickStep-Step;Step=Z->TrickStep;}
 const bool Swings=Z->Mood==Striking;if(Swings&&!Blow)N.Blows++;Blow=Swings;
 // ---- time to shoot: he is in sight, nothing of his is under way or about to land close by, and he is not in reach (quiet is the same without the sight). Open: he takes more as well.
 const double Gap=FVector::Dist(P->GetActorLocation(),Z->GetActorLocation());const bool Weak=Z->Mood==Staggered||(Z->Variation==3&&Z->Stance==GunHot)||(Z->Variation==6&&Z->Stance==HuntOpen),Seen=Gap<3500&&Plain(S->GetWorld(),Z->GetActorLocation()+FVector(0,0,60),P);
 const bool Near=Live.ContainsByPredicate([&](const FLive& L){return FVector::Dist2D(L.P,Foot)<L.Wide+250;});const bool Calm=!Near&&(Weak||(Gap>330&&(Z->Variation==3?Z->Stance==GunMoves||Z->Stance==GunWide:!Z->Trick)));N.Calm+=Calm?D:0;N.Free+=Seen&&Calm?D:0;N.Open+=Seen&&Weak?D:0;N.Time+=D;N.Mean+=Live.Num()*D;N.Most=FMath::Max(N.Most,Live.Num());
 if(At<For+3)return;
 const float M=60/FMath::Max(1.f,N.Time);
 UE_LOG(LogTemp,Display,TEXT("PACE map %d hard %d lap %d %s: moves %.1f hits %.1f marks %.1f a minute, live most %d mean %.2f, overlaps %d closest %.0f, ahead nearest %.0f inside %d would hit %d, quiet %.0f in sight %.0f open %.0f s a minute, harm %.0f blows %.1f a minute"),Z->Variation,Hard,Lap,Late?TEXT("second"):TEXT("first"),N.Moves*M,N.Hits*M,N.Marks*M,N.Most,N.Mean/N.Time,N.Over,N.Close>1e8?-1.:N.Close,N.Ahead>1e8?-1.:N.Ahead,N.Inside,N.Doomed,N.Calm*M,N.Free*M,N.Open*M,N.Harm*M,N.Blows*M);
 if(!Late)UE_LOG(LogTemp,Display,TEXT("PACE health %d on map %d hard %d lap %d"),Z->Full,Z->Variation,Hard,Lap);
 // On Recruit the Motorman's marks never touch and never come up under the feet of someone running. From Normal up they may, as they always could,
 // and the Foreman's fire is a trail, so neither is judged.
 if(Z->Variation==4&&!Hard){const bool Good=!N.Over&&!N.Inside;Bad+=!Good;UE_LOG(LogTemp,Display,TEXT("BOSS %s lap %d %s half: no two marks touch, none inside %.0f ahead of a runner"),Good?TEXT("PASS"):TEXT("FAIL"),Lap,Late?TEXT("second"):TEXT("first"),MarkAhead);}
 Leg++;Ready=false;if(Leg>=Laps.Num()*2){UE_LOG(LogTemp,Display,TEXT("PACE done, %d failed"),Bad);Leg=1000;if(auto PC=Cast<APlayerController>(P->GetController()))PC->ConsoleCommand(TEXT("quit"));return;}
 BossTestLap=Laps[Leg/2];if(!(Leg%2))S->Withdraw(Z); // a fresh one for the next lap
}
