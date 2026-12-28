// Pinewood: a logging camp in a valley the fire went through. Ash still falls, the stumps
// still glow, and the old mine under the camp joins every building to the next.
struct FPinewoodBuilder:FMapBuilder {
 static constexpr double Deep=320,Edge=4600;
 FColor Soot=FColor(92,82,74),Beam=FColor(74,58,46);
 TArray<FTownRect> Clear;                    // no trees here
 void Charred(float W,float D,float H,float Rise){ // what is left of a pitched roof: rafters against the sky
  TGuardValue<int> G(Band,0);const float A=FMath::RadiansToDegrees(FMath::Atan2(Rise,D*.5f)),L=FMath::Sqrt(Rise*Rise+D*D*.25f);
  for(float X=-W*.5f+20;X<=W*.5f;X+=118)for(int S:{-1,1}){const float K=R.FRand();if(K<.2f)continue;const float Part=K<.45f?R.FRandRange(.35f,.7f):1;Box(TChar,FVector(X,S*D*.5f*(1-Part*.5f),H+Rise*Part*.5f),FVector(14,L*Part,24),Beam,170,FRotator(0,0,S*A));}
  for(float X=-W*.5f;X<W*.5f-200;X+=460)if(R.FRand()<.7f)Box(TChar,FVector(X+230,0,H+Rise),FVector(460,18,26),Beam,170,FRotator(R.FRandRange(-3,3),0,0));
 }
 void Burnt(FBuild& B){B.S.Out=TSiding;B.S.To=Shade(FColor(104,90,80),.3f);B.S.Ti=FColor(92,82,72);B.S.Trim=B.S.Frame=FColor(62,52,46);B.FloorT=FColor(92,76,62);B.Dark=.72f;B.Lit=.03f;B.Broken=.34f;B.Boarded=.2f;}
 void Scorch(const FBuild& B){ // smoke stains above the openings, ash against the walls, embers in the corners
  for(int s=0;s<4;s++){FTurn T(*this,FacePoint(s,B.W,B.D),FaceYaw(s));const float L=s%2?B.D:B.W;for(int i=0;i<int(L/230);i++)Grime(GSoot,R.FRandRange(-.46f,.46f)*L,R.FRandRange(150,B.Levels*B.Rise),R.FRandRange(180,320),R.FRandRange(220,420),FColor(8,7,6));for(int i=0;i<int(L/300);i++)Stain(GAsh,FVector(R.FRandRange(-.5f,.5f)*L,-R.FRandRange(20,90),1.4f),R.FRandRange(200,360),R.FRandRange(110,180),0,FColor(100,95,91));}
 }
 void Embers(FVector P,float W,int N,bool Lamp){for(int i=0;i<N;i++){const float A=R.FRandRange(0,6.28f),Q=R.FRandRange(0,.5f)*W;Box(TGlow,P+FVector(FMath::Cos(A)*Q,FMath::Sin(A)*Q,1),FVector(R.FRandRange(3,9),R.FRandRange(2,6),3),FColor(uint8(R.FRandRange(70,150)),uint8(R.FRandRange(12,30)),3),160,FRotator(0,R.FRandRange(0,90),0));}if(Lamp)Light(P+FVector(0,0,46),FColor(255,96,34),620,1500,.8f,4);}
 void Lodge(){
  FBuild B;B.W=2000;B.D=1000;B.Levels=2;B.Rise=330;B.Deep=Deep;B.Hall=B.Twin=B.Mixed=B.Bare=B.Collapse=true;Burnt(B);B.S.Out=TBrick;B.S.To=FColor(122,108,98);B.Hand=1;const int Use[6]={RMess,RBunk,RStore,RBed,ROffice,RCamp};for(int i=0;i<6;i++)B.Rooms[i]=Use[i];
  B.Ways[0][0].Add({0,230,0,260,WayArch});B.Ways[0][0].Add({-700,300,0,280,WayGone});B.Ways[2][0].Add({0,180,0,226,WayDoor});B.Ways[1][0].Add({-240,176,0,226,WayBreach});B.Ways[3][0].Add({220,176,0,226,WayDoor});B.Ways[0][1].Add({120,180,45,240,WayBroken});
  B.Dig.Add({-1102,-130,-976,130});B.Dig.Add({976,-130,1102,130});Mouths={{-1160,-130,-1101,130},{1101,-130,1160,130}};Structure(B);Mouths.Reset();Scorch(B);const float H=2*B.Rise+Lift;Charred(B.W,B.D,H,430);
  {
   FTurn Front(*this,FVector(0,-B.D*.5,0),0);Slab({-520,-250,520,-1},B.Rise+Lift,{},TWood,FColor(92,76,62),TWood,Beam);for(int i=0;i<5;i++){const float X=-480+i*240;Tube(TWood,FVector(X,-226,0),FVector(X,-226,B.Rise-12),17,15,9,FColor(96,74,56),false);Solid(FVector(X,-226,B.Rise*.5),FVector(32,32,B.Rise),0,TEXT("Wood"));}
   Rail(FVector(-516,-246,B.Rise+Lift),FVector(260,-246,B.Rise+Lift),Beam,TWood);Rail(FVector(-516,-240,B.Rise+Lift),FVector(-516,-6,B.Rise+Lift),Beam,TWood);Ladder(FVector(390,-256,0),0,B.Rise+Lift);
   Box(TWood,FVector(0,-262,B.Rise-46),FVector(680,14,72),FColor(84,60,42));Words(FVector(0,-272,B.Rise-46),TEXT("PINEWOOD LODGE"),52,FColor(214,184,136));Grime(GArt+ABelow,640,170,230,230,FColor(170,24,14));for(float X:{-300.f,300.f}){Barricade(FVector(X,-330,0),X>0?12:-9,260);}
   Light(FVector(0,-130,262),FColor(255,150,74),900,2600,.8f,2);
  }
  // The great chimney is all that stands clear of the roof.
  Chimney(FVector(-820,120,H),620);Embers(FVector(-560,-160,2+Lift),340,26,true);if(auto Fire=TorchFlame(Root,At(FVector(-620,-220,60))))Fire->SetCullDistance(6000);FireColumn(Root,At(FVector(-620,-220,90)),1.5f);Noise(FAtmosphere::Fire,FVector(-600,-200,60));
  for(int i=0;i<14;i++)Stain(i%3?GAsh:GSoot,FVector(R.FRandRange(-900,900),R.FRandRange(-440,300),H),R.FRandRange(240,460),R.FRandRange(200,340),i*37,i%3?FColor(96,90,86):FColor(12,10,9));Strew({-940,-440,940,300},H+.6f,34,{LRubble,LSplinter,LSplinter});
  Cache(FVector(300,-60,H));Check(FVector(300,-60,H));
 }
 void Sawmill(){
  const float W=2200,D=1100,H=560,Ix=W*.5f-24,Iy=D*.5f-24,Z=270;FBuild B;B.W=W;B.D=D;B.Levels=1;B.Rise=H;B.Roof=2;B.Deep=Deep;B.Bare=true;Burnt(B);B.Pane=260;B.Rooms[0]=RNone;B.Cellar=RStore;B.FloorM=TWood;B.Hand=1;
  B.Ways[0][0].Add({-420,340,0,320,WayArch});B.Ways[0][0].Add({620,420,0,470,WayGone});B.Ways[1][0].Add({-240,176,0,226,WayBreach});B.Ways[2][0].Add({-640,176,0,226,WayDoor});B.Ways[3][0].Add({230,380,0,400,WayGone});B.Hatches.Add({-160,-160,180,150});B.Hatches.Add({560,Iy-190,690,Iy-66});
  B.Dig.Add({-1222,-130,-Ix-0.,130});B.Dig.Add({Ix,-130,1222,130});Mouths={{-1280,-130,-1221,130},{1221,-130,1280,130}};Structure(B);Mouths.Reset();Scorch(B);
  {
   FTurn Up(*this,FVector(0,0,Lift),0);TGuardValue<int> G(Band,1);
   for(float X:{-740.f,-250.f,250.f,740.f})for(float Y:{-190.f}){Box(TWood,FVector(X,Y,H*.5f),FVector(28,28,H),Beam);Solid(FVector(X,Y,H*.5f),FVector(30,30,H),0,TEXT("Wood"));}for(float X=-Ix+120;X<Ix;X+=236)Box(TWood,FVector(X,0,H-34),FVector(18,2*Iy,30),Beam,170);
   // Sorting deck along the east half, reached by stairs inside or up the log ramp from the yard.
   Slab({120,-60,double(Ix),double(Iy)-190},Z,{},TWood,FColor(112,92,72),TWood,Beam);Slab({460,double(Iy)-190,double(Ix),double(Iy)},Z,{},TWood,FColor(112,92,72),TWood,Beam);for(float X:{150.f,600.f,1040.f})for(float Y:{-40.f}){Box(TWood,FVector(X,Y,Z*.5f-10),FVector(26,26,Z-20),Beam);Solid(FVector(X,Y,Z*.5f-10),FVector(28,28,Z-20),0,TEXT("Wood"));}
   Flight(FVector(120-RunOf(Z),30,0),0,Z,150,TWood,FColor(110,86,64),3,false);Rail(FVector(130,-57,Z),FVector(520,-57,Z),Beam,TWood);Rail(FVector(720,-57,Z),FVector(Ix-10,-57,Z),Beam,TWood);Rail(FVector(123,110,Z),FVector(123,Iy-196,Z),Beam,TWood);
   Ramp(FVector(620,-Iy-420,0),FVector(620,-57,Z),190,TEXT("Wood"));Box(TWood,FVector(620,(-Iy-477)*.5f,Z*.5f-9),FVector(190,FMath::Sqrt(FMath::Square(Iy+363.f)+Z*Z),12),FColor(104,84,64),160,FRotator(0,0,-FMath::RadiansToDegrees(FMath::Atan2(Z,Iy+363.f))));
   for(int s:{-1,1})Box(TRust,FVector(620+s*92,(-Iy-477)*.5f,Z*.5f+4),FVector(10,FMath::Sqrt(FMath::Square(Iy+363.f)+Z*Z),22),FColor(92,66,50),160,FRotator(0,0,-FMath::RadiansToDegrees(FMath::Atan2(Z,Iy+363.f))));
   for(int i=0;i<4;i++)Tube(TChar,FVector(330+i*62,150,Z+24),FVector(330+i*62,Iy-250,Z+24),24,22,10,Beam);Solid(FVector(424,(Iy-100)*.5f+0,Z+24),FVector(250,Iy-400,48),0,TEXT("Wood"));
   {FTurn S(*this,FVector(900,Iy,Z),180);Item(IWorkbench);}Ladder(FVector(625,Iy-66,Z),0,H-Z);Cache(FVector(Ix-90,40,Z));Check(FVector(820,60,Z));Check(FVector(560,Iy-110,Z));
   for(int i=0;i<2;i++){FTurn S(*this,FVector(-700+i*0.f,-60+i*230,0),0);Box(TRust,FVector(0,0,42),FVector(300,90,84),FColor(76,70,64));Solid(FVector(0,0,44),FVector(300,92,88),0,TEXT("Metal"));Tube(TMetal,FVector(30,-4,92),FVector(30,4,92),64,64,24,FColor(120,116,110));}
   for(int i=0;i<4;i++)Swing(FVector(-820+i*420,-90+i*40,H-40),0,4,.5f,[&](){for(int k=0;k<8;k++)Tube(TRust,FVector(0,0,-k*24),FVector(0,0,-k*24-18),3.2f,3.2f,5,FColor(80,62,48),false);Tube(TRust,FVector(0,0,-200),FVector(18,0,-226),5,3,6,FColor(80,62,48));});
   Light(FVector(-560,60,330),FColor(255,150,80),1100,3600,1,2);Light(FVector(800,-60,470),FColor(255,120,60),1000,3000,1,4);Embers(FVector(-160,-260,1),260,20,false);Noise(FAtmosphere::Creak,FVector(0,0,300));Strew({-Ix+60,-Iy+60,Ix-60,Iy-60},.6f,60,{LSplinter,LSplinter,LRubble,LCans});for(int i=0;i<9;i++)Stain(i%2?GAsh:GDirt,FVector(R.FRandRange(-.4f,.4f)*W,R.FRandRange(-.4f,.3f)*D,0),260,220,i*47,i%2?FColor(130,124,118):FColor(18,14,12));
  }
  {FTurn Top(*this,FVector(0,0,H+Lift),0);for(int s:{-1,1})Rail(FVector(625+s*70,Iy-190,0),FVector(625+s*70,Iy-60,0),Beam);Cache(FVector(-800,200,0));Check(FVector(-400,200,0));Strew({-1000,-450,1000,450},.6f,16,{LRubble,LSplinter});for(int i=0;i<6;i++)Stain(GAsh,FVector(R.FRandRange(-900,900),R.FRandRange(-400,400),0),420,320,i*31,FColor(140,134,128));}
  FTurn Front(*this,FVector(0,-D*.5,0),0);Words(FVector(-420,-20,400),TEXT("HALLORAN TIMBER CO."),44,FColor(180,160,130));
 }
 // Three storeys of open stairs with a glass cabin on top.
 void Lookout(FVector P){
  FTurn T(*this,P,0);const float H=330,Z=900;const FColor C(110,86,64);StairTower(3,300,TWood,C,H,true);Clear.Add({P.X-460,P.Y-460,P.X+460,P.Y+460});
  FTurn Up(*this,FVector(0,0,Z),0);for(const auto& Q:Minus({{-450,-450,450,450}},{{-H,-H,H,H}})){const FVector M((Q.X0+Q.X1)*.5,(Q.Y0+Q.Y1)*.5,-7);Deck(M,FVector(Q.W(),Q.D(),14),TEXT("Wood"));Box(TWood,M,FVector(Q.W(),Q.D(),14),C);}
  for(int s=0;s<4;s++){
   {FTurn W(*this,FacePoint(s,900,900),FaceYaw(s));if(s==1){Rail(FVector(-446,5,0),FVector(-90,5,0),C,TWood);Rail(FVector(70,5,0),FVector(446,5,0),C,TWood);}else Rail(FVector(-446,5,0),FVector(446,5,0),C,TWood);for(int e:{-1,1})Box(TWood,FVector(e*300,70,-90),FVector(12,190,14),Beam,160,FRotator(0,0,-44));}
  }
  FTurn In(*this,FVector::ZeroVector,0);FSkin S;S.Out=TSiding;S.In=TWood;S.To=FColor(140,124,106);S.Ti=FColor(120,100,80);S.Trim=S.Frame=FColor(98,82,66);
  // The cabin wraps the stairhead, so its walls sit outside the last flight.
  for(int s=0;s<4;s++){FTurn W(*this,FacePoint(s,2*H,2*H),FaceYaw(s));TArray<FGap> G;if(s==1)G.Add({-150,174,0,226,WayArch});else if(s==3)G.Add({150,176,0,226,WayBreach});else{G.Add({-160,200,45,238,WayBroken});G.Add({140,240,90,238,WayGlass});}WallRun(s%2?2*H-48:2*H,262,G,S,1);}
  for(int s=0;s<4;s++){FTurn W(*this,FacePoint(s,2*H,2*H),FaceYaw(s));Quad(TShingle,FVector(-H-70,-70,258),FVector(H+70,-70,258),FVector(0,H,520),FVector(0,H,520),FColor(86,80,76),260);Quad(TWood,FVector(H+70,-70,254),FVector(-H-70,-70,254),FVector(0,H,512),FVector(0,H,512),Beam,220);}Solid(FVector(0,0,300),FVector(2*H+80,2*H+80,16),0,TEXT("Wood"));
  Box(TWood,FVector(-120,-40,46),FVector(110,110,92),C);Solid(FVector(-120,-40,46),FVector(110,110,92),0,TEXT("Wood"));Tube(TMetal,FVector(-120,-40,92),FVector(-120,-40,100),44,44,18,FColor(150,140,110));Tube(TMetal,FVector(-150,-60,106),FVector(-90,-20,106),3,3,6,FColor(80,80,78));
  Light(FVector(0,0,220),FColor(255,176,96),1100,3600,1.2f,2);Cache(FVector(-230,-230,0));Check(FVector(60,-120,0));Noise(FAtmosphere::Radio,FVector(-120,-40,110));Noise(FAtmosphere::Creak,FVector(0,0,-300));Skeleton(FVector(-250,60,.6),30);Ladder(FVector(454,-10,-Z),90,Z,true);Grime(GArt+ARun,0,130,10,10,Gore);
 }
 // Winding gear over the shaft hall: climb it for the view, or go down the cutting beside it.
 void Headframe(FVector P){
  FTurn T(*this,P,0);const FColor C(104,74,54);const float H=640;Pit({-130,-130,130,130});for(int s=0;s<4;s++){FTurn W(*this,FacePoint(s,284,284),FaceYaw(s));Box(TWood,FVector(0,0,10),FVector(300,24,60),Beam);if(s)Rail(FVector(-150,-6,40),FVector(150,-6,40),C);Solid(FVector(0,6,18),FVector(290,14,44),0,TEXT("Wood"));}
  for(int a:{-1,1})for(int b:{-1,1}){Tube(TRust,FVector(a*300,b*300,0),FVector(a*150,b*150,H+300),16,13,8,C,false);Solid(FVector(a*282,b*282,110),FVector(44,44,220),0,TEXT("Metal"));}
  for(int k=0;k<4;k++)for(int s=0;s<4;s++){const float Z=140+k*200.f,Q=2*(300-150*Z/(H+300));FTurn W(*this,FacePoint(s,Q,Q),FaceYaw(s));Box(TRust,FVector(0,0,Z),FVector(Q,8,14),C,160);Box(TRust,FVector(0,0,Z+100),FVector(Q*1.02f,6,10),C,160,FRotator(k%2?28:-28,0,0));}
  for(const auto& Q:Minus({{-330,-330,330,330}},{{-120,-120,120,120}})){const FVector M((Q.X0+Q.X1)*.5,(Q.Y0+Q.Y1)*.5,H-5);Deck(M,FVector(Q.W(),Q.D(),10),TEXT("Metal"));Box(TRust,M,FVector(Q.W(),Q.D(),10),C,120);}
  for(int s=0;s<4;s++){FTurn W(*this,FacePoint(s,650,650),FaceYaw(s));Rail(FVector(-322,0,H),FVector(s?322:120,0,H),C);if(!s)Rail(FVector(260,0,H),FVector(322,0,H),C);FTurn I(*this,FVector::ZeroVector,0);}
  for(int s=0;s<4;s++){FTurn W(*this,FacePoint(s,244,244),FaceYaw(s));if(s!=2)Rail(FVector(-120,0,H),FVector(120,0,H),C);}
  for(int e:{-1,1}){Tube(TRust,FVector(e*9-4,0,H+330),FVector(e*9+4,0,H+330),120,120,26,C);}for(float X:{-40.f,40.f})Tube(TDark,FVector(X,0,-Deep+240),FVector(X,0,H+230),1.6f,1.6f,4,FColor(20,18,16),false);
  Swing(FVector(0,0,H+210),0,1.4f,.4f,[&](){Tube(TDark,FVector::ZeroVector,FVector(0,0,-560),2,2,5,FColor(20,18,16),false);for(int e:{-1,1})Box(TRust,FVector(e*70,0,-650),FVector(6,140,180),FColor(96,72,54),120);Box(TRust,FVector(0,0,-742),FVector(146,140,8),FColor(80,62,48));Box(TRust,FVector(0,0,-560),FVector(146,140,8),FColor(80,62,48));});Noise(FAtmosphere::Creak,FVector(0,0,H));
  Ladder(FVector(190,-336,0),0,H,true);Cache(FVector(-230,230,H));Check(FVector(230,200,H));Light(FVector(0,0,H+470),FColor(255,60,30),800,1300,1.2f,5);
 }
 void Bunkhouse(FVector P,int Seed,int Levels){
  FTurn T(*this,P,-90);R.Initialize(Seed);FBuild B;B.W=880;B.D=560;B.Levels=Levels;B.Hand=Seed%2?1:-1;Burnt(B);B.Roof=1;B.Rooms[0]=RBunk;B.Rooms[1]=RCamp;B.Ways[0][0].Add({float(-B.Hand*60),176,0,226,WayDoor});B.Ways[2][0].Add({float(-B.Hand*(B.W*.5-126)),174,0,226,WayBreach});B.Ways[B.Hand>0?1:3][0].Add({float(-B.Hand*100),174,0,226,WayDoor});
  Structure(B);Scorch(B);const float H=Levels*300+Lift;if(Seed%3==0){Charred(B.W,B.D,H,300);}else{Gable(TSiding,B.W,B.D,H,300,34,B.S.To,FColor(76,72,70));Pitch(B.W,B.D,H,300);}
  FTurn Front(*this,FVector(0,-B.D*.5,0),0);Slab({-B.W*.5,-190,B.W*.5,-1},Lift+4,{},TWood,FColor(104,86,68),TWood,Beam,10);for(float X:{-420.f,-190.f,190.f,420.f}){Box(TWood,FVector(X,-180,130),FVector(12,12,250),Beam);Solid(FVector(X,-180,130),FVector(14,14,250),0,TEXT("Wood"));}Slab({-B.W*.5-10,-200,B.W*.5+10,-1},262,{},TShingle,FColor(80,74,72),TWood,Beam,12);
  Words(FVector(B.Hand*220,-206,284),*FString::Printf(TEXT("BUNKHOUSE %d"),1+Seed%4),24,FColor(170,150,120));
 }
 void Pitch(float W,float D,float Z,float Rise){const float A=FMath::RadiansToDegrees(FMath::Atan2(Rise,D*.5f)),L=FMath::Sqrt(Rise*Rise+D*D*.25f);for(int S:{-1,1})Hull(FVector(0,S*D*.25f,Z+Rise*.5f),FVector(W,L+20,14),FRotator(0,0,S*A),TEXT("Wood"),false);}
 void Quarry(const FTownRect& Q){
  // Floor and rock were cut by Tunnels(); this adds the shelf, the ways down and the camp that failed at the bottom.
  const double Sh=-160;const FColor Rock(92,82,74);FRandomStream Old=R;
  Deck(FVector(Q.X0+170,(Q.Y0+Q.Y1)*.5,Sh-80),FVector(340,Q.D(),160),TEXT("Stone"));Box(TRock,FVector(Q.X0+170,(Q.Y0+Q.Y1)*.5,Sh-80),FVector(340,Q.D(),160),Rock,340);
  Deck(FVector(Q.X0+920,Q.Y0+150,Sh-80),FVector(1160,300,160),TEXT("Stone"));Box(TRock,FVector(Q.X0+920,Q.Y0+150,Sh-80),FVector(1160,300,160),Rock,340);
  auto Way=[&](FVector A,FVector Z,float W){Ramp(A,Z,W,TEXT("Dirt"));const FVector D=Z-A;const double L=D.Size();const FRotator T(FMath::RadiansToDegrees(FMath::Atan2(D.Z,D.Size2D())),D.Rotation().Yaw,0);Box(TRock,(A+Z)*.5-T.RotateVector(FVector::UpVector)*42,FVector(L+40,W,84),Rock,300,T);for(int s:{-1,1})for(int k=0;k<4;k++){const FVector P=FMath::Lerp(A,Z,(k+.5)/4)+T.RotateVector(FVector(0,s*(W*.5+6),0));Box(TRock,P-FVector(0,0,30),FVector(110,40,80),Shade(Rock,.5f),260,FRotator(R.FRandRange(-12,12),R.FRandRange(0,360),R.FRandRange(-12,12)));}};
  Way(FVector(Q.X0+240,Q.Y1+4,0),FVector(Q.X0+240,Q.Y1-330,Sh),200);                       // surface to the west shelf
  Way(FVector(Q.X0+1480,Q.Y0+150,Sh),FVector(Q.X0+1830,Q.Y0+150,-Deep),220);              // south shelf to the floor
  Way(FVector(Q.X1+4,Q.Y1-420,0),FVector(Q.X1-620,Q.Y1-420,-Deep),240);                   // haul road from the camp
  for(int s=0;s<4;s++){FTurn T(*this,FVector((Q.X0+Q.X1)*.5,(Q.Y0+Q.Y1)*.5,0)+FacePoint(s,Q.W(),Q.D()),FaceYaw(s));const float L=s%2?Q.D():Q.W();
   const FVector Mid=F.TransformPosition(FVector::ZeroVector);TArray<TPair<float,float>> Runs={{-L*.5f,L*.5f}};
   for(const auto& M:Gates){const double Gx=(M.X0+M.X1)*.5,Gy=(M.Y0+M.Y1)*.5;const FVector P=F.InverseTransformPosition(FVector(Gx,Gy,0));if(FMath::Abs(P.Y)<60&&FMath::Abs(P.X)<L*.5f)Runs={{-L*.5f,float(P.X-140)},{float(P.X+140),L*.5f}};}
   for(const auto& Q2:Runs){FTurn W(*this,FVector((Q2.Key+Q2.Value)*.5f,26,0),0);Cliff(Q2.Value-Q2.Key,-Deep-10,6,30,TRock,Rock,TAsh,FColor(120,112,106),s*977.f+Mid.X);for(float X=Q2.Key;X<Q2.Value;X+=330)if(R.FRand()<.5f)Boulder(FVector(X-(Q2.Key+Q2.Value)*.5f,R.FRandRange(0,30),-Deep),R.FRandRange(26,48),TRock,Rock,TAsh,FColor(120,112,106));}}
  FTurn Floor(*this,FVector((Q.X0+Q.X1)*.5,(Q.Y0+Q.Y1)*.5,-Deep),0);
  for(int i=0;i<4;i++){FTurn T(*this,FVector(-160+(i%2)*430,-150+(i/2)*440,0),i*76+20);Tent();}BurnBarrel(FVector(60,70,0),true);Skeleton(FVector(140,-10,.6),60);Sandbags(FVector(420,330,0),14,260);Wire(FVector(-300,560,0),FVector(60,590,0));Cache(FVector(-380,420,0));Cache(FVector(760,-120,0));Check(FVector(0,300,0));Entry(FVector(-420,-160,0));Entry(FVector(300,620,0));
  Box(TRust,FVector(700,60,90),FVector(330,190,180),FColor(148,104,42));Solid(FVector(700,60,90),FVector(330,190,180),0,TEXT("Metal"));Tube(TRust,FVector(580,60,190),FVector(330,60,330),15,13,8,FColor(148,104,42));Tube(TRust,FVector(330,60,330),FVector(270,60,120),13,11,8,FColor(140,98,40));Box(TRust,FVector(262,60,92),FVector(90,120,70),FColor(90,72,56),160,FRotator(24,0,0));for(int s:{-1,1})Box(TDark,FVector(700,60+s*104,34),FVector(360,44,68),FColor(26,24,22));
  Heap(FVector(-60,-560,0),460,220,90,TRock,Rock);Strew({-900,-780,900,780},.6f,60,{LRubble,LRubble,LCans,LPaper,LBone});for(int i=0;i<9;i++)Stain(i%3?GAsh:GPuddle,FVector(R.FRandRange(-560,800),R.FRandRange(-440,700),0),420,320,i*40,i%3?FColor(136,130,124):FColor(16,14,12));Stain(GDrag,FVector(260,-240,0),200,560,-30,Gore);Floodlight(FVector(860,560,0),-140,true);
 }
 TArray<FTownRect> Gates;                    // where tunnels leave the quarry
 void Floodlight(FVector P,float Yaw,bool On){
  FTurn T(*this,P,Yaw);Tube(TMetal,FVector::ZeroVector,FVector(0,0,330),6,5,6,FColor(110,96,60),false);for(int e:{-1,1}){Box(TMetal,FVector(e*34,-6,338),FVector(58,18,42),FColor(60,56,50),160,FRotator(0,0,18));Box(On?TGlow:TGlass,FVector(e*34,-17,335),FVector(50,4,34),On?FColor(255,196,128):FColor(40,40,40),160,FRotator(0,0,18));}Solid(FVector(0,0,120),FVector(24,24,240),0,TEXT("Metal"));if(On)Light(FVector(0,-80,310),FColor(255,176,104),1500,9000,1,2);
 }
 void Tunnels(const FTownRect& Q){
  FSkin S;S.Out=TRock;S.To=FColor(104,94,86);TGuardValue<int> G(Band,1);
  const TArray<FRoomRect> Rooms={{Q.X0,Q.Y0,Q.X1,Q.Y1,false},
   {2900,-2660,3560,-2340},                                     // shaft hall
   {3240,-2340,3500,2880},{1100,2620,3240,2880},                // north drift, to the lodge
   {2380,-1760,3240,-1120},                                     // the chamber they broke into
   {-2840,2620,-1100,2880},{-3100,Q.Y1,-2840,2880},             // lodge to the quarry
   {-2700,-3160,-2440,Q.Y0},{-2440,-3160,-1220,-2900},          // quarry to the sawmill
   {1220,-3160,3500,-2900},{3240,-2900,3500,-2660},             // sawmill back to the shaft
   {3500,400,3900,900}};                                        // powder store
  Gates={{-3100,Q.Y1-10,-2840,Q.Y1+10},{-2700,Q.Y0-10,-2440,Q.Y0+10}};
  Shafts={{3100,-2630,3360,-2370}};Mouths={{-1101,2620,-1040,2880},{1040,2620,1101,2880},{-1221,-3160,-1160,-2900},{1160,-3160,1221,-2900},{2840,-2620,2901,-2380}};
  Burrow(Rooms,-Deep,Deep-Crust,S,TRock,FColor(92,84,76));Shafts.Reset();Mouths.Reset();
  FTurn Down(*this,FVector(0,0,-Deep),0);const FColor Amber(255,150,74),Red(255,64,34);
  Drift(FVector(3370,-2340,0),90,5200,260,true,Amber);Drift(FVector(1110,2750,0),0,2100,260,true,Amber);Drift(FVector(-2830,2750,0),0,1700,260,false,Red);Drift(FVector(-2970,Q.Y1+10,0),90,2160,260,true,Amber);Drift(FVector(-2570,-2890,0),90,-2890<Q.Y0?Q.Y0+2880:0,260,false,Red);Drift(FVector(-2430,-3030,0),0,1200,260,true,Amber);Drift(FVector(1230,-3030,0),0,2000,260,true,Red);
  for(const FVector& P:{FVector(3370,-900,0),FVector(3370,1400,0),FVector(2200,2750,0),FVector(-2000,2750,0),FVector(-2970,1600,0),FVector(-2570,-2000,0),FVector(-1800,-3030,0),FVector(2400,-3030,0),FVector(3200,-2500,0)})Check(P);
  // The chamber: pillars left in the rock, and something that kept the miners here.
  {FTurn C(*this,FVector(2810,-1440,0),0);for(int a:{-1,1})for(int b:{-1,1}){Tube(TRock,FVector(a*190,b*130,0),FVector(a*190,b*130,270),58,74,8,FColor(104,94,86),false);Solid(FVector(a*190,b*130,130),FVector(96,96,260));}for(int i=0;i<16;i++)Box(TPlaster,FVector(R.FRandRange(-60,60),R.FRandRange(-46,46),R.FRandRange(4,58)),FVector(36,12,12),Shade(FColor(150,138,118)),90,FRotator(R.FRandRange(-40,40),R.FRandRange(0,360),R.FRandRange(-40,40)));Solid(FVector(0,0,34),FVector(130,110,68),0,TEXT("Dirt"));Stain(GArt+ASymbol,FVector(0,0,1),420,420,0,FColor(150,20,12));for(int k=0;k<9;k++){const float A=k*.698f;const FVector P(FMath::Cos(A)*180,FMath::Sin(A)*180,0);Tube(TPlaster,P,P+FVector(0,0,14),3.4f,3.2f,6,FColor(186,170,140));Tube(TGlow,P+FVector(0,0,14),P+FVector(0,0,21),1.8f,.3f,5,FColor(255,150,60),false);}Light(FVector(0,0,150),Red,900,4200,1.6f,4);Cache(FVector(-350,-240,0));Check(FVector(0,240,0));Noise(FAtmosphere::Timber,FVector(0,0,200));Entry(FVector(-330,230,0));}
  Dress({3520,410,3890,890},RStore,{{3500,560,3640,740}},5);Cache(FVector(3700,640,0));Dress({2910,-2650,3550,-2350},RWorks,{{2900,-2640,3090,-2360},{3080,-2650,3380,-2350},{3230,-2660,3520,-2340}},3);Entry(FVector(3370,2700,0));Entry(FVector(-2570,-3030,0));Entry(FVector(1700,-3030,0));
 }
 void Yard(){
  R.Initialize(505);
  auto Logs=[&](FVector P,float Yaw,float L){FTurn T(*this,P,Yaw);for(int k=0;k<6;k++){const float X=(k<3?k-1:k<5?k-3.5f:0)*54,Z=26+(k<3?0:k<5?46:92);Tube(R.FRand()<.4f?TChar:TWood,FVector(-L*.5f+R.FRandRange(-20,20),X,Z),FVector(L*.5f,X,Z),27,24,10,Shade(FColor(112,90,70)));}Solid(FVector(0,0,60),FVector(L,166,120),0,TEXT("Wood"));Embers(FVector(L*.3f,110,0),120,5,false);};
  Logs(FVector(-300,-980,0),8,460);Logs(FVector(620,900,0),-24,420);Logs(FVector(1500,-700,0),82,460);Logs(FVector(-1300,1250,0),14,420);Logs(FVector(-700,-2150,0),4,520);Logs(FVector(700,-2060,0),-7,480);Logs(FVector(1900,1500,0),62,420);
  Coach(FVector(-1620,-3650,0),68,900,FColor(158,112,40),TEXT("COUNTY SCHOOLS"),true);Stain(GTyre,FVector(-1500,-2900,1),260,1100,12,FColor(12,10,8));Coach(FVector(1750,-2050,0),-32,620,FColor(120,46,34),TEXT("FIRE  ENGINE 4"),true);
  Car(FVector(-1050,-2700,0),70,true);Car(FVector(-2000,-2250,0),20,true);Car(FVector(1200,-1500,0),-50,true);Car(FVector(1300,1900,0),110,true);Car(FVector(-3500,1700,0),35,true);
  for(const FVector& P:{FVector(-520,820,0),FVector(900,-500,0),FVector(-1050,-760,0)})BurnBarrel(P,true);
  for(int i=0;i<3;i++){const FVector P(1500+i*290,-1150,0);Tube(TRust,P,P+FVector(0,0,340),120,120,16,FColor(128,112,96),true);Solid(P+FVector(0,0,170),FVector(214,214,340),0,TEXT("Metal"));{FTurn T(*this,P+FVector(0,-121,0),0);Grime(GRust,0,150,180,280,Rusty,1);if(i==1)Grime(GArt+AHazard,0,190,110,110,FColor(196,150,30),1.6f);}}Catwalk(FVector(1390,-1150,346),FVector(2190,-1150,346),150,3);Ladder(FVector(1384,-1150,0),90,346);Cache(FVector(2140,-1150,346));Check(FVector(1700,-1150,346));
  // Camp of tents by the lodge road, a shrine of helmets, the last stand at the exit.
  for(int i=0;i<4;i++){FTurn T(*this,FVector(-2100+(i%2)*380,820+(i/2)*0+(i>1?-1700+1700:0)+i*40,0),i*60);if(i<2)Tent();}Sandbags(FVector(-1130,-1500,0),80,300);Sandbags(FVector(-1700,-1760,0),-8,320);Wire(FVector(-1200,-1800,0),FVector(-900,-1660,0));Floodlight(FVector(-1130,-1080,0),150,true);Floodlight(FVector(-420,-520,0),-150,true);Floodlight(FVector(760,420,0),40,true);Lamp(FVector(-1150,1900,0),-90,true);Lamp(FVector(1250,2250,0),90,true);Lamp(FVector(2150,-150,0),90,true);Lamp(FVector(-1250,-2600,0),-90,false);
  for(int i=0;i<9;i++)Shroud(FVector(1080+(i%3)*84,340+(i/3)*210,0),R.FRandRange(-8,8));Noise(FAtmosphere::Flies,FVector(1160,520,30));Noise(FAtmosphere::Radio,FVector(-1700,-1700,60));Noise(FAtmosphere::Fire,FVector(-520,820,80));
  Fence(FVector(2150,-2050,0),FVector(2150,-2380,0),true);Fence(FVector(2700,-3300,0),FVector(4200,-3300,0),true,true);Fence(FVector(-4400,-1700,0),FVector(-2900,-1700,0),true,true);
  // Fallen trunks to vault and shoulder past.
  for(const FVector& P:{FVector(-900,1700,0),FVector(2300,2050,0),FVector(-3400,-2500,0),FVector(1000,-3900,0),FVector(3900,1700,0),FVector(-400,3800,0)}){FTurn T(*this,P,R.FRandRange(0,360));Tube(TChar,FVector(-330,0,26),FVector(330,0,34),30,17,10,Beam);for(int k=0;k<7;k++)Tube(TChar,FVector(-60+k*52,0,30),FVector(-40+k*52,R.FRandRange(-90,90),R.FRandRange(20,120)),5,1.5f,5,Beam,false);Solid(FVector(0,0,22),FVector(650,44,44),0,TEXT("Wood"));Embers(FVector(-120,30,0),160,7,k_(P));}
 }
 static bool k_(const FVector& P){return P.X<0;}
 void Forest(){
  R.Initialize(9001);TArray<FTransform> Tall,Snag,Stump;
  for(int i=0;i<2600;i++){
   const double E=i<1700?Edge-140:Edge+2600;const FVector P(R.FRandRange(-E,E),R.FRandRange(-E,E),0);const bool Out=FMath::Max(FMath::Abs(P.X),FMath::Abs(P.Y))>Edge;if(i>=1700&&!Out)continue;
   bool Free=FVector2D(P).Size()>1050;for(const auto& C:Clear)Free&=!C.Has(P.X,P.Y,Out?0:110);for(const auto& C:Pits)Free&=!C.Has(P.X,P.Y,120);if(!Free)continue;
   // Thin near the paths, thick towards the rim.
   const double Far=FMath::Max(FMath::Abs(P.X),FMath::Abs(P.Y))/Edge;if(!Out&&R.FRand()>.16+.5*FMath::Pow(Far,3.))continue;
   const float K=R.FRand(),S=R.FRandRange(.75f,1.35f);const FTransform T(FRotator(R.FRandRange(-4,4),R.FRandRange(0,360),R.FRandRange(-4,4)),P+FVector(0,0,Out?200:0),FVector(S,S,S*R.FRandRange(.85f,1.25f)));
   if(K<.2f&&!Out){Stump.Add(T);Solid(P+FVector(0,0,24),FVector(52*S,52*S,48),0,TEXT("Wood"));if(R.FRand()<.22f)Embers(P+FVector(0,0,46),50,6,R.FRand()<.35f);continue;}
   (K<.62f?Tall:Snag).Add(T);if(!Out)Solid(P+FVector(0,0,150),FVector(40*S,40*S,300),0,TEXT("Wood"));if(!Out&&R.FRand()<.6f)Stain(GSoot,P+FVector(0,0,1),190,190,0,FColor(10,9,8));
  }
  const FColor Bark(40,34,30);
  Crowd(Tall,0,true,[&](){Tube(TRock,FVector(0,0,-20),FVector(0,0,60),34,22,9,Bark,false);Tube(TRock,FVector(0,0,60),FVector(8,4,620),22,14,9,Bark,false);Tube(TRock,FVector(8,4,620),FVector(-4,10,1150),14,3,8,Bark,false);for(int i=0;i<26;i++){const float Z=280+i*32,A=R.FRandRange(0,6.28f),L=R.FRandRange(60,190)*(1.25f-Z/1200);Tube(TRock,FVector(0,0,Z),FVector(FMath::Cos(A)*L,FMath::Sin(A)*L,Z-R.FRandRange(6,60)),5,1.2f,4,Bark,false);}});
  Crowd(Snag,0,true,[&](){Tube(TRock,FVector(0,0,-20),FVector(12,6,620),27,16,9,Bark,false);Tube(TRock,FVector(12,6,620),FVector(26,-8,700),15,1,5,Bark,false);for(int i=0;i<9;i++){const float Z=210+i*44,A=R.FRandRange(0,6.28f),L=R.FRandRange(30,120);Tube(TRock,FVector(4,2,Z),FVector(FMath::Cos(A)*L,FMath::Sin(A)*L,Z+R.FRandRange(-30,26)),6,1.6f,4,Bark,false);}});
  Crowd(Stump,5200,false,[&](){Tube(TRock,FVector(0,0,-10),FVector(0,0,46),30,24,10,Bark);for(int i=0;i<5;i++)Tube(TRock,FVector(0,0,8),FVector(FMath::Cos(i*1.26f)*62,FMath::Sin(i*1.26f)*62,-6),12,4,5,Bark,false);});
  UE_LOG(LogTemp,Display,TEXT("PINEWOOD trees %d, stumps %d"),Tall.Num()+Snag.Num(),Stump.Num());
 }
 void Land(){
  const double E=Edge+300;Ground({-E,-E,E,E},TAsh,0,FColor(92,85,80),420);Earth({-E,-E,E,E},0,TEXT("Dirt"));
  R.Initialize(77);for(int i=0;i<900;i++){const FVector P(R.FRandRange(-Edge,Edge),R.FRandRange(-Edge,Edge),1.2f);bool Hole=false;for(const auto& C:Pits)Hole|=C.Has(P.X,P.Y,220);if(Hole)continue;const float S=R.FRandRange(260,680);Stain(i%5==0?GSoot:i%7==0?GDirt:GAsh,P,S,S*.7f,R.FRandRange(0,360),i%5==0?FColor(10,9,8):i%7==0?FColor(24,18,14):FColor(104,99,95));if(i%2)Drop(i%3?LSplinter:LWeed,P,1.2f);if(i%9==0)Drop(LBone,P);if(i%14==0)Embers(P,140,6,false);}
  // The road in from the south gate, past the exit, to the yard.
  for(double Y=-Edge;Y<-900;Y+=240){const double X=-1900+FMath::Sin(Y*.0011)*160;Stain(GTyre,FVector(X+300,Y,1.6),260,420,R.FRandRange(-6,6),FColor(14,11,9));}
 }
 void Make(){
  Field->Entries.Append({FVector(-4200,3900,0),FVector(4200,3900,0),FVector(4200,-4100,0),FVector(-4200,-4000,0),FVector(0,-4300,0),FVector(0,4300,0)});
  const FTownRect Q{-4300,-1250,-2300,450};Clear={{-1150,1250,1150,3400},{-1300,-3700,1300,-1850},{2300,-600,3100,1900},{-2750,1050,-1700,1950},{2150,2300,3300,3100},{1200,-1500,2500,-800},{-2150,-4500,-950,-800},{2100,-3100,3800,-1900},{-2150,650,-1300,1100},{Q.X0-60,Q.Y0-60,Q.X1+60,Q.Y1+60}};
  R.Initialize(31);{FTurn T(*this,FVector(0,2750,0),0);Lodge();}R.Initialize(32);{FTurn T(*this,FVector(0,-3030,0),180);Sawmill();}R.Initialize(33);Lookout(FVector(-3500,3400,0));
  Pit(Q);Tunnels(Q);R.Initialize(34);Quarry(Q);Decline(FVector(2342,-2500,0),0,240,Deep,TRock,FColor(108,98,88));Headframe(FVector(3230,-2500,0));
  Bunkhouse(FVector(2700,1450,0),3,2);Bunkhouse(FVector(2700,440,0),5,1);Bunkhouse(FVector(2700,-500,0),7,2);
  R.Initialize(35);{FTurn T(*this,FVector(-2220,1500,0),0);FBuild B;B.W=920;B.D=640;B.Levels=2;B.Hand=1;Burnt(B);B.S.To=FColor(120,128,112);B.Rooms[0]=ROffice;B.Rooms[1]=RCamp;B.Ways[0][0].Add({-60,176,0,226,WayDoor});B.Ways[2][0].Add({-334,174,0,226,WayBreach});B.Ways[1][0].Add({-110,174,0,226,WayDoor});B.Ways[0][1].Add({-200,150,45,238,WayBroken});Structure(B);Scorch(B);FTurn Front(*this,FVector(0,-B.D*.5,0),0);Box(TWood,FVector(120,-10,272),FVector(460,12,50),FColor(54,66,44));Words(FVector(120,-20,272),TEXT("RANGER STATION"),36,FColor(214,196,150));}
  R.Initialize(36);{FTurn T(*this,FVector(2720,2720,0),0);FBuild B;B.W=1040;B.D=620;B.Levels=1;Burnt(B);B.Roof=2;B.Rooms[0]=RMess;B.Ways[0][0].Add({-200,360,0,290,WayGone});B.Ways[2][0].Add({260,176,0,226,WayDoor});B.Ways[1][0].Add({0,176,0,226,WayBreach});B.Hatches.Add({-420,-250,-60,120});Structure(B);Scorch(B);Charred(B.W,B.D,304,260);Embers(FVector(-240,-60,5),300,24,true);FTurn Front(*this,FVector(0,-B.D*.5,0),0);Words(FVector(250,-14,250),TEXT("COOKHOUSE"),34,FColor(200,176,136));}
  Yard();Land();Forest();Rim(Edge,TRock,FColor(74,66,60),820,TAsh,FColor(120,112,106));Finish();
 }
};
static void BuildPinewood(AField* Field){const double Start=FPlatformTime::Seconds();FPinewoodBuilder B;B.Field=Field;B.Root=Field->GetRootComponent();B.Air=Field->Air;TownRooms.Reset();B.Make();UE_LOG(LogTemp,Display,TEXT("PINEWOOD camp built in %.2fs"),FPlatformTime::Seconds()-Start);}
