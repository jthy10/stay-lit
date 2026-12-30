// The game's side of the menus: names, prices and settings, read from the same tables the match uses.
namespace Lit {
int32 MapAt(int32 i){return MapChoices[FMath::Clamp(i,0,Districts-1)];}
int32 ChoiceOf(int32 D){for(int32 i=0;i<Districts;i++)if(MapChoices[i]==D)return i;return 2;}
FString MapName(int32 D){return D>=0&&D<int32(UE_ARRAY_COUNT(Maps))?Maps[D]:TEXT("");}
FString MapStory(int32 D){return D==3?TEXT("A snowbound listening station: radar dish, missile silo and tunnels."):D==5?TEXT("A burned logging camp: lodge, sawmill, fire lookout and old mine."):D==4?TEXT("A sealed subway terminal: a dead train, dark tunnels and no way up."):TEXT("A whole town, from its sewers to its rooftops, with a sealed hospital.");}
FString MapWeather(int32 D){return D==3?TEXT("BLIZZARD"):D==5?TEXT("FALLING ASH"):D==4?TEXT("UNDERGROUND"):TEXT("THUNDERSTORM");}
const TCHAR* MapWeatherIcon(int32 D){return D==3?TEXT("snow"):D==5?TEXT("ash"):D==4?TEXT("train"):TEXT("rain");}
bool EndlessOnly(int32 D){return D==6;}
FString ModeName(bool E){return E?TEXT("ENDLESS"):TEXT("EXTRACTION");}
FString ModeNote(bool E){return ModeDescription(E);}
FString DifficultyName(int32 D){return DifficultyNames[FMath::Clamp(D,0,3)];}
FString DifficultyNote(int32 D){return DifficultyDescription(D);}
FDeal Deal(const ARunner* P,int32 i){
 static const TCHAR* Names[]={TEXT("Full heal"),TEXT("Shotgun"),TEXT("Assault rifle"),TEXT("Ray gun"),TEXT("Damage"),TEXT("Fast hands"),TEXT("Body armor"),TEXT("Quick feet"),TEXT("Second wind"),TEXT("Field medic"),TEXT("Scavenger"),TEXT("Deep pockets"),TEXT("Auto sear"),TEXT("Dragon's breath"),TEXT("Tungsten core"),TEXT("Arc coil")};static const int32 Slots[]={0,3,5,4};
 FDeal D;i=FMath::Clamp(i,0,Deals-1);D.Name=Names[i];
 static const TCHAR* Notes[]={TEXT("Back to full health at once."),TEXT("Eight pellets. Best up close."),TEXT("Fast and steady at any range."),TEXT("Rapid fire that burns everything close by. Watch the heat."),TEXT("Every weapon hits 25% harder. Up to four times."),TEXT("Every reload is about a third quicker."),TEXT("You take 35% less damage."),
  TEXT("You walk, sprint and crouch 12% faster."),TEXT("When you would go down, you get back up at 40 health with three seconds to get clear. It works once, and the next one costs $2,000 more."),TEXT("Health comes back after 3.5 seconds instead of six. You revive others twice as fast, to full health."),TEXT("Every kill pays 25% more, and your kills leave drops more often."),TEXT("Carry 50% more spare ammo, and get half as much again from every refill."),
  TEXT("For the pistol. Hold to fire three shots in the time of two, with less kick and 18 rounds."),TEXT("For the shotgun. Every pellet sets what it hits on fire for four seconds."),TEXT("For the assault rifle. A bullet goes through six bodies at full force, heavies included."),TEXT("For the ray gun. Each hit jumps to three more infected close by.")};D.Note=Notes[i];
 if(!P)return D;const FOffer O=Offer(P,i);D.Price=O.Price;D.Open=O.Open;
 if(i==0)D.Note=O.Open?FString::Printf(TEXT("%d of 100 health"),FMath::Max(0,P->Life)):FString(TEXT("Already at full health"));
 else if(i<4){if(P->Owned&(1<<Slots[i])){D.Owned=true;D.Tag=TEXT("OWNED");D.Note=O.Name;}else D.Note=i==1?TEXT("With 24 spare shells"):i==2?TEXT("With 120 spare rounds"):TEXT("With 160 spare cells");}
 else if(i==4){D.Owned=P->Rank>0;D.Tag=P->Rank>=4?FString(TEXT("MAXED")):FString::Printf(TEXT("RANK %d OF 4"),P->Rank);D.Note=P->Rank>=4?FString(TEXT("+100% damage")):FString::Printf(TEXT("+%d%% damage"),25*(P->Rank+1));}
 else if(i>=12){static const int32 For[]={2,3,5,4};static const TCHAR* Short[]={TEXT("Hold to fire"),TEXT("Sets them alight"),TEXT("Goes through six"),TEXT("Jumps to three")};static const TCHAR* Need[]={TEXT(""),TEXT("Buy the shotgun first"),TEXT("Buy the assault rifle first"),TEXT("Buy the ray gun first")};D.Owned=P->Modded(For[i-12]);D.Tag=TEXT("FITTED");D.Note=D.Owned||D.Open?Short[i-12]:Need[i-12];}
 else if(i>=7){static const int32 Bits[]={QuickFeet,SecondWind,FieldMedic,Scavenger,DeepPockets};static const TCHAR* Short[]={TEXT("Move 12% faster"),TEXT("Get back up once"),TEXT("Faster healing"),TEXT("25% more a kill"),TEXT("50% more ammo")};D.Owned=P->Has(Bits[i-7]);D.Tag=i==8?TEXT("READY"):TEXT("OWNED");D.Note=Short[i-7];}
 else{D.Owned=(P->Perks&(i==5?1:2))!=0;D.Tag=TEXT("OWNED");D.Note=i==5?TEXT("Quicker reloads"):TEXT("35% less damage");}
 return D;
}
int32 ListPrice(int32 i){const int32 Price=::ListPrice(GetDefault<ARunner>(),i).Price;return Price?Price:300;}
bool AtDepot(const ARunner* P){return P&&P->AtCrate()==2;}
FGun Gun(int32 i){
 static const TCHAR* Notes[]={TEXT("Silent and always sharp. For when the ammo is gone."),TEXT("Your sidearm. Its spare ammo never runs out."),TEXT("Eight pellets a shell, loaded one at a time. Stops a rush in a doorway."),TEXT("Automatic and accurate. Climbs hard at first, then settles."),TEXT("Hold to fire. Every hit burns a small area. Too much and it overheats in your hand.")};
 static const float Damage[]={58,18,34,21,52,31},Rate[]={.42f,.38f,.17f,.86f,.13f,.105f},Reload[]={0,0,1.85f,3.44f,1.7f,2.35f};static const TCHAR* Names[]={TEXT("Pickaxe"),TEXT("Wrench"),TEXT("SIG P320"),TEXT("Shotgun"),TEXT("Ray gun"),TEXT("Assault rifle")};
 i=FMath::Clamp(i,0,4);const int32 S=Slots5[i];FGun G;G.Slot=S;G.Name=Names[S];G.Note=Notes[i];G.Damage=FMath::RoundToInt(Damage[S]);G.Pellets=S==3?8:1;G.Rate=Rate[S];G.Reload=Reload[S];G.Magazine=ARunner::Capacity(S);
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
