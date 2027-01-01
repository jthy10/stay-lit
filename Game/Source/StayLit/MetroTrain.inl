// The train: four cars at the platform with every door open, a fifth off the rails in the tunnel.
// Included by MetroTerminal.inl.
//
// A car's own space: X along it, the floor at z 0, +Y is the island side. Sides are drawn in wall
// space: y 0 is the outer skin, the front faces -Y and the inside of the car is towards +Y.
struct FMetroTrain:FMetroShell {
 enum ECar{CCab,CCommuter,CRefuge,CDark,CWreck};
 static constexpr float HalfL=CarL*.5f,HalfW=CarW*.5f,DoorHalf=70,DoorTop=200,Gang=CarPitch-CarL;
 const FColor Seat1=FColor(196,92,36),Seat2=FColor(206,158,54),Cream_=FColor(196,184,156),Mask=FColor(15,16,17),Rubber=FColor(58,56,54),Bare_=FColor(104,108,109);
 // Tilts everything drawn inside it, colliders included.
 struct FLean {FMapBuilder& B;FTransform Old;FLean(FMapBuilder& In,FVector P,FRotator Q):B(In),Old(In.F){B.F=FTransform(Q,P)*Old;}~FLean(){B.F=Old;}};

 // ---- pieces ----------------------------------------------------------------------
 // One moulded bucket seat against the wall, X centred.
 void Bucket(float X,FColor C){
  static const float Py[]={11,12.5f,16,26,44,56,58},Pz[]={86,66,49,43,45,43,35};
  Drape(TDark,4,6,[&](int i,int j){const double U=(i-2)*.5,E=U*U;return FVector(X+U*19.2,Py[j]+(j<3?E*5:0),Pz[j]+(j>2?E*3.5:-E*3));},C,120);
 }
 // Seats from X0 to X1 with the heater box under them and a wind screen at each end.
 void Bench_(float X0,float X1,int K){
  const float L=X1-X0,C=(X0+X1)*.5f;Box(TMetal,FVector(C,30,20),FVector(L-6,40,34),FColor(70,72,70),120);
  for(float X=X0+16;X<X1-12;X+=13)Box(TDark,FVector(X,50.6f,20),FVector(8,1,20),FColor(18,18,18),100,FRotator::ZeroRotator,8);
  const int N=FMath::RoundToInt(L/40);for(int i=0;i<N;i++){const float X=X0+(i+.5f)*L/N;if(R.FRand()<(K==CDark||K==CWreck?.24f:K==CCommuter?.02f:.08f)){for(int e:{-1,1})Box(TRust,FVector(X+e*9,34,42),FVector(4,40,8),FColor(80,60,48),100);continue;}Bucket(X,Shade((i/2+int(X0>0))%2?Seat1:Seat2,.72f,1));}
  for(float X:{X0-3,X1+3}){Box(TWood,FVector(X,34,66),FVector(3,46,100),FColor(104,70,44),130);Box(TMetal,FVector(X,34,118),FVector(4,48,4),Bare_,100);Tube(TMetal,FVector(X,59,16),FVector(X,59,225),1.9f,1.9f,7,Bare_,false);}
  if(L>200)Tube(TMetal,FVector(C,59,42),FVector(C,59,225),1.9f,1.9f,7,Bare_,false);
  Tube(TMetal,FVector(X0-3,66,192),FVector(X1+3,66,192),1.7f,1.7f,6,Bare_,false);
  for(float X=X0+20;X<X1-8;X+=40){if(R.FRand()<.16f)continue;const float Sw=R.FRandRange(-3,3);Box(TDark,FVector(X+Sw*.5f,66,182),FVector(3,1,20),FColor(24,22,20),60);
   const FVector P(X+Sw,66,172);const FColor W(178,170,150);Tube(TMetal,P,P+FVector(-7,0,-14),1,1,4,W,false);Tube(TMetal,P,P+FVector(7,0,-14),1,1,4,W,false);Tube(TMetal,P+FVector(-8,0,-14),P+FVector(8,0,-14),1.3f,1.3f,5,W);}
 }
 // A window: rim, then glass, shards or paper.
 void Pane(float X,float W,int K){
  const float A=X-W*.5f,B=X+W*.5f,Lo=88,Hi=176;for(int e:{-1,1}){Box(TDark,FVector(X,5,e<0?Lo:Hi),FVector(W+8,13,5),FColor(26,26,26),100);Box(TDark,FVector(e<0?A:B,5,(Lo+Hi)*.5f),FVector(5,13,Hi-Lo),FColor(26,26,26),100);}
  Box(TMetal,FVector(X,5,154),FVector(W,5,4),Mix(Bare_,.7f),100);
  const float Luck=R.FRand(),Gone=K==CWreck?.78f:K==CDark?.6f:K==CRefuge?.12f:K==CCommuter?.3f:.42f;
  if(Luck<Gone){for(int i=0;i<7;i++){const bool Low=i<5;const float Q=R.FRandRange(A+6,B-10),S=R.FRandRange(6,17),H=R.FRandRange(6,22)*(Low?1:-1),Z=Low?Lo+2:152;const FVector P(Q,5,Z),T(Q+S*R.FRand(),5,Z+H),E(Q+S,5,Z);Quad(TGlass,P,E,T,T,FColor(120,136,132));Quad(TGlass,E,P,T,T,FColor(120,136,132));}
   Strew({A,14,B,50},47,2,{LShard});return;}
  if(K==CRefuge&&Luck<.8f){ // papered over from inside, so no light showed on the platform
   for(int i=0;i<4;i++){const float C=A+(i+.5f)*W/4,H=R.FRandRange(82,92);Box(TPlaster,FVector(C,9.6f+i%2*.5f,Lo+44),FVector(W/4+5,.5f,H),Shade(FColor(158,150,126),.7f),60,FRotator(R.FRandRange(-3,3),0,0));}
   for(int e:{-1,1})Box(TPlaster,FVector(X+e*W*.2f,10.8f,Lo+44),FVector(W*.75f,.4f,5),FColor(120,98,60),60,FRotator(e*34,0,0));return;}
  const FColor G(96,112,108);Quad(TGlass,FVector(A,4,Lo),FVector(B,4,Lo),FVector(B,4,Hi),FVector(A,4,Hi),G);Quad(TGlass,FVector(B,6,Lo),FVector(A,6,Lo),FVector(A,6,Hi),FVector(B,6,Hi),G);
  if(R.FRand()<.5f)Grime(GDirt,X,Lo+26,W-6,50,FColor(60,56,46),-3.6f);if(R.FRand()<.3f)Grime(GCrack,X+R.FRandRange(-20,20),134,70,70,FColor(190,196,190),-3.4f);
 }
 // The skin of one stretch of side wall between doors.
 void Skin(float X0,float X1,int K,bool Seats){
  const float L=X1-X0,C=(X0+X1)*.5f;const bool Long=L>200;const float Age=K==CWreck?.68f:K==CDark?.8f:.95f;const FColor St=Mix(Bare_,Age),In=Shade(Mix(Cream_,Age),.92f,1.02f);
  auto Panel=[&](float A,float B,float Z0,float Z1,FColor Out){const FVector M((A+B)*.5f,0,(Z0+Z1)*.5f),S(B-A,5,Z1-Z0);Box(TSteel,M+FVector(0,2.5f,0),S,Out,140,FRotator::ZeroRotator,8);Box(TMetal,M+FVector(0,7.5f,0),S,In,170,FRotator::ZeroRotator,4);};
  auto Pier=[&](float A,float B){const FVector M((A+B)*.5f,0,132),S(B-A,5,92);Box(TDark,M+FVector(0,2.5f,0),S,Mask,140,FRotator::ZeroRotator,8);Box(TMetal,M+FVector(0,7.5f,0),S,In,170,FRotator::ZeroRotator,4);};
  Panel(X0,X1,-24,86,St);Panel(X0,X1,178,225,St);const float W=Long?144.f:104.f;TArray<float,TInlineAllocator<2>> At;if(Long){At.Add(C-90);At.Add(C+90);}else At.Add(C);
  float From=X0;for(float X:At){Pier(From,X-W*.5f);From=X+W*.5f;}Pier(From,X1);for(float X:At)Pane(X,W,K);
  Box(TMetal,FVector(C,-.7f,70),FVector(L,1.4f,14),Shade(Oxblood,.9f,1.15f),160,FRotator::ZeroRotator,8);Box(TMetal,FVector(C,-.7f,80.5f),FVector(L,1.4f,5),Shade(Mustard,.75f,.95f),160,FRotator::ZeroRotator,8);
  // Inside: advertisements in the cove, the wood-grain dado, seats.
  Box(TWood,FVector(C,10.8f,26),FVector(L,1.6f,52),FColor(92,64,42),150,FRotator::ZeroRotator,4);
  {const int N=Long?4:2;for(int i=0;i<N;i++){const float X=X0+(i+.5f)*L/N;if(R.FRand()<.18f)continue;Advert(FVector(X,14,200),R.RandRange(0,7));}}
  if(Seats)Bench_(Long?X0+20:X0+(X0<0?26:14),Long?X1-20:X1-(X0<0?14:26),K);
  if(R.FRand()<.7f)Grime(GRust,X0+R.FRandRange(.2f,.8f)*L,20,100,92,Mix(Rusty,.75f),3);if(R.FRand()<.7f)Grime(GStreak,X0+R.FRandRange(.3f,.7f)*L,200,L*.5f,46,Streak,3.2f);Grime(GDirt,C,4,L,60,FColor(56,48,38),3.1f);
 }
 // A card in its frame, leaning in from the cove. Seen from inside.
 void Advert(FVector P,int Which){
  static const TCHAR* const Top[]={TEXT("MARLOWE COFFEE"),TEXT("DR PELL'S TONIC"),TEXT("NIGHT SCHOOL PAYS"),TEXT("EXACT FARE ONLY"),TEXT("REST EASY BEDS"),TEXT("LOST PROPERTY"),TEXT("ORCHID SOAP"),TEXT("HOLD ON")};
  static const TCHAR* const Low[]={TEXT("STILL HOT AT MIDNIGHT"),TEXT("FOR TIRED BLOOD"),TEXT("ENROL AT HARROW HALL"),TEXT("DRIVERS CARRY NO CHANGE"),TEXT("WAKE UP SOMEBODY NEW"),TEXT("ROOM 4, TICKET HALL"),TEXT("BE NOTICED"),TEXT("SUDDEN STOPS HAPPEN")};
  static const FColor Back[]={FColor(120,60,34),FColor(48,96,88),FColor(38,52,96),FColor(196,184,150),FColor(94,46,72),FColor(180,140,56),FColor(168,96,104),FColor(150,40,32)};
  FTurn T(*this,P,180);const FColor C=Shade(Back[Which],.6f,.9f),Ink=Which==3||Which==5?FColor(40,36,30):FColor(222,212,184);
  Box(TMetal,FVector(0,0,0),FVector(80,2,33),FColor(120,122,120),100,FRotator(0,0,0));Box(TPlaster,FVector(0,-1.4f,0),FVector(76,.8f,29),C,90);
  Tube(TPlaster,FVector(-28,-1.6f,0),FVector(-28,-2.4f,0),9,9,14,Mix(Ink,.8f));Box(TPlaster,FVector(9,-2,-11.5f),FVector(54,.6f,1.6f),Mix(Ink,.7f),60);
  if(R.FRand()<.55f){Words(FVector(10,-2.6f,4),Top[Which],6.6f,Ink,0,SFresh);Words(FVector(10,-2.6f,-6),Low[Which],3.6f,Ink,0,SFresh);}
  if(R.FRand()<.5f)Grime(GStreak,0,0,76,30,Streak,3.4f);
 }
 // The doorway at X: leaves pushed back into the wall, tread plate, open light, strip map inside.
 void Doorway(float X,int K,bool Shut=false){
  const FColor St=Mix(Bare_,K==CWreck?.7f:.95f);
  for(int e:{-1,1}){ // what still shows of each leaf
   Box(TMetal,FVector(X+e*(DoorHalf-3),5,100),FVector(8,4,199),St,120);Box(TDark,FVector(X+e*(DoorHalf-8),5,100),FVector(3,4.6f,199),FColor(16,16,16),100);Box(TMetal,FVector(X+e*(DoorHalf+1),5,100),FVector(3,13,200),Mix(St,.7f),100);}
  Box(TSteel,FVector(X,2.5f,212),FVector(DoorHalf*2,5,26),St,140,FRotator::ZeroRotator,8);Box(TMetal,FVector(X,8,212),FVector(DoorHalf*2,6,26),Mix(Cream_,.86f),160);Box(TMetal,FVector(X,5,199),FVector(DoorHalf*2,13.6f,3),Mix(St,.6f),100);
  Box(TMetal,FVector(X,2,-1.6f),FVector(DoorHalf*2,26,5),Mix(St,.75f),60);for(int i=0;i<4;i++)Box(TMetal,FVector(X,-6+i*5,1.2f),FVector(DoorHalf*2-6,1.6f,.8f),Mix(St,.5f),60);Box(TPlaster,FVector(X,19,.4f),FVector(DoorHalf*2,7,.8f),Shade(Tactile,.6f,.85f),90);
  const bool Lit=K<CDark&&R.FRand()<.7f;Box(Lit?TGlow:TGlass,FVector(X,-2,214),FVector(10,4,4),Lit?FColor(255,150,40):FColor(60,40,26));
  {FTurn T(*this,FVector(X,11.4f,213),180);if(R.FRand()<.8f){static const FColor Line[]={FColor(110,36,32),FColor(38,84,66),FColor(28,42,78)};Box(TPlaster,FVector(0,-.6f,0),FVector(126,1,17),FColor(196,192,176),80);const FColor C=Line[R.RandRange(0,2)];Box(TPlaster,FVector(0,-1.3f,-1),FVector(112,.6f,2.6f),C,60);for(int i=0;i<9;i++)Tube(TPlaster,FVector(-54+i*13.5f,-1.4f,-1),FVector(-54+i*13.5f,-2.1f,-1),i%4?2.f:3.2f,i%4?2.f:3.2f,8,i%4?C:FColor(20,20,20));if(X==0)Words(FVector(0,-2.2f,5),TEXT("CITY LOOP   HARROW STREET   NORTH YARD"),3.6f,FColor(30,30,30),0,SFresh);}}
  if(Shut)for(int e:{-1,1}){Box(TMetal,FVector(X+e*35,5,100),FVector(69,4,199),Mix(St,.9f),120,FRotator(0,e*3.f,0));Box(TGlass,FVector(X+e*35,4.6f,138),FVector(42,5.4f,72),FColor(40,48,46));Box(TDark,FVector(X+e*2,5,100),FVector(3,5,199),FColor(16,16,16),100);}
 }
 // Outer skin of the roof with its housings. Flat enough in the middle to run along.
 void Roof(int K){
  const FColor C=Mix(FColor(132,134,130),K==CWreck?.7f:.9f);static const float Y[]={155,152,138,112,0},Z[]={222,238,248,254,255.6f};
  for(int S:{-1,1})for(int i=0;i<4;i++){const FVector A(-HalfL,S*Y[i],Z[i]),B(-HalfL,S*Y[i+1],Z[i+1]),D(CarL,0,0);if(S>0)Quad(i<2?TSteel:TMetal,A,B,B+D,A+D,C,160);else Quad(i<2?TSteel:TMetal,B,A,A+D,B+D,C,160);}
  for(int E:{-1,1})for(int S:{-1,1})for(int i=0;i<4;i++){const float X=E*(HalfL-1.f);const FVector A(X,S*Y[i],Z[i]),B(X,S*Y[i+1],Z[i+1]),Lo(X,S*Y[i+1],222),La(X,S*Y[i],222);if(E*S>0)Quad(TMetal,La,A,B,Lo,Mix(C,.8f),160);else Quad(TMetal,La,Lo,B,A,Mix(C,.8f),160);}
  for(float X=-HalfL+60;X<HalfL;X+=126)Box(TMetal,FVector(X,0,255.6f),FVector(5,222,1.6f),Mix(C,.78f),100);
  for(int e:{-1,1}){const FVector P(e*395,0,262);Box(TMetal,P,FVector(250,150,13),Mix(C,.82f),140);for(int i=0;i<9;i++)Box(TDark,P+FVector(-96+i*24,0,6.8f),FVector(12,118,.8f),FColor(24,24,24),100);Box(TMetal,P+FVector(e*104,0,7),FVector(30,30,2),FColor(120,64,36),90);}
  for(int i=0;i<4;i++)Box(TMetal,FVector(-150+i*100,i%2?46:-46,258),FVector(56,34,7),Mix(C,.7f),110);
  Tube(TMetal,FVector(-HalfL+20,96,257),FVector(HalfL-20,96,257),2.4f,2.4f,6,FColor(70,64,58));
  for(int i=0;i<6;i++)Stain(i%2?GDirt:GRust,FVector(R.FRandRange(-650,650),R.FRandRange(-80,80),256),R.FRandRange(140,280),R.FRandRange(110,190),R.FRandRange(0,360),i%2?FColor(52,46,38):Rusty);
  Strew({-HalfL+40,-120,HalfL-40,120},256.6f,7,{LRubble,LPaper,LRubble});
 }
 // Floor and ceiling. On: how many of ten tubes still work.
 void Inside(int K){
  Quad(TConcrete,FVector(-HalfL,-145,.2f),FVector(HalfL,-145,.2f),FVector(HalfL,145,.2f),FVector(-HalfL,145,.2f),Shade(Rubber,.9f,1.05f),200);
  for(int e:{-1,1})Box(TPlaster,FVector(0,e*36,.5f),FVector(CarL-20,2.4f,.6f),Mix(Rubber,1.5f),90);
  const FColor C=Mix(FColor(205,203,192),K==CWreck?.6f:K==CDark?.72f:.92f);Quad(TMetal,FVector(-HalfL,145,225),FVector(HalfL,145,225),FVector(HalfL,-145,225),FVector(-HalfL,-145,225),C,190);
  Box(TMetal,FVector(0,0,222),FVector(CarL-60,42,6),Mix(C,.8f),150);for(float X=-690;X<700;X+=46)Box(TDark,FVector(X,0,218.6f),FVector(26,30,.8f),FColor(20,20,20),90);
  static const uint16 Works[]={0x0B5,0x3DF,0x024,0x080,0x000};int i=0;
  for(float X:{-600.f,-300.f,0.f,300.f,600.f})for(int e:{-1,1}){const bool Lit=Works[K]>>i&1;i++;const float Tilt=!Lit&&K>=CDark&&R.FRand()<.3f?5.f:0;Box(TMetal,FVector(X,e*52,222-Tilt),FVector(164,20,6),Mix(Bare_,.8f),120,FRotator(-Tilt*.7f,0,0));Box(Lit?TGlow:TGlass,FVector(X,e*52,217.6f-Tilt),FVector(156,14,3),Lit?FColor(214,232,220):FColor(70,74,70),300,FRotator(-Tilt*.7f,0,0));}
  for(int j=0;j<5;j++)Stain(j%3==1?GRing:GDirt,FVector(R.FRandRange(-650,650),R.FRandRange(-60,60),.8f),R.FRandRange(120,260),R.FRandRange(90,160),R.FRandRange(0,360),FColor(34,30,24));
  Strew({-HalfL+30,-80,HalfL-30,80},1,K==CCommuter?12:20,{LPaper,LPaper,LCans,LShard});
 }
 // The wall across the end of a car, with its doorway. E is the end, Mid and Half the opening in y.
 void EndWall(int E,int K,float Mid=0){
  const float X=E*(HalfL-5);const FColor St=Mix(Bare_,K==CWreck?.65f:.9f);
  for(int s:{-1,1}){const float A=Mid+s*75,B=s*(HalfW-.8f),Y=(A+B)*.5f,W=FMath::Abs(B-A);Box(TSteel,FVector(X+E*2.1f,Y,100),FVector(4.2f,W,248),St,140);Box(TWood,FVector(X-E*2.5f,Y,112),FVector(5,W,226),FColor(104,72,46),150);Box(TMetal,FVector(X,A,102),FVector(14,4,205),Mix(St,.7f),100);}
  Box(TSteel,FVector(X,Mid,215),FVector(10,150,22),St,140);Box(TMetal,FVector(X,Mid,204),FVector(14,154,3),Mix(St,.7f),100);
  // The brake handle, its box and a warning.
  {const float Y=(Mid+75+HalfW)*.5f;FTurn T(*this,FVector(X-E*5,Y,0),E>0?-90:90);Box(TMetal,FVector(0,-3,150),FVector(16,6,26),FColor(150,30,24),90);Tube(TMetal,FVector(0,-7,146),FVector(0,-7,136),1.2f,2.6f,6,FColor(200,40,30));Words(FVector(0,-6.6f,157),TEXT("BRAKE"),5,FColor(230,220,200),0,SFresh);Grime(GStreak,4,90,60,150,Streak,1.6f);}
 }
 // The concertina between two cars; X is the middle of the gap.
 void Bellows(float X){
  const float W=Gang+6;for(int i=0;i<8;i++){const float Q=X-W*.5f+(i+.5f)*W/8;const bool Out=i%2==0;const float D=Out?0.f:7.f;const FColor C=Shade(FColor(17,16,15),.8f);
   for(int s:{-1,1})Box(TDark,FVector(Q,s*(76+D*.5f+74*.5f),124),FVector(W/8+1,74-D,248-D*.2f),C,110);Box(TDark,FVector(Q,0,229-D*.5f),FVector(W/8+1,158,46-D),C,110);}
  Box(TMetal,FVector(X,0,.8f),FVector(Gang+34,146,1.6f),FColor(112,112,106),50);for(int i=0;i<5;i++)Box(TMetal,FVector(X-32+i*16,0,2),FVector(3,136,.9f),FColor(74,72,66),60);
  Stain(GDirt,FVector(X,0,254),90,250,0,FColor(44,40,34));
 }
 void Bogie(float X,float Drop_=0){
  const float Z=RailTop+40-Drop_;const FColor C(62,56,50);for(int a:{-1,1}){for(int s:{-1,1}){Tube(TRust,FVector(X+a*96,s*66,Z),FVector(X+a*96,s*79,Z),40,40,22,FColor(96,84,72));Tube(TRust,FVector(X+a*96,s*62,Z),FVector(X+a*96,s*66,Z),44,44,22,FColor(120,112,102));Tube(TMetal,FVector(X+a*96,s*79,Z),FVector(X+a*96,s*92,Z),13,11,10,C);Tube(TRust,FVector(X+a*50,s*90,Z+14),FVector(X+a*50,s*90,Z+46),9,9,9,C);}Tube(TRust,FVector(X+a*96,-66,Z),FVector(X+a*96,66,Z),8,8,8,C);}
  for(int s:{-1,1})Box(TRust,FVector(X,s*90,Z+4),FVector(250,14,22),C,140);Box(TRust,FVector(X,0,Z+12),FVector(60,180,26),C,140);Tube(TMetal,FVector(X-40,-30,Z+4),FVector(X+36,-30,Z+4),20,20,14,C);
 }
 // The platform end of the train: mask, lamps, sign and the way out through the front door.
 void Face(){
  FTurn T(*this,FVector(-HalfL,0,0),-90);const float D=60; // wall x is minus the car's y
  Box(TDark,FVector(-85,-2,150),FVector(136,3,142),Mask,150);Box(TDark,FVector(146,-2,150),FVector(16,3,142),Mask,150);Box(TDark,FVector(D,-2,215),FVector(154,3,22),Mask,150);
  Box(TGlass,FVector(-82,-3.6f,142),FVector(116,2,78),FColor(52,62,60));for(int e:{-1,1}){Box(TDark,FVector(-82,-4.4f,142+e*40),FVector(124,3,5),FColor(18,18,18),90);Box(TDark,FVector(-82+e*60,-4.4f,142),FVector(5,3,84),FColor(18,18,18),90);}
  Tube(TMetal,FVector(-60,-6,104),FVector(-96,-6,156),1.1f,.8f,5,FColor(30,30,30));Grime(GCrack,-100,150,80,76,FColor(190,196,190),5);
  for(int i=0;i<2;i++){const float X=i?-128:146;Tube(TMetal,FVector(X,-1,44),FVector(X,-8,44),13,12,18,Mix(Bare_,.8f));Tube(i?TGlow:TGlass,FVector(X,-8,44),FVector(X,-9.4f,44),9.6f,9,18,i?FColor(255,226,170):FColor(90,92,84));Tube(TGlow,FVector(X,-2,196),FVector(X,-6,196),5,4,12,Alarm);}
  Box(TDark,FVector(-82,-5,206),FVector(120,8,26),FColor(14,14,14),90);Words(FVector(-82,-9.4f,206),TEXT("HARBOR LINE"),17,FColor(255,196,110),0,SLit);
  Box(TMetal,FVector(-82,-4,70),FVector(52,2,18),FColor(20,22,24),90);Words(FVector(-82,-5.4f,70),TEXT("7041"),15,FColor(220,214,196),0,SFresh);
  Box(TMetal,FVector(-85,-1,36),FVector(136,2,16),Shade(Oxblood),150);Box(TMetal,FVector(-85,-1,48),FVector(136,2,5),Mix(Mustard,.85f),150);
  for(int i=0;i<3;i++)Box(TRust,FVector(-85,-7,8+i*7),FVector(136,14,3.5f),FColor(72,66,60),120);
  // The front door, folded back against the mask, and grab rails either side of the way through.
  Box(TMetal,FVector(D+78,-44,100),FVector(5,74,198),Mix(Bare_,.85f),130);Box(TGlass,FVector(D+78,-44,142),FVector(6.4f,46,70),FColor(52,62,60));for(int e:{-1,1})Tube(TMetal,FVector(D+e*82,-6,70),FVector(D+e*82,-6,160),1.7f,1.7f,6,Mustard,false);
  Grime(GStreak,-85,120,140,190,Streak,4.8f);Grime(GRust,-60,30,120,90,Rusty,4.9f);
  Light(FVector(-128,-60,60),FColor(255,220,160),800,2200,1.4f,2);
 }
 // The motorman's cab: one closed booth beside the passage.
 void Booth(){
  const FColor In=Mix(Cream_,.8f);const float X=-605,Y=24;
  for(float Z:{45.f,204.f})Box(TMetal,FVector(X,84,Z),FVector(6,122,Z<100?90:42),In,160);for(float Q:{30.f,140.f})Box(TMetal,FVector(X,Q,136),FVector(6,14,94),In,160);Box(TGlass,FVector(X,84,136),FVector(2,96,92),FColor(66,76,72));
  for(float Z:{45.f,204.f})Box(TMetal,FVector(-675,Y,Z),FVector(146,6,Z<100?90:42),In,160);for(float Q:{-742.f,-612.f})Box(TMetal,FVector(Q,Y,136),FVector(12,6,94),In,160);Box(TGlass,FVector(-677,Y,136),FVector(118,2,92),FColor(66,76,72));
  {FTurn T(*this,FVector(-675,Y-3,0),0);Words(FVector(0,-.8f,76),TEXT("MOTORMAN ONLY"),9,FColor(150,30,24),0,SFresh);Grime(GHand_(),20,112,60,60,Gore,.9f);}
  Box(TMetal,FVector(-722,86,86),FVector(46,112,12),FColor(48,50,50),120,FRotator(-8,0,0));Box(TMetal,FVector(-730,86,40),FVector(30,112,80),FColor(58,60,58),120);
  for(int i=0;i<5;i++)Tube(i%2?TGlow:TPlaster,FVector(-722,48+i*19,92),FVector(-721,48+i*19,95),6,6,12,i%2?FColor(120,220,150):FColor(190,184,160));Tube(TMetal,FVector(-706,60,92),FVector(-700,60,112),2.4f,2,6,FColor(90,70,40));Tube(TDark,FVector(-700,60,112),FVector(-698,60,118),5,5,8,FColor(16,16,16));Tube(TMetal,FVector(-706,112,92),FVector(-694,104,108),2.2f,2,6,FColor(120,30,24));
  Tube(TMetal,FVector(-660,86,0),FVector(-660,86,46),4,4,8,FColor(60,60,60));Soft(TCloth,FVector(-660,86,46),FVector(40,42,9),FColor(58,36,30));Drop(LBone,FVector(-650,84,1),1);Stain(GBlood,FVector(-650,80,.6f),110,90,0,Gore);
  Light(FVector(-690,84,120),FColor(120,230,160),420,900,.8f,3);
 }
 static int GHand_(){return GArt+AHands;}

