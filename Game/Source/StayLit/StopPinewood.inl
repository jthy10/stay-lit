// The stop under Pinewood. Included by Ward.cpp.
//
// A halt the logging company built for its men: river stone to the knee, whole logs above, a roof as heavy as the lodge's. The fire took the
// back half of it. It stands south of the clearing with its porch to the crate; the platform lies behind it, 8 m down in the rock.
struct FPinewoodStop:FStorySets {
 static constexpr float PineX=430,PineY=-1365,PineW=840,PineD=1130,PineZ=14,PineH=400,PineT=44,PineRidge=330,PineFront=-565; // middle of the halt, its size, floor, walls, roof
 const FColor LogC=FColor(128,96,64),Char_=FColor(58,50,46),Stone_=FColor(126,120,110);
 // Nothing grows within these, and the well is open to the sky of the hall below.
 static FTownRect PineGrounds(){return Span(PineX-PineW*.5-120,PineY-PineD*.5-60,PineX+PineW*.5+640,PineY+PineD*.5+420);}
 static bool Burned(double Y,double X=0){return Y>40+90*Rough(X*2+50,Y,120);}
 // A wall of logs on river stone, from -W/2 to W/2 round the plane y=0. Gaps: (from,z0)-(to,z1); those that start above 60 are windows and stay solid.
 void LogWall(float W,const TArray<FTownRect>& Gaps,bool Rear){
  TArray<FTownRect> Doors;for(const auto& G:Gaps)if(G.Y0<60)Doors.Add(G);for(const auto& P:Minus({Span(-W*.5,-14,W*.5,PineH)},Doors))Solid(FVector((P.X0+P.X1)*.5,0,(P.Y0+P.Y1)*.5),FVector(P.W(),PineT,P.D()),0,TEXT("Wood"));
  FOwn Own(*this,FVector(2,0,0));const FColor C=Rear?Char_:LogC;const int M=Rear?TChar:TWood;
  for(int r=0;r<3;r++)for(const auto& P:Minus({Span(-W*.5,r*34,W*.5,r*34+33)},Gaps))for(double X=P.X0;X<P.X1-1;){const double N=FMath::Min(P.X1,X+R.FRandRange(34,74));Box(TRock,FVector((X+N)*.5,R.FRandRange(-3,3),r*34+15),FVector(N-X-2.5,66,33),Shade(Rear?Mix(Stone_,.6f):Stone_,.72f,1.12f),140,FRotator(R.FRandRange(-1.5f,1.5f),R.FRandRange(-2,2),0));X=N;}
  Quad(TDark,FVector(-W*.5,0,0),FVector(W*.5,0,0),FVector(W*.5,0,1),FVector(-W*.5,0,1),FColor(10,9,8),200);
  bool Fallen=false;for(int r=0;r<9;r++){const float Z=118+r*32;if(Rear&&r>5&&R.FRand()<.3f)Fallen=true;if(Fallen)break;for(const auto& P:Minus({Span(-W*.5-26,Z-14,W*.5+26,Z+14)},Gaps)){if(P.W()<8)continue;const float Rd=R.FRandRange(16.5f,18.5f);Tube(M,FVector(P.X0,0,Z+R.FRandRange(-1,1)),FVector(P.X1,R.FRandRange(-1.5f,1.5f),Z),Rd,Rd-1,11,Shade(C,.78f,1.08f));} // one log each: a second one in the same place flickered
   Box(TPlaster,FVector(0,0,Z+16),FVector(1,1,1),C,100);}
  for(const auto& G:Gaps){const FColor F_=Mix(C,.74f);const float Mid=(G.X0+G.X1)*.5f,Gw=G.W(),Zh=G.Y1;for(int e:{-1,1})Box(M,FVector(Mid+e*(Gw*.5f+7),0,(G.Y0+Zh)*.5f),FVector(18,60,Zh-G.Y0),F_,160);Box(M,FVector(Mid,0,Zh+11),FVector(Gw+64,64,24),F_,160);if(G.Y0>60){Box(M,FVector(Mid,0,G.Y0-5),FVector(Gw+44,70,12),F_,160);
    for(int k=0;k<int((Zh-G.Y0)/26);k++)if(R.FRand()<.7f)Box(TWood,FVector(Mid+R.FRandRange(-4,4),-24,G.Y0+14+k*26),FVector(Gw+34,4,22),Shade(FColor(112,92,68),.6f),170,FRotator(R.FRandRange(-4,4),0,0));Box(TMetal,FVector(Mid,0,(G.Y0+Zh)*.5f),FVector(4,6,Zh-G.Y0),F_,120);}}
  for(int i=0;i<int(W/190);i++){const float X=-W*.5f+100+i*190;Grime(Rear?GSoot:i%2?GMoss:GStreak,X,Rear?260:i%2?90:240,260,Rear?330:220,Rear?FColor(8,7,6):i%2?Mould:Streak,36);}
 }
 void Halt(const FStopLook& L,const FDown& D){
  FTurn T(*this,FVector(PineX,PineY,PineZ),180);FOwn Own(*this,FVector::ZeroVector);const float W=PineW,Dp=PineD,H=PineH,Hx=W*.5f-PineT*.5f;const FTownRect Well=Span(-D.Wide*.5,-205,D.Wide*.5,-205+D.Len()-4-D.Open_());
  // ---- floor: decks round the well, wide planks, a porch in front
  for(const auto& P:Minus({Span(-W*.5,-Dp*.5,W*.5,Dp*.5)},{Well}))Deck(FVector((P.X0+P.X1)*.5,(P.Y0+P.Y1)*.5,-30),FVector(P.W(),P.D(),60),TEXT("Wood"));Deck(FVector(0,PineFront-115,-30),FVector(W+60,230,60),TEXT("Wood"));
  for(double Y=PineFront-230;Y<Well.Y0-1;Y+=29.7)Box(TWood,FVector(R.FRandRange(-3,3),Y+14.8,-5),FVector(Y<PineFront?W+60:W-20,28.6,10),Shade(FColor(112,90,66),.68f,1.08f),190,FRotator::ZeroRotator,16);for(int e:{-1,1})Quad(TWood,FVector(e*(D.Wide*.5+45)-45,Well.Y0,0),FVector(e*(D.Wide*.5+45)+45,Well.Y0,0),FVector(e*(D.Wide*.5+45)+45,Dp*.5,0),FVector(e*(D.Wide*.5+45)-45,Dp*.5,0),Char_,190);
  for(int k=0;k<14;k++)Box(TRock,FVector(-W*.5f+10+k*(W-20)/13,PineFront-226,-8),FVector(58,22,15),Shade(Stone_,.75f),120,FRotator(0,R.FRandRange(-4,4),0));
  // ---- walls
  {FTurn F_(*this,FVector(0,PineFront+PineT*.5f,0),0);LogWall(W,{Span(-160,0,160,300),Span(-340,130,-226,262),Span(226,130,340,262)},false);}
  {FTurn F_(*this,FVector(W*.5f-PineT*.5f,0,0),90);LogWall(Dp,{Span(-300,0,-300,0)},false);}
  {FTurn F_(*this,FVector(-W*.5f+PineT*.5f,0,0),-90);LogWall(Dp,{Span(290,0,476,270)},false);ExitSign(FVector(383,-26,312),0,0,TEXT("STATION"));}
  {FTurn F_(*this,FVector(0,Dp*.5f-PineT*.5f,0),180);LogWall(W,{},true);}
  // Two rafters came down across the well: each end lies on the head of a post.
  const float Px=D.Wide*.5f+14;const FVector Fell[4]={FVector(-Px,Well.Y0+15+14*30,330),FVector(Px,Well.Y0+15+20*30,262),FVector(-Px,Well.Y0+15+22*30,372),FVector(Px,Well.Y0+15+17*30,306)};
  // Walls of upright timber along the well: nobody gets behind the stairs.
  for(int e:{-1,1}){const float X=e*(D.Wide*.5f+14);Solid(FVector(e*(D.Wide*.5f+W*.5f)*.5f,(Well.Y0+Dp*.5f)*.5f,H*.5f),FVector(W*.5f-D.Wide*.5f,Dp*.5f-Well.Y0,H),0,TEXT("Wood"));for(int k=0;k<25;k++){const float Y=Well.Y0+15+k*30;if(Y>Dp*.5f-30)break;const bool B=Burned(Y,X);float Top=B?R.FRandRange(170,370):H-8;for(const FVector& Q:Fell)if(Q.X*e>0&&FMath::Abs(Q.Y-Y)<15)Top=Q.Z-11;Tube(B?TChar:TWood,FVector(X,Y,-60),FVector(X+R.FRandRange(-1,1),Y,Top),15.5f,14.5f,10,Shade(B?Char_:LogC,.75f,1.06f));}
   for(int k=0;k<3;k++)Tube(TWood,FVector(e*(D.Wide*.5f+20+k*42),Well.Y0-4,0),FVector(e*(D.Wide*.5f+20+k*42),Well.Y0-4,H-8),17,15,11,Shade(LogC,.8f));}
  // ---- the roof: log trusses, planks and shakes where the fire has not been
  Solid(FVector(0,-90,H+18),FVector(W+80,Dp+400,30),0,TEXT("Wood"));Solid(FVector(0,-90,H+33+PineRidge*.5f),FVector(W+80,Dp+400,PineRidge),0,TEXT("Wood")); // and the space under the slopes: one could jump in from the shed next door
  {const float Ox=W*.5f+70,Y0=PineFront-250,Y1=Dp*.5f+30,Zr=H+PineRidge,Slope=FMath::RadiansToDegrees(FMath::Atan2(PineRidge+30,Ox)),Sl=FMath::Sqrt(Ox*Ox+FMath::Square(PineRidge+30));
   // The frame, from the walls up. A plate lies on each long wall and on the porch posts; seven trusses stand on the plates; the ridge lies on
   // their king posts from one end to the other. Where the fire was, the trusses are charred but standing, and between them only stubs are left on the plate.
   const float Gy=Y0+40,Pz=H-8,Ends[]={Gy,PineFront+20.f,-222.f,8.f,214.f,420.f,Dp*.5f-22.f};const auto Log=[&](FVector A,FVector B,float R0,float R1,bool Burnt,float K=.86f){Tube(Burnt?TChar:TWood,A,B,R0,R1,12,Burnt?Char_:Mix(LogC,K));Tube(Burnt?TChar:TWood,B,A,R1,R0,12,Burnt?Char_:Mix(LogC,K));};
   const auto Under=[&](float U){return H-30+(PineRidge+30)*U;}; // the middle of a rafter, U from the eaves to the ridge
   for(int e:{-1,1}){Log(FVector(e*(W*.5f-4),Y0-14,Pz),FVector(e*(W*.5f-4),60,Pz),18,17,false,.8f);Log(FVector(e*(W*.5f-4),58,Pz),FVector(e*(W*.5f-4),Y1,Pz),17,15,true);}
   for(const float V:Ends){const bool B=V>100;Log(FVector(-Ox+36,V,Pz),FVector(Ox-36,V,Pz),17,16,B);Log(FVector(0,V,Pz+10),FVector(0,V,Zr-12),15,14,B,1);
    for(int e:{-1,1}){Log(FVector(e*Ox,V,Under(0)),FVector(-e*7,V,Under(1)+5),14,12,B,.75f);Log(FVector(e*13,V,Pz+26),FVector(e*Ox*.42f,V,Under(.58f)-8),11,10,B,.94f);}}
   for(int e:{-1,1})for(int k=0;k<2;k++)Log(FVector(e*Ox*.40f,k?6:Gy-26,Under(.6f)-23),FVector(e*Ox*.40f,k?432:10,Under(.6f)-23),11,10,k>0,.8f); // a purlin on the heads of the struts carries the rafters
   for(float Y=Y0+14;Y<Y1;Y+=93)for(int e:{-1,1}){bool Truss=false;for(const float V:Ends)Truss|=FMath::Abs(V-Y)<34;if(Truss)continue;const bool B=Y>40;const float K=B?R.FRandRange(.22f,.36f):1.f;Tube(B?TChar:TWood,FVector(e*Ox,Y,Under(0)),FVector(e*Ox*(1-K),Y,Under(K)),12,B?7:10,9,Shade(B?Char_:LogC,.75f));}
   Log(FVector(0,Y0-24,Zr-2),FVector(0,60,Zr-2),17,16,false,.8f);Log(FVector(0,58,Zr-2),FVector(0,Dp*.5f+2,Zr-2),16,13,true);
   for(int e:{-1,1})Box(TWood,FVector(e*13,(Y0+38)*.5f,Zr+16),FVector(34,38-Y0,4),Shade(FColor(98,88,74),.85f),170,FRotator(0,0,0)+FRotator(-e*Slope,0,0)); // boards close the ridge
   for(int e:{-1,1})for(float Y=Y0;Y<Y1;Y+=43)for(int j=0;j<9;j++){const double U0=j/9.,U1=(j+1)/9.;const float My=Y+21;if(Burned(My-20*Rough(j*90,Y,60),e*(90+j*40))||(R.FRand()<.04f))continue;const auto P=[&](double U,double V,double Up){return FVector(e*Ox*(1-U),V,H-16+(PineRidge+30)*U+Up);};const FVector Out(e*(PineRidge+30),0,Ox);const float Li=R.FRandRange(1,5);
     Facet(TShingle,P(U0,Y,Li+4),P(U0,Y+42,Li+4),P(U1,Y+42,Li),P(U1,Y,Li),Out,Shade(My>-80?FColor(74,66,60):FColor(108,98,84),.7f,1.1f),170);Facet(TWood,P(U0,Y,-1),P(U0,Y+43,-1),P(U1,Y+43,-1),P(U1,Y,-1),-Out,Shade(My>-80?Mix(LogC,.5f):Mix(LogC,.8f),.8f),190);}
   // Barge boards crossed at the peak, as on the lodge.
   for(int e:{-1,1})Box(TWood,FVector(e*(Ox*.5f-14),Y0-8,H-14+(PineRidge+30)*.5f+8),FVector(Sl+110,12,34),Mix(LogC,.7f),180,FRotator(-e*-Slope*-1.f,0,0));
   // The gable over the porch is the first truss, with the name on it; the second is boarded up.
   for(float Z=H+14;Z<Zr-20;Z+=29){const float Hw=(Zr-Z)*Ox/(PineRidge+30)-16;if(Hw>14){Box(TWood,FVector(0,PineFront+22,Z+14),FVector(Hw*2,8,28),Shade(Mix(LogC,.72f),.8f),180);}}
   // Porch posts: whole trunks on stones, with braces.
   for(float X:{-390.f,-190.f,190.f,390.f}){const FVector P(X,Gy,0);Solid(P+FVector(0,0,H*.5f),FVector(44,44,H),0,TEXT("Wood"));Box(TRock,P+FVector(0,0,16),FVector(66,66,32),Shade(Stone_,.85f),120,FRotator(0,R.FRandRange(-6,6),0));Trunk(P+FVector(0,0,24),P+FVector(0,0,H-14),24,20,false);for(int e:{-1,1})if(FMath::Abs(X+e*80)<400)Tube(TWood,P+FVector(e*10,0,H-104),P+FVector(e*84,0,H-22),9,9,9,Mix(LogC,.9f));Tube(TWood,P+FVector(0,14,H-104),P+FVector(0,90,H-22),9,9,9,Mix(LogC,.9f));}
   {const FVector P(0,Gy-26,H+58);FTurn Q(*this,P,0);for(int k=0;k<3;k++)Box(TWood,FVector(R.FRandRange(-4,4),0,-31+k*31),FVector(560+R.FRandRange(-12,12),9,30),Shade(FColor(92,64,42),.85f),200);Box(TWood,FVector(0,-5,49),FVector(580,14,8),Mix(LogC,.7f),160);Box(TWood,FVector(0,-5,-49),FVector(580,14,8),Mix(LogC,.7f),160);Words(FVector(0,-6,8),TEXT("PINEWOOD HALT"),58,FColor(232,200,142),0,SFresh);Words(FVector(0,-6,-34),TEXT("HARROW TRANSIT  NIGHT LINE"),17,FColor(210,180,126),0,SFresh);NightMark(FVector(-232,-6,6),24,FColor(206,160,52),SEnamel);NightMark(FVector(232,-6,6),24,FColor(206,160,52),SEnamel);Grime(GSoot,190,10,200,120,FColor(10,8,7),7);
    for(int e:{-1,1}){Tube(TMetal,FVector(e*200,-2,54),FVector(e*200,-54,76),2,2,7,SInk,false);Tube(TRust,FVector(e*200,-54,64),FVector(e*200,-54,80),17,5,14,FColor(64,74,62));}Light(FVector(0,-96,46),FColor(255,196,116),760,4200,.7f,1);}
  }
  // ---- the room: hearth, benches, the head of the stairs
  {FTurn Q(*this,FVector(Hx-20,-372,0),-90);Solid(FVector(0,-36,200),FVector(230,92,400),0,TEXT("Stone"));for(int r=0;r<12;r++)for(int k=0;k<4;k++){const float X=-84+k*56,Z=r*33+16;if(r<4&&(k==1||k==2))continue;Box(TRock,FVector(X+(r&1?8:-8),-36,Z),FVector(58,92+R.FRandRange(-8,8),32),Shade(Stone_,.68f,1.1f),130,FRotator(0,R.FRandRange(-3,3),0));}Box(TDark,FVector(0,-16,66),FVector(112,40,132),FColor(12,10,9),160);Box(TWood,FVector(0,-52,142),FVector(236,110,18),Mix(LogC,.8f),170);Embers_(FVector(0,-62,4),90,26);Light(FVector(0,-112,56),FColor(255,122,50),780,4200,.6f,4);Noise(FAtmosphere::Fire,FVector(0,-70,40));
   Model(TEXT("log"),FVector(0,-58,3),4,.32f,FColor(70,60,54));WallClock(FVector(0,-84,236),30,11,58,Mix(LogC,.8f));{FTurn C(*this,FVector(0,-36,400),0);Box(TRock,FVector(0,0,190),FVector(170,86,380),Mix(Stone_,.8f),150);Box(TRock,FVector(0,0,386),FVector(196,110,24),Mix(Stone_,.7f),130);}}
  {TGuardValue<int> G(Band,1);const FVector S=PropSize(TEXT("subway_bench"));Model(TEXT("subway_bench"),FVector(-282,PineFront+76,0),180,.9f,Worn());Solid(FVector(-282,PineFront+76,S.Z*.45f),FVector(S.X*.88f,S.Y*.9f,S.Z*.9f),0,TEXT("Wood"));Model(TEXT("axe"),FVector(250,PineFront+58,0),20,1.3f,Worn(),FRotator(0,0,14));Model(TEXT("suitcase"),FVector(-190,-250,0),20,.9f,FColor(118,52,46));}
  HangSign(FVector(0,Well.Y0+4,322),0,TEXT("TRAINS"),TEXT("ROCKLEDGE   SKYBREAK RELAY"),90,-2,true,30);
  for(int e:{-1,1}){const FVector P(e*(D.Wide*.5f+22),Well.Y0-26,214);Tube(TMetal,P,P+FVector(0,-14,6),2,2,7,SInk,false);Tube(TRust,P+FVector(0,-20,14),P+FVector(0,-20,22),9,4,10,FColor(74,60,44));Tube(TGlow,P+FVector(0,-20,-8),P+FVector(0,-20,12),5,4,9,FColor(255,184,96));Light(P+FVector(-e*30,-54,4),STungsten,900,3900,.55f,e>0?4:0);}
  // ---- what the fire left over the stairs: embers in the timber, ash on the floor, the night above
  for(int e:{-1,1}){Embers_(FVector(e*(D.Wide*.5f+64),250,H*.5f),70,12);Light(FVector(e*(D.Wide*.5f-30),300,150),FColor(255,92,34),760,2300,.8f,4);}Light(FVector(0,330,470),FColor(130,150,190),1000,3400,1.2f);for(int k=0;k<4;k+=2){const FVector A=Fell[k],Z=Fell[k+1],Way=(Z-A).GetSafeNormal();Tube(TChar,A-Way*46,Z+Way*52,13,11,10,Char_);Tube(TChar,Z+Way*52,A-Way*46,11,13,10,Char_);}
  Stain(GAsh,FVector(0,-300,.6f),620,300,0,FColor(74,70,66));Stain(GAsh,FVector(-220,-480,.6f),360,260,40,FColor(66,62,58));Stain(GDrag,FVector(40,-420,.8f),130,330,6,Gore);Skeleton(FVector(180,-300,.8f),70);Shroud(FVector(-350,PineFront-90,1),4);Shroud(FVector(-262,PineFront-90,1),-5);Noise(FAtmosphere::Timber,FVector(0,200,H));Noise(FAtmosphere::Creak,FVector(0,-300,H));
  Strew(Span(-380,-520,380,-220),1,34,{LSplinter,LLeaf,LPaper,LSplinter,LRubble});Strew(Span(-400,PineFront-220,400,PineFront-20),1,26,{LLeaf,LLeaf,LSplinter,LPaper});for(int k=0;k<8;k++)Stain(k%2?GSoot:GAsh,FVector(R.FRandRange(-700,700),PineFront-300-R.FRandRange(0,160),-PineZ+1.4f),R.FRandRange(260,420),R.FRandRange(200,300),k*40,k%2?FColor(8,7,7):FColor(40,38,36));
  Model(TEXT("moss_c"),FVector(-W*.5f-60,120,-PineZ),40,.6f,Worn());Model(TEXT("stump"),FVector(W*.5f+70,-300,-PineZ),0,.6f,FColor(92,82,76));for(int e:{-1,1})Tube(TMetal,FVector(e*110,PineFront-120,H-16),FVector(e*110,PineFront-120,H-96),1,1,5,SInk,false);
  for(int e:{-1,1}){const FVector P(e*110,PineFront-120,H-112);Tube(TRust,P+FVector(0,0,10),P+FVector(0,0,18),10,4,10,FColor(74,60,44));Tube(e>0?TGlow:TGlass,P-FVector(0,0,10),P+FVector(0,0,8),6,5,9,e>0?FColor(255,184,96):FColor(60,58,50));}Light(FVector(110,PineFront-130,H-140),STungsten,1050,5200,.7f,2);
  // The line map stands outside, on two logs, where a crew would read it by lamplight.
  {FTurn Q(*this,FVector(-700,-660,-PineZ),0);Solid(FVector(0,14,165),FVector(520,30,330),0,TEXT("Wood"));for(int e:{-1,1}){Trunk(FVector(e*262,16,-20),FVector(e*258,16,372),19,16,true);}for(int k=0;k<9;k++)Box(TWood,FVector(R.FRandRange(-4,4),12,44+k*33),FVector(520,8,31),Shade(FColor(104,80,56),.7f),190);LineMap(FVector(0,-4,178),0,L.Here);
   for(int e:{-1,1})Facet(TShingle,FVector(-300,e*70+10,344),FVector(300,e*70+10,344),FVector(300,10,384),FVector(-300,10,384),FVector(0,e*40,70),FColor(100,90,78),170);for(int e:{-1,1})Facet(TWood,FVector(-300,e*70+10,343),FVector(300,e*70+10,343),FVector(300,10,383),FVector(-300,10,383),FVector(0,-e*40,-70),Mix(LogC,.6f),170);Stain(GDirt,FVector(0,-90,1.2f),560,200,0,Soil);}
  GlobePost(FVector(540,PineFront-190,-PineZ),true);
  Check(FVector(0,-380,0));Check(FVector(0,PineFront-130,0));Cache(FVector(-330,-245,0),1,1);
 }
 void Embers_(FVector P,float W,int N){for(int i=0;i<N;i++){const float A=R.FRandRange(0,6.28f),Q=R.FRandRange(0,.5f)*W;Box(TGlow,P+FVector(FMath::Cos(A)*Q,FMath::Sin(A)*Q*.5f,R.FRandRange(0,9)),FVector(R.FRandRange(3,9),R.FRandRange(2,6),3),FColor(uint8(R.FRandRange(90,190)),uint8(R.FRandRange(14,44)),3),160,FRotator(0,R.FRandRange(0,90),0));}}
 void StopPinewood(){
  static const FStopLook L={TEXT("PINEWOOD"),TEXT("ROCKLEDGE"),TEXT("SKYBREAK RELAY"),2,1,FColor(66,88,58),600,330,560,520};FOwn Own(*this,FVector(17,17,0));const auto& S=Night::StopOf(5);FDown D;D.Rise=float(PineZ-S.At.Z);D.Wide=520;
  {FHall H(*this,S);Hall(L);Furnish(L,-1,{2,1,0,1,1,2,1});const FVector Foot=FootOf(L);Descent(L,Foot,90,D);const auto W=D.WellRect();Pit(Span(-D.Wide*.5-46,Foot.Y+W.X0-20,D.Wide*.5+46,Foot.Y+D.Len()+44));}
  Halt(L,D);
 }
};
