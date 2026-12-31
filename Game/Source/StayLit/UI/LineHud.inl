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
 if(L.Arrived&&IsValid(S->Train)&&L.Part==int32(ERun::Open)&&S->Train->Age()<7){const float A=FMath::Clamp((7-S->Train->Age())*1.4f,0.f,1.f);Centered(StopName(L.Here),.5f,.27f,4.f,Gold.CopyWithNewOpacity(A));Centered(TEXT("Three waves until the next train."),.5f,.375f,1.6f,Paper.CopyWithNewOpacity(A));return;}
 if(L.Missed){Rect(.345f,.142f,.31f,.095f,FLinearColor(.006f,.008f,.01f,.6f));Centered(TEXT("THE TRAIN IS GONE"),.5f,.146f,2.5f,Red());Centered(TEXT("Hold out. Another comes in three waves."),.5f,.204f,1.3f,Paper);return;}
 if(!L.Cleared)return;
 const bool Open=L.Part==int32(ERun::Open),Shut=L.Part==int32(ERun::Closing),Late=Open&&L.Left<=15;const float Beat=Still?1.f:.72f+.28f*FMath::Sin(Now*(Late||Shut?11.f:4.5f));
 const FLinearColor Tone=L.Aboard?Mint:Late||Shut?Red():Gold;const bool Crew=Open&&L.Up>1;const float Top=.140f,Tall=Crew?.138f:.108f,Side=.338f,Wide=.324f; // clear of the task panel, which begins at .675
 Rect(Side,Top,Wide,Tall,FLinearColor(.006f,.008f,.01f,.74f));Rect(Side,Top,Wide,.0032f,Tone.CopyWithNewOpacity(Beat));
 Centered(Shut?FString(TEXT("DOORS CLOSING")):!Open?FString(TEXT("THE TRAIN IS COMING")):L.Aboard?TEXT("YOU ARE ABOARD   ")+Clock(L.Left):TEXT("BOARD THE TRAIN   ")+Clock(L.Left),.5f,Top+.006f,2.7f,(L.Aboard?Mint:Mix(Tone,FLinearColor::White,.25f)).CopyWithNewOpacity(L.Aboard?1.f:.55f+.45f*Beat));
 FString Line;
 if(!L.Aboard){
  bool Down=false;const FVector D=LineDoor(P,S,Down)-P->GetActorLocation();const float Turn=FMath::FindDeltaAngleDegrees(float(P->GetControlRotation().Yaw),float(D.Rotation().Yaw));
  Line=FString::Printf(TEXT("%s  %d m  "),Down?TEXT("NEAREST DOOR"):TEXT("STATION STAIRS"),int32(FMath::RoundToInt(D.Size2D()*.01)))+(FMath::Abs(Turn)<14?TEXT("AHEAD"):FMath::Abs(Turn)>150?TEXT("BEHIND YOU"):Turn>0?TEXT("TO THE RIGHT"):TEXT("TO THE LEFT"));
  // An arrow on each side that fills up on the side to turn to.
  const float Hx=(Side+.014f)*W,Hy=(Top+.077f)*H,R=9*F;const auto Tip=[&](float X,int32 Dir,float A){for(int32 k=0;k<2;k++)for(int32 s:{-1,1}){FCanvasLineItem I(FVector2D(X+Dir*k*R*.9f-Dir*R*.6f,Hy+s*R),FVector2D(X+Dir*k*R*.9f+Dir*R*.4f,Hy));I.SetColor(Tone.CopyWithNewOpacity(A));I.LineThickness=2.6f*F;I.BlendMode=SE_BLEND_Translucent;C->DrawItem(I);}};
  if(Turn<-14)Tip(Hx,-1,Beat);else if(Turn>14)Tip(W-Hx,1,Beat);
 }else Line=TEXT("NEXT STOP: ")+StopName(L.Next);
 Centered(Line,.5f,Top+.065f,1.3f,Paper);if(Crew)Centered(FString::Printf(TEXT("%d OF %d ABOARD"),L.In,L.Up),.5f,Top+.096f,1.3f,L.In>=L.Up?Mint:Gold);
 if(Open&&L.Whole>0){Rect(Side,Top+Tall-.0062f,Wide,.0062f,FLinearColor(.02f,.02f,.02f,.8f));Rect(Side,Top+Tall-.0062f,Wide*FMath::Clamp(L.Left/L.Whole,0.f,1.f),.0062f,Tone);}
}
}
