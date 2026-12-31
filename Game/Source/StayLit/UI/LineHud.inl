// The night line on the screen during a match: the four stops along the top, and the call for the train.
// Included by Ward.cpp after FeatHud.inl.
namespace Lit {
// The door to run for: the top of the stairs from the street, the nearest open door once down there.
static FVector LineDoor(const ARunner* P,const AField* S,bool& Down){
 const auto& Stop=StopOf(S->District);const FVector Me=P->GetActorLocation(),Feet=Me-FVector(0,0,90);Down=Feet.Z<Stop.At.Z+240||FVector::Dist2D(Feet,Stop.Stairs)<180;
 if(!Down)return Stop.Stairs;
 const FTransform Frame(FRotator(0,Stop.Yaw,0),Stop.At);FVector Best=Stop.At;double Near=1e18;
 for(int32 Car=-1;Car<=1;Car++)for(int32 Door=-1;Door<=1;Door++){const FVector D=Frame.TransformPosition(FVector(Car*1580+Door*500,Stop.Side*163,0));const double Gap=FVector::DistSquared(D,Feet);if(Gap<Near){Near=Gap;Best=D;}}
 return Best;
}
// The job on the right of the screen while the train matters. False leaves it to the usual ones.
static bool LineTask(const ARunner* P,const AField* S,const FLine& L,FVector& Goal,FString& Name,FString& Task,FString& How){
 if(!L.On||(!L.Cleared&&!L.Riding&&!(L.Arrived&&L.Aboard)))return false;
 if(L.Arrived){Task=TEXT("GET OFF THE TRAIN");How=FString::Printf(TEXT("%s. It leaves without you."),*StopName(L.Here));Name=TEXT("SUPPLY CRATE");return true;}
 bool Down=false;Goal=LineDoor(P,S,Down);Name=Down?TEXT("TRAIN DOOR"):TEXT("STATION STAIRS");
 if(L.Riding){Task=TEXT("ON THE NIGHT LINE");How=TEXT("Reload and catch your breath.");Name=TEXT("TRAIN");Goal=IsValid(S->Train)?S->Train->GetActorLocation():P->GetActorLocation();return true;}
 const bool Open=L.Part==int32(ERun::Open);
 if(L.Aboard){Task=TEXT("STAY ON THE TRAIN");How=TEXT("It leaves when the doors shut.");return true;}
 Task=Open?TEXT("BOARD THE TRAIN"):L.Part==int32(ERun::Closing)?TEXT("DOORS CLOSING"):TEXT("GET TO THE PLATFORM");How=Down?TEXT("Any door will do."):TEXT("Down the stairs to the platform.");return true;
}
// What was in the suitcase, on the screen itself when the shop's page is not there to say it.
template<class FC> static void DrawLuck(const ARunner* P,const FC& Centered){
 const auto& N=LuckNews();const float Age=float(FPlatformTime::Seconds()-N.At);if(N.What<0||Age>8||P->Menu==3)return;const float A=FMath::Clamp((8-Age)*1.4f,0.f,1.f);const int32 Good=LuckGood();
 Centered(TEXT("LOST LUGGAGE"),.5f,.612f,1.1f,Dim().CopyWithNewOpacity(A));Centered(LuckSays(),.5f,.632f,2.f,(LuckSpins()?Soft():Good>1?Ember():Good>0?Teal():Cream()).CopyWithNewOpacity(A));
}
template<class FT,class FC,class FR> static void DrawLineHud(ARunner* P,AField* S,const FLine& L,UCanvas* C,float W,float H,float F,const FT& Text,const FC& Centered,const FR& Rect){
 if(!L.On)return;const auto Paper=Cream(),Gold=Ember(),Mint=Teal(),Quiet=Dim()*1.5f;const float Now=S->GetWorld()->GetTimeSeconds();const bool Still=Calm();
 const auto Dot=[&](float X,float Y,float R,FLinearColor T){auto Tex=Cast<UTexture2D>(Brush().Dot->GetResourceObject());if(!Tex||!Tex->GetResource())return;FCanvasTileItem I(FVector2D(X*W-R,Y*H-R),Tex->GetResource(),FVector2D(R*2,R*2),T);I.BlendMode=SE_BLEND_Translucent;C->DrawItem(I);};
 // ---- the strip: every stop, where the match is, which way it goes and how many rounds are done here
 const float X0=.365f,Step=.09f,Y=.0145f;const auto At=[&](float Stop){return X0+Step*Stop;};
 Rect(X0-.05f,0,Step*3+.1f,.052f,FLinearColor(.006f,.008f,.01f,.62f));Rect(X0,Y-.0012f,Step*3,.0024f,Quiet.CopyWithNewOpacity(.55f));
 const int32 Way=L.Next>L.Here?1:-1;const float From=At(float(L.Here)),To=At(float(L.Next));
 Rect(FMath::Min(From,To),Y-.0016f,FMath::Abs(To-From),.0032f,Gold.CopyWithNewOpacity(L.Riding||L.Cleared?.95f:.45f));
 for(int32 i=0;i<LineStops;i++){
  const bool Here=!L.Riding&&i==L.Here,Next=i==L.Next;const FLinearColor T=Here?Gold:Next?Paper:Quiet;Dot(At(float(i)),Y,(Here?7.5f:5.5f)*F,FLinearColor(0,0,0,.8f));Dot(At(float(i)),Y,(Here?6.f:4.f)*F,T);
  Centered(StopName(i),At(float(i)),.0235f,.93f,T);
 }
 if(L.Riding){const float X=FMath::Lerp(From,To,L.Along);for(int32 k=0;k<3;k++)Rect(X-Way*k*.0075f-.0032f,Y-.0052f,.0064f,.0104f,k?Paper:FLinearColor::White);}
 else{ // little arrows run towards the next stop
  for(int32 k=0;k<3;k++){const float U=(k+(Still?.5f:FMath::Frac(Now*.5f)))/3,X=FMath::Lerp(From,To,.18f+.64f*U)*W,R=3.6f*F,A=FMath::Sin(U*PI);const FLinearColor T=Gold.CopyWithNewOpacity(A);for(int32 s:{-1,1}){FCanvasLineItem I(FVector2D(X-Way*R,Y*H+s*R),FVector2D(X,Y*H));I.SetColor(T);I.LineThickness=1.6f*F;I.BlendMode=SE_BLEND_Translucent;C->DrawItem(I);}}
  for(int32 k=0;k<LineRounds;k++){const bool Done=L.Cleared||k<L.Round-1,On=!L.Cleared&&k==L.Round-1;Rect(From-.0135f+.0095f*k,.0445f,.0080f,.0034f,Done?Gold:On?Paper.CopyWithNewOpacity(Still||S->Phase!=1?.9f:.55f+.4f*FMath::Sin(Now*4)):Quiet.CopyWithNewOpacity(.45f));}
 }
 if(P->Life<=0)return;
 // ---- the call. Nothing else is this large while it lasts.
 const auto Clock=[](float T){const int32 N=FMath::CeilToInt(T);return FString::Printf(TEXT("%d:%02d"),N/60,N%60);};
 if(L.Riding){if(L.Part==int32(ERun::Leaving)||L.Along<.24f||L.Along>.72f){Rect(.345f,.142f,.31f,.062f,FLinearColor(.006f,.008f,.01f,.55f));Centered(TEXT("NEXT STOP: ")+StopName(L.Next),.5f,.146f,2.5f,Paper);}return;}
 if(L.Arrived&&IsValid(S->Train)&&L.Part==int32(ERun::Open)&&S->Train->Age()<7){if(!MiddleFree(4))return;const float A=FMath::Clamp((7-S->Train->Age())*1.4f,0.f,1.f);Centered(StopName(L.Here),.5f,.27f,4.f,Gold.CopyWithNewOpacity(A));Centered(LineEnd(S)?FString(TEXT("The end of the line. Three waves, and the last one is the last stand.")):FString::Printf(TEXT("Three waves until the next train.  Stop %d of %d."),FMath::Min(S->Towns,FinaleTowns)+1,FinaleTowns+1),.5f,.375f,1.6f,Paper.CopyWithNewOpacity(A));return;}
 if(L.Missed){Rect(.345f,.142f,.31f,.095f,FLinearColor(.006f,.008f,.01f,.6f));Centered(TEXT("THE TRAIN IS GONE"),.5f,.146f,2.5f,Red());Centered(TEXT("Hold out. Another comes in three waves."),.5f,.204f,1.3f,Paper);return;}
 if(!L.Cleared)return;
 const bool Open=L.Part==int32(ERun::Open),Shut=L.Part==int32(ERun::Closing),Late=Open&&L.Left<=15;const float Beat=Still?1.f:.72f+.28f*FMath::Sin(Now*(Late||Shut?11.f:4.5f));
 const FLinearColor Tone=L.Aboard?Mint:Late||Shut?Red():Gold;const bool Crew=Open&&L.Up>1;const float Top=.140f,Tall=Crew?.138f:.108f,Side=.338f,Wide=.324f; // clear of the task panel, which begins at .675
 Rect(Side,Top,Wide,Tall,FLinearColor(.006f,.008f,.01f,.74f));Rect(Side,Top,Wide,.0032f,Tone.CopyWithNewOpacity(Beat));
 Centered(Shut?FString(TEXT("DOORS CLOSING")):!Open?FString::Printf(TEXT("TRAIN HERE IN %d s"),FMath::CeilToInt(L.Eta)):L.Aboard?TEXT("YOU ARE ABOARD   ")+Clock(L.Left):TEXT("BOARD THE TRAIN   ")+Clock(L.Left),.5f,Top+.006f,2.7f,(L.Aboard?Mint:Mix(Tone,FLinearColor::White,.25f)).CopyWithNewOpacity(L.Aboard?1.f:.55f+.45f*Beat));
 FString Line;
 if(!L.Aboard){
  bool Down=false;const FVector D=LineDoor(P,S,Down)-P->GetActorLocation();const float Turn=FMath::FindDeltaAngleDegrees(float(P->GetControlRotation().Yaw),float(D.Rotation().Yaw));
  Line=FString::Printf(TEXT("%s  %d m  "),Down?TEXT("NEAREST DOOR"):TEXT("STATION STAIRS"),int32(FMath::RoundToInt(D.Size2D()*.01)))+(FMath::Abs(Turn)<14?TEXT("AHEAD"):FMath::Abs(Turn)>150?TEXT("BEHIND YOU"):Turn>0?TEXT("TO THE RIGHT"):TEXT("TO THE LEFT"));
  // An arrow on each side that fills up on the side to turn to.
  const float Hx=(Side+.014f)*W,Hy=(Top+.077f)*H,R=9*F;const auto Tip=[&](float X,int32 Dir,float A){for(int32 k=0;k<2;k++)for(int32 s:{-1,1}){FCanvasLineItem I(FVector2D(X+Dir*k*R*.9f-Dir*R*.6f,Hy+s*R),FVector2D(X+Dir*k*R*.9f+Dir*R*.4f,Hy));I.SetColor(Tone.CopyWithNewOpacity(A));I.LineThickness=2.6f*F;I.BlendMode=SE_BLEND_Translucent;C->DrawItem(I);}};
  if(Turn<-14)Tip(Hx,-1,Beat);else if(Turn>14)Tip(W-Hx,1,Beat);
 }else Line=TEXT("NEXT STOP: ")+StopName(L.Next);
 Centered(Line,.5f,Top+.065f,1.3f,Paper);if(Crew){ // by name, because a name is what you shout
  FString Missing;int32 Out=0;if(IsValid(S->Train))for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(R->Life>0&&(R->GetPlayerState()||*R==P)&&!S->Train->Inside(R->GetActorLocation())&&++Out<=3)Missing+=(Missing.IsEmpty()?TEXT(""):TEXT(", "))+(*R==P?FString(TEXT("YOU")):R->DisplayName);
  Centered(!Out?FString(TEXT("EVERYONE IS ABOARD")):FString::Printf(TEXT("%d OF %d ABOARD.  MISSING: "),L.In,L.Up)+Missing+(Out>3?FString::Printf(TEXT(" +%d"),Out-3):FString()),.5f,Top+.096f,1.3f,Out?Gold:Mint);}
 // The last five seconds belong to whoever is still outside.
 if(Open&&!L.Aboard&&L.Left<=5&&L.Left>0){const float Part=FMath::Frac(L.Left),A=Still?1.f:.35f+.65f*Part;Centered(FString::FromInt(FMath::CeilToInt(L.Left)),.5f,.30f,7.f,Red().CopyWithNewOpacity(A));}
 if(Open&&L.Whole>0){Rect(Side,Top+Tall-.0062f,Wide,.0062f,FLinearColor(.02f,.02f,.02f,.8f));Rect(Side,Top+Tall-.0062f,Wide*FMath::Clamp(L.Left/L.Whole,0.f,1.f),.0062f,Tone);}
}
// ---- the long night: what is different about this round, the job, the end of the line, and the shop at the far end of town.
static const TCHAR* const TwistNames[]={TEXT("THICK FOG"),TEXT("RUNNERS"),TEXT("PLATED"),TEXT("LIGHTS OUT"),TEXT("SWARM"),TEXT("VOLATILE"),TEXT("HUNTED")};
static const TCHAR* const TwistLines[]={TEXT("You will hear them first."),TEXT("Hardly one of them walks."),TEXT("Many wear plates. Aim for the head."),TEXT("Use your flashlight."),TEXT("Far more of them, and weaker."),TEXT("They burst after they fall. Step away."),TEXT("A pack of elites is on your trail.")};
static FString JobText(const AField* S){
 switch(S->Job){case JobHeads:return TEXT("KILL WITH HEAD SHOTS");case JobHold:return JobSpot(S)==S->Armory?TEXT("HOLD THE ARMORY"):JobSpot(S)==S->Clinic?TEXT("HOLD THE CLINIC"):TEXT("HOLD THE MARKED SPOT");case JobUntouched:return TEXT("KILLS WITHOUT BEING HURT");case JobFast:return TEXT("CLEAR THE WAVE IN TIME");case JobElites:return TEXT("KILL THE ELITES");}return FString();
}
static FString WayTo(const ARunner* P,const FVector& To){
 const FVector D=To-P->GetActorLocation();const float Turn=FMath::FindDeltaAngleDegrees(float(P->GetControlRotation().Yaw),float(D.Rotation().Yaw));return FString::Printf(TEXT("%d m  "),FMath::RoundToInt32(D.Size2D()*.01))+(FMath::Abs(Turn)<14?TEXT("AHEAD"):FMath::Abs(Turn)>150?TEXT("BEHIND YOU"):Turn>0?TEXT("TO THE RIGHT"):TEXT("TO THE LEFT"));
}
template<class FT,class FC,class FR> static void DrawNightHud(ARunner* P,AField* S,const FLine& L,UCanvas* C,float W,float H,float F,const FT& Text,const FC& Centered,const FR& Rect){
 const float Now=S->GetWorld()->GetTimeSeconds();const double Real=FPlatformTime::Seconds();const auto Paper=Cream(),Gold=Ember(),Mint=Teal();const FLinearColor Plate(.005f,.012f,.017f,.8f);const bool Still=Calm();
 // Which of the two shops this town has, while there is time to walk there.
 if(P->Life>0&&S->Phase==0&&!L.Cleared&&!L.Riding&&(!L.On||L.Round==1)&&S->Finale!=2&&MiddleFree(0)){float Y=.232f;for(int32 k=0;k<2;k++){const FVector& Q=k?S->Clinic:S->Armory;if(Q.IsZero())continue;Centered(FString(k?TEXT("CLINIC OPEN   "):TEXT("ARMORY OPEN   "))+WayTo(P,Q),.5f,Y,1.35f,k?Mint:Gold);Y+=.028f;}}
 if(L.On&&S->Wave==0&&S->Phase==0&&S->Clock<9.5f&&MiddleFree(0))Centered(TEXT("Ride to the end of the line and back. The last stand is back here, in Blackridge."),.5f,.42f,1.6f,Paper);
 // The twist: said once, large, then kept as a line under the task.
 static int32 Seen=0,SeenWave=-1;static float Came=-99;if(S->Twist!=Seen||(S->Twist&&S->Wave!=SeenWave)){Seen=S->Twist;SeenWave=S->Wave;Came=Now;if(Seen)if(auto Q=AGunFX::Get(P))Q->Cue(TEXT("HordeCall"),.7f,.8f);}
 FString Names,Lines;for(int32 i=0;i<7;i++)if(S->Twist>>i&1){Names+=(Names.IsEmpty()?TEXT(""):TEXT("  +  "))+FString(TwistNames[i]);Lines+=(Lines.IsEmpty()?TEXT(""):TEXT("  "))+FString(TwistLines[i]);}
 const int32 More=TwistPay(S->Twist)+(S->Vote?25:0);float Y=.258f;
 if(S->Twist){
  if(Now-Came>2.6f&&Now-Came<7.4f&&MiddleFree(2)){const float A=FMath::Clamp((7.4f-(Now-Came))*1.4f,0.f,1.f); // after the number of the wave
   Centered(Names,.5f,.425f,2.9f,Gold.CopyWithNewOpacity(A));Centered(Lines+FString::Printf(TEXT("  Kills pay %d%% more."),More),.5f,.487f,1.5f,Paper.CopyWithNewOpacity(A));}
  Rect(.675f,Y,.303f,.032f,Plate);Rect(.675f,Y,.0026f,.032f,Gold);Text(Names+FString::Printf(TEXT("   +%d%% CASH"),More),.686f,Y+.005f,1.1f,Gold);Y+=.037f;}
 // The job on offer. Doing without it costs nothing.
 if(S->Job&&S->Finale==0&&S->Phase<2){
  const bool Done=S->JobDone>=S->JobNeed;const bool Late=S->Job==JobFast&&S->JobLeft<=0&&!Done;
  if((S->Phase==1||Done)&&!Late){
   const float K=S->Job==JobFast?1:FMath::Clamp(float(S->JobDone)/FMath::Max(1,S->JobNeed),0.f,1.f);const FString Count=Done?FString(TEXT("DONE")):S->Job==JobFast?FString::Printf(TEXT("%d s"),FMath::CeilToInt(S->JobLeft)):S->Job==JobHold?FString::Printf(TEXT("%d / %d s"),S->JobDone,S->JobNeed):FString::Printf(TEXT("%d / %d"),S->JobDone,S->JobNeed);
   Rect(.675f,Y,.303f,.062f,Plate);Rect(.675f,Y,.0026f,.062f,Mint);Text(FString(TEXT("BONUS  "))+JobText(S),.686f,Y+.005f,1.1f,Done?Mint:Paper);Text(Count,.925f,Y+.005f,1.1f,Mint);
   Text(FString::Printf(TEXT("$%d each"),JobPay(S))+(S->Job==JobHold&&!Done?TEXT("      ")+(InSpot(P,S)?FString(TEXT("YOU ARE THERE")):WayTo(P,JobSpot(S))):FString()),.686f,Y+.031f,1.02f,Gold);Rect(.675f,Y+.0585f,.303f,.0035f,FLinearColor(.02f,.02f,.02f,.8f));Rect(.675f,Y+.0585f,.303f*K,.0035f,Mint);
   if(S->Job==JobHold&&!Done)if(const auto PC=Cast<APlayerController>(P->GetController())){FVector2D Spot;if(PC->ProjectWorldLocationToScreen(JobSpot(S)+FVector(0,0,190),Spot)&&(Spot=P->LensPoint(Spot,FVector2D(W,H))).X>W*.06&&Spot.X<W*.94&&Spot.Y>H*.265&&Spot.Y<H*.78)Centered(TEXT("HOLD HERE"),float(Spot.X)/W,float(Spot.Y)/H,1.3f,Mint);}
  }}
 {const auto& N=JobNews();const float Age=float(Real-N.At);if(N.What>=0&&Age<3.4f){const float A=FMath::Clamp((3.4f-Age)*1.6f,0.f,1.f);if(N.What==100)Centered(TEXT("+20,000 CAREER XP    +$10,000"),.5f,.55f,1.8f,Mint.CopyWithNewOpacity(A));else Centered(FString::Printf(TEXT("BONUS PAID   $%d"),N.More),.5f,.575f,1.7f,Mint.CopyWithNewOpacity(A));}}
 {const auto& N=BankNews();const float Age=float(Real-N.At);if(N.What>=0&&Age<3)Text(FString::Printf(TEXT("BANKER  +$%d"),N.More),.032f,.79f,1.15f,Gold.CopyWithNewOpacity(FMath::Clamp((3-Age)*1.6f,0.f,1.f)));}
 // ---- the last stand
 static int32 Stage=0;static float Turned=-99;const int32 Part=S->Finale==1?S->JobDone:0;if(Part!=Stage){Stage=Part;Turned=Now;}
 if(Part>0&&S->Phase==1){
  static const TCHAR* const Name[]={TEXT(""),TEXT("THE LAST STAND"),TEXT("IT KNOWS YOU ARE HERE"),TEXT("THE LAST RUSH")};static const TCHAR* const Line[]={TEXT(""),TEXT("Hold Blackridge, and the line is yours."),TEXT("The boss, with elites around it."),TEXT("Everything that is left, all at once.")};const int32 k=FMath::Clamp(Part,1,3);
  if(Now-Turned<4.5f&&(k!=1||Now-Turned>2.6f)&&MiddleFree(3)){const float A=FMath::Clamp((4.5f-(Now-Turned))*1.4f,0.f,1.f);Centered(Name[k],.5f,.425f,3.4f,Red().CopyWithNewOpacity(A));Centered(Line[k],.5f,.497f,1.6f,Paper.CopyWithNewOpacity(A));}
  Rect(.675f,Y,.303f,.032f,Plate);Rect(.675f,Y,.0026f,.032f,Red());Text(FString::Printf(TEXT("LAST STAND   %d OF 3"),k),.686f,Y+.005f,1.1f,Red());}
 // A question waits behind a closed page.
 if(const int32 Ask=Asked(P)){const FString Key=KeyName(Crate);const float Beat=Still?1.f:.7f+.3f*FMath::Sin(Now*5);Centered(Ask==1?FString::Printf(TEXT("%s  -  CHOOSE A BOON   %d s"),*Key,FMath::CeilToInt(BoonLeft(P))):FString::Printf(TEXT("%s  -  GO HOME OR RIDE ON   %d s"),*Key,FMath::CeilToInt(S->JobLeft)),.5f,.66f,1.9f,Gold.CopyWithNewOpacity(Beat));}
}
}
