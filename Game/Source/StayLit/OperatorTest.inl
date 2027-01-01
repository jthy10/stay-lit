// Tests of the Operator. Included inside FBossKit, all static.
// -OpWalk: he walks, runs, goes sideways, backwards, on bent knees, turns, looks out and loads, one after another on open floor, with a camera beside
// him and a picture every tenth of a second in -OpShots. Stage him with -LitRun="10:pose 9 900". Use it with -UseFixedTimeStep -FPS=30.
// The longest level piece of open floor near by, with room for a camera beside it and no roof.
static double OpPlace(AHollow* Z,AField* S,FVector& Home,float& Yaw){
 auto Nav=S->TownNav.Get();double Best=-1;for(int32 i=0;i<4000;i++){const FVector P=Nav->Point(FMath::RandHelper(Nav->Nodes.Num()));if(FVector::Dist2D(P,Z->GetActorLocation())>6000||!Room(Z,P))continue;FHitResult H;
   for(int32 a=0;a<8;a++){const FVector X=FRotator(0,a*45,0).Vector(),Y(-X.Y,X.X,0);double Far=0;while(Far<1900&&Nav->Sight(P,P+X*(Far+150)))Far+=150;if(Far<=Best||!Nav->Sight(P+Y*150,P+Y*150+X*Far*.9)||!Nav->Sight(P-Y*200,P-Y*200+X*Far*.9))continue;
    if(Ray(Z->GetWorld(),P+FVector(0,0,90),P+Y*460+FVector(0,0,110),H)||Ray(Z->GetWorld(),P+X*Far*.5+FVector(0,0,90),P+X*Far*.5+Y*460+FVector(0,0,110),H)||Ray(Z->GetWorld(),P+X*Far*.9+FVector(0,0,90),P+X*Far*.9+Y*460+FVector(0,0,110),H)||Ray(Z->GetWorld(),P+FVector(0,0,100),P+FVector(0,0,1500),H))continue;Best=Far;Home=P;Yaw=a*45;}}
 return Best;
}
struct FWalkLeg {const TCHAR* Name;float For,Way,Speed,Look,Small,Peek,Load,View;int32 Gun;}; // Way and Look: degrees from the line they all go along. View: where the camera stands
static bool OpWalk(AHollow* Z,float D,AField* S){
 static const bool On=FParse::Param(FCommandLine::Get(),TEXT("OpWalk"));if(!On)return false;
 static const FWalkLeg Legs[]={{TEXT("stands"),1,0,0,0,0,0,0,90,5},{TEXT("walks"),2.2f,0,260,0,0,0,0,90,5},{TEXT("runs"),1.6f,0,470,0,0,0,0,90,5},{TEXT("sprints"),1.2f,0,690,0,0,0,0,90,5},{TEXT("stops"),.9f,0,0,0,0,0,0,90,5},{TEXT("turns on the spot"),1.3f,180,0,180,0,0,0,90,5},
  {TEXT("runs back"),2.4f,180,470,180,0,0,0,90,5},{TEXT("right, aiming"),1.6f,270,280,180,0,0,0,180,5},{TEXT("left, aiming"),1.6f,90,420,180,0,0,0,180,5},{TEXT("backwards, aiming"),1.5f,0,330,180,0,0,0,90,5},{TEXT("bent, walks"),1.8f,180,210,180,1,0,0,90,5},{TEXT("bent, stands"),.7f,180,0,180,1,0,0,135,5},{TEXT("looks out right"),.9f,180,0,180,0,1,0,180,5},{TEXT("looks out left"),.9f,180,0,180,0,-1,0,180,5},{TEXT("loads"),2.6f,180,0,180,1,0,1,135,5},{TEXT("handgun, walks"),1.4f,180,260,180,0,0,0,90,2}};
 // -OpFilm: a short film instead, every frame, from the side and then from the front.
 static const FWalkLeg Film[]={{TEXT("walks"),2.6f,0,260,0,0,0,0,90,5},{TEXT("runs"),2,0,470,0,0,0,0,90,5},{TEXT("stops"),.8f,0,0,0,0,0,0,90,5},{TEXT("turns on the spot"),1.2f,180,0,180,0,0,0,90,5},{TEXT("runs back"),2.6f,180,470,180,0,0,0,90,5},{TEXT("walks, from the front"),2.4f,0,260,0,0,0,0,12,5},{TEXT("runs, from the front"),1.8f,0,470,0,0,0,0,12,5}};
 static const bool Filming=FParse::Param(FCommandLine::Get(),TEXT("OpFilm"));const TArrayView<const FWalkLeg> Plan=Filming?TArrayView<const FWalkLeg>(Film,UE_ARRAY_COUNT(Film)):TArrayView<const FWalkLeg>(Legs,UE_ARRAY_COUNT(Legs));
 static float At=0,Shot=0,Sum=0;static int32 Leg=-1,Taken=0;static FVector Home=FVector::ZeroVector,Look=FVector::ZeroVector;static float Yaw=0;static TWeakObjectPtr<AActor> Cam;auto& B=BodyOf(Z);auto PC=Z->GetWorld()->GetFirstPlayerController();if(!PC||!PC->GetPawn())return false;
 {TArray<AHollow*> Out;for(TActorIterator<AHollow> O(Z->GetWorld());O;++O)if(*O!=Z)Out.Add(*O);for(auto O:Out)O->Destroy();S->Owed.Reset();S->Seed=FMath::Max(S->Seed,999);}
 Z->Health=Z->Full;Z->Mood=Hunting;Z->Shock=0;Z->Idle=Z->Laps=0;At+=D;
 if(Leg<0){ // the widest level place there is near by
  if(At<1)return true;const double Best=OpPlace(Z,S,Home,Yaw);
  UE_LOG(LogTemp,Display,TEXT("OPWALK at %s for %.0f"),*Home.ToCompactString(),Best);Z->SetActorLocation(Home+FVector(0,0,93),false,nullptr,ETeleportType::TeleportPhysics);Z->Settle();Z->SetActorRotation(FRotator(0,Yaw,0));Look=Z->GetActorLocation();
  if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;auto C=Z->GetWorld()->SpawnActor<ACameraActor>();Cam=C;PC->SetViewTarget(C);C->GetCameraComponent()->SetFieldOfView(62);C->GetCameraComponent()->bConstrainAspectRatio=false;auto L=NewObject<UPointLightComponent>(C);L->SetupAttachment(C->GetRootComponent());L->SetRelativeLocation(FVector(0,-160,190));L->SetAttenuationRadius(1500);L->SetIntensity(9000);L->SetLightColor(FLinearColor(1,.93f,.84f));L->RegisterComponent();
  PC->GetPawn()->SetActorHiddenInGame(true);Leg=0;At=0;return true;}
 if(At>=Plan[Leg].For){At=0;Leg++;if(Leg>=Plan.Num()){UE_LOG(LogTemp,Display,TEXT("OPWALK done, %d pictures"),Taken);Leg--;PC->ConsoleCommand(TEXT("quit"));return true;}}
 const auto& Q=Plan[Leg];const FVector Way=FRotator(0,Yaw+Q.Way,0).Vector(),Ahead=FRotator(0,Yaw+Q.Look,0).Vector(),Pos=Z->GetActorLocation();B.Forced=true;FBearing& F=B.Force;F=FBearing();F.Aim=Pos+Ahead*1500+FVector(0,0,70);F.Small=Q.Small;F.Peek=Q.Peek;F.Load=Q.Load*(At<2.2f);F.Trip=.5f-.5f*FMath::Cos(FMath::Clamp((At-.45f)/1.3f,0.f,1.f)*2*PI);F.Low=Q.Speed>600?1:Q.Speed>450?.7f:0;F.Gun=Q.Gun;
 Turn(Z,Ahead,D,8);Stride(Z,Way,Q.Speed,D,S);BossStill(Z,.6f);
 // ---- the camera and the pictures
 Look=FMath::VInterpTo(Look,Z->GetActorLocation(),D,14);static float View=90;View=FMath::FInterpTo(View,Q.View,D,5);if(auto C=Cam.Get()){const FVector E=Look+FRotator(0,Yaw+View,0).Vector()*430+FVector(0,0,30);C->SetActorLocationAndRotation(E,(Look-FVector(0,0,4)-E).Rotation());}
 static const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("OpShots"));if(Shots&&(Shot-=D)<=0){Shot=Filming?0:.1f;UE_LOG(LogTemp,Display,TEXT("OPWALK picture %d %s %.1f"),Taken++,Q.Name,At);PC->ConsoleCommand(TEXT("shot"));}
 // ---- does a foot slide while it is down?
 static FVector Foot[2];static bool Had[2]={false,false};static float Slid=0,Worst=0;const auto Rig=FRig::For(Z->Mesh->GetSkeletalMeshAsset());if(auto A=Cast<UInfectedAnim>(Z->Mesh->GetAnimInstance());A&&Rig){FQuat4f T[Slots];FVector3f H;bool C[2];Clips()[A->Want.Clip].Sample(A->Want.Frame,T,H,C);
  for(int32 s=0;s<2;s++){const FVector P=Z->Mesh->GetBoneLocation(Z->Mesh->GetBoneName(Rig->Bone[s?SFootR:SFootL]));if(C[s]&&Had[s]&&At>.35f&&P.Z-Z->Feet().Z<Rig->Ankle*Z->Mesh->GetComponentScale().X+2.5){const float V=float(FVector::Dist2D(P,Foot[s]))/FMath::Max(D,.001f);Slid+=V*D;Sum+=D;Worst=FMath::Max(Worst,V);}Had[s]=C[s];Foot[s]=P;}}
 static int32 Old=-1;if(Old!=Leg){if(Old>=0)UE_LOG(LogTemp,Display,TEXT("OPWALK %s: a foot on the floor slides %.0f cm a second on average, %.0f at worst"),Plan[Old].Name,Slid/FMath::Max(.01f,Sum),Worst);Old=Leg;Slid=Sum=Worst=0;Had[0]=Had[1]=false;}
 return true;
}
// -OpWatch with -OpDuel: a camera goes along beside him in a real fight and takes five pictures a second. Ends after -WatchFor seconds.
static void OpWatch(AHollow* Z,AField* S,APlayerController* PC,ARunner* P,float D){
 static const bool On=FParse::Param(FCommandLine::Get(),TEXT("OpWatch"));if(!On)return;static TWeakObjectPtr<AActor> Cam;static float At=0,Shot=0,For=60;static double Side=1;static FVector Eye_=FVector::ZeroVector;static int32 Taken=0;At+=D;
 if(!Cam.IsValid()){FParse::Value(FCommandLine::Get(),TEXT("WatchFor="),For);if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;auto C=Z->GetWorld()->SpawnActor<ACameraActor>();Cam=C;PC->SetViewTarget(C);C->GetCameraComponent()->SetFieldOfView(70);C->GetCameraComponent()->bConstrainAspectRatio=false;
  auto L=NewObject<UPointLightComponent>(C);L->SetupAttachment(C->GetRootComponent());L->SetRelativeLocation(FVector(0,0,90));L->SetAttenuationRadius(1100);L->SetIntensity(5000);L->RegisterComponent();}
 const FVector Him=Z->GetActorLocation()+FVector(0,0,15),X=(P->GetActorLocation()-Him).GetSafeNormal2D(),Y(-X.Y,X.X,0);FHitResult H;const auto Seat=[&](double s){const FVector E=Him+Y*s*400-X*170+FVector(0,0,95);return Ray(Z->GetWorld(),Him+FVector(0,0,30),E,H)?Him+FVector(0,0,30)+(H.ImpactPoint-Him-FVector(0,0,30))*.88:E;};
 if(FVector::Dist(Seat(Side),Him)<260&&FVector::Dist(Seat(-Side),Him)>330)Side=-Side;const FVector E=Seat(Side);Eye_=FVector::DistSquared(Eye_,E)>FMath::Square(900.)?E:FMath::VInterpTo(Eye_,E,D,5);Cam->SetActorLocationAndRotation(Eye_,(Him+X*60-Eye_).Rotation());
 if((Shot-=D)<=0){Shot=.2f;const auto& Q=DuelOf(Z);UE_LOG(LogTemp,Display,TEXT("OPWATCH picture %d %s step %d hand %d stance %d covered %d, %.0f away, boss %d %%"),Taken++,GoalName(Q.Head.Goal),int32(Q.Head.Step()),Q.Hand,int32(Z->Stance),int32(Q.Head.InCover()),FVector::Dist2D(Him,P->GetActorLocation()),Z->Health*100/FMath::Max(1,Z->Full));PC->ConsoleCommand(TEXT("shot"));}
 if(At>For){At=-999;PC->ConsoleCommand(TEXT("quit"));}
}
// -OpDuel: many fights in a row against a survivor that plays by itself, and how each of them ended. -Duels=20 fights, -Skill= weak, average or good.
// He never really dies and neither does the survivor: both lives are counted here. Works for the old duel (lit.Operator 0) as well, to compare.
// Use it with -NullRHI -UseFixedTimeStep -FPS=30 and stage him with -LitRun="10:pose 9 900". Weak shoots badly and stands about, average moves and hides
// when hurt, good hits him as he takes aim, steps back from his fists and fights free quickly.
static void OpDuel(AHollow* Z,float D,AField* S){
 static const bool On=FParse::Param(FCommandLine::Get(),TEXT("OpDuel"));if(!On)return;
 struct FSkill {const TCHAR* Name;float Miss,Turn,Dodge,Hide,Mash,Back;};static const FSkill All[]={{TEXT("weak"),3.6f,4,.25f,25,3.2f,.2f},{TEXT("average"),1.9f,7,.6f,45,5,.55f},{TEXT("good"),.9f,11,.95f,50,7.5f,.9f}};
 static int32 Most=20,Skill=-1,Fight=0,Won=0;if(Skill<0){FString T=TEXT("average");FParse::Value(FCommandLine::Get(),TEXT("Skill="),T);Skill=T==TEXT("weak")?0:T==TEXT("good")?2:1;FParse::Value(FCommandLine::Get(),TEXT("Duels="),Most);}
 const FSkill& K=All[Skill];ARunner* P=nullptr;for(TActorIterator<ARunner> R(Z->GetWorld());R;++R)if(R->GetController()&&!R->Bot){P=*R;break;}auto Nav=S->TownNav.Get();auto PC=P?Cast<APlayerController>(P->GetController()):nullptr;if(!PC||!Nav||Fight>=Most)return;
 static float At=-1,Lives=100,Calm=0,GoalFor=0,Lost=0,Tap=0,Wrong=0,Least=100,Jam=0,JamAll=0,Ahead=0;static FVector Goal=FVector::ZeroVector,JamAt=FVector::ZeroVector;static FRotator Off=FRotator::ZeroRotator;static bool Steps_=false,Wants=false;static int32 Jams=0;const float Now=Z->GetWorld()->GetTimeSeconds();
 {TArray<AHollow*> Out;for(TActorIterator<AHollow> O(Z->GetWorld());O;++O)if(*O!=Z)Out.Add(*O);for(auto O:Out)O->Destroy();S->Owed.Reset();S->Extra=0;S->Seed=FMath::Max(S->Seed,999);}
 // -DuelMate: the partner of the story fights beside the survivor, with his own head.
 static const bool Mated=FParse::Param(FCommandLine::Get(),TEXT("DuelMate"));static TWeakObjectPtr<ARunner> Mate;static int32 MateDown=0;static bool MateUp=true;
 if(Mated&&At>=0){if(!Mate.IsValid())for(TActorIterator<ARunner> R(Z->GetWorld());R;++R)if(R->Bot)Mate=*R;
  if(!Mate.IsValid())if(auto Mind=FindObject<UClass>(nullptr,TEXT("/Script/StayLit.PartnerMind"))){FActorSpawnParameters How;How.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;auto N=Z->GetWorld()->SpawnActor<ARunner>(P->GetActorLocation()+FVector(-90,120,4),P->GetActorRotation(),How);
   if(N){N->Bot=true;N->Figure=1;N->DisplayName=TEXT("Mate");N->Endless=true;if(auto C=Z->GetWorld()->SpawnActor<AController>(Mind,FTransform::Identity,How))C->Possess(N);N->Stand(100,2);Mate=N;UE_LOG(LogTemp,Display,TEXT("OPDUEL a partner joins"));}}
  if(auto N=Mate.Get()){N->Owned|=8|32;N->Carbine=FMath::Max(N->Carbine,90);const bool Is=N->Life>0;if(MateUp&&!Is)MateDown++;MateUp=Is;}}
 const auto Fresh=[&]{ // both somewhere else, a good way apart
  for(int32 i=0;i<3000;i++){const FVector A=Nav->Point(FMath::RandHelper(Nav->Nodes.Num())),B=Nav->Point(FMath::RandHelper(Nav->Nodes.Num()));const double G=FVector::Dist2D(A,B);if(G<1100||G>2600||FMath::Abs(A.Z-B.Z)>250||!Room(Z,A)||!Room(Z,B))continue;const auto& Cost=Nav->Route(P,A,Now+i+1000);if(!Reaches(Cost,Nav,B,G*2.5+800))continue;
   P->SetActorLocation(A+FVector(0,0,95),false,nullptr,ETeleportType::TeleportPhysics);P->GetCharacterMovement()->StopMovementImmediately();Z->SetActorLocation(B+FVector(0,0,93),false,nullptr,ETeleportType::TeleportPhysics);Z->Settle();break;}
  Z->Full=FMath::RoundToInt32(8800*OperatorShare(S->District)*(S->Difficulty==0?.75f:S->Difficulty==2?1.25f:S->Difficulty==3?1.6f:1));Z->Health=Z->Full;Of(Z)=FMind();DuelOf(Z)=FDuel();if(auto N=Mate.Get()){N->SetActorLocation(P->GetActorLocation()+FVector(60,60,4),false,nullptr,ETeleportType::TeleportPhysics);N->Stand(100,2);MateUp=true;}MateDown=0;BodyOf(Z)=FBody();Z->Trick=NoTrick;Z->Stance=GunMoves;Z->Wrath=false;Z->Mood=Hunting;Z->Shock=0;Z->TrickCool=1;Z->Grip=FVector::ZeroVector;Lives=Least=100;Calm=At=Lost=JamAll=Ahead=0;Jam=0;Jams=0;GoalFor=0;P->Life=100;P->Immunity=0;};
 static int32 Hard=-1;if(Hard<0){Hard=1;FParse::Value(FCommandLine::Get(),TEXT("Hard="),Hard);}S->Difficulty=Hard; // -Hard=0: Easy
 if(At<0){if(Now<5)return;Fresh();return;}
 At+=D;OpWatch(Z,S,PC,P,D);
 // ---- what it cost
 const int32 Hurt=100-P->Life;P->Life=100;P->Bleed=0;if(Hurt>0){Lives-=Hurt;Calm=0;Least=FMath::Min(Least,Lives);}else if((Calm+=D)>6)Lives=FMath::Min(100.f,Lives+12.5f*D);Trial=Lives;
 {const bool Goes=Soldiers(Z)?DuelOf(Z).Head.Order.Moves&&!DuelOf(Z).Hand:Z->Trick==Charging,Stood=FVector::Dist2D(JamAt,Z->GetActorLocation())<30*D;JamAt=Z->GetActorLocation();const float Before=Jam;Jam=Goes&&Stood?Jam+D:0;if(Before<1&&Jam>=1){Jams++;UE_LOG(LogTemp,Display,TEXT("OPDUEL stands at %s though he wants to go, %s"),*Z->GetActorLocation().ToCompactString(),GoalName(DuelOf(Z).Head.Goal));}}
 const bool Wins=Z->Health<Z->Full*.03f,Falls=Lives<=0;
 if(Wins||Falls||At>360){
  Won+=Wins;Fight++;UE_LOG(LogTemp,Display,TEXT("OPDUEL %d of %d map %d rules %d %s on %d: %s after %.0f s, boss at %.0f%%, lowest life %.0f, in sight %.0f s, jams %d, partner down %d"),Fight,Most,S->District,int32(Soldiers(Z)),K.Name,Hard,Wins?TEXT("WON"):Falls?TEXT("LOST"):TEXT("TIME"),At,Z->Health*100.f/Z->Full,Least,Ahead,Jams,MateDown);if(Soldiers(Z))OpSum(Z);
  if(Fight>=Most){UE_LOG(LogTemp,Display,TEXT("OPDUEL DONE map %d %s: won %d of %d"),S->District,K.Name,Won,Most);PC->ConsoleCommand(TEXT("quit"));return;}Fresh();return;}
 // ---- the survivor
 const FVector Foot=Sole(P),Eyes=P->Eye?P->Eye->GetComponentLocation():P->GetActorLocation(),Boss=Z->GetActorLocation();const double Gap=FVector::Dist2D(Foot,Boss);FHitResult H;const bool Sees=!Ray(Z->GetWorld(),Eyes,Boss+FVector(0,0,60),H)||!Ray(Z->GetWorld(),Eyes,Boss,H);
 Lost=Sees?0:Lost+D;Ahead+=Sees?D:0;const int32 Hand=Soldiers(Z)?int32(Z->Grip.Y):0;const bool Held=Floored(Z,P),Aimed=Z->Stance==GunSeeks||Z->Stance==GunLocks||Z->Stance==GunFires;
 if(Aimed!=Wants){Wants=Aimed;if(Aimed){Steps_=FMath::FRand()<K.Dodge;GoalFor=FMath::Min(GoalFor,Steps_?.25f:9.f);}}
 if((Wrong-=D)<=0){Wrong=.35f;const float Big=K.Miss*(Aimed?1.25f:1);Off=FRotator(Any(-Big,Big)*.7f,Any(-Big,Big),0);}
 const bool Hides=Lives<K.Hide&&Calm<7;
 if((GoalFor-=D)<=0||FVector::Dist2D(Foot,Goal)<70){
  GoalFor=Any(1.2f,2.6f);double Best=-1e9;Goal=Foot;if(Lost>2.5f&&!Hides)Goal=Z->Feet();
  else for(int32 i=0;i<70;i++){const int32 n=Nav->Find(Foot+FRotator(0,Any(0,360),0).Vector()*Any(0,800),1,250);if(n<0)continue;const FVector Q=Nav->Point(n);if(!Nav->Sight(Foot,Q))continue;const bool Open=!Ray(Z->GetWorld(),Q+FVector(0,0,160),Boss+FVector(0,0,60),H);
   const double G=FVector::Dist2D(Q,Boss);double V=-FMath::Abs(G-1000)*.5+Any(0,250)+(Open!=Hides?400:0);if(Steps_&&Aimed)V+=FMath::Abs(FVector::CrossProduct((Boss-Foot).GetSafeNormal2D(),(Q-Foot).GetSafeNormal2D()).Z)*FMath::Min(500.,FVector::Dist2D(Q,Foot));if(V>Best){Best=V;Goal=Q;}}}
 FVector Way=(Goal-Foot).GetSafeNormal2D();if(!Nav->Sight(Foot,Goal)){FTownNav::FStep Go;if(Nav->Next(Nav->Route(P,Goal,Now),Foot,Go))Way=(Go.To-Foot).GetSafeNormal2D();}
 const bool Blow=Hand==HandJab||Hand==HandCross||Hand==HandButt||Hand==HandLunge;static bool Was=false,Away=false;if(Blow&&!Was)Away=FMath::FRand()<K.Back;Was=Blow;if(Blow&&Away&&Gap<380)Way=Hand==HandLunge?FVector::CrossProduct(FVector::UpVector,(Foot-Boss).GetSafeNormal2D()):(Foot-Boss).GetSafeNormal2D();
 if(!Held&&(FVector::Dist2D(Foot,Goal)>60||Blow))P->AddMovementInput(Way,1);P->GetCharacterMovement()->MaxWalkSpeed=Held?1:Sees&&!Steps_?430:620;
 if(Held&&(Tap-=D)<=0){Tap=1/K.Mash;Tapped(P);if(P->GetCharacterMovement()->IsMovingOnGround())P->LaunchCharacter(FVector(0,0,150),false,true);}
 PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(),(Boss+FVector(0,0,Z->Crouch>.5f||Hand==HandOver?0:35)-Eyes).Rotation()+Off,D,K.Turn));
 P->Owned|=32;P->Tool=5;P->Carbine=FMath::Max(P->Carbine,90);P->AutoFire=Sees&&Gap<3200&&!Held&&!Hides;
}
// -OpFace: his helmet from 1, 3, 6 and 12 metres, straight on and from a little aside. Needs -LitTest and the staging as above.
static bool OpFace(AHollow* Z,float D,AField* S){
 static const bool On=FParse::Param(FCommandLine::Get(),TEXT("OpFace"));if(!On)return false;auto PC=Z->GetWorld()->GetFirstPlayerController();auto P=PC?Cast<ARunner>(PC->GetPawn()):nullptr;if(!P)return true;
 static const double Away[]={100,100,300,600,1200};static float At=0,Yaw=0;static int32 k=-1;static bool Had=false;static FVector Home=FVector::ZeroVector;static TWeakObjectPtr<AActor> Cam;At+=D;P->Immunity=9;P->Life=100;BossStill(Z,1);Z->Health=Z->Full;
 if(k<0){if(At<1)return true;OpPlace(Z,S,Home,Yaw);if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;auto C=Z->GetWorld()->SpawnActor<ACameraActor>();Cam=C;PC->SetViewTarget(C);C->GetCameraComponent()->SetFieldOfView(40);C->GetCameraComponent()->bConstrainAspectRatio=false;P->SetActorLocation(Home-FRotator(0,Yaw,0).Vector()*250+FVector(0,0,95),false,nullptr,ETeleportType::TeleportPhysics);k=0;At=0;}
 Z->Prey=P;Stand(Z,GunMoves);const FVector X=FRotator(0,Yaw,0).Vector(),Y(-X.Y,X.X,0);Turn(Z,X,D,9);Z->Sight=Z->GetActorLocation()+X*900+FVector(0,0,55);Stride(Z,FVector::ZeroVector,0,D,S);
 const FVector Head_=Z->Mesh->GetBoneLocation(Z->Mesh->GetBoneName(FRig::For(Z->Mesh->GetSkeletalMeshAsset())->Bone[SHead]))+FVector(0,0,8);if(k<int32(UE_ARRAY_COUNT(Away)))if(auto C=Cam.Get()){FVector E=Head_+(X+Y*(k==1?.55:.06)).GetSafeNormal()*Away[k];FHitResult H;if(Ray(Z->GetWorld(),Head_+X*40,E,H))E=H.ImpactPoint-X*15;C->SetActorLocationAndRotation(E,(Head_-E).Rotation());}
 if(At>1.6f&&!Had){Had=true;UE_LOG(LogTemp,Display,TEXT("OPFACE picture %d from %.0f cm"),k,Away[FMath::Min<int32>(k,UE_ARRAY_COUNT(Away)-1)]);PC->ConsoleCommand(TEXT("shot"));}
 if(At>2){At=0;Had=false;if(++k>=int32(UE_ARRAY_COUNT(Away))){UE_LOG(LogTemp,Display,TEXT("OPFACE done"));PC->ConsoleCommand(TEXT("quit"));}}
 return true;
}
// -OpHands: his fists and his tackle on open floor, one after the other, with a camera beside them, or from the survivor's own eyes with -OpEyes.
// Needs lit.Operator 1. Pictures with -OpShots, as above.
static void OpHands(AHollow* Z,float D,AField* S){
 static const bool On=FParse::Param(FCommandLine::Get(),TEXT("OpHands")),Eyes=FParse::Param(FCommandLine::Get(),TEXT("OpEyes")),Shots=FParse::Param(FCommandLine::Get(),TEXT("OpShots"));if(!On)return;auto PC=Z->GetWorld()->GetFirstPlayerController();auto P=PC?Cast<ARunner>(PC->GetPawn()):nullptr;if(!P)return;
 // -OpGuest: it is the guest who gets it. They hit back in their own game, see OpGuest below.
 static const bool Other=FParse::Param(FCommandLine::Get(),TEXT("OpGuest"));if(Other){P=nullptr;for(TActorIterator<ARunner> R(Z->GetWorld());R;++R)if(R->GetController()&&!R->IsLocallyControlled())P=*R;if(!P)return;}
 static float At=0,Shot=0,Tap=0,Yaw=0;static int32 Act=-1,Taken=0;static FVector Home=FVector::ZeroVector;static TWeakObjectPtr<AActor> Cam;At+=D;auto& Q=DuelOf(Z);P->Life=100;P->Immunity=0;Z->Health=Z->Full;
 {TArray<AHollow*> Out;for(TActorIterator<AHollow> O(Z->GetWorld());O;++O)if(*O!=Z)Out.Add(*O);for(auto O:Out)O->Destroy();S->Owed.Reset();S->Seed=FMath::Max(S->Seed,999);}
 struct FAct {const TCHAR* Name;float For,Gap;int32 Hand;};static const FAct Acts[]={{TEXT("fists"),2.6f,135,HandJab},{TEXT("tackle"),6.5f,290,HandLunge}};
 const auto Begin=[&]{const auto& A=Acts[Act];const FVector X=FRotator(0,Yaw,0).Vector();P->SetActorLocation(Home+FVector(0,0,95),false,nullptr,ETeleportType::TeleportPhysics);P->GetCharacterMovement()->StopMovementImmediately();PC->SetControlRotation(FRotator(0,Yaw,0));P->SetActorRotation(FRotator(0,Yaw,0));
  Z->SetActorLocation(Home+X*A.Gap+FVector(0,0,93),false,nullptr,ETeleportType::TeleportPhysics);Z->Settle();Z->SetActorRotation(FRotator(0,Yaw+180,0));Q.Head.Think(Z,S,D);Q.Head.Target=P;Q.Hand=A.Hand;Q.T=0;Q.Done=false;Q.Rest=0;Q.Flinch=Z->Health;Q.Was=Z->Health;Q.Held=nullptr;At=0;Shot=0;UE_LOG(LogTemp,Display,TEXT("OPHANDS %s"),A.Name);};
 if(Act<0){if(At<1)return;OpPlace(Z,S,Home,Yaw);Home+=FRotator(0,Yaw,0).Vector()*300;if(!Eyes){if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;auto C=Z->GetWorld()->SpawnActor<ACameraActor>();Cam=C;PC->SetViewTarget(C);C->GetCameraComponent()->SetFieldOfView(58);C->GetCameraComponent()->bConstrainAspectRatio=false;auto L=NewObject<UPointLightComponent>(C);L->SetupAttachment(C->GetRootComponent());L->SetRelativeLocation(FVector(0,-150,170));L->SetAttenuationRadius(1400);L->SetIntensity(7000);L->RegisterComponent();}Act=0;Begin();}
 if(At>=Acts[Act].For){if(++Act>=int32(UE_ARRAY_COUNT(Acts))){UE_LOG(LogTemp,Display,TEXT("OPHANDS done, %d pictures"),Taken);Act--;PC->ConsoleCommand(TEXT("quit"));return;}Begin();}
 if(!Other&&Floored(Z,P)&&At>2.6f&&(Tap-=D)<=0){Tap=.22f;Tapped(P);if(P->GetCharacterMovement()->IsMovingOnGround())P->LaunchCharacter(FVector(0,0,150),false,true);}
 if(auto C=Cam.Get()){const FVector X=FRotator(0,Yaw,0).Vector(),Y=FRotator(0,Yaw+90,0).Vector(),T=Home+X*(Act?50:65)+FVector(0,0,Act?60:95),E=T+Y*330-X*40+FVector(0,0,Act?55:25);C->SetActorLocationAndRotation(E,(T-E).Rotation());}
 if(Shots&&(Shot-=D)<=0){Shot=.1f;FVector Meant;const FVector A=Z->Mesh->GetBoneLocation(Z->Mesh->GetBoneName(FRig::For(Z->Mesh->GetSkeletalMeshAsset())->Bone[Q.Hand==HandCross?SHandR:SHandL]));UE_LOG(LogTemp,Display,TEXT("OPHANDS picture %d %s %.1f hand %d, his fist %.0f from where it is meant to land, bodies %.0f apart"),Taken++,Acts[Act].Name,At,Q.Hand,FistAt(Z,Q.Hand==HandOver,Meant)?FVector::Dist(A,Meant):-1.,FVector::Dist2D(P->GetActorLocation(),Z->GetActorLocation()));PC->ConsoleCommand(TEXT("shot"));}
}
// The other side of it: -OpGuestSide in the guest's game writes down twice a second what they see.
static void OpGuest(AHollow* Z,float D){
 static const bool On=FParse::Param(FCommandLine::Get(),TEXT("OpGuestSide"));if(!On||Z->HasAuthority())return;auto P=Mine(Z);auto PC=Z->GetWorld()->GetFirstPlayerController();if(!P||!PC)return;
 static float Say=0,Lay=0;static int32 Hand=-1;const bool Under=Floored(Z,P);const int32 Now_=int32(Z->Grip.Y);Lay+=Under?D:0;
 if(Hand!=Now_||(Say-=D)<=0&&Under){Hand=Now_;Say=.5f;const FVector E=P->Eye->GetComponentLocation();UE_LOG(LogTemp,Display,TEXT("OPGUEST hand %d, under him %d for %.1f s, life %d, eyes %.0f over the floor looking %.0f up, he is %.0f away, walks at most %.0f"),Now_,int32(Under),Lay,P->Life,E.Z-Sole(P).Z,P->Eye->GetComponentRotation().Pitch,FVector::Dist2D(P->GetActorLocation(),Z->GetActorLocation()),P->GetCharacterMovement()->MaxWalkSpeed);}
 if(!Under)Lay=0;
}
