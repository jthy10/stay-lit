// Lifetime numbers: what this player did over every match. Included by Ward.cpp after Career.inl.
// Kills, revives and the like arrive as the same messages the achievements use; shots, hits and score are read off
// the survivor as they change. The player's own game counts and saves it (Saved/Stats.txt), nobody else sees it.
#include "UI/LitStats.h"
namespace Lit {
struct FStatBook {
 FString Path;bool Paper=false,Dirty=false;double SaveAt=0;TMap<FString,int64> V;
 static const TCHAR* Head(){return TEXT("STAY LIT STATS 1");}
 static bool Read(const FString& File,TMap<FString,int64>& To){
  TArray<FString> Lines;if(!FPaths::FileExists(File)||!FFileHelper::LoadFileToStringArray(Lines,*File)||Lines.IsEmpty()||Lines[0].TrimStartAndEnd()!=Head())return false;
  for(int32 i=1;i<Lines.Num();i++){TArray<FString> P;Lines[i].ParseIntoArrayWS(P);if(P.Num()!=2||P[0].Len()>32||P[1].Len()>15||!P[1].IsNumeric())continue;const int64 N=FCString::Atoi64(*P[1]);if(N<0)continue;auto& Mine=To.FindOrAdd(P[0]);Mine=FMath::Max(Mine,N);}
  return true;
 }
 void Touch(double Wait){const double At=FPlatformTime::Seconds()+Wait;SaveAt=Dirty?FMath::Min(SaveAt,At):At;Dirty=true;}
 void Save(){
  if(!Dirty)return;Dirty=false;if(!Paper)return;
  // Two games can be open on one computer. The higher number stands.
  TMap<FString,int64> Unread;const bool Sound=Read(Path,AccountHolds()?Unread:V);FString Out=FString(Head())+LINE_TERMINATOR;V.KeySort([](const FString& A,const FString& B){return A<B;});for(const auto& P:V)Out+=FString::Printf(TEXT("%s %lld"),*P.Key,P.Value)+LINE_TERMINATOR;
  const FString Temp=Path+FString::Printf(TEXT(".%u.tmp"),FPlatformProcess::GetCurrentProcessId());auto& Files=IFileManager::Get();
  if(!FFileHelper::SaveStringToFile(Out,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)){UE_LOG(LogTemp,Warning,TEXT("STATS could not be saved"));Touch(15);return;}
  if(Sound)Files.Copy(*(Path+TEXT(".bak")),*Path,true);
  if(!Files.Move(*Path,*Temp,true)){UE_LOG(LogTemp,Warning,TEXT("STATS could not be saved"));Files.Delete(*Temp,false,true,true);Touch(15);}
 }
 void Add(const FString& Key,int64 N){if(N>0){V.FindOrAdd(Key)+=N;Touch(15);}}
 void Best(const FString& Key,int64 N){if(N<=0)return;auto& At=V.FindOrAdd(Key);if(N>At){At=N;Touch(15);}}
};
static FStatBook& Stats(){
 static FStatBook B=[]{FStatBook N;N.Path=FPaths::ProjectSavedDir()/TEXT("Stats.txt");N.Paper=!IsRunningDedicatedServer()&&!Night::Hosting()&&OwnSave(FCommandLine::Get());if((N.Paper||FParse::Param(FCommandLine::Get(),TEXT("LitTest")))&&!FStatBook::Read(N.Path,N.V))FStatBook::Read(N.Path+TEXT(".bak"),N.V);
  // The achievements counted a few of these before. They go in the totals, but not in any average.
  if(!N.V.Contains(TEXT("since"))){
   N.V.Add(TEXT("since"),FDateTime::Now().ToUnixTimestamp());const auto Had=[&](const TCHAR* Key,const TCHAR* Feat){if(const int32 i=FeatIndex(Feat);i>=0)if(const int32 C=FeatCount(i))N.V.Add(Key,C);};
   Had(TEXT("old.kills"),TEXT("kills5000"));Had(TEXT("old.waves"),TEXT("waves100"));Had(TEXT("revives"),TEXT("revive25"));Had(TEXT("specials"),TEXT("specials25"));Had(TEXT("brutes"),TEXT("brute25"));Had(TEXT("stashes"),TEXT("stash50"));
   Had(TEXT("gun0"),TEXT("pick100"));Had(TEXT("gun2"),TEXT("pistol250"));Had(TEXT("gun3"),TEXT("shotgun250"));Had(TEXT("gun4"),TEXT("ray500"));Had(TEXT("gun5"),TEXT("rifle500"));N.Touch(5);}
  return N;}();
 return B;
}
// ---- one match, as this game sees it
struct FStatMatch {TWeakObjectPtr<const ARunner> Who;bool Counted=false,Fresh=true;int32 Shots=0,Hits=0,Score=0,Life=100,Phase=-1,WaveKills=0,WaveScore=0,Kills=0,Chain=0;double Last=-99;float Time=0;};
static FStatMatch& Tally(){static FStatMatch M;return M;}
int64 Stat(const TCHAR* Name){const auto V=Stats().V.Find(Name);return V?*V:0;}
double StatRatio(const TCHAR* Top,const TCHAR* Under){return double(Stat(Top))/double(FMath::Max<int64>(1,Stat(Under)));}
int64 StatKills(){return Stat(TEXT("kills"))+Stat(TEXT("old.kills"));}
int64 StatWaves(){return Stat(TEXT("waves"))+Stat(TEXT("old.waves"));}
int64 StatGun(int32 Tool){return Stat(*FString::Printf(TEXT("gun%d"),Tool));}
// The same news the achievements get.
static void StatNews(const AField* S,uint8 Kind,int32 A,int32 N,double Now){
 auto& B=Stats();auto& M=Tally();
 if(Kind==NKill){
  const int32 Kills=A&255,Heads=(A>>8)&255,Brutes=(A>>16)&15,Tool=(A>>23)&7;if(!Kills)return;
  B.Add(TEXT("kills"),Kills);B.Add(TEXT("heads"),Heads);B.Add(TEXT("brutes"),Brutes);B.Add(FString::Printf(TEXT("gun%d"),Tool),Kills);B.Add(FString::Printf(TEXT("map%d.kills"),S->District),Kills);
  M.Kills+=Kills;M.WaveKills+=Kills;M.Chain=Now-M.Last<=ChainGap?M.Chain+Kills:Kills;M.Last=Now;B.Best(TEXT("best.kills"),M.Kills);B.Best(TEXT("best.wavekills"),M.WaveKills);B.Best(TEXT("best.chain"),M.Chain);}
 else if(Kind==NClear){B.Add(TEXT("waves"),1);B.Touch(1);}
 else if(Kind==NExit)B.Add(TEXT("escapes"),1);
 else if(Kind==NRevive)B.Add(TEXT("revives"),1);
 else if(Kind==NStash)B.Add(TEXT("stashes"),1);
 else if(Kind==NBoss)B.Add(TEXT("bosses"),1);
 else if(Kind==NSpecial)B.Add(TEXT("specials"),N);
}
static void StatStep(const ARunner* P,const AField* S,float D){
 auto& B=Stats();auto& M=Tally();if(B.Dirty&&FPlatformTime::Seconds()>B.SaveAt)B.Save();if(!S||S->District<0||S->Stage)return;
 if(M.Who.Get()!=P){M=FStatMatch();M.Who=P;M.Shots=P->Shots;M.Hits=P->Hits;M.Score=P->Personal;M.Life=P->Life;}
 // The numbers go back to nothing when the same match is played again.
 if(P->Shots<M.Shots||P->Personal<M.Score){const auto Who=M.Who;M=FStatMatch();M.Who=Who;M.Life=P->Life;}
 if(S->Phase==1&&M.Phase!=1){M.WaveKills=0;M.WaveScore=P->Personal;}
 // It counts as a match once a wave has been met. The story numbers its waves by how hard they are, so they are no record.
 if(S->Phase==1&&P->Life>0){if(!M.Counted){M.Counted=true;B.Add(TEXT("matches"),1);B.Add(FString::Printf(TEXT("map%d.matches"),S->District),1);}if(S->Chapter<0){B.Best(TEXT("best.wave"),S->Wave);B.Best(FString::Printf(TEXT("map%d.wave"),S->District),S->Wave);}}
 if(S->Transit&&S->Phase==1&&M.Phase!=1&&P->Life>0){if(S->Wave<=1)B.Add(TEXT("transit.matches"),1);B.Best(TEXT("transit.wave"),S->Wave);} // for the leaderboard of the night line
 B.Add(TEXT("shots"),P->Shots-M.Shots);B.Add(TEXT("hits"),P->Hits-M.Hits);if(P->Personal>M.Score){B.Add(TEXT("score"),P->Personal-M.Score);B.Best(TEXT("best.score"),P->Personal);if(S->Phase==1)B.Best(TEXT("best.wavescore"),P->Personal-M.WaveScore);}
 M.Shots=P->Shots;M.Hits=P->Hits;M.Score=P->Personal;
 if(M.Life>0&&P->Life<=0){B.Add(TEXT("deaths"),1);B.Touch(1);}M.Life=P->Life;
 if(S->Phase<3&&(M.Time+=D)>=1){const int32 Whole=FMath::FloorToInt(M.Time);M.Time-=Whole;B.Add(TEXT("seconds"),Whole);}
 if(S->Phase>=3&&M.Phase<3)B.Touch(0);M.Phase=S->Phase;
}
}
static void StatSave(const ARunner* P){if(P->Ours()&&!Hosting())Lit::Stats().Save();}
