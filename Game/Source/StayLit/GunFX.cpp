#include "GunFX.h"
#include "Infected.h"
#include "Ward.h"
#include "Train.h"
#include "Fire.h"
#include "Mocap.h"
#include "UI/LitTheme.h"
#include "UI/LitPrefs.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Misc/Compression.h"
#include "Misc/FileHelper.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ProceduralMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/DecalComponent.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundAttenuation.h"
static constexpr int32 Capacity[]={260,140,280,300};
static constexpr int32 BulletMarks=0,BloodMarks=44,CaseCount=30; // bullet marks have a pool of their own, below
static float Any(float A,float B){return FMath::FRandRange(A,B);}
static UMaterialInterface* Look(const TCHAR* Name){return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Night/Guns/FX/%s.%s"),Name,Name));}
// ---- what shots leave behind ------------------------------------------------------------------
// The sheet of marks holds sixteen kinds, four of each, in this order; Pipeline/Marks paints it.
enum EMark {MBrick,MStone,MPlaster,MPainted,MSteel,MWood,MDirt,MMud,MGravel,MSnow,MIce,MGlass,MAsphalt,MTile,MMelt,MScorch,MarkKinds,MNothing=-1};
struct FMarkLook {FLinearColor Bare,Dust;float Metal,Rough,Soot,Spread,Hole,Wide,Deep;}; // the same numbers as Pipeline/Marks/looks.json, then how wide against stone and how far it reaches into uneven ground
static const FMarkLook MarkLooks[MarkKinds]={
 {{.42f,.17f,.10f},{.34f,.15f,.10f},0,.95f,.90f,.80f,1,1,12},{{.46f,.43f,.38f},{.40f,.38f,.34f},0,.94f,.95f,.80f,1,1,12},{{.50f,.46f,.38f},{.52f,.49f,.42f},0,.96f,.90f,.75f,1,1.15f,12},{{.52f,.52f,.53f},{.10f,.10f,.10f},.8f,.34f,1,.5f,1,1,12},
 {{.60f,.60f,.61f},{.10f,.10f,.10f},.9f,.28f,1,.5f,1,1,12},{{.46f,.29f,.14f},{.05f,.032f,.02f},0,.88f,.90f,.90f,1,1.1f,12},{{.050f,.034f,.022f},{.095f,.067f,.043f},0,.97f,.80f,1,.8f,1.35f,24},{{.030f,.021f,.014f},{.055f,.039f,.026f},0,.42f,.70f,1,.8f,1.35f,24},
 {{.12f,.108f,.092f},{.17f,.155f,.135f},0,.93f,.85f,1,.85f,1.3f,24},{{.36f,.45f,.58f},{.80f,.85f,.90f},0,.75f,.85f,.90f,.55f,1.4f,30},{{.72f,.80f,.86f},{.75f,.82f,.88f},0,.5f,.8f,.8f,.8f,1.4f,20},{{.50f,.56f,.57f},{.45f,.50f,.52f},0,.55f,.6f,.7f,1,1.5f,12},
 {{.24f,.235f,.225f},{.19f,.185f,.18f},0,.95f,.95f,.8f,1,1.05f,14},{{.48f,.36f,.26f},{.06f,.052f,.045f},0,.92f,.9f,.85f,1,1.05f,12},{{.022f,.020f,.020f},{.02f,.02f,.02f},0,.22f,1,.5f,.8f,1,16},{{.10f,.095f,.085f},{.03f,.028f,.026f},0,.97f,1,.8f,0,1,34}};
static const float Molten=5; // seconds until a ray gun burn has gone black
static int32 MarkOf(ESurface S){switch(S){case ESurface::Metal:return MPainted;case ESurface::Dirt:return MDirt;case ESurface::Wood:return MWood;case ESurface::Glass:return MGlass;case ESurface::Steel:return MSteel;case ESurface::Snow:return MSnow;case ESurface::Gravel:return MGravel;case ESurface::Water:return MNothing;default:return MStone;}}
static int32 SoundsLike(int32 Kind){switch(Kind){case MPainted:case MSteel:return 1;case MDirt:case MMud:case MGravel:case MSnow:case MNothing:return 2;case MWood:return 3;case MGlass:case MIce:return 4;default:return 0;}} // stone, metal, dirt, wood, glass
static UMaterialInterface* MarkPaint(bool Hot){ // null when this copy of the game has only the old hole
 static TWeakObjectPtr<UMaterialInterface> Kept[2];static bool Tried[2]={};auto& K=Kept[Hot];
 if(!K.IsValid()&&(!Tried[Hot]||K.IsStale())){Tried[Hot]=true;const TCHAR* N=Hot?TEXT("M_MarkHot"):TEXT("M_Mark");K=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Night/Guns/FX/%s.%s"),N,N),nullptr,LOAD_NoWarn);if(K.IsValid())K->AddToRoot();}
 return K.Get();
}
static bool Fresh(){return MarkPaint(false)!=nullptr;}

// What the walls are really made of. Colliders are plain boxes and most of them do not say, so while a town is drawn
// its larger faces are written down here, sixteen bytes each. Only for looks: nothing here is on a server or in a check.
struct FSkins {
 struct FFace {int16 X,Y,Z;uint16 A,B,C;int8 N[3];uint8 M;};static_assert(sizeof(FFace)==16);
 static constexpr int32 Side=64;static constexpr double Cell=400,Edge=Side*Cell*.5;
 TArray<FFace> Faces;TArray<int32> First,Order;TWeakObjectPtr<const AActor> Town;bool Loose=false;double Spent=0;
 void Wipe(){Faces.Empty();First.Empty();Order.Empty();Loose=false;Spent=0;}
 void Add(const AActor* Of,int32 M,const TArray<FVector>& P,const TArray<FVector>& N,const TArray<int32>& I){
  if(Town.Get()!=Of){Wipe();Town=Of;}const double Began=FPlatformTime::Seconds();
  for(int32 t=0;t+2<I.Num();){
   FBox B(ForceInit);const int32 S=I[t];int32 Used=3;if(t+5<I.Num()&&I[t+3]==S&&I[t+5]==I[t+1])Used=6; // both halves of a quad
   for(int32 k=0;k<Used;k++)B+=P[I[t+k]];t+=Used;const FVector H=B.GetExtent(),O=B.GetCenter(),W=N[S];
   if(H.X+H.Y+H.Z-H.GetMax()-H.GetMin()<6||H.GetMax()<14||O.GetAbsMax()>32000||H.GetMax()>65000)continue; // slats and trim do not matter
   Faces.Add({int16(O.X),int16(O.Y),int16(O.Z),uint16(H.X+1),uint16(H.Y+1),uint16(H.Z+1),{int8(W.X*127),int8(W.Y*127),int8(W.Z*127)},uint8(M)});Loose=true;}
  Spent+=FPlatformTime::Seconds()-Began;
 }
 static int32 At(double V){return FMath::Clamp(int32((V+Edge)/Cell),0,Side-1);}
 template<class T> static void Over(const FFace& F,T&& Do){const int32 X1=At(F.X+F.A),Y1=At(F.Y+F.B);for(int32 y=At(F.Y-F.B);y<=Y1;y++)for(int32 x=At(F.X-F.A);x<=X1;x++)Do(y*Side+x);}
 void Sort(){ // once, in the first frame of a town
  if(!Loose)return;Loose=false;const double Began=FPlatformTime::Seconds();Faces.Shrink();First.Init(0,Side*Side+1);
  for(const auto& F:Faces)Over(F,[&](int32 c){First[c+1]++;});for(int32 c=0;c<Side*Side;c++)First[c+1]+=First[c];
  Order.SetNumUninitialized(First.Last());TArray<int32> Next(First);for(int32 i=0;i<Faces.Num();i++)Over(Faces[i],[&](int32 c){Order[Next[c]++]=i;});
  const double Last=FPlatformTime::Seconds()-Began;UE_LOG(LogTemp,Display,TEXT("SKIN %d faces, %.1f MB, %.1f ms while building and %.1f ms to sort"),Faces.Num(),(Faces.GetAllocatedSize()+First.GetAllocatedSize()+Order.GetAllocatedSize())/1048576.,Spent*1000,Last*1000);
 }
 // The drawn face nearest to a hit, or -1. Off: how far the collider was from it.
 int32 Look(const FVector& P,const FVector& N,double& Off) const{
  int32 Best=-1;Off=14;if(First.IsEmpty()||P.GetAbsMax()>Edge)return -1;const int32 c=At(P.Y)*Side+At(P.X);
  for(int32 k=First[c];k<First[c+1];k++){const auto& F=Faces[Order[k]];const FVector W(F.N[0]/127.,F.N[1]/127.,F.N[2]/127.),D=P-FVector(F.X,F.Y,F.Z);if((W|N)<.7)continue;const double Far=FMath::Abs(D|W);if(Far>=Off)continue;
   if(FMath::Abs(D.X)<=F.A+2+14*FMath::Abs(W.X)&&FMath::Abs(D.Y)<=F.B+2+14*FMath::Abs(W.Y)&&FMath::Abs(D.Z)<=F.C+2+14*FMath::Abs(W.Z)){Best=F.M;Off=Far;}}
  return Best;
 }
};
static FSkins& Skins(){static FSkins S;return S;}
void Night::NoteSkin(const AActor* Town,int32 M,const TArray<FVector>& P,const TArray<FVector>& N,const TArray<int32>& I){if(!Hosting()&&FApp::CanEverRender())Skins().Add(Town,M,P,N,I);}
static int32 MarkOfSkin(int32 M,int32 District){ // in the order of ETown in MapKit.inl
 static const int8 T[]={MBrick,MPlaster,MWood,MAsphalt,MStone,MDirt,MStone,MWood,MPainted,MAsphalt,MGlass,MGlass,MPainted,MPainted,MPlaster,MTile,MStone,MSnow,MDirt,MWood,MNothing,MPlaster,MDirt,MWood,MStone,MGlass,MTile,MSteel,MGravel};
 if(M<0||M>=int32(UE_ARRAY_COUNT(T)))return MStone;if(M==16&&District==3)return MIce;if((M==5||M==22)&&District==6)return MMud;return T[M];
}

static void BlastWipe();static void BlastWarm(AGunFX* F); // in BlastFX.inl
struct FScars {
 static constexpr int32 Most=320,Keep=290;
 struct FScar {TWeakObjectPtr<UDecalComponent> D;TWeakObjectPtr<USceneComponent> Host;float Age=0,Size=0,Heat=0,Fade=1;bool Live=false,Held=false,Going=false;int32 Kind=0,Cell=0;float Soot=1;};
 TArray<FScar> All;TWeakObjectPtr<AGunFX> Owner;TWeakObjectPtr<ATrain> Train;FVector From=FVector::ZeroVector,Eye=From,Facing=FVector::ForwardVector;int32 Tool=2,Said=0;float Swept=0,Sought=0;
 void Own(AGunFX* F){if(Owner.Get()!=F){All.Reset();Owner=F;Train=nullptr;Sought=0;}}
 static void Hide(FScar& S){S.Live=S.Going=S.Held=false;S.Heat=0;if(auto D=S.D.Get()){D->SetVisibility(false);if(auto R=Cast<AActor>(D->GetOwner()))if(D->GetAttachParent()!=R->GetRootComponent())D->AttachToComponent(R->GetRootComponent(),FAttachmentTransformRules::KeepWorldTransform);}S.Host=nullptr;}
 void Wipe(){for(auto& S:All)if(S.Live&&!(S.Host.IsValid()&&S.Host->GetOwner()->IsA<ATrain>()))Hide(S);} // the train takes its own along
 void Dip(const FScar& S,bool Hot) const{ // gives a mark its paint
  const auto D=S.D.Get();auto Paint=MarkPaint(Hot);const bool Old=!Paint;if(Old)Paint=Look(TEXT("M_HoleDecal"));const auto& L=MarkLooks[S.Kind];
  auto M=Cast<UMaterialInstanceDynamic>(D->GetDecalMaterial());if(!M||M->Parent!=Paint){M=UMaterialInstanceDynamic::Create(Paint,D);D->SetDecalMaterial(M);}
  const auto Put=[M](const TCHAR* N,float V){M->SetScalarParameterValue(N,V);};Put(TEXT("Cell"),Old?S.Cell%4:S.Cell);Put(TEXT("Fade"),S.Fade);
  if(Old){M->SetVectorParameterValue(TEXT("Tone"),L.Bare*.65f);return;}
  Put(TEXT("Soot"),L.Soot*S.Soot);Put(TEXT("Spread"),L.Spread);Put(TEXT("Hole"),L.Hole);Put(TEXT("Metal"),L.Metal);Put(TEXT("Rough"),L.Rough);Put(TEXT("Side"),S.Size*2);if(Hot)Put(TEXT("Heat"),S.Heat);
  M->SetVectorParameterValue(TEXT("Bare"),L.Bare);M->SetVectorParameterValue(TEXT("Dust"),L.Dust);
 }
 // How little a mark would be missed: old, far off, behind the camera. Scorches and those on the wall in view stay longest.
 float Spare(const FScar& S) const{const FVector To=S.D.IsValid()?S.D->GetComponentLocation()-Eye:FVector::ZeroVector;const double Far=To.Size();return S.Age*float(1+Far/900)*((To|Facing)<0&&Far>150?4:1)*(S.Size>40?.4f:1);}
 bool Unseen(const FScar& S) const{const FVector To=S.D.IsValid()?S.D->GetComponentLocation()-Eye:FVector::ZeroVector;const double Far=To.Size();return Far>4000||(Far>S.Size*2&&(To|Facing)<Far*.2);}
 // Grain: what V of the sheet runs along, or zero for any way round. Deep: how far the paint reaches in and out.
 void Place(AGunFX* F,int32 Kind,const FVector& P,const FVector& N,float Size,float Deep,FVector Grain,float Soot,USceneComponent* Host){
  if(Kind<0)return;Own(F);if(!Fresh()&&Kind==MScorch)return;int32 Pick=-1,Free=-1;
  for(int32 i=0;i<All.Num();i++){auto& S=All[i];if(!S.D.IsValid()){All.RemoveAtSwap(i--);continue;}if(!S.Live){Free=i;continue;}
   if(S.Host.Get()==Host&&(S.Size>40)==(Size>40)&&FVector::DistSquared(S.D->GetComponentLocation(),P)<FMath::Square(Size*.22f)){Pick=i;break;}} // the same spot again: one mark, not a pile
  if(Pick<0)Pick=Free;
  if(Pick<0&&All.Num()<Most){auto D=NewObject<UDecalComponent>(F);D->SetupAttachment(F->GetRootComponent());D->SetFadeScreenSize(.0015f);D->RegisterComponent();Pick=All.Num();All.AddDefaulted_GetRef().D=D;}
  if(Pick<0){float Best=-1;for(int32 i=0;i<All.Num();i++)if(const float V=Spare(All[i]);V>Best){Best=V;Pick=i;}}
  auto& S=All[Pick];Hide(S);auto D=S.D.Get();S.Age=0;S.Size=Size;S.Kind=Kind;S.Cell=Kind*4+FMath::RandRange(0,3);S.Fade=1;S.Soot=Soot;S.Live=true;S.Heat=Kind==MMelt&&MarkPaint(true)?1.f:0.f;
  if(Grain.IsNearlyZero())Grain=FMath::VRand();else if(Kind==MWood)Grain=(FMath::RandBool()?Grain:-Grain).RotateAngleAxis(Any(-4,4),N);
  Grain=(Grain-N*(Grain|N)).GetSafeNormal();if(Grain.IsZero()){FVector Unused;N.FindBestAxisVectors(Grain,Unused);}
  static const bool Touring=FString(FCommandLine::Get()).Contains(TEXT("-MarkTour"));if(!Fresh()&&!Touring)Deep=FMath::Min(Deep,9.f); // the old hole cannot tell a corner, so it must not reach round one
  D->DecalSize=FVector(Deep,Size,Size);D->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXY(-N,Grain).ToQuat(),P));if(Host){D->AttachToComponent(Host,FAttachmentTransformRules::KeepWorldTransform);S.Host=Host;S.Held=true;}
  Dip(S,S.Heat>0);D->SetVisibility(true);
 }
 void Step(AGunFX* F,float D,const FVector& At,const FVector& Way){
  Own(F);Eye=At;Facing=Way;int32 Up=0;
  // Nobody wears a bullet hole meant for the wall behind them, and the gun in hand never does.
  if((Swept-=D)<=0){Swept=.4f;for(TActorIterator<ACharacter> C(F->GetWorld());C;++C){TInlineComponentArray<UMeshComponent*> Parts(*C);for(auto M:Parts)if(M->bReceivesDecals)M->SetReceivesDecals(false);}}
  for(auto& S:All){
   if(!S.Live)continue;auto C=S.D.Get();if(!C||(S.Held&&!S.Host.IsValid())){S.Live=false;if(C)Hide(S);continue;}S.Age+=D;auto M=Cast<UMaterialInstanceDynamic>(C->GetDecalMaterial());
   if(S.Heat>0){S.Heat=FMath::Max(0.f,1-S.Age/Molten);if(S.Heat<=0)Dip(S,false);else if(M)M->SetScalarParameterValue(TEXT("Heat"),S.Heat);}
   if(S.Going){S.Fade-=D/2.5f;if(S.Fade<=0||Unseen(S)){Hide(S);continue;}if(M)M->SetScalarParameterValue(TEXT("Fade"),S.Fade);continue;}
   Up++;}
  if(Up>Keep){int32 Pick=-1;float Best=-1;for(int32 i=0;i<All.Num();i++)if(All[i].Live&&!All[i].Going)if(const float V=Spare(All[i]);V>Best){Best=V;Pick=i;}if(Pick>=0){if(Unseen(All[Pick]))Hide(All[Pick]);else All[Pick].Going=true;}}
 }
};
static FScars& Scars(){static FScars S;return S;}
static float ShotSize(int32 Tool){switch(Tool){case 3:return Any(5.6f,9.6f);case 4:return Any(15,19);case 5:return Any(9.4f,11.8f);case 0:return Any(6,7.5f);default:return Any(7.4f,8.8f);}} // half the width of the whole mark, the hole itself is a tenth of it
void AGunFX::Aim(const FVector& From,int32 Tool){auto& S=Scars();S.Own(this);S.From=From;S.Tool=Tool;}
static float ShotSoot(const FScars& S,const FVector& P){const float Near=1-FMath::Clamp(float(FVector::Dist(S.From,P)-150)/900,0.f,1.f);return S.Tool==0?.12f:(S.Tool==3?.62f:.72f)+(S.Tool==3?.5f:.42f)*Near;}
// On something that moves by itself: a cabinet door or a knocked prop. Cap keeps it smaller than the thing.
void AGunFX::Stick(USceneComponent* Host,const FVector& P,const FVector& N,ESurface Surface,float Thick,float Cap){
 auto& S=Scars();S.Own(this);if(!Host)return;const int32 Kind=S.Tool==4?MMelt:MarkOf(Surface);S.Place(this,Kind,P,N,FMath::Min(ShotSize(S.Tool),FMath::Max(Cap,2.5f)),FMath::Clamp(Thick*.7f,2.5f,8.f),FVector::ZeroVector,ShotSoot(S,P),Host);
}
// Plaster gives a real hole, thin wood one with splinters behind it; see BlastFX.inl.
static bool Pierce(AGunFX* F,int32 Tool,int32 Kind,const FVector& P,const FVector& N,const FVector& Way,const FVector& Grain,float Thick,USceneComponent* Host);
void AGunFX::Scar(const FVector& Point,const FVector& Normal,const FVector& Way,int32& Kind){
 auto& S=Scars();S.Own(this);FVector P=Point,N=Normal.GetSafeNormal();USceneComponent* Host=nullptr;FHitResult H;FCollisionObjectQueryParams Hard;Hard.AddObjectTypesToQuery(ECC_WorldStatic);Hard.AddObjectTypesToQuery(ECC_WorldDynamic);const auto W=GetWorld();
 // The train drives by this machine's own clock, so the mark is put where the shot meets it here.
 if(Kind==MSteel){
  if(!S.Train.IsValid())for(TActorIterator<ATrain> T(W);T;++T){S.Train=*T;break;}const auto T=S.Train.Get();if(!T||!T->Run)return;const double Reach=T->Moving()?220:14;bool Met=false;
  for(FVector A=Point-Way*Reach;W->LineTraceSingleByObjectType(H,A,Point+Way*Reach,Hard);A=H.ImpactPoint+Way*2){if(H.GetActor()==T&&!H.bStartPenetrating&&!H.GetComponent()->ComponentHasTag(TEXT("Thin"))){Met=true;break;}if(((Point+Way*Reach-H.ImpactPoint)|Way)<3)break;}
  if(Met){P=H.ImpactPoint;N=H.ImpactNormal;for(int32 i=0;i<T->Car.Num();i++)if(H.GetComponent()->GetAttachParent()==T->Car[i]){Host=T->Shell[i];if(N.Z>.7f)Kind=MAsphalt;}}else if(T->Moving())return; // the floor is worn rubber
 }else W->LineTraceSingleByObjectType(H,P+N*7,P-N*7,Hard);
 float Thick=40;FVector Grain=FVector::ZeroVector;const auto Box=Cast<UBoxComponent>(H.GetComponent());
 if(Box){const FVector E=Box->GetUnscaledBoxExtent();const FQuat Q=Box->GetComponentQuat();const FVector L=Q.UnrotateVector(N).GetAbs();const int32 A=L.X>L.Y?(L.X>L.Z?0:2):(L.Y>L.Z?1:2);Thick=float(E[A]*2);const int32 B=(A+1)%3,C=(A+2)%3;FVector G=FVector::ZeroVector;G[E[B]>E[C]?B:C]=1;Grain=Q.RotateVector(G);}
 bool Drawn=false;if(!Host&&Kind!=MNothing){ // what is drawn there knows better than the box behind it
  double Off;const int32 M=Skins().Look(P,N,Off);const bool Told=Box&&(Box->ComponentHasTag(TEXT("Wood"))||Box->ComponentHasTag(TEXT("Metal")));const auto Town=W->GetGameState<AField>();
  Drawn=M>=0;if(M>=0&&(!Told||Off<3))Kind=MarkOfSkin(M,Town?Town->District:0);}
 static const bool Tell=FParse::Param(FCommandLine::Get(),TEXT("MarkLog"));if(Tell)UE_LOG(LogTemp,Display,TEXT("MARK kind %d tool %d at %s normal %s thick %.0f on %s"),Kind,S.Tool,*P.ToCompactString(),*N.ToCompactString(),Thick,Host?*Host->GetName():TEXT("the town"));
 if(Kind==MNothing||Pierce(this,S.Tool,Kind,P,N,Way,Grain,Thick,Host))return;const int32 Show=S.Tool==4?MMelt:Kind;const auto& L=MarkLooks[Show];
 if(Show==MMelt)Grain=FMath::Abs(N.Z)<.8?FVector::DownVector:FVector::ZeroVector;else if(Show!=MWood)Grain=FVector::ZeroVector; // melt runs down, wood splits along itself
 // Heaped ground and things with a mesh of their own are drawn some way off their boxes: reach further there.
 const float Most=FMath::Max(L.Deep,MarkLooks[Kind].Deep);const bool Heap=N.Z>.5&&(Kind==MSnow||Kind==MDirt||Kind==MMud||Kind==MGravel);const float Deep=Heap?FMath::Max(Most,34.f):!Drawn&&!Host&&Box&&Thick>50?FMath::Max(Most,26.f):FMath::Clamp(Thick*.8f,4.f,Most);
 S.Place(this,Show,P,N,ShotSize(S.Tool)*L.Wide,Deep,Grain,ShotSoot(S,P),Host);
}
// A blast or a fire: the floor under it, and whatever walls stand close around.
void AGunFX::Burn(const FVector& Point,float Size,int32 Around){
 if(!Fresh())return;auto& S=Scars();const FCollisionObjectQueryParams Hard(ECC_WorldStatic);FHitResult H;const auto Leave=[&](float Big){
  USceneComponent* Host=nullptr;if(const auto T=Cast<ATrain>(H.GetActor()))for(int32 i=0;i<T->Car.Num();i++)if(H.GetComponent()&&H.GetComponent()->GetAttachParent()==T->Car[i])Host=T->Shell[i];
  S.Place(this,MScorch,H.ImpactPoint,H.ImpactNormal,Big,FMath::Min(34.f,Big*.5f),FVector::ZeroVector,Any(.85f,1),Host);};
 if(GetWorld()->LineTraceSingleByObjectType(H,Point+FVector(0,0,40),Point-FVector(0,0,160),Hard))Leave(Size);
 // A blast beside a wall blackens it in one piece, where it stood nearest.
 if(Around){FHitResult Wall;float Near=1;for(int32 i=0;i<16;i++){const float A=2*PI*i/16;if(GetWorld()->LineTraceSingleByObjectType(H,Point,Point+FVector(FMath::Cos(A),FMath::Sin(A),0)*Size*1.3f,Hard)&&FMath::Abs(H.ImpactNormal.Z)<.5f&&H.Time<Near){Near=H.Time;Wall=H;}}if(Near<1){H=Wall;Leave(Size*1.35f*(1-.5f*Near));}}
 for(int32 i=0;i<Around;i++){const float A=2*PI*(i+Any(0,.8f))/Around;const FVector From=Point+FVector(0,0,50);if(GetWorld()->LineTraceSingleByObjectType(H,From,From+FVector(FMath::Cos(A),FMath::Sin(A),Any(-.1f,.35f))*Size*1.6f,Hard)&&FMath::Abs(H.ImpactNormal.Z)<.6f)Leave(Size*Any(.45f,.7f)*(1-.4f*H.Time));}
}
// -MarkTour in a district, or -MarkTour=train with -LineTest: finds a wall or floor of every kind, shoots at it with each
// gun and takes its picture from 1, 3 and 8 m. A row each, from the top: pistol, rifle, shotgun, ray gun.
static void MarkTour(AGunFX* F,float D){
 static FString Where;static const bool On=FParse::Param(FCommandLine::Get(),TEXT("MarkTour"))||FParse::Value(FCommandLine::Get(),TEXT("MarkTour="),Where);if(!On)return;
 struct FStop {FVector P,N;int32 Kind;bool Floor;USceneComponent* On;FVector Local,Way;};static TArray<FStop> Stops;static float Clock=0;static int32 Stage=-1;const auto W=F->GetWorld();const auto Town=W->GetGameState<AField>();const auto PC=W->GetFirstPlayerController();const auto Me=PC?PC->GetPawn():nullptr;
 if(!Town||!Me||Town->Constructed!=Town->District)return;ATrain* Train=nullptr;const bool Ride=Where==TEXT("train");if(Ride){for(TActorIterator<ATrain> T(W);T;++T)Train=*T;if(!Train||Train->Run!=2)return;}
 if((Clock+=D)<(Stage<0?6.f:Stage%6%2?1.4f:.4f))return;Clock=0;const FCollisionObjectQueryParams Hard(ECC_WorldStatic);FHitResult H;
 if(Stage<0){Stage=0;TMap<int32,double> Best;TInlineComponentArray<UBoxComponent*> All(Ride?static_cast<AActor*>(Train):Town);for(auto B:All){
   if(B->ComponentHasTag(TEXT("Thin"))||B->GetCollisionEnabled()==ECollisionEnabled::NoCollision)continue;const FVector E=B->GetUnscaledBoxExtent();const FQuat Q=B->GetComponentQuat();
   for(int32 A=0;A<3;A++)for(int32 s:{-1,1}){FVector L=FVector::ZeroVector;L[A]=s;const FVector N=Q.RotateVector(L);const bool Floor=N.Z>.9;if(FMath::Abs(N.Z)>.3&&!Floor)continue;if(FMath::Min(E[(A+1)%3],E[(A+2)%3])<(Ride?20:60))continue;
    FVector P=B->GetComponentLocation()+N*E[A];if(!Floor){if(!W->LineTraceSingleByObjectType(H,P+N*90,P+N*90-FVector(0,0,900),Hard))continue;P.Z=FMath::Clamp(H.ImpactPoint.Z+(Ride?70:150),P.Z-E.Z+25,P.Z+E.Z-25);if(P.Z>H.ImpactPoint.Z+210)continue;}else if(FMath::Abs(P.Z)>700)continue;
    FVector Way=Floor?FVector(1,0,0):N;if(Ride&&Floor)Way=Q.GetAxisX();if(!W->LineTraceSingleByObjectType(H,P+N*5,P-N*5,Hard)||H.GetComponent()!=B)continue;const FVector See=Floor?(Way*800+FVector(0,0,165)):Way*820;const bool Free=!W->LineTraceSingleByObjectType(H,P+N*6,P+See,Hard);if(!Free&&(!Ride||H.Distance<300))continue;
    double Off;int32 K=Skins().Look(P,N,Off);K=Ride?MSteel:K>=0?MarkOfSkin(K,Town->District):B->ComponentHasTag(TEXT("Wood"))?MWood:B->ComponentHasTag(TEXT("Metal"))?MPainted:B->ComponentHasTag(TEXT("Snow"))?MSnow:B->ComponentHasTag(TEXT("Dirt"))?MDirt:FVector::DistSquared2D(P,FVector(-200,400,0))<22500&&P.Z>4?MPainted:MStone;if(K<0)continue;
    const int32 Key=K*2+Floor;const double Score=(Free?2e4:0)-FVector::Dist2D(P,Me->GetActorLocation());if(const auto Was=Best.Find(Key))if(*Was>=Score)continue;Best.Add(Key,Score);Stops.RemoveAll([&](const FStop& S){return S.Kind*2+S.Floor==Key;});
    Stops.Add({P,N,K,Floor,Ride?B->GetAttachParent():nullptr,FVector::ZeroVector,Way});}}
  UE_LOG(LogTemp,Display,TEXT("MARK TOUR %d places of %d boxes"),Stops.Num(),All.Num());}
 if(Stage>=Stops.Num()*6){if(Stage<100000){Stage=100000;int32 Riding=0,Lit=0;FString At;for(const auto& M:Scars().All)if(M.Live){Lit++;if(M.Host.IsValid()&&M.D.IsValid()){Riding++;if(At.IsEmpty())At=M.Host->GetName()+TEXT(" ")+M.D->GetRelativeLocation().ToCompactString()+TEXT(" in the world ")+M.D->GetComponentLocation().ToCompactString();}}UE_LOG(LogTemp,Display,TEXT("MARK TOUR %d marks up, %d on something that moves, first on %s"),Lit,Riding,*At);UE_LOG(LogTemp,Display,TEXT("MARK TOUR done"));FPlatformMisc::RequestExit(false);}return;}
 const auto& S=Stops[Stage/6];const int32 Part=Stage%6;
 if(!Part){FVector X=S.Floor?FVector::CrossProduct(FVector::UpVector,S.Way).GetSafeNormal():FVector::CrossProduct(FVector::UpVector,S.N),Y=S.Floor?-S.Way:FVector::UpVector;static const int32 Tools[]={2,5,3,4};
  UE_LOG(LogTemp,Display,TEXT("MARK TOUR %d kind %d %s at %s"),Stage/6,S.Kind,S.Floor?TEXT("floor"):TEXT("wall"),*S.P.ToCompactString());
  for(int32 r=0;r<4;r++){const int32 Num=Tools[r]==3?8:Tools[r]==4?2:3;for(int32 i=0;i<Num;i++){const FVector O=Tools[r]==3?X*Any(-24,24)+Y*(-14+Any(-11,11)):X*((i-(Num-1)*.5)*26)+Y*(44-r*26-(r==3?6:0));const FVector P=S.P+O;if(!W->LineTraceSingleByObjectType(H,P+S.N*20,P-S.N*12,Hard)||H.bStartPenetrating)continue;
    F->Aim(P+S.N*300,Tools[r]);F->Strike(H.ImpactPoint,H.ImpactNormal,-S.N,Ride?ESurface::Steel:S.Kind==MWood?ESurface::Wood:S.Kind==MPainted?ESurface::Metal:S.Kind==MSnow?ESurface::Snow:S.Kind==MDirt||S.Kind==MMud?ESurface::Dirt:ESurface::Stone,true);}}}
 if(Part%2)PC->ConsoleCommand(TEXT("shot"));
 // The next picture's place, taken now so that the light has settled by then.
 static const double Away[]={100,300,780};if(Part%2==0){const double Far=Away[Part/2];const FVector Spot=S.P+(S.Floor?S.Way*Far*.8+FVector(0,0,Part?165:110):S.Way*Far);FVector Eye;FRotator R;Me->GetActorEyesViewPoint(Eye,R);Me->SetActorEnableCollision(false);if(auto M=Cast<ACharacter>(Me))M->GetCharacterMovement()->DisableMovement();Me->SetActorLocation(Spot-(Eye-Me->GetActorLocation()),false,nullptr,ETeleportType::TeleportPhysics);PC->SetControlRotation((S.P-Spot).Rotation());}
 Stage++;
}

