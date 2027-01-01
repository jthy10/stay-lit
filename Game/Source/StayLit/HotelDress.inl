// What stands on the Meridian's own storeys: lobby and bar, ballroom, kitchen, restaurant, pool, gym, the site on 13, plant and workshop, the suite.
// Furniture faces +Y at yaw 0, -X at 90, -Y at 180, +X at -90. Colliders come first; what is only to look at comes after `if(Blind)`.
struct FHotelDress:FHotelFamilies {
 void Table_(FVector P,int Chairs,float Rd,const TCHAR* Slab,const TCHAR* Seat,int Fallen=0){ // a table with its chairs; the last Fallen of them lie on the floor
  Prop(Slab,P,0,1,FColor::White,TEXT("Wood"));FOwn Own(*this,P);const float Turn=R.FRandRange(0,360);for(int i=0;i<Chairs;i++){const float A=Turn+i*360.f/Chairs,C=FMath::Cos(A*PI/180),S=FMath::Sin(A*PI/180);if(i>=Chairs-Fallen)Model(Seat,P+FVector(C*(Rd+50),S*(Rd+50),24),R.FRandRange(0,360),1,FColor::White,FRotator(0,0,88));else Prop(Seat,P+FVector(C*Rd,S*Rd,0),A+90+R.FRandRange(-9,9),1,FColor::White,TEXT("Wood"),.8f);}
 }
 void Hung(FVector P,float Drop_,float Radius=1100,float Watts=4600,int Flick=0){ // P on the ceiling
  const float H=PropSize(TEXT("h_chandelier")).Z;Model(TEXT("h_chandelier"),P-FVector(0,0,H+Drop_));if(Blind)return;if(Drop_>1)Tube(TMetal,P-FVector(0,0,Drop_+2),P,1.4f,1.4f,6,Gilt,false);
  Tube(TFine,P-FVector(0,0,3),P,46,54,32,Ivory);Tube(TFine,P-FVector(0,0,7),P-FVector(0,0,3),22,34,32,Mix(Ivory,.95f));Light(P-FVector(0,0,Drop_+H*.45f),Warm,Radius,Watts,.4f,Flick)->ComponentTags.AddUnique(TEXT("Grazing")); // a rose of plaster round its hook
 }
 // Where the keys hang: a cabinet of pigeonholes, a storey to a row. The keys of those who never came down again are the ones that are gone.
 void Keys_(FVector P,float Yaw){
  if(Blind)return;FTurn T(*this,P,Yaw);FOwn Own(*this,FVector::ZeroVector);const float W=300,H=124,Cx=W/15,Cz=H/7;Box(TPanel,FVector(0,-1.5f,0),FVector(W+10,3,H+10),Mix(Walnut,.55f),160);
  for(int i=0;i<=15;i++)Box(TPanel,FVector(-W*.5f+i*Cx,-9,0),FVector(1.6f,15,H),Walnut,160);for(int j=0;j<=7;j++)Box(TPanel,FVector(0,-9.4f,-H*.5f+j*Cz),FVector(W+1.6f,16,1.8f),Walnut,160);Box(TPanel,FVector(0,-9,H*.5f+5),FVector(W+18,22,7),Mix(Walnut,.85f),160);
  for(int i=0;i<15;i++)for(int j=0;j<7;j++){const FVector Q(-W*.5f+(i+.5f)*Cx,-6,-H*.5f+(j+.5f)*Cz);if(R.FRand()<.62f){Tube(TBrass,Q+FVector(0,3,5),Q+FVector(0,-3,5),.5f,.5f,6,Gilt);Box(TBrass,Q+FVector(0,-2,0),FVector(1.2f,.5f,9),Gilt,60);Box(TPanel,Q+FVector(0,-2.6f,-4),FVector(5,1.2f,5),FColor(150,34,30),60);}else if(R.FRand()<.4f)Box(TFine,Q+FVector(R.FRandRange(-2,2),-3,-6.5f),FVector(12,9,.5f),FColor(214,208,190),60,FRotator(0,R.FRandRange(-20,20),0));}
 }
 void DeskBell_(FVector P){if(Blind)return;Tube(TDark,P,P+FVector(0,0,1.4f),4.6f,4.4f,20,FColor(20,18,16));static const float Rd[]={4.4f,4.2f,3.4f,1.9f,.7f};for(int i=0;i<4;i++)Tube(TBrass,P+FVector(0,0,1.8f+i*1.05f),P+FVector(0,0,2.85f+i*1.05f),Rd[i],Rd[i+1],20,Gilt);Tube(TBrass,P+FVector(0,0,6),P+FVector(0,0,7.4f),.8f,.8f,10,Gilt);}
 void Counter_(FVector P,float Yaw,float L){FTurn T(*this,P,Yaw);Solid(FVector(0,0,56),FVector(L,66,112),0,TEXT("Wood"));Box(TPanel,FVector(0,0,52),FVector(L-8,54,104),Walnut,160);Box(TMarble,FVector(0,0,108),FVector(L,70,8),FColor(84,76,68),160);Box(TBrass,FVector(0,0,8),FVector(L-2,60,16),Gilt,160);for(float X=-L*.5f+60;X<L*.5f-30;X+=110)Box(TBrass,FVector(X,28,58),FVector(3,3,78),Gilt,100);}

