// Pinewood: a logging camp in a valley the fire went through. Ash still falls, the stumps
// still glow, and the old mine under the camp joins every building to the next.
struct FPinewoodBuilder:FPinewoodStop {
 static constexpr double Deep=320,Edge=4600;
 FColor Soot=FColor(92,82,74),Beam=FColor(74,58,46);
 // The fire came over the eastern ridge and died in the wet ground by the quarry: 1 is burnt to nothing, 0 barely touched.
 static double Burn(double X,double Y){return FMath::SmoothStep(-2500.,1500.,X+.22*Y+900*double(Rough(X,Y,1900))+240*double(Rough(X+500,Y,420)));}
 TArray<FTownRect> Clear;                    // no trees here
 void Charred(float W,float D,float H,float Rise){ // what is left of a pitched roof: rafters against the sky
  TGuardValue<int> G(Band,0);const float A=FMath::RadiansToDegrees(FMath::Atan2(Rise,D*.5f)),L=FMath::Sqrt(Rise*Rise+D*D*.25f);
  for(float X=-W*.5f+20;X<=W*.5f;X+=118)for(int S:{-1,1}){const float K=R.FRand();if(K<.2f)continue;const float Part=K<.45f?R.FRandRange(.35f,.7f):1;Box(TChar,FVector(X,S*D*.5f*(1-Part*.5f),H+Rise*Part*.5f),FVector(14,L*Part,24),Beam,170,FRotator(0,0,S*A));}
  for(float X=-W*.5f;X<W*.5f-200;X+=460)if(R.FRand()<.7f)Box(TChar,FVector(X+230,0,H+Rise),FVector(460,18,26),Beam,170,FRotator(R.FRandRange(-3,3),0,0));
 }
 void Burnt(FBuild& B){const FVector Here=At(FVector::ZeroVector);const bool Gone=Burn(Here.X,Here.Y)>.55;B.S.Out=Gone?TChar:TSiding;B.S.To=Gone?FColor(104,96,90):Shade(FColor(138,118,98),.6f);B.S.In=Gone?TChar:TPeel;B.S.Ti=Gone?FColor(190,176,164):FColor(122,108,92);B.S.Trim=B.S.Frame=Gone?FColor(62,52,46):FColor(104,88,72);B.FloorT=FColor(92,76,62);B.Dark=.72f;B.Lit=.03f;B.Broken=.34f;B.Boarded=.2f;}
 void Scorch(const FBuild& B){ // smoke stains above the openings, ash against the walls, embers in the corners
  for(int s=0;s<4;s++){FTurn T(*this,FacePoint(s,B.W,B.D),FaceYaw(s));const float L=s%2?B.D:B.W;for(int i=0;i<int(L/230*(.25+1.1*Burn(At(FVector::ZeroVector).X,At(FVector::ZeroVector).Y)));i++)Grime(GSoot,R.FRandRange(-.46f,.46f)*L,R.FRandRange(150,B.Levels*B.Rise),R.FRandRange(180,320),R.FRandRange(220,420),FColor(8,7,6));for(int i=0;i<int(L/300);i++)Stain(GAsh,FVector(R.FRandRange(-.5f,.5f)*L,-R.FRandRange(20,90),1.4f),R.FRandRange(200,360),R.FRandRange(110,180),0,FColor(58,54,50));}
 }
 void Embers(FVector P,float W,int N,bool Lamp){for(int i=0;i<N;i++){const float A=R.FRandRange(0,6.28f),Q=R.FRandRange(0,.5f)*W;Box(TGlow,P+FVector(FMath::Cos(A)*Q,FMath::Sin(A)*Q,1),FVector(R.FRandRange(2,6),R.FRandRange(1.5f,4),2),FColor(uint8(R.FRandRange(34,84)),uint8(R.FRandRange(5,13)),1),160,FRotator(0,R.FRandRange(0,90),0));}if(Lamp)Light(P+FVector(0,0,46),FColor(255,96,34),620,1500,.8f,4);}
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
  Chimney(FVector(-820,120,H),620);Embers(FVector(-560,-160,2+Lift),340,26,true);if(auto Fire=TorchFlame(Root,At(FVector(-620,-220,60)))){Fire->SetCullDistance(6000);FireColumn(Root,At(FVector(-620,-220,90)),1.5f);}Noise(FAtmosphere::Fire,FVector(-600,-200,60));
  for(int i=0;i<14;i++)Stain(i%3?GAsh:GSoot,FVector(R.FRandRange(-900,900),R.FRandRange(-440,300),H),R.FRandRange(240,460),R.FRandRange(200,340),i*37,i%3?FColor(24,23,22):FColor(12,10,9));Strew({-940,-440,940,300},H+.6f,34,{LRubble,LSplinter,LSplinter});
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
   for(int i=0;i<4;i++)Model(TEXT("log"),FVector(330+i*62,(Iy-100)*.5f,Z),90+R.FRandRange(-2,2),1.5f,Worn());Solid(FVector(424,(Iy-100)*.5f+0,Z+24),FVector(250,Iy-400,48),0,TEXT("Wood"));
   {FTurn S(*this,FVector(900,Iy,Z),180);Item(IWorkbench);}Ladder(FVector(625,Iy-66,Z),0,H-Z);Cache(FVector(Ix-90,40,Z));Check(FVector(820,60,Z));Check(FVector(560,Iy-110,Z));
   for(int i=0;i<2;i++){Prop(TEXT("sawbench"),FVector(-700,-60+i*230,0),i?180:0,.94f,Worn());for(int k=0;k<2;k++)Model(TEXT("log"),FVector(-720+k*60,-60+i*230,92+k*2),k*3-2,.82f,Worn());}
   Prop(TEXT("drillpress"),FVector(-Ix+60,300,0),-90,1.15f,Worn());Prop(TEXT("toolchest"),FVector(-Ix+50,180,0),-90,1.2f,Worn());Prop(TEXT("welder"),FVector(-Ix+70,-300,0),-60,1,Worn());Prop(TEXT("handtruck"),FVector(320,-430,0),30,1,Worn());{FTurn S(*this,FVector(-420,Iy,0),180);Item(IEngine);}{FTurn S(*this,FVector(-160,Iy,0),180);Item(IWorkbench);}
   // Sawdust heaped under the benches, still smouldering in the middle.
   for(int i=0;i<3;i++)Mound(260-i*40,170,46,TAsh,FColor(170,120,78),i*300.f);
   for(int i=0;i<4;i++)Swing(FVector(-820+i*420,-90+i*40,H-40),0,4,.5f,[&](){for(int k=0;k<8;k++)Tube(TRust,FVector(0,0,-k*24),FVector(0,0,-k*24-18),3.2f,3.2f,5,FColor(80,62,48),false);Tube(TRust,FVector(0,0,-200),FVector(18,0,-226),5,3,6,FColor(80,62,48));});
   Light(FVector(-560,60,330),FColor(255,150,80),1100,3600,1,2);Light(FVector(800,-60,470),FColor(255,120,60),1000,3000,1,4);Embers(FVector(-160,-260,1),260,20,false);Noise(FAtmosphere::Creak,FVector(0,0,300));Strew({-Ix+60,-Iy+60,Ix-60,Iy-60},.6f,60,{LSplinter,LSplinter,LRubble,LCans});for(int i=0;i<9;i++)Stain(i%2?GAsh:GDirt,FVector(R.FRandRange(-.4f,.4f)*W,R.FRandRange(-.4f,.3f)*D,0),260,220,i*47,i%2?FColor(25,24,23):FColor(18,14,12));
  }
  {FTurn Top(*this,FVector(0,0,H+Lift),0);for(int s:{-1,1})Rail(FVector(625+s*70,Iy-190,0),FVector(625+s*70,Iy-60,0),Beam);Cache(FVector(-800,200,0));Check(FVector(-400,200,0));Strew({-1000,-450,1000,450},.6f,16,{LRubble,LSplinter});for(int i=0;i<6;i++)Stain(GAsh,FVector(R.FRandRange(-900,900),R.FRandRange(-400,400),0),420,320,i*31,FColor(25,24,23));}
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
  Light(FVector(0,0,220),FColor(255,176,96),1100,3600,1.2f,2);Cache(FVector(-230,-230,0));Check(FVector(60,-120,0));Noise(FAtmosphere::Radio,FVector(-120,-40,110));Noise(FAtmosphere::Creak,FVector(0,0,-300));{FTurn S9(*this,FVector(250,-230,0),90);Prop(TEXT("cabinet_elec"),FVector(0,20,0),0,1.1f,Worn());Words(FVector(0,-9,150),TEXT("FIRE SIREN"),15,FColor(255,150,70),0,SLit);}
  Tube(TMetal,FVector(0,0,520),FVector(0,0,620),5,4,8,FColor(96,90,80));for(int e:{-1,1})Tube(TRust,FVector(0,e*10,600),FVector(0,e*70,612),10,34,14,FColor(150,40,26));Field->Lever=At(FVector(190,-180,90));Field->LeverName=TEXT("The lookout");Field->LeverTask=TEXT("Climb the lookout and sound the fire siren");
  Prop(TEXT("receiver"),FVector(-120,-40,101),20,1,Worn());Cache(FVector(240,240,0),0,2);
  if(!Blind&&!Baking()&&Air.IsValid()){const FVector Horn=At(FVector(0,0,600));auto L=Light(FVector(0,0,650),FColor(255,60,20),3200,0,2.6f);L->SetMobility(EComponentMobility::Movable);L->MaxDrawDistance=14000;L->MarkRenderStateDirty();TWeakObjectPtr<UPointLightComponent> W(L);Air->Live.Add([Horn,W,Next=0.f](AField* S,const FVector&,float D) mutable{if(W.IsValid())W->SetIntensity(S->Primed?26000*FMath::Pow(FMath::Abs(FMath::Sin(S->GetWorld()->GetTimeSeconds()*3.2f)),3.f):0);if(!S->Primed)return;if((Next-=D)<=0){Next=2.3f;if(auto K=MapSound(TEXT("Klaxon")))UGameplayStatics::SpawnSoundAtLocation(S,K,Horn,FRotator::ZeroRotator,.7f,1.15f,0,FAtmosphere::Spatial(S,9000));}});}
  Skeleton(FVector(-250,60,.6),30);Ladder(FVector(454,-10,-Z),90,Z,true);Grime(GArt+ARun,0,130,10,10,Gore);
 }
 // Winding gear over the shaft hall: climb it for the view, or go down the cutting beside it.
 void Headframe(FVector P){
  FTurn T(*this,P,0);const FColor C(104,74,54);const float H=640;Pit({-130,-130,130,130});for(int s=0;s<4;s++){FTurn W(*this,FacePoint(s,284,284),FaceYaw(s));Box(TWood,FVector(0,0,10),FVector(300,24,60),Beam);if(s)Rail(FVector(-150,-6,40),FVector(150,-6,40),C);Solid(FVector(0,6,18),FVector(290,14,44),0,TEXT("Wood"));}
  for(int a:{-1,1})for(int b:{-1,1}){Tube(TRust,FVector(a*300,b*300,0),FVector(a*150,b*150,H+300),16,13,8,C,false);Solid(FVector(a*282,b*282,110),FVector(44,44,220),0,TEXT("Metal"));}
  for(int k=0;k<4;k++)for(int s=0;s<4;s++){const float Z=140+k*200.f,Q=2*(300-150*Z/(H+300));FTurn W(*this,FacePoint(s,Q,Q),FaceYaw(s));Box(TRust,FVector(0,0,Z),FVector(Q,8,14),C,160);Box(TRust,FVector(0,0,Z+100),FVector(Q*1.02f,6,10),C,160,FRotator(k%2?28:-28,0,0));}
  for(const auto& Q:Minus({{-330,-330,330,330}},{{-120,-120,120,120}})){const FVector M((Q.X0+Q.X1)*.5,(Q.Y0+Q.Y1)*.5,H-5);Deck(M,FVector(Q.W(),Q.D(),10),TEXT("Metal"));Box(TRust,M,FVector(Q.W(),Q.D(),10),C,120);}
  for(int s=0;s<4;s++){FTurn W(*this,FacePoint(s,650,650),FaceYaw(s));Rail(FVector(-322,0,H),FVector(s?322:120,0,H),C);if(!s)Rail(FVector(260,0,H),FVector(322,0,H),C);FTurn I(*this,FVector::ZeroVector,0);}
  for(int s=0;s<4;s++){FTurn W(*this,FacePoint(s,244,244),FaceYaw(s));if(s!=2)Rail(FVector(-120,0,H),FVector(120,0,H),C);}
  Model(TEXT("sheave"),FVector(0,0,H+205),90,1);for(float X:{-40.f,40.f})Tube(TDark,FVector(X,0,-Deep+240),FVector(X,0,H+230),1.6f,1.6f,4,FColor(20,18,16),false);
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
  {FOwn Own(*this,FVector(Q.X0,Q.Y0,Sh));for(int i=0;i<26;i++){const bool West=i<15;const FVector P=West?FVector(Q.X0+326+R.FRandRange(-14,10),FMath::Lerp(Q.Y0+320,Q.Y1-20,i/15.),Sh-6):FVector(FMath::Lerp(Q.X0+360,Q.X0+1470,(i-15)/11.),Q.Y0+290+R.FRandRange(-14,8),Sh-6);Boulder(P,R.FRandRange(18,44),TRock,Rock,TAsh,FColor(86,80,74));}} // the lip has crumbled
  Way(FVector(Q.X0+240,Q.Y1+4,0),FVector(Q.X0+240,Q.Y1-330,Sh),200);                       // surface to the west shelf
  Way(FVector(Q.X0+1480,Q.Y0+150,Sh),FVector(Q.X0+1830,Q.Y0+150,-Deep),220);              // south shelf to the floor
  Way(FVector(Q.X1+4,Q.Y1-420,0),FVector(Q.X1-620,Q.Y1-420,-Deep),240);                   // haul road from the camp
  for(int s=0;s<4;s++){FTurn T(*this,FVector((Q.X0+Q.X1)*.5,(Q.Y0+Q.Y1)*.5,0)+FacePoint(s,Q.W(),Q.D()),FaceYaw(s));const float L=s%2?Q.D():Q.W();
   const FVector Mid=F.TransformPosition(FVector::ZeroVector);TArray<TPair<float,float>> Runs={{-L*.5f,L*.5f}};
   for(const auto& M:Gates){const double Gx=(M.X0+M.X1)*.5,Gy=(M.Y0+M.Y1)*.5;const FVector P=F.InverseTransformPosition(FVector(Gx,Gy,0));if(FMath::Abs(P.Y)<60&&FMath::Abs(P.X)<L*.5f)Runs={{-L*.5f,float(P.X-140)},{float(P.X+140),L*.5f}};}
   for(const auto& Q2:Runs){FTurn W(*this,FVector((Q2.Key+Q2.Value)*.5f,26,0),0);Cliff(Q2.Value-Q2.Key,-Deep-10,6,30,TRock,Rock,TAsh,FColor(86,80,74),s*977.f+Mid.X);for(float X=Q2.Key;X<Q2.Value;X+=330)if(R.FRand()<.5f)Boulder(FVector(X-(Q2.Key+Q2.Value)*.5f,R.FRandRange(0,30),-Deep),R.FRandRange(26,48),TRock,Rock,TAsh,FColor(86,80,74));}}
  FTurn Floor(*this,FVector((Q.X0+Q.X1)*.5,(Q.Y0+Q.Y1)*.5,-Deep),0);
  for(int i=0;i<4;i++){FTurn T(*this,FVector(-160+(i%2)*430,-150+(i/2)*440,0),i*76+20);Tent();}BurnBarrel(FVector(60,70,0),true);Skeleton(FVector(140,-10,.6),60);Sandbags(FVector(420,330,0),14,260);Wire(FVector(-300,560,0),FVector(60,590,0));Cache(FVector(-380,420,0));Cache(FVector(760,-120,0));Check(FVector(0,300,0));Entry(FVector(-420,-160,0));Entry(FVector(300,620,0));
  Prop(TEXT("loader"),FVector(640,60,0),188,.82f,FColor(206,150,62));{FTurn C2(*this,FVector(-700,300,0),20);Prop(TEXT("compressor"),FVector::ZeroVector,0,1.1f,Worn());Model(TEXT("pick"),FVector(60,30,2),70,1,Worn(),FRotator(0,0,88));}
  Heap(FVector(-60,-560,0),460,220,90,TRock,Rock);Strew({-900,-780,900,780},.6f,60,{LRubble,LRubble,LCans,LPaper,LBone});for(int i=0;i<9;i++)Stain(i%3?GAsh:GPuddle,FVector(R.FRandRange(-560,800),R.FRandRange(-440,700),0),420,320,i*40,i%3?FColor(24,23,22):FColor(16,14,12));Stain(GDrag,FVector(260,-240,0),200,560,-30,Gore);Floodlight(FVector(860,560,0),-140,true);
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
  // It has been moving since the fire: props lean, the roof has come in at the sides, carts stand where they stopped.
  for(const FVector& P:{FVector(3420,-1500,0),FVector(3420,700,0),FVector(3420,2100,0),FVector(1700,2810,0),FVector(-3020,1900,0),FVector(-1500,-2980,0),FVector(2700,-2980,0)}){const bool Along=P.Y>2600||P.Y<-2900;FTurn T(*this,P,Along?0:90);Prop(TEXT("minecart"),FVector::ZeroVector,0,.86f,Worn(),TEXT("Metal"),.86f);FOwn Own(*this,FVector::ZeroVector);if(R.FRand()<.6f)for(int k=0;k<3;k++)Model(TEXT("stone_a"),FVector(R.FRandRange(-50,50),R.FRandRange(-20,20),62),R.FRandRange(0,360),1.5f,Worn());}
  for(const FVector& P:{FVector(3270,-1750,0),FVector(3270,200,0),FVector(3270,1700,0),FVector(1400,2650,0),FVector(2600,2650,0),FVector(-3070,1200,0),FVector(-3070,2300,0),FVector(-2000,2650,0),FVector(-1900,-3130,0),FVector(1900,-3130,0),FVector(3000,-3130,0)}){FOwn Own(*this,P);for(int k=0;k<4;k++)Boulder(P+FVector(R.FRandRange(-50,50),R.FRandRange(-26,26),0),R.FRandRange(22,46),TRock,FColor(104,94,86),TRock,FColor(104,94,86));Box(TWood,P+FVector(40,20,110),FVector(16,16,240),Shade(FColor(112,88,64)),160,FRotator(R.FRandRange(-16,16),0,R.FRandRange(-16,16)));}
  if(!Blind&&!Baking()&&Air.IsValid())Air->Live.Add([Next=12.f,Go=0.f](AField* S,const FVector& Eye,float D) mutable{ // the hill settles; dust comes down and every lamp dips
   if(Eye.Z>-140||S->District!=5)return;Next-=D;if(Next<=0){Next=FMath::FRandRange(24.f,46.f);Go=3.4f;if(auto W=MapSound(TEXT("Shift")))UGameplayStatics::PlaySound2D(S,W,.75f,FMath::FRandRange(.85f,1.05f));}
   if(Go>0){Go-=D;if(auto A=S->Air.Get())for(auto& L:A->Flickers)if(auto C=L.L.Get())if(C->GetComponentLocation().Z<-60)C->SetIntensity(C->Intensity*(.35f+.65f*FMath::Abs(FMath::Sin(Go*17))));if(auto P=S->GetWorld()->GetFirstPlayerController())if(auto V=P->PlayerCameraManager)V->SetManualCameraFade(FMath::Max(0.f,.10f*FMath::Sin(Go*2)),FLinearColor(.05f,.04f,.03f),false);if(Go<=0)if(auto P=S->GetWorld()->GetFirstPlayerController())if(auto V=P->PlayerCameraManager)V->StopCameraFade();}});
  // The chamber: pillars left in the rock, and something that kept the miners here.
  {FTurn C(*this,FVector(2810,-1440,0),0);for(int a:{-1,1})for(int b:{-1,1}){{FTurn Q9(*this,FVector(a*190,b*130,0),a*40+b*25);Drape(TRock,14,7,[&](int i,int j){const double A=(i%14)*2*PI/14,Z=j*42.;const double K=(54+26*FMath::Square(j/3.5-1))*(1+.22*Rough(FMath::Cos(A)*70+a*300,FMath::Sin(A)*70+Z,60));return FVector(FMath::Cos(A)*K,FMath::Sin(A)*K,Z-8);},FColor(104,94,86),260);}Solid(FVector(a*190,b*130,130),FVector(96,96,260));}for(int i=0;i<16;i++)Box(TPlaster,FVector(R.FRandRange(-60,60),R.FRandRange(-46,46),R.FRandRange(4,58)),FVector(36,12,12),Shade(FColor(150,138,118)),90,FRotator(R.FRandRange(-40,40),R.FRandRange(0,360),R.FRandRange(-40,40)));Solid(FVector(0,0,34),FVector(130,110,68),0,TEXT("Dirt"));Stain(GArt+ASymbol,FVector(0,0,1),420,420,0,FColor(150,20,12));for(int k=0;k<9;k++){const float A=k*.698f;const FVector P(FMath::Cos(A)*180,FMath::Sin(A)*180,0);Tube(TPlaster,P,P+FVector(0,0,14),3.4f,3.2f,6,FColor(186,170,140));Tube(TGlow,P+FVector(0,0,14),P+FVector(0,0,21),1.8f,.3f,5,FColor(255,150,60),false);}Light(FVector(0,0,150),Red,900,4200,1.6f,4);Cache(FVector(-350,-240,0));Check(FVector(0,240,0));Noise(FAtmosphere::Timber,FVector(0,0,200));Entry(FVector(-330,230,0));}
  Dress({3520,410,3890,890},RStore,{{3500,560,3640,740}},5);Cache(FVector(3700,640,0));Dress({2910,-2650,3550,-2350},RWorks,{{2900,-2640,3090,-2360},{3080,-2650,3380,-2350},{3230,-2660,3520,-2340}},3);Entry(FVector(3370,2700,0));Entry(FVector(-2570,-3030,0));Entry(FVector(1700,-3030,0));
 }
 void Yard(){
  R.Initialize(505);
  auto Logs=[&](FVector P,float Yaw,float L){FTurn T(*this,P,Yaw);for(int k=0;k<6;k++){const float X=(k<3?k-1:k<5?k-3.5f:0)*52,Z=k<3?0:k<5?40:80;Model(TEXT("log"),FVector(R.FRandRange(-24,24),X,Z),90*0+(R.FRand()<.5f?180:0)+R.FRandRange(-1.6f,1.6f),L/305,Worn(.5f));}for(int e:{-1,1})for(int s:{-1,1})Tube(TWood,FVector(e*L*.3f,s*92,-6),FVector(e*L*.3f,s*88,118),6,5,7,Beam);Solid(FVector(0,0,60),FVector(L,166,120),0,TEXT("Wood"));Embers(FVector(L*.3f,110,0),120,5,false);};
  Logs(FVector(-300,-980,0),8,460);Logs(FVector(620,900,0),-24,420);Logs(FVector(1500,-700,0),82,460);Logs(FVector(-1300,1250,0),14,420);Logs(FVector(-700,-2150,0),4,520);Logs(FVector(700,-2060,0),-7,480);Logs(FVector(1900,1500,0),62,420);
  Coach(FVector(-1620,-3650,0),68,900,FColor(222,158,54),TEXT("PINEWOOD CREW"),true);Stain(GTyre,FVector(-1500,-2900,1),260,1100,12,FColor(12,10,8));Coach(FVector(1750,-2050,0),-32,620,FColor(120,46,34),TEXT("FIRE  ENGINE 4"),true);
  Field->Exit=FVector(-1390,-3640,100);Field->ExitName=TEXT("The crew bus");Field->ExitTask=TEXT("The bus is running: get to the south road");
  {FTurn Bus(*this,FVector(-1620,-3650,0),68);for(int e:{-1,1})Model(TEXT("barrier_striped"),FVector(660,e*230,0),90+e*14,1,Worn());for(int k=0;k<5;k++){Tube(TGlow,FVector(300+k*70,-250-k*8,2),FVector(322+k*70,-250-k*8,3),1.8f,1.8f,6,FColor(255,40,20));}
   Prop(TEXT("jerrycan"),FVector(-420,-190,0),20,1,Worn());Prop(TEXT("suitcase"),FVector(120,-210,0),14,1,Worn());Prop(TEXT("suitcase_b"),FVector(166,-230,0),64,1,Worn());
   if(!Blind&&!Baking()&&Air.IsValid()){TArray<TWeakObjectPtr<USpotLightComponent>> Heads;for(int e:{-1,1}){auto L=Part<USpotLightComponent>(Root,At(FVector(512,e*84,96)));L->SetRelativeRotation(FRotator(-3,F.Rotator().Yaw+e*3,0));L->SetLightColor(FLinearColor(1,.80,.52));L->SetAttenuationRadius(2600);L->SetInnerConeAngle(10);L->SetOuterConeAngle(27);L->SetVolumetricScatteringIntensity(2.4f);L->SetIntensity(0);L->SetCastShadows(e>0);Heads.Add(L);}
    auto Inside=Light(FVector(0,0,230),FColor(255,206,140),620,0,.8f);Inside->SetMobility(EComponentMobility::Movable);TWeakObjectPtr<UPointLightComponent> Wi(Inside);auto Motor=NewObject<UAudioComponent>(Field);Motor->SetupAttachment(Root);Motor->SetRelativeLocation(At(FVector(400,0,80)));Motor->bAutoActivate=false;Motor->SetSound(MapSound(TEXT("Winch")));Motor->AttenuationSettings=FAtmosphere::Spatial(Field,4200);Motor->RegisterComponent();TWeakObjectPtr<UAudioComponent> Wm(Motor);
    Air->Live.Add([Heads,Wi,Wm,K=0.f](AField* S,const FVector&,float D) mutable{K=FMath::FInterpConstantTo(K,S->Primed?1.f:0.f,D,.4f);const float J=K>0&&K<1?(FMath::Frac(K*9)<.5f?.2f:1.f):1.f;for(auto& H:Heads)if(H.IsValid())H->SetIntensity(90000*K*J);if(Wi.IsValid())Wi->SetIntensity(3000*K*J);if(auto A=Wm.Get()){if(K>0&&!A->IsPlaying())A->Play();if(K<=0&&A->IsPlaying())A->Stop();A->SetPitchMultiplier(.55f+.25f*K);}});}}
  Depot(FVector(4060,-820,0),-90,TEXT("MINE ROAD"));
  const FVector Dp=Field->Depot,Lo(-3500,2900,0),Mi(3230,-2000,0),Sm(0,-2400,0),Lg(0,2200,0),Bu(-1500,-3300,0);
  const FColor Cream(224,208,170),Brown(84,60,40);
  const auto Post=[&](FVector P,FVector A,const TCHAR* Na,FVector B,const TCHAR* Nb){Pointer(P,A,Na,Cream,Brown);Pointer(P+FVector(-12,10,0),B,Nb,Cream,Brown,182);};
  Post(FVector(-470,-300,0),Dp,TEXT("DEPOT"),Sm,TEXT("SAWMILL"));Post(FVector(-560,480,0),Lo,TEXT("LOOKOUT"),Lg,TEXT("LODGE"));Post(FVector(1900,-260,0),Dp,TEXT("DEPOT"),Mi,TEXT("MINE"));Post(FVector(-1900,2250,0),Lo,TEXT("LOOKOUT"),Bu,TEXT("SOUTH ROAD"));Post(FVector(-1750,-900,0),Bu,TEXT("SOUTH ROAD"),Lo,TEXT("LOOKOUT"));Post(FVector(3560,-1500,0),Dp,TEXT("DEPOT"),Mi,TEXT("MINE"));
  Hoist(FVector(1080,1180,0),200,Worn());for(const FVector& P:{FVector(-1500,320,0),FVector(1980,900,0),FVector(3350,-900,0)})Clutter(P,R.FRandRange(0,360));
  // Smoke standing over whatever is still burning.
  if(!Blind&&!Baking())if(auto M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Props/M_Smoke.M_Smoke"),nullptr,LOAD_NoWarn))for(const FVector4& S:{FVector4(3900,-300,0,1),FVector4(1750,3700,0,.8),FVector4(-560,2590,660,.9),FVector4(3700,2300,0,.9),FVector4(9000,1500,900,3.4),FVector4(7800,-6200,900,3),FVector4(6200,8200,800,2.8),FVector4(11500,-2400,1200,4)}){
   FBatch G;for(int j=0;j<=14;j++)for(int i=0;i<=18;i++){const double A=-i*2*PI/18,V=j/14.,Rd=(70+330*FMath::Pow(V,.8))*S.W,Z=V*2300*S.W;const FVector N(FMath::Cos(A),FMath::Sin(A),0);G.P.Add(FVector(S.X,S.Y,S.Z)+N*Rd+FVector(-620*V*V*S.W,-240*V*V*S.W,Z));G.N.Add(N);G.C.Add(FColor(255,255,255,255));G.UV.Add(FVector2D(i/18.*2,V));if(i&&j){const int J=j*19+i;G.I.Append({J-20,J,J-19,J-20,J-1,J});}}
   if(auto C=G.Draw(Root,14,FVector::ZeroVector,0,false,M))C->SetCastShadow(false);}
  if(!Blind&&!Baking()&&Air.IsValid())Air->Live.Add([Next=25.f](AField* S,const FVector& Eye,float D) mutable{if(S->District!=5||(Next-=D)>0)return;Next=FMath::FRandRange(38.f,85.f);const float A=FMath::FRandRange(-1.2f,1.2f);if(Eye.Z>-140)if(auto W=MapSound(TEXT("TreeFall")))UGameplayStatics::SpawnSoundAtLocation(S,W,Eye+FVector(FMath::Cos(A),FMath::Sin(A),0)*3400,FRotator::ZeroRotator,.75f,FMath::FRandRange(.85f,1.05f),0,FAtmosphere::Spatial(S,7000));});
  Car(FVector(-1050,-2700,0),70,true);Car(FVector(-2000,-2250,0),20,true);Car(FVector(1200,-1500,0),-50,true);Car(FVector(1300,1900,0),110,true);Car(FVector(-3500,1700,0),35,true);
  for(const FVector& P:{FVector(-520,820,0),FVector(900,-500,0),FVector(-1050,-760,0)})BurnBarrel(P,true);
  for(int i=0;i<3;i++){const FVector P(1500+i*290,-1150,0);Tube(TRust,P,P+FVector(0,0,340),120,120,16,FColor(128,112,96),true);Solid(P+FVector(0,0,170),FVector(214,214,340),0,TEXT("Metal"));{FTurn T(*this,P+FVector(0,-121,0),0);Grime(GRust,0,150,180,280,Rusty,1);if(i==1)Grime(GArt+AHazard,0,190,110,110,FColor(196,150,30),1.6f);}}Catwalk(FVector(1390,-1150,346),FVector(2190,-1150,346),150,3);Ladder(FVector(1384,-1150,0),90,346);Cache(FVector(2140,-1150,346));Check(FVector(1700,-1150,346));
  // Camp of tents by the lodge road, a shrine of helmets, the last stand at the exit.
  for(int i=0;i<4;i++){FTurn T(*this,FVector(-2100+(i%2)*380,820+(i/2)*0+(i>1?-1700+1700:0)+i*40,0),i*60);if(i<2)Tent();}Sandbags(FVector(-1130,-1500,0),80,300);Sandbags(FVector(-1700,-1760,0),-8,320);Wire(FVector(-1200,-1800,0),FVector(-900,-1660,0));Floodlight(FVector(-1130,-1080,0),150,true);Floodlight(FVector(-420,-520,0),-150,true);Floodlight(FVector(760,420,0),40,true);Lamp(FVector(-1150,1900,0),-90,true);Lamp(FVector(1250,2250,0),90,true);Lamp(FVector(2150,-150,0),90,true);Lamp(FVector(-1250,-2600,0),-90,false);
  for(int i=0;i<9;i++)Shroud(FVector(1080+(i%3)*84,340+(i/3)*210,0),R.FRandRange(-8,8));Noise(FAtmosphere::Flies,FVector(1160,520,30));Noise(FAtmosphere::Radio,FVector(-1700,-1700,60));Noise(FAtmosphere::Fire,FVector(-520,820,80));
  Fence(FVector(2150,-2050,0),FVector(2150,-2380,0),true);Fence(FVector(2700,-3300,0),FVector(4200,-3300,0),true,true);Fence(FVector(-4400,-1700,0),FVector(-2900,-1700,0),true,true);
  // Fallen trunks to vault and shoulder past.
  for(const FVector& P:{FVector(-900,1700,0),FVector(2300,2050,0),FVector(-3400,-2500,0),FVector(1000,-3900,0),FVector(3900,1700,0),FVector(-400,3800,0)}){FTurn T(*this,P,R.FRandRange(0,360));Trunk(FVector(-330,0,24),FVector(330,0,30),29,19,true);Model(TEXT("roots"),FVector(-360,0,0),90,.62f,Worn());for(int k=0;k<9;k++)Trunk(FVector(-80+k*46,0,30),FVector(-50+k*48,R.FRandRange(-120,120),R.FRandRange(30,130)),5,2,true);Solid(FVector(0,0,22),FVector(650,44,44),0,TEXT("Wood"));Embers(FVector(-120,30,0),160,7,k_(P));}
 }
 static bool k_(const FVector& P){return P.X<0;}
 // Pines as the fire left them: green in the west, scorched along the line, bare black poles to the east.
 void Forest(){
  R.Initialize(9001);TArray<FTransform> Green[3],Brown[3],Dead[3],Snag,Broken,Stump,Lying;
  for(int i=0;i<3400;i++){
   const double E=i<2100?Edge-140:Edge+3000;const FVector P(R.FRandRange(-E,E),R.FRandRange(-E,E),0);const double Reach=FMath::Max(FMath::Abs(P.X),FMath::Abs(P.Y));const bool Out=Reach>Edge;const float K=R.FRand(),S=R.FRandRange(.75f,1.3f),Turn=R.FRandRange(0,360),Tilt=R.FRandRange(-4,4),Roll=R.FRandRange(-4,4),Chance=R.FRand();const int V=R.RandRange(0,2);if(i>=2100&&(!Out||Reach<Edge+420))continue;
   bool Free=FVector2D(P).Size()>1050;for(const auto& C:Clear)Free&=!C.Has(P.X,P.Y,Out?0:110);for(const auto& C:Pits)Free&=!C.Has(P.X,P.Y,120);if(!Free)continue;
   // Thin near the paths, thick towards the rim and where the fire never took hold. Groves, not an even scatter.
   const double Far=Reach/Edge,B=Burn(P.X,P.Y),Grove=double(Rough(P.X+77,P.Y,900));if(!Out&&Chance>(.13+.52*FMath::Pow(Far,3.))*(1.25-.35*B)*(1+1.3*Grove))continue;
   const FTransform T(FRotator(Tilt,Turn,Roll),P+FVector(0,0,Out?260:-8),FVector(S,S,S*(1+.2f*(K-.5f))));
   if(!Out&&K<.10+.20*B){Stump.Add(T);Solid(P+FVector(0,0,24),FVector(64*S,64*S,48),0,TEXT("Wood"));if(B>.35){FOwn Own(*this,P);if(R.FRand()<.4f)Embers(P+FVector(0,0,44),56,7,R.FRand()<.25f);}continue;}
   if(!Out)Solid(P+FVector(0,0,150),FVector(44*S,44*S,300),0,TEXT("Wood"));
   if(B>.42&&K>.58){(K>.80?Snag:Broken).Add(T);if(!Out&&K>.93){FTransform L=T;L.SetRotation(FRotator(0,Turn+40,0).Quaternion());L.SetLocation(P+FVector(0,0,0));Lying.Add(L);}}
   else (B<.30?Green:B<.55?Brown:Dead)[V].Add(T);
   if(!Out&&B>.3){FOwn Own(*this,P);if(R.FRand()<.7f)Stain(GSoot,P+FVector(0,0,1),210,190,R.FRandRange(0,360),FColor(8,7,7));if(R.FRand()<.12f)Embers(P,130,8,false);}
  }
  if(!Blind&&!Baking()){
   const auto Meshes=BlackwoodPineMeshes();auto Mat=[](const TCHAR* N){return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Night/Props/M_%s.M_%s"),N,N),nullptr,LOAD_NoWarn);};auto Bark=Mat(TEXT("BurntBark")),Thin=Mat(TEXT("NeedlesDead")),Rusty2=Mat(TEXT("NeedlesScorched"));
   if(Meshes.Num()==3)for(int V=0;V<3;V++)for(int G=0;G<3;G++){const auto& Set=G==0?Green[V]:G==1?Brown[V]:Dead[V];if(Set.IsEmpty())continue;auto H=NewObject<UInstancedStaticMeshComponent>(Field);H->SetupAttachment(Root);H->SetStaticMesh(Meshes[V]);H->SetCollisionEnabled(ECollisionEnabled::NoCollision);H->ShadowCacheInvalidationBehavior=EShadowCacheInvalidationBehavior::Static;
    if(G)for(int m=0;m<Meshes[V]->GetStaticMaterials().Num();m++){const auto M=Meshes[V]->GetMaterial(m);const bool Needles=M&&M->GetName().Contains(TEXT("Needles"));if(auto N=Needles?(G==1?Rusty2:Thin):G==2?Bark:nullptr)H->SetMaterial(m,N);}
    H->RegisterComponent();const FBox Bb=Meshes[V]->GetBoundingBox();TArray<FTransform> Put;for(auto T:Set){const double K=1080/Bb.GetSize().Z;T.SetScale3D(T.GetScale3D()*K);T.AddToTranslation(FVector(0,0,-Bb.Min.Z*T.GetScale3D().Z));Put.Add(T);}H->AddInstances(Put,false);}
  }
  const FColor Coal(66,61,58);
  Crowd(Snag,0,true,[&](){Trunk(FVector(0,0,-20),FVector(18,8,900),26,9,true,Coal);for(int i=0;i<16;i++){const float Z=230+i*40,A=R.FRandRange(0,6.28f),L=R.FRandRange(40,150)*(1.25f-Z/1000);Trunk(FVector(Z*.02f,Z*.009f,Z),FVector(FMath::Cos(A)*L,FMath::Sin(A)*L,Z+R.FRandRange(-40,20)),5,1.6f,true,Coal);}});
  Crowd(Broken,0,true,[&](){Trunk(FVector(0,0,-20),FVector(6,3,380),30,21,true,Coal);for(int i=0;i<4;i++){const float Z=170+i*50,A=R.FRandRange(0,6.28f);Trunk(FVector(0,0,Z),FVector(FMath::Cos(A)*70,FMath::Sin(A)*70,Z+10),6,2,true,Coal);}});
  Crowd(Lying,0,true,[&](){Trunk(FVector(70,20,20),FVector(690,110,16),20,8,true,Coal);for(int i=0;i<7;i++)Trunk(FVector(180+i*66,40+i*9,20),FVector(230+i*66,40+i*9+R.FRandRange(-110,110),R.FRandRange(10,90)),4,1.4f,true,Coal);});
  for(const auto& T:Stump){FTransform S=T;const bool Two=int(FMath::Abs(T.GetLocation().X))%2!=0;const FVector P=S.GetLocation();Model(Two?TEXT("stump"):TEXT("stump_b"),FVector(P.X,P.Y,-6),float(S.Rotator().Yaw),.62f*float(S.GetScale3D().X),Burn(P.X,P.Y)>.4?FColor(92,82,76):FColor::White);}
  int All=Snag.Num()+Broken.Num();for(int V=0;V<3;V++)All+=Green[V].Num()+Brown[V].Num()+Dead[V].Num();UE_LOG(LogTemp,Display,TEXT("PINEWOOD trees %d, stumps %d"),All,Stump.Num());
 }
 // Ground whose look follows the burn: needles and moss in the west, charcoal and wet ash in the east.
 void Floor(double E){
  if(Blind)return;const double S=245;for(double X=-E;X<E-1;X+=S)for(double Y=-E;Y<E-1;Y+=S)for(const auto& P:Minus({{X,Y,FMath::Min(X+S,E),FMath::Min(Y+S,E)}},Pits)){
   FBatch& O=Bin(TAsh,FVector(X,Y,0));const int J=O.P.Num();for(const FVector2D& Q:{FVector2D(P.X0,P.Y0),FVector2D(P.X1,P.Y0),FVector2D(P.X1,P.Y1),FVector2D(P.X0,P.Y1)}){O.P.Add(FVector(Q.X,Q.Y,0));O.N.Add(FVector::UpVector);FColor C(142,139,137);C.A=uint8(255*Burn(Q.X,Q.Y));O.C.Add(C);O.UV.Add(Q/300);}O.I.Append({J,J+2,J+1,J,J+3,J+2});Vertices+=4;}
 }
 void Land(){
  const double E=Edge+300;Floor(E);for(double X=-E;X<E-1;X+=2450)Earth({X,-E,FMath::Min(X+2450,E),E},0,X>-1500?TEXT("Ash"):TEXT("Dirt"));
  R.Initialize(77);for(int i=0;i<620;i++){const FVector P(R.FRandRange(-Edge,Edge),R.FRandRange(-Edge,Edge),1.2f);const float S=R.FRandRange(260,680),Yaw=R.FRandRange(0,360);bool Hole=false;for(const auto& C:Pits)Hole|=C.Has(P.X,P.Y,220);if(Hole)continue;const double B=Burn(P.X,P.Y);
   if(B>.4){Stain(i%4==0?GSoot:GAsh,P,S,S*.7f,Yaw,i%4==0?FColor(8,7,7):FColor(21,20,19));if(i%3==0)Drop(LSplinter,P,1.2f);if(i%11==0)Drop(LBone,P);if(i%6==0)Embers(P,170,9,false);}
   else{Stain(GDirt,P,S,S*.7f,Yaw,FColor(20,17,12));if(i%3)Drop(i%2?LWeed:LLeaf,P,1.2f);}}
  // Beds of coals where whole trees went down, and roots burnt out of the ground.
  for(const FVector& P:{FVector(1500,300,0),FVector(3900,-300,0),FVector(3700,2300,0),FVector(1750,3700,0),FVector(420,1350,0),FVector(2600,-3900,0),FVector(3950,-3200,0)}){FOwn Own(*this,P);Stain(GSoot,P+FVector(0,0,1),560,460,R.FRandRange(0,360),FColor(6,5,5));Embers(P,360,46,true);Model(R.FRand()<.5f?TEXT("roots_flat"):TEXT("roots"),P+FVector(60,0,-10),R.FRandRange(0,360),.7f,FColor(70,62,58));for(int k=0;k<5;k++)Model(R.FRand()<.5f?TEXT("branch_a"):TEXT("branch_b"),P+FVector(R.FRandRange(-160,160),R.FRandRange(-160,160),1),R.FRandRange(0,360),1.2f,FColor(80,72,68));Noise(FAtmosphere::Fire,P+FVector(0,0,40));}
  for(const FVector& P:{FVector(-3300,1000,0),FVector(-1500,3300,0),FVector(-3900,2300,0),FVector(-3600,-3300,0),FVector(-2700,-3900,0),FVector(-4200,4000,0)}){FOwn Own(*this,P);static const TCHAR* Moss[]={TEXT("moss_a"),TEXT("moss_b"),TEXT("moss_c"),TEXT("moss_d")};Prop(Any(Moss),P,R.FRandRange(0,360),.8f,Worn(),TEXT("Stone"),.72f);for(int k=0;k<3;k++)Model(R.FRand()<.5f?TEXT("bark"):TEXT("branch_a"),P+FVector(R.FRandRange(-260,260),R.FRandRange(-260,260),0),R.FRandRange(0,360),1,Worn());}
  // The road in from the south gate, past the exit, to the yard.
  for(double Y=-Edge;Y<-900;Y+=240){const double X=-1900+FMath::Sin(Y*.0011)*160;Stain(GTyre,FVector(X+300,Y,1.6),260,420,R.FRandRange(-6,6),FColor(14,11,9));}
 }
 void Make(){
  SootOn=.55f;Rusted=.6f;Grubby=.5f;
  Field->Entries.Append({FVector(-4200,3900,0),FVector(4200,3900,0),FVector(4200,-4100,0),FVector(-4200,-4000,0),FVector(0,-4300,0),FVector(0,4300,0)});
  const FTownRect Q{-4300,-1250,-2300,450};Clear={{-1150,1250,1150,3400},{-1300,-3700,1300,-1850},{2300,-600,3100,1900},{-2750,1050,-1700,1950},{2150,2300,3300,3100},{1200,-1500,2500,-800},{-2150,-4500,-950,-800},{2100,-3100,3800,-1900},{-2150,650,-1300,1100},{Q.X0-60,Q.Y0-60,Q.X1+60,Q.Y1+60}};
  R.Initialize(31);{FTurn T(*this,FVector(0,2750,0),0);Lodge();}R.Initialize(32);{FTurn T(*this,FVector(0,-3030,0),180);Sawmill();}R.Initialize(33);Lookout(FVector(-3500,3400,0));
  Pit(Q);Tunnels(Q);R.Initialize(34);Quarry(Q);Decline(FVector(2342,-2500,0),0,240,Deep,TRock,FColor(108,98,88));Headframe(FVector(3230,-2500,0));
  Bunkhouse(FVector(2700,1450,0),3,2);Bunkhouse(FVector(2700,440,0),5,1);Bunkhouse(FVector(2700,-500,0),7,2);
  R.Initialize(35);{FTurn T(*this,FVector(-2220,1500,0),0);FBuild B;B.W=920;B.D=640;B.Levels=2;B.Hand=1;Burnt(B);B.S.To=FColor(120,128,112);B.Rooms[0]=ROffice;B.Rooms[1]=RCamp;B.Ways[0][0].Add({-60,176,0,226,WayDoor});B.Ways[2][0].Add({-334,174,0,226,WayBreach});B.Ways[1][0].Add({-110,174,0,226,WayDoor});B.Ways[0][1].Add({-200,150,45,238,WayBroken});Structure(B);Scorch(B);FTurn Front(*this,FVector(0,-B.D*.5,0),0);Box(TWood,FVector(120,-10,272),FVector(460,12,50),FColor(54,66,44));Words(FVector(120,-20,272),TEXT("RANGER STATION"),36,FColor(214,196,150));}
  R.Initialize(36);{FTurn T(*this,FVector(2720,2720,0),0);FBuild B;B.W=1040;B.D=620;B.Levels=1;Burnt(B);B.Roof=2;B.Rooms[0]=RMess;B.Ways[0][0].Add({-200,360,0,290,WayGone});B.Ways[2][0].Add({260,176,0,226,WayDoor});B.Ways[1][0].Add({0,176,0,226,WayBreach});B.Hatches.Add({-420,-250,-60,120});Structure(B);Scorch(B);Charred(B.W,B.D,304,260);Embers(FVector(-240,-60,5),300,24,true);FTurn Front(*this,FVector(0,-B.D*.5,0),0);Words(FVector(250,-14,250),TEXT("COOKHOUSE"),34,FColor(200,176,136));}
  Clear.Add(PineGrounds());StopPinewood();Yard();Land();Forest();Rim(Edge,TRock,FColor(132,122,114),880,TAsh,FColor(86,80,74));Finish();
 }
};
static void BuildPinewood(AField* Field){const double Start=FPlatformTime::Seconds();FPinewoodBuilder B;B.Field=Field;B.Root=Field->GetRootComponent();B.Air=Field->Air;TownRooms.Reset();B.Make();UE_LOG(LogTemp,Display,TEXT("PINEWOOD camp built in %.2fs"),FPlatformTime::Seconds()-Start);}
