// The campaign in the menus: its banner, its page, its private room, its loading screen, pause page, guide and credits.
// Part of LitScreens.cpp, after SurvivorScreen.inl. What is saved and what happens in a match is in Campaign.h.
using Story::Fields;using Story::Tompkins;
FString TaleTitle(int32 C){static const TCHAR* const N[Story::Chapters]={TEXT("LAST CALL"),TEXT("END OF THE LINE"),TEXT("THE RUMOR"),TEXT("TWENTY BELOW"),TEXT("TWELFTH FLOOR")};return N[FMath::Clamp(C,0,Story::Chapters-1)];}
static FString TaleNumber(int32 C){return FString::Printf(TEXT("CHAPTER %d"),C+1);}
// Its own picture once there is one, until then the one of the district. The hotel stands in the same rain as Rockledge.
static const FSlateBrush* TaleShot(int32 C){const auto Own=Picture(FString::Printf(TEXT("MenuPreviews/Chapter%d.png"),C+1));const int32 Map=Story::MapOf(C);return Own?Own:MapShot(Map==Story::HotelMap?6:Map);}
static const TCHAR* TaleSign(int32 C){return C==1?TEXT("train"):C==2?TEXT("ash"):C==3?TEXT("snow"):TEXT("rain");}
static const FSlateBrush* TaleFace(uint8 Who){return Picture(FString::Printf(TEXT("MenuPreviews/%s.png"),Story::NameOf(Who)));}
static FString TaleTime(int32 S){const int32 M=S/60;return M<1?FString(TEXT("Just begun.")):M<60?FString::Printf(TEXT("%d min played."),M):FString::Printf(TEXT("%d h %d min played."),M/60,M%60);}
static bool TaleGuest(){return Me()&&Me()->GetNetMode()==NM_Client;}
static int32 TaleHere(){auto S=Field();return S&&S->District<0?S->StoryRoom:-1;} // the chapter a private room is set to, or -1
// Who the player at this machine is, or will be.
static uint8 TaleMine(){const auto U=UI();const auto S=Field();if(TaleHere()<0)return U?U->TaleWho:uint8(Fields);const uint8 Host=S->HostWho==Tompkins?Tompkins:Fields;return TaleGuest()?(Host==Fields?Tompkins:Fields):Host;}
static bool TaleSame(){const auto& S=Story::Saved();return S.Any&&UI()->TaleChapter==S.Chapter;} // the chapter picked is the one to carry on with
static void TaleTurn(bool Coop){if(auto P=Me()){UI()->TaleCoop=Coop;P->Status.Reset();P->Menu=TaleMenu;}}

// ---- into the story. Alone it starts at once; for two the private room comes first.
static void TaleGo(bool Resume){
 auto U=UI();auto P=Me();auto S=Field();if(!U||!P||!S||P->Patch.IsValid()||U->Departing())return;U->TaleResume=Resume;
 if(U->TaleCoop&&P->GetNetMode()==NM_Standalone){
  U->TaleRoom=true;if(auto L=Link())L->Close();P->StopRoom();UGameplayStatics::OpenLevel(P,FName(TEXT("/Game/Night/DriveIn")),true,TEXT("listen?lobby"));return;}
 auto& G=Story::Start();G=Story::FStart();G.On=true;G.Chapter=U->TaleChapter;G.Who=U->TaleWho;G.Continue=Resume;
 S->Difficulty=U->TaleHard;S->Transit=false;S->Marathon=false;P->Status.Reset();P->Menu=0;U->Depart(Story::MapOf(G.Chapter),false,S->Difficulty);
}
static void TaleAsk(const FString& Title,const FString& Line,const FString& Yes,TFunction<void()> Do){
 auto U=UI();if(!U)return;U->OpenPopup(Popup(T(Title),T(Line),HB
  +HS[Button(0,T(Yes),ELook::Danger,34,FMargin(36,13),[Do]{UI()->ClosePopup();Do();})]+HS.Padding(14,0,0,0)[Button(0,T(TEXT("KEEP MY PLACE")),ELook::Primary,34,FMargin(40,13),[]{UI()->ClosePopup();})],680));
}
static FString TaleLost(){return FString::Printf(TEXT("Your place in chapter %d is given up. The chapters you have reached stay open."),Story::Saved().Chapter+1);}
static void TaleMain(){
 if(TaleSame()||!Story::Saved().Any){TaleGo(TaleSame());return;}
 TaleAsk(FString::Printf(TEXT("PLAY CHAPTER %d?"),UI()->TaleChapter+1),TaleLost(),TEXT("PLAY IT"),[]{TaleGo(false);});
}
static void TaleBack(){auto P=Me();if(!P)return;P->Status.Reset();if(!UI()->TaleCoop){P->Menu=1;return;}P->Menu=9;if(auto L=Link())L->Open(P->LocalDisplayName);}

