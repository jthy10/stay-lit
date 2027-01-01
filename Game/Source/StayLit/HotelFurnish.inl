// What stands in the guest rooms and corridors of the Meridian, and what the last weeks did to it. A room is 400 wide and 756 deep; V counts
// from the side its door is on, so neighbours are mirrored. The way in runs at V 75 as far as y 305, there it changes to V 125 up to the
// window: walking cells are 50 wide and need 36 to everything solid, so nothing may stand nearer to those two lines.
struct FHotelFurnish:FHotelRooms {
 static constexpr const TCHAR* Paintings[4]={TEXT("h_picture_a"),TEXT("h_picture_b"),TEXT("h_picture_c"),TEXT("h_picture_d")};
 FColor Cloth_(int Mood) const{return Mood==1?FColor(70,62,56):Mood==2?FColor(176,170,150):Mood==4?FColor(206,204,214):FColor(235,230,220);}
 // The hole in a party wall takes the wall from y 600 on: nothing stands there.
 virtual void Furnish_(int Fl,int Bay,bool Low,const FPlan& P) override{
  if(Families&&Bay==4)return; // 1204 is furnished by hand, see HotelFamilies.inl
  FOwn Own(*this,FVector(200,378,0));const auto X=[&](float V){return Low?V:400-V;};const float Up_=Low?90:-90;const int M=P.Mood,Seed=Fl*7+Bay*3;const bool Burnt=M==1,Wet=M==2,Wreck=M==5,Bare=M==3;const FColor T=Cloth_(M);
  bool Hl=false,Hh=false;if(Bay<10){const int A=Low?Bay+1:Bay,B=Low?Bay:Bay+1;Hl=(P.Holes>>A)&1;Hh=(P.Holes>>B)&1;} // the door side is at the high x of a front bay when Low, because the room is turned
  // bath
  Prop(TEXT("h_tub"),FVector(X(305),50,0),0,1,Burnt?FColor(120,112,104):FColor::White,TEXT("Metal"));Prop(TEXT("h_toilet"),FVector(X(350),188,0),180,1,T,TEXT("Stone"));Prop(TEXT("h_vanity"),FVector(X(262),197,0),180,1,T,TEXT("Stone"));
  Model(TEXT("h_mirror"),FVector(X(262),221,112),180);if(!Burnt&&Seed%3)Model(TEXT("h_shower_curtain"),FVector(X(305),88,0),0,1,T);if(Seed%2)Model(TEXT("h_towels"),FVector(X(150),182,120),Low?-90:90,1,T);
  if(M==7){ // the laundry
   for(float Y:{310.f,436.f})Prop(TEXT("h_washer"),FVector(X(334),Y,0),Up_);if(!Hh)Prop(TEXT("h_dryer"),FVector(X(332),580,0),Up_);Prop(TEXT("h_linencart"),FVector(X(40),420,0),-Up_);Prop(TEXT("h_steeltable"),FVector(X(42),545,0),-Up_);
   if(!Blind){for(int i=0;i<4;i++)Model(TEXT("h_towels"),FVector(X(40),490+i*34,90),-Up_,1,T);Wet_(FVector(X(230),420,.6f),300,260,R.FRandRange(0,360));Strew(Span(60,260,340,720),.6f,9,{LPaper,LPaper,LCans});Fitting_(FVector(200,480,282),Power(Fl,30+Bay),Cold,560,2200,Bay%2?1:0,true);}
   return;}
  // bed with its two tables, opposite the dresser
  const bool Tipped=Bare&&Seed%2&&!Hh;const TCHAR* Bed=Seed%3==0&&M==6?TEXT("h_bed"):TEXT("h_bed_slept");
  if(!Tipped)Prop(Bed,FVector(X(284),385,0),Up_+(Wreck?R.FRandRange(-7,7):0),1,T,TEXT("Wood"));
  else{Model(TEXT("h_bed_slept"),FVector(X(250),715,86),180,1,T,FRotator(0,0,-88));Solid(FVector(X(250),690,100),FVector(170,60,200),0,TEXT("Wood"));} // on edge against the window
  for(int e:{0,1}){const FVector N(X(372),e?494:276,0);Prop(TEXT("h_nightstand"),N,Up_,1,T,TEXT("Wood"));if((Seed+e)%4)Model(TEXT("h_lamp_bed"),N+FVector(0,0,58),Up_,1,Burnt?FColor(90,80,70):FColor::White);else if(e)Model(TEXT("h_phone"),N+FVector(0,0,58),Up_);}
  Model(TEXT("h_picture_large"),FVector(X(390),385,152),Up_,1,Burnt?FColor(80,66,56):FColor::White,FRotator(0,0,Wreck||Burnt?R.FRandRange(-14,14):R.FRandRange(-1,1)));
  // dresser, television, minibar, wardrobe, desk
  Prop(TEXT("h_dresser"),FVector(X(32),408,0),-Up_,1,T,TEXT("Wood"));Fragile(FTelly,FVector(X(30),408,113),FVector(98,7,58),-Up_);Prop(TEXT("h_minibar"),FVector(X(33),499,0),-Up_,1,T,TEXT("Metal"));
  Model(TEXT("h_mirror_tall"),FVector(X(136),188,18),Low?90:-90);
  if(!Hl)Prop(TEXT("h_desk"),FVector(X(36),590,0),-Up_,1,T,TEXT("Wood"));Model(TEXT("h_deskchair"),FVector(X(Bare||Wreck?70:62),Hl?560:590,0),Up_+R.FRandRange(-20,20),1,T,Wreck?FRotator(0,0,84):FRotator::ZeroRotator);
  if(!Hl)Model(Paintings[Seed%4],FVector(X(11),590,Seed%4<2?140:132),-Up_,1,Burnt?FColor(80,66,56):FColor::White);
  if(!Hh)Prop(TEXT("h_wardrobe"),FVector(X(360),575,0),Up_,1,T,TEXT("Wood"));
  if(!Hh&&!Tipped){Prop(TEXT("h_easychair"),FVector(X(292),686,0),Up_+90*(Low?1:-1)+R.FRandRange(-16,16),1,T,TEXT("Wood"));Prop(TEXT("h_sidetable"),FVector(X(222),700,0),0,1,T,TEXT("Wood"));}
  if(!Hl&&Seed%2)Prop(TEXT("h_floorlamp"),FVector(X(32),700,0),0,1,T,TEXT("Metal"));
  if(Blind)return;
  // ---- only to look at from here. The lamps too: a flickering one draws lots, and the server has no lamps
  if(Power(Fl,20+Bay)&&!Wet)Light(FVector(X(352),e_(Seed),104),Warm,470,1700,.4f,Seed%5==0?1:0);
  {auto L=Light(FVector(X(108),540,186),FColor(150,172,216),860,Power(Fl,20+Bay)&&!Wet?1500:2900,.5f);L->MaxDrawDistance=2200;L->MarkRenderStateDirty();} // every room has the city in its window, a dark one has nothing else: on the line of the way in, so that it reaches the door
  Fitting_(FVector(X(75),120,282),Fl!=7&&!Burnt&&Seed%4!=0,Warm,560,1900,Seed%7==0?3:0); // over the way in: it falls through the open door
  if(Fl!=7||Seed%2){Box(TDark,FVector(X(30),408,113),FVector(5,98,58),FColor(20,20,22),160);Box(TGlass,FVector(X(33),408,114),FVector(1.2f,92,52),FColor(14,16,18),160);Box(TDark,FVector(X(30),408,82),FVector(20,34,3),FColor(20,20,22),160);}
  const FColor Drape_=M==1?FColor(52,44,38):Seed%2?FColor(128,52,50):FColor(92,106,92);if(!Tipped)for(int e:{-1,1})if(!Burnt||R.FRand()<.4f)Curtain(200+e*(Seed%4==0?62:116),Burnt?R.FRandRange(60,150):6,266,Seed%4==0?120:62,730,Drape_);
  Box(TBrass,FVector(200,731,268),FVector(330,3,3),Gilt,100);
  if(M!=6){Strew(Span(20,250,380,720),.6f,Wreck?26:12,{LRubble,LPaper,Wreck?LSplinter:LPaper});if(R.FRand()<.6f)Model(R.FRand()<.5f?TEXT("suitcase"):TEXT("suitcase_b"),FVector(X(100),600,0),R.FRandRange(0,360),1,T);}
  switch(M){
   case 1:for(int i=0;i<4;i++)Stain(i%2?GSoot:GAsh,FVector(R.FRandRange(60,340),R.FRandRange(260,700),.5f),R.FRandRange(200,380),R.FRandRange(180,320),R.FRandRange(0,360),FColor(12,11,10));{FTurn S(*this,FVector(X(394),0,0),Low?90:-90);Grime(GSoot,Low?385:-385,170,360,250,FColor(10,9,8),1.2f);}break;
   case 2:for(int i=0;i<2;i++)Wet_(FVector(R.FRandRange(100,300),R.FRandRange(280,660),.6f),R.FRandRange(220,360),R.FRandRange(180,300),R.FRandRange(0,360),FColor(48,56,54));for(int i=0;i<3;i++)Stain(GMold,FVector(R.FRandRange(60,340),R.FRandRange(40,700),.8f),150,130,R.FRandRange(0,360),Mould);break;
   case 3:for(int i=0;i<5;i++)Model(TEXT("cans"),FVector(X(R.FRandRange(90,160)),R.FRandRange(560,700),0),R.FRandRange(0,360));Stain(GDrag,FVector(X(118),470,.6f),130,420,8,Gore);break;
   case 5:for(int i=0;i<5;i++)Box(TFine,FVector(X(R.FRandRange(84,172)),R.FRandRange(280,700),R.FRandRange(4,20)),FVector(R.FRandRange(60,150),R.FRandRange(40,100),3),Ivory,120,FRotator(R.FRandRange(-18,18),R.FRandRange(0,360),R.FRandRange(-14,14)));for(int i=0;i<3;i++)Stain(GDirt,FVector(200,R.FRandRange(300,650),.5f),300,240,R.FRandRange(0,360),FColor(150,146,136));break;
   default:break;
  }
  if(M!=6&&Seed%4==1)Stain(GBlood,FVector(X(120),R.FRandRange(300,600),.7f),190,150,R.FRandRange(0,360),Gore);
 }
 // One thing on every guest floor that no other has. It stands against the rubble where the corridor is shut, or at the lifts: never on a way.
 void Own_(int Fl,FColor T){
  switch(Fl){
   case 3:Prop(TEXT("h_wardrobe"),FVector(696,150,0),90,1,T,TEXT("Wood"));break;
   case 4:Prop(TEXT("h_linencart"),FVector(-140,140,0),90,1,T,TEXT("Metal"));Prop(TEXT("h_linencart"),FVector(140,150,0),-90,1,T,TEXT("Metal"));break;
   case 6:Prop(TEXT("h_dresser"),FVector(-132,166,0),90,1,T,TEXT("Wood"));Model(TEXT("h_deskchair"),FVector(-132,150,80),24);Prop(TEXT("h_wardrobe"),FVector(696,150,0),90,1,T,TEXT("Wood"));Model(TEXT("h_deskchair"),FVector(640,120,0),70,1,T,FRotator(0,0,84));break;
   case 7:Prop(TEXT("h_ice"),FVector(352,386,0),90,1,FColor::White,TEXT("Metal"));break;
   case 8:Prop(TEXT("h_maidcart"),FVector(-138,170,0),90,1,T,TEXT("Metal"));for(int i=0;i<3;i++)Model(i%2?TEXT("suitcase"):TEXT("suitcase_b"),FVector(-190,112+i*58,0),80+i*13,1,T);break;
   case 10:Prop(TEXT("h_washer"),FVector(668,200,0),90,1,FColor::White,TEXT("Metal"));break;
   case 11:Prop(TEXT("h_trolley_food"),FVector(342,390,0),90,1,FColor::White,TEXT("Metal"));Model(TEXT("h_vase"),FVector(300,538,0),0);break;
   case 12:Prop(TEXT("h_luggage_cart"),FVector(346,390,0),90,1,FColor::White,TEXT("Metal"));for(int i=0;i<4;i++)Model(i%2?TEXT("suitcase"):TEXT("suitcase_b"),FVector(-250+i*60,536,0),i*7);break;
   default:break;
  }
 }
 static float e_(int Seed){return Seed%2?276:494;}
 // Sconces, room numbers, pictures, consoles and what people dropped when they ran. Along both long walls, clear of doors.
 virtual void Corridor(int Fl,const FPlan& P) override{
  FOwn Own(*this,FVector(0,200,40));const int M=P.Mood;const FColor T=M==1?FColor(84,72,62):FColor::White;const auto Broken=[&](float X){for(const auto& H:RoofHoles)if(H.Has(X,200,60))return true;return false;};
  // consoles with a vase, against the front wall between two doors; 190 stay free
  for(float X:{-900.f,900.f}){if(P.Mood==5||P.Mood==7)break;const bool Side=M!=3;if(Side){Prop(TEXT("h_sidetable"),FVector(X,110,0),0,1,T,TEXT("Wood"));Model(TEXT("h_vase"),FVector(X,110,56),0,1,T);Model(TEXT("h_mirror"),FVector(X,87.5f,118),0);}}
  if(M==7){Prop(TEXT("h_maidcart"),FVector(-930,118,0),0,1,T);Prop(TEXT("h_linencart"),FVector(300,118,0),0,1,T);}else if(Fl%3==0&&M!=5)Prop(TEXT("h_maidcart"),FVector(R.RandRange(0,1)?-1420:640,284,0),0,1,T);
  if(M==3)for(float X:{-160.f,620.f})Prop(TEXT("h_dresser"),FVector(X,112,0),0,1,T,TEXT("Wood"));
  Prop(TEXT("h_plant_b"),FVector(355,520,0),0,1,M==6?FColor::White:FColor(150,120,80),TEXT("Wood"));
  Own_(Fl,T);if(Blind)return;
  for(int i=0;i<10;i++){if((M==5&&i>=6&&Fl==9))continue;const float X=BayDoor(i);FTurn S(*this,FVector(X+74,86,0),180);Box(TBrass,FVector(0,-1,158),FVector(15,1.4f,10),Gilt,80);Words(FVector(0,-2,158),FString::FromInt(Number(Fl,i)),6.5f,FColor(38,30,24));}
  for(int i=0;i<6;i++){if(i==2||i==3)continue;const float X=BackDoor(i);FTurn S(*this,FVector(X+(i==5?-74:74),314,0),0);Box(TBrass,FVector(0,-1,158),FVector(15,1.4f,10),Gilt,80);Words(FVector(0,-2,158),FString::FromInt(Fl*100+(i<2?9+i:7+i)),6.5f,FColor(38,30,24));}
  if(M!=7)for(int i=0;i<8;i++){const float X=-1400+i*400;if(FMath::Abs(X)<350||Broken(X))continue;for(int e:{0,1}){if(e==0&&Fl==9&&X>380)continue;const float Off=e?60:0;bool Door=false;for(int k=0;k<10;k++)Door|=!e&&FMath::Abs(BayDoor(k)-X-Off)<78;for(int k=0;k<6;k++)Door|=e&&FMath::Abs(BackDoor(k)-X-Off)<78;if(!Door)Sconce_(FVector(X+Off,e?306:94,172),e?180:0,Fl!=7&&(M==6||(i+e)%2==0)&&(M!=1||i%4<2),T);}}
  for(int e:{-1,1})Exit_(FVector(e*1500,200,226),90,Fl==7?1500:520);if(Fl==7)Exit_(FVector(0,200,226),90,1300);
  // moulding under the ceiling, in lengths, none where the ceiling is gone
  for(int k=0;k<10;k++){const float A=-1976+k*395.2f,B=A+395.2f;if(Broken((A+B)*.5f)||(Fl==9&&k>5))continue;const FColor C=M==1?FColor(74,68,60):FColor(205,200,188);Cornice_(FVector(B,86,0),FVector(A,86,0),262,0,.62f,C);if(k!=4&&k!=5)Cornice_(FVector(A,314,0),FVector(B,314,0),262,0,.62f,C);}
  static const float Art[]={-1460,-620,620,1420};for(int i=0;i<4;i++){if(M==7||(Fl==9&&Art[i]>380)||Broken(Art[i]))continue;Model(Paintings[(Fl+i)%4],FVector(Art[i],87,136),0,1,T,FRotator(0,0,M==6?0:R.FRandRange(-9,9)));}
  HoseBox(FVector(-560,309,92),180,T);
  // the floor
  if(M!=6)Strew(Span(-1900,90,1900,310),.6f,M==5?90:44,{LRubble,LPaper,M==1?LSplinter:LPaper});
  const int Marks_=M==6?0:6;for(int i=0;i<Marks_;i++){const FVector Q(R.FRandRange(-1800,1800),200,.6f);if(M==1)Stain(i%2?GSoot:GAsh,Q,500,240,R.FRandRange(-8,8),FColor(12,11,10));else if(M==2)Wet_(Q,520,210,R.FRandRange(-8,8),FColor(48,56,54));else if(i%2)Stain(GDrag,Q,320,110,R.FRandRange(-12,12),Gore);else Stain(GDirt,Q,420,230,R.FRandRange(-12,12),FColor(74,70,62));}
  if(M==1)for(int i=0;i<7;i++){const float X=-1650+i*550;for(int e:{0,1}){FTurn S(*this,FVector(X,e?314:86,0),e?0:180);Grime(GSoot,R.FRandRange(-80,80),150,460,300,FColor(10,9,8),1.4f);}}
  if(M==2||M==5)for(int i=0;i<8;i++){const float X=-1650+i*450;for(int e:{0,1}){FTurn S(*this,FVector(X,e?314:86,0),e?0:180);Grime(GStreak,R.FRandRange(-90,90),170,R.FRandRange(120,260),200,M==2?FColor(70,74,58):Streak,1.4f);}}
 }
};
