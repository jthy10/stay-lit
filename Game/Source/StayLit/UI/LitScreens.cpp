// Every menu screen, built from the parts in LitParts.h. Layouts are for a 1920x1080 page.
#include "LitUI.h"
#include "LitBridge.h"
#include "LitFeats.h"
#include "LitCareer.h"
#include "LitStats.h"
#include "LitParts.h"
#include "MenuStage.h"
#include "../Ward.h"
#include "../Campaign.h"
#include "../Cinema.h"
#include "../LobbyLink.h"
#include "../Account.h"
namespace Lit {bool TestCopy();} // a copy handed to friends to try: no updater, no public lobbies (LobbyLink.cpp)
#include "../GunFX.h"
#include "Brushes/SlateImageBrush.h"
#include "Brushes/SlateNoResource.h"
#include "Components/AudioComponent.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Layout/SScaleBox.h"
#include "EngineUtils.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerState.h"
#include "HAL/PlatformApplicationMisc.h"
#include "ImageUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UObject/StrongObjectPtr.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
using namespace Lit;
#define VB SNew(SVerticalBox)
#define HB SNew(SHorizontalBox)
#define VS SVerticalBox::Slot().AutoHeight()
#define HS SHorizontalBox::Slot().AutoWidth()
#define OS SOverlay::Slot()
namespace Lit {
static ULitUI* UI(){return ULitUI::Get();}
static ARunner* Me(){auto U=UI();return U?U->Me.Get():nullptr;}
static AField* Field(){auto U=UI();return U?U->Field.Get():nullptr;}
static ULobbyLink* Link(){auto P=Me();return P?ULobbyLink::Get(P):nullptr;}
static FText_ Live(TFunction<FString()> F){return FText_::CreateLambda([F]{return Me()&&Field()?T(F()):FText::GetEmpty();});}
static TAttribute<bool> When(TFunction<bool()> F){return TAttribute<bool>::CreateLambda([F]{return Me()&&Field()&&F();});}
static TAttribute<FSlateColor> Hue(TFunction<FLinearColor()> F){return TAttribute<FSlateColor>::CreateLambda([F]{return FSlateColor(F());});}
static TAttribute<EVisibility> Seen(TFunction<bool()> F,EVisibility Shown=EVisibility::SelfHitTestInvisible){return TAttribute<EVisibility>::CreateLambda([F,Shown]{return Me()&&Field()&&F()?Shown:EVisibility::Collapsed;});}
static double Now(){return FPlatformTime::Seconds();}
static float Since(){auto U=UI();return U?float(Now()-U->Entered):0;}
static bool Playing(){auto S=Field();return S&&S->District>=0;}
static FString Number(int32 N){return FText::AsNumber(N).ToString();}
// The engine has no code for a month by name.
static FString ShortDate(const FDateTime& D){static const TCHAR* M[]={TEXT("Jan"),TEXT("Feb"),TEXT("Mar"),TEXT("Apr"),TEXT("May"),TEXT("Jun"),TEXT("Jul"),TEXT("Aug"),TEXT("Sep"),TEXT("Oct"),TEXT("Nov"),TEXT("Dec")};return FString::Printf(TEXT("%d %s %d"),D.GetDay(),M[FMath::Clamp(D.GetMonth()-1,0,11)],D.GetYear());}
static TSharedRef<SWidget> Head(const FString& S,float Size){return Text(T(S),EFace::Head,Size,FSlateColor(Cream()),20);}
static TSharedRef<SWidget> Label(const FString& S){return Text(T(S),EFace::Bold,17,FSlateColor(Dim()),90);}
static TSharedRef<SWidget> Words(FText_ S,float Size=21,float Wrap=0,FLinearColor C=Soft()){return Text(S,EFace::Body,Size,FSlateColor(C),0,Wrap);}

// ---- what sits behind and in front of a page
class SLitAir : public SLeafWidget {
public:
 SLATE_BEGIN_ARGS(SLitAir):_Front(false){} SLATE_ARGUMENT(bool,Front) SLATE_END_ARGS()
 void Construct(const FArguments& A){Front=A._Front;SetVisibility(EVisibility::HitTestInvisible);}
 virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D(1920,1080);}
 virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& O,int32 L,const FWidgetStyle&,bool) const override{
  const auto U=UI();if(!U)return L;const FVector2D S(G.GetLocalSize());const auto& B=Brush();const float Clock=float(FMath::Fmod(Now(),3600.));using E=ULitUI;const auto Scr=U->Screen;const bool Title=!Playing();
  const auto All=[&](const FSlateBrush* X,FLinearColor C,int32 Up=0){Box(O,L+Up,G,X,FVector2D::ZeroVector,S,C);};
  if(Front){
   if(Calm()||!Title&&Scr!=E::Results||Scr==E::Loading)return L;
   for(int32 i=0;i<34;i++){
    const float R=FMath::Frac(i*.6180339f),Q=FMath::Frac(i*.7548776f),Life=7+9*Q,P=FMath::Frac(Clock/Life+R),X=R*1.1f-.05f+.05f*FMath::Sin(Clock*(.5f+Q)+i)+.09f*P;
    const float Size=2.f+3.4f*Q,A=FMath::Sin(P*PI)*(.35f+.65f*FMath::Abs(FMath::Sin(Clock*(3+4*Q)+i)));const FVector2D At(X*S.X,(1.04-1.1*P*(.35+.65*Q))*S.Y);
    Box(O,L,G,B.Round,At-FVector2D(Size*3,Size*3),FVector2D(Size*6,Size*6),Fade(Ember(),.34f*A));Box(O,L+1,G,B.Round,At,FVector2D(Size,Size)*1.5,Fade(Mix(Ember(),FLinearColor::White,.5f),A));
   }
   return L+2;
  }
  const float Cover=Title&&Scr!=E::Loading?U->Curtain:0;
  if(Cover>0)All(B.White,Fade(FLinearColor(.004f,.004f,.004f),Cover));
  L++;
  // Shade only where words sit, and let the scene show everywhere else.
  float Whole=0,LeftSide=0,Bottom=0,Top=Title?.75f:0,Bite=.55f,Smoke=.10f;
  switch(Scr){
  case E::Main:LeftSide=.55f;Bottom=.62f;break;case E::Pause:LeftSide=1;Whole=.35f;Smoke=0;break; // only over a scene, otherwise it is on the tablet
  case E::Signup:LeftSide=1;Top=.5f;Bottom=.5f;Whole=.25f;break;case E::Tale:LeftSide=.92f;Top=.8f;Bottom=.85f;break;case E::Credit:Smoke=Top=Bite=0;break;case E::Survivor:LeftSide=.85f;Top=.75f;Bottom=.3f;break;case E::Loadout:LeftSide=.55f;Bottom=.4f;Whole=.10f;break;
  case E::MapSelect:case E::Online:Whole=.38f;Bottom=.8f;break;case E::Settings:case E::Guide:case E::Awards:case E::Career:case E::Statistics:case E::Ranks:Whole=Scr==E::Awards||Scr==E::Career||Scr==E::Statistics||Scr==E::Ranks?.68f:.52f;LeftSide=.65f;Bottom=.4f;Top=.75f;break;
  case E::Crew:case E::Room:Bottom=.72f;LeftSide=Scr==E::Room?.75f:.30f;break;
  case E::CrateShop:Bottom=1;Whole=LineOf(Me()).On?.36f:.10f;Bite=.2f;break;
  case E::Results:{const float K=FMath::Clamp(Since()/.8f,0.f,1.f);Whole=.66f*K;LeftSide=.5f*K;break;}default:Smoke=0;}
  if(Whole>0)All(B.White,Fade(Ink(),Whole));
  if(LeftSide>0)Box(O,L+1,G,B.FadeLeft,FVector2D::ZeroVector,FVector2D(S.X*.62,S.Y),Fade(Ink(),LeftSide));
  if(Bottom>0){const double H=Scr==E::CrateShop?640:S.Y*.5;Box(O,L+1,G,B.FadeUp,FVector2D(0,S.Y-H),FVector2D(S.X,H),Fade(Ink(),Bottom));}
  if(Top>0)Box(O,L+1,G,B.FadeDown,FVector2D::ZeroVector,FVector2D(S.X,210),Fade(Ink(),Top));
  if(Bite>0)All(B.Vignette,Fade(FLinearColor(0,0,0),Bite),1);
  if(Smoke>0){
   const float Drift=Calm()?0:Clock;const FLinearColor C=Mix(FLinearColor(.36f,.33f,.30f),Ember(),.12f);
   for(int32 i=0;i<2;i++){const double W=i?2300:1700,X=FMath::Fmod(Drift*(i?-9.:15.),W)-W;for(int32 k=0;k<4;k++)Box(O,L+2,G,B.Smoke,FVector2D(X+k*W,S.Y*(i?.12:.42)),FVector2D(W,900),Fade(C,Smoke*(i?.8f:1.3f)));}
  }
  All(B.Grime,Fade(FLinearColor(.5f,.46f,.40f),.035f),3);
  // Warmth from below, unsteady like the fire that makes it.
  if(Title)Box(O,L+2,G,B.FadeUp,FVector2D(0,S.Y-420),FVector2D(S.X,420),Fade(Ember(),.045f*Flicker(2)));
  return L+4;
 }
private:
 bool Front=false;
};
TSharedRef<SWidget> Backdrop(){
 return SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
 +OS[SNew(SBackgroundBlur).BlurStrength_Lambda([]{auto U=UI();const auto S=U?U->Screen:ULitUI::None;return S==ULitUI::Settings||S==ULitUI::Guide||S==ULitUI::Awards||S==ULitUI::Career||S==ULitUI::Statistics||S==ULitUI::Ranks?9.f:S==ULitUI::Results?FMath::Min(6.f,Since()*6):S==ULitUI::MapSelect||S==ULitUI::Online?5.f:0.f;})]
 +OS[SNew(SLitAir)];
}
TSharedRef<SWidget> Sparks(){return SNew(SLitAir).Front(true);}
const FEditableTextBoxStyle& Typing(){
 static FEditableTextBoxStyle S;S=FEditableTextBoxStyle().SetBackgroundImageNormal(*Brush().Plate).SetBackgroundImageHovered(*Brush().Plate).SetBackgroundImageFocused(*Brush().Plate).SetBackgroundImageReadOnly(*Brush().Plate).SetBackgroundColor(FLinearColor(.016f,.014f,.012f)).SetForegroundColor(Cream()).SetFocusedForegroundColor(FLinearColor::White).SetPadding(FMargin(16,12));
 S.TextStyle.SetFont(Font(EFace::Bold,24)).SetColorAndOpacity(Cream()).SetSelectedBackgroundColor(Fade(Ember(),.6f));S.SetFont(Font(EFace::Bold,24));return S;
}

// ---- shared pieces of the title screens
static TSharedRef<SWidget> Logo(float H){
 const auto B=Picture(TEXT("MenuPreviews/Title.png"));const FVector2D P=PictureSize(B);
 return SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
 +OS.Padding(-40,-26)[SNew(SImage).Image(Brush().Glow).ColorAndOpacity(Hue([]{return Fade(Ember(),.17f*Flicker(0));}))]
 +OS[SNew(SBox).WidthOverride(H*P.X/P.Y).HeightOverride(H)[SNew(SLitPicture).Image(B).Cover(false).Tint(TAttribute<FLinearColor>::CreateLambda([]{const float K=.72f+.28f*Flicker(0);return FLinearColor(K,K,K,1);}))]];
}
static TSharedRef<SWidget> NameTag(ELook Look,float Size,FMargin Pad); // AccountScreens.inl
static TSharedRef<SWidget> AccountPart();
static void Turn(int32 Menu){if(auto P=Me())Leave(P,Menu);}
static TSharedRef<SWidget> TopBar(){
 const auto Tab=[](const TCHAR* Name,int32 Menu,TFunction<bool()> Here){return Button(0,T(Name),ELook::Tab,27,FMargin(13,12,13,14),[Menu]{Turn(Menu);},true,FText_(),When(Here));};
 const auto At=[](ULitUI::EScreen S){return [S]{return UI()->Screen==S;};};
 auto Tabs=HB
 +HS[Tab(TEXT("PLAY"),0,[]{return UI()->Screen==ULitUI::Main||UI()->Screen==ULitUI::MapSelect||UI()->Screen==ULitUI::Online;})]
 +HS.Padding(6,0,0,0)[Tab(TEXT("SURVIVOR"),13,At(ULitUI::Survivor))]+HS.Padding(6,0)[Tab(TEXT("LOADOUT"),10,At(ULitUI::Loadout))]+HS[Tab(TEXT("HOW TO PLAY"),8,At(ULitUI::Guide))]+HS.Padding(6,0)[Tab(TEXT("ACHIEVEMENTS"),11,At(ULitUI::Awards))]+HS[Tab(TEXT("CAREER"),12,At(ULitUI::Career))]+HS.Padding(6,0,0,0)[Tab(TEXT("STATS"),14,At(ULitUI::Statistics))]+HS[SNew(SBox).Padding(FMargin(6,0,0,0)).Visibility(Seen([]{return Account().State!=EAccount::Closed;}))[Tab(TEXT("LEADERBOARDS"),BoardsMenu,At(ULitUI::Ranks))]]+HS.Padding(6,0)[Tab(TEXT("SETTINGS"),4,At(ULitUI::Settings))];
 auto Name=NameTag(ELook::Quiet,24,FMargin(14,10));
 return SNew(SBox).VAlign(VAlign_Top).Padding(72,34,60,0)[HB
  +HS.VAlign(VAlign_Center)[Logo(62)]
  +HS.VAlign(VAlign_Center).Padding(48,6,0,0)[Tabs]
  +SHorizontalBox::Slot().FillWidth(1)[SNew(SBox)]
  // a name of twenty letters gets smaller instead of running into SETTINGS
  +HS.VAlign(VAlign_Center)[SNew(SBox).MaxDesiredWidth(216)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)[Name]]]];
}
// Version, update and quit: there when wanted, never in the way.
static TSharedRef<SWidget> Footer(){
 return SNew(SBox).HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0,0,56,34)[VB
  +VS.HAlign(HAlign_Right).Padding(0,0,16,2)[SNew(SBox).Visibility(Seen([]{return !UI()->NewVersion.IsEmpty();}))[HB
   +HS.VAlign(VAlign_Center).Padding(0,0,8,0)[Image(Icon(TEXT("update")),FVector2D(16,16),FSlateColor(Ember()))]
   +HS[Text(Live([]{return FString::Printf(TEXT("VERSION %s IS OUT"),*UI()->NewVersion);}),EFace::Bold,17,FSlateColor(Ember()),40)]]]
  +VS.HAlign(HAlign_Right)[HB
   +HS.VAlign(VAlign_Center).Padding(0,0,10,0)[Text(T((Lit::TestCopy()?TEXT("TEST COPY "):TEXT("v"))+Version()),EFace::Body,17,FSlateColor(Dim()))]
   +HS[SNew(SBox).Visibility(Lit::TestCopy()?EVisibility::Collapsed:EVisibility::SelfHitTestInvisible)[Button(70,T(TEXT("UPDATE GAME")),ELook::Quiet,18,FMargin(14,8))]]
   +HS[Button(0,T(TEXT("QUIT")),ELook::Quiet,18,FMargin(14,8),[]{ConfirmQuit();})]]];
}
// What the game last had to say, such as "Connecting...".
static TSharedRef<SWidget> Notice(float Up=40){
 const auto Line=[]{const auto P=Me();const auto L=Link();return !P->Status.IsEmpty()?P->Status:L&&P->Menu==9?L->Note:FString();};
 return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0,0,0,Up).Visibility(Seen([Line]{return !Line().IsEmpty();},EVisibility::HitTestInvisible))[
  SNew(SBorder).BorderImage(Brush().Plate).BorderBackgroundColor(Fade(Ink(),.85f)).Padding(FMargin(22,11))[Text(Live(Line),EFace::Bold,20,FSlateColor(Cream()))]];
}
static TSharedRef<SWidget> Page(TSharedRef<SWidget> Content,FMargin Pad=FMargin(72,150,72,56)){return SNew(SOverlay)+OS.Padding(Pad)[Content];}
static FString Place(int32 Map){return WholeLine(Map)?FString(TEXT("THE NIGHT LINE")):MapName(Map);}
static FText_ PlaceNow(){return Live([]{return Place(Prefs().Map);});}
static FText_ ModeNow(){return Live([]{return ModeName(Prefs().Map,Me()->Endless);});}
// A picture of the place. The line has its own once there is one, and shows its first stop until then.
static const FSlateBrush* MapShot(int32 Map){const auto Own=Picture(FString::Printf(TEXT("MenuPreviews/Map%d.png"),Map));return Own||!WholeLine(Map)?Own:Picture(TEXT("MenuPreviews/Map4.png"));}
static FText_ HardNow(){return Live([]{return DifficultyName(Field()->Difficulty);});}
static TAttribute<bool> CanMode(){return When([]{return !EndlessOnly(Prefs().Map);});}

constexpr float CardGap=20,CardWide=(1776-CardGap*(Districts-1))/Districts,DoorWide=640; // the row of districts is as wide as the page

