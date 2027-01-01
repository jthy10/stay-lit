// When a boss comes, what it pays, and its health bar. Included by Ward.cpp after Feats.inl.
// The boss itself is in Bosses.inl. Add -BossTest to a run with -Arena=N to check all of it.
struct FChief {const TCHAR *Name,*Line,*Tip;};
static ESurface SurfaceOf(const FHitResult& H);
namespace Night {void BossStill(AHollow* Z,float Seconds);int32 BossLap(const AField* S);void BossPace(AField* S,float D);int32 BossTimes(const AField* S,const AHollow* Z);bool BossHigh(const AField* S,const AHollow* Z,int32 k);float BossShare(const AHollow* Z);uint8 BossState(const AHollow* Z,const ARunner* Who);void BossTold(AHollow* Z,uint8 What);uint8 BossSurface(const FHitResult& H){return uint8(SurfaceOf(H));}} // the rest in BossKit.inl
// Met again in the same match a boss has learned something, and is introduced by it.
static const FChief& ChiefOf(int32 Map,int32 Lap=0){
 static const FChief Six[3]={{TEXT("PATIENT ZERO"),TEXT("The first one never left the hospital. Run."),TEXT("Never stop. Corners slow her, and her chest opens when she misses.")},{TEXT("PATIENT ZERO"),TEXT("She remembers which way you ran."),TEXT("She leaps twice now. Turn off both marks, then hit her open chest.")},{TEXT("PATIENT ZERO"),TEXT("Nobody has outrun her this often."),TEXT("Three leaps, and she reaches twice. Slide under her arms and her chest opens.")}},
  Five[3]={{TEXT("THE FOREMAN"),TEXT("He is still burning."),TEXT("When he glows, get out of his sight or hurt him.")},{TEXT("THE FOREMAN"),TEXT("The fire never went out. It grew."),TEXT("Two walls and a faster furnace from the start. Know where you will hide.")},{TEXT("THE FOREMAN"),TEXT("There is hardly any man left in the fire."),TEXT("Three walls from the start: left, right and left again. Hide sooner.")}},
  Three[3]={{TEXT("THE OPERATOR"),TEXT("A dead soldier, still at his post."),TEXT("Run sideways from the laser. Hit him while he reloads.")},{TEXT("THE OPERATOR"),TEXT("He has studied how you move."),TEXT("The laser waits ahead of you now. Turn back or stop short.")},{TEXT("THE OPERATOR"),TEXT("He is done waiting for you."),TEXT("He walks as he fires, and smoke hides where he goes. Hit him while he reloads.")}},
  Four[3]={{TEXT("THE MOTORMAN"),TEXT("Last train. All the current is in him now."),TEXT("Jump the rings, leave the marks, hit him when he shorts out.")},{TEXT("THE MOTORMAN"),TEXT("Back on duty, with more current than before."),TEXT("It comes down ahead of you now. Turn, stop or slide past the marks.")},{TEXT("THE MOTORMAN"),TEXT("The whole line runs through him."),TEXT("Jump the rings on the floor, slide under the violet ones.")}};
 const int32 k=FMath::Clamp(Lap,0,2);return Map==6?Six[k]:Map==5?Five[k]:Map==4?Four[k]:Three[k];
}
static const FChief& ChiefOf(const AHollow* Z){return ChiefOf(Z->Variation,BossLap(Z->GetWorld()->GetGameState<AField>()));}
static float Punch(const ARunner* P,int32 Slot); // everything lasting that has been put into a gun (LongNight.inl)
// How hard the crew hits next to one that has bought nothing: the best gun of each, averaged.
static float CrewPower(const AField* S){
 float Sum=0;int32 Crew=0;for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(R->GetController()&&!R->Bot){float Best=1;for(int32 i=0;i<6;i++)if(R->Owned&(1<<i))Best=FMath::Max(Best,Punch(*R,i));Sum+=Best;Crew++;}
 return Crew?Sum/Crew:1;
}
static float StoryBoss(const AField* S);static bool StoryBossAt(AField* S,FVector& P); // Campaign.inl
static int32 ChiefFullHealth(const AField* S,int32 Map){
 // About 60 to 110 seconds of fighting, for one survivor or four, with a plain gun at wave 5 or one rebuilt four times at wave 30. The Motorman
 // has less of it and is far harder to stay alive around. It follows what the crew can deal: later waves add to it, but never past what
 // their guns can keep up with, and rebuilt guns always gain on it a little.
 int32 Crew=0;for(TActorIterator<ARunner> R(S->GetWorld());R;++R)Crew+=R->GetController()&&!R->Bot;
 static const float Skill[]={.75f,1,1.25f,1.6f},Motor[]={.55f,.75f,1.15f,1.6f};const float Power=CrewPower(S),Wave=S->Transit?S->Wave<=3?(Map==4?.65f:.5f):FMath::Min(3.f,1+.3f*(S->Wave/3-2)):FMath::Min(3.f,1+.45f*FMath::Max(0,S->Wave/5-1));
 const float Grown=FMath::Clamp(Wave,FMath::Min(Wave,1.f)*FMath::Max(1.f,Power*.9f),1.9f*Power),Hands=Crew<=1?1.f:Crew==2?1.6f:1.6f+.8f*(Crew-2);
 return FMath::RoundToInt((Map==4?6600:8800)*(Map==4?Motor:Skill)[FMath::Clamp(S->Difficulty,0,3)]*Grown*Hands*StoryBoss(S)*(Map==3?OperatorShare(S->District):1.f)); // Motor: see MotorHarm in Bosses.inl
}
// The other boss, for the one already known as Chief.
static AHollow* OtherChief(const AField* S,const AHollow* But){for(TActorIterator<AHollow> Z(S->GetWorld());Z;++Z)if(*Z!=But&&Z->Kind==Titan&&Z->Health>0&&!Z->IsActorBeingDestroyed())return *Z;return nullptr;}
// -ElitePose: one of each in a row before the camera, for pictures. They hold their places but do everything else.
static void PoseElites(AField* S,float D){
 static float At=0;static bool Made=false;static TArray<TPair<TWeakObjectPtr<AHollow>,FVector>> All;ARunner* P=nullptr;for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(R->GetController()){P=*R;break;}if(!P||(At+=D)<6)return;
 static float Far=700;static int32 Kind=Walker;if(!Made){Made=true;FParse::Value(FCommandLine::Get(),TEXT("EliteFar="),Far);FParse::Value(FCommandLine::Get(),TEXT("EliteKind="),Kind);const FRotator Yaw(0,P->GetControlRotation().Yaw,0);
  for(int32 i=0;i<5;i++){const FVector Q=P->GetActorLocation()+Yaw.Vector()*(Far+(i==4?90:0))+Yaw.RotateVector(FVector::RightVector)*(i==4?320:(i-1.5)*150);FHitResult H;if(!S->GetWorld()->LineTraceSingleByObjectType(H,Q+FVector(0,0,150),Q-FVector(0,0,500),FCollisionObjectQueryParams(ECC_WorldStatic)))continue;
   if(auto Z=S->Spawn(H.ImpactPoint,Kind,Hunting,true)){Z->Elite=i==4?0:i+1;Z->SetActorRotation(FRotator(0,Yaw.Yaw+180,0));All.Add({Z,Z->GetActorLocation()});UE_LOG(LogTemp,Display,TEXT("ELITE %d stands at %s"),int32(Z->Elite),*H.ImpactPoint.ToCompactString());}}}
 TArray<AHollow*> Others;for(TActorIterator<AHollow> O(S->GetWorld());O;++O)if(!All.ContainsByPredicate([&](const TPair<TWeakObjectPtr<AHollow>,FVector>& Q){return Q.Key.Get()==*O;}))Others.Add(*O);for(auto O:Others)O->Destroy(); // nobody else in the picture
 for(auto& Q:All)if(auto Z=Q.Key.Get();Z&&Z->Health>0)Z->SetActorLocation(Q.Value,false,nullptr,ETeleportType::TeleportPhysics);
}
void AField::StepBoss(float D){
 static const bool Test=FParse::Param(FCommandLine::Get(),TEXT("BossTest"))||FParse::Param(FCommandLine::Get(),TEXT("EliteTest"));if(Test)BossCheck(D);static const bool Paced=FParse::Param(FCommandLine::Get(),TEXT("BossPace"));if(Paced)BossPace(this,D);static const bool Posing=FParse::Param(FCommandLine::Get(),TEXT("ElitePose"));if(Posing)PoseElites(this,D);
 static const bool Mortal=FParse::Param(FCommandLine::Get(),TEXT("Mortal"));if(Mortal)for(TActorIterator<ARunner> R(GetWorld());R;++R){if(R->Immunity>5)R->Immunity=0;if(R->Life>0)R->Life=100;} // staged pictures with someone who can be hit
 // From the third time round a second boss, from another town, joins the first after a while. Pair: the one it will join.
 static TWeakObjectPtr<AHollow> Pair,Known;static float PairIn=0;static int32 KnownVar=0,DueVar=0;
 // One of two was taken away because it was stuck: the other carries on, and the lost one comes back as what it was.
 if(BossDue&&ChiefHealth>0&&!Chief)if(auto Left=OtherChief(this,nullptr)){Chief=Left;DueVar=Left->Variation==District&&KnownVar?KnownVar:District;ForceNetUpdate();}
 if(auto Two=IsValid(Chief)?OtherChief(this,Chief):nullptr){Known=Two;KnownVar=Two->Variation==District?Chief->Variation:Two->Variation;}
 if(Phase!=1){Pair=nullptr;KnownVar=DueVar=0;return;}
 static bool Twin=FParse::Param(FCommandLine::Get(),TEXT("PairTest"));if(Twin&&!BossDue&&IsValid(Chief)){Twin=false;Pair=Chief;PairIn=8;} // -PairTest: a staged boss gets company too
 const bool Joins=!BossDue&&Pair.IsValid()&&Pair.Get()==Chief&&Chief->Health>0&&(PairIn-=D)<=0;
 if(!Joins&&(!BossDue||(BossIn-=D)>0))return;(Joins?PairIn:BossIn)=.25f;
 TArray<ARunner*> Up;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->GetController())Up.Add(*R);if(Up.IsEmpty()||!TownNav.IsValid())return;
 ARunner* Target=Up[FMath::RandHelper(Up.Num())];const FVector Around=Target->GetActorLocation();FVector P;BossTries++;
 bool Found=InStory()&&ChiefHealth<=0&&StoryBossAt(this,P);if(!Found)Found=FindSpawn(Around,Closest(),Closest()*FMath::Min(4.f,1.8f+.08f*BossTries),-1,P);
 if(!Found&&BossTries>50){ // nowhere hidden for over ten seconds: anywhere he can walk from will do
  const auto& Cost=TownNav->Route(Target,Around-FVector(0,0,90),GetWorld()->GetTimeSeconds());
  for(int32 i=0;i<80&&!Found&&TownNav->Nodes.Num();i++){
   const int32 C=FMath::RandHelper(TownNav->Nodes.Num());if(!Cost.IsValidIndex(C)||Cost[C]==FTownNav::Far)continue;const FVector At=TownNav->Point(C);
   if(FVector::Dist2D(At,Around)<900||GetWorld()->OverlapBlockingTestByChannel(At+FVector(0,0,97),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(35,87)))continue;P=At;Found=true;}
 }
 if(!Found)return;
 // One that was taken away because it was stuck comes back exactly as hurt as it was.
 const bool Back=!Joins&&ChiefHealth>0;const int32 Home=District,Lap=BossLap(this);int32 Which=Back&&DueVar?DueVar:Home;if(Joins)for(int32 i=0;i<LineStops;i++){Which=LineOrder[(Wave/3+i)%LineStops];if(Which!=Home)break;}
 District=Which;auto Z=Spawn(P,Titan,Hunting,true);District=Home;if(!Z)return; // made for the town it comes from
 Z->Full=Back?ChiefFull:ChiefFullHealth(this,Which);if(Joins)Z->Full=Z->Full*45/100;Z->Health=Back?ChiefHealth:Z->Full;if(!Joins)ChiefHealth=DueVar=0;
 Z->SetActorRotation((Around-P).Rotation());Z->Prey=Target;Z->ForceNetUpdate();BossTries=0;if(Joins)Pair=nullptr;else{if(!Chief)Chief=Z;BossDue=false;}if(!Joins&&!Back&&Lap>=2&&(!Transit||Towns>=2*LineStops)){Pair=Z;PairIn=14;}ForceNetUpdate();
 if(!Back&&!InStory())Effect(FxChiefIn,P+FVector(0,0,95),P,0);
 UE_LOG(LogTemp,Display,TEXT("BOSS %s %s at %s with %d of %d, lap %d"),ChiefOf(Z).Name,Back?TEXT("returns"):Joins?TEXT("joins"):TEXT("arrives"),*P.ToCompactString(),Z->Health,Z->Full,Lap);
}
void AField::ChiefFell(AHollow* Z){
 if(!Chief||Chief==Z)Chief=OtherChief(this,Z);BossDue=ChiefHealth>0;const int32 Pay=3000+500*FMath::Max(0,Wave/(Transit?3:5)-1);Points+=2000;
 for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController()&&!R->Bot){R->Earn(InStory()?Pay/2:Pay);R->Feat(Lit::NBoss,Z->Variation,R->FeatIn&&!(R->FeatBits&Lit::MDown)?1:0);}
 PulseLeft=0;Reinforce=FMath::Max(Reinforce,6.f);Effect(FxChiefDown,Z->GetActorLocation(),Z->GetActorLocation(),0);ForceNetUpdate();
 UE_LOG(LogTemp,Display,TEXT("BOSS down, wave %d, $%d each"),Wave,Pay);
}
template<class FT,class FC,class FR> static void DrawBossHud(ARunner* P,AField* S,float W,float H,float F,const FT& Text,const FC& Centered,const FR& Rect){
 static TWeakObjectPtr<AHollow> Was;static float Trail=1,Shown=0,Came=-99;static int32 CameWave=-1;
 const float Now=S->GetWorld()->GetTimeSeconds(),D=FMath::Clamp(S->GetWorld()->GetDeltaSeconds(),0.f,.1f);AHollow* Z=S->Chief.Get();const bool On=IsValid(Z)&&Z->Health>0&&Z->Full>0;static TWeakObjectPtr<AHollow> Named;
 const auto Two=On?OtherChief(S,Z):nullptr;static TWeakObjectPtr<AHollow> Second;const auto& Who=On?ChiefOf(Z):ChiefOf(S->District);
 const auto Paper=Lit::Cream(),Ember=Lit::Ember();
 if(On&&Was.Get()!=Z){Was=Z;Trail=float(Z->Health)/Z->Full;if(CameWave!=S->Wave||Came>Now){CameWave=S->Wave;Came=Now;Named=Z;}} // one that comes back is not announced twice
 if(Two&&Second.Get()!=Two&&Was.Get()!=Two&&Now>=Came+3.6f){if(!Second.IsValid()||Second->Variation!=Two->Variation){CameWave=S->Wave;Came=Now;Named=Two;}Second=Two;}
 Shown=FMath::FInterpConstantTo(Shown,On?1.f:0.f,D,3);
 if(On&&Shown>0){
  const float K=FMath::Clamp(float(Z->Health)/Z->Full,0.f,1.f);Trail=K>Trail?K:FMath::Max(K,Trail-D*FMath::Max(.05f,(Trail-K)*1.4f));
  const float X=.335f,Wide=.33f,Y=.178f,Tall=.0115f;const bool Late=K<.5f;const FLinearColor Blood=Late?FLinearColor(1,.17f,.05f)*(.85f+.15f*FMath::Sin(Now*7)):FLinearColor(.72f,.055f,.035f);
  Rect(X-.004f,Y-.036f,Wide+.008f,Tall+.044f,FLinearColor(.006f,.008f,.01f,.62f*Shown));
  Centered(Who.Name,.5f,Y-.033f,1.45f,(Late?Ember:Paper).CopyWithNewOpacity(Shown));
  Rect(X,Y,Wide,Tall,FLinearColor(.03f,.03f,.035f,.9f*Shown));Rect(X,Y,Wide*Trail,Tall,FLinearColor(.95f,.80f,.55f,.55f*Shown));Rect(X,Y,Wide*K,Tall,Blood.CopyWithNewOpacity(Shown));
  Rect(X+Wide*.5f-.0008f,Y-.003f,.0016f,Tall+.006f,Paper.CopyWithNewOpacity(.9f*Shown));
  // While the Foreman stokes: how far his health has to come down to break it.
  static float Break=-1;if(Z->Variation!=5||Z->Trick!=Raging)Break=-1;else{
   if(Break<0)Break=FMath::Max(0.f,float(Z->Health)/Z->Full-StokeShare);
   if(K>Break){const float Blink=.65f+.35f*FMath::Sin(Now*14);Rect(X+Wide*Break,Y,Wide*(K-Break),Tall,FLinearColor(1,.72f,.16f,Blink*Shown));Rect(X+Wide*Break-.0012f,Y-.006f,.0024f,Tall+.012f,FLinearColor(1,.9f,.5f,Shown));Centered(TEXT("GET BEHIND SOMETHING, OR BREAK IT"),.5f,Y+Tall+.012f,1.25f,FLinearColor(1,.72f,.2f,Shown));}
  }
  // His other two attacks start at your feet or behind the gun, so they are named as well.
  static float Told=-9;static uint8 Last=0;if(Z->Variation==5&&(Z->Trick==Volleying||Z->Trick==Slamming)){Told=Now;Last=Z->Trick;}
  if(Z->Variation==5&&Z->Trick!=Raging&&Last&&Now>=Told&&Now-Told<(Last==Volleying&&Z->Trick!=Slamming?3.f:.1f))Centered(Last==Volleying?(BossLap(S)>=2?TEXT("FIRE FOLLOWS YOU. KEEP MOVING"):TEXT("FIRE FOLLOWS ONE OF YOU. KEEP MOVING")):TEXT("RUN FOR THE GAP"),.5f,Y+Tall+.012f,1.25f,FLinearColor(1,.72f,.2f,Shown));
  // The Motorman's high rings are new to whoever sees them, and have to be answered at once.
  if(Z->Variation==4&&Z->Trick==Slamming&&BossHigh(S,Z,-1))Centered(TEXT("JUMP THE LOW RINGS. SLIDE UNDER THE VIOLET ONES"),.5f,Y+Tall+.012f,1.25f,FLinearColor(.80f,.52f,1,Shown));
  // The Operator and Patient Zero: what is happening, and how much it takes to break it off.
  static float Need=-1;static uint8 Before=0;static float Since=0;const uint8 State=BossState(Z,P);if(State!=Before){Before=State;Since=Now;Need=-1;}if(Since>Now)Since=Now;
  const float Share=BossShare(Z);if(Share<=0)Need=-1;else{if(Need<0)Need=FMath::Max(0.f,float(Z->Health)/Z->Full-Share);if(K>Need){Rect(X+Wide*Need,Y,Wide*(K-Need),Tall,FLinearColor(1,.72f,.16f,(.65f+.35f*FMath::Sin(Now*14))*Shown));Rect(X+Wide*Need-.0012f,Y-.006f,.0024f,Tall+.012f,FLinearColor(1,.9f,.5f,Shown));}}
  // With two of them the more pressing word wins: held first, then reached for, then whatever the first one does.
  uint8 Tell=State;if(Two){const uint8 Other=BossState(Two,P);if(Other==5||!Tell||((Other==4||Other==12)&&Tell!=5))Tell=Other;}
  if(Tell){
   FString Say;const FLinearColor Warn(1,.72f,.2f,Shown),Good(.55f,1,.45f,Shown);
   switch(Tell){case 1:Say=BossLap(S)>0?TEXT("TAKING AIM AHEAD OF YOU. TURN BACK"):TEXT("TAKING AIM. RUN SIDEWAYS OR HURT HIM");break;case 2:Say=TEXT("FIRE ALONG YOUR COVER. LEAVE ON THE SIDE IT HAS PASSED");break;case 3:Say=TEXT("RELOADING. HIT HIM NOW");break;
    case 4:Say=TEXT("SHE REACHES FOR YOU. RUN, OR HURT HER");break;case 5:Say=FString::Printf(TEXT("TAP %s TO FIGHT FREE"),*Lit::KeyName(Lit::Jumping).ToUpper());break;case 6:Say=TEXT("SHE HAS ONE OF YOU. SHOOT HER IN THE HEAD");break;case 7:Say=TEXT("HER CHEST IS OPEN. HIT HER NOW");break;case 8:Say=TEXT("RUN OFF THE MARK");break;
    case 9:Say=TEXT("HE IS OFF BALANCE. HIT HIM NOW");break;case 10:Say=TEXT("HIS FISTS. STEP BACK OR HIT HIM FIRST");break;case 11:Say=TEXT("HE HAS ONE OF YOU DOWN. GET HIM OFF");break;case 12:Say=TEXT("HE LEAPS. OUT OF HIS WAY");break;}
   Centered(*Say,.5f,Y+Tall+.012f,Tell==5?1.7f:1.25f,Tell==3||Tell==7||Tell==9?Good:Warn);}
  // The second one, smaller, under the first.
  if(Two&&Two->Full>0){const float Q=FMath::Clamp(float(Two->Health)/Two->Full,0.f,1.f),Y2=Y+.09f;Rect(X+.05f,Y2-.028f,Wide-.1f,.042f,FLinearColor(.006f,.008f,.01f,.55f*Shown));Centered(ChiefOf(Two).Name,.5f,Y2-.026f,1.05f,Paper.CopyWithNewOpacity(.9f*Shown));Rect(X+.055f,Y2,Wide-.11f,.008f,FLinearColor(.03f,.03f,.035f,.9f*Shown));Rect(X+.055f,Y2,(Wide-.11f)*Q,.008f,FLinearColor(.72f,.055f,.035f,Shown));}
 }
 const float Age=Now-Came;
 if(Age>=0&&Age<3.6f&&CameWave==S->Wave&&MiddleFree(5)){const float A=FMath::Clamp(FMath::Min(Age*4,(3.6f-Age)*1.6f),0.f,1.f);const auto& Title=Named.IsValid()?ChiefOf(Named.Get()):Who;const float Down=Two?.045f:0;Centered(Title.Name,.5f,.25f+Down,4.2f,FLinearColor(.95f,.16f,.06f,A));Centered(Title.Line,.5f,.352f+Down,1.6f,Paper.CopyWithNewOpacity(A));}
}
// -BossTest: a boss wave from start to finish, moved along by hand. Runs in under a minute of game time. -Lap and -PaceHard choose the meeting and the difficulty.
void AField::BossCheck(float D){
 static int32 Leg=0,Bad=0,Move=0,Kept=0,KeptFull=0,Purse=0,Looks=0;static float At=0,Clock_=0;static bool Began=false;
 static TSet<TWeakObjectPtr<AHollow>> Known;ARunner* P=nullptr;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController()){P=*R;break;}
 if(!P||!TownNav.IsValid()||Leg==9)return;static const int32 Hard=[]{int32 N=-1;FParse::Value(FCommandLine::Get(),TEXT("PaceHard="),N);return N;}();if(Hard>=0)Difficulty=Hard;Clock_+=D;At+=D;static int32 Harm=0;Harm+=FMath::Max(0,100-P->Life);static const bool Elites=FParse::Param(FCommandLine::Get(),TEXT("EliteTest"));if(Elites&&Leg<20){if(At<4)return;Leg=20;At=0;Marathon=true;}static bool Stung=false;static int32 Least=100;Least=FMath::Min(Least,P->Life);if(P->Life<100&&Chief&&Chief->Trick)Stung=true;P->Life=100;
 for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Kind==Titan&&Z->Variation==District)Known.Add(*Z); // not the one that joins him later on
 const auto Say=[&](const FString& What,bool Good){Bad+=!Good;UE_LOG(LogTemp,Display,TEXT("BOSS %s %s"),Good?TEXT("PASS"):TEXT("FAIL"),*What);};
 const auto Go=[&](int32 To){Leg=To;At=0;};
 const auto Alone=[&]{TArray<AHollow*> Out;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(*Z!=Chief&&Z->Health>0)Out.Add(*Z);for(auto Z:Out)Z->Destroy();Owed.Reset();Seed=FMath::Max(Seed,HordeTarget());};
 const auto Finish=[&]{UE_LOG(LogTemp,Display,TEXT("BOSS TEST done, %d failed, %.0f s"),Bad,Clock_);Leg=9;if(auto PC=Cast<APlayerController>(P->GetController()))PC->ConsoleCommand(TEXT("quit"));};
 if(Clock_>(Elites?120:District==4||District==5?(BossLap(this)>1?260:210):330)){Say(FString::Printf(TEXT("ran out of time at step %d"),Leg),false);Finish();return;}
 // Somewhere on open floor in plain sight of the survivor.
 const auto Put=[&](double Min,double Max){
  const FVector Sole=P->GetActorLocation()-FVector(0,0,P->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());int32 Best=-1,Seen=0;
  for(int32 i=0;i<TownNav->Nodes.Num();i++){const FVector Q=TownNav->Point(i);const double G=FVector::Dist2D(Q,Sole);
   if(G<Min||G>Max||FMath::Abs(Q.Z-Sole.Z)>70||!TownNav->Sight(Q,Sole))continue;FHitResult H;
   if(GetWorld()->LineTraceSingleByObjectType(H,Q+FVector(0,0,165),P->GetActorLocation()+FVector(0,0,55),FCollisionObjectQueryParams(ECC_WorldStatic))||GetWorld()->OverlapBlockingTestByChannel(Q+FVector(0,0,97),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(35,87)))continue;
   if(FMath::RandHelper(++Seen)==0)Best=i;}
  if(Best<0)return false;Chief->SetActorLocation(TownNav->Point(Best)+FVector(0,0,93),false,nullptr,ETeleportType::TeleportPhysics);Chief->Settle();Chief->Prey=P;Chief->Shock=0;Chief->Become(Hunting);return true;};
 switch(Leg){
 case 0:if(At<3)return;Marathon=true;Wave=4;Phase=0;Next();BossIn=1;Seed=HordeTarget();Say(TEXT("wave 5 is a boss wave"),Wave==5&&BossDue);Go(1);break;
 case 1:if(!Chief&&At<20)return;Say(TEXT("boss arrives and is known"),Chief!=nullptr);if(!Chief){Finish();return;}Began=false;Move=0;Looks=0;Go(District==5?11:District==3?12:District==6?13:2);break;
 case 2:{ // each move in turn
  P->Immunity=9;Alone();if(!Chief){Say(TEXT("boss still there"),false);Finish();return;}
  const TCHAR* Names[]={TEXT("first move"),TEXT("second move"),TEXT("third move"),TEXT("fourth move"),TEXT("fifth move")};const int32 Many=BossMoves(District);
  if(!Began){if(Chief->Trick)return;const bool Near=District==4&&Move==1;if(!Put(Near?230:560,Near?330:1100)){if(++Looks>20){Say(FString(Names[Move])+TEXT(" (no open floor)"),false);Looks=0;if(++Move>=Many)Go(3);}return;}Chief->NextMove=Move;Chief->TrickCool=0;Began=true;At=0;Looks=0;return;}
  const uint8 Want=BossMove(District,Move);
  if(Chief->Trick==Want||At>4){Say(Names[Move],Chief->Trick==Want);if(Chief->Trick==Want)Go(8);else if(++Move>=Many)Go(3);Began=false;}
  break;}
 case 8:P->Immunity=9;if(!Chief){Say(TEXT("boss survived his own move"),false);Finish();return;}if(Chief->Trick&&At<(BossLap(this)>1?13:7))return;Say(FString::Printf(TEXT("move %d ends after %.1f s"),Move+1,At),!Chief->Trick);++Move;if(Move>=5&&District==4){Move=0;Began=false;Go(10);}else Go(Move>=BossMoves(District)?3:2);break;
 case 10:{ // the Motorman's current: what it hits, and that each way out of it works
  static const TCHAR* What[]={TEXT("the rings sting whoever stands"),TEXT("a jump clears the rings"),TEXT("the fan hits whoever stands"),TEXT("stepping into each gap clears the fans")};static bool Moved=false;static int32 Steps=0;static FVector Spot;
  Alone();if(!Chief){Say(TEXT("boss still there"),false);Finish();return;}static int32 Tries=0;const uint8 Trick_=Move%4<2?Slamming:Raging;const bool Late=Move>=4;const FString Which=FString(What[Move%4])+(Late?TEXT(", angry"):TEXT(""));static bool Again=false;static FVector Post;if(!Move&&!Began&&!Tries++)Post=P->GetActorLocation();
  if(!Began){P->Immunity=9;if(FVector::Dist2D(P->GetActorLocation(),Post)>60)P->SetActorLocation(Post,false,nullptr,ETeleportType::TeleportPhysics);if(Chief->Trick||!P->GetCharacterMovement()->IsMovingOnGround()||!Put(Move%4<2?230:700,Move%4<2?330:1000)){if(At>8){Say(Which+TEXT(" (no open floor)"),false);Move=Late?8:4;Go(Late?4:3);}return;}Chief->NextMove=Move%4<2?1:0;Chief->TrickCool=0;Began=true;Moved=Again=Stung=false;Steps=0;Spot=P->GetActorLocation();At=0;return;}
  P->Immunity=Chief->Trick==Trick_?0:9;
  Chief->NextStrike=9; // the strikes that follow him about have no part in this
  // One jump for each ring, a third of a second before it arrives. Under the high ones a crouch, which is what a slide is.
  if(Move%4==1&&Chief->Trick==Trick_){const float Due=Chief->TrickFor-1-RingTime(Steps)-FVector::Dist2D(P->GetActorLocation(),Chief->GetActorLocation())/RingPace;const bool High=Steps<BossTimes(this,Chief)&&BossHigh(this,Chief,Steps);const auto Low=[&](bool Down){if(auto PC=Cast<APlayerController>(P->GetController()))PC->InputKey(FInputKeyEventArgs::CreateSimulated(Lit::Key(Lit::Crouching),Down?IE_Pressed:IE_Released,Down?1.f:0.f));};static bool Held=false;if(High&&Due>-.45f){if(!Held)Low(Held=true);Moved=true;if(Due>.12f){Steps++;Low(Held=false);}}}
  if(Move%4==1&&Chief->Trick==Trick_&&Steps<BossTimes(this,Chief)&&!BossHigh(this,Chief,Steps)&&Chief->TrickFor-1>=RingTime(Steps)+FVector::Dist2D(P->GetActorLocation(),Chief->GetActorLocation())/RingPace-.34f){Moved=true;Steps++;P->LaunchCharacter(FVector(0,0,730),true,true);}
  // The first fan of a pair leaves gaps fifteen degrees off its middle, and the second one leaves the middle free once the first is by.
  static float Wait=0;if(Move%4==3&&Chief->Trick==Trick_&&Chief->TrickStep>Steps&&(Wait+=FApp::GetDeltaTime())>=(Steps%2?.25f:0.f)){Wait=0;Moved=true;Steps=Chief->TrickStep;const FVector From=Chief->GetActorLocation();const double G=FVector::Dist2D(Spot,From);
   const auto Try=[&](float Turn){FVector Q=From+FRotator(0,Turn,0).RotateVector(Chief->TrickAt)*G;Q.Z=Spot.Z;P->SetActorLocation(P->GetActorLocation(),false);P->SetActorLocation(Q,true);return FVector::Dist2D(P->GetActorLocation(),Q)<25;};
   if(Steps%2){if(!Try(15)){P->SetActorLocation(Spot,false);Try(-15);}}else P->SetActorLocation(Spot,false);}
  if(Chief->Trick||At<1)return;Say(Which,Stung==(Move%2==0)&&(Moved||Move%2==0));Began=false;At=0;if(++Move%4==0)Go(Late?4:3);
  break;}
 case 11:{ // the Foreman's fire: what it burns, and that each way out of it works. The last two are with him angry.
  static const TCHAR* What[]={TEXT("the furnace burns whoever he sees"),TEXT("cover keeps the furnace off"),TEXT("enough damage breaks the furnace"),TEXT("following fire burns whoever stands"),TEXT("running keeps ahead of following fire"),TEXT("the fire line burns whoever stands"),TEXT("the gap in the fire line is safe"),TEXT("two fire lines burn whoever stands, angry"),TEXT("both gaps are safe, angry")};
  static const uint8 Which[]={0,0,0,1,1,2,2,2,2};static bool Moved=false,Runs=false;static int32 Steps=0,Tries=0;static float Wait=0;static FVector Post,Spot;const double Tall=P->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
  const auto Done=[&](const FString& Rest,bool Good){Say(FString(What[Move])+Rest,Good);Began=Runs=false;Tries=0;At=0;if(++Move==7)Go(3);else if(Move==9)Go(4);};
  const auto Free=[&](const FVector& Q){return !GetWorld()->OverlapBlockingTestByChannel(Q+FVector(0,0,97),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(35,87));};
  const auto Jump=[&](const FVector& Sole){P->SetActorLocation(Sole+FVector(0,0,Tall+3),false,nullptr,ETeleportType::TeleportPhysics);P->GetCharacterMovement()->StopMovementImmediately();Moved=true;Steps++;};
  Alone();if(!Chief){Say(TEXT("boss still there"),false);Finish();return;}const uint8 Want=BossMove(5,Which[Move]);
  if(!Began){ // back to the same post each time, with nothing burning
   P->Immunity=9;ClearHazards();Chief->Embers.Reset();Chief->Burnt.Reset();Chief->Trick=NoTrick;if(!Move&&!Tries)Post=P->GetActorLocation();
   if(FVector::Dist(P->GetActorLocation(),Post)>60)P->SetActorLocation(Post,false,nullptr,ETeleportType::TeleportPhysics);
   if(At<.3f)return;if(Tries>=30||At>8){Done(TEXT(" (no open floor)"),false);return;}
   if(!P->GetCharacterMovement()->IsMovingOnGround()||!Put(560,1100))return;
   Tries++;Chief->NextMove=Which[Move];Chief->TrickCool=0;Began=true;At=0;return;}
  if(!Runs){ // a place where this move does not fit: try another
   P->Immunity=9;if(Chief->Trick==Want){Runs=true;Moved=Stung=false;Least=100;Steps=0;Wait=0;Spot=P->GetActorLocation()-FVector(0,0,Tall);At=0;}else if(Chief->Trick||At>1){Began=false;At=0;}return;}
  // On a later lap he starts the way he is when angry: two walls of fire, and fire that follows while he goes on.
  P->Immunity=0;const int32 Now_=Move;const bool Lapped=BossLap(this)>0;const int32 Gaps_=Now_==8||(Now_==6&&Lapped)?(BossLap(this)>1?3:2):1;if(Now_==4&&Lapped&&!Chief->Trick)Chief->TrickCool=9;
  if(Now_==1&&!Moved&&At>1){ // the nearest floor he cannot see
   int32 Best=-1;double Close=FMath::Square(1800.);for(int32 i=0;i<TownNav->Nodes.Num();i++){const FVector Q=TownNav->Point(i);const double G=FVector::DistSquared(Q,Spot);if(G>=Close||FMath::Abs(Q.Z-Spot.Z)>200)continue;FHitResult H;bool Hid=true;
     for(const double Up:{Tall,Tall+50})Hid&=GetWorld()->LineTraceSingleByObjectType(H,Chief->GetActorLocation()+FVector(0,0,45),Q+FVector(0,0,Up+3),FCollisionObjectQueryParams(ECC_WorldStatic));if(Hid&&Free(Q)){Close=G;Best=i;}}
   if(Best>=0)Jump(TownNav->Point(Best));else{Done(TEXT(" (no cover near)"),false);return;}}
  if(Now_==2&&!Moved&&At>1){Moved=true;Chief->Hit(FMath::CeilToInt(Chief->Full*StokeShare)+1,FVector::ForwardVector);return;}
  if(Now_==2&&Moved&&!Chief->Trick){const int32 Had=Chief->Health;const bool Out=Chief->Mood==Staggered;Chief->Hit(100,FVector::ForwardVector);Done(FString::Printf(TEXT(", then 100 hurts him %d"),Had-Chief->Health),Out&&!Stung&&Had-Chief->Health==160);Chief->Health=Chief->Full;return;}
  if(Now_==4&&(Wait-=D)<=0){ // a sprint's worth of ground each time, to somewhere not burning
   Wait=.4f;const FVector Here=P->GetActorLocation()-FVector(0,0,Tall);int32 Best=-1,Seen=0;
   for(int32 i=0;i<TownNav->Nodes.Num();i++){const FVector Q=TownNav->Point(i);const double G=FVector::Dist2D(Q,Here);if(G<180||G>280||FMath::Abs(Q.Z-Here.Z)>70)continue;
    if(Chief->Embers.ContainsByPredicate([&](const TPair<FVector,float>& E){return FVector::Dist2D(E.Key,Q)<150;})||Acids.ContainsByPredicate([&](const FAcid& A){return FVector::Dist2D(A.P,Q)<A.Radius+25;})||!TownNav->Sight(Here,Q)||!Free(Q))continue;if(FMath::RandHelper(++Seen)==0)Best=i;}
   if(Best>=0)Jump(TownNav->Point(Best));}
  if((Now_==6||Now_==8)&&At>.3f&&Steps<Gaps_&&Chief->Settled.Num()>=Steps){ // into the first gap, and into the second once the first wall is by
   const FVector From=Chief->GetActorLocation(),Told=Chief->Grip;const double Turn=Steps%2?Told.Z:Told.Y,G=FVector::Dist2D(Spot,From)/FMath::Cos(FMath::DegreesToRadians(Turn));FVector Q=From+FRotator(0,int32(Told.X)%1000+Turn,0).Vector()*G;Q.Z=Spot.Z;FHitResult H;
   if(GetWorld()->LineTraceSingleByObjectType(H,Q+FVector(0,0,90),Q-FVector(0,0,200),FCollisionObjectQueryParams(ECC_WorldStatic)))Q=H.ImpactPoint;Jump(Q);}
  if((Chief->Trick||(Now_==4&&Lapped&&Chief->Burnt.Num()))&&At<9)return;const bool Burns=Now_==0||Now_==3||Now_==5||Now_==7;
  Done(FString::Printf(TEXT(", %d left of 100, %d steps"),FMath::Min(100,Least),Steps),!Chief->Trick&&Stung==Burns&&(Burns?Least>0:Steps>=(Now_==4?6:Gaps_)));
  break;}
 case 12:{ // the Operator: each move, and each way out of it
  static const TCHAR* What[]={TEXT("the first burst is a warning and hits nobody"),TEXT("an aimed burst hits whoever stands, and kills nobody"),TEXT("running sideways beats it"),TEXT("cover stops it"),TEXT("enough damage sends it wide"),TEXT("he fires along the edge of cover"),TEXT("the gun butt hits whoever stands close"),TEXT("stepping back clears the butt"),TEXT("he overheats and is hurt more"),TEXT("he moves to another place"),TEXT("angry, he goes behind smoke")};
  static const uint8 Turn_[]={0,0,0,0,0,1,3,3,0,2,4};const double Tall=P->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();static bool Moved=false,Runs=false;static int32 Tries=0,Had=0;static float Peak=0,Mark_=0;static FVector Post,Spot;
  const auto Free=[&](const FVector& Q){return !GetWorld()->OverlapBlockingTestByChannel(Q+FVector(0,0,97),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(35,87));};
  const auto Jump=[&](const FVector& Sole){P->SetActorLocation(Sole+FVector(0,0,Tall+3),false,nullptr,ETeleportType::TeleportPhysics);P->GetCharacterMovement()->StopMovementImmediately();Moved=true;};
  const auto Hid=[&](const FVector& Q){FHitResult H;const FVector Eye_=Chief->GetActorLocation()+FVector(0,0,70),Wide_=FVector::CrossProduct(FVector::UpVector,(Q-Eye_).GetSafeNormal2D())*48;for(const double Up:{Tall-60,Tall,Tall+65})for(const int32 k:{-1,0,1})if(!GetWorld()->LineTraceSingleByObjectType(H,Eye_,Q+Wide_*k+FVector(0,0,Up+3),FCollisionObjectQueryParams(ECC_WorldStatic)))return false;return true;};
  const auto Cover=[&](double Most){int32 Best=-1;double Close=Most*Most;const FVector Here=P->GetActorLocation()-FVector(0,0,Tall);for(int32 i=0;i<TownNav->Nodes.Num();i++){const FVector Q=TownNav->Point(i);const double G=FVector::DistSquared(Q,Here);if(G<Close&&FMath::Abs(Q.Z-Here.Z)<200&&Hid(Q)&&Free(Q)){Close=G;Best=i;}}return Best;};
  static int32 Fired=0,Hand=1,Stuck_=0;static float Was=0;
  const auto Done=[&](const FString& Rest,bool Good){Say(FString(What[Move])+Rest,Good);Began=Runs=false;Tries=0;At=0;if(++Move==10)Go(3);else if(Move==11){Go(4);}};
  Alone();if(!Chief){Say(TEXT("boss still there"),false);Finish();return;}const uint8 Want=BossMove(3,Turn_[Move]);
  if(!Began){
   P->Immunity=9;Chief->NextMove=-1;Chief->TrickCool=9;if(Chief->Trick||Chief->Stance==4){if(At>9)Done(TEXT(" (he never finished)"),false);return;}if(!Move&&!Tries)Post=P->GetActorLocation();if(FVector::Dist(P->GetActorLocation(),Post)>60)P->SetActorLocation(Post,false,nullptr,ETeleportType::TeleportPhysics);
   if(At<.3f)return;if(Tries>=40){Done(TEXT(" (no open floor)"),false);return;}if(!P->GetCharacterMovement()->IsMovingOnGround())return;Tries++;
   if(Move==5){ // somewhere near with something between
    int32 Best=-1,Seen=0;for(int32 i=0;i<TownNav->Nodes.Num();i++){const FVector Q=TownNav->Point(i);const double G=FVector::Dist2D(Q,Post);if(G<500||G>1500||FMath::Abs(Q.Z-Post.Z+Tall)>60||!Free(Q))continue;FHitResult H;const FVector Wide_=FVector::CrossProduct(FVector::UpVector,(Post-Q).GetSafeNormal2D())*48;bool All=true;for(const int32 k:{-1,0,1})for(const double Up:{20.,75.})All&=GetWorld()->LineTraceSingleByObjectType(H,Q+FVector(0,0,163),Post+Wide_*k+FVector(0,0,Up),FCollisionObjectQueryParams(ECC_WorldStatic));if(!All)continue;if(FMath::RandHelper(++Seen)==0)Best=i;}
    if(Best<0){Done(TEXT(" (no cover here)"),false);return;}Chief->SetActorLocation(TownNav->Point(Best)+FVector(0,0,93),false,nullptr,ETeleportType::TeleportPhysics);Chief->Settle();Chief->Prey=P;Chief->Become(Hunting);
   }else if(!Put(Move==6||Move==7?115:650,Move==6||Move==7?172:1300))return;
   if(Move==2){ // it needs a clear run to one side
    const FVector Foot=Post-FVector(0,0,Tall),Off=(Post-Chief->GetActorLocation()).GetSafeNormal2D(),Side(-Off.Y,Off.X,0);Hand=TownNav->Sight(Foot,Foot+Side*1250)?1:TownNav->Sight(Foot,Foot-Side*1250)?-1:0;if(!Hand)return;}
   BossTold(Chief,Move==0?0:Move==8?2:1);Chief->NextMove=Turn_[Move];Chief->TrickCool=.1f;Began=true;At=0;return;}
  if(!Runs){P->Immunity=9;if(Chief->Trick==Want){Runs=true;Moved=false;Harm=Fired=Stuck_=0;Was=-1;Had=Chief->Health;Spot=Chief->GetActorLocation();At=0;}else if(Chief->Trick||At>1.5f){Began=false;At=0;}return;}
  P->Immunity=0;Fired+=Chief->Stance==3||Chief->Stance==5;const FVector Off=(P->GetActorLocation()-Chief->GetActorLocation()).GetSafeNormal2D(),Side(-Off.Y,Off.X,0);
  static bool Back_=false;if(At<.05f)Back_=false;if(Move==2&&BossLap(this)>0&&Chief->Stance==2&&!Back_){Back_=true;Hand=-Hand;} // on a later lap the laser waits ahead of the runner: turn back
  if(Move==2&&Chief->Stance>=1&&Chief->Stance<=3){Moved=true;const FVector Before=P->GetActorLocation();P->SetActorLocation(Before+Side*Hand*430*D,true);if(FVector::Dist2D(Before,P->GetActorLocation())<200*D)Stuck_++;}
  if(Move==3&&!Moved&&Chief->Stance==2){const int32 i=Cover(1600);if(i<0){Done(TEXT(" (no cover near)"),false);return;}Jump(TownNav->Point(i));}
  if(Move==4&&!Moved&&Chief->Stance==1&&At>.4f){Moved=true;Chief->Hit(FMath::CeilToInt(Chief->Full*.023f)+1,FVector::ForwardVector);}
  if(Move==7&&!Moved&&At>.15f){int32 Best=-1;double Close=1e9;for(int32 i=0;i<TownNav->Nodes.Num();i++){const FVector Q=TownNav->Point(i);const double G=FVector::Dist2D(Q,Chief->GetActorLocation());if(G>240&&G<Close&&FMath::Abs(Q.Z-P->GetActorLocation().Z+Tall)<60&&Free(Q)){Close=G;Best=i;}}if(Best>=0)Jump(TownNav->Point(Best));}
  if(Move==8&&Chief->Stance==4){const int32 Now_=Chief->Health;Chief->Hit(100,FVector::ForwardVector);const int32 Hurt_=Now_-Chief->Health;Chief->Health=Chief->Full;Done(FString::Printf(TEXT(", 100 hurts him %d"),Hurt_),Hurt_==160);return;}
  if(Move==10&&Chief->Trick==Charging)Moved=true;
  if((Chief->Trick&&(Move!=10||Chief->Trick==Calling||Chief->Trick==Charging)&&At<12)||(Move==8&&At<8))return;
  const double Gone=FVector::Dist2D(Spot,Chief->GetActorLocation());
  if(Move==2&&Stuck_>Fired/8&&Tries<40){Began=Runs=false;At=0;UE_LOG(LogTemp,Display,TEXT("BOSS test ran into a wall, once more"));return;} // says nothing about him
  Done(FString::Printf(TEXT(", harm %d, fired for %d frames, moved %.0f, blocked %d"),Harm,Fired,Gone,Stuck_),Move==0?Harm==0&&Fired>0:Move==1?Harm>=7&&Harm<=56:Move==2?Harm<=14&&Fired>0:Move==3||Move==4?Moved&&Harm==0&&Fired>0:Move==5?Harm<=14&&Fired>0:Move==6?Harm>0:Move==7?Moved&&Harm==0:Move==9?Gone>250:Move==10?Moved&&Gone>250:false);
  break;}
 case 13:{ // Patient Zero: that she speeds up and slows down, each move, and each way out of it
  static const TCHAR* What[]={TEXT("she gets faster the longer she sees you"),TEXT("out of her sight she slows down"),TEXT("the leap lands on whoever stands"),TEXT("running off the mark clears the leap"),TEXT("after it she is open and hurt more"),TEXT("she catches whoever stands, and fighting it frees them"),TEXT("a head shot frees them"),TEXT("enough damage frees them"),TEXT("held to the end nobody dies of it"),TEXT("enough damage breaks her reach"),TEXT("getting away from her reach works"),TEXT("she sheds crawlers"),TEXT("a slide goes under her arms and leaves her open")};
  static const uint8 Turn_[]={0,0,0,0,0,1,1,1,1,1,1,2,1};const double Tall=P->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();static bool Moved=false,Runs=false;static int32 Tries=0,Had=0;static float Peak=0,Mark_=0;static FVector Post,Spot;
  const auto Free=[&](const FVector& Q){return !GetWorld()->OverlapBlockingTestByChannel(Q+FVector(0,0,97),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(35,87));};
  const auto Jump=[&](const FVector& Sole){P->SetActorLocation(Sole+FVector(0,0,Tall+3),false,nullptr,ETeleportType::TeleportPhysics);P->GetCharacterMovement()->StopMovementImmediately();Moved=true;};
  const auto Hid=[&](const FVector& Q){FHitResult H;for(const double Up:{Tall-60,Tall,Tall+65})if(!GetWorld()->LineTraceSingleByObjectType(H,Chief->GetActorLocation()+FVector(0,0,70),Q+FVector(0,0,Up+3),FCollisionObjectQueryParams(ECC_WorldStatic)))return false;return true;};
  const auto Cover=[&](double Most){int32 Best=-1;double Close=Most*Most;const FVector Here=P->GetActorLocation()-FVector(0,0,Tall);for(int32 i=0;i<TownNav->Nodes.Num();i++){const FVector Q=TownNav->Point(i);const double G=FVector::DistSquared(Q,Here);if(G<Close&&FMath::Abs(Q.Z-Here.Z)<200&&Hid(Q)&&Free(Q)){Close=G;Best=i;}}return Best;};
  static int32 Mash=0;static FVector Held_;static float Freed=0;static bool Caught=false;
  const auto Done=[&](const FString& Rest,bool Good){Say(FString(What[Move])+Rest,Good);Began=Runs=false;Tries=0;At=0;if(++Move==(BossLap(this)>0?13:12))Go(3);};
  const int32 Extra_=Extra;Alone();if(!Chief){Say(TEXT("boss still there"),false);Finish();return;}const uint8 Want=BossMove(6,Turn_[Move]);if(Chief->Health<Chief->Full*3/4)Chief->Health=Chief->Full;
  if(!Began){
   P->Immunity=9;Chief->TrickCool=9;if(Move==11)Extra=0;BossTold(Chief,3);if(Chief->Trick){if(At>9)Done(TEXT(" (she never finished)"),false);return;}
   if(!Move&&!Tries){ // under the open sky, with open floor all round
    Post=P->GetActorLocation();double Best=-1;const auto& Cost=TownNav->Route(P,Post-FVector(0,0,Tall),GetWorld()->GetTimeSeconds());FHitResult H;for(int32 n=0;n<900;n++){const int32 i=FMath::RandHelper(TownNav->Nodes.Num());const FVector Q=TownNav->Point(i);if(!Cost.IsValidIndex(i)||Cost[i]==FTownNav::Far||!Free(Q)||GetWorld()->LineTraceSingleByObjectType(H,Q+FVector(0,0,90),Q+FVector(0,0,900),FCollisionObjectQueryParams(ECC_WorldStatic)))continue;double Sum=0;for(int32 k=0;k<8;k++){const FVector W=FRotator(0,k*45.f,0).Vector();for(const double G:{400.,900.,1500.})if(TownNav->Sight(Q,Q+W*G))Sum+=1;}if(Sum>Best){Best=Sum;Post=Q+FVector(0,0,Tall+3);}}
    UE_LOG(LogTemp,Display,TEXT("BOSS test stands at %s, %.0f ways open"),*Post.ToCompactString(),Best);}if(FVector::Dist(P->GetActorLocation(),Post)>60)P->SetActorLocation(Post,false,nullptr,ETeleportType::TeleportPhysics);
   if(At<.4f)return;if(Tries>=60){Done(TEXT(" (no open floor)"),false);return;}if(!P->GetCharacterMovement()->IsMovingOnGround())return;Tries++;if(!Put(Move<2?700:Move<5?650:Move==11?500:300,Move<2?2200:Move<5?1700:Move==11?1500:560))return;
   Held_=Chief->GetActorLocation();if(Move>1){Chief->NextMove=Turn_[Move];Chief->TrickCool=.1f;}Began=true;At=0;Mark_=0;return;}
  if(Move<2){ // held where she is, so that only what she sees changes
   P->Immunity=9;Chief->TrickCool=9;Chief->SetActorLocation(Held_,false,nullptr,ETeleportType::TeleportPhysics);Chief->Stuck=0;Night::BossStill(Chief,1); // held on purpose: the rescue keeps off
   if(!Runs){Runs=true;Moved=false;if(Move==1)BossTold(Chief,4);At=0;return;}if(At<.2f){Mark_=Chief->Swift(false);return;}
   if(Move==1&&!Moved){const int32 i=Cover(3000);if(i<0){Done(TEXT(" (no cover near)"),false);return;}Jump(TownNav->Point(i));At=.3f;return;}
   if(At<(Move?3.4f:9.f))return;const float Now_=Chief->Swift(false);Done(FString::Printf(TEXT(", %.0f to %.0f"),Mark_,Now_),Move?Mark_>690&&Now_<430:Mark_<460&&Now_>690);return;}
  if(!Runs){P->Immunity=Move>4&&Move!=11?0:9;if(Chief->Trick==Want){Runs=true;Moved=Caught=false;Harm=Mash=0;Freed=0;Had=Extra_;At=0;}else if(Chief->Trick||At>1){Began=false;At=0;}return;}
  if(!Caught||Move==8)P->Immunity=FMath::Min(P->Immunity,0.f);const uint8 St=Chief->Stance;
  static FVector Ran;if(Move==3&&Moved&&St==4&&!Chief->Sight.IsZero()&&FVector::Dist2D(Ran,Chief->Sight)>100)Moved=false; // a new mark: run off that one too
  if(Move==3&&!Moved&&!Chief->Sight.IsZero()&&St==4){const FVector M=Chief->Sight;Ran=M;int32 Best=-1;double Close=1e9;for(int32 i=0;i<TownNav->Nodes.Num();i++){const FVector Q=TownNav->Point(i);const double G=FVector::Dist2D(Q,M);if(G>230&&G<Close&&FMath::Abs(Q.Z-M.Z)<80&&Free(Q)){Close=G;Best=i;}}if(Best>=0){Mark_=float(FMath::Sqrt(FVector::DistSquared2D(TownNav->Point(Best),P->GetActorLocation())));Jump(TownNav->Point(Best));}}
  if(Move==4&&St==1){const int32 Now_=Chief->Health;Chief->Hit(100,FVector::ForwardVector);const int32 Hurt_=Now_-Chief->Health;Chief->Health=Chief->Full;Done(FString::Printf(TEXT(", 100 hurts her %d"),Hurt_),Hurt_==160);return;}
  if(St==3){if(!Caught){Caught=true;At=0;Mark_=P->GetCharacterMovement()->MaxWalkSpeed;}Freed=At;if(Move==5&&P->GetCharacterMovement()->IsMovingOnGround()&&At>.25f+Mash*.22f){Mash++;Night::Tapped(P);P->LaunchCharacter(FVector(0,0,170),false,true);}if(Move==6&&!Moved&&At>.6f){Moved=true;Chief->Killer()=nullptr;Chief->Hit(20,FVector::ForwardVector,5);}if(Move==7&&!Moved&&At>.6f){Moved=true;Chief->Hit(FMath::CeilToInt(Chief->Full*.031f),FVector::ForwardVector);}}
  if(Move==9&&!Moved&&St==2&&At>.3f){Moved=true;Chief->Hit(FMath::CeilToInt(Chief->Full*.026f),FVector::ForwardVector);}
  if(Move==10&&St==2&&At>.4f){ // a plain sprint, 700 a second, over open floor and away from her
   static int32 Again=0;if(Again!=Chief->TrickStep){Again=Chief->TrickStep;Moved=false;} // she reaches once more on later laps: away again, from where they are now
   const FVector Here=P->GetActorLocation()-FVector(0,0,Tall);if(!Moved){double Best=0;Ran=FVector::ZeroVector;for(int32 k=0;k<24;k++){const FVector W=FRotator(0,k*15.f,0).Vector();double L=0;while(L<1300&&TownNav->Sight(Here,Here+W*(L+100)))L+=100;const double Good=L+FVector::Dist2D(Here+W*L,Chief->GetActorLocation());if(Good>Best){Best=Good;Ran=W;}}Moved=true;}
   P->SetActorLocation(P->GetActorLocation()+Ran*700*D,true);}
  if(Move==12&&St==2&&At>.45f){Moved=true;auto M=P->Legs();M->Slide.On=true;M->Slide.Time=.1f;M->Slide.Air=0;M->Velocity=(Chief->GetActorLocation()-P->GetActorLocation()).GetSafeNormal2D()*900;} // straight at her
  if(Move==12&&St==1){P->Legs()->Slide.On=false;Done(FString::Printf(TEXT(", harm %d"),Harm),Moved&&!Caught&&Harm==0);return;}
  if(Chief->Trick&&At<9)return;const float Walks=P->GetCharacterMovement()->MaxWalkSpeed;
  Done(FString::Printf(TEXT(", harm %d, held %.1f s, %d jumps, ran %.0f, %d more"),Harm,Freed,Mash,Move==3?Mark_:0.f,Extra-Had),Move==2?Harm>0:Move==3?Moved&&Harm==0&&Mark_<480:Move==5?Caught&&Mash>=6&&Freed<3&&Harm<48:Move==6||Move==7?Caught&&Moved&&Freed<1:Move==8?Caught&&Harm>0&&Harm<=48*3/2&&Freed>3.5f:Move==9||Move==10?Moved&&!Caught&&Harm==0:Move==11?Extra-Had>=3:false);UE_LOG(LogTemp,Display,TEXT("BOSS walk speed afterwards %.0f"),Walks);
  break;}
 case 20:{ // each elite: what is special about it, and what gets past that
  static const TCHAR* What[]={TEXT("steel turns bullets from the front and not from behind"),TEXT("no head shot kills through the helmet, and one does without it"),TEXT("the chest plate breaks"),TEXT("the blazing one leaves fire where it walks"),TEXT("and a last pool of it where it falls"),TEXT("the charged one shocks who is near, after a warning"),TEXT("and nobody who keeps away"),TEXT("the leech heals the others"),TEXT("an elite is worth three")};
  static TWeakObjectPtr<AHollow> Z,A,B;static bool Set=false,Warned=false;static int32 Had=0,Had2=0;const FVector Sole=P->GetActorLocation()-FVector(0,0,P->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());Owed.Reset();Seed=FMath::Max(Seed,HordeTarget());BossDue=false;
  const auto Put2=[&](double Min,double Max,int32 K,uint8 E)->AHollow*{int32 Best=-1,Seen=0;for(int32 i=0;i<TownNav->Nodes.Num();i++){const FVector Q=TownNav->Point(i);const double G=FVector::Dist2D(Q,Sole);if(G<Min||G>Max||FMath::Abs(Q.Z-Sole.Z)>70||!TownNav->Sight(Q,Sole)||GetWorld()->OverlapBlockingTestByChannel(Q+FVector(0,0,97),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(35,87)))continue;if(FMath::RandHelper(++Seen)==0)Best=i;}
   if(Best<0)return nullptr;auto Q=Spawn(TownNav->Point(Best),K,Hunting,true);if(Q){Q->Elite=E;Q->Prey=P;Q->SetActorRotation(FRotator(0,(P->GetActorLocation()-Q->GetActorLocation()).Rotation().Yaw,0));}return Q;};
  const auto Done=[&](const FString& Rest,bool Good){Say(FString(What[Move])+Rest,Good);At=0;Set=Warned=false;static const bool Keeps[]={true,true,true,true,false,true,false,false,false};if(!Keeps[Move]||!Z.IsValid()){TArray<AHollow*> Out;for(TActorIterator<AHollow> O(GetWorld());O;++O)Out.Add(*O);for(auto O:Out)O->Destroy();Z=A=B=nullptr;}if(++Move==9)Finish();};
  const auto Shoot=[&](const TCHAR* Part,const FVector& At_,const FVector& Way,float Damage){FHitResult H;H.ImpactPoint=At_;H.BoneName=Z->Mesh->GetBoneName(FMath::Max(0,FRig::For(Z->Mesh->GetSkeletalMeshAsset())->Bone[FCString::Strcmp(Part,TEXT("head"))==0?SHead:SSpine2]));bool Head=false;const int32 Was=Z->Health;Z->Shot(H,Way,2,Damage,Head,500);return Was-Z->Health;};
  if(!Set){P->Immunity=9;if(!Z.IsValid()||Z->Health<=0){static const uint8 Kinds[]={1,1,1,2,2,3,3,4,1};TArray<AHollow*> Out;for(TActorIterator<AHollow> O(GetWorld());O;++O)Out.Add(*O);for(auto O:Out)O->Destroy();Z=Put2(Move==5?120:Move==6?420:600,Move==5?180:Move==6?560:1300,Walker,Kinds[Move]);if(!Z.IsValid()){if(At>5)Done(TEXT(" (no floor)"),false);return;}
    if(Move==7)for(auto W:{&A,&B})if(auto Q=Spawn(Z->GetActorLocation()-FVector(0,0,92)+FRotator(0,W==&A?90:-90,0).Vector()*70,Walker,Hunting,true)){Q->Health=Q->Full/3;*W=Q;}}
   Set=true;At=0;Harm=0;Had=Acids.Num();Had2=A.IsValid()?A->Health:0;return;}
  if((Move==5||Move==6)&&Z.IsValid()){Z->Cool=2;if(Z->Mood==Striking)Z->Become(Hunting);} // no blows, only the shock
  if(At<.35f)return;if(!Z.IsValid()){Done(TEXT(" (gone)"),false);return;}const FVector Ahead=Z->GetActorForwardVector();
  switch(Move){
  case 0:{Z->Full=Z->Health=1000;const int32 Front=Shoot(TEXT("chest"),Z->Chest()+Ahead*15,-Ahead,20),Back=Shoot(TEXT("chest"),Z->Chest()-Ahead*15,Ahead,20);Done(FString::Printf(TEXT(", %d of 20 and %d of 20"),Front,Back),Front<=4&&Back>=20);break;}
  case 1:{const int32 First=Shoot(TEXT("head"),Z->SkullPoint(),-Ahead,20);const bool Alive=Z->Health>0;int32 n=0;while(!(Z->Stance&2)&&n++<60)Shoot(TEXT("head"),Z->SkullPoint(),-Ahead,20);const int32 Left=Z->Health;const int32 Last_=Shoot(TEXT("head"),Z->SkullPoint(),-Ahead,20);Done(FString::Printf(TEXT(", first %d, broke after %d more, then %d of %d"),First,n,Last_,Left),Alive&&First<=4&&n>0&&n<20&&Last_>=60&&Z->Health<=0);break;}
  case 2:{int32 n=0;while(!(Z->Stance&1)&&n++<60&&Z->Health>0)Shoot(TEXT("chest"),Z->Chest()+Ahead*15,-Ahead,20);const int32 Open=Shoot(TEXT("chest"),Z->Chest()+Ahead*15,-Ahead,20);Done(FString::Printf(TEXT(" after %d, then %d of 20"),n,Open),n>1&&n<20&&Open>=20);Z=nullptr;break;}
  case 3:P->Immunity=9;if(At<4&&Acids.Num()<3)return;Done(FString::Printf(TEXT(", %d patches"),Acids.Num()),Acids.Num()>=2);break;
  case 4:{const int32 Was=Acids.Num();Z->Hit(9999,FVector::ForwardVector);Done(TEXT(""),Acids.Num()==Was+1&&Acids.Last().Radius>100);break;}
  case 5:case 6:P->Immunity=0;Z->Cool=2;if(Move==6&&FVector::Dist(Z->GetActorLocation(),P->GetActorLocation())<330)Z->Push=(Z->GetActorLocation()-P->GetActorLocation()).GetSafeNormal2D()*400;Warned|=Z->Stance==1;if(At<(Move==5?3.5f:3)&&!(Move==5&&Harm>0))return;Done(FString::Printf(TEXT(", harm %d after %.1f s, slowed %.1f"),Harm,At,P->Shaken),Move==5?Warned&&Harm>0&&At>.45f&&P->Shaken>0:!Harm);break;
  case 7:P->Immunity=9;if(At<2)return;Done(FString::Printf(TEXT(", %d to %d"),Had2,A.IsValid()?A->Health:-1),A.IsValid()&&A->Health>Had2+10);break;
  case 8:{const int32 Was=Points;Combo=1;Z->Hit(9999,FVector::ForwardVector);Done(FString::Printf(TEXT(", %d points, worth %d"),Points-Was,Z->Worth),Z->Worth>=600&&Points-Was==Z->Worth);break;}
  }
  break;}
 case 3:P->Immunity=9;Alone();if(At<2.5f)return;Say(TEXT("wave goes on while he lives"),Phase==1&&Chief&&HordeRemaining>0);if(!Chief){Finish();return;}Chief->Health=Chief->Full*45/100;Go(4);break;
 case 4:P->Immunity=9;if(!Chief||At<1.5f)return;if(District==4&&Move==4){Say(TEXT("second phase"),Chief->Wrath);Began=false;Go(10);return;}if(District==5&&Move==7){Say(TEXT("second phase"),Chief->Wrath);Began=false;Go(11);return;}if(District==3&&Move==10){Say(TEXT("second phase"),Chief->Wrath);Began=false;Go(12);return;}if(District==6)Say(TEXT("second phase"),Chief->Wrath);Kept=Chief->Health;KeptFull=Chief->Full;Withdraw(Chief);Say(TEXT("taken away when stuck"),!Chief&&BossDue);Go(5);break;
 case 5:Alone();if(At<.5f)return;if(!Chief&&At<20)return;Say(TEXT("same health when he returns"),Chief&&Chief->Health==Kept&&Chief->Full==KeptFull);Say(FString::Printf(TEXT("came twice in all, seen %d"),Known.Num()),Known.Num()==2);if(!Chief){Finish();return;}
  {AHollow* Z=Chief;Purse=P->Cash;Z->Hit(Z->Health+1,FVector::ForwardVector);Say(FString::Printf(TEXT("pays $%d"),P->Cash-Purse),P->Cash-Purse>=3000);Say(TEXT("no boss left"),!Chief&&!BossDue&&Z->Health<=0);}Alone();Go(6);break;
 case 6:Alone();if(Phase==1&&At<6)return;Say(TEXT("wave ends after him"),Phase==0&&Wave==5);Finish();break;
 }
}
