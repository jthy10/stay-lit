#pragma once
#include "CoreMinimal.h"
// The player's account and the leaderboards, both kept on the lobby server. The pages only read what is here and call the
// functions below. Nothing here ever waits: a call returns at once, and the answer shows up in Account() a moment later.
// The game plays on without an account and without net. Everything is for the game thread.
namespace Lit {
enum class EAccount:uint8 {
 Closed,  // this copy has no accounts (test run, hosted match). Show neither pages nor boards
 Ask,     // nobody is logged in and nobody has chosen yet: show the first page over the title screen
 Offline, // the player chose to play without an account. Everything counts on this PC only, as before
 In};     // logged in. Stays so through every update until the player logs out or uninstalls
struct FAccountView {
 EAccount State=EAccount::Closed;
 FString Name;            // the account's name while logged in
 bool Busy=false;         // a create or log in is on its way: grey the buttons, show a spinner
 FString Error;           // why the last create or log in failed, in plain words for the page. Empty when all is well
 bool Online=false;       // the last call to the server worked
 int32 Waiting=0;         // results that still have to be sent
 FString Offer;           // the name already used on this PC, to fill in for a new account. May be empty
 bool Carries=false;      // there are stats on this PC that a new account takes over. Say so on the create page
 int32 CarriesLevel=1;    // and what they amount to, for that line
 int64 CarriesKills=0;
 FString Note;            // whose numbers are shown, when this PC had more than the account. Empty otherwise; show it under the name
 bool Fresh=false;        // just now logged in or created; the page clears it once it has said welcome
};
const FAccountView& Account();
void AccountSeen();                                             // clears Fresh
// What is wrong with a name or password before it is sent, in plain words; empty when fine.
// A name has 3 to 20 characters: letters, digits, space and _ - . and a password 8 to 72 characters.
FString AccountNameFault(const FString& Name);
FString AccountWordFault(const FString& Password);
void AccountCreate(const FString& Name,const FString& Password); // takes over the stats on this PC
void AccountLogin(const FString& Name,const FString& Password);
void AccountOffline();                                          // "play offline"; can be undone with either of the two above
void AccountLogout();                                           // the pages should ask "sure?" first
void AccountAsk();                                              // show the first page again, from the settings
// ---- leaderboards. Everybody may read them, logged in or not.
struct FBoardRow {int32 Place=0;FString Name,Shown,Line;int64 Value=0;bool You=false;}; // Shown: the value ready to print, "WAVE 21". Line: a small second line, may be empty
struct FBoard {FName Id;FString Title,Note;TArray<FBoardRow> Rows;FBoardRow You;};    // You.Place is 0 when not on it. Rows are at most 50, best first
const TArray<FBoard>& Boards();                                 // empty until the first answer; the last ones stay when the net is gone
void AskBoards();                                               // call when the page opens; asks at most every 20 seconds by itself
bool BoardsBusy();
FString BoardsError();
}
// Ids of the boards, in the order they come: level, kills, heads, bosses, map6, map4, map5, map3, transit, story
