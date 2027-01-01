// Rockledge: a planned town that fills the whole 240 m county.
//
// TownPlan() lays out streets, blocks and lots from fixed seeds, so the server and
// every client build the same town. FTownBuilder turns each lot into geometry and
// collision. FTownNav rasterises that collision into a grid and gives the infected
// real routes through streets, alleys and open doors.
//
// Lot space: X runs along the facade, the front faces -Y, Z is up. Units are cm.

enum ELot{LShop,LHouse,LMill,LChurch,LHall,LShed,LHospital};

struct FTownLot {
 FVector2D C,H;      // centre and world-space half extents
 float Yaw=0;
 int32 Kind=LShop,Seed=0;
 bool OpenLeft=true,OpenRight=true,Shallow=false;
 bool Enter=false;                        // rooms inside, or a solid block
 int32 Trade=0,Title=0;                   // line of business, or the way a home is laid out; how many share it
 int32 Levels=2,Hand=1,Left=0,Right=0;    // Left, Right: level+1 of a hole knocked through to the neighbour
};
struct FTownPlan {
 TArray<FTownLot> Lots;
 TArray<FTownRect> Blocks;
 TArray<FVector> Trees;
 TArray<TPair<FVector,FVector>> Bridges;   // planks between neighbouring roofs
};

static constexpr double TownX[]={-10900,-8700,-4700,-400,4700,8200,10900};
static constexpr double TownY[]={-10900,-8200,-4700,-400,4700,8200,10900};
static constexpr double TownWoods=4200;      // the old woodland and generator stay inside this square
static double TownSetback(double Road){return Road==-400?1150:500;}
// Existing gas stations with their forecourts.
static const FTownRect TownStations[]={{5850,5200,7560,6780},{-8250,5200,-6550,6780},{5650,-7700,7200,-5840},{-8345,-7700,-6800,-5840}};
static const FTownRect TownSquare{750,5200,4200,7700},TownMarket{-4200,-7700,-1550,-5200},TownChurch{-8200,750,-5200,4200},TownMill{5200,-4200,7700,-1550},TownHospital{-8200,-4200,-5200,-1550};
// The two shops far out, each on a plot where homes used to stand.
static const FTownRect TownArmory{1575,8650,3375,10450},TownClinic{-3775,-10450,-1975,-8650};

// Each part of town has its own light, its own trades and its own landmark.
enum EQuarter{QHomes,QSquare,QMarket,QChurch,QMill,QHospital};
static const FVector2D QuarterMid[]={{0,0},{2475,6450},{-2875,-6450},{-6700,2475},{6450,-2875},{-6700,-2875}};
static int Quarter(double X,double Y){int Best=QHomes;double Near=3400;for(int i=1;i<6;i++){const double D=FVector2D::Distance(QuarterMid[i],FVector2D(X,Y));if(D<Near){Near=D;Best=i;}}return Best;}
static FColor QuarterGlow(double X,double Y){static const FColor C[]={FColor(255,184,122),FColor(255,170,86),FColor(255,140,58),FColor(196,190,255),FColor(255,118,34),FColor(186,226,255)};return C[Quarter(X,Y)];}
static constexpr int Trades=24;
static bool TradeSuits(int Zone,int Trade){static const uint32 Fits[]={0x40449,0x51044u|1u<<22|1u<<20|1u<<5,1u<<2|1u<<3|1u<<0|1u<<15|1u<<10,1u<<13|1u<<9|1u<<20|1u<<12,1u<<4|1u<<23|1u<<14|1u<<11,1u<<1|1u<<21|1u<<13|1u<<16};return ((Fits[Zone]>>Trade)&1)!=0;}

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
  if((i==3&&j==4)||(i==2&&j==1)||(i==1&&j==3)||(i==4&&j==2)||(i==1&&j==2))continue; // landmarks below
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
 Landmark(FVector2D(-6700,-2480),FVector2D(1100,520),0,LHospital);
 for(const FTownRect& A:{TownSquare,TownMarket,TownChurch,TownMill,TownHospital})Plan.Blocks.Add(A);
 for(FVector2D P:{FVector2D(-8090,880),FVector2D(-7900,3900),FVector2D(-5420,3950),FVector2D(-7480,3950),FVector2D(1750,5500),FVector2D(3200,5500),FVector2D(1650,6550),FVector2D(3300,6550)})Plan.Trees.Add(FVector(P.X,P.Y,860));
 // Treeline past the blockades.
 for(int Side=0;Side<4;Side++)for(int k=0;k<9;k++){
  const double Along=-1700+k*325+R.FRandRange(-90,90),Out=(Side<2?1:-1)*(12200+R.FRandRange(0,420));
  Plan.Trees.Add(Side%2?FVector(Along,Out,R.FRandRange(800,1200)):FVector(Out,Along,R.FRandRange(800,1200)));
 }
 // Decide what can be entered, then join neighbours through party walls and over the rooftops.
 for(auto& L:Plan.Lots){
  const bool Turned=FMath::RoundToInt(L.Yaw/90)%2!=0,Edge=FMath::Max(FMath::Abs(L.C.X),FMath::Abs(L.C.Y))>11400;const double W=2*(Turned?L.H.Y:L.H.X),D=2*(Turned?L.H.X:L.H.Y);
  L.Hand=R.FRand()<.5f?-1:1;L.Levels=L.Kind==LHouse?(R.FRand()<.66f?2:1):R.FRand()<(L.Shallow?.5f:.38f)?3:2;const float Odds=R.FRand();
  if(L.Kind==LShop||L.Kind==LHouse){ // the trade whose nearest rival is farthest away
   const int Count=L.Kind==LShop?Trades:8;const int Zone=Quarter(L.C.X,L.C.Y);double Top=-1e9;int Same[Trades]={};double Near[Trades];for(double& N:Near)N=9000;
   for(const auto& O:Plan.Lots){if(&O==&L)break;if(O.Kind!=L.Kind)continue;Same[O.Trade]++;Near[O.Trade]=FMath::Min(Near[O.Trade],FVector2D::Distance(O.C,L.C));}
   for(int t=0;t<Count;t++){const double Score=Near[t]-Same[t]*170+(L.Kind==LShop&&TradeSuits(Zone,t)?1300:0)+double((uint32(L.Seed)>>(t%20))&511);if(Score>Top){Top=Score;L.Trade=t;}}L.Title=Same[L.Trade];
  }
  L.Enter=!Edge&&(L.Kind==LHouse?W>=560&&D>=600&&Odds<.60f:L.Kind==LShop?W>=560&&D>=430&&Odds<.74f:L.Kind!=LShed);
 }
 for(int i=0;i+1<Plan.Lots.Num();i++){
  auto& A=Plan.Lots[i];auto& B=Plan.Lots[i+1];if(!A.Enter||!B.Enter||A.Kind!=LShop||B.Kind!=LShop||A.Yaw!=B.Yaw)continue;
  const int Side=FMath::RoundToInt(A.Yaw/90);const bool Along=Side%2==0;if(FMath::Abs(Along?A.C.Y-B.C.Y:A.C.X-B.C.X)>5)continue;
  const double Gap=Along?B.C.X-B.H.X-A.C.X-A.H.X:B.C.Y-B.H.Y-A.C.Y-A.H.Y;if(Gap<-5||Gap>340)continue;
  if(Gap<20){const int K=1+R.RandRange(0,1);(Side<2?A.Right:A.Left)=K;(Side<2?B.Left:B.Right)=K;}
  else if(A.Levels==B.Levels){const double Z=A.Levels*300+52,Off=R.FRandRange(-.12f,.12f)*(Along?A.H.Y:A.H.X);
   if(Along)Plan.Bridges.Emplace(FVector(A.C.X+A.H.X-70,A.C.Y+Off,Z),FVector(B.C.X-B.H.X+70,A.C.Y+Off,Z));else Plan.Bridges.Emplace(FVector(A.C.X+Off,A.C.Y+A.H.Y-70,Z),FVector(A.C.X+Off,B.C.Y-B.H.Y+70,Z));}
 }
 // Cleared last, so the rest of the town stays exactly as it was.
 for(const auto& A:{TownArmory,TownClinic}){Plan.Lots.RemoveAll([&](const FTownLot& L){return A.Hits({L.C.X-L.H.X,L.C.Y-L.H.Y,L.C.X+L.H.X,L.C.Y+L.H.Y});});Plan.Trees.RemoveAll([&](const FVector& T){return A.Has(T.X,T.Y,60);});}
 return Plan;
}
static const FTownPlan& TownPlan(){static const FTownPlan Plan=MakeTownPlan();return Plan;}
static const TArray<FVector>& TownTrees(){return TownPlan().Trees;}
static bool TownInWoods(double X,double Y){return FMath::Max(FMath::Abs(X),FMath::Abs(Y))<TownWoods;}
// Clearings in the woodland where people held out for a while.
static const FTownRect TownCamps[]={{-3300,-700,-2350,500},{1500,-1100,2500,-420},{2500,1200,3350,2100},{-1700,2300,-700,3250},{300,-3400,1300,-2600}};
static bool TownPine(const FVector& P){
 if(!TownInWoods(P.X,P.Y))return false;
 for(const auto& C:TownCamps)if(C.Has(P.X,P.Y,60))return false;
 if(StopRockledgeGrounds.Has(P.X,P.Y,60))return false;
 for(const auto& L:TownPlan().Lots)if(FMath::Abs(P.X-L.C.X)<L.H.X+190&&FMath::Abs(P.Y-L.C.Y)<L.H.Y+190)return false;
 return true;
}
static bool TownRoad(double X,double Y){
 if(TownInWoods(X,Y))return false;
 for(double Road:TownX)if(FMath::Abs(X-Road)<TownSetback(Road))return true;
 for(double Road:TownY)if(FMath::Abs(Y-Road)<TownSetback(Road))return true;
 return TownSquare.Has(X,Y)||TownMarket.Has(X,Y);
}

