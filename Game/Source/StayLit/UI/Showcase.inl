// A gun turning in a lit case, drawn into a picture for the career page. It hangs far above the map with lights of its
// own, so it looks the same in the title screens and on the tablet in the middle of a match. Included by Ward.cpp.
#include "Components/SceneCaptureComponent2D.h"
namespace Lit {
int32 CaseGun=3;
struct FShowcase {
 TWeakObjectPtr<AActor> Rig;TWeakObjectPtr<USceneComponent> Piece;TWeakObjectPtr<USceneCaptureComponent2D> Lens;TStrongObjectPtr<UTextureRenderTarget2D> To;FSlateBrush Brush;
 FVector2D Angle=FVector2D(-28,5),Push=FVector2D::ZeroVector;int32 Shown=-1,Peek=-1,Chosen=-1,Drawn=0;
};
static FShowcase& Case(){static FShowcase C;return C;}
void CaseLook(int32 Finish){Case().Peek=Finish;}
int32 CaseFinish(){return Case().Peek>=0?Case().Peek:CareerChosen(Finishes);}
void CaseSpin(FVector2D By){Case().Push=FVector2D(-By.X*18,By.Y*14);}
const FSlateBrush* CasePicture(){auto& C=Case();return C.To.IsValid()&&C.Drawn>1?&C.Brush:nullptr;}
void CaseClose(){auto& C=Case();if(auto A=C.Rig.Get())A->Destroy();C.Rig=nullptr;C.Shown=C.Peek=C.Chosen=-1;C.Drawn=0;}
void CaseStep(ARunner* P,float D){
 auto& C=Case();UWorld* W=P->GetWorld();const FVector Home(0,0,90000);
 if(C.Rig.IsValid()&&C.Rig->GetWorld()!=W)CaseClose();
 if(!C.To.IsValid()){auto T=NewObject<UTextureRenderTarget2D>(GetTransientPackage());T->RenderTargetFormat=RTF_RGBA8_SRGB;T->ClearColor=FLinearColor::Black;T->InitAutoFormat(1536,640);T->UpdateResourceImmediate(true);C.To=TStrongObjectPtr<UTextureRenderTarget2D>(T);C.Brush.SetResourceObject(T);C.Brush.ImageSize=FVector2D(1536,640);C.Brush.DrawAs=ESlateBrushDrawType::Image;}
 if(!C.Rig.IsValid()){
  FActorSpawnParameters How;How.ObjectFlags|=RF_Transient;auto A=W->SpawnActor<AActor>(AActor::StaticClass(),FTransform(Home),How);if(!A)return;C.Rig=A;
  auto Root=NewObject<USceneComponent>(A);A->SetRootComponent(Root);Root->RegisterComponent();Root->SetWorldLocation(Home);
  struct FSpot {FVector At;FLinearColor C;float Power;};static const FSpot Spots[]={{{-120,-130,130},{1,.88f,.74f},9000},{{-130,170,20},{.55f,.70f,1},4200},{{140,60,150},{.75f,.86f,1},12000},{{-60,0,-150},{1,.62f,.34f},1500}};
  for(const auto& S:Spots){auto L=NewObject<USpotLightComponent>(A);L->SetupAttachment(Root);L->SetRelativeLocationAndRotation(S.At,(-S.At).Rotation());L->SetIntensity(S.Power);L->SetLightColor(S.C);L->SetAttenuationRadius(700);L->SetOuterConeAngle(42);L->SetInnerConeAngle(16);L->SetSourceRadius(26);L->SetCastShadows(false);L->SetVolumetricScatteringIntensity(0);L->RegisterComponent();}
  auto E=NewObject<USceneCaptureComponent2D>(A);E->SetupAttachment(Root);E->SetRelativeLocation(FVector(-190,0,5));E->SetRelativeRotation((-FVector(-190,0,5)).Rotation());E->FOVAngle=34;E->TextureTarget=C.To.Get();E->bCaptureEveryFrame=false;E->bCaptureOnMovement=false;E->bAlwaysPersistRenderingState=true;
  E->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;E->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;auto& F=E->ShowFlags;F.SetFog(false);F.SetVolumetricFog(false);F.SetAtmosphere(false);F.SetCloud(false);F.SetMotionBlur(false);F.SetBloom(false);F.SetLumenGlobalIllumination(false);F.SetLumenReflections(false);F.SetAmbientOcclusion(false);F.SetTemporalAA(false);F.SetDepthOfField(false);
  auto& Q=E->PostProcessSettings;Q.bOverride_AutoExposureMethod=true;Q.AutoExposureMethod=AEM_Manual;Q.bOverride_AutoExposureApplyPhysicalCameraExposure=true;Q.AutoExposureApplyPhysicalCameraExposure=false;Q.bOverride_AutoExposureBias=true;Q.AutoExposureBias=Tune(TEXT("CaseBias="),0.f);Q.bOverride_VignetteIntensity=true;Q.VignetteIntensity=0;
  E->RegisterComponent();C.Lens=E;C.Shown=-1;C.Drawn=0;
 }
 auto Lens=C.Lens.Get();const auto Root=C.Rig->GetRootComponent();if(!Lens||!Root)return;
 if(const int32 Now=CareerChosen(Finishes);Now!=C.Chosen){if(C.Chosen>=0)C.Peek=-1;C.Chosen=Now;}
 const int32 Side=CareerChosen(Pistols),Slot=FMath::Clamp(CaseGun,1,4),Which=(Slot*10+Side)*100+CaseFinish();
 if(Which!=C.Shown){
  // The gun stays as it is turned when only its finish changes.
  if(C.Shown/100!=Which/100||!C.Piece.IsValid()){
   if(auto Old=C.Piece.Get()){TArray<USceneComponent*> All;Old->GetChildrenComponents(true,All);for(auto Q:All)Q->DestroyComponent();Old->DestroyComponent();}
   auto Hub=NewObject<USceneComponent>(C.Rig.Get());Hub->SetupAttachment(Root);Hub->RegisterComponent();C.Piece=Hub;auto Inner=NewObject<USceneComponent>(C.Rig.Get());Inner->SetupAttachment(Hub);Inner->RegisterComponent();
   int32 Gun=Slots5[Slot];if(Gun==2&&Side>0)Gun=20+Side;Read(FString::Printf(TEXT("Carry%d"),Gun),Inner);
   FBox Bound(ForceInit);TArray<USceneComponent*> All;Inner->GetChildrenComponents(true,All);Lens->ShowOnlyComponents.Reset();
   for(auto Q:All)if(auto Shape=Cast<UPrimitiveComponent>(Q)){Lens->ShowOnlyComponents.Add(Shape);Shape->SetCastShadow(false);if(auto Solid=Cast<UStaticMeshComponent>(Q);Solid&&Solid->GetStaticMesh())Bound+=Solid->GetStaticMesh()->GetBoundingBox().TransformBy(Solid->GetRelativeTransform());}
   if(Bound.IsValid){const FVector S=Bound.GetSize();const double K=FMath::Min3(88/FMath::Max(1.,FMath::Max(S.X,S.Y)),36/FMath::Max(1.,S.Z),4.);Hub->SetRelativeScale3D(FVector(K));Inner->SetRelativeLocation(-Bound.GetCenter());}
   C.Angle=FVector2D(-24,5);
  }
  TArray<USceneComponent*> All;C.Piece->GetChildrenComponents(true,All);for(auto Q:All)if(auto Solid=Cast<UMeshComponent>(Q))Wear(P,Solid,CaseFinish());C.Shown=Which;
 }
 D=FMath::Min(D,.05f);C.Push*=FMath::Exp(-4*D);C.Angle+=C.Push*D*3.2;if(C.Push.IsNearlyZero(4)&&!Calm())C.Angle.X+=D*14;C.Angle.Y=FMath::Clamp(C.Angle.Y,-50.,50.);
 C.Piece->SetWorldRotation(FQuat(FVector::RightVector,FMath::DegreesToRadians(C.Angle.Y))*FRotator(0,90+C.Angle.X,0).Quaternion());
 Lens->CaptureSceneDeferred();C.Drawn++;
}
}