// ---- the night line
// The four stops on their track, with the train on its rounds. Here: the stop to light up, or -1.
static void DrawRoute(const FGeometry& G,FSlateWindowElementList& O,int32 L,float A,FVector2D At,double Wide,float K,float Heat,int32 Here=-1){
 const auto& B=Brush();const auto X=[&](double Stop){return At.X+Wide*Stop/3;};const FLinearColor Rail=Fade(Mix(Soft(),Cream(),Heat),A);
 for(double T=At.X-14*K;T<=At.X+Wide+14*K;T+=15*K)Box(O,L,G,B.White,FVector2D(T-1.5*K,At.Y-9*K),FVector2D(3*K,18*K),Fade(Dim(),.42f*A));
 for(int32 s:{-1,1})Box(O,L+1,G,B.White,FVector2D(At.X-20*K,At.Y+s*5*K-1.25*K),FVector2D(Wide+40*K,2.5*K),Fade(Rail,.75f));
 for(int32 i=0;i<4;i++){
  const FVector2D C(X(i),At.Y);const bool On=i==Here;const FLinearColor T=On?Ember():Cream();
  Box(O,L+1,G,B.Round,C-FVector2D(34,34)*K,FVector2D(68,68)*K,Fade(Ember(),(On?.8f:.22f+.25f*Heat)*A));Box(O,L+2,G,B.Dot,C-FVector2D(13,13)*K,FVector2D(26,26)*K,Fade(Ink(),A));Box(O,L+3,G,B.Dot,C-FVector2D(9.5,9.5)*K,FVector2D(19,19)*K,Fade(T,A));Box(O,L+3,G,B.Dot,C-FVector2D(4.5,4.5)*K,FVector2D(9,9)*K,Fade(Ink(),A));
  const auto F=Font(EFace::Head,25*K,20);const FString N=StopName(i);const FVector2D M=Measure(N,F);Write(O,L+3,G,N,F,C+FVector2D(-M.X*.5,20*K),Fade(T,A));
 }
 // Out to the relay and back again, with a wait at each stop.
 const float Clock=Calm()?.0f:float(FMath::Fmod(Now()/6.5,6.)),Part=FMath::SmoothStep(.32f,1.f,FMath::Frac(Clock));const int32 Leg=FMath::FloorToInt32(Clock);const bool Out=Leg<3;const double Head_=X(Out?Leg+Part:6-Leg-Part);
 for(int32 i=0;i<3;i++){const FVector2D C(Head_+(1-i)*25*K,At.Y);Box(O,L+4,G,B.White,C-FVector2D(11.5,7.5)*K,FVector2D(23,15)*K,Fade(Ink(),A));Box(O,L+4,G,B.White,C-FVector2D(10.5,6.5)*K,FVector2D(21,13)*K,Fade(Mix(Cream(),Ember(),.35f),A));for(int32 w=-1;w<=1;w++)Box(O,L+4,G,B.White,C+FVector2D(w*6.2-1.9,-3.5)*K,FVector2D(3.8,4.5)*K,Fade(Ink(),.85f*A));}
 const FVector2D Lamp(Head_+(Out?38:-38)*K,At.Y);Box(O,L+4,G,B.Round,Lamp-FVector2D(26,17)*K,FVector2D(52,34)*K,Fade(Mix(Ember(),FLinearColor::White,.5f),.75f*A));
}
static TSharedRef<SWidget> NewTag(float Size){return SNew(SBorder).BorderImage(Brush().Plate).BorderBackgroundColor(Ember()).Padding(FMargin(Size*.55f,Size*.12f))[Text(T(TEXT("NEW")),EFace::Head,Size,FSlateColor(Ink()),40)];}
// The frame, light and picture both banners share.
static TSharedRef<SWidget> LineCard(float W,float H,TFunction<bool()> Chosen,TFunction<TSharedRef<SWidget>(TFunction<float()>)> Inside){
 auto Hot=SNew(SLitHot).Look(ELook::Card).Id(191+ChoiceOf(Night::TransitMap)).On(true);const TWeakPtr<SLitHot> Weak=Hot;const TFunction<float()> Heat=[Weak]{auto X=Weak.Pin();return X?X->Heat:0.f;};
 Hot->SetContentHere(SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
  +OS.Padding(-34)[SNew(SImage).Image(Brush().Glow).ColorAndOpacity(Hue([=]{return Fade(Ember(),Me()&&Chosen()?.42f*Flicker(4):.12f+.2f*Heat());}))]
  +OS[SNew(SLitPicture).Image(MapShot(Night::TransitMap)).Zoom(TAttribute<float>::CreateLambda([Heat]{return 1.02f+.03f*Heat();})).Tint(TAttribute<FLinearColor>::CreateLambda([=]{const float K=Me()&&Chosen()?.85f:.45f+.25f*Heat();return FLinearColor(K,K,K,1);}))]
  +OS[SNew(SImage).Image(Brush().White).ColorAndOpacity(Fade(Ink(),.52f))]+OS[SNew(SImage).Image(Brush().FadeLeft).ColorAndOpacity(Fade(Ink(),.85f))]
  +OS[SNew(SImage).Image(Brush().Frame).ColorAndOpacity(Hue([=]{return Me()&&Chosen()?Ember():Fade(Mix(Cream(),Ember(),.35f+.65f*Heat()),.45f+.5f*Heat());}))]
  +OS[Inside(Heat)]
  +OS.HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(20,16)[SNew(SBox).Visibility(Seen(Chosen))[Image(Icon(TEXT("check")),FVector2D(24,24),FSlateColor(Ember()))]]);
 return SNew(SBox).WidthOverride(W).HeightOverride(H)[Hot];
}
// The small one, on pages that only name what is chosen.
static TSharedRef<SWidget> LineTicket(float W,float H){
 return LineCard(W,H,[]{return WholeLine(Prefs().Map);},[W,H](TFunction<float()> Heat)->TSharedRef<SWidget>{return SNew(SOverlay)
  +OS.Padding(24,14,0,0)[VB+VS[HB+HS.VAlign(VAlign_Center)[NewTag(17)]+HS.VAlign(VAlign_Center).Padding(12,0,0,0)[Text(T(TEXT("RIDE THE NIGHT LINE")),EFace::Bold,17,FSlateColor(Soft()),60)]]
   +VS.Padding(0,0,0,0)[Text(T(TEXT("TRANSIT")),EFace::Head,54,FSlateColor(Cream()),30)]]
  +OS[SNew(SLitDraw).Size(FVector2D(W,H)).Paint([Heat](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){const FVector2D S(G.GetLocalSize());DrawRoute(G,O,L,A,FVector2D(74,S.Y-52),S.X-148,.72f,Heat());})];});
}

// ---- main menu
// One question: alone or with others. Where to go is the next page. Many: how many figures stand on the card.
static TSharedRef<SWidget> Door(int32 Id,const TCHAR* Name,const TCHAR* Line,FText_ Small,int32 Many){
 auto Hot=SNew(SLitHot).Look(ELook::Card).Id(Id).On(true);const TWeakPtr<SLitHot> Weak=Hot;const TFunction<float()> Heat=[Weak]{auto X=Weak.Pin();return X?X->Heat:0.f;};
 Hot->SetContentHere(SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
  +OS.Padding(-34)[SNew(SImage).Image(Brush().Glow).ColorAndOpacity(Hue([Heat]{return Fade(Ember(),.05f+.32f*Heat());}))]
  +OS[SNew(SImage).Image(Brush().Plate).ColorAndOpacity(Fade(Ink(),.80f))]
  +OS[SNew(SImage).Image(Brush().FadeUp).ColorAndOpacity(Hue([Heat]{return Fade(Ember(),.03f+.20f*Heat());}))]
  +OS[SNew(SImage).Image(Brush().Frame).ColorAndOpacity(Hue([Heat]{return Fade(Mix(Cream(),Ember(),Heat()),.30f+.65f*Heat());}))]
  +OS[SNew(SLitDraw).Paint([Heat,Many](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
    // The nearest figure is the brightest, and the others stand behind it to the left.
    const double High=58;const FVector2D S(G.GetLocalSize());for(int32 i=Many-1;i>=0;i--)Box(O,L+Many-i,G,Icon(TEXT("player")),FVector2D(S.X-34-High-i*46,30),FVector2D(High,High),Fade(Mix(Cream(),Ember(),Heat()),A*(i?.62f-.13f*i:1.f)));})]
  +OS.VAlign(VAlign_Bottom).Padding(34,0,34,28)[VB
   +VS[Text(T(Name),EFace::Head,80,Hue([Heat]{return Mix(Cream(),FLinearColor::White,Heat());}),20)]
   +VS.Padding(2,2,0,0)[Words(T(Line),22,DoorWide-70)]
   +VS.Padding(2,14,0,0)[Text(Small,EFace::Bold,17,Hue([Heat]{return Mix(Dim(),Ember(),Heat());}),50)]]);
 return SNew(SBox).WidthOverride(DoorWide).HeightOverride(270)[Hot];
}
static TSharedRef<SWidget> MainPage(){
 const auto Last=Live([]{return FString::Printf(TEXT("SELECTED: %s, %s"),*Place(Prefs().Map),*DifficultyName(Field()->Difficulty).ToUpper());});
 const auto& Tale=Story::Saved();const FText_ Solo_=Tale.Any?FText_(T(FString::Printf(TEXT("YOUR CAMPAIGN: CHAPTER %d, %s"),Tale.Chapter+1,*TaleTitle(Tale.Chapter)))):FText_(T(TEXT("THE CAMPAIGN, TRANSIT AND ALL FOUR DISTRICTS")));
 // The doors come before the tabs, so the first press of an arrow key lands on them.
 return SNew(SOverlay)
 +OS.HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(72,0,0,56)[VB
  +VS.Padding(2,0,0,16)[Reveal(Head(TEXT("HOW DO YOU WANT TO PLAY?"),46),.04f)]
  +VS[HB
   +HS[Reveal(Door(1,TEXT("SINGLE PLAYER"),TEXT("On your own. The game pauses whenever you need it to."),Solo_,1),.09f,FVector2D(0,26))]
   +HS.Padding(CardGap,0,0,0)[Reveal(Door(2,TEXT("MULTIPLAYER"),TEXT("Up to eight survivors. Drop in any time."),T(TEXT("PUBLIC LOBBIES, OR THE CAMPAIGN FOR TWO")),4),.15f,FVector2D(0,26))]]]
 +OS[TopBar()]+OS[Footer()]+OS[Notice(400)];
}

// ---- district cards, shared by single player and online
// Who is in a lobby, and what they are doing there.
static TFunction<const ULobbyLink::FRoom*()> RoomOf(int32 Map){return [Map]()->const ULobbyLink::FRoom*{const auto L=Link();return L&&L->Online?L->Room(Map):nullptr;};}
static TFunction<FString()> CountOf(int32 Map){const auto Room=RoomOf(Map);return [Room]{const auto L=Link();const auto R=Room();if(!L||!L->Active())return FString(TEXT("OFFLINE"));if(!R)return FString(L->Rooms.Num()?TEXT("SOLO OR PRIVATE"):TEXT("CONNECTING"));return R->Players?FString::Printf(TEXT("%d OF %d ONLINE"),R->Players,L->Max):FString(TEXT("NOBODY ONLINE"));};}
static TFunction<FString()> StateOf(int32 Map,bool Online){const auto Room=RoomOf(Map);return [Room,Online]{const auto R=Room();const auto L=Link();if(Online&&!R&&L&&L->Rooms.Num())return FString(TEXT("Not on this server yet."));if(!R||!Online)return FString();if(R->Phase==TEXT("playing"))return FString::Printf(TEXT("Match on wave %d. You drop straight in."),FMath::Max(1,R->Wave));if(R->Phase!=TEXT("waiting"))return FString(TEXT("Starting now. You go in with them."));return FString(R->Players?TEXT("Waiting in the lobby for everyone to ready up."):TEXT("Empty. Join and wait for another player."));};}
static TSharedRef<SWidget> MapCard(int32 Choice,bool Online){
 const int32 Map=MapAt(Choice);const auto Chosen=[Choice]{return Me()->PreviewChoice==Choice;};
 auto Hot=SNew(SLitHot).Look(ELook::Card).Id(191+Choice).On(true);const TWeakPtr<SLitHot> Weak=Hot;const auto Heat=[Weak]{auto H=Weak.Pin();return H?H->Heat:0.f;};
 const auto Room=RoomOf(Map);const auto Count=CountOf(Map);const auto State=StateOf(Map,Online);
 Hot->SetContentHere(SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
  +OS.Padding(-34)[SNew(SImage).Image(Brush().Glow).ColorAndOpacity(Hue([=]{return Fade(Ember(),Me()&&Chosen()?.42f*Flicker(4):.26f*Heat());}))]
  +OS[SNew(SLitPicture).Image(MapShot(Map)).Zoom(TAttribute<float>::CreateLambda([Heat]{return 1.02f+.05f*Heat();})).Tint(TAttribute<FLinearColor>::CreateLambda([=]{const float K=Me()&&Chosen()?1.f:.50f+.32f*Heat();return FLinearColor(K,K,K,1);}))]
  +OS.VAlign(VAlign_Bottom)[SNew(SBox).HeightOverride(330)[SNew(SImage).Image(Brush().FadeUp).ColorAndOpacity(Fade(Ink(),.95f))]]
  +OS[SNew(SImage).Image(Brush().Frame).ColorAndOpacity(Hue([=]{return Me()&&Chosen()?Ember():Fade(Mix(Cream(),Ember(),Heat()),.22f+.6f*Heat());}))]
  +OS.HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(22,20)[SNew(SBorder).BorderImage(Brush().Plate).BorderBackgroundColor(Fade(Ink(),.78f)).Padding(FMargin(14,8))[HB
   +HS.VAlign(VAlign_Center).Padding(0,0,10,0)[Image(Icon(MapWeatherIcon(Map)),FVector2D(22,22),FSlateColor(Cream()))]+HS.VAlign(VAlign_Center)[Text(T(MapWeather(Map)),EFace::Bold,17,FSlateColor(Cream()),30)]]]
  +OS.HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(22,20)[SNew(SBox).Visibility(Seen([=]{return !Online&&Chosen();}))[Image(Icon(TEXT("check")),FVector2D(26,26),FSlateColor(Ember()))]]
  +OS.VAlign(VAlign_Bottom).Padding(24,0,24,24)[VB
   +VS[Text(T(MapName(Map)),EFace::Head,46,FSlateColor(Cream()),15)]
   +VS.Padding(0,2,0,14)[Words(T(MapStory(Map)),20,CardWide-48)]
   +VS[HB+HS.VAlign(VAlign_Center)[Text(T(EndlessOnly(Map)?FString(TEXT("ENDLESS ONLY")):FString(TEXT("EXTRACTION OR ENDLESS"))),EFace::Bold,17,FSlateColor(Cream()),50)]]
   +VS.Padding(0,5,0,0)[SNew(SBox).Visibility(Seen([Online]{return Online;}))[Text(Live(Count),EFace::Bold,17,Hue([Room]{const auto R=Room();return R&&R->Players?Teal():Dim();}),50)]]
   +VS.Padding(0,8,0,0)[SNew(SBox).Visibility(Seen([State]{return !State().IsEmpty();}))[Words(Live(State),18,CardWide-48)]]]);
 return SNew(SBox).WidthOverride(CardWide).HeightOverride(436)[Hot];
}
// Transit takes in all four, so it lies across the top of them.
static TSharedRef<SWidget> LineBanner(bool Online){
 const auto Room=RoomOf(Night::TransitMap);const auto Count=CountOf(Night::TransitMap);const auto State=StateOf(Night::TransitMap,Online);
 return LineCard(656,200,[]{return WholeLine(MapAt(Me()->PreviewChoice));},[=](TFunction<float()> Heat)->TSharedRef<SWidget>{return SNew(SOverlay)
  +OS.HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(24,14,0,0)[VB
   +VS[Text(T(TEXT("THE NIGHT LINE, ALL FOUR DISTRICTS")),EFace::Bold,17,FSlateColor(Soft()),60)]
   +VS.Padding(0,-2,0,-2)[Text(T(TEXT("TRANSIT")),EFace::Head,58,FSlateColor(Cream()),30)]
   +VS[Words(Live([State]{const FString Now_=State();return Now_.IsEmpty()?MapStory(Night::TransitMap):Now_;}),19,600,Cream())]]
  +OS[SNew(SLitDraw).Size(FVector2D(656,200)).Paint([Heat](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){const FVector2D S(G.GetLocalSize());DrawRoute(G,O,L,A,FVector2D(78,S.Y-46),S.X-156,.68f,Heat());})]
  +OS.HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0,16,58,0)[SNew(SBox).Visibility(Seen([Online]{return Online;}))[Text(Live(Count),EFace::Bold,17,Hue([Room]{const auto R=Room();return R&&R->Players?Teal():Dim();}),50)]];});
}
static TSharedRef<SWidget> StoryBanner(float W,float H,bool Coop);
static TSharedRef<SWidget> Cards(bool Online){auto Row=HB;for(int32 i=0;i<Districts;i++)Row->AddSlot().AutoWidth().Padding(i?CardGap:0,0,0,0)[Reveal(MapCard(i,Online),.08f+.06f*i,FVector2D(0,40))];return VB+VS[HB+HS[Reveal(StoryBanner(1100,200,Online),.02f,FVector2D(0,30))]+HS.Padding(CardGap,0,0,0)[Reveal(LineBanner(Online),.05f,FVector2D(0,30))]]+VS.Padding(0,CardGap,0,0)[Row];}
static TSharedRef<SWidget> MapPage(){
 auto Hard=HB;for(int32 i=0;i<4;i++)Hard->AddSlot().AutoWidth().Padding(i?8:0,0,0,0)[Button(0,T(DifficultyName(i)),ELook::Plain,25,FMargin(20,11),[i]{if(auto S=Field()){S->Difficulty=i;S->ForceNetUpdate();SaveMatchRules(Me());}},true,FText_(),When([i]{return Field()->Difficulty==i;}))];
 const auto Only=[]{return EndlessOnly(MapAt(Me()->PreviewChoice));};const auto All=[Only]{return Me()->Endless||Only();};
 const auto Mode=[](FText_ Name,bool Want,TAttribute<bool> On,TFunction<bool()> Now_){return Button(0,Name,ELook::Plain,25,FMargin(20,11),[Want]{if(Me()->Endless!=Want&&!EndlessOnly(MapAt(Me()->PreviewChoice)))UI()->Click(71);},On,FText_(),When(Now_));};
 auto Modes=HB+HS[Mode(Live([]{return ModeName(MapAt(Me()->PreviewChoice),true);}),true,true,All)]+HS.Padding(8,0,0,0)[Mode(T(ModeName(false)),false,When([Only]{return !Only();}),[All]{return !All();})];
 return SNew(SOverlay)+OS[TopBar()]+OS.HAlign(HAlign_Center).Padding(0,146,0,0)[VB
  +VS.Padding(2,0,0,12)[HB+HS[Head(TEXT("SINGLE PLAYER"),46)]+HS.VAlign(VAlign_Center).Padding(22,6,0,0)[Words(T(TEXT("Pick a district, then deploy.")),22)]]+VS[Cards(false)]
  +VS.Padding(0,26,0,0)[Reveal(HB
   +HS[VB+VS[Modes]+VS.Padding(2,9,0,0)[Text(Live([]{return ModeNote(MapAt(Me()->PreviewChoice),Me()->Endless);}),EFace::Body,19,FSlateColor(Soft()),0,440)]]
   +HS.Padding(40,0,0,0)[VB+VS[Hard]+VS.Padding(2,9,0,0)[Text(Live([]{return DifficultyNote(Field()->Difficulty);}),EFace::Body,19,FSlateColor(Soft()),0,640)]]
   +SHorizontalBox::Slot().FillWidth(1)[SNew(SBox)]
   +HS.VAlign(VAlign_Top)[Button(9,T(TEXT("BACK")),ELook::Plain,30,FMargin(30,18))]
   +HS.Padding(14,0,0,0).VAlign(VAlign_Top)[SNew(SBox).WidthOverride(330)[Button(0,T(TEXT("DEPLOY")),ELook::Primary,50,FMargin(0,8),[]{if(auto P=Me())UI()->Click(P->PreviewChoice+1);},true,FText_(),false,nullptr,HAlign_Center)]],.24f,FVector2D(0,26))]]
 +OS[Notice(16)];
}

