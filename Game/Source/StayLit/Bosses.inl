// The boss of each district. Included by Infected.cpp after Specials.inl.
// One kind, Titan, whose Variation is the district it was made for: 6 PATIENT ZERO, 5 THE FOREMAN, 3 THE OPERATOR, 4 THE MOTORMAN.
// Between moves it walks, climbs and strikes like any other infected (Act). A move takes over until it ends.
//          first            second            third
//   5      Raging furnace   Volleying: fire   Slamming: a wall of fire
// The Operator (3) and Patient Zero (6) run on their own: BossOperator.inl and BossPatient.inl, with what they share in BossKit.inl.
// A boss met again in the same match has changed, see Night::BossLap. The Motorman (violet) brings strikes down from the start. The Foreman
// (red) is angry from the start: a shorter furnace, two walls, and fire that follows while he does something else. How much each of them does
// at which meeting is in MotorKit and the functions below it, and for the other two at the top of their own files.
// The Motorman (4) has five: Raging, current in a fan along the floor, then again through the gaps. Slamming, rings to jump.
// Charging, he turns to current and comes back right beside you. Volleying, strikes from above. Calling, the lights go and more come.
// He runs, he hits fast, and below half health strikes follow you between his moves. Rings and leaps leave him shorted out for a moment, and
// the first time he is met on Recruit so does everything else. On Recruit marks also never touch each other or come up right in front of a runner, see MarkFits.
// Every one of them is shown before it lands, and every one can be stepped out of or jumped.
// The Foreman (5) throws nothing and never charges. He is a fire you have to place yourself around.
// Raging, the furnace: he plants himself and stokes for four seconds, then burns every survivor he can see. Get something solid in
// between, or take StokeShare of his health off him in that time and it breaks: he is left cold, and hurt more by everything.
// Volleying, following fire: one survivor is marked, and the floor goes up wherever they were a moment before. They choose where it goes.
// Slamming, the fire line: a wall of fire too high to jump runs out over the floor with gaps in it, shown on the floor beforehand.
// Below half health he stokes faster, sends two walls with the gap moved, and goes on to the next move while the fire still follows.
static constexpr float ArcStep=150,ArcPace=2200,ArcWide=72,ArcLock=.45f,ArcFan=30,RingMost=1050,LeapHit=.22f,LeapWide=230,StrikeWide=165;static constexpr int32 ArcMost=12;
// When each fan runs and each ring leaves, in seconds after the warning. They come in pairs with a breath between.
static float ArcTime(int32 k,bool Late){return k*(Late?.8f:.9f)+(k/2)*.6f;}
static int32 ArcProngs(int32 k){return k%2?4:3;}
static FVector ArcWay(const FVector& Mid,int32 k,int32 Prong){return FRotator(0,ArcFan*(Prong-(ArcProngs(k)-1)*.5f),0).RotateVector(Mid);}
// Where the current runs from here: floor points one step apart, up to the first wall or drop. The same on every machine.
static void ArcLine(const AActor* From,FVector P,const FVector& Way,TArray<FVector>& Out){
 const FCollisionObjectQueryParams Solid(ECC_WorldStatic);const UWorld* W=From->GetWorld();FHitResult H;Out.Reset();Out.Add(P);
 for(int32 i=0;i<ArcMost;i++){
  FVector Next=P+Way*ArcStep;const bool Wall=W->LineTraceSingleByObjectType(H,P+FVector(0,0,75),Next+FVector(0,0,75),Solid);
  if(Wall){if(H.Distance<20)break;Next=P+Way*(H.Distance-4);} // right up to it, so nobody is safe with their back to a wall
  if(!W->LineTraceSingleByObjectType(H,Next+FVector(0,0,75),Next-FVector(0,0,260),Solid))break;
  P=H.ImpactPoint;Out.Add(P);if(Wall)break;}
}
static float ArcSpread(const FVector& A,const FVector& B){return FMath::Max(A.Z,B.Z)<-80?ArcWide*1.5f:ArcWide;} // rails carry it sideways
// How far along one of those lines something is, and the floor there. False past its end, which is a wall or a drop.
static bool ArcAt(const TArray<FVector>& Line,double Far,FVector& Out){
 for(int32 i=1;i<Line.Num();i++){const double Long=FVector::Dist2D(Line[i-1],Line[i]);if(Far<=Long){Out=FMath::Lerp(Line[i-1],Line[i],Far/FMath::Max(1.,Long));return true;}Far-=Long;}return false;
}
static constexpr float TitanHarm[]={.7f,1,1.25f,1.55f};
static constexpr float StokeTime=4,StokeLate=3.2f,StokeReach=2800,WallWait=1.15f,WallPace=800,WallNext=1.7f,GapHalf=115,FireWait=.8f,FireBeat=.42f;static constexpr int32 WallHalf=55;
// The Foreman's walls are told by Grip, which every machine has and only the train uses otherwise: X is the way they go in whole degrees,
// plus a thousand for each degree between one gap and the next. Y and Z are where a gap is in the first wall and in the second, from there.
static bool InGap(const FVector& From,const FVector& Told,int32 Wall,const FVector& P,double Spare=0){
 const int32 Packed=int32(Told.X),Base=Packed%1000,Every=FMath::Max(20,Packed/1000);const FVector To=(P-From)*FVector(1,1,0);
 for(int32 n=-5;n<=5;n++){const double A=(Wall%2?Told.Z:Told.Y)+n*Every;if(FMath::Abs(A)>WallHalf+5)continue;const FVector Way=FRotator(0,Base+A,0).Vector();if((To|Way)>0&&FMath::Abs(To.X*Way.Y-To.Y*Way.X)<GapHalf+Spare)return true;}
 return false;
}
// Whether the furnace reaches someone. Anything solid in front of the chest or the head is cover.
static bool FireSees(const AHollow* Z,const ARunner* R){
 const FVector From=Z->GetActorLocation()+FVector(0,0,45),To=R->GetActorLocation();if(FVector::DistSquared(From,To)>FMath::Square(double(StokeReach)))return false;
 FHitResult H;for(const double Up:{0.,R->bIsCrouched?20.:50.})if(Z->GetWorld()->LineTraceSingleByObjectType(H,From,To+FVector(0,0,Up),FCollisionObjectQueryParams(ECC_WorldStatic)))return false;return true;
}
namespace Night {
FString BossSound(const TCHAR* Name,int32 Takes,const TCHAR* Else); // in Hazards.inl
int32 BossMoves(int32 Map){return Map==4||Map==3?5:3;}
uint8 BossMove(int32 Map,int32 Turn){
 static const uint8 Foreman[3]={Raging,Volleying,Slamming},Patient[3]={Charging,Slamming,Raging},Motor[5]={Raging,Slamming,Charging,Volleying,Calling},Gunner[5]={Volleying,Raging,Charging,Slamming,Calling};
 return Map==4?Motor[Turn%5]:Map==3?Gunner[Turn%5]:Map==6?Patient[Turn%3]:Foreman[Turn%3];
}
}
// ---- how much each boss may do
// Lap: how often this one was met before. Hard: the difficulty, 0 to 3. Late: below half his health. Worked out alike on every machine, since
// the picture and the damage both follow it. Coming back they attack more often and in less time, and from the third
// meeting on attacks run into each other and new ones join in. Nobody gets more health for it. The first meeting with the Foreman, the Operator
// and Patient Zero is the same as it has always been, on every difficulty.
namespace Night {int32 BossLap(const AField* S);}
struct FMotorKit { // the Motorman
 int32 Fans=2,Rings=2,Leaps=2,Falls=4,Calls=6; // Falls: rounds of strikes from above. Calls: how many infected he brings
 float Rest=1,Out=1.5f,Wait=.9f,Beat=.5f,Every=0,Mark=.5f,Gap=.95f,Hurry=1.4f; // Rest: a share of the pause after each attack. In seconds: shorted out, from a mark to its strike, between two rounds, between strikes while he runs (0: none), a leap is shown for, from leap to leap
 bool Quick=false,Cuts=false,Joins=false,Rushes=false; // the pairs come faster, strikes also wait ahead of a runner, a leap runs into rings, strikes run into a fan
 bool Fair=false,Breaks=false; // marks keep clear of each other and of a runner's way, and he waits until the last of them is down; every attack leaves him shorted out
};
static constexpr float MotorHarm[]={.5f,.7f,1.1f,1.55f}; // his own, a step below TitanHarm: he is the first boss anyone meets on the line. His health is in ChiefFullHealth
static FMotorKit MotorKit(int32 Lap,int32 Hard,bool Late){
 const int32 n=FMath::Clamp(Lap,0,3);FMotorKit K;K.Fair=Hard<=0;
 if(K.Fair){ // Recruit has a gentler fight of its own, which at every meeting stays below what the others get
  static const int32 Fans[][2]={{1,2},{2,3},{3,4},{3,4}},Rings[][2]={{1,2},{2,3},{2,4},{3,4}},Leaps[][2]={{1,2},{2,3},{2,4},{3,4}},Falls[][2]={{3,4},{4,5},{4,5},{4,6}},Calls[][2]={{3,4},{5,6},{6,7},{7,8}};
  static const float Rest[]={1.7f,1.25f,1.05f,.88f},Out[]={2.1f,1.7f,1.5f,1.35f},Wait[]={1.3f,1.1f,1.f,.95f},Beat[]={1.f,.7f,.6f,.52f},Every[][2]={{0,7.5f},{7.5f,5.2f},{6.3f,4.6f},{5.5f,4.f}},Mark[]={.9f,.65f,.58f,.54f},Gap[]={1.6f,1.2f,1.08f,1.f},Hurry[]={1.12f,1.25f,1.33f,1.38f};
  K.Fans=Fans[n][Late];K.Rings=Rings[n][Late];K.Leaps=Leaps[n][Late];K.Falls=Falls[n][Late];K.Calls=Calls[n][Late];K.Rest=Rest[n]*(Late?.8f:1.f);K.Out=Out[n];K.Wait=Wait[n];K.Beat=Beat[n]*(Late?.9f:1.f);K.Every=Every[n][Late];K.Mark=Mark[n];K.Gap=Gap[n];K.Hurry=Hurry[n];K.Cuts=n>0;K.Joins=n>2;K.Quick=Late&&n>2;K.Breaks=!n;return K;}
 // Normal and up: one fight, told apart by how hard he hits and how much he takes. Its first meeting is what Recruit was until v0.31.0.
 static const int32 Fans[][2]={{2,4},{2,4},{3,4},{4,4}},Rings[][2]={{2,4},{2,4},{3,4},{4,5}},Leaps[][2]={{2,4},{2,4},{3,4},{4,5}},Falls[][2]={{4,6},{4,6},{4,6},{5,7}},Calls[][2]={{6,8},{6,8},{7,9},{8,10}};
 static const float Rest[]={1,.92f,.8f,.66f},Out[]={1.5f,1.4f,1.25f,1.1f},Wait[]={.9f,.9f,.87f,.85f},Beat[][2]={{.5f,.42f},{.5f,.42f},{.47f,.4f},{.44f,.38f}},Every[][2]={{0,3.9f},{5.85f,3.7f},{5.f,3.3f},{4.2f,2.9f}};
 K.Fans=Fans[n][Late];K.Rings=Rings[n][Late];K.Leaps=Leaps[n][Late];K.Falls=Falls[n][Late];K.Calls=Calls[n][Late];K.Rest=Rest[n]*(Late?.62f:1.f);K.Out=Out[n];K.Wait=Wait[n];K.Beat=Beat[n][Late];K.Every=Every[n][Late];K.Quick=Late;K.Cuts=true;K.Joins=n>1;K.Rushes=n>2;return K;
}
static FMotorKit MotorKit(const AField* S,bool Late){return MotorKit(BossLap(S),S?S->Difficulty:1,Late);}
// Met again, some of his rings run at chest height: those catch whoever stands or jumps, and pass over a slide or a crouch.
static bool RingHigh(int32 Lap,bool Late,int32 k){return Lap>=3?k==1||k==2||k==4:Lap==2?k%2==1:Lap==1&&Late&&k==3;}
static bool RingMissed(const ARunner* R,bool High){const bool Air=R->GetCharacterMovement()->IsFalling();return High?R->bIsCrouched&&!Air:Air;}
static constexpr double MarkAhead=400,MarkLane=90; // on Recruit: no mark comes up nearer than this in front of someone running, and between any two there is room to run through
// What the Foreman's pauses are multiplied by.
static float BossEase(int32 Lap){return Lap>=3?.65f:Lap==2?.8f:1.f;}
static int32 FireWalls(int32 Lap,bool Angry){return !Angry?1:Lap>=2?3:2;}
static float WallGap(int32 Lap){return Lap>=3?1.45f:WallNext;}
namespace Night {int32 BossTimes(const AField* S,const AHollow* Z);bool BossHigh(const AField* S,const AHollow* Z,int32 k);} // for -BossTest and the screen
// Seconds of warning before a move does anything.
static float TitanWarning(int32 Map,uint8 Move,bool Angry,int32 Lap,float Leap){
 if(Map==5)return Move==Raging?(!Angry?StokeTime:Lap>=3?2.6f:Lap==2?2.9f:StokeLate):Move==Slamming?WallWait:.8f;
 return Move==Raging?.95f:Move==Slamming?1.f:Move==Charging?Leap:Move==Volleying?.7f:1.2f;
}
#include "BossKit.inl"
int32 Night::BossTimes(const AField* S,const AHollow* Z){const FMotorKit K=MotorKit(S,Z->Health*2<Z->Full);return Z->Trick==Raging?K.Fans:Z->Trick==Slamming?K.Rings:Z->Trick==Charging?K.Leaps:0;}
bool Night::BossHigh(const AField* S,const AHollow* Z,int32 k){const bool Late=Z->Health*2<Z->Full;if(k>=0)return RingHigh(BossLap(S),Late,k);for(int32 i=MotorKit(S,Late).Rings-1;i>=0;i--)if(RingHigh(BossLap(S),Late,i))return true;return false;}
// The Motorman's strikes. The mark goes out at once and the current comes down on it later, whatever he is doing by then.
void AHollow::CallDown(const FVector& At,float Wait,AField* S){
 FHitResult Floor;if(!GetWorld()->LineTraceSingleByObjectType(Floor,At+FVector(0,0,70),At-FVector(0,0,400),FCollisionObjectQueryParams(ECC_WorldStatic)))return;
 const FVector P=Floor.ImpactPoint;const float Lands=float(GetWorld()->GetTimeSeconds())+Wait;
 if(MotorKit(S,Health*2<Full).Fair){if(!FBossKit::MarkFits(this,P,StrikeWide))return;}
 // Survivors standing together share a mark instead of each bringing one down on all of them.
 else for(const auto& E:Embers)if(FMath::Abs(E.Value-Lands)<.3f&&FVector::DistSquared(E.Key,P)<FMath::Square(170.))return;
 Embers.Add({P,Lands});S->Effect(FxMark,P,P+FVector(0,0,Wait*100),StrikeWide);
}
void AHollow::StepStrikes(AField* S){
 const float Now=GetWorld()->GetTimeSeconds();
 for(int32 i=Embers.Num()-1;i>=0;i--){
  if(Now<Embers[i].Value)continue;const FVector P=Embers[i].Key;Embers.RemoveAt(i);S->Effect(FxStrike,P,P,StrikeWide);
  TArray<ARunner*> All;for(TActorIterator<ARunner> R(GetWorld());R;++R)All.Add(*R);
  for(auto R:All)if(R->Life>0&&R->Immunity<=0&&R->GetController()&&FVector::Dist2D(R->GetActorLocation(),P)<StrikeWide&&FMath::Abs(R->GetActorLocation().Z-90-P.Z)<150&&Now-Burnt.FindRef(&*R,-9.f)>.35f&&!GetWorld()->LineTraceTestByObjectType(P+FVector(0,0,60),R->GetActorLocation(),FCollisionObjectQueryParams(ECC_WorldStatic))){Burnt.Add(&*R,Now);R->Hurt(FMath::RoundToInt(26*MotorHarm[FMath::Clamp(S->Difficulty,0,3)]),P);}
 }
}
bool AHollow::TitanStep(float D,AField* S){
 if(Variation==3)return FBossKit::OperatorStep(this,D,S);if(Variation==6)return FBossKit::PatientStep(this,D,S);const int32 Lap=BossLap(S);const bool Again=Lap>0;
 const bool Late=Health*2<Full;const int32 Map=Variation;const FMotorKit Kit=MotorKit(S,Late);const float Ease=BossEase(Lap);const float Skill=(Map==4?MotorHarm:TitanHarm)[FMath::Clamp(S->Difficulty,0,3)];auto Hunted=Cast<ARunner>(Prey.Get());const FVector Pos=GetActorLocation();
 if(Late&&!Wrath){
  Wrath=true;Pace*=Map==4?Kit.Hurry:1.4f;TrickCool=.6f;S->Effect(FxScream,Pos+FVector(0,0,90),Pos,900);UE_LOG(LogTemp,Display,TEXT("BOSS second phase with %d of %d"),Health,Full);
 }
 const auto End=[&](float Rest){Trick=NoTrick;TrickFor=0;TrickStep=0;TrickCool=Rest*(Map==4?Kit.Rest:Ease*(Late?.62f:1.f));Struck=false;Stuck=0;Steer=0;}; // the Motorman's are shares of his own pause
 const auto Shorts=[&](float For){Shock=0;Become(Staggered,For);UE_LOG(LogTemp,Display,TEXT("BOSS shorts out"));ForceNetUpdate();};
 // A fair strike on someone: 0 where they are, 1 where they will be if they run straight on, 2 somewhere beside them.
 const auto Strike=[&](const ARunner* R,int32 How){
  const FVector Q=FBossKit::Sole(R)+FVector(0,0,30),V=R->GetVelocity()*FVector(1,1,0);FVector P=Q;if(How==1){if(V.SizeSquared()<FMath::Square(300.))return false;P=Q+V*Kit.Wait;}
  for(int32 i=0;i<(How==2?10:1);i++){if(How==2)P=Q+FRotator(0,FMath::FRandRange(0.f,360.f),0).Vector()*FMath::FRandRange(260.f,520.f);if(FBossKit::MarkFits(this,P,StrikeWide)){CallDown(P,Kit.Wait,S);return true;}}return false;};
 if(Map==4){ // angry, he brings it down on them while he is still running. The first time on Recruit it is only one of them, otherwise each
  StepStrikes(S);if(Kit.Every>0&&Mood>=Hunting&&Mood!=Staggered&&(!Trick||(Lap>1&&Trick==Calling))&&(NextStrike-=D)<=0){
   NextStrike=Kit.Every*FMath::FRandRange(.82f,1.18f);TArray<ARunner*> All;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->GetController()&&FVector::Dist(R->GetActorLocation(),Pos)<4000)All.Add(*R);
   if(Kit.Fair&&!Lap&&All.Num()>1){auto One=All[FMath::RandHelper(All.Num())];All.Reset();All.Add(One);}for(auto R:All)if(!Kit.Fair)CallDown(R->GetActorLocation()-FVector(0,0,60)+R->GetVelocity()*FVector(1,1,0)*.35,Kit.Wait,S);else if(!Kit.Cuts||FMath::RandBool()||!Strike(R,1))Strike(R,0);}
 }
 const auto Flame=[&](const FVector& At,float Left,float Radius){AField::FAcid A;A.P=At;A.Left=Left;A.Radius=Radius;A.Harm=FMath::Max(1,FMath::RoundToInt(5*Skill));S->Acids.Add(A);S->Effect(FxFire,At,At+FVector(0,0,Left),Radius);};
 if(Map==5){ // the following fire goes on by itself. Burnt holds who it follows and until when, Embers each spot and when it goes up.
  const float Now=GetWorld()->GetTimeSeconds();FHitResult H;const FCollisionObjectQueryParams Solid(ECC_WorldStatic);
  const auto Under=[&](const FVector& P){return GetWorld()->LineTraceTestByObjectType(P+FVector(0,0,40),P+FVector(0,0,450),Solid);}; // smaller and shorter indoors, where there is less floor to run to
  if(Mood==Staggered)Burnt.Reset();
  for(int32 i=Embers.Num()-1;i>=0;i--){
   if(Now<Embers[i].Value)continue;const FVector P=Embers[i].Key;Embers.RemoveAt(i);const bool In=Under(P);const float Wide=In?95:125;Flame(P,In?3:5,Wide);
   TArray<ARunner*> All;for(TActorIterator<ARunner> R(GetWorld());R;++R)All.Add(*R);
   for(auto R:All)if(R->Life>0&&R->Immunity<=0&&R->GetController()&&FVector::Dist2D(R->GetActorLocation(),P)<Wide&&FMath::Abs(R->GetActorLocation().Z-90-P.Z)<90){R->Hurt(FMath::RoundToInt(14*Skill),P);UE_LOG(LogTemp,Display,TEXT("BOSS following fire caught one"));}
  }
  if(Burnt.Num()&&(NextStrike-=D)<=0){
   NextStrike=FireBeat;bool Follows=false;
   for(TActorIterator<ARunner> R(GetWorld());R;++R){
    if(Burnt.FindRef(*R,-9.f)<Now||R->Life<=0||!R->GetController())continue;Follows=true;const FVector Q=R->GetActorLocation();
    if(!GetWorld()->LineTraceSingleByObjectType(H,Q,Q-FVector(0,0,400),Solid)||H.ImpactNormal.Z<.6)continue;const FVector P=H.ImpactPoint;
    // Nothing new where it already burns or is about to.
    if(Embers.ContainsByPredicate([&](const TPair<FVector,float>& E){return FVector::DistSquared(E.Key,P)<FMath::Square(90.);})||S->Acids.ContainsByPredicate([&](const AField::FAcid& A){return FVector::DistSquared(A.P,P)<FMath::Square(90.);}))continue;
    Embers.Add({P,Now+FireWait});S->Effect(FxMark,P,P+FVector(0,0,FireWait*100),Under(P)?-95:-125);}
   if(!Follows)Burnt.Reset();
  }
 }
 if(Climbing||Mood==Staggered||Mood==Rising){if(Trick)End(2);return false;}
 if(!Trick){
  if((TrickCool-=D)>0||Mood!=Hunting||Fall!=0||Ledge||!Hunted||Hunted->Life<=0||(Map==4&&Kit.Fair&&Lap<3&&Embers.Num()))return false; // nothing new while the last of it is still coming down
  const FVector To=Hunted->GetActorLocation()-Pos;const double Gap=To.Size2D(),High=FMath::Abs(To.Z);const bool View=Sees(Hunted);
  const auto Open=[&]{return View&&High<150&&(!S->TownNav.IsValid()||S->TownNav->Sight(Feet(),Hunted->GetActorLocation()-FVector(0,0,Hunted->GetCapsuleComponent()->GetScaledCapsuleHalfHeight())));};
  // Where the gaps in his walls go: beside the one he hunts, on floor they can run to. The second wall has its gap on their other side.
  const auto Gaps=[&]{
   const FVector Mine=Feet(),Theirs=Hunted->GetActorLocation()-FVector(0,0,Hunted->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());auto Nav=S->TownNav.Get();
   const int32 Base=(int32(FMath::RoundToInt((Theirs-Mine).Rotation().Yaw))+360)%360,Every=FMath::Clamp(int32(FMath::RadiansToDegrees(FMath::Atan2(900.,Gap))),42,90),Hand=FMath::RandBool()?1:-1;
   const auto Spot=[&](double Off,int32& Turn){Turn=int32(FMath::RoundToInt(FMath::RadiansToDegrees(FMath::Atan2(Off,Gap))));FVector Q=Mine+FRotator(0,Base+Turn,0).Vector()*(Gap/FMath::Cos(FMath::DegreesToRadians(double(Turn))));Q.Z=Theirs.Z;return Q;};
   int32 First=0,Second=0,Hand2=0;FVector Safe=Theirs;
   for(const int32 s:{Hand,-Hand})for(const double Off:{290.,240.,350.}){if(Hand2)break;const FVector Q=Spot(s*Off,First);if(!Nav||Nav->Sight(Theirs,Q)){Hand2=-s;Safe=Q;}}
   if(!Hand2)return false; // no room to dodge it here
   const int32 Kept=First;bool Other=false;for(const double Off:{190.,130.,250.}){if(Other)break;const FVector Q=Spot(Hand2*Off,Second);Other=!Nav||Nav->Sight(Safe,Q);}
   Grip=FVector(Base+1000*Every,Kept,Other?Second:Kept);return true;};
  // Moves take turns. One that would be wasted from here is passed over.
  const int32 Many=BossMoves(Map);
  for(int32 i=0;i<Many;i++){
   const uint8 Move=BossMove(Map,NextMove+i);bool Fits=false;
   switch(Move){
   case Volleying:if(Map==5){Fits=Burnt.IsEmpty()&&Gap<(View?2800:1400);break;}Fits=Gap<3000;break;
   case Raging:Fits=Map==5?View&&Gap<StokeReach-300&&Burnt.IsEmpty():View&&Gap>260&&Gap<1650&&High<230;break; // nobody has to find cover with fire at their heels
   case Calling:Fits=Gap<3500&&S->Extra<FMath::Min(30,6+2*S->Wave);break;
   case Slamming:if(Map==5){Fits=High<150&&Gap>300&&Gap<1500&&Open()&&Gaps();break;}Fits=High<190&&Gap<760&&View;break;
   case Charging:Fits=Gap>380&&Gap<4200;break;}
   if(!Fits)continue;
   NextMove=(NextMove+i+1)%Many;Trick=Move;TrickFor=0;TrickStep=0;Struck=false;TrickAt=Hunted->GetActorLocation();ForceNetUpdate();
   if(Move==Calling)S->Effect(FxScream,Pos+FVector(0,0,90),Pos,1200);
   if(Map==5){
    Landed=Late||Again;Crash=Health-Full*StokeShare; // Landed: how angry he was as it began, so no warning grows shorter while it runs. Crash: the health that breaks the furnace.
    if(Move==Volleying){TArray<ARunner*> Up;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->GetController()&&FVector::Dist(R->GetActorLocation(),Pos)<3000)Up.Add(*R);
     Burnt.Reset();for(int32 n=0;n<(Lap>=2?2:1);n++){auto Who=Up.Num()?Up[FMath::RandHelper(Up.Num())]:Hunted;Up.Remove(Who);if(n&&Burnt.Contains(Who))break;Burnt.Add(Who,float(GetWorld()->GetTimeSeconds())+.8f+(Late?5.5f:4.f)+(Lap>=2?1.f:0.f));}NextStrike=.3f;} // from the third meeting on it follows two of them
    UE_LOG(LogTemp,Display,TEXT("BOSS %s from %.0f away%s"),Move==Raging?TEXT("stokes the furnace"):Move==Volleying?TEXT("sends following fire"):TEXT("sends a fire line"),Gap,Late?TEXT(", angry"):TEXT(""));
   }
   break;
  }
  if(!Trick){TrickCool=.3f;return false;}
  if(Map==4)UE_LOG(LogTemp,Display,TEXT("BOSS move %d from %.0f away"),Trick,Gap);
 }
 // ---- a move is running: Act is skipped, so its clocks run here
 Cool-=D;Age+=D;Shock=FMath::Max(0.f,Shock-70*D);Idle=Laps=0;TrickFor+=D;
 const bool Angry=Map==5&&Landed;const float Warn=TitanWarning(Map,Trick,Angry,Lap,Kit.Mark),T=TrickFor-Warn;
 const FVector Mark_=Hunted?Hunted->GetActorLocation():TrickAt;FVector Way=FVector::ZeroVector;float Speed=0;
 const auto Face=[&](const FVector& To,float Rate){const FVector W=(To-Pos).GetSafeNormal2D();if(!W.IsNearlyZero())SetActorRotation(FMath::RInterpTo(GetActorRotation(),FRotator(0,W.Rotation().Yaw,0),D,Rate));};
 const auto Sole=[](const ARunner* R){return R->GetActorLocation()-FVector(0,0,R->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());};
 switch(Trick){
 case Volleying:{
  if(Map==4){ // it comes down on where each of them is going and on a way out besides, and he keeps walking. On Recruit it is one mark where they stand, and more only later on
   Face(Mark_,6);const int32 Waves=Kit.Falls;const float Beat=Kit.Beat;
   if(T>=Beat*TrickStep&&TrickStep<Waves){
    for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->GetController()&&FVector::Dist(R->GetActorLocation(),Pos)<4000){
     if(!Kit.Fair){const FVector Q=Sole(*R)+FVector(0,0,30),V=R->GetVelocity()*FVector(1,1,0);CallDown(Q+V*(TrickStep%2?.75:.3),Kit.Wait,S);const float A=FMath::FRandRange(0.f,2*PI);CallDown(Q+FVector(FMath::Cos(A),FMath::Sin(A),0)*FMath::FRandRange(260.f,430.f),Kit.Wait,S);continue;}
     if(!Kit.Cuts){Strike(*R,0);continue;}if(TrickStep%2==0||!Strike(*R,1))Strike(*R,0);Strike(*R,2);}
    TrickStep++;}
   if(Hunted&&T>0&&FVector::Dist2D(Pos,Mark_)>260&&S->TownNav.IsValid()&&S->TownNav->Sight(Feet(),Sole(Hunted))){Way=(Mark_-Pos).GetSafeNormal2D();Speed=210;}
   if(T>Beat*Waves+.35f){
    if(Kit.Rushes&&Hunted&&Sees(Hunted)&&FVector::Dist2D(Pos,Mark_)<1500){Trick=Raging;TrickFor=0;TrickStep=0;UE_LOG(LogTemp,Display,TEXT("BOSS strikes run into a fan"));ForceNetUpdate();break;}
    End(2.2f);if(Kit.Breaks)Shorts(Kit.Out*.6f);}
   break;
  }
  if(Map==5){ // he points at whoever it follows and comes on after them. Angry, he leaves it running and does something else.
   FVector To=Mark_;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(Burnt.Contains(*R))To=R->GetActorLocation();Face(To,5);
   if(Hunted&&T>0&&FVector::Dist2D(Pos,Mark_)>240&&S->TownNav.IsValid()&&S->TownNav->Sight(Feet(),Sole(Hunted))){Way=(Mark_-Pos).GetSafeNormal2D();Speed=150;}
   if(Angry?T>.5f:T>0&&Burnt.IsEmpty())End(Angry?1.f:3.6f);break;
  }
  End(4);break;}
 case Raging:{
  if(Map==4){ // a fan, then a second one through the gaps of the first; angry, he does it twice. The line is set a moment before it runs.
   const int32 Count=Kit.Fans;
   if(TrickStep<Count&&T>=ArcTime(TrickStep,Kit.Quick)-ArcLock){
    if(TrickStep%2==0){TrickAt=(Mark_-Pos).GetSafeNormal2D();if(TrickAt.IsNearlyZero())TrickAt=GetActorForwardVector();SetActorRotation(FRotator(0,TrickAt.Rotation().Yaw,0));}
    TrickStep++;ForceNetUpdate();}
   if(!TrickStep)Face(Mark_,8);else SetActorRotation(FRotator(0,TrickAt.Rotation().Yaw,0));
   if(!TrickStep)Settled.Reset();TArray<TPair<FVector,FVector>> Live;TArray<int32> Fan;TArray<FVector> Line;
   for(int32 k=0;k<TrickStep;k++){const float In=T-ArcTime(k,Kit.Quick);if(In<0||In-D>ArcMost*ArcStep/ArcPace)continue;
    if(In-D<0&&Hunted&&FParse::Param(FCommandLine::Get(),TEXT("BossTest")))UE_LOG(LogTemp,Display,TEXT("BOSS fan %d from %s along %.2f %.2f, player %s"),k,*Feet().ToCompactString(),TrickAt.X,TrickAt.Y,*Sole(Hunted).ToCompactString());
    for(int32 q=0;q<ArcProngs(k);q++){ArcLine(this,Feet(),ArcWay(TrickAt,k,q),Line);for(int32 i=1;i<Line.Num();i++){const float When=i*ArcStep/ArcPace;if(When>In-D&&When<=In){Live.Add({Line[i-1],Line[i]});Fan.Add(k);}}}}
   if(Live.Num()){TArray<ARunner*> All;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->Immunity<=0&&R->GetController())All.Add(*R);
    for(auto R:All){const FVector Q=Sole(R);for(int32 n=0;n<Live.Num();n++){const auto& L=Live[n];const TPair<int32,const void*> Once(Fan[n],&*R);if(Settled.Contains(Once))continue; // each fan hits a survivor once
     const FVector Along=(L.Value-L.Key)*FVector(1,1,0);const double K=((Q-L.Key)|Along)/FMath::Max(1.,Along.SizeSquared());if(K<0||K>=1)continue;
     const FVector At=FMath::Lerp(L.Key,L.Value,K);if(FVector::Dist2D(At,Q)>ArcSpread(L.Key,L.Value)||FMath::Abs(At.Z-Q.Z)>60)continue;
     Settled.Add(Once);R->Hurt(FMath::RoundToInt(28*Skill),At);break;}}}
   if(T>ArcTime(Count-1,Kit.Quick)+ArcMost*ArcStep/ArcPace+.1f){End(1.9f);if(Kit.Breaks)Shorts(Kit.Out*.6f);}break;
  }
  // The furnace.
  if(!TrickStep){
   Face(Mark_,1.5f);const FVector At=Feet()+FVector(0,0,20);
   if(Health<=Crash){S->Effect(FxSlam,At,At,170);End(3.2f);Shock=0;Become(Staggered,2.6f);UE_LOG(LogTemp,Display,TEXT("BOSS furnace broken after %.1f s"),TrickFor);ForceNetUpdate();break;}
   if(T<0)break;
   TrickStep=1;S->Effect(FxSlam,At,At,420);S->Effect(FxSplash,Pos,Pos,-300);int32 Caught_=0,Hid=0;
   TArray<ARunner*> All;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->Immunity<=0&&R->GetController())All.Add(*R);
   for(auto R:All){if(!FireSees(this,R)){Hid++;continue;}Caught_++;R->Hurt(FMath::RoundToInt(55*Skill*FMath::Lerp(1.f,.6f,FMath::Clamp(float(FVector::Dist(R->GetActorLocation(),Pos)-800)/2000,0.f,1.f))),Pos);}
   UE_LOG(LogTemp,Display,TEXT("BOSS firestorm, %d caught, %d out of its sight"),Caught_,Hid);
  }
  if(T>.9f)End(4);break;}
 case Calling:
  Face(Mark_,2);if(T>=0&&!TrickStep){TrickStep=1;if(Map==4)S->Effect(FxDark,Pos,Pos,(Late?7:5)-(Kit.Breaks?1:0));const int32 Came=S->Summon(Mark_,Map==4?Kit.Calls:Late?6:4);UE_LOG(LogTemp,Display,TEXT("BOSS called %d"),Came);}
  if(T>(Map==4?.35f:.8f))End(Map==4?1.4f:5.5f);break;
 case Slamming:
  if(T<-.25f)Face(Mark_,3.5f);
  if(Map==4){ // rings of current race out along the floor: be in the air as each one passes, or low under a high one.
   const int32 Count=Kit.Rings;const FVector At=Feet()+FVector(0,0,14);
   if(TrickStep<Count&&T>=RingTime(TrickStep)){TrickStep++;S->Effect(FxShock,At,At,RingMost);}
   TArray<ARunner*> All;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->Immunity<=0&&R->GetController())All.Add(*R);
   if(!TrickStep)Settled.Reset(); // each ring is settled once for each survivor, as it reaches them
   for(int32 k=0;k<TrickStep;k++){const float In=T-RingTime(k),R1=In*RingPace;if(In<0||R1-D*RingPace>RingMost)continue;
    for(auto R:All){const double G=FVector::Dist2D(R->GetActorLocation(),Pos);const TPair<int32,const void*> Once(k,&*R);if(G>=R1||Settled.Contains(Once))continue;Settled.Add(Once);if(G>RingMost||RingMissed(R,RingHigh(Lap,Late,k))||FMath::Abs(Sole(R).Z-At.Z)>150||!Clear(R->GetActorLocation()))continue;R->Shaken=.9f;R->Hurt(FMath::RoundToInt(24*Skill),At);}}
   if(T>RingTime(Count-1)+RingMost/RingPace){End(1.6f);Shorts(Kit.Out);}
   break;
  }
  if(Map==5){ // walls of fire, each one settled once for each survivor as it reaches them
   const int32 Walls=FireWalls(Lap,Angry),Base=int32(Grip.X)%1000;const FVector From=Feet();SetActorRotation(FMath::RInterpTo(GetActorRotation(),FRotator(0,Base,0),D,9));if(!TrickStep)Settled.Reset();
   if(TrickStep<Walls&&T>=TrickStep*WallGap(Lap)){TrickStep++;S->Effect(FxSlam,From+FVector(0,0,12),From,200);UE_LOG(LogTemp,Display,TEXT("BOSS fire line %d along %d, gap at %.0f"),TrickStep,Base,TrickStep==2?Grip.Z:Grip.Y);}
   TArray<ARunner*> All;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->GetController())All.Add(*R);TArray<FVector> Line;
   for(int32 k=0;k<TrickStep;k++){const float Front=(T-k*WallGap(Lap))*WallPace;if(Front-D*WallPace>ArcMost*ArcStep)continue;
    for(auto R:All){
     const FVector Q=Sole(R),Off=(Q-From).GetSafeNormal2D();const double G=FVector::Dist2D(Q,From);const TPair<int32,const void*> Once(k,&*R);if(G>=Front||Settled.Contains(Once))continue;Settled.Add(Once);
     if(R->Immunity>0||G<Front-WallPace*D*2-120||FMath::Abs(FMath::FindDeltaAngleDegrees(double(Base),double(Off.Rotation().Yaw)))>WallHalf)continue; // it was past them already, or never came their way
     if(InGap(From,Grip,k,Q)){UE_LOG(LogTemp,Display,TEXT("BOSS fire line %d, one in the gap"),k+1);continue;}
     FVector At;ArcLine(this,From,Off,Line);if(!ArcAt(Line,G,At)||Q.Z-At.Z>150||Q.Z-At.Z<-70)continue; // a wall in the way, or another floor
     R->Hurt(FMath::RoundToInt(30*Skill),From);UE_LOG(LogTemp,Display,TEXT("BOSS fire line %d caught one"),k+1);}}
   if(T>(Walls-1)*WallGap(Lap)+ArcMost*ArcStep/WallPace+.1f)End(4);break;
  }
  End(4);break;
 case Charging:{
  if(Map==4){ // each leap: the place is marked, he is gone, he is there, and then it hits
   const int32 Leaps=Kit.Leaps,Leap=TrickStep/3,Part=TrickStep%3;const float In=T-Leap*Kit.Gap;
   if(Leap>=Leaps){Face(Mark_,8);if(In>-.2f){
     if(Landed&&Kit.Joins){Trick=Slamming;TrickFor=0;TrickStep=0;UE_LOG(LogTemp,Display,TEXT("BOSS leaps run into rings"));ForceNetUpdate();break;}
     End(Landed?1.6f:.4f);if(Landed)Shorts(Kit.Out-.2f);ForceNetUpdate();}break;}if(!TrickStep)Landed=0;
   Face(Mark_,10);
   if(Part==0&&In>=-Kit.Mark){
    // Floor close to them that he could walk to them from, and room to stand on it.
    int32 Best=-1,Seen_=0;auto Nav=S->TownNav.Get();FVector Under=Hunted?Sole(Hunted):Pos;FHitResult Hits; // jumping does not hide them
    if(Hunted&&GetWorld()->LineTraceSingleByObjectType(Hits,Under+FVector(0,0,60),Under-FVector(0,0,300),FCollisionObjectQueryParams(ECC_WorldStatic)))Under=Hits.ImpactPoint;
    if(Nav&&Hunted&&Hunted->Life>0){const FVector To=Under+Hunted->GetVelocity()*FVector(1,1,0)*(Kit.Breaks?0.:.3);const double Least=Kit.Breaks?170:130,Wide=Kit.Fair?470:300;FCollisionQueryParams Mine(NAME_None,false,this);int32 Looks=0;
     const int32 Start=FMath::RandHelper(FMath::Max(1,Nav->Nodes.Num()));
     for(int32 n=0;n<Nav->Nodes.Num()&&Looks<40&&Seen_<3;n++){const int32 i=(Start+n)%Nav->Nodes.Num();const FVector Q=Nav->Point(i);const double G=FVector::Dist2D(Q,To);if(G<Least||G>Wide||FMath::Abs(Q.Z-To.Z)>70||(Kit.Fair&&!FBossKit::MarkFits(this,Q,LeapWide)))continue;Looks++;
      if(!Nav->Sight(Q,Under)||GetWorld()->OverlapBlockingTestByChannel(Q+FVector(0,0,97),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(35,87),Mine))continue;if(FMath::RandHelper(++Seen_)==0)Best=i;}}
    if(Best<0){TrickStep=Leaps*3;TrickFor=Warn+Leaps*Kit.Gap-.3f;break;} // nowhere to go: leave it at that
    TrickAt=S->TownNav->Point(Best);S->Effect(FxMark,TrickAt,TrickAt+FVector(0,0,(Kit.Mark+LeapHit)*100),LeapWide);TrickStep++;
   }else if(Part==1&&In>=0){
    // Someone may have stepped onto the mark since. Then he comes down right beside it, or not at all if there is no room.
    FCollisionQueryParams Mine(NAME_None,false,this);const auto Free=[&](const FVector& Q){return !GetWorld()->OverlapBlockingTestByChannel(Q+FVector(0,0,97),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(35,87),Mine);};
    FVector Spot=TrickAt;if(!Free(Spot)){double Close=1e9;for(const auto& Node:S->TownNav->Nodes){const FVector Q=S->TownNav->Point(int32(&Node-S->TownNav->Nodes.GetData()));const double G=FVector::DistSquared(Q,TrickAt);if(G<Close&&G<FMath::Square(260.)&&S->TownNav->Sight(TrickAt,Q)&&Free(Q)){Close=G;Spot=Q;}}if(Close>1e8){TrickStep+=2;break;}}
    Landed++;const FVector From=Pos;SetActorLocation(Spot+FVector(0,0,93),false,nullptr,ETeleportType::TeleportPhysics);Settle();S->Effect(FxBlink,From,GetActorLocation(),0);TrickStep++;ForceNetUpdate();
    if(Hunted)SetActorRotation(FRotator(0,(Hunted->GetActorLocation()-GetActorLocation()).Rotation().Yaw,0));
   }else if(Part==2&&In>=LeapHit){
    const FVector At=TrickAt;S->Effect(FxStrike,At,At,LeapWide);TrickStep++;TArray<ARunner*> All;for(TActorIterator<ARunner> R(GetWorld());R;++R)All.Add(*R);
    for(auto R:All)if(R->Life>0&&R->Immunity<=0&&R->GetController()&&FVector::Dist2D(R->GetActorLocation(),At)<LeapWide&&FMath::Abs(Sole(R).Z-At.Z)<150&&Clear(R->GetActorLocation()))R->Hurt(FMath::RoundToInt(28*Skill),Pos);
   }
   break;
  }
  End(4);break;}
 }
 if(!Trick)ForceNetUpdate();
 Walk(Way,Speed,D,S);return true;
}
// The Motorman's cap: built here, in the rest pose, and hung on the head bone.
static void MotorCap(AHollow* Z){
 const auto Rig=FRig::For(Z->Mesh->GetSkeletalMeshAsset());if(!Rig||Hosting()||Z->FindComponentByClass<UProceduralMeshComponent>())return;const int32 Bone=Rig->Bone[SHead];if(Bone<0)return;
 TArray<FVector> P;TArray<int32> I;TArray<FColor> C;constexpr int32 N=28;const FColor Blue(7,9,18),Band(4,4,6),Peak(3,3,4),Brass(120,84,28);
 const auto Quad=[&](const FVector& A,const FVector& B,const FVector& D,const FVector& E,FColor T){const int32 S=P.Num();P.Append({A,B,D,E});C.Append({T,T,T,T});I.Append({S,S+1,S+2,S,S+2,S+3,S,S+2,S+1,S,S+3,S+2});}; // both sides
 const auto Ring=[](float A,float Wide,float Z_,float Lean){const float X=FMath::Cos(A),Y=FMath::Sin(A);return FVector(X*10.9*Wide+2,Y*9.2*Wide,Z_+X*Lean);};
 static const float Shape[][3]={{1,14.6f,0},{1.01f,17.2f,.2f},{1.02f,17.5f,.2f},{1.34f,20,.9f},{1.30f,21,1},{.55f,21.9f,.6f},{0,21.8f,0}};
 for(int32 k=0;k+1<int32(UE_ARRAY_COUNT(Shape));k++)for(int32 i=0;i<N;i++){const float A=2*PI*i/N,B=2*PI*(i+1)/N;const auto& U=Shape[k];const auto& V=Shape[k+1];Quad(Ring(A,U[0],U[1],U[2]),Ring(B,U[0],U[1],U[2]),Ring(B,V[0],V[1],V[2]),Ring(A,V[0],V[1],V[2]),k==0?Band:Blue);}
 for(int32 i=0;i<12;i++){const auto Lip=[&](int32 j,float Out){const float A=(j/12.f*2-1)*1.15f,K=FMath::Cos(A/1.15f*PI*.5f);FVector Q=Ring(A,1+Out*(.12f+.48f*K),15,0);Q.Z-=Out*(.6f+1.7f*K);return Q;};Quad(Lip(i,0),Lip(i+1,0),Lip(i+1,1),Lip(i,1),Peak);}
 Quad(FVector(13.9,-1.7,17),FVector(13.9,1.7,17),FVector(16.6,1.4,19.8),FVector(16.6,-1.4,19.8),Brass);
 TArray<FVector> Nor;TArray<FVector2D> Uv;TArray<FProcMeshTangent> Tan;Nor.Init(FVector::UpVector,P.Num());Uv.Init(FVector2D(.5,.5),P.Num());const FVector Mid(2,0,12);
 for(int32 i=0;i+3<P.Num();i+=4){FVector Q=FVector::CrossProduct(P[i+1]-P[i],P[i+2]-P[i]).GetSafeNormal();if(Q.IsZero())Q=FVector::UpVector;if((Q|(P[i]-Mid))<0)Q=-Q;for(int32 k=0;k<4;k++)Nor[i+k]=Q;}
 auto Cap=NewObject<UProceduralMeshComponent>(Z);Cap->CreateMeshSection(0,P,I,Nor,Uv,C,Tan,false);if(auto M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/M_Base.M_Base")))Cap->SetMaterial(0,M);
 Cap->SetCollisionEnabled(ECollisionEnabled::NoCollision);Cap->SetupAttachment(Z->Mesh,Z->Mesh->GetBoneName(Bone));const FTransform& Head=Rig->Rest[Bone];
 Cap->SetRelativeTransform(FTransform(Rig->Face,Head.GetLocation())*Head.Inverse());Cap->RegisterComponent();
}
static const FLinearColor ForemanFlesh(.17f,.11f,.09f);
void AHollow::TitanDress(){
 const int32 Map=Variation;const float Was=Mesh->GetComponentScale().X,Size=Map==3?1.2f:1.42f;const bool Again=BossLap(GetWorld()->GetGameState<AField>())>0;Mesh->SetWorldScale3D(FVector(Size));Leg*=Size/FMath::Max(.1f,Was);Reach=Size;Bias*=.3f;
 if(Map==4){Gait[1]=15;static const float Slower[]={.95f,.953f,.955f,1};const auto S=GetWorld()->GetGameState<AField>();Pace=FMath::Clamp(365/Natural(15),.5f,1.9f)*Slower[FMath::Clamp(S?S->Difficulty:1,0,3)];NextStrike=2;TrickCool=1.2f;} // the only one of them that runs
 const FLinearColor Flesh=Map==4?Again?FLinearColor(.40f,.30f,.50f):FLinearColor(.34f,.36f,.42f):Map==6?FBossKit::PatientFlesh(Again):Map==5?ForemanFlesh:FLinearColor(.50f,.54f,.52f),Cloth=Map==4?Again?FLinearColor(.17f,.08f,.22f):FLinearColor(.10f,.13f,.24f):Map==6?Again?FLinearColor(.22f,.10f,.10f):FLinearColor(.08f,.10f,.09f):Map==5?Again?FLinearColor(.05f,.03f,.03f):FLinearColor(.16f,.12f,.10f):Again?FLinearColor(.13f,.10f,.17f):FLinearColor(.20f,.23f,.17f);
 for(auto M:Skins){M->SetVectorParameterValue(TEXT("Flesh"),Flesh);M->SetVectorParameterValue(TEXT("Cloth"),Cloth);M->SetScalarParameterValue(TEXT("Gore"),Map==6?.55f:.6f);}
 if(auto A=Cast<UInfectedAnim>(Mesh->GetAnimInstance())){A->Want.Girth=Map==3?1.05f:Map==4?1.18f:1.36f;A->Want.Limbs=Map==3?1.08f:Map==4?1.38f:1.3f;}
 if(Map==4)MotorCap(this);
 if(!Night::Hosting()&&!FindComponentByClass<UPointLightComponent>()){
  auto L=NewObject<UPointLightComponent>(this);L->SetupAttachment(Hull);L->SetRelativeLocation(FVector(95,0,70));L->SetLightColor(Map==4?Again?FLinearColor(.72f,.30f,1):FLinearColor(.42f,.70f,1):Map==6?FLinearColor(.45f,1,.2f):Map==5?Again?FLinearColor(1,.13f,.04f):FLinearColor(1,.38f,.08f):Again?FLinearColor(.45f,.12f,1):FLinearColor(1,.16f,.08f));
  L->SetAttenuationRadius(620);L->SetSourceRadius(20);L->SetCastShadows(false);L->SetIntensity(Map==3?90:500);L->RegisterComponent();
 }
 if(Map==3)FBossKit::OperatorDress(this);if(Map==6)FBossKit::PatientDress(this);
}
// What the Motorman's current looks like. Drawn from where he stands and faces, so nothing extra is sent.
static void MotorLook(AHollow* Z,AGunFX* F,uint8 Trick,float T,bool Late,int32 Lap,const FMotorKit& Kit,float D,float& Next){
 if(!F||(Next-=D)>0)return;Next=.06f;const FVector Pos=Z->GetActorLocation(),Sole=Pos-FVector(0,0,Z->Hull->GetScaledCapsuleHalfHeight());const auto Any=[](float A,float B){return FMath::FRandRange(A,B);};
 const FLinearColor Blue(.30f,.62f,1);const bool Out=Z->Mood==Staggered;
 if(FMath::FRand()<(Out?.9f:Late?.7f:.35f))F->Jolt(Pos+FVector(Any(-30,30),Any(-30,30),Any(-40,95)),Pos+FVector(Any(-48,48),Any(-48,48),Any(-85,100)));
 if(Out){F->Jolt(Pos+FVector(Any(-30,30),Any(-30,30),Any(0,110)),Pos+FVector(Any(-110,110),Any(-110,110),Any(-85,150)));if(FMath::FRand()<.4f)F->Steam(Pos+FVector(0,0,60),FVector(Any(-.4f,.4f),Any(-.4f,.4f),1),.6f);return;}
 // Live feet: he leaves a crackle on the floor as he runs.
 if(Z->LastTravel>120&&FMath::FRand()<.6f){const FVector P=Sole+FVector(Any(-40,40),Any(-40,40),5);F->Jolt(P,P+FVector(Any(-90,90),Any(-90,90),0));}
 const FVector Lift(0,0,7);
 if(Trick==Raging){
  TArray<FVector> Line;
  for(int32 k=0;k<Kit.Fans;k++){
   const float In=T-ArcTime(k,Kit.Quick),Front=In*ArcPace/ArcStep;if(In<-ArcLock-(k%2?.3f:0)||In>ArcMost*ArcStep/ArcPace+.12f)continue;
   for(int32 q=0;q<ArcProngs(k);q++){
    ArcLine(Z,Sole,ArcWay(Z->GetActorForwardVector(),k,q),Line);
    if(In<0)for(int32 i=1,From=0;i<Line.Num();i++){ // the warning: both edges of each lane it is about to take, and a crackle down the middle
     const FVector Across=FVector::CrossProduct((Line[i]-Line[i-1]).GetSafeNormal2D(),FVector::UpVector)*ArcSpread(Line[i-1],Line[i]);
     if(i==Line.Num()-1||FMath::Abs(Line[i+1].Z-Line[i].Z)>6){for(int32 e:{-1,1})F->Trace(Line[From]+Lift+Across*e,Line[i]+Lift+Across*e,4);From=i+1<Line.Num()&&FMath::Abs(Line[i+1].Z-Line[i].Z)>6?i+1:i;}
     if(FMath::FRand()<.1f){const FVector P=FMath::Lerp(Line[i-1],Line[i],double(Any(0,.5f)))+Lift;F->Jolt(P,P+(Line[i]-Line[i-1])*.5+Across*Any(-.5f,.5f));}
     if(i%5==2)F->Glimmer(Line[i]+FVector(0,0,24),Blue,420,340);
    }else for(int32 i=1;i<Line.Num();i++)if(i<=Front+1&&i>Front-1.8f){
     const FVector A=Line[i-1]+Lift,B=Line[i]+Lift,Across=FVector::CrossProduct((B-A).GetSafeNormal2D(),FVector::UpVector)*ArcSpread(Line[i-1],Line[i])*.8;
     F->Jolt(A,B);F->Jolt(A+Across*Any(.4f,1),B-Across*Any(0,.8f));if(FMath::FRand()<.4f)F->Jolt((A+B)*.5,(A+B)*.5+FVector(Any(-30,30),Any(-30,30),Any(60,130)));F->Glimmer(B+FVector(0,0,40),Blue,5200,560);
    }
   }
  }
 }
 if(Trick==Slamming){
  const int32 Count=Kit.Rings;
  const auto Hoop=[&](double R,int32 Parts,bool Hot){for(int32 i=0;i<Parts;i++){const float A=360.f*i/Parts,B=360.f*(i+1)/Parts;const FVector P=Sole+FRotator(0,A,0).Vector()*R+Lift,Q=Sole+FRotator(0,B,0).Vector()*R+Lift;FHitResult H;
    if(Z->GetWorld()->LineTraceSingleByObjectType(H,Sole+FVector(0,0,60),(P+Q)*.5+FVector(0,0,50),FCollisionObjectQueryParams(ECC_WorldStatic)))continue;F->Jolt(P,Q);if(Hot&&i%3==0)F->Jolt(P,P+FVector(0,0,Any(24,60)));}};
  if(T<0){const float Wind=FMath::Clamp(1+T,0.f,1.f);Hoop(60+240*(1-Wind),9,false);F->Glimmer(Sole+FVector(0,0,50),Blue,900+5200*Wind*Wind,900);}
  // A high one is violet, at the height of the chest, and stands around him for a moment before it leaves.
  const auto High=[&](double R,int32 Parts,float Size){for(int32 i=0;i<Parts;i++){const float A=360.f*i/Parts,B=360.f*(i+1)/Parts;const FVector P=Sole+FRotator(0,A,0).Vector()*R+FVector(0,0,108),Q=Sole+FRotator(0,B,0).Vector()*R+FVector(0,0,108);FHitResult H;
    if(Z->GetWorld()->LineTraceSingleByObjectType(H,Sole+FVector(0,0,60),(P+Q)*.5-FVector(0,0,50),FCollisionObjectQueryParams(ECC_WorldStatic)))continue;for(const float Up:{-16.f,0.f,16.f})FBossKit::Line(F,P+FVector(0,0,Up+Any(-4,4)),Q+FVector(0,0,Up+Any(-4,4)),Up==0?Size:Size*.5f,FColor(196,96,255,255),.07f);}};
  for(int32 k=0;k<Count;k++){const float In=T-RingTime(k);const double R=In*RingPace;const bool Up=RingHigh(Lap,Late,k);if(Up&&In<0&&In>-.75f){High(70+60*(-In/.75f),10,2);F->Glimmer(Sole+FVector(0,0,110),FLinearColor(.62f,.25f,1),5200,800);}if(In<0||R>RingMost)continue;if(Up){High(FMath::Max(50.,R),FMath::Clamp(int32(R/45),10,26),3);F->Glimmer(Sole+FRotator(0,Any(0,360),0).Vector()*R+FVector(0,0,110),FLinearColor(.62f,.25f,1),5200,620);continue;}Hoop(FMath::Max(50.,R),FMath::Clamp(int32(R/55),8,20),true);const FVector To=Sole+FRotator(0,Any(0,360),0).Vector()*R;F->Glimmer(To+FVector(0,0,40),Blue,5200,620);}
 }
 if(Trick==Charging&&FMath::FRand()<.9f){F->Jolt(Pos+FVector(0,0,Any(-80,100)),Pos+FVector(Any(-120,120),Any(-120,120),Any(-85,130)));F->Glimmer(Pos,Blue,3800,700);}
 if(Trick==Volleying){const FVector Up=Pos+FVector(0,0,110);F->Jolt(Up+FVector(Any(-30,30),Any(-30,30),0),Up+FVector(Any(-150,150),Any(-150,150),Any(70,190)));F->Glimmer(Up,Blue,4200,800);}
 if(Trick==Calling)F->Glimmer(Pos+FVector(0,0,110),FLinearColor(1,.85f,.6f),1500,600);
}
// What the Foreman's fire looks like, drawn on every machine from what he is doing and from Grip.
static void ForemanLook(AHollow* Z,AGunFX* F,uint8 Trick,float T,float Wind,bool Angry,bool Late,int32 Lap,float D,float& Next,float& Puff){
 if(!F||(Next-=D)>0)return;Next=.06f;const FVector Pos=Z->GetActorLocation(),Sole=Pos-FVector(0,0,Z->Hull->GetScaledCapsuleHalfHeight()),Core=Pos+FVector(0,0,45);const auto Any=[](float A,float B){return FMath::FRandRange(A,B);};
 const FLinearColor Hot(1,.42f,.08f);
 if(Z->Mood==Staggered){for(int32 i=0;i<3;i++)F->Steam(Pos+FVector(Any(-26,26),Any(-26,26),Any(-50,90)),FVector(Any(-.5f,.5f),Any(-.5f,.5f),1),1);return;} // put out, for now
 F->Embers(Pos+FVector(Any(-24,24),Any(-24,24),Any(-50,95)),Late?1.2f:.8f);
 if(Trick==Raging){
  if(T<0){ // brighter and brighter, with sparks streaming at everyone it would reach. No sparks coming at you: you are safe where you are.
   F->Glimmer(Pos+FVector(0,0,70),Hot,1500+15000*Wind*Wind,900+1300*Wind);
   for(int32 i=0;i<1+int32(3*Wind);i++)F->Embers(Pos+FVector(Any(-34,34),Any(-34,34),Any(-80,70)),-(16+36*Wind));
   if((Puff-=.06f)<=0){Puff=FMath::Lerp(.55f,.22f,Wind);F->At(Night::BossSound(TEXT("FirePuff"),3,TEXT("RayBurn")),Core,.7f+.9f*Wind,.7f+.2f*Wind,2);}
   for(TActorIterator<ARunner> R(Z->GetWorld());R;++R)if(R->Life>0&&FireSees(Z,*R)){for(int32 i=0;i<2;i++)F->Embers(FMath::Lerp(Core,R->GetActorLocation(),double(Any(.08f,.92f))),.8f+Wind);if(R->IsLocallyControlled()&&!Lit::Calm())R->Trauma=FMath::Max(R->Trauma,.12f+.3f*Wind*Wind);}
  }else if(T<.7f){ // out from him in every direction, as far as the first wall
   const float Far=T*StokeReach/.7f;FHitResult H;F->Glimmer(Core,Hot,60000*(1-T/.7f),3200);
   for(int32 i=0;i<14;i++){const FVector P=Core+FRotator(0,Any(0,360),0).Vector()*Far*Any(.5f,1);if(!Z->GetWorld()->LineTraceSingleByObjectType(H,Core,P,FCollisionObjectQueryParams(ECC_WorldStatic)))F->Embers(P-FVector(0,0,70),-Any(60,100));}
  }
 }
 if(Trick==Volleying){F->Glimmer(Core,Hot,3000,700);F->Embers(Core+Z->GetActorForwardVector()*40+FVector(0,0,Any(0,60)),-Any(14,26));}
 if(Trick==Slamming){
  // The floor each part of the wall runs over. He stands still, so it is worked out once.
  static TWeakObjectPtr<AHollow> Whose;static FVector Where,Told;static TArray<TArray<FVector>> Lanes;constexpr int32 Each=5;const FVector Grip=Z->Grip;const int32 Base=int32(Grip.X)%1000,Every=FMath::Max(20,int32(Grip.X)/1000);
  if(Whose.Get()!=Z||!Where.Equals(Sole,8)||!Told.Equals(Grip,.5)){Whose=Z;Where=Sole;Told=Grip;Lanes.SetNum(2*WallHalf/Each+1);for(int32 i=0;i<Lanes.Num();i++)ArcLine(Z,Sole,FRotator(0,Base-WallHalf+i*Each,0).Vector(),Lanes[i]);}
  if(T<0){F->Glimmer(Sole+FVector(0,0,60),Hot,1200+6000*Wind*Wind,900);for(int32 i=0;i<2;i++)F->Embers(Sole+FVector(Any(-60,60),Any(-60,60),0),-(14+24*Wind));}
  const double Most=ArcMost*ArcStep;TArray<FVector> Line;FVector P;
  for(int32 k=0;k<FireWalls(Lap,Angry);k++){
   const float In=T-k*WallGap(Lap);const double Front=In*WallPace,Shown_=k?FMath::Clamp(double(T-(k-1)*WallGap(Lap))*WallPace,0.,Most):Most;if(In<-WallWait||Front>Most+60)continue; // the second one is only shown behind the first
   // Both edges of every gap, ahead of the wall: the way through.
   for(int32 n=-5;n<=5;n++){
    const double A=(k%2?Grip.Z:Grip.Y)+n*Every;if(FMath::Abs(A)>WallHalf+5)continue;const FVector Way=FRotator(0,Base+A,0).Vector(),Across=FVector(-Way.Y,Way.X,0)*GapHalf;ArcLine(Z,Sole,Way,Line);
    for(int32 i=1;i<Line.Num();i++){const double R=i*double(ArcStep);if(R>Front&&R<=Shown_)for(const int32 e:{-1,1}){if(FireReady())for(int32 h=0;h<4;h++)FireHold(F,Z,4000+((k*11+n+5)*ArcMost*4+i*4+h)*2+(e>0),FMath::Lerp(Line[i-1],Line[i],h*.25)+Across*e-FVector(0,0,3),h%2?15:22,0,FlameLick);else F->Trace(Line[i-1]+Across*e+FVector(0,0,7),Line[i]+Across*e+FVector(0,0,7),9);}}
   }
   for(int32 i=0;i<Lanes.Num();i++){
    if(In<0){ // small flames over everything it will cross
     const double R=Any(150,float(Most));if(FMath::FRand()<.6f&&R<=Shown_&&ArcAt(Lanes[i],R,P)&&!InGap(Sole,Grip,k,P,30))F->Embers(P,-Any(9,17)*FMath::Clamp(1.6f+In,.6f,1.6f));continue;}
    if(Front<40||!ArcAt(Lanes[i],Front,P)||InGap(Sole,Grip,k,P,25))continue;const float Tall_=FMath::Clamp(float(Front)*.14f,110.f,205.f)*(1+.22f*FMath::Sin(i*2.1f+k));
    if(FireReady()){const int32 One=1000+k*200+i*3;const FVector Back=(Sole-P).GetSafeNormal2D()*9;/* not all on one line, and never ahead of what hurts */FireHold(F,Z,One,P+Back*(i*2%5)-FVector(0,0,4),Tall_,.32f,FlameTall);FireHold(F,Z,One+1,P+Back*((i*2+3)%5)-FVector(0,0,4),Tall_*.5f,.32f,FlameRow,FMath::Max(120.f,float(Front)*Each*.0175f*1.7f));if(FMath::FRand()<.3f)FireSpark(F,P+FVector(0,0,Tall_*.6f),FVector(Any(-60,60),Any(-60,60),Any(120,320)),Any(.4f,1.1f));}else F->Embers(P,-FMath::Clamp(float(Front)*.055f,46.f,88.f));if(i%6==3)F->Glimmer(P+FVector(0,0,70),Hot,4200,700);
   }
  }
 }
}
void AHollow::TitanLook(float D){
 if(Variation==3){FBossKit::OperatorLook(this,D);return;}if(Variation==6){FBossKit::PatientLook(this,D);return;}
 auto F=AGunFX::Get(this);const int32 Map=Variation;const FVector At=GetActorLocation()+FVector(0,0,70);
 if(TitanSeen!=Trick){
  TitanSeen=Trick;TrickSeen=0;if(Map==5){Scrape=0;if(!HasAuthority())Landed=Health*2<Full||BossLap(GetWorld()->GetGameState<AField>())>0;for(auto M:Skins)M->SetVectorParameterValue(TEXT("Flesh"),ForemanFlesh);}
  if(F)switch(Trick){
  // Each of the Motorman's big moves gathers in its own place: overhead, in the ground, along the rail. The sound is a second long, and is stretched to the warning.
  case Volleying:if(Map==4){F->At(Night::BossSound(TEXT("MotorWind2"),0,TEXT("MotorCharge")),At,1.5f,1/FMath::Max(.5f,TitanWarning(4,Trick,false,0,0)),2);F->At(TEXT("MotorRoar1"),At,1.3f,1,2);break;}if(Map==5){F->At(F->Vary(TEXT("ZombieAttack"),4),At,1.5f,.5f,2);F->At(Night::BossSound(TEXT("FirePuff"),3,TEXT("RayBurn")),At,1.6f,.7f,2);break;}break;
  case Charging:if(Map==4){F->At(F->Vary(TEXT("MotorRoar"),2),At,1.3f,1.12f,2);break;}break;
  case Slamming:if(Map==4){F->At(Night::BossSound(TEXT("MotorWind1"),0,TEXT("MotorCharge")),At,1.7f,1/FMath::Max(.5f,TitanWarning(4,Trick,false,0,0)),2);F->At(TEXT("MotorRoar0"),At,1.3f,1,2);break;}F->At(F->Vary(TEXT("ZombieAttack"),4),At,1.4f,.55f,2);break;
  case Raging:if(Map==5){F->At(F->Vary(TEXT("MetalGroan"),3),At,2.f,.6f,2);F->At(TEXT("HordeCall"),At,1.4f,.5f,2);break;}if(Map==4)F->At(Night::BossSound(TEXT("MotorWind0"),0,TEXT("MotorCharge")),At,1.5f,1/FMath::Max(.5f,TitanWarning(4,Trick,false,0,0)),2);F->At(F->Vary(TEXT("ZombieAttack"),4),At,1.4f,.62f,2);break;}
 }
 // SpecialLook has counted this frame on TrickSeen already. Counting it here as well drew every warning at twice the speed of what hits.
 const auto Night_=GetWorld()->GetGameState<AField>();const int32 Lap=BossLap(Night_);const bool Late=Health*2<Full;const FMotorKit Kit=MotorKit(Night_,Late);const bool Angry=Map==5&&Landed;const float Warn=TitanWarning(Map,Trick,Angry,Lap,Kit.Mark),T=TrickSeen-Warn;
 if(Map==4){
  MotorLook(this,F,Trick,T,Late,Lap,Kit,D,EmberFor);auto PC=GetWorld()->GetFirstPlayerController();auto R=PC?Cast<ARunner>(PC->GetPawn()):nullptr;
  // The rings slow whoever they catch. Each player's own game does its own survivor, as with the scream.
  if(R&&!HasAuthority()&&Trick==Slamming&&R->Life>0&&R->Immunity<=0){const double G=FVector::Dist2D(R->GetActorLocation(),GetActorLocation());for(int32 k=0;k<Kit.Rings;k++){const float In=T-RingTime(k);if(In>=0&&!RingMissed(R,RingHigh(Lap,Late,k))&&G<RingMost&&G>=(In-D)*RingPace-12&&G<In*RingPace+12&&Clear(R->GetActorLocation()))R->Shaken=.9f;}}
  // Every step is felt: once for each foot, from the stride itself.
  if(auto A=Cast<UInfectedAnim>(Mesh->GetAnimInstance());A&&A->Want.Clip>=0&&F){
   const FClip& C=Clips()[A->Want.Clip];const int32 Now_=C.Distance>0&&LastTravel>60?int32(FMath::Frac((A->Want.Frame-C.Onset)/C.Frames+1)*2):-1;
   if(Now_>=0&&Tread>=0&&Now_!=Tread){const FVector P=GetActorLocation()-FVector(0,0,80);F->At(F->Vary(TEXT("MotorStep"),3),P,1.15f,FMath::FRandRange(.94f,1.06f),2);if(R&&!Lit::Calm())R->Trauma=FMath::Max(R->Trauma,.42f*FMath::Clamp(float(1.15-FVector::Dist(R->GetActorLocation(),P)/1500),0.f,1.f));}
   Tread=Now_;
  }
  // Bent under a ceiling: the cap and shoulders drag along it, throwing sparks.
  if(F&&Crouch>.3f&&LastTravel>60&&(Scrape-=D)<=0){Scrape=FMath::FRandRange(.05f,.16f);FHitResult H;const FVector Back=GetActorLocation()+GetActorForwardVector()*FMath::FRandRange(0.f,60.f)+GetActorRightVector()*FMath::FRandRange(-35.f,35.f);if(GetWorld()->LineTraceSingleByObjectType(H,Back+FVector(0,0,20),Back+FVector(0,0,190),FCollisionObjectQueryParams(ECC_WorldStatic)))F->Jolt(H.ImpactPoint-FVector(0,0,3),H.ImpactPoint-GetActorForwardVector()*40-FVector(0,0,16));}
 }
 const float Now=GetWorld()->GetTimeSeconds(),Wind=Trick?FMath::Clamp(TrickSeen/Warn,0.f,1.f):0;
 if(auto L=FindComponentByClass<UPointLightComponent>()){
  const float Beat=Map==5?Mood==Staggered?.1f:.8f+.2f*FMath::Sin(Now*17)*FMath::Sin(Now*7.3f):(Mood==Staggered?(FMath::FRand()<.7f?.05f:.8f):FMath::Sin(Now*31)*FMath::Sin(Now*12.7f)>.3f?.35f:1.f);
  float Near=1;if(Map==5)if(auto PC=GetWorld()->GetFirstPlayerController())if(PC->PlayerCameraManager)Near=FMath::Clamp(float(FVector::Dist(PC->PlayerCameraManager->GetCameraLocation(),GetActorLocation()))/600,.15f,1.f); // his furnace must not bleach the gun of whoever stands next to him
  L->SetIntensity((Late?900:500)*Beat*Near*(1+(Map==5&&Trick==Raging?6.f:2.5f)*Wind*Wind));
 }
 if(Map==5){
  if(F&&Mood!=Staggered&&FireReady())FireBody(this,F,FMath::Max(1.f,float(Hull->GetScaledCapsuleHalfHeight()/88)),(Late?1.15f:.95f)+(Trick==Raging||Trick==Slamming?.5f*Wind:0)); // in every frame, so that the flames stay on him
  ForemanLook(this,F,Trick,T,Wind,Angry,Late,Lap,D,EmberFor,Scrape);
  if(Trick==Raging)for(auto M:Skins)M->SetVectorParameterValue(TEXT("Flesh"),FMath::Lerp(ForemanFlesh,FLinearColor(2.2f,.62f,.12f),T<0?Wind*Wind:FMath::Max(0.f,1-T*1.2f))); // red hot, and out again
 }
 auto A=Cast<UInfectedAnim>(Mesh->GetAnimInstance());if(!A||!Trick)return;FInfectedPose& W=A->Want;
 // Lean back through the warning, then throw everything forward.
 const float Snap=T<0?0:FMath::Exp(-T*3.5f);float Tilt=0,Nod=0;
 switch(Trick){
 case Volleying:case Raging:{if(Map==4){if(Trick==Volleying){Tilt=20*Wind;Nod=26*Wind;break;}float Hit=0;for(int32 k=0;k<Kit.Fans;k++)if(T>=ArcTime(k,Kit.Quick))Hit=FMath::Exp(-(T-ArcTime(k,Kit.Quick))*3.5f);Tilt=T<0?26*Wind:14-50*Hit;Nod=T<0?14*Wind:-10*Hit;break;}
  if(Map==5&&Trick==Raging){Tilt=T<0?-14+40*Wind+4*FMath::Sin(TrickSeen*(5+9*Wind))*(1-Wind):-34*Snap;Nod=T<0?20*Wind:-12*Snap;break;} // bent over it, heaving, then thrown wide open
  if(Map==5){Tilt=T<0?14*Wind:-20*Snap;Nod=T<0?10*Wind:-6*Snap;break;}
  const float Beat=T<0?0:FMath::Abs(FMath::Sin(T*PI/.3f));Tilt=T<0?24*Wind:-16*Beat;Nod=T<0?20*Wind:-10*Beat;break;}
 case Calling:Tilt=26*Wind;Nod=30*Wind;break;
 case Slamming:if(Map==4&&T>0){float Hit=0;for(int32 k=0;k<Kit.Rings;k++)if(T>=RingTime(k))Hit=FMath::Exp(-(T-RingTime(k))*3.5f);Tilt=16-60*Hit;Nod=-12*Hit;break;}Tilt=T<0?30*Wind:-46*Snap;Nod=T<0?18*Wind:-12*Snap;break;
 case Charging:Tilt=T<0?-20*Wind:-30;Nod=14;break;}
 if(Tilt>0)Tilt*=1-FMath::Min(1.f,Crouch*2);Nod*=1-Crouch; // no leaning back with a ceiling on his neck
 W.Torso=FRotator3f(Tilt,0,0).Quaternion()*W.Torso;W.Skull=FRotator3f(Nod*.6f,0,0).Quaternion()*W.Skull;W.Jaw=1.3f;
 if(Trick==Slamming||Trick==Raging||(Trick==Charging&&T<0)||(Map!=6&&Trick==Volleying)){ // arms go up with the warning and come down on the beat
  const float Frames=Clips()[HookClip].Frames;W.Upper=HookClip;const bool Aloft=Map==4&&Trick==Volleying;W.UpperFrame=T<0||Aloft?Frames*.38f*Wind:FMath::Min(Frames-1,Frames*(.38f+T*1.1f));W.UpperWeight=FMath::Min(1.f,Wind*3)*(T<.7f||Aloft?1.f:FMath::Max(0.f,1-(T-.7f)*4))*(1-.75f*Crouch);
 }
}
void AHollow::TitanDeath(AField*){Trick=NoTrick;Impact=FVector(Impact)*.5;}
// Flames licking off a body, for one that burns. A negative Strength is one tongue of flame that many centimetres big, standing on Point.
void AGunFX::Embers(const FVector& Point,float Strength){
 const auto Any=[](float A,float B){return FMath::FRandRange(A,B);};
 if(FireReady()){
  if(Strength<0)FireTongue(this,Point+FVector(Any(-8,8),Any(-8,8),-4),-Strength*Any(1.7f,2.4f),Any(.3f,.5f),FVector(Any(-12,12),Any(-12,12),Any(0,30)));
  else for(int32 i=0;i<(FMath::FRand()<.4f?2:1);i++)FireSpark(this,Point+FMath::VRand()*9,FVector(Any(-30,30),Any(-30,30),Any(80,210)),Any(.4f,1.2f));
  return;}
 if(Strength<0){FMote M;M.P=Point+FVector(Any(-8,8),Any(-8,8),-Strength*.7f);M.V=FVector(0,0,Any(60,170));M.Life=Any(.17f,.3f);M.Size=-Strength*Any(.8f,1.15f);M.Drag=1;M.Turn=Any(0,360);M.Seed=Any(0,1);M.C=FColor(255,uint8(Any(96,140)),26,255);Emit(Flame,M);return;}
 for(int32 i=0;i<2;i++){FMote M;M.P=Point+FMath::VRand()*9;M.V=FVector(Any(-18,18),Any(-18,18),Any(70,170));M.Life=Any(.4f,.95f);M.Size=Any(.3f,.7f)*Strength;M.Drag=.8f;M.Fall=-60;M.Streak=true;M.C=FColor(255,uint8(Any(90,170)),30,230);Emit(Spark,M);}
 if(FMath::FRand()<.5f){FMote M;M.P=Point;M.V=FVector(Any(-10,10),Any(-10,10),Any(50,110));M.Life=Any(.5f,1.1f);M.Size=Any(6,10)*Strength;M.Grow=Any(12,26);M.Drag=1.2f;M.Fall=-30;M.Turn=Any(0,360);M.Spin=Any(-30,30);M.Seed=Any(0,1);M.C=FColor(44,30,24,uint8(Any(50,95)));Emit(Smoke,M);}
}
