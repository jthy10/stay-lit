// The game's side of the menus: names, prices and settings, read from the same tables the match uses.
namespace Lit {
static_assert(UE_ARRAY_COUNT(MapChoices)==Choices);
int32 MapAt(int32 i){return MapChoices[FMath::Clamp(i,0,Choices-1)];}
bool WholeLine(int32 D){return D==TransitMap;}
int32 ChoiceOf(int32 D){for(int32 i=0;i<Choices;i++)if(MapChoices[i]==D)return i;return 2;}
FString MapName(int32 D){return D>=0&&D<int32(UE_ARRAY_COUNT(Maps))?Maps[D]:TEXT("");}
FString MapStory(int32 D){return WholeLine(D)?TEXT("Three waves a stop. Then run for the train."):D==3?TEXT("A snowbound listening station: radar dish, missile silo and tunnels."):D==5?TEXT("A burned logging camp: lodge, sawmill, fire lookout and old mine."):D==4?TEXT("A sealed subway terminal: a dead train, dark tunnels and no way up."):TEXT("A whole town, from its sewers to its rooftops, with a sealed hospital.");}
FString MapWeather(int32 D){return WholeLine(D)?TEXT("ALL FOUR DISTRICTS"):D==3?TEXT("BLIZZARD"):D==5?TEXT("FALLING ASH"):D==4?TEXT("UNDERGROUND"):TEXT("THUNDERSTORM");}
const TCHAR* MapWeatherIcon(int32 D){return D==3?TEXT("snow"):D==5?TEXT("ash"):D==4||WholeLine(D)?TEXT("train"):TEXT("rain");}
bool EndlessOnly(int32 D){return D==6||WholeLine(D);}
FString ModeName(int32 D,bool E){return WholeLine(D)?FString(TEXT("TRANSIT")):ModeName(E||EndlessOnly(D));}
FString ModeNote(int32 D,bool E){return WholeLine(D)?FString(TEXT("Three waves a stop, the third with a boss. Then run for the train to the next town, before the doors shut.")):ModeNote(E||EndlessOnly(D));}
FString PlayedMode(const AField* S){return S->Transit?FString(TEXT("TRANSIT")):ModeName(S->Marathon);}
FString ModeName(bool E){return E?TEXT("ENDLESS"):TEXT("EXTRACTION");}
FString ModeNote(bool E){return ModeDescription(E);}
FString DifficultyName(int32 D){return DifficultyNames[FMath::Clamp(D,0,3)];}
FString DifficultyNote(int32 D){return DifficultyDescription(D);}
// ---- Transit
static const TCHAR* const RebuiltNames[]={TEXT("Pistol"),TEXT("Shotgun"),TEXT("Assault rifle"),TEXT("Ray gun")};static const int32 RebuiltSlots[]={2,3,5,4};
static FString Mark(int32 Tier){static const TCHAR* N[]={TEXT("I"),TEXT("II"),TEXT("III"),TEXT("IV"),TEXT("V"),TEXT("VI"),TEXT("VII"),TEXT("VIII"),TEXT("IX"),TEXT("X"),TEXT("XI"),TEXT("XII"),TEXT("XIII"),TEXT("XIV"),TEXT("XV"),TEXT("XVI")};return FString(TEXT("MK "))+N[FMath::Clamp(Tier,0,15)];}
static const TCHAR* const LoadTitles[]={TEXT("Fire rounds"),TEXT("Shock rounds"),TEXT("Frost rounds"),TEXT("Blast rounds"),TEXT("Lost luggage")};
static FString DealName(int32 i){return i>=24?FString(LoadTitles[FMath::Min(i-24,4)]):i>=20?FString(SidearmOf(i-20).Name):i>=16?FString(RebuiltNames[i-16])+TEXT(" rebuild"):Deal(nullptr,i).Name;}
TArray<int32> Shelf(const ARunner* P,int32 Page){
 const auto S=P?P->GetWorld()->GetGameState<AField>():nullptr;TArray<int32> A;
 if(!S||(!S->Transit&&P->AtCrate()<3)){if(Page<2)for(int32 i=Page?7:0;i<(Page?16:7);i++)A.Add(i);return A;}
 static const int32 Front[]={1,2,3,0,4,5,6,20,21,22,23},Back[]={16,17,18,19,12,13,14,15,7,8,9,10,11},Rare[]={24,25,26,27,28};
 for(int32 i:Page>=2?TArrayView<const int32>(Rare):Page?TArrayView<const int32>(Back):TArrayView<const int32>(Front))if(Stocked(P,i))A.Add(i);return A;
}
TArray<int32>& ShelfShown(){static TArray<int32> A;return A;}
FString StopName(int32 i){return MapName(LineOrder[FMath::Clamp(i,0,LineStops-1)]);}
FLine LineOf(const ARunner* P){
 FLine L;const auto S=P?P->GetWorld()->GetGameState<AField>():nullptr;if(!S||!S->Transit||S->District<0)return L;
 const ATrain* T=IsValid(S->Train)?S->Train.Get():nullptr;const ERun Run=T?T->Part():ERun::Away;L.On=true;L.Stops=S->Towns;L.Part=int32(Run);L.Aboard=T&&T->Inside(P->GetActorLocation());
 // The same train lets people off after a ride and comes for them later. The doors stay open longer when it takes them on.
 const bool Final=T&&T->Wait==BoardFor,Same=!T||T->From==T->To;
 L.Riding=Run==ERun::Tunnel||(Run==ERun::Coming&&!Same)||(Run==ERun::Leaving&&Final&&L.Aboard);L.Missed=Run==ERun::Leaving&&Final&&!L.Aboard;L.Arrived=(Run==ERun::Open||Run==ERun::Closing)&&!Final;
 L.Cleared=(Run==ERun::Coming&&Same)||((Run==ERun::Open||Run==ERun::Closing)&&Final)||(Run==ERun::Away&&S->Phase==0&&S->Wave>0&&S->Wave%LineRounds==0&&S->Finale!=2&&S->Clock>26);
 L.Here=LineIndex(L.Riding?T->From:S->District);
 // It turns back at both ends.
 int32 Way=T&&T->Way<0?-1:1;if(L.Here+Way<0||L.Here+Way>=LineStops)Way=-Way;L.Next=L.Riding?LineIndex(T->To):L.Here+Way;
 L.Round=L.Cleared?LineRounds:S->Phase==1?(FMath::Max(1,S->Wave)-1)%LineRounds+1:S->Wave%LineRounds+1;
 if(L.Cleared&&Run<=ERun::Coming){const float Haul_=LineLead+HaulTime(S->District,S->District==4?1:S->District==3?-1:T&&T->Way>0?-1:1)+.4f;L.Eta=FMath::Max(0.f,Run==ERun::Coming?Haul_-T->Age():Haul_+S->Clock-CallHeld);}
 if(T){L.In=T->Aboard;if(Run==ERun::Open){L.Whole=T->Wait;L.Left=FMath::Max(0.f,T->Wait-T->Age());}
  if(L.Riding)L.Along=Run==ERun::Leaving?.04f:Run==ERun::Coming?.95f:FMath::Clamp(.07f+.85f*T->Age()/FMath::Max(10.f,T->Wait),0.f,.92f);}
 for(TActorIterator<ARunner> R(P->GetWorld());R;++R)if(R->Life>0&&(R->GetPlayerState()||*R==P))L.Up++;L.Up=FMath::Max(L.Up,L.In);
 return L;
}
FString LineNews(const ARunner* P){
 const auto S=P->GetWorld()->GetGameState<AField>();const FLine L=LineOf(P);if(!L.On)return FString();
 if(L.Riding)return TEXT("On the night line. Next stop: ")+StopName(L.Next);
 if(L.Cleared)return L.Part==int32(ERun::Open)?FString::Printf(TEXT("The doors shut in %d s. Get on the train."),FMath::CeilToInt(L.Left)):FString::Printf(TEXT("The train is here in %d s and leaves %.0f s later. Get to the platform."),FMath::CeilToInt(L.Eta),BoardFor);
 if(L.Missed)return TEXT("The train is gone. Another comes in three waves.");
 return FString::Printf(TEXT("Round %d of %d.  "),L.Round,LineRounds)+(S->Phase==1?FString::Printf(TEXT("%d infected left"),S->HordeRemaining):FString::Printf(TEXT("Next wave in %d s"),FMath::CeilToInt(S->Clock)));
}
// The rules only answer for the town the match is in, so the others are asked by standing there for a moment.
static TArray<int32> StockAt(const ARunner* P,int32 Stop){
 auto S=P->GetWorld()->GetGameState<AField>();TArray<int32> A;const int32 Was=S->District;S->District=LineOrder[Stop];for(int32 i=1;i<Deals;i++)if(TownStock(P,i))A.Add(i);S->District=Was;return A;
}
static FString Names(const TArray<int32>& L,int32 Most){FString A;for(int32 i=0;i<L.Num()&&i<Most;i++)A+=(i?TEXT(", "):TEXT(""))+DealName(L[i]);return A;}
// Guns first, then what is done to them, then the rest: the reason to look forward to a stop.
static void Rank(TArray<int32>& L){const auto Key=[](int32 i){return i<4?i:i>=24?i-19:i>=16&&i<20?i-6:i>=20?i:i>=12?i+20:i+40;};L.Sort([&](int32 A,int32 B){return Key(A)<Key(B);});}
TArray<FShelfNote> OtherShelves(const ARunner* P){
 TArray<FShelfNote> Out;const FLine L=LineOf(P);if(!L.On)return Out;const TArray<int32> Here=StockAt(P,L.Here);static const int32 Slots[]={0,3,5,4};
 for(int32 i=0;i<LineStops;i++)if(i!=L.Here){TArray<int32> A=StockAt(P,i);A.RemoveAll([&](int32 j){return Here.Contains(j)||(j<4&&P->Owned&(1<<Slots[j]));});Rank(A);Out.Add({StopName(i),A.Num()?Names(A,4):FString(TEXT("Nothing you cannot get here")),i==L.Next});}
 return Out;
}
FString OnlyHere(const ARunner* P){
 const FLine L=LineOf(P);if(!L.On)return FString();TArray<int32> A=StockAt(P,L.Here);for(int32 i=0;i<LineStops;i++)if(i!=L.Here){const TArray<int32> B=StockAt(P,i);A.RemoveAll([&](int32 j){return B.Contains(j);});}
 Rank(A);return A.Num()?TEXT("Only at this stop: ")+Names(A,5)+TEXT("."):FString();
}
FDeal Deal(const ARunner* P,int32 i){
 if(i>=16&&i<Deals){
  FDeal D;D.Name=DealName(i);if(!P)return D;const FOffer O=Offer(P,i);D.Price=O.Price;D.Open=O.Open;
  if(i==28){ // close to closing time the card counts down to the last moment it can still be opened and read
   const float Left=ShopLeft(P)-LuckNeeds;D.Note=Left<=0?TEXT("No time left to open it"):TEXT("Could be anything");if(Left<900){D.Owned=true;D.Late=true;D.Tag=Left<=0?FString(TEXT("CLOSING")):FString::Printf(TEXT("%d:%02d LEFT TO BUY"),FMath::CeilToInt(Left)/60,FMath::CeilToInt(Left)%60);}return D;}
  if(i>=24){const int32 Kind=i-23,Slot=P->Tool,Bits=Slot>=2&&Slot<=5?LoadBits(P->Loads,Slot):0,Tier=LoadTier(Bits);const bool Same=LoadKind(Bits)==Kind;static const TCHAR* Does[]={TEXT("burns"),TEXT("jumps, stuns"),TEXT("slows"),TEXT("explodes")};
   if(Slot>=2&&Slot<=5)D.Name+=FString::Printf(TEXT(" %d"),FMath::Max(1,Same?FMath::Min(3,Tier+1):Tier));D.Owned=Bits!=0;D.Tag=!Bits?FString():Same?FString::Printf(TEXT("STRENGTH %d OF 3"),Tier):FString(TEXT("NOW "))+FString(LoadNames[LoadKind(Bits)]).ToUpper();D.Note=Slot<2||Slot>5?FString(TEXT("Hold a gun first")):FString(SlotNames[Slot]).Left(1).ToUpper()+FString(SlotNames[Slot]).Mid(1)+TEXT(": ")+Does[Kind-1];return D;}
  if(i>=20){const int32 k=i-20;const bool Held=P->Sidearm==k;D.Owned=Held||P->Sidearms>>k&1;D.Tag=Held?TEXT("IN HAND"):TEXT("OWNED");static const TCHAR* Short[]={TEXT("12 rounds, all-round"),TEXT("Hits 40% harder"),TEXT("Fires a third faster"),TEXT("Heard half as far")};D.Note=Short[k];return D;}
  const int32 k=i-16,Slot=RebuiltSlots[k],Tier=P->Tier(Slot);static const float Base[]={34,21,31,52};const float Each=Base[k]*(k==0&&!P->Modded(2)?SidearmOf(P->Sidearm).Power:1);const bool Have=(P->Owned&(1<<Slot))!=0,Top=Tier>=15;
  D.Name=FString(RebuiltNames[k])+TEXT(" ")+Mark(Top?Tier:Tier+1);D.Owned=Tier>0;D.Tag=Top?FString(TEXT("AS GOOD AS IT GETS")):TEXT("NOW ")+Mark(Tier);
  const auto Hit=[&](int32 T){return FString::FromInt(FMath::RoundToInt(Each*(1+.35f*T)));};const FString Many=k==1?TEXT(" x 8"):TEXT("");
  D.Note=!Have?TEXT("Buy the ")+FString(RebuiltNames[k]).ToLower()+TEXT(" first"):Top?TEXT("Damage ")+Hit(Tier)+Many:TEXT("Damage ")+Hit(Tier)+TEXT(" to ")+Hit(Tier+1)+Many;return D;
 }
 static const TCHAR* Names[]={TEXT("Full heal"),TEXT("Shotgun"),TEXT("Assault rifle"),TEXT("Ray gun"),TEXT("Damage"),TEXT("Fast hands"),TEXT("Body armor"),TEXT("Quick feet"),TEXT("Second wind"),TEXT("Field medic"),TEXT("Scavenger"),TEXT("Deep pockets"),TEXT("Auto sear"),TEXT("Dragon's breath"),TEXT("Tungsten core"),TEXT("Arc coil")};static const int32 Slots[]={0,3,5,4};
 FDeal D;i=FMath::Clamp(i,0,15);D.Name=Names[i];
 static const TCHAR* Notes[]={TEXT("Back to full health at once."),TEXT("Twelve pellets in a wide spread. Up close only."),TEXT("Fast and steady at any range."),TEXT("Rapid fire that burns everything close by. Watch the heat."),TEXT("Every weapon hits 25% harder. Up to four times."),TEXT("Every reload is about a third quicker."),TEXT("You take 35% less damage."),
  TEXT("You walk, sprint and crouch 12% faster."),TEXT("When you would go down, you get back up at 40 health with three seconds to get clear. It works once, and the next one costs $2,000 more."),TEXT("Health comes back after 3.5 seconds instead of six. You revive others twice as fast, to full health."),TEXT("Every kill pays 25% more, and your kills leave drops more often."),TEXT("Carry 50% more spare ammo, and get half as much again from every refill."),
  TEXT("For the pistol. Hold to fire three shots in the time of two, with less kick and 18 rounds."),TEXT("For the shotgun. Every pellet sets what it hits on fire for four seconds."),TEXT("For the assault rifle. A bullet goes through six bodies at full force, heavies included."),TEXT("For the ray gun. Each hit jumps to three more infected close by.")};D.Note=Notes[i];
 if(!P)return D;const FOffer O=Offer(P,i);D.Price=O.Price;D.Open=O.Open;
 if(i==0)D.Note=O.Open?FString::Printf(TEXT("%d of %d health"),FMath::Max(0,P->Life),MostLife(P)):FString(TEXT("Already at full health"));
 else if(i<4){if(P->Owned&(1<<Slots[i])){D.Owned=true;D.Tag=TEXT("OWNED");D.Note=O.Name;}else D.Note=i==1?TEXT("With 24 spare shells"):i==2?TEXT("With 120 spare rounds"):TEXT("With 160 spare cells");}
 else if(i==4){D.Owned=P->Rank>0;const bool More=Endless(P),Top=P->Rank>=4&&!More;const auto At=[](int32 Rank){return FString::Printf(TEXT("+%d%% damage"),FMath::RoundToInt(100*RankGain(Rank)-100));};D.Tag=Top?FString(TEXT("MAXED")):More?FString::Printf(TEXT("RANK %d, NO LIMIT"),P->Rank):FString::Printf(TEXT("RANK %d OF 4"),P->Rank);D.Note=P->Rank>=4&&More?At(P->Rank).LeftChop(7)+TEXT(" to ")+At(P->Rank+1):At(P->Rank+!Top);}
 else if(i>=12){static const int32 For[]={2,3,5,4};static const TCHAR* Short[]={TEXT("Hold to fire"),TEXT("Sets them alight"),TEXT("Goes through six"),TEXT("Jumps to three")};static const TCHAR* Need[]={TEXT(""),TEXT("Buy the shotgun first"),TEXT("Buy the assault rifle first"),TEXT("Buy the ray gun first")};D.Owned=P->Modded(For[i-12]);D.Tag=TEXT("FITTED");D.Note=D.Owned||D.Open?Short[i-12]:Need[i-12];}
 else if(i>=7){static const int32 Bits[]={QuickFeet,SecondWind,FieldMedic,Scavenger,DeepPockets};static const TCHAR* Short[]={TEXT("Move 12% faster"),TEXT("Get back up once"),TEXT("Faster healing"),TEXT("25% more a kill"),TEXT("50% more ammo")};D.Owned=P->Has(Bits[i-7]);D.Tag=i==8?TEXT("READY"):TEXT("OWNED");D.Note=Short[i-7];}
 else{D.Owned=(P->Perks&(i==5?1:2))!=0;D.Tag=TEXT("OWNED");D.Note=i==5?TEXT("Quicker reloads"):TEXT("35% less damage");}
 // What the next rank of an owned perk changes.
 if(i>=5&&i<=11)if(const int32 Rank=PerkRank(P,i-5);Rank>0&&(Rank>1||Deeper(P))){static const TCHAR* const Of[]={TEXT("Reload in %s of the time"),TEXT("%s less damage"),TEXT("Move %s faster"),TEXT("Get back up at %s health"),TEXT("Heals after %s s"),TEXT("%s more a kill"),TEXT("%s more ammo")};
  static const TCHAR* const To[7][5]={{TEXT("62%"),TEXT("55%"),TEXT("49%"),TEXT("43%"),TEXT("38%")},{TEXT("35%"),TEXT("43%"),TEXT("50%"),TEXT("55%"),TEXT("60%")},{TEXT("12%"),TEXT("14%"),TEXT("16%"),TEXT("18%"),TEXT("20%")},{TEXT("40"),TEXT("55"),TEXT("70"),TEXT("85"),TEXT("100")},{TEXT("3.5"),TEXT("2.9"),TEXT("2.3"),TEXT("1.8"),TEXT("1.3")},{TEXT("25%"),TEXT("35%"),TEXT("45%"),TEXT("55%"),TEXT("65%")},{TEXT("50%"),TEXT("75%"),TEXT("100%"),TEXT("125%"),TEXT("150%")}};
  const int32 Next=FMath::Min(5,Rank+1);D.Owned=true;D.Tag=Rank>=5?FString(TEXT("RANK 5, THE BEST")):FString::Printf(TEXT("RANK %d OF 5"),Rank);D.Note=FString(Of[i-5]).Replace(TEXT("%s"),To[i-5][Next-1]);}
 return D;
}
int32 ListPrice(int32 i){const int32 Price=::ListPrice(GetDefault<ARunner>(),i).Price;return Price?Price:300;}
bool AtDepot(const ARunner* P){return P&&P->AtCrate()==2;}
int32 ShopKind(const ARunner* P){return P?P->AtCrate():0;}
FGun Gun(int32 i){
 static const TCHAR* Notes[]={TEXT("Silent and always sharp. For when the ammo is gone."),TEXT("Your sidearm. Its spare ammo never runs out."),TEXT("Twelve pellets a shell, loaded one at a time. Stops a rush in a doorway."),TEXT("Automatic and accurate. Climbs hard at first, then settles."),TEXT("Hold to fire. Every hit burns a small area. Too much and it overheats in your hand.")};
 static const float Damage[]={58,18,34,ShotHarm,52,31},Rate[]={.42f,.38f,.17f,.86f,.13f,.105f},Reload[]={0,0,1.85f,3.44f,1.7f,2.35f};static const TCHAR* Names[]={TEXT("Pickaxe"),TEXT("Wrench"),TEXT("SIG P320"),TEXT("Shotgun"),TEXT("Ray gun"),TEXT("Assault rifle")};
 i=FMath::Clamp(i,0,4);const int32 S=Slots5[i];FGun G;G.Slot=S;G.Name=Names[S];G.Note=Notes[i];G.Damage=FMath::RoundToInt(Damage[S]);G.Pellets=S==3?ShotPellets:1;G.Rate=Rate[S];G.Reload=Reload[S];G.Magazine=ARunner::Capacity(S);
 // The pistol is the one picked on the career page, with its own name and numbers.
 if(S==2){const auto& Own=SidearmOf(CareerChosen(Pistols));G.Name=Own.Name;G.Note=FString(Own.Note)+TEXT(" Its spare ammo never runs out.");G.Damage=FMath::RoundToInt(Damage[2]*Own.Power);G.Rate*=Own.Pace;G.Magazine=Own.Rounds;}
 if(S>2){G.Price=ListPrice(S==3?1:S==5?2:3);G.Refill=S==3?16:S==5?90:80;auto P=GetMutableDefault<ARunner>();const int32 Was=P->Owned;P->Owned|=1<<S;G.RefillPrice=ListPrice(S==3?1:S==5?2:3);P->Owned=Was;}
 return G;
}
FString LookName(int32 Look){return Look%2?TEXT("LAST WATCH"):TEXT("SCAVENGER");}
FString LookNote(int32 Look){return Look%2?TEXT("Wool hat, covered face, dark clothes."):TEXT("Helmet, tan scarf, patched-up gear.");}
void Commit(ARunner* P){Options(P,true);P->ApplyPresentation();}
void SaveMatchRules(ARunner* P){Options(P,true);}
void ResetSettings(ARunner* P){
 const ARunner* New=GetDefault<ARunner>();P->MusicLevel=New->MusicLevel;P->RainLevel=New->RainLevel;P->Sensitivity=New->Sensitivity;P->AimPercent=New->AimPercent;P->Invert=false;P->FullMotion=New->FullMotion;P->ShowFPS=New->ShowFPS;P->PostEffects=New->PostEffects;
 FPrefs Fresh;Fresh.Map=Prefs().Map;Fresh.Look=Prefs().Look;for(int32 i=0;i<Acts;i++)Fresh.Keys[i]=Prefs().Keys[i];Prefs()=Fresh;Prefs().Save();Prefs().Apply(P->GetWorld());Commit(P);
}
void SeenGuide(){GConfig->SetBool(TEXT("NightShift"),TEXT("GuideSeen"),true,GGameUserSettingsIni);GConfig->Flush(false,GGameUserSettingsIni);}
void Leave(ARunner* P,int32 To){
 if(P->Menu==To||P->Patch.IsValid())return;if(P->Menu==8)SeenGuide();
 if(P->Menu==9)if(auto Link=ULobbyLink::Get(P)){Link->Close();Link->Failure.Reset();}
 P->Status.Reset();P->Menu=To;
}
const TCHAR* QualityName(int32 i){static const TCHAR* N[]={TEXT("Low"),TEXT("High"),TEXT("Melt my GPU"),TEXT("Cinematic")};return N[FMath::Clamp(i,0,3)];}
const TCHAR* EffectName(int32 i){return EffectNames[FMath::Clamp(i,0,5)];}
FString Version(){static FString V;if(V.IsEmpty())GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"),TEXT("ProjectVersion"),V,GGameIni);return V;}
bool Hosted(){return Hosting();}
}
