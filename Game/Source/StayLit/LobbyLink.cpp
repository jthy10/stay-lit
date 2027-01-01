#include "LobbyLink.h"
#include "Dom/JsonObject.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

static FString Line(const TFunctionRef<void(FJsonObject&)>& Fill){
 auto Object=MakeShared<FJsonObject>();Fill(*Object);FString Text;
 auto Writer=TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Text);FJsonSerializer::Serialize(Object,Writer);
 return Text;
}
ULobbyLink* ULobbyLink::Get(const UObject* Owner){
 const UWorld* World=Owner?Owner->GetWorld():nullptr;auto Game=World?World->GetGameInstance():nullptr;return Game?Game->GetSubsystem<ULobbyLink>():nullptr;
}
namespace Lit {bool TestCopy();}
bool Lit::TestCopy(){static const bool On=!FPaths::FileExists(FPaths::ConvertRelativePathToFull(FPlatformProcess::BaseDir()/FString(TEXT("Tools/StayUpdate.exe"))));return On;}
void ULobbyLink::Initialize(FSubsystemCollectionBase& Collection){
 Super::Initialize(Collection);FString Plan;TArray<FString> Steps;if(!FParse::Value(FCommandLine::Get(),TEXT("LitRun="),Plan,false))return;
 Plan.TrimQuotes().ParseIntoArray(Steps,TEXT("|"));for(const FString& Step:Steps){FString At,What;if(Step.Split(TEXT(":"),&At,&What))Script.Emplace(FCString::Atof(*At),What);}
}
FString ULobbyLink::NextCue(){
 if(!Script.Num())return FString();
 // Steps follow the game's own time, so a slow machine does not press keys before anything could happen.
 static double Clock=0,Seen=0;const double Now=FPlatformTime::Seconds()-GStartTime;if(Seen<=0)Clock=Now;else Clock+=FMath::Min(Now-Seen,.034);Seen=Now;
 if(Clock<Script[0].Key)return FString();
 const FString What=Script[0].Value;Script.RemoveAt(0);UE_LOG(LogTemp,Display,TEXT("LIT RUN %s"),*What);return What;
}
void ULobbyLink::Deinitialize(){Close();Super::Deinitialize();}
void ULobbyLink::Forget(){
 Online=Ready=Go=false;Installed=true;Lobby=Left=Max=Port=0;Phase.Reset();Name.Reset();Note.Reset();Seats.Reset();Rooms.Reset();
}
void ULobbyLink::Open(const FString& DisplayName){
 if(Active())return;
 Forget();Failure.Reset();Pending.Reset();

 FString Version,Server;
 // The public server only takes the released version, so a test copy does not ask. Private rooms have their own way (ARunner::StartRoom).
 if(Lit::TestCopy()&&!FParse::Value(FCommandLine::Get(),TEXT("LitServer="),Server)){Failure=TEXT("Public lobbies are closed in this test copy. Playing with a friend by invite works.");return;}
 GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"),TEXT("ProjectVersion"),Version,GGameIni);
 const FString Exe=FPaths::ConvertRelativePathToFull(FPlatformProcess::BaseDir()/FString(TEXT("Tools/StayRelay.exe")));
 FString Args=TEXT("-mode lobby");if(FParse::Value(FCommandLine::Get(),TEXT("LitServer="),Server))Args+=FString::Printf(TEXT(" -server \"%s\""),*Server);
 if(!FPlatformProcess::CreatePipe(ReadEnd,ChildWrite)||!FPlatformProcess::CreatePipe(ChildRead,WriteEnd,true)){Close();Failure=TEXT("Could not start multiplayer.");return;}
 Process=FPlatformProcess::CreateProc(*Exe,*Args,false,true,true,nullptr,0,nullptr,ChildWrite,ChildRead);
 if(!Process.IsValid()){Close();Failure=Lit::TestCopy()?TEXT("Multiplayer is missing from this copy."):TEXT("Multiplayer is missing from this copy. Select Update game.");return;}
 // The child holds its own copies. Keeping ours open would hide its exit from the pipes.
 FPlatformProcess::ClosePipe(ChildRead,ChildWrite);ChildRead=ChildWrite=nullptr;
 Ticker=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this,&ULobbyLink::Pump),.05f);
 Send(Line([&](FJsonObject& O){O.SetStringField(TEXT("t"),TEXT("hello"));O.SetStringField(TEXT("v"),Version);O.SetStringField(TEXT("name"),DisplayName);}));
}
void ULobbyLink::Close(){
 FTSTicker::RemoveTicker(Ticker);Ticker.Reset();
 // Closing the input ends the helper by itself; it tells the server first.
 FPlatformProcess::ClosePipe(ReadEnd,WriteEnd);FPlatformProcess::ClosePipe(ChildRead,ChildWrite);ReadEnd=WriteEnd=ChildRead=ChildWrite=nullptr;
 if(Process.IsValid()){FPlatformProcess::CloseProc(Process);Process.Reset();}
 Forget();
}
void ULobbyLink::Send(const FString& Text){if(WriteEnd)FPlatformProcess::WritePipe(WriteEnd,Text);}
void ULobbyLink::Join(int32 Id){Send(Line([&](FJsonObject& O){O.SetStringField(TEXT("t"),TEXT("join"));O.SetNumberField(TEXT("lobby"),Id);}));}
void ULobbyLink::Leave(){Go=false;Port=0;Send(TEXT("{\"t\":\"leave\"}"));}
void ULobbyLink::SetReady(bool On){Send(On?TEXT("{\"t\":\"ready\",\"on\":true}"):TEXT("{\"t\":\"ready\",\"on\":false}"));}
void ULobbyLink::SetName(const FString& DisplayName){Send(Line([&](FJsonObject& O){O.SetStringField(TEXT("t"),TEXT("name"));O.SetStringField(TEXT("name"),DisplayName);}));}
bool ULobbyLink::Pump(float){
 const bool Running=FPlatformProcess::IsProcRunning(Process);
 TArray<uint8> Fresh;if(ReadEnd&&FPlatformProcess::ReadPipeToArray(ReadEnd,Fresh))Pending.Append(Fresh);
 for(int32 End;Pending.Find('\n',End);){
  const FUTF8ToTCHAR Wide(reinterpret_cast<const ANSICHAR*>(Pending.GetData()),End);const FString Text=FString::ConstructFromPtrSize(Wide.Get(),Wide.Length());Pending.RemoveAt(0,End+1);
  Hear(Text);if(!Active())return false;
 }
 if(!Running||Pending.Num()>65536){const FString Why=Failure.IsEmpty()?FString(TEXT("Lost connection to the server.")):Failure;Close();Failure=Why;return false;}
 return true;
}
void ULobbyLink::Hear(const FString& Text){
 TSharedPtr<FJsonObject> O;if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),O)||!O.IsValid())return;
 FString Kind;O->TryGetStringField(TEXT("t"),Kind);
 if(Kind==TEXT("error")){O->TryGetStringField(TEXT("msg"),Failure);UE_LOG(LogTemp,Display,TEXT("LOBBY error %s"),*Failure);return;}
 if(Kind==TEXT("port")){O->TryGetNumberField(TEXT("port"),Port);return;}
 if(Kind!=TEXT("state"))return;
 const FString Was=Phase;const bool Before=Go;
 Online=true;O->TryGetStringField(TEXT("name"),Name);O->TryGetNumberField(TEXT("lobby"),Lobby);O->TryGetStringField(TEXT("phase"),Phase);O->TryGetNumberField(TEXT("left"),Left);
 O->TryGetBoolField(TEXT("ready"),Ready);O->TryGetBoolField(TEXT("go"),Go);O->TryGetNumberField(TEXT("max"),Max);O->TryGetNumberField(TEXT("difficulty"),Difficulty);Difficulty=FMath::Clamp(Difficulty,0,3);
 O->TryGetBoolField(TEXT("installed"),Installed);O->TryGetStringField(TEXT("note"),Note);
 Seats.Reset();Rooms.Reset();const TArray<TSharedPtr<FJsonValue>>* List=nullptr;
 if(O->TryGetArrayField(TEXT("players"),List))for(const auto& V:*List)if(const TSharedPtr<FJsonObject>* P;V->TryGetObject(P)&&Seats.Num()<16){auto& Seat=Seats.AddDefaulted_GetRef();(*P)->TryGetStringField(TEXT("name"),Seat.Name);(*P)->TryGetBoolField(TEXT("ready"),Seat.Ready);(*P)->TryGetBoolField(TEXT("you"),Seat.You);}
 if(O->TryGetArrayField(TEXT("lobbies"),List))for(const auto& V:*List)if(const TSharedPtr<FJsonObject>* P;V->TryGetObject(P)&&Rooms.Num()<16){auto& R=Rooms.AddDefaulted_GetRef();(*P)->TryGetNumberField(TEXT("id"),R.Id);(*P)->TryGetNumberField(TEXT("players"),R.Players);(*P)->TryGetNumberField(TEXT("wave"),R.Wave);(*P)->TryGetStringField(TEXT("phase"),R.Phase);(*P)->TryGetBoolField(TEXT("endless"),R.Endless);}
 if(Was!=Phase||Before!=Go)UE_LOG(LogTemp,Display,TEXT("LOBBY %d %s as %s with %d, go %d"),Lobby,*Phase,*Name,Seats.Num(),int(Go));
}
