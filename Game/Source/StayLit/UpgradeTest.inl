// -UpgradeTest: buys, fires and picks up everything in Upgrades.inl once and logs what happened. Included by Ward.cpp.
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
  UE_LOG(LogTemp,Display,TEXT("UPGRADE TEST begins"));S->Bonus=S->Fury=0;P->Perks=P->Mods=P->Rank=0;P->Owned=5;P->Tool=2;P->Clip=12;P->Life=100;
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
  auto R=Fallen.Get();Check(TEXT("field medic revives in half the time, to full health"),R?R->Life:-1,100);P->Helping=false;if(R){auto C=R->GetController();R->Destroy();if(C)C->Destroy();}
  P->Cash=Was.Cash;P->Perks=Was.Perks;P->Mods=Was.Mods;P->Owned=Was.Owned;P->Rank=Was.Rank;P->Life=Was.Life;P->Tool=Was.Tool;P->Clip=Was.Clip;P->Shells=Was.Shells;P->Carbine=Was.Carbine;P->Cells=Was.Cells;P->Rounds=Was.Rounds;P->ReloadTime=P->Heat=P->Burnt=0;P->Immunity=0;P->ApplyGait(0);
  ClearDrops(S);S->Bonus=Was.Bonus;S->Fury=Was.Fury;S->Phase=Was.Phase;S->Clock=Was.Clock;S->DropsLeft=0;Step=-1;UE_LOG(LogTemp,Display,TEXT("UPGRADE TEST done, %d checks, %d failed"),Count,Bad);break;}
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
static bool StageCue(ARunner* P,AField* S,const FString& Verb,const FString& Value){
 if(!P->HasAuthority()||P->GetNetMode()!=NM_Standalone||S->District<0)return false;
 TArray<FString> V;Value.ParseIntoArrayWS(V);const auto N=[&](int32 i){return V.IsValidIndex(i)?FCString::Atoi(*V[i]):0;};const FVector Eyes=P->Eye->GetComponentLocation();
 const auto Ahead=[&](double Far){FVector Q=P->GetActorLocation()+FRotator(0,P->GetControlRotation().Yaw,0).Vector()*Far;FHitResult H;if(P->GetWorld()->LineTraceSingleByObjectType(H,Q+FVector(0,0,120),Q-FVector(0,0,500),FCollisionObjectQueryParams(ECC_WorldStatic)))Q=H.ImpactPoint;return Q;};
 P->Immunity=600;S->Clock=600;
 if(Verb==TEXT("open")){double Best=0,Yaw=0;for(int32 i=0;i<36;i++){FHitResult H;const FVector To=Eyes-FVector(0,0,40)+FRotator(0,i*10.,0).Vector()*2200;const double G=P->GetWorld()->SweepSingleByObjectType(H,Eyes-FVector(0,0,40),To,FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(35))?H.Distance:2200;if(G>Best){Best=G;Yaw=i*10.;}}P->GetController()->SetControlRotation(FRotator(-4,Yaw,0));UE_LOG(LogTemp,Display,TEXT("STAGE open %.0f at %.0f"),Best,Yaw);return true;}
 if(Verb==TEXT("pose")){auto Z=S->Spawn(Ahead(N(1)),N(0),Hunting,true);if(Z){FStage::Set(Z,P,N(2));Z->SetActorRotation((P->GetActorLocation()-Z->GetActorLocation()).GetSafeNormal2D().Rotation());if(N(0)==Titan){Z->Full=Z->Health=8800;S->Chief=Z;S->Wave=5;S->Phase=1;}}return true;}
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
 if(Verb==TEXT("clear")){TArray<AHollow*> Old;for(TActorIterator<AHollow> Z(P->GetWorld());Z;++Z)Old.Add(*Z);for(auto Z:Old)Z->Destroy();S->ClearHazards();S->Chief=nullptr;S->Phase=0;return true;}
 return false;
}
