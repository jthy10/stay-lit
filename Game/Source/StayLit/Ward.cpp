#include "Ward.h"
#include "GunFX.h"
#include "TownNav.h"
#include "Mocap.h"
#include "LobbyLink.h"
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
#include "RenderTimer.h"
#include "Sound/SoundWaveProcedural.h"
#include "ProceduralMeshComponent.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "PhysicsEngine/PhysicsConstraintComponent.h"
#include "Components/SkeletalMeshComponent.h"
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
#include "Engine/NetConnection.h"
#include "GameFramework/PlayerState.h"
#include "Engine/GameViewportClient.h"
#include "Misc/FileHelper.h"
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
 UProceduralMeshComponent* Draw(USceneComponent* Parent,int Layer,FVector Offset=FVector::ZeroVector,int Segment=0,bool Blackwood=false,UMaterialInterface* Override=nullptr){
  if(Blackwood&&Layer==11&&Parent->GetOwner()->IsA<AField>()){
   const TCHAR* Names[]={TEXT("Original"),TEXT("forrest_ground_03"),TEXT("pine_bark"),TEXT("weathered_peeling_timber"),TEXT("weathered_planks"),TEXT("wood_planks")};
   TArray<UStaticMesh*> Meshes;
   for(const auto Name:Names){
    const FString Path=FString::Printf(TEXT("/Game/Night/NextIteration/Meshes/SM_%s.SM_%s"),Name,Name);
    if(auto Mesh=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn))Meshes.Add(Mesh);
   }
   if(Meshes.Num()==UE_ARRAY_COUNT(Names)){
    const bool HasPines=BlackwoodPineMeshes().Num()==3;
    for(auto Mesh:Meshes){if((HasPines&&Mesh->GetName()==TEXT("SM_pine_bark"))||Mesh->GetName()==TEXT("SM_forrest_ground_03"))continue;auto Component=Part<UStaticMeshComponent>(Parent);Component->SetStaticMesh(Mesh);Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
    return nullptr;
   }
  }
  if(Blackwood&&Layer==12&&Parent->GetOwner()->IsA<AField>())return nullptr; // the ground is rebuilt with openings
  if(Blackwood&&Parent->GetOwner()->IsA<AField>()&&(Layer==0||Layer==6||Layer==8||Layer==11||Layer==12||Layer==16||(Layer>=18&&Layer<=22))){
   const FString Path=FString::Printf(TEXT("/Game/Night/Blackwood/Meshes/SM_Layer%02d.SM_Layer%02d"),Layer,Layer);
   if(auto Mesh=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn)){
    auto Component=Part<UStaticMeshComponent>(Parent);
    Component->SetStaticMesh(Mesh);
    Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Component->SetMaterial(0,Finish(Layer,true));
    return nullptr;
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
  return M;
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
static UProceduralMeshComponent* Drizzle(USceneComponent* Root){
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
 return Rain.Draw(Root,14);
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
struct FAtmosphere {
 struct FFlicker {TWeakObjectPtr<UPointLightComponent> L;float Power,Seed;uint8 Mode;};
 struct FSwing {TWeakObjectPtr<USceneComponent> C;FRotator Base;float Amp,Rate,Seed;uint8 Mode;};
 struct FSource {FVector P;uint8 Kind;float Next;};
 enum ESource:uint8 {Drip,Creak,Timber,Buzz,Flies,Radio,Bell,Ping,Fire};
 TArray<FFlicker> Flickers;TArray<FSwing> Swings;TArray<FSource> Sources;
 TWeakObjectPtr<USceneComponent> Falling;
 TWeakObjectPtr<USkyLightComponent> Fill;TWeakObjectPtr<UDirectionalLightComponent> Scatter,Moon;TWeakObjectPtr<UExponentialHeightFogComponent> Fog;
 TWeakObjectPtr<UAudioComponent> Outside,Under;
 float FillPower=1,ScatterPower=0,MoonPower=1,FogPower=.04f,Poll=0,Cover=0,CoverGoal=0,Storm=14,Flash=0,Event=9,Clock=0;bool Below=false;
 void Tick(AField* Field,APawn* Viewer,float D);
 static USoundAttenuation* Spatial(UObject* Owner,float Range);
};
static void Sky(USceneComponent* Parent,int Map,FAtmosphere* Mood){
 FBatch B;
 for(int y=0;y<=32;y++)for(int x=0;x<=64;x++){
  float u=x/64.f,v=y/32.f,a=u*2*PI,h=(.5f-v)*PI;
  FVector n(FMath::Cos(a)*FMath::Cos(h),FMath::Sin(a)*FMath::Cos(h),FMath::Sin(h));
  B.P.Add(n*90000);B.N.Add(-n);B.C.Add(FColor::White);B.UV.Add(FVector2D(u,v));
  if(x&&y){int j=y*65+x;B.I.Append({j-66,j-65,j,j-66,j,j-1});}
 }
 const bool Blackwood=Map==6,Burnt=Map==5,White=Map==3;
 // One night HDRI drives everything: the visible sky, image-based light, reflections and
 // the colour of the distance. The angle puts its moon where the moonlight comes from.
 constexpr float SkyAngle=209.2f;
 auto Night=LoadObject<UTextureCube>(nullptr,TEXT("/Game/Night/Render/T_night.T_night"));
 auto Dome=UMaterialInstanceDynamic::Create(Finish(5),Parent);
 Dome->SetScalarParameterValue(TEXT("Angle"),SkyAngle);
 Dome->SetScalarParameterValue(TEXT("Level"),Tune(TEXT("SkyLevel="),Blackwood?.40f:Burnt?.30f:.34f));
 B.Draw(Parent,5,FVector::ZeroVector,0,false,Dome);
 auto Moon=Part<UDirectionalLightComponent>(Parent);
 Moon->SetRelativeRotation(FRotator(-31,142,0));Moon->SetIntensity(Blackwood?1.7f:Burnt?1.25f:1.5f);Moon->SetLightColor(Blackwood?FLinearColor(.47,.62,1):Burnt?FLinearColor(1,.58,.34):FLinearColor(.60,.82,1));Moon->SetLightSourceAngle(Blackwood?1.35f:2.4f);ContactShadow(Moon,28);
 if(Mood)Mood->Moon=Moon;
 {
  // Moonlight scattered by low cloud keeps the shaded side of every street readable.
  // Over Pinewood it is the glow of the fire line; on the plateau, light off the snow.
  auto Scatter=Part<UDirectionalLightComponent>(Parent);const float Soft=Blackwood?.42f:Burnt?.34f:.42f;
  Scatter->SetRelativeRotation(FRotator(-48,-52,0));Scatter->SetIntensity(Soft);Scatter->SetLightColor(Blackwood?FLinearColor(.40,.55,1):Burnt?FLinearColor(1,.44,.20):FLinearColor(.62,.84,1));
  if(Mood){Mood->Scatter=Scatter;Mood->ScatterPower=Soft;}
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
 if(Burnt){ // smoke: thick, brown, lit from below by whatever is still burning
  Fog->SetFogDensity(.075f);Fog->SetFogHeightFalloff(.12f);Fog->SetStartDistance(160);Fog->SetVolumetricFogDistance(9000);Fog->SetVolumetricFogScatteringDistribution(.55f);Fog->SetVolumetricFogAlbedo(FColor(222,186,152));Fog->SetVolumetricFogExtinctionScale(1.1f);Fog->SetFogInscatteringColor(FLinearColor(.085,.040,.019));
 }
 if(White){ // blowing snow: the far side of the station comes and goes
  Fog->SetFogDensity(.13f);Fog->SetFogHeightFalloff(.07f);Fog->SetStartDistance(240);Fog->SetVolumetricFogDistance(9000);Fog->SetVolumetricFogScatteringDistribution(.35f);Fog->SetVolumetricFogAlbedo(FColor(214,230,242));Fog->SetVolumetricFogExtinctionScale(.9f);Fog->SetFogInscatteringColor(FLinearColor(.062,.092,.118));
 }
 // Distance takes its colour from the HDRI, so far streets sink into the sky behind them.
 // A second, low layer lies as mist along the ground.
 Fog->SetInscatteringColorCubemap(Night);Fog->SetInscatteringColorCubemapAngle(SkyAngle);
 Fog->SetInscatteringTextureTint((Burnt?FLinearColor(1,.50,.24):White?FLinearColor(.86,1,1.08):FLinearColor(.80,.92,1))*Tune(TEXT("FogLevel="),Blackwood?.35f:Burnt?.42f:.60f));
 Fog->SetFullyDirectionalInscatteringColorDistance(24000);Fog->SetNonDirectionalInscatteringColorDistance(1500);
 Fog->SetSecondFogHeightFalloff(2);Fog->SetSecondFogDensity(Tune(TEXT("MistLevel="),.02f));
 if(Blackwood)for(int side:{-1,1})for(int j=0;j<3;j++){
  auto L=Part<USpotLightComponent>(Parent,FVector(-900+900*j,side*1280,724));
  L->SetRelativeRotation(FRotator(-53,-90*side,0));
  L->SetLightColor((j+side)%2?FLinearColor(1,.47,.19):FLinearColor(.53,.8,1));
  L->SetAttenuationRadius(1620);L->SetInnerConeAngle(18);L->SetOuterConeAngle(41);
  L->SetIntensity(Blackwood?8200:12800);L->SetVolumetricScatteringIntensity(Blackwood?1.8:2.6);L->SetSourceRadius(Blackwood?24:16);L->SetCastShadows(j==1);if(j==1)ContactShadow(L,20);
 }
 auto Fill=Part<USkyLightComponent>(Parent);
 Fill->SourceType=SLS_SpecifiedCubemap;Fill->CubemapResolution=256;Fill->SourceCubemapAngle=SkyAngle;
 const float FillLevel=Tune(TEXT("SkyFill="),Blackwood?.62f:Burnt?.50f:.58f);if(Mood){Mood->Fill=Fill;Mood->FillPower=FillLevel;}
 Fill->SetIntensity(FillLevel);Fill->SetCubemap(Night);Fill->RecaptureSky();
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
 // The outlying districts are built from the kit; only the machines at the four fixed points are read.
 const bool Machines=Name.StartsWith(TEXT("Map"))&&Name!=TEXT("Map6");
 const auto Beside=[](const FVector& P,double R){for(const FVector2D& Q:{FVector2D(0,0),FVector2D(-200,400),FVector2D(-1500,-1300),FVector2D(1100,0)})if(FVector2D::Distance(FVector2D(P),Q)<R)return true;return false;};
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
   bool Keep=true;if(Machines){FBox Bound(ForceInit);for(int j=Start;j<B.P.Num();j++)Bound+=B.P[j];Keep=Bound.Min.Z>-30&&Bound.GetSize().GetMax()<560&&Beside(Bound.GetCenter(),265);}
   int IndexCount=Num();for(int j=0;j<IndexCount;j+=3){
    int A=Num(),D=Num(),E=Num();
    if(!Keep)continue;
    if(A==D||D==E||A==E)continue;
    if(FVector::DotProduct(FVector::CrossProduct(B.P[Start+D]-B.P[Start+A],B.P[Start+E]-B.P[Start+A]),B.N[Start+A])>0)Swap(D,E);
    B.I.Append({Start+A,Start+D,Start+E});
   }
   if(!Keep){B.P.SetNum(Start);B.N.SetNum(Start);B.UV.SetNum(Start);B.C.SetNum(Start);}
  }else if(Op==2){
   auto P=Vec(),Size=Vec().GetAbs();
   const float Rotation=Real();const int Role=Num();
   if(Name.StartsWith(TEXT("Map"))&&P.Z<-40&&Size.Z<110)continue;
   if(Machines&&(!Beside(P,300)||Size.GetMax()>560))continue;
   if(Name==TEXT("Map6")&&Role==0&&FMath::IsNearlyEqual(Size.Z,360.)&&Size.X<100&&Size.Y<100&&!TownPine(P))continue;
   auto Box=Part<UBoxComponent>(Root,P,FName(*FString::Printf(TEXT("Terrain_%d"),BoxId++)));Box->SetNetAddressable();Box->SetBoxExtent(Size*.5);Box->SetRelativeRotation(FRotator(0,Rotation,0));
   Box->SetCollisionProfileName(TEXT("BlockAll"));Box->SetGenerateOverlapEvents(false);
   if(Role)Box->ComponentTags.Add(FName(*FString::FromInt(Role)));
  }else if(Op==3){
   auto P=Vec();auto C=Color();float Rad=Real(),W=Real();
   if((!Machines||Beside(P,420))&&NumLights++<48){
    auto Light=Bulb(Root,P,C,Rad,W*(Blackwood?350:510));
    if(Blackwood){
     Light->SetSourceRadius(18);
     Light->SetVolumetricScatteringIntensity(.85f);
     Light->SetCastShadows(NumLights<=2);
    }
   }
  }else if(Op==4){
   auto P=Vec();auto C=Color();float Sz=Real();int Len=Num();TArray<char> Str;Str.SetNumZeroed(Len+1);R.Serialize(Str.GetData(),Len);
   if(Machines&&!Beside(P,300))continue;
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
#include "MapKit.inl"
#include "BlackridgeTown.inl"
#include "PinewoodCamp.inl"
#include "SkybreakStation.inl"
#include "DistrictDetail.inl"
#include "Atmosphere.inl"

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
// Floors are tagged with what they are made of.
static const TCHAR* SurfaceTag(const UPrimitiveComponent* C){
 static const TCHAR* Kinds[]={TEXT("Wood"),TEXT("Metal"),TEXT("Dirt"),TEXT("Snow"),TEXT("Water"),TEXT("Stone")};
 if(C)for(auto K:Kinds)if(C->ComponentHasTag(K))return K;return TEXT("");
}
static const TCHAR* Underfoot(const AActor* Walker){
 FHitResult H;const FVector P=Walker->GetActorLocation();
 return Walker->GetWorld()->LineTraceSingleByObjectType(H,P,P-FVector(0,0,190),FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false,Walker))?SurfaceTag(H.GetComponent()):TEXT("");
}
static USoundBase* GroundStep(const AActor* Walker,int Variant){
 const FString Kind=Underfoot(Walker);const auto P=Walker->GetActorLocation();const int V=Variant%2;
 if(Kind==TEXT("Snow"))return LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/Maps/Audio/StepSnow%d.StepSnow%d"),V,V),nullptr,LOAD_NoWarn);
 const bool Wet=Kind==TEXT("Water")||(Kind==TEXT("Stone")&&P.Z<130&&FMath::PerlinNoise2D(FVector2D(P)/170)>.34f);
 return BlackwoodSound(Wet?FString(TEXT("StepWater")):FString::Printf(TEXT("Step%s%d"),Kind==TEXT("Dirt")?TEXT("Ground"):Kind==TEXT("Wood")?TEXT("Wood"):Kind==TEXT("Metal")?TEXT("Metal"):TEXT("Concrete"),V));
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
#include "LobbyHost.inl"
ALitMode::ALitMode(){PlayerControllerClass=ALitController::StaticClass();DefaultPawnClass=ARunner::StaticClass();GameStateClass=AField::StaticClass();HUDClass=ALitHUD::StaticClass();}
void ALitMode::PreLogin(const FString& O,const FString& A,const FUniqueNetIdRepl& U,FString& E){
 Super::PreLogin(O,A,U,E);if(GetNumPlayers()>=(Hosting()?RoomSeats():2)||(!A.IsEmpty()&&!A.StartsWith(TEXT("127.0.0.1"))))E=TEXT("Private room");
}
void ALitMode::RestartPlayer(AController* Player){
 if(Hosting()){
  if(Player->IsLocalController())return; // the machine itself does not play
  RestartPlayerAtTransform(Player,FTransform(FRotator::ZeroRotator,SpawnSpot(GetWorld(),nullptr)));
  if(auto R=Cast<ARunner>(Player->GetPawn())){R->DisplayName=Player->PlayerState?Player->PlayerState->GetPlayerName():TEXT("Survivor");R->Immunity=4;}
  return;
 }
 RestartPlayerAtTransform(Player,FTransform(FRotator::ZeroRotator,FVector(-800,GetNumPlayers()>1?162:0,99)));if(auto S=GetWorld()->GetGameState<AField>())if(S->District<0)if(auto R=Cast<ARunner>(Player->GetPawn()))R->GetCharacterMovement()->DisableMovement();
}
AField::AField(){
 PrimaryActorTick.bCanEverTick=true;
 SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Scene")));
}
void AField::BeginPlay(){
 Super::BeginPlay();
 if(HasAuthority()){
  if(Hosting())OpenRoom();
  int Which=-1;
  if(GetWorld()->URL.HasOption(TEXT("arena")))Which=FCString::Atoi(GetWorld()->URL.GetOption(TEXT("arena="),TEXT("0")));
  FParse::Value(FCommandLine::Get(),TEXT("Arena="),Which);
  if(Which>=0){Marathon=GetWorld()->URL.HasOption(TEXT("endless"))||FParse::Param(FCommandLine::Get(),TEXT("TestEndless"));BeginNight(Which);}
 }
}
void AField::BeginNight(int Which){District=IsPlayableDistrict(Which)?Which:6;Marathon=Marathon||District==6;OnDistrict();if(HasAuthority())Fresh();ForceNetUpdate();}
void AField::OnDistrict(){
 if(District<0||Constructed==District)return;
 Constructed=District;SetActorHiddenInGame(false);
 Air=MakeShared<FAtmosphere>();Hops.Reset();Ladders.Reset();Caches.Reset();Entries.Reset();Checks.Reset();
 Read(District==6?TEXT("Map6"):TEXT("Map5"),RootComponent);
 AHollow::Preload(this,Loaded);if(auto F=AGunFX::Get(this))F->Warm();
 DressDistrict(this);
 if(GetNetMode()!=NM_DedicatedServer&&!Hosting()){Sky(RootComponent,District,Air.Get());Air->Falling=District==6?Drizzle(RootComponent):District==5?Flurry(RootComponent,TEXT("AshFall"),2600,2.1f):Flurry(RootComponent,TEXT("SnowFall"),11000,2.5f);}
 if(HasAuthority()){const double Start=FPlatformTime::Seconds();TownNav=MakeShared<FTownNav>();TownNav->Build(this,Hops);UE_LOG(LogTemp,Display,TEXT("NAV %d nodes, %d links in %.2fs"),TownNav->Nodes.Num(),TownNav->Links.Num(),FPlatformTime::Seconds()-Start);if(FParse::Param(FCommandLine::Get(),TEXT("LitTest"))||FParse::Param(FCommandLine::Get(),TEXT("LitSoak")))CheckRoutes();}
 UE_LOG(LogTemp,Display,TEXT("STAY LIT arena %d loaded"),District);
}
void AField::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps)const{
 Super::GetLifetimeReplicatedProps(OutLifetimeProps);
 DOREPLIFETIME(AField,District);DOREPLIFETIME(AField,HordeRemaining);DOREPLIFETIME(AField,Marathon);DOREPLIFETIME(AField,FriendlyFire);DOREPLIFETIME(AField,Difficulty);DOREPLIFETIME(AField,Points);DOREPLIFETIME(AField,Combo);DOREPLIFETIME(AField,Bonus);DOREPLIFETIME(AField,Wave);DOREPLIFETIME(AField,Clock);
 DOREPLIFETIME(AField,Phase);DOREPLIFETIME(AField,HP);DOREPLIFETIME(AField,Grid);
 DOREPLIFETIME(AField,Kills);DOREPLIFETIME(AField,Scrap);DOREPLIFETIME(AField,Boards);
 DOREPLIFETIME(AField,Torches);DOREPLIFETIME(AField,Pulse);DOREPLIFETIME(AField,Powered);DOREPLIFETIME(AField,Parts);DOREPLIFETIME(AField,Fuel);DOREPLIFETIME(AField,Supplies);DOREPLIFETIME(AField,Public);DOREPLIFETIME(AField,Calls);
}
static bool Reaches(const FVector& Stash,const FVector& Runner){return FVector::Dist2D(Stash,Runner)<260&&FMath::Abs(Runner.Z-90-Stash.Z)<170;}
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
// Every marked place must be reachable from the generator, and lead back to it.
void AField::CheckRoutes(){
 const auto Home=TownNav->Find(Gen+FVector(-260,160,-100),4);TArray<uint16> Cost;TownNav->Search(Home,Cost);int32 Bad=0,Seen=0,Lost=0;
 const auto Test=[&](const TArray<FVector>& Points,const TCHAR* Kind){for(const auto& P:Points){Seen++;const int32 C=TownNav->Find(P,3,90);if(C<0||Cost[C]==FTownNav::Far){Bad++;UE_LOG(LogTemp,Warning,TEXT("ROUTE %s cut off at %s (node %d)"),Kind,*P.ToCompactString(),C);}}};
 Test(Checks,TEXT("place"));Test(Caches,TEXT("cache"));Test(Entries,TEXT("entry"));
 // The other direction: can the infected leave the generator and arrive there?
 TArray<bool> Reach;Reach.Init(false,TownNav->Nodes.Num());TArray<int32> Open;if(Home>=0){Open.Add(Home);Reach[Home]=true;}
 while(Open.Num()){const int32 I=Open.Pop(EAllowShrinking::No);const auto Go=[&](int32 Q){if(Q>=0&&!Reach[Q]){Reach[Q]=true;Open.Add(Q);}};for(int32 Q:TownNav->Nodes[I].Next)Go(Q);for(int32 L=TownNav->OutFirst[I];L<TownNav->OutFirst[I+1];L++)Go(TownNav->Links[TownNav->OutOf[L]].To);}
 int32 Traps=0;FString Where;TMap<FIntVector,int32> Patch;for(int32 I=0;I<Reach.Num();I++){if(Reach[I]&&Cost[I]==FTownNav::Far){Traps++;const FVector P=TownNav->Point(I);Patch.FindOrAdd(FIntVector(FMath::RoundToInt(P.X/400),FMath::RoundToInt(P.Y/400),FMath::RoundToInt(P.Z/100)))++;}}
 for(const auto* Set:{&Checks,&Caches})for(const auto& P:*Set){const int32 C=TownNav->Find(P,3,90);if(C>=0&&!Reach[C]){Lost++;UE_LOG(LogTemp,Warning,TEXT("ROUTE no way in to %s"),*P.ToCompactString());}}
 int32 Shown=0;for(const auto& K:Patch)if(K.Value>2&&Shown++<40)Where+=FString::Printf(TEXT("(%d,%d,%d)x%d "),K.Key.X*400,K.Key.Y*400,K.Key.Z*100,K.Value);
 if(FParse::Param(FCommandLine::Get(),TEXT("RouteClimbs")))for(const auto& H:Hops){const int32 A=TownNav->Find(H.A,3,70),B=TownNav->Find(H.B,3,70);if(A<0||B<0||!Reach[A]||!Reach[B])UE_LOG(LogTemp,Display,TEXT("PLAN climb %s %s to %s %s"),*H.A.ToCompactString(),A>=0&&Reach[A]?TEXT("ok"):TEXT("NO"),*H.B.ToCompactString(),B>=0&&Reach[B]?TEXT("ok"):TEXT("NO"));}
 FString Around;if(FParse::Value(FCommandLine::Get(),TEXT("RouteMap="),Around,false)){ // -RouteMap="x,y,z/x,y,z": floor plans around those points
  TArray<FString> Spots;Around.ParseIntoArray(Spots,TEXT("/"));for(const auto& Spot:Spots){TArray<FString> V;Spot.ParseIntoArray(V,TEXT(","));if(V.Num()<3)continue;const FVector P(FCString::Atod(*V[0]),FCString::Atod(*V[1]),FCString::Atod(*V[2]));const int32 X=FTownNav::Axis(P.X),Y=FTownNav::Axis(P.Y);
   UE_LOG(LogTemp,Display,TEXT("PLAN %s"),*P.ToCompactString());for(int32 j=Y-14;j<=Y+14;j++){FString Row;for(int32 i=X-14;i<=X+14;i++){TCHAR Ch=TEXT(' ');if(i>=0&&j>=0&&i<FTownNav::N&&j<FTownNav::N){const int32 C=j*FTownNav::N+i;for(int32 k=TownNav->First[C];k<TownNav->First[C+1];k++){const double Dz=TownNav->Nodes[k].Z-P.Z;if(Dz>-60&&Dz<325){const int32 Up=FMath::Clamp(int32((Dz+15)/30),0,9);Ch=(Reach[k]&&Cost[k]!=FTownNav::Far)?TCHAR(TEXT('0')+Up):Reach[k]?TCHAR(TEXT('A')+Up):TCHAR(TEXT('a')+Up);break;}}}Row.AppendChar(Ch);}UE_LOG(LogTemp,Display,TEXT("PLAN |%s|"),*Row);}}
 }
 UE_LOG(LogTemp,Display,TEXT("ROUTE CHECK district %d: %d places, %d cut off, %d without a way in, %d trapped cells in %d pockets %s"),District,Seen,Bad,Lost,Traps,Patch.Num(),*Where);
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
if(Fuel<=0)Powered=false;
 if(Powered&&Pulse<=0&&(Phase==1||Phase==2)){
  int32 Burned=0;
  for(TActorIterator<AHollow> It(GetWorld());It;++It){
   if(It->Health<=0)continue;
   for(FVector A:Lights)if(FVector::Dist(A,It->GetActorLocation())<770){It->Hit(120,(It->GetActorLocation()-A).GetSafeNormal());Burned++;break;}
  }
  if(Burned){Pulse=25;Blast(Gen+FVector(0,0,109),Receiver);Noise(Gen,3000);UE_LOG(LogTemp,Display,TEXT("TORCH blast hit %d"),Burned);}
 }
}
#include "Director.inl"
void AField::Next(){
 if(!HasAuthority()||Phase!=0||(!Marathon&&Wave>=5))return;
 Wave++;Clock=94;Phase=1;Reinforce=1.5f;Seed=0;PulseLeft=0;Relax=0;
 // Everything already awake nearby joins in.
 for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Health>0)for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController()&&FVector::Dist(R->GetActorLocation(),Z->GetActorLocation())<4200){Z->Horde=true;Z->Rouse(R->GetActorLocation(),true);break;}
 HordeRemaining=HordeTarget();
}
void AField::Tick(float D){
 Super::Tick(D);
 if(Hosting()){
  Report(D);
  if(!Joined){for(TActorIterator<ARunner> R(GetWorld());R;++R)Joined=true;if(!Joined)return;} // the night waits for its first survivor
 }
 if(District<0||Phase>=3){
  ScorePhase=-1;
  if(IsValid(ScoreMusic))ScoreMusic->Stop();
  if(Air.IsValid())for(auto& Bed:{Air->Outside,Air->Under})if(Bed.IsValid())Bed->Stop();
  if(IsValid(BackgroundAmbience))BackgroundAmbience->Stop();
  if(!Hosting()&&District<0){
   if(!IsValid(MenuMusic)||!MenuMusic->IsPlaying()){
    if(auto Theme=CombatRecording(TEXT("MenuTheme")))MenuMusic=UGameplayStatics::SpawnSound2D(this,Theme,.6f);
   }
   if(auto PC=GetWorld()->GetFirstPlayerController())if(auto P=Cast<ARunner>(PC->GetPawn()))
    if(IsValid(MenuMusic))MenuMusic->SetVolumeMultiplier(P->MusicLevel*.011f);
  }
  return;
 }
 if(IsValid(MenuMusic)){MenuMusic->Stop();MenuMusic=nullptr;}
 if(!Hosting()){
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
 if(!Hosting()&&Air.IsValid())if(auto PC=GetWorld()->GetFirstPlayerController())if(auto Pawn=PC->GetPawn())Air->Tick(this,Pawn,D);
 if(District==6&&!Hosting()){
  const float Time=GetWorld()->GetTimeSeconds();
  for(const auto& Extra:Extras)if(auto Light=Cast<UPointLightComponent>(Extra.Get()))if(Light->ComponentHasTag(TEXT("BlackwoodTorch"))){
   const float SeedPhase=Light->GetComponentLocation().X*.007f+Light->GetComponentLocation().Y*.009f;
   const float Flicker=1+.12f*FMath::Sin(Time*13+SeedPhase)+.07f*FMath::Sin(Time*29+SeedPhase*3);
   Light->SetIntensity(3900*Flicker);
  }
 }
 if(!HasAuthority())return;
 Chain-=D;if(Chain<=0)Combo=0;Bonus=FMath::Max(0.f,Bonus-D);
 int Alive=0,Players=0;
 for(TActorIterator<ARunner> It(GetWorld());It;++It){
  if(!It->GetController())continue;
  Players++;It->Immunity=FMath::Max(0.f,It->Immunity-D);
  if(It->GetActorLocation().Z<-1700){UE_LOG(LogTemp,Warning,TEXT("RUNNER fell out at %s"),*It->GetActorLocation().ToCompactString());It->GetCharacterMovement()->StopMovementImmediately();It->SetActorLocation(FVector(-800,80,120),false,nullptr,ETeleportType::TeleportPhysics);}
  if(It->Life>0){
   Alive++;It->Recovery+=D;
   if(It->Recovery>6&&It->Life<100){It->Life=FMath::Min(100,It->Life+5);It->Recovery=5.6f;}
  }else{
   It->Bleed-=D;
   ARunner* Friend=nullptr;
   if(It->Bleed>0)for(TActorIterator<ARunner> J(GetWorld());J;++J)if(J->Life>0&&J->Helping&&FVector::Dist(J->GetActorLocation(),It->GetActorLocation())<220)Friend=*J;
   It->Aid=Friend?It->Aid+D:0;
   if(It->Aid>=2.5f){It->Life=65;It->Aid=0;It->Immunity=3;It->Recovery=0;Friend->Personal+=250;Points+=250;Alive++;}
   else if(It->Bleed<=0){if(!Public){Phase=4;return;}It->Bleed=0;}
  }
 }
 if(Players&&!Alive){Phase=4;return;}
 Clock-=D;
 Pulse=FMath::Max(0.f,Pulse-D);
 if(Powered&&Pulse<=0&&(Phase==1||Phase==2)&&(PulsePoll-=D)<=0){PulsePoll=.4f;Network();}
 if(Grid<=0){Phase=4;return;}
 if(Phase==2)for(TActorIterator<ARunner> It(GetWorld());It;++It)if(It->Life>0&&FVector::Dist(It->GetActorLocation(),Exit)<265){Points+=1500;Phase=3;return;}
 if(Marathon&&Phase==1){Clock=FMath::Max(Clock,1.f);if(HordeRemaining<=0&&Seed>=HordeTarget())Clock=0;}
 if(Clock<=0){
  if(Phase==0)Next();
  else if(Phase==1){
   Points+=500;Scrap+=3;Phase=!Marathon&&Wave==5?2:0;Clock=Phase==2?60:70;PulseLeft=0;
   if(Phase==0){for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)Z->Horde=false;PlaceSupplies();if(Public)ReturnFallen();}
  }
  else{Phase=4;return;}
 }
 Direct(D);
}
ARunner::ARunner(const FObjectInitializer& Init):Super(Init.SetDefaultSubobjectClass<URunnerMove>(ACharacter::CharacterMovementComponentName)){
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
 DOREPLIFETIME(ARunner,DisplayName);DOREPLIFETIME(ARunner,Owned);DOREPLIFETIME(ARunner,Life);DOREPLIFETIME(ARunner,Personal);DOREPLIFETIME(ARunner,Shots);DOREPLIFETIME(ARunner,Hits);DOREPLIFETIME(ARunner,Headshots);DOREPLIFETIME(ARunner,Eliminations);DOREPLIFETIME(ARunner,Rank);DOREPLIFETIME(ARunner,Bleed);DOREPLIFETIME(ARunner,Aid);DOREPLIFETIME(ARunner,Tool);DOREPLIFETIME(ARunner,Clip);DOREPLIFETIME(ARunner,ReloadTime);DOREPLIFETIME(ARunner,ReloadLength);DOREPLIFETIME(ARunner,ReloadEmpty);DOREPLIFETIME(ARunner,Shells);DOREPLIFETIME(ARunner,Carbine);DOREPLIFETIME(ARunner,Cells);DOREPLIFETIME(ARunner,Cans);DOREPLIFETIME(ARunner,LampOn);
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
 if(Hosting())return; // the lobby server already settled it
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
  if(auto Link=ULobbyLink::Get(this))if(Link->Active())Link->SetName(LocalDisplayName);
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
void ARunner::LeaveMatch(){
 Leaving=true;if(auto Link=ULobbyLink::Get(this))if(Link->Travelled&&Link->Go)Link->Leave();
 StopRoom();UGameplayStatics::OpenLevel(this,TEXT("/Game/Night/DriveIn"));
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
// Colliders carry no material, so judge by what they belong to and where they are.
static ESurface SurfaceOf(const FHitResult& H){
 if(Cast<AHollow>(H.GetActor())||Cast<ARunner>(H.GetActor()))return ESurface::Flesh;
 const auto C=H.GetComponent();if(!C)return ESurface::Stone;
 if(C->ComponentHasTag(TEXT("Board"))||C->ComponentHasTag(TEXT("Torch")))return ESurface::Wood;
 if(C->ComponentHasTag(TEXT("1")))return ESurface::Metal;
 const FString Kind=SurfaceTag(C);if(!Kind.IsEmpty())return Kind==TEXT("Wood")?ESurface::Wood:Kind==TEXT("Metal")?ESurface::Metal:Kind==TEXT("Stone")?ESurface::Stone:ESurface::Dirt;
 if(const auto Box=Cast<UBoxComponent>(C)){const FVector E=Box->GetUnscaledBoxExtent();if(FMath::IsNearlyEqual(E.X,E.Y,3.)&&E.X>18&&E.X<48&&E.Z>140)return ESurface::Wood;if(FMath::Max(E.X,E.Y)<60)return ESurface::Metal;if(FMath::Min(E.X,E.Y)<8)return ESurface::Wood;}
 return ESurface::Stone;
}
void ARunner::Hurt(int32 Damage,const FVector& From){
 if(Life<=0)return;Life=FMath::Max(0,Life-Damage);Recovery=0;Stress=FMath::Min(1.2f,Stress+Damage*.014f);
 if(Life==0){Bleed=25;Helping=false;ReloadTime=0;GetCharacterMovement()->DisableMovement();}
}
void ARunner::BeginReload(){
 if(Tool<2||Tool>5||ReloadTime>0||Clip>=Capacity(Tool))return;
 const int32* Stock=Spare(Tool);if(Stock&&*Stock<=0)return;
 ReloadEmpty=Clip<=0;ReloadLength=Tool==3?.74f:(Tool==5?2.35f:Tool==2?1.85f:1.4f)*(ReloadEmpty?1.f:.86f);ReloadTime=ReloadLength;
}
void ARunner::StepReload(float D){
 if(ReloadTime<=0||(ReloadTime-=D)>0)return;
 ReloadTime=0;int32* Stock=Spare(Tool);const int32 Most=Capacity(Tool);
 if(Tool==3){ // one shell at a time until full, empty or interrupted
  if(Shells>0&&Clip<Most){Clip++;Shells--;}
  if(Shells>0&&Clip<Most)ReloadTime=ReloadLength=.54f;else if(ReloadEmpty)Cool=.55f;
  return;
 }
 const int32 Load=Stock?FMath::Min(Most-Clip,*Stock):Most-Clip;Clip+=Load;if(Stock)*Stock-=Load;
}
bool ARunner::Indoors() const{
 FHitResult Roof;const FVector Ear=GetActorLocation()+FVector(0,0,70);return GetWorld()->LineTraceSingleByObjectType(Roof,Ear,Ear+FVector(0,0,460),FCollisionObjectQueryParams(ECC_WorldStatic));
}
FVector ARunner::Muzzle() const{
 static const FVector Ends[]={FVector::ZeroVector,FVector::ZeroVector,FVector(17,0,3.6),FVector(69,0,.8),FVector(35,0,1.5),FVector(84.5,-.2,1.9)};
 const FVector End=Ends[FMath::Clamp(Tool,0,5)];
 if(IsLocallyControlled())return View->GetComponentTransform().TransformPosition(End);
 return Carry?Carry->GetComponentTransform().TransformPosition(End):GetActorLocation()+FVector(0,0,48)+GetBaseAimRotation().Vector()*60;
}
// Hands and sound follow the same clock: each cue fires as the motion reaches it.
void ARunner::ReloadCues(float T,bool Mine){
 auto F=AGunFX::Get(this);if(!F)return;if(T<=0||T<LastCue)LastCue=0;if(T<=0)return;
 auto At=[&](float When,const FString& Name,float Volume){if(LastCue<When&&T>=When){if(Mine)F->Cue(Name,Volume,FMath::FRandRange(.97f,1.03f));else F->At(Name,GetActorLocation()+FVector(0,0,40),Volume,1,0);}};
 if(Tool==3)At(.47f,F->Vary(TEXT("ShellIn"),4),.95f);
 else if(Tool==2||Tool==5){const TCHAR* Kind=Tool==5?TEXT("Rifle"):TEXT("Pistol");At(.21f,FString(TEXT("MagOut"))+Kind,.9f);At(.665f,FString(TEXT("MagIn"))+Kind,.95f);if(ReloadEmpty)At(.75f,Tool==5?TEXT("BoltRifle"):TEXT("SlidePistol"),.9f);}
 else{At(.2f,TEXT("MagOutRifle"),.7f);At(.7f,TEXT("MagInRifle"),.7f);}
 LastCue=T;
}
// Each gun kicks in its own way: the pistol snaps up and settles, the shotgun shoves, the
// rifle climbs hard for a few rounds and then wanders.
void ARunner::Recoil(){
 struct FKick {float Climb,Side,Shove,Flip,Lean,Lens,Shake;};
 static const FKick Kicks[]={{},{},{1.35f,.42f,4.6f,10.5f,2.6f,1.1f,.38f},{4.9f,1.05f,12.5f,14.f,5.5f,5.2f,.9f},{1,.25f,4,5,1.2f,1,.32f},{.62f,.36f,3.3f,2.5f,1.7f,.95f,.27f}};
 const FKick& K=Kicks[Tool];Burst=SinceShot<.3f?Burst+1:0;SinceShot=0;const float Steady=1-.32f*Zoom,Phase=Tool==5?(Burst<5?1.3f:.72f):1.f;
 PunchTarget=FMath::Min(PunchTarget+K.Climb*Phase*Steady*FMath::FRandRange(.88f,1.12f),Tool==3?6.5f:5.f);
 SideTarget=FMath::Clamp(SideTarget+((Tool==5?FMath::Sin(Burst*.62f)*1.1f:0)+FMath::FRandRange(-1.f,1.f))*K.Side*Steady,-3.f,3.f);
 Back.Speed+=K.Shove*30*(1-.35f*Zoom);Rise.Speed+=K.Flip*26*(1-.62f*Zoom)*FMath::FRandRange(.9f,1.1f);Roll.Speed+=K.Lean*26*(FMath::RandBool()?1:-1)*(1-.5f*Zoom);Twist.Speed+=FMath::FRandRange(-1.f,1.f)*K.Lean*13*(1-.6f*Zoom);Zap.Speed+=K.Lens*24;
 Trauma=FMath::Min(1.f,Trauma+K.Shake);Kick=1;Smoulder=FMath::Min(1.5f,Smoulder+(Tool==3?1.1f:Tool==5?.16f:.35f));
 if(Tool==3){PumpClock=0;Pumped=false;Ejected=false;}
}
void ARunner::Use_Implementation(int32 Act,FRotator Aim){
 auto S=GetWorld()->GetGameState<AField>();if(!S||S->District<0||S->Phase>=3||Aim.ContainsNaN())return;
 if(Act==61){Helping=false;return;}
 if(Life<=0)return;
 if(Act==60){Helping=true;return;}
 if(Act==46&&Rank<3&&S->Scrap>=8+Rank*4&&FVector::Dist(GetActorLocation(),Bench)<460){S->Scrap-=8+4*Rank;Rank++;return;}
 if(Act==20){if(S->Public)S->CallHorde(this);else if(IsLocallyControlled())S->Next();return;}
 if(Act>=30&&Act<=38){
  int T=Act-30;if(T<6&&!(Owned&(1<<T)))return;
  if(Tool<6)Rounds[Tool]=Clip;Tool=T;ReloadTime=0;Clip=T<6?Rounds[T]:0;return;
 }
 if(Act==62||Act==63){LampOn=Act==62;return;}
 if(Act==10){BeginReload();return;}
 if(Act==50){ // take a stash
  for(auto& Item:S->Supplies)if(!Item.Taken&&Reaches(Item.Point,GetActorLocation())&&Cans<3){
   Item.Taken=true;Cans++;S->Scrap+=Item.Kind==0?8:4;Shells=FMath::Min(48,Shells+(Item.Kind==1?14:6));Carbine=FMath::Min(240,Carbine+(Item.Kind==1?75:30));if(Item.Kind==1)Cells=FMath::Min(32,Cells+8);if(Item.Kind==2)Life=FMath::Min(100,Life+60);
   Personal+=250;S->Points+=250;S->BuildSupplies();S->Noise(GetActorLocation(),700);S->ForceNetUpdate();break;
  }
  return;
 }
 if(Act==51){if(Cans>0&&S->Fuel<98&&FVector::Dist2D(GetActorLocation(),Gen)<380){Cans--;S->Fuel=FMath::Min(100.f,S->Fuel+45);Personal+=150;S->Points+=150;S->Network();}return;}
 if(Act>=40&&Act<=45&&FVector::Dist(GetActorLocation(),Bench)<460){
  int Prices[]={4,2,1,6,12,16};int Num=Act-40;
  // Owned guns sell a refill of ammunition instead.
  const bool Refill=Num>2&&(Owned&(1<<Num));if(Refill)Prices[Num]=3;if(S->Scrap<Prices[Num])return;if(Refill){S->Scrap-=3;int32& Stock=*Spare(Num);const int32 Most[]={0,0,0,48,32,240},More[]={0,0,0,12,8,60};Stock=FMath::Min(Most[Num],Stock+More[Num]);return;}
  S->Scrap-=Prices[Num];
    if(Num==0)Life=FMath::Min(100,Life+40);
  else if(Num==1)S->Torches+=2;else if(Num==2)S->Boards+=3;else Owned|=1<<Num;
  return;
 }
 if(Act!=1&&Act!=2)return;
 // A shotgun can stop loading and fire what it has.
 if(ReloadTime>0){if(Tool!=3||Clip<=0)return;ReloadTime=0;Cool=0;}
 if(Cool>0)return;
 FVector Start=Eye->GetComponentLocation(),Direction=Aim.Vector();
 bool Ranged=Tool>=2&&Tool<=5;
 if(Ranged&&Clip<=0){BeginReload();return;}
 if(Ranged&&Act==2)return;
 if(Ranged){Clip--;Shots++;static const float Loud[]={0,0,2700,4300,2300,3700};S->Noise(GetActorLocation(),Loud[Tool]*(Indoors()?.75f:1.f));}bool ConnectedShot=false,HeadshotShot=false;
 float Rate[]={.42f,.38f,.17f,.86f,.44f,.105f,.24f,.27f,.26f};Cool=Rate[Tool];
 FCollisionQueryParams Params(SCENE_QUERY_STAT(Shot),false,this);
 FHitResult H;FVector End=Start+Direction*(Ranged?10000:Tool==0?235:500);
 int Traces=Tool==3?8:1;TArray<FShotMark> Marks;
 for(int j=0;j<Traces;j++){
  FVector RayEnd=j?Start+FMath::VRandCone(Direction,.052f)*6000:End;
  bool Found=GetWorld()->LineTraceSingleByChannel(H,Start,RayEnd,ECC_Visibility,Params);
  FShotMark& Seen=Marks.AddDefaulted_GetRef();Seen.Point=Found?H.ImpactPoint:RayEnd;Seen.Normal=Found?H.ImpactNormal:FVector::UpVector;Seen.Surface=uint8(Found?SurfaceOf(H):ESurface::None);
  if(!Found)continue;
  if(auto Ally=Cast<ARunner>(H.GetActor())){Seen.Surface=uint8(ESurface::Flesh);if(S->FriendlyFire&&Ally!=this&&Ally->Life>0&&Ally->Immunity<=0&&(Ranged||Tool==0)){int Damage[]={20,0,12,6,16,12};Ally->Hurt(Damage[Tool],GetActorLocation());}continue;}
  if(AHollow* Z=Cast<AHollow>(H.GetActor())){
   static const float Damage[]={58,18,34,21,46,31,0,0,0};
   const float Far=Tool==3?FMath::GetMappedRangeValueClamped(FVector2f(800,2400),FVector2f(1,.3f),H.Distance):Tool==2?FMath::GetMappedRangeValueClamped(FVector2f(2500,5000),FVector2f(1,.65f),H.Distance):1;
   if(Z->Health>0){
    bool Head=false;if(Ranged&&!ConnectedShot){Hits++;ConnectedShot=true;}
    Z->Shot(H,Direction,Tool,Damage[Tool]*Far*(4+Rank)/4,Head,H.Distance);if(!Ranged)Head=false;
    if(Head&&!HeadshotShot){Headshots++;HeadshotShot=true;}Seen.Surface=uint8(Head?ESurface::Head:ESurface::Flesh);
    int Earn=(Head?40:10)*(S->Bonus>0?2:1);Personal+=Earn;S->Points+=Earn;
    if(Z->Health<=0){Eliminations++;Personal+=(Z->Kind==Brute?500:100)*S->Combo*(S->Bonus>0?2:1);}
   }else Seen.Surface=uint8(ESurface::Flesh);
   if(Tool==4)for(TActorIterator<AHollow> It(GetWorld());It;++It)if(*It!=Z&&It->Health>0&&FVector::Dist(It->GetActorLocation(),H.ImpactPoint)<460)It->Hit(40,Direction);
   continue;
  }
  if(Tool==1&&S->Scrap>0&&S->Grid<250&&H.GetComponent()->ComponentHasTag(TEXT("1"))){S->Grid=FMath::Min(250,S->Grid+40);S->Scrap--;break;}
  if(Tool==0||Tool>=6){
   if(Act==1){
    for(int k=0;k<S->Parts.Num();k++)if(FVector::Dist(S->Parts[k].Point,H.ImpactPoint)<91){
     if(S->Parts[k].Kind==7)S->Torches++;else S->Boards++;S->Parts.RemoveAt(k);S->BuildParts();S->Network();break;
    }
   }else if(Tool>=6&&S->Parts.Num()<160){
    FVector P=H.ImpactPoint+H.ImpactNormal*48;
    P=FVector(FMath::GridSnap(P.X,100.),FMath::GridSnap(P.Y,100.),P.Z);
    {FHitResult Base;FCollisionQueryParams Skip(NAME_None,false,this);if(!GetWorld()->LineTraceSingleByObjectType(Base,P+FVector(0,0,20),P-FVector(0,0,260),FCollisionObjectQueryParams(ECC_WorldStatic),Skip)||Base.bStartPenetrating)return;P.Z=Base.ImpactPoint.Z+50;}
    if(FVector::Dist2D(P,Gen)<149||FVector::Dist2D(P,Exit)<124)return;
    for(TActorIterator<ARunner> It(GetWorld());It;++It)if(FVector::Dist2D(P,It->GetActorLocation())<95)return;
    for(auto& Item:S->Parts)if(FVector::Dist(Item.Point,P)<84)return;
    int Cost=Tool==8?2:1;int32& Stock=Tool==7?S->Torches:S->Boards;if(Stock<Cost)return;
    Stock-=Cost;FPart B;B.Point=P;B.Kind=Tool;S->Parts.Add(B);S->BuildParts();S->Network();S->Noise(P,650);
   }
  }
 }
 if(Ranged||Tool==0)S->Volley(this,Start,uint8(Tool),Marks);
}
namespace Night {
static const TCHAR* GraphicsNames[]={TEXT("Low"),TEXT("High"),TEXT("Melt My GPU"),TEXT("Cinematic")};
static const TCHAR* EffectNames[]={TEXT("Bloom"),TEXT("Depth of field"),TEXT("Motion blur"),TEXT("Color grading"),TEXT("Sensor noise"),TEXT("Camera lens")};
struct FMenuRow {
 int Id;
 FString Caption;
 float X,Y,W,H;
 bool Enabled=true;
 bool Quiet=false;
};
static TArray<FMenuRow> Rows(ARunner* P,AField* S){
 TArray<FMenuRow> R;
 auto Add=[&](int Id,FString Caption,float X,float Y,float W,float H=.057f,bool Enabled=true,bool Quiet=false){R.Add(FMenuRow{Id,Caption,X,Y,W,H,Enabled,Quiet});};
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
  const auto Link=ULobbyLink::Get(P);if(Link&&Link->Travelled)return R;
  if(P->Menu==9&&Link){
   if(Link->Lobby){
    const bool Open=Link->Phase==TEXT("waiting")||Link->Phase==TEXT("countdown");
    Add(80,Link->Ready?TEXT("CANCEL"):TEXT("READY"),.064,.345,.344,.095,Open,Link->Ready);
    Add(81,TEXT("Leave lobby"),.064,.785,.344,.06);return R;
   }
   Add(74,FString::Printf(TEXT("Display name / %s"),*P->LocalDisplayName),.064,.283,.344,.056);
   for(int32 i=0;i<UE_ARRAY_COUNT(MapChoices);i++){
    const auto Room=Link->Room(MapChoices[i]);const bool Playing=Room&&(Room->Phase==TEXT("playing")||Room->Phase==TEXT("loading"));
    Add(1+i,FString::Printf(TEXT("0%d   %s%s"),i+1,Maps[MapChoices[i]],!Room?TEXT(""):*FString::Printf(TEXT("    %d / %d%s"),Room->Players,Link->Max,Playing?TEXT("    IN MATCH"):TEXT(""))),.064,.355+i*.085,.344,.072,Room&&Room->Players<Link->Max);
   }
   if(!Link->Active())Add(82,TEXT("Try again"),.064,.632,.344,.056);
   Add(76,TEXT("Private lobby"),.064,.705,.167,.056);Add(77,TEXT("Join invite"),.241,.705,.167,.056);
   Add(9,TEXT("Back"),.064,.785,.344,.06);
   return R;
  }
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
   Add(2,TEXT("Multiplayer"),.064,.43,.344,.07);
   Add(75,TEXT("How to play"),.064,.515,.167,.07);Add(8,TEXT("Settings"),.241,.515,.167,.07);
   Add(70,TEXT("Update game"),.064,.785,.21,.06);
   Add(7,TEXT("Quit"),.287,.785,.121,.06);
   Add(71,P->Endless?TEXT("Mode / Endless"):TEXT("Mode / Extraction"),.51,.516,.418,.06);
   Add(72,FString::Printf(TEXT("Difficulty / %s"),DifficultyNames[S->Difficulty]),.51,.69,.418,.06);
  } }else if(P->Menu==2){
  Add(9,TEXT("Resume"),.321,.39,.358);Add(75,TEXT("How to play"),.321,.47,.358);Add(8,TEXT("Settings"),.321,.55,.358);
  Add(10,P->Invite.IsEmpty()?TEXT("Controls"):TEXT("Copy room invite"),.321,.63,.358);
  Add(20,TEXT("Leave session"),.321,.71,.358);
 }else if(P->Menu==3){
  const TCHAR* Names[]={TEXT("1   Heal             4"),TEXT("2   Torches       2"),TEXT("3   Boards         1"),P->Owned&8?TEXT("4   Shells +12      3"):TEXT("4   Shotgun"),P->Owned&16?TEXT("5   Arc cells +8     3"):TEXT("5   Arc Reel       12"),P->Owned&32?TEXT("6   Rifle ammo +60  3"):TEXT("6   Assault rifle")};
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
  float Load=ReloadTime>0?(Tool==3?.7f:FMath::Sin(PI*FMath::Clamp(ReloadTime/ReloadLength,0.f,1.f))):0;
  if(!IsLocallyControlled())ReloadCues(ReloadTime>0?FMath::Clamp(1-ReloadTime/ReloadLength,.001f,1.f):0,false);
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
  if(!IsLocallyControlled()&&GetActorLocation().Z<-1700)SetActorLocation(SpawnSpot(GetWorld(),this),false,nullptr,ETeleportType::TeleportPhysics);
  StepReload(Dt);
  if(GaitMode==1&&GetVelocity().SizeSquared2D()>300000&&(Steps-=Dt)<=0){Steps=.5f;if(auto Night=GetWorld()->GetGameState<AField>())Night->Noise(GetActorLocation(),620);}
 }
 auto PC=Cast<APlayerController>(Controller);if(!PC||!PC->IsLocalController())return;
 auto S=GetWorld()->GetGameState<AField>();if(!S)return;
 if(!PendingDirectory.IsEmpty()&&Dir.IsEmpty()){Dir=PendingDirectory;PendingDirectory.Reset();Relay=PendingHandle;Travelled=true;Joining=false;Status=TEXT("Co-op");if(GetNetMode()==NM_Standalone){StopRoom();Travelled=false;Status=TEXT("Connection failed. Copy a new invite.");}}
 ReadRoom();
 if(auto Link=ULobbyLink::Get(this)){
  if(Link->Travelled){
   if(GetNetMode()==NM_Standalone&&GetWorld()!=Link->From.Get()){ // back on the title screen
    Link->Travelled=false;Menu=9;if(Link->Go){Link->Leave();Status=TEXT("Lost connection to the match.");}
   }else if(!Link->Go){if(!Leaving)LeaveMatch();return;} // the match is over
  }else if(S->District<0&&GetNetMode()==NM_Standalone&&Link->Go&&Link->Port){
   StopRoom();Link->Travelled=true;Link->From=GetWorld();
   PC->ClientTravel(FString::Printf(TEXT("127.0.0.1:%d"),Link->Port),TRAVEL_Absolute);return;
  }
 }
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
   NextRoom=FCString::Strcmp(Underfoot(this),TEXT("Wood"))==0?1:2;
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
 if(auto Link=ULobbyLink::Get(this))if(const FString Cue=Link->NextCue();!Cue.IsEmpty()){
  FString Verb,Value;if(!Cue.Split(TEXT(" "),&Verb,&Value))Verb=Cue;const int32 Number=FCString::Atoi(*Value);
  if(Verb==TEXT("click"))Click=Number;else if(Verb==TEXT("menu"))Menu=Number;else if(Verb==TEXT("use"))Use(Number,PC->GetControlRotation());else PC->ConsoleCommand(Cue);
 }
 if(Visible){
  int Width=0,Height=0;PC->GetViewportSize(Width,Height);
  const int PreviousHover=Hover;
  float X=0,Y=0;Hover=0;
  if(PC->GetMousePosition(X,Y)&&Width>0&&Height>0){
   X/=Width;Y/=Height;
   for(auto& Row:Rows(this,S))if(X>=Row.X&&X<Row.X+Row.W&&Y>=Row.Y&&Y<Row.Y+Row.H){Hover=Row.Enabled?Row.Id:0;break;}
   if((Menu==1||Menu==9)&&Hover>=1&&Hover<=3)PreviewChoice=Hover-1;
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
  auto Link=ULobbyLink::Get(this);if(Link&&Link->Travelled)return;
  // -LitLobby=6 joins that lobby and readies up by itself, for testing.
  if(int32 Room=0;Link&&GetNetMode()==NM_Standalone&&FParse::Value(FCommandLine::Get(),TEXT("LitLobby="),Room)&&(AutoLobby-=Dt)<=0){
   AutoLobby=1;if(Menu!=9){Menu=9;Link->Open(LocalDisplayName);}else if(Link->Online&&!Link->Lobby)Link->Join(Room);else if(Link->Lobby&&!Link->Ready&&Link->Seats.Num()>1&&Link->Phase==TEXT("waiting"))Link->SetReady(true);
  }
  if(Menu==9&&Link){
   if(Link->Left!=LastLeft){LastLeft=Link->Left;if(LastLeft>0)if(auto Cue=CombatRecording(TEXT("MenuHover")))UGameplayStatics::PlaySound2D(this,Cue,2.f,LastLeft<=3?1.25f:1.f);}
   if(Link->Lobby){
    if(Click==80||Press(EKeys::Enter))Link->SetReady(!Link->Ready);
    if(Click==81||Press(EKeys::Escape))Link->Leave();
    return;
   }
   if(Click==9||Press(EKeys::Escape)){Link->Close();Link->Failure.Reset();Status.Reset();Menu=0;return;}
   if(Click==82){Status.Reset();Link->Open(LocalDisplayName);}
   if(Click==76){Link->Close();StopRoom();UGameplayStatics::OpenLevel(this,FName(TEXT("/Game/Night/DriveIn")),true,TEXT("listen?lobby"));return;}
   if(Click==77){Link->Close();Menu=0;StartRoom(false);return;}
   if(Link->Online)for(int32 i=0;i<UE_ARRAY_COUNT(MapChoices);i++)if(Press(Keys[i])||Click==i+1){Status.Reset();Link->Join(MapChoices[i]);}
   return;
  }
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
   if((Press(EKeys::Two)||Click==2)&&Link){StopRoom();Status.Reset();Menu=9;PreviewChoice=0;Link->Open(LocalDisplayName);return;}
   if(FParse::Param(FCommandLine::Get(),TEXT("LitLocalHost"))){StopRoom();UGameplayStatics::OpenLevel(this,FName(TEXT("/Game/Night/DriveIn")),true,TEXT("listen?lobby"));return;}
   if(FParse::Param(FCommandLine::Get(),TEXT("LitLocalGuest")))StartRoom(false);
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
  if((Click==21||Press(EKeys::Enter))&&HasAuthority()){S->Fresh();Menu=0;return;}if(Click==20||Press(EKeys::Escape))LeaveMatch();
  return;
 }
 if(Press(EKeys::Escape)){Menu=Menu==0?2:0;return;}
 if(Menu==2){
  if(Click==20||Press(EKeys::Q)){LeaveMatch();return;}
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
 if(Press(EKeys::E)&&Menu==0){
  bool Took=false;auto Rustle=[&]{if(auto F=AGunFX::Get(this))F->Cue(TEXT("Draw"),1.1f,.85f);};
  for(const auto& Item:S->Supplies)if(!Item.Taken&&Reaches(Item.Point,GetActorLocation())){Took=true;if(Cans<3){Use(50,FRotator::ZeroRotator);Rustle();Status=Item.Kind==0?TEXT("Fuel can, scrap and some ammo"):Item.Kind==1?TEXT("Fuel can and plenty of ammo"):TEXT("Fuel can, medicine and some ammo");}else Status=TEXT("You can carry three fuel cans.");break;}
  if(!Took&&Cans>0&&S->Fuel<98&&FVector::Dist2D(GetActorLocation(),Gen)<380){Took=true;Use(51,FRotator::ZeroRotator);Rustle();Status=TEXT("Generator refuelled");}
  if(Took)return;
 }
 if(Press(EKeys::E)&&(Menu==3||FVector::Dist(GetActorLocation(),Bench)<460)){Menu=Menu==3?0:3;return;}
 if(Menu==3){if(Click==9)Menu=0;else for(int j=0;j<7;j++)if(Press(Keys[j])||Click==j+1)Use(40+j,FRotator::ZeroRotator);return;}
 if(WaitRelease){if(Held(EKeys::LeftMouseButton)||Held(EKeys::RightMouseButton))return;WaitRelease=false;}

 if(GetActorLocation().Z<-1700)SetActorLocation(FVector(-800,0,104),false,nullptr,ETeleportType::TeleportPhysics);
 float X,Y;PC->GetInputMouseDelta(X,Y);
 float PreviewAngle=0;if(FParse::Value(FCommandLine::Get(),TEXT("Lens="),PreviewAngle)){float PreviewPitch=-5;FParse::Value(FCommandLine::Get(),TEXT("LensPitch="),PreviewPitch);PC->SetControlRotation(FRotator(PreviewPitch,PreviewAngle,0));}
 float Gain=.115f*Sensitivity*.01f*FMath::Lerp(1.f,AimPercent*.01f,Zoom);FRotator Aim=PC->GetControlRotation();Aim.Yaw+=X*Gain;Aim.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Aim.Pitch)+Y*Gain*(Invert?-1.f:1.f),-88.,88.);Aim.Roll=0;
 // Recoil climbs and settles back on its own.
 {const float Before=Punch;Punch=FMath::FInterpTo(Punch,PunchTarget,Dt,30);PunchTarget=FMath::FInterpTo(PunchTarget,0,Dt,Tool==3?4.6f:Tool==5?5.5f:8.5f);Aim.Pitch=FMath::Clamp(Aim.Pitch+Punch-Before,-88.,88.);
 const float Was=SidePunch;SidePunch=FMath::FInterpTo(SidePunch,SideTarget,Dt,26);SideTarget=FMath::FInterpTo(SideTarget,0,Dt,4);Aim.Yaw+=SidePunch-Was;}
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
 if(Press(EKeys::F)){Lamp->ToggleVisibility();Use(Lamp->IsVisible()?62:63,Aim);if(auto F=AGunFX::Get(this))F->Cue(TEXT("Dry0"),.35f,1.5f);}
 if(Press(EKeys::N))Use(20,Aim);
 if(Press(EKeys::R))Use(10,Aim);
 for(int j=0;j<9;j++)if(Press(Keys[j]))Use(30+j,Aim);
 if(Press(EKeys::MouseScrollUp)||Press(EKeys::MouseScrollDown)){
  int T=Tool;do{T=(T+(Press(EKeys::MouseScrollUp)?1:8))%9;}while(T<6&&!(Owned&(1<<T)));Use(T+30,Aim);
 }
 if(Shown!=Tool){const bool First=Shown<0;BuildWeapon();PumpClock=9;Pumped=Ejected=true;LoadHand=0;Predicted=Clip;Back.At=-7;Rise.At=-24;if(!First&&Tool<6)if(auto F=AGunFX::Get(this))F->Cue(TEXT("Draw"),.7f);}
 if(FParse::Param(FCommandLine::Get(),TEXT("PartnerStudy"))&&FParse::Param(FCommandLine::Get(),TEXT("LitLocalHost"))&&GetNetMode()==NM_ListenServer){for(TActorIterator<ARunner> It(GetWorld());It;++It)if(*It!=this){It->SetActorLocation(GetActorLocation()+FVector(268,-75,0));It->SetActorRotation(FRotator(0,113,0));}}
 float Rate[]={.44f,.39f,.18f,.87f,.46f,.112f,.26f,.29f,.28f};
 LocalDelay-=Dt;SinceShot+=Dt;HitFlash=FMath::Max(0.f,HitFlash-Dt*5);
 if(HasAuthority()||ReloadTime>0||SinceShot>.45f)Predicted=Clip;
 const bool Trigger=Held(EKeys::LeftMouseButton)||AutoFire||(Rehearse&&Clock>9.6f&&Clock<11);
 if(LocalDelay<=0&&(ReloadTime<=0||(Tool==3&&Clip>0))&&(Trigger||(Tool>=6&&Held(EKeys::RightMouseButton)))){
  const bool Armed=Tool>=2&&Tool<6,Live=Armed&&Predicted>0;auto F=AGunFX::Get(this);
  Use(Held(EKeys::RightMouseButton)&&!Trigger?2:1,Aim);LocalDelay=Rate[Tool];
  if(Live){
   if(!HasAuthority())Predicted--;
   if(F){F->Fire(Tool,Muzzle(),Aim.Vector(),true,Indoors());if(AutoFire)UE_LOG(LogTemp,Display,TEXT("TRIGGER tool %d at %.2f"),Tool,GetWorld()->GetTimeSeconds());const FTransform At=View->GetComponentTransform();if(Tool==2)F->Eject(2,At.TransformPosition(FVector(5,1.6,5)),At.GetUnitAxis(EAxis::Y),GetVelocity());if(Tool==5)F->Eject(5,At.TransformPosition(FVector(9,3,4.5)),At.GetUnitAxis(EAxis::Y),GetVelocity());}
   Recoil();LeadYaw+=FMath::FRandRange(-.35f,.35f);
  }else if(Armed){if(F)F->Cue(F->Vary(TEXT("Dry"),3),.8f);LocalDelay=.4f;Rise.Speed-=22;}
  else Kick=1;
 }
 const bool Gun=Tool>=2&&Tool<6;
 Zoom=FMath::FInterpTo(Zoom,Gun&&(Held(EKeys::RightMouseButton)||FParse::Param(FCommandLine::Get(),TEXT("TestOptic")))&&ReloadTime<=0?1.f:0.f,Dt,16);
 const float Rapid=GetVelocity().Size2D();const bool OnGround=GetCharacterMovement()->IsMovingOnGround();
 if(OnGround&&Rapid>60)Gait+=Dt*PI/FMath::Clamp(175.f/Rapid,.28f,.56f);
 const bool Footfall=FMath::FloorToInt(Gait/PI)!=LastFootfall;LastFootfall=FMath::FloorToInt(Gait/PI);
 if(S->District>=0&&Menu==0&&Footfall){{
   auto Recording=GroundStep(this,FootVariant++);
   if(Recording)UGameplayStatics::PlaySound2D(this,Recording,.17f,RecordingPitch(this,.94f,1.06f));
   else PlayStep(this,CreateAtmosphere(this,2),.17f);
  }} Step+=Dt*(1.4+GetVelocity().Size2D()*.017);Kick=FMath::Max(0.f,Kick-7*Dt);
 {const float Step60=FMath::Min(Dt,.05f)/3;for(int32 i=0;i<3;i++){Back.Run(Step60,270,21);Rise.Run(Step60,Tool==3?150:230,Tool==3?16:19);Roll.Run(Step60,190,15);Twist.Run(Step60,190,15);Zap.Run(Step60,330,27);}}
 const float Duration=FMath::Max(.1f,ReloadLength);const bool Tube=Tool==3;
 if(Tube&&LastCue>0&&ReloadTime<=0&&ReloadEmpty&&Clip>0){PumpClock=.12f;Pumped=false;Ejected=true;} // chamber the first shell
 if(HasAuthority()||ReloadTime<=0||FMath::Abs(SmoothReload-ReloadTime)>.14f)SmoothReload=ReloadTime;
 else SmoothReload=FMath::Max(0.f,FMath::FInterpTo(SmoothReload-Dt,ReloadTime,Dt,4.f));
 float T=FMath::Clamp(1.f-SmoothReload/Duration,0.f,1.f);
 if(GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("LitTest")))FParse::Value(FCommandLine::Get(),TEXT("Pose="),T);
 auto Ease=[T](float A,float B){float Q=FMath::Clamp((T-A)/(B-A),0.f,1.f);return Q*Q*(3-2*Q);};
 bool Detailed=Tool==2||Tool==5;
 {const float Was=LastCue;ReloadCues(ReloadTime>0?FMath::Max(T,.001f):0,true);
  if(Detailed&&ReloadTime>0){if(Was<.21f&&LastCue>=.21f)Rise.Speed+=45;if(Was<.665f&&LastCue>=.665f){Rise.Speed+=95;Trauma=FMath::Min(1.f,Trauma+.16f);}if(ReloadEmpty&&Was<.75f&&LastCue>=.75f){Back.Speed+=55;Roll.Speed-=60;}}
  if(Tube&&ReloadTime>0&&Was<.47f&&LastCue>=.47f){Rise.Speed+=42;Back.Speed-=18;Trauma=FMath::Min(1.f,Trauma+.1f);}}
 LoadHand=FMath::FInterpTo(LoadHand,Tube&&ReloadTime>0?1.f:0.f,Dt,ReloadTime>0?10:8);PumpClock+=Dt;
 if(Tube&&!Pumped&&PumpClock>=.17f){Pumped=true;if(auto F=AGunFX::Get(this))F->Cue(F->Vary(TEXT("Pump"),3),.95f);Back.Speed-=70;Rise.Speed+=70;Roll.Speed+=50;}
 if(Tube&&!Ejected&&PumpClock>=.3f){Ejected=true;if(auto F=AGunFX::Get(this)){const FTransform At=View->GetComponentTransform();F->Eject(3,At.TransformPosition(FVector(6,4.6,2)),At.GetUnitAxis(EAxis::Y),GetVelocity());}}
 float Arc=Tube?LoadHand:Detailed?Ease(0,.21)-Ease(ReloadEmpty?.8f:.74f,1):FMath::Sin(T*PI);
 float Pull=Ease(.2,.41)-Ease(.48,.71),Seat=Ease(.675,.718)-Ease(.718,.76);
 float Reach=Ease(.03,.194)-Ease(.735,.98),Cycle=ReloadEmpty?Ease(.745,.815)-Ease(.815,.86):0;
 const float Open=Tool==2?(ReloadTime>0?(ReloadEmpty?1-Ease(.765,.795):0):Predicted<=0?1:0):Cycle;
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
   else if(Piece->ComponentHasTag(TEXT("Action")))Piece->SetRelativeLocation(FVector(-(Long?6:3.4f)*FMath::Max(Open,FMath::Max(0.f,Kick*1.6f-.6f)),0,0));
  }
 }else if(Tube){
  // The left hand works the pump, or fetches a shell, brings it under the receiver and thumbs it in.
  auto Smooth=[](float X,float A,float B){const float Q=FMath::Clamp((X-A)/(B-A),0.f,1.f);return Q*Q*(3-2*Q);};
  const float Slide=-10.f*(Smooth(PumpClock,.17f,.30f)-Smooth(PumpClock,.35f,.50f)),In=Ease(.04f,.44f),Push=Ease(.45f,.6f),Away=Ease(.64f,1.f);
  const FVector Pouch(-30,-6,-33),Port(-29,.5f,-5.5f);const FVector Path=FMath::Lerp(FMath::Lerp(Pouch,Port,In)+FVector(6,0,2.6)*Push,Pouch,Away);
  const FVector Move=FMath::Lerp(FVector(Slide,0,0),Path,LoadHand);const FRotator Wrist(14*LoadHand,-6*LoadHand,-24*LoadHand);const FVector Palm(38,-2,-3);
  for(auto Piece:View->GetAttachChildren()){
   const bool Hand=Piece->ComponentHasTag(TEXT("Support")),Shell=Piece->ComponentHasTag(TEXT("Magazine"));
   if(Hand||Shell)Piece->SetRelativeLocationAndRotation(Palm-Wrist.RotateVector(Palm)+Move,Wrist);
   else if(Piece->ComponentHasTag(TEXT("Action")))Piece->SetRelativeLocation(FVector(Slide*(1-LoadHand),0,0));
   if(Shell)Piece->SetVisibility(LoadHand>.35f&&Push<.9f&&ReloadTime>0);
  }
 }
 FVector P=FMath::Lerp(FVector(53,17.2,-24.9),FVector(43.5,0,-13.5),Zoom);
 if(Tool==2)P=FMath::Lerp(FVector(43,13,-16),FVector(41,0,-6.3),Zoom);
 if(Tool==5)P=FMath::Lerp(FVector(44,15,-19),FVector(35,0,-13.5),Zoom);
 if(FParse::Param(FCommandLine::Get(),TEXT("StudyRifle"))&&GetNetMode()==NM_Standalone){Tool=5;Owned|=32;}
 P+=FVector(-Back.At-(Tube?3*Arc:0),(Detailed?-6:Tube?-5:5)*Arc+.6*FMath::Sin(Step)*(1-Zoom),(Detailed?6:Tube?7:-13)*Arc-Rise.At*(Zoom>.5f?.12f:.04f)+.42*FMath::Cos(Step*2)*(1-Zoom));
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
  Look.Pitch+=-Lift*1.5f*A+Dip*.22f*Weight-Surge*Weight+.22f*FMath::Sin(Breath*1.6f+.8f)*Weight+Noise(1)*2.6f+Rise.At*.07f*Weight;
  Look.Yaw+=Swing*.85f*A+.16f*FMath::Sin(Breath*.9f)*Weight+Noise(2)*2.2f;
  Look.Roll=Swing*1.55f*A+Lean*Weight+.25f*FMath::Sin(Breath*.7f)*Weight+Noise(3)*3.4f;
  Look.Pitch=FMath::Clamp(Look.Pitch,-89.,89.);
  Eye->SetWorldRotation(Look);
 }
 // Pull the gun up when a wall leaves no room for it.
 FHitResult Near;const bool Tight=Gun&&GetWorld()->LineTraceSingleByObjectType(Near,Eye->GetComponentLocation(),Eye->GetComponentLocation()+Aim.Vector()*82,FCollisionObjectQueryParams(ECC_WorldStatic));
 Blocked=FMath::FInterpTo(Blocked,Tight?FMath::Clamp(1.25f-float(Near.Distance)/82,0.f,1.f):0,Dt,11);
 const float Loose=1-Zoom,Sprinting=FMath::Clamp((Rapid-470)/200.f,0.f,1.f)*Loose;
 P+=FVector(-13*Blocked-3*Sprinting,-1.3f*FMath::Sin(Gait+.6f)*StrideAmount*Loose-4*Sprinting,-4*Blocked-3.4f*Sprinting-1.5f*FMath::Abs(FMath::Sin(Gait+.5f))*StrideAmount*Loose+Dip*.25f*Loose);
 const float Scale=Tool==2?.85f:Tool==5?.65f:.51f;
 const FRotator Hold(4*Loose+Rise.At+(Tool<2||Tool>5?6*Kick:0)+(Detailed?10:Tube?13:18)*Arc-4*Seat+42*Blocked-9*Sprinting,-11*Loose+Twist.At+(Tube?20:15)*Arc-15*Sprinting,(Tube?-34:-31)*Arc-1.2*SwayX*Loose+Roll.At+3.2f*FMath::Sin(Gait)*StrideAmount*Loose-10*Sprinting);
 const FQuat ToAim=Eye->GetComponentQuat().Inverse()*FRotator(Aim.Pitch,Aim.Yaw,0).Quaternion();
 View->SetRelativeLocation(ToAim.RotateVector(P*Scale));View->SetRelativeScale3D(FVector(Scale));
 View->SetRelativeRotation(ToAim*Hold.Quaternion());
 Lamp->SetRelativeLocation(ToAim.RotateVector(FVector(50,9*Loose,-11)));
 Lamp->SetRelativeRotation(ToAim*FRotator(.6f*FMath::Sin(Gait*2)*StrideAmount-14*Sprinting,.9f*FMath::Sin(Gait)*StrideAmount-7*Sprinting,0).Quaternion());
 Eye->SetFieldOfView((LensWarp>0?104-32*Zoom:92-28*Zoom)-Zap.At);
 // Hot barrels keep smoking for a moment.
 Smoulder=FMath::Max(0.f,Smoulder-Dt*.75f);if(Gun&&Tool!=4&&SinceShot>.1f&&Smoulder>.08f&&(Wisp-=Dt)<=0){Wisp=.055f;if(auto F=AGunFX::Get(this))F->Wisp(Muzzle(),Smoulder);}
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
    if(Mob){Mob->Kind=(Which+j)%KindCount;Mob->Variation=Which*7+j;Mob->Make();}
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
 if(FParse::Param(FCommandLine::Get(),TEXT("LitSoak"))&&!FParse::Param(FCommandLine::Get(),TEXT("FloorChase"))&&HasAuthority()&&S->TownNav.IsValid()&&IsLocallyControlled()){
  // Plays the loop on its own: raids stashes, refuels, fights, and logs pacing, spawns and frame time.
  static float Due=4,Shoot=0,Turn=0,Fast=1e9f,Worst=0;static int32 Frames=0,Peak=0,Runs=0;static double Began=0;const float Time=GetWorld()->GetTimeSeconds();
  static float Length=0;if(Length==0){Length=150;FParse::Value(FCommandLine::Get(),TEXT("SoakTime="),Length);if(FParse::Param(FCommandLine::Get(),TEXT("SoakRush")))S->Clock=5;int32 From=0;if(FParse::Value(FCommandLine::Get(),TEXT("SoakWave="),From))S->Wave=From-1;}
  if(!FParse::Param(FCommandLine::Get(),TEXT("SoakMortal")))Life=FMath::Max(Life,60);S->Grid=FMath::Max(S->Grid,60);
  if(Time>3){if(!Frames++)Began=FPlatformTime::Seconds();Worst=FMath::Max(Worst,Dt);}
  FVector Facing=GetActorLocation()+GetActorForwardVector()*500;AHollow* Foe=nullptr;double Gap=FParse::Param(FCommandLine::Get(),TEXT("SoakQuiet"))?500:2600;int32 Alive=0;
  for(TActorIterator<AHollow> Z(GetWorld());Z;++Z){if(Z->Health<=0)continue;Alive++;const double G=FVector::Dist(Z->GetActorLocation(),GetActorLocation());if(G<Gap&&Z->Sees(this)){Gap=G;Foe=*Z;}}
  const bool Armed=Foe!=nullptr;Peak=FMath::Max(Peak,Alive);
  FVector Want=Gen+FVector(-260,160,0);if(S->Phase==0&&Cans<2)for(auto& I:S->Supplies)if(!I.Taken){Want=I.Point;break;}
  if(FVector::Dist2D(Want,GetActorLocation())>190){FVector Point=Want;const FVector Sole=GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),Floor=Want-FVector(0,0,Want.Z>90&&Want.Z<101?100:0);FTownNav::FStep Go;if(!S->TownNav->Sight(Sole,Floor)&&S->TownNav->Next(S->TownNav->Route(PC,Floor,Time),Sole,Go)){Point=Go.To;if(Go.Move==FTownNav::Climb&&GetVelocity().Size()<40&&FMath::FRand()<.02f)SetActorLocation(Go.To+FVector(0,0,95),false,nullptr,ETeleportType::TeleportPhysics);}AddMovementInput((Point-GetActorLocation()).GetSafeNormal2D(),1);Facing=Point+FVector(0,0,100);}
  if(Foe)Facing=FMath::FRand()<.7f?Foe->SkullPoint():Foe->Chest();
  PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(),(Facing-Eye->GetComponentLocation()).Rotation(),Dt,9));
  if(Foe&&(Shoot-=Dt)<=0){int32 Pick=Gap<650?3:Gap>1500?2:5;FParse::Value(FCommandLine::Get(),TEXT("SoakGun="),Pick);if(Tool!=Pick&&Runs%5==0)Use(30+Pick,Aim);Runs++;Shoot=.16f;}
  AutoFire=Armed;
  for(auto& I:S->Supplies)if(!I.Taken&&Reaches(I.Point,GetActorLocation())&&Cans<3){Use(50,Aim);UE_LOG(LogTemp,Display,TEXT("SOAK stash taken: cans %d shells %d carbine %d"),Cans,Shells,Carbine);}
  if(Cans>0&&S->Fuel<98&&FVector::Dist2D(GetActorLocation(),Gen)<370){Use(51,Aim);UE_LOG(LogTemp,Display,TEXT("SOAK refuelled to %.0f"),S->Fuel);}
  if(Time>Due){
   static float Every=0;if(Every==0){Every=6;FParse::Value(FCommandLine::Get(),TEXT("SoakEvery="),Every);}Due=Time+Every;int32 Moods[10]={},Horde=0,Jammed=0;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Health>0){Moods[Z->Mood]++;Horde+=Z->Horde;Jammed+=Z->Stuck>1.5f;}
   UE_LOG(LogTemp,Display,TEXT("SOAK %3.0fs phase %d wave %d clock %.0f fuel %.0f grid %d | alive %d horde %d jammed %d | lie %d wait %d feed %d roam %d alert %d search %d hunt %d hit %d stagger %d | kills %d heat %.2f | %.0f fps worst %.0f ms, game %.1f draw %.1f gpu %.1f | spawned %d exposed %d"),Time,S->Phase,S->Wave,S->Clock,S->Fuel,S->Grid,Alive,Horde,Jammed,Moods[0],Moods[1],Moods[2],Moods[3],Moods[4],Moods[5],Moods[6],Moods[7],Moods[8],S->Kills,S->Heat,Frames/FMath::Max(.01,FPlatformTime::Seconds()-Began),Worst*1000,FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime),FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),S->Spawned,S->Exposed);Frames=0;Worst=0;
   if(FParse::Param(FCommandLine::Get(),TEXT("SoakLook")))PC->ConsoleCommand(TEXT("shot showui"));
  }
  if(Time>Length){UE_LOG(LogTemp,Display,TEXT("SOAK DONE peak %d spawned %d exposed %d kills %d"),Peak,S->Spawned,S->Exposed,S->Kills);PC->ConsoleCommand(TEXT("quit"));}
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("LitTest"))){
  float Time=GetWorld()->GetTimeSeconds();
  if(GetNetMode()==NM_Standalone&&S->District==6&&Time<1.3&&FParse::Param(FCommandLine::Get(),TEXT("DistrictSurvey")))SetActorLocation(FVector(-4100,-5190,103),false,nullptr,ETeleportType::TeleportPhysics); if(GetNetMode()==NM_Standalone&&S->District==6&&Time<1.3&&FParse::Param(FCommandLine::Get(),TEXT("ForestView")))SetActorLocation(FVector(6100,5480,103),false,nullptr,ETeleportType::TeleportPhysics);
  if(GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("TownTour"))){
   // Development tour: hold the eye at each "name x y z yaw pitch" line of -TourFile, record a frame and its average cost, then quit.
   static TArray<TArray<FString>> Stops;static bool Read=false;if(!Read){Read=true;FString Path;TArray<FString> Lines;FParse::Value(FCommandLine::Get(),TEXT("TourFile="),Path);FFileHelper::LoadFileToStringArray(Lines,*Path);for(const auto& L:Lines){TArray<FString> V;L.ParseIntoArrayWS(V);if(V.Num()>=6)Stops.Add(V);}}
   const float Each=2.2f;const int32 Stop=FMath::FloorToInt((Time-3.f)/Each);const float Part=Time-3.f-Stop*Each;
   static int32 Last=-1,Frames=0;static double Began=0;static bool Taken=false;Immunity=2;
   if(Stop>=Stops.Num())PC->ConsoleCommand(TEXT("quit"));
   else if(Stop>=0){
    const auto& Q=Stops[Stop];const auto N=[&](int32 i){return FCString::Atod(*Q[i]);};
    GetCharacterMovement()->SetMovementMode(MOVE_Flying);GetCharacterMovement()->Velocity=FVector::ZeroVector;SetActorEnableCollision(false);SetActorLocation(FVector(N(1),N(2),N(3)),false,nullptr,ETeleportType::TeleportPhysics);
    PC->SetControlRotation(FRotator(N(5),N(4),0));
    if(Stop!=Last){Last=Stop;Taken=false;Frames=0;}
    if(FParse::Param(FCommandLine::Get(),TEXT("CleanFrame"))){if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;View->SetVisibility(false,true);}
    if(Part>.9f){if(!Frames)Began=FPlatformTime::Seconds();Frames++;}
    if(Part>1.8f&&!Taken){Taken=true;UE_LOG(LogTemp,Display,TEXT("TOWN TOUR %02d %s %.0f fps gpu %.1f draw %.1f game %.1f"),Stop,*Q[0],(Frames-1)/FMath::Max(.001,FPlatformTime::Seconds()-Began),FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),FPlatformTime::ToMilliseconds(GRenderThreadTime),FPlatformTime::ToMilliseconds(GGameThreadTime));PC->ConsoleCommand(TEXT("shot"));}
   }
  }
  if(GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("FloorChase"))&&S->TownNav.IsValid()){
   // Hide on every marked floor in turn and see whether a pack arrives. -ChasePart=i/n runs a share of the posts.
   static TArray<FVector> Posts;static int32 Post=-1,Good=0,Late=0;static float Until=0;static TArray<TWeakObjectPtr<AHollow>> Pack;Immunity=2;Life=100;S->Phase=0;S->Clock=90;S->Grid=250;S->Fuel=100;
   auto& Nav=*S->TownNav;
   if(Post<0){int32 Share=0,Of=1;FString Part;if(FParse::Value(FCommandLine::Get(),TEXT("ChasePart="),Part)){FString A,B;if(Part.Split(TEXT("/"),&A,&B)){Share=FCString::Atoi(*A);Of=FMath::Max(1,FCString::Atoi(*B));}}
    int32 k=0;for(const auto* Set:{&S->Checks,&S->Caches})for(const auto& Place:*Set)if(k++%Of==Share)Posts.Add(Place);FVector One;if(FParse::Value(FCommandLine::Get(),TEXT("ChaseAt="),Part,false)){TArray<FString> V;Part.ParseIntoArray(V,TEXT(","));if(V.Num()>2){One=FVector(FCString::Atod(*V[0]),FCString::Atod(*V[1]),FCString::Atod(*V[2]));Posts={One,One,One};}}}
   static const bool Follow=FString(FCommandLine::Get()).Contains(TEXT("ChaseAt="));static float Mark=0;if(Follow&&Time>Mark){Mark=Time+.5f;FString Where;for(auto& Z:Pack)if(Z.IsValid()){const FVector Q=Z->GetActorLocation();Where+=FString::Printf(TEXT("(%.0f,%.0f,%.0f v%.0f s%.1f) "),Q.X,Q.Y,Q.Z-90,Z->GetVelocity().Size2D(),Z->Stuck);if(Z->Stuck>1){const FVector Fd=Z->GetActorForwardVector();FHitResult H;FCollisionQueryParams Skip(NAME_None,false,Z.Get());for(float Lift2:{3.f,45.f}){if(GetWorld()->SweepSingleByChannel(H,Q+FVector(0,0,Lift2),Q+FVector(0,0,Lift2)+Fd*14,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(34,89),Skip))Where+=FString::Printf(TEXT("[face %.0f lift %.0f hit %s at %s size %s n %s pen %d] "),Fd.Rotation().Yaw,Lift2,*GetNameSafe(H.GetActor()),*H.ImpactPoint.ToCompactString(),*(H.GetComponent()?H.GetComponent()->Bounds.BoxExtent:FVector::ZeroVector).ToCompactString(),*H.ImpactNormal.ToCompactString(),H.bStartPenetrating);}}}UE_LOG(LogTemp,Display,TEXT("CHASE at %.1f %s"),Time,*Where);}
   int32 Here=0,Left=0;for(auto& Z:Pack)if(Z.IsValid()){Left++;Here+=FVector::Dist(Z->GetActorLocation(),GetActorLocation())<230;}
   const bool Enough=Post>=0&&Left>0&&Here>=FMath::Min(2,Left);
   if(Post<0||Enough||Time>Until){
    if(Post>=0){if(Enough)Good++;else{Late++;FString Where;for(auto& Z:Pack)if(Z.IsValid()){const FVector Q=Z->GetActorLocation();Where+=FString::Printf(TEXT("(%.0f,%.0f,%.0f m%d s%.1f) "),Q.X,Q.Y,Q.Z-90,int32(Z->Mood),Z->Stuck);}UE_LOG(LogTemp,Warning,TEXT("CHASE late (%d ok) at %s: %s"),Good,*Posts[Post].ToCompactString(),*Where);}}
    TArray<AHollow*> Old;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)Old.Add(*Z);for(auto Z:Old)Z->Destroy();Pack.Reset();
    if(++Post>=Posts.Num()){UE_LOG(LogTemp,Display,TEXT("CHASE DONE district %d: %d reached, %d late"),S->District,Good,Late);UE_LOG(LogTemp,Display,TEXT("SOAK DONE"));PC->ConsoleCommand(TEXT("quit"));Post=0;Posts.SetNum(1);}
    else{
     const int32 At=Nav.Find(Posts[Post],3,90);if(At>=0){
      SetActorLocation(Nav.Point(At)+FVector(0,0,93),false,nullptr,ETeleportType::TeleportPhysics);GetCharacterMovement()->StopMovementImmediately();
      TArray<uint16> Cost;Nav.Search(At,Cost,420);TArray<int32> Ring;for(int32 I=0;I<Cost.Num();I++)if(Cost[I]!=FTownNav::Far&&Cost[I]>100&&Cost[I]<300)Ring.Add(I);
      for(int32 k=0;k<4&&Ring.Num();k++){auto Z=S->Spawn(Nav.Point(Ring[FMath::RandHelper(Ring.Num())]),0,3,true);if(Z){Z->Variation|=1;Z->Rouse(GetActorLocation(),true);Pack.Add(Z);}}
     }Until=Time+(Pack.Num()?75:0);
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
    if(TestMob){TestMob->Kind=0;TestMob->Health=62;TestMob->Make();}
   }
   if(Time>3.8&&Time<4.45&&HasAuthority()&&Cool<=0){
    for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Health>0&&FVector::Dist(GetActorLocation(),Z->GetActorLocation())<500){
     Use(1,(Z->GetActorLocation()+FVector(0,0,64)-Eye->GetComponentLocation()).Rotation());break;
    }
   }
   if(Time>4.65&&Time<8.5&&!bObserved){
    for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Health<=0&&Z->Down>1.4f){
      bObserved=true;UE_LOG(LogTemp,Display,TEXT("Body head height %.1f simulating %d"),Z->SkullPoint().Z,int(Z->Mesh->IsAnySimulatingPhysics()));UE_LOG(LogTemp,Display,TEXT("RANGE PASS fall %.2f kills %d"),Z->Down,S->Kills);break;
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
static const TCHAR* ModeDescription(bool Endless){return Endless?TEXT("Scavenge fuel, then clear each horde. They keep growing."):TEXT("Scavenge fuel, survive five hordes, then escape in 60 seconds.");}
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
 auto Centered=[&](const FString& A,float X,float Y,float Scale,FLinearColor C){float TW=0,TH=0;GetTextSize(A,TW,TH,GEngine->GetMediumFont(),Scale*F);Text(A,X-TW/W*.5f,Y,Scale,C);};
 auto Buttons=[&](){
  for(auto& Row:Rows(P,S)){
   const bool Active=Row.Enabled&&P->Hover==Row.Id;
   const bool Primary=Row.Enabled&&((S->District<0&&P->Menu==0&&Row.Id==1)||(P->Menu==6&&Row.Id==11)||((P->Menu==1||P->Menu==9)&&Row.Id==P->PreviewChoice+1)||(Row.Id==80&&!Row.Quiet));
   const FLinearColor Fill=Row.Quiet?(Active?FLinearColor(.17,.18,.185,.97):FLinearColor(.115,.122,.126,.97)):Active?FLinearColor(.26,.105,.044,.97):Primary?FLinearColor(.13,.088,.058,.96):Row.Enabled?FLinearColor(.038,.064,.076,.96):FLinearColor(.025,.037,.041,.91);
   Rect(Row.X,Row.Y,Row.W,Row.H,Fill);
   Rect(Row.X,Row.Y,Row.W,.0015,Active||Primary?Gold:Border);
   Rect(Row.X,Row.Y+Row.H-.0015,Row.W,.0015,Active||Primary?Gold:Border);
   if(Active||Primary)Rect(Row.X,Row.Y,.0028,Row.H,Gold);
   const float TextY=Row.Y+(Row.H-.031f)*.5f;
   if(Row.Id==80)Centered(Row.Caption,Row.X+Row.W*.5f,Row.Y+(Row.H-.045f)*.5f,2.f,Row.Quiet||!Row.Enabled?FLinearColor(.62,.65,.66):Paper);
   else Text(Row.Caption,Row.X+.014,TextY,1.32f,Row.Enabled?Paper:Muted);
  }
 };
 if(S->District<0){
  Preview(2,0,0,1,1,FLinearColor(.77,.75,.71));
  Rect(0,0,1,1,FLinearColor(.005,.012,.016,.42));
 } if(S->Phase<3&&P->Menu==8){
  Rect(.12,.05,.76,.89,FLinearColor(.005,.012,.017,.97));Rect(.12,.05,.76,.003,Gold);
  Text(TEXT("HOW TO PLAY"),.15,.075,2,Gold);
  Text(TEXT("GOAL"),.15,.145,1.35,Mint);
  Text(TEXT("Stay alive and keep the generator fuelled. You lose if everyone goes down or it reaches 0%."),.25,.147,1.27,Paper);
  Text(TEXT("Endless: kill every infected to finish a round. Each round is bigger. Last as long as you can."),.25,.177,1.27,Paper);
  Text(TEXT("Extraction: survive five timed rounds, then run to the exit within 60 seconds."),.25,.207,1.27,Paper);
  Text(TEXT("EACH ROUND"),.15,.255,1.35,Mint);
  Text(TEXT("1. Quiet: slip out to a marked stash, press E for a fuel can and ammo, and carry it back."),.25,.257,1.27,Paper);
  Text(TEXT("2. Horde: infected come in waves from one side at a time. Kills earn scrap for repairs."),.25,.287,1.27,Paper);
  Text(TEXT("Infected react to sight, your light and noise. Crouch, switch off the light, or use the pickaxe."),.25,.317,1.27,Gold);
  Text(TEXT("YOUR GEAR"),.15,.365,1.35,Mint);
  static const TCHAR* Gear[][2]={
   {TEXT("1  Pickaxe"),TEXT("Hit infected up close, or take back boards and torches. Left click.")},
   {TEXT("2  Wrench"),TEXT("Repair the generator. Left click it: +16% for 1 scrap.")},
   {TEXT("3 - 6  Guns"),TEXT("Left click fires, right click aims, R reloads. Only the pistol has endless ammo.")},
   {TEXT("7  Boards"),TEXT("Block doors and streets. Right click builds for 1 board.")},
   {TEXT("8  Torch"),TEXT("Lead a line from the generator to the receiver, max 6m apart. Right click places.")},
   {TEXT(""),TEXT("A finished line blasts infected that come near it, then recharges for 25 seconds.")},
   {TEXT("9  Barricade"),TEXT("A stronger wall that takes three hits. Right click builds for 2 boards.")}};
  for(int32 i=0;i<UE_ARRAY_COUNT(Gear);i++){Text(Gear[i][0],.25,.367+.034*i,1.27,Gold);Text(Gear[i][1],.365,.367+.034*i,1.27,Paper);}
  Text(TEXT("CONTROLS"),.15,.625,1.35,Mint);
  Text(TEXT("WASD move     Shift sprint     Ctrl crouch     Space jump     F flashlight"),.25,.627,1.27,Paper);
  Text(TEXT("E supply, stash or refuel     N call the horde early     Hold V to revive     Esc menu"),.25,.657,1.27,Paper);
  Text(TEXT("SURVIVING"),.15,.705,1.35,Mint);
  Text(TEXT("Health comes back after six seconds without being hit. Head shots kill. Leg shots cripple."),.25,.707,1.27,Paper);
  Text(TEXT("Supply sells healing, torches, boards, ammunition and damage upgrades."),.25,.737,1.27,Paper);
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
  const bool Lobby=Guest||P->Menu==6;const auto Link=ULobbyLink::Get(P);
  if(Link&&Link->Travelled){
   const int32 Which=Link->Lobby?Link->Lobby:6;int32 Index=0;for(int32 i=0;i<UE_ARRAY_COUNT(MapChoices);i++)if(MapChoices[i]==Which)Index=i;
   Preview(Index,0,0,1,1,FLinearColor(.5,.5,.48));Rect(0,.78,1,.22,FLinearColor(.005,.012,.016,.86));
   Text(Maps[Which],.064,.82,3,Paper);Text(TEXT("ENTERING THE MATCH"),.066,.90,1.3,Gold);return;
  }
  Rect(.038,.052,.398,.896,Panel);
  Rect(.038,.052,.003,.896,Gold);
  if(auto Logo=GetMapPreview(3)){
   const float Aspect=float(Logo->GetSizeX())/FMath::Max(1,Logo->GetSizeY());
   const float Width=FMath::Min(W*.30f,H*.097f*Aspect);
   DrawTexture(Logo,.062f*W,.092f*H,Width,Width/Aspect,0,0,1,1,FLinearColor::White);
  }else DrawText(TEXT("STAY LIT"),Paper,.062*W,.090*H,GEngine->GetLargeFont(),2.9*F,false);
  Text(TEXT("BLACKRIDGE  /  v0.19.0"),.067,.202,1.13,Gold);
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
  }else if(P->Menu==9&&Link){
   const bool Inside=Link->Lobby!=0;int32 Index=FMath::Clamp(P->PreviewChoice,0,2);
   if(Inside)for(int32 i=0;i<UE_ARRAY_COUNT(MapChoices);i++)if(MapChoices[i]==Link->Lobby)Index=i;
   const auto Room=Link->Room(MapChoices[Index]);
   Rect(.452,.052,.516,.896,Panel);Preview(Index,.472,.075,.475,Inside?.215f:.405f);Rect(.472,Inside?.288f:.475f,.475,.004,Gold);
   if(Inside){
    Text(FString::Printf(TEXT("%s LOBBY"),Maps[Link->Lobby]),.064,.236,1.5,Gold);
    Text(FString::Printf(TEXT("You are %s"),*Link->Name),.064,.29,1.15,Paper);
    const int32 Others=Link->Seats.Num()-1;int32 Slow=0;for(const auto& Seat:Link->Seats)Slow+=!Seat.Ready&&!Seat.You;
    if(Link->Phase==TEXT("countdown")){Text(FString::Printf(TEXT("STARTING IN %d"),Link->Left),.064,.475,2.6,Gold);Text(TEXT("Everyone is ready. Cancel to stop the countdown."),.064,.545,1.08,Paper);}
    else if(Link->Phase!=TEXT("waiting")){Text(TEXT("LOADING THE MATCH"),.064,.475,1.8,Gold);Text(TEXT("You will go in together."),.064,.53,1.08,Paper);}
    else if(!Link->Installed){Text(TEXT("SERVER IS UPDATING"),.064,.475,1.6,Gold);Text(TEXT("The server is installing the game. Try again soon."),.064,.525,1.08,Paper);}
    else if(Others<1){Text(TEXT("WAITING FOR PLAYERS"),.064,.475,1.6,Gold);Text(TEXT("You need at least two players to start."),.064,.525,1.08,Paper);}
    else if(Link->Ready){Text(Slow==1?TEXT("WAITING FOR OTHER PLAYER"):FString::Printf(TEXT("WAITING FOR %d PLAYERS"),Slow),.064,.475,1.6,Mint);Text(TEXT("The match starts once everyone is ready."),.064,.525,1.08,Paper);}
    else{Text(TEXT("READY UP TO START"),.064,.475,1.6,Paper);Text(TEXT("The match starts once everyone is ready."),.064,.525,1.08,Paper);}
    Text(TEXT("PLAYERS"),.475,.318,1.8,Paper);Text(FString::Printf(TEXT("%d / %d"),Link->Seats.Num(),Link->Max),.895,.328,1.3,Mint);
    for(int32 i=0;i<Link->Max;i++){
     const float Y=.375f+.056f*i;const bool Taken=Link->Seats.IsValidIndex(i);Rect(.475,Y,.469,.05,Discreet);Rect(.475,Y,.003,.05,!Taken?Muted:Link->Seats[i].Ready?Mint:Gold);
     if(Taken){Text(Link->Seats[i].Name+(Link->Seats[i].You?TEXT("  (you)"):TEXT("")),.488,Y+.011f,1.3,Paper);Text(Link->Seats[i].Ready?TEXT("READY"):TEXT("NOT READY"),.858,Y+.013f,1.1,Link->Seats[i].Ready?Mint:Gold);}
     else Text(TEXT("Open"),.488,Y+.012f,1.15,Muted);
    }
    Text(FString::Printf(TEXT("%s  /  %s"),!Room||Room->Endless?TEXT("ENDLESS"):TEXT("EXTRACTION"),DifficultyNames[Link->Difficulty]),.475,.85,1.25,Gold);
    Text(ModeDescription(!Room||Room->Endless),.475,.885,1.05,Paper);
   }else{
    Text(TEXT("MULTIPLAYER"),.064,.236,1.5,Gold);
    Text(Maps[MapChoices[Index]],.475,.518,2.0,Paper);
    if(Link->Online&&Room){
     const bool Playing=Room->Phase==TEXT("playing");
     Text(FString::Printf(TEXT("%d OF %d PLAYERS"),Room->Players,Link->Max),.475,.585,1.4,Mint);
     Text(Playing?FString::Printf(TEXT("Match running, round %d. You drop straight in."),FMath::Max(1,Room->Wave)):Room->Phase!=TEXT("waiting")?FString(TEXT("Starting now. You go in with them.")):Room->Players?FString(TEXT("Waiting in the lobby for everyone to ready up.")):FString(TEXT("Empty. Join and wait for another player.")),.475,.63,1.15,Paper);
     Text(FString::Printf(TEXT("%s  /  %s"),Room->Endless?TEXT("ENDLESS"):TEXT("EXTRACTION"),DifficultyNames[Link->Difficulty]),.475,.70,1.25,Gold);
     Text(ModeDescription(Room->Endless),.475,.74,1.06,Paper);
    }else{
     Text(Link->Active()?TEXT("CONNECTING"):TEXT("OFFLINE"),.475,.585,1.4,Link->Active()?Mint:Gold);
     Text(Link->Active()?FString(TEXT("Finding the server...")):Link->Failure,.475,.63,1.15,Paper);
    }
   }
   if(P->Status.IsEmpty()&&!Link->Note.IsEmpty())Text(Link->Note.Left(75),.064,.875,1.0,Gold);
  }else if(P->Menu==1){
   Text(TEXT("CHOOSE DISTRICT"),.064,.244,1.26,Gold);
   Text(TEXT("Hover a district to preview it."),.064,.632,1.08,Paper);
   const int32 Index=FMath::Clamp(P->PreviewChoice,0,2);
   const bool OnlyEndless=MapChoices[Index]==6;
   const bool SelectedEndless=OnlyEndless||P->Endless;
   Rect(.452,.052,.516,.896,Panel);
   Preview(Index,.472,.075,.475,.405);
   Rect(.472,.475,.475,.004,Gold);
   static const TCHAR* MapsIntro[]={TEXT("A snowbound listening station: radar dish, missile silo and tunnels."),TEXT("A burned logging camp: lodge, sawmill, fire lookout and old mine."),TEXT("A whole town, from its sewers to its rooftops, with a sealed hospital.")};
   Text(Maps[MapChoices[Index]],.475,.518,2.0,Paper);
   Text(MapsIntro[Index],.475,.574,1.08,Paper);
   Text(OnlyEndless?TEXT("ENDLESS ONLY"):TEXT("EXTRACTION  /  ENDLESS"),.475,.613,1.03,Mint);
   Text(OnlyEndless?TEXT("Search the town for fuel, then hold the generator against growing hordes."):ModeDescription(SelectedEndless),.475,.724,1.06,Paper);
   Text(DifficultyDescription(S->Difficulty),.475,.862,1.06,Paper);
  }else{
   Text(TEXT("FIRST-PERSON SURVIVAL"),.064,.232,1.06,Paper);
   Rect(.484,.052,.476,.896,Panel);
   Preview(2,.503,.075,.438,.342);
   Rect(.503,.414,.438,.004,Gold);
   Text(TEXT("SOLO OR ONLINE CO-OP"),.510,.437,1.46,Paper);
   Text(TEXT("Choose your rules before heading into a district."),.510,.479,1.02,Muted);
   Text(ModeDescription(P->Endless),.510,.584,1.06,Paper);
   Text(TEXT("Blackridge always uses Endless."),.510,.616,.99,Muted);
   Text(DifficultyDescription(S->Difficulty),.510,.758,1.06,Paper);
   Text(TEXT("Multiplayer has an open lobby for every district."),.064,.612,.98,Muted);
  }
  Buttons();
  if(!P->Status.IsEmpty())Text(P->Status.Left(75),.064,.875,1.0,Mint);
  return;
 }
 if(S->Phase>=3){
  DrawRect(FLinearColor(0,0,0,.76),0,0,W,H);
  Text(S->Phase==3?TEXT("EXTRACTED"):TEXT("SIGNAL LOST"),.27,.33,4,Gold);
  Text(FString::Printf(TEXT("TEAM  %d      YOU  %d"),S->Points,P->Personal),.28,.45,1.6,Gold);
  int ResultPlace=1;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Rating()>P->Rating())ResultPlace++;Text(FString::Printf(TEXT("RANK #%d   |   ROUND %d   |   ACC %d%%   |   RATING %d"),ResultPlace,S->Wave,P->Accuracy(),P->Rating()),.24,.51,1.45,Paper);if(S->Public)Text(TEXT("Back to the lobby in a few seconds."),.28,.60,1.25,Mint);Buttons();
  return;
 }
 Text(FString::Printf(TEXT("%s   %d    /    YOU  %d    /    x%d"),S->Marathon?TEXT("ENDLESS"):TEXT("TEAM"),S->Points,P->Personal,FMath::Max(1,S->Combo)),.37,.04,1.23,Gold);
 int Place=1;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Rating()>P->Rating())Place++;Text(FString::Printf(TEXT("#%d  |  %d%% ACC  |  %d KILLS  |  %d RATING"),Place,P->Accuracy(),P->Eliminations,P->Rating()),.36,.11,1.06,Mint); if(S->Marathon&&S->Phase==1)Text(FString::Printf(TEXT("HORDE %d  /  %d LEFT"),S->Wave,S->HordeRemaining),.04,.12,1.2,Mint); if(S->Bonus>0)Text(FString::Printf(TEXT("DOUBLE SCORE    %.0fs"),S->Bonus),.418,.088,1.28,Mint);
 if(P->Rank)Text(FString::Printf(TEXT("DAMAGE  +%d%%"),P->Rank*25),.817,.835,1.05,Mint);
 if(P->Life<=0){if(P->Bleed>0||!S->Public)Text(FString::Printf(TEXT("DOWN    %.0fs     /     REVIVE %.0f%%"),P->Bleed,P->Aid*40),.35,.61,1.65,Gold);else Centered(TEXT("YOU ARE BACK ONCE THIS HORDE IS BEATEN"),.5,.61,1.65,Gold);}
 int32 Mates=0,Fallen=0;
 for(TActorIterator<ARunner> Other(GetWorld());Other;++Other)if(*Other!=P){
  if(Other->Life>0||(S->Public&&Other->Bleed<=0))Text(Other->Life>0?FString::Printf(TEXT("%s    %d HP"),*Other->DisplayName,Other->Life):FString::Printf(TEXT("%s    OUT THIS ROUND"),*Other->DisplayName),.033,.825-.028*Mates++,1.16,Other->Life>0?Mint:Muted);
  else Text(FString::Printf(TEXT("%s DOWN   %dm   /   Hold V nearby   %.0f%%"),*Other->DisplayName,int(FVector::Dist(P->GetActorLocation(),Other->GetActorLocation())/100),Other->Aid*40),.295,.68-.036*Fallen++,1.48,Gold);
 }
 if(P->DamageTime>0){
  for(int i=0;i<20;i++){
   float A=(20-i)*.002f*P->DamageTime;
   FLinearColor Edge(.39,.005,.001,A);
   DrawRect(Edge,0,0,W,H*(.009*i+.01));DrawRect(Edge,0,H-H*(.009*i+.01),W,H*(.009*i+.01));
   DrawRect(Edge,0,0,W*(.006*i+.01),H);DrawRect(Edge,W-W*(.006*i+.01),0,W*(.006*i+.01),H);
  }
 }
 if(S->Phase==0)Text(FString::Printf(TEXT("HORDE %d IN %d"),S->Wave+1,FMath::CeilToInt(S->Clock)),.36,.18,2.0,Gold);auto Phase=S->Phase==0?TEXT("SCAVENGE"):S->Phase==1?TEXT("HORDE"):TEXT("EXIT  /  SOUTHWEST");
 auto Line=[&](float X,float Y,float Width,float Height,FLinearColor C){DrawRect(C,W*X,H*Y,W*Width,H*Height);};
 Line(.031,.049,.0023,.055,Gold);
 Text(FString::Printf(TEXT("%s    /    %02d       %02d:%02d"),Phase,FMath::Max(1,S->Wave),FMath::CeilToInt(S->Clock)/60,FMath::CeilToInt(S->Clock)%60),.042,.041,1.52,Paper);
 Text(FString::Printf(TEXT("%s   /   %s"),Maps[S->District],DifficultyNames[S->Difficulty]),.042,.081,1.04,FLinearColor(.69,.74,.77));
 if(P->ShowFPS&&S->District==6)Text(FString::Printf(TEXT("%.0f FPS"),1.f/FMath::Max(P->FrameSeconds,.001f)),.89,.04,1.1,Mint);
 Text(FString::Printf(TEXT("HP  %d      GENERATOR  %d%%"),FMath::Max(0,P->Life),FMath::DivideAndRoundUp(FMath::Max(0,S->Grid)*100,250)),.032,.875,1.24,Paper);
 Line(.033,.913,.142,.005,FLinearColor(.02,.02,.02,.72));
 Line(.033,.913,.066*FMath::Clamp(P->Life/100.f,0.f,1.f),.005,P->Life>30?Paper:Gold);
 Line(.107,.913,.068*FMath::Clamp(S->Grid/250.f,0.f,1.f),.005,S->Powered?Mint:Gold);
 Text(FString::Printf(TEXT("FUEL  %d%%      CANS  %d      SCRAP  %d"),FMath::CeilToInt(S->Fuel),P->Cans,S->Scrap),.033,.929,1.12,S->Fuel<20?Gold:Paper);
 Text(P->Status,.034,.157,1.17,Gold);
 // Keep the current job visible and place a small world marker on the target
 // when it is in view. Distance and turn direction remain visible off screen.
 FVector Objective=Gen;const TCHAR* TargetName=TEXT("GENERATOR");FString Task,How;bool Urgent=false;
 const bool Leader=P->HasAuthority();const int32 GridPercent=FMath::DivideAndRoundUp(FMath::Max(0,S->Grid)*100,250);
 const FSupply* Stash=nullptr;{double Near=1e9;for(const auto& Item:S->Supplies)if(!Item.Taken){const double Gap=FVector::Dist(Item.Point,P->GetActorLocation());if(Gap<Near){Near=Gap;Stash=&Item;}}}
 if(S->Phase==2){Objective=Exit;TargetName=TEXT("EXIT");Task=TEXT("RUN TO THE EXIT");How=TEXT("Reach the marker before time runs out.");Urgent=true;}
 else if(P->Cans>0&&S->Fuel<98&&(S->Phase==0||S->Fuel<45)){
  Task=TEXT("REFUEL THE GENERATOR");Urgent=S->Fuel<20;How=FVector::Dist2D(P->GetActorLocation(),Gen)<380?TEXT("Press E to pour in a can."):FString::Printf(TEXT("Carry your %s back. One can adds 45%%."),P->Cans>1?TEXT("cans"):TEXT("can"));
 }else if(Stash&&S->Fuel<(S->Phase==0?35:15)){
  Objective=Stash->Point;TargetName=TEXT("STASH");Task=S->Fuel<=0?TEXT("OUT OF FUEL"):TEXT("FIND FUEL");Urgent=true;How=TEXT("Take the can from the marked stash.");
 }else if(S->Grid<125||(S->Phase==0&&S->Grid<210&&S->Scrap>0)){
  Task=TEXT("REPAIR THE GENERATOR");Urgent=S->Grid<125;
  How=S->Scrap<=0?TEXT("Needs scrap. Kill infected to earn it."):P->Tool==1?TEXT("Hold left click on the generator."):TEXT("Press 2 for the wrench, then left click it.");
 }else if(S->Phase==0&&!S->Powered&&S->Torches>0){
  Objective=TorchSpot(S);TargetName=TEXT("PLACE TORCH HERE");Task=TEXT("BUILD THE TORCH LINE");
  How=P->Tool==7?TEXT("Right click the ground at the marker."):TEXT("Press 8 to take out a torch.");
 }else if(S->Phase==0&&Stash){
  Objective=Stash->Point;TargetName=TEXT("STASH");Task=TEXT("RAID A STASH");
  How=Reaches(Stash->Point,P->GetActorLocation())?TEXT("Press E to take it."):Stash->Point.Z>P->GetActorLocation().Z+90?TEXT("It is above you. Look for stairs or a ladder."):Stash->Point.Z<P->GetActorLocation().Z-260?TEXT("It is below you. Look for a way down."):TEXT("Fuel and ammo. Stay quiet, they are guarded.");
 }else if(S->Phase==0){
  Objective=Bench;TargetName=TEXT("SUPPLY");Task=TEXT("GEAR UP");
  How=S->Public?TEXT("Press E at Supply to buy. N votes for the horde."):Leader?TEXT("Press E at Supply to buy. N calls the horde."):TEXT("Press E at Supply to buy gear.");
 }else if(S->Marathon){
  Task=FString::Printf(TEXT("KILL THE HORDE: %d LEFT"),S->HordeRemaining);How=TEXT("Keep yourself and the generator alive.");
  // The last few can be anywhere in the district, so point straight at the closest.
  if(S->HordeRemaining<=5){
   double Near=1e9;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Health>0&&Z->Horde){const double Gap=FVector::Dist(Z->GetActorLocation(),P->GetActorLocation());if(Gap<Near){Near=Gap;Objective=Z->GetActorLocation();TargetName=TEXT("INFECTED");How=TEXT("Hunt down the last ones.");}}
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
 if(LastGrid>=0&&S->Grid<LastGrid&&(S->Fuel>0||S->Grid<LastGrid-1))AlarmUntil=GetWorld()->GetTimeSeconds()+3;
 LastGrid=S->Grid;
 if(S->Phase==1&&GetWorld()->GetTimeSeconds()<AlarmUntil)Centered(FString::Printf(TEXT("GENERATOR UNDER ATTACK  /  %d%%"),GridPercent),.5,.18,1.7,Gold);
 else if(S->Fuel<=0)Centered(FString::Printf(TEXT("GENERATOR OUT OF FUEL  /  %d%%"),GridPercent),.5,S->Phase==0?.235:.18,1.5,Gold);
 // Explain whatever is in the player's hands or in front of them.
 if(P->Menu==0&&P->Life>0){
  FString First,Second;const bool Gun=P->Tool>=2&&P->Tool<6;
  if(!Gun){First=ToolGuide[P->Tool][0];Second=ToolGuide[P->Tool][1];}
  else if(Stash&&Reaches(Stash->Point,P->GetActorLocation())){First=TEXT("E  -  Take the stash");Second=Stash->Kind==0?TEXT("Fuel can, scrap and some ammo."):Stash->Kind==1?TEXT("Fuel can and plenty of ammo."):TEXT("Fuel can, medicine and some ammo.");}
  else if(P->Cans>0&&S->Fuel<98&&FVector::Dist2D(P->GetActorLocation(),Gen)<380){First=TEXT("E  -  Refuel the generator");Second=FString::Printf(TEXT("Fuel is at %d%%. One can adds 45%%."),FMath::CeilToInt(S->Fuel));}
  else if(P->SinceShot<3){}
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
 if(P->ReloadTime>0)Text(P->Tool==3?TEXT("LOADING SHELLS"):TEXT("RELOADING"),.808,.937,1.02,Gold);
 else if(const int32* Stock=P->Spare(P->Tool)){if(P->Clip==0&&*Stock==0)Text(TEXT("NO AMMO"),.808,.937,1.02,Gold);else Text(FString::Printf(TEXT("%d SPARE"),*Stock),.909,.937,1.02,Muted*1.7f);}
 if(S->Phase==0)Text((S->Public&&S->Calls?FString::Printf(TEXT("N  call horde (%d want it)"),S->Calls):FString(TEXT("N  call horde")))+TEXT("    F  light    E  supply    1-9  gear    Esc  help"),.335,.937,1.09,Paper);
 // Short ticks confirm a hit, gold for the head.
 if(P->HitFlash>0){const float R=(7+5*(1-P->HitFlash))*F,L=7*F;const FLinearColor C=(P->HitKind?Gold:Paper).CopyWithNewOpacity(P->HitFlash*.85f);for(int32 x:{-1,1})for(int32 y:{-1,1})DrawLine(W*.5+x*R,H*.5+y*R,W*.5+x*(R+L),H*.5+y*(R+L),C,1.6f*F);}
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