// ---- the banner on the single player and multiplayer pages
// Its picture is MenuPreviews/Campaign.png, 1650 x 300: the two men or the hotel at night, the subject right of the middle because the
// words stand on the left. Never a district, those have their own cards below. Until it is there: a dark tower with its twelfth floor lit.
static TSharedRef<SWidget> BannerArt(TFunction<float()> Heat){
 if(const auto Own=Picture(TEXT("MenuPreviews/Campaign.png")))return SNew(SLitPicture).Image(Own).Zoom(TAttribute<float>::CreateLambda([Heat]{return 1.02f+.03f*Heat();})).Tint(TAttribute<FLinearColor>::CreateLambda([Heat]{const float K=.8f+.2f*Heat();return FLinearColor(K,K,K,1);}));
 return SNew(SLitDraw).Paint([Heat](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
  const FVector2D S(G.GetLocalSize());const auto& W=Brush().White;Box(O,L,G,W,FVector2D::ZeroVector,S,Fade(FLinearColor(.010f,.013f,.022f),A));
  const double X=S.X*.70,Wide=S.X*.17,Top=S.Y*.07,Step=(S.Y-Top)/15,Pane=Wide/9;
  Box(O,L+1,G,Brush().Glow,FVector2D(X-Wide*.9,-S.Y*.5),FVector2D(Wide*2.8,S.Y*1.7),Fade(FLinearColor(.10f,.16f,.30f),.55f*A));
  Box(O,L+2,G,W,FVector2D(X,Top),FVector2D(Wide,S.Y-Top),Fade(FLinearColor(.004f,.005f,.009f),A));
  for(int32 i=0;i<15;i++)for(int32 j=0;j<8;j++){const int32 Floor=15-i;const bool Lit_=Floor==12&&(j==2||j==3||j==5);const FVector2D At(X+Pane*(j+.7),Top+Step*(i+.28)),Size(Pane*.6,Step*.46);
   Box(O,L+3,G,W,At,Size,Lit_?Fade(Ember(),(.85f+.15f*Heat())*Flicker(j)*A):Fade(FLinearColor(.05f,.07f,.11f),((i*7+j*5)%4?.35f:.7f)*A));
   if(Lit_)Box(O,L+4,G,Brush().Glow,At-Size*2.2,Size*5.4,Fade(Ember(),.35f*Flicker(j)*A));}});
}
static TSharedRef<SWidget> StoryBanner(float W,float H,bool Coop){
 auto Hot=SNew(SLitHot).Look(ELook::Card).On(true).Press([Coop]{TaleTurn(Coop);});const TWeakPtr<SLitHot> Weak=Hot;const TFunction<float()> Heat=[Weak]{auto X=Weak.Pin();return X?X->Heat:0.f;};
 const auto& S=Story::Saved();
 Hot->SetContentHere(SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
  +OS.Padding(-34)[SNew(SImage).Image(Brush().Glow).ColorAndOpacity(Hue([Heat]{return Fade(Ember(),.16f+.30f*Heat());}))]
  +OS[BannerArt(Heat)]
  +OS[SNew(SImage).Image(Brush().White).ColorAndOpacity(Fade(Ink(),.22f))]+OS[SNew(SImage).Image(Brush().FadeLeft).ColorAndOpacity(Fade(Ink(),.96f))]+OS[SNew(SImage).Image(Brush().FadeUp).ColorAndOpacity(Fade(Ink(),.55f))]
  +OS[SNew(SImage).Image(Brush().Frame).ColorAndOpacity(Hue([Heat]{return Fade(Mix(Cream(),Ember(),.55f+.45f*Heat()),.6f+.4f*Heat());}))]
  +OS.HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(30,0,0,0)[VB
   +VS[HB+HS.VAlign(VAlign_Center)[NewTag(20)]+HS.VAlign(VAlign_Center).Padding(14,0,0,0)[Text(T(Coop?TEXT("TWO PLAYERS, ONE STORY"):TEXT("THE STORY OF FIELDS AND TOMPKINS")),EFace::Bold,19,FSlateColor(Soft()),80)]]
   +VS.Padding(0,-4,0,-2)[Text(T(Coop?TEXT("CO-OP CAMPAIGN"):TEXT("CAMPAIGN")),EFace::Head,86,Hue([Heat]{return Mix(Cream(),FLinearColor::White,Heat());}),30)]
   +VS[Words(T(TEXT("One night. Five chapters. Twelve floors up to your families.")),21,0,Cream())]]
  +OS.HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0,0,26,16)[Text(T(S.Any?FString::Printf(TEXT("CONTINUE CHAPTER %d"),S.Chapter+1):FString(TEXT("START THE STORY"))),EFace::Bold,17,Hue([Heat]{return Mix(Cream(),Ember(),Heat());}),50)]);
 return SNew(SBox).WidthOverride(W).HeightOverride(H)[Hot];
}

