#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Widgets/SCompoundWidget.h"
#include "LitPrefs.h"
#include "LitUI.generated.h"
class ARunner;class AField;class AMenuStage;class ULobbyLink;class SLitHot;class SLitRoot;
// Owns the menus. ARunner calls Frame() every tick and then asks for the click, so the game
// keeps deciding what each choice does and scripted clicks work with or without a screen.
UCLASS()
class ULitUI : public UGameInstanceSubsystem {
 GENERATED_BODY()
public:
 enum EScreen:uint8 {None,Main,MapSelect,Loadout,Guide,Settings,Online,Crew,Room,Pause,CrateShop,Results,Loading,Awards,Career,Survivor,Statistics};
 static ULitUI* Get();
 static ULitUI* Get(const UObject* Owner);
 virtual void Initialize(FSubsystemCollectionBase& Collection) override;
 virtual void Deinitialize() override;
 void Frame(ARunner* P,AField* S,float D);
 int32 TakeClick(){const int32 C=Pending;Pending=0;return C;}
 void Click(int32 Id){Pending=Id;}
 bool Script(const FString& Verb,const FString& Value); // extra -LitRun steps: tap x y, key Name, tab n, item n
 // A list, dialog or key capture is open, so the game should leave the keyboard alone.
 bool Modal() const;
 // The highlight is being moved with the arrow keys, so Enter belongs to it.
 bool Steering() const {return Steer;}
 bool Bright(const SLitHot* W) const;
 void Hover(TSharedRef<SLitHot> W,bool In);
 void Sound(const TCHAR* Name,float Volume,float Pitch=1);
 void OpenList(TSharedRef<SWidget> Owner,FVector2D Corner,float Width,const TArray<FString>& Options,int32 Now,TFunction<void(int32)> Set);
 void CloseList();
 void OpenPopup(TSharedRef<SWidget> W,TSharedPtr<SWidget> Focus=nullptr);
 void ClosePopup();
 void Listen(Lit::EAct A);
 int32 Listening=Lit::Acts;
 void Rebuild(){Dirty=true;} // after a change of text size or colours
 // Loading: Depart shows the screen, Ready says it has been drawn, Step reports real progress.
 void Depart(int32 District,bool Endless,int32 Difficulty);
 bool Departing() const {return Going>=0;}
 bool Drawn() const;
 int32 Arrive(){const int32 G=Going;Going=-1;return G;}
 static void Step(AField* S,float Part,const TCHAR* What);
 static void Done();
 void Loaded();
 float Part=0,ShownPart=0;FString Doing;int32 LoadMap=6,LoadDifficulty=1,TipIndex=0;bool LoadEndless=true;

 EScreen Screen=None;
 int32 Tab=0;              // settings page, group of achievements, or page of the crate
 int32 Item=2;             // loadout: 0-4 guns, 5-8 upgrades, 9-13 perks, 14-17 gun upgrades
 float Age=0;              // seconds on this screen
 // Done with the tablet: seconds since it was put away, or -1. It is punched, breaks, and is thrown.
 float Toss=-1;
 static constexpr float Smash=.46f,LetGo=.86f,Free=1.02f,TossEnd=1.3f; // the fist lands; it leaves the hand; the gun is back; all gone
 float Wait=0;double Drew=0; // how long the hand is on its way to the pocket, and when it went there
 bool Handful() const {return Toss>=0&&Toss<Free;}
 double Entered=0;
 FString NewVersion;       // set only when a newer release exists
 TWeakObjectPtr<ARunner> Me;TWeakObjectPtr<AField> Field;
 AMenuStage* Scene() const;
 float Curtain=1;          // how far the scene is faded out behind the menu
 TWeakPtr<SLitHot> Focus() const {return Hot;}
 // A page with a scrolling list moves the highlight itself. False leaves it to the usual search.
 TFunction<bool(const TSharedPtr<SLitHot>&,int32,int32,TSharedPtr<SLitHot>&)> Route;
 static constexpr float ToastStay=5.9f;
 int32 Toast=-1;float ToastAge=0; // the achievement being announced
 TArray<int32> Earned;     // this match, oldest first
private:
 EScreen Pick(ARunner* P,AField* S) const;
 void Navigate(class APlayerController* PC);
 void SetStage(ARunner* P,AField* S,float D);
 void AskForUpdate();
 void Pump();
 void Announce(ARunner* P,AField* S,float D);
 TArray<int32> Waiting;
 TSharedPtr<SLitRoot> Root;
 TWeakPtr<SLitHot> Hot;
 FDelegateHandle Arrived;bool Steer=false,Dirty=false,Applied=false,Asked=false,Popup=false,List=false;
 int32 Pending=0,Going=-1,DrawnFrames=0,WantMap=-1,PassiveLink=0;float LoadedAt=-1,Listened=0,WantFor=0,Repeat=0;double LoadStart=0;
 UPROPERTY() TWeakObjectPtr<AMenuStage> Stage;
};
// Scales a 1080 line layout to whatever the window is, so every screen is drawn once.
class SLitScale : public SCompoundWidget {
public:
 SLATE_BEGIN_ARGS(SLitScale){} SLATE_DEFAULT_SLOT(FArguments,Content) SLATE_END_ARGS()
 void Construct(const FArguments& A);
 virtual void Tick(const FGeometry& G,const double,const float) override;
 float Scale=1;
};
class SLitRoot : public SCompoundWidget {
public:
 SLATE_BEGIN_ARGS(SLitRoot){} SLATE_END_ARGS()
 void Construct(const FArguments&);
 void Page(TSharedRef<SWidget> W,ULitUI::EScreen S,bool OnTablet=false);
 bool Held=false; // the tablet is already up
 void Over(TSharedRef<SWidget> W);   // dialogs and lists
 void Pop(TSharedPtr<SWidget> W);    // drop down list, on top of everything
 void Hots(TArray<TSharedRef<SLitHot>>& Out) const; // what the arrow keys can reach
 FVector2D ToLocal(FVector2D Absolute) const;
 TSharedPtr<class SBox> Body,Dialog,Drop;TSharedPtr<class SOverlay> Layers;
};
namespace Lit {
TSharedRef<SWidget> Build(ULitUI::EScreen S);
TSharedRef<SWidget> Backdrop();  // shade, smoke and grime behind a page
TSharedRef<SWidget> Tablet(TSharedRef<SWidget> Page,bool Fresh); // the pause pages, on the screen of a handheld
TSharedRef<SWidget> Toast();     // the achievement pop-up
void Chime(class AActor* Near,int32 Tier);
TSharedRef<SWidget> Sparks();    // drifting embers in front of the scene
void AskInvite();
void ConfirmQuit();
void ConfirmReset();
// Shared style for the two places that take typing.
const struct FEditableTextBoxStyle& Typing();
}
