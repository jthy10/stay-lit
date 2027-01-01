#include "Campaign.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
// The five chapters as data, the save file and the spoken lines. What happens in each kind of beat is in Campaign.inl.
namespace Night {bool Hosting();}
namespace Story {
const TCHAR* ChapterName(int32 C){static const TCHAR* const N[Chapters]={TEXT("ROCKLEDGE"),TEXT("HARROW STREET"),TEXT("PINEWOOD"),TEXT("SKYBREAK RELAY"),TEXT("THE MERIDIAN")};return N[FMath::Clamp(C,0,Chapters-1)];}
const TCHAR* ChapterLine(int32 C){static const TCHAR* const N[Chapters]={TEXT("Two beers and a riot on the television."),TEXT("One line is still running, under all of it."),TEXT("A rumor with a helicopter."),TEXT("Nothing dead walks in that cold."),TEXT("Twelfth floor. There is a light on.")};return N[FMath::Clamp(C,0,Chapters-1)];}
// ---- the chapters
static FBeat Scene(uint8 What,const TCHAR* Opens=TEXT(""),uint8 Gives=0){FBeat B;B.Kind=KScene;B.Scene=What;B.Opens=Opens;B.Gives=Gives;return B;}
static FBeat Wave(const TCHAR* Task,int32 Size,int32 Hard,const TCHAR* Note=TEXT("Head shots drop them fastest."),const TCHAR* Mark=TEXT("")){FBeat B;B.Kind=KWave;B.Task=Task;B.Note=Note;B.Size=Size;B.Hard=Hard;B.Mark=Mark;return B;}
static FBeat Boss(const TCHAR* Task,int32 Size,int32 Hard,const TCHAR* Note,const TCHAR* Mark=TEXT("boss")){FBeat B;B.Kind=KBoss;B.Task=Task;B.Note=Note;B.Size=Size;B.Hard=Hard;B.Mark=Mark;return B;}
static FBeat Rest(float Secs,const TCHAR* Task=TEXT("Catch your breath"),const TCHAR* Crate=TEXT("")){FBeat B;B.Kind=KRest;B.Task=Task;B.Note=TEXT("The supply crate is open.");B.Secs=Secs;B.Mark=Crate;return B;}
static FBeat Reach(const TCHAR* Task,const TCHAR* Mark,const TCHAR* Note=TEXT(""),int32 Follow=0,int32 Hard=1){FBeat B;B.Kind=KReach;B.Task=Task;B.Mark=Mark;B.Note=Note;B.Size=Follow;B.Hard=Hard;return B;}
static FBeat Use(const TCHAR* Task,const TCHAR* Mark,const TCHAR* Note,const TCHAR* Opens=TEXT("")){FBeat B;B.Kind=KUse;B.Task=Task;B.Mark=Mark;B.Note=Note;B.Opens=Opens;return B;}
static FBeat Ride(uint8 InTunnel){FBeat B;B.Kind=KRide;B.Task=TEXT("Get on the train");B.Note=TEXT("It leaves when everyone is inside.");B.Mark=TEXT("board");B.Scene=InTunnel;return B;}
static FBeat Plain(uint8 Kind,const TCHAR* Task=TEXT(""),const TCHAR* Note=TEXT("")){FBeat B;B.Kind=Kind;B.Task=Task;B.Note=Note;return B;}
static TArray<FBeat> Rockledge(){return {
 Scene(SLastCall),
 Wave(TEXT("Clear the street"),12,1),Rest(35),
 Wave(TEXT("Hold the street"),16,1),Rest(35),
 Wave(TEXT("Hold the street"),20,2,TEXT("Keep a way out behind you.")),Rest(40,TEXT("Load up. Something is coming")),
 Scene(SPatient),
 Boss(TEXT("Kill Patient Zero"),8,1,TEXT("Never stop. The chest opens after a miss."),TEXT("patient_gate")),
 Reach(TEXT("Get to the subway stairs"),TEXT("stairs"),TEXT("There is a train down there.")),
 Scene(SDown),Plain(KFade)};}
static TArray<FBeat> Harrow(){return {
 Scene(SPlatform),
 Wave(TEXT("Clear the station"),18,2),Rest(35),
 Wave(TEXT("Clear the station"),22,2),
 Use(TEXT("Turn the power back on"),TEXT("power"),TEXT("Nothing on this line moves without it.")),Rest(30,TEXT("Load up. Someone walks the tracks")),
 Scene(SMotorman),
 Boss(TEXT("Kill the Motorman"),8,2,TEXT("Jump the rings, leave the marks."),TEXT("motorman_rise")),
 Use(TEXT("Get into the dispatch booth"),TEXT("booth_door"),TEXT("His keys open it.")),
 Scene(SShotgun,TEXT("booth"),3),
 Wave(TEXT("Hold the booth while the line comes back"),22,3,TEXT("The shotgun is best up close.")),
 Use(TEXT("Pick up the phone"),TEXT("phone"),TEXT("Room 1204.")),
 Scene(SPhone),Rest(25,TEXT("Load up for the mountain")),
 Ride(SDeparture)};}
static TArray<FBeat> Pinewood(){return {
 Scene(SPinewood),
 Wave(TEXT("Clear the way into the camp"),22,3),Rest(30),
 Reach(TEXT("Go up through the camp"),TEXT("camp_1"),TEXT("The arsenal is further up."),4,3),
 Wave(TEXT("Hold the yard"),26,4),Rest(30,TEXT("Catch your breath"),TEXT("crate_1")),
 Reach(TEXT("Go up through the camp"),TEXT("camp_2"),TEXT("Follow the smoke."),5,4),
 Wave(TEXT("Clear the upper camp"),28,4),Rest(40,TEXT("Load up. The big one has the key"),TEXT("crate_2")),
 Scene(SForeman),
 Boss(TEXT("Kill the Foreman"),8,3,TEXT("When he glows, get out of his sight.")),
 Use(TEXT("Take the key"),TEXT("key"),TEXT("It lies in the ash.")),Scene(SKey),
 Use(TEXT("Open the arsenal"),TEXT("arsenal_door"),TEXT("")),
 Scene(SArsenal,TEXT("arsenal"),5),Rest(25,TEXT("Take all the ammunition you can carry")),
 Ride(0)};}
static TArray<FBeat> Skybreak(){return {
 Scene(SSkybreak),
 Wave(TEXT("They come out of the snow"),26,4),Rest(30),
 Wave(TEXT("Hold the station"),30,5),Rest(35),
 Scene(SRadio),
 Reach(TEXT("Get to the relay hut"),TEXT("hut_yard"),TEXT("The pilot is locked in there."),6,5),
 Wave(TEXT("Clear the yard in front of the hut"),24,5),Rest(35,TEXT("Load up. He has a gun"),TEXT("crate_1")),
 Scene(SOperator),
 Boss(TEXT("Kill the Operator"),6,4,TEXT("Run sideways from the laser. Hit him while he reloads.")),
 Use(TEXT("Knock on the hut"),TEXT("hut_door"),TEXT("")),
 Scene(SDeal,TEXT("hut")),Rest(25,TEXT("Load up for the city")),
 Ride(SRide)};}
// Fifteen floors. It gets harder to the seventh and easier from the eighth.
static TArray<FBeat> Hotel(){
 TArray<FBeat> B={Reach(TEXT("Go up to the street"),TEXT("street"),TEXT("The hotel is right above the old line.")),Scene(SHotel),Reach(TEXT("Get into the hotel"),TEXT("lobby"),TEXT(""),3,3),Scene(SLobby),Rest(25,TEXT("Load up. Twelve floors of stairs"))};
 static const int32 Many[]={0,0,14,17,20,23,26,28,20,17,15,14},Hard[]={0,0,4,5,6,7,8,9,6,5,5,4};
 static const TCHAR* const Up[]={TEXT(""),TEXT(""),TEXT("Go up to the second floor"),TEXT("Up to the third floor"),TEXT("Up to the fourth floor"),TEXT("Up to the fifth floor"),TEXT("Up to the sixth floor"),TEXT("Up to the seventh floor"),TEXT("Up to the eighth floor"),TEXT("Up to the ninth floor"),TEXT("Up to the tenth floor"),TEXT("Up to the eleventh floor"),TEXT("Up to the twelfth floor"),TEXT("Take them up to the thirteenth floor"),TEXT("Take them up to the fourteenth floor")};
 const auto At=[](const TCHAR* What,int32 F){return FString::Printf(TEXT("%s_%d"),What,F);};
 for(int32 F=2;F<=11;F++){
  FBeat Go=Reach(Up[F],TEXT(""),F==2?TEXT("Segal said a piece is hidden up there."):F==5?TEXT("A piece of the Zappp is hidden here."):TEXT("Blocked stairs? Cross the floor to the others."));Go.Mark=At(TEXT("floor"),F);Go.Floor=F;B.Add(Go);
  FBeat W=Wave(TEXT("Clear the floor"),Many[F],Hard[F],F==7?TEXT("The worst floor of all. Stay together."):TEXT("They come out of the rooms."));W.Mark=Go.Mark;W.Floor=F;B.Add(W);
  if(F==4||F==7||F==9||F==11){FBeat R=Rest(F==7?40:30);R.Mark=At(TEXT("crate"),F);R.Floor=F;B.Add(R);}
 }
 FBeat Door=Reach(Up[12],TEXT("floor_12"),TEXT("Room 1204."));Door.Floor=12;B.Add(Door);
 FBeat Hall=Wave(TEXT("Clear the hallway in front of 1204"),16,5,TEXT("They are at the door."),TEXT("room_1204"));Hall.Floor=12;B.Add(Hall);
 FBeat Knock=Use(TEXT("Knock on 1204"),TEXT("room_1204"),TEXT(""));Knock.Floor=12;B.Add(Knock);B.Add(Scene(SReunion,TEXT("room_1204")));
 for(int32 F=13;F<=14;F++){
  FBeat Go=Reach(Up[F],TEXT(""),TEXT("Stay with your families."),3,4);Go.Mark=At(TEXT("floor"),F);Go.Floor=F;B.Add(Go);
  FBeat E=Wave(TEXT("Protect the families"),F==13?16:18,5,TEXT("Keep the infected away from them."));E.Kind=KEscort;E.Mark=Go.Mark;E.Floor=F;B.Add(E);
 }
 FBeat Last=Rest(35,TEXT("Load up. The roof is next"),TEXT("crate_14"));Last.Floor=14;Last.Note=TEXT("The last piece of the Zappp is on this floor.");B.Add(Last);
 FBeat Roof=Reach(TEXT("Take them up to the roof"),TEXT("roof"),TEXT("Segal lands on it."));Roof.Floor=15;B.Add(Roof);B.Add(Scene(SRoof));
 FBeat Set=Rest(25,TEXT("Get ready"),TEXT("crate_15"));Set.Floor=15;B.Add(Set);
 FBeat Stand=Plain(KStand,TEXT("Hold the roof until Segal lands"),TEXT("Keep them away from the families."));Stand.Secs=600;Stand.Hard=7;Stand.Mark=TEXT("roof");Stand.Floor=15;B.Add(Stand);
 B.Add(Scene(SSegal));B.Add(Scene(SLastLight));B.Add(Plain(KEnd));return B;
}
const TArray<FBeat>& Beats(int32 C){static const TArray<FBeat> All[Chapters]={Rockledge(),Harrow(),Pinewood(),Skybreak(),Hotel()};return All[FMath::Clamp(C,0,Chapters-1)];}
int32 BeatOf(int32 C,uint8 What){const auto& B=Beats(C);for(int32 i=0;What&&i<B.Num();i++)if(B[i].Scene==What)return i;return -1;}
int32 GunsBy(int32 C,int32 Beat){int32 Own=5;for(int32 c=0;c<=C&&c<Chapters;c++){const auto& B=Beats(c);for(int32 i=0;i<B.Num()&&(c<C||i<Beat);i++)if(B[i].Gives)Own|=1<<B[i].Gives;}return Own;}
// ---- the save file: a first line, then a name and a number on each line, so a bad line costs only itself
static bool Paper(){static const bool Ok=[]{const TCHAR* L=FCommandLine::Get();FString Own;const bool Test=FParse::Param(L,TEXT("LitTest"))||FParse::Param(L,TEXT("LitSoak"))||FParse::Param(L,TEXT("StoryTest"))||FCString::Stristr(L,TEXT("-LitRun="));return !IsRunningDedicatedServer()&&!Night::Hosting()&&(!Test||FParse::Value(L,TEXT("userdir="),Own));}();return Ok;}
static FString Path(){return FPaths::ProjectSavedDir()/TEXT("Campaign.txt");}
static const TCHAR* const Head=TEXT("STAY LIT CAMPAIGN 1");
struct FKey {const TCHAR* Name;int32 FSave::*Of;int32 Least,Most;};
struct FKitKey {const TCHAR* Name;int32 FKit::*Of;};
static const FKey Keys[]={{TEXT("reached"),&FSave::Reached,0,Chapters-1},{TEXT("chapter"),&FSave::Chapter,0,Chapters-1},{TEXT("beat"),&FSave::Beat,0,200},{TEXT("pieces"),&FSave::Pieces,0,PieceAll},{TEXT("who"),&FSave::Who,Fields,Tompkins},{TEXT("difficulty"),&FSave::Difficulty,0,3},{TEXT("played"),&FSave::Played,0,MAX_int32},{TEXT("wins"),&FSave::Wins,0,9999},{TEXT("left"),&FSave::Left,0,600}};
static const FKitKey KitKeys[]={{TEXT("guns"),&FKit::Owned},{TEXT("cash"),&FKit::Cash},{TEXT("perks"),&FKit::Perks},{TEXT("ranks"),&FKit::PerkRanks},{TEXT("forge"),&FKit::Forge},{TEXT("mods"),&FKit::Mods},{TEXT("loads"),&FKit::Loads},{TEXT("damage"),&FKit::Rank},{TEXT("shells"),&FKit::Shells},{TEXT("rifle"),&FKit::Carbine},{TEXT("cells"),&FKit::Cells}};
static bool Read(const FString& File,FSave& S){
 TArray<FString> L;if(!FPaths::FileExists(File)||!FFileHelper::LoadFileToStringArray(L,*File)||L.IsEmpty()||L[0].TrimStartAndEnd()!=Head)return false;
 for(int32 i=1;i<L.Num();i++){TArray<FString> V;L[i].ParseIntoArrayWS(V);if(V.Num()!=2||!V[1].IsNumeric())continue;const int64 N=FCString::Atoi64(*V[1]);if(N<MIN_int32||N>MAX_int32)continue;
  for(const auto& K:Keys)if(V[0]==K.Name)S.*K.Of=FMath::Clamp(int32(N),K.Least,K.Most);for(const auto& K:KitKeys)if(V[0]==K.Name)S.Kit.*K.Of=int32(N);if(V[0]==TEXT("going"))S.Any=N!=0;}
 S.Kit.Owned=(S.Kit.Owned&61)|5;S.Kit.Cash=FMath::Clamp(S.Kit.Cash,0,999999);S.Beat=FMath::Clamp(S.Beat,0,Beats(S.Chapter).Num()-1);S.Reached=FMath::Max(S.Reached,S.Chapter);return true;
}
FSave& Saved(){static FSave S=[]{FSave N;if(Paper()&&!Read(Path(),N))Read(Path()+TEXT(".bak"),N);return N;}();return S;}
void CopySave(){if(Paper()&&FPaths::FileExists(Path()))IFileManager::Get().Copy(*(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Campaign-%s.txt"),*FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S")))),*Path(),true);}
bool Reread(){FSave N;if(!Paper()||!Read(Path(),N))return false;Saved()=N;return true;}
FString Place(const FSave& S){const auto& B=Beats(S.Chapter);for(int32 i=S.Beat;i<B.Num();i++)if(*B[i].Task)return B[i].Task;return ChapterName(S.Chapter);}
FStart& Start(){static FStart S;return S;}
void Save(){
 if(!Paper())return;const FSave& S=Saved();FString Out=FString(Head)+LINE_TERMINATOR;for(const auto& K:Keys)Out+=FString::Printf(TEXT("%s %d"),K.Name,S.*K.Of)+LINE_TERMINATOR;for(const auto& K:KitKeys)Out+=FString::Printf(TEXT("%s %d"),K.Name,S.Kit.*K.Of)+LINE_TERMINATOR;Out+=FString::Printf(TEXT("going %d"),S.Any?1:0)+LINE_TERMINATOR;
 const FString Temp=Path()+FString::Printf(TEXT(".%u.tmp"),FPlatformProcess::GetCurrentProcessId());auto& Files=IFileManager::Get();FSave Old;
 if(!FFileHelper::SaveStringToFile(Out,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)){UE_LOG(LogTemp,Warning,TEXT("STORY could not be saved"));return;}
 if(Read(Path(),Old))Files.Copy(*(Path()+TEXT(".bak")),*Path(),true); // a broken file never replaces a good copy
 if(!Files.Move(*Path(),*Temp,true)){UE_LOG(LogTemp,Warning,TEXT("STORY could not be saved"));Files.Delete(*Temp,false,true,true);}
}
// ---- spoken lines
static const TArray<FLine>& Lines(){
 static const TArray<FLine> L={
#if __has_include("StoryLines.inl")
#include "StoryLines.inl"
#endif
 };return L;
}
const FLine* LineOf(FName Id){static const TMap<FName,int32> At=[]{TMap<FName,int32> M;for(int32 i=0;i<Lines().Num();i++)M.Add(Lines()[i].Id,i);return M;}();const int32* i=At.Find(Id);return i?&Lines()[*i]:nullptr;}
const TCHAR* Speaker(uint8 Who){static const TCHAR* const N[WhoCount]={TEXT(""),TEXT("FIELDS"),TEXT("TOMPKINS"),TEXT("CLAIRE"),TEXT("MIA"),TEXT("RUTH"),TEXT("DANNY"),TEXT("SEGAL"),TEXT("BARMAN"),TEXT(""),TEXT(""),TEXT("")};return Who<WhoCount?N[Who]:TEXT("");}
uint8 WhoIs(const TCHAR* Name){for(uint8 i=1;i<WhoCount;i++)if(!FCString::Stricmp(Name,NameOf(EWho(i))))return i;return Nobody;}
}
