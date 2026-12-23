#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Containers/Ticker.h"
#include "HAL/PlatformProcess.h"
#include "LobbyLink.generated.h"

// The line to the lobby server. It lives as long as the game does, so it carries on through
// level loads. Everything here is what the server last said; the game only asks.
UCLASS()
class ULobbyLink : public UGameInstanceSubsystem {
 GENERATED_BODY()
public:
 struct FSeat {FString Name;bool Ready=false,You=false;};
 struct FRoom {int32 Id=0,Players=0,Wave=0;FString Phase;bool Endless=true;};
 static ULobbyLink* Get(const UObject* Owner);
 virtual void Initialize(FSubsystemCollectionBase& Collection) override;
 virtual void Deinitialize() override;
 void Open(const FString& DisplayName);
 void Close();
 void Join(int32 Room);
 void Leave();
 void SetReady(bool On);
 void SetName(const FString& DisplayName);
 bool Active() const {return Process.IsValid();}
 const FRoom* Room(int32 Id) const {return Rooms.FindByPredicate([Id](const FRoom& R){return R.Id==Id;});}

 bool Online=false,Ready=false,Go=false,Installed=true;
 int32 Lobby=0,Left=0,Max=0,Difficulty=1,Port=0;
 FString Phase,Name,Note,Failure;
 TArray<FSeat> Seats;
 TArray<FRoom> Rooms;
 // Set while this game is on its way into a match or inside one.
 bool Travelled=false;
 TWeakObjectPtr<UWorld> From;
 // -LitRun="9:click 2|20:shot showui" plays menu clicks and commands at set seconds, for testing.
 TArray<TPair<float,FString>> Script;
 FString NextCue();
private:
 bool Pump(float);
 void Hear(const FString& Line);
 void Send(const FString& Line);
 void Forget();
 FProcHandle Process;
 void *ReadEnd=nullptr,*ChildWrite=nullptr,*ChildRead=nullptr,*WriteEnd=nullptr;
 TArray<uint8> Pending;
 FTSTicker::FDelegateHandle Ticker;
};
