// Stands in for ../Account.cpp while that is not there, for picture tests of the pages only. Empty as soon as the real one exists.
#if !__has_include("../Account.cpp")
#include "../Account.h"
#include "Misc/CommandLine.h"
#include "HAL/PlatformTime.h"
namespace Lit {
static FAccountView V;static double At=0,Asked=0;static FString Try;static bool Login=false;static TArray<FBoard> All;
const FAccountView& Account(){
 static const bool On=FCString::Stristr(FCommandLine::Get(),TEXT("-LitAccountStub"))!=nullptr;static bool Begun=false;if(!On)return V;
 if(!Begun){Begun=true;V.State=EAccount::Ask;if(FCString::Stristr(FCommandLine::Get(),TEXT("-LitAccountStub=known"))){V.Offer=TEXT("Raven Scout");V.Carries=true;V.CarriesLevel=17;V.CarriesKills=5210;}}
 if(V.Busy&&FPlatformTime::Seconds()-At>1.5){V.Busy=false;if(Try.StartsWith(TEXT("Nonet")))V.Error=TEXT("No connection to the server. Check your internet and try again, or play offline for now.");else if(Try==TEXT("Taken"))V.Error=Login?TEXT("The name or the password is not right."):TEXT("That name is taken. If it is yours, log in.");else{V.State=EAccount::In;V.Name=Try;V.Fresh=V.Online=true;V.Waiting=2;}}
 return V;
}
void AccountSeen(){V.Fresh=false;}
FString AccountNameFault(const FString& N){return N.Len()<3||N.Len()>20?TEXT("A name has 3 to 20 letters or digits."):TEXT("");}
FString AccountWordFault(const FString& W){return W.Len()<8?TEXT("A password needs at least 8 characters."):TEXT("");}
void AccountCreate(const FString& N,const FString&){Try=N;Login=false;At=FPlatformTime::Seconds();V.Busy=true;V.Error.Reset();}
void AccountLogin(const FString& N,const FString& W){AccountCreate(N,W);Login=true;}
void AccountOffline(){V.State=EAccount::Offline;V.Error.Reset();}
void AccountLogout(){V.State=EAccount::Ask;V.Name.Reset();}
void AccountAsk(){V.State=EAccount::Ask;}
const TArray<FBoard>& Boards(){
 if(Asked&&FPlatformTime::Seconds()-Asked>1.5&&!All.Num())for(const TCHAR* T:{TEXT("LEVEL"),TEXT("KILLS"),TEXT("HEAD SHOTS"),TEXT("BOSSES"),TEXT("ROCKLEDGE"),TEXT("HARROW STREET"),TEXT("PINEWOOD"),TEXT("SKYBREAK RELAY"),TEXT("TRANSIT"),TEXT("CAMPAIGN")}){
  auto& B=All.AddDefaulted_GetRef();B.Title=T;B.Note=TEXT("Test lines, not real players.");const int32 n=All.Num();if(n==10)continue;
  for(int32 k=0;k<(n==4?3:50);k++)B.Rows.Add({k+1,k==6?FString(TEXT("Raven Scout")):FString::Printf(TEXT("TEST PLAYER %d"),k+1),FString::Printf(TEXT("%d"),(60-k)*(n==2?311:1)),n==2?FString(TEXT("41% by head shot")):FString(),0,k==6&&n!=2});
  if(n==2)B.You={73,TEXT("Raven Scout"),TEXT("1804"),TEXT("12% by head shot"),0,true};}
 return All;
}
void AskBoards(){if(!Asked)Asked=FPlatformTime::Seconds();}
bool BoardsBusy(){return Asked&&!All.Num();}
FString BoardsError(){return FCString::Stristr(FCommandLine::Get(),TEXT("-LitBoardsDown"))?TEXT("The server does not answer. Try again later."):TEXT("");}
}
#endif
// Empty since Account.cpp is there (built anew for that).
