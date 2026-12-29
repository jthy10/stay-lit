#pragma once
#include "CoreMinimal.h"
#include "LitTheme.h"
#include "LitPrefs.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
// The reusable pieces every screen is built from. None of them take keyboard focus: the game
// viewport keeps it, and ULitUI moves its own highlight with the arrow keys.
namespace Lit {
enum class ELook:uint8 {Plain,Primary,Ready,Danger,Tab,Quiet,Card,Row};
using FText_=TAttribute<FText>;
FORCEINLINE FText T(const FString& S){return FText::FromString(S);}
FORCEINLINE FText T(const TCHAR* S){return FText::FromString(S);}
}
// Anything that can be highlighted, clicked or steered.
class SLitHot : public SCompoundWidget {
public:
 SLATE_BEGIN_ARGS(SLitHot):_Look(Lit::ELook::Plain),_Id(0),_On(true),_Marked(false),_Pad(FMargin(0)){}
  SLATE_ARGUMENT(Lit::ELook,Look)
  SLATE_ARGUMENT(int32,Id)            // click id handed to the game; 0 if Press does the work
  SLATE_ARGUMENT(TFunction<void()>,Press)
  SLATE_ARGUMENT(FString,Note)        // shown by screens that describe the highlighted option
  SLATE_ATTRIBUTE(bool,On)
  SLATE_ATTRIBUTE(bool,Marked)        // chosen, as in the open tab or the selected card
  SLATE_ARGUMENT(FMargin,Pad)
  SLATE_DEFAULT_SLOT(FArguments,Content)
 SLATE_END_ARGS()
 void Construct(const FArguments& A);
 virtual void Press();
 virtual bool Adjust(int32 Way){return false;} // left and right on a slider or list
 bool Usable() const {return On.Get();}
 FLinearColor TextColor() const;
 float Heat=0,Glow=0;int32 Id=0;FString Note;bool Listed=false; // Listed ones scroll, so only the page's own Route finds them
 virtual int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool) const override;
 virtual void Tick(const FGeometry&,const double,const float) override;
 virtual void OnMouseEnter(const FGeometry&,const FPointerEvent&) override;
 virtual void OnMouseLeave(const FPointerEvent&) override;
 virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&) override;
 virtual FReply OnMouseButtonDoubleClick(const FGeometry& G,const FPointerEvent& E) override {return OnMouseButtonDown(G,E);}
 virtual FCursorReply OnCursorQuery(const FGeometry&,const FPointerEvent&) const override;
 bool Bright() const;
 void SetContentHere(TSharedRef<SWidget> W){ChildSlot[W];}
protected:
 Lit::ELook Look=Lit::ELook::Plain;TFunction<void()> Do;TAttribute<bool> On,Marked;float Flash=0;
};
// ---- settings rows: a name on the left, a control on the right
class SLitRow : public SLitHot {
public:
 FString Name;
 virtual int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool) const override;
 virtual FVector2D ComputeDesiredSize(float) const override {return FVector2D(900,58);}
protected:
 void Begin(const FString& InName,const FString& InNote,TAttribute<bool> InOn);
 static constexpr float Wide=400;
 float Left(const FGeometry& G) const {return G.GetLocalSize().X-Wide-20;}
 virtual int32 Control(const FGeometry&,FSlateWindowElementList&,int32 Layer,float X,float A) const {return Layer;}
};
class SLitSlider : public SLitRow {
public:
 SLATE_BEGIN_ARGS(SLitSlider):_Low(0),_High(100),_Step(5),_On(true){}
  SLATE_ARGUMENT(FString,Name) SLATE_ARGUMENT(FString,Note) SLATE_ARGUMENT(int32,Low) SLATE_ARGUMENT(int32,High) SLATE_ARGUMENT(int32,Step)
  SLATE_ARGUMENT(TFunction<int32()>,Get) SLATE_ARGUMENT(TFunction<void(int32)>,Set) SLATE_ARGUMENT(TFunction<FString(int32)>,Show) SLATE_ATTRIBUTE(bool,On)
 SLATE_END_ARGS()
 void Construct(const FArguments& A);
 virtual void Press() override {}
 virtual bool Adjust(int32 Way) override;
 virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&) override;
 virtual FReply OnMouseMove(const FGeometry&,const FPointerEvent&) override;
 virtual FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent&) override;
