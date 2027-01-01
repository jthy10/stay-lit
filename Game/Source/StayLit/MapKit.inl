// The building kit shared by every district.
//
// FMapBuilder turns modular pieces into geometry, collision, climbs and set dressing: walls with
// real openings, stacked stairways, cellars, tunnels, roofs, catwalks, furniture, grime decals and
// instanced litter. Everything comes from fixed seeds, so the server and each client agree.
//
// Building space: X runs along the facade, the front faces -Y, Z is up. Units are cm.
// Only colliders tagged "Floor" can be walked on by the infected (see TownNav.h).

#include "GeoDump.inl"
enum ETown{TBrick,TPlaster,TSiding,TShingle,TCobble,TYard,TConcrete,TWood,TMetal,TAsphalt,TGlass,TLit,TDark,
 TRust,TPeel,TTile,TRock,TSnow,TAsh,TChar,TWater,TCloth,TForest,TBark,TGrime,TGlow,TSubway,TSteel,TBallast,
 TCarpet,TCarpetPlain,TPaper,TMarble,TMarbleInlay,TPanel,TBrass,TTerra,TCityBrick,TCityWin,TPane,TPool,TPoolWater,TCeil,TFine,TLino,TSteelB,TOWN_SURFACES}; // the second line is the hotel's
// Kinds of grime drawn by M_Grime. From GArt on, cells of the Marks sheet.
enum EGrime{GStreak,GBlood,GMold,GPuddle,GPeel,GRust,GCrack,GSoot,GDirt,GDrag,GMoss,GRing,GClaw,GFrost,GAsh,GTyre,GArt};
enum EArt{ABelow,ANoExit,AArrow,ASearch,ATally,AGod,AStayLit,AHelp,AMissing,AQuarantine,AEvac,AHazard,AHands,ASymbol,AWater,ARun};
enum ELitter{LRubble,LPaper,LCans,LSplinter,LWeed,LShard,LBone,LLeaf,LITTERS};
enum EGap{WayDoor,WayShut,WayGlass,WayBoarded,WayLit,WayBroken,WayBreach,WayGone,WayShop,WayArch};
enum ERoom{RNone,RShop,RHome,RBed,RWard,RMorgue,ROffice,RStore,RCamp,RBath,RWorks,RLab,RMess,RBunk};

struct FTownRect {
 double X0,Y0,X1,Y1;
 double W() const{return X1-X0;}
 double D() const{return Y1-Y0;}
 bool Hits(const FTownRect& O,double Pad=0) const{return X0-Pad<O.X1&&X1+Pad>O.X0&&Y0-Pad<O.Y1&&Y1+Pad>O.Y0;}
 bool Has(double X,double Y,double Pad=0) const{return X>X0-Pad&&X<X1+Pad&&Y>Y0-Pad&&Y<Y1+Pad;}
};
static FTownRect Span(double X0,double Y0,double X1,double Y1){return {FMath::Min(X0,X1),FMath::Min(Y0,Y1),FMath::Max(X0,X1),FMath::Max(Y0,Y1)};}
// What is left of some rectangles once others are cut out of them.
static TArray<FTownRect> Minus(TArray<FTownRect> In,const TArray<FTownRect>& Cuts){
 for(const auto& C:Cuts){
  TArray<FTownRect> Out;
  for(const auto& A:In){
   if(!A.Hits(C)){Out.Add(A);continue;}
   const double Y0=FMath::Max(A.Y0,C.Y0),Y1=FMath::Min(A.Y1,C.Y1);
   for(const FTownRect& P:{FTownRect{A.X0,A.Y0,A.X1,Y0},FTownRect{A.X0,Y1,A.X1,A.Y1},FTownRect{A.X0,Y0,C.X0,Y1},FTownRect{C.X1,Y0,A.X1,Y1}})if(P.W()>.5&&P.D()>.5)Out.Add(P);
  }
  In=MoveTemp(Out);
 }
 return In;
}
// Weather, unsteady lights, things that swing and places that make noise.
struct FGap {float X,W,Z0,Z1;int Kind;};
struct FSkin {int Out=TBrick,In=TPeel;FColor To=FColor(200,190,180),Ti=FColor(150,148,132),Trim=FColor(128,122,112),Frame=FColor(118,110,96);float Age=.6f;};
struct FRoomRect:FTownRect {bool Lid=true;FRoomRect(double A,double B,double C,double D,bool L=true):FTownRect{FMath::Min(A,C),FMath::Min(B,D),FMath::Max(A,C),FMath::Max(B,D)},Lid(L){}};
struct FBuild {
 float W=800,D=600,Rise=300,Deep=0,Pane=200;   // Deep > 0 digs a cellar
 int Levels=2,Hand=1,Roof=0;                   // Roof: 0 flat and reachable, 1 pitched, 2 flat but closed
 FSkin S;int FloorM=TWood;FColor FloorT=FColor(148,126,100);
 bool Joined[4]={false,false,false,false};     // front, right, back, left walls shared with a neighbour
 TArray<FGap> Ways[4][4];                      // chosen openings by side and level
 int Rooms[6]={RShop,RHome,RStore,RStore,RStore,RStore},Cellar=RStore;
 float Broken=.20f,Boarded=.26f,Lit=.07f,Dark=.5f;
 bool Closed=false,Hall=false,Twin=false,Mixed=false,Bare=false,Vault=false; // solid / corridor plan / two stairs / varied rooms / empty roof / open to the rafters
 TArray<FTownRect> Hatches;                    // extra holes in the roof
 bool Collapse=false;                          // front corner of the top floor has come down
 TArray<FRoomRect> Dig;                        // extra cellar rooms and passages, building space
};

static TArray<FVector> TownRooms; // centres of enterable buildings, for the test tour
struct FMapBuilder {
 AField* Field=nullptr;
 USceneComponent* Root=nullptr;
 TSharedPtr<FAtmosphere> Air;
 TMap<int32,FBatch> Batches;
 TMap<int32,FBatch>* Into=nullptr;            // set while drawing a loose or instanced piece
 TArray<FTransform> Litters[LITTERS];
 struct FPane {FTransform F;float X,W,Z0,Z1,Front;int Kind,Wall;FColor Tint;};
 TArray<FPane> Panes;                         // openings in outer walls and how far their boards stand out; the first scene of the story puts whole windows there
 TArray<FTownRect> Pits;                      // where the ground is open, world space
 FTransform F=FTransform::Identity;
 FRandomStream R{1};
 TArray<FTownRect> Shafts;                    // openings in the roofs of tunnels, building space
 TArray<FTownRect> Mouths;                    // where a tunnel wall is left out to meet another tunnel
 int Crowds=0;
 int SetBin=-1;                               // a story set draws into batches of its own, see StorySets.inl
 int Storey=0;                                // above 0: drawn and hidden with that storey of the hotel, see HotelLive.h
 static FName StoreyTag(int S){return FName(TEXT("Storey"),S+1);}
 int Band=0;                                  // 0 always drawn, 1 rooms and props, 2 grime
 int32 Colliders=0,LightCount=0,Interiors=0,Vertices=0,Climbs=0;
 FColor Streak=FColor(34,30,24),Mould=FColor(26,34,20),Soil=FColor(44,38,29),Gore=FColor(64,5,3),Rusty=FColor(92,42,18);

 // ---- primitives -------------------------------------------------------------
 // Harrow Street has panels centred exactly on a line between two cells, where two builds may round apart. This settles it.
 double Lean() const{return Field->District==4?12000.37:12000;}
 // A storey of the hotel comes and goes as a whole, so each of its surfaces is one piece: fewer things to draw than cells would give.
 int32 StoreyKey(int M) const{return (M*4+(Band==1?0:Band))*256+Storey*65536;}
 FBatch& Bin(int M,const FVector& Mid){
  if(Into)return Into->FindOrAdd(M);
  if(SetBin>=0)return Batches.FindOrAdd(((M*4+Band)*16+12)*16+SetBin+Storey*65536);
  if(Storey>0)return Batches.FindOrAdd(StoreyKey(M));
  const bool Fine=Band==1||Band==2;const double Cell=Fine?2000:4000;const int Most=Fine?11:5;
  const int CX=FMath::Clamp(int((Mid.X+Lean())/Cell),0,Most),CY=FMath::Clamp(int((Mid.Y+Lean())/Cell),0,Most);
  return Batches.FindOrAdd(((M*4+Band)*16+CX)*16+CY+Storey*65536);
 }
 // The title screen shows one corner of a district, so it builds only what stands near the camera
 // and takes finished pieces as they are.
 TMap<int32,bool> Finished;TWeakObjectPtr<UPointLightComponent> Spent;
 bool Far(const FVector& P) const{return Field->Cut>0&&!Into&&FVector::DistSquared2D(P,Field->Focus)>Field->Cut*Field->Cut;}
 bool Spared(int M,const FVector& Mid){
  if(Field->Cut<=0||Into)return false;if(Far(Mid))return true;
  const double Cell=Band?2000:4000;const int Most=Band?11:5;const int32 Key=Storey>0?StoreyKey(M):((M*4+Band)*16+FMath::Clamp(int((Mid.X+Lean())/Cell),0,Most))*16+FMath::Clamp(int((Mid.Y+Lean())/Cell),0,Most)+Storey*65536;
  if(const bool* Was=Finished.Find(Key))return *Was;
  const bool Have=Bakery(Field->District).Known.Contains(FString::Printf(TEXT("SM_%d"),Key));if(Have)Batches.FindOrAdd(Key);return Finished.Add(Key,Have);
 }
 const bool Blind=!Baking()&&!GeoDumping()&&(Hosting()||!FApp::CanEverRender()); // a headless match needs the colliders, not the pictures
 uint32 Sum=0;                                // same on every machine, or players and server disagree about walls
 void Quad(int M,FVector A,FVector B,FVector C,FVector D,FColor T,float Tile=300){
  if(Blind)return;
  A=F.TransformPosition(A);B=F.TransformPosition(B);C=F.TransformPosition(C);D=F.TransformPosition(D);if(Spared(M,(A+C)*.5))return;
  FVector N=FVector::CrossProduct(B-A,C-A);if(!N.Normalize()){N=FVector::CrossProduct(C-A,D-A);if(!N.Normalize())return;}
  FVector U=FMath::Abs(N.Z)>.98?FVector::ForwardVector:FVector::CrossProduct(FVector::UpVector,N).GetSafeNormal();
  const FVector V=FVector::CrossProduct(N,U);
  FBatch& O=Bin(M,(A+C)*.5);const int S=O.P.Num();
  for(const FVector& P:{A,B,C,D}){O.P.Add(P);O.N.Add(N);O.C.Add(T);O.UV.Add(FVector2D((P|U)/Tile,-(P|V)/Tile));}
  O.I.Append({S,S+2,S+1,S,S+3,S+2});Vertices+=4;
 }
 // A quad with its own texture coordinates: A and B at V=1, C and D at V=0; U runs from B to A.
 void Sheet(int M,FVector A,FVector B,FVector C,FVector D,FColor T,FVector2D U=FVector2D(0,1),FVector2D V=FVector2D(0,1)){
  if(Blind)return;
  A=F.TransformPosition(A);B=F.TransformPosition(B);C=F.TransformPosition(C);D=F.TransformPosition(D);if(Spared(M,(A+C)*.5))return;
  const FVector N=FVector::CrossProduct(B-A,C-A).GetSafeNormal();if(N.IsZero())return;
  FBatch& O=Bin(M,(A+C)*.5);const int S=O.P.Num();
  O.P.Append({A,B,C,D});O.N.Append({N,N,N,N});O.C.Append({T,T,T,T});
  O.UV.Append({FVector2D(U.Y,V.Y),FVector2D(U.X,V.Y),FVector2D(U.X,V.X),FVector2D(U.Y,V.X)});
  O.I.Append({S,S+2,S+1,S,S+3,S+2});Vertices+=4;
 }
 // Grime on a wall plane y=0 facing -Y, centred on X,Z.
 void Grime(int Kind,float X,float Z,float W,float H,FColor T,float Off=.8f){if(Kind==GBlood){T=Mix(T,.6f);if(int(FMath::Abs(X*7+Z))%2)Kind=GDrag;}
  TGuardValue<int> G(Band,2);T.A=uint8(R.RandRange(0,255));
  Sheet(TGrime,FVector(X-W*.5,-Off,Z-H*.5),FVector(X+W*.5,-Off,Z-H*.5),FVector(X+W*.5,-Off,Z+H*.5),FVector(X-W*.5,-Off,Z+H*.5),T,FVector2D(Kind+.004,Kind+.996));
 }
 // Grime lying on a floor.
 void Stain(int Kind,FVector P,float W,float H,float Yaw,FColor T){
  if(Kind==GMoss)Kind=GMold; // moss climbs walls from the foot; on the ground it lies in patches
  if(Kind==GBlood&&Field->District==3){Kind=GDirt;T=FColor(92,14,10);} // snow soaks it up
  if(Kind==GBlood){Kind=GPuddle;T=FColor(FMath::Min(255,int(T.R*.8f)),T.G/3,T.B/3);W*=.8f;H*=.8f;}
  TGuardValue<int> G(Band,2);T.A=uint8(R.RandRange(0,255));const FQuat Q(FVector::UpVector,FMath::DegreesToRadians(Yaw));
  const FVector X=Q.RotateVector(FVector(W*.5,0,0)),Y=Q.RotateVector(FVector(0,H*.5,0));P.Z+=.9+R.FRand()*.5;
  Sheet(TGrime,P-X-Y,P+X-Y,P+X+Y,P-X+Y,T,FVector2D(Kind+.004,Kind+.996));
 }
 // Corner bits: 1 = +X, 2 = +Y, 4 = +Z. Skip bits hide faces in -X,+X,-Y,+Y,-Z,+Z order.
 void Hexa(int M,const FVector (&V)[8],FColor T,float Tile=300,int Skip=0){
  static const int Faces[6][4]={{0,4,6,2},{1,3,7,5},{0,1,5,4},{2,6,7,3},{0,2,3,1},{4,5,7,6}};
  for(int i=0;i<6;i++)if(!(Skip&(1<<i)))Quad(M,V[Faces[i][0]],V[Faces[i][1]],V[Faces[i][2]],V[Faces[i][3]],T,Tile);
 }
 void Box(int M,FVector C,FVector S,FColor T,float Tile=300,FRotator Rot=FRotator::ZeroRotator,int Skip=0){
  FVector V[8];const FVector H=S*.5;
  const bool Turned=!Rot.IsZero();
  // Long edges are taken off, so nothing seen up close ends in a knife edge.
  if(!Skip&&!Blind&&Band!=2&&M!=TGlow&&M!=TLit&&M!=TGlass&&S.GetMin()>=4&&S.GetMax()>30){
   const int L=S.X>=S.Y&&S.X>=S.Z?0:S.Y>=S.Z?1:2,A=(L+1)%3,E=(L+2)%3;const double Cut=FMath::Clamp(FMath::Min(S[A],S[E])*.11,.5,2.4);FVector O[2][8];
   for(int e=0;e<2;e++)for(int q=0;q<8;q++){static const int Sa[]={-1,1,1,1,1,-1,-1,-1},Se[]={-1,-1,-1,1,1,1,1,-1};FVector P;P[L]=e?H[L]:-H[L];const bool InA=q==0||q==1||q==4||q==5;P[A]=Sa[q]*(H[A]-(InA?Cut:0));P[E]=Se[q]*(H[E]-(InA?0:Cut));O[e][q]=C+(Turned?Rot.RotateVector(P):P);}
   for(int q=0;q<8;q++){const int n=(q+1)%8;Quad(M,O[0][q],O[0][n],O[1][n],O[1][q],T,Tile);}
   for(int e=0;e<2;e++)for(int q=1;q<7;q+=2){const auto& Ov=O[e];const int a=q,b=q+1,c=(q+2)%8;if(e)Quad(M,Ov[0],Ov[a],Ov[b],Ov[c],T,Tile);else Quad(M,Ov[0],Ov[c],Ov[b],Ov[a],T,Tile);}
   return;
  }
  for(int i=0;i<8;i++){
   FVector P(i&1?H.X:-H.X,i&2?H.Y:-H.Y,i&4?H.Z:-H.Z);
   V[i]=C+(Turned?Rot.RotateVector(P):P);
  }
  Hexa(M,V,T,Tile,Skip);
 }
 // Shorthand for furniture: centre of the base, then width, depth, height.
 void B(int M,float X,float Y,float Z,float W,float D,float H,FColor T,FRotator Q=FRotator::ZeroRotator){Box(M,FVector(X,Y,Z+H*.5),FVector(W,D,H),T,160,Q,Z<1&&Q.IsZero()?16:0);}
 void Trim(int M,FVector C,FVector S,FColor T){Box(M,C,S,T,160,FRotator::ZeroRotator,8);} // against a wall
 void Tube(int M,FVector A,FVector B,float R0,float R1,int Sides,FColor T,bool Caps=true,float Tile=200){
  FVector X,Y;const FVector Z=(B-A).GetSafeNormal();Z.FindBestAxisVectors(X,Y);
  if((FVector::CrossProduct(X,Y)|Z)<0)Y=-Y;
  for(int i=0;i<Sides;i++){
   const double P=2*PI*i/Sides,Q=2*PI*(i+1)/Sides;
   const FVector U=X*FMath::Cos(P)+Y*FMath::Sin(P),V=X*FMath::Cos(Q)+Y*FMath::Sin(Q);
   Quad(M,A+U*R0,A+V*R0,B+V*R1,B+U*R1,T,Tile);
   if(Caps&&R1>1)Quad(M,B,B+U*R1,B+V*R1,B,T,Tile);
  }
 }
 // Both ends of a pipe closed with a flange.
 void Flange(int M,FVector P,FVector Way,float Rd,FColor C,float Out=5){Way=Way.GetSafeNormal()*3.5;Tube(M,P,P+Way,Rd+Out,Rd+Out,14,C);Tube(M,P,P-Way,Rd+Out,Rd+Out,14,C);}
 // A pipe along a line of points, with round elbows, a coupling every few metres, rods up to the ceiling at Hang and a flange at each end.
 void Pipe(const TArray<FVector>& P,float Rd,int M,FColor C,float Hang=0){
  if(Blind)return;const FColor Dim=Mix(C,.72f);FVector From=P[0];
  for(int i=1;i<P.Num();i++){
   const FVector A=(P[i]-P[i-1]).GetSafeNormal();const bool Last=i==P.Num()-1;FVector To=P[i],Next=P[i];
   if(!Last){const FVector B=(P[i+1]-P[i]).GetSafeNormal();const double Cut=FMath::Min3(Rd*2.2,(P[i]-P[i-1]).Size()*.5,(P[i+1]-P[i]).Size()*.5);To=P[i]-A*Cut;Next=P[i]+B*Cut;}
   const double L=(To-From).Size();if(L>.5){const int N=FMath::Max(1,int(L/900));for(int k=0;k<N;k++)Tube(M,FMath::Lerp(From,To,double(k)/N),FMath::Lerp(From,To,double(k+1)/N),Rd,Rd,14,C,false);
    if(L>120)for(double X=60;X<L-20;X+=290){const FVector Q=From+A*X;Flange(M,Q,A,Rd,Dim,3);if(Hang>0&&FMath::Abs(A.Z)<.1)Tube(TMetal,Q+FVector(0,0,Rd),FVector(Q.X,Q.Y,Hang),1.3f,1.3f,5,Dim,false);}}
   if(Last)break;
   FVector Was=To;for(int k=1;k<=6;k++){const double U=k/6.;const FVector Q=FMath::Lerp(FMath::Lerp(To,P[i],U),FMath::Lerp(P[i],Next,U),U),W=(Q-Was).GetSafeNormal()*Rd*.14;Tube(M,Was-W,Q+W,Rd,Rd,14,C,false);Was=Q;}
   Flange(M,To,A,Rd,Dim,3);Flange(M,Next,P[i+1]-P[i],Rd,Dim,3);From=Next;
  }
  Flange(M,P[0],P[1]-P[0],Rd,Dim);Flange(M,P.Last(),P.Last()-P[P.Num()-2],Rd,Dim);
 }
 bool Ducking=false; // on while something to crouch under is being built: it stops players and bullets, and the infected bend beneath it
 // Where a pipe at head height crosses an opening: striped, signed and solid.
 void DuckUnder(FVector A,FVector B,float Rd){
  {TGuardValue<bool> G(Ducking,true);const FVector D=B-A;Solid((A+B)*.5,FVector(D.Size2D(),Rd*2,Rd*2),D.Rotation().Yaw,TEXT("Metal"));}
  const double L=(B-A).Size();for(double X=0;X<L-1;X+=140)Field->Ducks.Add(At(FMath::Lerp(A,B,FMath::Min(1.,(X+50)/L))));
  const FVector W=(B-A)/L,Mid=(A+B)*.5;for(int k=-4;k<4;k++)Tube(TPlaster,Mid+W*(k*17+1),Mid+W*(k*17+18),Rd+.7f,Rd+.7f,14,k%2?FColor(28,28,26):FColor(206,156,44),false);
 }
 bool Seethrough=false; // on while something bullets pass through is being built: railings, fences, bars, wire
 // Surface is what boots and bullets hear: Wood, Metal, Stone, Dirt, Snow or Water.
 void Hull(FVector C,FVector S,FRotator Turn,const TCHAR* Surface,bool Walk){
  if(Field->Cut>0&&FVector::DistSquared2D(F.TransformPosition(C),Field->Focus)>FMath::Square(900.+S.Size2D()*.5))return;
  auto B=NewObject<UBoxComponent>(Field,FName(*FString::Printf(TEXT("Town%d_%d"),Field->District,Colliders++)));
  B->SetupAttachment(Root);B->SetNetAddressable();B->SetBoxExtent(S*.5,false);
  B->SetRelativeLocationAndRotation(F.TransformPosition(C),(F.GetRotation()*Turn.Quaternion()).Rotator());
  B->SetCollisionProfileName(TEXT("BlockAll"));B->SetGenerateOverlapEvents(false);B->SetCanEverAffectNavigation(false);B->SetMobility(EComponentMobility::Movable);
  {const FVector L=B->GetRelativeLocation(),A=B->GetRelativeRotation().Vector();for(double V:{L.X,L.Y,L.Z,S.X,S.Y,S.Z,A.X*400,A.Y*400,A.Z*400,double(Walk)})Sum=HashCombineFast(Sum,GetTypeHash(FMath::RoundToInt32(V)));}
  B->ComponentTags.Add(TEXT("DistrictBuilding"));if(Walk)B->ComponentTags.Add(TEXT("Floor"));if(Seethrough)B->ComponentTags.Add(TEXT("Thin"));if(Ducking){B->SetCollisionObjectType(ECC_WorldDynamic);B->ComponentTags.Add(TEXT("Low"));}if(Surface)B->ComponentTags.Add(Surface);
  B->RegisterComponent();
 }
 void Solid(FVector C,FVector S,float Yaw=0,const TCHAR* Surface=nullptr){Hull(C,S,FRotator(0,Yaw,0),Surface,false);}
 void Deck(FVector C,FVector S,const TCHAR* Surface=TEXT("Stone"),float Yaw=0){Hull(C,S,FRotator(0,Yaw,0),Surface,true);}
 // A walkable slope whose upper face joins A and B.
 void Ramp(FVector A,FVector B,float Width,const TCHAR* Surface=TEXT("Stone")){
  const FVector Way=B-A;const double Flat=Way.Size2D();const FRotator Q(FMath::RadiansToDegrees(FMath::Atan2(Way.Z,Flat)),Way.Rotation().Yaw,0);
  Hull((A+B)*.5-Q.RotateVector(FVector::UpVector)*8,FVector(Way.Size()+3,Width,16),Q,Surface,true);
 }
 UPointLightComponent* Light(FVector P,FColor C,float Radius,float Power,float Haze=.5f,int Flicker=0){
  // One dark lamp stands in for all the ones too far off to matter.
  if(Far(F.TransformPosition(P))){if(Flicker)R.FRand();if(!Spent.IsValid()){Spent=Bulb(Root,FVector::ZeroVector,C,1,0);Spent->SetVisibility(false);}return Spent.Get();}
  auto L=Bulb(Root,F.TransformPosition(P),C,Radius,Power);
  L->SetSourceRadius(20);L->SetVolumetricScatteringIntensity(Haze);
  L->MaxDrawDistance=5600;L->MaxDistanceFadeRange=1500;L->MarkRenderStateDirty();LightCount++;if(Storey)L->ComponentTags.Add(StoreyTag(Storey));
  if(Flicker&&Air.IsValid())Air->Flickers.Add({L,Power,float(R.FRandRange(0,100)),uint8(Flicker)});
  return L;
 }
 void Noise(int Kind,FVector P){if(Air.IsValid())Air->Sources.Add({F.TransformPosition(P),uint8(Kind),float(R.FRandRange(1,14))});}
 FColor Shade(FColor C,float Low=.82f,float High=1.1f){
  const float K=R.FRandRange(Low,High);
  return FColor(FMath::Min(255.f,C.R*K),FMath::Min(255.f,C.G*K),FMath::Min(255.f,C.B*K));
 }
 static FColor Mix(FColor A,float K){return FColor(FMath::Min(255.f,A.R*K),FMath::Min(255.f,A.G*K),FMath::Min(255.f,A.B*K));}
 FVector At(FVector P) const{return F.TransformPosition(P);}
 void Entry(FVector P){Field->Entries.Add(At(P));}
 void Check(FVector P){Field->Checks.Add(At(P));}
 // A place the story needs: P on the floor where a person stands, Yaw where they look. Tools-local/MARKS.md lists them.
 void Mark(const TCHAR* Name,FVector P,float Yaw=0){auto& M=Field->Marks.Add(FName(Name));M.P=At(P);M.Yaw=FRotator::NormalizeAxis(F.Rotator().Yaw+Yaw);}
 // Solid until the story opens it; the ways of the infected are planned as if it were open.
 void Gate(const TCHAR* Name,UPrimitiveComponent* C){if(!C)return;C->ComponentTags.AddUnique(TEXT("Gate"));Field->Gates.Add(FName(Name),C);}
 void Gate(const TCHAR* Name,FVector C,FVector S,float Yaw=0,const TCHAR* Surface=TEXT("Metal")){const int32 Was=Colliders;Hull(C,S,FRotator(0,Yaw,0),Surface,false);if(Colliders!=Was)Gate(Name,FindObjectFast<UBoxComponent>(Field,FName(*FString::Printf(TEXT("Town%d_%d"),Field->District,Was))));}
 void Pit(FTownRect A){const FVector P=At(FVector(A.X0,A.Y0,0)),Q=At(FVector(A.X1,A.Y1,0));Pits.Add(Span(P.X,P.Y,Q.X,Q.Y));}
 void Drop(int Kind,FVector P,float Size=1){if(Kind==LWeed&&Field->District==3)Kind=LSplinter;Litters[Kind].Add(FTransform(FRotator(0,R.FRandRange(0,360),0),At(P),FVector(Size*R.FRandRange(.75f,1.25f))));}
 // Several bits of litter over a rectangle at one height.
 void Strew(FTownRect A,float Z,int Count,std::initializer_list<int> Kinds){for(int i=0;i<Count;i++)Drop(*(Kinds.begin()+R.RandRange(0,int(Kinds.size())-1)),FVector(R.FRandRange(A.X0,A.X1),R.FRandRange(A.Y0,A.Y1),Z));}
 // Something loose that hangs from P and moves. The drawing happens around the hinge.
 void Swing(FVector P,float Yaw,float Amp,float Rate,TFunctionRef<void()> Draw,int Mode=0){
  auto C=Part<USceneComponent>(Root,At(P));const FRotator Base(0,F.Rotator().Yaw+Yaw,0);C->SetRelativeRotation(Base);if(Storey)C->ComponentTags.Add(StoreyTag(Storey));
  TMap<int32,FBatch> Loose;const FTransform Old=F;F=FTransform::Identity;Into=&Loose;Draw();Into=nullptr;F=Old;
  for(auto& Pair:Loose)if(auto M=Pair.Value.Draw(C,Layer(Pair.Key),FVector::ZeroVector,0,false,Paint(Pair.Key))){M->SetCullDistance(5200);M->SetCastShadow(Pair.Key!=TLit&&Pair.Key!=TGlow);}
  if(Air.IsValid())Air->Swings.Add({C,Base,Amp,Rate,float(R.FRandRange(0,60)),uint8(Mode)});
 }