// ---- the campaign page
constexpr float ChapterWide=342,ChapterHigh=296;
static TSharedRef<SWidget> ChapterCard(int32 C){
 const bool Open=C<=Story::Saved().Reached;const auto Chosen=[C]{return UI()->TaleChapter==C;};const bool Here=Story::Saved().Any&&Story::Saved().Chapter==C;
 auto Hot=SNew(SLitHot).Look(ELook::Card).On(Open).Press([C]{UI()->TaleChapter=C;});const TWeakPtr<SLitHot> Weak=Hot;const auto Heat=[Weak]{auto H=Weak.Pin();return H?H->Heat:0.f;};
 Hot->SetContentHere(SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
  +OS.Padding(-34)[SNew(SImage).Image(Brush().Glow).ColorAndOpacity(Hue([=]{return Fade(Ember(),Me()&&Chosen()?.42f*Flicker(4):.26f*Heat());}))]
  +OS[SNew(SLitPicture).Image(TaleShot(C)).Zoom(TAttribute<float>::CreateLambda([Heat]{return 1.02f+.05f*Heat();})).Tint(TAttribute<FLinearColor>::CreateLambda([=]{const float K=!Open?.16f:Me()&&Chosen()?1.f:.50f+.32f*Heat();return FLinearColor(K,K,K,1);}))]
  +OS.VAlign(VAlign_Bottom)[SNew(SBox).HeightOverride(230)[SNew(SImage).Image(Brush().FadeUp).ColorAndOpacity(Fade(Ink(),.96f))]]
  +OS[SNew(SImage).Image(Brush().Frame).ColorAndOpacity(Hue([=]{return Me()&&Chosen()?Ember():Fade(Mix(Cream(),Ember(),Heat()),(Open?.22f:.12f)+.6f*Heat());}))]
  +OS.HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(16,14)[SNew(SBorder).BorderImage(Brush().Plate).BorderBackgroundColor(Fade(Ink(),.78f)).Padding(FMargin(12,6))[HB
   +HS.VAlign(VAlign_Center).Padding(0,0,9,0)[Image(Icon(TaleSign(C)),FVector2D(19,19),FSlateColor(Open?Cream():Dim()))]+HS.VAlign(VAlign_Center)[Text(T(Story::ChapterName(C)),EFace::Bold,16,FSlateColor(Open?Cream():Dim()),30)]]]
  +OS.HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(16,16)[Open?StaticCastSharedRef<SWidget>(SNew(SBox).Visibility(Seen(Chosen))[Image(Icon(TEXT("check")),FVector2D(24,24),FSlateColor(Ember()))]):Image(Icon(TEXT("lock")),FVector2D(22,22),FSlateColor(Dim()))]
  +OS.VAlign(VAlign_Bottom).Padding(20,0,20,18)[VB
   +VS[HB+SHorizontalBox::Slot().FillWidth(1)[Text(T(TaleNumber(C)),EFace::Bold,17,Hue([=]{return Open?Mix(Soft(),Ember(),Me()&&Chosen()?1.f:Heat()):Dim();}),60)]+HS[Text(T(Here?TEXT("YOU ARE HERE"):TEXT("")),EFace::Bold,15,FSlateColor(Teal()),40)]]
   +VS[Text(T(TaleTitle(C)),EFace::Head,39,FSlateColor(Open?Cream():Dim()),15)]
   +VS.Padding(0,2,0,0)[SNew(SBox).MinDesiredHeight(46)[Words(T(Open?FString(Story::ChapterLine(C)):FString::Printf(TEXT("Finish chapter %d first."),C)),18,ChapterWide-40,Open?Soft():Dim())]]]);
 return SNew(SBox).WidthOverride(ChapterWide).HeightOverride(ChapterHigh)[Hot];
}
// The two men stand in the scene itself; under each hangs a plate with who he is and who plays him.
static FString TaleRole(uint8 Who){
 const bool Mine=TaleMine()==Who;const auto S=Field();
 if(TaleHere()>=0){if(Mine)return TEXT("YOU, ")+Me()->LocalDisplayName.ToUpper();for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(*R!=Me()&&R->GetPlayerState())return R->DisplayName.ToUpper();return TEXT("WAITING FOR A FRIEND");}
 return Mine?TEXT("YOU"):UI()->TaleCoop?TEXT("YOUR FRIEND"):TEXT("WITH YOU, PLAYED BY THE GAME");
}
constexpr float ManWide=440,ManHigh=162;
static TSharedRef<SWidget> ManPlate(uint8 Who){
 const auto Mine=[Who]{return TaleMine()==Who;};const auto Art=TaleFace(Who);const float In=Art?136:22;
 auto Hot=SNew(SLitHot).Look(ELook::Card).On(!TaleGuest()).Press([Who]{UI()->TaleWho=Who;});const TWeakPtr<SLitHot> Weak=Hot;const auto Heat=[Weak]{auto H=Weak.Pin();return H?H->Heat:0.f;};
 auto Face=SNew(SBox);if(Art)Face->SetContent(SNew(SBox).WidthOverride(112).HeightOverride(140)[SNew(SLitPicture).Image(Art).Tint(TAttribute<FLinearColor>::CreateLambda([=]{const float K=Me()&&Mine()?1.f:.86f+.14f*Heat();return FLinearColor(K,K,K,1);}))]);
 Hot->SetContentHere(SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
  +OS.Padding(-30)[SNew(SImage).Image(Brush().Glow).ColorAndOpacity(Hue([=]{return Fade(Ember(),Me()&&Mine()?.34f*Flicker(4):.24f*Heat());}))]
  +OS[SNew(SImage).Image(Brush().Plate).ColorAndOpacity(Fade(Ink(),.86f))]
  +OS[SNew(SImage).Image(Brush().Frame).ColorAndOpacity(Hue([=]{return Me()&&Mine()?Ember():Fade(Mix(Cream(),Ember(),Heat()),.22f+.6f*Heat());}))]
  +OS.HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(11,0,0,0)[Face]
  +OS.VAlign(VAlign_Center).Padding(In,0,16,0)[VB
   +VS[Text(T(FString(Story::NameOf(Who)).ToUpper()),EFace::Head,40,FSlateColor(Cream()),20)]
   +VS.Padding(0,0,0,7)[Text(Live([Who]{return TaleRole(Who);}),EFace::Bold,16,Hue([=]{return Me()&&Mine()?Ember():Teal();}),40)]
   +VS[Words(T(Who==Fields?TEXT("Off duty. Dry, careful, counts his rounds. Claire and Mia are on the twelfth floor."):TEXT("Off duty. Big, good company, jokes when he is scared. Ruth and Danny are up there too.")),17,ManWide-In-22)]]);
 return SNew(SBox).WidthOverride(ManWide).HeightOverride(ManHigh)[Hot];
}
// Foot: how far above the lower edge of the page the plates end.
static TSharedRef<SWidget> TwoMen(float Foot){
 auto Canvas=SNew(SConstraintCanvas).Visibility(EVisibility::SelfHitTestInvisible);
 for(int32 i=0;i<2;i++)Canvas->AddSlot().Anchors(FAnchors(0,0)).Alignment(FVector2D(.5,1)).AutoSize(true).Offset(TAttribute<FMargin>::CreateLambda([i,Foot]{
  const auto U=UI();const auto P=Me();const auto PC=P?Cast<APlayerController>(P->GetController()):nullptr;if(!U||!PC)return FMargin(-900,-900,0,0);
  int32 W=0,H=0;PC->GetViewportSize(W,H);const double K=FMath::Max(.1,FMath::Min(W/1920.,H/1080.)),Wide=W/K;double X=Wide*.5+(i?570:90);FVector2D At;
  if(U->Scene()&&U->Scene()->Shot==AMenuStage::Pair&&PC->ProjectWorldLocationToScreen(U->Scene()->Crown(i),At))X=At.X/K;
  return FMargin(FMath::Clamp(X,700+ManWide*.5+i*(ManWide+16),Wide-72-ManWide*.5-(1-i)*(ManWide+16)),H/K-Foot,0,0);}))[ManPlate(i?Tompkins:Fields)];
 return Canvas;
}
static TSharedRef<SWidget> TaleHardRow(){
 auto Hard=HB;for(int32 i=0;i<4;i++)Hard->AddSlot().AutoWidth().Padding(i?7:0,0,0,0)[Button(0,T(DifficultyName(i)),ELook::Plain,22,FMargin(15,9),[i]{UI()->TaleHard=i;},true,FText_(),When([i]{return UI()->TaleHard==i;}))];
 return Hard;
}
static TSharedRef<SWidget> TalePage(){
 auto U=UI();const auto& S=Story::Saved();const bool Coop=U->TaleCoop;
 if(U->Age==0){U->TaleChapter=S.Any?FMath::Clamp(S.Chapter,0,Story::Chapters-1):0;if(S.Any){U->TaleWho=S.Who==Tompkins?Tompkins:Fields;U->TaleHard=FMath::Clamp(S.Difficulty,0,3);}else U->TaleHard=Field()->Difficulty;}
 const auto Half=[](TSharedRef<SWidget> B){return SNew(SBox).WidthOverride(269)[B];};
 auto Row=HB;for(int32 i=0;i<Story::Chapters;i++)Row->AddSlot().AutoWidth().Padding(i?16.5f:0,0,0,0)[Reveal(ChapterCard(i),.10f+.05f*i,FVector2D(0,40))];
 auto Left=VB
  +VS[Head(Coop?TEXT("CO-OP CAMPAIGN"):TEXT("CAMPAIGN"),64)]
  +VS.Padding(3,0,0,16)[Words(T(Coop?TEXT("You and one friend, by invite. You pick who you are, your friend is the other one."):TEXT("One night, on foot, back to your families. Whoever you play, the other one is at your side.")),21,550)]
  +VS[SNew(SBox).WidthOverride(550)[Button(0,Live([]{return TaleSame()?FString(TEXT("CONTINUE")):Story::Saved().Any?FString::Printf(TEXT("PLAY CHAPTER %d"),UI()->TaleChapter+1):FString(TEXT("BEGIN"));}),ELook::Primary,50,FMargin(26,9),[]{TaleMain();},true,
    Live([Coop]{return TaleNumber(UI()->TaleChapter)+TEXT(", ")+Story::ChapterName(UI()->TaleChapter)+(Coop?TEXT(", OPENS A PRIVATE ROOM"):TEXT(""));}))]]
  +VS.Padding(3,8,0,12)[Text(Live([]{const auto& Q=Story::Saved();return TaleSame()?Story::Place(Q)+TEXT(".  ")+TaleTime(Q.Played):FString(TEXT("From the first minute of the chapter."));}),EFace::Body,20,FSlateColor(Soft()),0,545)]
  +VS[HB+HS[Half(Button(0,T(TEXT("RESTART CHAPTER")),ELook::Plain,26,FMargin(20,12),[]{TaleAsk(TEXT("RESTART THIS CHAPTER?"),TEXT("You begin it again from its first minute, and lose what you did in it."),TEXT("RESTART"),[]{TaleGo(false);});},When([]{return TaleSame()&&Story::Saved().Beat>0;})))]
   +HS.Padding(12,0,0,0)[Half(Button(0,T(TEXT("NEW CAMPAIGN")),ELook::Plain,26,FMargin(20,12),[]{TaleAsk(TEXT("START ALL OVER?"),TEXT("You go back to the bar, on the evening it began. ")+TaleLost(),TEXT("START OVER"),[]{UI()->TaleChapter=0;TaleGo(false);});},S.Any))]]
  +VS.Padding(2,18,0,8)[Label(TEXT("DIFFICULTY"))]+VS[TaleHardRow()]
  +VS.Padding(2,7,0,14)[Text(Live([]{return DifficultyNote(UI()->TaleHard);}),EFace::Body,19,FSlateColor(Soft()),0,560)];
 auto Last=HB+HS[Button(0,T(TEXT("BACK")),ELook::Plain,26,FMargin(26,12),[]{TaleBack();})];if(Coop)Last->AddSlot().AutoWidth().Padding(12,0,0,0)[Button(0,T(TEXT("JOIN WITH INVITE")),ELook::Plain,26,FMargin(22,12),[]{AskInvite();})];
 Left->AddSlot().AutoHeight()[Last];
 // The big button comes first, so the first press of an arrow key lands on it.
 return SNew(SOverlay)+OS.HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(72,134,0,0)[Reveal(Left,0)]
 +OS[TwoMen(ChapterHigh+62)]
 +OS.HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0,0,0,38)[Row]
 +OS[TopBar()]+OS.HAlign(HAlign_Left).Padding(72,0,0,0)[Notice(ChapterHigh+50)];
}