AGunFX::AGunFX(){
 PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.TickGroup=TG_PostUpdateWork;
 SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}
AGunFX* AGunFX::Get(const UObject* Owner){
 UWorld* W=Owner?Owner->GetWorld():nullptr;
 if(!W||W->bIsTearingDown||Night::Hosting())return nullptr;
 static TWeakObjectPtr<AGunFX> Current;
 if(Current.IsValid()&&Current->GetWorld()==W&&!Current->IsActorBeingDestroyed())return Current.Get();
 AGunFX* F=W->SpawnActor<AGunFX>();if(!F)return nullptr;
 Current=F;
 static const TCHAR* Names[]={TEXT("M_Smoke"),TEXT("M_Flash"),TEXT("M_Spark"),TEXT("M_Drop")};
 auto Own=[&](USceneComponent* C){C->SetupAttachment(F->GetRootComponent());C->RegisterComponent();};
 for(int32 K=0;K<Kinds;K++){
  auto M=NewObject<UProceduralMeshComponent>(F);Own(M);F->Sheets[K]=M;
  M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCastShadow(false);M->SetVisibleInRayTracing(false);
  TArray<FVector> P,N;TArray<FVector2D> UV,Age;TArray<FColor> C;TArray<int32> I;
  for(int32 q=0;q<Capacity[K];q++)for(int32 v=0;v<4;v++){
   P.Add(FVector::ZeroVector);N.Add(FVector::UpVector);UV.Add(FVector2D(v&1,v>>1));Age.Add(FVector2D::ZeroVector);C.Add(FColor(0,0,0,0));
   if(!v){const int32 b=4*q;I.Append({b,b+1,b+2,b+2,b+1,b+3});}
  }
  M->CreateMeshSection(0,P,I,N,UV,Age,TArray<FVector2D>(),TArray<FVector2D>(),C,TArray<FProcMeshTangent>(),false);
  M->SetMaterial(0,Look(Names[K]));M->SetVisibility(false);F->Motes[K].Reserve(Capacity[K]);
 }
 for(int32 i=0;i<2;i++){
  auto L=NewObject<UPointLightComponent>(F);Own(L);F->Lights[i]=L;
  L->SetIntensity(0);L->SetAttenuationRadius(2100);L->SetSourceRadius(5);L->SetCastShadows(true);L->SetVisibility(false);
  F->Tails[i]=NewObject<UAudioComponent>(F);F->Tails[i]->bAutoActivate=false;F->Tails[i]->bAutoDestroy=false;Own(F->Tails[i]);
 }
 static const float Falloff[]={2200,4600,15000};
 for(int32 i=0;i<3;i++){
  auto S=NewObject<USoundAttenuation>(F);F->Reaches[i]=S;auto& A=S->Attenuation;
  A.bAttenuate=true;A.bSpatialize=true;A.AttenuationShapeExtents=FVector(i==2?500:i==1?190:120,0,0);A.FalloffDistance=Falloff[i];
  A.DistanceAlgorithm=EAttenuationDistanceModel::NaturalSound;A.dBAttenuationAtMax=-50;
  A.bEnableOcclusion=true;A.OcclusionTraceChannel=ECC_WorldStatic;A.OcclusionLowPassFilterFrequency=i==2?2600:1300;A.OcclusionVolumeAttenuation=i==2?.7f:.42f;A.OcclusionInterpolationTime=.12f;
  A.bEnableReverbSend=true;A.ReverbWetLevelMin=.12f;A.ReverbWetLevelMax=.48f;A.ReverbDistanceMin=120;A.ReverbDistanceMax=2400;
 }
 auto Round=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 F->Cases.SetNum(CaseCount);
 for(int32 i=0;i<CaseCount;i++){
  auto M=NewObject<UStaticMeshComponent>(F);Own(M);M->SetStaticMesh(Round);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCastShadow(false);M->SetVisibility(false);
  if(auto D=UMaterialInstanceDynamic::Create(Look(TEXT("M_Casing")),F))M->SetMaterial(0,D);
  F->CaseMeshes.Add(M);
 }
 F->MarkState.SetNum(BulletMarks+BloodMarks);
 for(int32 i=0;i<BulletMarks+BloodMarks;i++){
  auto D=NewObject<UDecalComponent>(F);Own(D);D->SetDecalMaterial(UMaterialInstanceDynamic::Create(Look(TEXT("M_BloodDecal")),F));
  D->SetFadeScreenSize(.004f);D->SetVisibility(false);F->Marks.Add(D);
 }
 return F;
}
USoundBase* AGunFX::Sound(const FString& Name){
 if(auto Found=Library.Find(Name))return *Found;
 auto S=Name.StartsWith(TEXT("Zombie"))?nullptr:LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/Guns/Audio/%s.%s"),*Name,*Name),nullptr,LOAD_NoWarn);
 if(!S)S=LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/CombatAudio/%s.%s"),*Name,*Name),nullptr,LOAD_NoWarn);
 if(!S)S=LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/Maps/Audio/%s.%s"),*Name,*Name),nullptr,LOAD_NoWarn);
 // Patient Zero's feet and the wind of her leap are in these two, and were silent until they were looked for here.
 for(const TCHAR* In:{TEXT("Blackwood"),TEXT("Transit")})if(!S)S=LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/%s/Audio/%s.%s"),In,*Name,*Name),nullptr,LOAD_NoWarn);
 if(!S)UE_LOG(LogTemp,Error,TEXT("GUNFX missing sound %s"),*Name);
 Library.Add(Name,S);return S;
}
void AGunFX::Warm(){MarkPaint(false);MarkPaint(true);Night::FireWarm(this);BlastWarm(this);
 static const struct{const TCHAR* Name;int32 Takes;} All[]={{TEXT("Alert"),4},{TEXT("Case"),4},{TEXT("CaseWood"),2},{TEXT("Death"),3},{TEXT("Dry"),3},{TEXT("FarPistol"),3},{TEXT("FarRifle"),3},{TEXT("FarShotgun"),2},{TEXT("Feed"),3},{TEXT("HitDirt"),2},{TEXT("HitFlesh"),3},{TEXT("HitGlass"),1},{TEXT("HitHead"),2},{TEXT("HitMetal"),2},{TEXT("HitStone"),2},{TEXT("HitWood"),2},{TEXT("Idle"),4},{TEXT("Pain"),3},{TEXT("Pump"),3},{TEXT("Shell"),2},{TEXT("ShellIn"),4},{TEXT("RayShot"),4},{TEXT("ShotPistol"),5},{TEXT("ShotQuiet"),4},{TEXT("ShotMarksman"),5},{TEXT("ShotSnap"),5},{TEXT("FarMarksman"),3},{TEXT("FarSnap"),3},{TEXT("TailInMarksman"),2},{TEXT("TailInSnap"),2},{TEXT("TailOutMarksman"),2},{TEXT("TailOutSnap"),2},{TEXT("ShotRifle"),6},{TEXT("ShotShotgun"),4},{TEXT("TailInPistol"),2},{TEXT("TailInRifle"),2},{TEXT("TailInShotgun"),2},{TEXT("TailOutPistol"),2},{TEXT("TailOutRifle"),2},{TEXT("TailOutShotgun"),2},{TEXT("ZombieAttack"),4},{TEXT("ZombieGroan"),4}};
 for(const auto& E:All)for(int32 i=0;i<E.Takes;i++)Sound(FString::Printf(TEXT("%s%d"),E.Name,i));
 for(auto Name:{TEXT("BoltRifle"),TEXT("SlidePistol"),TEXT("MagInPistol"),TEXT("MagInRifle"),TEXT("MagOutPistol"),TEXT("MagOutRifle"),TEXT("Draw"),TEXT("HordeCall"),TEXT("RayBurn"),TEXT("RayCell"),TEXT("RewardRiff"),TEXT("RewardLong"),TEXT("Pocket"),TEXT("Wreck"),TEXT("Hinge")})Sound(Name);
}
// A different take from last time, so repeated sounds never machine-gun.
FString AGunFX::Vary(const TCHAR* Name,int32 Count){
 int32& Before=Last.FindOrAdd(Name,-1);int32 Take=FMath::RandRange(0,FMath::Max(0,Count-(Before<0?1:2)));
 if(Before>=0&&Count>1&&Take>=Before)Take++;
 Before=Count>1?Take:0;return FString::Printf(TEXT("%s%d"),Name,Before);
}
// Some recordings are marked as endless, for beds that are held and stopped by whoever plays them. Started from here nobody holds them: each start left one more
// running until the program closed, through every town of the night line, and a handful of them together hum like a hive. Here they are a short stretch that fades by itself.
static float Stretch(const USoundBase* S){
 static TSet<FName> Told;if(!Told.Contains(S->GetFName())){Told.Add(S->GetFName());UE_LOG(LogTemp,Warning,TEXT("SOUND %s is endless and was started as a single sound: it fades after a moment"),*S->GetName());}
 const auto W=Cast<USoundWave>(S);return W?FMath::FRandRange(0.f,FMath::Max(0.f,W->Duration-3)):0.f; // GetDuration says forever for these
}
void AGunFX::Cue(const FString& Name,float Volume,float Pitch){
 auto S=Sound(Name);if(!S)return;if(!S->IsLooping()){UGameplayStatics::PlaySound2D(this,S,Volume,Pitch);return;}
 if(auto C=UGameplayStatics::SpawnSound2D(this,S,Volume,Pitch,Stretch(S)))C->FadeOut(1.6f,0);
}
void AGunFX::At(const FString& Name,const FVector& Point,float Volume,float Pitch,int32 Reach){
 auto S=Sound(Name);if(!S)return;USoundAttenuation* Far=Reaches[FMath::Clamp(Reach,0,2)];
 if(!S->IsLooping()){UGameplayStatics::PlaySoundAtLocation(this,S,Point,FRotator::ZeroRotator,Volume,Pitch,0,Far);return;}
 if(auto C=UGameplayStatics::SpawnSoundAtLocation(this,S,Point,FRotator::ZeroRotator,Volume,Pitch,Stretch(S),Far))C->FadeOut(1.6f,0);
}
void AGunFX::Emit(int32 Kind,const FMote& M){
 if(Motes[Kind].Num()<Capacity[Kind]){Motes[Kind].Add(M);return;}
 int32 Old=0;for(int32 i=1;i<Motes[Kind].Num();i++)if(Motes[Kind][i].Age/Motes[Kind][i].Life>Motes[Kind][Old].Age/Motes[Kind][Old].Life)Old=i;
 Motes[Kind][Old]=M;
}
void AGunFX::Fire(int32 Tool,const FVector& Muzzle,const FVector& Way,bool Mine,bool Indoor,int32 Side){
 const bool Arc=Tool==4,Quiet=Tool==2&&Side==3,Heavy=Tool==2&&Side==1,Small=Tool==2&&Side==2;const TCHAR* Name=Tool==3?TEXT("Shotgun"):Tool==5?TEXT("Rifle"):Heavy?TEXT("Marksman"):Small?TEXT("Snap"):TEXT("Pistol");
 const int32 Takes=Tool==3?4:Tool==5?6:5,Slot=Mine?0:1;const float Pitch=Any(.97f,1.03f);
 const FVector Ear=[&]{auto PC=GetWorld()->GetFirstPlayerController();return PC&&PC->PlayerCameraManager?PC->PlayerCameraManager->GetCameraLocation():Muzzle;}();
 const float Gap=FVector::Dist(Ear,Muzzle);
 if(Arc){
  const FString Zap=Vary(TEXT("RayShot"),4);if(Mine)Cue(Zap,.72f,Pitch);else At(Zap,Muzzle,.85f,Pitch,2);
 }else{
  const float Level=Tool==3?1.15f:Tool==5?.92f:Quiet?.62f:Heavy?1.1f:.95f,Away=FMath::Clamp((Gap-1800)/3200.f,0.f,1.f);
  const FString Body=Quiet?Vary(TEXT("ShotQuiet"),4):Vary(*(FString(TEXT("Shot"))+Name),Takes);
  if(Mine)Cue(Body,Level,Pitch);
  else{
   if(Away<1)At(Body,Muzzle,Level*(1-Away),Pitch,2);
   if(Away>0&&!Quiet)At(Vary(*(FString(TEXT("Far"))+Name),Tool==3?2:3),Muzzle,1.5f*Away,Pitch,2);
  }
  // One tail per shooter: a new shot takes over the last echo instead of stacking on it.
  if(auto S=Sound(Vary(*(FString(Indoor?TEXT("TailIn"):TEXT("TailOut"))+Name),2))){
   auto T=Tails[Slot].Get();T->Stop();T->SetSound(S);T->SetPitchMultiplier(Any(.98f,1.02f));T->bAllowSpatialization=!Mine;T->AttenuationSettings=Mine?nullptr:Reaches[2];
   T->SetWorldLocation(Muzzle);T->SetVolumeMultiplier((Indoor?.72f:.62f)*(Tool==3?1.2f:Quiet?.16f:Heavy?1.15f:1.f));T->Play();
  }
 }
 static const float Watts[]={0,0,34000,78000,21000,38000};static const float Fires[]={0,0,13,27,9,19};
 Lights[Slot]->SetWorldLocation(Muzzle+Way*14+FVector(0,0,3));Lights[Slot]->SetLightColor(Arc?FLinearColor(.12,.7,1):FLinearColor(1,.60,.27));
 Power[Slot]=Watts[Tool]*(Quiet?.06f:1.f)*Any(.8f,1.15f);Glow[Slot]=1;Lights[Slot]->SetIntensity(Power[Slot]);Lights[Slot]->SetVisibility(true);
 const FColor Hot=Arc?FColor(60,170,255,255):FColor(255,150,58,255);
 for(int32 i=0;i<(Tool==3?3:2);i++){FMote M;M.P=Muzzle+Way*(4+i*Fires[Tool]*.42f);M.V=Way*60;M.Life=Any(.032f,.05f);M.Size=Fires[Tool]*(Quiet?.28f:1.f)*Any(.8f,1.15f)*(1-.24f*i);M.Turn=Any(0,360);M.Seed=Any(0,1);M.C=Hot;Emit(Flame,M);}
 if(Arc)return;
 const int32 Puffs=Tool==3?7:Tool==5?2:3;
 for(int32 i=0;i<Puffs;i++){FMote M;M.P=Muzzle+Way*Any(2,14);M.V=Way*Any(60,Tool==3?420:260)+FMath::VRand()*22+FVector(0,0,12);M.Life=Any(.7f,Tool==3?2.1f:1.3f);M.Size=Any(3,6);M.Grow=Any(14,Tool==3?42:26);M.Drag=4.2f;M.Fall=-9;M.Turn=Any(0,360);M.Spin=Any(-25,25);M.Seed=Any(0,1);const uint8 G=uint8(Any(120,150));M.C=FColor(G,G,G+4,uint8(Any(40,Tool==3?92:62)));Emit(Smoke,M);}
 for(int32 i=0;i<(Tool==3?12:4);i++){FMote M;M.P=Muzzle;M.V=(Way+FMath::VRand()*.24f)*Any(500,1700);M.Life=Any(.05f,.16f);M.Size=Any(.25f,.5f);M.Drag=3;M.Fall=500;M.Streak=true;M.C=FColor(255,168,70,220);Emit(Spark,M);}
}
void AGunFX::Wisp(const FVector& Muzzle,float Strength){
 FMote M;M.P=Muzzle+FMath::VRand();M.V=FVector(Any(-5,5),Any(-5,5),Any(18,34));M.Life=Any(.7f,1.2f);M.Size=1.2f;M.Grow=Any(5,9);M.Drag=1.2f;M.Turn=Any(0,360);M.Spin=Any(-50,50);M.Seed=Any(0,1);M.C=FColor(150,150,154,uint8(52*FMath::Clamp(Strength,0.f,1.f)));Emit(Smoke,M);
}
void AGunFX::Scuff(const FVector& At,const FVector& Along,float Strength){
 {FMote M;M.P=At+FVector(Any(-6,6),Any(-6,6),Any(0,5));M.V=Along*Any(.10f,.30f)+FVector(Any(-26,26),Any(-26,26),Any(14,46));M.Life=Any(.45f,.9f);M.Size=Any(4,8);M.Grow=Any(26,52);M.Drag=2.4f;M.Turn=Any(0,360);M.Spin=Any(-60,60);M.Seed=Any(0,1);M.C=FColor(122,116,106,uint8(60*Strength));Emit(Smoke,M);}
 if(FMath::FRand()<.5f*Strength){FMote M;M.P=At+FVector(0,0,2);M.V=Along*Any(.25f,.6f)+FVector(Any(-70,70),Any(-70,70),Any(40,150));M.Life=Any(.25f,.5f);M.Size=Any(.35f,.8f);M.Drag=.8f;M.Fall=-620;M.C=FColor(70,64,56,220);Emit(Smoke,M);}
}
void AGunFX::Steam(const FVector& Vent,const FVector& Way,float Strength){
 FMote M;M.P=Vent;M.V=Way*Any(38,85)*(.4f+.6f*Strength)+FVector(0,0,Any(10,26));M.Life=Any(.45f,.95f);M.Size=Any(.8f,1.6f);M.Grow=Any(9,17);M.Drag=2.6f;M.Turn=Any(0,360);M.Spin=Any(-70,70);M.Seed=Any(0,1);M.C=FColor(196,202,208,uint8(40+70*FMath::Clamp(Strength,0.f,1.f)));Emit(Smoke,M);
 if(FMath::FRand()<.35f*Strength){FMote S;S.P=Vent;S.V=(Way+FMath::VRand()*.6f)*Any(60,260);S.Life=Any(.15f,.4f);S.Size=Any(.12f,.25f);S.Fall=500;S.Drag=1.5f;S.Streak=true;S.C=FColor(255,130,40,230);Emit(Spark,S);}
}
void AGunFX::Blaze(const FVector& Body){
 if(Night::FireReady()){for(int32 i=0;i<2;i++)Night::FireTongue(this,Body+FVector(Any(-15,15),Any(-15,15),Any(-50,18)),Any(26,46),Any(.28f,.5f),FVector(Any(-14,14),Any(-14,14),Any(10,50)));if(FMath::FRand()<.5f)Night::FireSpark(this,Body+FVector(Any(-15,15),Any(-15,15),Any(-10,40)),FVector(Any(-60,60),Any(-60,60),Any(90,240)),Any(.35f,.9f));}else
 for(int32 i=0;i<4;i++){FMote M;M.P=Body+FVector(Any(-17,17),Any(-17,17),Any(-52,32));M.V=FVector(Any(-14,14),Any(-14,14),Any(70,150));M.Life=Any(.22f,.42f);M.Size=Any(8,16);M.Grow=Any(-14,6);M.Drag=1.2f;M.Turn=Any(0,360);M.Spin=Any(-120,120);M.Seed=Any(0,1);M.C=FColor(255,uint8(Any(96,150)),34,235);Emit(Flame,M);}
 if(!Night::FireReady())for(int32 i=0;i<2;i++){FMote M;M.P=Body+FVector(Any(-15,15),Any(-15,15),Any(-20,40));M.V=FVector(Any(-60,60),Any(-60,60),Any(90,260));M.Life=Any(.3f,.8f);M.Size=Any(.2f,.42f);M.Drag=1.4f;M.Fall=-60;M.Streak=true;M.C=FColor(255,150,50,235);Emit(Spark,M);}
 if(FMath::FRand()<.4f){FMote M;M.P=Body+FVector(0,0,45);M.V=FVector(Any(-10,10),Any(-10,10),Any(45,80));M.Life=Any(.8f,1.4f);M.Size=6;M.Grow=Any(16,28);M.Drag=1;M.Turn=Any(0,360);M.Spin=Any(-30,30);M.Seed=Any(0,1);M.C=FColor(38,34,32,70);Emit(Smoke,M);}
}
void AGunFX::Jolt(const FVector& From,const FVector& To){
 const FVector Path=To-From;const int32 Steps=FMath::Clamp(int32(Path.Size()/45),3,12);if(Path.SizeSquared()<100)return;
 for(int32 Pass=0;Pass<2;Pass++){FVector A=From;for(int32 i=1;i<=Steps;i++){const FVector B=From+Path*(double(i)/Steps)+(i<Steps?FMath::VRand()*Any(4,16):FVector::ZeroVector);FMote M;M.P=(A+B)*.5;M.V=(B-A).GetSafeNormal()*.01;M.Life=Any(.07f,.13f);M.Size=Pass?.5f:1.3f;M.Grow=float((B-A).Size())*.5f;M.Streak=true;M.C=Pass?FColor(215,250,255,255):FColor(70,190,255,220);Emit(Spark,M);A=B;}}
 for(int32 i=0;i<4;i++){FMote M;M.P=To;M.V=FMath::VRand()*Any(100,420);M.Life=Any(.1f,.26f);M.Size=Any(.22f,.42f);M.Drag=2;M.Fall=300;M.Streak=true;M.C=FColor(90,215,255,235);Emit(Spark,M);}
}
void AGunFX::Eject(int32 Tool,const FVector& Port,const FVector& Right,const FVector& Carried){
 const int32 i=NextCase++%CaseCount;FCase& C=Cases[i];C=FCase();C.P=Port;C.Age=0;C.Rest=false;C.Shell=Tool==3;
 C.V=Carried+Right*Any(150,235)+FVector(0,0,Any(95,165))+FMath::VRand()*22;C.R=Right.Rotation();C.Spin=FVector(Any(-900,900),Any(500,1300),Any(-700,700));
 const FVector S=Tool==3?FVector(.021,.021,.062):Tool==5?FVector(.0096,.0096,.045):FVector(.0098,.0098,.0193);
 auto M=CaseMeshes[i].Get();M->SetWorldScale3D(S*1.12f);M->SetVisibility(true);M->SetWorldLocationAndRotation(C.P,C.R);
 if(auto D=Cast<UMaterialInstanceDynamic>(M->GetMaterial(0)))D->SetScalarParameterValue(TEXT("Hull"),Tool==3?1:0);
}
void AGunFX::Trace(const FVector& From,const FVector& To,int32 Tool){
 const FVector Path=To-From;const float Length=Path.Size();if(Tool==9){if(Length<10)return;FMote M;M.P=From+Path*.5;M.V=Path/Length*.01;M.Life=.09f;M.Size=1.5f;M.Grow=Length*.5f;M.Streak=true;M.C=FColor(255,176,70,255);Emit(Spark,M);return;} // a glowing line on the floor: the way through the Foreman's fire
 if(Length<250)return;
 const FVector Way=Path/Length;
 if(Tool==4){ // a hot thread of light with a bolt running along it
  const float Speed=15000;
  for(int32 i=0;i<2;i++){FMote M;M.P=From+Path*.5;M.V=Way*.01;M.Life=i?.045f:.09f;M.Size=i?.34f:.95f;M.Grow=Length*.5f;M.Streak=true;M.C=i?FColor(215,255,255,255):FColor(40,170,255,150);Emit(Spark,M);}
  for(int32 i=0;i<3;i++){FMote M;M.P=From+Way*(20+i*42);M.V=Way*Speed;M.Life=FMath::Min((Length-(20+i*42))/Speed,.16f);M.Size=1.5f-.35f*i;M.Streak=true;M.C=FColor(120,235,255,255);if(M.Life>.004f)Emit(Spark,M);}
  for(int32 i=0;i<7;i++){FMote M;M.P=To-Way*2;M.V=(FMath::VRand()-Way*.6f)*Any(120,620);M.Life=Any(.1f,.34f);M.Size=Any(.25f,.5f);M.Drag=2.4f;M.Fall=300;M.Streak=true;M.C=FColor(90,215,255,235);Emit(Spark,M);}
  FMote M;M.P=To-Way*3;M.Life=.07f;M.Size=Any(15,21);M.Turn=Any(0,360);M.Seed=Any(0,1);M.C=FColor(60,185,255,255);Emit(Flame,M);
  return;
 }
 if(Tool==7){ // a jagged arc, built from short bright segments
  const int32 Steps=FMath::Clamp(int32(Length/90),3,Tool==7?40:26);FVector A=From;
  for(int32 i=1;i<=Steps;i++){const FVector B=From+Path*(double(i)/Steps)+(i<Steps?FMath::VRand()*Any(4,Tool==7?26:15):FVector::ZeroVector);FMote M;M.P=(A+B)*.5;M.V=(B-A).GetSafeNormal()*.01;M.Life=Tool==7?.5f:.1f;M.Size=Tool==7?2.6f:1.1f;M.Grow=float((B-A).Size())*.5f;M.Streak=true;M.C=FColor(70,190,255,255);Emit(Spark,M);A=B;}
  return;
 }
 FMote M;const float Speed=26000;M.P=From+Way*FMath::Min(220.f,Length*.2f);M.V=Way*Speed;M.Life=FMath::Min((Length-240)/Speed,.11f);M.Size=.42f;M.Streak=true;M.C=FColor(255,196,120,Tool==5?150:105);if(M.Life>.004f)Emit(Spark,M);
}
void AGunFX::Mark(bool Red,const FVector& Point,const FVector& Normal,float Size,const FLinearColor& Tone,float Grow){
 const int32 Base=Red?BulletMarks:0;int32 i=Base+NextMark[Red]++%BloodMarks;
 if(Red)while(Vats.ContainsByPredicate([&](const FVat& V){return V.Mark==i;}))i=Base+NextMark[Red]++%BloodMarks; // acid keeps its mark while it burns
 auto D=Marks[i].Get();
 FRotator R=(-Normal).Rotation();R.Roll=Any(0,360);
 D->DecalSize=FVector(Red?26:7,1,1);D->SetWorldLocationAndRotation(Point,R);D->SetVisibility(true);
 MarkState[i].Age=0;MarkState[i].Grow=Grow;MarkState[i].Size=Size;D->SetWorldScale3D(FVector(1,Size,Size)*(Grow>0?FVector(1,.25,.25):FVector::OneVector));
 if(auto M=Cast<UMaterialInstanceDynamic>(D->GetDecalMaterial())){M->SetScalarParameterValue(TEXT("Cell"),FMath::RandRange(0,3));M->SetScalarParameterValue(TEXT("Fade"),1);M->SetVectorParameterValue(TEXT("Tone"),Tone);}
}
void AGunFX::Strike(const FVector& Point,const FVector& Normal,const FVector& Way,ESurface Surface,bool Quiet){
 if(Surface>=ESurface::Flesh&&Surface<=ESurface::None)return;
 static const TCHAR* Names[]={TEXT("HitStone"),TEXT("HitMetal"),TEXT("HitDirt"),TEXT("HitWood"),TEXT("HitGlass")};static const int32 Takes[]={2,2,2,2,1};
 int32 Kind=MarkOf(Surface);Scar(Point,Normal,Way,Kind);
 const FColor Dust[]={Kind==MSnow?FColor(208,218,230):Kind==MBrick?FColor(122,74,56):FColor(120,114,106),FColor(74,76,80),FColor(62,50,38),FColor(112,88,60),FColor(150,160,165)};
 const int32 S=SoundsLike(Kind);const FVector Bounce=(Way-2*(Way|Normal)*Normal).GetSafeNormal();
 if(!Quiet)At(Vary(Names[S],Takes[S]),Point,.8f,Any(.93f,1.08f),0);
 const int32 Sparks=S==1?13:S==0?5:0,Chips=S==1?2:S==4?14:S==3?11:12,Puffs=S==1?1:Quiet?2:4;const bool Splash=Surface==ESurface::Water||(Wet&&S!=1&&S<4&&Normal.Z>.75);
 for(int32 i=0;i<Sparks;i++){FMote M;M.P=Point+Normal*2;M.V=(Bounce*.7f+Normal*.5f+FMath::VRand()*.7f)*Any(200,900);M.Life=Any(.12f,.45f);M.Size=Any(.22f,.42f);M.Drag=1.5f;M.Fall=980;M.Streak=true;M.C=FColor(255,190,96,235);Emit(Spark,M);}
 for(int32 i=0;i<Chips;i++){FMote M;M.P=Point+Normal*2;M.V=(Normal+FMath::VRand()*.8f)*Any(110,430);M.Life=Any(.35f,.8f);M.Size=Any(.3f,.95f);M.Fall=980;M.Drag=.6f;M.C=Dust[S];M.C.A=255;Emit(Drop,M);}
 // Metal also sheds a few slow, glowing flakes that fall away after the flash.
 if(S==1&&!Quiet)for(int32 i=0;i<5;i++){FMote M;M.P=Point+Normal*2;M.V=(Normal+FMath::VRand()*.9f)*Any(60,240);M.Life=Any(.5f,1.1f);M.Size=Any(.18f,.3f);M.Drag=.8f;M.Fall=720;M.Streak=true;M.C=FColor(255,120,36,210);Emit(Spark,M);}
 // Standing water jumps in a crown; dry ground leaves a haze that hangs and sinks.
 if(Splash)for(int32 i=0;i<16;i++){FMote M;const float A=Any(0,2*PI);M.P=Point+Normal;M.V=FVector(FMath::Cos(A),FMath::Sin(A),0)*Any(20,110)+Normal*Any(120,330);M.Life=Any(.3f,.6f);M.Size=Any(.25f,.7f);M.Fall=980;M.C=FColor(120,136,150,150);Emit(Drop,M);}
 else if(!Quiet&&S!=1&&S<4)for(int32 i=0;i<2;i++){FMote M;M.P=Point+Normal*Any(6,14);M.V=Normal*Any(14,44)+FMath::VRand()*9;M.Life=Any(1.8f,3.2f);M.Size=Any(7,11);M.Grow=Any(26,44);M.Drag=1.6f;M.Fall=2;M.Turn=Any(0,360);M.Spin=Any(-9,9);M.Seed=Any(0,1);M.C=Dust[S];M.C.A=uint8(Any(24,42));Emit(Smoke,M);}
 for(int32 i=0;i<Puffs;i++){FMote M;M.P=Point+Normal*Any(2,7);M.V=Normal*Any(40,190)+FMath::VRand()*30;M.Life=Any(.5f,1.25f);M.Size=Any(3,6);M.Grow=Any(12,30);M.Drag=4;M.Fall=-6;M.Turn=Any(0,360);M.Spin=Any(-30,30);M.Seed=Any(0,1);M.C=Dust[S];M.C.A=uint8(Any(70,125));Emit(Smoke,M);}
}
void AGunFX::Blood(const FVector& Point,const FVector& Way,ESurface Part,float Amount,bool Quiet){
 const bool Head=Part==ESurface::Head;
 if(!Quiet)At(Vary(Head?TEXT("HitHead"):TEXT("HitFlesh"),Head?2:3),Point,Head?1.f:.85f,Any(.94f,1.07f),1);
 const int32 Drops=FMath::RoundToInt((Head?20:9)*Amount),Mist=Head?5:3;
 for(int32 i=0;i<Drops;i++){FMote M;const bool Back=i%4==0;M.P=Point;M.V=((Back?-Way:Way)+FMath::VRand()*(Head?.75f:.5f)+FVector(0,0,.22))*Any(90,Head?520:360);M.Life=Any(.35f,.85f);M.Size=Any(.35f,Head?1.5f:1.05f);M.Fall=980;M.Drag=.7f;M.C=FColor(uint8(Any(22,44)),2,1,245);Emit(Drop,M);}
 for(int32 i=0;i<Mist;i++){FMote M;M.P=Point+FMath::VRand()*2;M.V=Way*Any(20,150)+FMath::VRand()*28;M.Life=Any(.25f,.6f);M.Size=Any(3,5);M.Grow=Any(26,Head?64:42);M.Drag=5;M.Fall=60;M.Turn=Any(0,360);M.Seed=Any(0,1);M.C=FColor(58,5,3,uint8(Any(95,160)));Emit(Smoke,M);}
 // Spatter lands on whatever stands behind, or on the ground beneath.
 FHitResult Behind;FCollisionObjectQueryParams Solid(ECC_WorldStatic);
 const FVector Throw=(Way+FMath::VRand()*.2f+FVector(0,0,-.12)).GetSafeNormal();
 if(GetWorld()->LineTraceSingleByObjectType(Behind,Point,Point+Throw*(Head?330:230),Solid))Mark(true,Behind.ImpactPoint,Behind.ImpactNormal,Any(22,Head?52:36)*FMath::Lerp(1.f,.6f,float(Behind.Distance)/330),FLinearColor::White);
 if((Head||FMath::FRand()<.5f)&&GetWorld()->LineTraceSingleByObjectType(Behind,Point+Way*Any(10,70),Point+Way*Any(10,70)-FVector(0,0,260),Solid))Mark(true,Behind.ImpactPoint,Behind.ImpactNormal,Any(14,Head?40:26),FLinearColor::White);
}
void AGunFX::Pool(const FVector& Spot){
 FHitResult Floor;if(GetWorld()->LineTraceSingleByObjectType(Floor,Spot+FVector(0,0,40),Spot-FVector(0,0,150),FCollisionObjectQueryParams(ECC_WorldStatic)))Mark(true,Floor.ImpactPoint,Floor.ImpactNormal,Any(50,78),FLinearColor(.8,.8,.8),5);
}
void AGunFX::DrawSheet(int32 K,const FVector& Eye,const FRotator& Facing){
 auto& Live=Motes[K];
 if(Live.IsEmpty()){if(Shown[K]){Shown[K]=false;Sheets[K]->SetVisibility(false);}return;}
 const int32 Count=Capacity[K]*4;TArray<FVector> P,N;TArray<FVector2D> UV,Age;TArray<FColor> C;
 P.SetNumUninitialized(Count);N.SetNumUninitialized(Count);UV.SetNumUninitialized(Count);Age.SetNumUninitialized(Count);C.SetNumUninitialized(Count);
 const FRotationMatrix Axes(Facing);const FVector Right=Axes.GetUnitAxis(EAxis::Y),Up=Axes.GetUnitAxis(EAxis::Z);const FVector Hidden=Live[0].P;
 for(int32 q=0;q<Capacity[K];q++){
  const bool Used=q<Live.Num();FVector X=FVector::ZeroVector,Y=X,O=Hidden;FColor Tint(0,0,0,0);FVector2D A=FVector2D::ZeroVector;
  if(Used){
   const FMote& M=Live[q];const float T=M.Age/M.Life;O=M.P;A=FVector2D(T,M.Seed);Tint=M.C;
   if(M.Streak){
    const FVector Way=M.V.GetSafeNormal();const float Long=M.Grow>0?M.Grow:FMath::Clamp(float(M.V.Size())*.011f,1.5f,240.f);
    X=Way*Long;Y=FVector::CrossProduct(Way,(O-Eye).GetSafeNormal()).GetSafeNormal()*M.Size*FMath::Max(1.f,float(FVector::Dist(O,Eye))*.0011f);Tint.A=uint8(M.C.A*(1-T*T));
   }else{
    const float S=M.Size+M.Grow*(1-FMath::Exp(-3*T))*1.05f,R=FMath::DegreesToRadians(M.Turn),Co=FMath::Cos(R)*S,Si=FMath::Sin(R)*S;X=Right*Co+Up*Si;Y=Up*Co-Right*Si;
    if(K==Smoke)Tint.A=uint8(M.C.A*FMath::Min(1.f,T*14)*(1-T));
   }
  }
  for(int32 v=0;v<4;v++){const int32 i=4*q+v;P[i]=O+X*(v&1?1:-1)+Y*(v>>1?1:-1);N[i]=-Facing.Vector();UV[i]=FVector2D(v&1,v>>1);Age[i]=A;C[i]=Tint;}
 }
 Sheets[K]->UpdateMeshSection(0,P,N,UV,Age,TArray<FVector2D>(),TArray<FVector2D>(),C,TArray<FProcMeshTangent>());
 if(!Shown[K]){Shown[K]=true;Sheets[K]->SetVisibility(true);}
}
// ---- hazards: acid, bursts, screams and the like (Night::EEffect)
void AGunFX::Glimmer(const FVector& P,const FLinearColor& C,float Watts,float Radius,float Fog){if(Asks.Num()<48){FGlow G;G.P=P;G.C=C;G.Watts=Watts;G.Radius=Radius;G.Fog=Fog;Asks.Add(G);}}
void AGunFX::Flare(const FVector& P,const FLinearColor& C,float Watts,float Radius,float Life){if(Glows.Num()>23)Glows.RemoveAt(0);FGlow G;G.P=P;G.C=C;G.Watts=Watts;G.Radius=Radius;G.Life=Life;Glows.Add(G);}
void AGunFX::Hush(){
 for(const auto& V:Vats)if(MarkState.IsValidIndex(V.Mark))MarkState[V.Mark].Age=FMath::Max(MarkState[V.Mark].Age,80.f);
 Arcs.Reset();Omens.Reset();Vats.Reset();Glows.Reset();Asks.Reset();Night::FireHush();
}
// The town these marks were on is gone.
void AGunFX::Wipe(){Hush();BlastWipe();Scars().Wipe();Skins().Wipe();for(int32 i=0;i<Marks.Num();i++){if(Marks[i])Marks[i]->SetVisibility(false);if(MarkState.IsValidIndex(i))MarkState[i].Age=1e6f;}}
namespace Night {FString BossSound(const TCHAR* Name,int32 Takes,const TCHAR* Else);} // in Hazards.inl
#include "Fire.inl"
#include "BlastFX.inl"
void AGunFX::Show(uint8 Kind,const FVector& A,const FVector& B,float Size){
 using namespace Night;const bool Hot=Size<0&&(Kind==FxLob||Kind==FxSplash||Kind==FxPool||Kind==FxMark);if(Hot)Size=-Size; // fire instead of acid
 const auto Smokes=[&](int32 N,const FVector& P,float Out,float Up,float Big,float Grow,float Life,FColor C){for(int32 i=0;i<N;i++){FMote M;const FVector W=FMath::VRand();M.P=P+W*Big;M.V=FVector(W.X*Out,W.Y*Out,FMath::Abs(W.Z)*Up);M.Life=Life*Any(.7f,1.3f);M.Size=Big*Any(.7f,1.2f);M.Grow=Grow*Any(.7f,1.3f);M.Drag=2.6f;M.Turn=Any(0,360);M.Spin=Any(-25,25);M.Seed=Any(0,1);M.C=C;Emit(Smoke,M);}};
 const auto Ring=[&](int32 N,const FVector& P,float Speed,float Life,float Big,float Grow,FColor C){for(int32 i=0;i<N;i++){FMote M;const float T=2*PI*(i+Any(0,.6f))/N;const FVector W(FMath::Cos(T),FMath::Sin(T),0);M.P=P+W*20;M.V=W*Speed+FVector(0,0,Any(5,40));M.Life=Life*Any(.8f,1.2f);M.Size=Big;M.Grow=Grow;M.Drag=2.4f;M.Turn=Any(0,360);M.Seed=Any(0,1);M.C=C;Emit(Smoke,M);}};
 const auto Drops=[&](int32 N,const FVector& P,float Speed,float Big,FColor C){for(int32 i=0;i<N;i++){FMote M;FVector W=FMath::VRand();W.Z=FMath::Abs(W.Z)*.9+.2;M.P=P;M.V=W*Speed*Any(.35f,1);M.Life=Any(.45f,1.f);M.Size=Big*Any(.4f,1);M.Fall=980;M.Drag=.5f;M.C=C;Emit(Drop,M);}};
 const auto Sparks=[&](int32 N,const FVector& P,float Speed,float Life,FColor C,bool Flat=false){for(int32 i=0;i<N;i++){FMote M;FVector W=FMath::VRand();if(Flat)W=W.GetSafeNormal2D();M.P=P;M.V=W*Speed*Any(.5f,1);M.Life=Life*Any(.6f,1.2f);M.Size=Any(.4f,.8f);M.Drag=2.2f;M.Fall=Flat?0:420;M.Streak=true;M.C=C;Emit(Spark,M);}};
 const auto Fires=[&](int32 N,const FVector& P,float Wide,float Big,float Life,FColor C){for(int32 i=0;i<N;i++){FMote M;M.P=P+FVector(Any(-Wide,Wide),Any(-Wide,Wide),Any(0,Big));M.V=FVector(0,0,Any(60,190));M.Life=Life*Any(.6f,1.2f);M.Size=Big*Any(.6f,1.1f);M.Drag=1;M.Turn=Any(0,360);M.Seed=Any(0,1);M.C=C;Emit(Flame,M);}};
 const FVector Low=A+FVector(0,0,12);
 switch(Kind){
 case FxLob:{FArc Q;Q.From=A;Q.To=B;Q.Flight=FMath::Max(.15f,Size);Q.Fire=Hot;if(Arcs.Num()<40)Arcs.Add(Q);At(Vary(TEXT("ZombieAttack"),4),A,.9f,.7f);At(Vary(TEXT("HitFlesh"),3),A,1.f,.55f);break;}
 case FxSplash:if(Hot){Burn(A,Any(60,85),3);if(Night::FireReady())for(int32 i=0;i<11;i++){const float T=2*PI*(i+Any(0,.8f))/11,R=Any(5,60);const FVector W(FMath::Cos(T),FMath::Sin(T),0);Night::FireTongue(this,A+W*R,Any(55,125),Any(.4f,.75f),W*Any(60,170)+FVector(0,0,Any(10,60)));}else Fires(7,Low,60,44,.2f,FColor(255,124,30,255));Sparks(22,Low,560,.7f,FColor(255,140,40,235));Smokes(6,Low,90,110,16,80,1.4f,FColor(36,32,30,130));Flare(A+FVector(0,0,40),FLinearColor(1,.42f,.08f),5200,650,.45f);At(TEXT("FarShotgun1"),A,.8f,.8f,1);break;}
  Drops(26,Low,430,1.7f,FColor(80,225,24,245));Smokes(7,Low,90,70,14,70,1.1f,FColor(84,150,30,120));Flare(A+FVector(0,0,40),FLinearColor(.25f,1,.08f),2600,520,.45f);At(Vary(TEXT("HitFlesh"),3),A,1.2f,.6f);break;
 case FxFire:case FxPool:{
  const bool Burns=Hot||Kind==FxFire;if(Burns&&Night::FireReady()){Night::FirePatch(this,A,Size,B.Z-A.Z>=1&&B.Z-A.Z<=30?float(B.Z-A.Z):7);At(Night::BossSound(TEXT("FirePuff"),3,TEXT("RayBurn")),A,Size<100?.32f:.6f,Any(.92f,1.12f),1);break;}
  FVat V;V.P=A;V.Radius=Size;V.Fire=Burns;if(B.Z-A.Z>=1&&B.Z-A.Z<=30)V.Age=7-float(B.Z-A.Z); // To may sit as many cm above At as the patch lasts seconds
  if(Burns&&Fresh())Burn(A,Size*1.15f);else{Mark(true,A+FVector(0,0,1),FVector::UpVector,Size*1.12f,Burns?FLinearColor(.12f,.5f,.6f):FLinearColor(3,75,10));V.Mark=BulletMarks+(NextMark[1]+BloodMarks-1)%BloodMarks;}
  if(Vats.Num()>19){const int32 Old=Vats[0].Mark;if(MarkState.IsValidIndex(Old))MarkState[Old].Age=FMath::Max(MarkState[Old].Age,79.f);Vats.RemoveAt(0);}Vats.Add(V);At(TEXT("RayBurn"),A,.5f,.6f);break;}
 case FxBurst:{
  Drops(44,A,640,2.6f,FColor(70,6,3,250));Drops(24,A,520,2.f,FColor(150,170,24,240));Smokes(14,A,260,130,26,130,1.7f,FColor(128,132,40,150));Smokes(6,A,120,60,20,80,.8f,FColor(92,10,6,170));Fires(3,A,20,46,.09f,FColor(190,220,70,255));
  Flare(A+FVector(0,0,30),FLinearColor(.8f,1,.15f),9000,900,.35f);At(TEXT("FarShotgun0"),A,1.5f,.62f,2);At(TEXT("HitHead0"),A,1.7f,.6f);At(TEXT("HitHead1"),A,1.5f,.45f);
  FHitResult H;for(int32 i=0;i<7;i++){FVector W=FMath::VRand();W.Z=i<3?-FMath::Abs(W.Z)-.6:W.Z*.5;if(GetWorld()->LineTraceSingleByObjectType(H,A,A+W.GetSafeNormal()*330,FCollisionObjectQueryParams(ECC_WorldStatic)))Mark(true,H.ImpactPoint,H.ImpactNormal,Any(40,95),FLinearColor::White);}
  break;}
 case FxScream:for(int32 k=0;k<3;k++)Sparks(26,A,FMath::Max(500.f,Size*2.2f)*(1-.24f*k),.42f,FColor(200,215,255,120),true);Ring(16,A,Size*1.1f,.7f,10,60,FColor(190,196,210,60));Flare(A,FLinearColor(.75f,.86f,1),2600,800,.5f);At(TEXT("HordeCall"),A,1.3f,1.25f,2);break;
 case FxSlam:Ring(26,Low,Size*2.5f,1.1f,24,100,FColor(116,106,92,150));Smokes(10,Low,120,230,24,100,1.5f,FColor(110,100,88,130));Drops(30,Low,560,1.9f,FColor(84,72,56,255));At(TEXT("FarShotgun1"),A,1.7f,.5f,2);At(Vary(TEXT("HitStone"),2),A,1.6f,.45f);break;
 case FxNuke:Burn(A,300,8);Fires(10,Low,160,220,.22f,FColor(255,246,226,255));Sparks(60,A+FVector(0,0,60),2600,.7f,FColor(255,236,200,255));Ring(36,Low,2600,1.6f,40,190,FColor(210,204,196,120));Flare(A+FVector(0,0,220),FLinearColor(1,.96f,.88f),240000,7000,1.1f);At(TEXT("FarShotgun0"),A,2,.4f,2);break;
 case FxShock:Burn(A,FMath::Clamp(Size*.35f,45.f,110.f),2);Sparks(24,A,900,.25f,FColor(110,210,255,255));for(int32 i=0;i<5;i++)Trace(A,A+FMath::VRand()*FMath::Max(260.f,Size),7);Flare(A,FLinearColor(.25f,.7f,1),6000,FMath::Max(500.f,Size*2),.3f);if(Size<=1000)At(Vary(TEXT("RayShot"),4),A,1.2f,.7f,2);break; // the Motorman's rings have a sound of their own
 case FxChiefIn:Ring(20,Low,700,1.6f,30,120,FColor(70,66,64,150));Flare(A+FVector(0,0,150),FLinearColor(1,.12f,.05f),9000,1400,1.4f);Cue(TEXT("HordeCall"),1.4f,.55f);break;
 case FxChiefDown:Drops(50,A,760,3,FColor(70,6,3,250));Smokes(14,A,240,220,34,150,2.2f,FColor(80,30,26,160));Ring(24,Low,900,1.4f,30,130,FColor(110,100,92,130));Flare(A+FVector(0,0,80),FLinearColor(1,.6f,.25f),16000,1500,1.f);At(TEXT("Death0"),A,2,.5f,2);At(TEXT("HordeCall"),A,1.3f,.42f,2);break;
 case FxMark:{FOmen O;O.P=A+FVector(0,0,5);O.Life=FMath::Max(.1f,float(B.Z-A.Z)*.01f);O.Radius=Hot?-Size:Size;O.Roof=Overhead(A);if(Omens.Num()<96)Omens.Add(O);if(Hot){At(Night::BossSound(TEXT("FirePuff"),3,TEXT("RayBurn")),A,.7f,1.1f,1);break;}At(Night::BossSound(TEXT("MotorMark"),3,TEXT("MotorCharge")),A,Size>200?1.f:.7f,FMath::Clamp(1.25f/O.Life,.8f,2.f),1);break;}
 case FxStrike:{ // down out of the roof in one stroke, and out along the floor
  const FVector Roof=Overhead(A);for(int32 i=0;i<4;i++)Jolt(Roof+FVector(Any(-60,60),Any(-60,60),0),Low+FVector(Any(-24,24),Any(-24,24),0));Trace(Roof,Low,7);
  for(int32 i=0;i<9;i++){const float T=2*PI*(i+Any(0,.8f))/9;Jolt(Low,Low+FVector(FMath::Cos(T),FMath::Sin(T),0)*Size*Any(.6f,1));}
  Burn(A,Size*.55f);Sparks(26,Low,820,.4f,FColor(120,215,255,255));Ring(12,Low,Size*2.f,.7f,12,60,FColor(96,98,104,90));Flare(A+FVector(0,0,110),FLinearColor(.45f,.75f,1),26000,1100,.32f);At(Vary(TEXT("MotorStrike"),3),A,1.5f,Any(.94f,1.06f),2);break;}
 case FxBlink:{
  for(int32 k=0;k<2;k++){const FVector& P=k?B:A;for(int32 i=0;i<7;i++)Jolt(P+FVector(0,0,Any(-80,90)),P+FVector(Any(-150,150),Any(-150,150),Any(-85,130)));Sparks(18,P,700,.35f,FColor(120,215,255,255));Flare(P,FLinearColor(.4f,.72f,1),14000,900,.35f);}
  Trace(A,B,7);At(Night::BossSound(TEXT("MotorJump"),2,TEXT("MotorBlink0")),B,1.6f,1,2);break;}
 case FxPickup:Sparks(22,A,420,.5f,FColor(130,255,190,240));Flare(A,FLinearColor(.35f,1,.6f),2600,520,.4f);At(TEXT("Draw"),A,1.1f,1.25f);At(TEXT("RayCell"),A,.9f,1.4f);break;
 }
}
// The ceiling above a spot, or as high as the current is drawn from when there is none.
FVector AGunFX::Overhead(const FVector& P) const{FHitResult H;const FVector From=P+FVector(0,0,40);return GetWorld()->LineTraceSingleByObjectType(H,From,From+FVector(0,0,560),FCollisionObjectQueryParams(ECC_WorldStatic))?H.ImpactPoint:From+FVector(0,0,420);}
void AGunFX::StepHazards(float D,const FVector& Eye){
 Fires().Step(this,D,Eye);
 // Where current is about to come down: a steady ring on the floor, a second one closing in on the middle, threads from above.
 for(int32 i=Omens.Num()-1;i>=0;i--){
  FOmen& O=Omens[i];O.Age+=D;if(O.Age>=O.Life){Omens.RemoveAtSwap(i);continue;}const float K=O.Age/O.Life;
  if(O.Radius<0){ // the Foreman's: a glowing ring that fills with small flames before all of it goes up
   const float R=-O.Radius;Glimmer(O.P+FVector(0,0,30),FLinearColor(1,.42f,.08f),400+2800*K*K,R*2.4f);
   if(Night::FireReady()){ // a ring of low flames that closes towards the middle, higher by the moment
    const int32 Mine=int32(O.P.X*7)^int32(O.P.Y*13)^int32(O.Life*1000);for(int32 k=0;k<14;k++){const float A=2*PI*k/14;Night::FireHold(this,this,(Mine&1023)*32+k,O.P+FVector(FMath::Cos(A)*R*.95f,FMath::Sin(A)*R*.95f,-5),15+16*K,0,k%3?Night::FlameRow:Night::FlameLow,R*.62f);}
    if((O.Next-=D)<=0){O.Next=.05f;const float A=Any(0,2*PI),Off=R*FMath::Sqrt(Any(0,.8f));Night::FireTongue(this,O.P+FVector(FMath::Cos(A)*Off,FMath::Sin(A)*Off,-5),Any(8,16)+34*K*K,Any(.25f,.4f));if(K>.4f)Night::FireSpark(this,O.P+FVector(FMath::Cos(A)*Off,FMath::Sin(A)*Off,6),FVector(0,0,Any(120,260)),Any(.3f,.7f));}
    continue;}
if((O.Next-=D)>0)continue;O.Next=.04f;if(FVector::DistSquared(Eye,O.P)>FMath::Square(4500.))continue;
   for(int32 k=0;k<16;k++){const float A=2*PI*k/16,B=2*PI*(k+1)/16;const FVector P=O.P+FVector(FMath::Cos(A),FMath::Sin(A),0)*R,Q=O.P+FVector(FMath::Cos(B),FMath::Sin(B),0)*R;FMote M;M.P=(P+Q)*.5;M.V=(Q-P).GetSafeNormal()*.01;M.Life=.055f;M.Size=1.6f;M.Grow=float((Q-P).Size())*.5f;M.Streak=true;M.C=FColor(255,150,46,255);Emit(Spark,M);}
   const float A=Any(0,2*PI),Off=R*FMath::Sqrt(Any(0,.9f));FMote M;M.P=O.P+FVector(FMath::Cos(A)*Off,FMath::Sin(A)*Off,6);M.V=FVector(0,0,Any(40,120));M.Life=Any(.15f,.28f);M.Size=Any(6,9)+16*K;M.Drag=1;M.Turn=Any(0,360);M.Seed=Any(0,1);M.C=FColor(255,uint8(Any(96,140)),26,255);Emit(Flame,M);continue;}
  Glimmer(O.P+FVector(0,0,30),FLinearColor(.35f,.68f,1),500+3600*K*K,O.Radius*2.2f);
  if((O.Next-=D)>0)continue;O.Next=.04f;const double Off=FVector::Dist(Eye,O.P);if(Off>(Omens.Num()>10?1900:4500))continue;const bool Few=Omens.Num()<=4;
  const auto Hoop=[&](float R,int32 N,float Wide,const FColor& C){for(int32 k=0;k<N;k++){const float A=2*PI*k/N,B=2*PI*(k+1)/N;const FVector P=O.P+FVector(FMath::Cos(A),FMath::Sin(A),0)*R,Q=O.P+FVector(FMath::Cos(B),FMath::Sin(B),0)*R;FMote M;M.P=(P+Q)*.5;M.V=(Q-P).GetSafeNormal()*.01;M.Life=.055f;M.Size=Wide;M.Grow=float((Q-P).Size())*.5f;M.Streak=true;M.C=C;Emit(Spark,M);}};
  Hoop(O.Radius,Few?20:14,1.5f,FColor(110,205,255,255));Hoop(FMath::Max(8.f,O.Radius*(1-K)),Few?14:8,1.f,FColor(215,245,255,230));
  if(FMath::FRand()<.25f+.7f*K){const float A=Any(0,2*PI),R=O.Radius*Any(0,.8f);const FVector P=O.P+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,0);Jolt(P,P+FVector(Any(-20,20),Any(-20,20),Any(50,60+170*K)));}
  if(FMath::FRand()<.5f*K)Jolt(O.Roof,FMath::Lerp(O.Roof,O.P,double(Any(.2f,.3f+.6f*K))));
 }
 for(int32 i=Arcs.Num()-1;i>=0;i--){
  FArc& Q=Arcs[i];const FVector Was=LobPoint(Q.From,Q.To,Q.Age/Q.Flight);Q.Age+=D;const FVector P=LobPoint(Q.From,Q.To,FMath::Min(1.f,Q.Age/Q.Flight));FHitResult H;
  if(Q.Age>=Q.Flight||GetWorld()->LineTraceSingleByObjectType(H,Was,P,FCollisionObjectQueryParams(ECC_WorldStatic))){Arcs.RemoveAtSwap(i);continue;}
  const FVector V=(P-Was)/FMath::Max(D,.001f);Glimmer(P,Q.Fire?FLinearColor(1,.42f,.08f):FLinearColor(.25f,1,.08f),1500,480);
  if(Q.Fire&&Night::FireReady()){const int32 Mine=(int32(Q.From.X*7)^int32(Q.To.Y*13)^int32(Q.To.X*3))&1023;for(int32 k=0;k<3;k++)Night::FireHold(this,&Fires(),Mine*32+k,P+FVector(0,0,k*5-8),k?34:46,1.6f);Night::FireSpark(this,P,V*.25+FMath::VRand()*50,Any(.3f,.8f));FMote S;S.P=P;S.V=V*.1;S.Life=Any(.5f,.9f);S.Size=5;S.Grow=24;S.Drag=2;S.Turn=Any(0,360);S.Seed=Any(0,1);S.C=FColor(26,24,23,90);Emit(Smoke,S);continue;}
  FMote M;M.P=P;M.V=V;M.Life=.03f;M.Size=Any(9,13);M.Turn=Any(0,360);M.Seed=Any(0,1);M.C=Q.Fire?FColor(255,140,40,255):FColor(110,255,40,255);Emit(Flame,M);
  for(int32 k=0;k<2;k++){FMote G;G.P=FMath::Lerp(Was,P,double(Any(0,1)))+FMath::VRand()*4;G.V=V*.2+FMath::VRand()*30;G.Life=Any(.3f,.6f);G.Size=Any(.7f,1.6f);G.Fall=600;G.C=Q.Fire?FColor(255,130,36,240):FColor(84,230,24,245);G.Streak=Q.Fire;if(Q.Fire)G.Size*=.4f;Emit(Q.Fire?Spark:Drop,G);}
  FMote S;S.P=P;S.V=V*.1;S.Life=Any(.4f,.7f);S.Size=5;S.Grow=18;S.Drag=2;S.Turn=Any(0,360);S.Seed=Any(0,1);S.C=Q.Fire?FColor(40,36,34,110):FColor(74,140,26,95);Emit(Smoke,S);
 }
 for(int32 i=Vats.Num()-1;i>=0;i--){
  FVat& V=Vats[i];V.Age+=D;
  if(V.Age>=7){if(MarkState.IsValidIndex(V.Mark))MarkState[V.Mark].Age=FMath::Max(MarkState[V.Mark].Age,79.5f);Vats.RemoveAt(i);continue;} // as long as the server's AcidStay
  const float K=FMath::Min(1.f,(7-V.Age)*.8f);Glimmer(V.P+FVector(0,0,45),V.Fire?FLinearColor(1,.42f,.08f):FLinearColor(.22f,1,.07f),(V.Fire?1300:420)*K*(V.Fire?Any(.75f,1.2f):Any(.92f,1.08f)),V.Radius*2.6f);
  if((V.Fume-=D)>0||FVector::DistSquared(V.P,Eye)>FMath::Square(4500.))continue;V.Fume=.13f;
  const float T=Any(0,2*PI),R=V.Radius*FMath::Sqrt(Any(0,.85f));const FVector P=V.P+FVector(FMath::Cos(T)*R,FMath::Sin(T)*R,4);
  if(V.Fire){ // flames all over the patch, a spark or two, thin black smoke
   V.Fume=.09f;for(int32 k=0;k<3;k++){const float U=Any(0,2*PI),O=V.Radius*FMath::Sqrt(Any(0,.8f));FMote M;M.P=V.P+FVector(FMath::Cos(U)*O,FMath::Sin(U)*O,Any(8,26));M.V=FVector(0,0,Any(50,150));M.Life=Any(.18f,.34f);M.Size=Any(14,30)*(.5f+.5f*K);M.Drag=1;M.Turn=Any(0,360);M.Seed=Any(0,1);M.C=FColor(255,uint8(Any(96,140)),26,255);Emit(Flame,M);}
   FMote E;E.P=P;E.V=FVector(Any(-40,40),Any(-40,40),Any(90,240));E.Life=Any(.4f,.9f);E.Size=Any(.25f,.5f);E.Drag=.8f;E.Fall=-40;E.Streak=true;E.C=FColor(255,140,40,230);Emit(Spark,E);
   if(FMath::FRand()<.35f){FMote S;S.P=P+FVector(0,0,40);S.V=FVector(0,0,Any(60,120));S.Life=Any(1.f,1.7f);S.Size=12;S.Grow=Any(40,70);S.Drag=.6f;S.Turn=Any(0,360);S.Seed=Any(0,1);S.C=FColor(32,29,27,uint8(90*K));Emit(Smoke,S);}
   continue;
  }
  FMote S;S.P=P;S.V=FVector(Any(-9,9),Any(-9,9),Any(24,56));S.Life=Any(1.f,1.8f);S.Size=Any(7,13);S.Grow=Any(26,46);S.Drag=.7f;S.Turn=Any(0,360);S.Spin=Any(-20,20);S.Seed=Any(0,1);S.C=FColor(80,150,30,uint8(70*K));Emit(Smoke,S);
  for(int32 k=0;k<2;k++){FMote G;G.P=P;G.V=FVector(Any(-20,20),Any(-20,20),Any(70,150));G.Life=Any(.2f,.4f);G.Size=Any(.6f,1.5f);G.Fall=800;G.C=FColor(96,235,30,235);Emit(Drop,G);}
 }
 for(int32 i=Glows.Num()-1;i>=0;i--){FGlow& G=Glows[i];G.Age+=D;if(G.Age>=G.Life){Glows.RemoveAtSwap(i);continue;}const float K=FMath::Square(1-G.Age/G.Life);Glimmer(G.P,G.C,G.Watts*K,G.Radius);}
 // Six lights at most, given to whatever is brightest for its distance.
 if(Asks.Num()>6)Asks.Sort([&](const FGlow& A,const FGlow& B){return A.Watts/(1e5+FVector::DistSquared(A.P,Eye))>B.Watts/(1e5+FVector::DistSquared(B.P,Eye));});
 const int32 Lit=FMath::Min(6,Asks.Num());
 while(Lamps.Num()<Lit){auto L=NewObject<UPointLightComponent>(this);L->SetupAttachment(GetRootComponent());L->SetCastShadows(false);L->SetSourceRadius(12);L->SetIntensity(0);L->RegisterComponent();Lamps.Add(L);}
 for(int32 i=0;i<Lamps.Num();i++){auto L=Lamps[i];if(i>=Lit){if(L->IsVisible())L->SetVisibility(false);continue;}
  const auto& G=Asks[i];L->SetWorldLocation(G.P);L->SetLightColor(G.C);L->SetIntensity(G.Watts);if(L->VolumetricScatteringIntensity!=G.Fog)L->SetVolumetricScatteringIntensity(G.Fog);if(!FMath::IsNearlyEqual(L->AttenuationRadius,G.Radius,G.Radius*.04f))L->SetAttenuationRadius(G.Radius);if(!L->IsVisible())L->SetVisibility(true);}
 Asks.Reset();
}
void AGunFX::Tick(float D){
 Super::Tick(D);D=FMath::Min(D,.05f);
 for(int32 i=0;i<2;i++)if(Glow[i]>0){Glow[i]-=D*17;if(Glow[i]<=0){Glow[i]=0;Lights[i]->SetVisibility(false);}else Lights[i]->SetIntensity(Power[i]*Glow[i]*Glow[i]);}
 auto PC=GetWorld()->GetFirstPlayerController();const FVector Eye=PC&&PC->PlayerCameraManager?PC->PlayerCameraManager->GetCameraLocation():FVector::ZeroVector;const FRotator Facing=PC&&PC->PlayerCameraManager?PC->PlayerCameraManager->GetCameraRotation():FRotator::ZeroRotator;
 Blasts().Step(this,D,Eye);StepHazards(D,Eye);Skins().Sort();Scars().Step(this,D,Eye,Facing.Vector());MarkTour(this,D);
 for(int32 K=0;K<Kinds;K++){
  for(int32 i=Motes[K].Num()-1;i>=0;i--){FMote& M=Motes[K][i];M.Age+=D;if(M.Age>=M.Life){Motes[K].RemoveAtSwap(i,EAllowShrinking::No);continue;}M.V*=FMath::Exp(-M.Drag*D);M.V.Z-=M.Fall*D;M.P+=M.V*D;M.Turn+=M.Spin*D;}
  DrawSheet(K,Eye,Facing);
 }
 for(int32 i=0;i<Cases.Num();i++){
  FCase& C=Cases[i];if(C.Age>14){if(CaseMeshes[i]->IsVisible())CaseMeshes[i]->SetVisibility(false);continue;}
  C.Age+=D;if(C.Rest)continue;
  C.V.Z-=980*D;const FVector Next=C.P+C.V*D;FHitResult H;
  if(GetWorld()->LineTraceSingleByObjectType(H,C.P,Next,FCollisionObjectQueryParams(ECC_WorldStatic))){
   if(C.Bounces++==0)At(C.Shell?Vary(TEXT("Shell"),2):Vary(TEXT("Case"),4),H.ImpactPoint,C.Shell?.55f:.42f,Any(.94f,1.08f),0);
   C.P=H.ImpactPoint+H.ImpactNormal*.6;C.V=(C.V-1.42*(C.V|H.ImpactNormal)*H.ImpactNormal)*.52f;C.Spin*=.55f;
   if(C.V.Size()<48||C.Bounces>5){C.Rest=true;C.R=FRotator(90,C.R.Yaw,Any(0,360));}
  }else C.P=Next;
  if(!C.Rest)C.R+=FRotator(C.Spin.X,C.Spin.Y,C.Spin.Z)*D;
  if(C.P.Z<-900)C.Age=99;
  CaseMeshes[i]->SetWorldLocationAndRotation(C.P,C.R);
 }
 for(int32 i=0;i<Marks.Num();i++)if(Marks[i]->IsVisible()){
  FMark& M=MarkState[i];M.Age+=D;
  if(M.Grow>0&&M.Age<M.Grow+D*2){const float S=M.Size*FMath::Lerp(.25f,1.f,FMath::Sqrt(FMath::Min(1.f,M.Age/M.Grow)));Marks[i]->SetWorldScale3D(FVector(1,S,S));}
  if(M.Age>75){const float Fade=1-(M.Age-75)/6;if(Fade<=0)Marks[i]->SetVisibility(false);else if(auto Mat=Cast<UMaterialInstanceDynamic>(Marks[i]->GetDecalMaterial()))Mat->SetScalarParameterValue(TEXT("Fade"),Fade);}
 }
}
