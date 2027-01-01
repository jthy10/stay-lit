#include "Ward.h"
#include "Drops.h"
#include "OperatorGround.h"
#include "ContentStreaming.h"
#include "GunFX.h"
#include "TownNav.h"
#include "PutBack.h"
#include "Mocap.h"
#include "LobbyLink.h"
#include "Account.h"
#include "AccountBooks.h"
#include "UI/LitBridge.h"
#include "UI/LitParts.h"
#include "UI/LitPrefs.h"
#include "UI/LitTheme.h"
#include "Engine/Font.h"
#include "UObject/StrongObjectPtr.h"
#include "UI/LitUI.h"
#include "Campaign.h"
#include "Cinema.h"
#include "Face.h"
#include "Score.h"
#if __has_include("Folk.h")
#include "Folk.h"
#endif
#if __has_include("Breakage.h")
#include "Breakage.h"
#endif
#include "UI/MenuStage.h"
#include "Components/AudioComponent.h"
#include "Misc/ConfigCacheIni.h"
#include "Engine/World.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Texture2D.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "UObject/UObjectIterator.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
namespace Lit {bool TestCopy();} // a copy without the updater beside it (LobbyLink.cpp)
#include "Camera/CameraActor.h"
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
#include "Components/PlanarReflectionComponent.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/ReverbEffect.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerState.h"
#include "Misc/App.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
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
#if WITH_EDITOR
#include "UObject/SavePackage.h"
#include "UObject/Package.h"
#include "UObject/UObjectHash.h"
#include "Misc/PackageName.h"
#include "PhysicsEngine/BodySetup.h"
#endif
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "PhysicsEngine/PhysicsConstraintComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformApplicationMisc.h"
#include "InputCoreTypes.h"
#include "Train.h"
#include "DrawDebugHelpers.h"
#include "Serialization/MemoryReader.h"
#include "Engine/NetConnection.h"
#include "GameFramework/PlayerState.h"
#include "Engine/GameViewportClient.h"
#include "Misc/FileHelper.h"
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,StayLit,"StayLit");
static void Pickaxe(AField* Set,USceneComponent* Root,const FTransform& At); // UI/MenuStage.inl
namespace Night {
static FVector Gen(0,0,100), Bench(-200,400,100);
// Weapon slots in the order of the number keys: pickaxe, pistol, shotgun, rifle, ray gun.
static constexpr int32 Slots5[]={0,2,3,5,4};
static const TCHAR* Maps[]={TEXT(""),TEXT(""),TEXT(""),TEXT("SKYBREAK RELAY"),TEXT("HARROW STREET"),TEXT("PINEWOOD"),TEXT("ROCKLEDGE"),TEXT("TRANSIT"),TEXT("THE MERIDIAN")}; // the last one is only in the campaign
static constexpr int32 MapChoices[]={3,5,6,4,TransitMap};
static bool IsPlayableDistrict(int32 District){return (District>=3&&District<=6)||District==Story::HotelMap;}
static const TCHAR* DifficultyNames[]={TEXT("RECRUIT"),TEXT("NORMAL"),TEXT("HARDENED"),TEXT("NIGHTMARE")};
static const TCHAR* Weapons[]={TEXT("PICKAXE"),TEXT("WRENCH"),TEXT("SIG P320"),TEXT("SHOTGUN"),TEXT("RAY GUN"),TEXT("ASSAULT RIFLE")};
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
// Darkens the picture only. The engine's own camera fade also puts the sound back to full volume, whatever the player chose.
static void Veiled(APlayerCameraManager* V,float Amount,FLinearColor Color){V->bEnableFading=Amount>0;V->bFadeAudio=false;V->FadeColor=Color;V->FadeAmount=Amount;V->FadeTimeRemaining=0;}
static UPointLightComponent* Bulb(USceneComponent* Parent,FVector P,FColor Color,float Radius,float Watts){
 auto L=Part<UPointLightComponent>(Parent,P);L->SetCastShadows(false);L->SetLightColor(FLinearColor::FromSRGBColor(Color));L->SetAttenuationRadius(Radius);L->SetIntensity(Watts);L->SetSourceRadius(16);return L;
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
// 0 off, 1 the nearest water only, 2 from further away. Set by the graphics preset.
#include "Particles.inl"
struct FWeather;
struct FAtmosphere {
 FAirborne Airborne;
 TSharedPtr<FWeather> Weather; // Air.inl
 struct FFlicker {TWeakObjectPtr<UPointLightComponent> L;float Power,Seed;uint8 Mode;bool Open=true;float Clear=1;};int32 Looked=0; // Clear: how much of the flicker shows
 struct FSwing {TWeakObjectPtr<USceneComponent> C;FRotator Base;float Amp,Rate,Seed;uint8 Mode;};
 struct FSource {FVector P;uint8 Kind;float Next;};
 enum ESource:uint8 {Drip,Creak,Timber,Buzz,Flies,Radio,Bell,Ping,Fire};
 TArray<FFlicker> Flickers;TArray<FSwing> Swings;TArray<FSource> Sources;
 TWeakObjectPtr<USceneComponent> Falling;
 TWeakObjectPtr<USkyLightComponent> Fill;TWeakObjectPtr<UDirectionalLightComponent> Scatter,Moon;TWeakObjectPtr<UExponentialHeightFogComponent> Fog;
 TWeakObjectPtr<UAudioComponent> Outside,Under;
 struct FBed {TWeakObjectPtr<UAudioComponent> C;float Muffle=20000;};
 TMap<FName,FBed> Beds; // recorded weather, layered
 void Hush();
 // Moving parts of a set piece, run every frame on machines that draw.
 TArray<TUniqueFunction<void(AField*,const FVector&,float)>> Live;
 TWeakObjectPtr<UMaterialInstanceDynamic> Dome;TWeakObjectPtr<USceneComponent> Squall;
 // The storm over Rockledge: strokes of the strike in progress (when, how bright), the channel it left, and what the sky goes back to.
 TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Falls;TArray<FVector2f> Strokes;TWeakObjectPtr<UProceduralMeshComponent> Trace;TWeakObjectPtr<UMaterialInstanceDynamic> TraceLook;
 float StrokeClock=0,LitWas=0,SkyPower=.3f;FLinearColor FogTint=FLinearColor::White;
 void Strike(AField* Field,const FVector& Eye,bool Near,float Loud);void Thunderstorm(AField* Field,const FVector& Eye,float D,float Loud);
 float Whiteout=0,Warned=0,FogSeen=-1; // 0 calm, 1 the thick of a blizzard
 struct FLamp {TWeakObjectPtr<UPointLightComponent> C;float Full,Last;};TArray<FLamp> Lamps;float Dip=0,Shed=0,Dark=0,Quieter=1,Gone=1; // seconds left of a failing supply, and the lamps it takes down
 float FillPower=1,ScatterPower=0,MoonPower=1,FogPower=.04f,Poll=0,Cover=0,CoverGoal=0,Storm=14,Flash=0,Event=9,Clock=0;bool Below=false;
 TSet<FIntPoint> Shelter; // half-metre squares under the roofs of the old town houses, which are drawn but not solid
 static FIntPoint Square(double X,double Y){return FIntPoint(FMath::FloorToInt32(X/50),FMath::FloorToInt32(Y/50));}
 TOptional<FVector> Watch; // a fixed place to look from, instead of the viewer
 void Tick(AField* Field,APawn* Viewer,float D);
 static USoundAttenuation* Spatial(UObject* Owner,float Range);
};
// Music and beds have their own volume, so they stay out of the effects volume.
static UAudioComponent* Score(UObject* Owner,USoundBase* Wave,float Volume,float From=0){
 auto C=Wave?UGameplayStatics::CreateSound2D(Owner,Wave,Volume):nullptr;if(C){C->SoundClassOverride=Lit::ScoreClass();C->bAutoDestroy=true;C->Play(From);}return C;
}
static void Sky(USceneComponent* Parent,int Map,FAtmosphere* Mood){
 FBatch B;
 for(int y=0;y<=32;y++)for(int x=0;x<=64;x++){
  float u=x/64.f,v=y/32.f,a=u*2*PI,h=(.5f-v)*PI;
  FVector n(FMath::Cos(a)*FMath::Cos(h),FMath::Sin(a)*FMath::Cos(h),FMath::Sin(h));
  B.P.Add(n*90000);B.N.Add(-n);B.C.Add(FColor::White);B.UV.Add(FVector2D(u,v));
  if(x&&y){int j=y*65+x;B.I.Append({j-66,j-65,j,j-66,j,j-1});}
 }
 const bool Blackwood=Rainy(Map),Burnt=Map==5,White=Map==3,Buried=Map==4;
 // One night HDRI drives everything: the visible sky, image-based light, reflections and
 // the colour of the distance. The angle puts its moon where the moonlight comes from.
 // The plateau has a sky of its own: a low arctic moon, racing cloud and an aurora in the gaps.
 auto Arctic=White?LoadObject<UTextureCube>(nullptr,TEXT("/Game/Night/Props/T_arctic.T_arctic"),nullptr,LOAD_NoWarn):nullptr;
 auto Cold=Arctic?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Props/M_ArcticSky.M_ArcticSky"),nullptr,LOAD_NoWarn):nullptr;
 const float SkyAngle=Arctic?-16.f:209.2f;
 // Each district has its own: rain cloud, smoke lit by the fire line, or a clear polar night.
 const FString Hour=Burnt?TEXT("T_sky_smoke"):White?TEXT("T_sky_polar"):Blackwood?TEXT("T_sky_storm"):TEXT("T_sky_night"); // the storm has closed over the moon
 auto Night=Arctic?Arctic:LoadObject<UTextureCube>(nullptr,*FString::Printf(TEXT("/Game/Night/Surface/%s.%s"),*Hour,*Hour),nullptr,LOAD_NoWarn);
 if(!Night)Night=LoadObject<UTextureCube>(nullptr,TEXT("/Game/Night/Render/T_night.T_night"));
 if(auto Weather=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Night/Surface/Weather.Weather"),nullptr,LOAD_NoWarn))if(auto Now=Parent->GetWorld()->GetParameterCollectionInstance(Weather))Now->SetScalarParameterValue(TEXT("Rain"),Blackwood?1:0);
 if(Mood)Mood->Airborne.Make(Parent,Map);
 auto Dome=UMaterialInstanceDynamic::Create(Cold?Cold:static_cast<UMaterialInterface*>(Finish(5)),Parent);if(Mood)Mood->Dome=Dome;
 Dome->SetScalarParameterValue(TEXT("Angle"),SkyAngle);if(!Cold)Dome->SetTextureParameterValue(TEXT("Picture"),Night);
 {const float Level=Tune(TEXT("SkyLevel="),Blackwood?.013f:Burnt?.30f:.34f);Dome->SetScalarParameterValue(TEXT("Level"),Level);if(Mood)Mood->SkyPower=Level;}
 // Harrow Street is all under the ground: no sky, no moon, nothing from outside. What the lamps miss is black.
 if(!Buried){
 B.Draw(Parent,5,FVector::ZeroVector,0,false,Dome);
 auto Moon=Part<UDirectionalLightComponent>(Parent);
 Moon->SetRelativeRotation(FRotator(White?-24:-31,142,0));const float Shine=Blackwood?Tune(TEXT("MoonLevel="),.17f):Burnt?1.25f:1.5f;Moon->SetIntensity(Shine);if(Mood)Mood->MoonPower=Shine;Moon->SetLightColor(Blackwood?FLinearColor(.47,.62,1):Burnt?FLinearColor(1,.58,.34):FLinearColor(.60,.82,1));Moon->SetLightSourceAngle(Blackwood?2.2f:3.4f);if(Blackwood)Moon->SetVolumetricScatteringIntensity(Tune(TEXT("MoonHaze="),.22f)); // the haze must not give away where it stands
 ContactShadow(Moon,28);
 if(Mood)Mood->Moon=Moon;
 {
  // Moonlight scattered by low cloud keeps the shaded side of every street readable.
  // Over Pinewood it is the glow of the fire line; on the plateau, light off the snow.
  auto Scatter=Part<UDirectionalLightComponent>(Parent);const float Soft=Blackwood?Tune(TEXT("SoftLevel="),.12f):Burnt?.34f:.42f;
  Scatter->SetRelativeRotation(FRotator(-48,-52,0));Scatter->SetIntensity(Soft);Scatter->SetLightColor(Blackwood?FLinearColor(.40,.55,1):Burnt?FLinearColor(1,.44,.20):FLinearColor(.62,.84,1));
  if(Mood){Mood->Scatter=Scatter;Mood->ScatterPower=Soft;}
  Scatter->SetCastShadows(false);Scatter->SetSpecularScale(.15f);Scatter->SetVolumetricScatteringIntensity(0);Scatter->SetForwardShadingPriority(-1);
 }
 }
 auto Fog=Part<UExponentialHeightFogComponent>(Parent);
 Fog->SetFogDensity(.041f);Fog->SetFogHeightFalloff(.36f);Fog->SetVolumetricFog(true);Fog->SetVolumetricFogDistance(8200);Fog->SetVolumetricFogScatteringDistribution(.48f);Fog->SetStartDistance(440);Fog->SetFogInscatteringColor(FLinearColor(.075,.122,.215));
 if(Blackwood){
  Fog->SetFogDensity(Tune(TEXT("FogThick="),.38f)); // a street's length and no more: past that it is lamps in the rain
  Fog->SetFogHeightFalloff(.10f);
  Fog->SetStartDistance(60);
  Fog->SetVolumetricFogDistance(6500);
  Fog->SetVolumetricFogScatteringDistribution(.63f);
  Fog->SetVolumetricFogAlbedo(FColor(185,203,221));
  Fog->SetVolumetricFogExtinctionScale(Tune(TEXT("FogSoak="),1.5f));
  Fog->SetFogInscatteringColor(FLinearColor(.012,.019,.030));
 }
 if(Burnt){ // smoke: thick, brown, lit from below by whatever is still burning
  Fog->SetFogDensity(.075f);Fog->SetFogHeightFalloff(.12f);Fog->SetStartDistance(160);Fog->SetVolumetricFogDistance(9000);Fog->SetVolumetricFogScatteringDistribution(.55f);Fog->SetVolumetricFogAlbedo(FColor(222,186,152));Fog->SetVolumetricFogExtinctionScale(1.1f);Fog->SetFogInscatteringColor(FLinearColor(.085,.040,.019));
 }
 if(White){ // blowing snow: the far side of the station comes and goes
  Fog->SetFogDensity(.13f);Fog->SetFogHeightFalloff(.07f);Fog->SetStartDistance(240);Fog->SetVolumetricFogDistance(9000);Fog->SetVolumetricFogScatteringDistribution(.35f);Fog->SetVolumetricFogAlbedo(FColor(214,230,242));Fog->SetVolumetricFogExtinctionScale(.9f);Fog->SetFogInscatteringColor(FLinearColor(.062,.092,.118));
 }
 if(Buried){ // years of dust that never settled, the same on every level, with a little more lying in the track beds
  Fog->SetFogDensity(.05f);Fog->SetFogHeightFalloff(.02f);Fog->SetStartDistance(180);Fog->SetVolumetricFogDistance(8000);Fog->SetVolumetricFogScatteringDistribution(.42f);Fog->SetVolumetricFogAlbedo(FColor(208,206,190));Fog->SetVolumetricFogExtinctionScale(.9f);Fog->SetFogInscatteringColor(FLinearColor(.012f,.015f,.013f));
 }
 // Distance takes its colour from the HDRI, so far streets sink into the sky behind them.
 // A second, low layer lies as mist along the ground.
 if(!Buried)Fog->SetInscatteringColorCubemap(Night);Fog->SetInscatteringColorCubemapAngle(SkyAngle);
 const FLinearColor Tint=(Burnt?FLinearColor(1,.50,.24):White?FLinearColor(.86,1,1.08):Buried?FLinearColor(1,1,.86f):FLinearColor(.80,.92,1))*Tune(TEXT("FogLevel="),Blackwood?.10f:Burnt?.42f:Buried?.05f:.60f);Fog->SetInscatteringTextureTint(Tint);if(Mood)Mood->FogTint=Tint;
 Fog->SetFullyDirectionalInscatteringColorDistance(24000);Fog->SetNonDirectionalInscatteringColorDistance(1500);
 Fog->SetSecondFogHeightFalloff(2);Fog->SetSecondFogDensity(Tune(TEXT("MistLevel="),.02f));
 if(Mood){Mood->Fog=Fog;Mood->FogPower=Fog->FogDensity;}
 if(Blackwood)for(int side:{-1,1})for(int j=0;j<3;j++){
  auto L=Part<USpotLightComponent>(Parent,FVector(-900+900*j,side*1280,724));
  L->SetRelativeRotation(FRotator(-53,-90*side,0));
  L->SetLightColor((j+side)%2?FLinearColor(1,.47,.19):FLinearColor(.53,.8,1));
  L->SetAttenuationRadius(1620);L->SetInnerConeAngle(18);L->SetOuterConeAngle(41);
  L->SetIntensity(Blackwood?8200:12800);L->SetVolumetricScatteringIntensity(Blackwood?3.2:2.6);L->SetSourceRadius(Blackwood?24:16);L->SetCastShadows(j==1);if(j==1)ContactShadow(L,20);
 }
 auto Fill=Part<USkyLightComponent>(Parent);
 Fill->SourceType=SLS_SpecifiedCubemap;Fill->CubemapResolution=256;Fill->SourceCubemapAngle=SkyAngle;
 const float FillLevel=Tune(TEXT("SkyFill="),Blackwood?.24f:Burnt?.50f:Buried?.9f:.58f);if(Mood){Mood->Fill=Fill;Mood->FillPower=FillLevel;}
 if(Buried)Fill->SetLightColor(FLinearColor(1,.74f,.42f)); // takes the night blue out of it: old lamplight, bounced too often
 Fill->SetIntensity(FillLevel);Fill->SetCubemap(Night);Fill->RecaptureSky();
}
static void Read(const FString& Name,USceneComponent* Root,TArray<TObjectPtr<USceneComponent>>* Joints=nullptr){
 // Guns in other people's hands and on the bench are the same models as your own. They come first: the starting pistols have no .bin at all.
 if(Name.StartsWith(TEXT("Carry"))&&Name!=TEXT("Carry0"))if(auto Whole=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Night/Guns/View/SM_%s.SM_%s"),*Name,*Name),nullptr,LOAD_NoWarn)){
  auto C=Part<UStaticMeshComponent>(Root);C->SetStaticMesh(Whole);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);return;
 }
 TArray<uint8> Bytes;
 if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Ward")/(Name+TEXT(".bin"))))){UE_LOG(LogTemp,Error,TEXT("Missing district geometry %s"),*Name);return;}
 FMemoryReader R(Bytes);
 auto Num=[&](){int32 i;R<<i;return i;};
 auto Real=[&](){float f;R<<f;return f;};
 auto Vec=[&](){float x=Real(),y=Real(),z=Real();return FVector(x,y,z);};
 auto Color=[&](){uint8 c[4];R.Serialize(c,4);return FColor(c[0],c[1],c[2],255);};
 const auto Field=Root->GetWorld()->GetGameState<AField>();
 // The pickaxe is held point first, ready to swing. Your own leans into it and is smaller so it does not fill the view.
 if(Field&&(Name==TEXT("Hand0")||Name==TEXT("Carry0"))){
  const bool Own=Name==TEXT("Hand0");const float Size=Own?Tune(TEXT("PickSize="),.68f):.87f;
  const FQuat Turn=FQuat(FRotator(Own?-Tune(TEXT("PickLean="),22):0,0,0))*FQuat(FRotator(0,Own?Tune(TEXT("PickYaw="),163):180,0));
  ::Pickaxe(Field,Root,FTransform(Turn,FVector(0,0,9),FVector(Size)));return;
 }
 const bool Blackwood=Name==TEXT("Map6")||(Name.StartsWith(TEXT("Dead"))&&Field&&Field->District==6);
 // The outlying districts are built from the kit; only the supply crate is read.
 const bool Machines=Name.StartsWith(TEXT("Map"))&&Name!=TEXT("Map6");
 const auto Beside=[](const FVector& P,double R){return FVector2D::Distance(FVector2D(P),FVector2D(-200,400))<R;};
 // The map files still hold the old generator and its receiver, which the game no longer uses.
 const bool Place=Name.StartsWith(TEXT("Map"));
 const auto Retired=[Place](const FVector& P){return Place&&(P.Size2D()<230||FVector2D::Distance(FVector2D(P),FVector2D(1100,0))<230);};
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
   bool Keep=true;if(Machines&&(L==9||L==20))Keep=false;else if(Machines){FBox Bound(ForceInit);for(int j=Start;j<B.P.Num();j++)Bound+=B.P[j];Keep=Bound.Min.Z>-30&&Bound.GetSize().GetMax()<560&&Beside(Bound.GetCenter(),265);}
   // A row of cut-out house fronts used to close the east end of town; it would now stand in the middle of it.
   if(Name==TEXT("Map6")&&(L==2||L==8||L==11)){FBox Bound(ForceInit);for(int j=Start;j<B.P.Num();j++)Bound+=B.P[j];Keep=!(Bound.Min.X>3640&&Bound.Max.X<3710&&Bound.Max.Z<620);}
   int IndexCount=Num();for(int j=0;j<IndexCount;j+=3){
    int A=Num(),D=Num(),E=Num();
    if(!Keep)continue;
    if(Place){const FVector &X=B.P[Start+A],&Y=B.P[Start+D],&Z=B.P[Start+E];if(X.Z+Y.Z+Z.Z>36&&FMath::Min3(X.Z,Y.Z,Z.Z)>-30&&FMath::Max3(X.Z,Y.Z,Z.Z)<420&&Retired(X)&&Retired(Y)&&Retired(Z))continue;}
    if(A==D||D==E||A==E)continue;
    if(FVector::DotProduct(FVector::CrossProduct(B.P[Start+D]-B.P[Start+A],B.P[Start+E]-B.P[Start+A]),B.N[Start+A])>0)Swap(D,E);
    B.I.Append({Start+A,Start+D,Start+E});
    if(Name==TEXT("Map6")&&L!=9&&Field&&Field->Air){ // what keeps the rain off
     const FVector X=B.P[Start+A],U=B.P[Start+D]-X,V=B.P[Start+E]-X,Up=FVector::CrossProduct(U,V);const double High=X.Z+(U.Z+V.Z)/3;
     if(High>230&&High<700&&FMath::Abs(Up.Z)>.5*Up.Size()&&FMath::Abs(Up.Z)>1200){const int N=FMath::Clamp(int(FMath::Max(U.Size2D(),V.Size2D())/40)+1,1,60);for(int a=0;a<=N;a++)for(int b=0;a+b<=N;b++){const FVector At=X+U*a/N+V*b/N;Field->Air->Shelter.Add(FAtmosphere::Square(At.X,At.Y));}}
    }
   }
   if(!Keep){B.P.SetNum(Start);B.N.SetNum(Start);B.UV.SetNum(Start);B.C.SetNum(Start);}
  }else if(Op==2){
   auto P=Vec(),Size=Vec().GetAbs();
   const float Rotation=Real();const int Role=Num();
   if(Name.StartsWith(TEXT("Map"))&&P.Z<-40&&Size.Z<110)continue;
   if(Machines&&(!Beside(P,300)||Size.GetMax()>560))continue;
   if(Retired(P)&&P.Z>0&&Size.GetMax()<560)continue;
   if(Name==TEXT("Map6")&&Role==0&&FMath::IsNearlyEqual(Size.Z,360.)&&Size.X<100&&Size.Y<100&&!TownPine(P))continue;
   auto Box=Part<UBoxComponent>(Root,P,FName(*FString::Printf(TEXT("Terrain_%d"),BoxId++)));Box->SetNetAddressable();Box->SetBoxExtent(Size*.5);Box->SetRelativeRotation(FRotator(0,Rotation,0));
   Box->SetCollisionProfileName(TEXT("BlockAll"));Box->SetGenerateOverlapEvents(false);
   if(Role)Box->ComponentTags.Add(FName(*FString::FromInt(Role)));
  }else if(Op==3){
   auto P=Vec();auto C=Color();float Rad=Real(),W=Real();
   if((!Machines||Beside(P,420))&&!Retired(P)&&NumLights++<48){
    auto Light=Bulb(Root,P,C,Rad,W*(Blackwood?350:510));
    if(Blackwood){
     Light->SetSourceRadius(18);
     Light->SetVolumetricScatteringIntensity(1.5f);
     Light->SetCastShadows(NumLights<=2);
    }
   }
  }else if(Op==4){
   auto P=Vec();auto C=Color();float Sz=Real();int Len=Num();TArray<char> Str;Str.SetNumZeroed(Len+1);R.Serialize(Str.GetData(),Len);
   if(Retired(P)||(Machines&&!Beside(P,300))||!FCStringAnsi::Strcmp(Str.GetData(),"EXIT"))continue; // nobody leaves by the old gate now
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
static USoundBase* MapSound(const FString& Name);
static const TCHAR* MapHas(const TCHAR* Name,const TCHAR* Else);
#include "Baked.inl"
#include "PropTable.inl"
#include "HotelTable.inl"
// Small things a shot can send flying: 0 metal, 2 soft or wooden, 3 an extinguisher. -1 stays where it is.
#ifdef BREAK_READY
static int32 BreakKind(const FString& Prop);
#else
static int32 BreakKind(const FString& Prop){return -1;}
#endif
static int32 LooseKind(const FString& Name){
 static const TMap<FString,int32> Kinds={{TEXT("medkit"),0},{TEXT("extinguisher"),3},{TEXT("toolbox"),0},{TEXT("jerrycan"),0},{TEXT("jerrycan_red"),0},{TEXT("gas_small"),0},{TEXT("boombox"),0},{TEXT("candlestick"),0},{TEXT("pot"),0},{TEXT("suitcase"),2},{TEXT("suitcase_b"),2},{TEXT("crate_milk"),2},{TEXT("stool"),2},{TEXT("wetfloor"),2},{TEXT("tyre"),2},{TEXT("ammo_tin"),0},{TEXT("carton"),2}};
 const auto K=Kinds.Find(Name);return K?*K:BreakKind(Name);
}
// One copy of a model that can move by itself, with the same paint and tint as the instanced ones.
static UInstancedStaticMeshComponent* SingleProp(AActor* Owner,UStaticMesh* Mesh,const FLinearColor& Tint,TFunctionRef<UMaterialInterface*(int32)> Paint){
 auto C=NewObject<UInstancedStaticMeshComponent>(Owner);C->SetupAttachment(Owner->GetRootComponent());C->SetUsingAbsoluteLocation(true);C->SetUsingAbsoluteRotation(true);C->SetUsingAbsoluteScale(true);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->NumCustomDataFloats=3;C->bAffectDistanceFieldLighting=false;
 for(int32 k=0;k<Mesh->GetStaticMaterials().Num();k++)if(auto M=Paint(k))C->SetMaterial(k,M);
 C->RegisterComponent();C->AddInstance(FTransform::Identity);const float Data[3]={Tint.R,Tint.G,Tint.B};C->SetCustomData(0,MakeArrayView(Data,3),true);return C;
}
#include "MapKit.inl"
#include "TransitStop.inl"
#include "Shops.inl"
#include "StorySets.inl"
#include "StopRockledge.inl"
#include "RockledgeTown.inl"
#include "StopPinewood.inl"
#include "PinewoodCamp.inl"
#include "StopSkybreak.inl"
#include "SkybreakStation.inl"
#include "MetroTerminal.inl"
#if __has_include("HotelTower.inl")
#include "HotelTower.inl"
#else
// A flat floor in the dark until the tower stands.
static void BuildHotel(AField* Field){
 FMapBuilder B;B.Field=Field;B.Root=Field->GetRootComponent();B.Air=Field->Air;B.Deck(FVector(0,0,-10),FVector(16000,20000,20));B.Box(TConcrete,FVector(0,0,-10),FVector(16000,20000,20),FColor(90,90,92),400);B.Finish();
 const TCHAR* const N[]={TEXT("station_arrive"),TEXT("street"),TEXT("lobby"),TEXT("room_1204"),TEXT("roof")};for(int32 i=0;i<5;i++)B.Mark(N[i],FVector(-800+i*700,0,0));for(int32 F=2;F<=14;F++)B.Mark(*FString::Printf(TEXT("floor_%d"),F),FVector(-1000+F*250,1500,0));
}
#endif
#include "DistrictDetail.inl"
#include "Storm.inl"
#include "Atmosphere.inl"
#include "Air.inl"
#include "Tension.inl"

static USoundBase* CombatRecording(const FString& Name){
 return LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/CombatAudio/%s.%s"),*Name,*Name),nullptr,LOAD_NoWarn);
}
// The samples of each kind are always the same (the dice start from a fixed number), so they are worked out once per process: 16 s of sound took 40 ms of the game's own time, every 15.5 s.
static const TArray<int16>& AtmosphereSamples(int Mode){
 static TMap<int,TArray<int16>> Kept;if(const auto Q=Kept.Find(Mode))return *Q;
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
 return Kept.Add(Mode,MoveTemp(PCM));
}
static USoundWaveProcedural* CreateAtmosphere(UObject* Owner,int Mode){
 const int Rate=22050;const auto& PCM=AtmosphereSamples(Mode);const float Duration=float(PCM.Num())/Rate;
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
 static const TCHAR* Kinds[]={TEXT("Wood"),TEXT("Metal"),TEXT("Dirt"),TEXT("Snow"),TEXT("Water"),TEXT("Stone"),TEXT("Ash")};
 if(C)for(auto K:Kinds)if(C->ComponentHasTag(K))return K;return TEXT("");
}
static const TCHAR* Underfoot(const AActor* Walker){
 FHitResult H;const FVector P=Walker->GetActorLocation();
 return Walker->GetWorld()->LineTraceSingleByObjectType(H,P,P-FVector(0,0,190),FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false,Walker))?SurfaceTag(H.GetComponent()):TEXT("");
}
static USoundBase* GroundStep(const AActor* Walker,int Variant){
 // Recorded for the districts where there is a set; anything missing falls back to the older steps.
 const auto Step=[Variant](const TCHAR* Name){const int V=Variant%4;return LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/Maps/Audio/Step%s%d.Step%s%d"),Name,V,Name,V),nullptr,LOAD_NoWarn);};
 const FString Kind=Underfoot(Walker);const auto P=Walker->GetActorLocation();const int V=Variant%2;
 for(const TCHAR* K:{TEXT("Ash"),TEXT("Metal"),TEXT("Water")})if(Kind==K)if(auto S=Step(K))return S;
 if(Kind==TEXT("Snow"))return LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/Maps/Audio/StepSnow%d.StepSnow%d"),V,V),nullptr,LOAD_NoWarn);
 const bool Wet=Kind==TEXT("Water")||(Kind==TEXT("Stone")&&P.Z<130&&FMath::PerlinNoise2D(FVector2D(P)/170)>.34f);
 return BlackwoodSound(Wet?FString(TEXT("StepWater")):FString::Printf(TEXT("Step%s%d"),Kind==TEXT("Dirt")||Kind==TEXT("Ash")?TEXT("Ground"):Kind==TEXT("Wood")?TEXT("Wood"):Kind==TEXT("Metal")?TEXT("Metal"):TEXT("Concrete"),V));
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
  if(auto R=Cast<ARunner>(Player->GetPawn())){R->DisplayName=Player->PlayerState?Player->PlayerState->GetPlayerName():TEXT("Survivor");R->Immunity=4;if(auto S=GetWorld()->GetGameState<AField>())R->Cash=600*FMath::Max(0,S->Wave-1);}
  return;
 }
 RestartPlayerAtTransform(Player,FTransform(FRotator::ZeroRotator,FVector(-800,GetNumPlayers()>1?162:0,99)));if(auto S=GetWorld()->GetGameState<AField>())if(S->District<0)if(auto R=Cast<ARunner>(Player->GetPawn()))R->GetCharacterMovement()->DisableMovement();
}
AField::AField(){
 PrimaryActorTick.bCanEverTick=true;
 SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Scene")));
}
void AField::PostInitializeComponents(){if(Stage)AInfo::PostInitializeComponents();else Super::PostInitializeComponents();} // a stage must not take over as the game state
void AField::BeginPlay(){
 Super::BeginPlay();if(Stage)return;
 if(HasAuthority()){
  if(Hosting())OpenRoom();
  int Which=-1;
  if(GetWorld()->URL.HasOption(TEXT("arena")))Which=FCString::Atoi(GetWorld()->URL.GetOption(TEXT("arena="),TEXT("0")));
  FParse::Value(FCommandLine::Get(),TEXT("Arena="),Which);
  static bool Line=FParse::Param(FCommandLine::Get(),TEXT("Campaign"));const bool Asked=Line;Line&=!FParse::Param(FCommandLine::Get(),TEXT("SoakTale")); // the test that goes through the menu takes the command line once
  if(GetWorld()->URL.HasOption(TEXT("campaign"))||Asked){
   auto& Go=Story::Start();const auto Told=[&](const TCHAR* Name,int32 Else){int32 N=Else;if(GetWorld()->URL.HasOption(Name))N=FCString::Atoi(GetWorld()->URL.GetOption(*(FString(Name)+TEXT("=")),TEXT("0")));FParse::Value(FCommandLine::Get(),*(FString(Name)+TEXT("=")),N);return N;};
   Go=Story::FStart();Go.On=true;Go.Chapter=FMath::Clamp(Told(TEXT("chapter"),1)-1,0,Story::Chapters-1);Go.Beat=Told(TEXT("beat"),0);Go.Continue=Told(TEXT("continue"),0)!=0;
   FString Name;if(GetWorld()->URL.HasOption(TEXT("who")))Name=GetWorld()->URL.GetOption(TEXT("who="),TEXT(""));FParse::Value(FCommandLine::Get(),TEXT("Who="),Name);Go.Who=Name==TEXT("2")||Name==TEXT("tompkins")?Story::Tompkins:Story::Fields;Which=Story::MapOf(Go.Chapter);
  }
  if(GetWorld()->URL.HasOption(TEXT("transit"))||FParse::Param(FCommandLine::Get(),TEXT("Transit"))){Transit=true;if(Which<0)Which=LineOrder[0];}
  if(Which>=0){Marathon=GetWorld()->URL.HasOption(TEXT("endless"))||FParse::Param(FCommandLine::Get(),TEXT("TestEndless"));
   // For the test player: -Hard=0 to 3 is the difficulty, -Seed=N the same dice again.
   if(FParse::Param(FCommandLine::Get(),TEXT("LitSoak"))){int32 N=0;if(FParse::Value(FCommandLine::Get(),TEXT("-Hard="),N))Difficulty=FMath::Clamp(N,0,3);N=0;if(FParse::Value(FCommandLine::Get(),TEXT("-Seed="),N)){FMath::RandInit(N);FMath::SRandInit(N);}UE_LOG(LogTemp,Display,TEXT("SOAK difficulty %d, seed %d"),int32(Difficulty),N);}
   BeginNight(Which);}
 }
}
static bool StoryCue(ARunner* P,AField* S,const FString& Verb,const FString& Value);static int32 StoryBegin(AField* S,int32 Which);static void StoryBegun(AField* S);static void StoryPlaces(AField* S); // Campaign.inl
// Everything that is only for looking at and listening to.
static void Overcast(AField* S){const auto Root=S->GetRootComponent();const int D=S->District;Sky(Root,D,S->Air.Get());if(D==4)return;S->Air->Falling=Rainy(D)?Downpour(Root,S->Air.Get()):D==5?Flurry(Root,TEXT("AshFall"),2600,2.1f):Flurry(Root,TEXT("SnowFall"),11000,2.5f);if(D==3){S->Air->Squall=Flurry(Root,TEXT("SnowFall"),16000,3.6f);if(S->Air->Squall.IsValid())S->Air->Squall->SetVisibility(false);}}
void AField::Scenery(){
 Constructed=District;SetActorHiddenInGame(false);Air=MakeShared<FAtmosphere>();if(District==6)BlackwoodPines(RootComponent,BlackwoodPineMeshes());DressDistrict(this);Overcast(this);AirMake(this);
}
void AField::BeginNight(int Which){Which=StoryBegin(this,Which);if(Which==TransitMap){Transit=true;Which=LineOrder[0];}District=IsPlayableDistrict(Which)?Which:6;Marathon=Marathon||District==6||Transit||InStory();OnDistrict();if(HasAuthority())Fresh();StepLine(0);StoryBegun(this);ForceNetUpdate();}
#include "Echoes.inl"
// The one far shop of a smaller map: guns tonight, or perks. Same walls and collision either way, so nothing else has to change.
void AField::RollShop(){int32 Told=0;FParse::Value(FCommandLine::Get(),TEXT("Shop="),Told);ShopRoll=uint8(Told==1||Told==2?Told:FMath::RandRange(1,2));ShowShop();ForceNetUpdate();}
void AField::ShowShop(){
 if(ShopSpot.IsZero()||!ShopRoll)return;const bool Guns=ShopRoll==1;
 Armory=Guns?ShopSpot:FVector::ZeroVector;Clinic=Guns?FVector::ZeroVector:ShopSpot;ArmoryYaw=ClinicYaw=SpotYaw;
 TInlineComponentArray<USceneComponent*> All(this);for(auto C:All)if(C->ComponentHasTag(TEXT("ShopArmory")))C->SetVisibility(Guns,true);else if(C->ComponentHasTag(TEXT("ShopClinic")))C->SetVisibility(!Guns,true);
 UE_LOG(LogTemp,Display,TEXT("SHOP %s on map %d"),Guns?TEXT("armory"):TEXT("clinic"),District);
}
void AField::OnDistrict(){
 if(Stage||District<0||Constructed==District)return;if(Constructed>=0&&!Demolish())return; // the next stop on the night line
 Constructed=District;SetActorHiddenInGame(false);
 Air=MakeShared<FAtmosphere>();Hops.Reset();Ladders.Reset();Ducks.Reset();Lows.Reset();Caches.Reset();Entries.Reset();Checks.Reset();Marks.Reset();Gates.Reset();Opened.Reset();Stashes.Reset();Depot=Lever=Armory=Clinic=FVector::ZeroVector;ArmoryYaw=ClinicYaw=SpotYaw=0;ShopSpot=FVector::ZeroVector;if(HasAuthority())RollShop();
#if WITH_EDITOR
 if(FParse::Param(FCommandLine::Get(),TEXT("TrimMachines"))){TrimMachines();return;}
#endif
 ULitUI::Step(this,.04f,TEXT("Opening the district"));
 if(District!=Story::HotelMap)Read(District==6?TEXT("Map6"):TEXT("Map5"),RootComponent);ULitUI::Step(this,.14f,TEXT("Waking the infected"));
 AHollow::Preload(this,Loaded);if(auto F=AGunFX::Get(this)){F->Warm();F->Wet=Rainy(District);}ULitUI::Step(this,.24f,TEXT("Raising the buildings"));
 if(!Hosting()&&!InStory()&&GEngine->UseSound())for(const int M:{0,1})AtmosphereSamples(M); // while the loading screen stands
 DressDistrict(this);StoryPlaces(this);ShowShop();EchoTown(this);ULitUI::Step(this,.84f,TEXT("Bringing in the weather"));
 if(GetNetMode()!=NM_DedicatedServer&&!Hosting()){Overcast(this);AirMake(this);}ULitUI::Step(this,.90f,TEXT("Finding the ways in"));
 if(HasAuthority()){const double Start=FPlatformTime::Seconds();TownNav=MakeShared<FTownNav>();TownNav->Build(this,Hops);UE_LOG(LogTemp,Display,TEXT("NAV %d nodes, %d links in %.2fs"),TownNav->Nodes.Num(),TownNav->Links.Num(),FPlatformTime::Seconds()-Start);if(FParse::Param(FCommandLine::Get(),TEXT("LitTest"))||FParse::Param(FCommandLine::Get(),TEXT("LitSoak")))CheckRoutes();}
 ULitUI::Step(this,1,TEXT("Ready"));if(!Swapping||(Tale&&Tale->Veil==2))ULitUI::Done();if(!Swapping);else if(!Hosting())if(auto PC=GetWorld()->GetFirstPlayerController())if(auto P=Cast<ARunner>(PC->GetPawn())){P->ApplyPresentation();P->LightPoll=0;}
 Swapping=false;
 UE_LOG(LogTemp,Display,TEXT("STAY LIT arena %d loaded"),District);
}
void AField::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps)const{
 Super::GetLifetimeReplicatedProps(OutLifetimeProps);
 DOREPLIFETIME(AField,Chapter);DOREPLIFETIME(AField,Tale);DOREPLIFETIME(AField,BossRound);DOREPLIFETIME(AField,StoryRoom);DOREPLIFETIME(AField,HostWho);
 DOREPLIFETIME(AField,ShopRoll);DOREPLIFETIME(AField,Twist);DOREPLIFETIME(AField,Job);DOREPLIFETIME(AField,JobDone);DOREPLIFETIME(AField,JobNeed);DOREPLIFETIME(AField,JobLeft);DOREPLIFETIME(AField,Finale);DOREPLIFETIME(AField,Vote);
 DOREPLIFETIME(AField,District);DOREPLIFETIME(AField,HordeRemaining);DOREPLIFETIME(AField,Marathon);DOREPLIFETIME(AField,FriendlyFire);DOREPLIFETIME(AField,Difficulty);DOREPLIFETIME(AField,Points);DOREPLIFETIME(AField,Combo);DOREPLIFETIME(AField,Bonus);DOREPLIFETIME(AField,Wave);DOREPLIFETIME(AField,Clock);
 DOREPLIFETIME(AField,Phase);DOREPLIFETIME(AField,HP);
 DOREPLIFETIME(AField,Kills);DOREPLIFETIME(AField,Public);DOREPLIFETIME(AField,Calls);DOREPLIFETIME(AField,Looted);DOREPLIFETIME(AField,Fury);DOREPLIFETIME(AField,Chief);DOREPLIFETIME(AField,Primed);DOREPLIFETIME(AField,Transit);DOREPLIFETIME(AField,Towns);DOREPLIFETIME(AField,Train);
}
// Every marked place must be reachable from the generator, and lead back to it.
void AField::CheckRoutes(){
 const auto Home=TownNav->Find(Gen+FVector(-260,160,-100),4);TArray<uint16> Cost;TownNav->Search(Home,Cost);int32 Bad=0,Seen=0,Lost=0;
 const auto Test=[&](const TArray<FVector>& Points,const TCHAR* Kind){for(const auto& P:Points){Seen++;const int32 C=TownNav->Find(P,3,90);if(C<0||Cost[C]==FTownNav::Far){Bad++;UE_LOG(LogTemp,Warning,TEXT("ROUTE %s cut off at %s (node %d)"),Kind,*P.ToCompactString(),C);}}};
 Test(Checks,TEXT("place"));Test(Caches,TEXT("cache"));Test(Entries,TEXT("entry"));
 {TArray<FVector> Goals;if(!Depot.IsZero())Goals.Add(Depot);if(!Armory.IsZero())Goals.Add(Armory);if(!Clinic.IsZero())Goals.Add(Clinic);if(!Lever.IsZero())Goals.Add(Lever);if(!Marathon)Goals.Add(Exit);for(auto& G:Goals)G.Z=FMath::Max(G.Z-90,0.);
  for(const auto& G:Goals){int32 C=-1;double Best=420;for(int32 I=0;I<TownNav->Nodes.Num();I++){const double D=FVector::Dist(TownNav->Point(I),G);if(D<Best&&Cost[I]!=FTownNav::Far){Best=D;C=I;}}Seen++;if(C<0){Bad++;UE_LOG(LogTemp,Warning,TEXT("ROUTE goal cut off at %s"),*G.ToCompactString());}else UE_LOG(LogTemp,Display,TEXT("ROUTE goal %s is %.0f m on foot"),*G.ToCompactString(),Cost[C]*FTownNav::Unit*.01);}}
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
static void StorySoak(ARunner* P,AField* S,FVector& Want);static void SoakFoe(ARunner* P,AField* S,AHollow*& Foe);static FString SoakKeys(ARunner* P,AField* S,const FString& Given);static void SoakAim(ARunner* P,AField* S,AHollow* Foe,FVector& Facing,float& Quick);static FTownNav* SoakNav(AField* S);static bool SoakClimb(ARunner* P,const FVector& To,bool Climb);static bool StoryHolds(const AField* S);static bool StoryShown(const AField* S);static int32 StoryWave(const AField* S);static void StoryFell(AField* S,const TCHAR* Why);static bool StoryPays(const AField* S);static bool StoryUse(ARunner* P,AField* S,int32 Act);static bool StoryStock(const ARunner* P,int32 Which);static bool StoryTick(ARunner* P,AField* S,float D);static bool StoryKey(ARunner* P,AField* S); // Campaign.inl
static void ClearDrops(AField* S);static void UpgradeLook(AGunFX* F,const FVector& Origin,uint8 Weapon,const TArray<FShotMark>& Marks); // Upgrades.inl
#ifdef BREAK_READY
static void BreakShots(AField* S,ARunner* Who,uint8 Weapon,const FVector& From,const TArray<FShotMark>& Marks);static void BreakBlast(AField* S,const FVector& At,float Radius,ARunner* Who);
#endif
#include "Hazards.inl"
#include "Director.inl"
#include "Knock.inl"
#include "MiniMap.inl"
#include "Feats.inl"
#include "Rewards.inl"
#include "BossWave.inl"
#include "Upgrades.inl"
#ifdef BREAK_READY
#include "Breakage.inl"
#endif
#include "Career.inl"
#include "Stats.inl"
#include "AccountBooks.inl"
#include "Train.inl"
#include "PutBack.inl"
void AField::Next(){
 if(!HasAuthority()||InStory()||Phase!=0||(!Marathon&&Wave>=5)||LineBusy())return; // the campaign starts its waves itself
 Wave++;Clock=1;Phase=1;Reinforce=.4f;Seed=0;PulseLeft=0;Relax=0;
 Extra=0;DropsLeft=FMath::RandRange(3,4);BossDue=BossWave(Wave);BossIn=5;BossTries=ChiefHealth=0;HordeRemaining=HordeTarget();FeatWave(this,true);
}
void AField::Tick(float D){
 Super::Tick(D);if(!Hosting())StepLoose(D);if(Constructed>=0&&Constructed!=District)OnDistrict(); // still taking the last town down
 if(Hosting()){
  Report(D);
  if(!Joined){for(TActorIterator<ARunner> R(GetWorld());R;++R)Joined=true;if(!Joined)return;} // the night waits for its first survivor
 }
 if(District<0||Phase>=3){
  ScorePhase=-1;if(HasAuthority()&&Phase>=3)ClearDrops(this);
  if(IsValid(ScoreMusic))ScoreMusic->Stop();
  if(Air.IsValid())Air->Hush();if(!Hosting())Dread().Hush();if(Phase>=3)if(auto F=AGunFX::Get(this))F->Hush();
  if(IsValid(BackgroundAmbience))BackgroundAmbience->Stop();
  if(!Hosting()&&District<0){
   if(!IsValid(MenuMusic)||!MenuMusic->IsPlaying()){
    if(auto Theme=CombatRecording(TEXT("MenuTheme")))MenuMusic=Score(this,Theme,.6f);
   }
   if(auto PC=GetWorld()->GetFirstPlayerController())if(auto P=Cast<ARunner>(PC->GetPawn()))
    if(IsValid(MenuMusic))MenuMusic->SetVolumeMultiplier(P->MusicLevel*.011f);
  }
  return;
 }
 if(IsValid(MenuMusic)){MenuMusic->Stop();MenuMusic=nullptr;}
 if(!Hosting()){
  if(Rainy(District)&&(!IsValid(BackgroundAmbience)||!BackgroundAmbience->IsPlaying())){
   if(auto Bed=BlackwoodSound(TEXT("Ambience")))BackgroundAmbience=Score(this,Bed,.18f);
  }
  if(Rainy(District)&&IsValid(BackgroundAmbience))if(auto PC=GetWorld()->GetFirstPlayerController())if(auto P=Cast<ARunner>(PC->GetPawn()))BackgroundAmbience->SetVolumeMultiplier(P->MusicLevel*.003f*Dread().Room());
  int Mode=Phase==1?1:0;
  if(InStory()){if(IsValid(ScoreMusic)){ScoreMusic->FadeOut(.5f,0);ScoreMusic=nullptr;}ScorePhase=-1;} // recorded music instead: Score.cpp
  else if((ScoreTimer-=D)<=0||ScorePhase!=Mode){
   if(IsValid(ScoreMusic))ScoreMusic->FadeOut(.5f,0);
   ScorePhase=Mode;ScoreTimer=15.5f;
   ScoreMusic=Score(this,CreateAtmosphere(this,Mode),.25f);
  }
  if(auto PC=GetWorld()->GetFirstPlayerController())if(auto P=Cast<ARunner>(PC->GetPawn()))if(IsValid(ScoreMusic))ScoreMusic->SetVolumeMultiplier(P->MusicLevel*.006f*Dread().Room());
 }
 if(!Hosting()&&Air.IsValid())if(auto PC=GetWorld()->GetFirstPlayerController())if(auto Pawn=PC->GetPawn();!Pawn)Dread().Hush();else{if(auto Me=Cast<ARunner>(Pawn))Dread().Tick(this,Me,D);else Dread().Hush();Air->Quieter=Dread().Room();
#ifdef CINEMA_READY
 Air->Watch=ACinema::Sheet(this)&&PC->PlayerCameraManager?TOptional<FVector>(PC->PlayerCameraManager->GetCameraLocation()):TOptional<FVector>(); // in a scene the weather asks about the roof over the camera, not over the player
#endif
 Air->Tick(this,Pawn,D);AirStep(this,Pawn,D);}
 // Thunder announces every wave, on each player's own machine: a close crack over a long roll.
 if(Wave==0)HeardWave=0;const int32 Heard=StoryWave(this);
 if(Phase==1&&Heard!=HeardWave&&Heard>=0){
  HeardWave=Heard;UE_LOG(LogTemp,Display,TEXT("WAVE %d thunder"),Wave);
  if(!Hosting()&&District==4){
   // Down here it is a train that should not be running: a long roll through the walls, the lamps sag and dust comes down.
   if(Air.IsValid())Air->Flash=1;
   const bool Own=MapSound(TEXT("TrainRumble"))!=nullptr;
   if(auto Roll=MapSound(Own?TEXT("TrainRumble"):TEXT("Thunder1")))UGameplayStatics::PlaySound2D(this,Roll,3.f,Own?1.f:.55f);
   if(auto Rail=LineSound(FString::Printf(TEXT("Brake%d"),Wave%3)))UGameplayStatics::PlaySound2D(this,Rail,.55f,.62f); // a real train's brakes, slowed until they groan
   // And its horn, a long way down the line. Three takes in turn.
   if(auto Horn=MapSound(FString::Printf(TEXT("TrainHorn%d"),(Wave+2)%3)))UGameplayStatics::PlaySound2D(this,Horn,1.1f);else UE_LOG(LogTemp,Warning,TEXT("TRAIN horn missing"));
   if(auto PC=GetWorld()->GetFirstPlayerController())if(auto P=Cast<ARunner>(PC->GetPawn()))P->Trauma=FMath::Min(1.f,P->Trauma+.3f);
  }else if(!Hosting()){
   if(Air.IsValid())Air->Flash=1;
   if(auto Crack=MapSound(TEXT("Thunder0")))UGameplayStatics::PlaySound2D(this,Crack,3.f,1.4f);
   if(auto Roll=MapSound(TEXT("Thunder1")))UGameplayStatics::PlaySound2D(this,Roll,3.f,.95f);
  }
 }
 if(!HasAuthority())return;
 if(StoryHolds(this)){StepLine(D);return;} // a scene is running or the picture is black: nothing moves but the train
 StepPutBack(this);Chain-=D;if(Chain<=0)Combo=0;Bonus=FMath::Max(0.f,Bonus-D);Fury=FMath::Max(0.f,Fury-D);StepHazards(D);StepBoss(D);StepUpgrades(this,D);StepLine(D);if(Phase>=3)return;
 int Alive=0,Players=0;
 for(TActorIterator<ARunner> It(GetWorld());It;++It){
  if(!It->GetController())continue;
  Players++;It->Immunity=FMath::Max(0.f,It->Immunity-D);
  if(It->Life>0){
   Alive++;It->Recovery+=D;
   const float Wait=MedicWait(*It);const int32 Most=MostLife(*It);if(It->Recovery>Wait&&It->Life<Most){It->Life=FMath::Min(Most,It->Life+5);It->Recovery=Wait-.4f;}
  }else{
   It->Bleed-=D;
   ARunner* Friend=nullptr;
   if(It->Bleed>0)for(TActorIterator<ARunner> J(GetWorld());J;++J)if(J->Life>0&&J->Helping&&FVector::Dist(J->GetActorLocation(),It->GetActorLocation())<220&&(!Friend||PerkRank(*J,4)>PerkRank(Friend,4)))Friend=*J;
   It->Aid=Friend?It->Aid+D*MedicPace(Friend):0;
   if(It->Aid>=2.5f){It->Stand(Friend->Has(FieldMedic)?MostLife(*It):65,3);Friend->Personal+=250;Friend->Earn(200);if(Friend->GetController())Friend->Feat(Lit::NRevive,Friend->Life,0);Points+=250;Alive++;}
   else if(It->Bleed<=0){if(It->Bot)It->Stand(50,3);else if(InStory()){StoryFell(this,TEXT("bled out"));return;}else It->Bleed=0;} // out until the round is over or someone pays at the depot; the match ends only when nobody is left standing
  }
 }
 if(Players&&!Alive){if(InStory()){StoryFell(this,TEXT("everyone is down"));return;}Phase=4;return;}
 if(!InStory())FeatAlone(this,Alive,Players);
 Clock-=D;if(InStory()&&Phase==0)Clock=FMath::Max(Clock,5.f);
 if(Phase==2)for(TActorIterator<ARunner> It(GetWorld());It;++It)if(It->Life>0){
  if(!Primed&&(Lever.IsZero()||FVector::Dist(It->GetActorLocation(),Lever)<250)){Primed=true;Clock=FMath::Max(Clock,34.f);ForceNetUpdate();UE_LOG(LogTemp,Display,TEXT("ESCAPE started with %.1f s left"),Clock);}
  if(Primed&&FVector::Dist(It->GetActorLocation(),Exit)<265){UE_LOG(LogTemp,Display,TEXT("ESCAPE made it with %.1f s left"),Clock);Points+=1500;FeatExit(this);Phase=3;return;}
 }
 // A wave ends when the last one falls, not on a timer.
 if(Phase==1)Clock=HordeRemaining<=0&&!BossDue&&!Chief&&Seed>=HordeTarget()?0:1;
 if(Clock<=0){
  if(Phase==0)Next();
  else if(Phase==1){
   if(!InStory())FeatWave(this,false);Points+=500;Phase=!Marathon&&Wave==5?2:0;Clock=Phase==2?60:20;PulseLeft=0;Looted=0;Primed=false;
   for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController()&&StoryPays(this))R->Earn(300+100*Wave);
   if(Phase==0)ReturnFallen();if(Transit&&BossWave(Wave))LineCleared();
  }
  else{Phase=4;return;}
 }
 Direct(D);
}
ARunner::ARunner(const FObjectInitializer& Init):Super(Init.SetDefaultSubobjectClass<URunnerMove>(ACharacter::CharacterMovementComponentName)){
 bReplicates=true;PrimaryActorTick.bCanEverTick=true;
 GetCapsuleComponent()->InitCapsuleSize(32,90);GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
 GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore); // friends walk through each other: somebody who stands still in a doorway or on the stairs must not hold up the rest (StepApart)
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
 // The engine glides the mesh over the steps between network updates, and nothing else. The body others see hangs under it.
 GetMesh()->SetRelativeLocation(FVector(0,0,-90));Body=CreateDefaultSubobject<USceneComponent>(TEXT("Gear"));Body->SetupAttachment(GetMesh());
}
void ARunner::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps)const{
 Super::GetLifetimeReplicatedProps(OutLifetimeProps);
 DOREPLIFETIME(ARunner,Who);DOREPLIFETIME(ARunner,Bot);DOREPLIFETIME(ARunner,Rest);DOREPLIFETIME(ARunner,PerkRanks);DOREPLIFETIME(ARunner,Loads);DOREPLIFETIME(ARunner,Boons);DOREPLIFETIME(ARunner,BoonOffer);DOREPLIFETIME(ARunner,Streak);
 DOREPLIFETIME(ARunner,DisplayName);DOREPLIFETIME(ARunner,Owned);DOREPLIFETIME(ARunner,Life);DOREPLIFETIME(ARunner,Personal);DOREPLIFETIME(ARunner,Shots);DOREPLIFETIME(ARunner,Hits);DOREPLIFETIME(ARunner,Headshots);DOREPLIFETIME(ARunner,Eliminations);DOREPLIFETIME(ARunner,Rank);DOREPLIFETIME(ARunner,Bleed);DOREPLIFETIME(ARunner,Aid);DOREPLIFETIME(ARunner,Tool);DOREPLIFETIME(ARunner,Clip);DOREPLIFETIME(ARunner,ReloadTime);DOREPLIFETIME(ARunner,ReloadLength);DOREPLIFETIME(ARunner,ReloadEmpty);DOREPLIFETIME(ARunner,Shells);DOREPLIFETIME(ARunner,Carbine);DOREPLIFETIME(ARunner,Cells);DOREPLIFETIME(ARunner,Heat);DOREPLIFETIME(ARunner,Burnt);DOREPLIFETIME(ARunner,Cash);DOREPLIFETIME(ARunner,XP);DOREPLIFETIME(ARunner,Perks);DOREPLIFETIME(ARunner,Mods);DOREPLIFETIME(ARunner,Forge);DOREPLIFETIME(ARunner,Sidearms);DOREPLIFETIME(ARunner,Level);DOREPLIFETIME(ARunner,Title);DOREPLIFETIME(ARunner,Wrap);DOREPLIFETIME(ARunner,Sidearm);DOREPLIFETIME(ARunner,Figure);DOREPLIFETIME(ARunner,LampOn);DOREPLIFETIME(ARunner,Slide);DOREPLIFETIME(ARunner,Smoke);DOREPLIFETIME(ARunner,Cough);
}
void ARunner::ApplyGait(uint8 Mode){
 static const float Speeds[]={430,700,250,300};
 GaitMode=FMath::Min<uint8>(Mode,3);GetCharacterMovement()->MaxWalkSpeed=Speeds[GaitMode]*Quick(this)*Winded(this);GetCharacterMovement()->MaxWalkSpeedCrouched=205*Quick(this)*Winded(this);
 if(Night::IsPinned(this))GetCharacterMovement()->MaxWalkSpeed=GetCharacterMovement()->MaxWalkSpeedCrouched=1; // a boss has hold of him
}
void ARunner::SetGait_Implementation(uint8 Mode){ApplyGait(Mode);}
#include "Slide.inl"
#if __has_include("Sleeves.inl")
#include "Sleeves.inl" // the bare hands of the campaign
#else
static void WearSleeves(ARunner*,USkinnedMeshComponent*,int32){}
static void DropSleeves(USceneComponent*){}
static void SoakSleeves(USceneComponent*,float){}
#endif
#include "Smoke.inl"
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
void ARunner::BeginPlay(){
 Super::BeginPlay();
 if(APlayerController* PC=Cast<APlayerController>(GetController())){
  if(PC->IsLocalController()){if(PC->PlayerInput)PC->SetInputMode(FInputModeGameOnly());PC->bShowMouseCursor=false;}
 }
 auto Bounce=Bulb(Eye,FVector(-68,-66,59),FColor(238,241,255),685,3360);
 Bounce->SetSourceRadius(43);Bounce->SetVolumetricScatteringIntensity(.1);WeaponFill=Bounce;
 Body->SetRelativeLocation(FVector::ZeroVector);
 UE_LOG(LogTemp,Display,TEXT("Player joined %s"),*GetName());
}
#include "Arsenal.inl"
#include "Survivor.inl"
#include "SurvivorStudy.inl"
void ARunner::BuildWeapon(){
 Shown=GunLook();TArray<USceneComponent*> C;View->GetChildrenComponents(true,C);
 for(auto M:C)M->DestroyComponent();
 Haft=nullptr;if(!BuildArms()||Tool==0){if(Tool==0)Haft=Part<USceneComponent>(View);Read(FString::Printf(TEXT("Hand%d"),Tool),Tool==0?Haft.Get():View.Get());}
 C.Reset();View->GetChildrenComponents(true,C);
 for(auto M:C)if(auto P=Cast<UPrimitiveComponent>(M)){P->SetOnlyOwnerSee(true);P->SetCastShadow(false);P->SetLightingChannels(true,true,false);}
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
 if(NameEditor.IsValid()||!Ours()||!GEngine||!GEngine->GameViewport)return;
 const TWeakObjectPtr<ARunner> Weak(this);
 SAssignNew(NameInput,SEditableTextBox)
  .Text(FText::FromString(LocalDisplayName))
  .Style(&Lit::Typing())
  .SelectAllTextWhenFocused(true)
  .ClearKeyboardFocusOnCommit(false)
  .OnTextCommitted_Lambda([Weak](const FText&,ETextCommit::Type Commit){if(Commit==ETextCommit::OnEnter)if(auto Runner=Weak.Get())Runner->CloseNameEditor(true);})
  .OnKeyDownHandler_Lambda([Weak](const FGeometry&,const FKeyEvent& Event){
   if(Event.GetKey()==EKeys::Escape){if(auto Runner=Weak.Get())Runner->CloseNameEditor(false);return FReply::Handled();}
   return FReply::Unhandled();
  });
 const auto Close=[Weak](bool Save){return [Weak,Save]{if(auto Runner=Weak.Get())Runner->CloseNameEditor(Save);};};
 NameEditor=SNew(SLitScale)[Lit::Popup(Lit::T(TEXT("YOUR NAME")),Lit::T(TEXT("Other survivors see this. Up to 20 characters.")),SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight()[NameInput.ToSharedRef()]
  +SVerticalBox::Slot().AutoHeight().Padding(0,24,0,0)[SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth()[Lit::Button(0,Lit::T(TEXT("SAVE")),Lit::ELook::Primary,34,FMargin(50,13),Close(true))]
   +SHorizontalBox::Slot().AutoWidth().Padding(14,0,0,0)[Lit::Button(0,Lit::T(TEXT("CANCEL")),Lit::ELook::Plain,30,FMargin(30,16),Close(false))]],560)];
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
  UE_LOG(LogTemp,Display,TEXT("MENU name saved: %s, on page %d"),*LocalDisplayName,Menu);
 }
 if(GEngine&&GEngine->GameViewport)GEngine->GameViewport->RemoveViewportWidgetContent(NameEditor.ToSharedRef());
 NameEditor.Reset();NameInput.Reset();MouseReady=false;
 if(auto PC=Cast<APlayerController>(Controller)){
  FInputModeGameAndUI Mode;Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);Mode.SetHideCursorDuringCapture(false);PC->SetInputMode(Mode);
 }
}
#include "UI/RoomWords.inl"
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
  }else if(!Code.IsEmpty()){Value=Code;Code.Reset();}else FPlatformApplicationMisc::ClipboardPaste(Value);
  Value.TrimStartAndEndInline();
  if(!Value.Contains(TEXT("#"))){Status=TEXT("Copy the invite your friend sent you, then join again.");Dir.Reset();return;}
  FFileHelper::SaveStringToFile(Value,*(Dir/TEXT("invite.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
 }
 FString Exe=FPaths::ConvertRelativePathToFull(FPlatformProcess::BaseDir()/FString(TEXT("Tools/StayRelay.exe")));
 FString Args=FString::Printf(TEXT("-mode %s -dir \"%s\""),Public?(FParse::Param(FCommandLine::Get(),TEXT("LitLocalHost"))?TEXT("host"):TEXT("public")):TEXT("join"),*Dir);
 Relay=FPlatformProcess::CreateProc(*Exe,*Args,false,true,true,nullptr,0,nullptr,nullptr);
 if(!Relay.IsValid()){Status=TEXT("Multiplayer is missing from this copy of the game.");Dir.Reset();return;}
 Status=Public?TEXT("Opening your room..."):TEXT("Looking for your friend's room...");
}
void ARunner::ReadRoom(){
 if(Dir.IsEmpty()||Travelled)return;
 FString Value;
 if(!FFileHelper::LoadFileToString(Value,*(Dir/TEXT("status.txt")))||Value.IsEmpty())return;
 if(Value.StartsWith(TEXT("ws://"))){Invite=Value;Status=TEXT("Your room is open.");}
 else if(Value.StartsWith(TEXT("https://"))){
  if(Invite!=Value){Invite=Value;FPlatformApplicationMisc::ClipboardCopy(*Invite);}
  Status=TEXT("Invite copied. Send it to your friend.");
 }else if(Joining&&Value==TEXT("Connected")){
  Travelled=true;
  CastChecked<APlayerController>(GetController())->ClientTravel(TEXT("127.0.0.1:7788"),TRAVEL_Absolute);
 }else{const auto S=GetWorld()->GetGameState<AField>();Status=Lit::RoomWords(Value,Joining,S&&S->District>=0);
  if(Joining&&Value.StartsWith(TEXT("Error"))&&!FParse::Param(FCommandLine::Get(),TEXT("LitLocalGuest"))){StopRoom();Joining=false;}} // the try is over: PLAY and UPDATE GAME wait for nobody any more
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
 Leaving=true;Story::Start()=Story::FStart();if(auto Link=ULobbyLink::Get(this))if(Link->Travelled&&Link->Go)Link->Leave();
 StopRoom();UGameplayStatics::OpenLevel(this,TEXT("/Game/Night/DriveIn"));
}
void ARunner::EndPlay(const EEndPlayReason::Type Reason){ FeatSave();CareerSave(this);StatSave(this);if(NameEditor.IsValid())CloseNameEditor(false);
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
  PresentationCVar(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),7);
  PresentationCVar(TEXT("r.Shadow.Virtual.SMRT.RayCountLocal"),7);
 }
 if(Ours()&&AcousticRoom>0)UGameplayStatics::DeactivateReverbEffect(this,TEXT("BlackwoodInterior"));
 if(Joining&&Travelled&&!Dir.IsEmpty()){PendingDirectory=Dir;PendingHandle=Relay;}
 else StopRoom();
 Super::EndPlay(Reason);
}
// Colliders carry no material, so judge by what they belong to and where they are.
static ESurface SurfaceOf(const FHitResult& H){
 if(Cast<AHollow>(H.GetActor())||Cast<ARunner>(H.GetActor()))return ESurface::Flesh;
 const auto C=H.GetComponent();if(!C)return ESurface::Stone;
 if(C->ComponentHasTag(TEXT("1")))return ESurface::Metal;
 const FString Kind=SurfaceTag(C);if(!Kind.IsEmpty())return C->GetOwner()->IsA<ATrain>()?ESurface::Steel:Kind==TEXT("Wood")?ESurface::Wood:Kind==TEXT("Metal")?ESurface::Metal:Kind==TEXT("Stone")?ESurface::Stone:Kind==TEXT("Snow")?ESurface::Snow:Kind==TEXT("Water")?ESurface::Water:ESurface::Dirt;
 if(FVector::DistSquared2D(H.ImpactPoint,Bench)<22500&&H.ImpactPoint.Z>4)return ESurface::Metal; // the supply crate
 if(const auto Box=Cast<UBoxComponent>(C)){const FVector E=Box->GetUnscaledBoxExtent();if(FMath::IsNearlyEqual(E.X,E.Y,3.)&&E.X>18&&E.X<48&&E.Z>140)return ESurface::Wood;if(FMath::Max(E.X,E.Y)<60)return ESurface::Metal;if(FMath::Min(E.X,E.Y)<8)return ESurface::Wood;}
 return ESurface::Stone;
}
void ARunner::Hurt(int32 Damage,const FVector& From){
 if(Life<=0||StoryHolds(GetWorld()->GetGameState<AField>()))return;if(Bot)Damage=(Damage+1)/2;Damage=NightHarm(this,Damage);if(Damage>=Life&&CatchBreath(this)){NightHurt(this);FeatHurt();return;}Life=FMath::Max(0,Life-Damage);NightHurt(this);FeatHurt();Recovery=0;Stress=FMath::Min(1.2f,Stress+Damage*.014f);
 if(Life==0){Bleed=25;Helping=false;ReloadTime=0;GetCharacterMovement()->DisableMovement();}
}
// Back on their feet. The server has to restore movement itself: a joined player's own game
// cannot, and until it does every step they take is undone.
void ARunner::Stand(int32 Health,float Safe){
 if(auto Move=Legs())Move->Slide=Night::FSlideState();Slide=0;
 Life=Health;Bleed=0;Aid=0;Recovery=0;Immunity=Safe;GetCharacterMovement()->SetMovementMode(MOVE_Walking);ForceNetUpdate();
}
void ARunner::BeginReload(){
 if(Tool<2||Tool>5||ReloadTime>0||Clip>=Holds(Tool))return;
 const int32* Stock=Spare(Tool);if(Stock&&*Stock<=0)return;
 ReloadEmpty=Clip<=0;ReloadLength=Tool==3?.74f:(Tool==5?2.35f:Tool==2?1.85f:1.7f)*(ReloadEmpty?1.f:.86f);ReloadLength*=HandsPace(this);ReloadTime=ReloadLength;FeatMark(Lit::MReload);
}
void ARunner::StepReload(float D){
 if(ReloadTime<=0||(ReloadTime-=D)>0)return;
 ReloadTime=0;int32* Stock=Spare(Tool);const int32 Most=Holds(Tool);
 if(Tool==3){ // one shell at a time until full, empty or interrupted
  if(Shells>0&&Clip<Most){Clip++;Shells--;}
  if(Shells>0&&Clip<Most)ReloadTime=ReloadLength=.54f*HandsPace(this);else if(ReloadEmpty)Cool=.55f;
  return;
 }
 const int32 Load=Stock?FMath::Min(Most-Clip,*Stock):Most-Clip;Clip+=Load;if(Stock)*Stock-=Load;
}
bool ARunner::Indoors() const{
 FHitResult Roof;const FVector Ear=GetActorLocation()+FVector(0,0,70);return GetWorld()->LineTraceSingleByObjectType(Roof,Ear,Ear+FVector(0,0,460),FCollisionObjectQueryParams(ECC_WorldStatic));
}
FVector ARunner::Muzzle() const{
 const FVector End=ArmSet(GunLook()).End;
 if(Ours())return View->GetComponentTransform().TransformPosition(End);
 return Carry?Carry->GetComponentTransform().TransformPosition(End):GetActorLocation()+FVector(0,0,48)+GetBaseAimRotation().Vector()*60;
}
// Hands and sound follow the same clock: each cue fires as the motion reaches it.
void ARunner::ReloadCues(float T,bool Mine){
 auto F=AGunFX::Get(this);if(!F)return;if(T<=0||T<LastCue)LastCue=0;if(T<=0)return;
 auto At=[&](float When,const FString& Name,float Volume){if(LastCue<When&&T>=When){if(Mine)F->Cue(Name,Volume,FMath::FRandRange(.97f,1.03f));else F->At(Name,GetActorLocation()+FVector(0,0,40),Volume,1,0);}};
 float Out,In,Bolt;ReloadMarks(Tool,ReloadEmpty,Out,In,Bolt);
 if(Tool==3)At(.56f,F->Vary(TEXT("ShellIn"),4),.95f);
 else if(Tool==2||Tool==5){const TCHAR* Kind=Tool==5?TEXT("Rifle"):TEXT("Pistol");At(Out,FString(TEXT("MagOut"))+Kind,.9f);At(In,FString(TEXT("MagIn"))+Kind,.95f);if(ReloadEmpty)At(Bolt,Tool==5?TEXT("BoltRifle"):TEXT("SlidePistol"),.9f);}
 else{At(Out,TEXT("MagOutRifle"),.7f);At(In,TEXT("RayCell"),.8f);}
 LastCue=T;
}
// Each gun kicks in its own way: the pistol snaps up and settles, the shotgun shoves, and the
// rifle climbs for as long as the trigger is held. Only part of the climb comes back by itself.
struct FKick {float Climb=0,Side=0,Shove=0,Flip=0,Lean=0,Lens=0,Shake=0,Snap=30,Wait=.1f,Settle=8,Keep=0,Most=5;};
static const FKick& KickOf(int32 Tool){
 static const FKick Kicks[]={{},{},
  {1.75f,.5f,5.4f,12.5f,3,1.2f,.42f,36,.09f,7,.2f,7},
  {5.8f,1.25f,14,16,6.2f,5.4f,.95f,27,.17f,4.2f,.25f,9},
  {.38f,.3f,3.4f,2.6f,1.5f,.8f,.22f,38,.14f,6,.2f,6},
  {.52f,.4f,3.7f,3,1.9f,1,.29f,40,.14f,5.2f,.3f,9}};
 return Kicks[Tool>=2&&Tool<=5?Tool:0];
}
void ARunner::Recoil(){
 FKick K=KickOf(Tool);if(Tool==2&&Modded(2)){K.Climb*=.45f;K.Side*=.8f;K.Flip*=.5f;K.Shove*=.65f;K.Shake*=.6f;}Burst=SinceShot<.3f?Burst+1:0;SinceShot=0;
 // Aiming and crouching brace the gun. Running and jumping do not.
 const float Steady=(1-.32f*Zoom)*(bIsCrouched?.8f:1.f)*(GetCharacterMovement()->IsFalling()?1.35f:1+.2f*FMath::Clamp(float(GetVelocity().Size2D())/700,0.f,1.f));
 // The rifle drifts the same way in every burst, so the pull can be learned.
 static const float Drift[]={0,.1f,.25f,.4f,.45f,.3f,.1f,-.25f,-.55f,-.75f,-.75f,-.5f,-.25f,.05f,.35f,.65f,.85f,.8f,.55f,.3f,0,-.3f,-.5f,-.45f,-.2f};
 const float Phase=Tool==5?(Burst<8?1.15f:.72f):1.f,Up=K.Climb*Phase*Steady*FMath::FRandRange(.9f,1.1f);
 const float Across=((Tool==5?1.5f*Drift[Burst%int32(UE_ARRAY_COUNT(Drift))]:0)+FMath::FRandRange(-1.f,1.f)*(Tool==5?.45f:1.f))*K.Side*Steady;
 // Shifting the starting point by the kept share leaves the aim that much higher once settled.
 Punch-=Up*K.Keep;PunchTarget=FMath::Min(PunchTarget+Up*(1-K.Keep),K.Most);
 SidePunch-=Across*K.Keep;SideTarget=FMath::Clamp(SideTarget+Across*(1-K.Keep),-4.f,4.f);
 Back.Speed+=K.Shove*30*(1-.35f*Zoom);Rise.Speed+=K.Flip*26*(1-.62f*Zoom)*FMath::FRandRange(.9f,1.1f);Roll.Speed+=K.Lean*26*(FMath::RandBool()?1:-1)*(1-.5f*Zoom);Twist.Speed+=FMath::FRandRange(-1.f,1.f)*K.Lean*13*(1-.6f*Zoom);Zap.Speed+=K.Lens*24;
 Trauma=FMath::Min(1.f,Trauma+K.Shake);Kick=1;Smoulder=FMath::Min(1.5f,Smoulder+(Tool==3?1.1f:Tool==5?.16f:.35f));
 if(Tool==3){PumpClock=0;Pumped=false;Ejected=false;}
}
// Judge the space by looking around: how far the walls are, how high the roof, what it is made of.
int32 ARunner::HearRoom() const{
 const FVector Ear=Eye->GetComponentLocation();const FCollisionQueryParams Skip(SCENE_QUERY_STAT(BlackwoodRoom),false,this);const FCollisionObjectQueryParams Fixed(ECC_WorldStatic);FHitResult H;
 if(!GetWorld()->LineTraceSingleByObjectType(H,Ear,Ear+FVector(0,0,1600),Fixed,Skip))return 0;
 const double High=H.Distance;int32 Metal=FCString::Strcmp(SurfaceTag(H.GetComponent()),TEXT("Metal"))==0,Walls=0;double Sum=0,Long=0,Short=1e9;
 for(int32 i=0;i<8;i++){const FVector D=FRotator(4,i*45.f+GetActorRotation().Yaw,0).Vector();double L=2600;if(GetWorld()->LineTraceSingleByObjectType(H,Ear,Ear+D*L,Fixed,Skip)){L=H.Distance;Walls++;Metal+=FCString::Strcmp(SurfaceTag(H.GetComponent()),TEXT("Metal"))==0;}Sum+=L/8;Long=FMath::Max(Long,L);Short=FMath::Min(Short,L);}
 if(Walls<5)return 0; // a porch or a canopy
 const auto Place=GetWorld()->GetGameState<AField>();const bool Metro=Place&&Place->District==4; // its tunnels are level with the platforms
 const bool Deep=Ear.Z<-60||(Metro&&(FMath::Abs(Ear.X)>3300||Ear.Y<-1900)&&!(Ear.X<-3300&&Ear.Y<750));if(High>650&&Sum>300||Deep&&Sum>520)return Deep?6:3;
 if(Metal>=5&&Sum<420)return 5;if(Deep&&Long>Short*4)return 4;if(Sum>620||High>420)return 3;
 return FCString::Strcmp(Underfoot(this),TEXT("Wood"))==0?1:2;
}
// ---- experience
// A short dry tick, made here so it needs no recording.
static void HitTick(UObject* Owner){
 const int32 Rate=22050,Count=Rate*6/100;static TArray<int16> PCM;
 if(PCM.IsEmpty()){FRandomStream Rand(77);PCM.SetNumUninitialized(Count);for(int32 i=0;i<Count;i++){
  const float T=float(i)/Rate,Late=T-.021f;const auto Click=[&](float At,float Pitch){return At<0?0.f:FMath::Exp(-At*230)*(FMath::Sin(2*PI*Pitch*At)*.6f+Rand.FRandRange(-1,1)*.35f);};
  PCM[i]=int16(FMath::Clamp(Click(T,2300)+.7f*Click(Late,1750),-.98f,.98f)*32767);}}
 auto Wave=NewObject<USoundWaveProcedural>(Owner);Wave->SetSampleRate(Rate);Wave->NumChannels=1;Wave->Duration=float(Count)/Rate;Wave->bLooping=false;
 Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16));PlayStep(Owner,Wave,.5f);
}
void ARunner::Award_Implementation(int32 Amount,uint8 Heads,uint8 Collaterals){
 HitFlash=1;if(FApp::CanEverRenderAudio())HitTick(this);
 if(Amount<=0)return;CareerGain(Amount);
 // Quick hits add up into one number until it fades.
 const float Now=GetWorld()->GetTimeSeconds();XpSum=(Now-XpAt<1.2f?XpSum:0)+Amount;XpAt=Now;
 const auto Medal=[&](const TCHAR* Name,int32 Count,int32 Each){if(Count)Medals.Insert(FMedal{Count>1?FString::Printf(TEXT("%s x%d  +%d"),Name,Count,Count*Each):FString::Printf(TEXT("%s  +%d"),Name,Each),Now},0);};
 Medal(TEXT("HEADSHOT"),Heads,30);Medal(TEXT("COLLATERAL"),Collaterals,50);if(Medals.Num()>3)Medals.SetNum(3);
}
// ---- money and the supply crate
void ARunner::Earn(int32 Amount,bool Kill){
 auto S=GetWorld()->GetGameState<AField>();if(Kill&&S&&S->Bonus>0)Amount*=2;Cash=FMath::Min(999999,Cash+Amount);
}
// The shotgun fills a wide circle and is spent within thirty metres: one in the middle, four around it, seven at the edge.
// Every shot is turned and shaken a little, but it never leaves a hole big enough to stand in. Aiming draws it in by a third.
static constexpr int32 ShotPellets=12;static constexpr float ShotHarm=18,ShotWide=6.2f,ShotFar=3000;
static FVector PelletWay(const FVector& Aim,int32 i,float Turned,bool Braced){
 const float Out=(i==0?.12f*FMath::FRand():i<5?FMath::FRandRange(.36f,.58f):FMath::FRandRange(.78f,1.f))*ShotWide*(Braced?.66f:1.f),Round=FMath::DegreesToRadians(Turned+(i<5?i*90.f:i*(360.f/7)+20)+FMath::FRandRange(-14.f,14.f));
 FVector Side,Up;Aim.FindBestAxisVectors(Side,Up);return (Aim+(Side*FMath::Cos(Round)+Up*FMath::Sin(Round))*FMath::Tan(FMath::DegreesToRadians(Out))).GetSafeNormal();
}
struct FOffer {FString Name;int32 Price=0;bool Open=true;};
int32 ARunner::AtCrate() const{
 const auto S=GetWorld()->GetGameState<AField>();if(Bot)return 0;if(FVector::Dist(GetActorLocation(),Bench)<460)return 1;
 const auto Near=[&](const FVector& P){return !P.IsZero()&&FVector::Dist2D(GetActorLocation(),P)<330&&FMath::Abs(GetActorLocation().Z-P.Z)<180;};
 if(!S)return 0;if(S->DepotOpen()&&Near(S->Depot))return 2;return Near(S->Armory)?3:Near(S->Clinic)?4:0; // the two shops at the ends of the town never close
}
// What a stash holds for this survivor. Better ones lie in worse places.
static FString StashHolds(const ARunner* P,const FStash& S,bool& Can,int32& Amount,int32& Slot){
 const int32 T=FMath::Clamp(int32(S.Tier),0,2);Can=true;Slot=0;
 if(S.Kind==1){static const int32 Pay[]={100,200,400};Amount=Pay[T];return FString::Printf(TEXT("$%d"),Amount);}
 if(S.Kind==2){static const int32 Heal[]={40,70,100};Amount=Heal[T];Can=P->Life<MostLife(P);return Can?FString::Printf(TEXT("First aid +%d"),Amount):FString(TEXT("First aid (health full)"));}
 // Ammunition for whichever gun is closest to empty.
 static const int32 More[3][3]={{8,12,20},{45,60,90},{30,45,80}},Guns[]={3,5,4};static const TCHAR* Names[]={TEXT("Shells"),TEXT("Rifle ammo"),TEXT("Ray cells")};
 float Least=1;int32 Pick=-1;for(int32 i=0;i<3;i++)if(P->Owned&(1<<Guns[i])){const float Full=float(i==0?P->Shells:i==1?P->Carbine:P->Cells)/P->Carries(Guns[i]);if(Full<Least){Least=Full;Pick=i;}}
 if(Pick>=0){Slot=Guns[Pick];Amount=More[Pick][T];return FString::Printf(TEXT("%s +%d"),Names[Pick],Amount);}
 if(P->Owned&56){Can=false;return TEXT("Ammunition (full)");}
 static const int32 Scrap[]={60,120,250};Amount=Scrap[T];return FString::Printf(TEXT("Ammunition to trade, $%d"),Amount);
}
static int32 StashNear(const AField* S,const FVector& P){
 int32 Best=-1;double Gap=230;for(int32 i=0;i<S->Stashes.Num();i++){const FVector& Q=S->Stashes[i].P;const double Up=P.Z-90-Q.Z;if(Up<-110||Up>110)continue;const double D=FVector::Dist2D(P,Q);if(D<Gap){Gap=D;Best=i;}}return Best;
}
bool AField::Take(ARunner* Who,int32 Which){
 if(!HasAuthority()||!Stashes.IsValidIndex(Which)||Looted&(1ull<<Which)||StashNear(this,Who->GetActorLocation())<0)return false;
 const auto& S=Stashes[Which];if(FVector::Dist2D(S.P,Who->GetActorLocation())>270||FMath::Abs(Who->GetActorLocation().Z-90-S.P.Z)>130)return false;
 bool Can;int32 Amount,Slot;const FString What=StashHolds(Who,S,Can,Amount,Slot);if(!Can)return false;
 Looted|=1ull<<Which;ForceNetUpdate();if(S.Kind==2)Who->FeatMark(Lit::MHeal);if(Who->GetController())Who->Feat(Lit::NStash,S.Kind,0);
 if(S.Kind==2)Who->Life=FMath::Min(MostLife(Who),Who->Life+Amount);else if(Slot){int32& Stock=*Who->Spare(Slot);Stock=FMath::Min(Who->Carries(Slot),Stock+Amount);}else Who->Earn(Amount);
 UE_LOG(LogTemp,Display,TEXT("STASH %d taken: %s, %s"),Which,*What,*Who->DisplayName);return true;
}
// What the crate sells this survivor right now. The menu and the server both read it from here.
// The depot is a longer walk through worse country, so it charges a quarter less.
static FOffer ListPrice(const ARunner* P,int32 Which);
static FOffer LineOffer(const ARunner* P,int32 Which);static bool Stocked(const ARunner* P,int32 Which);static void LineBuy(ARunner* P,int32 Which);static float Forged(const ARunner* P,int32 Slot);static int32 PerkPrice(int32 i,int32 Rank);static bool Deeper(const ARunner* P);static bool Endless(const ARunner* P); // Transit.inl
// A quarter off at the depot, a fifth off at the armory and the clinic, on everything but the luggage, which is not theirs.
static FOffer Offer(const ARunner* P,int32 Which){FOffer O=Which>=16?LineOffer(P,Which):ListPrice(P,Which);const int32 Shop=Which==28?0:P->AtCrate();if(Shop==2)O.Price=O.Price*3/4;else if(Shop>=3)O.Price=O.Price*4/5;return O;}
static FOffer ListPrice(const ARunner* P,int32 Which){
 const auto Gun=[&](int32 Slot,const TCHAR* Name,int32 Price,const TCHAR* Ammo,int32 Refill,bool Full){
  return P->Owned&(1<<Slot)?FOffer{Full?FString(Ammo)+TEXT(" full"):FString(Ammo),Refill,!Full}:FOffer{Name,Price,true};};
 // 7-11 are perks and 12-15 gun upgrades. An upgrade needs its gun first.
 static const struct{const TCHAR *Name,*Does;int32 Price,Bit;} Perk[]={{TEXT("Quick feet"),TEXT("12% faster"),4000,QuickFeet},{TEXT("Second wind"),TEXT("get back up once"),4000,SecondWind},{TEXT("Field medic"),TEXT("faster healing and revives"),3000,FieldMedic},{TEXT("Scavenger"),TEXT("25% more from kills"),3500,Scavenger},{TEXT("Deep pockets"),TEXT("50% more ammo"),4500,DeepPockets}};
 static const struct{const TCHAR* Name;int32 Price,Slot;} Mod[]={{TEXT("Auto sear"),5000,2},{TEXT("Dragon's breath"),7000,3},{TEXT("Tungsten core"),8000,5},{TEXT("Arc coil"),15000,4}};
 // A perk that is owned can be taken further, to rank five.
 if(Which>=5&&Which<=11)if(const int32 Rank=PerkRank(P,Which-5);Rank>0&&Rank<5&&Deeper(P)){static const TCHAR* const N[]={TEXT("Fast hands"),TEXT("Body armor"),TEXT("Quick feet"),TEXT("Second wind"),TEXT("Field medic"),TEXT("Scavenger"),TEXT("Deep pockets")};return {FString::Printf(TEXT("%s, rank %d"),N[Which-5],Rank+1),PerkPrice(Which-5,Rank+1),true};}
 if(Which>=7&&Which<=11){const auto& Q=Perk[Which-7];if(P->Has(Q.Bit))return {FString(Q.Name)+TEXT(" owned"),0,false};return {FString::Printf(TEXT("%s: %s"),Q.Name,Q.Does),Q.Price+(Q.Bit==SecondWind?2000*WindsUsed(P):0),true};}
 if(Which>=12&&Which<=15){const auto& Q=Mod[Which-12];if(P->Modded(Q.Slot))return {FString(Q.Name)+TEXT(" fitted"),0,false};return {Q.Name,Q.Price,(P->Owned&(1<<Q.Slot))!=0};}
 switch(Which){
 case 0:return {P->Life>=MostLife(P)?TEXT("Health full"):TEXT("Full heal"),300,P->Life<MostLife(P)};
 case 1:return Gun(3,TEXT("Shotgun"),1500,P->Has(DeepPockets)?TEXT("Shells +24"):TEXT("Shells +16"),400,P->Shells>=P->Carries(3));
 case 2:return Gun(5,TEXT("Assault rifle"),3000,P->Has(DeepPockets)?TEXT("Rifle ammo +135"):TEXT("Rifle ammo +90"),500,P->Carbine>=P->Carries(5));
 case 3:return Gun(4,TEXT("Ray gun"),20000,P->Has(DeepPockets)?TEXT("Ray cells +120"):TEXT("Ray cells +80"),1500,P->Cells>=P->Carries(4));
 case 4:return P->Rank>=4&&!Endless(P)?FOffer{TEXT("Damage maxed"),0,false}:FOffer{FString::Printf(TEXT("Damage +%d%%"),FMath::RoundToInt(100*RankGain(P->Rank+1)-100)),RankPrice(P->Rank),true};
 case 5:return P->Perks&1?FOffer{TEXT("Fast hands owned"),0,false}:FOffer{TEXT("Fast hands: quick reloads"),3500,true};
 case 6:return P->Perks&2?FOffer{TEXT("Body armor owned"),0,false}:FOffer{TEXT("Body armor: 35% less damage"),5000,true};
 }
 return {FString(),0,false};
}
void ARunner::Buy(int32 Which){
 if(!Stocked(this,Which))return;const FOffer Deal=Offer(this,Which);if(!Deal.Open||Cash<Deal.Price)return;Cash-=Deal.Price;FeatBuy(Which);
 const auto Arm=[&](int32 Slot,int32 More,int32 Most,int32 First){
  int32& Stock=*Spare(Slot);if(Owned&(1<<Slot)){Stock=FMath::Min(Most,Stock+More);return;}
  Owned|=1<<Slot;Stock=First;Rounds[Tool]=Clip;Tool=Slot;ReloadTime=0;Rounds[Slot]=Capacity(Slot);Clip=Capacity(Slot);};
 if(Which>=5&&Which<=11&&PerkRank(this,Which-5)>0){PerkRanks+=1<<((Which-5)*4);ApplyGait(GaitMode);return;}
 const bool Deep=Has(DeepPockets);if(Which==0)Life=MostLife(this);else if(Which==1)Arm(3,Deep?24:16,Carries(3),24);else if(Which==2)Arm(5,Deep?135:90,Carries(5),120);else if(Which==3)Arm(4,Deep?120:80,Carries(4),160);
 else if(Which==4)Rank++;else if(Which<7)Perks|=Which==5?1:2;else if(Which<12){static const int32 Bits[]={QuickFeet,SecondWind,FieldMedic,Scavenger,DeepPockets};Perks|=Bits[Which-7];ApplyGait(GaitMode);}
 else{static const int32 Slot[]={2,3,5,4};const int32 T=Slot[Which-12];Mods|=1<<T;if(T==2){Rounds[2]=Holds(2);if(Tool==2){Clip=Holds(2);ReloadTime=0;}}}
}
#include "Transit.inl"
#include "LongNight.inl"
#include "BuyBack.inl"
#include "Campaign.inl"
void ARunner::Use_Implementation(int32 Act,FRotator Aim){
 auto S=GetWorld()->GetGameState<AField>();if(!S||S->District<0||S->Phase>=3||Aim.ContainsNaN())return;
 if(Act>=180&&Act<190){Built=Act-180;return;}
 if(StoryUse(this,S,Act))return;
 if(Act==61){Helping=false;return;}
 if(Life<=0)return;
 if(Act==60){Helping=true;return;}
 if(Act==Night::TapAct){Night::Tapped(this);return;} // held by a boss: a press of the jump key
 if(Act==BuyBackAct){BuyBack(this,S);return;}
 if(Act>=40&&Act<=55){if(AtCrate())Buy(Act-40);return;}
 if(Act>=170&&Act<180){if(AtCrate())LineBuy(this,Act-154);return;}
 if(Act>=190&&Act<=206){NightUse(this,S,Act);return;} // special rounds and luggage, boons, the vote: LongNight.inl
 if(Act>=100&&Act<164){S->Take(this,Act-100);return;}
 if(Act==20){if(S->Public)S->CallHorde(this);else if(Ours())S->Next();return;}
 if(Act>=30&&Act<=35){
  const int32 T=Act-30;if(!(Owned&(1<<T)))return;
  Rounds[Tool]=Clip;Tool=T;ReloadTime=0;Clip=Rounds[T];return;
 }
 if(Act==62||Act==63){LampOn=Act==62;return;}
 if(Act==10){BeginReload();return;}
 if(Act!=1&&Act!=2)return;
 if(CoughAt>.3f&&CoughAt<1.35f)return; // one hand at the mouth; a shot already on its way when the fit began still counts
 // A shotgun can stop loading and fire what it has.
 if(ReloadTime>0){if(Tool!=3||Clip<=0)return;ReloadTime=0;Cool=0;}
 if(Cool>0||(Tool==4&&Burnt>0))return;
 FVector Start=Eye->GetComponentLocation(),Direction=Aim.Vector();
 bool Ranged=Tool>=2&&Tool<=5;
 if(Ranged&&Clip<=0){BeginReload();return;}
 if(Ranged&&Act==2)return;
 if(Ranged){Clip--;Shots++;static const float Loud[]={0,0,2700,4300,2500,3700};S->Noise(GetActorLocation(),Loud[Tool]*SidearmLoud(this)*(Indoors()?.75f:1.f));if(Tool==4)AddHeat();}bool ConnectedShot=false,HeadshotShot=false;
 float Rate[]={.42f,.38f,.17f,.86f,.13f,.105f};Cool=Tool==2&&Modded(2)?.12f:Rate[Tool]*SidearmPace(this);const float Power=Might(this,S)*Forged(this,Tool)*LoadGain(this,Tool)*BoonPower(this,S);const bool Core=Tool==5&&Modded(5);
 FCollisionQueryParams Params(SCENE_QUERY_STAT(Shot),false,this);
 for(TActorIterator<ACharacter> O(GetWorld());O;++O)if(const FVector Off=O->GetActorLocation()-GetActorLocation();*O!=this&&Off.SizeSquared2D()<FMath::Square(64.)&&FMath::Abs(Off.Z)<150)Params.AddIgnoredActor(*O); // whoever stands in the shooter does not stop the bullet
 FHitResult H;FVector End=Start+Direction*(Ranged?10000:Tool==0?235:500);
 int Traces=Tool==3?ShotPellets:1;TArray<FShotMark> Marks;const float Turned=FMath::FRandRange(0.f,360.f);
 // Every infected this shot touched, once each however many pellets landed.
 struct FTouched {AHollow* Z;bool Head;};TArray<FTouched,TInlineAllocator<16>> Touched;int32 Collaterals=0;bool Nicked=false;FFeatShot Tale;
 const auto Touch=[&](AHollow* Z,bool Head){for(auto& T:Touched)if(T.Z==Z){T.Head|=Head;return;}Touched.Add({Z,Head});};
 // Bullets pass through bodies and lose force in each one. A heavy stops them, except tungsten.
 static const int32 Reach[]={1,1,2,2,1,3};static const float Passing[]={1,1,.6f,.5f,1,.75f};
 for(int j=0;j<Traces;j++){
  FCollisionQueryParams Through=Params;float Force=1;int32 Felled=0;
  FVector RayEnd=Tool==3?Start+PelletWay(Direction,j,Turned,Zoom>.5f||GaitMode==2)*ShotFar:End;
  for(int32 Layer=0;Layer<(Core?6:Reach[Tool]);Layer++){
  bool Found=GetWorld()->LineTraceSingleByChannel(H,Start,RayEnd,ECC_Visibility,Through);
  // Railings, fences and bars are mostly air: a bullet goes on through and loses nothing.
  for(int32 k=0;k<16&&Found&&Ranged&&H.GetComponent()&&H.GetComponent()->ComponentHasTag(TEXT("Thin"));k++){Through.AddIgnoredComponent(H.GetComponent());Found=GetWorld()->LineTraceSingleByChannel(H,Start,RayEnd,ECC_Visibility,Through);}
  FShotMark& Seen=Marks.AddDefaulted_GetRef();Seen.Point=Found?H.ImpactPoint:RayEnd;Seen.Normal=Found?H.ImpactNormal:FVector::UpVector;Seen.Surface=uint8(Found?SurfaceOf(H):ESurface::None);
  if(!Found)break;
  if(auto Ally=Cast<ARunner>(H.GetActor())){Seen.Surface=uint8(ESurface::Flesh);if(S->FriendlyFire&&Ally!=this&&Ally->Life>0&&Ally->Immunity<=0&&(Ranged||Tool==0)){int Damage[]={20,0,12,4,14,12};Ally->Hurt(Damage[Tool],GetActorLocation());Nicked=true;}break;}
  AHollow* Z=Cast<AHollow>(H.GetActor());if(!Z)break;
  {
   static const float Damage[]={58,18,34,ShotHarm,52,31};
   const float Far=Tool==3?FMath::GetMappedRangeValueClamped(FVector2f(600,1800),FVector2f(1,.2f),H.Distance):Tool==2?FMath::GetMappedRangeValueClamped(FVector2f(2500,5000),FVector2f(1,.65f),H.Distance):1;
   if(Z->Health>0){
    bool Head=false;if(Ranged&&!ConnectedShot){Hits++;ConnectedShot=true;}
    Z->Bane=this;Z->Shot(H,Direction,Tool,Damage[Tool]*(Tool==2&&Modded(2)?.8f:1.f)*SidearmPower(this)*Far*Force*Power,Head,H.Distance);if(Tool==3&&Modded(3))Ignite(S,Z,this);if(!Ranged)Head=false;Touch(Z,Head);Felled+=Z->Health<=0;
    if(Head&&!HeadshotShot){Headshots++;HeadshotShot=true;}Seen.Surface=uint8(Head?ESurface::Head:ESurface::Flesh);
    int Earn=(Head?40:10)*(S->Bonus>0?2:1);Personal+=Earn;S->Points+=Earn;
    // Shotgun pellets land together, so only the first one pays for the hit.
    if(Marks.Num()==1||Z->Health<=0)this->Earn(10,true);
    if(Z->Health<=0){Tale.Fell(Z,Head,H.Distance);Credit(Z,Head);}
   }else Seen.Surface=uint8(ESurface::Flesh);
   if(Tool==4){
    const auto Burn=[&](AHollow* O,float Harm){if(O->Health<=0)return;O->Bane=this;O->Hit(FMath::RoundToInt(Harm*Power),Direction);Touch(O,false);if(O->Health<=0){Tale.Fell(O,false,0);Credit(O,false);}};
    TArray<AHollow*> Near;for(TActorIterator<AHollow> It(GetWorld());It;++It)if(*It!=Z&&It->Health>0&&FVector::Dist(It->GetActorLocation(),H.ImpactPoint)<260)Near.Add(*It);for(auto O:Near)Burn(O,26);
    if(Modded(4)){TArray<FShotMark> Jumps;for(auto O:ArcFrom(S,Z)){Jumps.AddDefaulted_GetRef().Point=O->Chest();Burn(O,34);}if(Jumps.Num())S->Volley(nullptr,H.ImpactPoint,9,Jumps);}
   }
  }
  if(Z->Heavy()&&!Core)break;Through.AddIgnoredActor(Z);if(!Core)Force*=Passing[Tool];
  }
  Collaterals+=Felled>1;Tale.Line=FMath::Max(Tale.Line,Felled);
 }
 if(Ranged&&Touched.Num())NightShot(this,S,Touched[0].Z);
 if(Touched.Num()||Nicked){
  int32 Heads=0;for(const auto& T:Touched)Heads+=T.Head;
  const int32 Gained=10*(Touched.Num()-Heads)+30*Heads+50*Collaterals;XP+=Gained;Award(Gained,uint8(Heads),uint8(Collaterals));if(Touched.Num())FeatShot(this,Tale,Tool,Ranged&&Clip==0);
 }
 if(Ranged||Tool==0)S->Volley(this,Start,uint8(Tool),Marks);
}
#include "UpgradeTest.inl"
namespace Night {
static const TCHAR* EffectNames[]={TEXT("Bloom"),TEXT("Depth of field"),TEXT("Motion blur"),TEXT("Color grading"),TEXT("Sensor noise"),TEXT("Camera lens")};
static void Options(ARunner* P,bool Save){
 auto Field=P->GetWorld()->GetGameState<AField>();
 if(Save){
  if(Field&&Field->District<0&&P->HasAuthority()&&!SavePlayerProfile(P->LocalDisplayName,true,P->Endless,Field->Difficulty))P->Status=TEXT("Could not save match preferences.");
  if(!P->GraphicsMemoryReduced)GConfig->SetInt(TEXT("NightShift"),TEXT("GraphicsPreset"),P->GraphicsPreset,GGameUserSettingsIni);
  GConfig->SetInt(TEXT("NightShift"),TEXT("PostEffects"),P->PostEffects,GGameUserSettingsIni);
  GConfig->SetBool(TEXT("NightShift"),TEXT("ShowFPS"),P->ShowFPS,GGameUserSettingsIni);
  GConfig->SetBool(TEXT("NightShift"),TEXT("FullMotion"),P->FullMotion,GGameUserSettingsIni);
  GConfig->SetInt(TEXT("NightShift"),TEXT("LookVersion"),15,GGameUserSettingsIni);
  GConfig->SetInt(TEXT("NightShift"),TEXT("Rain"),P->RainLevel,GGameUserSettingsIni);GConfig->SetInt(TEXT("NightShift"),TEXT("RainScale"),1,GGameUserSettingsIni);GConfig->SetInt(TEXT("NightShift"),TEXT("Music"),P->MusicLevel,GGameUserSettingsIni);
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
   if(GDynamicRHI&&GRHISupportsRayTracing&&P->GraphicsPreset==1){FRHIMemoryStats Memory;RHIGetMemoryStats(Memory);if(Memory.BudgetLocal>6ull*1024*1024*1024)P->GraphicsPreset=2;}
  }
  GConfig->GetBool(TEXT("NightShift"),TEXT("ShowFPS"),P->ShowFPS,GGameUserSettingsIni);
  GConfig->GetInt(TEXT("NightShift"),TEXT("Music"),P->MusicLevel,GGameUserSettingsIni);P->MusicLevel=FMath::Clamp(P->MusicLevel,0,100);
  // Weather used to be at its normal level at 15 and more than three times that at 50. Older settings move to the new scale once, never above normal.
  int32 RainScale=0;GConfig->GetInt(TEXT("NightShift"),TEXT("RainScale"),RainScale,GGameUserSettingsIni);if(GConfig->GetInt(TEXT("NightShift"),TEXT("Rain"),P->RainLevel,GGameUserSettingsIni)&&RainScale<1)P->RainLevel=FMath::Min(50,P->RainLevel*10/3);P->RainLevel=FMath::Clamp(P->RainLevel,0,100);
  GConfig->GetInt(TEXT("NightShift"),TEXT("Look"),P->Sensitivity,GGameUserSettingsIni);
  GConfig->GetInt(TEXT("NightShift"),TEXT("Aim"),P->AimPercent,GGameUserSettingsIni);
  GConfig->GetBool(TEXT("NightShift"),TEXT("Invert"),P->Invert,GGameUserSettingsIni);
 }
 P->Sensitivity=FMath::Clamp(P->Sensitivity,25,1000);
 P->AimPercent=FMath::Clamp(P->AimPercent,15,150);
}
}

