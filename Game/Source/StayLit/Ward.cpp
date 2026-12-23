#include "Ward.h"
#include "Components/AudioComponent.h"
#include "Misc/ConfigCacheIni.h"
#include "Engine/World.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/TextureCube.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/ReverbEffect.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerState.h"
#include "ImageUtils.h"
#include "Misc/App.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "Brushes/SlateColorBrush.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "Sound/SoundWaveProcedural.h"
#include "ProceduralMeshComponent.h"
#include "PhysicsEngine/PhysicsConstraintComponent.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformApplicationMisc.h"
#include "InputCoreTypes.h"
#include "DrawDebugHelpers.h"
#include "Serialization/MemoryReader.h"
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,StayLit,"StayLit");
namespace Night {
static FVector Gen(0,0,100), Bench(-200,400,100), Exit(-1500,-1300,100), Receiver(1100,0,300);
static const TCHAR* Maps[]={TEXT(""),TEXT(""),TEXT(""),TEXT("SKYBREAK RELAY"),TEXT(""),TEXT("PINEWOOD"),TEXT("BLACKRIDGE")};
static constexpr int32 MapChoices[]={3,5,6};
static bool IsPlayableDistrict(int32 District){return District==3||District==5||District==6;}
static const TCHAR* DifficultyNames[]={TEXT("RECRUIT"),TEXT("NORMAL"),TEXT("HARDENED"),TEXT("NIGHTMARE")};
static const TCHAR* Weapons[]={TEXT("PICKAXE"),TEXT("WRENCH"),TEXT("CZ P-07"),TEXT("SHOTGUN"),TEXT("ARC REEL"),TEXT("ASSAULT RIFLE"),TEXT("BOARDS"),TEXT("TORCH"),TEXT("BARRICADE")};
template<class T> T* Part(USceneComponent* Parent,FVector Pos=FVector::ZeroVector,FName Name=NAME_None){
 T* C=NewObject<T>(Parent->GetOwner(),Name); C->SetupAttachment(Parent);C->SetRelativeLocation(Pos);C->SetMobility(EComponentMobility::Movable);C->RegisterComponent();return C;
}
static UMaterialInterface* Finish(int i, bool Blackwood=false){
 static const TCHAR* Layers[]={TEXT("Base"),TEXT("Wet"),TEXT("Glow"),TEXT("Skin"),TEXT("Road"),TEXT("Sky"),TEXT("Steel"),TEXT("Patient"),TEXT("Foundry"),TEXT("Canvas"),TEXT("Frontage"),TEXT("Oxide"),TEXT("Macadam"),TEXT("Rain"),TEXT("Drizzle"),TEXT("Pavement"),TEXT("Weapon"),TEXT("Wear"),TEXT("Stump"),TEXT("Granite"),TEXT("Ammo"),TEXT("Barrier"),TEXT("Tyre"),TEXT("Polymer"),TEXT("Slide"),TEXT("Carbine")};
 if(Blackwood){
  const TCHAR* Upgrade=(i==12||i==15)?TEXT("Asphalt"):i==2?TEXT("Glow"):i==7?TEXT("Skin"):nullptr;
  if(Upgrade)if(auto Material=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Night/Blackwood/M_%s.M_%s"),Upgrade,Upgrade),nullptr,LOAD_NoWarn))return Material;
 }
 return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Night/M_%s.M_%s"),Layers[i],Layers[i]));
}
// Tiling surfaces for built geometry; the numbered layers use atlases instead.
static UMaterialInterface* Surface(const TCHAR* Name){
 return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Night/Render/M_%s.M_%s"),Name,Name));
}
static UPointLightComponent* Bulb(USceneComponent* Parent,FVector P,FColor Color,float Radius,float Watts){
 auto L=Part<UPointLightComponent>(Parent,P);L->SetCastShadows(false);L->SetLightColor(FLinearColor::FromSRGBColor(Color));L->SetAttenuationRadius(Radius);L->SetIntensity(Watts);L->SetSourceRadius(11);return L;
}
static TArray<UStaticMesh*> BlackwoodPineMeshes(){
 TArray<UStaticMesh*> Meshes;
 for(const TCHAR Variant:{TEXT('a'),TEXT('b'),TEXT('c')}){
  const FString Path=FString::Printf(TEXT("/Game/Night/NextIteration/Pines/Pine_%c.Pine_%c"),Variant,Variant);
  if(auto Mesh=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn))Meshes.Add(Mesh);
 }
 if(Meshes.Num()!=3)Meshes.Reset();
 return Meshes;
}
static bool TownPine(const FVector& P);
static const TArray<FVector>& TownTrees();
static void BlackwoodPines(USceneComponent* Root,const TArray<UStaticMesh*>& Meshes){
 if(Meshes.Num()!=3)return;
 static const FVector Locations[]={
#include "BlackwoodPines.inl"
 };
 UHierarchicalInstancedStaticMeshComponent* Forest[3];
 for(int i=0;i<3;i++){
  Forest[i]=Part<UHierarchicalInstancedStaticMeshComponent>(Root);
  Forest[i]->SetStaticMesh(Meshes[i]);
  Forest[i]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 }
 TArray<FVector> Standing;
 for(const FVector& Tree:Locations)if(TownPine(Tree))Standing.Add(Tree);
 Standing.Append(TownTrees());
 for(int i=0;i<Standing.Num();i++){
  const auto& Tree=Standing[i];const int Variant=i%3;
  const FBox Bounds=Meshes[Variant]->GetBoundingBox();
  const double Scale=Tree.Z/Bounds.GetSize().Z;
  const FVector Pos(Tree.X,Tree.Y,-Bounds.Min.Z*Scale);
  Forest[Variant]->AddInstance(FTransform(FRotator(0,(i*137)%360,0),Pos,FVector(Scale)));
 }
 UE_LOG(LogTemp,Display,TEXT("BLACKWOOD scanned pines: %d"),Standing.Num());
}
struct FBatch {
 TArray<FVector> P,N;TArray<int32> I;TArray<FVector2D> UV;TArray<FColor> C;
 void Draw(USceneComponent* Parent,int Layer,FVector Offset=FVector::ZeroVector,int Segment=0,bool Blackwood=false,UMaterialInterface* Override=nullptr){
  if(Blackwood&&Layer==11&&Parent->GetOwner()->IsA<AField>()){
   const TCHAR* Names[]={TEXT("Original"),TEXT("forrest_ground_03"),TEXT("pine_bark"),TEXT("weathered_peeling_timber"),TEXT("weathered_planks"),TEXT("wood_planks")};
   TArray<UStaticMesh*> Meshes;
   for(const auto Name:Names){
    const FString Path=FString::Printf(TEXT("/Game/Night/NextIteration/Meshes/SM_%s.SM_%s"),Name,Name);
    if(auto Mesh=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn))Meshes.Add(Mesh);
   }
   if(Meshes.Num()==UE_ARRAY_COUNT(Names)){
    const bool HasPines=BlackwoodPineMeshes().Num()==3;
    for(auto Mesh:Meshes){if(HasPines&&Mesh->GetName()==TEXT("SM_pine_bark"))continue;auto Component=Part<UStaticMeshComponent>(Parent);Component->SetStaticMesh(Mesh);Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
    return;
   }
  }
  if(Blackwood&&Parent->GetOwner()->IsA<AField>()&&(Layer==0||Layer==6||Layer==8||Layer==11||Layer==12||Layer==16||(Layer>=18&&Layer<=22))){
   const FString Path=FString::Printf(TEXT("/Game/Night/Blackwood/Meshes/SM_Layer%02d.SM_Layer%02d"),Layer,Layer);
   if(auto Mesh=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn)){
    auto Component=Part<UStaticMeshComponent>(Parent);
    Component->SetStaticMesh(Mesh);
    Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Component->SetMaterial(0,Finish(Layer,true));
    return;
   }
  }
  for(auto& V:P)V-=Offset;
  auto M=Part<UProceduralMeshComponent>(Parent);
  M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  M->SetCastShadow(Layer!=2&&Layer!=5&&Layer!=1&&Layer!=14);
  if(Layer==5||Layer==14)M->SetVisibleInRayTracing(false);
  if(Layer==14)M->SetBoundsScale(2);
  TArray<FProcMeshTangent> Tangents;
  if(Layer!=2&&Layer!=5&&Layer!=14){ // every lit surface has a normal map
   TArray<FVector> U,V;
   U.SetNumZeroed(P.Num());V.SetNumZeroed(P.Num());
   for(int j=0;j+2<I.Num();j+=3){
    int a=I[j],b=I[j+1],d=I[j+2];
    auto p=P[b]-P[a],q=P[d]-P[a];
    auto u=UV[b]-UV[a],v=UV[d]-UV[a];
    double Den=u.X*v.Y-u.Y*v.X;
    if(FMath::Abs(Den)<1.e-10)continue;
    FVector Along=((p*v.Y-q*u.Y)/Den).GetSafeNormal();
    FVector Across=((q*u.X-p*v.X)/Den).GetSafeNormal();
    for(int k=j;k<j+3;k++){U[I[k]]+=Along;V[I[k]]+=Across;}
   }
   Tangents.Reserve(P.Num());
   for(int j=0;j<P.Num();j++){
    FVector X=U[j]-N[j]*(N[j]|U[j]);
    if(!X.Normalize()){FVector Y;N[j].FindBestAxisVectors(X,Y);}
    Tangents.Emplace(X,((N[j]^X)|V[j])<0);
   }
  }
  M->CreateMeshSection(0,P,I,N,UV,C,Tangents,false);
  M->SetMaterial(0,Override?Override:Finish(Layer,Blackwood));if(Segment)M->ComponentTags.Add(Segment==1?TEXT("Support"):Segment==2?TEXT("Magazine"):TEXT("Action"));if(Layer==7&&Offset.Z==149)M->ComponentTags.Add(TEXT("Expression"));
 }
};
static UProceduralMeshComponent* TorchFlame(USceneComponent* Root,FVector Position){
 auto Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Blackwood/M_Fire.M_Fire"),nullptr,LOAD_NoWarn);
 if(!Material)return nullptr;
 auto Fire=Part<UProceduralMeshComponent>(Root,Position+FVector(0,0,28));
 Fire->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Fire->SetCastShadow(false);
 Fire->SetVisibleInRayTracing(false);
 TArray<FVector> Vertices,Normals;
 TArray<int32> Indices;
 TArray<FVector2D> UV;
 TArray<FColor> Colors;
 for(int Layer=0;Layer<3;Layer++){
  const float Angle=Layer*PI/3;
  const FVector Side(FMath::Cos(Angle)*18,FMath::Sin(Angle)*18,0);
  const FVector Normal=FVector::CrossProduct(Side,FVector::UpVector).GetSafeNormal();
  const int Base=Vertices.Num();
  const float Height=52.f-Layer*3;
  Vertices.Append({-Side,Side,-Side+FVector(0,0,Height),Side+FVector(0,0,Height)});
  Normals.Append({Normal,Normal,Normal,Normal});
  UV.Append({FVector2D(0,1),FVector2D(1,1),FVector2D(0,0),FVector2D(1,0)});
  Colors.Append({FColor::White,FColor::White,FColor::White,FColor::White});
  Indices.Append({Base,Base+1,Base+2,Base+2,Base+1,Base+3});
 }
 Fire->CreateMeshSection(0,Vertices,Indices,Normals,UV,Colors,TArray<FProcMeshTangent>(),false);
 Fire->SetMaterial(0,Material);
 return Fire;
}
static void Drizzle(USceneComponent* Root){
 FRandomStream R(74159);
 FBatch Rain;
 for(int i=0;i<13900;i++){
  FVector Center(R.FRandRange(-1920,1920),R.FRandRange(-1920,1920),454);
  float Half=R.FRandRange(5,14);
  FVector Line=FVector(-.14,-.061,1)*Half;
  FVector Width=i%2?FVector(.22,0,0):FVector(0,.22,0);
  FColor Col(R.RandRange(0,255),R.RandRange(0,255),R.RandRange(47,245));
  int Id=Rain.P.Num();
  for(int K=0;K<4;K++){
   int U=K&1,V=K>>1;
   Rain.P.Add(Center+Width*(2*U-1)+Line*(2*V-1));Rain.UV.Add(FVector2D(U,V));
   Rain.N.Add(FVector::UpVector);Rain.C.Add(Col);
  }
  Rain.I.Append({Id,Id+1,Id+2,Id+2,Id+1,Id+3});
 }
 for(int i=0;i<2250;i++){
  FVector Center(R.FRandRange(-1580,1580),R.FRandRange(-1580,1580),.86);
  FColor Col(R.RandRange(0,255),R.RandRange(0,255),0);
  float Radius=R.FRandRange(4,11);
  for(int k=0;k<=9;k++){
   double A=k*2*PI/9;
   int j=Rain.P.Num();
   Rain.P.Add(Center);Rain.P.Add(Center+FVector(FMath::Cos(A),FMath::Sin(A),0)*Radius);
   Rain.UV.Add(FVector2D(0,0));Rain.UV.Add(FVector2D(0,1));
   for(int n=0;n<2;n++){Rain.N.Add(FVector::UpVector);Rain.C.Add(Col);}
   if(k)Rain.I.Append({j-2,j-1,j+1});
  }
 }
 Rain.Draw(Root,14);
}
// Screen-space contact shadows seat small objects that shadow maps are too coarse for.
static void ContactShadow(ULightComponent* Light,float Centimetres){
 if(Light->ContactShadowLengthInWS&&FMath::IsNearlyEqual(Light->ContactShadowLength,Centimetres))return;
 Light->ContactShadowLengthInWS=true;Light->ContactShadowLength=Centimetres;Light->MarkRenderStateDirty();
}
// Lighting levels can be tried from the command line in test runs.
static float Tune(const TCHAR* Key,float Value){
 if(FParse::Param(FCommandLine::Get(),TEXT("LitTest")))FParse::Value(FCommandLine::Get(),Key,Value);
 return Value;
}
static void Sky(USceneComponent* Parent,int Map){
 FBatch B;
 for(int y=0;y<=32;y++)for(int x=0;x<=64;x++){
  float u=x/64.f,v=y/32.f,a=u*2*PI,h=(.5f-v)*PI;
  FVector n(FMath::Cos(a)*FMath::Cos(h),FMath::Sin(a)*FMath::Cos(h),FMath::Sin(h));
  B.P.Add(n*90000);B.N.Add(-n);B.C.Add(FColor::White);B.UV.Add(FVector2D(u,v));
  if(x&&y){int j=y*65+x;B.I.Append({j-66,j-65,j,j-66,j,j-1});}
 }
 const bool Blackwood=Map==6;
 // One night HDRI drives everything: the visible sky, image-based light, reflections and
 // the colour of the distance. The angle puts its moon where the moonlight comes from.
 constexpr float SkyAngle=209.2f;
 auto Night=LoadObject<UTextureCube>(nullptr,TEXT("/Game/Night/Render/T_night.T_night"));
 auto Dome=UMaterialInstanceDynamic::Create(Finish(5),Parent);
 Dome->SetScalarParameterValue(TEXT("Angle"),SkyAngle);
 Dome->SetScalarParameterValue(TEXT("Level"),Tune(TEXT("SkyLevel="),Blackwood?.40f:.66f));
 B.Draw(Parent,5,FVector::ZeroVector,0,false,Dome);
 auto Moon=Part<UDirectionalLightComponent>(Parent);
 Moon->SetRelativeRotation(FRotator(-31,142,0));Moon->SetIntensity(Blackwood?1.7f:3.2f);Moon->SetLightColor(Blackwood?FLinearColor(.47,.62,1):FLinearColor(.52,.71,1));Moon->SetLightSourceAngle(Blackwood?1.35f:2.4f);ContactShadow(Moon,28);
 if(Blackwood){
  // Moonlight scattered by low cloud keeps the shaded side of every street readable.
  auto Scatter=Part<UDirectionalLightComponent>(Parent);
  Scatter->SetRelativeRotation(FRotator(-48,-52,0));Scatter->SetIntensity(.42f);Scatter->SetLightColor(FLinearColor(.40,.55,1));
  Scatter->SetCastShadows(false);Scatter->SetSpecularScale(.15f);Scatter->SetVolumetricScatteringIntensity(0);Scatter->SetForwardShadingPriority(-1);
 }
 auto Fog=Part<UExponentialHeightFogComponent>(Parent);
 Fog->SetFogDensity(.041f);Fog->SetFogHeightFalloff(.36f);Fog->SetVolumetricFog(true);Fog->SetVolumetricFogDistance(8200);Fog->SetVolumetricFogScatteringDistribution(.48f);Fog->SetStartDistance(440);Fog->SetFogInscatteringColor(FLinearColor(.075,.122,.215));
 if(Blackwood){
  Fog->SetFogDensity(.062f);
  Fog->SetFogHeightFalloff(.22f);
  Fog->SetStartDistance(100);
  Fog->SetVolumetricFogDistance(8500);
  Fog->SetVolumetricFogScatteringDistribution(.63f);
  Fog->SetVolumetricFogAlbedo(FColor(185,203,221));
  Fog->SetVolumetricFogExtinctionScale(1.2f);
  Fog->SetFogInscatteringColor(FLinearColor(.025,.043,.069));
 }
 // Distance takes its colour from the HDRI, so far streets sink into the sky behind them.
 // A second, low layer lies as mist along the ground.
 Fog->SetInscatteringColorCubemap(Night);Fog->SetInscatteringColorCubemapAngle(SkyAngle);
 Fog->SetInscatteringTextureTint(FLinearColor(.80,.92,1)*Tune(TEXT("FogLevel="),Blackwood?.35f:.85f));
 Fog->SetFullyDirectionalInscatteringColorDistance(24000);Fog->SetNonDirectionalInscatteringColorDistance(1500);
 Fog->SetSecondFogHeightFalloff(2);Fog->SetSecondFogDensity(Tune(TEXT("MistLevel="),.02f));
 for(int side:{-1,1})for(int j=0;j<3;j++){
  auto L=Part<USpotLightComponent>(Parent,FVector(-900+900*j,side*1280,724));
  L->SetRelativeRotation(FRotator(-53,-90*side,0));
  L->SetLightColor((j+side)%2?FLinearColor(1,.47,.19):FLinearColor(.53,.8,1));
  L->SetAttenuationRadius(1620);L->SetInnerConeAngle(18);L->SetOuterConeAngle(41);
  L->SetIntensity(Blackwood?8200:12800);L->SetVolumetricScatteringIntensity(Blackwood?1.8:2.6);L->SetSourceRadius(Blackwood?24:16);L->SetCastShadows(j==1);if(j==1)ContactShadow(L,20);
 }
 auto Fill=Part<USkyLightComponent>(Parent);
 Fill->SourceType=SLS_SpecifiedCubemap;Fill->CubemapResolution=256;Fill->SourceCubemapAngle=SkyAngle;
 Fill->SetIntensity(Tune(TEXT("SkyFill="),Blackwood?.62f:1.f));Fill->SetCubemap(Night);Fill->RecaptureSky();
}
static void Read(const FString& Name,USceneComponent* Root,TArray<TObjectPtr<USceneComponent>>* Joints=nullptr){
 TArray<uint8> Bytes;
 if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Ward")/(Name+TEXT(".bin"))))){UE_LOG(LogTemp,Error,TEXT("Missing district geometry %s"),*Name);return;}
 FMemoryReader R(Bytes);
 auto Num=[&](){int32 i;R<<i;return i;};
 auto Real=[&](){float f;R<<f;return f;};
 auto Vec=[&](){float x=Real(),y=Real(),z=Real();return FVector(x,y,z);};
 auto Color=[&](){uint8 c[4];R.Serialize(c,4);return FColor(c[0],c[1],c[2],255);};
 const auto Field=Root->GetWorld()->GetGameState<AField>();
 const bool Blackwood=Name==TEXT("Map6")||(Name.StartsWith(TEXT("Dead"))&&Field&&Field->District==6);
 const auto PineMeshes=Name==TEXT("Map6")?BlackwoodPineMeshes():TArray<UStaticMesh*>{};
 TMap<int32,FBatch> Sections;
 FVector Anchors[12]={};
 if(Joints){Joints->SetNum(11);(*Joints)[0]=Root;}
 int NumLights=0,BoxId=0;
 while(!R.AtEnd()){
  int Op=Num();if(!Op)break;
  if(Op==1){
   int L=Num(),Bone=Num();auto Tint=Color();int Count=Num();
   if(PineMeshes.Num()==3&&L==9&&Count==4){
    const int64 Start=R.Tell();const FVector First=Vec();R.Seek(Start);const uint32 RGB=(Tint.R<<16)|(Tint.G<<8)|Tint.B;const bool Outer=FMath::Abs(First.X)>4000&&(RGB==0x344b33||RGB==0x40583c||RGB==0x52623c);const bool Inner=FMath::Abs(First.X)<4000&&(RGB==0x26432b||RGB==0x35573c||RGB==0x42562d||RGB==0x465c36||RGB==0x355933||RGB==0x587038||RGB==0x4f683e||RGB==0x304729||RGB==0x345332||RGB==0x293f29);if(Outer||Inner){R.Seek(Start+Count*32);const int32 IndexCount=Num();R.Seek(R.Tell()+IndexCount*4);continue;}
   }
   auto& B=Sections.FindOrAdd(32*Bone+L);int Start=B.P.Num();
   for(int j=0;j<Count;j++){
    B.P.Add(Vec());B.N.Add(Vec());float u=Real(),v=Real();B.UV.Emplace(u,v);B.C.Add(Tint);
   }
   int IndexCount=Num();for(int j=0;j<IndexCount;j+=3){
    int A=Num(),D=Num(),E=Num();
    if(A==D||D==E||A==E)continue;
    if(FVector::DotProduct(FVector::CrossProduct(B.P[Start+D]-B.P[Start+A],B.P[Start+E]-B.P[Start+A]),B.N[Start+A])>0)Swap(D,E);
    B.I.Append({Start+A,Start+D,Start+E});
   }
  }else if(Op==2){
   auto P=Vec(),Size=Vec().GetAbs();
   const float Rotation=Real();const int Role=Num();
   if(Name==TEXT("Map6")&&Role==0&&FMath::IsNearlyEqual(Size.Z,360.)&&Size.X<100&&Size.Y<100&&!TownPine(P))continue;
   auto Box=Part<UBoxComponent>(Root,P,FName(*FString::Printf(TEXT("Terrain_%d"),BoxId++)));Box->SetNetAddressable();Box->SetBoxExtent(Size*.5);Box->SetRelativeRotation(FRotator(0,Rotation,0));
   Box->SetCollisionProfileName(TEXT("BlockAll"));Box->SetGenerateOverlapEvents(false);
   if(Role)Box->ComponentTags.Add(FName(*FString::FromInt(Role)));
  }else if(Op==3){
   auto P=Vec();auto C=Color();float Rad=Real(),W=Real();
   if(NumLights++<48){
    auto Light=Bulb(Root,P,C,Rad,W*(Blackwood?350:510));
    if(Blackwood){
     Light->SetSourceRadius(18);
     Light->SetVolumetricScatteringIntensity(.85f);
     Light->SetCastShadows(NumLights<=2);
    }
   }
  }else if(Op==4){
   auto P=Vec();auto C=Color();float Sz=Real();int Len=Num();TArray<char> Str;Str.SetNumZeroed(Len+1);R.Serialize(Str.GetData(),Len);
   auto Label=Part<UTextRenderComponent>(Root,P);
   Label->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);Label->SetVerticalAlignment(EVerticalTextAligment::EVRTA_TextCenter);
   Label->SetRelativeRotation(FRotator(0,P.X<-1100?0:180,0));Label->SetWorldSize(Sz);Label->SetTextRenderColor(C);Label->SetText(FText::FromString(UTF8_TO_TCHAR(Str.GetData())));
  }else if(Op==5){
   int j=Num();Anchors[j]=Vec();
   static const int parent[]={0,0,1,0,3,1,5,0,7,1,9};
   if(Joints)(*Joints)[j]=Part<USceneComponent>((*Joints)[parent[j]],Anchors[j]-Anchors[parent[j]]);
  }else break;
 }
 if(PineMeshes.Num()==3)BlackwoodPines(Root,PineMeshes);
 for(auto& Pair:Sections){
  int j=Pair.Key/32;Pair.Value.Draw(Joints?(*Joints)[j].Get():Root,Pair.Key%32,Anchors[j],Joints?0:j,Blackwood);
 }
}
static UStaticMeshComponent* Block(USceneComponent* Root,FVector Pos,FVector Size,FLinearColor Col){
 auto M=Part<UStaticMeshComponent>(Root,Pos);
 M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
 M->SetRelativeScale3D(Size*.01);M->SetCollisionProfileName(TEXT("BlockAll"));
 if(auto D=M->CreateDynamicMaterialInstance(0))D->SetVectorParameterValue(TEXT("Color"),Col);
 return M;
}
// The engine cube has a checkerboard material, so give built items real wood or steel.
static UStaticMeshComponent* Built(UStaticMeshComponent* M,bool Steel=false){
 UMaterialInterface* Look=Steel?Surface(TEXT("Metal")):LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/NextIteration/M_weathered_planks.M_weathered_planks"),nullptr,LOAD_NoWarn);
 if(Look)M->SetMaterial(0,Look);
 return M;
}
// Torch, planks or barricade as carried in the hand.
static void HeldItem(USceneComponent* Root,int32 Tool,FVector At){
 TArray<UPrimitiveComponent*> Made;
 if(Tool==7){
  Made.Add(Built(Block(Root,At+FVector(0,0,-4),FVector(4,4,38),FLinearColor::White)));
  Made.Add(Built(Block(Root,At+FVector(0,0,14),FVector(6,6,7),FLinearColor::White),true));
  if(auto Fire=TorchFlame(Root,At)){Fire->SetRelativeLocation(At+FVector(0,0,15));Fire->SetRelativeScale3D(FVector(.36f));Made.Add(Fire);}
 }else for(int32 i=0;i<3;i++){
  auto Plank=Built(Block(Root,At+FVector(3.f*i,1.5f*i,-7+7.f*i),FVector(3,38,6),FLinearColor::White),Tool==8&&i==1);
  Plank->SetRelativeRotation(FRotator(0,18+4*i,3*i-3));Made.Add(Plank);
 }
 for(auto M:Made)M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
#include "BlackridgeTown.inl"
#include "DistrictDetail.inl"

static USoundBase* CombatRecording(const FString& Name){
 return LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/CombatAudio/%s.%s"),*Name,*Name),nullptr,LOAD_NoWarn);
}
static USoundWaveProcedural* CreateAtmosphere(UObject* Owner,int Mode){
 const int Rate=22050;
 const float Duration=Mode==2?.22f:Mode>=3?1.2f:16.f;
 const int Count=FMath::RoundToInt(Rate*Duration);
 TArray<int16> PCM;PCM.SetNumUninitialized(Count);
 FRandomStream Rand(1853+Mode);float Wind=0,Low=0;
 for(int i=0;i<Count;i++){
  const float T=float(i)/Rate,White=Rand.FRandRange(-1,1);
  Wind=.996f*Wind+.004f*White;Low=.94f*Low+.06f*White;
  const float Edge=FMath::Min(1.f,FMath::Min(T,Duration-T)*8);
  float V;
  if(Mode>=3){float Pitch=Mode==7?37.f:Mode==4?102.f:58.f+Mode*4;float Env=Mode>=8?FMath::Exp(-T*5.f)*FMath::Min(1.f,T*35):FMath::Sin(PI*T/Duration);V=Env*(Low*.6f+Wind*.9f+FMath::Sin(2*PI*Pitch*T+3*FMath::Sin(28*T))*.21f+FMath::Sin(2*PI*Pitch*2.03f*T)*.12f)*Edge;}else if(Mode==2){V=(Low*.75f+White*.12f+FMath::Sin(2*PI*78*T)*.26f)*FMath::Exp(-T*21)*Edge;}
  else{
   const float Chord[]={55.f,65.406f,73.416f,58.27f};
   const float Root=Chord[FMath::Min(3,int(T/4))];
   const float Cross=FMath::Min(1.f,FMath::Min(FMath::Fmod(T,4.f),4.f-FMath::Fmod(T,4.f))*2);
   const float Pulse=FMath::Exp(-FMath::Fmod(T,Mode==1?.53f:1.3f)*7);
   float Drone=FMath::Sin(2*PI*Root*T)*.13f+FMath::Sin(2*PI*Root*1.5f*T)*.068f+FMath::Sin(2*PI*(Root*2.01f)*T)*.043f;
   V=(Wind*1.7f+Low*.14f+Drone*Cross+(Mode==1?.15f:.037f)*Pulse*FMath::Sin(2*PI*42*T))*Edge;
  }
  PCM[i]=int16(FMath::Clamp(V,-.98f,.98f)*32767);
 }
 auto Wave=NewObject<USoundWaveProcedural>(Owner);
 Wave->SetSampleRate(Rate);Wave->NumChannels=1;Wave->Duration=Duration;Wave->bLooping=false;
 Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16));
 return Wave;
}
static USoundBase* BlackwoodSound(const FString& Name){
 return LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/Blackwood/Audio/%s.%s"),*Name,*Name),nullptr,LOAD_NoWarn);
}
static FString BlackwoodFootstep(FVector Position,int Variant){
 const float X=Position.X,Y=Position.Y;
 const bool Outer=FMath::Max(FMath::Abs(X),FMath::Abs(Y))>=4000;
 const bool Road=Outer?(FMath::Abs(X+400)<1000||FMath::Abs(Y+400)<1000):FMath::Abs(Y)<300;
 const TCHAR* Surface=Road?TEXT("Concrete"):TEXT("Ground");
 for(int Side:{-1,1}){
  const FVector2D Cabins[]={{Side*634.,Side*1010.},{-Side*2240.,Side*1260.},{Side*1720.,Side*2670.}};
  for(const auto& Cabin:Cabins)if(FMath::Abs(X-Cabin.X)<449&&FMath::Abs(Y-Cabin.Y)<335)Surface=TEXT("Wood");
 }
 if(Road){
  const FVector2D P(X/165,Y/165);
  const FVector2D Cell(FMath::FloorToFloat(P.X),FMath::FloorToFloat(P.Y));
  const FVector2D F=P-Cell;
  const FVector2D Blend(F.X*F.X*(3-2*F.X),F.Y*F.Y*(3-2*F.Y));
  auto Hash=[](FVector2D V){
   float Value=FMath::Sin(FVector2D::DotProduct(V,FVector2D(127.1,311.7)))*43758.5453f;
   return Value-FMath::FloorToFloat(Value);
  };
  const float Wet=FMath::Lerp(FMath::Lerp(Hash(Cell),Hash(Cell+FVector2D(1,0)),Blend.X),FMath::Lerp(Hash(Cell+FVector2D(0,1)),Hash(Cell+FVector2D(1,1)),Blend.X),Blend.Y);
  if(!Outer&&FMath::Abs(FMath::Abs(Y)-287)<18&&FMath::Abs(X-FMath::RoundToFloat(X/728)*728)<36)Surface=TEXT("Metal");
  if(Wet>.66f&&FCString::Strcmp(Surface,TEXT("Metal"))!=0)return TEXT("StepWater");
 }
 return FString::Printf(TEXT("Step%s%d"),Surface,Variant%2);
}
static float RecordingPitch(UObject* Owner,float Min,float Max){
 FRandomStream Cosmetic(Owner->GetUniqueID()^FMath::FloorToInt(Owner->GetWorld()->GetTimeSeconds()*1000.f));
 return Cosmetic.FRandRange(Min,Max);
}
static void PresentationCVar(const TCHAR* Name,float Value){
 if(auto Var=IConsoleManager::Get().FindConsoleVariable(Name))
  if(!FMath::IsNearlyEqual(Var->GetFloat(),Value))Var->Set(Value,ECVF_SetByGameOverride);
}
static USoundAttenuation* SpatialAttenuation(UObject* WorldOwner,bool Weapon=false){
 auto Settings=NewObject<USoundAttenuation>(WorldOwner);
 auto& A=Settings->Attenuation;
 A.bAttenuate=true;
 A.bSpatialize=true;
 A.AttenuationShapeExtents=FVector(Weapon?350:180,0,0);
 A.FalloffDistance=Weapon?9000:4200;
 A.bEnableOcclusion=true;
 A.OcclusionTraceChannel=ECC_Visibility;
 A.OcclusionLowPassFilterFrequency=1200;
 A.OcclusionVolumeAttenuation=Weapon?.54f:.38f;
 A.OcclusionInterpolationTime=.14f;
 A.bEnableReverbSend=true;
 A.ReverbWetLevelMin=.12f;A.ReverbWetLevelMax=.48f;
 A.ReverbDistanceMin=120;A.ReverbDistanceMax=2400;
 return Settings;
}
static void FinishProceduralOneShot(UObject* WorldOwner,UAudioComponent* Component,USoundBase* Wave,float Pitch){
 if(!IsValid(Component)||!Wave->IsA<USoundWaveProcedural>())return;
 // A procedural source generates silence on underrun, so stop its playback
 // explicitly after the recorded sample has drained. Never retain dead voices.
 TWeakObjectPtr<UAudioComponent> Weak(Component);
 FTimerHandle Handle;
 WorldOwner->GetWorld()->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateLambda([Weak](){
  if(auto Playing=Weak.Get())Playing->Stop();
 }),Wave->GetDuration()/FMath::Max(.1f,Pitch)+.08f,false);
}
static void PlaySpatialCombat(UObject* Owner,USoundBase* Wave,FVector Point,float Volume,float Pitch,bool Weapon=false){
 if(!Wave)return;
 auto Component=UGameplayStatics::SpawnSoundAtLocation(Owner,Wave,Point,FRotator::ZeroRotator,Volume,Pitch,0,SpatialAttenuation(Owner,Weapon));
 FinishProceduralOneShot(Owner,Component,Wave,Pitch);
}
static void PlayStep(UObject* Owner,USoundBase* Wave,float Volume){
 if(!Wave)return;
 auto Component=UGameplayStatics::SpawnSound2D(Owner,Wave,Volume);
 FinishProceduralOneShot(Owner,Component,Wave,1.f);
}static void Sound(UObject* Obj,FString N,FVector Pos){
 const TCHAR* Weapon=N==TEXT("report0")?TEXT("Pistol"):N==TEXT("report1")?TEXT("Shotgun"):N==TEXT("report3")?TEXT("Rifle"):nullptr;
 USoundBase* SoundWave=nullptr;
 const float Pitch=RecordingPitch(Obj,.94f,1.06f);
 if(Weapon){
  SoundWave=CombatRecording(FString::Printf(TEXT("Shot%s%d"),Weapon,FMath::RandRange(0,2)));
  if(!SoundWave)SoundWave=BlackwoodSound(Weapon);
 }
 if(!SoundWave)SoundWave=LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/%s.%s"),*N,*N));
 if(SoundWave){
  const float Volume=N==TEXT("report1")?.86f:N==TEXT("report3")?.71f:.78f;
  auto PC=Obj->GetWorld()->GetFirstPlayerController();
  auto Local=PC?PC->GetPawn():nullptr;
  if(Weapon&&Local&&FVector::DistSquared(Local->GetActorLocation(),Pos)<FMath::Square(220.f))
   UGameplayStatics::PlaySound2D(Obj,SoundWave,Volume,Pitch);
  else PlaySpatialCombat(Obj,SoundWave,Pos,Volume,Pitch,true);
 }
}
}
using namespace Night;
ALitMode::ALitMode(){DefaultPawnClass=ARunner::StaticClass();GameStateClass=AField::StaticClass();HUDClass=ALitHUD::StaticClass();}
void ALitMode::PreLogin(const FString& O,const FString& A,const FUniqueNetIdRepl& U,FString& E){
 Super::PreLogin(O,A,U,E);if(GetNumPlayers()>=2||(!A.IsEmpty()&&!A.StartsWith(TEXT("127.0.0.1"))))E=TEXT("Private room");
}
void ALitMode::RestartPlayer(AController* Player){
 RestartPlayerAtTransform(Player,FTransform(FRotator::ZeroRotator,FVector(-800,GetNumPlayers()>1?162:0,99)));if(auto S=GetWorld()->GetGameState<AField>())if(S->District<0)if(auto R=Cast<ARunner>(Player->GetPawn()))R->GetCharacterMovement()->DisableMovement();
}
AField::AField(){
 PrimaryActorTick.bCanEverTick=true;
 SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Scene")));
}
void AField::BeginPlay(){
 Super::BeginPlay();
 if(HasAuthority()){
  int Which=-1;
  if(GetWorld()->URL.HasOption(TEXT("arena")))Which=FCString::Atoi(GetWorld()->URL.GetOption(TEXT("arena="),TEXT("0")));
  FParse::Value(FCommandLine::Get(),TEXT("Arena="),Which);
  if(Which>=0){Marathon=GetWorld()->URL.HasOption(TEXT("endless"))||FParse::Param(FCommandLine::Get(),TEXT("TestEndless"));BeginNight(Which);}
 }
}
void AField::BeginNight(int Which){District=IsPlayableDistrict(Which)?Which:6;Marathon=Marathon||District==6;Clock=45;OnDistrict();if(HasAuthority()){int I=0;for(TActorIterator<ARunner> P(GetWorld());P;++P){P->SetActorLocation(FVector(-800,162*I++,100),false,nullptr,ETeleportType::TeleportPhysics);P->GetCharacterMovement()->SetMovementMode(MOVE_Walking);}}ForceNetUpdate();}
void AField::OnDistrict(){
 if(District<0||Constructed==District)return;
 Constructed=District;SetActorHiddenInGame(false);
 Read(FString::Printf(TEXT("Map%d"),District),RootComponent);
 DressDistrict(this);Sky(RootComponent,District);Drizzle(RootComponent);
 if(District==6){TArray<UProceduralMeshComponent*> Meshes;GetComponents(Meshes);for(auto Mesh:Meshes)if(Mesh->BoundsScale==2)Rainfall=Mesh;}
 UE_LOG(LogTemp,Display,TEXT("STAY LIT arena %d loaded"),District);
}
void AField::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps)const{
 Super::GetLifetimeReplicatedProps(OutLifetimeProps);
 DOREPLIFETIME(AField,District);DOREPLIFETIME(AField,HordeRemaining);DOREPLIFETIME(AField,Marathon);DOREPLIFETIME(AField,FriendlyFire);DOREPLIFETIME(AField,Difficulty);DOREPLIFETIME(AField,Points);DOREPLIFETIME(AField,Combo);DOREPLIFETIME(AField,Bonus);DOREPLIFETIME(AField,Wave);DOREPLIFETIME(AField,Clock);
 DOREPLIFETIME(AField,Phase);DOREPLIFETIME(AField,HP);DOREPLIFETIME(AField,Grid);
 DOREPLIFETIME(AField,Kills);DOREPLIFETIME(AField,Scrap);DOREPLIFETIME(AField,Boards);
 DOREPLIFETIME(AField,Torches);DOREPLIFETIME(AField,Pulse);DOREPLIFETIME(AField,Powered);DOREPLIFETIME(AField,Parts);
}
// Where the next torch should go to carry the line from the generator to the receiver.
static FVector TorchSpot(const AField* S){
 TArray<FVector> Line;Line.Add(Gen+FVector(0,0,109));FVector End=Line[0];
 for(int32 j=0;j<Line.Num();j++){
  if(FVector::Dist(Line[j],Receiver)<FVector::Dist(End,Receiver))End=Line[j];
  for(const auto& Item:S->Parts)if(Item.Kind==7&&!Line.Contains(Item.Point)&&FVector::Dist(Line[j],Item.Point)<=600)Line.Add(Item.Point);
 }
 FVector Spot=End+(Receiver-End).GetSafeNormal2D()*FMath::Min(420.,FVector::Dist2D(End,Receiver));
 FHitResult Ground;Spot.Z=Gen.Z+130;
 if(S->GetWorld()->LineTraceSingleByChannel(Ground,Spot,Spot-FVector(0,0,700),ECC_Visibility))Spot.Z=Ground.ImpactPoint.Z;else Spot.Z=Gen.Z-100;
 return Spot;
}
void AField::BuildParts(){
 for(auto C:Extras)if(C.IsValid())C->DestroyComponent();
 Extras.Reset();
 for(auto& B:Parts){
  if(B.Kind==7){
   auto Lamp=Bulb(RootComponent,B.Point,FColor(255,170,63),610,3900);
   if(District==6){Lamp->ComponentTags.Add(TEXT("BlackwoodTorch"));Lamp->SetVolumetricScatteringIntensity(1.7f);Lamp->SetSourceRadius(12);}
   if(auto Fire=TorchFlame(RootComponent,B.Point))Extras.Add(Fire);
   Extras.Add(Lamp);auto Stick=Block(RootComponent,B.Point,FVector(15,15,69),FLinearColor(.98,.61,.18));Built(Stick);Stick->ComponentTags.Add(TEXT("Torch"));Extras.Add(Stick);
  }else{
   auto M=Block(RootComponent,B.Point,FVector(98,98,98),B.Kind==8?FLinearColor(.32,.32,.24):FLinearColor(.39,.18,.074));Built(M,B.Kind==8);
   M->ComponentTags.Add(TEXT("Board"));Extras.Add(M);
  }
 }
}
void AField::Network(){
 Lights.Reset();Lights.Add(Gen+FVector(0,0,109));
 Powered=false;
 // Light starts inside the generator or a torch, so those must not block it. Walls, boards
 // and buildings do. Survivors and infected walking through do not.
 if(GridHousingDistrict!=District){
  GridHousingDistrict=District;GridHousing.Reset();
  TInlineComponentArray<UPrimitiveComponent*> All(this);
  for(auto C:All)if(C->ComponentHasTag(TEXT("1"))||C->Bounds.GetBox().IsInsideOrOn(Gen+FVector(0,0,109)))GridHousing.Add(C);
 }
 FCollisionQueryParams Clear(SCENE_QUERY_STAT(TorchLine),false);
 for(auto& C:GridHousing)if(C.IsValid())Clear.AddIgnoredComponent(C.Get());
 for(auto& C:Extras)if(auto Item=Cast<UPrimitiveComponent>(C.Get()))if(Item->ComponentHasTag(TEXT("Torch")))Clear.AddIgnoredComponent(Item);
 for(int j=0;j<Lights.Num();j++){
  FVector A=Lights[j];
  for(const auto& PartData:Parts){
   if(PartData.Kind!=7||Lights.Contains(PartData.Point)||FVector::Dist(A,PartData.Point)>600)continue;
   FHitResult H;
   if(!GetWorld()->LineTraceSingleByObjectType(H,A,PartData.Point,FCollisionObjectQueryParams(ECC_WorldStatic),Clear)||FVector::Dist(H.ImpactPoint,PartData.Point)<40)Lights.Add(PartData.Point);
   else if(FParse::Param(FCommandLine::Get(),TEXT("LitGuideTest")))UE_LOG(LogTemp,Display,TEXT("GUIDE blocked by %s at %s from %s to %s"),*GetNameSafe(H.GetComponent()),*H.ImpactPoint.ToCompactString(),*A.ToCompactString(),*PartData.Point.ToCompactString());
  }
  if(FVector::Dist(A,Receiver)<600)Powered=true;
 }
 // A linked line fires by itself once infected come close, then recharges.
 if(!Powered&&Parts.Num()&&FParse::Param(FCommandLine::Get(),TEXT("LitGuideTest"))){
  FString Where;for(auto& A:Lights)Where+=A.ToCompactString()+TEXT(" ");for(auto& Item:Parts)Where+=FString::Printf(TEXT("/ kind %d %s "),Item.Kind,*Item.Point.ToCompactString());
  UE_LOG(LogTemp,Display,TEXT("GUIDE unlinked: lit %s receiver %s"),*Where,*Receiver.ToCompactString());
 }
 if(Powered&&Pulse<=0&&(Phase==1||Phase==2)){
  int32 Burned=0;
  for(TActorIterator<AHollow> It(GetWorld());It;++It){
   if(It->Health<=0)continue;
   for(FVector A:Lights)if(FVector::Dist(A,It->GetActorLocation())<770){It->Hit(88,(It->GetActorLocation()-A).GetSafeNormal());Burned++;break;}
  }
  if(Burned){Pulse=25;Impact(Gen,Receiver,7);UE_LOG(LogTemp,Display,TEXT("TORCH blast hit %d"),Burned);}
 }
}
void AField::Impact_Implementation(FVector_NetQuantize A,FVector_NetQuantize B,int32 W){
 if(GetNetMode()==NM_DedicatedServer)return;
 if(W>=2&&W<=5){
  Sound(this,FString::Printf(TEXT("report%d"),W-2),A);
  if(!Flash){Flash=Bulb(RootComponent,A,FColor::White,1500,1);Flash->SetCastShadows(true);Flash->SetSourceRadius(4);}
  Flash->SetWorldLocation(A);Flash->SetLightColor(W==4?FLinearColor(.1,.75,1):FLinearColor(1,.56,.24));
  Flash->SetIntensity(W==3?42000:W==5?21000:24000);FlashTime=.045f;
 }
 if(W==4||W==7)DrawDebugLine(GetWorld(),A,B,FColor::Cyan,false,W==7?.6f:.064f,0,W==7?5.f:.81f);
 else{const FVector Way=B-A;DrawDebugLine(GetWorld(),A+Way*.3,A+Way*.82,FColor(255,178,96),false,.02f,0,.3f);}
}
void AField::Next(){
 if(!HasAuthority()||Phase!=0||(!Marathon&&Wave>=5))return;
 Wave++;Clock=94;Phase=1;Reinforce=0;Seed=0;RoundPoll=0;HordeRemaining=HordeTarget();
}
void AField::Tick(float D){
 Super::Tick(D);
 if(District<0||Phase>=3){
  ScorePhase=-1;
  if(IsValid(ScoreMusic))ScoreMusic->Stop();
  if(IsValid(Ambience))Ambience->Stop();
  if(IsValid(BackgroundAmbience))BackgroundAmbience->Stop();
  if(GetNetMode()!=NM_DedicatedServer&&District<0){
   if(!IsValid(MenuMusic)||!MenuMusic->IsPlaying()){
    if(auto Theme=CombatRecording(TEXT("MenuTheme")))MenuMusic=UGameplayStatics::SpawnSound2D(this,Theme,.6f);
   }
   if(auto PC=GetWorld()->GetFirstPlayerController())if(auto P=Cast<ARunner>(PC->GetPawn()))
    if(IsValid(MenuMusic))MenuMusic->SetVolumeMultiplier(P->MusicLevel*.011f);
  }
  return;
 }
 if(IsValid(MenuMusic)){MenuMusic->Stop();MenuMusic=nullptr;}
 if(GetNetMode()!=NM_DedicatedServer){
  if(District==6&&(!IsValid(BackgroundAmbience)||!BackgroundAmbience->IsPlaying())){
   if(auto Bed=BlackwoodSound(TEXT("Ambience")))BackgroundAmbience=UGameplayStatics::SpawnSound2D(this,Bed,.18f);
  }
  if(District==6&&IsValid(BackgroundAmbience))if(auto PC=GetWorld()->GetFirstPlayerController())if(auto P=Cast<ARunner>(PC->GetPawn()))BackgroundAmbience->SetVolumeMultiplier(P->MusicLevel*.003f);
  int Mode=Phase==1?1:0;
  if((ScoreTimer-=D)<=0||ScorePhase!=Mode){
   if(IsValid(ScoreMusic))ScoreMusic->FadeOut(.5f,0);
   ScorePhase=Mode;ScoreTimer=15.5f;
   ScoreMusic=UGameplayStatics::SpawnSound2D(this,CreateAtmosphere(this,Mode),.25f);
  }
  if(auto PC=GetWorld()->GetFirstPlayerController())if(auto P=Cast<ARunner>(PC->GetPawn()))if(IsValid(ScoreMusic))ScoreMusic->SetVolumeMultiplier(P->MusicLevel*.006f);
 }
 // Rain follows the local survivor across the county and stops under a roof.
 if(District==6&&Rainfall.IsValid())if(auto PC=GetWorld()->GetFirstPlayerController())if(auto Pawn=PC->GetPawn()){
  const FVector At=Pawn->GetActorLocation();
  const bool Woods=FMath::Max(FMath::Abs(At.X),FMath::Abs(At.Y))<3000;
  Rainfall->SetRelativeLocation(Woods?FVector::ZeroVector:FVector(FMath::GridSnap(At.X,400.),FMath::GridSnap(At.Y,400.),2.8));
  if((RoofPoll-=D)<=0){RoofPoll=.2f;FHitResult Roof;Rainfall->SetVisibility(Woods||!GetWorld()->LineTraceSingleByChannel(Roof,At+FVector(0,0,95),At+FVector(0,0,420),ECC_Visibility,FCollisionQueryParams(NAME_None,false,Pawn)));}
 }
 if(District==6&&GetNetMode()!=NM_DedicatedServer){
  const float Time=GetWorld()->GetTimeSeconds();
  for(const auto& Extra:Extras)if(auto Light=Cast<UPointLightComponent>(Extra.Get()))if(Light->ComponentHasTag(TEXT("BlackwoodTorch"))){
   const float SeedPhase=Light->GetComponentLocation().X*.007f+Light->GetComponentLocation().Y*.009f;
   const float Flicker=1+.12f*FMath::Sin(Time*13+SeedPhase)+.07f*FMath::Sin(Time*29+SeedPhase*3);
   Light->SetIntensity(3900*Flicker);
  }
 }
 if(FlashTime>0){FlashTime-=D;if(FlashTime<=0&&Flash)Flash->SetIntensity(0);}
 if((Weather-=D)<=0){
  Weather=8;
  auto Rain=District==6?BlackwoodSound(TEXT("Rain")):nullptr;
  if(!Rain)Rain=LoadObject<USoundBase>(nullptr,TEXT("/Game/Night/weather.weather"));
  if(Rain){
   if(!IsValid(Ambience)||!Ambience->IsPlaying())Ambience=UGameplayStatics::SpawnSound2D(this,Rain,.051f);Weather=FMath::Max(1.f,Rain->GetDuration()-.05f);
  }
 }
 if(auto PC=GetWorld()->GetFirstPlayerController())if(auto Local=Cast<ARunner>(PC->GetPawn()))if(IsValid(Ambience))Ambience->SetVolumeMultiplier(.0034f*Local->RainLevel*(District==6&&Local->AcousticRoom>0?.55f:1.f));
 if(!HasAuthority())return;
 Chain-=D;if(Chain<=0)Combo=0;Bonus=FMath::Max(0.f,Bonus-D);
 int Alive=0,Players=0;
 for(TActorIterator<ARunner> It(GetWorld());It;++It){
  if(!It->GetController())continue;
  Players++;It->Immunity=FMath::Max(0.f,It->Immunity-D);
  if(It->Life>0){
   Alive++;It->Recovery+=D;
   if(It->Recovery>6&&It->Life<100){It->Life=FMath::Min(100,It->Life+5);It->Recovery=5.6f;}
  }else{
   It->Bleed-=D;
   ARunner* Friend=nullptr;
   for(TActorIterator<ARunner> J(GetWorld());J;++J)if(J->Life>0&&J->Helping&&FVector::Dist(J->GetActorLocation(),It->GetActorLocation())<220)Friend=*J;
   It->Aid=Friend?It->Aid+D:0;
   if(It->Aid>=2.5f){It->Life=65;It->Aid=0;It->Immunity=3;It->Recovery=0;Friend->Personal+=250;Points+=250;Alive++;}
   else if(It->Bleed<=0){Phase=4;return;}
  }
 }
 if(Players&&!Alive){Phase=4;return;}
 Clock-=D;
 Pulse=FMath::Max(0.f,Pulse-D);
 if(Powered&&Pulse<=0&&(Phase==1||Phase==2)&&(PulsePoll-=D)<=0){PulsePoll=.4f;Network();}
 if(Grid<=0){Phase=4;return;}
 if(Phase==2)for(TActorIterator<ARunner> It(GetWorld());It;++It)if(It->Life>0&&FVector::Dist(It->GetActorLocation(),Exit)<265){Points+=1500;Phase=3;return;}
 if(Marathon&&Phase==1){Clock=FMath::Max(Clock,1.f);if((RoundPoll-=D)<=0){RoundPoll=.2f;int Remaining=0;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Health>0)Remaining++;HordeRemaining=Remaining+FMath::Max(0,HordeTarget()-Seed);if(HordeRemaining==0)Clock=0;}} if(Clock<=0){
  if(Phase==0)Next();
  else if(Phase==1){Points+=500;Scrap+=3;Phase=!Marathon&&Wave==5?2:0;Clock=Phase==2?60:18;}
  else Phase=4;
 }
 if(Phase==0||Phase>=3)return;
 Reinforce-=D;
 if(Reinforce>0)return;
 int Count=0;for(TActorIterator<AHollow> It(GetWorld());It;++It)if(It->Health>0)Count++;
 if(Count>=FMath::Min(42,8+Wave*3+Difficulty*2)){Reinforce=.7f;return;} if(Marathon&&Seed>=HordeTarget()){Reinforce=.5f;return;}
 FVector Places[]={FVector(0,-1420,152),FVector(0,1550,152),FVector(-1550,0,152),FVector(900,270,180)};
 if(District==5){Places[0]=FVector(0,-3110,149);Places[1]=FVector(0,3110,149);Places[2]=FVector(-3190,0,149);Places[3]=FVector(3150,225,149);}
 FVector Spawn=Places[Seed%4];
 if(District==6){
  TArray<ARunner*> PlayersNear;
  for(TActorIterator<ARunner> Player(GetWorld());Player;++Player)if(Player->Life>0&&Player->GetController())PlayersNear.Add(*Player);
  if(PlayersNear.Num()){
   // Rise from a street, alley or yard a short walk away, out of sight when possible.
   ARunner* Prey=PlayersNear[Seed%PlayersNear.Num()];
   const FVector Center=Prey->GetActorLocation();
   bool Found=false;
   if(TownNav.IsValid()){
    const auto& Cost=TownNav->Route(Prey,Center,GetWorld()->GetTimeSeconds());
    for(int32 Attempt=0;Attempt<90&&!Found;Attempt++){
     const float Angle=FMath::FRandRange(0.f,2*PI),Radius=FMath::FRandRange(1300.f,2600.f);
     const int32 Cell=FTownNav::Cell(Center+FVector(FMath::Cos(Angle),FMath::Sin(Angle),0)*Radius);
     const FVector2D At=FTownNav::Centre(Cell);
     // Route cost is in units of 15 cm.
     if(TownNav->Shut[Cell]||Cost[Cell]==FTownNav::Far||Cost[Cell]>280||FVector2D::Distance(At,FVector2D(Center.X,Center.Y))<1250)continue;
     if(Attempt<60&&TownNav->Sight(At,FVector2D(Center.X,Center.Y)))continue;
     FHitResult Ground;
     if(!GetWorld()->LineTraceSingleByChannel(Ground,FVector(At,200),FVector(At,-300),ECC_Visibility)||Ground.ImpactNormal.Z<.65||Ground.ImpactPoint.Z>90)continue;
     Spawn=FVector(At,Ground.ImpactPoint.Z+96);
     Found=!GetWorld()->OverlapBlockingTestByChannel(Spawn,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(37,87));
    }
   }
   if(!Found){Reinforce=.45f;return;}
  }
 }
 auto E=GetWorld()->SpawnActor<AHollow>(Spawn,FRotator::ZeroRotator); if(E){
    E->Variation=(Seed*7+Wave*11)%12;
  const int32 Roll=(Seed*37+Wave*19)%100;
  const int32 RunnerThreshold=Wave>=2?43:68; E->Kind=Wave>=5&&(Seed==0&&Wave%5==0||Seed%13==12)?4:Wave>=4&&Roll>=88?3:Wave>=2&&Roll>=68?2:Roll>=RunnerThreshold?1:0;
  int Hp[]={62,40,75,145,580};E->Health=FMath::RoundToInt((Hp[E->Kind]+FMath::Max(0,Wave-5)*9)*(Difficulty==0?.75f:Difficulty==1?1.f:Difficulty==2?1.24f:1.55f));E->Make();E->ForceNetUpdate();
 }
 if(E||District!=6)Seed++;Reinforce=District==6?FMath::Max(.24f,(2.2f-Wave*.14f)/( .8f+.25f*Difficulty)):Phase==2?.74f:FMath::Max(.65f,6.5f-Wave);
}
AHollow::AHollow(){
 PrimaryActorTick.bCanEverTick=true;bReplicates=true;SetReplicateMovement(true);
 Hull=CreateDefaultSubobject<UCapsuleComponent>(TEXT("Hull"));SetRootComponent(Hull);
 Hull->InitCapsuleSize(36,89);Hull->SetCollisionProfileName(TEXT("BlockAllDynamic"));Hull->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
 SetNetUpdateFrequency(16);SetMinNetUpdateFrequency(8);
}
void AHollow::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps)const{
 Super::GetLifetimeReplicatedProps(OutLifetimeProps);DOREPLIFETIME(AHollow,Variation);DOREPLIFETIME(AHollow,Kind);DOREPLIFETIME(AHollow,Health);DOREPLIFETIME(AHollow,Wind);DOREPLIFETIME(AHollow,Impact);
}
void AHollow::BeginPlay(){Super::BeginPlay();if(Kind>=0)Make();}
void AHollow::Make(){
 if(Kind<0||Joints.Num())return;
 auto Pivot=Part<USceneComponent>(Hull,FVector(0,0,-89));Stride=(GetUniqueID()%700)*.09f;
  const int32 Appearance=Kind==4?4:(Kind+Variation%4)%4;
 Read(FString::Printf(TEXT("Dead%d"),Appearance),Pivot,&Joints);
 Pivot->SetRelativeScale3D(FVector(.94+.025*(Variation%5),.96+.035*(Variation%4),.97+.02*(Variation%4)));
 if(Joints.Num()==11)for(int j:{5,9}){
  auto Shoulder=Joints[j]->GetRelativeLocation();Shoulder.Y*=.91;Joints[j]->SetRelativeLocation(Shoulder);
 }
 if(Kind==4)SetActorScale3D(FVector(1.47));
}
void AHollow::Hit(int32 D,FVector Dir){
 if(Health<=0||!HasAuthority())return;
 Health-=D;Push=Dir*(D>60?895:205);Impact=Push;
 if(Health<=0){
  auto S=GetWorld()->GetGameState<AField>();if(S){S->Kills++;S->Scrap+=2;
 S->Combo=FMath::Min(5,S->Combo+1);S->Chain=4;
 S->Points+=(Kind==4?500:100)*S->Combo*(S->Bonus>0?2:1);
 if(S->Kills%12==0)S->Bonus=15;}Hull->SetCollisionEnabled(ECollisionEnabled::NoCollision);Wind=0;SetLifeSpan(8);ForceNetUpdate();
 }
}
struct FCapturedWalk {
 TArray<float> V;
 int Frames=0;
};
static const FCapturedWalk* Captured(int Kind){
 static TArray<FCapturedWalk> Set=[](){
  TArray<FCapturedWalk> Data;
  TArray<uint8> Bytes;
  if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Ward/Gait.bin"))))return Data;
  FMemoryReader R(Bytes);
  for(int j=0;j<3;j++){
   FCapturedWalk Clip;
   R<<Clip.Frames;
   if(Clip.Frames<2||Clip.Frames>5000||R.TotalSize()-R.Tell()<68*Clip.Frames){Data.Reset();break;}
   Clip.V.SetNumUninitialized(17*Clip.Frames);R.Serialize(Clip.V.GetData(),68*Clip.Frames);
   Data.Add(MoveTemp(Clip));
  }
  UE_LOG(LogTemp,Display,TEXT("Motion capture clips %d"),Data.Num());
  return Data;
 }();
 static const int Profile[]={0,2,1,0,2};
 return Set.Num()==3?&Set[Profile[FMath::Clamp(Kind,0,4)]]:nullptr;
}