 struct FTurn {
  FMapBuilder& B;FTransform Old;
  FTurn(FMapBuilder& In,FVector P,float Yaw):B(In),Old(In.F){B.F=FTransform(FRotator(0,Yaw,0),P)*Old;}
  ~FTurn(){B.F=Old;}
 };
 // The four faces of a W by D block, front first, then anticlockwise seen from above.
 static FVector FacePoint(int Side,float W,float D){return Side==0?FVector(0,-D*.5,0):Side==1?FVector(W*.5,0,0):Side==2?FVector(0,D*.5,0):FVector(-W*.5,0,0);}
 static float FaceYaw(int Side){return Side==3?-90.f:Side*90.f;}
 // ---- old facade kit: closed buildings and shared trim --------------------------
 // Openings are drawn on the plane y=0, facing -Y.
 void Window(float X,float Z,float W,float H,FColor Frame,bool Shutters){
  if(!Blind&&Field->District==6)Panes.Add({F,X,W,Z-H*.5f,Z+H*.5f,-18,WayGlass,TBrick,FColor::White});
  const float Mood=R.FRand();
  const bool Lit=Mood<.13f,Boarded=Mood>.70f;
  const FColor Glow=Mood<.02f?FColor(34,52,78):Shade(FColor(132,62,18),.45f,1.f);
  Box(Lit?TLit:TGlass,FVector(X,-1,Z),FVector(W,4,H),Lit?Glow:FColor(17,21,25),200,FRotator::ZeroRotator,8|3|16|32);
  for(int S:{-1,1}){
   Trim(TWood,FVector(X+S*(W*.5+4),-6,Z),FVector(10,14,H+18),Frame);
   Trim(TWood,FVector(X,-6,Z+S*(H*.5+4)),FVector(W+(S>0?30:18),S>0?18:14,S>0?12:9),Frame);
  }
  Trim(TConcrete,FVector(X,-11,Z-H*.5-12),FVector(W+32,24,8),FColor(120,114,104));
  Trim(TWood,FVector(X,-4,Z),FVector(5,8,H),Frame);Trim(TWood,FVector(X,-4,Z+H*.12f),FVector(W,8,5),Frame);
  if(Boarded)for(int i=0;i<3;i++)Box(TWood,FVector(X+R.FRandRange(-5,5),-15,Z-H*.32f+i*H*.31f),FVector(W+R.FRandRange(18,40),4,17),Shade(FColor(176,158,132),.6f),130,FRotator(R.FRandRange(-9,9),0,0),8);
  else if(Shutters&&Mood>.3f)for(int S:{-1,1}){
   const float Tilt=R.FRand()<.14f?R.FRandRange(-8,8):0;
   Box(TWood,FVector(X+S*(W*.5+W*.25f+9),-6,Z),FVector(W*.46f,8,H+8),ShutterTint,110,FRotator(Tilt,0,0),8);
  }
 }
 FColor ShutterTint=FColor(62,74,68);
 void Door(float X,float W,float H,FColor C){
  Box(TWood,FVector(X,-2,H*.5),FVector(W,6,H),C,120,FRotator::ZeroRotator,8|16);
  for(int S:{-1,1}){
   Trim(TWood,FVector(X+S*(W*.5+6),-6,H*.5),FVector(14,16,H+10),FColor(118,108,94));
   Trim(TWood,FVector(X+S*W*.22f,-7,H*.30f),FVector(W*.30f,5,H*.34f),FColor(C.R*.7f,C.G*.7f,C.B*.7f));
  }
  Trim(TWood,FVector(X,-8,H+8),FVector(W+34,20,18),FColor(118,108,94));
  Box(TGlass,FVector(X,-6,H*.74f),FVector(W*.62f,4,H*.26f),FColor(18,22,25),200,FRotator::ZeroRotator,8);
  Box(TMetal,FVector(X+W*.36f,-9,H*.48f),FVector(5,8,14),FColor(150,128,84),100,FRotator::ZeroRotator,8);
 }
 // An open doorway with the leaf swung inward.
 void OpenDoor(float X,float W,float H,FColor C){
  for(int S:{-1,1})Box(TWood,FVector(X+S*(W*.5+5),8,H*.5),FVector(12,34,H),FColor(118,108,94),120);
  Box(TWood,FVector(X,6,H+7),FVector(W+34,38,16),FColor(118,108,94),120);
  Box(TWood,FVector(X-W*.5+7,26+W*.46f,H*.49f),FVector(6,W*.92f,H*.97f),C,120);
 }
 void Block(int M,float W,float D,float H,FColor T){
  Box(M,FVector(0,0,H*.5),FVector(W,D,H),T,300,FRotator::ZeroRotator,16|32);
  Solid(FVector(0,0,H*.5),FVector(W,D,H));
 }
 void Gable(int M,float W,float D,float Z,float Rise,float Over,FColor WallT,FColor RoofT,FVector2D Shift=FVector2D::ZeroVector){
  // Ridge runs along X.
  const FVector O(Shift.X,Shift.Y,0);
  for(int S:{-1,1}){
   const FVector A=O+FVector(S*W*.5,-D*.5,Z),B=O+FVector(S*W*.5,D*.5,Z),C=O+FVector(S*W*.5,0,Z+Rise);
   if(S>0)Quad(M,A,B,C,C,WallT);else Quad(M,B,A,C,C,WallT);
   const float Drop=Rise*Over/(D*.5),E=D*.5+Over,X=W*.5+Over*.7f;
   const FVector V[8]={O+FVector(-X,S<0?-E:0,Z-(S<0?Drop:-Rise)),O+FVector(X,S<0?-E:0,Z-(S<0?Drop:-Rise)),O+FVector(-X,S<0?0:E,Z+(S<0?Rise:-Drop)),O+FVector(X,S<0?0:E,Z+(S<0?Rise:-Drop)),
    O+FVector(-X,S<0?-E:0,Z-(S<0?Drop:-Rise)+15),O+FVector(X,S<0?-E:0,Z-(S<0?Drop:-Rise)+15),O+FVector(-X,S<0?0:E,Z+(S<0?Rise:-Drop)+15),O+FVector(X,S<0?0:E,Z+(S<0?Rise:-Drop)+15)};
   Hexa(TShingle,V,RoofT,260);
  }
  Box(TMetal,O+FVector(0,0,Z+Rise+15),FVector(W+Over*1.4f,22,9),FColor(70,70,70));
 }
 void Chimney(FVector P,float H){
  Box(TBrick,P+FVector(0,0,H*.5),FVector(62,62,H),FColor(150,140,134),300,FRotator::ZeroRotator,16);
  Box(TConcrete,P+FVector(0,0,H+5),FVector(78,78,12),FColor(96,92,86));
  Tube(TMetal,P+FVector(0,0,H+10),P+FVector(0,0,H+40),13,11,7,FColor(74,58,46));
 }
 void Awning(float X,float Z,float W,FColor C){
  const int Stripes=FMath::Max(4,int(W/48));const float Wd=W/Stripes;
  for(int i=0;i<Stripes;i++){
   const float A=X-W*.5+i*Wd,B=A+Wd;const FColor T=i%2?C:FColor(156,146,126);
   Quad(TPlaster,FVector(A,-104,Z-52),FVector(B,-104,Z-52),FVector(B,-8,Z),FVector(A,-8,Z),T);
   Quad(TPlaster,FVector(A,-8,Z-3),FVector(B,-8,Z-3),FVector(B,-104,Z-55),FVector(A,-104,Z-55),FColor(T.R/2,T.G/2,T.B/2));
   Quad(TPlaster,FVector(A,-104,Z-72),FVector(B,-104,Z-72),FVector(B,-104,Z-52),FVector(A,-104,Z-52),T);
  }
  for(int S:{-1,1})Tube(TMetal,FVector(X+S*(W*.5-4),-6,Z-62),FVector(X+S*(W*.5-4),-101,Z-56),2.5,2.5,5,FColor(66,64,58),false);
 }

#include "Props.inl"
#include "BreakKit.inl"
 // ---- fences
 void Fence(FVector A,FVector B,bool Iron,bool Gate=false){
  const FVector Along=(B-A).GetSafeNormal();const double L=FVector::Dist(A,B);
  if(L<30)return;
  const float Yaw=Along.Rotation().Yaw;
  FTurn T(*this,(A+B)*.5,Yaw);
  const FColor C=Iron?FColor(38,42,42):Shade(FColor(170,164,150));
  auto Span=[&](double X0,double X1){
   if(X1-X0<20)return;
   const double M=(X0+X1)*.5,Len=X1-X0;const int S=Iron?TMetal:TSiding;
   for(float Z:{Iron?22.f:28.f,Iron?118.f:74.f})Box(S,FVector(M,0,Z),FVector(Len,4,Iron?4:8),C);
   const int Count=FMath::Max(2,int(Len/(Iron?30:26)));
   for(int i=0;i<=Count;i++){
    if(!Iron&&R.FRand()<.10f)continue;
    const double X=X0+Len*i/Count;
    Box(S,FVector(X,-3,Iron?68:48),FVector(Iron?3:11,3,Iron?136:R.FRandRange(84,96)),C,300,FRotator(Iron?0:R.FRandRange(-3,3),0,0),16);
   }
   TGuardValue<bool> Gappy(Seethrough,true);Solid(FVector(M,0,Iron?68:46),FVector(Len,10,Iron?136:92));
  };
  if(Gate){Span(-L*.5,-95);Span(95,L*.5);}else Span(-L*.5,L*.5);
 }
 // ---- walls with real openings -----------------------------------------------
 static const TCHAR* Ring(int M){return M==TWood||M==TSiding||M==TChar||M==TBark?TEXT("Wood"):M==TMetal||M==TRust?TEXT("Metal"):M==TAsh?TEXT("Ash"):M==TYard||M==TForest?TEXT("Dirt"):M==TSnow?TEXT("Snow"):M==TWater?TEXT("Water"):TEXT("Stone");}
 void Wear(float X0,float X1,float H,const FSkin& S,int Where){
  const float W=X1-X0,X=(X0+X1)*.5;if(W<70)return;if(W>900){Wear(X0,X,H,S,Where);Wear(X,X1,H,S,Where);return;}
  if(Where&1){
   if(Where&2)Grime(R.FRand()<.6f?GMold:GDirt,X,48,W*.99f,R.FRandRange(80,130),R.FRand()<.6f?Mould:Soil);
   if(R.FRand()<S.Age)Grime(GStreak,X+R.FRandRange(-.2f,.2f)*W,H-66,FMath::Min(W*.95f,260.f),R.FRandRange(110,190),Streak);
   if(R.FRand()<S.Age*.55f)Grime(R.FRand()<.5f?GCrack:GPeel,X+R.FRandRange(-.2f,.2f)*W,R.FRandRange(90,H-90),FMath::Min(W*.8f,R.FRandRange(110,210)),R.FRandRange(110,190),Mix(S.To,S.Out==TBrick?.20f:S.Out==TChar||S.Out==TSiding?.13f:.34f));
   if((Where&2)&&W>=150&&R.FRand()<.17f){
    static const int Art[]={ABelow,ANoExit,AArrow,ASearch,ASearch,ATally,AGod,AStayLit,AHelp,AMissing,AQuarantine,ARun,AHands,AWater};static const FColor Cans[]={FColor(150,20,14),FColor(190,184,170),FColor(18,18,18),FColor(168,96,20)};
    const float K=FMath::Min(W-14,R.FRandRange(130,210));Grime(GArt+Art[R.RandRange(0,13)],X,FMath::Max(K*.5f+12,132.f),K,K,Cans[R.RandRange(0,3)],1.4f);
   }
  }else Grime(R.FRand()<.5f?GMold:GRing,X+R.FRandRange(-.2f,.2f)*W,R.FRandRange(60,H-60),FMath::Min(W*.95f,260.f),R.FRandRange(110,220),R.FRand()<.5f?Mould:Streak);
  if(Where&4)return;
  FTurn In(*this,FVector(X,24,0),180);
  const float Roll=R.FRand();
  if(Roll<.30f)Grime(GMold,R.FRandRange(-.2f,.2f)*W,H-50,FMath::Min(W*.95f,240.f),110,Mould);
  else if(Roll<.46f)Grime(GStreak,0,H*.6f,FMath::Min(W*.9f,200.f),H*.7f,Streak);
  else if(Roll<.56f)Grime(GRing,0,H*.5f,FMath::Min(W*.8f,180.f),150,FColor(70,52,30));
  else if(Roll<.64f&&W>120)Grime(GBlood,0,R.FRandRange(80,140),R.FRandRange(90,150),R.FRandRange(90,150),Gore);
  else if(Roll<.70f&&W>110)Grime(R.FRand()<.5f?GClaw:GArt+AHands,0,120,100,100,R.FRand()<.5f?Gore:FColor(20,18,16));
  else if(Roll<.76f&&W>150)Grime(GArt+(R.FRand()<.5f?ATally:R.FRand()<.5f?AGod:AHelp),0,140,130,130,Gore);
 }
 void Shards(float X,float Z0,float Z1,float W,float Y){
  for(int k=0;k<9;k++){
   const float U=R.FRandRange(-.5f,.5f)*W,L=R.FRandRange(10,34),B=R.FRandRange(8,26);const bool Low=k%3!=0;const float Z=Low?Z0+4:Z1-4,Tip=Low?Z+L:Z-L;
   const FVector P(X+U-B*.5,Y,Z),Q(X+U+B*.5,Y,Z),T(X+U+R.FRandRange(-9,9),Y,Tip);const FColor C(30,38,40);
   Quad(TGlass,P,Q,T,T,C);Quad(TGlass,Q,P,T,T,C);
  }
 }
 void Planks(float X,float Z,float W,float H,float Y,int Count){
  for(int i=0;i<Count;i++)Box(TWood,FVector(X+R.FRandRange(-6,6),Y-R.FRand()*2,Z-H*.5f+(i+.5f)*H/Count),FVector(W+R.FRandRange(10,44),4,R.FRandRange(15,22)),Shade(FColor(172,152,124),.5f),130,FRotator(R.FRandRange(-9,9),0,0));
 }
 void Curtain(float X,float Z0,float Z1,float W,float Y,FColor C){
  const int N=FMath::Max(2,int(W/22));if(Field->District==5)C=Mix(C,.42f);else C=Mix(C,.75f); // soot, or just years of dust
  for(int i=0;i<N;i++){const float A=X-W*.5f+W*i/N,B=A+W/N,P=i%2?5:-5;Sheet(TCloth,FVector(A,Y-P,Z0),FVector(B,Y+P,Z0),FVector(B,Y+P*.4f,Z1),FVector(A,Y-P*.4f,Z1),C);}
 }
 // Where also: 8 the building has one collider of its own.
 void Opening(const FGap& G,const FSkin& S,int Where,float H){
  const float X=G.X,W=G.W,Hh=G.Z1-G.Z0,Zm=(G.Z0+G.Z1)*.5f;const bool Out=(Where&1)!=0;
  auto Case=[&](float Y,float Deep,float Thick){
   for(int E:{-1,1})Box(TWood,FVector(X+E*(W*.5f-Thick*.5f),Y,Zm),FVector(Thick,Deep,Hh),S.Frame,130);
   Box(TWood,FVector(X,Y,G.Z1-Thick*.5f),FVector(W,Deep,Thick),S.Frame,130);if(G.Z0>5)Box(TWood,FVector(X,Y,G.Z0+Thick*.5f),FVector(W,Deep,Thick),S.Frame,130);
  };
  auto Ledge=[&](){
   if(!Out)return;Trim(TConcrete,FVector(X,-7,G.Z0-5),FVector(W+26,24,10),S.Trim);Trim(TConcrete,FVector(X,-4,G.Z1+10),FVector(W+34,14,20),S.Trim);
   if(G.Z0>70)Grime(GStreak,X,G.Z0-58,W*1.1f,R.FRandRange(80,120),Streak);
  };
  if(Out&&!Blind&&Field->District==6)Panes.Add({F,X,W,G.Z0,G.Z1,-10,G.Kind,S.Out,S.To});
  switch(G.Kind){
   case WayGlass:case WayBoarded:case WayLit:{
    Box(G.Kind==WayLit?TLit:TGlass,FVector(X,16,Zm),FVector(W,3,Hh),G.Kind==WayLit?Shade(FColor(132,62,18),.45f,1.f):FColor(17,21,25),200,FRotator::ZeroRotator,1|2|16|32);
    Case(14,12,8);Box(TWood,FVector(X,14,Zm),FVector(5,8,Hh),S.Frame);if(W>150)for(int E:{-1,1})Box(TWood,FVector(X+E*W*.25f,14,Zm),FVector(5,8,Hh),S.Frame);
    Box(TWood,FVector(X,14,G.Z0+Hh*.62f),FVector(W,8,5),S.Frame);Ledge();if(!(Where&8))Solid(FVector(X,14,Zm),FVector(W,10,Hh));
    if(G.Kind==WayBoarded)Planks(X,Zm,W,Hh*.92f,Out?-5:4,FMath::Max(3,int(Hh/44)));
    else if(!(Where&8)&&R.FRand()<.35f)Curtain(X+(R.FRand()<.5f?-1:1)*W*.28f,G.Z0-20,G.Z1+6,W*.44f,33,Shade(FColor(96,84,70),.5f));
    break;}
   case WayBroken:
    Case(14,12,7);Shards(X,G.Z0+6,G.Z1-6,W-12,14);Ledge();
    if(R.FRand()<.5f)Curtain(X+W*.3f,G.Z0+20,G.Z1+4,W*.36f,30,Shade(FColor(110,98,82),.5f));
    if(R.FRand()<.4f)Grime(R.FRand()<.6f?GBlood:GDrag,X,G.Z0-26,W*.7f,90,Gore);
    Drop(LShard,FVector(X,60,.6),1);Drop(LShard,FVector(X+20,-50,.6),1);Climbs++;break;
   case WayShop:
    Case(10,14,10);Box(TWood,FVector(X,5,G.Z0*.5f),FVector(W,8,G.Z0-2),S.Frame,130);Shards(X,G.Z0+8,G.Z1-8,W-16,10);
    for(int i=1;i<int(W/150);i++)Box(TWood,FVector(X-W*.5f+W*i/int(W/150),10,G.Z1-20),FVector(8,10,30),S.Frame);
    for(int i=0;i<3;i++)Drop(LShard,FVector(X+R.FRandRange(-.4f,.4f)*W,R.FRandRange(-70,80),.6),1.2f);Climbs++;break;
   case WayDoor:case WayArch:{
    Case(12,30,9);if(Out)Trim(TConcrete,FVector(X,-5,G.Z1+13),FVector(W+44,18,26),S.Trim);
    if(G.Z0<1)Box(TConcrete,FVector(X,2,.8),FVector(W-8,58,3.6f),FColor(92,88,80),200,FRotator::ZeroRotator,16);
    if(G.Kind==WayDoor){
     const FColor C=Shade(FColor(98,80,62),.5f);const float L=W*.46f;
     for(int E:{-1,1}){
      const float Roll=R.FRand();if(Roll<.18f)continue;
      if(Roll<.3f){Box(TWood,FVector(X+E*W*.2f,70,4),FVector(L,Hh*.9f,5),C,140,FRotator(0,E*R.FRandRange(8,24),2));continue;}
      FTurn T(*this,FVector(X+E*(W*.5f-9),26,0),E*R.FRandRange(62,104));Box(TWood,FVector(-E*L*.5f,0,Hh*.49f),FVector(L,5,Hh*.96f),C,130);
      for(float Z:{.27f,.7f})for(int Fc:{-1,1})Box(TWood,FVector(-E*L*.5f,Fc*3,Hh*Z),FVector(L*.68f,2,Hh*.3f),Mix(C,.72f),130);
      Box(TMetal,FVector(-E*(L-9),0,Hh*.46f),FVector(4,13,12),FColor(150,128,84));
     }
    }
    if(Out&&R.FRand()<.5f)Stain(R.FRand()<.5f?GDrag:GBlood,FVector(X,R.FRandRange(-40,60),3),90,R.FRandRange(120,260),R.FRandRange(-15,15),Gore);
    if(Out&&R.FRand()<.4f)Grime(GArt+(R.FRand()<.6f?ASearch:ASymbol),X+W*.5f+62,130,90,90,FColor(168,60,20),1.6f);
    break;}
   case WayShut:{
    const FColor C=Shade(FColor(92,74,58),.5f);Case(10,16,10);Box(TWood,FVector(X,14,Hh*.5f),FVector(W-14,7,Hh-6),C,130);
    for(float Z:{.27f,.7f})Trim(TWood,FVector(X,9,Hh*Z),FVector(W*.62f,4,Hh*.3f),Mix(C,.7f));if(Out)Trim(TConcrete,FVector(X,-5,G.Z1+13),FVector(W+44,18,26),S.Trim);
    if(R.FRand()<.6f)Planks(X,Hh*.5f,W,Hh*.7f,2,3);else Grime(GArt+(R.FRand()<.5f?AQuarantine:ASearch),X,140,W*.7f,W*.7f,FColor(160,30,20),-8.f);
    if(!(Where&8))Solid(FVector(X,12,Hh*.5f),FVector(W,20,Hh),0,TEXT("Wood"));break;}
   default:{ // a hole knocked or fallen through the wall
    const bool Gone=G.Kind==WayGone;
    for(int E:{-1,1})for(float Z=11;Z<G.Z1;Z+=22){const float P=R.FRandRange(2,Gone?34:20)*(1-.5f*Z/G.Z1);Box(S.Out,FVector(X+E*(W*.5f-P*.5f),12,Z),FVector(P,R.FRandRange(16,24),21),Shade(S.To,.55f,.9f),300);}
    if(!Gone||G.Z1<H-1)for(float U=-W*.5f+12;U<W*.5f;U+=24){const float P=R.FRandRange(2,20);Box(S.Out,FVector(X+U,12,G.Z1-P*.5f),FVector(23,R.FRandRange(14,24),P),Shade(S.To,.55f,.9f),300);}
    if(Gone)for(int i=0;i<5;i++){const FVector P(X+(i%2?-1:1)*W*.5f,12,R.FRandRange(20,G.Z1-20));Tube(TRust,P,P+FVector((i%2?1:-1)*R.FRandRange(24,60),R.FRandRange(-22,22),R.FRandRange(-26,8)),1.4f,1.2f,4,Rusty,false);}
    for(int i=0;i<(Gone?7:4);i++)Drop(LRubble,FVector(X+R.FRandRange(-.5f,.5f)*W,R.FRandRange(-90,110),0),Gone?1.5f:1.f);
    Stain(GDirt,FVector(X,20,.5),W*1.6f,260,0,FColor(92,84,72));if(!Gone&&(Where&2)&&R.FRand()<.6f)Entry(FVector(X,90,0));
   }
  }
 }
 // A wall on the plane y=0 facing -Y with its inner face at y=24.
 // Where: 1 outdoors, 2 at street level, 4 nothing behind it.
 // A damaged run of outside wall: courses knocked out of line at the ends, render gone from the edge, the pieces lying below.
 void Broken(float X0,float X1,float H,const FSkin& S,int Where){
  if((Where&3)!=3||X1-X0<90)return;FOwn Own(*this,FVector((X0+X1)*.5,0,40));const bool Brick=S.Out==TBrick,Render=S.Out==TPlaster||S.Out==TConcrete||S.Out==TPeel;if(!Brick&&!Render)return;
  for(int E:{-1,1}){
   const float Roll=R.FRand(),Pick=R.FRand(),Edge=E<0?X0:X1,From=Roll<.5f?0:R.FRandRange(60,FMath::Max(61.f,H-150)),Run=R.FRandRange(50,130);const int Rows=int(Run/7.6f);if(Pick>S.Age*.75f)continue;
   for(int i=0;i<Rows;i++){
    const float Z=From+4+i*7.6f,Bulge=FMath::Sin(PI*(i+.5f)/Rows);if(Z>H-6)break;
    if(Brick){if(R.FRand()<.55f)Box(TBrick,FVector(Edge-E*R.FRandRange(5,9),R.FRandRange(-3.f,1.f),Z),FVector(R.FRandRange(14,23),12,6.6f),Mix(S.To,R.FRandRange(.55f,.95f)),300,FRotator(0,R.FRandRange(-9,9),R.FRandRange(-3,3)));}
    else {const float W=FMath::Max(8.f,Bulge*R.FRandRange(24,46));Box(TBrick,FVector(Edge-E*W*.5f,-.1f,Z),FVector(W,2.2f,7.2f),FColor(118,92,80),300,FRotator::ZeroRotator,8);}
   }
   Drop(LRubble,FVector(Edge-E*R.FRandRange(6,30),R.FRandRange(-44,-20),.6-Lift),R.FRandRange(.7f,1.1f));
  }
 }
 void WallRun(float L,float H,TArray<FGap> Gaps,const FSkin& S,int Where){
  Gaps.Sort([](const FGap& A,const FGap& B){return A.X<B.X;});
  TFunction<void(float,float,float,float)> Piece=[&](float X0,float X1,float Z0,float Z1){
   if(X1-X0<1||Z1-Z0<1)return;if(X1-X0>1500){const float M=(X0+X1)*.5f;Piece(X0,M,Z0,Z1);Piece(M,X1,Z0,Z1);return;}const float X=(X0+X1)*.5f,Z=(Z0+Z1)*.5f;const int Skip=(Z0<=0?16:0)|(Z1>=H?32:0);
   Box(S.Out,FVector(X,7,Z),FVector(X1-X0,14,Z1-Z0),S.To,300,FRotator::ZeroRotator,8|Skip);
   if(!(Where&4)){TGuardValue<int> G(Band,(Where&1)?1:Band);Box(S.In,FVector(X,19,Z),FVector(X1-X0,10,Z1-Z0),S.Ti,300,FRotator::ZeroRotator,4|Skip);}
   if(!(Where&8))Solid(FVector(X,12,Z),FVector(X1-X0,24,Z1-Z0),0,Ring(S.Out));
  };
  float From=-L*.5f;
  for(const FGap& G:Gaps){
   const float X0=FMath::Max(From,G.X-G.W*.5f),X1=FMath::Min(L*.5f,G.X+G.W*.5f);if(X1-X0<20)continue;
   Piece(From,X0,0,H);Wear(From,X0,H,S,Where);Broken(From,X0,H,S,Where);Piece(X0,X1,0,G.Z0);if(G.Z0>20&&G.Z0<52&&!(Where&8)&&(G.Kind==WayBroken||G.Kind==WayShop||G.Kind==WayBreach))Sill((X0+X1)*.5f,0,24,0,X1-X0-4,G.Z0,3,Ring(S.Out));Piece(X0,X1,G.Z1,H);Opening({(X0+X1)*.5f,X1-X0,G.Z0,FMath::Min(G.Z1,H),G.Kind},S,Where,H);From=X1;
  }
  Piece(From,L*.5f,0,H);Wear(From,L*.5f,H,S,Where);Broken(From,L*.5f,H,S,Where);
 }
 // An unseen slope up to a low sill, so nobody catches a foot on it. Sides: 1 towards -Y, 2 towards +Y.
 FVector RungsAt=FVector(1e7);                 // the upper ladder of the fire escape on the house being built: no slope may stick out into it
 void Sill(float X,float Y0,float Y1,float Z,float W,float H,int Sides,const TCHAR* Surface){
  const float Run=H*1.25f,A=FMath::RadiansToDegrees(FMath::Atan2(H,Run)),L=FMath::Sqrt(H*H+Run*Run);
  for(int S:{-1,1})if(Sides&(S<0?1:2)){const FRotator Q(0,0,S*A);const FVector Mid(X,S<0?Y0-Run*.5f:Y1+Run*.5f,Z+H*.5f),Out=At(Mid);if(S<0&&Out.Z>RungsAt.Z+60&&FVector::DistSquared2D(Out,RungsAt)<FMath::Square(W*.5f+45))continue;Hull(Mid-Q.RotateVector(FVector::UpVector)*4,FVector(W,L,8),Q,Surface,false);}
 }
 // A floor or roof with holes. Top and underside have their own surfaces.
 void Slab(FTownRect A,float Z,const TArray<FTownRect>& Holes,int Top,FColor Ct,int Under,FColor Cu,float Thick=20){
  for(const auto& P:Minus({A},Holes)){
   const FVector C((P.X0+P.X1)*.5,(P.Y0+P.Y1)*.5,Z-Thick*.5),S(P.W(),P.D(),Thick);
   Box(Top,C,S,Ct,220,FRotator::ZeroRotator,31);Box(Under,C,S,Cu,300,FRotator::ZeroRotator,47);Box(Under,C,S-FVector(1,1,0),Cu,300,FRotator::ZeroRotator,48);Deck(C,S,Ring(Top)); // the edges half a centimetre in: flush with the wall they flickered
  }
 }
 void Rail(FVector A,FVector B,FColor C=FColor(96,74,56),int M=TRust,float H=98){
  const FVector D=B-A;const double L=D.Size();if(L<20)return;const FRotator Q=D.Rotation();const FVector Up(0,0,1);
  const int N=FMath::Max(1,int(L/115));for(int i=0;i<=N;i++){const FVector P=FMath::Lerp(A,B,double(i)/N);Tube(M,P,P+Up*H,2.3f,2.3f,5,C,false);}
  for(float Z:{H,H*.52f})Box(M,(A+B)*.5+Up*Z,FVector(L,4,4),C,160,Q);
  TGuardValue<bool> Gappy(Seethrough,true);Hull((A+B)*.5+Up*(H*.5+2),FVector(L,6,H-4),Q,TEXT("Metal"),false);
 }
 // Stairs climb towards +X from P. The collision is one smooth ramp through the steps.
 // Rails: 1 on the -Y side, 2 on the +Y side. Under: close off the space below.
 static float RunOf(float Rise){return Rise*1.27f;}
 void Flight(FVector P,float Yaw,float Rise,float Wide,int M,FColor C,int Rails,bool Under){
  FTurn T(*this,P,Yaw);const float Run=RunOf(Rise);const int N=FMath::RoundToInt(Rise/18.5f);const float Sr=Rise/N,St=Run/N;
  for(int i=0;i<N;i++){
   if(M==TMetal||M==TRust){Box(M,FVector(St*(i+.5f),0,Sr*(i+1)-2.5f),FVector(St+3,Wide-4,5),Shade(C),160);continue;}
   Box(M,FVector(St*(i+.5f)-1,0,Sr*(i+1)-2),FVector(St+4,Wide,4),Shade(C),160);Box(M,FVector(St*i+2,0,Sr*(i+.5f)),FVector(3,Wide-6,Sr),Mix(C,.62f),160,FRotator::ZeroRotator,1|4|8|32);
  }
  const FVector A(-St*.5f,0,0),Z(Run-St*.5f,0,Rise);const FRotator Q=(Z-A).Rotation();const float L=(Z-A).Size();
  for(int E:{-1,1})Box(M,(A+Z)*.5+FVector(0,E*(Wide*.5f-2),-9),FVector(L,5,32),Mix(C,.8f),160,Q);
  if(M!=TMetal&&M!=TRust)Box(TWood,(A+Z)*.5+FVector(0,0,-21),FVector(L,Wide-8,4),Mix(C,.5f),200,Q);
  Ramp(A,Z,Wide,Ring(M));
  for(int E:{-1,1})if(Rails&(E<0?1:2))Rail(A+FVector(St+42,E*(Wide*.5f+1),4+42*Rise/Run),Z+FVector(0,E*(Wide*.5f+1),4),M==TWood?Mix(C,.8f):FColor(84,66,52),M==TWood?TWood:TRust,92);
  if(Under){const float X=Run*.56f;Box(TWood,FVector(X,0,Rise*.56f*.5f-13),FVector(6,Wide,Rise*.56f-26),FColor(120,104,84),150);Solid(FVector(X,0,Rise*.56f*.5f-13),FVector(8,Wide,Rise*.56f-26),0,TEXT("Wood"));}
  if(R.FRand()<.4f)Stain(GDrag,FVector(-60,0,.5),90,200,90,Gore);
 }
 // P is the foot of the ladder; whoever climbs it faces +Y after the turn.
 void Ladder(FVector P,float Yaw,float Height,bool Cage=false,float Over=88){
  FTurn T(*this,P,Yaw);const FColor C(104,72,46);
  for(int E:{-1,1})Box(TRust,FVector(E*24,-4,(Height+Over)*.5f),FVector(5,8,Height+Over),C,160);
  for(float Z=26;Z<Height+4;Z+=29)Box(TRust,FVector(0,-4,Z),FVector(46,4,4),C,160,FRotator::ZeroRotator,3);
  if(Cage)for(float Z=240;Z<Height+60;Z+=95)for(int k=0;k<6;k++){const float A=PI+k*PI/6,B=A+PI/6;Tube(TRust,FVector(FMath::Cos(A)*40,FMath::Sin(A)*82-4,Z),FVector(FMath::Cos(B)*40,FMath::Sin(B)*82-4,Z),1.8f,1.8f,4,C,false);}
  const FVector Foot=At(FVector::ZeroVector),Way=F.TransformVectorNoScale(FVector(0,1,0));
  Field->Ladders.Add({Foot,Way,Foot.Z+Height});Field->Hops.Add({Foot-Way*58,Foot+Way*62+FVector(0,0,Height),0,true});
  Grime(GRust,0,Height*.4f,90,FMath::Min(Height*.7f,220.f),Rusty,-6);
 }
 // A metal walkway from A to B. Rails as for stairs, seen walking from A.
 void Catwalk(FVector A,FVector B,float Wide,int Rails=3,float Legs=0){
  const float L=FVector::Dist2D(A,B);FTurn T(*this,A,(B-A).Rotation().Yaw);const FColor C(110,78,54);
  Deck(FVector(L*.5f,0,-5),FVector(L,Wide,10),TEXT("Metal"));
  Box(TRust,FVector(L*.5f,0,-4),FVector(L,Wide-12,3),Mix(C,.8f),90);for(int E:{-1,1})Box(TRust,FVector(L*.5f,E*(Wide*.5f-4),-9),FVector(L,8,20),C,160);
  for(float X=30;X<L;X+=90)Box(TRust,FVector(X,0,-12),FVector(7,Wide-14,10),Mix(C,.6f),160);
  for(int E:{-1,1})if(Rails&(E<0?1:2))Rail(FVector(0,E*(Wide*.5f-4),0),FVector(L,E*(Wide*.5f-4),0),C);
  if(Legs>0)for(float X=40;X<L;X+=FMath::Max(260.f,L-80))for(int E:{-1,1}){Tube(TRust,FVector(X,E*(Wide*.5f-8),-Legs),FVector(X,E*(Wide*.5f-8),-10),7,7,6,C,false);Solid(FVector(X,E*(Wide*.5f-8),-Legs*.5f),FVector(16,16,Legs-14),0,TEXT("Metal"));}
 }
 // Loose planks laid across a gap between two roofs.
 void PlankBridge(FVector A,FVector B,float Wide=130){
  const float L=FVector::Dist(A,B);FTurn T(*this,A,(B-A).Rotation().Yaw);const float Up=B.Z-A.Z;const FRotator Q(FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Up/L,-1.f,1.f))),0,0);
  for(int i=0;i<5;i++)Box(TWood,FVector(L*.5f*FMath::Cos(FMath::DegreesToRadians(Q.Pitch)),(i-2)*Wide*.2f,Up*.5f-3+R.FRandRange(0,2)),FVector(L+R.FRandRange(10,70),Wide*.185f,5),Shade(FColor(170,148,116),.6f),150,Q);
  if(FMath::Abs(Up)<1)Deck(FVector(L*.5f,0,-4),FVector(L,Wide,8),TEXT("Wood"));else Ramp(FVector::ZeroVector,FVector(FMath::Sqrt(FMath::Square(L)-Up*Up),0,Up),Wide,TEXT("Wood"));
 }
 // Rooms and passages joined wherever their rectangles touch, all on one floor.
 void Burrow(const TArray<FRoomRect>& Rooms,float Z,float H,const FSkin& S,int Floor,FColor Cf){
  FTurn Down(*this,FVector(0,0,Z),0);TArray<FTownRect> Done;
  for(const auto& A:Rooms){
   for(const auto& P:Minus({A},Done)){
    Deck(FVector((P.X0+P.X1)*.5,(P.Y0+P.Y1)*.5,-10),FVector(P.W(),P.D(),20),Ring(Floor));
    for(double X=P.X0;X<P.X1-1;X+=1500)for(double Y=P.Y0;Y<P.Y1-1;Y+=1500){const double U=FMath::Min(X+1500,P.X1),V=FMath::Min(Y+1500,P.Y1);const FVector C((X+U)*.5,(Y+V)*.5,-10),Q(U-X,V-Y,20);Box(Floor,C,Q,Cf,240,FRotator::ZeroRotator,31);if(A.Lid)for(const auto& Z:Minus({{X,Y,U,V}},Shafts))Box(S.Out,FVector((Z.X0+Z.X1)*.5,(Z.Y0+Z.Y1)*.5,H+10),FVector(Z.W(),Z.D(),20),Mix(S.To,.8f),200,FRotator::ZeroRotator,47);
     // Hewn rock sags between the props and comes down lowest along the walls.
     if(A.Lid&&S.Out==TRock)for(const auto& Z:Minus({{X,Y,U,V}},Shafts)){const int Nu=FMath::Max(4,int(Z.D()/44)),Nv=FMath::Max(4,int(Z.W()/44));Drape(TRock,Nu,Nv,[&](int i,int j){const double Px=Z.X0+Z.W()*j/Nv,Py=Z.Y0+Z.D()*i/Nu,Wall=FMath::Min(FMath::Min(Px-A.X0,A.X1-Px),FMath::Min(Py-A.Y0,A.Y1-Py));return FVector(Px,Py,H-5-15*FMath::Square(double(Rough(Px,Py,130))+.55)-26*FMath::Square(FMath::Clamp(1-Wall/70,0.,1.)));},Mix(S.To,.85f),240);}}
   }
   Done.Add(A);
   for(int Side=0;Side<4;Side++){
    const bool AlongX=Side%2==0;const double Line=Side==0?A.Y0:Side==1?A.X1:Side==2?A.Y1:A.X0,Off=Line+(Side==0||Side==3?-1:1);
    TArray<FVector2D> Left;Left.Add(AlongX?FVector2D(A.X0,A.X1):FVector2D(A.Y0,A.Y1));
    TArray<FTownRect> Others;for(const auto& O:Rooms)if(&O!=&A)Others.Add(O);Others.Append(Mouths);
    for(const auto& O:Others){
     if(AlongX?(Off<O.Y0||Off>O.Y1):(Off<O.X0||Off>O.X1))continue;const double C0=AlongX?O.X0:O.Y0,C1=AlongX?O.X1:O.Y1;
     TArray<FVector2D> Next;for(const auto& V:Left){if(C1<=V.X||C0>=V.Y){Next.Add(V);continue;}if(C0-V.X>1)Next.Add(FVector2D(V.X,C0));if(V.Y-C1>1)Next.Add(FVector2D(C1,V.Y));}Left=MoveTemp(Next);
    }
    for(const auto& V:Left){
     const double Mid=(V.X+V.Y)*.5,L=V.Y-V.X;
     FTurn T(*this,AlongX?FVector(Mid,Line,0):FVector(Line,Mid,0),Side==0?180.f:Side==1?-90.f:Side==2?0.f:90.f);WallRun(L,H,{},S,4);
    }
   }
  }
 }
 // ---- rooms ------------------------------------------------------------------
 TArray<int> Kit(int Room){
  switch(Room){
   case RShop:return {IShelf,IShelf,ICounter,IRack,IShelf,ICrates};case RHome:return {ISofa,ITelly,IWardrobe,IKitchen,IFridge,IDesk,ITable};case RBed:return {IBed,IWardrobe,IDesk,IBed,IShelf};
   case RWard:return {IGurney,IGurney,ICabinet,IGurney,ISink,ILockers};case RMorgue:return {IGurney,IBodies,ICabinet,ILockers,IGurney,ISink};case ROffice:return {IDesk,IFiles,IFiles,IDesk,IShelf,ISofa};
   case RStore:return {ICrates,IRack,IBarrels,IRack,IPallet,IWorkbench};case RCamp:return {IMattress,IMattress,ICrates,ITable,IMattress,IBarrels};case RBath:return {ISink,ITub,ISink,ILockers};
   case RWorks:return {IWorkbench,IEngine,IRack,IBarrels,IWorkbench,IPallet};case RLab:return {IServer,IServer,IDesk,IFiles,IServer,ICabinet};case RMess:return {ITable,IKitchen,ITable,IFridge,ICrates};case RBunk:return {IBunk,ILockers,IBunk,IBunk,IDesk};
  }
  return {};
 }
 // Furnish a room along its walls, staying clear of every doorway, window step and stair.
 // How many separate pieces the floor of a room falls into for someone 36 wide on each side.
 static int Pieces(const FTownRect& A,const TArray<FTownRect>& Full){
  constexpr double S=30,Pad=42;const int W=FMath::Clamp(int(A.W()/S),1,160),D=FMath::Clamp(int(A.D()/S),1,160);TArray<uint8> C;C.SetNumZeroed(W*D);
  for(const auto& Q:Full)for(int y=FMath::Max(0,int((Q.Y0-Pad-A.Y0)/S));y<FMath::Min(D,int((Q.Y1+Pad-A.Y0)/S)+1);y++)for(int x=FMath::Max(0,int((Q.X0-Pad-A.X0)/S));x<FMath::Min(W,int((Q.X1+Pad-A.X0)/S)+1);x++)C[y*W+x]=1;
  for(int y=0;y<D;y++)for(int x=0;x<W;x++)if(x==0||y==0||x==W-1||y==D-1)C[y*W+x]=1;
  int N=0;TArray<int32> Open;for(int i=0;i<W*D;i++){if(C[i])continue;int Size=0;Open.Add(i);C[i]=1;while(Open.Num()){const int I=Open.Pop(EAllowShrinking::No);Size++;for(int Q:{I-1,I+1,I-W,I+W})if(!C[Q]){C[Q]=1;Open.Add(Q);}}N+=Size>3;}return N;
 }
 TArray<FTownRect> Blocked;                   // stairs and shafts that cut a floor in two, building space
 void Dress(const FTownRect& A,int Room,TArray<FTownRect> Keep,int Most){
  TArray<FTownRect> Full=Blocked;const int Whole=Pieces(A,Full);
  const auto Items=Kit(Room);if(Items.IsEmpty())return;TGuardValue<int> G(Band,1);int Done=0;
  for(int Try=0;Try<Most*5&&Done<Most;Try++){
   const int I=Items[(Done+Try/5)%Items.Num()],Side=R.RandRange(0,3);const FVector S=Footprint(I);
   const double Len=Side%2?A.D():A.W(),Across=Side%2?A.W():A.D();if(Len<S.X+20||Across<S.Y+150)continue;
   const double U=R.FRandRange(0,1)*(Len-S.X-12)+S.X*.5+6;FTownRect Q;FVector P;float Yaw;
   if(Side==0){P=FVector(A.X0+U,A.Y0,0);Yaw=0;Q={P.X-S.X*.5,P.Y,P.X+S.X*.5,P.Y+S.Y};}
   else if(Side==2){P=FVector(A.X0+U,A.Y1,0);Yaw=180;Q={P.X-S.X*.5,P.Y-S.Y,P.X+S.X*.5,P.Y};}
   else if(Side==1){P=FVector(A.X1,A.Y0+U,0);Yaw=90;Q={P.X-S.Y,P.Y-S.X*.5,P.X,P.Y+S.X*.5};}
   else{P=FVector(A.X0,A.Y0+U,0);Yaw=-90;Q={P.X,P.Y-S.X*.5,P.X+S.Y,P.Y+S.X*.5};}
   bool Free=true;for(const auto& K:Keep)Free&=!Q.Hits(K,4);if(!Free)continue;
   Full.Add(Q);if(Pieces(A,Full)>Whole){Full.Pop();continue;}
   {FTurn T(*this,P,Yaw);Item(I);}
   // Leave a way past, and never a pocket too narrow to walk out of.
   Keep.Add({Q.X0-6,Q.Y0-6,Q.X1+6,Q.Y1+6});Done++;
  }
  const double Area=A.W()*A.D()/1e5;
  static const std::initializer_list<int> Mess={LPaper,LPaper,LCans,LRubble,LSplinter,LShard};
  Strew(A,.6f,int(Area*2.6)+2,Mess);
  for(int i=0;i<int(Area*.7)+1;i++){const int K=R.RandRange(0,6);static const int Kinds[]={GDirt,GPuddle,GRing,GBlood,GDrag,GDirt,GMold};const float Sz=R.FRandRange(110,260);Stain(Kinds[K],FVector(R.FRandRange(A.X0+50,A.X1-50),R.FRandRange(A.Y0+50,A.Y1-50),0),Sz,Sz*R.FRandRange(.6f,1.2f),R.FRandRange(0,360),K==1?FColor(20,18,14):K==3||K==4?Gore:K==6?Mould:Soil);}
 }
 // Ceiling work: joists or pipes, sagging cable, sometimes a lamp that still has power.
 void Overhead(const FTownRect& A,float H,int Room,float Dark){
  TGuardValue<int> G(Band,1);const bool Works=Room==RWorks||Room==RStore||Room==RLab||Room==RMorgue||Room==RWard;const double X=(A.X0+A.X1)*.5,Y=(A.Y0+A.Y1)*.5;
  if(Works){for(double T:{.22,.30,.74}){const double V=FMath::Lerp(A.Y0,A.Y1,T);Tube(T>.7?TRust:TMetal,FVector(A.X0,V,H-16),FVector(A.X1,V,H-16),T>.7?9:5,T>.7?9:5,7,T>.7?FColor(120,84,58):FColor(104,106,100),false);
   for(double E:{A.X0,A.X1})if(!Blind){const int M=T>.7?TRust:TMetal;const float Rd=T>.7?9:5;const FColor Cp=T>.7?FColor(96,66,46):FColor(84,86,80);const FVector Q(E+(E>X?-Rd:Rd),V,H-16);Flange(M,FVector(E,V,H-16),FVector(1,0,0),Rd,Cp,3);Tube(M,Q,Q+FVector(0,0,16),Rd,Rd,7,Cp,false);}}}
  else for(double V=A.Y0+50;V<A.Y1-20;V+=110)Box(TWood,FVector(X,V,H-7),FVector(A.W(),11,14),FColor(96,80,62),200,FRotator::ZeroRotator,3|32);
  const FVector P(X+R.FRandRange(-.18f,.18f)*A.W(),Y-R.FRandRange(0,.18f)*A.D(),H);
  const bool On=R.FRand()>Dark;const bool Cold=Works||R.FRand()<.2f;const FColor C=Cold?FColor(188,214,226):FColor(255,176,104);const int Fl=On?(R.FRand()<.55f?1+R.RandRange(0,2):0):0;
  if(Cold){const float Tilt=R.FRand()<.4f?R.FRandRange(-14,14):0;Swing(P,R.RandRange(0,1)*90,1.4f,.8f,[&](){for(int e:{-1,1})Tube(TMetal,FVector(e*52,0,0),FVector(e*52,0,-24),.9f,.9f,4,FColor(40,40,40),false);Box(TMetal,FVector(0,0,-27),FVector(132,20,8),FColor(120,122,116),160,FRotator(Tilt,0,0));Box(On?TGlow:TGlass,FVector(0,0,-32),FVector(124,9,4),On?FColor(150,176,190):FColor(40,44,44),160,FRotator(Tilt,0,0));});}
  else Swing(P,0,2.6f,1.1f,[&](){Tube(TDark,FVector::ZeroVector,FVector(0,0,-46),.9f,.9f,4,FColor(20,20,20),false);Tube(TMetal,FVector(0,0,-58),FVector(0,0,-44),20,5,9,FColor(66,72,62));Tube(On?TGlow:TGlass,FVector(0,0,-66),FVector(0,0,-56),4,6,7,On?FColor(255,186,110):FColor(40,40,36));});
  if(On){Light(P-FVector(0,0,74),C,FMath::Clamp(FMath::Max(A.W(),A.D())*.9,520.,900.),Cold?3000:2600,.25f,Fl);if(Fl)Noise(FAtmosphere::Buzz,P-FVector(0,0,60));}
  if(R.FRand()<.5f){const FVector Q(R.FRandRange(A.X0+40,A.X1-40),R.FRandRange(A.Y0+40,A.Y1-40),H);Swing(Q,R.FRandRange(0,360),3.4f,.7f,[&](){FVector L=FVector::ZeroVector;for(int k=0;k<5;k++){const FVector N=L+FVector(R.FRandRange(-9,9),R.FRandRange(-9,9),-R.FRandRange(12,24));Tube(TDark,L,N,1.1f,1.1f,4,FColor(16,16,16),false);L=N;}});}
  if(R.FRand()<.45f){Noise(FAtmosphere::Drip,FVector(P.X+90,P.Y+60,1));Stain(GPuddle,FVector(P.X+90,P.Y+60,0),170,140,0,FColor(18,18,16));}
 }
 // ---- whole buildings --------------------------------------------------------
 // Exterior walls with openings, floors, stairs from cellar to roof, and furnished rooms.
 static constexpr float Lift=4;
 static bool HasFlight(const FBuild& B){return B.W-48>=112+RunOf(FMath::Max(B.Rise,B.Deep))+112&&B.Rise<450;}
 static TArray<int> Hands(const FBuild& B){TArray<int> H;H.Add(B.Hand);if(B.Twin&&HasFlight(B))H.Add(-B.Hand);return H;}
 static double StairX(const FBuild& B,int Hand){return -Hand*(B.W*.5-24-112);}
 static FTownRect StairHole(const FBuild& B,int From,int Hand){ // the hole above level From
  const double Iy=B.D*.5-24,Ix=B.W*.5-24;const float Run=RunOf(From<0?B.Deep:B.Rise);
  if(HasFlight(B)||From<0&&B.W>820){const double X=StairX(B,Hand);return Span(X+Hand*Run*.18,Iy-156,X+Hand*(Run-11),Iy);}
  const double X=(From&1?-1:1)*Hand*Ix*.46;return {X-62,Iy-250,X+62,Iy-132};
 }
 static FTownRect StairSpace(const FBuild& B,int From,int Hand){ // what the stairs up from a level need kept clear
  const double Iy=B.D*.5-24;const float Run=RunOf(From<0?B.Deep:B.Rise);if(HasFlight(B)||From<0&&B.W>820){const double X=StairX(B,Hand);return Span(X-Hand*130,Iy-160,X+Hand*(Run+140),Iy);}
  const auto H=StairHole(B,From,Hand);return {H.X0-40,H.Y0-150,H.X1+40,H.Y1+150};
 }
 void Openings(const FBuild& B,int Side,int k,float L,TArray<FGap>& Gaps){
  const bool Tall=B.Rise>450,Steps=HasFlight(B);const int N=FMath::Max(1,int((L-70)/B.Pane));
  for(int i=0;i<N;i++){
   const float X=-L*.5f+(i+.5f)*L/N;bool Free=true;for(const auto& G:Gaps)Free&=FMath::Abs(G.X-X)>(G.W+150)*.5f+14;if(!Free||R.FRand()<.07f)continue;
   const float Roll=R.FRand();
   if(Roll<B.Broken&&!B.Closed&&!(Side==2&&Steps)&&!Tall)Gaps.Add({X,150,45,238,WayBroken});
   else Gaps.Add({X,FMath::Min(Tall?130.f:110.f,L/N-60),Tall?150.f:k?92.f:100.f,Tall?B.Rise-150:FMath::Min(232.f,B.Rise-52),Roll<B.Broken+B.Boarded?WayBoarded:Roll>1-B.Lit?WayLit:WayGlass});
  }
 }
 void StairKeep(const FBuild& B,int From,int Hand,TArray<FTownRect>& Keep){ // the flight, and room to step on and off at both ends
  Keep.Add(StairSpace(B,From,Hand));Blocked.Add(HasFlight(B)||From<0&&B.W>820?Span(StairX(B,Hand),B.D*.5-24-156,StairX(B,Hand)+Hand*RunOf(From<0?B.Deep:B.Rise),B.D*.5-24):StairHole(B,From,Hand));if(!HasFlight(B)&&!(From<0&&B.W>820))return;
  const double Iy=B.D*.5-24,X=StairX(B,Hand),Run=RunOf(From<0?B.Deep:B.Rise);Keep.Add(Span(X-Hand*130,Iy-330,X+Hand*80,Iy-150));Keep.Add(Span(X+Hand*(Run-40),Iy-330,X+Hand*(Run+230),Iy-150));
 }
 void Structure(const FBuild& B){
  const double Ix=B.W*.5-24,Iy=B.D*.5-24;const bool Steps=HasFlight(B);const auto Sides=Hands(B);
  const int Low=B.Deep>0?-1:0,Top=B.Rise>450||B.Closed?0:B.Roof==0?B.Levels:B.Levels-1;
  FTurn Raise(*this,FVector(0,0,Lift),0);const FTownRect Inner{-Ix,-Iy,Ix,Iy};const FColor Wood=Shade(FColor(120,98,74),.75f);const bool Stone=B.S.Out==TConcrete||B.Hall;
  const double Sy=Iy-76;
  auto Climb=[&](int From,float Rise,int M,FColor C,bool Under){
   for(int H:Sides){if(Steps||From<0&&B.W>820)Flight(FVector(StairX(B,H),Sy,0),H>0?0:180,Rise,150,M,C,H>0?1:2,Under);else{const auto O=StairHole(B,From,H);Ladder(FVector((O.X0+O.X1)*.5,O.Y1,0),0,Rise);}}
  };
  if(B.Deep>0){
   TArray<FRoomRect> Rooms;Rooms.Add({Inner.X0,Inner.Y0,Inner.X1,Inner.Y1,false});Rooms.Append(B.Dig);
   FSkin S;S.Out=TConcrete;S.To=FColor(112,108,98);if(B.S.Out==TBrick&&!B.Hall){S.Out=TBrick;S.To=FColor(140,126,116);}if(B.Cellar==RMorgue){S.Out=TTile;S.To=FColor(126,138,130);}
   Burrow(Rooms,-B.Deep,B.Deep-20,S,B.Cellar==RMorgue?TTile:TConcrete,B.Cellar==RMorgue?FColor(104,110,102):FColor(96,92,84));Pit(Inner);
   // A passage outside is lower than the cellar it opens into: a lintel closes the step in the roof, a plate the one in the floor.
   for(const auto& M:Mouths)for(const auto& G:B.Dig)if(M.Hits(G,2)){
    const bool Along=FMath::Min(M.X1,G.X1)-FMath::Max(M.X0,G.X0)>40;const double Low_=B.Deep-Crust-Lift-1,High=B.Deep-20;FTurn At_(*this,FVector(0,0,-B.Deep),0);
    if(Along){const double E=M.Y0<G.Y0?G.Y0:G.Y1,In=M.Y0<G.Y0?1:-1,X0=FMath::Max(M.X0,G.X0),X1=FMath::Min(M.X1,G.X1);Box(S.Out,FVector((X0+X1)*.5,E+In*7,(Low_+High)*.5),FVector(X1-X0,16,High-Low_),Mix(S.To,.8f),200);Box(TMetal,FVector((X0+X1)*.5,E,-2),FVector(X1-X0,34,5.6f),FColor(70,70,66),160);}
    else {const double E=M.X0<G.X0?G.X0:G.X1,In=M.X0<G.X0?1:-1,Y0=FMath::Max(M.Y0,G.Y0),Y1=FMath::Min(M.Y1,G.Y1);Box(S.Out,FVector(E+In*7,(Y0+Y1)*.5,(Low_+High)*.5),FVector(16,Y1-Y0,High-Low_),Mix(S.To,.8f),200);Box(TMetal,FVector(E,(Y0+Y1)*.5,-2),FVector(34,Y1-Y0,5.6f),FColor(70,70,66),160);}
   }
   FTurn Down(*this,FVector(0,0,-B.Deep),0);TArray<FTownRect> Keep;Blocked.Reset();for(int H:Sides)StairKeep(B,-1,H,Keep);
   for(const auto& D:B.Dig)if(D.Hits(Inner,3)){FTownRect K=D;K.X0-=130;K.X1+=130;K.Y0-=130;K.Y1+=130;Keep.Add(K);}
   {TGuardValue<int> G(Band,1);Climb(-1,B.Deep,TConcrete,FColor(104,100,92),true);}
   Dress(Inner,B.Cellar,Keep,FMath::Clamp(int(B.W*B.D/80000),4,14));Overhead(Inner,B.Deep-20,RStore,.4f);if(B.W>1300)for(int e:{-1,1})Overhead({e<0?-Ix:Ix*.3,-Iy,e<0?-Ix*.3:Ix,Iy},B.Deep-20,RStore,.4f);
   Stain(GPuddle,FVector(0,-Iy*.3,0),FMath::Min(B.W*.7,520.),FMath::Min(B.D*.5,360.),0,FColor(16,17,14));Noise(FAtmosphere::Drip,FVector(0,-Iy*.3,0));
   const double Far=-StairX(B,B.Hand)*.55;Cache(FVector(Far,-Iy+70,0));Entry(FVector(Far*1.1,-Iy+80,0));Check(FVector(0,-Iy+80,0));
  }
  const int Scene=R.RandRange(0,FMath::Max(0,B.Levels-1)),What=Interiors%8;
  if(B.Closed)Solid(FVector(0,0,B.Levels*B.Rise*.5),FVector(B.W,B.D,B.Levels*B.Rise),0,Ring(B.S.Out));
  for(int k=0;k<B.Levels;k++){
   FTurn Up(*this,FVector(0,0,k*B.Rise),0);const float H=B.Rise-20;TArray<FTownRect> Holes,Keep;Blocked.Reset();
   for(int S:Sides){if(k>Low)Holes.Add(StairHole(B,k-1,S));if(k<Top)StairKeep(B,k,S,Keep);if(k>Low)StairKeep(B,k-1,S,Keep);}
   const bool Fallen=B.Collapse&&k==B.Levels-1;const int Broke=B.Hand>0?1:3;
   for(int Side=0;Side<4;Side++){ // the walls along Y fit between the others
    const float L=Side%2?B.D-48:B.W;TArray<FGap> Gaps=k<4?B.Ways[Side][k]:TArray<FGap>();
    if(Fallen&&(Side==0||Side==Broke))Gaps.Add({Side==0?B.Hand*(B.W*.5f-150):(-(B.D-48)*.5f+130)*B.Hand,Side==0?300.f:260.f,0,H+20,WayGone});
    if(!B.Joined[Side])Openings(B,Side,k,L,Gaps);
    for(const auto& G:Gaps)if(G.Z0<60&&G.Kind!=WayShut){ // keep the step inside free
     const FTransform T(FRotator(0,FaceYaw(Side),0),FacePoint(Side,B.W,B.D));const FVector P=T.TransformPosition(FVector(G.X-G.W*.5-20,0,0)),Q=T.TransformPosition(FVector(G.X+G.W*.5+20,170,0));Keep.Add(Span(P.X,P.Y,Q.X,Q.Y));
    }
    if(B.Closed&&B.Joined[Side]){ // hidden by the neighbour, except the storeys that stand above a lower one
     if(k<2)continue;FTurn Face(*this,FacePoint(Side,B.W,B.D),FaceYaw(Side));FOwn Own(*this,FVector(0,0,90));WallRun(L,B.Rise,{},B.S,13);continue;
    }
    FTurn Face(*this,FacePoint(Side,B.W,B.D),FaceYaw(Side));WallRun(L,B.Rise,Gaps,B.S,(B.Joined[Side]?0:1)|(k==0?2:0)|(B.Closed?12:0));
   }
   if(B.Closed)continue;
   Slab(Inner,0,Holes,B.FloorM,B.FloorT,TPeel,Mix(B.S.Ti,.7f));
   {TGuardValue<int> G(Band,1);if(k<Top)Climb(k,B.Rise,Stone?TConcrete:TWood,Stone?FColor(120,116,106):Wood,k==Low);for(int i=0;i<Holes.Num();i++)Guard(B,Holes[i],Steps||k==0&&B.W>820,k>=Top,Sides[i%Sides.Num()]);}
   // Cross walls: rooms along the front, a corridor beside the stairs along the back.
   const double Free=2*Iy-160-(B.Hall?194:150);TArray<FTownRect> Cells;FSkin In=B.S;In.Out=B.S.In;In.To=B.S.Ti;TGuardValue<int> Bn(Band,1);
   if(B.W>=900&&Free>200&&!Fallen&&B.Rise<450&&(B.Hall||R.FRand()<.75f)){
    const int N=B.Hall?FMath::Max(2,int(B.W/560)):B.W>1500?3:2;double From=-Ix;
    for(int i=1;i<=N;i++){
     double X=i==N?Ix:-Ix+2*Ix*i/N+R.FRandRange(-40,40);
     if(i<N){bool Ok=true;for(const auto& K:Keep)Ok&=!K.Hits({X-20,-Iy,X+20,-Iy+Free});if(!Ok){X+=170;Ok=true;for(const auto& K:Keep)Ok&=!K.Hits({X-20,-Iy,X+20,-Iy+Free});}if(!Ok)continue;
      TArray<FGap> G;if(Free>330&&(!B.Hall||R.FRand()<.5f))G.Add({0,176,0,226,R.FRand()<.4f?WayBreach:WayArch});FTurn T(*this,FVector(X+12,-Iy+Free*.5,0),90);WallRun(Free,H,G,In,0);if(G.Num())Keep.Add({X-160,-Iy+Free*.5-110,X+160,-Iy+Free*.5+110});}
     Cells.Add({From+(From>-Ix?14:0),-Iy,X-(i<N?14:0),-Iy+Free});From=X;
    }
    if(B.Hall){TArray<FGap> G;for(const auto& C:Cells){const double X=(C.X0+C.X1)*.5+R.FRandRange(-60,60);G.Add({float(X),176,0,226,R.FRand()<.25f?WayBreach:WayDoor});Keep.Add({X-110,-Iy+Free-170,X+110,-Iy+Free});}
     {FTurn T(*this,FVector(0,-Iy+Free+0.,0),0);WallRun(2*Ix,H,G,In,0);}Strew({-Ix+40,-Iy+Free+40,Ix-40,Iy-180},.6f,int(B.W/110),{LPaper,LRubble,LCans,LPaper});for(double X=-Ix+300;X<Ix-200;X+=620)Overhead({X-240,-Iy+Free+30,X+240,-Iy+Free+180},H,RWard,B.Dark);for(int i=0;i<int(B.W/400);i++)Stain(R.FRand()<.5f?GDrag:GBlood,FVector(R.FRandRange(-Ix+100,Ix-100),-Iy+Free+110,0),R.FRandRange(150,300),110,R.FRandRange(-10,10),Gore);}
   }else Cells.Add(Inner);
   if(Fallen){Keep.Add(Span(B.Hand*Ix,-Iy,B.Hand*(Ix-300),-Iy+280));for(int i=0;i<9;i++)Drop(LRubble,FVector(B.Hand*(Ix-R.FRandRange(20,280)),-Iy+R.FRandRange(10,250),0),1.7f);}
   const int Room=B.Rooms[FMath::Min(k,5)];
   if(!B.Hall&&k==Scene)for(double U:{.5,.24,.76}){
    const auto& C=Cells[0];const double X=FMath::Lerp(C.X0,C.X1,U);const FTownRect Q{X-92,-Iy,X+92,-Iy+118};if(Q.X0<C.X0+4||Q.X1>C.X1-4)continue;bool Ok=true;for(const auto& Z:Keep)Ok&=!Q.Hits(Z);if(!Ok)continue;
    {FTurn S(*this,FVector(X,-Iy,0),0);Tale(What);}Keep.Add(Q);break;}
   for(int i=0;i<Cells.Num();i++){const auto& C=Cells[i];const int Use=i&&B.Mixed?B.Rooms[(k+i)%6]:Room;if(k>0&&R.FRand()<.4f){const FVector P((C.X0+C.X1)*.5,-Iy+75,0);Cache(P);Keep.Add({P.X-90,P.Y-90,P.X+90,P.Y+100});}Dress(C,Use,Keep,FMath::Clamp(int(C.W()*C.D()/52000),3,16));Overhead(C,H,Use,B.Dark);if(B.Hall)Check(FVector((C.X0+C.X1)*.5,-Iy+Free-90,0));}
   Check(FVector(StairX(B,B.Hand)+B.Hand*200,Iy-215,0));
   if(k==0){Interiors++;TownRooms.Add(At(FVector(0,-Iy+110,100)));}
  }
  {
   Blocked.Reset();FTurn Up(*this,FVector(0,0,B.Levels*B.Rise),0);TArray<FTownRect> Holes=B.Hatches;if(Top==B.Levels)for(int H:Sides)Holes.Add(StairHole(B,B.Levels-1,H));
   if(B.Collapse&&!B.Closed)Holes.Add(Span(B.Hand*(B.W*.5+2),-B.D*.5-2,B.Hand*(B.W*.5-290),-B.D*.5+270));
   if(B.Roof!=1){
    const bool Iced=Field->District==3;Slab({-B.W*.5,-B.D*.5,B.W*.5,B.D*.5},0,Holes,Iced?TSnow:TDark,Iced?FColor(158,168,180):FColor(38,38,40),TPeel,Mix(B.S.Ti,.6f));
    for(int Side=0;Side<4;Side++){
     const float L=Side%2?B.D-44:B.W;FTurn Face(*this,FacePoint(Side,B.W,B.D),FaceYaw(Side));const bool Cut=B.Collapse&&!B.Closed&&(Side==0||Side==(B.Hand>0?1:3));const float Sgn=Side==0?B.Hand:-B.Hand,Gap=Cut?292:0;
     Box(B.S.Out,FVector(-Sgn*Gap*.5f,11,22),FVector(L-Gap,22,46),B.S.To);Box(TConcrete,FVector(-Sgn*Gap*.5f,11,45),FVector(L-Gap+4,30,5),B.S.Trim);Solid(FVector(-Sgn*Gap*.5f,11,23),FVector(L-Gap,22,46));
     if(Top==B.Levels&&Top>0){TArray<FTownRect> Cut2;if(Side==2)for(const auto& O:Holes)if(O.Y1>B.D*.5-110)Cut2.Add({-O.X1-60,-1,-O.X0+60,2});
      for(const auto& P:Minus({{-Sgn*Gap*.5-(L-Gap)*.5,0,-Sgn*Gap*.5+(L-Gap)*.5,1}},Cut2))Sill((P.X0+P.X1)*.5,0,22,0,P.W(),46,2,Ring(B.S.Out));}
    }
    if(Top==B.Levels&&Top>0){int i=B.Hatches.Num();for(int H:Sides){if(Steps)Hut(B,H);else Guard(B,Holes[i],false,true,H);i++;}Check(FVector(StairX(B,B.Hand)+B.Hand*200,-Iy+120,0));if(R.FRand()<.5f)Cache(FVector(-StairX(B,B.Hand)*.6,-Iy+70,0));}
    if(!B.Bare)Rooftop(B,Holes);
   }else if(!B.Closed&&!B.Vault)Slab({-B.W*.5,-B.D*.5,B.W*.5,B.D*.5},0,Holes,TWood,FColor(80,70,58),TPeel,Mix(B.S.Ti,.6f));
  }
 }
 void Guard(const FBuild& B,const FTownRect& O,bool Steps,bool Last,int Hand){
  const FColor C(92,72,54);
  if(!Steps){for(int e:{-1,1}){const double X=e<0?O.X0:O.X1;Rail(FVector(X,O.Y0,0),FVector(X,O.Y1,0),C,TWood,92);}return;}
  Rail(FVector(O.X0,O.Y0-2,0),FVector(O.X1,O.Y0-2,0),C,TWood,92);if(Last){const double X=Hand>0?O.X0:O.X1;Rail(FVector(X,O.Y0,0),FVector(X,O.Y1,0),C,TWood,92);}
 }
 // The little house over the head of the roof stairs.
 void Hut(const FBuild& B,int Hand){
  const auto O=StairHole(B,B.Levels-1,Hand);const double Y1=B.D*.5-22,Y0=O.Y0-6;const double A=Hand>0?O.X0-26:O.X1+26,Z=Hand>0?O.X1+44:O.X0-44,X=(A+Z)*.5,L=FMath::Abs(Z-A);const FColor C=Mix(B.S.To,.85f);const int M=B.S.Out==TBrick?TPlaster:TRust;
  auto Side=[&](FVector P,FVector S){Box(M,P,S,C);Solid(P,S);};
  Side(FVector(X,Y0-9,118),FVector(L,16,236));Side(FVector(X,Y1-4,118),FVector(L,16,236));Side(FVector(A-Hand*8,(Y0+Y1)*.5,118),FVector(16,Y1-Y0+18,236));
  Box(TRust,FVector(X,(Y0+Y1)*.5,241),FVector(L+46,Y1-Y0+52,8),FColor(110,88,70),200,FRotator(0,0,2));Deck(FVector(X,(Y0+Y1)*.5,240),FVector(L+40,Y1-Y0+44,10),TEXT("Metal"));
  Box(TGlow,FVector(Z,Y0-24,206),FVector(14,14,10),FColor(150,84,32));if(R.FRand()<.5f)Light(FVector(Z+Hand*30,Y0-30,196),FColor(255,150,80),620,1500,.7f,2);
  {FTurn T(*this,FVector(X,Y0-17,0),0);Grime(GStreak,0,150,L*.9f,170,Streak);Grime(GRust,-L*.2f,190,90,120,Rusty);if(R.FRand()<.4f)Grime(GArt+(R.FRand()<.5f?AHelp:AGod),0,120,150,150,FColor(180,170,150),1.5f);}
 }
 // Vents, tanks, aerials and what people left behind when the roof was the last safe place.
 void Rooftop(const FBuild& B,const TArray<FTownRect>& Holes){
  TArray<FTownRect> Busy;for(auto H:Holes)Busy.Add({H.X0-190,H.Y0-150,H.X1+190,H.Y1+60});
  auto Room=[&](float W,float D,FVector& P){for(int Try=0;Try<14;Try++){P=FVector(R.FRandRange(-1,1)*(B.W*.5f-W*.5f-160),R.FRandRange(-1,1)*(B.D*.5f-D*.5f-150),0);if(B.W-W<330||B.D-D<310)return false;const FTownRect Q{P.X-W*.5,P.Y-D*.5,P.X+W*.5,P.Y+D*.5};bool Free=true;for(const auto& K:Busy)Free&=!Q.Hits(K);if(Free){Busy.Add({Q.X0-130,Q.Y0-130,Q.X1+130,Q.Y1+130});return true;}}return false;};
  FVector P;const int Extras=1+int(B.W*B.D/330000);
  for(int i=0;i<Extras;i++)switch(R.RandRange(0,5)){
   case 0:if(Room(150,110,P)){FTurn T(*this,P,0);Box(TRust,FVector(0,0,52),FVector(146,104,88),Shade(FColor(104,110,106)));Tube(TDark,FVector(0,0,97),FVector(0,0,101),40,40,14,FColor(18,18,18));for(int k=0;k<6;k++)Box(TMetal,FVector(-60+k*24,-54,52),FVector(5,5,66),FColor(70,74,72));Solid(FVector(0,0,50),FVector(150,108,100),0,TEXT("Metal"));Stain(GRust,FVector(0,-90,0),130,120,0,Rusty);}break;
   case 1:if(Room(150,150,P)){FTurn T(*this,P,0);for(int a:{-1,1})for(int b:{-1,1})Box(TWood,FVector(a*48,b*48,45),FVector(10,10,90),FColor(92,76,58));Tube(TWood,FVector(0,0,90),FVector(0,0,230),74,74,14,FColor(136,112,88),false);for(float Z:{104.f,160.f,216.f})Tube(TMetal,FVector(0,0,Z),FVector(0,0,Z+6),76,76,14,FColor(60,54,48),false);Tube(TShingle,FVector(0,0,230),FVector(0,0,290),84,2,14,FColor(100,96,94),false);Solid(FVector(0,0,115),FVector(118,118,230),0,TEXT("Wood"));Noise(FAtmosphere::Drip,FVector(60,0,0));}break;
   case 2:if(Room(230,200,P)){FTurn T(*this,P,R.RandRange(0,3)*90);Tent();}break;
   case 3:if(Room(60,60,P)){Swing(P+FVector(0,0,0),0,.5f,1.2f,[&](){Tube(TMetal,FVector::ZeroVector,FVector(0,0,330),4,2,6,FColor(90,92,88),false);for(int k=0;k<5;k++)Box(TMetal,FVector(0,0,190+k*30),FVector(130-k*18,3,3),FColor(96,98,94));});Solid(P+FVector(0,0,60),FVector(20,20,120),0,TEXT("Metal"));}break;
   case 4:if(Room(120,200,P)){FTurn T(*this,P,0);Item(IBodies);Noise(FAtmosphere::Flies,FVector(0,60,20));}break;
   default:if(Room(130,130,P)){FTurn T(*this,P,0);BurnBarrel(FVector::ZeroVector,R.FRand()<.5f);Crate(FVector(80,30,0),46,20);}
  }
  Strew({-B.W*.5+40,-B.D*.5+40,B.W*.5-40,B.D*.5-40},.6f,int(B.W*B.D/90000)+2,{LRubble,LPaper,LCans,LLeaf,LSplinter});
  for(int i=0;i<2+int(B.W*B.D/260000);i++)Stain(R.FRand()<.6f?GPuddle:GMoss,FVector(R.FRandRange(-.36f,.36f)*B.W,R.FRandRange(-.34f,.34f)*B.D,0),R.FRandRange(140,320),R.FRandRange(120,240),R.FRandRange(0,360),R.FRand()<.6f?FColor(16,18,18):Mould);
 }
 // ---- what people left behind ---------------------------------------------------
 void Wire(FVector A,FVector B){ // coiled barbed wire
  const FVector D=(B-A).GetSafeNormal(),S=FVector::CrossProduct(FVector::UpVector,D);const double L=FVector::Dist(A,B);const int N=int(L/9);FVector Last=A+FVector(0,0,70);
  for(int i=1;i<=N;i++){const double T=i*.9;const FVector Q=A+D*(L*i/N)+S*FMath::Sin(T)*32+FVector(0,0,36+FMath::Cos(T)*33);Tube(TRust,Last,Q,.9f,.9f,3,FColor(120,96,78),false);Last=Q;}
  TGuardValue<bool> Gappy(Seethrough,true);Hull((A+B)*.5+FVector(0,0,36),FVector(L,46,72),D.Rotation(),TEXT("Metal"),false);
 }
 // Furniture, doors and planks heaped across an opening.
 // Whatever was in the room, shoved into a line with planks nailed over it.
 void Barricade(FVector P,float Yaw,float W){
  FTurn T(*this,P,Yaw);for(int i=0;i<int(W/46)*8;i++)R.FRand(); // these once placed plain boards; the draws keep every later room as it was
  Solid(FVector(0,8,60),FVector(W,64,120),0,TEXT("Wood"));Stain(GBlood,FVector(R.FRandRange(-.3f,.3f)*W,-80,.6),170,170,0,Gore);
  if(Blind)return;FOwn Own(*this,FVector::ZeroVector);int Last=-1;
  for(float X=-W*.5f;X<W*.5f-34;){
   int Kind=R.RandRange(0,5);if(Kind==Last)Kind=(Kind+1)%6;Last=Kind;const float Turn=R.FRandRange(-9,9);const FColor C=Worn(.55f);float Wide=60;
   if(Kind==0){Wide=126;Model(TEXT("sideboard"),FVector(X+Wide*.5f,14,0),180+Turn,1,C);Model(TEXT("crate_a"),FVector(X+Wide*.5f+R.FRandRange(-18,18),10,83),Turn*2,1,C);}
   else if(Kind==1){Wide=112;Model(TEXT("table"),FVector(X+Wide*.5f,34,37),Turn,1,C,FRotator(0,0,90));}
   else if(Kind==2){Wide=58;Model(TEXT("drum_blue"),FVector(X+Wide*.5f,10,0),R.FRandRange(0,360),1,Mix(C,.8f));Model(TEXT("tyre"),FVector(X+Wide*.5f,10,90),R.FRandRange(0,360),1,C,FRotator(0,0,90));}
   else if(Kind==3){Wide=88;for(int k=0;k<3;k++)Model(TEXT("crate_a"),FVector(X+Wide*.5f+R.FRandRange(-6,6),12+R.FRandRange(-5,5),k*35),Turn+R.FRandRange(-9,9),1,C);}
   else if(Kind==4){Wide=100;Model(TEXT("bed_iron"),FVector(X+Wide*.5f,40,96),Turn,1,C,FRotator(0,0,78));}
   else {Wide=64;Model(TEXT("cask_old"),FVector(X+Wide*.5f,10,0),R.FRandRange(0,360),1,C);}
   X+=Wide-6;
  }
  for(int k=0;k<4;k++){const float L=FMath::Min(W*.95f,R.FRandRange(150,260));Box(TWood,FVector(R.FRandRange(-.5f,.5f)*(W-L),-22-k*1.5f,34+k*24+R.FRandRange(-6,6)),FVector(L,3.5f,R.FRandRange(13,19)),Shade(FColor(142,120,92),.6f),140,FRotator(R.FRandRange(-9,9),R.FRandRange(-2,2),R.FRandRange(-5,5)));}
  for(int e:{-1,1})Box(TWood,FVector(e*W*.36f,-46,44),FVector(9,7,118),FColor(120,100,76),140,FRotator(R.FRandRange(-4,4),0,-34));
 }
 void Heap(FVector P,float W,float D,float H,int M,FColor C){ // rubble that can be climbed over
  FTurn T(*this,P,R.FRandRange(-12,12));const int N=FMath::Clamp(int(W*D/3200),6,26);
  for(int i=0;i<N;i++){const float U=R.FRandRange(-.5f,.5f),V=R.FRandRange(-.5f,.5f),K=FMath::Max(.12f,1-2*FMath::Max(FMath::Abs(U),FMath::Abs(V)));const float S=R.FRandRange(26,64);Box(M,FVector(U*W,V*D,H*K*.7f),FVector(S*1.4f,S,S*.6f),Shade(C,.6f),200,FRotator(R.FRandRange(-26,26),R.FRandRange(0,180),R.FRandRange(-26,26)));}
  for(int i=0;i<N/2;i++)Drop(LRubble,FVector(R.FRandRange(-.6f,.6f)*W,R.FRandRange(-.6f,.6f)*D,0),1.7f);Stain(GDirt,FVector(0,0,.4),W*1.6f,D*1.6f,0,Mix(C,.6f));
 }
 void Skeleton(FVector P,float Yaw){FTurn T(*this,P,Yaw);Drop(LBone,FVector::ZeroVector,1);Stain(GBlood,FVector::ZeroVector,150,110,0,Mix(Gore,.6f));}
 // ---- litter: one small mesh per kind, drawn thousands of times ------------------
 void DrawLitter(int Kind){
  R.Initialize(500+Kind);
  auto Chip=[&](int M,FVector P,FVector S,FColor C){Box(M,P,S,Shade(C,.6f),90,FRotator(R.FRandRange(-40,40),R.FRandRange(0,180),R.FRandRange(-40,40)));};
  switch(Kind){
   case LRubble:for(int i=0;i<13;i++){const float S=R.FRandRange(4,19),A=R.FRandRange(0,6.28f),Q=R.FRandRange(0,58);Chip(TConcrete,FVector(FMath::Cos(A)*Q,FMath::Sin(A)*Q,S*.25f),FVector(S*1.5f,S,S*.7f),FColor(126,116,102));}break;
   case LPaper:for(int i=0;i<6;i++){const FVector P(R.FRandRange(-60,60),R.FRandRange(-60,60),.5f+i*.12f);const FQuat Q(FVector::UpVector,R.FRandRange(0,6.28f));const FVector X=Q.RotateVector(FVector(R.FRandRange(9,15),0,0)),Y=Q.RotateVector(FVector(0,R.FRandRange(12,20),0));Quad(TPlaster,P-X-Y,P+X-Y,P+X+Y+FVector(0,0,R.FRandRange(0,5)),P-X+Y,Shade(FColor(158,150,128),.5f),60);}break;
   case LCans:for(int i=0;i<4;i++){const FVector P(R.FRandRange(-46,46),R.FRandRange(-46,46),3.4f);const float A=R.FRandRange(0,6.28f);const FVector D(FMath::Cos(A)*6,FMath::Sin(A)*6,0);if(i<3)Tube(TMetal,P-D,P+D,3.3f,3.3f,7,Shade(i%2?FColor(140,44,30):FColor(120,126,120)));else{Tube(TGlass,P-D*1.6f,P+D,3.6f,3.6f,7,FColor(24,44,26));Tube(TGlass,P+D,P+D*2.2f,3.6f,1.3f,7,FColor(24,44,26));}}break;
   case LSplinter:for(int i=0;i<6;i++)Box(TWood,FVector(R.FRandRange(-46,46),R.FRandRange(-46,46),2+i*1.6f),FVector(R.FRandRange(36,104),R.FRandRange(5,13),2.6f),Shade(FColor(150,126,94),.5f),90,FRotator(R.FRandRange(-3,3),R.FRandRange(0,180),0));break;
   case LWeed:for(int i=0;i<22;i++){const float A=R.FRandRange(0,6.28f),Q=R.FRandRange(0,34),H=R.FRandRange(14,48),W=R.FRandRange(1.4f,3.4f);const FVector P(FMath::Cos(A)*Q,FMath::Sin(A)*Q,0),S(FMath::Sin(A)*W,-FMath::Cos(A)*W,0),T=P+FVector(FMath::Cos(A)*H*.4f,FMath::Sin(A)*H*.4f,H);Sheet(TCloth,P-S,P+S,T+S*.15f,T-S*.15f,Shade(FColor(74,78,44),.5f),FVector2D(0,1),FVector2D(.55,0));}break;
   case LShard:for(int i=0;i<12;i++){const FVector P(R.FRandRange(-52,52),R.FRandRange(-34,34),.4f+i*.1f);const float A=R.FRandRange(0,6.28f),S=R.FRandRange(3,11);const FVector X(FMath::Cos(A)*S,FMath::Sin(A)*S,0),Y(-X.Y*.7f,X.X*.7f,R.FRandRange(0,2.5f));Quad(TGlass,P-X,P+X,P+Y,P+Y,FColor(74,92,94),60);}break;
   case LBone:{const FColor C(176,166,138);auto Bone=[&](FVector A,FVector Z,float W){Tube(TPlaster,A,Z,W,W,5,C,false,40);Tube(TPlaster,Z,Z+(Z-A).GetSafeNormal()*3,W*1.7f,W*1.2f,5,C,true,40);};
    Tube(TPlaster,FVector(-78,0,4),FVector(-78,0,14),8,10,8,C);Tube(TPlaster,FVector(-78,0,14),FVector(-78,0,20),10,4,8,C);for(int e:{-1,1})Tube(TDark,FVector(-85,e*4,13),FVector(-89,e*4,13),2.6f,2.2f,6,FColor(8,7,6));
    Bone(FVector(-64,0,6),FVector(-14,3,5),2.6f);for(int k=0;k<6;k++)for(int e:{-1,1}){const FVector P(-58+k*6,0,8);Tube(TPlaster,P,P+FVector(2,e*15,7),1.3f,1.2f,4,C,false,40);Tube(TPlaster,P+FVector(2,e*15,7),P+FVector(3,e*13,-6),1.2f,.9f,4,C,false,40);}
    Bone(FVector(-56,-14,5),FVector(-34,-44,4),2);Bone(FVector(-34,-44,4),FVector(-8,-38,3),1.7f);Bone(FVector(-56,14,5),FVector(-46,48,4),2);Bone(FVector(-46,48,4),FVector(-66,66,3),1.7f);Bone(FVector(-10,-8,5),FVector(38,-20,4),2.6f);Bone(FVector(38,-20,4),FVector(80,-12,3),2.2f);Bone(FVector(-10,8,5),FVector(30,28,4),2.6f);Bone(FVector(30,28,4),FVector(52,-2,3),2.2f);
    Box(TPlaster,FVector(-34,0,5),FVector(56,44,3),FColor(52,50,44),80,FRotator(0,7,2));break;}
   default:for(int i=0;i<14;i++){const FVector P(R.FRandRange(-64,64),R.FRandRange(-64,64),.5f+i*.1f);const float A=R.FRandRange(0,6.28f),S=R.FRandRange(3,8);const FVector X(FMath::Cos(A)*S,FMath::Sin(A)*S,0),Y(-X.Y*.6f,X.X*.6f,R.FRandRange(0,3));Quad(TPlaster,P-X,P-Y,P+X,P+Y,Shade(FColor(82,58,34),.4f),60);}
  }
 }
 static UStaticMesh* Bake(UObject* Owner,const FBatch& G,UMaterialInterface* Look){if(GeoDumping())return nullptr;
  FMeshDescription D;FStaticMeshAttributes A(D);A.Register();const auto Group=D.CreatePolygonGroup();A.GetPolygonGroupMaterialSlotNames()[Group]=TEXT("Look");
  auto Spot=A.GetVertexPositions();auto Nor=A.GetVertexInstanceNormals();auto Tan=A.GetVertexInstanceTangents();auto Sgn=A.GetVertexInstanceBinormalSigns();auto Col=A.GetVertexInstanceColors();auto Uv=A.GetVertexInstanceUVs();
  TArray<FVertexInstanceID> Ids;Ids.Reserve(G.P.Num());
  // Tangents from how the texture lies, the same sum as FBatch::Draw: nothing below works them out again, and turned ones light the relief from the wrong side.
  TArray<FVector> Tu,Tv;Tu.SetNumZeroed(G.P.Num());Tv.SetNumZeroed(G.P.Num());
  static const bool Right=[]{int32 V=0;FParse::Value(FCommandLine::Get(),TEXT("Relief="),V);return V!=0;}(); // -Relief=1 until a pair of pictures proves it; without it the sums stay zero and everything is as it was
  if(Right)for(int i=0;i+2<G.I.Num();i+=3){
   const int a=G.I[i],b=G.I[i+1],c=G.I[i+2];const FVector p=G.P[b]-G.P[a],q=G.P[c]-G.P[a];const FVector2D u=G.UV[b]-G.UV[a],v=G.UV[c]-G.UV[a];const double Den=u.X*v.Y-u.Y*v.X;if(FMath::Abs(Den)<1.e-10)continue;
   const FVector Along=((p*v.Y-q*u.Y)/Den).GetSafeNormal(),Across=((q*u.X-p*v.X)/Den).GetSafeNormal();for(int k:{a,b,c}){Tu[k]+=Along;Tv[k]+=Across;}
  }
  for(int i=0;i<G.P.Num();i++){const auto V=D.CreateVertex();Spot[V]=FVector3f(G.P[i]);const auto I=D.CreateVertexInstance(V);FVector X=Tu[i]-G.N[i]*(G.N[i]|Tu[i]),Y;if(!X.Normalize())G.N[i].FindBestAxisVectors(X,Y);Nor[I]=FVector3f(G.N[i]);Tan[I]=FVector3f(X);Sgn[I]=((G.N[i]^X)|Tv[i])<0?-1.f:1.f;Col[I]=FVector4f(FLinearColor(G.C[i]));Uv.Set(I,0,FVector2f(G.UV[i]));Ids.Add(I);}
  for(int i=0;i+2<G.I.Num();i+=3){const FVertexInstanceID T[3]={Ids[G.I[i]],Ids[G.I[i+1]],Ids[G.I[i+2]]};D.CreateTriangle(Group,MakeArrayView(T,3));}
  auto M=NewObject<UStaticMesh>(Owner);FStaticMaterial Slot(Look,TEXT("Look"));Slot.UVChannelData=FMeshUVChannelInfo(1.f);M->GetStaticMaterials().Add(Slot);
  UStaticMesh::FBuildMeshDescriptionsParams How;How.bFastBuild=true;How.bBuildSimpleCollision=false;How.bCommitMeshDescription=false;M->BuildFromMeshDescriptions({&D},How);return M;
 }
 // Litter is scattered over whole floors, so some of it lands across a stairwell or a hatch. Only what has a floor under it stays.
 // Long pieces have to be held up all round; a tin can only needs a table under its middle.
 int DropLoose(){
  if(Blind||Baking())return 0;int Gone=0;const auto W=Field->GetWorld();const FCollisionObjectQueryParams Fixed(ECC_WorldStatic);const FCollisionQueryParams Plain;
  const auto Held=[&](const FVector& P,double Deep){return W->LineTraceTestByObjectType(P+FVector(0,0,30),P-FVector(0,0,Deep),Fixed,Plain);};
  for(int Kind=0;Kind<LITTERS;Kind++){const bool Long=Kind==LSplinter||Kind==LRubble||Kind==LBone;
   Gone+=Litters[Kind].RemoveAll([&](const FTransform& T){const FVector P=T.GetLocation();if(Far(P))return false;if(!Held(P,45))return true;const double Q=(Kind==LBone?70:55)*T.GetScale3D().X;for(int k=0;k<8;k++)if(!Held(P+FRotator(0,k*45,0).RotateVector(FVector(Q,0,0)),Long?45:120))return true;return false;});}
  return Gone;
 }
 void FinishLitter(){
  const int Gone=DropLoose();const FTransform Old=F;F=FTransform::Identity;int Count=0;
  for(int Kind=0;Kind<LITTERS;Kind++){
   Litters[Kind].RemoveAll([this](const FTransform& T){return Far(T.GetLocation());});if(Litters[Kind].IsEmpty())continue;TMap<int32,FBatch> Loose;Into=&Loose;DrawLitter(Kind);Into=nullptr;Count+=Litters[Kind].Num();
   for(auto& Pair:Loose){
    auto H=NewObject<UHierarchicalInstancedStaticMeshComponent>(Field);H->SetupAttachment(Root);H->SetStaticMesh(Bake(Field,Pair.Value,Paint(Pair.Key)));H->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    H->SetCullDistances(Kind==LRubble?3600:2300,Kind==LRubble?4600:3100);H->SetCastShadow(false);H->ComponentTags.Add(TEXT("Litter"));H->RegisterComponent();H->AddInstances(Litters[Kind],false);
   }
  }
  F=Old;UE_LOG(LogTemp,Display,TEXT("MAP litter %d pieces, %d had no floor under them"),Count,Gone);
 }
 // ---- ground -------------------------------------------------------------------
 // Paving, tessellated so each patch belongs to the right cull batch, with pits left open.
 void Ground(FTownRect A,int M,float Z,FColor C,float Tile){
  for(const auto& P:Minus({A},Pits))for(double X=P.X0;X<P.X1;X+=2000)for(double Y=P.Y0;Y<P.Y1;Y+=2000){const double U=FMath::Min(X+2000,P.X1),V=FMath::Min(Y+2000,P.Y1);Quad(M,FVector(X,Y,Z),FVector(U,Y,Z),FVector(U,V,Z),FVector(X,V,Z),C,Tile);}
 }
 static constexpr float Crust=60; // thickness of the ground over tunnels
 void Earth(FTownRect A,float Top,const TCHAR* Surface){
  for(double X=A.X0;X<A.X1-1;X+=2400)for(double Y=A.Y0;Y<A.Y1-1;Y+=2400)for(const auto& P:Minus({{X,Y,FMath::Min(X+2400,A.X1),FMath::Min(Y+2400,A.Y1)}},Pits))Deck(FVector((P.X0+P.X1)*.5,(P.Y0+P.Y1)*.5,Top-Crust*.5),FVector(P.W(),P.D(),Crust),Surface);
 }
 // A square shaft with a ladder down to a tunnel, and its cover dragged aside. The ladder is on +Y.
 void Manhole(FVector P,float Yaw,float Deep){
  FTurn T(*this,P,Yaw);Pit({-66,-118,66,0});for(int s=0;s<4;s++){FTurn W(*this,FVector(s%2?(s==1?66:-66):0,s%2?-59:(s?0:-118),0),s==0?180:s==1?-90:s==2?0:90);Box(TConcrete,FVector(0,4,-Crust*.5f),FVector(s%2?118:132,8,Crust),FColor(96,92,84));}
  for(int s:{-1,1}){Box(TConcrete,FVector(s*75,-59,2),FVector(18,152,4),FColor(120,114,104));}Box(TConcrete,FVector(0,-127,2),FVector(168,18,4),FColor(120,114,104));
  Ladder(FVector(0,0,-Deep),0,Deep,false,70);Tube(TRust,FVector(150,-70,1),FVector(150,-70,8),58,58,16,FColor(74,62,52));Tube(TRust,FVector(150,-70,8),FVector(150,-70,10),44,44,12,FColor(58,48,40));
  Stain(GDrag,FVector(-20,90,.6),110,220,8,Gore);Entry(FVector(0,-180,-Deep));Entry(FVector(0,130,0));Noise(FAtmosphere::Drip,FVector(0,-60,-Deep));
 }
 // ---- surfaces and drawing ------------------------------------------------------
 static int Layer(int M){static const int Layers[TOWN_SURFACES]={8,8,8,8,12,12,8,11,6,12,6,2,0,6,8,8,8,12,12,8,1,9,12,8,2,2,8,6,12,9,9,8,8,8,11,6,8,8,8,1,8,1,8,8,12,6};return Layers[M];}
 // Oil paint over old plaster, made for the camera at arm's length: pub and dispatch booth. In no build without it.
 static UMaterialInterface* OldPlaster(){return LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Surface/M_OldPlaster.M_OldPlaster"),nullptr,LOAD_NoWarn);}
 UMaterialInterface* Paint(int M) const{
  static const TCHAR* Paths[TOWN_SURFACES]={TEXT("Town/M_Brick.M_Brick"),TEXT("Town/M_Plaster.M_Plaster"),TEXT("Town/M_Siding.M_Siding"),TEXT("Town/M_Shingle.M_Shingle"),TEXT("Town/M_Cobble.M_Cobble"),TEXT("Town/M_Yard.M_Yard"),TEXT("Render/M_Concrete.M_Concrete"),TEXT("NextIteration/M_weathered_planks.M_weathered_planks"),TEXT("Render/M_Metal.M_Metal"),TEXT("Blackwood/M_Asphalt.M_Asphalt"),TEXT("Town/M_Glass.M_Glass"),TEXT("Town/M_Lit.M_Lit"),TEXT("M_Base.M_Base"),
   TEXT("Maps/M_Rust.M_Rust"),TEXT("Maps/M_Peel.M_Peel"),TEXT("Maps/M_Tile.M_Tile"),TEXT("Maps/M_Rock.M_Rock"),TEXT("Maps/M_Snow.M_Snow"),TEXT("Maps/M_Ash.M_Ash"),TEXT("Maps/M_Char.M_Char"),TEXT("Maps/M_Water.M_Water"),TEXT("Maps/M_Cloth.M_Cloth"),TEXT("NextIteration/M_forrest_ground_03.M_forrest_ground_03"),TEXT("Props/M_BurntBark.M_BurntBark"),TEXT("Maps/M_Grime.M_Grime"),TEXT(""),TEXT("Metro/M_SubwayTile.M_SubwayTile"),TEXT("Metro/M_TrainSteel.M_TrainSteel"),TEXT("Metro/M_Ballast.M_Ballast"),
   TEXT("Hotel/M_Carpet.M_Carpet"),TEXT("Hotel/M_CarpetPlain.M_CarpetPlain"),TEXT("Hotel/M_Wallpaper.M_Wallpaper"),TEXT("Hotel/M_Marble.M_Marble"),TEXT("Hotel/M_MarbleInlay.M_MarbleInlay"),TEXT("Hotel/M_Panel.M_Panel"),TEXT("Hotel/M_Brass.M_Brass"),TEXT("Hotel/M_Terracotta.M_Terracotta"),TEXT("Hotel/M_CityBrick.M_CityBrick"),TEXT("Hotel/M_CityWindows.M_CityWindows"),TEXT("Hotel/M_Pane.M_Pane"),TEXT("Hotel/M_PoolTile.M_PoolTile"),TEXT("Hotel/M_PoolWater.M_PoolWater"),TEXT("Hotel/M_CeilingTile.M_CeilingTile"),TEXT("Hotel/M_PlasterFine.M_PlasterFine"),TEXT("Hotel/M_Lino.M_Lino"),TEXT("Hotel/M_SteelBrushed.M_SteelBrushed")};
  if(M==TGlow)return Night::Finish(2);
  if(M==TFine&&Field->District!=8)if(auto Old=OldPlaster())return Old;
  if(M>=TSubway){if(auto Own=LoadObject<UMaterialInterface>(nullptr,*(FString(TEXT("/Game/Night/"))+Paths[M]),nullptr,LOAD_NoWarn))return Own;static const int Else[]={TTile,TMetal,TYard,TCloth,TCloth,TPlaster,TConcrete,TConcrete,TWood,TMetal,TConcrete,TBrick,TBrick,TGlass,TTile,TWater,TPlaster,TPlaster,TConcrete,TMetal};return Paint(Else[M-TSubway]);}
  const TCHAR* Wild=M==TSnow?TEXT("M_SnowDeep"):M==TAsh?TEXT("M_AshGround"):M==TRock?(Field->District==3?TEXT("M_CliffIce"):Field->District==5?TEXT("M_CliffAsh"):TEXT("M_Cliff")):M==TForest&&Field->District==6?TEXT("M_ForestGround"):nullptr;
  if(Wild)if(auto L=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Night/Props/%s.%s"),Wild,Wild),nullptr,LOAD_NoWarn))return L;
  return LoadObject<UMaterialInterface>(nullptr,*(FString(TEXT("/Game/Night/"))+Paths[M]),nullptr,LOAD_NoWarn);
 }
 // ---- wild country: shared by the outlying districts -------------------------------
 // One drawn piece, instanced wherever it is needed.
 void Crowd(TArray<FTransform> Where,float Cull,bool Shadow,TFunctionRef<void()> Draw){
  if(Where.IsEmpty())return;Where.RemoveAll([this](const FTransform& T){return Far(T.GetLocation());});const FTransform Old=F;F=FTransform::Identity;TMap<int32,FBatch> Loose;Into=&Loose;Draw();Into=nullptr;F=Old;
  const int Set=Crowds++;for(auto& Pair:Loose){
   const FString Name=FString::Printf(TEXT("SM_crowd%d_%d"),Set,Pair.Key);if(Baking()){Bakery(Field->District).Add(Name,Pair.Value,Paint(Pair.Key),Pair.Key);continue;}
   auto Solid=Bakery(Field->District).Find(Name,Pair.Value,Pair.Key);auto H=NewObject<UHierarchicalInstancedStaticMeshComponent>(Field);H->SetupAttachment(Root);H->SetStaticMesh(Solid?Solid:Bake(Field,Pair.Value,Paint(Pair.Key)));H->SetCollisionEnabled(ECollisionEnabled::NoCollision);if(Cull>0)H->SetCullDistances(Cull*.8f,Cull);H->SetCastShadow(Shadow);H->RegisterComponent();H->AddInstances(Where,false);}
 }
 // A draped surface: Nu by Nv cells of P(u,v), smoothly lit. Flat parts take the second look.
 // Cloth blows about where its V coordinate is above zero, so draped cloth is moved well below that and lies still; loose ends are Sheets.
 void Drape(int M,int Nu,int Nv,TFunctionRef<FVector(int,int)> P,FColor C,float Tile,int Top=-1,FColor Ct=FColor::White,float Flat=.70f){
  if(Blind)return;
  TArray<FVector> G;TArray<float> Sh;G.Reserve((Nu+1)*(Nv+1));for(int j=0;j<=Nv;j++)for(int i=0;i<=Nu;i++)G.Add(F.TransformPosition(P(i,j)));
  auto At2=[&](int i,int j)->const FVector&{return G[FMath::Clamp(j,0,Nv)*(Nu+1)+FMath::Clamp(i,0,Nu)];};
  auto Nor=[&](int i,int j){return FVector::CrossProduct(At2(i+1,j)-At2(i-1,j),At2(i,j+1)-At2(i,j-1)).GetSafeNormal();};
  for(int j=0;j<Nv;j++)for(int i=0;i<Nu;i++){
   const FVector V[4]={At2(i,j),At2(i+1,j),At2(i+1,j+1),At2(i,j+1)};FVector N=FVector::CrossProduct(V[2]-V[0],V[3]-V[1]);if(!N.Normalize())continue;
   const bool Cap=Top>=0&&N.Z>Flat;const FVector U=FMath::Abs(N.Z)>.72?FVector::ForwardVector:FMath::Abs(N.X)>FMath::Abs(N.Y)?FVector::RightVector:FVector::ForwardVector,W=FMath::Abs(N.Z)>.72?FVector::RightVector:FVector::UpVector;
   if(Spared(Cap?Top:M,(V[0]+V[2])*.5))continue;
   FBatch& O=Bin(Cap?Top:M,(V[0]+V[2])*.5);const int S=O.P.Num();const FVector Ns[4]={Nor(i,j),Nor(i+1,j),Nor(i+1,j+1),Nor(i,j+1)};
   for(int q=0;q<4;q++){O.P.Add(V[q]);O.N.Add((M==TSnow||M==TAsh?Ns[q]:Ns[q]*.8+N*.2).GetSafeNormal());O.C.Add(Mix(Cap?Ct:C,float(.94+.22*Rough(V[q].X+V[q].Z,V[q].Y-V[q].Z,520))));O.UV.Add(FVector2D((V[q]|U)/Tile,-(V[q]|W)/Tile-(M==TCloth&&!Cap?200:0)));}if(FVector::DistSquared(V[0],V[2])>FVector::DistSquared(V[1],V[3]))O.I.Append({S,S+3,S+1,S+1,S+3,S+2});else O.I.Append({S,S+2,S+1,S,S+3,S+2});Vertices+=4;
  }
 }
 static float Rough(double X,double Y,double Scale){return FMath::PerlinNoise2D(FVector2D(X/Scale+31.7,Y/Scale+7.3));}
 // Rock wall on the plane y=0 facing +Y, leaning away as it climbs, broken into ledges.
 void Cliff(float L,float Z0,float Z1,float Deepen,int M,FColor C,int Top,FColor Ct,float Seed,float Back=0){
  const int Nu=FMath::Max(6,int(L/46)),Nv=FMath::Max(6,int((Z1-Z0)/34));const int Rows=Nv+(Back>0?3:0);
  // Buttresses and gullies, split by leaning cracks, with ledges that come and go along the face.
  const auto Ridge=[&](double X,double Y,double S){return 1-2*FMath::Abs(double(Rough(X,Y,S)));};
  Drape(M,Nu,Rows,[&](int i,int j){const double X=L*.5-L*i/Nu,T=double(FMath::Min(j,Nv))/Nv,Q=X+Seed;const double Crest=Back>0?1+.42*Rough(Q,0,1100)+.20*Rough(Q,9,330)+.07*Rough(Q,3,95):1;const double Z=Z0+(Z1-Z0)*T*Crest;
   const double Lean=Q+Z*.34;double Y=T*.62+.50*FMath::Abs(double(Rough(Q,Z*.35,760)))+.34*(1-Ridge(Lean,Z*.45,300))+.13*(1-Ridge(Lean,Z*1.2,110));
   const double Band0=T*3.2+1.1*Rough(Q,0,640),Step=Band0-FMath::FloorToDouble(Band0);Y+=.17*FMath::SmoothStep(.62,.92,Step)-.10*Step;Y*=-Deepen;
   double Zz=Z;if(j>Nv){const int b=j-Nv;Y-=Back*b/3.;Zz-=60*b*b-90*Rough(Q,b*300,400);}
   return FVector(X+Deepen*.10*Rough(Q,Z,170),FMath::Min(Y,Deepen*.10),Zz);},C,380,Top,Ct,.64f);
 }
 // The rock around the district, higher than anyone can climb, and the country beyond it.
 void Rim(double E,int M,FColor C,float H,int Top,FColor Ct){
  for(int s=0;s<4;s++){FTurn T(*this,FacePoint(s,2*E,2*E),FaceYaw(s));Cliff(2*E+700,-30,H,330,M,C,-1,Ct,s*4111.f,2400);Solid(FVector(0,-60,H*.5+100),FVector(2*E+300,160,H+500));}
  // Fallen blocks at the foot.
  for(int s=0;s<4;s++){FTurn T(*this,FacePoint(s,2*E,2*E),FaceYaw(s));for(int i=0;i<16;i++)Boulder(FVector(R.FRandRange(-E+200,E-200),R.FRandRange(30,170),0),R.FRandRange(60,170),M,C,Top,Ct);}
  // Scanned outcrops stand against the face, so no stretch of it repeats.
  static const TCHAR* Faces[]={TEXT("cliff_c"),TEXT("cliff_a"),TEXT("cliff_b"),TEXT("cliff_c"),TEXT("face_a")};
  for(int s=0;s<4;s++){FTurn T(*this,FacePoint(s,2*E,2*E),FaceYaw(s));FOwn Own(*this,FVector::ZeroVector);
   for(double X=-E+200;X<E-200;){const TCHAR* Name=Any(Faces);const FVector S=PropSize(Name);const float K=FMath::Clamp(H*R.FRandRange(.62f,1.12f)/float(S.Z),.8f,1.9f);const double Wd=S.X*K;Model(Name,FVector(X+Wd*.5,-S.Y*K*.5+6,-40),R.FRandRange(-5,5),K,Shade(FColor(214,216,220),.75f));X+=Wd*R.FRandRange(.75f,1.7f);}}
  Beyond(E,H,M,C,-1,Ct);
 }
 // Ridge behind ridge out to where the air closes, so the world has no edge.
 void Beyond(double E,float H,int M,FColor C,int Top,FColor Ct){
  if(Blind)return;FTurn T(*this,FVector(0,0,0),0);const int Nu=640,Nv=84;TGuardValue<int> Horizon(Band,3);const auto Ridge=[](double V){return FMath::Sqrt(V*V+.009);};
  Drape(M,Nu,Nv,[&](int i,int j){const double A=-(i%Nu)*2*PI/Nu,V=double(j)/Nv,D=E*1.30+E*7.2*V*V;const FVector2D P(FMath::Cos(A),FMath::Sin(A));const double Sq=1/FMath::Max(FMath::Abs(P.X),FMath::Abs(P.Y)),K=D*FMath::Lerp(Sq,1.,FMath::Min(1.,V*2.4));const double X=P.X*K,Y=P.Y*K;
   const double Peak=FMath::Pow(FMath::Max(0.,1-Ridge(Rough(X,Y,5200))*1.7),2.)+.44*(1-2*Ridge(Rough(X+900,Y,2700)))+.13*Rough(X,Y,1500);return FVector(X,Y,-60+H*(.25+.9*V)+H*3.4*FMath::Max(0.,Peak)*FMath::SmoothStep(.04,.55,V)*(1-.65*FMath::SmoothStep(.75,1.,V)));},C,1400,Top,Ct,.80f);
 }
 // A trunk with a bark-ridged skin from A to B. Snapped ends are splintered.
 void Trunk(FVector A,FVector B,float R0,float R1,bool Snap,FColor C=FColor(150,140,132)){
  if(Blind)return;FOwn Own(*this,A);FVector X,Y;const FVector Z=(B-A).GetSafeNormal();Z.FindBestAxisVectors(X,Y);if((FVector::CrossProduct(X,Y)|Z)<0)Y=-Y;const double L=FVector::Dist(A,B);const int Nv=FMath::Max(3,int(L/90)),Nu=14;const float S=R.FRandRange(0,900);
  Drape(TBark,Nu,Nv+(Snap?1:0),[&](int i,int j){const double U=(i%Nu)*2*PI/Nu,V=FMath::Min(1.,double(j)/Nv);double Rd=FMath::Lerp(R0,R1,V)*(1+.10*Rough(FMath::Cos(U)*50+S,FMath::Sin(U)*50+V*L*.3,40)),H=V*L;if(Snap&&j>=Nv){H+=R1*(j>Nv?.2:.4+2.6*FMath::Square(double(Rough(i*37+S,3,20)+.5)));Rd*=j>Nv?.12:.92;}
   const double Bow=.012*L*FMath::Sin(V*PI);return A+Z*H+X*(FMath::Cos(U)*Rd+Bow)+Y*FMath::Sin(U)*Rd;},C,120);
 }
 // A wave of drifted snow or ash standing across the wind: a long slope to walk up, a steep lee to hide behind.
 // Yaw points downwind. The colliders follow the same section, so what looks climbable is.
 void Dune(FVector P,float Yaw,float L,float Hi,int M,FColor C){
  FTurn T(*this,P,Yaw);FOwn Own(*this,FVector::ZeroVector);const float Up=Hi*3.1f,Lee=Hi*1.45f;const int N=FMath::Max(4,int(L/150));
  auto Crest=[&](double U){const double K=FMath::Clamp(FMath::Min(U,1-U)*3.0,0.,1.);return Hi*K*K*(3-2*K);};auto Bend=[&](double U){return -Hi*1.5*FMath::Square(2*U-1);};
  for(int i=0;i<N;i++){const double U=(i+.5)/N,H=Crest(U),Y=(U-.5)*L,X=Bend(U);if(H<16)continue;const float W=L/N+2;Ramp(FVector(X-Up*H/Hi,Y,0),FVector(X,Y,H),W,Ring(M));Ramp(FVector(X+Lee*H/Hi,Y,0),FVector(X,Y,H),W,Ring(M));}
  const float Seed=float(P.X+P.Y);Drape(M,30,N*8,[&](int i,int j){const double U=double(j)/(N*8),V=double(i)/30,H=FMath::Max(1.,Crest(U)),Y=(U-.5)*L,X0=Bend(U);const double Cut=.68;
    double X,Z;if(V<Cut){const double K=V/Cut;X=X0-Up*(H/Hi+.12)*(1-K);Z=H*FMath::Pow(K,1.12);}else{const double K=(V-Cut)/(1-Cut);X=X0+Lee*(H/Hi+.10)*K;Z=H*FMath::Pow(1-K,1.10);}
    return FVector(X,Y+10*Rough(X+Seed,Y,120)*FMath::Sin(U*PI),Z-4+3.5*Rough(X+Seed,Y*1.4,46)*FMath::Min(1.,Z/20)+(V<.01||V>.99||j==0||j==N*8?-6:0));},C,320);
 }
 void Boulder(FVector P,float S,int M,FColor C,int Top,FColor Ct){
  FTurn T(*this,P,R.FRandRange(0,360));const float Seed=R.FRandRange(0,900),Fx=R.FRandRange(.8f,1.4f),Fz=R.FRandRange(.6f,1.f);
  Drape(M,22,11,[&](int i,int j){const double A=(i%22)*2*PI/22,B=j*(.5*PI+.12)/11-.12;const FVector N(FMath::Cos(A)*FMath::Cos(B),FMath::Sin(A)*FMath::Cos(B),FMath::Sin(B));double K=1+.30*FMath::PerlinNoise3D(N*1.3+FVector(Seed*.37+.5))+.10*FMath::PerlinNoise3D(N*4.1+FVector(Seed*.71+.5));
   for(int k=0;k<6;k++){const double a=Seed+k*2.4,z=.12+.15*k;const FVector Q(FMath::Cos(a)*FMath::Sqrt(1-z*z),FMath::Sin(a)*FMath::Sqrt(1-z*z),z);const double G=Q|N;if(G>.25)K=FMath::Min(K,(.80+.05*(k%3))/G);}K*=S;return FVector(FMath::Cos(A)*FMath::Cos(B)*K*Fx,FMath::Sin(A)*FMath::Cos(B)*K,FMath::Sin(B)*K*Fz);},C,260,Top,Ct);
  if(S>50)Solid(FVector(0,0,S*Fz*.42),FVector(S*1.35*Fx,S*1.35,S*Fz*.84));
 }
 // A drift of snow or ash heaped along X.
 void Mound(float L,float W,float H,int M,FColor C,float Seed){
  const int Nu=FMath::Clamp(int(L/34),10,110),Nv=14;const double Tip=FMath::Min(L*.46,190.),Sharp=H>150?.62:.92;Drape(M,Nu,Nv,[&](int i,int j){const double U=double(i)/Nu,V=double(j)/Nv;const double End=FMath::SmoothStep(0.,1.,FMath::Min(U,1-U)*L/Tip);const double Wide=1+.22*Rough(U*L+Seed,V*50,170);
   return FVector((U-.5)*L,(V-.5)*W*Wide*(.55+.45*End),-6+(H*(1+.34*Rough(U*L+Seed,V*W*2,150)))*FMath::Pow(FMath::Max(0.,FMath::Sin(V*PI)),Sharp)*(H>150?FMath::Sqrt(End):End));},C,320);
 }
 // A tower of stairs: full floors, flights turning back on themselves. Leaves the frame at the top floor.
 void StairTower(int Levels,float Rise,int M,FColor C,float Half,bool Rails){
  const float Run=RunOf(Rise),X=-Run*.5f;
  for(int k=0;k<Levels;k++){
   FTurn T(*this,FVector(0,0,k*Rise),k%2?180:0);Flight(FVector(X,Half-100,0),0,Rise,150,M,C,3,false);
   const FTownRect Hole{X+Run*.18,Half-178.,X+Run-11,double(Half)};Slab({-Half,-Half,Half,Half},Rise,{Hole},M,C,M,Mix(C,.6f),14);
   Rail(FVector(Hole.X0,Hole.Y0-3,Rise),FVector(Hole.X1,Hole.Y0-3,Rise),Mix(C,.8f),M);Rail(FVector(Hole.X0,Hole.Y0,Rise),FVector(Hole.X0,Half-6,Rise),Mix(C,.8f),M);
   if(Rails&&k<Levels-1)for(int s=0;s<4;s++){FTurn W(*this,FacePoint(s,2*Half,2*Half),FaceYaw(s));Rail(FVector(-Half+4,5,Rise),FVector(Half-4,5,Rise),Mix(C,.8f),M);}
  }
  for(int a:{-1,1})for(int b:{-1,1}){Box(M,FVector(a*(Half-8),b*(Half-8),Levels*Rise*.5f),FVector(20,20,Levels*Rise),C);Solid(FVector(a*(Half-8),b*(Half-8),Levels*Rise*.5f),FVector(22,22,Levels*Rise));}
  for(int s=0;s<4;s++)for(int k=0;k<Levels;k++){FTurn W(*this,FacePoint(s,2*Half,2*Half),FaceYaw(s));const float A=FMath::RadiansToDegrees(FMath::Atan2(Rise,2*Half-20)),L=FMath::Sqrt(Rise*Rise+(2*Half-20)*(2*Half-20));if(k)for(int e:{-1,1})Box(M,FVector(0,4+e*3,(k+.5f)*Rise),FVector(L,5,9),Mix(C,.75f),160,FRotator(e*A,0,0));}
 }
 // A sloped cutting from ground level at P down to a tunnel, heading along +X.
 void Decline(FVector P,float Yaw,float Wide,float Deep,int M,FColor C){
  FTurn T(*this,P,Yaw);const float Run=Deep*1.75f;Pit({0,-Wide*.5,Run,Wide*.5});Ramp(FVector(-8,0,0),FVector(Run,0,-Deep),Wide,Ring(M));
  const float N=8;for(int i=0;i<N;i++)Quad(M,FVector(Run*i/N,-Wide*.5,-Deep*i/N+1),FVector(Run*(i+1)/N,-Wide*.5,-Deep*(i+1)/N+1),FVector(Run*(i+1)/N,Wide*.5,-Deep*(i+1)/N+1),FVector(Run*i/N,Wide*.5,-Deep*i/N+1),Shade(C,.9f),240);
  for(int s:{-1,1}){Solid(FVector(Run*.5,s*(Wide*.5+12),-Deep*.5),FVector(Run,24,Deep+60));for(int i=0;i<7;i++)Box(TRock,FVector(Run*(i+.5)/7,s*(Wide*.5+14),-Deep*.5+R.FRandRange(-10,24)),FVector(Run/6,R.FRandRange(44,70),Deep+R.FRandRange(60,120)-78),Shade(FColor(120,114,106),.5f),300,FRotator(R.FRandRange(-3,3),R.FRandRange(-5,5),0));Box(TRock,FVector(Run*.5f,s*(Wide*.5f+24),-Deep*.5f+5),FVector(Run+8,26,Deep+12),FColor(96,92,86),300);FTurn Q(*this,FVector(Run*.5f,s*(Wide*.5f+78),0),0);Mound(Run+90,120,46,M,C,s*70.f);}
  for(int i=1;i<4;i++){const float X=Run*(.30f+i*.22f);const float Fl=-Deep*X/Run;for(int s:{-1,1})Box(TWood,FVector(X,s*(Wide*.5-10),Fl+118),FVector(20,20,236),FColor(98,78,58));Box(TWood,FVector(X,0,Fl+240),FVector(22,Wide,24),FColor(98,78,58));}
  Box(TRock,FVector(Run+9,0,-Crust*.5f-12),FVector(20,Wide+30,Crust+24),Shade(FColor(120,114,106),.7f),300);for(int s:{-1,1})Box(TWood,FVector(Run-4,s*(Wide*.5f-10),-Deep+126),FVector(22,24,252),FColor(98,78,58)); // the cut end of the ground over the passage
 }
 // Pit props, rails and a roof lamp now and then along a drift of length L from P.
 void Drift(FVector P,float Yaw,float L,float Wide,bool Rails,FColor Lamp){
  FTurn T(*this,P,Yaw);TGuardValue<int> G(Band,1);
  for(float X=60;X<L-20;X+=230){for(int s:{-1,1})Box(TWood,FVector(X,s*(Wide*.5f-9),112),FVector(18,16,224),Shade(FColor(112,88,64)),160,FRotator(R.FRandRange(-2,2),0,R.FRandRange(-2,2)));Box(TWood,FVector(X,0,232),FVector(20,Wide+4,20),Shade(FColor(104,82,60)),160,FRotator(0,0,R.FRandRange(-1.4f,1.4f)));
   if(R.FRand()<.4f)Noise(R.FRand()<.5f?FAtmosphere::Timber:FAtmosphere::Drip,FVector(X,0,200));Strew({X,-Wide*.5+10,X+230,Wide*.5-10},.6f,4,{LRubble,LSplinter,LCans,LBone});
   if(R.FRand()<.24f)Stain(R.FRand()<.6f?GBlood:GDrag,FVector(X,R.FRandRange(-40,40),1),190,150,R.FRandRange(0,360),Gore);if(R.FRand()<.10f)Skeleton(FVector(X,s_(Wide),.6f),R.FRandRange(0,360));
   if(R.FRand()<.30f){Tube(TDark,FVector(X+60,0,240),FVector(X+60,0,214),1,1,4,FColor(16,16,16),false);Tube(TGlow,FVector(X+60,0,204),FVector(X+60,0,214),4,6,7,Lamp);Light(FVector(X+60,0,190),Lamp,760,2300,1.1f,1+R.RandRange(0,2));}}
  if(Rails){for(int s:{-1,1})Box(TRust,FVector(L*.5f,s*34,5),FVector(L,5,8),FColor(92,72,56));for(float X=20;X<L;X+=66)Box(TWood,FVector(X,0,1),FVector(16,110,4),Shade(FColor(82,66,50)));}
 }
 float s_(float Wide){return (R.FRand()<.5f?-1:1)*Wide*.3f;}
 void Finish(){RedBarrels();
  if(FParse::Param(FCommandLine::Get(),TEXT("MapPlan"))){ // every collider, for drawing a plan
   FString Out;TArray<UBoxComponent*> All;Field->GetComponents(All);for(auto B:All){const FVector P=B->GetComponentLocation(),S=B->GetUnscaledBoxExtent();const FRotator Q=B->GetComponentRotation();Out+=FString::Printf(TEXT("%.1f %.1f %.1f %.1f %.1f %.1f %.3f %.3f %d %d\n"),P.X,P.Y,P.Z,S.X,S.Y,S.Z,Q.Yaw,Q.Pitch,B->ComponentHasTag(TEXT("Floor"))?1:0,B->ComponentHasTag(TEXT("Low"))||B->ComponentHasTag(TEXT("Gate"))?1:0);}
   for(const auto& P:Field->Checks)Out+=FString::Printf(TEXT("check %.0f %.0f %.0f\n"),P.X,P.Y,P.Z);for(const auto& P:Field->Entries)Out+=FString::Printf(TEXT("entry %.0f %.0f %.0f\n"),P.X,P.Y,P.Z);for(const auto& H:Field->Hops)Out+=FString::Printf(TEXT("hop %.0f %.0f %.0f %.0f %.0f %.0f %d\n"),H.A.X,H.A.Y,H.A.Z,H.B.X,H.B.Y,H.B.Z,H.Both?1:0);
   for(const auto& S:Field->Stashes)Out+=FString::Printf(TEXT("stash %.0f %.0f %.0f\n"),S.P.X,S.P.Y,S.P.Z);FFileHelper::SaveStringToFile(Out,*(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Plan%d.txt"),Field->District)));
  }
  GeoDumpBatches(Field,Batches);if(GeoDumping())Field->GetWorldTimerManager().SetTimerForNextTick([S=TWeakObjectPtr<AField>(Field)]{if(S.IsValid())GeoDumpThings(S.Get());});int Pieces=0,Solids=0;
  int Turn=0;for(auto& Pair:Batches){
   if(!(Turn++&7)&&Field->Cut<=0)ULitUI::Step(Field,.50f+.32f*Turn/Batches.Num(),TEXT("Raising the buildings"));
   const int M=Pair.Key%65536/1024,Tier=Pair.Key/256%4;const FString Name=FString::Printf(TEXT("SM_%d"),Pair.Key);
   if(!Baking()&&Tier!=2&&Pair.Value.P.Num())Night::NoteSkin(Field,M,Pair.Value.P,Pair.Value.N,Pair.Value.I); // what a bullet hits here, see GunFX.cpp
   auto Look=Paint(M);if(!Look)Look=Night::Finish(Layer(M));if(Baking()){Bakery(Field->District).Add(Name,Pair.Value,Look,M);continue;}
   UPrimitiveComponent* C=nullptr;
   if(auto Solid=Field->Cut>0&&Pair.Value.P.IsEmpty()?LoadObject<UStaticMesh>(nullptr,*(Bakery(Field->District).Folder(M)+TEXT(".")+Name),nullptr,LOAD_NoWarn):Bakery(Field->District).Find(Name,Pair.Value,M)){
    auto Still=NewObject<UStaticMeshComponent>(Field);Still->SetupAttachment(Root);Still->SetMobility(EComponentMobility::Movable);Still->SetStaticMesh(Solid);Still->SetMaterial(0,Look);Still->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    // Same lighting as the drawn version. The place never moves, so its shadows can stay cached.
    const int Kind=Layer(M);Still->SetCastShadow(Kind!=2&&Kind!=5&&Kind!=1&&Kind!=14);Still->bAffectDistanceFieldLighting=false;Still->ShadowCacheInvalidationBehavior=EShadowCacheInvalidationBehavior::Static;Still->RegisterComponent();C=Still;Solids++;
   }else C=Pair.Value.Draw(Root,Layer(M),FVector::ZeroVector,0,false,Paint(M));
   if(!C)continue;Pieces++;C->ComponentTags.Add(FName(TEXT("Bin"),Pair.Key+1));if(Pair.Key>=65536)C->ComponentTags.Add(StoreyTag(Pair.Key/65536));
   if(Tier==1)C->SetCullDistance(6200);if(Tier==2){C->SetCullDistance(6800);C->SetTranslucentSortPriority(1);}if(Tier==3)C->SetCastShadow(false);
  }
  Stashes();if(Baking()){Bakery(Field->District).Save();return;}
  FinishProps();FinishLitter();Batches.Empty();UE_LOG(LogTemp,Display,TEXT("MAP nanite: %d of %d pieces"),Solids,Pieces);
  UE_LOG(LogTemp,Display,TEXT("MAP kit: %d interiors, %d lights, %d colliders, %d vertices in %d batches, %d ladders, collision %08x"),Interiors,LightCount,Colliders,Vertices,Pieces,Field->Ladders.Num(),Sum);
 }
};
