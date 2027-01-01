// -PartnerTest: a scripted player walks every corner of the town and fights on the way, and the partner has to keep up.
// Headless with -NullRHI, faster than life with -benchmark -fps=30. -PartnerFolk brings the families along,
// With -Campaign -Chapter=1..5 the player goes where the story sends them, up to the end of that chapter.
// -PartnerTime=<seconds> ends it, -PartnerLook takes a picture from the player's eyes now and then, -PartnerScenes lets the scenes play instead of skipping them. Included by Folk.cpp.
struct FPartnerTest {
 TWeakObjectPtr<UWorld> Home;
 ARunner *P=nullptr,*B=nullptr;TArray<FVector> Stops;int32 At=0;float Time=0,Said=0,Pause=4,Shoot=0,Down=-1,DownFor=0,Longest=0,FolkFar=0,FolkWorst=0,Pic=6,Stuck=0;int32 Fell=0,Up=0,Skipped=0,Pics=0;bool Done=false,Folk=false;FStride Stride;TArray<uint16> Field;double Near=0;int32 OnRoof=-1,Looks=0,InView=0,First=-1,Hangs=0,Beats=0,Led=0,Asked=0,Lost=0,LastTurn=-1;float Press=0,Ahead=0,Walled=0,Crowded=0,Worst=0,Wall=0,Hung=0,Act=0,Roam=0;FVector HungAt=FVector::ZeroVector,Told=FVector::ZeroVector;
 static FPartnerTest& Get(){static FPartnerTest T;return T;}
 void Begin(AField* S){
  const bool Free=!ACampaign::Of(S);if(Free)P->Owned|=8|32;P->Shells=64;P->Carbine=300; // the story hands out its guns by itself
  for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(R->Bot)B=*R;
  if(!B){FActorSpawnParameters How;How.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;B=S->GetWorld()->SpawnActor<ARunner>(P->GetActorLocation()+FVector(-90,120,4),P->GetActorRotation(),How);B->Bot=true;B->Who=Story::Tompkins;B->Figure=1;B->DisplayName=TEXT("Tompkins");if(!P->Who)P->Who=Story::Fields;S->GetWorld()->SpawnActor<APartnerMind>(How)->Possess(B);B->Stand(100,2);}
  if(Free)B->Owned|=8|32;B->Shells=48;B->Carbine=210;auto& Nav=*S->TownNav;TArray<FVector> Left;for(const auto& C:S->Checks)Left.Add(C);
  FString Marks_;if(FParse::Value(FCommandLine::Get(),TEXT("PartnerMarks="),Marks_,false)){Left.Reset();TArray<FString> N;Marks_.ParseIntoArray(N,TEXT("+"));for(auto& M:N)if(const auto Q=S->Marks.Find(FName(*M)))Left.Add(Q->P);else UE_LOG(LogTemp,Error,TEXT("PARTNERTEST no mark %s"),*M);Stops=Left;Left.Reset();}
  if(Left.IsEmpty()&&Stops.IsEmpty()){FRandomStream R(7);for(int32 i=0;i<12&&Nav.Nodes.Num();i++)Left.Add(Nav.Point(R.RandHelper(Nav.Nodes.Num())));}
  // From one to the nearest next, by foot.
  FVector Here=SoleOf(P);int32 Most=22;FParse::Value(FCommandLine::Get(),TEXT("PartnerStops="),Most);
  while(Left.Num()&&Stops.Num()<Most){TArray<uint16> Cost;Nav.Search(Nav.Find(Here,5),Cost);int32 Best=-1,Least=MAX_int32;for(int32 i=0;i<Left.Num();i++){const int32 N=Nav.Find(Left[i],4);const int32 K=N>=0&&Cost[N]!=FTownNav::Far?(S->District==Story::HotelMap?int32(FMath::Max(0.,Left[i].Z+900)*3)+Cost[N]/8:Cost[N]):MAX_int32-1;if(K<Least){Least=K;Best=i;}}if(Best<0||Least>=MAX_int32-1)break;Here=Left[Best];Stops.Add(Here);Left.RemoveAt(Best);}
  Folk=FParse::Param(FCommandLine::Get(),TEXT("PartnerFolk"));if(Folk)AFolk::Gather(S,SoleOf(P)-P->GetActorForwardVector()*150,P->GetActorRotation().Yaw);
  UE_LOG(LogTemp,Display,TEXT("PARTNERTEST map %d, %d stops, %d nodes, partner %s"),S->District,Stops.Num(),Nav.Nodes.Num(),*B->DisplayName);
 }
 // The next place to go to: what the story asks for, and while it only asks to fight, somewhere near.
 bool Lead(AField* S,ACampaign* T,float D){
  auto& Nav=*S->TownNav;const FVector Me=SoleOf(P);const uint8 Kind=T->Now().Kind;if(T->Turn!=LastTurn){LastTurn=T->Turn;Beats++;Act=0;Roam=0;}Act+=D;
  if(First<0)First=T->Chapter;if(T->Chapter!=First||Kind==Story::KEnd)return false;
  if(Kind==Story::KRest&&Act>9&&Act-D<=9)P->Use(212,P->GetControlRotation());if(T->Wants(P)&&FMath::Fmod(Act,1.f)<D)P->Use(211,P->GetControlRotation());
  if(const auto R=S->Train.Get();R&&Kind==Story::KRide&&R->There_()){const bool In=R->Inside(P->GetActorLocation(),5);if(In){Stops.Reset();At=0;return true;}if(R->Run==uint8(ERun::Open)&&FVector::Dist(P->GetActorLocation(),FVector(T->Spot))<500&&FMath::Fmod(Act,3.f)<D)R->Seat(P);}
  const FVector Goal=T->Spot;
  if(!Goal.IsZero()){if(!Goal.Equals(Told,60)||Stops.IsEmpty()){Told=Goal;Stops={Goal};At=0;Stride.Goal=-1;Pause=0;}else if(At>=Stops.Num()&&FVector::Dist(Me,Goal)>200){At=0;Stride.Goal=-1;}}
  else{Told=Goal;if((Roam-=D)<=0||At>=Stops.Num()){Roam=FMath::FRandRange(14.f,24.f);for(int32 i=0;i<6000;i++){const FVector A=Nav.Point(FMath::RandHelper(Nav.Nodes.Num()));if(FMath::Abs(A.Z-Me.Z)<150&&FVector::Dist(A,Me)<1700&&FVector::Dist(A,Me)>400){Stops={A};At=0;Stride.Goal=-1;break;}}}}
  // The families are in trouble and nothing is in sight: who minds them goes and looks.
  if(Goal.IsZero()&&T->Families&&T->Kin<.75f){FVector Near_=FVector::ZeroVector;double Least=1e9;for(TActorIterator<AFolk> K(S->GetWorld());K;++K)if(K->Kin()&&FVector::Dist(K->Soles(),Me)<Least){Least=FVector::Dist(K->Soles(),Me);Near_=K->Soles();}if(Least>260&&Least<2600&&(Stops.IsEmpty()||At>=Stops.Num()||FVector::Dist(Stops[At],Near_)>260)){Stops={Near_};At=0;Stride.Goal=-1;Pause=0;Roam=8;}}
  // Now and then the player dawdles although there is somewhere to be: he has to show the way.
  if(!Goal.IsZero()&&(Kind==Story::KReach||Kind==Story::KUse)&&Act<24&&FVector::Dist(Me,Goal)>1500&&S->HordeRemaining<=0){if(Ahead==0){Ahead=.01f;Asked++;}Pause=.5f;const auto M=Cast<APartnerMind>(B->GetController());
   // Ahead along the way, not through the air: on a stair he stands right above the player and is yet a whole flight further.
   const auto Left=[&](ARunner* R){const int32 N=Nav.Find(SoleOf(R),5);return M&&M->Road.IsValidIndex(N)&&M->Road[N]!=FTownNav::Far?M->Road[N]*double(FTownNav::Unit):-1.;};const double Mine=Left(P),His=Left(B);
   if(M&&M->Leading&&His>=0&&His+250<Mine&&Ahead<1){Ahead=1;Led++;UE_LOG(LogTemp,Display,TEXT("PARTNERTEST he leads after %.0fs, %.0f ahead"),Act,FVector::Dist(B->GetActorLocation(),P->GetActorLocation()));}
   if(Act>20&&Act-D<=20&&Ahead<1&&M){UE_LOG(LogTemp,Display,TEXT("PARTNERTEST not led so far: leading %d, lingers %.1f, hush %.1f, calm %.1f, way %.0f, his %.0f, he is %.0f from the goal, the player %.0f, %.0f apart at %s"),M->Leading,M->Linger,M->Hush,M->Calm,Mine,His,FVector::Dist(B->GetActorLocation(),Goal),FVector::Dist(P->GetActorLocation(),Goal),FVector::Dist(B->GetActorLocation(),P->GetActorLocation()),*Me.ToCompactString());}}else Ahead=0;
  // Once the player is suddenly far away: he has to turn up again.
  if(!Lost&&Beats>3&&Kind==Story::KRest&&Act>2)for(int32 i=0;i<6000;i++){const int32 N=FMath::RandHelper(Nav.Nodes.Num());const FVector A=Nav.Point(N);if(FVector::Dist(A,Me)>(S->District==Story::HotelMap?2600:4500)&&FMath::Abs(A.Z-Me.Z)<900&&Nav.Route(P,Me,W_())[N]!=FTownNav::Far){Lost=1;PutAt(P,A);Stops.Reset();At=0;Stride.Goal=-1;UE_LOG(LogTemp,Display,TEXT("PARTNERTEST the player is suddenly at %s"),*A.ToCompactString());break;}}
  return true;
 }
 float W_() const{return P->GetWorld()->GetTimeSeconds();}
 void Step(UWorld* W,float D){
  if(Done)return;auto S=W->GetGameState<AField>();const auto PC=W->GetFirstPlayerController();if(!S||!PC||S->District<0||!S->TownNav.IsValid()||S->TownNav->First.IsEmpty()||W->GetTimeSeconds()<3)return;P=Cast<ARunner>(PC->GetPawn());if(!P)return;
  if(Time>0&&Home.Get()!=W){Done=true;UE_LOG(LogTemp,Display,TEXT("PARTNERTEST DONE the world is another one now"));PC->ConsoleCommand(TEXT("quit"));return;} // the story starts over: nobody of before is left
  const auto Tale=ACampaign::Of(S);if(Tale&&Time>0&&B&&Tale->Now().Kind==Story::KEnd)if(const auto M=Cast<APartnerMind>(B->GetController())){Finish(S,M,TEXT("the story is over"));return;}
  if(Tale&&Tale->Paused()){Act+=D;static const bool Watch=FParse::Param(FCommandLine::Get(),TEXT("PartnerScenes"));if(Tale->Scene&&Act>1&&!Watch){Act=0;P->Use(210,FRotator::ZeroRotator);}return;}
  {static double Last=0;const double Real=FPlatformTime::Seconds();if(Last>0&&Real-Last>1.5)UE_LOG(LogTemp,Warning,TEXT("PARTNERTEST one frame took %.1fs, D %.3f"),Real-Last,D);Last=Real;}
  if(Time==0){Home=W;Begin(S);}Time+=D;static float Most=0;if(Most==0){Most=420;FParse::Value(FCommandLine::Get(),TEXT("PartnerTime="),Most);}auto Mind=B?Cast<APartnerMind>(B->GetController()):nullptr;if(!Mind)return;
  auto& Nav=*S->TownNav;const FVector Me=SoleOf(P);if(!Tale&&S->Phase==0&&S->Clock>5)S->Clock=5;if(Tale&&Time>3&&!Lead(S,Tale,D)){Finish(S,Mind,TEXT("the chapter is over"));return;}if(S->Phase>=3){Finish(S,Mind,TEXT("the match ended"));return;}
  // ---- the player: walks, looks, shoots like somebody who is neither blind nor a machine
  if(DownFor<=0)P->Life=FMath::Max(P->Life,70);P->Shells=64;P->Carbine=300;
  AHollow* Foe=nullptr;double Gap=2300,Near_=1e9;for(TActorIterator<AHollow> Z(W);Z;++Z)if(Z->Health>0&&Z->Active()){const double Off=FVector::Dist(Z->GetActorLocation(),P->GetActorLocation());double G=Off;if(Tale&&Tale->Families&&G>300)for(TActorIterator<AFolk> K(W);K;++K)if(K->Kin()&&FVector::Dist(K->GetActorLocation(),Z->GetActorLocation())<320)G=FMath::Min(G,310.);bool Friend;if(Off<2300&&G<Near_&&OpenLine(P,P->Eye->GetComponentLocation(),Z->Chest(),Friend)){Near_=G;Gap=Off;Foe=*Z;}} // whoever minds the families shoots first at what is upon them
  if(P->Life>0){
   FVector Way=FVector::ZeroVector;
   if(Pause>0)Pause-=D;else if(Stops.IsValidIndex(At)){
    if(Stride.Goal!=At){Stride=FStride();Stride.Goal=At;Nav.Search(Nav.Find(Stops[At],4),Field);Stuck=0;}
    if(!(Foe&&Gap<700))Way=Steer(P,Stride,Nav,Field,Stops[At],110,D,240);else Stride.Jam=0;if(!Foe)Stuck+=D;
    if((Way.IsNearlyZero()&&!Stride.Climbing&&!(Foe&&Gap<700))||Stuck>70){if(Stuck>70){Skipped++;const int32 N=Nav.Find(Me);UE_LOG(LogTemp,Warning,TEXT("PARTNERTEST the player gave up on %s from %s, node %d, still %.0f away, way %s, falling %d"),*Stops[At].ToCompactString(),*Me.ToCompactString(),N,Field.IsValidIndex(N)?double(Field[N])*FTownNav::Unit:-1.,*Way.ToCompactString(),P->GetCharacterMovement()->IsFalling());}At++;Pause=FMath::FRandRange(2.f,7.f);}
   }
   P->ApplyGait(!Foe&&At%3==1?1:0);if(!Way.IsNearlyZero())P->AddMovementInput(Way,1);
   FVector To=Foe?Foe->Chest():Way.IsNearlyZero()?P->Eye->GetComponentLocation()+P->GetControlRotation().Vector()*300:P->Eye->GetComponentLocation()+Way*400;const FRotator Aim=(To-P->Eye->GetComponentLocation()).Rotation();
   PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(),Aim,D,5));
   const int32 Best=P->Owned&32?5:P->Owned&8?3:2;if(P->Tool!=Best&&P->ReloadTime<=0)P->Use(30+Best,Aim);
   if(Foe&&(Shoot-=D)<=0){const FRotator Off=(Aim-PC->GetControlRotation()).GetNormalized();if(FMath::Abs(Off.Yaw)<3){P->Use(1,PC->GetControlRotation()+FRotator(FMath::FRandRange(-1.f,1.f),FMath::FRandRange(-1.2f,1.2f),0));Shoot=++Looks%4?.13f:FMath::FRandRange(.4f,.9f);}}
   if(P->Clip<8&&P->ReloadTime<=0)P->Use(10,Aim);
   // Down once every minute and a half, in the middle of a fight.
   if(Down<0)Down=35;if((Down-=D)<=0&&Foe&&FVector::Dist(B->GetActorLocation(),P->GetActorLocation())<2500&&B->Life>0){Down=90;P->Immunity=0;P->Perks&=~SecondWind;P->Hurt(9999,P->GetActorLocation());if(P->Life<=0){Fell++;DownFor=.01f;}}
  }else DownFor+=D;
  if(DownFor>0&&P->Life>0){Up++;Longest=FMath::Max(Longest,DownFor);UE_LOG(LogTemp,Display,TEXT("PARTNERTEST back up after %.1fs"),DownFor);DownFor=0;}
  // ---- what is measured
  // In the middle of the player's picture and near enough to fill it, or closer than a metre and a half.
  if(P->Life>0&&B->Life>0&&!Mind->Leading&&!Mind->Aiding&&!(S->Train&&S->Train->Inside(P->GetActorLocation(),5))&&FMath::Abs(B->GetActorLocation().Z-P->GetActorLocation().Z)<130){const FVector Off=(B->GetActorLocation()-P->GetActorLocation())*FVector(1,1,0);const double G=Off.Size();Crowded+=G<150?D:0;
   if(G<150?(Press+=D)>1.5f&&Press-D<=1.5f:(Press=0)>1)UE_LOG(LogTemp,Display,TEXT("PARTNERTEST too close for 1.5s at %s: %.0f apart, his place %.0f from the player, %.0f to go, shy %.1f ward %.1f jam %.1f, player goes %.0f"),*SoleOf(B).ToCompactString(),G,Mind->HasSpot?FVector::Dist2D(Mind->Spot,Me):-1.,FVector::Dist2D(Mind->Spot,SoleOf(B)),Mind->Shy,Mind->WardFor,Mind->Stride.Jam,P->GetVelocity().Size2D());const bool In=G<500&&(Off.GetSafeNormal()|PC->GetControlRotation().Vector().GetSafeNormal2D())>.94;Walled+=In?D:0;Wall=In?Wall+D:0;Worst=FMath::Max(Worst,Wall);}
  if(P->Life>0&&FVector::Dist(B->GetActorLocation(),P->GetActorLocation())<900){const FVector Off=B->GetActorLocation()-P->Eye->GetComponentLocation();InView+=(Off.GetSafeNormal()|PC->GetControlRotation().Vector())>.985&&Foe;Near+=D;}
  if(P->Life>0&&B->Life>0&&!Mind->Leading&&Mind->WardFor<=0&&FVector::Dist(B->GetActorLocation(),P->GetActorLocation())>800&&FVector::Dist(B->GetActorLocation(),HungAt)<40){Hung+=D;if(Hung>5){Hangs++;Hung=0;UE_LOG(LogTemp,Warning,TEXT("PARTNERTEST he stands still at %s, player at %s"),*SoleOf(B).ToCompactString(),*Me.ToCompactString());}}else{Hung=0;HungAt=B->GetActorLocation();}
  if(Tale&&Tale->Now().Kind==Story::KStand&&Act>25&&OnRoof<0)if(const auto M=S->Marks.Find(TEXT("roof_shelter"))){OnRoof=0;for(TActorIterator<AFolk> F(W);F;++F)OnRoof+=F->Kin()&&FVector::Dist(F->GetActorLocation(),M->P)<600;UE_LOG(LogTemp,Display,TEXT("PARTNERTEST %d of 4 in the machine house"),OnRoof);}
  if(Tale)Folk=Tale->Families;if(Folk){double Far=0;for(TActorIterator<AFolk> F(W);F;++F)Far=FMath::Max(Far,FVector::Dist(F->GetActorLocation(),P->GetActorLocation()));FolkFar=Far>2500?FolkFar+D:0;FolkWorst=FMath::Max(FolkWorst,FolkFar);}
  if((Said-=D)<=0){Said=15;UE_LOG(LogTemp,Display,TEXT("PARTNERTEST %3.0fs stop %d/%d wave %d beat %d | apart %.0f worst %.1fs | kills %d of %d, share %.0f%% | shots %.0f | life %d jams %d catches %d mercies %d | rest %d foes %.0f"),Time,At,Stops.Num(),S->Wave,Tale?Tale->Beat:-1,FVector::Dist(B->GetActorLocation(),P->GetActorLocation()),Mind->WorstApart,B->Eliminations,B->Eliminations+P->Eliminations,100.f*B->Eliminations/FMath::Max(1,B->Eliminations+P->Eliminations),Mind->Shots,B->Life,Mind->Jams,Mind->Catches,Mind->Mercies,B->Rest,Gap);}
  static const bool Snap=FParse::Param(FCommandLine::Get(),TEXT("PartnerLook"));if(Snap)Picture(W,PC,D);
  if(Time>Most||(!Tale&&At>=Stops.Num()&&Pause<=0&&(Fell||Time>150)))Finish(S,Mind,Time>Most?TEXT("its time was up"):TEXT("walked it all"));
 }
 // Every second picture is from the eyes of the player, the others go round the partner and the families from close by.
 void Picture(UWorld* W,APlayerController* PC,float D){
  static TWeakObjectPtr<ACameraActor> Cam;static float Hold=0;
  if(Hold>0){if((Hold-=D)<=0){PC->SetViewTarget(P);}return;}
  Pic-=D;const bool Mine=Pics%2==0;if(Mine){if(Pic<.7f&&P->Life>0)PC->SetControlRotation((B->GetActorLocation()+FVector(0,0,20)-P->Eye->GetComponentLocation()).Rotation());}
  if(Pic>0)return;Pic=5;TArray<ACharacter*> All={B};for(TActorIterator<AFolk> F(W);F;++F)All.Add(*F);
  if(!Mine){
   const auto C=All[(Pics/2)%All.Num()];if(!Cam.IsValid())Cam=W->SpawnActor<ACameraActor>();const float Tall=C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();const FVector Mid=C->GetActorLocation()+FVector(0,0,Tall*.35);FHitResult H;double Far=0;FVector From=Mid;FCollisionQueryParams Past(NAME_None,false,P);for(auto Q:All)Past.AddIgnoredActor(Q);if(const auto Shell=B)Past.AddIgnoredActor(Shell);
   for(float Yaw:{-28.f,34.f,75.f,-80.f,150.f}){const FVector Q=Mid+FRotator(0,C->GetActorRotation().Yaw+Yaw,0).Vector()*(Tall*3.1)+FVector(0,0,Tall*.35);const double Free=W->LineTraceSingleByChannel(H,Mid,Q,ECC_Camera,Past)?H.Distance-15:Tall*3.1;if(Free>Far+8){Far=Free;From=Mid+(Q-Mid).GetSafeNormal()*Free;}}
   Cam->SetActorLocationAndRotation(From,(Mid-From).Rotation());Cam->GetCameraComponent()->SetFieldOfView(52);Cam->GetCameraComponent()->bConstrainAspectRatio=false;PC->SetViewTarget(Cam.Get());Hold=.5f;
   FTimerHandle T;W->GetTimerManager().SetTimer(T,FTimerDelegate::CreateWeakLambda(PC,[PC]{PC->ConsoleCommand(TEXT("shot"));}),.3f,false);
   if(const auto F=Cast<AFolk>(C)){UE_LOG(LogTemp,Display,TEXT("PARTNERTEST picture %d: %s, doing %d, fear %d"),Pics,Story::NameOf(F->Who),F->Doing,F->Fear);}else{UE_LOG(LogTemp,Display,TEXT("PARTNERTEST picture %d: partner, tool %d, rest %d, life %d"),Pics,B->Tool,B->Rest,B->Life);}
  }else{PC->ConsoleCommand(TEXT("shot showui"));UE_LOG(LogTemp,Display,TEXT("PARTNERTEST picture %d: from the eyes, he is %.0f away"),Pics,FVector::Dist(B->GetActorLocation(),P->GetActorLocation()));
   TInlineComponentArray<USkeletalMeshComponent*> Hands(P);for(auto S:Hands)if(S->ComponentHasTag(TEXT("Sleeves")))UE_LOG(LogTemp,Display,TEXT("PARTNERTEST hands: shown %d registered %d drawn %d seen %d waits %d, %.0f from the eye, on %s"),S->GetVisibleFlag(),S->IsRegistered(),S->GetSceneProxy()!=nullptr,S->WasRecentlyRendered(.3f),S->IsPSOPrecaching(),FVector::Dist(S->Bounds.Origin,P->Eye->GetComponentLocation()),*GetNameSafe(S->GetAttachParent()));}
  Pics++;
 }
 void Finish(AField* S,APartnerMind* Mind,const TCHAR* Why){
  Done=true;const int32 All=B->Eliminations+P->Eliminations;const float Part=100.f*B->Eliminations/FMath::Max(1,All);int32 Bad=0;
  const auto Say=[&](bool Good,const FString& T){Bad+=!Good;UE_LOG(LogTemp,Display,TEXT("PARTNERTEST %s %s"),Good?TEXT("PASS"):TEXT("FAIL"),*T);};
  UE_LOG(LogTemp,Display,TEXT("PARTNERTEST end after %.0fs: %s"),Time,Why);
  const auto Tale=ACampaign::Of(S);if(Tale)Say(Tale->Chapter!=First||Tale->Now().Kind==Story::KEnd,FString::Printf(TEXT("chapter %d: %d beats, ends at beat %d, %d ways given up"),First+1,Beats,Tale->Beat,Skipped));
  else Say(At>=Stops.Num()-1&&!Skipped,FString::Printf(TEXT("route: %d of %d stops, %d given up"),At,Stops.Num(),Skipped));
  Say(Mind->WorstApart<=10,FString::Printf(TEXT("apart: never longer than %.1fs beyond 25 m, caught up %d times"),Mind->WorstApart,Mind->Catches));Say(Mind->Jams==0&&Hangs==0,FString::Printf(TEXT("stuck %d times, stood still far away %d times"),Mind->Jams,Hangs));
  Say(Walled<.05f*Time&&Worst<4&&Crowded<(Tale&&Tale->Chapter==Story::ChHotel?.1f:.05f)*Time,FString::Printf(TEXT("stood in the picture %.1f%% of the time, longest %.1fs, closer than 1.5 m %.1f%%"),100*Walled/Time,Worst,100*Crowded/Time));
  if(Ahead>0&&Ahead<1)Asked--; // the clock ran out while he was still setting off
  if(Asked)Say(Led==Asked,FString::Printf(TEXT("led the way %d of %d times"),Led,Asked));if(Lost)Say(Mind->Catches>0,TEXT("came back to a player who was suddenly far away"));
  Say(All<12||(Part>=20&&Part<=40),FString::Printf(TEXT("his share %.0f%% of %d kills"),Part,All));Say(Up==Fell,FString::Printf(TEXT("revived the player %d of %d times, longest %.1fs, helped up himself %d times"),Up,Fell,Longest,Mind->Mercies));
  if(Folk){int32 N=0;for(TActorIterator<AFolk> F(S->GetWorld());F;++F)N+=F->Kin()&&FVector::Dist(F->GetActorLocation(),P->GetActorLocation())<1400;if(OnRoof>=0)N=OnRoof;Say(N==4&&FolkWorst<=12,FString::Printf(TEXT("families: %d of 4 with the crew at the end, beyond 25 m for %.1fs at most"),N,FolkWorst));}
  UE_LOG(LogTemp,Display,TEXT("PARTNERTEST DONE %d wrong"),Bad);if(auto PC=S->GetWorld()->GetFirstPlayerController())PC->ConsoleCommand(TEXT("quit"));
 }
};
static const bool PartnerTestOn=[]{
 FCoreDelegates::OnPostEngineInit.AddLambda([]{if(FParse::Param(FCommandLine::Get(),TEXT("PartnerTest")))FWorldDelegates::OnWorldTickStart.AddLambda([](UWorld* W,ELevelTick,float D){if(W&&W->IsGameWorld()&&W->GetNetMode()!=NM_Client)FPartnerTest::Get().Step(W,D);});});return true;
}();