struct FTownBuilder:FRockledgeStop {
 static constexpr double Sewer=320; // floor of the drains and of every cellar joined to them
 static const TCHAR* Family(int I){static const TCHAR* N[]={TEXT("HOLLIS"),TEXT("PIKE"),TEXT("ASHDOWN"),TEXT("MERCER"),TEXT("VANCE"),TEXT("TULLY"),TEXT("GRADY"),TEXT("OSWALD"),TEXT("BECK"),TEXT("LARKIN"),TEXT("MOSS"),TEXT("HARGROVE"),TEXT("DUNNE"),TEXT("CALLOWAY"),TEXT("REED"),TEXT("STROUD"),TEXT("KESSLER"),TEXT("WHITLOCK"),TEXT("NASH"),TEXT("ORR"),TEXT("PRUITT"),TEXT("SAYER"),TEXT("TATE"),TEXT("WYNN"),TEXT("ABBOTT"),TEXT("COLE"),TEXT("FENN"),TEXT("GARNER"),TEXT("IVES")};return N[I%29];}
 static FString ShopName(const FTownLot& L){
  static const TCHAR* First[Trades][3]={{TEXT("GENERAL STORE"),TEXT("CORNER PROVISIONS"),TEXT("RIDGE GROCERY")},{TEXT("PHARMACY"),TEXT("COUNTY DRUG"),TEXT("APOTHECARY")},{TEXT("BAKERY"),TEXT("MORNING BREAD"),TEXT("THE OVEN DOOR")},{TEXT("BUTCHER"),TEXT("PRIME CUTS"),TEXT("SMOKEHOUSE")},{TEXT("HARDWARE"),TEXT("NAIL & TIMBER"),TEXT("RIDGE TOOLS")},{TEXT("ROCKLEDGE INN"),TEXT("THE PINES HOTEL"),TEXT("TRAVELLERS REST")},{TEXT("POST OFFICE"),TEXT("PARCEL DEPOT"),TEXT("TELEGRAPH OFFICE")},{TEXT("BARBER"),TEXT("SHARP & SHAVE"),TEXT("THE GOOD CUT")},{TEXT("TAILOR"),TEXT("NEEDLE & THREAD"),TEXT("SUNDAY SUITS")},{TEXT("BOOKS"),TEXT("THE LAST PAGE"),TEXT("LENDING LIBRARY")},{TEXT("DINER"),TEXT("THE BLUE PLATE"),TEXT("NIGHT OWL CAFE")},{TEXT("PAWN SHOP"),TEXT("CASH & LOAN"),TEXT("SECOND CHANCE")},
   {TEXT("CLOCKMAKER"),TEXT("TIME & TIDE"),TEXT("WATCH REPAIR")},{TEXT("FUNERAL HOME"),TEXT("CHAPEL OF REST"),TEXT("MONUMENTS")},{TEXT("TAVERN"),TEXT("THE LOGGERS ARMS"),TEXT("THE BLACK STAG")},{TEXT("DRY GOODS"),TEXT("FEED & SEED"),TEXT("THE STOCKROOM")},{TEXT("LAUNDRY"),TEXT("SUDS"),TEXT("WHITE LINEN")},{TEXT("TOYS"),TEXT("THE TIN SOLDIER"),TEXT("DOLL HOSPITAL")},{TEXT("SHERIFF"),TEXT("COUNTY JAIL"),TEXT("DEPUTY OFFICE")},{TEXT("PHOTO STUDIO"),TEXT("PORTRAITS"),TEXT("CAMERA HOUSE")},{TEXT("ANTIQUES"),TEXT("OLD THINGS"),TEXT("THE ATTIC")},{TEXT("DENTIST"),TEXT("PAINLESS DENTAL"),TEXT("EYE CLINIC")},{TEXT("BANK"),TEXT("RIDGE SAVINGS"),TEXT("FARMERS TRUST")},{TEXT("RADIO REPAIR"),TEXT("VALVES & WIRE"),TEXT("TELEVISION")}};
  static const TCHAR* Short[Trades]={TEXT("GROCERY"),TEXT("DRUGS"),TEXT("BREAD"),TEXT("MEATS"),TEXT("TOOLS"),TEXT("ROOMS"),TEXT("PARCELS"),TEXT("BARBERS"),TEXT("TAILORS"),TEXT("BOOKS"),TEXT("CAFE"),TEXT("LOANS"),TEXT("CLOCKS"),TEXT("& SONS UNDERTAKERS"),TEXT("BAR"),TEXT("DRY GOODS"),TEXT("WASH HOUSE"),TEXT("TOYS"),TEXT("SECURITY"),TEXT("PHOTOS"),TEXT("CURIOS"),TEXT("DENTAL"),TEXT("SAVINGS"),TEXT("RADIO")};
  return L.Title<3?FString(First[L.Trade][L.Title]):FString(Family(L.Title*7+L.Trade*5))+(L.Trade==13?TEXT(" "):TEXT("'S "))+Short[L.Trade];
 }
 // ---- building types ---------------------------------------------------------
 void Shop(const FTownLot& L,float W,float D){
  static const int Uses[]={RShop,RWard,RMess,RMess,RWorks,RBed,ROffice,RShop,RWorks,RShop,RMess,RStore,RWorks,RMorgue,RMess,RStore,RBath,RShop,RBunk,ROffice,RStore,RWard,ROffice,RLab};
  static const FColor Bricks[]={FColor(214,200,192),FColor(168,150,146),FColor(196,164,136),FColor(140,134,140),FColor(226,206,176)};
  static const FColor Renders[]={FColor(168,158,138),FColor(134,146,140),FColor(158,126,104),FColor(120,124,134)};
  static const FColor Accents[]={FColor(110,34,30),FColor(34,66,62),FColor(42,50,78),FColor(104,78,36),FColor(56,44,52)};
  static const FColor Papers[]={FColor(142,146,126),FColor(150,128,104),FColor(112,130,132),FColor(148,140,122),FColor(126,104,96)};
  const float Pick=R.FRand();const int Wall=Pick<.58f?TBrick:Pick<.84f?TPlaster:TSiding,Trade=L.Trade;
  const FColor T=Wall==TBrick?Bricks[R.RandRange(0,4)]:Renders[R.RandRange(0,3)],Accent=Accents[R.RandRange(0,4)],Stone(134,128,116);
  FBuild B;B.W=W;B.D=D;B.Levels=L.Levels;B.Hand=L.Hand;B.Closed=!L.Enter;B.Joined[1]=!L.OpenRight;B.Joined[3]=!L.OpenLeft;
  B.S.Out=Wall;B.S.To=T;B.S.In=R.FRand()<.2f?TBrick:TPeel;B.S.Ti=Papers[R.RandRange(0,4)];B.S.Trim=Stone;B.S.Frame=R.FRand()<.5f?Accent:FColor(150,142,126);
  B.Rooms[0]=Uses[Trade];B.Rooms[1]=R.FRand()<.5f?RHome:R.FRand()<.5f?RBed:RCamp;B.Rooms[2]=R.FRand()<.4f?RCamp:RBed;B.FloorM=R.FRand()<.3f?TTile:TWood;if(B.FloorM==TTile)B.FloorT=FColor(120,116,104);
  const bool Steps=HasFlight(B);B.Deep=L.Enter&&Steps&&R.FRand()<.34f?Sewer:0;B.Collapse=L.Enter&&B.Levels==3&&!B.Joined[B.Hand>0?1:3]&&R.FRand()<.6f;
  // The front: a doorway between display windows, some smashed in and easy to step through.
  const float DoorX=W<700||R.FRand()<.5f?0:(R.FRand()<.5f?-1:1)*(W*.5f-150);B.Ways[0][0].Add({DoorX,L.Enter?174.f:130.f,0,226,L.Enter?WayDoor:WayShut});
  for(int e:{-1,1}){const float A=DoorX+e*(L.Enter?112:90),Z=e*(W*.5f-40),Wd=FMath::Abs(Z-A);if((Z-A)*e<110)continue;const float Roll=R.FRand();B.Ways[0][0].Add({(A+Z)*.5f,Wd,Roll<.5f&&L.Enter?40.f:62.f,236,Roll<.5f&&L.Enter&&Wd>150?WayShop:Roll<.78f?WayBoarded:Roll<.86f?WayLit:WayGlass});}
  if(L.Enter){
   const double Ix=W*.5-24,Spare=2*Ix-112-RunOf(FMath::Max(300.f,B.Deep));
   if(!Steps)B.Ways[2][0].Add({float(B.Hand*Ix*.46f),174,0,226,WayDoor});else if(Spare>205)B.Ways[2][0].Add({float(-B.Hand*(Ix-100)),174,0,226,R.FRand()<.3f?WayBreach:WayDoor});
   if(L.OpenRight&&(Spare<=205||R.FRand()<.4f))B.Ways[1][0].Add({-D*.2f,174,0,226,R.FRand()<.5f?WayBreach:WayDoor});if(L.OpenLeft&&(Spare<=205||R.FRand()<.4f))B.Ways[3][0].Add({D*.2f,174,0,226,R.FRand()<.5f?WayBreach:WayDoor});
   if(L.Right)B.Ways[1][L.Right-1].Add({-D*.2f,170,0,218,WayBreach});if(L.Left)B.Ways[3][L.Left-1].Add({D*.2f,170,0,218,WayBreach});
  }
  const bool Escape=L.Enter&&R.FRand()<.55f&&!B.Collapse&&W>=640;const float Ex=(DoorX>1?-1:DoorX<-1?1:L.Hand)*(W*.5f-190);if(Escape)B.Ways[0][1].Add({Ex+70,150,45,238,WayBroken});
  if(Escape)RungsAt=At(FVector(Ex-105,-D*.5,B.Rise+Lift));Structure(B);RungsAt=FVector(1e7);
  const float H=B.Levels*300+Lift;
  {
   FTurn Front(*this,FVector(0,-D*.5,0),0);
   for(int S:{-1,1}){Trim(TConcrete,FVector(S*(W*.5-15),-9,132),FVector(30,20,264),Stone);Trim(TConcrete,FVector(S*(W*.5-15),-12,14),FVector(40,28,28),Stone);}
   Trim(TWood,FVector(0,-13,270),FVector(W-4,28,50),Accent);Trim(TConcrete,FVector(0,-20,300),FVector(W+2,42,10),Stone);
   { // four ways to letter a shop front
    const FString Name=ShopName(L);const int Style=(L.Seed>>7)%4;const float Size=FMath::Min(38.f,(W-90)/(Name.Len()*.56f));static const FColor Neon[]={FColor(255,86,52),FColor(255,176,84),FColor(96,220,255),FColor(120,255,170)};
    if(Style==1){Trim(TMetal,FVector(0,-29,270),FVector(FMath::Min(W-30,WordWidth(Name,Size)+70),4,46),Mix(Accent,.55f));Words(FVector(0,-31.4f,270),Name,Size,FColor(214,206,180),0,SFresh);}
    else if(Style==2){const bool On=L.Enter&&(L.Seed>>11)%5<3;const FColor N=Neon[(L.Seed>>9)%4];for(int e:{-1,1})Box(TMetal,FVector(0,-31,270+e*19),FVector(WordWidth(Name,Size)+40,5,3),FColor(40,40,42));Words(FVector(0,-30,270),Name,Size,On?N:Mix(N,.4f),0,On?SLit:SPaint);if(On)Light(FVector(0,-74,250),N,620,1500,.5f,(L.Seed>>13)%3?0:2);}
    else if(Style==3){FTurn S(*this,FVector(0,-26,0),0);const float Sz=FMath::Min(30.f,(W-150)/(Name.Len()*.56f));Board(FVector(0,0,274),Name,Sz,FColor(212,196,152),Mix(Accent,.8f),TWood,FString::Printf(TEXT("EST. 19%02d"),4+(L.Seed>>5)%58));}
    else Words(FVector(0,-27.6f,270),Name,Size,FColor(206,186,142));
   }Grime(GRust,R.FRandRange(-.3f,.3f)*W,236,160,120,Rusty,29);Grime(GStreak,R.FRandRange(-.3f,.3f)*W,262,W*.5f,70,Streak,28);
   const bool Shade1=R.FRand()<.42f&&!Escape;if(Shade1)Awning(0,246,W-90,Accent);
   if(!Escape&&W>620){ // what the shop left on its step
    static const TCHAR* Goods[Trades]={TEXT("cask"),TEXT("wheelchair"),TEXT("crate_long"),TEXT("crate_b"),TEXT("ladder"),TEXT("suitcase"),TEXT("bin_clean"),TEXT("barber"),TEXT("dresser"),TEXT("bookshelf"),TEXT("coffee"),TEXT("cabinet"),TEXT("clock"),TEXT("grave_slab"),TEXT("cask_old"),TEXT("crate_a"),TEXT("handtruck"),TEXT("table_long"),TEXT("barrier"),TEXT("sofa"),TEXT("sideboard"),TEXT("chair_school"),TEXT("filing"),TEXT("tv_wood")};
    const TCHAR* G=Goods[Trade];const FVector S=PropSize(G);const float X=(DoorX>1?-1:1)*(W*.5f-52-S.X*.5f);if(FMath::Abs(X-DoorX)>S.X*.5f+130)Prop(G,FVector(X,-S.Y*.5f-34,0),180,1,FColor(214,208,198),TEXT("Wood"));
   }
   if((L.Seed>>15)%3==0&&!Shade1)Pour(FVector(-(W*.5f-R.FRandRange(60,90)),-50,H-8),R.FRandRange(40,96),H-10);
   if(R.FRand()<.5f){const float X=(R.FRand()<.5f?-1:1)*(W*.5-46);Tube(TMetal,FVector(X,-4,372),FVector(X,-104,372),2.5,2.5,5,FColor(40,40,38),false);const FColor C=Accent;Swing(FVector(X,-62,370),0,4.5f,.9f,[&](){for(int e:{-1,1})Tube(TMetal,FVector(0,e*28,0),FVector(0,e*28,-12),1,1,4,FColor(40,40,38),false);Box(TWood,FVector(0,0,-39),FVector(6,76,54),C,130);});if(R.FRand()<.4f)Noise(FAtmosphere::Creak,FVector(X,-62,340));}
   for(int S=2;S<B.Levels;S++)Trim(TConcrete,FVector(0,-9,S*300),FVector(W,20,12),Stone);
   Trim(TConcrete,FVector(0,-15,H-16),FVector(W+4,32,20),Stone);Trim(TConcrete,FVector(0,-21,H+2),FVector(W+4,46,12),Stone);
   for(int i=0;i<int(W/62);i++)if(R.FRand()<.92f)Trim(TConcrete,FVector(-W*.5+31+i*62,-11,H-34),FVector(20,22,16),Stone);
   Tube(TMetal,FVector(W*.5-40,-12,0),FVector(W*.5-40,-12,H-30),6,6,6,FColor(62,62,58),false);Grime(GRust,W*.5f-40,H*.5f,70,H*.7f,Rusty);
   if(Escape)FireEscape(Ex,B);
   if(L.Enter&&W<=620&&R.FRand()<.4f)Barricade(FVector((DoorX>=0?-1:1)*W*.3f,-110,0),R.FRandRange(-10,10),220);
  }
  for(int S:{-1,1})if(S<0?L.OpenLeft:L.OpenRight){FTurn Side(*this,FVector(S*W*.5,0,0),S*90);Trim(TConcrete,FVector(0,-7,H-8),FVector(D,16,18),Stone);if(R.FRand()<.5f)Fixture(R.FRandRange(-.3f,.3f)*D,R.FRand()<.5f?430.f:150.f);Tube(TMetal,FVector(-D*.5f+30,-10,0),FVector(-D*.5f+30,-10,H),5,5,6,FColor(70,66,60),false);}
  if(FMath::Max(FMath::Abs(L.C.X),FMath::Abs(L.C.Y))<11400){
   FTurn Back(*this,FVector(0,D*.5,0),180);const float X=B.Hand*W*.12f;for(int k=0;k<2;k++)if(R.FRand()<.6f)Fixture(X+k*150,150+300*R.RandRange(0,B.Levels-1)+20);
   if(!L.Shallow&&R.FRand()<.34f){Box(TGlow,FVector(-B.Hand*(W*.5f-124),-16,262),FVector(16,16,12),FColor(150,84,32));Light(FVector(-B.Hand*(W*.5f-124),-34,250),FColor(255,168,96),900,2600,.6f,R.FRand()<.5f?2:0);}
  }
 }
 // Wall boxes, vents and condensers with the stains they leave.
 void Fixture(float X,float Z){
  if(R.FRand()<.5f){Box(TRust,FVector(X,-24,Z),FVector(86,44,62),Shade(FColor(112,116,110)));Tube(TDark,FVector(X,-47,Z),FVector(X,-49,Z),22,22,12,FColor(16,16,16));for(int e:{-1,1})Box(TRust,FVector(X+e*36,-22,Z-36),FVector(5,46,8),FColor(80,64,50));Grime(GRust,X,Z-110,90,170,Rusty);}
  else{Box(TMetal,FVector(X,-9,Z),FVector(46,16,64),Shade(FColor(92,98,92)));Tube(TMetal,FVector(X,-8,Z+32),FVector(X,-8,Z+130),3,3,5,FColor(78,80,76),false);Tube(TMetal,FVector(X+16,-6,Z-140),FVector(X+16,-6,Z-32),2.4f,2.4f,5,FColor(40,40,38),false);Grime(GStreak,X,Z-80,70,100,Streak);}
 }
 // A landing outside the first floor window, with ladders down to the street and up to the roof.
 void FireEscape(float X,const FBuild& B){
  const float Z=B.Rise+Lift;const FColor C(96,66,46);TGuardValue<int> G(Band,1);
  Deck(FVector(X,-66,Z-5),FVector(320,126,10),TEXT("Metal"));for(int i=0;i<20;i++)Box(TRust,FVector(X-152+i*16,-66,Z-3),FVector(9,124,5),Shade(C),120);for(float Y:{-6.f,-127.f})Box(TRust,FVector(X,Y,Z-10),FVector(322,6,16),C,120);
  for(int e:{-1,1}){Box(TRust,FVector(X+e*150,-60,Z-52),FVector(6,140,6),C,120,FRotator(0,0,-38));Rail(FVector(X+e*157,-126,Z),FVector(X+e*157,-6,Z),C);}
  Rail(FVector(X-50,-126,Z),FVector(X+157,-126,Z),C);Rail(FVector(X-157,-126,Z),FVector(X-146,-126,Z),C);
  Ladder(FVector(X-98,-130,0),0,Z);Ladder(FVector(X-105,-3,Z),0,(B.Levels-1)*B.Rise+44,false,60);Grime(GRust,X,Z-120,300,200,Rusty);Drop(LCans,FVector(X+60,-60,Z));Climbs+=2;
 }
 void House(const FTownLot& L,float W,float D){
  static const FColor Walls[]={FColor(206,204,194),FColor(152,166,164),FColor(178,158,126),FColor(140,150,128),FColor(166,130,120),FColor(120,130,146)};
  static const FColor Roofs[]={FColor(120,112,112),FColor(140,98,82),FColor(92,98,108)};static const FColor Papers[]={FColor(150,142,116),FColor(122,136,128),FColor(150,120,108),FColor(118,122,140)};
  const float Bw=FMath::Clamp(W-60.f,430.f,840.f),Bd=FMath::Clamp(D-200.f,D<520?D-60:380.f,640.f),Front=D<520?-D*.5+30:-D*.5+168;
  const int Wall=R.FRand()<.72f?TSiding:R.FRand()<.5f?TBrick:TPlaster;const FColor T=Walls[R.RandRange(0,5)],Roof=Roofs[R.RandRange(0,2)],Frame(166,160,146);
  static const FColor Shut[]={FColor(56,72,66),FColor(88,42,36),FColor(46,52,72),FColor(90,76,52)};ShutterTint=Shut[R.RandRange(0,3)];
  FBuild B;B.W=Bw;B.D=Bd;B.Levels=L.Levels;if(L.Enter&&!HasFlight(B))B.Levels=1;B.Hand=L.Hand;B.Closed=!L.Enter;B.Roof=1;B.Pane=230;B.S.Out=Wall;B.S.To=T;B.S.Ti=Papers[R.RandRange(0,3)];B.S.Frame=Frame;B.S.Trim=Frame;
  {static const int Down[]={RHome,RMess,RHome,RCamp,RBunk,RMess,RHome,RBed},Upper[]={RBed,RBed,ROffice,RBed,RHome,RStore,RWorks,RHome};B.Rooms[0]=Down[L.Trade];B.Rooms[1]=Upper[L.Trade];if(L.Trade==1||L.Trade==5){B.FloorM=TTile;B.FloorT=FColor(126,120,104);}}B.Cellar=R.FRand()<.5f?RCamp:RStore;B.Deep=L.Enter&&HasFlight(B)&&R.FRand()<.5f?300:0;B.Broken=.26f;
  const float H=B.Levels*300+Lift,Rise=Bd*.5f*1.07f,Bx=R.FRandRange(-1,1)*(W-Bw)*.5f*.7f,DoorX=0;
  B.Ways[0][0].Add({DoorX,L.Enter?174.f:122.f,0,226,L.Enter?WayDoor:WayShut});if(L.Enter){const int S=B.Hand>0?1:3;B.Ways[S][0].Add({(S==1?-1.f:1.f)*Bd*.12f,174,0,226,R.FRand()<.4f?WayBreach:WayDoor});if(!HasFlight(B))B.Ways[2][0].Add({float(B.Hand*(Bw*.5-24)*.46),174,0,226,WayDoor});}
  Quad(TYard,FVector(-W*.5,-D*.5,1.5),FVector(W*.5,-D*.5,1.5),FVector(W*.5,D*.5,1.5),FVector(-W*.5,D*.5,1.5),FColor(206,206,196),420);
  {
   const float GridY=Front+Bd*.5f;FTurn Body(*this,FVector(Bx,GridY,0),0);Structure(B);Gable(Wall,Bw,Bd,H,Rise,38,T,Roof);Pitch(Bw,Bd,H,Rise);
   if(B.Deep<=0)Box(TConcrete,FVector(0,0,-3),FVector(Bw+12,Bd+12,14),FColor(110,106,98),300,FRotator::ZeroRotator,16);
   for(int Side=0;Side<4;Side++){FTurn Face(*this,FacePoint(Side,Bw,Bd),FaceYaw(Side));const float Lw=Side%2?Bd:Bw;for(int S:{-1,1})Trim(TWood,FVector(S*(Lw*.5-7),-3,H*.5),FVector(18,10,H),Frame);if(Side%2)Window(0,H+Rise*.36f,48,56,Frame,false);}
   {
    FTurn Face(*this,FVector(0,-Bd*.5,0),0);const float Pw=Bw*(R.FRand()<.6f?.94f:.5f),Pd=150;
    Box(TWood,FVector(0,-Pd*.5,1),FVector(Pw,Pd,8),FColor(138,126,108),200,FRotator::ZeroRotator,16);const int Posts=Pw>Bw*.6f?4:2;
    for(int i=0;i<Posts;i++){const float X=-Pw*.5+9+(Pw-18)*i/(Posts-1);if(FMath::Abs(X)<126)continue;Box(TWood,FVector(X,-Pd+9,120),FVector(12,12,232),Frame,200,FRotator::ZeroRotator,16);Solid(FVector(X,-Pd+9,120),FVector(14,14,240));}
    // The porch roof is a ledge: step out of an upstairs window, then drop to the yard.
    Slab({-Pw*.5-14,-Pd-16,Pw*.5+14,-1},262,{},TShingle,Roof,TWood,FColor(96,84,68),14);Trim(TWood,FVector(0,-Pd-17,252),FVector(Pw+30,8,24),Frame);
    if(R.FRand()<.30f){Swing(FVector(50,-Pd*.5,246),0,5,1.3f,[&](){Tube(TMetal,FVector::ZeroVector,FVector(0,0,-16),.8f,.8f,4,FColor(40,38,34),false);Box(TGlow,FVector(0,0,-24),FVector(12,12,16),FColor(255,170,84));});Light(FVector(50,-Pd*.6f,205),FColor(255,158,80),560,900,.5f,1);}
    if(R.FRand()<.4f)Stain(GDrag,FVector(DoorX,-Pd,6),110,260,0,Gore);if((L.Seed>>9)%3==0)Pour(FVector(((L.Seed>>12)&1?-1:1)*(Pw*.5f-70),-Pd-24,256),90,250);
   }
   Chimney(FVector((R.FRand()<.5f?-1:1)*Bw*.34f,Bd*.12f,H+Rise*.35f),Rise*.65f+90);
  }
  if(D>=520){
   const float Z=-D*.5+16,GateX=Bx+DoorX;Fence(FVector(-W*.5+8,Z,0),FVector(GateX-90,Z,0),false);Fence(FVector(GateX+90,Z,0),FVector(W*.5-8,Z,0),false);
   Quad(TCobble,FVector(GateX-55,-D*.5,2.5),FVector(GateX+55,-D*.5,2.5),FVector(GateX+55,Front-120,2.5),FVector(GateX-55,Front-120,2.5),FColor(170,166,158),300);
   Box(TWood,FVector(GateX+118,Z-16,52),FVector(8,8,104),FColor(120,108,90));Box(TMetal,FVector(GateX+118,Z-18,112),FVector(22,42,24),Shade(FColor(96,104,108)));
   {const FString Who=Family(L.Seed>>4);Words(FVector(GateX+129.6f,Z-18,113),FString::FromInt(2+(L.Seed>>8)%197),15,FColor(200,190,160),90,SFresh);Box(TWood,FVector(GateX+118,Z-21,82),FVector(WordWidth(Who,12)+16,3,17),FColor(116,98,76),130);Words(FVector(GateX+118,Z-23,82),Who,12,FColor(210,200,172));}
   {static const TCHAR* Left[]={TEXT("bench_red"),TEXT("tyre"),TEXT("stump"),TEXT("bin"),TEXT("wheelchair"),TEXT("stump_b"),TEXT("genset"),TEXT("chair")};const TCHAR* G=Left[L.Trade];const float E=GateX>0?-1:1;Prop(G,FVector(E*(W*.5f-PropSize(G).X*.5f-34),-D*.5f+84,0),R.FRandRange(150,210),1,FColor(206,200,190),TEXT("Wood"));}
   if(D-(Front+D*.5f)-Bd>170&&L.Trade%2){const float Y=Front+Bd+110;for(int e:{-1,1}){Tube(TWood,FVector(e*W*.32f,Y,0),FVector(e*W*.32f,Y,206),5,4,7,FColor(98,80,62));Box(TWood,FVector(e*W*.32f,Y,196),FVector(8,84,8),FColor(98,80,62));Solid(FVector(e*W*.32f,Y,100),FVector(14,14,200),0,TEXT("Wood"));}
    for(int s:{-1,1})Tube(TDark,FVector(-W*.32f,Y+s*34,198),FVector(W*.32f,Y+s*34,198),.7f,.7f,4,FColor(150,146,130),false);for(int k=0;k<3;k++){const FColor C=Shade(k%2?FColor(150,144,126):FColor(96,108,122));Swing(FVector((k-1)*W*.2f,Y+(k%2?34:-34),197),0,5,.8f,[&](){for(int q=0;q<4;q++){const float A=-44+q*22.f,P=q%2?4:-4;Sheet(TCloth,FVector(A,-P,-108),FVector(A+22,P,-108),FVector(A+22,P*.2f,0),FVector(A,-P*.2f,0),C);}});}}
   Strew({-W*.5+30,-D*.5+30,W*.5-30,Front-20},.6f,9,{LWeed,LWeed,LLeaf,LCans});Strew({-W*.5+30,Front+Bd+20,W*.5-30,D*.5-10},.6f,8,{LWeed,LLeaf,LSplinter});
  }
 }
 // The two slopes of a gable roof, steep enough that nobody stands on them.
 void Pitch(float W,float D,float Z,float Rise){const float A=FMath::RadiansToDegrees(FMath::Atan2(Rise,D*.5f)),L=FMath::Sqrt(Rise*Rise+D*D*.25f);for(int S:{-1,1})Hull(FVector(0,S*D*.25f,Z+Rise*.5f),FVector(W,L+30,16),FRotator(0,0,S*A),TEXT("Wood"),false);}
 void Shed(){
  const FColor T=Shade(FColor(150,134,112));Box(TWood,FVector(0,0,105),FVector(230,220,210),T,220,FRotator::ZeroRotator,16|32);Solid(FVector(0,0,105),FVector(230,220,210),0,TEXT("Wood"));Gable(TWood,230,220,210,70,20,T,FColor(104,98,96));
  for(int Side=0;Side<4;Side++){FTurn Face(*this,FacePoint(Side,230,220),FaceYaw(Side));Grime(GMold,0,50,226,100,Mould);if(Side)Grime(GStreak,0,150,200,110,Streak);else{Door(0,96,186,Shade(FColor(96,88,74)));Grime(GArt+ASearch,84,120,56,56,FColor(160,30,20));}}
 }
 // ---- landmarks ----------------------------------------------------------------
 void Canvas(FVector P,float Yaw,float W,float D,int Room){ // a field tent large enough to walk through
  FTurn T(*this,P,Yaw);const FColor C=Shade(FColor(112,116,94),.7f);TGuardValue<int> G(Band,1);
  for(int S:{-1,1}){Sheet(TCloth,FVector(S>0?W*.5:-W*.5,S*D*.5,216),FVector(S>0?-W*.5:W*.5,S*D*.5,216),FVector(S>0?-W*.5:W*.5,0,322),FVector(S>0?W*.5:-W*.5,0,322),C,FVector2D(0,1),FVector2D(0,.2));Sheet(TCloth,FVector(S>0?W*.5:-W*.5,S*D*.5,30),FVector(S>0?-W*.5:W*.5,S*D*.5,30),FVector(S>0?-W*.5:W*.5,S*D*.5,216),FVector(S>0?W*.5:-W*.5,S*D*.5,216),Mix(C,.8f),FVector2D(0,1),FVector2D(0,.7));Solid(FVector(0,S*D*.5,108),FVector(W,8,216),0,TEXT("Dirt"));}
  for(int i=0;i<=3;i++){const float X=-W*.5f+i*W/3;for(int S:{-1,1}){Tube(TMetal,FVector(X,S*D*.5f,0),FVector(X,S*D*.5f,216),3,3,5,FColor(110,112,106),false);Tube(TMetal,FVector(X,S*D*.5f,216),FVector(X,0,320),2.5f,2.5f,5,FColor(110,112,106),false);}}
  Dress({-W*.5+20,-D*.5+8,W*.5-20,D*.5-8},Room,{{-W*.5,-70,-W*.5+150,70},{W*.5-150,-70,W*.5,70}},7);Swing(FVector(0,0,318),0,4,1,[&](){Tube(TDark,FVector::ZeroVector,FVector(0,0,-50),.8f,.8f,4,FColor(16,16,16),false);Tube(TGlow,FVector(0,0,-66),FVector(0,0,-50),7,9,7,FColor(210,226,230));});
  Light(FVector(0,0,236),FColor(206,226,230),760,3000,.7f,1+R.RandRange(0,1));Check(FVector::ZeroVector);
 }
 void Floodlight(FVector P,float Yaw,bool On){
  FTurn T(*this,P,Yaw);for(int k=0;k<3;k++){const FQuat Q(FVector::UpVector,k*2.094f);Tube(TMetal,Q.RotateVector(FVector(52,0,0)),FVector(0,0,120),2.4f,2.4f,5,FColor(130,116,50),false);}Tube(TMetal,FVector(0,0,100),FVector(0,0,330),4,4,6,FColor(130,116,50),false);
  for(int e:{-1,1}){Box(TMetal,FVector(e*34,-6,338),FVector(58,18,42),FColor(60,62,60),160,FRotator(0,0,18));Box(On?TGlow:TGlass,FVector(e*34,-17,335),FVector(50,4,34),On?FColor(226,232,220):FColor(40,44,44),160,FRotator(0,0,18));}
  Solid(FVector(0,0,120),FVector(40,40,240),0,TEXT("Metal"));if(On)Light(FVector(0,-80,310),FColor(214,230,236),1900,17000,.8f,R.FRand()<.4f?2:0);
 }
 void Checkpoint(FVector P,float Yaw){
  FTurn T(*this,P,Yaw);for(int e:{-1,1}){Sandbags(FVector(e*270,0,0),0,250);Wire(FVector(e*400,60,0),FVector(e*620,60,0));Floodlight(FVector(e*420,-90,0),e*20,e>0);Box(TWood,FVector(e*150,-60,48),FVector(120,8,18),FColor(180,170,150));}
  Box(TRust,FVector(560,-160,110),FVector(170,170,220),FColor(92,98,82));Solid(FVector(560,-160,110),FVector(170,170,220),0,TEXT("Metal"));{FTurn S(*this,FVector(560,-246,0),0);Grime(GArt+AHazard,0,60,164,60,FColor(190,150,20));Grime(GArt+AQuarantine,0,150,110,110,FColor(170,24,16));Grime(GRust,0,120,160,200,Rusty);}
  for(int i=0;i<5;i++)Shroud(FVector(-560+i*74,-190,0),R.FRandRange(-6,6));Noise(FAtmosphere::Flies,FVector(-420,-190,30));Noise(FAtmosphere::Radio,FVector(560,-160,120));Stain(GTyre,FVector(0,-60,3),240,700,0,FColor(14,13,12));Stain(GBlood,FVector(-80,-160,3),240,200,0,Gore);Strew({-600,-260,600,200},3,16,{LCans,LPaper,LShard,LBone,LSplinter});
 }
 void Hospital(float W,float D){
  FBuild B;B.W=W;B.D=D;B.Levels=3;B.Hand=1;B.Deep=Sewer;B.Hall=B.Twin=B.Mixed=B.Bare=B.Collapse=true;B.Pane=210;B.Dark=.42f;B.Broken=.17f;
  B.S.Out=TPlaster;B.S.To=FColor(168,172,160);B.S.Ti=FColor(136,152,140);B.S.Trim=FColor(142,142,132);B.S.Frame=FColor(120,126,118);B.FloorM=TTile;B.FloorT=FColor(128,130,118);B.Cellar=RMorgue;
  const int Use[6]={RWard,RWard,RBunk,ROffice,RLab,RBath};for(int i=0;i<6;i++)B.Rooms[i]=Use[i];
  B.Ways[0][0].Add({-130,250,0,240,WayArch});B.Ways[0][0].Add({-820,178,0,226,WayBreach});B.Ways[2][0].Add({0,190,0,230,WayDoor});B.Ways[2][0].Add({230,170,45,238,WayBroken});B.Ways[1][0].Add({-D*.24f,190,0,236,WayDoor});B.Ways[3][0].Add({D*.24f,174,0,226,WayDoor});
  const double End=-4880-(-6700);B.Dig.Add({W*.5-24,-300,End+2,-110});B.Dig.Add({-W*.5-430,-330,-W*.5+24,120});Mouths={{End+1,-300,End+60,-110}};
  Structure(B);Mouths.Reset();const float H=3*B.Rise+Lift;
  {FTurn Cold(*this,FVector(-W*.5-200,-105,-Sewer+Lift),0);TGuardValue<int> G(Band,1);for(int i=0;i<4;i++)Shroud(FVector(-150+i*78,120,0),0);{FTurn Q(*this,FVector(0,-225,0),0);Item(ILockers);}{FTurn Q(*this,FVector(-222,0,0),-90);Item(IBodies);}Light(FVector(0,0,240),FColor(150,200,220),640,1700,.8f,3);Cache(FVector(60,30,0),2,2);Noise(FAtmosphere::Flies,FVector(0,60,40));}
  {
   FTurn Front(*this,FVector(0,-D*.5,0),0);
   for(int k=1;k<3;k++)Trim(TConcrete,FVector(0,-10,k*300),FVector(W,22,20),B.S.Trim);Trim(TConcrete,FVector(0,-14,H-8),FVector(W+6,30,24),B.S.Trim);
   // Ambulance canopy: its roof is a way down from the first floor.
   Slab({-460,-330,200,-1},266,{},TDark,FColor(48,48,48),TPlaster,FColor(150,152,142),24);for(float X:{-430.f,-130.f,170.f}){if(X==-130)continue;Tube(TConcrete,FVector(X,-300,0),FVector(X,-300,244),17,17,10,FColor(140,138,128),false);Solid(FVector(X,-300,122),FVector(34,34,244));}
   Box(TPlaster,FVector(-130,-334,262),FVector(664,10,46),FColor(150,28,22));Words(FVector(-130,-341,262),TEXT("EMERGENCY"),38,FColor(255,226,206),0,SLit);Light(FVector(-130,-240,214),FColor(255,58,40),900,3600,1,2);Noise(FAtmosphere::Buzz,FVector(-130,-300,250));
   Words(FVector(500,-34,548),TEXT("ROCKLEDGE GENERAL"),58,FColor(170,226,240),0,SLit);for(int e:{-1,1})Box(TMetal,FVector(500,-26,548+e*34),FVector(640,18,5),FColor(56,60,60));Light(FVector(500,-150,560),FColor(170,226,240),1100,3400,.6f,2);
   for(float X:{-930.f,-560.f,330.f,760.f}){Curtain(X,330,860,120,-12,FColor(150,140,96));Grime(GArt+ASymbol,X,700,96,96,FColor(18,16,14),22);}
   for(int i=0;i<7;i++)Tube(TMetal,FVector(-W*.5f+80+i*340,-9,0),FVector(-W*.5f+80+i*340,-9,H),6,6,6,FColor(80,84,78),false);
   Barricade(FVector(420,-120,0),6,340);
  }
  {
   FTurn Roof(*this,FVector(0,0,H),0);const FVector P(-230,-170,1.6f);
   for(int i=0;i<28;i++){const float U=i*2*PI/28,V=(i+1)*2*PI/28;const FVector X(FMath::Cos(U),FMath::Sin(U),0),Y(FMath::Cos(V),FMath::Sin(V),0);if(R.FRand()<.85f)Quad(TPlaster,P+X*214,P+X*236,P+Y*236,P+Y*214,FColor(176,170,150));}
   for(int e:{-1,1})Box(TPlaster,P+FVector(e*62,0,0),FVector(26,190,1),FColor(176,170,150));Box(TPlaster,P,FVector(110,26,1),FColor(176,170,150));Stain(GArt+AHelp,FVector(420,-180,2),420,420,0,FColor(200,190,170));
   Sandbags(FVector(-640,-330,0),0,300);Sandbags(FVector(-800,-180,0),90,260);{FTurn T(*this,FVector(-660,-190,0),0);Tent();}Cache(FVector(-560,-290,0),2,2);Floodlight(FVector(120,-420,0),0,true);BurnBarrel(FVector(-420,60,0),true);
   Box(TRust,FVector(620,120,70),FVector(300,170,140),FColor(106,112,106));Solid(FVector(620,120,70),FVector(300,170,140),0,TEXT("Metal"));Tube(TRust,FVector(620,120,150),FVector(620,20,150),36,36,12,FColor(98,92,82));Noise(FAtmosphere::Creak,FVector(620,120,150));
   Swing(FVector(780,-420,300),0,14,1.6f,[&](){Tube(TCloth,FVector::ZeroVector,FVector(150,0,-24),24,11,9,FColor(170,72,24),false);});Tube(TMetal,FVector(780,-420,0),FVector(780,-420,306),4,3,6,FColor(120,120,114),false);Solid(FVector(780,-420,60),FVector(16,16,120),0,TEXT("Metal"));
   Strew({-W*.5+60,-D*.5+60,W*.5-60,D*.5-200},.6f,26,{LRubble,LCans,LPaper,LLeaf,LBone});for(int i=0;i<9;i++)Stain(i%3?GPuddle:GMoss,FVector(R.FRandRange(-.42f,.42f)*W,R.FRandRange(-.4f,.2f)*D,0),R.FRandRange(200,460),R.FRandRange(160,300),R.FRandRange(0,360),i%3?FColor(16,18,18):Mould);
  }
  {FTurn Sign(*this,FVector(-640,-D*.5+14,H+44),0);for(int e:{-1,1})Tube(TMetal,FVector(e*60,30,0),FVector(e*60,6,150),4,4,7,FColor(80,84,82));Box(TMetal,FVector(0,4,160),FVector(250,14,250),FColor(38,42,44));Box(TGlow,FVector(0,-5,160),FVector(200,6,58),FColor(150,226,246));for(int e:{-1,1})Box(TGlow,FVector(0,-5,160+e*64.5f),FVector(58,6,71),FColor(150,226,246));Solid(FVector(0,4,140),FVector(250,20,280),0,TEXT("Metal"));Light(FVector(0,-190,150),FColor(150,226,246),2300,9000,.9f);}
  for(int k=0;k<3;k++)for(int e:{-1,1})Box(TMetal,FVector(e*560,D*.5f-250,k*B.Rise+272),FVector(26,18,10),FColor(60,30,26));
  if(!Blind&&!Baking()&&Air.IsValid()){
   TArray<TWeakObjectPtr<UPointLightComponent>> Red;for(int k=0;k<3;k++)for(int e:{-1,1}){auto L=Light(FVector(e*560,D*.5f-250,k*B.Rise+216),FColor(255,34,18),1000,0,1.4f);Red.Add(L);}
   const FVector Mid=At(FVector(0,0,300));const FBox Inside=FBox::BuildAABB(Mid,FVector(FMath::RoundToInt(F.Rotator().Yaw/90)%2?D*.5:W*.5,FMath::RoundToInt(F.Rotator().Yaw/90)%2?W*.5:D*.5,620));
   Air->Live.Add([Red,Mid,Inside,Next=16.f,Go=0.f,Cut=TArray<TWeakObjectPtr<UPointLightComponent>>()](AField* S,const FVector& Eye,float Dt) mutable{
    const bool Near=FVector::DistSquared(Eye,Mid)<FMath::Square(2300.);if(!Near&&Go<=0)return;Next-=Dt;
    if(Next<=0&&Go<=0){Go=8.5f;Next=FMath::FRandRange(34.f,58.f);Cut.Reset();TArray<UPointLightComponent*> All;S->GetComponents(All);for(auto L:All)if(L->IsVisible()&&Inside.IsInside(L->GetComponentLocation())&&!Red.Contains(L)){L->SetVisibility(false);Cut.Add(L);}if(auto K=MapSound(TEXT("Breaker")))UGameplayStatics::SpawnSoundAtLocation(S,K,Mid-FVector(0,0,300),FRotator::ZeroRotator,.9f,.8f,0,FAtmosphere::Spatial(S,3000));}
    if(Go>0){Go-=Dt;const float C=S->GetWorld()->GetTimeSeconds();for(int i=0;i<Red.Num();i++)if(Red[i].IsValid())Red[i]->SetIntensity(Go>0?700+4600*FMath::Pow(FMath::Max(0.f,FMath::Sin(C*3.4f+i*.9f)),2.f):0);if(Go<=0){for(auto& L:Cut)if(L.IsValid())L->SetVisibility(true);if(auto K=MapSound(TEXT("Breaker")))UGameplayStatics::SpawnSoundAtLocation(S,K,Mid-FVector(0,0,300),FRotator::ZeroRotator,.7f,1.1f,0,FAtmosphere::Spatial(S,3000));}}});
  }
  // The triage yard that was never cleared.
  FTurn Yard(*this,FVector(0,-D*.5,0),0);
  Canvas(FVector(-760,-760,0),0,640,380,RWard);Canvas(FVector(620,-560,0),90,560,380,RMorgue);Canvas(FVector(-120,-930,0),12,520,360,RCamp);Coach(FVector(-60,-560,0),-14,560,FColor(176,174,162),TEXT("AMBULANCE"),true);
  Fence(FVector(-1480,-1190,0),FVector(-320,-1190,0),true);Fence(FVector(80,-1190,0),FVector(1480,-1190,0),true);for(int e:{-1,1})Sandbags(FVector(-120+e*330,-1140,0),e*8,240);Wire(FVector(300,-1120,0),FVector(760,-1130,0));
  for(int i=0;i<11;i++)Shroud(FVector(960+(i%4)*84,-1060+(i/4)*216,0),R.FRandRange(-7,7));Noise(FAtmosphere::Flies,FVector(1080,-900,30));Floodlight(FVector(-420,-420,0),24,true);Floodlight(FVector(300,-1020,0),160,true);Lamp(FVector(1200,-300,0),-90,true);
  Strew({-1400,-1150,1400,-60},1.5f,70,{LPaper,LPaper,LCans,LWeed,LShard,LBone,LSplinter,LLeaf});for(int i=0;i<14;i++)Stain(i%3?GPuddle:i%2?GBlood:GDrag,FVector(R.FRandRange(-1300,1300),R.FRandRange(-1100,-60),2),R.FRandRange(180,420),R.FRandRange(140,300),R.FRandRange(0,360),i%3?FColor(18,19,18):Gore);
  Noise(FAtmosphere::Radio,FVector(-760,-760,90));Entry(FVector(1300,-150,0));Entry(FVector(-1350,-150,0));
 }
 void Church(float W,float D){
  const FColor T(196,196,188),Frame(140,134,122),Roof(96,96,104);const float N=D-360,H=520;
  {
   FTurn Nave(*this,FVector(0,180,0),0);FBuild B;B.W=W;B.D=N;B.Levels=1;B.Rise=H;B.Roof=1;B.Vault=true;B.Deep=Sewer;B.Hand=1;B.Pane=300;B.S.Out=TSiding;B.S.To=T;B.S.Ti=FColor(150,146,128);B.S.Trim=Frame;B.S.Frame=Frame;B.Rooms[0]=RNone;B.Cellar=RMorgue;B.Dark=1;B.Lit=.42f;B.Boarded=.2f;B.Broken=0;
   B.Ways[0][0].Add({-70,178,0,232,WayArch});B.Ways[1][0].Add({-N*.28f,176,0,226,WayBreach});B.Ways[3][0].Add({-N*.30f,176,0,226,WayDoor});B.Ways[2][0].Add({-(W*.5f-130),174,0,226,WayDoor});
   const double End=-4880+6050;B.Dig.Add({W*.5-24,-420,End+2,-240});for(int k=0;k<3;k++)B.Dig.Add({-W*.5-230,-520.+k*330,-W*.5+24,-300.+k*330});Mouths={{End+1,-420,End+60,-240}};Structure(B);Mouths.Reset();
   {FTurn Across(*this,FVector::ZeroVector,90);Gable(TSiding,N,W,H+Lift,W*.5f*1.07f,44,T,Roof);Pitch(N,W,H+Lift,W*.5f*1.07f);for(float X=-N*.5f+150;X<N*.5f-60;X+=290){for(int S:{-1,1})Box(TWood,FVector(X,S*W*.25f,H+W*.267f-26),FVector(16,W*.70f,22),FColor(92,74,56),160,FRotator(0,0,S*46.9f));Box(TWood,FVector(X,0,H+6),FVector(18,W-30,22),FColor(92,74,56),160);}}
   for(int S:{-1,1}){FTurn Side(*this,FVector(S*W*.5,0,0),S*90);for(int i=0;i<6;i++){const float X=(i-2.5f)*(N-60)/5.4f;Box(TSiding,FVector(X,-22,200),FVector(40,46,400),T,300,FRotator::ZeroRotator,8|16);Box(TShingle,FVector(X,-20,402),FVector(48,54,10),Roof,200,FRotator(0,0,-18));Solid(FVector(X,-22,200),FVector(40,46,400),0,TEXT("Wood"));}}
   for(int k=0;k<3;k++){FTurn Vault(*this,FVector(-W*.5-110,-410+k*330,-Sewer+Lift),0);TGuardValue<int> G(Band,1);Box(TConcrete,FVector(-20,0,36),FVector(180,84,72),FColor(150,148,138));Box(TConcrete,FVector(R.FRandRange(-26,10),R.FRandRange(-18,18),78),FVector(196,96,12),FColor(162,160,148),200,FRotator(0,R.FRandRange(-16,16),0));Solid(FVector(-20,0,42),FVector(190,90,84));Skeleton(FVector(60,60,.6f),R.FRandRange(0,360));if(k==1){Cache(FVector(95,-60,0),1,1);Light(FVector(60,0,130),FColor(255,150,70),520,1300,.9f,4);}}
   TGuardValue<int> G(Band,1);const double Iy=N*.5-24;
   for(int Row=0;Row<8;Row++)for(int S:{-1,1}){const float Yy=-Iy+440+Row*118;if(R.FRand()<.14f||Yy>Iy-520)continue;FTurn Q(*this,FVector(S*214,Yy,Lift),R.FRand()<.2f?R.FRandRange(-24,24):0);Box(TWood,FVector(0,0,44),FVector(212,38,6),FColor(104,78,54),160);Box(TWood,FVector(0,-18,72),FVector(212,5,54),FColor(96,72,50),160);for(int e:{-1,1})Box(TWood,FVector(e*104,-2,48),FVector(7,46,96),FColor(84,62,44),160);Solid(FVector(0,-4,46),FVector(212,40,92),0,TEXT("Wood"));}
   Box(TConcrete,FVector(0,Iy-330,Lift+8),FVector(420,190,16),FColor(150,146,136));Deck(FVector(0,Iy-330,Lift+8),FVector(420,190,16));Box(TPlaster,FVector(0,Iy-310,Lift+62),FVector(190,70,92),FColor(170,162,144));Solid(FVector(0,Iy-310,Lift+62),FVector(190,70,92));Stain(GBlood,FVector(0,Iy-420,Lift+16),260,240,0,Gore);{FTurn X(*this,FVector(0,Iy-274,0),0);Grime(GBlood,0,64,150,80,Gore,-70);}
   for(int i=0;i<9;i++){const FVector P(-170+i*42,Iy-300+R.FRandRange(-60,40),Lift+(i==4?108:16));const float Hh=R.FRandRange(8,24);Tube(TPlaster,P,P+FVector(0,0,Hh),3.4f,3.2f,6,FColor(190,180,150));Tube(TGlow,P+FVector(0,0,Hh),P+FVector(0,0,Hh+7),1.8f,.3f,5,FColor(255,176,84),false);}Light(FVector(0,Iy-380,170),FColor(255,152,70),1200,5200,1,4);
   for(float Yy:{-Iy+600.f,-Iy+1050.f}){Tube(TDark,FVector(0,Yy,H-10),FVector(0,Yy,H-120),1.4f,1.4f,5,FColor(24,22,20),false);Model(TEXT("chandelier"),FVector(0,Yy,H-262),Yy,1.05f,Worn());Light(FVector(0,Yy,H-300),FColor(255,170,96),900,2100,.6f,4);}
   Model(TEXT("chair_throne"),FVector(-150,Iy-268,Lift+16),180,1,Worn());for(int e:{-1,1}){Model(TEXT("candelabra"),FVector(e*70,Iy-300,Lift+108),e*20,.8f,Worn());Model(TEXT("bust"),FVector(e*(W*.5f-80),Iy-80,Lift),180,1.15f,Worn());Solid(FVector(e*(W*.5f-80),Iy-80,66),FVector(64,64,130));}
   // Moonlight through what is left of the coloured glass.
   if(!Blind&&!Baking()){static const FColor Glass[]={FColor(70,110,255),FColor(255,60,40),FColor(255,176,60),FColor(70,220,150)};for(int k=0;k<4;k++){const int s=k%2?1:-1;auto L=Part<USpotLightComponent>(Root,At(FVector(s*(W*.5f-40),-Iy+520+k*190,H-90)));L->SetRelativeRotation((At(FVector(-s*40,-Iy+560+k*190,0))-At(FVector(s*(W*.5f-40),-Iy+520+k*190,H-90))).Rotation());L->SetLightColor(Glass[k]);L->SetIntensity(9500);L->SetAttenuationRadius(1000);L->SetInnerConeAngle(9);L->SetOuterConeAngle(21);L->SetVolumetricScatteringIntensity(3.2f);L->SetCastShadows(false);L->MaxDrawDistance=3200;L->MaxDistanceFadeRange=700;L->MarkRenderStateDirty();}}
   if(!Blind&&!Baking()&&Air.IsValid()){const FVector Tower=At(FVector(0,-D*.5f,900));Air->Live.Add([Tower,Was=-1,Left=0,Next=0.f](AField* S,const FVector&,float Dt) mutable{if(S->Wave!=Was){if(Was>=0&&S->Wave>Was)Left=FMath::Clamp(S->Wave,1,6);Was=S->Wave;Next=1.2f;}if(Left>0&&(Next-=Dt)<=0){Left--;Next=2.6f;if(auto K=MapSound(TEXT("Bell")))UGameplayStatics::SpawnSoundAtLocation(S,K,Tower,FRotator::ZeroRotator,.8f,.86f,0,FAtmosphere::Spatial(S,14000));}});} // it counts the waves
   // Organ loft over the west door.
   Slab({-W*.5+24,-Iy,W*.5-24,-Iy+270},290,{},TWood,FColor(120,96,70),TWood,FColor(92,74,56));Rail(FVector(-W*.5+30,-Iy+268,290),FVector(232,-Iy+268,290),FColor(104,80,58),TWood);Rail(FVector(368,-Iy+268,290),FVector(W*.5-30,-Iy+268,290),FColor(104,80,58),TWood);Ladder(FVector(300,-Iy+276,Lift),180,286);for(int k=0;k<13;k++)Tube(TMetal,FVector(-190+k*26,-Iy+34,300),FVector(-190+k*26,-Iy+34,470-FMath::Abs(k-6)*17),9,9,8,FColor(132,120,86));Solid(FVector(-34,-Iy+34,390),FVector(360,40,190),0,TEXT("Metal"));Cache(FVector(-330,-Iy+130,290));Check(FVector(0,-Iy+150,290));for(float X:{-300.f,300.f}){if(X>0)continue;Box(TWood,FVector(X,-Iy+258,145),FVector(18,18,290),FColor(92,74,56));Solid(FVector(X,-Iy+258,145),FVector(18,18,290),0,TEXT("Wood"));}
   Strew({-W*.5+60,-Iy+60,W*.5-60,Iy-200},Lift+.6f,40,{LPaper,LPaper,LSplinter,LRubble,LLeaf});for(int i=0;i<6;i++)Shroud(FVector((i%2?1:-1)*R.FRandRange(360,380),-Iy+520+i*120,Lift),0);Noise(FAtmosphere::Timber,FVector(0,0,400));
  }
  // The bell tower: a ladder inside, and a view over the whole west side from the belfry.
  FTurn Tower(*this,FVector(0,-D*.5+180,0),0);const float Z=720;FSkin S;S.Out=TSiding;S.In=TPeel;S.To=T;S.Ti=FColor(140,136,120);S.Trim=S.Frame=Frame;
  for(int Side:{0,1,3}){FTurn Face(*this,FacePoint(Side,380,360),FaceYaw(Side));TArray<FGap> G;if(Side==0)G.Add({-70,178,0,250,WayDoor});else G.Add({0,90,330,470,WayGlass});WallRun(Side?336:380,Z,G,S,3);}
  {FTurn Back(*this,FacePoint(2,380,360),180);Box(TSiding,FVector(0,7,(Z+H)*.5),FVector(380,14,Z-H),T);Solid(FVector(0,12,(Z+H)*.5),FVector(380,24,Z-H),0,TEXT("Wood"));Box(TPeel,FVector(0,19,(Z+H)*.5),FVector(380,10,Z-H),S.Ti);}
  const FTownRect Hatch{38,-84,162,34};Slab({-166,-156,166,180},Lift,{},TWood,FColor(118,100,78),TWood,FColor(90,76,60));Slab({-190,-180,190,180},Z,{Hatch},TWood,FColor(128,108,84),TWood,FColor(96,80,62));Ladder(FVector(100,34,Lift),0,Z-Lift);
  {
   FTurn Up(*this,FVector(0,0,Z),0);for(int Side=0;Side<4;Side++){FTurn Face(*this,FacePoint(Side,380,360),FaceYaw(Side));TArray<FGap> G;if(Side!=2)G.Add({0,Side?170.f:200.f,45,245,WayArch});WallRun(Side%2?312:380,300,G,S,1);for(float Zz:{-6.f,292.f})Trim(TWood,FVector(0,-10,Zz),FVector(400,22,20),Frame);Quad(TShingle,FVector(-214,-26,300),FVector(214,-26,300),FVector(0,185,1080),FVector(0,185,1080),Roof,260);if(Side==0){Drape(TCloth,10,26,[&](int i,int j){const double U=i/10.-.5,V=j/26.,Low=-420+70*FMath::Abs(U)*2*-1+26*Rough(i*40.,3,60);return FVector(-120+U*(104+8*FMath::Sin(V*5)),-17-5*FMath::Sin(U*11+V*3)-4*(1-V)*FMath::Sin(V*9),FMath::Lerp(Low,20.,V));},FColor(112,20,16),110);Tube(TWood,FVector(-178,-20,20),FVector(-62,-20,20),3,3,7,FColor(70,52,40));Grime(GArt+ASymbol,-120,-140,86,86,FColor(196,180,140),27);}}
   Rail(FVector(36,-84,0),FVector(36,10,0),FColor(96,74,56),TWood);Swing(FVector(-40,0,286),0,7,.55f,[&](){Box(TWood,FVector(0,0,0),FVector(20,260,18),FColor(92,72,54));Tube(TMetal,FVector(0,0,-96),FVector(0,0,-34),62,34,16,FColor(120,96,52),false);Tube(TMetal,FVector(0,0,-34),FVector(0,0,-10),34,10,16,FColor(120,96,52));Tube(TDark,FVector(0,0,-110),FVector(0,0,-40),5,3,6,FColor(30,28,24));},1);Noise(FAtmosphere::Bell,FVector(0,0,220));Light(FVector(0,-60,190),FColor(255,190,120),1500,6500,1.1f);Cache(FVector(-120,110,0),-1,2);Check(FVector(-90,60,0));
   Box(TMetal,FVector(0,0,1130),FVector(9,9,130),FColor(60,60,58));Box(TMetal,FVector(0,0,1150),FVector(62,9,9),FColor(60,60,58));
  }
  Light(FVector(-70,-300,250),FColor(255,150,76),820,1500,.6f,1);Barricade(FVector(150,-300,0),12,220);
 }
 void Mill(float W,float D){
  const FColor T(170,150,142);const float H=620,Iy=D*.5f-24,Ix=W*.5f-24;
  FBuild B;B.W=W;B.D=D;B.Levels=1;B.Rise=H;B.Roof=2;B.Deep=Sewer;B.Hand=-1;B.Pane=230;B.Bare=true;B.S.To=T;B.S.In=TBrick;B.S.Ti=FColor(150,134,124);B.S.Frame=FColor(78,82,78);B.Rooms[0]=RNone;B.Cellar=RWorks;B.FloorM=TConcrete;B.FloorT=FColor(110,104,96);B.Dark=1;B.Lit=.05f;B.Boarded=.2f;
  B.Ways[0][0].Add({0,340,0,310,WayArch});B.Ways[0][0].Add({700,176,0,226,WayDoor});B.Ways[1][0].Add({-D*.2f,176,0,230,WayBreach});B.Ways[2][0].Add({420,176,0,226,WayDoor});B.Ways[3][0].Add({D*.22f,176,0,226,WayDoor});
  B.Hatches.Add({500,Iy-178,624,Iy-60});B.Hatches.Add({-560,-260,-250,40});const double End=4880-6450;B.Dig.Add({End-2,-300,-W*.5+24,-110});Mouths={{End-60,-300,End-1,-110}};Structure(B);Mouths.Reset();
  for(int Side=0;Side<4;Side++){FTurn Face(*this,FacePoint(Side,W,D),FaceYaw(Side));const float L=Side%2?D:W;for(int i=0;i<=int(L/230);i++)Trim(TBrick,FVector(FMath::Clamp(-L*.5f+i*230.f,-L*.5f+14,L*.5f-14),-9,H*.5),FVector(28,20,H),T);Trim(TConcrete,FVector(0,-12,H-6),FVector(L,26,22),FColor(130,124,114));}
  {FTurn Front(*this,FVector(0,-D*.5,0),0);Trim(TWood,FVector(0,-18,386),FVector(660,26,76),FColor(70,60,50));Words(FVector(0,-34,386),TEXT("ROCKLEDGE TIMBER MILL"),46,FColor(214,196,156));for(int e:{-1,1})Swing(FVector(e*172,-16,300),e*96,1.6f,.6f,[&](){Box(TRust,FVector(0,-84,-146),FVector(9,166,290),FColor(96,72,56),200);},2);Noise(FAtmosphere::Creak,FVector(172,-30,200));Grime(GArt+ABelow,470,140,200,200,FColor(160,22,14),12);}
  {
   TGuardValue<int> G(Band,1);const float Z=300;const FColor Steel(112,96,80);FTurn Raise(*this,FVector(0,0,Lift),0);
   for(float X:{-700.f,-350.f,0.f,350.f,700.f})for(float Y:{-190.f,190.f}){if(Y>0&&X>600)continue;Tube(TRust,FVector(X,Y,0),FVector(X,Y,H-20),13,13,8,Steel,false);Solid(FVector(X,Y,H*.5f),FVector(26,26,H),0,TEXT("Metal"));Box(TRust,FVector(X,Y,H-34),FVector(30,30,28),Steel);}
   for(float Y:{-190.f,190.f})Box(TRust,FVector(0,Y,H-42),FVector(2*Ix,16,30),Steel,200);for(float X=-Ix+140;X<Ix;X+=280)Box(TRust,FVector(X,0,H-30),FVector(12,2*Iy,24),Mix(Steel,.8f),200);
   // Saw line: benches, blades and a half-cut trunk still on its carriage.
   for(int i=0;i<3;i++){FTurn L(*this,FVector(-520+i*520,-20+(i==1?40:0),0),0);Model(TEXT("sawbench"),FVector::ZeroVector,0,.86f,FColor(120,136,122));Solid(FVector(0,0,46),FVector(304,112,92),0,TEXT("Metal"));Stain(GBlood,FVector(60,90,0),230,200,0,Gore);Grime(GBlood,60,60,120,70,Gore,51);}
   {FTurn L(*this,FVector(-Ix,-30,0),-90);Item(IEngine);}
   {FTurn L(*this,FVector(Ix-420,-Iy,0),0);Item(IEngine);}{FTurn L(*this,FVector(-Ix+560,-Iy,0),0);Item(IWorkbench);}{FTurn L(*this,FVector(-Ix+240,-Iy,0),0);Item(IRack);}
   // Walkways: along the front, across the hall and along the back to the roof hatch.
   Catwalk(FVector(-Ix+4,-Iy+86,Z),FVector(-Ix+560,-Iy+86,Z),170,2);Catwalk(FVector(-Ix+560,-Iy+86,Z),FVector(-Ix+700,-Iy+86,Z),170,0);Catwalk(FVector(-Ix+700,-Iy+86,Z),FVector(110,-Iy+86,Z),170,2);Catwalk(FVector(110,-Iy+86,Z),FVector(290,-Iy+86,Z),170,0);Catwalk(FVector(290,-Iy+86,Z),FVector(Ix-4,-Iy+86,Z),170,2);
   Flight(FVector(-Ix+190,-Iy+251,0),0,Z,150,TRust,Steel,3,true);Deck(FVector(-Ix+635,-Iy+251,Z-5),FVector(142,160,10),TEXT("Metal"));Box(TRust,FVector(-Ix+635,-Iy+251,Z-5),FVector(142,160,10),Steel,120);Rail(FVector(-Ix+706,-Iy+176,Z),FVector(-Ix+706,-Iy+328,Z));Rail(FVector(-Ix+706,-Iy+328,Z),FVector(-Ix+566,-Iy+328,Z));
   Catwalk(FVector(200,-Iy+171,Z),FVector(200,Iy-171,Z),170,3);Catwalk(FVector(-40,Iy-86,Z),FVector(Ix-4,Iy-86,Z),170,0);Rail(FVector(-40,Iy-171,Z),FVector(112,Iy-171,Z));Rail(FVector(288,Iy-171,Z),FVector(640,Iy-171,Z));Rail(FVector(-38,Iy-171,Z),FVector(-38,Iy-6,Z));
   Ladder(FVector(562,Iy-60,Z),0,H-Z);Cache(FVector(Ix-90,Iy-80,Z));Cache(FVector(Ix-90,-Iy+90,Z));Check(FVector(200,0,Z));Check(FVector(Ix-160,-Iy+86,Z));for(float X:{-Ix+30.f,Ix-30.f,700.f})for(float Y:{-Iy+170.f})Tube(TRust,FVector(X,Y,0),FVector(X,Y,Z),7,7,6,Steel,false);
   for(int i=0;i<4;i++)Swing(FVector(-640+i*400,60-i*30,H-40),0,3.6f,.5f,[&](){for(int k=0;k<9;k++)Tube(TRust,FVector(0,0,-k*24),FVector(0,0,-k*24-18),3.4f,3.4f,5,FColor(80,66,54),false);if(i%2)Tube(TWood,FVector(-120,0,-236),FVector(120,0,-236),20,18,9,FColor(122,96,70));else Tube(TRust,FVector(0,0,-226),FVector(16,0,-250),5,3,6,FColor(80,66,54));});
   Light(FVector(-520,60,360),FColor(255,164,84),1300,5200,.9f,2);Light(FVector(620,-100,420),FColor(176,208,226),1200,4200,.9f,3);Noise(FAtmosphere::Creak,FVector(0,0,400));Noise(FAtmosphere::Drip,FVector(-400,-110,0));Heap(FVector(-400,-110,0),260,220,50,TBrick,T);
   Strew({-Ix+60,-Iy+60,Ix-60,Iy-180},.6f,60,{LSplinter,LSplinter,LRubble,LCans,LPaper});for(int i=0;i<10;i++)Stain(i%2?GDirt:GPuddle,FVector(R.FRandRange(-.4f,.4f)*W,R.FRandRange(-.36f,.2f)*D,0),R.FRandRange(200,420),R.FRandRange(160,300),R.FRandRange(0,360),FColor(20,17,13));
  }
  {
   FTurn Top(*this,FVector(0,0,H+Lift),0);for(float X:{-820.f,80.f,860.f}){Box(TBrick,FVector(X,-100,40),FVector(220,420,80),T);for(int S:{-1,1}){Quad(TGlass,FVector(X+S*110,S>0?-310:110,80),FVector(X+S*110,S>0?110:-310,80),FVector(X,S>0?110:-310,170),FVector(X,S>0?-310:110,170),FColor(24,30,34));}Solid(FVector(X,-100,85),FVector(220,420,170));}
   Rail(FVector(498,Iy-180,0),FVector(498,Iy-58,0));Rail(FVector(626,Iy-180,0),FVector(626,Iy-58,0));Cache(FVector(-900,Iy-120,0));Check(FVector(300,100,0));Stain(GPuddle,FVector(400,200,0),420,280,0,FColor(16,18,18));Strew({-W*.5+60,-D*.5+60,W*.5-60,D*.5-60},.6f,18,{LRubble,LLeaf,LCans});PlankBridge(FVector(-590,-110,48),FVector(-220,-110,48),120);
  }
  // Brick stack with a maintenance platform near the top.
  FTurn Stack(*this,FVector(-W*.5-190,D*.2f,0),0);Tube(TBrick,FVector::ZeroVector,FVector(0,0,1500),92,60,14,T,true,300);Solid(FVector(0,0,760),FVector(150,150,1520));Tube(TConcrete,FVector(0,0,1500),FVector(0,0,1530),72,72,14,FColor(120,112,104));
  for(const auto& P:Minus({{-190,-190,190,190}},{{-74,-74,74,74}})){const FVector C((P.X0+P.X1)*.5,(P.Y0+P.Y1)*.5,895),S(P.W(),P.D(),10);Deck(C,S,TEXT("Metal"));Box(TRust,C,S,FColor(104,78,58),120);}
  for(int Side=0;Side<4;Side++){FTurn Face(*this,FacePoint(Side,376,376),FaceYaw(Side));if(Side){Rail(FVector(-186,0,900),FVector(186,0,900));}else{Rail(FVector(-186,0,900),FVector(60,0,900));}Box(TRust,FVector(0,70,840),FVector(8,160,8),FColor(90,68,52),160,FRotator(0,0,-36));}
  Ladder(FVector(124,-192,0),0,900,true);Cache(FVector(0,140,900),0,2);Check(FVector(-130,0,900));Light(FVector(0,0,1580),FColor(255,40,26),2200,6000,1.4f,5);for(int k=0;k<4;k++){const float A=k*PI/2+.4f;Box(TGlow,FVector(FMath::Cos(A)*66,FMath::Sin(A)*66,1540),FVector(16,16,18),FColor(255,60,30));}
 }
 void Hall(float W,float D){
  const FColor T(206,188,178),Stone(158,152,140),Roof(86,92,100);
  FBuild B;B.W=W;B.D=D;B.Levels=2;B.Rise=340;B.Deep=Sewer;B.Hall=B.Twin=B.Mixed=B.Bare=true;B.Pane=190;B.S.To=T;B.S.Ti=FColor(142,128,108);B.S.Trim=Stone;B.S.Frame=FColor(166,160,146);B.Dark=.5f;const int Use[6]={ROffice,ROffice,RCamp,RStore,RBunk,RMess};for(int i=0;i<6;i++)B.Rooms[i]=Use[i];
  B.Ways[0][0].Add({0,230,0,270,WayArch});B.Ways[2][0].Add({0,176,0,226,WayDoor});B.Ways[1][0].Add({-D*.22f,176,0,226,WayBreach});B.Ways[3][0].Add({D*.22f,176,0,226,WayDoor});B.Ways[0][1].Add({0,180,45,240,WayBroken});B.Hatches={};
  const double End=4880-7240;B.Dig.Add({-90,End-2,90,-D*.5+24});Shafts={{-62,-1352,62,-1228}};Mouths={{-90,End-60,90,End-1}};Structure(B);Shafts.Reset();Mouths.Reset();const float H=2*B.Rise+Lift;
  {
   FTurn Front(*this,FVector(0,-D*.5,0),0);
   for(int i=0;i<4;i++){const float X=-345+i*230;Tube(TPlaster,FVector(X,-190,22),FVector(X,-190,330),28,25,14,FColor(196,190,176),false);Box(TConcrete,FVector(X,-190,12),FVector(78,78,24),Stone,300,FRotator::ZeroRotator,16);Solid(FVector(X,-190,165),FVector(58,58,330));}
   // The portico roof is a balcony below the council chamber's broken window.
   Slab({-420,-250,420,-1},B.Rise+Lift,{},TConcrete,FColor(140,136,126),TPlaster,FColor(186,180,166),34);for(int i=0;i<13;i++)Box(TPlaster,FVector(-408+i*68,-240,B.Rise+24),FVector(16,16,40),FColor(180,174,160));Trim(TPlaster,FVector(0,-240,B.Rise+46),FVector(836,24,8),FColor(186,180,166));Solid(FVector(0,-240,B.Rise+26),FVector(836,18,44));
   Box(TWood,FVector(0,-256,B.Rise-16),FVector(620,8,44),FColor(40,46,44),200);Words(FVector(0,-261,B.Rise-16),TEXT("ROCKLEDGE TOWN HALL"),32,FColor(214,190,126));Light(FVector(0,-150,280),FColor(255,168,96),900,2300,.4f,2);Curtain(-560,360,640,190,-10,FColor(150,142,120));Grime(GArt+AEvac,-560,500,170,170,FColor(150,24,16),20);Curtain(560,360,640,190,-10,FColor(150,142,120));Grime(GArt+ARun,560,500,170,170,FColor(20,18,16),20);
   Trim(TConcrete,FVector(0,-16,B.Rise),FVector(W+6,30,18),Stone);Trim(TConcrete,FVector(0,-22,H-10),FVector(W+6,44,28),Stone);for(int e:{-1,1})Sandbags(FVector(e*300,-330,0),e*12,260);Wire(FVector(-640,-330,0),FVector(-450,-380,0));Box(TConcrete,FVector(0,-130,3),FVector(860,240,6),Stone);
  }
  // Clock tower: climb inside, and the broken face looks down on the square.
  FTurn Tower(*this,FVector(0,-190,H),0);FSkin S=B.S;S.Ti=FColor(130,118,100);const float Z=300;
  for(int Side=0;Side<4;Side++){FTurn Face(*this,FacePoint(Side,400,400),FaceYaw(Side));TArray<FGap> G;if(Side==1||Side==3)G.Add({0,174,0,226,WayArch});WallRun(Side%2?352:400,Z,G,S,1);Trim(TConcrete,FVector(0,-10,Z-4),FVector(420,22,20),Stone);}
  Slab({-200,-200,200,200},Z,{{38,-70,162,48}},TWood,FColor(120,100,78),TWood,FColor(92,78,60));Ladder(FVector(100,48,0),0,Z);
  FTurn Up(*this,FVector(0,0,Z),0);
  for(int Side=0;Side<4;Side++){
   FTurn Face(*this,FacePoint(Side,400,400),FaceYaw(Side));TArray<FGap> G;if(Side==0)G.Add({-60,170,45,250,WayBreach});WallRun(Side%2?352:400,330,G,S,1);
   {FTurn C(*this,FVector(0,-3,165),0);if(Side){Tube(TLit,FVector::ZeroVector,FVector(0,-5,0),118,118,24,FColor(120,84,40));}Tube(TMetal,FVector::ZeroVector,FVector(0,-9,0),130,124,24,FColor(60,54,44),false);
    for(int k=0;k<12;k++){const float A=k*PI/6;if(!Side&&k>5&&k<11)continue;Box(TDark,FVector(FMath::Sin(A)*100,-7,FMath::Cos(A)*100),FVector(6,3,20),FColor(14,12,10),200,FRotator(-FMath::RadiansToDegrees(A),0,0));}if(Side){Box(TDark,FVector(-22,-9,14),FVector(8,3,58),FColor(12,10,10),200,FRotator(58,0,0));Box(TDark,FVector(-33,-10,18),FVector(6,3,94),FColor(12,10,10),200,FRotator(61,0,0));}}
   Trim(TConcrete,FVector(0,-12,326),FVector(430,28,24),Stone);Quad(TShingle,FVector(-224,-25,330),FVector(224,-25,330),FVector(0,200,800),FVector(0,200,800),Roof,260);
  }
  Tube(TMetal,FVector(-90,120,40),FVector(-60,120,40),60,60,16,FColor(110,92,54));Tube(TMetal,FVector(-90,110,100),FVector(-76,110,100),36,36,12,FColor(120,100,60));Solid(FVector(-80,120,70),FVector(50,120,140),0,TEXT("Metal"));Cache(FVector(-130,-120,0),1,2);Check(FVector(-60,-60,0));Noise(FAtmosphere::Creak,FVector(0,0,120));Light(FVector(-40,0,220),FColor(255,160,80),620,1500,.8f,1);
 }
 void Lot(const FTownLot& L){
  R.Initialize(L.Seed);F=FTransform(FRotator(0,L.Yaw,0),FVector(L.C,0));
  const bool Turned=FMath::RoundToInt(L.Yaw/90)%2!=0;const float W=2*(Turned?L.H.Y:L.H.X),D=2*(Turned?L.H.X:L.H.Y);
  switch(L.Kind){case LShop:Shop(L,W,D);break;case LHouse:House(L,W,D);break;case LMill:Mill(W,D);break;case LChurch:Church(W,D);break;case LHall:Hall(W,D);break;case LHospital:Hospital(W,D);break;default:Shed();}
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
  for(int S:{-1,1})Box(TWood,FVector(S*122,0,170),FVector(18,18,340),FColor(108,82,58),150);
  Tube(TWood,FVector(-140,0,228),FVector(140,0,228),11,11,8,FColor(120,92,64));Tube(TWood,FVector(-26,0,228),FVector(26,0,228),16,16,8,FColor(150,132,100),false);
  Tube(TWood,FVector(0,14,228),FVector(0,14,142),2,2,5,FColor(150,132,100),false);Tube(TWood,FVector(0,14,112),FVector(0,14,142),15,19,9,FColor(104,78,54));
  Tube(TMetal,FVector(140,0,228),FVector(164,0,228),3,3,5,FColor(60,58,54));Tube(TMetal,FVector(164,0,228),FVector(164,0,186),3,3,5,FColor(60,58,54));
  Gable(TWood,270,250,332,92,16,FColor(122,100,74),FColor(120,108,104));
  F=T.Old;F=FTransform(P)*F; // the shaft is square to the world and falls through to the drain under the square
  for(int s:{-1,1}){Solid(FVector(s*102,0,52),FVector(74,278,104));Solid(FVector(0,s*102,52),FVector(130,74,104));}Pit({-62,-62,62,62});
  for(int s=0;s<4;s++){FTurn W(*this,FacePoint(s,124,124),FaceYaw(s)+180);Box(TCobble,FVector(0,2,-4),FVector(126,4,210),FColor(110,106,96),200);Grime(GMoss,0,0,120,180,Mould);}
  Noise(FAtmosphere::Drip,FVector(0,0,-300));Entry(FVector(0,-150,-316));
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
   for(int k=0;k<6;k++){const float Lean=R.FRandRange(0,80);for(int j=0;j<2;j++){ // gone soft, some rolled away
    if((i*5+k*3+j*7+int(Lean))%5==0)continue;const float S=6.6f+(int(Lean)+j*3)%4*.7f,A=Lean*.08f+j*3;const FVector C(-125+i*72+(k%3)*17+FMath::Cos(A)*2,-34+(k/3)*32+j*16+FMath::Sin(A)*2,102+S*.6f+(j&&k%3==1?7:0));const FColor K=(k+j+i)%4==0?Mix(Fruit,.45f):Fruit;
    const float Rr[]={.30f,.82f,1.f,.80f,.22f},Zz[]={-.92f,-.5f,.05f,.62f,.9f};for(int q=0;q<4;q++)Tube(TPlaster,C+FVector(0,0,Zz[q]*S),C+FVector(0,0,Zz[q+1]*S),Rr[q]*S,Rr[q+1]*S,8,K,q==3,60);}}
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
   {const float Roll=R.FRand();const TCHAR* Stone=Roll<.26f?TEXT("grave_cross"):Roll<.36f?TEXT("grave_spire"):TEXT("grave_slab");Model(Stone,FVector(0,0,-3),180,H/98,S,Lean);if(R.FRand()<.2f)Model(TEXT("candlestick"),FVector(20,-26,6),0,.5f);}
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
  {const FString Name=TEXT("ROCKLEDGE");for(int i=0;i<Name.Len();i++){FTurn L(*this,FVector::ZeroVector,(i-(Name.Len()-1)*.5f)*-13.5f);Words(FVector(0,-216.5f,1178),Name.Mid(i,1),84,FColor(208,196,170));}}
  Tube(TGlow,FVector(0,0,1480),FVector(0,0,1504),9,6,10,FColor(255,44,24));Light(FVector(0,0,1540),FColor(255,44,24),1500,3000,1.2f,5);
Solid(FVector(0,0,1110),FVector(330,330,400));
  for(const auto& Q:Minus({{-345,-345,345,345}},{{-165,-165,165,165}})){const FVector C((Q.X0+Q.X1)*.5,(Q.Y0+Q.Y1)*.5,907),S(Q.W(),Q.D(),10);Deck(C,S,TEXT("Metal"));Box(TRust,C,S,FColor(96,74,56),120);}
  for(int s=0;s<4;s++){FTurn W(*this,FacePoint(s,682,682),FaceYaw(s));Rail(FVector(-338,0,912),FVector(s?338:-60,0,912));if(!s)Rail(FVector(60,0,912),FVector(338,0,912));}Ladder(FVector(0,-348,0),0,912,true);Cache(FVector(0,255,912),1,2);Check(FVector(-255,0,912));Stain(GArt+AStayLit,FVector(-240,-250,912),150,150,0,FColor(190,180,150));
 }
 // Drains ring the inner town and join the four landmark cellars.
 static const TArray<FVector>& Lids(){static const TArray<FVector> L={{-4700,1900,0},{-4700,-1250,0},{4700,-1000,0},{4700,2400,0},{-2500,4700,0},{1250,-4700,0},{-2750,-4700,0},{3500,4700,0}};return L;}
 static bool NearLid(double X,double Y){for(const auto& P:Lids())if(FVector2D::Distance(FVector2D(P),FVector2D(X,Y))<520)return true;return false;}
 void Drains(){
  R.Initialize(3131);FSkin S;S.Out=TBrick;S.To=FColor(104,96,86);TGuardValue<int> G(Band,1);TArray<FRoomRect> Rooms;
  for(int e:{-1,1}){Rooms.Add({-4880,e*4700.-180,4880,e*4700.+180});Rooms.Add({e*4700.-180,-4880,e*4700.+180,4880});for(int f:{-1,1})Rooms.Add({e*4700.-430,f*4700.-430,e*4700.+430,f*4700.+430});}
  // Overflow chambers off the straight runs give somewhere to loop, hide and be ambushed.
  Rooms.Add({-5300,-200,-4880,400});Rooms.Add({4880,700,5300,1350});Rooms.Add({-900,4880,-200,5160});Rooms.Add({-700,-5160,100,-4880});
  for(const auto& P:Lids())Shafts.Add({P.X-66,P.Y-118,P.X+66,P.Y});
  Mouths={{-4940,-2780,-4879,-2590},{-4940,2610,-4879,2790},{4879,-2550,4940,-2360},{2385,4879,2565,4940}};Burrow(Rooms,-Sewer,244,S,TConcrete,FColor(84,82,74));Shafts.Reset();Mouths.Reset();
  for(const auto& P:Lids()){Manhole(P,0,Sewer);Check(FVector(P.X,P.Y-190,-Sewer));}
  FTurn Down(*this,FVector(0,0,-Sewer),0);
  for(int Axis:{0,1})for(int e:{-1,1}){
   FTurn T(*this,Axis?FVector(e*4700,0,0):FVector(0,e*4700,0),Axis?90:0);
   for(double X=-4200;X<4200;X+=700){
    Quad(TWater,FVector(X,-62,1.2),FVector(X+700,-62,1.2),FVector(X+700,62,1.2),FVector(X,62,1.2),FColor(70,80,62));for(int s:{-1,1}){Box(TConcrete,FVector(X+350,s*66,2),FVector(700,9,4),FColor(96,92,82));Tube(TRust,FVector(X,s*166,190+s*14),FVector(X+700,s*166,190+s*14),s>0?13:8,s>0?13:8,8,FColor(98,72,54),false);}
    for(int s:{-1,1})Box(TBrick,FVector(X+40,s*172,122),FVector(46,18,244),FColor(120,108,96));Box(TBrick,FVector(X+40,0,232),FVector(46,340,24),FColor(120,108,96));
    const FVector P(X+R.FRandRange(120,600),R.FRandRange(-110,110),0);const float Roll=R.FRand();
    if(Roll<.16f)Heap(P,220,200,60,TBrick,S.To);else if(Roll<.3f)Shroud(P,R.FRandRange(0,360));else if(Roll<.44f)Skeleton(P,R.FRandRange(0,360));else if(Roll<.52f){Crate(FVector(P.X,130,0),58,12);Drop(LCans,P);}
    if(R.FRand()<.2f){Box(TGlow,FVector(P.X,164,206),FVector(30,10,12),FColor(150,40,20));Light(FVector(P.X,130,190),R.FRand()<.6f?FColor(255,70,40):FColor(150,220,190),820,2300,1.1f,1+R.RandRange(0,2));}
    Noise(FAtmosphere::Drip,P);Strew({X,-160,X+700,160},.6f,5,{LRubble,LPaper,LCans,LBone});for(int i=0;i<2;i++)Stain(i?GMold:R.FRand()<.4f?GBlood:GPuddle,FVector(X+R.FRandRange(0,700),R.FRandRange(-120,120),1.2f),R.FRandRange(180,380),R.FRandRange(120,240),R.FRandRange(0,360),i?Mould:FColor(20,22,14));
   }
  }
  // Every main has its own painted line, and every way up says where it comes out.
  static const FColor Line[]={FColor(168,44,30),FColor(196,150,40),FColor(60,104,150),FColor(70,130,84)};
  for(int Axis:{0,1})for(int e:{-1,1}){FTurn T(*this,Axis?FVector(e*4700,0,0):FVector(0,e*4700,0),Axis?90:0);const FColor C=Line[Axis*2+(e>0)];for(double X=-4200;X<4200;X+=700)for(int s:{-1,1}){if(R.FRand()<.12f)continue;FTurn W(*this,FVector(X+350,s*179.4f,0),s>0?0:180);Quad(TPeel,FVector(-316,0,96),FVector(316,0,96),FVector(316,0,110),FVector(-316,0,110),C,200);}}
  {static const TCHAR* Up[]={TEXT("CHURCH ROAD"),TEXT("HOSPITAL GATE"),TEXT("MILL ROAD"),TEXT("WEST SHOPS"),TEXT("NORTH MAIN"),TEXT("SOUTH MAIN"),TEXT("MARKET"),TEXT("FOUNDERS SQUARE")};const auto& L=Lids();
   for(int i=0;i<L.Num();i++){const bool Along=FMath::Abs(L[i].X)>4600;FTurn T(*this,FVector(L[i].X+(Along?179:0),L[i].Y+(Along?-215:179),0),Along?-90:0);FOwn Own(*this,FVector::ZeroVector);Board(FVector(0,0,150),Up[i],21,FColor(224,214,186),FColor(34,58,52),TMetal,TEXT("WAY UP"),SFresh);Light(FVector(0,-150,206),FColor(150,190,255),720,2000,1.1f);}}
  if(!Blind&&!Baking()&&Air.IsValid()){ // storm water comes through every minute and a half
   auto Flow=Part<USceneComponent>(Root,FVector(0,0,-Sewer));TMap<int32,FBatch> Loose;{const FTransform Old=F;F=FTransform::Identity;Into=&Loose;for(int e:{-1,1}){Quad(TWater,FVector(-4880,e*4700-179,0),FVector(4880,e*4700-179,0),FVector(4880,e*4700+179,0),FVector(-4880,e*4700+179,0),FColor(66,74,58));for(int f:{-1,1})Quad(TWater,FVector(e*4700-179,f>0?180:-4520,0),FVector(e*4700+179,f>0?180:-4520,0),FVector(e*4700+179,f>0?4520:180,0),FVector(e*4700-179,f>0?4520:180,0),FColor(66,74,58));}Into=nullptr;F=Old;}
   for(auto& Pair:Loose)if(auto M=Pair.Value.Draw(Flow,Layer(Pair.Key),FVector::ZeroVector,0,false,Paint(Pair.Key)))M->SetCastShadow(false);
   Flow->SetVisibility(false,true);TWeakObjectPtr<USceneComponent> Wf(Flow);
   Air->Live.Add([Wf,Told=false,Seen=false](AField* S,const FVector& Eye,float) mutable{if(!Wf.IsValid())return;const float C=FMath::Fmod(S->GetWorld()->GetTimeSeconds(),92.f);const bool Under=Eye.Z<-60;if(C<60)Told=false;
    if(C>62&&!Told){Told=true;if(Under)if(auto K=MapSound(TEXT("Shift")))UGameplayStatics::SpawnSoundAtLocation(S,K,Eye+FVector(900,0,0),FRotator::ZeroRotator,.7f,.7f,0,FAtmosphere::Spatial(S,3000));}
    const float H=34*FMath::SmoothStep(65.f,71.f,C)*(1-FMath::SmoothStep(82.f,91.f,C));const bool Show=Under&&H>1.4f;if(Show!=Seen){Seen=Show;Wf->SetVisibility(Show,true);}if(Show)Wf->SetRelativeLocation(FVector(0,0,-Sewer+H+1.2f*FMath::Sin(C*2.3f)));});
  }
  // Corner cisterns: pillars, deeper water and whoever tried to live down here.
  for(int e:{-1,1})for(int f:{-1,1}){
   FTurn T(*this,FVector(e*4700,f*4700,0),0);for(int a:{-1,1})for(int b:{-1,1}){Tube(TBrick,FVector(a*225,b*225,0),FVector(a*225,b*225,250),44,40,10,S.To,false);Solid(FVector(a*225,b*225,122),FVector(76,76,244));}
   if(e*f>0){Dress({-430,-430,430,430},RCamp,{{-190,-430,190,430},{-430,-190,430,190}},8);BurnBarrel(FVector(330,330,0),true);Cache(FVector(-340,330,0),0,2);}else{Quad(TWater,FVector(-420,-420,2),FVector(420,-420,2),FVector(420,420,2),FVector(-420,420,2),FColor(60,70,54));for(int i=0;i<4;i++)Shroud(FVector(R.FRandRange(-360,360),R.FRandRange(-360,360),2),R.FRandRange(0,360));Cache(FVector(340,-330,0),1,2);Light(FVector(0,0,210),FColor(150,214,180),760,2100,1.2f,3);Noise(FAtmosphere::Flies,FVector::ZeroVector);}
   Check(FVector(0,330,0));
  }
  Cache(FVector(-5180,100,0),2,1);Cache(FVector(5180,1020,0),0,1);Cache(FVector(-550,5080,0),1,1);Cache(FVector(-300,-5090,0),2,1);Dress({-5290,-190,-4900,390},RStore,{{-4990,-190,-4880,390}},4);Dress({4900,710,5290,1340},RCamp,{{4880,710,4990,1340}},4);
  for(FVector P:{FVector(-5290,100,130),FVector(5290,1000,130)}){FTurn T(*this,P,P.X<0?90:-90);Grime(GArt+(P.X<0?AWater:ABelow),0,0,190,190,Gore,2);}
 }
 // Clearings in the woodland: three failed camps, a hunting stand and a crash.
 void Camps(){
  R.Initialize(808);
  for(int i=0;i<3;i++){const auto& C=TownCamps[i==2?3:i];const FVector P((C.X0+C.X1)*.5,(C.Y0+C.Y1)*.5,0);for(int k=0;k<3;k++){FTurn T(*this,P+FVector(FMath::Cos(k*2.1f+.5f)*300,FMath::Sin(k*2.1f+.5f)*280,0),k*120+R.FRandRange(0,60));Tent();}BurnBarrel(P,i!=1);Crate(P+FVector(90,-70,0),62,20);Strew(C,.8f,22,{LCans,LPaper,LLeaf,LWeed,LSplinter,LBone});Stain(GDrag,P+FVector(120,60,.6),160,320,40,Gore);Stain(GBlood,P+FVector(160,150,.6),260,240,0,Gore);Skeleton(P+FVector(190,-190,.6),70);Noise(i?FAtmosphere::Radio:FAtmosphere::Flies,P);Cache(P+FVector(-110,120,0),i%3,0);}
  {
   const auto& C=TownCamps[2];FTurn T(*this,FVector((C.X0+C.X1)*.5,(C.Y0+C.Y1)*.5,0),0);const float Z=420;const FColor K(112,90,66);TGuardValue<int> G(Band,1);
   for(int a:{-1,1})for(int b:{-1,1}){Tube(TWood,FVector(a*186,b*186,0),FVector(a*150,b*150,Z+250),13,10,7,K,false);Solid(FVector(a*176,b*176,110),FVector(28,28,220),0,TEXT("Wood"));}for(int s=0;s<4;s++){FTurn W(*this,FacePoint(s,340,340),FaceYaw(s));Box(TWood,FVector(0,0,200),FVector(460,8,14),K,160,FRotator(s%2?44:-44,0,0));if(s)Rail(FVector(-168,6,Z),FVector(168,6,Z),K,TWood);else{Rail(FVector(-168,6,Z),FVector(56,6,Z),K,TWood);}Box(TWood,FVector(0,6,Z+34),FVector(s?336:210,6,58),Shade(K),160);}
   Slab({-170,-170,170,170},Z,{},TWood,K,TWood,Mix(K,.7f));Box(TRust,FVector(0,0,Z+262),FVector(400,390,7),FColor(100,82,66),200,FRotator(4,0,0));Ladder(FVector(112,-174,0),0,Z);Cache(FVector(-110,110,Z));Check(FVector(0,40,Z));Drop(LCans,FVector(60,90,Z));Grime(GArt+AStayLit,0,90,120,120,FColor(180,170,150),190);
  }
  {const auto& C=TownCamps[4];FTurn T(*this,FVector((C.X0+C.X1)*.5,(C.Y0+C.Y1)*.5,0),24);Coach(FVector(0,40,0),0,860,FColor(150,112,40),TEXT("COUNTY SCHOOLS"),true);Stain(GTyre,FVector(-720,40,.6),240,900,90,FColor(16,14,12));Cache(FVector(-330,0,46));Noise(FAtmosphere::Creak,FVector(0,0,120));Entry(FVector(-560,40,0));}
 }
 static constexpr double DepotX=7440,DepotY=-3420;
 void Guide(FVector P){
  static const TCHAR* Names[]={TEXT(""),TEXT("FOUNDERS SQUARE"),TEXT("MARKET"),TEXT("CHURCH"),TEXT("TIMBER MILL"),TEXT("HOSPITAL")};static const FColor Backs[]={FColor(0,0,0),FColor(110,82,34),FColor(120,40,28),FColor(58,54,104),FColor(136,66,22),FColor(36,92,112)};
  TArray<int> Order{1,2,3,4,5};Order.Sort([&](int A,int B){return FVector2D::Distance(QuarterMid[A],FVector2D(P))<FVector2D::Distance(QuarterMid[B],FVector2D(P));});
  float Z=222;for(int k=0;k<3;k++){const FVector To(QuarterMid[Order[k]],0);if(FVector::Dist2D(To,P)<700)continue;Pointer(P,To,Names[Order[k]],FColor(226,218,196),Backs[Order[k]],Z);Z+=45;}
  if(FVector::Dist2D(P,FVector(DepotX,DepotY,0))<9000)Pointer(P,FVector(DepotX,DepotY,0),TEXT("SUPPLY DEPOT"),FColor(210,240,200),FColor(36,84,50),Z);
  if(FVector::Dist2D(P,FVector(DepotX,DepotY,0))<9000)Z+=45;const auto Shop_=[&](const FTownRect& A,const TCHAR* Name,FColor Back){const FVector To((A.X0+A.X1)*.5,(A.Y0+A.Y1)*.5,0);if(FVector::Dist2D(P,To)<9500){Pointer(P,To,Name,FColor(236,230,210),Back,Z);Z+=45;}};Shop_(TownArmory,TEXT("ARMORY"),FColor(30,54,112));Shop_(TownClinic,TEXT("PHARMACY"),FColor(20,104,86));
 }
 // Standing water deep enough to splash in, with what floated there.
 void Flood(FVector P,float W,float D){
  FTurn T(*this,P,0);Deck(FVector(0,0,0),FVector(W*.7f,D*.7f,9),TEXT("Water"));FOwn Own(*this,FVector::ZeroVector);const float Seed=R.FRandRange(0,900);
  Drape(TWater,28,3,[&](int i,int j){const double A=-(i%28)*2*PI/28,Q=j/3.,E=Q*(1+.42*Rough(FMath::Cos(A)*70+Seed,FMath::Sin(A)*70,46));return FVector(FMath::Cos(A)*W*.5*E,FMath::Sin(A)*D*.5*E,5.4-Q*1.2);},FColor(56,64,62),420);
  for(int i=0;i<5;i++)Model(i%2?TEXT("trashbag"):TEXT("carton"),FVector(R.FRandRange(-.34f,.34f)*W,R.FRandRange(-.34f,.34f)*D,-14),R.FRandRange(0,360),1,Worn(),FRotator(R.FRandRange(-20,20),0,R.FRandRange(-20,20)));Model(TEXT("branch_a"),FVector(W*.2f,-D*.24f,-4),R.FRandRange(0,360),1.6f,Worn());
  for(int i=0;i<10;i++)Drop(i%2?LLeaf:LPaper,FVector(R.FRandRange(-.4f,.4f)*W,R.FRandRange(-.4f,.4f)*D,5.6f));Prop(TEXT("barrier_striped"),FVector(-W*.24f,D*.5f+30,0),R.FRandRange(-14,14),1,Worn());Prop(TEXT("barrier"),FVector(W*.2f,-D*.5f-30,0),R.FRandRange(-14,14),1,Worn());
  Noise(FAtmosphere::Drip,FVector(0,0,4));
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
  // The county line: yards between and behind the last row of buildings, the verge past the blockades, and a wooded
  // bank beyond it. Without them the gaps between those buildings looked out on nothing.
  const auto Belt=[&](double A,double B,int M,FColor C){Ground({-B,A,B,B},M,.6f,C,420);Ground({-B,-B,B,-A},M,.6f,C,420);Ground({A,-A,B,A},M,.6f,C,420);Ground({-B,-A,-A,A},M,.6f,C,420);};
  Belt(11400,12000,TYard,FColor(190,190,184));Belt(12000,12700,TForest,FColor(116,112,98));
  const auto Bank=[](double A,double V){
   const double D=12680+9000*V*V+300*V;const FVector2D P(FMath::Cos(A),FMath::Sin(A));const double K=D/FMath::Max(FMath::Abs(P.X),FMath::Abs(P.Y)),X=P.X*K,Y=P.Y*K;
   return FVector(X,Y,FMath::SmoothStep(0.,.42,V)*(150+420*V+900*V*V)*(1+.5*Rough(X,Y,2600)+.22*Rough(X,Y,700)));};
  {TGuardValue<int> Horizon(Band,3);Drape(TForest,320,24,[&](int i,int j){return Bank(-(i%320)*2*PI/320,double(j)/24)-FVector(0,0,j?0:4);},FColor(104,102,88),420);}
  // The town's own pines, thick along the foot of the bank and thinner towards the crest.
  if(!Blind&&!Baking()&&BlackwoodPineMeshes().Num()==3){
   FRandomStream Own(61207);TArray<FTransform> Pines[3];
   for(int i=0;i<330;i++){const double A=Own.FRandRange(0,2*PI),V=.03+.8*FMath::Pow(Own.FRand(),1.5f);const int k=i%3;const FBox Box3=BlackwoodPineMeshes()[k]->GetBoundingBox();const double S=Own.FRandRange(720,1300)/Box3.GetSize().Z;const FVector P=Bank(A,V);
    Pines[k].Add(FTransform(FRotator(0,Own.FRandRange(0,360),0),P-FVector(0,0,Box3.Min.Z*S+14),FVector(S)));}
   for(int k=0;k<3;k++){auto H=NewObject<UHierarchicalInstancedStaticMeshComponent>(Field);H->SetupAttachment(Root);H->SetStaticMesh(BlackwoodPineMeshes()[k]);H->SetCollisionEnabled(ECollisionEnabled::NoCollision);H->SetCastShadow(false);H->RegisterComponent();H->AddInstances(Pines[k],false);}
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
    {const bool On=R.FRand()<(Quarter(P.X,P.Y)==QHomes?.52f:.74f);if(!Reserved(P.X,P.Y))Lamp(P,Axis?(S>0?-90:90):(S>0?0:180),On,QuarterGlow(P.X,P.Y));}
    // Kerbside life on the other pavement.
    const double Other=Road0-S*(Kerb-46);const FVector Q=Axis?FVector(Other,At+R.FRandRange(-240,240),0):FVector(At+R.FRandRange(-240,240),Other,0);
    const float Roll=R.FRand(),Yaw=Axis?90:0;
    if(Reserved(Q.X,Q.Y)||NearLid(Q.X,Q.Y)||TownHospital.Has(Q.X,Q.Y,40))continue;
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
  // Checkpoints, abandoned traffic and standing water on every road.
  Checkpoint(FVector(-4700,-5600,0),0);Checkpoint(FVector(5600,4700,0),90);Checkpoint(FVector(-400,6350,0),180);Checkpoint(FVector(-6500,-400,0),-90);
  Coach(FVector(-60,5150,0),-62,940,FColor(168,124,44),TEXT("ROCKLEDGE COUNTY SCHOOLS"),true);Coach(FVector(6500,-760,0),14,620,FColor(172,170,158),TEXT("AMBULANCE"),true);Coach(FVector(-900,-8700,0),76,820,FColor(92,102,84),TEXT("EVACUATION 7"),false);Coach(FVector(-9200,-880,0),-9,760,FColor(92,102,84),TEXT("EVACUATION 3"),false);
  for(int Axis:{0,1})for(int k=0;k<7;k++)for(double A=-11200;A<11200;A+=560){
   const double Road0=Axis?TownX[k]:TownY[k],Half=TownSetback(Road0);if(FMath::Abs(Road0)<TownWoods&&FMath::Abs(A)<TownWoods+200)continue;
   const double O=Road0+R.FRandRange(-1,1)*(Half-60),U=A+R.FRandRange(-240,240);const FVector P=Axis?FVector(O,U,3):FVector(U,O,3);const float Roll=R.FRand();
   if(Roll<.46f)Stain(GPuddle,P,R.FRandRange(200,560),R.FRandRange(160,380),R.FRandRange(0,360),FColor(20,21,21));else if(Roll<.56f)Stain(GTyre,P,220,R.FRandRange(500,900),(Axis?0:90)+R.FRandRange(-24,24),FColor(12,12,12));else if(Roll<.63f)Stain(R.FRand()<.5f?GDrag:GBlood,P,R.FRandRange(130,240),R.FRandRange(200,420),R.FRandRange(0,360),Gore);else if(Roll<.8f)Stain(GCrack,P,R.FRandRange(240,460),R.FRandRange(240,460),R.FRandRange(0,360),FColor(20,20,20));else Stain(GMoss,P,R.FRandRange(160,360),R.FRandRange(120,260),R.FRandRange(0,360),Mould);
   static const int Kinds[]={LPaper,LLeaf,LCans,LRubble,LLeaf,LShard,LSplinter,LPaper,LBone};for(int i=0;i<3;i++)Drop(Kinds[R.RandRange(0,i==2?8:6)],P+FVector(R.FRandRange(-320,320),R.FRandRange(-320,320),0));
   if(R.FRand()<.03f)Shroud(P+FVector(120,60,0),R.FRandRange(0,360));
  }
  // Rain runs down both gutters to the drains.
  for(int Axis:{0,1})for(int k=0;k<7;k++)for(int S:{-1,1})for(double A=-11300;A<11300;A+=470){
   const double Road0=Axis?TownX[k]:TownY[k],E0=Road0+S*(TownSetback(Road0)-252);if(Busy(A+235,Axis?TownY:TownX,10)||(FMath::Abs(Road0)<TownWoods&&FMath::Abs(A+235)<TownWoods+260))continue;
   const FVector P=Axis?FVector(E0,A+235,3.7):FVector(A+235,E0,3.7);if(NearLid(P.X,P.Y))continue;FTurn T(*this,P,Axis?90:0);const double In=S*(Axis?-1:1)*-1.;
   Quad(TWater,FVector(-236,-18,0),FVector(236,-18,0),FVector(236,18,0),FVector(-236,18,0),FColor(52,58,58),220);Box(TConcrete,FVector(0,-In*22,1),FVector(470,9,9),FColor(116,114,108),260,FRotator::ZeroRotator,16);
   if(R.FRand()<.2f){Quad(TDark,FVector(-34,-19,.4),FVector(34,-19,.4),FVector(34,19,.4),FVector(-34,19,.4),FColor(5,5,5));for(int i=0;i<7;i++)Box(TRust,FVector(-30+i*10,0,1),FVector(4,40,3),FColor(70,58,48),120,FRotator::ZeroRotator,16);if(R.FRand()<.4f)Drop(LLeaf,FVector(-50,0,.6f));}
  }
  // Low ground where the drains have given up.
  struct FLow {FVector P;float W,D;};for(const FLow& L:{FLow{{-4700,-7300,0},880,1700},FLow{{4700,-7000,0},860,1500},FLow{{8200,-2500,0},880,1800},FLow{{-8700,2500,0},860,1700},FLow{{2300,8200,0},1900,860},FLow{{-2600,-8200,0},1700,840},FLow{{-8700,-6300,0},840,1300},FLow{{8200,6300,0},840,1300}})Flood(L.P,L.W,L.D);
  // A post at each crossing names the nearest landmarks.
  for(double X:{-8700.,-4700.,-400.,4700.,8200.})for(double Y:{-8200.,-4700.,-400.,4700.,8200.}){if(TownInWoods(X,Y))continue;const FVector P(X+TownSetback(X)-60,Y+TownSetback(Y)-60,0);if(!Reserved(P.X,P.Y))Guide(P);}
  for(FVector P:{FVector(-3500,-760,0),FVector(3500,-760,0),FVector(-760,3500,0),FVector(-760,-3500,0)}){const bool ByPub=P.Y==3500;TGuardValue<int> Own(SetBin,ByPub?15:SetBin);Guide(ByPub&&Tale()?FVector(-470,3330,0):P);} // the pub of the story stands where the third post was; a batch of its own keeps the baked street the same for both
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
  {FTurn T(*this,FVector(2475,5290,0),0);for(int S:{-1,1})Box(TWood,FVector(S*250,0,170),FVector(20,20,340),FColor(90,72,54));Box(TWood,FVector(0,0,318),FVector(560,12,58),FColor(72,60,48));Words(FVector(0,-6.4f,318),TEXT("FOUNDERS SQUARE"),42,FColor(214,194,150));Words(FVector(0,6.4f,318),TEXT("FOUNDERS SQUARE"),42,FColor(214,194,150),180);for(int e:{-1,1})Box(TWood,FVector(0,0,318+e*31),FVector(580,18,8),FColor(58,48,38));for(int S:{-1,1})Solid(FVector(S*250,0,170),FVector(24,24,340));}
  for(int k=0;k<4;k++){const float A=k*PI/2+PI/4;Festoon(FVector(2475,5950,430),FVector(2475+FMath::Cos(A)*860,5980+FMath::Sin(A)*700,k>1?392:392),FColor(255,186,104),14,k!=2);}
  {const FVector S(2475,6640,0);Model(TEXT("statue"),S,180,1.15f,FColor(170,176,168));Box(TConcrete,S+FVector(0,0,-4),FVector(270,270,30),FColor(128,124,114));Solid(S+FVector(0,0,120),FVector(200,200,240));}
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
   for(int s:{0,1}){FTurn Q(*this,FVector(0,s?164:-164,0),s*180);Board(FVector(0,0,318),TEXT("ROCKLEDGE MARKET"),38,FColor(226,200,150),FColor(96,40,30),TWood,s?TEXT("OPEN AT FIRST LIGHT"):TEXT("FRESH EVERY DAY"));}
   Crate(FVector(-60,-10,0),84,12);Crate(FVector(36,14,0),70,-9);Barrel(FVector(118,-20,0));}
  for(FVector P:{FVector(-4120,-7560,0),FVector(-2300,-5330,0),FVector(-4120,-5330,0),FVector(-2300,-7560,0)})Lamp(P,P.X<-3200?-90:90,true);
  for(int Row=0;Row<4;Row++)Festoon(FVector(-4060,-7200+Row*500,372),FVector(-2470,-7200+Row*500+(Row%2?60:-60),372),FColor(255,138,62),20,Row!=1);
  for(int Row=0;Row<4;Row++)for(double X:{-4060.,-2470.}){const FVector P(X,-7200+Row*500+(X>-3000?(Row%2?60:-60):0),0);Tube(TWood,P,P+FVector(0,0,340),5,4,7,FColor(92,74,56));Solid(P+FVector(0,0,120),FVector(14,14,240),0,TEXT("Wood"));}
  // Churchyard.
  Graves();
  for(int S:{-1,1}){Fence(FVector(-6700+S*1500,760,0),FVector(-6700+S*1500,4190,0),true,true);}
  Fence(FVector(-8200,760,0),FVector(-6520,760,0),true,true);Fence(FVector(-5580,760,0),FVector(-5200,760,0),true);Fence(FVector(-8200,4190,0),FVector(-5200,4190,0),true,true);
  Quad(TCobble,FVector(-6150,750,2.5),FVector(-5950,750,2.5),FVector(-5950,1700,2.5),FVector(-6150,1700,2.5),FColor(170,166,158),300);
  Lamp(FVector(-6240,1200,0),-90,true);Lamp(FVector(-6600,3700,0),180,true);
  // Mill yard.
  WaterTower(FVector(5700,-3750,0));
  for(int i=0;i<3;i++){const FVector P(6350+i*330,-3950,0);Tube(TMetal,P,P+FVector(0,0,620),130,130,16,FColor(140,138,130),false);Tube(TMetal,P+FVector(0,0,620),P+FVector(0,0,740),138,14,16,FColor(112,104,96));Solid(P+FVector(0,0,310),FVector(230,230,620));}
  for(int i=0;i<3;i++){ // stacked logs
   const FVector P(6250+i*360,-3240,0);for(int k=0;k<3;k++)Model(TEXT("log_big"),P+FVector(k<2?(k?41:-41):0,k*9-9,k<2?-2:67),90+(k==1?180:0),.82f,Worn());
   Solid(P+FVector(0,0,60),FVector(160,344,120));
  }
  Noise(FAtmosphere::Creak,FVector(5700,-3750,700));Lamp(FVector(5400,-3000,0),-90,true,FColor(255,118,34));Lamp(FVector(7560,-3960,0),90,true,FColor(255,118,34));Depot(FVector(DepotX,DepotY,0),-90,TEXT("MILL YARD"));
  for(FVector P:{FVector(5320,-2700,90),FVector(7600,-2960,90),FVector(5290,-1820,90)})Clutter(FVector(P.X,P.Y,0),P.Z);
 }
 // ---- the two shops at the ends of the town --------------------------------------------------
 // Nothing else lies out there, so each is a small landmark with a light of its own above the roofs. Both stay open all night.
 // Every side has a way through: nobody can be cornered at the counter.
 void Gunroom(){ // the sheriff's garage, north of the square behind the town hall
  R.Initialize(5150);Ground({TownArmory.X0+60,8700,TownArmory.X1-60,TownArmory.Y1-60},TAsphalt,1.6f,FColor(136,136,138),600);
  FTurn Site(*this,FVector((TownArmory.X0+TownArmory.X1)*.5,9600,0),0);
  const FColor Brick_(158,138,126),Steel(84,92,96),Gold(206,164,72),Navy(26,38,62),Blue(70,130,255);const float W=1360,D=760,H=460;
  {
   FTurn House_(*this,FVector(0,170,0),0);const float Iy=D*.5f-24,Ix=W*.5f-24;
   FBuild B;B.W=W;B.D=D;B.Levels=1;B.Rise=H;B.Roof=2;B.Bare=true;B.Pane=250;B.S.To=Brick_;B.S.In=TPeel;B.S.Ti=FColor(138,146,134);B.S.Trim=FColor(150,146,134);B.S.Frame=FColor(58,68,74);B.FloorM=TConcrete;B.FloorT=FColor(118,116,108);B.Rooms[0]=RNone;B.Dark=1;B.Lit=0;B.Boarded=.3f;
   for(int e:{-1,1}){B.Ways[0][0].Add({e*340.f,300,0,310,WayArch});B.Ways[2][0].Add({e*480.f,180,0,232,WayArch});}B.Ways[1][0].Add({-130,176,0,226,WayBreach});
   Structure(B);FTurn Raise(*this,FVector(0,0,Lift),0);
   {
    FTurn Front(*this,FVector(0,-D*.5,0),0);Trim(TConcrete,FVector(0,-12,H-8),FVector(W+6,28,26),B.S.Trim);for(float X:{-W*.5f+20,-120.f,120.f,W*.5f-20})Trim(TBrick,FVector(X,-8,155),FVector(40,18,310),Mix(Brick_,.88f));
    Board(FVector(0,-14,388),TEXT("SHERIFF'S ARMORY"),56,FColor(255,222,150),Navy,TMetal,TEXT("GUNS  -  AMMUNITION  -  UPGRADES"),SLit);for(int e:{-1,1})Star(FVector(e*400,-20,388),52,Gold);Star(FVector(0,-10,214),62,Gold);
    for(int e:{-1,1}){Tube(TRust,FVector(e*340-156,-26,322),FVector(e*340+156,-26,322),17,17,14,Mix(Steel,.8f));for(int s:{-1,1})Box(TRust,FVector(e*340+s*153,-6,158),FVector(9,14,316),Steel,160); // the roller doors, wound up
     Box(TRust,FVector(e*340,-26,300),FVector(296,5,22),Steel,120);
     Tube(TMetal,FVector(e*580,-2,250),FVector(e*580,-34,262),3,3,8,FColor(40,42,44),false);Tube(TMetal,FVector(e*580,-34,276),FVector(e*580,-34,284),17,6,12,FColor(40,42,44));Tube(TGlow,FVector(e*580,-34,244),FVector(e*580,-34,276),11,16,12,Blue);Light(FVector(e*580,-70,250),Blue,900,4200,1.1f);} // the blue lamps of a police house
    Light(FVector(0,-190,330),FColor(255,206,140),1150,5200,.7f);
   }
   FarShop(1,FVector(0,Iy-248,0),0,EShop::Town,600,false);
   {FTurn Wl(*this,FVector(-Ix,-60,0),-90);Item(IWorkbench);}{FTurn Wl(*this,FVector(-Ix,-250,0),-90);Item(ILockers);}{FTurn Wl(*this,FVector(Ix,-270,0),90);Item(IFiles);}
   for(int e:{-1,1}){Swing(FVector(e*470,40,H-20),90,1.4f,.8f,[&](){for(int s:{-1,1})Tube(TMetal,FVector(s*52,0,0),FVector(s*52,0,-60),.9f,.9f,4,FColor(40,40,40),false);Box(TMetal,FVector(0,0,-63),FVector(132,20,8),FColor(120,122,116),160);Box(TGlow,FVector(0,0,-68),FVector(124,9,4),FColor(190,206,214));});Light(FVector(e*470,40,H-110),FColor(206,222,236),900,3400,.4f,e>0?1:0);}
   for(int i=0;i<8;i++)Stain(i%3?GTyre:GPuddle,FVector(R.FRandRange(-480,480),R.FRandRange(-330,60),0),R.FRandRange(150,260),R.FRandRange(260,420),R.FRandRange(-12,12),FColor(14,13,12));Strew({-600,-330,600,90},.6f,26,{LPaper,LCans,LShard,LSplinter});
   for(int e:{-1,1})Check(FVector(e*480,230,0));
   // The radio mast: red and blue over the roofs.
   const FVector M(W*.5f-120,140,H);const FColor Mast_(120,96,84);const auto Leg=[](int k){const float A=k*2*PI/3;return FVector(FMath::Cos(A)*26,FMath::Sin(A)*26,0);};
   for(int k=0;k<3;k++){Tube(TRust,M+Leg(k),M+Leg(k)*.5f+FVector(0,0,640),3,2.4f,6,Mast_,false);for(int j=0;j<9;j++)Tube(TRust,M+Leg(k)*(1-j/18.f)+FVector(0,0,j*71),M+Leg(k+1)*(1-(j+1)/18.f)+FVector(0,0,(j+1)*71),1.4f,1.4f,4,Mast_,false);}
   Tube(TMetal,M+FVector(0,0,636),M+FVector(0,0,646),34,34,14,FColor(40,42,44));Tube(TGlow,M+FVector(-18,0,646),M+FVector(-18,0,694),14,12,12,FColor(255,36,24));Tube(TGlow,M+FVector(18,0,646),M+FVector(18,0,694),14,12,12,FColor(60,110,255));Beacon(M+FVector(0,0,730),FColor(255,44,30),FColor(56,110,255),3.1f);
  }
  // The yard: two patrol cars left as cover, and room to run around both.
  for(int e:{-1,1}){FTurn C(*this,FVector(e*590,-600,0),e*68);Model(TEXT("car_sedan"),FVector::ZeroVector,0,1,e<0?FColor(196,196,188):FColor(38,44,56));Solid(FVector(0,0,48),FVector(464,190,96),0,TEXT("Metal"));Solid(FVector(-22,0,118),FVector(190,150,46),0,TEXT("Metal"));
   Box(TMetal,FVector(-20,0,148),FVector(26,120,6),FColor(30,32,34),120);for(int s:{-1,1})Box(e<0?TGlow:TGlass,FVector(-20,s*34,156),FVector(22,50,11),s<0?FColor(255,34,22):FColor(50,96,255));if(e<0)Light(FVector(-20,0,190),FColor(120,120,255),760,2600,1.f,5);}
  Sandbags(FVector(-190,-820,0),6,250);Sandbags(FVector(230,-800,0),-8,250);Floodlight(FVector(-800,-300,0),40,true);Prop(TEXT("barrier_striped"),FVector(820,-340,0),70,1,Worn());Noise(FAtmosphere::Radio,FVector(-590,-600,100));Noise(FAtmosphere::Buzz,FVector(0,-230,380));
  Strew({-820,-860,820,-260},2,40,{LPaper,LCans,LLeaf,LShard,LWeed});for(int i=0;i<9;i++)Stain(i%3?GPuddle:GTyre,FVector(R.FRandRange(-760,760),R.FRandRange(-840,-260),2),R.FRandRange(180,420),R.FRandRange(150,320),R.FRandRange(0,360),FColor(18,19,20));
 }
 void Chemist(){ // the night pharmacy, south of the market
  R.Initialize(2424);Ground({TownClinic.X0+60,TownClinic.Y0+60,TownClinic.X1-60,-8700},TAsphalt,1.6f,FColor(140,140,142),600);
  FTurn Site(*this,FVector((TownClinic.X0+TownClinic.X1)*.5,-9600,0),180);
  const FColor White(186,192,182),Teal(28,92,82),Green(70,255,150),Cold(214,240,232);const float W=1240,D=560,H=460;
  {
   FTurn House_(*this,FVector(0,250,0),0);const float Iy=D*.5f-24,Ix=W*.5f-24;
   FBuild B;B.W=W;B.D=D;B.Levels=1;B.Rise=H;B.Roof=2;B.Bare=true;B.Pane=240;B.S.Out=TPlaster;B.S.To=White;B.S.In=TTile;B.S.Ti=FColor(172,186,176);B.S.Trim=FColor(150,152,144);B.S.Frame=FColor(70,96,90);B.FloorM=TTile;B.FloorT=FColor(150,156,148);B.Rooms[0]=RNone;B.Dark=1;B.Lit=0;B.Boarded=.25f;
   B.Ways[0][0].Add({0,520,0,300,WayArch});for(int e:{-1,1}){B.Ways[0][0].Add({e*455.f,180,0,236,WayArch});B.Ways[2][0].Add({e*430.f,180,0,232,WayArch});}B.Ways[3][0].Add({40,176,0,226,WayBreach});
   Structure(B);FTurn Raise(*this,FVector(0,0,Lift),0);
   { // the ambulance bay: a roof on four posts, open on three sides
    FTurn Front(*this,FVector(0,-D*.5,0),0);Trim(TConcrete,FVector(0,-10,H-8),FVector(W+6,26,24),B.S.Trim);Trim(TTile,FVector(0,-4,H-60),FVector(W,8,50),Teal);
    Box(TConcrete,FVector(0,-216,326),FVector(1060,430,22),FColor(120,122,116),220);Solid(FVector(0,-216,326),FVector(1060,430,22));for(int e:{-1,1})for(float X:{500.f,190.f}){Tube(TConcrete,FVector(e*X,-396,0),FVector(e*X,-396,316),15,15,14,White,false);Tube(TPlaster,FVector(e*X,-396,20),FVector(e*X,-396,110),15.6f,15.6f,14,FColor(206,164,50),false);Solid(FVector(e*X,-396,158),FVector(30,30,316));}
    Box(TMetal,FVector(0,-436,334),FVector(1076,10,66),Teal,200);for(int e:{-1,1}){Box(TMetal,FVector(e*534,-216,334),FVector(8,440,66),Teal,200);Box(TGlow,FVector(0,-442,334+e*30),FVector(1070,4,4),FColor(120,255,196));}
    Words(FVector(0,-443,334),TEXT("PHARMACY AND CLINIC"),50,FColor(214,255,236),0,SLit);for(int e:{-1,1})Cross(FVector(e*420,-444,334),40,FColor(110,255,176));
    for(int e:{-1,1}){Box(TMetal,FVector(e*290,-216,311),FVector(150,24,8),FColor(120,122,116),160);Box(TGlow,FVector(e*290,-216,306),FVector(140,12,4),FColor(206,226,220));Light(FVector(e*290,-216,270),Cold,1000,4600,.6f,e>0?1:0);}
   }
   FarShop(2,FVector(0,Iy-248,0),0,EShop::Town,560,false);
   Light(FVector(440,-20,H-80),Cold,800,2800,.4f,2);for(int e:{-1,1})Box(TGlow,FVector(e*440,-20,H-26),FVector(124,9,4),e>0?FColor(190,206,214):FColor(60,68,66));
   Model(TEXT("wheelchair"),FVector(-520,-190,0),130,1,Worn());{FTurn Wl(*this,FVector(Ix,-150,0),90);Item(ICabinet);}
   for(int i=0;i<8;i++)Stain(i%3?GPuddle:i%2?GBlood:GDrag,FVector(R.FRandRange(-520,520),R.FRandRange(-230,30),0),R.FRandRange(140,280),R.FRandRange(120,240),R.FRandRange(0,360),i%3?FColor(20,24,24):Gore);Strew({-560,-230,560,30},.6f,26,{LPaper,LPaper,LCans,LShard});
   for(int e:{-1,1})Check(FVector(e*430,130,0));
  }
  // The green cross stands high over the bay, where the street can see it.
  {const FVector P(-690,-760,0);const FColor Post(74,84,82);for(int e:{-1,1})Tube(TMetal,P+FVector(e*44,0,0),P+FVector(e*44,0,760),8,7,10,Post,false);for(int k=1;k<8;k++)Box(TMetal,P+FVector(0,0,k*92),FVector(88,6,6),Post,120);Solid(P+FVector(0,0,300),FVector(110,24,600),0,TEXT("Metal"));Box(TConcrete,P+FVector(0,0,10),FVector(150,70,20),FColor(120,118,110),120);
   const FVector O=P+FVector(0,0,860);Box(TMetal,O,FVector(118,22,300),FColor(22,34,32));Box(TMetal,O,FVector(300,22.6f,118),FColor(22,34,32));Box(TGlow,O,FVector(90,30,270),Green);Box(TGlow,O,FVector(270,30.6f,90),Green);
   Beacon(O-FVector(0,130,0),Green,Green,1.7f);Light(O+FVector(0,150,0),Green,1500,7000,1.4f);for(int s:{0,1}){FTurn Sd(*this,P+FVector(0,s?9:-9,560),s*180);Board(FVector::ZeroVector,TEXT("OPEN ALL NIGHT"),26,FColor(206,255,232),Teal,TMetal,FString(),SLit);}}
  Coach(FVector(480,-700,0),18,560,FColor(182,182,172),TEXT("AMBULANCE"),true);Prop(TEXT("gurney"),FVector(-250,-520,0),24,1,Worn());for(int i=0;i<3;i++)Shroud(FVector(-560+i*84,-540,0),R.FRandRange(-8,8));Sandbags(FVector(-190,-830,0),-5,250);Floodlight(FVector(800,-260,0),-40,true);
  Noise(FAtmosphere::Buzz,FVector(0,-400,320));Noise(FAtmosphere::Flies,FVector(-480,-540,30));Strew({-820,-860,820,-60},2,44,{LPaper,LPaper,LCans,LLeaf,LShard});for(int i=0;i<10;i++)Stain(i%4?GPuddle:GBlood,FVector(R.FRandRange(-760,760),R.FRandRange(-840,-60),2),R.FRandRange(180,420),R.FRandRange(150,320),R.FRandRange(0,360),i%4?FColor(18,20,20):Gore);
 }
 // The woodland floor and road, redrawn so the ground can be opened up.
 void Woodland(){
  const double E=TownWoods;Ground({-E,-300,E,300},TAsphalt,.8f,FColor(140,140,142),600);Ground({-E,-E,E,-300},TForest,.6f,FColor(116,112,98),420);Ground({-E,300,E,E},TForest,.6f,FColor(116,112,98),420);
  R.Initialize(99);for(int i=0;i<420;i++){const FVector P(R.FRandRange(-E,E),R.FRandRange(-E,E),.8f);Drop(i%4==0?LSplinter:i%3?LLeaf:LWeed,P,1.3f);if(i%6==0)Stain(i%4?GMoss:GPuddle,P,R.FRandRange(200,520),R.FRandRange(180,380),R.FRandRange(0,360),i%4?Mould:FColor(20,20,16));}
  for(int i=0;i<16;i++)Stain(GCrack,FVector(R.FRandRange(-E,E),R.FRandRange(-260,260),1.2f),380,380,i*40,FColor(16,16,16));
 }
};

