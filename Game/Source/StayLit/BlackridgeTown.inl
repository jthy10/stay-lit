// Blackridge: a planned town that fills the whole 240 m county.
//
// TownPlan() lays out streets, blocks and lots from fixed seeds, so the server and
// every client build the same town. FTownBuilder turns each lot into geometry and
// collision. FTownNav rasterises that collision into a grid and gives the infected
// real routes through streets, alleys and open doors.
//
// Lot space: X runs along the facade, the front faces -Y, Z is up. Units are cm.

enum ETown{TBrick,TPlaster,TSiding,TShingle,TCobble,TYard,TConcrete,TWood,TMetal,TAsphalt,TGlass,TLit,TDark,TOWN_SURFACES};
enum ELot{LShop,LHouse,LMill,LChurch,LHall,LShed};

struct FTownLot {
 FVector2D C,H;      // centre and world-space half extents
 float Yaw=0;
 int32 Kind=LShop,Seed=0;
 bool OpenLeft=true,OpenRight=true,Shallow=false;
};
struct FTownRect {
 double X0,Y0,X1,Y1;
 double W() const{return X1-X0;}
 double D() const{return Y1-Y0;}
 bool Hits(const FTownRect& O,double Pad=0) const{return X0-Pad<O.X1&&X1+Pad>O.X0&&Y0-Pad<O.Y1&&Y1+Pad>O.Y0;}
 bool Has(double X,double Y,double Pad=0) const{return X>X0-Pad&&X<X1+Pad&&Y>Y0-Pad&&Y<Y1+Pad;}
};
struct FTownPlan {
 TArray<FTownLot> Lots;
 TArray<FTownRect> Blocks;
 TArray<FVector> Trees;
};

static constexpr double TownX[]={-10900,-8700,-4700,-400,4700,8200,10900};
static constexpr double TownY[]={-10900,-8200,-4700,-400,4700,8200,10900};
static constexpr double TownWoods=4200;      // the old woodland and generator stay inside this square
static double TownSetback(double Road){return Road==-400?1150:500;}
// Existing gas stations with their forecourts.
static const FTownRect TownStations[]={{5850,5200,7560,6780},{-8250,5200,-6550,6780},{5650,-7700,7200,-5840},{-8345,-7700,-6800,-5840}};
static const FTownRect TownSquare{750,5200,4200,7700},TownMarket{-4200,-7700,-1550,-5200},TownChurch{-8200,750,-5200,4200},TownMill{5200,-4200,7700,-1550};

static FTownPlan MakeTownPlan(){
 FTownPlan Plan;
 FRandomStream R(90210);
 auto Row=[&](FTownRect Area,int Side,bool Homes,bool Shallow=false){
  // Side: 0 faces -Y, 1 faces +X, 2 faces +Y, 3 faces -X.
  const bool AlongX=Side%2==0;
  const double End=AlongX?Area.X1:Area.Y1;
  double At=AlongX?Area.X0:Area.Y0,Run=0;
  bool Joined=false;
  while(End-At>=520){
   double Width=Homes?R.RandRange(68,88)*10:R.RandRange(56,102)*10;
   if(End-At-Width<760)Width=End-At<=1250?End-At:(End-At)*.5;
   const FTownRect Lot=AlongX?FTownRect{At,Area.Y0,At+Width,Area.Y1}:FTownRect{Area.X0,At,Area.X1,At+Width};
   bool Taken=false;
   for(const auto& Station:TownStations)Taken|=Lot.Hits(Station,40);
   if(Taken){At+=60;if(Joined&&Plan.Lots.Num())(Side==0||Side==1?Plan.Lots.Last().OpenRight:Plan.Lots.Last().OpenLeft)=true;Joined=false;Run=0;continue;}
   Run+=Width;
   const bool Touch=!Homes&&Run<2500&&R.FRand()<.62f&&End-At-Width>=520;
   FTownLot L;
   L.C=FVector2D((Lot.X0+Lot.X1)*.5,(Lot.Y0+Lot.Y1)*.5);L.H=FVector2D(Lot.W()*.5,Lot.D()*.5);
   L.Yaw=Side*90;L.Kind=Homes?LHouse:LShop;L.Seed=R.RandRange(1,1<<28);L.Shallow=Shallow;
   // Lot-space +X runs with the row for sides 0 and 1 and against it for 2 and 3.
   (Side<2?L.OpenLeft:L.OpenRight)=!Joined;(Side<2?L.OpenRight:L.OpenLeft)=!Touch;
   Plan.Lots.Add(L);
   Joined=Touch;if(!Touch)Run=0;
   At+=Width+(Touch?0:R.RandRange(24,31)*10);
  }
 };
 TFunction<void(FTownRect,bool)> Fill=[&](FTownRect A,bool Homes){
  const double Short=FMath::Min(A.W(),A.D());
  if(Short<430)return;
  if(Short>2700){
   // Divide deep blocks with a narrow lane.
   constexpr double Lane=165;
   if(A.W()<A.D()){const double M=(A.X0+A.X1)*.5;Fill({A.X0,A.Y0,M-Lane,A.Y1},Homes);Fill({M+Lane,A.Y0,A.X1,A.Y1},Homes);}
   else{const double M=(A.Y0+A.Y1)*.5;Fill({A.X0,A.Y0,A.X1,M-Lane},Homes);Fill({A.X0,M+Lane,A.X1,A.Y1},Homes);}
   return;
  }
  Plan.Blocks.Add(A);
  const double Depth=FMath::Clamp((Short-330)*.5,420.,Homes?1000.:860.);
  if(A.W()>=A.D()){Row({A.X0,A.Y0,A.X1,A.Y0+Depth},0,Homes);Row({A.X0,A.Y1-Depth,A.X1,A.Y1},2,Homes);}
  else{Row({A.X0,A.Y0,A.X0+Depth,A.Y1},3,Homes);Row({A.X1-Depth,A.Y0,A.X1,A.Y1},1,Homes);}
  // Sheds and pines occupy the yards behind the two rows.
  const double Court=Short-2*Depth;
  if(Court>620){
   const bool Wide=A.W()>=A.D();
   const double Length=Wide?A.W():A.D();
   for(double At=420;At<Length-300;At+=R.RandRange(62,86)*10){
    const FVector2D P=Wide?FVector2D(A.X0+At,(A.Y0+A.Y1)*.5):FVector2D((A.X0+A.X1)*.5,A.Y0+At);
    const FTownRect Lot{P.X-120,P.Y-120,P.X+120,P.Y+120};
    bool Taken=false;for(const auto& Station:TownStations)Taken|=Lot.Hits(Station,60);
    if(Taken)continue;
    if(R.FRand()<.5f)Plan.Trees.Add(FVector(P.X,P.Y,R.FRandRange(620,1050)));
    else{FTownLot L;L.C=P;L.H=FVector2D(120,120);L.Yaw=90*R.RandRange(0,3);L.Kind=LShed;L.Seed=R.RandRange(1,1<<28);Plan.Lots.Add(L);}
   }
  }
 };
 for(int i=0;i<6;i++)for(int j=0;j<6;j++){
  if((i==2||i==3)&&(j==2||j==3))continue;
  const FTownRect A{TownX[i]+TownSetback(TownX[i]),TownY[j]+TownSetback(TownY[j]),TownX[i+1]-TownSetback(TownX[i+1]),TownY[j+1]-TownSetback(TownY[j+1])};
  if((i==3&&j==4)||(i==2&&j==1)||(i==1&&j==3)||(i==4&&j==2))continue; // landmarks below
  Fill(A,i==0||i==5||j==0||j==5||(i==1&&j==2));
 }
 // Closed facades around the county line, open only where the highway is blockaded.
 for(int Side=0;Side<4;Side++)for(int Half:{-1,1}){
  const double A=Half<0?-11400:850,B=Half<0?-1650:11400;
  const double O0=Side==0||Side==3?11400:-11965,O1=Side==0||Side==3?11965:-11400;
  Row(Side%2==0?FTownRect{A,O0,B,O1}:FTownRect{O0,A,O1,B},Side,false,true);
 }
 // Inner ring: back to the woodland, facing the town, broken at the four approach roads.
 for(int Half:{-1,1}){
  const double A=Half<0?-4200:900,B=Half<0?-1700:4200;
  Row({A,-4200,B,-3600},0,false,true);Row({A,3600,B,4200},2,false,true);
  const double C=Half<0?-3330:900,D=Half<0?-1700:3330;
  Row({3600,C,4200,D},1,false,true);Row({-4200,C,-3600,D},3,false,true);
 }
 auto Landmark=[&](FVector2D C,FVector2D H,float Yaw,int Kind){FTownLot L;L.C=C;L.H=H;L.Yaw=Yaw;L.Kind=Kind;L.Seed=R.RandRange(1,1<<28);Plan.Lots.Add(L);};
 // Founders Square: town hall across the north side, shops down both flanks.
 Landmark(FVector2D(2475,7240),FVector2D(850,420),0,LHall);
 Row({750,5200,1330,7700},1,false,true);Row({3620,5200,4200,7700},3,false,true);
 // Market: shops back on to the highway and look over the stalls.
 Row({-2130,-7700,-1550,-5200},3,false,true);
 Landmark(FVector2D(-6050,2850),FVector2D(470,1000),0,LChurch);
 Landmark(FVector2D(6450,-2250),FVector2D(1050,560),0,LMill);
 for(const FTownRect& A:{TownSquare,TownMarket,TownChurch,TownMill})Plan.Blocks.Add(A);
 for(FVector2D P:{FVector2D(-8090,880),FVector2D(-7900,3900),FVector2D(-5420,3950),FVector2D(-7480,3950),FVector2D(1750,5500),FVector2D(3200,5500),FVector2D(1650,6550),FVector2D(3300,6550)})Plan.Trees.Add(FVector(P.X,P.Y,860));
 // Treeline past the blockades.
 for(int Side=0;Side<4;Side++)for(int k=0;k<9;k++){
  const double Along=-1700+k*325+R.FRandRange(-90,90),Out=(Side<2?1:-1)*(12200+R.FRandRange(0,420));
  Plan.Trees.Add(Side%2?FVector(Along,Out,R.FRandRange(800,1200)):FVector(Out,Along,R.FRandRange(800,1200)));
 }
 return Plan;
}
static const FTownPlan& TownPlan(){static const FTownPlan Plan=MakeTownPlan();return Plan;}
static const TArray<FVector>& TownTrees(){return TownPlan().Trees;}
static bool TownInWoods(double X,double Y){return FMath::Max(FMath::Abs(X),FMath::Abs(Y))<TownWoods;}
static bool TownPine(const FVector& P){
 if(!TownInWoods(P.X,P.Y))return false;
 for(const auto& L:TownPlan().Lots)if(FMath::Abs(P.X-L.C.X)<L.H.X+190&&FMath::Abs(P.Y-L.C.Y)<L.H.Y+190)return false;
 return true;
}
static bool TownRoad(double X,double Y){
 if(TownInWoods(X,Y))return false;
 for(double Road:TownX)if(FMath::Abs(X-Road)<TownSetback(Road))return true;
 for(double Road:TownY)if(FMath::Abs(Y-Road)<TownSetback(Road))return true;
 return TownSquare.Has(X,Y)||TownMarket.Has(X,Y);
}