// ---- the private room of the campaign
static TSharedRef<SWidget> TaleRoomPage(){
 const bool Guest=TaleGuest();const auto Two=[]{return Field()->PlayerArray.Num()>=2;};const auto Code=[]{return !Me()->Invite.IsEmpty();};const auto Ch=[]{return FMath::Clamp(TaleHere(),0,Story::Chapters-1);};
 auto Left=VB+VS[Label(TEXT("CO-OP CAMPAIGN"))]+VS.Padding(0,0,0,24)[Head(Guest?TEXT("YOU ARE IN"):TEXT("BRING A FRIEND"),60)];
 if(Guest)Left->AddSlot().AutoHeight()[Words(Live([]{return FString::Printf(TEXT("You are %s. The host picks the chapter and starts it, and you both go in together."),*FString(Story::NameOf(TaleMine())));}),22,480)];
 else{
  Left->AddSlot().AutoHeight()[StepLine(1,T(TEXT("GET YOUR INVITE")),Live([Code]{return FString(Code()?TEXT("Your private invite is ready."):TEXT("Opening a private room..."));}),Code)];
  Left->AddSlot().AutoHeight().Padding(0,20)[StepLine(2,T(TEXT("SEND IT TO YOUR FRIEND")),T(TEXT("They choose Multiplayer, then Join with invite, and paste it.")),Two)];
  Left->AddSlot().AutoHeight().Padding(64,0,0,20)[HB+HS[Button(10,T(TEXT("COPY INVITE")),ELook::Primary,32,FMargin(28,13),nullptr,When(Code))]];
  Left->AddSlot().AutoHeight()[StepLine(3,T(TEXT("START")),Live([Two]{return FString(Two()?TEXT("Your friend is here. Start when you are both set."):TEXT("The story can start once your friend connects."));}),Two)];
 }
 const auto Shot=[Ch]{return TaleShot(Ch());};
 auto Card=SNew(SBox).WidthOverride(430).HeightOverride(176)[SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
  +OS[SNew(SLitPicture).Image(TAttribute<const FSlateBrush*>::CreateLambda([Shot]{return Me()&&Field()?Shot():nullptr;}))]+OS[SNew(SImage).Image(Brush().FadeUp).ColorAndOpacity(Fade(Ink(),.96f))]+OS[SNew(SImage).Image(Brush().Frame).ColorAndOpacity(Fade(Ember(),.8f))]
  +OS.VAlign(VAlign_Bottom).Padding(20,0,0,12)[VB+VS[Text(Live([Ch]{return TaleNumber(Ch())+TEXT(", ")+Story::ChapterName(Ch());}),EFace::Bold,17,FSlateColor(Ember()),50)]+VS[Text(Live([Ch]{return TaleTitle(Ch());}),EFace::Head,46,FSlateColor(Cream()),15)]]];
 auto Band=HB+HS[Card];
 const auto Line=[](const TCHAR* Name,TFunction<FString()> V,TFunction<void()> Do)->TSharedRef<SWidget>{return SNew(SBox).WidthOverride(270)[Button(0,Live(V),ELook::Plain,24,FMargin(18,5),MoveTemp(Do),true,FText_(T(Name)))];};
 if(Guest)Band->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(28,0,0,0)[VB+VS[Text(Live([]{return DifficultyName(Field()->Difficulty).ToUpper();}),EFace::Head,34,FSlateColor(Cream()),20)]+VS[Text(Live([]{return FString(Field()->FriendlyFire?TEXT("Friendly fire is on. Your shots hurt each other."):TEXT("Friendly fire is off."));}),EFace::Body,20,Hue([]{return Field()&&Field()->FriendlyFire?Red():Soft();}))]+VS.Padding(0,6,0,0)[Words(T(TEXT("Waiting for the host to start.")),20)]];
 else{
  Band->AddSlot().AutoWidth().Padding(16,0,0,0)[VB+VS[Line(TEXT("DIFFICULTY"),[]{return DifficultyName(UI()->TaleHard);},[]{UI()->TaleHard=(UI()->TaleHard+1)%4;})]
   +VS.Padding(0,8,0,0)[Line(TEXT("FRIENDLY FIRE"),[]{return FString(Field()->FriendlyFire?TEXT("ON"):TEXT("OFF"));},[]{if(auto S=Field()){S->FriendlyFire=!S->FriendlyFire;S->ForceNetUpdate();}})]
   +VS.Padding(0,8,0,0)[Line(TEXT("YOU ARE"),[]{return FString(Story::NameOf(UI()->TaleWho)).ToUpper();},[]{UI()->TaleWho=UI()->TaleWho==Fields?Tompkins:Fields;})]];
  Band->AddSlot().AutoWidth().Padding(16,0,0,0)[SNew(SBox).WidthOverride(320)[Button(0,Live([Two]{return FString(Two()?TEXT("START"):TEXT("WAITING"));}),ELook::Primary,60,FMargin(0),[Two]{if(Two())TaleGo(UI()->TaleResume&&TaleSame());},When(Two),FText_(),false,nullptr,HAlign_Center)]];
 }
 return SNew(SOverlay)+OS.HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(72,110)[Reveal(Left,0)]
 +OS[TwoMen(268)]+OS.HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0,0,72,56)[Reveal(Band,.1f,FVector2D(28,0))]
 +OS.HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(72,0,0,56)[HB+HS[Button(9,T(Guest?TEXT("LEAVE LOBBY"):TEXT("CLOSE LOBBY")),ELook::Danger,28,FMargin(26,16))]+HS.Padding(14,0,0,0)[NameTag(ELook::Plain,28,FMargin(24,16))]]
 +OS.HAlign(HAlign_Left).Padding(72,0,0,0)[Notice(142)];
}

