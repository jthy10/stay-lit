#include "LitUI.h"
#include "LitBridge.h"
#include "LitFeats.h"
#include "LitStats.h"
#include "LitParts.h"
#include "MenuStage.h"
#include "HitWarn.h"
#include "../Ward.h"
#include "../Campaign.h"
#include "../Cinema.h"
#include "PipelineStateCache.h"
#include "Misc/App.h"
#include "../LobbyLink.h"
namespace Lit {bool TestCopy();} // a copy handed to friends to try: no updater, no public lobbies (LobbyLink.cpp)
#include "Components/SceneComponent.h"
#include "AudioDevice.h"
#include "AudioThread.h"
#include "UObject/UObjectGlobals.h"
#include "EngineUtils.h"
#include "Dom/JsonObject.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Console.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/InputSettings.h"
#include "GameFramework/PlayerInput.h"
#include "Framework/Application/SlateApplication.h"
#include "HttpModule.h"
#include "Interfaces/IHttpResponse.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Serialization/JsonSerializer.h"
#include "Sound/SoundBase.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
using namespace Lit;
static TWeakObjectPtr<ULitUI> One;
// Only the sound thread may read the current volume, so the comparison runs there.
static void KeepVolume(UWorld* W){
 const float Want=Prefs().Master*.01f;auto Device=W?W->GetAudioDeviceRaw():nullptr;if(!Device)return;
 FAudioThread::RunCommandOnAudioThread([Device,Want]{const float Is=Device->GetTransientPrimaryVolume();if(FMath::IsNearlyEqual(Is,Want,.001f))return;UE_LOG(LogTemp,Display,TEXT("VOLUME %.2f back to %.2f"),Is,Want);Device->SetTransientPrimaryVolume(Want);});
}
// Null for the lobby server's headless matches and for tests without a picture.
ULitUI* ULitUI::Get(){return FApp::CanEverRender()&&FSlateApplication::IsInitialized()?One.Get():nullptr;}
ULitUI* ULitUI::Get(const UObject*){return Hosted()?nullptr:Get();}
// The engine puts the overall volume back to full with every level it loads, so the player's own is set again at once.
// The engine's console, wireframe views and free camera are for making the game, not for playing it. Also cleared here
// because a line in a player's own Input.ini would bring them back. Test steps do not go through any of these keys.
static void LockTools(){
 GetMutableDefault<UInputSettings>()->ConsoleKeys.Reset();
 if(UClass* Kind=UInputSettings::GetDefaultPlayerInputClass())GetMutableDefault<UPlayerInput>(Kind)->DebugExecBindings.Reset();
 GetMutableDefault<UPlayerInput>()->DebugExecBindings.Reset();
 // The engine's AI viewer hangs on the apostrophe key and has a free camera.
 if(auto V=IConsoleManager::Get().FindConsoleVariable(TEXT("GameplayDebugger.AutoCreateGameplayDebuggerManager")))V->Set(0,ECVF_SetByCode);
 // The engine puts its key back when its settings load again, so the console itself goes too.
 if(auto V=GEngine?GEngine->GameViewport.Get():nullptr)if(UConsole* C=V->ViewportConsole){if(GLog)GLog->RemoveOutputDevice(C);V->ViewportConsole=nullptr;UE_LOG(LogTemp,Display,TEXT("CONSOLE removed"));}
}
void ULitUI::Initialize(FSubsystemCollectionBase& C){Super::Initialize(C);if(GEngine)GEngine->Exec(nullptr,TEXT("DisableAllScreenMessages")); /* the engine's red notices are not for players */ LockTools(); One=this;Entered=FPlatformTime::Seconds();Arrived=FCoreUObjectDelegates::PostLoadMapWithWorld.AddLambda([](UWorld* W){if(W&&!IsRunningDedicatedServer()){KeepVolume(W);LockTools();}});}
void ULitUI::Deinitialize(){
 FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(Arrived);
 if(Root.IsValid()&&GEngine&&GEngine->GameViewport)GEngine->GameViewport->RemoveViewportWidgetContent(Root.ToSharedRef());
 Root.Reset();if(One.Get()==this)One=nullptr;Super::Deinitialize();
}
AMenuStage* ULitUI::Scene() const{return Stage.Get();}
bool ULitUI::Modal() const{return Popup||List||Listening<Acts;}
bool ULitUI::Bright(const SLitHot* W) const{return Hot.Pin().Get()==W;}
void ULitUI::Hover(TSharedRef<SLitHot> W,bool In){
 if(!In){if(!Steer&&Hot.Pin()==W)Hot.Reset();return;}
 if(!W->Usable())return;Steer=false;if(Hot.Pin()==W)return;Hot=W;Sound(TEXT("MenuHover"),1.6f);
}
void ULitUI::Sound(const TCHAR* Name,float Volume,float Pitch){
 const auto P=Me.Get();if(!P)return;if(auto W=LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/CombatAudio/%s.%s"),Name,Name),nullptr,LOAD_NoWarn))UGameplayStatics::PlaySound2D(P,W,Volume,Pitch);
}
ULitUI::EScreen ULitUI::Pick(ARunner* P,AField* S) const{
 const auto Link=ULobbyLink::Get(P);
 if(Going>=0||(LoadedAt>0&&FPlatformTime::Seconds()-LoadStart-LoadedAt<.55))return Loading;
 if(S->District<0){
  if(Link&&Link->Travelled)return Loading;
  if(P->GetNetMode()==NM_Client||P->Menu==6)return Room;
  switch(P->Menu){case 1:return MapSelect;case 4:case 5:case 7:return Settings;case 8:return Guide;case 9:return Link&&Link->Lobby?Crew:Online;case 10:return Loadout;case 11:return Awards;case 12:return Career;case 13:return Survivor;case 14:return Statistics;case TaleMenu:return Tale;case CreditsMenu:return Credit;case AccountMenu:return Signup;case BoardsMenu:return Ranks;}
  return Main;
 }
 if(S->Phase>=3)return Results;
 switch(P->Menu){case 2:return Pause;case 3:return CrateShop;case 4:case 5:case 7:return Settings;case 8:return Guide;case 11:return Awards;case 12:return Career;case 14:return Statistics;}
 return None;
}
void ULitUI::Frame(ARunner* P,AField* S,float D){
 if(!GEngine||!GEngine->GameViewport)return;
 Me=P;Field=S;const auto PC=Cast<APlayerController>(P->GetController());
 if(!Applied){Applied=true;Prefs().Apply(P->GetWorld());}
 KeepVolume(P->GetWorld());
 if(!Asked)AskForUpdate();
 if(!Root.IsValid())SAssignNew(Root,SLitRoot);
 if(!Root->GetParentWidget().IsValid()){GEngine->GameViewport->AddViewportWidgetContent(Root.ToSharedRef(),50);Prefs().Apply(P->GetWorld());Dirty=true;}
 const auto Link=ULobbyLink::Get(P);
 if(S->District<0&&Link&&Link->Travelled&&LoadMap!=Link->Lobby&&Link->Lobby){LoadMap=Link->Lobby;LoadDifficulty=Link->Difficulty;const auto R=Link->Room(LoadMap);LoadEndless=!R||R->Endless;Dirty=true;}
 // The room of the campaign tells the guest what is picked. Anywhere else on the title the pick is forgotten.
 if(S->District<0&&P->GetNetMode()==NM_ListenServer){const int32 Room_=TaleRoom?TaleChapter:-1;const uint8 Host_=TaleWho==Story::Tompkins?Story::Tompkins:Story::Fields;if(TaleRoom)S->Difficulty=TaleHard;if(S->StoryRoom!=Room_||S->HostWho!=Host_){S->StoryRoom=Room_;S->HostWho=Host_;S->ForceNetUpdate();}}
 else if(S->District<0&&P->GetNetMode()==NM_Standalone&&(Screen==Main||Screen==MapSelect||Screen==Online))TaleRoom=false;
 Settle(P);const EScreen Next=Pick(P,S),Was=Screen;
 if(Next==Room&&RoomTale!=S->StoryRoom){if((RoomTale<0)!=(S->StoryRoom<0))Dirty=true;RoomTale=S->StoryRoom;}
 if(Next==Guide&&Screen!=Guide)Tab=Story::On(P)?1:0;
 if(Next==Settings&&Screen!=Settings){Tab=AskTab>=0?AskTab:P->Menu==7?2:P->Menu==5?1:0;AskTab=-1;}
 if((Next==Awards||Next==CrateShop||Next==Ranks)&&Screen!=Next)Tab=0;
 if(Screen==Results&&Next!=Results)Earned.Reset();
 if(Toss>=0){Toss+=FMath::Min(D,.05f);if(Next!=None||P->Life<=0||Toss>TossEnd){Toss=-1;Dirty=true;}}
 // The page stays where it is, so the fist goes through whatever was on the screen.
 if(Next==None&&Screen!=None&&Root->Held&&S->District>=0&&P->Life>0&&!Calm()&&!InDanger()&&!ACinema::Busy(P)&&FPlatformTime::Seconds()-Drew>Wait+.42){
  Toss=0;Screen=None;Age=0;Dirty=false;Steer=false;Root->Held=false;if(Popup||List){ClosePopup();CloseList();}Listening=Acts;Hot.Reset();Route=nullptr;
  Root->Body->SetVisibility(EVisibility::HitTestInvisible);
 }
 if(Next!=Screen||(Dirty&&Toss<0)){
  if(Next!=Screen){Age=0;Entered=FPlatformTime::Seconds();DrawnFrames=0;Steer=false;if(Popup||List){ClosePopup();CloseList();}Listening=Acts;}
  if(Next==Loading&&Screen!=Loading&&!Departing()){TipIndex=FMath::Rand();Part=ShownPart=0;}
  Hot.Reset();Route=nullptr;Screen=Next;Dirty=false;Root->Page(Build(Screen),Screen,S->District>=0&&!ACinema::Busy(P)&&(Screen==Pause||Screen==Settings||Screen==Guide||Screen==Awards||Screen==Career||Screen==Statistics));
 }
 if(Screen==Ranks)BoardsStep();
 if(Screen==Career)CaseStep(P,D);else if(Was==Career)CaseClose();
 Trace();
 Announce(P,S,D);
 Age+=D;if(Screen==Loading)DrawnFrames++;ShownPart=FMath::FInterpTo(ShownPart,Part,D,9);
 // The loading screen clears away once the match has drawn a few frames behind it.
 Root->Body->SetRenderOpacity(Screen==Loading&&LoadedAt>0?FMath::Clamp(1-float(FPlatformTime::Seconds()-LoadStart-LoadedAt-.25)/.3f,0.f,1.f):1.f);
 FHitWarn::Step(this,P,S,D); // attacked with a page open
 if(PC&&!P->NameEditor.IsValid()&&Toss<0)Navigate(PC);
 SetStage(P,S,D);
}
// Achievements wait here until there is a quiet corner of the screen to show them in.
void ULitUI::Announce(ARunner* P,AField* S,float D){
 if(S->District<0)Earned.Reset();
 int32 New=-1;while(TakeFeat(New)){Waiting.Add(New);Earned.AddUnique(New);}
 StageStep(this,P,S,D,Waiting);
}
void ULitUI::SetStage(ARunner* P,AField* S,float D){
 const auto PC=Cast<APlayerController>(P->GetController());
 if(S->District>=0||(Screen==Loading&&DrawnFrames>1)){
  if(auto Old=Stage.Get()){if(PC&&PC->GetViewTarget()==Old)PC->SetViewTarget(P);Old->Destroy();GEngine->ForceGarbageCollection(true);}Stage=nullptr;Curtain=1;WantMap=-1;return;
 }
 if(Screen==Loading||Screen==Credit||!PC)return;
 const auto Link=ULobbyLink::Get(P);
 const bool Two=Screen==Tale||(Screen==Room&&S->StoryRoom>=0); // Fields and Tompkins, on the wet street where it begins
 const int32 Asked_=Two?6:Screen==Crew&&Link&&Link->Lobby?Link->Lobby:Screen==Online||Screen==MapSelect?MapAt(P->PreviewChoice):Prefs().Map,Map=WholeLine(Asked_)?Night::LineOrder[0]:Asked_; // where the line starts
 if(Map!=WantMap){WantMap=Map;WantFor=0;}WantFor+=D;
 const bool Right=Stage.IsValid()&&Stage->District==Map;
 Curtain=FMath::FInterpConstantTo(Curtain,Right&&Stage->GetGameTimeSinceCreation()>.25f?0.f:1.f,D,Right?1.6f:Calm()?20.f:5.f);
 if(!Right&&Curtain>=1&&WantFor>.12f&&Age>.05f){
  // The old set goes first and the next is built a moment later, still behind the curtain. Both in one frame may crash the
  // engine: it frees ray tracing geometry on a worker thread while the render thread is listing the new geometry.
  if(auto Old=Stage.Get()){if(PC->GetViewTarget()==Old)PC->SetViewTarget(P);Old->Destroy();GEngine->ForceGarbageCollection(true);Stage=nullptr;WantFor=0;return;}
  FActorSpawnParameters How;How.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  auto New=P->GetWorld()->SpawnActor<AMenuStage>(AMenuStage::StaticClass(),FTransform::Identity,How);Stage=New;if(New)New->Build(P,Map);
 }
 if(auto Now=Stage.Get()){
  if(PC->GetViewTarget()!=Now)PC->SetViewTarget(Now);
  Now->Show(Two?AMenuStage::Pair:Screen==Loadout?AMenuStage::Bench:Screen==Survivor?AMenuStage::Mirror:Screen==Crew||Screen==Room?AMenuStage::Squad:Screen==MapSelect||Screen==Online||Screen==Settings||Screen==Guide||Screen==Awards||Screen==Career||Screen==Statistics||Screen==Ranks?AMenuStage::Clear:AMenuStage::Camp);
  if(Screen==Loadout)Now->Exhibit(Item);
  TArray<AMenuStage::FMate> Who;
  if(Screen==Crew&&Link)for(int32 i=0;i<FMath::Clamp(Link->Max,1,8);i++)Who.Add({Link->Seats.IsValidIndex(i),Link->Seats.IsValidIndex(i)&&Link->Seats[i].Ready,Link->Seats.IsValidIndex(i)&&Link->Seats[i].You?Prefs().Look:-1});
  else if(Screen==Room&&!Two){const int32 N=S->PlayerArray.Num();TArray<ARunner*> All;for(TActorIterator<ARunner> R(P->GetWorld());R;++R)if(R->GetPlayerState()||*R==P)All.Add(*R);All.Sort([P](const ARunner& A,const ARunner& B){return &A==P&&&B!=P;}); // the order the name plates use
   for(int32 i=0;i<2;i++)Who.Add({i<N,i<N,!All.IsValidIndex(i)?-1:All[i]==P?Prefs().Look:All[i]->Figure<Night::LookCount?int32(All[i]->Figure):-1});}
  if(Who.Num())Now->Muster(Who);
 }
}
// In scripted runs the log tells which page is up and what the arrow keys have reached.
static FString Said(const TSharedRef<SWidget>& W){
 if(W->GetType()==FName(TEXT("STextBlock"))){const FString S=StaticCastSharedRef<STextBlock>(W)->GetText().ToString();if(!S.IsEmpty())return S;}
 if(auto All=W->GetChildren())for(int32 i=0;i<All->Num();i++){const FString S=Said(All->GetChildAt(i));if(!S.IsEmpty())return S;}
 return FString();
}
void ULitUI::Trace(){
 static const bool On=FCString::Stristr(FCommandLine::Get(),TEXT("-LitRun="))!=nullptr;if(!On)return;
 const auto H=Steer?Hot.Pin():nullptr;const FString Now=FString::Printf(TEXT("page %d%s%s"),int32(Screen),Popup?TEXT(" box"):TEXT(""),H?*(TEXT(" at ")+Said(H.ToSharedRef())):TEXT(""));
 if(Now!=Traced){Traced=Now;UE_LOG(LogTemp,Display,TEXT("MENU %s"),*Now);}
}
// ---- the arrow keys
void ULitUI::Navigate(APlayerController* PC){
 const auto Hit=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
 if(Listening<Acts){
  if((Listened+=.016f)<.05f)return;
  if(Hit(EKeys::Escape)){Listening=Acts;CloseList();return;}
  TArray<FKey> All;EKeys::GetAllKeys(All);for(const FKey& K:All)if(Bindable(K)&&Hit(K)){Bind(EAct(Listening),K);Sound(TEXT("MenuSelect"),1.8f);Listening=Acts;CloseList();return;}
  return;
 }
 // On a gamepad the right hand button is the way back.
 if(Hit(EKeys::Gamepad_FaceButton_Right)){if(List)CloseList();else if(Popup)ClosePopup();else if(Screen==Tale||Screen==Credit||Screen==Ranks||Screen==MapSelect||Screen==Online||(Field.IsValid()&&Field->District<0&&(Screen==Settings||Screen==Guide||Screen==Loadout||Screen==Awards||Screen==Career||Screen==Survivor||Screen==Statistics)))Click(9);return;}
 if(Hit(EKeys::Escape)){if(List){CloseList();return;}if(Popup){ClosePopup();return;}}
 if(Screen==None||Screen==Loading)return;
 int32 X=int32(Hit(EKeys::Right)||Hit(EKeys::Gamepad_DPad_Right))-int32(Hit(EKeys::Left)||Hit(EKeys::Gamepad_DPad_Left)),Y=int32(Hit(EKeys::Down)||Hit(EKeys::Gamepad_DPad_Down))-int32(Hit(EKeys::Up)||Hit(EKeys::Gamepad_DPad_Up));
 // Held arrows repeat, which matters most on sliders.
 const int32 HX=int32(PC->IsInputKeyDown(EKeys::Right))-int32(PC->IsInputKeyDown(EKeys::Left)),HY=int32(PC->IsInputKeyDown(EKeys::Down))-int32(PC->IsInputKeyDown(EKeys::Up));
 if(X||Y)Repeat=.38f;else if(HX||HY){if((Repeat-=FApp::GetDeltaTime())<=0){Repeat=.07f;X=HX;Y=HY;}}
 auto Now=Hot.Pin();
 if(Hit(EKeys::Enter)||Hit(EKeys::Gamepad_FaceButton_Bottom)){if(Steer&&Now)Now->Press();return;}
 if(!X&&!Y)return;
 TArray<TSharedRef<SLitHot>> All;Root->Hots(All);if(All.IsEmpty())return;
 if(!Now||!Steer||!All.ContainsByPredicate([&](const TSharedRef<SLitHot>& W){return W==Now;})){
  if(!Now){auto First=All.FindByPredicate([](const TSharedRef<SLitHot>& W){return W->Usable();});if(!First)return;Now=*First;Hot=Now;Steer=true;Sound(TEXT("MenuHover"),1.6f);return;}
  Steer=true;
 }
 if(Route){TSharedPtr<SLitHot> To;if(Route(Now,X,Y,To)){if(To&&To!=Now){Hot=To;Steer=true;Sound(TEXT("MenuHover"),1.6f);}return;}}
 if(X&&Now->Adjust(X)){Sound(TEXT("MenuHover"),1.1f);return;}
 const auto Mid=[](const TSharedPtr<SLitHot>& W){return FVector2D(W->GetTickSpaceGeometry().GetAbsolutePositionAtCoordinates(FVector2f(.5f,.5f)));};
 const auto Half=[](const TSharedPtr<SLitHot>& W){return FVector2D(W->GetTickSpaceGeometry().GetAbsoluteSize())*.5;};
 const FVector2D From=Mid(Now),Way(X,X?0:Y),HalfFrom=Half(Now);double Best=1e12;TSharedPtr<SLitHot> To;
 for(auto& W:All){
  if(W==Now||W->Listed||!W->Usable())continue;const FVector2D Off=Mid(W)-From,H=Half(W);const double Along=Off|Way;if(Along<4)continue;
  // Distance sideways only counts past the edges of the two boxes, so wide buttons line up with narrow ones.
  const double Side=X?FMath::Max(0.,FMath::Abs(Off.Y)-H.Y-HalfFrom.Y):FMath::Max(0.,FMath::Abs(Off.X)-H.X-HalfFrom.X);
  // On the campaign page left and right stay in the row while it goes on.
  const double Score=Along+Side*3.5+(X?FMath::Abs(Off.Y):FMath::Abs(Off.X))*.15+(X&&Side>0&&Screen==Tale?HalfFrom.X*4:0);if(Score<Best){Best=Score;To=W;}
 }
 if(To){Hot=To;Steer=true;Sound(TEXT("MenuHover"),1.6f);}
}
void ULitUI::Listen(EAct A){
 Listening=A;Listened=0;List=true;
 // Mouse buttons are swallowed by the menu, so catch them here.
 Root->Pop(SNew(SBorder).BorderImage(Brush().White).BorderBackgroundColor(FLinearColor(0,0,0,.35f)).OnMouseButtonDown_Lambda([this](const FGeometry&,const FPointerEvent& E){
  if(Listening<Acts&&Bindable(E.GetEffectingButton())){Bind(EAct(Listening),E.GetEffectingButton());Sound(TEXT("MenuSelect"),1.8f);}Listening=Acts;CloseList();return FReply::Handled();}));
}
void ULitUI::OpenList(TSharedRef<SWidget>,FVector2D Corner,float Width,const TArray<FString>& Options,int32 Now,TFunction<void(int32)> Set){
 auto Rows=SNew(SVerticalBox);const TWeakObjectPtr<ULitUI> Weak(this);TSharedPtr<SLitHot> Chosen;
 for(int32 i=0;i<Options.Num();i++){auto B=Button(0,T(Options[i]),ELook::Quiet,21,FMargin(16,9),[Weak,Set,i]{if(auto U=Weak.Get())U->CloseList();Set(i);},true,FText_(),i==Now);if(i==Now)Chosen=B;Rows->AddSlot().AutoHeight()[B];}
 const FVector2D At=Root->ToLocal(Corner);const float High=Options.Num()*46.f+16,Y=FMath::Max(12.,At.Y+High>1060?At.Y-High-46:At.Y);List=true;
 Root->Pop(SNew(SOverlay)
  +SOverlay::Slot()[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBrush")).OnMouseButtonDown_Lambda([Weak](const FGeometry&,const FPointerEvent&){if(auto U=Weak.Get())U->CloseList();return FReply::Handled();})]
  +SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(At.X,Y,0,0)[SNew(SBorder).BorderImage(Brush().Plate).BorderBackgroundColor(FLinearColor(.0045f,.004f,.0035f,.985f)).Padding(FMargin(4,8))[SNew(SBox).WidthOverride(Width-8)[Rows]]]);
 Hot=Chosen; // arrows start from the current choice
}
void ULitUI::CloseList(){if(List)Shut=GFrameCounter;List=false;if(Root)Root->Pop(nullptr);}
void ULitUI::OpenPopup(TSharedRef<SWidget> W,TSharedPtr<SWidget> Focus_){
 Popup=true;Hot.Reset();Root->Over(W);
 if(Focus_)if(auto P=Me.Get())if(auto PC=Cast<APlayerController>(P->GetController())){FInputModeGameAndUI Mode;Mode.SetWidgetToFocus(Focus_);Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);PC->SetInputMode(Mode);FSlateApplication::Get().SetKeyboardFocus(Focus_,EFocusCause::SetDirectly);}
}
void ULitUI::ClosePopup(){
 if(!Popup)return;Popup=false;Shut=GFrameCounter;if(Root)Root->Over(SNew(SBox).Visibility(EVisibility::Collapsed));Hot.Reset();if(auto P=Me.Get())P->MouseReady=false; // hands the keyboard back to the game view
 FSlateApplication::Get().SetAllUserFocusToGameViewport();
}
// ---- loading
void ULitUI::Depart(int32 Map,bool Endless,int32 Hard){
 if(Going>=0)return;Going=LoadMap=Map;LoadChapter=Story::Start().On?Story::Start().Chapter:-1;LoadEndless=Endless;LoadDifficulty=Hard;TipIndex=FMath::Rand();Part=ShownPart=0;Doing=TEXT("Heading out");LoadedAt=-1;LoadStart=FPlatformTime::Seconds();
}
bool ULitUI::Drawn() const{return Screen==Loading&&DrawnFrames>3&&Age>(Calm()?.1f:.42f);}
void ULitUI::Pump(){
 static bool Inside=false;static double Last=0;const double Now=FPlatformTime::Seconds();if(Inside||Now-Last<.028)return;
 Inside=true;FSlateApplication::Get().Tick(ESlateTickType::TimeAndWidgets);Last=FPlatformTime::Seconds();Inside=false;
}
void ULitUI::Step(AField* S,float Part_,const TCHAR* What){
 auto U=Get();if(!U||Hosted()||!U->Root.IsValid()||!S||S->GetGameInstance()!=U->GetGameInstance())return;
 if(auto V=S->GetWorld()->GetGameViewport())if(!U->Root->GetParentWidget().IsValid())V->AddViewportWidgetContent(U->Root.ToSharedRef(),50);
 if(U->Screen!=Loading){
  const auto Tale_=ACampaign::Of(S);if(S->Swapping&&!(Tale_&&Tale_->Veil==2))return; // the next town is built around a train that is already under way. The campaign also changes towns in the dark, and then its next chapter is announced here
  U->LoadMap=S->Transit?Night::TransitMap:S->District;U->LoadEndless=S->Marathon||EndlessOnly(S->District);U->LoadDifficulty=S->Difficulty;U->LoadChapter=S->Chapter<0?-1:Tale_?int32(Tale_->Chapter):S->Chapter;U->TipIndex=FMath::Rand();U->LoadStart=FPlatformTime::Seconds();U->Screen=Loading;U->Entered=FPlatformTime::Seconds();U->Age=1;U->Root->Page(Build(Loading),Loading);
 }
 U->Part=U->ShownPart=Part_;U->Doing=What;U->Pump();
}
void ULitUI::Done(){auto U=Get();if(U&&U->Screen==Loading)U->Loaded();}
void ULitUI::Loaded(){
 // Scripted runs count their seconds from here and go on at once, unless this wait is what they are for.
 static const bool Test=FParse::Param(FCommandLine::Get(),TEXT("LitTest"))&&!FParse::Param(FCommandLine::Get(),TEXT("LitSettle"));
 Part=1;LoadedAt=float(FPlatformTime::Seconds()-LoadStart);SettleFrom=0;Settled=Test||!FApp::CanEverRender();
}
// The first pictures of a town make its shaders and can take seconds. The page stays until they run smoothly, but never for long:
// alone the match stands still behind it (Ward.cpp), with others it goes on, and a scene must not be missed.
void ULitUI::Settle(ARunner* P){
 if(!Settling())return;const double T=FPlatformTime::Seconds();static uint32 Begun=0;const uint32 Open=PipelineStateCache::NumActivePrecacheRequests();if(SettleFrom<=0){SettleFrom=T;Begun=Open;}
 const double Most=P->GetNetMode()==NM_Standalone?12:ACinema::Busy(P)?1.5:4;const bool Rough=FApp::GetDeltaTime()>.1||(Open>0&&T-SettleFrom<3); // open requests alone hold it only briefly, the engine may go on with its own for long
 if(T-SettleFrom<Most){if(Rough){LoadedAt=float(T-LoadStart);return;}if(T-LoadStart-LoadedAt<.25)return;}
 Settled=true;LoadedAt=float(T-LoadStart-.25);UE_LOG(LogTemp,Display,TEXT("LOADING first pictures took %.1f s%s, open shader requests %u at first, %u now"),T-SettleFrom,T-SettleFrom<Most?TEXT(""):TEXT(", not smooth yet"),Begun,Open);
}
// ---- one quiet question to GitHub per run: is there a newer release?
static int64 Order(const FString& V){TArray<FString> N;FString(V).Replace(TEXT("v"),TEXT("")).ParseIntoArray(N,TEXT("."));int64 O=0;for(int32 i=0;i<3;i++)O=O*10000+(N.IsValidIndex(i)?FCString::Atoi(*N[i]):0);return O;}
void ULitUI::AskForUpdate(){
 Asked=true;const FString Line(FCommandLine::Get());FString Fake;if(Lit::TestCopy())return; // nothing it could do about a newer one
 const TWeakObjectPtr<ULitUI> Weak(this);const auto Judge=[Weak](FString Tag){if(auto U=Weak.Get())if(Order(Tag)>Order(Version())){U->NewVersion=Tag.StartsWith(TEXT("v"))?Tag.Mid(1):Tag;UE_LOG(LogTemp,Display,TEXT("UPDATE available %s"),*U->NewVersion);}};
 if(FParse::Value(*Line,TEXT("LitNewest="),Fake)){Judge(Fake);return;} // -LitNewest=9.9.9 shows the badge for a test
 if(Line.Contains(TEXT("-Lit"))||Line.Contains(TEXT("-Arena="))||GIsEditor)return;
 auto Ask=FHttpModule::Get().CreateRequest();Ask->SetURL(TEXT("https://api.github.com/repos/jthy10/stay-lit/releases/latest"));Ask->SetVerb(TEXT("GET"));Ask->SetHeader(TEXT("User-Agent"),TEXT("StayLit"));Ask->SetHeader(TEXT("Accept"),TEXT("application/vnd.github+json"));Ask->SetTimeout(12);
 Ask->OnProcessRequestComplete().BindLambda([Judge](FHttpRequestPtr,FHttpResponsePtr R,bool Ok){
  if(!Ok||!R.IsValid()||R->GetResponseCode()!=200)return;TSharedPtr<FJsonObject> J;const auto Reader=TJsonReaderFactory<>::Create(R->GetContentAsString());FString Tag;
  if(FJsonSerializer::Deserialize(Reader,J)&&J.IsValid()&&J->TryGetStringField(TEXT("tag_name"),Tag))Judge(Tag);});
 Ask->ProcessRequest();
}
// ---- the root
void SLitScale::Construct(const FArguments& A){SetVisibility(EVisibility::SelfHitTestInvisible);ChildSlot[SNew(SDPIScaler).Visibility(EVisibility::SelfHitTestInvisible).DPIScale_Lambda([this]{return Scale;})[A._Content.Widget]];}
void SLitScale::Tick(const FGeometry& G,const double,const float){const FVector2D S(G.GetLocalSize());if(S.X>8&&S.Y>8)Scale=float(FMath::Min(S.X/1920,S.Y/1080));}
void SLitRoot::Construct(const FArguments&){
 SetVisibility(EVisibility::SelfHitTestInvisible);
 ChildSlot[SNew(SLitScale)[SAssignNew(Layers,SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
  +SOverlay::Slot()[SAssignNew(Body,SBox).Visibility(EVisibility::SelfHitTestInvisible)]
  +SOverlay::Slot()[SNew(SBox).Visibility_Lambda([]{return StageUp()?EVisibility::HitTestInvisible:EVisibility::Collapsed;})[Toast()]]
  +SOverlay::Slot()[SAssignNew(Dialog,SBox).Visibility(EVisibility::SelfHitTestInvisible)]
  +SOverlay::Slot()[SAssignNew(Drop,SBox).Visibility(EVisibility::SelfHitTestInvisible)]
  +SOverlay::Slot()[WarnSheet()]]];
}
void SLitRoot::Page(TSharedRef<SWidget> W,ULitUI::EScreen S,bool OnTablet){
 const bool Fresh=!Held;Held=OnTablet;
 if(OnTablet&&Fresh)if(auto U=ULitUI::Get()){const auto P=U->Me.Get();U->Wait=Calm()||!P||!P->View->GetVisibleFlag()?0.f:.36f;U->Drew=FPlatformTime::Seconds();} // one hand has to let go of the gun first
 Body->SetVisibility(EVisibility::SelfHitTestInvisible);
 if(S==ULitUI::None){Body->SetContent(SNew(SBox).Visibility(EVisibility::Collapsed));return;}
 if(OnTablet){Body->SetContent(Tablet(W,Fresh));return;}
 // The invisible sheet keeps clicks between buttons away from the game.
 Body->SetContent(SNew(SOverlay)
  +SOverlay::Slot()[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBrush")).OnMouseButtonDown_Lambda([](const FGeometry&,const FPointerEvent&){return FReply::Handled();})]
  +SOverlay::Slot()[Backdrop()]+SOverlay::Slot()[W]+SOverlay::Slot()[Sparks()]);
}
void SLitRoot::Over(TSharedRef<SWidget> W){Dialog->SetContent(W);}
void SLitRoot::Pop(TSharedPtr<SWidget> W){Drop->SetContent(W?W.ToSharedRef():StaticCastSharedRef<SWidget>(SNew(SBox).Visibility(EVisibility::Collapsed)));}
FVector2D SLitRoot::ToLocal(FVector2D A) const{return FVector2D(Layers->GetTickSpaceGeometry().AbsoluteToLocal(A));}
static void Gather(const TSharedRef<SWidget>& W,TArray<TSharedRef<SLitHot>>& Out){
 if(!W->GetVisibility().IsVisible())return;static const TSet<FName> Kinds={TEXT("SLitHot"),TEXT("SLitSlider"),TEXT("SLitToggle"),TEXT("SLitPick"),TEXT("SLitBind")};
 if(Kinds.Contains(W->GetType())){Out.Add(StaticCastSharedRef<SLitHot>(W));return;}
 if(auto C=W->GetChildren())for(int32 i=0;i<C->Num();i++)Gather(C->GetChildAt(i),Out);
}
void SLitRoot::Hots(TArray<TSharedRef<SLitHot>>& Out) const{for(auto& B:{Drop,Dialog,Body}){Gather(B.ToSharedRef(),Out);if(Out.Num())return;}}
// Test steps that go through the same input path as a real mouse and keyboard.
bool ULitUI::Script(const FString& Verb,const FString& Value){
 if(Verb==TEXT("tale")){TArray<FString> V;Value.ParseIntoArrayWS(V);TaleRoom=true;TaleChapter=V.Num()?FMath::Clamp(FCString::Atoi(*V[0]),1,int32(Story::Chapters))-1:0;TaleWho=V.Num()>1&&V[1]==TEXT("2")?Story::Tompkins:Story::Fields;return true;} // makes the private room one of the campaign: tale chapter who
 if(Verb==TEXT("tab")){Tab=FCString::Atoi(*Value);Rebuild();return true;}
 if(Verb==TEXT("item")){Item=FCString::Atoi(*Value);Rebuild();return true;}
 if(!FSlateApplication::IsInitialized())return false;auto& App=FSlateApplication::Get();
 if(Verb==TEXT("key")){const FKey K(*Value);const FKeyEvent E(K,FModifierKeysState(),App.GetUserIndexForKeyboard(),false,0,0);App.ProcessKeyDownEvent(E);App.ProcessKeyUpEvent(E);return true;}
 if(Verb==TEXT("down")||Verb==TEXT("up")){const FKeyEvent E(FKey(*Value),FModifierKeysState(),App.GetUserIndexForKeyboard(),false,0,0);if(Verb==TEXT("down"))App.ProcessKeyDownEvent(E);else App.ProcessKeyUpEvent(E);return true;} // a key that is held for a while
 if(Verb==TEXT("type")){for(const TCHAR C:Value){const FCharacterEvent E(C,FModifierKeysState(),App.GetUserIndexForKeyboard(),false);App.ProcessKeyCharEvent(E);}return true;}
 if(Verb!=TEXT("tap")&&Verb!=TEXT("hover"))return false;
 FString X,Y;if(!Root.IsValid()||!Value.Split(TEXT(" "),&X,&Y))return true;
 const auto& G=Root->GetTickSpaceGeometry();const FVector2D At=FVector2D(G.LocalToAbsolute(FVector2f(FCString::Atof(*X)/1920.f,FCString::Atof(*Y)/1080.f)*FVector2f(G.GetLocalSize())));
 const auto Event=[&](const TSet<FKey>& Down){return FPointerEvent(0,FSlateApplicationBase::CursorPointerIndex,At,At-FVector2D(1,0),Down,EKeys::LeftMouseButton,0,FModifierKeysState());};
 App.SetCursorPos(At);App.ProcessMouseMoveEvent(Event({}));
 if(Verb==TEXT("tap")){App.ProcessMouseButtonDownEvent(nullptr,Event({EKeys::LeftMouseButton}));App.ProcessMouseButtonUpEvent(Event({}));}
 UE_LOG(LogTemp,Display,TEXT("MENU %s %s"),*Verb,*Value);return true;
}
