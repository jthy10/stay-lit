// The Meridian, map 8 of the campaign: a station, a street in the rain and a hotel of fifteen storeys up to its roof.
// Included by Ward.cpp after the story sets. HotelKit has the pieces, HotelRooms the guest floors, HotelFloors the storeys, HotelStreet
// what lies outside, HotelTop the roof and HotelRoof what stands on it. Tools-local/HOTEL.md has the plans, MARKS.md the named places.
#include "HotelKit.inl"
#include "HotelRooms.inl"
#include "HotelFurnish.inl"
#if __has_include("HotelFamilies.inl")
#include "HotelFamilies.inl"
#else
struct FHotelFamilies:FHotelFurnish {void Families_(const FPlan&){} void Room1204(){} void LeafMarks(){}};
#endif
#include "HotelDress.inl"
#include "HotelFloors.inl"
#include "HotelStreet.inl"
#include "HotelTop.inl"
#if __has_include("HotelRoof.inl")
#include "HotelRoof.inl"
#else
struct FHotelRoof:FHotelTop {void RoofDress(){} void Skyline(){}};
#endif
struct FHotelTower:FHotelRoof {
 // A leaf that swings on an event: a component of its own, hinged at P, closed along +X.
 USceneComponent* Hinged(const TCHAR* Tag,FVector P,float Yaw,TFunctionRef<void()> Draw){
  if(Blind||Baking())return nullptr;auto C=Part<USceneComponent>(Root,At(P));C->SetMobility(EComponentMobility::Movable);C->SetRelativeRotation(F.GetRotation()*FRotator(0,Yaw,0).Quaternion());C->ComponentTags.Add(Tag);if(Storey)C->ComponentTags.Add(StoreyTag(Storey));
  TMap<int32,FBatch> Loose;const FTransform Old=F;F=FTransform::Identity;Into=&Loose;Draw();Into=nullptr;F=Old;for(auto& Pair:Loose)if(auto M=Pair.Value.Draw(C,Layer(Pair.Key),FVector::ZeroVector,0,false,Paint(Pair.Key)))M->SetCullDistance(6000);return C;
 }
 // 1204: the gate the rules open, the leaf the scene swings, and the one light on the dark front.
 void Family(){
  FStorey S(*this,12);Gate(TEXT("room_1204"),FVector(-325,80,106),FVector(100,12,212),0,TEXT("Wood"));
  auto Door=Hinged(TEXT("family_door"),FVector(-371,77,0),0,[&]{Leaf(FVector::ZeroVector,0,92,206,0,false);LeafMarks();});
  UPointLightComponent* Torch=nullptr;TArray<TWeakObjectPtr<UPrimitiveComponent>> Glow;
  if(!Blind&&!Baking()){TGuardValue<int> Seen(Storey,0);Torch=Light(FVector(-200,-600,150),FColor(255,190,116),520,1700,.6f,0);Torch->MaxDrawDistance=12000;Torch->MarkRenderStateDirty();
   TMap<int32,FBatch> Loose;Into=&Loose;Quad(TLit,FVector(-296,-673,64),FVector(-104,-673,64),FVector(-104,-673,250),FVector(-296,-673,250),FColor(150,92,42),200);Into=nullptr;for(auto& Pair:Loose)if(auto M=Pair.Value.Draw(Root,Layer(Pair.Key),FVector::ZeroVector,0,false,Paint(Pair.Key))){M->SetCastShadow(false);Glow.Add(M);}}
  Alive([W=TWeakObjectPtr<USceneComponent>(Door),T=TWeakObjectPtr<UPointLightComponent>(Torch),Glow,Yaw=0.f](AField* A,const FVector&,float) mutable{
   const auto Since=HeardAt().Find(FName(TEXT("family_door")));const float Ago=Since?float(A->GetWorld()->GetTimeSeconds()-*Since):-1;const float K=Ago<0?0:Filming(A)?FMath::SmoothStep(0.f,1.f,FMath::Min(1.f,Ago)):1;
   if(W.IsValid()&&Yaw!=K){Yaw=K;W->SetRelativeRotation(FRotator(0,-98*K,0));}if(Ago>.2f&&T.IsValid()&&T->IsVisible()){T->SetVisibility(false);for(auto& G:Glow)if(G.IsValid())G->SetVisibility(false);}});
 }
 // Hut A's fire door on the roof. It stands open; "roof_shut" pulls it to when Tompkins holds it, "s23_door" throws it open for good.
 void RoofDoor(){
  FStorey S(*this,RoofLevel);USceneComponent* L[2];for(int e:{0,1})L[e]=Hinged(TEXT("roof_door"),FVector(-1775+(e?86:-86),314,0),0,[&]{Leaf(FVector::ZeroVector,0,(e?-1:1)*84,206,2,false);});
  Alive([A0=TWeakObjectPtr<USceneComponent>(L[0]),B0=TWeakObjectPtr<USceneComponent>(L[1]),Was=-1.f](AField* A,const FVector&,float) mutable{
   const double Now=A->GetWorld()->GetTimeSeconds();const auto Sh=HeardAt().Find(FName(TEXT("roof_shut"))),Op=HeardAt().Find(FName(TEXT("s23_door")));float K=1; // 1 folded back, 0 shut
   if(Sh)K=1-FMath::SmoothStep(0.f,1.f,FMath::Min(1.f,float(Now-*Sh)*2.5f));if(Op&&(!Sh||*Op>=*Sh))K=FMath::Min(1.f,float(Now-*Op)*4);if(K==Was)return;Was=K;
   if(A0.IsValid())A0->SetRelativeRotation(FRotator(0,-172*K,0));if(B0.IsValid())B0->SetRelativeRotation(FRotator(0,172*K,0));});
 }
 // The three parts of the Zappp!, each on its stand with a little light of its own. A part is gone once a player has it; the scene that shows the taking
 // borrows the very same component, so while that part is the one being taken nothing here touches it.
 void Pieces(){
  struct FLies {const TCHAR* Name;uint8 Bit;FVector P;float Yaw;FColor Glow;};const FLies All[]={{TEXT("piece_coil"),Story::PieceCoil,FVector(1790,1700,Hz(2)+168),90,FColor(255,150,60)},{TEXT("piece_cell"),Story::PieceCell,FVector(-560,-360,Hz(5)-119),90,FColor(90,190,255)},{TEXT("piece_lens"),Story::PieceLens,FVector(1300,920,Hz(14)+100),12,FColor(170,255,190)}};
  {FStorey S(*this,2);const FVector P(1790,1700,90);Solid(P+FVector(0,0,39),FVector(34,34,78),0,TEXT("Wood"));Box(TPanel,P+FVector(0,0,37),FVector(32,32,74),FColor(70,44,30),160);Box(TPanel,P+FVector(0,0,75.5f),FVector(38,38,5),FColor(58,36,24),160);Box(TPanel,P+FVector(0,0,3),FVector(38,38,6),FColor(58,36,24),160);}
  {FStorey S(*this,5);const FVector P(-560,-360,-130);Box(TMetal,P+FVector(0,0,5.5f),FVector(24,34,11),FColor(58,66,62),160);}
  if(Blind||Baking())return;TArray<TPair<TWeakObjectPtr<UStaticMeshComponent>,uint8>> Lie;TArray<FVector> Where;
  for(const auto& Q:All){auto Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Night/Props/P_%s.P_%s"),Q.Name,Q.Name),nullptr,LOAD_NoWarn);if(!Mesh){UE_LOG(LogTemp,Warning,TEXT("HOTEL no model %s yet"),Q.Name);continue;}
   auto C=Part<UStaticMeshComponent>(Root,At(Q.P));C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetRelativeRotation(F.GetRotation()*FRotator(0,Q.Yaw,0).Quaternion());C->SetCullDistance(4000);C->ComponentTags.Add(Q.Name);
   auto L=Bulb(C,FVector(0,0,22),Q.Glow,260,220);L->MaxDrawDistance=2600;L->MarkRenderStateDirty();Lie.Add({C,Q.Bit});Where.Add(C->GetComponentLocation());}
  Alive([Lie,Where](AField* A,const FVector& Eye,float){const auto Tale=ACampaign::Of(A);for(int i=0;i<Lie.Num();i++){const auto C=Lie[i].Key.Get();if(!C||(Tale&&Tale->Piece==Lie[i].Value))continue;
   const bool See=!(Tale&&(Tale->Pieces&Lie[i].Value))&&FMath::Abs(Eye.Z-Where[i].Z)<420&&FVector::DistSquaredXY(Eye,Where[i])<FMath::Square(4000.);if(C->IsVisible()!=See)C->SetVisibility(See,true);}});
 }
 // The letters are HotelRoof's. neon_dim: over three seconds they go out one after another until three are left, flickering; neon_out: all dark.
 void NeonLive(){
  Alive([Asked=false,Was=uint32(~0u),Letters=TArray<TPair<TWeakObjectPtr<USceneComponent>,int>>(),Lamps=TArray<TWeakObjectPtr<ULightComponent>>()](AField* A,const FVector&,float) mutable{
   if(!Asked){Asked=true;TInlineComponentArray<USceneComponent*> All(A);for(auto C:All){if(auto L=Cast<ULightComponent>(C);L&&L->ComponentHasTag(TEXT("neon_lamp")))Lamps.Add(L);if(!C->ComponentHasTag(TEXT("neon")))continue;for(int i=0;i<8;i++)if(C->ComponentHasTag(FName(*FString::Printf(TEXT("neon_%d"),i))))Letters.Add({C,i});}}
   const double Now=A->GetWorld()->GetTimeSeconds();const auto Ago=[&](const TCHAR* N){const auto W=HeardAt().Find(FName(N));return W?float(Now-*W):-1.f;};const float Dim=Ago(TEXT("neon_dim")),Out=Ago(TEXT("neon_out")),T=float(FMath::Fmod(Now,1000.));
   static const float Dies[]={.4f,99,1.1f,2.9f,99,1.7f,2.3f,99};uint32 On=0;for(int i=0;i<8;i++){const float N=FMath::PerlinNoise1D(T*7+i*31.7f);if(Out<0&&(Dim<0?i!=5||N<.1f:Dim<Dies[i]&&N<.22f))On|=1u<<i;} // the I has a loose contact from the start
   if(On==Was)return;Was=On;for(auto& L:Letters)if(L.Key.IsValid())L.Key->SetVisibility((On>>L.Value)&1,true);for(int k=0;k<Lamps.Num();k++)if(Lamps[k].IsValid())Lamps[k]->SetVisibility((On>>(k*2))&3);});
 }
 // In the tower only the storey a viewer stands on is drawn. The one above or below joins it where one could look there: by the stairs at both
 // ends, on the steps between two storeys, round the hole between 8 and 9, and always lobby and ballroom, which share the grand stair.
 // From outside, the lobby floors. Hidden ones show dark windows.
 void Hide(){
  struct FPart {TWeakObjectPtr<USceneComponent> C;int S;};
  Alive([Parts=TArray<FPart>(),Asked=false,Was=uint32(~0u)](AField* A,const FVector& Eye,float) mutable{
   if(!Asked){Asked=true;TInlineComponentArray<USceneComponent*> All(A);const FName Base=StoreyTag(0);for(auto C:All)for(const FName& T:C->ComponentTags)if(T.GetComparisonIndex()==Base.GetComparisonIndex()&&T.GetNumber()>1){Parts.Add({C,T.GetNumber()-1});break;}}
   int Fl=1;while(Fl<RoofLevel&&Eye.Z>Hz(Fl+1)-20)Fl++;const bool In=FMath::Abs(Eye.X)<2010&&Eye.Y>-705&&Eye.Y<(Fl<3?2300:1105);uint32 Now=0;const auto Show=[&](int k){if(k>0&&k<=RoofLevel)Now|=1u<<k;};
   const bool Ends=!In||Fl>=13||FMath::Abs(Eye.X)>1240;if(In||Eye.Z>500){Show(Fl);if(Ends||Fl<=3||Fl==9||Eye.Z<Hz(Fl)+70)Show(Fl-1);if(Ends||Fl<=2||Fl==8||Eye.Z>Hz(Fl+1)-150)Show(Fl+1);}if(!In){Show(1);Show(2);}if(Now==Was)return;const uint32 Flip=Was==~0u?~0u:Now^Was;Was=Now;
   for(const auto& P:Parts)if(P.C.IsValid()){const int k=P.S&31;if((Flip>>k)&1)P.C->SetVisibility(((Now>>k)&1)!=(P.S>=32),!P.C->IsA<UPrimitiveComponent>());}});
 }
};
static void BuildHotel(AField* Field){
 const double Start=FPlatformTime::Seconds();FHotelTower B;B.Field=Field;B.Root=Field->GetRootComponent();B.Air=Field->Air;B.WetOn=.9f;B.Grubby=.35f;TownRooms.Reset();B.Listen();
 B.Station();B.Streets();B.Floor1();B.Floor2();B.Floor5();B.Guests();B.Floor13();B.Floor14();B.Floor15();B.Stairs();B.Family();B.Pieces();B.Crown();B.RoofDoor();{FHotelKit::FStorey S(B,B.RoofLevel);B.RoofDress();}B.Skyline();B.NeonLive();B.Helicopter(FVector(1150,-235,B.Hz(16)+100),0,true);
 B.Earth(Span(-4200,-7900,4200,2700),0,TEXT("Stone"));B.Hide();B.Finish();UE_LOG(LogTemp,Display,TEXT("HOTEL built in %.2fs"),FPlatformTime::Seconds()-Start);
}
