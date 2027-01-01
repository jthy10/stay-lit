#include "Face.h"
#include "Mocap.h"
#include "Infected.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
namespace Night {
using namespace Story;
// ---- Lips.bin: see Pipeline/Story/voice/LIPS.md
struct FFaceLips {
 static constexpr int32 Wide=12;TArray<uint8> Bytes;TMap<FString,TPair<uint32,uint32>> Lines;float Rate=60; // name to frames and offset
 FFaceLips(){
  if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Ward/Lips.bin")),FILEREAD_Silent)){UE_LOG(LogTemp,Warning,TEXT("FACE Lips.bin is missing: mouths stay shut"));return;}
  auto U16=[&](int64 P){return uint32(Bytes[P])|uint32(Bytes[P+1])<<8;};auto U32=[&](int64 P){return U16(P)|U16(P+2)<<16;};
  if(Bytes.Num()<16||FMemory::Memcmp(Bytes.GetData(),"LIPS",4)||U16(4)!=1||U16(8)!=Wide||U16(6)<1){UE_LOG(LogTemp,Error,TEXT("FACE Lips.bin is not recognised"));Bytes.Reset();return;}
  Rate=U16(6);const uint32 N=U32(12);
  for(uint32 i=0;i<N;i++){
   const int64 P=16+int64(i)*32;if(P+32>Bytes.Num())break;const uint32 Frames=U32(P+20),At=U32(P+24);if(int64(At)+int64(Frames)*Wide>Bytes.Num()){UE_LOG(LogTemp,Error,TEXT("FACE line %u is cut off"),i);continue;}
   ANSICHAR Name[21]={};FMemory::Memcpy(Name,&Bytes[P],20);Lines.Add(FString(ANSI_TO_TCHAR(Name)),{Frames,At});
  }
  UE_LOG(LogTemp,Display,TEXT("FACE %d spoken lines"),Lines.Num());
 }
 bool At(const FString& Line,float Time,float* Out) const{
  const auto L=Lines.Find(Line);if(!L||Time<0)return false;const float F=Time*Rate;const int32 A=FMath::FloorToInt(F),N=L->Key;if(A>=N)return false;const float T=F-A;const uint8* P=&Bytes[L->Value+A*Wide];
  for(int32 i=0;i<Wide;i++)Out[i]=FMath::Lerp(float(P[i]),A+1<N?float(P[i+Wide]):0.f,T)/255.f;return true;
 }
};
static const FFaceLips& FaceLips(){static const FFaceLips L;return L;}
void FaceFeel(EFaceFeel What,float K,float (&M)[FaceCount]){
 auto Add=[&](std::initializer_list<TPair<int32,float>> L){for(auto& P:L)M[P.Key]=FMath::Clamp(M[P.Key]+P.Value*K,0.f,1.f);};
 switch(What){
  case EFaceFeel::Fear:Add({{FcBrowUp,.55f},{FcBrowSad,.55f},{FcOpen,.12f},{FcWide,.22f},{FcFrown,.12f}});break;
  case EFaceFeel::Grief:Add({{FcBrowSad,.95f},{FcFrown,.60f},{FcSquint,.35f},{FcPress,.15f},{FcLower,.10f}});break;
  case EFaceFeel::Anger:Add({{FcBrowDown,.95f},{FcSquint,.45f},{FcSneer,.32f},{FcPress,.25f}});break;
  case EFaceFeel::Relief:Add({{FcBrowSad,.40f},{FcSmile,.38f},{FcOpen,.08f}});break;
  case EFaceFeel::Joy:Add({{FcSmile,.85f},{FcBrowUp,.20f},{FcSquint,.22f},{FcUpper,.12f}});break;
  case EFaceFeel::Pain:Add({{FcBrowDown,.70f},{FcBrowSad,.35f},{FcSquint,.90f},{FcSneer,.45f},{FcWide,.45f},{FcTeeth,.30f}});break;
  default:break;
 }
}
struct FFaceState {
 float Now[FaceCount]={},Mood[FaceCount]={},Look[4]={},Set[FaceCount+5]; // Set: what the component has been told
 float Clock=0,NextBlink=1,Lid=0,LidTime=-1,NextDart=.4f,Breath=0,Loud=0,Slow=0;FVector2D Dart=FVector2D::ZeroVector,Eyes=FVector2D::ZeroVector;FRotator Nod=FRotator::ZeroRotator;
 FRandomStream R;bool Awake=false,Again=false;float Skin[4]={-1,-1,-1,-1};
 FFaceState(){for(float& S:Set)S=0;}
};
static TMap<TWeakObjectPtr<const USkeletalMeshComponent>,FFaceState>& FaceStates(){static TMap<TWeakObjectPtr<const USkeletalMeshComponent>,FFaceState> S;return S;}
static const FName& FaceShape(int32 i){static const TArray<FName> N=[]{TArray<FName> A;for(int32 f=0;f<FaceCount;f++)A.Add(FaceName(f));for(auto T:{TEXT("LookL"),TEXT("LookR"),TEXT("LookU"),TEXT("LookD"),TEXT("Breath")})A.Add(T);return A;}();return N[i];}
static constexpr bool bNewSegal=true; // false: the older Segal again
static USkeletalMesh* OwnBody(uint8 Who){
 if(bNewSegal&&Who==Segal)if(auto B=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Night/Cast/SK_SegalB.SK_SegalB"),nullptr,LOAD_NoWarn);B&&FRig::For(B))return B;
 if(Who==Nobody||Who>=WhoCount)return nullptr;const FString N=FString(TEXT("SK_"))+NameOf(Who);auto A=LoadObject<USkeletalMesh>(nullptr,*FString::Printf(TEXT("/Game/Night/Cast/%s.%s"),*N,*N),nullptr,LOAD_NoWarn);return A&&FRig::For(A)?A:nullptr;
}
bool HasOwnBody(uint8 Who){return OwnBody(Who)!=nullptr;}
float CastScale(uint8 Who){return OwnBody(Who)?1.f:Who==Mia?.72f:Who==Danny?.82f:1.f;}
int32 StandIn(uint8 Who){
 // Nobody, Fields, Tompkins, Claire, Mia, Ruth, Danny, Segal, Barman, PatronA, PatronB, PatronC. 7 is the one Black man among those bodies; no woman there is Black, so Ruth gets her skin below.
 static const int32 Plain[WhoCount]={1,1,7,2,6,6,7,3,3,5,2,1};return Plain[Who<WhoCount?Who:0];
}
bool MakeStandIn(USkeletalMeshComponent* Mesh,uint8 Who){
 static const FLinearColor Cloth[WhoCount]={FLinearColor(.62f,.58f,.54f),FLinearColor(.62f,.58f,.54f),FLinearColor(.50f,.52f,.58f),FLinearColor(.62f,.58f,.54f),FLinearColor(.80f,.50f,.46f),FLinearColor(.42f,.50f,.62f),FLinearColor(.66f,.56f,.38f),FLinearColor(.46f,.38f,.30f),FLinearColor(.50f,.58f,.68f),FLinearColor(.56f,.52f,.40f),FLinearColor(.50f,.40f,.34f),FLinearColor(.56f,.34f,.32f)};
 if(!Mesh)return false;Who=Who<WhoCount?Who:0;Mesh->EmptyOverrideMaterials();if(!MakePerson(Mesh,StandIn(Who),Cloth[Who]))return false;
 if(Who==Ruth||Who==Danny||Who==Tompkins){const FLinearColor Skin=Who==Ruth?FLinearColor(.58f,.34f,.23f):FLinearColor(1.25f,.84f,.64f);for(int32 i=0;i<Mesh->GetNumMaterials();i++)if(auto M=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(i)))M->SetVectorParameterValue(TEXT("Flesh"),Skin);}
 return true;
}
bool MakeCast(USkeletalMeshComponent* Mesh,uint8 Who){
 if(!Mesh||Who==Nobody||Who>=WhoCount||Clips().IsEmpty())return false;auto Asset=OwnBody(Who);
 if(!Asset){// Another healthy person of ours first; the old bodies, whose skin has veins, only when nobody of ours is there.
  static const uint8 Kin[WhoCount][2]={{0,0},{0,0},{0,0},{PatronB,0},{Claire,PatronB},{0,0},{0,0},{Barman,PatronC},{PatronC,PatronA},{PatronC,Barman},{Claire,0},{PatronA,Barman}};for(uint8 K:Kin[Who])if(!Asset&&K)Asset=OwnBody(K);
  UE_LOG(LogTemp,Warning,TEXT("FACE %s has no body yet: %s stands in"),NameOf(Who),Asset?*Asset->GetName():TEXT("an old body"));if(!Asset)return MakeStandIn(Mesh,Who);}
 if(Mesh->GetSkeletalMeshAsset()!=Asset){Mesh->EmptyOverrideMaterials();Mesh->SetSkeletalMeshAsset(Asset);}
 Mesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);Mesh->SetAnimInstanceClass(UInfectedAnim::StaticClass());Mesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;Mesh->bReceivesDecals=false;
 for(int32 i=0;i<Mesh->GetNumMaterials();i++)if(auto M=Mesh->GetMaterial(i);M&&!Cast<UMaterialInstanceDynamic>(M))Mesh->SetMaterial(i,UMaterialInstanceDynamic::Create(M,Mesh));
 for(auto It=FaceStates().CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();
 auto& S=FaceStates().Add(Mesh,FFaceState());S.R.Initialize(int32(Mesh->GetUniqueID())*7919+Who);S.NextBlink=S.R.FRandRange(.3f,3.f);S.Breath=S.R.FRandRange(0.f,6.f);return true;
}
FRotator FaceNod(const USkeletalMeshComponent* Mesh){const auto S=FaceStates().Find(Mesh);return S?S->Nod:FRotator::ZeroRotator;}
void FaceStep(USkeletalMeshComponent* Mesh,uint8 Who,const FFaceWant& Want,float D){
 if(!Mesh||!Mesh->GetSkeletalMeshAsset()||!Mesh->GetWorld())return;auto& S=FaceStates().FindOrAdd(Mesh);D=FMath::Clamp(D,0.f,.1f);S.Clock+=D;
 // Skin that is wet, dirty, bloody or crying: told to the materials only when it changes.
 const float Skin[4]={Want.Wet,Want.Dirt,Want.Blood,Want.Tears};static const FName Say[4]={TEXT("Wet"),TEXT("Grime"),TEXT("Gore"),TEXT("Tears")};
 for(int32 i=0;i<4;i++)if(FMath::Abs(Skin[i]-S.Skin[i])>.01f){S.Skin[i]=Skin[i];for(int32 m=0;m<Mesh->GetNumMaterials();m++)if(auto M=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(m)))M->SetScalarParameterValue(Say[i],FMath::Clamp(Skin[i],0.f,1.f));}
 const auto Rig=FRig::For(Mesh->GetSkeletalMeshAsset());if(!Rig)return;const int32 Skull=Rig->Bone[SHead];const FTransform Head=Mesh->GetBoneTransform(Skull);
 // Only faces somebody can read are moved: nearer the longer the lens is.
 float Far=1e9f;for(auto It=Mesh->GetWorld()->GetPlayerControllerIterator();It;++It)if(const auto P=It->Get();P&&P->IsLocalController()&&P->PlayerCameraManager){const auto C=P->PlayerCameraManager;Far=FMath::Min(Far,float(FVector::Dist(C->GetCameraLocation(),Head.GetLocation()))*FMath::Tan(FMath::DegreesToRadians(C->GetFOVAngle()*.5f)));}
 const bool Near=Far<(S.Awake?1500.f:1350.f)&&Mesh->WasRecentlyRendered(.5f);auto Tell=[&](int32 i,float V){V=FMath::Clamp(V,0.f,1.f);if(FMath::Abs(V-S.Set[i])>.002f||(V==0&&S.Set[i]!=0)){S.Set[i]=V;Mesh->SetMorphTarget(FaceShape(i),V);}};
 if(!Near){if(S.Awake){Mesh->ClearMorphTargets();for(float& V:S.Set)V=0;S.Awake=false;S.Nod=FRotator::ZeroRotator;}return;}S.Awake=true;
 // ---- the voice
 float L[FFaceLips::Wide]={};const bool Speaks=!Want.Line.IsEmpty()&&FaceLips().At(Want.Line,Want.LineAt,L);const float Loud=Speaks?L[11]:0;S.Loud=FMath::FInterpTo(S.Loud,Loud,D,Loud>S.Loud?18.f:7.f);S.Slow=FMath::FInterpTo(S.Slow,Loud,D,2.5f);
 for(int32 i=0;i<FaceCount;i++)S.Mood[i]=FMath::FInterpTo(S.Mood[i],Want.Mood[i],D,i>=FcBrowUp?6.f:4.5f);
 // A feeling gives the mouth back to the words while they are spoken; the brows keep it.
 const float Talk=FMath::Clamp(S.Slow*2.2f+(Speaks?.35f:0.f),0.f,1.f);float V[FaceCount];
 for(int32 i=0;i<FaceCount;i++){const float M=S.Mood[i];V[i]=i<FcSmile?L[i]+M*(1-Talk*.85f):i<=FcFrown?FMath::Max(L[i],0.f)+M*(1-Talk*.45f):M;}
 // Ordinary talk opens the jaw instead of pulling the corners apart: bared, clenched teeth are for shouts. What is cut off goes half into the jaw.
 if(Speaks){const float Shout=FMath::SmoothStep(.72f,.95f,S.Loud);float Cut=0;auto Cap=[&](int32 i,float Most){Most=FMath::Lerp(Most,1.f,Shout);if(V[i]>Most){Cut+=V[i]-Most;V[i]=Most;}};Cap(FcWide,.33f);Cap(FcTeeth,.30f);Cap(FcUpper,.25f);Cap(FcLower,.25f);V[FcOpen]=FMath::Min(1.f,V[FcOpen]*1.15f+FMath::Min(Cut*.5f,.30f));}
 V[FcOpen]*=1-.9f*L[FcPress]; // m, b and p must close whatever the face feels
 V[FcSmile]*=1-.6f*L[FcRound];V[FcWide]*=1-.7f*L[FcRound];
 // ---- blinking: every 2 to 6 seconds, sometimes twice, and often with a big turn of the eyes
 S.NextBlink-=D*Want.Blink*(Speaks?1.25f:1.f);if(S.NextBlink<=0&&S.LidTime<0){S.LidTime=0;S.Again=!S.Again&&S.R.FRand()<.14f;S.NextBlink=S.Again?.24f:S.R.FRandRange(2.f,5.8f);}
 if(S.LidTime>=0){S.LidTime+=D;const float T=S.LidTime;S.Lid=T<.07f?FMath::SmoothStep(0.f,.07f,T):T<.10f?1:1-FMath::SmoothStep(.10f,.27f,T);if(T>.27f){S.LidTime=-1;S.Lid=0;}}
 // ---- eyes: a held look with tiny jumps, and never further than eyes can turn
 const FQuat Way=Head.GetRotation()*Rig->Rest[Skull].GetRotation().Inverse()*Rig->Face;FVector2D Aim=FVector2D::ZeroVector;
 if(Want.Gazing){const FVector Eye=Head.GetLocation()+Way.RotateVector(FVector(9,0,7)*FMath::Max(.1f,float(Mesh->GetComponentScale().Z))),To=Way.UnrotateVector(Want.Gaze-Eye);if(To.X>1)Aim=FVector2D(FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X)),FMath::RadiansToDegrees(FMath::Atan2(To.Z,FVector2D(To.X,To.Y).Size())));else Aim=FVector2D(To.Y>0?28:-28,0);}
 Aim.X=FMath::Clamp(Aim.X,-28.,28.);Aim.Y=FMath::Clamp(Aim.Y,-22.,18.);
 S.NextDart-=D;if(S.NextDart<=0){const bool Away=!Want.Gazing||S.R.FRand()<.12f;S.Dart=FVector2D(S.R.FRandRange(-1.f,1.f)*(Away?4.5f:1.3f),S.R.FRandRange(-1.f,1.f)*(Away?2.2f:.8f));S.NextDart=S.R.FRandRange(.35f,Away?1.1f:2.2f);}
 const FVector2D Goal=Aim+S.Dart,Step=Goal-S.Eyes;const double Size=Step.Size();if(Size>14&&S.LidTime<0&&S.R.FRand()<.25f*Want.Blink)S.LidTime=0;S.Eyes=Size<.05?Goal:S.Eyes+Step.GetSafeNormal()*FMath::Min(Size,D*FMath::Max(90.,Size*26)); // quick jumps, as eyes make
 const float X=S.Eyes.X/25,Y=S.Eyes.Y/25;S.Look[0]=FMath::Max(-X,0.f);S.Look[1]=FMath::Max(X,0.f);S.Look[2]=FMath::Max(Y,0.f);S.Look[3]=FMath::Max(-Y,0.f);
 // ---- the voice lifts the brows and moves the head; breath moves the chest
 V[FcBrowUp]+=FMath::Max(0.f,S.Loud-S.Slow)*.42f;const float Rate=FMath::Lerp(1.5f,3.4f,FMath::Clamp(S.Mood[FcBrowUp]+S.Mood[FcSneer],0.f,1.f));S.Breath+=D*Rate;
 const float C=S.Clock+(Mesh->GetUniqueID()%97);S.Nod=FRotator(-(S.Loud-S.Slow)*3.4f+FMath::Sin(C*.63f)*.5f+S.Slow*FMath::Sin(C*2.3f)*1.3f,FMath::Sin(C*.41f)*.8f+S.Slow*FMath::Sin(C*1.7f+1)*1.8f,FMath::Sin(C*.53f+2)*.5f+S.Slow*FMath::Sin(C*1.3f)*1.2f);
 // Shut lids hide the eye: a squint or a look down takes its share of the blink, so they never go past closed.
 const float Shut=FMath::Clamp(S.Lid*(1-.12f*S.Look[3]),0.f,1.f);V[FcSquint]*=1-Shut;for(int32 s=0;s<2;s++)V[FcBlinkL+s]=FMath::Max(V[FcBlinkL+s],Shut);S.Look[3]*=1-.55f*Shut;S.Look[2]*=1-.8f*Shut;
 for(int32 i=0;i<FaceCount;i++)Tell(i,V[i]);for(int32 i=0;i<4;i++)Tell(FaceCount+i,S.Look[i]);Tell(FaceCount+4,.5f+.5f*FMath::Sin(S.Breath));
}
}
// ---- "face Tompkins 70 -20 Smile=.8 Fear=.5 Line=s08_06 Wet=.6": stands this person in front of the player and looks at the face from
// that many centimetres and degrees (over 250 the whole body). At=x,y,yaw puts them there instead, Light=0 leaves only the light of the place.
// "face off" takes everybody away. For pictures: the display, the lamp and the infected go.
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Containers/Ticker.h"
#include "HAL/IConsoleManager.h"
namespace Night {
struct FFaceSitter {TWeakObjectPtr<AActor> Body;TWeakObjectPtr<ACameraActor> Lens;TWeakObjectPtr<USkeletalMeshComponent> Mesh;uint8 Who=0;FFaceWant Want;float Far=70,Turn=0,Time=0,Light=1;TArray<TWeakObjectPtr<UPointLightComponent>> Lamps;FTSTicker::FDelegateHandle Tick;};
static FFaceSitter Sitter;
static void SitForPicture(const TArray<FString>& Args,UWorld* World){
 auto PC=World?World->GetFirstPlayerController():nullptr;if(!PC||Args.IsEmpty())return;auto& F=Sitter;
 if(Args[0]==TEXT("off")){if(auto B=F.Body.Get())B->Destroy();if(auto L=F.Lens.Get()){PC->SetViewTarget(PC->GetPawn());L->Destroy();}FTSTicker::RemoveTicker(F.Tick);return;}
 uint8 Who=0;for(int32 i=1;i<WhoCount;i++)if(Args[0].Equals(NameOf(uint8(i)),ESearchCase::IgnoreCase))Who=uint8(i);if(!Who){UE_LOG(LogTemp,Warning,TEXT("FACE nobody is called %s"),*Args[0]);return;}
 F.Far=Args.Num()>1?FMath::Max(25.f,FCString::Atof(*Args[1])):70;F.Turn=Args.Num()>2?FCString::Atof(*Args[2]):0;F.Want=FFaceWant();F.Time=0;F.Want.Blink=0;F.Light=1;FString Place;
 static const TCHAR* Feels[]={TEXT("Calm"),TEXT("Fear"),TEXT("Grief"),TEXT("Anger"),TEXT("Relief"),TEXT("Joy"),TEXT("Pain")};
 for(int32 i=3;i<Args.Num();i++){FString K,V;if(!Args[i].Split(TEXT("="),&K,&V))continue;const float N=FCString::Atof(*V);if(K==TEXT("Line"))F.Want.Line=V;else if(K==TEXT("Wet"))F.Want.Wet=N;else if(K==TEXT("Dirt"))F.Want.Dirt=N;else if(K==TEXT("Tears"))F.Want.Tears=N;else if(K==TEXT("Blood"))F.Want.Blood=N;else if(K==TEXT("Life"))F.Want.Blink=N;else if(K==TEXT("Light"))F.Light=N;else if(K==TEXT("At"))Place=V;
  for(int32 s=0;s<FaceCount;s++)if(K==FaceName(s))F.Want.Mood[s]=N;for(int32 e=1;e<int32(EFaceFeel::Count);e++)if(K==Feels[e])FaceFeel(EFaceFeel(e),N,F.Want.Mood);}
 FTransform At(FRotator(0,PC->GetControlRotation().Yaw+180,0),(PC->GetPawn()?PC->GetPawn()->GetActorLocation()-FVector(0,0,90):FVector::ZeroVector)+FRotator(0,PC->GetControlRotation().Yaw,0).Vector()*160);
 if(!Place.IsEmpty()){TArray<FString> N;Place.ParseIntoArray(N,TEXT(","));if(N.Num()>2){FVector P(FCString::Atof(*N[0]),FCString::Atof(*N[1]),At.GetLocation().Z);FHitResult H;if(World->LineTraceSingleByChannel(H,P+FVector(0,0,120),P-FVector(0,0,300),ECC_Visibility))P.Z=H.ImpactPoint.Z;At=FTransform(FRotator(0,FCString::Atof(*N[2]),0),P);if(auto B=F.Body.Get())B->SetActorTransform(At);}}
 if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
 for(TActorIterator<APawn> It(World);It;++It){TArray<USpotLightComponent*> Spots;It->GetComponents(Spots);for(auto L:Spots)L->SetVisibility(false);}
 if(!F.Body.IsValid()){F.Lamps.Reset();
  FActorSpawnParameters How;How.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;auto B=World->SpawnActor<AActor>(AActor::StaticClass(),At,How);auto Root=NewObject<USceneComponent>(B);B->SetRootComponent(Root);Root->RegisterComponent();B->SetActorTransform(At);
  auto M=NewObject<USkeletalMeshComponent>(B);M->SetupAttachment(Root);M->RegisterComponent();F.Mesh=M;F.Body=B;
  for(int32 i=0;i<3;i++){auto L=NewObject<UPointLightComponent>(B);L->SetupAttachment(Root);L->SetMobility(EComponentMobility::Movable);L->RegisterComponent();L->SetRelativeLocation(i==0?FVector(120,-95,205):i==1?FVector(-95,100,200):FVector(150,110,150));L->SetLightColor(i==0?FColor(255,232,206):i==1?FColor(178,206,255):FColor(214,222,238));L->SetIntensityUnits(ELightUnits::Candelas);F.Lamps.Add(L);L->SetSourceRadius(14);L->SetAttenuationRadius(700);L->SetCastShadows(i<2);}
  F.Lens=World->SpawnActor<ACameraActor>(At.GetLocation(),FRotator::ZeroRotator,How);F.Lens->GetCameraComponent()->bConstrainAspectRatio=false;
 }
 for(int32 i=0;i<F.Lamps.Num();i++)if(auto L=F.Lamps[i].Get())L->SetIntensity((i==0?4.f:i==1?2.6f:.8f)*F.Light);
 F.Who=Who;auto M=F.Mesh.Get();if(!M||!MakeCast(M,Who)){UE_LOG(LogTemp,Error,TEXT("FACE %s is not there"),*Args[0]);return;}
 const auto Rig=FRig::For(M->GetSkeletalMeshAsset());M->SetRelativeRotation(FRotator(0,-Rig->Face.Rotator().Yaw,0));UE_LOG(LogTemp,Display,TEXT("FACE %s, %d levels, %d shapes"),*Args[0],M->GetSkeletalMeshAsset()->GetLODNum(),M->GetSkeletalMeshAsset()->GetMorphTargets().Num());
 if(auto A=Cast<UInfectedAnim>(M->GetAnimInstance())){A->Want=FInfectedPose();if(F.Far>250)A->Want.Clip=ClipNamed(TEXT("Civil_Stand"));}
 F.Lens->GetCameraComponent()->SetFieldOfView(F.Far>250?42:32);PC->SetViewTarget(F.Lens.Get());if(PC->GetPawn())PC->GetPawn()->SetActorHiddenInGame(true);
 FTSTicker::RemoveTicker(F.Tick);F.Tick=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float D){
  auto& F=Sitter;auto M=F.Mesh.Get();auto L=F.Lens.Get();if(!M||!L)return false;const auto R=FRig::For(M->GetSkeletalMeshAsset());if(!R)return false;F.Time+=D;F.Want.LineAt=F.Time;{TArray<ACharacter*> Gone;for(TActorIterator<ACharacter> It(M->GetWorld());It;++It){It->SetActorHiddenInGame(true);if(It->GetClass()->GetName().Contains(TEXT("Hollow")))Gone.Add(*It);}for(auto A:Gone)A->Destroy();} // late arrivals too; the infected show themselves again, so they leave
 
  const FVector Head=M->GetBoneLocation(M->GetBoneName(R->Bone[SHead])),Ahead=M->GetOwner()->GetActorForwardVector(),Mid=F.Far>250?FVector(Head.X,Head.Y,M->GetOwner()->GetActorLocation().Z+93):Head+Ahead*4+FVector(0,0,6);
  const FVector From=Mid+Ahead.RotateAngleAxis(F.Turn,FVector::UpVector)*F.Far;L->SetActorLocationAndRotation(From,(Mid-From).Rotation());F.Want.Gaze=Head+Ahead*300+FVector(0,0,8);F.Want.Gazing=true;FaceStep(M,F.Who,F.Want,D);return true;}));
}
static FAutoConsoleCommandWithWorldAndArgs FaceCommand(TEXT("face"),TEXT("face <name> <cm> <degrees> [Shape=0..1 Feeling=0..1 Line=id Wet= Dirt= Blood= Tears= Life=1]"),FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SitForPicture));
}
