#pragma once
#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateBrush.h"
// Colours, fonts and brushes shared by every screen. Orange means focus or a key action, teal
// means ready or success, red means danger. Nothing else gets a colour.
class UTexture2D;
namespace Lit {
FLinearColor Ember();FLinearColor Teal();FLinearColor Red();FLinearColor Cream();FLinearColor Soft();FLinearColor Dim();FLinearColor Ink();
inline FLinearColor Fade(FLinearColor C,float A){C.A*=A;return C;}
inline FLinearColor Mix(const FLinearColor& A,const FLinearColor& B,float T){return FMath::Lerp(A,B,FMath::Clamp(T,0.f,1.f));}
enum class EFace:uint8 {Head,Body,Bold};
// Head keeps its size. Body and Bold follow the text size setting.
FSlateFontInfo Font(EFace Face,float Size,int32 Spacing=0);
FVector2D Measure(const FString& Text,const FSlateFontInfo& F);
struct FBrushes {
 const FSlateBrush *White,*Plate,*Glow,*FadeLeft,*FadeRight,*FadeUp,*FadeDown,*Round,*Vignette,*Smoke,*Grime,*Frame;
 const FSlateBrush *Disc,*Ring,*Hair,*Dot,*Arrow,*Cone; // the map
};
const FBrushes& Brush();
// Loose images in Content/Ward. Null when the file is missing.
const FSlateBrush* Picture(const FString& File);
const FSlateBrush* Icon(const TCHAR* Name); // Content/Ward/UI/Icons/<Name>.svg
FVector2D PictureSize(const FSlateBrush* B);
// A slow, shared unsteadiness for lamps and embers. Always 1 with reduced motion.
float Flicker(float Seed=0);
bool Calm();
}
