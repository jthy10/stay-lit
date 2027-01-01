#include "HitWarn.h"
#include "LitUI.h"
#include "LitParts.h"
#include "../Ward.h"
#include "../Infected.h"
#include "../GunFX.h"
#include "../Campaign.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Rendering/DrawElements.h"
#include "Widgets/Layout/SBox.h"
static TAutoConsoleVariable<int32> HitWarning(TEXT("lit.HitWarning"),1,TEXT("1: whoever is attacked with a page open is told. 0: as in v0.32.2"));
namespace Lit {
namespace {
constexpr float HitStay=2.6f,NearStay=2.2f,NearRest=6.5f; // how long the plate stays after the last blow; how long it warns of one that is coming, and how long until it may warn again
struct FNow {
 float Hit=0,Near=0,Show=0,Edge=0,Jolt=0,Poll=0,Rest=0,Thud=0,Beat=0;bool Pad=false,Sided=false,Moved=false;int32 Life=-1,Blows=0;
 FVector2f Way=FVector2f::ZeroVector; // on the screen: x to the right, y ahead
 TMap<TWeakObjectPtr<AHollow>,FVector> Were;
};
FNow& Warn(){static FNow One;return One;}
bool Paged(const ULitUI* U,const AField* S,const ARunner* P){
 return S->District>=0&&S->Phase<3&&P->Life>0&&P->Menu!=0&&U->Screen!=ULitUI::None&&U->Screen!=ULitUI::Loading&&U->Screen!=ULitUI::Results&&!P->GetWorld()->IsPaused()&&!(S->Tale&&S->Tale->Scene);}
FString Where(const FNow& N,bool Hit){
 if(!N.Sided)return Hit?TEXT("YOUR LIFE IS DROPPING"):TEXT("THEY ARE CLOSE");
 if(FMath::Abs(N.Way.X)>FMath::Abs(N.Way.Y))return N.Way.X>0?(Hit?TEXT("FROM THE RIGHT"):TEXT("ON YOUR RIGHT")):(Hit?TEXT("FROM THE LEFT"):TEXT("ON YOUR LEFT"));
 return N.Way.Y>0?(Hit?TEXT("FROM THE FRONT"):TEXT("IN FRONT OF YOU")):(Hit?TEXT("FROM BEHIND"):TEXT("BEHIND YOU"));}
}
bool InDanger(){const auto& N=Warn();return N.Hit>0||N.Near>0;}
void FHitWarn::Step(ULitUI* U,ARunner* P,AField* S,float D){
 auto& N=Warn();D=FMath::Min(D,.1f);const auto Still=[&]{if(N.Moved&&U->Root.IsValid()){N.Moved=false;U->Root->Body->SetRenderTransform(TOptional<FSlateRenderTransform>());}};
 const auto PC=Cast<APlayerController>(P->GetController());
 if(!HitWarning.GetValueOnGameThread()||!PC||!Paged(U,S,P)){N.Hit=N.Near=N.Jolt=N.Show=N.Edge=0;N.Blows=0;N.Life=P->Life;N.Were.Reset();Still();return;}
 const FVector Me=P->GetActorLocation();const FRotator Face(0,PC->GetControlRotation().Yaw,0);auto F=AGunFX::Get(P);
 const auto Point=[&](const FVector& At){const FVector Q=Face.UnrotateVector(At-Me).GetSafeNormal2D();N.Way=FVector2f(float(Q.Y),float(Q.X));N.Sided=!Q.IsNearlyZero();};
 const auto Shut=[&]{U->ClosePopup();U->CloseList();U->Listening=Acts;};
 for(float* T_:{&N.Hit,&N.Near,&N.Rest,&N.Thud})*T_=FMath::Max(0.f,*T_-D);
 // ---- a blow. Whoever struck it is not sent to a joined player, so it is taken to be the nearest one that is striking, or simply the nearest.
 if(N.Life>=0&&P->Life<N.Life){
  const AHollow* Who=nullptr;double Best=1e9;for(TActorIterator<AHollow> Z(P->GetWorld());Z;++Z){if(!Z->Active())continue;const double G=FVector::Dist(Z->GetActorLocation(),Me);if(G>(Z->Kind==Night::Titan?3000:340))continue;const double Q=G*(Z->Mood==Night::Striking||Z->Trick?.4:1.);if(Q<Best){Best=Q;Who=*Z;}}
  N.Hit=HitStay;N.Near=0;N.Rest=NearRest;N.Blows++;N.Sided=false;if(Who)Point(Who->GetActorLocation());if(!Calm())N.Jolt=.3f;
  if(F&&N.Thud<=0){N.Thud=.35f;F->Cue(F->Vary(TEXT("HitFlesh"),3),1.9f,.82f);F->Cue(TEXT("HitWood0"),1.1f,.55f);} // flat, in both ears, above whatever the page plays
  UE_LOG(LogTemp,Display,TEXT("HITWARN hit on page %d, life %d, side %.1f %.1f, blow %d"),int32(U->Screen),P->Life,N.Way.X,N.Way.Y,N.Blows);
  if(Prefs().AutoShut){P->Menu=0;if(U->Modal())Shut();UE_LOG(LogTemp,Display,TEXT("HITWARN closed the page by itself"));}
 }
 N.Life=P->Life;
 // ---- one that is on its way: in the open, and here within about two and a half seconds; or so close that it makes no difference
 if((N.Poll-=D)<=0){
  const float Step_=.15f-N.Poll;N.Poll=.15f;const AHollow* Who=nullptr;double Soon=2.6;TMap<TWeakObjectPtr<AHollow>,FVector> Now_;const FVector Eye=Me+FVector(0,0,50);
  for(TActorIterator<AHollow> Z(P->GetWorld());Z;++Z){
   if(Z->Health<=0||(Z->Mood!=Night::Hunting&&Z->Mood!=Night::Striking)||(P->HasAuthority()&&Z->Hunts()!=P))continue;const FVector At=Z->GetActorLocation(),To=At-Me;const double G=To.Size2D(),Most=Z->Heavy()?1700:1000;if(G>Most||FMath::Abs(To.Z)>260)continue;Now_.Add(*Z,At);
   // Really on its way to this one: it comes nearer, and it runs at them, not past them to somebody else.
   const FVector* Was=N.Were.Find(*Z);if(!Was)continue;const FVector Went=(At-*Was)*FVector(1,1,0);const double Pace=-(Went|To.GetSafeNormal2D())/FMath::Max(.05f,Step_);const bool At_=G<260&&(Z->Mood==Night::Striking||Pace>20);
   if(!At_&&(Pace<70||Pace*FMath::Max(.05f,Step_)<Went.Size()*.8))continue;const double Left=At_?.3:(G-120)/Pace;if(Left>=Soon)continue;
   FHitResult H;FCollisionQueryParams Skip(NAME_None,false,P);Skip.AddIgnoredActor(*Z);if(P->GetWorld()->LineTraceSingleByObjectType(H,Eye,At+FVector(0,0,40),FCollisionObjectQueryParams(ECC_WorldStatic),Skip))continue; // behind a wall it is not here yet
   Soon=Left;Who=*Z;}
  N.Were=MoveTemp(Now_);
  if(Who&&N.Hit<=0){if(N.Near>0)Point(Who->GetActorLocation());else if(N.Rest<=0){N.Near=NearStay;N.Rest=NearRest;Point(Who->GetActorLocation()); // in a crowd somebody is always coming: say it once, then leave them in peace for a while
   UE_LOG(LogTemp,Display,TEXT("HITWARN near on page %d, %.0f away, side %.1f %.1f"),int32(U->Screen),FVector::Dist2D(Me,Who->GetActorLocation()),N.Way.X,N.Way.Y);
   if(F){F->At(F->Vary(TEXT("Alert"),4),Who->GetActorLocation()+FVector(0,0,60),1.7f,FMath::FRandRange(.92f,1.04f),2);}}} // its own voice, from where it is
 }
 // ---- what it looks like
 const bool On=InDanger();N.Show=FMath::FInterpConstantTo(N.Show,On?1.f:0.f,D,On?7.f:3.f);N.Edge=FMath::FInterpTo(N.Edge,N.Hit>0?1.f:N.Near>0?.45f:0.f,D,N.Hit>0?14.f:4.f);N.Beat+=D;if(!On)N.Blows=0;
 N.Jolt=FMath::Max(0.f,N.Jolt-D);
 if(N.Jolt>0&&U->Root.IsValid()){const float K=N.Jolt/.3f,W=FMath::Sin((1-K)*17)*K*K*11;const FVector2f Off=N.Sided?FVector2f(-N.Way.X*W,N.Way.Y*W):FVector2f(0,W);U->Root->Body->SetRenderTransform(TOptional<FSlateRenderTransform>(FSlateRenderTransform(Off)));N.Moved=true;}else Still();
 // ---- one key shuts all of it
 for(const FKey& K:{EKeys::LeftMouseButton,EKeys::Escape,EKeys::Enter,EKeys::Tab,EKeys::Up,EKeys::Down,EKeys::Left,EKeys::Right,EKeys::E,EKeys::W,EKeys::A,EKeys::S,EKeys::D})if(PC->WasInputKeyJustPressed(K))N.Pad=false;
 for(const FKey& K:{EKeys::Gamepad_FaceButton_Bottom,EKeys::Gamepad_FaceButton_Right,EKeys::Gamepad_FaceButton_Left,EKeys::Gamepad_FaceButton_Top,EKeys::Gamepad_DPad_Up,EKeys::Gamepad_DPad_Down,EKeys::Gamepad_DPad_Left,EKeys::Gamepad_DPad_Right,EKeys::Gamepad_LeftShoulder,EKeys::Gamepad_RightShoulder})if(PC->WasInputKeyJustPressed(K))N.Pad=true;
 if(!On||!P->Menu)return;const bool Esc=PC->WasInputKeyJustPressed(EKeys::Escape);if(!Esc&&!PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right))return;
 const bool Open_=U->Modal();if(Open_)Shut();
 // The game reads Escape itself a moment later in the same frame: on the pause page that leads back into the match, so it is given the pause page
 // and does the rest. With a list or dialog open it does not look at the key at all.
 P->Menu=Esc&&!Open_?2:0;UE_LOG(LogTemp,Display,TEXT("HITWARN closed by a key"));
}
// ---- drawing
static void Band(FSlateWindowElementList& O,int32 L,const FGeometry& G,FVector2D At,FVector2D Size,bool Across,bool Far,float Strength){
 if(Strength<.01f)return;const FLinearColor C=Red();TArray<FSlateGradientStop> Stops;const float Len=float(Across?Size.X:Size.Y);
 for(int32 i=0;i<=4;i++){const float At_=i/4.f,K=Far?At_:1-At_;Stops.Add(FSlateGradientStop(Across?FVector2f(At_*Len,0):FVector2f(0,At_*Len),Fade(C,Strength*K*K)));}
 FSlateDrawElement::MakeGradient(O,L,G.ToPaintGeometry(FVector2f(Size),FSlateLayoutTransform(FVector2f(At))),Stops,Across?Orient_Vertical:Orient_Horizontal);}