static void PlantHollowFeet(AHollow* Zombie){
 if(Zombie->Joints.Num()!=11)return;
 auto PC=Zombie->GetWorld()->GetFirstPlayerController();
 if(!PC||!PC->GetPawn()||FVector::DistSquared(PC->GetPawn()->GetActorLocation(),Zombie->GetActorLocation())>FMath::Square(1400.))return;
 FCollisionQueryParams Query(SCENE_QUERY_STAT(BlackwoodFootPlant),false,Zombie);
 for(int Side=0;Side<2;Side++){
  auto Upper=Zombie->Joints[3+4*Side].Get();
  auto Lower=Zombie->Joints[4+4*Side].Get();
  if(!Upper||!Lower)continue;
  const FVector Hip=Upper->GetComponentLocation(),Knee=Lower->GetComponentLocation();
  const float UpperLength=FVector::Dist(Hip,Knee),ShinLength=43.f;
  const FVector Foot=Lower->GetComponentTransform().TransformPosition(FVector(0,0,-ShinLength));
  FHitResult Ground;
  if(!Zombie->GetWorld()->LineTraceSingleByChannel(Ground,Foot+FVector(0,0,26),Foot-FVector(0,0,30),ECC_Visibility,Query)||Ground.ImpactNormal.Z<.5f)continue;
  const double Error=Ground.ImpactPoint.Z+5-Foot.Z;
  if(Error< -11||Error>17)continue; // A swinging foot is free to leave the ground.
  const float Weight=FMath::Clamp(float((17-FMath::Abs(Error))/17),0.f,1.f)*.85f;
  FVector Target=FVector(Foot.X,Foot.Y,Ground.ImpactPoint.Z+5);
  auto Direction=(Target-Hip).GetSafeNormal();
  const float Distance=FMath::Clamp(float(FVector::Dist(Hip,Target)),8.f,UpperLength+ShinLength-.5f);
  Target=Hip+Direction*Distance;
  FVector Bend=(Knee-Hip)-Direction*FVector::DotProduct(Knee-Hip,Direction);
  if(!Bend.Normalize())Bend=Zombie->GetActorForwardVector();
  const float Along=(FMath::Square(UpperLength)-FMath::Square(ShinLength)+Distance*Distance)/(2*Distance);
  const FVector NewKnee=Hip+Direction*Along+Bend*FMath::Sqrt(FMath::Max(0.f,FMath::Square(UpperLength)-Along*Along));
  const FQuat UpperCorrection=FQuat::FindBetweenNormals((Knee-Hip).GetSafeNormal(),(NewKnee-Hip).GetSafeNormal());
  Upper->SetWorldRotation(FQuat::Slerp(FQuat::Identity,UpperCorrection,Weight)*Upper->GetComponentQuat());
  const FVector CurrentShin=Lower->GetComponentTransform().TransformVectorNoScale(FVector::DownVector);
  const FQuat LowerCorrection=FQuat::FindBetweenNormals(CurrentShin,(Target-Lower->GetComponentLocation()).GetSafeNormal());
  Lower->SetWorldRotation(FQuat::Slerp(FQuat::Identity,LowerCorrection,Weight)*Lower->GetComponentQuat());
 }
}
void AHollow::AnimateFace(float D){
 if(GetNetMode()==NM_DedicatedServer||Joints.Num()!=11)return;
 FaceClock+=D;
 if(FaceClock<.12f)return;
 FaceClock=0;
 auto PC=GetWorld()->GetFirstPlayerController();
 if(!PC||!PC->PlayerCameraManager||FVector::DistSquared(PC->PlayerCameraManager->GetCameraLocation(),GetActorLocation())>650*650)return;
 static auto Load=[](const TCHAR* File){
  TArray<float> A;TArray<uint8> Bytes;
  if(FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/File))&&Bytes.Num()%4==0){
   A.SetNumUninitialized(Bytes.Num()/4);FMemory::Memcpy(A.GetData(),Bytes.GetData(),Bytes.Num());
  }
  return A;
 };
 static const auto W=Load(TEXT("Ward/Expression.bin")),Keys=Load(TEXT("Ward/Act.bin"));
 if(Keys.Num()!=57200)return;
 for(auto Child:Joints[2]->GetAttachChildren()){
  auto Mesh=Cast<UProceduralMeshComponent>(Child);
  if(!Mesh||!Mesh->ComponentHasTag(TEXT("Expression")))continue;
  auto Section=Mesh->GetProcMeshSection(0);
  if(!Section||Section->ProcVertexBuffer.Num()*6!=W.Num())continue;
  if(RestFace.IsEmpty()){
   for(auto& V:Section->ProcVertexBuffer)RestFace.Add(V.Position);
   UE_LOG(LogTemp,Display,TEXT("Face capture active %d vertices"),RestFace.Num());
  }
  int Frame=(int(GetWorld()->GetTimeSeconds()*45)+int(GetUniqueID()%1100)*71)%1100;
  auto K=Keys.GetData()+52*Frame;
  TArray<FVector> Points=RestFace;
  for(int i=0;i<Points.Num();i++){
   auto& V=Points[i];auto B=W.GetData()+6*i;
   int L=V.Y>0?1:0;
   float Blink=FMath::Clamp(K[13+L]+.35f*K[15+L]-.2f*K[17+L]+.8f*Flinch,-.2f,1.f);
   float Jaw=FMath::Clamp(.11f+K[24]-.4f*K[36]+.64f*Strike,0.f,1.f);
   float Brow=FMath::Exp(-.55f*FMath::Square(float(V.Z-18)))*FMath::Clamp(float(V.X-5)*.4f,0.f,1.f);
   V.Z+=Brow*(K[0]+.5*K[3+L]-K[1+L]-.55*Strike)+Blink*(.32*B[2]-.68*B[1]);
   V.Z+=B[4]*(.45*K[22+L]+.35*K[43+L]+.43*Strike)+B[5]*(.3*K[37+L]-.45*K[39+L]);
   V.Z-=B[0]*(1.65*Jaw+.36*K[45+L]);
   V.X+=B[0]*(.62*K[25]-.61*Jaw)+B[5]*(.6*K[29]+.35*K[28])+.22*B[4]*K[19];
   V.Y+=B[0]*.65*(K[27]-K[26])+B[5]*(L?1:-1)*(.55*K[49+L]+.3*Strike);
  }
  Mesh->UpdateMeshSection(0,Points,TArray<FVector>(),TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>());
 }
}
void AHollow::Tick(float D){
 Super::Tick(D);auto S=GetWorld()->GetGameState<AField>();if(!S||S->Phase>=3||Kind<0)return;
 const bool NewStrike=Wind>0&&!LastWind;LastWind=Wind>0;
 if(Health>0&&S->District>=0&&GetNetMode()!=NM_DedicatedServer&&(NewStrike||(GroanTimer-=D)<=0)){
  GroanTimer=5.f+FMath::FRandRange(0.f,8.f)+(Kind>=3?1.5f:0.f);
  if(auto PC=GetWorld()->GetFirstPlayerController())if(auto Pawn=PC->GetPawn()){
   if(FVector::DistSquared(Pawn->GetActorLocation(),GetActorLocation())<FMath::Square(3000.)){
    const int32 Voice=(Variation+Kind+(NewStrike?1:0)+FMath::RandRange(0,3))%4;
    const FString Name=FString::Printf(TEXT("Zombie%s%d"),NewStrike?TEXT("Attack"):TEXT("Groan"),Voice);
    USoundBase* Recording=CombatRecording(Name);
    if(!Recording)Recording=BlackwoodSound(FString::Printf(TEXT("Zombie%s%d"),NewStrike?TEXT("Attack"):TEXT("Groan"),Voice%2));
    if(!Recording)Recording=CreateAtmosphere(this,(NewStrike?8:3)+Kind);
    const float VoicePitch[]={.94f,1.16f,.83f,.72f,.59f};
    const float Pitch=VoicePitch[Kind]*RecordingPitch(this,.94f,1.06f);
    PlaySpatialCombat(this,Recording,GetActorLocation()+FVector(0,0,150),NewStrike?.52f:.32f,Pitch);
   }
  }
 } if(Health<=0){
  if(!Joints.Num())return;
  Hull->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  bool Start=Down==0;Down+=D;
  if(!Start||Joints.Num()!=11)return;
  const int Parent[]={0,0,1,0,3,1,5,0,7,1,9};
  UBoxComponent* Bodies[11];
  FVector Anchor[11];
  for(int j=0;j<11;j++){
   int Type=j<3?j:3+(j-3)%4;
   const FVector Center[]={{0,0,91},{0,0,28},{3,0,12},{0,0,-21},{2,0,-23},{0,0,-15},{0,0,-18}};
   const FVector Radius[]={{11,16,10},{12,18,23},{10,9,12},{8,8,20},{7,6,23},{6,6,15},{5,5,18}};
   const float Kg[]={14,26,5,8,5,3,2};
   auto Pose=Joints[j]->GetComponentTransform();
   Anchor[j]=Pose.GetLocation();
   if(j==1)Anchor[j]=Pose.TransformPosition(FVector(0,0,7));
   auto Body=NewObject<UBoxComponent>(this);
   Bodies[j]=Body;
   Body->InitBoxExtent(Radius[Type]);
   Pose.SetLocation(Pose.TransformPosition(Center[Type]));
   Body->SetWorldTransform(Pose);
   Body->SetCollisionObjectType(ECC_PhysicsBody);
   Body->SetCollisionResponseToAllChannels(ECR_Ignore);
   Body->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
   Body->SetCollisionResponseToChannel(ECC_WorldDynamic,ECR_Block);
   Body->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
   Body->SetLinearDamping(.38f);Body->SetAngularDamping(2.2f);
   Body->RegisterComponent();Body->SetMassOverrideInKg(NAME_None,Kg[Type],true);
   Body->SetSimulatePhysics(true);
  }
  for(int j=10;j>=0;j--){
   Joints[j]->AttachToComponent(Bodies[j],FAttachmentTransformRules::KeepWorldTransform);
   if(j){
    int Type=j<3?j:3+(j-3)%4;
    const float Swing[]={0,23,38,48,59,76,61};
    const float SideLimit[]={0,19,27,34,6,65,9};
    const float Twist[]={0,23,45,28,5,45,12};
    auto Joint=NewObject<UPhysicsConstraintComponent>(this);
    Joint->SetWorldLocationAndRotation(Anchor[j],Bodies[j]->GetComponentQuat());
    Joint->SetDisableCollision(true);
    Joint->SetAngularSwing1Limit(EAngularConstraintMotion::ACM_Limited,Swing[Type]);
    Joint->SetAngularSwing2Limit(EAngularConstraintMotion::ACM_Limited,SideLimit[Type]);
    Joint->SetAngularTwistLimit(EAngularConstraintMotion::ACM_Limited,Twist[Type]);
    Joint->RegisterComponent();
    Joint->SetConstrainedComponents(Bodies[Parent[j]],NAME_None,Bodies[j],NAME_None);
   }
   Bodies[j]->SetPhysicsLinearVelocity(Impact.GetClampedToMaxSize(520)*.48+FVector(0,0,45));
  }
  Bodies[1]->AddImpulseAtLocation(Impact.GetClampedToMaxSize(640)*12,Anchor[2]);
  UE_LOG(LogTemp,Display,TEXT("Chaos active pelvis %d skull %d"),Bodies[0]->IsSimulatingPhysics(),Bodies[2]->IsSimulatingPhysics());
  return;
 }
 if(PrevHealth>Health)Flinch=1;
 AnimateFace(D);
 PrevHealth=Health;Flinch=FMath::Max(0.f,Flinch-D*5.4f);
 FQuat PreviousPose[11];
 const bool BlendPose=Joints.Num()==11&&GetNetMode()!=NM_DedicatedServer;
 if(BlendPose)for(int Joint=1;Joint<11;Joint++)PreviousPose[Joint]=Joints[Joint]->GetRelativeRotation().Quaternion();
 const auto* WalkData=Captured(Kind);
 if(Kind==1&&Joints.Num()==11){RunPhase+=D*(11.f+.55f*(Variation%6))*SpeedVariant()*(.86f+.14f*S->Difficulty);float Swing=FMath::Sin(RunPhase),Lift=FMath::Cos(RunPhase);Strike=FMath::FInterpTo(Strike,Wind>0?1.f:0.f,D,12.f);Joints[1]->SetRelativeLocation(FVector(0,0,88+3.5f*FMath::Abs(Lift)));Joints[1]->SetRelativeRotation(FRotator(-23-12*Strike,3*Swing,4*Swing));Joints[2]->SetRelativeRotation(FRotator(13+10*Flinch,-4*Swing,0));for(int n=0;n<2;n++){float Side=n?-1.f:1.f;int I=3+4*n;Joints[I]->SetRelativeRotation(FRotator(48*Swing*Side+9,0,2*Side));Joints[I+1]->SetRelativeRotation(FRotator(-15-64*FMath::Max(0.f,Lift*Side),0,0));Joints[I+2]->SetRelativeRotation(FRotator(FMath::Lerp(-33*Swing*Side+23,105.f,Strike),0,10*Side));Joints[I+3]->SetRelativeRotation(FRotator(-60+48*Strike,0,0));}}else if(WalkData&&Joints.Num()==11){
  float Speed=(Kind==1?1.42f:Kind==3?.81f:1.0f)*SpeedVariant();
  Speed*=.93f+.025f*(Variation%5);
  Stride=FMath::Fmod(Stride+D*30*Speed,static_cast<float>(WalkData->Frames));
  int A=FMath::FloorToInt(Stride),B=(A+1)%WalkData->Frames;
  auto Key=[&](int j){return FMath::Lerp(WalkData->V[A*17+j],WalkData->V[B*17+j],Stride-A);};
  Strike=FMath::FInterpTo(Strike,Wind>0?1.f:0.f,D,12.f);
  Joints[1]->SetRelativeLocation(FVector(0,0,90+FMath::Clamp(Key(0),-5.f,4.f)));
  Joints[1]->SetRelativeRotation(FRotator(Key(1)-14*Strike+18*Flinch-3*(Variation%4),Key(2),Key(3)+(Variation%2?4.f:-4.f)*(Variation%3)));
  const float Twitch=FMath::Sin(GetWorld()->GetTimeSeconds()*32+Kind)*FMath::Pow(FMath::Max(0.f,FMath::Sin(GetWorld()->GetTimeSeconds()*1.7f+Variation)),14.f)*(2.5f+Variation%4);
  Joints[2]->SetRelativeRotation(FRotator(Key(4)+24*Flinch+Twitch,-Key(2)*.65-9*Flinch,-Key(3)+5+Twitch*.4f));
  for(int n=0;n<2;n++){
   int I=3+4*n,K=5+6*n;
   const float Limp=(Variation%3==1&&n==0||Variation%3==2&&n==1)?.65f:1.f; Joints[I]->SetRelativeRotation(FRotator(Key(K)*Limp,0,Key(K+2)*.68));
   Joints[I+1]->SetRelativeRotation(FRotator(Key(K+1)*Limp-8*(1-Limp),0,0));
   float Swing=FMath::Lerp(Key(K+3),109.f,Strike);
   Joints[I+2]->SetRelativeRotation(FRotator(Swing,0,Key(K+5)*(.56-.48*Strike)));
   Joints[I+3]->SetRelativeRotation(FRotator(Key(K+4)*(1-.8*Strike),0,0));
  }
 }else{

 Stride+=D*(Kind==1?10:6);
 if(Joints.Num()==11){
  float A=FMath::Sin(Stride),B=FMath::Cos(Stride);
  float Limp=FMath::Sin(Stride*.51f+Kind*2);
  Joints[1]->SetRelativeLocation(FVector(0,0,89+1.7*FMath::Cos(Stride*2)+Limp));
  Joints[1]->SetRelativeRotation(FRotator(-13+4*B-8*(Wind>0)+17*Flinch,9*A,4*A+4*Limp));
  Joints[2]->SetRelativeRotation(FRotator(12+5*A+3*Limp+22*Flinch,-6*B-19*Flinch,6*B+5*Limp));
  for(int n=0;n<2;n++){
   float F=n?-1:1;
   Joints[3+n*4]->SetRelativeRotation(FRotator(32*A*F+9,0,0));
   Joints[4+n*4]->SetRelativeRotation(FRotator(-9-38*FMath::Max(0.f,B*F),0,0));
   Joints[5+n*4]->SetRelativeRotation(FRotator((Wind>0?96:39)+24*A*F+Kind*4+F*17+Limp*10,0,9*F));
   Joints[6+n*4]->SetRelativeRotation(FRotator(26+8*B,10*F,0));
  }
 }
 }
 if(BlendPose){
  const float Alpha=1.f-FMath::Exp(-D*(Flinch>0?28.f:21.f));
  for(int Joint=1;Joint<11;Joint++)Joints[Joint]->SetRelativeRotation(FQuat::Slerp(PreviousPose[Joint],Joints[Joint]->GetRelativeRotation().Quaternion(),Alpha));
 }
 if(GetNetMode()!=NM_DedicatedServer)PlantHollowFeet(this);
 if(!HasAuthority())return;
 FVector Pos=GetActorLocation(),Goal=Gen;const AActor* Prey=S;const FRotator Facing=GetActorRotation();
 // In Blackridge one in four infected goes for the generator unless a survivor is close.
 double Best=S->District==6&&Variation%4!=0?100000.:740.;
 for(TActorIterator<ARunner> It(GetWorld());It;++It){
  if(It->Life<=0)continue;
  double Dist=FVector::Dist(Pos,It->GetActorLocation());if(Dist<Best){Goal=It->GetActorLocation();Best=Dist;Prey=*It;}
 }
 FVector Diff=Goal-Pos;Diff.Z=0;
 SetActorRotation(Diff.Rotation());Cool-=D;
 if(Wind>0){
  Wind-=D;if(Wind<=0&&FVector::Dist2D(Target,Pos)<225){
   if(Target.Equals(Gen))S->Grid-=S->District==6?3:6;
   else for(TActorIterator<ARunner> It(GetWorld());It;++It)if(It->Life>0&&It->Immunity<=0&&FVector::Dist(It->GetActorLocation(),Target)<147){
    It->Life=FMath::Max(0,It->Life-FMath::RoundToInt((Kind==4?38:Kind==1?12:Kind==3?28:Kind==2?19:15)*(S->Difficulty==0?.7f:S->Difficulty==1?1.f:S->Difficulty==2?1.25f:1.55f)));It->Recovery=0;
    if(It->Life==0){It->Bleed=25;It->Helping=false;It->GetCharacterMovement()->DisableMovement();}
   }
  }
  return;
 }
 if(Diff.Size()<175&&Cool<=0){Wind=Kind>=3?.83f:Kind==1?.24f:.37f;Cool=Kind==4?3.4f:Kind==1?.9f:Kind==3?2.f:1.42f;Target=Goal;return;}
 float Speeds[]={141,246,159,110,132};
  FVector StepDir=Diff.Size()<155?FVector::ZeroVector:Diff.GetSafeNormal()*Speeds[Kind]*SpeedVariant()*(.86f+.14f*S->Difficulty);
 // Follow the shared route through streets, alleys and doorways. Headings are held
 // briefly, and neighbours push apart so a pack spreads across the road.
 if(S->District==6&&!StepDir.IsNearlyZero()){
  if((NavigationPoll-=D)<=0){
   NavigationPoll=.16f+.01f*(Variation%5);
   NavigationHeading=StepDir.GetSafeNormal();
   if(S->TownNav.IsValid()){
    FVector Point;
    const bool Direct=Diff.Size()<600&&S->TownNav->Sight(FVector2D(Pos.X,Pos.Y),FVector2D(Goal.X,Goal.Y));
    if(!Direct&&S->TownNav->Next(S->TownNav->Route(Prey,Goal,GetWorld()->GetTimeSeconds()),Pos,Point))NavigationHeading=(Point-Pos).GetSafeNormal2D();
   }
   FVector Apart=FVector::ZeroVector;
   for(TActorIterator<AHollow> Other(GetWorld());Other;++Other){
    if(*Other==this||Other->Health<=0)continue;
    const FVector Away=(Pos-Other->GetActorLocation())*FVector(1,1,0);const double Gap=Away.Size();
    if(Gap<110)Apart+=(Gap>1?Away/Gap:FVector(FMath::Cos(float(Variation)),FMath::Sin(float(Variation)),0))*(1-Gap/110);
   }
   NavigationHeading=(NavigationHeading+Apart.GetClampedToMaxSize(.75)).GetSafeNormal2D();
  }
  if(!NavigationHeading.IsNearlyZero())StepDir=NavigationHeading*StepDir.Size();
  SetActorRotation(FMath::RInterpTo(Facing,StepDir.Rotation(),D,9.f));
 }
 Vertical-=2000*D;FHitResult HitInfo;
 AddActorWorldOffset((StepDir+Push+FVector(0,0,Vertical))*D,true,&HitInfo);
 Push=FMath::VInterpTo(Push,FVector::ZeroVector,D,6);
 if(HitInfo.bBlockingHit){
  if(HitInfo.ImpactNormal.Z>.6){Vertical=0;AddActorWorldOffset(StepDir*D,true,&HitInfo);}
  if(HitInfo.bBlockingHit&&HitInfo.ImpactNormal.Z<.4){
   if(HitInfo.GetComponent()&&HitInfo.GetComponent()->ComponentHasTag(TEXT("Board"))&&Cool<=0){
    auto P=HitInfo.GetComponent()->GetComponentLocation();// A barricade takes three hits, boards take one.
    const int32 Removed=S->Parts.RemoveAll([P](auto& E){return E.Point.Equals(P,2)&&(E.Kind!=8||++E.Wear>=3);});if(Removed){S->BuildParts();S->Network();}Cool=2;
   }else{
    if(Vertical==0&&!(HitInfo.GetComponent()&&HitInfo.GetComponent()->ComponentHasTag(TEXT("DistrictBuilding"))))Vertical=665;
    if(S->District==6)AddActorWorldOffset(FVector::VectorPlaneProject(StepDir,HitInfo.ImpactNormal.GetSafeNormal2D())*D,true);
    else AddActorWorldOffset(FVector::CrossProduct(FVector::UpVector,StepDir)*D,true);
   }
  }
 }
 if(Pos.Z<-350)SetActorLocation(FVector(-1400,0,155));
}
ARunner::ARunner(){
 bReplicates=true;PrimaryActorTick.bCanEverTick=true;
 GetCapsuleComponent()->InitCapsuleSize(32,90);GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
 auto M=GetCharacterMovement();M->MaxWalkSpeed=430;M->MaxAcceleration=1750;M->BrakingDecelerationWalking=1150;M->GroundFriction=6.5f;M->BrakingFrictionFactor=.55f;M->AirControl=.16f;M->JumpZVelocity=730;M->GravityScale=2.18;M->MaxStepHeight=51;M->GetNavAgentPropertiesRef().bCanCrouch=true;
 bUseControllerRotationYaw=true;
 Eye=CreateDefaultSubobject<UCameraComponent>(TEXT("Head"));Eye->SetupAttachment(RootComponent);Eye->SetRelativeLocation(FVector(0,0,72));Eye->bUsePawnControlRotation=false;Eye->SetFieldOfView(94);
 Eye->PostProcessSettings.bOverride_AutoExposureMethod=true;
 Eye->PostProcessSettings.AutoExposureMethod=AEM_Histogram;
 Eye->PostProcessSettings.bOverride_AutoExposureMinBrightness=true;Eye->PostProcessSettings.AutoExposureMinBrightness=-1.75f;
 Eye->PostProcessSettings.bOverride_AutoExposureMaxBrightness=true;Eye->PostProcessSettings.AutoExposureMaxBrightness=3.4f;
 Eye->PostProcessSettings.bOverride_AutoExposureSpeedUp=true;Eye->PostProcessSettings.AutoExposureSpeedUp=2.6f;
 Eye->PostProcessSettings.bOverride_AutoExposureSpeedDown=true;Eye->PostProcessSettings.AutoExposureSpeedDown=1.1f;
 Eye->PostProcessSettings.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
 Eye->PostProcessSettings.AutoExposureApplyPhysicalCameraExposure=false;
 Eye->PostProcessSettings.bOverride_AutoExposureBias=true;Eye->PostProcessSettings.AutoExposureBias=.28;
 Eye->PostProcessSettings.bOverride_FilmGrainIntensity=true;Eye->PostProcessSettings.FilmGrainIntensity=.07;
 Eye->PostProcessSettings.bOverride_ColorSaturation=true;Eye->PostProcessSettings.ColorSaturation=FVector4(1,1,1,.84);
 Eye->PostProcessSettings.bOverride_FilmShoulder=true;Eye->PostProcessSettings.FilmShoulder=.24;
 Eye->PostProcessSettings.bOverride_BloomIntensity=true;Eye->PostProcessSettings.BloomIntensity=.31;
 Eye->PostProcessSettings.bOverride_VignetteIntensity=true;Eye->PostProcessSettings.VignetteIntensity=.29;
 Lamp=CreateDefaultSubobject<USpotLightComponent>(TEXT("Flash"));Lamp->SetupAttachment(Eye);Lamp->SetRelativeLocation(FVector(46,-6,-4));Lamp->SetIntensity(2400);Lamp->SetAttenuationRadius(1930);Lamp->SetOuterConeAngle(26);Lamp->SetInnerConeAngle(9);Lamp->SetLightColor(FLinearColor(.92,.95,1));Lamp->SetCastShadows(true);Lamp->SetSourceRadius(3);Lamp->SetVisibility(false);
 View=CreateDefaultSubobject<USceneComponent>(TEXT("Equipment"));View->SetupAttachment(Eye);
 Body=CreateDefaultSubobject<USceneComponent>(TEXT("Gear"));Body->SetupAttachment(RootComponent);
}
void ARunner::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps)const{
 Super::GetLifetimeReplicatedProps(OutLifetimeProps);
 DOREPLIFETIME(ARunner,DisplayName);DOREPLIFETIME(ARunner,Owned);DOREPLIFETIME(ARunner,Life);DOREPLIFETIME(ARunner,Personal);DOREPLIFETIME(ARunner,Shots);DOREPLIFETIME(ARunner,Hits);DOREPLIFETIME(ARunner,Headshots);DOREPLIFETIME(ARunner,Eliminations);DOREPLIFETIME(ARunner,Rank);DOREPLIFETIME(ARunner,Bleed);DOREPLIFETIME(ARunner,Aid);DOREPLIFETIME(ARunner,Tool);DOREPLIFETIME(ARunner,Clip);DOREPLIFETIME(ARunner,ReloadTime);
}
void ARunner::ApplyGait(uint8 Mode){
 static const float Speeds[]={430,700,250,300};
 GaitMode=FMath::Min<uint8>(Mode,3);GetCharacterMovement()->MaxWalkSpeed=Speeds[GaitMode];GetCharacterMovement()->MaxWalkSpeedCrouched=205;
}
void ARunner::SetGait_Implementation(uint8 Mode){ApplyGait(Mode);}
// Where a point of the undistorted view lands after the lens material. Keep in step with
// Pipeline/Bodycam/materials.py.
FVector2D ARunner::LensPoint(FVector2D Screen,FVector2D Size) const{
 if(LensWarp<=0||Size.Y<1)return Screen;
 const FVector2D Aspect(Size.X/Size.Y,1);
 const FVector2D D=(Screen/Size-FVector2D(.5,.5))*Aspect;
 const double Source=D.Size(),Norm=1+LensWarp*.25*Aspect.SizeSquared();
 if(Source<1e-5)return Screen;
 double R=Source;
 for(int i=0;i<6;i++)R-=(R*(1+LensWarp*R*R)-Source*Norm)/(1+3*LensWarp*R*R);
 return (D*(R/Source)/Aspect+FVector2D(.5,.5))*Size;
}
// With MegaLights every lamp can throw real shadows for a fixed cost. Lower presets keep
// the few authored shadow casters.
void ARunner::ShadowLights(){
 auto S=GetWorld()->GetGameState<AField>();if(!S)return;
 const bool All=GraphicsPreset>=2;
 TInlineComponentArray<UPointLightComponent*> Lights(S);
 for(auto L:Lights){
  if(!L->ComponentHasTag(TEXT("Surveyed"))){L->ComponentTags.Add(TEXT("Surveyed"));if(L->CastShadows)L->ComponentTags.Add(TEXT("Shadowed"));}
  const bool Want=All||L->ComponentHasTag(TEXT("Shadowed"));
  if(bool(L->CastShadows)!=Want)L->SetCastShadows(Want);
  Night::ContactShadow(L,Want?14.f:0.f);
 }
}
void ARunner::BeginPlay(){
 Super::BeginPlay();
 if(APlayerController* PC=Cast<APlayerController>(GetController())){
  if(PC->IsLocalController()){if(PC->PlayerInput)PC->SetInputMode(FInputModeGameOnly());PC->bShowMouseCursor=false;}
 }
 auto Bounce=Bulb(Eye,FVector(-68,-66,59),FColor(238,241,255),685,3360);
 Bounce->SetSourceRadius(43);Bounce->SetVolumetricScatteringIntensity(.1);WeaponFill=Bounce;
 Body->SetRelativeLocation(FVector(0,0,-90));
 Read(TEXT("Responder"),Body,&Bones);
 TArray<USceneComponent*> Outfit;Body->GetChildrenComponents(true,Outfit);
 for(auto PartMesh:Outfit)if(auto C=Cast<UPrimitiveComponent>(PartMesh)){C->SetOwnerNoSee(true);C->SetCastHiddenShadow(true);} UE_LOG(LogTemp,Display,TEXT("Player joined %s"),*GetName());
}
void ARunner::BuildWeapon(){
 Shown=Tool;TArray<USceneComponent*> C;View->GetChildrenComponents(false,C);
 for(auto M:C)M->DestroyComponent();
 if(Tool<6)Read(FString::Printf(TEXT("Hand%d"),Tool),View);
 else HeldItem(View,Tool,FVector::ZeroVector);
 View->GetChildrenComponents(false,C);
 for(auto M:C)if(auto P=Cast<UPrimitiveComponent>(M)){P->SetOnlyOwnerSee(true);P->SetCastShadow(false);}
 if(auto Glove=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Bodycam/M_Glove.M_Glove"),nullptr,LOAD_NoWarn)){
  const auto Canvas=Finish(9);for(auto M:C)if(auto P=Cast<UProceduralMeshComponent>(M))if(P->GetMaterial(0)==Canvas)P->SetMaterial(0,Glove);
 }
}
static FString PlayerProfilePath(){return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("StayLitProfile.ini"));}
static FConfigFile ReadPlayerProfile(){
 FConfigFile Profile;
 const FString Path=PlayerProfilePath();
 if(IFileManager::Get().FileExists(*Path))Profile.Read(Path);
 return Profile;
}
static bool SavePlayerProfile(const FString& DisplayName,bool SaveRules,bool Endless,int32 Difficulty){
 FConfigFile Profile=ReadPlayerProfile();
 Profile.SetString(TEXT("Survivor"),TEXT("DisplayName"),*DisplayName);
 if(SaveRules){
  Profile.SetBool(TEXT("Survivor"),TEXT("Endless"),Endless);
  Profile.SetString(TEXT("Survivor"),TEXT("Difficulty"),*FString::FromInt(Difficulty));
 }
 IFileManager::Get().MakeDirectory(*FPaths::ProjectSavedDir(),true);
 return Profile.Write(PlayerProfilePath(),false);
}static FString CleanDisplayName(const FString& Input){
 FString Result;
 for(TCHAR Character:Input.Left(48)){
  if(FChar::IsAlnum(Character)||Character==TEXT(' ')||Character==TEXT('_')||Character==TEXT('-')||Character==TEXT('.'))Result.AppendChar(Character);
  if(Result.Len()==20)break;
 }
 Result.TrimStartAndEndInline();
 return Result.IsEmpty()?TEXT("Survivor"):Result;
}

