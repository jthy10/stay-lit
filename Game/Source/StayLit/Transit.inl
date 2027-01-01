// Transit: the rules of the night line. Included by Ward.cpp after Train.inl.
//
// Three waves at a stop, the third with a boss. Then the train is called: whoever is inside when the doors shut
// goes on to the next town, which is built during the ride. The wave count, guns, cash and perks carry on.
static constexpr float BoardFor=30,RestFor=40; // ATrain::Rest() tells them apart
static void StoryCross(AField* S);static bool NightCleared(AField* S);static void StepNight(AField* S,float D);static void NightLeft(AField* S);static bool LuckBusy(const ARunner* P);static void LuckOpen(ARunner* P);
// Past the last stand every crate and both far shops go on selling damage.
static bool Endless(const ARunner* P){const auto S=P&&P->GetWorld()?P->GetWorld()->GetGameState<AField>():nullptr;return S&&S->Transit&&(S->Wave>21||S->Towns>FinaleTowns);}
// What this town's crate sells. Health and ammunition for guns already owned can be had everywhere.
static bool TownStock(const ARunner* P,int32 Which){
 const auto S=P?P->GetWorld()->GetGameState<AField>():nullptr;if(S&&S->InStory())return StoryStock(P,Which);if(!S||!S->Transit)return Which<16;if(Which==28||(Which==4&&Endless(P)))return true;
 if(Which==0||(Which==1&&P->Owned&8)||(Which==2&&P->Owned&32)||(Which==3&&P->Owned&16))return true;
 static const uint32 Harrow=1<<1|1<<13|1<<17|1<<5|1<<10|1<<25,Rockledge=1<<2|1<<12|1<<16|1<<6|1<<9|15u<<20|1<<27,Pinewood=1<<14|1<<18|1<<4|1<<7|1<<11|1<<24,Skybreak=1<<3|1<<15|1<<19|1<<8|1<<4|1<<26;
 return ((S->District==4?Harrow:S->District==6?Rockledge:S->District==5?Pinewood:Skybreak)>>Which&1)!=0;
}
// The shops at the far end of a town sell their whole kind, whatever the town and the mode: that is what the walk is for.
static bool Stocked(const ARunner* P,int32 Which){
 if(const auto S=P?P->GetWorld()->GetGameState<AField>():nullptr;S&&S->InStory())return StoryStock(P,Which);const int32 Shop=P?P->AtCrate():0;if(Shop==3)return (Which>=1&&Which<=4)||(Which>=12&&Which<=28);if(Shop==4)return Which==0||(Which==4&&Endless(P))||(Which>=5&&Which<=11)||Which==28;return TownStock(P,Which);
}
// Ranks of a perk past the first are for the line and for the far shops.
static bool Deeper(const ARunner* P){const auto S=P->GetWorld()->GetGameState<AField>();return (S&&(S->Transit||S->InStory()))||P->AtCrate()>=3;}
// ---- what never runs out. Also read by -EconomyTest.
static int32 PerkPrice(int32 i,int32 Rank){static const float Base[]={3500,5000,4000,4000,3000,3500,4500},Up[]={0,1,1.5f,2.5f,4,6.5f};return FMath::RoundToInt(Base[i]*Up[FMath::Clamp(Rank,1,5)]/250)*250;}
static int32 ForgePrice(int32 i,int32 Tier){static const float From[]={2000,2500,3500,8000};return FMath::RoundToInt(From[i]*FMath::Pow(1.55f,float(Tier))/250)*250;}
static int32 LoadPrice(int32 Tier){static const int32 K[]={0,15000,30000,60000};return K[FMath::Clamp(Tier,1,3)];}
static int32 LuckPrice(int32 Opened){return FMath::RoundToInt(950*FMath::Pow(1.6f,float(Opened))/50)*50;} // dearer with each one opened in the same round
static const TCHAR* const LoadNames[]={TEXT("Plain"),TEXT("Fire"),TEXT("Shock"),TEXT("Frost"),TEXT("Blast")};static const TCHAR* const SlotNames[]={TEXT("pickaxe"),TEXT(""),TEXT("pistol"),TEXT("shotgun"),TEXT("ray gun"),TEXT("rifle")};
// Seconds until this shop shuts or the train takes everyone away from it; 999 while neither is coming. The depot shuts as the next wave begins.
static float ShopLeft(const ARunner* P){
 const auto S=P&&P->GetWorld()?P->GetWorld()->GetGameState<AField>():nullptr;if(!S)return 999;const Lit::FLine L=Lit::LineOf(P);
 if(L.Cleared)return L.Part==int32(ERun::Open)?L.Left:L.Part==int32(ERun::Closing)?0.f:L.Eta+BoardFor;return P->AtCrate()==2&&S->Phase==0?FMath::Max(0.f,S->Clock):999.f;
}
// The suitcase takes two seconds to open, and then there has to be time to read what was in it. The server is a second kinder, for the way there.
static constexpr float LuckNeeds=4;
static bool LuckLate(const ARunner* P){return ShopLeft(P)<(P->HasAuthority()&&!P->IsLocallyControlled()?LuckNeeds-1:LuckNeeds);}
// 16-19 rebuild a gun one step stronger, dearer every time. 20-23 are the pistols.
static constexpr int32 ForgeSlot[]={2,3,5,4};
static float Forged(const ARunner* P,int32 Slot){return 1+.35f*P->Tier(Slot);}
static FOffer LineOffer(const ARunner* P,int32 Which){
 if(Which>=16&&Which<20){
  static const TCHAR* const N[]={TEXT("pistol"),TEXT("shotgun"),TEXT("rifle"),TEXT("ray gun")};const int32 i=Which-16,Slot=ForgeSlot[i],T=P->Tier(Slot);if(T>=15)return {FString::Printf(TEXT("The %s cannot get any stronger"),N[i]),0,false};
  return {FString::Printf(TEXT("Rebuild the %s: Mk %d, +%d%% damage"),N[i],T+2,35*(T+1)),ForgePrice(i,T),(P->Owned&(1<<Slot))!=0};}
 if(Which>=20&&Which<24){const int32 i=Which-20;static const int32 Price[]={1000,1500,2500,2500};const auto& Q=SidearmOf(i);if(P->Sidearm==i)return {FString(Q.Name)+TEXT(" in hand"),0,false};const bool Mine=(P->Sidearms>>i&1)!=0;return {Mine?FString(Q.Name)+TEXT(": take it back"):FString(Q.Name),Mine?0:Price[i],true};}
 // Special rounds go into the gun in hand. Another kind takes over the strength already paid for.
 if(Which>=24&&Which<28){const int32 Kind=Which-23,Slot=P->Tool;if(Slot<2||Slot>5)return {FString(LoadNames[Kind])+TEXT(" rounds: take a gun in hand"),0,false};const int32 Bits=LoadBits(P->Loads,Slot),Tier=LoadTier(Bits);const bool Same=LoadKind(Bits)==Kind;
  if(Same&&Tier>=3)return {FString::Printf(TEXT("%s rounds, as strong as they get"),LoadNames[Kind]),0,false};return {FString::Printf(TEXT("%s rounds %d for the %s"),LoadNames[Kind],Same?Tier+1:FMath::Max(1,Tier),SlotNames[Slot]),LoadPrice(Same?Tier+1:1),true};}
 if(Which==28)return {TEXT("Lost luggage"),LuckPrice(LoadBits(P->Loads,0)),!LuckBusy(P)&&!LuckLate(P)};
 return {FString(),0,false};
}
static void LineBuy(ARunner* P,int32 Which){
 const FOffer O=Offer(P,Which);if(!Stocked(P,Which)||!O.Open||P->Cash<O.Price)return;P->Cash-=O.Price;P->FeatMark(Lit::MSpent|(Which==28?0:Lit::MUpgrade));
 if(Which==28){LuckOpen(P);return;}
 if(Which>=24){const int32 Slot=P->Tool,Bits=LoadBits(P->Loads,Slot),Kind=Which-23,Tier=LoadKind(Bits)==Kind?LoadTier(Bits)+1:FMath::Max(1,LoadTier(Bits));P->Loads=(P->Loads&~(15<<(Slot*4)))|((Kind-1)*3+Tier)<<(Slot*4);if(P->GetController())P->Medal(MedalForge,Slot|Kind<<8);UE_LOG(LogTemp,Display,TEXT("LINE sold %s for %d to %s"),*O.Name,O.Price,*P->DisplayName);return;}
 if(Which<20){const int32 Slot=ForgeSlot[Which-16];P->Forge+=1<<(Slot*4);if(Slot!=2){int32& Stock=*P->Spare(Slot);Stock=P->Carries(Slot);}P->Rounds[P->Tool]=P->Clip;P->Rounds[Slot]=P->Holds(Slot);if(P->Tool==Slot){P->Clip=P->Holds(Slot);P->ReloadTime=0;}}
 else{P->Sidearms|=1<<P->Sidearm|1<<(Which-20);P->Sidearm=uint8(Which-20);P->Rounds[P->Tool]=P->Clip;P->Tool=2;P->ReloadTime=0;P->Clip=P->Rounds[2]=P->Holds(2);}
 UE_LOG(LogTemp,Display,TEXT("LINE sold %s for %d to %s"),*O.Name,O.Price,*P->DisplayName);
}
bool AField::LineBusy() const{return (Transit||InStory())&&(LineCue>0||(Train&&(Train->Run==1||Train->Run==2||Train->Run==3||Train->Run==5||Train->Riders.Num())));}
// How far the platform is on foot from the worst corner of the town and from the survivor who has the longest way, in metres.
static void WalkToTrain(AField* S,float& Corner,float& Crew){
 Corner=Crew=0;if(!S->TownNav.IsValid())return;auto& Nav=*S->TownNav;const auto& Q=StopOf(S->District);const int32 Goal=Nav.Find(StopFrame(S->District).TransformPosition(FVector(0,Q.Side*270,0)),8,120);if(Goal<0)return;
 TArray<uint16> Cost;Nav.Search(Goal,Cost);for(uint16 C:Cost)if(C!=FTownNav::Far)Corner=FMath::Max(Corner,C*FTownNav::Unit*.01f);
 for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(R->Life>0&&R->GetController()){const int32 C=Nav.Find(FeetOf(*R),5);if(C>=0&&Cost[C]!=FTownNav::Far)Crew=FMath::Max(Crew,Cost[C]*FTownNav::Unit*.01f);}
}
static constexpr float CallHeld=26.5f; // while the call goes out, Clock is this plus what is left of it: the only clock the guests can see
// The boss is down and the wave is over: send for the train. The doors stay open for thirty seconds whatever happens, so someone a long way off
// gets the time before that: the call goes out earlier. Five and a half metres a second is a run with corners in it.
void AField::LineCleared(){
 if(NightCleared(this))return;
 float Corner,Crew;WalkToTrain(this,Corner,Crew);const float Have=LineLead+HaulTime(District,-1)+.4f+BoardFor;Trickle=FMath::Clamp(Crew/5.5f+5-Have,2.5f,45.f);
 UE_LOG(LogTemp,Display,TEXT("LINE farthest corner %.0f m, farthest survivor %.0f m, %.0f s until the doors shut after a call of %.1f s"),Corner,Crew,Have+Trickle,Trickle);
 LineCue=1;LineSaid=0;Phase=0;Clock=CallHeld+Trickle;UE_LOG(LogTemp,Display,TEXT("LINE stop %d cleared after wave %d"),District,Wave);}