static void BuildTown(AField* Field){
 const double Start=FPlatformTime::Seconds();FTownBuilder B;B.Field=Field;B.Root=Field->GetRootComponent();B.Air=Field->Air;B.WetOn=.75f;B.Grubby=.45f;TownRooms.Reset();
 for(const auto& L:TownPlan().Lots)B.Lot(L);
 for(const auto& P:TownPlan().Bridges)B.PlankBridge(P.Key,P.Value);
 B.Drains();B.Camps();B.Places();B.StopRockledge();B.Gunroom();B.Chemist();B.Streets();B.Woodland();
 for(const auto& T:TownPlan().Trees)if(FMath::Max(FMath::Abs(T.X),FMath::Abs(T.Y))<12000)B.Solid(FVector(T.X,T.Y,180),FVector(46,46,360),0,TEXT("Wood"));
 B.Earth({-12000,-12000,12000,12000},0,TEXT("Stone"));B.Pub();B.TownMarks();B.Finish();B.PubClear();
 int Kinds[7]={},Enter=0;for(const auto& L:TownPlan().Lots){Kinds[L.Kind]++;Enter+=L.Enter;}
 if(FParse::Param(FCommandLine::Get(),TEXT("LotSizes"))){FString O;for(const auto& L:TownPlan().Lots){const bool Tn=FMath::RoundToInt(L.Yaw/90)%2!=0;O+=FString::Printf(TEXT("%d:%.0fx%.0f%s%d "),L.Kind,2*(Tn?L.H.Y:L.H.X),2*(Tn?L.H.X:L.H.Y),L.Enter?TEXT("*"):TEXT(""),L.Levels);}UE_LOG(LogTemp,Display,TEXT("PLAN lots %s"),*O);}
 UE_LOG(LogTemp,Display,TEXT("ROCKLEDGE town: %d shops, %d homes, %d sheds, %d open, %d roof bridges, %.2fs"),Kinds[LShop],Kinds[LHouse],Kinds[LShed],Enter,TownPlan().Bridges.Num(),FPlatformTime::Seconds()-Start);
}