static TArray<FVector> TownRooms; // centres of enterable buildings, for the test tour
struct FTownBuilder {
 USceneComponent* Root;
 TMap<int32,FBatch> Batches;
 FTransform F=FTransform::Identity;
 FRandomStream R{1};
 int32 Colliders=0,LightCount=0,Interiors=0,Vertices=0;

 // ---- primitives -------------------------------------------------------------
 void Quad(int M,FVector A,FVector B,FVector C,FVector D,FColor T,float Tile=300){
  A=F.TransformPosition(A);B=F.TransformPosition(B);C=F.TransformPosition(C);D=F.TransformPosition(D);
  FVector N=FVector::CrossProduct(B-A,C-A);if(!N.Normalize()){N=FVector::CrossProduct(C-A,D-A);if(!N.Normalize())return;}
  FVector U=FMath::Abs(N.Z)>.98?FVector::ForwardVector:FVector::CrossProduct(FVector::UpVector,N).GetSafeNormal();
  const FVector V=FVector::CrossProduct(N,U);
  const FVector Mid=(A+C)*.5;
  const int CX=FMath::Clamp(int((Mid.X+12000)/4000),0,5),CY=FMath::Clamp(int((Mid.Y+12000)/4000),0,5);
  FBatch& O=Batches.FindOrAdd(M*64+CX*8+CY);
  const int S=O.P.Num();
  for(const FVector& P:{A,B,C,D}){O.P.Add(P);O.N.Add(N);O.C.Add(T);O.UV.Add(FVector2D((P|U)/Tile,-(P|V)/Tile));}
  O.I.Append({S,S+2,S+1,S,S+3,S+2});Vertices+=4;
 }
 // Corner bits: 1 = +X, 2 = +Y, 4 = +Z. Skip bits hide faces in -X,+X,-Y,+Y,-Z,+Z order.
 void Hexa(int M,const FVector (&V)[8],FColor T,float Tile=300,int Skip=0){
  static const int Faces[6][4]={{0,4,6,2},{1,3,7,5},{0,1,5,4},{2,6,7,3},{0,2,3,1},{4,5,7,6}};
  for(int i=0;i<6;i++)if(!(Skip&(1<<i)))Quad(M,V[Faces[i][0]],V[Faces[i][1]],V[Faces[i][2]],V[Faces[i][3]],T,Tile);
 }
 void Box(int M,FVector C,FVector S,FColor T,float Tile=300,FRotator Rot=FRotator::ZeroRotator,int Skip=0){
  FVector V[8];const FVector H=S*.5;
  const bool Turned=!Rot.IsZero();
  for(int i=0;i<8;i++){
   FVector P(i&1?H.X:-H.X,i&2?H.Y:-H.Y,i&4?H.Z:-H.Z);
   V[i]=C+(Turned?Rot.RotateVector(P):P);
  }
  Hexa(M,V,T,Tile,Skip);
 }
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
 void Solid(FVector C,FVector S,float Yaw=0){
  auto B=Part<UBoxComponent>(Root,F.TransformPosition(C),FName(*FString::Printf(TEXT("Town_%d"),Colliders++)));
  B->SetNetAddressable();B->SetBoxExtent(S*.5);B->SetRelativeRotation(FRotator(0,F.Rotator().Yaw+Yaw,0));
  B->SetCollisionProfileName(TEXT("BlockAll"));B->SetGenerateOverlapEvents(false);B->SetCanEverAffectNavigation(false);
  B->ComponentTags.Add(TEXT("DistrictBuilding"));
 }
 void Light(FVector P,FColor C,float Radius,float Power,float Haze=.5f){
  auto L=Bulb(Root,F.TransformPosition(P),C,Radius,Power);
  L->SetSourceRadius(14);L->SetVolumetricScatteringIntensity(Haze);
  L->MaxDrawDistance=6800;L->MaxDistanceFadeRange=1500;L->MarkRenderStateDirty();LightCount++;
 }
 void Words(FVector P,const FString& Text,float Size,FColor C,float Yaw=0){
  auto L=Part<UTextRenderComponent>(Root,F.TransformPosition(P));
  L->SetRelativeRotation(FRotator(0,F.Rotator().Yaw-90+Yaw,0));
  L->SetHorizontalAlignment(EHTA_Center);L->SetVerticalAlignment(EVRTA_TextCenter);
  L->SetWorldSize(Size);L->SetTextRenderColor(C);L->SetText(FText::FromString(Text));L->SetCullDistance(5200);
 }
 FColor Shade(FColor C,float Low=.82f,float High=1.1f){
  const float K=R.FRandRange(Low,High);
  return FColor(FMath::Min(255.f,C.R*K),FMath::Min(255.f,C.G*K),FMath::Min(255.f,C.B*K));
 }

