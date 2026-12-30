// The page where you choose who the others see. Part of LitScreens.cpp, after CareerScreens.inl.
static void Become(int32 Look){Prefs().Look=Look;Prefs().Save();}
static TSharedRef<SWidget> SurvivorPage(){
 const auto Card=[](int32 i){
  auto Hot=SNew(SLitHot).Look(ELook::Card).On(true).Marked(When([i]{return Prefs().Look==i;})).Press([i]{Become(i);});const TWeakPtr<SLitHot> Weak=Hot;
  Hot->SetContentHere(SNew(SLitDraw).Paint([i,Weak](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
   const auto H=Weak.Pin();const float Heat=H?H->Heat:0;const bool On=Prefs().Look==i;const FVector2D S(G.GetLocalSize());
   Box(O,L,G,Brush().Plate,FVector2D::ZeroVector,S,Fade(Ink(),.80f*A));if(On)Box(O,L+1,G,Brush().FadeLeft,FVector2D(2,2),S-FVector2D(4,4),Fade(Teal(),.16f*A));Box(O,L+1,G,Brush().Frame,FVector2D::ZeroVector,S,Fade(Mix(On?Teal():Cream(),Ember(),Heat),((On?.6f:.12f)+.5f*Heat)*A));
   const auto F=Font(EFace::Head,34,20);Write(O,L+3,G,LookName(i),F,FVector2D(22,14),Fade(Mix(Cream(),FLinearColor::White,Heat),A));Para(G,O,L+3,LookNote(i),19,FVector2D(22,60),S.X-44,2,Fade(Soft(),A));
   if(On){const auto Small=Font(EFace::Bold,16,40);const FString Tag=TEXT("YOU");const FVector2D M=Measure(Tag,Small);Write(O,L+3,G,Tag,Small,FVector2D(S.X-20-M.X,24),Fade(Teal(),A));Box(O,L+3,G,Icon(TEXT("check")),FVector2D(S.X-46-M.X,26),FVector2D(16,16),Fade(Teal(),A));}}));
  return SNew(SBox).WidthOverride(520).HeightOverride(102)[Hot];};
 return SNew(SOverlay)+OS[SNew(SLitTurntable)]+OS[TopBar()]
 +OS.HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(72,146,0,0)[Reveal(VB
  +VS[Head(TEXT("YOUR SURVIVOR"),60)]+VS.Padding(3,0,0,22)[Words(T(TEXT("This is who the others see when you play together. It changes nothing else.")),21,500)]
  +VS.Padding(2,0,0,9)[Label(TEXT("MEN"))]+VS[Card(0)]+VS.Padding(0,8,0,0)[Card(1)]
  +VS.Padding(2,24,0,9)[Label(TEXT("WOMEN"))]+VS[Card(2)]+VS.Padding(0,8,0,0)[Card(3)]
  +VS.Padding(0,26,0,0)[HB+HS[Button(9,T(TEXT("DONE")),ELook::Primary,36,FMargin(48,11))]+HS.VAlign(VAlign_Center).Padding(24,0,0,0)[Text(T(TEXT("Drag to turn around.")),EFace::Body,19,FSlateColor(Soft()))]],0)]
 +OS[Notice()];
}
// In a lobby one button is enough: each press is the next of the four.
static TSharedRef<SWidget> SurvivorButton(float Size){return Button(0,Live([]{return FString::Printf(TEXT("%s, %s"),Prefs().Look<2?TEXT("MAN"):TEXT("WOMAN"),*LookName(Prefs().Look));}),ELook::Plain,Size,FMargin(24,10),[]{Become((Prefs().Look+1)%4);},true,FText_(T(TEXT("YOUR SURVIVOR"))));}
