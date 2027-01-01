// The Meridian, floor by floor. The way up crosses every floor once: odd floors go up by stair A in the west, even ones by B in the east.
struct FHotelFloors:FHotelDress {
 static TArray<FTownRect> Shafts_(){return {Span(-HX,CorN,-ShaftIn,HB),Span(ShaftIn,CorN,HX,HB)};}
 // A round pillar with a marble foot and a brass collar.
 void Pillar(FVector P,float H,float Rd=34){FTurn T(*this,P,0);Tube(TMarble,FVector::ZeroVector,FVector(0,0,H),Rd,Rd,20,FColor(205,195,178),false);Tube(TMarble,FVector::ZeroVector,FVector(0,0,26),Rd+9,Rd+7,20,FColor(80,70,62));for(float Z:{30.f,H-60})Tube(TBrass,FVector(0,0,Z),FVector(0,0,Z+7),Rd+2,Rd+2,20,Gilt);Tube(TFine,FVector(0,0,H-53),FVector(0,0,H),Rd+2,Rd+22,20,Ivory,false);Solid(FVector(0,0,H*.5f),FVector(Rd*1.8f,Rd*1.8f,H),0,TEXT("Stone"));}
 // ---- 1: the lobby ------------------------------------------------------------------------------------
 void Floor1(){
  FStorey S(*this,1);const float H=620;TArray<FGap> G;G.Add({2000,420,0,320,HOpen});for(int e:{-1,1})for(float X:{620.f,1050.f,1480.f})G.Add({2000+e*X,300,56,430,HWindow});FFace Out=Out_;Out.Lo=TMarble;Out.Cl=FColor(66,60,56);Out.Dado=56;
  {TGuardValue<int> O(Storey,0);PaneStorey=1;Wall(FVector(-2000,-688,0),FVector(2000,-688,0),640,G,Out,Lobby_,24);Wall(FVector(-1988,PodB,0),FVector(-1988,HF,0),640,{},Out_,Lobby_,24);Wall(FVector(1988,HF,0),FVector(1988,PodB,0),640,{{1725-HF,300,0,300,HOpen}},Out_,Lobby_,24);Wall(FVector(2000,PodB+12,0),FVector(-2000,PodB+12,0),640,{},Out_,Bare_,24);PaneStorey=-1;}
  // hall, and the way to the stair and the lifts behind it
  Lay(Span(-HX,HF,HX,CorN),{},TMarbleInlay,FColor(205,195,178),.4f);Lay(Span(-1594,CorN,-406,HB),{},TMarble,FColor(205,195,178),.4f);Lay(Span(-394,CorN,394,560),{},TMarble,FColor(205,195,178),.4f);Lay(Span(-1194,HB,-806,1520),{},TMarble,FColor(205,195,178),.4f);
  Ceiling(Span(-HX,HF,HX,HB+12),H,{},TFine,Ivory);
  Wall(FVector(-HX,CorN,0),FVector(HX,CorN,0),H,{{HX-1000,1188,0,520,HOpen},{HX,788,0,420,HOpen},{HX-1775,180,0,212,HShut},{HX+875,100,0,212,HDoor},{HX+1775,180,0,212,HShut}},Lobby_,Lobby_);
  Wall(FVector(-1600,CorN,0),FVector(-1600,HB,0),H,{},Lobby_,Lobby_);Wall(FVector(-400,CorN,0),FVector(-400,HB,0),H,{},Lobby_,Lobby_);Wall(FVector(400,CorN,0),FVector(400,HB,0),H,{},Bare_,Lobby_);Wall(FVector(1600,CorN,0),FVector(1600,HB,0),H,{},Bare_,Bare_);
  Lifts(1,0,2,1);
  for(float X:{-1500.f,-700.f,700.f,1500.f})for(float Y:{-360.f,80.f})Pillar(FVector(X,Y,0),H);
  // the grand stair, up through the old outside wall into the foyer
  {const float Y0=700,Rise=640,Run=RunOf(Rise);Flight(FVector(-1000,Y0,0),90,Rise,372,TMarble,FColor(205,195,178),3,false);for(int k=2;k<12;k++){const float Z=Rise*k/12-30;Solid(FVector(-1000,Y0+Run*(k+.5f)/12,Z*.5f),FVector(364,Run/12,Z),0,TEXT("Stone"));}
   for(int s:{-1,1})for(int k=1;k<14;k++){const float A=Y0+Run*k/14.f,Z=Rise*k/14.f-24;FTurn T(*this,FVector(-1000+s*184,A,0),s*90);Paper(-Run/28-1,Run/28+1,0,Z,0,-1,Lobby_);}
   Wall(FVector(2000,1088,0),FVector(-2000,1088,0),H,{{3000,400,0,560,HOpen},{2000-875,160,0,230,HOpen}},Lobby_,Lobby_,24);for(int s:{-1,1})Wall(FVector(-1000+s*200,1100,0),FVector(-1000+s*200,1532,0),H,{},Lobby_,Lobby_);Wall(FVector(-1200,1532,0),FVector(-800,1532,0),H,{},Lobby_,Lobby_);}
  // luggage room and loading bay
  Lay(Span(406,CorN+6,1594,HB),{},TLino,FColor(150,146,128),.4f);Lay(Span(300,1100,HX,PodB),{},TConcrete,FColor(120,118,112),.4f);Wall(FVector(300,1100,0),FVector(300,PodB,0),H,{},Bare_,Bare_);Ceiling(Span(300,1100,HX,PodB),H,{},TConcrete,FColor(110,108,104));
  Fitting_(FVector(900,700,420),true,Cold,900,3600,2,true);Fitting_(FVector(1100,1700,420),true,Cold,1100,4200,1,true);Rods_(FVector(900,700,420),H);Rods_(FVector(1100,1700,420),H);Fitting_(FVector(520,1450,420),true,Cold,820,2600,0,true);Rods_(FVector(520,1450,420),H);Entry(FVector(1575,975,0));Entry(FVector(1875,2175,0));Entry(FVector(475,2175,0));Entry(FVector(1475,475,0));
  for(int e:{-1,1})Light(FVector(e*1000,-140,430),Warm,1500,7600,.5f,e<0?0:2);Light(FVector(-1000,560,420),Warm,1300,5200,.4f,0);Fitting_(FVector(0,440,400),true,Warm,800,3200);Rods_(FVector(0,440,400),H,false);
  Mark(TEXT("lobby"),FVector(0,-560,0),90);Mark(TEXT("lobby_lift"),FVector(-225,440,0),90);Mark(TEXT("lobby_lift_button"),FVector(-140,553,118),-90);Mark(TEXT("lobby_stairs"),FVector(-1000,600,0),90);Mark(TEXT("lobby_table"),FVector(1100,-430,0),0);Mark(TEXT("lobby_table_cup"),FVector(1170,-430,76),180);Mark(TEXT("crate"),FVector(-355,440,0),90);
  for(const FVector& P:{FVector(0,-560,0),FVector(1750,-500,0),FVector(-1750,-500,0),FVector(875,700,0),FVector(1100,1700,0),FVector(-1000,600,0)})Check(P);DressLobby(H);
 }
 // ---- 2: foyer, ballroom, service, kitchen, restaurant -----------------------------------------------------
 void Floor2(){
  FStorey S(*this,2);const float H=440;const auto Sh=Shafts_();const FTownRect Well=Span(-1195,1160,-805,1505);Plate(Span(-HX,HF,HX,1100),Sh);Plate(Span(-HX,1100,HX,PodB),{Well});Shell(2,Room_,0,false);for(int s:{-1,1})StairWell(s,2,true);
  {TGuardValue<int> O(Storey,0);PaneStorey=2;TArray<FGap> B;for(float X:{-1500.f,-1000.f,200.f,700.f,1200.f})B.Add({2000-X,220,70,340,HWindow});Wall(FVector(2000,PodB+12,0),FVector(-2000,PodB+12,0),460,B,Out_,Hall_,24);Wall(FVector(-1988,PodB,0),FVector(-1988,1100,0),460,{},Out_,Hall_,24);Wall(FVector(1988,1100,0),FVector(1988,PodB,0),460,{},Out_,Hall_,24);PaneStorey=-1;
   Solid(FVector(0,1694,450),FVector(4000,1188,20),0,TEXT("Stone"));Lay(Span(-2000,1100,2000,PodB+24),{},TDark,FColor(58,58,60),460);}
  // foyer and ballroom, above the podium
  Lay(Span(-HX,1100,-406,PodB),{Well},TCarpet,FColor(110,28,34));Lay(Span(-394,1100,HX,PodB),{},TPanel,FColor(150,112,78));Ceiling(Span(-HX,1100,HX,PodB),H-2,{},TFine,Ivory,false);
  for(float X:{-1195.f,-805.f})Rail(FVector(X,1160,0),FVector(X,1500,0),Gilt,TBrass);Rail(FVector(-1195,1158,0),FVector(-805,1158,0),Gilt,TBrass);
  Wall(FVector(-400,1100,0),FVector(-400,PodB,0),H,{{975,240,0,250,HOpen}},Hall_,Hall_);
  Deck(FVector(1770,1700,20),FVector(412,800,40),TEXT("Wood"));Deck(FVector(1800,1700,65),FVector(352,800,50),TEXT("Wood"));Box(TPanel,FVector(1800,1700,45),FVector(352,800,90),Walnut,160);Box(TPanel,FVector(1597,1700,20),FVector(66,800,40),Walnut,160);
  for(int e:{-1,1})for(float X:{100.f,600.f,1100.f})Light(FVector(X,1700+e*260,330),Warm,900,2600,.4f,e>0&&X>500?1:0);Light(FVector(-1200,1900,330),Warm,1100,3600,.4f,2);Light(FVector(1700,1700,330),FColor(255,206,150),620,3000,.9f,0);
  Mark(TEXT("piece_coil"),FVector(1690,1700,90),0);Mark(TEXT("piece_coil_thing"),FVector(1790,1700,172),180);
  // the tower's part: service passage, corridor, kitchen, restaurant
  Lay(Span(-HX,CorS,HX,CorN),{},TCarpet,FColor(110,28,34));Lay(Span(-394,CorN,394,560),{},TCarpet,FColor(110,28,34));Ceiling(Span(-HX,HF,HX,HB),H-60,Sh,TFine,Ivory);
  Wall(FVector(2000,1088,0),FVector(-2000,1088,0),H,{{2000-975,160,0,230,HOpen}},Hall_,Service_,24);Lay(Span(406,CorN+6,1594,HB+24),{},TLino,FColor(150,146,128));
  Wall(FVector(-HX,CorN,0),FVector(HX,CorN,0),H,{{HX-1775,180,0,212,HShut},{HX,600,0,260,HOpen},{HX+525,160,0,212,HOpen},{HX+1775,180,0,212,HFire}},Hall_,Service_);for(int e:{-1,1})Wall(FVector(e*400,CorN,0),FVector(e*400,HB,0),H,{},e<0?Hall_:Service_,e<0?Service_:Hall_);Lifts(2,0,1,2);
  Wall(FVector(HX,CorS,0),FVector(-HX,CorS,0),H,{{HX-1475,160,0,212,HOpen},{HX-325,160,0,212,HOpen},{HX+1125,100,0,212,HShut}},Hall_,Service_);
  Lay(Span(-394,HF,394,CorS-6),{},TTile,FColor(176,178,168));Lay(Span(406,HF,HX,CorS-6),{},TCarpetPlain,FColor(96,60,48));Wall(FVector(-400,CorS,0),FVector(-400,HF,0),H,{},Service_,Service_);Wall(FVector(400,CorS,0),FVector(400,HF,0),H,{{180,140,0,204,HWeak},{405,160,0,212,HOpen}},Service_,Hall_);
  Shut(Span(-520,CorS,-420,CorN),H-66);Shut(Span(950,CorS,1050,CorN),H-66);
  Fitting_(FVector(0,-300,H-62),true,Cold,900,3400,1,true);Fitting_(FVector(900,700,H-62),true,Cold,760,2600,2,true);for(float X:{800.f,1500.f})Fitting_(FVector(X,-300,H-62),true,Warm,800,2800,X>1000?3:0);Fitting_(FVector(200,200,H-62),true,Warm);Fitting_(FVector(1500,200,H-62),true,Warm,660,2400,1);
  Number_(2);Mark(TEXT("floor_2"),FVector(-1000,1900,0),0);Entry(FVector(-1875,1175,0));Entry(FVector(1475,975,0));Entry(FVector(-325,-625,0));Entry(FVector(1875,-625,0));Entry(FVector(1475,2225,0));
  for(const FVector& P:{FVector(-1500,1900,0),FVector(600,1700,0),FVector(900,700,0),FVector(200,-300,0),FVector(1200,-300,0),FVector(1775,200,0)})Check(P);DressTwo(H);
 }
 // ---- 5: pool, gym, spa ----------------------------------------------------------------------------------
 void Floor5(){
  FStorey S(*this,5);const float H=Up(5)-20;auto Sh=Shafts_();const FTownRect Basin=Span(-1500,-560,-500,-160);auto Cut=Sh;Cut.Add(Basin);Plate(Span(-HX,HF,HX,HB),Cut);Shell(5,Service_);for(int s:{-1,1})StairWell(s,5);
  // the basin: 130 deep, a slope at the west end
  {const FColor C(92,150,150);const FFace Pf{TPool,C,TPool,C,0,false};Deck(FVector(-920,-360,-140),FVector(840,400,20));Ramp(FVector(-1330,-360,-130),FVector(-1500,-360,0),398);Lay(Span(-1330,-560,-500,-160),{},TPool,C,-130);Quad(TPool,FVector(-1500,-560,0),FVector(-1330,-560,-130),FVector(-1330,-160,-130),FVector(-1500,-160,0),C,200);
   for(int e:{-1,1})Solid(FVector(-1000,-360+e*206,-70),FVector(1000,12,136),0,TEXT("Stone"));Solid(FVector(-494,-360,-70),FVector(12,400,136),0,TEXT("Stone"));
   Paper(-1500,-500,-130,0,-161,-1,Pf);Paper(-1500,-500,-130,0,-559,1,Pf);FTurn T(*this,FVector(-501,-360,0),-90);Paper(-200,200,-130,0,0,-1,Pf);}
  Lay(Span(-HX,HF,-6,CorS-6),{Basin},TPool,FColor(170,176,168));Lay(Span(6,HF,HX,CorS-6),{},TPanel,FColor(150,112,78));Lay(Span(-HX,CorS,HX,CorN),{},TLino,FColor(150,146,128));Lay(Span(-394,CorN,394,560),{},TLino,FColor(150,146,128));Ceiling(Span(-HX,HF,HX,HB),H-40,Sh,TFine,Ivory);
  const FFace Pw{TPool,FColor(176,184,174),TPool,FColor(92,150,150),120,false};
  Wall(FVector(HX,CorS,0),FVector(-HX,CorS,0),H,{{HX-1475,160,0,212,HOpen},{HX+1675,160,0,212,HOpen},{HX-325,100,0,212,HShut}},Service_,Pw);Wall(FVector(0,CorS,0),FVector(0,HF,0),H,{{405,200,0,230,HOpen}},Pw,Service_);
  Wall(FVector(-HX,CorN,0),FVector(HX,CorN,0),H,{{HX-1775,180,0,212,HFire},{HX-1125,100,0,212,HOpen},{HX,600,0,260,HOpen},{HX+875,100,0,212,HOpen},{HX+1775,180,0,212,HFire}},Service_,Service_);for(int e:{-1,1})Wall(FVector(e*400,CorN,0),FVector(e*400,HB,0),H,{},Service_,Service_);
  for(int e:{-1,1})Lay(Span(e*406,CorN+6,e*1594,HB),{},TTile,FColor(176,178,168));Lifts(5,2,0,1);Shut(Span(-90,CorS,90,556),H-46);
  Mark(TEXT("piece_cell"),FVector(-660,-360,-130),0);Mark(TEXT("piece_cell_thing"),FVector(-560,-360,-112),180);
  for(float X:{-1500.f,-1000.f,-500.f})Fitting_(FVector(X,-40,H-40),X<-600,Cold,900,3200,X<-1200?2:0,true);for(float X:{500.f,1400.f})Fitting_(FVector(X,-300,H-40),true,Cold,900,3000,X>1000?1:0,true);for(float X:{-1000.f,1000.f})Fitting_(FVector(X,700,H-40),true,Cold,700,2000,3,true);
  for(float X:{-1450.f,-650.f,650.f,1450.f})Fitting_(FVector(X,200,H-40),X!=650.f,Cold,840,2600,0,true); // the passage
  Entry(FVector(-1525,1025,0));Entry(FVector(825,1025,0));Entry(FVector(75,-625,0));Entry(FVector(-1925,-125,0));Arrive(5);for(const FVector& P:{FVector(1000,-300,0),FVector(-250,-300,0),FVector(-900,-360,-130),FVector(-1700,-100,0),FVector(-1000,700,0),FVector(1000,700,0)})Check(P);DressPool(H);
 }
 // ---- the guest floors -------------------------------------------------------------------------------------
 static uint32 Bits(std::initializer_list<int> L){uint32 B=0;for(int i:L)B|=1u<<i;return B;}
 void Guests(){
  {FStorey S(*this,3);FPlan P;P.Mood=1;P.Front=Bits({2,3,6,7});P.Back=Bits({1,4});P.Holes=Bits({3,7});P.Cuts={-1,1};P.Paper=FColor(74,66,54);P.Carpet=FColor(40,30,30);P.RoomPaper=FColor(66,64,58);Guest(3,P);Arrive(3);}
  {FStorey S(*this,4);FPlan P;P.Mood=2;P.Front=Bits({1,4,5,7});P.Back=Bits({0,5});P.Holes=Bits({5});P.Cuts={0};P.Lift[0]=0;P.Lift[2]=1;P.Paper=FColor(112,118,96);P.Carpet=FColor(44,54,66);Guest(4,P);Arrive(4);CrateMark(4,FVector(-355,440,0));}
  {FStorey S(*this,6);FPlan P;P.Mood=3;P.Front=Bits({2,3,4,5,6,7});P.Back=Bits({1,4});P.Holes=Bits({3,5,7});P.Weak=Bits({4,6});P.Cuts={-1,0,1};P.Lift[0]=2;P.Lift[2]=0;P.Paper=FColor(150,98,76);P.Carpet=FColor(50,66,50);P.RoomPaper=FColor(140,112,92);Guest(6,P);Arrive(6);}
  {FStorey S(*this,7);FPlan P;P.Mood=4;P.Front=Bits({2,3,6,8});P.Back=Bits({1,2,4});P.Holes=Bits({3});P.Cuts={-1};P.Lift[0]=1;P.Lift[2]=1;P.Paper=FColor(96,104,112);P.Carpet=FColor(40,58,66);P.RoomPaper=FColor(112,96,120);Guest(7,P);Arrive(7);CrateMark(7,FVector(-355,440,0));}
  {FStorey S(*this,8);FPlan P;P.Mood=5;P.Front=Bits({2,4,5});P.Back=Bits({0,1});P.Holes=Bits({5});P.Cuts={0};P.Lift[2]=0;P.Paper=FColor(106,126,124);P.Carpet=FColor(98,40,34);RoofHoles={Span(690,CorS,1200,CorN)};Guest(8,P);RoofHoles.Reset();Arrive(8,false);
   // the slab of nine, lying in the corridor like a ramp
   const FVector A(700,200,0),B(1119,200,330);Ramp(A,B,238,TEXT("Stone"));Shut(Span(1130,CorS,1230,CorN),250);Slope_(A,B,238);Fitting_(FVector(648,200,262),true,Warm,900,3000);} // the lamp at the edge of the hole shows that one can go up here
  {FStorey S(*this,9);FPlan P;P.Mood=5;P.Front=Bits({3,1,6,7,8});P.Back=Bits({1,5});P.Lift[1]=1;P.Lift[2]=0;P.Paper=FColor(132,112,122);Guest(9,P,Bits({6,7}),{Span(830,CorS,1112,CorN)},1);Lay(Span(400,HF,1594,CorS),{},TConcrete,FColor(120,116,108));Ceiling(Span(400,HF,1594,CorS-6),282,{},TFine,Ivory);
   Mark(TEXT("floor_9"),FVector(1275,200,0),-90);Check(FVector(1275,200,0));Check(FVector(1000,-300,0));Check(FVector(-1775,200,0));CrateMark(9,FVector(-355,440,0));Torn_(Up(9)-20);}
  {FStorey S(*this,10);FPlan P;P.Mood=7;P.Front=Bits({2,6,7});P.Back=Bits({1,2,3});P.Holes=Bits({7});P.Cuts={1};P.Lift[0]=2;Guest(10,P);Arrive(10);}
  {FStorey S(*this,11);FPlan P;P.Mood=6;P.Front=Bits({0,3,6});P.Back=Bits({1,4});P.Lift[0]=0;P.Lift[2]=2;P.Paper=FColor(170,152,112);P.Carpet=FColor(40,50,86);Guest(11,P);Arrive(11);CrateMark(11,FVector(-355,440,0));}
  {FStorey S(*this,12);FPlan P;P.Mood=6;P.Front=Bits({2,4,7});P.Back=Bits({4});P.Lift[1]=1;P.Lift[2]=1;P.Lift[0]=0;P.Paper=FColor(88,114,90);P.Carpet=FColor(112,32,34);Families=true;Guest(12,P);Families=false;Room1204();Families_(P);Arrive(12);
   Mark(TEXT("room_1204"),FVector(-325,146,0),-90);Mark(TEXT("family_door_knob"),FVector(-287,86,99),90);Mark(TEXT("family_door_gap"),FVector(-325,86,1),90);Mark(TEXT("family_hall"),FVector(-325,-40,0),-90);Mark(TEXT("family_room"),FVector(-200,-390,0),90);Mark(TEXT("families"),FVector(-200,-450,0),90);Mark(TEXT("family_window"),FVector(-200,-676,160),-90);}
 }
 // Floor 9, where the blast took three rooms and the front of two: what is left of them, in the light of the city. Everything solid stands along the walls.
 void Torn_(float H){
  FOwn Own(*this,FVector(1000,-300,10));const FColor T(150,140,128);
  Prop(TEXT("h_bed_slept"),FVector(1484,-480,0),84,1,T,TEXT("Wood"));Prop(TEXT("h_nightstand"),FVector(1566,-330,0),90,1,T,TEXT("Wood"));Prop(TEXT("h_dresser"),FVector(438,-250,0),-90,1,T,TEXT("Wood"));Prop(TEXT("h_wardrobe"),FVector(446,-520,0),-96,1,T,TEXT("Wood"));Prop(TEXT("h_easychair"),FVector(1330,-610,0),-24,1,T,TEXT("Wood"));
  if(Blind)return;
  Light(FVector(620,-480,215),FColor(132,160,220),860,3000,.6f);Light(FVector(1080,-480,215),FColor(132,160,220),860,3000,.6f);
  Model(TEXT("h_deskchair"),FVector(760,-90,0),40,1,T,FRotator(0,0,84));Model(TEXT("suitcase"),FVector(1240,-180,0),70,1,T);
  for(float X:{440.f,770.f,830.f,1160.f})Swing(FVector(X,-662,H-34),0,9,1.3f,[&]{Drape(TCloth,5,8,[&](int a,int b){return FVector(-28+a*11,5*FMath::Sin(a*2.1f+X),-(H-70)*b/8.f*(1-.05f*(a%3)));},FColor(66,34,30),160);}); // curtains in the wind, torn at the hem
  for(int i=0;i<7;i++)Box(TFine,FVector(R.FRandRange(470.f,1380.f),R.FRandRange(-600.f,-120.f),R.FRandRange(4.f,16.f)),FVector(R.FRandRange(50.f,130.f),R.FRandRange(40.f,90.f),3),Ivory,120,FRotator(R.FRandRange(-14.f,14.f),R.FRandRange(0.f,360.f),R.FRandRange(-12.f,12.f)));
  Strew(Span(420,-650,1580,60),1,110,{LRubble,LSplinter,LPaper,LShard});for(float X:{620.f,1010.f})Wet_(FVector(X,-540,.6f),340,190,R.FRandRange(-12.f,12.f));for(int i=0;i<4;i++)Stain(GDirt,FVector(R.FRandRange(520.f,1400.f),R.FRandRange(-560.f,0.f),.5f),360,280,R.FRandRange(0.f,360.f),FColor(150,146,136));Stain(GDrag,FVector(1180,-330,.7f),320,120,70,Gore);
 }
 // The broken slab itself: concrete with its carpet still on, bars, rubble under it.
 void Slope_(FVector A,FVector B,float W){
  if(Blind)return;FOwn Own(*this,A);const FVector D=B-A;const float L=D.Size();const FRotator Q(FMath::RadiansToDegrees(FMath::Atan2(D.Z,D.Size2D())),0,0);Box(TConcrete,(A+B)*.5-Q.RotateVector(FVector::UpVector)*13,FVector(L,W,24),FColor(120,116,108),200,Q);
  {FTurn T(*this,A,0);const double K=D.Z/D.X;Quad(TCarpet,FVector(30,-W*.4,30*K+.8),FVector(D.X-20,-W*.4,(D.X-20)*K+.8),FVector(D.X-60,W*.44,(D.X-60)*K+.8),FVector(80,W*.44,80*K+.8),FColor(110,28,34),200);}
  for(int k=0;k<9;k++){const FVector P=B+FVector(0,-W*.5f+(k+.5f)*W/9,-12);Tube(TRust,P,P+FVector(R.FRandRange(10,40),R.FRandRange(-9,9),R.FRandRange(-14,22)),1.2f,1.2f,5,Rusty,false);}
  Strew(Span(A.X-160,A.Y-W*.45,A.X+40,A.Y+W*.45),.6f,16,{LRubble,LRubble,LSplinter});
 }
 // ---- 13: a floor being rebuilt ----------------------------------------------------------------------------
 void Floor13(){
  FStorey S(*this,13);const float H=Up(13)-20;const auto Sh=Shafts_();Plate(Span(-HX,HF,HX,HB),Sh);Shell(13,Bare_);for(int s:{-1,1})StairWell(s,13);Lay(Span(-HX,HF,HX,HB),Sh,TConcrete,FColor(124,120,112));Ceiling(Span(-HX,HF,HX,HB),H,Sh,TConcrete,FColor(116,112,106));
  Wall(FVector(-HX,CorN,0),FVector(-1600,CorN,0),H,{{HX-1775,180,0,212,HFire}},Bare_,Stair_);Wall(FVector(1600,CorN,0),FVector(HX,CorN,0),H,{{175,180,0,212,HFire}},Bare_,Stair_);Wall(FVector(-400,CorN,0),FVector(400,CorN,0),H,{{400,600,0,250,HOpen}},Bare_,Bare_);for(int e:{-1,1})Wall(FVector(e*400,CorN,0),FVector(e*400,HB,0),H,{},Bare_,Bare_);Lifts(13,1,2,1);
  // boarded walls that are up already, and rows of studs
  Wall(FVector(800,CorS,0),FVector(800,HF,0),H,{{305,200,0,230,HOpen},{560,160,0,210,HWeak}},Bare_,Bare_);Wall(FVector(-800,HF,0),FVector(-800,CorN-100,0),H,{{251,200,0,230,HOpen},{600,160,0,210,HWeak}},Bare_,Bare_);Wall(FVector(-1200,CorN,0),FVector(-1200,HB,0),H,{{305,200,0,230,HOpen}},Bare_,Bare_);Wall(FVector(1100,CorN,0),FVector(1100,HB,0),H,{{355,200,0,230,HOpen}},Bare_,Bare_);
  if(!Blind)for(float Y:{CorS,CorN})for(float X=-1540;X<1560;X+=60)if(FMath::Abs(X)>470&&FMath::Fmod(X+4000,700.f)>210)Box(TSteelB,FVector(X,Y,H*.5f),FVector(5,7,H),FColor(176,178,178),160);
  for(float X:{-1300.f,-400.f,500.f,1400.f})Light(FVector(X,-200,170),FColor(255,226,180),900,3600,.7f,X==500.f?3:0);
  Entry(FVector(-1525,1025,0));Entry(FVector(1525,1025,0));Entry(FVector(-1925,-625,0));Entry(FVector(1925,-625,0));Arrive(13);for(const FVector& P:{FVector(-1400,-300,0),FVector(0,-300,0),FVector(1400,-300,0),FVector(-1000,700,0),FVector(1400,700,0)})Check(P);DressSite(H);
 }
 // ---- 14: plant and the engineer's workshop -------------------------------------------------------------------
 void Floor14(){
  FStorey S(*this,14);const float H=Up(14)-20;const auto Sh=Shafts_();Plate(Span(-HX,HF,HX,HB),Sh);Shell(14,Bare_);for(int s:{-1,1})StairWell(s,14);Lay(Span(-HX,HF,HX,HB),Sh,TConcrete,FColor(112,110,106));Ceiling(Span(-HX,HF,HX,HB),H,Sh,TConcrete,FColor(104,102,98));
  Wall(FVector(-HX,CorN,0),FVector(HX,CorN,0),H,{{HX-1775,180,0,212,HFire},{HX,600,0,250,HOpen},{HX-1000,200,0,240,HOpen},{HX+975,100,0,212,HDoor},{HX+1775,180,0,212,HFire}},Service_,Service_);for(int e:{-1,1})Wall(FVector(e*400,CorN,0),FVector(e*400,HB,0),H,{},Service_,Service_);Lifts(14,2,1,0);
  // a row of machines on plinths with a way on both sides
  for(int k=0;k<4;k++){const float X=-1350+k*900;Prop(TEXT("h_chiller"),FVector(X,-300,0),90);Pipe({FVector(X-120,-300,220),FVector(X-120,-300,310),FVector(X-120,60,310)},9,TMetal,FColor(110,116,112),H);}
  for(float X:{-1300.f,-450.f,450.f,1300.f})Fitting_(FVector(X,-60,H),X!=450.f,Cold,900,3000,X<-1000?2:X>1000?1:0,true);Fitting_(FVector(1000,700,H-60),true,Warm,820,3400,0,true);Fitting_(FVector(-1000,700,H-60),true,Cold,820,2400,3,true);for(int e:{-1,1})Rods_(FVector(e*1000,700,H-60),H);
  // the bench, back to the north wall, and the machine tool with the lens on it
  {const FVector P(1000,1010,0);Solid(P+FVector(0,0,45),FVector(240,84,90),0,TEXT("Wood"));for(int e:{-1,1})Box(TWood,P+FVector(e*108,0,41),FVector(10,76,82),FColor(110,88,62),160);Box(TWood,P+FVector(0,0,86),FVector(240,84,8),FColor(134,106,74),160);Box(TWood,P+FVector(0,0,24),FVector(210,70,4),FColor(100,80,58),160);
   Mark(TEXT("workbench"),P+FVector(0,-100,0),90);Mark(TEXT("workbench_top"),P+FVector(0,0,90),-90);Mark(TEXT("piece_lens"),FVector(1300,800,0),90);Mark(TEXT("piece_lens_thing"),FVector(1300,920,104),-90);Solid(FVector(1300,960,50),FVector(130,140,100),0,TEXT("Metal"));Box(TMetal,FVector(1300,960,50),FVector(130,140,100),FColor(84,98,92),160);}
  Entry(FVector(-1525,1025,0));Entry(FVector(-1625,-625,0));Entry(FVector(1925,-625,0));Entry(FVector(475,1025,0));Arrive(14);CrateMark(14,FVector(475,440,0),90);for(const FVector& P:{FVector(-1000,700,0),FVector(1000,700,0),FVector(0,-60,0),FVector(0,-560,0),FVector(1300,-60,0)})Check(P);DressPlant(H);
 }
 // ---- 15: the Meridian Suite ------------------------------------------------------------------------------------
 void Floor15(){
  FStorey S(*this,15);const float H=Up(15)-20;const auto Sh=Shafts_();Plate(Span(-HX,HF,HX,HB),Sh);const FFace Pn{TPaper,FColor(120,104,84),TPanel,Walnut,140,true};Shell(15,Pn);for(int s:{-1,1})StairWell(s,15);
  Lay(Span(-HX,HF,HX,CorS),{},TPanel,FColor(150,112,78));Lay(Span(-HX,CorS,HX,CorN),{},TMarble,FColor(205,195,178));Lay(Span(-394,CorN,394,560),{},TMarble,FColor(205,195,178));const FTownRect Bath=Span(406,700,706,HB);for(int e:{-1,1})Lay(Span(e*406,CorN,e*1594,HB),e>0?TArray<FTownRect>{Bath}:TArray<FTownRect>{},TCarpetPlain,FColor(96,88,84));Lay(Bath,{},TTile,FColor(176,178,168));Ceiling(Span(-HX,HF,HX,HB),H-20,Sh,TFine,Ivory);
  Wall(FVector(HX,CorS,0),FVector(-HX,CorS,0),H,{{HX-1275,160,0,240,HOpen},{HX,500,0,280,HOpen},{HX+1275,160,0,240,HOpen}},Pn,Pn);Wall(FVector(-HX,CorN,0),FVector(HX,CorN,0),H,{{HX-1775,180,0,212,HFire},{HX-1000,160,0,240,HOpen},{HX,600,0,260,HOpen},{HX+975,160,0,240,HOpen},{HX+1775,180,0,212,HFire}},Pn,Pn);
  for(int e:{-1,1}){Wall(FVector(e*400,CorN,0),FVector(e*400,HB,0),H,{},Pn,Pn);Wall(FVector(e*800,CorS,0),FVector(e*800,HF,0),H,{{405,200,0,260,HOpen},{640,150,0,210,HWeak}},Pn,Pn);}Lifts(15,1,0,2);
  Wall(FVector(706,HB,0),FVector(706,694,0),H,{{HB-800,110,0,212,HOpen}},Bath_,Pn);Wall(FVector(400,700,0),FVector(706,700,0),H,{},Pn,Bath_);Fitting_(FVector(560,880,H-20),true,Warm,460,1500); // the bath of the suite
  for(float X:{-1400.f,0.f,1400.f})Fitting_(FVector(X,-300,H-20),true,Warm,1000,3600,X>0?1:0);for(float X:{-1000.f,1000.f})Fitting_(FVector(X,700,H-20),true,Warm,820,2800,X<0?3:0);for(float X:{-1300.f,1300.f})Fitting_(FVector(X,200,H-20),true,Warm);
  Entry(FVector(-1525,1025,0));Entry(FVector(1525,1025,0));Entry(FVector(1925,-625,0));Entry(FVector(-1925,-625,0));Arrive(15);for(const FVector& P:{FVector(-1400,-300,0),FVector(0,-300,0),FVector(1400,-300,0),FVector(-1000,700,0),FVector(1000,700,0)})Check(P);DressSuite(H);
 }
 // ---- both fire stairs from 2 to the roof -------------------------------------------------------------------------
 void Stairs(){
  for(int Fl=2;Fl<=Top;Fl++)for(int Side:{-1,1}){FStorey S(*this,Fl);Flights(Side,Fl);const bool Way_=Fl!=8&&(Fl%2?Side<0:Side>0);if(Fl==Top&&Side>0){const float X=FlightX(1,false);Shut(Span(X-84,StepY+6,X+84,StepY+RunOf(Up(Fl)*.5f)),235,TConcrete,FColor(130,124,114),45);}else if(!Way_)StairShut(Side,Fl);}
 }
};
