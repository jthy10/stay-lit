// The scene behind the title screens. Included by Ward.cpp, because it builds with the same kit
// as the districts themselves: what you see here is the real place, cut down to one corner.
#include "../Story.h"
struct FStageSpot {FVector2D At;float Yaw;FLinearColor Back;};
static const FStageSpot& SpotFor(int32 Map){
 static const FStageSpot Town{{2475,4400},90,FLinearColor(.42f,.60f,1)},Camp{{-900,1300},55,FLinearColor(1,.44f,.16f)},Station{{0,0},45,FLinearColor(.56f,.84f,1)},Metro{{-480,-20},0,FLinearColor(.70f,.92f,.80f)};
 return Map==6?Town:Map==5?Camp:Map==4?Metro:Station;
}
// Small things seen close up: turned and padded shapes with smooth edges, made with the map kit.
struct FKeepsake {
 FMapBuilder B;TMap<int32,FBatch> Loose;AField* Set;float Was;
 FKeepsake(AField* S,USceneComponent* Root):Set(S),Was(S->Cut){S->Cut=0;B.Field=S;B.Root=Root;B.Colliders=100000;B.Into=&Loose;}
 ~FKeepsake(){Set->Cut=Was;}
 // Radius and height pairs turned about Z. One call is one smooth surface.
 void Turn(int32 M,FVector At,TArray<FVector2D> Edge,FColor C,float Tile=60){B.Drape(M,40,Edge.Num()-1,[&](int i,int j){const double A=2*PI*i/40;const auto& E=Edge[FMath::Clamp(j,0,Edge.Num()-1)];return At+FVector(FMath::Cos(A)*E.X,FMath::Sin(A)*E.X,E.Y);},C,Tile);}
 // A stuffed panel facing -Y. Hard makes it squarer, Narrow draws in the top.
 void Pad(int32 M,FVector At,FVector Size,FColor C,float Hard=8,float Narrow=0,float Tile=60){
  for(int32 s:{-1,1})B.Drape(M,20,20,[&](int i,int j){const double u=FMath::Clamp(-1+i*.1,-1.,1.),v=FMath::Clamp(-1+j*.1,-1.,1.),K=FMath::Pow((1-FMath::Pow(FMath::Abs(u),Hard))*(1-FMath::Pow(FMath::Abs(v),Hard)),.4),W=1-Narrow*FMath::SmoothStep(.15,.75,v);return At+FVector(-s*u*Size.X*.5*W,s*Size.Y*.5*K,v*Size.Z*.5);},C,Tile);}
 void Show(USceneComponent* Root){B.Into=nullptr;
  for(auto& P:Loose){
   if(P.Key!=TGlow)for(auto& C:P.Value.C){const auto Down=[](uint8 V){return uint8(FMath::RoundToInt(255*FMath::Pow(V/255.f,1.9f)));};C=FColor(Down(C.R),Down(C.G),Down(C.B),C.A);} // vertex colours are linear
   P.Value.Draw(Root,FMapBuilder::Layer(P.Key),FVector::ZeroVector,0,false,P.Key==TGlass?Night::Finish(20):B.Paint(P.Key));
  }}
};
// The hand tool, in the loadout and in every hand. Its old mesh file is four blocks.
static void Pickaxe(AField* Set,USceneComponent* Root,const FTransform& At){
 FKeepsake K(Set,Root);K.B.F=At;const FColor Ash(150,112,74),Steel(150,150,146);
 K.Turn(TWood,FVector::ZeroVector,{{.01,-30},{2.4,-29.6},{2.9,-27},{2.2,-20},{1.9,0},{2.1,20},{2.7,30},{2.9,37},{.01,37.4}},Ash,40);for(int32 i=0;i<7;i++)K.Turn(TCloth,FVector(0,0,-24+i*2.1),{{2.1,0},{2.7,.4},{2.7,1.7},{2.1,2.1}},FColor(70,58,48));
 K.B.Tube(TMetal,FVector(0,-4.2,33),FVector(0,4.2,33),4.6f,4.6f,32,Steel);
 // The head is one long bow: a point on one end, a flat chisel on the other.
 for(int32 f=0;f<4;f++)K.B.Drape(TMetal,2,36,[&](int i,int j){const double u=FMath::Clamp(j/36.,0.,1.)*2-1,a=FMath::Clamp(i,0,2)-1,E=FMath::Abs(u),High=3.6*(1-FMath::Pow(E,1.6)*(u<0?.94:.80)),Wide=u<0?3*(1-.92*FMath::Pow(E,1.8)):3*(1-.45*E)+2.2*FMath::Pow(E,4.);
   const double y=(f==0?-1:f==1?1:f==2?a:-a)*Wide,z=(f==0?-a:f==1?a:f==2?-1:1)*High;return FVector(u*31,y,34.5-7.5*u*u+z);},Steel,50);
 K.Show(Root);
}
AMenuStage::AMenuStage(){
 PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.TickGroup=TG_PostUpdateWork;SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Stage")));
 Eye=CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));Eye->SetupAttachment(RootComponent);Eye->SetFieldOfView(60);
}
FVector AMenuStage::Out(double Along,double Right,double Up) const{return Mark+FRotator(0,Heading,0).RotateVector(FVector(Along,Right,Up));}
void AMenuStage::Build(ARunner* Player,int32 Map){
 const double Start=FPlatformTime::Seconds();District=Map;Mine=Player;const auto& Spot=SpotFor(Map);Mark=FVector(Spot.At,0);Heading=Spot.Yaw;
 Set=GetWorld()->SpawnActorDeferred<AField>(AField::StaticClass(),FTransform::Identity,this,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);if(!Set)return;
 Set->Stage=true;Set->District=Map;Set->Cut=Map==6?5200:Map==4?4200:6400;Set->Focus=Out(1500,0);Set->SetReplicates(false);Set->SetActorTickEnabled(false);Set->FinishSpawning(FTransform::Identity);
 Set->Scenery();const auto Root=Set->GetRootComponent();
 // Stand on whatever ground is there.
 FHitResult Ground;if(GetWorld()->LineTraceSingleByObjectType(Ground,Out(260,60,300),Out(260,60,-300),FCollisionObjectQueryParams(ECC_WorldStatic)))Mark.Z=Ground.ImpactPoint.Z;
 {FKeepsake K(Set,Root);const FColor Rust(104,72,50),Ash(20,18,16),Hot(255,92,20);TArray<FVector2D> Side;for(int32 i=0;i<=22;i++){const double Z=i*4;Side.Add({29+1.7*FMath::Exp(-FMath::Square((Z-30)/2.6))+1.7*FMath::Exp(-FMath::Square((Z-60)/2.6))+(i>20?1.:0.),Z});}
  K.Turn(TRust,FVector::ZeroVector,Side,Rust,120);K.Turn(TRust,FVector::ZeroVector,{{30,88},{30.4,89.2},{29,89.6},{27.6,88.6}},Rust,120);K.Turn(TRust,FVector::ZeroVector,{{27.6,88.6},{27.4,62}},FColor(74,38,24),120);K.Turn(TDark,FVector::ZeroVector,{{27.6,68},{14,71},{0.01,73}},Ash);
  FRandomStream R(9);for(int32 i=0;i<26;i++){const double A=R.FRandRange(0,6.28f),D=R.FRandRange(4,24);K.B.Box(i%3?TDark:TGlow,FVector(FMath::Cos(A)*D,FMath::Sin(A)*D,72+R.FRandRange(-1,3)),FVector(R.FRandRange(4,11),R.FRandRange(3,6),R.FRandRange(3,6)),i%3?Ash:Hot,60,FRotator(R.FRandRange(-30,30),R.FRandRange(0,180),0));}
  for(int32 i=0;i<9;i++){const double A=i*.698;K.B.Box(TGlow,FVector(FMath::Cos(A)*28.9,FMath::Sin(A)*28.9,44+(i%2)*5),FVector(1.2,3.4,3.4),FColor(255,104,26),60,FRotator(0,FMath::RadiansToDegrees(A),45));}
  Fire=Part<USceneComponent>(Root,Out(0,0));K.Show(Fire);
  for(int32 i=0;i<2;i++)if(auto Flame=TorchFlame(Fire,FVector(i*5-3,i*7-4,36-i*6))){Flame->SetRelativeScale3D(FVector(1.15,1.15,1.35-i*.3));Flame->SetRelativeRotation(FRotator(0,i*40,0));}
  Glow=Bulb(Fire,FVector(0,0,112),FColor(255,138,56),1500,9000);Glow->SetSourceRadius(16);Glow->SetVolumetricScatteringIntensity(1.6f);Glow->SetCastShadows(true);ContactShadow(Glow,12);}
 const auto Spotlight=[&](FVector At,FVector To,FLinearColor C,float Power,float Radius,float Cone,float Haze){
  auto L=Part<USpotLightComponent>(Root,At);L->SetWorldRotation((To-At).Rotation());L->SetLightColor(C);L->SetIntensity(Power);L->SetAttenuationRadius(Radius);L->SetOuterConeAngle(Cone);L->SetInnerConeAngle(Cone*.4f);L->SetSourceRadius(20);L->SetVolumetricScatteringIntensity(Haze);L->SetCastShadows(false);return L;};
 Rim=Spotlight(Out(620,300,330),Out(290,60,110),Spot.Back,26000,1100,38,.5f);Face=Spotlight(Out(20,-160,210),Out(300,70,120),FLinearColor(1,.80f,.62f),5200,700,32,0);
 // Light behind the infected turns them into shapes in the haze.
 Spotlight(Out(2900,-120,420),Out(900,40,40),Spot.Back,150000,4200,42,3.f);
 for(int32 i=0;i<3;i++){static const FVector From[]={{70,-130,250},{60,190,150},{330,40,270}};Lights[i]=Spotlight(Out(From[i].X,From[i].Y,From[i].Z),Out(190,0,140),i==1?FLinearColor(.55f,.68f,1):i==2?Spot.Back:FLinearColor(1,.86f,.70f),i==2?9000:i==1?2200:6200,700,34,0);Lights[i]->SetVisibility(false);}
 static const int32 Guns[]={5,3,2,5,3,5,2,3};for(int32 i=0;i<8;i++)Recruit(i,(Lit::Prefs().Look+(i%4?4-i%4:0))%LookCount,Guns[i]);
 // Fields and Tompkins wait out of sight from the start: their skin takes some seconds to get ready the first time.
 for(int32 i=0;i<2;i++)Recruit(Mates+i,100+(i?Story::Tompkins:Story::Fields),Guns[i]);
 // Shapes a long way off, wandering.
 FRandomStream R(41+Map);const int32 Kinds[]={Shambler,Shambler,Limper,Shambler,Walker,Shambler,Limper};
 for(int32 i=0;i<UE_ARRAY_COUNT(Kinds);i++){
  const FVector At=Out(1500+i*210+R.FRandRange(-80,80),(i%2?1:-1)*R.FRandRange(60,190+60*i)+40,90);const FRotator Turn(0,Heading+180+R.FRandRange(-70,70),0);
  auto Z=GetWorld()->SpawnActorDeferred<AHollow>(AHollow::StaticClass(),FTransform(Turn,At),this,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);if(!Z)continue;
  Z->SetReplicates(false);Z->Kind=Kinds[i];Z->Variation=R.RandHelper(9999);Z->FinishSpawning(FTransform(Turn,At));Z->SetActorTickEnabled(false);Z->SetActorEnableCollision(false);
  auto& F=Far.AddDefaulted_GetRef();F.Body=Z;F.At=At-FVector(0,0,90);F.Way=Turn.Vector();F.Speed=R.FRandRange(.55f,.85f);F.Frame=R.FRandRange(0,60);
  if(auto A=Cast<UInfectedAnim>(Z->Mesh->GetAnimInstance())){A->Want.Clip=i%4;A->Want.Frame=F.Frame;A->Want.Fade=1;}
 }
 Player->BlackwoodPresentation=true;Player->ApplyPresentation();Player->ShadowLights(Set);PresentationCVar(TEXT("r.Shadow.Virtual.AllowScreenOverflowMessages"),0);
 Frame(100);UE_LOG(LogTemp,Display,TEXT("STAGE %s ready in %.2fs"),Maps[Map],FPlatformTime::Seconds()-Start);
}
// Works with and without Face.h having MakeCast.
template<class T> static auto CastFor(T* M,uint8 Who,int)->decltype(MakeCast(M,Who)){return MakeCast(M,Who);}
template<class T> static bool CastFor(T*,uint8,long){return false;}
void AMenuStage::Dress(int32 i,int32 Look){auto& S=Crew[i];auto M=S.Mesh.Get();if(!M||S.Look==Look||Look<0)return;
 // 100 and up are the people of the campaign. Nobody stands in for them: without their own model the place stays empty.
 if(Look>=100?CastFor(M,uint8(Look-100),0):MakeSurvivor(M,Look)){const bool First=S.Look<0;S.Look=Look;Carry(S,Look);if(!First)Place(i,S.At,S.Yaw);}}
