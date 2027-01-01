// Achievements: the page, the pop-up, this match's challenges and what was earned. Part of LitScreens.cpp.
// The flat figures in Content/Ward/UI/Feats come from Pipeline/Menus/feats.py; emblems.mjs forges the emblems out of them.
static FLinearColor TierColor(ETier T){
 static const FColor C[]={FColor(214,136,82),FColor(196,210,222),FColor(255,200,66),FColor(255,98,58)};return FLinearColor::FromSRGBColor(C[FMath::Clamp(int32(T),0,3)]);
}
static const TCHAR* TierName(ETier T){static const TCHAR* N[]={TEXT("BRONZE"),TEXT("SILVER"),TEXT("GOLD"),TEXT("BLACKOUT")};return N[FMath::Clamp(int32(T),0,3)];}
static bool HiddenFeat(int32 i){return Feats()[i].Secret&&!FeatDone(i);}
// The forged plates and figures: Content/Ward/UI/Rewards, made by Pipeline/Menus/emblems.mjs. Kept in two sizes, because the screen
// shrinks a picture badly: small for the pages, whole for the big moments.
static const FSlateBrush* RewardArt(const FString& Name,bool Big){
 static TMap<FString,FSlateBrush*> Known;const FString Key=Name+(Big?TEXT("+"):TEXT("-"));if(auto Found=Known.Find(Key))return *Found;
 static TArray<TStrongObjectPtr<UTexture2D>> Kept;TArray<uint8> Bytes;FImage Whole,Small;UTexture2D* X=nullptr;
 if(FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Ward/UI/Rewards")/(Name+TEXT(".png"))),FILEREAD_Silent)&&FImageUtils::DecompressImage(Bytes.GetData(),Bytes.Num(),Whole)){
  if(Big)X=FImageUtils::CreateTexture2DFromImage(Whole);else{const int32 N=Whole.SizeX>256?192:96;Whole.ResizeTo(Small,N,N,ERawImageFormat::BGRA8,EGammaSpace::sRGB);X=FImageUtils::CreateTexture2DFromImage(Small);}}
 if(!X){UE_LOG(LogTemp,Display,TEXT("MENU reward %s: unavailable"),*Name);return Known.Add(Key,nullptr);}
 X->NeverStream=true;Kept.Emplace(X);return Known.Add(Key,new FSlateImageBrush(X,FVector2D(X->GetSizeX(),X->GetSizeY())));
}
// What a figure is tinted with, for each plate.
static FLinearColor FigureTone(int32 Plate){static const FLinearColor C[]={FLinearColor(1,.60f,.32f),FLinearColor(.86f,.94f,1),FLinearColor(1,.76f,.28f),FLinearColor(1,.36f,.12f),FLinearColor(.82f,.86f,.90f)};return C[FMath::Clamp(Plate,0,4)];}
static FLinearColor PlateGlow(int32 Plate){return Plate>3?FLinearColor(.80f,.84f,.90f):TierColor(ETier(FMath::Max(0,Plate)));}
// Glint runs from 0 to 1 as a bright band crosses the plate; anything else leaves it out.
static void GlintOver(const FGeometry& G,FSlateWindowElementList& O,int32 L,FVector2D At,double Size,const FSlateBrush* Mask,float Glint,float A){
 if(Glint<0||Glint>1||!Mask)return;const auto P=[&](double X,double Y){return FVector2f(G.GetAccumulatedRenderTransform().TransformPoint(FVector2f(At+FVector2D(X,Y)*Size)));};const double X=-.6+1.9*Glint;
 // Slices inside each other, so the light is brightest in the middle and has soft edges.
 for(int32 i=0;i<5;i++){const double W=.13-.026*i;O.PushClip(FSlateClippingZone(P(X+.35-W,0),P(X+.35+W,0),P(X+.09-W,1),P(X+.09+W,1)));Box(O,L,G,Mask,At,FVector2D(Size,Size),FLinearColor(1,.96f,.86f,.09f*A));O.PopClip();}
}
static void Emblem(const FGeometry& G,FSlateWindowElementList& O,int32 L,FVector2D At,double Size,int32 i,bool Done,float A,float Glint=-1){
 if(!Feats().IsValidIndex(i))return;const auto& F=Feats()[i];const auto& B=Brush();const int32 Tier=int32(F.Tier);const FVector2D S(Size,Size);const FLinearColor C=TierColor(F.Tier);const bool Top=F.Tier==ETier::Blackout,Hide=HiddenFeat(i)&&!Done;
 const auto Plate=RewardArt(FString::Printf(TEXT("plate%d"),Tier),false);
 if(Done)Box(O,L,G,B.Round,At-S*.36,S*1.72,Fade(C,(Top?.42f*Flicker(float(i)):.13f)*A));
 Box(O,L+1,G,Plate?Plate:B.Disc,At,S,Done?FLinearColor(1,1,1,A):FLinearColor(.17f,.165f,.16f,.8f*A));
 if(Done&&Top)Box(O,L+2,G,RewardArt(TEXT("fire3"),false),At,S,FLinearColor(1,1,1,.8f*Flicker(float(i)+3)*A));
 const FSlateBrush* Art=RewardArt(Hide?FString(TEXT("lock")):F.Icon.ToString(),false);const double K=Hide?.34:.47;if(!Art)Art=Icon(TEXT("crown"));
 Box(O,L+3,G,Art,At+S*(1-K)*.5,S*K,Done?Fade(FigureTone(Tier),A):FLinearColor(.24f,.23f,.22f,.9f*A));
 if(Done)GlintOver(G,O,L+4,At,Size,RewardArt(FString::Printf(TEXT("mask%d"),Tier),false),Glint,A);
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
   if(Done){const FDateTime When_=FeatWhen(i);const FString D=FString(TierName(F.Tier))+(When_.GetYear()>2000?TEXT("   /   ")+ShortDate(When_).ToUpper():FString());Box(O,L+3,G,Icon(TEXT("check")),FVector2D(126,Y+3),FVector2D(14,14),Fade(C,A));Write(O,L+3,G,D,Small,FVector2D(148,Y),Fade(C,.95f*A));}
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
   const auto& All_=Feats();for(int32 t=0;t<4;t++){int32 Have=0,Of=0;for(int32 i=0;i<All_.Num();i++)if(int32(All_[i].Tier)==t){Of++;Have+=FeatDone(i);}const FLinearColor C=TierColor(ETier(t));const FVector2D P(t*112,2);const auto Pl=RewardArt(FString::Printf(TEXT("plate%d"),t),false);
    Box(O,L,G,Pl?Pl:Brush().Disc,P-FVector2D(4,4),FVector2D(52,52),FLinearColor(1,1,1,A));Write(O,L+1,G,FString::FromInt(Have),Font(EFace::Head,34),P+FVector2D(50,0),Fade(Cream(),A));Write(O,L+1,G,FString::Printf(TEXT("OF %d"),Of),Font(EFace::Bold,15,40),P+FVector2D(50,40),Fade(Dim(),A));Write(O,L+1,G,TierName(ETier(t)),Font(EFace::Bold,14,40),P+FVector2D(0,60),Fade(C,.9f*A));}})]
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
// ---- big moments: a strip for a good deed in a fight, a card at the side, and the middle of the screen or all of it when there is time to look.
// Everything is timed from the moment the sound lands. Which one is shown, and when, is decided in StageStep below.
enum class EForm:uint8 {None,Strip,Card,Centre,Whole};
// Time is the game's own, so a slow machine or a stall does not skip anything.
struct FPodium {
 TArray<FMoment> Queue,Owed;FMoment Now;TArray<FString> Also;EForm Form=EForm::None;FString Sting;float Age=0,End=0,Rest=0,Hit=0,Start=0;bool Cued=false,Mute=false;bool Struck=false;int32 Seed=1;
 float Poll=0,Near=1e9f,Quiet=0,Unhurt=99,PhaseFor=99;int32 Life=0,Phase=-1,Warm=0;bool Down=false;double Said=0,Shout=-99;TWeakObjectPtr<UAudioComponent> Voice;FVoiceRule Rule;double Time=0;TWeakObjectPtr<UWorld> World;
 bool Held=false,Let=false;float Left=0;int32 Bell=0;TArray<FMoment> Given; // behind a scene: how long until the notices come, and what the full screen named besides its own
};
static FPodium& Podium(){static FPodium S;return S;}
// When each sound lands, in seconds. RewardRiff is the one the owner picked: the emblem is put together on the chords that lead up to its
// last one, and locks on that. RewardLong is cut out of it by Pipeline/Guns/cuts.mjs; keep the times in step. No name is no sound.
static float HitTime(const FString& Sting){return Sting==TEXT("RewardRiff")?1.20f:Sting==TEXT("RewardLong")?.405f:0.f;}
static constexpr float Beats[]={0,.2f,.4f,.8f,1.0f};
static float Ease(float V){return 1-FMath::Cube(1-FMath::Clamp(V,0.f,1.f));}
// Thrown at the screen from close by; it lands, gives a little and settles.
static float Slam(float K,float From){return 1+(From-1)*FMath::Square(1-FMath::Clamp(K/.12f,0.f,1.f))-.04f*FMath::Sin(FMath::Clamp((K-.10f)/.16f,0.f,1.f)*PI);}
static void Triangles(const FGeometry& G,FSlateWindowElementList& O,int32 L,const FSlateBrush* B,const TArray<FSlateVertex>& V,const TArray<SlateIndex>& I){
 if(B&&V.Num()&&FSlateApplication::IsInitialized())FSlateDrawElement::MakeCustomVerts(O,L,FSlateApplication::Get().GetRenderer()->GetResourceHandle(*B),V,I,nullptr,0,0);
}
static FSlateVertex Corner(const FGeometry& G,FVector2D P,FVector2D UV,FLinearColor C){return FSlateVertex::Make<ESlateVertexRounding::Disabled>(G.GetAccumulatedRenderTransform(),FVector2f(P),FVector2f(UV),C.ToFColor(false));}
// Beams of light that fade away from the middle.
static void Beams(const FGeometry& G,FSlateWindowElementList& O,int32 L,FVector2D Mid,int32 Count,double Long,float Turn,FLinearColor C,int32 Seed){
 TArray<FSlateVertex> V;TArray<SlateIndex> I;for(int32 i=0;i<Count;i++){FRandomStream R(i*61+Seed);const float Way=2*PI*(i+R.FRandRange(-.3f,.3f))/Count+Turn*(i%2?1.f:-.6f),Half=R.FRandRange(.03f,.10f);const double Far=Long*R.FRandRange(.55f,1.f);
  const SlateIndex At=V.Num();V.Add(Corner(G,Mid,FVector2D(.5,.5),C));for(int32 s:{-1,1})V.Add(Corner(G,Mid+FVector2D(FMath::Cos(Way+s*Half),FMath::Sin(Way+s*Half))*Far,FVector2D(.5,.5),C.CopyWithNewOpacity(0)));I.Append({At,SlateIndex(At+1),SlateIndex(At+2)});}
 Triangles(G,O,L,Brush().White,V,I);
}
// A picture broken into shards. Apart 0 is whole; at 1 they are scattered wide and turned. With Riff, the time in the riff, a few more lock into place on every chord.
static void Broken(const FGeometry& G,FSlateWindowElementList& O,int32 L,const FSlateBrush* B,FVector2D Mid,double Size,float Apart,int32 Seed,FLinearColor C,float Riff=-1){
 if(!B||C.A<=.002f)return;if(Apart<=.001f&&Riff<0){Box(O,L,G,B,Mid-FVector2D(Size,Size)*.5,FVector2D(Size,Size),C);return;}
 constexpr int32 N=11;TArray<FSlateVertex> V;TArray<SlateIndex> I;const auto Angle=[&](int32 i){FRandomStream R((i%N)*37+Seed);return 2*PI*(i+.62*R.FRandRange(-.5f,.5f))/N;};const auto Ray=[](double W){return FVector2D(FMath::Cos(W),FMath::Sin(W));};const auto Rim=[&](double W){const auto Q=Ray(W);return Q*(.5/FMath::Max(FMath::Abs(Q.X),FMath::Abs(Q.Y)));};
 for(int32 i=0;i<N;i++){const double A=Angle(i),Z=Angle(i+1)+(i==N-1?2*PI:0);
  for(int32 Ring=0;Ring<2;Ring++){TArray<FVector2D> P;if(!Ring)P={FVector2D::ZeroVector,Ray(A)*.25,Ray(Z)*.25};else{P={Ray(A)*.25,Rim(A)};for(int32 q=-4;q<9;q++){const double K=PI*(.25+.5*q);if(K>A&&K<Z)P.Add(Rim(K));}P.Add(Rim(Z));P.Add(Ray(Z)*.25);}
   FVector2D Core(0,0);for(auto& Q:P)Core+=Q/P.Num();FRandomStream R(i*2+Ring+Seed*7);float Far=Apart;FLinearColor Q_=C;if(Riff>=0){const float T=(Riff-Beats[(i*3+Ring*2)%5]+.17f)/.17f;if(T<=0)continue;Far=1.2f*FMath::Square(1-FMath::Min(1.f,T));Q_=Fade(Mix(C,FLinearColor(1,.85f,.55f),FMath::Exp(-FMath::Max(0.f,T-1)*1.4f)*.8f),FMath::Min(1.f,T*1.5f));}const double Go=Far*R.FRandRange(.7f,1.9f)*(Ring?1.:.6),Turn=Far*R.FRandRange(-2.6f,2.6f);const FVector2D Off=Core.GetSafeNormal()*Go;const double c=FMath::Cos(Turn),s=FMath::Sin(Turn);
   const SlateIndex At=V.Num();for(auto& Q:P){const FVector2D E=Q-Core;V.Add(Corner(G,Mid+(Core+Off+FVector2D(E.X*c-E.Y*s,E.X*s+E.Y*c))*Size,Q+FVector2D(.5,.5),Q_));}for(int32 k=2;k<P.Num();k++)I.Append({At,SlateIndex(At+k-1),SlateIndex(At+k)});}}
 Triangles(G,O,L,B,V,I);
}
static void Sparks(const FGeometry& G,FSlateWindowElementList& O,int32 L,FVector2D Mid,float K,int32 Count,float Fast,double Wide,FLinearColor C,float A,int32 Seed){
 if(K<=0)return;for(int32 i=0;i<Count;i++){FRandomStream R(i*77+Seed*13);const float Way=R.FRandRange(0.f,2*PI),Speed=Fast*R.FRandRange(.2f,1.f),Life=R.FRandRange(.4f,1.5f);if(K>Life)continue;const float Drag=FMath::Exp(-2.8f*K),Gone=(1-Drag)/2.8f;const FVector2D Ray(FMath::Cos(Way),FMath::Sin(Way)),V(Ray.X*Speed*Drag,Ray.Y*Speed*Drag+420*K);
  Shard_(G,O,L,Mid+Ray*(Wide+Speed*Gone)+FVector2D(0,210*K*K),5+V.Size()*.04,2.6,float(FMath::Atan2(V.Y,V.X)),Fade(i%3?C:Mix(C,FLinearColor::White,.7f),(1-FMath::Square(K/Life))*A));}
}
// The emblem: shards of glowing metal fly together, lock on the beat and cool, and the figure is stamped into it. K counts from the beat, Out goes to 0 at the end.
static void Forged(const FGeometry& G,FSlateWindowElementList& O,int32 L,FVector2D Mid,double Size,const FMoment& M,float K,float Up,float Out,float A,int32 Seed,bool Big){
 const bool Still=Calm();const auto& B=Brush();const int32 P=FMath::Clamp(M.Plate,0,4);const auto Plate=RewardArt(FString::Printf(TEXT("plate%d"),P),Big),Mask=RewardArt(FString::Printf(TEXT("mask%d"),P),Big);const FLinearColor C=PlateGlow(P);
 if(K<0){if(Still||Up<=0||K<-Up)return;const float V=FMath::Clamp(1+K/Up,0.f,1.f),Heat=V*V;const bool Riff=Up>1;float Beat=0;if(Riff)for(float b:Beats)if(K+Up>=b)Beat=FMath::Exp(-(K+Up-b)*8);
  const double Glow=Size*(1.3+1.1*Heat+.7*Beat);Box(O,L,G,B.Round,Mid-FVector2D(Glow,Glow)*.5,FVector2D(Glow,Glow),Fade(FLinearColor(1,.38f,.08f),FMath::Min(.75f,.10f+.35f*Heat+.35f*Beat)*A));
  // The metal itself, with the heat over it, so it is a thing and not a cut-out.
  if(Plate)Broken(G,O,L+1,Plate,Mid,Size*(1+.03*Beat),Riff?0:1.5f*(1-Heat*V),Seed,FLinearColor(1,1,1,(Riff?1.f:FMath::Min(1.f,V*1.6f))*A),Riff?K+Up:-1);
  Broken(G,O,L+2,Mask,Mid,Size*(1+.03*Beat),Riff?0:1.5f*(1-Heat*V),Seed,Fade(Mix(FLinearColor(.75f,.12f,.02f),FLinearColor(1,.62f,.22f),Riff?.2f+.5f*Beat+.3f*Heat:Heat),(Riff?.34f+.4f*Beat+.18f*Heat:FMath::Min(1.f,V*1.6f)*.7f)*A),Riff?K+Up:-1);return;}
 const float Fall=Still?1.f:Slam(K,Up>0?1.22f:1.9f),Heat=Still?0.f:FMath::Exp(-K*3.4f),In=Still?FMath::Clamp(K/.35f,0.f,1.f):FMath::Clamp(K/.03f+(Up>0),0.f,1.f),Apart=Still?0.f:.5f*FMath::Square(1-Out);A*=In*Out;Size*=Fall;const FVector2D S(Size,Size),At=Mid-S*.5;
 Box(O,L,G,B.Round,Mid-S*(.86+.5*Heat),S*(1.72+Heat),Fade(C,(.20f+.6f*Heat)*(P==3?Flicker(2):1.f)*A));Box(O,L,G,B.Round,At+FVector2D(0,Size*.05),S,FLinearColor(0,0,0,.6f*A));
 Broken(G,O,L+1,Plate?Plate:B.Disc,Mid,Size,Apart,Seed,FLinearColor(1,1,1,A));if(P==3)Broken(G,O,L+2,RewardArt(TEXT("fire3"),Big),Mid,Size,Apart,Seed,FLinearColor(1,1,1,(.65f+.35f*Flicker(7))*A));
 // Red hot when it locks, and it cools from there.
 if(Heat>.02f)Broken(G,O,L+2,Mask,Mid,Size,Apart,Seed,Fade(Mix(FLinearColor(1,.16f,.02f),FLinearColor(1,.86f,.62f),Heat*1.3f-.3f),FMath::Min(1.f,Heat*1.15f)*A));
 const float Late=K-(Still?0.f:.07f);if(Late>0){const double E=Size*(P==4?.43:.47)*(Still?1.f:Slam(Late,2.1f));const auto Art=RewardArt(M.Icon.ToString(),Big);Box(O,L+3,G,Art?Art:Icon(TEXT("crown")),Mid-FVector2D(E,E)*.5-FVector2D(0,P==4?Size*.03:0),FVector2D(E,E),Fade(Mix(FigureTone(P),FLinearColor::White,Heat),FMath::Clamp(Late/.05f,0.f,1.f)*A));}
 if(!Still&&Apart<.001f)GlintOver(G,O,L+4,At,Size,Mask,(K-.55f)/.6f,A);
}
// Big words that hit. For a blink the colours come apart, as on a camera that was struck.
static void Struck(const FGeometry& G,FSlateWindowElementList& O,int32 L,const FString& S,FSlateFontInfo F,FVector2D Mid,double Wide,float K,float From,FLinearColor C,float A){
 if(K<0||S.IsEmpty())return;double W=Measure(S,F).X;if(W>Wide){F.Size*=float(Wide/W);W=Measure(S,F).X;}const bool Still=Calm();const float Size=Still?1.f:Slam(K,From);A*=FMath::Clamp(K/(Still?.3f:.05f),0.f,1.f);const FVector2D All(G.GetLocalSize()),M(W,Measure(S,F).Y),At=Mid-M*.5;
 const FGeometry Q=G.MakeChild(FSlateRenderTransform(FScale2f(Size)),FVector2f(Mid/All));Write(O,L,Q,S,F,At+FVector2D(0,3),FLinearColor(0,0,0,.8f*A));const float Split=Still?0.f:FMath::Clamp(1-K/.16f,0.f,1.f);
 if(Split>0){Write(O,L,Q,S,F,At-FVector2D(14*Split,0),FLinearColor(1,.05f,.03f,.8f*A));Write(O,L,Q,S,F,At+FVector2D(14*Split,0),FLinearColor(.03f,.7f,1,.8f*A));}
 Write(O,L+1,Q,S,F,At,Fade(Mix(C,FLinearColor::White,Split),A));
}
static FString Worth(const FMoment& M){return Feats().IsValidIndex(M.Feat)?FString::Printf(TEXT("+%d"),FeatPoints(Feats()[M.Feat].Tier)):FString();}
// The middle of the screen. Big: all of it, with the picture going down before the blow. Otherwise it stays above the crosshair.
static void DrawCentre(const FGeometry& G0,FSlateWindowElementList& O,int32 L,float A,bool Big){
 const auto& T=Podium();const auto& M=T.Now;const auto& B=Brush();const FVector2D S(G0.GetLocalSize());const bool Still=Calm(),Dark=Big&&M.Plate==3;const float Hit=T.Hit,K=T.Age-Hit,Out=FMath::Clamp((T.End-T.Age)/.34f,0.f,1.f);const double q=Big?1:.54,X=S.X*.5;const FLinearColor C=PlateGlow(M.Plate);
 if(Big){
  float Dim_;if(Still)Dim_=.6f*FMath::Clamp(T.Age/.5f,0.f,1.f);
  // Blackout: the lights stutter twice and die, and nothing is there until it hits.
  else if(Dark){const float t=T.Age;Dim_=K<0?(t<.07f?t*10:t<.20f?.35f:t<.36f?.86f:t<.48f?.55f:FMath::Min(1.f,.55f+(t-.48f)*4)):FMath::Lerp(1.f,.80f,Ease(K/1.2f));}
  else Dim_=K<0?.62f*FMath::Clamp(T.Age/FMath::Max(.05f,Hit),0.f,1.f):.62f;
  Box(O,L,G0,B.White,FVector2D(-4000,-4000),S+FVector2D(8000,8000),FLinearColor(0,0,0,Dim_*Out*A));
  if(!Dark)Box(O,L,G0,B.Vignette,FVector2D::ZeroVector,S,FLinearColor(0,0,0,.7f*Dim_*Out*A));
 }
 // The whole picture is punched and rings for a moment.
 const float Blow=Still||K<0?0.f:FMath::Exp(-K*7);const FVector2D Shake=FVector2D(FMath::Sin(K*83),FMath::Sin(K*67+1))*(Big?16:6)*Blow;const FGeometry G=G0.MakeChild(FSlateRenderTransform(FScale2f(1+.05f*Blow),FVector2f(Shake)),FVector2f(.5f,.4f));
 const FVector2D Mid(X,S.Y*(Big?.345:.225));const double Size=(Big?430:240);
 if(K<0){
  if(!Still&&T.Age>=T.Start&&Hit>=.3f){const float V=(T.Age-T.Start)/(Hit-T.Start);for(int32 i=0;i<70;i++){FRandomStream R(i*131+7);const float Way=R.FRandRange(0.f,2*PI),Go=float(FMath::Frac(V*R.FRandRange(1.1f,1.9f)+R.FRand()));Shard_(G,O,L+1,Mid+FVector2D(FMath::Cos(Way),FMath::Sin(Way))*(1-Go*Go)*760*q,(12+70*Go)*q,2.4,Way,Fade(Mix(C,FLinearColor::White,.5f),Go*V*.8f*A));}}
  // Only one ember in the dark, and then not even that.
  if(Dark&&!Still&&T.Age<T.Start){const float E=FMath::Clamp((T.Age-.5f)/.12f,0.f,1.f)*FMath::Clamp((.86f-T.Age)/.12f,0.f,1.f);Box(O,L+1,G,B.Round,Mid-FVector2D(9,9),FVector2D(18,18),FLinearColor(1,.25f,.04f,E*A));return;}
  Forged(G,O,L+2,Mid,Size,M,K,T.Hit-T.Start,1,A,T.Seed,true);return;
 }
 if(!Still){
  Beams(G,O,L+1,Mid,Big?22:14,(Big?980:420)*(.45+.55*Ease(K/.25f)),K*.10f,Fade(C,(.13f+.5f*Blow)*(Dark?1.5f*Flicker(4):1.f)*Out*A),T.Seed);
  for(int32 r=0;r<(Big?3:1);r++){const float Q=(K-.08f*r)/(.62f+.12f*r);if(Q>0&&Q<1)Circle(G,O,L+1,Mid,(120+(1250-250*r)*Ease(Q))*q,FMath::Max(1.f,float(20*(1-Q)*q)),Fade(r?C:Mix(C,FLinearColor::White,.7f),FMath::Square(1-Q)*.85f*A));}
  Sparks(G,O,L+2,Mid,K,Big?(Dark?170:110):34,(Big?1900.f:900.f),Size*.3,Dark?FLinearColor(1,.36f,.06f):C,Out*A,T.Seed);
  // Embers keep rising while it stands there.
  if(Big)for(int32 i=0;i<(Dark?46:22);i++){FRandomStream R(i*53+3);const float Life=R.FRandRange(1.2f,2.6f),V=float(FMath::Frac(K/Life+R.FRand()));Box(O,L+2,G,B.Round,FVector2D(X+R.FRandRange(-620.f,620.f)+26*FMath::Sin(K*2+i),S.Y*(.80f-.62f*V)),FVector2D(7,7)*(1.2-V),FLinearColor(1,.38f,.08f,FMath::Sin(V*PI)*FMath::Min(1.f,K*1.5f)*.9f*Out*A));}
 }
 // A dark band for the words, thrown open from the middle.
 const double Y=S.Y*(Big?.655:.405),Tall=(Big?232:216*.62),Half=(Big?860:560)*(Still?1.f:Ease((K-.02f)/.22f));
 for(int32 s=0;s<2;s++){const FVector2D At(s?X:X-Half,Y-Tall*.5);const auto Side=s?B.FadeLeft:B.FadeRight;Box(O,L+3,G,Side,At,FVector2D(Half,Tall),FLinearColor(.004f,.0035f,.003f,.86f*Out*A));Box(O,L+3,G,Side,At,FVector2D(Half,Tall),Fade(C,(.10f+.6f*Blow)*Out*A));for(double E:{0.,Tall-2})Box(O,L+4,G,Side,At+FVector2D(0,E),FVector2D(Half,2),Fade(C,.75f*Out*A));}
 Forged(G,O,L+4,Mid,Size,M,K,T.Hit-T.Start,Out,A,T.Seed,true);
 const float W=Out*A,Late=Still?K:K-.10f;const FString Points=Worth(M);
 Struck(G,O,L+5,M.Over+(Points.IsEmpty()?FString():TEXT("     ")+Points),Font(EFace::Bold,Big?23:16,220),FVector2D(X,Y-(Big?82:49)),S.X*.8,Late,1,C,W);
 Struck(G,O,L+6,M.Name,Font(EFace::Head,Big?116:60,60),FVector2D(X,Y-(Big?8:3)),Big?1560:960,K,1.35f,FLinearColor::White,W);
 Struck(G,O,L+5,M.Line,Font(EFace::Body,Big?27:18),FVector2D(X,Y+(Big?80:46)),Big?1300:900,Late-.12f,1,Cream(),W);
 if(T.Also.Num()){FString More=TEXT("ALSO     ");const int32 Few=FMath::Min(3,T.Also.Num());for(int32 i=0;i<Few;i++)More+=(i?TEXT("   /   "):TEXT(""))+T.Also[i];if(T.Also.Num()>Few)More+=FString::Printf(TEXT("   AND %d MORE"),T.Also.Num()-Few);Struck(G,O,L+5,More,Font(EFace::Bold,Big?21:15,60),FVector2D(X,Y+Tall*.5+(Big?30:18)),S.X*.8,K-.6f,1,Soft(),W);}
 // One flash, and only one.
 if(!Still)Box(O,L+8,G0,B.White,FVector2D(-4000,-4000),S+FVector2D(8000,8000),Fade(Mix(C,FLinearColor::White,.75f),(Big?.85f:.16f)*FMath::Exp(-K*(Dark?16:22))*A));
}
// The side of the screen, for when there is a fight going on: under the objective, clear of the crosshair, the map, the wave calls and the ammo.
static void DrawCard(const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
 const auto U=UI();const auto& T=Podium();const auto& M=T.Now;const auto& B=Brush();const FLinearColor C=PlateGlow(M.Plate),Hot=Mix(C,FLinearColor::White,.65f);const bool Still=Calm();const float Hit=T.Hit,K=T.Age-Hit,Out=FMath::Clamp((T.End-T.Age)/.32f,0.f,1.f);
 const FVector2D At(G.GetLocalSize().X-44-ToastW+(Still?0:(1-Out)*60),U&&U->Screen==ULitUI::Main?150:300),Core=At+FVector2D(58,ToastH*.5);const double Size=M.Plate==3?184:172;
 if(K<0){Forged(G,O,L+3,Core,Size,M,K,T.Hit-T.Start,1,A,T.Seed,true);return;}
 A*=Out*(Still?FMath::Clamp(K/.42f,0.f,1.f):1.f);const float Open=Still?1.f:1-FMath::Pow(1-FMath::Clamp(K/.3f,0.f,1.f),4.f),Blast=Still?0.f:FMath::Exp(-K*7);const FVector2D S(FMath::Lerp(116.,ToastW,double(Open)),ToastH);
 Box(O,L,G,B.Glow,At-FVector2D(46,46)-FVector2D(90,90)*Blast,S+FVector2D(92,92)+FVector2D(180,180)*Blast,Fade(C,FMath::Min(1.f,.14f+1.2f*Blast)*A));
 Box(O,L+1,G,B.FadeLeft,At,S,Fade(FLinearColor(.0055f,.0048f,.0042f),.96f*A));Box(O,L+1,G,B.White,At,S,Fade(FLinearColor(.0055f,.0048f,.0042f),.5f*A));Box(O,L+2,G,B.FadeLeft,At,S,Fade(C,(.13f+.6f*Blast)*A));for(double E:{0.,S.Y-2})Box(O,L+2,G,B.FadeLeft,At+FVector2D(0,E),FVector2D(S.X,2),Fade(Hot,.8f*A));
 if(!Still){if(M.Plate>0&&M.Plate<4)Beams(G,O,L+2,Core,12,150+40*M.Plate,K*.2f,Fade(C,(.12f+.5f*Blast)*A),T.Seed);for(int32 r=0;r<2;r++){const float Q=(K-.08f*r)/.55f;if(Q>0&&Q<1)Circle(G,O,L+3,Core,60+300*Ease(Q),FMath::Max(1.f,9*(1-Q)),Fade(r?C:Hot,FMath::Square(1-Q)*A));}Sparks(G,O,L+3,Core,K,26+12*(M.Plate&3),820,40,C,A,T.Seed);}
 Forged(G,O,L+4,Core,Size,M,K,T.Hit-T.Start,Out,A,T.Seed,true);
 const float In=Still?1.f:FMath::Clamp((K-.10f)/.18f,0.f,1.f);if(In<=0)return;A*=In;const double X=156+(Still?0:26*FMath::Square(1-In));const FString Points=Worth(M);const auto W=Font(EFace::Head,24);
 Write(O,L+4,G,M.Over,Font(EFace::Bold,15,90),At+FVector2D(X,13),Fade(C,A));if(!Points.IsEmpty())Write(O,L+4,G,Points,W,At+FVector2D(ToastW-18-Measure(Points,W).X,8),Fade(C,A));
 Fit(G,O,L+4,M.Name,Font(EFace::Head,35,20),At+FVector2D(X,29),ToastW-X-18,Fade(FLinearColor::White,A));Para(G,O,L+4,M.Line,17,At+FVector2D(X,71),ToastW-X-16,3,Fade(Soft(),A));
 if(Blast>.02f)Box(O,L+8,G,B.FadeLeft,At,S,Fade(FLinearColor::White,.8f*FMath::Exp(-K*14)*A));
}
// A good deed in the middle of a fight: one line under the crosshair and the shouts, gone in two seconds.
static void DrawStrip(const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
 const auto& T=Podium();const auto& M=T.Now;const auto& B=Brush();const FLinearColor C=PlateGlow(M.Plate);const bool Still=Calm();const float K=T.Age-T.Hit,Out=FMath::Clamp((T.End-T.Age)/.22f,0.f,1.f);const FVector2D Page(G.GetLocalSize());
 const auto Big=Font(EFace::Head,38,40),Small=Font(EFace::Bold,14,120),Body=Font(EFace::Body,16);const double Wide=FMath::Max3(Measure(M.Name,Big).X,Measure(M.Over,Small).X,Measure(M.Line,Body).X),Size=92,All=Size+14+Wide,X=Page.X*.5-All*.5,Y=Page.Y*.668;const FVector2D Core(X+Size*.5,Y);
 if(K>=0){const double Half=(All*.5+110)*(Still?1.f:Ease(K/.16f));const float Blast=Still?0.f:FMath::Exp(-K*9);for(int32 s=0;s<2;s++){const FVector2D At(s?Page.X*.5:Page.X*.5-Half,Y-37);Box(O,L,G,s?B.FadeLeft:B.FadeRight,At,FVector2D(Half,74),FLinearColor(.004f,.0035f,.003f,.66f*Out*A));Box(O,L+1,G,s?B.FadeLeft:B.FadeRight,At,FVector2D(Half,74),Fade(C,(.05f+.6f*Blast)*Out*A));}
  if(!Still)Sparks(G,O,L+2,Core,K,14,520,20,C,Out*A,T.Seed);}
 Forged(G,O,L+3,Core,Size,M,K,T.Hit,Out,A,T.Seed,false);if(K<0)return;
 const float In=Still?FMath::Clamp(K/.3f,0.f,1.f):FMath::Clamp((K-.04f)/.10f,0.f,1.f);A*=In*Out;const double W=X+Size+14-(Still?0:22*(1-In));const FLinearColor Shade(0,0,0,.8f*A);
 const auto Put=[&](const FString& S,const FSlateFontInfo& F,double At,FLinearColor Q){Write(O,L+4,G,S,F,FVector2D(W+1,Y+At+2),Shade);Write(O,L+5,G,S,F,FVector2D(W,Y+At),Fade(Q,A));};Put(M.Over,Small,-38,C);Put(M.Name,Big,-25,FLinearColor::White);Put(M.Line,Body,17,Cream());
}
TSharedRef<SWidget> Toast(){
 return SNew(SLitDraw).Size(FVector2D(1920,1080)).Paint([](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){switch(Podium().Form){case EForm::Strip:DrawStrip(G,O,L,A);break;case EForm::Card:DrawCard(G,O,L,A);break;case EForm::Centre:DrawCentre(G,O,L,A,false);break;case EForm::Whole:DrawCentre(G,O,L,A,true);break;default:break;}});
}
// The challenges still open, for the tablet. Broken ones sink to the end.
static void DrawRuns(const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
 auto Runs=FeatRuns(Me());Runs.RemoveAll([](const FFeatRun& R){return !Feats().IsValidIndex(R.Feat);});Runs.StableSort([](const FFeatRun& X,const FFeatRun& Y){return !X.Broken&&Y.Broken;});const double W=G.GetLocalSize().X;const auto F=Font(EFace::Bold,19,10),N=Font(EFace::Body,18);
 Write(O,L,G,TEXT("CHALLENGES THIS MATCH"),Font(EFace::Bold,16,90),FVector2D(0,0),Fade(Dim(),A));
 if(Runs.IsEmpty()){Write(O,L,G,TEXT("None running. New ones start with the first wave."),N,FVector2D(0,29),Fade(Soft(),A));return;}
 const int32 Rows=FMath::Min(5,Runs.Num());
 for(int32 i=0;i<Rows;i++){const auto& R=Runs[i];const auto& X=Feats()[R.Feat];const double Y=27+i*33;const FLinearColor C=R.Broken?Dim():TierColor(X.Tier);Box(O,L,G,Brush().White,FVector2D(0,Y+31),FVector2D(W,1),Fade(Cream(),.09f*A));
  if(auto B=RewardArt(FString::Printf(TEXT("mask%d"),int32(X.Tier)),false))Box(O,L,G,B,FVector2D(-2,Y+5),FVector2D(22,22),Fade(C,(R.Broken?.4f:1.f)*A));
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
  // a long line shrinks a little to stay on one row; when that is not enough the name makes room for two
  const double Wide=W-72-14,Long_=Measure(F.Line,Font(EFace::Body,16)).X;const bool Two=Long_>Wide*1.18;const float Size=Two?13.f:float(FMath::Min(16.,16*Wide/FMath::Max(1.,Long_)));
  Fit(G,O,L+3,F.Name,Font(EFace::Head,Two?21:26,20),At+FVector2D(72,Two?0:3),W-72-20,Fade(Cream(),B));Para(G,O,L+3,F.Line,Size,At+FVector2D(72,Two?25:34),Wide+2,Two?2:1,Fade(Soft(),B));}
 if(E.Num()>Rows)Write(O,L,G,FString::Printf(TEXT("and %d more"),E.Num()-Rows),Font(EFace::Bold,17),FVector2D(0,32+Rows*64+4),Fade(Soft(),A));
}
// ---- what is shown when, and what is heard
// The other sounds step back for a big moment by turning down the class they all belong to. It runs on its own clock, so the sound
// always comes back, also when the match ends or a menu opens in the middle.
static USoundClass* Others(){
 if(auto All=GetDefault<UAudioSettings>()->GetDefaultSoundClass())return All;
 // A test run without sound has no such class. A stand-in lets it check that the volume comes back.
 static TStrongObjectPtr<USoundClass> Mock;if(!Mock.IsValid())Mock.Reset(NewObject<USoundClass>(GetTransientPackage(),TEXT("LitOthers")));return Mock.Get();
}
static void Duck(float Seconds,float Deep){
 static double From=0,Until=0;static float Low=1;static FTSTicker::FDelegateHandle Runs;const double Clock=FPlatformTime::Seconds();
 // Nothing ticks while a map loads, so the volume goes back before it starts.
 static bool Bound=false;if(!Bound){Bound=true;FCoreUObjectDelegates::PreLoadMap.AddLambda([](const FString&){if(!Runs.IsValid())return;FTSTicker::RemoveTicker(Runs);Runs.Reset();Others()->Properties.Volume=Prefs().Effects*.01f;UE_LOG(LogTemp,Display,TEXT("DUCK over for a new map, the others are at %.2f of %.2f"),Others()->Properties.Volume,Prefs().Effects*.01f);});}
 if(Seconds<=0){Until=FMath::Min(Until,Clock);return;}From=Clock;Until=Clock+Seconds;Low=Deep;UE_LOG(LogTemp,Display,TEXT("DUCK to %.2f for %.2f s"),Deep,Seconds);if(Runs.IsValid())return;
 Runs=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float){const double At=FPlatformTime::Seconds();const float In=FMath::Clamp(float(At-From)/.04f,0.f,1.f),Back=FMath::Clamp(float(At-Until)/.4f,0.f,1.f);
  Others()->Properties.Volume=Prefs().Effects*.01f*FMath::Lerp(1.f,Low,In*(1-Back));if(Back<1)return true;Runs.Reset();UE_LOG(LogTemp,Display,TEXT("DUCK over, the others are at %.2f of %.2f, %.2f s after its end"),Others()->Properties.Volume,Prefs().Effects*.01f,At-Until);return false;}));
}
// The stings have a class of their own, so they are as loud as the effects setting says and never turned down with the rest.
static USoundClass* StingClass(){
 static TStrongObjectPtr<USoundClass> One;if(!One.IsValid()){One.Reset(NewObject<USoundClass>(GetTransientPackage(),TEXT("LitSting")));if(GEngine)if(auto Device=GEngine->GetMainAudioDevice())Device->RegisterSoundClass(One.Get());}
 One->Properties.Volume=Prefs().Effects*.01f;return One.Get();
}
static USoundBase* StingFile(const FString& Name){
 static TMap<FString,TStrongObjectPtr<USoundBase>> Known;if(auto Found=Known.Find(Name))return Found->Get();const FString Path=FString::Printf(TEXT("/Game/Night/Guns/Audio/%s.%s"),*Name,*Name);
 auto S=FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path))?LoadObject<USoundBase>(nullptr,*Path,nullptr,LOAD_NoWarn|LOAD_Quiet):nullptr;Known.Add(Name,TStrongObjectPtr<USoundBase>(S));return S;
}
// The riff takes over from the cut with a short fade. A sound that is not there is left out.
static bool PlaySting(ARunner* P,const FString& Name,float Volume=1){
 auto& T=Podium();if(!P||Name.IsEmpty())return false;const auto S=StingFile(Name);if(!T.Rule.Ask(Name==TEXT("RewardRiff"),T.Time,S?S->GetDuration():4)||!S)return false;
 if(auto Old=T.Voice.Get())Old->FadeOut(.08f,0);auto C=UGameplayStatics::CreateSound2D(P,S,Volume);if(!C)return false;C->SoundClassOverride=StingClass();C->bAutoDestroy=true;C->Play();T.Voice=C;UE_LOG(LogTemp,Display,TEXT("STING %s"),*Name);return true;
}
// Over sooner than planned. Hush: the sound stops as well; otherwise it rings on by itself.
static void Finish(float Fade_,bool Hush){auto& T=Podium();T.End=FMath::Min(T.End,T.Age+Fade_);Duck(0,1);if(Hush){if(auto V=T.Voice.Get())V->FadeOut(.25f,0);T.Rule.RiffEnds=-1e9;}}
static void Begin(ARunner* P,FMoment M,EForm Form){
 auto& T=Podium();T.Now=MoveTemp(M);T.Form=Form;T.Age=0;T.Struck=false;T.Seed=FMath::RandRange(1,9999);T.Sting=T.Now.Sting;if(Form!=EForm::Whole){T.Also.Reset();T.Given.Reset();}
 // Earned while the riff was playing for something else, or too soon after the last cut: the picture only.
 const double Clock=T.Time;const bool Riff=T.Sting==TEXT("RewardRiff"),Black=Form==EForm::Whole&&T.Now.Plate==3;T.Mute=T.Sting.IsEmpty()||(Form!=EForm::Whole&&(!T.Rule.May(Riff,Clock)||(Riff&&T.Now.At<T.Rule.RiffEnds)));T.Cued=T.Mute;
 T.Start=Black?1.05f:0;const float Hit=T.Hit=T.Start+(T.Mute?.16f:HitTime(T.Sting));T.End=Hit+(Form==EForm::Strip?1.8f:Form==EForm::Card?3.7f:Form==EForm::Centre?2.9f:Black||T.Now.Kind==Night::MedalFinale?3.9f:3.2f);
 if(Form==EForm::Whole)Duck(Hit+1.5f,T.Now.Plate==3?.03f:.3f);UE_LOG(LogTemp,Display,TEXT("MOMENT %s as %d, lands at %.2f%s"),*T.Now.Name,int32(Form),Hit,T.Mute?TEXT(", without the riff"):TEXT(""));
}
static FMoment FeatMoment(int32 i){const auto& F=Feats()[i];const int32 Tier=FMath::Clamp(int32(F.Tier),0,3);FMoment M;M.Size=Tier>1?3:2;M.Over=FString(TEXT("ACHIEVEMENT   /   "))+TierName(F.Tier);M.Name=F.Name;M.Line=F.Line;M.Icon=F.Icon;M.Plate=Tier;M.Sting=TEXT("RewardRiff");M.Feat=i;M.At=Podium().Time;return M;}
// One picture or sound a frame, so nothing stalls when the first moment comes.
static void WarmStage(){
 static TArray<FString> Art,Snd;auto& T=Podium();if(!T.Warm){for(int32 i=0;i<5;i++){Art.Add(FString::Printf(TEXT("plate%d"),i));Art.Add(FString::Printf(TEXT("mask%d"),i));}Art.Add(TEXT("fire3"));for(const TCHAR* N:{TEXT("elite"),TEXT("boss"),TEXT("job"),TEXT("boon"),TEXT("lap"),TEXT("dawn"),TEXT("forge")})Art.Add(N);for(const auto& F:Feats())Art.AddUnique(F.Icon.ToString());
  Snd={TEXT("RewardRiff"),TEXT("RewardLong")};}
 const int32 i=T.Warm++;if(i<Art.Num()*2)RewardArt(Art[i/2],i%2>0);else if(i<Art.Num()*2+Snd.Num())StingFile(Snd[i-Art.Num()*2]);else T.Warm--;
}
void StageStep(ULitUI* U,ARunner* P,AField* S,float D,TArray<int32>& Waiting){
 auto& T=Podium();const double Clock=T.Time+=FMath::Min(D,.06f);WarmStage();const bool Field_=U->Screen==ULitUI::None,Menu=U->Screen==ULitUI::CrateShop||U->Screen==ULitUI::Main;U->Toast=-1;
 int32 Best=-1;for(int32 i:Waiting)if(Feats().IsValidIndex(i)){T.Queue.Add(FeatMoment(i));Best=FMath::Max(Best,int32(Feats()[i].Tier));}Waiting.Reset();
 {FMoment M;while(TakeMoment(M)){M.At=Clock;T.Queue.Add(M);}T.Queue.RemoveAll([&](const FMoment& M_){return M_.Size==1&&!M_.Late&&Clock-M_.At>4;});}
 // Another match: what was done in the last one is over. Achievements are still shown, and on the train it is all one night.
 if(T.World.Get()!=S->GetWorld()){T.World=S->GetWorld();if(!LineOf(P).On){if(T.Form!=EForm::None&&T.Now.Feat<0){Finish(0,true);T.Form=EForm::None;}for(auto* In:{&T.Queue,&T.Owed})In->RemoveAll([](const FMoment& M){return M.Feat<0&&!M.Late;});}}
 // A scene, the black before and after it, and the credits are left alone: everything waits, in order, and comes 1.5 s after play goes on.
 if(SceneHold(P,S)||U->Screen==ULitUI::Credit){
  if(!T.Held)UE_LOG(LogTemp,Display,TEXT("NOTICES wait, %d so far"),T.Queue.Num()+(T.Form!=EForm::None));T.Held=true;T.Let=false;T.Left=1.5f;
  if(T.Form!=EForm::None){if(T.Age<T.Hit+1.5f){T.Given.Insert(T.Now,0);T.Queue.Insert(T.Given,0);}T.Given.Reset();Finish(0,true);T.Form=EForm::None;}
  for(auto& M:T.Queue){M.Late=true;M.At=Clock;}for(auto& M:T.Owed)M.At+=FMath::Min(D,.06f);HudHold(P);return;}
 if(T.Held&&(Field_||Menu)){
  T.Left-=FMath::Min(D,.06f);T.Rest=FMath::Max(T.Rest,T.Left);
  if(T.Left<=0){
   if(!T.Let){T.Let=true;UE_LOG(LogTemp,Display,TEXT("NOTICES go on, %d waited"),T.Queue.Num());if(T.Bell)PlaySting(P,T.Bell>2?TEXT("RewardRiff"):TEXT("RewardLong"),.95f);T.Bell=0;}
   TArray<FString> Levels;T.Held=!HudRelease(P,S->District<0,Levels);
   for(const auto& L:Levels){FMoment M;M.Size=2;M.Over=TEXT("CAREER");M.Name=L;M.Line=TEXT("A new career level. CAREER shows what it opens.");M.Icon=TEXT("job");M.Plate=1;M.At=Clock;M.Late=true;T.Queue.Add(M);}}}
 // The results list what was earned, so nothing is left to show.
 if(U->Screen==ULitUI::Results){if(T.Form!=EForm::None){Finish(0,true);T.Form=EForm::None;}if(Best>=0)PlaySting(P,TEXT("RewardRiff"),.95f);T.Queue.Reset();T.Owed.Reset();return;}
 if(!Field_&&!Menu){if(T.Form!=EForm::None){if(T.Age<T.Hit+.6f&&T.Now.Size>1)T.Queue.Insert(T.Now,0);Finish(0,true);T.Form=EForm::None;}return;}
 // How the fight is going.
 T.Unhurt=P->Life<T.Life?0:T.Unhurt+D;T.Life=P->Life;T.PhaseFor=S->Phase!=T.Phase?0:T.PhaseFor+D;T.Phase=S->Phase;
 if((T.Poll-=D)<=0){T.Poll=.1f;float N=1e9f;T.Down=false;for(TActorIterator<AHollow> Z(S->GetWorld());Z;++Z)if(Z->Health>0)N=FMath::Min(N,float(FVector::Dist(Z->GetActorLocation(),P->GetActorLocation())));T.Near=N;for(TActorIterator<ARunner> R(S->GetWorld());R;++R)T.Down|=*R!=P&&R->Life<=0&&R->Bleed>0;}
 const auto Line=LineOf(P);const bool Rush=Line.On&&Line.Cleared&&!Line.Riding&&!Line.Aboard&&Line.Left<20,Safe=Field_&&S->District>=0&&P->Life>0&&!S->Chief&&!Rush&&T.Unhurt>3&&T.PhaseFor>2.8f&&T.Near>900;T.Quiet=Safe?T.Quiet+D:0;
 const bool Middle=T.Quiet>.5f,Room=Middle&&(S->Phase!=1||T.Near>1600),Night_=Room&&(S->Phase!=1||T.Near>3000);
 // The shouts under the crosshair are silent, except eight kills and more.
 if(const auto Said=NowCallout();Said.At!=T.Said){T.Said=Said.At;T.Shout=Clock;if(Field_&&FPlatformTime::Seconds()-Said.At<.3&&!Said.Text.IsEmpty()&&Said.Step&&Said.Level>3)PlaySting(P,TEXT("RewardLong"),.8f);}
 if(T.Form!=EForm::None){
  T.Age+=FMath::Min(D,.06f);if(!T.Cued&&T.Age>=T.Start){T.Cued=true;PlaySting(P,T.Sting,T.Form==EForm::Strip?.8f:.95f);}const bool Mid=T.Form==EForm::Centre||T.Form==EForm::Whole;const float Hit=T.Hit;
  // Somebody has come close: get out of the way at once. What was not seen yet is told at the side, and again later.
  if(Mid&&(T.Near<900||T.Unhurt<.2f||P->Life<=0)&&T.End-T.Age>.2f){if(T.Age<Hit+.6f){FMoment M=T.Now;M.At=Clock-3;T.Queue.Insert(M,0);}Finish(.16f,P->Life<=0);}
  const float K=T.Age-Hit;if(K>=0&&!T.Struck){T.Struck=true;if(!Calm()&&Field_)P->Trauma=FMath::Min(1.f,P->Trauma+(T.Form==EForm::Whole?.55f:T.Form==EForm::Centre?.2f:T.Form==EForm::Card?.12f:.05f));}
  // It lights up the world as well.
  if(K>=0&&K<1.2f&&Field_&&!Calm()&&T.Form!=EForm::Strip)if(auto F=AGunFX::Get(P)){const FVector At=P->GetActorLocation()+P->GetActorForwardVector()*130+FVector(0,0,90);const bool Big=T.Form==EForm::Whole;F->Glimmer(At,PlateGlow(T.Now.Plate),(Big?2600:500)*FMath::Exp(-K*4),Big?1800:700);}
  if(T.Age<T.End)return;T.Rest=T.Form==EForm::Strip?.25f:T.Form==EForm::Card?.4f:.9f;T.Form=EForm::None;return;
 }
 if((T.Rest-=D)>0)return;T.Rest=0;T.Owed.RemoveAll([&](const FMoment& M){return Clock-M.At>240;});
 // The greatest first; what is owed from the fight counts as soon as there is room.
 const auto Rank=[](const FMoment& M){return M.Size*10+(M.Plate==4?-1:M.Plate)+(M.Kind==Night::MedalFinale?5:0);};
 const int32 First=T.Queue.IndexOfByPredicate([](const FMoment& M){return M.Late;}); // what waited behind a scene comes first, one after the other
 if(First<0&&Room&&T.Rule.May(true,Clock)){auto& Q=T.Queue;int32 At=-1;bool Old=false;const auto Look=[&](TArray<FMoment>& In,bool Owed){for(int32 i=0;i<In.Num();i++)if(In[i].Size==3&&(In[i].Plate!=3||Night_)){const auto& Had=Old?T.Owed:Q;if(At<0||Rank(In[i])>Rank(Had[At])){At=i;Old=Owed;}}};Look(Q,false);Look(T.Owed,true);
  if(At>=0){auto& From=Old?T.Owed:Q;FMoment M=From[At];From.RemoveAt(At);TArray<FString> Also;T.Given.Reset();for(auto* In:{&Q,&T.Owed})for(int32 i=In->Num()-1;i>=0;i--)if((*In)[i].Size>1&&(*In)[i].Plate!=3&&(*In)[i].Kind!=Night::MedalFinale){Also.Add((*In)[i].Name);T.Given.Insert((*In)[i],0);In->RemoveAt(i);}T.Also=Also;Begin(P,M,EForm::Whole);return;}}
 int32 At=First;if(At<0)for(int32 i=0;i<T.Queue.Num();i++){const auto& M=T.Queue[i];const double Waited=Clock-M.At;const bool Ready=Menu?M.Size>1:M.Size==3?Waited>2.5&&(!Room||Waited>7):M.Size==2?Middle||Waited>1:Clock-T.Shout>.9||Waited>1.5;if(Ready&&(At<0||Rank(M)>Rank(T.Queue[At])))At=i;}
 if(At<0)return;FMoment M=T.Queue[At];T.Queue.RemoveAt(At);
 if(!Menu&&M.Size==3&&T.Owed.Num()<8){FMoment O=M;O.At=Clock;O.Late=false;if(!T.Owed.ContainsByPredicate([&](const FMoment& Q){return Q.Name==O.Name;}))T.Owed.Add(O);}
 // Between waves the countdown and the open shops are written in the middle, so it goes to the side.
 Begin(P,M,Menu||M.Size==3||(M.Size==2&&(!Middle||S->Phase!=1))||(M.Size==1&&T.Down)?EForm::Card:M.Size==2?EForm::Centre:EForm::Strip);
}
bool StageUp(){const auto U=ULitUI::Get();return U&&Podium().Form!=EForm::None&&(U->Screen==ULitUI::None||U->Screen==ULitUI::CrateShop||U->Screen==ULitUI::Main);}
// Something was earned that has a page of its own, such as a career level.
void Chime(AActor* Near,int32 Tier){if(auto& T=Podium();T.Held){T.Bell=FMath::Max(T.Bell,Tier);return;}PlaySting(Cast<ARunner>(Near),Tier>2?TEXT("RewardRiff"):TEXT("RewardLong"),.95f);}
