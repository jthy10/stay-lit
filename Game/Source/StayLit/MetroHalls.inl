// Mezzanine, concourse and the buried street exits. Included by MetroTerminal.inl.
//
// Furniture here faces -Y in its own frame, like the walls it stands against. Whatever a survivor
// could climb is either low enough to be reached from the floor or too tall to get on to.
struct FMetroHalls:FMetroVault {
 static constexpr float HallE=-3330,HallMid=-263,HallLong=2026,Spring=500,Crown=690;
 static bool Have(const TCHAR* Name){return PropSizes().Contains(Name);}
 FSkin Tile(FColor In=FColor(150,148,132)) const{FSkin S;S.Out=TSubway;S.In=TPeel;S.To=White;S.Ti=In;S.Trim=Dry;S.Frame=Post;S.Age=.75f;return S;}

 // Furniture is random and solid. A server draws nothing and so uses up fewer random numbers on the
 // way here; starting afresh from the room's own place keeps it and every player agreed.
 void Furnish(const FTownRect& A,int Room,TArray<FTownRect> Keep,int Most){R.Initialize(FMath::RoundToInt32(A.X0*7+A.Y0*3)+Room*977);Dress(A,Room,MoveTemp(Keep),Most);}

 // ---- walls and signs ----------------------------------------------------------
 // A course of coloured tile along a wall, left out where the openings are.
 void Course(float L,float Z,float H,FColor C,const TArray<FGap>& Gaps={},float Out=2){
  TArray<FTownRect> Cuts;for(const auto& G:Gaps)if(Z+H*.5f>G.Z0&&Z-H*.5f<G.Z1)Cuts.Add({G.X-G.W*.5,-1,G.X+G.W*.5,1});
  for(const auto& P:Minus({{-L*.5,-1,L*.5,1}},Cuts))for(double X=P.X0;X<P.X1-1;X+=1200){const double E=FMath::Min(P.X1,X+1200);Box(TSubway,FVector((X+E)*.5,-Out*.5,Z),FVector(E-X,Out,H),Shade(C,.9f,1.06f),220,FRotator::ZeroRotator,8);}
 }
 // The colours of a platform along a tiled wall: skirting, two thin lines and the band between them.
 void Bands(float L,FColor C,const TArray<FGap>& Gaps,float Z=236){Course(L,9,18,Mix(C,.6f),Gaps,3);Course(L,Z-19,5,Buff,Gaps);Course(L,Z,30,C,Gaps);Course(L,Z+19,5,Buff,Gaps);}
 // A name in mosaic.
 void Plaque(FVector P,const TCHAR* Text,float Size,FColor Field_,FColor Ink){
  FTurn T(*this,P,0);const float W=WordWidth(Text,Size)+Size*1.6f,H=Size*1.9f;Box(TSubway,FVector(0,-3,0),FVector(W+16,6,H+16),Mix(Ink,.8f),90);Box(TSubway,FVector(0,-5,0),FVector(W+4,6,H+4),Oxblood,70);Box(TSubway,FVector(0,-6,0),FVector(W,7,H),Field_,60);
  Words(FVector(0,-10,0),Text,Size,Ink);Grime(GStreak,R.FRandRange(-.3f,.3f)*W,-H*.3f,W*.4f,H*1.4f,Streak,11);
 }
 // A black sign on two rods with a line's colour on a disc.
 void Hung(FVector P,float Yaw,const TCHAR* Text,FColor C,float Up,bool Lit_=false,float Tip=0){
  FTurn T(*this,P,Yaw);TGuardValue<int> G(Band,1);const float S=24,W=WordWidth(Text,S)+96;for(int e:{-1,1})Tube(TMetal,FVector(e*W*.38f,0,14),FVector(e*W*.38f,0,Up),1.2f,1.2f,5,FColor(40,40,40),false);
  const FRotator Q(Tip,0,0);Box(TMetal,FVector::ZeroVector,FVector(W,11,38),FColor(20,21,22),200,Q);for(int f:{-1,1}){FTurn S2(*this,FVector::ZeroVector,f<0?0:180);const FRotator Q2(f<0?Tip:-Tip,0,0);Box(TPlaster,Q2.RotateVector(FVector(0,-6,14)),FVector(W-4,1,2.4f),White,120,Q2);
   const FVector D=Q2.RotateVector(FVector(-W*.5f+24,-6,-3));Tube(TPlaster,D,D-FVector(0,1.2f,0),11,11,18,Lit_?C:Mix(C,.6f));if(FMath::Abs(Tip)<3)Words(FVector(16,-6.6f,-4),Text,S,FColor(224,220,204),0,Lit_?SLit:SPaint);Grime(GStreak,R.FRandRange(-40,40),-4,90,34,Streak,7);}
 }
 // A twin tube on the ceiling. State: 0 dead, 1 steady, 2 and up the ways it can fail.
 void Strip(FVector P,float Yaw,int State,float Power=3400,float Radius=1050,FColor C=FColor(214,232,220),float Tip=0){
  FTurn T(*this,P,Yaw);TGuardValue<int> G(Band,1);const FRotator Q(Tip,0,0);
  Swing(FVector::ZeroVector,0,Tip?2.2f:.3f,.6f,[&](){for(int e:{-1,1})Tube(TMetal,FVector(e*58,0,0),FVector(e*58,0,-20+e*FMath::Sin(FMath::DegreesToRadians(Tip))*58),1,1,4,FColor(44,44,42),false);Box(TMetal,FVector(0,0,-24),FVector(150,26,9),FColor(124,126,118),160,Q);for(int e:{-1,1})Box(State?TGlow:TGlass,FVector(0,e*7,-31),FVector(140,4,4),State?Mix(C,.8f):FColor(44,47,46),160,Q);});
  if(State){Light(FVector(0,0,-62),C,Radius,Power,.3f,State-1);if(State>1)Noise(FAtmosphere::Buzz,FVector(0,0,-50));}
 }
 // A plate girder, sunk a little into the roof it carries.
 void Girder(FVector A,FVector B,FColor C){const FVector D=B-A;const FRotator Q=D.Rotation();const float L=D.Size();const FVector M=(A+B)*.5;Box(TRust,M,FVector(L,5,30),C,220,Q);for(int e:{-1,1})Box(TRust,M+FVector(0,0,e*14),FVector(L,20,4),Mix(C,.9f),220,Q);}
 // Riveted steel post, the same as on the platforms.
 void Pillar(FVector P,float H){
  FTurn T(*this,P,0);const FColor C=Shade(Post,.85f);Box(TRust,FVector(0,0,H*.5f),FVector(7,28,H),C,200);for(int e:{-1,1})Box(TRust,FVector(0,e*14,H*.5f),FVector(28,4,H),C,200);Box(TConcrete,FVector(0,0,9),FVector(46,46,18),Damp,160,FRotator::ZeroRotator,16);
  for(int a:{-1,1})for(int b:{-1,1})for(float Z=34;Z<H-20;Z+=44)Tube(TRust,FVector(a*9,b*16,Z),FVector(a*9,b*18,Z),1.8f,1.1f,5,Mix(C,.8f));Box(TMetal,FVector(0,0,150),FVector(33,37,26),FColor(196,188,160),160);{FTurn W(*this,FVector(0,-19,150),0);Words(FVector::ZeroVector,TEXT("HARROW ST"),9.5f,FColor(24,26,26));}
  Solid(FVector(0,0,H*.5f),FVector(34,36,H),0,TEXT("Metal"));if(R.FRand()<.6f)Stain(GRust,FVector::ZeroVector,120,110,R.FRandRange(0,360),Rusty);
 }

