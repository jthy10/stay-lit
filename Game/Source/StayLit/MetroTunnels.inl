// Running tunnels, junction and service rooms. Included by MetroTerminal.inl.
//
// Three ways lead east out of the station: tunnel A past the derailed car, the double tunnel B, and
// the service block between them. They meet in the junction, where the old loop comes up from the
// south. West of the buffers the North Line runs on into the tail tunnel, where the work train is.
// Everything ends in fallen ground. This is where most of the infected come from, so each stretch
// has corners, refuges or wall piers to stand behind.
struct FMetroTunnels:FMetroTrain {
 static constexpr float Bore=450,Cave=600; // tunnel and junction heights above the track bed
 enum ELampKind{LDead,LWarm,LRed,LCold};
 const FColor Wall=FColor(112,108,100),OldBrick=FColor(140,112,94),Iron=FColor(86,80,74),Sleeper=FColor(84,68,54),RailSteel=FColor(116,104,94);

 // ---- pieces ---------------------------------------------------------------------------------
 void Block(int M,FTownRect A,float Z0,float Z1,FColor C,float Up=0){const FVector P((A.X0+A.X1)*.5,(A.Y0+A.Y1)*.5,(Z0+Z1)*.5),S(A.W(),A.D(),Z1-Z0);Box(M,P+FVector(0,0,Up*.5f),S-FVector(0,0,Up),C); // Up: how far the drawn underside is lifted clear of a ceiling
  Solid(P,S,0,Ring(M));}
 // A raised floor, solid down to the track bed.
 void Stage(FTownRect A,FColor C){
  const FVector P((A.X0+A.X1)*.5,(A.Y0+A.Y1)*.5,Bed*.5),S(A.W(),A.D(),-Bed);Box(TConcrete,P,S,C,300,FRotator::ZeroRotator,16);Deck(P,S);
 }
 // Steps from the track bed up to platform height, foot at P, filled in below.
 void TrackSteps(FVector P,float Yaw,float Wide){
  P.Z=Bed;Flight(P,Yaw,-Bed,Wide,TConcrete,FColor(118,114,104),0,false);FTurn T(*this,P,Yaw);const float Run=RunOf(-Bed);const int N=FMath::RoundToInt(-Bed/18.5f);
  for(int i=1;i<N;i++)Box(TConcrete,FVector(Run*(i+.5f)/N,0,-Bed*i/N*.5f),FVector(Run/N,Wide-6,-Bed*i/N),FColor(92,88,80),200,FRotator::ZeroRotator,16);
  for(int i=0;i<N;i++)Box(TConcrete,FVector(Run*i/N+3,0,-Bed*(i+1)/N+.6f),FVector(5,Wide-8,1.6f),Mix(Tactile,.8f),200);
 }
 // A roof nothing gets through, and that counts as cover overhead.
 void Roof(FTownRect A,float Z){Solid(FVector((A.X0+A.X1)*.5,(A.Y0+A.Y1)*.5,Z+30),FVector(A.W(),A.D(),50));}
 // Fills in around a doorway cut right through a wall. P: middle of the opening at floor level; the wall runs along X.
 void Doorway(FVector P,float Yaw,float Thick,float Low,float Top,const TCHAR* Sign=nullptr,FColor Ink=FColor(205,200,182),FColor Back=FColor(38,84,66),bool Leaf=true){
  FTurn T(*this,P,Yaw);const float W=176,H=226;const FColor Fr(74,82,76);
  if(Low<0)Block(TConcrete,{-W*.5-2,-Thick*.5-1,W*.5+2,Thick*.5+1},Low,-20,Mix(Wall,.8f));
  if(Top>H)Block(TConcrete,{-W*.5-2,-Thick*.5-1,W*.5+2,Thick*.5+1},H,Top,Mix(Wall,.9f));
  for(int e:{-1,1})Box(TMetal,FVector(e*(W*.5f-3),0,H*.5f),FVector(8,Thick+10,H),Fr,160);Box(TMetal,FVector(0,0,H-4),FVector(W,Thick+10,8),Fr,160);
  Box(TConcrete,FVector(0,0,.6f),FVector(W-10,Thick+16,2),FColor(96,90,80),160,FRotator::ZeroRotator,16);
  if(Sign)for(int s:{-1,1}){FTurn Q(*this,FVector(0,s*(Thick*.5+6),H+24),s<0?0:180);Board(FVector::ZeroVector,Sign,15,Ink,Back,TMetal);}
  if(Leaf){FOwn Own(*this,P);FTurn Q(*this,FVector(-W*.5+6,Thick*.5+6,0),R.FRandRange(168,174));const FColor C=Shade(FColor(92,102,94),.75f);Box(TMetal,FVector(80,0,110),FVector(158,5,212),C,160);for(int k=0;k<5;k++)Box(TMetal,FVector(80,-3.4f,34+k*9),FVector(90,3,4),Mix(C,.6f),120,FRotator(0,0,30));Box(TMetal,FVector(146,-7,102),FVector(14,8,5),FColor(140,130,110),100);Grime(GRust,80,60,150,120,Rusty,3.4f);}
 }
 // A caged lamp on a wall (y=0, facing -Y).
 void Bulkhead(FVector P,int Kind,float Power=2600,int Flicker=0,float Radius=900){
  const FColor C=Kind==LRed?Alarm:Kind==LCold?FColor(188,214,226):Tungsten;
  Box(TMetal,P+FVector(0,-5,0),FVector(18,10,26),Iron,120);Tube(Kind?TGlow:TGlass,P+FVector(0,-13,-8),P+FVector(0,-13,8),5.5f,5.5f,8,Kind?C:FColor(44,44,40));
  for(int e:{-1,0,1})Box(TRust,P+FVector(e*6,-20,0),FVector(1.4f,1.4f,24),Iron,90);for(float Z:{-12.f,12.f})Box(TRust,P+FVector(0,-14,Z),FVector(16,14,1.6f),Iron,90);
  Tube(TMetal,P+FVector(0,-4,13),P+FVector(0,-4,60),1.5f,1.5f,5,Iron,false);
  if(Kind){Light(P+FVector(0,-44,-4),C,Radius,Power,Kind==LRed?1.3f:.7f,Flicker);if(Flicker)Noise(FAtmosphere::Buzz,P);}
 }
 // Rails, sleepers and the covered live rail along a line of points on the track bed.
 void Track(TArray<FVector2D> P,int Live=1,float Worn_=.12f){
  float Carry=0;for(int s=0;s+1<P.Num();s++){
   const FVector A(P[s],Bed),Z(P[s+1],Bed);const float L=FVector::Dist(A,Z);FTurn T(*this,A,(Z-A).Rotation().Yaw);FOwn Own(*this,FVector::ZeroVector);const float Lap=P.Num()>2?4:0,Low=Live?0:-1.8f; // tracks without a live rail cross the others, so they lie a little lower
   for(int e:{-1,1}){Box(TRust,FVector(L*.5f,e*72,12.4f+Low),FVector(L+Lap,7,3.2f),RailSteel,160);Box(TRust,FVector(L*.5f,e*72,7+Low),FVector(L+Lap,2.6f,10),FColor(84,52,34),160);Box(TRust,FVector(L*.5f,e*72,2.4f+Low),FVector(L+Lap,13,2.4f),FColor(76,48,32),160);}
   float X=Carry;for(;X<L;X+=64){if(R.FRand()<Worn_)continue;Box(TWood,FVector(X,R.FRandRange(-5,5),-1+Low),FVector(23,248,8),Shade(Sleeper,.6f),180,FRotator(0,R.FRandRange(-2.5f,2.5f),0));for(int e:{-1,1})Box(TRust,FVector(X,e*72,3.4f+Low),FVector(16,26,1.6f),FColor(74,50,36),90);}
   Carry=X-L;
   if(Live){const float Y=Live*138;Box(TRust,FVector(L*.5f,Y,20),FVector(L,8,10),RailSteel,160);Box(TWood,FVector(L*.5f,Y,34),FVector(L,24,4),FColor(148,128,74),180);for(float U=60;U<L;U+=230){Tube(TConcrete,FVector(U,Y,0),FVector(U,Y,15),7,5,7,FColor(120,110,96));Box(TMetal,FVector(U,Y+Live*11,20),FVector(5,3,30),Iron,90);}}
   for(float U=80;U<L;U+=230){const float Y=R.FRandRange(-40,40);if(R.FRand()<.5f)Stain(R.FRand()<.6f?GPuddle:GDirt,FVector(U,Y,1),R.FRandRange(150,260),R.FRandRange(70,120),R.FRandRange(-15,15),FColor(16,16,14));if(R.FRand()<.6f)Drop(*(TArray<int>{LRubble,LPaper,LCans,LBone}.GetData()+R.RandRange(0,3)),FVector(U,Y*2,.6f));}
  }
 }
 static void Bend(TArray<FVector2D>& P,FVector2D C,float Rad,float From,float To,int N=9){for(int i=0;i<=N;i++){const float A=FMath::DegreesToRadians(FMath::Lerp(From,To,float(i)/N));P.Add(C+FVector2D(FMath::Cos(A),FMath::Sin(A))*Rad);}}
 // A signal on a post, seen from -Y. Which lamp is lit: 0 red, 1 amber, 2 none.
 void Signal(FVector P,float Yaw,int Lit_,bool Glow=true){
  FTurn T(*this,P,Yaw);Model(TEXT("signal_head"),FVector::ZeroVector,180,1,Worn(.8f));Solid(FVector(0,3,123),FVector(30,24,246),0,TEXT("Metal"));Stain(GRust,FVector(0,0,1),90,80,0,Rusty);
  if(Lit_>1)return;const float Z=Lit_?198:227;const FColor C=Lit_?FColor(255,160,46):FColor(255,34,22);
  Tube(TGlow,FVector(0,-9,Z),FVector(0,-11.6f,Z),7.6f,6.6f,14,C);if(Glow)Light(FVector(0,-44,Z-4),C,1300,3400,1.7f,0);
 }
 // What hangs on a tunnel wall: ribs, cables on brackets, pipes, refuges, stains, the old waterline.
 // P is the middle of the wall at floor level, facing -Y after the turn.
 void Lining(FVector P,float Yaw,float L,float H,bool Brick=false){
  FTurn T(*this,P,Yaw);FOwn Own(*this,FVector::ZeroVector);TGuardValue<int> G(Band,1);const FColor Rib=Brick?FColor(118,96,82):FColor(98,94,86);
  const float Step=Brick?420:360;for(float X=-L*.5f+Step*.5f;X<L*.5f-20;X+=Step){
   Box(Brick?TBrick:TConcrete,FVector(X,-7,H*.5f),FVector(Brick?52:38,16,H),Shade(Rib,.85f),300,FRotator::ZeroRotator,8);
   if(R.FRand()<.6f)Grime(GStreak,X,H-90,90,190,R.FRand()<.4f?Lime:Streak,16.5f);
   if(R.FRand()<.3f&&!Brick){for(int k=0;k<3;k++)Tube(TRust,FVector(X-12+k*12,-16,150+R.FRandRange(-20,20)),FVector(X-10+k*11,-18,205+R.FRandRange(-10,20)),1.1f,1.1f,4,Rusty,false);Grime(GRust,X,150,60,150,Rusty,16.8f);}}
  // Cables: a tray high up, looser lines beneath that sag between their hooks.
  for(int k=0;k<4;k++)for(float X=-L*.5f;X<L*.5f-30;X+=180){const float E=FMath::Min(X+180,L*.5f),Z=H-118-k*13,Sag=k>1?R.FRandRange(5,16):1;const FVector A(X,-20-k%2*4,Z),B((X+E)*.5f,-20-k%2*4,Z-Sag),C(E,-20-k%2*4,Z);if(k==3&&R.FRand()<.15f){Tube(TDark,A,A+FVector(26,-6,-R.FRandRange(70,150)),1.8f,1.4f,5,FColor(22,22,22));continue;}Tube(TDark,A,B,2.2f,2.2f,5,k==1?FColor(60,34,28):FColor(26,26,26),false);Tube(TDark,B,C,2.2f,2.2f,5,k==1?FColor(60,34,28):FColor(26,26,26),false);}
  for(float X=-L*.5f+30;X<L*.5f;X+=180)Box(TRust,FVector(X,-14,H-138),FVector(5,24,62),Iron,120);
  Tube(TRust,FVector(-L*.5f,-22,H-196),FVector(L*.5f,-22,H-196),6.5f,6.5f,8,FColor(112,58,44),false);for(float X=-L*.5f+130;X<L*.5f;X+=390){Tube(TRust,FVector(X-7,-22,H-196),FVector(X+7,-22,H-196),10,10,8,FColor(84,48,38));if(R.FRand()<.35f)Grime(GRust,X,H-240,70,110,Rusty,1.2f);}
  // Refuges, painted white once so a man could find one in the dark.
  for(float X=-L*.5f+Step;X<L*.5f-60;X+=Step*2){const float W=76;Box(TDark,FVector(X,-1.2f,98),FVector(W,2,196),FColor(12,12,11),200,FRotator::ZeroRotator,8);for(int e:{-1,1})Quad(TPlaster,FVector(X+e*(W*.5f+8)-8,-1.6f,0),FVector(X+e*(W*.5f+8)+8,-1.6f,0),FVector(X+e*(W*.5f+8)+8,-1.6f,206),FVector(X+e*(W*.5f+8)-8,-1.6f,206),Mix(White,.62f));Quad(TPlaster,FVector(X-W*.5f,-1.6f,196),FVector(X+W*.5f,-1.6f,196),FVector(X+W*.5f,-1.6f,212),FVector(X-W*.5f,-1.6f,212),Mix(White,.62f));
   Board(FVector(X+W*.5f+52,-2,150),FString::Printf(TEXT("%d"),100+int(FMath::Abs(At(FVector(X,0,0)).X))/50),18,FColor(30,30,28),FColor(176,168,140),TMetal);}
  // One waterline through all the tunnels: dark below, a lime crust along the top.
  for(float X=-L*.5f;X<L*.5f-40;X+=300){const float W=FMath::Min(300.f,L*.5f-X);Grime(GMold,X+W*.5f,38,W*1.1f,96,FColor(24,26,20),1.f);for(float U=0;U<W-8;U+=50)Box(TPlaster,FVector(X+U+25,-.6f,84+R.FRandRange(-3,3)),FVector(52,1.6f,R.FRandRange(3,9)),Mix(Lime,R.FRandRange(.3f,.5f)),90,FRotator(R.FRandRange(-2,2),0,0));
   if(R.FRand()<.45f)Grime(R.FRand()<.5f?GCrack:GPeel,X+R.FRandRange(40,W),R.FRandRange(120,H-150),R.FRandRange(110,220),R.FRandRange(120,220),Mix(Wall,.3f),1.7f);if(R.FRand()<.35f)Grime(GStreak,X+R.FRandRange(0,W),H-110,120,220,R.FRand()<.5f?Lime:Rusty,1.9f);if(R.FRand()<.12f)Grime(GClaw,X+W*.5f,130,110,120,FColor(20,16,14),2.1f);}
 }
 // Beams, dead tubes and hanging cable under a tunnel ceiling. A runs along X unless Turned.
 void Ribs(FTownRect A,float Z,float Step,bool Brick,bool AlongY=false){
  FOwn Own(*this,FVector((A.X0+A.X1)*.5,(A.Y0+A.Y1)*.5,Z));TGuardValue<int> G(Band,1);const float L=AlongY?A.D():A.W(),W=AlongY?A.W():A.D();FTurn T(*this,FVector((A.X0+A.X1)*.5,(A.Y0+A.Y1)*.5,Z),AlongY?90:0);
  for(float X=-L*.5f+Step*.5f;X<L*.5f;X+=Step){const FColor C=Shade(Brick?FColor(116,94,80):FColor(92,88,80),.8f);
   if(Brick){Box(TBrick,FVector(X,0,-14),FVector(52,W*.62f,28),C,300,FRotator::ZeroRotator,32);for(int e:{-1,1})Box(TBrick,FVector(X,e*W*.405f,-56),FVector(52,W*.235f,30),C,300,FRotator(0,0,e*-32));}
   else {Box(TRust,FVector(X,0,-6),FVector(30,W,5),FColor(82,62,50),240);Box(TRust,FVector(X,0,-22),FVector(6,W,30),FColor(74,56,46),240);Box(TRust,FVector(X,0,-38),FVector(30,W,5),FColor(82,62,50),240);}
   if(R.FRand()<.35f){const float Y=R.FRandRange(-.35f,.35f)*W;for(int k=0;k<3;k++)Tube(TPlaster,FVector(X+Step*.3f+k*9,Y+k*6,-2),FVector(X+Step*.3f+k*9,Y+k*6,-R.FRandRange(14,46)),3,.4f,5,Lime,false);Stain(GRing,FVector(At(FVector(X+Step*.3f,Y,0)).X*0+X+Step*.3f,Y,(Bed-Z)+1),90,80,0,Mix(Lime,.7f));if(R.FRand()<.5f)Noise(FAtmosphere::Drip,FVector(X+Step*.3f,Y,Bed-Z+4));}
   if(R.FRand()<.3f){const FVector Q(X+Step*.55f,R.FRandRange(-.3f,.3f)*W,-2);Swing(Q,R.FRandRange(0,360),3,.6f,[&](){FVector U=FVector::ZeroVector;for(int k=0;k<6;k++){const FVector N=U+FVector(R.FRandRange(-10,10),R.FRandRange(-10,10),-R.FRandRange(14,26));Tube(TDark,U,N,1.3f,1.2f,4,FColor(18,18,18),false);U=N;}});}
  }
 }
 // Where the ground came in. The heap faces -Y; nobody gets past it or up it.
 void Collapse(FVector P,float Yaw,float W,float H){
  FTurn T(*this,P,Yaw);Solid(FVector(0,-125,H*.5),FVector(W,290,H),0,TEXT("Stone"));if(Blind)return;FOwn Own(*this,FVector::ZeroVector);const float Seed=R.FRandRange(0,400);
  Drape(TConcrete,FMath::Max(12,int(W/42)),16,[&](int i,int j){const double X=W*(double(i)/FMath::Max(12,int(W/42))-.5),V=double(j)/16;const double N=Rough(X+Seed,V*420,150)*70+Rough(X+Seed,V*420,52)*26;return FVector(X,-330+V*250-N*(V<.05?.3:1)-FMath::Sin(V*PI)*36,-8+V*(H+12)+N*.35*FMath::Sin(V*PI));},FColor(104,98,88),260);
  for(int k=0;k<int(W/95);k++){const float X=R.FRandRange(-.48f,.48f)*W,V=R.FRand();const FVector S(R.FRandRange(120,300),R.FRandRange(90,190),R.FRandRange(18,30));const FVector C(X,-330+V*235,20+V*H*.86f);const FRotator Q(R.FRandRange(-38,38),R.FRandRange(-60,60),R.FRandRange(-58,-22));Box(TConcrete,C,S,Shade(FColor(142,136,124),.65f),260,Q);
   for(int b=0;b<4;b++){const FVector E=C+Q.RotateVector(FVector(S.X*.5f,(b-1.5f)*S.Y*.22f,0)),D=E+Q.RotateVector(FVector(R.FRandRange(26,70),0,0));Tube(TRust,E,D,1.2f,1.2f,4,Rusty,false);Tube(TRust,D,D+FVector(R.FRandRange(-10,10),R.FRandRange(-20,4),-R.FRandRange(12,40)),1.2f,1.f,4,Rusty,false);}}
  for(int k=0;k<int(W/36);k++){const float X=R.FRandRange(-.49f,.49f)*W,V=R.FRandRange(0,.9f),Q=1.15f-V*.6f;Box(k%5==0?TBrick:TConcrete,FVector(X,-338+V*240,V*H*.95f),FVector(R.FRandRange(50,130),R.FRandRange(50,100),R.FRandRange(36,90))*Q,Shade(k%5==0?FColor(126,88,70):FColor(118,111,99),.65f),230,FRotator(R.FRandRange(-40,40),R.FRandRange(0,180),R.FRandRange(-40,40)));}
  for(int k=0;k<int(W/120);k++){const float X=R.FRandRange(-.48f,.48f)*W;Box(R.FRand()<.4f?TBrick:TConcrete,FVector(X,-R.FRandRange(300,350),R.FRandRange(6,26)),FVector(R.FRandRange(30,74),R.FRandRange(26,54),R.FRandRange(20,44)),Shade(FColor(130,120,106),.6f),200,FRotator(R.FRandRange(-30,30),R.FRandRange(0,180),R.FRandRange(-30,30)));}
  {const float X=R.FRandRange(-.3f,.3f)*W;Tube(TRust,FVector(X-60,-200,H*.72f),FVector(X+120,-420,H*.42f),13,13,10,FColor(110,66,48));Tube(TRust,FVector(X-190,-180,H*.95f),FVector(X-60,-372,H*.30f),7,7,6,FColor(86,60,46));}
  Strew({-W*.5,-560,W*.5,-300},.8f,int(W/34),{LRubble,LRubble,LSplinter,LRubble});Stain(GDirt,FVector(0,-410,1),W,300,0,Mix(Dry,.6f));Noise(FAtmosphere::Drip,FVector(W*.2f,-380,4));Noise(FAtmosphere::Creak,FVector(0,-200,H*.6f));
 }
 // A riveted post from bed to ceiling, with a hazard band where trains would have clipped it.
 void Pillar(float X,float Y,float H){
  FTurn T(*this,FVector(X,Y,Bed),0);const FColor C=Mix(Post,.85f);for(int e:{-1,1})Box(TRust,FVector(e*15,0,H*.5f),FVector(4,32,H),C,200);Box(TRust,FVector(0,0,H*.5f),FVector(28,4,H),C,200);Box(TConcrete,FVector(0,0,14),FVector(56,52,28),FColor(112,106,96));
  Box(TMetal,FVector(0,0,H-26),FVector(60,54,8),C,120);for(int e:{-1,1})for(int k=0;k<3;k++)Box(TMetal,FVector(e*17.6f,0,96+k*26),FVector(1.4f,31,13),Mix(Mustard,.75f),90);
  for(int e:{-1,1})for(float Z=44;Z<H-40;Z+=46)for(int y:{-1,1})Tube(TRust,FVector(e*17,y*10,Z),FVector(e*18.6f,y*10,Z),1.9f,1.3f,5,Mix(C,.8f));Solid(FVector(0,0,H*.5),FVector(40,40,H),0,TEXT("Metal"));Stain(GRust,FVector(0,0,1),110,100,0,Rusty);
 }
 // A pier of the wall between two tracks: long enough to stand behind.
 void Pier(float X0,float X1,float Y,float H,bool Paint_){
  Block(TConcrete,{X0,Y-20.,X1,Y+20.},Bed,Bed+H,Mix(Wall,.92f));const float X=(X0+X1)*.5f,L=X1-X0;
  for(int s:{-1,1}){FTurn T(*this,FVector(X,Y+s*20,Bed),s<0?0:180);FOwn Own(*this,FVector::ZeroVector);Grime(GMold,0,40,L,100,FColor(24,26,20),1);for(float U=-L*.5f+18;U<L*.5f-40;U+=50)Box(TPlaster,FVector(U+25,-.6f,84+R.FRandRange(-3,3)),FVector(52,1.6f,R.FRandRange(3,9)),Mix(Lime,R.FRandRange(.3f,.5f)),90,FRotator(R.FRandRange(-2,2),0,0));Grime(GStreak,R.FRandRange(-60,60),H-110,150,230,R.FRand()<.5f?Mix(Lime,.55f):Rusty,1.5f);
   Quad(TPlaster,FVector(-L*.5f+2,-1.2f,0),FVector(-L*.5f+16,-1.2f,0),FVector(-L*.5f+16,-1.2f,210),FVector(-L*.5f+2,-1.2f,210),Mix(White,.6f));Quad(TPlaster,FVector(L*.5f-16,-1.2f,0),FVector(L*.5f-2,-1.2f,0),FVector(L*.5f-2,-1.2f,210),FVector(L*.5f-16,-1.2f,210),Mix(White,.6f));
   if(Paint_&&s<0)Grime(GArt+(int(X)%3?ANoExit:AHands),0,170,170,130,FColor(170,40,26),2);}
 }
 // Sleepers stacked for a job nobody finished: low enough to walk over.
 void Stack(FVector P,float Yaw){
  FTurn T(*this,P,Yaw);Deck(FVector(0,0,22),FVector(250,130,44),TEXT("Wood"));FOwn Own(*this,FVector::ZeroVector);
  for(int k=0;k<5;k++)Box(TWood,FVector(R.FRandRange(-6,6),-52+k*26,10),FVector(248,23,20),Shade(Sleeper,.65f),180);for(int k=0;k<4;k++)Box(TWood,FVector(R.FRandRange(-10,10),-42+k*28,33),FVector(246,23,20),Shade(Sleeper,.65f),180,FRotator(0,R.FRandRange(-3,3),0));Stain(GDirt,FVector(0,0,.6),330,210,0,Soil);
 }
 // A relay rack against a wall at y=0, facing +Y, a few of its lamps still lit.
 void Relays(FVector P,float Yaw){
  FTurn T(*this,P,Yaw);Solid(FVector(0,26,106),FVector(80,48,212),0,TEXT("Metal"));Model(TEXT("relay_rack"),FVector(0,26,0),0,1,Worn());FOwn Own(*this,FVector::ZeroVector);
  for(int k=0;k<5;k++)Tube(TDark,FVector(-24+k*12,22,208),FVector(-24+k*12,14,296),2,2,5,k%2?FColor(28,28,28):FColor(80,34,26),false);
 }

