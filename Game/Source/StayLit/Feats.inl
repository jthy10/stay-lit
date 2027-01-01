// Achievements. The server says what happened to one survivor; that survivor's own game counts and saves it.
// Included from Ward.cpp after MiniMap.inl. The screens read UI/LitFeats.h.
#include "UI/LitFeats.h"
namespace Lit {
// What can spoil a wave. The low bits are set by the server, the high ones by the player's own game.
enum EMark:uint32 {MPick=1,MGuns=0x3C,MPistol=4,MShotgun=8,MRay=16,MRifle=32,MReload=64,MHurt=128,MHeal=256,MUpgrade=512,MBody=1024,MSpent=2048,MDown=4096,MAlone=8192,MTeamDown=16384,
 MLamp=1u<<20,MRoof=1u<<21,MAim=1u<<22,
 MKeep=MHeal|MUpgrade|MSpent}; // shopping in the break counts against the wave after it
enum EFeatNote:uint8 {NFresh,NStart,NMark,NKill,NHurt,NClear,NExit,NBuy,NStash,NBurn,NRevive,NBoss,NSpecial};
constexpr double ChainGap=1.5;
// Waves in a row that keep to a rule. Break lists the marks that spoil one.
struct FOath {const TCHAR* Id;uint32 Break;int32 Kills,From,Crew;};
static const FOath Oaths[]={
 {TEXT("onlypistol"),MPick|(MGuns&~MPistol),5,1,0},{TEXT("onlypick"),MGuns,5,1,0},{TEXT("onlyshotgun"),MPick|(MGuns&~MShotgun),5,1,0},{TEXT("onlyheads"),MBody,5,1,0},
 {TEXT("noreload"),MReload,5,3,0},{TEXT("nohurt"),MHurt,5,3,0},{TEXT("nohurt3"),MHurt,5,1,0},{TEXT("noheal"),MHeal,3,1,0},{TEXT("noupgrade"),MUpgrade,3,1,0},{TEXT("nobuy"),MSpent,3,1,0},
 {TEXT("nolamp"),MLamp,3,1,0},{TEXT("noroof"),MRoof,3,1,0},{TEXT("noaim"),MAim,5,1,0},{TEXT("crew"),MTeamDown,3,1,2}};
const TArray<FFeat>& Feats(){
 static const TArray<FFeat> All=[]{
  TArray<FFeat> L;using G=EFeatGroup;using T=ETier;
  const auto Add=[&](const TCHAR* Id,const TCHAR* Name,const TCHAR* Line,G Group,T Tier,int32 Goal,const TCHAR* Icon,bool Secret=false){FFeat F;F.Id=Id;F.Name=Name;F.Line=Line;F.Group=Group;F.Tier=Tier;F.Goal=FMath::Max(1,Goal);F.Secret=Secret;F.Icon=Icon;L.Add(F);};
  const auto Count=[](int32 Map){TSet<FString> S;for(const auto& P:Places)if(P.Map==Map)S.Add(P.Name);return S.Num();};
  // ---- killing
  Add(TEXT("chain2"),TEXT("DOUBLE TAP"),TEXT("Kill 2 infected within 1.5 seconds."),G::Killing,T::Bronze,2,TEXT("multi"));
  Add(TEXT("chain3"),TEXT("THREE'S A CROWD"),TEXT("Kill 3 infected, each within 1.5 seconds of the last."),G::Killing,T::Bronze,3,TEXT("multi"));
  Add(TEXT("chain5"),TEXT("BODY COUNT"),TEXT("Kill 5 infected, each within 1.5 seconds of the last."),G::Killing,T::Silver,5,TEXT("multi"));
  Add(TEXT("chain8"),TEXT("BLOODBATH"),TEXT("Kill 8 infected, each within 1.5 seconds of the last."),G::Killing,T::Gold,8,TEXT("multi"));
  Add(TEXT("chain12"),TEXT("TOTAL BLACKOUT"),TEXT("Kill 12 infected, each within 1.5 seconds of the last."),G::Killing,T::Blackout,12,TEXT("multi"));
  Add(TEXT("combo30"),TEXT("ON A ROLL"),TEXT("Keep the x5 combo going for 30 seconds."),G::Killing,T::Silver,30,TEXT("flame"));
  Add(TEXT("combo90"),TEXT("DON'T STOP NOW"),TEXT("Keep the x5 combo going for 90 seconds."),G::Killing,T::Gold,90,TEXT("flame"));
  Add(TEXT("kills100"),TEXT("FIRST SHIFT"),TEXT("Kill 100 infected."),G::Killing,T::Bronze,100,TEXT("skull"));
  Add(TEXT("kills1000"),TEXT("NIGHT SHIFT"),TEXT("Kill 1,000 infected."),G::Killing,T::Silver,1000,TEXT("skull"));
  Add(TEXT("kills5000"),TEXT("OVERTIME"),TEXT("Kill 5,000 infected."),G::Killing,T::Gold,5000,TEXT("skull"));
  Add(TEXT("brute1"),TEXT("BIG GAME"),TEXT("Kill a brute."),G::Killing,T::Bronze,1,TEXT("brute"));
  Add(TEXT("brute25"),TEXT("THE BIGGER THEY ARE"),TEXT("Kill 25 brutes."),G::Killing,T::Gold,25,TEXT("brute"));
  // ---- precision
  Add(TEXT("heads50"),TEXT("HEAD START"),TEXT("Get 50 headshot kills."),G::Precision,T::Bronze,50,TEXT("head"));
  Add(TEXT("heads500"),TEXT("HEADHUNTER"),TEXT("Get 500 headshot kills."),G::Precision,T::Silver,500,TEXT("head"));
  Add(TEXT("headrow10"),TEXT("COLD AIM"),TEXT("Get 10 headshot kills in a row."),G::Precision,T::Silver,10,TEXT("head"));
  Add(TEXT("headrow25"),TEXT("SURGEON"),TEXT("Get 25 headshot kills in a row."),G::Precision,T::Gold,25,TEXT("head"));
  Add(TEXT("line2"),TEXT("TWO FOR ONE"),TEXT("Kill 2 infected with one bullet."),G::Precision,T::Bronze,2,TEXT("line"));
  Add(TEXT("line3"),TEXT("THREADED"),TEXT("Kill 3 infected with one rifle bullet."),G::Precision,T::Gold,3,TEXT("line"));
  Add(TEXT("lines50"),TEXT("SKEWERED"),TEXT("Get 50 collaterals: one bullet, two or more kills."),G::Precision,T::Silver,50,TEXT("line"));
  Add(TEXT("long40"),TEXT("LONG GOODBYE"),TEXT("Kill an infected with the pistol from 40 meters away."),G::Precision,T::Silver,1,TEXT("scope"));
  Add(TEXT("long60"),TEXT("WRONG ZIP CODE"),TEXT("Get a headshot kill from 60 meters away."),G::Precision,T::Gold,1,TEXT("scope"));
  Add(TEXT("last25"),TEXT("LAST WORD"),TEXT("Get 25 kills with the last round in the gun."),G::Precision,T::Silver,25,TEXT("bullet"));
  // ---- arsenal
  Add(TEXT("pick100"),TEXT("DIG IN"),TEXT("Kill 100 infected with the pickaxe."),G::Arsenal,T::Silver,100,TEXT("pickaxe"));
  Add(TEXT("pistol250"),TEXT("OLD FAITHFUL"),TEXT("Kill 250 infected with the pistol."),G::Arsenal,T::Silver,250,TEXT("pistol"));
  Add(TEXT("shotgun250"),TEXT("DOOR POLICY"),TEXT("Kill 250 infected with the shotgun."),G::Arsenal,T::Silver,250,TEXT("shotgun"));
  Add(TEXT("rifle500"),TEXT("FULL AUTO"),TEXT("Kill 500 infected with the assault rifle."),G::Arsenal,T::Silver,500,TEXT("rifle"));
  Add(TEXT("ray500"),TEXT("BRIGHT IDEA"),TEXT("Kill 500 infected with the ray gun."),G::Arsenal,T::Gold,500,TEXT("raygun"));
  Add(TEXT("blast3"),TEXT("CLEAR THE ROOM"),TEXT("Kill 3 infected with one shotgun blast."),G::Arsenal,T::Silver,3,TEXT("shotgun"));
  Add(TEXT("ray4"),TEXT("CHAIN REACTION"),TEXT("Kill 4 infected with one ray gun shot."),G::Arsenal,T::Gold,4,TEXT("raygun"));
  Add(TEXT("brutepick"),TEXT("BURY THE GIANT"),TEXT("Finish a brute with the pickaxe."),G::Arsenal,T::Gold,1,TEXT("pickaxe"));
  Add(TEXT("raybuy"),TEXT("MONEY TO BURN"),TEXT("Buy the ray gun."),G::Arsenal,T::Silver,1,TEXT("cash"));
  Add(TEXT("burn"),TEXT("HOT HANDS"),TEXT("Overheat the ray gun and burn your hand."),G::Arsenal,T::Bronze,1,TEXT("flame"));
  Add(TEXT("burn10"),TEXT("SLOW LEARNER"),TEXT("Burn your hand 10 times."),G::Arsenal,T::Silver,10,TEXT("flame"),true);
  Add(TEXT("loaded"),TEXT("FULLY LOADED"),TEXT("Own every gun and every upgrade in one match."),G::Arsenal,T::Blackout,1,TEXT("crate"));
  // ---- survival
  Add(TEXT("wave5"),TEXT("STILL HERE"),TEXT("Clear 5 waves in one match."),G::Survival,T::Bronze,5,TEXT("wave"));
  Add(TEXT("wave10"),TEXT("DOUBLE DIGITS"),TEXT("Clear 10 waves in one match."),G::Survival,T::Silver,10,TEXT("wave"));
  Add(TEXT("wave15"),TEXT("NO SLEEP"),TEXT("Clear 15 waves in one match."),G::Survival,T::Gold,15,TEXT("wave"));
  Add(TEXT("wave20"),TEXT("DAWN NEVER CAME"),TEXT("Clear 20 waves in one match."),G::Survival,T::Blackout,20,TEXT("wave"));
  Add(TEXT("waves100"),TEXT("NIGHT OWL"),TEXT("Clear 100 waves in all."),G::Survival,T::Gold,100,TEXT("moon"));
  Add(TEXT("clean40"),TEXT("UNTOUCHED"),TEXT("Kill 40 infected in a row without being hurt by one."),G::Survival,T::Silver,40,TEXT("shield"));
  Add(TEXT("thread"),TEXT("HANGING BY A THREAD"),TEXT("Be standing with 15 health or less when a wave is cleared."),G::Survival,T::Silver,1,TEXT("heart"));
  Add(TEXT("cash25"),TEXT("RAINY DAY FUND"),TEXT("Carry $25,000 at once."),G::Survival,T::Silver,25000,TEXT("cash"));
  Add(TEXT("stash50"),TEXT("SCAVENGER"),TEXT("Empty 50 stashes."),G::Survival,T::Silver,50,TEXT("crate"));
  Add(TEXT("depot10"),TEXT("BLACK MARKET"),TEXT("Buy 10 things from the supply depot."),G::Survival,T::Bronze,10,TEXT("crate"));
  Add(TEXT("witching"),TEXT("WITCHING HOUR"),TEXT("Clear a wave between 3 and 4 in the morning."),G::Survival,T::Bronze,1,TEXT("moon"),true);
  Add(TEXT("airborne"),TEXT("DEATH FROM ABOVE"),TEXT("Kill 2 infected with one bullet while in the air."),G::Survival,T::Silver,1,TEXT("multi"),true);
  // ---- challenges
  Add(TEXT("onlypistol"),TEXT("SIDEARM ONLY"),TEXT("Clear 5 waves in a row hurting infected with nothing but the pistol."),G::Challenge,T::Gold,5,TEXT("pistol"));
  Add(TEXT("onlypick"),TEXT("HARD LABOR"),TEXT("Clear 3 waves in a row hurting infected with nothing but the pickaxe."),G::Challenge,T::Gold,3,TEXT("pickaxe"));
  Add(TEXT("onlyshotgun"),TEXT("CLOSE COMPANY"),TEXT("Clear 5 waves in a row hurting infected with nothing but the shotgun."),G::Challenge,T::Gold,5,TEXT("shotgun"));
  Add(TEXT("onlyheads"),TEXT("NECK UP"),TEXT("Clear 3 waves in a row with every kill a headshot."),G::Challenge,T::Gold,3,TEXT("head"));
  Add(TEXT("noreload"),TEXT("MAKE THEM COUNT"),TEXT("Clear wave 3 or later without reloading."),G::Challenge,T::Gold,1,TEXT("bullet"));
  Add(TEXT("nohurt"),TEXT("NOT A SCRATCH"),TEXT("Clear wave 3 or later without being hurt by the infected."),G::Challenge,T::Silver,1,TEXT("shield"));
  Add(TEXT("nohurt3"),TEXT("GHOST"),TEXT("Clear 3 waves in a row without being hurt by the infected."),G::Challenge,T::Gold,3,TEXT("shield"));
  Add(TEXT("noheal"),TEXT("WALK IT OFF"),TEXT("Clear 5 waves in a row without buying a heal or body armor, or using first aid."),G::Challenge,T::Silver,5,TEXT("heart"));
  Add(TEXT("noupgrade"),TEXT("FACTORY SETTINGS"),TEXT("Clear 10 waves in one match without ever buying an upgrade."),G::Challenge,T::Gold,10,TEXT("lock"));
  Add(TEXT("nobuy"),TEXT("BROKE ON PURPOSE"),TEXT("Clear 5 waves in a row without buying anything."),G::Challenge,T::Gold,5,TEXT("cash"));
  Add(TEXT("nolamp"),TEXT("LIGHTS OUT"),TEXT("Clear 3 waves in a row with your flashlight off."),G::Challenge,T::Silver,3,TEXT("lamp"));
  Add(TEXT("noroof"),TEXT("OPEN SKY"),TEXT("Clear 5 waves in a row without taking cover under a roof."),G::Challenge,T::Silver,5,TEXT("moon"));
  Add(TEXT("noaim"),TEXT("FROM THE HIP"),TEXT("Clear 3 waves in a row without aiming down the sights."),G::Challenge,T::Silver,3,TEXT("scope"));
  Add(TEXT("nightmare10"),TEXT("WIDE AWAKE"),TEXT("Clear 10 waves in one match on the hardest difficulty."),G::Challenge,T::Blackout,10,TEXT("skull"));
  // ---- places
  Add(TEXT("tour3"),TEXT("SKYBREAK LOCAL"),TEXT("Visit every named area in Skybreak."),G::Places,T::Silver,Count(3),TEXT("snow"));
  Add(TEXT("tour5"),TEXT("PINEWOOD LOCAL"),TEXT("Visit every named area in Pinewood."),G::Places,T::Silver,Count(5),TEXT("tree"));
  Add(TEXT("tour6"),TEXT("ROCKLEDGE LOCAL"),TEXT("Visit every named area in Rockledge."),G::Places,T::Silver,Count(6),TEXT("town"));
  Add(TEXT("tour4"),TEXT("END OF THE LINE"),TEXT("Visit every named area in Harrow Street."),G::Places,T::Silver,Count(4),TEXT("train"));
  Add(TEXT("ten3"),TEXT("COLD FRONT"),TEXT("Clear 10 waves in one match in Skybreak."),G::Places,T::Gold,10,TEXT("snow"));
  Add(TEXT("ten5"),TEXT("ASHES TO ASHES"),TEXT("Clear 10 waves in one match in Pinewood."),G::Places,T::Gold,10,TEXT("tree"));
  Add(TEXT("ten6"),TEXT("LAST TOWN STANDING"),TEXT("Clear 10 waves in one match in Rockledge."),G::Places,T::Gold,10,TEXT("town"));
  Add(TEXT("ten4"),TEXT("SERVICE SUSPENDED"),TEXT("Clear 10 waves in one match in Harrow Street."),G::Places,T::Gold,10,TEXT("train"));
  Add(TEXT("under50"),TEXT("SIX FEET UNDER"),TEXT("Kill 50 infected while you are below ground."),G::Places,T::Silver,50,TEXT("down"));
  Add(TEXT("exit3"),TEXT("OUT OF THE COLD"),TEXT("Escape from Skybreak."),G::Places,T::Silver,1,TEXT("exit"));
  Add(TEXT("exit5"),TEXT("OUT OF THE FIRE"),TEXT("Escape from Pinewood."),G::Places,T::Silver,1,TEXT("exit"));
  Add(TEXT("exit4"),TEXT("LAST TRAIN OUT"),TEXT("Escape from Harrow Street."),G::Places,T::Silver,1,TEXT("exit"));
  Add(TEXT("exitlate"),TEXT("CUTTING IT CLOSE"),TEXT("Escape with 5 seconds or less on the clock."),G::Places,T::Gold,1,TEXT("clock"));
  Add(TEXT("exitbare"),TEXT("NOTHING TO DECLARE"),TEXT("Clear all 5 waves and escape without buying anything."),G::Places,T::Gold,1,TEXT("exit"));
  // ---- team
  Add(TEXT("revive1"),TEXT("GET UP"),TEXT("Revive a teammate."),G::Team,T::Bronze,1,TEXT("revive"));
  Add(TEXT("revive25"),TEXT("FIELD MEDIC"),TEXT("Revive teammates 25 times."),G::Team,T::Gold,25,TEXT("revive"));
  Add(TEXT("revivelow"),TEXT("YOU FIRST"),TEXT("Revive a teammate with 25 health or less of your own."),G::Team,T::Silver,1,TEXT("heart"));
  Add(TEXT("alone"),TEXT("STAY LIT"),TEXT("Be the last one standing and clear the wave."),G::Team,T::Gold,1,TEXT("lamp"));
  Add(TEXT("crew"),TEXT("NOBODY GOES DOWN"),TEXT("Clear 5 waves in a row with a teammate and no one going down."),G::Team,T::Silver,5,TEXT("team"));
  Add(TEXT("full4"),TEXT("FULL HOUSE"),TEXT("Clear a wave with 4 or more survivors."),G::Team,T::Bronze,1,TEXT("team"));
  Add(TEXT("exitall"),TEXT("LEAVE NO ONE"),TEXT("Escape with a teammate and everyone on their feet."),G::Team,T::Silver,1,TEXT("team"));
  // ---- bosses and special infected
  Add(TEXT("boss6"),TEXT("TIME OF DEATH"),TEXT("Help bring down Patient Zero in Rockledge."),G::Killing,T::Gold,1,TEXT("town"));
  Add(TEXT("boss5"),TEXT("PUT HIM OUT"),TEXT("Help bring down the Foreman in Pinewood."),G::Killing,T::Gold,1,TEXT("flame"));
  Add(TEXT("boss3"),TEXT("DEAD AIR"),TEXT("Help bring down the Operator in Skybreak."),G::Killing,T::Gold,1,TEXT("snow"));
  Add(TEXT("boss4"),TEXT("END OF SERVICE"),TEXT("Help bring down the Motorman in Harrow Street."),G::Killing,T::Gold,1,TEXT("train"));
  Add(TEXT("bossclean"),TEXT("STILL STANDING"),TEXT("Bring down a boss without going down during the wave."),G::Survival,T::Silver,1,TEXT("shield"));
  Add(TEXT("sorts3"),TEXT("SPECIAL TREATMENT"),TEXT("Kill a brute, a screamer and a bloater in one match."),G::Killing,T::Silver,3,TEXT("skull"));
  Add(TEXT("specials25"),TEXT("PEST CONTROL"),TEXT("Kill 25 screamers or bloaters."),G::Killing,T::Silver,25,TEXT("skull"));
  // ---- the long night
  Add(TEXT("streak25"),TEXT("NO MERCY"),TEXT("Kill 25 infected without being hurt once."),G::Killing,T::Bronze,25,TEXT("flame"));
  Add(TEXT("streak50"),TEXT("NIGHT TERROR"),TEXT("Kill 50 infected without being hurt once."),G::Killing,T::Silver,50,TEXT("flame"));
  Add(TEXT("streak100"),TEXT("UNTOUCHABLE"),TEXT("Kill 100 infected without being hurt once."),G::Killing,T::Gold,100,TEXT("flame"));
  Add(TEXT("streak200"),TEXT("NOTHING CAN TOUCH YOU"),TEXT("Kill 200 infected without being hurt once."),G::Killing,T::Blackout,200,TEXT("flame"));
  Add(TEXT("elite1"),TEXT("SOMETHING EXTRA"),TEXT("Kill an elite: plated, blazing, charged or leech."),G::Killing,T::Bronze,1,TEXT("elite"));
  Add(TEXT("elite50"),TEXT("ONLY THE BEST"),TEXT("Kill 50 elites."),G::Killing,T::Gold,50,TEXT("elite"));
  Add(TEXT("elites4"),TEXT("ONE OF EACH"),TEXT("Kill a plated, a blazing, a charged and a leech elite in one match."),G::Killing,T::Silver,4,TEXT("elite"));
  Add(TEXT("bosses4"),TEXT("THE WHOLE STAFF"),TEXT("Help bring down the Motorman, the Foreman, the Operator and Patient Zero."),G::Killing,T::Gold,4,TEXT("boss"));
  Add(TEXT("boss10"),TEXT("BAD EMPLOYER"),TEXT("Help bring down 10 bosses."),G::Killing,T::Gold,10,TEXT("boss"));
  Add(TEXT("bossdouble"),TEXT("OUT OF TOWN"),TEXT("Bring down a boss a long way from home."),G::Killing,T::Gold,1,TEXT("boss"),true);
  Add(TEXT("close10"),TEXT("TOO CLOSE FOR COMFORT"),TEXT("Kill 10 infected within arm's reach with 25 health or less."),G::Survival,T::Silver,10,TEXT("heart"),true);
  Add(TEXT("job1"),TEXT("ODD JOB"),TEXT("Finish a job during a wave."),G::Survival,T::Bronze,1,TEXT("job"));
  Add(TEXT("job10"),TEXT("STEADY WORK"),TEXT("Finish 10 jobs."),G::Survival,T::Silver,10,TEXT("job"));
  Add(TEXT("job50"),TEXT("WORKAHOLIC"),TEXT("Finish 50 jobs."),G::Survival,T::Gold,50,TEXT("job"));
  Add(TEXT("boon1"),TEXT("SOMETHING FOR THE ROAD"),TEXT("Pick a boon on the train."),G::Survival,T::Bronze,1,TEXT("boon"));
  Add(TEXT("boon3"),TEXT("ALL IN"),TEXT("Take the same boon three times in one match."),G::Survival,T::Gold,3,TEXT("boon"));
  Add(TEXT("load1"),TEXT("SPECIAL DELIVERY"),TEXT("Put special rounds in a gun."),G::Arsenal,T::Bronze,1,TEXT("forge"));
  Add(TEXT("loads4"),TEXT("PICK YOUR POISON"),TEXT("Load fire, shock, frost and blast rounds in one match."),G::Arsenal,T::Gold,4,TEXT("forge"));
  Add(TEXT("lap1"),TEXT("FULL CIRCLE"),TEXT("Finish a lap of the night line."),G::Survival,T::Gold,1,TEXT("lap"));
  Add(TEXT("lap3"),TEXT("NO LAST STOP"),TEXT("Finish 3 laps of the night line in one match."),G::Survival,T::Blackout,3,TEXT("lap"));
  Add(TEXT("lastline"),TEXT("MORNING, FINALLY"),TEXT("Finish the night line: win the last stand in Rockledge."),G::Survival,T::Blackout,1,TEXT("dawn"));
  Add(TEXT("guard10"),TEXT("GUARDIAN"),TEXT("Kill 10 infected that were on top of a badly hurt teammate."),G::Team,T::Silver,10,TEXT("shield"));
  // Standing back while the team does the work does not count, and the card says so.
  for(auto& F:L)for(const auto& O:Oaths)if(F.Id==FName(O.Id))F.Line+=FString::Printf(TEXT(" Needs %d kills of your own%s."),O.Kills,F.Goal>1?TEXT(" each wave"):TEXT(""));
  return L;}();
 return All;
}
constexpr int32 OathCount=UE_ARRAY_COUNT(Oaths);
static int32 FeatIndex(FName Id){static const TMap<FName,int32> Map=[]{TMap<FName,int32> M;for(int32 i=0;i<Feats().Num();i++)M.Add(Feats()[i].Id,i);return M;}();const int32* At=Map.Find(Id);return At?*At:-1;}
// ---- the save file: plain lines, so one bad line costs only itself
// Tests and bots never touch a real player's progress, unless they were given a folder of their own.
static bool OwnSave(const TCHAR* Line){
 FString Own;const bool Bot=FParse::Param(Line,TEXT("LitTest"))||FParse::Param(Line,TEXT("LitSoak"))||FParse::Param(Line,TEXT("CareerTest"))||FCString::Stristr(Line,TEXT("-LitRun="));
 return !FParse::Param(Line,TEXT("FeatTest"))&&!FParse::Param(Line,TEXT("UpgradeTest"))&&!FParse::Param(Line,TEXT("SpecialTest"))&&!FParse::Param(Line,TEXT("BossTest"))&&(!Bot||FParse::Value(Line,TEXT("userdir="),Own));
}
struct FFeatBook {
 TArray<int32> Have;TArray<int64> When;TSet<FString> Seen;TArray<int32> Fresh;TArray<FMoment> Told;FCallout Call;bool Dirty=false,Paper=true;double SaveAt=0;
 static FString Path(){return FPaths::ProjectSavedDir()/TEXT("Achievements.txt");}
 FFeatBook(){
  Have.SetNumZeroed(Feats().Num());When.SetNumZeroed(Feats().Num());
  Paper=!IsRunningDedicatedServer()&&!Night::Hosting()&&OwnSave(FCommandLine::Get());
  if(Paper&&!Read(Path(),Have,When,Seen))Read(Path()+TEXT(".bak"),Have,When,Seen);
 }
 static const TCHAR* Title(){return TEXT("STAY LIT ACHIEVEMENTS 1");}
 static bool Read(const FString& File,TArray<int32>& Counts,TArray<int64>& Times,TSet<FString>& Been){
  TArray<FString> Lines;if(!FPaths::FileExists(File)||!FFileHelper::LoadFileToStringArray(Lines,*File)||Lines.IsEmpty()||Lines[0].TrimStartAndEnd()!=Title())return false;
  for(int32 i=1;i<Lines.Num();i++){
   const FString L=Lines[i].TrimStartAndEnd();if(L.StartsWith(TEXT("place "))){if(L.Len()<64)Been.Add(L.Mid(6));continue;}
   TArray<FString> V;L.ParseIntoArrayWS(V);if(V.Num()!=3||!V[1].IsNumeric()||!V[2].IsNumeric())continue;const int32 At=FeatIndex(FName(*V[0]));if(At<0)continue;
   Counts[At]=FMath::Max(Counts[At],FMath::Clamp(FCString::Atoi(*V[1]),0,Feats()[At].Goal));const int64 T=FCString::Atoi64(*V[2]);
   if(T>0&&T<FDateTime::MaxValue().GetTicks()&&(!Times[At]||T<Times[At]))Times[At]=T;
  }
  return true;
 }
 void Save(){
  if(!Dirty)return;Dirty=false;if(!Paper)return;
  // Two games can be open on one computer. Keep the better of what is there and what is here.
  if(!AccountHolds())Read(Path(),Have,When,Seen);
  FString Out=FString(Title())+LINE_TERMINATOR;for(int32 i=0;i<Have.Num();i++)if(Have[i]||When[i])Out+=FString::Printf(TEXT("%s %d %lld"),*Feats()[i].Id.ToString(),Have[i],When[i])+LINE_TERMINATOR;
  for(const auto& P:Seen)Out+=TEXT("place ")+P+LINE_TERMINATOR;
  const FString File=Path(),Temp=File+FString::Printf(TEXT(".%u.tmp"),FPlatformProcess::GetCurrentProcessId());auto& Files=IFileManager::Get();
  if(!FFileHelper::SaveStringToFile(Out,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)){UE_LOG(LogTemp,Warning,TEXT("FEATS could not be saved"));Dirty=true;return;}
  if(Files.FileExists(*File))Files.Copy(*(File+TEXT(".bak")),*File,true);
  if(!Files.Move(*File,*Temp,true)){UE_LOG(LogTemp,Warning,TEXT("FEATS could not be saved"));Files.Delete(*Temp,false,true,true);Dirty=true;}
 }
 void Reach(int32 At,int32 Value){
  if(At<0||When[At])return;const int32 Goal=Feats()[At].Goal;Value=FMath::Min(Value,Goal);if(Value<=Have[At])return;
  Have[At]=Value;const double Now=FPlatformTime::Seconds();if(!Dirty){Dirty=true;SaveAt=Now+15;}
  if(Value>=Goal){When[At]=FDateTime::Now().GetTicks();Fresh.Add(At);SaveAt=FMath::Min(SaveAt,Now+1);UE_LOG(LogTemp,Display,TEXT("FEAT earned %s"),*Feats()[At].Name);}
 }
 void Reach(const TCHAR* Id,int32 Value){Reach(FeatIndex(Id),Value);}
 void Add(const TCHAR* Id,int32 More=1){const int32 At=FeatIndex(Id);if(At>=0)Reach(At,Have[At]+More);}
 void Say(const FString& S,int32 Level,bool Step=true,int32 Count=0){Call={S,FMath::Clamp(Level,1,5),FPlatformTime::Seconds(),Step,Count};}
 // A medal of the same kind that is still waiting gives way to the newer one.
 void Tell(FMoment M){if(!Paper&&IsRunningDedicatedServer())return;M.At=FPlatformTime::Seconds();if(M.Size<3)Told.RemoveAll([&](const FMoment& O){return O.Kind==M.Kind&&O.Size<3;});if(Told.Num()<12)Told.Add(MoveTemp(M));}
 // Rockledge had another name until v0.33.0. Files and accounts keep that one, so that no visit is lost.
 static FString PlaceKey(int32 Map,const TCHAR* Name){return FString::Printf(TEXT("%d %s"),Map,*FString(Name).Replace(TEXT("ROCKLEDGE"),TEXT("BLACK") TEXT("RIDGE")));}
 void Visit(int32 Map,const TCHAR* Name){
  bool New;Seen.Add(PlaceKey(Map,Name),&New);if(New)return;
  if(!Dirty){Dirty=true;SaveAt=FPlatformTime::Seconds()+15;}
  TSet<FString> Had;for(const auto& P:Places)if(P.Map==Map&&Seen.Contains(PlaceKey(Map,P.Name)))Had.Add(P.Name);
  Reach(*FString::Printf(TEXT("tour%d"),Map),Had.Num());
 }
};
static FFeatBook& Book(){static FFeatBook B;return B;}
// ---- one match, as the local survivor played it
struct FFeatMatch {
 TWeakObjectPtr<const ARunner> Who;bool In=false,Bought=false;uint32 Marks=0;int32 Wave=0,Sorts=0,Elites=0,Loads=0,Played=0,Chain=0,Clean=0,HeadRow=0,Runs[OathCount]={};double LastKill=-99;float LampFor=0,RoofFor=0,Combo=0,Poll=0;
 void Restart(const ARunner* P){*this=FFeatMatch();Who=P;}
 // An upgrade stays bought, so that rule cannot start over in the same match.
 bool Lost(const FOath& O) const {return O.Break&MUpgrade&&Who.IsValid()&&(Who->Rank||Who->Perks||Who->Mods);}
 bool Fits(const FOath& O,int32 Crew) const {return !(Marks&O.Break)&&!Lost(O)&&Crew>=O.Crew;}
};
static FFeatMatch& Match(){static FFeatMatch M;return M;}
static const TCHAR* StreakName(int32 N);static void HeadsMedal(int32 Row);static void BossMedal(int32 Home);static void RescueMedal(const FString& Name,bool Revived);static void CleanMedal(int32 Wave,int32 Kills); // Rewards.inl
// The counts of a chain that earn a riff. The kills between them get a single chug.
static bool Reached(int32 Was,int32 Now){for(int32 Mark:{2,3,5,8,12,16,20,30,40})if(Was<Mark&&Now>=Mark)return true;return false;}
static void KillNews(FFeatMatch& M,int32 A,int32 Metres,double Now){
 auto& B=Book();const int32 Kills=A&255,Heads=(A>>8)&255,Brutes=(A>>16)&15,Line=(A>>20)&7,Tool=(A>>23)&7,Flags=(A>>26)&15;if(!Kills)return;
 M.Chain=Now-M.LastKill<=ChainGap?M.Chain+Kills:Kills;M.LastKill=Now;M.Clean+=Kills;M.HeadRow=Heads==Kills?M.HeadRow+Heads:0;
 for(const TCHAR* Id:{TEXT("chain2"),TEXT("chain3"),TEXT("chain5"),TEXT("chain8"),TEXT("chain12")})B.Reach(Id,M.Chain);
 for(const TCHAR* Id:{TEXT("kills100"),TEXT("kills1000"),TEXT("kills5000")})B.Add(Id,Kills);
 for(const TCHAR* Id:{TEXT("heads50"),TEXT("heads500")})B.Add(Id,Heads);
 B.Reach(TEXT("headrow10"),M.HeadRow);B.Reach(TEXT("headrow25"),M.HeadRow);B.Reach(TEXT("clean40"),M.Clean);
 if(Brutes){B.Add(TEXT("brute1"),Brutes);B.Add(TEXT("brute25"),Brutes);if(Tool==0)B.Add(TEXT("brutepick"));}
 static const TCHAR* Guns[]={TEXT("pick100"),nullptr,TEXT("pistol250"),TEXT("shotgun250"),TEXT("ray500"),TEXT("rifle500")};if(Tool<6&&Guns[Tool])B.Add(Guns[Tool],Kills);
 if(Line>1){B.Reach(TEXT("line2"),Line);B.Add(TEXT("lines50"));if(Tool==5)B.Reach(TEXT("line3"),Line);if(Flags&1)B.Add(TEXT("airborne"));}
 if(Tool==3)B.Reach(TEXT("blast3"),Kills);if(Tool==4)B.Reach(TEXT("ray4"),Kills);
 if(Tool==2&&Metres>=40)B.Add(TEXT("long40"));if(Heads&&Metres>=60)B.Add(TEXT("long60"));
 if(Flags&2)B.Add(TEXT("last25"),Kills);if(Flags&4)B.Add(TEXT("under50"),Kills);
 if(M.HeadRow>=5&&Heads){const int32 Was=M.HeadRow-Heads;for(int32 Mark:{5,10,15,20,30,40,50,75,100})if(Was<Mark&&M.HeadRow>=Mark)HeadsMedal(Mark);}
 static const TCHAR* Names[]={TEXT(""),TEXT(""),TEXT("DOUBLE KILL"),TEXT("TRIPLE KILL"),TEXT("QUAD KILL"),TEXT("BODY COUNT x5"),TEXT("MASSACRE x6"),TEXT("MASSACRE x7"),TEXT("BLOODBATH x8"),TEXT("BLOODBATH x9"),TEXT("UNSTOPPABLE x10"),TEXT("UNSTOPPABLE x11")};
 if(Line>1&&M.Chain<Line+3)B.Say(FString::Printf(TEXT("COLLATERAL x%d"),Line),FMath::Min(4,Line),true,M.Chain);
 else if(M.Chain>1)B.Say(M.Chain<12?FString(Names[M.Chain]):FString::Printf(TEXT("TOTAL BLACKOUT x%d"),M.Chain),M.Chain>=12?5:M.Chain>=8?4:M.Chain>=5?3:M.Chain>=3?2:1,Reached(M.Chain-Kills,M.Chain),M.Chain);
 else if(Heads&&Metres>=45)B.Say(FString::Printf(TEXT("LONG SHOT %d m"),Metres),2);
}
static void ClearNews(FFeatMatch& M,const AField* S,int32 A,int32 Packed){
 auto& B=Book();const int32 Wave=A&255,Up=(A>>8)&63,Crew=(A>>14)&63,Life=(A>>20)&127,Kills=Packed>>16;M.Marks|=uint32(Packed&0xffff);
 if(!M.In){M.Marks=0;return;}M.In=false;M.Played++;if(M.Marks&MSpent)M.Bought=true;const bool Down=(M.Marks&MDown)!=0;
 for(const TCHAR* Id:{TEXT("wave5"),TEXT("wave10"),TEXT("wave15"),TEXT("wave20")})B.Reach(Id,M.Played);B.Reach(*FString::Printf(TEXT("ten%d"),S->District),M.Played);B.Add(TEXT("waves100"));if(S->Difficulty>=3)B.Reach(TEXT("nightmare10"),M.Played);
 if(Life>0&&Life<=15)B.Add(TEXT("thread"));if(FDateTime::Now().GetHour()==3)B.Add(TEXT("witching"));
 if(Wave>=3&&Kills>=5&&!(M.Marks&MHurt))CleanMedal(Wave,Kills);
 if(M.Marks&MAlone&&!Down&&Up==1&&Crew>1)B.Add(TEXT("alone"));if(Crew>=4)B.Add(TEXT("full4"));
 for(int32 i=0;i<OathCount;i++){const auto& O=Oaths[i];
  if(!M.Fits(O,Crew)||Kills<O.Kills)M.Runs[i]=0;else if(Wave>=O.From)B.Reach(O.Id,++M.Runs[i]);}
 M.Marks=0;
}
static void StatNews(const AField* S,uint8 Kind,int32 A,int32 N,double Now); // Stats.inl
static void FeatNews(ARunner* P,uint8 Kind,int32 A,int32 N,double Now){
 auto& M=Match();auto& B=Book();const auto S=P->GetWorld()->GetGameState<AField>();if(!S||S->District<0||S->Stage)return;if(M.Who.Get()!=P)M.Restart(P);StatNews(S,Kind,A,N,Now);
 switch(Kind){
 case NFresh:M.Restart(P);break;
 case NStart:M.Marks&=MKeep;M.LampFor=M.RoofFor=0;M.Wave=A;M.In=N!=0;if(!M.In)FMemory::Memzero(M.Runs);break;
 case NMark:M.Marks|=uint32(A);break;
 case NKill:KillNews(M,A,N,Now);break;
 case NHurt:M.Clean=0;break;
 case NClear:ClearNews(M,S,A,N);break;
 case NExit:
  if(!M.Played)break;B.Add(*FString::Printf(TEXT("exit%d"),S->District));if(A<=5)B.Add(TEXT("exitlate"));
  if(M.Played>=5&&!M.Bought&&!(M.Marks&MSpent))B.Add(TEXT("exitbare"));if((N&255)>1&&(N&255)==(N>>8))B.Add(TEXT("exitall"));break;
 case NBuy:M.Bought=true;if(A==3&&N&2)B.Add(TEXT("raybuy"));if(N&1)B.Add(TEXT("depot10"));break;
 case NStash:B.Add(TEXT("stash50"));break;
 case NBurn:B.Add(TEXT("burn"));B.Add(TEXT("burn10"));break;
 case NRevive:B.Add(TEXT("revive1"));B.Add(TEXT("revive25"));if(A<=25)B.Add(TEXT("revivelow"));RescueMedal(FString(),true);break;
 case NBoss:P->CareerGain(500);B.Add(*FString::Printf(TEXT("boss%d"),A));if(N)B.Add(TEXT("bossclean"));{int32 Met=0;for(const TCHAR* Id:{TEXT("boss3"),TEXT("boss4"),TEXT("boss5"),TEXT("boss6")})Met+=FeatDone(FeatIndex(Id));B.Reach(TEXT("bosses4"),Met);B.Add(TEXT("boss10"));if(A!=S->District)B.Add(TEXT("bossdouble"));}BossMedal(A);break;
 case NSpecial:M.Sorts|=A&7;B.Reach(TEXT("sorts3"),FMath::CountBits(uint64(M.Sorts)));B.Add(TEXT("specials25"),N);break;
 }
}
// ---- what the screens ask for
int32 FeatCount(int32 i){return !Feats().IsValidIndex(i)?0:FeatDone(i)?Feats()[i].Goal:Book().Have[i];}
bool FeatDone(int32 i){return Feats().IsValidIndex(i)&&Book().When[i]!=0;}
FDateTime FeatWhen(int32 i){return FDateTime(Feats().IsValidIndex(i)?Book().When[i]:0);}
int32 FeatPoints(ETier T){static const int32 Worth[]={10,25,50,100};return Worth[FMath::Min(int32(T),3)];}
int32 FeatScore(){int32 N=0;for(int32 i=0;i<Feats().Num();i++)if(FeatDone(i))N+=FeatPoints(Feats()[i].Tier);return N;}
int32 FeatScoreMost(){static const int32 Most=[]{int32 N=0;for(const auto& F:Feats())N+=FeatPoints(F.Tier);return N;}();return Most;}
struct FFeatRank {const TCHAR* Name;int32 Part;}; // percent of every point there is
static const FFeatRank FeatRanks[]={{TEXT("FRESH MEAT"),0},{TEXT("SURVIVOR"),3},{TEXT("NIGHT WATCH"),10},{TEXT("HARD TARGET"),20},{TEXT("UNDERTAKER"),35},{TEXT("NIGHTMARE"),55},{TEXT("THE LAST LIGHT"),80},{TEXT("KEEPER OF THE LIGHT"),100}};
static int32 RankNeeds(int32 i){return FMath::DivideAndRoundUp(FeatRanks[i].Part*FeatScoreMost(),100);}
static int32 RankNow(){int32 At=0;const int32 Score=FeatScore();for(int32 i=1;i<int32(UE_ARRAY_COUNT(FeatRanks));i++)if(Score>=RankNeeds(i))At=i;return At;}
FString FeatTitle(){return FeatRanks[RankNow()].Name;}
FString FeatTitleNext(int32& Need){const int32 i=RankNow()+1;Need=0;if(i>=int32(UE_ARRAY_COUNT(FeatRanks)))return FString();Need=RankNeeds(i)-FeatScore();return FeatRanks[i].Name;}
const TCHAR* FeatGroupName(EFeatGroup G){static const TCHAR* N[]={TEXT("KILLING"),TEXT("PRECISION"),TEXT("ARSENAL"),TEXT("SURVIVAL"),TEXT("CHALLENGES"),TEXT("PLACES"),TEXT("TEAM")};return G<EFeatGroup::Groups?N[int32(G)]:TEXT("");}
TArray<FFeatRun> FeatRuns(const ARunner* P){
 TArray<FFeatRun> Out;const auto S=P?P->GetWorld()->GetGameState<AField>():nullptr;if(!S||S->District<0||S->Phase>=2)return Out;const auto& M=Match();if(M.Who.Get()!=P)return Out;
 const int32 Next=S->Phase==1?S->Wave:S->Wave+1,Left=S->Marathon?MAX_int32:FMath::Max(0,6-Next);TArray<float> Rank;
 int32 Crew=0;for(TActorIterator<ARunner> R(P->GetWorld());R;++R)Crew++;
 for(int32 i=0;i<OathCount;i++){const auto& O=Oaths[i];const int32 At=FeatIndex(O.Id);const auto& F=Feats()[At];if(FeatDone(At)||M.Lost(O)||Crew<O.Crew)continue;
  FFeatRun R;R.Feat=At;R.Broken=(M.Marks&(S->Phase==1?~0u:uint32(MKeep))&O.Break)!=0||(S->Phase==1&&!M.In);const int32 Run=R.Broken?0:M.Runs[i];
  if(Next<O.From&&!R.Broken)R.Now=FString::Printf(TEXT("from wave %d"),O.From);
  else if(R.Broken)R.Now=TEXT("starts again next wave");
  else R.Now=FString::Printf(TEXT("wave %d of %d"),FMath::Min(Run+1,F.Goal),F.Goal);
  if(F.Goal-Run>Left)continue; // extraction ends after wave 5
  const float Key=(R.Broken?0:1)+Run/float(F.Goal);int32 Put=0;while(Put<Rank.Num()&&Rank[Put]>=Key)Put++;Rank.Insert(Key,Put);Out.Insert(R,Put);}
 return Out;
}
bool TakeFeat(int32& i){auto& B=Book();if(B.Fresh.IsEmpty())return false;i=B.Fresh[0];B.Fresh.RemoveAt(0);return true;}
FCallout NowCallout(){return Book().Call;}
bool TakeMoment(FMoment& Out){auto& B=Book();if(B.Told.IsEmpty())return false;Out=B.Told[0];B.Told.RemoveAt(0);return true;}
static void GrantFeat(const FString& Id){const int32 At=FeatIndex(FName(*Id));if(At>=0)Book().Reach(At,Feats()[At].Goal);else UE_LOG(LogTemp,Warning,TEXT("FEAT unknown %s"),*Id);}
}
// ---- the server's side
void ARunner::Feat_Implementation(uint8 Kind,int32 A,int32 B){if(Ours()&&!Hosting())Lit::FeatNews(this,Kind,A,B,GetWorld()->GetTimeSeconds());}
void ARunner::FeatMark(int32 Bits){if(!HasAuthority()||!GetController()||(FeatBits&Bits)==Bits)return;FeatBits|=Bits;Feat(Lit::NMark,Bits,0);}
void ARunner::FeatFresh(){FeatBits=0;FeatKills=0;FeatIn=false;if(HasAuthority()&&GetController())Feat(Lit::NFresh,0,0);}
void ARunner::FeatHurt(){
 if(!HasAuthority()||!GetController())return;FeatMark(Lit::MHurt);Feat(Lit::NHurt,0,0);
 if(Life<=0){FeatMark(Lit::MDown);for(TActorIterator<ARunner> R(GetWorld());R;++R)R->FeatMark(Lit::MTeamDown);}
}
void ARunner::FeatBuy(int32 Which){
 using namespace Lit;const bool Gun=Which==3&&!(Owned&16);FeatMark(MSpent|(Which==0||Which==6?MHeal:0)|(Which>=4?MUpgrade:0));Feat(NBuy,Which,(AtCrate()==2?1:0)|(Gun?2:0));
}
// Every kill from one shot, told in one message.
struct FFeatShot;static void ShotMedals(ARunner* P,const FFeatShot& T);static void StreakMedal(ARunner* P);static void CloseLook(const AHollow* Z,TWeakObjectPtr<ARunner>& Saved); // Rewards.inl
struct FFeatShot {TWeakObjectPtr<ARunner> Saved;double Near=1e9;int32 Kills=0,Heads=0,Brutes=0,Line=0,Sorts=0,Specials=0;double Far=0;void Fell(const AHollow* Z,bool Head,double Distance){Kills++;Heads+=Head;Brutes+=Z->Heavy();if(Z->Kind==Brute)Sorts|=1;if(Z->Kind==Screamer||Z->Kind==Bloater){Specials++;Sorts|=Z->Kind==Screamer?2:4;}Far=FMath::Max(Far,Distance);if(Distance>0)Near=FMath::Min(Near,Distance);if(!Saved.IsValid())CloseLook(Z,Saved);}};
static void FeatShot(ARunner* P,const FFeatShot& T,int32 Tool,bool Last){
 P->FeatMark((1<<Tool)|(T.Heads<T.Kills?Lit::MBody:0));if(!T.Kills||!P->GetController())return;P->FeatKills+=T.Kills;
 const int32 Flags=(P->GetCharacterMovement()->IsFalling()?1:0)|(Last?2:0)|(FeetOf(P).Z<-60||(P->GetWorld()->GetGameState<AField>()&&P->GetWorld()->GetGameState<AField>()->District==4)?4:0);
 P->Feat(Lit::NKill,FMath::Min(T.Kills,255)|FMath::Min(T.Heads,255)<<8|FMath::Min(T.Brutes,15)<<16|FMath::Min(T.Line,7)<<20|Tool<<23|Flags<<26,FMath::FloorToInt(T.Far*.01));if(T.Sorts)P->Feat(Lit::NSpecial,T.Sorts,T.Specials);ShotMedals(P,T);
}
// Kills made by a blast that a survivor set off. No gun gets the credit, and it spoils no rule about guns or head shots.
static void FeatBlast(ARunner* P,int32 Kills,int32 Heavies,double Far){
 if(!Kills||!P->GetController())return;P->FeatKills+=Kills;P->Feat(Lit::NKill,FMath::Min(Kills,255)|FMath::Min(Heavies,15)<<16|1<<23,FMath::FloorToInt(Far*.01));StreakMedal(P);
}
static void FeatWave(AField* S,bool Start){
 int32 Up=0,Crew=0;for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(R->GetController()){Crew++;Up+=R->Life>0;}
 for(TActorIterator<ARunner> R(S->GetWorld());R;++R){if(!R->GetController())continue;
  if(Start){R->FeatBits&=Lit::MKeep;R->FeatKills=0;R->FeatIn=R->Life>0;R->Feat(Lit::NStart,S->Wave,R->FeatIn);continue;}
  if(R->FeatIn)R->Feat(Lit::NClear,FMath::Min(S->Wave,255)|FMath::Min(Up,63)<<8|FMath::Min(Crew,63)<<14|FMath::Clamp(R->Life,0,100)<<20,(R->FeatBits&0xffff)|FMath::Min(R->FeatKills,32767)<<16);
  R->FeatIn=false;R->FeatBits=0;R->FeatKills=0;}
}
static void FeatExit(AField* S){
 int32 Up=0,Crew=0;for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(R->GetController()){Crew++;Up+=R->Life>0;}
 for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(R->GetController())R->Feat(Lit::NExit,FMath::CeilToInt(FMath::Max(0.f,S->Clock)),Up|Crew<<8);
}
// The last one standing in a team, checked while a wave runs.
static void FeatAlone(AField* S,int32 Alive,int32 Players){if(S->Phase==1&&Alive==1&&Players>1)for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(R->Life>0&&R->FeatIn)R->FeatMark(Lit::MAlone);}
// ---- things only the player's own game knows, and saving
void ARunner::FeatStep(float D){
 using namespace Lit;auto& B=Book();if(B.Dirty&&FPlatformTime::Seconds()>B.SaveAt){B.Save();if(B.Dirty)B.SaveAt=FPlatformTime::Seconds()+15;}
 const auto S=GetWorld()->GetGameState<AField>();if(!S||S->District<0||S->Phase>=3||UGameplayStatics::IsGamePaused(this))return;auto& M=Match();if(M.Who.Get()!=this)M.Restart(this);if(Life<=0){M.Combo=0;return;}
 M.Combo=S->Combo>=5&&GetWorld()->GetTimeSeconds()-M.LastKill<8?M.Combo+D:0;B.Reach(TEXT("combo30"),int32(M.Combo));B.Reach(TEXT("combo90"),int32(M.Combo));
 if(M.In&&S->Phase==1){if(Zoom>.6f)M.Marks|=MAim;if(Lamp->IsVisible()&&(M.LampFor+=D)>3)M.Marks|=MLamp;}
 if((M.Poll-=D)>0)return;M.Poll=.25f;
 if(M.In&&S->Phase==1&&!(M.Marks&MRoof)&&Indoors()&&(M.RoofFor+=.25f)>3)M.Marks|=MRoof;
 B.Reach(TEXT("cash25"),Cash);if((Owned&61)==61&&Rank>=4&&(Perks&3)==3)B.Reach(TEXT("loaded"),1);
 if(const auto Here=PlaceAt(S->District,FeetOf(this)+FVector(0,0,20)))B.Visit(S->District,Here->Name);
}
void ARunner::FeatSave(){if(Ours()&&!Hosting())Lit::Book().Save();}
// -FeatTest: feeds a made-up match through the same path and checks what it earned. Nothing is saved.
static void FeatTest(ARunner* P,AField* S){
 using namespace Lit;static bool Ran=false;if(Ran)return;Ran=true;int32 Bad=0;auto& B=Book();auto& M=Match();
 const auto Check=[&](const TCHAR* Name,int32 Got,int32 Want){Bad+=Got!=Want;UE_LOG(LogTemp,Display,TEXT("FEAT %s %s got %d want %d"),Got==Want?TEXT("PASS"):TEXT("FAIL"),Name,Got,Want);};
 const auto Has=[&](const TCHAR* Id){return int32(FeatDone(FeatIndex(Id)));};
 const auto Wipe=[&]{for(int32& V:B.Have)V=0;for(int64& V:B.When)V=0;B.Fresh.Reset();B.Seen.Reset();};
 const auto Kill=[&](int32 Kills,int32 Heads,int32 Tool,int32 Line,int32 Metres,double At){FeatNews(P,NKill,Kills|Heads<<8|Line<<20|Tool<<23,Metres,At);};
 S->Clock=90;P->Immunity=1e6f;Wipe();
 {TSet<FName> Ids;for(const auto& F:Feats())Ids.Add(F.Id);Check(TEXT("different ids"),Ids.Num(),Feats().Num());int32 Lost=0;for(const auto& O:Oaths)Lost+=FeatIndex(O.Id)<0;Check(TEXT("rules without an achievement"),Lost,0);}
 P->FeatFresh();Kill(1,1,2,0,10,100);Check(TEXT("one kill is no chain"),Has(TEXT("chain2")),0);Kill(1,0,2,0,41,101.4);Check(TEXT("double"),Has(TEXT("chain2")),1);Check(TEXT("long pistol"),Has(TEXT("long40")),1);
 Kill(1,0,2,0,10,103);Check(TEXT("too slow for a triple"),Has(TEXT("chain3")),0);Kill(3,0,5,3,10,103.5);Check(TEXT("threaded"),Has(TEXT("line3")),1);Check(TEXT("triple"),Has(TEXT("chain3")),1);Check(TEXT("kills so far"),FeatCount(FeatIndex(TEXT("kills100"))),6);
 Kill(10,10,2,0,10,110);Check(TEXT("ten heads in a row"),Has(TEXT("headrow10")),1);
 // Whole waves through the server's own calls.
 const int32 Phase=S->Phase,Wave=S->Wave;const bool Endless=S->Marathon;S->Marathon=true;
 const auto Play=[&](int32 Tool,int32 Marks){S->Wave++;S->Phase=1;FeatWave(S,true);P->FeatMark((1<<Tool)|Marks);P->FeatKills=9;FeatWave(S,false);S->Phase=0;};
 P->FeatFresh();S->Wave=0;for(int32 i=0;i<4;i++)Play(2,0);Check(TEXT("four pistol waves"),FeatCount(FeatIndex(TEXT("onlypistol"))),4);Play(3,0);Check(TEXT("a shotgun spoils it"),Has(TEXT("onlypistol")),0);Check(TEXT("five waves"),Has(TEXT("wave5")),1);
 for(int32 i=0;i<5;i++)Play(2,0);Check(TEXT("five pistol waves"),Has(TEXT("onlypistol")),1);Check(TEXT("no scratch"),Has(TEXT("nohurt3")),1);Check(TEXT("no upgrades to ten"),Has(TEXT("noupgrade")),1);
 Wipe();P->FeatFresh();S->Wave=0;for(int32 i=0;i<4;i++)Play(2,0);P->FeatMark(MSpent|MUpgrade);Play(2,0);Check(TEXT("shopping in the break counts"),Has(TEXT("nobuy")),0);
 Wipe();P->FeatFresh();S->Wave=14;P->FeatKills=9;S->Phase=1;FeatWave(S,false);S->Phase=0;Check(TEXT("joined during a wave"),FeatCount(FeatIndex(TEXT("wave5"))),0);Play(2,0);Check(TEXT("joined at wave 15"),FeatCount(FeatIndex(TEXT("wave15"))),1);
 // The real hooks: being hurt, and a real shot.
 S->Wave++;S->Phase=1;FeatWave(S,true);const int32 Was=P->Life;P->Hurt(5,P->GetActorLocation());P->Life=Was;Check(TEXT("hurt is noticed"),(M.Marks&MHurt)!=0,1);
 if(auto Z=P->GetWorld()->SpawnActor<AHollow>(P->GetActorLocation()+P->GetActorForwardVector()*220,FRotator::ZeroRotator)){
  Z->Kind=Walker;Z->Make();Z->Health=1;P->Tool=2;P->Clip=5;P->ReloadTime=P->Cool=0;const int32 Before=FeatCount(FeatIndex(TEXT("pistol250")));P->Use(1,(Z->Chest()-P->Eye->GetComponentLocation()).Rotation());Check(TEXT("a real pistol kill"),FeatCount(FeatIndex(TEXT("pistol250")))-Before,1);Z->Destroy();}
 // The sound: riffs never overlap, twelve seconds between two cuts, and the riff takes over from a cut.
 {FVoiceRule V;Check(TEXT("the first cut plays"),V.Ask(false,100,1.6),1);Check(TEXT("no second cut after 11 s"),V.Ask(false,111,1.6),0);Check(TEXT("a cut again after 12 s"),V.Ask(false,112,1.6),1);Check(TEXT("the riff takes over from a cut"),V.Ask(true,112.5,4),1);
  Check(TEXT("one riff at a time"),V.Ask(true,115,4),0);V.CutAt=0;Check(TEXT("no cut during the riff"),V.Ask(false,116,1.6),0);Check(TEXT("a cut after the riff"),V.Ask(false,116.6,1.6),1);}
 // The long night: medals through the real call, and what they earn.
 {B.Told.Reset();P->Streak=0;for(int32 i=0;i<30;i++){P->Streak++;StreakMedal(P);}int32 Runs=0;for(const auto& Q:B.Told)Runs+=Q.Kind==MedalStreak;Check(TEXT("a streak medal waits only once"),Runs,1);Check(TEXT("streak of 25"),Has(TEXT("streak25")),1);Check(TEXT("not yet 50"),Has(TEXT("streak50")),0);
  P->Hurt(1,P->GetActorLocation());P->Life=Was;Check(TEXT("a scratch ends the streak"),P->Streak,0);for(int32 i=0;i<10;i++){P->Streak++;StreakMedal(P);}Check(TEXT("and ten starts again"),B.Told.Num()&&B.Told.Last().Kind==MedalStreak&&B.Told.Last().Name==StreakName(10),1);
  for(int32 E=ElitePlated;E<EliteCount;E++)P->Medal(MedalElite,E);Check(TEXT("one elite of each"),Has(TEXT("elites4")),1);P->Medal(MedalJob,JobHeads);Check(TEXT("a job"),Has(TEXT("job1")),1);P->Medal(MedalBoon,BoonMarrow|3<<8);Check(TEXT("the same boon three times"),Has(TEXT("boon3")),1);
  for(int32 E=LoadFire;E<LoadCount;E++)P->Medal(MedalForge,3|E<<8);Check(TEXT("every kind of round"),Has(TEXT("loads4")),1);P->Medal(MedalLap,1);Check(TEXT("a lap"),Has(TEXT("lap1")),1);Check(TEXT("not three laps"),Has(TEXT("lap3")),0);P->Medal(MedalFinale,1);Check(TEXT("the last stand"),Has(TEXT("lastline")),1);
  int32 Big=0;for(const auto& Q:B.Told)Big+=Q.Size==3;Check(TEXT("lap and finale take the screen"),Big,2);for(int32 k:{3,4,5})FeatNews(P,NBoss,k,1,200);Check(TEXT("three bosses"),FeatCount(FeatIndex(TEXT("bosses4"))),3);FeatNews(P,NBoss,6,1,200);Check(TEXT("all four bosses"),Has(TEXT("bosses4")),1);
  int32 Plain=0;for(const auto& F:Feats())Plain+=!FPaths::FileExists(FPaths::ProjectContentDir()/TEXT("Ward/UI/Rewards")/(F.Icon.ToString()+TEXT(".png")));Check(TEXT("emblems missing"),Plain,0);B.Told.Reset();}
 S->Phase=0;P->Cash=30000;P->FeatBits=0;if(P->AtCrate()){const int32 Had=P->Owned;P->Buy(3);Check(TEXT("bought the ray gun"),Has(TEXT("raybuy")),1);P->Owned=Had;}else UE_LOG(LogTemp,Display,TEXT("FEAT not at the crate, buying not checked"));
 // Every named area must hold somewhere a survivor can walk to.
 if(S->TownNav.IsValid()){auto& Nav=*S->TownNav;TArray<uint16> Cost;Nav.Search(Nav.Find(Gen+FVector(-260,160,-100),4),Cost);TSet<FString> All,Open;for(const auto& Q:Places)if(Q.Map==S->District)All.Add(Q.Name);
  for(int32 i=0;i<Nav.Nodes.Num();i++)if(Cost[i]!=FTownNav::Far)if(const auto Q=PlaceAt(S->District,Nav.Point(i)+FVector(0,0,20)))Open.Add(Q->Name);
  for(const auto& Q:All)if(!Open.Contains(Q))UE_LOG(LogTemp,Display,TEXT("FEAT nobody can reach %s"),*Q);Check(TEXT("named areas in reach"),Open.Num(),All.Num());}
 S->Phase=Phase;S->Wave=Wave;S->Marathon=Endless;P->Immunity=0;P->Cash=0;Wipe();P->FeatFresh();
 UE_LOG(LogTemp,Display,TEXT("FEAT TEST done, %d achievements worth %d, %d failed"),Feats().Num(),FeatScoreMost(),Bad);
}