void ARunner::SetDisplayName_Implementation(const FString& RequestedName){
 DisplayName=CleanDisplayName(RequestedName);
 if(auto State=GetPlayerState())State->SetPlayerName(DisplayName);
 ForceNetUpdate();
 if(FParse::Param(FCommandLine::Get(),TEXT("LitLobbyTest")))UE_LOG(LogTemp,Display,TEXT("LOBBY display name %s"),*DisplayName);
}

void ARunner::OpenNameEditor(){
 if(NameEditor.IsValid()||!IsLocallyControlled()||!GEngine||!GEngine->GameViewport)return;
 static FSlateColorBrush Backdrop(FLinearColor(.005,.008,.012,.86));
 static FSlateColorBrush Panel(FLinearColor(.035,.048,.052,1));
 const TWeakObjectPtr<ARunner> Weak(this);
 SAssignNew(NameInput,SEditableTextBox)
  .Text(FText::FromString(LocalDisplayName))
  .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"),20))
  .SelectAllTextWhenFocused(true)
  .ClearKeyboardFocusOnCommit(false)
  .OnTextCommitted_Lambda([Weak](const FText&,ETextCommit::Type Commit){if(Commit==ETextCommit::OnEnter)if(auto Runner=Weak.Get())Runner->CloseNameEditor(true);})
  .OnKeyDownHandler_Lambda([Weak](const FGeometry&,const FKeyEvent& Event){
   if(Event.GetKey()==EKeys::Escape){if(auto Runner=Weak.Get())Runner->CloseNameEditor(false);return FReply::Handled();}
   return FReply::Unhandled();
  });
 NameEditor=SNew(SOverlay)
 +SOverlay::Slot()[SNew(SBorder).BorderImage(&Backdrop)]
 +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
 [
  SNew(SBorder).BorderImage(&Panel).Padding(28)
  [
   SNew(SBox).WidthOverride(430)
   [
    SNew(SVerticalBox)
    +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,12)
    [SNew(STextBlock).Text(FText::FromString(TEXT("DISPLAY NAME"))).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),24)).ColorAndOpacity(FLinearColor(1,.54,.22))]
    +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,16)
    [SNew(STextBlock).Text(FText::FromString(TEXT("Shown to your teammate. Max 20 characters."))).AutoWrapText(true).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"),14)).ColorAndOpacity(FLinearColor(.85,.87,.85))]
    +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,18)[NameInput.ToSharedRef()]
    +SVerticalBox::Slot().AutoHeight()
    [
     SNew(SHorizontalBox)
     +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,8,0)
     [SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(12,8)).OnClicked_Lambda([Weak](){if(auto Runner=Weak.Get())Runner->CloseNameEditor(true);return FReply::Handled();})[SNew(STextBlock).Text(FText::FromString(TEXT("SAVE NAME"))).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),14))]]
     +SHorizontalBox::Slot().FillWidth(1)
     [SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(12,8)).OnClicked_Lambda([Weak](){if(auto Runner=Weak.Get())Runner->CloseNameEditor(false);return FReply::Handled();})[SNew(STextBlock).Text(FText::FromString(TEXT("CANCEL"))).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"),14))]]
    ]
   ]
  ]
 ];
 GEngine->GameViewport->AddViewportWidgetContent(NameEditor.ToSharedRef(),100);
 if(auto PC=Cast<APlayerController>(Controller)){
  FInputModeGameAndUI Mode;Mode.SetWidgetToFocus(NameInput);Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);PC->SetInputMode(Mode);
 }
 FSlateApplication::Get().SetKeyboardFocus(NameInput,EFocusCause::SetDirectly);
}

