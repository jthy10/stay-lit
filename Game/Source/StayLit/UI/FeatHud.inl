// Big moments under the crosshair: DOUBLE KILL, COLLATERAL x3. Called at the end of ALitHUD::DrawHUD.
namespace Lit {
static void DrawCallout(UCanvas* C,UFont* Plain,float W,float H){
 const FCallout Now=NowCallout();const int32 L=Now.Step?FMath::Clamp(Now.Level,1,5):1; // the kills between two riffs stay small
 const float Age=float(FPlatformTime::Seconds()-Now.At),Stay=1.35f+.16f*L;if(Now.Text.IsEmpty()||Age<0||Age>Stay)return;
 const bool Still=Calm();const float K=W/1920.f,A=FMath::Clamp((Stay-Age)/.4f,0.f,1.f),Drop=FMath::Clamp(Age/.13f,0.f,1.f),Hit=Still?0.f:FMath::Exp(-FMath::Max(0.f,Age-.09f)*9)*FMath::Clamp(Age/.09f,0.f,1.f);
 const FLinearColor Tone=L<=3?Mix(Cream(),Ember(),(L-1)*.42f):Mix(Ember(),Red(),(L-3)*.5f),Hot=Mix(Tone,FLinearColor::White,.6f);const auto Type=Font(EFace::Head,(34+8*L)*K,40+12*L);const FVector2D M(Measure(Now.Text,Type));
 // It is thrown at the screen from close by, lands, and gives a little.
 const float Swell=Still?1.f:1+(.9f+.22f*L)*FMath::Square(1-Drop)-.07f*FMath::Sin(FMath::Clamp((Age-.11f)/.16f,0.f,1.f)*PI),Mid=H*(.578f+.004f*L);
 // The best ones tremble for a moment.
 const float Shake=Still||L<3?0.f:(L-2)*3.5f*K*FMath::Exp(-Age*7);const FVector2D At(W*.5f+Shake*FMath::Sin(Age*91),Mid+Shake*FMath::Sin(Age*73+1));
 const auto Tile=[&](FVector2D P,FVector2D S,FLinearColor Q){FCanvasTileItem T(P,S,Q);T.BlendMode=SE_BLEND_Translucent;C->DrawItem(T);};
 const auto Line=[&](FVector2D P,FVector2D Q,FLinearColor T,float Thick){FCanvasLineItem I(P,Q);I.SetColor(T);I.LineThickness=Thick;I.BlendMode=SE_BLEND_Translucent;C->DrawItem(I);};
 // A band of light behind the words: a flash as they land, then a faint glow.
 const float Band=Still?.10f:.10f+.55f*Hit,Half=float(M.X)*.5f+(120+40*L)*K,Tall=float(M.Y)*(.5f+.5f*Hit);
 for(int32 i=0;i<24;i++){const float U=(i+.5f)/12-1,Fall=FMath::Square(1-U*U);for(int32 j=0;j<5;j++){const float V=(j+.5f)/2.5f-1;Tile(FVector2D(At.X+(i/12.f-1)*Half,At.Y+(j/2.5f-1)*Tall),FVector2D(Half/12+.5f,Tall/2.5f+.5f),Tone.CopyWithNewOpacity(A*Band*Fall*(1-V*V)));}}
 if(!Still){
  // Rings and sparks fly from the landing, more of them the longer the streak.
  for(int32 r=0;r<(L>=4?3:L>=2?2:1);r++){const float Q=(Age-.09f-.07f*r)/(.34f+.05f*L);if(Q<=0||Q>=1)continue;const float E=1-FMath::Cube(1-Q),R=(40+(110+48*L)*E)*K;constexpr int32 N=40;
   for(int32 i=0;i<N;i++){const float P=2*PI*i/N,V=2*PI*(i+1)/N;Line(At+FVector2D(FMath::Cos(P)*1.7f,FMath::Sin(P)*.62f)*R,At+FVector2D(FMath::Cos(V)*1.7f,FMath::Sin(V)*.62f)*R,Hot.CopyWithNewOpacity(A*.8f*FMath::Square(1-Q)),FMath::Max(1.f,(5-3.5f*Q)*K));}}
  const float T=Age-.09f;if(T>0)for(int32 i=0;i<8+9*L;i++){FRandomStream R(i*97+int32(FMath::Fmod(Now.At,1000.)*50));const float Life=R.FRandRange(.25f,.45f+.1f*L);if(T>Life)continue;const float Way=R.FRandRange(0.f,2*PI),Fast=R.FRandRange(240.f,560.f+130*L)*K,Slow=(1-FMath::Exp(-3.5f*T))/3.5f,Now_=FMath::Exp(-3.5f*T);
   const FVector2D From=At+FVector2D(FMath::Cos(Way)*float(M.X)*.36f,FMath::Sin(Way)*float(M.Y)*.3f),V(FMath::Cos(Way)*Fast*1.3f,FMath::Sin(Way)*Fast*.8f),P=From+V*Slow+FVector2D(0,380*K*T*T);
   Line(P,P-(V*Now_+FVector2D(0,760*K*T))*.035f,(i%3?Tone:Hot).CopyWithNewOpacity(A*(1-FMath::Square(T/Life))),FMath::Max(1.f,2.2f*K));}
 }
 // Two bars shoot out to the sides and thin away.
 const float Out=Still?1.f:1-FMath::Pow(1-FMath::Clamp((Age-.08f)/.28f,0.f,1.f),3.f),Long=(56+36*L)*K*Out,Gap=float(M.X)*.5f+16*K,Thick=FMath::Max(1.f,(1.4f+.6f*L+5*Hit)*K);
 for(int32 s:{-1,1})for(int32 i=0;i<8;i++){const float Part=Long/8;Tile(FVector2D(At.X+(s>0?Gap+i*Part:-Gap-(i+1)*Part),At.Y-Thick*.5f),FVector2D(Part,Thick),Mix(Tone,FLinearColor::White,Hit).CopyWithNewOpacity(A*(1-i/8.f)*.9f));}
 FCanvasTextItem Item(At-M*Swell*.5f,FText::FromString(Now.Text),Type,Mix(Tone,FLinearColor::White,FMath::Min(1.f,Hit*1.1f)).CopyWithNewOpacity(A*(Still?FMath::Clamp(Age/.05f,0.f,1.f):FMath::Clamp(Drop*1.6f,0.f,1.f))));Item.Font=Plain;Item.Scale=FVector2D(Swell);Item.BlendMode=SE_BLEND_Translucent;Item.EnableShadow(FLinearColor(0,0,0,A*.85f),FVector2D(1,2)*FMath::Max(1.f,K));C->DrawItem(Item);
}
}