 void DressLobby(float H){
  FOwn Own(*this,FVector(0,0,10));
  // reception along the west wall
  Counter_(FVector(-1700,-260,0),-90,520);Prop(TEXT("sideboard"),FVector(-1945,-260,0),-90,1,FColor::White,TEXT("Wood"));Prop(TEXT("desk_steel"),FVector(-1935,40,0),-90,1,FColor::White);
  // the lounge by the windows
  Prop(TEXT("h_sofa"),FVector(-1090,-600,0),0,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_sofa"),FVector(-1090,-270,0),180,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_coffeetable"),FVector(-1090,-435,0),0,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_lounge"),FVector(-885,-450,0),80,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_floorlamp"),FVector(-1240,-610,0),0);
  Prop(TEXT("h_piano"),FVector(550,205,0),200,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_luggage_cart"),FVector(290,-250,0),64);Prop(TEXT("h_luggage_cart"),FVector(-420,250,0),6);
  for(int e:{-1,1}){Prop(TEXT("h_vase_tall"),FVector(e*265,-640,0),0,1,FColor::White,TEXT("Stone"));Prop(TEXT("h_plant_a"),FVector(e*1320,270,0),e*40,1,FColor(196,180,140),TEXT("Wood"));}Prop(TEXT("h_umbrellas"),FVector(330,-648,0));
  // breakfast, still laid, and the bar behind it
  Table_(FVector(1180,-430,0),2,58,TEXT("h_cafe_table"),TEXT("h_dining_chair"),0);Table_(FVector(1130,-90,0),3,60,TEXT("h_cafe_table"),TEXT("h_dining_chair"),2);Table_(FVector(860,-570,0),3,60,TEXT("h_cafe_table"),TEXT("h_dining_chair"),1);Table_(FVector(1500,-590,0),2,60,TEXT("h_cafe_table"),TEXT("h_dining_chair"),1);
  Counter_(FVector(1690,60,0),90,420);for(int i=0;i<4;i++)Prop(TEXT("barstool"),FVector(1612,-90+i*95,0),90);Prop(TEXT("shelf_wide"),FVector(1945,60,0),90,1,FColor::White,TEXT("Wood"));
  // luggage room, loading bay
  Prop(TEXT("h_luggage_cart"),FVector(1200,620,0),20);Prop(TEXT("rack"),FVector(1100,1040,0),180);Prop(TEXT("rack"),FVector(660,1040,0),180);Prop(TEXT("h_linencart"),FVector(600,430,0),90);Prop(TEXT("h_trolley_food"),FVector(420,1500,0),-90);Prop(TEXT("bin"),FVector(1850,1200,0),90);Prop(TEXT("handtruck"),FVector(700,2200,0),180);for(int i=0;i<3;i++)Prop(TEXT("h_linencart"),FVector(500+i*150,1180,0),R.FRandRange(-12,12));
  // the luggage nobody came back for, with its own counter; the bay behind it was being unloaded
  Counter_(FVector(1150,470,0),180,260);for(int i=0;i<3;i++){Prop(TEXT("rack"),FVector(1560,640+i*95,0),90);Prop(TEXT("rack"),FVector(440,650+i*95,0),-90);}
  for(int i=0;i<4;i++)Prop(TEXT("rack"),FVector(950+i*96,2248,0),180);for(const FVector& P:{FVector(1430,2212,0),FVector(1496,2212,0),FVector(1462,2212,46.4f)})Prop(TEXT("crate_b"),P,0,1,FColor::White,TEXT("Wood"));Prop(TEXT("crate_long"),FVector(1610,2246,0),0,1,FColor::White,TEXT("Wood"));Prop(TEXT("crate_long"),FVector(1606,2246,46.5f),4,1,FColor::White,TEXT("Wood"));
  Prop(TEXT("shelf_wide"),FVector(350,1750,0),-90);Prop(TEXT("bin_clean"),FVector(345,1930,0),-90);Prop(TEXT("h_linencart"),FVector(350,2030,0),-90);Prop(TEXT("drum_blue"),FVector(345,1560,0),0);Prop(TEXT("h_luggage_cart"),FVector(1560,1180,0),8);
  RedBarrel(FVector(1880,1330,0),30);RedBarrel(FVector(1885,1500,0),75); // two near each other, so that one can set off the other
  if(Blind)return;
  for(int i=0;i<8;i++){Model(i%3?TEXT("suitcase"):TEXT("suitcase_b"),FVector(1496-(i%2)*30,610+i*36,0),84+(i*37)%15,1,Worn());Model(i%3?TEXT("suitcase_b"):TEXT("suitcase"),FVector(504+(i%2)*30,620+i*36,0),84+(i*53)%15,1,Worn());}for(int i=0;i<5;i++)Model(TEXT("carton"),FVector(1720+(i%3)*44,2244,(i/3)*34.f),i*5);for(int i=0;i<3;i++)Model(TEXT("trashbag"),FVector(1890-i*58,1140+i%2*24,0),i*70);DeskBell_(FVector(1080,470,112));
  Words(FVector(1150,326,250),TEXT("LUGGAGE"),30,FColor(190,160,96),180);
  Hung(FVector(520,-190,H),70,1500,8200);{FTurn T(*this,FVector(-330,-330,0),0);Model(TEXT("h_chandelier_dead"),FVector(0,0,8),40,1,FColor::White,FRotator(0,0,64));Strew(Span(-150,-130,150,130),.6f,40,{LShard,LShard,LRubble});for(int i=0;i<6;i++)Tube(TMetal,FVector(-20+i*5,30,60),FVector(-60+i*30,90+i*9,2),.9f,.9f,5,Gilt,false);} // one came down
  // behind the desk: the keys, the name of the place, a lamp left on
  Keys_(FVector(-1974,-260,176),90);Box(TPanel,FVector(-1973,-260,296),FVector(6,330,62),Mix(Walnut,.6f),160);for(int e:{-1,1})Box(TBrass,FVector(-1969.5f,-260,296+e*28),FVector(2,322,2),Gilt,100);Words(FVector(-1968,-260,296),TEXT("RECEPTION"),46,FColor(255,206,128),90,SLit);
  Model(TEXT("h_lamp_bed"),FVector(-1712,-440,112),-90);Light(FVector(-1716,-440,156),Warm,520,1900,.3f);Light(FVector(-1840,-250,250),Warm,560,1700,.3f);DeskBell_(FVector(-1680,-262,112));Box(TFine,FVector(-1694,-330,113.2f),FVector(30,42,2.4f),FColor(214,206,184),90,FRotator(0,8,0));Box(TPanel,FVector(-1694,-330,112.4f),FVector(34,48,1),FColor(70,30,26),90,FRotator(0,8,0)); // the guest book, open
  Words(FVector(1962,60,300),TEXT("THE SEXTANT BAR"),34,FColor(255,170,90),-90,SLit);Light(FVector(1840,60,240),Warm,520,1700,.3f);
  // moulding and picture rail all round, and beams over the pillars: a ceiling this size has a frame
  Cornice_(FVector(HX,HF,0),FVector(-HX,HF,0),H,546,1.5f);Cornice_(FVector(-HX,HF,0),FVector(-HX,CorN-6,0),H,546,1.5f);Cornice_(FVector(-HX,CorN-6,0),FVector(HX,CorN-6,0),H,546,1.5f);Cornice_(FVector(HX,CorN-6,0),FVector(HX,HF,0),H,546,1.5f);
  for(float X:{-1500.f,-700.f,700.f,1500.f}){Box(TFine,FVector(X,(HF+CorN)*.5f,H-13),FVector(52,CorN-HF,26),Ivory,200);Box(TFine,FVector(X,(HF+CorN)*.5f,H-28),FVector(38,CorN-HF,5),Mix(Ivory,.95f),200);}for(float Y:{-360.f,80.f})Box(TFine,FVector(0,Y,H-11),FVector(HX*2,48,22),Ivory,200);
  for(int i=0;i<3;i++){Model(TEXT("h_phone"),FVector(-1700,-440+i*170,112),R.FRandRange(-120,-60));Model(TEXT("bottles"),FVector(1690,-70+i*110,112),R.FRandRange(0,360));}Model(TEXT("till"),FVector(1700,200,112),90);
  for(float X:{-1500.f,-700.f,700.f,1500.f})for(float Y:{-360.f,80.f})for(int e:{-1,1})Sconce_(FVector(X,Y+e*40,200),e<0?180:0,(int(X)+int(Y)+e*100+9000)%3!=0,FColor::White,900);
  for(float X:{-560.f,560.f})Model(TEXT("h_picture_large"),FVector(X,312,190),180);for(float Y:{-560.f,260.f})Model(TEXT("h_picture_large"),FVector(-1968,Y,190),-90);
  for(int i=0;i<9;i++)Model(i%2?TEXT("suitcase"):TEXT("suitcase_b"),FVector(R.FRandRange(-500,900),R.FRandRange(-600,250),0),R.FRandRange(0,360),1,Worn());
  Strew(Span(-1900,-640,1900,290),1,150,{LPaper,LPaper,LShard,LRubble,LLeaf});for(int i=0;i<7;i++)Stain(i%2?GDrag:GDirt,FVector(R.FRandRange(-1300,1300),R.FRandRange(-560,260),.6f),R.FRandRange(240,480),R.FRandRange(120,300),R.FRandRange(0,360),i%2?Gore:FColor(74,70,62));Wet_(FVector(0,-600,.6f),560,170);Wet_(FVector(120,-420,.6f),360,220,30);
  Swing(FVector(-560,-190,H),0,4,.9f,[&]{for(int i=0;i<3;i++)Tube(TDark,FVector(i*7,0,0),FVector(i*16-10,i*9,-130-i*50),1.1f,1.1f,5,FColor(16,16,17),false);});
 }
 void DressTwo(float H){
  FOwn Own(*this,FVector(0,1700,10));
  static const float At_[][3]={{120,1370,2},{150,2060,1},{590,1350,1},{620,2070,3},{1130,1360,2},{1100,2060,1},{560,1720,4}};for(const auto& T:At_)Table_(FVector(T[0],T[1],0),6,98,TEXT("h_banquet_table"),TEXT("h_banquet_chair"),int(T[2]));
  Prop(TEXT("h_piano"),FVector(1850,2000,90),150,1,FColor::White,TEXT("Wood"));for(float Y:{1390.f,1480.f})Prop(TEXT("h_banquet_chair"),FVector(1860,Y,90),90,1,FColor::White,TEXT("Wood"));
  Prop(TEXT("h_sofa"),FVector(-1910,1650,0),-90,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_lounge"),FVector(-1900,1880,0),-70,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_coffeetable"),FVector(-1770,1650,0),90,1,FColor::White,TEXT("Wood"));for(float X:{-1700.f,-1260.f,-520.f})Prop(TEXT("h_plant_a"),FVector(X,2215,0),X,1,FColor(190,172,130),TEXT("Wood"));Prop(TEXT("h_vase_tall"),FVector(-450,1800,0),0,1,FColor::White,TEXT("Stone"));
  // the foyer's own places to sit and the table where the guests of the ball were ticked off
  for(float X:{-1480.f,-890.f}){Prop(TEXT("h_sofa"),FVector(X,2228,0),180,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_coffeetable"),FVector(X,2112,0),0,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_floorlamp"),FVector(X+150,2246,0));}
  Prop(TEXT("h_desk"),FVector(-446,1280,0),90,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_deskchair"),FVector(-510,1400,0),60,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_luggage_cart"),FVector(-1920,1400,0),90);for(float Y:{1560.f,1740.f})Prop(TEXT("h_sidetable"),FVector(-1936,Y+(Y>1600?40:-40),0),0,1,FColor::White,TEXT("Wood"));
  // kitchen
  for(int i=0;i<3;i++){Prop(TEXT("h_range"),FVector(-345,-560+i*130,0),-90);if(i<2)Model(TEXT("h_hood"),FVector(-330,-500+i*200,205),-90);}Prop(TEXT("h_fridge"),FVector(-320,-60,0),-90);Prop(TEXT("h_fridge"),FVector(350,-590,0),90);Prop(TEXT("h_steeltable"),FVector(-40,-520,0),90);Prop(TEXT("h_steeltable"),FVector(-40,-330,0),90);Prop(TEXT("h_sink_steel"),FVector(120,-636,0),0);Prop(TEXT("h_trolley_food"),FVector(60,-40,0),20);
  // service room on the way there
  Prop(TEXT("h_fridge"),FVector(1545,560,0),90);Prop(TEXT("h_fridge"),FVector(1545,720,0),90);Prop(TEXT("h_sink_steel"),FVector(1320,1036,0),180);Prop(TEXT("h_steeltable"),FVector(1200,560,0),0);Prop(TEXT("h_trolley_food"),FVector(780,420,0),-14);Prop(TEXT("h_trolley_food"),FVector(450,900,0),-90);Prop(TEXT("shelf_wide"),FVector(700,1050,0),180);for(int i=0;i<3;i++)Prop(TEXT("rack"),FVector(440,590+i*95,0),-90);Prop(TEXT("h_steeltable"),FVector(1190,830,0),0);for(int i=0;i<4;i++)for(int j=0;j<3-i%2;j++)Prop(TEXT("crate_milk"),FVector(1060+i*46,346,j*26.4f),0);
  // restaurant
  for(const FVector& P:{FVector(700,-560,0),FVector(1030,-570,0),FVector(1390,-560,0),FVector(1760,-555,0),FVector(780,-100,0),FVector(1150,-95,0),FVector(1800,-90,0)})Table_(P,P.X>1000?3:4,60,TEXT("h_cafe_table"),TEXT("h_dining_chair"),int(P.X)%3);
  if(Blind)return;
  for(float X:{250.f,900.f})Hung(FVector(X,1700,H),20,1000,4200,X>500?1:0);Hung(FVector(-1000,1880,H),16,1000,4200);for(float X:{-1330.f,-740.f})Light(FVector(X,2190,158),Warm,520,1300,.3f);Light(FVector(-1700,1400,300),Warm,760,2400,.3f); // the floor lamps by the sofas, and the dark end of the foyer
  for(float Y:{1330.f,1500.f,1690.f,1880.f,2070.f}){FTurn T(*this,FVector(1968,Y,90),90);Curtain(0,0,330,190,-10,FColor(120,30,36));}Box(TBrass,FVector(1955,1700,424),FVector(4,860,4),Gilt,100);
  for(float X:{-150.f,450.f,950.f,1450.f})for(int e:{0,1})if(e||FMath::Abs(X-975)>150)Sconce_(FVector(X,e?2268:1108,210),e?180:0,(int(X)/50+e)%2==0,FColor::White,700);for(float Y:{1300.f,1560.f})Model(TEXT("h_picture_large"),FVector(-1968,Y,150),-90);Model(TEXT("h_picture_large"),FVector(1200,-672,140),0);
  Strew(Span(-300,1160,1500,2220),1,110,{LPaper,LShard,LPaper,LLeaf});Strew(Span(-1900,1150,-480,2220),1,40,{LPaper,LRubble,LLeaf});Strew(Span(420,-650,1950,60),1,60,{LShard,LPaper,LPaper});Strew(Span(-380,-650,380,60),1,30,{LShard,LCans,LPaper});
  for(int i=0;i<8;i++)Stain(i%2?GDrag:GBlood,FVector(R.FRandRange(-250,1450),R.FRandRange(1250,2150),.6f),R.FRandRange(180,420),R.FRandRange(110,240),R.FRandRange(0,360),Gore);for(int i=0;i<4;i++)Wet_(FVector(R.FRandRange(-300,300),R.FRandRange(-600,0),.6f),240,180,R.FRandRange(0,360));
  for(int i=0;i<12;i++)Swing(FVector(-200+i*145,1180+(i%3)*420,H),i*30.f,7,1.2f,[&]{const float L_=70+(i*37)%80;Drape(TCloth,1,10,[&](int a,int b){const float E=(a-.5f)*6,W_=b*.75f+i;return FVector(E*FMath::Cos(W_)+b*.5f*FMath::Sin(b*.8f+i),E*FMath::Sin(W_),-L_*b/10);},i%3?FColor(196,160,84):FColor(150,44,40),60);}); // paper streamers of a party nobody took down
 }
 void DressPool(float H){
  FOwn Own(*this,FVector(-900,0,10));const FColor T(228,232,226);
  for(int i=0;i<3;i++)Prop(TEXT("h_lounger"),FVector(-1360+i*300,34,0),90,1,T);for(int i=0;i<4;i++)Prop(TEXT("h_lounger"),FVector(-1860,-600+i*105,0),-90,1,T);for(int i=0;i<2;i++)Prop(TEXT("h_plant_a"),FVector(-80,i?-60:-620,0),i*70,1,FColor(150,128,84),TEXT("Wood"));Prop(TEXT("h_linencart"),FVector(-300,30,0),0);
  for(int i=0;i<4;i++)Prop(TEXT("h_treadmill"),FVector(260+i*150,-560,0),180);for(int i=0;i<4;i++)Prop(TEXT("h_bike"),FVector(960+i*110,-590,0),180);Prop(TEXT("h_weights"),FVector(1600,-630,0),0);Prop(TEXT("h_weights"),FVector(1930,-330,0),90);Prop(TEXT("bench_street"),FVector(1000,-60,0),0,1,FColor(90,92,96),TEXT("Wood"));
  // changing rooms in the west, massage and the pump room in the east
  for(int i=0;i<5;i++)Prop(TEXT("lockers"),FVector(-1500+i*110,1040,0),180);Prop(TEXT("bench_red"),FVector(-1250,820,0),0,1,FColor(150,140,120),TEXT("Wood"));for(int i=0;i<3;i++)Prop(TEXT("h_vanity"),FVector(-560+i*-120,356,0),0,1,FColor::White,TEXT("Stone"));
  Prop(TEXT("daybed"),FVector(620,980,0),0,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_tank"),FVector(1480,960,0));Prop(TEXT("h_pump"),FVector(1300,1000,0),0);Prop(TEXT("h_boiler"),FVector(1080,930,0),180);
  if(Blind)return;
  Stain(GPuddle,FVector(-760,-360,-129.4f),620,330,0,FColor(26,38,34));Stain(GPuddle,FVector(-1100,-330,-129.4f),420,280,40,FColor(26,38,34));Stain(GMold,FVector(-900,-300,-129.2f),500,320,20,Mould);Stain(GBlood,FVector(-700,-470,-129.1f),240,160,30,Gore);
  Quad(TPoolWater,FVector(-1230,-556,-118),FVector(-504,-556,-118),FVector(-504,-164,-118),FVector(-1230,-164,-118),FColor(40,60,50),300);
  for(int e:{-1,1})Tube(TMetal,FVector(-560,-360+e*160,-120),FVector(-560,-360+e*160,60),2.2f,2.2f,8,FColor(200,202,200),false);for(int i=0;i<4;i++)Tube(TMetal,FVector(-520,-230,-100+i*32),FVector(-520,-185,-100+i*32),1.6f,1.6f,6,FColor(200,202,200),false);
  Words(FVector(-1000,72.5f,250),TEXT("NO DIVING"),26,FColor(40,70,120),180-180);for(int i=0;i<5;i++)Model(TEXT("h_mirror_tall"),FVector(9,-640+i*62,30),-90);
  Strew(Span(-1950,-650,-20,60),1,40,{LRubble,LShard,LPaper});Strew(Span(20,-650,1950,60),1,40,{LPaper,LRubble,LShard});for(int i=0;i<5;i++)Wet_(FVector(R.FRandRange(-1900,-60),R.FRandRange(-120,40),.6f),280,150,R.FRandRange(-20,20),FColor(48,60,60));for(int i=0;i<4;i++)Stain(GDrag,FVector(300+i*420,-280,.6f),300,130,R.FRandRange(-20,20),Gore);
 }
 void DressSite(float H){
  FOwn Own(*this,FVector(0,0,10));
  for(const FVector4& D:{FVector4(-1500,-560,0,0),FVector4(300,-590,90,0),FVector4(1450,-560,20,0),FVector4(-650,600,80,0)})Prop(TEXT("h_drywall"),FVector(D.X,D.Y,0),D.Z,1,FColor::White,TEXT("Wood"));for(const FVector& P:{FVector(-350,-560,0),FVector(1050,-540,0),FVector(600,620,0)})Prop(TEXT("h_scaffold"),P,int(P.X)%40,1,FColor::White,TEXT("Metal"));
  for(float X:{-1300.f,-400.f,500.f,1400.f})Prop(TEXT("h_worklight"),FVector(X,-200,0),X*.1f);Prop(TEXT("sawbench"),FVector(-150,-60,0),15);Prop(TEXT("cement"),FVector(1750,-600,0),0,1,FColor::White,TEXT("Dirt"));Prop(TEXT("toolchest"),FVector(-1000,1040,0),180);Prop(TEXT("cement"),FVector(1400,1020,0),90,1,FColor::White,TEXT("Dirt"));Prop(TEXT("trolley"),FVector(-1750,-300,0),70);RedBarrel(FVector(1180,-610,0),50);
  if(Blind)return;
  Model(TEXT("ladder"),FVector(760,-20,0),90,1,FColor::White);Model(TEXT("toolbox"),FVector(-250,-180,0),30);for(int i=0;i<6;i++){const float X=-1650+i*640;Swing(FVector(X,-672,H-30),0,5,.8f,[&]{Drape(TCloth,8,6,[&](int a,int b){return FVector(-90+a*22.5,6+5*FMath::Sin(a*1.7+b),-(H-50)*b/6.);},FColor(186,192,190),200);});}
  Strew(Span(-1900,-640,1900,1040),1,150,{LRubble,LSplinter,LPaper,LSplinter});for(int i=0;i<12;i++)Stain(GDirt,FVector(R.FRandRange(-1800,1800),R.FRandRange(-600,280),.5f),R.FRandRange(260,480),R.FRandRange(220,380),R.FRandRange(0,360),FColor(168,164,154));for(int i=0;i<3;i++)Stain(GDrag,FVector(-900+i*900,200,.7f),340,120,R.FRandRange(-10,10),Gore);
 }
 void DressPlant(float H){
  FOwn Own(*this,FVector(0,0,10));for(int i=0;i<2;i++)Prop(TEXT("h_boiler"),FVector(-1280+i*330,940,0),180);Prop(TEXT("h_tank"),FVector(-520,960,0));Prop(TEXT("h_pump"),FVector(-600,480,0),90);Prop(TEXT("h_pump"),FVector(1850,-560,0),0);Prop(TEXT("h_tank"),FVector(-1860,-560,0));Prop(TEXT("cabinet_elec"),FVector(60,-640,0),0);
  // the engineer kept his room tidy
  Prop(TEXT("toolchest"),FVector(760,1030,0),180);Prop(TEXT("drillpress"),FVector(600,1020,0),180);Prop(TEXT("shelf_tall"),FVector(440,900,0),-90);Prop(TEXT("shelf_grey"),FVector(1560,600,0),90);Prop(TEXT("stool"),FVector(1130,900,0),0,1,FColor::White,TEXT("Wood"));RedBarrel(FVector(-850,-590,0),10);
  if(Blind)return;
  for(float Y:{-520.f,-60.f,30.f})Pipe({FVector(-1960,Y,H-40),FVector(1960,Y,H-40)},Y<-500?15:8,TMetal,FColor(110,116,112),H);for(float X:{-900.f,900.f})Pipe({FVector(X,-660,H-70),FVector(X,60,H-70)},11,TRust,FColor(140,116,96),H);
  Model(TEXT("toolbox"),FVector(1085,1026,90),160);Model(TEXT("lamp_cage"),FVector(1000,1070,200),180);for(int i=0;i<6;i++)Stain(i%2?GPuddle:GRust,FVector(R.FRandRange(-1700,1700),R.FRandRange(-600,60),.6f),R.FRandRange(200,420),R.FRandRange(160,260),R.FRandRange(0,360),i%2?FColor(16,17,14):Rusty);Strew(Span(-1900,-640,1900,300),1,50,{LRubble,LPaper,LCans});
 }
 void DressSuite(float H){
  FOwn Own(*this,FVector(0,0,10));
  Prop(TEXT("h_piano"),FVector(-480,-540,0),30,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_sofa"),FVector(120,-600,0),0,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_coffeetable"),FVector(120,-470,0),0,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_lounge"),FVector(320,-460,0),70,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_floorlamp"),FVector(-40,-620,0));Prop(TEXT("h_vase_tall"),FVector(700,20,0),0,1,FColor::White,TEXT("Stone"));
  Prop(TEXT("table_long"),FVector(-1420,-400,0),0,1,FColor::White,TEXT("Wood"));for(int e:{-1,1})for(int i=0;i<3;i++)Prop(TEXT("h_dining_chair"),FVector(-1500+i*80,-400+e*78,0),e<0?0:180,1,FColor::White,TEXT("Wood"),.8f);Prop(TEXT("sideboard"),FVector(-1420,-640,0),0,1,FColor::White,TEXT("Wood"));
  Counter_(FVector(1500,-560,0),0,360);Prop(TEXT("cabinet_glass"),FVector(1940,-380,0),90,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_easychair"),FVector(1000,-560,0),20,1,FColor::White,TEXT("Wood"));
  Prop(TEXT("bookshelf"),FVector(-1560,650,0),-90,1,FColor::White,TEXT("Wood"));Prop(TEXT("bookshelf"),FVector(-1560,900,0),-90,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_desk"),FVector(-780,980,0),180,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_easychair"),FVector(-480,900,0),130,1,FColor::White,TEXT("Wood"));
  Sconce_(FVector(553,694,180),180,true,FColor::White,1100); // the outer wall of the bath, black without it
  Prop(TEXT("h_bed"),FVector(1200,960,0),180,1,FColor::White,TEXT("Wood"));for(int e:{-1,1}){Prop(TEXT("h_nightstand"),FVector(1200+e*120,1046,0),180,1,FColor::White,TEXT("Wood"));Model(TEXT("h_lamp_bed"),FVector(1200+e*120,1046,58),180);}Prop(TEXT("h_wardrobe"),FVector(1560,700,0),90,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_tub"),FVector(560,1018,0),180,1,FColor::White);Prop(TEXT("h_toilet"),FVector(446,900,0),-90,1,FColor::White,TEXT("Stone"));Prop(TEXT("h_vanity"),FVector(520,740,0),0,1,FColor::White,TEXT("Stone"));
  // groups to sit in along the walls of all three front rooms, study and bedroom; the way through the middle stays free
  for(float X:{-1640.f,-540.f,1640.f}){const int e=X<-1000?-1:1;Prop(TEXT("h_sofa"),FVector(X,24,0),180,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_coffeetable"),FVector(X,-86,0),0,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_lounge"),FVector(X+e*152,-92,0),e*66,1,FColor::White,TEXT("Wood"));}
  for(float X:{-1926.f,1926.f})Prop(TEXT("h_plant_a"),FVector(X,24,0),X,1,FColor(196,180,140),TEXT("Wood"));Prop(TEXT("sideboard"),FVector(560,44,0),180,1,FColor::White,TEXT("Wood"));
  Prop(TEXT("h_sofa"),FVector(-459,560,0),90,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_coffeetable"),FVector(-582,560,0),90,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_floorlamp"),FVector(-440,410,0));Prop(TEXT("h_plant_b"),FVector(-1556,400,0),0,1,FColor::White,TEXT("Wood"));
  Prop(TEXT("h_dresser"),FVector(1330,346,0),0,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_lounge"),FVector(470,570,0),-60,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_sidetable"),FVector(446,470,0),0,1,FColor::White,TEXT("Wood"));Prop(TEXT("h_floorlamp"),FVector(446,656,0));
  if(Blind)return;
  Model(TEXT("h_vase"),FVector(530,44,83),0);Model(TEXT("h_lamp_bed"),FVector(600,44,83),180);Model(TEXT("h_phone"),FVector(446,470,56),-90);Model(TEXT("h_mirror"),FVector(1330,323,135),0);
  for(const FTownRect& Rg:{Span(-1800,-150,-1500,64),Span(-700,-150,-400,64),Span(1500,-150,1800,64),Span(1060,780,1340,1040),Span(-700,440,-420,680)})Lay(Rg,{},TCarpet,FColor(64,44,58),.9f);
  Hung(FVector(0,-300,H-20),24);for(float X:{-600.f,600.f})Model(TEXT("h_picture_large"),FVector(X,312,150),180);for(float X:{-1500.f,-850.f,-400.f,400.f,850.f,1500.f})Sconce_(FVector(X,306,180),180,X<0||X>1000,FColor::White,700);Cornice_(FVector(HX,HF,0),FVector(-HX,HF,0),H-20,0,1.2f);Cornice_(FVector(-HX,314,0),FVector(HX,314,0),H-20,0,1.2f);Model(TEXT("h_picture_large"),FVector(1200,1068,165),180);Model(TEXT("h_mirror"),FVector(520,709,112),0);Model(TEXT("h_shower_curtain"),FVector(560,980,0),180);
  for(int i=0;i<10;i++){const float X=(BayX(i)+BayX(i+1))*.5f;for(int e:{-1,1})Curtain(X+e*116,4,270,62,-668,FColor(74,40,52));}Strew(Span(-1900,-640,1900,300),1,70,{LPaper,LShard,LPaper});for(int i=0;i<4;i++)Stain(i%2?GDrag:GBlood,FVector(R.FRandRange(-1500,1500),R.FRandRange(-250,280),.7f),300,170,R.FRandRange(0,360),Gore);
 }
};