static TSharedRef<SWidget> SurvivorButton(float Size);
// ---- multiplayer
static TSharedRef<SWidget> OnlinePage(){
 const auto Up=[]{const auto L=Link();return L&&L->Online;};const auto Full=[]{const auto L=Link();const auto R=L?L->Room(MapAt(Me()->PreviewChoice)):nullptr;return R&&R->Players>=L->Max;};
 const auto Gone=[]{const auto L=Link();return L&&L->Rooms.Num()&&!L->Room(MapAt(Me()->PreviewChoice));}; // a server older than the district
 return SNew(SOverlay)+OS[TopBar()]+OS.HAlign(HAlign_Center).Padding(0,146,0,0)[VB
  +VS.Padding(2,0,0,16)[HB+HS[Head(TEXT("MULTIPLAYER"),46)]+HS.VAlign(VAlign_Center).Padding(22,6,0,0)[Text(Live([Up]{const auto L=Link();return Up()?FString(TEXT("Pick a district and join its lobby.")):L&&L->Active()?FString(TEXT("Finding the server...")):L&&!L->Failure.IsEmpty()?L->Failure:FString(TEXT("The server cannot be reached."));}),EFace::Body,22,Hue([Up]{return Up()||Lit::TestCopy()?Soft():Ember();}))]]
  +VS[Cards(true)]
  +VS.Padding(0,26,0,0)[Reveal(HB
   +HS[Button(76,T(TEXT("PRIVATE LOBBY")),ELook::Plain,30,FMargin(26,18))]
   +HS.Padding(14,0)[Button(0,T(TEXT("JOIN WITH INVITE")),ELook::Plain,30,FMargin(26,18),[]{AskInvite();})]
   +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(14,0)[Words(T(TEXT("A private lobby is for you and one friend, by invite only.")),19,520)]
   +HS[SNew(SBox).Visibility(Seen([]{const auto L=Link();return L&&!L->Active()&&!Lit::TestCopy();}))[Button(82,T(TEXT("TRY AGAIN")),ELook::Plain,30,FMargin(26,18))]]
   +HS.Padding(14,0,0,0)[Button(9,T(TEXT("BACK")),ELook::Plain,30,FMargin(30,18))]
   +HS.Padding(14,0,0,0)[SNew(SBox).WidthOverride(330)[Button(0,Live([Full,Gone]{return FString(Gone()?TEXT("NOT HERE YET"):Full()?TEXT("LOBBY FULL"):TEXT("JOIN LOBBY"));}),ELook::Primary,46,FMargin(0,10),[]{if(auto P=Me())UI()->Click(P->PreviewChoice+1);},When([=]{return Up()&&!Full()&&!Gone();}),FText_(),false,nullptr,HAlign_Center)]],.24f,FVector2D(0,26))]]
 +OS[Notice(14)];
}
// Name plates that follow the survivors standing in the scene.
static TSharedRef<SWidget> Plates(int32 Most,TFunction<FPerson(int32)> Who){
 auto Canvas=SNew(SConstraintCanvas).Visibility(EVisibility::HitTestInvisible);
 for(int32 i=0;i<Most;i++)Canvas->AddSlot().Anchors(FAnchors(0,0)).Alignment(FVector2D(.5,1)).AutoSize(true).Offset(TAttribute<FMargin>::CreateLambda([i]{
  const auto U=UI();const auto P=Me();const auto PC=P?Cast<APlayerController>(P->GetController()):nullptr;FVector2D At;int32 W=0,H=0;
  if(!U||!PC||!U->Scene()||U->Curtain>.6f||!PC->ProjectWorldLocationToScreen(U->Scene()->Crown(i),At))return FMargin(-900,-900,0,0);
  PC->GetViewportSize(W,H);const double K=FMath::Min(W/1920.,H/1080.);return FMargin(At.X/K,At.Y/K,0,0);}))[
   SNew(SBox).Visibility(Seen([i]{const auto L=Link();return UI()->Screen==ULitUI::Room||(L&&i<L->Max);},EVisibility::HitTestInvisible))[PlayerCard([Who,i]{return Me()&&Field()?Who(i):FPerson();})]];
 return Canvas;
}
static TSharedRef<SWidget> CrewPage(){
 const auto Count=[]{const auto L=Link();return L&&L->Phase==TEXT("countdown");};
 const auto Open=[]{const auto L=Link();return L&&(L->Phase==TEXT("waiting")||L->Phase==TEXT("countdown"));};
 const auto Slow=[]{int32 N=0;for(const auto& S:Link()->Seats)N+=!S.Ready&&!S.You;return N;};
 const auto State=[=]{const auto L=Link();if(!L)return FString();if(L->Phase==TEXT("countdown"))return FString(TEXT("EVERYONE IS READY"));if(L->Phase!=TEXT("waiting"))return FString(TEXT("GOING IN TOGETHER"));if(!L->Installed)return FString(TEXT("SERVER IS UPDATING"));if(L->Seats.Num()<2)return FString(TEXT("WAITING FOR PLAYERS"));if(!L->Ready)return FString(TEXT("READY UP TO START"));const int32 N=Slow();return N==1?FString(TEXT("WAITING FOR ONE PLAYER")):FString::Printf(TEXT("WAITING FOR %d PLAYERS"),N);};
 const auto Why=[=]{const auto L=Link();if(!L)return FString();if(L->Phase==TEXT("countdown"))return FString(TEXT("Cancel to stop the countdown."));if(L->Phase!=TEXT("waiting"))return FString(TEXT("The match is loading."));if(!L->Installed)return FString(TEXT("The server is installing the game. Try again soon."));if(L->Seats.Num()<2)return FString(TEXT("You need at least two players to start."));return FString(TEXT("The match starts once everyone is ready."));};
 auto Big=SNew(SLitDraw).Size(FVector2D(700,420)).Paint([](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
  const auto K=Link();if(!K||K->Phase!=TEXT("countdown"))return;static int32 Last=-1;static double At=0;if(K->Left!=Last){Last=K->Left;At=Now();}
  const float Q=FMath::Clamp(float(Now()-At),0.f,1.f),Pop=Calm()?1.f:1+.55f*FMath::Pow(1-FMath::Min(1.f,Q*3.2f),3.f);const auto F=Font(EFace::Head,270*Pop);const FString S=FString::FromInt(K->Left);const auto M=Measure(S,F);const FVector2D C(G.GetLocalSize().X*.5,G.GetLocalSize().Y*.5);
  Box(O,L,G,Brush().Round,C-FVector2D(420,330),FVector2D(840,660),Fade(Ember(),.40f*(1-.6f*Q)*A));Write(O,L+1,G,S,F,C-M*.5+FVector2D(0,6),Fade(FLinearColor::Black,.6f*A));Write(O,L+2,G,S,F,C-M*.5,Fade(Mix(FLinearColor::White,Ember(),Q*1.6f),A));});
 return SNew(SOverlay)
 +OS[Plates(8,[](int32 i){FPerson P;const auto L=Link();if(L&&L->Seats.IsValidIndex(i)){const auto& S=L->Seats[i];P.Taken=true;P.Name=S.Name;P.Ready=S.Ready;P.You=S.You;P.State=S.Ready?TEXT("READY"):S.You?TEXT("YOU, NOT READY"):TEXT("NOT READY");}else P.State=TEXT("FREE SLOT");return P;})]
 +OS.HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(72,44)[Reveal(VB
  +VS[Label(TEXT("LOBBY"))]+VS[Text(Live([]{return MapName(Link()->Lobby);}),EFace::Head,64,FSlateColor(Cream()),15)]
  +VS[Text(Live([]{const auto L=Link();const auto R=L->Room(L->Lobby);return FString::Printf(TEXT("%s  /  %s"),WholeLine(L->Lobby)?TEXT("THE NIGHT LINE"):*ModeName(!R||R->Endless),*DifficultyName(L->Difficulty));}),EFace::Bold,20,FSlateColor(Soft()),40)],0)]
 +OS.HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(72,48)[VB+VS.HAlign(HAlign_Right)[Text(Live([]{return FString::Printf(TEXT("%d / %d"),Link()->Seats.Num(),Link()->Max);}),EFace::Head,54,FSlateColor(Cream()))]+VS.HAlign(HAlign_Right)[Label(TEXT("SURVIVORS"))]]
 +OS.HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0,90,0,0)[Big]
 +OS.HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0,0,0,52)[Reveal(VB
  +VS.HAlign(HAlign_Center)[Text(Live(State),EFace::Head,38,Hue([Count]{return Count()?Ember():Cream();}),30)]
  +VS.HAlign(HAlign_Center).Padding(0,2,0,16)[Text(Live(Why),EFace::Body,21,FSlateColor(Soft()))]
  +VS.HAlign(HAlign_Center)[SNew(SBox).WidthOverride(520).HeightOverride(112)[SNew(SOverlay)
   +OS[SNew(SBox).Visibility(Seen([]{return Link()&&!Link()->Ready;}))[Button(80,T(TEXT("READY")),ELook::Primary,72,FMargin(0),nullptr,When(Open),FText_(),false,nullptr,HAlign_Center)]]
   +OS[SNew(SBox).Visibility(Seen([]{return Link()&&Link()->Ready;}))[Button(80,Live([Count]{return FString(Count()?TEXT("CANCEL"):TEXT("READY"));}),ELook::Ready,72,FMargin(0),nullptr,When(Open),FText_(),false,TEXT("check"),HAlign_Center)]]]],.1f,FVector2D(0,30))]
 +OS.HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(72,0,0,56)[VB+VS.HAlign(HAlign_Left).Padding(0,0,0,12)[SurvivorButton(25)]+VS.HAlign(HAlign_Left)[Button(81,T(TEXT("LEAVE LOBBY")),ELook::Danger,28,FMargin(26,16))]]
 +OS[Notice(10)];
}
static TSharedRef<SWidget> StepLine(int32 N,FText_ Head_,FText_ Line,TFunction<bool()> Done){
 return HB+HS.VAlign(VAlign_Top)[SNew(SLitDraw).Size(FVector2D(46,46)).Paint([=](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
   const bool Ok=Me()&&Field()&&Done();Box(O,L,G,Brush().Plate,FVector2D::ZeroVector,FVector2D(46,46),Fade(Ok?Teal():Ink(),(Ok?1:.8f)*A));if(!Ok)Box(O,L+1,G,Brush().Frame,FVector2D::ZeroVector,FVector2D(46,46),Fade(Cream(),.4f*A));
   if(Ok)Box(O,L+2,G,Icon(TEXT("check")),FVector2D(12,12),FVector2D(22,22),Fade(Ink(),A));else{const auto F=Font(EFace::Head,30);const FString S=FString::FromInt(N);const auto M=Measure(S,F);Write(O,L+2,G,S,F,FVector2D(23-M.X*.5,22-M.Y*.5),Fade(Cream(),A));}})]
 +HS.Padding(18,0,0,0)[VB+VS[Text(Head_,EFace::Head,30,FSlateColor(Cream()),20)]+VS[Text(Line,EFace::Body,19,FSlateColor(Soft()),0,430)]];
}
static TSharedRef<SWidget> TaleRoomPage();
static TSharedRef<SWidget> RoomPage(){
 if(Field()->StoryRoom>=0)return TaleRoomPage();
 const bool Guest=Me()->GetNetMode()==NM_Client;const auto Two=[]{return Field()->PlayerArray.Num()>=2;};const auto Code=[]{return !Me()->Invite.IsEmpty();};
 auto Left=VB+VS[Label(TEXT("PRIVATE LOBBY"))]+VS.Padding(0,0,0,24)[Head(Guest?TEXT("YOU ARE IN"):TEXT("BRING A FRIEND"),60)];
 if(Guest)Left->AddSlot().AutoHeight()[Words(T(TEXT("The host picks the district and starts the match. You both go in together.")),22,480)];
 else{
  Left->AddSlot().AutoHeight()[StepLine(1,T(TEXT("GET YOUR INVITE")),Live([Code]{return FString(Code()?TEXT("Your private invite is ready."):TEXT("Opening a private room..."));}),Code)];
  Left->AddSlot().AutoHeight().Padding(0,20)[StepLine(2,T(TEXT("SEND IT TO YOUR FRIEND")),T(TEXT("They choose Multiplayer, then Join with invite, and paste it.")),Two)];
  Left->AddSlot().AutoHeight().Padding(64,0,0,20)[HB+HS[Button(10,T(TEXT("COPY INVITE")),ELook::Primary,32,FMargin(28,13),nullptr,When(Code))]];
  Left->AddSlot().AutoHeight()[StepLine(3,T(TEXT("START")),Live([Two]{return FString(Two()?TEXT("Your friend is here. Start when you are both set."):TEXT("The match can start once your friend connects."));}),Two)];
 }
 const auto Rule_=[](const FString& N,FText_ V,int32 Id,TAttribute<bool> On=true){return SNew(SBox).WidthOverride(300)[Button(Id,V,ELook::Plain,26,FMargin(18,8),nullptr,On,FText_(T(N)))];};
 TSharedRef<SWidget> Rules=Guest?StaticCastSharedRef<SWidget>(VB
   +VS[Text(Live([]{return FString::Printf(TEXT("%s  /  %s"),*PlayedMode(Field()),*DifficultyName(Field()->Difficulty));}),EFace::Head,34,FSlateColor(Cream()),20)]
   +VS[Text(Live([]{return FString(Field()->FriendlyFire?TEXT("Friendly fire is on. Your shots hurt each other."):TEXT("Friendly fire is off."));}),EFace::Body,20,Hue([]{return Field()&&Field()->FriendlyFire?Red():Soft();}))])
  :StaticCastSharedRef<SWidget>(VB
   +VS.Padding(0,0,0,12)[LineTicket(520,176)]
   +VS[Button(0,PlaceNow(),ELook::Plain,26,FMargin(18,8),[]{Prefs().Map=MapAt((ChoiceOf(Prefs().Map)+1)%Choices);Prefs().Save();},true,FText_(T(TEXT("DISTRICT"))))]
   +VS.Padding(0,7)[Rule_(TEXT("MODE"),ModeNow(),71,CanMode())]+VS[Rule_(TEXT("DIFFICULTY"),HardNow(),72)]
   +VS.Padding(0,7)[Rule_(TEXT("FRIENDLY FIRE"),Live([]{return FString(Field()->FriendlyFire?TEXT("ON"):TEXT("OFF"));}),73)]
   +VS.Padding(0,12,0,0)[SNew(SBox).HeightOverride(96)[Button(94,Live([Two]{return FString(Two()?TEXT("START"):TEXT("WAITING"));}),ELook::Primary,58,FMargin(0),nullptr,When(Two),FText_(),false,nullptr,HAlign_Center)]]);
 return SNew(SOverlay)
 +OS[Plates(2,[](int32 i){FPerson P;const auto S=Field();TArray<ARunner*> All;for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(R->GetPlayerState()||*R==Me())All.Add(*R);All.Sort([](const ARunner& A,const ARunner& B){return &A==Me()&&&B!=Me();});
   if(All.IsValidIndex(i)){P.Taken=P.Ready=true;P.You=All[i]==Me();P.Name=P.You?Me()->LocalDisplayName:All[i]->DisplayName;P.State=FString::Printf(TEXT("%s, LEVEL %d"),P.You?TEXT("YOU"):TEXT("HERE"),P.You?CareerLevel():All[i]->Level);}else P.State=TEXT("WAITING FOR A FRIEND");return P;})]
 +OS.HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(72,110)[Reveal(Left,0)]
 +OS.HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0,0,72,56)[Reveal(Rules,.1f,FVector2D(28,0))]
 +OS.HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(72,0,0,56)[VB+VS.HAlign(HAlign_Left).Padding(0,0,0,12)[SurvivorButton(25)]+VS[HB+HS[Button(9,T(Guest?TEXT("LEAVE LOBBY"):TEXT("CLOSE LOBBY")),ELook::Danger,28,FMargin(26,16))]+HS.Padding(14,0,0,0)[NameTag(ELook::Plain,28,FMargin(24,16))]]]
 +OS[Notice()];
}