// ---- loading
static TSharedRef<SWidget> TaleLoading(int32 C){
 static const TCHAR* const Tips[]={TEXT("Nothing comes while you catch your breath. The supply crate is open then."),TEXT("Your cash and your guns come with you into the next chapter."),TEXT("Your place is saved at every step of the way. Leave whenever you like."),TEXT("If you both go down, you start again from the last checkpoint."),TEXT("Head shots drop them fastest, and pay the most."),TEXT("Health comes back after six seconds without a hit. Break away and let it."),TEXT("The three pieces of the Zappp are optional. Second floor, fifth floor, fourteenth."),TEXT("When your families walk with you, keep between them and the infected.")};
 // The hotel is only spoken of once it is where you are.
 const int32 Many=C==Story::ChHotel?8:6;const FString Tip=Tips[UI()->TipIndex%Many];
 return SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
 +OS[SNew(SImage).Image(Brush().White).ColorAndOpacity(Ink())]
 +OS[SNew(SLitPicture).Image(TaleShot(C)).Zoom(TAttribute<float>::CreateLambda([]{return Calm()?1.f:1.02f+.012f*FMath::Min(8.f,Since());})).Tint(TAttribute<FLinearColor>::CreateLambda([]{const float K=.92f*(Calm()?1.f:FMath::Clamp(Since()*3,0.f,1.f));return FLinearColor(K,K,K,1);}))]
 +OS[SNew(SImage).Image(Brush().Vignette).ColorAndOpacity(FLinearColor(0,0,0,.75f))]
 +OS.VAlign(VAlign_Bottom)[SNew(SBox).HeightOverride(620)[SNew(SImage).Image(Brush().FadeUp).ColorAndOpacity(Fade(Ink(),.97f))]]
 +OS.HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(72,44)[Logo(54)]
 +OS.VAlign(VAlign_Bottom).Padding(72,0,72,62)[VB
  +VS.Padding(5,0,0,0)[HB+HS.VAlign(VAlign_Center).Padding(0,0,16,0)[Rule(5,30,Ember())]+HS[Text(T(TaleNumber(C)),EFace::Head,36,FSlateColor(Ember()),60)]]
  +VS[Text(T(TaleTitle(C)),EFace::Head,132,FSlateColor(Cream()),15)]
  +VS.Padding(4,0,0,30)[Text(T(FString::Printf(TEXT("%s  /  %s"),Story::ChapterName(C),*DifficultyName(UI()->LoadDifficulty))),EFace::Bold,24,FSlateColor(Soft()),50)]
  +VS.Padding(4,0,0,22)[Text(T(Tip),EFace::Body,25,FSlateColor(Cream()))]
  +VS[SNew(SBox).HeightOverride(5)[SNew(SLitDraw).Paint([](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){const FVector2D S(G.GetLocalSize());const double W=S.X*UI()->ShownPart;
    Box(O,L,G,Brush().White,FVector2D::ZeroVector,S,Fade(Cream(),.18f*A));Box(O,L+1,G,Brush().White,FVector2D::ZeroVector,FVector2D(W,S.Y),Fade(Ember(),A));Box(O,L+2,G,Brush().Round,FVector2D(W-40,-37),FVector2D(80,80),Fade(Ember(),.6f*A));})]]
  +VS.Padding(4,10,0,0)[Text(FText_::CreateLambda([]{return T(UI()?UI()->Doing:FString());}),EFace::Bold,19,FSlateColor(Dim()))]];
}

