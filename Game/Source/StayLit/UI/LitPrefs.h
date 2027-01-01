#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
class APlayerController;class UWorld;
// Player settings added with the new menus, next to the older ones that ARunner still owns.
// All of them live in [NightShift] of the user settings file.
namespace Lit {
enum EAct:int32 {Forward,Backward,StepLeft,StepRight,Sprint,Crouching,Gliding,Jumping,Fire,Aiming,Reload,Torch,Crate,Revive,CallWave,Slot1,Slot2,Slot3,Slot4,Slot5,Acts};
enum EColors:int32 {Standard,RedGreen,BlueYellow};
constexpr int32 FovLow=104,FovHigh=140;
struct FPrefs {
 int32 Map=6;               // last district chosen
 int32 Look=0;              // which survivor you are, see LookName; picked at random the first time
 int32 Master=100,Effects=100;
 int32 Fov=130;             // hip view with the body camera lens, FovLow to FovHigh
 int32 FrameLimit=90;       // 0 is unlimited
 int32 TextSize=100,Colors=Standard;
 bool VSync=false,Calm=false,MiniMap=true,Subtitles=true; // Calm is reduced motion
 bool AutoShut=false;       // a blow closes the page that is open; off, because in a crowd it would take the crate away in the middle of a purchase
 FKey Keys[Acts];
 FPrefs();
 void Load();
 void Save() const;
 void ResetKeys();
 // Pushes display and audio values to the engine.
 void Apply(UWorld* World) const;
};
FPrefs& Prefs();
const TCHAR* ActName(EAct A);
inline FKey Key(EAct A){return Prefs().Keys[A];}
FString KeyName(const FKey& K);
inline FString KeyName(EAct A){return KeyName(Key(A));}
// Gives a key to an action. If another action had it, the two swap.
void Bind(EAct A,const FKey& K);
bool Bindable(const FKey& K);
// Music and ambience stay out of the effects volume.
class USoundClass* ScoreClass();
}
