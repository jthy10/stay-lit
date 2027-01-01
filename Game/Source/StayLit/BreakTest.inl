// -BreakTest: barrels, chains, credit, harm by distance and cover, and holes in thin walls, on whatever map it is started. The host needs no
// screen and is done in about half a minute; a guest that joins with -BreakTest only writes down what it sees, to be held against the host's.
#if !UE_BUILD_SHIPPING
static void BreakFind(AField* S,ARunner* P);
#endif
void ABreakage::BreakTest(float D){
#if !UE_BUILD_SHIPPING
 static const bool Finds=FParse::Param(FCommandLine::Get(),TEXT("BreakFind")),On=Finds||FParse::Param(FCommandLine::Get(),TEXT("BreakTest"));if(!On)return;
 static float Tell=0;if((Tell+=D)>1){Tell=0;uint32 Sum=GetTypeHash(Holes.Num());for(uint32 V:Holes)Sum=HashCombineFast(Sum,V);UE_LOG(LogTemp,Display,TEXT("BREAK state %s gone %08x alight %08x holes %d %08x"),HasAuthority()?TEXT("host"):TEXT("guest"),Gone,Alight,Holes.Num(),Sum);}
 if(!HasAuthority())return;static int32 Step=0,Bad=0,A=-1,B=-1,Mark=0;static float T=0;static bool First=true;static TArray<int32> Harms;static float Alit=0;static TWeakObjectPtr<ABreakage> Me;if(Me.Get()!=this){Me=this;First=true;T=0;}
 auto& All=Breakables();auto S=All.Field.Get();auto PC=GetWorld()->GetFirstPlayerController();ARunner* P=PC?Cast<ARunner>(PC->GetPawn()):nullptr;if(!P)for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController()){P=*R;break;}
 if(!S||!P||S->Stage||S->Constructed!=S->District||Step<0)return;
 const auto Say=[&](const FString& What,bool Good){Bad+=!Good;UE_LOG(LogTemp,Display,TEXT("BREAK %s %s"),Good?TEXT("PASS"):TEXT("FAIL"),*What);};
 const auto Next=[&]{Step++;T=0;First=true;};const auto IsGone=[&](int32 i){return (Gone>>i&1)!=0;};const auto Free=[&](int32 Not=-1){int32 Best=-1;double Far=-1;for(int32 i=0;i<All.Drums.Num();i++){if(IsGone(i)||i==Not)continue;double G=1e9;for(int32 k=0;k<All.Drums.Num();k++)if(k!=i&&!IsGone(k))G=FMath::Min(G,FVector::Dist(All.Drums[i].P,All.Drums[k].P));if(G>Far){Far=G;Best=i;}}return Best;}; // the one that stands most alone
 const auto Shoot=[&](int32 i,uint8 Gun,int32 Pellets){TArray<FShotMark> M;for(int32 k=0;k<Pellets;k++){FShotMark Q;Q.Point=All.Drums[i].P+FVector(-27,k*2-3,50);Q.Normal=FVector(-1,0,0);Q.Surface=uint8(ESurface::Metal);M.Add(Q);}BreakShots(S,P,Gun,All.Drums[i].P+FVector(-900,0,60),M);};
 // A place on foot, so far from a barrel, with nothing in between.
 const auto Place=[&](int32 i,double Want,int32 Turn_,FVector& Q){const FVector O=All.Drums[i].P;FHitResult H;const FCollisionObjectQueryParams Fixed(ECC_WorldStatic);for(int32 k=0;k<48;k++){Q=O+FRotator(0,(k+Turn_)*7.5f,0).Vector()*Want;if(!GetWorld()->LineTraceSingleByObjectType(H,Q+FVector(0,0,70),Q-FVector(0,0,120),Fixed)||H.ImpactNormal.Z<.8)continue;Q=H.ImpactPoint+FVector(0,0,97);
   if(GetWorld()->OverlapBlockingTestByChannel(Q,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(38,86)))continue;FCollisionQueryParams Skip;if(auto C=All.Drums[i].Hull.Get())Skip.AddIgnoredComponent(C);if(GetWorld()->LineTraceSingleByObjectType(H,O+FVector(0,0,66),Q+FVector(0,0,40),Fixed,Skip)||GetWorld()->LineTraceSingleByObjectType(H,O+FVector(0,0,66),Q-FVector(0,0,25),Fixed,Skip))continue;return true;}return false;};
 S->Phase=0;S->Clock=90;P->Immunity=0;T+=D;const bool Now=First;First=false;
 switch(Step){
 case 0:{static const bool Wait=FParse::Param(FCommandLine::Get(),TEXT("BreakStay"));if(T<(Wait&&GetWorld()->GetNumPlayerControllers()<2?80:3)){First=true;return;}}if(Finds){BreakFind(S,P);Step=20;return;}UE_LOG(LogTemp,Display,TEXT("BREAK map %d: %d barrels, %d thin walls"),S->District,All.Drums.Num(),All.Walls.Num());Say(FString::Printf(TEXT("%d barrels stand"),All.Drums.Num()),All.Drums.Num()>=8);if(All.Drums.IsEmpty()){Step=20;return;}
  {int32 Bare=0;for(const auto& Q:All.Drums)Bare+=!Q.Hull.IsValid();Say(FString::Printf(TEXT("%d barrels without a body"),Bare),!Bare);TArray<FVector> Mid;float R=0;LiveBarrels(GetWorld(),Mid,R);Say(TEXT("all of them are told to the partner"),Mid.Num()==All.Drums.Num());}
  {int32 Close=0,Near=0;for(const auto& Q:All.Drums)for(const auto& M:S->Marks){const FVector To=M.Value.P-Q.P;if(FMath::Abs(To.Z)>170)continue;const double G=To.Size2D();Near+=G<DrumHurts;if(G<130){Close++;UE_LOG(LogTemp,Display,TEXT("BREAK barrel at %s stands %.0f from %s"),*Q.P.ToCompactString(),G,*M.Key.ToString());}}
   Say(FString::Printf(TEXT("%d barrels in the way of %d story places, %d within reach of a blast"),Close,S->Marks.Num(),Near),!Close);}
  {FVector Safe;A=Free();if(Place(A,1500,0,Safe))P->SetActorLocation(Safe,false,nullptr,ETeleportType::TeleportPhysics);}Next();break;
 case 1:if(Now){Shoot(A,2,1);Alit=0;return;}if(T<.3f){First=false;return;}if(Alit==0){Alit=1;Say(TEXT("one bullet sets it alight and no more"),(Alight>>A&1)&&!IsGone(A));}
  if(IsGone(A)||T>5){Say(FString::Printf(TEXT("it goes up %.2f s after the first bullet"),T),T>1.8f&&T<2.6f);Next();}break;
 case 2:A=Free();if(A<0){Next();break;}Shoot(A,5,1);Shoot(A,5,1);Next();break;
 case 3:if(T<.15f){First=false;return;}Say(TEXT("a second bullet sets it off"),A<0||IsGone(A));A=Free();if(A>=0)Shoot(A,3,4);Next();break;
 case 4:if(T<.15f)return;Say(TEXT("so does a shotgun"),A<0||IsGone(A));Restock();Next();break;
 case 5:if(Now){double Gap=1e9;A=-1;for(int32 i=0;i<All.Drums.Num();i++)for(int32 k=0;k<i;k++)if(const double G=FVector::Dist(All.Drums[i].P,All.Drums[k].P);G<Gap){Gap=G;A=i;B=k;}UE_LOG(LogTemp,Display,TEXT("BREAK nearest two stand %.0f apart"),Gap);if(Gap>DrumKills*.7){Say(TEXT("two that stand close together"),false);Next();break;}Mark=Booms;Hurt(A,P,100,All.Drums[A].P);return;}
  if(IsGone(B)||T>3){Say(FString::Printf(TEXT("the one beside it follows after %.2f s, %d blasts"),T,Booms-Mark),IsGone(B)&&T>.05f&&T<1);Next();}break;
 case 6:if(T<3)return;Restock();Next();break; // the chain may have run on
 case 7:if(Now){for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)Z->Destroy();A=Free();FVector Q;int32 Put=0;for(int32 i=0;i<3;i++)if(Place(A,190+i*70,i*16,Q))if(auto Z=S->Spawn(Q-FVector(0,0,97),Walker,Hunting,true))Put+=Z!=nullptr;Mark=P->Eliminations;Alit=float(Put);Hurt(A,P,100,All.Drums[A].P);return;}
  if(T>.4f){Say(FString::Printf(TEXT("%d of %d infected beside it fall and count for the one who shot"),P->Eliminations-Mark,int32(Alit)),Alit>0&&P->Eliminations-Mark==int32(Alit));for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)Z->Destroy();Restock();S->ClearHazards();Harms.Reset();Next();}break;
 case 8:case 9:case 10:case 11:{static const double Gaps[]={130,280,430,560};if(Now){A=Free();FVector Q;if(!Place(A,Gaps[Step-8],0,Q)){UE_LOG(LogTemp,Display,TEXT("BREAK no clear place %.0f away"),Gaps[Step-8]);Harms.Add(-1);Next();break;}P->SetActorLocation(Q,false,nullptr,ETeleportType::TeleportPhysics);P->Life=100;return;}
   if(T<.3f){Alit=0;P->GetCharacterMovement()->StopMovementImmediately();return;}if(Alit==0){Alit=1;P->Life=100;Hurt(A,P,100,All.Drums[A].P);Mark=0;return;}if(T<.45f)return;Harms.Add(100-P->Life);P->Life=100;S->ClearHazards();Restock();Next();break;}
 case 12:{FString L;for(int32 V:Harms)L+=FString::Printf(TEXT(" %d"),V);bool Fine=Harms.Num()==4&&Harms[0]>0&&Harms[1]!=0&&Harms[2]!=0&&Harms[3]<=0; // -1: no clear place that far away
  int32 Was=1000;for(int32 V:Harms)if(V>=0){Fine&=V<=Was;Was=V;}Say(TEXT("harm at 1.3, 2.8, 4.3 and 5.6 m:")+L,Fine);Next();break;}
 case 13:{static TWeakObjectPtr<UBoxComponent> Shield;if(Now){A=Free();FVector Q;if(!Place(A,260,0,Q)){Next();break;}P->SetActorLocation(Q,false,nullptr,ETeleportType::TeleportPhysics);P->Life=100;const FVector O=All.Drums[A].P,W=(Q-O).GetSafeNormal2D();auto C=NewObject<UBoxComponent>(S);C->SetupAttachment(S->GetRootComponent());C->SetBoxExtent(FVector(8,130,160));C->SetCollisionProfileName(TEXT("BlockAll"));C->SetCollisionObjectType(ECC_WorldStatic);C->RegisterComponent();C->SetWorldLocationAndRotation(O+W*140+FVector(0,0,80),W.Rotation());Shield=C;Alit=0;return;}
   if(T<.1f)return;if(Alit==0){Alit=1;P->Life=100;Hurt(A,P,100,All.Drums[A].P);return;}if(T<.25f)return;Say(FString::Printf(TEXT("behind a wall it does %d"),100-P->Life),P->Life==100);if(auto C=Shield.Get())C->DestroyComponent();P->Life=100;S->ClearHazards();Next();break;}
 // Two rounds are fought and the player turns round: nothing may come back a round early, and everything has to come back then. After that the same
 // with somebody who never looks away, from eight metres: not before two rounds more.
 case 14:{static int32 Part=0;static FVector Post;const auto TellWhy=[&]{for(int32 i=0;i<All.Drums.Num();i++)if(IsGone(i)){const TCHAR* W=StillGone(S,All.Drums[i],Round);UE_LOG(LogTemp,Display,TEXT("BREAK barrel %d is still gone, round %d of %d: %s"),i,Round,All.Drums[i].Back,W?W:TEXT("nothing in the way"));}};
   const auto PutHim=[&](bool Look){P->SetActorLocation(Post,false,nullptr,ETeleportType::TeleportPhysics);P->GetCharacterMovement()->StopMovementImmediately();const FRotator To=(All.Drums[A].P-Post).Rotation();P->GetController()->SetControlRotation(FRotator(0,To.Yaw+(Look?0:180),0));};
   if(Now){for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)Z->Destroy();Restock();Part=0;A=Free();if(!Place(A,800,0,Post)&&!Place(A,650,0,Post)){UE_LOG(LogTemp,Display,TEXT("BREAK no clear place to look from"));Next();break;}PutHim(false);Hurt(A,P,200,All.Drums[A].P);Alit=0;return;}
   PutHim(Part>=3);if(T<.6f)return;const auto OneRound=[&]{S->Phase=1;S->Clock=90;};
   if(Part==0){Say(TEXT("it is gone"),IsGone(A));Part=1;OneRound();T=.4f;return;}
   if(Part==1){if(Alit++<1){T=.4f;return;}Say(TEXT("not back after one round"),IsGone(A));Part=2;OneRound();Alit=0;T=.4f;return;}
   if(Part==2){TellWhy();Say(TEXT("back two rounds later, behind their back"),!IsGone(A));PutHim(true);Restock();Hurt(A,P,200,All.Drums[A].P);Part=3;Alit=0;T=.4f;return;}
   if(Part<8){if(Part==6){TellWhy();Say(TEXT("not in front of their eyes"),IsGone(A));}if(Part<7)OneRound();Part++;T=.4f;return;}
   TellWhy();Say(TEXT("but in the end even there"),!IsGone(A));Next();break;}
 case 15:if(All.Walls.IsEmpty()){UE_LOG(LogTemp,Display,TEXT("BREAK no thin walls on this map"));Step=19;return;}{const auto& W=All.Walls[0];const FTransform At=W.At*S->GetRootComponent()->GetComponentTransform();const auto Hit=[&](double X,double Z,uint8 Gun){FShotMark M;M.Point=At.TransformPosition(FVector(X,300,Z));M.Surface=uint8(ESurface::Stone);TArray<FShotMark> L{M};BreakShots(S,P,Gun,At.TransformPosition(FVector(X,-300,Z)),L);};
   Hit(0,120,5);const int32 One=Holes.Num();Hit(0,120,5);const int32 Same=Holes.Num();Hit(30,150,2);const int32 Two=Holes.Num();Say(FString::Printf(TEXT("holes in a thin wall: %d, %d, %d"),One,Same,Two),One==1&&Same==1&&Two==2);for(int32 i=0;i<200;i++)Hit(FMath::FRandRange(-W.W*.45f,W.W*.45f),FMath::FRandRange(20.f,W.H-20),5);Say(FString::Printf(TEXT("after two hundred more there are %d"),Holes.Num()),Holes.Num()<=HolesEach);FHitResult H;Say(TEXT("nobody walks through it"),W.Hull.IsValid()&&W.Hull->GetCollisionEnabled()!=ECollisionEnabled::NoCollision);}Next();break;
 case 16:if(T<4)return;Next();break; // time for a guest to say the same
 case 17:case 18:case 19:case 20:UE_LOG(LogTemp,Display,TEXT("BREAK TEST done, %d wrong"),Bad);Step=-1;if(!FParse::Param(FCommandLine::Get(),TEXT("BreakStay")))FPlatformMisc::RequestExit(false);break;
 default:break;}
