// Transit: the rules of the night line. Included by Ward.cpp after Train.inl.
//
// Three waves at a stop, the third with a boss. Then the train is called: whoever is inside when the doors shut
// goes on to the next town, which is built during the ride. The wave count, guns, cash and perks carry on.
static constexpr float BoardFor=60,RestFor=40;
// What this town's crate sells. Health and ammunition for guns already owned can be had everywhere.
static bool Stocked(const ARunner* P,int32 Which){
 const auto S=P?P->GetWorld()->GetGameState<AField>():nullptr;if(!S||!S->Transit)return Which<16;
 if(Which==0||(Which==1&&P->Owned&8)||(Which==2&&P->Owned&32)||(Which==3&&P->Owned&16))return true;
 static const uint32 Harrow=1<<1|1<<13|1<<17|1<<5|1<<10,Blackridge=1<<2|1<<12|1<<16|1<<6|1<<9|15u<<20,Pinewood=1<<14|1<<18|1<<4|1<<7|1<<11,Skybreak=1<<3|1<<15|1<<19|1<<8|1<<4;
 return ((S->District==4?Harrow:S->District==6?Blackridge:S->District==5?Pinewood:Skybreak)>>Which&1)!=0;
}
// 16-19 rebuild a gun one step stronger, dearer every time. 20-23 are the pistols.
static constexpr int32 ForgeSlot[]={2,3,5,4};
static float Forged(const ARunner* P,int32 Slot){return 1+.35f*P->Tier(Slot);}
static FOffer LineOffer(const ARunner* P,int32 Which){
 if(Which>=16&&Which<20){
  static const TCHAR* const N[]={TEXT("pistol"),TEXT("shotgun"),TEXT("rifle"),TEXT("ray gun")};static const float From[]={2000,2500,3500,8000};const int32 i=Which-16,Slot=ForgeSlot[i],T=P->Tier(Slot);if(T>=15)return {FString::Printf(TEXT("The %s cannot get any stronger"),N[i]),0,false};
  return {FString::Printf(TEXT("Rebuild the %s: Mk %d, +%d%% damage"),N[i],T+2,35*(T+1)),FMath::RoundToInt(From[i]*FMath::Pow(1.55f,float(T))/250)*250,(P->Owned&(1<<Slot))!=0};}
 if(Which>=20&&Which<24){const int32 i=Which-20;static const int32 Price[]={1000,1500,2500,2500};const auto& Q=SidearmOf(i);if(P->Sidearm==i)return {FString(Q.Name)+TEXT(" in hand"),0,false};const bool Mine=(P->Sidearms>>i&1)!=0;return {Mine?FString(Q.Name)+TEXT(": take it back"):FString(Q.Name),Mine?0:Price[i],true};}
 return {FString(),0,false};
}
static void LineBuy(ARunner* P,int32 Which){
 const FOffer O=LineOffer(P,Which);if(!Stocked(P,Which)||!O.Open||P->Cash<O.Price)return;P->Cash-=O.Price;P->FeatMark(Lit::MSpent|Lit::MUpgrade);
 if(Which<20){const int32 Slot=ForgeSlot[Which-16];P->Forge+=1<<(Slot*4);if(Slot!=2){int32& Stock=*P->Spare(Slot);Stock=P->Carries(Slot);}P->Rounds[P->Tool]=P->Clip;P->Rounds[Slot]=P->Holds(Slot);if(P->Tool==Slot){P->Clip=P->Holds(Slot);P->ReloadTime=0;}}
 else{P->Sidearms|=1<<P->Sidearm|1<<(Which-20);P->Sidearm=uint8(Which-20);P->Rounds[P->Tool]=P->Clip;P->Tool=2;P->ReloadTime=0;P->Clip=P->Rounds[2]=P->Holds(2);}
 UE_LOG(LogTemp,Display,TEXT("LINE sold %s for %d to %s"),*O.Name,O.Price,*P->DisplayName);
}
bool AField::LineBusy() const{return Transit&&(LineCue>0||(Train&&(Train->Run==1||Train->Run==2||Train->Run==3||Train->Run==5||Train->Riders.Num())));}
// The boss is down and the wave is over: send for the train.
void AField::LineCleared(){LineCue=1;LineSaid=0;Phase=0;Clock=30;UE_LOG(LogTemp,Display,TEXT("LINE stop %d cleared after wave %d"),District,Wave);}
void AField::StepLine(float D){
 if(!HasAuthority()||District<3)return;if(!Train){FActorSpawnParameters How;How.Owner=this;Train=GetWorld()->SpawnActor<ATrain>(FVector::ZeroVector,FRotator::ZeroRotator,How);}
 if(!Transit||!Train)return;auto& T=*Train;const float A=T.Age();const bool Final=T.Wait>45; // Final: these doors close for the ride, not after it
 static const bool Quick=FParse::Param(FCommandLine::Get(),TEXT("LineTest"));if(Quick&&!LineCue&&!T.Run&&Phase<=1){for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)Z->Destroy();BossDue=false;Chief=nullptr;if((LineSaid+=D)>4){Wave=(Wave/3+1)*3;LineCleared();}else{Phase=0;Clock=30;}return;}
 // -LineAuto: the test rides along by itself.
 static const bool Auto=FParse::Param(FCommandLine::Get(),TEXT("LineAuto"));if(Auto)for(TActorIterator<ARunner> R(GetWorld());R;++R){R->Life=100;R->Immunity=9;}
 if(Auto&&T.Part()==ERun::Open)for(TActorIterator<ARunner> R(GetWorld());R;++R){R->Life=100;const bool Aboard=T.Inside(R->GetActorLocation());if(Final&&A>6&&!Aboard){T.Seat(*R);static float Side=0;FParse::Value(FCommandLine::Get(),TEXT("LineYaw="),Side);if(auto PC=R->GetController();PC&&Side!=0)PC->SetControlRotation(FRotator(-4,T.Car[1]->GetComponentRotation().Yaw+Side,0));}if(!Final&&A>4&&Aboard){const FVector P=StopFrame(T.From).TransformPosition(FVector(0,StopOf(T.From).Side*270,96));R->SetActorLocation(P,false,nullptr,ETeleportType::TeleportPhysics);}}
 int32 Up=0,In=0;for(TActorIterator<ARunner> P(GetWorld());P;++P)if(P->GetController()&&P->Life>0){Up++;In+=T.Inside(P->GetActorLocation());}
 const auto Out=[&](ARunner* R){const auto& Q=StopOf(T.From);const FVector P=StopFrame(T.From).TransformPosition(FVector(FMath::FRandRange(-1700.f,1700.f),Q.Side*270,96));R->GetCharacterMovement()->StopMovementImmediately();R->SetActorLocation(P,false,nullptr,ETeleportType::TeleportPhysics);};
 // The pack that runs for it as the doors shut, the ones in the tunnel, and those that follow the train in.
 const auto Rush=[&](int32 Bit,int32 Part){if(!(Rushed&Bit)){Rushed|=Bit;Chasers(Part);}};
 if(T.Part()==ERun::Open)Rushed=0;else if(Final&&T.Part()==ERun::Closing&&A>1.2f&&In)Rush(1,0);else if(T.Part()==ERun::Tunnel&&A>T.Wait-7&&Constructed==T.To)Rush(2,1);else if(T.Part()==ERun::Coming&&T.From!=T.To&&A>.6f)Rush(4,2);
 if(LineBusy())Clock=FMath::Max(Clock,20.f);
 switch(T.Part()){
 case ERun::Away:if(LineCue==1&&(LineSaid+=D)>2.5f){LineCue=2;T.Call(District,District,T.Way);}break;
 case ERun::Coming:{const bool Riding=T.From!=T.To;if(A>(Riding?0:LineLead)+HaulTime(T.To,T.Way>0?-1:1)+.4f){T.From=T.To;T.Wait=Riding?RestFor:BoardFor;LineSaid=0;LineCue=Riding?0:2;T.Riders.Reset();T.Go(ERun::Open);}break;}
 case ERun::Open:
  T.Aboard=In;LineSaid=Final?(Up&&In==Up&&A>4?LineSaid+D:0):(!In&&A>5?LineSaid+D:0);
  if(LineSaid>(Final?2.5f:3.f)||A>=T.Wait){if(!Final)for(TActorIterator<ARunner> R(GetWorld());R;++R)if(T.Inside(R->GetActorLocation()))Out(*R);T.Go(ERun::Closing);break;}
  // Something always follows the noise. It must feel like running, not like shopping.
  if(Final&&(Trickle-=D)<0){Trickle=FMath::FRandRange(1.6f,3.2f)/FMath::Max(1.f,Up*.6f);int32 Alive=0;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)Alive+=Z->Health>0;TArray<ARunner*> Who;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->GetController()&&!T.Inside(R->GetActorLocation()))Who.Add(*R);
   FVector P;if(Alive<14&&Who.Num()){auto Q=Who[FMath::RandHelper(Who.Num())];if(FindSpawn(Q->GetActorLocation(),Closest(),Closest()*1.8,-1,P))if(auto Z=Spawn(P,PickKind(false),Hunting,false))Z->SetActorRotation((Q->GetActorLocation()-P).Rotation());}}
  break;
 case ERun::Closing:
  if(A<3.3f)break;
  if(Final)for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController()&&T.Inside(R->GetActorLocation()))T.Riders.Add(*R);
  if(T.Riders.Num()){for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController()&&!T.Riders.Contains(*R)){ // the others hauled them in through the last door, and lost some of their cash on the way
   if(R->Life<=0)R->Stand(40,3);const int32 Lost=R->Cash/4;R->Cash-=Lost;T.Seat(*R);T.Riders.Add(*R);R->Note(NoteDragged,Lost);UE_LOG(LogTemp,Display,TEXT("LINE %s dragged aboard, $%d lost"),*R->DisplayName,Lost);}}
  else if(!Final)for(TActorIterator<ARunner> R(GetWorld());R;++R)if(T.Inside(R->GetActorLocation()))Out(*R);
  T.Go(ERun::Leaving);break;
 case ERun::Leaving:if(A<HaulTime(T.From,T.Way)+1)break;
  if(T.Riders.Num()){T.Go(ERun::Tunnel);break;}
  if(Final){LineCue=0;Clock=20;UE_LOG(LogTemp,Display,TEXT("LINE nobody was aboard"));}T.Go(ERun::Away);break;
 case ERun::Tunnel:{
  T.Riders.Remove(nullptr);if(A>9&&District!=T.To){ChangeTown(T.To);break;}
  bool Ready=Constructed==T.To;for(auto& Q:T.Riders)if(auto R=Q.Get())Ready&=!R->GetController()||R->IsLocallyControlled()||R->Built==District;
  if(!Ready&&A>T.Wait-7&&A<100){T.Wait+=3;T.ForceNetUpdate();}
  if(A>=T.Wait){T.Trips++;T.Go(ERun::Coming);}break;}
 }
}
// The old town goes, the next one is put up around a train that is nowhere near either.
void AField::ChangeTown(int32 Which){
 TArray<AHollow*> Old;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Ride!=2)Old.Add(*Z);for(auto Z:Old)Z->Destroy();
 StuckReport();Owed.Reset();ClearHazards();ClearDrops(this);Chief=nullptr;BossDue=false;BossIn=0;BossTries=ChiefHealth=ChiefFull=0;Extra=0;Looted=0;PulseLeft=0;Heat=Relax=0;Seed=0;HordeRemaining=0;
 Towns++;District=Which;Phase=0;Clock=30;OnDistrict();ForceNetUpdate();
}
// Every part that goes makes the engine search the whole list of those still there, so a town of twelve thousand parts
// would stop the picture for seconds. The plain ones go a few milliseconds at a time while the train is in the tunnel.
bool AField::Demolish(){
 {const double Began=FPlatformTime::Seconds();static double Spent=0;static int32 Gone=0;TInlineComponentArray<UPrimitiveComponent*> Plain(this);if(!Gone&&Plain.Num())Spent=0;Loose.Reset();Swings.Reset();
  for(int32 i=Plain.Num()-1;i>=0;i--)if(auto C=Plain[i];IsValid(C)&&C!=GetRootComponent()&&(C->IsA<UShapeComponent>()||C->IsA<UStaticMeshComponent>())){C->SetGenerateOverlapEvents(false);C->DestroyComponent();Gone++;if(FPlatformTime::Seconds()-Began>.008){Spent+=FPlatformTime::Seconds()-Began;return false;}}
  if(Gone)UE_LOG(LogTemp,Display,TEXT("LINE %d plain parts went in slices, %.2fs"),Gone,Spent+FPlatformTime::Seconds()-Began);Gone=0;}
 const double Start=FPlatformTime::Seconds();if(Air.IsValid())Air->Hush();if(!Hosting())Dread().Hush();TInlineComponentArray<USceneComponent*> All(this);int32 N=0;
 for(auto C:All)if(IsValid(C)&&C!=GetRootComponent()&&!C->IsA<UAudioComponent>()){C->DestroyComponent();N++;}
 Loose.Reset();Swings.Reset();TownNav.Reset();Constructed=-1;Swapping=true;if(!Hosting()){Sheet()=FSheet();if(auto F=AGunFX::Get(this))F->Wipe();}
 UE_LOG(LogTemp,Display,TEXT("LINE town taken down, %d parts in %.2fs"),N,FPlatformTime::Seconds()-Start);return true;
}
