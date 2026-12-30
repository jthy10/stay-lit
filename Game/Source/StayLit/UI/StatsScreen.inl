// Lifetime numbers on one page. Part of LitScreens.cpp, after CareerScreens.inl.
static FString Count_(int64 N){return N>=10000000?FString::Printf(TEXT("%.1fM"),N/1e6):FText::AsNumber(N).ToString();}
static FString Hours(int64 S){return S>=3600?FString::Printf(TEXT("%lld h %02lld min"),S/3600,S/60%60):FString::Printf(TEXT("%lld min"),S/60);}
static FString Share(const TCHAR* Top,const TCHAR* Under){return Stat(Under)?FString::Printf(TEXT("%.1f%%"),100*StatRatio(Top,Under)):FString(TEXT("-"));}
static void DrawTile(const FGeometry& G,FSlateWindowElementList& O,int32 L,float A,const TCHAR* Name,const FString& Value,const FString& Note,FLinearColor C){
 const FVector2D S(G.GetLocalSize());Box(O,L,G,Brush().Plate,FVector2D::ZeroVector,S,Fade(Ink(),.80f*A));Box(O,L+1,G,Brush().Frame,FVector2D::ZeroVector,S,Fade(Cream(),.12f*A));Box(O,L+1,G,Brush().White,FVector2D(2,16),FVector2D(3,S.Y-32),Fade(C,.8f*A));
 Write(O,L+2,G,Name,Font(EFace::Bold,17,60),FVector2D(22,14),Fade(Soft(),A));Fit(G,O,L+2,Value,Font(EFace::Head,62),FVector2D(20,30),S.X-36,Fade(C,A));Fit(G,O,L+2,Note,Font(EFace::Body,17),FVector2D(22,S.Y-33),S.X-36,Fade(Dim(),A));
}
struct FStatLine {FString Name,Value;float Part=-1;}; // Part: a bar under the line, 0 to 1
static TSharedRef<SWidget> StatList(const TCHAR* Name,TFunction<TArray<FStatLine>()> Lines,float Wide,float High,float Row){
 return SNew(SBox).WidthOverride(Wide)[VB+VS.Padding(2,0,0,8)[Head(Name,34)]+VS[SNew(SBox).HeightOverride(High)[SNew(SLitDraw).Paint([Lines,Row](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){
  const double W=G.GetLocalSize().X;double Y=0;const auto N=Font(EFace::Bold,20,10),V=Font(EFace::Head,29,10);
  for(const auto& Q:Lines()){const double Tall=Row+(Q.Part>=0?7:0);Box(O,L,G,Brush().White,FVector2D(0,Y),FVector2D(W,Tall-4),Fade(Ink(),.62f*A));
   const FVector2D M=Measure(Q.Value,V),K=Measure(Q.Name,N);Write(O,L+1,G,Q.Name,N,FVector2D(16,Y+(Row-4-K.Y)*.5),Fade(Soft(),A));Write(O,L+1,G,Q.Value,V,FVector2D(W-16-M.X,Y+(Row-4-M.Y)*.5),Fade(Cream(),A));
   if(Q.Part>=0)Meter(G,O,L+1,FVector2D(16,Y+Row-3),FVector2D(W-32,4),Q.Part,Teal(),A);Y+=Tall;}})]]];
}
static TSharedRef<SWidget> StatsPage(){
 const auto Tile=[](const TCHAR* Name,TFunction<FString()> V,TFunction<FString()> Note,FLinearColor C){return SNew(SBox).WidthOverride(287).HeightOverride(142)[SNew(SLitDraw).Paint([=](const FGeometry& G,FSlateWindowElementList& O,int32 L,float A){DrawTile(G,O,L,A,Name,V(),Note(),C);})];};
 const auto Per=[](const TCHAR* Top){return Stat(TEXT("matches"))?FText::AsNumber(FMath::RoundToInt64(StatRatio(Top,TEXT("matches")))).ToString():FString(TEXT("-"));};
 auto Tiles=HB
  +HS[Tile(TEXT("TOTAL KILLS"),[]{return Count_(StatKills());},[]{return Count_(Stat(TEXT("heads")))+TEXT(" with a head shot");},Cream())]
  +HS.Padding(10,0,0,0)[Tile(TEXT("KILLS PER DEATH"),[]{return FString::Printf(TEXT("%.1f"),StatRatio(TEXT("kills"),TEXT("deaths")));},[]{return FString::Printf(TEXT("KDR, over %s"),*(Stat(TEXT("deaths"))==1?FString(TEXT("1 death")):Count_(Stat(TEXT("deaths")))+TEXT(" deaths")));},Ember())]
  +HS.Padding(10,0,0,0)[Tile(TEXT("KILLS PER MATCH"),[]{return Stat(TEXT("matches"))?FString::Printf(TEXT("%.1f"),StatRatio(TEXT("kills"),TEXT("matches"))):FString(TEXT("-"));},[]{return TEXT("Most in one match: ")+Count_(Stat(TEXT("best.kills")));},Cream())]
  +HS.Padding(10,0,0,0)[Tile(TEXT("TOP SCORE, ONE MATCH"),[]{return Count_(Stat(TEXT("best.score")));},[Per]{return TEXT("Average: ")+Per(TEXT("score"));},Teal())]
  +HS.Padding(10,0,0,0)[Tile(TEXT("TOP SCORE, ONE WAVE"),[]{return Count_(Stat(TEXT("best.wavescore")));},[]{return TEXT("Most kills in a wave: ")+Count_(Stat(TEXT("best.wavekills")));},Teal())]
  +HS.Padding(10,0,0,0)[Tile(TEXT("HIGHEST WAVE"),[]{return Count_(Stat(TEXT("best.wave")));},[]{return Count_(StatWaves())+TEXT(" waves cleared");},Cream())];
 const auto Play=[]{return TArray<FStatLine>{{TEXT("Time played"),Hours(Stat(TEXT("seconds")))},{TEXT("Matches"),Count_(Stat(TEXT("matches")))},{TEXT("Escapes"),Count_(Stat(TEXT("escapes")))},{TEXT("Times down"),Count_(Stat(TEXT("deaths")))},{TEXT("Total score"),Count_(Stat(TEXT("score")))},{TEXT("Teammates revived"),Count_(Stat(TEXT("revives")))},{TEXT("Stashes found"),Count_(Stat(TEXT("stashes")))},{TEXT("Bosses brought down"),Count_(Stat(TEXT("bosses")))},{TEXT("Heavies killed"),Count_(Stat(TEXT("brutes")))},{TEXT("Special infected killed"),Count_(Stat(TEXT("specials")))}};};
 const auto Shoot=[]{return TArray<FStatLine>{{TEXT("Accuracy"),Share(TEXT("hits"),TEXT("shots")),float(FMath::Min(1.,StatRatio(TEXT("hits"),TEXT("shots"))))},{TEXT("Kills by head shot"),Share(TEXT("heads"),TEXT("kills")),float(FMath::Min(1.,StatRatio(TEXT("heads"),TEXT("kills"))))},{TEXT("Shots fired"),Count_(Stat(TEXT("shots")))},{TEXT("Longest kill chain"),Count_(Stat(TEXT("best.chain")))}};};
 const auto Guns=[]{TArray<FStatLine> A;static const TCHAR* N[]={TEXT("Pistol"),TEXT("Shotgun"),TEXT("Rifle"),TEXT("Ray gun"),TEXT("Pickaxe"),TEXT("Blasts")};static const int32 T[]={2,3,5,4,0,1};int64 Most=1;for(int32 t:T)Most=FMath::Max(Most,StatGun(t));for(int32 i=0;i<6;i++)A.Add({N[i],Count_(StatGun(T[i])),float(double(StatGun(T[i]))/Most)});return A;};
 const auto Places_=[]{TArray<FStatLine> A;for(int32 m:{6,5,3,4}){const auto K=[m](const TCHAR* What){return Stat(*FString::Printf(TEXT("map%d.%s"),m,What));};A.Add({MapName(m),K(TEXT("matches"))?FString::Printf(TEXT("WAVE %lld"),K(TEXT("wave"))):FString(TEXT("-"))});A.Add({TEXT("    Matches  /  kills"),Count_(K(TEXT("matches")))+TEXT("  /  ")+Count_(K(TEXT("kills")))});}return A;};
 auto O=SNew(SOverlay)+OS.Padding(72,Playing()?62:142,60,36)[VB
  +VS[HB+HS[Head(TEXT("STATS"),66)]+HS.VAlign(VAlign_Bottom).Padding(26,0,0,14)[Text(Live([]{const int64 S=Stat(TEXT("since"));return FString::Printf(TEXT("Averages, scores and accuracy count from %s."),*ShortDate(FDateTime::FromUnixTimestamp(S)));}),EFace::Body,19,FSlateColor(Dim()))]]
  +VS.Padding(0,10,0,0)[Reveal(Tiles,0)]
  +SVerticalBox::Slot().FillHeight(1).Padding(0,24,0,0)[Reveal(HB
   +HS[StatList(TEXT("OVERALL"),Play,560,460,43)]
   +HS.Padding(48,0)[VB+VS[StatList(TEXT("SHOOTING"),Shoot,560,184,42)]+VS.Padding(0,14,0,0)[StatList(TEXT("KILLS BY WEAPON"),Guns,560,246,38)]]
   +HS[StatList(TEXT("BEST WAVE BY DISTRICT"),Places_,560,460,43)],.06f,FVector2D(0,18))]
  +VS.Padding(0,12,0,0)[HB+HS[Button(9,T(TEXT("DONE")),ELook::Primary,36,FMargin(48,11))]+HS.VAlign(VAlign_Center).Padding(24,0,0,0)[SNew(SBox).Visibility(Seen([]{return Playing();}))[Text(Live([]{return FString(Solo(Me())?TEXT("The game is paused."):TEXT("The match keeps running."));}),EFace::Bold,20,FSlateColor(Ember()))]]]];
 if(!Playing())O->AddSlot()[TopBar()];return O;
}