// ---- on the tablet, during the campaign
// During a scene Escape opens this instead: go on, skip it, or leave. Nothing that would pull the scene apart.
template<class C> static void SkipScene(ARunner* P){if constexpr(requires{C::Pass(P);})C::Pass(P);else P->Menu=0;}
static TSharedRef<SWidget> ScenePause(){
 const auto Camp=[]{return ACampaign::Of(Me());};const auto Wide=[](TSharedRef<SWidget> B){return SNew(SBox).WidthOverride(520)[B];};
 return SNew(SOverlay)+OS.HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(84,0,0,0)[Reveal(VB
  +VS[Text(Live([Camp]{const auto K=Camp();return K?TaleNumber(K->Chapter)+TEXT(", ")+TaleTitle(K->Chapter):FString();}),EFace::Bold,22,FSlateColor(Ember()),40)]
  +VS[Text(Live([]{return FString(Solo(Me())?TEXT("PAUSED"):TEXT("THE SCENE GOES ON"));}),EFace::Head,86,FSlateColor(Cream()),20)]
  +VS.Padding(0,0,0,26)[Text(Live([]{return FString(Solo(Me())?TEXT("The scene waits for you."):TEXT("It is skipped when both of you want it."));}),EFace::Bold,22,FSlateColor(Soft()))]
  +VS[Wide(Button(9,T(TEXT("CONTINUE")),ELook::Primary,48,FMargin(26,13)))]
  +VS.Padding(0,12,0,0)[Wide(Button(0,T(TEXT("SKIP SCENE")),ELook::Plain,34,FMargin(22,14),[]{if(auto P=Me())SkipScene<ACinema>(P);},When([]{return ACinema::Busy(Me());})))]
  +VS.Padding(0,9,0,0)[Wide(Button(20,T(TEXT("LEAVE")),ELook::Danger,34,FMargin(22,14)))]
  +VS.Padding(2,14,0,0)[Words(T(TEXT("Your place is saved.")),19)],.03f)]+OS[Notice()];
}
static TSharedRef<SWidget> TalePause(){
 if(ACinema::Busy(Me()))return ScenePause();
 const auto Half=[](TSharedRef<SWidget> B){return SNew(SBox).WidthOverride(255)[B];};const auto Camp=[]{return ACampaign::Of(Me());};const bool Host=Me()->HasAuthority();
 const auto Stat=[](const TCHAR* Name,TFunction<FString()> V,TFunction<FLinearColor()> C,float W){return SNew(SBox).WidthOverride(W)[VB+VS[Label(Name)]+VS[Text(Live(V),EFace::Head,40,Hue(C))]];};
 return SNew(SOverlay)+OS.HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(84,46,0,0)[VB
  +VS[Text(Live([Camp]{const auto K=Camp();return K?TaleNumber(K->Chapter)+TEXT(", ")+TaleTitle(K->Chapter):FString();}),EFace::Bold,22,FSlateColor(Ember()),40)]
  +VS[Text(Live([]{return FString(Solo(Me())?TEXT("PAUSED"):TEXT("STILL OUT THERE"));}),EFace::Head,86,FSlateColor(Cream()),20)]
  +VS.Padding(0,0,0,22)[Text(Live([]{return FString(Solo(Me())?TEXT("Everything has stopped. Take your time."):TEXT("The night keeps going. Stay close to cover."));}),EFace::Bold,22,Hue([]{return Solo(Me())?Teal():Ember();}))]
  +VS.Padding(0,0,0,22)[HB
   +HS[Stat(TEXT("YOU ARE"),[]{return FString(Story::NameOf(Me()->Who)).ToUpper();},[]{return Cream();},220)]
   +HS[Stat(TEXT("HEALTH"),[]{return FString::FromInt(FMath::Max(0,Me()->Life));},[]{const auto P=Me();return P&&P->Life<35?Red():Cream();},140)]
   +HS[Stat(TEXT("CASH"),[]{return TEXT("$")+Number(Me()->Cash);},[]{return Teal();},160)]]
  +VS.Padding(0,0,0,2)[Text(Live([Camp]{const auto K=Camp();return K?FString(K->Now().Task):FString();}),EFace::Head,34,FSlateColor(Cream()),10,520)]
  +VS.Padding(0,0,0,24)[Text(Live([Camp]{const auto K=Camp();return K?FString(K->Now().Note):FString();}),EFace::Body,22,FSlateColor(Soft()),0,520)]
  +VS[SNew(SBox).WidthOverride(520)[Button(9,T(TEXT("RESUME")),ELook::Primary,48,FMargin(26,13))]]
  +VS.Padding(0,12,0,0)[SNew(SBox).WidthOverride(520)[Button(0,T(TEXT("RESTART FROM CHECKPOINT")),ELook::Plain,30,FMargin(22,14),[]{
    UI()->OpenPopup(Popup(T(TEXT("BACK TO THE CHECKPOINT?")),T(TEXT("You start again where this part began, with what you had then.")),HB
     +HS[Button(0,T(TEXT("RESTART")),ELook::Danger,34,FMargin(40,13),[]{UI()->ClosePopup();if(auto P=Me()){P->Menu=0;Story::Restart(P);}})]+HS.Padding(14,0,0,0)[Button(0,T(TEXT("KEEP GOING")),ELook::Primary,34,FMargin(46,13),[]{UI()->ClosePopup();})],620));},Host,Host?FText_():FText_(T(TEXT("ONLY THE HOST CAN DO THIS"))))]]
  +VS.Padding(0,9,0,0)[HB+HS[Half(Button(8,T(TEXT("SETTINGS")),ELook::Plain,30,FMargin(22,14)))]+HS.Padding(10,0,0,0)[Half(Button(75,T(TEXT("HOW TO PLAY")),ELook::Plain,30,FMargin(22,14)))]]
  +VS.Padding(0,9,0,0)[HB+HS[Half(Button(10,Live([]{return FString(Me()->Invite.IsEmpty()?TEXT("CONTROLS"):TEXT("COPY INVITE"));}),ELook::Plain,30,FMargin(22,14)))]+HS.Padding(10,0,0,0)[Half(Button(20,T(TEXT("LEAVE")),ELook::Danger,30,FMargin(22,14)))]]
  +VS.Padding(2,14,0,0)[Words(T(TEXT("Your place is saved.")),19)]]
 +OS.HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0,46,84,0)[SNew(SBox).WidthOverride(940).HeightOverride(940)[SNew(SLitDraw).Paint([](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
   // No plan of the hotel was ever drawn, so its place on the tablet takes the picture of the chapter.
   FSheetView V;const auto K=ACampaign::Of(Me());if(MapSheet(Me(),V)||!K){DrawChart(G,O,L,A);return;}
   const FVector2D S(G.GetLocalSize());const auto Shot=TaleShot(K->Chapter);const FVector2D P=PictureSize(Shot);const double High=FMath::Min(S.Y,S.X*P.Y/FMath::Max(1.,P.X));const FVector2D At(0,(S.Y-High)*.5);
   Box(O,L,G,Shot,At,FVector2D(S.X,High),Fade(FLinearColor::White,.85f*A));Box(O,L+1,G,Brush().Frame,At,FVector2D(S.X,High),Fade(Teal(),.5f*A));const FString N=Story::ChapterName(K->Chapter);const auto F=Font(EFace::Head,54,20);Write(O,L+2,G,N,F,At+FVector2D(28,High-84),Fade(Cream(),A));})]]
 +OS[Notice()];
}

