// The account page of the first launch, the account in the settings, and the leaderboards. Included by LitScreens.cpp.
// Everything that talks to the server is behind ../Account.h; here it is only shown.
struct FForm {bool New=true,Show=false,Shift=false,Chosen=false,Open=false,Sent=false,Old=false;FString Name,Word,Said;int32 Where=0;}; // Said belongs under field Where. Sent: an answer is due. Old: something was changed since the answer, so it no longer counts. // New: a new account, not a log in. Chosen: opened from the settings
static FForm& Form(){static FForm F;return F;}
static TWeakPtr<SEditableTextBox> Typed[2];static TWeakPtr<SLitHot> Held_[2],SendIt;
static void WipeWord(){auto& W=Form().Word;if(W.Len())FMemory::Memzero(W.GetCharArray().GetData(),W.Len()*sizeof(TCHAR));W.Empty();Form().Show=false;}
// What is wrong, and under which field it belongs: 0 the name, 1 the password, 2 neither, below the button.
static FString Wrong(int32 i){
 const auto& F=Form();if(Account().Busy)return FString();if(F.Said.Len())return F.Where==i?F.Said:FString();const FString& E=Account().Error;if(F.Old||E.IsEmpty())return FString();
 const int32 At=E.Contains(TEXT("password"))?1:E.Contains(TEXT("name"))?0:2;if(At!=i)return FString();return i==0&&F.New&&E.Contains(TEXT("already"))?E+TEXT(" If it is you, choose LOG IN above."):E;
}
static void KeysBack(){if(auto P=Me())P->MouseReady=false;FSlateApplication::Get().SetAllUserFocusToGameViewport();} // the keyboard belongs to the game view again, and the arrow keys to the menu
static void TypeIn(int32 i){
 if(auto B=Typed[i].Pin())if(auto P=Me())if(auto PC=Cast<APlayerController>(P->GetController())){FInputModeGameAndUI Mode;Mode.SetWidgetToFocus(B);Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);PC->SetInputMode(Mode);FSlateApplication::Get().SetKeyboardFocus(B,EFocusCause::SetDirectly);UI()->Aim(Held_[i].Pin());}
}
static void SendForm(){
 auto& F=Form();if(Account().Busy)return;F.Name.TrimStartAndEndInline();F.Where=0;F.Said=AccountNameFault(F.Name);if(F.Said.IsEmpty()){F.Where=1;F.Said=F.New&&F.Word.Len()<8?FString(TEXT("That is too short. A password needs at least 8 characters.")):F.New?AccountWordFault(F.Word):F.Word.IsEmpty()?FString(TEXT("Type your password.")):FString();}
 if(F.Said.Len()){TypeIn(F.Where);return;}KeysBack();UI()->Aim(SendIt.Pin());F.Sent=true;F.Old=false;if(F.New)AccountCreate(F.Name,F.Word);else AccountLogin(F.Name,F.Word);
}
constexpr int32 NameMost=20,WordMost=72;
// Letters to pick with a gamepad. SHIFT changes what is on the keys, not where they are.
static void OpenKeys(int32 i){
 auto U=UI();if(!U)return;KeysBack();static const TCHAR* Small[]={TEXT("1234567890"),TEXT("qwertyuiop"),TEXT("asdfghjkl-"),TEXT("zxcvbnm_.!")};static const TCHAR* Large[]={TEXT("@#$%&*()+="),TEXT("QWERTYUIOP"),TEXT("ASDFGHJKL:"),TEXT("ZXCVBNM,?/")};
 const auto Value=[i]()->FString&{return i?Form().Word:Form().Name;};const int32 Most=i?WordMost:NameMost;Form().Shift=false;auto Rows=VB;TSharedPtr<SLitHot> First;
 Rows->AddSlot().AutoHeight().Padding(0,0,6,18)[SNew(SBorder).BorderImage(Brush().Plate).BorderBackgroundColor(FLinearColor(.016f,.014f,.012f)).Padding(FMargin(18,12))[Text(Live([Value,i]{const FString& V=Value();return (i&&!Form().Show?FString::ChrN(V.Len(),TEXT('*')):V).Right(44)+TEXT("_");}),EFace::Bold,28)]];
 for(int32 r=0;r<4;r++){auto Row=HB;for(int32 k=0;k<10;k++){
   auto B=Button(0,Live([r,k]{return FString::Chr((Form().Shift?Large:Small)[r][k]);}),ELook::Plain,26,FMargin(0,9),[Value,r,k,Most]{FString& V=Value();if(V.Len()<Most)V.AppendChar((Form().Shift?Large:Small)[r][k]);Form().Said.Reset();Form().Old=true;},true,FText_(),false,nullptr,HAlign_Center);
   if(r==1&&!k)First=B;Row->AddSlot().AutoWidth().Padding(0,0,6,6)[SNew(SBox).WidthOverride(76)[B]];}Rows->AddSlot().AutoHeight()[Row];}
 auto Foot=HB+HS[Button(0,T(TEXT("SHIFT")),ELook::Plain,24,FMargin(20,11),[]{Form().Shift=!Form().Shift;},true,FText_(),When([]{return Form().Shift;}))]
  +HS.Padding(8,0)[Button(0,T(TEXT("SPACE")),ELook::Plain,24,FMargin(40,11),[Value,Most]{FString& V=Value();if(V.Len()<Most)V.AppendChar(TEXT(' '));})]
  +HS[Button(0,T(TEXT("DELETE")),ELook::Plain,24,FMargin(20,11),[Value]{Value().LeftChopInline(1);Form().Said.Reset();Form().Old=true;})];
 if(i)Foot->AddSlot().AutoWidth().Padding(8,0,0,0)[Button(0,Live([]{return FString(Form().Show?TEXT("HIDE"):TEXT("SHOW"));}),ELook::Plain,24,FMargin(20,11),[]{Form().Show=!Form().Show;})];
 Foot->AddSlot().AutoWidth().Padding(16,0,0,0)[Button(0,T(TEXT("DONE")),ELook::Primary,26,FMargin(40,10),[i]{UI()->ClosePopup();UI()->Aim(i?SendIt.Pin():Held_[1].Pin());})];
 Rows->AddSlot().AutoHeight().Padding(0,8,0,0)[Foot];U->OpenPopup(Popup(T(i?TEXT("PASSWORD"):TEXT("USERNAME")),T(i?TEXT("At least 8 characters."):TEXT("3 to 20 letters and digits.")),Rows,900));U->Aim(First);
}
static TSharedRef<SWidget> Entry(int32 i,const TCHAR* Hint){
 TSharedPtr<SEditableTextBox> B;const auto Step=[](int32 To){if(To<0)return;if(To<2){TypeIn(To);return;}KeysBack();UI()->Aim(SendIt.Pin());};
 SAssignNew(B,SEditableTextBox).Style(&Typing()).HintText(T(Hint)).IsPassword(i?TAttribute<bool>::CreateLambda([]{return !Form().Show;}):TAttribute<bool>(false)).SelectAllTextWhenFocused(!i).ClearKeyboardFocusOnCommit(false)
  .Text_Lambda([i]{return T(i?Form().Word:Form().Name);}).OnTextChanged_Lambda([i](const FText& V){FString S=V.ToString();S.ReplaceInline(TEXT("\r"),TEXT(""));S.ReplaceInline(TEXT("\n"),TEXT(""));S.LeftInline(i?WordMost:NameMost);FString& Is=i?Form().Word:Form().Name;if(Is==S)return;Is=S;Form().Said.Reset();Form().Old=true;})
  .OnTextCommitted_Lambda([i,Step](const FText&,ETextCommit::Type C){if(C==ETextCommit::OnEnter){if(i)SendForm();else Step(1);}})
  .OnKeyDownHandler_Lambda([i,Step](const FGeometry&,const FKeyEvent& E){const FKey K=E.GetKey();
   if(K==EKeys::Tab){Step(E.IsShiftDown()?0:i+1);return FReply::Handled();}if(K==EKeys::Down||K==EKeys::Gamepad_DPad_Down){Step(i+1);return FReply::Handled();}if(K==EKeys::Up||K==EKeys::Gamepad_DPad_Up){if(i)Step(0);else{KeysBack();}return FReply::Handled();}
   if(K==EKeys::Gamepad_FaceButton_Bottom){OpenKeys(i);return FReply::Handled();}
   if(K==EKeys::Escape||K==EKeys::Gamepad_FaceButton_Right){KeysBack();UI()->Shut=GFrameCounter;return FReply::Handled();}return FReply::Unhandled();});
 Typed[i]=B;
 auto Hot=SNew(SLitHot).Look(ELook::Plain).Press([i]{auto P=Me();auto PC=P?Cast<APlayerController>(P->GetController()):nullptr;if(PC&&PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom))OpenKeys(i);else TypeIn(i);});
 Hot->SetContentHere(SNew(SBox).Padding(FMargin(3))[B.ToSharedRef()]);Held_[i]=Hot;auto Row=HB+SHorizontalBox::Slot().FillWidth(1)[Hot];
 if(i)Row->AddSlot().AutoWidth().Padding(10,0,0,0)[Button(0,Live([]{return FString(Form().Show?TEXT("HIDE"):TEXT("SHOW"));}),ELook::Plain,22,FMargin(18,14),[]{Form().Show=!Form().Show;},true,FText_(),When([]{return Form().Show;}),TEXT("eye"))];
 return Row;
}
static TSharedRef<SWidget> AccountPage(){
 const auto& F=Form();const auto& A=Account();
 const auto Leaf=[](const TCHAR* Name,bool New){return Button(0,T(Name),ELook::Tab,32,FMargin(18,10,18,13),[New]{Form().New=New;Form().Said.Reset();Form().Old=true;UI()->Rebuild();},true,FText_(),When([New]{return Form().New==New;}));};
 const FString Line=A.Carries&&!F.New?FString(TEXT("Your level, stats and achievements are waiting in your account. What you have done on this PC is added to them, nothing is lost.")):!F.New?FString(TEXT("Your level, stats and achievements are waiting in your account.")):A.Carries?FString::Printf(TEXT("Everything you have done on this PC comes along: level %d, %s kills and all the rest. Nothing is lost."),A.CarriesLevel,*Number(int32(A.CarriesKills))):FString(TEXT("It keeps your level, stats and achievements, and puts you on the leaderboards. You only do this once."));
 auto Send=Button(0,Live([]{return FString(Account().Busy?TEXT("ONE MOMENT..."):Form().New?TEXT("CREATE ACCOUNT"):TEXT("LOG IN"));}),ELook::Primary,44,FMargin(0,12),[]{SendForm();},When([]{return !Account().Busy;}),FText_(),false,nullptr,HAlign_Center);SendIt=Send;
 // Under each field there is room for what is wrong with it, so nothing jumps when it appears.
 const auto Bad=[](int32 i){return Text(Live([i]{return Wrong(i);}),EFace::Bold,20,FSlateColor(Red()),0,740);};
 return SNew(SOverlay)
 +OS.HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(72,40,0,0)[Logo(62)]
 +OS.HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(72,70,0,0)[SNew(SBox).WidthOverride(760)[Reveal(VB
  +VS[Head(F.New?TEXT("CREATE YOUR ACCOUNT"):TEXT("WELCOME BACK"),66)]
  +VS.Padding(-18,4,0,18)[HB+HS[Leaf(TEXT("NEW ACCOUNT"),true)]+HS.Padding(6,0)[Leaf(TEXT("LOG IN"),false)]]
  +VS.Padding(0,0,0,24)[Words(T(Line),23,740,Cream())]
  +VS.Padding(0,0,0,7)[Label(TEXT("USERNAME"))]+VS[Entry(0,TEXT("What other survivors call you"))]
  +VS.Padding(2,7,0,0)[SNew(SBox).MinDesiredHeight(27)[Bad(0)]]
  +VS.Padding(0,11,0,7)[Label(TEXT("PASSWORD"))]+VS[Entry(1,F.New?TEXT("At least 8 characters"):TEXT("Your password"))]
  +VS.Padding(2,8,0,0)[SNew(SOverlay)+OS[SNew(SBox).Visibility_Lambda([]{return Wrong(1).IsEmpty()?EVisibility::HitTestInvisible:EVisibility::Hidden;})[Words(T(F.New?TEXT("There is no e-mail, so a lost password can only be reset by hand on the server. Write it down, and use one you have nowhere else."):TEXT("There is no e-mail, so a lost password can only be reset by hand on the server.")),19,740)]]+OS[Bad(1)]]
  +VS.Padding(0,24,0,0)[Send]
  +VS.Padding(2,12,0,0)[SNew(SBox).MinDesiredHeight(44)[Bad(2)]]
  +VS.Padding(-14,6,0,0)[HB
   +HS[Button(0,T(F.Chosen?TEXT("STAY OFFLINE"):TEXT("PLAY OFFLINE")),ELook::Quiet,22,FMargin(14,9),[]{KeysBack();AccountOffline();},When([]{return !Account().Busy;}))]
   +HS.VAlign(VAlign_Center).Padding(8,0,0,0)[Words(T(TEXT("Everything works, and counts on this PC only. You can do this later in the settings.")),19)]],.03f)]];
}
bool AccountClick(ARunner* P,int32 Click,bool Enter){
 auto U=UI();auto& F=Form();if(!U||!P||P->GetNetMode()!=NM_Standalone||P->Patch.IsValid())return false;const auto& A=Account();
 if(P->Menu!=AccountMenu){
  if(A.State==EAccount::In&&A.Fresh&&P->Menu==0){P->Status=TEXT("Welcome, ")+A.Name;AccountSeen();} // the server took its time, and the page was gone already
  if(A.State!=EAccount::Ask)return false;F.Chosen=P->Menu==4;F.Open=false;F.Said.Reset();if(F.Name.IsEmpty())F.Name=A.Offer;if(F.Chosen)P->Status.Reset();P->Menu=AccountMenu;return true;}
 if(A.State!=EAccount::Ask){ // logged in, or offline by choice
  WipeWord();F.Said.Reset();KeysBack();P->Menu=F.Chosen?4:0;if(F.Chosen)U->AskTab=5;if(A.State==EAccount::In){F.Name.Reset();P->Status=(A.Fresh?TEXT("Welcome, "):TEXT("Logged in as "))+A.Name;AccountSeen();}else if(A.Error.Len())P->Status=A.Error;UE_LOG(LogTemp,Display,TEXT("ACCOUNT page done, state %d"),int32(A.State));return true;}
 if(F.Sent&&!A.Busy){F.Sent=false;if(!Wrong(0).IsEmpty())TypeIn(0);else if(!Wrong(1).IsEmpty())TypeIn(1);return true;} // the server said no: the cursor goes where it has to be changed
 if(U->Screen==ULitUI::Signup&&!F.Open&&U->Age>.3f){F.Open=true;TypeIn(F.Name.IsEmpty()?0:1);} // straight to what is missing
 else if(Enter&&!U->Steering()&&!U->Modal())TypeIn(F.Name.IsEmpty()?0:1);
 return true;
}
// From the settings and the leaderboards. Ward.cpp never gets to AccountClick on the settings page, so the page is opened right here.
static void ToAccount(bool New){
 auto& F=Form();AccountAsk();if(auto P=Me();P&&Account().State==EAccount::Ask){F.New=New;F.Chosen=P->Menu==4;F.Open=false;F.Said.Reset();if(F.Name.IsEmpty())F.Name=Account().Offer;P->Status.Reset();P->Menu=AccountMenu;}
}
// The name in the corner. It belongs to the account once there is one, and can only be changed without.
static TSharedRef<SWidget> NameTag(ELook Look,float Size,FMargin Pad){
 return Button(0,Live([]{return Account().State==EAccount::In?Account().Name:Me()->LocalDisplayName;}),Look,Size,Pad,[]{if(Account().State!=EAccount::In){UI()->Click(74);return;}Turn(4);UI()->AskTab=5;},When([]{return Account().State!=EAccount::In||UI()->Screen!=ULitUI::Room;}),FText_(),false,TEXT("player"));
}
// ---- in the settings
// What the account has to say about numbers it left on this PC. Empty as long as Account.h has no such field.
template<class V> static FString NoteOf(const V& A){if constexpr(requires{A.Note;})return A.Note;else return FString();}
static TSharedRef<SWidget> AccountPart(){
 const auto Is=[](EAccount S){return Seen([S]{return Account().State==S;});};const bool Here=!Playing();
 const auto Sent=[]{const int32 N=Account().Waiting;return N?FString::Printf(TEXT("%d %s will be sent when the server answers."),N,N==1?TEXT("result"):TEXT("results")):Account().Online?FString(TEXT("All your results are saved on the server.")):FString(TEXT("No connection to the server right now. You can play on."));};
 const auto AskOut=[]{UI()->OpenPopup(Popup(T(TEXT("LOG OUT?")),T(TEXT("Your progress is safe in the account. Log in again on this PC and what you play until then is added. You need your name and your password for that.")),HB
  +HS[Button(0,T(TEXT("LOG OUT")),ELook::Danger,34,FMargin(36,13),[]{UI()->ClosePopup();Form()=FForm();AccountLogout();ToAccount(false);})]+HS.Padding(14,0,0,0)[Button(0,T(TEXT("STAY LOGGED IN")),ELook::Primary,34,FMargin(40,13),[]{UI()->ClosePopup();})],680));};
 return SNew(SBox).WidthOverride(980)[VB
  +VS.Padding(20,10,0,0)[SNew(SBox).Visibility(Is(EAccount::In))[VB
   +VS[Label(TEXT("LOGGED IN AS"))]+VS.Padding(0,2,0,0)[Text(Live([]{return Account().Name;}),EFace::Head,56)]+VS.Padding(0,4,0,0)[Text(Live(Sent),EFace::Body,22,FSlateColor(Soft()))]
   +VS.Padding(0,10,0,0)[SNew(SBox).Visibility(Seen([]{return !NoteOf(Account()).IsEmpty();}))[Text(Live([]{return NoteOf(Account());}),EFace::Body,19,FSlateColor(Soft()),0,820)]]
   +VS[SNew(SBox).HeightOverride(24)]
   +VS[HB+HS[Button(0,T(TEXT("LOG OUT")),ELook::Danger,28,FMargin(28,13),AskOut,Here)]+HS.VAlign(VAlign_Center).Padding(20,0)[Words(T(Here?TEXT(""):TEXT("You can log out from the title screen.")),20)]]]]
  +VS.Padding(20,10,0,0)[SNew(SBox).Visibility(Is(EAccount::Offline))[VB
   +VS[Head(TEXT("PLAYING OFFLINE"),50)]+VS.Padding(0,4,0,24)[Words(T(TEXT("Everything counts on this PC only. An account keeps it on the server and puts you on the leaderboards, and it takes over what you have here.")),22,820)]
   +VS[HB+HS[Button(0,T(TEXT("CREATE ACCOUNT OR LOG IN")),ELook::Primary,30,FMargin(30,13),[]{ToAccount(true);},Here)]+HS.VAlign(VAlign_Center).Padding(20,0)[Words(T(Here?TEXT(""):TEXT("You can do this on the title screen.")),20)]]]]];
}
// ---- leaderboards
static TArray<TWeakPtr<SLitHot>> BoardNames;static TWeakPtr<SScrollBox> BoardList;
static void ShowBoard(int32 i){auto U=UI();if(!U||U->Tab==i)return;U->Tab=i;if(auto B=BoardList.Pin())B->SetScrollOffset(0);}
void BoardsStep(){
 static int32 Had=0,Rest=-1;static double Since_=0;AskBoards();auto U=UI();if(Had!=Boards().Num()){Had=Boards().Num();U->Rebuild();} // the names at the side come with the first answer
 // With the keys the list follows the highlight as soon as it rests on a name. The mouse only passes over them, it has to click.
 const auto At=U->Steering()?U->Focus().Pin():nullptr;const int32 i=At?BoardNames.IndexOfByPredicate([&](const TWeakPtr<SLitHot>& B){return B.Pin()==At;}):-1;
 if(i!=Rest){Rest=i;Since_=Now();}else if(i>=0&&Now()-Since_>.22)ShowBoard(i);
}
constexpr double BoardHigh=46;
static void DrawPlace(const FGeometry& G,FSlateWindowElementList& O,int32 L,float A,const FBoardRow& R,bool Own,bool Odd){
 const FVector2D S(G.GetLocalSize());if(Own)Box(O,L,G,Brush().White,FVector2D::ZeroVector,S,Fade(Ember(),.20f*A));else if(Odd)Box(O,L,G,Brush().White,FVector2D::ZeroVector,S,Fade(FLinearColor::White,.02f*A));
 if(Own)Box(O,L+1,G,Brush().White,FVector2D::ZeroVector,FVector2D(4,S.Y),Fade(Ember(),A));const bool Top=R.Place>0&&R.Place<4;const FLinearColor C=Own?FLinearColor::White:Top?Cream():Soft();
 const auto Put=[&](const FString& W,const FSlateFontInfo& F,double X,int32 Side,FLinearColor Is){const FVector2D M=Measure(W,F);Write(O,L+2,G,W,F,FVector2D(Side<0?X-M.X:X,(S.Y-M.Y)*.5),Fade(Is,A));};
 Put(R.Place?Number(R.Place):FString(TEXT("-")),Font(EFace::Head,Top?32:26),84,-1,Top?Ember():C);Put(R.Name,Font(EFace::Bold,23),124,1,C);Put(R.Line,Font(EFace::Body,20),560,1,Own?Cream():Soft());Put(R.Shown,Font(EFace::Bold,24),S.X-30,-1,C);
}
// The heads of a list: what stands small in the middle, and what it is ordered by.
static void Heads(FName Id,FString& Mid,FString& End){
 static const TCHAR* H[][3]={{TEXT("level"),TEXT("XP"),TEXT("LEVEL")},{TEXT("kills"),TEXT("TIME PLAYED"),TEXT("KILLS")},{TEXT("heads"),TEXT("SHARE OF KILLS"),TEXT("HEAD SHOTS")},{TEXT("bosses"),TEXT("TIME PLAYED"),TEXT("BOSSES")},{TEXT("transit"),TEXT("RIDES"),TEXT("HIGHEST WAVE")},{TEXT("story"),TEXT(""),TEXT("PROGRESS")}};
 for(const auto& R:H)if(Id==FName(R[0])){Mid=R[1];End=R[2];return;}if(Id.ToString().StartsWith(TEXT("map"))){Mid=TEXT("KILLS");End=TEXT("HIGHEST WAVE");}
}
static TSharedRef<SWidget> BoardsPage(){
 auto U=UI();U->Tab=FMath::Clamp(U->Tab,0,FMath::Max(0,Boards().Num()-1));const auto Get=[]()->const FBoard*{const auto U=UI();return U&&Boards().IsValidIndex(U->Tab)?&Boards()[U->Tab]:nullptr;};
 auto Names=VB;BoardNames.Reset();for(int32 i=0;i<Boards().Num();i++){auto B=Button(0,T(Boards()[i].Title),ELook::Plain,25,FMargin(20,9),[i]{ShowBoard(i);},true,FText_(),When([i]{return UI()->Tab==i;}));BoardNames.Add(B);Names->AddSlot().AutoHeight().Padding(0,0,0,4)[B];}
 static const FScrollBoxStyle Plain=FScrollBoxStyle().SetTopShadowBrush(FSlateNoResource()).SetBottomShadowBrush(FSlateNoResource()).SetLeftShadowBrush(FSlateNoResource()).SetRightShadowBrush(FSlateNoResource());
 auto List=SNew(SScrollBox).Style(&Plain).ScrollBarThickness(FVector2D(6,6)).AnimateWheelScrolling(!Calm()).WheelScrollMultiplier(3.f).AllowOverscroll(EAllowOverscroll::No);List->SetIsFocusable(false);BoardList=List;
 for(int32 k=0;k<50;k++)List->AddSlot()[SNew(SBox).HeightOverride(BoardHigh).Visibility(Seen([Get,k]{const auto B=Get();return B&&B->Rows.IsValidIndex(k);},EVisibility::HitTestInvisible))[SNew(SLitDraw).Paint([Get,k](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){const auto B=Get();if(B&&B->Rows.IsValidIndex(k))DrawPlace(G,O,L,A,B->Rows[k],B->Rows[k].You,k%2==1);})]];
 // Right goes into the list, up and down move it there, and past its ends they go on to the buttons.
 auto Pane=SNew(SLitHot).Look(ELook::Card).On(true).Press([]{});Pane->SetContentHere(List);Pane->Listed=true;const TWeakPtr<SScrollBox> W=List;const TWeakPtr<SLitHot> PaneW=Pane;
 U->Route=[W,PaneW,Get](const TSharedPtr<SLitHot>& From,int32 X,int32 Y,TSharedPtr<SLitHot>& To){
  auto B=W.Pin();auto Mine=PaneW.Pin();const auto D=Get();if(!B||!Mine)return false;
  if(From!=Mine){if(X>0&&From&&From->Id!=9&&D&&D->Rows.Num()){To=Mine;return true;}return false;}
  if(!Y){if(X<0&&BoardNames.IsValidIndex(UI()->Tab)){To=BoardNames[UI()->Tab].Pin();return To.IsValid();}return true;}const float At=B->GetScrollOffset(),End=B->GetScrollOffsetOfEnd();if(Y>0?At>=End-2:At<=2)return Y<0;B->SetScrollOffset(FMath::Clamp(At+float(Y*BoardHigh*4),0.f,End));return true;};
 const auto Say=[](TFunction<bool()> Is,FText_ Big,FText_ Small){return SNew(SBox).Visibility(Seen(Is)).HAlign(HAlign_Center).VAlign(VAlign_Center)[VB+VS.HAlign(HAlign_Center)[Text(Big,EFace::Head,40)]+VS.HAlign(HAlign_Center).Padding(0,6,0,0)[Text(Small,EFace::Body,22,FSlateColor(Soft()),0,760,ETextJustify::Center)]];};
 // The own line below the list, unless the list shows it anyway. Hidden and not gone, or the list would change its height while scrolling.
 const auto Below=[Get,W]{
  const auto B=Get();const auto V=W.Pin();if(!B||!V||Account().State!=EAccount::In)return false;const int32 k=B->Rows.IndexOfByPredicate([](const FBoardRow& R){return R.You;});if(k<0)return true;
  const double From=V->GetScrollOffset(),High=V->GetCachedGeometry().GetLocalSize().Y;return k*BoardHigh<From-4||(k+1)*BoardHigh>From+High+4;};
 return SNew(SOverlay)+OS.Padding(72,142,72,36)[VB
  +VS[HB+HS[Head(TEXT("LEADERBOARDS"),66)]+HS.VAlign(VAlign_Bottom).Padding(26,0,0,14)[Text(Live([Get]{const auto B=Get();const FString E=BoardsError();return E.Len()&&B?TEXT("No connection. This is the last list we have."):B?B->Note:FString();}),EFace::Body,21,FSlateColor(Soft()))]]
  +SVerticalBox::Slot().FillHeight(1).Padding(0,14,0,0)[HB
   +HS[SNew(SBox).WidthOverride(400)[Names]]
   +HS.Padding(48,0,0,0)[SNew(SBox).WidthOverride(1180)[VB
    +VS[SNew(SBox).HeightOverride(28)[SNew(SLitDraw).Paint([Get](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){const auto B=Get();if(!B)return;const FVector2D S(G.GetLocalSize());const auto F=Font(EFace::Bold,17,90);const FLinearColor C=Fade(Soft(),A);FString Mid,End;Heads(B->Id,Mid,End);
     Write(O,L,G,TEXT("RANK"),F,FVector2D(84-Measure(TEXT("RANK"),F).X,0),C);Write(O,L,G,TEXT("SURVIVOR"),F,FVector2D(124,0),C);Write(O,L,G,Mid,F,FVector2D(560,0),C);Write(O,L,G,End,F,FVector2D(S.X-30-Measure(End,F).X,0),C);Box(O,L,G,Brush().White,FVector2D(0,S.Y-2),FVector2D(S.X,1),Fade(FLinearColor::White,.12f*A));})]]
    +SVerticalBox::Slot().FillHeight(1)[SNew(SOverlay)+OS[Pane]
     +OS[Say([Get]{return !Get()&&BoardsError().IsEmpty();},T(TEXT("ONE MOMENT")),T(TEXT("Asking the server for the newest lists.")))]
     +OS[Say([Get]{return !Get()&&!BoardsError().IsEmpty();},T(TEXT("NO CONNECTION")),Live([]{return BoardsError();}))]
     +OS[Say([Get]{const auto B=Get();return B&&!B->Rows.Num();},T(TEXT("NOBODY YET")),T(TEXT("The first place is free.")))]]
    // The own line stays in sight, wherever the list is.
    +VS.Padding(0,10,0,0)[SNew(SBox).HeightOverride(BoardHigh+8).Visibility_Lambda([Below]{return Below()?EVisibility::HitTestInvisible:EVisibility::Hidden;})[SNew(SLitDraw).Paint([Get](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){const auto B=Get();if(!B)return;FBoardRow R=B->You;if(!R.Place)for(const auto& X:B->Rows)if(X.You)R=X;if(!R.Place){R.Name=Account().Name;R.Shown=TEXT("NOT ON THIS LIST YET");}DrawPlace(G,O,L,A,R,true,false);})]]]]]
  +VS.Padding(0,16,0,0)[HB+HS[Button(9,T(TEXT("DONE")),ELook::Primary,36,FMargin(48,11))]
   +HS.VAlign(VAlign_Center).Padding(20,0,0,0)[SNew(SBox).Visibility(Seen([]{return Account().State==EAccount::Offline;}))[HB+HS[Button(0,T(TEXT("LOG IN")),ELook::Plain,28,FMargin(26,15),[]{ToAccount(false);})]+HS.VAlign(VAlign_Center).Padding(18,0)[Words(T(TEXT("You play offline, so you are not on these lists.")),21)]]]]]
 +OS[TopBar()];
}