 // ---- things you pay at ----------------------------------------------------------
 // One turnstile: people pass along Y. Closed to anyone who will not vault it.
 void Stile(FVector P,bool Broken){
  FTurn T(*this,P,0);Solid(FVector(0,0,50),FVector(30,114,100),0,TEXT("Metal"));const FColor C=Shade(Stainless,.72f);
  if(Have(TEXT("turnstile")))Model(TEXT("turnstile"),FVector(Broken?-28:28,0,0),Broken?180:0,1,Worn());
  else{Box(TMetal,FVector(0,0,46),FVector(26,104,92),C,140);Box(TMetal,FVector(0,0,96),FVector(30,112,8),Mix(C,.8f),140);Box(TMetal,FVector(0,-50,60),FVector(22,6,40),FColor(34,36,38),100);
   for(int k=0;k<3;k++)if(!Broken||k){const float A=k*2*PI/3+(Broken?.7f:.0f);Tube(TMetal,FVector(15,0,82),FVector(15+34*FMath::Max(.25f,FMath::Abs(FMath::Cos(A))),FMath::Sin(A)*26,82-(k?22:0)),2.2f,2.2f,8,Stainless);}}
  if(Have(TEXT("turnstile")))return;
  Box(TGlow,FVector(0,-55.6f,78),FVector(9,1.5f,5),Broken?FColor(150,18,10):FColor(20,90,36));if(R.FRand()<.4f)Grime(GRust,0,40,28,60,Rusty,58);
 }
 // Bars from the floor to over head height.
 void Bars(float X0,float X1,float H=206){
  const FColor C=Shade(FColor(74,84,78),.7f);for(float Z:{10.f,H*.5f,H})Box(TRust,FVector((X0+X1)*.5f,0,Z),FVector(X1-X0,5,5),C,160);for(float X=X0+4;X<X1;X+=13)Tube(TRust,FVector(X,0,0),FVector(X,0,H+9),1.3f,1.1f,5,C,false);TGuardValue<bool> Gappy(Seethrough,true);Solid(FVector((X0+X1)*.5f,0,H*.5f+4),FVector(X1-X0,8,H+8),0,TEXT("Metal"));
 }
 // A fare line along X. T a turnstile, F a run of bars, G a wide service gate somebody forced.
 static float LineLong(const char* Plan){float L=0;for(;*Plan;Plan++)L+=*Plan=='T'?86:*Plan=='G'?290:150;return L;}
 void FareLine(FVector P,float Yaw,const char* Plan){
  FTurn T(*this,P,Yaw);TGuardValue<int> G(Band,1);float X=-LineLong(Plan)*.5f;int k=0;
  for(;*Plan;Plan++,k++){
   if(*Plan=='T'){Stile(FVector(X+43,0,0),R.FRand()<.4f);X+=86;}
   else if(*Plan=='F'){Bars(X,X+150);if(R.FRand()<.5f)Grime(GRust,X+75,60,120,120,Rusty,4);X+=150;}
   else{const FColor C=Shade(FColor(150,60,40),.6f);for(int e:{0,1}){Box(TRust,FVector(X+e*290+(e?-5:5),0,108),FVector(10,12,216),Mix(C,.6f),160);Solid(FVector(X+e*290+(e?-5:5),0,108),FVector(10,14,216),0,TEXT("Metal"));}
    Box(TRust,FVector(X+145,0,222),FVector(290,12,14),Mix(C,.6f),160);
    // One leaf folded back against the bars, the other torn off and trodden flat.
    {FTurn L(*this,FVector(X+12,-8,0),-97);for(float Z:{14.f,100.f,196.f})Box(TRust,FVector(62,0,Z),FVector(124,4,6),C,160);for(int b=0;b<9;b++)Tube(TRust,FVector(6+b*14,0,14),FVector(6+b*14+(b>5?7:0),(b>5?6:0),196),1.3f,1.3f,5,C,false);}
    {FTurn L(*this,FVector(X+196,R.FRandRange(60,96),4),R.FRandRange(-24,24));for(float Y:{-90.f,0.f,90.f})Box(TRust,FVector(0,Y,1),FVector(126,6,4),C,160);for(int b=0;b<9;b++)Tube(TRust,FVector(-58+b*14.5f,-90,1),FVector(-58+b*14.5f+R.FRandRange(-5,5),90,1.5f),1.3f,1.3f,5,C,false);}
    Stain(R.FRand()<.6f?GDrag:GBlood,FVector(X+145,20,.6f),170,280,R.FRandRange(-20,20),Gore);Drop(LShard,FVector(X+110,-60,.6f));X+=290;}
  }
 }
 // The clerk's cage: 240 wide, 180 deep.
 void Booth(FVector P,float Yaw,const TCHAR* Name,bool Lamp_){
  FTurn T(*this,P,Yaw);TGuardValue<int> G(Band,1);Solid(FVector(0,0,125),FVector(240,180,250),0,TEXT("Metal"));const FColor C=Shade(Post,.9f);
  if(Have(TEXT("token_booth")))Model(TEXT("token_booth"),FVector::ZeroVector,180,1,Worn());
  else{Box(TPlaster,FVector(0,0,50),FVector(236,176,100),C,160,FRotator::ZeroRotator,16);Box(TWood,FVector(0,-92,104),FVector(236,34,7),FColor(92,70,50),140);Box(TMetal,FVector(0,0,241),FVector(252,192,18),Mix(C,.8f),180);for(int a:{-1,1})for(int b:{-1,1})Box(TMetal,FVector(a*113,b*83,170),FVector(9,9,124),Mix(C,.8f),120);
   for(int s=0;s<4;s++){FTurn W(*this,FacePoint(s,232,172),FaceYaw(s));const float L=s%2?164.f:218.f;Quad(TGlass,FVector(-L*.5f,0,108),FVector(L*.5f,0,108),FVector(L*.5f,0,230),FVector(-L*.5f,0,230),FColor(60,74,70),200);Box(TMetal,FVector(0,-1,170),FVector(5,5,122),Mix(C,.8f),120);if(s==0){Shards(-54,112,226,96,9);Box(TMetal,FVector(54,-3,122),FVector(40,4,14),FColor(30,30,30));}}
   Model(TEXT("chair"),FVector(30,20,12),200,1,Worn());}
  if(!Have(TEXT("token_booth"))){FTurn W(*this,FVector(0,-99,241),0);Box(TMetal,FVector(0,-1,4),FVector(214,5,34),FColor(20,21,22));Words(FVector(0,-4.2f,4),Name,24,FColor(232,206,140),0,Lamp_?SLit:SPaint);Grime(GStreak,40,-60,120,120,Streak,.5f);}
  if(Lamp_)Light(FVector(0,-10,206),Tungsten,520,1700,.4f,3);Drop(LPaper,FVector(-40,-140,.6f));Drop(LShard,FVector(30,-130,.6f));
 }
 void Machine(FVector P,float Yaw,bool Alive){
  FTurn T(*this,P,Yaw);TGuardValue<int> G(Band,1);Solid(FVector(0,-35,95),FVector(90,70,190),0,TEXT("Metal"));Solid(FVector(0,-35,255),FVector(90,70,130),0,TEXT("Metal"));
  if(Have(TEXT("ticket_machine")))Model(TEXT("ticket_machine"),FVector(0,-35,0),180,1,Worn());
  else{Box(TMetal,FVector(0,-35,95),FVector(88,68,190),Shade(FColor(118,128,130),.7f),160,FRotator::ZeroRotator,16);Box(TMetal,FVector(0,-70,168),FVector(88,4,36),Green);Box(TMetal,FVector(12,-71,60),FVector(30,5,16),FColor(20,20,20));for(int k=0;k<9;k++)Box(TMetal,FVector(-30+k%3*9,-70.5f,96+k/3*9),FVector(6,3,6),FColor(188,184,170));}
  if(Have(TEXT("ticket_machine"))){if(Alive)Light(FVector(-13,-96,132),FColor(120,220,170),260,420,.2f,3);Drop(LPaper,FVector(20,-112,.6f),.8f);return;}
  Box(Alive?TGlow:TGlass,FVector(12,-71,124),FVector(38,3,28),Alive?FColor(26,60,50):FColor(24,28,28));Words(FVector(0,-73,168),TEXT("TICKETS"),15,FColor(226,214,180));if(R.FRand()<.5f)Grime(GStreak,0,90,80,150,Streak,73);if(R.FRand()<.5f)Shards(12,112,138,34,5);Drop(LPaper,FVector(R.FRandRange(-30,30),-110,.6f),.8f);
 }
 void Vend(FVector P,float Yaw,FColor C,const TCHAR* Name){
  FTurn T(*this,P,Yaw);TGuardValue<int> G(Band,1);Solid(FVector(0,-40,92),FVector(95,80,184),0,TEXT("Metal"));Solid(FVector(0,-40,252),FVector(95,80,136),0,TEXT("Metal"));
  if(Have(TEXT("vending")))Model(TEXT("vending"),FVector(0,-40,0),180,1,Worn());
  else{Box(TMetal,FVector(0,-40,92),FVector(93,78,184),Shade(C,.8f),160,FRotator::ZeroRotator,16);Box(TGlass,FVector(-12,-80,108),FVector(58,3,120),FColor(26,32,34));for(int k=0;k<4;k++){Box(TMetal,FVector(-12,-78,62+k*28),FVector(56,5,2),FColor(90,92,90));for(int i=0;i<5;i++)if(R.FRand()<.45f)Tube(TMetal,FVector(-34+i*11,-80,63+k*28),FVector(-34+i*11,-80,75+k*28),3.4f,3.4f,7,Shade(i%2?FColor(170,60,40):FColor(60,110,130),.7f));}Box(TMetal,FVector(-8,-81,30),FVector(54,4,18),FColor(16,16,16));}
  if(!Have(TEXT("vending")))Words(FVector(0,-83,176),Name,13,FColor(232,226,204));Drop(LCans,FVector(20,-120,.6f));if(R.FRand()<.6f)Drop(LShard,FVector(-10,-110,.6f));
 }
 void Seat(FVector P,float Yaw){
  FTurn T(*this,P,Yaw);TGuardValue<int> G(Band,1);Solid(FVector(0,-28,30),FVector(236,54,60),0,TEXT("Wood"));if(Have(TEXT("subway_bench"))){Model(TEXT("subway_bench"),FVector(0,-28,0),180,1,Worn());return;}
  const FColor C=Shade(FColor(128,96,66),.65f);for(int k=0;k<4;k++)Box(TWood,FVector(0,-10-k*12,45),FVector(236,10,5),Shade(C,.8f),140);for(int k=0;k<3;k++)Box(TWood,FVector(0,-3,58+k*13),FVector(236,4,10),Shade(C,.8f),140,FRotator(0,0,6));for(int e=-2;e<=2;e++){Box(TWood,FVector(e*56,-28,24),FVector(6,46,48),Mix(C,.7f),130);Box(TMetal,FVector(e*56,-28,60),FVector(4,44,5),FColor(60,62,60));}
 }
 void MapCase(FVector P,float Yaw){
  FTurn T(*this,P,Yaw);TGuardValue<int> G(Band,1);if(Have(TEXT("route_map_case"))){Model(TEXT("route_map_case"),FVector(0,-6,PropSize(TEXT("route_map_case")).Z>200?0:70),180,1,Worn());return;}
  Box(TMetal,FVector(0,-4,145),FVector(128,8,150),FColor(52,58,56));Quad(TPlaster,FVector(-58,-9,76),FVector(58,-9,76),FVector(58,-9,214),FVector(-58,-9,214),FColor(186,178,150),120);Words(FVector(0,-10,204),TEXT("YOU ARE HERE"),10,FColor(150,30,22));
  const FVector2D N[3][5]={{{-50,100},{-20,130},{4,140},{30,150},{52,190}},{{-48,180},{-20,164},{4,140},{26,120},{50,96}},{{4,86},{2,112},{4,140},{-8,168},{-4,194}}};const FColor L[3]={Oxblood,Green,Navy};for(int k=0;k<3;k++)for(int i=0;i<5;i++){const FVector A(N[k][i].X,-10,N[k][i].Y);if(i<4)Tube(TPlaster,A,FVector(N[k][i+1].X,-10,N[k][i+1].Y),1.4f,1.4f,4,Mix(L[k],1.4f),false);Tube(TPlaster,A,A-FVector(0,1,0),3,3,8,i==2?FColor(200,40,24):FColor(230,226,210));}
  Grime(GArt+ANoExit,10,140,90,90,FColor(150,20,14),11);Shards(0,80,210,112,8);
 }
 void Poster(float X,float Z,FColor C,const TCHAR* A,const TCHAR* B_){
  TGuardValue<int> G(Band,1);Box(TMetal,FVector(X,-3,Z),FVector(132,6,186),FColor(70,74,70));Quad(TPlaster,FVector(X-60,-7,Z-86),FVector(X+60,-7,Z-86),FVector(X+60,-7,Z+86),FVector(X-60,-7,Z+86),C,140);Quad(TPlaster,FVector(X-60,-7.4f,Z-34),FVector(X+60,-7.4f,Z-52),FVector(X+60,-7.4f,Z-30),FVector(X-60,-7.4f,Z-12),Mix(Buff,.9f),140);
  Words(FVector(X,-8.2f,Z+44),A,17,FColor(226,216,188));Words(FVector(X,-8.2f,Z+18),B_,12,FColor(214,200,160));Grime(GPeel,X+R.FRandRange(-30,30),Z-R.FRandRange(0,50),110,120,FColor(120,114,98),8.6f);if(R.FRand()<.4f)Grime(GArt+(R.FRand()<.5f?AStayLit:AHelp),X,Z-20,116,116,Gore,9);
 }