 // ---- tunnels --------------------------------------------------------------------------------
 void Bores(){
  const FTownRect Junction{JunctionW,-1000,TunnelE,NorthEdge};FSkin S;S.Out=TConcrete;S.To=Wall;S.Age=.8f;
  // Doors and mouths: where a wall is left out.
  Mouths={{East-5,-1000,East+30,-300},{East-5,IsleN,East+30,NorthEdge},Junction,{4500,-3250,5000,-2600},{4050,-300,4500,-270},{3472,720,3648,IsleN}};
  Burrow({{East+30,-1000,JunctionW,-300},{East+30,IsleN,JunctionW,NorthEdge},{4500,-2600,5000,-1000}},Bed,Bore,S,TBallast,FColor(114,107,98));
  Mouths={{East+30,-1000,JunctionW,-300},{East+30,IsleN,JunctionW,NorthEdge},{4500,-2600,5000,-1000},{4570,212,4600,388},{4570,-138,4600,38},{TunnelE-5,LineY-210,TunnelE+40,LineY+210}};
  Burrow({{JunctionW,-1000,TunnelE,NorthEdge}},Bed,Cave,S,TBallast,FColor(110,103,94));Burn(6); // one stretch of wall less than before the night line was dug out
  // The loop is older: brick, with chambers where the gangs once kept their tools.
  FSkin O;O.Out=TBrick;O.To=OldBrick;O.Age=.8f;Mouths={{VaultE-40,-3250,VaultE,-2600},{4500,-2600,5000,-1000}};
  Burrow({{VaultE,-3250,5000,-2600},{1700,-2600,2100,-2280},{3150,-2600,3560,-2250},{2350,-3560,2800,-3250}},Bed,Bore,O,TBallast,FColor(108,99,87));
  FSkin W=S;W.To=FColor(104,102,96);Mouths={{-3330,IsleN,-3295,NorthEdge},{-4088,750,-3912,780},{-4388,NorthEdge,-4212,1630}};
  Burrow({{TailW,780,-3330,NorthEdge},{-5480,1600,-5060,1960}},Bed,Bore,W,TBallast,FColor(104,99,90));Mouths.Reset();
  for(const FTownRect& A:{FTownRect{East,-1030,JunctionW,-270},FTownRect{East,720,JunctionW,1630},FTownRect{VaultE,-3590,5030,-2220},FTownRect{4470,-2220,5030,-1000},FTownRect{TailW,750,-3300,1990}})Roof(A,Bed+Bore+20);Roof({JunctionW,-1030,TunnelE+30,1630},Bed+Cave+20);
  Box(TConcrete,FVector(4492.4f,-2592.9f,Bed+Bore*.5f),FVector(16.8f,15.8f,Bore),Mix(Wall,.9f),300,FRotator::ZeroRotator,16); // the corner where brick and concrete meet
  // The step in the ceiling where a tunnel opens into the junction.
  for(const FTownRect& A:{FTownRect{4570,-1000,4600,-300},FTownRect{4570,IsleN,4600,NorthEdge}})Block(TConcrete,A,Bed+Bore,Bed+Cave,Mix(Wall,.85f),.8f);Block(TConcrete,{4600,-1030,5000,-1000},Bed+Bore,Bed+Cave,Mix(Wall,.85f));
  for(const FVector2D& P:{FVector2D(-650,700),FVector2D(1175,850)}){FTurn T(*this,FVector(4602,P.X,Bed+Bore),90);Box(TConcrete,FVector(0,-10,16),FVector(P.Y,26,34),FColor(134,128,116),300);Grime(GStreak,40,70,300,130,Lime,2);Grime(GSoot,-60,80,420,120,FColor(20,18,16),2.4f);}
 }
 void Lines(){
  Track({{East+30,TrackA},{5560,TrackA}},1);Track({{East+30,LineY},{TunnelE,LineY}},-1,.02f);Track({{East+30,TrackC},{5560,TrackC}},1);
  Track({{4620,LineY+10},{4760,LineY+60},{5180,TrackC-60},{5330,TrackC-8}},0,.3f);Track({{TailW+30,TrackB},{West-30,TrackB}},-1);Track({{TailW+30,TrackC},{West-30,TrackC}},1);
  TArray<FVector2D> L;L.Add({VaultE,-2925});Bend(L,{4100,-2275},650,-90,0);Bend(L,{5330,-1163},580,180,97);L.Add({5540,TrackA-50});Track(L,0,.22f);
 }
 void EastTunnels(){
  // Tunnel A: the staff bench runs out, then the bed takes the whole width around the derailed car.
  Stage({East+30,-1000,3900,-676},Dry);Box(TConcrete,FVector(3615,-679,-2),FVector(570,12,8),FColor(150,144,130));Quad(TPlaster,FVector(East+30,-704,.8f),FVector(3900,-704,.8f),FVector(3900,-684,.8f),FVector(East+30,-684,.8f),Mix(Tactile,.8f));TrackSteps(FVector(3900+RunOf(-Bed),-838,0),180,320);
  Lining(FVector(3615,-1000,0),180,570,Bed+Bore);Lining(FVector(4200,-1000,Bed),180,590,Bore);Lining(FVector(3680,-300,Bed),0,690,Bore);
  Ribs({East+30,-1000,JunctionW,-300},Bed+Bore,310,false);
  {FTurn W(*this,FVector(3470,-1000,0),180);Bulkhead(FVector(0,0,206),LWarm,2700,1);Words(FVector(-100,-2,254),TEXT("TUNNEL A"),40,Mix(White,.8f));Words(FVector(-100,-2,227),TEXT("STAFF ONLY"),14,FColor(170,52,36));Board(FVector(120,-1,150),TEXT("DANGER  LIVE RAIL"),14,FColor(20,18,16),Mustard,TMetal);}
  {FTurn W(*this,FVector(4330,-1000,Bed),180);Bulkhead(FVector(0,0,230),LRed,2600,2,1000);Grime(GArt+ARun,130,150,200,120,FColor(176,40,26),2);}
  Signal(FVector(4084,-982,Bed),-90,0);Skeleton(FVector(3420,-880,1),40);Model(TEXT("suitcase"),FVector(3500,-930,0),20,1,Worn());Model(TEXT("suitcase_b"),FVector(3560,-900,12),70,1,Worn(),FRotator(0,0,82));Stain(GDrag,FVector(3640,-800,1),110,420,90,Gore);
  Prop(TEXT("trolley"),FVector(3830,-935,0),8,1,Worn());Strew({3340,-990,3890,-700},.8f,10,{LPaper,LCans,LRubble,LShard});Strew({3920,-990,4580,-700},Bed+.8f,14,{LRubble,LSplinter,LShard,LBone});
  // Tunnel B: two tracks, with stretches of wall between them to come round.
  Pier(3560,3860,MidWall,Bore,true);Pier(4120,4420,MidWall,Bore,false);Pillar(3990,MidWall,Bore);Ribs({East+30,MidWall-20.,JunctionW,NorthEdge},Bed+Bore,310,false);
  for(float X=3420;X<4560;X+=310)Box(TRust,FVector(X,(IsleN+MidWall-20)*.5f,Bed+Bore-2),FVector(34,MidWall-20-IsleN,4),FColor(82,62,50),240); // flat straps: a train needs the height
  Lining(FVector(4125,IsleN,Bed),180,930,Bore);Lining(FVector(3400,IsleN,Bed),180,130,Bore);Lining(FVector(3965,NorthEdge,Bed),0,1250,Bore);
  Rungs(FVector(3560,IsleN+3,0),180);Scramble(3525,IsleN,-1);BurnFlight(); // the relay room door, over the track
  {FTurn W(*this,FVector(3700,NorthEdge,Bed),0);Bulkhead(FVector(-220,0,240),LCold,2700,3);Words(FVector(0,-2,376),TEXT("TUNNEL B"),42,Mix(White,.8f));Grime(GArt+AArrow,60,190,130,80,FColor(190,150,60),2);}
  {FTurn W(*this,FVector(4350,NorthEdge,Bed),0);Bulkhead(FVector(0,0,240),LRed,2600,0,1000);}{FTurn W(*this,FVector(4200,IsleN,Bed),180);Bulkhead(FVector(0,0,240),LDead);Grime(GArt+ATally,-130,150,240,120,FColor(200,196,180),2);}
  Signal(FVector(4438,1160,Bed),-90,0);Signal(FVector(4438,1208,Bed),-90,1,false);Stack(FVector(3960,1420,Bed),6);Strew({3340,760,4590,1590},Bed+.8f,34,{LRubble,LPaper,LCans,LSplinter,LBone,LRubble});Shroud(FVector(4240,1520,Bed),86);Shroud(FVector(4330,1515,Bed),94);
  for(const FVector& P:{FVector(3450,-850,1),FVector(4250,-880,Bed),FVector(4000,1420,Bed),FVector(4300,900,Bed)})Check(P);
 }
 // Where the night line leaves. Somebody dug it out of the fall, bricked a new face round the hole and hung lamps in it.
 // The hole is 420 wide and 450 high; what lies behind TunnelE the train draws itself.
 void Portal(){
  const float X0=5284,X1=TunnelE,Z=Bed,A=LineY-210,B=LineY+210,Top=Z+Bore,L=X1+40-X0;const FColor Face(134,100,84),Stone(142,136,122);
  // The face with the fall banked against both ends of it, and the lined throat behind.
  const auto Mass=[&](double Y0,double Y1,double Z0,double Z1){const FVector C(X0+L*.5,(Y0+Y1)*.5,(Z0+Z1)*.5),S(L,Y1-Y0,Z1-Z0);Solid(C,S,0,TEXT("Stone"));Box(TBrick,C,S,Face,300,FRotator::ZeroRotator,2|8|4);};
  Mass(560,A,Z,Z+Cave);Mass(B,1410,Z,Z+Cave);Mass(A,B,Top,Z+Cave);
  if(Blind)return;FOwn Own(*this,FVector(X0,LineY,Z));
  for(int s:{-1,1}){FTurn W(*this,FVector((X0+X1)*.5f,LineY+s*210,Z),s<0?180:0);const float H=(X1-X0)*.5f;Quad(TConcrete,FVector(-H,0,0),FVector(H,0,0),FVector(H,0,Bore),FVector(-H,0,Bore),Mix(Wall,.8f),240);
   Grime(GMold,0,46,H*2,110,FColor(24,26,20),1);Grime(GStreak,-40,Bore-120,190,240,Mix(Lime,.5f),1.3f);Grime(GSoot,60,Bore-90,260,190,FColor(14,13,12),1.6f);
   for(float X:{-110.f,20.f,140.f})Box(TRust,FVector(X,-3,Bore*.5f),FVector(26,6,Bore),FColor(82,62,50),200);
   for(int k=0;k<3;k++)Tube(TDark,FVector(-H,-7,Bore-96-k*13),FVector(H,-7,Bore-96-k*13),2.3f,2.3f,6,k==1?FColor(60,34,28):FColor(24,24,24),false);}
  Quad(TConcrete,FVector(X0,A,Top-.2f),FVector(X0,B,Top-.2f),FVector(X1,B,Top-.2f),FVector(X1,A,Top-.2f),Mix(Wall,.55f),240);
  FTurn W(*this,FVector(X0,LineY,Z),-90);
  // Dressed stone round the hole, long and short, and a flat arch with its key.
  for(int e:{-1,1})for(int k=0;k<10;k++){const float D=k%2?64.f:44.f;Box(TConcrete,FVector(e*(210.8f+D*.5f),-5,k*45+22.5f),FVector(D,14,43.6f),Shade(Stone,.72f,1.02f),160,FRotator::ZeroRotator,8);if(k<4)for(int q=0;q<2;q++)Quad(TPlaster,FVector(e*(210+D*.5f)-D*.5f,-12.4f,k*45+q*22.5f),FVector(e*(210+D*.5f)+D*.5f,-12.4f,k*45+q*22.5f),FVector(e*(210+D*.5f)+D*.5f,-12.4f,k*45+q*22.5f+22),FVector(e*(210+D*.5f)-D*.5f,-12.4f,k*45+q*22.5f+22),q?Mix(Mustard,.62f):FColor(26,25,23),90);}
  for(int k=-5;k<=5;k++)Box(TConcrete,FVector(k*46,k?-6:-9,Bore+32),FVector(44.6f,k?16:24,k?62:82),Shade(Stone,.72f,1.02f),160,FRotator(k*-2.2f,0,0),8);
  Box(TConcrete,FVector(0,-10,Bore+86),FVector(850,26,16),Mix(Stone,.8f),200,FRotator::ZeroRotator,8);
  Board(FVector(0,-13,Bore+118),TEXT("NIGHT LINE   ALL TRAINS SOUND HORN"),20,FColor(228,220,196),FColor(24,34,58),TMetal);
  for(int e:{-1,1}){Grime(GStreak,e*300,330,170,330,Mix(Streak,1.3f),1.4f);Grime(GSoot,e*150,Bore+60,300,190,FColor(14,13,12),17);Grime(GMold,e*320,50,200,120,Mould,1.6f);
   // Timbers that held the roof while they worked, left standing against the brick.
   for(int k=0;k<2;k++)Box(TWood,FVector(e*(296+k*66),-11,Bore*.5f+10+k*40),FVector(21,20,Bore+20+k*80),Shade(FColor(112,88,64),.7f),180,FRotator(e*(k?2.f:-1.f),0,0));Box(TWood,FVector(e*330,-28,236),FVector(150,14,24),Shade(FColor(104,82,60),.7f),180,FRotator(e*4.f,0,0));Box(TWood,FVector(e*330,-28,402),FVector(140,14,24),Shade(FColor(104,82,60),.7f),180,FRotator(e*-3.f,0,0));
   for(int k=0;k<9;k++){const float X=e*R.FRandRange(262,440),S=R.FRandRange(26,64);Box(k%3?TConcrete:TBrick,FVector(X,-R.FRandRange(18,54),S*.3f),FVector(S*1.4f,S,S*.8f),Shade(FColor(124,114,100),.65f),200,FRotator(R.FRandRange(-24,24),R.FRandRange(0,180),R.FRandRange(-24,24)));}
   Tube(TMetal,FVector(e*236,-14,300),FVector(e*236,-34,300),3,3,6,Iron);Tube(TGlow,FVector(e*236,-34,300),FVector(e*236,-40,300),10,9,16,e<0?FColor(255,34,22):FColor(255,176,70));Tube(TRust,FVector(e*236,-30,300),FVector(e*236,-33,300),15,15,16,FColor(30,30,28));}
  Light(FVector(236,-70,300),FColor(255,170,80),1500,4600,1.5f,0);Light(FVector(-236,-70,300),FColor(255,40,24),1200,3000,1.5f,0);
  Light(FVector(0,190,Bore-70),Tungsten,900,2600,1.f,1);Strew({-420,-260,420,-30},.8f,16,{LRubble,LSplinter,LRubble});Noise(FAtmosphere::Drip,FVector(60,120,4));
 }
 void Crossing(){ // the junction
  const float Z=Bed;for(const FVector2D& P:{FVector2D(5070,-870),FVector2D(5300,-700),FVector2D(5200,-230),FVector2D(4960,250),FVector2D(5270,560),FVector2D(4870,MidWall),FVector2D(5090,1240)})Pillar(P.X,P.Y,Cave);
  Collapse(FVector(TunnelE,-200,Z),-90,1600,Cave);Collapse(FVector(TunnelE,1490,Z),-90,220,Cave);Portal();TrackSteps(FVector(JunctionW+RunOf(-Bed),300,0),180,190);TrackSteps(FVector(JunctionW+RunOf(-Bed),-50,0),180,190);
  Ribs({4600,-1000,5300,NorthEdge},Z+Cave,330,false,true);Lining(FVector(4950,NorthEdge,Z),0,700,Cave);Lining(FVector(5160,-1000,Z),180,300,Cave);Lining(FVector(4600,560,Z),90,330,Cave);
  // A signal bridge over both tracks of tunnel B: every head has been red since the last night.
  {const float X=4700,H=500;for(float Y:{764.,1560.}){Tube(TRust,FVector(X,Y,Z),FVector(X,Y,Z+H+40),9,8,8,Iron);Solid(FVector(X,Y,Z+H*.5),FVector(26,26,H),0,TEXT("Metal"));}for(float a:{0.f,44.f})for(int e:{-1,1})Box(TRust,FVector(X+e*22,1175,Z+H+a),FVector(7,816,7),Iron,200);
   for(int k=0;k<11;k++){const float Y=776+k*75;for(int e:{-1,1})Tube(TRust,FVector(X+e*22,Y,Z+H+(k%2?44:0)),FVector(X+e*22,Y+75>1560?1560:Y+75,Z+H+(k%2?0:44)),2.4f,2.4f,5,Iron,false);}
   for(float Y:{LineY,TrackC}){FTurn T(*this,FVector(X-30,Y,Z+H-2),-90);Box(TMetal,FVector(0,0,20),FVector(36,16,96),FColor(30,30,28),160);for(int k=0;k<3;k++){const bool On=k==0;Tube(On?TGlow:TGlass,FVector(0,-8,50-k*29),FVector(0,-12,50-k*29),10,10,12,On?FColor(255,34,22):FColor(26,20,18));}Light(FVector(0,-54,40),FColor(255,38,24),1500,3600,1.7f,0);}}
  Signal(FVector(4982,-1012,Z),-90,0);
  // Daylight has not reached here in years, but a street grate still lets the city glow through.
  {const FVector P(5130,-10,Z+Cave);Box(TDark,P-FVector(0,0,3),FVector(250,190,6),FColor(8,9,11),200);for(int k=0;k<12;k++)Box(TRust,P+FVector(-116+k*21,0,-8),FVector(5,186,9),Iron,120);for(int e:{-1,1}){Box(TConcrete,P+FVector(0,e*102,-12),FVector(270,18,24),Dry);Box(TConcrete,P+FVector(e*132,0,-12),FVector(18,222,24),Dry);}
   if(!Blind&&!Baking()){auto L=Part<USpotLightComponent>(Root,At(P-FVector(0,0,16)));L->SetRelativeRotation(FRotator(-84,30,0));L->SetLightColor(FLinearColor(.50f,.68f,1));L->SetIntensity(26000);L->SetAttenuationRadius(1100);L->SetInnerConeAngle(9);L->SetOuterConeAngle(21);L->SetVolumetricScatteringIntensity(3.2f);L->SetCastShadows(false);L->MaxDrawDistance=6000;L->MarkRenderStateDirty();}
   Stain(GPuddle,FVector(5140,0,Z),340,280,20,FColor(18,20,20));Noise(FAtmosphere::Drip,FVector(5130,0,Z+3));Strew({5000,-120,5260,120},Z+.8f,14,{LLeaf,LPaper,LCans,LLeaf});}
  Stack(FVector(5080,640,Z),82);Strew({4620,-980,5280,1580},Z+.8f,60,{LRubble,LRubble,LSplinter,LPaper,LBone,LCans});
  {FTurn W(*this,FVector(4600,560,Z),90);Bulkhead(FVector(0,0,330),LRed,3000,2,1200);{FOwn Own(*this,FVector::ZeroVector);Board(FVector(0,-15,262),TEXT("HARROW JUNCTION"),24,Mix(White,.8f),Mix(Green,.8f),TMetal);}Grime(GArt+AGod,0,180,190,110,FColor(176,40,26),2);}
  {FTurn W(*this,FVector(5000,NorthEdge,Z),0);Bulkhead(FVector(0,0,330),LWarm,3000,1,1200);Pour(FVector(180,-8,300),70,300);}
  {FTurn T(*this,FVector(4960,1330,Z),0);Drop(LBone,FVector(0,0,.6));Prop(TEXT("floodlight"),FVector(60,0,0),200,1,Worn());}Noise(FAtmosphere::Creak,FVector(4900,300,300));
  for(const FVector& P:{FVector(4800,460,Z),FVector(5150,1420,Z),FVector(5150,-560,Z)})Check(P);
 }
 void Loop(){
  const float Z=Bed;Ribs({VaultE+30,-3250,4480,-2600},Z+Bore,430,true);Ribs({4500,-2560,5000,-1010},Z+Bore,430,true,true);
  Lining(FVector(1575,-3250,Z),180,1550,Bore,true);Lining(FVector(3900,-3250,Z),180,2180,Bore,true);Lining(FVector(1250,-2600,Z),0,880,Bore,true);Lining(FVector(2625,-2600,Z),0,1040,Bore,true);Lining(FVector(4030,-2600,Z),0,920,Bore,true);Lining(FVector(5000,-2100,Z),-90,2180,Bore,true);Lining(FVector(4500,-1800,Z),90,1580,Bore,true);
  // Fallen linings narrow the way in two places without closing it. Tall, so they hide what waits behind.
  for(const FVector& P:{FVector(2020,-2720,14),FVector(3720,-3130,-10),FVector(4890,-1650,80)}){FTurn T(*this,FVector(P.X,P.Y,Z),P.Z);Solid(FVector(0,0,130),FVector(300,150,260),0,TEXT("Stone"));if(!Blind){FOwn Own(*this,FVector::ZeroVector);const float Seed=R.FRandRange(0,300);Drape(TConcrete,28,14,[&](int i,int j){const double A=i*2*PI/28,V=double(j)/14,N=FMath::PerlinNoise2D(FVector2D(FMath::Cos(A)*2.6+Seed,FMath::Sin(A)*2.6+V*3.4)),K=(1-V*V*.62)*(1+.42*N);return FVector(FMath::Cos(A)*176*K+V*34,FMath::Sin(A)*98*K,-8+V*(256+N*50));},FColor(88,80,70),200);
    // Masonry that came down in lumps, the big ones low, loose brick over everything.
    for(int k=0;k<34;k++){const bool Big=k<14;const float A=k*2.4f+R.FRandRange(-.3f,.3f),V=Big?R.FRandRange(0,.62f):R.FRand(),K=(1-V*V*.6f)*R.FRandRange(.86f,1.04f);const FVector S=Big?FVector(R.FRandRange(84,150),R.FRandRange(40,62),R.FRandRange(50,92)):FVector(R.FRandRange(26,60),R.FRandRange(20,40),R.FRandRange(14,34));
     Box(k%4==3?TConcrete:TBrick,FVector(FMath::Cos(A)*158*K,FMath::Sin(A)*84*K,V*236+10),S,Shade(k%4==3?FColor(128,120,108):FColor(132,98,80),.7f),220,FRotator(R.FRandRange(-40,40),FMath::RadiansToDegrees(A)+90+R.FRandRange(-30,30),R.FRandRange(-34,34)));}
    for(int k=0;k<70;k++){const float A=R.FRandRange(0,2*PI),V=FMath::Square(R.FRand()),K=1.02f-V*V*.55f+(V<.1f?R.FRandRange(0,.3f):0);Box(TBrick,FVector(FMath::Cos(A)*172*K,FMath::Sin(A)*96*K,V*240+4),FVector(22,10.5f,7),Shade(FColor(140,92,72),.6f),60,FRotator(R.FRandRange(-40,40),R.FRandRange(0,180),R.FRandRange(-40,40)));}
    Strew({-260,-190,260,190},.8f,16,{LRubble});Stain(GDirt,FVector(0,0,1),520,380,0,Mix(OldBrick,.5f));}}
  {FTurn W(*this,FVector(1250,-2600,Z),0);Words(FVector(330,-2,190),TEXT("CITY LOOP"),34,Mix(Buff,.8f));Words(FVector(330,-2,155),TEXT("1904"),22,Mix(Buff,.7f));Bulkhead(FVector(230,0,250),LWarm,2700,1);}
  {FTurn W(*this,FVector(2580,-2600,Z),0);Bulkhead(FVector(0,0,250),LRed,2700,0,1100);}{FTurn W(*this,FVector(4300,-2600,Z),0);Bulkhead(FVector(0,0,250),LWarm,2500,2);Grime(GArt+ANoExit,-140,170,200,130,FColor(170,40,26),2);}
  {FTurn W(*this,FVector(5000,-1300,Z),-90);Bulkhead(FVector(0,0,250),LRed,2700,2,1100);}{FTurn W(*this,FVector(3300,-3250,Z),180);Bulkhead(FVector(0,0,250),LDead);Grime(GArt+AHands,150,150,240,150,Gore,2);}
  Signal(FVector(4220,-2640,Z),-90,0);
  // The gang's old chambers: someone hid in one, someone else kept candles in the next.
  {FTurn T(*this,FVector(1900,-2280,Z),0);Dress({-198,-300,198,0},RCamp,{{-198,-330,198,-190}},4);Model(TEXT("candlestick"),FVector(60,-90,0),0,1);Model(TEXT("candlestick"),FVector(78,-76,0),0,.8f);Light(FVector(40,-120,70),FColor(255,150,70),560,1500,.8f,4);{FTurn W(*this,FVector(0,0,0),0);Grime(GArt+AMissing,-90,150,110,120,FColor(200,190,170),1);Words(FVector(60,-2,170),TEXT("STAY WHERE THERE IS LIGHT"),14,FColor(200,190,160));}Cache(FVector(-20,-130,0),2);}
  {FTurn T(*this,FVector(3355,-2250,Z),0);Dress({-203,-330,203,0},RStore,{{-203,-350,203,-200}},4);Skeleton(FVector(90,-150,1),120);}
  {FTurn T(*this,FVector(2575,-3560,Z),180);Dress({-223,-300,223,0},RWorks,{{-223,-330,223,-190}},4);}Burn(1);Stack(FVector(3050,-2700,Z),4);
  Strew({820,-3240,4990,-2610},Z+.8f,70,{LRubble,LRubble,LBone,LSplinter,LCans,LPaper});Strew({4510,-2590,4990,-1010},Z+.8f,26,{LRubble,LRubble,LBone,LSplinter});
  for(const FVector& P:{FVector(1100,-2700,Z),FVector(2550,-2800,Z),FVector(3900,-2750,Z),FVector(4640,-1900,Z),FVector(1900,-2500,Z),FVector(3355,-2480,Z),FVector(2575,-3400,Z)})Check(P);
 }
 void Tail(){ // west: two tracks into fallen ground, and the work train that could still leave
  const float Z=Bed;Collapse(FVector(TailW,1175,Z),90,850,Bore);Ribs({-5330,780,-3330,NorthEdge},Z+Bore,330,false);
  Lining(FVector(-3620,780,Z),180,560,Bore);Lining(FVector(-4700,780,Z),180,1190,Bore);Lining(FVector(-3770,NorthEdge,Z),0,860,Bore);Lining(FVector(-4720,NorthEdge,Z),0,640,Bore);
  Pier(-3900,-3560,MidWall,Bore,true);Pillar(-4160,MidWall,Bore);Pier(-4700,-4360,MidWall,Bore,false);
  Rungs(FVector(-4300,NorthEdge-3,0),0);Scramble(-4325,NorthEdge,1);BurnFlight();Doorway(FVector(-4300,1615,0),0,30,Bed,Bed+Bore,TEXT("PUMP ROOM"));
  {const float Z1=Bed+Bore,Mid=(226+Z1)*.5f;Box(TConcrete,FVector(-4000,766,Mid),FVector(180,30,Z1-226),Mix(Wall,.9f));Solid(FVector(-4000,765.5f,Mid),FVector(180,31,Z1-226),0,Ring(TConcrete));} // over the ticket hall's staff door
  // The work train: a flat motor trolley with its lamps still burning. This is the way out.
  {FTurn T(*this,FVector(-4960,TrackC,Z),0);Deck(FVector(0,0,31),FVector(308,170,62),TEXT("Metal"));Solid(FVector(-95,0,92),FVector(90,70,60),0,TEXT("Metal"));Solid(FVector(-36,0,96),FVector(46,122,68),0,TEXT("Metal"));
   Model(TEXT("track_trolley"),FVector(0,0,14),0,1,Worn());for(int e:{-1,1}){Deck(FVector(60,e*112,16),FVector(180,52,32),TEXT("Wood"));for(int k=0;k<2;k++)Box(TWood,FVector(60,e*(99+k*25),16),FVector(178,23,32),Shade(Sleeper,.8f),180);}
   for(int e:{-1,1})Tube(TGlow,FVector(-158,e*62,52),FVector(-160,e*62,52),4.6f,4,10,FColor(255,40,26));Tube(TGlow,FVector(156,0,134),FVector(158,0,134),10,9,18,FColor(255,226,170));
   Light(FVector(230,0,96),FColor(255,220,160),1500,6200,1.2f,0);Light(FVector(-230,0,80),FColor(255,60,36),700,2200,1,0);Light(FVector(40,-150,190),FColor(255,190,100),800,2800,.7f,1);
   Noise(FAtmosphere::Buzz,FVector(120,0,100));}
  Field->Exit=FVector(-4760,TrackC-70,Z+90);Field->ExitName=TEXT("The work train");Field->ExitTask=TEXT("The points are set: reach the work train in the west tunnel");
  Signal(FVector(-4500,1215,Z),90,0);Signal(FVector(-5250,1175,Z),90,1);
  {FTurn W(*this,FVector(-3520,NorthEdge,Z),0);Bulkhead(FVector(0,0,240),LCold,2700,2);Words(FVector(35,-2,376),TEXT("WEST TAIL TRACKS"),27,Mix(White,.8f));}{FTurn W(*this,FVector(-4950,780,Z),180);Bulkhead(FVector(0,0,240),LRed,2700,2,1100);Grime(GArt+AStayLit,170,170,220,130,FColor(214,180,90),2);}
  Dress({-5470,1610,-5070,1950},RCamp,{{-5480,1590,-5060,1800}},0);{FTurn T(*this,FVector(-5270,1960,Z),0);Dress({-208,-340,208,0},RCamp,{{-208,-360,208,-190}},4);Light(FVector(0,-150,120),FColor(255,150,70),620,1500,.7f,4);}
  Stack(FVector(-3700,980,Z),-4);Prop(TEXT("sleeper_pile"),FVector(-5000,842,Z),2,1,Worn(),TEXT("Wood"));Prop(TEXT("handtruck"),FVector(-4560,845,Z),40,1,Worn());Strew({-5250,790,-3340,1590},Z+.8f,46,{LRubble,LRubble,LSplinter,LCans,LPaper,LBone});for(int k=0;k<4;k++)Stain(GPuddle,FVector(-3600-k*430,860+k%2*600,Z),340,190,k*31,FColor(18,20,18));
  for(const FVector& P:{FVector(-3500,1300,Z),FVector(-4760,1300,Z),FVector(-4550,900,Z),FVector(-5270,1720,Z)})Check(P);
 }

