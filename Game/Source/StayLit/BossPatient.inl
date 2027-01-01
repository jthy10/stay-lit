// PATIENT ZERO, map 6: the one you run from. Included inside FBossKit (BossKit.inl), all static.
// She never stops coming. For every second she has seen the one she wants she gets faster, from a jog to quicker than a sprint, and she glows
// from green to red with it. A corner breaks that: out of her sight she slows down again within three seconds. Doors do not stop her,
// and she climbs three times as fast as anything else.
//   Charging   she crouches, leaps over whatever is between, and comes down ahead of where you run. The place is marked: turn off it.
//   Slamming   arms wide, she reaches for you. Outrun it, put something in the way, or hurt her by GrabShare of her health and it breaks.
//              Caught, you are held: a head shot or LoseShare of her health from anyone frees you, and so does fighting it with the jump key.
//   Raging     she stops and sheds a few crawlers, which are slow and stay slow. The seconds that costs her are yours.
// After a landing, a missed reach or a lost grip her chest is open and glowing: she stands, takes much more, and starts again from a jog.
// Returning (BossLap): she leaps twice in a row, and crawlers fall off her where she lands. She is dark and red. The third time it is three leaps,
// and a reach that missed is followed by another. From the second time on
// a slide goes under her arms, and leaves her wide open.
struct FHuntKit {float Fast=1,Rise=1,Rest=1,Open=1,Wait=1;int32 Leaps=1,Falls=0;bool Twice=false,Slips=false;}; // Slips: a slide goes under her arms. The others are shares of HuntFast and HuntLate, HuntRise, her pauses, how long she stays open, and LeapWait
static FHuntKit HuntKit(int32 Lap){
 FHuntKit K;if(Lap>0){K.Leaps=K.Falls=2;K.Slips=true;}
 if(Lap==2){K.Fast=1.03f;K.Rise=.92f;K.Rest=.85f;K.Open=.92f;K.Wait=.9f;K.Leaps=3;K.Twice=true;}if(Lap>=3){K.Fast=1.06f;K.Rise=.84f;K.Rest=.7f;K.Open=.85f;K.Wait=.78f;K.Leaps=3;K.Falls=3;K.Twice=true;}
 return K;
}
static constexpr float HuntSlow=390,HuntFast=745,HuntLate=800,HuntRise=9.5f,HuntLoses=3.4f,LeapWait=.9f,LeapFly=1.15f,LeapHarm=200,LeapTop=430,LeapRoom=480,GrabWait=.75f,GrabRun=1.35f,GrabNear=125,HoldMost=4,ShedWait=1;
static constexpr int32 HoldBite=8,HoldBites=6,MashNeed=16,MashAlone=10;static constexpr float MashFall=3,AloneFall=1; // presses it takes, and how many fewer with every second: six a second get out after 2.0 s with others about and 1.7 s alone, three a second after 2.7 s
static bool Holding(const AHollow* Z,const ARunner* R){return Z&&Z->Health>0&&Z->Kind==Titan&&Z->Variation==6&&Z->Stance==HuntHolds&&R&&R->Life>0&&R->GetPlayerState()&&FMath::RoundToInt(Z->Sight.X)==R->GetPlayerState()->GetPlayerId();}
// Holds someone in place for as long as she does, on the server and in the game of whoever is held. It lets go by itself, whatever becomes of her.
static void Pin(AHollow* Z,ARunner* R){
 UWorld* W=Z->GetWorld();TSharedRef<FTimerHandle> H=MakeShared<FTimerHandle>();
 W->GetTimerManager().SetTimer(*H,[H,Z_=TWeakObjectPtr<AHollow>(Z),R_=TWeakObjectPtr<ARunner>(R),W_=TWeakObjectPtr<UWorld>(W)]{
  auto Who=R_.Get();if(Who&&Holding(Z_.Get(),Who)){auto M=Who->GetCharacterMovement();M->MaxWalkSpeed=M->MaxWalkSpeedCrouched=1;M->JumpZVelocity=170;Pinned(Who);TapWatch(Who);return;}
  if(Who){PinBook.Remove(Who);Who->GetCharacterMovement()->JumpZVelocity=730;Who->ApplyGait(Who->GaitMode);}FTimerHandle Own=*H;if(auto World=W_.Get())World->GetTimerManager().ClearTimer(Own);
 },.016f,true,0);
}
// Crawlers off her own body, right where she is. They count against the same limit as those a boss calls.
static int32 Spill(AHollow* Z,AField* S,int32 Count){
 auto Nav=S->TownNav.Get();int32 Alive=0,Made=0;for(TActorIterator<AHollow> O(Z->GetWorld());O;++O)Alive+=O->Health>0;if(!Nav)return 0;const FVector F=Z->Feet();const int32 Most=FMath::Min(30,6+2*S->Wave);
 for(int32 Try=0;Try<40&&Made<Count&&Alive<38&&S->Extra<Most;Try++){
  FVector P;if(!FloorAt(Nav,F+FRotator(0,Any(0,360),0).Vector()*Any(110,290),P)||FMath::Abs(P.Z-F.Z)>90||!Nav->Sight(F,P)||!Room(Z,P))continue;
  const int32 Was=S->Exposed;auto C=S->Spawn(P,Crawler,Hunting,true);S->Exposed=Was;if(!C)continue; // seen on purpose
  C->Prey=Z->Prey;C->SetActorRotation(FRotator(0,(P-F).Rotation().Yaw,0));Alive++;Made++;S->Extra++;}
 return Made;
}
static bool Tall(const AHollow* Z,const FVector& Floor){FHitResult H;return !Ray(Z->GetWorld(),Floor+FVector(0,0,90),Floor+FVector(0,0,LeapRoom),H);}
// Where a leap comes down: ahead of the runner, on floor they could walk to, with open air over both ends and between.
static bool LeapSpot(AHollow* Z,AField* S,ARunner* R,FVector& Out){
 auto Nav=S->TownNav.Get();const FVector F=Z->Feet();FHitResult H;if(!Nav||!Tall(Z,F))return false;const FVector T=Sole(R),V=R->GetVelocity()*FVector(1,1,0);const auto& Cost=Nav->Route(R,T,Z->GetWorld()->GetTimeSeconds());
 for(const double Lead:{1.15,.8,.5,.2,0.}){
  const int32 i=Nav->Find(T+V*Lead*LeapFly,2,120);if(!Cost.IsValidIndex(i)||Cost[i]==FTownNav::Far)continue;const FVector P=Nav->Point(i);
  if(FMath::Abs(P.Z-T.Z)>260||!Tall(Z,P)||!Room(Z,P,false)||Ray(Z->GetWorld(),F+FVector(0,0,LeapRoom),P+FVector(0,0,LeapRoom),H))continue;Out=P;return true;}
 return false;
}
static bool PatientFits(AHollow* Z,FMind& M,AField* S,ARunner* R,uint8 Move){
 const FVector To=R->GetActorLocation()-Z->GetActorLocation();const double Gap=To.Size2D();const float Now=Z->GetWorld()->GetTimeSeconds();FVector P;
 switch(Move){
 case Charging:return Gap>520&&Gap<2900&&LeapSpot(Z,S,R,P);
 case Slamming:return Gap>45&&Gap<680&&FMath::Abs(To.Z)<100&&R->Immunity<=0&&Now-M.Reached>6&&Z->Sees(R)&&S->TownNav->Sight(Z->Feet(),Sole(R));
 case Raging:return Gap>350&&Gap<3500&&Now-M.Shed>16&&S->Extra<FMath::Min(30,6+2*S->Wave);}
 return false;
}
static bool PatientKeeps(){static TAutoConsoleVariable<int32> Keep(TEXT("stay.PatientHold"),0,TEXT("Patient Zero: 1 she holds whoever she catches, 0 she only strikes them back half a metre and goes on"));return Keep.GetValueOnGameThread()!=0;}
static bool PatientStep(AHollow* Z,float D,AField* S){
 if(BeastShow(Z,S,D))return true;const uint8 Goes=Runs(Z); // how she goes: on two legs or on all fours (BossBeast.inl)
 FMind& M=Of(Z);const float Now=Z->GetWorld()->GetTimeSeconds(),Skill=TitanHarm[FMath::Clamp(S->Difficulty,0,3)];const bool Late=Z->Health*2<Z->Full;const FHuntKit Kit=HuntKit(BossLap(S));const float Rise=(Fours(Z)?BeastRise:HuntRise)*Kit.Rise,Wind=LeapWait*Kit.Wait,Reach=GrabRun*(Fours(Z)?.8f:1.f);
 if(Late&&!Z->Wrath){Z->Wrath=true;Z->TrickCool=FMath::Min(Z->TrickCool,.6f);S->Effect(FxScream,Z->GetActorLocation()+FVector(0,0,90),Z->GetActorLocation(),900);UE_LOG(LogTemp,Display,TEXT("BOSS second phase with %d of %d"),Z->Health,Z->Full);}
 const auto End=[&](float Rest,float Open=0){Z->Trick=NoTrick;Z->TrickFor=0;Z->TrickStep=0;Z->TrickCool=Rest*Kit.Rest*(Late?.65f:1.f);Open*=Kit.Open;Z->Stuck=0;Z->Steer=0;M.Air=false;M.Held=nullptr;M.Open=Open;if(Open>0){M.Chase=0;UE_LOG(LogTemp,Display,TEXT("BOSS patient open for %.1f s"),Open);}Stand(Z,Open>0?uint8(HuntOpen):Goes);Z->ForceNetUpdate();};
 // ---- who she wants. She keeps to one of them for a while, then to whoever has had it easiest.
 auto Q=M.Quarry.Get();M.Swap-=D;
 if(!Z->Trick&&(!Up(Q)||M.Swap<=0)){
  ARunner* Best=nullptr;double Least=1e18;for(TActorIterator<ARunner> R(Z->GetWorld());R;++R){if(!Up(*R))continue;const double Cost=FVector::Dist(R->GetActorLocation(),Z->GetActorLocation())-FMath::Min(60.f,Now-M.Known.FindOrAdd(*R).Shot)*90;if(Cost<Least){Least=Cost;Best=*R;}}
  if(Best!=Q){Q=Best;M.Quarry=Best;M.Chase=FMath::Min(M.Chase,3.f);}M.Swap=14;}
 if(Q){M.Known.FindOrAdd(Q).Shot=Now;Z->Prey=Q;Z->Mark=Q->GetActorLocation();if(Z->Mood==Searching||Z->Mood==Alert)Z->Become(Hunting);}
 if(Z->Mood==Staggered||Z->Mood==Rising){if(Z->Trick)End(1.5f);M.Chase=0;M.Open=0;Stand(Z,Goes);return false;}
 // ---- faster the longer she has seen you
 const bool See=Q&&Z->Sees(Q);M.Blind=See?0:M.Blind+D;if(See)M.Chase=FMath::Min(Rise,M.Chase+D);else if(M.Blind>.35f)M.Chase=FMath::Max(0.f,M.Chase-HuntLoses*Kit.Rise*D);
 if(Z->Mood==Striking&&Z->Struck)M.Chase=FMath::Min(M.Chase,Rise*.35f); // a blow costs her the run-up
 const float Run=FMath::Lerp(Fours(Z)?BeastSlow:HuntSlow,(Late?HuntLate:HuntFast)*Kit.Fast,FMath::Pow(FMath::Min(1.f,M.Chase/Rise),.8f));Z->Pace*=Run/FMath::Max(20.f,Z->Swift(false));
 if(M.Open>0){M.Open-=D;Z->Cool-=D;Z->Age+=D;Z->Idle=Z->Laps=0;Z->Shock=FMath::Max(0.f,Z->Shock-70*D);Stand(Z,HuntOpen);if(M.Open<=0){Stand(Z,Goes);Z->Become(Hunting);}Z->Walk(FVector::ZeroVector,0,D,S);return true;}
 if(Z->Climbing)return false;
 if(!Z->Trick){
  if(Fours(Z)){if(BeastHunt(Z,M,S,Q,See,Run,D))return true;}else Stand(Z,HuntRuns);if((Z->TrickCool-=D)>0||Z->Mood!=Hunting||Z->Fall!=0||Z->Ledge||!Q||!S->TownNav.IsValid())return BeastRun(Z,M,S,Q,See,Run,D);
  constexpr int32 Many=3;static const bool Told=FParse::Param(FCommandLine::Get(),TEXT("BossTest"));for(int32 i=0;i<(Told?1:Many);i++){const uint8 Move=BossMove(6,Z->NextMove+i);if(!PatientFits(Z,M,S,Q,Move))continue;
   Z->NextMove=(Z->NextMove+i+1)%Many;Z->Trick=Move;Z->TrickFor=0;Z->TrickStep=0;Z->Steer=0;Z->Stuck=0;Z->Sight=FVector::ZeroVector;Z->Crash=Z->Health-Z->Full*GrabShare;if(Move==Slamming)M.Reached=Now;if(Move==Raging)M.Shed=Now;Z->ForceNetUpdate();
   UE_LOG(LogTemp,Display,TEXT("BOSS patient %s from %.0f away, at speed %.0f"),Move==Charging?TEXT("leaps"):Move==Slamming?TEXT("reaches"):TEXT("sheds"),FVector::Dist2D(Q->GetActorLocation(),Z->GetActorLocation()),Run);break;}
  if(!Z->Trick){Z->TrickCool=.3f;return BeastRun(Z,M,S,Q,See,Run,D);}
 }
 // ---- a move is running
 Z->Cool-=D;Z->Age+=D;Z->Shock=FMath::Max(0.f,Z->Shock-70*D);Z->Idle=Z->Laps=0;Z->TrickFor+=D;const float T=Z->TrickFor;const FVector Pos=Z->GetActorLocation();FVector Way=FVector::ZeroVector;float Speed=0;
 switch(Z->Trick){
 case Charging:{
  Stand(Z,HuntLeaps);
  if(T<Wind){if(Q)Turn(Z,Q->GetActorLocation()-Pos,D,8);break;}
  if(!M.Air){FVector P;if(!Q||!LeapSpot(Z,S,Q,P)){End(1);break;}M.Air=true;M.From=Pos;M.To=P+FVector(0,0,93);Z->TrickAt=P;Z->Sight=P;Z->ForceNetUpdate();UE_LOG(LogTemp,Display,TEXT("BOSS patient in the air for %.0f"),FVector::Dist2D(Pos,P));}
  const float K=(T-Wind)/LeapFly;
  if(K<1){Z->SetActorLocation(FMath::Lerp(M.From,M.To,double(K))+FVector(0,0,4*K*(1-K)*LeapTop),false,nullptr,ETeleportType::TeleportPhysics);Turn(Z,M.To-M.From,D,12);return true;}
  // Someone may be standing right there by now; she comes down on them all the same, and throws them off the place.
  Z->SetActorLocation(M.To,false,nullptr,ETeleportType::TeleportPhysics);Z->Settle();M.Air=false;const FVector At=Z->Feet();S->Effect(FxSlam,At+FVector(0,0,12),At,260);TArray<ARunner*> All;for(TActorIterator<ARunner> R(Z->GetWorld());R;++R)if(Up(*R)&&R->Immunity<=0)All.Add(*R);
  for(auto R:All)if(FVector::Dist2D(R->GetActorLocation(),At)<LeapHarm&&FMath::Abs(Sole(R).Z-At.Z)<150&&Z->Clear(R->GetActorLocation())){R->Hurt(FMath::RoundToInt(30*Skill),At);if(R->Life>0)R->LaunchCharacter((R->GetActorLocation()-At).GetSafeNormal2D()*520+FVector(0,0,200),true,true);UE_LOG(LogTemp,Display,TEXT("BOSS patient landed on one"));}
  if(Kit.Falls)Spill(Z,S,Kit.Falls);if(Z->TrickStep<Kit.Leaps-1){Z->TrickStep++;Z->TrickFor=Wind*.35f;Z->Sight=FVector::ZeroVector;Z->ForceNetUpdate();break;}
  End(5,1.7f);break;}
 case Slamming:{
  if(Z->Stance!=HuntHolds){
   Stand(Z,HuntReaches);if(!Up(Q)){End(2);break;}
   if(Z->Health<=Z->Crash){UE_LOG(LogTemp,Display,TEXT("BOSS patient hurt out of her reach"));End(5,1.6f);break;}
   if(Kit.Slips&&Q->Sliding()&&T>GrabWait*.6f&&FVector::Dist2D(Q->GetActorLocation(),Pos)<GrabNear*1.7){UE_LOG(LogTemp,Display,TEXT("BOSS patient missed, they slid under her arms"));End(4.5f,1.8f);break;}
   if(T>GrabWait+Reach&&Kit.Twice&&!Z->TrickStep){Z->TrickStep=1;Z->TrickFor=GrabWait*.3f;UE_LOG(LogTemp,Display,TEXT("BOSS patient missed and reaches again"));}
   else if(T>GrabWait+Reach){UE_LOG(LogTemp,Display,TEXT("BOSS patient missed"));End(4.5f,1.3f);break;}
   const FVector To=Q->GetActorLocation()-Pos;if(Travel(Z,S,Sole(Q),D,Way)){if(Z->Climbing){End(2);break;}Turn(Z,Way,D,T<GrabWait?7:3.2f);Speed=T<GrabWait?Run*.75f:FMath::Max(Run,690.f);Way=(Z->GetActorForwardVector()*.7+Way*.3).GetSafeNormal2D();}
   if(To.Size2D()<GrabNear*.8)Speed=0;
   if(T<GrabWait||To.Size2D()>GrabNear||FMath::Abs(To.Z)>130||(To.GetSafeNormal2D()|Z->GetActorForwardVector())<.2||Q->Immunity>0||!Z->Clear(Q->GetActorLocation())||!Q->GetPlayerState())break;
   if(!PatientKeeps()){const FVector Off=To.GetSafeNormal2D();Q->Hurt(FMath::RoundToInt(HoldBite*3*Skill),Pos);S->Effect(FxSlam,Q->GetActorLocation(),Pos,60);UE_LOG(LogTemp,Display,TEXT("BOSS patient strikes one back"));if(Q->Life>0){Q->Immunity=FMath::Max(Q->Immunity,1.2f);Q->LaunchCharacter(Off*240+FVector(0,0,120),true,true);}End(4);break;}
   int32 Others=0;for(TActorIterator<ARunner> R(Z->GetWorld());R;++R)Others+=*R!=Q&&Up(*R);
   M.Held=Q;TapStart(Q);M.Mashed=0;M.Need=Others?MashNeed:MashAlone;M.Bites=0;M.Bite=.5f;M.Popped=false;M.Pressed=true;Z->Crash=Z->Health-Z->Full*LoseShare;Z->TrickFor=0;Z->Sight=FVector(Q->GetPlayerState()->GetPlayerId(),0,0);Stand(Z,HuntHolds);Z->ForceNetUpdate();Q->GetCharacterMovement()->StopMovementImmediately();Pin(Z,Q);UE_LOG(LogTemp,Display,TEXT("BOSS patient holds one"));Speed=0;break;}
  auto R=M.Held.Get();const TCHAR* Freed=nullptr;
  if(!Up(R)){End(3);break;}Turn(Z,R->GetActorLocation()-Pos,D,10);
  if(const FVector Away=Pos-R->GetActorLocation();Away.Size2D()<(Fours(Z)?81:98)){Way=Away.GetSafeNormal2D();Speed=240;}else if(Fours(Z)&&Away.Size2D()>87){Way=-Away.GetSafeNormal2D();Speed=FMath::Min(240.f,float(Away.Size2D()-84)*14);} // at arm length, not inside them; the new way a step nearer, so that her hands reach them
  static int32 Hops=0;static float OldFree=0;const bool Off=R->GetCharacterMovement()->IsFalling();if(T<=D*1.5f){Hops=0;OldFree=0;}if(Off&&!M.Pressed&&++Hops==(M.Need==MashAlone?6:8))OldFree=T;M.Pressed=Off;M.Mashed=Taps(R); // the hops are only for the log: what used to count
  if((M.Bite-=D)<=0&&M.Bites<HoldBites){M.Bite=.5f;M.Bites++;R->Hurt(FMath::RoundToInt(HoldBite*Skill),Pos);if(R->Life<=0){End(3);break;}}
  if(M.Popped)Freed=TEXT("a head shot");else if(Z->Health<=Z->Crash)Freed=TEXT("enough damage");else if(TapFree(R,M.Need,M.Need==MashAlone?AloneFall:MashFall))Freed=TEXT("fighting it");
  bool Paired=false;for(TActorIterator<AHollow> O(Z->GetWorld());O;++O)Paired|=*O!=Z&&O->Kind==Titan&&O->Health>0; // whoever is held cannot get out of the way of another boss: not so long then
  if(!Freed&&T<HoldMost*(Paired?.5f:1.f)&&FVector::Dist2D(R->GetActorLocation(),Pos)<320)break;
  UE_LOG(LogTemp,Display,TEXT("BOSS patient lets go after %.1f s with %d presses and %d hops (enough hops at %.1f): %s"),T,M.Mashed,Hops,OldFree,Freed?Freed:TEXT("done with them"));R->Immunity=FMath::Max(R->Immunity,1.2f);End(Freed?5.f:4.f,Freed?2.f:0.f);if(!Freed)M.Chase=0;
  R->LaunchCharacter((R->GetActorLocation()-Z->GetActorLocation()).GetSafeNormal2D()*430+FVector(0,0,160),true,true);break;}
 case Raging:
  Stand(Z,HuntSheds);if(T>=ShedWait&&!Z->TrickStep){Z->TrickStep=1;const int32 Made=Spill(Z,S,Late?5:3);UE_LOG(LogTemp,Display,TEXT("BOSS patient shed %d"),Made);}
  if(T>ShedWait+.5f){End(5);M.Chase=0;}break;
 }
 Z->Walk(Way,Speed,D,S);return true;
}
// ---- on screen
static FLinearColor PatientFlesh(bool Again){return Again?FLinearColor(.20f,.085f,.08f):FLinearColor(.24f,.30f,.19f);}
// Eyes that shine. On each eyeball lies a pale iris, round and bent like the ball, so the lids cover it and it is right from as near as you like.
// From four metres on a soft glow comes before it, whole at eight, so that two points can be seen in the dark. Near means how big she is in the picture: a long lens counts as near.
struct FShine {TWeakObjectPtr<AHollow> Z;TWeakObjectPtr<UProceduralMeshComponent> Iris[2],Halo;FLinearColor Tone;};
static TArray<FShine>& ShineBook(){static TArray<FShine> B;return B;}
static void EyesOn(AHollow* Z,const FColor& Tone){
 static const TCHAR* Soft=TEXT("/Game/Night/Guns/FX/M_Spark.M_Spark");
 const auto Rig=FRig::For(Z->Mesh->GetSkeletalMeshAsset());if(Hosting()||!Rig)return;const auto& Ref=Z->Mesh->GetSkeletalMeshAsset()->GetRefSkeleton();FShine E;E.Z=Z;E.Tone=FLinearColor(Tone.R/255.f,Tone.G/255.f,Tone.B/255.f);
 for(int32 b=0;b<Ref.GetNum();b++){
  const FString Name=Ref.GetBoneName(b).ToString();const int32 s=Name.EndsWith(TEXT("LEye"))?0:Name.EndsWith(TEXT("REye"))?1:-1;if(s<0||!Rig->Rest.IsValidIndex(b))continue;
  const FTransform& Rest=Rig->Rest[b];const double Ball=FMath::Abs(Rig->Face.UnrotateVector(Rest.GetLocation()).Y)<3.1?1.57:1.80; // the women's and the men's heads of these bodies, measured
  static constexpr float Ring[]={0,.19f,.25f,.46f,.62f,.72f},Dim[]={0,.01f,.5f,1,.75f,.06f};constexpr int32 N=18;TArray<FVector> P,Nor;TArray<int32> I;TArray<FColor> C;TArray<FVector2D> Uv;
  const FLinearColor Pale=FMath::Lerp(E.Tone,FLinearColor::White,.3f)*.2f;
  for(int32 k=0;k<UE_ARRAY_COUNT(Ring);k++)for(int32 i=0;i<N;i++){const double A=2*PI*i/N,Q=Ring[k]*Ball/1.57/Ball;P.Add(FVector(FMath::Cos(Q),FMath::Sin(Q)*FMath::Cos(A),FMath::Sin(Q)*FMath::Sin(A))*(Ball+.03));Nor.Add(FVector::ForwardVector);Uv.Add(FVector2D(.5,.5));
   const float Ray=Dim[k]*(k==3||k==4?.8f+.2f*FMath::Sin(i*7.3f):1);C.Add((Pale*Ray).ToFColor(false));}
  for(int32 k=0;k+1<UE_ARRAY_COUNT(Ring);k++)for(int32 i=0;i<N;i++){const int32 a=k*N+i,d=k*N+(i+1)%N,e=a+N,g=d+N;I.Append({a,d,g,a,g,e,a,g,d,a,e,g});}
  auto M=NewObject<UProceduralMeshComponent>(Z);M->CreateMeshSection(0,P,I,Nor,Uv,C,TArray<FProcMeshTangent>(),false);if(auto L=LoadObject<UMaterialInterface>(nullptr,Glow))M->SetMaterial(0,L);
  M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCastShadow(false);M->SetVisibleInRayTracing(false);M->SetupAttachment(Z->Mesh,Ref.GetBoneName(b));M->SetRelativeTransform(FTransform(Rig->Face,Rest.GetLocation())*Rest.Inverse());M->RegisterComponent();E.Iris[s]=M;Of(Z).Parts[1].Add(M);}
 if(!E.Iris[0].IsValid()||!E.Iris[1].IsValid()){UE_LOG(LogTemp,Warning,TEXT("EYES none in %s"),*GetNameSafe(Z->Mesh->GetSkeletalMeshAsset()));return;}
 auto H=NewObject<UProceduralMeshComponent>(Z);H->SetUsingAbsoluteLocation(true);H->SetUsingAbsoluteRotation(true);H->SetUsingAbsoluteScale(true);H->SetCollisionEnabled(ECollisionEnabled::NoCollision);H->SetCastShadow(false);H->SetVisibleInRayTracing(false);H->SetupAttachment(Z->Mesh);H->SetVisibility(false);H->RegisterComponent();
 if(auto L=LoadObject<UMaterialInterface>(nullptr,Soft))H->SetMaterial(0,L);else UE_LOG(LogTemp,Warning,TEXT("EYES no soft glow"));E.Halo=H;ShineBook().Add(E);
 static const bool Once=[]{FWorldDelegates::OnWorldPostActorTick.AddLambda([](UWorld* W,ELevelTick,float){if(ShineBook().Num()&&W&&W->IsGameWorld())Shine(W);});return true;}();(void)Once;
}
static void Shine(UWorld* W){ // after everybody has moved and the camera stands
 static TAutoConsoleVariable<float> Strong(TEXT("stay.EyeGlow"),1.f,TEXT("How strong shining eyes glow from afar. 0: only the eyes themselves"));static const bool Log=FParse::Param(FCommandLine::Get(),TEXT("BeastLog"));static float Say=0;
 const auto PC=W->GetFirstPlayerController();const auto Cam=PC?PC->PlayerCameraManager:nullptr;auto& Book=ShineBook();
 for(int32 i=Book.Num()-1;i>=0;i--){
  auto& E=Book[i];auto Z=E.Z.Get();auto H=E.Halo.Get();auto A=E.Iris[0].Get(),B=E.Iris[1].Get();if(!Z||!H||!A||!B){Book.RemoveAtSwap(i);continue;}if(Z->GetWorld()!=W)continue;
  if(Z->Health<=0){A->SetVisibility(false);B->SetVisibility(false);}if(!Cam||!A->IsVisible()||Z->IsHidden()){H->SetVisibility(false);continue;}
  const FVector Eye_=Cam->GetCameraLocation();const double Far=FVector::Dist(Eye_,A->GetComponentLocation()),Near=Far*FMath::Tan(FMath::DegreesToRadians(Cam->GetFOVAngle()*.5))/FMath::Tan(FMath::DegreesToRadians(47.));
  const float K=FMath::SmoothStep(400.f,800.f,float(Near))*Strong.GetValueOnGameThread();TArray<FVector> P,Nor;TArray<int32> I;TArray<FColor> C;TArray<FVector2D> Uv,Age;const FRotationMatrix Axes(Cam->GetCameraRotation());const FVector Right=Axes.GetUnitAxis(EAxis::Y),Up=Axes.GetUnitAxis(EAxis::Z);bool Any_=false;const double Apart=FVector::Dist(A->GetComponentLocation(),B->GetComponentLocation());
  for(int32 s=0;s<2;s++){
   const auto T=E.Iris[s]->GetComponentTransform();const double Size=T.GetScale3D().X,Ball=1.7*Size;const FVector Front=T.GetUnitAxis(EAxis::X),To=(Eye_-T.GetLocation()).GetSafeNormal(),Mid=T.GetLocation()+Front*Ball+To*4*Size;
   const float See=K*FMath::SmoothStep(.1f,.55f,float(Front|To));const double Half=FMath::Min((1.5+.0012*Near)*Size,Apart*.46);Any_|=See>.01f;const FColor Tone=(E.Tone*1.f).ToFColor(false);const FColor Ink(Tone.R,Tone.G,Tone.B,uint8(FMath::Clamp(See*9,0.f,255.f)));
   for(int32 q=0;q<3;q++){const double Turn_=q*PI/3;const FVector X=(Right*FMath::Cos(Turn_)+Up*FMath::Sin(Turn_))*Half,Y=(Up*FMath::Cos(Turn_)-Right*FMath::Sin(Turn_))*Half;const int32 v=P.Num();for(int32 k=0;k<4;k++){P.Add(Mid-Eye_+X*(k&1?1:-1)+Y*(k>>1?1:-1));Nor.Add(To);Uv.Add(FVector2D(k&1,k>>1));Age.Add(FVector2D(0,0));C.Add(Ink);}I.Append({v,v+1,v+3,v,v+3,v+2,v,v+3,v+1,v,v+2,v+3});}}
  if(Any_){H->SetWorldLocation(Eye_);if(H->GetNumSections())H->UpdateMeshSection(0,P,Nor,Uv,Age,TArray<FVector2D>(),TArray<FVector2D>(),C,TArray<FProcMeshTangent>());else H->CreateMeshSection(0,P,I,Nor,Uv,Age,TArray<FVector2D>(),TArray<FVector2D>(),C,TArray<FProcMeshTangent>(),false);}H->SetVisibility(Any_);
  if(Log&&(Say-=W->GetDeltaSeconds())<=0){Say=1;UE_LOG(LogTemp,Display,TEXT("EYES %.0f away, counts as %.0f, glow %.2f, apart %.1f, %.1f above the head bone"),Far,Near,K,FVector::Dist(A->GetComponentLocation(),B->GetComponentLocation()),A->GetComponentLocation().Z-Z->Mesh->GetBoneLocation(Z->Mesh->GetBoneName(FRig::For(Z->Mesh->GetSkeletalMeshAsset())->Bone[SHead])).Z);}
 }
}
static void PatientDress(AHollow* Z){
 (void)PatientKeeps(); // so that the setting is known from the start
 Z->Gait[1]=15;Z->Pace=FMath::Clamp(HuntSlow/Z->Natural(15),.5f,2.f);Z->TrickCool=5;Z->NextMove=0;if(Hosting()||Of(Z).Dressed)return;FMind& M=Of(Z);M.Dressed=true;const bool Again=BossLap(Z->GetWorld()->GetGameState<AField>())>0;
 // What shows when her chest is open: sores that burn from the inside, down the breastbone and out along the ribs.
 FGear G;FRandomStream R(6);for(int32 i=0;i<15;i++){const float High=R.FRandRange(-13,13),Side=R.FRandRange(-8.5f,8.5f),S=R.FRandRange(1.6f,4.2f);const FVector C(13.6-Side*Side*.045,Side,High);TArray<FVector> Rim;for(int32 k=0;k<8;k++){const float A=2*PI*k/8,Q=S*R.FRandRange(.7f,1.2f);Rim.Add(C+FVector(0,FMath::Cos(A)*Q,FMath::Sin(A)*Q*1.25));}
  for(int32 k=0;k<8;k+=2)G.Quad(C+FVector(.8,0,0),Rim[k],Rim[(k+1)%8],Rim[(k+2)%8],FColor(255,uint8(R.RandRange(90,170)),24));}
 if(auto P=G.Hang(Z,SSpine2,Glow,FVector(0,0,0))){P->SetVisibility(false);M.Parts[0].Add(P);}
 EyesOn(Z,Again?FColor(255,18,8):FColor(150,255,70));
}
// Where her hands go while she holds someone: round both upper arms of the body that is really there. In the world, left and right as she sees it.
static bool PatientGrips(const AHollow* Z,FVector (&At)[2],const ARunner** Whom){
 const ARunner* R=nullptr;for(TActorIterator<ARunner> I(Z->GetWorld());I;++I)if(Holding(Z,*I)){R=*I;break;}if(!R)return false;if(Whom)*Whom=R;
 const FVector Mid=R->GetActorLocation(),Ahead=(Mid-Z->GetActorLocation()).GetSafeNormal2D(),Side(-Ahead.Y,Ahead.X,0);const double Half=R->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
 for(int32 s=0;s<2;s++)At[s]=Mid+Side*(s?20:-20)+FVector(0,0,Half*.48);
 const auto Rig=R->Suit?FRig::For(R->Suit->GetSkeletalMeshAsset()):nullptr;if(!Rig)return true;
 const auto Bone=[&](int32 b){return R->Suit->GetBoneLocation(R->Suit->GetBoneName(Rig->Bone[b]));};FVector Arm[2];for(int32 s=0;s<2;s++)Arm[s]=FMath::Lerp(Bone(s?SArmR:SArmL),Bone(s?SForearmR:SForearmL),.32);
 const double Across=(Arm[1]-Arm[0])|Side,Real=FMath::SmoothStep(14.,26.,FMath::Abs(Across));for(int32 s=0;s<2;s++)if(const FVector P=Arm[Across>0?s:1-s];FVector::Dist(P,Mid)<85)At[s]=FMath::Lerp(At[s],P,Real); // turned sideways they have no arm on either hand: then chest and back
 return true;
}
// What is behind her lips: a dark red, almost black throat, bent round the hinge of the jaw and as long as the mouth is open. The body itself is grey in there.
struct FMaw {TWeakObjectPtr<UProceduralMeshComponent> In;float Wide=-1,Low=0;};
static FMaw& Maw(const AHollow* Z){static TMap<TWeakObjectPtr<const AHollow>,FMaw> All;if(All.Num()>8)for(auto I=All.CreateIterator();I;++I)if(!I.Key().IsValid())I.RemoveCurrent();return All.FindOrAdd(Z);}
static void Throat(AHollow* Z){
 const auto Rig=FRig::For(Z->Mesh->GetSkeletalMeshAsset());if(Hosting()||!Rig||Rig->Jaw<0)return;FMaw& M=Maw(Z);const int32 Head=Rig->Bone[SHead];
 const auto Turn_=[&](int32 b){return Z->Mesh->GetBoneTransform(b).GetRotation()*Rig->Rest[b].GetRotation().Inverse();};
 const float Open=Z->Health>0?float(FMath::RadiansToDegrees(Turn_(Head).AngularDistance(Turn_(Rig->Jaw)))):0;if(FMath::Abs(Open-M.Wide)<1)return;M.Wide=Open;auto C=M.In.Get();if(Open<8){if(C)C->SetVisibility(false);return;}
 const auto& Ref=Z->Mesh->GetSkeletalMeshAsset()->GetRefSkeleton();FVector Brow=FVector::ZeroVector;int32 N=0;for(int32 b=0;b<Ref.GetNum();b++){const FString Name=Ref.GetBoneName(b).ToString();if(Name.EndsWith(TEXT("LEye"))||Name.EndsWith(TEXT("REye"))){Brow+=Rig->Face.UnrotateVector(Rig->Rest[b].GetLocation());N++;}}if(N!=2)return;Brow/=2;
 FVector Hinge=Rig->Face.UnrotateVector(Rig->Rest[Rig->Jaw].GetLocation());Hinge.Y=Brow.Y;const FVector Lip=Brow+FVector(2.3,0,-6.6)-Hinge;const double Far=FVector2D(Lip.X,Lip.Z).Size()-1.9,Up_=FMath::RadiansToDegrees(FMath::Atan2(Lip.Z,Lip.X))+9,Down=Up_-16-Open;
 if(!C){UE_LOG(LogTemp,Display,TEXT("MAW eyes %s hinge %s, lips %.1f from it"),*Brow.ToCompactString(),*Hinge.ToCompactString(),Far+1.9);C=NewObject<UProceduralMeshComponent>(Z);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->SetVisibleInRayTracing(false);C->SetupAttachment(Z->Mesh,Ref.GetBoneName(Head));C->SetRelativeTransform(FTransform(Rig->Face,FVector::ZeroVector)*Rig->Rest[Head].Inverse());C->RegisterComponent();if(auto L=LoadObject<UMaterialInterface>(nullptr,Glow))C->SetMaterial(0,L);M.In=C;}
 TArray<FVector> P,Nor;TArray<int32> I;TArray<FColor> Ink;TArray<FVector2D> Uv;constexpr int32 Rows=8,Cols=6;
 for(int32 r=0;r<=Rows;r++)for(int32 c=0;c<=Cols;c++){const double K=double(r)/Rows,S=double(c)/Cols*2-1,A=FMath::DegreesToRadians(FMath::Lerp(Up_,Down,K)),R=Far-1.1*(1-S*S);P.Add(Hinge+FVector(FMath::Cos(A)*R,S*FMath::Lerp(2.35,1.7,K),FMath::Sin(A)*R));Nor.Add(FVector::ForwardVector);Uv.Add(FVector2D(.5,.5));
  const float Rim=FMath::Pow(float(FMath::Abs(S)),3.f)*.7f+.3f*FMath::Square(float(K));Ink.Add(FColor(Rim>.55f?1:0,0,0,255));}
 for(int32 r=0;r<Rows;r++)for(int32 c=0;c<Cols;c++){const int32 a=r*(Cols+1)+c,b=a+1,e=a+Cols+1,g=e+1;I.Append({a,b,g,a,g,e,a,g,b,a,e,g});}
 C->CreateMeshSection(0,P,I,Nor,Uv,Ink,TArray<FProcMeshTangent>(),false);C->SetVisibility(true);
}
static FVector EyesOfHeld(const ARunner* R){return R->IsLocallyControlled()&&R->Eye?R->Eye->GetComponentLocation():R->GetActorLocation()+FVector(0,0,R->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()*.8);}
static void PatientLook(AHollow* Z,float D){
 Throat(Z);
 auto F=AGunFX::Get(Z);auto A=Cast<UInfectedAnim>(Z->Mesh->GetAnimInstance());const auto Rig=FRig::For(Z->Mesh->GetSkeletalMeshAsset());if(!A||!Rig)return;FMind& M=Of(Z);auto S=Z->GetWorld()->GetGameState<AField>();const bool Again=BossLap(S)>0;const uint8 Now_=Z->Mood==Staggered||Z->Stance>=HuntGallops?uint8(HuntRuns):Z->Stance;const bool Hunts_=Z->Stance<=HuntGallops;const FVector Pos=Z->GetActorLocation(),Head=Pos+FVector(0,0,85),Heart=Z->Mesh->GetBoneLocation(Z->Mesh->GetBoneName(Rig->Bone[SSpine2]));auto Me=Mine(Z);
 // From how fast she really goes, so nothing has to be sent for it.
 const float Hot=FMath::Clamp((Z->LastTravel-430)/300,0.f,1.f);M.Hot=FMath::FInterpTo(M.Hot,(Now_==HuntRuns&&Hunts_)||Now_==HuntReaches?Hot:Now_==HuntLeaps?.8f:0.f,D,2.5f);
 if(Z->LastTravel>560)Z->Gait[1]=18;else if(Z->LastTravel<470)Z->Gait[1]=15;
 if(M.Shown!=Now_){const uint8 Old=M.Shown;M.Shown=Now_;M.Clock=0;
  if(F)switch(Now_){
  case HuntOpen:F->At(F->Vary(TEXT("Pain"),3),Head,1.8f,.72f,2);F->At(F->Vary(TEXT("ZombieGroan"),4),Head,1.4f,.8f,2);break;
  case HuntReaches:F->At(F->Vary(TEXT("ZombieAttack"),4),Head,1.9f,.8f,2);F->At(F->Vary(TEXT("Alert"),4),Head,1.3f,.6f,2);break; // not Howl: that is the blizzard, it never ends
  case HuntHolds:F->At(F->Vary(TEXT("Feed"),3),Head,1.7f,.75f,2);F->At(F->Vary(TEXT("Alert"),4),Head,1.6f,.8f,2);break;
  case HuntLeaps:F->At(F->Vary(TEXT("Alert"),4),Head,1.9f,.66f,2);break;
  case HuntSheds:F->At(F->Vary(TEXT("Feed"),3),Head,1.9f,.5f,2);F->At(F->Vary(TEXT("HitFlesh"),3),Head,1.6f,.6f,2);break;}
  if(Now_==HuntHolds&&!Z->HasAuthority()&&Holding(Z,Me))Pin(Z,Me);
  if(Old==HuntHolds&&F)F->At(F->Vary(TEXT("HitFlesh"),3),Head,1.5f,.7f,2);
  if(Old==HuntLeaps&&F)for(int32 i=0;i<18;i++){const float Q=2*PI*i/18;Puff(F,Pos+FVector(FMath::Cos(Q)*50,FMath::Sin(Q)*50,-75),FVector(FMath::Cos(Q),FMath::Sin(Q),.12)*Any(180,340),20,90,.9f,FColor(92,86,78,150));}
 }
 M.Clock+=D;const float T=M.Clock,Beat=.5f+.5f*FMath::Sin(T*9);
 // ---- colour, light, sores
 const FLinearColor Cold=Again?FLinearColor(1,.05f,.03f):FLinearColor(.42f,1,.18f),Red(1,.10f,.04f),Tone=FMath::Lerp(Cold,Red,M.Hot);
 if(auto L=Z->FindComponentByClass<UPointLightComponent>()){L->SetLightColor(Now_==HuntOpen?FLinearColor(1,.55f,.12f):Tone);const float Near=FMath::Square(FMath::Clamp(float(Eye(Z)-140)/650,.06f,1.f)); // up close it would only paint your own hands
  L->SetIntensity(Near*(Now_==HuntOpen?900+900*Beat:140+620*M.Hot*(.75f+.25f*FMath::Sin(Z->GetWorld()->GetTimeSeconds()*13))));}
 for(auto K:Z->Skins)K->SetVectorParameterValue(TEXT("Flesh"),FMath::Lerp(PatientFlesh(Again),FLinearColor(.46f,.12f,.09f),M.Hot*.75f));
 for(auto& P:M.Parts[0])if(auto C=P.Get())C->SetVisibility(Now_==HuntOpen||(Now_==HuntSheds&&T<ShedWait));
 // ---- body
 FInfectedPose& W=A->Want;W.Hold=W.Steady=false;const auto Bend=[&](float Tilt,float Nod){W.Torso=FRotator3f(Tilt,0,0).Quaternion()*W.Torso;W.Skull=FRotator3f(Nod,0,0).Quaternion()*W.Skull;};
 const auto Hands=[&](const FVector& Right,FVector Fingers,FVector Palm){W.Hold=true;for(int32 s=0;s<2;s++){const double X=s?1:-1;FVector Fi=(Fingers*FVector(1,X,1)).GetSafeNormal(),Pa=Palm*FVector(1,X,1);Pa=(Pa-Fi*(Pa|Fi)).GetSafeNormal();W.Hand[s]=Right*FVector(1,X,1);W.Palm[s]=FRotationMatrix::MakeFromYZ(s?Fi:-Fi,-Pa).ToQuat();}};
 if(Z->Mood!=Staggered&&!Z->Climbing)switch(Now_){
 case HuntRuns:Bend(-6-14*M.Hot,12*M.Hot);W.Jaw=FMath::Max(W.Jaw,.4f+.8f*M.Hot);break;
 case HuntOpen:Bend(-34+6*FMath::Sin(T*7),-16+5*FMath::Sin(T*7+1));Hands(FVector(26,17,-40+3*FMath::Sin(T*7)),FVector(.35,-.1,-1),FVector(-.4,-.5,.1));W.Jaw=1.2f;break;
 case HuntReaches:{const float K=FMath::Min(1.f,T/.35f);Bend(T<GrabWait?10*K:-16,8);const double Close=FMath::Clamp((T-GrabWait)*1.2f,0.f,1.f);Hands(FMath::Lerp(FVector(22,20,-10),FMath::Lerp(FVector(20,56,22),FVector(48,30,12),Close),double(K)),FVector(.75,FMath::Lerp(.75,.1,Close),.25),FVector(.45,-1,0));W.Jaw=1.6f;break;}
 case HuntHolds:{FVector To[2];const ARunner* Whom=nullptr;const bool Real=Fours(Z)&&PatientGrips(Z,To,&Whom);const float Bite=FMath::Max(0.f,FMath::Sin(T*2*PI/.5f));if(Real){const float K=FMath::SmoothStep(0.f,.22f,T);// She comes down until her eyes are level with theirs: whoever is held looks her in the face.
   float& Low=Maw(Z).Low;if(T<=D*1.5f)Low=0;if(Whom&&T>.15f)Low=FMath::Clamp(Low+float(Z->SkullPoint().Z-EyesOfHeld(Whom).Z-1)*D*.03f,-.16f,.16f);
   W.Torso=FQuat4f::Slerp(W.Torso,FQuat4f::Identity,K);W.Skull=FQuat4f::Slerp(W.Skull,FQuat4f::Identity,K); // no swaying and looking about: she has them
   Bend(FMath::Lerp(-16.f,-19.f,K)+1.2f*FMath::Sin(T*17),9-9*Bite);W.Drop=(.34f*K+Low)*Rig->Leg;W.Plant=true;
   if(Me&&Whom==Me&&Me->IsLocallyControlled()&&!Me->Bot)if(auto PC=Cast<APlayerController>(Me->GetController())){const FRotator Now=PC->GetControlRotation(),Want=(Z->SkullPoint()-EyesOfHeld(Me)).Rotation();
    if(T<.7f)PC->SetControlRotation(FMath::RInterpTo(Now,Want,D,9));else if(const double Off=FMath::RadiansToDegrees(Now.Quaternion().AngularDistance(Want.Quaternion()));Off>13){FRotator To_=FQuat::Slerp(Now.Quaternion(),Want.Quaternion(),FMath::Min(1.,(Off-13)/Off*D*7)).Rotator();To_.Roll=0;PC->SetControlRotation(To_);}}} // and the view turns to her; after that it is theirs, as long as she stays in itelse Bend(-20+5*FMath::Sin(T*17),-6+16*Bite); // she is two heads taller: bent knees and a bent back, or her hands would not reach them
  Hands(FVector(42+2*FMath::Sin(T*23),17,2),FVector(.9,-.3,.2),FVector(0,-1,0));W.Jaw=Real?.85f+.25f*Bite:1.6f;
  if(Real){ // her hands close round their arms and stay there while she shakes
   const FTransform World=Z->Mesh->GetComponentTransform();const auto In=[&](const FVector& P){return Rig->Face.UnrotateVector(World.InverseTransformVectorNoScale(P));};const double Size=FMath::Max(.2,World.GetScale3D().X),In_=FMath::Min(1.f,T/.2f);
   W.Steady=true;W.Aim=FQuat::Identity;for(int32 s=0;s<2;s++){const double X=s?1:-1;const FVector Fingers=FVector(.9,-.25*X,.15).GetSafeNormal(),Wrist=Z->Mesh->GetBoneLocation(Z->Mesh->GetBoneName(Rig->Bone[s?SHandR:SHandL]));
    const FVector Goal=In(To[s]-Heart)+(FVector(0,6.6*X,0)-Fingers*7)*Size;W.Hand[s]=FMath::Lerp(In(Wrist-Heart),Goal,double(In_))/Size;}}
  break;}
 case HuntLeaps:if(Z->Sight.IsZero()){const float K=FMath::Min(1.f,T/.5f);Bend(-40*K,34*K);Hands(FVector(20,30,-46*K),FVector(.2,.1,-1),FVector(-.5,-.5,0));W.Drop=K*.34f*Rig->Leg;W.Plant=true;}else{Bend(14,-24);Hands(FVector(16,32,52),FVector(.35,.25,1),FVector(1,0,-.2));W.Jaw=1.5f;}break;
 case HuntSheds:Bend(22+7*FMath::Sin(T*31),24+9*FMath::Sin(T*27));Hands(FVector(4,54,-14+4*FMath::Sin(T*29)),FVector(.2,1,-.4),FVector(1,0,.3));W.Jaw=1.7f;break;}
 BeastLook(Z,F,A,*Rig,D);if(!F)return;
 // ---- the heart in your ears: faster as she does, louder as she nears
 if((M.Sound-=D)<=0){const double Far=Eye(Z);M.Sound=FMath::Lerp(1.05f,.34f,M.Hot);if(Far<2600&&Now_!=HuntOpen&&Z->Stance!=HuntFreezes&&Z->Stance!=HuntCalls)F->Cue(M.Late?TEXT("Heart1"):TEXT("Heart0"),float(.95*FMath::Pow(1-Far/2600,.7)),1+.25f*M.Hot);M.Late=!M.Late;}
 // Feet that hit hard, twice a stride.
 if(W.Clip>=0&&Now_!=HuntLeaps&&!W.Beast.IsValid()){const FClip& C=Clips()[W.Clip];const int32 Step=C.Distance>0&&Z->LastTravel>60?int32(FMath::Frac((W.Frame-C.Onset)/C.Frames+1)*2):-1;if(Step>=0&&Z->Tread>=0&&Step!=Z->Tread){F->At(F->Vary(TEXT("StepGround"),2),Pos-FVector(0,0,80),1.5f+M.Hot,.62f,2);Shake(Z,.16f+.18f*M.Hot,1000);}Z->Tread=Step;}
 // Every door she comes to is thrown out of her way.
 if(Z->LastTravel>150)for(auto& G:S->Swings)if(auto Door=G.Door.Get())if(const FTransform X=Door->GetComponentTransform();FVector::DistSquared(X.TransformPosition(FVector(G.Size.X*.5,0,G.Size.Z*.5)),Pos)<FMath::Square(150.)&&FMath::Abs(G.Speed)<4){
  const double Side=FVector::CrossProduct(X.TransformPosition(FVector(G.Size.X*.5,0,0))-X.GetLocation(),Z->GetActorForwardVector()).Z;if((G.Angle>2.3f&&Side>0)||(G.Angle<.1f&&Side<0))continue;G.Speed=Side>0?9:-9;G.Live=true;F->At(F->Vary(TEXT("HitMetal"),2),Door->GetComponentLocation(),1.6f,.6f,2);}
 if((M.Next-=D)>0)return;M.Next=.04f;
 if(Now_==HuntRuns&&M.Hot>.35f)for(int32 i=0;i<2;i++){const bool Thin=Fours(Z);if(Thin&&i)break;Puff(F,Heart+FVector(Any(-22,22),Any(-22,22),Thin?Any(5,30):Any(-50,40)),FVector(Any(-15,15),Any(-15,15),Any(15,50)),Any(8,14),Thin?40:26,.6f,Thin?FColor(uint8(70+40*M.Hot),40,34,uint8(14*M.Hot)):FColor(uint8(90+120*M.Hot),28,20,uint8(70*M.Hot)));} // she steams red as she runs
 if(Now_==HuntOpen){F->Glimmer(Heart+Z->GetActorForwardVector()*34,FLinearColor(1,.5f,.10f),(1500+1700*Beat)*FMath::Clamp(float(Eye(Z)-120)/600,.12f,1.f),560);if(FMath::FRand()<.6f)F->Embers(Heart+Z->GetActorForwardVector()*20+FVector(Any(-12,12),Any(-12,12),Any(-16,16)),.7f);}
 if(Now_==HuntSheds&&T<ShedWait)Puff(F,Heart+FVector(Any(-24,24),Any(-24,24),Any(-60,20)),FVector(Any(-90,90),Any(-90,90),Any(-60,60)),Any(5,10),40,.5f,FColor(90,8,6,190));
 if(Now_==HuntLeaps&&!Z->Sight.IsZero()){ // where she comes down: a ring closing on the place, dust falling into it
  if(!M.Lit.Equals(Z->Sight,2)){M.Lit=Z->Sight;M.OpenAt=T;F->At(TEXT("Whoosh0"),Pos,1.8f,.6f,2);}const float K=FMath::Clamp((T-M.OpenAt)/LeapFly,0.f,1.f);const FVector P=FVector(Z->Sight)+FVector(0,0,8);const FColor C(255,uint8(70-50*K),20,255);
  Hoop(F,P,LeapHarm,22,2.6f,C);Hoop(F,P,FMath::Lerp(LeapHarm,16.f,K),16,1.8f,C);F->Glimmer(P+FVector(0,0,50),FLinearColor(1,.18f,.05f),1200+4200*K,560);for(int32 i=0;i<3;i++){const float Q=Any(0,2*PI),R=Any(0,LeapHarm);Puff(F,P+FVector(FMath::Cos(Q)*R,FMath::Sin(Q)*R,Any(120,320)),FVector(0,0,-Any(160,320)),Any(4,9),14,.6f,FColor(120,110,98,130));}
 }else if(Now_!=HuntLeaps)M.Lit=FVector(1e9);
}