 // ---- the buried exits ------------------------------------------------------------
 // A bar bent out of broken concrete.
 void Bar(FVector A,FVector D,float L){const FVector S(R.FRandRange(-.5f,.5f),R.FRandRange(-.5f,.5f),R.FRandRange(-.9f,.1f));FVector V=D.GetSafeNormal();for(int k=0;k<3;k++){const FVector E=A+V*L/3;Tube(TRust,A,E,1.5f,1.4f,5,Rusty,k==2);A=E;V=(V+S*.45f).GetSafeNormal();}}
 // A piece of the street or of a floor: P its middle, S its size, reinforcement torn from the lower edge.
 void Wreck(FVector P,FVector S,FRotator Q,bool Road,bool Paint_){
  Box(TConcrete,P,S,Shade(Dry,.75f),260,Q);const FVector N=Q.RotateVector(FVector(0,0,1));if(Road){Box(TAsphalt,P+N*(S.Z*.5f+4),FVector(S.X-14,S.Y-10,9),FColor(64,64,66),240,Q);if(Paint_)for(int e:{-1,1})Box(TPlaster,P+N*(S.Z*.5f+9)+Q.RotateVector(FVector(0,e*9,0)),FVector(S.X-30,9,1.2f),FColor(186,146,44),120,Q);}
  // Broken edges: teeth of concrete and the bars that held it.
  for(int e:{-1,1})for(float Y=-S.Y*.5f+14;Y<S.Y*.5f;Y+=R.FRandRange(22,38)){const float K=R.FRandRange(16,40);Box(TConcrete,P+Q.RotateVector(FVector(e*(S.X*.5f+K*.2f),Y,R.FRandRange(-4,4))),FVector(K,R.FRandRange(18,34),S.Z*R.FRandRange(.5f,.95f)),Shade(Dry,.6f,.95f),200,Q+FRotator(R.FRandRange(-14,14),R.FRandRange(-30,30),R.FRandRange(-14,14)));}
  for(float Y=-S.Y*.42f;Y<S.Y*.45f;Y+=R.FRandRange(24,44))Bar(P+Q.RotateVector(FVector(-S.X*.5f,Y,R.FRandRange(-5,5))),Q.RotateVector(FVector(-1,R.FRandRange(-.3f,.3f),R.FRandRange(-.3f,.2f))),R.FRandRange(46,120));
 }
 // Stairs up to a street that is no longer there. P is the middle of the opening at floor level and
 // the stairs climb along +X. Beyond the first steps one block stops everybody, so nothing in the
 // rubble can be climbed, squeezed past or stood on.
 void Buried(FVector P,float Yaw,float W,float Clear,int Kind,const TCHAR* Street){
  R.Initialize(4060+Kind);
  FTurn T(*this,P,Yaw);const float Foot=70,Toe=W>500?250:158,Up=1/1.27f,L=W>500?1040:780,H=Clear+L*Up+30,Side=Kind%2?-1:1;const FColor C=Kind==0?FColor(158,126,106):Kind==2?FColor(66,50,37):Dry;const int Soil_=TForest;
  Deck(FVector(20,0,-10),FVector(124,W,20));Box(TTile,FVector(20,0,-10.4f),FVector(124,W,20),Mix(White,.62f),180,FRotator::ZeroRotator,31);
  Flight(FVector(Foot,0,0),0,277.5f,W-2,TConcrete,Shade(Dry,.8f),0,false);Solid(FVector((Toe+L)*.5f,0,H*.5f),FVector(L-Toe,W,H),0,TEXT("Stone"));
  for(int s:{-1,1}){FTurn S(*this,FVector(L*.5f-30,s*W*.5f,-20),s>0?0:180);WallRun(L+62,H,{},Tile(),4);
   const float A=-s*(L+62)*.5f,B=A+s*44,X0=FMath::Min(A,B),X1=FMath::Max(A,B);Quad(TSubway,FVector(X1,14,0),FVector(X0,14,0),FVector(X0,14,H),FVector(X1,14,H),White,300);} // the end that stands out into the room has a back too
  const auto Roof=[&](double X){return Clear+FMath::Max(0.,X-30)*Up;};const auto Stair=[&](double X){return FMath::Max(0.,X-Foot)*Up;};
  const FRotator Slope(FMath::RadiansToDegrees(FMath::Atan(Up)),0,0);
  {const FVector A(30,0,Clear),Z(L,0,Roof(L));Box(TPeel,(A+Z)*.5+FVector(-8,0,12),FVector((Z-A).Size()+40,W+10,20),FColor(150,146,130),260,Slope);Box(TPeel,FVector(5,0,Clear+10),FVector(74,W,20),FColor(150,146,130),260);Box(TDark,FVector(L+8,0,H*.5f),FVector(16,W+20,H+80),FColor(16,16,18));}
  for(int s:{-1,1})for(const auto& K:{FVector2D(150,34),FVector2D(128,5),FVector2D(172,5)}){const FVector A(Foot-26,s*(W*.5f-1.2f),K.X),Z(L-40,s*(W*.5f-1.2f),K.X+(L-Foot-14)*Up);Box(TSubway,(A+Z)*.5,FVector((Z-A).Size(),K.Y>9?2.4f:4,K.Y),K.Y>9?(Kind==0?Navy:Kind==1?Mustard:Kind==2?Oxblood:Green):Buff,220,Slope);}
  for(int s:{-1,1}){const FVector A(Foot-20,s*(W*.5f-9),88),Z(Foot+330,s*(W*.5f-9),88+350*Up);Tube(TMetal,A,Z,2.6f,2.6f,8,FColor(128,104,62));for(int k=0;k<4;k++){const FVector Q=FMath::Lerp(A,Z,.1+k*.27);Tube(TMetal,Q,Q+FVector(0,s*8,-6),1.4f,1.4f,5,FColor(80,70,52),false);}}
  if(W>500)for(int e:{-1,1}){const FVector A(Foot+4,e*W/6,0),Z(Foot+182,e*W/6,178*Up);Rail(A+FVector(0,0,2),Z+FVector(0,0,2),FColor(104,84,54),TMetal,90);}
  // The slide itself: soil and dust over broken masonry, open at the top on one side.
  const float Seed=float(Kind*417+90);const auto Pile=[&](double X,double Y){const double V=Y/W*Side,D=FMath::Max(0.,X-Toe-26*FMath::Sin(Y*.021+Kind)-18*Rough(Y+Seed,Kind*50,70));const double Z=Stair(X)+D*(1.02-.42*V)+(24*Rough(X+Seed,Y,90)+11*Rough(X*2+Seed,Y*2,46))*FMath::Min(1.,D/60);return FMath::Min(Z,Roof(X)-(V>.08?58*FMath::SmoothStep(.08,.3,V):-20));};
  Drape(Soil_,34,FMath::Max(14,int(W/26)),[&](int i,int j){const double X=Toe-34+(L-Toe+30)*i/34.,Y=(double(j)/FMath::Max(14,int(W/26))-.5)*W;return FVector(X,Y,i==0?Stair(X)-24:Pile(X,Y)-(X<Toe?10:0));},Mix(C,Kind==2?1.f:.8f),260);
  const int Bits=int(W/400*(Kind==2?70:210));for(int i=0;i<Bits;i++){const double K=FMath::Square(R.FRandRange(0,1)),X=Toe+6+K*(L-Toe-190),Y=R.FRandRange(-.48f,.48f)*W;const float S=i%3?R.FRandRange(6,17):R.FRandRange(11,22)+float(K)*R.FRandRange(20,58);const bool Br=Kind==0?R.FRand()<.65f:R.FRand()<.18f;
   Box(Br?TBrick:TConcrete,FVector(X,Y,Pile(X,Y)+S*.12f),FVector(S*R.FRandRange(1.1f,1.9f),S,S*R.FRandRange(.45f,.8f)),Br?Shade(FColor(150,98,78),.55f):Shade(Dry,.55f),200,FRotator(R.FRandRange(-35,35),R.FRandRange(0,180),R.FRandRange(-35,35)));}
  Strew({24,-W*.46,Toe-90,W*.46},.6f,int(W/60),{LRubble,LRubble,LPaper,LShard});for(int i=0;i<int(W/70);i++){const double X=R.FRandRange(Foot+90,Toe-14),Y=R.FRandRange(-.46f,.46f)*W;Box(TConcrete,FVector(X,Y,Stair(X)+12),FVector(R.FRandRange(10,24),R.FRandRange(9,18),R.FRandRange(7,13)),Shade(Dry,.6f),120,FRotator(R.FRandRange(-20,20),R.FRandRange(0,180),R.FRandRange(-20,20)));}
  Stain(GDirt,FVector(20,0,.5f),260,W*1.1f,0,Mix(C,.75f));Stain(GAsh,FVector(-120,R.FRandRange(-40,40),.5f),300,W*.8f,0,Mix(Lime,.5f));
  const auto On=[&](double X,double Y,double Z){return FVector(X,Y,Pile(X,Y)+Z);};
  switch(Kind){
   case 0: // a tenement came down on the stairs: brick, joists and what was in the rooms
    Wreck(On(Toe+150,-60,58),FVector(250,170,24),FRotator(52,-14,9),false,false);Wreck(On(Toe+250,100,60),FVector(230,150,22),FRotator(24,28,-16),false,false);
    for(int i=0;i<9;i++){const double X=Toe+60+i*26,Y=R.FRandRange(-.4f,.4f)*W;Box(TWood,On(X,Y,34),FVector(R.FRandRange(170,320),12,20),Shade(FColor(116,94,70),.55f),160,FRotator(R.FRandRange(10,64),R.FRandRange(-60,60),R.FRandRange(-30,30)));}
    Model(TEXT("bed_iron"),On(Toe+118,74,30),70,1,Worn(),FRotator(12,0,54));Model(TEXT("sofa"),On(Toe+190,-104,34),204,1,Worn(),FRotator(-38,0,12));Model(TEXT("suitcase"),On(Toe+34,-116,6),30,1,Worn(),FRotator(0,0,70));Model(TEXT("tv_wood"),On(Toe+64,26,6),200,1,Worn(),FRotator(-20,0,16));break;
   case 1: // the road gave way under a parked car
    Wreck(On(Toe+210,-96,84),FVector(330,170,26),FRotator(56,8,-12),true,true);Wreck(On(Toe+96,132,26),FVector(170,130,24),FRotator(20,-26,18),true,false);
    Model(TEXT("car_wreck"),FVector(Toe+236,34,Stair(Toe+90)+138),187,1,FColor(150,58,44),FRotator(-41,0,9));Model(TEXT("barrier_striped"),On(Toe+52,-118,8),64,1,Worn(),FRotator(18,0,52));Model(TEXT("hydrant"),On(Toe+36,150,2),0,1,Worn(),FRotator(46,0,38));Model(TEXT("tyre"),On(Toe+16,60,0),0,1,Worn(),FRotator(0,0,84));
    Light(FVector(Toe+70,60,Stair(Toe+70)+130),FColor(255,150,60),420,1500,1.2f,3);break; // its hazard lights have outlived everybody
   case 2: // a burst main washed the bank down
    Wreck(On(Toe+128,74,40),FVector(230,170,24),FRotator(44,-20,14),true,true);Model(TEXT("roots"),On(Toe+92,-60,44),120,.7f,Worn(),FRotator(-34,0,20));Model(TEXT("stump"),On(Toe+70,-116,10),30,.7f,Worn(),FRotator(-52,0,24));
    Boulder(On(Toe+40,20,-20),44,TRock,FColor(120,112,98),TRock,FColor(120,112,98));Boulder(On(Toe+70,-20,-16),34,TRock,FColor(120,112,98),TRock,FColor(120,112,98));Model(TEXT("streetlamp"),On(Toe+66,-128,0),80,.9f,Worn(),FRotator(-30,0,-46));Model(TEXT("bin"),On(Toe+20,132,4),50,1,Worn(),FRotator(0,0,78));
    {const FVector A(Toe+240,196,Stair(Toe+240)+250),Z(Toe+150,60,Stair(Toe+150)+196);Tube(TRust,A,Z,19,19,12,FColor(104,62,40));Tube(TDark,Z,Z+(Z-A).GetSafeNormal()*2,15,15,12,FColor(8,8,8));Pour(Z+FVector(-14,-18,-14),34,Stair(Toe+150)+182-Stair(Toe-10));Noise(FAtmosphere::Drip,FVector(Toe-40,40,60));}
    for(int k=0;k<4;k++)Stain(GPuddle,FVector(-60-k*90,30-k*34,.5f),190,170,k*40,Stale);break;
   default: // the main entrance took the worst of it: the canopy, half the street and a night bus
    Model(TEXT("bus"),FVector(Toe+496,74,Stair(Toe+90)+232),186,1,FColor(168,140,84),FRotator(-29,0,-9));
    Wreck(On(Toe+190,-250,80),FVector(380,230,28),FRotator(46,16,-10),true,true);Wreck(On(Toe+130,318,44),FVector(300,170,26),FRotator(34,-22,16),true,false);Wreck(On(Toe+330,-90,120),FVector(320,240,28),FRotator(62,-6,8),false,false);Wreck(On(Toe+60,-60,12),FVector(170,130,24),FRotator(14,40,-10),true,true);
    for(int k=0;k<5;k++)Girder(On(Toe+40+k*46,-330+k*150,20),On(Toe+280+k*40,-240+k*110,210+k%2*60),Shade(FColor(64,84,74),.7f));
    Model(TEXT("streetlamp"),On(Toe+70,196,4),70,1,Worn(),FRotator(-16,0,-58));Model(TEXT("barrier_striped"),On(Toe+20,-180,2),20,1,Worn(),FRotator(10,0,28));Model(TEXT("bin"),On(Toe+14,372,4),50,1,Worn(),FRotator(0,0,82));Model(TEXT("payphone"),On(Toe+40,-352,10),70,1,Worn(),FRotator(-30,0,40));Model(TEXT("suitcase"),FVector(Foot+30,-250,16),24,1,Worn());Model(TEXT("suitcase_b"),FVector(Foot-40,-290,0),-50,1,Worn(),FRotator(0,0,86));
    {FTurn S(*this,On(Toe+34,120,46),-76);Box(TMetal,FVector::ZeroVector,FVector(230,6,46),Green,200,FRotator(17,0,-24));Words(FRotator(17,0,-24).RotateVector(FVector(0,-4,0)),TEXT("NIGHT SERVICE"),21,White);}
  }
  for(int k=0;k<int(W/55);k++){const double X=Toe+R.FRandRange(20,240),Y=R.FRandRange(-.46f,.46f)*W;Bar(On(X,Y,-4),FVector(R.FRandRange(-1,.1f),R.FRandRange(-.6f,.6f),R.FRandRange(.3f,1)),R.FRandRange(50,130));}
  // What daylight or moonlight is left comes through one slit.
  const double Sy=Side*W*.31;const FVector Slit(L-24,Sy,Roof(L-24)-34);Box(TGlow,Slit,FVector(6,W*.3f,40),FColor(150,176,210));Light(FVector(Toe-70,Sy*.5,Clear*.72f+60),FColor(150,184,232),W>500?900:640,W>500?3600:1900,.8f);
  if(!Blind&&!Baking()&&!Far(At(Slit)))for(int k=0;k<2;k++){const FVector From(L-90,Sy+(k?-34:26),Roof(L-90)-40),To(Foot-60-k*70,Sy*(k?.1:-.35),0);auto B_=Part<USpotLightComponent>(Root,At(From));B_->SetRelativeRotation((At(To)-At(From)).Rotation());B_->SetLightColor(FLinearColor(.62f,.78f,1));B_->SetIntensity(k?52000:90000);B_->SetAttenuationRadius(L*1.9f);B_->SetInnerConeAngle(k?3.f:5.f);B_->SetOuterConeAngle(k?7.f:11.f);B_->SetVolumetricScatteringIntensity(9.f);B_->SetCastShadows(false);B_->MaxDrawDistance=4200;B_->MaxDistanceFadeRange=900;B_->MarkRenderStateDirty();LightCount++;}
  // The sign over the way out, and what people wrote once they had tried it.
  {FTurn S(*this,FVector(-2,0,Clear-17),-90);const float V=FMath::Min(W-60,WordWidth(Street,26)+170);Box(TMetal,FVector(0,-4,0),FVector(V,9,32),FColor(18,20,20));Box(TPlaster,FVector(-V*.5f+52,-9,0),FVector(72,2,24),FColor(150,16,10));Words(FVector(-V*.5f+52,-10.6f,0),TEXT("EXIT"),20,FColor(255,226,200),0,SLit);Words(FVector(46,-9,0),Street,20,FColor(226,222,206),0,SPaint);Light(FVector(-V*.5f+52,-40,-14),Alarm,360,900,.5f,Kind==1?3:0);}
  {FTurn S(*this,FVector(80,Side*-(W*.5f-2.5f),0),Side<0?0:180);Grime(GArt+(Kind==3?ANoExit:Kind==2?AWater:Kind==1?AHelp:AGod),0,Kind==3?230:120,Kind==3?210:124,Kind==3?210:124,Kind==1?Gore:FColor(168,30,18),3);Grime(GHandsOf(Kind),90,190,90,90,Gore,3);}
  Skeleton(FVector(Foot-34,-Side*W*.28,.6f),R.FRandRange(0,360));if(W>500)Shroud(FVector(-70,W*.32f,0),70);Noise(FAtmosphere::Creak,FVector(Toe+60,0,200));Check(FVector(Foot-10,0,0));
 }
 static int GHandsOf(int Kind){return Kind%2?GArt+AHands:GClaw;}

