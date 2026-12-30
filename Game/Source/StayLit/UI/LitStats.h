#pragma once
#include "CoreMinimal.h"
class ARunner;struct FSlateBrush;
// Lifetime numbers. Counting and saving are in Stats.inl; the screen only reads what is here.
namespace Lit {
int64 Stat(const TCHAR* Name);
double StatRatio(const TCHAR* Top,const TCHAR* Under); // one by the other, with none counting as one
int64 StatKills();                                     // with those from before this page existed
int64 StatWaves();
int64 StatGun(int32 Tool);
// ---- a gun turning in a lit case, for the finishes on the career page (UI/Showcase.inl)
void CaseLook(int32 Finish);                           // the one under the pointer; stays until another is
int32 CaseFinish();
extern int32 CaseGun;                                  // slot in Slots5 order: 1 pistol, 2 shotgun, 3 rifle, 4 ray gun
void CaseSpin(FVector2D By);
void CaseStep(ARunner* P,float D);
void CaseClose();
const FSlateBrush* CasePicture();
}
