// The air of every place: how much of it stands between near and far, what the lamps do in it, and what falls and drifts through it.
// Included by Ward.cpp after Atmosphere.inl. Ward.cpp calls AirMake once a district stands and AirStep after the atmosphere's own tick.
// The materials are made by Pipeline/Air/air.py. Without them the older rain, snow and dust stay as they were.
//
// Three parts:
//  FRoofs    a small map of what is overhead around the viewer, filled by a few traces a frame. Rain, snow and ash ask it in the
//            vertex shader where they have to stop, so nothing falls indoors and it still falls outside the window.
//  FAirSet   the fog, sky light and haze of a place: one for each map, one for indoors, one for each scene that wants its own.
//  FWeather  what moves: rain, splashes, run-off, snow, ash, ground drift, dust in the beams.
// lit.Air 0 shows the air as it was, 1 the new one, 2 the new one in scenes and the old one in play, at any moment and from the same camera.
// From 8 on it names towns, whose numbers are added up: 8 Skybreak, 16 Harrow Street, 32 Pinewood, 64 Rockledge, 256 the hotel. They have the new air in play and in scenes, the others the old one. lit.AirHold 1 keeps the storm from changing.
static TAutoConsoleVariable<int32> AirOn(TEXT("lit.Air"),0,TEXT("0 the air as it was before, 1 the new one, 2 the new one in scenes only, from 8 on the towns that have it: 8 + 16 + 32 + 64 + 256")); // the number before the text is what players get: 0 until pictures and frame rate have been approved
static TAutoConsoleVariable<float> AirHold(TEXT("lit.AirHold"),-1,TEXT("for comparisons: 0 to 1 holds the whiteout there and keeps lightning away, -1 lets the weather be")),
 AirFog(TEXT("lit.AirFog"),1,TEXT("times the thickness of the fog")),AirGlow(TEXT("lit.AirGlow"),1,TEXT("times the light the distance takes from the sky")),AirFall(TEXT("lit.AirFall"),1,TEXT("times rain, snow and ash")),AirDust(TEXT("lit.AirDust"),1,TEXT("times the dust"));
