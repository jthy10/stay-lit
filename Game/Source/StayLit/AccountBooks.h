#pragma once
#include "CoreMinimal.h"
class ARunner;
// What an account holds, as plain names and numbers: the career, lifetime numbers, achievements, places and campaign of one
// player. AccountBooks.inl (part of Ward.cpp) reads and replaces the real books, Account.cpp talks to the server.
namespace Lit {
using FNumbers=TMap<FString,int64>;
struct FBooks {
 int64 Xp=0;FNumbers Picks,Stats,Story;   // finish, title, pistol; the lines of Stats.txt; the lines of Campaign.txt
 TMap<FString,TPair<int64,int64>> Feats;  // progress, and when it was earned
 TSet<FString> Places;
 int64 Num(const TCHAR* Key) const {const auto V=Stats.Find(Key);return V?*V:0;}
 int64 Kills() const {return Num(TEXT("kills"))+Num(TEXT("old.kills"));}
 int32 Earned() const {int32 N=0;for(const auto& F:Feats)N+=F.Value.Value>0;return N;}
 bool Any() const;                         // there is something in it worth keeping
 bool Covers(const FBooks& Less) const {return Xp>=Less.Xp&&Kills()>=Less.Kills()&&Earned()>=Less.Earned();}
};
FBooks BooksNow();
uint32 BooksTale();                         // another number for another place in the campaign
void BooksTurn(int32 Chapter,int32 Beat,int32 Left); // for the test: a new beat, kept as the campaign does it
void BooksPut(const FBooks& B,bool Story);  // replaces everything and saves it. Story: the campaign as well, never while one runs
void BooksSave();                           // what is still only in memory
bool BooksCanStory();                       // no campaign is running
void BooksAdd(int32 Kills,int32 Xp);        // tests only
bool AccountHolds();                        // the account's numbers count, the files here are only a copy: never read them again
void AccountStep(ARunner* Me);              // every frame, for the player of this PC
void AccountQuiet(bool Title,bool Over);    // the title screen is up, the match is over: a good moment to send
}
