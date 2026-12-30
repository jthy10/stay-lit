// Career: levels, and what they unlock. Part of LitScreens.cpp, after FeatScreens.inl.
static void DrawSwatch(const FGeometry& G,FSlateWindowElementList& O,int32 L,FVector2D At,FVector2D S,const FUnlock& U,float A){
 // The real colours are dark on purpose; these are lifted so they can be told apart.
 const auto Up=[](FLinearColor C){return (C*1.7f).CopyWithNewOpacity(1);};Box(O,L,G,Brush().White,At,S,Fade(Up(U.Tone),A));
 for(int32 i=0;i<3;i++)Box(O,L+1,G,Brush().White,At+FVector2D(S.X*(.12+.3*i),i%2?S.Y*.5:0),FVector2D(S.X*.16,S.Y*.5),Fade(Up(U.Second),A));Box(O,L+2,G,Brush().Frame,At,S,Fade(Cream(),.35f*A));
}
static TSharedRef<SWidget> CareerRow(ECareerPick P,int32 i,float High){
 auto Hot=SNew(SLitHot).Look(ELook::Card).On(When([P,i]{return CareerOpen(P,i);})).Marked(When([P,i]{return CareerChosen(P)==i;})).Press([P,i]{CareerChoose(P,i);});const TWeakPtr<SLitHot> Weak=Hot;
 Hot->SetContentHere(SNew(SLitDraw).Paint([P,i,Weak](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
  const auto& U=CareerItem(P,i);const auto H=Weak.Pin();const float Heat=H?H->Heat:0;const bool Open=CareerOpen(P,i),On=CareerChosen(P)==i;const FVector2D S(G.GetLocalSize());const bool Two=P==Pistols;
  Box(O,L,G,Brush().Plate,FVector2D::ZeroVector,S,Fade(Ink(),(Open?.80f:.50f)*A));if(On)Box(O,L+1,G,Brush().FadeLeft,FVector2D(2,2),S-FVector2D(4,4),Fade(Teal(),.16f*A));
  Box(O,L+1,G,Brush().Frame,FVector2D::ZeroVector,S,Fade(Mix(On?Teal():Cream(),Ember(),Heat),((On?.6f:.12f)+.5f*Heat)*A));
  const double Mid=Two?26:S.Y*.5;double X=20;if(P==Finishes){DrawSwatch(G,O,L+2,FVector2D(14,S.Y*.5-14),FVector2D(64,28),U,(Open?1.f:.4f)*A);X=94;}
  const auto Small=Font(EFace::Bold,16,40);const FString Tag=On?FString(TEXT("IN USE")):Open?FString():U.Feat.IsNone()?FString::Printf(TEXT("LEVEL %d"),U.Level):U.Line;double Right=S.X-18;
  if(!Tag.IsEmpty()){const FVector2D M=Measure(Tag,Small);const double Wide=FMath::Min(M.X,S.X*.44);Right-=Wide;Fit(G,O,L+3,Tag,Small,FVector2D(Right,Mid-M.Y*.5),S.X*.44,Fade(On?Teal():Dim(),A));Right-=24;Box(O,L+3,G,Icon(On?TEXT("check"):TEXT("lock")),FVector2D(Right,Mid-8),FVector2D(16,16),Fade(On?Teal():Dim(),A));Right-=12;}
  const auto F=Font(EFace::Head,28,20);Fit(G,O,L+3,U.Name,F,FVector2D(X,Mid-Measure(U.Name,F).Y*.5),Right-X,Fade(Open?Mix(Cream(),FLinearColor::White,Heat):Dim(),A));
  if(Two)Para(G,O,L+3,U.Line,18,FVector2D(X,48),S.X-X-18,2,Fade(Soft(),(Open?1.f:.6f)*A));}));
 return SNew(SBox).HeightOverride(High)[Hot];
}
static TSharedRef<SWidget> CareerColumn(ECareerPick P,const TCHAR* Name,const TCHAR* Line,float High){
 auto V=VB+VS.Padding(2,0,0,0)[Head(Name,38)]+VS.Padding(2,0,0,12)[Text(T(Line),EFace::Body,18,FSlateColor(Soft()))];
 for(int32 i=0;i<CareerCount(P);i++)V->AddSlot().AutoHeight().Padding(0,0,0,6)[CareerRow(P,i,High)];return SNew(SBox).WidthOverride(560)[V];
}
static TSharedRef<SWidget> CareerPage(){
 const auto Bar=[](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){Meter(G,O,L,FVector2D::ZeroVector,FVector2D(G.GetLocalSize()),CareerPart()*Rise(.1f),Teal(),A);};
 const auto Now_=[]{const int32 L=CareerLevel();return L>=CareerTop?FString(TEXT("Top level.")):FString::Printf(TEXT("%s XP to level %d"),*FText::AsNumber(CareerNeeds(L+1)-CareerTotal()).ToString(),L+1);};
 auto Top=HB+HS[VB+VS[Label(TEXT("CAREER   /   LEVEL"))]+VS.Padding(0,-8,0,0)[Text(Live([]{return FString::FromInt(CareerLevel());}),EFace::Head,86,FSlateColor(Cream()))]]
  +HS.VAlign(VAlign_Center).Padding(40,18,0,0)[VB+VS[Text(Live(Now_),EFace::Bold,21,FSlateColor(Soft()))]+VS.Padding(0,9)[SNew(SLitDraw).Size(FVector2D(640,8)).Paint(Bar)]
   +VS[Text(Live([]{const FString N=CareerNext();return N.IsEmpty()?FString(TEXT("Every level reward is yours.")):TEXT("Next reward   /   ")+N;}),EFace::Bold,19,FSlateColor(Ember()))]]
  +SHorizontalBox::Slot().FillWidth(1)[SNew(SBox)]
  +HS.VAlign(VAlign_Bottom)[VB+VS.HAlign(HAlign_Right)[Label(TEXT("TOTAL XP"))]+VS.HAlign(HAlign_Right)[Text(Live([]{return FText::AsNumber(CareerTotal()).ToString();}),EFace::Head,60,FSlateColor(Cream()))]];
 auto O=SNew(SOverlay)+OS.Padding(72,Playing()?62:142,60,36)[VB
  +VS[Top]
  +SVerticalBox::Slot().FillHeight(1).Padding(0,18,0,0)[Reveal(HB
   +HS[CareerColumn(Finishes,TEXT("GUN FINISH"),TEXT("On every gun you carry. Others see it too."),52)]
   +HS.Padding(34,0)[CareerColumn(Titles,TEXT("TITLE"),TEXT("Shown next to your name after a match."),44)]
   +HS[CareerColumn(Pistols,TEXT("STARTING PISTOL"),TEXT("No better or worse, only different. Changes with your next match."),106)],0,FVector2D(0,18))]
  +VS.Padding(0,12,0,0)[HB+HS[Button(9,T(TEXT("DONE")),ELook::Primary,36,FMargin(48,11))]+HS.VAlign(VAlign_Center).Padding(24,0,0,0)[SNew(SBox).Visibility(Seen([]{return Playing();}))[Text(Live([]{return FString(Solo(Me())?TEXT("The game is paused."):TEXT("The match keeps running."));}),EFace::Bold,20,FSlateColor(Ember()))]]]];
 if(!Playing())O->AddSlot()[TopBar()];return O;
}
// On the results screen: what this match added.
static void DrawCareerGain(const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
 const double W=G.GetLocalSize().X;A*=Rise(1.f,.5f);const auto Big=Font(EFace::Head,40);Write(O,L,G,FString::Printf(TEXT("LEVEL %d"),CareerLevel()),Big,FVector2D(0,0),Fade(Cream(),A));
 const FString Got=FString::Printf(TEXT("+%s XP"),*FText::AsNumber(int64(CareerGained()*Rise(1.f,1.2f))).ToString());Write(O,L,G,Got,Big,FVector2D(W-Measure(Got,Big).X,0),Fade(Teal(),A));
 Meter(G,O,L,FVector2D(0,56),FVector2D(W,7),CareerPart()*Rise(1.f,1.2f),Teal(),A);
 const auto New=CareerNews();const FString Line=New.Num()?TEXT("Unlocked: ")+FString::Join(New,TEXT(", ")):CareerNext().IsEmpty()?FString(TEXT("Every level reward is yours.")):TEXT("Next: ")+CareerNext();
 Para(G,O,L,Line,20,FVector2D(0,72),W,1,Fade(New.Num()?Ember():Soft(),A));
}
