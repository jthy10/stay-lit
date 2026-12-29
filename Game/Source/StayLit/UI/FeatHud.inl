// Big moments under the crosshair: DOUBLE KILL, COLLATERAL x3. Called at the end of ALitHUD::DrawHUD.
namespace Lit {
static void DrawCallout(UCanvas* C,UFont* Plain,float W,float H){
 const FCallout Now=LastCallout();const int32 L=FMath::Clamp(Now.Level,1,5);const float Age=float(FPlatformTime::Seconds()-Now.At),Stay=1.35f+.16f*L;if(Now.Text.IsEmpty()||Age<0||Age>Stay)return;
 const float K=W/1920.f,A=FMath::Clamp((Stay-Age)/.4f,0.f,1.f)*FMath::Clamp(Age/.05f,0.f,1.f),Hit=Calm()?0.f:FMath::Square(1-FMath::Clamp(Age/.2f,0.f,1.f));
 const FLinearColor Tone=L<=3?Mix(Cream(),Ember(),(L-1)*.42f):Mix(Ember(),Red(),(L-3)*.5f);const auto Type=Font(EFace::Head,(34+8*L)*K,40+12*L);const FVector2D M(Measure(Now.Text,Type));const float Swell=1+(.35f+.09f*L)*Hit,Mid=H*(.578f+.004f*L);
 // The best ones tremble for a moment.
 const float Shake=Calm()||L<4?0.f:(L-3)*3.5f*K*FMath::Exp(-Age*7);const FVector2D At(W*.5f+Shake*FMath::Sin(Age*91),Mid+Shake*FMath::Sin(Age*73+1));
 const auto Tile=[&](FVector2D P,FVector2D S,FLinearColor Q){FCanvasTileItem T(P,S,Q);T.BlendMode=SE_BLEND_Translucent;C->DrawItem(T);};
 // Two bars shoot out to the sides and thin away.
 const float Out=Calm()?1.f:1-FMath::Pow(1-FMath::Clamp(Age/.28f,0.f,1.f),3.f),Long=(46+30*L)*K*Out,Gap=float(M.X)*.5f*Swell+16*K,Thick=FMath::Max(1.f,(1.2f+.5f*L)*K);
 for(int32 s:{-1,1})for(int32 i=0;i<6;i++){const float Part=Long/6;Tile(FVector2D(At.X+(s>0?Gap+i*Part:-Gap-(i+1)*Part),At.Y-Thick*.5f),FVector2D(Part,Thick),Tone.CopyWithNewOpacity(A*(1-i/6.f)*.9f));}
 FCanvasTextItem Item(At-M*Swell*.5f,FText::FromString(Now.Text),Type,Mix(Tone,FLinearColor::White,Hit*.8f).CopyWithNewOpacity(A));Item.Font=Plain;Item.Scale=FVector2D(Swell);Item.BlendMode=SE_BLEND_Translucent;Item.EnableShadow(FLinearColor(0,0,0,A*.85f),FVector2D(1,2)*FMath::Max(1.f,K));C->DrawItem(Item);
}
}
