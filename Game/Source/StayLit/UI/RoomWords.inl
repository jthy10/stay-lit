// What a player reads when something happens to a private room. The helper program and the engine speak to programmers
// ("Room occupied or invite rejected", "Cloudflare HTTP 530 timed out"); here it becomes a sentence that says what to do next.
// Included in Ward.cpp before the room's own code. The log keeps the original words.
#include "Engine/NetDriver.h"
namespace Lit {
static FString RoomLast;   // why the last match with a friend ended, until the title has shown it
static double RoomWhen=0;
static const TCHAR* const RoomLost=TEXT("The connection to your friend was lost. Ask for a new invite to go on.");
static const TCHAR* const RoomOld=TEXT("You and your friend have different versions of the game. Both of you need the newest one.");
FString RoomWords(const FString& Raw,bool Joining,bool Playing){
 static FString Was;if(Raw!=Was){Was=Raw;UE_LOG(LogTemp,Display,TEXT("ROOM %s"),*Raw);}
 const auto Has=[&](const TCHAR* Part){return Raw.Contains(Part);};
 if(Raw==TEXT("Connected"))return Playing?FString():FString(TEXT("Your friend is connected.")); // in play it would lie under the pause page all night
 if(Raw==TEXT("Friend disconnected"))return TEXT("Your friend has left. They can come back with the same invite.");
 if(Raw==TEXT("Disconnected"))return RoomLost;
 if(Has(TEXT("occupied"))||Has(TEXT("rejected")))return TEXT("This room is full, or the invite is an old one. Ask your friend for a new invite.");
 if(Has(TEXT("Invalid invite"))||Has(TEXT("Secure URL"))||Has(TEXT("Invalid room code")))return TEXT("That is not a whole invite. Copy it again from your friend's message.");
 if(Has(TEXT("tunnel"))||Has(TEXT("cloudflared")))return TEXT("Your room could not be opened to the internet. Check your connection and open it again.");
 if(Has(TEXT("timed out")))return TEXT("Nobody answers at this invite. Your friend may have closed the room. Ask for a new invite.");
 if(Has(TEXT("Only one usage"))||Has(TEXT("bind:")))return TEXT("Another copy of the game on this PC is already in a room. Close it and try again.");
 if(Raw.StartsWith(TEXT("Error")))return Joining?TEXT("The room could not be reached. Try again, or ask your friend for a new invite."):TEXT("The room could not be opened. Try again.");
 if(Joining&&(Raw.StartsWith(TEXT("Waiting"))||Raw.StartsWith(TEXT("Cloudflare"))||Raw.StartsWith(TEXT("Connecting"))))return TEXT("Looking for your friend's room...");
 return Raw;
}
// The engine says why a line ended before it loads the title, and then forgets it.
void RoomWatch(){
 static bool On=false;if(On||!GEngine)return;On=true;
 GEngine->OnNetworkFailure().AddStatic([](UWorld* W,UNetDriver* D,ENetworkFailure::Type Kind,const FString& Why){
  if(Kind!=ENetworkFailure::PendingConnectionFailure&&(!D||D->GetNetMode()!=NM_Client))return; // a host whose guest is gone plays on
  if(!RoomLast.IsEmpty()&&FPlatformTime::Seconds()-RoomWhen<10)return; // the first word is the reason, a general "connection lost" follows each of them
  const bool Old=Kind==ENetworkFailure::OutdatedClient||Kind==ENetworkFailure::OutdatedServer||Why.Contains(TEXT("incompatible version"));
  RoomLast=Old?FString(RoomOld):Why.Contains(TEXT("Private room"))?FString(TEXT("This room is already full.")):Why.Contains(TEXT("Host closed"))?FString(TEXT("Your friend closed the room.")):Kind==ENetworkFailure::PendingConnectionFailure?FString(TEXT("The room could not be reached. Ask your friend for a new invite.")):FString(RoomLost);
  RoomWhen=FPlatformTime::Seconds();UE_LOG(LogTemp,Display,TEXT("ROOM ended, %s (%s)"),*RoomLast,*Why);
 });
}
// Once, on the title. Nothing for somebody who left by themselves, and nothing old.
FString RoomSaid(){const FString Say=FPlatformTime::Seconds()-RoomWhen<90?RoomLast:FString();RoomLast.Reset();return Say;}
}