void ARunner::CloseNameEditor(bool Save){
 if(!NameEditor.IsValid())return;
 if(Save&&NameInput.IsValid()){
  LocalDisplayName=CleanDisplayName(NameInput->GetText().ToString());
  if(!SavePlayerProfile(LocalDisplayName,false,false,1))Status=TEXT("Could not save player profile.");
  SetDisplayName(LocalDisplayName);
 }
 if(GEngine&&GEngine->GameViewport)GEngine->GameViewport->RemoveViewportWidgetContent(NameEditor.ToSharedRef());
 NameEditor.Reset();NameInput.Reset();MouseReady=false;
 if(auto PC=Cast<APlayerController>(Controller)){
  FInputModeGameAndUI Mode;Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);Mode.SetHideCursorDuringCapture(false);PC->SetInputMode(Mode);
 }
}
void ARunner::StartRoom(bool Public){
 if(Dir.Len()>0)return;
 Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Sessions")/FGuid::NewGuid().ToString());
 IFileManager::Get().MakeDirectory(*Dir,true);
 Travelled=false;Joining=!Public;
 if(Joining){
  FString Value;
  if(FParse::Param(FCommandLine::Get(),TEXT("LitLocalGuest"))){
   FFileHelper::LoadFileToString(Value,*(FPaths::ProjectSavedDir()/TEXT("test-invite.txt")));
   if(!Value.StartsWith(TEXT("ws://127.0.0.1:8787#"))){Dir.Reset();return;}
  }else FPlatformApplicationMisc::ClipboardPaste(Value);
  Value.TrimStartAndEndInline();
  if(!Value.Contains(TEXT("#"))){Status=TEXT("Copy the invite first");Dir.Reset();return;}
  FFileHelper::SaveStringToFile(Value,*(Dir/TEXT("invite.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
 }
 FString Exe=FPaths::ConvertRelativePathToFull(FPlatformProcess::BaseDir()/FString(TEXT("Tools/StayRelay.exe")));
 FString Args=FString::Printf(TEXT("-mode %s -dir \"%s\""),Public?(FParse::Param(FCommandLine::Get(),TEXT("LitLocalHost"))?TEXT("host"):TEXT("public")):TEXT("join"),*Dir);
 Relay=FPlatformProcess::CreateProc(*Exe,*Args,false,true,true,nullptr,0,nullptr,nullptr);
 if(!Relay.IsValid()){Status=TEXT("Relay missing from Tools");Dir.Reset();return;}
 Status=Public?TEXT("Opening tunnel..."):TEXT("Connecting...");
}
void ARunner::ReadRoom(){
 if(Dir.IsEmpty()||Travelled)return;
 FString Value;
 if(!FFileHelper::LoadFileToString(Value,*(Dir/TEXT("status.txt")))||Value.IsEmpty())return;
 if(Value.StartsWith(TEXT("ws://"))){Invite=Value;Status=TEXT("Local lobby ready");}
 else if(Value.StartsWith(TEXT("https://"))){
  if(Invite!=Value){Invite=Value;FPlatformApplicationMisc::ClipboardCopy(*Invite);}
  Status=TEXT("Lobby code copied    /    share with your friend");
 }else if(Joining&&Value==TEXT("Connected")){
  Travelled=true;
  CastChecked<APlayerController>(GetController())->ClientTravel(TEXT("127.0.0.1:7788"),TRAVEL_Absolute);
 }else Status=Value;
}
static FString PendingDirectory;
static FProcHandle PendingHandle;
void ARunner::StopRoom(){
 if(!Dir.IsEmpty()){
  FFileHelper::SaveStringToFile(TEXT("stop"),*(Dir/TEXT("stop")));
  if(Relay.IsValid())FPlatformProcess::CloseProc(Relay);
  Dir.Reset();Invite.Reset();
 }
}
void ARunner::EndPlay(const EEndPlayReason::Type Reason){ if(NameEditor.IsValid())CloseNameEditor(false);
 if(BlackwoodPresentation){
  PresentationCVar(TEXT("r.DynamicRes.OperationMode"),0);
  PresentationCVar(TEXT("r.Lumen.HardwareRayTracing"),0);
  PresentationCVar(TEXT("r.RayTracing.Enable"),0);
  PresentationCVar(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"),24);
  PresentationCVar(TEXT("r.Lumen.Reflections.Allow"),1);
  PresentationCVar(TEXT("r.Lumen.Reflections.DownsampleFactor"),1);
  PresentationCVar(TEXT("r.VolumetricFog.GridPixelSize"),8);
  PresentationCVar(TEXT("r.VolumetricFog.GridSizeZ"),128);
  PresentationCVar(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),0);
  PresentationCVar(TEXT("r.ScreenPercentage"),75);
  PresentationCVar(TEXT("r.Streaming.PoolSize"),1024);
  PresentationCVar(TEXT("r.Streaming.FullyLoadUsedTextures"),0);
  PresentationCVar(TEXT("r.TSR.History.ScreenPercentage"),100);
 }
 if(IsLocallyControlled()&&AcousticRoom>0)UGameplayStatics::DeactivateReverbEffect(this,TEXT("BlackwoodInterior"));
 if(Joining&&Travelled&&!Dir.IsEmpty()){PendingDirectory=Dir;PendingHandle=Relay;}
 else StopRoom();
 Super::EndPlay(Reason);
}
void ARunner::Use_Implementation(int32 Act,FRotator Aim){
 auto S=GetWorld()->GetGameState<AField>();if(!S||S->District<0||S->Phase>=3||Aim.ContainsNaN())return;
 if(Act==61){Helping=false;return;}
 if(Life<=0)return;
 if(Act==60){Helping=true;return;}
 if(Act==46&&Rank<3&&S->Scrap>=8+Rank*4&&FVector::Dist(GetActorLocation(),Bench)<460){S->Scrap-=8+4*Rank;Rank++;return;}
 if(Act==20){if(IsLocallyControlled())S->Next();return;}
 if(Act>=30&&Act<=38){
  int T=Act-30;if(T<6&&!(Owned&(1<<T)))return;
  if(Tool<6)Rounds[Tool]=Clip;Tool=T;ReloadTime=0;Clip=T<6?Rounds[T]:0;return;
 }
 if(Act==10&&Tool>=2&&Tool<=5&&ReloadTime<=0){ReloadTime=Tool==5?2.24f:Tool==2?1.78f:1.25f;return;}
 if(Act>=40&&Act<=45&&FVector::Dist(GetActorLocation(),Bench)<460){
  int Prices[]={4,2,1,6,12,16};int Num=Act-40;
  if(S->Scrap<Prices[Num]||(Num>2&&(Owned&(1<<Num))))return;
  S->Scrap-=Prices[Num];
  if(Num==0)Life=FMath::Min(100,Life+40);
  else if(Num==1)S->Torches+=2;else if(Num==2)S->Boards+=3;else Owned|=1<<Num;
  return;
 }
 if(Act!=1&&Act!=2)return;
 if(Cool>0||ReloadTime>0)return;
 FVector Start=Eye->GetComponentLocation(),Direction=Aim.Vector();
 bool Ranged=Tool>=2&&Tool<=5;
 if(Ranged&&Clip<=0){ReloadTime=Tool==5?2.24f:Tool==2?1.78f:1.25f;return;}
 if(Ranged&&Act==2)return;
 if(Ranged){Clip--;Shots++;}bool ConnectedShot=false,HeadshotShot=false;
 float Rate[]={.3f,.38f,.19f,.83f,.44f,.115f,.24f,.27f,.26f};Cool=Rate[Tool];
 FCollisionQueryParams Params(SCENE_QUERY_STAT(Shot),false,this);
 FHitResult H;FVector End=Start+Direction*(Ranged?4800:500);
 int Traces=Tool==3?8:1;
 for(int j=0;j<Traces;j++){
  FVector RayEnd=j?Start+FMath::VRandCone(Direction,.099f)*1800:End;
  bool Found=GetWorld()->LineTraceSingleByChannel(H,Start,RayEnd,ECC_Visibility,Params);
  if(!j&&Ranged)S->Impact(Start+Direction*64+FVector(0,0,-12),Found?H.ImpactPoint:End,Tool);
  if(!Found)continue;
  if(auto Ally=Cast<ARunner>(H.GetActor())){if(S->FriendlyFire&&Ally!=this&&Ally->Life>0&&Ally->Immunity<=0&&(Ranged||Tool==0)){int Damage[]={20,0,12,8,16,12};Ally->Life=FMath::Max(0,Ally->Life-Damage[Tool]);Ally->Recovery=0;if(Ally->Life==0){Ally->Bleed=25;Ally->Helping=false;Ally->GetCharacterMovement()->DisableMovement();}}continue;} if(AHollow* Z=Cast<AHollow>(H.GetActor())){
   int Damage[]={46,15,31,22,41,29,0,0,0};
   float Height=H.ImpactPoint.Z-Z->GetActorLocation().Z;
   bool Head=Ranged&&Height>52*Z->GetActorScale3D().Z;
   if(Z->Health>0){
    if(Ranged&&!ConnectedShot){Hits++;ConnectedShot=true;}if(Head&&!HeadshotShot){Headshots++;HeadshotShot=true;}Z->Hit(Damage[Tool]*(Head?2:1)*(4+Rank)/4,Direction);
    int Earn=(Head?40:10)*(S->Bonus>0?2:1);Personal+=Earn;S->Points+=Earn;
    if(Z->Health<=0){Eliminations++;Personal+=(Z->Kind==4?500:100)*S->Combo*(S->Bonus>0?2:1);}
   }
   if(Tool==4)for(TActorIterator<AHollow> It(GetWorld());It;++It)if(*It!=Z&&FVector::Dist(It->GetActorLocation(),H.ImpactPoint)<460)It->Hit(38,Direction);
   continue;
  }
  if(Tool==1&&S->Scrap>0&&S->Grid<250&&H.GetComponent()->ComponentHasTag(TEXT("1"))){S->Grid=FMath::Min(250,S->Grid+40);S->Scrap--;return;}
  if(Tool==0||Tool>=6){
   if(Act==1){
    for(int k=0;k<S->Parts.Num();k++)if(FVector::Dist(S->Parts[k].Point,H.ImpactPoint)<91){
     if(S->Parts[k].Kind==7)S->Torches++;else S->Boards++;S->Parts.RemoveAt(k);S->BuildParts();S->Network();break;
    }
   }else if(Tool>=6&&S->Parts.Num()<160){
    FVector P=H.ImpactPoint+H.ImpactNormal*48;
    P=FVector(P.X,P.Y,P.Z-50).GridSnap(100)+FVector(0,0,50);
    if(FVector::Dist2D(P,Gen)<149||FVector::Dist2D(P,Exit)<124)return;
    for(TActorIterator<ARunner> It(GetWorld());It;++It)if(FVector::Dist2D(P,It->GetActorLocation())<95)return;
    for(auto& Item:S->Parts)if(FVector::Dist(Item.Point,P)<84)return;
    int Cost=Tool==8?2:1;int32& Stock=Tool==7?S->Torches:S->Boards;if(Stock<Cost)return;
    Stock-=Cost;FPart B;B.Point=P;B.Kind=Tool;S->Parts.Add(B);S->BuildParts();S->Network();
   }
  }
 }
}
namespace Night {
static const TCHAR* GraphicsNames[]={TEXT("Low"),TEXT("High"),TEXT("Melt My GPU"),TEXT("Cinematic")};
static const TCHAR* EffectNames[]={TEXT("Bloom"),TEXT("Depth of field"),TEXT("Motion blur"),TEXT("Color grading"),TEXT("Sensor noise"),TEXT("Camera lens")};
struct FMenuRow {
 int Id;
 FString Caption;
 float X,Y,W,H;
 bool Enabled=true;
};
static TArray<FMenuRow> Rows(ARunner* P,AField* S){
 TArray<FMenuRow> R;
 auto Add=[&](int Id,FString Caption,float X,float Y,float W,float H=.057f,bool Enabled=true){R.Add(FMenuRow{Id,Caption,X,Y,W,H,Enabled});};
 if(S->Phase>=3){if(P->GetNetMode()!=NM_Client)Add(21,TEXT("Play another match"),.28,.59,.42);Add(20,TEXT("Leave session"),.28,.68,.42);return R;}
 if(P->Menu==8){Add(9,TEXT("Got it"),.40,.845,.20);return R;}
 if(P->Menu==7){
  Add(41,FString::Printf(TEXT("Quality / %s%s"),GraphicsNames[P->GraphicsPreset],P->GraphicsMemoryReduced?TEXT(" (reduced)"):TEXT("")),.316,.33,.36);
  for(int i=0;i<6;i++){
   Add(42+i,FString::Printf(TEXT("%s / %s"),EffectNames[i],P->PostEffects&(1<<i)?TEXT("ON"):TEXT("OFF")),.316+.185*(i%2),.405+.073*(i/2),.175,.057);
  }
  Add(48,P->ShowFPS?TEXT("FPS counter / ON"):TEXT("FPS counter / OFF"),.316,.64,.175);
  Add(50,P->FullMotion?TEXT("Body motion / FULL"):TEXT("Body motion / REDUCED"),.501,.64,.175);
  Add(9,TEXT("Back"),.316,.76,.36);
  return R;
 }
 if(P->Menu==4){
  Add(31,TEXT("-"),.566,.365,.048);Add(32,TEXT("+"),.627,.365,.048);
  Add(33,TEXT("-"),.566,.475,.048);Add(34,TEXT("+"),.627,.475,.048);
  Add(35,P->Invert?TEXT("Inverted"):TEXT("Normal"),.526,.585,.149);
  Add(37,TEXT("-"),.566,.641,.048,.047);Add(38,TEXT("+"),.627,.641,.048,.047);
  Add(39,TEXT("-"),.566,.696,.048,.047);Add(40,TEXT("+"),.627,.696,.048,.047);Add(36,TEXT("Reset"),.316,.76,.10);Add(49,TEXT("Graphics"),.426,.76,.13);Add(9,TEXT("Done"),.566,.76,.109);return R;
 }
 if(S->District<0){
  const bool Guest=P->GetNetMode()==NM_Client;
  if(Guest||P->Menu==6){
   Add(74,FString::Printf(TEXT("Display name / %s"),*P->LocalDisplayName),.064,.263,.344,.056);
   if(!Guest){
    Add(10,P->Invite.IsEmpty()?TEXT("Preparing invitation..."):TEXT("Copy lobby invitation"),.064,.342,.344,.069,!P->Invite.IsEmpty());
    const bool Ready=S->PlayerArray.Num()>=2;
    Add(11,Ready?TEXT("Choose district and start"):TEXT("Waiting for teammate"),.064,.425,.344,.069,Ready);
    Add(71,P->Endless?TEXT("Mode / Endless"):TEXT("Mode / Extraction"),.064,.52,.344,.06);
    Add(72,FString::Printf(TEXT("Difficulty / %s"),DifficultyNames[S->Difficulty]),.064,.59,.344,.06);
    Add(73,S->FriendlyFire?TEXT("Friendly fire / ON"):TEXT("Friendly fire / OFF"),.064,.66,.344,.06);
   }
   Add(9,Guest?TEXT("Leave lobby"):TEXT("Close lobby"),.064,.785,.344,.06);
   return R;
  }
  if(P->Menu==1){
   for(int32 Index=0;Index<UE_ARRAY_COUNT(MapChoices);Index++)Add(Index+1,FString::Printf(TEXT("0%d   %s"),Index+1,Maps[MapChoices[Index]]),.064,.30+Index*.102,.344,.079);
   Add(9,TEXT("Back"),.064,.785,.344,.06);
   const bool EndlessOnly=P->PreviewChoice==2;
   Add(71,EndlessOnly?TEXT("Mode / Endless only"):P->Endless?TEXT("Mode / Endless"):TEXT("Mode / Extraction"),.475,.655,.475,.06,!EndlessOnly);
   Add(72,FString::Printf(TEXT("Difficulty / %s"),DifficultyNames[S->Difficulty]),.475,.79,.475,.06);
  }else{
   Add(74,FString::Printf(TEXT("Display name / %s"),*P->LocalDisplayName),.064,.263,.344,.056);
   Add(1,TEXT("Solo survival"),.064,.345,.344,.07);
   Add(2,TEXT("Create co-op lobby"),.064,.43,.344,.07);
   Add(3,TEXT("Join lobby / pasted invite"),.064,.515,.344,.07);
   Add(75,TEXT("How to play"),.064,.60,.167,.07);Add(8,TEXT("Settings"),.241,.60,.167,.07);
   Add(70,TEXT("Update game"),.064,.785,.21,.06);
   Add(7,TEXT("Quit"),.287,.785,.121,.06);
   Add(71,P->Endless?TEXT("Mode / Endless"):TEXT("Mode / Extraction"),.51,.516,.418,.06);
   Add(72,FString::Printf(TEXT("Difficulty / %s"),DifficultyNames[S->Difficulty]),.51,.69,.418,.06);
  } }else if(P->Menu==2){
  Add(9,TEXT("Resume"),.321,.39,.358);Add(75,TEXT("How to play"),.321,.47,.358);Add(8,TEXT("Settings"),.321,.55,.358);
  Add(10,P->Invite.IsEmpty()?TEXT("Controls"):TEXT("Copy room invite"),.321,.63,.358);
  Add(20,TEXT("Leave session"),.321,.71,.358);
 }else if(P->Menu==3){
  const TCHAR* Names[]={TEXT("1   Heal             4"),TEXT("2   Torches       2"),TEXT("3   Boards         1"),TEXT("4   Shotgun"),TEXT("5   Arc Reel       12"),TEXT("6   Assault rifle")};
  for(int j=0;j<6;j++)Add(1+j,Names[j],.25+.258*(j%2),.377+.088*(j/2),.236,.067);
  Add(7,P->Rank==3?TEXT("Damage MAX"):FString::Printf(TEXT("7  Damage +25%%    %d"),8+4*P->Rank),.25,.67,.238);
  Add(9,TEXT("Close supply"),.509,.67,.234);
 }else if(P->Menu==5)Add(9,TEXT("Back"),.316,.715,.368);
 return R;
}
static void Options(ARunner* P,bool Save){
 auto Field=P->GetWorld()->GetGameState<AField>();
 if(Save){
  if(Field&&Field->District<0&&P->HasAuthority()&&!SavePlayerProfile(P->LocalDisplayName,true,P->Endless,Field->Difficulty))P->Status=TEXT("Could not save match preferences.");
  if(!P->GraphicsMemoryReduced)GConfig->SetInt(TEXT("NightShift"),TEXT("GraphicsPreset"),P->GraphicsPreset,GGameUserSettingsIni);
  GConfig->SetInt(TEXT("NightShift"),TEXT("PostEffects"),P->PostEffects,GGameUserSettingsIni);
  GConfig->SetBool(TEXT("NightShift"),TEXT("ShowFPS"),P->ShowFPS,GGameUserSettingsIni);
  GConfig->SetBool(TEXT("NightShift"),TEXT("FullMotion"),P->FullMotion,GGameUserSettingsIni);
  GConfig->SetInt(TEXT("NightShift"),TEXT("LookVersion"),15,GGameUserSettingsIni);
  GConfig->SetInt(TEXT("NightShift"),TEXT("Rain"),P->RainLevel,GGameUserSettingsIni);GConfig->SetInt(TEXT("NightShift"),TEXT("Music"),P->MusicLevel,GGameUserSettingsIni);
  GConfig->SetInt(TEXT("NightShift"),TEXT("Look"),P->Sensitivity,GGameUserSettingsIni);
  GConfig->SetInt(TEXT("NightShift"),TEXT("Aim"),P->AimPercent,GGameUserSettingsIni);
  GConfig->SetBool(TEXT("NightShift"),TEXT("Invert"),P->Invert,GGameUserSettingsIni);
  GConfig->Flush(false,GGameUserSettingsIni);
 }else{
  FConfigFile Profile=ReadPlayerProfile();
  if(!Profile.GetString(TEXT("Survivor"),TEXT("DisplayName"),P->LocalDisplayName))GConfig->GetString(TEXT("NightShift"),TEXT("DisplayName"),P->LocalDisplayName,GGameUserSettingsIni);
  FString TestName;if(FParse::Value(FCommandLine::Get(),TEXT("LitTestName="),TestName))P->LocalDisplayName=TestName;
  P->LocalDisplayName=CleanDisplayName(P->LocalDisplayName);P->SetDisplayName(P->LocalDisplayName);
  if(!Profile.GetBool(TEXT("Survivor"),TEXT("Endless"),P->Endless))GConfig->GetBool(TEXT("NightShift"),TEXT("Endless"),P->Endless,GGameUserSettingsIni);
  if(Field&&Field->District<0&&P->HasAuthority()){if(!Profile.GetInt(TEXT("Survivor"),TEXT("Difficulty"),Field->Difficulty))GConfig->GetInt(TEXT("NightShift"),TEXT("Difficulty"),Field->Difficulty,GGameUserSettingsIni);Field->Difficulty=FMath::Clamp(Field->Difficulty,0,3);Field->Marathon=P->Endless;}
  GConfig->GetInt(TEXT("NightShift"),TEXT("GraphicsPreset"),P->GraphicsPreset,GGameUserSettingsIni);
  P->GraphicsPreset=FMath::Clamp(P->GraphicsPreset,0,3);
  GConfig->GetInt(TEXT("NightShift"),TEXT("PostEffects"),P->PostEffects,GGameUserSettingsIni);
  P->PostEffects&=63;
  GConfig->GetBool(TEXT("NightShift"),TEXT("FullMotion"),P->FullMotion,GGameUserSettingsIni);
  // Settings saved before the body camera update start from its look once. Cards with
  // about 8 GB move up to the ray traced preset; Low stays Low.
  int32 LookVersion=0;GConfig->GetInt(TEXT("NightShift"),TEXT("LookVersion"),LookVersion,GGameUserSettingsIni);
  if(LookVersion<15){
   P->PostEffects|=0x3D;
   if(GDynamicRHI&&P->GraphicsPreset==1){FRHIMemoryStats Memory;RHIGetMemoryStats(Memory);if(Memory.BudgetLocal>6ull*1024*1024*1024)P->GraphicsPreset=2;}
  }
  GConfig->GetBool(TEXT("NightShift"),TEXT("ShowFPS"),P->ShowFPS,GGameUserSettingsIni);
  GConfig->GetInt(TEXT("NightShift"),TEXT("Music"),P->MusicLevel,GGameUserSettingsIni);P->MusicLevel=FMath::Clamp(P->MusicLevel,0,100);GConfig->GetInt(TEXT("NightShift"),TEXT("Rain"),P->RainLevel,GGameUserSettingsIni);P->RainLevel=FMath::Clamp(P->RainLevel,0,100);
  GConfig->GetInt(TEXT("NightShift"),TEXT("Look"),P->Sensitivity,GGameUserSettingsIni);
  GConfig->GetInt(TEXT("NightShift"),TEXT("Aim"),P->AimPercent,GGameUserSettingsIni);
  GConfig->GetBool(TEXT("NightShift"),TEXT("Invert"),P->Invert,GGameUserSettingsIni);
 }
 P->Sensitivity=FMath::Clamp(P->Sensitivity,25,1000);
 P->AimPercent=FMath::Clamp(P->AimPercent,15,150);
}
}

void ARunner::ApplyPresentation(){
 if(!BlackwoodPresentation)return;

 PresentationCVar(TEXT("r.ScreenPercentage"),GraphicsPreset==0?60:GraphicsPreset==1?77:100);
 PresentationCVar(TEXT("r.DynamicRes.FrameTimeBudget"),16.f);
 PresentationCVar(TEXT("r.DynamicRes.MinScreenPercentage"),GraphicsPreset>=2?62:55);
 PresentationCVar(TEXT("r.DynamicRes.MaxScreenPercentage"),GraphicsPreset>=2?100:77);
 PresentationCVar(TEXT("r.DynamicRes.OperationMode"),GraphicsPreset==0||GraphicsPreset==3?0:2);
 PresentationCVar(TEXT("r.RayTracing.Enable"),GraphicsPreset>=2?1:0);
 PresentationCVar(TEXT("r.Lumen.HardwareRayTracing"),GraphicsPreset>=2?1:0);
 PresentationCVar(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"),GraphicsPreset==0?32:GraphicsPreset==1?22:GraphicsPreset==2?16:8);
 PresentationCVar(TEXT("r.VolumetricFog.GridPixelSize"),GraphicsPreset==0?16:GraphicsPreset==1?10:GraphicsPreset==2?8:4);
 PresentationCVar(TEXT("r.VolumetricFog.GridSizeZ"),GraphicsPreset==0?48:GraphicsPreset==1?64:GraphicsPreset==2?80:128);
 PresentationCVar(TEXT("r.Lumen.Reflections.Allow"),GraphicsPreset==0?0:1);
 PresentationCVar(TEXT("r.Lumen.Reflections.DownsampleFactor"),GraphicsPreset>=2?1:2);
 PresentationCVar(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),GraphicsPreset==3?-1:GraphicsPreset==2?0:1);
 // Spend spare memory on full-size textures instead of streaming them in late.
 PresentationCVar(TEXT("r.Streaming.PoolSize"),GraphicsPreset==0?800:GraphicsPreset==1?1400:GraphicsPreset==2?2000:3200);
 PresentationCVar(TEXT("r.Streaming.FullyLoadUsedTextures"),GraphicsPreset==3?1:0);
 PresentationCVar(TEXT("r.TSR.History.ScreenPercentage"),GraphicsPreset==3?200:100);
 auto& PP=Eye->PostProcessSettings;
 PP.bOverride_bMegaLights=true;PP.bMegaLights=GraphicsPreset>=2;
 const bool Lens=(PostEffects&32)!=0,Graded=(PostEffects&8)!=0;
 PP.AutoExposureBias=-.8f;
 if(FParse::Param(FCommandLine::Get(),TEXT("LitTest"))){
  FParse::Value(FCommandLine::Get(),TEXT("ExposureBias="),PP.AutoExposureBias);
  FParse::Value(FCommandLine::Get(),TEXT("ExposureMin="),PP.AutoExposureMinBrightness);
  FParse::Value(FCommandLine::Get(),TEXT("ExposureMax="),PP.AutoExposureMaxBrightness);
 }
 // Physically based bloom: no threshold, so only light that is truly bright spreads.
 PP.bOverride_BloomMethod=true;PP.BloomMethod=BM_SOG;PP.bOverride_BloomThreshold=true;PP.BloomThreshold=-1;
 PP.BloomIntensity=PostEffects&1?.36f:0;
 // Reflections: ray traced from High up, screen space on Low.
 PP.bOverride_ReflectionMethod=true;PP.ReflectionMethod=GraphicsPreset==0?EReflectionMethod::ScreenSpace:EReflectionMethod::Lumen;
 PP.bOverride_ScreenSpaceReflectionQuality=true;PP.ScreenSpaceReflectionQuality=35;PP.bOverride_ScreenSpaceReflectionMaxRoughness=true;PP.ScreenSpaceReflectionMaxRoughness=.45f;
 PP.bOverride_LumenReflectionQuality=true;PP.LumenReflectionQuality=GraphicsPreset==3?2.f:1.f;
 PP.bOverride_LumenMaxRoughnessToTraceReflections=true;PP.LumenMaxRoughnessToTraceReflections=GraphicsPreset==3?.6f:GraphicsPreset==2?.42f:.32f;
 PP.bOverride_LumenRayLightingMode=true;PP.LumenRayLightingMode=GraphicsPreset==3?ELumenRayLightingModeOverride::HitLightingForReflections:ELumenRayLightingModeOverride::SurfaceCache;
 // Local exposure holds detail in lamps and dark doorways within the same frame.
 PP.bOverride_LocalExposureHighlightContrastScale=true;PP.LocalExposureHighlightContrastScale=Graded?.80f:1.f;
 PP.bOverride_LocalExposureShadowContrastScale=true;PP.LocalExposureShadowContrastScale=Graded?.88f:1.f;
 PP.bOverride_LocalExposureDetailStrength=true;PP.LocalExposureDetailStrength=Graded?1.08f:1.f;
 PP.bOverride_DepthOfFieldFocalDistance=true;
 PP.DepthOfFieldFocalDistance=PostEffects&2?600.f:0.f;
 PP.bOverride_DepthOfFieldFstop=true;
 PP.DepthOfFieldFstop=5.6f;
 PP.bOverride_MotionBlurAmount=true;
 // Per-pixel velocity, camera and objects alike, as from a 180 degree shutter at 30 frames.
 // The blur length follows real time, so it looks the same at any frame rate.
 PP.MotionBlurAmount=PostEffects&4?.5f:0.f;
 PP.bOverride_MotionBlurMax=true;PP.MotionBlurMax=4.f;
 PP.bOverride_MotionBlurTargetFPS=true;PP.MotionBlurTargetFPS=30;
 PP.bOverride_MotionBlurPerObjectSize=true;PP.MotionBlurPerObjectSize=0;
 PresentationCVar(TEXT("r.MotionBlurQuality"),PostEffects&4?(GraphicsPreset==0?2:GraphicsPreset==3?4:3):0);
 // A small sensor: muted colour, lifted blacks and a hard highlight roll-off.
 PP.ColorSaturation=Graded?FVector4(1,1,1,.80):FVector4(1,1,1,1);
 PP.bOverride_ColorContrast=true;PP.ColorContrast=Graded?FVector4(1,1,1,1.03):FVector4(1,1,1,1);
 PP.bOverride_ColorOffset=true;PP.ColorOffset=Graded?FVector4(.0012,.0017,.0021,0):FVector4(0,0,0,0);
 PP.bOverride_FilmToe=true;PP.FilmToe=Graded?.46f:.55f;
 PP.FilmShoulder=Graded?.20f:.26f;
 PP.FilmGrainIntensity=0;PP.VignetteIntensity=0;
 PP.bOverride_LensFlareIntensity=true;PP.LensFlareIntensity=0;
 PP.bOverride_SceneFringeIntensity=true;PP.SceneFringeIntensity=0;
 if(!LensMaterial)if(auto Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Bodycam/M_Lens.M_Lens"),nullptr,LOAD_NoWarn)){LensMaterial=UMaterialInstanceDynamic::Create(Base,this);PP.AddBlendable(LensMaterial,1);}
 LensWarp=Lens&&LensMaterial?.24f:0;
 if(LensMaterial){
  LensMaterial->SetScalarParameterValue(TEXT("Lens"),LensWarp);
  LensMaterial->SetScalarParameterValue(TEXT("Fringe"),Lens?.0042f:0);
  LensMaterial->SetScalarParameterValue(TEXT("Shade"),Lens?.62f:0);
  LensMaterial->SetScalarParameterValue(TEXT("Sharp"),Lens?.55f:0);
  LensMaterial->SetScalarParameterValue(TEXT("Noise"),PostEffects&16?.052f:0);
 }
 LightPoll=0;
 UE_LOG(LogTemp,Display,TEXT("BLACKWOOD graphics preset %d, internal screen percentage %.0f, hardware ray tracing %d"),GraphicsPreset,IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"))->GetFloat(),IConsoleManager::Get().FindConsoleVariable(TEXT("r.Lumen.HardwareRayTracing"))->GetInt());
}
void ARunner::Tick(float Dt){
 Super::Tick(Dt);
 if(Bones.Num()==11){
  float Speed=GetVelocity().Size2D();
  Pace+=Dt*Speed*.024f;
  float Swing=FMath::Clamp(Speed/450.f,0.f,1.f);
  Body->SetRelativeLocation(FVector(0,0,-GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+Swing*2*FMath::Cos(2*Pace)));
  float Bend=Life<=0?1.f:bIsCrouched?.55f:0.f;
  Body->SetRelativeLocation(FVector(0,0,-GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-Bend*43+Swing*2*FMath::Cos(2*Pace)));
  float Tilt=FMath::Clamp(float(FRotator::NormalizeAxis(GetBaseAimRotation().Pitch)),-48.f,52.f);
  float Load=ReloadTime>0?FMath::Sin(PI*ReloadTime/(Tool==5?2.24f:Tool==2?1.78f:1.25f)):0;
  if(!IsLocallyControlled()&&RemoteTool!=Tool){
   if(Carry){TArray<USceneComponent*> Old;Carry->GetChildrenComponents(true,Old);for(auto PartMesh:Old)PartMesh->DestroyComponent();Carry->DestroyComponent();}
   if(RemoteTool<0){auto Soft=Bulb(Bones[1],FVector(66,-24,85),FColor(200,220,239),155,9);Soft->SetVolumetricScatteringIntensity(0);}
   RemoteTool=Tool;Carry=Part<USceneComponent>(Bones[1]);
   if(Tool<6)Read(FString::Printf(TEXT("Carry%d"),Tool),Carry);
   else HeldItem(Carry,Tool,FVector(6,0,0));
   TArray<USceneComponent*> Pieces;Carry->GetChildrenComponents(true,Pieces);
   for(auto Child:Pieces)if(auto Prim=Cast<UPrimitiveComponent>(Child))Prim->SetOwnerNoSee(true);
   UE_LOG(LogTemp,Display,TEXT("Partner gear %d parts %d"),Tool,Pieces.Num());
  }
  if(Carry){
   Carry->SetRelativeLocation(FVector(43,5,41-10*Load));
   Carry->SetRelativeRotation(FRotator(9+Tilt*.63+12*Load,-5,-21*Load));
   Carry->SetVisibility(Life>0,true);
  }
  Bones[1]->SetRelativeRotation(FRotator(-9-4*Swing+Tilt*.37-24*Bend,2*Swing*FMath::Sin(Pace),0));
  Bones[2]->SetRelativeRotation(FRotator(FMath::Clamp(FRotator::NormalizeAxis(GetBaseAimRotation().Pitch),-50.,50.)+7,0,0));
  for(int n=0;n<2;n++){
   float D=n?-1:1;
   Bones[3+4*n]->SetRelativeRotation(FRotator(Bend*68+Swing*(10+34*D*FMath::Sin(Pace)),0,0));
   Bones[4+4*n]->SetRelativeRotation(FRotator(-Bend*126-42*Swing*FMath::Max(0.f,D*FMath::Cos(Pace)),0,0));
   Bones[5+4*n]->SetRelativeRotation(FRotator((n?24:43)+Tilt*.26-12*Load,n?-19:24,0));
   Bones[6+4*n]->SetRelativeRotation(FRotator((n?74:49)+Tilt*.42,25*D,0));
   if(Carry&&Life>0){
    auto Upper=Bones[5+n*4];auto Lower=Bones[6+n*4];
    FVector Start=Upper->GetComponentLocation();
    FVector Grip=Carry->GetComponentTransform().TransformPosition(FVector(n?0:Tool==2?3:12,n?2:-3,-4));
    FVector Axis=(Grip-Start).GetSafeNormal();
    FVector Out=Body->GetComponentTransform().TransformVectorNoScale(FVector(-.2,n?.55:-.55,-1));
    FVector Side=(Out-Axis*FVector::DotProduct(Out,Axis)).GetSafeNormal();
    float Distance=FMath::Clamp(float((Grip-Start).Size()),5.f,60.f);
    FVector Elbow=Start+Axis*Distance*.5+Side*FMath::Sqrt(FMath::Max(0.f,930.f-Distance*Distance*.25f));
    Upper->SetWorldRotation(FQuat::FindBetweenNormals(FVector::DownVector,(Elbow-Start).GetSafeNormal()));
    Lower->SetWorldLocation(Elbow);
    Lower->SetWorldRotation(FQuat::FindBetweenNormals(FVector::DownVector,(Grip-Elbow).GetSafeNormal()));
   }
  }
 }
 if(HasAuthority()){
  Cool-=Dt;
  if(ReloadTime>0){
   ReloadTime-=Dt;
   if(ReloadTime<=0){int Size[]={0,0,12,6,8,30,0,0,0};Clip=Size[Tool];ReloadTime=0;}
  }
 }
 auto PC=Cast<APlayerController>(Controller);if(!PC||!PC->IsLocalController())return;
 auto S=GetWorld()->GetGameState<AField>();if(!S)return;
 if(!PendingDirectory.IsEmpty()&&Dir.IsEmpty()){Dir=PendingDirectory;PendingDirectory.Reset();Relay=PendingHandle;Travelled=true;Joining=false;Status=TEXT("Co-op");if(GetNetMode()==NM_Standalone){StopRoom();Travelled=false;Status=TEXT("Connection failed. Copy a new invite.");}}
 ReadRoom();
 if(LastHealth>Life){DamageTime=1;Trauma=1;}
 LastHealth=Life;DamageTime=FMath::Max(0.f,DamageTime-Dt*1.65f);
 auto Held=[&](FKey K){return PC->IsInputKeyDown(K);};
 auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
 FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
 if(Press(EKeys::F11))PC->ConsoleCommand(TEXT("fullscreen"));
 if(Press(EKeys::I)&&!Invite.IsEmpty())FPlatformApplicationMisc::ClipboardCopy(*Invite);
 if(!OptionsReady){Options(this,false);OptionsReady=true;}
 if(S->District>=0&&!BlackwoodPresentation){
  BlackwoodPresentation=true;
  if(WeaponFill){WeaponFill->SetIntensity(170);WeaponFill->SetSourceRadius(34);}
  // Weapon-mounted light, already on when the night starts.
  Lamp->SetIntensity(15000);
  Lamp->SetAttenuationRadius(4600);Lamp->SetOuterConeAngle(35);Lamp->SetInnerConeAngle(30);
  Lamp->SetLightColor(FLinearColor(1,.955,.87));
  Lamp->SetVolumetricScatteringIntensity(.7f);
  Lamp->SetSourceRadius(1.5f);
  ContactShadow(Lamp,10);
  if(auto Beam=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Bodycam/M_Beam.M_Beam"),nullptr,LOAD_NoWarn))Lamp->SetLightFunctionMaterial(Beam);
  Lamp->SetVisibility(!FParse::Param(FCommandLine::Get(),TEXT("NoLamp")));
  int32 PreviewPreset=GraphicsPreset;
  if(FParse::Value(FCommandLine::Get(),TEXT("BlackwoodPreset="),PreviewPreset))GraphicsPreset=FMath::Clamp(PreviewPreset,0,3);
  FParse::Value(FCommandLine::Get(),TEXT("PostEffects="),PostEffects);
  ApplyPresentation();
 }
 if(BlackwoodPresentation&&GraphicsPreset>0&&GDynamicRHI&&(GraphicsMemoryPoll-=Dt)<=0){
  GraphicsMemoryPoll=2.f;
  FRHIMemoryStats Memory;
  RHIGetMemoryStats(Memory);
  // Leave headroom for new shadow, fog, and ray tracing resources as the horde grows.
  if(Memory.BudgetLocal>0&&Memory.AvailableLocal<384ull*1024*1024){
   GraphicsPreset--;
   GraphicsMemoryReduced=true;
   GraphicsMemoryPoll=8.f;
   ApplyPresentation();
   UE_LOG(LogTemp,Warning,TEXT("BLACKWOOD graphics memory fallback: %llu MB available of %llu MB, preset %d"),Memory.AvailableLocal/(1024*1024),Memory.BudgetLocal/(1024*1024),GraphicsPreset);
  }
 }
 if(BlackwoodPresentation&&(LightPoll-=Dt)<=0){LightPoll=1.5f;ShadowLights();}
 if(BlackwoodPresentation&&(AcousticPoll-=Dt)<=0){
  AcousticPoll=.24f;
  const FVector Ear=Eye->GetComponentLocation();
  FHitResult Ceiling;
  FCollisionQueryParams Query(SCENE_QUERY_STAT(BlackwoodRoom),false,this);
  int32 NextRoom=0;
  if(GetWorld()->LineTraceSingleByChannel(Ceiling,Ear,Ear+FVector(0,0,460),ECC_Visibility,Query)){
   NextRoom=BlackwoodFootstep(GetActorLocation(),0).Contains(TEXT("Wood"))?1:2;
  }
  if(AcousticRoom!=NextRoom){
   AcousticRoom=NextRoom;
   if(!AcousticRoom)UGameplayStatics::DeactivateReverbEffect(this,TEXT("BlackwoodInterior"));
   else{
    RoomReverb=NewObject<UReverbEffect>(this);
    RoomReverb->DecayTime=AcousticRoom==1?.62f:1.22f;
    RoomReverb->GainHF=AcousticRoom==1?.54f:.79f;
    RoomReverb->Density=.8f;RoomReverb->Diffusion=.8f;
    RoomReverb->ReflectionsGain=.18f;RoomReverb->Gain=.42f;
    UGameplayStatics::ActivateReverbEffect(this,RoomReverb,TEXT("BlackwoodInterior"),1,.45f,.35f);
   }
  }
 }
 FrameSeconds=FMath::FInterpTo(FrameSeconds,Dt,Dt,3);
 bool Visible=S->District<0||Menu!=0||S->Phase>=3;
 if(!MouseReady||PC->bShowMouseCursor!=Visible){
  MouseReady=true;PC->bShowMouseCursor=Visible;
  if(Visible){
   FInputModeGameAndUI Mode;
   Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
   Mode.SetHideCursorDuringCapture(false);PC->SetInputMode(Mode);
  }else{
   PC->SetInputMode(FInputModeGameOnly());
   WaitRelease=true;Hover=0;return;
  }
 }
 if(NameEditor.IsValid())return;
 int Click=0;
 if(Visible){
  int Width=0,Height=0;PC->GetViewportSize(Width,Height);
  const int PreviousHover=Hover;
  float X=0,Y=0;Hover=0;
  if(PC->GetMousePosition(X,Y)&&Width>0&&Height>0){
   X/=Width;Y/=Height;
   for(auto& Row:Rows(this,S))if(X>=Row.X&&X<Row.X+Row.W&&Y>=Row.Y&&Y<Row.Y+Row.H){Hover=Row.Enabled?Row.Id:0;break;}
   if(Menu==1&&Hover>=1&&Hover<=3)PreviewChoice=Hover-1;
  }
  if(Hover&&Hover!=PreviousHover)if(auto Cue=CombatRecording(TEXT("MenuHover")))UGameplayStatics::PlaySound2D(this,Cue,1.6f);
  if(Press(EKeys::LeftMouseButton)){
   Click=Hover;
   if(Click)if(auto Cue=CombatRecording(TEXT("MenuSelect")))UGameplayStatics::PlaySound2D(this,Cue,1.8f);
   UE_LOG(LogTemp,Display,TEXT("MENU action %d"),Click);
  }
  if(S->Phase<3&&!Patch.IsValid()){
   if(Menu==7){
    if(Click==9||Press(EKeys::Escape)||Press(EKeys::Enter)){Menu=4;return;}
    if(Click==41){GraphicsPreset=(GraphicsPreset+1)%4;GraphicsMemoryReduced=false;GraphicsMemoryPoll=0;}
    if(Click>=42&&Click<=47)PostEffects^=1<<(Click-42);
    if(Click==48)ShowFPS=!ShowFPS;
    if(Click==50)FullMotion=!FullMotion;
    if((Click>=41&&Click<=48)||Click==50){Options(this,true);ApplyPresentation();}
    return;
   }
   if(Menu==4&&Click==49){Menu=7;return;}
   if(Menu==4||Menu==5||Menu==8){
    if(Click==9||Press(EKeys::Escape)||Press(EKeys::Enter)){if(Menu==8){GConfig->SetBool(TEXT("NightShift"),TEXT("GuideSeen"),true,GGameUserSettingsIni);GConfig->Flush(false,GGameUserSettingsIni);}Menu=S->District<0?0:2;return;}
    if(Menu==4){
     if(Click==31||Press(EKeys::Left))Sensitivity-=25;
     if(Click==32||Press(EKeys::Right))Sensitivity+=25;
     if(Click==33||Press(EKeys::Down))AimPercent-=5;
     if(Click==34||Press(EKeys::Up))AimPercent+=5;
     if(Click==35)Invert=!Invert;
     if(Click==37||Click==38)RainLevel=FMath::Clamp(RainLevel+(Click==37?-5:5),0,100);
     if(Click==39||Click==40)MusicLevel=FMath::Clamp(MusicLevel+(Click==39?-5:5),0,100);if(Click==36){MusicLevel=55;RainLevel=15;Sensitivity=325;AimPercent=75;Invert=false;}
     if(Click>=31||Press(EKeys::Left)||Press(EKeys::Right)||Press(EKeys::Up)||Press(EKeys::Down)){
      Sensitivity=FMath::Clamp(Sensitivity,25,1000);AimPercent=FMath::Clamp(AimPercent,15,150);Options(this,true);
     }
    }
    return;
   }
   if(Click==75){Menu=8;return;}
   if(Click==8||(S->District<0&&Menu==0&&Press(EKeys::Four))){Menu=4;return;}
  }
 }
 if(S->District<0){
  // First launch opens the guide once.
  if(!GuideChecked&&GetNetMode()==NM_Standalone&&(!FParse::Param(FCommandLine::Get(),TEXT("LitGuidePage"))||GetWorld()->GetTimeSeconds()>2)){
   GuideChecked=true;bool Seen=false;GConfig->GetBool(TEXT("NightShift"),TEXT("GuideSeen"),Seen,GGameUserSettingsIni);
   if(FParse::Param(FCommandLine::Get(),TEXT("LitGuidePage"))||(!Seen&&Menu==0&&!FString(FCommandLine::Get()).Contains(TEXT("-Lit")))){Menu=8;if(Seen||FParse::Param(FCommandLine::Get(),TEXT("LitGuidePage")))PC->ConsoleCommand(TEXT("shot showui"));return;}
  }
  if(FParse::Param(FCommandLine::Get(),TEXT("LitMenuTest"))&&GetWorld()->GetTimeSeconds()>2&&Choice==0){
   Choice++;
   int32 PreviewIndex=0;
   if(FParse::Value(FCommandLine::Get(),TEXT("LitMenuMap="),PreviewIndex)){Menu=1;PreviewChoice=FMath::Clamp(PreviewIndex,0,2);}
   FParse::Value(FCommandLine::Get(),TEXT("LitMenuPage="),Menu);
   if(FParse::Param(FCommandLine::Get(),TEXT("LitNameEditorTest")))OpenNameEditor();
   if(FParse::Param(FCommandLine::Get(),TEXT("LitNameSaveTest"))){OpenNameEditor();if(NameInput.IsValid()){NameInput->SetText(FText::FromString(TEXT("Raven Scout")));CloseNameEditor(true);UE_LOG(LogTemp,Display,TEXT("MENU name saved: %s"),*LocalDisplayName);}}
   UE_LOG(LogTemp,Display,TEXT("LIT TEST mouse visible %d, menu %d, preview %d"),int(PC->bShowMouseCursor),Menu,PreviewChoice);
   PC->ConsoleCommand(TEXT("shot showui"));
  }
  GetCharacterMovement()->DisableMovement();
  if(Patch.IsValid()){
   FString Message; if(FFileHelper::LoadFileToString(Message,*(PatchPath/TEXT("status.txt")))&&!Message.IsEmpty()){if(Message!=Status)UE_LOG(LogTemp,Display,TEXT("Update result %s"),*Message);Status=Message;}
   if(Status==TEXT("Installing update")){PC->ConsoleCommand(TEXT("quit"));return;}
   if(!FPlatformProcess::IsProcRunning(Patch)){FPlatformProcess::CloseProc(Patch);Patch.Reset();IFileManager::Get().Delete(*(PatchPath/TEXT("StayUpdate.exe")));}return;
  }
  if(Click==74){OpenNameEditor();return;}
  if(Press(EKeys::Escape)||Click==9){if(Menu==1&&GetNetMode()==NM_ListenServer){Menu=6;return;}if(GetNetMode()!=NM_Standalone){StopRoom();UGameplayStatics::OpenLevel(this,TEXT("/Game/Night/DriveIn"));return;}StopRoom();Menu=0;Status.Reset();return;}
  if(GetNetMode()==NM_Client)return;
  if(GetNetMode()==NM_ListenServer&&Menu==0){Host=true;Menu=6;StartRoom(true);}
  if(Click==71){Endless=!Endless;S->Marathon=Endless;Options(this,true);S->ForceNetUpdate();return;}
  if(Click==72){S->Difficulty=(S->Difficulty+1)%4;Options(this,true);S->ForceNetUpdate();return;}
  if(Menu==6){
   if(Click==73){S->FriendlyFire=!S->FriendlyFire;S->ForceNetUpdate();}
   if(Click==10&&!Invite.IsEmpty()){FPlatformApplicationMisc::ClipboardCopy(*Invite);Status=TEXT("Invitation copied. Share privately with your teammate.");}
   if(Click==11&&S->PlayerArray.Num()>=2){Menu=1;PreviewChoice=0;}
   if(FParse::Param(FCommandLine::Get(),TEXT("LitMenuLobbyTest"))&&S->PlayerArray.Num()==2&&Choice==0){Choice++;PC->ConsoleCommand(TEXT("shot showui"));}
   if(FParse::Param(FCommandLine::Get(),TEXT("LitLobbyTest"))&&S->PlayerArray.Num()==2){S->Marathon=true;if(FParse::Param(FCommandLine::Get(),TEXT("LitRankTest")))S->Difficulty=3;S->BeginNight(6);Menu=0;}
   return;
  }
  if(Menu==0){   if((Click==70||(FParse::Param(FCommandLine::Get(),TEXT("LitUpdateCheck"))&&PatchPath.IsEmpty()))&&!Joining){
    PatchPath=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Updates")/FGuid::NewGuid().ToString());
    IFileManager::Get().MakeDirectory(*PatchPath,true);
    FString Bin=FPaths::ConvertRelativePathToFull(FPlatformProcess::BaseDir()/FString(TEXT("Tools/StayUpdate.exe")));
    FString Temp=PatchPath/TEXT("StayUpdate.exe");
    if(IFileManager::Get().Copy(*Temp,*Bin)==COPY_OK){
     FString Args=FString::Printf(TEXT("%u"),FPlatformProcess::GetCurrentProcessId());
     Patch=FPlatformProcess::CreateProc(*Temp,*Args,true,true,true,nullptr,0,*PatchPath,nullptr);
    }
    Status=Patch.IsValid()?TEXT("Checking GitHub ..."):TEXT("Updater unavailable");return;
   }
   if(Press(EKeys::One)||Click==1){StopRoom();Menu=1;PreviewChoice=0;Host=false;}
   if(Press(EKeys::Two)||Click==2||FParse::Param(FCommandLine::Get(),TEXT("LitLocalHost"))){StopRoom();UGameplayStatics::OpenLevel(this,FName(TEXT("/Game/Night/DriveIn")),true,TEXT("listen?lobby"));return;}
   if(Press(EKeys::Three)||Click==3||FParse::Param(FCommandLine::Get(),TEXT("LitLocalGuest")))StartRoom(false);
   if(Press(EKeys::Q)||Click==7)PC->ConsoleCommand(TEXT("quit"));
  }else if(Menu==1){
   for(int ChoiceIndex=0;ChoiceIndex<UE_ARRAY_COUNT(MapChoices);ChoiceIndex++)if(Press(Keys[ChoiceIndex])||Click==ChoiceIndex+1||(ChoiceIndex==1&&FParse::Param(FCommandLine::Get(),TEXT("LitLocalHost")))){ const int j=MapChoices[ChoiceIndex];
    if(Host){
     if(S->PlayerArray.Num()<2){Menu=6;Status=TEXT("Your teammate disconnected.");return;}
     S->Marathon=Endless||j==6;S->BeginNight(j);Menu=0;return;
    }
    S->Marathon=Endless||j==6;S->BeginNight(j);Menu=0;break;
   }
  }
  return;
 }
 if(Life>0&&GetCharacterMovement()->MovementMode==MOVE_None)GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 if(GetNetMode()==NM_ListenServer&&Dir.IsEmpty()&&GetWorld()->URL.HasOption(TEXT("arena"))&&!FParse::Param(FCommandLine::Get(),TEXT("OfflineTest")))StartRoom(true);
 if(S->Phase>=3){
  if((Click==21||Press(EKeys::Enter))&&HasAuthority()){TArray<AHollow*> Old;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)Old.Add(*Z);for(auto Z:Old)Z->Destroy();S->Wave=0;S->Clock=45;S->Phase=0;S->Points=0;S->Kills=0;S->Grid=250;S->Scrap=8;S->Boards=16;S->Torches=6;S->Pulse=0;S->Bonus=0;S->Combo=0;S->Chain=0;S->Parts.Reset();S->BuildParts();S->Network();int Index=0;for(TActorIterator<ARunner> P(GetWorld());P;++P){P->Life=100;P->Personal=0;P->Shots=0;P->Hits=0;P->Headshots=0;P->Eliminations=0;P->Rank=0;P->Owned=47;P->Tool=2;P->Clip=12;P->Rounds={0,0,12,6,8,30};P->ReloadTime=0;P->Bleed=0;P->Aid=0;P->Helping=false;P->Immunity=3;P->Recovery=0;P->SetActorLocation(FVector(-800,162*Index++,100),false,nullptr,ETeleportType::TeleportPhysics);P->GetCharacterMovement()->SetMovementMode(MOVE_Walking);}Menu=0;return;}if(Click==20||Press(EKeys::Escape)){StopRoom();UGameplayStatics::OpenLevel(this,TEXT("/Game/Night/DriveIn"));}
  return;
 }
 if(Press(EKeys::Escape)){Menu=Menu==0?2:0;return;}
 if(Menu==2){
  if(Click==20||Press(EKeys::Q)){StopRoom();UGameplayStatics::OpenLevel(this,TEXT("/Game/Night/DriveIn"));return;}
  if(Click==10){if(Invite.IsEmpty())Menu=5;else{FPlatformApplicationMisc::ClipboardCopy(*Invite);Status=TEXT("Invite copied");}}
  if(Click==9||Press(EKeys::Enter))Menu=0;
  return;
 }
 bool Assist=Life>0&&Menu==0&&Held(EKeys::V);
 if(Assist!=LastAssist){Use(Assist?60:61,FRotator::ZeroRotator);LastAssist=Assist;}
 if(Life<=0){
  Menu=0;View->SetVisibility(false,true);
  EyeHeight=FMath::FInterpTo(EyeHeight,26,Dt,5);Eye->SetRelativeLocation(FVector(0,0,EyeHeight-GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
  Eye->SetWorldRotation(FMath::RInterpTo(Eye->GetComponentRotation(),FRotator(6,PC->GetControlRotation().Yaw,58),Dt,4));
  return;
 }View->SetVisibility(true,true);
 if(Press(EKeys::E)&&(Menu==3||FVector::Dist(GetActorLocation(),Bench)<460)){Menu=Menu==3?0:3;return;}
 if(Menu==3){if(Click==9)Menu=0;else for(int j=0;j<7;j++)if(Press(Keys[j])||Click==j+1)Use(40+j,FRotator::ZeroRotator);return;}
 if(WaitRelease){if(Held(EKeys::LeftMouseButton)||Held(EKeys::RightMouseButton))return;WaitRelease=false;}

 if(GetActorLocation().Z<-550)SetActorLocation(FVector(-800,0,104),false,nullptr,ETeleportType::TeleportPhysics);
 float X,Y;PC->GetInputMouseDelta(X,Y);
 float PreviewAngle=0;if(FParse::Value(FCommandLine::Get(),TEXT("Lens="),PreviewAngle)){float PreviewPitch=-5;FParse::Value(FCommandLine::Get(),TEXT("LensPitch="),PreviewPitch);PC->SetControlRotation(FRotator(PreviewPitch,PreviewAngle,0));}
 float Gain=.115f*Sensitivity*.01f*FMath::Lerp(1.f,AimPercent*.01f,Zoom);FRotator Aim=PC->GetControlRotation();Aim.Yaw+=X*Gain;Aim.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Aim.Pitch)+Y*Gain*(Invert?-1.f:1.f),-88.,88.);Aim.Roll=0;
 // Recoil climbs and settles back on its own.
 {const float Before=Punch;Punch=FMath::FInterpTo(Punch,PunchTarget,Dt,26);PunchTarget=FMath::FInterpTo(PunchTarget,0,Dt,7);Aim.Pitch=FMath::Clamp(Aim.Pitch+Punch-Before,-88.,88.);}
 PC->SetControlRotation(Aim);
 LeadYaw+=X*Gain;LeadPitch+=Y*Gain*(Invert?-1.f:1.f);
 const FRotator Flat(0,Aim.Yaw,0);
 float Forward=int(Held(EKeys::W))-int(Held(EKeys::S));
 float Right=int(Held(EKeys::D))-int(Held(EKeys::A));
 const float Clock=GetWorld()->GetTimeSeconds();
 const bool Rehearse=(GetNetMode()==NM_Standalone||GetNetMode()==NM_Client)&&FParse::Param(FCommandLine::Get(),TEXT("BodycamTest"));
 if(Rehearse){ // walk, sprint, strafe, turn and fire without a person at the keyboard
  Forward=Clock>2&&Clock<9?1:0;Right=Clock>7?FMath::Sign(FMath::Sin(Clock*2)):0;
  const float Swing=FMath::Cos(Clock*1.7f)*70*Dt;LeadYaw+=Swing;Aim.Yaw+=Swing;PC->SetControlRotation(Aim);Immunity=2;
 }
 AddMovementInput(Flat.Vector(),Forward);
 AddMovementInput(FRotationMatrix(Flat).GetUnitAxis(EAxis::Y),Right);
 {
  const bool Sprint=(Held(EKeys::LeftShift)||(Rehearse&&Clock>4.5f&&Clock<7))&&Forward>0&&Zoom<.3f;
  const uint8 Want=Sprint?1:Zoom>.5f?2:Forward<0?3:0;
  if(Want!=GaitMode){ApplyGait(Want);if(!HasAuthority())SetGait(Want);}
 }
 if(Held(EKeys::LeftControl))Crouch();else UnCrouch();
 if(Press(EKeys::SpaceBar))Jump();if(!Held(EKeys::SpaceBar))StopJumping();
 if(Press(EKeys::F))Lamp->ToggleVisibility();
 if(Press(EKeys::N))Use(20,Aim);
 if(Press(EKeys::R))Use(10,Aim);
 for(int j=0;j<9;j++)if(Press(Keys[j]))Use(30+j,Aim);
 if(Press(EKeys::MouseScrollUp)||Press(EKeys::MouseScrollDown)){
  int T=Tool;do{T=(T+(Press(EKeys::MouseScrollUp)?1:8))%9;}while(T<6&&!(Owned&(1<<T)));Use(T+30,Aim);
 }
 if(Shown!=Tool)BuildWeapon();
 if(FParse::Param(FCommandLine::Get(),TEXT("PartnerStudy"))&&FParse::Param(FCommandLine::Get(),TEXT("LitLocalHost"))&&GetNetMode()==NM_ListenServer){for(TActorIterator<ARunner> It(GetWorld());It;++It)if(*It!=this){It->SetActorLocation(GetActorLocation()+FVector(268,-75,0));It->SetActorRotation(FRotator(0,113,0));}}
 float Rate[]={.31f,.39f,.20f,.84f,.46f,.13f,.26f,.29f,.28f};
 LocalDelay-=Dt;
 if(LocalDelay<=0&&ReloadTime<=0&&(Held(EKeys::LeftMouseButton)||(Tool>=6&&Held(EKeys::RightMouseButton))||(Rehearse&&Clock>9.6f&&Clock<11))){
  const bool Live=Tool>=2&&Tool<6&&Clip>0;
  Use(Held(EKeys::RightMouseButton)&&!Held(EKeys::LeftMouseButton)?2:1,Aim);LocalDelay=Rate[Tool];Kick=Tool>=2&&Tool<6&&!Live?0:1;
  if(Live){
   static const float Climb[]={0,0,.95f,2.9f,.8f,.50f};
   PunchTarget=FMath::Min(PunchTarget+Climb[Tool]*(1-.3f*Zoom),5.f);LeadYaw+=FMath::FRandRange(-.35f,.35f);Trauma=FMath::Min(1.f,Trauma+(Tool==3?.62f:Tool==5?.24f:.34f));
  }
 }
 const bool Gun=Tool>=2&&Tool<6;
 Zoom=FMath::FInterpTo(Zoom,Gun&&(Held(EKeys::RightMouseButton)||FParse::Param(FCommandLine::Get(),TEXT("TestOptic")))&&ReloadTime<=0?1.f:0.f,Dt,16);
 const float Rapid=GetVelocity().Size2D();const bool OnGround=GetCharacterMovement()->IsMovingOnGround();
 if(OnGround&&Rapid>60)Gait+=Dt*PI/FMath::Clamp(175.f/Rapid,.28f,.56f);
 const bool Footfall=FMath::FloorToInt(Gait/PI)!=LastFootfall;LastFootfall=FMath::FloorToInt(Gait/PI);
 if(S->District>=0&&Menu==0&&Footfall){if(S->District==6){
   auto Recording=BlackwoodSound(BlackwoodFootstep(GetActorLocation(),FootVariant++));
   if(Recording)UGameplayStatics::PlaySound2D(this,Recording,.17f,RecordingPitch(this,.94f,1.06f));
   else PlayStep(this,CreateAtmosphere(this,2),.17f);
  }else PlayStep(this,CreateAtmosphere(this,2),.17f);} Step+=Dt*(1.4+GetVelocity().Size2D()*.017);Kick=FMath::Max(0.f,Kick-7*Dt);
 float Duration=Tool==5?2.24f:Tool==2?1.78f:1.25f;
 if(HasAuthority()||ReloadTime<=0||FMath::Abs(SmoothReload-ReloadTime)>.14f)SmoothReload=ReloadTime;
 else SmoothReload=FMath::Max(0.f,FMath::FInterpTo(SmoothReload-Dt,ReloadTime,Dt,4.f));
 float T=FMath::Clamp(1.f-SmoothReload/Duration,0.f,1.f);
 if(GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("LitTest")))FParse::Value(FCommandLine::Get(),TEXT("Pose="),T);
 auto Ease=[T](float A,float B){float Q=FMath::Clamp((T-A)/(B-A),0.f,1.f);return Q*Q*(3-2*Q);};
 bool Detailed=Tool==2||Tool==5;
 float Arc=Detailed?Ease(0,.21)-Ease(.78,1):FMath::Sin(T*PI);
 float Pull=Ease(.2,.41)-Ease(.48,.71),Seat=Ease(.675,.718)-Ease(.718,.76);
 float Reach=Ease(.03,.194)-Ease(.735,.98),Cycle=Ease(.745,.815)-Ease(.815,.86);
 if(Detailed){
  bool Long=Tool==5;
  FVector Mag(-Pull*(Long?5:1),-Pull*4,-Pull*(Long?31:24)+Seat*1.3);
  FVector Hand=Long?FVector(-24,-1,-9):FVector(-.8,1,-6);
  for(auto Piece:View->GetAttachChildren()){
   if(Piece->ComponentHasTag(TEXT("Support"))){
    FRotator R(0,-8*Reach,-14*Reach);
    FVector Palm=Long?FVector(37,-2,-2):FVector(1,-2,-3);
    Piece->SetRelativeLocationAndRotation(Palm-R.RotateVector(Palm)+Hand*Reach+Mag+FVector(0,-7,1)*FMath::Sin(Reach*PI),R);
   }else if(Piece->ComponentHasTag(TEXT("Magazine")))Piece->SetRelativeLocation(Mag);
   else if(Piece->ComponentHasTag(TEXT("Action")))Piece->SetRelativeLocation(FVector(-(Long?6:3)*(Cycle+Kick*.7),0,0));
  }
 }
 FVector P=FMath::Lerp(FVector(53,17.2,-24.9),FVector(43.5,0,-13.5),Zoom);
 if(Tool==2)P=FMath::Lerp(FVector(43,13,-16),FVector(41,0,-6.3),Zoom);
 if(Tool==5)P=FMath::Lerp(FVector(44,15,-19),FVector(35,0,-13.5),Zoom);
 if(FParse::Param(FCommandLine::Get(),TEXT("StudyRifle"))&&GetNetMode()==NM_Standalone){Tool=5;Owned|=32;}
 P+=FVector(-5*Kick,(Detailed?-6:5)*Arc+.6*FMath::Sin(Step)*(1-Zoom),(Detailed?6:-13)*Arc+.42*FMath::Cos(Step*2)*(1-Zoom));
 SwayX=FMath::FInterpTo(SwayX,FMath::Clamp(X*.12f,-1.7f,1.7f),Dt,10);
 SwayY=FMath::FInterpTo(SwayY,FMath::Clamp(Y*.12f,-1.6f,1.6f),Dt,10);
 P+=FVector(0,-SwayX,-SwayY)*(1-Zoom);
 // The camera is strapped to a body: it trails the weapon, rolls with each stride,
 // sinks on landing and shakes with recoil. Shots always follow the weapon.
 {
  const float Step30=FMath::Min(Dt,.034f),Weight=(FullMotion?1.f:.3f)*(1-.6f*Zoom);
  const FVector Local=Flat.UnrotateVector(GetVelocity());
  const float Follow=FMath::Exp(-Step30*FMath::Lerp(7.5f,24.f,Zoom));
  const float Range=FullMotion?1.f:.35f;
  LeadYaw=FMath::Clamp(LeadYaw*Follow,-8.5f*Range,8.5f*Range);LeadPitch=FMath::Clamp(LeadPitch*Follow,-5.5f*Range,5.5f*Range);
  StrideAmount=FMath::FInterpTo(StrideAmount,OnGround?FMath::Clamp(Rapid/700.f,0.f,1.f):0,Step30,6);
  Lean=FMath::FInterpTo(Lean,FMath::Clamp(float(Local.Y)/430.f,-1.f,1.f)*1.9f+LeadYaw*.22f,Step30,5);
  Surge=FMath::FInterpTo(Surge,FMath::Clamp((float(Local.X)-LastForward)/FMath::Max(Dt,.001f)/1500.f,-1.f,1.f)*1.7f,Step30,5);LastForward=Local.X;
  if(OnGround&&!Grounded)DipSpeed-=FMath::Clamp(-FallSpeed*.17f,18.f,170.f);
  Grounded=OnGround;FallSpeed=GetVelocity().Z;
  DipSpeed+=(-Dip*150-DipSpeed*16)*Step30;Dip+=DipSpeed*Step30;
  Trauma=FMath::Max(0.f,Trauma-Step30*2.9f);
  const float Half=GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
  EyeHeight=FMath::FInterpTo(EyeHeight,Half+72,Step30,8);
  const float Swing=FMath::Sin(Gait),Lift=FMath::Abs(Swing)-.5f,A=StrideAmount*Weight,Breath=GetWorld()->GetTimeSeconds();
  auto Noise=[&](float Channel){return FMath::PerlinNoise1D(Breath*19+Channel*37.3f)*Trauma*Trauma*Weight;};
  Eye->SetRelativeLocation(FVector(0,Swing*3.1f*A,EyeHeight-Half+Lift*(2.6f+5.2f*A)*A+Dip*Weight+.35f*FMath::Sin(Breath*1.6f)*Weight));
  FRotator Look(Aim.Pitch-LeadPitch,Aim.Yaw-LeadYaw,0);
  Look.Pitch+=-Lift*1.5f*A+Dip*.22f*Weight-Surge*Weight+.22f*FMath::Sin(Breath*1.6f+.8f)*Weight+Noise(1)*2.6f+Kick*.35f*Weight;
  Look.Yaw+=Swing*.85f*A+.16f*FMath::Sin(Breath*.9f)*Weight+Noise(2)*2.2f;
  Look.Roll=Swing*1.55f*A+Lean*Weight+.25f*FMath::Sin(Breath*.7f)*Weight+Noise(3)*3.4f;
  Look.Pitch=FMath::Clamp(Look.Pitch,-89.,89.);
  Eye->SetWorldRotation(Look);
 }
 // Pull the gun up when a wall leaves no room for it.
 FHitResult Near;const bool Tight=Gun&&GetWorld()->LineTraceSingleByChannel(Near,Eye->GetComponentLocation(),Eye->GetComponentLocation()+Aim.Vector()*82,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this));
 Blocked=FMath::FInterpTo(Blocked,Tight?FMath::Clamp(1.25f-float(Near.Distance)/82,0.f,1.f):0,Dt,11);
 const float Loose=1-Zoom,Sprinting=FMath::Clamp((Rapid-470)/200.f,0.f,1.f)*Loose;
 P+=FVector(-13*Blocked-3*Sprinting,-1.3f*FMath::Sin(Gait+.6f)*StrideAmount*Loose-4*Sprinting,-4*Blocked-3.4f*Sprinting-1.5f*FMath::Abs(FMath::Sin(Gait+.5f))*StrideAmount*Loose+Dip*.25f*Loose);
 const float Scale=Tool==2?.85f:Tool==5?.65f:.51f;
 const FRotator Hold(4*Loose+6*Kick+(Detailed?10:18)*Arc-4*Seat+42*Blocked-9*Sprinting,-11*Loose+15*Arc-15*Sprinting,-31*Arc-1.2*SwayX*Loose+.62*Kick+3.2f*FMath::Sin(Gait)*StrideAmount*Loose-10*Sprinting);
 const FQuat ToAim=Eye->GetComponentQuat().Inverse()*FRotator(Aim.Pitch,Aim.Yaw,0).Quaternion();
 View->SetRelativeLocation(ToAim.RotateVector(P*Scale));View->SetRelativeScale3D(FVector(Scale));
 View->SetRelativeRotation(ToAim*Hold.Quaternion());
 Lamp->SetRelativeLocation(ToAim.RotateVector(FVector(50,9*Loose,-11)));
 Lamp->SetRelativeRotation(ToAim*FRotator(.6f*FMath::Sin(Gait*2)*StrideAmount-14*Sprinting,.9f*FMath::Sin(Gait)*StrideAmount-7*Sprinting,0).Quaternion());
 Eye->SetFieldOfView(LensWarp>0?104-32*Zoom:92-28*Zoom);
 if(Rehearse){
  static int32 Shot=0;static const float When[]={1.8f,3.4f,4.3f,5.6f,6.4f,7.8f,9.3f,9.75f,10.3f};
  if(Shot<int32(UE_ARRAY_COUNT(When))&&Clock>When[Shot]){Shot++;UE_LOG(LogTemp,Display,TEXT("BODYCAM %d speed %.0f lead %.1f,%.1f roll %.1f eye %.1f trauma %.2f fps %.0f"),Shot,Rapid,LeadYaw,LeadPitch,Eye->GetComponentRotation().Roll,Eye->GetRelativeLocation().Z,Trauma,1/FMath::Max(FrameSeconds,.001f));PC->ConsoleCommand(TEXT("shot showui"));}
  if(Clock>12)PC->ConsoleCommand(TEXT("quit"));
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("Study"))&&GetNetMode()==NM_Standalone){
  float Time=GetWorld()->GetTimeSeconds();
  if(Choice==0){
   Choice=1;
   int Which=0;FParse::Value(FCommandLine::Get(),TEXT("Subject="),Which);
   PC->SetControlRotation(FRotator(-6,0,0));
   for(int j=0;j<2;j++){
    auto Mob=GetWorld()->SpawnActor<AHollow>(GetActorLocation()+FVector(j?550:381,j?177:-62,10),FRotator(0,180,0));
    if(Mob){Mob->Kind=(Which+j)%5;Mob->Make();}
   }
  }
  if(Choice==1&&Time>2.85){Choice++;UE_LOG(LogTemp,Display,TEXT("LIT TEST encounter"));PC->ConsoleCommand(TEXT("shot showui"));}
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("LitRankTest"))&&HasAuthority()&&S->PlayerArray.Num()==2&&Cool<=0&&Choice<3&&S->Phase==0){
  ARunner* Teammate=nullptr;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(*R!=this)Teammate=*R;
  if(Teammate){
   FRotator TestAim=(Teammate->GetActorLocation()+FVector(0,0,15)-Eye->GetComponentLocation()).Rotation();
   if(Choice==0){S->FriendlyFire=false;int Hp=Teammate->Life;Use(1,TestAim);UE_LOG(LogTemp,Display,TEXT("RANK TEST OFF hp %d to %d shots %d hits %d difficulty %d"),Hp,Teammate->Life,Shots,Hits,S->Difficulty);Choice++;}
   else if(Choice==1){S->FriendlyFire=true;int Hp=Teammate->Life;Use(1,TestAim);UE_LOG(LogTemp,Display,TEXT("RANK TEST ON hp %d to %d shots %d hits %d"),Hp,Teammate->Life,Shots,Hits);S->FriendlyFire=false;Choice++;}
   else {auto Z=GetWorld()->SpawnActor<AHollow>(GetActorLocation()+FVector(220,0,0),FRotator::ZeroRotator);if(Z){Z->Kind=0;Z->Health=62;Z->Make();Use(1,(Z->GetActorLocation()+FVector(0,0,60)-Eye->GetComponentLocation()).Rotation());UE_LOG(LogTemp,Display,TEXT("RANK TEST INFECTED shots %d hits %d headshots %d accuracy %d"),Shots,Hits,Headshots,Accuracy());Z->Destroy();}Choice++;}
  }
 }
 if(GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("LitGuideTest"))){
  // Follow the on-screen instructions with real actions and log whether they work.
  static int32 Stage=0;static float Due=3;const float Time=GetWorld()->GetTimeSeconds();Immunity=2;
  auto Look=[&](const FVector& At){PC->SetControlRotation((At-Eye->GetComponentLocation()).Rotation());};
  auto Report=[&](const TCHAR* What){UE_LOG(LogTemp,Display,TEXT("GUIDE %s: torches %d linked %d generator %d scrap %d left %d wave %d"),What,S->Torches,int(S->Powered),S->Grid,S->Scrap,S->HordeRemaining,S->Wave);PC->ConsoleCommand(TEXT("shot showui"));};
  if(Time>Due){
   Due=Time+1.2f;const int32 Now=Stage++;
   if(Now==0){PC->SetControlRotation(FRotator(-3,0,0));Report(TEXT("start"));}
   else if(Now==1||Now==4){Use(37,Aim);SetActorLocation(TorchSpot(S)+FVector(-230,-60,105),false,nullptr,ETeleportType::TeleportPhysics);}
   else if(Now==2||Now==5){Look(TorchSpot(S));Report(TEXT("aim torch"));}
   else if(Now==3||Now==6){Use(2,(TorchSpot(S)-Eye->GetComponentLocation()).Rotation());}
   else if(Now==7){Report(TEXT("line built"));S->Grid=100;Use(31,Aim);SetActorLocation(Gen+FVector(-330,0,5),false,nullptr,ETeleportType::TeleportPhysics);}
   else if(Now==8){Look(Gen);Report(TEXT("damaged"));}
   else if(Now<12)Use(1,(Gen-Eye->GetComponentLocation()).Rotation());
   else if(Now==12){Report(TEXT("repaired"));Use(32,Aim);Use(20,Aim);if(S->District==6)SetActorLocation(FVector(-4700,-1500,103),false,nullptr,ETeleportType::TeleportPhysics);}
   else if(Now<70){if(Now%8==0)Report(TEXT("round"));}
   else PC->ConsoleCommand(TEXT("quit"));
  }
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("LitTest"))){
  float Time=GetWorld()->GetTimeSeconds();
  if(GetNetMode()==NM_Standalone&&S->District==6&&Time<1.3&&FParse::Param(FCommandLine::Get(),TEXT("DistrictSurvey")))SetActorLocation(FVector(-4100,-5190,103),false,nullptr,ETeleportType::TeleportPhysics); if(GetNetMode()==NM_Standalone&&S->District==6&&Time<1.3&&FParse::Param(FCommandLine::Get(),TEXT("ForestView")))SetActorLocation(FVector(6100,5480,103),false,nullptr,ETeleportType::TeleportPhysics);
  if(GetNetMode()==NM_Standalone&&S->District==6&&FParse::Param(FCommandLine::Get(),TEXT("TownTour"))){
   // Development tour: visit each quarter, record a frame and its average cost, then quit.
   struct FStop{const TCHAR* Name;double X,Y,Z;float Yaw,Pitch;};
   static const FStop Stops[]={
    {TEXT("aerial"),-10500,-10500,9500,45,-40},{TEXT("aerial_square"),2475,3000,2600,90,-38},{TEXT("aerial_market"),-3000,-9900,2400,90,-36},{TEXT("aerial_church"),-6400,-1300,2300,90,-32},
    {TEXT("square"),2475,5330,103,90,4},{TEXT("market"),-3520,-7690,103,75,0},{TEXT("churchyard"),-6900,860,103,72,5},{TEXT("mill"),5260,-3000,103,20,5},
    {TEXT("highway"),-560,8300,103,-90,2},{TEXT("homes"),9550,8250,103,0,2},{TEXT("outer"),10900,2500,103,90,2},{TEXT("shops"),-4700,6900,103,-90,3},
    {TEXT("west"),-8700,-2300,103,90,3},{TEXT("alley"),6150,1100,103,90,2},{TEXT("station"),6600,4800,103,75,2},{TEXT("blockade"),-500,10600,103,90,2},{TEXT("ring"),-4700,-1500,103,-90,2},{TEXT("spawn"),-800,0,103,45,0},{TEXT("room"),0,0,3,90,-6},{TEXT("room"),0,0,3,-90,-6},{TEXT("room"),0,0,20,45,-6},{TEXT("room"),0,0,40,45,-6}};
   int32 From=0,To=UE_ARRAY_COUNT(Stops);FParse::Value(FCommandLine::Get(),TEXT("TourFrom="),From);FParse::Value(FCommandLine::Get(),TEXT("TourTo="),To);
   const float Each=2.6f;const int32 Leg=FMath::FloorToInt((Time-3.f)/Each),Stop=Leg<0?-1:FMath::Max(0,From)+Leg;const float Part=Time-3.f-Leg*Each;
   static int32 Last=-1,Frames=0;static double Began=0;static bool Taken=false;Immunity=2;
   if(Stop>=FMath::Min(To,int32(UE_ARRAY_COUNT(Stops)))){PC->ConsoleCommand(TEXT("quit"));}
   else if(Stop>=0){
    FStop Q=Stops[Stop];if(Q.X==0&&Q.Y==0&&TownRooms.Num()){const FVector Room=TownRooms[int32(Q.Z)%TownRooms.Num()];Q.X=Room.X;Q.Y=Room.Y;Q.Z=Room.Z;}
    if(Stop!=Last||Q.Z>200)SetActorLocation(FVector(Q.X,Q.Y,Q.Z),false,nullptr,ETeleportType::TeleportPhysics);
    if(Q.Z>200)GetCharacterMovement()->Velocity=FVector::ZeroVector;
    PC->SetControlRotation(FRotator(Q.Pitch,Q.Yaw,0));
    if(Stop!=Last){Last=Stop;Taken=false;Frames=0;}
    if(FParse::Param(FCommandLine::Get(),TEXT("CleanFrame"))){if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;View->SetVisibility(false,true);}
    if(Part>.9f){if(!Frames)Began=FPlatformTime::Seconds();Frames++;}
    if(Part>2.2f&&!Taken){Taken=true;UE_LOG(LogTemp,Display,TEXT("TOWN TOUR %02d %s %.0f fps at %s"),Stop,Q.Name,(Frames-1)/FMath::Max(.001,FPlatformTime::Seconds()-Began),*GetActorLocation().ToCompactString());PC->ConsoleCommand(TEXT("shot"));}
   }
  }
  if(GetNetMode()==NM_Standalone&&S->District==6&&FParse::Param(FCommandLine::Get(),TEXT("TownChase"))){
   // Stand in each quarter in turn and measure how well the infected travel.
   static const FVector2D Posts[]={{2475,5400},{-3000,-5400},{-8700,2000},{9600,-4300},{7950,-1000},{-10900,10900}};
   static int32 Post=-1;static float Next=0;static TMap<TWeakObjectPtr<AHollow>,FVector> Seen;Immunity=2;
   const int32 Now=FMath::FloorToInt((Time-2)/22);
   if(Now>=int32(UE_ARRAY_COUNT(Posts)))PC->ConsoleCommand(TEXT("quit"));
   else if(Now>=0){
    if(Now!=Post){Post=Now;Next=Time+4;Seen.Reset();TArray<AHollow*> Old;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)Old.Add(*Z);for(auto Z:Old)Z->Destroy();S->Seed=0;SetActorLocation(FVector(Posts[Post],103),false,nullptr,ETeleportType::TeleportPhysics);}
    if(Time>Next){
     Next=Time+2;int32 Count=0,Close=0,Stuck=0;FString Where;
     for(TActorIterator<AHollow> Z(GetWorld());Z;++Z){
      Count++;const FVector Mark=Z->GetActorLocation();const double Gap=FVector::Dist2D(Mark,GetActorLocation());if(Gap<260)Close++;
      if(auto Old=Seen.Find(*Z))if(Gap>260&&FVector::Dist2D(*Old,Mark)<45){Stuck++;Where+=Mark.ToCompactString()+TEXT(" ");}
      Seen.Add(*Z,Mark);
     }
     UE_LOG(LogTemp,Display,TEXT("TOWN CHASE post %d t %.0f infected %d reached %d stuck %d %.0f fps %s"),Post,Time-2-Post*22,Count,Close,Stuck,1.f/FMath::Max(FrameSeconds,.001f),*Where);
    }
   }
  }
  if(GetNetMode()==NM_Standalone&&S->District==5&&Time<1.3){
   if(FParse::Param(FCommandLine::Get(),TEXT("Cabin")))SetActorLocation(FVector(-637,-790,103),false,nullptr,ETeleportType::TeleportPhysics);
   if(FParse::Param(FCommandLine::Get(),TEXT("Grove")))SetActorLocation(FVector(-1110,1710,101),false,nullptr,ETeleportType::TeleportPhysics);
  }
  if(Time<1.25&&!FParse::Param(FCommandLine::Get(),TEXT("Vista")))AddMovementInput(FVector::ForwardVector,1);
  if(Time>1.5&&Choice==0){Choice++;UE_LOG(LogTemp,Display,TEXT("LIT WALK %s connected %d"),*GetActorLocation().ToString(),int(GetNetMode()));Use(20,Aim);}
  if(Time>2.7&&Choice==1&&FParse::Param(FCommandLine::Get(),TEXT("LitShoot"))){Use(1,Aim);}
  if(HasAuthority()&&GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("LitAudioTest"))){
   Immunity=2.f;
   if(Time>6&&!bRangeSpawned){bRangeSpawned=true;Use(33,Aim);}
   if(Time>9.5&&!bObserved){bObserved=true;Use(35,Aim);}
   if(Time>2.7&&Time<15)Use(1,Aim);
  }
  if(FParse::Param(FCommandLine::Get(),TEXT("LitRange"))){
   if(HasAuthority()&&Time>=2&&Time<2.3&&!bRangeSpawned){
    bRangeSpawned=true;
    auto TestMob=GetWorld()->SpawnActor<AHollow>(GetActorLocation()+FVector(0,-390,10),FRotator(0,90,0));
    if(TestMob){TestMob->Kind=0;TestMob->Make();}
   }
   if(Time>3.8&&Time<4.45&&HasAuthority()&&Cool<=0){
    for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Health>0&&FVector::Dist(GetActorLocation(),Z->GetActorLocation())<500){
     Use(1,(Z->GetActorLocation()+FVector(0,0,64)-Eye->GetComponentLocation()).Rotation());break;
    }
   }
   if(Time>4.65&&Time<8.5&&!bObserved){
    for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Health<=0&&Z->Down>.64){
      bObserved=true;UE_LOG(LogTemp,Display,TEXT("Body head height %.1f hips %.1f"),Z->Joints[2]->GetComponentLocation().Z,Z->Joints[1]->GetComponentLocation().Z);UE_LOG(LogTemp,Display,TEXT("RANGE PASS fall %.2f kills %d"),Z->Down,S->Kills);break;
    }
   }
  }
  if(FParse::Param(FCommandLine::Get(),TEXT("LitLocalHost"))&&FParse::Param(FCommandLine::Get(),TEXT("TestAid"))&&Time>5&&Time<10){
   for(TActorIterator<ARunner> Ally(GetWorld());Ally;++Ally)if(*Ally!=this){
    if(!bObserved){Ally->Life=0;Ally->Bleed=25;bObserved=true;Use(60,Aim);}
    if(Ally->Life>0&&Helping){Use(61,Aim);UE_LOG(LogTemp,Display,TEXT("REVIVED %d"),Ally->Life);}
   }
  }
  if(Time>11&&Choice==2){UE_LOG(LogTemp,Display,TEXT("RUN score %d personal %d endless %d"),S->Points,Personal,int(S->Marathon));Choice++;UE_LOG(LogTemp,Display,TEXT("LIT SYNC wave %d players %d clock %.1f"),S->Wave,S->PlayerArray.Num(),S->Clock);}
  if(FParse::Param(FCommandLine::Get(),TEXT("CycleTest"))&&Time>4.05&&!bRangeSpawned){bRangeSpawned=true;Use(10,Aim);}
  if(Time>5&&Choice==1&&!FParse::Param(FCommandLine::Get(),TEXT("TownTour"))){Choice++;UE_LOG(LogTemp,Display,TEXT("LIT TEST wave %d players %d"),S->Wave,S->PlayerArray.Num());PC->ConsoleCommand(TEXT("shot showui"));}
 }
}
UTexture2D* ALitHUD::GetMapPreview(int32 ChoiceIndex){
 ChoiceIndex=FMath::Clamp(ChoiceIndex,0,3);
 if(MapPreviews.Num()!=4)MapPreviews.SetNum(4);
 if(!PreviewAttempted[ChoiceIndex]){
  PreviewAttempted[ChoiceIndex]=true;
  if(FApp::CanEverRender()){
   TArray<uint8> Bytes;
   const FString File=ChoiceIndex==3?TEXT("Title.png"):FString::Printf(TEXT("Map%d.png"),MapChoices[ChoiceIndex]); const FString Path=FPaths::ProjectContentDir()/TEXT("Ward/MenuPreviews")/File;
   if(FFileHelper::LoadFileToArray(Bytes,*Path))MapPreviews[ChoiceIndex]=FImageUtils::ImportBufferAsTexture2D(Bytes);
   UE_LOG(LogTemp,Display,TEXT("MENU image %s: %s"),*File,MapPreviews[ChoiceIndex]?TEXT("loaded"):TEXT("unavailable"));
  }
 }
 return MapPreviews[ChoiceIndex];
}
static const TCHAR* ModeDescription(bool Endless){return Endless?TEXT("Clear every infected. Survive escalating hordes."):TEXT("Survive five rounds, then reach the exit in 60 seconds.");}
static const TCHAR* const ToolGuide[][2]={
 {TEXT("PICKAXE  -  Left click hits infected up close."),TEXT("Left click your own boards or torches to take them back.")},
 {TEXT("WRENCH  -  Repairs the generator. If the generator dies, you lose."),TEXT("Left click the generator: +16% power for 1 scrap.")},
 {TEXT(""),TEXT("")},{TEXT(""),TEXT("")},{TEXT(""),TEXT("")},{TEXT(""),TEXT("")},
 {TEXT("BOARDS  -  Block doors and streets to slow infected."),TEXT("Right click builds (1 board). Left click takes it back.")},
 {TEXT("TORCH  -  A line from generator to receiver blasts nearby infected."),TEXT("Right click places one, max 6m apart. Left click takes it back.")},
 {TEXT("BARRICADE  -  A stronger wall. Takes three hits to break, not one."),TEXT("Right click builds (2 boards). Left click takes it back.")}};