 // ---- the mezzanine ----------------------------------------------------------------
 // A room front along X facing -Y with one doorway and one shop window, name board above.
 void Front(FVector P,float Yaw,float L,float Door_,float Window_,const TCHAR* Name,FColor C,bool Lit_){
  FTurn T(*this,P,Yaw);TArray<FGap> G;G.Add({Door_,176,0,226,WayDoor});if(Window_!=0)G.Add({Window_,250,46,226,WayShop});WallRun(L,320,G,Tile(),0);Course(L,9,18,Mix(C,.6f),G,3);Course(L,272,40,C,G);Course(L,250,5,Buff,G,2.8f);Course(L,294,7,Buff,G,2.8f);
  TGuardValue<int> B2(Band,1);Box(TMetal,FVector(0,-9,262),FVector(L*.72f,16,44),FColor(24,26,26));Words(FVector(0,-18.4f,262),Name,30,Lit_?FColor(255,206,130):FColor(214,204,176),0,Lit_?SLit:SPaint);Grime(GStreak,R.FRandRange(-90,90),230,170,110,Streak,18.5f);
 }
 void Shops(){
  static const TCHAR* Names[]={TEXT("CORNER BOOKS"),TEXT("LUNCH COUNTER"),TEXT("KEYS AND HEELS")};const FColor Cs[]={Oxblood,Green,Navy};
  for(int i=0;i<4;i++){FTurn T(*this,FVector(-690+i*660,1986,0),90);WallRun(328,320,{},Tile(FColor(168,160,138)),0);}
  for(int i=0;i<3;i++){
   const float X=-360+i*660,D=i==1?190.f:-190.f;Front(FVector(X,1800,0),0,660,D,i==1?-110:110,Names[i],Cs[i],i==1);const FTownRect In{X-306.,1826,X+306.,2148};const FTownRect Way{X+D-120.,1820,X+D+120.,2010};
   Box(TWood,FVector(X-12,1986,.6f),FVector(620,324,1.2f),i==1?FColor(120,116,104):FColor(112,92,70),180,FRotator::ZeroRotator,16);
   if(i==1){ // the lunch counter: a bar, six stools and a kitchen nobody closed
    Box(TWood,FVector(X-60,2060,50),FVector(380,46,100),FColor(104,48,40),150,FRotator::ZeroRotator,16);Box(TMetal,FVector(X-60,2054,103),FVector(396,66,6),FColor(160,160,150),150);Solid(FVector(X-60,2092,54),FVector(392,112,108),0,TEXT("Wood"));for(int k=0;k<5;k++)Model(TEXT("barstool"),FVector(X-220+k*76,k==3?1976:2004,k==3?18:0),k*50,1,Worn(),k==3?FRotator(0,0,84):FRotator::ZeroRotator);
    Model(TEXT("till"),FVector(X+80,2070,106),186,.6f,Worn());Model(TEXT("cans"),FVector(X-160,2060,106),20,1,Worn());Model(TEXT("bottles"),FVector(X-60,2066,106),-8,1,Worn());Model(TEXT("stove"),FVector(X-140,2118,0),180,1,Worn());
    {FTurn W(*this,FVector(X-60,2148,0),0);Box(TPlaster,FVector(0,-3,214),FVector(330,5,96),FColor(28,34,30));Words(FVector(0,-7,240),TEXT("SOUP  2.10    PIE  1.75"),17,FColor(214,206,180));Words(FVector(0,-7,208),TEXT("COFFEE  .60  REFILLS FREE"),17,FColor(214,206,180));Words(FVector(0,-7,180),TEXT("NO POWER. HELP YOURSELF."),14,FColor(222,150,80),0,SFresh);}Stain(GPuddle,FVector(X+90,1960,.8f),190,150,20,FColor(24,18,12));
   }else Furnish(In,i?RWorks:RShop,{Way,{X+(i==1?-110.:110.)-130,1820,X+(i==1?-110.:110.)+130,1900}},i?3:5);
   Entry(FVector(X+40,1950,0));Check(FVector(X+D,1930,0));if(i!=1)Strip(FVector(X,1980,318),0,i?3:0,2300,700,Tungsten,i?0:12);else Strip(FVector(X-30,1950,318),0,2,2800,760,Tungsten);
  }
  Cache(FVector(1240,2110,0),1,1);Noise(FAtmosphere::Radio,FVector(300,2060,110));{FTurn T(*this,FVector(-660,1990,0),-90);Grime(GArt+ATally,0,150,190,120,FColor(26,26,24),2);}
 }
 // Toilets and the station master, in the corner without a way out.
 void Rooms(){
  Front(FVector(-2450,-760,0),180,500,-120,0,TEXT("GENTLEMEN"),Navy,false);Front(FVector(-1960,-760,0),180,480,120,0,TEXT("LADIES"),Oxblood,false);Front(FVector(-1480,-760,0),180,480,-120,0,TEXT("STATION MASTER"),Green,true);
  for(float X:{-2200.f,-1720.f,-1240.f}){FTurn T(*this,FVector(X,-1030,0),90);WallRun(490,320,{},Tile(FColor(176,172,156)),0);}
  for(int k=0;k<2;k++){const float X0=k?-2176:-2698,X1=k?-1722:-2202,X=(X0+X1)*.5f;
   Box(TTile,FVector(X,-1030,.6f),FVector(X1-X0,492,1.2f),k?FColor(150,128,116):FColor(120,132,134),90,FRotator::ZeroRotator,16);
   // A row of cubicles against the end wall. Every door is jammed, so nobody can be cornered in one.
   const float N=k?4:3,S=94,W=N*S;{const float E=k?X1-2:X0+4+W;Solid(FVector((X0+4+E)*.5f,-1206,100),FVector(E-X0-4,136,200),0,TEXT("Wood"));if(k)Box(TWood,FVector((X0+4+W+E)*.5f,-1140,106),FVector(E-X0-4-W,6,188),FColor(92,60,52),140);}for(int i=0;i<N;i++){const float Cx=X0+4+S*(i+.5f);const FColor D=Shade(k?FColor(120,70,62):FColor(70,88,96),.75f);Box(TWood,FVector(Cx-S*.5f,-1206,106),FVector(4,138,188),Mix(D,.8f),140);
     if((i+k)%3==1){Box(TDark,FVector(Cx,-1190,100),FVector(S-6,100,180),FColor(9,9,9));FTurn O(*this,FVector(Cx-S*.5f+4,-1138,0),20);Box(TWood,FVector(40,0,104),FVector(80,4,172),D,140);}else Box(TWood,FVector(Cx,-1139,104),FVector(S-8,4,172),D,140,FRotator(i==2?3:0,0,0));Box(TMetal,FVector(Cx+30,-1136,104),FVector(8,4,8),FColor(150,140,110));}
   Box(TWood,FVector(X0+4+W,-1206,106),FVector(4,138,188),FColor(70,70,68),140);
   // Basins under a long mirror.
   {FTurn B2(*this,FVector(k?X1:X0,-960,0),k?-90:90);Solid(FVector(0,-24,46),FVector(250,46,92),0,TEXT("Stone"));for(int i=0;i<3;i++){const float Q=-82+i*82;Soft(TPlaster,FVector(Q,-24,68),FVector(62,44,20),Shade(FColor(180,176,160),.75f),FRotator::ZeroRotator,.35f,0);Tube(TMetal,FVector(Q,-8,86),FVector(Q,-24,98),2,1.6f,7,Stainless);Tube(TMetal,FVector(Q,-14,0),FVector(Q,-14,68),3,3,7,FColor(70,70,66),false);Grime(GRust,Q,46,44,66,Rusty,.9f);}Box(TGlass,FVector(0,-2,150),FVector(246,3,72),FColor(52,60,62));Shards(40,118,184,90,9);Grime(GArt+(k?AMissing:AStayLit),-60,150,84,84,Gore,4.4f);}
   if(!k){FTurn U(*this,FVector(X1,-900,0),-90);for(int i=0;i<3;i++){Soft(TPlaster,FVector(-60+i*62,-16,44),FVector(38,30,66),Shade(FColor(184,180,164),.75f),FRotator::ZeroRotator,.4f,0);Grime(GRust,-60+i*62,30,34,50,Rusty,.9f);}Solid(FVector(2,-15,56),FVector(170,28,112),0,TEXT("Stone"));}
   Stain(GPuddle,FVector(X,-960,1.4f),330,250,k*50,Stale);Stain(k?GBlood:GDrag,FVector(X+70,-1040,1.6f),170,230,20,Gore);Strew({X0+30,-1100,X1-60,-800},1.4f,6,{LPaper,LShard,LPaper,LCans});Entry(FVector(X+20,-1000,0));Check(FVector(X,-1010,0));Strip(FVector(X,-1000,318),0,k?0:4,2400,700,Cool,k?-9:0);Noise(FAtmosphere::Drip,FVector(X0+80,-1100,20));}
  Shroud(FVector(-1800,-900,1),12);Light(FVector(-1950,-980,190),Alarm,620,900,.6f,2);
  // The station master stayed. Keys, a lamp, the last timetable.
  Furnish({-1694,-1274,-1266,-786},ROffice,{{-1460,-900,-1240,-760}},6);Entry(FVector(-1480,-1020,0));Check(FVector(-1480,-980,0));Cache(FVector(-1310,-1220,0),0,2);Strip(FVector(-1480,-1010,318),90,3,2600,720,Tungsten);Skeleton(FVector(-1570,-930,.6f),130);
  {FTurn T(*this,FVector(-1663,-831,0),90);TGuardValue<int> B2(Band,1);Solid(FVector(0,0,160),FVector(88,106,320),0,TEXT("Wood"));Box(TWood,FVector(0,0,108),FVector(84,100,216),FColor(84,64,46),150,FRotator::ZeroRotator,16);Box(TWood,FVector(0,0,219),FVector(92,108,8),FColor(66,50,36),150);for(int e:{-1,1}){Box(TWood,FVector(e*20.5f,-51,112),FVector(38,3,190),FColor(100,76,54),140);Box(TMetal,FVector(e*5,-54,108),FVector(2.4f,4,14),FColor(150,130,80));}} // his press fills the corner behind the door
  {FTurn T(*this,FVector(-1480,-1275,0),180);Box(TWood,FVector(0,-3,196),FVector(210,5,100),FColor(86,66,48));Words(FVector(0,-7,226),TEXT("SERVICE SUSPENDED"),16,FColor(214,200,160));for(int i=0;i<18;i++){const float X=-84+i%6*33,Z=204-i/6*22;Tube(TMetal,FVector(X,-6,Z),FVector(X,-9,Z),1.2f,1.2f,5,FColor(150,130,80));if(R.FRand()<.6f)Box(TMetal,FVector(X,-9,Z-8),FVector(5,1.5f,13),FColor(170,146,86));}}
 }
 void Kiosk(){ // the paper stand in the middle of the floor
  FTurn T(*this,FVector(700,236,0),0);TGuardValue<int> G(Band,1);const FColor C=Shade(Post,.9f);Solid(FVector(0,0,132),FVector(350,200,264),0,TEXT("Wood"));Box(TWood,FVector(0,14,130),FVector(346,170,260),C,170,FRotator::ZeroRotator,16);Box(TWood,FVector(0,-86,46),FVector(346,28,92),Mix(C,.8f),150,FRotator::ZeroRotator,16);Box(TWood,FVector(0,-92,94),FVector(352,50,6),FColor(128,104,76),150);Box(TMetal,FVector(0,-6,266),FVector(380,224,12),Mix(C,.7f),180);
  Box(TDark,FVector(0,-72,168),FVector(330,4,136),FColor(10,10,10));for(int s=0;s<4;s++){Box(TWood,FVector(0,-76,112+s*32),FVector(326,10,3),FColor(110,90,66));for(int i=0;i<17;i++)if(R.FRand()<.62f)Box(TPlaster,FVector(-152+i*19,-79,125+s*32),FVector(16,2,23),Shade(i%3==0?FColor(150,60,46):i%3==1?FColor(180,168,130):FColor(70,96,110),.6f),60,FRotator(R.FRandRange(-6,6),0,R.FRandRange(-8,4)));}
  for(int k=0;k<5;k++)Box(TMetal,FVector(84,-84,238-k*9),FVector(166,3,8),FColor(120,120,110),140,FRotator(k*.8f,0,0));{FTurn W(*this,FVector(0,-119,266),0);Box(TMetal,FVector(0,-1,8),FVector(330,4,38),Oxblood);Words(FVector(0,-4,8),TEXT("NEWS  CANDY  SMOKES"),25,FColor(232,206,140),0,SLit);}
  for(int k=0;k<3;k++){for(int j=0;j<5;j++)Box(TPlaster,FVector(-110+k*62,-92,99+j*4),FVector(44,32,3.6f),Shade(FColor(172,166,146),.8f),70,FRotator(0,R.FRandRange(-6,6),0));}
  {FTurn W(*this,FVector(-120,-118,40),0);Box(TPlaster,FVector(0,-1,0),FVector(82,3,58),FColor(190,182,156));Words(FVector(0,-3,14),TEXT("LATE CITY"),9,FColor(30,28,26));Words(FVector(0,-3,-6),TEXT("STAY INDOORS"),12,FColor(24,22,20));}Light(FVector(-60,-120,210),Tungsten,700,2300,.4f,2);
  for(int s:{1,3}){FTurn W(*this,FVector(s==1?173:-173,14,0),FaceYaw(s));Poster(0,150,s==1?FColor(60,78,92):FColor(120,60,44),s==1?TEXT("SEE THE SEA"):TEXT("WORK NIGHTS"),s==1?TEXT("HARBOR LINE SUNDAYS"):TEXT("GOOD PAY  ASK INSIDE"));}
  {FTurn W(*this,FVector(0,99,0),180);Grime(GArt+ASearch,-60,130,120,120,FColor(190,96,24),2);Grime(GMold,60,60,190,110,Mould,1);}Strew({-200,-220,200,-120},.6f,9,{LPaper,LPaper,LPaper,LCans});
 }
 void Mezzanine(){
  FTurn Up(*this,FVector(0,0,Mezz),0);
  for(float X=-1900;X<2200;X+=500){if(FMath::Abs(X)<1550)Pillar(FVector(X,-130,0),320);if(X>-1950)Pillar(FVector(X,600,0),320);}
  Shops();Rooms();Kiosk();
  // Fare control at each street stair: a line across, a cage at the corner and bars along the side.
  FareLine(FVector(-1900,1700,0),90,"FTTTGTT");Booth(FVector(-1900,1130,0),90,TEXT("FARES"),true);FareLine(FVector(-2335,1040,0),0,"FGFF");
  FareLine(FVector(1800,1700,0),-90,"TTGTTTF");Booth(FVector(1800,1130,0),-90,TEXT("TOKENS"),false);FareLine(FVector(2235,1040,0),0,"FFGF");
  FareLine(FVector(2175,-400,0),180,"TTTGTTF");Booth(FVector(1620,-400,0),180,TEXT("CHANGE"),false);FareLine(FVector(1500,-900,0),90,"FGFF");
  for(int k=0;k<3;k++){Machine(FVector(-2690,1080+k*98+60,0),90,k==1);Machine(FVector(2590,1100+k*98+60,0),-90,k==2);}
  // The long south wall: benches, maps and what the machines have left.
  {FTurn W(*this,FVector(0,-1275,0),180);Plaque(FVector(0,-3,196),TEXT("HARROW STREET"),40,Navy,Buff);Seat(FVector(-560,0,0),0);Seat(FVector(560,0,0),0);MapCase(FVector(326,0,0),0);Vend(FVector(860,0,0),0,FColor(150,44,36),TEXT("COLD SODA"));Vend(FVector(962,0,0),0,FColor(58,88,104),TEXT("SNACKS"));Vend(FVector(-900,0,0),0,FColor(176,140,60),TEXT("COFFEE"));Poster(-300,128,FColor(70,86,64),TEXT("THE LAST TRAIN"),TEXT("LEAVES AT MIDNIGHT"));Poster(-1130,128,FColor(130,54,44),TEXT("GRAND HALL"),TEXT("DANCING SATURDAYS"));
   Grime(GArt+ARun,-740,150,150,150,Gore,2);Grime(GArt+AArrow,-240,150,110,110,FColor(190,96,24),3);for(int i=0;i<5;i++)Grime(i%2?GMold:GStreak,-1100+i*520,i%2?70:230,260,170,i%2?Mould:Streak,3.4f);for(int e:{-1,1}){Model(TEXT("trashbag"),FVector(e*720,-40,0),e*40,1,Worn());}
   for(int k=0;k<2;k++){const float X=1110+k*92;Box(TMetal,FVector(X,-4,126),FVector(70,8,110),FColor(60,66,66));Model(Have(TEXT("payphone_wall"))?TEXT("payphone_wall"):TEXT("payphone"),FVector(X,-26,75),180,1,Worn());}}
  // The west wall between the escalators and the toilets, the east wall between its two stairs.
  {FTurn W(*this,FVector(-2699,-170,0),90);Seat(FVector(-200,0,0),0);MapCase(FVector(100,0,0),0);Poster(330,128,FColor(64,70,96),TEXT("LOOK AFTER"),TEXT("ONE ANOTHER"));Grime(GArt+AEvac,-420,150,150,150,FColor(190,96,24),2);}
  {FTurn W(*this,FVector(2599,320,0),-90);Plaque(FVector(0,-3,196),TEXT("HARROW STREET"),34,Navy,Buff);Seat(FVector(0,0,0),0);Seat(FVector(330,0,0),0);Poster(-330,128,FColor(120,96,48),TEXT("RAIN OR SHINE"),TEXT("NORTH LINE"));Vend(FVector(-600,0,0),0,FColor(96,60,96),TEXT("PAPERS"));Grime(GArt+AMissing,190,170,100,100,FColor(180,172,150),2);}
  // Somebody's camp behind the information desk, and the desk itself.
  {FTurn T(*this,FVector(-420,236,0),0);TGuardValue<int> G(Band,1);Solid(FVector(0,0,120),FVector(260,220,240),0,TEXT("Wood"));Box(TWood,FVector(0,0,48),FVector(256,216,96),FColor(96,70,50),160,FRotator::ZeroRotator,16);Box(TConcrete,FVector(0,0,99),FVector(272,232,6),FColor(168,160,142),160);for(int a:{-1,1})for(int b:{-1,1})Box(TMetal,FVector(a*120,b*100,168),FVector(8,8,134),FColor(120,98,58));
   for(int s=0;s<4;s++){FTurn W(*this,FacePoint(s,250,210),FaceYaw(s));const float L=s%2?190.f:230.f;for(float X=-L*.5f+7;X<L*.5f;X+=14)Tube(TMetal,FVector(X,0,102),FVector(X,0,226),1,1,5,FColor(150,122,70),false);Box(TMetal,FVector(0,0,164),FVector(L,3,4),FColor(130,104,58));Box(TMetal,FVector(0,-4,240),FVector(L+40,6,32),Green);Words(FVector(0,-7.6f,240),TEXT("INFORMATION"),24,FColor(232,216,170));}
   Box(TMetal,FVector(0,0,232),FVector(262,222,8),Mix(Post,.8f));Model(TEXT("chair"),FVector(-30,10,14),30,1,Worn());Model(TEXT("candelabra"),FVector(40,-20,102),0,.6f,Worn());Light(FVector(30,-10,180),FColor(255,170,90),620,1500,.5f,4);Strew({-220,-200,220,-130},.6f,8,{LPaper,LPaper,LShard});}
  if(Have(TEXT("station_clock")))for(const FVector& P:{FVector(100,300,214),FVector(-1350,-560,214),FVector(1560,900,214)})Model(TEXT("station_clock"),P,90,1,Worn());
  if(Have(TEXT("fire_hose"))){HoseBox(FVector(2588.6f,782.5f,100),90,Worn());HoseBox(FVector(-2688.6f,287.5f,100),-90,Worn());}
  Cache(FVector(-420,390,0),2,1);{FTurn T(*this,FVector(-420,356,0),0);Soft(TCloth,FVector(-70,40,0),FVector(90,180,12),FColor(84,92,78),FRotator(0,82,0),.3f,.1f);Model(TEXT("suitcase_b"),FVector(70,26,0),20,.9f,Worn());Model(TEXT("cans"),FVector(20,70,0),0,1,Worn());}
  // Signs overhead: where the stairs go and which way the street used to be.
  Hung(FVector(1300,200,262),90,TEXT("PLATFORMS 2 - 3  CROSSTOWN"),FColor(60,150,110),58,true);Hung(FVector(-1700,200,262),90,TEXT("PLATFORMS 2 - 3  CROSSTOWN"),FColor(60,150,110),58,false);Hung(FVector(1420,-1120,262),90,TEXT("PLATFORM 1  HARBOR"),FColor(190,60,50),58,true);Hung(FVector(-820,1690,262),90,TEXT("PLATFORM 4  NORTH"),FColor(70,100,190),58,true);
  Hung(FVector(-2380,560,262),90,TEXT("GRAND HALL"),Buff,58,true);Hung(FVector(-1500,1560,262),90,TEXT("EXIT  MERCER ST"),Alarm,58,false,8);Hung(FVector(1500,1650,262),90,TEXT("EXIT  VINE ST"),Alarm,58,true);Hung(FVector(1220,-560,262),90,TEXT("EXIT  HARBOR RD"),Alarm,58,false);
  // Ceiling: cable trays along it, and tubes that mostly gave up.
  for(float Y:{-560.f,760.f}){Box(TMetal,FVector(-50,Y,286),FVector(5200,40,3),FColor(84,84,78),200);for(int c=0;c<4;c++)Tube(TDark,FVector(-2650,Y-12+c*8,290),FVector(2550,Y-12+c*8,290),2.6f,2.6f,5,c%2?FColor(28,28,28):FColor(60,34,28),false);}
  static const float Tubes[][4]={{-2300,150,0,2},{-2300,900,90,2},{-2300,1700,0,1},{-1650,-450,0,3},{-1150,560,0,1},{-1200,1400,90,0},{-650,-820,0,2},{-150,-60,0,1},{-100,740,0,0},{200,1640,0,3},{250,-960,0,0},{850,560,0,2},{900,1650,0,0},{1300,-980,0,1},{1350,900,90,0},{1500,300,90,1},{2150,250,0,0},{2150,1650,0,3},{2100,-760,0,2},{2250,700,90,1},{-1200,-150,0,0}};
  for(const auto& Q:Tubes)Strip(FVector(Q[0],Q[1],308),Q[2],int(Q[3]),3600,1150,Cool,Q[3]?0:R.FRandRange(-12,12));
  // The floor: a border of dark tile, the tide of dust, what people dropped as they ran.
  R.Initialize(4051);for(int i=0;i<64;i++){const FVector P(R.FRandRange(-2600,2500),R.FRandRange(-1240,1780),.6f);if(OnHole(P,90))continue;const int K=R.RandRange(0,6);Stain(K<3?GDirt:K==3?GPuddle:K==4?GDrag:K==5?GRing:GBlood,P,R.FRandRange(160,420),R.FRandRange(150,320),R.FRandRange(0,360),K==3?Stale:K==4||K==6?Gore:K==5?Streak:Mix(Soil,1.3f));}
  for(int i=0;i<90;i++){const FVector P(R.FRandRange(-2600,2500),R.FRandRange(-1220,1760),.6f);if(OnHole(P,110))continue;static const int Ks[]={LPaper,LPaper,LRubble,LCans,LShard,LPaper};Drop(Ks[R.RandRange(0,5)],P);}
  for(const FVector& P:{FVector(-1050,230,0),FVector(1010,720,0),FVector(-2250,-420,0)}){Model(R.FRand()<.5f?TEXT("suitcase"):TEXT("suitcase_b"),P,R.FRandRange(0,360),1,Worn(),FRotator(0,0,84));Drop(LPaper,P+FVector(40,30,.6f));}Skeleton(FVector(420,640,.6f),40);Shroud(FVector(1960,520,0),12);Shroud(FVector(2050,530,0),-8);Prop(TEXT("wheelchair"),FVector(1900,780,0),50,1,Worn());Model(TEXT("wetfloor"),FVector(-2120,-640,0),30,1,Worn());
  for(const FVector& P:{FVector(0,-40,0),FVector(0,720,0),FVector(0,1650,0),FVector(0,-960,0),FVector(-2300,1500,0),FVector(2300,1500,0),FVector(2000,-800,0),FVector(-2300,580,0)})Check(P);
  Entry(FVector(-2450,2050,0));Entry(FVector(2450,2050,0));
  Buried(FVector(-2730,1700,0),180,400,300,0,TEXT("MERCER ST"));Buried(FVector(2630,1700,0),0,400,300,1,TEXT("VINE ST"));Buried(FVector(2630,-800,0),0,400,300,2,TEXT("HARBOR RD"));
 }
 // Stairwells and the two wells: nothing lies there.
 static bool OnHole(FVector P,double Pad){static const FTownRect H[]={{-1000,-700,900,-326},{-600,850,1100,1500},{1150,50,1785,350},{-2185,50,-1550,350},{1700,-1276,2335,-1006},{-1535,1880,-900,2150},{-700,1800,1300,2150},{-2700,-1276,-1240,-760}};for(const auto& Q:H)if(Q.Has(P.X,P.Y,Pad))return true;return false;}

