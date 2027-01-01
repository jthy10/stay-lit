// The night train of Transit: three cars that really drive. Included by Ward.cpp.
//
// Where the cars are follows from the part of the journey and the server's clock alone, so every machine agrees
// without sending positions. Between two towns the train stands still in a tunnel of its own, far from any map,
// and the tunnel runs past the windows; it is moved there and back in one step while the lamps are out.
namespace Night {
static constexpr float LineLead=9; // from the first horn, far off, until it is in sight
static constexpr float CarPitch_=1580,TrainHalf=2330,Haul=100,Module=1200;      // Pull: 1 m/s2, a tired old subway train
static constexpr int32 Modules=16;
static const FVector Nowhere(0,60000,-760);                                     // the tunnel between the towns
static USoundBase* LineSound(const FString& Name){return LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/Transit/Audio/%s.%s"),*Name,*Name),nullptr,LOAD_NoWarn);}
static FTransform StopFrame(int32 District){const auto& S=StopOf(District);return FTransform(FRotator(0,S.Yaw,0),S.At);}
// How far from the stop the whole train is out of sight beyond the portal on that side.
static float HideAt(int32 District,int32 End){const auto& S=StopOf(District);return (End>0?S.Ahead:S.Back)+TrainHalf+700;}
static float HaulTime(int32 District,int32 End){return FMath::Sqrt(2*HideAt(District,End)/Haul);}
struct FTrainPlace {FTransform Frame;double X=0;float Speed=0;int32 Key=0;}; // Speed along the frame's X
struct FTrainLook {
 bool Built=false,Dressed=false;int32 Key=-99,Stubs=-1,Gates=-1;double Dist=0,Clack=0;float Was=-1,Roll=0,Power=1,Gate=0,Door=0,Rate=0,Fade=0,Next=3,Dip=0;int32 WasRun=-1,Fetched=-1;
 TArray<TWeakObjectPtr<UPointLightComponent>> Lamps,Passing;TArray<float> Full;TArray<TWeakObjectPtr<USceneComponent>> Glows;TArray<TWeakObjectPtr<USpotLightComponent>> Beams;
 struct FLeaf {TWeakObjectPtr<USceneComponent> C;FVector Home;int32 Side,Way;};TArray<FLeaf> Leaves;
 TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> Bore;TWeakObjectPtr<USceneComponent> Run;TWeakObjectPtr<USceneComponent> Shutter[2];
 TArray<TWeakObjectPtr<UStaticMeshComponent>> Floor[3];TArray<TWeakObjectPtr<UPointLightComponent>> Spill;float Still[3]={},Seen=0;bool Shut[3]={}; // Still: 1 where the viewer stands, that car does not rock. Shut: this car's floor is closed to lamps outside
 TWeakObjectPtr<UAudioComponent> Idle,In,Out,Motor,Voice;FString Queued;float Volume=1,Waited=0,Hush=0,VoiceLeft=0,Cars[3]={1,1,1};bool Lost[3]={};int32 Weak=0;TMap<TWeakObjectPtr<ARunner>,float> Astray;TSet<TWeakObjectPtr<ARunner>> Known;
};
// ---- how it looks ----------------------------------------------------------------------------
// -TrainFloor=0 shows the floor as it was: 1 its own surface, 2 no lamps from outside on it, 4 no rocking under the viewer.
static int32 FloorBits(){static int32 B=-1;if(B<0){B=7;FParse::Value(FCommandLine::Get(),TEXT("TrainFloor="),B);}return B;}
struct FNightCar:FMetroTunnels {
 TMap<int32,FBatch> Loose;UMaterialInstanceDynamic* Lino[4]={};
 // The building materials lay their wear, wet and scratches down by world position, so on a floor that drives they slide along under your feet,
 // and their wet patches mirror every lamp that passes. What is walked on in a car gets a dull surface that knows only its own coordinates.
 UMaterialInterface* Worn_(ATrain* T,int i){
  if(Lino[i])return Lino[i];auto Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Guns/View/M_Shell.M_Shell"),nullptr,LOAD_NoWarn);if(!Base)return nullptr;
  auto M=UMaterialInstanceDynamic::Create(Base,T);T->Kept.Add(M);Lino[i]=M;
  static const TCHAR* const Slot[]={TEXT("Color"),TEXT("Normal"),TEXT("Rough")},* const End[]={TEXT("C"),TEXT("N"),TEXT("M")};
  for(int k=0;k<3;k++)if(auto Q=LoadObject<UTexture>(nullptr,*FString::Printf(TEXT("/Game/Night/Render/T_%s_%s.T_%s_%s"),i==3?TEXT("painted"):TEXT("concrete"),End[k],i==3?TEXT("painted"):TEXT("concrete"),End[k]),nullptr,LOAD_NoWarn))M->SetTextureParameterValue(Slot[k],Q);
  static const float Tone[]={.235f,1,1,.30f},Gloss[]={1.02f,1.02f,1.02f,1.6f};M->SetScalarParameterValue(TEXT("Tone"),Tone[i]);M->SetScalarParameterValue(TEXT("Gloss"),Gloss[i]); // never under .63: rougher than any quality level traces reflections for
  if(i==1||i==2){ // painted lines and the yellow strip at the doors: flat paint, scuffed
   constexpr int32 N=64;auto Q=UTexture2D::CreateTransient(N,N,PF_B8G8R8A8);if(!Q)return M;const FLinearColor C=i==1?FLinearColor(.15f,.143f,.13f):FLinearColor(.29f,.215f,.062f);
   if(auto Px=static_cast<FColor*>(Q->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE)))for(int32 k=0;k<N*N;k++){const float X=k%N,Y=k/N,W=FMath::PerlinNoise2D(FVector2D(X/8,Y/8))*.5f+FMath::PerlinNoise2D(FVector2D(X/3+40,Y/3))*.35f;Px[k]=(C*FMath::Clamp(.86f+1.1f*W,.3f,1.1f)).ToFColor(true);}
   Q->GetPlatformData()->Mips[0].BulkData.Unlock();Q->SRGB=true;Q->UpdateResource();T->Kept.Add(Q);M->SetTextureParameterValue(TEXT("Color"),Q);
  }
  return M;
 }
 // Takes the faces that are walked on out of what was drawn and hangs them as meshes of their own.
 void Floor_(ATrain* T,int Which){
  if(!(FloorBits()&1)||!Worn_(T,0))return;FBatch Out[4];
  for(int Key:{int(TConcrete),int(TPlaster),int(TMetal)}){auto G=Loose.Find(Key);if(!G)continue;TArray<int32> Rest;
   for(int32 k=0;k+2<G->I.Num();k+=3){const int32 V[3]={G->I[k],G->I[k+1],G->I[k+2]};FVector Mid=(G->P[V[0]]+G->P[V[1]]+G->P[V[2]])/3;bool Up=true;for(int32 v:V)Up&=G->N[v].Z>.9&&G->P[v].Z>.1&&G->P[v].Z<2.7;
    const double Y=FMath::Abs(Mid.Y);const int i=!Up?-1:Key==TConcrete?0:Key==TPlaster?(FMath::Abs(Y-36)<1.3?1:Y>131&&Y<141?2:-1):Y>138||FMath::Abs(Mid.X)>FMetroTrain::HalfL-2?3:-1;
    if(i<0){Rest.Append({V[0],V[1],V[2]});continue;}
    auto& O=Out[i];for(int32 v:V){O.I.Add(O.P.Num());O.P.Add(G->P[v]);O.N.Add(G->N[v]);O.UV.Add(G->UV[v]);O.C.Add(G->C[v]);}}
   G->I=MoveTemp(Rest);}
  for(int i=0;i<4;i++)if(Out[i].I.Num()){auto Look=Worn_(T,i);auto Mesh=Bake(T,Out[i],Look);T->Kept.Add(Mesh);auto C=Part<UStaticMeshComponent>(Root);C->SetStaticMesh(Mesh);C->SetMaterial(0,Look);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->bAffectDistanceFieldLighting=false;T->Look->Floor[Which].Add(C);}
 }
 void Start(AField* S,USceneComponent* To){Field=S;Root=To;Air=nullptr;F=FTransform::Identity;Loose.Reset();Into=&Loose;}
 // Everything drawn since Start becomes one mesh for each surface. The lit surfaces are handed back, to be switched.
 void Hang(ATrain* T,TArray<TWeakObjectPtr<USceneComponent>>* Glow){
  Into=nullptr;for(auto& P:Loose){if(P.Value.I.IsEmpty())continue;auto Look=Paint(P.Key);if(!Look)Look=Night::Finish(Layer(P.Key));auto Mesh=Bake(T,P.Value,Look);T->Kept.Add(Mesh);
   auto C=Part<UStaticMeshComponent>(Root);C->SetStaticMesh(Mesh);C->SetMaterial(0,Look);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);const bool Thin=P.Key==TGlow||P.Key==TLit||P.Key==TGlass||P.Key==TGrime;C->SetCastShadow(!Thin);if(P.Key==TGrime)C->SetTranslucentSortPriority(1);C->bAffectDistanceFieldLighting=false;
   if(Glow&&(P.Key==TGlow||P.Key==TLit))Glow->Add(C);}
  Loose.Reset();
 }
 void Frame(float X){
  const FColor St=Mix(Bare_,.92f);for(int e:{-1,1})Box(TMetal,FVector(X+e*(DoorHalf+1),5,100),FVector(3,13,200),Mix(St,.7f),100);
  Box(TSteel,FVector(X,2.5f,212),FVector(DoorHalf*2,5,26),St,140,FRotator::ZeroRotator,8);Box(TMetal,FVector(X,8,212),FVector(DoorHalf*2,6,26),Mix(Cream_,.86f),160);Box(TMetal,FVector(X,5,199),FVector(DoorHalf*2,12,3),Mix(St,.6f),100);
  Box(TMetal,FVector(X,-1,-1.6f),FVector(DoorHalf*2,32,5),Mix(St,.75f),60);for(int i=0;i<5;i++)Box(TMetal,FVector(X,-12+i*5,1.2f),FVector(DoorHalf*2-6,1.6f,.8f),Mix(St,.5f),60);Box(TPlaster,FVector(X,19,.4f),FVector(DoorHalf*2,7,.8f),Shade(Tactile,.75f,.95f),90);
  FTurn T(*this,FVector(X,11.4f,213),180);Strip();
 }
 // The line above every door: four stops, in the story five, and nothing else running.
 void Strip(){
  Box(TPlaster,FVector(0,-.6f,0),FVector(130,1,20),FColor(196,192,176),80);Box(TPlaster,FVector(0,-1.3f,-2),FVector(108,.6f,3),Oxblood,60);
  static const TCHAR* const N[]={TEXT("ROCKLEDGE"),TEXT("HARROW ST"),TEXT("PINEWOOD"),TEXT("SKYBREAK"),TEXT("MERIDIAN")};const int Calls=Field->Chapter>=0||FParse::Param(FCommandLine::Get(),TEXT("StorySets"))?5:4;
  for(int i=0;i<Calls;i++){const float X=-52+i*104.1f/(Calls-1);Tube(TPlaster,FVector(X,-1.4f,-2),FVector(X,-2.2f,-2),3.6f,3.6f,12,FColor(20,20,20));Tube(TPlaster,FVector(X,-2.2f,-2),FVector(X,-2.5f,-2),2.2f,2.2f,12,FColor(230,226,208));Words(FVector(X,-2.4f,5),N[i],Calls>4?3.7f:4.2f,FColor(30,30,30),0,SFresh);}
  if(R.FRand()<.5f)Grime(GStreak,R.FRandRange(-30,30),0,60,20,Streak,2.7f);
 }
 void Body(int i){
  FTurn Half(*this,FVector::ZeroVector,i==2?180:0);FOwn Own(*this,FVector(900+i*37,0,40));const int K=i==1?CCommuter:CCab;
  Inside(CCommuter);FMetroTrain::Roof(CCommuter);
  for(int S:{-1,1}){FTurn T(*this,FVector(0,S*HalfW,0),S<0?0:180);
   for(int g=0;g<4;g++){static const float A[]={-HalfL,-430,70,570},B[]={-570,-70,430,HalfL};Skin(A[g],B[g],CCab,Seated(K,S,S<0?g:3-g));}
   for(float X:{-500.f,0.f,500.f})Frame(X);
   for(float X:{-660.f,660.f}){Box(TMetal,FVector(X,-1.2f,201),FVector(46,2,17),FColor(20,22,24),90);Words(FVector(X,-2.6f,201),FString::Printf(TEXT("706%d"),i+1),14,FColor(222,216,196),0,SFresh);}
   Box(TDark,FVector(250,-3,202),FVector(118,6,22),FColor(12,12,12),90);Words(FVector(250,-6.6f,202),TEXT("NIGHT LINE"),14,FColor(255,184,90),0,SLit);
   if(i!=1||S>0){static const int Tag[]={AStayLit,ANoExit,AHelp};Grime(GArt+Tag[i],S>0?-240:-660,30,150,100,i==1?FColor(190,176,60):FColor(170,52,40),3.6f);}}
  EndWall(1,CCommuter);if(K==CCab){EndWall(-1,CCommuter,-60);Booth();Nose();}else EndWall(-1,CCommuter);
  Bogie(540);Bogie(-540);for(float X:{-230.f,20.f,250.f})for(int s:{-1,1}){Box(TRust,FVector(X,s*96,-52),FVector(150,70,56),FColor(58,52,46),160);for(int k=0;k<6;k++)Box(TDark,FVector(X-56+k*22,s*131.6f,-52),FVector(10,1,40),FColor(20,19,18),60);}
  for(int s:{-1,1})Tube(TRust,FVector(-700,s*40,-34),FVector(700,s*40,-34),5,5,8,FColor(70,58,48),false);
  if(i!=2)Bellows(HalfL+Gang*.5f); // car 0 and 1, towards +X
 }
 // The front, with its door shut and its lamps on.
 void Nose(){
  FTurn T(*this,FVector(-HalfL,0,0),-90);const float D=60;Box(TDark,FVector(-85,-2,150),FVector(136,3,142),Mask,150);Box(TDark,FVector(146,-2,150),FVector(16,3,142),Mask,150);Box(TDark,FVector(D,-2,215),FVector(154,3,22),Mask,150);
  Box(TMetal,FVector(D,-1,100),FVector(150,5,200),Mix(Bare_,.85f),130);Box(TGlass,FVector(D,-3.8f,142),FVector(62,2,76),FColor(40,48,46));for(int e:{-1,1})Tube(TMetal,FVector(D+e*82,-6,70),FVector(D+e*82,-6,160),1.7f,1.7f,6,Mustard,false);
  Box(TGlass,FVector(-82,-3.6f,142),FVector(116,2,78),FColor(52,62,60));for(int e:{-1,1}){Box(TDark,FVector(-82,-4.4f,142+e*40),FVector(124,3,5),FColor(18,18,18),90);Box(TDark,FVector(-82+e*60,-4.4f,142),FVector(5,3,84),FColor(18,18,18),90);}
  for(float X:{-128.f,-42.f,146.f}){Tube(TMetal,FVector(X,-1,44),FVector(X,-8,44),13,12,18,Mix(Bare_,.8f));Tube(TGlow,FVector(X,-8,44),FVector(X,-9.4f,44),9.6f,9,18,FColor(255,232,186));}for(float X:{-128.f,146.f})Tube(TGlow,FVector(X,-2,196),FVector(X,-6,196),5,4,12,Alarm);
  Box(TDark,FVector(-82,-5,206),FVector(120,8,26),FColor(14,14,14),90);Words(FVector(-82,-9.4f,206),TEXT("NIGHT LINE"),18,FColor(255,196,110),0,SLit);
  for(float Z:{70.f}){Box(TMetal,FVector(-82,-4,Z),FVector(52,2,18),FColor(20,22,24),90);Words(FVector(-82,-5.4f,Z),TEXT("7061"),15,FColor(220,214,196),0,SFresh);}
  Box(TMetal,FVector(0,-1,20),FVector(300,3,40),Shade(Oxblood),150);Box(TMetal,FVector(0,-1.5f,42),FVector(300,3,5),Mix(Mustard,.85f),150);for(int i=0;i<4;i++)Box(TRust,FVector(0,-8,-14+i*7),FVector(280,16,3.5f),FColor(72,66,60),120);Box(TRust,FVector(0,-14,-46),FVector(30,46,26),FColor(80,66,54),120);
  Grime(GStreak,-85,120,140,190,Streak,4.8f);Grime(GRust,60,40,150,100,Rusty,4.9f);Grime(GDirt,0,20,290,80,FColor(40,34,28),4.6f);
 }
 void Leaf(){ // half a door, hinge side at -X, seen from both faces
  const FColor St=Mix(Bare_,.95f);Box(TMetal,FVector(0,0,18),FVector(69,4,36),St,120);Box(TMetal,FVector(0,0,58),FVector(69,4,48),St,120);Box(TMetal,FVector(0,0,187),FVector(69,4,24),St,120);for(int e:{-1,1})Box(TMetal,FVector(e*28,0,129),FVector(13,4,96),St,120);
  // The glass is long gone: only teeth of it are left in the frame.
  {const FColor G(74,86,82);const float Q[5][4]={{-22,83,9,15},{-9,83,7,8},{8,83,13,20},{22,175,-12,-17},{-22,175,8,-26}};for(auto& q:Q)for(int s:{0,1}){const FVector A(q[0],0,q[1]),B(q[0]+q[2],0,q[1]),T(q[0]+q[2]*.3f,0,q[1]+q[3]);if(s)Quad(TGlass,B,A,T,T,G);else Quad(TGlass,A,B,T,T,G);}}
  for(int e:{-1,1})Box(TDark,FVector(e*34.5f,0,99),FVector(2.4f,6,198),FColor(16,16,16),100);for(int s:{-1,1})Box(TMetal,FVector(0,s*2.6f,70),FVector(60,1,12),Shade(Oxblood),120);
 }
 // Twelve metres of running tunnel, its near end at x 0. Bed at -120. The pattern repeats every two modules.
 void Bore_(int V){
  const float L=Module,H=450,Z=Bed;const FColor W(104,98,90),C(88,84,78);FOwn Own(*this,FVector(1300+V*50,7,9));
  for(int s:{-1,1}){FTurn T(*this,FVector(L*.5f,s*222,Z),s<0?180:0);
   for(int k=0;k<4;k++)Quad(TConcrete,FVector(-L*.5f+k*300,0,0),FVector(-L*.5f+(k+1)*300,0,0),FVector(-L*.5f+(k+1)*300,0,H),FVector(-L*.5f+k*300,0,H),Shade(W,.8f,1.02f),300);Lining(FVector::ZeroVector,0,L,H,V==1);}
  Quad(TConcrete,FVector(0,222,Z+H),FVector(L,222,Z+H),FVector(L,-222,Z+H),FVector(0,-222,Z+H),C,300);Quad(TBallast,FVector(0,-222,Z),FVector(L,-222,Z),FVector(L,222,Z),FVector(0,222,Z),FColor(108,100,92),260);
  for(int k=0;k<3;k++){const float X=200+k*400;Box(TConcrete,FVector(X,0,Z+H-14),FVector(44,444,28),Shade(C),300);for(int e:{-1,1})Box(TConcrete,FVector(X,e*208,Z+H-44),FVector(44,40,60),Shade(C),300,FRotator(0,0,e*-34));if(R.FRand()<.6f)Grime(GSoot,0,0,1,1,FColor(0,0,0),500);}
  Track({{0,0},{L,0}},1,.02f);
  // One lamp to a module, on alternating sides; the light itself is one of the few that follow the train.
  {const float s=V?1:-1;Box(TMetal,FVector(600,s*212,150),FVector(40,14,26),Iron,120);Box(TGlow,FVector(600,s*203,150),FVector(30,5,14),V?FColor(255,190,110):FColor(214,232,220));Tube(TMetal,FVector(600,s*214,163),FVector(600,s*214,250),1.5f,1.5f,5,Iron,false);}
  if(V){FTurn T(*this,FVector(960,222,Z),0);Board(FVector(0,-4,170),TEXT("NO ENTRY  LIVE RAIL"),13,FColor(230,220,190),FColor(120,30,24),TMetal);}
 }
 void Shut_(){ // the roller gate in a portal: slats, frame bottom, warning
  for(int k=0;k<18;k++)Box(TMetal,FVector(0,0,12+k*25),FVector(6,420,23.5f),Shade(FColor(104,102,92),.8f),150);Box(TMetal,FVector(0,0,6),FVector(12,420,12),Mix(Mustard,.8f),90);for(int s:{-1,1}){FTurn T(*this,FVector(s*3.4f,0,0),s<0?-90:90);Grime(GRust,40,160,260,220,Rusty,.8f);Grime(GStreak,-60,300,320,240,Streak,1.1f);Words(FVector(0,-1.6f,215),TEXT("NO ENTRY"),46,FColor(196,60,40),0,SPaint);Words(FVector(0,-1.6f,168),TEXT("TRAINS RUN WITHOUT WARNING"),17,FColor(200,190,160),0,SPaint);}
 }
};
}
// ---- the machine -----------------------------------------------------------------------------
ATrain::ATrain(){
 PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.TickGroup=TG_PrePhysics;bReplicates=true;bAlwaysRelevant=true;SetReplicatingMovement(false);SetNetUpdateFrequency(20);
 Base=CreateDefaultSubobject<USceneComponent>(TEXT("Line"));SetRootComponent(Base);int32 N=0;
 using C=FMetroTrain;const float HL=C::HalfL,HW=C::HalfW,Dh=C::DoorHalf,G=C::Gang;
 for(int32 i=0;i<Cars;i++){
  auto Q=CreateDefaultSubobject<USceneComponent>(*FString::Printf(TEXT("Car%d"),i));Q->SetupAttachment(Base);Car.Add(Q);auto V=CreateDefaultSubobject<USceneComponent>(*FString::Printf(TEXT("Shell%d"),i));V->SetupAttachment(Q);Shell.Add(V);
  const float Turn=i==2?-1.f:1.f; // the last car is the first one turned round
  const auto Block=[&](FVector P,FVector S,bool Gate=false){
   auto B=CreateDefaultSubobject<UBoxComponent>(*FString::Printf(TEXT("%s%d"),Gate?TEXT("Door"):TEXT("Hard"),N++));B->SetupAttachment(Q);B->SetRelativeLocation(P*FVector(Turn,Turn,1));B->SetBoxExtent(S*.5,false);B->SetCollisionProfileName(TEXT("BlockAll"));B->SetGenerateOverlapEvents(false);B->SetCanEverAffectNavigation(false);B->ComponentTags.Add(TEXT("Metal"));(Gate?Doors:Hard).Add(B);};
  Block(FVector(0,0,-10),FVector(C::CarL,C::CarW,20));Block(FVector(0,0,-70),FVector(C::CarL-10,C::CarW-10,100));Block(FVector(0,0,240),FVector(C::CarL,C::CarW,30));
  if(i<2){const float X=Turn*(HL+G*.5f);Block(FVector(X,0,-10),FVector(G+4,150,20));for(int s:{-1,1})Block(FVector(X,s*115,112.5f),FVector(G+4,80,225));Block(FVector(X,0,226),FVector(G+4,150,40));}
  for(int S:{-1,1}){const auto Wall=[&](float A,float B){const float M=(A+B)*.5f;Block(FVector(M,S*(HW-5),44),FVector(B-A,10,88));Block(FVector(M,S*(HW-5),134),FVector(B-A,10,92));Hard.Last()->ComponentTags.Add(TEXT("Thin"));Block(FVector(M,S*(HW-5),202.5f),FVector(B-A,10,45));}; // bullets go through the band of windows
   Wall(-HL,-500-Dh);Wall(-500+Dh,-Dh);Wall(Dh,500-Dh);Wall(500+Dh,HL);
   for(float X:{-500.f,0.f,500.f}){Block(FVector(X,S*(HW-5),212.5f),FVector(Dh*2,10,25));Block(FVector(X,S*(HW-5),100),FVector(Dh*2,10,200),true);Doors.Last()->ComponentTags.Add(TEXT("Thin"));}
   for(int g=0;g<4;g++)if(C::Seated(i==1?C::CCommuter:C::CCab,S,g)){const float X0=g==0?-736:g==1?-410:g==2?90:596,X1=g==0?-596:g==1?-90:g==2?410:736;Block(FVector((X0+X1)*.5f,S*121,23),FVector(X1-X0,48,46));}}
  for(int E:{-1,1}){const bool Front=i!=1&&E<0;if(Front){Block(FVector(E*(HL-5),0,112.5f),FVector(10,C::CarW,225));continue;}for(int s:{-1,1})Block(FVector(E*(HL-5),s*115,112.5f),FVector(10,80,225));Block(FVector(E*(HL-5),0,215),FVector(10,150,20));}
  if(i!=1)Block(FVector(-672,84,112.5f),FVector(140,122,225));
 }
 for(int32 e=0;e<2;e++){auto B=CreateDefaultSubobject<UBoxComponent>(*FString::Printf(TEXT("Gate%d"),e));B->SetupAttachment(Base);B->SetBoxExtent(FVector(20,230,240),false);B->SetCollisionProfileName(TEXT("BlockAll"));B->SetGenerateOverlapEvents(false);B->SetCanEverAffectNavigation(false);B->ComponentTags.Add(TEXT("Metal"));Doors.Add(B);} // the last two
}
void ATrain::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps)const{Super::GetLifetimeReplicatedProps(OutLifetimeProps);DOREPLIFETIME(ATrain,Run);DOREPLIFETIME(ATrain,Since);DOREPLIFETIME(ATrain,From);DOREPLIFETIME(ATrain,To);DOREPLIFETIME(ATrain,Way);DOREPLIFETIME(ATrain,Trips);DOREPLIFETIME(ATrain,Aboard);DOREPLIFETIME(ATrain,Wait);}
void ATrain::BeginPlay(){
 Super::BeginPlay();Look=MakeShared<FTrainLook>();if(!Echoed()||Hosting()||!FApp::CanEverRender())return;
 for(auto Q:Car){TArray<FTransform> At;for(auto B:Hard)if(B&&B->GetAttachParent()==Q&&!B->ComponentHasTag(TEXT("Thin")))At.Add(FTransform(FQuat::Identity,B->GetRelativeLocation(),B->GetUnscaledBoxExtent()/50));EchoBoxes(this,Q,At);} // see Echoes.inl
}
void ATrain::EndPlay(const EEndPlayReason::Type Why){if(Look)for(auto A:{Look->Idle,Look->In,Look->Out,Look->Motor})if(A.IsValid())A->Stop();Super::EndPlay(Why);}
void ATrain::OnRun(){}
double ATrain::Clock()const{return Late;}
float ATrain::Age()const{return Run?float(FMath::Max(0.,Late-Since)):0;}
bool ATrain::Inside(const FVector& P,float Spare)const{
 if(!Run)return false;const FVector Q=Car[1]->GetComponentTransform().InverseTransformPosition(P);return FMath::Abs(Q.X)<CarPitch_+FMetroTrain::HalfL+Spare&&FMath::Abs(Q.Y)<FMetroTrain::HalfW+4+Spare&&Q.Z>-10-Spare&&Q.Z<228+Spare;
}
void ATrain::Go(ERun Next_){
 if(!HasAuthority())return;const auto S=GetWorld()->GetGameState<AField>();
 if(Next_==ERun::Leaving){To=uint8(S&&S->InStory()?Story::MapOf(FMath::Min(S->Chapter+1,Story::Chapters-1)):LineOrder[LineNext(From,S?S->Towns:0)]);Way=int8(LineWay(From,To));} // the story does not stop at every station
 if(Next_==ERun::Tunnel)Wait=34;if(Next_==ERun::Away)Riders.Reset();
 Run=uint8(Next_);Since=Late=GetWorld()->GetTimeSeconds();ForceNetUpdate();UE_LOG(LogTemp,Display,TEXT("TRAIN part %d at %.1f, from %d to %d way %d, %d aboard, district %d"),Run,Since,From,To,Way,Riders.Num(),S?S->District:-1);
}
void ATrain::Call(int32 AtStop,int32 Next,int8 Way_){From=To=uint8(AtStop);Way=Way_;Riders.Reset();Go(ERun::Coming);}
// Where it is at a moment. An empty train waits three seconds behind the gate while that opens.
static FTrainPlace TrainPlace(const ATrain* T){
 FTrainPlace P;const float A=T->Age();const int32 W=T->Way>0?1:-1;P.Key=T->Run==5?100:T->From;P.Frame=StopFrame(T->From);
 switch(T->Part()){
 case ERun::Coming:{const int32 At=T->To;P.Key=At;P.Frame=StopFrame(At);const float Full=HaulTime(At,-W),Left=FMath::Clamp(Full-FMath::Max(0.f,A-(T->From==T->To?LineLead:0.f)),0.f,Full);P.X=-W*.5*Haul*Left*Left;P.Speed=W*Haul*Left;break;}
 case ERun::Leaving:{const float On=FMath::Clamp(A-1.f,0.f,HaulTime(T->From,W));P.X=W*.5*Haul*On*On;P.Speed=W*Haul*On;break;}
 case ERun::Tunnel:P.Frame=FTransform(FRotator(0,StopOf(T->From).Yaw,0),Nowhere);break;
 default:break;}
 return P;
}
void ATrain::Tick(float D){
 Super::Tick(D);const auto W=GetWorld();auto S=W->GetGameState<AField>();if(!S||!Look)return;auto& L=*Look;
 // The server's clock arrives in jumps; run towards it a little faster or slower instead of jumping along.
 if(HasAuthority())Late=W->GetTimeSeconds();else{const double Now=S->GetServerWorldTimeSeconds();Late+=D;const double Off=Now-Late;if(!Synced||FMath::Abs(Off)>.7){Late=Now;Synced=true;}else Late+=FMath::Clamp(Off,-double(D)*.08,double(D)*.08);}
 for(TActorIterator<ARunner> R(W);R;++R)if(!L.Known.Contains(*R)){L.Known.Add(*R);auto M=R->GetCharacterMovement();M->bFastAttachedMove=true;M->bImpartBaseVelocityX=M->bImpartBaseVelocityY=M->bImpartBaseVelocityZ=false;M->PrimaryComponentTick.AddPrerequisite(this,PrimaryActorTick);}
 const float A=Age();const FTrainPlace P=TrainPlace(this);const bool There=Run!=0;const auto Mine=[&](ARunner* R){return HasAuthority()||R->Ours();};
 // ---- doors, gates and what they stop
 const int32 Here=Run==5||!Run?0:Run==1?To:From;const auto& Stop=StopOf(Here?Here:S->District>2?S->District:4);
 const float Want=Run==2&&A>.7f?1:Run==3?FMath::Clamp(1-(A-1.f)/1.1f,0.f,1.f):0;L.Door=Run==3?Want:FMath::FInterpConstantTo(L.Door,Want,D,.95f);
 for(int32 i=0;i<Doors.Num();i++){auto B=Doors[i].Get();bool Solid_;
  if(i>=Doors.Num()-2){const int32 e=i-(Doors.Num()-2);const float At=e?Stop.Ahead:Stop.Back;const bool Mouth=At>0&&S->District>2;Solid_=Mouth&&!(Run==1||Run==4||Run==5);if(Mouth){const FTransform G=StopFrame(S->District>2?S->District:4);const FVector Q=G.TransformPosition(FVector(e?At:-At,0,105));if(!Q.Equals(B->GetComponentLocation(),1))B->SetWorldLocationAndRotation(Q,G.GetRotation());}}
  else{const bool Ours=FMath::Sign(B->GetRelativeLocation().Y)==Stop.Side;Solid_=There&&!(Ours&&L.Door>.35f);
   if(Solid_&&B->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&Run==3)for(TActorIterator<ARunner> R(W);R;++R)if(Mine(*R)){ // whoever stands in the doorway is pulled in
    const FTransform Q=B->GetAttachParent()->GetComponentTransform();FVector V=Q.InverseTransformPosition(R->GetActorLocation());const FVector H=B->GetRelativeLocation();if(FMath::Abs(V.X-H.X)<104&&FMath::Abs(V.Y-H.Y)<44&&V.Z>0&&V.Z<240){V.Y=FMath::Sign(H.Y)*104;R->SetActorLocation(Q.TransformPosition(V),false,nullptr,ETeleportType::TeleportPhysics);}}}
  const auto Mode=Solid_?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision;if(B->GetCollisionEnabled()!=Mode)B->SetCollisionEnabled(Mode);}
 // ---- the cars
 const bool Jump=There&&L.Key!=P.Key&&L.Key!=-99,First=There&&L.Key==-99;const FTransform Old=Car[1]->GetComponentTransform(),New=FTransform(FVector(P.X,0,0))*P.Frame;
 if(!There){if(L.Key!=-99||!L.Built){L.Key=-99;for(auto B:Hard)B->SetCollisionEnabled(ECollisionEnabled::NoCollision);for(auto C:Car)C->SetWorldLocation(FVector(0,90000,-3000));}}
 else{
  if(First)for(auto B:Hard)B->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
  const bool Moved=First||Jump||!Old.Equals(New,.001f);
  if(Moved){
   struct FCarry {ARunner* R;FVector P;bool Loose;};TArray<FCarry> Carry;
   if(!First)for(TActorIterator<ARunner> R(W);R;++R)if(Mine(*R)&&Inside(R->GetActorLocation(),30)){const UObject* Under=R->GetMovementBaseObject();Carry.Add({*R,Old.InverseTransformPosition(R->GetActorLocation()),!Under||!Under->IsIn(this)});}
   for(int32 i=0;i<Cars;i++)Car[i]->SetWorldTransform(FTransform(FVector((i-1)*CarPitch_,0,0))*New,false,nullptr,Jump||First?ETeleportType::TeleportPhysics:ETeleportType::None);
   const float Turn=FRotator::NormalizeAxis(New.Rotator().Yaw-Old.Rotator().Yaw);
   for(auto& C:Carry){auto M=Cast<URunnerMove>(C.R->GetCharacterMovement());
    if(Jump){C.R->SetActorLocation(New.TransformPosition(C.P),false,nullptr,ETeleportType::TeleportPhysics);M->Velocity=FRotator(0,Turn,0).RotateVector(M->Velocity);
     if(FMath::Abs(Turn)>.1f){FRotator Q=C.R->GetActorRotation();Q.Yaw+=Turn;C.R->SetActorRotation(Q);if(auto PC=C.R->GetController();PC&&C.R->Ours()){FRotator V=PC->GetControlRotation();V.Yaw+=Turn;PC->SetControlRotation(V);}}
     M->MaybeSaveBaseLocation();}
    else if(C.Loose)C.R->SetActorLocation(New.TransformPosition(C.P),false,nullptr,ETeleportType::TeleportPhysics);} // in the air the train still takes you along
   if(Jump||First)for(auto C:Car){TArray<USceneComponent*> All;C->GetChildrenComponents(true,All);for(auto Q:All)if(auto V=Cast<UPrimitiveComponent>(Q))V->ResetSceneVelocity();}
  }
  L.Key=P.Key;
 }
 // ---- people: who rides, who is in the way
 if(HasAuthority()&&There){
  for(TActorIterator<ARunner> R(W);R;++R)if(R->GetController()&&!R->Ours()){auto M=R->GetCharacterMovement();const bool Free=Riders.Contains(*R)&&Moving();M->bIgnoreClientMovementErrorChecksAndCorrection=M->bServerAcceptClientAuthoritativePosition=Free;}
  if(Run>=4||(Run==1&&Riders.Num()))for(auto& Q:Riders)if(auto R=Q.Get()){float& Lost=L.Astray.FindOrAdd(R);if(Inside(R->GetActorLocation(),45))Lost=0;else if((Lost+=D)>.6f){Lost=0;UE_LOG(LogTemp,Display,TEXT("TRAIN put %s back inside from %s"),*R->DisplayName,*R->GetActorLocation().ToCompactString());Seat(R);}}
  if(Run!=5&&FMath::Abs(P.Speed)>60){const float Reach_=TrainHalf+FMath::Abs(P.Speed)*.12f;
   const auto Hit=[&](const FVector& Q,FVector& V){V=New.InverseTransformPosition(Q);return FMath::Abs(V.X)<Reach_&&FMath::Abs(V.Y)<196&&V.Z<70&&V.Z>-160;};FVector V;
   for(TActorIterator<AHollow> Z(W);Z;++Z)if(Z->Health>0&&!Z->Ride&&Hit(Z->GetActorLocation(),V))Z->Hit(99999,New.TransformVectorNoScale(FVector(FMath::Sign(P.Speed),.3f,.4f)).GetSafeNormal());
   for(TActorIterator<ARunner> R(W);R;++R)if(!Inside(R->GetActorLocation())){const FVector Q=R->GetActorLocation();if(Hit(Q,V)||(New.InverseTransformPosition(Q).Z>228&&New.InverseTransformPosition(Q).Z<420&&FMath::Abs(V.X)<TrainHalf&&FMath::Abs(V.Y)<170)){
     const bool Struck=V.Z<70;R->GetCharacterMovement()->StopMovementImmediately();R->SetActorLocation(New.TransformPosition(FVector(FMath::Clamp(V.X,-2100.,2100.),Stop.Side*250,96)),false,nullptr,ETeleportType::TeleportPhysics);if(Struck&&R->Life>0)R->Hurt(35,New.GetLocation());}}
  }
 }
 if(!Hosting()){const auto PC=W->GetFirstPlayerController();const auto Me=PC?Cast<ARunner>(PC->GetPawn()):nullptr;
 // -LineTest: every machine writes down what it sees, so a host and a guest can be compared.
 static const bool Told=FParse::Param(FCommandLine::Get(),TEXT("LineTest"));if(Told&&Me){static double Next_=0;const double T_=W->GetRealTimeSeconds();if(T_>=Next_){Next_=T_+1.5;int32 On=0,All_=0;for(TActorIterator<AHollow> Z(W);Z;++Z){All_++;On+=Z->Ride==2;}
  const FVector At_=Car[1]->GetComponentTransform().InverseTransformPosition(Me->GetActorLocation());UE_LOG(LogTemp,Display,TEXT("RIDE part %d age %.1f from %d to %d, town %d built %d, me %s at %.0f %.0f %.0f, infected %d hanging %d"),int32(Run),A,From,To,S->District,S->Constructed,Inside(Me->GetActorLocation())?TEXT("aboard"):TEXT("outside"),At_.X,At_.Y,At_.Z,All_,On);}}
 if(Me&&Run==5&&S->Constructed==S->District&&S->District==To&&Me->Built!=To){Me->Built=To;Me->Use(180+To,FRotator::ZeroRotator);} // this machine is ready to arrive
 }
 if(!Hosting()&&FApp::CanEverRender())Dress(S,D,A,P.Speed,Here);
 L.Built=true;L.Was=A;L.WasRun=Run;
}
// A place to stand in the middle car, one for each.
void ATrain::Seat(ARunner* R){
 int32 i=0;for(TActorIterator<ARunner> Q(GetWorld());Q&&*Q!=R;++Q)i++;const FVector P=Car[1]->GetComponentTransform().TransformPosition(FVector(-480+(i%8)*140,0,95));R->GetCharacterMovement()->StopMovementImmediately();R->SetActorLocation(P,false,nullptr,ETeleportType::TeleportPhysics);
}
// ---- light, sound and tunnel, on the machine of whoever is looking ----------------------------
void ATrain::Dress(AField* S,float D,float A,float Speed,int32 Here){
 auto& L=*Look;const auto W=GetWorld();const auto PC=W->GetFirstPlayerController();const auto Me=PC?Cast<ARunner>(PC->GetPawn()):nullptr;
 if(!L.Dressed){
  if(S->District<3||S->Constructed!=S->District)return;const double Start=FPlatformTime::Seconds();L.Dressed=true;FNightCar B;
  if(S->Transit||S->InStory()){
   for(int32 i=0;i<Cars;i++){B.Start(S,Shell[i]);B.Body(i);B.Floor_(this,i);B.Hang(this,&L.Glows);
    for(float X:{-500.f,0.f,500.f}){auto G=Bulb(Shell[i],FVector(X,0,188),FColor(214,232,220),760,2300);G->SetVolumetricScatteringIntensity(.35f);G->SetSourceLength(90);G->SetLightingChannels(true,false,true);L.Lamps.Add(G);L.Full.Add(2300);}
    for(float X:{-420.f,420.f}){auto G=Bulb(Shell[i],FVector(X,0,205),FColor(222,208,178),950,0);G->SetLightingChannels(false,false,true);G->SetSourceRadius(60);G->SetVolumetricScatteringIntensity(0);G->SetIndirectLightingIntensity(0);G->SetVisibility(false);L.Spill.Add(G);}} // stands in for what comes in through the windows
   B.Start(S,Shell[0]);B.Leaf();B.Into=nullptr;TArray<TPair<UStaticMesh*,UMaterialInterface*>> Half;for(auto& P:B.Loose){auto M=B.Paint(P.Key);auto Q=FMapBuilder::Bake(this,P.Value,M);Kept.Add(Q);Half.Add({Q,M});}
   for(int32 i=0;i<Cars;i++)for(int s:{-1,1})for(float X:{-500.f,0.f,500.f})for(int e:{-1,1}){auto C=Night::Part<USceneComponent>(Shell[i],FVector(X+e*35,s*(FMetroTrain::HalfW-5),0));for(auto& M:Half){auto Q=Night::Part<UStaticMeshComponent>(C);Q->SetStaticMesh(M.Key);Q->SetMaterial(0,M.Value);Q->SetCollisionEnabled(ECollisionEnabled::NoCollision);}L.Leaves.Add({C,C->GetRelativeLocation(),s,e});}
   for(int e:{-1,1}){auto C=Night::Part<USpotLightComponent>(Shell[e<0?0:2],FVector(e*(FMetroTrain::HalfL+24),40,44));C->SetRelativeRotation(FRotator(-2,e<0?180:0,0));C->SetIntensity(26000);C->SetAttenuationRadius(5200);C->SetOuterConeAngle(34);C->SetInnerConeAngle(12);C->SetLightColor(FLinearColor(1,.86f,.62f));C->SetVolumetricScatteringIntensity(1.6f);C->SetCastShadows(false);L.Beams.Add(C);}
  }
  auto Way_=Night::Part<USceneComponent>(Base);L.Run=Way_;
  for(int V=0;V<2;V++){B.Start(S,Way_);B.Bore_(V);B.Into=nullptr;for(auto& P:B.Loose){if(P.Value.I.IsEmpty())continue;auto M=B.Paint(P.Key);if(!M)M=Night::Finish(B.Layer(P.Key));auto Q=FMapBuilder::Bake(this,P.Value,M);Kept.Add(Q);auto C=Night::Part<UInstancedStaticMeshComponent>(Way_);C->SetStaticMesh(Q);C->SetMaterial(0,M);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(P.Key==TConcrete||P.Key==TBrick);C->bAffectDistanceFieldLighting=false;C->ComponentTags.Add(V?TEXT("1"):TEXT("0"));for(int k=0;k<Modules/2;k++)C->AddInstance(FTransform::Identity);L.Bore.Add(C);}}
  for(int k=0;k<4;k++){auto G=Bulb(Way_,FVector::ZeroVector,k%2?FColor(255,190,110):FColor(214,232,220),900,3200);G->SetVolumetricScatteringIntensity(.8f);L.Passing.Add(G);}
  for(int e=0;e<2;e++){auto C=Night::Part<USceneComponent>(Base);B.Start(S,C);B.Shut_();B.Hang(this,nullptr);L.Shutter[e]=C;}
  UE_LOG(LogTemp,Display,TEXT("TRAIN dressed in %.2fs, %d meshes"),FPlatformTime::Seconds()-Start,Kept.Num());
 }
 // The next town's meshes come in from the disk while the train still pulls away, so putting it up takes less of a pause.
 if(Run>=4&&To!=From&&L.Fetched!=To){L.Fetched=To;Ahead.Reset();for(int32 M=0;M<80;M++){const FString Name=FString::Printf(TEXT("/Game/Night/Baked/District%d_%02d"),To,M);if(!FPackageName::DoesPackageExist(Name))continue;
  LoadPackageAsync(Name,FLoadPackageAsyncDelegate::CreateWeakLambda(this,[this](const FName&,UPackage* P,EAsyncLoadingResult::Type R){if(P&&R==EAsyncLoadingResult::Succeeded)ForEachObjectWithPackage(P,[this](UObject* O){if(auto Q=Cast<UStaticMesh>(O))Ahead.Add(Q);return true;});}));}}
 if(Run==2&&Ahead.Num()){Ahead.Reset();}
 const auto Once=[&](float T){return L.WasRun==Run?L.Was<T&&A>=T:A>=T&&T<1.2f;};const float Loud=Me?FMath::Clamp(Me->RainLevel*.02f+.4f,.4f,1.4f):1;
 // One announcement at a time, with a breath between. A new one waits for the last to finish; only the closing doors cut it short.
 const auto Say=[&](const FString& Name,float V=1,bool Now=false){if(StoryShown(S))return;L.Queued=Name;L.Volume=V;L.Waited=0;if(Now&&L.VoiceLeft>0){if(auto Q=L.Voice.Get())Q->FadeOut(.2f,0);L.VoiceLeft=0;L.Hush=.3f;}};
 L.VoiceLeft-=D;L.Hush-=D;if(!L.Queued.IsEmpty()&&(L.Waited+=D)>12)L.Queued.Empty();
 if(!L.Queued.IsEmpty()&&L.VoiceLeft<=0&&L.Hush<=0){if(auto Q=LineSound(L.Queued)){auto C=UGameplayStatics::CreateSound2D(this,Q,L.Volume);if(C){C->bIsUISound=false;C->bAutoDestroy=true;C->Play();}L.Voice=C; // not a menu sound: it stops while the game is paused, like the rest of the train
 L.VoiceLeft=Q->GetDuration()+.35f;UE_LOG(LogTemp,Display,TEXT("TRAIN says %s for %.1f s, waited %.1f"),*L.Queued,Q->GetDuration(),L.Waited);}L.Queued.Empty();}
 const auto Ring=[&](const FString& Name,float V=1,float Pitch=1,int32 At=1,float Range=6500){if(auto Q=LineSound(Name))UGameplayStatics::SpawnSoundAttached(Q,Shell[At],NAME_None,FVector(0,0,60),EAttachLocation::KeepRelativeOffset,false,V*Loud,Pitch,0,FAtmosphere::Spatial(this,Range));};
 const bool In=Me&&Inside(Me->GetActorLocation(),20);const float Fast=FMath::Abs(Speed);
 // ---- the tunnel: standing beyond the portals, or running past the windows
 const float Cruise=1900,Leave=A-(Wait-6);L.Rate=Run==5?FMath::FInterpTo(L.Rate<800?1000:L.Rate,Leave>0?1150:Cruise,D,.35f):Fast;L.Dist+=L.Rate*D;
 // Bends: the tubes swing away ahead and behind. The same bends for everyone on this trip.
 float Curve=0;if(Run==5){const auto Bend=[&](float From_,float To_,float K){if(A>From_&&A<To_)Curve+=K*FMath::Sin(PI*(A-From_)/(To_-From_));};const float K=Trips%2?1.f:-1.f;Bend(4,11,K);Bend(14,20,-K*.8f);Bend(22,Wait-5,K*.9f);}
 const int32 Set=Run==5?100:S->District;
 // The body rocks on its springs, but not the car the viewer is in: the legs take that up, and a floor that slides about under a steady eye looks loose.
 // The tunnel leans the other way instead, which through the windows is the same thing.
 const float Beat=W->GetTimeSeconds(),Rock=FMath::Clamp(L.Rate/1900,0.f,1.f)*(Run==5||Run==1||Run==4?1.f:0.f);
 const auto Sway=[&](int32 i,float K){const float Q=Beat-i*.35f;return FTransform(FRotator(K*.03f*FMath::Sin(Q*2.4f),0,K*(.34f*FMath::PerlinNoise1D(Q*1.3f+9)+.55f*Curve)),FVector(0,K*1.1f*FMath::PerlinNoise1D(Q*2.1f),K*(.5f*FMath::PerlinNoise1D(Q*3.3f+40)-.4f)));};
 FTransform Lean=FTransform::Identity;{float Most=0;const double At=In?Car[1]->GetComponentTransform().InverseTransformPosition(Me->GetActorLocation()).X:0;
  for(int32 i=0;i<Cars;i++){const double Mid=(i-1)*CarPitch_;const bool Mine=In&&FMath::Abs(At-Mid)<=CarPitch_*.5&&FloorBits()&4;L.Still[i]=L.WasRun!=Run&&Run!=5?float(Mine):FMath::FInterpConstantTo(L.Still[i],Mine?1.f:0.f,D,2);if(L.Still[i]>Most){Most=L.Still[i];Lean=FTransform(FVector(-Mid,0,0))*Sway(i,Rock*Most).Inverse()*FTransform(FVector(Mid,0,0));}}}
 // The tunnel lamps cast no shadows, so they would sweep over the floor straight through the wall. Inside the tubes it answers only to the car's own
 // lamps, a steady glow for the windows, and what people carry (the hands have channel 1 to themselves). Each car changes over as it passes the portal.
 {bool Any=false,New=false;for(int32 i=0;i<Cars;i++){
   bool Shut=Run==5;if(Run==4||Run==1){const auto& Q=StopOf(Here);const double X=StopFrame(Here).InverseTransformPosition(Car[i]->GetComponentLocation()).X;Shut=(Q.Ahead>0&&X>Q.Ahead-200)||(Q.Back>0&&X<200-Q.Back);}
   Shut&=(FloorBits()&2)!=0;Any|=Shut;if(Shut==L.Shut[i])continue;New=true;L.Shut[i]=Shut;
   for(auto& Q:L.Floor[i])if(auto C=Q.Get())C->SetLightingChannels(!Shut,false,Shut);for(int32 k=0;k<2;k++)if(L.Spill.IsValidIndex(i*2+k))if(auto C=L.Spill[i*2+k].Get())C->SetVisibility(Shut);}
  if(New)for(auto& Q:L.Passing)if(auto C=Q.Get())C->SetIndirectLightingIntensity(Any?0:1);
  if(Any&&(New||(L.Seen-=D)<0)){L.Seen=1;const auto Also=[](const AActor* A_){if(!A_)return;TInlineComponentArray<ULightComponent*> All(A_);for(auto C:All)if(C->LightingChannels.bChannel0&&!C->LightingChannels.bChannel2)C->SetLightingChannels(true,C->LightingChannels.bChannel1,true);};
   Also(AGunFX::Get(this));for(TActorIterator<ARunner> R(W);R;++R)Also(*R);}}
 if(auto Q=L.Run.Get()){
  if(Run==5){
   const double Off=FMath::Fmod(L.Dist,double(Module*2));const bool Wrap=Off<L.Roll||L.Stubs!=100;L.Roll=Off;const FTransform F=Car[1]->GetComponentTransform();Q->SetWorldTransform(FTransform(FVector(-Way*Off,0,0))*Lean*F);
   for(auto& C:L.Bore)if(auto M=C.Get()){const int V=M->ComponentHasTag(TEXT("1"));TArray<FTransform> T;for(int k=0;k<Modules/2;k++){const double X=(k*2+V-Modules/2)*Module,Mid=X+Module*.5-Way*Off;T.Add(FTransform(FRotator(0,FMath::RadiansToDegrees(Curve*Mid/62000),0),FVector(X,Curve*Mid*Mid/124000,0)));}M->BatchUpdateInstancesTransforms(0,T,false,true,true);if(Wrap)M->ResetSceneVelocity();}
   for(int k=0;k<L.Passing.Num();k++)if(auto G=L.Passing[k].Get()){const double X=(k-2)*Module+600.;G->SetRelativeLocation(FVector(X,(k%2?1:-1)*182.,30));G->SetVisibility(L.Power>.02f);}
   L.Stubs=100;
  }else if(L.Stubs!=Set&&Set>2){
   L.Stubs=Set;const auto& T=StopOf(Set);Q->SetWorldTransform(StopFrame(Set));const bool Both=T.Back>0&&T.Ahead>0;
   for(auto& C:L.Bore)if(auto M=C.Get()){const int V=M->ComponentHasTag(TEXT("1"));TArray<FTransform> G;for(int k=0;k<Modules/2;k++){const int i=k*2+V;double X;if(Both)X=i<Modules/2?T.Ahead+i*Module:-T.Back-(i-Modules/2+1)*Module;else X=T.Ahead>0?T.Ahead+i*Module:-T.Back-(i+1)*Module;G.Add(FTransform(FVector(X,0,0)));}M->BatchUpdateInstancesTransforms(0,G,false,true,true);M->ResetSceneVelocity();}
   for(int k=0;k<L.Passing.Num();k++)if(auto G=L.Passing[k].Get()){const bool Front=T.Ahead>0&&(!Both||k<2);const int n=Both?k%2:k;G->SetRelativeLocation(FVector(Front?T.Ahead+n*Module+600.:-T.Back-(n+1)*Module+600.,(n%2?1:-1)*182.,30));G->SetVisibility(true);}
  }
 }
 // ---- the roller gates
 L.Gate=FMath::FInterpConstantTo(L.Gate,(Run==1&&(From!=To||A>LineLead-3))||Run==4||Run==5?1.f:0.f,D,.42f);if(Run==5)L.Gate=1;
 for(int e=0;e<2;e++)if(auto C=L.Shutter[e].Get()){const auto& T=StopOf(S->District>2?S->District:4);const float X=e?T.Ahead:-T.Back;C->SetVisibility(X!=0,true);C->SetWorldTransform(FTransform(FVector(X+(e?14:-14),0,-120+L.Gate*446))*StopFrame(S->District>2?S->District:4));}
 if(!S->Transit&&!S->InStory())return;
 // ---- lamps: they sag with the load, die at the joints between the worlds and stutter in between
 L.Dip=FMath::Max(0.f,L.Dip-D);if((L.Next-=D)<0&&Run>=4){L.Dip=FMath::FRandRange(.25f,1.1f);L.Next=L.Dip+FMath::FRandRange(.8f,3.f);L.Weak=FMath::RandHelper(Cars);if(In)Ring(TEXT("LampDie"),.4f,FMath::FRandRange(.9f,1.1f),L.Weak,3000);}
 const float Gone_=HaulTime(From,Way>0?1:-1)+1;bool Dark=false;if(Run==4)Dark=A>Gone_-.7f;if(Run==5)Dark=A<.45f||(A>8.4f&&A<10.6f)||S->Constructed!=S->District||A>Wait-.55f;if(Run==1&&From!=To)Dark=A<.45f;
 float Want=Dark?0.f:1.f;if(Run==4&&!Dark)Want=.82f+.18f*FMath::Sin(A*31);
 const float Before=L.Power;L.Power=Dark?0:FMath::FInterpTo(L.Power,Want,D,24);if(Before<=.01f&&L.Power>.01f&&In)Ring(TEXT("LampBack"),.6f);if(Before>.01f&&L.Power<=.01f&&In)Ring(TEXT("LampDie"),.7f);
 // The power fails car by car, from the front of the train to the back. A car stutters worse and worse for two seconds, goes out, and catches again
 // with a few tries. The times follow the clock of the ride, so everyone aboard sees the same car go.
 struct FCut {int32 Place;float Off,On;};TArray<FCut,TInlineAllocator<8>> Cuts; // Place 0 is the front car
 if(Run==4){Cuts.Add({0,Gone_-3.4f,999});Cuts.Add({1,Gone_-1.9f,999});}
 if(Run==5){Cuts.Add({0,4.6f,14.2f});Cuts.Add({1,6.6f,12.f});Cuts.Add({2,8.4f,11.1f});const int32 Q=Trips%3;Cuts.Add({Q,17.2f,20.4f});Cuts.Add({(Q+1)%3,22.6f,24.8f});Cuts.Add({0,Wait-4.6f,999});Cuts.Add({1,Wait-2.5f,999});}
 if(Run==1&&From!=To){Cuts.Add({1,-1,1.1f});Cuts.Add({0,-1,2.3f});}
 const bool Calm=Lit::Calm();const auto Dice=[](int32 a,int32 b){return FMath::Frac(FMath::Abs(FMath::Sin(a*12.9898f+b*78.233f))*43758.547f);};const int32 Tick_=int32(A*(Calm?3:13));
 for(int32 c=0;c<Cars;c++){
  const int32 Place=Way>0?Cars-1-c:c;float Bad=0;bool Out_=false;
  for(const auto& Q:Cuts)if(Q.Place==Place){if(A>=Q.Off&&A<Q.On)Out_=true;else if(A<Q.Off&&A>Q.Off-2.2f)Bad=FMath::Max(Bad,FMath::Lerp(.75f,.15f,(Q.Off-A)/2.2f));else if(A>=Q.On&&A<Q.On+1.1f)Bad=FMath::Max(Bad,.7f*(1-(A-Q.On)/1.1f));}
  if(L.Dip>0&&L.Weak==c)Bad=FMath::Max(Bad,.5f);if(Out_!=L.Lost[c]){L.Lost[c]=Out_;if(In&&!Dark)Ring(Out_?TEXT("LampDie"):TEXT("LampBack"),.8f,FMath::FRandRange(.92f,1.06f),c,4500);if(Run==5)UE_LOG(LogTemp,Display,TEXT("TRAIN car %d %s at %.1f"),c,Out_?TEXT("loses power"):TEXT("has power"),A);}
  // Reduced motion: it sags and swells instead of flashing.
  const float Lit_=Out_?0.f:Bad<=0?1.f:Calm?1-.6f*Bad:Dice(Tick_,c)<Bad?.04f:1-.3f*Bad*Dice(Tick_,c+7);L.Cars[c]=FMath::FInterpTo(L.Cars[c],Lit_,D,Calm?4.f:42.f);
  for(int32 k=0;k<3;k++)if(L.Lamps.IsValidIndex(c*3+k))if(auto G=L.Lamps[c*3+k].Get()){const int32 i=c*3+k;const bool Odd=i%7==4,Late_=Bad>0&&!Calm&&!Out_&&Dice(Tick_/2,i+20)<Bad*.6f; // the tubes of one car do not all fail together
    G->SetIntensity(L.Full[i]*L.Power*L.Cars[c]*(Late_?.15f:1.f)*(Odd?.35f+.3f*FMath::PerlinNoise1D(float(W->GetTimeSeconds())*9+i):1.f));}
 }
 for(auto& Q:L.Spill)if(auto C=Q.Get();C&&C->IsVisible())C->SetIntensity(520*L.Power); // steady: the floor is never a black hole, and nothing runs across it
 for(auto& G:L.Glows)if(auto C=G.Get()){int32 c=0;while(c<Cars-1&&C->GetAttachParent()!=Shell[c])c++;const bool On=L.Power*L.Cars[c]>.3f;if(C->GetVisibleFlag()!=On)C->SetVisibility(On);}
 for(int32 i=0;i<L.Beams.Num();i++)if(auto B=L.Beams[i].Get())B->SetVisibility(Run!=0&&(i==1)==(Way>0)&&!(Run==5&&Dark));
 // The change of towns takes a moment to load. Nobody should watch a frozen picture.
 const float Veil=In&&Run==5&&(S->Constructed!=S->District||(A>8.6f&&A<10.2f))?.94f:In&&((Run==5&&(A<.3f||A>Wait-.35f))||(Run==1&&From!=To&&A<.3f))?.86f:0;
 if(Veil!=L.Fade&&PC&&PC->PlayerCameraManager){L.Fade=Veil>L.Fade?Veil:FMath::FInterpConstantTo(L.Fade,Veil,D,3);if(L.Fade>.005f)Veiled(PC->PlayerCameraManager,L.Fade,FLinearColor::Black);else{L.Fade=0;Veiled(PC->PlayerCameraManager,0,FLinearColor::Black);}}
 // ---- the leaves of the doors, and the rocking
 const int32 Side=StopOf(Here?Here:4).Side;for(auto& F:L.Leaves)if(auto C=F.C.Get()){const FVector Q=F.Home+FVector(F.Side==Side?F.Way*66*FMath::SmoothStep(0.f,1.f,L.Door):0,0,0);if(!C->GetRelativeLocation().Equals(Q,.05f))C->SetRelativeLocation(Q);}
 for(int32 i=0;i<Cars;i++)Shell[i]->SetRelativeTransform(Sway(i,Rock*(1-L.Still[i])));
 // ---- what it sounds and feels like
 const auto Loop=[&](TWeakObjectPtr<UAudioComponent>& C,const TCHAR* Name,float V,float Pitch,bool Flat){auto Q=C.Get();if(!Q||!Q->IsPlaying()){if(V<.01f)return;auto N=LineSound(Name);if(!N)return;if(Flat){Q=UGameplayStatics::CreateSound2D(this,N,.001f);if(Q){Q->bIsUISound=false;Q->bAutoDestroy=true;Q->Play();}}else Q=UGameplayStatics::SpawnSoundAttached(N,Shell[1],NAME_None,FVector::ZeroVector,EAttachLocation::KeepRelativeOffset,true,.001f,1,0,FAtmosphere::Spatial(this,7000));C=Q;if(!Q)return;}Q->SetVolumeMultiplier(FMath::Max(.001f,V*Loud));Q->SetPitchMultiplier(Pitch);if(V<.01f)Q->Stop();};
 const float Gone=FMath::Clamp(L.Rate/1500,0.f,1.f)*(There_()?1:0);Loop(L.In,TEXT("RunIn"),In?.85f*Gone:0,.72f+.36f*Gone,true);Loop(L.Out,TEXT("RunOut"),!In&&Run!=5?1.5f*Gone:0,.7f+.35f*Gone,false);Loop(L.Idle,TEXT("Idle"),There_()?(Run==5?.25f:.8f):0,1,false);
 const bool Pulling=Run==4||(Run==5&&A<7);Loop(L.Motor,TEXT("Motor"),Pulling?.75f*FMath::Clamp(.35f+Gone,0.f,1.f):Run==1?.4f*Gone:0,.55f+.75f*Gone,false);
 if(Run&&L.Dist-L.Clack>Module){L.Clack=L.Dist;if(L.Rate>90){const float V=.35f+.5f*Gone;Ring(FString::Printf(TEXT("Clack%d"),FMath::RandHelper(4)),V,FMath::FRandRange(.94f,1.06f));if(In&&Me)Me->Trauma=FMath::Min(1.f,Me->Trauma+.02f+.035f*Gone);}}
 const auto Jolt=[&](float K){if(In&&Me)Me->Trauma=FMath::Min(1.f,Me->Trauma+K);};
 if(Run==1){
  const float Pre=From==To?LineLead:0.f,End=Pre+HaulTime(To,-(Way>0?1:-1));if(From==To){if(Once(.4f))Say(FString::Printf(TEXT("Boss_%d"),To),1.2f);if(Once(5.6f))if(auto Q=LineSound(TEXT("HornFar")))if(auto C=UGameplayStatics::CreateSound2D(this,Q,.8f)){C->bIsUISound=false;C->bAutoDestroy=true;C->Play();}if(Once(Pre+.6f))Ring(FString::Printf(TEXT("HornNear%d"),FMath::RandHelper(2)),1.6f,1,Way>0?2:0,14000);}else if(Once(1.2f))Ring(FString::Printf(TEXT("HornNear%d"),Trips%2),1.1f,1,Way>0?2:0,14000);
  if(Once(End-5.4f))Ring(FString::Printf(TEXT("Brake%d"),FMath::RandHelper(3)),1.25f,FMath::FRandRange(.95f,1.05f),1,9000);if(Once(End-.05f)){Ring(TEXT("Air0"),1.2f);Ring(TEXT("Lurch0"),.8f);Jolt(.42f);}if(Once(2.2f)&&From!=To)Ring(TEXT("Whoosh0"),1);
 }
 if(Run==2){
  if(Once(.6f))Ring(TEXT("DoorOpen"),1.2f);
  if(From==To&&!Rest()){if(Once(1.6f))Say(FString::Printf(TEXT("Board_%d"),From),1.2f);const float Go_=S&&S->InStory()?100:Wait;if(Once(Go_-15))Say(FString::Printf(TEXT("Last_%d"),From),1.2f);if(Once(Go_-3))Ring(TEXT("DoorBell"),1.3f);}
 }
 if(Run==3){if(Once(.02f))Ring(TEXT("DoorBell"),1.2f);if(Once(.1f)&&In)Say(TEXT("Shut"),1,true);if(Once(1.f))Ring(TEXT("DoorClose"),1.3f);if(Once(2.4f))Ring(TEXT("Air1"),1);}
 if(Run==4){if(!Rest()&&!Aboard&&Once(2.5f))Say(TEXT("Lost"),1.1f);if(Once(.05f))Ring(TEXT("HornLong"),1.4f,1,Way>0?2:0,16000);if(Once(1.f)){Ring(TEXT("Lurch1"),1);Jolt(.4f);}if(Once(Gone_*.55f))Ring(TEXT("Whoosh1"),1);}
 if(Run==5&&In){
  if(Once(2.4f))Ring(TEXT("Curve0"),.8f);if(Once(14.2f))Ring(TEXT("Curve1"),.75f);if(Once(22.5f))Ring(TEXT("Curve2"),.7f);for(float Q:{6.5f,12.5f,19.f,25.f})if(Once(Q))Ring(FString::Printf(TEXT("Whoosh%d"),FMath::RandHelper(3)),.9f);
  if(Once(4.6f))Say(FString::Printf(TEXT("Ride%d"),Trips%6),.95f);if(Once(Wait-5.5f))Say(FString::Printf(TEXT("Arrive_%d"),To),1);if(Once(Wait-2.5f)){Ring(TEXT("Lurch1"),.6f);Jolt(.25f);}
  if(Me)Me->Trauma=FMath::Max(Me->Trauma,.05f+.05f*FMath::Abs(Curve));
 }
}
// ---- the ones that run for it. Never part of a wave: a few extra kills at each end of the ride.
// Ride 1 runs after the train, 2 hangs on its side, 3 comes the other way down the tunnel.
static constexpr float RushSpeed=1150,GripY=FMetroTrain::HalfW+30;
static float GripZ(){static float Z=0;if(Z==0){Z=94;FParse::Value(FCommandLine::Get(),TEXT("HangZ="),Z);}return Z;}
void AField::Chasers(int32 Part){
 if(!Train||!HasAuthority())return;auto& T=*Train;const int32 W=T.Way>0?1:-1,At=T.Part()==ERun::Coming?T.To:T.From;const auto& Q=StopOf(At);const FTransform F=StopFrame(At);
 int32 Up=0;for(TActorIterator<ARunner> R(GetWorld());R;++R)Up+=R->GetController()&&R->Life>0;const int32 Slow=Part==0?4+FMath::Min(3,Up):3,Fast=Part==0?2+FMath::Min(2,Up/2):2;
 for(int32 i=0;i<Slow+Fast;i++){
  const bool Quick=i>=Slow;const float Side=Part==1?(i%2?1.f:-1.f):float(Q.Side);FVector P;
  if(Part==0){ // out of the tunnel behind the train, or down the stairs where the line ends
   const float Mouth=W>0?Q.Back:Q.Ahead;if(Mouth>0&&i%3)P=F.TransformPosition(FVector(-W*(Mouth+200+i*90),Side*190,-120));
   else P=Q.Stairs+FVector(FMath::FRandRange(-90.f,90.f),FMath::FRandRange(-60.f,60.f),4);
   FVector Hid;if(!Unseen(P,700)&&FindSpawn(Q.Stairs+FVector(0,0,96),0,1500,-1,Hid))P=Hid;
  }else if(Part==1)P=T.Car[1]->GetComponentTransform().TransformPosition(FVector(W*(5400+i*420),Side*190,-120));
  else P=T.Car[1]->GetComponentTransform().TransformPosition(FVector(-W*(TrainHalf+500+i*160),Side*190,-120));
  auto Z=Spawn(P,Quick?Sprinter:i%2?Jogger:Sprinter,Hunting,false);if(!Z)continue;
  Z->Dash=Quick?FMath::FRandRange(980.f,1120.f):FMath::FRandRange(400.f,520.f);Z->Grip=FVector(FMath::FRandRange(-1950.f,1950.f),Side,0);if(Part==1)Z->Grip=FVector(W*(5400+i*420),Side*190,-30);
  Z->Ride=Part==1?3:1;Z->SetActorRotation(FRotator(0,F.Rotator().Yaw+((Part==1?-W:W)>0?0:180),0));Z->ForceNetUpdate();
 }
 UE_LOG(LogTemp,Display,TEXT("TRAIN chasers %d: %d and %d fast"),Part,Slow,Fast);
}
// Everyone runs this for one that belongs to the train. True when it has taken over from the usual behaviour.
bool AHollow::RideStep(float D,AField* S){
 if(!Ride){if(Thumped){Thumped=false;if(auto C=FindComponentByClass<UPointLightComponent>())C->DestroyComponent();}return false;}auto T=S->Train.Get();if(!T){if(HasAuthority())Destroy();return true;}
 if(!Tied){Tied=true;AddTickPrerequisiteActor(T);}
 const auto Part=T->Part();const FTransform Q=T->Car[1]->GetComponentTransform();const int32 W=T->Way>0?1:-1,At=Part==ERun::Coming?T->To:T->From;const auto& Stop=StopOf(At);const FTransform F=StopFrame(At);
 const auto Free=[&](){Ride=0;Fall=0;Stuck=0;Steer=0;Settle();Become(Hunting);ForceNetUpdate();};
 if(HasAuthority()){
  Cool-=D;Hold-=D;Age+=D;Shock=0;if(Limbs&Legless){Hit(Health+1,FVector(0,0,-1));return true;}
  if(Ride==1){
   FVector P=F.InverseTransformPosition(Feet());const FVector C=F.InverseTransformPosition(Q.GetLocation());const float Mouth=P.X>0?Stop.Ahead:Stop.Back;const bool Bore=Mouth>0&&FMath::Abs(P.X)>Mouth;
   if(Part==ERun::Tunnel)return true; // left behind for good
   if(Part==ERun::Away||(Part==ERun::Open&&P.Z>-25&&!Bore)){if(P.Z>-60)Free();else Destroy();return true;}
   const float Side=Grip.Y;const FVector To(FMath::Clamp(C.X+Grip.X,-Stop.Back-9000.,Stop.Ahead+9000.)-P.X,Side*(Part==ERun::Open?250:190)-P.Y,0);const FVector Way=To.GetSafeNormal2D();
   if(Dash>700&&FMath::Abs(To.Y)<45&&FMath::Abs(P.X-C.X)<2150&&Part!=ERun::Open){Ride=2;Grip=FVector(FMath::Clamp(Q.InverseTransformPosition(GetActorLocation()).X,-2050.,2050.),(Q.InverseTransformPosition(GetActorLocation()).Y>0?1:-1)*GripY,GripZ());Cool=.8f;Become(Hunting);ForceNetUpdate();UE_LOG(LogTemp,Display,TEXT("TRAIN grabbed from behind at %.0f, age %.1f"),Grip.X,T->Age());}
   else{
    const float Speed=To.Size2D()<40?0:Dash;if(P.Z>-50&&!Bore)Walk(F.TransformVectorNoScale(Way),Speed,D,S);
    else{P+=Way*Speed*D;const float Z=Bore||P.Y*Stop.Side<172?-120:0;P.Z=FMath::FInterpConstantTo(float(P.Z),Z,D,430);SetActorLocation(F.TransformPosition(P)+FVector(0,0,Hull->GetScaledCapsuleHalfHeight()),false);}
    if(IsActorBeingDestroyed())return true;if(Speed>0)SetActorRotation(FMath::RInterpTo(GetActorRotation(),FRotator(0,F.TransformVectorNoScale(Way).Rotation().Yaw,0),D,9));return true;}
  }
  if(Ride==3){
   if(Part!=ERun::Tunnel){Destroy();return true;}
   FVector G=Grip;G.X-=W*(RushSpeed+420)*D;if(G.X*W<-6500){Destroy();return true;}Grip=G;
   if(Dash>700&&G.X*W<2050-FMath::Abs(Bias)*900){Ride=2;Grip=FVector(G.X,FMath::Sign(G.Y)*GripY,GripZ());Cool=1;ForceNetUpdate();UE_LOG(LogTemp,Display,TEXT("TRAIN grabbed in the tunnel at %.0f"),Grip.X);}
   else{SetActorLocationAndRotation(Q.TransformPosition(G),FRotator(0,Q.Rotator().Yaw+(W>0?180:0),0));return true;}
  }
  // Hanging on: it reaches in through the window for whoever stands too close.
  if(Part==ERun::Open||Part==ERun::Away){SetActorLocation(F.TransformPosition(FVector(F.InverseTransformPosition(GetActorLocation()).X,Stop.Side*255,96)),false,nullptr,ETeleportType::TeleportPhysics);UE_LOG(LogTemp,Display,TEXT("TRAIN a hanger let go on the platform"));Free();return true;}
  if(Mood==Staggered||(Mood==Striking&&Hold<=0))Become(Hunting);
  // Hand over hand along the side, to the window of whoever is nearest.
  {double Close_=1e9,Near_=0,Spot_=Grip.X;bool Any_=false;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->GetController()&&T->Inside(R->GetActorLocation(),20)){const double X=Q.InverseTransformPosition(R->GetActorLocation()).X;if(FMath::Abs(X-Grip.X)<Close_){Close_=FMath::Abs(X-Grip.X);Near_=X;Any_=true;}}
   // Only where there is a hole to reach through: the side windows and the two halves of each door. One to a hole, and it stays unless another is clearly nearer.
   static const double Holes_[]={-655,-535,-465,-340,-160,-35,35,160,340,465,535,655};double Best_=1e9;
   if(Any_)for(int32 c=-1;c<=1;c++)for(double Hole_:Holes_){const double X=c*CarPitch_+Hole_,Cost_=FMath::Abs(X-Near_-Bias*40)-(FMath::Abs(X-Grip.X)<12?70:0);if(Cost_>=Best_)continue;bool Full_=false;for(TActorIterator<AHollow> O(GetWorld());O;++O)Full_|=*O!=this&&O->Ride==2&&O->Health>0&&(O->Grip.Y>0)==(Grip.Y>0)&&FMath::Abs(O->Grip.X-X)<75&&FMath::Abs(O->Grip.X-X)<FMath::Abs(Grip.X-X);if(!Full_){Best_=Cost_;Spot_=X;}}
   if(Mood!=Striking)Grip.X=FMath::Clamp(FMath::FInterpConstantTo(double(Grip.X),Spot_,double(D),150.),-2250.,2250.);}
  if(Cool<=0)for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->GetController()&&R->Immunity<=0&&FVector::Dist2D(R->GetActorLocation(),Q.TransformPosition(Grip))<128){Cool=FMath::FRandRange(1.5f,2.4f);Become(Striking,.8f);R->Hurt(9,GetActorLocation());UE_LOG(LogTemp,Display,TEXT("TRAIN a hanger struck %s"),*R->DisplayName);break;}
 }
 if(Ride==2){
  // It leaps on: from where it was running up to the window in a short arc, turning as it goes. Every machine draws its own leap.
  // Landing is where that began, seen from the grip, and Apex how much of it is left. Along the side it hauls itself, dipping between holds.
  static constexpr float LeapFor=.42f;if(!Thumped){Landing=(Q.InverseTransformPosition(GetActorLocation())-FVector(Grip)).GetClampedToMaxSize(420);Apex=1;}
  Apex=FMath::Max(0.f,Apex-D/LeapFor);const float Left=FMath::SmoothStep(0.f,1.f,Apex);
  const FVector Hold_=FVector(Grip)+Landing*Left+FVector(0,0,34*FMath::Sin(PI*Left)-7*FMath::Abs(FMath::Sin(Grip.X*PI/70))*(1-Left));
  const FRotator Turned(0,Q.Rotator().Yaw+(Grip.Y>0?-90:90),0);SetActorLocationAndRotation(Q.TransformPosition(Hold_),Apex>0?FMath::RInterpTo(GetActorRotation(),Turned,D,11):Turned);if(!Thumped){Thumped=true;if(!Hosting()&&FApp::CanEverRender()){auto C=Bulb(RootComponent,FVector(62,0,152-GripZ()),FColor(214,232,220),190,260);C->SetCastShadows(false);} // the car's light on its face
  if(!Hosting())if(auto N=LineSound(TEXT("Lurch0")))UGameplayStatics::PlaySoundAtLocation(this,N,GetActorLocation(),.7f,1.5f,0,FAtmosphere::Spatial(this,3000));}}
 return true;
}
