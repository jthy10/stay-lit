#pragma once
#include "CoreMinimal.h"
class ARunner;class AField;
// What the screens need to know from the game. Defined next to the game code in LitBridge.inl.
namespace Lit {
constexpr int32 Districts=4;             // the towns, a card each
constexpr int32 Choices=5;               // and the whole line, Night::TransitMap, on a banner of its own
FString LookName(int32 Look);           // which survivor: two men, then two women
FString LookNote(int32 Look);
int32 MapAt(int32 Choice);              // place in the row of cards to district number
int32 ChoiceOf(int32 District);
FString MapName(int32 District);
FString MapStory(int32 District);
FString MapWeather(int32 District);
const TCHAR* MapWeatherIcon(int32 District);
bool EndlessOnly(int32 District);
FString ModeName(bool Endless);
FString ModeNote(bool Endless);
bool WholeLine(int32 District);         // Transit, in the menu
FString ModeName(int32 District,bool Endless);
FString ModeNote(int32 District,bool Endless);
FString PlayedMode(const AField* S);    // the mode of the match that is running
FString DifficultyName(int32 D);
FString DifficultyNote(int32 D);
struct FDeal {FString Name,Note,Tag;int32 Price=0;bool Open=false,Owned=false,Late=false;}; // Late: Tag is a clock, not something owned
constexpr int32 Deals=29; // 0-6 guns and health, 7-11 perks, 12-15 gun upgrades; on the line and in the far shops also 16-19 guns rebuilt, 20-23 pistols, 24-27 special rounds, 28 lost luggage
FDeal Deal(const ARunner* P,int32 Which);
TArray<int32> Shelf(const ARunner* P,int32 Page); // what the crate shows on that page, in the order of the number keys
TArray<int32>& ShelfShown();            // the same as the page was built with
// ---- Transit. Stops are counted in the order the train calls, 0 to 3.
struct FLine {bool On=false,Cleared=false,Riding=false,Aboard=false,Arrived=false,Missed=false;int32 Here=0,Next=1,Round=1,Stops=0,Part=0,In=0,Up=0;float Left=0,Whole=0,Along=0,Eta=0;}; // Part: Night::ERun. Cleared: the train that takes everyone on is wanted or here. Eta: seconds until the train that was called is here. Arrived: it is only letting people off. In of Up survivors are aboard
FLine LineOf(const ARunner* P);
FString StopName(int32 Stop);
FString LineNews(const ARunner* P);     // one sentence on where the match stands
struct FShelfNote {FString Town,Sells;bool Next=false;};
TArray<FShelfNote> OtherShelves(const ARunner* P); // what the crates at the other stops have that this one does not
FString OnlyHere(const ARunner* P);
bool AtDepot(const ARunner* P);        // shopping at the cheaper crate
int32 ListPrice(int32 Which);           // what a fresh survivor pays; 0 if it starts with them
struct FGun {FString Name,Note;int32 Slot=0,Damage=0,Pellets=1,Magazine=0,Price=0,Refill=0,RefillPrice=0;float Rate=0,Reload=0;};
FGun Gun(int32 Index);                  // 0-4, in number key order
void Commit(ARunner* P);                // save and apply the settings ARunner owns
void SaveMatchRules(ARunner* P);
void ResetSettings(ARunner* P);
void Leave(ARunner* P,int32 Menu);      // move to another title screen page
void SeenGuide();
const TCHAR* QualityName(int32 i);
const TCHAR* EffectName(int32 i);
FString Version();
bool Hosted();
// ---- the map, from MiniMap.inl. Places are fractions of the picture, from its top left corner.
struct FSheetView {class UTexture2D* Picture=nullptr;FVector2D Here;float Yaw=0;bool Below=false;struct FMark {FString Name;FVector2D At;double Kind;};TArray<FMark> Names,Marks;};
bool MapSheet(const ARunner* P,FSheetView& Out); // Names carry the size of the area in Kind; Marks 0 crate, 1 open depot, 2 closed depot, 3 exit, 4 teammate
FString PlaceName(const ARunner* P);
// ---- the long night (LongNight.inl)
struct FBoonCard {FString Name,Line;int32 Boon=0,Held=0;};
TArray<FBoonCard> BoonCards(const ARunner* P);  // what is on offer during the ride
FString BoonsHeld(const ARunner* P);
float BoonLeft(const ARunner* P);        // seconds to choose in
int32 Asked(const ARunner* P);           // a question is open: 1 which boon, 2 go home or ride on
bool LuckSpins();FString LuckSays();int32 LuckGood();FString LuckChances(); // the suitcase: still being opened, what it says, how good it was (-1 to 2, 0 for no news)
int32 ShopKind(const ARunner* P);        // ARunner::AtCrate
bool Solo(const ARunner* P);            // nobody else is in the match, so it can stop
}
