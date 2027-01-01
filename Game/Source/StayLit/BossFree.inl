// A boss that is getting nowhere gets free by itself. Included by Infected.cpp after Elites.inl, works for every boss there is or will be: it
// looks at what he does, not at who he is. Ordinary infected and elites keep AHollow::Watch in Infected.cpp, which this stands in for.
//
// Stuck means: he wants to walk and does not get on (wedged, running against something, in circles, no way from where he stands), although there
// is somebody he could reach. Standing still on purpose is not: warnings, throws, reloading, being open to be hurt, a climb, a leap of his own.
// What frees him gets stronger with the time it takes:
//   1.5 s  a step aside and back                       3 s  a leap over what is in the way, to a clear place that is nearer along the way. It may be seen.
//   6 s    a place close by that nobody can see, while nobody can see him either            10 s  a longer leap, every four seconds
//   40 s   sent away and brought back with the same life, only unseen
// Never beside a survivor, never onto another storey, never behind a door of the story that is still shut, never through walls or ceilings. During a
// cutscene he does not tick at all, so nothing happens then. lit.BossRescue 0 gives back what v0.32.2 did.
static TAutoConsoleVariable<int32> BossRescue(TEXT("lit.BossRescue"),1,TEXT("1: a boss that gets nowhere frees himself. 0: as in v0.32.2"));
namespace {
struct FJam {float Poll=0,Idle=0,Laps=0,Hang=0,Still=0,Again=0,Dull=0;int32 Rung=0;uint16 Best=FTownNav::Far;FVector Anchor=FVector::ZeroVector,PreyAt=FVector(1e9);
 float Fly=-1,Flight=0,Top=0;FVector From=FVector::ZeroVector,To=FVector::ZeroVector;int32 Leaps=0,Moves=0,Sent=0;float Lost=0;};
FJam& JamOf(AHollow* Z){static TMap<TWeakObjectPtr<AHollow>,FJam> All;if(auto J=All.Find(Z))return *J;for(auto It=All.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();FJam J;J.Anchor=Z->GetActorLocation();return All.Add(Z,J);}
constexpr double StoreyHigh=250,LeapBerth=450,HideBerth=700; // the most he may change height, and how far from any survivor a leap or an unseen move ends
}
// For a boss that stands still on purpose and shows it neither by a Trick nor by his mood: say so, for how long.
void Night::BossStill(AHollow* Z,float Seconds){auto& J=JamOf(Z);J.Still=FMath::Max(J.Still,Seconds);}
// A door of the story that is still shut counts as a wall here, though the ways are planned as if it were open.
static bool ShutBetween(const AField* S,const FVector& A,const FVector& B){
 for(const auto& G:S->Gates)if(const auto C=G.Value.Get())if(FMath::LineBoxIntersection(C->Bounds.GetBox().ExpandBy(40),A+FVector(0,0,60),B+FVector(0,0,60),B-A))return true;return false;}
// Whether the way from a place to the one he hunts is open all along. That one is always in the part that is open.
static bool OpenWay(const AField* S,const FTownNav* Nav,const TArray<uint16>& Cost,FVector P,const FVector& End){
 if(!S->Gates.Num())return true;for(int32 i=0;i<200;i++){if(FVector::Dist2D(P,End)<120)return true;FTownNav::FStep Go;if(!Nav->Next(Cost,P,Go))return false;if(ShutBetween(S,P,Go.To))return false;if(FVector::DistSquared(P,Go.To)<1)return true;P=Go.To;}return false;}
// A clear piece of floor between Near and Most away that leads to the one he hunts, the best first. Hidden: nobody sees it. Otherwise he leaps there, and the whole arc has to be free.
bool FBossKit::FreeSpot(AHollow* Z,AField* S,const ARunner* R,double Near,double Most,bool Hidden,FVector& Out,float& Top){
 auto Nav=S->TownNav.Get();if(!Nav||Nav->First.IsEmpty())return false;const FVector From=Z->Feet(),End=Sole(R);const double Tall=Z->Hull->GetScaledCapsuleHalfHeight(),Wide=Z->Hull->GetScaledCapsuleRadius();auto W=Z->GetWorld();
 const auto& Cost=Nav->Route(R,End,W->GetTimeSeconds());const int32 Here=Nav->Find(From),Ring=FMath::CeilToInt(Most/FTownNav::Size),X=FTownNav::Axis(From.X),Y=FTownNav::Axis(From.Y);const uint16 Now_=Cost.IsValidIndex(Here)?Cost[Here]:FTownNav::Far;
 // Three metres from somebody and held up by a rail he may come down as near as he already stood, but never on top of them. Who looks far afield may also take a way round.
 const double Berth=Hidden?HideBerth:FMath::Clamp(FVector::Dist2D(From,End)*.65,175.,LeapBerth);const int32 Round=Most>500?60:10;
 TArray<TPair<double,int32>> Pick;TArray<FVector> Crew;for(TActorIterator<ARunner> O(W);O;++O)if(O->GetController())Crew.Add(Sole(*O));
 for(int32 j=FMath::Max(0,Y-Ring);j<=FMath::Min(FTownNav::N-1,Y+Ring);j++)for(int32 i=FMath::Max(0,X-Ring);i<=FMath::Min(FTownNav::N-1,X+Ring);i++){const int32 C=j*FTownNav::N+i;
  for(int32 k=Nav->First[C];k<Nav->First[C+1];k++){
   if(!Cost.IsValidIndex(k)||Cost[k]==FTownNav::Far||(!Hidden&&Now_!=FTownNav::Far&&Cost[k]>=Now_+Round))continue;const FVector P=Nav->Point(k);const double Gap=FVector::Dist2D(P,From);if(Gap<Near||Gap>Most||FMath::Abs(P.Z-From.Z)>StoreyHigh)continue;
   bool Beside=false;for(const auto& Q:Crew)Beside|=FVector::Dist2D(Q,P)<Berth;if(!Beside)Pick.Emplace(Cost[k]*FTownNav::Unit+Gap*.5+FMath::FRandRange(0.,Hidden?300.:60.),k);}}
 Pick.Sort([](const TPair<double,int32>& A,const TPair<double,int32>& B){return A.Key<B.Key;});
 FCollisionQueryParams Mine(NAME_None,false,Z);const FCollisionObjectQueryParams Fixed(ECC_WorldStatic);const FCollisionShape Body=FCollisionShape::MakeCapsule(Wide,Tall),Slim=FCollisionShape::MakeCapsule(Wide*.8,Tall*.8);TArray<FVector> Had;int32 Looks=0;
 for(const auto& Q:Pick){
  const FVector At=Nav->Point(Q.Value);bool Close=false;for(const auto& P:Had)Close|=FVector::DistSquared(P,At)<FMath::Square(90.);if(Close)continue;Had.Add(At);if(++Looks>40)return false; // a spread of places rather than forty beside each other
  FHitResult Floor;if(!W->LineTraceSingleByObjectType(Floor,At+FVector(0,0,60),At-FVector(0,0,60),Fixed,Mine)||Floor.bStartPenetrating||Floor.ImpactNormal.Z<.65)continue;
  const FVector P=Floor.ImpactPoint;if(W->OverlapBlockingTestByChannel(P+FVector(0,0,Tall+4),FQuat::Identity,ECC_Pawn,Body,Mine)||!OpenWay(S,Nav,Cost,P,End))continue;
  if(Hidden){if(!S->Unseen(P,HideBerth))continue;Out=P;return true;}
  const double Gap=FVector::Dist2D(P,From);if(ShutBetween(S,From,P))continue;
  for(const float High:{90.f,170.f,260.f}){bool Air=true;const FVector A=From+FVector(0,0,Tall+4),B=P+FVector(0,0,Tall+4);const int32 N=FMath::Clamp(FMath::CeilToInt(Gap/45),5,20);
   for(int32 i=1;i<N&&Air;i++){const double K=double(i)/N;if(K<.12)continue;Air=!W->OverlapAnyTestByObjectType(FMath::Lerp(A,B,K)+FVector(0,0,4*K*(1-K)*High),FQuat::Identity,Fixed,Slim,Mine);}
   FHitResult Wall;if(Air&&!W->LineTraceSingleByObjectType(Wall,A+FVector(0,0,High*.5),FMath::Lerp(A,B,.5)+FVector(0,0,High),Fixed,Mine)){Out=P;Top=High;return true;}}
 }
 return false;
}
// True while he is in the air on a leap of this kind: then he does nothing else.
bool FBossKit::Free(AHollow* Z,float D,AField* S){
 if(Z->Kind!=Titan||!BossRescue.GetValueOnGameThread())return false;
 auto& J=JamOf(Z);auto Nav=S->TownNav.Get();if(!Nav)return false;const FVector Pos=Z->GetActorLocation();
 const auto Clean=[&]{J.Idle=J.Laps=J.Hang=J.Again=J.Dull=0;J.Best=FTownNav::Far;J.Anchor=Z->GetActorLocation();};
 const auto Freed=[&](int32 How){S->NoteStuck(Z,How,true);J.Rung=0;Z->Rung=0;};
 const auto Note=[&](int32 How){if(J.Rung<How){J.Rung=How;Z->Rung=uint8(How);S->NoteStuck(Z,How,false);}};
 if(J.Fly>=0){ // in the air
  J.Fly+=D;const double K=FMath::Min(1.,double(J.Fly/J.Flight));Z->SetActorLocation(FMath::Lerp(J.From,J.To,K)+FVector(0,0,4*K*(1-K)*J.Top),false,nullptr,ETeleportType::TeleportPhysics);Turn(Z,J.To-J.From,D,10);
  if(K<1)return true;J.Fly=-1;Z->Settle();Clean();Freed(2);return false;}
 J.Still-=D;J.Lost=FMath::Max(0.f,J.Lost-D*.1f);if((J.Poll+=D)<.25f)return false;const float Step=J.Poll;J.Poll=0;
 auto& M=Of(Z);auto R=Cast<ARunner>(Z->Prey.Get());
 if(!Up(R)){Clean();return false;}
 // on purpose
 if(J.Still>0||M.Open>0||(Z->Variation==3&&M.Hot>0)||M.Held.IsValid()||M.Air||Z->Mood==Staggered||Z->Mood==Rising||Z->Mood==Alert||Z->Mood==Striking){J.Anchor=Pos;J.Dull=0;return false;}
 if(Z->Climbing){J.Dull+=Step;if((J.Hang+=Step)<7)return false;}else J.Hang=0;
 const bool Blocked=Z->Stuck>.3f;if(Z->Trick&&!Blocked&&!Z->Climbing){J.Anchor=Pos;J.Dull=0;return false;} // a warning, a throw or a burst: he walks and is held up, or he is not stuck
 const FVector To=R->GetActorLocation()-Pos;const double Gap=To.Size2D();
 if(!Z->Climbing&&Gap<118*Z->Reach+60&&FMath::Abs(To.Z)<170&&Z->Clear(R->GetActorLocation())){if(J.Rung)Freed(J.Rung);Clean();return false;}
 // Nobody can get to where that one stands: what he does then is his own affair, and no place would be better.
 const int32 Aim=Nav->Find(Sole(R),5),Here=Nav->Find(Z->Feet());if(Aim<0){Clean();return false;}
 const auto& All=Nav->Route(R,Sole(R),Z->GetWorld()->GetTimeSeconds());const uint16 Cost=All.IsValidIndex(Here)?All[Here]:FTownNav::Far;
 // Right below somebody who stands on a roof or a crate he is as near as any way leads.
 if(Cost<=15&&Sole(R).Z-Nav->Nodes[Aim].Z>95){Clean();return false;}
 if(FVector::DistSquared(R->GetActorLocation(),J.PreyAt)>FMath::Square(400.)){J.PreyAt=R->GetActorLocation();J.Best=Cost;J.Laps=0;}
 // A gunman who stands and sees somebody is where he wants to be.
 if(Z->Variation==3&&!Blocked&&!Z->Climbing&&Z->LastTravel<30&&Z->Sees(R)){if(J.Rung)Freed(J.Rung);Clean();return false;}
 float Rate=Cost<=15?.25f:1.f;if(int32(Cost)+10<int32(J.Best)){J.Best=Cost;J.Idle=J.Laps=0;J.Anchor=Pos;}
 else{J.Laps+=Step*Rate;if(FVector::DistSquared(Pos,J.Anchor)>FMath::Square(Blocked?140.:110.)){J.Idle=0;J.Anchor=Pos;}else J.Idle+=Step*Rate;}
 const float Time=Z->Climbing?99.f:FMath::Max(J.Idle,J.Laps-10);if(Time<1){if(J.Rung)Freed(J.Rung);J.Again=J.Dull=0;return false;}J.Lost+=Step*1.1f;if(!Z->Climbing)J.Dull+=Step;
 if(Time>1.5f&&J.Rung<1){Note(1);const FVector Ahead=To.GetSafeNormal2D(),Side=FVector(-Ahead.Y,Ahead.X,0)*(FMath::RandBool()?1:-1);Z->Ledge=false;Z->Fall=0;Z->Heading=(Side-Ahead*.4).GetSafeNormal2D();Z->Push=Z->Heading*300;Z->Steer=.6f;return false;}
 // The last step, whatever the reason, hanging on a climb too: he comes out where nobody is looking, as far off as anything new may appear. He goes while nobody looks at him; if somebody does for four seconds more, he goes all the same.
 if(J.Dull>12&&(J.Dull>16||S->Unseen(Z->Feet(),900))&&(J.Again-=Step)<=0){J.Again=2;FVector P;const double Tall=Z->Hull->GetScaledCapsuleHalfHeight();FCollisionQueryParams Mine(NAME_None,false,Z);
  for(int32 i=0;i<10;i++){if(!S->FindSpawn(R->GetActorLocation(),S->Closest(),S->Closest()*2.2,-1,P))continue;
   if(Z->GetWorld()->OverlapBlockingTestByChannel(P+FVector(0,0,Tall+4),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Z->Hull->GetScaledCapsuleRadius(),Tall),Mine)||!OpenWay(S,Nav,All,P,Sole(R)))continue;
   Note(4);UE_LOG(LogTemp,Display,TEXT("BOSSFREE %d comes out elsewhere after %.0f s, %.0f from the one he hunts, climbing %d"),Z->Variation,J.Dull,FVector::Dist2D(P,Sole(R)),int32(Z->Climbing));
   Z->Climbing=Z->Ledge=false;Z->Fall=0;Z->Push=FVector::ZeroVector;Z->SetActorLocation(P+FVector(0,0,Tall+4),false,nullptr,ETeleportType::TeleportPhysics);Z->Settle();Z->ForceNetUpdate();J.Sent++;Clean();Freed(4);return false;}
  if(J.Dull>40&&S->Unseen(Z->Feet(),900)){Note(4);S->Withdraw(Z);return false;}J.Again=0;}
 if(Time<3||(J.Again-=Step)>0)return false;J.Again=Time<6?1.f:Time<10?1.5f:4.f;FVector P;float Top=0;
 if(Time>6){Note(3);if(S->Unseen(Z->Feet(),900)&&FreeSpot(Z,S,R,150,1800,true,P,Top)){
   Z->SetActorLocation(P+FVector(0,0,Z->Hull->GetScaledCapsuleHalfHeight()+4),false,nullptr,ETeleportType::TeleportPhysics);Z->Settle();Z->ForceNetUpdate();J.Moves++;UE_LOG(LogTemp,Display,TEXT("BOSSFREE %d moved %.0f unseen, %.0f from the nearest he hunts"),Z->Variation,FVector::Dist(Pos,P),FVector::Dist2D(P,Sole(R)));Clean();Freed(3);return false;}}
 if(FreeSpot(Z,S,R,140,Time>7?900:460,false,P,Top)){
  Note(2);J.From=Pos;J.To=P+FVector(0,0,Z->Hull->GetScaledCapsuleHalfHeight()+4);J.Top=Top;J.Fly=0;J.Flight=float(FMath::Clamp(FVector::Dist(J.From,J.To)/780,.38,1.05));J.Leaps++;Z->Climbing=Z->Ledge=false;Z->Fall=0;Z->Push=FVector::ZeroVector;Z->Stuck=0;Z->ForceNetUpdate();
  UE_LOG(LogTemp,Display,TEXT("BOSSFREE %d leaps %.0f, %.0f high"),Z->Variation,FVector::Dist2D(Pos,P),Top);return true;}
 if(Time>6)UE_LOG(LogTemp,Display,TEXT("BOSSFREE %d finds no place after %.0f s at %s, cost %d, seen %d"),Z->Variation,Time,*Pos.ToCompactString(),int32(Cost),int32(!S->Unseen(Z->Feet(),900)));
 return false;
}
bool Night::BossOwn(const AHollow* Z){return Z->Kind==Titan&&BossRescue.GetValueOnGameThread()!=0;}
#if !UE_BUILD_SHIPPING
// -JamTest (with -Arena=N, add -UseFixedTimeStep -FPS=30): every boss in turn in this district for -JamFor seconds, hunting one who runs round, climbs up somewhere and waits,
// and squeezes into corners. Counts how often and how long he gets nowhere, by a measure of its own, so that lit.BossRescue 0 and 1 can be compared.
void FBossKit::JamTest(AField* S,float D){
 // -JamHigh: the survivor stands where no way leads, on a roof or a crate, and it is counted what he does to them there. -JamHold: the boss is held where he stands, on every second turn as if on a climb, until the rescue moves him.
 static const bool High_=FParse::Param(FCommandLine::Get(),TEXT("JamHigh")),Hold_=FParse::Param(FCommandLine::Get(),TEXT("JamHold"));static FVector Perch=FVector::ZeroVector,Held=FVector::ZeroVector;static int32 Harm=0,Blows=0,Halts=0;static float First=-1,Halted=0;
 static int32 Who=-1,Way_=0,Jams=0,Goal=-1,Beside=0;static float For=150,At=0,Stay=0,Win=0,Lost=0,Long=0,Now_=0,Hunt=0;static FVector Was=FVector::ZeroVector,Last=FVector::ZeroVector;static TWeakObjectPtr<AHollow> B;static TArray<int32> Order;static bool Stood=true;
 auto Nav=S->TownNav.Get();ARunner* P=nullptr;for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(R->GetController()){P=*R;break;}if(!P||!Nav||Nav->First.IsEmpty()||Who>=1000)return;At+=D;auto W=S->GetWorld();
 if(Who<0){if(At<4)return;FParse::Value(FCommandLine::Get(),TEXT("JamFor="),For);FString L=TEXT("3,4,5,6");FParse::Value(FCommandLine::Get(),TEXT("JamBoss="),L,false);TArray<FString> V;L.ParseIntoArray(V,TEXT(","));for(auto& X:V)Order.Add(FCString::Atoi(*X));S->Marathon=true;S->Wave=4;S->Phase=0;S->Next();Who=0;At=0;FMath::RandInit(7);}
 if(B.IsValid()&&P->Life<100){Harm+=100-P->Life;Blows++;if(First<0){First=At;UE_LOG(LogTemp,Display,TEXT("JAM first blow after %.0f s"),At);}}P->Immunity=0;P->Life=100;S->Seed=FMath::Max(S->Seed,S->HordeTarget());S->Owed.Reset();S->BossDue=false;S->BossIn=1e6f;S->Extra=0;P->GetCharacterMovement()->SetMovementMode(MOVE_Flying);P->GetCharacterMovement()->StopMovementImmediately();
 TArray<AHollow*> Out;for(TActorIterator<AHollow> O(W);O;++O)if(O->Kind!=Titan&&O->Health>0)Out.Add(*O);for(auto O:Out)O->Destroy();
 auto Z=B.Get();const FVector Foot=Sole(P);
 if(Z&&At>For){const auto& J=JamOf(Z);UE_LOG(LogTemp,Display,TEXT("JAM map %d boss %d rescue %d: %d jams, %.0f s lost of %.0f s hunting, longest %.0f s, %d leaps, %d unseen moves, ended beside a survivor %d, %d halts over 1.5 s, %.0f s in all, %d sent elsewhere, %d harm in %d blows, first after %.0f s"),S->District,Order[Who],int32(BossRescue.GetValueOnGameThread()),Jams,Lost,Hunt,Long,J.Leaps,J.Moves,Beside,Halts,Halted,J.Sent,Harm,Blows,First);Z->Destroy();Z=nullptr;B=nullptr;Who++;}
 if(!Order.IsValidIndex(Who)){UE_LOG(LogTemp,Display,TEXT("JAM done"));Who=1000;FPlatformMisc::RequestExit(false);return;}
 if(!Z){
  TArray<AHollow*> Old;for(TActorIterator<AHollow> O(W);O;++O)Old.Add(*O);for(auto O:Old)O->Destroy();FVector Q;
  // -JamAt="x y z;x y z": begins at these places, one after the other, with the survivor some ten metres off. Places where somebody has jammed before.
  static const TArray<FVector> Bad=[]{TArray<FVector> V;FString L;TArray<FString> A,B_;FParse::Value(FCommandLine::Get(),TEXT("JamAt="),L,false);L.ParseIntoArray(A,TEXT(";"));for(auto& X:A){X.ParseIntoArrayWS(B_);if(B_.Num()==3)V.Add(FVector(FCString::Atof(*B_[0]),FCString::Atof(*B_[1]),FCString::Atof(*B_[2])));}return V;}();
  if(Bad.IsValidIndex(Who)){Q=Bad[Who];FHitResult H;if(W->LineTraceSingleByObjectType(H,Q,Q-FVector(0,0,300),FCollisionObjectQueryParams(ECC_WorldStatic)))Q=H.ImpactPoint; // noted was the middle of the body
   int32 Near=-1;double Good=1e18;for(int32 i=0;i<Nav->Nodes.Num();i++){const FVector N=Nav->Point(i);const double G=FMath::Abs(FVector::Dist(N,Q)-1100);if(G<Good){Good=G;Near=i;}}if(Near>=0)P->SetActorLocation(Nav->Point(Near)+FVector(0,0,92),false,nullptr,ETeleportType::TeleportPhysics);}
  else if(!S->FindSpawn(P->GetActorLocation(),900,4200,-1,Q))return;const int32 Home=S->District;S->District=Order[Who];Z=S->Spawn(Q,Titan,Hunting,true);S->District=Home;if(!Z)return;
  B=Z;S->Chief=Z;At=Win=Lost=Long=Now_=Hunt=0;Jams=Beside=Harm=Blows=Halts=0;Halted=0;First=-1;Goal=-1;Stay=0;Held=Z->GetActorLocation();Was=Last=Z->GetActorLocation();Stood=true;UE_LOG(LogTemp,Display,TEXT("JAM boss %d stands at %s"),Order[Who],*Q.ToCompactString());
  if(High_){FCollisionQueryParams Mine(NAME_None,false,P);Mine.AddIgnoredActor(Z);const FCollisionObjectQueryParams Fixed(ECC_WorldStatic);Perch=FVector::ZeroVector;
   for(int32 i=0;i<6000&&Perch.IsZero();i++){const FVector N=Nav->Point(FMath::RandHelper(Nav->Nodes.Num()));if(FVector::Dist2D(N,Q)>2600)continue;const FVector A=N+FRotator(0,FMath::FRandRange(0.f,360.f),0).Vector()*FMath::FRandRange(90.,420.);FHitResult H;
    if(!W->LineTraceSingleByObjectType(H,A+FVector(0,0,460),A+FVector(0,0,110),Fixed,Mine)||H.bStartPenetrating||H.ImpactNormal.Z<.9||Nav->Find(H.ImpactPoint,3,60)>=0||W->OverlapBlockingTestByChannel(H.ImpactPoint+FVector(0,0,96),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(34,88),Mine))continue;Perch=H.ImpactPoint+FVector(0,0,94);}
   UE_LOG(LogTemp,Display,TEXT("JAM the survivor stands out of reach at %s"),*Perch.ToCompactString());}
  return;}
 if(Hold_&&JamOf(Z).Fly<0){if(FVector::Dist(Z->GetActorLocation(),Held)<120){Z->SetActorLocation(Held,false,nullptr,ETeleportType::TeleportPhysics);Z->Stuck=1;Z->Trick=0;Z->TrickCool=3;Z->Climbing=Who%2==1;}
  else if(!Held.IsZero()&&Held.X<1e8){UE_LOG(LogTemp,Display,TEXT("JAM held: free after %.1f s, now %.0f from the survivor, unseen %d"),At,FVector::Dist2D(Z->GetActorLocation(),P->GetActorLocation()),int32(S->Unseen(Z->Feet(),700)));Held=FVector(1e9);}}
 S->Chief=Z;Z->Health=FMath::RoundToInt(Z->Full*(At>For*.5f?.45f:.9f));if(Z->Mood!=Hunting&&Z->Mood!=Striking&&Z->Mood!=Staggered&&Z->Mood!=Rising){Z->Prey=P;Z->Become(Hunting);}
 // ---- the survivor: along the ways of the map, without bumping into anything
 if(High_&&!Perch.IsZero()){P->SetActorLocation(Perch,false,nullptr,ETeleportType::TeleportPhysics);Goal=-1;Stay=1;}
 if(Goal<0&&(Stay-=D)<=0){
  const auto& From=Nav->Route(P,Foot,W->GetTimeSeconds());Way_=FMath::RandHelper(3);double Best=-1e9;
  for(int32 i=0;i<400;i++){const int32 k=FMath::RandHelper(Nav->Nodes.Num());if(!From.IsValidIndex(k)||From[k]==FTownNav::Far)continue;const FVector Q=Nav->Point(k);const double G=FVector::Dist2D(Q,Foot);if(G<300||G>3000)continue;int32 Shut=0;for(int32 n:Nav->Nodes[k].Next)Shut+=n<0;
   const double Good=(Way_==0?G:Way_==1?(Q.Z-Foot.Z)*6:Shut*400-G*.3)+FMath::FRandRange(0.,400.);if(Good>Best){Best=Good;Goal=k;}}}
 if(Goal>=0){
  static TArray<uint16> Cost;static int32 Made=-1;if(Made!=Goal){Made=Goal;Nav->Search(Goal,Cost);}const FVector End=Nav->Point(Goal);FTownNav::FStep Go;static float Trip=0;Trip+=D;
  if(FVector::Dist(Foot,End)<40||Trip>14||!Nav->Next(Cost,Foot,Go)){Goal=-1;Made=-1;Trip=0;Stay=Way_==0?.1f:9;}
  else{const FVector To=Go.To-Foot;P->SetActorLocation(P->GetActorLocation()+To.GetClampedToMaxSize(620*D),false,nullptr,ETeleportType::TeleportPhysics);if(!To.IsNearlyZero())if(auto PC=P->GetController())PC->SetControlRotation(FRotator(0,(Way_==2?-To:To).Rotation().Yaw,0));}}
 // ---- is he getting anywhere?
 const FVector Pos=Z->GetActorLocation();const bool Flying=JamOf(Z).Fly>=0;if(Flying&&Stood)Stood=false;else if(!Flying&&!Stood){Stood=true;Beside+=FVector::Dist2D(Pos,P->GetActorLocation())<300;}
 if((Win+=D)<.5f)return;const float Step=Win;Win=0;const auto& All=Nav->Route(P,Sole(P),W->GetTimeSeconds());const int32 Here=Nav->Find(Z->Feet());const uint16 Cost=All.IsValidIndex(Here)?All[Here]:FTownNav::Far;
 auto& M=Of(Z);const bool Busy=(Z->Trick&&Z->Stuck<.3f)||M.Open>0||(Z->Variation==3&&(M.Hot>0||Z->Sees(P)))||M.Held.IsValid()||Z->Mood!=Hunting||Nav->Find(Sole(P),5)<0||Cost<=25;
 if(Busy){Now_=0;Was=Pos;return;}Hunt+=Step;if(FVector::Dist(Pos,Was)>90){if(Now_>3)UE_LOG(LogTemp,Display,TEXT("JAM over after %.1f s"),Now_);Now_=0;Was=Pos;return;}
 const float Before=Now_;Now_+=Step;if(Now_>1.5f){Halted+=Step;if(Before<=1.5f)Halts++;}if(Now_>3){Lost+=Step;Long=FMath::Max(Long,Now_);if(Before<=3){Jams++;UE_LOG(LogTemp,Display,TEXT("JAM boss %d at %s cost %d stuck %.1f climbing %d trick %d, survivor at %s"),Z->Variation,*Pos.ToCompactString(),int32(Cost),Z->Stuck,int32(Z->Climbing),int32(Z->Trick),*Foot.ToCompactString());}}
}
// -JamPass="x y z;x y z" -JamBoss=4: sends him ten times over each of these places, where the way goes down a floor, and counts how often and how long he halts there. While he halts it says what he is doing.
void FBossKit::PassTest(AField* S,float D){
 static TArray<FVector> At;static int32 Turn_=-1,Halts=0,Over=0,Kind_=4;static float T=0,Win=0,Still=0,Long=0,Sum=0,Say=0,Took=0;static FVector Was=FVector::ZeroVector,Stand_=FVector::ZeroVector;static TWeakObjectPtr<AHollow> B;constexpr int32 Times=10;
 auto W=S->GetWorld();auto Nav=S->TownNav.Get();ARunner* P=nullptr;for(TActorIterator<ARunner> R(W);R;++R)if(R->GetController()){P=*R;break;}if(!P||!Nav||Nav->First.IsEmpty()||W->GetTimeSeconds()<5)return;
 if(Turn_<0){FString L;FParse::Value(FCommandLine::Get(),TEXT("JamPass="),L,false);FParse::Value(FCommandLine::Get(),TEXT("JamBoss="),Kind_);TArray<FString> A,V;L.ParseIntoArray(A,TEXT(";"));for(auto& X:A){X.ParseIntoArrayWS(V);if(V.Num()==3)At.Add(FVector(FCString::Atof(*V[0]),FCString::Atof(*V[1]),FCString::Atof(*V[2])-89));}S->Marathon=true;S->Wave=4;S->Phase=0;S->Next();Turn_=0;FMath::RandInit(7);}
 P->Immunity=9;P->Life=100;S->Owed.Reset();S->BossDue=false;S->BossIn=1e6f;S->Extra=0;S->Seed=FMath::Max(S->Seed,S->HordeTarget());P->GetCharacterMovement()->SetMovementMode(MOVE_Flying);P->GetCharacterMovement()->StopMovementImmediately();
 TArray<AHollow*> Out;for(TActorIterator<AHollow> O(W);O;++O)if(*O!=B.Get())Out.Add(*O);for(auto O:Out)O->Destroy();
 if(!At.IsValidIndex(Turn_/Times)){UE_LOG(LogTemp,Display,TEXT("PASS done"));FPlatformMisc::RequestExit(false);Turn_=100000;return;}
 const FVector Spot=At[Turn_/Times];auto Z=B.Get();
 if(!Z){ // he begins on the same floor a few metres off, the survivor waits below, so that his way leads over the place
  int32 Up_=-1,Low_=-1;double Good=1e18;
  for(int32 i=0;i<4000;i++){const int32 k=FMath::RandHelper(Nav->Nodes.Num());const FVector Q=Nav->Point(k);const double G=FVector::Dist2D(Q,Spot);if(G<250||G>1100)continue;if(FMath::Abs(Q.Z-Spot.Z)<40&&(Up_<0||FMath::FRand()<.2f))Up_=k;if(Q.Z<Spot.Z-150&&(Low_<0||FMath::FRand()<.2f))Low_=k;}
  // of some starts the one whose way really crosses it
  if(Low_<0){UE_LOG(LogTemp,Display,TEXT("PASS nothing below %s"),*Spot.ToCompactString());Turn_+=Times;return;}
  TArray<uint16> Cost;Nav->Search(Low_,Cost);int32 Best=-1;for(int32 i=0;i<Nav->Nodes.Num();i++){const FVector Q=Nav->Point(i);const double G=FVector::Dist2D(Q,Spot);if(G<200||G>1000||FMath::Abs(Q.Z-Spot.Z)>40||Cost[i]==FTownNav::Far)continue;
   FVector Foot=Q;double Close=1e9;for(int32 n=0;n<60;n++){FTownNav::FStep Go;if(!Nav->Next(Cost,Foot,Go))break;Close=FMath::Min(Close,FMath::PointDistToSegment(Spot,Foot,Go.To));if(Go.To.Equals(Foot,1))break;Foot=Go.To;}
   const double Mark=Close+FMath::FRandRange(0.,60.);if(Close<110&&Mark<Good){Good=Mark;Best=i;}}
  static int32 Tries=0;if(Best<0){if(++Tries>60){UE_LOG(LogTemp,Display,TEXT("PASS no way over %s"),*Spot.ToCompactString());Turn_+=Times;Tries=0;}return;}Tries=0;
  Stand_=Nav->Point(Low_)+FVector(0,0,92);P->SetActorLocation(Stand_,false,nullptr,ETeleportType::TeleportPhysics);const int32 Home=S->District;S->District=Kind_;Z=S->Spawn(Nav->Point(Best),Titan,Hunting,true);S->District=Home;if(!Z)return;
  Z->Prey=P;B=Z;S->Chief=Z;T=Win=Still=Say=0;Was=Z->GetActorLocation();return;}
 P->SetActorLocation(Stand_,false,nullptr,ETeleportType::TeleportPhysics);S->Chief=Z;Z->Health=Z->Full;Z->TrickCool=9;Z->Prey=P;if(Z->Mood!=Hunting&&Z->Mood!=Striking)Z->Become(Hunting);T+=D;
 const FVector Pos=Z->GetActorLocation();const bool Done=Z->Feet().Z<Spot.Z-120||T>25;
 if((Win+=D)>=.1f){if(FVector::Dist(Pos,Was)>40){if(Still>1.5f)UE_LOG(LogTemp,Display,TEXT("PASS halt of %.1f s over at %s"),Still,*Pos.ToCompactString());Still=0;Was=Pos;}else{const float Had=Still;Still+=Win;if(Still>1.5f){Sum+=Win;Long=FMath::Max(Long,Still);if(Had<=1.5f)Halts++;}}Win=0;
  if(Still>.5f&&(Say-=.1f)<=0){Say=.4f;FHitResult F;FCollisionQueryParams Mine(NAME_None,false,Z);W->SweepSingleByObjectType(F,Pos+FVector(0,0,2),Pos-FVector(0,0,12),FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),Z->Hull->GetCollisionShape(-1),Mine);
   UE_LOG(LogTemp,Display,TEXT("PASS stands %.1f s at %s ledge %d hanging %d to %s heading %.2f %.2f fall %.0f stuck %.2f mood %d trick %d, rests on %s %s normal %.2f %.2f %.2f"),Still,*Pos.ToCompactString(),int32(Z->Ledge),int32(Z->Hanging()),*Z->Landing.ToCompactString(),Z->Heading.X,Z->Heading.Y,Z->Fall,Z->Stuck,int32(Z->Mood),int32(Z->Trick),*F.ImpactPoint.ToCompactString(),*GetNameSafe(F.GetComponent()),F.ImpactNormal.X,F.ImpactNormal.Y,F.ImpactNormal.Z);}}
 if(!Done)return;Took+=T;Over+=T<=25;Z->Destroy();B=nullptr;
 if(++Turn_%Times==0){UE_LOG(LogTemp,Display,TEXT("PASS map %d boss %d at %s rescue %d: %d of %d over, %d halts over 1.5 s, %.1f s in all, longest %.1f s, %.1f s a pass"),S->District,Kind_,*Spot.ToCompactString(),int32(BossRescue.GetValueOnGameThread()),Over,Times,Halts,Sum,Long,Took/Times);Halts=Over=0;Sum=Long=Took=0;}
}
// -WarnTest: one infected after another runs at the player from behind, so that the warning on an open page can be looked at. With a guest in the match it is the guest they run at.
void FBossKit::WarnTest(AField* S,float D){
 static float Next=8;static TWeakObjectPtr<AHollow> B;ARunner *Mine=nullptr,*You=nullptr;for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(R->GetController())(R->Ours()?Mine:You)=*R;
 if(Mine)Mine->Immunity=9;if(!You&&S->GetWorld()->GetNetMode()==NM_Standalone)You=Mine;S->Clock=600;S->Phase=0;if(!You||S->District<0)return;
 static const bool Crowd=FParse::Param(FCommandLine::Get(),TEXT("WarnCrowd"));if(Crowd){You->Immunity=0;if(You->Life<40)You->Life=100;return;} // the script brings the crowd, the player just has to live through it
 TArray<AHollow*> Out;for(TActorIterator<AHollow> O(S->GetWorld());O;++O)if(*O!=B.Get())Out.Add(*O);for(auto O:Out)O->Destroy();
 You->Immunity=0;if(You->Life<40)You->Life=100;if(auto Z=B.Get())Z->Prey=You;if((Next-=D)>0)return;Next=14;if(auto Z=B.Get())Z->Destroy();
 const FVector Way=FRotator(0,You->GetActorRotation().Yaw,0).Vector();FVector Q=You->GetActorLocation()-Way*900;FHitResult H;if(S->GetWorld()->LineTraceSingleByObjectType(H,Q+FVector(0,0,120),Q-FVector(0,0,500),FCollisionObjectQueryParams(ECC_WorldStatic)))Q=H.ImpactPoint;
 B=S->Spawn(Q,Jogger,Hunting,true);UE_LOG(LogTemp,Display,TEXT("WARNTEST one comes from behind %s, %d"),*You->DisplayName,int32(B.IsValid()));
}
static struct FWarnStart{FWarnStart(){FWorldDelegates::OnWorldPostActorTick.AddLambda([](UWorld* W,ELevelTick,float D){static const bool On=FParse::Param(FCommandLine::Get(),TEXT("WarnTest"));static const float Die=[]{float V=0;FParse::Value(FCommandLine::Get(),TEXT("ElitesDie="),V);return V;}();if(!W||!W->IsGameWorld())return;
 // -ElitesDie=N: from second N on every elite is shot dead, the way a player would do it
 if(Die>0&&W->GetTimeSeconds()>Die&&W->GetNetMode()!=NM_Client)for(TActorIterator<AHollow> Z(W);Z;++Z)if(Z->Elite&&Z->Health>0){Z->Hit(99999,Z->GetActorForwardVector()*-1,2);if(Z->Health<=0)UE_LOG(LogTemp,Display,TEXT("ELITE %d is dead"),int32(Z->Elite));}
 if(!On)return;if(auto S=W->GetGameState<AField>();S&&S->HasAuthority())FBossKit::WarnTest(S,D);});}} WarnStart;
static struct FPassStart{FPassStart(){FWorldDelegates::OnWorldPostActorTick.AddLambda([](UWorld* W,ELevelTick,float D){static const bool On=FCString::Strifind(FCommandLine::Get(),TEXT("-JamPass="))!=nullptr;if(!On||!W||!W->IsGameWorld())return;if(auto S=W->GetGameState<AField>();S&&S->HasAuthority()&&S->District>=3)FBossKit::PassTest(S,D);});}} PassStart;
static struct FJamStart{FJamStart(){FWorldDelegates::OnWorldPostActorTick.AddLambda([](UWorld* W,ELevelTick,float D){static const bool On=FParse::Param(FCommandLine::Get(),TEXT("JamTest"));if(!On||!W||!W->IsGameWorld())return;if(auto S=W->GetGameState<AField>();S&&S->HasAuthority()&&S->District>=3)FBossKit::JamTest(S,D);});}} JamStart;
#endif
