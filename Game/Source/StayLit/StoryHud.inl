// The campaign on the screen: the task and where it is, the title of a chapter, countdowns, what is said, and black pictures.
// Included by Campaign.inl; DrawHUD in Ward.cpp calls it. Same fonts and colours as the rest of the screen.
static UFont* StoryFont(){static TStrongObjectPtr<UFont> F;if(!F.IsValid()){F.Reset(NewObject<UFont>(GetTransientPackage()));F->FontCacheType=EFontCacheType::Runtime;}return F.Get();} // the canvas wants one, and never looks at it
static void StoryText(UCanvas* C,const FString& A,float X,float Y,const FSlateFontInfo& Type,FLinearColor Tone){
 if(A.IsEmpty()||Tone.A<=.004f)return;FCanvasTextItem I(FVector2D(X,Y),FText::FromString(A),Type,Tone);I.Font=StoryFont();I.BlendMode=SE_BLEND_Translucent;I.EnableShadow(FLinearColor(0,0,0,.85f*Tone.A),FVector2D(1,2)*FMath::Max(1.f,C->SizeY/900.f));C->DrawItem(I);
}
static void StoryRect(UCanvas* C,float X,float Y,float W,float H,FLinearColor Tone){FCanvasTileItem I(FVector2D(X,Y),FVector2D(W,H),Tone);I.BlendMode=SE_BLEND_Translucent;C->DrawItem(I);}
// Words that do not fit on one line go on to the next, evenly filled.
static TArray<FString> StoryWrap(const FString& Text,const FSlateFontInfo& Type,float Wide){
 TArray<FString> Words,Out;Text.ParseIntoArrayWS(Words);const float All=float(Lit::Measure(Text,Type).X);if(All<=Wide){Out.Add(Text);return Out;}const float Goal=FMath::Max(Wide*.55f,All/FMath::CeilToInt(All/Wide)*1.06f);FString Row;
 for(const auto& Word:Words){const FString Try=Row.IsEmpty()?Word:Row+TEXT(" ")+Word;if(!Row.IsEmpty()&&float(Lit::Measure(Try,Type).X)>FMath::Min(Wide,Goal)){Out.Add(Row);Row=Word;}else Row=Try;}
 if(!Row.IsEmpty())Out.Add(Row);return Out;
}
void StoryHud::Subtitle(UCanvas* C,uint8 Who,const FString& Text,float Alpha,float BottomY){
 if(!C||Text.IsEmpty()||Alpha<=0||!Lit::Prefs().Subtitles)return;const float W=C->SizeX,H=C->SizeY,K=H/1080.f; // Lit::Font follows the text size of the settings by itself
 const auto Type=Lit::Font(Lit::EFace::Bold,34*K),Small=Lit::Font(Lit::EFace::Bold,22*K,60);const auto Rows=StoryWrap(Text,Type,W*.62f);const FString Name=Story::Speaker(Who);
 const float Row=float(Lit::Measure(TEXT("Hg"),Type).Y),Head=Name.IsEmpty()?0:float(Lit::Measure(Name,Small).Y)+2*K,Pad=10*K;float Wide=0;for(const auto& R:Rows)Wide=FMath::Max(Wide,float(Lit::Measure(R,Type).X));
 float Y=H*BottomY-Rows.Num()*Row-Head-Pad;StoryRect(C,W*.5f-Wide*.5f-22*K,Y-Pad,Wide+44*K,Rows.Num()*Row+Head+Pad*2,FLinearColor(.004f,.006f,.008f,.58f*Alpha));
 if(Head>0){const FLinearColor Tone=Who==Story::Fields?Lit::Ember():Who==Story::Tompkins?Lit::Teal():Lit::Dim()*1.9f;StoryText(C,Name,W*.5f-float(Lit::Measure(Name,Small).X)*.5f,Y,Small,Tone.CopyWithNewOpacity(Alpha));Y+=Head;}
 for(const auto& R:Rows){StoryText(C,R,W*.5f-float(Lit::Measure(R,Type).X)*.5f,Y,Type,Lit::Cream().CopyWithNewOpacity(Alpha));Y+=Row;}
}
// ---- the task, for the panel on the right and the marker in the world ----------------------------------
static FString StoryPlace(const FString& Mark){
 static const TPair<const TCHAR*,const TCHAR*> N[]={{TEXT("stairs"),TEXT("SUBWAY STAIRS")},{TEXT("power"),TEXT("POWER SWITCH")},{TEXT("booth_door"),TEXT("DISPATCH BOOTH")},{TEXT("phone"),TEXT("PHONE")},{TEXT("board"),TEXT("TRAIN")},{TEXT("camp_1"),TEXT("CAMP YARD")},{TEXT("camp_2"),TEXT("UPPER CAMP")},{TEXT("key"),TEXT("KEY")},{TEXT("arsenal_door"),TEXT("ARSENAL")},{TEXT("hut_yard"),TEXT("RELAY HUT")},{TEXT("hut_door"),TEXT("RELAY HUT")},{TEXT("street"),TEXT("STREET")},{TEXT("lobby"),TEXT("HOTEL LOBBY")},{TEXT("room_1204"),TEXT("ROOM 1204")},{TEXT("roof"),TEXT("ROOF")}};
 for(auto& Q:N)if(Mark==Q.Key)return Q.Value;if(Mark.StartsWith(TEXT("floor_")))return TEXT("FLOOR ")+Mark.RightChop(6);return TEXT("GO HERE");
}
// Where the families are while something is at them, for the line, the task and the mark. Every machine sees it from the falling meter.
static bool StoryAlarm(const AField* S,FVector& Where){
 static TWeakObjectPtr<ACampaign> Of;static float Was=1;static double Hit=-9;const auto T=S->Tale.Get();const double Now=FPlatformTime::Seconds();if(Of!=T){Of=T;Was=1;Hit=-9;}if(!T||!T->Families)return false;
 if(T->Kin<Was-.0005f)Hit=Now;Was=T->Kin;if(Now-Hit>1.6||T->Paused())return false;
#ifdef FOLK_READY
 FVector Sum=FVector::ZeroVector;int32 N=0;for(TActorIterator<AFolk> F(S->GetWorld());F;++F)if(F->Kin()){Sum+=F->GetActorLocation();N++;}if(!N)return false;Where=Sum/N;return true;
#else
 return false;
#endif
}
static bool StoryTask(const ARunner* P,const AField* S,FVector& Goal,FString& Name,FString& Task,FString& How,bool& Urgent){
 const auto T=S->Tale.Get();if(!S->InStory()||!T)return false;using namespace Story;const auto& B=T->Now();Task=FString(B.Task).ToUpper();How=B.Note;Goal=Bench;Name=TEXT("SUPPLY CRATE");
 const FVector Eyes=P->GetActorLocation();const auto Last=[&]{double Near=1e9;for(TActorIterator<AHollow> Z(S->GetWorld());Z;++Z)if(Z->Health>0){const double Gap=FVector::Dist(Z->GetActorLocation(),Eyes);if(Gap<Near){Near=Gap;Goal=Z->GetActorLocation();Name=TEXT("INFECTED");How=TEXT("Hunt down the last ones.");}}};
 switch(B.Kind){
 case KBoss:if(const AHollow* Big=S->Chief.Get();IsValid(Big)&&Big->Health>0){Goal=Big->GetActorLocation();Name=ChiefOf(Big).Name;Urgent=true;break;}[[fallthrough]];
 case KWave:case KEscort:Task+=FString::Printf(TEXT(": %d LEFT"),S->HordeRemaining);if(S->HordeRemaining<=5)Last();break;
 case KRide:if(T->Beat==ACampaign::Aboard||(IsValid(S->Train)&&S->Train->Inside(Eyes))){Task=TEXT("RIDE THE NIGHT LINE");How=TEXT("Reload and catch your breath.");Name=TEXT("TRAIN");Goal=IsValid(S->Train)?S->Train->GetActorLocation():Eyes;break;}{bool Down=false;Goal=Lit::LineDoor(P,S,Down);Name=Down?TEXT("TRAIN DOOR"):TEXT("STATION STAIRS");Urgent=true;break;}
 case KStand:Urgent=true;if(T->Halted){Task=TEXT("GET BACK TO THE ROOF");How=TEXT("The clock only runs while you hold it.");Goal=FVector(T->Spot)+FVector(0,0,90);Name=TEXT("ROOF");}break;
 default:if(!FVector(T->Spot).IsZero()){Goal=FVector(T->Spot)+FVector(0,0,90);Name=StoryPlace(B.Mark);Urgent=true;}break;}
 if(FVector Where;StoryAlarm(S,Where)){if(S->HordeRemaining>2||S->Phase!=1||B.Kind==KStand){Goal=Where;Name=TEXT("YOUR FAMILIES");} /* of the last one or two the mark shows where they are */How=TEXT("They are at your families. Get them off.");Urgent=true;}
 return true;
}
// What the Use key would do here, for the box at the bottom.
static bool StoryPrompt(const ARunner* P,const AField* S,FString& Top,FString& Below){
 const auto T=S->Tale.Get();if(!T||!T->Wants(P))return false;const uint8 Got=T->PieceNear(FeetOf(P));
 Top=Got?FString::Printf(TEXT("Take the %s"),Got==Story::PieceCoil?TEXT("coil"):Got==Story::PieceCell?TEXT("power cell"):TEXT("lens")):Builds(S,T,P)?FString(TEXT("Build the Zappp")):FString(T->Now().Task);
 Below=Got?FString::Printf(TEXT("A piece of the Zappp. %d of 3."),FMath::CountBits(uint64(T->Pieces))+1):FString(T->Now().Note);if(Below.IsEmpty())Below=TEXT("Everyone comes along.");return true;
}
// ---- over everything -------------------------------------------------------------------------------------
// Black on the way down and up again. True while nothing of the game may be seen.
static bool StoryDark(ARunner* P,AField* S,UCanvas* C,bool Under){
 static float Dark=0;static double Was=0;const auto T=S->Tale.Get();if(!S->InStory()||!T){Dark=0;return false;}const double Now=FPlatformTime::Seconds();
 if(Under){const float D=FMath::Min(.1f,float(Now-Was));Was=Now;if(T->Scene)Dark=0;else Dark=FMath::FInterpConstantTo(Dark,T->Veil?1.f:0.f,D,T->Veil==1?.75f:T->Veil?1.5f:.8f);}
 if(Dark<=0||(Under&&Dark<.999f))return false;const float A=FMath::SmoothStep(0.f,1.f,Dark);StoryRect(C,0,0,C->SizeX,C->SizeY,FLinearColor(0,0,0,A));
 if(T->Veil==1){const float K=C->SizeY/1080.f;const auto Big=Lit::Font(Lit::EFace::Head,78*K,60),Small=Lit::Font(Lit::EFace::Bold,28*K);const FString L1=TEXT("YOU FELL"),L2=TEXT("Back to the last checkpoint.");
  StoryText(C,L1,C->SizeX*.5f-float(Lit::Measure(L1,Big).X)*.5f,C->SizeY*.43f,Big,Lit::Ember().CopyWithNewOpacity(A));StoryText(C,L2,C->SizeX*.5f-float(Lit::Measure(L2,Small).X)*.5f,C->SizeY*.53f,Small,Lit::Cream().CopyWithNewOpacity(A));}
 return true;
}
static double StoryTitle=-99; // when the big title of a chapter began or will begin. The marker in the world waits until it has gone
static bool StoryTitled(const AField* S){const double Age=S->GetWorld()->GetTimeSeconds()-StoryTitle;return S->InStory()&&Age>-2&&Age<ACampaign::TitleFor;}
static void StoryOver(ARunner* P,AField* S,UCanvas* C){
 const auto T=S->Tale.Get();if(!S->InStory()||!T)return;const float W=C->SizeX,H=C->SizeY,K=H/1080.f;const double Now=S->GetWorld()->GetTimeSeconds();using namespace Story;const auto& B=T->Now();
 const auto Mid=[&](const FString& A,float Y,const FSlateFontInfo& F,FLinearColor Tone){StoryText(C,A,W*.5f-float(Lit::Measure(A,F).X)*.5f,H*Y,F,Tone);};
 const auto Head=Lit::Font(Lit::EFace::Head,120*K,40),Clock=Lit::Font(Lit::EFace::Head,64*K,30),Bold=Lit::Font(Lit::EFace::Bold,26*K,40);
 // The name of the place, once, when its first scene is over.
 static TWeakObjectPtr<ACampaign> Of;static int32 Named=-1;static double From=-99;if(Of!=T){Of=T;Named=-1;From=-99;}
 if(!T->Paused()&&T->Beat!=ACampaign::Aboard&&Named!=T->Chapter){Named=T->Chapter;From=StoryTitle=Now+ACampaign::TitleFrom;}
 if(const float Age=float(Now-From);Age>0&&Age<ACampaign::TitleFor&&!T->Paused()){const float A=FMath::Min(FMath::SmoothStep(0.f,1.f,Age),FMath::SmoothStep(0.f,1.f,ACampaign::TitleFor-Age));
  FString Title;
#ifdef LIT_STORY
  Title=Lit::TaleTitle(T->Chapter);
#endif
  Mid(FString::Printf(TEXT("CHAPTER %d"),T->Chapter+1)+(Title.IsEmpty()?TEXT(""):TEXT("   /   "))+Title,.265f,Bold,Lit::Ember().CopyWithNewOpacity(A));Mid(ChapterName(T->Chapter),.295f,Head,Lit::Cream().CopyWithNewOpacity(A));Mid(ChapterLine(T->Chapter),.425f,Bold,Lit::Cream().CopyWithNewOpacity(A*.85f));}
 if(T->Paused())return;
 if(B.Kind==KStand&&T->Left>=0){const int32 Sec=FMath::CeilToInt(T->Left);Mid(FString::Printf(TEXT("%d:%02d"),Sec/60,Sec%60),.055f,Clock,T->Halted?Lit::Dim()*1.4f:Sec<=60?Lit::Ember():Lit::Cream());Mid(T->Halted?TEXT("GET BACK TO THE ROOF"):TEXT("UNTIL SEGAL LANDS"),.125f,Bold,T->Halted?Lit::Ember():Lit::Dim()*1.8f);}
 if(B.Kind==KReach&&!T->Waiter.IsEmpty()&&!FVector(T->Spot).IsZero()){const bool Late=FVector::Dist(FeetOf(P),FVector(T->Spot))>1500;Mid(Late?T->Waiter.ToUpper()+(T->Fetching?FString(TEXT(" IS WAITING. YOU WILL BE BROUGHT ALONG")):TEXT(" IS WAITING   /   ")+Lit::WayTo(P,FVector(T->Spot))):TEXT("WAITING FOR ")+T->Behind.ToUpper(),.125f,Bold,Late?Lit::Ember():Lit::Cream());}
 if(B.Kind==KRest&&T->Left>=0){Mid(FString::Printf(TEXT("%d"),FMath::CeilToInt(T->Left)),.055f,Clock,Lit::Cream());FString Say=Lit::KeyName(Lit::CallWave)+TEXT("  go on now");if(T->Players>1)Say+=FString::Printf(TEXT("   %d of %d ready"),T->Ready,T->Players);Mid(Say,.125f,Bold,Lit::Dim()*1.8f);}
 if(T->Families&&T->Kin<.995f){const float Wide=300*K,X=W*.5f-Wide*.5f,Y=H*.165f;StoryRect(C,X-2*K,Y-2*K,Wide+4*K,11*K,FLinearColor(0,0,0,.7f));StoryRect(C,X,Y,Wide*T->Kin,7*K,T->Kin>.4f?Lit::Teal():Lit::Ember());FVector Where;const bool Alarm=StoryAlarm(S,Where);Mid(Alarm?TEXT("THEY ARE AT YOUR FAMILIES   /   ")+Lit::WayTo(P,Where):FString(T->Kin>.4f?TEXT("YOUR FAMILIES"):TEXT("YOUR FAMILIES ARE IN DANGER")),.176f,Bold,Alarm||T->Kin<=.4f?Lit::Ember():Lit::Dim()*1.8f);}
 // The Zappp: how many of its pieces the crew has; on the floor of one that is missing, the way to it; before the roof, the floors where one still lies.
 if(T->Chapter==ChHotel&&B.Kind!=KStand&&B.Kind!=KEnd&&T->Pieces!=PieceAll&&(T->Pieces||T->Beat>=BeatOf(ChHotel,SLobby))){
  static const struct {uint8 Bit;int32 Floor;const TCHAR* Mark;} All[]={{PieceCoil,2,TEXT("piece_coil")},{PieceCell,5,TEXT("piece_cell")},{PieceLens,14,TEXT("piece_lens")}};
  // Once the last stand begins no piece can be taken any more: from the break before the roof on the line says so.
  const bool Last_=B.Floor>=14&&B.Kind!=KEscort&&!(B.Kind==KReach&&B.Floor==14);
  const FVector Me=FeetOf(P);FString Way_,Left_;for(auto& Q:All)if(!(T->Pieces&Q.Bit)){const auto M=S->Marks.Find(Q.Mark);const bool Here=M&&FMath::Abs(M->P.Z-Me.Z)<260;if(Here)Way_=TEXT("PIECE ON THIS FLOOR   ")+Lit::WayTo(P,M->P);
   if(Last_?!Here:B.Floor>=14&&Q.Floor<14)Left_+=(Left_.IsEmpty()?Last_?TEXT("LAST CHANCE:  PIECE ON FLOOR "):TEXT("STILL HIDDEN:  FLOOR "):TEXT(", "))+FString::FromInt(Q.Floor);}
  const auto Right=[&](const FString& A,float Y,FLinearColor Tone){StoryText(C,A,FMath::Min(W*.808f,W*.985f-float(Lit::Measure(A,Bold).X)),H*Y,Bold,Tone);};
  Right(FString::Printf(TEXT("ZAPPP  %d / 3"),FMath::CountBits(uint64(T->Pieces))),.79f,Lit::Teal());if(!Way_.IsEmpty())Right(Way_,.76f,Lit::Ember());if(!Left_.IsEmpty()&&(Last_||Way_.IsEmpty()))Right(Left_,Way_.IsEmpty()?.76f:.73f,Last_?Lit::Ember():Lit::Dim()*1.8f);}
 // Whoever speaks in play.
 if(const float Age=float(Now-T->SaidAt);Age>=0&&Age<T->SaidFor+.35f)if(const auto L=LineOf(T->SaidLine))StoryHud::Subtitle(C,WhoIs(L->Who),L->Text,FMath::Min(Age/.12f,FMath::Clamp((T->SaidFor+.35f-Age)/.25f,0.f,1.f)),.80f);
}
#ifndef CINEMA_READY
static void StoryStandIn(AField* S,UCanvas* C){const auto T=S->Tale.Get();if(!T||!T->Scene)return;const float H=C->SizeY;StoryRect(C,0,0,C->SizeX,H*.12f,FLinearColor::Black);StoryRect(C,0,H*.88f,C->SizeX,H*.12f,FLinearColor::Black);StoryHud::Subtitle(C,0,FString::Printf(TEXT("Scene %d"),T->Scene),1,.86f);}
#endif