// ---- loadout
static const TCHAR* UpgradeIcon(int32 i){static const TCHAR* N[]={TEXT("damage"),TEXT("hands"),TEXT("armor"),TEXT("heal"),TEXT("feet"),TEXT("wind"),TEXT("medic"),TEXT("scavenger"),TEXT("pockets"),TEXT("sear"),TEXT("fire"),TEXT("core"),TEXT("arc")};return N[FMath::Clamp(i,0,12)];}
class SLitTurntable : public SLeafWidget { // drag anywhere in the middle to turn the piece
public:
 SLATE_BEGIN_ARGS(SLitTurntable){} SLATE_END_ARGS() void Construct(const FArguments&){}
 virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D(100,100);}
 virtual int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32 L,const FWidgetStyle&,bool) const override{return L;}
 virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&) override{return FReply::Handled().CaptureMouse(SharedThis(this));}
 virtual FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent&) override{return FReply::Handled().ReleaseMouseCapture();}
 virtual FReply OnMouseMove(const FGeometry&,const FPointerEvent& E) override{if(!HasMouseCapture())return FReply::Unhandled();if(auto U=UI())if(auto S=U->Scene())S->Spin(FVector2D(E.GetCursorDelta()));return FReply::Handled();}
 virtual FCursorReply OnCursorQuery(const FGeometry&,const FPointerEvent&) const override{return FCursorReply::Cursor(HasMouseCapture()?EMouseCursor::GrabHandClosed:EMouseCursor::GrabHand);}
};
static TSharedRef<SWidget> Bar(const FString& Name,FText_ Value,TFunction<float()> Part){
 return VB+VS[HB+SHorizontalBox::Slot().FillWidth(1)[Text(T(Name),EFace::Bold,19,FSlateColor(Soft()),30)]+HS[Text(Value,EFace::Bold,21,FSlateColor(Cream()))]]
 +VS.Padding(0,6,0,0)[SNew(SBox).HeightOverride(6)[SNew(SLitDraw).Paint([Part](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){static TMap<const void*,float> None;const FVector2D S(G.GetLocalSize());const float K=FMath::Clamp(Part(),0.f,1.f)*(Calm()?1:FMath::Clamp(Since()*2.2f,0.f,1.f));Box(O,L,G,Brush().White,FVector2D::ZeroVector,S,Fade(Cream(),.18f*A));Box(O,L+1,G,Brush().White,FVector2D::ZeroVector,FVector2D(S.X*K,S.Y),Fade(Cream(),A));})]];
}
static TSharedRef<SWidget> LoadoutPage(){
 const auto Pick=[](int32 i){return When([i]{return UI()->Item==i;});};const auto Choose=[](int32 i){return [i]{UI()->Item=i;UI()->Entered=Now();};};
 auto List=VB+VS.Padding(0,0,0,10)[Label(TEXT("WEAPONS"))];
 const auto Row=[&](int32 i,const FString& Name,const FString& Price,const TCHAR* Icon_){
  return SNew(SBox).WidthOverride(480)[SNew(SOverlay)+OS[Button(0,T(Name.ToUpper()),ELook::Plain,29,FMargin(20,10),Choose(i),true,FText_(),Pick(i),Icon_)]+OS.HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0,0,20,0)[Text(T(Price),EFace::Bold,20,FSlateColor(Soft()))]];};
 for(int32 i=0;i<5;i++){const FGun G=Gun(i);List->AddSlot().AutoHeight().Padding(0,0,0,7)[Row(i,G.Name,G.Price?TEXT("$")+Number(G.Price):FString(TEXT("START WITH IT")),nullptr)];}
 List->AddSlot().AutoHeight().Padding(0,16,0,10)[Label(TEXT("CRATE UPGRADES"))];
 static const int32 Order[]={4,5,6,0,7,8,9,10,11,12,13,14,15};
 {auto Left=VB,Right=VB;for(int32 i=0;i<13;i++)(i%2?Right:Left)->AddSlot().AutoHeight().Padding(0,0,0,6)[SNew(SBox).WidthOverride(236)[Button(0,T(Deal(nullptr,Order[i]).Name.ToUpper()),ELook::Plain,20,FMargin(14,8),Choose(5+i),true,FText_(),Pick(5+i),UpgradeIcon(i))]];
  List->AddSlot().AutoHeight()[HB+HS[Left]+HS.Padding(8,0,0,0)[Right]];}
 const auto IsGun=[]{return UI()->Item<5;};const auto IsPerk=[]{return UI()->Item>8&&UI()->Item<14;};const auto G=[]{return Gun(FMath::Clamp(UI()->Item,0,4));};const auto D=[]{return Deal(nullptr,Order[FMath::Clamp(UI()->Item-5,0,12)]);};
 auto Stats=VB
  +VS[Bar(TEXT("DAMAGE"),Live([G]{const FGun X=G();return X.Pellets>1?FString::Printf(TEXT("%d x %d"),X.Damage,X.Pellets):FString::FromInt(X.Damage);}),[G]{const FGun X=G();return X.Damage*X.Pellets/168.f;})]
  +VS.Padding(0,16)[Bar(TEXT("RATE OF FIRE"),Live([G]{return FString::Printf(TEXT("%.0f / min"),60/FMath::Max(.01f,G().Rate));}),[G]{return .105f/FMath::Max(.01f,G().Rate);})]
  +VS[Bar(TEXT("MAGAZINE"),Live([G]{const int32 M=G().Magazine;return M?FString::FromInt(M):FString(TEXT("-"));}),[G]{return G().Magazine/30.f;})]
  +VS.Padding(0,16,0,0)[Bar(TEXT("RELOAD"),Live([G]{const float R=G().Reload;return R>0?FString::Printf(TEXT("%.1f s"),R):FString(TEXT("-"));}),[G]{const float R=G().Reload;return R>0?1.2f/R:0;})];
 auto Info=SNew(SBox).WidthOverride(400)[VB
  +VS[Text(Live([=]{return (IsGun()?G().Name:D().Name).ToUpper();}),EFace::Head,58,FSlateColor(Cream()),15,400)]
  +VS.Padding(0,6,0,24)[Text(Live([=]{return IsGun()?G().Note:D().Note;}),EFace::Body,21,FSlateColor(Soft()),0,400)]
  +VS[SNew(SBox).Visibility(Seen(IsGun))[Stats]]
  +VS.Padding(0,26,0,0)[Text(Live([=]{if(!IsGun())return TEXT("$")+Number(ListPrice(Order[FMath::Clamp(UI()->Item-5,0,12)]));const FGun X=G();return X.Price?TEXT("$")+Number(X.Price):FString(TEXT("YOURS FROM THE START"));}),EFace::Head,46,FSlateColor(Cream()))]
  +VS[Text(Live([=]{if(!IsGun())return FString(TEXT("Buy it at the supply crate during a match."));const FGun X=G();return X.RefillPrice?FString::Printf(TEXT("Refill: %d rounds for $%s."),X.Refill,*Number(X.RefillPrice)):X.Magazine?FString(TEXT("Never runs out of spare ammo.")):FString(TEXT("Needs no ammo."));}),EFace::Body,20,FSlateColor(Soft()),0,400)]];
 return SNew(SOverlay)+OS.Padding(580,150,500,60)[SNew(SLitTurntable)]+OS.HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(80,0,0,0)[SNew(SBox).Visibility(Seen(IsPerk))[SNew(SBox).WidthOverride(300).HeightOverride(300)[SNew(SImage).Visibility(EVisibility::HitTestInvisible).ColorAndOpacity(FSlateColor(Cream())).Image_Lambda([]{return Icon(UpgradeIcon(FMath::Clamp(UI()->Item-5,0,12)));})]]]+OS[TopBar()]
 +OS.HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(72,70,0,0)[Reveal(List,0)]
 +OS.HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0,70,72,0)[Reveal(Info,.08f,FVector2D(28,0))]
 +OS.HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0,0,0,52)[SNew(SBox).Visibility(Seen([IsPerk]{return !IsPerk();}))[Words(T(TEXT("Drag to turn it around")),19)]];
}

// ---- how to play
static TSharedRef<SWidget> TaleGuide();
static TSharedRef<SWidget> GuidePage(){
 const bool Story_=UI()->Tab==1;const auto Leaf=[](int32 i,const TCHAR* Name){return Button(0,T(Name),ELook::Tab,28,FMargin(18,10,18,13),[i]{if(UI()->Tab!=i){UI()->Tab=i;UI()->Rebuild();}},true,FText_(),When([i]{return UI()->Tab==i;}));};
 const auto Part=[](const FString& H,const FString& B){return SNew(SBox).WidthOverride(500)[VB+VS[HB+HS.VAlign(VAlign_Center).Padding(0,0,14,0)[Rule(5,30,Ember())]+HS[Text(T(H),EFace::Head,36,FSlateColor(Cream()),20)]]+VS.Padding(19,6,0,0)[Words(T(B),21,480)]];};
 const auto Keys=[](std::initializer_list<TPair<FString,FString>> L){auto V=VB;for(auto& K:L)V->AddSlot().AutoHeight().Padding(0,0,0,11)[Prompt(K.Key,K.Value,20)];return V;};
 const auto K=[](EAct A){return KeyName(A);};const FString Move=K(Forward)+TEXT(" ")+K(StepLeft)+TEXT(" ")+K(Backward)+TEXT(" ")+K(StepRight);
 auto Body=VB
  +VS.Padding(0,0,0,26)[HB+HS[Head(TEXT("HOW TO PLAY"),64)]+HS.VAlign(VAlign_Center).Padding(34,6,0,0)[Leaf(0,TEXT("SURVIVAL"))]+HS.VAlign(VAlign_Center).Padding(8,6,0,0)[Leaf(1,TEXT("CAMPAIGN"))]]
  +VS[Story_?TaleGuide():StaticCastSharedRef<SWidget>(HB
   +HS[Reveal(VB+VS[Part(TEXT("CLEAR THE WAVE"),TEXT("Kill every infected, take the cash, buy something better and go again. Endless waves keep growing. In Extraction you clear five, then have 60 seconds to throw the lever and reach the exit."))]
     +VS.Padding(0,28,0,0)[Part(TEXT("GET PAID"),TEXT("A hit pays $10, a kill $60, a head shot kill $80 and a heavy $300. Clearing a wave pays everyone a bonus. Stashes marked by small lights hold cash, ammo and first aid. Some kills leave a glowing drop for the whole team: full ammo, double damage, double cash or a nuke. It is gone in 25 seconds. Hits also earn XP: 10 each, 30 for a head shot, and 50 more for killing two or more with one bullet."))],.04f)]
   +HS.Padding(48,0)[Reveal(VB+VS[Part(TEXT("SPEND IT AT THE CRATE"),TEXT("You start with a pistol. The supply crate sells guns, ammo, armor and healing, even mid-wave. Its second page has perks, and an upgrade for each gun that changes how it fires. Save up for the ray gun, but let it cool before it burns your hand. The depot deep in the map opens every other wave and charges a quarter less."))]
     +VS.Padding(0,28,0,0)[Part(TEXT("STAY UP"),TEXT("Health comes back after six seconds without a hit, sooner with Field medic. Second wind picks you up once when you would go down. Head shots kill, leg shots cripple. Only the pistol has endless ammo. Your tablet has a map of the whole district, and playing alone it pauses the game. The run ends when everyone is down."))],.1f)]
   +HS[Reveal(VB+VS[HB+HS[Text(T(TEXT("CONTROLS")),EFace::Head,36,FSlateColor(Cream()),20)]]+VS.Padding(0,14,0,0)[HB
     +HS[Keys({{Move,TEXT("Move")},{K(Sprint),TEXT("Sprint")},{K(Crouching),TEXT("Crouch")},{K(Gliding),TEXT("Slide, from a sprint")},{K(Jumping),TEXT("Jump")},{K(Fire),TEXT("Fire")},{K(Aiming),TEXT("Aim")},{K(Reload),TEXT("Reload")}})]
     +HS.Padding(34,0,0,0)[Keys({{K(Crate),TEXT("Crate or stash")},{K(Revive),TEXT("Hold to revive")},{K(CallWave),TEXT("Start the wave")},{K(Torch),TEXT("Flashlight")},{K(Slot1)+TEXT(" - ")+K(Slot5),TEXT("Weapons")},{TEXT("ESC"),TEXT("Tablet")}})]]
     +VS.Padding(0,24,0,0)[Part(TEXT("RIDE THE NIGHT LINE"),TEXT("Transit takes in all four districts. Clear three waves at a stop, the third with a boss, then get down to the station and into the train before the doors shut. Every town's crate sells something else, and rebuilds one gun to hit harder each time you pass."))],.16f)])]
  +VS.Padding(0,40,0,0)[HB+HS[Button(9,T(TEXT("GOT IT")),ELook::Primary,40,FMargin(54,12))]
   +HS.VAlign(VAlign_Center).Padding(14,0,0,0)[SNew(SBox).Visibility(Seen([]{return !Playing();}))[Button(0,T(TEXT("CREDITS")),ELook::Plain,30,FMargin(28,16),[]{if(auto P=Me()){SeenGuide();P->Status.Reset();P->Menu=CreditsMenu;}})]]
   +HS.VAlign(VAlign_Center).Padding(26,0)[SNew(SBox).Visibility(Seen([]{return Playing();}))[Text(Live([]{return FString(Solo(Me())?TEXT("The game is paused."):TEXT("The match keeps running while you read."));}),EFace::Bold,20,FSlateColor(Ember()))]]];
 auto O=SNew(SOverlay)+OS.HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(72,70,0,0)[Body];if(!Playing())O->AddSlot()[TopBar()];return O;
}