 // ---- rooms ----------------------------------------------------------------------------------
 // Glazed tile to shoulder height with a coloured course on top. P is the middle of the wall; it faces -Y after the turn.
 void Dado(FVector P,float Yaw,float L,FColor Trim_,float Sink=0){ // Sink: puts the marks under the floor where a wall is open, without a change to the dice
  FTurn T(*this,P,Yaw);Quad(TSubway,FVector(-L*.5f,-1,0),FVector(L*.5f,-1,0),FVector(L*.5f,-1,138),FVector(-L*.5f,-1,138),Mix(White,.86f));Box(TSubway,FVector(0,-1.6f,143),FVector(L,4,10),Trim_,200,FRotator::ZeroRotator,8);
  FOwn Own(*this,FVector::ZeroVector);Grime(GMold,0,30,L,70,FColor(30,32,24),1.6f);if(L>120){Grime(GStreak,R.FRandRange(-.3f,.3f)*L,200+Sink,130,170,R.FRand()<.5f?Streak:Rusty,1.4f);if(R.FRand()<.6f)Grime(GPeel,R.FRandRange(-.3f,.3f)*L,215+Sink,150,120,Mix(Dry,.6f),1.2f);if(R.FRand()<.4f)Grime(GCrack,R.FRandRange(-.3f,.3f)*L,90+Sink,130,150,Grout,1.9f);}
 }
 void Service(){ // between the tunnels: a corridor with the crew room, signal cabin, relays and batteries off it
  FSkin S;S.Out=TPlaster;S.To=FColor(150,156,140);S.Age=.7f;
  Mouths={{East-5,212,East+30,388},{4050,-300,4500,-270},{4600,212,4640,388},{4600,-138,4640,38},{3472,750,3648,790}}; // the last three: the far side of each way out, or a wall closes it
  Burrow({{3330,200,4570,400},{3330,-270,3960,176},{3984,-270,4570,176},{3330,424,4180,720},{4204,424,4570,720},{3560,176,3736,200},{4180,176,4356,200},{3700,400,3876,424},{4300,400,4476,424},{4570,212,4600,388},{4570,-138,4600,38},{3472,720,3648,750}},0,300,S,TConcrete,FColor(104,100,92));Mouths.Reset();for(int i=0;i<18;i++)R.FRand();Roof({3300,-300,4600,750},320); // the dice those three walls used to take, so nothing after them moves
  Doorway(FVector(3648,188,0),0,24,0,300,TEXT("CREW ROOM"));Doorway(FVector(4268,188,0),0,24,0,300,TEXT("SIGNAL CABIN"),FColor(205,200,182),Oxblood);Doorway(FVector(3788,412,0),180,24,0,300,TEXT("RELAY ROOM"));Doorway(FVector(4388,412,0),180,24,0,300,TEXT("BATTERIES"),FColor(24,22,18),Mustard);
  Doorway(FVector(4585,300,0),90,30,Bed,Bed+Cave,TEXT("JUNCTION"));Doorway(FVector(4585,-50,0),90,30,Bed,Bed+Cave,TEXT("SIGNAL CABIN"));Doorway(FVector(3560,735,0),0,30,Bed,Bed+Bore,TEXT("TUNNEL B"));
  // The walls of those three ways out end flush with the tunnels: a thin facing over each end, so that no two faces share a plane.
  for(float Y:{-145.f,45.f,205.f,395.f})Quad(TConcrete,FVector(4600.8f,Y-8,0),FVector(4600.8f,Y+8,0),FVector(4600.8f,Y+8,300),FVector(4600.8f,Y-8,300),Wall,300);for(float X:{3465.f,3655.f})Quad(TConcrete,FVector(X+8,750.8f,0),FVector(X-8,750.8f,0),FVector(X-8,750.8f,300),FVector(X+8,750.8f,300),Wall,300);
  // Corridor
  Dado(FVector(3445,400,0),0,226,Green);Dado(FVector(4088,400,0),0,420,Green);Dado(FVector(3445,200,0),180,226,Green);Dado(FVector(3958,200,0),180,440,Green);Dado(FVector(4463,200,0),180,210,Green);
  for(int k=0;k<3;k++)Tube(k==1?TRust:TMetal,FVector(3330,226+k*17,282-k%2*7),FVector(4570,226+k*17,282-k%2*7),k==1?8:4,k==1?8:4,7,k==1?FColor(116,60,46):FColor(104,106,100),false);
  for(float X:{3480.f,4120.f}){const bool On=X>4000;Box(TMetal,FVector(X,320,290),FVector(126,18,10),FColor(120,122,116),160);Box(On?TGlow:TGlass,FVector(X,320,284),FVector(118,8,4),On?Cool:FColor(40,44,44),160);if(On){Light(FVector(X,310,240),Cool,900,2700,.4f,2);Noise(FAtmosphere::Buzz,FVector(X,320,280));}}
  Stain(GDrag,FVector(3980,300,0),110,520,88,Gore);Strew({3340,215,4560,385},.8f,16,{LPaper,LPaper,LCans,LRubble,LShard});Shroud(FVector(4440,240,0),90);{FTurn W(*this,FVector(4090,400,0),0);Words(FVector(-80,-2,205),TEXT("WALK  DO NOT RUN"),18,FColor(130,36,28));Grime(GArt+AArrow,100,205,110,64,FColor(176,44,26),1.6f);Model(TEXT("extinguisher"),FVector(190,-18,86),0,1,FColor(200,40,30));}
  // Crew room: bunks, lockers, a table where the last hand of cards still lies.
  Dado(FVector(3445,176,0),0,226,Oxblood);Dado(FVector(3848,176,0),0,222,Oxblood);Dado(FVector(3645,-270,0),180,630,Oxblood);Dado(FVector(3330,-47,0),90,446,Oxblood);Dado(FVector(3960,-47,0),-90,446,Oxblood);
  {FTurn T(*this,FVector(3645,-47,0),0);Dress({-313,-221,313,221},RBunk,{{-90,60,100,224},{-120,-110,60,60}},7);{FTurn Q(*this,FVector(27,-103,0),90);Model(TEXT("table"),FVector::ZeroVector,0,1.1f,Worn());Solid(FVector(0,0,44),FVector(116,74,88),0,TEXT("Wood"));for(int k=0;k<7;k++)Box(TPlaster,FVector(-30+k*9,k%3*9-8,88.6f),FVector(6,9,.4f),FColor(200,190,170),60,FRotator(0,k*37,0));Model(TEXT("cans"),FVector(34,10,88),30);Model(TEXT("chair"),FVector(0,64,0),10,.95f,Worn());}
   Light(FVector(37,-93,190),Tungsten,800,2600,.4f,1);Swing(FVector(27,-103,300),0,2.4f,1,[&](){Tube(TDark,FVector::ZeroVector,FVector(0,0,-70),.9f,.9f,4,FColor(20,20,20),false);Tube(TMetal,FVector(0,0,-84),FVector(0,0,-68),20,5,9,FColor(66,72,62));Tube(TGlow,FVector(0,0,-92),FVector(0,0,-82),4,6,7,Tungsten);});
   {FTurn W(*this,FVector(0,-223,0),180);Board(FVector(150,-1,196),TEXT("DAYS SINCE LAST ACCIDENT"),14,FColor(214,206,184),Green,TMetal,TEXT("0"));Grime(GArt+ASymbol,-120,200,90,90,FColor(168,60,20),1.7f);}}
  // Relay room: racks of it, half of them still clicking.
  Dado(FVector(3515,424,0),180,370,Navy);Dado(FVector(4028,424,0),180,304,Navy);Dado(FVector(3400,720,0),0,140,Navy);Dado(FVector(3914,720,0),0,532,Navy);Dado(FVector(3330,572,0),90,296,Navy);
  for(int k=0;k<5;k++)Relays(FVector(3752+k*88,720,0),180);for(int k=0;k<3;k++)Relays(FVector(3946+k*88,424,0),0);Relays(FVector(3330,486,0),-90);Relays(FVector(3330,574,0),-90);
  Light(FVector(3960,572,170),FColor(255,120,50),700,1900,.6f,3);Light(FVector(3460,570,210),FColor(176,214,232),700,2100,.4f,2);Noise(FAtmosphere::Buzz,FVector(3900,640,120));Strew({3400,500,4170,640},.8f,10,{LPaper,LShard,LPaper});Cache(FVector(4130,572,0),0,1);Stain(GSoot,FVector(4060,600,0),220,180,0,FColor(14,12,10));
  // Battery room: jars on shelves, acid on the floor.
  {FTurn T(*this,FVector(4387,720,0),0);for(int r=0;r<3;r++){Box(TWood,FVector(0,-30,26+r*52),FVector(340,50,5),FColor(96,78,58),160);for(int k=0;k<11;k++)if((k*7+r*3)%5){Box(TGlass,FVector(-150+k*30,-30,46+r*52),FVector(22,32,34),FColor(48,62,52),90);Box(TMetal,FVector(-150+k*30,-30,65+r*52),FVector(18,8,5),FColor(120,84,58),90);}}for(int e:{-1,1})Box(TWood,FVector(e*168,-30,80),FVector(6,50,160),FColor(84,68,52),160);Solid(FVector(0,-30,85),FVector(346,54,170),0,TEXT("Wood"));Stain(GPuddle,FVector(-40,-130,0),240,140,0,FColor(40,52,24));Bulkhead(FVector(0,0,232),LRed,2000,2,600);}
  // Signal cabin: a frame of levers under the long window, the junction laid out in lamps behind.
  Dado(FVector(4082,176,0),0,196,Oxblood);Dado(FVector(4463,176,0),0,214,Oxblood);Dado(FVector(3984,-47,0),90,446,Oxblood);Dado(FVector(4570,-204,0),-90,132,Oxblood);Dado(FVector(4570,107,0),-90,138,Oxblood);
  for(const FVector2D& V:{FVector2D(Bed,96),FVector2D(212,Bed+Bore)})Block(TConcrete,{4050,-301,4500,-269},V.X,V.Y,FColor(118,114,104));Solid(FVector(4275,-285,154),FVector(450,12,116),0,TEXT("Glass"));
  for(int k=0;k<=6;k++)Box(TMetal,FVector(4050+k*75,-285,154),FVector(6,12,116),Post,120);for(float Z:{99.f,209.f})Box(TMetal,FVector(4275,-285,Z),FVector(450,16,7),Post,160);for(int k=0;k<6;k++)if(k!=2&&k!=4)Box(TGlass,FVector(4087.5f+k*75,-285,154),FVector(69,2,106),FColor(20,26,28),200);
  {FTurn T(*this,FVector(4275,-196,0),0);Solid(FVector(0,-10,55),FVector(430,70,110),0,TEXT("Metal"));Box(TMetal,FVector(0,-10,30),FVector(424,66,60),FColor(52,58,54),160);Box(TMetal,FVector(0,-10,62),FVector(430,72,6),FColor(120,104,70),160);
   for(int k=0;k<14;k++){const float X=-195+k*30,Lean=k==6?28.f:-8.f;const FVector A(X,-10,64),E=A+FVector(0,FMath::Sin(FMath::DegreesToRadians(Lean))*84,FMath::Cos(FMath::DegreesToRadians(Lean))*84);const FColor C=k==6?FColor(210,40,26):k%4==1?FColor(190,150,50):k%4==3?FColor(40,70,130):FColor(34,34,32);Box(TMetal,A,FVector(14,40,3),FColor(80,78,70),90);Tube(TMetal,A,FMath::Lerp(A,E,.72),2.2f,1.8f,7,C,false);Tube(TMetal,FMath::Lerp(A,E,.72),E,1.9f,2.6f,8,FColor(186,184,176));Box(TPlaster,FVector(X,25.6f,46),FVector(14,1,10),FColor(200,190,160),60);}
   Light(FVector(-20,70,150),FColor(255,70,44),620,2300,.8f,1);{FTurn W(*this,FVector(0,26,0),180);Words(FVector(15,-1.4f,24),TEXT("POINTS  WEST TAIL"),10,FColor(220,190,110),0,SLit);}Stain(GArt+AArrow,FVector(-15,86,.5f),70,60,180,FColor(200,150,50));}
  Field->Lever=FVector(4260,-110,90);Field->LeverName=TEXT("The signal cabin");Field->LeverTask=TEXT("Throw the points in the signal cabin for the work train");
  {FTurn W(*this,FVector(3984,-50,0),90);Box(TMetal,FVector(0,-5,206),FVector(330,8,92),FColor(24,30,28),200);for(float Z:{186.f,206.f,226.f})Box(TGlow,FVector(0,-9.6f,Z),FVector(290,1.2f,2.2f),Z>200&&Z<210?FColor(200,150,40):FColor(60,140,110),90);for(int k=0;k<9;k++)Box(TGlow,FVector(-130+k*32,-10,186+(k*7%3)*20),FVector(5,1.4f,5),k%3?FColor(255,50,30):FColor(90,255,130),60);for(int e:{-1,1})Box(TGlow,FVector(e*70,-9.6f,206+e*10),FVector(34,1.2f,2.2f),FColor(60,140,110),90,FRotator(38,0,0));Words(FVector(0,-10,243),TEXT("HARROW JUNCTION"),9,FColor(200,190,150),0,SLit);Light(FVector(0,-60,190),FColor(110,220,170),520,1500,.5f,1);}
  Prop(TEXT("desk_steel"),FVector(4490,125,0),180,.86f,Worn());Model(TEXT("receiver"),FVector(4470,125,68),160,.7f,Worn());Model(TEXT("chair"),FVector(4080,70,20),60,.95f,Worn(),FRotator(0,0,84));Noise(FAtmosphere::Radio,FVector(4480,125,80));Skeleton(FVector(4040,-90,1),200);Strew({4000,-140,4560,160},.8f,12,{LPaper,LPaper,LShard});
  for(const FVector& P:{FVector(4450,300,0),FVector(3700,60,0),FVector(4260,-60,0),FVector(3600,570,0),FVector(4387,520,0)})Check(P);
 }
 // Throws the dice Draw would throw and builds nothing: for furniture that made way for something else, so all that is laid out after it stays put.
 void Ghost(TFunctionRef<void()> Draw){
  int32 Had[LITTERS];for(int k=0;k<LITTERS;k++)Had[k]=Litters[k].Num();
  {TGuardValue<double> Near(Field->Cut,1.);TGuardValue<FVector> Away(Field->Focus,FVector(1e7,1e7,0));Draw();} // as far off as what the title screen leaves out
  for(int k=0;k<LITTERS;k++)Litters[k].SetNum(Had[k],EAllowShrinking::No);
 }
 // The transit police kept a hatch at the dry end of the pump room. Armory or clinic, by lot. Two ways in: platform 4 and the tail tunnel.
 // It says which it is over both doors, so nobody walks sixty metres of platform to find out.
 void Hatch(){
  {FTurn W(*this,FVector(-4700,1850,0),90);ShopCounter(EShop::Metro,400);ArmoryLook(400);ClinicLook(400);Field->ShopSpot=At(FVector(0,-NicheOut,0));Field->SpotYaw=ShopYaw(float(F.Rotator().Yaw));}
  const auto Over=[&](bool Guns){const FColor C=Guns?FColor(255,176,84):FColor(80,255,160),Ink=Guns?FColor(255,214,130):FColor(206,255,232),Back=Guns?FColor(26,38,62):FColor(28,92,82);const TCHAR* Name=Guns?TEXT("ARMORY"):TEXT("CLINIC");
   {FTurn D(*this,FVector(West,1900,0),90);Board(FVector(0,-4,318),Name,42,Ink,Back,TMetal,FString(),SLit);for(int e:{-1,1})Tube(TGlow,FVector(e*150,-16,300),FVector(e*150,-16,336),8,8,10,C);Light(FVector(0,-90,300),C,1500,Guns?9000:3400,1.2f);}
   {FTurn D(*this,FVector(-4300,NorthEdge,0),0);Board(FVector(0,-6,306),Name,34,Ink,Back,TMetal,FString(),SLit);Light(FVector(0,-110,280),C,1300,Guns?7000:2600,1.1f);}};
  Fitted(TEXT("ShopArmory"),[&](){Over(true);});Fitted(TEXT("ShopClinic"),[&](){Over(false);});
 }
 void Pumps(){
  FSkin S;S.Out=TConcrete;S.To=FColor(126,128,120);S.Age=.8f;Mouths={{-3330,1812,-3295,1988},{-4388,NorthEdge,-4212,1630}};
  Burrow({{-4700,1630,-3330,2300}},0,330,S,TConcrete,FColor(86,84,76));Mouths.Reset();Roof({-4730,1600,-3300,2330},350);Deck(FVector(-4300,1615,-10),FVector(180,30,20));
  Lining(FVector(-4015,2300,0),0,1360,330);Dado(FVector(-3770,1630,0),180,870,Navy);Dado(FVector(-4550,1630,0),180,310,Navy);Dado(FVector(-4700,1965,0),90,660,Navy,-600);
  // Three pumps in a row, one with its casing off, and the pit they never caught up with.
  for(int k=0;k<3;k++){FTurn T(*this,FVector(-4420+k*400,2130,0),k==1?4:0);Solid(FVector(0,0,64),FVector(172,104,128),0,TEXT("Metal"));Box(TConcrete,FVector(0,0,9),FVector(180,112,18),FColor(120,114,102));Model(TEXT("pump_set"),FVector(0,0,18),0,1,k==1?FColor(200,150,120):Worn());
   Tube(TRust,FVector(34,22,126),FVector(34,22,296),9,9,12,FColor(112,58,44));for(float Z:{131.f,240.f})Tube(TRust,FVector(34,22,Z-3),FVector(34,22,Z+3),15,15,12,FColor(90,50,40));Tube(TRust,FVector(34,22,296),FVector(34,150,296),9,9,12,FColor(112,58,44));Stain(GPuddle,FVector(20,-110,0),260,170,k*40,FColor(20,22,18));}
  Tube(TRust,FVector(-4650,2280,296),FVector(-3340,2280,296),18,18,12,FColor(106,56,42),false);Stain(GPuddle,FVector(-3700,1800,0),620,300,8,FColor(18,20,18));Stain(GPuddle,FVector(-4200,1860,0),700,300,-6,FColor(18,20,18));
  {FTurn W(*this,FVector(-3900,1630,0),180);Prop(TEXT("cabinet_elec"),FVector(120,-26,0),180,1.2f,Worn());Prop(TEXT("fusebox"),FVector(30,-30,0),180,1.1f,Worn());Board(FVector(-150,-1,200),TEXT("PUMP MUST NOT STOP"),18,FColor(214,206,184),FColor(110,36,32),TMetal);Bulkhead(FVector(-10,0,250),LRed,2600,3,900);}
  {FTurn W(*this,FVector(-4300,2300,0),0);Bulkhead(FVector(130,0,240),LCold,2700,1,1000);Grime(GArt+AWater,-120,190,170,120,FColor(190,60,30),17);}
  {FTurn W(*this,FVector(-4700,1965,0),90);Ghost([&](){Dress({-325,-600,325,0},RWorks,{{-330,-620,330,-150}},3);});}Hatch();Cache(FVector(-4610,2190,0),1,1);Noise(FAtmosphere::Drip,FVector(-3800,1850,1));Noise(FAtmosphere::Drip,FVector(-4350,1900,1));Skeleton(FVector(-3450,2200,1),70);Strew({-4680,1650,-3350,2020},.8f,18,{LRubble,LCans,LPaper,LSplinter});
  Check(FVector(-3450,1900,0));Check(FVector(-4300,1700,0));Check(FVector(-4590,2240,0)); // the last: the corner past the pumps, reached round their backs
 }
 void Stores(){ // two rooms off platform 4 that nobody has the key to any more
  for(int k=0;k<2;k++){
   const float X0=k?1500:-2900,Door=k?2000:-2400;FSkin S;S.Out=TPlaster;S.To=k?FColor(140,146,150):FColor(156,146,124);S.Age=.8f;Mouths={{Door-88.,2145,Door+88.,2180}};Burrow({{X0,2180,X0+1000,2700}},0,300,S,TConcrete,FColor(100,96,88));Mouths.Reset();Roof({X0-30.,2150,X0+1030.,2730},320);
   Dado(FVector(X0+500,2700,0),0,1000,Navy);Dado(FVector(X0,2440,0),90,520,Navy);Dado(FVector(X0+1000,2440,0),-90,520,Navy);Dado(FVector((X0+Door-88)*.5f,2180,0),180,Door-88-X0,Navy);Dado(FVector((X0+1000+Door+88)*.5f,2180,0),180,X0+1000-Door-88,Navy);
   FTurn T(*this,FVector(X0+500,2440,0),0);Dress({-497,-257,497,257},k?RStore:RMess,{{-130,-260,130,-60}},8);
   if(!k){Block(TPlaster,{-190,-20,170,4},0,300,FColor(150,142,122));Light(FVector(-300,60,200),Tungsten,760,2300,.4f,2);{FTurn W(*this,FVector(-10,-20,0),0);Grime(GArt+AHelp,0,170,220,130,FColor(170,40,26),1.6f);}{FTurn W(*this,FVector(-10,4,0),180);Grime(GArt+ATally,0,160,260,130,FColor(40,38,36),1.6f);}Skeleton(FVector(60,120,1),30);}
   else {Block(TBrick,{120,-20,144,257},0,300,FColor(150,128,112));Light(FVector(-240,40,200),FColor(188,214,226),760,2300,.4f,3);Light(FVector(330,120,170),FColor(255,60,40),620,1700,.8f,2);Cache(FVector(330,40,0),0,1);}
   for(int e:{-1,1}){Box(TMetal,FVector(e*300,0,290),FVector(126,18,10),FColor(120,122,116),160,FRotator(k&&e>0?9:0,0,0));Box(e<0?TGlow:TGlass,FVector(e*300,0,283),FVector(118,8,4),e<0?(k?FColor(176,210,220):Tungsten):FColor(40,44,44),160,FRotator(k&&e>0?9:0,0,0));}
   Check(FVector(0,-190,0));Check(FVector(k?300:-300,30,0));
  }
 }
  void Finds(){Cache(FVector(5225,390,Bed),1,1);Cache(FVector(4590,-2000,Bed),0,1);} // off the main way: the junction and the far side of the loop
 void Hiding(){ // where they come from: behind piers, in chambers, round corners, in rooms
  const float Z=Bed;for(const FVector& P:{FVector(3700,-900,0),FVector(4450,-860,Z),FVector(5180,-880,Z),FVector(3720,1500,Z),FVector(4270,1500,Z),FVector(4270,860,Z),FVector(5120,1480,Z),FVector(5100,420,Z),FVector(4400,570,0),FVector(3610,85,0),FVector(3900,572,0),
   FVector(1000,-3100,Z),FVector(1900,-2450,Z),FVector(2575,-3380,Z),FVector(3355,-2450,Z),FVector(4000,-2800,Z),FVector(4650,-2300,Z),FVector(4650,-1300,Z),FVector(-3730,1520,Z),FVector(-4530,900,Z),FVector(-5180,900,Z),FVector(-5270,1750,Z),FVector(-3500,2150,0),FVector(-4580,2240,0),FVector(-2100,2480,0),FVector(-2700,2520,0),FVector(1660,2520,0),FVector(2330,2480,0)})Entry(P);
 }
 void Tunnels(){Bores();Lines();EastTunnels();Crossing();Loop();Tail();Service();Pumps();Stores();Finds();Hiding();}
};