 // ---- facade kit -------------------------------------------------------------
 struct FTurn {
  FTownBuilder& B;FTransform Old;
  FTurn(FTownBuilder& In,FVector P,float Yaw):B(In),Old(In.F){B.F=FTransform(FRotator(0,Yaw,0),P)*Old;}
  ~FTurn(){B.F=Old;}
 };
 // Openings are drawn on the plane y=0, facing -Y.
 void Window(float X,float Z,float W,float H,FColor Frame,bool Shutters){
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
 // Hollow ground floor with front and back doorways, solid storeys above.
 void Shell(int M,float W,float D,float Floor,float Top,float FrontX,float BackX,float DoorW,FColor T){
  constexpr float K=22,DoorH=226;
  auto Wall=[&](FVector C,FVector S){Box(M,C,S,T);Solid(C,S);};
  for(int S:{-1,1}){
   Wall(FVector(S*(W-K)*.5,0,Floor*.5),FVector(K,D-2*K,Floor));
   const float X=S<0?FrontX:BackX,Y=S*(D-K)*.5;
   const float L=X-DoorW*.5+W*.5,Rr=W*.5-X-DoorW*.5;
   Wall(FVector(-W*.5+L*.5,Y,Floor*.5),FVector(L,K,Floor));
   Wall(FVector(W*.5-Rr*.5,Y,Floor*.5),FVector(Rr,K,Floor));
   Wall(FVector(X,Y,(Floor+DoorH)*.5),FVector(DoorW,K,Floor-DoorH));
  }
  Box(M,FVector(0,0,(Floor+Top)*.5),FVector(W,D,Top-Floor),T,300,FRotator::ZeroRotator,16);
  Solid(FVector(0,0,(Floor+Top)*.5+4),FVector(W,D,Top-Floor-8));
  Box(TWood,FVector(0,0,Floor-3),FVector(W-2*K,D-2*K,6),FColor(112,104,92),220,FRotator::ZeroRotator,32);
  Box(TWood,FVector(0,0,2),FVector(W-6,D-6,4),FColor(148,122,94),200,FRotator::ZeroRotator,16);
  Interiors++;TownRooms.Add(F.TransformPosition(FVector(0,-D*.5+95,103)));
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

 // ---- interiors and props ----------------------------------------------------
 void Crate(FVector P,float S,float Yaw,bool Hard=true){
  Box(TWood,P+FVector(0,0,S*.5),FVector(S,S,S),Shade(FColor(150,122,86)),120,FRotator(0,Yaw,0),16);
  for(int E:{0,1})Box(TWood,P+FVector(0,0,S*(E?.93f:.07f)),FVector(S+5,S+5,S*.13f),FColor(108,86,60),120,FRotator(0,Yaw,0));
  if(Hard)Solid(P+FVector(0,0,S*.5),FVector(S,S,S),Yaw);
 }
 void Barrel(FVector P,bool Hard=true){
  const FColor C=Shade(R.FRand()<.5f?FColor(112,66,42):FColor(70,84,80));
  Tube(TMetal,P,P+FVector(0,0,88),29,29,10,C);
  for(float Z:{24.f,62.f})Tube(TMetal,P+FVector(0,0,Z),P+FVector(0,0,Z+5),31,31,10,C,false);
  if(Hard)Solid(P+FVector(0,0,44),FVector(52,52,88));
 }
 void Bench(FVector P,float Yaw){
  FTurn T(*this,P,Yaw);
  for(int i=0;i<3;i++){Box(TWood,FVector(0,-16+i*15,45),FVector(170,12,5),FColor(120,94,68));Box(TWood,FVector(0,28+i*3,60+i*16),FVector(170,4,12),FColor(120,94,68));}
  for(int S:{-1,1}){Box(TMetal,FVector(S*70,2,22),FVector(7,50,44),FColor(48,50,48));Box(TMetal,FVector(S*70,32,66),FVector(7,6,60),FColor(48,50,48));}
  Solid(FVector(0,4,32),FVector(172,58,64));
 }
 void Furnish(float W,float D,bool Shop){
  const float X=W*.5-70,Y=D*.5-70;
  Light(FVector(0,0,232),R.FRand()<.25f?FColor(196,214,255):FColor(255,176,104),820,3200,.2f);
  Tube(TMetal,FVector(0,0,300),FVector(0,0,252),1.5,1.5,4,FColor(30,30,30),false);
  Tube(TLit,FVector(0,0,252),FVector(0,0,238),7,9,6,FColor(255,190,120));
  if(Shop){
   // Counter to one side, stocked shelving on the opposite wall.
   Box(TWood,FVector(X-20,20,50),FVector(62,D*.42f,100),FColor(116,88,62),160);Box(TWood,FVector(X-20,20,103),FVector(76,D*.45f,6),FColor(84,62,46),160);
   Solid(FVector(X-20,20,52),FVector(72,D*.44f,106));
   Box(TMetal,FVector(X-20,-D*.08f,122),FVector(34,40,32),FColor(70,66,58));
   for(int S=0;S<4;S++){
    Box(TWood,FVector(-X+4,10,26+S*54),FVector(48,D*.5f,5),FColor(118,96,72),160);
    for(int k=0;k<7;k++)if(R.FRand()<.62f){const float H=R.FRandRange(14,34);Box(R.FRand()<.4f?TPlaster:TMetal,FVector(-X+R.FRandRange(-6,10),10-D*.22f+k*D*.072f,29+S*54+H*.5f),FVector(20,R.FRandRange(12,26),H),Shade(FColor(142,112,86),.4f,1.3f));}
   }
   Solid(FVector(-X+4,10,105),FVector(50,D*.5f,210));
  }else{
   Box(TWood,FVector(X-50,Y-60,40),FVector(120,200,14),FColor(110,84,60),160);Box(TPlaster,FVector(X-50,Y-62,54),FVector(112,190,18),FColor(128,120,110),160);
   Box(TWood,FVector(X-50,Y+34,62),FVector(124,8,124),FColor(96,72,52),160);Solid(FVector(X-50,Y-60,34),FVector(120,200,68));
   Box(TWood,FVector(-X+20,-10,74),FVector(110,150,6),FColor(122,94,66),160);
   for(int A:{-1,1})for(int B:{-1,1})Box(TWood,FVector(-X+20+A*46,-10+B*64,36),FVector(8,8,72),FColor(96,74,54));
   Solid(FVector(-X+20,-10,40),FVector(110,150,80));
   Box(TWood,FVector(-X+16,Y+30,105),FVector(90,50,210),FColor(84,64,50),160);Solid(FVector(-X+16,Y+30,105),FVector(90,50,210));
   Box(TPlaster,FVector(0,0,5),FVector(200,150,1.5),FColor(110,48,42),200);
  }
 }
 void Car(FVector P,float Yaw,bool Wreck){
  FTurn T(*this,P,Yaw);
  static const FColor Paint[]={FColor(92,30,26),FColor(44,62,72),FColor(116,108,92),FColor(38,54,42),FColor(74,74,78),FColor(130,96,44)};
  const FColor C=Shade(Paint[R.RandRange(0,5)],.7f),Chrome(132,132,128),Black(18,18,18);
  auto Taper=[&](int M,float X0,float X1,float Z0,float Z1,float Y0,float Y1,float In0,float In1,FColor K){
   const FVector V[8]={{X0,-Y0,Z0},{X1,-Y0,Z0},{X0,Y0,Z0},{X1,Y0,Z0},{X0+In0,-Y1,Z1},{X1-In1,-Y1,Z1},{X0+In0,Y1,Z1},{X1-In1,Y1,Z1}};Hexa(M,V,K,200);};
  Taper(TMetal,-218,218,34,66,84,90,0,0,C);           // sills
  Taper(TMetal,-218,-92,66,92,90,82,10,0,C);          // boot
  Taper(TMetal,58,218,66,90,90,80,0,16,C);            // bonnet
  Taper(TMetal,-92,58,66,94,90,84,0,0,C);             // doors
  Taper(TGlass,-96,64,94,134,81,62,34,46,FColor(16,20,23));
  Taper(TMetal,-64,20,132,139,64,58,4,8,C);           // roof
  for(int S:{-1,1}){
   Box(TMetal,FVector(-20,S*73,114),FVector(7,7,44),C,200,FRotator(0,0,S*-22));
   Box(TMetal,FVector(S*221,0,46),FVector(12,182,17),Chrome);
   for(int E:{-1,1}){
    Tube(TDark,FVector(E*136,S*66,31),FVector(E*136,S*91,31),31,31,12,Black);
    Tube(TMetal,FVector(E*136,S*88,31),FVector(E*136,S*93,31),16,14,8,Chrome);
    Tube(E>0?TGlass:TDark,FVector(E*214,S*62,70),FVector(E*221,S*62,70),12,12,8,E>0?FColor(120,120,108):FColor(86,12,10));
   }
  }
  if(Wreck)Box(TMetal,FVector(140,0,112),FVector(150,150,5),C,200,FRotator(34,0,3));
  Solid(FVector(0,0,48),FVector(440,184,96));Solid(FVector(-14,0,116),FVector(130,140,42));
 }
 void Lamp(FVector P,float Yaw,bool On){
  FTurn T(*this,P,Yaw);
  const FColor Iron(46,50,48);
  Tube(TMetal,FVector(0,0,0),FVector(0,0,46),15,10,8,Iron);Tube(TMetal,FVector(0,0,46),FVector(0,0,392),6,4.5,7,Iron,false);
  Tube(TMetal,FVector(0,0,388),FVector(0,-86,414),4,3.5,6,Iron,false);
  Tube(TMetal,FVector(0,-86,398),FVector(0,-86,422),25,7,8,Iron);
  Tube(On?TLit:TGlass,FVector(0,-86,384),FVector(0,-86,398),14,20,8,On?FColor(255,178,92):FColor(30,32,32),false);
  Tube(On?TLit:TGlass,FVector(0,-86,384),FVector(0,-86,380),14,3,8,On?FColor(255,178,92):FColor(30,32,32));
  Solid(FVector(0,0,200),FVector(20,20,400));
  if(On)Light(FVector(0,-92,366),FColor(255,158,82),1850,15500,.6f);
 }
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
   Solid(FVector(M,0,Iron?68:46),FVector(Len,10,Iron?136:92));
  };
  if(Gate){Span(-L*.5,-95);Span(95,L*.5);}else Span(-L*.5,L*.5);
 }
 void Clutter(FVector P,float Yaw){
  FTurn T(*this,P,Yaw);
  switch(R.RandRange(0,5)){
   case 0:{ // dumpster
    const FColor C=Shade(FColor(52,78,66));
    Box(TMetal,FVector(0,0,62),FVector(180,92,104),C,200);Box(TMetal,FVector(0,4,119),FVector(186,100,8),FColor(40,46,44),200,FRotator(0,0,5));
    for(int i=0;i<4;i++)Box(TMetal,FVector(-66+i*44,-48,62),FVector(8,7,98),C);Solid(FVector(0,0,62),FVector(184,96,124));break;}
   case 1:Barrel(FVector(-34,0,0));Barrel(FVector(32,6,0));break;
   case 2:Crate(FVector(-46,0,0),78,8);Crate(FVector(40,4,0),62,-14);Crate(FVector(-40,2,78),52,24,false);break;
   case 3:for(int i=0;i<5;i++)Box(TWood,FVector(R.FRandRange(-4,4),0,8+i*14),FVector(118,88,9),Shade(FColor(142,120,92)),130,FRotator(0,R.FRandRange(-5,5),0));Solid(FVector(0,0,36),FVector(120,90,72));break;
   case 4:for(int i=0;i<4;i++){const FVector Q(-54+i*36,R.FRandRange(-12,12),0);Tube(TDark,Q,Q+FVector(R.FRandRange(-6,6),0,R.FRandRange(34,52)),23,7,7,FColor(20,21,23));}break;
   default:Tube(TMetal,FVector(0,0,0),FVector(0,0,72),25,29,10,FColor(98,102,100),true);Tube(TMetal,FVector(0,0,72),FVector(0,0,82),31,8,10,FColor(80,84,82));Solid(FVector(0,0,40),FVector(54,54,80));
  }
 }