// ---- settings
static UGameUserSettings* Display(){return GEngine?GEngine->GetGameUserSettings():nullptr;}
static void Put(TFunction<void()> F){F();Prefs().Save();Prefs().Apply(Me()?Me()->GetWorld():nullptr);}
static FString Percent(int32 V){return FString::Printf(TEXT("%d%%"),V);}
static TArray<TSharedRef<SWidget>> SettingRows(int32 Tab){
 TArray<TSharedRef<SWidget>> R;auto P=Me();if(!P)return R;const TWeakObjectPtr<ARunner> W(P);
 const auto Own=[W](int32 ARunner::* Field_){return [W,Field_]{return W.IsValid()?W.Get()->*Field_:0;};};
 const auto Keep=[W](int32 ARunner::* Field_){return [W,Field_](int32 V){if(auto Q=W.Get()){Q->*Field_=V;Commit(Q);}};};
 const auto Mine=[W](bool ARunner::* Field_){return [W,Field_]{return W.IsValid()&&W.Get()->*Field_;};};
 const auto Flip=[W](bool ARunner::* Field_){return [W,Field_](bool V){if(auto Q=W.Get()){Q->*Field_=V;Commit(Q);}};};
 const auto Pref=[](int32 FPrefs::* F){return [F]{return Prefs().*F;};};const auto Store=[](int32 FPrefs::* F){return [F](int32 V){Put([=]{Prefs().*F=V;});};};
 switch(Tab){
 case 0:
  R.Add(SNew(SLitSlider).Name(TEXT("Look speed")).Note(TEXT("How far the view turns for each movement of the mouse.")).Low(25).High(1000).Step(25).Get(Own(&ARunner::Sensitivity)).Set(Keep(&ARunner::Sensitivity)).Show([](int32 V){return FString::Printf(TEXT("%.2fx"),V*.01f);}));
  R.Add(SNew(SLitSlider).Name(TEXT("Aim speed")).Note(TEXT("Look speed while aiming down the sights, compared with normal.")).Low(15).High(150).Step(5).Get(Own(&ARunner::AimPercent)).Set(Keep(&ARunner::AimPercent)).Show(Percent));
  R.Add(SNew(SLitToggle).Name(TEXT("Invert vertical look")).Note(TEXT("Moving the mouse up looks down.")).Get(Mine(&ARunner::Invert)).Set(Flip(&ARunner::Invert)));
  R.Add(SNew(SLitSlider).Name(TEXT("Field of view")).Note(TEXT("How much of the world you see at once. Higher shows more to each side and feels faster, lower brings things closer. Your gun stays the same size.")).Low(FovLow).High(FovHigh).Step(1).Get(Pref(&FPrefs::Fov)).Set(Store(&FPrefs::Fov)));
  R.Add(SNew(SLitToggle).Name(TEXT("Full body motion")).Note(TEXT("The camera sways, leans and dips with your body. Turn it off for a steadier view.")).Get(Mine(&ARunner::FullMotion)).Set(Flip(&ARunner::FullMotion)));
  R.Add(SNew(SLitToggle).Name(TEXT("Frame rate counter")).Note(TEXT("Shows frames per second in the top corner during a match.")).Get(Mine(&ARunner::ShowFPS)).Set(Flip(&ARunner::ShowFPS)));
  R.Add(SNew(SLitToggle).Name(TEXT("Minimap")).Note(TEXT("A round map in the corner that turns with you, with the name of the area. The full map is on your tablet.")).Get([]{return Prefs().MiniMap;}).Set([](bool V){Put([=]{Prefs().MiniMap=V;});}));break;
 case 1:for(int32 i=0;i<Acts;i++)R.Add(SNew(SLitBind).Act(EAct(i)));break;
 case 2:{
  TArray<FString> Quality;for(int32 i=0;i<4;i++)Quality.Add(QualityName(i));
  R.Add(SNew(SLitPick).Name(TEXT("Quality")).Note(TEXT("Melt my GPU and Cinematic use ray tracing and need a card with 8 GB or more. Lower this first if the game feels slow.")).Options(Quality).Get(Own(&ARunner::GraphicsPreset)).Set([W](int32 V){if(auto Q=W.Get()){Q->GraphicsPreset=V;Q->GraphicsMemoryReduced=false;Q->GraphicsMemoryPoll=0;Commit(Q);}}));
  R.Add(SNew(SLitPick).Name(TEXT("Window mode")).Note(TEXT("Borderless makes it easy to switch to other programs. Fullscreen can be slightly faster.")).Options({TEXT("Fullscreen"),TEXT("Borderless"),TEXT("Windowed")}).Get([]{auto D=Display();return D?int32(D->GetFullscreenMode()):1;}).Set([](int32 V){if(auto D=Display()){D->SetFullscreenMode(EWindowMode::Type(V));if(V==1)D->SetScreenResolution(D->GetDesktopResolution());D->ApplyResolutionSettings(false);D->SaveSettings();}}));
  static TArray<FIntPoint> Sizes;Sizes.Reset();UKismetSystemLibrary::GetSupportedFullscreenResolutions(Sizes);Sizes.RemoveAll([](const FIntPoint& S){return S.X<1024||S.Y<600;});
  if(auto D=Display())Sizes.AddUnique(D->GetScreenResolution());Sizes.Sort([](const FIntPoint& A,const FIntPoint& B){return A.X!=B.X?A.X>B.X:A.Y>B.Y;});if(Sizes.Num()>16)Sizes.SetNum(16);TArray<FString> Named;for(auto& S:Sizes)Named.Add(FString::Printf(TEXT("%d x %d"),S.X,S.Y));
  R.Add(SNew(SLitPick).Name(TEXT("Resolution")).Note(TEXT("Borderless always uses the full size of your screen.")).Options(Named).On(TAttribute<bool>::CreateLambda([]{auto D=Display();return D&&D->GetFullscreenMode()!=EWindowMode::WindowedFullscreen;})).Get([]{auto D=Display();return D?Sizes.IndexOfByKey(D->GetScreenResolution()):-1;}).Set([](int32 V){auto D=Display();if(D&&Sizes.IsValidIndex(V)){D->SetScreenResolution(Sizes[V]);D->ApplyResolutionSettings(false);D->SaveSettings();}}));
  R.Add(SNew(SLitToggle).Name(TEXT("VSync")).Note(TEXT("Stops the picture tearing, but adds a little delay to your aim.")).Get([]{return Prefs().VSync;}).Set([](bool V){Put([=]{Prefs().VSync=V;});}));
  static const int32 Limits[]={30,60,75,90,120,144,165,240,0};TArray<FString> Rates;for(int32 L:Limits)Rates.Add(L?FString::Printf(TEXT("%d FPS"),L):FString(TEXT("Unlimited")));
  R.Add(SNew(SLitPick).Name(TEXT("Frame limit")).Note(TEXT("A limit near what your PC can hold keeps the game smooth, cool and quiet.")).Options(Rates).Get([]{for(int32 i=0;i<9;i++)if(Limits[i]==Prefs().FrameLimit)return i;return -1;}).Set([](int32 V){Put([=]{Prefs().FrameLimit=Limits[FMath::Clamp(V,0,8)];});}));
  static const TCHAR* Notes[]={TEXT("Bright lights spread a soft glow."),TEXT("Distant scenery goes a little soft. Your gun and anything close stay sharp."),TEXT("Fast movement smears a little, like on film."),TEXT("Muted, filmic colors and contrast."),TEXT("A fine camera noise over the picture."),TEXT("The curved edges and tint of a body camera.")};
  for(int32 i=0;i<6;i++)R.Add(SNew(SLitToggle).Name(EffectName(i)).Note(Notes[i]).Get([W,i]{return W.IsValid()&&(W->PostEffects&(1<<i));}).Set([W,i](bool){if(auto Q=W.Get()){Q->PostEffects^=1<<i;Commit(Q);}}));break;}
 case 3:
  R.Add(SNew(SLitSlider).Name(TEXT("Master volume")).Note(TEXT("Everything you hear.")).Get(Pref(&FPrefs::Master)).Set(Store(&FPrefs::Master)).Show(Percent));
  R.Add(SNew(SLitSlider).Name(TEXT("Effects")).Note(TEXT("Guns, footsteps, the infected and menu sounds.")).Get(Pref(&FPrefs::Effects)).Set(Store(&FPrefs::Effects)).Show(Percent));
  R.Add(SNew(SLitSlider).Name(TEXT("Music and ambience")).Note(TEXT("The score and the low background tone of each district.")).Get(Own(&ARunner::MusicLevel)).Set(Keep(&ARunner::MusicLevel)).Show(Percent));
  R.Add(SNew(SLitSlider).Name(TEXT("Weather")).Note(TEXT("Rain, wind, thunder and other sounds of the place.")).Get(Own(&ARunner::RainLevel)).Set(Keep(&ARunner::RainLevel)).Show(Percent));break;
 default:
  R.Add(SNew(SLitSlider).Name(TEXT("Text size")).Note(TEXT("Size of descriptions and labels in the menus and during a match.")).Low(90).High(130).Step(10).Get(Pref(&FPrefs::TextSize)).Set([](int32 V){Put([=]{Prefs().TextSize=V;});UI()->Rebuild();}).Show(Percent));
  R.Add(SNew(SLitToggle).Name(TEXT("Subtitles")).Note(TEXT("Shows what is said in the campaign, with the name of who says it. The text size above applies to them.")).Get([]{return Prefs().Subtitles;}).Set([](bool V){Put([=]{Prefs().Subtitles=V;});}));
  R.Add(SNew(SLitPick).Name(TEXT("Colorblind colors")).Note(TEXT("Changes the colors for focus, ready and danger so they stay easy to tell apart.")).Options({TEXT("Off"),TEXT("Red and green"),TEXT("Blue and yellow")}).Get(Pref(&FPrefs::Colors)).Set([](int32 V){Put([=]{Prefs().Colors=V;});UI()->Rebuild();}));
  R.Add(SNew(SLitToggle).Name(TEXT("Reduced motion")).Note(TEXT("Stops drifting smoke, sparks, flicker and sliding panels in the menus, and calms the body camera.")).Get([]{return Prefs().Calm;}).Set([W](bool V){Put([=]{Prefs().Calm=V;});if(auto Q=W.Get()){Q->FullMotion=!V;Commit(Q);}UI()->Rebuild();}));
  R.Add(SNew(SLitToggle).Name(TEXT("Close stations when hit")).Note(TEXT("A blow closes the supply crate, station or menu you have open during a match. Off, you are warned and close it yourself.")).Get([]{return Prefs().AutoShut;}).Set([](bool V){Put([=]{Prefs().AutoShut=V;});}));
 }
 return R;
}
static TSharedRef<SWidget> SettingsPage(){
 static const TCHAR* Names[]={TEXT("GAMEPLAY"),TEXT("CONTROLS"),TEXT("GRAPHICS"),TEXT("AUDIO"),TEXT("ACCESSIBILITY"),TEXT("ACCOUNT")};const int32 Tab=UI()->Tab;
 auto Tabs=HB;for(int32 i=0;i<(Account().State==EAccount::Closed?5:6);i++)Tabs->AddSlot().AutoWidth().Padding(i?6:0,0,0,0)[Button(0,T(Names[i]),ELook::Tab,30,FMargin(18,10,18,13),[i]{UI()->Tab=i;if(auto P=Me())P->Menu=4;UI()->Rebuild();},true,FText_(),When([i]{return UI()->Tab==i;}))];
 const auto Rows=SettingRows(Tab);const bool Two=Rows.Num()>11;auto Left=VB,Right=VB;const int32 Half=(Rows.Num()+1)/2;
 for(int32 i=0;i<Rows.Num();i++)(Two&&i>=Half?Right:Left)->AddSlot().AutoHeight()[SNew(SBox).WidthOverride(Two?700:980)[Rows[i]]];
 auto Note=Text(Live([]{const auto H=UI()->Focus().Pin();return H?H->Note:FString();}),EFace::Body,23,FSlateColor(Soft()),0,Two?1400:560);
 auto Body=HB+HS[Tab==5?AccountPart():StaticCastSharedRef<SWidget>(Left)];if(Two)Body->AddSlot().AutoWidth().Padding(44,0,0,0)[Right];else Body->AddSlot().AutoWidth().Padding(60,14,0,0)[Note];
 auto O=SNew(SOverlay)+OS.HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(72,Playing()?70:156,0,0)[VB+VS.Padding(-18,0,0,20)[Tabs]+VS[Reveal(Body,0,FVector2D(-18,0))]+VS.Padding(20,18,0,0)[Two?Note:StaticCastSharedRef<SWidget>(SNew(SBox))]]
 +OS.HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(72,0,0,48)[HB
  +HS[Button(9,T(TEXT("DONE")),ELook::Primary,36,FMargin(48,11))]
  +HS.Padding(14,0)[Tab==5?StaticCastSharedRef<SWidget>(SNew(SBox)):Button(0,T(Tab==1?TEXT("RESET KEYS"):TEXT("RESET ALL")),ELook::Plain,28,FMargin(24,15),[Tab]{if(Tab!=1){ConfirmReset();return;}Prefs().ResetKeys();Prefs().Save();UI()->Rebuild();})]
  +HS.VAlign(VAlign_Center).Padding(14,0)[SNew(SBox).Visibility(Seen([]{return Playing();}))[Text(Live([]{return FString(Solo(Me())?TEXT("The game is paused."):TEXT("The match keeps running."));}),EFace::Bold,20,FSlateColor(Ember()))]]];
 if(!Playing())O->AddSlot()[TopBar()];return O;
}