 // ---- colliders: the same for every car, apart from the hole in the fourth -------------------
 void Hard(int K){
  auto Wall=[&](int S,float X0,float X1){Solid(FVector((X0+X1)*.5f,S*(HalfW-5),112.5f),FVector(X1-X0,10,225),0,TEXT("Metal"));};
  for(int S:{-1,1}){
   Wall(S,-HalfL,-500-DoorHalf);Wall(S,-500+DoorHalf,-DoorHalf);if(K==CDark&&S>0){Wall(S,DoorHalf,135);Wall(S,365,500-DoorHalf);}else Wall(S,DoorHalf,500-DoorHalf);Wall(S,500+DoorHalf,HalfL);
   for(float X:{-500.f,0.f,500.f}){Solid(FVector(X,S*(HalfW-5),212.5f),FVector(DoorHalf*2,10,25),0,TEXT("Metal"));if(K==CWreck&&S>0&&X<100)Solid(FVector(X,S*(HalfW-5),100),FVector(DoorHalf*2,10,200),0,TEXT("Metal"));}
  }
  for(int E:{-1,1}){const float Mid=K==CCab&&E<0?-60:0;for(int s:{-1,1}){const float A=Mid+s*75,B=s*HalfW;Solid(FVector(E*(HalfL-5),(A+B)*.5f,112.5f),FVector(10,FMath::Abs(B-A),225),0,TEXT("Metal"));}Solid(FVector(E*(HalfL-5),Mid,215),FVector(10,150,20),0,TEXT("Metal"));}
  if(K==CCab)Solid(FVector(-672,84,112.5f),FVector(140,122,225),0,TEXT("Metal"));
  for(int S:{-1,1})for(int g=0;g<4;g++)if(Seated(K,S,g)){const float X0=g==0?-736:g==1?-410:g==2?90:596,X1=g==0?-596:g==1?-90:g==2?410:736;Solid(FVector((X0+X1)*.5f,S*121,23),FVector(X1-X0,48,46),0,TEXT("Metal"));}
 }
 // Which stretches have seats: S is the side, G counts from the -X end.
 static bool Seated(int K,int S,int G){
  if(K==CCab)return !(G==0)&&!(G==3&&S>0);
  if(K==CRefuge)return !(G==0&&S<0)&&!(G==2&&S>0);
  if(K==CDark)return !(G==2&&S>0)&&!(G==0&&S<0);
  if(K==CWreck)return !(G==0&&S>0)&&!(G==3&&S<0);
  return !(G==3&&S<0);
 }
 void Draw(int K){
  FOwn Own(*this,FVector(K*37,0,40));Inside(K);Roof(K);
  for(int S:{-1,1}){FTurn T(*this,FVector(0,S*HalfW,0),S<0?0:180);
   for(int g=0;g<4;g++){static const float A[]={-HalfL,-430,70,570},B[]={-570,-70,430,HalfL};const int G=S<0?g:3-g;if(K==CDark&&S>0&&G==2){Breach(A[g],B[g]);continue;}Skin(A[g],B[g],K,Seated(K,S,G));}
   for(float X:{-500.f,0.f,500.f})Doorway(X,K,K==CWreck&&S>0&&-X<100);
   for(float X:{-660.f,660.f}){Box(TMetal,FVector(X,-1.2f,201),FVector(46,2,17),FColor(20,22,24),90);Words(FVector(X,-2.6f,201),FString::Printf(TEXT("704%d"),K+1),14,FColor(222,216,196),0,SFresh);}
   Box(TDark,FVector(250,-3,202),FVector(118,6,22),FColor(12,12,12),90);if(K<CDark)Words(FVector(250,-6.6f,202),K==CRefuge?TEXT("NOT IN SERVICE"):TEXT("HARROW STREET"),12,FColor(255,184,90),0,SLit);
   if(K==CDark||K==CWreck||(K==CCab&&S<0)){static const int Tag[]={ARun,ANoExit,AHelp,AStayLit};Grime(GArt+Tag[(K+(S>0))%4],S>0?-660+K*10:-250,30,140,100,K==CCab?FColor(190,176,60):FColor(170,52,40),3.6f);}
  }
  EndWall(1,K);if(K==CCab){EndWall(-1,K,-60);Booth();Face();}else EndWall(-1,K);
 }
 // The hole in the side of the dark car: something came through from the platform.
 void Breach(float X0,float X1){
  const FColor St=Mix(Bare_,.75f);for(int e:{-1,1}){const float A=e<0?X0:X1-65,B=e<0?X0+65:X1;Box(TSteel,FVector((A+B)*.5f,2.5f,100),FVector(B-A,5,248),St,140);Box(TMetal,FVector((A+B)*.5f,7.5f,112),FVector(B-A,5,225),Mix(Cream_,.7f),170);
   float Z=2;while(Z<196){const float H=R.FRandRange(9,44),D=R.FRandRange(4,46),W=R.FRandRange(3,30);const float Q=e<0?B:A;const FVector P(Q,3,Z),U(Q,3,FMath::Min(Z+H,200.f)),V(Q-e*W,3+D,Z+H*R.FRandRange(.1f,.95f));Z+=H;Quad(TSteel,P,V,U,U,St);Quad(TSteel,V,P,U,U,Mix(St,.7f));}}
  Box(TSteel,FVector((X0+X1)*.5f,2.5f,214),FVector(X1-X0,5,22),St,140);for(int i=0;i<4;i++)Tube(TDark,FVector(X0+90+i*62,8,212),FVector(X0+80+i*66,16+i*5,168-i*9),1,.8f,4,i%2?FColor(120,30,24):FColor(22,22,22),false);
  Grime(GClaw,X0+34,120,90,120,Gore,3.4f);Grime(GClaw,X1-30,90,80,110,Gore,3.4f);Stain(GDrag,FVector((X0+X1)*.5f,60,.8f),130,230,0,Gore);
 }
 // ---- what happened in each car -------------------------------------------------------------
 void Life(int K){
  auto Bag=[&](const TCHAR* N,FVector P,float Yaw,float Sc=1){Model(N,P,Yaw,Sc,Worn());};
  switch(K){
   case CCab: // where the crew held on: little light, one way out through the front
    Light(FVector(-300,0,196),Cool,820,2000,.7f,1);Light(FVector(180,0,196),Cool,820,1900,.7f,0);Light(FVector(600,0,196),FColor(255,176,96),620,1500,.7f,2);
    Cache(FVector(655,100,0),-1,1);Bag(TEXT("extinguisher"),FVector(-590,-122,0),40);Bag(TEXT("toolbox"),FVector(600,118,0),14);Stain(GDrag,FVector(-420,-20,.8f),110,300,84,Gore);Noise(FAtmosphere::Radio,FVector(-690,84,90));break;
   case CCommuter: // left in a hurry, still lit: the car everyone sees first
    // In the campaign it is shut and all but dark (TrainShut in StorySetsBooth.inl). Same calls, so the same numbers follow and the baked car fits both.
    {const float On=Tale()?.05f:1.f;Light(FVector(-540,0,196),Cool,800,Tale()?900:2500,.6f,0);Light(FVector(-90,0,196),Cool,800,2600*On,.6f,1);Light(FVector(260,0,196),Cool,760,2300*On,.6f,0);Light(FVector(630,0,196),Cool,700,2000*On,.6f,2);}
    Bag(TEXT("suitcase"),FVector(650,-112,0),8);Bag(TEXT("suitcase_b"),FVector(706,-108,0),84,.9f);Bag(TEXT("suitcase_b"),FVector(-250,-118,47),8,.7f);Bag(TEXT("wheelchair"),FVector(612,-104,0),160,.9f);
    for(int i=0;i<4;i++){Drop(LPaper,FVector(-300+i*170,(i%2?-1:1)*112,48),.8f);}Soft(TCloth,FVector(330,116,46),FVector(54,34,13),FColor(66,58,76),FRotator(0,16,0));Noise(FAtmosphere::Buzz,FVector(0,0,210));break;
   case CRefuge:{ // people lived here for a while
    Light(FVector(260,70,96),Tungsten,760,2300,.9f,4);Light(FVector(-610,-60,110),Tungsten,560,1300,.9f,4);Light(FVector(-160,0,196),Cool,680,1300,.6f,3);
    for(int i=0;i<2;i++){const FVector P(165+i*172,104,0);Soft(TCloth,P,FVector(160,70,16),i?FColor(58,54,46):FColor(46,48,52),FRotator(0,i?3:-2,0),.3f,.06f);Soft(TCloth,P+FVector(-60,4,14),FVector(34,48,11),FColor(44,42,36));
     const float Sd=i*137.f;Drape(TCloth,14,9,[&](int a,int b){const double U=a/14.,V=b/9.*2-1,Edge=FMath::Max(FMath::Abs(V)-.72,0.)/.28;return P+FVector(-34+U*112+5*Rough(b*30+Sd,a*9,40),V*40+4*Rough(a*26+Sd,b*8,40),FMath::Max(1.2,18.5+3.4*Rough(a*17+Sd,b*19,26)-15*Edge*Edge));},i?FColor(74,30,27):FColor(36,48,56),110);}
    Lantern(FVector(250,70,0));Lantern(FVector(-600,-104,34));Bag(TEXT("crate_a"),FVector(-600,-112,0),4,.85f);Cache(FVector(-668,-100,0),2,1);
    for(int i=0;i<4;i++)Bag(TEXT("bottles"),FVector(-380+i*22,114,47),i*40,.7f);Bag(TEXT("cans"),FVector(-250,112,47),30,.9f);Bag(TEXT("radio"),FVector(-150,-114,47),190,.7f);
    // Blankets hung across the seats for a bit of privacy; they stop short of the aisle.
    for(int e:{-1,1}){const float X=e*84.f;Drape(TCloth,7,8,[&](int i,int j){return FVector(X+4*FMath::Sin(i*1.9+j*.3),70+i*10.5,190-j*19+(j==8?3*FMath::Sin(i*2.):0));},e<0?FColor(50,45,38):FColor(36,44,50),120);Drape(TCloth,7,8,[&](int i,int j){return FVector(X+4*FMath::Sin((7-i)*1.9+j*.3)-.6,143.5-i*10.5,190-j*19+(j==8?3*FMath::Sin((7-i)*2.):0));},e<0?FColor(50,45,38):FColor(36,44,50),120);}
    {FTurn T(*this,FVector(-660,-144.6f,0),180);Grime(GArt+ATally,0,60,70,60,FColor(40,36,30),1.6f);}{FTurn T(*this,FVector(250,144,0),0);Grime(GArt+AMissing,-20,60,110,80,FColor(210,200,170),1.8f);}break;}
   case CDark: // one tube, stuttering
    Light(FVector(-150,52,196),Cool,900,2600,1.1f,3);Light(FVector(540,0,170),Alarm,760,1500,1,2);
    for(int i=0;i<3;i++){const float X=-420+i*330;Swing(FVector(X,i%2?26:-30,220),i*50,4,.6f,[&](){for(int k=0;k<4;k++)Tube(TDark,FVector(k*3-5,0,0),FVector(k*7-12,k*2,-16-k*5),.9f,.7f,4,k%2?FColor(130,34,26):FColor(20,20,20),false);});}
    Box(TMetal,FVector(-330,-30,211),FVector(118,58,3),Mix(Cream_,.6f),150,FRotator(-7,10,0));Bag(TEXT("trashbag"),FVector(-650,-112,0),30);Cache(FVector(-690,-100,0));
    Skeleton(FVector(-250,-84,.6f),200);Stain(GBlood,FVector(120,10,.8f),240,170,30,Gore);Stain(GDrag,FVector(420,0,.8f),120,280,90,Gore);
    {FTurn T(*this,FVector(-250,-144.4f,0),180);Grime(GArt+ARun,0,66,200,60,Gore,1.6f);}
    // A door leaf torn off its track, flat on the floor.
    Box(TMetal,FVector(300,20,2.2f),FVector(196,68,3.4f),Mix(Bare_,.6f),130,FRotator(0,12,0));Noise(FAtmosphere::Buzz,FVector(-150,52,200));Noise(FAtmosphere::Creak,FVector(600,0,120));break;
   case CWreck:
    Light(FVector(-480,0,190),Alarm,820,2000,1.2f,2);Light(FVector(420,20,180),FColor(255,176,96),900,2400,1.2f,3);Cache(FVector(-664,98,0),0,2);
    // The tunnel roof came through here. What hangs is above head height.
    Box(TConcrete,FVector(170,70,236),FVector(210,120,24),Mix(Dry,.8f),200,FRotator(6,14,7));for(int i=0;i<7;i++)Tube(TRust,FVector(80+i*30,30,228),FVector(70+i*32,4+i%3*9,206),1.1f,1.1f,5,Rusty,false);
    for(int i=0;i<16;i++)Drop(LRubble,FVector(170+R.FRandRange(-150,150),R.FRandRange(-30,90),1),1.3f);for(int i=0;i<5;i++)Tube(TDark,FVector(-200+i*60,-20+i*7,222),FVector(-210+i*66,-26+i*9,202-i%2*4),1,.8f,4,i%2?FColor(130,34,26):FColor(20,20,20),false);
    Stain(GDirt,FVector(170,10,.9f),420,240,10,FColor(120,114,102));Stain(GBlood,FVector(-300,10,.8f),220,150,60,Gore);Skeleton(FVector(640,-96,.6f),70);Noise(FAtmosphere::Creak,FVector(0,0,150));Noise(FAtmosphere::Drip,FVector(300,40,30));break;
  }
 }
 void Lantern(FVector P){
  Tube(TMetal,P,P+FVector(0,0,5),8,8,12,FColor(120,34,24));Tube(TGlow,P+FVector(0,0,6),P+FVector(0,0,18),4.6f,3.6f,10,FColor(255,190,104));for(int i=0;i<4;i++){const float A=i*PI/2;Tube(TMetal,P+FVector(FMath::Cos(A)*7,FMath::Sin(A)*7,5),P+FVector(FMath::Cos(A)*6,FMath::Sin(A)*6,20),.6f,.6f,4,FColor(60,56,50),false);}
  Tube(TMetal,P+FVector(0,0,20),P+FVector(0,0,25),7,3,12,FColor(120,34,24));for(int e:{-1,1})Tube(TMetal,P+FVector(e*6,0,22),P+FVector(0,0,34),.5f,.5f,4,FColor(60,56,50),false);
 }
 // Where the last car lies: the nose has dropped to the track bed, its tail is still near platform height.
 const FVector WreckAt=FVector(4250,-542,-52);const FRotator WreckLean=FRotator(-2.3f,-3,-3);
 void Wreck(){
  {FLean Tilt(*this,WreckAt,WreckLean);
   Deck(FVector(0,0,-10),FVector(CarL,CarW,20),TEXT("Metal"));Solid(FVector(0,0,-58),FVector(CarL-20,CarW-10,76),0,TEXT("Metal"));Solid(FVector(0,0,240),FVector(CarL,CarW,30),0,TEXT("Metal"));Hard(CWreck);Draw(CWreck);Life(CWreck);
   for(int S:{-1,1})Box(TRust,FVector(0,S*140,-34),FVector(CarL-30,12,30),FColor(66,58,52),160);Bogie(520,-40);Bogie(-560,-10);
   for(float X:{-650.f,0.f,560.f})Check(FVector(X,0,0));}
  // Ways in: timbers at the high end and by the doors that hang too far above the ballast.
  auto Step=[&](FVector P,FVector S){Deck(P-FVector(0,0,S.Z*.5f),S,TEXT("Wood"));FOwn Own(*this,P);const bool Wide=S.X>S.Y;const int N=FMath::Max(1,int((Wide?S.X:S.Y)/24)),Up=FMath::Max(1,FMath::RoundToInt(S.Z/20));
   for(int k=0;k<Up;k++)for(int i=0;i<N;i++){const float U=((i+.5f)/N-.5f)*(Wide?S.X:S.Y);Box(TWood,P+FVector(Wide?U:0,Wide?0:U,-(k+.5f)*S.Z/Up),FVector(Wide?S.X/N-2:S.X,Wide?S.Y:S.Y/N-2,S.Z/Up-1),Shade(FColor(112,92,70),.6f),140);}};
  Step(FVector(3456,-500,-56),FVector(60,170,64));Step(FVector(3394,-500,-88),FVector(64,170,32));Step(FVector(4243,-738,-90),FVector(170,70,30));Step(FVector(4752,-376,-92),FVector(170,66,28));
  // It took the tunnel wall with it: rubble fills the narrow side, so nobody can be wedged in there.
  Solid(FVector(3700,-324,45),FVector(400,48,330),0,TEXT("Stone"));Solid(FVector(4245,-337,45),FVector(690,74,330),0,TEXT("Stone"));
  // The same beside the steps down from the tunnel bench.
  Solid(FVector(3978,-714,-70),FVector(156,66,100),0,TEXT("Stone"));{FOwn Own(*this,FVector(3978,-714,-70));for(int i=0;i<9;i++)Box(TConcrete,FVector(3914+i*16,-714+R.FRandRange(-12,12),R.FRandRange(-108,-50)),FVector(R.FRandRange(34,70),R.FRandRange(30,54),R.FRandRange(28,60)),Shade(Dry,.6f,.9f),180,FRotator(R.FRandRange(-24,24),R.FRandRange(0,90),R.FRandRange(-14,14)));}
  {FOwn Own(*this,FVector(4100,-330,0));for(int i=0;i<30;i++){const float X=3520+i*36;const float Z=R.FRandRange(-110,170);Box(i%4?TConcrete:TBrick,FVector(X,-330+R.FRandRange(-14,10),Z),FVector(R.FRandRange(50,130),R.FRandRange(34,66),R.FRandRange(36,100)),Shade(i%4?Dry:FColor(128,84,66),.6f,.9f),180,FRotator(R.FRandRange(-26,26),R.FRandRange(-14,14),R.FRandRange(-12,12)));}
   for(int i=0;i<6;i++){const FVector P(3600+i*170,-350,R.FRandRange(60,190));Tube(TRust,P,P+FVector(R.FRandRange(-60,60),-24,R.FRandRange(10,60)),1.3f,1.3f,5,Rusty,false);}
   Strew({3400,-690,5060,-400},Bed+1,26,{LRubble,LShard,LRubble,LSplinter});Stain(GDrag,FVector(3380,-513,Bed+1),200,420,90,FColor(40,34,28));}
 }
 void Train(){
  const float A=CarX(0)-HalfL,Z=CarX(Cars-1)+HalfL,Mid=(A+Z)*.5f,Long=Z-A;
  // One floor that also bridges the slots along both platform edges, one solid block under it, one roof.
  Deck(FVector(Mid,(SouthEdge+IsleS)*.5f,-10),FVector(Long,IsleS-SouthEdge,20),TEXT("Metal"));Solid(FVector(Mid,(SouthEdge+IsleS)*.5f,-70),FVector(Long,IsleS-SouthEdge,100),0,TEXT("Metal"));
  Deck(FVector(Mid,TrackA,CarTop-15),FVector(Long,CarW,30),TEXT("Metal"));
  {const FVector Lo_=At(FVector(Mid-Long*.5f-60,TrackA-CarW*.5f-60,CarTop)),Hi_=At(FVector(Mid+Long*.5f+60,TrackA+CarW*.5f+60,CarTop));AField::FLow L;L.Area=FBox2D(FVector2D(FMath::Min(Lo_.X,Hi_.X),FMath::Min(Lo_.Y,Hi_.Y)),FVector2D(FMath::Max(Lo_.X,Hi_.X),FMath::Max(Lo_.Y,Hi_.Y)));L.Floor=Lo_.Z;L.Top=Lo_.Z-CarTop+Lid-12;Field->Lows.Add(L);} // the ceiling over the roofs is only drawn
  for(int i=0;i<Cars;i++){FTurn T(*this,FVector(CarX(i),TrackA,0),0);Hard(i);
   for(int e:{-1,1})Deck(FVector(e*395,0,262),FVector(250,150,14),TEXT("Metal"));
   Draw(i);Life(i);Check(FVector(0,0,0));Check(FVector(0,0,CarTop));
   if(i+1<Cars){for(int s:{-1,1})Solid(FVector(HalfL+Gang*.5f,s*115,112.5f),FVector(Gang,80,225),0,TEXT("Metal"));FOwn Own(*this,FVector(HalfL,0,0));Bellows(HalfL+Gang*.5f);}}
  // Up to the roof: from platform 1 by the first car, from the island by the last.
  Ladder(FVector(CarX(0)+660,TrackA-HalfW-3,0),0,CarTop);Ladder(FVector(CarX(3)-660,TrackA+HalfW+3,0),180,CarTop);
  // The tail, as seen from the track bed.
  {FTurn T(*this,FVector(CarX(Cars-1),TrackA,0),0);FOwn Own(*this,FVector(HalfL,0,0));Bogie(600);Box(TDark,FVector(HalfL-14,0,-64),FVector(8,300,92),FColor(16,15,14),140);Box(TRust,FVector(HalfL-6,0,-30),FVector(14,290,24),FColor(70,62,56),150);Box(TRust,FVector(HalfL+16,0,-46),FVector(60,30,26),FColor(80,66,54),120);Tube(TRust,FVector(HalfL+46,0,-46),FVector(HalfL+58,0,-46),18,16,10,FColor(80,66,54));
   for(int s:{-1,1}){Tube(TDark,FVector(HalfL,s*46,-34),FVector(HalfL+18,s*44,-78),2.4f,2.4f,6,FColor(20,20,20));Tube(TGlow,FVector(HalfL,s*128,206),FVector(HalfL+5,s*128,206),5,4.4f,12,Alarm);}Light(FVector(HalfL+70,0,190),Alarm,800,1800,1.3f,0);}
  Wreck();
 }
};