 // ---- building types ---------------------------------------------------------
 void Shop(const FTownLot& L,float W,float D){
  static const TCHAR* Names[]={TEXT("GENERAL STORE"),TEXT("PHARMACY"),TEXT("BAKERY"),TEXT("BUTCHER"),TEXT("HARDWARE"),TEXT("BLACKRIDGE INN"),TEXT("POST OFFICE"),TEXT("BARBER"),TEXT("TAILOR"),TEXT("BOOKS"),TEXT("DINER"),TEXT("PAWN SHOP"),TEXT("CLOCKMAKER"),TEXT("FUNERAL HOME"),TEXT("TAVERN"),TEXT("DRY GOODS"),TEXT("LAUNDRY"),TEXT("TOYS"),TEXT("SHERIFF"),TEXT("PHOTO STUDIO"),TEXT("ANTIQUES"),TEXT("DENTIST"),TEXT("BANK"),TEXT("RADIO REPAIR")};
  static const FColor Bricks[]={FColor(214,200,192),FColor(168,150,146),FColor(196,164,136),FColor(140,134,140),FColor(226,206,176)};
  static const FColor Renders[]={FColor(168,158,138),FColor(134,146,140),FColor(158,126,104),FColor(120,124,134)};
  static const FColor Accents[]={FColor(110,34,30),FColor(34,66,62),FColor(42,50,78),FColor(104,78,36),FColor(56,44,52)};
  const float Pick=R.FRand();
  const int Wall=Pick<.58f?TBrick:Pick<.84f?TPlaster:TSiding;
  const FColor T=Wall==TBrick?Bricks[R.RandRange(0,4)]:Renders[R.RandRange(0,3)],Accent=Accents[R.RandRange(0,4)],Frame=R.FRand()<.5f?Accent:FColor(150,142,126),Stone(134,128,116);
  const int Storeys=R.FRand()<(L.Shallow?.5f:.36f)?3:2;
  constexpr float Floor=318;const float H=Floor+(Storeys-1)*276+34;
  const bool Open=!L.Shallow&&W>=600&&D>=430&&R.FRand()<.5f;
  const float DoorX=R.FRand()<.5f?0:(R.FRand()<.5f?-1:1)*(W*.5-130),BackX=(R.FRand()<.5f?-1:1)*W*.16f;
  if(Open)Shell(Wall,W,D,Floor,H,DoorX,BackX,170,T);else Block(Wall,W,D,H,T);
  {
   FTurn Front(*this,FVector(0,-D*.5,0),0);
   // Shopfront: stall risers, plate glass, pilasters and a painted fascia.
   const float Lo=-W*.5+34,Hi=W*.5-34;
   auto Glaze=[&](float A,float B){
    const float Wd=B-A;if(Wd<90)return;const float X=(A+B)*.5;
    const float Mood=R.FRand();
    Trim(TWood,FVector(X,-6,30),FVector(Wd,14,60),Accent);
    Box(Mood<.16f?TLit:TGlass,FVector(X,-2,146),FVector(Wd-12,4,166),Mood<.16f?Shade(FColor(120,54,16),.4f,.85f):FColor(18,23,27),200,FRotator::ZeroRotator,8|16|32);
    const int Panes=FMath::Max(1,int(Wd/130));
    for(int i=0;i<=Panes;i++)Trim(TWood,FVector(A+6+(Wd-12)*i/Panes,-7,146),FVector(9,14,172),Accent);
    Trim(TWood,FVector(X,-7,196),FVector(Wd,12,7),Accent);
    if(Mood>.62f)for(int i=0;i<4;i++)Box(TWood,FVector(X+R.FRandRange(-8,8),-16,84+i*41),FVector(Wd-R.FRandRange(0,34),4,20),Shade(FColor(172,152,124),.6f),130,FRotator(R.FRandRange(-4,4),0,0),8);
   };
   Glaze(Lo,DoorX-94);Glaze(DoorX+94,Hi);
   if(Open)OpenDoor(DoorX,170,226,Accent);else Door(DoorX,118,222,Accent);
   for(int S:{-1,1}){Trim(TConcrete,FVector(S*(W*.5-15),-9,132),FVector(32,20,264),Stone);Trim(TConcrete,FVector(S*(W*.5-15),-12,14),FVector(40,28,28),Stone);}
   Trim(TWood,FVector(0,-13,270),FVector(W-4,28,52),Accent);Trim(TConcrete,FVector(0,-20,301),FVector(W+2,42,11),Stone);
   Words(FVector(0,-29,270),Names[L.Seed%UE_ARRAY_COUNT(Names)],FMath::Min(40.f,W*.055f),FColor(206,186,142));
   if(R.FRand()<.42f)Awning(0,246,W-90,Accent);
   if(R.FRand()<.34f){ // hanging sign
    const float X=(R.FRand()<.5f?-1:1)*(W*.5-46);
    Tube(TMetal,FVector(X,-4,372),FVector(X,-104,372),2.5,2.5,5,FColor(40,40,38),false);
    Box(TWood,FVector(X,-62,336),FVector(6,76,54),Accent,130,FRotator(0,0,R.FRandRange(-7,7)));
   }
   const int N=FMath::Max(2,int((W-60)/180));
   for(int S=1;S<Storeys;S++){
    const float Z=Floor+(S-1)*276+148;
    for(int i=0;i<N;i++)Window(-W*.5+(i+.5f)*W/N,Z,88,146,Frame,false);
    if(S>1)Trim(TConcrete,FVector(0,-9,Z-146),FVector(W,20,11),Stone);
   }
   // Dentilled cornice.
   Trim(TConcrete,FVector(0,-15,H-22),FVector(W+4,32,20),Stone);Trim(TConcrete,FVector(0,-21,H-6),FVector(W+4,46,14),Stone);
   for(int i=0;i<int(W/62);i++)Trim(TConcrete,FVector(-W*.5+31+i*62,-11,H-40),FVector(20,22,16),Stone);
   Tube(TMetal,FVector(W*.5-40,-12,0),FVector(W*.5-40,-12,H-30),6,6,6,FColor(62,62,58),false);
   if(Storeys==3&&R.FRand()<.30f){ // iron fire escape
    const FColor Rust(88,66,52);const float X=-W*.22f;
    for(int S=1;S<3;S++){
     const float Z=Floor+(S-1)*276+58;
     Box(TMetal,FVector(X,-56,Z),FVector(230,96,6),Rust);
     for(int k=0;k<6;k++)Box(TMetal,FVector(X-112+k*45,-103,Z+46),FVector(4,4,90),Rust);
     Box(TMetal,FVector(X,-103,Z+91),FVector(230,5,5),Rust);
     for(int E:{-1,1})Box(TMetal,FVector(X+E*113,-56,Z+91),FVector(5,96,5),Rust);
    }
    for(int k=0;k<10;k++)Box(TMetal,FVector(X-44+k*13,-62,Floor+70+k*27),FVector(20,56,4),Rust);
   }
  }
  for(int S:{-1,1})if(S<0?L.OpenLeft:L.OpenRight){
   FTurn Side(*this,FVector(S*W*.5,0,0),S>0?90:-90);
   const int N=FMath::Max(1,int(D/300));
   for(int St=1;St<Storeys;St++)for(int i=0;i<N;i++)Window(-D*.5+(i+.5f)*D/N,Floor+(St-1)*276+148,76,128,Frame,false);
   Trim(TConcrete,FVector(0,-7,H-8),FVector(D,16,18),Stone);
  }
  if(FMath::Max(FMath::Abs(L.C.X),FMath::Abs(L.C.Y))<11400){
   FTurn Back(*this,FVector(0,D*.5,0),180);
   if(Open)OpenDoor(-BackX,170,226,FColor(84,80,70));else{Door(-BackX,108,214,FColor(84,80,70));Window(BackX+W*.12f,150,80,90,Frame,false);}
   for(int St=1;St<Storeys;St++)for(int S:{-1,1})Window(S*W*.24f,Floor+(St-1)*276+148,76,124,Frame,false);
   if(!L.Shallow&&R.FRand()<.34f){Box(TLit,FVector(-BackX,-16,262),FVector(16,16,12),FColor(150,84,32));Light(FVector(-BackX,-34,250),FColor(255,168,96),900,2600,.6f);}
   if(R.FRand()<.6f)Box(TMetal,FVector(BackX,-24,232),FVector(170,54,7),FColor(92,74,58),200,FRotator(0,0,9));
  }
  // Tarred roof, parapet and rooftop plant.
  Box(TDark,FVector(0,0,H-3),FVector(W-30,D-30,6),FColor(36,36,38),300,FRotator::ZeroRotator,16);
  for(int S:{-1,1}){Box(Wall,FVector(S*(W*.5-11),0,H+22),FVector(22,D,48),T);Box(Wall,FVector(0,S*(D*.5-11),H+22),FVector(W,22,48),T);}
  Box(TConcrete,FVector(0,-D*.5+11,H+49),FVector(W+8,34,8),Stone);
  Chimney(FVector(W*.5-70,D*.22f,H),R.FRandRange(110,170));
  if(R.FRand()<.4f)Box(TMetal,FVector(-W*.2f,D*.1f,H+42),FVector(120,90,84),FColor(92,96,94));
  if(Open)Furnish(W-44,D-44,true);
 }
 void House(const FTownLot& L,float W,float D){
  static const FColor Walls[]={FColor(206,204,194),FColor(152,166,164),FColor(178,158,126),FColor(140,150,128),FColor(166,130,120),FColor(120,130,146)};
  static const FColor Roofs[]={FColor(120,112,112),FColor(140,98,82),FColor(92,98,108)};
  const float Bw=FMath::Clamp(W-70.f,430.f,720.f),Bd=FMath::Clamp(D-300.f,D<520?D-60:380.f,620.f);
  const float Front=D<520?-D*.5+30:-D*.5+215;
  const int Wall=R.FRand()<.72f?TSiding:R.FRand()<.5f?TBrick:TPlaster;
  const FColor T=Walls[R.RandRange(0,5)],Roof=Roofs[R.RandRange(0,2)],Frame(166,160,146);
  static const FColor Shut[]={FColor(56,72,66),FColor(88,42,36),FColor(46,52,72),FColor(90,76,52)};ShutterTint=Shut[R.RandRange(0,3)];
  const int Storeys=R.FRand()<.58f?2:1;constexpr float Floor=290;
  const float H=Storeys*276+20,Rise=Bd*R.FRandRange(.40f,.56f);
  const bool Open=Bw>=480&&Bd>=370&&R.FRand()<.42f;
  const float Bx=R.FRandRange(-1,1)*(W-Bw)*.5f*.7f,DoorX=Open||R.FRand()<.6f?0:Bw*.24f;
  Quad(TYard,FVector(-W*.5,-D*.5,1.5),FVector(W*.5,-D*.5,1.5),FVector(W*.5,D*.5,1.5),FVector(-W*.5,D*.5,1.5),FColor(206,206,196),420);
  {
   FTurn Body(*this,FVector(Bx,Front+Bd*.5,0),0);
   if(Open){Shell(Wall,Bw,Bd,FMath::Min(Floor,H-6),H,DoorX,-DoorX*.6f,170,T);Furnish(Bw-44,Bd-44,false);}
   else Block(Wall,Bw,Bd,H,T);
   Box(TConcrete,FVector(0,0,11),FVector(Bw+10,Bd+10,Open?.5f:22),FColor(110,106,98),300,FRotator::ZeroRotator,16);
   Gable(Wall,Bw,Bd,H,Rise,38,T,Roof);
   Solid(FVector(0,0,H+Rise*.32f),FVector(Bw,Bd*.55f,Rise*.64f));
   for(int S:{-1,1})Trim(TWood,FVector(S*(Bw*.5-7),-Bd*.5-3,H*.5),FVector(18,10,H),Frame);
   {
    FTurn Face(*this,FVector(0,-Bd*.5,0),0);
    if(Open)OpenDoor(DoorX,170,226,ShutterTint);else Door(DoorX,104,214,ShutterTint);
    for(int S:{-1,1}){const float X=S*Bw*.32f+(DoorX>1&&S>0?1000:0);if(X<Bw*.5)Window(X,150,86,124,Frame,true);}
    if(DoorX>1)Window(-Bw*.02f,150,86,124,Frame,true);
    if(Storeys==2)for(int S:{-1,0,1})Window(S*Bw*.31f,424,80,122,Frame,true);
    // Porch.
    const float Pw=Bw*(R.FRand()<.6f?.94f:.5f),Pd=128,Px=Pw>Bw*.6f?0:DoorX;
    Box(TWood,FVector(Px,-Pd*.5,5),FVector(Pw,Pd,8),FColor(138,126,108),200,FRotator::ZeroRotator,16);
    const int Posts=Pw>Bw*.6f?4:2;
    for(int i=0;i<Posts;i++){const float X=Px-Pw*.5+9+(Pw-18)*i/(Posts-1);if(FMath::Abs(X-DoorX)<104)continue;Box(TWood,FVector(X,-Pd+9,120),FVector(12,12,232),Frame,200,FRotator::ZeroRotator,16);Solid(FVector(X,-Pd+9,120),FVector(14,14,240));}
    const FVector V[8]={{Px-Pw*.5-14,-Pd-16,232},{Px+Pw*.5+14,-Pd-16,232},{Px-Pw*.5-14,0,268},{Px+Pw*.5+14,0,268},{Px-Pw*.5-14,-Pd-16,242},{Px+Pw*.5+14,-Pd-16,242},{Px-Pw*.5-14,0,278},{Px+Pw*.5+14,0,278}};
    Hexa(TShingle,V,Roof,260,8);
    if(R.FRand()<.30f){Box(TLit,FVector(Px+50,-Pd*.5,222),FVector(12,12,14),FColor(255,170,84));Light(FVector(Px+50,-Pd*.6f,205),FColor(255,158,80),560,900,.5f);}
   }
   for(int S:{-1,1}){
    FTurn Side(*this,FVector(S*Bw*.5,0,0),S>0?90:-90);
    for(int St=0;St<Storeys;St++)for(int E:{-1,1})Window(E*Bd*.25f,150+St*274,72,112,Frame,false);
    Window(0,H+Rise*.36f,48,56,Frame,false);
   }
   {FTurn Back(*this,FVector(0,Bd*.5,0),180);if(Open)OpenDoor(DoorX*.6f,170,226,FColor(86,82,72));else Door(DoorX*.6f,98,208,FColor(86,82,72));for(int S:{-1,1})Window(S*Bw*.33f,150,70,96,Frame,false);if(Storeys==2)for(int S:{-1,1})Window(S*Bw*.26f,424,74,110,Frame,false);}
   Chimney(FVector((R.FRand()<.5f?-1:1)*Bw*.34f,Bd*.12f,H+Rise*.35f),Rise*.65f+90);
  }
  if(D>=520){
   const float Z=-D*.5+16,GateX=Bx+DoorX;
   Fence(FVector(-W*.5+8,Z,0),FVector(GateX-90,Z,0),false);Fence(FVector(GateX+90,Z,0),FVector(W*.5-8,Z,0),false);
   Quad(TCobble,FVector(GateX-55,-D*.5,2.5),FVector(GateX+55,-D*.5,2.5),FVector(GateX+55,Front-120,2.5),FVector(GateX-55,Front-120,2.5),FColor(170,166,158),300);
   Box(TWood,FVector(GateX+118,Z-16,52),FVector(8,8,104),FColor(120,108,90));Box(TMetal,FVector(GateX+118,Z-18,112),FVector(22,42,24),Shade(FColor(96,104,108)));
  }
 }
 void Shed(){
  const FColor T=Shade(FColor(150,134,112));
  Box(TWood,FVector(0,0,105),FVector(230,220,210),T,220,FRotator::ZeroRotator,16|32);Solid(FVector(0,0,105),FVector(230,220,210));
  Gable(TWood,230,220,210,70,20,T,FColor(104,98,96));
  FTurn Front(*this,FVector(0,-110,0),0);Door(0,96,186,Shade(FColor(96,88,74)));
 }
 void Mill(float W,float D){
  const FColor T(170,150,142);
  const float H=760;Block(TBrick,W,D,H,T);
  for(int k=0;k<5;k++){ // saw-tooth roof
   const float X0=-W*.5+k*W/5,X1=X0+W/5;
   Quad(TShingle,FVector(X0,-D*.5,H),FVector(X1,-D*.5,H+170),FVector(X1,D*.5,H+170),FVector(X0,D*.5,H),FColor(110,106,104));
   Quad(TGlass,FVector(X1,-D*.5,H),FVector(X1,D*.5,H),FVector(X1,D*.5,H+170),FVector(X1,-D*.5,H+170),FColor(24,30,34));
   Quad(TBrick,FVector(X0,-D*.5,H),FVector(X1,-D*.5,H),FVector(X1,-D*.5,H+170),FVector(X1,-D*.5,H+170),T);
   Quad(TBrick,FVector(X1,D*.5,H),FVector(X0,D*.5,H),FVector(X1,D*.5,H+170),FVector(X1,D*.5,H+170),T);
  }
  for(int S:{0,1,2,3}){
   const float Lw=S%2?D:W;FTurn Side(*this,S==0?FVector(0,-D*.5,0):S==1?FVector(W*.5,0,0):S==2?FVector(0,D*.5,0):FVector(-W*.5,0,0),S*90);
   const int N=int(Lw/210);
   for(int St=0;St<3;St++)for(int i=0;i<N;i++)if(St||S||FMath::Abs(i-(N-1)*.5f)>1.1f)Window(-Lw*.5+(i+.5f)*Lw/N,150+St*236,118,150,FColor(78,82,78),false);
   for(int i=0;i<=N;i++)Trim(TBrick,FVector(FMath::Clamp(-Lw*.5+i*Lw/N,-Lw*.5+14,Lw*.5-14),-9,H*.5),FVector(28,20,H),T);
  }
  {FTurn Front(*this,FVector(0,-D*.5,0),0);
   Box(TMetal,FVector(0,-6,150),FVector(330,12,300),FColor(96,72,56),200,FRotator::ZeroRotator,8|16);for(int i=0;i<8;i++)Trim(TMetal,FVector(-150+i*43,-14,150),FVector(7,9,296),FColor(74,56,46));
   Trim(TWood,FVector(0,-14,356),FVector(620,26,70),FColor(70,60,50));Words(FVector(0,-30,356),TEXT("BLACKRIDGE TIMBER MILL"),46,FColor(214,196,156));}
  // Brick stack.
  Tube(TBrick,FVector(-W*.5-110,D*.2f,0),FVector(-W*.5-110,D*.2f,1500),92,60,14,T,true,300);Solid(FVector(-W*.5-110,D*.2f,500),FVector(160,160,1000));
  Tube(TConcrete,FVector(-W*.5-110,D*.2f,1500),FVector(-W*.5-110,D*.2f,1530),72,72,14,FColor(120,112,104));
 }
 void Church(float W,float D){
  const FColor T(196,196,188),Frame(140,134,122),Roof(96,96,104);
  const float H=520;
  {
   FTurn Nave(*this,FVector(0,110,0),0);const float N=D-220;
   Block(TSiding,W,N,H,T);
   FTurn Across(*this,FVector::ZeroVector,90);Gable(TSiding,N,W,H,430,44,T,Roof);
  }
  for(int S:{-1,1}){
   FTurn Side(*this,FVector(S*W*.5,110,0),S>0?90:-90);
   for(int i=0;i<5;i++){
    const float X=(i-2)*(D-300)/5;
    // Tall lancets, some still candle lit behind coloured glass.
    const bool Lit=R.FRand()<.6f;const FColor G=Lit?Shade(i%2?FColor(118,30,16):FColor(28,38,104),.6f,1.f):FColor(20,22,30);
    Box(Lit?TLit:TGlass,FVector(X,-2,250),FVector(76,4,250),G,200,FRotator::ZeroRotator,8);
    Quad(Lit?TLit:TGlass,FVector(X-38,-4,375),FVector(X+38,-4,375),FVector(X,-4,438),FVector(X,-4,438),G);
    for(int E:{-1,0,1})Trim(TWood,FVector(X+E*42,-6,E?250:268),FVector(E?9:5,14,E?254:290),Frame);
    for(int k=0;k<4;k++)Trim(TWood,FVector(X,-6,134+k*78),FVector(82,10,5),Frame);
    Trim(TConcrete,FVector(X,-12,118),FVector(104,26,12),FColor(120,116,108));
    Box(TSiding,FVector(X+(D-300)/10,-20,190),FVector(38,42,380),T,300,FRotator::ZeroRotator,8|16);
   }
  }
  // Bell tower and spire.
  FTurn Tower(*this,FVector(0,-D*.5+150,0),0);
  Block(TSiding,300,300,980,T);
  for(int Z:{340,660,970})Box(TWood,FVector(0,0,Z),FVector(326,326,18),Frame);
  for(int S=0;S<4;S++){
   FTurn Side(*this,FRotator(0,S*90,0).RotateVector(FVector(0,-150,0)),S*90);
   Box(TDark,FVector(0,-1,830),FVector(150,4,190),FColor(12,12,14),200,FRotator::ZeroRotator,8);for(int k=0;k<7;k++)Trim(TWood,FVector(0,-7,750+k*27),FVector(154,12,8),Frame);
   Quad(TShingle,FVector(-172,-22,980),FVector(172,-22,980),FVector(0,150,1700),FVector(0,150,1700),Roof,260);
   if(S==0){Door(0,150,250,FColor(78,40,34));Window(0,500,80,170,Frame,false);}
  }
  Box(TMetal,FVector(0,0,1750),FVector(9,9,130),FColor(60,60,58));Box(TMetal,FVector(0,0,1770),FVector(62,9,9),FColor(60,60,58),200,FRotator(0,0,0));
  for(int k=0;k<3;k++)Box(TConcrete,FVector(0,-178-k*0-26*(1-k),8+0*k),FVector(230-k*0,30,16),FColor(128,124,116),200,FRotator::ZeroRotator,16);
  Light(FVector(0,-250,250),FColor(255,150,76),820,1500,.6f);
 }
 void Hall(float W,float D){
  const FColor T(206,188,178),Stone(158,152,140),Roof(86,92,100);
  const float H=720;Block(TBrick,W,D,H,T);
  {
   FTurn Front(*this,FVector(0,-D*.5,0),0);
   for(int St=0;St<2;St++)for(int i=0;i<9;i++)if(FMath::Abs(i-4)>1)Window(-W*.5+(i+.5f)*W/9,190+St*290,104,184,FColor(166,160,146),false);
   for(int i=-1;i<=1;i++)Window(i*W/9,480,104,184,FColor(166,160,146),false);
   Door(0,190,280,FColor(86,44,34));for(int S:{-1,1})Window(S*W/9,190,90,184,FColor(166,160,146),false);
   // Portico.
   for(int i=0;i<4;i++){const float X=-300+i*200;Tube(TPlaster,FVector(X,-190,22),FVector(X,-190,560),30,25,14,FColor(196,190,176),false);Box(TConcrete,FVector(X,-190,12),FVector(78,78,24),Stone,300,FRotator::ZeroRotator,16);Box(TConcrete,FVector(X,-190,568),FVector(74,74,20),Stone);Solid(FVector(X,-190,280),FVector(58,58,560));}
   Box(TPlaster,FVector(0,-120,606),FVector(760,250,58),FColor(190,184,170));
   Quad(TPlaster,FVector(-380,-245,635),FVector(380,-245,635),FVector(0,-245,800),FVector(0,-245,800),FColor(190,184,170));
   Quad(TShingle,FVector(-400,-255,632),FVector(0,-255,806),FVector(0,60,806),FVector(-400,60,632),Roof);Quad(TShingle,FVector(0,-255,806),FVector(400,-255,632),FVector(400,60,632),FVector(0,60,806),Roof);
   Words(FVector(0,-247,604),TEXT("BLACKRIDGE TOWN HALL"),40,FColor(60,54,46));
   Light(FVector(0,-150,470),FColor(255,168,96),900,2300,.4f);
   for(int k=0;k<2;k++)Trim(TConcrete,FVector(0,-20,k?H-14:330),FVector(W+6,k?56:26,k?28:14),Stone);
  }
  for(int S:{-1,1}){FTurn Side(*this,FVector(S*W*.5,0,0),S>0?90:-90);for(int St=0;St<2;St++)for(int i=0;i<3;i++)Window((i-1)*D/3.4f,190+St*290,96,170,FColor(166,160,146),false);}
  Gable(TBrick,W,D,H,250,34,T,Roof);
  // Clock tower stopped at ten to two.
  const float Base=H+90;
  Box(TBrick,FVector(0,0,Base+190),FVector(330,330,460),T);Box(TConcrete,FVector(0,0,Base+425),FVector(368,368,26),Stone);
  for(int S=0;S<4;S++){
   FTurn Side(*this,FRotator(0,S*90,0).RotateVector(FVector(0,-165,Base+290)),S*90);
   Tube(TLit,FVector(0,0,0),FVector(0,-5,0),104,104,24,FColor(120,84,40));Tube(TMetal,FVector(0,0,0),FVector(0,-9,0),116,110,24,FColor(60,54,44),false);
   for(int k=0;k<12;k++){const float A=k*PI/6;Box(TDark,FVector(FMath::Sin(A)*88,-7,FMath::Cos(A)*88),FVector(5,3,18),FColor(14,12,10),200,FRotator(-FMath::RadiansToDegrees(A),0,0));}
   Box(TDark,FVector(-22,-9,14),FVector(8,3,58),FColor(12,10,10),200,FRotator(58,0,0));Box(TDark,FVector(-33,-10,18),FVector(6,3,84),FColor(12,10,10),200,FRotator(61,0,0));
   Quad(TShingle,FVector(-190,-25,148),FVector(190,-25,148),FVector(0,165,560),FVector(0,165,560),Roof,260);
  }
 }
 void Lot(const FTownLot& L){
  R.Initialize(L.Seed);F=FTransform(FRotator(0,L.Yaw,0),FVector(L.C,0));
  const bool Turned=FMath::RoundToInt(L.Yaw/90)%2!=0;const float W=2*(Turned?L.H.Y:L.H.X),D=2*(Turned?L.H.X:L.H.Y);
  switch(L.Kind){case LShop:Shop(L,W,D);break;case LHouse:House(L,W,D);break;case LMill:Mill(W,D);break;case LChurch:Church(W,D);break;case LHall:Hall(W,D);break;default:Shed();}
  F=FTransform::Identity;
 }

