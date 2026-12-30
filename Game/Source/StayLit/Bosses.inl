// The boss of each district. Included by Infected.cpp after Specials.inl.
// One kind, Titan, whose Variation is the district it was made for: 6 PATIENT ZERO, 5 THE FOREMAN, 3 THE OPERATOR, 4 THE MOTORMAN.
// Between moves it walks, climbs and strikes like any other infected (Act). A move takes over until it ends.
//          first            second            third
//   6      Volleying acid   Calling others    Charging: one lunge
//   5      Charging wall    Slamming ground   Raging: throws fire
//   3      Slamming scream  Charging bursts   Calling others
// The Motorman (4) has five: Raging, current in a fan along the floor, then again through the gaps. Slamming, rings to jump.
// Charging, he turns to current and comes back right beside you. Volleying, strikes from above. Calling, the lights go and more come.
// He runs, he hits fast, and below half health strikes follow you between his moves. Rings and leaps leave him shorted out for a moment.
// Every one of them is shown before it lands, and every one can be stepped out of or jumped.
static constexpr float ArcStep=150,ArcPace=2200,ArcWide=72,ArcLock=.45f,ArcFan=30,RingMost=1050,LeapGap=.95f,LeapMark=.5f,LeapHit=.22f,LeapWide=230,StrikeWide=165,StrikeWait=.9f;static constexpr int32 ArcMost=12;
// When each fan runs and each ring leaves, in seconds after the warning. They come in pairs with a breath between.
static float ArcTime(int32 k,bool Late){return k*(Late?.8f:.9f)+(k/2)*.6f;}
static int32 ArcCount(bool Late){return Late?4:2;}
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
static constexpr float TitanHarm[]={.7f,1,1.25f,1.55f};
namespace Night {
int32 BossMoves(int32 Map){return Map==4?5:3;}
uint8 BossMove(int32 Map,int32 Turn){
 static const uint8 Moves[3][3]={{Volleying,Calling,Charging},{Charging,Slamming,Raging},{Slamming,Charging,Calling}},Motor[5]={Raging,Slamming,Charging,Volleying,Calling};
 return Map==4?Motor[Turn%5]:Moves[Map==6?0:Map==5?1:2][Turn%3];
}
}
// Seconds of warning before a move does anything.
static float TitanWarning(int32 Map,uint8 Move){
 if(Map==4)return Move==Raging?.95f:Move==Slamming?1.f:Move==Charging?LeapMark:Move==Volleying?.7f:1.2f;
 switch(Move){case Volleying:return 1.f;case Calling:return 1.4f;case Raging:return .9f;case Slamming:return Map==3?1.15f:.95f;case Charging:return Map==6?.65f:Map==5?1.f:.8f;}return 1;
}
// The Motorman's strikes. The mark goes out at once and the current comes down on it later, whatever he is doing by then.
void AHollow::CallDown(const FVector& At,float Wait,AField* S){
 FHitResult Floor;if(!GetWorld()->LineTraceSingleByObjectType(Floor,At+FVector(0,0,70),At-FVector(0,0,400),FCollisionObjectQueryParams(ECC_WorldStatic)))return;
 const FVector P=Floor.ImpactPoint;const float Lands=float(GetWorld()->GetTimeSeconds())+Wait;
 // Survivors standing together share a mark instead of each bringing one down on all of them.
 for(const auto& E:Embers)if(FMath::Abs(E.Value-Lands)<.3f&&FVector::DistSquared(E.Key,P)<FMath::Square(170.))return;
 Embers.Add({P,Lands});S->Effect(FxMark,P,P+FVector(0,0,Wait*100),StrikeWide);
}
void AHollow::StepStrikes(AField* S){
 const float Now=GetWorld()->GetTimeSeconds();
 for(int32 i=Embers.Num()-1;i>=0;i--){
  if(Now<Embers[i].Value)continue;const FVector P=Embers[i].Key;Embers.RemoveAt(i);S->Effect(FxStrike,P,P,StrikeWide);
  TArray<ARunner*> All;for(TActorIterator<ARunner> R(GetWorld());R;++R)All.Add(*R);
  for(auto R:All)if(R->Life>0&&R->Immunity<=0&&R->GetController()&&FVector::Dist2D(R->GetActorLocation(),P)<StrikeWide&&FMath::Abs(R->GetActorLocation().Z-90-P.Z)<150&&Now-Burnt.FindRef(&*R,-9.f)>.35f&&!GetWorld()->LineTraceTestByObjectType(P+FVector(0,0,60),R->GetActorLocation(),FCollisionObjectQueryParams(ECC_WorldStatic))){Burnt.Add(&*R,Now);R->Hurt(FMath::RoundToInt(26*TitanHarm[FMath::Clamp(S->Difficulty,0,3)]),P);}
 }
}
bool AHollow::TitanStep(float D,AField* S){
 const bool Late=Health*2<Full;const int32 Map=Variation;auto Hunted=Cast<ARunner>(Prey.Get());const FVector Pos=GetActorLocation();
 if(Late&&!Wrath){
  Wrath=true;Pace*=1.4f;TrickCool=.6f;S->Effect(FxScream,Pos+FVector(0,0,90),Pos,900);UE_LOG(LogTemp,Display,TEXT("BOSS second phase with %d of %d"),Health,Full);
 }
 const auto End=[&](float Rest){Trick=NoTrick;TrickFor=0;TrickStep=0;TrickCool=Rest*(Late?.62f:1.f);Struck=false;Stuck=0;Steer=0;};
 if(Map==4){ // angry, he brings it down on them while he is still running
  StepStrikes(S);if(Late&&Mood>=Hunting&&Mood!=Staggered&&!Trick&&(NextStrike-=D)<=0){NextStrike=FMath::FRandRange(3.2f,4.6f);for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->GetController()&&FVector::Dist(R->GetActorLocation(),Pos)<4000)CallDown(R->GetActorLocation()-FVector(0,0,60)+R->GetVelocity()*FVector(1,1,0)*.35,StrikeWait,S);}
 }
 if(Climbing||Mood==Staggered||Mood==Rising){if(Trick)End(2);return false;}
 if(!Trick){
  if((TrickCool-=D)>0||Mood!=Hunting||Fall!=0||Ledge||!Hunted||Hunted->Life<=0)return false;
  const FVector To=Hunted->GetActorLocation()-Pos;const double Gap=To.Size2D(),High=FMath::Abs(To.Z);const bool View=Sees(Hunted);
  const auto Open=[&]{return View&&High<150&&(!S->TownNav.IsValid()||S->TownNav->Sight(Feet(),Hunted->GetActorLocation()-FVector(0,0,Hunted->GetCapsuleComponent()->GetScaledCapsuleHalfHeight())));};
  // Moves take turns. One that would be wasted from here is passed over.
  const int32 Many=BossMoves(Map);
  for(int32 i=0;i<Many;i++){
   const uint8 Move=BossMove(Map,NextMove+i);bool Fits=false;
   switch(Move){
   case Volleying:Fits=Map==4?Gap<3000:View&&Gap>420&&Gap<2700;break;
   case Raging:Fits=View&&Gap>(Map==4?260:380)&&Gap<(Map==4?1650:2500)&&(Map!=4||High<230);break;
   case Calling:Fits=Gap<3500&&S->Extra<FMath::Min(30,6+2*S->Wave);break;
   case Slamming:Fits=High<190&&Gap<(Map==3?640:Map==4?760:360)&&View;break;
   case Charging:if(Map==4){Fits=Gap>380&&Gap<4200;break;}Fits=Gap>(Map==6?230:330)&&Gap<(Map==6?760:Map==5?2200:1700)&&Open();break;}
   if(!Fits)continue;
   NextMove=(NextMove+i+1)%Many;Trick=Move;TrickFor=0;TrickStep=0;Struck=false;TrickAt=Hunted->GetActorLocation();ForceNetUpdate();
   if(Move==Calling)S->Effect(FxScream,Pos+FVector(0,0,90),Pos,1200);
   break;
  }
  if(!Trick){TrickCool=.3f;return false;}
  if(Map==4)UE_LOG(LogTemp,Display,TEXT("BOSS move %d from %.0f away"),Trick,Gap);
 }
 // ---- a move is running: Act is skipped, so its clocks run here
 Cool-=D;Age+=D;Shock=FMath::Max(0.f,Shock-70*D);Idle=Laps=0;TrickFor+=D;
 const float Warn=TitanWarning(Map,Trick),T=TrickFor-Warn,Skill=TitanHarm[FMath::Clamp(S->Difficulty,0,3)];
 const FVector Mark_=Hunted?Hunted->GetActorLocation():TrickAt;FVector Way=FVector::ZeroVector;float Speed=0;
 const auto Face=[&](const FVector& To,float Rate){const FVector W=(To-Pos).GetSafeNormal2D();if(!W.IsNearlyZero())SetActorRotation(FMath::RInterpTo(GetActorRotation(),FRotator(0,W.Rotation().Yaw,0),D,Rate));};
 const auto Sole=[](const ARunner* R){return R->GetActorLocation()-FVector(0,0,R->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());};
 // Running into someone: hurts once for each rush and throws them aside.
 const auto Ram=[&](int32 Harm,const FVector& Along){
  if(Struck)return;
  for(TActorIterator<ARunner> R(GetWorld());R;++R){
   if(R->Life<=0||R->Immunity>0||!R->GetController())continue;const FVector To=R->GetActorLocation()-GetActorLocation();
   if(To.Size2D()>135||FMath::Abs(To.Z)>170||(To.GetSafeNormal2D()|Along)<.1||!Clear(R->GetActorLocation()))continue;
   Struck=true;R->Hurt(FMath::RoundToInt(Harm*Skill),Pos);if(R->Life>0){const FVector Side(-Along.Y,Along.X,0);R->LaunchCharacter(Along*360+Side*((To|Side)>0?320:-320)+FVector(0,0,190),true,true);}
  }
 };
 const auto Flame=[&](const FVector& At,float Left,float Radius){AField::FAcid A;A.P=At;A.Left=Left;A.Radius=Radius;A.Harm=FMath::Max(1,FMath::RoundToInt(5*Skill));S->Acids.Add(A);S->Effect(FxFire,At,At+FVector(0,0,Left),Radius);};
 const auto Lead=[&](float Flight,float Loose){ // where they will be, give or take
  FVector At=Hunted?Sole(Hunted)+Hunted->GetVelocity()*FVector(1,1,0)*Flight*.55:TrickAt-FVector(0,0,90);const float A=FMath::FRandRange(0.f,2*PI);At+=FVector(FMath::Cos(A),FMath::Sin(A),0)*Loose*FMath::Sqrt(FMath::FRand());
  FHitResult Floor;if(GetWorld()->LineTraceSingleByObjectType(Floor,At+FVector(0,0,70),At-FVector(0,0,400),FCollisionObjectQueryParams(ECC_WorldStatic)))At=Floor.ImpactPoint;return At;};
 const FVector Mouth=Pos+FVector(0,0,75*Reach)+GetActorForwardVector()*45;
 switch(Trick){
 case Volleying:{
  if(Map==4){ // it comes down on where each of them is going and on a way out besides, and he keeps walking
   Face(Mark_,6);const int32 Waves=Late?6:4;const float Beat=Late?.42f:.5f;
   if(T>=Beat*TrickStep&&TrickStep<Waves){
    for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->GetController()&&FVector::Dist(R->GetActorLocation(),Pos)<4000){
     const FVector Q=Sole(*R)+FVector(0,0,30),V=R->GetVelocity()*FVector(1,1,0);CallDown(Q+V*(TrickStep%2?.75:.3),StrikeWait,S);
     const float A=FMath::FRandRange(0.f,2*PI);CallDown(Q+FVector(FMath::Cos(A),FMath::Sin(A),0)*FMath::FRandRange(260.f,430.f),StrikeWait,S);}
    TrickStep++;}
   if(Hunted&&T>0&&FVector::Dist2D(Pos,Mark_)>260&&S->TownNav.IsValid()&&S->TownNav->Sight(Feet(),Sole(Hunted))){Way=(Mark_-Pos).GetSafeNormal2D();Speed=210;}
   if(T>Beat*Waves+.35f)End(2.2f);break;
  }
  Face(Mark_,5);const int32 Shots=Late?5:3;
  if(T>=.3f*TrickStep&&TrickStep<Shots){const float Flight=FMath::Clamp(float(FVector::Dist2D(Pos,Mark_))/1150,.7f,1.7f);S->Lob(Mouth,Lead(Flight,TrickStep?210:60),Flight,165,FMath::RoundToInt(15*Skill),TrickStep%2==0);TrickStep++;}
  if(T>.3f*Shots+.5f)End(5);break;}
 case Raging:{
  if(Map==4){ // a fan, then a second one through the gaps of the first; angry, he does it twice. The line is set a moment before it runs.
   const int32 Count=ArcCount(Late);
   if(TrickStep<Count&&T>=ArcTime(TrickStep,Late)-ArcLock){
    if(TrickStep%2==0){TrickAt=(Mark_-Pos).GetSafeNormal2D();if(TrickAt.IsNearlyZero())TrickAt=GetActorForwardVector();SetActorRotation(FRotator(0,TrickAt.Rotation().Yaw,0));}
    TrickStep++;ForceNetUpdate();}
   if(!TrickStep)Face(Mark_,8);else SetActorRotation(FRotator(0,TrickAt.Rotation().Yaw,0));
   if(!TrickStep)Settled.Reset();TArray<TPair<FVector,FVector>> Live;TArray<int32> Fan;TArray<FVector> Line;
   for(int32 k=0;k<TrickStep;k++){const float In=T-ArcTime(k,Late);if(In<0||In-D>ArcMost*ArcStep/ArcPace)continue;
    if(In-D<0&&Hunted&&FParse::Param(FCommandLine::Get(),TEXT("BossTest")))UE_LOG(LogTemp,Display,TEXT("BOSS fan %d from %s along %.2f %.2f, player %s"),k,*Feet().ToCompactString(),TrickAt.X,TrickAt.Y,*Sole(Hunted).ToCompactString());
    for(int32 q=0;q<ArcProngs(k);q++){ArcLine(this,Feet(),ArcWay(TrickAt,k,q),Line);for(int32 i=1;i<Line.Num();i++){const float When=i*ArcStep/ArcPace;if(When>In-D&&When<=In){Live.Add({Line[i-1],Line[i]});Fan.Add(k);}}}}
   if(Live.Num()){TArray<ARunner*> All;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->Immunity<=0&&R->GetController())All.Add(*R);
    for(auto R:All){const FVector Q=Sole(R);for(int32 n=0;n<Live.Num();n++){const auto& L=Live[n];const TPair<int32,const void*> Once(Fan[n],&*R);if(Settled.Contains(Once))continue; // each fan hits a survivor once
     const FVector Along=(L.Value-L.Key)*FVector(1,1,0);const double K=((Q-L.Key)|Along)/FMath::Max(1.,Along.SizeSquared());if(K<0||K>=1)continue;
     const FVector At=FMath::Lerp(L.Key,L.Value,K);if(FVector::Dist2D(At,Q)>ArcSpread(L.Key,L.Value)||FMath::Abs(At.Z-Q.Z)>60)continue;
     Settled.Add(Once);R->Hurt(FMath::RoundToInt(28*Skill),At);break;}}}
   if(T>ArcTime(Count-1,Late)+ArcMost*ArcStep/ArcPace+.1f)End(1.9f);break;
  }
  Face(Mark_,5);const int32 Shots=Late?4:2;
  if(T>=.35f*TrickStep&&TrickStep<Shots){const float Flight=FMath::Clamp(float(FVector::Dist2D(Pos,Mark_))/1100,.75f,1.7f);const FVector At=Lead(Flight,TrickStep?260:60);S->Lob(Mouth,At,Flight,150,FMath::RoundToInt(13*Skill),false);Embers.Add({At,T+Flight});TrickStep++;}
  // The fire starts where each one lands.
  for(int32 i=Embers.Num()-1;i>=0;i--)if(T>=Embers[i].Value){Flame(Embers[i].Key,Late?9:6,150);Embers.RemoveAt(i);}
  if(TrickStep>=Shots&&Embers.IsEmpty())End(4.5f);break;}
 case Calling:
  Face(Mark_,2);if(T>=0&&!TrickStep){TrickStep=1;if(Map==4)S->Effect(FxDark,Pos,Pos,Late?7:5);const int32 Came=S->Summon(Mark_,Map==4?(Late?8:6):Late?6:4);UE_LOG(LogTemp,Display,TEXT("BOSS called %d"),Came);}
  if(T>(Map==4?.35f:.8f))End(Map==4?1.4f:5.5f);break;
 case Slamming:
  if(T<-.25f)Face(Mark_,3.5f);
  if(Map==4){ // rings of current race out along the floor: be in the air as each one passes. The second pair comes when he is angry.
   const int32 Count=Late?4:2;const FVector At=Feet()+FVector(0,0,14);
   if(TrickStep<Count&&T>=RingTime(TrickStep)){TrickStep++;S->Effect(FxShock,At,At,RingMost);}
   TArray<ARunner*> All;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->Immunity<=0&&R->GetController())All.Add(*R);
   if(!TrickStep)Settled.Reset(); // each ring is settled once for each survivor, as it reaches them
   for(int32 k=0;k<TrickStep;k++){const float In=T-RingTime(k),R1=In*RingPace;if(In<0||R1-D*RingPace>RingMost)continue;
    for(auto R:All){const double G=FVector::Dist2D(R->GetActorLocation(),Pos);const TPair<int32,const void*> Once(k,&*R);if(G>=R1||Settled.Contains(Once))continue;Settled.Add(Once);if(G>RingMost||R->GetCharacterMovement()->IsFalling()||FMath::Abs(Sole(R).Z-At.Z)>150||!Clear(R->GetActorLocation()))continue;R->Shaken=.9f;R->Hurt(FMath::RoundToInt(24*Skill),At);}}
   if(T>RingTime(Count-1)+RingMost/RingPace){End(1.6f);Shock=0;Become(Staggered,1.5f);UE_LOG(LogTemp,Display,TEXT("BOSS shorts out"));ForceNetUpdate();}
   break;
  }
  if(T>=0&&!TrickStep){
   TrickStep=1;
   if(Map==3){
    const float Wide=Late?820:680;const FVector At=Pos+FVector(0,0,40);S->Effect(FxShock,At,At,Wide);S->Blast(At,Wide,FMath::RoundToInt(24*Skill),0,nullptr,this);
    for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->Immunity<=0&&FVector::Dist(R->GetActorLocation(),Pos)<Wide&&Clear(R->GetActorLocation())){R->Shaken=1.6f;R->LaunchCharacter((R->GetActorLocation()-Pos).GetSafeNormal2D()*620+FVector(0,0,210),true,true);}
   }else{
    const float Wide=Late?500:420;const FVector At=Feet()+GetActorForwardVector()*70+FVector(0,0,25);S->Effect(FxSlam,At,At,Wide);S->Blast(At,Wide,FMath::RoundToInt(42*Skill),0,nullptr,this);
    if(Late)for(int32 i=0;i<4;i++)Flame(Feet()+FRotator(0,GetActorRotation().Yaw+45+90*i,0).Vector()*260,5,120);
   }
  }
  if(T>.8f)End(4.5f);break;
 case Charging:{
  if(Map==4){ // each leap: the place is marked, he is gone, he is there, and then it hits
   const int32 Leaps=Late?4:2,Leap=TrickStep/3,Part=TrickStep%3;const float In=T-Leap*LeapGap;
   if(Leap>=Leaps){Face(Mark_,8);if(In>-.2f){End(Landed?1.6f:.4f);if(Landed){Shock=0;Become(Staggered,1.3f);UE_LOG(LogTemp,Display,TEXT("BOSS shorts out"));}ForceNetUpdate();}break;}if(!TrickStep)Landed=0;
   Face(Mark_,10);
   if(Part==0&&In>=-LeapMark){
    // Floor close to them that he could walk to them from, and room to stand on it.
    int32 Best=-1,Seen_=0;auto Nav=S->TownNav.Get();FVector Under=Hunted?Sole(Hunted):Pos;FHitResult Hits; // jumping does not hide them
    if(Hunted&&GetWorld()->LineTraceSingleByObjectType(Hits,Under+FVector(0,0,60),Under-FVector(0,0,300),FCollisionObjectQueryParams(ECC_WorldStatic)))Under=Hits.ImpactPoint;
    if(Nav&&Hunted&&Hunted->Life>0){const FVector To=Under+Hunted->GetVelocity()*FVector(1,1,0)*.3;FCollisionQueryParams Mine(NAME_None,false,this);int32 Looks=0;
     const int32 Start=FMath::RandHelper(FMath::Max(1,Nav->Nodes.Num()));
     for(int32 n=0;n<Nav->Nodes.Num()&&Looks<40&&Seen_<3;n++){const int32 i=(Start+n)%Nav->Nodes.Num();const FVector Q=Nav->Point(i);const double G=FVector::Dist2D(Q,To);if(G<130||G>300||FMath::Abs(Q.Z-To.Z)>70)continue;Looks++;
      if(!Nav->Sight(Q,Under)||GetWorld()->OverlapBlockingTestByChannel(Q+FVector(0,0,97),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(35,87),Mine))continue;if(FMath::RandHelper(++Seen_)==0)Best=i;}}
    if(Best<0){TrickStep=Leaps*3;TrickFor=Warn+Leaps*LeapGap-.3f;break;} // nowhere to go: leave it at that
    TrickAt=S->TownNav->Point(Best);S->Effect(FxMark,TrickAt,TrickAt+FVector(0,0,(LeapMark+LeapHit)*100),LeapWide);TrickStep++;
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
  const int32 Rushes=Map==3?(Late?5:3):1;const float Run=Map==3?.27f:Map==6?.55f:2.f,Rest=Map==3?.36f:.4f,Part=Run+Rest,In=T-TrickStep*Part;
  // The line is set a moment before it runs, so a late sidestep works.
  if(In<-.2f){Face(Mark_,7);TrickAt=(Mark_-Pos).GetSafeNormal2D();
   if(Map==3&&TrickStep<Rushes-1)TrickAt=FRotator(0,TrickStep%2?-34:34,0).RotateVector(TrickAt);Struck=false;break;}
  if(TrickAt.SizeSquared()>1.5)TrickAt=GetActorForwardVector(); // knew no line yet
  if(In<0){Face(Pos+TrickAt*300,9);break;}
  if(In<Run){
   SetActorRotation(FRotator(0,TrickAt.Rotation().Yaw,0));Speed=Map==3?1500:Map==6?1000:Late?1080:930;
   const FVector Was=Pos;Walk(TrickAt,Speed,D,S);if(IsActorBeingDestroyed())return true;Stuck=0;
   const double Gone=(GetActorLocation()-Was)|TrickAt;Ram(Map==5?36:Map==6?28:20,TrickAt);
   if(Map==5){
    if(Late&&(Retry-=D)<=0){Retry=.24f;if(Fall==0)Flame(Feet(),4,110);}
    // Into a wall: he is the one who pays for it.
    Crash=D>0&&Gone<Speed*D*.3?Crash+D:0;
    if(Crash>.07f&&In>.12f){
     Crash=0;const FVector At=GetActorLocation()+TrickAt*60;S->Effect(FxSlam,At,At,170);End(3.4f);Shock=0;Become(Staggered,2.3f);UE_LOG(LogTemp,Display,TEXT("BOSS hit a wall"));ForceNetUpdate();
    }
   }
   return true;
  }
  // Between rushes he picks the next line.
  if(In<Part-.12f&&TrickStep+1<Rushes){Face(Mark_,12);TrickAt=(Mark_-Pos).GetSafeNormal2D();if(TrickStep+1<Rushes-1)TrickAt=FRotator(0,TrickStep%2?34:-34,0).RotateVector(TrickAt);}
  if(In>=Part){if(++TrickStep>=Rushes)End(Map==6?4.2f:5);else Struck=false;}
  break;}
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
void AHollow::TitanDress(){
 const int32 Map=Variation;const float Was=Mesh->GetComponentScale().X,Size=1.42f;Mesh->SetWorldScale3D(FVector(Size));Leg*=Size/FMath::Max(.1f,Was);Reach=Size;Bias*=.3f;
 if(Map==4){Gait[1]=15;Pace=FMath::Clamp(365/Natural(15),.5f,1.9f);NextStrike=2;TrickCool=1.2f;} // the only one of them that runs
 const FLinearColor Flesh=Map==4?FLinearColor(.34f,.36f,.42f):Map==6?FLinearColor(.62f,.86f,.50f):Map==5?FLinearColor(.17f,.11f,.09f):FLinearColor(.58f,.74f,.95f),Cloth=Map==4?FLinearColor(.10f,.13f,.24f):Map==6?FLinearColor(.55f,.66f,.60f):Map==5?FLinearColor(.16f,.12f,.10f):FLinearColor(.16f,.20f,.28f);
 for(auto M:Skins){M->SetVectorParameterValue(TEXT("Flesh"),Flesh);M->SetVectorParameterValue(TEXT("Cloth"),Cloth);M->SetScalarParameterValue(TEXT("Gore"),Map==6?.55f:.6f);}
 if(auto A=Cast<UInfectedAnim>(Mesh->GetAnimInstance())){A->Want.Girth=Map==3?1.05f:Map==4?1.18f:1.36f;A->Want.Limbs=Map==3?1.12f:Map==4?1.38f:1.3f;}
 if(Map==4)MotorCap(this);
 if(!Night::Hosting()&&!FindComponentByClass<UPointLightComponent>()){
  auto L=NewObject<UPointLightComponent>(this);L->SetupAttachment(Hull);L->SetRelativeLocation(FVector(95,0,70));L->SetLightColor(Map==4?FLinearColor(.42f,.70f,1):Map==6?FLinearColor(.45f,1,.2f):Map==5?FLinearColor(1,.38f,.08f):FLinearColor(.25f,.65f,1));
  L->SetAttenuationRadius(620);L->SetSourceRadius(20);L->SetCastShadows(false);L->SetIntensity(500);L->RegisterComponent();
 }
}
// What the Motorman's current looks like. Drawn from where he stands and faces, so nothing extra is sent.
static void MotorLook(AHollow* Z,AGunFX* F,uint8 Trick,float T,bool Late,float D,float& Next){
 if(!F||(Next-=D)>0)return;Next=.06f;const FVector Pos=Z->GetActorLocation(),Sole=Pos-FVector(0,0,Z->Hull->GetScaledCapsuleHalfHeight());const auto Any=[](float A,float B){return FMath::FRandRange(A,B);};
 const FLinearColor Blue(.30f,.62f,1);const bool Out=Z->Mood==Staggered;
 if(FMath::FRand()<(Out?.9f:Late?.7f:.35f))F->Jolt(Pos+FVector(Any(-30,30),Any(-30,30),Any(-40,95)),Pos+FVector(Any(-48,48),Any(-48,48),Any(-85,100)));
 if(Out){F->Jolt(Pos+FVector(Any(-30,30),Any(-30,30),Any(0,110)),Pos+FVector(Any(-110,110),Any(-110,110),Any(-85,150)));if(FMath::FRand()<.4f)F->Steam(Pos+FVector(0,0,60),FVector(Any(-.4f,.4f),Any(-.4f,.4f),1),.6f);return;}
 // Live feet: he leaves a crackle on the floor as he runs.
 if(Z->LastTravel>120&&FMath::FRand()<.6f){const FVector P=Sole+FVector(Any(-40,40),Any(-40,40),5);F->Jolt(P,P+FVector(Any(-90,90),Any(-90,90),0));}
 const FVector Lift(0,0,7);
 if(Trick==Raging){
  TArray<FVector> Line;
  for(int32 k=0;k<ArcCount(Late);k++){
   const float In=T-ArcTime(k,Late),Front=In*ArcPace/ArcStep;if(In<-ArcLock-(k%2?.3f:0)||In>ArcMost*ArcStep/ArcPace+.12f)continue;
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
  const int32 Count=Late?4:2;
  const auto Hoop=[&](double R,int32 Parts,bool Hot){for(int32 i=0;i<Parts;i++){const float A=360.f*i/Parts,B=360.f*(i+1)/Parts;const FVector P=Sole+FRotator(0,A,0).Vector()*R+Lift,Q=Sole+FRotator(0,B,0).Vector()*R+Lift;FHitResult H;
    if(Z->GetWorld()->LineTraceSingleByObjectType(H,Sole+FVector(0,0,60),(P+Q)*.5+FVector(0,0,50),FCollisionObjectQueryParams(ECC_WorldStatic)))continue;F->Jolt(P,Q);if(Hot&&i%3==0)F->Jolt(P,P+FVector(0,0,Any(24,60)));}};
  if(T<0){const float Wind=FMath::Clamp(1+T,0.f,1.f);Hoop(60+240*(1-Wind),9,false);F->Glimmer(Sole+FVector(0,0,50),Blue,900+5200*Wind*Wind,900);}
  for(int32 k=0;k<Count;k++){const float In=T-RingTime(k);const double R=In*RingPace;if(In<0||R>RingMost)continue;Hoop(FMath::Max(50.,R),FMath::Clamp(int32(R/55),8,20),true);const FVector To=Sole+FRotator(0,Any(0,360),0).Vector()*R;F->Glimmer(To+FVector(0,0,40),Blue,5200,620);}
 }
 if(Trick==Charging&&FMath::FRand()<.9f){F->Jolt(Pos+FVector(0,0,Any(-80,100)),Pos+FVector(Any(-120,120),Any(-120,120),Any(-85,130)));F->Glimmer(Pos,Blue,3800,700);}
 if(Trick==Volleying){const FVector Up=Pos+FVector(0,0,110);F->Jolt(Up+FVector(Any(-30,30),Any(-30,30),0),Up+FVector(Any(-150,150),Any(-150,150),Any(70,190)));F->Glimmer(Up,Blue,4200,800);}
 if(Trick==Calling)F->Glimmer(Pos+FVector(0,0,110),FLinearColor(1,.85f,.6f),1500,600);
}
void AHollow::TitanLook(float D){
 auto F=AGunFX::Get(this);const int32 Map=Variation;const FVector At=GetActorLocation()+FVector(0,0,70);
 if(TitanSeen!=Trick){
  TitanSeen=Trick;TrickSeen=0;
  if(F)switch(Trick){
  case Volleying:if(Map==4){F->At(TEXT("MotorCharge"),At,1.5f,1,2);F->At(TEXT("MotorRoar1"),At,1.3f,1,2);break;}F->At(F->Vary(TEXT("Feed"),3),At,1.3f,.6f,2);break;
  case Charging:if(Map==4){F->At(F->Vary(TEXT("MotorRoar"),2),At,1.3f,1.12f,2);break;}F->At(F->Vary(TEXT("Alert"),4),At,1.4f,Map==3?.85f:.58f,2);break;
  case Slamming:if(Map==4){F->At(TEXT("MotorCharge"),At,1.6f,1.15f,2);F->At(TEXT("MotorRoar0"),At,1.3f,1,2);break;}F->At(Map==3?TEXT("HordeCall"):*F->Vary(TEXT("ZombieAttack"),4),At,1.4f,Map==3?1.45f:.55f,2);break;
  case Raging:if(Map==4)F->At(TEXT("MotorCharge"),At,1.4f,1.25f,2);F->At(F->Vary(TEXT("ZombieAttack"),4),At,1.4f,.62f,2);break;}
 }
 TrickSeen+=D;const float Warn=TitanWarning(Map,Trick),T=TrickSeen-Warn;const bool Late=Health*2<Full;
 if(Map==4){
  MotorLook(this,F,Trick,T,Late,D,EmberFor);auto PC=GetWorld()->GetFirstPlayerController();auto R=PC?Cast<ARunner>(PC->GetPawn()):nullptr;
  // The rings slow whoever they catch. Each player's own game does its own survivor, as with the scream.
  if(R&&!HasAuthority()&&Trick==Slamming&&R->Life>0&&R->Immunity<=0&&!R->GetCharacterMovement()->IsFalling()){const double G=FVector::Dist2D(R->GetActorLocation(),GetActorLocation());for(int32 k=0;k<(Late?4:2);k++){const float In=T-RingTime(k);if(In>=0&&G<RingMost&&G>=(In-D)*RingPace-12&&G<In*RingPace+12&&Clear(R->GetActorLocation()))R->Shaken=.9f;}}
  // Every step is felt: once for each foot, from the stride itself.
  if(auto A=Cast<UInfectedAnim>(Mesh->GetAnimInstance());A&&A->Want.Clip>=0&&F){
   const FClip& C=Clips()[A->Want.Clip];const int32 Now_=C.Distance>0&&LastTravel>60?int32(FMath::Frac((A->Want.Frame-C.Onset)/C.Frames+1)*2):-1;
   if(Now_>=0&&Tread>=0&&Now_!=Tread){const FVector P=GetActorLocation()-FVector(0,0,80);F->At(F->Vary(TEXT("MotorStep"),3),P,1.15f,FMath::FRandRange(.94f,1.06f),2);if(R&&!Lit::Calm())R->Trauma=FMath::Max(R->Trauma,.42f*FMath::Clamp(float(1.15-FVector::Dist(R->GetActorLocation(),P)/1500),0.f,1.f));}
   Tread=Now_;
  }
  // Bent under a ceiling: the cap and shoulders drag along it, throwing sparks.
  if(F&&Crouch>.3f&&LastTravel>60&&(Scrape-=D)<=0){Scrape=FMath::FRandRange(.05f,.16f);FHitResult H;const FVector Back=GetActorLocation()+GetActorForwardVector()*FMath::FRandRange(0.f,60.f)+GetActorRightVector()*FMath::FRandRange(-35.f,35.f);if(GetWorld()->LineTraceSingleByObjectType(H,Back+FVector(0,0,20),Back+FVector(0,0,190),FCollisionObjectQueryParams(ECC_WorldStatic)))F->Jolt(H.ImpactPoint-FVector(0,0,3),H.ImpactPoint-GetActorForwardVector()*40-FVector(0,0,16));}
 }
 // Scream: each player's own game slows its own survivor, so the server and the client agree.
 if(!HasAuthority()&&Map==3&&Trick==Slamming&&T>=0&&T-D<0)if(auto PC=GetWorld()->GetFirstPlayerController())if(auto R=Cast<ARunner>(PC->GetPawn()))if(R->Life>0&&FVector::Dist(R->GetActorLocation(),GetActorLocation())<(Late?820:680)&&Clear(R->GetActorLocation()))R->Shaken=1.6f;
 const float Now=GetWorld()->GetTimeSeconds(),Wind=Trick?FMath::Clamp(TrickSeen/Warn,0.f,1.f):0;
 if(auto L=FindComponentByClass<UPointLightComponent>()){
  const float Beat=Map==5?.8f+.2f*FMath::Sin(Now*17)*FMath::Sin(Now*7.3f):Map==3?(FMath::Sin(Now*23)>.92f?.3f:1.f):Map==4?(Mood==Staggered?(FMath::FRand()<.7f?.05f:.8f):FMath::Sin(Now*31)*FMath::Sin(Now*12.7f)>.3f?.35f:1.f):.85f+.15f*FMath::Sin(Now*3);
  L->SetIntensity((Late?900:500)*Beat*(1+2.5f*Wind*Wind));
 }
 if(F&&Map==5&&(EmberFor-=D)<=0){EmberFor=.07f;F->Embers(GetActorLocation()+FVector(FMath::FRandRange(-24.f,24.f),FMath::FRandRange(-24.f,24.f),FMath::FRandRange(-50.f,95.f)),Trick==Charging&&T>0?1.6f:Late?1.2f:.8f);}
 auto A=Cast<UInfectedAnim>(Mesh->GetAnimInstance());if(!A||!Trick)return;FInfectedPose& W=A->Want;
 // Lean back through the warning, then throw everything forward.
 const float Snap=T<0?0:FMath::Exp(-T*3.5f);float Tilt=0,Nod=0;
 switch(Trick){
 case Volleying:case Raging:{if(Map==4){if(Trick==Volleying){Tilt=20*Wind;Nod=26*Wind;break;}float Hit=0;for(int32 k=0;k<ArcCount(Late);k++)if(T>=ArcTime(k,Late))Hit=FMath::Exp(-(T-ArcTime(k,Late))*3.5f);Tilt=T<0?26*Wind:14-50*Hit;Nod=T<0?14*Wind:-10*Hit;break;}const float Beat=T<0?0:FMath::Abs(FMath::Sin(T*PI/(Trick==Raging?.35f:.3f)));Tilt=T<0?24*Wind:-16*Beat;Nod=T<0?20*Wind:-10*Beat;break;}
 case Calling:Tilt=26*Wind;Nod=30*Wind;break;
 case Slamming:if(Map==4&&T>0){float Hit=0;for(int32 k=0;k<(Late?4:2);k++)if(T>=RingTime(k))Hit=FMath::Exp(-(T-RingTime(k))*3.5f);Tilt=16-60*Hit;Nod=-12*Hit;break;}Tilt=T<0?30*Wind:-46*Snap;Nod=T<0?18*Wind:-12*Snap;break;
 case Charging:Tilt=T<0?-20*Wind:-30;Nod=14;break;}
 if(Tilt>0)Tilt*=1-FMath::Min(1.f,Crouch*2);Nod*=1-Crouch; // no leaning back with a ceiling on his neck
 W.Torso=FRotator3f(Tilt,0,0).Quaternion()*W.Torso;W.Skull=FRotator3f(Nod*.6f,0,0).Quaternion()*W.Skull;W.Jaw=1.3f;
 if(Trick==Slamming||Trick==Raging||(Trick==Charging&&T<0)||(Map==4&&Trick==Volleying)){ // arms go up with the warning and come down on the beat
  const float Frames=Clips()[HookClip].Frames;W.Upper=HookClip;const bool Aloft=Map==4&&Trick==Volleying;W.UpperFrame=T<0||Aloft?Frames*.38f*Wind:FMath::Min(Frames-1,Frames*(.38f+T*1.1f));W.UpperWeight=FMath::Min(1.f,Wind*3)*(T<.7f||Aloft?1.f:FMath::Max(0.f,1-(T-.7f)*4))*(1-.75f*Crouch);
 }
}
void AHollow::TitanDeath(AField*){Trick=NoTrick;Impact=FVector(Impact)*.5;}
// Flames licking off a body, for one that burns.
void AGunFX::Embers(const FVector& Point,float Strength){
 const auto Any=[](float A,float B){return FMath::FRandRange(A,B);};
 for(int32 i=0;i<2;i++){FMote M;M.P=Point+FMath::VRand()*9;M.V=FVector(Any(-18,18),Any(-18,18),Any(70,170));M.Life=Any(.4f,.95f);M.Size=Any(.3f,.7f)*Strength;M.Drag=.8f;M.Fall=-60;M.Streak=true;M.C=FColor(255,uint8(Any(90,170)),30,230);Emit(Spark,M);}
 if(FMath::FRand()<.5f){FMote M;M.P=Point;M.V=FVector(Any(-10,10),Any(-10,10),Any(50,110));M.Life=Any(.5f,1.1f);M.Size=Any(6,10)*Strength;M.Grow=Any(12,26);M.Drag=1.2f;M.Fall=-30;M.Turn=Any(0,360);M.Spin=Any(-30,30);M.Seed=Any(0,1);M.C=FColor(44,30,24,uint8(Any(50,95)));Emit(Smoke,M);}
}
