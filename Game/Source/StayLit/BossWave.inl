// When a boss comes, what it pays, and its health bar. Included by Ward.cpp after Feats.inl.
// The boss itself is in Bosses.inl. Add -BossTest to a run with -Arena=N to check all of it.
struct FChief {const TCHAR *Name,*Line,*Tip;};
static const FChief& ChiefOf(int32 Map){
 static const FChief Six={TEXT("PATIENT ZERO"),TEXT("The first one never left the hospital."),TEXT("Keep moving when he leans back to spit.")},
  Five={TEXT("THE FOREMAN"),TEXT("He is still burning."),TEXT("When he glows, get out of his sight or hurt him.")},
  Three={TEXT("THE OPERATOR"),TEXT("Something answered the signal."),TEXT("Get behind cover when he screams.")},
  Four={TEXT("THE MOTORMAN"),TEXT("Last train. All the current is in him now."),TEXT("Jump the rings, leave the marks, hit him when he shorts out.")};
 return Map==6?Six:Map==5?Five:Map==4?Four:Three;
}
static int32 ChiefFullHealth(const AField* S){
 // About 60 to 100 seconds for one survivor at wave 5. The Motorman has less of it and is far harder to stay alive around. Each teammate adds 60%, each later boss 45% up to three times as much.
 int32 Crew=0;for(TActorIterator<ARunner> R(S->GetWorld());R;++R)Crew+=R->GetController()!=nullptr;
 static const float Skill[]={.75f,1,1.25f,1.6f};return FMath::RoundToInt((S->District==4?6600:8800)*Skill[FMath::Clamp(S->Difficulty,0,3)]*(S->Transit?S->Wave<=3?.65f:FMath::Min(3.f,1+.3f*(S->Wave/3-2)):FMath::Min(3.f,1+.45f*FMath::Max(0,S->Wave/5-1)))*(1+.6f*FMath::Max(0,Crew-1)));
}
void AField::StepBoss(float D){
 static const bool Test=FParse::Param(FCommandLine::Get(),TEXT("BossTest"));if(Test)BossCheck(D);
 if(!BossDue||Phase!=1||(BossIn-=D)>0)return;BossIn=.25f;
 TArray<ARunner*> Up;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->GetController())Up.Add(*R);if(Up.IsEmpty()||!TownNav.IsValid())return;
 ARunner* Target=Up[FMath::RandHelper(Up.Num())];const FVector Around=Target->GetActorLocation();FVector P;BossTries++;
 bool Found=FindSpawn(Around,Closest(),Closest()*FMath::Min(4.f,1.8f+.08f*BossTries),-1,P);
 if(!Found&&BossTries>50){ // nowhere hidden for over ten seconds: anywhere he can walk from will do
  const auto& Cost=TownNav->Route(Target,Around-FVector(0,0,90),GetWorld()->GetTimeSeconds());
  for(int32 i=0;i<80&&!Found&&TownNav->Nodes.Num();i++){
   const int32 C=FMath::RandHelper(TownNav->Nodes.Num());if(!Cost.IsValidIndex(C)||Cost[C]==FTownNav::Far)continue;const FVector At=TownNav->Point(C);
   if(FVector::Dist2D(At,Around)<900||GetWorld()->OverlapBlockingTestByChannel(At+FVector(0,0,97),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(35,87)))continue;P=At;Found=true;}
 }
 if(!Found)return;auto Z=Spawn(P,Titan,Hunting,true);if(!Z)return;
 // One that was taken away because it was stuck comes back exactly as hurt as it was.
 const bool Back=ChiefHealth>0;Z->Full=Back?ChiefFull:ChiefFullHealth(this);Z->Health=Back?ChiefHealth:Z->Full;ChiefHealth=0;
 Z->SetActorRotation((Around-P).Rotation());Z->Prey=Target;Z->ForceNetUpdate();Chief=Z;BossDue=false;BossTries=0;ForceNetUpdate();
 if(!Back)Effect(FxChiefIn,P+FVector(0,0,95),P,0);
 UE_LOG(LogTemp,Display,TEXT("BOSS %s %s at %s with %d of %d"),ChiefOf(District).Name,Back?TEXT("returns"):TEXT("arrives"),*P.ToCompactString(),Z->Health,Z->Full);
}
void AField::ChiefFell(AHollow* Z){
 Chief=nullptr;BossDue=false;const int32 Pay=3000+500*FMath::Max(0,Wave/(Transit?3:5)-1);Points+=2000;
 for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController()){R->Earn(Pay);R->Feat(Lit::NBoss,District,R->FeatIn&&!(R->FeatBits&Lit::MDown)?1:0);}
 PulseLeft=0;Reinforce=FMath::Max(Reinforce,6.f);Effect(FxChiefDown,Z->GetActorLocation(),Z->GetActorLocation(),0);ForceNetUpdate();
 UE_LOG(LogTemp,Display,TEXT("BOSS down, wave %d, $%d each"),Wave,Pay);
}
template<class FT,class FC,class FR> static void DrawBossHud(ARunner* P,AField* S,float W,float H,float F,const FT& Text,const FC& Centered,const FR& Rect){
 static TWeakObjectPtr<AHollow> Was;static float Trail=1,Shown=0,Came=-99;static int32 CameWave=-1;
 const float Now=S->GetWorld()->GetTimeSeconds(),D=FMath::Clamp(S->GetWorld()->GetDeltaSeconds(),0.f,.1f);AHollow* Z=S->Chief.Get();const bool On=IsValid(Z)&&Z->Health>0&&Z->Full>0;const auto& Who=ChiefOf(S->District);
 const auto Paper=Lit::Cream(),Ember=Lit::Ember();
 if(On&&Was.Get()!=Z){Was=Z;Trail=float(Z->Health)/Z->Full;if(CameWave!=S->Wave||Came>Now){CameWave=S->Wave;Came=Now;}} // one that comes back is not announced twice
 Shown=FMath::FInterpConstantTo(Shown,On?1.f:0.f,D,3);
 if(On&&Shown>0){
  const float K=FMath::Clamp(float(Z->Health)/Z->Full,0.f,1.f);Trail=K>Trail?K:FMath::Max(K,Trail-D*FMath::Max(.05f,(Trail-K)*1.4f));
  const float X=.335f,Wide=.33f,Y=.178f,Tall=.0115f;const bool Late=K<.5f;const FLinearColor Blood=Late?FLinearColor(1,.17f,.05f)*(.85f+.15f*FMath::Sin(Now*7)):FLinearColor(.72f,.055f,.035f);
  Rect(X-.004f,Y-.036f,Wide+.008f,Tall+.044f,FLinearColor(.006f,.008f,.01f,.62f*Shown));
  Centered(Who.Name,.5f,Y-.033f,1.45f,(Late?Ember:Paper).CopyWithNewOpacity(Shown));
  Rect(X,Y,Wide,Tall,FLinearColor(.03f,.03f,.035f,.9f*Shown));Rect(X,Y,Wide*Trail,Tall,FLinearColor(.95f,.80f,.55f,.55f*Shown));Rect(X,Y,Wide*K,Tall,Blood.CopyWithNewOpacity(Shown));
  Rect(X+Wide*.5f-.0008f,Y-.003f,.0016f,Tall+.006f,Paper.CopyWithNewOpacity(.9f*Shown));
  // While the Foreman stokes: how far his health has to come down to break it.
  static float Break=-1;if(S->District!=5||Z->Trick!=Raging)Break=-1;else{
   if(Break<0)Break=FMath::Max(0.f,float(Z->Health)/Z->Full-StokeShare);
   if(K>Break){const float Blink=.65f+.35f*FMath::Sin(Now*14);Rect(X+Wide*Break,Y,Wide*(K-Break),Tall,FLinearColor(1,.72f,.16f,Blink*Shown));Rect(X+Wide*Break-.0012f,Y-.006f,.0024f,Tall+.012f,FLinearColor(1,.9f,.5f,Shown));Centered(TEXT("GET BEHIND SOMETHING, OR BREAK IT"),.5f,Y+Tall+.012f,1.25f,FLinearColor(1,.72f,.2f,Shown));}
  }
  // His other two attacks start at your feet or behind the gun, so they are named as well.
  static float Told=-9;static uint8 Last=0;if(S->District==5&&(Z->Trick==Volleying||Z->Trick==Slamming)){Told=Now;Last=Z->Trick;}
  if(S->District==5&&Z->Trick!=Raging&&Last&&Now>=Told&&Now-Told<(Last==Volleying&&Z->Trick!=Slamming?3.f:.1f))Centered(Last==Volleying?TEXT("FIRE FOLLOWS ONE OF YOU. KEEP MOVING"):TEXT("RUN FOR THE GAP"),.5f,Y+Tall+.012f,1.25f,FLinearColor(1,.72f,.2f,Shown));
 }
 const float Age=Now-Came;
 if(Age>=0&&Age<3.6f&&CameWave==S->Wave){const float A=FMath::Clamp(FMath::Min(Age*4,(3.6f-Age)*1.6f),0.f,1.f);Centered(Who.Name,.5f,.25f,4.2f,FLinearColor(.95f,.16f,.06f,A));Centered(Who.Line,.5f,.352f,1.6f,Paper.CopyWithNewOpacity(A));}
}
// -BossTest: a boss wave from start to finish, moved along by hand. Runs in under a minute of game time.
void AField::BossCheck(float D){
 static int32 Leg=0,Bad=0,Move=0,Kept=0,KeptFull=0,Purse=0,Looks=0;static float At=0,Clock_=0;static bool Began=false;
 static TSet<TWeakObjectPtr<AHollow>> Known;ARunner* P=nullptr;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController()){P=*R;break;}
 if(!P||!TownNav.IsValid()||Leg==9)return;Clock_+=D;At+=D;static bool Stung=false;static int32 Least=100;Least=FMath::Min(Least,P->Life);if(P->Life<100&&Chief&&Chief->Trick)Stung=true;P->Life=100;
 for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Kind==Titan)Known.Add(*Z);
 const auto Say=[&](const FString& What,bool Good){Bad+=!Good;UE_LOG(LogTemp,Display,TEXT("BOSS %s %s"),Good?TEXT("PASS"):TEXT("FAIL"),*What);};
 const auto Go=[&](int32 To){Leg=To;At=0;};
 const auto Alone=[&]{TArray<AHollow*> Out;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(*Z!=Chief&&Z->Health>0)Out.Add(*Z);for(auto Z:Out)Z->Destroy();Owed.Reset();Seed=FMath::Max(Seed,HordeTarget());};
 const auto Finish=[&]{UE_LOG(LogTemp,Display,TEXT("BOSS TEST done, %d failed, %.0f s"),Bad,Clock_);Leg=9;if(auto PC=Cast<APlayerController>(P->GetController()))PC->ConsoleCommand(TEXT("quit"));};
 if(Clock_>(District==4||District==5?210:110)){Say(FString::Printf(TEXT("ran out of time at step %d"),Leg),false);Finish();return;}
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
 case 1:if(!Chief&&At<20)return;Say(TEXT("boss arrives and is known"),Chief!=nullptr);if(!Chief){Finish();return;}Began=false;Move=0;Looks=0;Go(District==5?11:2);break;
 case 2:{ // each move in turn
  P->Immunity=9;Alone();if(!Chief){Say(TEXT("boss still there"),false);Finish();return;}
  const TCHAR* Names[]={TEXT("first move"),TEXT("second move"),TEXT("third move"),TEXT("fourth move"),TEXT("fifth move")};const int32 Many=BossMoves(District);
  if(!Began){if(Chief->Trick)return;const bool Near=District==4&&Move==1||District==3&&Move==0;if(!Put(Near?230:District==6&&Move==2?320:560,Near?330:District==6&&Move==2?640:1100)){if(++Looks>20){Say(FString(Names[Move])+TEXT(" (no open floor)"),false);Looks=0;if(++Move>=Many)Go(3);}return;}Chief->NextMove=Move;Chief->TrickCool=0;Began=true;At=0;Looks=0;return;}
  const uint8 Want=BossMove(District,Move);
  if(Chief->Trick==Want||At>4){Say(Names[Move],Chief->Trick==Want);if(Chief->Trick==Want)Go(8);else if(++Move>=Many)Go(3);Began=false;}
  break;}
 case 8:P->Immunity=9;if(!Chief){Say(TEXT("boss survived his own move"),false);Finish();return;}if(Chief->Trick&&At<7)return;Say(FString::Printf(TEXT("move %d ends after %.1f s"),Move+1,At),!Chief->Trick);++Move;if(Move>=5&&District==4){Move=0;Began=false;Go(10);}else Go(Move>=BossMoves(District)?3:2);break;
 case 10:{ // the Motorman's current: what it hits, and that each way out of it works
  static const TCHAR* What[]={TEXT("the rings sting whoever stands"),TEXT("a jump clears the rings"),TEXT("the fan hits whoever stands"),TEXT("stepping into each gap clears the fans")};static bool Moved=false;static int32 Steps=0;static FVector Spot;
  Alone();if(!Chief){Say(TEXT("boss still there"),false);Finish();return;}static int32 Tries=0;const uint8 Trick_=Move%4<2?Slamming:Raging;const bool Late=Move>=4;const FString Which=FString(What[Move%4])+(Late?TEXT(", angry"):TEXT(""));static bool Again=false;static FVector Post;if(!Move&&!Began&&!Tries++)Post=P->GetActorLocation();
  if(!Began){P->Immunity=9;if(FVector::Dist2D(P->GetActorLocation(),Post)>60)P->SetActorLocation(Post,false,nullptr,ETeleportType::TeleportPhysics);if(Chief->Trick||!P->GetCharacterMovement()->IsMovingOnGround()||!Put(Move%4<2?230:700,Move%4<2?330:1000)){if(At>8){Say(Which+TEXT(" (no open floor)"),false);Move=Late?8:4;Go(Late?4:3);}return;}Chief->NextMove=Move%4<2?1:0;Chief->TrickCool=0;Began=true;Moved=Again=Stung=false;Steps=0;Spot=P->GetActorLocation();At=0;return;}
  P->Immunity=Chief->Trick==Trick_?0:9;
  Chief->NextStrike=9; // the strikes that follow him about have no part in this
  // One jump for each ring, a third of a second before it arrives.
  if(Move%4==1&&Chief->Trick==Trick_&&Steps<(Late?4:2)&&Chief->TrickFor-1>=RingTime(Steps)+FVector::Dist2D(P->GetActorLocation(),Chief->GetActorLocation())/RingPace-.34f){Moved=true;Steps++;P->LaunchCharacter(FVector(0,0,730),true,true);}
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
  P->Immunity=0;const int32 Now_=Move;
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
  if((Now_==6||Now_==8)&&At>.3f&&Steps<(Now_==8?2:1)&&Chief->Settled.Num()>=Steps){ // into the first gap, and into the second once the first wall is by
   const FVector From=Chief->GetActorLocation(),Told=Chief->Grip;const double Turn=Steps?Told.Z:Told.Y,G=FVector::Dist2D(Spot,From)/FMath::Cos(FMath::DegreesToRadians(Turn));FVector Q=From+FRotator(0,int32(Told.X)%1000+Turn,0).Vector()*G;Q.Z=Spot.Z;FHitResult H;
   if(GetWorld()->LineTraceSingleByObjectType(H,Q+FVector(0,0,90),Q-FVector(0,0,200),FCollisionObjectQueryParams(ECC_WorldStatic)))Q=H.ImpactPoint;Jump(Q);}
  if(Chief->Trick&&At<9)return;const bool Burns=Now_==0||Now_==3||Now_==5||Now_==7;
  Done(FString::Printf(TEXT(", %d left of 100, %d steps"),FMath::Min(100,Least),Steps),!Chief->Trick&&Stung==Burns&&(Burns?Least>0:Steps>=(Now_==4?6:Now_==8?2:1)));
  break;}
 case 3:P->Immunity=9;Alone();if(At<2.5f)return;Say(TEXT("wave goes on while he lives"),Phase==1&&Chief&&HordeRemaining>0);if(!Chief){Finish();return;}Chief->Health=Chief->Full*45/100;Go(4);break;
 case 4:P->Immunity=9;if(!Chief||At<1.5f)return;if(District==4&&Move==4){Say(TEXT("second phase"),Chief->Wrath);Began=false;Go(10);return;}if(District==5&&Move==7){Say(TEXT("second phase"),Chief->Wrath);Began=false;Go(11);return;}if(District!=4&&District!=5)Say(TEXT("second phase"),Chief->Wrath);Kept=Chief->Health;KeptFull=Chief->Full;Withdraw(Chief);Say(TEXT("taken away when stuck"),!Chief&&BossDue);Go(5);break;
 case 5:Alone();if(At<.5f)return;if(!Chief&&At<20)return;Say(TEXT("same health when he returns"),Chief&&Chief->Health==Kept&&Chief->Full==KeptFull);Say(FString::Printf(TEXT("came twice in all, seen %d"),Known.Num()),Known.Num()==2);if(!Chief){Finish();return;}
  {AHollow* Z=Chief;Purse=P->Cash;Z->Hit(Z->Health+1,FVector::ForwardVector);Say(FString::Printf(TEXT("pays $%d"),P->Cash-Purse),P->Cash-Purse>=3000);Say(TEXT("no boss left"),!Chief&&!BossDue&&Z->Health<=0);}Alone();Go(6);break;
 case 6:Alone();if(Phase==1&&At<6)return;Say(TEXT("wave ends after him"),Phase==0&&Wave==5);Finish();break;
 }
}