void AMenuStage::Recruit(int32 i,int32 Look,int32 Weapon){
 auto& S=Crew.AddDefaulted_GetRef();const auto Root=Set->GetRootComponent();auto Mesh=Part<USkeletalMeshComponent>(Root);S.Mesh=Mesh;S.Weapon=Weapon;S.Seed=i*7.3f;Dress(i,Look);Mesh->SetVisibility(false,true);
 auto Gun=Part<USceneComponent>(Root);Read(FString::Printf(TEXT("Carry%d"),Weapon),Gun);Gun->SetVisibility(false,true);S.Gun=Gun;
}
// Held low across the body, muzzle down and to the left; a pistol sits closer in both hands.
void AMenuStage::Carry(FSurvivor& S,int32 Look){
 S.Hold=LowHold(S.Weapon,Look>1&&Look<100);auto A=Cast<UInfectedAnim>(S.Mesh->GetAnimInstance());if(!A)return;auto& W=A->Want;W.Plant=false;W.Jaw=0;W.Clip=ClipNamed(TEXT("Soldier_Ready"));W.Fade=1;TakeHold(W,S.Hold,S.Weapon);
}
void AMenuStage::Place(int32 i,const FVector& At,float Yaw){auto& S=Crew[i];S.At=At;S.Yaw=Yaw;if(auto M=S.Mesh.Get()){const auto Rig=FRig::For(M->GetSkeletalMeshAsset());M->SetWorldLocationAndRotation(At,FRotator(0,Yaw-(Rig?Rig->Face.Rotator().Yaw:0),0));}}
void AMenuStage::Show(EShot To){
 if(Shot==To&&Clock>0)return;Shot=To;const bool Item_=To==Bench;
 for(auto L:Lights)if(L)L->SetVisibility(Item_);if(Piece&&!Item_)Piece->SetVisibility(false,true);if(!Item_)Item=-1;
 if(Fire)Fire->SetWorldLocation(To==Squad?Out(500,-330):Item_?Out(430,-150):To==Pair?Out(545,92):To==Mirror?Out(470,-120):Out(305,14));
 if(To==Camp||To==Clear){for(int32 i=0;i<Crew.Num();i++){Crew[i].Want=i==0;Crew[i].Ready=false;}Place(0,Out(278,78),Heading+180-20);}
 if(To==Mirror){for(int32 i=0;i<Crew.Num();i++)Crew[i].Want=i==0;Angle=FVector2D(24,0);Push=FVector2D::ZeroVector;Place(0,Out(330,70),Heading+180+Angle.X);}
 if(Item_)for(auto& S:Crew)S.Want=false;
 for(int32 i=0;i<Crew.Num();i++){const int32 Man=i-Mates;if(To==Pair||Man>=0){Crew[i].Want=To==Pair&&Man>=0&&Crew[i].Look>=100;Crew[i].Ready=false;}if(To==Pair&&Man>=0)Place(i,Out(Man?396:384,Man?152:26),Heading+180+(Man?-13:9));}
 Frame(100);
}
void AMenuStage::Muster(const TArray<FMate>& Who){
 // Shoulder to shoulder from the middle outward, so a small group still stands together; the ends are a step further back.
 const int32 N=FMath::Min(Who.Num(),Mates);
 for(int32 i=0;i<Mates&&i<Crew.Num();i++){
  auto& S=Crew[i];const bool In=i<N&&Who[i].In;S.Ready=In&&Who[i].Ready;if(i>=N){S.Want=false;continue;}
  const int32 Slot=(N-1)/2+(i%2?(i+1)/2:-i/2);const double Side=N<=2?i*145-20:(Slot-(N-1)*.5)*94;const FVector At=N<=2?Out(430,Side):Out(640+FMath::Abs(Side)*.10+(Slot%2)*12,Side);
  if(Who[i].Look>=0)Dress(i,Who[i].Look);
  if(!S.At.Equals(At,1))Place(i,At,Heading+180-float(Side)*.05f+(i%3-1)*7);S.Want=In;
 }
}
FVector AMenuStage::Crown(int32 i) const{if(Shot==Pair)i+=Mates;return Crew.IsValidIndex(i)?Crew[i].At+FVector(0,0,196):Mark;}
void AMenuStage::Exhibit(int32 Which){
 if(Which>13)Which-=13; // a gun upgrade is shown on its gun
 const int32 Pick=Lit::CareerChosen(Lit::Pistols)*100+Lit::CareerChosen(Lit::Finishes);if(Item==Which&&Own==Pick)return;Item=Which;Own=Pick;if(Piece){TArray<USceneComponent*> Old;Piece->GetChildrenComponents(true,Old);for(auto C:Old)C->DestroyComponent();Piece->DestroyComponent();}
 Piece=Part<USceneComponent>(Set->GetRootComponent(),Out(190,0,140));Angle=FVector2D(Which<5?-28:155,6);Push=FVector2D::ZeroVector;auto Inner=Part<USceneComponent>(Piece);
 if(Which>8)return; // perks have an icon on the page instead
 if(Which==0)Pickaxe(Set,Inner,FTransform::Identity);
 else if(Which<5){int32 Gun=Slots5[FMath::Clamp(Which,0,4)];if(const int32 Side=Lit::CareerChosen(Lit::Pistols);Gun==2&&Side>0)Gun=20+Side;Read(FString::Printf(TEXT("Carry%d"),Gun),Inner); // your own pistol, in your own finish
  TArray<USceneComponent*> Pieces;Inner->GetChildrenComponents(true,Pieces);for(auto C:Pieces)if(auto Solid=Cast<UMeshComponent>(C))Lit::Wear(this,Solid,Lit::CareerChosen(Lit::Finishes));}
 else{
  FKeepsake K(Set,Inner);auto& B=K.B;const FColor Brass(214,158,74),Dull(150,104,48),Copper(190,102,58),Dark(46,47,46),Canvas(92,94,70),Strap(62,64,48);
  if(Which==5)for(int32 i=0;i<5;i++){ // rifle rounds, larger than life
   const FVector P((i-2)*13,(i%2)*7-3,0);K.Turn(TGlass,P,{{0.01,0},{4.2,0},{4.6,.5},{4.6,1.8}},Brass);K.Turn(TGlass,P,{{4.6,1.8},{3.8,2.4},{3.8,3.4},{4.6,4}},Dull);K.Turn(TGlass,P,{{4.6,4},{4.5,14},{4.3,25}},Brass);K.Turn(TGlass,P,{{4.3,25},{4.1,26},{2.8,28.6},{2.6,29.6}},Brass);K.Turn(TGlass,P,{{2.6,29.6},{2.6,34},{2.3,34.1}},Brass);
   K.Turn(TGlass,P,{{2.3,34},{2.25,36},{2.05,38.5},{1.7,41},{1.2,43.3},{.6,45},{.01,45.6}},Copper);}
  else if(Which==6){ // two magazines taped together
   for(int32 s:{-1,1}){const auto Bow=[](double Z){return .012*Z*Z;};const auto At=[&](double X,double Y,double Z){return FVector(s*5.1+X,Y+Bow(Z)-4,Z*s);};
    for(int32 f=0;f<4;f++)B.Drape(TGlass,6,16,[&](int i,int j){const double a=FMath::Clamp(i/6.,0.,1.)*2-1,Z=-22+44*FMath::Clamp(j/16.,0.,1.),q=a*s;return f==0?At(4.2,q*7.2,Z):f==1?At(-4.2,-q*7.2,Z):f==2?At(-q*4.2,7.2,Z):At(q*4.2,-7.2,Z);},Dark,60);
    for(int32 e:{-1,1})for(int32 k=0;k<4;k++)K.Pad(TDark,At(0,-7.2+(k*3.3),0)+FVector(0,0,0),FVector(9.1,1.1,40),FColor(34,35,35),10);
    {const FVector C=At(0,0,-22.8);B.Box(TDark,C,FVector(9.6,16,1.8),FColor(28,28,28),60);}
    for(int32 r=0;r<2;r++){const FVector C=At(r?1.4:-1.2,0,23+r*2.2);B.Tube(TGlass,C+FVector(0,6,0),C-FVector(0,3,0),1.7f,1.7f,24,Brass);B.Tube(TGlass,C-FVector(0,3,0),C-FVector(0,5,0),1.7f,1.f,24,Brass,false);B.Tube(TGlass,C-FVector(0,5,0),C-FVector(0,8.4,0),1.f,.3f,24,Copper);}}
   for(int32 k:{-1,1})K.Pad(TCloth,FVector(0,-1.4,k*8),FVector(20.4,19,6),FColor(120,116,106),26);}
  else if(Which==7){ // plate carrier
   for(int32 s:{-1,1}){const double Y=s*9;K.Pad(TCloth,FVector(0,Y,0),FVector(39,7,48),Canvas,7,.34f);for(int32 r=0;r<(s<0?2:5);r++)K.Pad(TCloth,FVector(0,Y+s*3.4,(s<0?5:-15)+r*6.6),FVector(s<0?29-r*3:33-r*2,1.1,2.6),Strap,12);}
   for(int32 e:{-1,1}){for(int32 k=0;k<7;k++){const double A=(k-3)*.42;K.Pad(TCloth,FVector(e*11,FMath::Sin(A)*9,22+FMath::Cos(A)*4.4),FVector(6.6,4.4,3.4),Strap,6);}for(int32 k=0;k<3;k++)K.Pad(TCloth,FVector(e*18.2,(k-1)*5.4,-11),FVector(4,6.4,13),Strap,6);}
   for(int32 k=-1;k<2;k++){K.Pad(TCloth,FVector(k*11.6,-14.6,-10),FVector(10.6,8,19),FColor(104,106,80),7);K.Pad(TCloth,FVector(k*11.6,-16.4,-3.4),FVector(11,6.4,8),FColor(84,86,64),7);K.Pad(TDark,FVector(k*11.6,-19.8,-5.6),FVector(2.6,1.2,3.4),Dark,6);}
   K.Pad(TCloth,FVector(-4.6,-13.4,15.4),FVector(13,1.5,5),FColor(168,158,132),14);}
  else{ // first aid box: a white cross on green
   const FColor Green(44,104,70),White(226,222,208);K.Pad(TDark,FVector(0,0,-6),FVector(46,20,23),Green,18);K.Pad(TDark,FVector(0,0,10),FVector(47,21,10),FColor(52,118,80),16);B.Box(TDark,FVector(0,0,5.2),FVector(44.6,19,1.2),FColor(18,30,22),60);
   for(int32 s:{-1,1}){K.Pad(TDark,FVector(0,s*10,-6.4),FVector(14.5,1.2,4.8),White,20);K.Pad(TDark,FVector(0,s*10.05,-6.4),FVector(4.8,1.2,14.5),White,20);}
   for(int32 e:{-1,1}){K.Pad(TGlass,FVector(e*15.5,-10.4,5),FVector(4.6,2,7.4),FColor(168,168,160),8);B.Tube(TGlass,FVector(e*8,0,14.6),FVector(e*7.4,0,18.6),1.1f,1.1f,20,FColor(120,120,116));}B.Tube(TDark,FVector(-8,0,19),FVector(8,0,19),1.7f,1.7f,24,Dark);
   K.Turn(TCloth,FVector(32,-2,-17.4),{{5.6,0},{6,.6},{6,9.4},{5.6,10}},White);K.Turn(TCloth,FVector(32,-2,-17.4),{{5.6,10},{3,10.2},{1.6,9.8},{.01,9.6}},FColor(196,190,174));}
  K.Show(Inner);
 }
 // Centre it on its own middle, at one size on screen.
 FBox Bound(ForceInit);TArray<USceneComponent*> All;Inner->GetChildrenComponents(true,All);
 for(auto C:All)if(auto P=Cast<UProceduralMeshComponent>(C)){P->SetCastShadow(true);for(int32 i=0;i<P->GetNumSections();i++)for(const auto& V:P->GetProcMeshSection(i)->ProcVertexBuffer)Bound+=P->GetRelativeTransform().TransformPosition(V.Position);}
 else if(auto Solid=Cast<UStaticMeshComponent>(C))if(Solid->GetStaticMesh()&&Which<5){Solid->SetCastShadow(true);Bound+=Solid->GetStaticMesh()->GetBoundingBox().TransformBy(Solid->GetRelativeTransform());}
 UE_LOG(LogTemp,Display,TEXT("STAGE piece %d is %s"),Which,*Bound.GetSize().ToString());
 if(Bound.IsValid){const FVector S=Bound.GetSize();const double K=FMath::Min3(92/FMath::Max(1.,S.X),62/FMath::Max(1.,S.Z),3.2);Piece->SetRelativeScale3D(FVector(K));Inner->SetRelativeLocation(-Bound.GetCenter());}
}
void AMenuStage::Spin(FVector2D By){Push=FVector2D(-By.X*18,By.Y*14);}
void AMenuStage::Pose(FSurvivor& S,float D){
 auto M=S.Mesh.Get();auto G=S.Gun.Get();if(!M||!G)return;
 S.In=FMath::FInterpConstantTo(S.In,S.Want?1.f:0.f,D,S.Want?4.f:8.f);const bool On=S.Want;if(M->IsVisible()!=On)M->SetVisibility(On,true);
 const bool Held=On&&M->SceneProxy;if(S.Held!=Held){S.Held=Held;G->SetVisibility(Held,true);}if(!On)return; // no gun hangs in the air before its man can be drawn
 if(auto A=Cast<UInfectedAnim>(M->GetAnimInstance())){
  auto& W=A->Want;const auto& All=Clips();if(All.IsValidIndex(W.Clip)){W.Frame+=D*30*.42f;if(W.Frame>=All[W.Clip].Frames)W.Frame-=All[W.Clip].Frames;}
  // Watching the dark: slow looks from side to side, held for a while, and steady breathing.
  const float T=Clock+S.Seed,Look=FMath::PerlinNoise1D(T*.11f)*70,Breath=FMath::Sin(T*1.5f);S.Gaze=FMath::FInterpTo(S.Gaze,FMath::Clamp(Look,-34.f,34.f),D,1.6f);
  W.Torso=FQuat4f(FRotator3f(1+Breath*.8f+(S.Ready?2:0),S.Gaze*.16f,0));W.Skull=FQuat4f(FRotator3f(-3-Breath*.5f,S.Gaze*.7f,S.Gaze*.05f));
 }
 G->SetWorldTransform(FTransform(S.Hold.GetRotation(),S.Hold.GetLocation())*ChestOf(M));
}
void AMenuStage::Frame(float D){
 const bool Still=Lit::Calm();const float T=Still?0:Clock;FVector At,To;float Wide=60;
 if(Shot==Squad){const bool Few=Crew.IsValidIndex(2)&&!Crew[2].Want&&Crew[1].At.Equals(Out(430,125),2);At=Out(Few?-10:-20,0,Few?138:142);To=Out(640,0,Few?122:116);Wide=62;}
 else if(Shot==Pair){At=Out(-6,0,150);To=Out(390,0,106);Wide=60;}
 else if(Shot==Mirror){At=Out(-30,0,112);To=Out(330,0,92);Wide=60;}
 else if(Shot==Bench){At=Out(0,0,146);To=Out(190,0,139);Wide=60;}
 else{At=Out(0,0,146);To=Out(300,0,139);Wide=60;}
 // A slow drift, as if someone were holding the camera and trying to stay quiet.
 At+=FRotator(0,Heading,0).RotateVector(FVector(6*FMath::Sin(T*.11f),13*FMath::Sin(T*.083f+1),3.5f*FMath::Sin(T*.137f)));
 FRotator Turn=(To-At).Rotation();Turn.Pitch+=.35f*FMath::Sin(T*.21f);Turn.Yaw+=.5f*FMath::Sin(T*.13f+2);Turn.Roll=.35f*FMath::Sin(T*.09f);
 const float K=D>1||Still?1:1-FMath::Exp(-3.2f*D);CamAt=FMath::Lerp(CamAt,At,K);CamTurn=FQuat::Slerp(CamTurn.Quaternion(),Turn.Quaternion(),K).Rotator();
 Eye->SetWorldLocationAndRotation(CamAt,CamTurn);
 // The engine keeps the height of the view, so squarer screens need a wider one to fit the same width.
 FVector2D Size(16,9);if(GEngine&&GEngine->GameViewport)GEngine->GameViewport->GetViewportSize(Size);const double Narrow=Size.X>0?FMath::Clamp(Size.Y/Size.X*16/9,1.,1.8):1;
 Eye->SetFieldOfView(float(FMath::RadiansToDegrees(2*FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Wide*.5))*Narrow))));
 if(auto P=Mine.Get()){
  auto& PP=Eye->PostProcessSettings;PP=P->Eye->PostProcessSettings;PP.WeightedBlendables.Array.Reset();PP.bOverride_VignetteIntensity=true;PP.VignetteIntensity=.35f;
  PP.bOverride_DepthOfFieldFocalDistance=PP.bOverride_DepthOfFieldFstop=PP.bOverride_DepthOfFieldSensorWidth=true;PP.DepthOfFieldFocalDistance=P->GraphicsPreset==0?0.f:Shot==Squad?650.f:Shot==Bench?188.f:Shot==Mirror?366.f:Shot==Pair?400.f:284.f;PP.DepthOfFieldFstop=Shot==Bench?2.f:2.8f;PP.DepthOfFieldSensorWidth=Shot==Bench?48:36;
  PP.MotionBlurAmount=0;PP.AutoExposureBias+=.25f;
 }
}
void AMenuStage::Tick(float D){
 Super::Tick(D);if(!Set)return;Clock+=FMath::Min(D,.1f);
 if(Shot!=Squad&&Shot!=Pair)Dress(0,Lit::Prefs().Look);
 if(Shot==Mirror&&Crew.Num()){Push*=FMath::Exp(-4*D);Angle.X+=Push.X*D*3.2;Place(0,Crew[0].At,Heading+180+Angle.X);}
 for(auto& S:Crew)Pose(S,D);
 for(auto& F:Far){
  auto Z=F.Body.Get();if(!Z)continue;auto A=Cast<UInfectedAnim>(Z->Mesh->GetAnimInstance());const auto Rig=FRig::For(Z->Mesh->GetSkeletalMeshAsset());if(!A||!Rig||!Clips().IsValidIndex(A->Want.Clip))continue;
  const auto& C=Clips()[A->Want.Clip];A->Want.Frame+=D*30*F.Speed;if(A->Want.Frame>=C.Frames)A->Want.Frame-=C.Frames;F.At+=F.Way*(C.Distance*Rig->Leg*30/C.Frames*F.Speed*D);
  // Turn back before coming close enough to be more than a shape.
  const FVector L=FRotator(0,-Heading,0).RotateVector(F.At-Mark);const double Edge=L.X*.42;FVector Home=FVector::ZeroVector;if(L.X<1400)Home.X=1;if(L.X>2700)Home.X=-1;if(L.Y>Edge)Home.Y=-1;if(L.Y<-Edge)Home.Y=1;
  if(!Home.IsZero())F.Way=FMath::VInterpNormalRotationTo(F.Way,FRotator(0,Heading,0).RotateVector(Home).GetSafeNormal(),D,16);
  Z->Mesh->SetWorldLocationAndRotation(F.At,FRotator(0,F.Way.Rotation().Yaw-Rig->Face.Rotator().Yaw,0));
 }
 const float Heat=Lit::Calm()?1.f:1+.13f*FMath::Sin(Clock*13)+.09f*FMath::Sin(Clock*29.7f)+.24f*FMath::PerlinNoise1D(Clock*4);if(Glow)Glow->SetIntensity((Shot==Squad?16000:9000)*Heat);
 // Fields and Tompkins: warm from between them, the side of the fire, as far from one face as from the other, and a cool edge from behind.
 if(Rim&&Face){const bool Wide=Shot==Squad||Shot==Pair;const bool Whole=Shot==Mirror;Rim->SetWorldLocation(Shot==Pair?Out(700,300,330):Wide?Out(1120,260,420):Out(620,300,330));Rim->SetWorldRotation(((Shot==Pair?Out(392,110,150):Wide?Out(620,0,110):Out(290,60,110))-Rim->GetComponentLocation()).Rotation());Rim->SetOuterConeAngle(Wide?58:38);Rim->SetIntensity(Shot==Pair?40000:Wide?60000:26000);
  Face->SetWorldLocation(Shot==Pair?Out(180,100,210):Wide?Out(60,-120,330):Whole?Out(40,-190,230):Out(20,-160,210));Face->SetWorldRotation(((Shot==Pair?Out(392,92,158):Wide?Out(640,0,110):Whole?Out(330,70,95):Out(300,70,120))-Face->GetComponentLocation()).Rotation());Face->SetOuterConeAngle(Wide?44:Whole?40:32);Face->SetAttenuationRadius(Wide?1300:700);Face->SetIntensity(Shot==Bench?0:(Shot==Pair?8800:Wide?21000:Whole?15000:7000)*(.85f+.15f*Heat));}
 if(Shot==Bench&&Piece){Push*=FMath::Exp(-4*D);Angle+=Push*D*3.2;if(Push.IsNearlyZero(4)&&!Lit::Calm())Angle.X+=D*9;Angle.Y=FMath::Clamp(Angle.Y,-55.,55.);Piece->SetWorldRotation(FRotator(0,Heading,0).Quaternion()*FQuat(FVector::RightVector,FMath::DegreesToRadians(Angle.Y))*FRotator(0,90+Angle.X,0).Quaternion());}
 Frame(D);
 if(auto P=Mine.Get())if(Set->Air.IsValid()){Set->Air->Watch=CamAt;Set->Air->Tick(Set,P,D);}
}
void AMenuStage::EndPlay(const EEndPlayReason::Type Reason){
 if(Reason==EEndPlayReason::Destroyed)if(auto P=Mine.Get())P->BlackwoodPresentation=false; // the match sets up its own look
 for(auto& F:Far)if(auto Z=F.Body.Get())Z->Destroy();
 if(Set){if(Set->Air.IsValid())Set->Air->Hush();Set->Destroy();}
 Super::EndPlay(Reason);
}
