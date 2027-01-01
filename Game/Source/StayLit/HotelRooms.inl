// The Meridian's guest floors: corridor, stairs, lifts and rooms from one plan with a different set of numbers for each floor.
struct FHotelRooms:FHotelKit {
 // Bays along the front, 0 to 9 from west to east: living room of suite 01, its bedroom, rooms 02 to 07, suite 08's bedroom and living room.
 static float BayX(int i){static const float X[]={-1976,-1600,-1200,-800,-400,0,400,800,1200,1600,1976};return X[i];}
 static float BayDoor(int i){static const float X[]={-1675,-1275,-1125,-475,-325,325,475,1125,1275,1675};return X[i];}
 // Along the back, 0 to 5: rooms 09 and 10, pantry, linen, rooms 11 and 12. The stairs and the lifts stand between them.
 static float BackX(int i){static const float X[]={-1600,-1200,-800,400,800,1200};return X[i];}
 static float BackDoor(int i){static const float X[]={-1525,-875,-675,525,875,1525};return X[i];}
 static int Number(int Fl,int Bay){static const int N[]={1,1,2,3,4,5,6,7,8,8};return Fl*100+N[Bay];}
 struct FPlan {
  uint32 Front=0,Back=0,Holes=0,Weak=0;     // rooms that stand open, and party walls with a hole in them (bit i: the wall at BayX(i))
  TArray<int> Cuts;                  // where the corridor is shut: -1 between 02 and 03, 0 at the lifts, 1 between 06 and 07
  int Lift[3]={1,0,2};
  int Mood=0;                        // 0 as it was left, 1 burnt, 2 flooded, 3 barricaded, 4 dark, 5 wrecked, 6 untouched, 7 staff
  FColor Paper=FColor(150,140,104),Carpet=FColor(110,28,34),RoomPaper=FColor(96,120,112);
 };
 // Outside walls of the tower on storey Fl. They are always drawn; only the glass and what lies behind it belongs to the storey.
 // Open: bays of the front that have lost their wall (bit i).
 void Shell(int Fl,const FFace& In,uint32 Open=0,bool BackWindows=true){
  const float H=Up(Fl);const float Z0=Fl==2?70:62,Z1=FMath::Min(H-62,Fl==2?340.f:252.f);TArray<FGap> Front,Back,West,East;
  for(int i=0;i<10;i++){const float X=(BayX(i)+BayX(i+1))*.5f;if(Open&(1u<<i))Front.Add({X+2000,376,86,H-22,HHole});else Front.Add({X+2000,i==0||i==9?180.f:200.f,Z0,Z1,HWindow});}
  for(int i=0;i<6;i++)Back.Add({2000-(BackX(i)+200),160,Z0+20,Z1,HWindow});
  for(float Y:{200.f,-300.f}){West.Add({HB-Y,130,Z0,Z1,HWindow});East.Add({Y-HF,130,Z0,Z1,HWindow});}
  const int Mine=Storey;{TGuardValue<int> S(Storey,0);PaneStorey=Mine;Wall(FVector(-2000,-688,0),FVector(2000,-688,0),H,Front,Out_,In,24);if(BackWindows)Wall(FVector(2000,1088,0),FVector(-2000,1088,0),H,Back,Out_,In,24);
   Wall(FVector(-1988,HB,0),FVector(-1988,HF,0),H,West,Out_,In,24);Wall(FVector(1988,HF,0),FVector(1988,HB,0),H,East,Out_,In,24);PaneStorey=-1;}
  if(Open){TGuardValue<bool> T(Seethrough,true);for(int i=0;i<10;i++)if(Open&(1u<<i))Solid(FVector((BayX(i)+BayX(i+1))*.5f,-688,(H+80)*.5f),FVector(380,8,H-80),0,TEXT("Metal"));} // nobody walks out of the hole
  // What is seen from the street while the storey itself is hidden: dark rooms.
  TGuardValue<int> Card(Storey,32+Fl);for(int i=0;i<10;i++)if(!(Open&(1u<<i))&&!(Fl==12&&i==4)){const float X=(BayX(i)+BayX(i+1))*.5f;Quad(TDark,FVector(X-100,-677,Z0),FVector(X+100,-677,Z0),FVector(X+100,-677,Z1),FVector(X-100,-677,Z1),FColor(9,10,12),200);
   if((i*7+Fl*3)%5<2)for(int e:{-1,1})Quad(TCloth,FVector(X+e*70-34,-679,Z0),FVector(X+e*70+34,-679,Z0),FVector(X+e*70+34,-679,Z1),FVector(X+e*70-34,-679,Z1),FColor(40,34,30),200);}
 }
 // A room behind a door in the wall at y=0, 400 wide and 756 deep towards +Y. Low: the passage lies on the low side of x.
 float RoomX(float V,bool Low) const{return Low?V:400-V;}
 void RoomShell(bool Low,const FPlan& P,int Fl,int Bay){
  const float H=Up(Fl)-20;const auto X=[&](float V){return RoomX(V,Low);};const FTownRect Bath=Span(X(139),0,X(394),230);FFace Pw=Room_;Pw.Ch=P.RoomPaper;
  Lay(Span(6,6,394,744),{Bath},TCarpetPlain,P.Mood==1?FColor(44,40,38):FColor(112,104,96));Lay(Bath,{},TTile,FColor(176,178,168));
  const float Hr=FMath::Min(H,286.f);Wall(FVector(X(139),6,0),FVector(X(139),236,0),Hr,{{99,90,0,206,HOpen}},Low?Bath_:Pw,Low?Pw:Bath_);Wall(FVector(FMath::Min(X(145),X(394)),230,0),FVector(FMath::Max(X(145),X(394)),230,0),Hr,{},Bath_,Pw);
  Ceiling(Span(6,6,394,744),FMath::Min(H,282.f),{},TFine,P.Mood==1?FColor(60,56,52):Ivory);
  Check(FVector(X(125),555,0));if(!(Families&&Bay==4))Entry(FVector(X(175),105,0));
 }
 void Guest(int Fl,const FPlan& P,uint32 Open=0,const TArray<FTownRect>& Holes={},int Gone=0){ // Gone: 1 the front corridor wall is missing between BayX(6) and BayX(9)
  const float H=Up(Fl)-20,Hc=262;FFace Hw=Hall_,Rw=Room_;Hw.Ch=P.Paper;Rw.Ch=P.RoomPaper;if(P.Mood==7){Hw=Service_;}
  const FTownRect In{-HX,HF,HX,HB},A=Span(-HX,CorN,-ShaftIn,HB),B=Span(ShaftIn,CorN,HX,HB);TArray<FTownRect> Cut=Holes;Cut.Add(A);Cut.Add(B);Plate(In,Holes.Num()?Cut:TArray<FTownRect>{A,B});
  Shell(Fl,Rw,Open);for(int s:{-1,1})StairWell(s,Fl);
  // corridor
  const FTownRect Cor=Span(-HX,CorS,HX,CorN),Lob=Span(-394,CorN,394,560);Lay(Cor,Holes,P.Mood==7?TLino:TCarpet,P.Mood==7?FColor(150,146,128):P.Carpet);Lay(Lob,{},P.Mood==7?TLino:TCarpet,P.Mood==7?FColor(150,146,128):P.Carpet);
  TArray<FTownRect> Above=RoofHoles;Ceiling(Cor,Hc,Above,TCeil,FColor(215,212,204));Ceiling(Lob,Hc,{},TFine,Ivory);
  TArray<FGap> Fg,Ng;for(int i=0;i<10;i++){if(Gone&&i>=6&&i<9)continue;const bool On=(P.Front>>i)&1,Low=BayDoor(i)>(BayX(i)+BayX(i+1))*.5f;Fg.Add({HX-BayDoor(i),100,0,212,Families&&i==4?HOpen:!On?HShut:Low?HDoor:HDoorR});} // the leaf of 1204 is hung by FHotelTower::Family
  for(int i=0;i<6;i++){const bool On=(P.Back>>i)&1,Low=BackDoor(i)<BackX(i)+200;Ng.Add({BackDoor(i)+HX,100,0,212,!On?HShut:Low?HDoor:HDoorR});}for(int s:{-1,1})Ng.Add({s*1775+HX,180,0,212,HFire});Ng.Add({HX,600,0,250,HOpen});
  if(Gone){Wall(FVector(HX,CorS,0),FVector(BayX(9),CorS,0),H,{{HX-BayDoor(9),100,0,212,HShut}},Hw,Rw);TArray<FGap> W;for(auto& G:Fg)if(HX-G.X<BayX(6)){G.X-=HX-BayX(6);W.Add(G);}Wall(FVector(BayX(6),CorS,0),FVector(-HX,CorS,0),H,W,Hw,Rw);}
  else Wall(FVector(HX,CorS,0),FVector(-HX,CorS,0),H,Fg,Hw,Rw);
  Wall(FVector(-HX,CorN,0),FVector(HX,CorN,0),H,Ng,Hw,Rw);for(int e:{-1,1})Wall(FVector(e*400,CorN,0),FVector(e*400,HB,0),H,{},e<0?Hw:Rw,e<0?Rw:Hw);
  Lifts(Fl,P.Lift[0],P.Lift[1],P.Lift[2]);
  // party walls, where at least one side can be entered. They end just above the ceiling of the rooms: on 4 the basin of the pool hangs over them.
  const float Hr=FMath::Min(H,286.f);
  for(int i=1;i<10;i++){if(!((P.Front>>(i-1))&3)||(Gone&&i>6&&i<9))continue;TArray<FGap> G;if((P.Holes>>i)&1)G.Add({680,150,0,204,HHole});else if((P.Weak>>i)&1)G.Add({680,150,0,204,HWeak});Wall(FVector(BayX(i),CorS-6,0),FVector(BayX(i),HF,0),Hr,G,Rw,Rw);}
  for(int i:{1,2,4,5})if((P.Back>>(i-1))&3)Wall(FVector(BackX(i),CorN+6,0),FVector(BackX(i),HB,0),Hr,{},Rw,Rw);
  // rooms
  for(int i=0;i<10;i++){if(!((P.Front>>i)&1)||(Gone&&i>=6&&i<9))continue;if(i==0||i==9){const FTownRect L=Span(BayX(i)+6,HF,BayX(i+1)-6,CorS-6);Lay(L,{},TCarpetPlain,FColor(112,104,96));Ceiling(L,FMath::Min(H,282.f),{},TFine,Ivory);Check(FVector((L.X0+L.X1)*.5,-300,0));continue;}
   FTurn T(*this,FVector(BayX(i+1),CorS,0),180);RoomShell(BayDoor(i)>(BayX(i)+BayX(i+1))*.5f,P,Fl,i);Furnish_(Fl,i,BayDoor(i)>(BayX(i)+BayX(i+1))*.5f,P);}
  for(int i=0;i<6;i++){if(!((P.Back>>i)&1))continue;if(i==2||i==3){const FTownRect L=Span(BackX(i)+6,CorN+6,BackX(i)+394,HB);Lay(L,{},TLino,FColor(150,146,128));Ceiling(L,FMath::Min(H,282.f),{},TCeil,FColor(215,212,204));Check(FVector(BackX(i)+200,700,0));Entry(FVector(BackX(i)+200,900,0));continue;}
   FTurn T(*this,FVector(BackX(i),CorN,0),0);RoomShell(BackDoor(i)<BackX(i)+200,P,Fl,10+i);Furnish_(Fl,10+i,BackDoor(i)<BackX(i)+200,P);}
  // where the way is shut
  for(int C:P.Cuts){const double Xc=C*780;Shut(C?Span(Xc-50,CorS,Xc+50,CorN):Span(-90,CorS,90,556),Hc-6);}
  for(int k=0;k<9;k++){const float X=-1600+k*400;bool Blockd=false;for(const auto& Hh:Above)Blockd|=Hh.Has(X,200,30);if(!Blockd)Fitting_(FVector(X,200,Hc),Power(Fl,k),P.Mood==7?Cold:Warm,840,3300,k&&k<8&&(k*5+Fl)%4==0?1+(k+Fl)%3:0);} // the two at the stairs burn steadily: one going out there leaves the whole end of the hall black
  Fitting_(FVector(0,440,Hc),Power(Fl,9),Warm,640,2600,0);Corridor(Fl,P);
 }
 bool Families=false;
 TArray<FTownRect> RoofHoles;                 // openings in this storey's corridor ceiling
 // Which ceiling lamps burn: 0 to 8 along the corridor, 9 at the lifts, 20 and up in the rooms. Every second one, and always the two at the
 // stairs, so that nobody steps out into the dark. Only 7 has lost its power for good and lives on what the emergency signs give.
 virtual bool Power(int Fl,int k){if(Fl==7)return false;if(Fl==11||k==0||k==8||k==9)return true;return k<9?(Fl==3||Fl==8?(k+Fl)%3!=0:(k+Fl)%2==0):(k*7+Fl*5)%9<6;}
 virtual void Corridor(int Fl,const FPlan& P){}
 virtual void Furnish_(int Fl,int Bay,bool Low,const FPlan& P){}
 virtual ~FHotelRooms(){}
 // ---- marks every storey has
 void Arrive(int Fl,bool Far=true){ // Far: the stairs at the other end can be reached too
  const bool East=Fl%2!=0;Mark(*FString::Printf(TEXT("floor_%d"),Fl),FVector(East?1775:-1775,200,0),East?180:0);Number_(Fl);Check(FVector(East?1775:-1775,200,0));if(Far)Check(FVector(East?-1775:1775,200,0));}
 // The number of the storey, as large as a man's chest, on the wall across from both stair doors: nobody who comes out of the stairs has to guess.
 void Number_(int Fl){
  if(Blind)return;const FColor Ink=Fl==10||Fl==5?FColor(64,84,80):Fl>12?FColor(214,206,186):FColor(226,206,150);
  for(int e:{-1,1}){if(Fl==2&&e<0)continue;const bool North=Fl==13||Fl==14;const float Size=Fl==13?60:100;FTurn T(*this,FVector(e*(Fl==13?1920:Fl==14?1560:1850),North?312:88,158),North?0:180);Words(FVector::ZeroVector,FString::FromInt(Fl),Size,Ink);if(Fl!=13)Box(TBrass,FVector(0,-.4f,-62),FVector(110,1,3),Gilt,100);}
 }
 void CrateMark(int Fl,FVector P,float Yaw=90){Mark(*FString::Printf(TEXT("crate_%d"),Fl),P,Yaw);}
};