protected:
 virtual int32 Control(const FGeometry&,FSlateWindowElementList&,int32,float,float) const override;
 void Drag(const FGeometry& G,const FPointerEvent& E);
 int32 Low=0,High=100,Step=5;TFunction<int32()> Get;TFunction<void(int32)> Set;TFunction<FString(int32)> Show;
};
class SLitToggle : public SLitRow {
public:
 SLATE_BEGIN_ARGS(SLitToggle):_On(true){} SLATE_ARGUMENT(FString,Name) SLATE_ARGUMENT(FString,Note) SLATE_ARGUMENT(TFunction<bool()>,Get) SLATE_ARGUMENT(TFunction<void(bool)>,Set) SLATE_ATTRIBUTE(bool,On) SLATE_END_ARGS()
 void Construct(const FArguments& A);
 virtual void Press() override {if(Usable()){Set(!Get());}}
 virtual bool Adjust(int32) override {Press();return true;}
 virtual void Tick(const FGeometry& G,const double T,const float D) override {SLitHot::Tick(G,T,D);Slide=FMath::FInterpTo(Slide,Get()?1.f:0.f,D,Lit::Calm()?60:16);}
protected:
 virtual int32 Control(const FGeometry&,FSlateWindowElementList&,int32,float,float) const override;
 TFunction<bool()> Get;TFunction<void(bool)> Set;float Slide=0;
};
class SLitPick : public SLitRow {
public:
 SLATE_BEGIN_ARGS(SLitPick):_On(true){} SLATE_ARGUMENT(FString,Name) SLATE_ARGUMENT(FString,Note) SLATE_ARGUMENT(TArray<FString>,Options) SLATE_ARGUMENT(TFunction<int32()>,Get) SLATE_ARGUMENT(TFunction<void(int32)>,Set) SLATE_ATTRIBUTE(bool,On) SLATE_END_ARGS()
 void Construct(const FArguments& A);
 virtual void Press() override;
 virtual bool Adjust(int32 Way) override;
protected:
 virtual int32 Control(const FGeometry&,FSlateWindowElementList&,int32,float,float) const override;
 TArray<FString> Options;TFunction<int32()> Get;TFunction<void(int32)> Set;
};
class SLitBind : public SLitRow {
public:
 SLATE_BEGIN_ARGS(SLitBind):_Act(Lit::Forward){} SLATE_ARGUMENT(Lit::EAct,Act) SLATE_END_ARGS()
 void Construct(const FArguments& A);
 virtual void Press() override;
protected:
 virtual int32 Control(const FGeometry&,FSlateWindowElementList&,int32,float,float) const override;
 Lit::EAct Act=Lit::Forward;
};
// A picture that fills its box, cropped rather than stretched.
class SLitPicture : public SLeafWidget {
public:
 SLATE_BEGIN_ARGS(SLitPicture):_Tint(FLinearColor::White),_Zoom(1.f),_Cover(true){} SLATE_ATTRIBUTE(const FSlateBrush*,Image) SLATE_ATTRIBUTE(FLinearColor,Tint) SLATE_ATTRIBUTE(float,Zoom) SLATE_ARGUMENT(bool,Cover) SLATE_END_ARGS()
 void Construct(const FArguments& A){Image=A._Image;Tint=A._Tint;Zoom=A._Zoom;Cover=A._Cover;SetCanTick(false);SetVisibility(EVisibility::HitTestInvisible);}
 virtual int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool) const override;
 virtual FVector2D ComputeDesiredSize(float) const override {return FVector2D(16,9);}
private:
 TAttribute<const FSlateBrush*> Image;TAttribute<FLinearColor> Tint;TAttribute<float> Zoom;bool Cover=true;
};
// Paints with a function; for bars, rules and other small drawings.
class SLitDraw : public SLeafWidget {
public:
 using FPaint=TFunction<void(const FGeometry&,FSlateWindowElementList&,int32,float)>;
 SLATE_BEGIN_ARGS(SLitDraw):_Size(FVector2D(8,8)){} SLATE_ARGUMENT(FPaint,Paint) SLATE_ARGUMENT(FVector2D,Size) SLATE_END_ARGS()
 void Construct(const FArguments& A){Paint_=A._Paint;Size=A._Size;SetCanTick(false);SetVisibility(EVisibility::HitTestInvisible);}
 virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& O,int32 L,const FWidgetStyle& W,bool) const override {if(Paint_)Paint_(G,O,L,W.GetColorAndOpacityTint().A);return L+4;}
 virtual FVector2D ComputeDesiredSize(float) const override {return Size;}
private:
 FPaint Paint_;FVector2D Size;
};
// Slides and fades its content in once.
class SLitReveal : public SCompoundWidget {
public:
 SLATE_BEGIN_ARGS(SLitReveal):_Delay(0),_From(FVector2D(-28,0)){} SLATE_ARGUMENT(float,Delay) SLATE_ARGUMENT(FVector2D,From) SLATE_DEFAULT_SLOT(FArguments,Content) SLATE_END_ARGS()
 void Construct(const FArguments& A);
private:
 EActiveTimerReturnType Step(double,float);float Age=0,Delay=0;FVector2D From;
};
namespace Lit {
void Box(FSlateWindowElementList& O,int32 L,const FGeometry& G,const FSlateBrush* B,FVector2D At,FVector2D Size,FLinearColor C);
void Write(FSlateWindowElementList& O,int32 L,const FGeometry& G,const FString& S,const FSlateFontInfo& F,FVector2D At,FLinearColor C);
TSharedRef<SWidget> Text(FText_ S,EFace Face,float Size,TAttribute<FSlateColor> C=FSlateColor(Cream()),int32 Spacing=0,float Wrap=0,ETextJustify::Type Just=ETextJustify::Left);
TSharedRef<SWidget> Image(const FSlateBrush* B,FVector2D Size,TAttribute<FSlateColor> C=FSlateColor(FLinearColor::White));
// A button with a label, and an optional small line above it.
TSharedRef<SLitHot> Button(int32 Id,FText_ Label,ELook Look,float Size,FMargin Pad,TFunction<void()> Press=nullptr,TAttribute<bool> On=true,FText_ Over=FText_(),TAttribute<bool> Marked=false,const TCHAR* Icon_=nullptr,EHorizontalAlignment Align=HAlign_Left);
// A key drawn as a key cap, with what it does.
TSharedRef<SWidget> Prompt(const FString& Key,const FString& Does,float Size=20);
TSharedRef<SWidget> Rule(float W,float H,TAttribute<FLinearColor> C);
TSharedRef<SWidget> Reveal(TSharedRef<SWidget> W,float Delay,FVector2D From=FVector2D(-28,0));
// Someone's name and what they are doing, or an open place.
struct FPerson {FString Name,State;bool Taken=false,Ready=false,You=false,Host=false;};
TSharedRef<SWidget> PlayerCard(TFunction<FPerson()> Who);
// A dialog over a darkened screen.
TSharedRef<SWidget> Popup(FText_ Title,FText_ Line,TSharedRef<SWidget> Body,float Width=640);
}
