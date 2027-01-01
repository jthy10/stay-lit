// The player's account (Account.h): who is logged in, what was earned since the server last heard from this PC, and the
// leaderboards. The server's side is in the lobby server's own repository (account.go).
//
// Without an account the files in Saved count, as they always did. The first log in sends them along once. From the moment the
// server has confirmed them it is the other way round: the account's numbers count, what is earned goes to the server as an
// increase, and the files in Saved are only a copy.
//
// Before they are written over in a folder for the first time, or when they hold more than the account (a second copy of the
// game, an older version played with them, the game died), all of them are copied aside. Then the server is asked to take the
// higher of both, never the sum (merge.go there). Whether it still believes files is up to the server.
//
// Files in %LOCALAPPDATA%\StayLit, all sealed for this Windows user:
//  account.dat      who is logged in. The uninstaller deletes it, an update does not touch it
//  progress.dat     the account's numbers as the server last confirmed them, and everything it has not heard yet, in order.
//                   Each piece has a number of its own, and the server counts every number once, however often it is sent
//  progress-*.dat   the same of somebody who was logged in here before
//  more-*.dat       the same of a second copy of the game that ran at the same time. The next start takes it in
// And one in Saved: Account.mark, whose numbers the files there hold.
#include "Account.h"
#include "AccountBooks.h"
#include "Containers/Queue.h"
#include "Containers/Ticker.h"
#include "Dom/JsonObject.h"
#include "HAL/CriticalSection.h"
#include "HAL/Event.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/Runnable.h"
#include "HAL/RunnableThread.h"
#include "Misc/App.h"
#include "Misc/Base64.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include <atomic>
#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include <wincrypt.h>
#include <dpapi.h>
#include <winhttp.h>
#include "Windows/HideWindowsPlatformTypes.h"
#pragma comment(lib,"crypt32.lib")
#pragma comment(lib,"winhttp.lib")
#endif
namespace Night {bool Hosting();}
namespace Lit {
bool TestCopy();
bool FBooks::Any() const {if(Xp>0||Kills()>0||Num(TEXT("matches"))>0||Num(TEXT("seconds"))>0||Story.Num())return true;for(const auto& F:Feats)if(F.Value.Key>0||F.Value.Value>0)return true;return false;}
namespace AccountKit {
// ---- books as text. Whole numbers are written out in full: a date of an achievement has more digits than a double holds.
static bool Record(const FString& K){return K.StartsWith(TEXT("best."))||K.EndsWith(TEXT(".wave"))||K.StartsWith(TEXT("story."));} // a best, not a sum. The server has the same rule
static FString Quote(const FString& S){FString Out=TEXT("\"");for(TCHAR C:S){if(C==TEXT('"')||C==TEXT('\\')){Out+=TEXT('\\');Out+=C;}else if(C<32)Out+=FString::Printf(TEXT("\\u%04x"),int32(C));else Out+=C;}return Out+TEXT("\"");}
static FString Nums(const FNumbers& M){FString Out=TEXT("{");for(const auto& P:M)Out+=FString::Printf(TEXT("%s%s:%lld"),Out.Len()>1?TEXT(","):TEXT(""),*Quote(P.Key),P.Value);return Out+TEXT("}");}
static FString Text(const FBooks& B){ // the fields, without the brackets around them
 FString F=TEXT("{"),P=TEXT("[");for(const auto& V:B.Feats)F+=FString::Printf(TEXT("%s%s:[%lld,%lld]"),F.Len()>1?TEXT(","):TEXT(""),*Quote(V.Key),V.Value.Key,V.Value.Value);for(const auto& V:B.Places)P+=(P.Len()>1?TEXT(","):TEXT(""))+Quote(V);
 return FString::Printf(TEXT("\"xp\":%lld,\"picks\":%s,\"stats\":%s,\"story\":%s,\"feats\":%s},\"places\":%s]"),B.Xp,*Nums(B.Picks),*Nums(B.Stats),*Nums(B.Story),*F,*P);
}
using FDoc=TSharedPtr<FJsonObject>;
static FDoc Parse(const FString& T){TSharedPtr<FJsonValue> V;if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T),V,FJsonSerializer::EFlags::StoreNumbersAsStrings)||!V.IsValid()||V->Type!=EJson::Object)return nullptr;return V->AsObject();}
static FString Word(const FDoc& D,const TCHAR* Key){FString S;if(D)D->TryGetStringField(Key,S);return S;}
static int64 Num(const FDoc& D,const TCHAR* Key){return FCString::Atoi64(*Word(D,Key));}
static bool Yes(const FDoc& D,const TCHAR* Key){bool B=false;if(D)D->TryGetBoolField(Key,B);return B;}
static FDoc Sub(const FDoc& D,const TCHAR* Key){const FDoc* O=nullptr;return D&&D->TryGetObjectField(Key,O)&&O?*O:nullptr;}
static void Read(const FDoc& D,FNumbers& M){if(D)for(const auto& P:D->Values){FString S;if(P.Value->TryGetString(S))M.Add(FString(P.Key),FCString::Atoi64(*S));}}
// False for anything that is not a whole set of books. An empty or broken answer must never replace something.
static bool Read(const FDoc& D,FBooks& B){
 const auto S=Sub(D,TEXT("stats"));if(!S||!D->HasField(TEXT("xp")))return false;B=FBooks();B.Xp=Num(D,TEXT("xp"));Read(S,B.Stats);Read(Sub(D,TEXT("picks")),B.Picks);Read(Sub(D,TEXT("story")),B.Story);
 if(const auto F=Sub(D,TEXT("feats")))for(const auto& P:F->Values){const TArray<TSharedPtr<FJsonValue>>* A=nullptr;if(P.Value->TryGetArray(A)&&A->Num()==2)B.Feats.Add(FString(P.Key),{FCString::Atoi64(*(*A)[0]->AsString()),FCString::Atoi64(*(*A)[1]->AsString())});}
 const TArray<TSharedPtr<FJsonValue>>* A=nullptr;if(D->TryGetArrayField(TEXT("places"),A))for(const auto& V:*A)B.Places.Add(V->AsString());return true;
}
// ---- increases
// A number that is not there is the same as none.
static bool Equal(const FNumbers& A,const FNumbers& B){for(const auto& P:A)if(P.Value!=B.FindRef(P.Key))return false;for(const auto& P:B)if(P.Value!=A.FindRef(P.Key))return false;return true;}
static bool Empty(const FBooks& B){return !B.Xp&&!B.Picks.Num()&&!B.Stats.Num()&&!B.Story.Num()&&!B.Feats.Num()&&!B.Places.Num();}
static FBooks Since(const FBooks& Was,const FBooks& Now){
 FBooks D;D.Xp=FMath::Max<int64>(0,Now.Xp-Was.Xp);if(!Equal(Now.Picks,Was.Picks))D.Picks=Now.Picks;if(!Equal(Now.Story,Was.Story))D.Story=Now.Story;
 for(const auto& P:Now.Stats){const int64 Had=Was.Stats.FindRef(P.Key);if(P.Value>Had&&P.Key!=TEXT("since")&&!P.Key.StartsWith(TEXT("old.")))D.Stats.Add(P.Key,Record(P.Key)?P.Value:P.Value-Had);}
 for(const auto& P:Now.Feats){const auto Had=Was.Feats.FindRef(P.Key);if(P.Value.Key>Had.Key||(P.Value.Value&&!Had.Value))D.Feats.Add(P.Key,P.Value);}
 D.Places=Now.Places.Difference(Was.Places);return D;
}
static void Join(FBooks& To,const FBooks& D){
 To.Xp+=D.Xp;for(const auto& P:D.Picks)To.Picks.Add(P.Key,P.Value);
 for(const auto& P:D.Stats){auto& V=To.Stats.FindOrAdd(P.Key);V=Record(P.Key)?FMath::Max(V,P.Value):V+P.Value;}
 for(const auto& P:D.Feats){auto& V=To.Feats.FindOrAdd(P.Key);V.Key=FMath::Max(V.Key,P.Value.Key);if(P.Value.Value&&(!V.Value||P.Value.Value<V.Value))V.Value=P.Value.Value;}
 To.Places.Append(D.Places);if(D.Story.Num()){FNumbers S=D.Story;for(const TCHAR* K:{TEXT("wins"),TEXT("reached"),TEXT("played")})S.Add(K,FMath::Max(S.FindRef(K),To.Story.FindRef(K)));To.Story=MoveTemp(S);}
}
// The campaign of A is further on. The server has the same rule.
static bool Further(const FNumbers& A,const FNumbers& B){for(const TCHAR* K:{TEXT("wins"),TEXT("reached"),TEXT("chapter"),TEXT("beat")})if(A.FindRef(K)!=B.FindRef(K))return A.FindRef(K)>B.FindRef(K);return false;}
// A number with the part from before Stats.txt existed, which is kept apart as old.<name>. Two sets split it differently.
static int64 Total(const FNumbers& M,const FString& K){return M.FindRef(K)+M.FindRef(TEXT("old.")+K);}
static FString Bare(const FString& K){return K.StartsWith(TEXT("old."))?K.Mid(4):K;}
// A holds something that only ever grows, and B has less of it.
static bool Beyond(const FBooks& A,const FBooks& B){
 if(A.Xp>B.Xp||Further(A.Story,B.Story))return true;for(const auto& P:A.Stats){const FString K=Bare(P.Key);if(K!=TEXT("since")&&Total(A.Stats,K)>Total(B.Stats,K))return true;}
 for(const auto& P:A.Feats){const auto Had=B.Feats.FindRef(P.Key);if(P.Value.Key>Had.Key||P.Value.Value&&!Had.Value)return true;}return false;
}
static void Raise(FBooks& To,const FBooks& B){
 To.Xp=FMath::Max(To.Xp,B.Xp);for(const auto& P:B.Stats){const FString K=Bare(P.Key),O=TEXT("old.")+K;if(K==TEXT("since")){if(!To.Stats.Contains(K))To.Stats.Add(K,P.Value);}else if(Total(B.Stats,K)>Total(To.Stats,K)){To.Stats.Add(K,B.Stats.FindRef(K));To.Stats.Remove(O);if(B.Stats.FindRef(O))To.Stats.Add(O,B.Stats.FindRef(O));}}
 FBooks Rest;Rest.Feats=B.Feats;Rest.Places=B.Places;if(Further(B.Story,To.Story))Rest.Story=B.Story;Join(To,Rest);for(const auto& P:B.Picks)if(!To.Picks.FindRef(P.Key))To.Picks.Add(P.Key,P.Value);
}
static bool Same(const FBooks& A,const FBooks& B){
 if(A.Xp!=B.Xp||!Equal(A.Stats,B.Stats)||!Equal(A.Picks,B.Picks)||!Equal(A.Story,B.Story)||A.Places.Num()!=B.Places.Num()||A.Places.Difference(B.Places).Num())return false;
 for(const auto& P:A.Feats)if(P.Value!=B.Feats.FindRef(P.Key))return false;for(const auto& P:B.Feats)if(P.Value!=A.Feats.FindRef(P.Key))return false;return true;
}
// ---- sealed files
static bool Seal(const TArray<uint8>& In,TArray<uint8>& Out,bool Open){
#if PLATFORM_WINDOWS
 static uint8 Salt[]={'S','t','a','y','L','i','t','1'};DATA_BLOB A{DWORD(In.Num()),const_cast<BYTE*>(In.GetData())},S{sizeof(Salt),Salt},B{};
 if(!(Open?CryptUnprotectData(&A,nullptr,&S,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&B):CryptProtectData(&A,L"StayLit",&S,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&B)))return false;
 Out=TArray<uint8>(B.pbData,B.cbData);SecureZeroMemory(B.pbData,B.cbData);LocalFree(B.pbData);return true;
#else
 return false;
#endif
}
static TArray<FString> Folders; // where the two files go; the second only when the first cannot be written
static bool WriteSealed(const FString& Name,const FString& What){
 const FTCHARToUTF8 U(*What);TArray<uint8> Out;if(!Seal(TArray<uint8>(reinterpret_cast<const uint8*>(U.Get()),U.Length()),Out,false)){UE_LOG(LogTemp,Warning,TEXT("ACCOUNT Windows could not seal %s (%u)"),*Name,FPlatformMisc::GetLastError());return false;}
 auto& Files=IFileManager::Get();for(const auto& F:Folders){const FString To=F/Name,Temp=To+TEXT(".new");Files.MakeDirectory(*F,true);if(!FFileHelper::SaveArrayToFile(Out,*Temp,&Files,FILEWRITE_Silent))continue;if(Files.FileExists(*To))Files.Copy(*(To+TEXT(".bak")),*To,true);if(Files.Move(*To,*Temp,true,true,false,true))return true;Files.Delete(*Temp,false,true,true);}
 UE_LOG(LogTemp,Warning,TEXT("ACCOUNT %s could not be written"),*Name);return false;
}
static int64 Serial=0;static FCriticalSection Writing;static TMap<FString,int64> Written; // every version has a higher number than all before it
static bool WriteSealed(const FString& Name,const FString& What,int64 No){ // What: without the opening bracket
 FScopeLock Lock(&Writing);if(Written.FindRef(Name)>No)return true; // a newer one is there already
 const bool Ok=WriteSealed(Name,FString::Printf(TEXT("{\"n\":%lld,%s"),No,*What));if(Ok)Written.Add(Name,No);return Ok;
}
static FDoc ReadSealed(const FString& Name){
 FDoc Best;int64 Top=-1;for(const auto& F:Folders)for(const TCHAR* Tail:{TEXT(""),TEXT(".bak")}){TArray<uint8> In,Out;if(!FFileHelper::LoadFileToArray(In,*(F/Name+Tail),FILEREAD_Silent)||!In.Num())continue;if(!Seal(In,Out,true)){UE_LOG(LogTemp,Warning,TEXT("ACCOUNT %s%s cannot be opened"),*Name,Tail);continue;}
  const FUTF8ToTCHAR W(reinterpret_cast<const ANSICHAR*>(Out.GetData()),Out.Num());if(auto D=Parse(FString::ConstructFromPtrSize(W.Get(),W.Length()))){const int64 No=Num(D,TEXT("n"));if(No>Top){Top=No;Best=D;}}}
 Serial=FMath::Max(Serial,Top);return Best;
}
static void DeleteSealed(const FString& Name){for(const auto& F:Folders)for(const TCHAR* Tail:{TEXT(""),TEXT(".bak")})IFileManager::Get().Delete(*(F/Name+Tail),false,true,true);}
// ---- the line to the server: one thread of its own, so nothing here ever keeps the game waiting
enum EAsk:uint8 {AskWords,AskStock,AskReport,AskMe,AskTable,AskOut,AskMerge,AskStore};
struct FAsk {EAsk Kind=AskMe;FString Path,Token,Body;int64 No=0;};
struct FReply {EAsk Kind=AskMe;int32 Status=0;FDoc Doc;FString Address;}; // Status 0: nobody answered
class FAccountLine:public FRunnable {
public:
 FString Given,Known; // from the command line; from last time
 void Start(){Bell=FPlatformProcess::GetSynchEventFromPool(false);Thread=FRunnableThread::Create(this,TEXT("Account"),0,TPri_BelowNormal);}
 void Ask(FAsk A){Out.Enqueue(MoveTemp(A));if(Bell)Bell->Trigger();}
 bool Hear(FReply& R){return In.Dequeue(R);}
 static bool File(const FAsk& A){if(A.Kind==AskStore)WriteSealed(A.Path,A.Body,A.No);else return false;return true;}
 void End(){
  Ending=true;if(Bell)Bell->Trigger();
#if PLATFORM_WINDOWS
  if(void* R=Live.exchange(nullptr))WinHttpCloseHandle(HINTERNET(R)); // a request on its way ends at once
#endif
  if(Thread){Thread->WaitForCompletion();delete Thread;Thread=nullptr;}
#if PLATFORM_WINDOWS
  if(Session)WinHttpCloseHandle(HINTERNET(Session));Session=nullptr;
#endif
 }
 virtual uint32 Run() override {
  while(!Ending){FAsk A;if(!Out.Dequeue(A)){Bell->Wait(1000);continue;}
   if(File(A))continue;
   FReply R;R.Kind=A.Kind;if(Find()){FString T;R.Status=Call(Address,A.Path,A.Token,A.Body,A.Kind!=AskMe&&A.Kind!=AskTable,T);R.Doc=Parse(T);R.Address=Address;if(!R.Status)Address.Reset();}
   In.Enqueue(R);}
  FAsk A;while(Out.Dequeue(A))File(A); // nothing that was to be saved gets lost
  return 0;
 }
private:
 TQueue<FAsk,EQueueMode::Mpsc> Out;TQueue<FReply,EQueueMode::Mpsc> In;FEvent* Bell=nullptr;FRunnableThread* Thread=nullptr;std::atomic<bool> Ending{false};std::atomic<void*> Live{nullptr};void* Session=nullptr;FString Address;
 // The same place the lobbies come from (Relay/lobby.go). Encrypted, or this very PC for tests.
 static FString Plain(const FString& Raw){FString S=Raw.TrimStartAndEnd();if(S.StartsWith(TEXT("wss://")))S=TEXT("https://")+S.Mid(6);else if(S.StartsWith(TEXT("ws://")))S=TEXT("http://")+S.Mid(5);S.RemoveFromEnd(TEXT("/"));
  const bool Local=S.StartsWith(TEXT("http://127.0.0.1:"))||S.StartsWith(TEXT("http://localhost:"));return S.Contains(TEXT("@"))||!(S.StartsWith(TEXT("https://"))||Local)?FString():S;}
 bool Find(){
  if(!Address.IsEmpty())return true;if(!Given.IsEmpty()){Address=Plain(Given);return !Address.IsEmpty();}
  FString T;if(Call(TEXT("https://raw.githubusercontent.com"),TEXT("/jthy10/stay-lit/main/server.json"),FString(),FString(),false,T)==200)Address=Plain(Word(Parse(T),TEXT("server")));
  if(Address.IsEmpty())Address=Plain(Known);return !Address.IsEmpty();
 }
 int32 Call(const FString& Host,const FString& Path,const FString& Token,const FString& Body,bool Post,FString& Answer){
#if PLATFORM_WINDOWS
  const bool Safe=Host.StartsWith(TEXT("https://"));FString Name=Host.Mid(Safe?8:7);int32 Port=Safe?443:80,At;if(Name.FindLastChar(TEXT(':'),At)){Port=FCString::Atoi(*Name.Mid(At+1));Name.LeftInline(At);}
  void*& S=Session;if(!S){S=WinHttpOpen(L"StayLit",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0);if(!S)return 0;WinHttpSetTimeouts(HINTERNET(S),6000,8000,12000,20000);}
  int32 Status=0;HINTERNET C=WinHttpConnect(HINTERNET(S),*Name,INTERNET_PORT(Port),0),R=C?WinHttpOpenRequest(C,Post?L"POST":L"GET",*Path,nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,Safe?WINHTTP_FLAG_SECURE:0):nullptr;
  if(R){
   Live=R;DWORD Off=WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_COOKIES;WinHttpSetOption(R,WINHTTP_OPTION_DISABLE_FEATURE,&Off,sizeof(Off)); // a token goes nowhere else
   FString Head=Post?TEXT("Content-Type: application/json\r\n"):TEXT("");if(!Token.IsEmpty())Head+=TEXT("Authorization: Bearer ")+Token+TEXT("\r\n");const FTCHARToUTF8 U(*Body);const DWORD Long=Post?U.Length():0;
   if(!Ending&&WinHttpSendRequest(R,Head.IsEmpty()?nullptr:*Head,DWORD(-1),Long?const_cast<char*>(U.Get()):nullptr,Long,Long,0)&&WinHttpReceiveResponse(R,nullptr)){
    DWORD Code=0,Size=sizeof(Code);if(WinHttpQueryHeaders(R,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&Code,&Size,nullptr)){
     TArray<uint8> All;bool Whole=true;for(;;){uint8 Part[8192];DWORD Got=0;if(!WinHttpReadData(R,Part,sizeof(Part),&Got)||All.Num()>4*1024*1024){Whole=false;break;}if(!Got)break;All.Append(Part,Got);}
     if(Whole){Status=int32(Code);const FUTF8ToTCHAR W(reinterpret_cast<const ANSICHAR*>(All.GetData()),All.Num());Answer=FString::ConstructFromPtrSize(W.Get(),W.Length());}}}
   if(Live.exchange(nullptr))WinHttpCloseHandle(R);}
  if(C)WinHttpCloseHandle(C);return Status;
#else
  return 0;
#endif
 }
};
// ---- the desk
static const TCHAR* const AccountFile=TEXT("account.dat");static const TCHAR* const ProgressFile=TEXT("progress.dat");
struct FReport {FString Id;FBooks B;FString From;}; // From: empty for what was earned. Otherwise a whole set of books to take the higher of, and where it comes from (merge.go)
struct FBox {FString Owner,Name,OpenId;FBooks Base,Open;TArray<FReport> Queue;}; // what such a file holds
struct FDesk {
 FAccountView V;FAccountLine Line;bool Started=false,Left=false,Title=true,Second=false,Locked=false,Others=false; // Others: a second copy from before is still open. Second: another copy of the game is open on this PC and keeps progress.dat. Locked: the files in Saved are not to be replaced
 FString Id,Token,Try,Version;FString Kept;bool Confirmed=false,Offline=false; // account.dat. Kept: the folder of the last copy. Confirmed: the server has what this PC had before. Try: the takeover that is on its way
 FString Owner,OwnerName,OpenId,More,Marked,JotId;bool Hold=false,Passing=false;FBooks Base,Open,Mirror;TArray<FReport> Queue,Parked; // progress.dat, of the account Owner. Base: as the server last said. Open: not sent yet. Mirror: the game's books when Open was last filled. OpenId: the number Open will have. More: the file of a second copy, instead of progress.dat. Marked: whose numbers the files in Saved hold. Passing: the note is for this time only
 uint32 TaleWas=0;FBooks Sent;FString SentTry;bool Busy=false,BusyTable=false;double Next=0,Wait=10,Gathered=0,Sealed=0,AskedTable=-99; // one request at a time
 bool Create=false;FString Name,Secret;double Again=0; // what was typed, while the server does not answer. Only ever in memory
 TArray<FBoard> Table;FString TableError;TArray<TPair<double,FString>> Plan;double Began=0;FTSTicker::FDelegateHandle Tick;
 static double Now(){return FPlatformTime::Seconds();}
 // Tests, bots and hosted matches have no account. A test of the accounts needs a folder of its own and a server on this PC.
 static bool Allowed(FString& Folder,FString& Server){
  const TCHAR* L=FCommandLine::Get();FParse::Value(L,TEXT("LitAccount="),Folder);FParse::Value(L,TEXT("LitServer="),Server);if(IsRunningDedicatedServer()||Night::Hosting()||!FApp::CanEverRender()&&Folder.IsEmpty())return false;
  const bool Near=Server.StartsWith(TEXT("ws://127.0.0.1:"))||Server.StartsWith(TEXT("ws://localhost:"));if(!Folder.IsEmpty())return Near;if(!Server.IsEmpty()||TestCopy())return false;
  for(const TCHAR* T:{TEXT("LitTest"),TEXT("LitSoak"),TEXT("StoryTest"),TEXT("CareerTest"),TEXT("FeatTest"),TEXT("UpgradeTest"),TEXT("SpecialTest"),TEXT("BossTest"),TEXT("unattended")})if(FParse::Param(L,T))return false;
  for(const TCHAR* T:{TEXT("-LitRun="),TEXT("-userdir="),TEXT("-Arena=")})if(FCString::Stristr(L,T))return false;return true;
 }
 // A name among the programs of this Windows user, held until the game ends. False when another one has it.
 static bool Claim(const FString& What){
#if PLATFORM_WINDOWS
  static TSet<FString> Ours;if(Ours.Contains(What))return true;SetLastError(0);const HANDLE H=CreateMutexW(nullptr,0,*FString::Printf(TEXT("Local\\StayLit%s%08x"),*What,GetTypeHash(Folders[0])));
  if(!H)return false;if(GetLastError()==ERROR_ALREADY_EXISTS){CloseHandle(H);return false;}Ours.Add(What);
#endif
  return true;
 }
 static FString NewId(){return FGuid::NewGuid().ToString(EGuidFormats::Digits);}
 void Start(){
  if(Started)return;Started=true;FString Folder;if(!Allowed(Folder,Line.Given))return;
  GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"),TEXT("ProjectVersion"),Version,GGameIni);
  Folders={Folder.IsEmpty()?FString(FPlatformProcess::UserSettingsDir())/TEXT("StayLit"):Folder,FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir())};
  if(const auto A=ReadSealed(AccountFile)){V.Name=Word(A,TEXT("name"));Id=Word(A,TEXT("id"));Token=Word(A,TEXT("token"));Try=Word(A,TEXT("try"));Confirmed=Yes(A,TEXT("confirmed"));Offline=Yes(A,TEXT("offline"));Line.Known=Word(A,TEXT("server"));V.Note=Word(A,TEXT("note"));}
  for(int32 i=0;i<10&&!(Second=!Claim(TEXT("Account")));i++)FPlatformProcess::Sleep(.1f); // the last one may just be closing
  Hold=LoadProgress(ProgressFile);if(Second){Fork();UE_LOG(LogTemp,Display,TEXT("ACCOUNT another copy of the game is open on this PC, it sends what is waiting. What is earned here goes to %s"),*More);}
  if(!Second)TakeIn();if(Hold&&!Token.IsEmpty()&&Owner!=Id){if(PutAside())TakeIn();else{Token.Reset();Id=Owner;Offline=true;}} // belongs to somebody who was here before
  if(Hold&&Owner==Id&&!Token.IsEmpty())Confirmed=true;if(Hold)Meet(true,false);else Mirror=BooksNow();Offer();V.State=!Token.IsEmpty()?EAccount::In:Offline?EAccount::Offline:EAccount::Ask;
  if(Second&&!Hold){if(Token.IsEmpty())V.Error=TEXT("STAY LIT is open twice on this PC. Close this one and log in with the other.");else Twice();}
  UE_LOG(LogTemp,Display,TEXT("ACCOUNT %s, %s, %d results waiting"),Token.IsEmpty()?TEXT("nobody logged in"):*V.Name,Hold?TEXT("the account's numbers count"):TEXT("the files on this PC count"),Waiting());
  Line.Start();Tick=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([this](float){Step();return true;}),.1f);FCoreDelegates::OnEnginePreExit.AddLambda([this]{Leave();});Began=Now();
  FString Do;TArray<FString> Steps;if(!Folder.IsEmpty()&&FParse::Value(FCommandLine::Get(),TEXT("LitAccountDo="),Do,false)){Do.TrimQuotes().ParseIntoArray(Steps,TEXT("|"));for(const auto& S:Steps){FString At,What;if(S.Split(TEXT(":"),&At,&What))Plan.Emplace(FCString::Atod(*At),What);}}
  if(!Token.IsEmpty()&&Confirmed){FAsk A;A.Kind=AskMe;A.Path=TEXT("/account/me");Send(A);}
 }
 // The takeover is for the copy that was open first.
 void Twice(){Passing=true;V.Note=TEXT("STAY LIT is open twice on this PC. Close both and start it once, then your stats are added to your account. If you played in both, a part of what you did in one of them can be missing.");}
 void Offer(){
  FString Had;FConfigFile Ini;const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("StayLitProfile.ini"));if(IFileManager::Get().FileExists(*File))Ini.Read(File);
  if(!Ini.GetString(TEXT("Survivor"),TEXT("DisplayName"),Had))GConfig->GetString(TEXT("NightShift"),TEXT("DisplayName"),Had,GGameUserSettingsIni);
  FString Fit;for(TCHAR C:Had.Left(200)){if(Fit.Len()==20)break;if(C==TEXT(' ')?Fit.Len()&&!Fit.EndsWith(TEXT(" ")):C==TEXT('_')||C==TEXT('-')||C==TEXT('.')||C<0x250&&FChar::IsAlnum(C))Fit+=C;}Fit.TrimStartAndEndInline();
  if(Fit==TEXT("Survivor"))Fit.Reset();if(Fit.Len()&&Fit.Len()<3)Fit+=TEXT("_1");V.Offer=!V.Name.IsEmpty()?V.Name:AccountNameFault(Fit).IsEmpty()?Fit:FString();
  const auto B=BooksNow();V.Carries=!Hold&&B.Any();V.CarriesKills=B.Kills();V.CarriesLevel=1;while(V.CarriesLevel<50&&B.Xp>=800LL*V.CarriesLevel*V.CarriesLevel)V.CarriesLevel++;
 }
 // ---- the two files
 FString Mine() const {return FString::Printf(TEXT("\"name\":%s,\"id\":%s,\"token\":%s,\"try\":%s,\"confirmed\":%s,\"offline\":%s,\"server\":%s,\"note\":%s}"),*Quote(V.Name),*Quote(Id),*Quote(Token),*Quote(Try),Confirmed?TEXT("true"):TEXT("false"),Offline?TEXT("true"):TEXT("false"),*Quote(Line.Known),*Quote(Passing?FString():V.Note));}
 static FString List(const TArray<FReport>& L){FString O=TEXT("[");for(const auto& R:L)O+=FString::Printf(TEXT("%s{\"id\":%s,\"from\":%s,%s}"),O.Len()>1?TEXT(","):TEXT(""),*Quote(R.Id),*Quote(R.From),*Text(R.B));return O+TEXT("]");}
 FString Progress() const {return FString::Printf(TEXT("\"owner\":%s,\"name\":%s,\"openid\":%s,\"base\":{%s},\"open\":{%s},\"queue\":%s,\"parked\":%s}"),*Quote(Owner),*Quote(OwnerName),*Quote(OpenId),*Text(Base),*Text(Open),*List(Queue),*List(Parked));}
 void Keep(const FString& File,const FString& What){FAsk A;A.Kind=AskStore;A.Path=File;A.Body=What;A.No=++Serial;Line.Ask(MoveTemp(A));}
 void Save(){Keep(AccountFile,Mine());}
 static FString Aside(const FString& Who){return FString::Printf(TEXT("progress-%s.dat"),*Who);}
 FString Place() const {return Second?More:Owner==Id||Id.IsEmpty()?FString(ProgressFile):Aside(Owner);}
 void Store(){if(!Owner.IsEmpty())Keep(Place(),Progress());}
 bool StoreNow(const FString& File){return Owner.IsEmpty()||WriteSealed(File,Progress(),++Serial);} // on the disk before anything else happens
 void Clear(){Hold=false;Owner.Reset();OwnerName.Reset();OpenId=NewId();Base=Open=FBooks();Queue.Reset();Parked.Reset();}
 // A second copy of the game leaves progress.dat alone and keeps what it earns in a file of its own.
 void Fork(){const FString No=NewId();Claim(TEXT("More")+No);More=FString::Printf(TEXT("more-%s.dat"),*No);OpenId=NewId();JotId=NewId();Open=FBooks();Queue.Reset();Parked.Reset();}
 bool PutAside(){if(!StoreNow(Second?More:Aside(Owner)))return false;if(Second)Fork();Clear();return true;}
 static bool LoadBox(const FString& File,FBox& X){
  const auto D=ReadSealed(File);if(!D||Word(D,TEXT("owner")).IsEmpty()||!Read(Sub(D,TEXT("base")),X.Base)||!Read(Sub(D,TEXT("open")),X.Open))return false;
  X.Owner=Word(D,TEXT("owner"));X.Name=Word(D,TEXT("name"));X.OpenId=Word(D,TEXT("openid"));if(X.OpenId.Len()<16)X.OpenId=NewId();
  for(const TCHAR* K:{TEXT("parked"),TEXT("queue")}){const TArray<TSharedPtr<FJsonValue>>* A=nullptr;if(D->TryGetArrayField(K,A))for(const auto& V:*A){const FDoc* R=nullptr;FReport N;if(V->TryGetObject(R)&&Read(*R,N.B)){N.Id=Word(*R,TEXT("id"));N.From=Word(*R,TEXT("from"));X.Queue.Add(N);}}} // what was parked gets another chance
  return true;
 }
 bool LoadProgress(const FString& File){FBox X;if(!LoadBox(File,X))return false;Owner=X.Owner;OwnerName=X.Name;OpenId=X.OpenId;Base=X.Base;Open=X.Open;Queue=X.Queue;Parked.Reset();return true;}
 void Seal(){if(Empty(Open))return;Queue.Add({OpenId,Open,FString()});Open=FBooks();OpenId=NewId();}
 // What other copies of the game could not send any more. Every piece keeps its number, so it counts once even when it did arrive.
 void TakeIn(){
  TArray<FString> Names,Done;for(const auto& F:Folders){TArray<FString> L;IFileManager::Get().FindFiles(L,*(F/TEXT("more-*.dat")),true,false);for(const auto& N:L)Names.AddUnique(N);}
  for(const auto& N:Names){
   if(N==More)continue;if(!Claim(TEXT("More")+FPaths::GetBaseFilename(N).Mid(5))){Others=true;continue;} // still running
   FBox X;if(!LoadBox(N,X)||X.Owner!=(Hold?Owner:Id)||!Hold&&!X.Base.Any())continue; // broken; somebody else's, for when they are back; from before the takeover, for after it
   if(!Hold){Clear();Hold=true;Owner=X.Owner;OwnerName=X.Name;Base=X.Base;}else if(Beyond(X.Base,Base)&&!Beyond(Base,X.Base))Base=X.Base;
   Seal();if(!Empty(X.Open))X.Queue.Add({X.OpenId,X.Open,FString()});for(const auto& R:X.Queue)if(!Queue.ContainsByPredicate([&](const FReport& Q){return Q.Id==R.Id;}))Queue.Add(R);
   Done.Add(N);UE_LOG(LogTemp,Display,TEXT("ACCOUNT %s of another copy of the game taken in, %d results"),*N,X.Queue.Num());}
  if(Done.Num()&&StoreNow(Place()))for(const auto& N:Done)DeleteSealed(N);
 }
 int32 Waiting() const {return Queue.Num()+Parked.Num()+(Empty(Open)?0:1);}
 // ---- numbers
 // A second copy before the account's numbers count: what the files and this game hold goes along as the higher of both.
 void Jot(){
  auto N=BooksNow();const FString Whose=Mark();if(Id.IsEmpty()||!Whose.IsEmpty()&&Whose!=Id||!Beyond(N,Mirror))return;Mirror=N;Clear();Owner=Id;OwnerName=V.Name;Queue.Add({JotId,N,TEXT("own")});StoreNow(More);Clear();
 }
 void Gather(){if(!Hold){if(Second)Jot();return;}auto N=BooksNow();const auto D=Since(Mirror,N);if(!Empty(D)){Join(Open,D);Mirror=MoveTemp(N);Store();}}
 static void Take(FBooks& To,const FReport& R){if(R.From.IsEmpty())Join(To,R.B);else Raise(To,R.B);}
 FBooks Whole() const {FBooks B=Base;for(const auto& R:Parked)Take(B,R);for(const auto& R:Queue)Take(B,R);Join(B,Open);return B;}
 // Whose numbers the files in this folder hold. Nobody's: the account was never in here.
 static FString MarkFile(){return FPaths::ProjectSavedDir()/TEXT("Account.mark");}
 static FString Mark(){FString S,Who;FFileHelper::LoadFileToString(S,*MarkFile(),FFileHelper::EHashOptions::None,FILEREAD_Silent);FParse::Value(*S,TEXT("owner="),Who);return Who;}
 void Put(bool Story){
  if(!Locked){const auto W=Whole();if(!Same(W,BooksNow()))BooksPut(W,Story);if(Marked!=Owner&&FFileHelper::SaveStringToFile(TEXT("STAY LIT ACCOUNT 1\r\nowner=")+Owner+TEXT("\r\n"),*MarkFile(),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))Marked=Owner;}
  Mirror=BooksNow();
 }
 // Before the files in this folder are written over: do they hold more than the account knows? Mine: they may be this player's.
 void Meet(bool Mine,bool Copied){
  FBooks Here=BooksNow(),W=Whole();Marked=Mark();const bool Grown=Beyond(Here,W);Mine&=Marked.IsEmpty()||Marked==Owner;
  const bool Old=Here.Any()||FPaths::FileExists(FPaths::ProjectSavedDir()/TEXT("Career.txt"))||FPaths::FileExists(FPaths::ProjectSavedDir()/TEXT("Stats.txt")); // there is something to write over
  if(Second||Others){Locked=true;Mirror=Here;if(!Second)StoreNow(Place());else Store();return;} // another copy writes these files too, and what it earns is in its own file already. The next start looks at them
  if(Old&&(Grown||Marked!=Owner)&&!Copied&&!Copy()){Locked=true;Mirror=Here;Store();return;} // no copy, then nothing is replaced
  if(Grown){UE_LOG(LogTemp,Display,TEXT("ACCOUNT the files here hold more: %lld XP, %lld kills, %d achievements, the account %lld, %lld, %d. They are %s"),Here.Xp,Here.Kills(),Here.Earned(),W.Xp,W.Kills(),W.Earned(),!Mine?TEXT("somebody else's"):Marked.IsEmpty()?TEXT("new to the account"):TEXT("the account's own"));
   if(Mine){if(!Further(Here.Story,W.Story))Here.Story.Reset();Seal();Queue.Add({NewId(),Here,Marked.IsEmpty()?TEXT("pc"):TEXT("own")});}else Less(Here,W);}
  if(!StoreNow(Place())&&Old){Locked=true;Mirror=Here;return;}
  Put(Title);
 }
 // What the server says now. When it is less than it had confirmed before, it was set back to an older day, and gets the rest again.
 void Settle(const FBooks& P,const FReport* Done){
  FBooks Was=Base;Base=P;FBooks Old=Was;for(const TCHAR* K:{TEXT("chapter"),TEXT("beat")})Old.Story.Remove(K);if(const auto C=P.Story.Find(TEXT("chapter")))Old.Story.Add(TEXT("chapter"),*C);if(const auto C=P.Story.Find(TEXT("beat")))Old.Story.Add(TEXT("beat"),*C); // a campaign begun anew is no loss
  if(!Beyond(Old,P))return;UE_LOG(LogTemp,Warning,TEXT("ACCOUNT the server has less than before (%lld XP, %lld kills, %d achievements, before %lld, %lld, %d), it gets the higher numbers again"),P.Xp,P.Kills(),P.Earned(),Was.Xp,Was.Kills(),Was.Earned());
  if(Done)Take(Was,*Done);if(!Further(Was.Story,P.Story))Was.Story.Reset();Queue.Insert({NewId(),Was,TEXT("account")},0);StoreNow(Place());
 }
 // The account's numbers count from here on.
 void Adopt(const FBooks& P,bool Mine,bool Copied){Settle(P,nullptr);Owner=Id;OwnerName=V.Name;Hold=true;Confirmed=true;Try.Reset();V.Carries=false;Meet(Mine,Copied);Save();}
 // Every save file as it is now, in a folder beside them. Nothing is ever deleted from there.
 static TArray<TPair<FString,FString>> SaveFiles(){
  TArray<TPair<FString,FString>> L;for(const TCHAR* N:{TEXT("Career.txt"),TEXT("Stats.txt"),TEXT("Achievements.txt"),TEXT("Campaign.txt")})for(const TCHAR* T:{TEXT(""),TEXT(".bak")})L.Add({FString(N)+T,FPaths::ProjectSavedDir()/N+T});
  L.Add({TEXT("StayLitProfile.ini"),FPaths::ProjectSavedDir()/TEXT("StayLitProfile.ini")});L.Add({TEXT("GameUserSettings.ini"),FPaths::ProjectSavedDir()/TEXT("Config/Windows/GameUserSettings.ini")});L.RemoveAll([](const auto& P){return !IFileManager::Get().FileExists(*P.Value);});return L;
 }
 // The account has less than this PC had. That is right when the numbers here belong to somebody else, but nobody should wonder.
 void Less(const FBooks& Here,const FBooks& P){
  V.Note.Reset();if(P.Covers(Here))return;if(Kept.IsEmpty())Copy();Passing=false;V.Note=FString::Printf(TEXT("These are the numbers of %s. This PC had more, from another player: %lld kills. They are kept in %s."),*V.Name,Here.Kills(),*Kept);
  UE_LOG(LogTemp,Display,TEXT("ACCOUNT the numbers of %s are shown (%lld XP, %lld kills, %d achievements); this PC had %lld, %lld, %d, kept in %s"),*V.Name,P.Xp,P.Kills(),P.Earned(),Here.Xp,Here.Kills(),Here.Earned(),*Kept);
 }
 bool Copy(){
  const FString Day=TEXT("BeforeAccount-")+FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"));const auto Files=SaveFiles();
  for(const auto& F:{FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Folders[0]}){bool Ok=true;for(const auto& P:Files){TArray<uint8> A,B;const FString To=F/Day/P.Key;Ok=Ok&&IFileManager::Get().Copy(*To,*P.Value,true,true)==COPY_OK&&FFileHelper::LoadFileToArray(A,*P.Value,FILEREAD_Silent)&&FFileHelper::LoadFileToArray(B,*To,FILEREAD_Silent)&&A==B;}if(Ok){ // read back: a full disk is noticed here, before anything is replaced
   Kept=F==Folders[0]?TEXT("the folder ")+F/Day:TEXT("the folder ")+Day+TEXT(" next to your saves");UE_LOG(LogTemp,Display,TEXT("ACCOUNT %d save files copied to %s"),Files.Num(),*(F/Day));return true;}}
  UE_LOG(LogTemp,Warning,TEXT("ACCOUNT the save files could not be copied"));return false;
 }
 // ---- talking
 void Send(FAsk& A){A.Token=Token;Busy=true;Line.Ask(MoveTemp(A));}
 void Words(){
  const bool Make=Create;FAsk A;A.Kind=AskWords;A.Path=Make?TEXT("/account/create"):TEXT("/account/login");A.Body=FString::Printf(TEXT("{\"name\":%s,\"password\":%s}"),*Quote(Name),*Quote(Secret));Busy=V.Busy=true;Line.Ask(MoveTemp(A));
 }
 void Forget(){for(auto& C:Secret)C=TEXT('x');Secret.Reset();}
 void Stock(){
  BooksSave();if(SentTry!=Try&&!Copy()){Next=Now()+60;return;} // no copy, no takeover. The game goes on as it is
  Sent=BooksNow();SentTry=Try;FString Files=TEXT("{");for(const auto& P:SaveFiles()){TArray<uint8> B;if(FFileHelper::LoadFileToArray(B,*P.Value,FILEREAD_Silent)&&B.Num()<100*1024)Files+=FString::Printf(TEXT("%s%s:\"%s\""),Files.Len()>1?TEXT(","):TEXT(""),*Quote(P.Key),*FBase64::Encode(B));}
  FAsk A;A.Kind=AskStock;A.Path=TEXT("/account/stock");A.Body=FString::Printf(TEXT("{\"since\":%lld,\"try\":%s,\"v\":%s,\"books\":{%s},\"files\":%s}}"),FMath::Max<int64>(1,Sent.Num(TEXT("since"))),*Quote(Try),*Quote(Version),*Text(Sent),*Files);Send(A);
 }
 void Trouble(int32 Status){V.Online=Status>0&&Status<500;Next=Now()+Wait;Wait=FMath::Min(Wait*2,300.);}
 void Expelled(){Token.Reset();V.State=EAccount::Ask;V.Error=TEXT("Please log in again.");Offer();Save();UE_LOG(LogTemp,Display,TEXT("ACCOUNT the server wants a new log in"));}
 void Hear(const FReply& R){
  if(R.Kind==AskTable){BusyTable=false;HearTable(R);return;}Busy=false;if(R.Kind==AskOut)return;
  const bool Good=R.Status==200&&R.Doc;if(Good){V.Online=true;Wait=10;Next=0;if(Line.Given.IsEmpty()&&R.Address!=Line.Known){Line.Known=R.Address;Save();}}
  if(R.Kind==AskWords){HearWords(R,Good);return;}
  if(Token.IsEmpty()&&!Good)return;if(R.Status==401){Expelled();return;}
  FBooks P;if(Good&&!Read(Sub(R.Doc,TEXT("profile")),P)){UE_LOG(LogTemp,Warning,TEXT("ACCOUNT the answer holds no profile, nothing is changed"));Trouble(500);return;}
  const bool Piece=R.Kind==AskReport||R.Kind==AskMerge;if(Piece&&(R.Status==400||R.Status==404)&&Queue.Num()){UE_LOG(LogTemp,Warning,TEXT("ACCOUNT the server does not understand result %s, it is kept"),*Queue[0].Id);Parked.Add(Queue[0]);Queue.RemoveAt(0);Store();return;}
  if(!Good){Trouble(R.Status);return;}
  if(R.Kind==AskStock){HearStock(R,P);return;}
  if(!Hold){Clear();Adopt(P,true,false);return;} // progress.dat is gone, the server has everything but the last minute
  if(Piece&&Queue.Num()){
   const FReport Done=Queue[0];const FBooks Was=Base;Queue.RemoveAt(0);Settle(P,&Done);
   if(!Done.From.IsEmpty()){const FString How=Word(R.Doc,TEXT("merge"));UE_LOG(LogTemp,Display,TEXT("ACCOUNT the higher of both, %s: %s"),*Done.From,*How);
    if(!P.Covers(Done.B)){if(Kept.IsEmpty())Copy();if(How==TEXT("other"))Less(Done.B,P);else if(How==TEXT("doubt"))Doubted();else{Passing=false;V.Note=FString::Printf(TEXT("Not everything on this PC could be added to your account. The files as they were are in %s."),*Kept);}Save();}
    else if(How==TEXT("raised")&&Done.From!=TEXT("account")&&!Kept.IsEmpty()&&(P.Xp-Was.Xp>3000||P.Kills()-Was.Kills()>50||P.Earned()>Was.Earned())){ // the last seconds before a crash are not worth a word
     Passing=true;V.Note=FString::Printf(TEXT("This PC had numbers your account did not know. The higher ones count now. The files as they were are in %s."),*Kept);}}
  }else Settle(P,nullptr);
  Gather();Put(Title);Store();UE_LOG(LogTemp,Display,TEXT("ACCOUNT the server has %lld XP, %lld kills, %d achievements, %d results waiting"),Base.Xp,Base.Kills(),Base.Earned(),Waiting());
 }
 void HearWords(const FReply& R,bool Good){
  V.Busy=false;const FString Who=Word(R.Doc,TEXT("id")),NewToken=Word(R.Doc,TEXT("token"));FBooks P;
  if(Good&&!Who.IsEmpty()&&NewToken.Len()==64&&Read(Sub(R.Doc,TEXT("profile")),P)){
   const FString NewName=Word(R.Doc,TEXT("name")).Left(64);Gather();const bool Lost=Hold&&Owner!=Who&&OwnerName==NewName&&!P.Any(),Else=Hold&&Owner!=Who&&!Lost;
   if(Else&&!PutAside()){Forget();V.Error=TEXT("This PC could not keep the results of the player before you. Make room on the disk and try again.");return;} // the numbers of whoever was here before go to the side
   Forget();V.Error.Reset();V.Name=NewName;V.State=EAccount::In;V.Fresh=true;V.Note.Reset();Offline=false;Token=NewToken;const bool Repeat=Id==Who&&!Try.IsEmpty();
   if(Lost){UE_LOG(LogTemp,Display,TEXT("ACCOUNT the server had lost %s, the new account gets everything"),*V.Name);Owner=Who;} // FString compares without case
   Id=Who;
   if(Hold){OwnerName=V.Name;Confirmed=true;Try.Reset();StoreNow(Place());Save();FAsk A;A.Kind=AskMe;A.Path=TEXT("/account/me");Send(A);return;}
   if(Else){if(!Second&&LoadProgress(Aside(Id))&&Owner!=Id)Clear();Hold=!Owner.IsEmpty();if(!Second)TakeIn();Kept.Reset();Adopt(P,false,Copy());return;}
   Confirmed=false;if(!Repeat)Try=NewId();if(Second)Twice();Save();UE_LOG(LogTemp,Display,TEXT("ACCOUNT logged in as %s"),*V.Name);return;} // Repeat: the answer to this takeover may only have got lost
  if(Good){Forget();V.Error=TEXT("The server has a problem right now. Try again later.");return;} // never take an account without its numbers
  if(!R.Status||R.Status>=500){ // play now, log in later
   V.Online=false;V.Error=TEXT("The server does not answer. Play on, you are logged in as soon as it does.");Again=Now()+20;if(V.State==EAccount::Ask)V.State=EAccount::Offline;return;}
  Forget();V.Error=Word(R.Doc,TEXT("msg"));if(V.Error.IsEmpty())V.Error=TEXT("That did not work. Try again later.");if(V.State==EAccount::Offline&&Title&&!Offline)V.State=EAccount::Ask;
 }
 void Doubted(){Passing=false;V.Note=FString::Printf(TEXT("The numbers on this PC do not fit together, so they were not added to your account. The server keeps them, and the files as they were are in %s. If they are right, tell the people who run the server."),*Kept);}
 void HearStock(const FReply& R,const FBooks& P){
  const FString How=Word(R.Doc,TEXT("stock"));FBooks Took;const bool Has=Read(Sub(R.Doc,TEXT("took")),Took);
  if(How==TEXT("taken")||How==TEXT("empty")){
   // The server must have all of it before anything here is replaced.
   if(!Has||!P.Covers(Took)||!Sent.Covers(Took)||Took.Xp<=0&&Sent.Xp>0){UE_LOG(LogTemp,Warning,TEXT("ACCOUNT the takeover does not fit: here %lld XP, %lld kills, %d achievements, there %lld, %lld, %d. Everything stays as it is"),Sent.Xp,Sent.Kills(),Sent.Earned(),P.Xp,P.Kills(),P.Earned());Trouble(500);Next=Now()+300;return;}
   Clear();Open=Since(Took,BooksNow());Adopt(P,true,true); // what was earned while the answer was on its way is still to be sent
   UE_LOG(LogTemp,Display,TEXT("ACCOUNT took over %lld XP, %lld kills, %d achievements; the account has %lld, %lld, %d"),Took.Xp,Took.Kills(),Took.Earned(),P.Xp,P.Kills(),P.Earned());Sealed=0;return;}
  UE_LOG(LogTemp,Display,TEXT("ACCOUNT this PC's numbers: %s. The account has %lld XP, here were %lld"),*How,P.Xp,Sent.Xp);
  if(How==TEXT("had")||How==TEXT("other")||How==TEXT("closed")||How==TEXT("doubt")){Clear();Adopt(P,How==TEXT("had"),true);if(How==TEXT("doubt")){Doubted();Save();}}else Trouble(500); // had: what was earned since then is still missing there
 }
 void HearTable(const FReply& R){
  const TArray<TSharedPtr<FJsonValue>>* A=nullptr;if(R.Status!=200||!R.Doc||!R.Doc->TryGetArrayField(TEXT("boards"),A)){TableError=TEXT("The server does not answer. Try again later.");return;}
  TableError.Reset();TArray<FBoard> New;const auto Row=[](const FDoc& D){FBoardRow W;W.Place=int32(Num(D,TEXT("place")));W.Name=Word(D,TEXT("name"));W.Shown=Word(D,TEXT("shown"));W.Line=Word(D,TEXT("line"));W.Value=Num(D,TEXT("value"));W.You=Yes(D,TEXT("you"));return W;};
  for(const auto& X:*A){const FDoc* D=nullptr;if(!X->TryGetObject(D))continue;auto& B=New.AddDefaulted_GetRef();B.Id=FName(*Word(*D,TEXT("id")));B.Title=Word(*D,TEXT("title"));B.Note=Word(*D,TEXT("note"));if(const auto Y=Sub(*D,TEXT("you")))B.You=Row(Y);
   const TArray<TSharedPtr<FJsonValue>>* L=nullptr;if((*D)->TryGetArrayField(TEXT("rows"),L))for(const auto& Z:*L){const FDoc* W=nullptr;if(Z->TryGetObject(W)&&B.Rows.Num()<50)B.Rows.Add(Row(*W));}}
  Table=MoveTemp(New);
 }
 void Step(){
  FReply R;while(Line.Hear(R))Hear(R);const double T=Now();
  if(const uint32 H=BooksTale();T-Gathered>10||H!=TaleWas){TaleWas=H;Gathered=T;Gather();} // a new place in the campaign at once: after a crash progress.dat counts, not Campaign.txt
  V.Waiting=Hold||!Token.IsEmpty()?Waiting():0;while(Plan.Num()&&T-Began>=Plan[0].Key){const FString What=Plan[0].Value;Plan.RemoveAt(0);Test(What);}
  if(Busy||V.Busy||T<Next)return;
  if(Token.IsEmpty()){if(!Secret.IsEmpty()&&T>Again)Words();return;}
  if(!Confirmed){if(!Second)Stock();return;} // two would both send what was earned since
  if(!Hold){FAsk A;A.Kind=AskMe;A.Path=TEXT("/account/me");Send(A);return;}
  if(Queue.IsEmpty()&&!Empty(Open)&&T-Sealed>90){Sealed=T;Gather();Seal();Store();}
  if(Queue.Num()&&!Queue[0].From.IsEmpty()){FAsk A;A.Kind=AskMerge;A.Path=TEXT("/account/merge");A.Body=FString::Printf(TEXT("{\"id\":%s,\"v\":%s,\"from\":%s,\"books\":{%s}}"),*Quote(Queue[0].Id),*Quote(Version),*Quote(Queue[0].From),*Text(Queue[0].B));Send(A);return;}
  if(Queue.Num()){FAsk A;A.Kind=AskReport;A.Path=TEXT("/account/report");A.Body=FString::Printf(TEXT("{\"id\":%s,\"v\":%s,%s}"),*Quote(Queue[0].Id),*Quote(Version),*Text(Queue[0].B));Send(A);}
 }
 void Leave(){if(Left)return;Left=true; // the engine has ended its tickers by now
  FTSTicker::RemoveTicker(Tick);Tick.Reset();Gather();if(Hold)StoreNow(Place());Forget();Line.End();UE_LOG(LogTemp,Display,TEXT("ACCOUNT closed, %d results wait for the next start"),Waiting());}
 void Test(const FString& What){ // -LitAccountDo="2:create Name Password|9:play 30 900|12:dump|20:quit"
  TArray<FString> W;What.ParseIntoArrayWS(W);if(!W.Num())return;UE_LOG(LogTemp,Display,TEXT("ACCOUNT TEST %s %s"),*W[0],W.Num()>1?*W[1]:TEXT(""));
  if(W[0]==TEXT("create")&&W.Num()>2)AccountCreate(W[1],W[2]);else if(W[0]==TEXT("login")&&W.Num()>2)AccountLogin(W[1],W[2]);else if(W[0]==TEXT("offline"))AccountOffline();else if(W[0]==TEXT("logout"))AccountLogout();else if(W[0]==TEXT("boards"))AskBoards();
  else if(W[0]==TEXT("play")&&W.Num()>2)BooksAdd(FCString::Atoi(*W[1]),FCString::Atoi(*W[2]));else if(W[0]==TEXT("beat")&&W.Num()>3)BooksTurn(FCString::Atoi(*W[1]),FCString::Atoi(*W[2]),FCString::Atoi(*W[3]));
  else if(W[0]==TEXT("die"))FPlatformMisc::RequestExit(true);else if(W[0]==TEXT("send"))Sealed=Gathered=0;else if(W[0]==TEXT("quit"))FPlatformMisc::RequestExit(false);
  const auto B=BooksNow();UE_LOG(LogTemp,Display,TEXT("ACCOUNT TEST state %d name %s offer %s carries %d level %d, xp %lld kills %lld feats %d places %d wave %lld title %lld story %d, hold %d waiting %d online %d boards %d error %s note %s"),int32(V.State),*V.Name,*V.Offer,V.Carries,V.CarriesLevel,B.Xp,B.Kills(),B.Earned(),B.Places.Num(),B.Num(TEXT("best.wave")),B.Picks.FindRef(TEXT("title")),B.Story.Num(),Hold,Waiting(),V.Online,Table.Num(),*V.Error,*V.Note);
 }
};
static FDesk& Desk(){static FDesk* D=new FDesk;return *D;} // never taken down: the thread has ended long before
}
using AccountKit::Desk;using AccountKit::FAsk;using AccountKit::FDesk;
// ---- what the pages and the game use
const FAccountView& Account(){return Desk().V;}
bool AccountHolds(){return Desk().Hold;}
void AccountStep(ARunner*){Desk().Start();}
void AccountQuiet(bool Title,bool Over){auto& D=Desk();static bool Was=true;const bool Is=Title||Over;if(Is&&!Was)D.Sealed=D.Gathered=0;Was=Is;D.Title=Title;}
bool BooksCanStory(){return Desk().Title;}
void AccountSeen(){Desk().V.Fresh=false;}
FString AccountNameFault(const FString& N){
 if(N.Len()<3||N.Len()>20)return TEXT("A name has 3 to 20 characters.");if(N.StartsWith(TEXT(" "))||N.EndsWith(TEXT(" "))||N.Contains(TEXT("  ")))return TEXT("A name cannot start or end with a space or have two in a row.");
 int32 Letters=0;for(TCHAR C:N){if(C<0x250&&FChar::IsAlnum(C))Letters++;else if(C!=TEXT(' ')&&C!=TEXT('_')&&C!=TEXT('-')&&C!=TEXT('.'))return TEXT("A name can only have letters, digits, spaces and _ - .");}
 return Letters<2?TEXT("A name needs at least two letters or digits."):TEXT("");
}
FString AccountWordFault(const FString& W){return W.Len()<8||W.Len()>72?TEXT("A password has 8 to 72 characters."):TEXT("");}
static void Knock(bool Create,const FString& Name,const FString& Password){
 auto& D=Desk();if(D.V.State==EAccount::Closed||D.V.State==EAccount::In||D.V.Busy)return;D.V.Error=AccountNameFault(Name);if(D.V.Error.IsEmpty())D.V.Error=AccountWordFault(Password);if(!D.V.Error.IsEmpty())return;
 D.Create=Create;D.Name=Name;D.Secret=Password;D.Words();
}
void AccountCreate(const FString& Name,const FString& Password){Knock(true,Name,Password);}
void AccountLogin(const FString& Name,const FString& Password){Knock(false,Name,Password);}
// Whoever stays offline because nobody answered is asked again next time.
void AccountOffline(){auto& D=Desk();if(D.V.State!=EAccount::Ask)return;D.V.State=EAccount::Offline;if(D.V.Error.IsEmpty()||D.V.Online){D.Offline=true;D.V.Error.Reset();}D.Save();}
void AccountLogout(){
 auto& D=Desk();if(D.V.State!=EAccount::In)return;D.Gather();FAsk A;A.Kind=AccountKit::AskOut;A.Path=TEXT("/account/logout");D.Send(A);D.Token.Reset();D.Offline=true;D.V.State=EAccount::Offline;D.V.Fresh=false;D.Offer();D.Save();D.Store();
}
void AccountAsk(){auto& D=Desk();if(D.V.State==EAccount::Offline){D.V.State=EAccount::Ask;D.V.Error.Reset();D.Offer();}}
const TArray<FBoard>& Boards(){return Desk().Table;}
bool BoardsBusy(){return Desk().BusyTable;}
FString BoardsError(){return Desk().TableError;}
void AskBoards(){auto& D=Desk();if(D.V.State==EAccount::Closed||D.BusyTable||FDesk::Now()-D.AskedTable<20)return;D.AskedTable=FDesk::Now();D.BusyTable=true;FAsk A;A.Kind=AccountKit::AskTable;A.Path=TEXT("/boards");A.Token=D.Token;D.Line.Ask(MoveTemp(A));}
}