static UMaterialInterface* AirMaterial(const TCHAR* Name){return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Night/Air/%s.%s"),Name,Name),nullptr,LOAD_NoWarn);}
// ---- what is overhead ------------------------------------------------------------------------------
struct FRoofs {
 static constexpr int32 N=128;static constexpr double Cell=50,Open=-100000; // the same numbers are in air.py
 struct FEdge {FVector2f P,Along;float Top=0,Foot=0,Flow=0,Seed=0;};
 TStrongObjectPtr<UTexture2D> Picture,Lines;TArray<float> High;TArray<FIntPoint> Holds;TArray<FIntPoint> Round;TArray<FEdge> Edges;TMap<FIntVector,float> Lip;
 FIntPoint Mid=FIntPoint(MAX_int32,0),EdgesFrom=Mid;int32 Next=0,Again=0;bool Dirty=false,Whole=false;double Traced=0;int32 Traces=0;
 static int32 Slot(FIntPoint C){return (C.Y&(N-1))*N+(C.X&(N-1));}
 static FIntPoint Of(double X,double Y){return FIntPoint(FMath::FloorToInt32(X/Cell),FMath::FloorToInt32(Y/Cell));}
 static UTexture2D* Blank(int32 W,int32 H,EPixelFormat F){auto T=UTexture2D::CreateTransient(W,H,F);if(!T)return nullptr;T->SRGB=false;T->NeverStream=true;T->Filter=TF_Nearest;T->AddressX=T->AddressY=TA_Wrap;T->CompressionSettings=TC_HDR;T->UpdateResource();return T;}
 void Make(bool Draw){
  High.Init(float(Open),N*N);Holds.Init(FIntPoint(MAX_int32,MAX_int32),N*N);Round.Reserve(N*N);for(int32 y=-N/2;y<N/2;y++)for(int32 x=-N/2;x<N/2;x++)Round.Add(FIntPoint(x,y));
  Round.Sort([](const FIntPoint& A,const FIntPoint& B){return A.X*A.X+A.Y*A.Y<B.X*B.X+B.Y*B.Y;});if(Draw){Picture.Reset(Blank(N,N,PF_R32_FLOAT));Lines.Reset(Blank(256,2,PF_A32B32G32R32F));}
 }
 // The highest solid thing over a square. The old houses of Rockledge are drawn but not solid: their roofs are in Shelter.
 static inline double Limit=0;
 static inline TOptional<FVector> Cabin; // the helicopter over the hotel: it moves and is not solid, but nobody gets wet in it
 static float Look(UWorld* W,const FAtmosphere& A,FIntPoint C){
  const double X=(C.X+.5)*Cell,Y=(C.Y+.5)*Cell;FHitResult H;float Top=float(Open);if(W->LineTraceSingleByObjectType(H,FVector(X,Y,9500),FVector(X,Y,-2200),FCollisionObjectQueryParams(ECC_WorldStatic)))Top=float(H.ImpactPoint.Z);
  if(Limit>0&&FMath::Max(FMath::Abs(X),FMath::Abs(Y))>Limit)Top=float(Open); // the wall round Skybreak and Pinewood stops players, not snow
  if(Cabin&&FMath::Abs(X-Cabin->X)<165&&FMath::Abs(Y-Cabin->Y)<165&&Top<Cabin->Z+235)Top=float(Cabin->Z+235);
  if(A.Shelter.Num()&&Top<430&&A.Shelter.Contains(FAtmosphere::Square(X,Y)))Top=430;return Top>Open?Top+3.3f:Top; // streets and squares are drawn up to three centimetres above what is solid
 }
 float At(double X,double Y) const{const FIntPoint C=Of(X,Y);const int32 S=Slot(C);return Holds.IsValidIndex(S)&&Holds[S]==C?High[S]:float(Open);}
 bool Over(const FVector& P,double Clear=60) const{return At(P.X,P.Y)>P.Z+Clear;}
 void Shade(const TOptional<FVector>& Now){ // it has moved: the squares it left and the ones it came to are looked at again
  if(Now.IsSet()==Cabin.IsSet()&&(!Now||FVector::DistSquared(*Now,*Cabin)<900))return;for(const auto* P:std::initializer_list<const TOptional<FVector>*>{&Cabin,&Now})if(P->IsSet()){const FIntPoint M=Of((*P)->X,(*P)->Y);for(int32 y=-4;y<=4;y++)for(int32 x=-4;x<=4;x++){const FIntPoint Q=M+FIntPoint(x,y);const int32 S=Slot(Q);if(Holds[S]==Q)Holds[S]=FIntPoint(MAX_int32,MAX_int32);}}
  Cabin=Now;Whole=false;Next=0;
 }
 void Step(UWorld* W,const FAtmosphere& A,const FVector& Eye,int32 Most){
  const FIntPoint C=Of(Eye.X,Eye.Y);if(C!=Mid){const bool Jump=FMath::Abs(C.X-Mid.X)>24||FMath::Abs(C.Y-Mid.Y)>24||Mid.X==MAX_int32;Mid=C;Next=0;Whole=false;if(Jump)Most=FMath::Max(Most,2400);} // after a cut the nearest twelve metres are there in the same frame
  int32 Left=Most;if(!Whole){for(;Next<Round.Num()&&Left>0;Next++){const FIntPoint Q=Mid+Round[Next];const int32 S=Slot(Q);if(Holds[S]==Q)continue;High[S]=Look(W,A,Q);Holds[S]=Q;Dirty=true;Left--;Traces++;}
   if(Next>=Round.Num())Whole=true;else for(int32 i=Next;i<Round.Num();i++){const FIntPoint Q=Mid+Round[i];const int32 S=Slot(Q);if(Holds[S]!=Q&&High[S]!=float(Open)){High[S]=float(Open);Dirty=true;}}} // not looked at yet: open sky, and never the roof of the far side
  for(int32 i=0;i<FMath::Min(6,Left);i++){Again=(Again+1)%Round.Num();const FIntPoint Q=Mid+Round[Again];const int32 S=Slot(Q);if(Holds[S]!=Q)continue;const float Now=Look(W,A,Q);if(FMath::Abs(Now-High[S])>2){High[S]=Now;Dirty=true;}} // gates open and things fall
  if(!Dirty||!Picture.IsValid())return;Dirty=false;Send(Picture.Get(),N,N,4,High.GetData());
 }
 static void Send(UTexture2D* T,int32 W,int32 H,int32 Size,const void* From){
  const int32 Bytes=W*H*Size;auto Copy=static_cast<uint8*>(FMemory::Malloc(Bytes));FMemory::Memcpy(Copy,From,Bytes);auto R=new FUpdateTextureRegion2D(0,0,0,0,W,H);
  T->UpdateTextureRegions(0,1,R,W*Size,Size,Copy,[](uint8* D,const FUpdateTextureRegion2D* Q){FMemory::Free(D);delete Q;});
 }
 // Where a roof ends and the ground lies well below it, water runs off. The edge is found to a few centimetres, once for each square.
 void Gutters(UWorld* W,const FVector& Eye){
  if(!Lines.IsValid()||!Whole||(EdgesFrom-Mid).SizeSquared()<36)return;EdgesFrom=Mid;Edges.Reset();int32 Fresh=0;if(Lip.Num()>6000)Lip.Reset();
  for(int32 i=0;i<Round.Num()&&Edges.Num()<256&&Round[i].SizeSquared()<48*48;i++){
   const FIntPoint Q=Mid+Round[i];const float Top=High[Slot(Q)];if(Top<Eye.Z-700||Top>Eye.Z+1900)continue;
   static const FIntPoint Ways[]={{1,0},{-1,0},{0,1},{0,-1}};for(const auto& D:Ways){
    const float Foot=At((Q.X+D.X+.5)*Cell,(Q.Y+D.Y+.5)*Cell),Back=At((Q.X-D.X+.5)*Cell,(Q.Y-D.Y+.5)*Cell);
    if(Foot<=Open||Top-Foot<190||FMath::Abs(Back-Top)>45)continue; // the top of a wall or a fence holds no water
    const FIntVector Key(Q.X,Q.Y,D.X*2+D.Y+8);float Out;if(const float* Was=Lip.Find(Key))Out=*Was;else{if(Fresh++>160){EdgesFrom=FIntPoint(MAX_int32/2,0);break;}double In=0,Far=Cell;for(int32 k=0;k<4;k++){const double M=(In+Far)*.5,X=(Q.X+.5)*Cell+D.X*M,Y=(Q.Y+.5)*Cell+D.Y*M;FHitResult H;const bool On=W->LineTraceSingleByObjectType(H,FVector(X,Y,Top+200),FVector(X,Y,Top-60),FCollisionObjectQueryParams(ECC_WorldStatic));(On?In:Far)=M;}Out=Lip.Add(Key,float(In)+2);}
    FRandomStream R(Q.X*7919+Q.Y*104729+D.X*13+D.Y*31);FEdge E;E.P=FVector2f(float((Q.X+.5)*Cell+D.X*Out),float((Q.Y+.5)*Cell+D.Y*Out));E.Along=FVector2f(D.Y,D.X);E.Top=Top-4;E.Foot=Foot;E.Flow=R.FRand()<.16f?1.f:R.FRandRange(.05f,.34f);E.Seed=R.FRand();Edges.Add(E);if(Edges.Num()>=256)break;
   }
  }
  TArray<FVector4f> D;D.SetNumZeroed(512);for(int32 i=0;i<Edges.Num();i++){const auto& E=Edges[i];D[i]=FVector4f(E.P.X,E.P.Y,E.Top,E.Foot);D[256+i]=FVector4f(E.Along.X,E.Along.Y,E.Flow,E.Seed);}Send(Lines.Get(),256,2,16,D.GetData());
 }
};
// ---- what stands in it -----------------------------------------------------------------------------
struct FAirSet {
 float Thick=.041f,Fall=.36f,Start=440,Reach=8200,Phase=.48f,Soak=1;FColor White=FColor::White; // density, how fast it thins upwards, where it begins, how far lamps light it, how much it throws forward, its share for the lamps
 FLinearColor Glow=FLinearColor::Black,Tint=FLinearColor::White;                                // light of its own, and what it takes from the sky behind it
 float Low=.02f,LowFall=2,SkyIn=1,MoonIn=1;                                                     // a second layer on the ground; how much of the sky and the moon stands in it near the camera
 float Bank=.001f,BankHigh=260;                                                                 // clouds and holes in it
 static FAirSet Mix(const FAirSet& A,const FAirSet& B,float K){
  FAirSet C=A;const auto L=[K](float& X,float Y){X=FMath::Lerp(X,Y,K);};const auto G=[K](float& X,float Y){X=FMath::Exp(FMath::Lerp(FMath::Loge(FMath::Max(X,1e-5f)),FMath::Loge(FMath::Max(Y,1e-5f)),K));};
  G(C.Thick,B.Thick);L(C.Fall,B.Fall);G(C.Start,B.Start);G(C.Reach,B.Reach);L(C.Phase,B.Phase);L(C.Soak,B.Soak);C.White=FMath::Lerp(A.White.ReinterpretAsLinear(),B.White.ReinterpretAsLinear(),K).QuantizeRound();
  C.Glow=FMath::Lerp(A.Glow,B.Glow,K);C.Tint=FMath::Lerp(A.Tint,B.Tint,K);G(C.Low,B.Low);L(C.LowFall,B.LowFall);L(C.SkyIn,B.SkyIn);L(C.MoonIn,B.MoonIn);G(C.Bank,B.Bank);L(C.BankHigh,B.BankHigh);return C;
 }
};
// A density of 1 takes about half the light in ten metres, so .2 is a street in the rain and .02 a clear night.
static FAirSet AirOf(int32 Map){
 FAirSet S;
 if(Map==6){ // Rockledge: rain. Warm round the lamps, cold and dark between them
  S.Thick=.27f;S.Fall=.16f;S.Start=250;S.Reach=7000;S.Phase=.72f;S.Soak=1.25f;S.White=FColor(206,216,230);S.Glow=FLinearColor(.0035f,.0062f,.0115f);S.Tint=FLinearColor(.58f,.80f,1.15f)*.13f;S.Low=.12f;S.LowFall=3.2f;S.SkyIn=.35f;S.MoonIn=.45f;S.Bank=.0011f;S.BankHigh=190;
 }else if(Map==8){ // the city: the same rain, with its light under the clouds
  S.Thick=.25f;S.Fall=.05f;S.Start=300;S.Reach=8000;S.Phase=.70f;S.Soak=1.2f;S.White=FColor(210,216,226);S.Glow=FLinearColor(.0055f,.0064f,.0085f);S.Tint=FLinearColor(.86f,.84f,.92f)*.15f;S.Low=.10f;S.LowFall=3;S.SkyIn=.35f;S.MoonIn=.5f;S.Bank=.0011f;S.BankHigh=420;
 }else if(Map==5){ // Pinewood: the glow lies low, cold ash hangs over it
  S.Thick=.060f;S.Fall=.10f;S.Start=300;S.Reach=9000;S.Phase=.62f;S.Soak=1.3f;S.White=FColor(206,196,186);S.Glow=FLinearColor(.0165f,.0115f,.0082f);S.Tint=FLinearColor(.82f,.56f,.40f)*.30f;S.Low=.14f;S.LowFall=4.5f;S.SkyIn=.35f;S.MoonIn=.8f;S.Bank=.0012f;S.BankHigh=150;
 }else if(Map==3){ // Skybreak: clear and cold, with a little ice in the air and blown snow on the ground
  S.Thick=.050f;S.Fall=.10f;S.Start=400;S.Reach=9000;S.Phase=.60f;S.Soak=1.5f;S.White=FColor(224,234,244);S.Glow=FLinearColor(.011f,.018f,.027f);S.Tint=FLinearColor(.80f,1,1.14f)*.42f;S.Low=.16f;S.LowFall=7;S.SkyIn=.35f;S.MoonIn=.45f;S.Bank=.0010f;S.BankHigh=70;
 }else if(Map==4){ // Harrow Street: damp and dust. What no lamp reaches is black
  S.Thick=.125f;S.Fall=.02f;S.Start=250;S.Reach=6000;S.Phase=.66f;S.Soak=1.25f;S.White=FColor(222,220,206);S.Glow=FLinearColor(.0014f,.0019f,.0018f);S.Tint=FLinearColor(.9f,1,.92f)*.02f;S.Low=.05f;S.LowFall=3;S.SkyIn=.06f;S.MoonIn=0;S.Bank=.0008f;S.BankHigh=230;
 }
 return S;
}
// Behind a door the weather stays outside: the same colours, much less of it, so that the far wall keeps its black.
static FAirSet AirIndoors(FAirSet S,int32 Map){if(Map==4)return S;S.Thick*=Map==8?.16f:Map==6?.85f:.38f;S.Soak*=Map==8?1.2f:1.5f;S.SkyIn*=.2f;S.MoonIn*=1.3f;S.Low=.004f;S.Bank*=Map==8?.06f:.35f;S.Phase=.5f;return S;}
#ifdef CINEMA_READY
// Scenes are seen from close by: there the fog is thicker than in play, and its cells are small because it does not reach far.
static bool AirScene(uint8 Scene,FAirSet& S){
 const auto Room=[&](float Thick,float Bank,FColor White,float Reach){S.Thick=Thick;S.Fall=.01f;S.Start=0;S.Reach=Reach;S.Phase=.35f;S.Soak=1;S.White=White;S.Glow=FLinearColor::Black;S.Tint*=.3f;S.Low=.002f;S.SkyIn=.05f;S.MoonIn=.6f;S.Bank=Bank;S.BankHigh=400;};
 switch(Scene){
 case Story::SLastCall:Room(.24f,.0005f,FColor(226,216,200),2600);return true;                     // the pub: old smoke under warm lamps
 case Story::SPhone:Room(.26f,.0006f,FColor(225,222,212),1800);return true;                       // the booth
 case Story::SShotgun:Room(.22f,.0006f,FColor(222,220,210),2600);return true;
 case Story::SArsenal:Room(.24f,.0006f,FColor(226,214,198),2400);return true;
 case Story::SRadio:case Story::SDeal:Room(.16f,.0003f,FColor(224,230,238),2200);return true;      // the huts on the ice
 case Story::SReunion:Room(.07f,.0001f,FColor(228,222,212),2600);return true;                      // 1204: warm and clean
 case Story::SLobby:case Story::SPart:case Story::SZappp:Room(.10f,.0002f,FColor(224,220,212),4200);return true;
 default:return false;
 }
}
#endif
#ifdef CINEMA_READY
template<class C,class F> static void AirMouths(const AField* S,const F& Each){if constexpr(requires{C::Mouths(S,Each);})C::Mouths(S,Each);} // also builds beside an older Cinema.h
#endif
// ---- what moves ------------------------------------------------------------------------------------
struct FWeather {
 // White breath in the cold, in scenes only: small puffs that leave the mouth with the breath, slow down, widen and are gone in a second and a half.
 struct FBreath {
  static constexpr int32 N=48;struct FPuff {FVector P=FVector::ZeroVector,V=FVector::ZeroVector;float Age=9,Life=1,Size=1,Much=0,Seed=0;} Puffs[N];
  TStrongObjectPtr<UTexture2D> List;TWeakObjectPtr<UProceduralMeshComponent> Mesh;float Due[32]={};int32 Next=0;bool Any=false;
  void Make(USceneComponent* Root){auto Base=AirMaterial(TEXT("M_Breath"));if(!Base)return;List.Reset(FRoofs::Blank(N,2,PF_A32B32G32R32F));auto M=Specks(Root,N,400,95,false,true);auto D=UMaterialInstanceDynamic::Create(Base,M);M->SetMaterial(0,D);D->SetTextureParameterValue(TEXT("Puffs"),List.Get());M->SetVisibility(false);Mesh=M;}
  void Step(const AField* S,const FVector& Eye,bool Film,float D){
   auto M=Mesh.Get();if(!M||!List.IsValid())return;
#ifdef CINEMA_READY
   if(Film)AirMouths<ACinema>(S,[&](uint8 Who,const FVector& At,const FVector& Way,float Out){float& T=Due[Who&31];T-=D*(.35f+Out);if(Out<.07f){T=FMath::Min(T,.02f);return;}if(T>0)return;T=.05f;
    auto& Q=Puffs[Next++%N];Q.Seed=FMath::FRand();Q.P=At+Way*1.5;Q.V=(Way+FMath::VRand()*.16).GetSafeNormal()*FMath::Lerp(32.f,88.f,Out)+FVector(0,0,-5);Q.Age=0;Q.Life=FMath::Lerp(.8f,1.6f,FMath::FRand())*(.7f+.5f*Out);Q.Size=FMath::Lerp(.8f,1.25f,FMath::FRand());Q.Much=.05f+.17f*Out;});
#endif
   bool Now=false;TArray<FVector4f> L;L.SetNumZeroed(N*2);for(int32 i=0;i<N;i++){auto& Q=Puffs[i];if(Q.Age>=Q.Life)continue;Q.Age+=D;const float K=Q.Age/Q.Life;if(K>=1)continue;Now=true;Q.V=Q.V*FMath::Exp(-2.7f*D)+FVector(6,2,9)*D;Q.P+=Q.V*D;
    L[i]=FVector4f(float(Q.P.X),float(Q.P.Y),float(Q.P.Z),Q.Size*(1.6f+15*FMath::Sqrt(Q.Age)));L[N+i]=FVector4f(Q.Much*FMath::SmoothStep(0.f,.08f,K)*FMath::Pow(1-K,1.4f),Q.Seed,Q.Age,0);}
   if(Now||Any)FRoofs::Send(List.Get(),N,2,16,L.GetData());if(Now!=Any)M->SetVisibility(Now);Any=Now;M->SetWorldLocation(Eye);
  }
 } Breath;
 int32 Map=-1;FRoofs Roofs;bool Ready=false,Ours=false,Aboard=false,Draws=false,Shown=false;FAirSet New,In,Old,Last;int32 Level=-1;float SkyWas=1,MoonWas=1,BankWas=.001f,Poll=0,Hot=0,Seen=-1;uint8 Scene=0;float InScene=0;FAirSet Stage;FAtmosphere* Mood=nullptr;
 struct FLayer {TWeakObjectPtr<UProceduralMeshComponent> Mesh;TWeakObjectPtr<UMaterialInstanceDynamic> Look;float Full=1;uint8 Kind=0;FVector Box;float Inner=0;};TArray<FLayer> Layers;enum EKind:uint8 {Rains,Lands,Runs,Flakes,Motes,Drifts};
 TWeakObjectPtr<UPrimitiveComponent> Sky;TWeakObjectPtr<UMaterialInstanceDynamic> SkyNew;TWeakObjectPtr<UMaterialInterface> SkyOld;float SkyFlash=0;TWeakObjectPtr<UStaticMeshComponent> Ring;TWeakObjectPtr<UMaterialInstanceDynamic> RingLook;float RingFlash=-1;TArray<TWeakObjectPtr<UProceduralMeshComponent>> Before;TWeakObjectPtr<USceneComponent> Rings;TArray<TWeakObjectPtr<USpotLightComponent>> Spots;
 UMaterialInstanceDynamic* Add(USceneComponent* Root,const TCHAR* Look,EKind Kind,int32 Count,const FVector& Box,float Full,int32 Seed){
  auto Base=AirMaterial(Look);if(!Base)return nullptr;auto M=Specks(Root,Count,FMath::Max3(Box.X,Box.Y,Box.Z)*.75f,Seed,true);auto D=UMaterialInstanceDynamic::Create(Base,M);M->SetMaterial(0,D);M->SetMaterial(2,D);M->SetVisibility(false);
  if(Kind!=Runs)D->SetVectorParameterValue(TEXT("Box"),FLinearColor(Box));if(Kind!=Motes&&Kind!=Runs&&Roofs.Picture.IsValid())D->SetTextureParameterValue(TEXT("Roofs"),Roofs.Picture.Get());if(Kind==Runs&&Roofs.Lines.IsValid())D->SetTextureParameterValue(TEXT("Edges"),Roofs.Lines.Get());
  FLayer L;L.Mesh=M;L.Look=D;L.Full=Full;L.Kind=Kind;L.Box=Box;Layers.Add(L);return D;
 }
 // Corners at one place; the material reads from UV1 and UV2 where each one belongs.
 static UProceduralMeshComponent* Specks(USceneComponent* Root,int32 Count,float Reach,int32 Seed,bool Halves=false,bool Counted=false){ // Halves: the larger part is a section of its own, which Low leaves out
  FRandomStream R(Seed);TArray<FVector> P,N;TArray<FVector2D> UV,A,B;TArray<int32> I;const int32 V=Count*4;P.Reserve(V);N.Reserve(V);UV.Reserve(V);A.Reserve(V);B.Reserve(V);I.Reserve(Count*6);
  for(int32 i=0;i<Count;i++){const FVector2D X(Counted?(i+.5)/Count:double(R.FRand()),R.FRand()),Y(R.FRand(),R.FRand());const int32 J=P.Num();for(int32 v=0;v<4;v++){P.Add(FVector(v&1,v>>1,0)*.01);N.Add(FVector::UpVector);UV.Add(FVector2D(v&1,v>>1));A.Add(X);B.Add(Y);}I.Append({J,J+1,J+2,J+2,J+1,J+3});}
  auto M=Part<UProceduralMeshComponent>(Root);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCastShadow(false);M->SetVisibleInRayTracing(false);M->bAffectDynamicIndirectLighting=false;M->SetUsingAbsoluteRotation(true);
  const int32 Few=Halves?Count*2/5:Count;const auto Part_=[&](int32 Where,int32 From,int32 To){const int32 K=(To-From)*4,V0=From*4;const auto Cut=[&](const auto& Q){return std::decay_t<decltype(Q)>(Q.GetData()+V0,K);};M->CreateMeshSection(Where,Cut(P),TArray<int32>(I.GetData(),(To-From)*6),Cut(N),Cut(UV),Cut(A),Cut(B),TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>(),false);};
  Part_(0,0,Few);if(Few<Count)Part_(2,Few,Count);
  M->CreateMeshSection(1,{FVector(-Reach),FVector(Reach),FVector(Reach)},{0,1,2},{FVector::UpVector,FVector::UpVector,FVector::UpVector},{},TArray<FColor>(),TArray<FProcMeshTangent>(),false);M->SetMeshSectionVisible(1,false);return M;
 }
 void Make(AField* S){
  Map=S->District;auto A=S->Air.Get();if(!A||!A->Fog.IsValid())return;const auto Root=S->GetRootComponent();Draws=FApp::CanEverRender();Roofs.Make(Draws);
  {auto F=A->Fog.Get();Old.Thick=F->FogDensity;Old.Fall=F->FogHeightFalloff;Old.Start=F->StartDistance;Old.Reach=F->VolumetricFogDistance;Old.Phase=F->VolumetricFogScatteringDistribution;Old.Soak=F->VolumetricFogExtinctionScale;Old.White=F->VolumetricFogAlbedo;Old.Glow=F->FogInscatteringLuminance;Old.Tint=F->InscatteringTextureTint;Old.Low=F->SecondFogData.FogDensity;Old.LowFall=F->SecondFogData.FogHeightFalloff;
   if(A->Fill.IsValid())SkyWas=Old.SkyIn=A->Fill->VolumetricScatteringIntensity;if(A->Moon.IsValid())MoonWas=Old.MoonIn=A->Moon->VolumetricScatteringIntensity;if(auto B=A->Airborne.Bank.Get())if(auto D=Cast<UMaterialInstanceDynamic>(B->GetMaterial(0)))BankWas=Old.Bank=D->K2_GetScalarParameterValue(TEXT("Thick"));}
  New=AirOf(Map);In=AirIndoors(New,Map);Last=Old;Ready=true;if(!Draws||!AirMaterial(TEXT("M_Rainfall")))return;
  const auto Fan=[](UMaterialInstanceDynamic* D,std::initializer_list<TPair<const TCHAR*,float>> N){if(D)for(const auto& P:N)D->SetScalarParameterValue(P.Key,P.Value);};
  if(Rainy(Map)){
   Fan(Add(Root,TEXT("M_Rainfall"),Rains,13000,FVector(2600,2600,1300),1.5f,61),{{TEXT("Long"),44},{TEXT("Thin"),.16f},{TEXT("Near"),60}});
   Fan(Add(Root,TEXT("M_Rainfall"),Rains,15000,FVector(7600,7600,1900),1.5f,62),{{TEXT("Long"),135},{TEXT("Thin"),.55f},{TEXT("Inner"),900},{TEXT("Near"),500},{TEXT("Lift"),420}});if(Layers.Num())Layers.Last().Inner=900;
   Fan(Add(Root,TEXT("M_Splash"),Lands,4200,FVector(1900,1900,1),1,63),{{TEXT("Size"),5},{TEXT("Glow"),.03f}});Fan(Add(Root,TEXT("M_Splash"),Lands,2600,FVector(4200,4200,1),.8f,64),{{TEXT("Size"),8.5f},{TEXT("Glow"),.03f}});
   Add(Root,TEXT("M_Ripple"),Lands,3600,FVector(2600,2600,1),1,67); // the rings the drops leave on wet ground
   Add(Root,TEXT("M_Eaves"),Runs,11000,FVector(5200,5200,1),1.3f,65);
   if(auto D=Add(Root,TEXT("M_Drift"),Drifts,260,FVector(4600,4600,1),.16f,66)){D->SetVectorParameterValue(TEXT("Wind"),FLinearColor(300,128,0));Fan(D,{{TEXT("Long"),230},{TEXT("Tall"),34}});} // spray that the gusts lift off the ground
  }else if(Map==3){
   if(auto D=Add(Root,TEXT("M_Flakes"),Flakes,7000,FVector(2200,2200,1100),1.2f,71)){D->SetVectorParameterValue(TEXT("Wind"),FLinearColor(210,84,0));Fan(D,{{TEXT("Glow"),.04f},{TEXT("Size"),1.5f},{TEXT("Speed"),105}});}
   if(auto D=Add(Root,TEXT("M_Flakes"),Flakes,12000,FVector(6400,6400,1700),1.1f,72)){D->SetVectorParameterValue(TEXT("Wind"),FLinearColor(290,116,0));Fan(D,{{TEXT("Glow"),.04f},{TEXT("Size"),3.6f},{TEXT("Speed"),130},{TEXT("Inner"),800},{TEXT("Near"),400},{TEXT("Lift"),380}});}
   if(auto D=Add(Root,TEXT("M_Drift"),Drifts,620,FVector(5200,5200,1),.34f,73)){D->SetVectorParameterValue(TEXT("Wind"),FLinearColor(470,188,0));Fan(D,{{TEXT("Long"),260},{TEXT("Tall"),24}});}
  }else if(Map==5){
   if(auto D=Add(Root,TEXT("M_Flakes"),Flakes,2600,FVector(2400,2400,1100),.8f,81)){D->SetVectorParameterValue(TEXT("Wind"),FLinearColor(52,20,0));D->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.36f,.35f,.35f));Fan(D,{{TEXT("Glow"),.012f},{TEXT("Size"),1.9f},{TEXT("Speed"),38},{TEXT("Sway"),26},{TEXT("Flat"),.95f},{TEXT("Live"),.035f}});}
   if(auto D=Add(Root,TEXT("M_Flakes"),Flakes,3600,FVector(6000,6000,1700),.6f,82)){D->SetVectorParameterValue(TEXT("Wind"),FLinearColor(70,28,0));D->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.40f,.39f,.39f));Fan(D,{{TEXT("Glow"),.012f},{TEXT("Size"),4.2f},{TEXT("Speed"),46},{TEXT("Sway"),40},{TEXT("Flat"),.95f},{TEXT("Live"),.02f},{TEXT("Inner"),800},{TEXT("Near"),400},{TEXT("Lift"),300}});}
   if(auto D=Add(Root,TEXT("M_Drift"),Drifts,240,FVector(5200,5200,1),.20f,83)){D->SetVectorParameterValue(TEXT("Wind"),FLinearColor(80,32,0));D->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.50f,.46f,.43f));Fan(D,{{TEXT("Long"),300},{TEXT("Tall"),44}});}
  }
  if(auto D=Add(Root,TEXT("M_Dust"),Motes,Map==4?5200:3400,FVector(700,700,440),5,91))D->SetVectorParameterValue(TEXT("Tint"),Map==3?FLinearColor(.86f,.91f,.97f):Map==5?FLinearColor(.66f,.60f,.55f):FLinearColor(.80f,.77f,.70f));
  if(Map==3||Map==8)Breath.Make(Root);
  if(Map!=3&&Map!=4&&A->Dome.IsValid())if(auto Base=AirMaterial(TEXT("M_Night"))){ // the same sky, but lightning lights the cloud where it strikes, and the town the cloud above its roofs
   TInlineComponentArray<UPrimitiveComponent*> All(S);for(auto C:All)if(C->GetNumMaterials()>0&&C->GetMaterial(0)==A->Dome.Get()){auto D=UMaterialInstanceDynamic::Create(Base,C);D->CopyParameterOverrides(A->Dome.Get());D->SetScalarParameterValue(TEXT("Level"),A->SkyPower);
    D->SetVectorParameterValue(TEXT("City"),Map==8?FLinearColor(2.2f,1.75f,1.35f,4):Map==5?FLinearColor(1.1f,.44f,.16f,8):FLinearColor(.55f,.40f,.25f,9));Sky=C;SkyNew=D;SkyOld=A->Dome;C->SetMaterial(1,D);break;}}
  if(Map==8)if(auto Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")))if(auto Base=AirMaterial(TEXT("M_Cloud"))){ // the clouds hang round the top of the hotel: never on its roof, and never before its letters
   auto C=Part<UStaticMeshComponent>(Root);C->SetStaticMesh(Cube);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->SetVisibleInRayTracing(false);C->bAffectDynamicIndirectLighting=false;C->SetRelativeLocation(FVector(0,200,6100));C->SetWorldScale3D(FVector(190,170,20));
   auto D=UMaterialInstanceDynamic::Create(Base,C);C->SetMaterial(0,D);C->SetVisibility(false);Ring=C;RingLook=D;}
  if(auto C=A->Falling.Get())for(auto K:C->GetAttachChildren())if(K&&K->ComponentHasTag(TEXT("Rings")))Rings=K.Get();
  for(auto C:{Cast<UProceduralMeshComponent>(A->Falling.Get()),Cast<UProceduralMeshComponent>(A->Squall.Get()),A->Airborne.Dust.Get()})if(C){Before.Add(C);for(auto K:C->GetAttachChildren())if(auto Q=Cast<UProceduralMeshComponent>(K.Get()))Before.Add(Q);}
  UE_LOG(LogTemp,Display,TEXT("AIR district %d has %d layers, in place of %d older ones"),Map,Layers.Num(),Before.Num());
 }
 void Show(bool Yes){ // the older ones stay where they are and only draw nothing: other code asks them whether it rains here
  if(Yes==Shown)return;Shown=Yes;for(auto& B:Before)if(auto M=B.Get())M->SetMeshSectionVisible(0,!Yes);for(auto& L:Layers)if(auto M=L.Mesh.Get())M->SetVisibility(Yes);if(auto R=Ring.Get())R->SetVisibility(Yes);if(auto C=Sky.Get();C&&SkyNew.IsValid()&&SkyOld.IsValid()){UMaterialInterface* const Two[]={SkyOld.Get(),SkyNew.Get()};C->SetMaterial(0,Two[Yes]);C->SetMaterial(1,Two[!Yes]);}Seen=-1; // the one not in use waits in the second slot, which draws nothing: so the mesh keeps both alive and nothing outside the town does
 }
 void Beams(AField* S,const FVector& Eye){
  TArray<TPair<double,USpotLightComponent*>> Q;for(TObjectIterator<USpotLightComponent> It;It;++It){auto L=*It;if(L->GetWorld()!=S->GetWorld()||!L->IsRegistered()||!L->IsVisible()||L->Intensity<=0||L->VolumetricScatteringIntensity<.5f)continue;
   const double Gap=FVector::Dist(L->GetComponentLocation(),Eye);if(Gap>L->AttenuationRadius+700)continue;Q.Add({Gap/FMath::Sqrt(L->VolumetricScatteringIntensity),L});}
  Q.Sort([](const auto& A,const auto& B){return A.Key<B.Key;});Spots.Reset();for(const auto& P:Q){Spots.Add(P.Value);if(Spots.Num()==3)break;}
 }
 void Tick(AField* S,APawn* Viewer,float D){
  auto A=S->Air.Get();if(!Ready||!A||!A->Fog.IsValid())return;auto W=S->GetWorld();const int32 Use=AirOn.GetValueOnGameThread();const bool Film=A->Watch.IsSet(),Fresh=AirNew(Map)||(Use==2&&Film);const FVector Eye=A->Watch.Get(Viewer->GetPawnViewLocation());Poll-=D;const bool Look=Poll<=0;if(Look)Poll=.25f;
  // The older dust is for the wide eye of a player. Through the long lens of a scene each speck becomes a white disc before a face, so there it is never drawn, whatever lit.Air says.
  if(auto Dots=A->Airborne.Dust.Get();Dots&&Dots->GetVisibleFlag()==Film)Dots->SetVisibility(!Film);
  // The older rings on the ground hang 1.4 m under the eye wherever it is. A scene that looks down from a helicopter must not see them in the air.
  if(auto O=Rings.Get()){const auto Rain=A->Falling.Get();bool Near=true;if(Film){FHitResult H;Near=W->LineTraceSingleByObjectType(H,Eye,Eye-FVector(0,0,330),FCollisionObjectQueryParams(ECC_WorldStatic));}const bool Want=Near&&Rain&&Rain->GetVisibleFlag();if(O->GetVisibleFlag()!=Want)O->SetVisibility(Want);}
  const float Hold=AirHold.GetValueOnGameThread();if(Hold>=0){A->Storm=9;A->Whiteout=Hold;A->FogSeen=-1;}
  Show(Fresh&&Layers.Num()>0);
  if(Map!=4&&Draws&&Shown){const double T=FPlatformTime::Seconds();if(Map==8){TOptional<FVector> Now;if(Film)if(const auto K=S->Marks.Find(TEXT("heli_seat_2")))if(const auto C=K->On.Get();C&&C->IsVisible())Now=C->GetComponentLocation();Roofs.Shade(Now);Aboard=Now&&FVector::Dist2D(*Now,Eye)<190&&Eye.Z>Now->Z&&Eye.Z<Now->Z+240;}Roofs.Step(W,*A,Eye,110);if(Rainy(Map))Roofs.Gutters(W,Eye);Roofs.Traced+=FPlatformTime::Seconds()-T;}
  // which air
  uint8 Plays=0;
#ifdef CINEMA_READY
  if(Film)if(const auto C=ACinema::Of(S))Plays=C->Scene;
#endif
  if(Plays!=Scene){Scene=Plays;FAirSet Q=New;
#ifdef CINEMA_READY
   if(Scene&&AirScene(Scene,Q)){Stage=Q;InScene=1;static const float More=Tune(TEXT("HazeScene="),1);Stage.Thick*=More;}else InScene=0; // on the cut, like the picture itself
#endif
  }
  // Off: everything is given back once, and from then on the older code has the air to itself, exactly as before.
  if(!Fresh){if(Ours){Ours=false;A->FogTint=Old.Tint;Write(*A,Old,1);A->FogSeen=-1;A->Airborne.Shown=-1;}return;}Ours=true;
  FAirSet Now;{Now=InScene>0?Stage:FAirSet::Mix(New,In,A->Below&&Map!=4?1.f:FMath::SmoothStep(.35f,1.f,A->Cover));if(Map==3)Now.Thick*=FMath::Lerp(1.f,7.5f,A->Whiteout)*(InScene>0&&A->Cover>.5f?FMath::Lerp(1.f,.2f,A->Whiteout):1.f);Now.Thick*=AirFog.GetValueOnGameThread();Now.Tint*=AirGlow.GetValueOnGameThread();Now.Glow*=AirGlow.GetValueOnGameThread();}
  A->FogTint=Now.Tint;Write(*A,Now,1+A->LitWas*(InScene>0?2.f:7.f));
  if(!Shown)return;
  // what falls
  if(Look)Beams(S,Eye);const float Share=AirFall.GetValueOnGameThread(),Gust=.5f+.5f*FMath::PerlinNoise1D(A->Clock*.21f),Flash=A->LitWas*.35f;
  float Opening=0,Focus=0;if(Film)if(auto PC=W->GetFirstPlayerController())if(auto Cam=PC->PlayerCameraManager){const auto& V=Cam->GetCameraCacheView();const auto& PP=V.PostProcessSettings;if(PP.DepthOfFieldFocalDistance>1&&PP.DepthOfFieldFstop>.1f){Focus=PP.DepthOfFieldFocalDistance;const float Wide=PP.bOverride_DepthOfFieldSensorWidth?PP.DepthOfFieldSensorWidth:24.576f;Opening=.1f*Wide/(2*FMath::Tan(FMath::DegreesToRadians(FMath::Max(5.f,V.FOV)*.5f)))/PP.DepthOfFieldFstop;}} // the lens: focal length over f-stop, in cm
  if(Look)if(auto PC=W->GetFirstPlayerController())if(const auto R=Cast<ARunner>(PC->GetPawn()))if(R->GraphicsPreset!=Level){Level=R->GraphicsPreset;for(auto& L:Layers)if(auto M=L.Mesh.Get())M->SetMeshSectionVisible(2,Level>0);} // Low draws two fifths of everything
  if(Look){FVector2D Size(1920,1080);if(auto G=W->GetGameViewport())G->GetViewportSize(Size);static const auto Part_=IConsoleManager::Get().FindTConsoleVariableDataFloat(TEXT("r.ScreenPercentage"));float Fov=80;if(auto PC=W->GetFirstPlayerController())if(PC->PlayerCameraManager)Fov=PC->PlayerCameraManager->GetFOVAngle();
   const float Pixel=2*FMath::Tan(FMath::DegreesToRadians(Fov*.5f))/float(FMath::Max(320.,Size.X)*FMath::Clamp(Part_?Part_->GetValueOnGameThread():100.f,50.f,100.f)*.01);for(auto& L:Layers)if(auto M=L.Look.Get())M->SetScalarParameterValue(TEXT("Pixel"),Pixel*1.15f);
   if(A->Airborne.MistLook.IsValid())A->Airborne.MistLook->SetScalarParameterValue(TEXT("Amount"),(A->Below?.08f:(Rainy(Map)?.16f:.10f)*(1-A->Cover)));}
  if(SkyNew.IsValid()&&A->LitWas!=SkyFlash){if(SkyFlash<=0||A->LitWas>SkyFlash){const auto Bolt=Cast<UPrimitiveComponent>(A->Trace.Get());const FVector Way=Bolt?Bolt->Bounds.Origin-Eye:SkyFlash<=0?FRotator(FMath::FRandRange(12.f,40.f),FMath::FRandRange(0.f,360.f),0).Vector():FVector::ZeroVector;if(!Way.IsNearlyZero())SkyNew->SetVectorParameterValue(TEXT("Way"),FLinearColor(Way.GetSafeNormal()));}
   SkyFlash=A->LitWas;SkyNew->SetScalarParameterValue(TEXT("Flash"),SkyFlash*5);}
  if(auto R=RingLook.Get();R&&A->LitWas!=RingFlash){RingFlash=A->LitWas;R->SetScalarParameterValue(TEXT("Flash"),RingFlash*3);}
  Breath.Step(S,Eye,Film,D);
  for(auto& L:Layers){
   auto M=L.Mesh.Get();auto K=L.Look.Get();if(!M||!K)continue;M->SetWorldLocation(Eye);float V=L.Full;
   if(L.Kind==Motes){
    static const TCHAR* const Of[]={TEXT("Beam0"),TEXT("Beam1"),TEXT("Beam2")};static const TCHAR* const To[]={TEXT("Way0"),TEXT("Way1"),TEXT("Way2")};bool Any=false;
    for(int32 i=0;i<3;i++){auto B=Spots.IsValidIndex(i)?Spots[i].Get():nullptr;const bool Burns=B&&B->IsVisible()&&B->Intensity>0;Any|=Burns;const FVector P=Burns?B->GetComponentLocation():FVector::ZeroVector,F=Burns?B->GetForwardVector():FVector::UpVector;K->SetVectorParameterValue(Of[i],FLinearColor(P.X,P.Y,P.Z,Burns?B->AttenuationRadius:0));K->SetVectorParameterValue(To[i],FLinearColor(F.X,F.Y,F.Z,Burns?FMath::Cos(FMath::DegreesToRadians(B->OuterConeAngle)):1));}
    // In a scene nothing floats before the lens: no speck nearer than a metre and a fifth, and they are half as bright.
    K->SetScalarParameterValue(TEXT("Near"),Film?120.f:40.f);V*=(Film?.5f:1.f)*(1+1.5f*FMath::Min(1.f,A->Shed/9))*AirDust.GetValueOnGameThread();K->SetScalarParameterValue(TEXT("Open"),Film?0.f:.012f);K->SetScalarParameterValue(TEXT("Size"),Film?.045f:.06f);M->SetVisibility(Any||!Film);
   }else if(L.Kind==Drifts)V*=Map==3?FMath::Lerp(.35f+.65f*Gust,2.2f,A->Whiteout):.3f+.7f*Gust*Gust;
   else if(L.Kind==Flakes&&Map==3)V*=FMath::Lerp(.75f,1.35f,A->Whiteout);
   K->SetScalarParameterValue(TEXT("Thick"),V*(L.Kind==Motes?1.f:Share));if(L.Kind!=Motes)K->SetScalarParameterValue(TEXT("Flash"),Flash*(L.Kind==Drifts||L.Kind==Flakes?.3f:1.f));
   if(Map==8&&L.Kind==Rains)K->SetScalarParameterValue(TEXT("Inner"),Aboard?FMath::Max(L.Inner,330.f):L.Inner);
   if(L.Kind!=Lands&&L.Kind!=Drifts)K->SetVectorParameterValue(TEXT("Lens"),FLinearColor(Opening,Focus,0,0));
  }
  static const bool Tell=FParse::Param(FCommandLine::Get(),TEXT("AirLog"));if(Tell&&(Hot-=D)<=0){Hot=5;UE_LOG(LogTemp,Display,TEXT("AIR cover %.2f overhead %.0f fog %.3f reach %.0f scene %d beams %d edges %d, roofs %s, %d looks in %.1f ms altogether"),A->Cover,Roofs.At(Eye.X,Eye.Y),Now.Thick,Now.Reach,Scene,Spots.Num(),Roofs.Edges.Num(),Roofs.Whole?TEXT("whole"):TEXT("filling"),Roofs.Traces,Roofs.Traced*1000);}
 }
 // Only what has changed by more than one can see: every setter has the fog built again.
 void Write(FAtmosphere& A,const FAirSet& S,float Bolt){
  auto F=A.Fog.Get();const auto Off=[](float X,float Y){return FMath::Abs(X-Y)>.004f*FMath::Max(FMath::Abs(Y),1e-4f);};
  if(Off(F->FogDensity,S.Thick))F->SetFogDensity(S.Thick);if(Off(F->FogHeightFalloff,S.Fall))F->SetFogHeightFalloff(S.Fall);if(Off(F->StartDistance,S.Start))F->SetStartDistance(S.Start);if(Off(F->VolumetricFogDistance,S.Reach))F->SetVolumetricFogDistance(S.Reach);
  if(Off(F->VolumetricFogScatteringDistribution,S.Phase))F->SetVolumetricFogScatteringDistribution(S.Phase);if(Off(F->VolumetricFogExtinctionScale,S.Soak))F->SetVolumetricFogExtinctionScale(S.Soak);if(F->VolumetricFogAlbedo!=S.White)F->SetVolumetricFogAlbedo(S.White);
  if(!F->FogInscatteringLuminance.Equals(S.Glow,1e-5f))F->SetFogInscatteringColor(S.Glow);const FLinearColor T=S.Tint*Bolt;if(!F->InscatteringTextureTint.Equals(T,1e-4f))F->SetInscatteringTextureTint(T);
  if(Off(F->SecondFogData.FogDensity,S.Low))F->SetSecondFogDensity(S.Low);if(Off(F->SecondFogData.FogHeightFalloff,S.LowFall))F->SetSecondFogHeightFalloff(S.LowFall);
  if(auto L=A.Fill.Get())if(Off(L->VolumetricScatteringIntensity,S.SkyIn))L->SetVolumetricScatteringIntensity(S.SkyIn);if(auto L=A.Moon.Get())if(Off(L->VolumetricScatteringIntensity,S.MoonIn))L->SetVolumetricScatteringIntensity(S.MoonIn);
  if(Off(Seen,S.Bank))if(auto B=A.Airborne.Bank.Get())if(auto D=Cast<UMaterialInstanceDynamic>(B->GetMaterial(0))){Seen=S.Bank;D->SetScalarParameterValue(TEXT("Thick"),S.Bank);D->SetScalarParameterValue(TEXT("Tall"),S.BankHigh);}
 }
};
// ---- for the builders ------------------------------------------------------------------------------
// Steam out of a grate, a pipe or a chimney: soft, lit from where the light comes, gone within a few metres. P is where it leaves.
static UProceduralMeshComponent* AirSteam(USceneComponent* Root,FVector P,float Size=1,FLinearColor Tint=FLinearColor(.70f,.73f,.76f),float Thick=.26f){
 auto Base=AirMaterial(TEXT("M_Vapour"));if(!Base||!AirNew(AirTown())||!FApp::CanEverRender())return nullptr;auto M=FWeather::Specks(Root,16,420*Size,int32(P.X*3+P.Y));auto D=UMaterialInstanceDynamic::Create(Base,M);M->SetMaterial(0,D);M->SetRelativeLocation(P);M->SetCullDistance(6500);
 for(const auto& N:std::initializer_list<TPair<const TCHAR*,float>>{{TEXT("Spread"),24*Size},{TEXT("Height"),290*Size},{TEXT("Size"),34*Size},{TEXT("Thick"),Thick}})D->SetScalarParameterValue(N.Key,N.Value);D->SetVectorParameterValue(TEXT("Tint"),Tint);return M;
}
// ---- the two calls ----------------------------------------------------------------------------------
static void AirMake(AField* S){
 if(!S||!S->Air.IsValid())return;FRoofs::Limit=S->District==3||S->District==5?4560:0;auto W=MakeShared<FWeather>();W->Make(S);S->Air->Weather=W;
 // -AirMap, also without a picture: which of the named places lie under a roof, and a grey map of all heights to look at (Saved/roofs_<map>.pgm).
 if(!FParse::Param(FCommandLine::Get(),TEXT("AirMap")))return;const auto World=S->GetWorld();
 FTimerHandle T;World->GetTimerManager().SetTimer(T,FTimerDelegate::CreateWeakLambda(S,[S,World]{
  TArray<FName> Names;S->Marks.GetKeys(Names);Names.Sort([](const FName& A,const FName& B){return A.ToString()<B.ToString();});for(const FName N:Names){const FVector P=S->Marks[N].P;const float H=FRoofs::Look(World,*S->Air,FRoofs::Of(P.X,P.Y));UE_LOG(LogTemp,Display,TEXT("AIR MARK %s %.0f %.0f %.0f top %.0f %s"),*N.ToString(),P.X,P.Y,P.Z,H,H>P.Z+150?TEXT("DRY"):TEXT("open"));}
  constexpr int32 N=320;TArray<uint8> Out;const FTCHARToUTF8 Head(*FString::Printf(TEXT("P5 %d %d 255\n"),N,N));Out.Append(reinterpret_cast<const uint8*>(Head.Get()),Head.Length());const double T0=FPlatformTime::Seconds();int32 Bare=0;
  for(int32 y=0;y<N;y++)for(int32 x=0;x<N;x++){const float H=FRoofs::Look(World,*S->Air,FIntPoint(x-N/2,y-N/2));Bare+=H<=FRoofs::Open;Out.Add(H<=FRoofs::Open?0:uint8(FMath::Clamp(40+H*.13f,1.f,255.f)));}
  const double Took=FPlatformTime::Seconds()-T0;const FString To=FPaths::ProjectSavedDir()/FString::Printf(TEXT("roofs_%d.pgm"),S->District);FFileHelper::SaveArrayToFile(Out,*To);UE_LOG(LogTemp,Display,TEXT("AIR MAP %d: %d looks in %.0f ms, %.2f us each, %d without ground, %s"),S->District,N*N,Took*1000,Took*1e6/(N*N),Bare,*To);
 }),4,false);
}
static void AirStep(AField* S,APawn* Viewer,float D){if(S&&Viewer&&S->Air.IsValid()&&S->Air->Weather.IsValid())S->Air->Weather->Tick(S,Viewer,D);}
#if !UE_BUILD_SHIPPING
// For pictures: "air.Set 0 Long 60" changes a number of one layer (counted as they are made) until the town is left.
static FAutoConsoleCommandWithWorldAndArgs AirSetOne(TEXT("air.Set"),TEXT("layer, name, number"),FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& V,UWorld* W){
 const auto S=W?W->GetGameState<AField>():nullptr;if(!S||V.Num()<3||!S->Air.IsValid()||!S->Air->Weather.IsValid())return;auto& L=S->Air->Weather->Layers;const int32 i=FCString::Atoi(*V[0]);if(!L.IsValidIndex(i))return;const float X=FCString::Atof(*V[2]);
 if(V[1]==TEXT("Full"))L[i].Full=X;else if(auto M=L[i].Look.Get())M->SetScalarParameterValue(*V[1],X);UE_LOG(LogTemp,Display,TEXT("AIR layer %d %s %.3f"),i,*V[1],X);
}));
// For pictures: "air.Stand 1000 1800 3000" puts a walker at each of these distances across the view, facing it and standing still; without numbers they go again.
static FAutoConsoleCommandWithWorldAndArgs AirStand(TEXT("air.Stand"),TEXT("walkers at these distances, in cm"),FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& V,UWorld* W){
 static TArray<TWeakObjectPtr<AHollow>> Row;for(auto& Z:Row)if(Z.IsValid())Z->Destroy();Row.Reset();const auto PC=W?W->GetFirstPlayerController():nullptr;if(!PC||!PC->PlayerCameraManager)return;
 const FVector Eye=PC->PlayerCameraManager->GetCameraLocation();const FRotator Way(0,PC->PlayerCameraManager->GetCameraRotation().Yaw,0);const FVector Side=FRotationMatrix(Way).GetUnitAxis(EAxis::Y);FActorSpawnParameters How;How.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
 for(int32 i=0;i<V.Num();i++){const float Away=FCString::Atof(*V[i]);FVector P=Eye+Way.Vector()*Away+Side*(((i%3)-1)*.16f*Away);FHitResult H;if(W->LineTraceSingleByObjectType(H,P+FVector(0,0,60),P-FVector(0,0,700),FCollisionObjectQueryParams(ECC_WorldStatic)))P=H.ImpactPoint;
  if(auto Z=W->SpawnActor<AHollow>(P+FVector(0,0,92),FRotator(0,Way.Yaw+180,0),How)){Z->Kind=0;Z->Variation=i%4;Z->Make();Row.Add(Z);FTimerHandle T;W->GetTimerManager().SetTimer(T,FTimerDelegate::CreateWeakLambda(Z,[Z]{Z->SetActorTickEnabled(false);}),.4f,false);}}
}));
#endif