 // ---- the concourse ---------------------------------------------------------------
 static double Arc(double Y){return Spring+(Crown-Spring)*FMath::Sqrt(FMath::Max(0.,1-FMath::Square((Y-HallMid)/(HallLong*.5))));}
 void Vaulting(){
  // A shallow tiled vault from wall to wall, ribs at every bay and a long rooflight buried under the street.
  Drape(TSubway,36,14,[&](int i,int j){const double Y=South+HallLong*i/36.;return FVector(HallW+(HallE-HallW)*j/14.,Y,Arc(Y));},Mix(Buff,1.12f),240);Solid(FVector((HallW+HallE)*.5f,HallMid,HallLid+16),FVector(HallE-HallW+60,HallLong+60,20),0,TEXT("Stone"));
  for(int b=0;b<=5;b++){const float X=HallW+30+b*262;for(int i=0;i<24;i++){const double A=South+HallLong*i/24.,B2=South+HallLong*(i+1)/24.;const FVector P(X,A,Arc(A)-10),Q(X,B2,Arc(B2)-10);Box(TConcrete,(P+Q)*.5,FVector((Q-P).Size()+4,34,26),i%4==1?Mix(Dry,.8f):FColor(168,158,136),180,(Q-P).Rotation());}}
  for(int p=0;p<5;p++)for(int q=0;q<4;q++){const float X0=HallW+52+p*262,X1=X0+218;const double Y0=-520+q*130,Y1=Y0+124;const bool Gone=(p==2&&q<3)||(p==1&&q==2)||R.FRand()<.12f;const auto V=[&](double X,double Y){return FVector(X,Y,Arc(Y)-6);};
   if(!Gone)Quad(TGlass,V(X0,Y0),V(X0,Y1),V(X1,Y1),V(X1,Y0),FColor(58,72,74),160);else Quad(TForest,V(X0,Y0)+FVector(0,0,3),V(X0,Y1)+FVector(0,0,3),V(X1,Y1)+FVector(0,0,3),V(X1,Y0)+FVector(0,0,3),FColor(52,42,32),160);
   for(int k=0;k<=3;k++){const double X=FMath::Lerp(double(X0),double(X1),k/3.);Tube(TRust,V(X,Y0)-FVector(0,0,2),V(X,Y1)-FVector(0,0,2),2.2f,2.2f,5,Post,false);}Tube(TRust,V(X0,Y0)-FVector(0,0,3),V(X1,Y0)-FVector(0,0,3),3,3,5,Post,false);if(Gone)for(int k=0;k<4;k++)Bar(V(R.FRandRange(X0,X1),R.FRandRange(float(Y0),float(Y1))),FVector(R.FRandRange(-.4f,.4f),R.FRandRange(-.4f,.4f),-1),R.FRandRange(40,120));}
  // Soil has come through the broken panes: a low spill, nothing to trip on.
  const FVector P(-4040,-330,0);{FTurn T(*this,P,20);Mound(420,300,13,TForest,FColor(74,60,46),71);}Strew({P.X-200,P.Y-170,P.X+200,P.Y+170},1,16,{LRubble,LShard,LRubble,LWeed});Stain(GDirt,P,620,520,0,Soil);
  if(!Blind&&!Baking()&&!Far(At(P))){auto B2=Part<USpotLightComponent>(Root,At(FVector(P.X+30,P.Y-20,676)));B2->SetRelativeRotation(FRotator(-88,0,0));B2->SetLightColor(FLinearColor(.60f,.76f,1));B2->SetIntensity(46000);B2->SetAttenuationRadius(1100);B2->SetInnerConeAngle(5);B2->SetOuterConeAngle(14);B2->SetVolumetricScatteringIntensity(4.f);B2->SetCastShadows(false);B2->MaxDrawDistance=4200;B2->MarkRenderStateDirty();LightCount++;}
 }
 void Lustre(FVector P,int State){ // a chandelier on its chain
  const double Top=Arc(P.Y)-20;Tube(TRust,P+FVector(0,0,150),FVector(P.X,P.Y,Top),1.8f,1.8f,5,FColor(60,54,44),false);Model(TEXT("chandelier"),P-FVector(0,0,60),R.FRandRange(0,360),1.5f,Worn(),FRotator(0,0,State?0:7));if(State)Light(P-FVector(0,0,30),Tungsten,1500,9000,.5f,State-1);
 }
 void Concourse(){
  const float Mx=(HallW+HallE)*.5f,Wx=HallE-HallW;
  Slab({HallW-30,South,HallE,IsleN},0,{},TTile,Mix(White,.80f),TConcrete,Damp);
  // A border and a compass laid into the floor.
  const auto Inlay=[&](double X0,double Y0,double X1,double Y1,FColor C){Quad(TTile,FVector(X0,Y0,.4),FVector(X1,Y0,.4),FVector(X1,Y1,.4),FVector(X0,Y1,.4),C,120);};for(int k=0;k<2;k++){const double In=70+k*54,Th=k?10:34;const FColor C=k?Mix(Oxblood,1.2f):Mix(Green,1.1f);Inlay(HallW+In,-1000+In,HallE-In,-1000+In+Th,C);Inlay(HallW+In,IsleN-In-Th,HallE-In,IsleN-In,C);Inlay(HallW+In,-1000+In,HallW+In+Th,IsleN-In,C);Inlay(HallE-In-Th,-1000+In,HallE-In,IsleN-In,C);}
  for(int k=0;k<8;k++){const double A=k*PI/4,L=k%2?120:210;const FVector C(-4040,-200,k%2?.35:.7);const FVector D(FMath::Cos(A),FMath::Sin(A),0),S(-D.Y,D.X,0);Quad(TTile,C,C+D*L*.3-S*24,C+D*L,C+D*L*.3+S*24,k%2?Buff:Mix(Green,1.1f),120);}
  // West: the main entrance under a stone arch.
  const TArray<FGap> In{{63,800,0,520,WayArch}};{FTurn W(*this,FVector(HallW,HallMid,0),90);WallRun(HallLong,HallLid,In,Tile(),4);Bands(HallLong,Green,In,300);Course(HallLong,486,26,Oxblood,In);
   for(int e:{-1,1}){Box(TConcrete,FVector(63+e*432,-14,260),FVector(66,30,520),FColor(170,160,138),200);Box(TConcrete,FVector(63+e*432,-18,30),FVector(82,40,60),FColor(150,142,124),200);}Box(TConcrete,FVector(63,-14,548),FVector(960,34,58),FColor(170,160,138),220);Box(TConcrete,FVector(63,-22,582),FVector(1000,46,12),FColor(180,170,148),220);Words(FVector(63,-32.5f,548),TEXT("HARROW STREET TERMINAL"),46,FColor(226,206,158));Words(FVector(63,-1.5f,622),TEXT("1904"),36,Oxblood);
   Poster(-560,160,FColor(96,60,48),TEXT("THE NEW CITY"),TEXT("BY CROSSTOWN RAIL"));Poster(560,160,FColor(58,80,88),TEXT("ONE FARE"),TEXT("ALL THE WAY"));Grime(GArt+AStayLit,-840,250,190,190,FColor(214,150,60),3);for(int i=0;i<5;i++)Grime(GStreak,-900+i*450,440,220,300,Streak,3);}
  // North, with the staff door down to the tail tracks.
  const TArray<FGap> Dn{{15,176,0,226,WayDoor}};{FTurn W(*this,FVector(Mx,IsleN,0),0);FSkin S=Tile(Damp);S.In=TConcrete;WallRun(Wx,HallLid,Dn,S,0);Bands(Wx,Green,Dn,300);Course(Wx,470,20,Oxblood);Box(TMetal,FVector(15,-3,250),FVector(180,5,34),FColor(24,26,26));Words(FVector(15,-6.5f,250),TEXT("STAFF ONLY"),22,FColor(226,190,90));Plaque(FVector(-380,-3,210),TEXT("GRAND HALL"),36,Green,Buff);Seat(FVector(-380,0,0),0);Vend(FVector(-600,0,0),0,FColor(150,44,36),TEXT("COLD SODA"));MapCase(FVector(210,0,0),0);Grime(GArt+ABelow,150,370,150,150,Gore,3);Box(TRust,FVector(290,-24,34),FVector(90,46,68),FColor(130,34,26));Solid(FVector(290,-24,40),FVector(90,46,80),0,TEXT("Metal"));for(int i=0;i<4;i++)Grime(i%2?GMold:GStreak,-600+i*340,i%2?90:470,250,240,i%2?Mould:Streak,3);}
  Box(TConcrete,FVector(Mx,764.5f,-70),FVector(Wx,29,140),Damp,260);Quad(TConcrete,FVector(HallE+.8f,765,0),FVector(HallE+.8f,775,0),FVector(HallE+.8f,775,330),FVector(HallE+.8f,765,330),Damp,300);Solid(FVector(Mx,765,-72),FVector(Wx,30,136));Deck(FVector(-4000,766,-10),FVector(176,34,20));Box(TConcrete,FVector(-4000,766,-9.8f),FVector(176,34,20),Damp,200,FRotator::ZeroRotator,16);
  Rungs(FVector(-4000,783,0),180);Field->Hops.Add({At(FVector(-4025,855,Bed)),At(FVector(-4025,755,0)),0,false});BurnFlight();
  // South: the ticket office, its roof below the vault, and the clock over it.
  const TArray<FGap> Of{{560,176,0,226,WayDoor},{330,120,98,214,WayGlass},{110,120,98,214,WayGlass},{-110,120,98,214,WayGlass},{-330,120,98,214,WayBoarded},{-550,120,98,214,WayGlass}};
  {FTurn W(*this,FVector(Mx,-1000,0),180);WallRun(Wx,320,Of,Tile(FColor(168,158,130)),0);Bands(Wx,Oxblood,Of,276);Box(TConcrete,FVector(0,4,330),FVector(Wx,60,22),FColor(170,160,138),200);Box(TConcrete,FVector(0,0,346),FVector(Wx,76,10),FColor(180,170,148),200);Box(TWood,FVector(-110,-14,94.4f),FVector(960,34,8.8f),FColor(104,76,52),160);Solid(FVector(-110,-14,88),FVector(960,30,20),0,TEXT("Wood"));Words(FVector(0,-26.8f,331),TEXT("TICKETS AND BAGGAGE"),18,FColor(226,206,158));
   for(int k=0;k<5;k++){static const TCHAR* N[]={TEXT("5"),TEXT("4"),TEXT("3"),TEXT("2"),TEXT("1")};const float X=330-k*220;Box(TMetal,FVector(X,-4,236),FVector(50,5,26),FColor(24,26,26));Words(FVector(X,-7.4f,236),N[k],20,k==1?FColor(120,255,160):FColor(214,204,176),0,k==1?SLit:SPaint);for(int b=0;b<7;b++)Tube(TMetal,FVector(X-48+b*16,-3,100),FVector(X-48+b*16,-3,212),1.1f,1.1f,5,FColor(150,124,70),false);}
   Tube(TMetal,FVector(0,-2,430),FVector(0,-16,430),62,62,32,FColor(120,96,56));Tube(TPlaster,FVector(0,-16,430),FVector(0,-17,430),54,54,32,FColor(206,198,170));for(int k=0;k<12;k++){const float A=k*PI/6;Tube(TDark,FVector(FMath::Sin(A)*44,-18,430+FMath::Cos(A)*44),FVector(FMath::Sin(A)*50,-18,430+FMath::Cos(A)*50),1.8f,1.8f,4,FColor(20,20,20),false);}Tube(TDark,FVector(0,-18.6f,430),FVector(-20,-18.6f,456),2.4f,1.6f,5,FColor(16,16,16));Tube(TDark,FVector(0,-19,430),FVector(8,-19,474),1.8f,1.f,5,FColor(16,16,16));Grime(GArt+AEvac,-560,150,120,120,FColor(190,96,24),6);}
  Box(TPeel,FVector(Mx,-1138,326),FVector(Wx,276,12),Dry,240);Solid(FVector(Mx,-1138,328),FVector(Wx,276,14));{FTurn W(*this,FVector(Mx,South,0),180);WallRun(Wx,HallLid,{},Tile(),4);}{FTurn W(*this,FVector(HallE-1,-1138,0),-90);Box(TPeel,FVector(0,2,160),FVector(276,6,320),FColor(160,152,130),240);Solid(FVector(0,2,160),FVector(276,10,320));}
  Furnish({HallW+2,South+2,HallE-8,-1026},ROffice,{{-4700,-1130,-3330,-1000},{-3500,-1276,-3330,-1000}},6);Entry(FVector(-3700,-1090,0));Check(FVector(-4000,-1080,0));Cache(FVector(-3390,-1220,0),1,2);Strip(FVector(-4050,-1130,316),0,3,2600,760,Tungsten);Strip(FVector(-3560,-1130,316),0,0,0,0,Cool,-10);
  // East, over the arcade: the big board, and the name facing whoever came in from the street.
  {FTurn W(*this,FVector(HallE-2,HallMid,460),-90);Box(TSubway,FVector(0,4,120),FVector(HallLong,10,240),White,300);Course(HallLong,14,26,Green);Course(HallLong,34,6,Buff);TGuardValue<int> G(Band,1);
   Box(TMetal,FVector(0,-14,112),FVector(620,26,130),FColor(22,24,24));Words(FVector(0,-28,160),TEXT("DEPARTURES"),22,FColor(226,214,180));static const TCHAR* Rows[]={TEXT("P1  HARBOR LINE        HELD"),TEXT("P2  CROSSTOWN          CANCELLED"),TEXT("P4  NORTH LINE         CANCELLED")};for(int k=0;k<3;k++)Words(FVector(0,-28,130-k*25),Rows[k],18,k?FColor(190,80,30):FColor(255,176,60),0,SLit);Light(FVector(0,-70,90),FColor(255,150,60),620,1500,.4f,3);
   for(int e:{-1,1}){Tube(TMetal,FVector(e*560,-6,110),FVector(e*560,-12,110),46,46,28,FColor(120,96,56));Tube(TSubway,FVector(e*560,-12,110),FVector(e*560,-13,110),40,40,28,e<0?Navy:Oxblood);Words(FVector(e*560,-15,110),TEXT("H"),52,Buff);}for(int i=0;i<4;i++)Grime(GStreak,-800+i*520,130,220,220,Streak,2);}
  // Four stone piers carry the ribs and hold the fare line between them.
  for(const FVector& P:{FVector(-4300,-650,0),FVector(-4300,250,0),FVector(-3800,-650,0),FVector(-3800,250,0)}){FTurn T(*this,P,0);const float H=float(Arc(P.Y))-6;Box(TConcrete,FVector(0,0,40),FVector(112,112,80),FColor(150,142,124),200,FRotator::ZeroRotator,16);Box(TSubway,FVector(0,0,H*.5f+30),FVector(86,86,H-60),White,240);for(float Z:{94.f,236.f,H-60})Box(TSubway,FVector(0,0,Z),FVector(90,90,Z>200&&Z<300?30.f:14.f),Green,200);Box(TConcrete,FVector(0,0,H-26),FVector(126,126,40),FColor(170,160,138),200);Solid(FVector(0,0,H*.5f),FVector(112,112,H));Grime(GStreak,0,H-170,80,220,Streak,45);Grime(GMold,0,70,110,120,Mould,57);
   {FTurn W(*this,FVector(-58,0,0),-90);Grime(GArt+(P.Y<0?ASearch:AArrow),0,160,74,74,FColor(190,96,24),-12);}Model(TEXT("lamp_wall"),FVector(0,-52,250),180,1.3f,Worn());}
  Solid(FVector(-4615,710,252),FVector(96,80,136),0,TEXT("Metal"));FareLine(FVector(-3800,-200,0),90,"TTTGTT");FareLine(FVector(-3800,-853,0),90,"G");FareLine(FVector(-3800,528,0),90,"TTTF");
  for(int k=0;k<3;k++)Machine(FVector(-4694,520+k*98-20,0),90,k==1);
  // The desk under the clock. Its cage runs higher than anybody can climb.
  {FTurn T(*this,FVector(-4330,-200,0),0);TGuardValue<int> G(Band,1);Solid(FVector(0,0,150),FVector(210,210,300),0,TEXT("Wood"));for(int k=0;k<8;k++){FTurn S(*this,FVector::ZeroVector,k*45.f);Box(TWood,FVector(0,-88,50),FVector(74,10,100),FColor(98,72,50),150,FRotator::ZeroRotator,16);Box(TConcrete,FVector(0,-86,103),FVector(84,34,6),FColor(168,160,142),150);for(int b=0;b<6;b++)Tube(TMetal,FVector(-30+b*12,-90,106),FVector(-30+b*12,-90,212),.9f,.9f,5,FColor(150,122,70),false);Box(TPlaster,FVector(0,-46,160),FVector(38,3,110),k%2?FColor(120,112,92):FColor(94,70,52),90);for(int q=0;q<3;q++)Box(TPlaster,FVector(-10+q*10,-48,130+q*22),FVector(9,1,14),Shade(Buff,.8f),40);Box(TMetal,FVector(0,-88,226),FVector(78,10,k%2?28.6f:30),k%2?Mix(Green,.8f):Green);if(!(k%2))Words(FVector(0,-94,226),TEXT("INFORMATION"),11,FColor(232,216,170),0,SLit);Tube(TMetal,FVector(-37,-90,100),FVector(-37,-90,214),2.4f,2.4f,6,FColor(130,104,58),false);}
   Tube(TMetal,FVector(0,0,226),FVector(0,0,262),84,20,16,FColor(110,88,52));{Tube(TMetal,FVector(0,0,262),FVector(0,0,282),9,9,10,FColor(130,104,58));for(int k=0;k<4;k++){FTurn S(*this,FVector::ZeroVector,k*90.f);Tube(TMetal,FVector(0,-10,320),FVector(0,-26,320),38,38,28,FColor(130,104,58));Tube(TPlaster,FVector(0,-26,320),FVector(0,-26.6f,320),32,32,28,FColor(226,210,164));Tube(TDark,FVector(0,-28,320),FVector(-12,-28,334),1.8f,1.4f,5,FColor(14,14,14));Tube(TDark,FVector(0,-28,320),FVector(5,-28,346),1.4f,1,5,FColor(14,14,14));}}
   Light(FVector(0,0,400),Tungsten,900,3400,.4f);Light(FVector(-66,0,200),Tungsten,420,900,.3f,3);Strew({-190,-190,190,190},.6f,10,{LPaper,LPaper,LShard});}
  // Two lustres still hang. The third came down on the people under it.
  Lustre(FVector(-3570,-330,470),2);Lustre(FVector(-4500,-330,480),0);{const FVector P(-3450,60,0);Model(TEXT("chandelier"),P+FVector(0,0,34),40,1.5f,Worn(),FRotator(0,0,68));Solid(P+FVector(0,0,45),FVector(170,150,90),0,TEXT("Metal"));Drop(LShard,P+FVector(110,-30,.6f),1.4f);Drop(LShard,P+FVector(-90,70,.6f),1.4f);Stain(GBlood,P,300,260,0,Gore);Skeleton(P+FVector(-130,-60,.6f),70);}
  for(const FVector& P:{FVector(-4500,-880,0),FVector(-4420,620,0),FVector(-3560,560,0)})Light(P+FVector(0,0,300),Cool,900,2600,.4f,P.X>-4450?2:0);Light(FVector(-3560,-880,330),FColor(255,130,70),900,2600,.5f,1);
  Hung(FVector(-3960,-430,300),90,TEXT("PLATFORMS 1 - 2 - 3"),FColor(190,60,50),240,true);Hung(FVector(-3960,480,300),90,TEXT("PLATFORM 4  UPSTAIRS"),FColor(70,100,190),240,true);
  R.Initialize(4052);for(int i=0;i<34;i++){const FVector P(R.FRandRange(HallW+60,HallE-40),R.FRandRange(-960,700),.8f);const int K=R.RandRange(0,5);Stain(K<2?GDirt:K==2?GPuddle:K==3?GDrag:K==4?GAsh:GRing,P,R.FRandRange(200,460),R.FRandRange(180,340),R.FRandRange(0,360),K==2?Stale:K==3?Gore:K==4?Mix(Lime,.5f):Mix(Soil,1.3f));}Strew({HallW+60,-960,HallE-40,700},.8f,54,{LPaper,LPaper,LPaper,LRubble,LCans,LShard});
  for(int k=0;k<5;k++){const FVector P(-4662+(k%2)*46,-850+k*52,0);Model(k%2?TEXT("suitcase"):TEXT("suitcase_b"),P,k*47,1,Worn(),k==3?FRotator(0,0,86):FRotator::ZeroRotator);}Solid(FVector(-4640,-746,28),FVector(90,270,56),0,TEXT("Wood"));for(int k=0;k<3;k++)Shroud(FVector(-3450,-620+k*90,0),90+k*4);
  Noise(FAtmosphere::Bell,FVector(-4330,-200,320));Noise(FAtmosphere::Drip,FVector(-4040,-330,10));Noise(FAtmosphere::Creak,FVector(-4500,-330,500));for(const FVector& P:{FVector(-4550,-450,0),FVector(-3560,-100,0),FVector(-4000,680,0),FVector(-4500,350,0)})Check(P);Entry(FVector(-4600,-1100,0));
  Buried(FVector(HallW-24,-200,0),180,800,520,3,TEXT("HARROW STREET"));Vaulting();
 }
 void Halls(){Interiors+=8;Mezzanine();Concourse();}
};