static const TCHAR* DifficultyDescription(int32 Difficulty){
 static const TCHAR* Descriptions[]={TEXT("Slower, weaker infected and smaller hordes."),TEXT("Balanced infected speed, damage and numbers."),TEXT("Tougher, faster infected with greater pressure."),TEXT("The strongest infected and largest hordes.")};
 return Descriptions[FMath::Clamp(Difficulty,0,3)];
}void ALitHUD::DrawHUD(){
 Super::DrawHUD();
 auto P=Cast<ARunner>(GetOwningPawn());auto S=GetWorld()->GetGameState<AField>();if(!Canvas||!P||!S)return;
 const float W=Canvas->SizeX,H=Canvas->SizeY,F=W/1520.f;
 auto Paper=FLinearColor(.9,.89,.83);auto Gold=FLinearColor(1,.49,.14);auto Mint=FLinearColor(.24,1,.75);
 auto Text=[&](FString A,float X,float Y,float Scale,FLinearColor C){DrawText(A,FLinearColor::Black,X*W+1,Y*H+2,GEngine->GetMediumFont(),Scale*F,false);DrawText(A,C,X*W,Y*H,GEngine->GetMediumFont(),Scale*F,false);};
 const FLinearColor Panel(.012,.021,.026,.91),Discreet(.083,.115,.128,.97),Muted(.40,.47,.48),Border(.22,.29,.30,.85);
 auto Rect=[&](float X,float Y,float Width,float Height,FLinearColor Color){DrawRect(Color,W*X,H*Y,W*Width,H*Height);};
 auto Preview=[&](int32 Index,float X,float Y,float Width,float Height,FLinearColor Tint=FLinearColor::White){
  if(auto Texture=GetMapPreview(Index)){
   const float ImageAspect=float(Texture->GetSizeX())/FMath::Max(1,Texture->GetSizeY());
   const float AreaAspect=(Width*W)/(Height*H);
   float U=0,V=0,UW=1,VH=1;
   if(AreaAspect>ImageAspect){VH=ImageAspect/AreaAspect;V=(1-VH)*.5f;}else{UW=AreaAspect/ImageAspect;U=(1-UW)*.5f;}
   DrawTexture(Texture,X*W,Y*H,Width*W,Height*H,U,V,UW,VH,Tint);
  }else Rect(X,Y,Width,Height,Discreet);
 };
 auto Buttons=[&](){
  for(auto& Row:Rows(P,S)){
   const bool Active=Row.Enabled&&P->Hover==Row.Id;
   const bool Primary=Row.Enabled&&((S->District<0&&P->Menu==0&&Row.Id==1)||(P->Menu==6&&Row.Id==11)||(P->Menu==1&&Row.Id==P->PreviewChoice+1));
   const FLinearColor Fill=Active?FLinearColor(.26,.105,.044,.97):Primary?FLinearColor(.13,.088,.058,.96):Row.Enabled?FLinearColor(.038,.064,.076,.96):FLinearColor(.025,.037,.041,.91);
   Rect(Row.X,Row.Y,Row.W,Row.H,Fill);
   Rect(Row.X,Row.Y,Row.W,.0015,Active||Primary?Gold:Border);
   Rect(Row.X,Row.Y+Row.H-.0015,Row.W,.0015,Active||Primary?Gold:Border);
   if(Active||Primary)Rect(Row.X,Row.Y,.0028,Row.H,Gold);
   const float TextY=Row.Y+(Row.H-.031f)*.5f;
   Text(Row.Caption,Row.X+.014,TextY,1.32f,Row.Enabled?Paper:Muted);
  }
 };
 auto Centered=[&](const FString& A,float X,float Y,float Scale,FLinearColor C){float TW=0,TH=0;GetTextSize(A,TW,TH,GEngine->GetMediumFont(),Scale*F);Text(A,X-TW/W*.5f,Y,Scale,C);};
 if(S->District<0){
  Preview(2,0,0,1,1,FLinearColor(.77,.75,.71));
  Rect(0,0,1,1,FLinearColor(.005,.012,.016,.42));
 } if(S->Phase<3&&P->Menu==8){
  Rect(.12,.05,.76,.89,FLinearColor(.005,.012,.017,.97));Rect(.12,.05,.76,.003,Gold);
  Text(TEXT("HOW TO PLAY"),.15,.075,2,Gold);
  Text(TEXT("GOAL"),.15,.145,1.35,Mint);
  Text(TEXT("Stay alive and keep the generator running. You lose if everyone goes down or it reaches 0%."),.25,.147,1.27,Paper);
  Text(TEXT("Endless: kill every infected to finish a round. Each round is bigger. Last as long as you can."),.25,.177,1.27,Paper);
  Text(TEXT("Extraction: survive five timed rounds, then run to the exit within 60 seconds."),.25,.207,1.27,Paper);
  Text(TEXT("EACH ROUND"),.15,.255,1.35,Mint);
  Text(TEXT("1. Before it starts: place torches, repair, and press E at Supply to buy gear."),.25,.257,1.27,Paper);
  Text(TEXT("2. During it: kill infected. Kills earn scrap, which pays for repairs and gear."),.25,.287,1.27,Paper);
  Text(TEXT("Follow the marker. The panel at the top right always shows what to do next."),.25,.317,1.27,Gold);
  Text(TEXT("YOUR GEAR"),.15,.365,1.35,Mint);
  static const TCHAR* Gear[][2]={
   {TEXT("1  Pickaxe"),TEXT("Hit infected up close, or take back boards and torches. Left click.")},
   {TEXT("2  Wrench"),TEXT("Repair the generator. Left click it: +16% for 1 scrap.")},
   {TEXT("3 - 6  Guns"),TEXT("Pistol, shotgun, Arc Reel, rifle. Left click fires, right click aims, R reloads.")},
   {TEXT("7  Boards"),TEXT("Block doors and streets. Right click builds for 1 board.")},
   {TEXT("8  Torch"),TEXT("Lead a line from the generator to the receiver, max 6m apart. Right click places.")},
   {TEXT(""),TEXT("A finished line blasts infected that come near it, then recharges for 25 seconds.")},
   {TEXT("9  Barricade"),TEXT("A stronger wall that takes three hits. Right click builds for 2 boards.")}};
  for(int32 i=0;i<UE_ARRAY_COUNT(Gear);i++){Text(Gear[i][0],.25,.367+.034*i,1.27,Gold);Text(Gear[i][1],.365,.367+.034*i,1.27,Paper);}
  Text(TEXT("CONTROLS"),.15,.625,1.35,Mint);
  Text(TEXT("WASD move     Shift sprint     Ctrl crouch     Space jump     F flashlight"),.25,.627,1.27,Paper);
  Text(TEXT("E supply     N start the round early (host)     Hold V to revive     Esc menu"),.25,.657,1.27,Paper);
  Text(TEXT("SURVIVING"),.15,.705,1.35,Mint);
  Text(TEXT("Health comes back after six seconds without being hit. Headshots do double damage."),.25,.707,1.27,Paper);
  Text(TEXT("Supply sells healing, torches, boards, weapons and damage upgrades."),.25,.737,1.27,Paper);
  if(S->District>=0)Text(TEXT("The game keeps running while this page is open."),.25,.785,1.05,Gold);
  Buttons();return;
 }
 if(S->Phase<3&&(P->Menu==4||P->Menu==5||P->Menu==7)){
  DrawRect(FLinearColor(.005,.012,.017,.96),W*.268,H*.18,W*.464,H*.65);
  if(P->Menu==7){
   Text(TEXT("GRAPHICS"),.316,.252,2,Gold);
   Text(TEXT("CAMERA AND IMAGE"),.316,.29,1.05,Mint);
   Buttons();return;
  }
  if(P->Menu==4){
   Text(TEXT("SETTINGS"),.316,.252,2,Gold);
   Text(FString::Printf(TEXT("Look speed      %.2fx"),P->Sensitivity*.01),.316,.377,1.44,Paper);
   Text(FString::Printf(TEXT("Aim speed       %d%%"),P->AimPercent),.316,.487,1.44,Paper);
   Text(FString::Printf(TEXT("Rain volume   %d%%"),P->RainLevel),.316,.649,1.44,Paper);Text(FString::Printf(TEXT("Music & ambience %d%%"),P->MusicLevel),.316,.702,1.25,Paper);
   Text(TEXT("Vertical axis"),.316,.597,1.44,Paper);
  }else{
   Text(TEXT("CONTROLS"),.316,.248,2,Gold);
   Text(TEXT("WASD   Move       Shift   Sprint       Ctrl   Crouch"),.316,.36,1.23,Paper);
   Text(TEXT("Left   Fire or repair       Right   Aim or build"),.316,.432,1.23,Paper);
   Text(TEXT("1 - 9   Gear       R   Reload       F   Light"),.316,.504,1.23,Paper);
   Text(TEXT("N   Start wave       E   Supply       Space   Jump"),.316,.576,1.23,Paper);
  }
  Buttons();return;
 }
 if(S->District<0){
  const bool Guest=P->GetNetMode()==NM_Client;
  const bool Lobby=Guest||P->Menu==6;
  Rect(.038,.052,.398,.896,Panel);
  Rect(.038,.052,.003,.896,Gold);
  if(auto Logo=GetMapPreview(3)){
   const float Aspect=float(Logo->GetSizeX())/FMath::Max(1,Logo->GetSizeY());
   const float Width=FMath::Min(W*.30f,H*.097f*Aspect);
   DrawTexture(Logo,.062f*W,.092f*H,Width,Width/Aspect,0,0,1,1,FLinearColor::White);
  }else DrawText(TEXT("STAY LIT"),Paper,.062*W,.090*H,GEngine->GetLargeFont(),2.9*F,false);
  Text(TEXT("BLACKRIDGE  /  v0.16.0"),.067,.202,1.13,Gold);
  if(Lobby){
   Text(TEXT("PRIVATE CO-OP LOBBY"),.064,.232,1.05,Paper);
   Rect(.472,.052,.488,.896,Panel);
   Text(TEXT("SQUAD"),.500,.087,2.1,Paper);
   Text(FString::Printf(TEXT("%d / 2 CONNECTED"),S->PlayerArray.Num()),.805,.105,1.12,S->PlayerArray.Num()>=2?Mint:Gold);
   const ARunner* Partner=nullptr;
   for(TActorIterator<ARunner> It(GetWorld());It;++It)if(*It!=P&&It->GetPlayerState()){Partner=*It;break;}
   Rect(.500,.17,.428,.09,Discreet);Rect(.500,.17,.004,.09,Mint);
   Text(Guest?TEXT("YOU / GUEST"):TEXT("YOU / HOST"),.515,.18,.98,Mint);
   Text(P->LocalDisplayName,.515,.208,1.55,Paper);
   Rect(.500,.272,.428,.09,Discreet);Rect(.500,.272,.004,.09,Partner?Mint:Muted);
   Text(Guest?TEXT("HOST"):TEXT("TEAMMATE"),.515,.282,.98,Partner?Mint:Muted);
   Text(Partner?Partner->DisplayName:TEXT("Waiting for connection"),.515,.310,1.42,Partner?Paper:Muted);
   Rect(.500,.39,.428,.0016,Border);
   Text(TEXT("MATCH RULES"),.500,.413,1.63,Paper);
   const bool LobbyEndless=Guest?S->Marathon:P->Endless;
   Text(LobbyEndless?TEXT("ENDLESS SURVIVAL"):TEXT("EXTRACTION"),.500,.476,1.29,Gold);
   Text(ModeDescription(LobbyEndless),.500,.513,1.05,Paper);
   Text(DifficultyNames[S->Difficulty],.500,.58,1.29,Gold);
   Text(DifficultyDescription(S->Difficulty),.500,.616,1.05,Paper);
   Text(S->FriendlyFire?TEXT("FRIENDLY FIRE ON"):TEXT("FRIENDLY FIRE OFF"),.500,.684,1.25,S->FriendlyFire?Gold:Mint);
   Text(S->FriendlyFire?TEXT("Your attacks can hurt your partner."):TEXT("Teammates cannot damage one another."),.500,.720,1.05,Paper);
   if(Guest){
    Text(TEXT("CONNECTED"),.064,.37,1.5,Mint);
    Text(TEXT("Waiting for the host to select a district."),.064,.425,1.03,Paper);
    Text(TEXT("The host controls match rules."),.064,.455,1.03,Paper);
   }else Text(P->Invite.IsEmpty()?TEXT("Opening a private room..."):TEXT("Share your full invitation privately."),.064,.747,1.04,P->Invite.IsEmpty()?Gold:Mint);
  }else if(P->Menu==1){
   Text(TEXT("CHOOSE DISTRICT"),.064,.244,1.26,Gold);
   Text(TEXT("Hover a district to preview it."),.064,.632,1.08,Paper);
   const int32 Index=FMath::Clamp(P->PreviewChoice,0,2);
   const bool OnlyEndless=MapChoices[Index]==6;
   const bool SelectedEndless=OnlyEndless||P->Endless;
   Rect(.452,.052,.516,.896,Panel);
   Preview(Index,.472,.075,.475,.405);
   Rect(.472,.475,.475,.004,Gold);
   static const TCHAR* MapsIntro[]={TEXT("An exposed industrial relay with narrow routes and fall hazards."),TEXT("A woodland neighborhood with houses and roadside service huts."),TEXT("A haunted town with homes, shops, alleys, a square and market.")};
   Text(Maps[MapChoices[Index]],.475,.518,2.0,Paper);
   Text(MapsIntro[Index],.475,.574,1.08,Paper);
   Text(OnlyEndless?TEXT("ENDLESS ONLY"):TEXT("EXTRACTION  /  ENDLESS"),.475,.613,1.03,Mint);
   Text(OnlyEndless?TEXT("Blackridge keeps spawning larger hordes. Protect yourself and the generator."):ModeDescription(SelectedEndless),.475,.724,1.06,Paper);
   Text(DifficultyDescription(S->Difficulty),.475,.862,1.06,Paper);
  }else{
   Text(TEXT("FIRST-PERSON SURVIVAL"),.064,.232,1.06,Paper);
   Rect(.484,.052,.476,.896,Panel);
   Preview(2,.503,.075,.438,.342);
   Rect(.503,.414,.438,.004,Gold);
   Text(TEXT("SOLO OR TWO-PLAYER CO-OP"),.510,.437,1.46,Paper);
   Text(TEXT("Choose your rules before heading into a district."),.510,.479,1.02,Muted);
   Text(ModeDescription(P->Endless),.510,.584,1.06,Paper);
   Text(TEXT("Blackridge always uses Endless."),.510,.616,.99,Muted);
   Text(DifficultyDescription(S->Difficulty),.510,.758,1.06,Paper);
   Text(TEXT("Join a friend using the full invitation copied to your clipboard."),.064,.698,.98,Muted);
  }
  Buttons();
  if(!P->Status.IsEmpty())Text(P->Status.Left(75),.064,.875,1.0,Mint);
  return;
 }
 if(S->Phase>=3){
  DrawRect(FLinearColor(0,0,0,.76),0,0,W,H);
  Text(S->Phase==3?TEXT("EXTRACTED"):TEXT("SIGNAL LOST"),.27,.33,4,Gold);
  Text(FString::Printf(TEXT("TEAM  %d      YOU  %d"),S->Points,P->Personal),.28,.45,1.6,Gold);
  int ResultPlace=1;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Rating()>P->Rating())ResultPlace++;Text(FString::Printf(TEXT("RANK #%d   |   ROUND %d   |   ACC %d%%   |   RATING %d"),ResultPlace,S->Wave,P->Accuracy(),P->Rating()),.24,.51,1.45,Paper);Buttons();
  return;
 }
 Text(FString::Printf(TEXT("%s   %d    /    YOU  %d    /    x%d"),S->Marathon?TEXT("ENDLESS"):TEXT("TEAM"),S->Points,P->Personal,FMath::Max(1,S->Combo)),.37,.04,1.23,Gold);
 int Place=1;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Rating()>P->Rating())Place++;Text(FString::Printf(TEXT("#%d  |  %d%% ACC  |  %d KILLS  |  %d RATING"),Place,P->Accuracy(),P->Eliminations,P->Rating()),.36,.11,1.06,Mint); if(S->Marathon&&S->Phase==1)Text(FString::Printf(TEXT("HORDE %d  /  %d LEFT"),S->Wave,S->HordeRemaining),.04,.12,1.2,Mint); if(S->Bonus>0)Text(FString::Printf(TEXT("DOUBLE SCORE    %.0fs"),S->Bonus),.418,.088,1.28,Mint);
 if(P->Rank)Text(FString::Printf(TEXT("DAMAGE  +%d%%"),P->Rank*25),.817,.835,1.05,Mint);
 if(P->Life<=0)Text(FString::Printf(TEXT("DOWN    %.0fs     /     REVIVE %.0f%%"),P->Bleed,P->Aid*40),.35,.61,1.65,Gold);
 for(TActorIterator<ARunner> Other(GetWorld());Other;++Other)if(*Other!=P){
  if(Other->Life>0)Text(FString::Printf(TEXT("%s    %d HP"),*Other->DisplayName,Other->Life),.033,.825,1.16,Mint);
  else Text(FString::Printf(TEXT("PARTNER DOWN   %dm   /   Hold V nearby   %.0f%%"),int(FVector::Dist(P->GetActorLocation(),Other->GetActorLocation())/100),Other->Aid*40),.295,.68,1.48,Gold);
 }
 if(P->DamageTime>0){
  for(int i=0;i<20;i++){
   float A=(20-i)*.002f*P->DamageTime;
   FLinearColor Edge(.39,.005,.001,A);
   DrawRect(Edge,0,0,W,H*(.009*i+.01));DrawRect(Edge,0,H-H*(.009*i+.01),W,H*(.009*i+.01));
   DrawRect(Edge,0,0,W*(.006*i+.01),H);DrawRect(Edge,W-W*(.006*i+.01),0,W*(.006*i+.01),H);
  }
 }
 if(S->Phase==0)Text(FString::Printf(TEXT("ROUND %d BEGINS IN %d"),S->Wave+1,FMath::CeilToInt(S->Clock)),.36,.18,2.0,Gold);auto Phase=S->Phase==0?TEXT("PREP"):S->Phase==1?TEXT("ROUND"):TEXT("EXIT  /  SOUTHWEST");
 auto Line=[&](float X,float Y,float Width,float Height,FLinearColor C){DrawRect(C,W*X,H*Y,W*Width,H*Height);};
 Line(.031,.049,.0023,.055,Gold);
 Text(FString::Printf(TEXT("%s    /    %02d       %02d:%02d"),Phase,FMath::Max(1,S->Wave),FMath::CeilToInt(S->Clock)/60,FMath::CeilToInt(S->Clock)%60),.042,.041,1.52,Paper);
 Text(FString::Printf(TEXT("%s   /   %s"),Maps[S->District],DifficultyNames[S->Difficulty]),.042,.081,1.04,FLinearColor(.69,.74,.77));
 if(P->ShowFPS&&S->District==6)Text(FString::Printf(TEXT("%.0f FPS"),1.f/FMath::Max(P->FrameSeconds,.001f)),.89,.04,1.1,Mint);
 Text(FString::Printf(TEXT("HP  %d      GENERATOR  %d%%"),FMath::Max(0,P->Life),FMath::DivideAndRoundUp(FMath::Max(0,S->Grid)*100,250)),.032,.875,1.24,Paper);
 Line(.033,.913,.142,.005,FLinearColor(.02,.02,.02,.72));
 Line(.033,.913,.066*FMath::Clamp(P->Life/100.f,0.f,1.f),.005,P->Life>30?Paper:Gold);
 Line(.107,.913,.068*FMath::Clamp(S->Grid/250.f,0.f,1.f),.005,S->Powered?Mint:Gold);
 Text(FString::Printf(TEXT("SCRAP  %d      %s"),S->Scrap,S->Powered?TEXT("TORCHES LINKED"):TEXT("TORCHES NOT LINKED")),.033,.929,1.08,S->Powered?Mint:Paper);
 Text(P->Status,.034,.157,1.17,Gold);
 // Keep the current job visible and place a small world marker on the target
 // when it is in view. Distance and turn direction remain visible off screen.
 FVector Objective=Gen;const TCHAR* TargetName=TEXT("GENERATOR");FString Task,How;bool Urgent=false;
 const bool Leader=P->HasAuthority();const int32 GridPercent=FMath::DivideAndRoundUp(FMath::Max(0,S->Grid)*100,250);
 if(S->Phase==2){Objective=Exit;TargetName=TEXT("EXIT");Task=TEXT("RUN TO THE EXIT");How=TEXT("Reach the marker before time runs out.");Urgent=true;}
 else if(S->Grid<125||(S->Phase==0&&S->Grid<210&&S->Scrap>0)){
  Task=TEXT("REPAIR THE GENERATOR");Urgent=S->Grid<125;
  How=S->Scrap<=0?TEXT("Needs scrap. Kill infected to earn it."):P->Tool==1?TEXT("Hold left click on the generator."):TEXT("Press 2 for the wrench, then left click it.");
 }else if(S->Phase==0&&!S->Powered&&S->Torches>0){
  Objective=TorchSpot(S);TargetName=TEXT("PLACE TORCH HERE");Task=TEXT("BUILD THE TORCH LINE");
  How=P->Tool==7?TEXT("Right click the ground at the marker."):TEXT("Press 8 to take out a torch.");
 }else if(S->Phase==0){
  Objective=Bench;TargetName=TEXT("SUPPLY");Task=TEXT("GEAR UP");
  How=Leader?TEXT("Press E at Supply to buy. N starts the round."):TEXT("Press E at Supply to buy gear.");
 }else if(S->Marathon){
  Task=FString::Printf(TEXT("KILL EVERY INFECTED: %d LEFT"),S->HordeRemaining);How=TEXT("Keep yourself and the generator alive.");
  // The last few can be anywhere in the district, so point straight at the closest.
  if(S->HordeRemaining<=5){
   double Near=1e9;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Health>0){const double Gap=FVector::Dist(Z->GetActorLocation(),P->GetActorLocation());if(Gap<Near){Near=Gap;Objective=Z->GetActorLocation();TargetName=TEXT("INFECTED");How=TEXT("Hunt down the last ones.");}}
  }
 }else{Task=TEXT("SURVIVE UNTIL THE TIMER ENDS");How=TEXT("Shoot infected. Protect the generator.");}
 const FVector To=Objective-P->GetActorLocation();
 const float Turn=FMath::FindDeltaAngleDegrees(float(PlayerOwner->GetControlRotation().Yaw),float(To.Rotation().Yaw));
 const TCHAR* Direction=FMath::Abs(Turn)<12?TEXT("AHEAD"):FMath::Abs(Turn)>165?TEXT("BEHIND"):Turn>0?TEXT("RIGHT"):TEXT("LEFT");
 const FLinearColor ObjectiveColor=Urgent?Gold:Mint;
 DrawRect(FLinearColor(.005,.012,.017,.8),W*.675,H*.075,W*.303,H*.178);
 Line(.675,.075,.0026,.178,ObjectiveColor);
 Text(S->Marathon?FString::Printf(TEXT("GOAL: SURVIVE  /  ROUND %d"),FMath::Max(1,S->Phase==0?S->Wave+1:S->Wave)):S->Phase==2?FString(TEXT("GOAL: ESCAPE")):FString::Printf(TEXT("GOAL: SURVIVE ROUND %d OF 5, THEN ESCAPE"),FMath::Min(5,S->Phase==0?S->Wave+1:S->Wave)),.686,.083,.95,Muted*1.5f);
 Text(Task,.686,.108,1.5,ObjectiveColor);
 Text(How,.686,.147,1.24,Paper);
 Text(FString::Printf(TEXT("%s  %dm  /  %s"),TargetName,int32(FMath::RoundToInt(To.Size2D()*.01)),Direction),.686,.182,1.2,Gold);
 if(S->Phase!=2){
  const FVector Supply=Bench-P->GetActorLocation();
  Text(FString::Printf(TEXT("SUPPLY %dm  /  %s"),int32(FMath::RoundToInt(Supply.Size2D()*.01)),!S->Powered?TEXT("TORCH LINE NOT BUILT"):S->Pulse>0?*FString::Printf(TEXT("TORCH BLAST IN %ds"),FMath::CeilToInt(S->Pulse)):TEXT("TORCH BLAST READY")),.686,.217,1.02,Paper);
 }
 // Warn when the generator is losing power, wherever the player is.
 if(LastGrid>=0&&S->Grid<LastGrid)AlarmUntil=GetWorld()->GetTimeSeconds()+3;
 LastGrid=S->Grid;
 if(S->Phase==1&&GetWorld()->GetTimeSeconds()<AlarmUntil)Centered(FString::Printf(TEXT("GENERATOR UNDER ATTACK  /  %d%%"),GridPercent),.5,.18,1.7,Gold);
 // Explain whatever is in the player's hands or in front of them.
 if(P->Menu==0&&P->Life>0){
  FString First,Second;const bool Gun=P->Tool>=2&&P->Tool<6;
  if(!Gun){First=ToolGuide[P->Tool][0];Second=ToolGuide[P->Tool][1];}
  else if(FVector::Dist(P->GetActorLocation(),Bench)<460){First=TEXT("E  -  Open Supply");Second=TEXT("Spend scrap on healing, torches, boards, guns and damage.");}
  else if(FVector::Dist(P->GetActorLocation(),Gen)<420&&S->Grid<250){First=FString::Printf(TEXT("GENERATOR AT %d%%"),GridPercent);Second=TEXT("Press 2 for the wrench, then left click it to repair.");}
  if(!First.IsEmpty()){Rect(.24,.765,.52,.09,FLinearColor(.005,.012,.017,.8));Centered(First,.5,.773,1.35,Gold);Centered(Second,.5,.811,1.25,Paper);}
 }
 FVector2D Marker;
 if(P->Menu==0&&PlayerOwner->ProjectWorldLocationToScreen(Objective+FVector(0,0,FCString::Strcmp(TargetName,TEXT("PLACE TORCH HERE"))?145:20),Marker)&&((Marker=P->LensPoint(Marker,FVector2D(W,H))).X>W*.08)&&Marker.X<W*.92&&Marker.Y>H*.265&&Marker.Y<H*.78){
  const float X=Marker.X,Y=Marker.Y,R=12*F;
  DrawLine(X-R,Y,X,Y-R,ObjectiveColor,1.4*F);DrawLine(X,Y-R,X+R,Y,ObjectiveColor,1.4*F);
  DrawLine(X+R,Y,X,Y+R,ObjectiveColor,1.4*F);DrawLine(X,Y+R,X-R,Y,ObjectiveColor,1.4*F);
  Text(FString::Printf(TEXT("%s %dm"),TargetName,int32(FMath::RoundToInt(To.Size2D()*.01))),X/W+.012,Y/H-.014,1.25,ObjectiveColor);
 } Text(Weapons[P->Tool],.808,.9,1.38,Paper);
 if(P->Tool>=2){
  Line(.895,.89,.0015,.047,Gold);
  Text(FString::Printf(TEXT("%02d"),P->Tool==7?S->Torches:P->Tool>=6?S->Boards:P->Clip),.909,.878,2.23,Paper);
 }
 if(P->ReloadTime>0)Text(TEXT("RELOADING"),.808,.937,1.02,Gold);
 if(S->Phase==0)Text(TEXT("N  start round    F  light    E  supply    1-9  gear    Esc  help"),.335,.937,1.09,Paper);
 // The dot follows the weapon, which leads the camera.
 if(P->Zoom<.8&&P->Blocked<.5f){
  FVector2D Dot(W*.5,H*.5);const FVector Eyes=P->Eye->GetComponentLocation();
  if(PlayerOwner->ProjectWorldLocationToScreen(Eyes+PlayerOwner->GetControlRotation().Vector()*3000,Dot))Dot=P->LensPoint(Dot,FVector2D(W,H));
  DrawRect(FLinearColor(0,0,0,.7),Dot.X-2,Dot.Y-2,4,4);DrawRect(Paper,Dot.X-1.25,Dot.Y-1.25,2.5,2.5);
 }
 if(P->Menu==2||P->Menu==3){
 DrawRect(FLinearColor(.006,.011,.016,.96),W*.20,H*.20,W*.60,H*.60);
 Text(P->Menu==2?TEXT("LIVE SESSION"):TEXT("SUPPLY    /    COST"),.25,.276,2,Gold);if(P->Menu==2)Text(TEXT("The survival clock continues while this menu is open."),.25,.335,1.08,Paper);Buttons();
 }
}