// ---- during a match
// The survivor's own tablet. The picture is a render (Pipeline/Menus/tablet.py) with a hole of
// exactly this shape for the screen; everything on the screen is live.
static const FVector2D GlassAt(192,172),GlassSize(1536,864);
class SLitRise : public SCompoundWidget {
public:
 SLATE_BEGIN_ARGS(SLitRise){} SLATE_DEFAULT_SLOT(FArguments,Content) SLATE_END_ARGS()
 void Construct(const FArguments& A){ChildSlot[A._Content.Widget];SetVisibility(EVisibility::SelfHitTestInvisible);SetRenderTransformPivot(FVector2D(.38,1.1));if(Calm())return;if(auto U=UI())Age=-U->Wait;Place(0);RegisterActiveTimer(0,FWidgetActiveTimerDelegate::CreateSP(this,&SLitRise::Step));}
private:
 float Age=0;
 // Up out of a pocket low on the left, in the hand that let go of the gun, turning level, with a small settle at the end.
 void Place(float K){const float E=1-FMath::Pow(1-K,3.4f),Over=FMath::Sin(K*PI)*K*.05f,Off=1-E-Over;SetRenderTransform(FSlateRenderTransform(FQuat2f(FMath::DegreesToRadians(-19*Off)),FVector2f(-300*Off,1240*Off)));}
 EActiveTimerReturnType Step(double,float D){Age+=FMath::Min(D,.05f);const float K=FMath::Clamp(Age/.46f,0.f,1.f);Place(K);return K<1?EActiveTimerReturnType::Continue:EActiveTimerReturnType::Stop;}
};
// Follows a function of time, for the things held in front of the camera.
class SLitCarry : public SCompoundWidget {
public:
 using FPlace=TFunction<FSlateRenderTransform()>;
 SLATE_BEGIN_ARGS(SLitCarry){} SLATE_ARGUMENT(FPlace,Place) SLATE_DEFAULT_SLOT(FArguments,Content) SLATE_END_ARGS()
 void Construct(const FArguments& A){Place=A._Place;ChildSlot[A._Content.Widget];SetVisibility(EVisibility::SelfHitTestInvisible);SetRenderTransformPivot(FVector2D(.5,.56));SetRenderTransform(Place());RegisterActiveTimer(0,FWidgetActiveTimerDelegate::CreateSP(this,&SLitCarry::Step));}
private:
 EActiveTimerReturnType Step(double,float){SetRenderTransform(Place());return EActiveTimerReturnType::Continue;}
 FPlace Place;
};
static float Tossed(){auto U=UI();return U?U->Toss:-1;}
static float Part01(float X,float A,float B){X=FMath::Clamp((X-A)/(B-A),0.f,1.f);return X*X*(3-2*X);}
static FSlateRenderTransform Pose(float Size,float Degrees,FVector2f At){return FSlateRenderTransform(FScale2f(Size)).Concatenate(FSlateRenderTransform(FQuat2f(FMath::DegreesToRadians(Degrees)))).Concatenate(FSlateRenderTransform(At));}
// Breathing while it is held. Then he backs it away from his face, punches it, winds up and throws it out ahead of
// him; from there it is a real thing in the street (AField::Fling). Hand: the glove, which stays with the arm.
static FSlateRenderTransform HoldCase(float X,bool Hand=false){
 if(Calm())return FSlateRenderTransform();
 const float C=float(FMath::Fmod(Now(),3600.));FVector2f At(FMath::Sin(C*.9f)*2.6f,FMath::Sin(C*1.7f)*3.4f);float Size=1.007f,Turn=0; // a touch large, so the gloves always reach past the edges of the screen
 if(X>=0){
  const float Away=Part01(X,0,.26f);Size-=.2f*Away;At+=FVector2f(0,44)*Away;Turn-=1.8f*Away;
  const float U=X-ULitUI::Smash;if(U>=0){const float K=FMath::Exp(-9*U)*FMath::Cos(U*38);At+=FVector2f(-26,38)*K;Turn-=2.6f*K;Size-=.055f*K;}
  const float Back=Part01(X,.6f,.72f);At+=FVector2f(60,90)*Back;Turn+=7*Back;Size+=.12f*Back;
  const float Go=FMath::Square(FMath::Clamp((X-.72f)/(ULitUI::LetGo-.72f),0.f,1.f));At+=FVector2f(-150,-250)*Go;Turn-=58*Go;Size=FMath::Lerp(Size,Hand?.7f:.27f,Go);
  if(!Hand&&X>=ULitUI::LetGo)At.X+=9000;
 }
 return Pose(Size,Turn,At);
}
// Where the fist lands, on the screen of the tablet.
static const FVector2D PunchAt(768,408);
struct FCracks {TArray<TArray<FVector2f>> Lines;TArray<float> Weight;};
static const FCracks& Cracks(){
 static const FCracks Made=[]{
  FCracks C;FRandomStream R(7031);constexpr int32 Rays=19,Knots=7;const FVector2f Mid(PunchAt);TArray<FVector2f> Ray[Rays];
  for(int32 i=0;i<Rays;i++){
   float A=(i+R.FRandRange(-.32f,.32f))*2*PI/Rays,Out=0;FVector2f P=Mid;Ray[i].Add(P);
   for(int32 k=0;k<Knots;k++){Out=18*FMath::Pow(1.95f,k)*R.FRandRange(.85f,1.15f);A+=R.FRandRange(-.07f,.07f);P=Mid+FVector2f(FMath::Cos(A),FMath::Sin(A))*Out;Ray[i].Add(P);}
   C.Lines.Add(Ray[i]);C.Weight.Add(R.FRandRange(1.4f,3.2f));
   if(R.FRand()<.6f){const FVector2f From=Ray[i][5];const float B=A+R.FRandRange(-.7f,.7f);C.Lines.Add({From,From+FVector2f(FMath::Cos(B),FMath::Sin(B))*R.FRandRange(120.f,420.f)});C.Weight.Add(1.2f);}
  }
  for(int32 k=1;k<Knots-1;k++)for(int32 i=0;i<Rays;i++)if(R.FRand()<(k<4?.86f:.5f)){C.Lines.Add({Ray[i][k],(Ray[i][k]+Ray[(i+1)%Rays][k])*.5f+(Mid-Ray[i][k])*R.FRandRange(0.f,.1f),Ray[(i+1)%Rays][k]});C.Weight.Add(k<3?2.2f:1.3f);}
  return C;
 }();
 return Made;
}
static void DrawBroken(const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
 const float U=Tossed()-ULitUI::Smash;if(Tossed()<0||U<0)return;const FVector2D S(G.GetLocalSize());const auto& B=Brush();
 // The picture jumps, comes back torn, and dies.
 const float Dead=U<.05f?.25f:U<.09f?.95f:U<.13f?.35f:U<.18f?.97f:U<.21f?.6f:.985f;
 Box(O,L,G,B.White,FVector2D::ZeroVector,S,Fade(FLinearColor(.0012f,.0016f,.002f),Dead*A));
 if(U<.24f){FRandomStream R(int32(U*45)+3);for(int32 i=0;i<9;i++){const float H=R.FRandRange(3.f,34.f);Box(O,L+1,G,B.White,FVector2D(R.FRandRange(-200.f,500.f),R.FRand()*S.Y),FVector2D(R.FRandRange(400.f,1500.f),H),Fade(i%3?Teal():FLinearColor::White,R.FRandRange(.05f,.4f)*A));}}
 const auto& C=Cracks();const float Reach=FMath::Clamp(U/.05f,0.f,1.f);const FVector2f Mid(PunchAt);
 for(int32 i=0;i<C.Lines.Num();i++){
  TArray<FVector2f> P=C.Lines[i];if(Reach<1)for(auto& Q:P)Q=Mid+(Q-Mid)*Reach;TArray<FVector2f> Low=P;for(auto& Q:Low)Q+=FVector2f(1.6f,2.2f);
  FSlateDrawElement::MakeLines(O,L+2,G.ToPaintGeometry(),MoveTemp(Low),ESlateDrawEffect::None,FLinearColor(0,0,0,.8f*A),true,C.Weight[i]+1.4f);
  FSlateDrawElement::MakeLines(O,L+3,G.ToPaintGeometry(),MoveTemp(P),ESlateDrawEffect::None,FLinearColor(.62f,.74f,.78f,.72f*A),true,C.Weight[i]);
 }
 Box(O,L+4,G,B.Round,PunchAt-FVector2D(95,95),FVector2D(190,190),FLinearColor(.75f,.85f,.88f,.34f*A));
 if(U<.12f)Box(O,L+4,G,B.Round,PunchAt-FVector2D(620,620),FVector2D(1240,1240),FLinearColor(.7f,.95f,1.f,.8f*(1-U/.12f)*A));
}
// The fist, and the glass it knocks loose. Not part of the tablet, so neither follows its swing.
static void DrawPunch(const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
 if(Tossed()<0)return;const float U=Tossed()-ULitUI::Smash,X=U+.3f;const FVector2D Mid(960,605),Hit=Mid+(PunchAt+GlassAt-Mid)*.8+FVector2D(0,44); // the tablet is an arm's length off by now
 
 if(const auto Fist=Picture(TEXT("UI/tablet_fist.png")))if(X>.05f&&X<.62f){
  const FVector2D Low(1950,1750),Cocked(1560,960);const float Wind=Part01(X,.05f,.2f),Drive=FMath::Pow(FMath::Clamp((X-.2f)/.1f,0.f,1.f),1.8f),Home=Part01(X,.38f,.6f);
  FVector2D At=FMath::Lerp(FMath::Lerp(Low,Cocked,double(Wind)),Hit,double(Drive));float Size=FMath::Lerp(1.95f,1.15f,Drive);
  if(U>0)At+=FVector2D(-10,16)*FMath::Exp(-16*U)*FMath::Cos(U*46);At=FMath::Lerp(At,Low,double(Home));Size=FMath::Lerp(Size,1.7f,Home);
  Box(O,L+1,G,Fist,At-FVector2D(420,380)*Size,FVector2D(1000,1000)*Size,Fade(FLinearColor::White,A));
 }
 if(U<0)return;FRandomStream R(911);
 for(int32 i=0;i<46;i++){
  const float Way=R.FRandRange(0.f,2*PI),Speed=R.FRandRange(260.f,1500.f),Long=R.FRandRange(9.f,46.f),Thin=Long*R.FRandRange(.25f,.7f),Spin=R.FRandRange(-14.f,14.f),Life=R.FRandRange(.4f,.9f),Tone=R.FRandRange(.25f,.9f);if(U>Life)continue;
  const FVector2f At=FVector2f(Hit)+FVector2f(FMath::Cos(Way)*Speed*U,FMath::Sin(Way)*Speed*U-260*U+1500*U*U);const float Grow=1+1.1f*U,Glint=.55f+.45f*FMath::Sin(U*Spin*2+i);
  FSlateDrawElement::MakeRotatedBox(O,L+2,G.ToPaintGeometry(FVector2f(Long,Thin)*Grow,FSlateLayoutTransform(At-FVector2f(Long,Thin)*.5f*Grow)),Brush().White,ESlateDrawEffect::None,Way+Spin*U,TOptional<FVector2f>(),FSlateDrawElement::RelativeToElement,FLinearColor(.45f*Tone,.6f*Tone,.66f*Tone,(.35f+.6f*Glint)*(1-FMath::Square(U/Life))*A));
 }
}
static float Later(){auto U=UI();return U?U->Wait:0;} // the tablet starts up out of the pocket this long after the key
TSharedRef<SWidget> Tablet(TSharedRef<SWidget> Page_,bool Fresh){
 if(Fresh)if(auto U=UI())if(U->Wait<=0)U->Sound(TEXT("MenuSelect"),1.2f,.7f);
 const auto Awake=[Fresh]{return !Fresh||Calm()||Tossed()>=0?1.f:FMath::Clamp((Since()-Later()-.34f)/.22f,0.f,1.f);};
 auto Glass=SNew(SOverlay)
  +OS[SNew(SLitDraw).Paint([](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
   const FVector2D S(G.GetLocalSize());const auto& B=Brush();Box(O,L,G,B.White,FVector2D::ZeroVector,S,Fade(FLinearColor(.0026f,.0042f,.0048f),A));
   for(int32 i=1;i<24;i++)Box(O,L+1,G,B.White,FVector2D(i*80,0),FVector2D(1,S.Y),Fade(Teal(),.022f*A));for(int32 i=1;i<14;i++)Box(O,L+1,G,B.White,FVector2D(0,i*80),FVector2D(S.X,1),Fade(Teal(),.022f*A));
   Box(O,L+1,G,B.FadeUp,FVector2D(0,S.Y-360),FVector2D(S.X,360),Fade(Teal(),.045f*A));
   if(!Calm()){const double Y=FMath::Fmod(Now()*70,S.Y+300)-300;Box(O,L+2,G,B.FadeUp,FVector2D(0,Y),FVector2D(S.X,300),Fade(Teal(),.018f*A));}})]
  +OS[Page_]
  // The strip along the top of the screen.
  +OS.VAlign(VAlign_Top)[SNew(SLitDraw).Size(FVector2D(1920,46)).Paint([](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
   const auto P=Me();const auto S=Field();if(!P||!S)return;const auto F=Font(EFace::Bold,19,60);const double W=G.GetLocalSize().X;Box(O,L,G,Brush().White,FVector2D::ZeroVector,FVector2D(W,46),Fade(FLinearColor(.001f,.002f,.0024f),.9f*A));Box(O,L+1,G,Brush().White,FVector2D(0,45),FVector2D(W,1),Fade(Teal(),.35f*A));
   Write(O,L+1,G,TEXT("FIELD UNIT 07"),F,FVector2D(72,12),Fade(Soft(),A));const FString Mid=MapName(S->District)+TEXT("   /   ")+PlaceName(P);const FVector2D M=Measure(Mid,F);Write(O,L+1,G,Mid,F,FVector2D((W-M.X)*.5,12),Fade(Teal(),A));
   // It runs off the panel on top, slowly, even at night.
   const FString Sun=TEXT("SOLAR  41%");const FVector2D N=Measure(Sun,F);Write(O,L+1,G,Sun,F,FVector2D(W-150-N.X,12),Fade(Soft(),A));const int32 Lit_=2+(Calm()?0:int32(FMath::Fmod(Now()*1.4,3.)));
   Box(O,L+1,G,Brush().White,FVector2D(W-132,13),FVector2D(56,20),Fade(Soft(),.35f*A));Box(O,L+1,G,Brush().White,FVector2D(W-76,18),FVector2D(4,10),Fade(Soft(),.35f*A));for(int32 i=0;i<5;i++)Box(O,L+2,G,Brush().White,FVector2D(W-129+i*10.4,16),FVector2D(8,14),Fade(i<2?Teal():Mix(Teal(),FLinearColor::White,.3f),(i<Lit_?.95f:.12f)*A));})]
  // A little of the night sky in the glass, over everything.
  +OS[SNew(SLitDraw).Paint([](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){const FVector2D S(G.GetLocalSize());Box(O,L,G,Brush().FadeDown,FVector2D::ZeroVector,FVector2D(S.X,S.Y*.42),Fade(FLinearColor(.6f,.75f,.9f),.028f*A));Box(O,L,G,Brush().Grime,FVector2D::ZeroVector,S,Fade(FLinearColor(.7f,.75f,.75f),.03f*A));Box(O,L+1,G,Brush().Vignette,FVector2D::ZeroVector,S,Fade(FLinearColor::Black,.35f*A));})];
 const auto Frame=Picture(TEXT("UI/tablet.png"));
 auto Unit=SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
  +OS.Padding(FMargin(GlassAt.X,GlassAt.Y,1920-GlassAt.X-GlassSize.X,1080-GlassAt.Y-GlassSize.Y))[SNew(SBox).Clipping(EWidgetClipping::ClipToBounds)[SNew(SOverlay)
   +OS[SNew(SImage).Image(Brush().White).ColorAndOpacity(FLinearColor(.002f,.002f,.002f))]
   +OS[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBrush")).Padding(0).ColorAndOpacity_Lambda([Awake]{return FLinearColor(1,1,1,Awake());})[SNew(SDPIScaler).DPIScale(float(GlassSize.X/1920))[Glass]]]
   +OS[SNew(SLitDraw).Paint(&DrawBroken)]]]
  +OS.Padding(0,0,0,-180)[SNew(SLitPicture).Image(Frame).Cover(false)];
 // Two small lights on the case.
 Unit->AddSlot()[SNew(SLitDraw).Paint([](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){const float K=Calm()?1.f:.6f+.4f*FMath::Sin(float(FMath::Fmod(Now(),600.))*2.2f);if(Tossed()>ULitUI::Smash+.1f)return;const FLinearColor C=Solo(Me())?Teal():Ember();Box(O,L,G,Brush().Round,FVector2D(1690,146),FVector2D(26,26),Fade(C,.55f*K*A));Box(O,L+1,G,Brush().Round,FVector2D(1698,154),FVector2D(10,10),Fade(Mix(C,FLinearColor::White,.4f),A));})];
 // Both gloves are on it. The left one let go of the gun and drew it from the pocket, so it rides along, and is
 // the one that throws it away; the right one puts the gun down and comes up to meet it.
 const auto Glove=[](const TCHAR* File)->TSharedRef<SWidget>{return SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)+OS.Padding(0,0,0,-180)[SNew(SLitPicture).Image(Picture(File)).Cover(false)];};
 auto Carried=SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
  +OS[SNew(SLitCarry).Place([]{return HoldCase(Tossed());})[Unit]]
  +OS[SNew(SLitCarry).Place([]{
   const float X=Tossed();if(X>ULitUI::LetGo)return HoldCase(ULitUI::LetGo,true).Concatenate(FSlateRenderTransform(FVector2f(-700,1500)*Part01(X,ULitUI::LetGo+.02f,ULitUI::LetGo+.3f)));return HoldCase(X,true);})[Glove(TEXT("UI/tablet_left.png"))]];
 TSharedRef<SWidget> Raised=Fresh?StaticCastSharedRef<SWidget>(SNew(SLitRise)[Carried]):StaticCastSharedRef<SWidget>(Carried);
 auto Up=SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
  +OS[Raised]
  +OS[SNew(SLitCarry).Place([Fresh]{
   const float X=Tossed();if(X>=0)return HoldCase(FMath::Min(X,ULitUI::Smash),true).Concatenate(FSlateRenderTransform(FVector2f(420,900)*Part01(X,.14f,.31f)));
   const float Come=!Fresh||Calm()?0.f:1-Part01(Since()-Later(),.24f,.5f);return HoldCase(X,true).Concatenate(FSlateRenderTransform(FVector2f(420,820)*Come));})[Glove(TEXT("UI/tablet_right.png"))]]
  +OS[SNew(SLitDraw).Paint(&DrawPunch)];
 const auto Dark=[Fresh]{if(Tossed()>=0)return 1-Part01(Tossed(),ULitUI::Smash,.84f);return !Fresh||Calm()?1.f:FMath::Clamp((Since()-Later()*.6f)/.34f,0.f,1.f);};
 return SNew(SOverlay)
  +OS[SNew(SBorder).BorderImage(Brush().White).BorderBackgroundColor(TAttribute<FSlateColor>::CreateLambda([Dark]{return FSlateColor(Fade(Ink(),.46f*Dark()));})).OnMouseButtonDown_Lambda([](const FGeometry&,const FPointerEvent&){return FReply::Handled();})]
  +OS[SNew(SBackgroundBlur).Visibility(EVisibility::HitTestInvisible).BlurStrength_Lambda([Dark]{return 7*Dark();})]
  +OS[SNew(SImage).Image(Brush().Vignette).ColorAndOpacity_Lambda([Dark]{return FLinearColor(0,0,0,.7f*Dark());}).Visibility(EVisibility::HitTestInvisible)]
  +OS[Up];
}
// The whole district with its areas named, north at the top.
static void DrawChart(const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
 FSheetView V;const FVector2D S(G.GetLocalSize());const auto& B=Brush();Box(O,L,G,B.White,FVector2D::ZeroVector,S,Fade(FLinearColor(.002f,.003f,.0036f),.9f*A));
 if(!MapSheet(Me(),V)){const auto F=Font(EFace::Bold,20,60);const FString W=TEXT("DRAWING THE MAP");Write(O,L+1,G,W,F,(S-Measure(W,F))*.5,Fade(Dim(),A));return;}
 static FSlateBrush Paper;Paper.SetResourceObject(V.Picture);Paper.ImageSize=S;Paper.DrawAs=ESlateBrushDrawType::Image;Box(O,L+1,G,&Paper,FVector2D::ZeroVector,S,Fade(FLinearColor::White,A));
 TArray<FBox2D> Taken;const auto Free=[&](const FBox2D& X){for(auto& T:Taken)if(T.Intersect(X))return false;return X.Min.X>4&&X.Min.Y>4&&X.Max.X<S.X-4&&X.Max.Y<S.Y-4;};
 const auto Tag=[&](const FString& N,FVector2D At,float Size,FLinearColor C,bool Always){const auto F=Font(EFace::Bold,Size,30);const FVector2D M=Measure(N,F);At-=M*.5;At.X=FMath::Clamp(At.X,6.,FMath::Max(6.,S.X-M.X-6));const FBox2D X(At-FVector2D(3,0),At+M+FVector2D(3,0));if(!Always&&!Free(X))return;Taken.Add(X);Box(O,L+3,G,B.White,X.Min,X.GetSize(),Fade(FLinearColor(.002f,.003f,.004f),.72f*A));Write(O,L+4,G,N,F,At,Fade(C,A));};
 for(const auto& M:V.Marks){const FVector2D At=M.At*S;const int32 K=int32(M.Kind);const FLinearColor C=K==0?Ember():K==1?Teal():K==2?Dim():K==3?Red():K==5?Cream():Teal();Box(O,L+2,G,B.Dot,At-FVector2D(12,12),FVector2D(24,24),Fade(C,A));Tag(M.Name,At+FVector2D(0,22),17,C,true);}
 const FVector2D Me_=V.Here*S;Taken.Add(FBox2D(Me_-FVector2D(18,18),Me_+FVector2D(18,18)));
 for(const auto& N:V.Names)Tag(N.Name,N.At*S,17,Cream(),false);
 const float Beat=Calm()?.4f:float(FMath::Fmod(Now()*.7,1.));Box(O,L+4,G,B.Hair,Me_-FVector2D(46,46)*(.4+Beat),FVector2D(92,92)*(.4+Beat),Fade(FLinearColor::White,.8f*(1-Beat)*A));
 FSlateDrawElement::MakeRotatedBox(O,L+5,G.ToPaintGeometry(FVector2f(34,34),FSlateLayoutTransform(FVector2f(Me_-FVector2D(17,17)))),B.Arrow,ESlateDrawEffect::None,FMath::DegreesToRadians(V.Yaw),TOptional<FVector2f>(),FSlateDrawElement::RelativeToElement,Fade(FLinearColor::White,A));
 Box(O,L+5,G,B.Frame,FVector2D::ZeroVector,S,Fade(Teal(),.5f*A));const auto F=Font(EFace::Head,26);Box(O,L+5,G,B.Arrow,FVector2D(S.X-42,16),FVector2D(20,20),Fade(Ember(),A));Write(O,L+5,G,TEXT("N"),F,FVector2D(S.X-38,34),Fade(Ember(),A));
}
static float Rise(float Start,float Length=.8f){if(Calm())return 1;const float K=FMath::Clamp((Since()-Start)/Length,0.f,1.f);return 1-FMath::Pow(1-K,3.f);}
#include "FeatScreens.inl"
#include "CareerScreens.inl"
#include "StatsScreen.inl"
#include "SurvivorScreen.inl"
#include "AccountScreens.inl"
#include "StoryScreens.inl"
static TSharedRef<SWidget> PausePage(){
 if(ACampaign::Of(Me()))return TalePause();
 const auto Half=[](TSharedRef<SWidget> B){return SNew(SBox).WidthOverride(255)[B];};
 const auto Stat=[](const TCHAR* Name,TFunction<FString()> V,TFunction<FLinearColor()> C){return SNew(SBox).WidthOverride(168)[VB+VS[Label(Name)]+VS[Text(Live(V),EFace::Head,40,Hue(C))]];};const auto Plain=[]{return Cream();};
 return SNew(SOverlay)+OS.HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(84,46,0,0)[VB
  +VS[Text(Live([]{return FString(Solo(Me())?TEXT("PAUSED"):TEXT("STILL OUT THERE"));}),EFace::Head,86,FSlateColor(Cream()),20)]
  +VS.Padding(0,0,0,22)[Text(Live([]{return FString(Solo(Me())?TEXT("Everything has stopped. Take your time."):TEXT("The match keeps running. Stay close to cover."));}),EFace::Bold,22,Hue([]{return Solo(Me())?Teal():Ember();}))]
  +VS.Padding(0,0,0,26)[HB
   +HS[Stat(TEXT("WAVE"),[]{const auto S=Field();return S->Phase==2?FString(TEXT("OUT")):FString::FromInt(FMath::Max(1,S->Phase==0?S->Wave+1:S->Wave));},Plain)]
   +HS[Stat(TEXT("HEALTH"),[]{return FString::FromInt(FMath::Max(0,Me()->Life));},[]{const auto P=Me();return P&&P->Life<35?Red():Cream();})]
   +HS[Stat(TEXT("CASH"),[]{return TEXT("$")+Number(Me()->Cash);},[]{return Teal();})]]
  +VS.Padding(0,0,0,24)[Text(Live([]{const auto S=Field();return S->Transit?LineNews(Me()):S->Phase==1?FString::Printf(TEXT("%d infected left"),S->HordeRemaining):FString::Printf(TEXT("%s in %d s"),S->Phase==2?TEXT("Last chance to leave"):TEXT("Next wave"),FMath::CeilToInt(S->Clock));}),EFace::Body,24,FSlateColor(Soft()))]
  +VS[SNew(SBox).WidthOverride(520)[Button(9,T(TEXT("RESUME")),ELook::Primary,48,FMargin(26,13))]]
  +VS.Padding(0,12,0,0)[HB+HS[Half(Button(8,T(TEXT("SETTINGS")),ELook::Plain,30,FMargin(22,14)))]+HS.Padding(10,0,0,0)[Half(Button(0,T(TEXT("ACHIEVEMENTS")),ELook::Plain,30,FMargin(22,14),[]{Turn(11);}))]]
  +VS.Padding(0,9,0,0)[HB+HS[Half(Button(75,T(TEXT("HOW TO PLAY")),ELook::Plain,30,FMargin(22,14)))]+HS.Padding(10,0,0,0)[Half(Button(10,Live([]{return FString(Me()->Invite.IsEmpty()?TEXT("CONTROLS"):TEXT("COPY INVITE"));}),ELook::Plain,30,FMargin(22,14)))]]
  +VS.Padding(0,9,0,0)[HB+HS[Half(HB+SHorizontalBox::Slot().FillWidth(1.2f)[Button(0,T(TEXT("CAREER")),ELook::Plain,30,FMargin(18,14),[]{Turn(12);})]+SHorizontalBox::Slot().FillWidth(1).Padding(8,0,0,0)[Button(0,T(TEXT("STATS")),ELook::Plain,30,FMargin(18,14),[]{Turn(14);})])]+HS.Padding(10,0,0,0)[Half(Button(20,T(TEXT("LEAVE MATCH")),ELook::Danger,30,FMargin(22,14)))]]
  +VS.Padding(0,24,0,0)[SNew(SLitDraw).Size(FVector2D(520,216)).Paint([](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){DrawRuns(G,O,L,A);})]]
 +OS.HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0,46,84,0)[SNew(SBox).WidthOverride(940).HeightOverride(940)[SNew(SLitDraw).Paint([](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){DrawChart(G,O,L,A);})]]
 +OS[Notice()];
}
static bool GunCard(int32 i){return i>=1&&i<=3||i>=16&&i<20;}
// ---- the two questions of the long night. They take the place of the crate's page and are answered with the mouse, the keys 1 to 3 or a gamepad.
static TSharedRef<SWidget> Question(FText_ Title,FText_ Line,FText_ Clock,TSharedRef<SWidget> Cards,FText_ Foot){
 return SNew(SOverlay)+OS.HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0,0,0,70)[Reveal(VB
  +VS.HAlign(HAlign_Center)[Text(Title,EFace::Head,58,FSlateColor(Cream()),20)]+VS.HAlign(HAlign_Center).Padding(0,0,0,4)[Text(Line,EFace::Bold,21,FSlateColor(Soft()))]+VS.HAlign(HAlign_Center).Padding(0,0,0,14)[Text(Clock,EFace::Head,34,FSlateColor(Ember()))]
  +VS.HAlign(HAlign_Center)[Cards]+VS.HAlign(HAlign_Center).Padding(0,14,0,0)[Text(Foot,EFace::Bold,18,FSlateColor(Soft()))],0,FVector2D(0,40))];
}
static TSharedRef<SWidget> AnswerCard(const FString& Name,const FString& Line,const FString& Tag,const TCHAR* Sign,int32 Key,int32 Code,float Wide){
 auto Hot=SNew(SLitHot).Look(ELook::Card).Press([Code]{if(Me())Me()->Use(Code,FRotator::ZeroRotator);});
 Hot->SetContentHere(SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
  +OS.HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(16,16)[Prompt(FString::FromInt(Key),FString(),22)]+OS.HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(20,20)[Text(T(Tag),EFace::Bold,17,FSlateColor(Teal()),40)]
  +OS.HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0,44,0,0)[Image(Icon(Sign),FVector2D(76,76),FSlateColor(Cream()))]
  +OS.VAlign(VAlign_Top).Padding(24,136,24,12)[VB+VS.HAlign(HAlign_Center)[Text(T(Name),EFace::Head,40,FSlateColor(Ember()),20)]+VS.HAlign(HAlign_Center).Padding(0,6,0,0)[Text(T(Line),EFace::Body,20,FSlateColor(Cream()),0,Wide-60,ETextJustify::Center)]]);
 return SNew(SBox).WidthOverride(Wide).HeightOverride(292)[SNew(SOverlay)+OS[SNew(SImage).Image(Brush().White).ColorAndOpacity(Fade(Ink(),.78f))]+OS[Hot]];
}
static TSharedRef<SWidget> BoonPage(){
 static const TCHAR* Signs[]={TEXT("heal"),TEXT("skull"),TEXT("feet"),TEXT("medic"),TEXT("damage"),TEXT("scavenger"),TEXT("hands"),TEXT("armor"),TEXT("arc"),TEXT("crown"),TEXT("core"),TEXT("player")};auto Row=HB;const auto Cards=BoonCards(Me());
 for(int32 k=0;k<Cards.Num();k++)Row->AddSlot().AutoWidth().Padding(k?16:0,0,0,0)[AnswerCard(Cards[k].Name,Cards[k].Line,Cards[k].Held?FString::Printf(TEXT("RANK %d OF 3"),Cards[k].Held+1):FString(TEXT("NEW")),Signs[FMath::Clamp(Cards[k].Boon,0,11)],k+1,200+k,410)];
 const FString Held=BoonsHeld(Me());return Question(T(TEXT("CHOOSE A BOON")),T(TEXT("It is yours until the night ends. The train does not wait for an answer.")),Live([]{return FString::Printf(TEXT("%d s, then chance decides"),FMath::CeilToInt(BoonLeft(Me())));}),Row,T(Held.IsEmpty()?FString(TEXT("You have none yet.")):TEXT("You have:  ")+Held));
}
static TSharedRef<SWidget> EndPage(){
 auto Row=HB;Row->AddSlot().AutoWidth()[AnswerCard(TEXT("GO HOME"),TEXT("The night ends here, as a win."),FString(),TEXT("check"),1,205,480)];
 Row->AddSlot().AutoWidth().Padding(16,0,0,0)[AnswerCard(TEXT("RIDE ON"),TEXT("Keep everything and go round again. Kills pay 25% more, and it gets worse every lap."),FString(),TEXT("train"),2,206,480)];
 return Question(T(TEXT("THE LINE IS YOURS")),T(TEXT("You rode it to the end and back. Most votes decide, and a tie goes home. The win counts either way.")),Live([]{return FString::Printf(TEXT("%d s"),FMath::CeilToInt(Field()->JobLeft));}),Row,Live([]{return Field()->JobNeed>1?FString::Printf(TEXT("%d of %d want to ride on"),Field()->JobDone,Field()->JobNeed):FString();}));
}
static TSharedRef<SWidget> DealCard(int32 i,int32 Key){ // Key: the number that buys it, or 0
 const bool Big=GunCard(i),Pistol=i>=20&&i<24;const FVector2D Size(Big?430:316,Big?228:190);const auto D=[i]{const auto P=Me();return P?Deal(P,i):FDeal();};const auto Can=[D]{const FDeal X=D();return X.Open&&Me()->Cash>=X.Price;};
 auto Hot=SNew(SLitHot).Look(ELook::Plain).Id(i<7?i+1:200+i).On(When(Can));const TWeakPtr<SLitHot> Weak=Hot;
 static const int32 Slots[]={0,3,5,4},Again[]={2,3,5,4};const int32 Shape=Pistol?2:!Big?0:i>=16?Again[i-16]:Slots[i];static const TCHAR* Icons[]={TEXT("heal"),TEXT(""),TEXT(""),TEXT(""),TEXT("damage"),TEXT("hands"),TEXT("armor"),TEXT("feet"),TEXT("wind"),TEXT("medic"),TEXT("scavenger"),TEXT("pockets"),TEXT("sear"),TEXT("fire"),TEXT("core"),TEXT("arc"),TEXT(""),TEXT(""),TEXT(""),TEXT(""),TEXT(""),TEXT(""),TEXT(""),TEXT(""),TEXT("fire"),TEXT("arc"),TEXT("snow"),TEXT("sear"),TEXT("pockets")};
 TSharedRef<SWidget> Art=Big||Pistol?StaticCastSharedRef<SWidget>(SNew(SBox).WidthOverride(Big?300:170).HeightOverride(Big?118:72)[SNew(SLitPicture).Cover(false).Image(Picture(FString::Printf(TEXT("UI/Icons/gun%d.png"),Shape))).Tint(TAttribute<FLinearColor>::CreateLambda([D,Can]{return Me()&&Can()?FLinearColor(1,.95f,.86f,1):FLinearColor(.5f,.48f,.44f,.75f);}))])
  :Image(Icon(Icons[i]),FVector2D(60,60),Hue([Can]{return Me()&&Can()?Cream():Dim();}));
 Hot->SetContentHere(SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
  +OS.HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(14,14)[Key?Prompt(FString::FromInt(Key),FString(),21):StaticCastSharedRef<SWidget>(SNew(SBox))]
  +OS.HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(18,16)[HB.Visibility(Seen([D]{return D().Owned;}))+HS.VAlign(VAlign_Center).Padding(0,0,7,0)[Image(Icon(TEXT("check")),FVector2D(16,16),Hue([D]{return D().Late?FLinearColor::Transparent:Teal();}))]+HS[Text(Live([D]{return D().Tag;}),EFace::Bold,17,Hue([D]{const FDeal X=D();return X.Late?X.Open?Ember():Dim():Teal();}),40)]]
  +OS.HAlign(Big?HAlign_Center:HAlign_Right).VAlign(VAlign_Top).Padding(Big?FMargin(50,30,10,0):FMargin(0,46,24,0))[Art]
  +OS.VAlign(VAlign_Bottom).Padding(20,0,20,14)[VB
   +VS[Text(Live([D]{return D().Name.ToUpper();}),EFace::Head,Big?32:28,Hue([D]{return Me()&&D().Open?Cream():Dim();}),15)]
   +VS[HB+SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Bottom).Padding(0,0,0,4)[Text(Live([D]{return D().Note;}),EFace::Body,17,FSlateColor(Soft()))]
    +HS.Padding(10,0,0,0)[Text(Live([D]{const FDeal X=D();if(!X.Open)return FString();const int32 Short=X.Price-Me()->Cash;return Short>0?FString::Printf(TEXT("NEED $%s"),*Number(Short)):X.Price?TEXT("$")+Number(X.Price):FString(TEXT("TAKE IT"));}),EFace::Head,30,Hue([Can]{return Me()&&Can()?Ember():Dim();}))]]]);
 return SNew(SBox).WidthOverride(Size.X).HeightOverride(Size.Y)[SNew(SOverlay)+OS[SNew(SImage).Image(Brush().White).ColorAndOpacity(Fade(Ink(),.62f))]+OS[Hot]];
}
static TSharedRef<SWidget> CratePage(){
 if(const int32 Ask=Asked(Me())){ShelfShown()=Shelf(Me(),UI()->Tab);return Ask==1?BoonPage():EndPage();}
 const int32 Page=UI()->Tab;const bool More=Page==1,Line=LineOf(Me()).On||ShopKind(Me())>=3;const TArray<int32> Stock=ShelfShown()=Shelf(Me(),Page);auto Goods=VB;int32 Rows=0;
 const auto Fill=[&](const TArray<int32>& Ids){if(!Ids.Num())return;auto Row=HB;int32 n=0;for(int32 i:Ids){const int32 At=Stock.Find(i);Row->AddSlot().AutoWidth().Padding(n++?12:0,0,0,0)[DealCard(i,At<9?At+1:0)];}Goods->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,Rows++?12:0,0,0)[Row];};
 if(!Line){if(More){Fill({7,8,9,10,11});Fill({12,13,14,15});}else{Fill({1,2,3});Fill({0,4,5,6});}}
 else{Fill(Stock.FilterByPredicate(GunCard));const TArray<int32> Rest=Stock.FilterByPredicate([](int32 i){return !GunCard(i);});const int32 Across=Rest.Num()>5?(Rest.Num()+1)/2:5;for(int32 i=0;i<Rest.Num();i+=Across)Fill(TArray<int32>(Rest.GetData()+i,FMath::Min(Across,Rest.Num()-i)));if(!Stock.Num())Goods->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,60)[Words(T(TEXT("Nothing of this kind at this stop.")),24)];}
 // On the line: what makes this stop worth its waves, and what waits at the others.
 auto Towns=HB;if(Line&&Page<2){int32 n=0;for(const auto& Q:OtherShelves(Me()))Towns->AddSlot().FillWidth(1).Padding(n++?12:0,0,0,0)[SNew(SOverlay)+OS[SNew(SImage).Image(Brush().Plate).ColorAndOpacity(Fade(Ink(),.72f))]
  +OS.Padding(18,9,14,10)[VB+VS[HB+HS[Text(T(Q.Town),EFace::Head,23,FSlateColor(Q.Next?Ember():Cream()),20)]+HS.VAlign(VAlign_Center).Padding(12,2,0,0)[Text(T(Q.Next?TEXT("NEXT STOP"):TEXT("")),EFace::Bold,15,FSlateColor(Ember()),50)]]+VS[Words(T(Q.Sells),17,520)]]];}
 const FString Special=Line&&Page<2&&ShopKind(Me())<3?OnlyHere(Me()):FString();
 // The suitcase: what came out of it, large, and what the chances are.
 if(Stock.Contains(28))Goods->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,16,0,0)[VB+VS.HAlign(HAlign_Center)[Text(Live([]{return LuckSays();}),EFace::Head,44,Hue([]{const int32 G=LuckGood();return LuckSpins()?Soft():G>1?Ember():G>0?Teal():Dim();}),15)]+VS.HAlign(HAlign_Center).Padding(0,4,0,0)[Text(T(LuckChances()),EFace::Body,17,FSlateColor(Soft()))]];
 const auto Leaf=[](int32 i,const TCHAR* Name){return Button(0,T(Name),ELook::Tab,26,FMargin(22,10),[i]{if(UI()->Tab!=i){UI()->Tab=i;UI()->Rebuild();}},true,FText_(),When([i]{return UI()->Tab==i;}));};
 auto Rare=HB;if(Shelf(Me(),2).Num())Rare->AddSlot().AutoWidth().Padding(10,0,0,0)[Leaf(2,ShopKind(Me())==4?TEXT("LOST LUGGAGE"):TEXT("SPECIAL ROUNDS AND LUGGAGE"))];
 return SNew(SOverlay)+OS.HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0,0,0,40)[Reveal(VB
  +VS.Padding(4,0,4,12)[HB+HS.VAlign(VAlign_Bottom)[VB+VS[Text(Live([]{const FLine L=LineOf(Me());return (L.On?StopName(L.Here)+TEXT("  /  "):FString())+(AtDepot(Me())?TEXT("SUPPLY DEPOT"):ShopKind(Me())==3?TEXT("ARMORY"):ShopKind(Me())==4?TEXT("CLINIC"):TEXT("SUPPLY CRATE"));}),EFace::Head,50,FSlateColor(Cream()),20)]+VS[Text(Live([]{const auto S=Field();return FString(AtDepot(Me())?TEXT("25% off, luggage aside.  "):ShopKind(Me())==4?TEXT("20% off, luggage aside.  "):ShopKind(Me())==3?TEXT("20% off everything.  "):TEXT(""))+(S->Transit?LineNews(Me()):S->Phase==1?FString::Printf(TEXT("Wave %d is still coming: %d left"),S->Wave,S->HordeRemaining):FString::Printf(TEXT("Next wave in %d s"),FMath::CeilToInt(S->Clock)));}),EFace::Bold,20,Hue([]{const auto S=Field();return S&&(S->Phase==1||LineOf(Me()).Cleared)?Ember():Soft();}))]+VS[SNew(SBox).Visibility(Special.IsEmpty()?EVisibility::Collapsed:EVisibility::HitTestInvisible)[Words(T(Special),20)]]]
   +SHorizontalBox::Slot().FillWidth(1)[SNew(SBox)]+HS.VAlign(VAlign_Bottom)[SNew(SOverlay)+OS[SNew(SImage).Image(Brush().Plate).ColorAndOpacity(Fade(Ink(),.72f))]+OS.Padding(26,8,22,2)[VB+VS.HAlign(HAlign_Right)[Label(TEXT("YOUR CASH"))]+VS.HAlign(HAlign_Right)[Text(Live([]{return TEXT("$")+Number(Me()->Cash);}),EFace::Head,62,FSlateColor(Cream()))]]]]
  +VS.Padding(0,0,0,12)[HB+HS[Leaf(0,ShopKind(Me())==3?TEXT("GUNS"):ShopKind(Me())==4?TEXT("HEALTH AND PERKS"):TEXT("GUNS AND HEALTH"))]+HS.Padding(10,0,0,0)[Leaf(1,ShopKind(Me())==3?TEXT("REBUILDS AND PARTS"):ShopKind(Me())==4?TEXT("MORE PERKS"):Line?TEXT("REBUILDS AND PERKS"):TEXT("PERKS AND UPGRADES"))]+HS[Rare]+HS.VAlign(VAlign_Center).Padding(20,0,0,0)[Prompt(TEXT("TAB"),TEXT("Other page"),19)]]
  +VS.HAlign(HAlign_Center)[SNew(SBox).MinDesiredWidth(Line?1500:0)[Goods]]
  +VS.Padding(0,Line?12:0,0,0)[Towns]
  +VS.Padding(4,16,4,0)[HB+HS[Button(9,T(TEXT("BACK TO THE FIGHT")),ELook::Plain,28,FMargin(26,12))]+HS.VAlign(VAlign_Center).Padding(24,0,0,0)[Prompt(TEXT("1 - ")+FString::FromInt(FMath::Clamp(Stock.Num(),1,9)),TEXT("Buy at once"),19)]+HS.VAlign(VAlign_Center).Padding(22,0,0,0)[Prompt(KeyName(Crate),TEXT("Close"),19)]],0,FVector2D(0,50))];
}
static TArray<ARunner*> Ranked(){TArray<ARunner*> A;if(auto S=Field())for(TActorIterator<ARunner> R(S->GetWorld());R;++R)A.Add(*R);A.Sort([](const ARunner& X,const ARunner& Y){return X.Rating()>Y.Rating();});return A;}
static TSharedRef<SWidget> ResultsPage(){
 const bool Won=Field()->Phase==3;auto Stats=HB;
 struct FStat{const TCHAR* Name;TFunction<int32()> Get;const TCHAR* After;};
 const TArray<FStat> All={{TEXT("WAVES"),[]{const auto S=Field();return S->Phase==3?S->Wave:FMath::Max(0,S->Wave-1);},TEXT("")},Field()->Transit?FStat{TEXT("STOPS CLEARED"),[]{return Field()->Towns+(Field()->Finale==2);},TEXT("")}:FStat{TEXT("KILLS"),[]{return Me()->Eliminations;},TEXT("")},{TEXT("HEAD SHOTS"),[]{return Me()->Headshots;},TEXT("")},{TEXT("ACCURACY"),[]{return Me()->Accuracy();},TEXT("%")},{TEXT("XP"),[]{return Me()->XP;},TEXT("")},{TEXT("RATING"),[]{return Me()->Rating();},TEXT("")}};
 for(int32 i=0;i<All.Num();i++){const FStat S=All[i];const float At=.5f+.16f*i;Stats->AddSlot().AutoWidth().VAlign(VAlign_Bottom).Padding(i?64:0,0,0,0)[Reveal(VB
  +VS[Text(Live([S,At]{return Number(FMath::RoundToInt(S.Get()*Rise(At)))+S.After;}),EFace::Head,i==All.Num()-1?96:78,FSlateColor(i==All.Num()-1?FLinearColor::White:Cream()))]+VS[Label(S.Name)],At,FVector2D(0,24))];}
 const auto Who=[](int32 i)->ARunner*{const auto A=Ranked();return A.IsValidIndex(i)?A[i]:nullptr;};
 auto Table=VB;const auto Cell=[](TSharedRef<SHorizontalBox> R,FText_ S,float W,TAttribute<FSlateColor> C,EFace F=EFace::Bold,float Size=22){R->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(W)[Text(S,F,Size,C,F==EFace::Bold&&Size<18?70:0)]];};
 {auto H=HB;static const TCHAR* Col[]={TEXT("SURVIVOR"),TEXT("KILLS"),TEXT("HEAD SHOTS"),TEXT("ACCURACY"),TEXT("SCORE"),TEXT("XP"),TEXT("RATING")};static const float W[]={520,140,190,170,160,140,140};H->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(64)];for(int32 i=0;i<7;i++)Cell(H,T(Col[i]),W[i],FSlateColor(Dim()),EFace::Bold,16);Table->AddSlot().AutoHeight().Padding(0,0,0,6)[H];}
 for(int32 i=0;i<8;i++){
  auto R=HB;const auto C=Hue([Who,i]{const auto Q=Who(i);return Q&&Q==Me()?FLinearColor::White:Soft();});const auto Val=[Who,i](TFunction<FString(ARunner*)> F){return Live([Who,i,F]{const auto Q=Who(i);return Q?F(Q):FString();});};
  R->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(64).HAlign(HAlign_Center)[i==0?Image(Icon(TEXT("crown")),FVector2D(26,26),FSlateColor(Ember())):Text(T(FString::FromInt(i+1)),EFace::Head,26,FSlateColor(Dim()))]];
  R->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(520)[HB+HS[Text(Val([](ARunner* Q){return Q==Me()?Q->LocalDisplayName:Q->DisplayName;}),EFace::Head,30,C,15)]+HS.VAlign(VAlign_Center).Padding(14,2,0,0)[Text(Val([](ARunner* Q){return CareerBadge(Q);}),EFace::Bold,15,FSlateColor(i==0?Ember():Dim()),40)]]];
  Cell(R,Val([](ARunner* Q){return Number(Q->Eliminations);}),140,C);Cell(R,Val([](ARunner* Q){return Number(Q->Headshots);}),190,C);Cell(R,Val([](ARunner* Q){return Percent(Q->Accuracy());}),170,C);Cell(R,Val([](ARunner* Q){return Number(Q->Personal);}),160,C);Cell(R,Val([](ARunner* Q){return Number(Q->XP);}),140,C);Cell(R,Val([](ARunner* Q){return Number(Q->Rating());}),140,C);
  Table->AddSlot().AutoHeight()[SNew(SBox).Visibility(Seen([Who,i]{return Who(i)!=nullptr;}))[Reveal(SNew(SOverlay)+OS[SNew(SImage).Image(Brush().FadeLeft).ColorAndOpacity(Hue([Who,i]{return Who(i)==Me()?Fade(Ember(),.20f):Fade(Cream(),.05f);}))]+OS.Padding(0,7)[R],1.3f+.09f*i,FVector2D(-40,0))]];
 }
 const bool Host=Me()->GetNetMode()!=NM_Client;auto Do=HB;if(Host)Do->AddSlot().AutoWidth().Padding(0,0,14,0)[Button(21,T(TEXT("PLAY AGAIN")),ELook::Primary,46,FMargin(46,12))];Do->AddSlot().AutoWidth()[Button(20,T(TEXT("LEAVE")),ELook::Plain,34,FMargin(34,20))];
 return SNew(SOverlay)+OS.HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0,76,84,0)[SNew(SLitDraw).Size(FVector2D(540,360)).Paint([](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){DrawEarned(G,O,L,A);})]
 +OS.HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(110,0,0,0)[VB
  +VS[Reveal(Text(T(Won?Field()->Transit?TEXT("END OF THE LINE"):TEXT("EXTRACTED"):TEXT("SIGNAL LOST")),EFace::Head,150,FSlateColor(Won?Teal():Cream()),20),.05f,FVector2D(-70,0))]
  +VS.Padding(6,0,0,26)[Reveal(Text(Live([Won]{const auto S=Field();return FString::Printf(TEXT("%s   %s, %s, %s.   Team score %s."),Won?S->Transit?TEXT("You rode the line and lived."):TEXT("You made it out."):TEXT("Everyone went down."),*MapName(S->District),*PlayedMode(S),*DifficultyName(S->Difficulty),*Number(S->Points));}),EFace::Body,24,FSlateColor(Soft())),.25f)]
  +VS[Stats]+VS.Padding(0,30,0,0)[Table]
  +VS.Padding(0,24,0,0)[Reveal(SNew(SBox).WidthOverride(1524)[HB+HS.VAlign(VAlign_Center)[Do]+HS.VAlign(VAlign_Center).Padding(26,0,0,0)[Text(Live([Host]{return Field()->Public?FString(TEXT("Back to the lobby in a few seconds.")):Host?FString():FString(TEXT("Waiting for the host to choose."));}),EFace::Bold,21,FSlateColor(Soft()))]
   +SHorizontalBox::Slot().FillWidth(1)[SNew(SBox)]+HS[SNew(SLitDraw).Size(FVector2D(540,104)).Paint([](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){DrawCareerGain(G,O,L,A);})]],1.5f,FVector2D(0,24))]];
}

