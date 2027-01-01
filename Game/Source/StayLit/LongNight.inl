// The long night: laps, twists, elites, jobs, boons, special rounds and the end of the line. Included by Ward.cpp after Transit.inl.
//
// How hard a wave is comes from LongNight.h. The rules here run on the server; what the players see of them is in UI/LineHud.inl
// and UI/LitScreens.cpp, and the fields they read are replicated by AField and ARunner.
struct FSoul {float Shock=-9,Blast=-9,Burst=-9,Thorn=-9,Still=0;int32 Shots=0,Clean=0,Choice=0;bool Mate=false;}; // what the server remembers about one survivor. Clean: kills since last hurt, this round
struct FChill {TWeakObjectPtr<AHollow> Z;TWeakObjectPtr<ARunner> Who;float Left=0,Pace=1,Harm=0;};
struct FNight {
 TWeakObjectPtr<AField> Owner;TMap<TWeakObjectPtr<ARunner>,FSoul> Souls;TArray<FChill> Chills;
 struct FWick {FVector P;float Left;};TArray<FWick> Wicks;               // bodies about to burst
 struct FBag {TWeakObjectPtr<ARunner> Who;float Left;int32 What,More;};TArray<FBag> Bags; // luggage being opened
 int32 Wave=0,LastTwist=0,LastJob=0,Offered=-1,PackLeft=0,PackAt[2]={-1,-1},Elites=0;float Held=0,DarkIn=0,Poll=0;bool Live=false,Decided=false;};
