// Achievements: the page, the pop-up, this match's challenges and what was earned. Part of LitScreens.cpp.
// Emblems are Content/Ward/UI/Feats/*.png, drawn by Pipeline/Menus/feats.py.
static FLinearColor TierColor(ETier T){
 static const FColor C[]={FColor(214,136,82),FColor(196,210,222),FColor(255,200,66),FColor(255,98,58)};return FLinearColor::FromSRGBColor(C[FMath::Clamp(int32(T),0,3)]);
}
static const TCHAR* TierName(ETier T){static const TCHAR* N[]={TEXT("BRONZE"),TEXT("SILVER"),TEXT("GOLD"),TEXT("BLACKOUT")};return N[FMath::Clamp(int32(T),0,3)];}
// These are shown small, so they are scaled down properly once instead of by the screen.
static const FSlateBrush* FeatArt(const FString& Name){
 static TMap<FString,FSlateBrush*> Known;if(auto Found=Known.Find(Name))return *Found;
 static TArray<TStrongObjectPtr<UTexture2D>> Kept;TArray<uint8> Bytes;FImage Whole,Small;UTexture2D* X=nullptr;
 if(FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Ward/UI/Feats")/(Name+TEXT(".png"))),FILEREAD_Silent)&&FImageUtils::DecompressImage(Bytes.GetData(),Bytes.Num(),Whole)){Whole.ResizeTo(Small,128,128,ERawImageFormat::BGRA8,EGammaSpace::sRGB);X=FImageUtils::CreateTexture2DFromImage(Small);}
 if(!X){UE_LOG(LogTemp,Display,TEXT("MENU emblem %s: unavailable"),*Name);return Known.Add(Name,nullptr);}
 X->NeverStream=true;Kept.Emplace(X);return Known.Add(Name,new FSlateImageBrush(X,FVector2D(128,128)));
}
static bool HiddenFeat(int32 i){return Feats()[i].Secret&&!FeatDone(i);}
// Glint runs from 0 to 1 as a bright band crosses the plate; anything else leaves it out.
static void Emblem(const FGeometry& G,FSlateWindowElementList& O,int32 L,FVector2D At,double Size,int32 i,bool Done,float A,float Glint=-1){
 if(!Feats().IsValidIndex(i))return;const auto& F=Feats()[i];const auto& B=Brush();const FVector2D S(Size,Size);const FLinearColor C=TierColor(F.Tier);const bool Top=F.Tier==ETier::Blackout;
 const auto Plate=FeatArt(TEXT("_plate")),Rim=FeatArt(TEXT("_rim"));
 if(Done)Box(O,L,G,B.Round,At-S*.36,S*1.72,Fade(C,(Top?.52f*Flicker(float(i)):.26f)*A));
 Box(O,L+1,G,Plate?Plate:B.Disc,At,S,Fade(Done?(Top?FLinearColor(.006f,.004f,.004f):(C*.20f).CopyWithNewOpacity(1)):FLinearColor(.010f,.0095f,.009f),(Done?1.f:.8f)*A));
 Box(O,L+2,G,Rim?Rim:B.Ring,At,S,Done?Fade(C,A):Fade(Mix(Dim(),C,.25f),.5f*A));
 const FSlateBrush* Art=HiddenFeat(i)&&!Done?Icon(TEXT("lock")):FeatArt(F.Icon.ToString());const double K=Art&&HiddenFeat(i)&&!Done?.34:.58;if(!Art)Art=Icon(TEXT("crown"));
 Box(O,L+3,G,Art,At+S*(1-K)*.5,S*K,Done?Fade(Mix(C,FLinearColor::White,Top?.35f:.6f),A):Fade(Dim(),.62f*A));
 if(Glint<0||Glint>1)return;
 const auto P=[&](double X,double Y){return FVector2f(G.GetAccumulatedRenderTransform().TransformPoint(FVector2f(At+FVector2D(X,Y)*Size)));};const double X=-.6+1.9*Glint;
 O.PushClip(FSlateClippingZone(P(X+.26,0),P(X+.44,0),P(X,1),P(X+.18,1)));Box(O,L+4,G,Plate?Plate:B.Disc,At,S,FLinearColor(1,1,1,.62f*A));O.PopClip();
}
// Longer than the space: made smaller rather than cut.
static void Fit(const FGeometry& G,FSlateWindowElementList& O,int32 L,const FString& S,FSlateFontInfo F,FVector2D At,double Wide,FLinearColor C){const double W=Measure(S,F).X;if(W>Wide)F.Size*=float(Wide/W);Write(O,L,G,S,F,At,C);}
static TArray<FString> Wrapped(const FString& S,const FSlateFontInfo& F,double Wide){
 TArray<FString> Words_,R;S.ParseIntoArray(Words_,TEXT(" "));for(auto& W:Words_){if(R.Num()&&Measure(R.Last()+TEXT(" ")+W,F).X<=Wide)R.Last()+=TEXT(" ")+W;else R.Add(W);}return R;
}
// A few lines in a fixed space. Long ones, or a large text setting, are made smaller until they fit.
static void Para(const FGeometry& G,FSlateWindowElementList& O,int32 L,const FString& S,float Size,FVector2D At,double Wide,int32 Most,FLinearColor C){
 const float Least=Size*.62f;auto F=Font(EFace::Body,Size);auto Lines=Wrapped(S,F,Wide);while(Size>Least&&(Lines.Num()>Most||Measure(TEXT("Ag"),F).Y>27)){Size-=.5f;F=Font(EFace::Body,Size);Lines=Wrapped(S,F,Wide);}
 const double Step=Measure(TEXT("Ag"),F).Y*.96;for(int32 i=0;i<FMath::Min(Most,Lines.Num());i++)Write(O,L,G,Lines[i],F,At+FVector2D(0,i*Step),C);
}
static void Meter(const FGeometry& G,FSlateWindowElementList& O,int32 L,FVector2D At,FVector2D S,float K,FLinearColor C,float A){Box(O,L,G,Brush().White,At,S,Fade(Cream(),.14f*A));Box(O,L+1,G,Brush().White,At,FVector2D(S.X*FMath::Clamp(K,0.f,1.f),S.Y),Fade(C,A));}

// ---- the page
struct FFeatNav {TArray<TWeakPtr<SLitHot>> Tabs,Cards;TWeakPtr<SLitHot> Done;TWeakPtr<SScrollBox> List;static constexpr int32 Across=3;
 bool Go(const TSharedPtr<SLitHot>& From,int32 X,int32 Y,TSharedPtr<SLitHot>& To) const{
  const auto Find=[&](const TArray<TWeakPtr<SLitHot>>& In){return In.IndexOfByPredicate([&](const TWeakPtr<SLitHot>& W){return W.Pin()==From;});};
  const auto Card=[&](int32 i){To=Cards[i].Pin();if(auto Box_=List.Pin())Box_->ScrollDescendantIntoView(To,!Calm(),EDescendantScrollDestination::IntoView,10);};
  if(const int32 i=Find(Tabs);i>=0){if(X)To=Tabs[FMath::Clamp(i+X,0,Tabs.Num()-1)].Pin();else if(Y>0){if(Cards.Num())Card(0);else To=Done.Pin();}else return Playing();return true;}
  if(const int32 i=Find(Cards);i>=0){
   if(X){const int32 N=i+X;if(Cards.IsValidIndex(N)&&N/Across==i/Across)Card(N);return true;}
   const int32 N=i+Y*Across,Last=Cards.Num()-1;if(N<0)To=Tabs[FMath::Clamp(UI()->Tab,0,Tabs.Num()-1)].Pin();else if(N<=Last)Card(N);else if(Last/Across>i/Across)Card(Last);else To=Done.Pin();return true;
  }
  if(From==Done.Pin()){if(Y<0){if(Cards.Num())Card(Cards.Num()-1);else To=Tabs[0].Pin();}return true;}
  return false;
 }
};
static TSharedRef<SLitHot> FeatCard(int32 i){
 auto Hot=SNew(SLitHot).Look(ELook::Card);Hot->Listed=true;const TWeakPtr<SLitHot> Weak=Hot;
 Hot->SetContentHere(SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
  +OS[SNew(SLitDraw).Paint([i,Weak](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
   const auto& F=Feats()[i];const auto H=Weak.Pin();const float Heat=H?H->Heat:0;const bool Done=FeatDone(i),Hide=HiddenFeat(i);const FVector2D S(G.GetLocalSize());const auto& B=Brush();const FLinearColor C=TierColor(F.Tier);
   Box(O,L,G,B.Plate,FVector2D::ZeroVector,S,Fade(Mix(Ink(),C*.30f,Done?.32f+.3f*Heat:.12f*Heat).CopyWithNewOpacity(1),(Done?.86f:.60f)*A));
   if(Done)Box(O,L+1,G,B.FadeLeft,FVector2D(2,2),FVector2D(S.X*.7,S.Y-4),Fade(C,.13f*A));
   Box(O,L+1,G,B.Frame,FVector2D::ZeroVector,S,Fade(Mix(Done?C:Cream(),Ember(),Heat),(Done?.34f:.11f)*A+.6f*Heat*A));
   Emblem(G,O,L+2,FVector2D(16,(S.Y-94)*.5),94,i,Done,A);
   const FString Worth=FString::Printf(TEXT("%d"),FeatPoints(F.Tier));const auto W=Font(EFace::Head,24,10);const FVector2D M=Measure(Worth,W);Write(O,L+3,G,Worth,W,FVector2D(S.X-20-M.X,12),Fade(Done?C:Dim(),A));
   Fit(G,O,L+3,Hide?FString(TEXT("SECRET")):F.Name,Font(EFace::Head,28,20),FVector2D(126,10),S.X-126-34-M.X,Fade(Done?FLinearColor::White:Hide?Dim():Mix(Soft(),Cream(),Heat),A));
   Para(G,O,L+3,Hide?FString(TEXT("Keep playing. You will know it when it happens.")):F.Line,18,FVector2D(126,45),S.X-126-18,3,Fade(Done?Cream():Soft(),(Done?1.f:.88f)*A));
   const auto Small=Font(EFace::Bold,15,50);const double Y=S.Y-27;
   if(Done){const FDateTime When_=FeatWhen(i);const FString D=FString(TierName(F.Tier))+(When_.GetYear()>2000?TEXT("   /   ")+When_.ToString(TEXT("%d %b %Y")).ToUpper():FString());Box(O,L+3,G,Icon(TEXT("check")),FVector2D(126,Y+3),FVector2D(14,14),Fade(C,A));Write(O,L+3,G,D,Small,FVector2D(148,Y),Fade(C,.95f*A));}
   else if(F.Goal>1&&!Hide){const int32 N=FeatCount(i);const FString D=Number(N)+TEXT(" / ")+Number(F.Goal);const FVector2D Q=Measure(D,Small);Write(O,L+3,G,D,Small,FVector2D(S.X-20-Q.X,Y),Fade(Soft(),A));Meter(G,O,L+3,FVector2D(126,Y+7),FVector2D(S.X-126-20-FMath::Max(Q.X,80.)-16,5),float(N)/F.Goal,Mix(Soft(),C,.6f),A);}
   else Write(O,L+3,G,TierName(F.Tier),Small,FVector2D(126,Y),Fade(Dim(),.8f*A));})]);
 return Hot;
}
static TSharedRef<SWidget> AwardsPage(){
 const auto& All=Feats();const auto Nav=MakeShared<FFeatNav>();const int32 Tab=FMath::Clamp(UI()->Tab,0,int32(EFeatGroup::Groups));
 const auto In=[](int32 i,int32 Tab_){return !Tab_||int32(Feats()[i].Group)==Tab_-1;};
 auto Tabs=HB;
 for(int32 t=0;t<=int32(EFeatGroup::Groups);t++){
  int32 Have=0,Of=0;for(int32 i=0;i<All.Num();i++)if(In(i,t)){Of++;Have+=FeatDone(i);}if(t&&!Of)continue;
  auto B=Button(0,T(t?FString(FeatGroupName(EFeatGroup(t-1))).ToUpper():FString(TEXT("ALL"))),ELook::Tab,26,FMargin(16,5,16,9),[t]{UI()->Tab=t;UI()->Rebuild();},true,FText_(T(FString::Printf(TEXT("%d / %d"),Have,Of))),When([t]{return UI()->Tab==t;}));
  Nav->Tabs.Add(B);Tabs->AddSlot().AutoWidth().Padding(t?4:0,0,0,0)[B];
 }
 static FScrollBarStyle Rail;static FScrollBoxStyle Plain;static bool Styled=false;
 if(!Styled){Styled=true;const FSlateNoResource No;FSlateBrush Thumb=*Brush().White;Thumb.TintColor=Fade(Cream(),.35f);FSlateBrush Lit_=Thumb;Lit_.TintColor=Ember();
  Rail.SetHorizontalBackgroundImage(No).SetVerticalBackgroundImage(No).SetVerticalTopSlotImage(No).SetVerticalBottomSlotImage(No).SetHorizontalTopSlotImage(No).SetHorizontalBottomSlotImage(No).SetNormalThumbImage(Thumb).SetHoveredThumbImage(Lit_).SetDraggedThumbImage(Lit_);
  Plain.SetTopShadowBrush(No).SetBottomShadowBrush(No).SetLeftShadowBrush(No).SetRightShadowBrush(No);}
 // It never takes the keyboard: the game view keeps it, like everywhere else in the menus.
 auto List=SNew(SScrollBox).Style(&Plain).ScrollBarStyle(&Rail).ScrollBarThickness(FVector2D(6,6)).AnimateWheelScrolling(!Calm()).WheelScrollMultiplier(3.f).AllowOverscroll(EAllowOverscroll::No);List->SetIsFocusable(false);Nav->List=List;
 TSharedPtr<SHorizontalBox> Row;
 for(int32 i=0;i<All.Num();i++)if(In(i,Tab)){
  const int32 At=Nav->Cards.Num()%FFeatNav::Across;if(!At){Row=HB;List->AddSlot().Padding(0,0,0,12)[Row.ToSharedRef()];}
  auto Card=FeatCard(i);Nav->Cards.Add(Card);Row->AddSlot().AutoWidth().Padding(At?12:0,0,0,0)[SNew(SBox).WidthOverride(576).HeightOverride(150)[Card]];
 }
 auto Back=Button(9,T(TEXT("DONE")),ELook::Primary,36,FMargin(48,11));Nav->Done=Back;
 UI()->Route=[Nav](const TSharedPtr<SLitHot>& From,int32 X,int32 Y,TSharedPtr<SLitHot>& To){return Nav->Go(From,X,Y,To);};
 const auto Next=[]{int32 Need=0;const FString N=FeatTitleNext(Need);return N.IsEmpty()?FString(TEXT("Nothing left to prove.")):FString::Printf(TEXT("%s more to %s"),*Number(Need),*N);};
 auto Top=HB
  +HS[VB+VS[Label(TEXT("ACHIEVEMENTS   /   YOUR TITLE"))]+VS.Padding(0,-6,0,0)[Text(Live([]{return FeatTitle().ToUpper();}),EFace::Head,74,FSlateColor(Cream()),20)]
   +VS.Padding(0,2,0,0)[HB+HS.VAlign(VAlign_Center)[SNew(SLitDraw).Size(FVector2D(420,7)).Paint([](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){int32 Need=0;const bool Peak=FeatTitleNext(Need).IsEmpty();const float K=Peak?1.f:float(FeatScore())/FMath::Max(1,FeatScore()+Need);Meter(G,O,L,FVector2D::ZeroVector,FVector2D(G.GetLocalSize()),K,Teal(),A);})]+HS.VAlign(VAlign_Center).Padding(18,0,0,0)[Text(Live(Next),EFace::Bold,20,FSlateColor(Soft()))]]]
  +SHorizontalBox::Slot().FillWidth(1)[SNew(SBox)]
  +HS.VAlign(VAlign_Bottom).Padding(0,0,46,2)[SNew(SLitDraw).Size(FVector2D(440,84)).Paint([](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){ // how many of each tier
   const auto& All_=Feats();for(int32 t=0;t<4;t++){int32 Have=0,Of=0;for(int32 i=0;i<All_.Num();i++)if(int32(All_[i].Tier)==t){Of++;Have+=FeatDone(i);}const FLinearColor C=TierColor(ETier(t));const FVector2D P(t*112,2);const auto Pl=FeatArt(TEXT("_plate")),Ri=FeatArt(TEXT("_rim"));
    Box(O,L,G,Pl?Pl:Brush().Disc,P,FVector2D(42,42),Fade(t==3?FLinearColor(.006f,.004f,.004f):(C*.3f).CopyWithNewOpacity(1),A));Box(O,L+1,G,Ri?Ri:Brush().Ring,P,FVector2D(42,42),Fade(C,A));Write(O,L+1,G,FString::FromInt(Have),Font(EFace::Head,34),P+FVector2D(50,0),Fade(Cream(),A));Write(O,L+1,G,FString::Printf(TEXT("OF %d"),Of),Font(EFace::Bold,15,40),P+FVector2D(50,40),Fade(Dim(),A));Write(O,L+1,G,TierName(ETier(t)),Font(EFace::Bold,14,40),P+FVector2D(0,60),Fade(C,.9f*A));}})]
  +HS.VAlign(VAlign_Bottom)[VB+VS.HAlign(HAlign_Right)[Label(TEXT("SCORE"))]+VS.HAlign(HAlign_Right)[HB+HS[Text(Live([]{return Number(FeatScore());}),EFace::Head,74,FSlateColor(Cream()))]+HS.VAlign(VAlign_Bottom).Padding(10,0,0,13)[Text(Live([]{return TEXT("/ ")+Number(FeatScoreMost());}),EFace::Head,32,FSlateColor(Dim()))]]];
 auto O=SNew(SOverlay)+OS.Padding(72,Playing()?62:142,60,40)[VB
  +VS.Padding(0,0,12,0)[Top]+VS.Padding(-16,14,0,14)[Tabs]
  +SVerticalBox::Slot().FillHeight(1)[Reveal(List,0,FVector2D(0,18))]
  +VS.Padding(0,16,0,0)[HB+HS[Back]+HS.VAlign(VAlign_Center).Padding(24,0,0,0)[SNew(SBox).Visibility(Seen([]{return Playing();}))[Text(Live([]{return FString(Solo(Me())?TEXT("The game is paused."):TEXT("The match keeps running."));}),EFace::Bold,20,FSlateColor(Ember()))]]]];
 if(!Playing())O->AddSlot()[TopBar()];return O;
}

// ---- during a match
static constexpr double ToastW=500,ToastH=146;
static void Circle(const FGeometry& G,FSlateWindowElementList& O,int32 L,FVector2D Mid,double R,float Thick,FLinearColor C){
 TArray<FVector2f> P;constexpr int32 N=56;P.Reserve(N+1);for(int32 i=0;i<=N;i++){const double A=2*PI*i/N;P.Add(FVector2f(Mid+FVector2D(FMath::Cos(A),FMath::Sin(A))*R));}
 FSlateDrawElement::MakeLines(O,L,G.ToPaintGeometry(),MoveTemp(P),ESlateDrawEffect::None,C,true,Thick);
}
static void Shard_(const FGeometry& G,FSlateWindowElementList& O,int32 L,FVector2D Mid,double Long,double Thin,float Way,FLinearColor C){
 const FVector2f S(Long,Thin);FSlateDrawElement::MakeRotatedBox(O,L,G.ToPaintGeometry(S,FSlateLayoutTransform(FVector2f(Mid)-S*.5f)),Brush().White,ESlateDrawEffect::None,Way,TOptional<FVector2f>(),FSlateDrawElement::RelativeToElement,C);
}
// How long each tier charges up before it lands. Keep in step with Pipeline/Guns/stings.py.
static float ChargeTime(int32 Tier){static const float Up[]={.30f,.38f,.50f,.66f};return Up[FMath::Clamp(Tier,0,3)];}
TSharedRef<SWidget> Toast(){
 // Right side, under the objective and clear of the crosshair, the map, the wave calls and the ammo.
 // Light is drawn in to a point, it bursts, and the card is thrown open by the blast.
 return SNew(SLitDraw).Size(FVector2D(1920,1080)).Paint([](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
  const auto U=UI();if(!U||!Feats().IsValidIndex(U->Toast))return;const auto& F=Feats()[U->Toast];const auto& B=Brush();const FLinearColor C=TierColor(F.Tier),Hot=Mix(C,FLinearColor::White,.65f);const int32 Tier=FMath::Clamp(int32(F.Tier),0,3);
  const bool Still=Calm();const float Up=Still?0.f:ChargeTime(Tier),K=U->ToastAge-Up,Out=FMath::Clamp((ULitUI::ToastStay-U->ToastAge)/.32f,0.f,1.f);
  const FVector2D At(G.GetLocalSize().X-44-ToastW+(Still?0:(1-Out)*60),U->Screen==ULitUI::Main?150:300),Core=At+FVector2D(66,ToastH*.5);
  if(K<0){
   const float V=FMath::Clamp(U->ToastAge/Up,0.f,1.f),E=V*V;const double Glow=70+230*E;Box(O,L,G,B.Glow,Core-FVector2D(Glow,Glow)*.5,FVector2D(Glow,Glow),Fade(C,(.15f+.85f*E)*A));
   for(int32 i=0;i<26+8*Tier;i++){FRandomStream R(i*131+7);const float Way=R.FRandRange(0.f,2*PI),Go=float(FMath::Frac(V*R.FRandRange(1.1f,1.9f)+R.FRand())),Far=(1-Go*Go)*(150+70*Tier);
    Shard_(G,O,L+1,Core+FVector2D(FMath::Cos(Way),FMath::Sin(Way))*Far,8+34*Go,2.2,Way,Fade(Hot,Go*(.3f+.7f*V)*A));}
   for(int32 r=0;r<2;r++){const float Q=FMath::Clamp(V*1.35f-.35f*r,0.f,1.f);Circle(G,O,L+1,Core,170+40*Tier-(130+40*Tier)*Q*Q,1.5f+2.5f*Q,Fade(Hot,Q*.8f*A));}
   const double Dot=8+40*E;Box(O,L+2,G,B.Round,Core-FVector2D(Dot,Dot)*.5,FVector2D(Dot,Dot),Fade(FLinearColor::White,V*A));return;
  }
  A*=Out*(Still?FMath::Clamp(K/.42f,0.f,1.f):1.f);const float Open=Still?1.f:1-FMath::Pow(1-FMath::Clamp(K/.3f,0.f,1.f),4.f),Blast=Still?0.f:FMath::Exp(-K*7),Words_=Still?1.f:FMath::Clamp((K-.14f)/.18f,0.f,1.f);const FVector2D S(FMath::Lerp(132.,ToastW,double(Open)),ToastH);
  Box(O,L,G,B.Glow,At-FVector2D(46,46)-FVector2D(90,90)*Blast,S+FVector2D(92,92)+FVector2D(180,180)*Blast,Fade(C,FMath::Min(1.f,.2f+1.2f*Blast)*A));
  Box(O,L+1,G,B.Plate,At,S,Fade(FLinearColor(.0055f,.0048f,.0042f),.94f*A));Box(O,L+2,G,B.FadeLeft,At+FVector2D(3,3),FVector2D(S.X*.75,S.Y-6),Fade(C,(.17f+.6f*Blast)*A));Box(O,L+2,G,B.Frame,At,S,Fade(Mix(C,FLinearColor::White,Blast),(.42f+.58f*Blast)*A));Box(O,L+2,G,B.White,At+FVector2D(0,5),FVector2D(4,S.Y-10),Fade(C,A));
  if(!Still){
   // Rays turn slowly behind the emblem of the rarer ones.
   if(Tier>0)for(int32 i=0;i<12;i++){const float Way=i*PI/6+K*.35f;const double Long=34+10*Tier+6*FMath::Sin(K*2.4+i*2.1);Shard_(G,O,L+2,Core+FVector2D(FMath::Cos(Way),FMath::Sin(Way))*(40+Long*.5),Long,3,Way,Fade(C,(.10f+.05f*Tier+.5f*Blast)*A));}
   for(int32 r=0;r<1+(Tier+1)/2;r++){const float Q=(K-.09f*r)/(.5f+.06f*Tier);if(Q>0&&Q<1){const float E=1-FMath::Cube(1-Q);Circle(G,O,L+3,Core,44+(230+80*Tier)*E,FMath::Max(1.f,9*(1-Q)),Fade(r?C:Hot,FMath::Square(1-Q)*A));}}
   for(int32 i=0;i<22+14*Tier;i++){FRandomStream R(i*77+U->Toast*13);const float Way=R.FRandRange(0.f,2*PI),Speed=R.FRandRange(150.f,640.f+120*Tier),Life=R.FRandRange(.35f,1.f);if(K>Life)continue;const float Slow=(1-FMath::Exp(-3.2f*K))/3.2f;
    const FVector2D V(FMath::Cos(Way)*Speed*FMath::Exp(-3.2f*K),FMath::Sin(Way)*Speed*FMath::Exp(-3.2f*K)+420*K);Shard_(G,O,L+3,Core+FVector2D(FMath::Cos(Way),FMath::Sin(Way))*Speed*Slow+FVector2D(0,210*K*K),5+V.Size()*.045,2.4,float(FMath::Atan2(V.Y,V.X)),Fade(i%3?C:Hot,(1-FMath::Square(K/Life))*A));}
   const float Sweep=(K-.34f)/.5f;if(Sweep>0&&Sweep<1){const double X=Sweep*(S.X-90);Box(O,L+3,G,B.FadeRight,At+FVector2D(X,3),FVector2D(60,S.Y-6),Fade(Hot,.34f*FMath::Sin(Sweep*PI)*A));Box(O,L+3,G,B.FadeLeft,At+FVector2D(X+60,3),FVector2D(26,S.Y-6),Fade(Hot,.34f*FMath::Sin(Sweep*PI)*A));}
  }
  // The emblem is slammed down, overshoots a little and settles.
  const float Down=FMath::Clamp(K/.2f,0.f,1.f),Pop=Still?1.f:1+1.5f*FMath::Square(1-Down)-.13f*FMath::Sin(FMath::Clamp((K-.17f)/.22f,0.f,1.f)*PI);const double E=96*Pop;Emblem(G,O,L+3,Core-FVector2D(E,E)*.5,E,U->Toast,true,A,Still?-1:(K-.4f)/.6f);
  if(Blast>.02f){Box(O,L+4,G,B.White,At,S,Fade(FLinearColor::White,.75f*FMath::Exp(-K*13)*A));const double R=170+260*Blast;Box(O,L+4,G,B.Round,Core-FVector2D(R,R)*.5,FVector2D(R,R),Fade(Hot,.8f*FMath::Exp(-K*11)*A));}
  if(Words_<=0)return;A*=Words_;const double X=126+(Still?0:26*FMath::Square(1-Words_));const auto Small=Font(EFace::Bold,15,90);
  Write(O,L+3,G,FString(TEXT("ACHIEVEMENT   /   "))+TierName(F.Tier),Small,At+FVector2D(X,13),Fade(C,A));
  // The points count up.
  const int32 Full=FeatPoints(F.Tier);const FString Worth=FString::Printf(TEXT("+%d"),Still?Full:FMath::RoundToInt(Full*FMath::Clamp((K-.2f)/.5f,0.f,1.f)));const auto W=Font(EFace::Head,24);Write(O,L+3,G,Worth,W,At+FVector2D(ToastW-18-Measure(Worth,W).X,8),Fade(C,A));
  Fit(G,O,L+3,F.Name,Font(EFace::Head,34,20),At+FVector2D(X,29),ToastW-X-18,Fade(FLinearColor::White,A));
  Para(G,O,L+3,F.Line,17,At+FVector2D(X,70),ToastW-X-16,3,Fade(Soft(),A));});
}
// It charges, lands and rings out; better tiers charge longer and land harder. Made by Pipeline/Guns/stings.py.
void Chime(AActor* Near,int32 Tier){if(auto F=Near?AGunFX::Get(Near):nullptr)F->Cue(FString::Printf(TEXT("Feat%d"),FMath::Clamp(Tier,0,3)),.95f);}
// The challenges still open, for the tablet. Broken ones sink to the end.
static void DrawRuns(const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
 auto Runs=FeatRuns(Me());Runs.RemoveAll([](const FFeatRun& R){return !Feats().IsValidIndex(R.Feat);});Runs.StableSort([](const FFeatRun& X,const FFeatRun& Y){return !X.Broken&&Y.Broken;});const double W=G.GetLocalSize().X;const auto F=Font(EFace::Bold,19,10),N=Font(EFace::Body,18);
 Write(O,L,G,TEXT("CHALLENGES THIS MATCH"),Font(EFace::Bold,16,90),FVector2D(0,0),Fade(Dim(),A));
 if(Runs.IsEmpty()){Write(O,L,G,TEXT("None running. New ones start with the first wave."),N,FVector2D(0,29),Fade(Soft(),A));return;}
 const int32 Rows=FMath::Min(5,Runs.Num());
 for(int32 i=0;i<Rows;i++){const auto& R=Runs[i];const auto& X=Feats()[R.Feat];const double Y=27+i*33;const FLinearColor C=R.Broken?Dim():TierColor(X.Tier);Box(O,L,G,Brush().White,FVector2D(0,Y+31),FVector2D(W,1),Fade(Cream(),.09f*A));
  if(auto B=FeatArt(TEXT("_plate")))Box(O,L,G,B,FVector2D(0,Y+7),FVector2D(18,18),Fade(C,(R.Broken?.4f:1.f)*A));
  const FString Now_=R.Now.IsEmpty()&&R.Broken?FString(TEXT("broken")):R.Now;const double M=FMath::Min(Measure(Now_,N).X,W*.45);Fit(G,O,L+1,Now_,N,FVector2D(W-M,Y+4),W*.45,Fade(R.Broken?Red():Soft(),A));
  Fit(G,O,L+1,HiddenFeat(R.Feat)?FString(TEXT("SECRET")):X.Name,F,FVector2D(30,Y+3),W-30-M-16,Fade(R.Broken?Dim():Cream(),A));}
 if(Runs.Num()>Rows)Write(O,L,G,FString::Printf(TEXT("and %d more"),Runs.Num()-Rows),Font(EFace::Body,16),FVector2D(0,27+Rows*33+4),Fade(Dim(),A));
}
// What this match earned, on the results screen.
static void DrawEarned(const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
 const auto U=UI();if(!U||U->Earned.IsEmpty())return;const auto& E=U->Earned;const double W=G.GetLocalSize().X;const int32 Rows=FMath::Min(E.Num(),E.Num()>5?4:5);int32 Points=0;for(int32 i:E)if(Feats().IsValidIndex(i))Points+=FeatPoints(Feats()[i].Tier);
 Write(O,L,G,TEXT("ACHIEVEMENTS EARNED"),Font(EFace::Bold,17,90),FVector2D(0,0),Fade(Dim(),A));const FString P=FString::Printf(TEXT("+%d"),Points);const auto Big=Font(EFace::Head,26);Write(O,L,G,P,Big,FVector2D(W-Measure(P,Big).X,-6),Fade(Teal(),A));
 for(int32 i=0;i<Rows;i++){const int32 X=E[E.Num()-1-i];if(!Feats().IsValidIndex(X))continue;const auto& F=Feats()[X];const FLinearColor C=TierColor(F.Tier);const float K=Rise(.7f+.14f*i,.45f);const FVector2D At((1-K)*60,32+i*64);const float B=A*K;
  Box(O,L,G,Brush().Plate,At,FVector2D(W-At.X,58),Fade(Ink(),.7f*B));Box(O,L+1,G,Brush().FadeLeft,At,FVector2D(W*.6,58),Fade(C,.16f*B));Emblem(G,O,L+1,At+FVector2D(9,4),50,X,true,B);
  Fit(G,O,L+3,F.Name,Font(EFace::Head,26,20),At+FVector2D(72,3),W-72-20,Fade(Cream(),B));Para(G,O,L+3,F.Line,F.Line.Len()>58?13.5f:16.f,At+FVector2D(72,F.Line.Len()>58?28:33),W-72-14,F.Line.Len()>58?2:1,Fade(Soft(),B));}
 if(E.Num()>Rows)Write(O,L,G,FString::Printf(TEXT("and %d more"),E.Num()-Rows),Font(EFace::Bold,17),FVector2D(0,32+Rows*64+4),Fade(Soft(),A));
}