 // ---- public places ----------------------------------------------------------
 void Well(FVector P){
  FTurn T(*this,P,20);
  for(int Ring=0;Ring<3;Ring++)for(int i=0;i<12;i++){
   const float A=(i+Ring*.5f)*PI/6;const FRotator Q(0,FMath::RadiansToDegrees(A),0);
   Box(TConcrete,Q.RotateVector(FVector(112,0,20+Ring*31)),FVector(46,56,29),Shade(FColor(142,138,126),.65f),150,Q);
  }
  Tube(TConcrete,FVector(0,0,98),FVector(0,0,110),142,142,16,FColor(150,144,130),false);
  for(int i=0;i<16;i++){const float A=i*PI/8,B=(i+1)*PI/8;const FVector U(FMath::Cos(A),FMath::Sin(A),0),V(FMath::Cos(B),FMath::Sin(B),0);Quad(TConcrete,U*88+FVector(0,0,110),U*142+FVector(0,0,110),V*142+FVector(0,0,110),V*88+FVector(0,0,110),FColor(150,144,130));}
  Tube(TGlass,FVector(0,0,26),FVector(0,0,30),90,90,16,FColor(6,9,10));
  for(int S:{-1,1})Box(TWood,FVector(S*122,0,170),FVector(18,18,340),FColor(108,82,58),150);
  Tube(TWood,FVector(-140,0,228),FVector(140,0,228),11,11,8,FColor(120,92,64));Tube(TWood,FVector(-26,0,228),FVector(26,0,228),16,16,8,FColor(150,132,100),false);
  Tube(TWood,FVector(0,14,228),FVector(0,14,142),2,2,5,FColor(150,132,100),false);Tube(TWood,FVector(0,14,112),FVector(0,14,142),15,19,9,FColor(104,78,54));
  Tube(TMetal,FVector(140,0,228),FVector(164,0,228),3,3,5,FColor(60,58,54));Tube(TMetal,FVector(164,0,228),FVector(164,0,186),3,3,5,FColor(60,58,54));
  Gable(TWood,270,250,332,92,16,FColor(122,100,74),FColor(120,108,104));
  Solid(FVector(0,0,55),FVector(272,272,110));
 }
 void Stall(FVector P,float Yaw,FColor C){
  FTurn T(*this,P,Yaw);
  Box(TWood,FVector(0,0,82),FVector(300,120,8),FColor(134,106,76),160);Box(TWood,FVector(0,-54,42),FVector(296,6,74),FColor(116,92,66),160);
  for(int A:{-1,1})for(int B:{-1,1})Box(TWood,FVector(A*146,B*82,B<0?116:134),FVector(9,9,B<0?232:268),FColor(98,76,54));
  const int N=8;for(int i=0;i<N;i++){
   const float X0=-166+i*332.f/N,X1=X0+332.f/N;const FColor K=i%2?C:FColor(158,148,128);
   Quad(TPlaster,FVector(X0,-112,226),FVector(X1,-112,226),FVector(X1,96,272),FVector(X0,96,272),K);Quad(TPlaster,FVector(X0,96,270),FVector(X1,96,270),FVector(X1,-112,224),FVector(X0,-112,224),FColor(K.R/2,K.G/2,K.B/2));
   Quad(TPlaster,FVector(X0,-112,202),FVector(X1,-112,202),FVector(X1,-112,226),FVector(X0,-112,226),K);
  }
  for(int i=0;i<4;i++){ // produce trays
   Box(TWood,FVector(-108+i*72,-6,94),FVector(62,84,16),FColor(112,88,60),130);
   const FColor Fruit=Shade(i%3==0?FColor(120,40,26):i%3==1?FColor(126,96,34):FColor(58,78,36));
   for(int k=0;k<6;k++)Box(TPlaster,FVector(-124+i*72+(k%3)*16,-26+(k/3)*34,106),FVector(13,20,12),Fruit,100,FRotator(0,R.FRandRange(0,80),0),16);
  }
  Solid(FVector(0,0,50),FVector(300,124,100));
  if(R.FRand()<.5f)Crate(FVector(R.FRandRange(-90,90),132,0),58,R.FRandRange(-20,20));
 }
 void Graves(){
  for(int Row=0;Row<8;Row++)for(int i=0;i<4;i++){
   const FVector P(-7980+i*330+R.FRandRange(-22,22),1060+Row*350+R.FRandRange(-20,20),0);
   if(R.FRand()<.12f)continue;
   FTurn T(*this,P,R.FRandRange(-9,9));
   const FColor S=Shade(FColor(142,144,138),.6f);const float H=R.FRandRange(70,112);const FRotator Lean(0,0,R.FRandRange(-9,9));
   Box(TYard,FVector(0,-104,5),FVector(92,176,12),FColor(150,142,130),200,FRotator::ZeroRotator,16);
   if(R.FRand()<.25f){Box(TConcrete,FVector(0,0,H*.6f),FVector(17,15,H*1.2f),S,150,Lean,16);Box(TConcrete,FVector(0,0,H*.85f),FVector(66,15,16),S,150,Lean);}
   else{Box(TConcrete,FVector(0,0,H*.42f),FVector(68,17,H*.84f),S,150,Lean,16);Box(TConcrete,FVector(0,0,H*.88f),FVector(48,17,H*.14f),S,150,Lean);}
   Solid(FVector(0,0,H*.5f),FVector(70,22,H));
  }
  // A mausoleum at the back of the plot.
  FTurn T(*this,FVector(-7000,3920,0),0);
  Block(TConcrete,380,420,300,FColor(146,146,138));Gable(TConcrete,380,420,300,110,26,FColor(146,146,138),FColor(110,112,110));
  FTurn Front(*this,FVector(0,-210,0),0);Box(TDark,FVector(0,-2,112),FVector(120,5,224),FColor(8,8,9),200,FRotator::ZeroRotator,8);for(int i=0;i<6;i++)Trim(TMetal,FVector(-50+i*20,-8,112),FVector(4,4,222),FColor(48,52,50));
  for(int S:{-1,1})Tube(TConcrete,FVector(S*120,-34,0),FVector(S*120,-34,290),22,18,10,FColor(156,154,146),false);
 }
 void WaterTower(FVector P){
  FTurn T(*this,P,12);const FColor Rust(120,92,74);
  for(int A:{-1,1})for(int B:{-1,1}){Tube(TMetal,FVector(A*190,B*190,0),FVector(A*130,B*130,900),14,11,8,Rust,false);Solid(FVector(A*184,B*184,120),FVector(34,34,240));}
  for(int k=1;k<4;k++){const float Z=k*225,Q=190-60*Z/900;for(int S:{-1,1}){Tube(TMetal,FVector(-Q,S*Q,Z),FVector(Q,S*Q,Z),5,5,6,Rust,false);Tube(TMetal,FVector(S*Q,-Q,Z),FVector(S*Q,Q,Z),5,5,6,Rust,false);const float N=190-60*(Z-225)/900;Tube(TMetal,FVector(-N,S*N,Z-225),FVector(Q,S*Q,Z),3,3,5,Rust,false);Tube(TMetal,FVector(S*N,N,Z-225),FVector(S*Q,-Q,Z),3,3,5,Rust,false);}}
  Tube(TMetal,FVector(0,0,890),FVector(0,0,912),250,250,18,FColor(82,70,60));Tube(TWood,FVector(0,0,912),FVector(0,0,1310),215,215,18,FColor(146,124,100),false,240);
  for(float Z:{960.f,1100.f,1250.f})Tube(TMetal,FVector(0,0,Z),FVector(0,0,Z+9),218,218,18,FColor(60,54,48),false);Tube(TShingle,FVector(0,0,1310),FVector(0,0,1480),238,2,18,FColor(110,104,104),false);
  Tube(TMetal,FVector(0,0,890),FVector(0,0,0),16,16,8,Rust,false);Solid(FVector(0,0,200),FVector(34,34,400));
  Words(FVector(0,-222,1160),TEXT("BLACKRIDGE"),78,FColor(208,196,170));
 }
 void Ground(FTownRect A,int M,float Z,FColor C,float Tile){
  // Tessellated by cell so each patch belongs to the right cull batch.
  for(double X=A.X0;X<A.X1;X+=2000)for(double Y=A.Y0;Y<A.Y1;Y+=2000){const double U=FMath::Min(X+2000,A.X1),V=FMath::Min(Y+2000,A.Y1);Quad(M,FVector(X,Y,Z),FVector(U,Y,Z),FVector(U,V,Z),FVector(X,V,Z),C,Tile);}
 }
 void Streets(){
  const FColor Road(150,150,152),Walk(150,148,142);
  auto Clip=[&](FTownRect A,int M,float Z,FColor C,float Tile){ // keep paving out of the woodland
   const FTownRect Woods{-TownWoods,-TownWoods,TownWoods,TownWoods};
   if(!A.Hits(Woods)){Ground(A,M,Z,C,Tile);return;}
   if(A.W()>A.D()){Ground({A.X0,A.Y0,-TownWoods,A.Y1},M,Z,C,Tile);Ground({TownWoods,A.Y0,A.X1,A.Y1},M,Z,C,Tile);}
   else{Ground({A.X0,A.Y0,A.X1,-TownWoods},M,Z,C,Tile);Ground({A.X0,TownWoods,A.X1,A.Y1},M,Z,C,Tile);}
  };
  for(const auto& B:TownPlan().Blocks)Ground(B,TYard,.6f,FColor(190,190,184),420);
  for(int Axis:{0,1})for(int k=0;k<7;k++){
   const double Road0=Axis?TownX[k]:TownY[k],Half=TownSetback(Road0),Kerb=Half-230;
   auto Strip=[&](double A,double B){return Axis?FTownRect{A,-11965,B,11965}:FTownRect{-11965,A,11965,B};};
   Clip(Strip(Road0-Half,Road0-Kerb),TCobble,1.2f+Axis*.4f,Walk,340);Clip(Strip(Road0+Kerb,Road0+Half),TCobble,1.2f+Axis*.4f,Walk,340);
   Clip(Strip(Road0-Kerb,Road0+Kerb),TAsphalt,2.2f+Axis*.4f,Road,600);
  }
  // Worn centre lines on the highway.
  for(int Axis:{0,1})for(double At=-11700;At<11700;At+=620){if(FMath::Abs(At)<TownWoods+300)continue;const FVector P=Axis?FVector(-400,At,3.4):FVector(At,-400,3.4);const double A=Axis?8:140,B=Axis?140:8;Quad(TPlaster,P+FVector(-A,-B,0),P+FVector(A,-B,0),P+FVector(A,B,0),P+FVector(-A,B,0),FColor(118,112,92));}
  auto Busy=[&](double Along,const double (&Cross)[7],double Pad){for(double C:Cross)if(FMath::Abs(Along-C)<TownSetback(C)+Pad)return true;return false;};
  auto Reserved=[&](double X,double Y){for(const auto& S:TownStations)if(S.Has(X,Y,120))return true;return false;};
  R.Initialize(7177);
  for(int Axis:{0,1})for(int k=0;k<7;k++){
   const double Road0=Axis?TownX[k]:TownY[k],Kerb=TownSetback(Road0)-150;int Step=k;
   for(double At=-11300;At<11300;At+=940,Step++){
    if(Busy(At,Axis?TownY:TownX,60)||(FMath::Abs(Road0)<TownWoods&&FMath::Abs(At)<TownWoods+200))continue;
    const int S=Step%2?1:-1;const double Edge=Road0+S*Kerb;
    const FVector P=Axis?FVector(Edge,At,0):FVector(At,Edge,0);
    if(!Reserved(P.X,P.Y))Lamp(P,Axis?(S>0?-90:90):(S>0?0:180),R.FRand()<.62f);
    // Kerbside life on the other pavement.
    const double Other=Road0-S*(Kerb-46);const FVector Q=Axis?FVector(Other,At+R.FRandRange(-240,240),0):FVector(At+R.FRandRange(-240,240),Other,0);
    const float Roll=R.FRand(),Yaw=Axis?90:0;
    if(Reserved(Q.X,Q.Y))continue;
    if(Roll<.26f)Clutter(Q,Yaw);
    else if(Roll<.36f)Bench(Q,Yaw+(S>0?180:0)*(Axis?1:1));
    else if(Roll<.44f){Tube(TMetal,Q,Q+FVector(0,0,52),14,12,8,FColor(112,34,26));Tube(TMetal,Q+FVector(0,0,52),Q+FVector(0,0,68),14,4,8,FColor(112,34,26));Solid(Q+FVector(0,0,34),FVector(28,28,68));}
    else if(Roll<.60f){const double Lane=Road0-S*(TownSetback(Road0)-345);Car(Axis?FVector(Lane,At,0):FVector(At,Lane,0),Yaw+R.FRandRange(-5,5)+(R.FRand()<.5f?180:0),R.FRand()<.2f);}
   }
  }
  // Pile-ups along the highway and military blockades where it leaves the county.
  for(FVector P:{FVector(-900,-6100,28),FVector(-60,-9500,115),FVector(-1000,7100,-34),FVector(100,9900,70),FVector(-6900,-800,152),FVector(-9800,30,-20),FVector(6200,-60,204),FVector(9400,-900,35),FVector(-300,-7000,95),FVector(9700,-40,160)})Car(FVector(P.X,P.Y,0),P.Z,true);
  for(int S=0;S<4;S++){
   FTurn T(*this,FRotator(0,S*90,0).RotateVector(FVector(0,11760,0))+(S%2?FVector(0,-400,0):FVector(-400,0,0)),S*90);
   for(int i=-5;i<=5;i++){const float X=i*205;const FVector V[8]={{X-98,-34,0},{X+98,-34,0},{X-98,34,0},{X+98,34,0},{X-98,-11,104},{X+98,-11,104},{X-98,11,104},{X+98,11,104}};Hexa(TConcrete,V,Shade(FColor(150,146,136)),300,16);Solid(FVector(X,0,52),FVector(200,60,104));}
   Car(FVector(-560,-240,0),14,true);Car(FVector(520,-300,0),-68,true);
   Box(TMetal,FVector(0,-30,196),FVector(560,8,120),FColor(150,142,120));for(int E:{-1,1})Box(TMetal,FVector(E*230,-20,110),FVector(12,12,220),FColor(70,70,66));
   Words(FVector(0,-37,214),TEXT("ROAD CLOSED"),50,FColor(150,30,20));Words(FVector(0,-37,166),TEXT("QUARANTINE COUNTY LINE"),26,FColor(40,36,30));
   Light(FVector(0,-150,330),FColor(255,60,34),1000,2600,1.1f);
  }
  // Telephone line down two streets.
  for(double X:{-8330.,8560.}){
   FVector Last;bool Has=false;
   for(double Y=-11200;Y<=11200;Y+=1400){
    if(Busy(Y,TownY,20)){continue;}
    const FVector P(X,Y,0);Tube(TWood,P,P+FVector(0,0,760),14,10,8,FColor(112,92,72),false);Box(TWood,P+FVector(0,0,700),FVector(190,12,12),FColor(98,80,62));Solid(P+FVector(0,0,300),FVector(28,28,600));
    if(Has)for(int W:{-1,0,1})for(int s=0;s<6;s++){auto At=[&](float U){return FMath::Lerp(Last,P,U)+FVector(W*84,0,712-4*150*U*(1-U));};Tube(TDark,At(s/6.f),At((s+1)/6.f),1.4f,1.4f,3,FColor(10,10,10),false);}
    Last=P;Has=true;
   }
  }
 }
 void Places(){
  R.Initialize(4242);
  // Founders Square.
  Ground({1330,5200,3620,6820},TCobble,2.9f,FColor(178,172,160),340);
  Well(FVector(2475,5950,0));
  for(int S:{-1,1}){
   Lamp(FVector(2475+S*620,5480,0),S>0?90:-90,true);Lamp(FVector(2475+S*620,6480,0),S>0?90:-90,true);
   Bench(FVector(2475+S*380,5950,0),S>0?-90:90);Bench(FVector(2475+S*300,6420,0),180);
   Fence(FVector(2475+S*640,5250,0),FVector(2475+S*1080,5250,0),true);
   Barrel(FVector(2475+S*980,6700,0));Clutter(FVector(2475+S*990,5700,0),90);
  }
  {FTurn T(*this,FVector(2475,5290,0),0);for(int S:{-1,1})Box(TWood,FVector(S*250,0,170),FVector(20,20,340),FColor(90,72,54));Box(TWood,FVector(0,0,318),FVector(560,12,58),FColor(72,60,48));Words(FVector(0,-8,318),TEXT("FOUNDERS SQUARE"),42,FColor(214,194,150));Words(FVector(0,8,318),TEXT("FOUNDERS SQUARE"),42,FColor(214,194,150),180);for(int S:{-1,1})Solid(FVector(S*250,0,170),FVector(24,24,340));}
  // Market.
  Ground(TownMarket,TCobble,2.9f,FColor(168,160,146),340);
  static const FColor Cloth[]={FColor(118,38,30),FColor(38,72,66),FColor(116,84,36),FColor(48,52,84)};
  for(int Row=0;Row<5;Row++)for(int i=0;i<4;i++){
   if(Row==2&&(i==1||i==2))continue;
   Stall(FVector(-3990+i*470,-7440+Row*500+(i%2)*26,0),Row%2?180:0,Cloth[(Row*3+i)%4]);
  }
  {FTurn T(*this,FVector(-3285,-6440,0),0); // open market hall
   for(int A:{-1,1})for(int B:{-1,0,1}){Box(TWood,FVector(B*350,A*150,175),FVector(24,24,350),FColor(104,80,56),160);Solid(FVector(B*350,A*150,175),FVector(28,28,350));}
   Gable(TWood,760,360,350,150,40,FColor(122,96,70),FColor(112,100,98));Light(FVector(0,0,300),FColor(255,170,96),1100,3000,.5f);
   Words(FVector(0,-184,380),TEXT("BLACKRIDGE MARKET"),44,FColor(216,196,152));Words(FVector(0,184,380),TEXT("BLACKRIDGE MARKET"),44,FColor(216,196,152),180);
   Crate(FVector(-60,-10,0),84,12);Crate(FVector(36,14,0),70,-9);Barrel(FVector(118,-20,0));}
  for(FVector P:{FVector(-4120,-7560,0),FVector(-2300,-5330,0),FVector(-4120,-5330,0),FVector(-2300,-7560,0)})Lamp(P,P.X<-3200?-90:90,true);
  // Churchyard.
  Graves();
  for(int S:{-1,1}){Fence(FVector(-6700+S*1500,760,0),FVector(-6700+S*1500,4190,0),true,true);}
  Fence(FVector(-8200,760,0),FVector(-6520,760,0),true,true);Fence(FVector(-5580,760,0),FVector(-5200,760,0),true);Fence(FVector(-8200,4190,0),FVector(-5200,4190,0),true,true);
  Quad(TCobble,FVector(-6150,750,2.5),FVector(-5950,750,2.5),FVector(-5950,1700,2.5),FVector(-6150,1700,2.5),FColor(170,166,158),300);
  Lamp(FVector(-6240,1200,0),-90,true);Lamp(FVector(-6600,3700,0),180,true);
  // Mill yard.
  WaterTower(FVector(5700,-3750,0));
  for(int i=0;i<3;i++){const FVector P(6350+i*330,-3950,0);Tube(TMetal,P,P+FVector(0,0,620),130,130,16,FColor(140,138,130),false);Tube(TMetal,P+FVector(0,0,620),P+FVector(0,0,740),138,14,16,FColor(112,104,96));Solid(P+FVector(0,0,310),FVector(230,230,620));}
  for(int i=0;i<4;i++){ // stacked logs
   const FVector P(6250+i*360,-3240,0);for(int k=0;k<6;k++){const float X=(k<3?k-1:k<5?k-3.5f:0)*52,Z=26+(k<3?0:k<5?45:90);Tube(TWood,P+FVector(X,-170,Z),P+FVector(X,170,Z),26,24,9,Shade(FColor(132,104,76)));}
   Solid(P+FVector(0,0,60),FVector(160,344,120));
  }
  Lamp(FVector(5400,-3000,0),-90,true);Lamp(FVector(7560,-3500,0),90,true);
  for(FVector P:{FVector(5320,-2700,90),FVector(7600,-3000,90),FVector(5290,-1820,90)})Clutter(FVector(P.X,P.Y,0),P.Z);
 }
 void Finish(){
  static const TCHAR* Paths[TOWN_SURFACES]={TEXT("Town/M_Brick.M_Brick"),TEXT("Town/M_Plaster.M_Plaster"),TEXT("Town/M_Siding.M_Siding"),TEXT("Town/M_Shingle.M_Shingle"),TEXT("Town/M_Cobble.M_Cobble"),TEXT("Town/M_Yard.M_Yard"),TEXT("Render/M_Concrete.M_Concrete"),TEXT("NextIteration/M_weathered_planks.M_weathered_planks"),TEXT("Render/M_Metal.M_Metal"),TEXT("Blackwood/M_Asphalt.M_Asphalt"),TEXT("Town/M_Glass.M_Glass"),TEXT("Town/M_Lit.M_Lit"),TEXT("M_Base.M_Base")};
  static const int Layers[TOWN_SURFACES]={8,8,8,8,12,12,8,11,6,12,6,2,0};
  UMaterialInterface* Materials[TOWN_SURFACES];
  for(int i=0;i<TOWN_SURFACES;i++)Materials[i]=LoadObject<UMaterialInterface>(nullptr,*(FString(TEXT("/Game/Night/"))+Paths[i]),nullptr,LOAD_NoWarn);
  for(auto& Pair:Batches){const int M=Pair.Key/64;Pair.Value.Draw(Root,Layers[M],FVector::ZeroVector,0,false,Materials[M]);}
 }
};