// ---- the guide's page on the campaign
static TSharedRef<SWidget> TaleGuide(){
 const auto Part=[](const FString& H,const FString& B){return SNew(SBox).WidthOverride(500)[VB+VS[HB+HS.VAlign(VAlign_Center).Padding(0,0,14,0)[Rule(5,30,Ember())]+HS[Text(T(H),EFace::Head,36,FSlateColor(Cream()),20)]]+VS.Padding(19,6,0,0)[Words(T(B),21,480)]];};
 const FString Use=KeyName(Crate);
 return HB
  +HS[Reveal(VB+VS[Part(TEXT("TWO MEN, ONE NIGHT"),TEXT("Fields and Tompkins are far from the hotel when it begins, and their families are on its twelfth floor. Five chapters lead back to them. Alone, the game plays the other man. With a friend, one of you is Fields and the other is Tompkins."))]
    +VS.Padding(0,28,0,0)[Part(TEXT("WHAT TO DO NEXT"),FString::Printf(TEXT("The task stands on your screen, and a marker shows the way. When there is something to pick up, open or answer, a prompt appears: press %s."),*Use))],.04f)]
  +HS.Padding(48,0)[Reveal(VB+VS[Part(TEXT("CATCH YOUR BREATH"),TEXT("After a fight nothing comes for a while. Reload, patch up, and spend your cash at the supply crate. Guns, cash and perks come with you from chapter to chapter."))]
    +VS.Padding(0,28,0,0)[Part(TEXT("IF YOU FALL"),TEXT("Help each other up. If you both go down, or your families are lost, you start again from the last checkpoint with what you had there. Your place is saved as you go."))],.1f)]
  +HS[Reveal(VB+VS[Part(TEXT("SCENES"),TEXT("Scenes can be skipped by holding a key, which the screen names. With a friend you both have to hold it. Subtitles are under Settings, Accessibility."))]
    +VS.Padding(0,28,0,0)[Part(TEXT("THE ZAPPP"),TEXT("Somebody at the hotel was building something past a gun, and hid it in three pieces on the second, fifth and fourteenth floors. You can finish the story without it."))],.16f)];
}