void AField::StepLine(float D){
 if(!HasAuthority()||District<3)return;if(!Train){FActorSpawnParameters How;How.Owner=this;Train=GetWorld()->SpawnActor<ATrain>(FVector::ZeroVector,FRotator::ZeroRotator,How);}
 StepNight(this,D);if((!Transit&&!InStory())||!Train||Phase>=3)return;const bool Tale_=InStory();auto& T=*Train;const float A=T.Age();const bool Final=T.Wait==BoardFor; // Final: these doors close for the ride, not after it
 static const bool Quick=FParse::Param(FCommandLine::Get(),TEXT("LineTest"));if(Quick&&!LineCue&&!T.Run&&Phase<=1){for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)Z->Destroy();BossDue=false;Chief=nullptr;if((LineSaid+=D)>4){Wave=(Wave/3+1)*3;LineCleared();}else{Phase=0;Clock=30;}return;}
 // -LineAuto: the test rides along by itself.
 static const bool Auto=FParse::Param(FCommandLine::Get(),TEXT("LineAuto"));if(Auto)for(TActorIterator<ARunner> R(GetWorld());R;++R){R->Life=100;R->Immunity=9;}
 if(Auto&&T.Part()==ERun::Open)for(TActorIterator<ARunner> R(GetWorld());R;++R){R->Life=100;const bool Aboard=T.Inside(R->GetActorLocation());if(Final&&A>6&&!Aboard){T.Seat(*R);static float Side=0;FParse::Value(FCommandLine::Get(),TEXT("LineYaw="),Side);if(auto PC=R->GetController();PC&&Side!=0)PC->SetControlRotation(FRotator(-4,T.Car[1]->GetComponentRotation().Yaw+Side,0));}if(!Final&&A>4&&Aboard){const FVector P=StopFrame(T.From).TransformPosition(FVector(0,StopOf(T.From).Side*270,96));R->SetActorLocation(P,false,nullptr,ETeleportType::TeleportPhysics);}}
 int32 Up=0,In=0;for(TActorIterator<ARunner> P(GetWorld());P;++P)if(P->GetController()&&P->Life>0){Up++;In+=T.Inside(P->GetActorLocation());}
 const auto Out=[&](ARunner* R){const auto& Q=StopOf(T.From);const FVector P=StopFrame(T.From).TransformPosition(FVector(FMath::FRandRange(-1700.f,1700.f),Q.Side*270,96));R->GetCharacterMovement()->StopMovementImmediately();R->SetActorLocation(P,false,nullptr,ETeleportType::TeleportPhysics);};
 // The pack that runs for it as the doors shut, the ones in the tunnel, and those that follow the train in.
 const auto Rush=[&](int32 Bit,int32 Part){if(!Tale_&&!(Rushed&Bit)){Rushed|=Bit;Chasers(Part);}};
 if(T.Part()==ERun::Open)Rushed=0;else if(Final&&T.Part()==ERun::Closing&&A>1.2f&&In)Rush(1,0);else if(T.Part()==ERun::Tunnel&&A>T.Wait-7&&Constructed==T.To)Rush(2,1);else if(T.Part()==ERun::Coming&&T.From!=T.To&&A>.6f)Rush(4,2);
 if(LineBusy())Clock=FMath::Max(Clock,20.f);
 switch(T.Part()){
 case ERun::Away:if(LineCue==1&&(LineSaid+=D)>Trickle){LineCue=2;Trickle=1;T.Call(District,District,int8(CallWay(District,Towns)));}break;
 case ERun::Coming:{const bool Riding=T.From!=T.To;if(A>(Riding?0:LineLead)+HaulTime(T.To,T.Way>0?-1:1)+.4f){T.From=T.To;T.Wait=Riding?RestFor:BoardFor;LineSaid=0;LineCue=Riding?0:2;T.Riders.Reset();T.Go(ERun::Open);}break;}
 case ERun::Open:
  T.Aboard=In;LineSaid=Final?(Up&&In==Up&&A>4?LineSaid+D:0):(!In&&A>5?LineSaid+D:0);
  if(LineSaid>(Final?2.5f:3.f)||A>=(Tale_&&Final?100.f:T.Wait)){if(!Final)for(TActorIterator<ARunner> R(GetWorld());R;++R)if(T.Inside(R->GetActorLocation()))Out(*R);T.Go(ERun::Closing);break;}
  // Something always follows the noise. It must feel like running, not like shopping.
  if(Final&&(Trickle-=D)<0){Trickle=FMath::FRandRange(1.6f,3.2f)/FMath::Max(1.f,Up*.6f);int32 Alive=0;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)Alive+=Z->Health>0;TArray<ARunner*> Who;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->GetController()&&!T.Inside(R->GetActorLocation()))Who.Add(*R);
   FVector P;if(Alive<(Tale_?4:14)&&Who.Num()){auto Q=Who[FMath::RandHelper(Who.Num())];if(FindSpawn(Q->GetActorLocation(),Closest(),Closest()*1.8,-1,P))if(auto Z=Spawn(P,PickKind(false),Hunting,false))Z->SetActorRotation((Q->GetActorLocation()-P).Rotation());}}
  break;
 case ERun::Closing:
  if(A<3.3f)break;
  if(Final)for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController()&&T.Inside(R->GetActorLocation()))T.Riders.Add(*R);
  if(T.Riders.Num()){for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController()&&!T.Riders.Contains(*R)){ // the others hauled them in through the last door, and lost some of their cash on the way
   if(R->Life<=0)R->Stand(40,3);const int32 Lost=Tale_?0:R->Cash/4;R->Cash-=Lost;T.Seat(*R);T.Riders.Add(*R);if(!Tale_)R->Note(NoteDragged,Lost);UE_LOG(LogTemp,Display,TEXT("LINE %s dragged aboard, $%d lost"),*R->DisplayName,Lost);}}
  else if(!Final)for(TActorIterator<ARunner> R(GetWorld());R;++R)if(T.Inside(R->GetActorLocation()))Out(*R);
  T.Go(ERun::Leaving);break;
 case ERun::Leaving:if(A<HaulTime(T.From,T.Way)+1)break;
  if(T.Riders.Num()){T.Go(ERun::Tunnel);break;}
  if(Final){LineCue=0;Clock=20;UE_LOG(LogTemp,Display,TEXT("LINE nobody was aboard"));}T.Go(ERun::Away);break;
 case ERun::Tunnel:{
  T.Riders.Remove(nullptr);if(A>9&&District!=T.To&&!StoryShown(this)&&!(Tale_&&Tale->Now().Kind==Story::KRide&&A<11&&Tale->Now().Scene)){ChangeTown(T.To);break;}
  bool Ready=Constructed==T.To;for(auto& Q:T.Riders)if(auto R=Q.Get())Ready&=!R->GetController()||R->IsLocallyControlled()||R->Built==District;
  if((!Ready&&A>T.Wait-7&&A<100)||(Tale_&&A>T.Wait-4&&A<240&&StoryShown(this))){T.Wait+=3;T.ForceNetUpdate();}
  if(A>=T.Wait){T.Trips++;T.Go(ERun::Coming);}break;}
 }
}
// The old town goes, the next one is put up around a train that is nowhere near either.
void AField::ChangeTown(int32 Which){
 TArray<AHollow*> Old;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Ride!=2)Old.Add(*Z);for(auto Z:Old)Z->Destroy();
 StuckReport();Owed.Reset();ClearHazards();ClearDrops(this);Chief=nullptr;BossDue=false;BossIn=0;BossTries=ChiefHealth=ChiefFull=0;Extra=0;Looted=0;PulseLeft=0;Heat=Relax=0;Seed=0;HordeRemaining=0;
 NightLeft(this);Towns++;if(InStory())StoryCross(this);District=Which;Phase=0;Clock=30;OnDistrict();ForceNetUpdate();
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
