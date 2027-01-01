// -UpgradeTest: buys, fires and picks up everything in Upgrades.inl once and logs what happened. Included by Ward.cpp.
// First the rules of the long night, all at once: nothing here needs time to pass. The match is put back as it was.
static void NightRules(ARunner* P,AField* S,int32& Count,int32& Bad){
 const auto Check=[&](const TCHAR* What,double Got,double Want){const bool Good=FMath::IsNearlyEqual(Got,Want,.51);Count++;Bad+=!Good;UE_LOG(LogTemp,Display,TEXT("UPGRADE %s night: %s, got %.1f want %.1f"),Good?TEXT("PASS"):TEXT("FAIL"),What,Got,Want);};
 const auto Ok=[&](const TCHAR* What,bool Good){Check(What,Good,1);};
 const int32 District=S->District,Wave=S->Wave,Towns=S->Towns,Phase=S->Phase,Cue=S->LineCue;const bool Transit=S->Transit;const float Clock=S->Clock;const FVector At=P->GetActorLocation(),Far=S->Armory,Near=S->Clinic;
 // ---- how hard
 Check(TEXT("wave 12 is the first way out"),LapOf(12),0);Check(TEXT("wave 13 is lap one"),LapOf(13),1);Check(TEXT("wave 21 still is"),LapOf(21),1);Check(TEXT("wave 22 is lap two"),LapOf(22),2);
 Check(TEXT("one alone meets the old numbers"),HordeSize(5,10,1,false,false),56);Check(TEXT("four meet 2.8 times as many"),HordeSize(5,28,1,false,false),156);Check(TEXT("and still do at wave 20 of the line"),HordeSize(20,28,1,true,false),403);Check(TEXT("never more than fifty at once"),HordeCap(30,28,3,false),50);
 Check(TEXT("early health is as it was"),Toughness(12,true,false)*100,145);Ok(TEXT("heavies gain more than ordinary ones"),Toughness(21,true,true)>Toughness(21,true,false)*1.29f);Check(TEXT("bites are harder a lap later"),LapHarm(13)*100,115);
 // ---- the numbers purchases are sent as
 TSet<int32> Sent;for(int32 i=0;i<Lit::Deals;i++){const int32 C=BuyCode(i);Sent.Add(C);if((C>=60&&C<=63)||(C>=100&&C<164)||(C>=180&&C<190)||C>=200||(C>=30&&C<=35)||C<=20)Ok(*FString::Printf(TEXT("offer %d is sent as %d, which means something else"),i,C),false);}Check(TEXT("every offer has its own number"),Sent.Num(),Lit::Deals);
 // ---- every offer of the line, bought the way the page buys it
 S->Transit=true;S->Armory=S->Clinic=FVector::ZeroVector;P->SetActorLocation(Bench+FVector(0,0,150),false,nullptr,ETeleportType::TeleportPhysics);P->Owned=61;P->Perks=P->PerkRanks=P->Forge=P->Loads=P->Mods=P->Boons=P->BoonOffer=P->Rank=0;P->Sidearms=0;P->Sidearm=0;P->Tool=5;P->Life=100;
 static const int32 Town[]={6,4,5,3,6,6,6,6,5,4,3,6},Slot[]={2,3,5,4};
 for(int32 i=16;i<28;i++){if(i==20)continue;S->District=Town[i-16];if(i>=24){P->Tool=5;P->Loads=0;}const int32 Price=Offer(P,i).Price;P->Cash=Price-1;P->Use(BuyCode(i),FRotator::ZeroRotator);Check(*FString::Printf(TEXT("offer %d is not sold on credit"),i),P->Cash,Price-1);P->Cash=Price+7;P->Use(BuyCode(i),FRotator::ZeroRotator);Check(*FString::Printf(TEXT("offer %d is paid for"),i),P->Cash,7);
  Ok(*FString::Printf(TEXT("offer %d is handed over"),i),i<20?P->Tier(Slot[i-16])==1:i<24?P->Sidearm==i-20:LoadKind(LoadBits(P->Loads,5))==i-23&&LoadTier(LoadBits(P->Loads,5))==1);}
 Check(TEXT("a second strength costs more"),Offer(P,27).Price,30000);P->Cash=30000;P->Use(BuyCode(27),FRotator::ZeroRotator);Check(TEXT("and is stronger"),LoadTier(LoadBits(P->Loads,5)),2);S->District=4;Check(TEXT("another kind costs the first price"),Offer(P,25).Price,15000);P->Cash=15000;P->Use(BuyCode(25),FRotator::ZeroRotator);Ok(TEXT("and keeps the strength"),LoadKind(LoadBits(P->Loads,5))==LoadShock&&LoadTier(LoadBits(P->Loads,5))==2);
 P->Cash=950;P->Use(BuyCode(28),FRotator::ZeroRotator);Check(TEXT("luggage is paid for"),P->Cash,0);Ok(TEXT("one suitcase at a time"),!Offer(P,28).Open);Long(S).Bags.Reset();Check(TEXT("the next one is dearer"),Offer(P,28).Price,1500);int32 Odds=0;for(int32 O:LuckOdds)Odds+=O;Check(TEXT("the odds add up"),Odds,100);
 {const FVector Was=S->Depot;const int32 Wave_=S->Wave,Phase_=S->Phase;const float Clock_=S->Clock;S->Depot=P->GetActorLocation();if(FVector::Dist(P->GetActorLocation(),Bench)<460)P->SetActorLocation(Bench+FVector(900,0,150),false,nullptr,ETeleportType::TeleportPhysics),S->Depot=P->GetActorLocation();S->Wave=1;S->Phase=0;P->Loads=0;P->Cash=950;
  S->Clock=20;Ok(TEXT("the depot sells luggage while there is time to open it"),P->AtCrate()==2&&Offer(P,28).Open);S->Clock=2;Ok(TEXT("and not in the last seconds"),!Offer(P,28).Open);P->Use(BuyCode(28),FRotator::ZeroRotator);Check(TEXT("nothing is charged then"),P->Cash,950);
  S->Depot=Was;S->Wave=Wave_;S->Phase=Phase_;S->Clock=Clock_;P->SetActorLocation(Bench+FVector(0,0,150),false,nullptr,ETeleportType::TeleportPhysics);}
 // ---- perk ranks
 S->District=6;P->Perks=BodyArmor;Check(TEXT("armor rank two"),Offer(P,6).Price,7500);P->Cash=7500;P->Use(BuyCode(6),FRotator::ZeroRotator);Check(TEXT("armor has two ranks"),PerkRank(P,1),2);S->Wave=1;Check(TEXT("it stops 43%"),NightHarm(P,100),57);S->Wave=13;Check(TEXT("a lap later more gets through"),NightHarm(P,100),66);P->PerkRanks=4<<4;Ok(TEXT("rank five is the last"),!Offer(P,6).Open);
 // ---- damage without end, once the line is won
 S->Towns=FinaleTowns;S->Wave=21;S->District=5;P->Rank=4;Ok(TEXT("damage stops at rank four until the line is won"),!Offer(P,4).Open);P->Cash=99999;P->Use(BuyCode(4),FRotator::ZeroRotator);Check(TEXT("and cannot be bought"),P->Cash,99999);S->District=4;Ok(TEXT("nor is it sold in every town"),!Stocked(P,4));
 S->Wave=22;for(int32 D:{3,4,5,6}){S->District=D;Ok(*FString::Printf(TEXT("town %d sells it from wave 22"),D),Stocked(P,4)&&Offer(P,4).Open);}
 {int32 Last=RankPrice(3);for(int32 k=0;k<30;k++){const int32 Price=Offer(P,4).Price,Rank=P->Rank;if(Price<=Last)Ok(*FString::Printf(TEXT("rank %d costs more than the one before"),Rank+1),false);const float Had=Might(P,S);P->Cash=Price-1;P->Use(BuyCode(4),FRotator::ZeroRotator);if(P->Cash!=Price-1||P->Rank!=Rank)Ok(TEXT("no damage on credit"),false);
  P->Cash=Price+7;P->Use(BuyCode(4),FRotator::ZeroRotator);if(P->Cash!=7||P->Rank!=Rank+1||Might(P,S)<=Had)Ok(*FString::Printf(TEXT("rank %d is paid for and hits harder"),Rank+1),false);Last=Price;}}
 Check(TEXT("thirty in a row, each dearer, none on credit"),P->Rank,34);Check(TEXT("they add 6% each"),FMath::RoundToInt(100*Might(P,S)),380);Check(TEXT("a boss knows of them"),FMath::RoundToInt(100*Punch(P,5)/(Forged(P,5)*LoadGain(P,5))),380);
 S->Clinic=P->GetActorLocation()+FVector(3000,0,0);P->SetActorLocation(S->Clinic+FVector(0,0,60),false,nullptr,ETeleportType::TeleportPhysics);P->Rank=4;Ok(TEXT("the clinic sells it too"),P->AtCrate()==4&&Stocked(P,4));Check(TEXT("a fifth off there"),Offer(P,4).Price,16000);S->Wave=13;S->Towns=4;Ok(TEXT("but not before"),!Stocked(P,4));S->Clinic=FVector::ZeroVector;P->Rank=0;P->SetActorLocation(Bench+FVector(0,0,150),false,nullptr,ETeleportType::TeleportPhysics);
 // ---- the far shops
 S->Armory=P->GetActorLocation()+FVector(3000,0,0);P->SetActorLocation(S->Armory+FVector(0,0,60),false,nullptr,ETeleportType::TeleportPhysics);Check(TEXT("at the armory"),P->AtCrate(),3);S->District=4;Ok(TEXT("it sells its whole kind"),Stocked(P,1)&&Stocked(P,3)&&Stocked(P,18)&&Stocked(P,24)&&Stocked(P,27)&&!Stocked(P,7)&&!Stocked(P,0));P->Loads=0;Check(TEXT("a fifth off"),Offer(P,24).Price,12000);Check(TEXT("but not off the luggage"),Offer(P,28).Price,950);
 S->Clinic=S->Armory;S->Armory=FVector::ZeroVector;Check(TEXT("at the clinic"),P->AtCrate(),4);Ok(TEXT("perks and healing, no guns"),Stocked(P,0)&&Stocked(P,5)&&Stocked(P,11)&&!Stocked(P,1)&&!Stocked(P,18));S->Clinic=FVector::ZeroVector;P->SetActorLocation(At,false,nullptr,ETeleportType::TeleportPhysics);
 // ---- boons
 P->Perks=P->PerkRanks=P->Loads=0;P->BoonOffer=(BoonThorns+1)|(BoonMarrow+1)<<5|(BoonChain+1)<<10;P->Life=100;P->Use(201,FRotator::ZeroRotator);Ok(TEXT("the second card is the second boon"),P->Boons==1<<(BoonMarrow*2)&&!P->BoonOffer);Check(TEXT("marrow"),MostLife(P),125);P->Use(200,FRotator::ZeroRotator);Ok(TEXT("nothing more without an offer"),P->Boons==1<<(BoonMarrow*2));
 OfferBoons(S,P);TSet<int32> Three;for(int32 k=0;k<3;k++)Three.Add(P->BoonOffer>>(k*5)&31);Ok(TEXT("three different ones"),Three.Num()==3&&!Three.Contains(0));P->BoonOffer=0;
 P->Boons=3<<(BoonAdrenaline*2);P->Streak=60;Check(TEXT("adrenaline has a limit"),BoonPower(P,S)*100,160);NightHurt(P);Check(TEXT("a hit ends it"),BoonPower(P,S)*100,100);
 // ---- pay
 FActorSpawnParameters How;How.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;TArray<AHollow*> Row;for(int32 i=0;i<3;i++){auto Z=S->GetWorld()->SpawnActor<AHollow>(P->GetActorLocation()+FVector(260+i*90,0,0),FRotator::ZeroRotator,How);Z->Kind=Walker;Z->Make();Z->Health=Z->Full=100000;Row.Add(Z);}
 const float Double=S->Bonus;S->Bonus=0;P->Boons=0;S->Twist=TwistHunted;Row[0]->Elite=ElitePlated;P->Cash=0;P->Credit(Row[0],false);Check(TEXT("an elite in a hunted round"),P->Cash,270);S->Twist=0;Row[0]->Elite=0;
 // ---- special rounds
 const float Pace=Row[0]->Pace;P->Tool=5;const auto Load=[&](int32 Kind,int32 Tier){P->Loads=((Kind-1)*3+Tier)<<20;Long(S).Souls.Reset();NightShot(P,S,Row[0]);};
 Upgrade(S).Fires.Reset();Load(LoadFire,3);Ok(TEXT("fire rounds burn"),Upgrade(S).Fires.Num()==1&&Upgrade(S).Fires[0].Spread==2);Upgrade(S).Fires.Reset();Load(LoadFrost,1);Ok(TEXT("frost rounds slow"),Row[0]->Pace<Pace*.7f);Long(S).Chills.Reset();Row[0]->Pace=Pace;
 Load(LoadShock,2);Ok(TEXT("shock rounds jump"),Row[1]->Health<100000);Row[2]->Health=Row[1]->Health=100000;Load(LoadBlast,1);Ok(TEXT("blast rounds reach the next one"),Row[1]->Health<100000);for(auto Z:Row)Z->Destroy();S->Bonus=Double;
 // ---- the end of the line
 S->District=LineOrder[0];S->Towns=5;S->Wave=21;Ok(TEXT("no last stand before its time"),!LineEnd(S));S->Towns=FinaleTowns;Ok(TEXT("then there is one"),LineEnd(S));P->Cash=0;S->LineCleared();Ok(TEXT("the line is won"),S->Finale==2&&S->LineCue==3);Check(TEXT("it pays"),P->Cash,10000);P->Use(206,FRotator::ZeroRotator);StepVote(S,.1f);Ok(TEXT("ride on: the train is called"),S->Vote==1&&S->LineCue==1&&S->Phase==0&&S->Finale==0);
 S->Vote=0;S->LineCleared();P->Use(205,FRotator::ZeroRotator);StepVote(S,.1f);Check(TEXT("go home: the night is won"),S->Phase,3);
 S->Towns=0;S->Phase=1;S->Wave=5;NightWave(S);Ok(TEXT("no twist on the way out"),!S->Twist&&S->Job);S->Wave=14;int32 Was=0,Same=0;for(int32 i=0;i<40;i++){NightWave(S);Same+=S->Twist==Was||!S->Twist;Was=S->Twist;}Check(TEXT("never the same twist twice"),Same,0);
 NightFresh(S);Ok(TEXT("a new night forgets it all"),!S->Twist&&!S->Job&&!S->Finale&&!S->Vote&&!Long(S).Souls.Num());
 S->District=District;S->Wave=Wave;S->Towns=Towns;S->Phase=Phase;S->LineCue=Cue;S->Transit=Transit;S->Clock=Clock;S->Armory=Far;S->Clinic=Near;P->PerkRanks=P->Forge=P->Loads=P->Boons=P->BoonOffer=P->Streak=0;P->Sidearms=0;P->Sidearm=0;P->Life=100;P->SetActorLocation(At,false,nullptr,ETeleportType::TeleportPhysics);
}
static void UpgradeTest(ARunner* P,AField* S,float D){
 struct FKept {int32 Cash,Perks,Mods,Owned,Rank,Life,Tool,Clip,Shells,Carbine,Cells;TArray<int32> Rounds;FVector At;float Clock,Bonus,Fury;int32 Phase;};
 static FKept Was;static int32 Step=0,Bad=0,Count=0,Money=0;static float Wait=0;static TArray<TWeakObjectPtr<AHollow>> Herd;static TWeakObjectPtr<ADrop> Left;static TWeakObjectPtr<ARunner> Fallen;static FRotator Lane;
 if(Step<0||(Wait-=D)>0)return;
 const auto Check=[&](const TCHAR* What,double Got,double Want){const bool Good=FMath::IsNearlyEqual(Got,Want,.51);Count++;Bad+=!Good;UE_LOG(LogTemp,Display,TEXT("UPGRADE %s %s, got %.1f want %.1f"),Good?TEXT("PASS"):TEXT("FAIL"),What,Got,Want);};
 const auto Ok=[&](const TCHAR* What,bool Good){Count++;Bad+=!Good;UE_LOG(LogTemp,Display,TEXT("UPGRADE %s %s"),Good?TEXT("PASS"):TEXT("FAIL"),What);};
 const auto Spawn=[&](double Ahead,double Side,int32 Kind,int32 Health)->AHollow*{
  FActorSpawnParameters How;How.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;const FRotationMatrix M(FRotator(0,Lane.Yaw,0));
  auto Z=P->GetWorld()->SpawnActor<AHollow>(P->GetActorLocation()+M.GetUnitAxis(EAxis::X)*Ahead+M.GetUnitAxis(EAxis::Y)*Side,FRotator::ZeroRotator,How);if(Z){Z->Kind=Kind;Z->Make();Z->Health=Health;Herd.Add(Z);}return Z;};
 const auto Clear=[&]{for(auto& Z:Herd)if(Z.IsValid())Z->Destroy();Herd.Reset();};
 const auto Arm=[&](int32 T){P->Tool=T;P->Clip=5;P->ReloadTime=P->Cool=P->Heat=P->Burnt=0;};
 const auto Shoot=[&](AHollow* Z){P->Use(1,(Z->Chest()-P->Eye->GetComponentLocation()).Rotation());};
 const auto Give=[&](int32 Kind){auto X=LeaveDrop(S,P->GetActorLocation(),Kind);Ok(*FString::Printf(TEXT("%s can lie here"),DropNames[Kind]),X!=nullptr);if(X){const TWeakObjectPtr<ADrop> Seen(X);S->Collect(P,X);Ok(*FString::Printf(TEXT("%s is used up"),DropNames[Kind]),!Seen.IsValid()||Seen->IsActorBeingDestroyed());}};
 P->Immunity=1e6f;S->Clock=1e5f;
 switch(Step++){
 case 0:{
  if(S->Phase!=0){Step=0;Wait=.5f;S->Phase=0;return;}
  Was={P->Cash,P->Perks,P->Mods,P->Owned,P->Rank,P->Life,P->Tool,P->Clip,P->Shells,P->Carbine,P->Cells,P->Rounds,P->GetActorLocation(),90.f,S->Bonus,S->Fury,S->Phase};
  UE_LOG(LogTemp,Display,TEXT("UPGRADE TEST begins"));NightRules(P,S,Count,Bad);S->Bonus=S->Fury=0;P->Perks=P->Mods=P->Rank=0;P->Owned=5;P->Tool=2;P->Clip=12;P->Life=100;
  // ---- prices, at the crate
  P->SetActorLocation(Bench+FVector(0,0,150),false,nullptr,ETeleportType::TeleportPhysics);Check(TEXT("at the crate"),P->AtCrate(),1);
  static const int32 Price[]={4000,4000,3000,3500,4500,5000,7000,8000,15000},Slot[]={2,3,5,4};
  for(int32 i=13;i<16;i++)Ok(*FString::Printf(TEXT("offer %d is closed without its gun"),i),!Offer(P,i).Open);
  P->Owned=61;P->Shells=60;P->Carbine=P->Cells=0;
  for(int32 i=7;i<16;i++){
   Check(*FString::Printf(TEXT("price of offer %d"),i),Offer(P,i).Price,Price[i-7]);const auto Mine=[&]{return i<12?P->Has(QuickFeet<<(i-7)):P->Modded(Slot[i-12]);};
   P->Cash=Price[i-7]-1;P->Buy(i);Ok(*FString::Printf(TEXT("offer %d is not sold on credit"),i),!Mine()&&P->Cash==Price[i-7]-1);
   P->Cash++;P->Use(40+i,FRotator::ZeroRotator);Ok(*FString::Printf(TEXT("offer %d is sold"),i),Mine()&&P->Cash==0);
   P->Cash=50000;P->Buy(i);Check(*FString::Printf(TEXT("offer %d is sold once"),i),P->Cash,50000);}
  // ---- what each perk changes
  P->ApplyGait(1);Check(TEXT("quick feet sprint"),P->GetCharacterMovement()->MaxWalkSpeed,784);P->Perks&=~QuickFeet;P->ApplyGait(1);Check(TEXT("plain sprint"),P->GetCharacterMovement()->MaxWalkSpeed,700);P->ApplyGait(0);
  Check(TEXT("pistol rounds with the sear"),P->Clip,18);P->Clip=3;P->BeginReload();P->StepReload(60);Check(TEXT("reload with the sear"),P->Clip,18);
  P->Buy(1);Check(TEXT("deep pockets shells"),P->Shells,84);P->Buy(1);Check(TEXT("deep pockets shell limit"),P->Shells,96);P->Buy(2);Check(TEXT("deep pockets rifle"),P->Carbine,135);P->Buy(3);Check(TEXT("deep pockets cells"),P->Cells,120);
  P->Life=10;P->Hurt(500,P->GetActorLocation());Check(TEXT("second wind health"),P->Life,40);Check(TEXT("second wind safety"),P->Immunity,3);Ok(TEXT("second wind is used up"),!P->Has(SecondWind));Check(TEXT("second wind costs more"),Offer(P,8).Price,6000);Ok(TEXT("other perks stay"),P->Has(FieldMedic|Scavenger|DeepPockets));
  P->SetActorLocation(Was.At,false,nullptr,ETeleportType::TeleportPhysics);P->Immunity=1e6f;
  // The clearest way to shoot from here.
  double Best=0;for(int32 i=0;i<24;i++){const FRotator R(0,i*15,0);FHitResult H;const FVector A=P->Eye->GetComponentLocation();double G=1500;if(P->GetWorld()->LineTraceSingleByObjectType(H,A,A+R.Vector()*1500,FCollisionObjectQueryParams(ECC_WorldStatic)))G=H.Distance;if(G>Best){Best=G;Lane=R;}}
  Ok(TEXT("room to shoot"),Best>620);Wait=.3f;break;}
 case 1:{
  // ---- pay
  auto Z=Spawn(400,0,Walker,1000);P->Cash=0;P->Credit(Z,false);Check(TEXT("scavenger kill"),P->Cash,75);P->Perks&=~Scavenger;P->Cash=0;P->Credit(Z,true);Check(TEXT("plain head shot"),P->Cash,80);
  Z->Kind=Titan;P->Cash=0;P->Credit(Z,false);Check(TEXT("a boss pays nothing here"),P->Cash,0);Z->Kind=Walker;Clear();
  // ---- guns
  P->Mods=0;Z=Spawn(300,0,Walker,5000);Arm(2);Shoot(Z);const int32 Plain=5000-Z->Health;Ok(TEXT("a pistol hits"),Plain>0);Check(TEXT("plain pistol rate"),P->Cool*1000,170);
  Z->Health=5000;P->Mods=4;Arm(2);S->Fury=25;Shoot(Z);Check(TEXT("sear rate"),P->Cool*1000,120);Ok(TEXT("double damage"),5000-Z->Health>Plain*1.3);S->Fury=0;Clear();
  AHollow* Row[3];for(int32 i=0;i<3;i++)Row[i]=Spawn(300+i*120,0,i==1?Brute:Walker,9000);P->Mods=0;Arm(5);Shoot(Row[0]);Ok(TEXT("a heavy stops plain rifle rounds"),Row[2]->Health==9000);
  for(auto R:Row)R->Health=9000;P->Mods=1<<5;Arm(5);Shoot(Row[0]);Ok(TEXT("tungsten goes through a heavy"),Row[0]->Health<9000&&Row[1]->Health<9000&&Row[2]->Health<9000);Clear();
  AHollow* Far[3];Far[0]=Spawn(300,0,Walker,9000);Far[1]=Spawn(300,360,Walker,9000);Far[2]=Spawn(560,-280,Walker,9000);P->Mods=0;Arm(4);Shoot(Far[0]);Ok(TEXT("a plain ray stays close"),Far[1]->Health==9000&&Far[2]->Health==9000);
  P->Mods=1<<4;Arm(4);Shoot(Far[0]);Ok(TEXT("the ray jumps"),Far[1]->Health<9000||Far[2]->Health<9000);Clear();
  P->Mods=1<<3;P->Cash=0;Z=Spawn(300,0,Walker,5000);Arm(3);Shoot(Z);Ok(TEXT("dragon's breath lights"),Upgrade(S).Fires.Num()>0);Z->Health=20;Money=P->Eliminations;Wait=2.5f;break;}
 case 2:{
  Ok(TEXT("fire kills"),!Herd[0].IsValid()||Herd[0]->Health<=0);Check(TEXT("the shooter gets the kill"),P->Eliminations-Money,1);Clear();
  // ---- drops
  P->Perks=0;P->Mods=4;P->Owned=61;P->Tool=2;P->Clip=1;P->Rounds[3]=P->Rounds[5]=0;P->Shells=P->Carbine=P->Cells=0;Give(MaxAmmo);
  Ok(TEXT("max ammo fills everything"),P->Clip==18&&P->Rounds[3]==6&&P->Rounds[5]==30&&P->Rounds[4]==40&&P->Shells==64&&P->Carbine==300&&P->Cells==240);
  Give(DoubleDamage);Check(TEXT("double damage time"),S->Fury,25);Give(DoubleCash);Check(TEXT("double cash time"),S->Bonus,25);P->Cash=0;P->Earn(10,true);Check(TEXT("double cash pays"),P->Cash,20);S->Fury=S->Bonus=0;
  auto Z=Spawn(400,0,Walker,100);S->DropsLeft=0;int32 N=0;for(int32 i=0;i<300;i++)S->MaybeDrop(Z);for(TActorIterator<ADrop> X(S->GetWorld());X;++X)N+=!X->IsActorBeingDestroyed();Check(TEXT("no drops past the limit"),N,0);
  S->DropsLeft=4;for(int32 i=0;i<600;i++)S->MaybeDrop(Z);N=0;for(TActorIterator<ADrop> X(S->GetWorld());X;++X)N+=!X->IsActorBeingDestroyed();Check(TEXT("one drop at a time"),N,1);ClearDrops(S);
  Z->Kind=Titan;S->DropsLeft=0;S->MaybeDrop(Z);N=0;for(TActorIterator<ADrop> X(S->GetWorld());X;++X)N+=!X->IsActorBeingDestroyed();Check(TEXT("a boss always leaves one"),N,1);ClearDrops(S);Z->Kind=Walker;Clear();
  Left=LeaveDrop(S,P->GetActorLocation(),DoubleDamage);Wait=.5f;break;}
 case 3:{
  Ok(TEXT("walking over a drop takes it"),!Left.IsValid()&&S->Fury>20);S->Fury=0;
  // ---- a nuke
  static const int32 Kinds[]={Walker,Jogger,Crawler,Bloater,Screamer};for(int32 i=0;i<5;i++)Spawn(500,(i-2)*110,Kinds[i],100);Spawn(330,0,Brute,2000);P->Cash=0;S->Bonus=0;S->DropsLeft=4;S->Kills=0;P->Life=100;Money=P->Eliminations;Give(Nuke);Wait=1.5f;break;}
 case 4:{
  int32 Alive=0;for(int32 i=0;i<5;i++)Alive+=Herd[i].IsValid()&&Herd[i]->Health>0;Check(TEXT("a nuke leaves nobody"),Alive,0);Check(TEXT("a nuke hurts a heavy"),Herd[5].IsValid()?Herd[5]->Health:0,1400);Check(TEXT("a nuke pays once"),P->Cash,400);Check(TEXT("a nuke credits nobody"),P->Eliminations-Money,0);Check(TEXT("a nuke hurts no survivor"),P->Life,100);
  int32 N=0;for(TActorIterator<ADrop> X(S->GetWorld());X;++X)N++;Check(TEXT("a nuke leaves no drops"),N,0);Clear();
  Left=LeaveDrop(S,P->GetActorLocation()+Lane.Vector()*400,DoubleCash);Ok(TEXT("a drop out of reach"),Left.IsValid());if(Left.IsValid())Left->Age=ADrop::Stay-.4f;Wait=1;break;}
 case 5:
  Ok(TEXT("a drop runs out"),!Left.IsValid()&&S->Bonus<=0);P->Perks=FieldMedic;P->Life=50;P->Recovery=0;Wait=4;break;
 case 6:
  Ok(TEXT("field medic heals early"),P->Life>50);P->Perks=0;P->Life=50;P->Recovery=0;Wait=4;break;
 case 7:{
  Check(TEXT("others wait longer"),P->Life,50);P->Life=100;P->Perks=FieldMedic;
  // Someone to revive. Only a possessed survivor is looked after, so this one gets a plain controller.
  FActorSpawnParameters How;How.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;auto R=P->GetWorld()->SpawnActor<ARunner>(P->GetActorLocation()+Lane.Vector()*110,FRotator::ZeroRotator,How);auto C=P->GetWorld()->SpawnActor<AController>(LoadClass<AController>(nullptr,TEXT("/Script/AIModule.AIController")));
  if(R&&C){C->Possess(R);R->Life=0;R->Bleed=25;R->Aid=0;Fallen=R;P->Helping=true;}Ok(TEXT("someone is down"),R&&C&&R->GetController()==C);Wait=1.6f;break;}
 case 8:{
  auto R=Fallen.Get();Check(TEXT("field medic revives in half the time, to full health"),R?R->Life:-1,100);P->Helping=false;
  // The same one bleeds out, and P pays at the depot to have them back: not with too little money, not from afar, then for the exact price and close by.
  if(R&&!S->Depot.IsZero()){
   const FVector Here=P->GetActorLocation();const int32 Price=BackPrice(S);S->Phase=1;R->Life=0;R->Bleed=0;R->Aid=0;P->Cash=Price+50;P->Use(BuyBackAct,FRotator::ZeroRotator);
   Check(TEXT("no buy-back away from the depot"),R->Life+P->Cash,AtDepotDoor(P,S)?-1:Price+50);
   P->SetActorLocation(S->Depot+(Here-S->Depot).GetSafeNormal2D()*180+FVector(0,0,92),false,nullptr,ETeleportType::TeleportPhysics);Ok(TEXT("stands at the depot"),AtDepotDoor(P,S));
   P->Cash=Price-1;P->Use(BuyBackAct,FRotator::ZeroRotator);Check(TEXT("no buy-back without the money"),R->Life+P->Cash,Price-1);
   P->Cash=Price+50;P->Use(BuyBackAct,FRotator::ZeroRotator);Check(TEXT("the depot brings a teammate back to full health"),R->Life,MostLife(R));Check(TEXT("a buy-back costs its price"),P->Cash,50);
   Check(TEXT("whoever was bought back stands beside the buyer (cm too far)"),FMath::Max(0.,FVector::Dist2D(R->GetActorLocation(),P->GetActorLocation())-400),0);
   P->Use(BuyBackAct,FRotator::ZeroRotator);Check(TEXT("nobody down, nothing paid"),P->Cash,50);P->SetActorLocation(Here,false,nullptr,ETeleportType::TeleportPhysics);
  }
  if(R){auto C=R->GetController();R->Destroy();if(C)C->Destroy();}
  P->Cash=Was.Cash;P->Perks=Was.Perks;P->Mods=Was.Mods;P->Owned=Was.Owned;P->Rank=Was.Rank;P->Life=Was.Life;P->Tool=Was.Tool;P->Clip=Was.Clip;P->Shells=Was.Shells;P->Carbine=Was.Carbine;P->Cells=Was.Cells;P->Rounds=Was.Rounds;P->ReloadTime=P->Heat=P->Burnt=0;P->Immunity=0;P->ApplyGait(0);
  ClearDrops(S);S->Bonus=Was.Bonus;S->Fury=Was.Fury;S->Phase=Was.Phase;S->Clock=Was.Clock;S->DropsLeft=0;Step=-1;UE_LOG(LogTemp,Display,TEXT("UPGRADE TEST done, %d checks, %d failed"),Count,Bad);break;}
 }
}
// -NightPair on a host and on a guest of Transit: the guest is told of a round, picks a boon, buys luggage and votes, all over the network.
static void NightPair(ARunner* P,AField* S,float D){
 static int32 Step=0,Bad=0;static float At=0,Told=0;At+=D;Told+=D;
 if(!P->HasAuthority()){
  static bool Picked=false,Bought=false,Voted=false,Harder=false;if(P->Cash==77000&&P->Rank==4&&!Harder&&P->AtCrate()==1){Harder=true;P->Use(BuyCode(4),FRotator::ZeroRotator);}if(Told>.5f){Told=0;UE_LOG(LogTemp,Display,TEXT("PAIR guest sees wave %d twist %d job %d %d/%d left %d finale %d vote %d offer %d boons %d loads %d cash %d asked %d page %d far shop %d"),S->Wave,S->Twist,S->Job,S->JobDone,S->JobNeed,S->HordeRemaining,S->Finale,S->Vote,P->BoonOffer,P->Boons,P->Loads,P->Cash,Lit::Asked(P),P->Menu,int32(!S->Armory.IsZero()||!S->Clinic.IsZero()));}
  if(P->BoonOffer&&!Picked&&P->Menu==3){Picked=true;P->Use(201,FRotator::ZeroRotator);}if(P->Cash==40000&&P->AtCrate()==1&&!Bought&&!P->BoonOffer){Bought=true;P->Use(BuyCode(28),FRotator::ZeroRotator);}
  if(Lit::Asked(P)==2&&!Voted){Voted=true;P->Use(206,FRotator::ZeroRotator);}return;}
 ARunner* A=nullptr;for(TActorIterator<ARunner> R(P->GetWorld());R;++R)if(*R!=P&&R->GetController())A=*R;if(!A||Step<0)return;P->Immunity=A->Immunity=9;
 const auto Ok=[&](const TCHAR* What,bool Good,double Got){Bad+=!Good;UE_LOG(LogTemp,Display,TEXT("PAIR %s %s, %.1f"),Good?TEXT("PASS"):TEXT("FAIL"),What,Got);};const auto Go=[&](int32 To){Step=To;At=0;};
 static int32 Card=0;
 switch(Step){
 case 0:S->Clock=60;if(At>7){S->Wave=14;S->Seed=0;S->Phase=1;Go(1);}break;
 case 1:if(At<3)return;Ok(TEXT("a round for two has 1.6 times as many"),S->HordeTarget()==HordeSize(14,16,S->Difficulty,true,false)*(S->Twist&TwistSwarm?3:2)/2,S->HordeTarget());Ok(TEXT("it has a twist and a job"),S->Twist&&S->Job,S->Twist);OfferBoons(S,A);Card=A->BoonOffer>>5&31;Go(2);break;
 case 2:if(At<4)return;Ok(TEXT("the guest got the card it chose"),!A->BoonOffer&&BoonOf(A,Card-1)==1,A->Boons);for(TActorIterator<AHollow> Z(P->GetWorld());Z;++Z)Z->Destroy();S->Phase=0;S->Clock=600;A->Cash=40000;A->SetActorLocation(Bench+FVector(0,0,150),false,nullptr,ETeleportType::TeleportPhysics);Go(3);break;
 case 3:S->Clock=600;if(At<6)return;Ok(TEXT("the guest paid for luggage"),(A->Loads&15)==1,A->Cash);Go(4);break;
 case 4:S->Towns=FinaleTowns;S->Wave=21;S->LineCleared();Ok(TEXT("the line is won"),S->Finale==2,S->Finale);P->Use(206,FRotator::ZeroRotator);Go(5);break;
 case 5:if(At<5)return;Ok(TEXT("both votes were counted and they ride on"),S->Vote==1&&S->Phase==0,S->JobDone);Go(6);break;
 case 6:if(At<1)return;S->Towns=FinaleTowns+1;S->Clock=600;A->Rank=4;A->Cash=77000;A->SetActorLocation(Bench+FVector(0,0,150),false,nullptr,ETeleportType::TeleportPhysics);A->ForceNetUpdate();S->ForceNetUpdate();Go(7);break;
 case 7:if(At<5)return;Ok(TEXT("the guest bought damage past rank four"),A->Rank==5&&A->Cash==57000,A->Cash);UE_LOG(LogTemp,Display,TEXT("PAIR TEST done, %d failed"),Bad);Step=-1;break;
 }
}
// -TestNew on a host (with -LitLocalHost) and on a guest: perks, a gun upgrade, a drop and a boss, all seen from the guest's side.
static void CoopTest(ARunner* P,AField* S,float D){
 static int32 Step=0,Bad=0,Mark=0;static float At=0,Time=0,Fast=0;static bool Boss=false,Hurry=false;Time+=D;At+=D;
 const auto Ok=[&](const TCHAR* What,bool Good,double Got){Bad+=!Good;UE_LOG(LogTemp,Display,TEXT("NEW %s %s, %.1f"),Good?TEXT("PASS"):TEXT("FAIL"),What,Got);};
 const auto Go=[&](int32 To){Step=To;At=0;};
 if(!P->HasAuthority()){
  const auto Z=S->Chief.Get();Boss|=Z&&Z->Health>0&&Z->Full>0;Hurry|=S->Fury>0;
  P->AutoFire=P->Has(QuickFeet)&&P->Modded(2)&&S->Wave<5&&P->Tool==2;
  if(At>1){At=0;UE_LOG(LogTemp,Display,TEXT("NEW guest sees perks %d mods %d clip %d life %d boss %d fury %d news %d xp %lld level %d pistol %d speed %.0f"),P->Perks,P->Mods,P->Clip,P->Life,int32(Boss),int32(Hurry),News().Kind,Lit::CareerGained(),P->Level,P->Sidearm,P->GetVelocity().Size2D());}
  return;
 }
 ARunner* A=nullptr;for(TActorIterator<ARunner> R(P->GetWorld());R;++R)if(*R!=P&&R->GetController())A=*R;if(!A||Step<0)return;
 P->Immunity=9;if(Step!=3)A->Immunity=9;const float Run=A->GetVelocity().Size2D();
 switch(Step){
 case 0:S->Clock=60;if(At<6)return;Go(1);Fast=0;break;
 case 1:S->Clock=60;Fast=FMath::Max(Fast,Run);if(At<3)return;Mark=int32(Fast);Fast=0;A->Perks|=QuickFeet|SecondWind;A->Mods|=4;A->ApplyGait(A->GaitMode);A->Tool=2;A->Rounds[2]=A->Clip=A->Holds(2);A->Shots=0;A->ForceNetUpdate();Go(2);break;
 case 2:S->Clock=60;if(At>.6f)Fast=FMath::Max(Fast,Run);if(At<3)return;Ok(TEXT("quick feet carry a guest"),Fast>Mark*1.08&&Fast<Mark*1.17,Fast/FMath::Max(1,Mark));Ok(TEXT("a guest empties 18 rounds"),A->Shots>=17&&A->Shots<=19,A->Shots);Go(3);break;
 case 3:S->Clock=60;A->Immunity=0;A->Hurt(1000,P->GetActorLocation());Ok(TEXT("second wind saves a guest"),A->Life==40&&!A->Has(SecondWind),A->Life);A->Immunity=9;Go(4);break;
 case 4:S->Clock=60;if(At<1.5f)return;if(auto Q=LeaveDrop(S,A->GetActorLocation(),DoubleDamage)){Go(5);}else if(At>12){Ok(TEXT("a drop by the guest"),false,0);Go(6);}break;
 case 5:S->Clock=60;if(S->Fury<=0&&At<4)return;Ok(TEXT("a guest takes a drop"),S->Fury>0,S->Fury);Go(6);break;
 case 6:S->Marathon=true;S->Wave=4;S->Phase=0;S->Next();S->BossIn=.5f;Go(7);break;
 case 7:if(!S->Chief&&At<14)return;Ok(TEXT("a boss for two"),S->Chief&&S->Chief->Full==(S->District==4?10560:14080),S->Chief?S->Chief->Full:0);Go(S->Chief?8:9);break;
 case 8:if(At<5)return;Mark=A->Cash;if(auto Z=S->Chief.Get())Z->Hit(Z->Health+1,FVector::ForwardVector);Ok(TEXT("a boss pays the guest"),A->Cash-Mark>=3000,A->Cash-Mark);Go(9);break;
 case 9:if(At<3)return;UE_LOG(LogTemp,Display,TEXT("NEW TEST done, %d failed"),Bad);Step=-1;break;
 }
}
// Steps for -LitRun in a district, alone: "open" looks the clearest way, "pose kind distance [boss move]" puts an infected there,
// "give perks mods cash", "gun slot", "drop kind distance", "fury seconds" and "clear".
struct FStage {static void Set(AHollow* Z,ARunner* P,int32 Move){Z->Prey=P;Z->TrickCool=.1f;Z->NextMove=Move;}};
#ifdef BREAK_LINKED
static bool BreakCue(ARunner* P,AField* S,const FString& Verb,const FString& Value);
#endif
static bool StageCue(ARunner* P,AField* S,const FString& Verb,const FString& Value){
 if(!P->HasAuthority()||P->GetNetMode()!=NM_Standalone||S->District<0)return false;
 TArray<FString> V;Value.ParseIntoArrayWS(V);const auto N=[&](int32 i){return V.IsValidIndex(i)?FCString::Atoi(*V[i]):0;};const FVector Eyes=P->Eye->GetComponentLocation();
 const auto Ahead=[&](double Far){FVector Q=P->GetActorLocation()+FRotator(0,P->GetControlRotation().Yaw,0).Vector()*Far;FHitResult H;if(P->GetWorld()->LineTraceSingleByObjectType(H,Q+FVector(0,0,120),Q-FVector(0,0,500),FCollisionObjectQueryParams(ECC_WorldStatic)))Q=H.ImpactPoint;return Q;};
 static bool Ours=false;P->Immunity=600;if(Verb==TEXT("clock"))Ours=true;if(!Ours)S->Clock=600; // once a step has set the clock, it runs
#ifdef BREAK_LINKED
 if(BreakCue(P,S,Verb,Value))return true;
#endif
 if(Verb==TEXT("open")){double Best=0,Yaw=0;for(int32 i=0;i<36;i++){FHitResult H;const FVector To=Eyes-FVector(0,0,40)+FRotator(0,i*10.,0).Vector()*2200;const double G=P->GetWorld()->SweepSingleByObjectType(H,Eyes-FVector(0,0,40),To,FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(35))?H.Distance:2200;if(G>Best){Best=G;Yaw=i*10.;}}P->GetController()->SetControlRotation(FRotator(-4,Yaw,0));UE_LOG(LogTemp,Display,TEXT("STAGE open %.0f at %.0f"),Best,Yaw);return true;}
 if(Verb==TEXT("pose")){auto Z=S->Spawn(Ahead(N(1)),N(0),Hunting,true);if(Z){FStage::Set(Z,P,N(2));Z->SetActorRotation((P->GetActorLocation()-Z->GetActorLocation()).GetSafeNormal2D().Rotation());if(N(0)==Titan){if(N(3)>0){Z->Variation=int32(N(3));Z->Make();}Z->Full=Z->Health=8800;S->Chief=Z;S->Wave=5;S->Phase=1;}}return true;}
 if(Verb==TEXT("give")){P->Perks=N(0);P->Mods=N(1);P->Cash=N(2);P->ApplyGait(P->GaitMode);return true;}
 if(Verb==TEXT("gun")){P->Owned|=61;P->Shells=P->Carbine=P->Cells=200;P->Tool=N(0);P->Clip=P->Rounds[N(0)]=P->Holds(N(0));P->ReloadTime=0;return true;}
 if(Verb==TEXT("drop")){LeaveDrop(S,Ahead(N(1))+FVector(0,0,40),N(0));return true;}
 if(Verb==TEXT("goto")){P->SetActorLocation(FVector(N(0),N(1),N(2)+92),false,nullptr,ETeleportType::TeleportPhysics);P->GetController()->SetControlRotation(FRotator(N(4),N(3),0));return true;}
 // "hold W" and "free W" press real keys; "where" writes down position, speed, stance and how far the gun is up.
 if(Verb==TEXT("hold")||Verb==TEXT("free")){if(auto PC=Cast<APlayerController>(P->GetController())){const bool Down=Verb==TEXT("hold");PC->InputKey(FInputKeyEventArgs::CreateSimulated(FKey(*Value),Down?IE_Pressed:IE_Released,Down?1.f:0.f));}return true;}
 if(Verb==TEXT("where")){const FVector Q=P->GetActorLocation();UE_LOG(LogTemp,Display,TEXT("STAGE where %s at %.0f %.0f feet %.0f speed %.0f crouched %d gun up %.2f clip %d since shot %.2f, cover %.1f rain %d"),*Value,Q.X,Q.Y,Q.Z-P->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),P->GetVelocity().Size2D(),P->bIsCrouched?1:0,P->Brought,P->Clip,P->SinceShot,S->Air?S->Air->CoverGoal:0.f,S->Air&&S->Air->Falling.IsValid()&&S->Air->Falling->IsVisible()?1:0);return true;}
 if(Verb==TEXT("fear")){Dread().Forced=N(0);return true;} // -1 gives it back
 if(Verb==TEXT("hurt")){P->Hurt(N(0),P->GetActorLocation()+FVector(300,0,0));return true;}
 if(Verb==TEXT("fury")){S->Fury=N(0);return true;}
 if(Verb==TEXT("fire")){P->AutoFire=N(0)!=0;return true;}
 if(Verb==TEXT("crate")){P->SetActorLocation(P->GetActorLocation()+(Bench-P->GetActorLocation()).GetClampedToMaxSize2D(140)*FVector(1,1,0),false,nullptr,ETeleportType::TeleportPhysics);return true;}
 // "depot" goes there, "clock n" sets the seconds left before the next wave.
 if(Verb==TEXT("depot")){P->SetActorLocation(P->GetActorLocation()+(S->Depot-P->GetActorLocation()).GetClampedToMaxSize2D(FMath::Max(0.,FVector::Dist2D(S->Depot,P->GetActorLocation())-130))*FVector(1,1,0)+FVector(0,0,S->Depot.Z+92-P->GetActorLocation().Z),false,nullptr,ETeleportType::TeleportPhysics);return true;}
 if(Verb==TEXT("clock")){S->Clock=N(0);return true;}
 // "night twist|job|boon|finale|lap|loads|ranks n" sets one thing of the long night and shows it.
 if(Verb==TEXT("night")){const FString K=V.Num()?V[0]:FString();const int32 A=N(1);
  if(K==TEXT("twist"))S->Twist=A;else if(K==TEXT("job")){S->Job=uint8(A);S->JobNeed=N(2);S->JobDone=N(3);S->JobLeft=N(4);S->Phase=1;}else if(K==TEXT("boon"))OfferBoons(S,P);else if(K==TEXT("last")){S->Towns=FinaleTowns;S->Wave=20;S->Seed=0;S->Phase=0;S->Clock=2;}else if(K==TEXT("wave")){S->Wave=A;S->Phase=N(2);Long(S).Wave=A;S->Seed=N(3);}
  else if(K==TEXT("finale")){S->Finale=uint8(A);S->JobDone=N(2);S->JobLeft=40;S->Phase=A==1;}else if(K==TEXT("loads"))P->Loads=A;else if(K==TEXT("ranks"))P->PerkRanks=A;else if(K==TEXT("boons"))P->Boons=A;else if(K==TEXT("elite")){for(TActorIterator<AHollow> Z(P->GetWorld());Z;++Z)if(!Z->Elite)Z->Elite=uint8(A);}else if(K==TEXT("won")){S->Towns=FinaleTowns;S->Wave=21;S->LineCleared();}else if(K==TEXT("call")){S->Phase=0;S->Wave=FMath::Max(3,S->Wave/3*3);S->LineCleared();}return true;}
 if(Verb==TEXT("clear")){TArray<AHollow*> Old;for(TActorIterator<AHollow> Z(P->GetWorld());Z;++Z)Old.Add(*Z);for(auto Z:Old)Z->Destroy();S->ClearHazards();S->Chief=nullptr;S->Phase=0;return true;}
 return false;
}