TSharedRef<SWidget> WarnSheet(){
 return SNew(SBox).Visibility_Lambda([]{return Warn().Show>.01f||Warn().Edge>.01f?EVisibility::HitTestInvisible:EVisibility::Collapsed;})[SNew(SLitDraw).Paint([](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
  const auto& N=Warn();const auto U=ULitUI::Get();const auto P=U?U->Me.Get():nullptr;if(!P)return;const FVector2D S(G.GetLocalSize());const bool Hit=N.Hit>0;
  // One slow beat a second. With reduced motion it only comes and goes.
  const float Throb=Calm()?.72f:.62f+.38f*FMath::Square(.5f+.5f*FMath::Cos(N.Beat*6.3f)),E=N.Edge*Throb*.85f*A;
  const auto Side=[&](float V){return N.Sided?.12f+.88f*FMath::Square(FMath::Max(0.f,V)):.7f;};const double W=S.X*.17,H=S.Y*.22;
  Band(O,L,G,FVector2D(0,0),FVector2D(W,S.Y),true,false,E*Side(-N.Way.X));Band(O,L,G,FVector2D(S.X-W,0),FVector2D(W,S.Y),true,true,E*Side(N.Way.X));
  Band(O,L,G,FVector2D(0,0),FVector2D(S.X,H),false,false,E*Side(N.Way.Y));Band(O,L,G,FVector2D(0,S.Y-H),FVector2D(S.X,H),false,true,E*Side(-N.Way.Y));
  // The plate. It keeps to the strip above the meters the story puts up there.
  const float V=N.Show*A;if(V<.02f)return;const auto Big=Font(EFace::Head,44),Small=Font(EFace::Bold,20);const FString Head_=Hit?FString(TEXT("YOU'RE BEING HIT")):Where(N,false),Key_=N.Pad?TEXT("B"):TEXT("ESC"),Does=TEXT("CLOSE");
  const FVector2D M=Measure(Head_,Big),K=Measure(Key_,Small),Q=Measure(Does,Small);const double Wide=FMath::Max(620.,M.X+K.X+Q.X+130),High=Hit?112:74,X=S.X/2-Wide/2,Y=14;const FLinearColor Tone=Hit?Red():Ember();
  Box(O,L+1,G,Brush().White,FVector2D(X,Y),FVector2D(Wide,High),FLinearColor(.006f,.004f,.004f,.94f*V));Box(O,L+2,G,Brush().White,FVector2D(X,Y),FVector2D(6,High),Fade(Tone,V));
  Write(O,L+3,G,Head_,Big,FVector2D(X+26,Y+37-M.Y/2),Fade(Hit?Mix(Red(),Cream(),.35f):Cream(),V));
  const double Kx=X+Wide-24-Q.X-14-K.X-20;Box(O,L+2,G,Brush().White,FVector2D(Kx,Y+20),FVector2D(K.X+20,34),Fade(Cream(),.92f*V));Write(O,L+3,G,Key_,Small,FVector2D(Kx+10,Y+37-K.Y/2),Fade(Ink(),V));Write(O,L+3,G,Does,Small,FVector2D(Kx+K.X+34,Y+37-Q.Y/2),Fade(Cream(),V));
  if(!Hit)return;const FString From=Where(N,true);const FVector2D R=Measure(From,Small);const double Bx=X+26,Bw=Wide-26-24-R.X-20,By=Y+80;const float Left=FMath::Clamp(P->Life/100.f,0.f,1.f);
  Box(O,L+2,G,Brush().White,FVector2D(Bx,By),FVector2D(Bw,14),FLinearColor(.06f,.05f,.05f,V));Box(O,L+3,G,Brush().White,FVector2D(Bx,By),FVector2D(Bw*Left,14),Fade(Left<.35f?Red():Cream(),V));
  Write(O,L+3,G,From,Small,FVector2D(X+Wide-24-R.X,By+7-R.Y/2),Fade(Soft(),V));
 })];
}
}