static FNight& Long(AField* S){static FNight N;if(N.Owner.Get()!=S){N=FNight();N.Owner=S;}return N;}
static FSoul& Soul(AField* S,ARunner* P){return Long(S).Souls.FindOrAdd(P);}
static int32 CrewOf(const AField* S){int32 N=0;for(TActorIterator<ARunner> R(S->GetWorld());R;++R)N+=R->GetController()!=nullptr;return FMath::Max(1,N);}
static void NightFresh(AField* S){auto& N=Long(S);N=FNight();N.Owner=S;S->Twist=0;S->Job=0;S->JobDone=S->JobNeed=0;S->JobLeft=0;S->Finale=S->Vote=0;}
static void NightLeft(AField* S){auto& N=Long(S);N.Chills.Reset();N.Wicks.Reset();N.Live=false;N.PackLeft=0;S->Twist=0;S->Job=0;S->JobDone=S->JobNeed=0;}
// ---- what a gun does
static float LoadGain(const ARunner* P,int32 Slot){return 1+.1f*LoadTier(LoadBits(P->Loads,Slot));}
// The lasting strength of a gun, for the health of a boss. Double damage and boons that come and go are left out on purpose.
static float Punch(const ARunner* P,int32 Slot){return Forged(P,Slot)*RankGain(P->Rank)*LoadGain(P,Slot);}
static float BoonPower(const ARunner* P,const AField* S){
 if(!P->Boons)return 1;float K=1+.04f*BoonOf(P,BoonAdrenaline)*FMath::Min(5,P->Streak/5);if(P->Life<40)K+=.25f*BoonOf(P,BoonLastStand);
 if(P->Boons>>(BoonSteady*2))if(auto Q=Long(const_cast<AField*>(S)).Souls.Find(const_cast<ARunner*>(P))){if(Q->Still>.6f)K+=.15f*BoonOf(P,BoonSteady);if(Q->Mate)K+=.10f*BoonOf(P,BoonPack);}return K;
}
// One good hit from the gun in hand: what rounds and boons measure themselves by. A shotgun counts as five pellets.
static float OneHit(const ARunner* P,const AField* S){static const float Damage[]={58,18,34,ShotHarm*5,52,31};const int32 T=FMath::Clamp(P->Tool,0,5);return Damage[T]*SidearmPower(P)*Might(P,S)*Forged(P,T)*LoadGain(P,T)*BoonPower(P,S);}
// Damage that is not a bullet's own, with the kill counted like any other.
static void Extra(ARunner* P,AHollow* Z,float Harm){
 if(!Z||Z->Health<=0)return;Z->Killer()=P;Z->Hit(FMath::Max(1,FMath::RoundToInt(Harm)),(Z->GetActorLocation()-P->GetActorLocation()).GetSafeNormal());if(Z->Health>0)return;
 P->Credit(Z,false);P->XP+=10;if(P->GetController())P->Award(10,0,0);FFeatShot Tale;Tale.Fell(Z,false,0);FeatShot(P,Tale,P->Tool,false);
}
static void Jump_(ARunner* P,AField* S,AHollow* From,int32 Most,float Harm){
 TArray<FShotMark> Marks;const FVector At=From->Chest();for(auto O:ArcFrom(S,From,Most)){Marks.AddDefaulted_GetRef().Point=O->Chest();Extra(P,O,Harm);if(O->Health>0&&!O->Heavy()&&O->Active()&&O->Mood!=Rising)O->Become(Staggered,.5f);}
 if(Marks.Num())S->Volley(nullptr,At,9,Marks);
}
// After each shot that hit: Z is the first body it touched.
static void NightShot(ARunner* P,AField* S,AHollow* Z){
 const int32 Bits=LoadBits(P->Loads,P->Tool),Tier=LoadTier(Bits),Links=BoonOf(P,BoonChain);if((!Bits&&!Links)||!IsValid(Z))return;auto& Q=Soul(S,P);const float Now=S->GetWorld()->GetTimeSeconds(),One=OneHit(P,S);
 static const float Burn[]={0,.10f,.16f,.24f},Wait[]={0,.5f,.4f,.3f},Wide[]={0,170,210,260},Boom[]={0,.6f,.9f,1.3f},Slow[]={1,.62f,.48f,.34f},Crack[]={0,0,.7f,1.2f};
 switch(LoadKind(Bits)){
 case LoadFire:Ignite(S,Z,P,One*Burn[Tier],Tier-1);break;
 case LoadShock:if(Now-Q.Shock>.35f){Q.Shock=Now;Jump_(P,S,Z,1+Tier,One*(.4f+.2f*Tier));}break;
 case LoadFrost:if(Z->Health>0&&Z->Kind!=Titan){auto& All=Long(S).Chills;auto C=All.FindByPredicate([Z](const FChill& X){return X.Z.Get()==Z;});if(!C&&All.Num()<60){C=&All.AddDefaulted_GetRef();C->Z=Z;C->Pace=Z->Pace;}if(C){C->Who=P;C->Left=3;C->Harm=One*Crack[Tier];Z->Pace=C->Pace*(Z->Heavy()?.75f:Slow[Tier]);}}break;
 case LoadBlast:if(Now-Q.Blast>Wait[Tier]){Q.Blast=Now;const FVector At=Z->GetActorLocation();S->Effect(FxSplash,At,At,-80);S->Blast(At,Wide[Tier],0,FMath::RoundToInt(One*Boom[Tier]),P,Z);}break;
 }
 if(Links&&++Q.Shots>=7-Links){Q.Shots=0;Jump_(P,S,Z,Links+1,One*.5f);}
}
// ---- being hurt
static int32 NightHarm(ARunner* P,int32 Damage){
 const auto S=P->GetWorld()->GetGameState<AField>();float K=ArmorLets(P)*(S&&S->Transit?LapHarm(S->Wave):1.f);if(P->Life<40)K*=1-.12f*BoonOf(P,BoonLastStand);if(S&&BoonOf(P,BoonPack)&&Soul(S,P).Mate)K*=1-.07f*BoonOf(P,BoonPack);
 return FMath::Max(1,FMath::RoundToInt(Damage*K));
}
static void NightHurt(ARunner* P){
 P->Streak=0;const auto S=P->GetWorld()->GetGameState<AField>();if(!S||!P->HasAuthority())return;auto& Q=Soul(S,P);Q.Clean=0;const float Now=S->GetWorld()->GetTimeSeconds();
 if(const int32 N=BoonOf(P,BoonThorns);N&&P->Life>0&&Now-Q.Thorn>1){Q.Thorn=Now;const FVector At=P->GetActorLocation();S->Effect(FxShock,At,At,240+40*N);S->Blast(At,240+40*N,0,FMath::RoundToInt(OneHit(P,S)*N),P);}
}
// ---- kills
static float NightPay(const AField* S){return S&&S->Transit?1+.01f*TwistPay(S->Twist)+(S->Vote?.25f:0):1;}
static int32 JobPay(const AField* S){return FMath::RoundToInt((500+130*S->Wave)*NightPay(S)/50)*50;}
static void JobPaid(AField* S){
 S->JobDone=S->JobNeed;S->JobLeft=0;const int32 Pay=JobPay(S);for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(R->GetController()){R->Earn(Pay);R->Medal(MedalJob,S->Job);R->Note(NoteJob,Pay);}
 S->ForceNetUpdate();UE_LOG(LogTemp,Display,TEXT("NIGHT job %d done in wave %d, $%d each"),S->Job,S->Wave,Pay);
}
static bool JobOpen(const AField* S,int32 Which){return S->Phase==1&&S->Job==Which&&S->JobDone<S->JobNeed;}
static void JobCount_(AField* S,int32 To){if(To>S->JobDone){S->JobDone=FMath::Min(To,S->JobNeed);if(S->JobDone>=S->JobNeed)JobPaid(S);}}
static void NightCredit(ARunner* P,AField* S,AHollow* Z,bool Head){
 if(!S||!P->HasAuthority())return;auto& Q=Soul(S,P);Q.Clean++;const float Now=S->GetWorld()->GetTimeSeconds();
 if(Head&&JobOpen(S,JobHeads))JobCount_(S,S->JobDone+1);if(JobOpen(S,JobUntouched))JobCount_(S,Q.Clean);
 if(const int32 N=BoonOf(P,BoonVampire);N&&P->Life>0&&FVector::Dist(P->GetActorLocation(),Z->GetActorLocation())<500)P->Life=FMath::Max(P->Life,FMath::Min(MostLife(P),P->Life+3*N));
 if(!Head)return;
 if(const int32 N=BoonOf(P,BoonQuickHands);N&&P->Tool>=2&&P->Tool<=5&&P->ReloadTime<=0){int32* Stock=P->Spare(P->Tool);const int32 More=FMath::Min(FMath::Max(0,P->Holds(P->Tool)-P->Clip),Stock?FMath::Min(N,*Stock):N);P->Clip+=More;if(Stock)*Stock-=More;}
 if(const int32 N=BoonOf(P,BoonHollowPoint);N&&Now-Q.Burst>.2f){Q.Burst=Now;const FVector At=Z->GetActorLocation();S->Effect(FxSplash,At,At,-60);S->Blast(At,200+40*N,0,FMath::RoundToInt(OneHit(P,S)*.6f*N),P,Z);}
}
static void NightKilled(AField* S,AHollow* Z){
 auto& N=Long(S);if(Upgrade(S).Nuking)return;if(Z->Elite&&JobOpen(S,JobElites))JobCount_(S,S->JobDone+1);
 if(auto B=Upgrade(S).Fires.FindByPredicate([Z](const FBurning& X){return X.Z.Get()==Z;});B&&B->Spread>0){ // it jumps to whoever stands closest
  const FBurning Was=*B;B->Spread=0;TArray<AHollow*> Near;for(TActorIterator<AHollow> O(S->GetWorld());O;++O)if(*O!=Z&&O->Health>0&&FVector::DistSquared(O->GetActorLocation(),Z->GetActorLocation())<FMath::Square(380.))Near.Add(*O);
  Near.Sort([Z](const AHollow& A,const AHollow& C){return FVector::DistSquared(A.GetActorLocation(),Z->GetActorLocation())<FVector::DistSquared(C.GetActorLocation(),Z->GetActorLocation());});
  for(int32 i=0;i<FMath::Min(Was.Spread,Near.Num());i++)Ignite(S,Near[i],Was.Who.Get(),Was.Harm,Was.Spread-1);}
 if(const int32 i=N.Chills.IndexOfByPredicate([Z](const FChill& X){return X.Z.Get()==Z;});i>=0){const FChill C=N.Chills[i];N.Chills.RemoveAtSwap(i);if(C.Harm>0&&C.Who.IsValid()){const FVector At=Z->GetActorLocation();S->Effect(FxShock,At,At,130);S->Blast(At,220,0,FMath::RoundToInt(C.Harm),C.Who.Get(),Z);}}
 // In a volatile round the body goes up a moment later. The ring on the floor says where to be gone from.
 if(S->Twist&TwistVolatile&&Z->Kind!=Bloater&&!Z->Heavy()&&N.Wicks.Num()<12){const FVector At=Z->GetActorLocation()-FVector(0,0,Z->Hull->GetScaledCapsuleHalfHeight()-4);N.Wicks.Add({At,.85f});S->Effect(FxMark,At,At+FVector(0,0,85),-210);}
}
// ---- who comes
static uint8 AnyElite(const AField* S){return uint8(1+FMath::RandHelper(FMath::Min(EliteCount-1,2+LapOf(S->Wave))));}
static int32 NightKind(AField* S){
 auto& N=Long(S);if(S->Phase!=1)return -1;
 if(S->Twist&TwistHunted)for(int32& At:N.PackAt)if(At>=0&&S->Seed>=At){At=-1;N.PackLeft=4+CrewOf(S);S->PulseLeft=FMath::Max(S->PulseLeft,N.PackLeft);TArray<ARunner*> Up;for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(R->Life>0&&R->GetController())Up.Add(*R);if(Up.Num())S->Howl(Up[0]->GetActorLocation()+FVector(FMath::Cos(S->PulseAngle),FMath::Sin(S->PulseAngle),.1)*2200);}
 return N.PackLeft>0?FMath::FRand()<.6f?Sprinter:Jogger:-1;
}
static void MakeElite(AField* S,AHollow* Z,uint8 What){Z->Health=Z->Full=FMath::RoundToInt(Z->Health*(Z->Heavy()?1.f:FMath::Pow(1.3f,float(LapOf(S->Wave)))));Z->Elite=What;Long(S).Elites++;Z->ForceNetUpdate();}
static void StorySpawned(AField* S,AHollow* Z); // Campaign.inl
static void NightSpawned(AField* S,AHollow* Z){
 if(S->InStory()){StorySpawned(S,Z);return;}
 auto& N=Long(S);if(!S->Transit)return;const int32 Lap=LapOf(S->Wave),Mates=FMath::Clamp(CrewOf(S)-1,0,3);const bool Fits=Z->Kind<=Crawler;
 if(S->Twist&TwistSwarm&&!Z->Heavy())Z->Health=Z->Full=FMath::Max(1,FMath::RoundToInt(Z->Health*.55f));if(!Z->Heavy())Z->Pace*=1+FMath::Min(.2f,.05f*Lap)+.03f*Mates; // no more than fifty can be alive at once, so a crew gets faster ones and more elites instead
 uint8 What=0;const bool Pack=N.PackLeft>0;if(Pack)N.PackLeft--;if(!Fits)return;
 if(Pack)What=AnyElite(S);else if(S->Twist&TwistPlated&&FMath::FRand()<.45f)What=ElitePlated;
 else if(S->Job==JobElites&&N.Elites<S->JobNeed+2&&S->Seed%4==3)What=AnyElite(S);
 else if(S->Wave>=7&&FMath::FRand()<FMath::Min(.15f,.02f+.03f*Lap)*(1+.4f*Mates)+(S->Finale==1&&S->JobDone>=2?.12f:0))What=AnyElite(S);
 if(What)MakeElite(S,Z,What);
}
// ---- a round begins and ends
static void NightWave(AField* S){
 auto& N=Long(S);const int32 W=S->Wave,Crew=CrewOf(S);const bool Boss=S->BossWave(W);N.Live=true;N.Elites=N.PackLeft=0;N.PackAt[0]=N.PackAt[1]=-1;N.Held=0;N.DarkIn=3;S->Twist=0;S->Job=0;S->JobDone=S->JobNeed=0;S->JobLeft=0;
 for(auto& Q:N.Souls){Q.Value.Clean=0;if(auto R=Q.Key.Get())R->Loads&=~15;}if(!S->Transit)return;
 if(LineEnd(S)&&Boss){S->Finale=1;S->JobDone=1;S->BossIn=1e6f;UE_LOG(LogTemp,Display,TEXT("NIGHT the last stand begins"));} // the boss waits for his part of it
 else{
  if(const int32 Lap=LapOf(W);Lap>0){
   for(int32 k=0;k<(Lap>=3?2:1);k++){TArray<int32> Can;for(int32 i=0;i<7;i++){const int32 B=1<<i;if(B&(N.LastTwist|S->Twist)||(Boss&&B&(TwistSwarm|TwistHunted|TwistDark))||(B==TwistRunners&&S->Twist&TwistSwarm)||(B==TwistSwarm&&S->Twist&TwistRunners))continue;Can.Add(B);}if(Can.Num())S->Twist|=Can[FMath::RandHelper(Can.Num())];}
   N.LastTwist=S->Twist;}
  if(int32 Told=0;FParse::Value(FCommandLine::Get(),TEXT("Twist="),Told))S->Twist=Told;
  if(W>=4&&!Boss){
   do S->Job=uint8(FMath::RandRange(1,JobCount-1));while(S->Job==N.LastJob||(S->Job==JobElites&&W<7));if(int32 Told=0;FParse::Value(FCommandLine::Get(),TEXT("Job="),Told))S->Job=uint8(FMath::Clamp(Told,1,JobCount-1));N.LastJob=S->Job;const int32 Many=S->HordeTarget();
   S->JobNeed=S->Job==JobHeads?FMath::Max(6,Many*3/10):S->Job==JobHold?35:S->Job==JobUntouched?FMath::Min(30,12+W/2):S->Job==JobElites?3+Crew:1;if(S->Job==JobFast)S->JobLeft=30+Many/(1.1f*FMath::Pow(float(Crew),.6f));}
  if(S->Twist&TwistHunted){const int32 Many=S->HordeTarget();N.PackAt[0]=Many/4;N.PackAt[1]=Many*3/5;}
 }
 S->HordeRemaining=S->HordeTarget();S->ForceNetUpdate();UE_LOG(LogTemp,Display,TEXT("NIGHT wave %d lap %d crew %d: %d come, %d at once, twist %d, job %d need %d in %.0f s, finale %d"),W,LapOf(W),Crew,S->HordeTarget(),HordeCap(W,S->Crowd(),S->Difficulty,Boss&&S->Finale!=1),S->Twist,S->Job,S->JobNeed,S->JobLeft,S->Finale);
}
static void NightOver(AField* S){
 auto& N=Long(S);N.Live=false;N.PackLeft=0;N.Wicks.Reset();S->Twist=0;
 if(S->Job==JobFast&&S->JobDone<S->JobNeed&&S->JobLeft>0){S->JobDone=1;JobPaid(S);}else if(S->Finale!=1&&S->JobDone<S->JobNeed)S->Job=0;
 for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(const int32 B=BoonOf(*R,BoonBanker);B&&R->GetController()){const int32 Pay=FMath::Min(2500*B,R->Cash*6*B/100);if(Pay>0){R->Earn(Pay);R->Note(NoteBank,Pay);}}
}
// ---- the end of the line
// Called when a stop is cleared. True when the train has to wait for the crew's answer.
static bool NightCleared(AField* S){
 auto& N=Long(S);if(N.Decided){N.Decided=false;S->Finale=0;S->JobDone=S->JobNeed=0;S->JobLeft=0;return false;}
 TArray<ARunner*> All;for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(R->GetController())All.Add(*R);
 if(S->Towns>=3&&S->Towns%3==0)for(auto R:All)R->Medal(MedalLap,S->Towns/3);
 if(!LineEnd(S))return false;
 S->Finale=2;S->Vote=0;S->Twist=0;S->Job=0;S->JobNeed=All.Num();S->JobDone=0;S->JobLeft=40;S->LineCue=3;S->LineSaid=0;S->Phase=0;S->Clock=60;S->Points+=10000;
 for(auto R:All){Soul(S,R).Choice=0;if(R->Life<=0)R->Stand(50,3);R->Earn(10000);R->Medal(MedalFinale,1);R->Note(NoteFinale,S->Towns/3);}
 S->ForceNetUpdate();UE_LOG(LogTemp,Display,TEXT("NIGHT the line is finished after wave %d, %d stops"),S->Wave,S->Towns+1);return true;
}
static void StepVote(AField* S,float D){
 auto& N=Long(S);S->Clock=FMath::Max(S->Clock,20.f);S->JobLeft-=D;int32 All=0,Cast=0,Ride=0;for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(R->GetController()){All++;const int32 C=Soul(S,*R).Choice;Cast+=C>0;Ride+=C==2;}
 S->JobNeed=All;S->JobDone=Ride;if(Cast<All&&S->JobLeft>0)return;
 // More than half of those who answered. Nobody is kept in the night by a tie or by silence.
 if(Ride*2>Cast){S->Vote=1;N.Decided=true;S->LineCleared();}else{S->Phase=3;S->ForceNetUpdate();}UE_LOG(LogTemp,Display,TEXT("NIGHT %d of %d ride on: %s"),Ride,Cast,S->Vote?TEXT("the train is called"):TEXT("home"));
}
// ---- boons
static void TakeBoon(ARunner* P,int32 Boon){
 P->BoonOffer=0;if(Boon<0||Boon>=BoonCount||BoonOf(P,Boon)>=3)return;P->Boons+=1<<(Boon*2);if(Boon==BoonMarrow&&P->Life>0)P->Life+=25;P->ApplyGait(P->GaitMode);
 if(P->GetController()){P->Medal(MedalBoon,Boon|BoonOf(P,Boon)<<8);P->Note(NoteBoon,Boon);}P->ForceNetUpdate();UE_LOG(LogTemp,Display,TEXT("NIGHT %s takes boon %d, now %d"),*P->DisplayName,Boon,BoonOf(P,Boon));
}
static void OfferBoons(AField* S,ARunner* P){
 TArray<int32> Can;for(int32 i=0;i<BoonCount;i++)if(BoonOf(P,i)<3&&(i!=BoonPack||CrewOf(S)>1))Can.Add(i);
 P->BoonOffer=0;for(int32 k=0;k<3&&Can.Num();k++){const int32 j=FMath::RandHelper(Can.Num());P->BoonOffer|=(Can[j]+1)<<(k*5);Can.RemoveAt(j);}P->ForceNetUpdate();
}
static constexpr float BoonLate=8; // seconds before the end of the tunnel at which chance decides: the pack is close by then
static void StepBoons(AField* S,ATrain& T){
 auto& N=Long(S);if(T.Part()!=ERun::Tunnel)return;const float A=T.Age();
 if(N.Offered!=T.Trips&&A>1.5f){N.Offered=T.Trips;for(auto& Q:T.Riders)if(auto R=Q.Get();R&&R->GetController())OfferBoons(S,R);}
 if(A>T.Wait-BoonLate)for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(R->BoonOffer){int32 Many=0;for(int32 k=0;k<3;k++)Many+=(R->BoonOffer>>(k*5)&31)>0;TakeBoon(*R,(R->BoonOffer>>(FMath::RandHelper(FMath::Max(1,Many))*5)&31)-1);}
}
static void NightUse(ARunner* P,AField* S,int32 Act){
 if(Act>=190&&Act<=194){if(P->AtCrate())LineBuy(P,Act-166);return;}
 if(Act>=200&&Act<=202){if(const int32 B=P->BoonOffer>>((Act-200)*5)&31)TakeBoon(P,B-1);return;}
 if((Act==205||Act==206)&&S->Finale==2)Soul(S,P).Choice=Act-204;
}
// The number a purchase is sent as. The page, the server and the self-test must agree on it.
static int32 BuyCode(int32 Which){return Which<16?40+Which:Which<24?154+Which:166+Which;}
// ---- lost luggage. The odds are printed on the page; it is paid for with cash earned by killing and nothing else.
static const int32 LuckOdds[LuckCount]={16,22,12,12,8,8,8,9,4,1};static const TCHAR* const PerkNames[]={TEXT("Fast hands"),TEXT("Body armor"),TEXT("Quick feet"),TEXT("Second wind"),TEXT("Field medic"),TEXT("Scavenger"),TEXT("Deep pockets")};
static bool LuckBusy(const ARunner* P){
 if(!P->HasAuthority())return Lit::LuckSpins();const auto S=P->GetWorld()->GetGameState<AField>();if(!S)return false;for(const auto& B:Long(S).Bags)if(B.Who.Get()==P)return true;return false;
}
static void LuckOpen(ARunner* P){
 const auto S=P->GetWorld()->GetGameState<AField>();int32 Roll=FMath::RandHelper(100),What=0;while(What<LuckCount-1&&Roll>=LuckOdds[What])Roll-=LuckOdds[What++];int32 More=0;TArray<int32> Can;
 P->Loads=(P->Loads&~15)|FMath::Min(15,(P->Loads&15)+1);
 if(What==LuckPerk){for(int32 i=0;i<7;i++)if(PerkRank(P,i)<5)Can.Add(i);if(Can.Num())More=Can[FMath::RandHelper(Can.Num())];}
 else if(What==LuckForge){for(int32 i:ForgeSlot)if(P->Owned&(1<<i)&&P->Tier(i)<15)Can.Add(i);if(Can.Num())More=Can[FMath::RandHelper(Can.Num())];}
 else if(What==LuckLoad){for(int32 i:ForgeSlot)if(P->Owned&(1<<i)&&LoadTier(LoadBits(P->Loads,i))<3)Can.Add(i);if(Can.Num()){const int32 Slot=Can[FMath::RandHelper(Can.Num())],Kind=LoadKind(LoadBits(P->Loads,Slot));More=Slot|(Kind?Kind:FMath::RandRange(1,4))<<4;}}
 else Can.Add(0);if(!Can.Num())What=LuckRoll;
 Long(S).Bags.Add({P,2.f,What,More});if(P->GetController())P->Note(NoteLuck,What|More<<8);UE_LOG(LogTemp,Display,TEXT("NIGHT luggage %d %d for %s"),What,More,*P->DisplayName);
}
static void LuckGive(ARunner* P,AField* S,int32 What,int32 More){
 switch(What){
 case LuckCash:P->Earn(600);break;case LuckRoll:P->Earn(2500);break;case LuckJackpot:P->Earn(25000);break;
 case LuckAmmo:for(int32 T=2;T<=5;T++)if(P->Owned&(1<<T)){P->Rounds[T]=P->Holds(T);if(auto Q=P->Spare(T))*Q=P->Carries(T);}if(P->Tool>=2&&P->Tool<=5){P->Clip=P->Holds(P->Tool);P->ReloadTime=0;}break;
 case LuckDamage:S->Fury=FMath::Max(S->Fury,30.f);break;case LuckDouble:S->Bonus=FMath::Max(S->Bonus,30.f);break;
 case LuckPerk:if(!(P->Perks>>More&1))P->Perks|=1<<More;else if(PerkRank(P,More)<5)P->PerkRanks+=1<<(More*4);P->ApplyGait(P->GaitMode);break;
 case LuckForge:if(P->Tier(More)<15)P->Forge+=1<<(More*4);break;
 case LuckLoad:{const int32 Slot=More&15,Kind=More>>4,Tier=FMath::Min(3,LoadTier(LoadBits(P->Loads,Slot))+1);P->Loads=(P->Loads&~(15<<(Slot*4)))|((Kind-1)*3+Tier)<<(Slot*4);if(P->GetController())P->Medal(MedalForge,Slot|Kind<<8);break;}
 }
 P->ForceNetUpdate();
}
// ---- every frame, on the server
static FVector JobSpot(const AField* S){ // where to stand for JobHold. Every machine works it out for itself
 const FVector A=S->Armory,C=S->Clinic;const FVector Shop=A.IsZero()?C:C.IsZero()?A:S->Wave%2?A:C;return !Shop.IsZero()?Shop:!S->Depot.IsZero()?S->Depot:S->Caches.Num()?S->Caches[S->Wave%S->Caches.Num()]:FVector(Bench);
}
static bool InSpot(const ARunner* P,const AField* S){const FVector Q=JobSpot(S);return P->Life>0&&FVector::Dist2D(P->GetActorLocation(),Q)<850&&FMath::Abs(P->GetActorLocation().Z-90-Q.Z)<320;}
static void EconomyTest(AField* S);
static void StepNight(AField* S,float D){
 auto& N=Long(S);static const bool Table=FParse::Param(FCommandLine::Get(),TEXT("EconomyTest"));static bool Shown=false;if(Table&&!Shown&&S->Constructed==S->District){Shown=true;EconomyTest(S);}
 if(S->Phase==1&&N.Wave!=S->Wave){N.Wave=S->Wave;NightWave(S);}else if(N.Live&&S->Phase!=1)NightOver(S);if(S->Wave==0)N.Wave=0;
 if(S->Finale==2&&S->LineCue==3){static const bool Auto=FParse::Param(FCommandLine::Get(),TEXT("LineAuto"));if(Auto&&S->JobLeft<36)for(TActorIterator<ARunner> R(S->GetWorld());R;++R)Soul(S,*R).Choice=2;StepVote(S,D);if(S->Phase>=3)return;}
 if(S->Train)StepBoons(S,*S->Train);
 for(int32 i=N.Bags.Num()-1;i>=0;i--)if((N.Bags[i].Left-=D)<=0){const auto B=N.Bags[i];N.Bags.RemoveAt(i);if(auto P=B.Who.Get())LuckGive(P,S,B.What,B.More);}
 for(int32 i=N.Wicks.Num()-1;i>=0;i--)if((N.Wicks[i].Left-=D)<=0){const FVector At=N.Wicks[i].P;N.Wicks.RemoveAt(i);static const float Skill[]={.7f,1,1.25f,1.55f};S->Effect(FxSplash,At,At,-150);S->Blast(At,210,FMath::RoundToInt(20*Skill[FMath::Clamp(S->Difficulty,0,3)]),FMath::RoundToInt(60*Toughness(S->Wave,true,false)),nullptr);}
 for(int32 i=N.Chills.Num()-1;i>=0;i--){auto& C=N.Chills[i];auto Z=C.Z.Get();if(!Z||Z->Health<=0){N.Chills.RemoveAtSwap(i);continue;}if((C.Left-=D)<=0){Z->Pace=C.Pace;N.Chills.RemoveAtSwap(i);}}
 for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(R->GetController()){auto& Q=Soul(S,*R);Q.Still=R->GetVelocity().Size2D()<60?Q.Still+D:0;}
 if((N.Poll-=D)<=0){N.Poll=.25f;for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(R->Boons){if(BoonOf(*R,BoonAdrenaline)&&!R->Ours())R->ApplyGait(R->GaitMode);bool Mate=false;for(TActorIterator<ARunner> O(S->GetWorld());O;++O)Mate|=*O!=*R&&O->Life>0&&FVector::Dist(O->GetActorLocation(),R->GetActorLocation())<1200;Soul(S,*R).Mate=Mate;}}
 if(S->Phase!=1)return;
 if(JobOpen(S,JobHold)){bool In=false;for(TActorIterator<ARunner> R(S->GetWorld());R;++R)In|=R->GetController()&&InSpot(*R,S);if(In){N.Held+=D;JobCount_(S,FMath::FloorToInt(N.Held));}}
 if(S->Job==JobFast&&S->JobLeft>0)S->JobLeft=FMath::Max(0.f,S->JobLeft-D);
 // Harrow Street has no sky to darken, so there the current fails, again and again.
 if(S->Twist&TwistDark&&S->District==4&&(N.DarkIn-=D)<=0){N.DarkIn=17;S->Effect(FxDark,Bench,Bench,7);}
 if(S->Finale==1){const int32 Many=S->HordeTarget();
  if(S->JobDone==1&&S->Seed>=Many*2/5){S->JobDone=2;S->BossIn=.5f;S->ForceNetUpdate();UE_LOG(LogTemp,Display,TEXT("NIGHT the boss joins the last stand"));}
  else if(S->JobDone==2&&!S->BossDue&&!S->Chief){S->JobDone=3;S->Seed=FMath::Min(S->Seed,Many*7/10);S->Reinforce=2.5f;S->ForceNetUpdate();UE_LOG(LogTemp,Display,TEXT("NIGHT the last rush"));}}
}
// ---- -EconomyTest: one careful survivor with a rifle who always buys the cheapest thing in town, on paper.
static void EconomyTest(AField* S){
 ARunner* P=nullptr;for(TActorIterator<ARunner> R(S->GetWorld());R;++R)P=*R;if(!P)return;static const int32 Kinds[]={5,6,7,8,9,10,11};static const float Skill[]={.8f,1.f,1.2f,1.45f};const int32 Was=S->District,Before=S->Wave;static const TCHAR* const Hard[]={TEXT("Recruit"),TEXT("Normal"),TEXT("Hard"),TEXT("Nightmare")};
 for(int32 Hardness:{0,1,2})for(int32 Crew=1;Crew<=4;Crew++){
  const int32 Scale=CrewScale(Crew);int32 Cash=0,Rank=0,Tier=0,Load=0,Perk[7]={},Dry=0,Late=0,Hits=0,Few=99,Run=0,Runs=0;float Held=0;bool Rifle=false;
  for(int32 W=1;W<=39;W++){
   const int32 Stop=(W-1)/3,Turn=Stop%6,Town=LineOrder[Turn<=3?Turn:6-Turn];const bool Boss=W%3==0,End=Boss&&Stop>=6&&Turn==0;const float Tough=Toughness(W,true,false),Hp=72*Skill[Hardness]*Tough,One=(Rifle?31:34)*RankGain(Rank)*(1+.35f*Tier)*(1+.1f*Load);
   const int32 Many=HordeSize(W,Scale,Hardness,true,Boss&&!End),Cap=HordeCap(W,Scale,Hardness,Boss&&!End),Need=FMath::CeilToInt(Hp/One);const float Share=float(Many)/Crew,Danger=LapOf(W)>0&&!End?1.27f:1,Stay=W>21?.25f:0; // riding on after the win pays a quarter more
   const int32 Pay=FMath::RoundToInt(Share*(72+8*FMath::Min(Need,4))*(Danger+Stay)*(Perk[5]?1.15f+.1f*Perk[5]:1))+300+100*W+(Boss?3000+500*(W/3-1):0)+(W>=4&&!Boss?int32((500+130*W)*Danger*.6f):0)+(W==22?10000:0);Cash+=Pay;
   S->District=Town;S->Wave=W;int32 Cheap=0,Dear=0,Spent=0;FString Bought;
   for(int32 Try=0;Try<40;Try++){
    int32 Best=0,What=-1;Cheap=Dear=0;const auto See=[&](int32 Id,int32 Price){if(!TownStock(P,Id)||Price<=0)return;Dear=FMath::Max(Dear,Price);if(!Cheap||Price<Cheap)Cheap=Price;if(Price<=Cash&&(!Best||Price<Best)){Best=Price;What=Id;}};
    if(!Rifle)See(2,3000);if(Rank<4||Endless(P))See(4,RankPrice(Rank));if(Rifle&&Tier<15)See(18,ForgePrice(2,Tier));for(int32 i=0;i<7;i++)if(Perk[i]<5)See(Kinds[i],PerkPrice(i,Perk[i]+1));if(Load<3&&Rifle)See(24+Turn%4,LoadPrice(Load+1));
    if(What<0)break;Cash-=Best;Spent+=Best;Bought+=FString::Printf(TEXT(" %d"),What);if(What==2)Rifle=true;else if(What==4)Rank++;else if(What==18)Tier++;else if(What>=24)Load++;else Perk[What-5]++;
   }
   Dry+=!Cheap;if(W>21){const float Of=float(Cash)/Pay;Late+=!Cheap;Held=FMath::Max(Held,Of);Run=Of>2?Run+1:0;Runs=FMath::Max(Runs,Run);Hits=FMath::Max(Hits,Need);Few=FMath::Min(Few,Need);}UE_LOG(LogTemp,Display,TEXT("ECONOMY %-9s crew %d wave %2d lap %d map %d: %3d come %2d at once, health %4.0f heavy %5.0f, %d shots of %4.0f, bites x%.2f, earned %6d spent %6d left %6d, for sale from %d to %d,%s"),Hard[Hardness],Crew,W,LapOf(W),Town,Many,Cap,Hp,620*Skill[Hardness]*Toughness(W,true,true),Need,One,LapHarm(W),Pay,Spent,Cash,Cheap,Dear,*Bought);
  }
  UE_LOG(LogTemp,Display,TEXT("ECONOMY %s crew %d: rebuilt %d times, damage rank %d, rounds %d, waves with nothing left to buy: %d. From wave 22: %d of them, at most %.1f waves' pay kept, over two for %d waves in a row, %d to %d shots"),Hard[Hardness],Crew,Tier,Rank,Load,Dry,Late,Held,Runs,Few,Hits);
 }
 S->District=Was;S->Wave=Before;
}
// ---- on each player's own screen
namespace Lit {
struct FNews {int32 What=-1,More=0;double At=-99;};
static FNews& LuckNews(){static FNews N;return N;}static FNews& JobNews(){static FNews N;return N;}static FNews& BankNews(){static FNews N;return N;}
static constexpr float LuckTurns=2;
bool LuckSpins(){return FPlatformTime::Seconds()-LuckNews().At<LuckTurns;}
static FString LuckName(int32 What,int32 More){
 switch(What){case LuckCash:return TEXT("$600 IN A SOCK");case LuckRoll:return TEXT("A ROLL OF NOTES: $2,500");case LuckAmmo:return TEXT("AMMUNITION FOR EVERY GUN");case LuckDamage:return TEXT("DOUBLE DAMAGE, 30 SECONDS");case LuckDouble:return TEXT("DOUBLE CASH, 30 SECONDS");case LuckJackpot:return TEXT("SOMEBODY'S LIFE SAVINGS: $25,000");
 case LuckPerk:return FString(PerkNames[FMath::Clamp(More,0,6)]).ToUpper()+TEXT(", ONE RANK UP");case LuckForge:return FString(TEXT("THE "))+FString(SlotNames[FMath::Clamp(More,0,5)]).ToUpper()+TEXT(" REBUILT, ONE MARK UP");case LuckLoad:return FString(LoadNames[FMath::Clamp(More>>4,0,4)]).ToUpper()+TEXT(" ROUNDS FOR THE ")+FString(SlotNames[FMath::Clamp(More&15,0,5)]).ToUpper();}
 static const TCHAR* Junk[]={TEXT("A WET UMBRELLA"),TEXT("NINE LEFT SHOES"),TEXT("A TROMBONE, BENT"),TEXT("SOMEONE'S TAX PAPERS"),TEXT("A WEDDING CAKE, OLD")};return Junk[int32(LuckNews().At)%5];
}
FString LuckSays(){
 const auto& N=LuckNews();const double Age=FPlatformTime::Seconds()-N.At;if(N.What<0||Age>9)return TEXT("Nobody is coming back for it.");if(Age>=LuckTurns)return LuckName(N.What,N.More);if(Calm())return TEXT("Opening it...");
 const int32 k=int32(Age*(Age<1.3?11:5));static const int32 Show[]={LuckForge,LuckRubbish,LuckRoll,LuckPerk,LuckDamage,LuckLoad,LuckAmmo,LuckJackpot,LuckDouble,LuckCash};const int32 W=Show[k%10];return LuckName(W,W==LuckForge?3+k%3:W==LuckLoad?(1+k%4)<<4|5:k%7);
}
int32 LuckGood(){const auto& N=LuckNews();return LuckSpins()||N.What<0||FPlatformTime::Seconds()-N.At>9?0:N.What==LuckRubbish?-1:N.What>=LuckPerk?2:1;}
FString LuckChances(){return TEXT("Rubbish 16%.  $600 22%.  $2,500 12%.  Ammunition 12%.  Double damage 8%.  Double cash 8%.  Perk rank 8%.  Gun rebuild 9%.  Special rounds 4%.  $25,000 1%.");}
static void NightNote(ARunner* P,uint8 Kind,int32 A){
 const double Now=FPlatformTime::Seconds();auto F=AGunFX::Get(P);
 if(Kind==NoteLuck){LuckNews()={A&255,A>>8,Now};if(F)F->Cue(TEXT("Draw"),1.1f,.7f);}
 else if(Kind==NoteFinale){P->CareerGain(20000);JobNews()={100,A,Now};}
 else if(Kind==NoteJob)JobNews()={1,A,Now};else if(Kind==NoteBank)BankNews()={1,A,Now};else if(Kind==NoteBoon&&F)F->Cue(TEXT("RayCell"),.9f,1.2f);
}
// The twelve boons in the words of the picking screen. N is the rank it would bring.
FString BoonName(int32 i){static const TCHAR* N[]={TEXT("MARROW"),TEXT("HOLLOW POINT"),TEXT("ADRENALINE"),TEXT("VAMPIRE"),TEXT("LAST STAND"),TEXT("LOOTER"),TEXT("QUICK HANDS"),TEXT("THORNS"),TEXT("CHAIN"),TEXT("BANKER"),TEXT("STEADY"),TEXT("PACK")};return i>=0&&i<BoonCount?N[i]:TEXT("");}
FString BoonLine(int32 i,int32 N){
 switch(i){
 case BoonMarrow:return FString::Printf(TEXT("You have %d health instead of 100."),100+25*N);
 case BoonHollowPoint:return FString::Printf(TEXT("A head shot that kills bursts, and hurts everything within %.1f metres."),(200+40*N)*.01f);
 case BoonAdrenaline:return FString::Printf(TEXT("Every five kills without a scratch: %d%% more damage and %d%% more speed. Up to five times."),4*N,3*N);
 case BoonVampire:return FString::Printf(TEXT("Every kill within five metres gives back %d health."),3*N);
 case BoonLastStand:return FString::Printf(TEXT("Below 40 health you hit %d%% harder and are hurt %d%% less."),25*N,12*N);
 case BoonLooter:return FString::Printf(TEXT("Your kills leave %d%% more drops, and double damage and double cash last %d seconds longer."),50*N,8*N);
 case BoonQuickHands:return FString::Printf(TEXT("A head shot that kills puts %d %s back in the gun."),N,N==1?TEXT("round"):TEXT("rounds"));
 case BoonThorns:return FString::Printf(TEXT("When something hurts you, a shock hits everything within %.1f metres, once a second."),(240+40*N)*.01f);
 case BoonChain:return FString::Printf(TEXT("Every %s hit jumps to %d more."),N==1?TEXT("sixth"):N==2?TEXT("fifth"):TEXT("fourth"),N+1);
 case BoonBanker:return FString::Printf(TEXT("After every wave you earn %d%% on the cash you kept, up to $%s."),6*N,*FText::AsNumber(2500*N).ToString());
 case BoonSteady:return FString::Printf(TEXT("Stand still for a moment and you hit %d%% harder."),15*N);
 case BoonPack:return FString::Printf(TEXT("Within twelve metres of a teammate you hit %d%% harder and are hurt %d%% less."),10*N,7*N);}
 return FString();
}
TArray<FBoonCard> BoonCards(const ARunner* P){TArray<FBoonCard> A;for(int32 k=0;k<3;k++)if(const int32 B=P->BoonOffer>>(k*5)&31){const int32 Has=BoonOf(P,B-1);A.Add({BoonName(B-1),BoonLine(B-1,Has+1),B-1,Has});}return A;}
FString BoonsHeld(const ARunner* P){FString A;for(int32 i=0;i<BoonCount;i++)if(const int32 N=BoonOf(P,i))A+=(A.IsEmpty()?TEXT(""):TEXT(",  "))+BoonName(i)+(N>1?FString::Printf(TEXT(" %d"),N):FString());return A;}
float BoonLeft(const ARunner* P){const auto S=P->GetWorld()->GetGameState<AField>();return S&&IsValid(S->Train)?FMath::Max(0.f,S->Train->Wait-BoonLate-S->Train->Age()):0;}
int32 Asked(const ARunner* P){const auto S=P?P->GetWorld()->GetGameState<AField>():nullptr;return !S||S->Phase>=3||S->District<0||P->Life<=0?0:P->BoonOffer?1:S->Finale==2&&!S->Vote?2:0;}
// Fog and dark belong to the picture, so every machine makes its own from the round it is told about.
static void NightAir(AField* S,float D){
 static const void* Of=nullptr;static float Base=0,Thick=0,Gloom=0,Moon=1,Soft=0,Fill=1,Sky=1;auto A=S->Air.Get();if(!A||!A->Fog.IsValid()){Of=nullptr;return;}if(Of!=A){Of=A;Base=A->FogPower;Moon=A->MoonPower;Soft=A->ScatterPower;Fill=A->FillPower;Sky=A->SkyPower;Thick=Gloom=0;}
 // The lamps of a dark round go out in Atmosphere.inl; the sky over the three towns goes with them, or nobody would need a flashlight.
 if(const float Night_=S->Twist&TwistDark&&S->District!=4?1.f:0.f;Night_!=Gloom){Gloom=FMath::FInterpConstantTo(Gloom,Night_,D,.4f);const float Snow=S->District==3?Tune(TEXT("SnowDark="),.25f):1.f; // snow throws back what little is left
  A->MoonPower=Moon*(1-(1-.1f*Snow)*Gloom);A->ScatterPower=Soft*(1-(1-.12f*Snow)*Gloom);A->FillPower=Fill*(1-(1-.2f*Snow)*Gloom);A->SkyPower=Sky*(1-(1-.15f*Snow)*Gloom);
  if(A->Moon.IsValid())A->Moon->SetIntensity(A->MoonPower);if(A->Dome.IsValid())A->Dome->SetScalarParameterValue(TEXT("Level"),A->SkyPower);}
 const float Want=S->Twist&TwistFog?1.f:0.f;if(Want==Thick)return;Thick=FMath::FInterpConstantTo(Thick,Want,D,.28f);const float More=S->District==6?3.f:S->District==3?Tune(TEXT("SnowFog="),26):S->District==5?10.f:Tune(TEXT("HallFog="),40),Now=Base*(1+More*Thick);
 if(S->District==3){A->FogPower=Now;A->FogSeen=-1;}else A->Fog->SetFogDensity(Now); // on Skybreak the blizzard keeps moving it, from this
}
static void NightStep(ARunner* P,AField* S,float D){
 if(!P->Ours()||Hosting()||S->District<0)return;NightAir(S,D);auto F=AGunFX::Get(P);const auto PC=Cast<APlayerController>(P->GetController());
 // A question opens its page by itself, once. The keys 1 to 3 answer it, and closing it leaves the crate key to bring it back.
 static int32 Was=0;const int32 Ask=Asked(P);if(Ask!=Was){Was=Ask;if(P->Menu==3)if(auto UI=ULitUI::Get())UI->Rebuild();if(Ask&&P->Menu==0)P->Menu=3;else if(!Ask&&P->Menu==3&&!P->AtCrate())P->Menu=0;}
 if(Ask&&P->Menu==3&&PC){static const FKey K[]={EKeys::One,EKeys::Two,EKeys::Three};for(int32 k=0;k<(Ask==1?3:2);k++)if(PC->WasInputKeyJustPressed(K[k]))P->Use(Ask==1?200+k:205+k,FRotator::ZeroRotator);}
 {static double Told=0;const auto& N=LuckNews();if(N.What>=0&&!LuckSpins()&&Told!=N.At){Told=N.At;if(F)F->Cue(N.What==LuckRubbish?TEXT("Dry0"):TEXT("RayCell"),1.1f,N.What>=LuckPerk?.8f:1.2f);}}
 // The doors: a bell at thirty, fifteen and ten seconds, then one stroke for each of the last five. Heard in the menus too.
 static int32 Last=-1;const FLine L=LineOf(P);const int32 Left=L.Cleared&&L.Part==int32(ERun::Open)?FMath::CeilToInt(L.Left):-1;
 if(Left!=Last){const bool Bell=Left==30||Left==15||Left==10,Beat=Left>0&&Left<=5;if(Bell||Beat){if(auto Q=LineSound(TEXT("DoorBell")))UGameplayStatics::PlaySound2D(P,Q,L.Aboard?.45f:Beat?1.f:1.25f,Beat?1.25f+.05f*(5-Left):1);UE_LOG(LogTemp,Display,TEXT("LINE bell at %d, aboard %d"),Left,int32(L.Aboard));}Last=Left;}
}
}