// ---- credits. Content/Ward/Credits.txt: "# " starts a part, "a | b" is a name with what they did, "! " is a name in
// big letters, anything else is one line. The first two big names are the largest, the last one stops in the middle of the screen.
struct FCredit {FString A,B;uint8 Kind=0;double Y=0;float Size=24;}; // Kind: 0 line, 1 heading, 2 pair, 3 big
static const TArray<FCredit>& CreditLines(){
 static TArray<FCredit> All;if(All.Num())return All;TArray<FString> Rows;TArray<uint8> Raw;double Y=0;int32 Big=0;
 // Read as UTF-8, whatever the machine is set to: there are names with accents in it.
 FString From=FPaths::ProjectContentDir()/TEXT("Ward/Credits.txt");if(FCString::Stristr(FCommandLine::Get(),TEXT("-LitRun=")))FParse::Value(FCommandLine::Get(),TEXT("CreditsFile="),From); // picture tests can show a text that is not packed yet
 if(FFileHelper::LoadFileToArray(Raw,*From)){const FUTF8ToTCHAR Wide(reinterpret_cast<const ANSICHAR*>(Raw.GetData()),Raw.Num());FString::ConstructFromPtrSize(Wide.Get(),Wide.Length()).ParseIntoArrayLines(Rows,false);}
 for(FString R:Rows){R.TrimStartAndEndInline();if(R.StartsWith(TEXT("//")))continue;FCredit C;if(R.IsEmpty()){Y+=34;continue;}
  if(R.RemoveFromStart(TEXT("# "))){C.Kind=1;Y+=70;}else if(R.RemoveFromStart(TEXT("! ")))C.Kind=3;else if(R.Split(TEXT("|"),&C.A,&C.B)){C.Kind=2;C.A.TrimStartAndEndInline();C.B.TrimStartAndEndInline();}
  if(C.Kind!=2)C.A=R;C.Size=C.Kind==1?34:C.Kind==3?++Big<3?112:66:24;if(C.Kind==3)Y-=C.Size*.08;C.Y=Y;Y+=C.Kind==1?62:C.Kind==3?C.Size*1.28:44;All.Add(C);}
 if(All.Num()&&All.Last().Kind==3)All.Last().Size=84;
 if(All.IsEmpty())All.Add({TEXT("STAY LIT"),FString(),3,0,84});return All;
}
constexpr float CreditPace=62,CreditLead=6.5f; // units a second; the title stands alone first
static float CreditEnd(){return CreditLead+float(CreditLines().Last().Y+1080*.62)/CreditPace+7;}
static float CreditClock=0; // runs faster while a key is held, see StoryClick
static void CreditRow(FSlateWindowElementList& O,int32 L,const FGeometry& G,const FString& S,FSlateFontInfo F,double X,double Y,double Room,int32 Side,FLinearColor C){ // Side: -1 ends at X, 0 stands around it, 1 begins there
 FVector2D M=Measure(S,F);if(M.X>Room){F.Size*=Room/M.X;M=Measure(S,F);}Write(O,L,G,S,F,FVector2D(Side<0?X-M.X:Side?X:X-M.X*.5,Y),C);
}
static TSharedRef<SWidget> CreditsPage(){
 return SNew(SOverlay)+OS[SNew(SImage).Image(Brush().White).ColorAndOpacity(FLinearColor(0,0,0,1)).Visibility(EVisibility::HitTestInvisible)]
 +OS[SNew(SLitDraw).Paint([](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
   const FVector2D S(G.GetLocalSize());const float Clock=CreditClock;const auto& All=CreditLines();
   if(Clock<CreditLead){const float K=FMath::Clamp((Clock-1.f)/1.5f,0.f,1.f)*FMath::Clamp((CreditLead-Clock)/1.2f,0.f,1.f);const auto B=Picture(TEXT("MenuPreviews/Title.png"));const FVector2D P=PictureSize(B)*1.35;const FVector2D Halo(P.X*1.7,P.Y*2.2);Box(O,L,G,Brush().Round,(S-Halo)*.5,Halo,Fade(Ember(),.26f*Flicker(0)*K*A));Box(O,L+1,G,B,(S-P)*.5,P,Fade(FLinearColor::White,K*A));return;}
   // The last words stop in the middle and stay there.
   const double Stop=All.Last().Y-S.Y*.46,Up=FMath::Min(double(Clock-CreditLead)*CreditPace-S.Y,Stop);
   for(const auto& C:All){const double Y=C.Y-Up;if(Y<-150||Y>S.Y+20)continue;const float K=float(FMath::Clamp(FMath::Min(Y-40,S.Y-60-Y)/150,0.,1.))*A;const double Mid=S.X*.5;
    if(C.Kind==2){CreditRow(O,L,G,C.A,Font(EFace::Bold,24,10),Mid-24,Y,Mid-110,-1,Fade(Cream(),K));CreditRow(O,L,G,C.B,Font(EFace::Body,24),Mid+24,Y,Mid-110,1,Fade(Soft(),K));continue;}
    if(C.Kind==3&&C.Size>100)Box(O,L,G,Brush().Round,FVector2D(Mid-800,Y-125),FVector2D(1600,380),Fade(Ember(),.26f*Flicker(0)*K)); // the lamp behind the two who made it: Round, because Glow keeps a flat middle and looks like a brown box at this size
    CreditRow(O,L+1,G,C.A,C.Kind==1?Font(EFace::Head,C.Size,60):C.Kind==3?Font(EFace::Head,C.Size,30):Font(EFace::Body,C.Size),Mid,Y,S.X-160,0,Fade(C.Kind==1?Ember():C.Kind==3?FLinearColor::White:Soft(),K));}})]
 +OS.HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0,0,56,40)[SNew(SBox).Visibility(Seen([]{return Since()>2;}))[HB+HS[Prompt(TEXT("ENTER"),TEXT("Hold to go faster"),18)]+HS.Padding(26,0,0,0)[Prompt(TEXT("ESC"),TEXT("Back to the menu"),18)]]];
}
static bool CreditsWait=false;
void Credits(ARunner* P){CreditsWait=true;if(P&&!P->Leaving)P->LeaveMatch();} // they run on the title screen, once the match is gone
// ---- the title's keys. True while one of these pages answers for itself.
bool StoryClick(ARunner* P,AField* S,int32 Click,bool Enter){
 auto U=UI();if(!U||!P||!S||S->District>=0)return false;if(AccountClick(P,Click,Enter))return true;
 if(CreditsWait&&P->GetNetMode()==NM_Standalone){CreditsWait=false;P->Status.Reset();P->Menu=CreditsMenu;UE_LOG(LogTemp,Display,TEXT("CREDITS %d lines, %.0f s"),CreditLines().Num(),CreditEnd());return true;}
 if(P->Menu!=TaleMenu&&P->Menu!=CreditsMenu)return false;
 const auto PC=Cast<APlayerController>(P->GetController());const bool Out=Click==9||(PC&&PC->WasInputKeyJustPressed(EKeys::Escape)&&U->Shut!=GFrameCounter); // not the press that just closed a box
 if(P->Menu==CreditsMenu){
  const auto Down=[PC](FKey K){return PC&&PC->IsInputKeyDown(K);};
  if(U->Screen!=ULitUI::Credit)CreditClock=0;else CreditClock+=FMath::Min(float(FApp::GetDeltaTime()),.1f)*(Down(EKeys::Enter)||Down(EKeys::SpaceBar)||Down(EKeys::Down)||Down(EKeys::Gamepad_FaceButton_Bottom)||Down(EKeys::Gamepad_DPad_Down)?7.f:1.f);
  if(Out||CreditClock>CreditEnd()){UE_LOG(LogTemp,Display,TEXT("CREDITS left at %.0f of %.0f s, after %.0f s on the page"),CreditClock,CreditEnd(),Since());P->Menu=0;}return true;}
 if(Click==77){if(auto L=Link())L->Close();P->Menu=0;P->StartRoom(false);return true;} // the invite box
 if(Out)TaleBack();else if(Enter)TaleMain();return true;
}
