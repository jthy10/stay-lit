#include "LitTheme.h"
#include "LitPrefs.h"
#include "Brushes/SlateImageBrush.h"
#include "Brushes/SlateColorBrush.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
namespace Lit {
static FLinearColor Hex(uint8 R,uint8 G,uint8 B,float A=1){FLinearColor C=FLinearColor::FromSRGBColor(FColor(R,G,B));C.A=A;return C;}
FLinearColor Ember(){return Prefs().Colors==RedGreen?Hex(255,176,0):Hex(246,124,38);}
FLinearColor Teal(){return Prefs().Colors==RedGreen?Hex(100,170,255):Prefs().Colors==BlueYellow?Hex(120,232,120):Hex(62,217,178);}
FLinearColor Red(){return Prefs().Colors==RedGreen?Hex(224,70,170):Hex(226,62,44);}
FLinearColor Cream(){return Hex(240,230,208);}
FLinearColor Soft(){return Hex(190,181,163);}
FLinearColor Dim(){return Hex(128,121,109);}
FLinearColor Ink(){return Hex(11,10,9);}
bool Calm(){return Prefs().Calm;}
FSlateFontInfo Font(EFace Face,float Size,int32 Spacing){
 static TSharedPtr<const FCompositeFont> Sets[3];
 const int32 i=int32(Face);if(!Sets[i]){static const TCHAR* Files[]={TEXT("BarlowCondensed-ExtraBold.ttf"),TEXT("Barlow-Medium.ttf"),TEXT("Barlow-Bold.ttf")};
  Sets[i]=MakeShared<FStandaloneCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("Ward/UI")/Files[i],EFontHinting::Default,EFontLoadingPolicy::LazyLoad);}
 // Slate sizes are points at 96 dpi; ours are pixels on a 1080 line screen.
 FSlateFontInfo F(Sets[i],Size*.75f*(Face==EFace::Head?1.f:Prefs().TextSize*.01f));F.LetterSpacing=Spacing;return F;
}
FVector2D Measure(const FString& Text,const FSlateFontInfo& F){return FVector2D(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text,F));}
static TArray<TStrongObjectPtr<UTexture2D>>& Kept(){static TArray<TStrongObjectPtr<UTexture2D>> K;return K;}
static UTexture2D* Paint(int32 W,int32 H,TFunctionRef<float(float,float,int32,int32)> Alpha){
 TArray<FColor> P;P.SetNum(W*H);for(int32 y=0;y<H;y++)for(int32 x=0;x<W;x++)P[y*W+x]=FColor(255,255,255,uint8(FMath::RoundToInt(255*FMath::Clamp(Alpha((x+.5f)/W,(y+.5f)/H,x,y),0.f,1.f))));
 auto T=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8);T->SRGB=false;T->NeverStream=true;T->LODGroup=TEXTUREGROUP_UI;T->CompressionSettings=TC_EditorIcon;T->Filter=TF_Bilinear;
 auto& Mip=T->GetPlatformData()->Mips[0];FMemory::Memcpy(Mip.BulkData.Lock(LOCK_READ_WRITE),P.GetData(),P.Num()*4);Mip.BulkData.Unlock();T->UpdateResource();Kept().Emplace(T);return T;
}
static float Cloud(FVector2f P,int32 Octaves){float Sum=0,Gain=.5f;for(int32 i=0;i<Octaves;i++){Sum+=FMath::PerlinNoise2D(FVector2D(P))*Gain;P=P*2.03f+FVector2f(17.7f,9.1f);Gain*=.5f;}return Sum;}
// Seamless: four shifted copies blended across the tile.
static float Tiled(float U,float V,float Scale,int32 Octaves){
 const auto At=[&](float X,float Y){return Cloud(FVector2f(X,Y)*Scale+FVector2f(40,40),Octaves);};
 return FMath::BiLerp(At(U,V),At(U-1,V),At(U,V-1),At(U-1,V-1),U,V);
}
const FBrushes& Brush(){
 static FBrushes B;static bool Made=false;if(Made)return B;Made=true;
 const auto Image=[](UTexture2D* T,FVector2D Size){return new FSlateImageBrush(T,Size);};
 const auto Nine=[](UTexture2D* T,FVector2D Size,float Edge){auto S=new FSlateBrush();S->SetResourceObject(T);S->ImageSize=Size;S->DrawAs=ESlateBrushDrawType::Box;S->Margin=FMargin(Edge);return S;};
 const auto Smooth=[](float X){X=FMath::Clamp(X,0.f,1.f);return X*X*(3-2*X);};
 B.White=new FSlateColorBrush(FLinearColor::White);
 // A plate with worn, uneven edges and a little dirt in its face.
 B.Plate=Nine(Paint(256,128,[&](float U,float V,int32 x,int32 y){
  const float Edge=FMath::Min(FMath::Min(x,255-x),FMath::Min(y,127-y)),Bite=1.4f+2.6f*FMath::Max(0.f,Cloud(FVector2f(x*.09f,y*.09f),3)+.12f)*2;
  return Smooth((Edge-Bite)/1.6f+.6f)*(.93f+.16f*Cloud(FVector2f(x*.024f,y*.06f)+FVector2f(9,3),4));}),FVector2D(256,128),.12f);
 B.Frame=Nine(Paint(64,64,[&](float,float,int32 x,int32 y){const int32 E=FMath::Min(FMath::Min(x,63-x),FMath::Min(y,63-y));return E<2?.75f+.5f*FMath::PerlinNoise2D(FVector2D(x*.31,y*.31)):0.f;}),FVector2D(64,64),.25f);
 B.Glow=Nine(Paint(128,128,[&](float U,float V,int32,int32){const FVector2f D(FMath::Max(0.f,FMath::Abs(U-.5f)*2-.12f)/.88f,FMath::Max(0.f,FMath::Abs(V-.5f)*2-.12f)/.88f);return FMath::Pow(Smooth(1-D.Size()),1.7f);}),FVector2D(128,128),.44f);
 B.FadeLeft=Image(Paint(256,4,[&](float U,float,int32,int32){return Smooth(1-U);}),FVector2D(256,4));   // solid on the left
 B.FadeRight=Image(Paint(256,4,[&](float U,float,int32,int32){return Smooth(U);}),FVector2D(256,4));
 B.FadeUp=Image(Paint(4,256,[&](float,float V,int32,int32){return Smooth(V);}),FVector2D(4,256));         // solid at the bottom
 B.FadeDown=Image(Paint(4,256,[&](float,float V,int32,int32){return Smooth(1-V);}),FVector2D(4,256));
 B.Round=Image(Paint(64,64,[&](float U,float V,int32,int32){return FMath::Pow(Smooth(1-FVector2f(U-.5f,V-.5f).Size()*2),1.4f);}),FVector2D(64,64));
 B.Vignette=Image(Paint(256,256,[&](float U,float V,int32,int32){return .9f*Smooth((FVector2f((U-.5f)*1.9f,(V-.5f)*1.9f).Size()-.52f)/.85f);}),FVector2D(256,256));
 // The map: a disc, its dark rim and bright edge, markers, and the cone of the lamp.
 const auto Far=[](float U,float V){return FVector2f(U-.5f,V-.5f).Size()*2;};
 B.Disc=Image(Paint(256,256,[&](float U,float V,int32,int32){return FMath::Clamp((.99f-Far(U,V))*128,0.f,1.f);}),FVector2D(256,256));
 B.Ring=Image(Paint(512,512,[&](float U,float V,int32,int32){const float D=Far(U,V);return FMath::Max(FMath::Clamp((.036f-FMath::Abs(D-.955f))*256,0.f,1.f),D<.93f?.75f*FMath::Pow(FMath::Clamp((D-.55f)/.4f,0.f,1.f),2.2f):0.f);}),FVector2D(512,512));
 B.Hair=Image(Paint(512,512,[&](float U,float V,int32,int32){return FMath::Clamp((.0085f-FMath::Abs(Far(U,V)-.94f))*256+.5f,0.f,1.f);}),FVector2D(512,512));
 B.Dot=Image(Paint(64,64,[&](float U,float V,int32,int32){const float D=Far(U,V);return D<.62f?FMath::Clamp((.62f-D)*32+.5f,0.f,1.f):FMath::Clamp((.07f-FMath::Abs(D-.86f))*32+.5f,0.f,1.f)*.8f;}),FVector2D(64,64));
 B.Arrow=Image(Paint(64,64,[&](float U,float V,int32,int32){const float X=FMath::Abs(U-.5f)*2,Y=V;const float Side=(Y-.08f)*.82f-X,Foot=.92f-Y-(.24f*(1-FMath::Min(1.f,X/.7f)));return FMath::Clamp(FMath::Min(Side*.77f*32,Foot*64)+.5f,0.f,1.f);}),FVector2D(64,64));
 B.Cone=Image(Paint(128,128,[&](float U,float V,int32,int32){const FVector2f D(U-.5f,.5f-V);const float L=D.Size()*2,A=FMath::Abs(FMath::Atan2(D.X,FMath::Max(D.Y,1e-4f)));return D.Y<=0?0.f:Smooth((.62f-A)/.12f)*Smooth(1-L);}),FVector2D(128,128));
 // Joins end to end sideways, and thins out to nothing above and below.
 B.Smoke=Image(Paint(512,256,[&](float U,float V,int32,int32){return FMath::Pow(Smooth(.42f+1.15f*Tiled(U,V,3.4f,5)),1.6f)*FMath::Square(FMath::Sin(V*PI));}),FVector2D(512,256));
 auto Dirt=Image(Paint(256,256,[&](float U,float V,int32 x,int32 y){const float N=Tiled(U,V,7,5),S=FMath::PerlinNoise2D(FVector2D(x*.73,y*.71));return FMath::Max(0.f,N*.9f-.08f)+(S>.62f?.35f:0);}),FVector2D(256,256));Dirt->Tiling=ESlateBrushTileType::Both;Dirt->ImageSize=FVector2D(512,512);B.Grime=Dirt;
 return B;
}
const FSlateBrush* Picture(const FString& File){
 static TMap<FString,FSlateBrush*> Known;if(auto Found=Known.Find(File))return *Found;
 TArray<uint8> Bytes;UTexture2D* T=nullptr;if(FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Ward")/File)))T=FImageUtils::ImportBufferAsTexture2D(Bytes);
 UE_LOG(LogTemp,Display,TEXT("MENU image %s: %s"),*File,T?TEXT("loaded"):TEXT("unavailable"));
 if(!T)return Known.Add(File,nullptr);
 T->NeverStream=true;Kept().Emplace(T);return Known.Add(File,new FSlateImageBrush(T,FVector2D(T->GetSizeX(),T->GetSizeY())));
}
const FSlateBrush* Icon(const TCHAR* Name){
 static TMap<FString,FSlateBrush*> Known;if(auto Found=Known.Find(Name))return *Found;
 return Known.Add(Name,new FSlateVectorImageBrush(FPaths::ProjectContentDir()/TEXT("Ward/UI/Icons")/(FString(Name)+TEXT(".svg")),FVector2D(64,64),FLinearColor::White));
}
FVector2D PictureSize(const FSlateBrush* B){return B?FVector2D(B->ImageSize):FVector2D(16,9);}
float Flicker(float Seed){
 if(Calm())return 1;const double T=FPlatformTime::Seconds();const float Gate=FMath::PerlinNoise1D(float(FMath::Fmod(T,3600.)*.31+Seed*7.3));
 const float Slow=.96f+.04f*FMath::PerlinNoise1D(float(FMath::Fmod(T,3600.)*2.1+Seed));
 return Gate>.36f?Slow*FMath::Clamp(.62f+.55f*FMath::PerlinNoise1D(float(FMath::Fmod(T,3600.)*21+Seed)),.3f,1.f):Slow;
}
}