// Walkability of the finished town. Distances are measured from a goal outwards, so
// any number of infected chasing the same survivor share one search.
struct FTownNav {
 static constexpr int N=320;
 static constexpr double Size=75;
 static constexpr uint16 Far=MAX_uint16;
 struct FRoute{TArray<uint16> Cost;int32 Goal=-1;double Time=-100;};
 TArray<uint8> Shut;
 TMap<TWeakObjectPtr<const AActor>,FRoute> Routes;
 static int Axis(double V){return FMath::Clamp(int(FMath::FloorToInt((V+12000)/Size)),0,N-1);}
 static int Cell(const FVector& P){return Axis(P.Y)*N+Axis(P.X);}
 static FVector2D Centre(int C){return FVector2D((C%N+.5)*Size-12000,(C/N+.5)*Size-12000);}
 void Build(AActor* Owner){
  Shut.Init(0,N*N);
  TArray<UBoxComponent*> Boxes;Owner->GetComponents(Boxes);
  for(auto B:Boxes){
   if(B->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block)continue;
   const FVector P=B->GetComponentLocation(),H=B->GetUnscaledBoxExtent()+FVector(38,38,0);
   if(P.Z+H.Z<34||P.Z-H.Z>165)continue; // floors, kerbs and anything overhead
   const FVector X=B->GetForwardVector(),Y=B->GetRightVector();
   const double Rx=FMath::Abs(X.X)*H.X+FMath::Abs(Y.X)*H.Y,Ry=FMath::Abs(X.Y)*H.X+FMath::Abs(Y.Y)*H.Y;
   for(int j=Axis(P.Y-Ry);j<=Axis(P.Y+Ry);j++)for(int i=Axis(P.X-Rx);i<=Axis(P.X+Rx);i++){
    const FVector2D C=Centre(j*N+i);const FVector D(C.X-P.X,C.Y-P.Y,0);
    if(FMath::Abs(D|X)<H.X&&FMath::Abs(D|Y)<H.Y)Shut[j*N+i]=1;
   }
  }
 }
 int Open(int C) const{
  if(!Shut[C])return C;
  for(int Ring=1;Ring<4;Ring++)for(int j=-Ring;j<=Ring;j++)for(int i=-Ring;i<=Ring;i++){
   const int X=C%N+i,Y=C/N+j;if(FMath::Max(FMath::Abs(i),FMath::Abs(j))==Ring&&X>=0&&Y>=0&&X<N&&Y<N&&!Shut[Y*N+X])return Y*N+X;}
  return -1;
 }
 void Search(int Goal,TArray<uint16>& Cost) const{
  Cost.Init(Far,N*N);if(Goal<0)return;
  TArray<int32> Bucket[16];Bucket[0].Add(Goal);Cost[Goal]=0;int Waiting=1;
  for(int D=0;Waiting>0&&D<60000;D++){
   auto Now=MoveTemp(Bucket[D&15]);Bucket[D&15].Reset();Waiting-=Now.Num();
   for(int C:Now){
    if(Cost[C]!=D)continue;const int X=C%N,Y=C/N;
    for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
     if(!i&&!j)continue;const int A=X+i,B=Y+j;if(A<0||B<0||A>=N||B>=N)continue;const int Q=B*N+A;
     if(Shut[Q]||(i&&j&&(Shut[Y*N+A]||Shut[B*N+X])))continue;
     const int K=D+(i&&j?7:5);if(K<Cost[Q]){Cost[Q]=K;Bucket[K&15].Add(Q);Waiting++;}
    }
   }
  }
 }
 const TArray<uint16>& Route(const AActor* Goal,const FVector& Point,double Time){
  FRoute& Q=Routes.FindOrAdd(Goal);const int C=Open(Cell(Point));
  if(Q.Cost.IsEmpty()||(C>=0&&C!=Q.Goal&&Time-Q.Time>.3)){Q.Goal=C;Q.Time=Time;Search(C,Q.Cost);}
  return Q.Cost;
 }
 bool Sight(FVector2D A,FVector2D B) const{
  const int Steps=FMath::CeilToInt(FVector2D::Distance(A,B)/36);
  for(int i=1;i<=Steps;i++){const FVector2D P=FMath::Lerp(A,B,double(i)/Steps);if(Shut[Cell(FVector(P,0))])return false;}
  return true;
 }
 // Next point to walk towards; false when no route is known.
 bool Next(const TArray<uint16>& Cost,const FVector& From,FVector& Out) const{
  int C=Open(Cell(From));if(C<0||Cost[C]==Far)return false;
  const FVector2D Start(From.X,From.Y);FVector2D Best=Centre(C);
  for(int Step=0;Step<11;Step++){
   int Pick=C;const int X=C%N,Y=C/N;
   for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){const int A=X+i,B=Y+j;if(A<0||B<0||A>=N||B>=N)continue;const int Q=B*N+A;if(Cost[Q]<Cost[Pick]&&!(i&&j&&(Shut[Y*N+A]||Shut[B*N+X])))Pick=Q;}
   if(Pick==C)break;C=Pick;
   if(Step>0&&!Sight(Start,Centre(C)))break;
   Best=Centre(C);
  }
  Out=FVector(Best,From.Z);return true;
 }
};