// ---- loading
static TSharedRef<SWidget> LoadingPage(){
 if(UI()->LoadChapter>=0)return TaleLoading(UI()->LoadChapter);
 const FString Tips[]={TEXT("Head shots pay $80 a kill. Body shots pay $60."),TEXT("The supply crate stays open during a wave, but the wave does not wait for you."),FString::Printf(TEXT("Hold %s next to a fallen teammate to get them back up."),*KeyName(Revive)),TEXT("Health comes back after six seconds without a hit. Break away and let it."),TEXT("Only the pistol never runs out of ammo. Keep it for when you are broke."),TEXT("A leg shot cripples one that is faster than you."),FString::Printf(TEXT("Press %s between waves to start the next one early."),*KeyName(CallWave)),TEXT("Shine your light straight at them and they will notice you."),TEXT("The shotgun loads one shell at a time. Fire whenever you need to."),TEXT("Small lights mark stashes: orange is ammo, green is cash, blue is first aid."),TEXT("The supply depot opens on every other wave and charges a quarter less.")};
 const FString Tip=Tips[UI()->TipIndex%UE_ARRAY_COUNT(Tips)];const int32 Map=UI()->LoadMap;
 return SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
 +OS[SNew(SImage).Image(Brush().White).ColorAndOpacity(Ink())]
 +OS[SNew(SLitPicture).Image(MapShot(Map)).Zoom(TAttribute<float>::CreateLambda([]{return Calm()?1.f:1.02f+.012f*FMath::Min(8.f,Since());})).Tint(TAttribute<FLinearColor>::CreateLambda([]{const float K=.92f*(Calm()?1.f:FMath::Clamp(Since()*3,0.f,1.f));return FLinearColor(K,K,K,1);}))]
 +OS[SNew(SImage).Image(Brush().Vignette).ColorAndOpacity(FLinearColor(0,0,0,.75f))]
 +OS.VAlign(VAlign_Bottom)[SNew(SBox).HeightOverride(560)[SNew(SImage).Image(Brush().FadeUp).ColorAndOpacity(Fade(Ink(),.96f))]]
 +OS.HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(72,44)[Logo(54)]
 +OS.HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0,0,72,196)[SNew(SBox).Visibility(WholeLine(Map)?EVisibility::HitTestInvisible:EVisibility::Collapsed)[SNew(SLitDraw).Size(FVector2D(1060,110)).Paint([](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){DrawRoute(G,O,L,A,FVector2D(95,40),870,1.05f,.4f,0);})]]
 +OS.VAlign(VAlign_Bottom).Padding(72,0,72,62)[VB
  +VS[Text(T(MapName(Map)),EFace::Head,132,FSlateColor(Cream()),15)]
  +VS.Padding(4,0,0,30)[Text(T(FString::Printf(TEXT("%s  /  %s"),WholeLine(Map)?TEXT("THE NIGHT LINE"):*ModeName(UI()->LoadEndless),*DifficultyName(UI()->LoadDifficulty))),EFace::Bold,24,FSlateColor(Soft()),50)]
  +VS.Padding(4,0,0,22)[HB+HS.VAlign(VAlign_Center).Padding(0,0,16,0)[Rule(5,28,Ember())]+HS[Text(T(Tip),EFace::Body,25,FSlateColor(Cream()))]]
  +VS[SNew(SBox).HeightOverride(5)[SNew(SLitDraw).Paint([](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){const FVector2D S(G.GetLocalSize());const auto K=Link();const bool Trip=K&&K->Travelled&&!Playing();Box(O,L,G,Brush().White,FVector2D::ZeroVector,S,Fade(Cream(),.18f*A));
    if(Trip){const double P=FMath::Fmod(Now()*.45,1.3)-.3;Box(O,L+1,G,Brush().White,FVector2D(FMath::Max(0.,P)*S.X,0),FVector2D(FMath::Max(0.,FMath::Min(1.,P+.3)-FMath::Max(0.,P))*S.X,S.Y),Fade(Ember(),A));return;} // no measure of a network join, so none is claimed
    const double W=S.X*UI()->ShownPart;Box(O,L+1,G,Brush().White,FVector2D::ZeroVector,FVector2D(W,S.Y),Fade(Ember(),A));Box(O,L+2,G,Brush().Round,FVector2D(W-40,-37),FVector2D(80,80),Fade(Ember(),.6f*A));})]]
  +VS.Padding(4,10,0,0)[Text(FText_::CreateLambda([]{const auto K=Link();return T(K&&K->Travelled&&!Playing()?FString(TEXT("Joining the match")):UI()?UI()->Doing:FString());}),EFace::Bold,19,FSlateColor(Dim()))]];
}