#include "Looks.inl"
float ARunner::ViewFov(float Raised) const{
 // Aiming magnifies by the same amount whatever the setting, so a wide view stays wide down the sights.
 const float Hip=FMath::Tan(FMath::DegreesToRadians(Lit::Prefs().Fov*.5f))*(LensWarp>0?1.f:.809f);
 return 2*FMath::RadiansToDegrees(FMath::Atan(Hip*FMath::Lerp(1.f,.5676f,Raised)));
}
// What the gun and hands get on Rockledge. The lamps, the sky and the lightning of the town already fall on them like on anything else,
// so a second helping turned the stock pale and blue against the wet, sodium-lit street, and with the flashlight on it was worse.
// The two lights only add a lit side, from where most of the real light comes, and a thin edge across from it. The rest stays in the shade.
static struct FTownHands {FVector From=FVector(-.3,-.5,.8),To=From;float Key=0,Goal=0,Wet=-1,Worn=0,Shine=.3f;FLinearColor Hue=FLinearColor::White,Aim=Hue;bool Riding=false;TWeakObjectPtr<USkeletalMeshComponent> By;} TownHands;
// Rain darkens cloth and leather and gives them a shine. The guns keep what their finish gave them.
static void SoakHands(USkeletalMeshComponent* Arms,float Wet){
 auto& H=TownHands;if(!Arms||(H.By==Arms&&FMath::Abs(H.Worn-Wet)<.02f))return;const bool Dry=Wet<=0&&H.By!=Arms;H.By=Arms;H.Worn=Wet;if(Dry)return; // new, and never got wet
 for(int32 i=0;i<Arms->GetNumMaterials();i++){
  const auto Skin=Arms->GetMaterial(i);if(!Skin)continue;const auto Mine=Cast<UMaterialInstanceDynamic>(Skin);if((Mine&&Mine->Parent?Mine->Parent.Get():Skin)->GetName()!=TEXT("M_Gloves"))continue;
  if(auto M=Arms->CreateDynamicMaterialInstance(i)){M->SetScalarParameterValue(TEXT("Tone"),FMath::Lerp(1.f,.8f,Wet));M->SetScalarParameterValue(TEXT("Gloss"),FMath::Lerp(1.f,.75f,Wet));}}
 SoakSleeves(Arms,Wet);
}
void ARunner::LightHands(float D){
 if(HandGlow.Num()<2||!HandGlow[0]||!HandGlow[1])return;const auto S=GetWorld()->GetGameState<AField>();if(!S)return;
 // An infected at arm's length stands in the brightest part of the beam and would turn into a white shape: the beam eases off, so its face still reads.
 if(Lamp->IsVisible()){static float BeamNear=1;float Want=1;const FVector From=Eye->GetComponentLocation(),Way=Eye->GetForwardVector();for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Health>0){const FVector To=Z->GetActorLocation()+FVector(0,0,30)-From;const double Far=To.Size();if(Far<260&&(To|Way)>Far*.8)Want=FMath::Min(Want,FMath::Clamp(float(FMath::Square(Far/260)),.16f,1.f));}
  BeamNear=FMath::FInterpTo(BeamNear,Want,D,9);Lamp->SetIntensity(15000*BeamNear);}
 if((HandPoll-=D)<=0){
  HandPoll=.2f;const FVector At=Eye->GetComponentLocation()+Eye->GetForwardVector()*30-FVector(0,0,12);
  // The carriage lamps hang an arm's length away and would bleach the gun, so aboard only the two lights made for it reach it. A gun just drawn follows here too.
  const bool Riding=TownHands.Riding=S->Train&&S->Train->Inside(GetActorLocation(),20);TArray<USceneComponent*> Held;View->GetChildrenComponents(true,Held);
  for(auto M:Held)if(auto P=Cast<UPrimitiveComponent>(M);P&&P->bOnlyOwnerSee)P->SetLightingChannels(!Riding,true,false);
  if(--HandSurvey<=0){
   HandSurvey=6;NearLamps.Reset();TInlineComponentArray<UPointLightComponent*> All(S);
   if(S->Train){TInlineComponentArray<UPointLightComponent*> Aboard(S->Train.Get());All.Append(Aboard);} // the carriage brings its own lamps
   for(auto L:All)if(FVector::DistSquared(L->GetComponentLocation(),At)<FMath::Square(FMath::Min(double(L->AttenuationRadius)+300,3600.)))NearLamps.Add(L);
  }
  // What each lamp sends here, in the units of the light on the gun.
  struct FGot {float E;UPointLightComponent* L;};TArray<FGot,TInlineAllocator<32>> Got;const float Unit=HandGlow[0]->ComputeLightBrightness()/FMath::Max(.01f,HandGlow[0]->Intensity);
  for(auto& W:NearLamps)if(auto L=W.Get())if(L->IsVisible()&&L->Intensity>0&&!L->ComponentHasTag(TEXT("Hand"))){
   const FVector Way=At-L->GetComponentLocation();const double Far=Way.Size(),Edge=1-FMath::Pow(Far/FMath::Max(1.f,L->AttenuationRadius),4.);if(Edge<=0)continue;
   if(const auto Cone=Cast<USpotLightComponent>(L))if(FVector::DotProduct(Way.GetSafeNormal(),L->GetForwardVector())<FMath::Cos(FMath::DegreesToRadians(Cone->OuterConeAngle)))continue;
   // The same lamps from so close would drown everything else in the sum.
   static const float Aboard=Tune(TEXT("HandTrain="),.18f);
   Got.Add({float(L->ComputeLightBrightness()/Unit*Edge*Edge/FMath::Max(Far*Far,6400.))*(L->GetOwner()==S->Train.Get()?Aboard:1.f),L});}
  Got.Sort([](const FGot& A,const FGot& B){return A.E>B.E;});
  float Sum=0;FLinearColor Hue(0,0,0);FVector Way(0,0,0);
  for(int32 i=0;i<FMath::Min(6,Got.Num());i++){
   const FVector To=Got[i].L->GetComponentLocation();const float Seen=GetWorld()->LineTraceTestByObjectType(At,To+(At-To).GetSafeNormal()*30,FCollisionObjectQueryParams(ECC_WorldStatic))?.1f:1.f;
   const float E=Got[i].E*Seen;Sum+=E;Hue+=Got[i].L->GetLightColor()*E;Way+=(To-At).GetSafeNormal()*E*3969;}
  // Without a lamp there is only what the sky gives: a lot of it over snow and fire, next to nothing under a storm, less again under a roof.
  float Sky=0;FLinearColor SkyHue(0,0,0);
  if(const auto A=S->Air.Get()){const float Open=A->Below?0.f:1-.85f*A->Cover;
   const auto Add=[&](const TWeakObjectPtr<UDirectionalLightComponent>& W,float Power){if(const auto L=W.Get()){const float E=Power*Open;Sky+=E;SkyHue+=L->GetLightColor()*E;Way-=L->GetForwardVector()*E*248;}};Add(A->Moon,A->MoonPower);Add(A->Scatter,A->ScatterPower);}
  // A lit flashlight comes back off whatever is in front of it, so a wall close by shows more of the gun than an open street.
  float Beam=0;if(Lamp->IsVisible()){FHitResult H;const FVector From=Eye->GetComponentLocation();const double Far=GetWorld()->LineTraceSingleByObjectType(H,From,From+Eye->GetForwardVector()*2400,FCollisionObjectQueryParams(ECC_WorldStatic))?H.Distance:2400;Beam=22+90/(1+FMath::Square(float(Far)/320));}
  // The rim is what is left when nothing shines at all: enough to find the edge of the gun, and darker than anything around it.
  // Snow throws the moonlight back up from below, so on Skybreak the sky counts for more.
  static const float Rim=Tune(TEXT("HandRim="),30),Share_=Tune(TEXT("HandSky="),68),Snow_=Tune(TEXT("HandSnow="),2);const float SkyShare=Share_*(S->District==3?Snow_:1.f);
  // Street lamps far off add up, and a pale stock then outshines the wet street around it: weak light counts for less, a lamp close by almost in full.
  static const float Knee=Tune(TEXT("HandKnee="),70);
  const float Room=Sum*3969*.55f,Lamps=Room*Room/FMath::Max(1.f,Room+Knee),Dark=Rim+Sky*SkyShare+Beam;
  // Right under a tube, as on the train, bare steel would turn white: above half of it the light levels off towards this.
  static const float Top_=Tune(TEXT("HandTop="),240);const float Half_=Top_*.5f,All=Dark+Lamps;HandWant=FMath::Min(HandMost,All<=Half_?All:Half_+Half_*(1-FMath::Exp(-(All-Half_)/Half_)));
  static const bool Told=FParse::Param(FCommandLine::Get(),TEXT("HandLog"));if(Told)UE_LOG(LogTemp,Display,TEXT("HANDS room %.0f lamps %.0f sky %.0f beam %.0f want %.0f of %.0f"),Room,Lamps,Sky*SkyShare,Beam,HandWant,HandMost);
  // Under a roof, or in the storm where no moon gets through, only the lamps count. Elsewhere it has to be darker still.
  Murk=Room<(S->District==4||Rainy(S->District)||Indoors()?16.f:2.5f);
  FLinearColor Night_(.62f,.72f,1.f);if(const float Top=FMath::Max3(SkyHue.R,SkyHue.G,SkyHue.B);Top>0)Night_=FMath::Lerp(Night_,SkyHue/Top,.7f*Sky*SkyShare/Dark);
  if(Beam>0)Night_=FMath::Lerp(Night_,FLinearColor(1,.95f,.86f),Beam/Dark);
  const float Most=FMath::Max3(Hue.R,Hue.G,Hue.B);HandFill=Lamps/(Lamps+Dark);HandAim=FMath::Lerp(Night_,Most>0?Hue/Most:Night_,.8f*HandFill);
  if(HandNow<=0){HandNow=HandWant;HandHue=HandAim;}
  if(Rainy(S->District)){
   // Everything in the units of the light on the gun: a lux of sky is 248 of it. Half of what is there, and never less than it takes to find the gun in the dark.
   static const float Least=Tune(TEXT("TownLeast="),30),Part_=Tune(TEXT("TownPart="),.5f),Cap=Tune(TEXT("TownTop="),130);auto& H=TownHands;const float Real=Room/.55f+Sky*248,Lit=Least+Part_*Real+.3f*Beam;H.Goal=Cap*(1-FMath::Exp(-Lit/Cap));
   const FLinearColor Mix=(Hue*3969+SkyHue*248)*Part_+FLinearColor(.66f,.8f,1)*(Least*.2f)+FLinearColor(1,.95f,.86f)*(.3f*Beam);H.Aim=Mix/FMath::Max(.001f,FMath::Max3(Mix.R,Mix.G,Mix.B));
   H.To=(Way+FVector(0,0,.3*Real+4)-Eye->GetRightVector()*4).GetSafeNormal();if(H.Key<=0){H.Key=H.Goal;H.From=H.To;H.Hue=H.Aim;}
  }
 }
 Gloom=FMath::FInterpConstantTo(Gloom,Murk?1.f:0.f,D,Murk?.7f:2.f);const float K=1-FMath::Exp(-5*D);HandNow+=(HandWant-HandNow)*K;HandHue=FMath::Lerp(HandHue,HandAim,K);
 // In the dark the light in front, low on the far side, does more of the work: it draws an edge and leaves the faces black. Lightning is not smoothed.
 const float Edge=1-HandFill,Bolt=S->Air&&Rainy(S->District)?S->Air->LitWas*(S->Air->Below?0.f:1-.7f*S->Air->Cover):0;const FLinearColor Now_=FMath::Lerp(HandHue,FLinearColor(.72f,.84f,1),FMath::Min(1.f,Bolt*1.5f));const float All_=FMath::Min(HandMost,HandNow+Bolt*170);
 HandGlow[0]->SetIntensity(All_*(1-.35f*Edge));HandGlow[1]->SetIntensity(All_*(.4f+.35f*Edge));HandGlow[0]->SetLightColor(Now_);HandGlow[1]->SetLightColor(FMath::Lerp(Now_,FLinearColor(1,.72f,.45f),.35f*HandFill));
 if(WeaponFill)WeaponFill->SetIntensity(FMath::Clamp(HandNow*.6f,8.f,170.f)); // it reaches the street as well, so it stays as it was
 SoakHands(Arms,Rainy(S->District)?FMath::Max(0.f,TownHands.Wet):0); // every frame, or a gun just drawn would be dry for a moment
 const bool Town=Rainy(S->District)&&!TownHands.Riding;
 if(!Town){for(auto& L:HandGlow)L->SetSpecularScale(1);HandGlow[0]->SetRelativeLocation(FVector(-6,-34,34));HandGlow[1]->SetRelativeLocation(FVector(52,44,22));return;}
 auto& H=TownHands;const bool Rained=S->Air&&S->Air->Falling.IsValid()&&S->Air->Falling->IsVisible();const float Soak=Rained?1.f:.45f;H.Wet=H.Wet<0?Soak:FMath::FInterpConstantTo(H.Wet,Soak,D,Rained?.4f:.03f); // soaked in two seconds, damp for a while
 // It turns and changes over a third of a second, so passing a lamp is a slow swing and never a jump.
 const float J=1-FMath::Exp(-3*D);H.Key+=(H.Goal-H.Key)*J;H.From=FMath::Lerp(H.From,H.To,J);H.Hue=FMath::Lerp(H.Hue,H.Aim,J);
 // A glint needs a lamp to come from: without one near, steel only shows an edge.
 H.Shine+=(FMath::Lerp(.25f,.7f,HandFill)-H.Shine)*J;if(FMath::Abs(HandGlow[0]->SpecularScale-H.Shine)>.02f){HandGlow[0]->SetSpecularScale(H.Shine);HandGlow[1]->SetSpecularScale(H.Shine*.7f);} // every change builds the light anew
 // Never from below or from ahead: a lamp in front lights the far side of the gun by itself, and the near side has to be found in the dark.
 FVector From=Eye->GetComponentTransform().InverseTransformVectorNoScale(H.From).GetSafeNormal();From.Z=FMath::Max(From.Z,.3);From.X=FMath::Min(From.X,0.);From.Normalize();const FVector Grip(36,5,-11);
 HandGlow[0]->SetRelativeLocation(Grip+From*64);HandGlow[1]->SetRelativeLocation(Grip+FVector(30,-46*FMath::Clamp(From.Y*2.5,-1.,1.),26));
 const FLinearColor Key_=FMath::Lerp(H.Hue,FLinearColor(.72f,.84f,1),FMath::Min(1.f,Bolt*1.5f));const float Now=H.Key+Bolt*60;HandGlow[0]->SetIntensity(Now);HandGlow[0]->SetLightColor(Key_);
 HandGlow[1]->SetIntensity(Now);HandGlow[1]->SetLightColor(FMath::Lerp(Key_,FLinearColor(.6f,.76f,1),.2f));
}
// He holds the gun, lets go of it with one hand, and that hand goes for the pocket as the gun sinks away.
// The match may be paused, so nothing here waits for the world's own clock.
void ARunner::FetchTablet(float D){
 const auto Part_=[](float X,float A,float B){X=FMath::Clamp((X-A)/(B-A),0.f,1.f);return X*X*(3-2*X);};
 if(Fetch==0){
  FetchAt=View->GetRelativeTransform();FetchArm.Reset();
  if(Arms&&Arms->GetSkeletalMeshAsset()){
   Ghost=NewObject<UPoseableMeshComponent>(this);Ghost->SetupAttachment(View);Ghost->SetRelativeTransform(Arms->GetRelativeTransform());Ghost->SetSkinnedAssetAndUpdate(Arms->GetSkeletalMeshAsset());Ghost->SetCollisionEnabled(ECollisionEnabled::NoCollision);Ghost->SetBoundsScale(4);Ghost->SetCastShadow(Arms->CastShadow);Ghost->SetLightingChannels(true,true,false);
   for(int32 i=0;i<Arms->GetNumMaterials();i++)Ghost->SetMaterial(i,Arms->GetMaterial(i));
   Ghost->RegisterComponent();Ghost->CopyPoseFromSkeletalComponent(Arms);WearSleeves(this,Ghost,GunLook());
   if(Tool==3)Ghost->SetBoneScaleByName(TEXT("slug"),FVector(.001),EBoneSpaces::ComponentSpace);if(StockAway)Ghost->SetBoneScaleByName(TEXT("stock"),FVector(.001),EBoneSpaces::ComponentSpace);
   Ghost->RefreshBoneTransforms();
   // The skeleton is flat, so the arm is every bone on the left hand's side.
   FVector Left=FVector::ZeroVector,Right=FVector::ZeroVector;TArray<FName> Names;Ghost->GetBoneNames(Names);
   for(FName N:Names){const FString T=N.ToString();if(T.StartsWith(TEXT("L_wrist")))Left=Ghost->GetBoneLocationByName(N,EBoneSpaces::ComponentSpace);if(T.StartsWith(TEXT("R_wrist")))Right=Ghost->GetBoneLocationByName(N,EBoneSpaces::ComponentSpace);}
   for(FName N:Names){const FString T=N.ToString();const FTransform At=Ghost->GetBoneTransformByName(N,EBoneSpaces::ComponentSpace);if(T.StartsWith(TEXT("L_"))||(T.StartsWith(TEXT("Joint"))&&FVector::DistSquared(At.GetLocation(),Left)<FVector::DistSquared(At.GetLocation(),Right)))FetchArm.Add({N,At});}
   Arms->SetVisibility(false,true);
  }
 }
 const float Was=Fetch;Fetch+=FMath::Clamp(D,.0001f,.05f);
 if(Was<.1f&&Fetch>=.1f)if(auto F=AGunFX::Get(this))F->Cue(TEXT("Pocket"),1.1f);
 if(Fetch>=.62f){if(View->GetVisibleFlag())View->SetVisibility(false,true);if(Ghost){DropSleeves(Ghost);Ghost->DestroyComponent();Ghost=nullptr;}return;}
 const float Give=Part_(Fetch,0,.2f),Sink=Part_(Fetch,.2f,.62f);
 View->SetRelativeLocation(FetchAt.GetLocation()+FVector(-1.2f*Give-3*Sink,1.1f*Give+2.5f*Sink,-.9f*Give-19*Sink));
 View->SetRelativeRotation(FetchAt.GetRotation()*FRotator(-3*Give-20*Sink,3*Give-6*Sink,9*Give+8*Sink).Quaternion());
 if(Ghost){
  const FVector Move=FVector(1,-3,2.4f)*Part_(Fetch,.02f,.15f)+FVector(-36,-9,-44)*Part_(Fetch,.13f,.48f);
  for(auto& B:FetchArm){FTransform T=B.Value;T.AddToTranslation(Move);Ghost->SetBoneTransformByName(B.Key,T,EBoneSpaces::ComponentSpace);}
  Ghost->RefreshBoneTransforms();
 }
}
void ARunner::FetchEnd(){
 Fetch=-1;if(Ghost){DropSleeves(Ghost);Ghost->DestroyComponent();Ghost=nullptr;}if(Arms)Arms->SetVisibility(View->GetVisibleFlag(),true);
}
// Two who have come to stand in one another move apart a little. Whoever walks is left alone.
static void StepApart(ARunner* P){
 if(!P->IsLocallyControlled()||P->Life<=0)return;const auto M=P->GetCharacterMovement();if(!M->IsMovingOnGround()||!M->GetCurrentAcceleration().IsNearlyZero(1)||P->GetVelocity().SizeSquared2D()>900)return;
 const auto S=P->GetWorld()->GetGameState<AField>();if(S&&S->Tale&&S->Tale->Paused())return; // scenes put people where they belong
 for(TActorIterator<ACharacter> O(P->GetWorld());O;++O){if(*O==P)continue;const FVector Off=P->GetActorLocation()-O->GetActorLocation();if(Off.SizeSquared2D()>FMath::Square(46.)||FMath::Abs(Off.Z)>120)continue;
  P->AddMovementInput(Off.SizeSquared2D()<1?P->GetActorRightVector():Off.GetSafeNormal2D(),.3f);return;}
}
void ARunner::Tick(float Dt){
 StepApart(this);Super::Tick(Dt);ShowHeat(Dt);CareerStep(Dt);if(Shaken>0){Shaken-=Dt;ApplyGait(GaitMode);if(Shaken>0)GetCharacterMovement()->MaxWalkSpeed*=.55f;}
 SlideStep(Dt);SmokeStep(Dt);Embody(Dt);
 const bool Frozen=GetWorld()->IsPaused(); // a solo pause: only the menus and this survivor still tick
 // Both sides follow the perk by themselves, so buying or losing it never needs a message.
 if(!FMath::IsNearlyEqual(GetCharacterMovement()->MaxWalkSpeedCrouched,205*Quick(this)*Winded(this)))ApplyGait(GaitMode);
 if(HasAuthority()&&!Frozen){
  Cool-=Dt;
  StepReload(Dt);HeatStep(Dt);if(Bot&&Controller)FaceRotation(Controller->GetControlRotation(),Dt);
  if(GaitMode==1&&GetVelocity().SizeSquared2D()>300000&&(Steps-=Dt)<=0){Steps=.5f;if(auto Night=GetWorld()->GetGameState<AField>())Night->Noise(GetActorLocation(),620);}
 }
 auto PC=Cast<APlayerController>(Controller);if(!PC||!PC->IsLocalController())return;if(auto Move=Legs())Move->Ask=false; // a menu that opens lets go of the key
 auto S=GetWorld()->GetGameState<AField>();if(!S)return;
 if(!PendingDirectory.IsEmpty()&&Dir.IsEmpty()){Dir=PendingDirectory;PendingDirectory.Reset();Relay=PendingHandle;Travelled=true;Joining=false;Status=TEXT("Co-op");if(GetNetMode()==NM_Standalone){StopRoom();Travelled=false;Status=TEXT("The room could not be reached. Ask your friend for a new invite.");}}
 Lit::RoomWatch();if(GetNetMode()==NM_Standalone)if(const FString Said=Lit::RoomSaid();!Said.IsEmpty())if(const auto L=ULobbyLink::Get(this);!L||!L->Travelled)Status=Said; // a public lobby has its own words below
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
 if(!OptionsReady){Options(this,false);OptionsReady=true;PreviewChoice=Lit::ChoiceOf(Lit::Prefs().Map);}
 // The menus see the keyboard first. A key that closes a list or a dialog goes no further.
 auto UI=ULitUI::Get(this);const bool Busy=UI&&UI->Modal();if(UI)UI->Frame(this,S,Dt);
 const bool Enter=Press(EKeys::Enter)&&!(UI&&UI->Steering());
 if(S->District>=0&&!BlackwoodPresentation){
  BlackwoodPresentation=true;
  if(WeaponFill){WeaponFill->SetIntensity(170);WeaponFill->SetSourceRadius(34);}
  // Two soft lights that only touch what is in your hands, so the gun and gloves read at night and the street stays dark.
  // How bright they are follows the lamps nearby (LightHands); this is the most they ever give.
  float Glow=420;FParse::Value(FCommandLine::Get(),TEXT("GunGlow="),Glow);HandMost=Glow;HandGlow.Reset();
  const auto Only=[&](FVector At,FColor Tint,float Power){auto L=Bulb(Eye,At,Tint,220,Power);L->SetLightingChannels(false,true,false);L->SetSourceRadius(9);L->SetVolumetricScatteringIntensity(0);L->SetIndirectLightingIntensity(0);HandGlow.Add(L);};
  Only(FVector(-6,-34,34),FColor(206,220,255),Glow);Only(FVector(52,44,22),FColor(255,214,170),Glow*.4f);
  // Weapon-mounted light, already on when the night starts.
  Lamp->SetIntensity(15000);
  Lamp->SetAttenuationRadius(4600);Lamp->SetOuterConeAngle(35);Lamp->SetInnerConeAngle(30);
  Lamp->SetLightColor(FLinearColor(1,.955,.87));
  Lamp->SetVolumetricScatteringIntensity(1.f);
  Lamp->SetSourceRadius(3.5f);
  ContactShadow(Lamp,10);
  // No light function: ray tracing never drew it, and on Low and High it took most of the beam away.
  if(FParse::Param(FCommandLine::Get(),TEXT("Lamp"))){Lamp->SetVisibility(true);Use(62,GetControlRotation());} // the night starts with it off
  int32 PreviewPreset=GraphicsPreset;
  if(FParse::Value(FCommandLine::Get(),TEXT("BlackwoodPreset="),PreviewPreset))GraphicsPreset=FMath::Clamp(PreviewPreset,0,3);
  FParse::Value(FCommandLine::Get(),TEXT("PostEffects="),PostEffects);
  ApplyPresentation();
 }
 if(BlackwoodPresentation&&GraphicsPreset>0&&GDynamicRHI&&(GraphicsMemoryPoll-=Dt)<=0){
  GraphicsMemoryPoll=2.f;
  const FRHIMemoryStats Memory=CardMemory();
  // Leave headroom for new shadow, fog, and ray tracing resources as the horde grows.
  if(Memory.BudgetLocal>0&&Memory.AvailableLocal<384ull*1024*1024){
   GraphicsPreset--;
   GraphicsMemoryReduced=true;
   GraphicsMemoryPoll=8.f;
   ApplyPresentation();
   UE_LOG(LogTemp,Warning,TEXT("BLACKWOOD graphics memory fallback: %llu MB available of %llu MB, preset %d"),Memory.AvailableLocal/(1024*1024),Memory.BudgetLocal/(1024*1024),GraphicsPreset);
  }
 }
 if(BlackwoodPresentation)StepLook(this,Dt);
 if(BlackwoodPresentation)LightHands(Dt);
 if(BlackwoodPresentation&&(AcousticPoll-=Dt)<=0){
  AcousticPoll=.24f;
  const int32 NextRoom=HearRoom();
  if(AcousticRoom!=NextRoom){
   AcousticRoom=NextRoom;
   if(!AcousticRoom)UGameplayStatics::DeactivateReverbEffect(this,TEXT("BlackwoodInterior"));
   else{
    RoomReverb=NewObject<UReverbEffect>(this);
    // 1 timber room, 2 plaster or tile room, 3 hall, 4 tunnel, 5 steel box, 6 cave or silo
    struct FRoom {float Decay,High,Density,Diffusion,Early,Gain,Wet;};
    static const FRoom Rooms[]={{},{.55f,.5f,.8f,.8f,.18f,.40f,.40f},{.95f,.8f,.8f,.75f,.24f,.42f,.42f},{2.6f,.62f,.9f,.95f,.12f,.44f,.52f},{1.9f,.72f,.55f,.45f,.40f,.50f,.60f},{.7f,.95f,.35f,.3f,.55f,.46f,.50f},{3.8f,.45f,1.f,1.f,.10f,.50f,.62f}};
    const FRoom& Q=Rooms[AcousticRoom];RoomReverb->DecayTime=Q.Decay;RoomReverb->GainHF=Q.High;RoomReverb->Density=Q.Density;RoomReverb->Diffusion=Q.Diffusion;RoomReverb->ReflectionsGain=Q.Early;RoomReverb->Gain=Q.Gain;
    UGameplayStatics::ActivateReverbEffect(this,RoomReverb,TEXT("BlackwoodInterior"),1,Q.Wet,.35f);
   }
  }
 }
 FrameSeconds=FMath::FInterpTo(FrameSeconds,Dt,Dt,3);
 // Alone, the whole match stops while the tablet is out: infected, waves, timers and weather.
 if(GetNetMode()==NM_Standalone&&S->District>=0){
  const bool Stop=S->Phase<3&&((UI&&(UI->Settling()||(UI->Toss>=0&&UI->Toss<ULitUI::Smash)))||Menu==2||Menu==4||Menu==5||Menu==7||Menu==8||Menu==11||Menu==12||Menu==14);
  if(Stop!=Frozen){SetTickableWhenPaused(true);UGameplayStatics::SetGamePaused(this,Stop);UE_LOG(LogTemp,Display,TEXT("PAUSE %s at %.2f"),GetWorld()->IsPaused()?TEXT("on"):TEXT("off"),GetWorld()->GetTimeSeconds());}
 }
 // The fist goes through the screen as the match starts again; a moment later the wreck lands somewhere.
 if(UI&&UI->Toss>=0)if(auto F=AGunFX::Get(this)){
  const float Now_=UI->Toss,Was=Now_-FMath::Min(Dt,.05f);
  if(Now_>=ULitUI::Smash&&Was<ULitUI::Smash){F->Cue(TEXT("HitGlass0"),1.3f,.92f);F->Cue(TEXT("HitMetal0"),.7f,.7f);Trauma=FMath::Min(1.f,Trauma+.3f);}
  if(Now_>=ULitUI::LetGo&&Was<ULitUI::LetGo&&S->District>=0){ // from here on the wreck is a real thing in the street
   const FVector From=Eye->GetComponentLocation(),Out=Eye->GetForwardVector(),Side=Eye->GetRightVector(),Up=Eye->GetUpVector();FVector At=From+Out*62-Side*5+Up*3;
   FHitResult H;if(GetWorld()->LineTraceSingleByObjectType(H,From,At+Out*14,FCollisionObjectQueryParams(ECC_WorldStatic)))At=From+Out*FMath::Max(8.f,H.Distance-16);
   S->Fling(At,FQuat(Out,-.9f)*FRotationMatrix::MakeFromZX(-Out,Side).ToQuat(),Out*600-Side*110+FVector(0,0,190)+GetVelocity());F->Cue(TEXT("Draw"),.6f,1.3f);
  }
 }
 // Both hands are on the tablet.
 if(S->District>=0&&Life>0&&(Menu==2||Menu==4||Menu==5||Menu==7||Menu==8||Menu==11||Menu==12||Menu==14)){
  if(Fetch<0)CoughDrop(this);if(Fetch<0)Fetch=Lit::Calm()||!View->GetVisibleFlag()?9.f:0.f;
  if(Fetch<9)FetchTablet(Dt);else if(View->GetVisibleFlag())View->SetVisibility(false,true);
  // The setting shows at once, behind the tablet, and the sights come down.
  Zoom=FMath::FInterpTo(Zoom,0,Dt,9);Eye->SetFieldOfView(ViewFov(Zoom));if(GetWorld()->IsPaused()&&PC->PlayerCameraManager)PC->PlayerCameraManager->UpdateCamera(Dt);
 }else if(Fetch>=0)FetchEnd();
 FeatStep(Frozen?0:Dt);Lit::NightStep(this,S,Frozen?0:Dt);{static const bool Pair=FParse::Param(FCommandLine::Get(),TEXT("NightPair"));if(Pair&&Ours()&&S->District>=0)NightPair(this,S,Dt);}if(Ours()&&!Hosting())Lit::StatStep(this,S,Frozen?0:Dt);if(FParse::Param(FCommandLine::Get(),TEXT("FeatTest"))&&HasAuthority()&&GetNetMode()==NM_Standalone&&S->District>=0&&GetWorld()->GetTimeSeconds()>3)FeatTest(this,S);if(FParse::Param(FCommandLine::Get(),TEXT("UpgradeTest"))&&HasAuthority()&&S->District>=0&&!Frozen&&GetWorld()->GetTimeSeconds()>3)UpgradeTest(this,S,Dt);if(FParse::Param(FCommandLine::Get(),TEXT("TestNew"))&&Ours()&&S->District>=0)CoopTest(this,S,Dt);
 if(FParse::Param(FCommandLine::Get(),TEXT("SpecialTest"))&&HasAuthority()&&Ours()&&S->District>=0&&S->TownNav.IsValid()&&GetWorld()->GetTimeSeconds()>3)S->SpecialTest(this,Dt);
 if(S->District>=0&&UI)Sheet().Step(S,FeetOf(this),Frozen||GetCharacterMovement()->IsMovingOnGround(),Dt);
 bool Visible=S->District<0||Menu!=0||S->Phase>=3;
 if(!MouseReady||PC->bShowMouseCursor!=Visible){
  MouseReady=true;PC->bShowMouseCursor=Visible;
  if(Visible){
   FInputModeGameAndUI Mode;
   Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
   Mode.SetHideCursorDuringCapture(false);PC->SetInputMode(Mode);
  }else{
   PC->SetInputMode(FInputModeGameOnly());
   WaitRelease=true;return;
  }
 }
 if(NameEditor.IsValid()){ // only test steps get past the name box
  if(auto Link=ULobbyLink::Get(this))if(const FString Cue=Link->NextCue();!Cue.IsEmpty()){FString Verb,Value;if(!Cue.Split(TEXT(" "),&Verb,&Value))Verb=Cue;if(!UI||!UI->Script(Verb,Value))PC->ConsoleCommand(Cue);}
  return;
 }
 int Click=UI?UI->TakeClick():0;if(Click)UE_LOG(LogTemp,Display,TEXT("MENU action %d"),Click);
 if(auto Link=ULobbyLink::Get(this))if(const FString Cue=SoakKeys(this,S,Link->NextCue());!Cue.IsEmpty()){
  FString Verb,Value;if(!Cue.Split(TEXT(" "),&Verb,&Value))Verb=Cue;const int32 Number=FCString::Atoi(*Value);
  if(Lit::RewardCue(this,Verb,Value));else if(Verb==TEXT("feat"))Lit::GrantFeat(Value);else if(Verb==TEXT("callout"))Lit::Book().Say(Value,3);else if(Verb==TEXT("click"))Click=Number;else if(Verb==TEXT("menu"))Menu=Number;else if(Verb==TEXT("use"))Use(Number,PC->GetControlRotation());else if(StageCue(this,S,Verb,Value));else if(StoryCue(this,S,Verb,Value));else if(!UI||!UI->Script(Verb,Value))PC->ConsoleCommand(Cue);
 }
 if(!Click&&(Busy||(UI&&UI->Modal())))return;
 // The name is in the corner of every title page, so it is seen to before any page gets to answer.
 if(Click==74&&S->District<0&&!Patch.IsValid()){OpenNameEditor();return;}
 if(Visible){
  if(S->Phase<3&&!Patch.IsValid()){
   if(Menu==7){
    if(Click==41){GraphicsPreset=(GraphicsPreset+1)%4;GraphicsMemoryReduced=false;GraphicsMemoryPoll=0;}
    if(Click>=42&&Click<=47)PostEffects^=1<<(Click-42);
    if(Click==48)ShowFPS=!ShowFPS;
    if(Click==50)FullMotion=!FullMotion;
    if((Click>=41&&Click<=48)||Click==50){Options(this,true);ApplyPresentation();}
   }
   if(Menu==4&&Click==49){Menu=7;return;}
   if(Menu==4||Menu==5||Menu==7||Menu==8||Menu==11||Menu==12||Menu==13||Menu==14){
    if(Click==9||Press(EKeys::Escape)||Enter){if(Menu==8)Lit::SeenGuide();Menu=S->District<0?0:2;return;}
    if(Menu==4){
     if(Click==31)Sensitivity-=25;
     if(Click==32)Sensitivity+=25;
     if(Click==33)AimPercent-=5;
     if(Click==34)AimPercent+=5;
     if(Click==35)Invert=!Invert;
     if(Click==37||Click==38)RainLevel=FMath::Clamp(RainLevel+(Click==37?-5:5),0,100);
     if(Click==39||Click==40)MusicLevel=FMath::Clamp(MusicLevel+(Click==39?-5:5),0,100);if(Click==36){MusicLevel=55;RainLevel=50;Sensitivity=325;AimPercent=75;Invert=false;}
     if(Click>=31&&Click<=40){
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
  if(UI&&UI->Departing()){if(UI->Drawn())S->BeginNight(UI->Arrive());return;}
  // The loading screen goes up first; the district is built behind it.
  const auto Go=[&](int32 Map){S->Transit=Map==TransitMap;S->Marathon=Endless||Lit::EndlessOnly(Map);Menu=0;if(UI)UI->Depart(Map,S->Marathon,S->Difficulty);else S->BeginNight(Map);};
  // First launch opens the guide once, after the account page.
  if(!GuideChecked&&GetNetMode()==NM_Standalone&&Lit::Account().State!=Lit::EAccount::Ask&&Menu!=Lit::AccountMenu&&(!FParse::Param(FCommandLine::Get(),TEXT("LitGuidePage"))||GetWorld()->GetTimeSeconds()>4)){
   GuideChecked=true;bool Seen=false;GConfig->GetBool(TEXT("NightShift"),TEXT("GuideSeen"),Seen,GGameUserSettingsIni);
   if(FParse::Param(FCommandLine::Get(),TEXT("LitGuidePage"))||(!Seen&&Menu==0&&!FString(FCommandLine::Get()).Contains(TEXT("-Lit")))){Menu=8;if(Seen||FParse::Param(FCommandLine::Get(),TEXT("LitGuidePage")))PC->ConsoleCommand(TEXT("shot showui"));return;}
  }
  if(FParse::Param(FCommandLine::Get(),TEXT("LitMenuTest"))&&GetWorld()->GetTimeSeconds()>4&&Choice==0){
   Choice++;
   int32 PreviewIndex=0;
   if(FParse::Value(FCommandLine::Get(),TEXT("LitMenuMap="),PreviewIndex)){Menu=1;PreviewChoice=FMath::Clamp(PreviewIndex,0,int32(UE_ARRAY_COUNT(MapChoices))-1);}
   FParse::Value(FCommandLine::Get(),TEXT("LitMenuPage="),Menu);
   if(FParse::Param(FCommandLine::Get(),TEXT("LitNameEditorTest")))OpenNameEditor();
   if(FParse::Param(FCommandLine::Get(),TEXT("LitNameSaveTest"))){OpenNameEditor();if(NameInput.IsValid()){NameInput->SetText(FText::FromString(TEXT("Raven Scout")));CloseNameEditor(true);}}
   UE_LOG(LogTemp,Display,TEXT("LIT TEST mouse visible %d, menu %d, preview %d"),int(PC->bShowMouseCursor),Menu,PreviewChoice);
   FTimerHandle Later;const TWeakObjectPtr<APlayerController> Weak(PC);GetWorldTimerManager().SetTimer(Later,[Weak]{if(Weak.IsValid())Weak->ConsoleCommand(TEXT("shot showui"));},2.5f,false); // the page fades in first
  }
  GetCharacterMovement()->DisableMovement();
  // what the updater has to say about the last try at the splash (Update/main.go), once
  if(static bool Told=false;!Told&&Menu==0&&!Patch.IsValid()){Told=true;FString Note;if(!Lit::TestCopy()&&FFileHelper::LoadFileToString(Note,*FPaths::ConvertRelativePathToFull(FPlatformProcess::BaseDir()/FString(TEXT("../../../.update/note.txt"))))){Status=Note.TrimStartAndEnd();UE_LOG(LogTemp,Display,TEXT("Update note %s"),*Status);}}
  if(Patch.IsValid()){
   FString Message; if(FFileHelper::LoadFileToString(Message,*(PatchPath/TEXT("status.txt")))&&!Message.IsEmpty()){if(Message!=Status)UE_LOG(LogTemp,Display,TEXT("Update result %s"),*Message);Status=Message;}
   if(Status==TEXT("Installing update")){PC->ConsoleCommand(TEXT("quit"));return;}
   if(!FPlatformProcess::IsProcRunning(Patch)){FPlatformProcess::CloseProc(Patch);Patch.Reset();IFileManager::Get().Delete(*(PatchPath/TEXT("StayUpdate.exe")));}return;
  }
  if(Click>=191&&Click<191+int32(UE_ARRAY_COUNT(MapChoices))){PreviewChoice=Click-191;Lit::Prefs().Map=MapChoices[PreviewChoice];Lit::Prefs().Save();return;}
  if(Click==89&&Menu!=6&&GetNetMode()==NM_Standalone){Lit::Leave(this,10);return;}
  auto Link=ULobbyLink::Get(this);if(Link&&Link->Travelled)return;
#ifdef LIT_STORY
  if(Lit::StoryClick(this,S,Click,Enter))return;
#endif
  // -LitLobby=6 joins that lobby and readies up by itself, for testing.
  if(int32 Room=0;Link&&GetNetMode()==NM_Standalone&&FParse::Value(FCommandLine::Get(),TEXT("LitLobby="),Room)&&(AutoLobby-=Dt)<=0){
   AutoLobby=1;if(Menu!=9){Menu=9;Link->Open(LocalDisplayName);}else if(Link->Online&&!Link->Lobby)Link->Join(Room);else if(Link->Lobby&&!Link->Ready&&Link->Seats.Num()>1&&Link->Phase==TEXT("waiting"))Link->SetReady(true);
  }
  if(Menu==9&&Link){
   if(Link->Left!=LastLeft){LastLeft=Link->Left;if(LastLeft>0)if(auto Cue=CombatRecording(TEXT("MenuHover")))UGameplayStatics::PlaySound2D(this,Cue,2.f,LastLeft<=3?1.25f:1.f);}
   if(Link->Lobby){
    if(Click==80||Enter)Link->SetReady(!Link->Ready);
    if(Click==81||Press(EKeys::Escape))Link->Leave();
    return;
   }
   if(Click==9||Press(EKeys::Escape)){Link->Close();Link->Failure.Reset();Status.Reset();Menu=0;return;}
   if(Click==82){Status.Reset();Link->Open(LocalDisplayName);}
   if(Click==76){Link->Close();StopRoom();UGameplayStatics::OpenLevel(this,FName(TEXT("/Game/Night/DriveIn")),true,TEXT("listen?lobby"));return;}
   if(Click==77){Link->Close();Menu=0;StartRoom(false);return;}
   if(Link->Online)for(int32 i=0;i<UE_ARRAY_COUNT(MapChoices);i++)if(Press(Keys[i])||Click==i+1){
    // A server that has not been brought up to date has no lobby for a new district.
    if(Link->Rooms.Num()&&!Link->Room(MapChoices[i])){Status=FString::Printf(TEXT("%s is not on this server yet. Play it solo or in a private lobby."),Maps[MapChoices[i]]);continue;}
    Status.Reset();Link->Join(MapChoices[i]);}
   return;
  }
  if(Press(EKeys::Escape)||Click==9){if(Menu==1&&GetNetMode()==NM_ListenServer){Menu=6;return;}if(GetNetMode()!=NM_Standalone){StopRoom();UGameplayStatics::OpenLevel(this,TEXT("/Game/Night/DriveIn"));return;}StopRoom();Menu=0;Status.Reset();return;}
  if(GetNetMode()==NM_Client)return;
  if(GetNetMode()==NM_ListenServer&&Menu==0){Host=true;Menu=6;StartRoom(true);}
  if(Click==71){Endless=!Endless;S->Marathon=Endless;Options(this,true);S->ForceNetUpdate();return;}
  if(Click==72){S->Difficulty=(S->Difficulty+1)%4;Options(this,true);S->ForceNetUpdate();return;}
  if(Menu==6){
   if(const bool All=Endless||Lit::EndlessOnly(Lit::Prefs().Map);S->Marathon!=All||S->Transit!=(Lit::Prefs().Map==TransitMap)){S->Marathon=All;S->Transit=Lit::Prefs().Map==TransitMap;S->ForceNetUpdate();} // the guest reads the mode from here
   if(Click==73){S->FriendlyFire=!S->FriendlyFire;S->ForceNetUpdate();}
   if(Click==10&&!Invite.IsEmpty()){FPlatformApplicationMisc::ClipboardCopy(*Invite);Status=TEXT("Invitation copied. Share privately with your teammate.");}
   if(Click==11&&S->PlayerArray.Num()>=2)Menu=1;
   if(Click==94&&S->PlayerArray.Num()>=2){Go(Lit::Prefs().Map);return;}
   if(FParse::Param(FCommandLine::Get(),TEXT("LitMenuLobbyTest"))&&S->PlayerArray.Num()==2&&Choice==0){Choice++;PC->ConsoleCommand(TEXT("shot showui"));}
   if(FParse::Param(FCommandLine::Get(),TEXT("LitLobbyTest"))&&S->PlayerArray.Num()==2){S->Marathon=true;if(FParse::Param(FCommandLine::Get(),TEXT("LitRankTest")))S->Difficulty=3;Go(6);}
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
   if(Press(EKeys::One)||Click==1||Enter){StopRoom();Menu=1;PreviewChoice=Lit::ChoiceOf(Lit::Prefs().Map);Host=false;}
   if(Click==90&&!Joining){StopRoom();Host=false;Go(Lit::Prefs().Map);return;}
   if((Press(EKeys::Two)||Click==2)&&Link){StopRoom();Status.Reset();Menu=9;PreviewChoice=Lit::ChoiceOf(Lit::Prefs().Map);Link->Open(LocalDisplayName);return;}
   if(FParse::Param(FCommandLine::Get(),TEXT("LitLocalHost"))){StopRoom();UGameplayStatics::OpenLevel(this,FName(TEXT("/Game/Night/DriveIn")),true,TEXT("listen?lobby"));return;}
   if(FParse::Param(FCommandLine::Get(),TEXT("LitLocalGuest")))StartRoom(false);
   if(Press(EKeys::Q)||Click==7)PC->ConsoleCommand(TEXT("quit"));
  }else if(Menu==1){
   for(int ChoiceIndex=0;ChoiceIndex<UE_ARRAY_COUNT(MapChoices);ChoiceIndex++)if(Press(Keys[ChoiceIndex])||Click==ChoiceIndex+1||(Enter&&ChoiceIndex==PreviewChoice)||(ChoiceIndex==1&&FParse::Param(FCommandLine::Get(),TEXT("LitLocalHost")))){ const int j=MapChoices[ChoiceIndex];
    if(Host){
     if(S->PlayerArray.Num()<2){Menu=6;Status=TEXT("Your friend has left. They can come back with the same invite.");return;}
    }
    Lit::Prefs().Map=j;Lit::Prefs().Save();Go(j);return;
   }
  }
  return;
 }
 if(Life>0&&GetCharacterMovement()->MovementMode==MOVE_None&&!(S->Tale&&S->Tale->Veil==2))GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 if(GetNetMode()==NM_ListenServer&&Dir.IsEmpty()&&GetWorld()->URL.HasOption(TEXT("arena"))&&!FParse::Param(FCommandLine::Get(),TEXT("OfflineTest")))StartRoom(true);
 if(S->Phase>=3){
  if((Click==21||Enter)&&HasAuthority()){S->Fresh();Menu=0;return;}if(Click==20||Press(EKeys::Escape))LeaveMatch();
  return;
 }
 if(StoryTick(this,S,Dt))return; // a scene has the camera
 if(Press(EKeys::Escape)){Menu=Menu==0?2:0;return;}
 if(Menu==2){
  if(Click==95&&S->InStory()){Story::Restart(this);Menu=0;return;}
  if(Click==20||Press(EKeys::Q)){LeaveMatch();return;}
  if(Click==10){if(Invite.IsEmpty())Menu=5;else{FPlatformApplicationMisc::ClipboardCopy(*Invite);Status=TEXT("Invite copied");}}
  if(Click==9||Enter)Menu=0;
  return;
 }
 bool Assist=Life>0&&Menu==0&&Held(Lit::Key(Lit::Revive));
 if(Assist!=LastAssist){Use(Assist?60:61,FRotator::ZeroRotator);LastAssist=Assist;if(Assist&&BuyBackReady(this,GetWorld()->GetGameState<AField>()))Use(BuyBackAct,FRotator::ZeroRotator);}
 if(Life<=0){
  Menu=0;if(View->GetVisibleFlag())View->SetVisibility(false,true);
  EyeHeight=FMath::FInterpTo(EyeHeight,26,Dt,5);Eye->SetRelativeLocation(FVector(0,0,EyeHeight-GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
  Eye->SetWorldRotation(FMath::RInterpTo(Eye->GetComponentRotation(),FRotator(6,PC->GetControlRotation().Yaw,58),Dt,4));
  return;
 }
 const bool Handful=(UI&&UI->Handful())||LiesUnder(this);
 if(Handful){if(View->GetVisibleFlag())View->SetVisibility(false,true);Back.At=-7;Rise.At=-24;}
 else if(!View->GetVisibleFlag())View->SetVisibility(true,true); // passing it on rebuilds every piece of the weapon, changed or not
 LootFor=FMath::Max(0.f,LootFor-Dt);
 if(Press(Lit::Key(Lit::Crate))){
  if(Menu==3){Menu=0;return;}
  if(Menu==0&&StoryKey(this,S))return;
  const int32 Near=Menu==0?StashNear(S,GetActorLocation()):-1;
  if(Near>=0&&!(S->Looted&(1ull<<Near))){bool Can;int32 Amount,Slot;LootSaid=StashHolds(this,S->Stashes[Near],Can,Amount,Slot);LootFor=Can?2.2f:0;if(Can)Use(100+Near,FRotator::ZeroRotator);if(auto F=AGunFX::Get(this))F->Cue(Can?TEXT("Draw"):TEXT("Dry0"),1.f,Can?1.1f:1.f);return;}
  if(AtCrate()||Lit::Asked(this)){Menu=3;return;}
 }
 if(Menu==3&&!AtCrate()&&!Lit::Asked(this)){Menu=0;return;}
 if(Menu==3){
  // Two pages, see Lit::Shelf. The number keys buy what is in view.
  if(UI&&(Press(EKeys::Tab)||Press(EKeys::Q)||(Press(EKeys::E)&&Lit::Key(Lit::Crate)!=EKeys::E))){UI->Tab=UI->Tab>=2?0:UI->Tab==1&&!Lit::Shelf(this,2).Num()?0:UI->Tab+1;UI->Rebuild();UI->Sound(TEXT("MenuSelect"),1.6f);return;}
  const TArray<int32> InView=Lit::Shelf(this,UI?UI->Tab:0);if(UI&&Lit::ShelfShown()!=InView&&UI->Screen==ULitUI::CrateShop)UI->Rebuild();
  if(Click==9)Menu=0;else for(int32 j=0;j<Lit::Deals;j++)if(const int32 At=InView.Find(j);(At>=0&&At<9&&Press(Keys[At]))||Click==(j<7?j+1:200+j)){const FOffer Deal=Offer(this,j);const bool Can=Deal.Open&&Cash>=Deal.Price;Use(BuyCode(j),FRotator::ZeroRotator);if(auto F=AGunFX::Get(this))F->Cue(Can?TEXT("Draw"):TEXT("Dry0"),1.f,Can?.85f:1.f);}return;}
 if(WaitRelease){if(Held(Lit::Key(Lit::Fire))||Held(Lit::Key(Lit::Aiming)))return;WaitRelease=false;}

 {static FVector Was=GetActorLocation();static const bool Tell=FParse::Param(FCommandLine::Get(),TEXT("LitTest"))&&FString(FCommandLine::Get()).Contains(TEXT("Fall"));const FVector Is=GetActorLocation();if(Tell&&FVector::Dist(Was,Is)>250)UE_LOG(LogTemp,Warning,TEXT("SNAP on my own screen from %s to %s"),*Was.ToCompactString(),*Is.ToCompactString());Was=Is;} // who falls out is put back by the server, see PutBack.inl
 float X,Y;PC->GetInputMouseDelta(X,Y);
 float PreviewAngle=0;if(FParse::Value(FCommandLine::Get(),TEXT("Lens="),PreviewAngle)){float PreviewPitch=-5;FParse::Value(FCommandLine::Get(),TEXT("LensPitch="),PreviewPitch);PC->SetControlRotation(FRotator(PreviewPitch,PreviewAngle,0));}
 float Gain=.115f*Sensitivity*.01f*FMath::Lerp(1.f,AimPercent*.01f,Zoom);FRotator Aim=PC->GetControlRotation();Aim.Yaw+=X*Gain;Aim.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Aim.Pitch)+Y*Gain*(Invert?-1.f:1.f),-88.,88.);Aim.Roll=0;
 // Recoil climbs and settles back on its own.
 {const FKick& K=KickOf(Tool);const float Down=-Y*Gain*(Invert?-1.f:1.f),Across=X*Gain;
 // Fighting the climb with the mouse uses it up, so the aim never sinks below where it was held.
 if(Down>0&&PunchTarget>0){const float Fought=FMath::Min(Down,PunchTarget);PunchTarget-=Fought;Punch-=Fought;}
 if(Across*SideTarget<0){const float Fought=FMath::Sign(SideTarget)*FMath::Min(FMath::Abs(Across),FMath::Abs(SideTarget));SideTarget-=Fought;SidePunch-=Fought;}
 const float Before=Punch,Was=SidePunch;Punch=FMath::FInterpTo(Punch,PunchTarget,Dt,K.Snap);SidePunch=FMath::FInterpTo(SidePunch,SideTarget,Dt,K.Snap);
 if(SinceShot>K.Wait){PunchTarget=FMath::FInterpTo(PunchTarget,0,Dt,K.Settle);SideTarget=FMath::FInterpTo(SideTarget,0,Dt,K.Settle);}
 Aim.Pitch=FMath::Clamp(Aim.Pitch+Punch-Before,-88.,88.);Aim.Yaw+=SidePunch-Was;}
 PC->SetControlRotation(Aim);
 LeadYaw+=X*Gain;LeadPitch+=Y*Gain*(Invert?-1.f:1.f);
 const FRotator Flat(0,Aim.Yaw,0);
 float Forward=int(Held(Lit::Key(Lit::Forward)))-int(Held(Lit::Key(Lit::Backward)));
 float Right=int(Held(Lit::Key(Lit::StepRight)))-int(Held(Lit::Key(Lit::StepLeft)));
 const float Clock=GetWorld()->GetTimeSeconds();
 static const bool Drill=FParse::Param(FCommandLine::Get(),TEXT("SlidePair"));static const bool Off=FParse::Param(FCommandLine::Get(),TEXT("SlideEdge"));if(Drill&&!Off){Forward=1;SlideDrill(this,Dt);}else if(Off)Forward=SlideOff(this,Dt)?1:0;
 const bool Rehearse=(GetNetMode()==NM_Standalone||GetNetMode()==NM_Client)&&FParse::Param(FCommandLine::Get(),TEXT("BodycamTest"));
 if(Rehearse){ // walk, sprint, strafe, turn and fire without a person at the keyboard
  Forward=Clock>2&&Clock<9?1:0;Right=Clock>7?FMath::Sign(FMath::Sin(Clock*2)):0;
  const float Swing=FMath::Cos(Clock*1.7f)*70*Dt;LeadYaw+=Swing;Aim.Yaw+=Swing;PC->SetControlRotation(Aim);Immunity=2;
 }
 AddMovementInput(Flat.Vector(),Forward);
 AddMovementInput(FRotationMatrix(Flat).GetUnitAxis(EAxis::Y),Right);
 {
  // Pulling the trigger breaks the run: the gun comes up, fires, and the run goes on as soon as the trigger is let go.
  const bool Gun=Tool>=2&&Tool<6,Fire=Gun&&!Handful&&(Held(Lit::Key(Lit::Fire))||AutoFire);if(Gun&&!Handful&&Brought<.8f&&GetVelocity().Size2D()>500&&Press(Lit::Key(Lit::Fire)))Wish=.3f;else Wish=FMath::Max(0.f,Wish-Dt);
  const bool Shooting=(Gun&&(Fire||Wish>0||SinceShot<.16f)&&ReloadTime<=0)||Sliding();Brought=FMath::FInterpConstantTo(Brought,Shooting?1.f:0.f,Dt,Shooting?9.f:7.f);
  const bool Sprint=(Held(Lit::Key(Lit::Sprint))||Drill||Off||(Rehearse&&Clock>4.5f&&Clock<7))&&Forward>0&&Zoom<.3f&&(!Shooting||(Sliding()&&!Fire));
  const uint8 Want=Sprint?1:Zoom>.5f?2:Forward<0?3:0;
  if(Want!=GaitMode)ApplyGait(Want);else if(Boons)ApplyGait(Want); // adrenaline comes and goes
 }
 {
  // Slide has its own key. Pressed in the air and still held, it waits for the ground. Held, it slides to the end; let go, you run on. Pressed again, it gets you up.
  const bool Go=Held(Lit::Key(Lit::Gliding)),Low=Held(Lit::Key(Lit::Crouching))||(Go&&Sliding()),Floor=GetCharacterMovement()->IsMovingOnGround();if(Low)Crouch();else UnCrouch();
  if(Press(Lit::Key(Lit::Gliding))){SlideAsk=Floor?.2f:0;SlideAir=!Floor;}if(!Go)SlideAir=false;else if(SlideAir&&Floor){SlideAir=false;SlideAsk=.12f;}
  if(auto Move=Legs()){if(Move->Slide.On&&Move->Slide.Time<.25f)SlideAsk=0;Move->Ask=SlideAsk>0;}SlideAsk=FMath::Max(0.f,SlideAsk-Dt);
 }
 if(Press(Lit::Key(Lit::Jumping)))Jump();if(!Held(Lit::Key(Lit::Jumping)))StopJumping();
 if(Press(Lit::Key(Lit::Torch))){Lamp->ToggleVisibility();Use(Lamp->IsVisible()?62:63,Aim);if(auto F=AGunFX::Get(this))F->Cue(TEXT("Dry0"),.35f,1.5f);}
 if(Press(Lit::Key(Lit::CallWave)))Use(20,Aim);
 if(Press(Lit::Key(Lit::Reload)))Use(10,Aim);
 for(int j=0;j<5;j++)if(Press(Lit::Key(Lit::EAct(Lit::Slot1+j))))Use(30+Slots5[j],Aim);
 if(Press(EKeys::MouseScrollUp)||Press(EKeys::MouseScrollDown)){
  int32 At=0;for(int32 j=0;j<5;j++)if(Slots5[j]==Tool)At=j;do{At=(At+(Press(EKeys::MouseScrollUp)?1:4))%5;}while(!(Owned&(1<<Slots5[At])));Use(30+Slots5[At],Aim);
 }
 if(Shown!=GunLook()||(Arms&&Arms->ComponentTags.Num()!=Who)){const bool First=Shown<0;BuildWeapon();PumpClock=9;Pumped=Ejected=true;LoadHand=0;Predicted=Clip;Back.At=-7;Rise.At=-24;if(!First)if(auto F=AGunFX::Get(this))F->Cue(TEXT("Draw"),.7f);}
 if(FParse::Param(FCommandLine::Get(),TEXT("PartnerStudy"))&&FParse::Param(FCommandLine::Get(),TEXT("LitLocalHost"))&&GetNetMode()==NM_ListenServer){for(TActorIterator<ARunner> It(GetWorld());It;++It)if(*It!=this){It->SetActorLocation(GetActorLocation()+FVector(268,-75,0));It->SetActorRotation(FRotator(0,113,0));}}
 float Rate[]={.44f,.39f,.18f,.87f,.137f,.112f};
 LocalDelay-=Dt;SinceShot+=Dt;HitFlash=FMath::Max(0.f,HitFlash-Dt);
 if(HasAuthority()||ReloadTime>0||SinceShot>.45f)Predicted=Clip;
 const bool Ready=Tool<2||Tool>5||Rehearse||FMath::Clamp((float(GetVelocity().Size2D())-470)/200.f,0.f,1.f)*(1-Brought)<.3f; // not while the gun is still down at the hip
 const bool Trigger=!Handful&&!Coughing()&&Ready&&(Held(Lit::Key(Lit::Fire))||Wish>0||AutoFire||(Rehearse&&Clock>9.6f&&Clock<11));
 if(LocalDelay<=0&&(ReloadTime<=0||(Tool==3&&Clip>0))&&(Tool!=4||(Burnt<=0&&HotSeen<.999f))&&Trigger){
  const bool Armed=Tool>=2&&Tool<6,Live=Armed&&Predicted>0;auto F=AGunFX::Get(this);
  Use(1,Aim);Wish=0;LocalDelay=Tool==2&&Modded(2)?.127f:Rate[Tool]*SidearmPace(this);
  if(Live){
   if(!HasAuthority())Predicted--;if(Tool==4)HotSeen=FMath::Max(HotSeen+(HasAuthority()?0.f:HeatShot),Heat);
   if(F){F->Fire(Tool,Muzzle(),Aim.Vector(),true,Indoors(),Tool==2?int32(Sidearm):0);if(AutoFire)UE_LOG(LogTemp,Display,TEXT("TRIGGER tool %d at %.2f"),Tool,GetWorld()->GetTimeSeconds());const FTransform At=View->GetComponentTransform();if(Tool==2)F->Eject(2,At.TransformPosition(ArmSet(GunLook()).Port),At.GetUnitAxis(EAxis::Y),GetVelocity());if(Tool==5)F->Eject(5,At.TransformPosition(ArmSet(5).Port),At.GetUnitAxis(EAxis::Y),GetVelocity());}
   Recoil();LeadYaw+=FMath::FRandRange(-.35f,.35f);
  }else if(Armed){if(F)F->Cue(F->Vary(TEXT("Dry"),3),.8f);LocalDelay=.4f;Rise.Speed-=22;}
  else Kick=1;
 }
 const bool Gun=Tool>=2&&Tool<6;
 Zoom=FMath::FInterpTo(Zoom,Gun&&!Handful&&!Coughing()&&(Held(Lit::Key(Lit::Aiming))||FParse::Param(FCommandLine::Get(),TEXT("TestOptic")))&&ReloadTime<=0?1.f:0.f,Dt,16);
 const float Rapid=GetVelocity().Size2D();const bool OnGround=GetCharacterMovement()->IsMovingOnGround();
 if(OnGround&&Rapid>60&&!Sliding())Gait+=Dt*PI/FMath::Clamp(175.f/Rapid,.28f,.56f);
 const bool Footfall=FMath::FloorToInt(Gait/PI)!=LastFootfall;LastFootfall=FMath::FloorToInt(Gait/PI);
 if(S->District>=0&&Menu==0&&Footfall){{
   auto Recording=GroundStep(this,FootVariant++);
   if(Recording)UGameplayStatics::PlaySound2D(this,Recording,.17f,RecordingPitch(this,.94f,1.06f));
   else PlayStep(this,CreateAtmosphere(this,2),.17f);
  }} Step+=Dt*(1.4+GetVelocity().Size2D()*.017);Kick=FMath::Max(0.f,Kick-7*Dt);
 {const float Step60=FMath::Min(Dt,.05f)/3;for(int32 i=0;i<3;i++){Back.Run(Step60,270,21);Rise.Run(Step60,Tool==3?150:230,Tool==3?16:19);Roll.Run(Step60,190,15);Twist.Run(Step60,190,15);Zap.Run(Step60,330,27);}}
 const float Duration=FMath::Max(.1f,ReloadLength);const bool Tube=Tool==3;
 if(Tube&&LastCue>0&&ReloadTime<=0&&ReloadEmpty&&Clip>0){PumpClock=Arms?-.34f:.12f;Pumped=false;Ejected=true;} // chamber the first shell
 if(HasAuthority()||ReloadTime<=0||FMath::Abs(SmoothReload-ReloadTime)>.14f)SmoothReload=ReloadTime;
 else SmoothReload=FMath::Max(0.f,FMath::FInterpTo(SmoothReload-Dt,ReloadTime,Dt,4.f));
 float T=FMath::Clamp(1.f-SmoothReload/Duration,0.f,1.f);
 if(GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("LitTest")))FParse::Value(FCommandLine::Get(),TEXT("Pose="),T);
 auto Ease=[T](float A,float B){float Q=FMath::Clamp((T-A)/(B-A),0.f,1.f);return Q*Q*(3-2*Q);};
 bool Detailed=Tool==2||Tool==5;
 {const float Was=LastCue;ReloadCues(ReloadTime>0?FMath::Max(T,.001f):0,true);
  float MagOut,MagIn,Home;ReloadMarks(Tool,ReloadEmpty,MagOut,MagIn,Home);
  if((Detailed||Tool==4)&&ReloadTime>0){if(Was<MagOut&&LastCue>=MagOut)Rise.Speed+=45;if(Was<MagIn&&LastCue>=MagIn){Rise.Speed+=95;Trauma=FMath::Min(1.f,Trauma+.16f);}if(ReloadEmpty&&Was<Home&&LastCue>=Home){Back.Speed+=55;Roll.Speed-=60;}}
  if(Tube&&ReloadTime>0&&Was<.56f&&LastCue>=.56f){Rise.Speed+=42;Back.Speed-=18;Trauma=FMath::Min(1.f,Trauma+.1f);}}
 LoadHand=FMath::FInterpTo(LoadHand,Tube&&ReloadTime>0?1.f:0.f,Dt,ReloadTime>0?10:8);PumpClock+=Dt;
 if(Tube&&!Pumped&&PumpClock>=.17f){Pumped=true;if(auto F=AGunFX::Get(this))F->Cue(F->Vary(TEXT("Pump"),3),.95f);Back.Speed-=70;Rise.Speed+=70;Roll.Speed+=50;}
 if(Tube&&!Ejected&&PumpClock>=.3f){Ejected=true;if(auto F=AGunFX::Get(this)){const FTransform At=View->GetComponentTransform();F->Eject(3,At.TransformPosition(ArmSet(3).Port),At.GetUnitAxis(EAxis::Y),GetVelocity());}}
 float Arc=Tube?LoadHand:Detailed?Ease(0,.21)-Ease(ReloadEmpty?.8f:.74f,1):FMath::Sin(T*PI);if(Arms)Arc=0; // the animation already turns the gun
 float Pull=Ease(.2,.41)-Ease(.48,.71),Seat=Arms?0:Ease(.675,.718)-Ease(.718,.76);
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
  const float Rack=-10.f*(Smooth(PumpClock,.17f,.30f)-Smooth(PumpClock,.35f,.50f)),In=Ease(.04f,.44f),Push=Ease(.45f,.6f),Away=Ease(.64f,1.f);
  const FVector Pouch(-30,-6,-33),Port(-29,.5f,-5.5f);const FVector Path=FMath::Lerp(FMath::Lerp(Pouch,Port,In)+FVector(6,0,2.6)*Push,Pouch,Away);
  const FVector Move=FMath::Lerp(FVector(Rack,0,0),Path,LoadHand);const FRotator Wrist(14*LoadHand,-6*LoadHand,-24*LoadHand);const FVector Palm(38,-2,-3);
  for(auto Piece:View->GetAttachChildren()){
   const bool Hand=Piece->ComponentHasTag(TEXT("Support")),Shell=Piece->ComponentHasTag(TEXT("Magazine"));
   if(Hand||Shell)Piece->SetRelativeLocationAndRotation(Palm-Wrist.RotateVector(Palm)+Move,Wrist);
   else if(Piece->ComponentHasTag(TEXT("Action")))Piece->SetRelativeLocation(FVector(Rack*(1-LoadHand),0,0));
   if(Shell)Piece->SetVisibility(LoadHand>.35f&&Push<.9f&&ReloadTime>0);
  }
 }
 FVector P=FMath::Lerp(FVector(53,17.2,-24.9),FVector(43.5,0,-13.5),Zoom);
 if(Tool==2)P=FMath::Lerp(FVector(43,13,-16),FVector(41,0,-6.3),Zoom);
 if(Tool==5)P=FMath::Lerp(FVector(44,15,-19),FVector(35,0,-13.5),Zoom);
 // The gun is drawn through its own, longer lens, so it keeps its size and proportions
 // on the screen whatever the field of view: the setting only changes how much of the world is around it.
 float Wide=1,Own=1;if(Arms){const auto& Set=ArmSet(GunLook());const float Seen=92-28*Zoom;Wide=FMath::Tan(FMath::DegreesToRadians(Lit::Prefs().Fov*.5f))/1.27994f*FMath::Tan(FMath::DegreesToRadians(Seen*.5f))/FMath::Tan(FMath::DegreesToRadians(Tool<2?Set.Wide:FMath::Lerp(Set.Wide,55.f,Zoom))*.5f);P=FMath::Lerp(Set.Hip,Set.Aim,Zoom)*FVector(1,Wide,Wide);Own=Tool<2?1:.5f;}
 PoseArms(T,Dt);
 // The pickaxe goes up a little, comes down hard and is drawn back.
 float Wind=0,Chop=0;if(Tool==0&&LocalDelay>0){const float Q=1-LocalDelay/Rate[0];const auto Glide=[Q](float A,float B){const float V=FMath::Clamp((Q-A)/(B-A),0.f,1.f);return V*V*(3-2*V);};Wind=Glide(0,.13f)-Glide(.13f,.3f);Chop=Glide(.13f,.32f)-Glide(.42f,1);P+=FVector(10*Chop-5*Wind,-9*Chop,5*Wind-Chop);}
 if(Tool==0&&Haft){const FQuat Wrist(FRotator(8*Wind-36*Chop,0,0));const FVector Hand(-4.33,0,-1.72);Haft->SetRelativeLocationAndRotation(Hand-Wrist.RotateVector(Hand),Wrist);}
 if(FParse::Param(FCommandLine::Get(),TEXT("StudyRifle"))&&GetNetMode()==NM_Standalone){Tool=5;Owned|=32;}
 P+=FVector(-Back.At*Own-(Tube?3*Arc:0),(Detailed?-6:Tube?-5:5)*Arc+.6*FMath::Sin(Step)*(1-Zoom),(Detailed?6:Tube?7:-13)*Arc-Rise.At*(Zoom>.5f?.12f:.04f)+.42*FMath::Cos(Step*2)*(1-Zoom));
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
  StrideAmount=FMath::FInterpTo(StrideAmount,OnGround&&!Sliding()?FMath::Clamp(Rapid/700.f,0.f,1.f):0,Step30,6);
  Lean=FMath::FInterpTo(Lean,FMath::Clamp(float(Local.Y)/430.f,-1.f,1.f)*1.9f+LeadYaw*.22f,Step30,5);
  Surge=FMath::FInterpTo(Surge,FMath::Clamp((float(Local.X)-LastForward)/FMath::Max(Dt,.001f)/1500.f,-1.f,1.f)*1.7f,Step30,5);LastForward=Local.X;
  if(OnGround&&!Grounded)DipSpeed-=FMath::Clamp(-FallSpeed*.17f,18.f,170.f);
  Grounded=OnGround;FallSpeed=GetVelocity().Z;
  DipSpeed+=(-Dip*150-DipSpeed*16)*Step30;Dip+=DipSpeed*Step30;
  Trauma=FMath::Max(0.f,Trauma-Step30*2.9f);
  const float Half=GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
  // In the air the body shrinks and grows about its middle: the soles jump, and the eyes must not.
  static TWeakObjectPtr<ARunner> Whose;static float LastHalf=0,LastFeet=0;if(Whose.Get()!=this){Whose=this;LastHalf=0;} // one pair of eyes on each machine
  const float Soles=GetActorLocation().Z-Half;if(LastHalf>0&&Half!=LastHalf&&FMath::Abs(Soles-LastFeet-GetVelocity().Z*FMath::Min(Dt,.1f))>25)EyeHeight+=Half-LastHalf;LastHalf=Half;LastFeet=Soles;
  EyeHeight=FMath::FInterpTo(EyeHeight,Sliding()?84.f:Half+72,Step30,Sliding()?15.f:Skid>.05f?9.f:8.f);
  const float Swing=FMath::Sin(Gait),Lift=FMath::Abs(Swing)-.5f,A=StrideAmount*Weight,Breath=GetWorld()->GetTimeSeconds(),Shaky=Lit::Calm()?1.f:1+1.8f*FMath::Max(Dread().Fear-.35f,0.f)*(1-.6f*Zoom);
  auto Noise=[&](float Channel){return FMath::PerlinNoise1D(Breath*19+Channel*37.3f)*Trauma*Trauma*Weight;};
  Eye->SetRelativeLocation(FVector(0,Swing*3.1f*A,EyeHeight-Half+Lift*(2.6f+5.2f*A)*A+Dip*Weight+.35f*FMath::Sin(Breath*1.6f)*Weight));
  FRotator Look(Aim.Pitch-LeadPitch,Aim.Yaw-LeadYaw,0);
  Look.Pitch+=-Lift*1.5f*A+Dip*.22f*Weight-Surge*Weight+.22f*FMath::Sin(Breath*1.6f+.8f)*Weight*Shaky+Noise(1)*2.6f+Rise.At*.07f*Weight;
  Look.Yaw+=Swing*.85f*A+.16f*FMath::Sin(Breath*.9f)*Weight*Shaky+Noise(2)*2.2f;
  Look.Roll=Swing*1.55f*A+Lean*Weight+.25f*FMath::Sin(Breath*.7f)*Weight+Noise(3)*3.4f;
  Look.Roll-=4.2f*Skid*Weight*(Lit::Calm()?.3f:1.f);Look.Pitch=FMath::Clamp(Look.Pitch,-89.,89.);SmokeHead(this,Look);GroundEyes(this,Step30,Half,Eye,Look);
  Eye->SetWorldRotation(Look);
 }
 // Pull the gun up when a wall leaves no room for it.
 FHitResult Near;const bool Tight=Gun&&GetWorld()->LineTraceSingleByObjectType(Near,Eye->GetComponentLocation(),Eye->GetComponentLocation()+Aim.Vector()*82,FCollisionObjectQueryParams(ECC_WorldStatic));
 Blocked=FMath::FInterpTo(Blocked,Tight?FMath::Clamp(1.25f-float(Near.Distance)/82,0.f,1.f):0,Dt,11);
 const float Loose=1-Zoom,Sprinting=FMath::Clamp((Rapid-470)/200.f,0.f,1.f)*Loose*(1-FMath::SmoothStep(0.f,1.f,Brought));
 P+=FVector(-13*Blocked-3*Sprinting,-1.3f*FMath::Sin(Gait+.6f)*StrideAmount*Loose-4*Sprinting,-4*Blocked-3.4f*Sprinting-1.5f*FMath::Abs(FMath::Sin(Gait+.5f))*StrideAmount*Loose+Dip*.25f*Loose);
 const float Scale=Arms?.5f:Tool==2?.85f:Tool==5?.65f:.51f;
 // At the hip the barrel points at the dot. It used to be turned eleven degrees in and four up, which aimed it well to the left of where shots go.
 static float HipTurn=1.2f,HipLift=.8f;static bool HipRead=false;if(!HipRead){HipRead=true;FParse::Value(FCommandLine::Get(),TEXT("HipTurn="),HipTurn);FParse::Value(FCommandLine::Get(),TEXT("HipLift="),HipLift);}
 const bool True=Arms&&Gun;const FRotator Hold((True?HipLift:4.f)*Loose+Rise.At*(Arms&&Gun?.7f:1.f)+(Tool==1||Tool>5?6*Kick:0)+10*Wind-20*Chop+(Detailed?10:Tube?13:18)*Arc-4*Seat+42*Blocked-9*Sprinting,-(True?HipTurn:11.f)*Loose+Twist.At-16*Chop+(Tube?20:15)*Arc-15*Sprinting,(Tube?-34:-31)*Arc-1.2*SwayX*Loose+Roll.At+3.2f*FMath::Sin(Gait)*StrideAmount*Loose-10*Sprinting-11*Skid*Loose);
 const FQuat ToAim=Eye->GetComponentQuat().Inverse()*FRotator(Aim.Pitch,Aim.Yaw,0).Quaternion();
 View->SetRelativeLocation(ToAim.RotateVector(P*Scale));View->SetRelativeScale3D(FVector(1,Wide,Wide)*Scale);
 View->SetRelativeRotation(ToAim*Hold.Quaternion());if(Coughing())CoughView(this);
 // The light is bolted to the gun: it kicks back and up with each shot, drags with the sway and dips in a reload.
 // It follows most of the way, not all of it, so the beam still shows what is in front of you.
 const float Flick=Gun?1.f:.4f,Swap=ReloadTime>0?FMath::Sin(FMath::Clamp(T,0.f,1.f)*PI):0;
 Lamp->SetRelativeLocation(ToAim.RotateVector(FVector(50-FMath::Clamp(Back.At,-4.f,14.f)*Own*Flick,9*Loose-SwayX*Loose,-11-SwayY*Loose+Rise.At*.12f*Flick)));
 Lamp->SetRelativeRotation(ToAim*FRotator(.6f*FMath::Sin(Gait*2)*StrideAmount-14*Sprinting+Rise.At*.6f*Flick-SwayY*.9f*Loose-9*Swap+7*Blocked,.9f*FMath::Sin(Gait)*StrideAmount-7*Sprinting+Twist.At*.9f*Flick-SwayX*1.1f*Loose+6*Swap,Roll.At*Flick).Quaternion());
 Eye->SetFieldOfView(ViewFov(Zoom)+(FullMotion&&!Lit::Calm()?6.f*Skid*(1-Zoom)*FMath::Clamp((Rapid-300)/500.f,0.f,1.f):0)-Zap.At-(FullMotion&&!Lit::Calm()?(1-Zoom)*(2.2f*Dread().Fear+1.1f*Dread().Beat):0)); // the walls close in a little, and jump with the heart
 {const auto Hall=GetWorld()->GetGameState<AField>();const bool Aboard=Hall&&Hall->Train&&(Hall->Train->Run==1||Hall->Train->Run==4)&&Hall->Train->Inside(GetActorLocation(),10);Eye->PostProcessSettings.MotionBlurAmount=PostEffects&4&&!Aboard?.6f*(1-Zoom):0;} // the car around you moves along with you; // nothing smears down the sights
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
 if(FParse::Param(FCommandLine::Get(),TEXT("LitSoak"))&&!FParse::Param(FCommandLine::Get(),TEXT("FloorChase"))&&Ours()&&SoakNav(S)){
  const auto Way_=SoakNav(S);
  // Plays the loop on its own: fights every wave, spends its cash at the crate, and logs pacing, spawns and frame time.
  static float Due=4,Shoot=0,Turn=0,Fast=1e9f,Worst=0;static int32 Frames=0,Peak=0,Runs=0;static double Began=0;const float Time=GetWorld()->GetTimeSeconds();
  static float Length=0;if(Length==0){Length=150;FParse::Value(FCommandLine::Get(),TEXT("SoakTime="),Length);if(FParse::Param(FCommandLine::Get(),TEXT("SoakRush")))S->Clock=5;int32 From=0;if(FParse::Value(FCommandLine::Get(),TEXT("SoakWave="),From))S->Wave=From-1;}
  if(!FParse::Param(FCommandLine::Get(),TEXT("SoakMortal")))Life=FMath::Max(Life,60);
  if(Time>3){if(!Frames++)Began=FPlatformTime::Seconds();Worst=FMath::Max(Worst,Dt);}
  FVector Facing=GetActorLocation()+GetActorForwardVector()*500;AHollow* Foe=nullptr;double Gap=FParse::Param(FCommandLine::Get(),TEXT("SoakQuiet"))?500:2600;int32 Alive=0;
  for(TActorIterator<AHollow> Z(GetWorld());Z;++Z){if(Z->Health<=0)continue;Alive++;const double G=FVector::Dist(Z->GetActorLocation(),GetActorLocation());if(G<Gap&&Z->Sees(this)){Gap=G;Foe=*Z;}}
  const bool Armed=Foe!=nullptr;Peak=FMath::Max(Peak,Alive);
  FVector Want=Gen+FVector(-260,160,0);
  if(S->InStory()&&S->Tale){StorySoak(this,S,Want);SoakFoe(this,S,Foe);} // in the campaign it goes where the story wants it, and skips the scenes
  if(FVector::Dist2D(Want,GetActorLocation())>190||(S->InStory()&&FMath::Abs(Want.Z-GetActorLocation().Z+90)>150)){FVector Point=Want;const FVector Sole=GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),Floor=Want-FVector(0,0,Want.Z>90&&Want.Z<101?100:0);FTownNav::FStep Go;if(!Way_->Sight(Sole,Floor)&&Way_->Next(Way_->Route(PC,Floor,Time),Sole,Go)){Point=Go.To;if(S->InStory()?SoakClimb(this,Go.To,Go.Move==FTownNav::Climb)&&HasAuthority():HasAuthority()&&Go.Move==FTownNav::Climb&&GetVelocity().Size()<40&&FMath::FRand()<.02f){if(S->InStory())UE_LOG(LogTemp,Display,TEXT("STORY SOAK is lifted over a climb, %s to %s"),*Sole.ToCompactString(),*Go.To.ToCompactString());SetActorLocation(Go.To+FVector(0,0,95),false,nullptr,ETeleportType::TeleportPhysics);}}AddMovementInput((Point-GetActorLocation()).GetSafeNormal2D(),1);Facing=Point+FVector(0,0,100);}
  float Quick=9;if(Foe)Facing=FMath::FRand()<.7f?Foe->SkullPoint():Foe->Chest();if(Foe&&S->InStory())SoakAim(this,S,Foe,Facing,Quick);
  PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(),(Facing-Eye->GetComponentLocation()).Rotation(),Dt,Quick));
  if(Foe&&(Shoot-=Dt)<=0){int32 Pick=Gap<650?3:Gap>1500?2:5;FParse::Value(FCommandLine::Get(),TEXT("SoakGun="),Pick);for(int32 Try:{Pick,5,3,2})if(Owned&(1<<Try)&&(!Spare(Try)||*Spare(Try)>0||(Tool==Try&&Clip>0))){Pick=Try;break;}if(Tool!=Pick&&Runs%5==0)Use(30+Pick,Aim);Runs++;Shoot=.16f;}
  AutoFire=Armed;
  // It pays like a player does, with the number the page sends, and writes "bought" only when the cash fell and something changed hands. Two refusals and it leaves that offer alone at this stop.
  static TMap<int32,int32> No;const auto Goods=[this]{return FString::Printf(TEXT("%d %d %d %d %d %d %d %d %d"),Owned,Perks,Mods,Rank,Forge,PerkRanks,Loads,Shells+Carbine+Cells,Life);};
  if(!HasAuthority()){static float Ask=0;if(AtCrate()&&(Ask-=Dt)<=0){Ask=1;for(int32 i:{1,2,4,6,5,18,17,14,13,8,9,11,12,10}){int32& Times=No.FindOrAdd(S->District*100+i);const FOffer Deal=Offer(this,i);if(Times<2&&Deal.Open&&Stocked(this,i)&&Cash>=Deal.Price){Times++;Use(BuyCode(i),Aim);UE_LOG(LogTemp,Display,TEXT("SOAK guest asks for %s, %d of %d"),*Deal.Name,Deal.Price,Cash);break;}}}} // a guest asks and sees the answer later
  else if(AtCrate())for(int32 i:{1,2,4,6,5,18,17,14,13,8,9,11,12,10,7,3,15,16,19,24,25,26,27}){const int32 Key=S->District*100+i;if(No.FindRef(Key)>=2||(i>=24&&LoadBits(Loads,Tool)&&LoadKind(LoadBits(Loads,Tool))!=i-23))continue;const FOffer Deal=Offer(this,i);const bool Refill=(i==1&&Shells>12&&Owned&8)||(i==2&&Carbine>60&&Owned&32)||(i==3&&Cells>8&&Owned&16);if(Deal.Open&&Stocked(this,i)&&!Refill&&Cash>=Deal.Price){const int32 Had=Cash;const FString Before=Goods();Use(BuyCode(i),Aim);const bool Paid=Had-Cash==Deal.Price,Got=Before!=Goods();
   if(Paid&&Got){UE_LOG(LogTemp,Display,TEXT("SOAK bought %s for %d at %.0fs wave %d, %d left"),*Deal.Name,Deal.Price,Time,S->Wave,Cash);}else{No.FindOrAdd(Key)++;UE_LOG(LogTemp,Error,TEXT("SOAK REFUSED offer %d %s for %d in town %d: paid %d, goods %d"),i,*Deal.Name,Deal.Price,S->District,Had-Cash,int(Got));}break;}}
  if(Time>Due){
   static float Every=0;if(Every==0){Every=6;FParse::Value(FCommandLine::Get(),TEXT("SoakEvery="),Every);}Due=Time+Every;int32 Moods[10]={},Horde=0,Jammed=0;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Health>0){Moods[Z->Mood]++;Horde+=Z->Horde;Jammed+=Z->Stuck>1.5f;}
   UE_LOG(LogTemp,Display,TEXT("SOAK %3.0fs phase %d wave %d clock %.0f cash %d left %d | alive %d horde %d jammed %d | lie %d wait %d feed %d roam %d alert %d search %d hunt %d hit %d stagger %d | kills %d heat %.2f | %.0f fps worst %.0f ms, game %.1f draw %.1f gpu %.1f | spawned %d exposed %d"),Time,S->Phase,S->Wave,S->Clock,Cash,S->HordeRemaining,Alive,Horde,Jammed,Moods[0],Moods[1],Moods[2],Moods[3],Moods[4],Moods[5],Moods[6],Moods[7],Moods[8],S->Kills,S->Heat,Frames/FMath::Max(.01,FPlatformTime::Seconds()-Began),Worst*1000,FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime),FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),S->Spawned,S->Exposed);Frames=0;Worst=0;
   if(FParse::Param(FCommandLine::Get(),TEXT("SoakLook")))PC->ConsoleCommand(TEXT("shot showui"));
  }
  if(Time>Length){UE_LOG(LogTemp,Display,TEXT("SOAK DONE peak %d spawned %d exposed %d kills %d xp %d"),Peak,S->Spawned,S->Exposed,S->Kills,XP);PC->ConsoleCommand(TEXT("quit"));}
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("LitTest"))){
  float Time=GetWorld()->GetTimeSeconds();
  if(GetNetMode()==NM_Standalone&&S->District==6&&Time<1.3&&FParse::Param(FCommandLine::Get(),TEXT("DistrictSurvey")))SetActorLocation(FVector(-4100,-5190,103),false,nullptr,ETeleportType::TeleportPhysics); if(GetNetMode()==NM_Standalone&&S->District==6&&Time<1.3&&FParse::Param(FCommandLine::Get(),TEXT("ForestView")))SetActorLocation(FVector(6100,5480,103),false,nullptr,ETeleportType::TeleportPhysics);
  if(GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("TownTour"))){
   // Development tour: hold the eye at each "name x y z yaw pitch [command; command]" line of -TourFile, record a frame and its average cost, then quit.
   static TArray<TArray<FString>> Stops;static bool Read=false;if(!Read){Read=true;FString Path;TArray<FString> Lines;FParse::Value(FCommandLine::Get(),TEXT("TourFile="),Path);FFileHelper::LoadFileToStringArray(Lines,*Path);for(const auto& L:Lines){TArray<FString> V;L.ParseIntoArrayWS(V);if(V.Num()>=6)Stops.Add(V);}}
   const float Each=2.2f;const int32 Stop=FMath::FloorToInt((Time-3.f)/Each);const float Part=Time-3.f-Stop*Each;
   static int32 Last=-1,Frames=0;static double Began=0;static bool Taken=false;Immunity=2;
   if(Stop>=Stops.Num())PC->ConsoleCommand(TEXT("quit"));
   else if(Stop>=0){
    const auto& Q=Stops[Stop];const auto N=[&](int32 i){return FCString::Atod(*Q[i]);};
    GetCharacterMovement()->SetMovementMode(MOVE_Flying);GetCharacterMovement()->Velocity=FVector::ZeroVector;SetActorEnableCollision(false);SetActorLocation(FVector(N(1),N(2),N(3)),false,nullptr,ETeleportType::TeleportPhysics);
    PC->SetControlRotation(FRotator(N(5),N(4),0));
    if(Stop!=Last){Last=Stop;Taken=false;Frames=0;FString Say;for(int32 i=6;i<Q.Num();i++)Say+=Q[i]+TEXT(" ");TArray<FString> Each_;Say.ParseIntoArray(Each_,TEXT(";"));for(auto C:Each_){C.TrimStartAndEndInline();if(C.RemoveFromStart(TEXT("look "))){GraphicsPreset=FMath::Clamp(FCString::Atoi(*C),0,3);ApplyPresentation();}else PC->ConsoleCommand(C);}} // console commands may follow a stop, with ; between them; "look 1" is the graphics preset
    if(FParse::Param(FCommandLine::Get(),TEXT("CleanFrame"))){if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;View->SetVisibility(false,true);}
    if(Part>.9f){if(!Frames)Began=FPlatformTime::Seconds();Frames++;}
    if(Part>1.8f&&!Taken){Taken=true;UE_LOG(LogTemp,Display,TEXT("TOWN TOUR %02d %s %.0f fps gpu %.1f draw %.1f game %.1f"),Stop,*Q[0],(Frames-1)/FMath::Max(.001,FPlatformTime::Seconds()-Began),FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),FPlatformTime::ToMilliseconds(GRenderThreadTime),FPlatformTime::ToMilliseconds(GGameThreadTime));PC->ConsoleCommand(TEXT("shot"));}
   }
  }
  if(GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("FloorChase"))&&S->TownNav.IsValid()){
   // Hide on every marked floor in turn and see whether a pack arrives. -ChasePart=i/n runs a share of the posts.
   static TArray<FVector> Posts;static int32 Post=-1,Good=0,Late=0;static float Until=0;static TArray<TWeakObjectPtr<AHollow>> Pack;Immunity=2;Life=100;S->Phase=0;S->Clock=90;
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
  if(GetNetMode()==NM_Client&&FParse::Param(FCommandLine::Get(),TEXT("GunTest"))){
   // A guest shoots whatever comes close, to show that awards reach it.
   AHollow* Foe=nullptr;double Gap=2500;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Health>0&&Z->Sees(this)){const double G=FVector::Dist(Z->GetActorLocation(),GetActorLocation());if(G<Gap){Gap=G;Foe=*Z;}}
   AutoFire=Foe!=nullptr;if(Foe)PC->SetControlRotation((Foe->SkullPoint()-Eye->GetComponentLocation()).Rotation());
   static float Report=5;if(Time>Report){Report=Time+5;UE_LOG(LogTemp,Display,TEXT("GUN TEST guest xp %d, last award %d, headshots %d, kills %d"),XP,XpSum,Headshots,Eliminations);}
  }
  if(GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("GunTest"))){
   // Two heads in line, one body, then a full magazine: checks experience and measures the climb.
   static int32 Stage=0;static float Next=3,Began=0,Top=0;static int32 Fired=0;static TArray<TWeakObjectPtr<AHollow>> Line;Immunity=2;Choice=9;S->Phase=0;S->Clock=90;
   const auto Place=[&](float Away,int32 Sort){auto Z=GetWorld()->SpawnActor<AHollow>(GetActorLocation()+FVector(Away,0,10),FRotator(0,180,0));if(Z){Z->Kind=Sort;Z->Variation=0;Z->Make();Z->SetActorTickEnabled(false);Line.Add(Z);}};
   const auto Clear=[&]{for(auto& Z:Line)if(Z.IsValid())Z->Destroy();Line.Reset();};
   const auto Look=[&](FVector To){PC->SetControlRotation((To-Eye->GetComponentLocation()).Rotation());return PC->GetControlRotation();};
   const auto Check=[&](const TCHAR* What,int32 Got,int32 Want){UE_LOG(LogTemp,Display,TEXT("GUN TEST %s %s: %d, expected %d"),What,Got==Want?TEXT("PASS"):TEXT("FAIL"),Got,Want);};
   static int32 Was=0;
   if(Time>Next){
    if(Stage==0){Clear();Place(330,0);Place(450,0);Next=Time+.35f;Stage++;}
    else if(Stage==1){Was=XP;const FVector Eyes=Eye->GetComponentLocation(),A=Line[0]->SkullPoint();Line[1]->SetActorLocation(Line[1]->GetActorLocation()+Eyes+(A-Eyes)*1.35-Line[1]->SkullPoint(),false,nullptr,ETeleportType::TeleportPhysics);Next=Time+.2f;Stage=10;}
    else if(Stage==10){Use(1,Look(Line[0]->SkullPoint()));Check(TEXT("collateral"),XP-Was,110);Next=Time+.2f;Stage=2;}
    else if(Stage==2){PC->ConsoleCommand(TEXT("shot showui"));Next=Time+2.5f;Stage++;}
    else if(Stage==3){Clear();Place(330,4);Next=Time+.35f;Stage++;}
    else if(Stage==4){Was=XP;Use(1,Look(Line[0]->Chest()));Check(TEXT("body hit"),XP-Was,10);Next=Time+.3f;Stage++;}
    else if(Stage==5){Was=XP;Use(1,Look(Line[0]->SkullPoint()));Check(TEXT("head shot"),XP-Was,30);Next=Time+.25f;Stage++;}
    else if(Stage==6){PC->ConsoleCommand(TEXT("shot showui"));Next=Time+.5f;Stage=20;}
    // The twelfth kill starts double cash, and an explosion kills without a direct hit. Both must pay the player what the team gets.
    else if(Stage==20||Stage==22){Clear();Place(330,0);if(Stage==22)Place(450,0);Next=Time+.35f;Stage++;}
    else if(Stage==21||Stage==23){
     const bool Blast=Stage==23;const int32 Team=S->Points,Mine=Personal,Down=Eliminations;if(Blast){Owned|=61;Tool=4;Clip=8;ReloadTime=0;Line[0]->Health=Line[1]->Health=10;Line[1]->SetActorLocation(Line[1]->GetActorLocation()+FVector(0,150,0),false,nullptr,ETeleportType::TeleportPhysics);}else{S->Kills=11;S->Bonus=0;}
     Use(1,Look(Blast?Line[0]->Chest():Line[0]->SkullPoint()));Check(Blast?TEXT("explosion kills"):TEXT("twelfth kill"),Eliminations-Down,Blast?2:1);Check(Blast?TEXT("explosion score"):TEXT("twelfth kill score"),Personal-Mine,S->Points-Team);
     if(!Blast)PC->ConsoleCommand(TEXT("shot showui"));Next=Time+.8f;Stage=Blast?7:22;}
    else if(Stage==7){Clear();static const int32 Guns[]={2,3,5};static int32 Which=0;if(Which>2){UE_LOG(LogTemp,Display,TEXT("GUN TEST DONE"));PC->ConsoleCommand(TEXT("quit"));Next=1e9f;}
     else{Owned|=61;Rounds[2]=12;Rounds[3]=6;Rounds[5]=30;Tool=Guns[Which++];Clip=Rounds[Tool];ReloadTime=0;Life=100;PC->SetControlRotation(FRotator(0,0,0));Next=Time+1;Stage++;}}
    else if(Stage==8){AutoFire=true;Began=Time;Top=0;Fired=Clip;Next=Time;Stage++;}
    else if(Stage==9){const double Up=FRotator::NormalizeAxis(PC->GetControlRotation().Pitch);Top=FMath::Max(Top,float(Up));static float Side=0;Side=Time-Began<.05f?0:FMath::Max(Side,FMath::Abs(float(FRotator::NormalizeAxis(PC->GetControlRotation().Yaw))));
     if(Clip<=1||Time-Began>6)AutoFire=false;if(!AutoFire&&SinceShot>1.6f){UE_LOG(LogTemp,Display,TEXT("GUN TEST recoil tool %d: %d rounds, climbed %.1f, sideways %.1f, settled at %.1f"),Tool,Fired-Clip,Top,Side,Up);Stage=7;}}
   }
  }
  if(GetNetMode()==NM_Standalone&&S->District==5&&Time<1.3){
   if(FParse::Param(FCommandLine::Get(),TEXT("Cabin")))SetActorLocation(FVector(-637,-790,103),false,nullptr,ETeleportType::TeleportPhysics);
   if(FParse::Param(FCommandLine::Get(),TEXT("Grove")))SetActorLocation(FVector(-1110,1710,101),false,nullptr,ETeleportType::TeleportPhysics);
  }
  if(FParse::Param(FCommandLine::Get(),TEXT("SurvivorStudy")))SurvivorStudy(Time);
  if(FParse::Param(FCommandLine::Get(),TEXT("TestWalk"))){static float Turn=0,Slow=0;Slow=Life>0&&GetVelocity().Size2D()<60?Slow+Dt:0;if(Slow>.5f){Turn+=70;Slow=0;}AddMovementInput(FRotator(0,20*Time+Turn,0).Vector(),1);} // turns away from whatever it walks into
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
  if(FParse::Param(FCommandLine::Get(),TEXT("LitLocalHost"))&&FParse::Param(FCommandLine::Get(),TEXT("TestAid"))&&Time>8&&Time<24){
   for(TActorIterator<ARunner> Ally(GetWorld());Ally;++Ally)if(*Ally!=this){
    static FVector Up;static float Since=0;S->Clock=60;
    if(!bObserved){Ally->Immunity=0;Ally->Hurt(1000,GetActorLocation());SetActorLocation(Ally->GetActorLocation()+FVector(110,0,0),false,nullptr,ETeleportType::TeleportPhysics);bObserved=true;Use(60,Aim);}
    if(Ally->Life>0&&Helping){Use(61,Aim);Up=Ally->GetActorLocation();Since=Time;UE_LOG(LogTemp,Display,TEXT("REVIVED %d"),Ally->Life);}
    if(Since>0&&Time>Since+3){Since=-1;UE_LOG(LogTemp,Display,TEXT("REVIVED WALK %s moved %.0f mode %d"),FVector::Dist2D(Up,Ally->GetActorLocation())>200?TEXT("PASS"):TEXT("FAIL"),FVector::Dist2D(Up,Ally->GetActorLocation()),int32(Ally->GetCharacterMovement()->MovementMode));PC->ConsoleCommand(TEXT("quit"));}
   }
  }
  if(HasAuthority()&&GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("TestEscape"))&&S->TownNav.IsValid()&&Time>3){
   // Makes the whole Extraction run on foot at walking pace (-Jog for a sprint while the breath lasts), from the start and from each far corner.
   static TArray<FVector> From;static int32 Leg=-1;static TArray<uint16> Cost;static bool On=false;static float Began=0;static int32 Won=0;Immunity=2;Life=100;auto& Nav=*S->TownNav;static float Speed=430;
   if(Leg<0){if(FParse::Param(FCommandLine::Get(),TEXT("Jog")))Speed=560;From.Add(GetActorLocation()-FVector(0,0,90));TArray<uint16> Way;Nav.Search(Nav.Find(S->Lever-FVector(0,0,90),4,200),Way);TArray<FVector> Far=S->Checks;Far.Sort([&](const FVector& A,const FVector& B){const auto K=[&](const FVector& P){const int I=Nav.Find(P,3,90);return I<0||Way[I]==FTownNav::Far?0:int(Way[I]);};return K(A)>K(B);});for(int i=0;i<Far.Num()&&From.Num()<6;i+=6)From.Add(Far[i]);}
   const bool Home=Leg>=0&&S->Primed&&FVector::Dist(GetActorLocation(),S->Exit)<265,Done=Home||(Leg>=0&&S->Clock<.3f);
   if(Leg<0||Done){if(Leg>=0){Won+=Home;UE_LOG(LogTemp,Display,TEXT("ESCAPE TEST from %s: %s, %.1f s left"),*From[Leg].ToCompactString(),Home?TEXT("PASS"):S->Primed?TEXT("FAIL after the lever"):TEXT("FAIL before the lever"),S->Clock);}
    if(++Leg>=From.Num()){UE_LOG(LogTemp,Display,TEXT("ESCAPE TEST DONE district %d: %d of %d"),S->District,Won,From.Num());PC->ConsoleCommand(TEXT("quit"));Leg=0;}
    S->Marathon=false;S->Wave=5;S->Phase=2;S->Clock=60;S->Primed=false;On=false;Cost.Reset();Began=Time;SetActorLocation(From[Leg]+FVector(0,0,92),false,nullptr,ETeleportType::TeleportPhysics);SetActorEnableCollision(false);GetCharacterMovement()->SetMovementMode(MOVE_Flying);}
   if(!Cost.Num()||On!=S->Primed){On=S->Primed;Nav.Search(Nav.Find((On?S->Exit:S->Lever)-FVector(0,0,90),5,220),Cost);}
   FVector Feet=GetActorLocation()-FVector(0,0,92);FTownNav::FStep Go;GetCharacterMovement()->Velocity=FVector::ZeroVector;static FVector Aim2;static bool Going=false;
   if(!Going||FVector::Dist(Feet,Aim2)<12){Going=false;if(Nav.Next(Cost,Feet,Go)){Aim2=Go.To;Going=true;}}
   if(Going){const FVector Way=Aim2-Feet;const double Up=FMath::Abs(Way.Z),Across=Way.Size2D();const bool Steep=Up>FMath::Max(60.,Across*1.2);const double WalkRate=Steep?(Way.Z>0?235:500):Speed;SetActorLocation(Feet+Way.GetClampedToMaxSize(WalkRate*Dt)+FVector(0,0,92),false,nullptr,ETeleportType::TeleportPhysics);}
  }
  if(FParse::Param(FCommandLine::Get(),TEXT("TestLoot"))){ // two players: the guest uses, the host watches what the server allowed
   static float Next=9;static int Turn2=0;static int32 Was=0,Which=-1;static int Bad=0;
   if(!HasAuthority()){if(Time>Next){Next=Time+.6f;const int32 Close=StashNear(S,GetActorLocation());if(Close>=0)Use(100+Close,Aim);if(AtCrate()==1)Use(41,Aim);else if(FVector::Dist2D(GetActorLocation(),S->Depot)<300)Use(45,Aim);}}
   else for(TActorIterator<ARunner> Ally(GetWorld());Ally;++Ally)if(*Ally!=this&&Time>9){
    S->Clock=60;Ally->Immunity=9;Immunity=9;if(Time<Next)break;Next=Time+4;
    const auto Said=[&](const TCHAR* What,bool Ok){Bad+=!Ok;UE_LOG(LogTemp,Display,TEXT("LOOT TEST %s %s cash %d"),What,Ok?TEXT("PASS"):TEXT("FAIL"),Ally->Cash);};
    const auto Put=[&](FVector P){Ally->SetActorLocation(P+FVector(0,0,96),false,nullptr,ETeleportType::TeleportPhysics);Was=Ally->Cash;};
    if(Turn2==1)Said(TEXT("stash"),Which>=0&&(S->Looted>>Which&1)&&Ally->Cash>Was);
    if(Turn2==2)Said(TEXT("stash only once"),Ally->Cash==Was);
    if(Turn2==3)Said(TEXT("crate"),(Ally->Owned&8)!=0);
    if(Turn2==4)Said(TEXT("depot shut"),!(Ally->Perks&1));
    if(Turn2==5){Said(TEXT("depot open"),(Ally->Perks&1)&&Was-Ally->Cash==2625);UE_LOG(LogTemp,Display,TEXT("LOOT TEST DONE %d failed"),Bad);PC->ConsoleCommand(TEXT("quit"));}
    if(Turn2==0){for(int32 i=0;i<S->Stashes.Num();i++)if(S->Stashes[i].Kind==1){Which=i;break;}if(Which>=0)Put(S->Stashes[Which].P);}
    if(Turn2==1)Was=Ally->Cash;
    if(Turn2==2){Ally->Cash=20000;S->Wave=2;Put(Bench+FVector(150,0,0));}
    if(Turn2==3){S->Wave=2;Put(S->Depot);}
    if(Turn2==4){S->Wave=3;Was=Ally->Cash;}
    Turn2++;break;
   }
  }
  if(Time>11&&Choice==2){UE_LOG(LogTemp,Display,TEXT("RUN score %d personal %d endless %d"),S->Points,Personal,int(S->Marathon));Choice++;UE_LOG(LogTemp,Display,TEXT("LIT SYNC wave %d players %d clock %.1f"),S->Wave,S->PlayerArray.Num(),S->Clock);}
  if(FParse::Param(FCommandLine::Get(),TEXT("CycleTest"))&&Time>4.05&&!bRangeSpawned){bRangeSpawned=true;Use(10,Aim);}
  if(Time>5&&Choice==1&&!FParse::Param(FCommandLine::Get(),TEXT("TownTour"))){Choice++;UE_LOG(LogTemp,Display,TEXT("LIT TEST wave %d players %d"),S->Wave,S->PlayerArray.Num());PC->ConsoleCommand(TEXT("shot showui"));}
 }
}
static const TCHAR* ModeDescription(bool Endless){return Endless?TEXT("Clear wave after wave. Each one is bigger and faster."):TEXT("Clear five waves, then reach the exit within 60 seconds.");}
static const TCHAR* DifficultyDescription(int32 Difficulty){
 static const TCHAR* Descriptions[]={TEXT("Slower, weaker infected and smaller waves."),TEXT("Balanced infected speed, damage and numbers."),TEXT("Tougher, faster infected with greater pressure."),TEXT("The strongest infected and largest waves.")};
 return Descriptions[FMath::Clamp(Difficulty,0,3)];
}
#include "UI/LitBridge.inl"
#include "UI/FeatHud.inl"
#include "UI/LineHud.inl"
#include "StoryHud.inl"
#include "UI/SceneQuiet.inl"
#include "UI/MenuStage.inl"
#include "UI/Showcase.inl"
void ALitHUD::DrawHUD(){
 Super::DrawHUD();
 auto P=Cast<ARunner>(GetOwningPawn());auto S=GetWorld()->GetGameState<AField>();if(!Canvas||!P||!S)return;
#ifdef CINEMA_READY
 if(ACinema::Hud(this,Canvas))return;
#endif
 if(StoryDark(P,S,Canvas,true))return;const auto Tale=S->InStory()?S->Tale.Get():nullptr;
 const float W=Canvas->SizeX,H=Canvas->SizeY,F=W/1520.f;
 const auto Paper=Lit::Cream(),Gold=Lit::Ember(),Mint=Lit::Teal(),Muted=Lit::Dim();
 // Same fonts as the menus: the condensed one for calls and numbers, the plain one for the rest.
 const auto Face=[&](float Scale){auto Type=Lit::Font(Scale>=1.9f?Lit::EFace::Head:Lit::EFace::Bold,Scale*(Scale>=1.9f?19.f:14.6f)*F*1520/1920,Scale>=1.9f?20:10);return Type;};
 // The canvas refuses to draw without a font asset, even when it is told which file to use.
 static TStrongObjectPtr<UFont> Plain;if(!Plain.IsValid()){Plain.Reset(NewObject<UFont>(GetTransientPackage()));Plain->FontCacheType=EFontCacheType::Runtime;}
 auto Text=[&](const FString& A,float X,float Y,float Scale,FLinearColor C){
  if(A.IsEmpty())return;FCanvasTextItem Item(FVector2D(X*W,Y*H),FText::FromString(A),Face(Scale),C);Item.Font=Plain.Get();Item.BlendMode=SE_BLEND_Translucent;Item.EnableShadow(FLinearColor(0,0,0,.8f*C.A),FVector2D(1,2)*FMath::Max(1.f,F*.8f));Canvas->DrawItem(Item);};
 auto Rect=[&](float X,float Y,float Width,float Height,FLinearColor Color){DrawRect(Color,W*X,H*Y,W*Width,H*Height);};
 auto Centered=[&](const FString& A,float X,float Y,float Scale,FLinearColor C){Text(A,X-float(Lit::Measure(A,Face(Scale)).X)/W*.5f,Y,Scale,C);};
 if(S->District<0||S->Phase>=3)return;
 if(const auto& Mine=Dread();Mine.Fear>.45f){ // the edges darken as it gets worse, and take on blood with each heartbeat
  const bool Still=Lit::Calm();const float Deep=FMath::SmoothStep(.45f,1.f,Mine.Fear),Red=(Still?.35f:Mine.Beat)*FMath::Max(Deep,Mine.Low);
  for(int i=0;i<16;i++){const FLinearColor Edge(.17f*Red,.001f,.001f,(16-i)*.0021f*Deep*(1+.7f*Red));const float A=.011f*i+.012f;DrawRect(Edge,0,0,W,H*A);DrawRect(Edge,0,H-H*A,W,H*A);DrawRect(Edge,0,0,W*A*.72f,H);DrawRect(Edge,W-W*A*.72f,0,W*A*.72f,H);}
 }
 if(P->DamageTime>0){
  for(int i=0;i<20;i++){
   float A=(20-i)*.002f*P->DamageTime;
   FLinearColor Edge(.39,.005,.001,A);
   DrawRect(Edge,0,0,W,H*(.009*i+.01));DrawRect(Edge,0,H-H*(.009*i+.01),W,H*(.009*i+.01));
   DrawRect(Edge,0,0,W*(.006*i+.01),H);DrawRect(Edge,W-W*(.006*i+.01),0,W*(.006*i+.01),H);
  }
 }
 if(P->Menu!=0)return; // the menus show what matters while they are open
#ifndef CINEMA_READY
 if(Tale&&Tale->Scene){StoryStandIn(S,Canvas);return;}
#endif
 // These sit against the sky, so each line gets a dark plate.
 const auto Plated=[&](const FString& A,float Y,float Scale,FLinearColor C){const FVector2D Size(Lit::Measure(A,Face(Scale)));Rect(.5f-float(Size.X)/W*.5f-.008f,Y-.003f,float(Size.X)/W+.016f,float(Size.Y)/H+.006f,FLinearColor(.006f,.008f,.01f,.62f));Centered(A,.5,Y,Scale,C);};
 const Lit::FLine Rail=Lit::LineOf(P);const bool Called=Rail.Riding||Rail.Cleared,Seated=Rail.Riding||(Rail.Cleared&&Rail.Aboard);const float Low=Rail.On?.024f:0; // Transit: the line runs along the top, and the rest makes room
 if(!Tale)Plated(FString::Printf(TEXT("%s   %d    /    YOU  %d    /    x%d"),S->Marathon?TEXT("ENDLESS"):TEXT("TEAM"),S->Points,P->Personal,FMath::Max(1,S->Combo)),.04+Low,1.23,Gold);
 int Place=1;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Rating()>P->Rating())Place++;if(!Tale)Plated(FString::Printf(TEXT("#%d  |  %d%% ACC  |  %d KILLS  |  %d RATING"),Place,P->Accuracy(),P->Eliminations,P->Rating()),.077+Low,1.06,Mint);if(S->Bonus>0)Plated(FString::Printf(TEXT("DOUBLE CASH    %.0fs"),S->Bonus),Rail.On?.222:.111,1.28,Mint);
 if(P->Rank)Text(FString::Printf(TEXT("DAMAGE  +%d%%"),FMath::RoundToInt(100*RankGain(P->Rank)-100)),.817,.835,1.05,Mint);
 if(P->Life<=0){if(P->Bleed>0)Centered(FString::Printf(TEXT("DOWN    %.0fs     /     REVIVE %.0f%%"),P->Bleed,P->Aid*40),.5,.61,1.65,Gold);else if(!Tale){Centered(TEXT("YOU ARE BACK ONCE THIS WAVE IS CLEARED"),.5,.61,1.65,Gold);if(!S->Depot.IsZero())Centered(FString::Printf(TEXT("A teammate can buy you back at the supply depot for $%d"),BackPrice(S)),.5,.65,1.25,Paper);}}
 int32 Mates=0,Fallen=0;
 for(TActorIterator<ARunner> Other(GetWorld());Other;++Other)if(*Other!=P){
  if(Other->Life>0||Other->Bleed<=0)Text(Other->Life>0?FString::Printf(TEXT("%s  LV %d    %d HP"),*Other->DisplayName,Other->Level,Other->Life):FString::Printf(TEXT("%s    OUT THIS WAVE"),*Other->DisplayName),.033,.782-.028*Mates++,1.16,Other->Life>0?Mint:Muted);
  else Centered(FString::Printf(TEXT("%s DOWN   %dm   /   Hold %s nearby   %.0f%%"),*Other->DisplayName,int(FVector::Dist(P->GetActorLocation(),Other->GetActorLocation())/100),*Lit::KeyName(Lit::Revive),Other->Aid*40),.5,.68-.036*Fallen++,1.48,Gold);
 }
 if(const auto Mate=FallenMate(P,S);Mate&&!S->Depot.IsZero()&&!AtDepotDoor(P,S))Centered(FString::Printf(TEXT("BUY %s BACK AT THE DEPOT   $%d   /   "),*Mate->DisplayName,BackPrice(S))+Lit::WayTo(P,S->Depot),.5,.68-.036*Fallen,1.3,P->Cash>=BackPrice(S)?Gold:Muted*1.6f);
 if(S->Phase==0&&!Called&&!Tale&&MiddleFree(0))Centered(FString::Printf(TEXT("WAVE %d IN %d"),S->Wave+1,FMath::CeilToInt(S->Clock)),.5,.18,2.0,Gold);
 auto Line=[&](float X,float Y,float Width,float Height,FLinearColor C){DrawRect(C,W*X,H*Y,W*Width,H*Height);};
 Line(.031,.049,.0023,.055,Gold);
 Text(Tale?S->Phase==1&&Tale->Now().Kind!=Story::KStand?FString::Printf(TEXT("CHAPTER %d    /    %d LEFT"),Tale->Chapter+1,S->HordeRemaining):FString::Printf(TEXT("CHAPTER %d"),Tale->Chapter+1):Called?FString(Rail.Riding?TEXT("ON THE NIGHT LINE"):TEXT("RUN FOR THE TRAIN")):S->Phase==0?FString::Printf(TEXT("NEXT WAVE    /    %d s"),FMath::CeilToInt(S->Clock)):S->Phase==1?FString::Printf(TEXT("WAVE %d    /    %d LEFT"),S->Wave,S->HordeRemaining):FString::Printf(TEXT("ESCAPE    /    %d s"),FMath::CeilToInt(S->Clock)),.042,.041,1.52,Paper);
 Text(FString::Printf(TEXT("%s   /   %s"),Maps[S->District],DifficultyNames[S->Difficulty]),.042,.081,1.04,FLinearColor(.69,.74,.77));
 if(P->ShowFPS&&S->District==6)Text(FString::Printf(TEXT("%.0f FPS"),1.f/FMath::Max(P->FrameSeconds,.001f)),.89,.04,1.1,Mint);
 const float Now=GetWorld()->GetTimeSeconds();
 Text(FString::Printf(TEXT("HP  %d%s"),FMath::Max(0,P->Life),P->Perks&2?TEXT("    ARMOR"):TEXT("")),.032,.882,1.24,Paper);
 Line(.033,.918,.142,.006,FLinearColor(.02,.02,.02,.72));
 Line(.033,.918,.142*FMath::Clamp(P->Life/float(MostLife(P)),0.f,1.f),.006,P->Life>30?Paper:Gold);
 Text(FString::Printf(TEXT("XP  %d"),P->XP),.032,.932,1.24,FLinearColor(1,.86,.22));
 // Cash is the point of every kill, so it is the largest number on screen.
 Text(FString::Printf(TEXT("$%d"),P->Cash),.032,.818,2.5,Mint);
 if(LastCash>=0&&P->Cash!=LastCash){Gain=P->Cash>LastCash?(Now<GainUntil&&Gain>0?Gain:0)+P->Cash-LastCash:P->Cash-LastCash;GainUntil=Now+1.3f;}
 LastCash=P->Cash;
 if(Now<GainUntil&&Gain)Text(FString::Printf(TEXT("%s$%d"),Gain>0?TEXT("+"):TEXT("-"),FMath::Abs(Gain)),.135,.83,1.6,(Gain>0?Gold:Muted*1.7f).CopyWithNewOpacity(FMath::Clamp((GainUntil-Now)*2,0.f,1.f)));
 // Call out the start and end of each wave.
 if(Tale){LastPhase=S->Phase;LastWave=S->Wave;}
 if(S->Phase!=LastPhase||S->Wave!=LastWave){
  if(S->Phase==1){Banner=FString::Printf(TEXT("WAVE %d"),S->Wave);BannerNote=S->BossWave(S->Wave)?FString(TEXT("Something big is coming.")):FString::Printf(TEXT("%d infected"),S->HordeTarget());BannerUntil=Now+2.6f;}
  else if(LastPhase==1&&S->Phase==0&&S->Wave>0){Banner=S->Transit&&S->Wave%LineRounds==0?FString(Maps[S->District])+TEXT(" CLEARED"):FString(TEXT("WAVE CLEARED"));BannerNote=FString::Printf(TEXT("$%d bonus"),300+100*S->Wave);BannerUntil=Now+2.6f;}
  LastPhase=S->Phase;LastWave=S->Wave;
 }
 if(Now<BannerUntil&&P->Menu==0&&MiddleFree(1)){const float A=FMath::Clamp((BannerUntil-Now)*1.5f,0.f,1.f);Centered(Banner,.5,.27,4.f,Gold.CopyWithNewOpacity(A));Centered(BannerNote,.5,.375,1.6f,Paper.CopyWithNewOpacity(A));}
 Text(P->Status,.034,.12,1.17,Gold);
 // Keep the current job visible and place a small world marker on the target
 // when it is in view. Distance and turn direction remain visible off screen.
 FVector Objective=Bench;FString TargetName=TEXT("SUPPLY CRATE");FString Task,How;bool Urgent=false;
 if(S->DepotOpen()&&FVector::Dist2D(P->GetActorLocation(),S->Depot)<FVector::Dist2D(P->GetActorLocation(),Bench)){Objective=S->Depot;TargetName=TEXT("SUPPLY DEPOT");}
 const bool Leader=P->HasAuthority();const FString OpenKey=Lit::KeyName(Lit::Crate),WaveKey=Lit::KeyName(Lit::CallWave);
 // The cheapest gun or upgrade still for sale is what to save for next.
 FOffer Goal;for(int32 i=1;i<(S->Transit?20:16);i++){if(((S->Transit||Tale||P->AtCrate())&&!Stocked(P,i))||(i<4&&P->Owned&(1<<(i==1?3:i==2?5:4)))||(i==8&&WindsUsed(P)))continue; // no refills, and nobody is told to buy a second wind twice
  const FOffer Deal=Offer(P,i);if(Deal.Open&&(!Goal.Price||Deal.Price<Goal.Price))Goal=Deal;}
 const bool Afford=Goal.Price&&P->Cash>=Goal.Price;
 if(StoryTask(P,S,Objective,TargetName,Task,How,Urgent));
 else if(Lit::LineTask(P,S,Rail,Objective,TargetName,Task,How))Urgent=!Rail.Aboard;
 else if(S->Phase==2){const bool Start=!S->Primed&&!S->Lever.IsZero();Objective=Start?S->Lever:S->Exit;TargetName=Start?S->LeverName:S->ExitName;Task=Start?S->LeverTask:S->ExitTask;How=Start?TEXT("Get there first, then run for the way out."):TEXT("Reach the marker before time runs out.");Urgent=true;}
 else if(S->Phase==0){
  Task=Afford?TEXT("BUY AN UPGRADE"):TEXT("GET READY");
  How=FString::Printf(TEXT("%s at the crate to buy."),*OpenKey);if(S->Public||Leader)How+=TEXT(" ")+WaveKey+(S->Public?TEXT(" votes to start."):TEXT(" starts the wave."));
 }else{
  Task=FString::Printf(TEXT("KILL THEM ALL: %d LEFT"),S->HordeRemaining);How=Afford?TEXT("You can afford something at the crate."):TEXT("Head shots pay more.");
  // The last few can be anywhere in the district, so point straight at the closest.
  if(const AHollow* Big=S->Chief.Get();IsValid(Big)&&Big->Health>0){const auto& Who=ChiefOf(Big);Task=FString(TEXT("KILL "))+Who.Name;How=Who.Tip;Objective=Big->GetActorLocation();TargetName=Who.Name;Urgent=true;}
  else if(S->HordeRemaining<=5){
   double Near=1e9;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Health>0){const double Gap=FVector::Dist(Z->GetActorLocation(),P->GetActorLocation());if(Gap<Near){Near=Gap;Objective=Z->GetActorLocation();TargetName=TEXT("INFECTED");How=TEXT("Hunt down the last ones.");}}
  }
 }
 const FVector To=Objective-P->GetActorLocation();
 const float Turn=FMath::FindDeltaAngleDegrees(float(PlayerOwner->GetControlRotation().Yaw),float(To.Rotation().Yaw));
 const TCHAR* Direction=FMath::Abs(Turn)<12?TEXT("AHEAD"):FMath::Abs(Turn)>165?TEXT("BEHIND"):Turn>0?TEXT("RIGHT"):TEXT("LEFT");
 const FLinearColor ObjectiveColor=Urgent?Gold:Mint;
 DrawRect(FLinearColor(.005,.012,.017,.8),W*.675,H*.075,W*.303,H*.178);
 Line(.675,.075,.0026,.178,ObjectiveColor);
 Text(Tale?FString(TEXT("CAMPAIGN  /  "))+Story::ChapterName(Tale->Chapter):Rail.On?Called?TEXT("NEXT STOP  /  ")+Lit::StopName(Rail.Next):FString::Printf(TEXT("ROUND %d OF %d  /  WAVE %d"),Rail.Round,LineRounds,FMath::Max(1,S->Phase==0?S->Wave+1:S->Wave)):S->Marathon?FString::Printf(TEXT("ENDLESS  /  WAVE %d"),FMath::Max(1,S->Phase==0?S->Wave+1:S->Wave)):S->Phase==2?FString(TEXT("ESCAPE")):FString::Printf(TEXT("WAVE %d OF 5, THEN ESCAPE"),FMath::Min(5,S->Phase==0?S->Wave+1:S->Wave)),.686,.083,.95,Muted*1.5f);
 Text(Task,.686,.108,1.5,ObjectiveColor);
 Text(How,.686,.147,1.24,Paper);
 if(!Seated)Text(FString::Printf(TEXT("%s  %dm  /  %s"),*TargetName,int32(FMath::RoundToInt(To.Size2D()*.01)),Direction),.686,.182,1.2,Gold);
 if(S->Phase!=2&&Goal.Price)Text(Afford?FString::Printf(TEXT("CAN BUY  %s"),*Goal.Name):FString::Printf(TEXT("SAVING FOR  %s   $%d / $%d"),*Goal.Name,P->Cash,Goal.Price),.686,.217,1.02,Afford?Mint:Paper);
 if(Lit::Prefs().MiniMap&&!Rail.Riding){ // there is no map of the tunnel
  const float R=W*.061f;const FVector2D Mid(W*.034f+R,H*.165f+R);DrawMiniMap(Canvas,P,S,Objective,ObjectiveColor,Mid,R);
  const FString Here=Lit::PlaceName(P);static FString Was;static float Since=-9;if(Here!=Was){Was=Here;Since=Now;}
  if(!Here.IsEmpty()){const float New=FMath::Clamp(1-(Now-Since-1.2f)/.8f,0.f,1.f);const FVector2D Size(Lit::Measure(Here,Face(1.32f)));const float X=float(Mid.X)/W,Y=float(Mid.Y+R*1.12f)/H;Rect(X-float(Size.X)/W*.5f-.007f,Y-.002f,float(Size.X)/W+.014f,float(Size.Y)/H+.004f,FLinearColor(.006f,.008f,.01f,.68f));Centered(Here,X,Y,1.32f,Lit::Mix(Paper,Gold,New));}
 }
 // Say what the crate does when standing at it.
 if(P->Menu==0&&P->Life>0){
  const auto Prompt=[&](const FString& Top,const FString& Below,FLinearColor C){Rect(.33,.765,.34,.09,FLinearColor(.005,.012,.017,.8));Centered(Top,.5,.773,1.35,C);Centered(Below,.5,.811,1.25,Paper);};
  const int32 Near=StashNear(S,P->GetActorLocation());const int32 Shop=P->AtCrate();bool Can=true;int32 Amount=0,Slot=0;
  if(P->LootFor>0)Centered(P->LootSaid,.5,.70,1.7f,Mint.CopyWithNewOpacity(FMath::Min(1.f,P->LootFor)));
  FString Top_,Below_;if(const auto Mate=BuyBackReady(P,S)){
   const int32 Cost=BackPrice(S);const bool Rich=P->Cash>=Cost;Prompt(Rich?Lit::KeyName(Lit::Revive)+FString::Printf(TEXT("  -  Buy %s back for $%d"),*Mate->DisplayName,Cost):FString::Printf(TEXT("Buy %s back for $%d"),*Mate->DisplayName,Cost),Rich?FString(TEXT("Back on their feet right here, at full health.")):FString::Printf(TEXT("You need $%d more."),Cost-P->Cash),Rich?Gold:Muted*1.6f);}
  else if(StoryPrompt(P,S,Top_,Below_))Prompt(OpenKey+TEXT("  -  ")+Top_,Below_,Gold);
  else if(Near>=0&&!(S->Looted&(1ull<<Near))){const FString What=StashHolds(P,S->Stashes[Near],Can,Amount,Slot);Prompt(Can?OpenKey+TEXT("  -  Take from the stash"):FString(TEXT("Stash")),What,Can?Gold:Muted*1.6f);}
  else if(Near>=0&&P->LootFor<=0)Prompt(TEXT("Empty stash"),TEXT("It refills when the wave is cleared."),Muted*1.6f);
  else if(Shop&&P->SinceShot>1.5f&&(!Called||(((Shop==2?S->Depot:Shop==3?S->Armory:Shop==4?S->Clinic:FVector(Bench))-P->GetActorLocation()).GetSafeNormal2D()|P->GetControlRotation().Vector())>.6))Prompt(OpenKey+(Shop==2?TEXT("  -  Open the supply depot"):Shop==3?TEXT("  -  Open the armory"):Shop==4?TEXT("  -  Open the clinic"):TEXT("  -  Open the supply crate")),Shop==2?TEXT("Everything is a quarter cheaper here."):Shop==3?TEXT("Every gun, rebuild and special round, 20% cheaper."):Shop==4?TEXT("Every perk, every rank and healing, 20% cheaper."):TEXT("Guns, ammo, upgrades and healing."),Gold);
  else if(!S->Depot.IsZero()&&S->Phase<2&&FVector::Dist2D(P->GetActorLocation(),S->Depot)<330&&FMath::Abs(P->GetActorLocation().Z-S->Depot.Z)<260)Prompt(TEXT("Supply depot closed"),Tale?TEXT("Your crate has everything you need."):TEXT("It opens on every other wave."),Muted*1.6f);
 }
 // The other crate, when it is open too.
 if(P->Menu==0&&!Seated&&S->DepotOpen()&&S->Phase==0){const bool Deep=TargetName==TEXT("SUPPLY DEPOT");const FVector Other=Deep?Bench:S->Depot;FVector2D Spot;if(PlayerOwner->ProjectWorldLocationToScreen(Other+FVector(0,0,145),Spot)&&((Spot=P->LensPoint(Spot,FVector2D(W,H))).X>W*.08)&&Spot.X<W*.92&&Spot.Y>H*.265&&Spot.Y<H*.78)Text(FString::Printf(TEXT("%s %dm"),Deep?TEXT("CRATE"):TEXT("DEPOT -25%"),int32(FMath::RoundToInt(FVector::Dist2D(Other,P->GetActorLocation())*.01))),Spot.X/W-.02,Spot.Y/H,1.1,Muted*1.7f);}
 FVector2D Marker;
 if(P->Menu==0&&!Seated&&!StoryTitled(S)&&PlayerOwner->ProjectWorldLocationToScreen(Objective+FVector(0,0,TargetName!=TEXT("INFECTED")?145:40),Marker)&&((Marker=P->LensPoint(Marker,FVector2D(W,H))).X>W*.08)&&Marker.X<W*.92&&Marker.Y>H*.265&&Marker.Y<H*.78){
  const float X=Marker.X,Y=Marker.Y,R=12*F;
  DrawLine(X-R,Y,X,Y-R,ObjectiveColor,1.4*F);DrawLine(X,Y-R,X+R,Y,ObjectiveColor,1.4*F);
  DrawLine(X+R,Y,X,Y+R,ObjectiveColor,1.4*F);DrawLine(X,Y+R,X-R,Y,ObjectiveColor,1.4*F);
  Text(FString::Printf(TEXT("%s %dm"),*TargetName,int32(FMath::RoundToInt(To.Size2D()*.01))),X/W+.012,Y/H-.014,1.25,ObjectiveColor);
 } Text(P->Tool==2?FString(SidearmOf(P->Sidearm).Name).ToUpper():FString(Weapons[P->Tool]),.808,.9,1.38,Paper);
 if(P->Tool>=2){
  Line(.895,.89,.0015,.047,Gold);
  Text(FString::Printf(TEXT("%02d"),P->Clip),.909,.878,2.23,Paper);
 }
 if(P->Tool==4){ // heat, from cool blue to red
  const float Hot=FMath::Clamp(P->Burnt>0?P->Heat:P->HotSeen,0.f,1.f);const bool Over=P->Burnt>0;const FLinearColor Tone=Over?FLinearColor(1,.10f,.04f)*(.65f+.35f*FMath::Sin(Now*16)):Lit::Mix(FLinearColor(.12f,.75f,1),FLinearColor(1,.30f,.04f),FMath::SmoothStep(.35f,.95f,Hot));
  Rect(.808,.9695,.152,.0085,FLinearColor(.01f,.015f,.02f,.78f));Rect(.8088,.971,.1504f*Hot,.0055,Tone.CopyWithNewOpacity(1));
 }
 if(P->Tool==4&&P->Burnt>0)Text(TEXT("OVERHEATED"),.808,.937,1.02,FLinearColor(1,.26f,.10f));
 else if(P->ReloadTime>0)Text(P->Tool==3?TEXT("LOADING SHELLS"):TEXT("RELOADING"),.808,.937,1.02,Gold);
 else if(const int32* Stock=P->Spare(P->Tool)){if(P->Clip==0&&*Stock==0)Text(TEXT("NO AMMO"),.808,.937,1.02,Gold);else Text(FString::Printf(TEXT("%d SPARE"),*Stock),.909,.937,1.02,Muted*1.7f);}
 // A quiet word about the flashlight while it is off. Where it is really dark the words glow, slowly, until it is on.
 if(P->Life>0&&!P->Lamp->IsVisible()){
  const FString Hint=Lit::KeyName(Lit::Torch)+TEXT("  FLASHLIGHT");const float Glow=P->Gloom*(Lit::Calm()?.7f:.5f+.5f*FMath::Sin(Now*3.2f)),Y=P->Tool==4?.948f:.9f+.066f;
  if(Glow>.02f)for(int32 i=0;i<2;i++){FCanvasTextItem Item(FVector2D(.808f*W,Y*H),FText::FromString(Hint),Face(.98f),FLinearColor(1,.80f,.42f,.0f));Item.Font=Plain.Get();Item.BlendMode=SE_BLEND_Translucent;Item.EnableShadow(FLinearColor(1,.55f,.16f,.30f*Glow),FVector2D(i?1.4:-1.4,i?1:-1)*F);Canvas->DrawItem(Item);}
  Text(Hint,.808,Y,.98f,Lit::Mix(Muted*1.45f,FLinearColor(1,.86f,.56f),Glow).CopyWithNewOpacity(.72f+.28f*Glow));
 }
 if(S->Phase==0&&!Called&&!Tale)Text((S->Public&&S->Calls?FString::Printf(TEXT("%s  start wave (%d want it)"),*WaveKey,S->Calls):WaveKey+TEXT("  start wave"))+TEXT("    ")+OpenKey+TEXT("  supply crate    ")+Lit::KeyName(Lit::Slot1)+TEXT("-")+Lit::KeyName(Lit::Slot5)+TEXT("  weapons    ESC  menu"),.335,.937,1.09,Paper);
 // The dot follows the weapon, which leads the camera, and so does the hit marker.
 FVector2D Dot(W*.5,H*.5);const FVector Eyes=P->Eye->GetComponentLocation();
 if(PlayerOwner->ProjectWorldLocationToScreen(Eyes+PlayerOwner->GetControlRotation().Vector()*3000,Dot))Dot=P->LensPoint(Dot,FVector2D(W,H));
 if(P->Zoom<.8&&P->Blocked<.5f){
  DrawRect(FLinearColor(0,0,0,.7),Dot.X-2,Dot.Y-2,4,4);DrawRect(Paper,Dot.X-1.25,Dot.Y-1.25,2.5,2.5);
 }
 // Four white ticks around the point of aim that fade over a second.
 if(P->HitFlash>0){
  const auto Cross=[&](float In,float Out,float Thick,FLinearColor C){for(int32 x:{-1,1})for(int32 y:{-1,1})DrawLine(Dot.X+x*In*F,Dot.Y+y*In*F,Dot.X+x*Out*F,Dot.Y+y*Out*F,C,Thick*F);};
  Cross(5.5f,15.5f,3.6f,FLinearColor(0,0,0,.45f*P->HitFlash));Cross(6,15,2,FLinearColor(1,1,1,P->HitFlash));
 }
 // Experience pops up over the crosshair, swells and settles, then fades.
 if(P->Menu==0){
  const FLinearColor Yellow(1,.86,.22);
  const auto Pop=[&](const FString& A,float Y,float Scale,float Age,float Stay,FLinearColor C){
   const float Alpha=FMath::Clamp((Stay-Age)/.5f,0.f,1.f);if(Alpha<=0)return;
   const float Swell=1+.55f*FMath::Square(1-FMath::Clamp(Age/.16f,0.f,1.f));const auto Type=Face(Scale);const FVector2D Size=FVector2D(Lit::Measure(A,Type))*Swell;
   FCanvasTextItem Item(FVector2D(W*.5f-Size.X*.5f,H*Y-Size.Y*.5f),FText::FromString(A),Type,C.CopyWithNewOpacity(Alpha));Item.Font=Plain.Get();Item.Scale=FVector2D(Swell);Item.BlendMode=SE_BLEND_Translucent;Item.EnableShadow(FLinearColor(0,0,0,Alpha*.8f),FVector2D(1,2)*FMath::Max(1.f,F*.8f));Canvas->DrawItem(Item);};
  if(P->XpSum)Pop(FString::Printf(TEXT("+%d"),P->XpSum),.425f,2.5f,Now-P->XpAt,1.7f,Yellow);
  const int32 Lines=Now<BannerUntil?0:P->Medals.Num();
  for(int32 i=0;i<Lines;i++)Pop(P->Medals[i].Name,.38f-.034f*i,1.5f,Now-P->Medals[i].At,2.f,Paper);
  if(P->Life>0){
   Lit::DrawCallout(Canvas,Plain.Get(),W,H);
  }
  // Each of these draws only when it has something to show.
  DrawBossHud(P,S,W,H,F,Text,Centered,Rect);DrawUpgradeHud(P,S,W,H,F,Text,Centered,Rect);DrawCareerHud(P,S,W,H,F,Text,Centered,Rect);Lit::DrawLuck(P,Centered);Lit::DrawLineHud(P,S,Rail,Canvas,W,H,F,Text,Centered,Rect);Lit::DrawNightHud(P,S,Rail,Canvas,W,H,F,Text,Centered,Rect);
 }
 StoryOver(P,S,Canvas);StoryDark(P,S,Canvas,false);
}
