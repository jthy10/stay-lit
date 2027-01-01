#include "LitParts.h"
#include "LitUI.h"
#include "Rendering/DrawElements.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
using namespace Lit;
namespace Lit {
void Box(FSlateWindowElementList& O,int32 L,const FGeometry& G,const FSlateBrush* B,FVector2D At,FVector2D Size,FLinearColor C){
 if(!B||C.A<=.002f||Size.X<=0||Size.Y<=0)return;
 FSlateDrawElement::MakeBox(O,L,G.ToPaintGeometry(FVector2f(Size),FSlateLayoutTransform(FVector2f(At))),B,ESlateDrawEffect::None,C*B->GetTint(FWidgetStyle()));
}
void Write(FSlateWindowElementList& O,int32 L,const FGeometry& G,const FString& S,const FSlateFontInfo& F,FVector2D At,FLinearColor C){
 FSlateDrawElement::MakeText(O,L,G.ToPaintGeometry(FVector2f(G.GetLocalSize()),FSlateLayoutTransform(FVector2f(At))),S,F,ESlateDrawEffect::None,C);
}
TSharedRef<SWidget> Text(FText_ S,EFace Face,float Size,TAttribute<FSlateColor> C,int32 Spacing,float Wrap,ETextJustify::Type Just){
 // A soft shadow keeps words readable over any scene.
 return SNew(STextBlock).Text(S).Font(Font(Face,Size,Spacing)).ColorAndOpacity(C).ShadowOffset(FVector2D(0,Size>40?3:1.5)).ShadowColorAndOpacity(FLinearColor(0,0,0,.65f)).WrapTextAt(Wrap).Justification(Just).Visibility(EVisibility::HitTestInvisible);
}
TSharedRef<SWidget> Image(const FSlateBrush* B,FVector2D Size,TAttribute<FSlateColor> C){return SNew(SBox).WidthOverride(Size.X).HeightOverride(Size.Y)[SNew(SImage).Image(B).ColorAndOpacity(C).Visibility(EVisibility::HitTestInvisible)];}
TSharedRef<SWidget> Rule(float W,float H,TAttribute<FLinearColor> C){return SNew(SLitDraw).Size(FVector2D(W,H)).Paint([C](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){Lit::Box(O,L,G,Brush().White,FVector2D::ZeroVector,FVector2D(G.GetLocalSize()),Fade(C.Get(),A));});}
TSharedRef<SWidget> Reveal(TSharedRef<SWidget> W,float Delay,FVector2D From){return SNew(SLitReveal).Delay(Delay).From(From)[W];}
TSharedRef<SLitHot> Button(int32 Id,FText_ Label,ELook Look,float Size,FMargin Pad,TFunction<void()> Press,TAttribute<bool> On,FText_ Over,TAttribute<bool> Marked,const TCHAR* Icon_,EHorizontalAlignment Align){
 auto Hot=SNew(SLitHot).Id(Id).Look(Look).Pad(Pad).Press(MoveTemp(Press)).On(On).Marked(Marked);const TWeakPtr<SLitHot> Weak=Hot;
 const TAttribute<FSlateColor> C=TAttribute<FSlateColor>::CreateLambda([Weak]{auto H=Weak.Pin();return FSlateColor(H?H->TextColor():Cream());});
 auto Row=SNew(SHorizontalBox);
 if(Icon_)Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,Size*.4f,0)[Image(Icon(Icon_),FVector2D(Size*.9f,Size*.9f),C)];
 auto Words=SNew(SVerticalBox);
 if(Over.IsSet())Words->AddSlot().AutoHeight()[SNew(STextBlock).Text(Over).Font(Font(EFace::Bold,FMath::Clamp(Size*.36f,15.f,20.f),60)).ColorAndOpacity(TAttribute<FSlateColor>::CreateLambda([C]{return FSlateColor(Fade(C.Get().GetSpecifiedColor(),.72f));}))];
 Words->AddSlot().AutoHeight()[SNew(STextBlock).Text(Label).Font(Font(Look==ELook::Quiet?EFace::Bold:EFace::Head,Size,Look==ELook::Quiet?20:30)).ColorAndOpacity(C)];
 Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[Words];
 Hot->SetContentHere(SNew(SBox).HAlign(Align).VAlign(VAlign_Center).Visibility(EVisibility::HitTestInvisible)[Row]);return Hot;
}
TSharedRef<SWidget> Prompt(const FString& Key,const FString& Does,float Size){
 const FSlateFontInfo F=Font(EFace::Bold,Size*.9f);const FVector2D M=Measure(Key,F);const FVector2D Cap(FMath::Max(Size*1.8,M.X+Size*.9),Size*1.7);
 auto Row=SNew(SHorizontalBox)+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SLitDraw).Size(Cap).Paint([=](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
  Lit::Box(O,L,G,Brush().Plate,FVector2D(0,2),Cap,Fade(Ink(),.9f*A));Lit::Box(O,L+1,G,Brush().Plate,FVector2D::ZeroVector,Cap-FVector2D(0,2),Fade(Cream(),.9f*A));Write(O,L+2,G,Key,F,FVector2D((Cap.X-M.X)*.5,(Cap.Y-2-M.Y)*.5),Fade(Ink(),A));})];
 if(!Does.IsEmpty())Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Size*.6f,0,0,0)[Text(T(Does),EFace::Body,Size,FSlateColor(Soft()))];
 return Row;
}
TSharedRef<SWidget> PlayerCard(TFunction<FPerson()> Who){
 return SNew(SLitDraw).Size(FVector2D(206,64)).Paint([Who](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
  const FPerson P=Who();const FVector2D S(G.GetLocalSize());const FLinearColor C=!P.Taken?Dim():P.Ready?Teal():Cream();
  Lit::Box(O,L,G,Brush().Plate,FVector2D::ZeroVector,S,Fade(Ink(),(P.Taken?.78f:.42f)*A));
  Lit::Box(O,L+1,G,Brush().White,FVector2D(8,S.Y-5),FVector2D(S.X-16,3),Fade(C,(P.Taken?1.f:.35f)*A));
  FSlateFontInfo F=Font(EFace::Head,27,20);FString Name=P.Taken?P.Name.ToUpper():FString(TEXT("OPEN"));FVector2D M=Measure(Name,F);
  if(M.X>S.X-24){F.Size*=(S.X-24)/M.X;M=Measure(Name,F);} // long names shrink instead of spilling out
  Write(O,L+2,G,Name,F,FVector2D((S.X-M.X)*.5,15-M.Y*.5+4),Fade(P.Taken?P.You?Mix(Cream(),Ember(),.55f):Cream():Dim(),A));
  const FSlateFontInfo B=Font(EFace::Bold,15,50);M=Measure(P.State,B);const float Tick=P.Ready?20:0;
  if(P.Ready)Lit::Box(O,L+2,G,Icon(TEXT("check")),FVector2D((S.X-M.X-Tick)*.5,36),FVector2D(14,14),Fade(Teal(),A));
  Write(O,L+2,G,P.State,B,FVector2D((S.X-M.X-Tick)*.5+Tick,43-M.Y*.5),Fade(C,A));});
}
TSharedRef<SWidget> Popup(FText_ Title,FText_ Line,TSharedRef<SWidget> Body,float Width){
 return SNew(SOverlay)
 +SOverlay::Slot()[SNew(SBorder).BorderImage(Brush().White).BorderBackgroundColor(Fade(Ink(),.78f)).OnMouseButtonDown_Lambda([](const FGeometry&,const FPointerEvent&){return FReply::Handled();})]
 +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[Reveal(SNew(SBox).WidthOverride(Width)[SNew(SOverlay)
  +SOverlay::Slot().Padding(-34)[SNew(SImage).Image(Brush().Glow).ColorAndOpacity(Fade(Ember(),.16f)).Visibility(EVisibility::HitTestInvisible)]
  +SOverlay::Slot()[SNew(SImage).Image(Brush().Plate).ColorAndOpacity(FLinearColor(.0055f,.0048f,.0042f,.975f)).Visibility(EVisibility::HitTestInvisible)]
  +SOverlay::Slot().VAlign(VAlign_Top).Padding(14,0)[Rule(10,4,Ember())]
  +SOverlay::Slot().Padding(44,38,44,38)[SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight()[Text(Title,EFace::Head,46,FSlateColor(Cream()),20)]
   +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,24)[Text(Line,EFace::Body,21,FSlateColor(Soft()),0,Width-88)]
   +SVerticalBox::Slot().AutoHeight()[Body]]],0,FVector2D(0,22))];
}
}
// ---- SLitHot
void SLitHot::Construct(const FArguments& A){
 Look=A._Look;Id=A._Id;Do=A._Press;On=A._On;Marked=A._Marked;Note=A._Note;
 ChildSlot.Padding(A._Pad)[A._Content.Widget];
}
bool SLitHot::Bright() const{auto UI=ULitUI::Get();return UI&&UI->Bright(this);}
void SLitHot::Press(){
 if(!Usable())return;Flash=1;if(auto UI=ULitUI::Get()){UI->Sound(TEXT("MenuSelect"),1.8f);if(Id)UI->Click(Id);}
 if(Do){auto Run=Do;Run();} // the page may rebuild and destroy this button
}
FLinearColor SLitHot::TextColor() const{
 if(!On.Get())return Fade(Dim(),.7f);
 switch(Look){
 case ELook::Primary:case ELook::Ready:return Ink();
 case ELook::Tab:case ELook::Quiet:return Marked.Get()?Cream():Mix(Soft(),Look==ELook::Tab?Cream():Ember(),Heat);
 case ELook::Danger:return Mix(Cream(),Red(),Heat);
 default:return Mix(Cream(),FLinearColor::White,Heat);
 }
}
void SLitHot::Tick(const FGeometry& G,const double Time,const float D){
 const bool Hot_=On.Get()&&Bright();Heat=FMath::FInterpTo(Heat,Hot_?1.f:0.f,D,Calm()?60:Hot_?17:9);Flash=FMath::Max(0.f,Flash-D*3.4f);
 Glow=Heat*(Calm()?1.f:.86f+.14f*FMath::Sin(float(FMath::Fmod(Time,600.))*3.1f))*Flicker(Id*.7f);
}
void SLitHot::OnMouseEnter(const FGeometry&,const FPointerEvent&){if(auto UI=ULitUI::Get())UI->Hover(SharedThis(this),true);}
void SLitHot::OnMouseLeave(const FPointerEvent&){if(auto UI=ULitUI::Get())UI->Hover(SharedThis(this),false);}
FReply SLitHot::OnMouseButtonDown(const FGeometry&,const FPointerEvent& E){if(E.GetEffectingButton()==EKeys::LeftMouseButton)Press();return FReply::Handled();}
FCursorReply SLitHot::OnCursorQuery(const FGeometry&,const FPointerEvent&) const{return FCursorReply::Cursor(On.Get()?EMouseCursor::Hand:EMouseCursor::Default);}
int32 SLitHot::OnPaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Clip,FSlateWindowElementList& O,int32 L,const FWidgetStyle& W,bool Enabled) const{
 const FVector2D S(G.GetLocalSize());const float A=W.GetColorAndOpacityTint().A,Live=On.Get()?1.f:.45f;const auto& B=Brush();const bool Set=Marked.Get();
 const auto Halo=[&](FLinearColor C,float K,float R){Box(O,L,G,B.Glow,FVector2D(-R,-R),S+FVector2D(2*R,2*R),Fade(C,K*A));};
 switch(Look){
 case ELook::Primary:case ELook::Ready:{
  const FLinearColor C=Look==ELook::Ready?Teal():Ember();
  if(On.Get())Halo(C,.20f+.42f*Glow,34);
  Box(O,L+1,G,B.Plate,FVector2D::ZeroVector,S,On.Get()?Fade(Mix(C*.92f,Mix(C,FLinearColor::White,.35f),Heat*.6f+Flash*.6f).CopyWithNewOpacity(1),A):Fade(Ink(),.7f*A));
  if(On.Get())Box(O,L+2,G,B.FadeUp,FVector2D(3,S.Y*.45),FVector2D(S.X-6,S.Y*.55-3),Fade(Mix(C,Ink(),.75f),.42f*A));
  Box(O,L+3,G,B.Grime,FVector2D(3,3),S-FVector2D(6,6),Fade(Ink(),.32f*A));break;}
 case ELook::Tab:
  // the line is the open tab, the frame is where the mouse or the arrow keys are; a second, shorter line looked like two open tabs
  if(Set||Heat>.01f)Halo(Ember(),(Set?.10f:0)+.14f*Heat,14);
  if(Heat>.01f){Box(O,L+1,G,B.Plate,FVector2D::ZeroVector,S,Fade(Ink(),.45f*Heat*A));Box(O,L+2,G,B.Frame,FVector2D::ZeroVector,S,Fade(Ember(),.9f*Heat*A));}
  if(Set)Box(O,L+3,G,B.White,FVector2D(0,S.Y-4),FVector2D(S.X,4),Fade(Ember(),A));break;
 case ELook::Quiet:
  if(Heat>.01f)Box(O,L+1,G,B.White,FVector2D(0,S.Y-2),FVector2D(S.X*Heat,2),Fade(Ember(),A));break;
 case ELook::Card:break;
 case ELook::Row:
  if(Heat>.01f){Box(O,L+1,G,B.FadeLeft,FVector2D::ZeroVector,S,Fade(Ember(),.26f*Glow*A));Box(O,L+2,G,B.White,FVector2D::ZeroVector,FVector2D(4,S.Y),Fade(Ember(),Heat*A));}
  Box(O,L+1,G,B.White,FVector2D(0,S.Y-1),FVector2D(S.X,1),Fade(Cream(),.10f*A));break;
 default:{
  const FLinearColor C=Look==ELook::Danger?Red():Ember();
  Halo(C,.38f*Glow,26);Box(O,L+1,G,B.Plate,FVector2D::ZeroVector,S,Fade(Mix(Ink(),C*.32f,Heat*.8f+Flash*.5f).CopyWithNewOpacity(1),(.60f+.25f*Heat)*Live*A));
  Box(O,L+2,G,B.Frame,FVector2D::ZeroVector,S,Fade(Mix(Cream(),C,FMath::Max(Heat,Set?1.f:0.f)),(.13f+.75f*FMath::Max(Heat,Set?.8f:0.f))*Live*A));
  Box(O,L+3,G,B.White,FVector2D(0,3),FVector2D(4*FMath::Max(Heat,Set?1.f:0.f),S.Y-6),Fade(C,A));}
 }
 return SCompoundWidget::OnPaint(Args,G,Clip,O,L+4,W,Enabled);
}
// ---- rows
void SLitRow::Begin(const FString& InName,const FString& InNote,TAttribute<bool> InOn){Name=InName;Note=InNote;On=InOn;Marked=false;Look=ELook::Row;}
int32 SLitRow::OnPaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Clip,FSlateWindowElementList& O,int32 L,const FWidgetStyle& W,bool E) const{
 L=SLitHot::OnPaint(Args,G,Clip,O,L,W,E);const float A=W.GetColorAndOpacityTint().A*(On.Get()?1.f:.4f);const auto F=Font(EFace::Bold,23);
 Write(O,L+1,G,Name,F,FVector2D(20,(G.GetLocalSize().Y-Measure(Name,F).Y)*.5),Fade(Mix(Soft(),FLinearColor::White,Heat),A));return Control(G,O,L+2,Left(G),A);
}
void SLitSlider::Construct(const FArguments& A){Begin(A._Name,A._Note,A._On);Low=A._Low;High=A._High;Step=A._Step;Get=A._Get;Set=A._Set;Show=A._Show;}
bool SLitSlider::Adjust(int32 Way){if(!Usable())return true;const int32 V=FMath::Clamp(Get()+Way*Step,Low,High);if(V!=Get())Set(V);return true;}
void SLitSlider::Drag(const FGeometry& G,const FPointerEvent& E){
 const float X=float(G.AbsoluteToLocal(E.GetScreenSpacePosition()).X)-Left(G),K=FMath::Clamp(X/(Wide-100),0.f,1.f);const int32 V=FMath::Clamp(Low+FMath::RoundToInt(K*(High-Low)/Step)*Step,Low,High);if(V!=Get())Set(V);
}
FReply SLitSlider::OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E){
 if(!Usable()||E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Handled();
 if(G.AbsoluteToLocal(E.GetScreenSpacePosition()).X<Left(G)-14)return FReply::Handled(); // the name is not part of the bar
 Drag(G,E);return FReply::Handled().CaptureMouse(SharedThis(this));
}
FReply SLitSlider::OnMouseMove(const FGeometry& G,const FPointerEvent& E){if(!HasMouseCapture())return FReply::Unhandled();Drag(G,E);return FReply::Handled();}
FReply SLitSlider::OnMouseButtonUp(const FGeometry&,const FPointerEvent&){return HasMouseCapture()?FReply::Handled().ReleaseMouseCapture():FReply::Handled();}
int32 SLitSlider::Control(const FGeometry& G,FSlateWindowElementList& O,int32 L,float X,float A) const{
 const float Y=G.GetLocalSize().Y*.5f,K=float(Get()-Low)/FMath::Max(1,High-Low),W=Wide-100;const auto& B=Brush();
 Box(O,L,G,B.White,FVector2D(X,Y-2),FVector2D(W,4),Fade(Cream(),.22f*A));Box(O,L+1,G,B.White,FVector2D(X,Y-2),FVector2D(W*K,4),Fade(Mix(Cream(),Ember(),Heat),A));
 Box(O,L+1,G,B.Round,FVector2D(X+W*K-26,Y-26),FVector2D(52,52),Fade(Ember(),.6f*Glow*A));Box(O,L+2,G,B.Plate,FVector2D(X+W*K-6,Y-13),FVector2D(12,26),Fade(Mix(Cream(),Ember(),Heat),A));
 const FString V=Show?Show(Get()):FString::FromInt(Get());const auto F=Font(EFace::Bold,22);const auto M=Measure(V,F);Write(O,L+2,G,V,F,FVector2D(X+Wide-M.X,Y-M.Y*.5),Fade(Cream(),A));return L+3;
}
void SLitToggle::Construct(const FArguments& A){Begin(A._Name,A._Note,A._On);Get=A._Get;Set=A._Set;Slide=Get()?1:0;}
int32 SLitToggle::Control(const FGeometry& G,FSlateWindowElementList& O,int32 L,float X,float A) const{
 const float Y=G.GetLocalSize().Y*.5f,E=X+Wide;const auto& B=Brush();const FLinearColor C=Mix(Dim(),Mix(Cream(),Ember(),Heat),Slide);
 Box(O,L,G,B.Plate,FVector2D(E-68,Y-15),FVector2D(68,30),Fade(Mix(Ink(),C*.5f,Slide),.9f*A));Box(O,L+1,G,B.Frame,FVector2D(E-68,Y-15),FVector2D(68,30),Fade(C,.8f*A));
 Box(O,L+2,G,B.Plate,FVector2D(E-63+32*Slide,Y-10),FVector2D(26,20),Fade(C,A));
 const FString V=Get()?TEXT("ON"):TEXT("OFF");const auto F=Font(EFace::Bold,20,40);const auto M=Measure(V,F);Write(O,L+2,G,V,F,FVector2D(E-86-M.X,Y-M.Y*.5),Fade(Get()?Cream():Dim(),A));return L+3;
}
void SLitPick::Construct(const FArguments& A){Begin(A._Name,A._Note,A._On);Options=A._Options;Get=A._Get;Set=A._Set;}
bool SLitPick::Adjust(int32 Way){if(Usable()&&Options.Num())Set((FMath::Max(0,Get())+Way+Options.Num())%Options.Num());return true;}
void SLitPick::Press(){
 if(!Usable())return;auto UI=ULitUI::Get();if(!UI)return;UI->Sound(TEXT("MenuSelect"),1.4f);
 const auto& G=GetTickSpaceGeometry();const FVector2D S(G.GetLocalSize());UI->OpenList(SharedThis(this),FVector2D(G.LocalToAbsolute(FVector2D(S.X-Wide-20,S.Y))),Wide,Options,Get(),Set);
}
int32 SLitPick::Control(const FGeometry& G,FSlateWindowElementList& O,int32 L,float X,float A) const{
 const float Y=G.GetLocalSize().Y*.5f;const auto& B=Brush();Box(O,L,G,B.Plate,FVector2D(X,Y-20),FVector2D(Wide,40),Fade(Ink(),.72f*A));Box(O,L+1,G,B.Frame,FVector2D(X,Y-20),FVector2D(Wide,40),Fade(Mix(Cream(),Ember(),Heat),(.2f+.6f*Heat)*A));
 const int32 i=Get();const FString V=Options.IsValidIndex(i)?Options[i]:FString(TEXT("Custom"));const auto F=Font(EFace::Bold,21);Write(O,L+2,G,V,F,FVector2D(X+16,Y-Measure(V,F).Y*.5),Fade(Cream(),A));
 Box(O,L+2,G,Icon(TEXT("down")),FVector2D(X+Wide-32,Y-8),FVector2D(16,16),Fade(Mix(Soft(),Ember(),Heat),A));return L+3;
}
void SLitBind::Construct(const FArguments& A){Act=A._Act;Begin(ActName(Act),TEXT("Click, then press the new key or mouse button. If another action uses it, the two swap."),true);}
void SLitBind::Press(){if(auto UI=ULitUI::Get()){UI->Sound(TEXT("MenuSelect"),1.4f);UI->Listen(Act);}}
int32 SLitBind::Control(const FGeometry& G,FSlateWindowElementList& O,int32 L,float X,float A) const{
 auto UI=ULitUI::Get();const bool Wait=UI&&UI->Listening==Act;const FString V=Wait?TEXT("PRESS A KEY"):KeyName(Act);const auto F=Font(EFace::Bold,20,20);const auto M=Measure(V,F);const float Y=G.GetLocalSize().Y*.5f,W=FMath::Max(52.f,float(M.X)+30),E=X+Wide;
 Box(O,L,G,Brush().Plate,FVector2D(E-W,Y-18),FVector2D(W,38),Fade(Ink(),.9f*A));Box(O,L+1,G,Brush().Plate,FVector2D(E-W,Y-20),FVector2D(W,37),Fade(Wait?Ember():Mix(Soft(),Cream(),Heat),A));Write(O,L+2,G,V,F,FVector2D(E-W+(W-M.X)*.5,Y-1-M.Y*.5),Fade(Ink(),A));return L+3;
}
// ---- pictures and motion
int32 SLitPicture::OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& O,int32 L,const FWidgetStyle& W,bool) const{
 const FSlateBrush* B=Image.Get();if(!B)return L;const FVector2D S(G.GetLocalSize()),P=PictureSize(B);if(S.X<1||S.Y<1||P.X<1)return L;
 const double K=(Cover?FMath::Max(S.X/P.X,S.Y/P.Y):FMath::Min(S.X/P.X,S.Y/P.Y))*Zoom.Get();const FVector2D Size=P*K;
 if(Cover)O.PushClip(FSlateClippingZone(G));Box(O,L,G,B,(S-Size)*.5,Size,Fade(Tint.Get(),W.GetColorAndOpacityTint().A));if(Cover)O.PopClip();return L+1;
}
void SLitReveal::Construct(const FArguments& A){
 Delay=A._Delay;From=A._From;ChildSlot[A._Content.Widget];SetVisibility(EVisibility::SelfHitTestInvisible);if(Calm())return;
 SetColorAndOpacity(FLinearColor(1,1,1,0));RegisterActiveTimer(0,FWidgetActiveTimerDelegate::CreateSP(this,&SLitReveal::Step));
}
EActiveTimerReturnType SLitReveal::Step(double,float D){
 Age+=FMath::Min(D,.12f);const float K=FMath::Clamp((Age-Delay)/.32f,0.f,1.f),E=1-FMath::Pow(1-K,3.f);
 SetColorAndOpacity(FLinearColor(1,1,1,E));SetRenderTransform(FSlateRenderTransform(FVector2f(From*(1-E))));return K<1?EActiveTimerReturnType::Continue:EActiveTimerReturnType::Stop;
}