#endif
}
#if !UE_BUILD_SHIPPING
// -BreakFind: looks for places where a barrel can stand on the map that runs: at a wall, with room to pass, away from everything one has to
// get at. Writes them down as lines for BreakSpots.inl. -BreakKeep="x y r x y r" keeps circles free.
static void BreakFind(AField* S,ARunner* P){
 const auto& Nav=*S->TownNav;const auto W=S->GetWorld();const FCollisionObjectQueryParams Fixed(ECC_WorldStatic);const FVector Home=P->GetActorLocation()-FVector(0,0,90);const auto& Cost=S->TownNav->Route(P,Home,W->GetTimeSeconds());
 TArray<FVector> Keep;for(const auto& M:S->Marks)Keep.Add(M.Value.P);for(const auto& Q:S->Stashes)Keep.Add(Q.P);for(const auto& E:S->Entries)Keep.Add(E);for(const auto& G:S->Gates)if(auto C=G.Value.Get())Keep.Add(C->GetComponentLocation());
 struct FFit {FVector P;float Yaw,Score;};TArray<FFit> Fits;FHitResult H;TMap<int32,int32> Busy;
 for(int32 i=0;i<Nav.Nodes.Num();i++)if(Cost[i]!=FTownNav::Far){const FVector Q=Nav.Point(i);Busy.FindOrAdd(int32((Q.X+20000)/600)*100+int32((Q.Y+20000)/600))++;}
 for(int32 i=0;i<Nav.Nodes.Num();i++){
  if(Cost[i]==FTownNav::Far||Nav.Nodes[i].Slope||(i*7)%3)continue;const FVector Q=Nav.Point(i);const double Walk=Cost[i]*FTownNav::Unit;if(Walk<900||Walk>9000)continue;
  for(int32 k=0;k<4;k++){const FVector D=FRotator(0,k*90.f,0).Vector();if(!W->LineTraceSingleByObjectType(H,Q+FVector(0,0,50),Q+FVector(0,0,50)+D*150,Fixed)||H.bStartPenetrating||FMath::Abs(H.ImpactNormal.Z)>.1)continue;const FVector N=H.ImpactNormal.GetSafeNormal2D();FVector B=H.ImpactPoint+N*37;
   if(!W->LineTraceSingleByObjectType(H,B+N*0-FVector(0,0,0),B-FVector(0,0,110),Fixed)||H.ImpactNormal.Z<.985)continue;B.Z=H.ImpactPoint.Z;if(FMath::Abs(B.Z-Q.Z)>8)continue;
   if(W->OverlapAnyTestByObjectType(B+FVector(0,0,48),FRotator(0,float(N.Rotation().Yaw),0).Quaternion(),Fixed,FCollisionShape::MakeBox(FVector(31,34,44))))continue; // stands free
   const FVector Side(-N.Y,N.X,0);bool Room=true;for(double Up:{30.,110.})for(double S_:{-70.,0.,70.})if(W->LineTraceSingleByObjectType(H,B+Side*S_+N*32+FVector(0,0,Up),B+Side*S_+N*285+FVector(0,0,Up),Fixed))Room=false;
   for(double S_:{-1.,1.})if(W->LineTraceSingleByObjectType(H,B+FVector(0,0,60),B+Side*S_*150+FVector(0,0,60),Fixed)&&H.Distance<34)Room=false;if(!Room)continue;
   bool Far=true;for(const auto& K:Keep)if(FMath::Abs(K.Z-B.Z)<400&&FVector::Dist2D(K,B)<330){Far=false;break;}if(!Far)continue;
   const auto B2=Busy.Find(int32((B.X+20000)/600)*100+int32((B.Y+20000)/600));Fits.Add({B,float(N.Rotation().Yaw),(B2?*B2:0)*.02f-float(FMath::Abs(Walk-3500))*.0006f+FMath::FRand()*.5f});}}
 Fits.Sort([](const FFit& A,const FFit& B){return A.Score>B.Score;});TArray<FFit> Out;for(const auto& Q:Fits){if(Out.Num()>=26)break;bool Apart=true;for(const auto& O:Out)if(FVector::Dist(O.P,Q.P)<1050)Apart=false;if(Apart)Out.Add(Q);}
 UE_LOG(LogTemp,Display,TEXT("BREAK FIND %d places, %d kept apart, home %s"),Fits.Num(),Out.Num(),*Home.ToCompactString());for(const auto& O:Out){FVector Two=FVector::ZeroVector;float TwoYaw=0;for(const auto& Q:Fits){const double G=FVector::Dist(Q.P,O.P);if(G>66&&G<230&&FMath::Abs(Q.P.Z-O.P.Z)<5){Two=Q.P;TwoYaw=Q.Yaw;break;}}
  UE_LOG(LogTemp,Display,TEXT("BREAK SPOT {%d,%.0f,%.0f,%.0f,%.0f},   beside it {%d,%.0f,%.0f,%.0f,%.0f},"),S->District,O.P.X,O.P.Y,O.P.Z,O.Yaw,S->District,Two.X,Two.Y,Two.Z,TwoYaw);}
}
#endif
// Steps for -LitRun: "barrel n far turn" stands that far from a barrel and looks at it, "burst n" lets it go up, "heat n" sets it alight, "slow x" slows the world,
// "crowd n" puts so many infected round the player, "watch s" writes down how long the frames of the next s seconds took,
// "weak n far side along" stands before thin wall n (side -1: behind it).
static bool BreakCue(ARunner* P,AField* S,const FString& Verb,const FString& Value){
#if !UE_BUILD_SHIPPING
 TArray<FString> V;Value.ParseIntoArrayWS(V);const auto N=[&](int32 i){return V.IsValidIndex(i)?FCString::Atod(*V[i]):0.;};auto& All=Breakables();
 if(Verb==TEXT("slow")){UGameplayStatics::SetGlobalTimeDilation(P,FMath::Clamp(float(N(0)),.02f,1.f));return true;}
 if(Verb==TEXT("crowd")){int32 Put=0;for(int32 i=0;i<int32(N(0))*3&&Put<int32(N(0));i++){const FVector Q=P->GetActorLocation()+FRotator(0,P->GetControlRotation().Yaw+FMath::FRandRange(-38.f,38.f),0).Vector()*FMath::FRandRange(420.f,1500.f);FHitResult H;if(P->GetWorld()->LineTraceSingleByObjectType(H,Q+FVector(0,0,120),Q-FVector(0,0,400),FCollisionObjectQueryParams(ECC_WorldStatic))&&S->Spawn(H.ImpactPoint,Walker,Hunting,true))Put++;}UE_LOG(LogTemp,Display,TEXT("BREAK crowd of %d"),Put);return true;}
 if(Verb==TEXT("watch")){static TArray<float> Ms;static double Was=0,End=0;Ms.Reset();Was=0;End=FPlatformTime::Seconds()+N(0);FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float){
   const double Now=FPlatformTime::Seconds();if(Was>0)Ms.Add(float((Now-Was)*1000));Was=Now;if(Now<End||Ms.IsEmpty())return true;
   float Sum=0;for(float V:Ms)Sum+=V;TArray<float> Sorted=Ms;Sorted.Sort();UE_LOG(LogTemp,Display,TEXT("BREAK frames %d, mean %.1f ms, 95 of 100 under %.1f, worst %.1f"),Ms.Num(),Sum/Ms.Num(),Sorted[FMath::Min(Ms.Num()-1,Ms.Num()*95/100)],Sorted.Last());return false;}));return true;}
 if(Verb==TEXT("weak")){const int32 w=int32(N(0));if(!All.Walls.IsValidIndex(w)){UE_LOG(LogTemp,Warning,TEXT("BREAK there is no thin wall %d of %d"),w,All.Walls.Num());return true;}const auto& W=All.Walls[w];const FTransform At=W.At*S->GetRootComponent()->GetComponentTransform();
  const FVector Q=At.TransformPosition(FVector(N(3),N(1)*(N(2)<0?1:-1),0));P->SetActorLocation(Q+FVector(0,0,94),false,nullptr,ETeleportType::TeleportPhysics);P->GetController()->SetControlRotation((At.TransformPosition(FVector(N(3),0,125))-Q-FVector(0,0,160)).Rotation());UE_LOG(LogTemp,Display,TEXT("BREAK thin wall %d of %d at %s"),w,All.Walls.Num(),*Q.ToCompactString());return true;}
 if(Verb!=TEXT("barrel")&&Verb!=TEXT("burst")&&Verb!=TEXT("heat"))return false;const int32 i=int32(N(0));auto B=ABreakage::Of(S);if(!B||!All.Drums.IsValidIndex(i)){UE_LOG(LogTemp,Warning,TEXT("BREAK there is no barrel %d of %d"),i,All.Drums.Num());return true;}
 if(Verb!=TEXT("barrel")){auto& D=All.Drums[i];D.Who=P;if(Verb==TEXT("burst"))B->Blow(i);else B->Hurt(i,P,40,D.P+FVector(0,0,50));return true;}
 const FVector O=All.Drums[i].P,Q=O+FRotator(0,All.Drums[i].Yaw+N(2),0).Vector()*N(1);FHitResult H;FVector Foot=Q;if(P->GetWorld()->LineTraceSingleByObjectType(H,Q+FVector(0,0,170),Q-FVector(0,0,400),FCollisionObjectQueryParams(ECC_WorldStatic)))Foot=H.ImpactPoint;
 P->SetActorLocation(Foot+FVector(0,0,94),false,nullptr,ETeleportType::TeleportPhysics);P->GetController()->SetControlRotation((O+FVector(0,0,FMath::Min(150.,N(1)*.16))-Foot-FVector(0,0,160)).Rotation());return true;
#else
 return false;
#endif
}