// ---- dialogs
void ConfirmQuit(){
 auto U=UI();if(!U)return;U->OpenPopup(Popup(T(TEXT("LEAVE THE LIGHT?")),T(TEXT("Your settings and rules are saved.")),HB
  +HS[Button(7,T(TEXT("QUIT")),ELook::Danger,34,FMargin(40,13),[]{UI()->ClosePopup();})]+HS.Padding(14,0,0,0)[Button(0,T(TEXT("STAY")),ELook::Primary,34,FMargin(46,13),[]{UI()->ClosePopup();})],520));
}
void ConfirmReset(){
 auto U=UI();if(!U)return;U->OpenPopup(Popup(T(TEXT("RESET EVERY SETTING?")),T(TEXT("Your name and keys stay as they are.")),HB
  +HS[Button(0,T(TEXT("RESET")),ELook::Danger,34,FMargin(40,13),[]{UI()->ClosePopup();if(auto P=Me())ResetSettings(P);UI()->Rebuild();})]+HS.Padding(14,0,0,0)[Button(0,T(TEXT("KEEP THEM")),ELook::Primary,34,FMargin(46,13),[]{UI()->ClosePopup();})],560));
}
void AskInvite(){
 auto U=UI();auto P=Me();if(!U||!P)return;FString Clip;FPlatformApplicationMisc::ClipboardPaste(Clip);Clip.TrimStartAndEndInline();if(!Clip.Contains(TEXT("#"))||Clip.Len()>400||Clip.Contains(TEXT("\n")))Clip.Reset();
 TSharedPtr<SEditableTextBox> Box_;static TWeakPtr<SEditableTextBox> Input;const TWeakObjectPtr<ARunner> W(P);
 const auto Go=[W]{auto Q=W.Get();auto B=Input.Pin();auto V=UI();if(!Q||!B||!V)return;const FString Code=B->GetText().ToString().TrimStartAndEnd();if(!Code.Contains(TEXT("#"))){B->SetError(T(TEXT("That is not a full invite.")));return;}Q->Code=Code;V->ClosePopup();V->Click(77);};
 SAssignNew(Box_,SEditableTextBox).Style(&Typing()).Text(T(Clip)).HintText(T(TEXT("Paste the invite here"))).SelectAllTextWhenFocused(true).ClearKeyboardFocusOnCommit(false)
  .OnTextCommitted_Lambda([Go](const FText&,ETextCommit::Type C){if(C==ETextCommit::OnEnter)Go();})
  .OnKeyDownHandler_Lambda([](const FGeometry&,const FKeyEvent& E){if(E.GetKey()==EKeys::Escape){if(auto V=UI())V->ClosePopup();return FReply::Handled();}return FReply::Unhandled();});
 Input=Box_;
 U->OpenPopup(Popup(T(TEXT("JOIN WITH INVITE")),T(Clip.IsEmpty()?TEXT("Ask your friend to open a private lobby and send you the invite. Copy all of it, then paste it below."):TEXT("We found an invite on your clipboard. Join, or paste another one.")),VB
  +VS[Box_.ToSharedRef()]
  +VS.Padding(0,24,0,0)[HB+HS[Button(0,T(TEXT("JOIN")),ELook::Primary,34,FMargin(50,13),Go)]+HS.Padding(14,0,0,0)[Button(0,T(TEXT("CANCEL")),ELook::Plain,30,FMargin(30,16),[]{UI()->ClosePopup();})]],720),Box_);
}
TSharedRef<SWidget> Build(ULitUI::EScreen S){
 switch(S){
 case ULitUI::Main:return MainPage();case ULitUI::MapSelect:return MapPage();case ULitUI::Loadout:return LoadoutPage();case ULitUI::Guide:return GuidePage();case ULitUI::Settings:return SettingsPage();
 case ULitUI::Online:return OnlinePage();case ULitUI::Crew:return CrewPage();case ULitUI::Room:return RoomPage();case ULitUI::Pause:return PausePage();case ULitUI::CrateShop:return CratePage();case ULitUI::Results:return ResultsPage();case ULitUI::Loading:return LoadingPage();case ULitUI::Awards:return AwardsPage();case ULitUI::Career:return CareerPage();case ULitUI::Statistics:return StatsPage();case ULitUI::Survivor:return SurvivorPage();case ULitUI::Tale:return TalePage();case ULitUI::Credit:return CreditsPage();case ULitUI::Signup:return AccountPage();case ULitUI::Ranks:return BoardsPage();default:return SNew(SBox);
 }
}
}