static void BuildTown(AField* Field){
 const double Start=FPlatformTime::Seconds();
 FTownBuilder B;B.Root=Field->GetRootComponent();
 TownRooms.Reset();B.Streets();B.Places();
 for(const auto& L:TownPlan().Lots)B.Lot(L);
 for(const auto& T:TownPlan().Trees)if(FMath::Max(FMath::Abs(T.X),FMath::Abs(T.Y))<12000)B.Solid(FVector(T.X,T.Y,180),FVector(46,46,360));
 B.Finish();
 Field->TownNav=MakeShared<FTownNav>();Field->TownNav->Build(Field);
 // Report how much of the county is street or yard and whether every open cell can be reached.
 TArray<uint16> Cost;Field->TownNav->Search(Field->TownNav->Open(FTownNav::Cell(FVector(-800,0,0))),Cost);
 int Open=0,Cut=0;for(int i=0;i<Cost.Num();i++)if(!Field->TownNav->Shut[i]){Open++;Cut+=Cost[i]==FTownNav::Far;}
 int Kinds[6]={};for(const auto& L:TownPlan().Lots)Kinds[L.Kind]++;
 UE_LOG(LogTemp,Display,TEXT("BLACKRIDGE town: %d shops, %d homes, %d sheds, %d open interiors, %d lights, %d colliders, %d vertices, %.2fs; walkable %.1f%%, unreachable %d of %d cells"),
  Kinds[LShop],Kinds[LHouse],Kinds[LShed],B.Interiors,B.LightCount,B.Colliders,B.Vertices,FPlatformTime::Seconds()-Start,100.f*Open/Cost.Num(),Cut,Open);
}
