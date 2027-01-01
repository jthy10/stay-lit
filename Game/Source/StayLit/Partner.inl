// The partner of a solo game: Tompkins if the player is Fields, or the other way round. Included by Folk.cpp, server only.
// He looks for trouble around the player first, keeps out of the way and out of the line of fire, and leaves the fight to
// the player: how much he may do follows from how many of the kills were his (Share).
APartnerMind::APartnerMind(){PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.bStartWithTickEnabled=true;}
// With a few kills to start from, so that the first one does not count for everything.
float APartnerMind::Share() const{
 const auto B=Cast<ARunner>(GetPawn());const auto P=Lead.Get();if(!B||!P)return .33f;
 const float Mine=FMath::Max(0,B->Eliminations-Base),His=FMath::Max(0,P->Eliminations-HisBase);return (Mine+2)/(Mine+His+6);
}
// Someone who walks right through him sees neither the inside of a jacket nor a back that fills the screen. His shadow stays.
void APartnerMind::Clear_(ARunner* B,bool Off){
 if(Off==Unseen||!B->Suit)return;Unseen=Off;B->Suit->SetHiddenInGame(Off,true);
}
void APartnerMind::Tick(float D){
 Super::Tick(D);auto B=Cast<ARunner>(GetPawn());auto S=GetWorld()->GetGameState<AField>();
 if(!B||!S||!HasAuthority()||S->District<0||S->Phase>=3||!S->TownNav.IsValid()||S->TownNav->First.IsEmpty()||D<=0)return;
 if(!IsPlayer(Lead.Get())){Lead=nullptr;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(IsPlayer(*R)){Lead=*R;break;}
  if(auto P=Lead.Get()){P->MoveIgnoreActorAdd(B);B->MoveIgnoreActorAdd(P);Base=B->Eliminations;HisBase=P->Eliminations;}} // the two never block each other in a doorway
 auto P=Lead.Get();if(!P)return;
 if(Seed==0){Seed=FMath::FRandRange(1.f,900.f);Look=B->GetActorRotation();Stood=P->GetActorLocation();}
 if(B->Eliminations<Base||P->Eliminations<HisBase){Base=B->Eliminations;HisBase=P->Eliminations;} // a new chapter counts from nothing
 if(B->Eliminations-Base+P->Eliminations-HisBase>70){Base+=(B->Eliminations-Base)/2;HisBase+=(P->Eliminations-HisBase)/2;}  // what happened long ago counts less
 if(Unseen&&(Staged(this)||B->Life<=0))Clear_(B,false);
 if(Staged(this)){ // a cutscene has him: afterwards he goes on from wherever it left him
  if(B->Helping)B->Use(61,Look);B->Rest=0;Look=FRotator(0,B->GetActorRotation().Yaw,0);SetControlRotation(Look);Mark=nullptr;HasSpot=false;Calm=0;Linger=0;Lonely=0;LetGo(B,Stride,false);Stood=P->GetActorLocation();return;
 }
 if(B->Life<=0){
  if(Was){Was=0;Bark(B,TEXT("down"),0);B->Rest=0;Aiding=false;Mark=nullptr;HasSpot=false;LetGo(B,Stride,true);}
  // Nobody has to nurse him: left alone he gets up by himself in the end.
  double Close=1e9;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Health>0)Close=FMath::Min(Close,FVector::Dist(Z->GetActorLocation(),B->GetActorLocation()));
  if(B->Aid<=0&&(B->Bleed<3||(B->Bleed<14&&Close>1100))){B->Stand(50,3);Mercies++;}
  return;
 }
 {const double Gap=FVector::Dist(B->GetActorLocation(),P->GetActorLocation());Clear_(B,Unseen?Gap<88:Gap<72);}
 Was=1;Watch(B,P,S,D);if((Ponder-=D)<=0){Ponder=.16f;Choose(B,P,S);}
 Go(B,P,S,D);Shoot(B,P,S,D);Talk(B,P,S,D);Leisured(B,P,S,D);
}
// Who is about, and which of them could be shot at from here. A few looks each frame.
void APartnerMind::Watch(ARunner* B,ARunner* P,AField* S,float D){
 const FVector Me=B->GetActorLocation(),Him=P->GetActorLocation(),View=P->GetControlRotation().Vector();
 if((Survey-=D)<=0){
  Survey=.25f;Foes.RemoveAll([](const FFoe& F){return !F.Z.IsValid()||F.Z->Health<=0;});
  for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Active()&&FVector::DistSquared(Z->GetActorLocation(),Me)<FMath::Square(4200.)&&!Foes.ContainsByPredicate([&](const FFoe& F){return F.Z.Get()==*Z;}))Foes.AddDefaulted_GetRef().Z=*Z;
 }
 double Close=1e9;TArray<FVector,TInlineAllocator<4>> Kin;for(TActorIterator<AFolk> K(GetWorld());K;++K)if(K->Kin())Kin.Add(K->GetActorLocation());
 for(auto& F:Foes){
  const auto Z=F.Z.Get();if(!Z||Z->Health<=0){F.Clear=false;F.Mine=F.His=1e9;continue;}
  const FVector At=Z->GetActorLocation();F.Mine=FVector::Dist(At,Me);F.His=FVector::Dist(At,Him);F.High=FMath::Min(FMath::Abs(At.Z-Me.Z),FMath::Abs(At.Z-Him.Z));F.Behind=F.His<1100&&((At-Him).GetSafeNormal2D()|View.GetSafeNormal2D())<.25;
  F.Kin=1e9;for(const FVector& K:Kin)F.Kin=FMath::Min(F.Kin,FVector::Dist(At,K));
  if(F.Clear)F.Since+=D;else F.Lost+=D;if(FMath::Abs(At.Z-Me.Z)<700)Close=FMath::Min(Close,FMath::Min(F.Mine,F.His));
 }
 Calm=Close<2200?0:Calm+D;
 for(int32 k=0;k<6&&Foes.Num();k++){
  auto& F=Foes[(Glances=(Glances+1)%Foes.Num())];const auto Z=F.Z.Get();if(!Z||Z->Health<=0||F.Mine>3300)continue;
  bool Friend;F.Clear=OpenLine(B,B->Eye->GetComponentLocation(),Z->Chest(),Friend)||Friend;if(F.Clear)F.Lost=0;else F.Since=0;
 }
}
// The one that worries him most. What the player is already aiming at is left to the player.
void APartnerMind::Choose(ARunner* B,ARunner* P,AField* S){
 const float Part=Share();const int32 Held=Part<.25f?0:Part<.3f?1:Part<.345f?2:3;const FVector Eyes=P->GetActorLocation()+FVector(0,0,70),View=P->GetControlRotation().Vector();
 const auto Tale=ACampaign::Of(S);const bool Low=Tale&&Tale->Families&&Tale->Kin<.6f;double Most=0;AHollow* Best=nullptr;bool Urgent=false;
 for(const auto& F:Foes){
  const auto Z=F.Z.Get();if(!Z||Z->Health<=0||(!F.Clear&&F.Lost>.5f))continue;
  const bool Kins=F.Kin<(Low?420:300); // upon the families: his to stop while the crew is busy, and all the more once it gets tight for them
  const bool Dire=(Kins&&Low)||F.Mine<210||(F.His<230&&F.Behind)||(P->Life<=0&&F.His<600)||(P->Life<30&&F.His<350),Danger=Held==3?Dire:Dire||Kins||F.Mine<330||F.His<270||(F.Behind&&F.His<650),Boss=Z->Kind==Titan;
  if(Held==3&&!Danger&&!Boss)continue;if(Held==2&&!Danger&&!Boss&&Z->Health<=40)continue; // nearly down: that one is the player's
  double V=FMath::Max(0.,1900-F.His)+FMath::Max(0.,1000-F.Mine)*.9+(F.Behind?750:0)+(F.Mine<350?900:0)+(Danger?600:0)+(Kins?Low?1500:800:0)+300-F.Mine*.1;
  if(P->Life>0&&((Z->Chest()-Eyes).GetSafeNormal()|View)>.985)V-=1100;
  if(Z->Kind==Screamer)V+=400;if(Z->Kind==Bloater)V+=F.His<550||F.Mine<500?-1500:300; // its gas would be all over them
  if(Z==Mark.Get())V+=280;if(V>Most){Most=V;Best=Z;Urgent=Danger;}
 }
 if(Best!=Mark.Get()){
  Mark=Best;Steady=0;Burst=0;React=FMath::FRandRange(.22f,.44f)*(Urgent?.75f:1.f);
  Head=Best&&Part<.33f&&FMath::FRand()<.35f&&FVector::Dist(Best->GetActorLocation(),B->GetActorLocation())<1400;
 }
 Firm=Urgent;
}
void APartnerMind::Arm(ARunner* B,AField* S,double Gap){
 if(Swap>0||B->ReloadTime>0||Burst>0)return;
 const auto Fed=[&](int32 T){if(!(B->Owned&(1<<T)))return false;const int32* Stock=B->Spare(T);return (B->Tool==T?B->Clip:B->Rounds[T])>0||!Stock||*Stock>0;};
 const double Wide=B->Who==Story::Tompkins?950:600; // Tompkins likes the shotgun, Fields the rifle
 int32 Want=2;if(Fed(3)&&(Gap<Wide+(B->Tool==3?150:0)||!Fed(5)))Want=3;else if(Fed(5))Want=5;if(Want==3&&Gap>1500)Want=2;
 if(Want!=2&&Share()>.345f&&B->Clip>0&&Lead.IsValid()&&Lead->Life>0&&(!Mark.IsValid()||Mark->Kind!=Titan))Want=2; // saves the good ammunition while the player has it in hand
 if(Want!=B->Tool){B->Use(30+Want,Look);Fuse=FMath::Max(Fuse,.5f);Swap=5.5f;}
}
// Eyes and gun: a human's reaction, a hand that needs a moment to steady, and short bursts.
void APartnerMind::Shoot(ARunner* B,ARunner* P,AField* S,float D){
 const FVector Eyes=B->Eye->GetComponentLocation();const float Now=GetWorld()->GetTimeSeconds();auto Z=Mark.Get();if(Z&&Z->Health<=0)Z=nullptr;
 Fuse-=D;Swap-=D;const float Part=Share();const bool Aiming=DrumFor>0||Z!=nullptr;FVector To=FVector::ZeroVector;FRotator Want=Look;
 if(DrumFor>0){DrumFor-=D;To=Drum;}else if(Z)To=Head?Z->SkullPoint():Z->Chest();
 if(Aiming){
  Steady+=D;const double Gap=FVector::Dist(To,Eyes);Want=(To-Eyes).Rotation();
  const float Err=FMath::Lerp(3.1f,.55f,FMath::Clamp(Steady/.95f,0.f,1.f))*(1+float(B->GetVelocity().Size2D())/600)*(Part>.345f?1.7f:1.f)*(P->Life<=0?.8f:1.f);
  Want.Yaw+=Err*1.5f*FMath::PerlinNoise1D(Now*1.25f+Seed);Want.Pitch+=Err*1.1f*FMath::PerlinNoise1D(Now*1.4f+Seed+77);Arm(B,S,Gap);
 }else{
  Steady=0;const FVector V=B->GetVelocity()*FVector(1,1,0);
  if(Leading&&V.Size()<60)Want=(P->GetActorLocation()-Eyes).Rotation();            // "this way": waits for the player, looking at them
  else if(V.Size()>90){Want=V.Rotation();Want.Yaw+=26*FMath::PerlinNoise1D(Now*.33f+Seed);Want.Pitch=-3+5*FMath::PerlinNoise1D(Now*.4f+Seed+9);}
  else{
   // Standing: one look after another, mostly away from the player, now and then at them.
   if((Hoot-=D)<=0){Hoot=FMath::FRandRange(2.2f,5.5f);const float Out=(Eyes-P->GetActorLocation()).Rotation().Yaw;const bool Glance=FMath::FRand()<.24f;Wander=FVector(Glance?Out+180:Out+FMath::FRandRange(-85.f,85.f),Glance?-2:FMath::FRandRange(-9.f,5.f),0);}
   Want=FRotator(Wander.Y,Wander.X,0);
  }
 }
 const FRotator Off=(Want-Look).GetNormalized();const float Most=(Aiming?430.f:150.f)*D,Pull=FMath::Min(1.f,(Aiming?11.f:3.2f)*D);
 Look.Yaw=FRotator::NormalizeAxis(Look.Yaw+FMath::Clamp(float(Off.Yaw)*Pull,-Most,Most));Look.Pitch=FMath::Clamp(float(FRotator::NormalizeAxis(Look.Pitch))+FMath::Clamp(float(Off.Pitch)*Pull,-Most,Most),-70.f,70.f);Look.Roll=0;
 SetControlRotation(Look);B->FaceRotation(Look,D);
 // ---- loading when there is time for it, or when there is no choice
 if(B->ReloadTime<=0&&B->Tool>=2&&B->Tool<=5){
  double Close=1e9;for(const auto& F:Foes)if(F.Clear)Close=FMath::Min(Close,F.Mine);const int32 Full=B->Holds(B->Tool),Had=B->Clip;
  if(Had<Full&&(Had<=0||(Calm>2.5f&&Had<Full)||(Had<Full/2&&Close>750&&Burst<=0))){
   if(const int32* Stock=B->Spare(B->Tool);Stock&&*Stock<=0){if(Had<=0){Swap=0;Arm(B,S,Close);}}
   else{B->Use(10,Look);if(B->ReloadTime>0&&Close<1500&&FMath::FRand()<.5f)Bark(B,TEXT("reload"),28);Burst=0;}
  }
 }
 if(Calm>3){if(B->Owned&8)B->Shells=FMath::Max(B->Shells,24);if(B->Owned&32)B->Carbine=FMath::Max(B->Carbine,90);} // he looks after his own pockets
 if(!Aiming||Fuse>0||Steady<React||Sprint)return;
 const double Gap=FVector::Dist(To,Eyes);const FRotator Left=((To-Eyes).Rotation()-Look).GetNormalized();const double Fine=FMath::RadiansToDegrees(FMath::Atan2(B->Tool==3?60.:24.,Gap))+.5;
 if(FMath::Max(FMath::Abs(Left.Yaw),FMath::Abs(Left.Pitch))>Fine||B->ReloadTime>0&&B->Tool!=3)return;
 bool Friend;if(!OpenLine(B,Eyes,To,Friend)||InTheWay(B,P,Eyes,Look.Vector(),Gap)){Fuse=.1f;if((Wedge+=.1f)>.5f){Wedge=0;HasSpot=false;Mark=nullptr;}return;}
 Wedge=0;if(Burst<=0)Burst=B->Tool==5?FMath::RandRange(3,5):B->Tool==2?FMath::RandRange(2,3):1;
 const int32 Had=B->Clip;if(Had<=0){Fuse=.2f;return;}
 FRotator Aim=Look;Aim.Yaw+=FMath::FRandRange(-.22f,.22f);Aim.Pitch+=FMath::FRandRange(-.22f,.22f);B->Use(1,Aim);if(B->Clip>=Had){Fuse=.05f;return;}
 Shots++;Burst--;if(DrumFor>0&&B->Tool==3)DrumFor=0;Look.Pitch+=B->Tool==3?2.6f:B->Tool==5?.42f:1.1f;Look.Yaw+=FMath::FRandRange(-.4f,.4f);
 const bool Boss=Z&&Z->Kind==Titan;
 if(Burst>0)Fuse=B->Tool==5?.115f:FMath::FRandRange(.24f,.34f);
 else Fuse=(B->Tool==5?FMath::FRandRange(.38f,.85f):B->Tool==3?FMath::FRandRange(1.f,1.45f):FMath::FRandRange(.45f,.9f))*(Part<.25f?.75f:Part<.345f?1.f:2.3f)*(P->Life<=0||(Firm&&Part<.345f)?.6f:1.f)*(Boss?1.5f:1.f);
}
// A place with a view beside the player: not in front of their gun, not in a doorway, not on the stairs.
bool APartnerMind::FindSpot(ARunner* B,ARunner* P,AField* S,bool Fight,FVector& Out){
 const auto& Nav=*S->TownNav;const FVector His=SoleOf(P),Me=SoleOf(B),V=P->GetVelocity()*FVector(1,1,0);const auto& Cost=S->TownNav->Route(P,His,GetWorld()->GetTimeSeconds());
 const FVector View=P->GetControlRotation().Vector().GetSafeNormal2D(),Hub=His+V.GetClampedToMaxSize(700)*.55;const double Want=Fight?400:290,Far=Fight?850:600;
 const int32 Ring=FMath::CeilToInt(Far/FTownNav::Size),X=FTownNav::Axis(Hub.X),Y=FTownNav::Axis(Hub.Y);const double Side_=FVector::CrossProduct(View,Me-His).Z>=0?1:-1;
 struct FPick {double Score;FVector P;};TArray<FPick> All;
 for(int32 j=FMath::Max(0,Y-Ring);j<=FMath::Min(FTownNav::N-1,Y+Ring);j++)for(int32 i=FMath::Max(0,X-Ring);i<=FMath::Min(FTownNav::N-1,X+Ring);i++){
  if((i+j)&1)continue;const int32 C=j*FTownNav::N+i;
  for(int32 k=Nav.First[C];k<Nav.First[C+1];k++){
   if(!Cost.IsValidIndex(k)||Cost[k]==FTownNav::Far||Cost[k]*FTownNav::Unit>1500)continue;const FVector A=Nav.Point(k);
   const double G=FVector::Dist2D(A,Hub),Now=FVector::Dist2D(A,His);if(Now<210||G>Far||FMath::Abs(A.Z-His.Z)>300)continue;
   const FVector Dir=(A-His).GetSafeNormal2D();const double Front=Dir|View;double V_=-FMath::Abs(G-Want)*.7-FMath::Abs(Front-.05)*170-FVector::Dist2D(A,Me)*.24;
   if(Front>.78)V_-=900;                                                   // in front of their gun
   if(FVector::CrossProduct(View,Dir).Z*Side_>0)V_+=90;                   // stays on the side he is on
   int32 Ways=0;bool Tight=false;for(int32 w=0;w<8;w++)Ways+=Nav.Nodes[k].Next[w]>=0;
   const auto Shut=[&](int32 w){return Nav.Nodes[k].Next[w]<0;};Tight=(Shut(1)&&Shut(6))||(Shut(3)&&Shut(4));
   if(Tight)V_-=430;else if(Ways<5)V_-=60;if(Nav.Nodes[k].Slope)V_-=350;
   if(Fight)for(const auto& F:Foes)if(const auto Z=F.Z.Get())if(F.Mine<1500||F.His<1500){const double Close=FVector::Dist2D(Z->GetActorLocation(),A);if(Close<420)V_-=(420-Close)*1.1;}
   All.Add({V_,A});
  }
 }
 if(All.IsEmpty())return false;All.Sort([](const FPick& A,const FPick& C){return A.Score>C.Score;});
 if(!Fight){Out=All[0].P;return true;}
 double Top=-1e18;TArray<FVector> Seen;for(const auto& F:Foes)if(const auto Z=F.Z.Get())if(Z->Health>0&&F.His<2200&&Seen.Num()<4)Seen.Add(Z->Chest());
 for(int32 n=0;n<FMath::Min(9,All.Num());n++){
  double V_=All[n].Score;const FVector A=All[n].P;FHitResult H;const FCollisionObjectQueryParams Solid(ECC_WorldStatic);
  for(const auto& Foe:Seen){
   if(!GetWorld()->LineTraceSingleByObjectType(H,A+FVector(0,0,155),Foe,Solid)){V_+=130; // sees it standing, and has something in front of the knees
    if(GetWorld()->LineTraceSingleByObjectType(H,A+FVector(0,0,55),FVector(Foe.X,Foe.Y,A.Z+55),Solid)&&H.Distance<130)V_+=110;}
  }
  if(V_>Top){Top=V_;Out=A;}
 }
 return true;
}
// Too far behind: he turns up again round a corner the player is not looking at.
bool APartnerMind::Catch(ARunner* B,ARunner* P,AField* S,bool Blunt){
 if(!Rejoin(B,P,S,Blunt,450,1500))return false;
 Stride=FStride();HasSpot=false;Lonely=0;Catches++;Look=FRotator(0,(P->GetActorLocation()-B->GetActorLocation()).Rotation().Yaw,0);
 UE_LOG(LogTemp,Display,TEXT("PARTNER caught up %d at %s, %.0f from the player"),Catches,*SoleOf(B).ToCompactString(),FVector::Dist(P->GetActorLocation(),B->GetActorLocation()));return true;
}
void APartnerMind::Go(ARunner* B,ARunner* P,AField* S,float D){
 auto& Nav=*S->TownNav;const float Now=GetWorld()->GetTimeSeconds();const FVector Me=SoleOf(B),His=SoleOf(P),Away=(Me-His)*FVector(1,1,0);const double Air=FVector::Dist(Me,His);auto Move=B->GetCharacterMovement();
 Apart=Air>2500?Apart+D:0;WorstApart=FMath::Max(WorstApart,Apart);
 const auto Pace=[&](uint8 Mode){Sprint=Mode==1;if(B->GaitMode!=Mode)B->ApplyGait(Mode);};
 const auto Push=[&](const FVector& Way){if(!Way.IsNearlyZero())B->AddMovementInput(Way,1);};
 const auto Low=[&](bool On){if(On!=B->bIsCrouched){if(On)B->Crouch();else B->UnCrouch();}};
 // ---- the train: in when the player is in, out when they are out
 if(auto T=S->Train.Get();T&&T->There_()){
  const bool In=T->Inside(P->GetActorLocation(),5),Mine=T->Inside(B->GetActorLocation(),5);
  if(In!=Mine){
   Leading=false;Lonely=0;Low(false);if(In&&T->Run>=uint8(ERun::Closing)){T->Seat(B);Stride=FStride();return;}
   if(Air<1600&&T->Run==uint8(ERun::Open)){Pace(Air>500?1:0);const FVector Way=ThroughDoor(T,Me,His);if(!Way.IsZero()){Push(Way);HasSpot=false;if((Linger+=D)>7&&In){Linger=0;T->Seat(B);}return;}}
  }else if(In){
   Pace(2);HasSpot=false;Low(false);Lonely=0;const FTransform Q=T->Car[1]->GetComponentTransform();
   if(Air<125)Push(Q.GetUnitAxis(EAxis::X)*((Away|Q.GetUnitAxis(EAxis::X))>=0?1:-1));else if(Air>420)Push(-Away.GetSafeNormal());return;
  }
 }
 // ---- the player is down: everything else can wait
 const bool Hurt_=P->Life<=0;if(Hurt_&&!Aiding){Aiding=true;HasSpot=false;Stride.Poll=0;}
 if(!Hurt_){if(Aiding){Aiding=false;Revives+=B->Helping;if(B->Helping)B->Use(61,Look);Low(false);Plan=0;}}
 // ---- lost: far away by foot, or by the straight line
 const auto& Cost=Nav.Route(P,His,Now);const int32 Here=Nav.Find(Me);const double Foot=Cost.IsValidIndex(Here)&&Cost[Here]!=FTownNav::Far?Cost[Here]*FTownNav::Unit:1e6;
 if(Air>2300||(Foot>3800&&P->GetCharacterMovement()->IsMovingOnGround()))Lonely+=D;else Lonely=FMath::Max(0.f,Lonely-2*D);
 if(Lonely>3.f&&(Turn<Now)){Turn=Now+.6f;if(Catch(B,P,S,Lonely>6))return;}
 if(Stride.Jam>4.5f){Jams++;UE_LOG(LogTemp,Warning,TEXT("PARTNER jammed at %s"),*Me.ToCompactString());Stride.Jam=0;if(Catch(B,P,S,false))return;}
 if(Stride.Climbing){Steer(B,Stride,Nav,Cost,His,60,D,230);return;}
 if(Hurt_){
  const double Reach_=130;const FVector Way=Steer(B,Stride,Nav,Cost,His,Reach_,D,300);Pace(Air>420?1:0);Push(Way);
  if(Air<205){Low(true);if(!B->Helping){B->Use(60,Look);Bark(B,TEXT("revive"),0);}}else Low(false);return;
 }
 // ---- what is going on
 double Close=1e9;const FFoe* Pest=nullptr;bool Fight=false;for(const auto& F:Foes){if(F.Mine<Close){Close=F.Mine;Pest=&F;}Fight|=(F.Clear&&F.Mine<2200)||(F.His<900&&F.High<230);} // what walks about one storey up or down is no fight yet
 Hush=Fight?0:Hush+D;
 if(FVector::Dist(P->GetActorLocation(),Stood)>350){Stood=P->GetActorLocation();Linger=0;}else Linger+=D;
 // The player hangs about although there is somewhere to be: he goes ahead a little and waits there.
 const auto Tale=ACampaign::Of(this);const FVector Goal=Tale?FVector(Tale->Spot):FVector::ZeroVector;int32 Ahead=-1;double Rest_=0;
 if(Goal.IsZero()||Hush<4){Leading=false;}else{
  if(!RoadTo.Equals(Goal,60)||Road.Num()!=Nav.Nodes.Num()){RoadTo=Goal;Nav.Search(Nav.Find(Goal,6),Road);}
  const int32 At=Nav.Find(His,5);Rest_=Road.IsValidIndex(At)&&Road[At]!=FTownNav::Far?Road[At]*FTownNav::Unit:0;
  if(Rest_<520)Leading=false;else if(Linger>9)Leading=true;if(Leading)Ahead=Along(Nav,Road,At,FMath::Min(90,int32(Rest_/FTownNav::Unit)-25));
 }
 const double Pv=P->GetVelocity().Size2D();
 if((Plan-=D)<=0){
  Plan=.3f;
  // Something is at the families and the player is elsewhere: that is where he is needed. He stands between them and the crew until it is over.
  FVector Mid=FVector::ZeroVector;int32 Kin=0;bool Need=false;if(Tale&&Tale->Families)for(TActorIterator<AFolk> K(GetWorld());K;++K)if(K->Kin()){Mid+=SoleOf(*K);Kin++;}
  if(Kin){Mid/=Kin;const double Off=FVector::Dist(Mid,His);for(const auto& F:Foes)Need|=F.Kin<480&&F.Z.IsValid()&&F.Z->Health>0&&(Off>520||(!F.Clear&&F.Lost>.8f));Need|=Off>520&&Tale->Kin<.55f; // near the player is good enough, unless there is a wall between
   if(Off>2200||FMath::Abs(Mid.Z-His.Z)>300)WardFor=0;else if(Need)WardFor=5;}else WardFor=0;
  if((WardFor-=.3f)>0){
   if(!HasSpot||FVector::Dist2D(Spot,Mid)>420){const double Yaw=(His-Mid).Rotation().Yaw;for(double Q:{25.,-25.,70.,-70.,120.,-120.,180.}){const int32 N=Nav.Find(Mid+FRotator(0,Yaw+Q,0).Vector()*250,4);if(Nav.Nodes.IsValidIndex(N)&&FVector::Dist2D(Nav.Point(N),Mid)<330&&FVector::Dist2D(Nav.Point(N),Mid)>140&&FMath::Abs(Nav.Point(N).Z-Mid.Z)<120){Spot=Nav.Point(N);HasSpot=true;Stride.Goal=-1;break;}}}
  }
  else if(Ahead>=0){const FVector A=Nav.Point(Ahead);if(!HasSpot||FVector::Dist(A,Spot)>220){Spot=A;HasSpot=true;Stride.Goal=-1;}}
  else{
   const double G=FVector::Dist2D(Spot,His);const FVector View=P->GetControlRotation().Vector().GetSafeNormal2D();
   const bool Bad=!HasSpot||G>(Fight?900:620)||G<190||Shy>0||FMath::Abs(Spot.Z-His.Z)>300||((Fight||Pv>60)&&G<900&&((Spot-His).GetSafeNormal2D()|View)>.88)||(Pv>150&&((Spot-His).GetSafeNormal2D()|P->GetVelocity().GetSafeNormal2D())<-.2&&G>380);
   FVector New;if(Bad){if(FindSpot(B,P,S,Fight,New)){Spot=New;HasSpot=true;Stride.Goal=-1;}else HasSpot=false;}
  }
 }
 // ---- one step
 FVector Way=FVector::ZeroVector;const double To=!HasSpot?Air:FMath::Abs(Spot.Z-Me.Z)>130?FVector::Dist(Spot,Me):FVector::Dist2D(Spot,Me); // in a stairwell the place right above him is a flight away
 if(HasSpot&&Air<2000){
  const int32 Node=Nav.Find(Spot,2);if(Node!=Stride.Goal){Stride.Goal=Node;Nav.Search(Node,Stride.Field,420);Stride.Poll=0;}
  if(Stride.Field.IsValidIndex(Here)&&Stride.Field[Here]!=FTownNav::Far)Way=Steer(B,Stride,Nav,Stride.Field,Spot,42,D,230);else Way=Steer(B,Stride,Nav,Cost,His,260,D,230);
 }else Way=Steer(B,Stride,Nav,Cost,His,260,D,230);
 const FVector Pv2=P->GetVelocity()*FVector(1,1,0);
 if(Air<175&&Pv>90&&(Pv2.GetSafeNormal()|Away.GetSafeNormal())>.45){ // they are coming through: out of the way, whichever side has room
  const FVector Along_=Pv2.GetSafeNormal(),Side(-Along_.Y,Along_.X,0);const double Which=(Away|Side)>=0?1:-1;for(double s:{Which,-Which})if(Nav.Sight(Me,Me+Side*s*110)){Way=(Side*s+Along_*.35).GetSafeNormal();break;}
  if(Way.IsNearlyZero())Way=Along_;
 }else if(Pest&&Close<250&&Pest->Clear){ // too close for a gun: back, past it if there is a wall behind
  const FVector Back=(Me-Pest->Z->GetActorLocation()).GetSafeNormal2D(),Side(-Back.Y,Back.X,0);const double Which=((His-Me)|Side)>=0?1:-1;for(const FVector& Q:{Back,(Back+Side*Which).GetSafeNormal(),(Back-Side*Which).GetSafeNormal(),Side*Which,Side*-Which})if(Nav.Sight(Me,Me+Q*140)){Way=Q;break;}
 }
 // Never closer than a metre and a half, and never in the middle of the picture: he takes a step to his own side of it. Somebody who
 // stands still and only looks at him from a few steps away may do so.
 if(Air<900&&FMath::Abs(Me.Z-His.Z)<120){
  const FVector View=P->GetControlRotation().Vector().GetSafeNormal2D(),Dir=Away.GetSafeNormal();const double Front=Dir|View;const bool Near_=Air<(ShyFor>0?195:155),Mid_=!Leading&&Front>(ShyFor>0?.87:.93)&&(Fight||Pv>60||Air<260);
  // On a landing or in a doorway there is no side to step to: after a second he goes where he was going, past the player if need be.
  if(Bold>0){Bold-=D;Shy=ShyFor=0;}else if(Near_||Mid_)Shy+=D;else Shy=ShyFor=0;if(ShyFor>1.1f){Bold=1.8f;Shy=ShyFor=0;}
  if(Shy>.12f){
   ShyFor+=D;const FVector Side(-View.Y,View.X,0);const double Which=(Dir|Side)>=0?1:-1;const FVector Off=Near_&&!Mid_?Dir:FVector::ZeroVector;
   for(const FVector& Q:{(Side*Which+Off).GetSafeNormal(),(Side*Which-View*.6).GetSafeNormal(),(Side*-Which+Off).GetSafeNormal(),Dir})if(Nav.Sight(Me,Me+Q*100)){Way=Q;break;}
  }
 }else Shy=ShyFor=0;
 const bool Rush=(WardFor>0&&To>500)||Foot>1100||(Pv>520&&Air>430)||(!Fight&&To>900),Aimed=Mark.IsValid()&&Steady>0&&Foot<1500;
 Pace(Rush&&!Aimed?1:!Fight&&To<260&&Pv<60?2:0);Push(Way);
 Low(Way.IsNearlyZero()&&B->ReloadTime>.4f&&Close<1600&&Close>420);
}
// What he has to say, at the moment it is worth saying. The campaign makes sure that nobody talks over anybody.
void APartnerMind::Talk(ARunner* B,ARunner* P,AField* S,float D){
 if((Ease-=D)>0)return;Ease=.3f;DrumNext-=.3f;
 for(const auto& F:Foes)if(F.Behind&&F.His<470&&F.Clear&&F.Z.IsValid()&&P->Life>0){if(Bark(B,TEXT("close"),16))Mark=F.Z;break;}
 if(P->Life>0&&P->Life<34)Bark(B,TEXT("low"),50);
 if(const auto Tale=ACampaign::Of(this))if(Calm>1&&(Tale->PieceNear(SoleOf(P))||Tale->PieceNear(SoleOf(B))))Bark(B,TEXT("part"),240);
 // Red barrels: he points them out once, and shoots one himself when it takes a crowd with it and nobody else.
 TArray<FVector> Drums;float Wide=0;Barrels(GetWorld(),Drums,Wide);
 for(const FVector& Q:Drums){
  const double Mine=FVector::Dist(Q,B->GetActorLocation()),His=FVector::Dist(Q,P->GetActorLocation());if(His>2400||Mine>2400)continue;
  int32 Near=0;for(const auto& F:Foes)if(const auto Z=F.Z.Get())Near+=Z->Health>0&&FVector::Dist(Z->GetActorLocation(),Q)<Wide*.75f;
  if(Near>=1&&His>Wide)Bark(B,TEXT("barrel"),120);
  if(Near>=3&&DrumNext<=0&&Mine>Wide+120&&His>Wide+120&&DrumFor<=0&&Share()<.32f){bool Friend;if(OpenLine(B,B->Eye->GetComponentLocation(),Q,Friend,60)){Drum=Q;DrumFor=2.2f;DrumNext=20;Steady=0;React=.3f;Burst=0;break;}}
 }
}
// A quiet moment. What he does is only a number here; how it looks is in Leisure.
void APartnerMind::Leisured(ARunner* B,ARunner* P,AField* S,float D){
 const bool Idle=Calm>4&&B->GetVelocity().Size2D()<15&&B->ReloadTime<=0&&!Leading&&!Aiding&&B->GetCharacterMovement()->IsMovingOnGround();
 if(!Idle){B->Rest=0;EaseFor=FMath::FRandRange(3.f,6.f);return;}
 if((EaseFor-=D)>0)return;
 const auto Tale=ACampaign::Of(this);const bool Long=Linger>12&&Calm>16&&(!Tale||Tale->Now().Kind==Story::KRest);
 if(B->Rest>1){B->Rest=1;EaseFor=FMath::FRandRange(5.f,11.f);return;}
 const float Roll=FMath::FRand();
 if(B->Rest==0){B->Rest=1;EaseFor=FMath::FRandRange(3.f,7.f);}
 else if(Long&&Roll<.45f){B->Rest=4;EaseFor=FMath::FRandRange(14.f,28.f);}
 else if(Roll<.72f){B->Rest=2;EaseFor=3.2f;}
 else if(S->District!=4&&!B->Indoors()){B->Rest=3;EaseFor=1.7f;}
 else EaseFor=4;
}
