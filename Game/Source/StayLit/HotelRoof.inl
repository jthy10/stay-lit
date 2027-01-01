// The roof of the Meridian: what stands on it, the neon letters, and the city around. Slab, parapet, huts, machine house, pad and
// scaffold are the hotel's (HotelRooms.inl and on). Owner: the writer of the last scenes, which play here.
//
// It has to hold ten minutes of fighting for two. The plan, x along the front, y to the north, 0 is the roof:
//
//    y 1076 +-------+-----------------+--------- shelter --------+----------------------+
//           | hut A |  water tower    |                           |  dishes    mast   o  | hut B
//           |  you  |  (way beneath)  |  way  | machine house |   |  vent                | them
//    y  300 +--  ---+   o                      ---- duct ----        +------------------+
//           |        cooling towers   |  |                    vents  |                  |
//           |   way  (wall of 7 m)    |  duct    open middle         |     helipad      |
//           |                 way     |  |                           |                  |
//    y -676 +--o-------- M E R I D I A N --- air handler --o-- chiller ---+-------------+
//
// Two lanes run from the stairs to the pad, south of the cooling towers and north of them; the ducts and vents in the middle are chest
// high: one shoots over them and jumps across. Rules for whatever is added:
// - What a player can jump on (up to 125) is at most 180 wide, so that the infected reach him from the ground (their arms reach 170 up).
// - What is higher has an invisible lid (Tall), and nothing low stands within 2.5 m of a flat top one could hop on to.
// - Ways are 1.5 m or wider. o are red barrels, never near the shelter.
struct FHotelRoof:FHotelTop {
 // A thing too high to climb. The lid lets shots through.
 void Tall(const TCHAR* Name,FVector P,float Yaw=0,FColor T=FColor::White){
  const FVector S=PropSize(Name);Prop(Name,P,Yaw,1,T,TEXT("Metal"),.97f);if(S.Z<470){TGuardValue<bool> G(Seethrough,true);Solid(P+FVector(0,0,(S.Z+470)*.5f),FVector(S.X*.97f,S.Y*.97f,470-S.Z),Yaw,TEXT("Metal"));}
 }
 // Something drawn as a component of its own, so that it can be switched off.
 void Lone(FVector P,std::initializer_list<FName> Tags,TFunctionRef<void()> Draw){
  if(Blind||Baking()||Far(At(P)))return;auto C=Part<USceneComponent>(Root,At(P));C->SetRelativeRotation(F.GetRotation());if(Storey)C->ComponentTags.Add(StoreyTag(Storey));for(const FName N:Tags)C->ComponentTags.Add(N);
  TMap<int32,FBatch> Loose;const FTransform Old=F;F=FTransform::Identity;Into=&Loose;Draw();Into=nullptr;F=Old;
  for(auto& Pair:Loose)if(auto M=Pair.Value.Draw(C,Layer(Pair.Key),FVector::ZeroVector,0,false,Paint(Pair.Key))){M->SetCastShadow(Pair.Key!=TGlow);for(const FName N:Tags)M->ComponentTags.Add(N);}
 }
 // A sheet metal duct on feet from A to B, chest high. Flat: only along X or Y.
 void Duct(FVector A,FVector B,bool EndA=true,bool EndB=true){
  const float L=FVector::Dist2D(A,B);FTurn T(*this,A,(B-A).Rotation().Yaw);const FColor C(148,152,150);Solid(FVector(L*.5f,0,48),FVector(L,64,96),0,TEXT("Metal"));if(Blind)return;FOwn Own(*this,FVector(L*.5f,0,0));
  Box(TMetal,FVector(L*.5f,0,66),FVector(L,62,60),C,180);
  for(float X=6;X<L;X+=118)Box(TMetal,FVector(X,0,66),FVector(5,68,66),Mix(C,.84f),160);
  for(float X=52;X<L-20;X+=150){for(int e:{-1,1})Box(TRust,FVector(X,e*24,18),FVector(6,6,36),Rusty,120);Box(TRust,FVector(X,0,33),FVector(8,66,5),Rusty,120);Box(TConcrete,FVector(X,0,3),FVector(34,74,6),FColor(112,110,104),120);}
  for(int e=0;e<2;e++)if(e?EndB:EndA){const float X=e?L-31:31;Box(TMetal,FVector(X,0,18),FVector(62,62,40),C,180);Box(TMetal,FVector(X,0,3),FVector(78,78,6),Mix(C,.7f),160);}   // down through the roof
  for(int i=0;i<int(L/160);i++)Stain(GRust,FVector(R.FRandRange(20,L-20),R.FRand()<.5f?-52:52,.5f),70,90,R.FRandRange(0,360),Rusty);
 }
 void WaterTower(FVector P){ // four legs and the riser stand in the way, nothing else: one can fight beneath it
  Model(TEXT("h_watertower"),P,0,1,FColor(222,214,204));for(int a:{-1,1})for(int b:{-1,1})Solid(P+FVector(a*186,b*186,150),FVector(22,22,300),0,TEXT("Metal"));
  Solid(P+FVector(0,0,150),FVector(46,46,300),0,TEXT("Wood"));Solid(P+FVector(0,0,480),FVector(400,400,360),0,TEXT("Wood"));
  Stain(GPuddle,P+FVector(60,-40,.5f),420,340,20,FColor(16,18,19));Stain(GMoss,P+FVector(0,30,.6f),260,220,70,Mould);RoofLamp(P+FVector(0,0,690));
 }
 void RoofLamp(FVector P){Tube(TMetal,P-FVector(0,0,14),P,5,5,8,FColor(60,60,58));Tube(TGlow,P,P+FVector(0,0,16),7,5,10,FColor(210,30,18));Light(P+FVector(0,0,30),FColor(255,44,24),1300,2600,1.1f,5);}
 void Mast(FVector P,float H){ // a lattice mast with its wires
  Solid(P+FVector(0,0,235),FVector(74,74,470),0,TEXT("Metal"));if(!Blind){const FColor C(150,146,140),Re(150,52,40);
   for(float Z=0;Z<H;Z+=150){const float A=30-22*Z/H,B=30-22*FMath::Min(Z+150,H)/H;const FColor K=int(Z/150)%2?Re:C;for(int i=0;i<3;i++){const float U=i*2*PI/3,V=U+2*PI/3;const FVector Pa(FMath::Cos(U)*A,FMath::Sin(U)*A,Z),Pb(FMath::Cos(U)*B,FMath::Sin(U)*B,Z+150),Pc(FMath::Cos(V)*B,FMath::Sin(V)*B,Z+150);Tube(TMetal,P+Pa,P+Pb,2.4f,2.4f,6,K,false);Tube(TMetal,P+Pa,P+Pc,1.1f,1.1f,5,K,false);Tube(TMetal,P+Pb,P+Pc,1.1f,1.1f,5,K,false);}}
   for(float Z:{.55f,.72f,.86f}){Box(TMetal,P+FVector(0,0,H*Z),FVector(120*(1.2f-Z),3,3),C,120);Tube(TFine,P+FVector(26,-6,H*Z),P+FVector(26,-14,H*Z),19,17,16,FColor(196,196,190));}
   for(int i=0;i<3;i++){const float U=(i*120+60)*PI/180;const FVector End=P+FVector(FMath::Cos(U)*150,FMath::Sin(U)*110,4);Tube(TMetal,P+FVector(0,0,H*.72f),End,.7f,.7f,4,FColor(80,80,78),false);Box(TConcrete,End,FVector(26,26,10),FColor(112,110,104),120);}}
  Box(TConcrete,P+FVector(0,0,5),FVector(96,96,10),FColor(112,110,104),140);RoofLamp(P+FVector(0,0,H+14));
 }

 // ---- MERIDIAN, 2.6 m high, along the south edge. Read from the street, so for somebody up here it runs backwards, and that is right.
 // Every letter is a component with the tags neon and neon_0 to neon_7, the lamps behind them neon_lamp: they can go out one by one.
 struct FStroke {float X0,Z0,X1,Z1;}; // in a field one wide and one high, seen from the street
 static TArray<FStroke> Letter(TCHAR C){
  switch(C){
   case 'M':return {{0,0,0,1},{0,1,.5f,.3f},{.5f,.3f,1,1},{1,1,1,0}};
   case 'E':return {{0,0,0,1},{0,1,.85f,1},{0,.52f,.7f,.52f},{0,0,.85f,0}};
   case 'R':return {{0,0,0,1},{0,1,.65f,1},{.65f,1,.88f,.86f},{.88f,.86f,.88f,.64f},{.88f,.64f,.65f,.5f},{.65f,.5f,0,.5f},{.45f,.5f,.92f,0}};
   case 'I':return {FStroke{.5f,0,.5f,1}};
   case 'D':return {{0,0,0,1},{0,1,.55f,1},{.55f,1,.9f,.76f},{.9f,.76f,.9f,.24f},{.9f,.24f,.55f,0},{.55f,0,0,0}};
   case 'A':return {{0,0,.5f,1},{.5f,1,1,0},{.2f,.36f,.8f,.36f}};
   default:return {{0,0,0,1},{0,1,1,0},{1,0,1,1}}; // N
  }
 }
 static constexpr float SignX=220,SignStep=270,SignZ=136,SignH=256,SignW=158;
 void Neon(){
  static const TCHAR Name[]=TEXT("MERIDIAN");const FColor Steel(62,60,58),Hot(255,84,44);
  for(int i=0;i<8;i++){
   const float X=SignX-SignStep*i;FTurn T(*this,FVector(X,-692,SignZ),0);const auto Strokes=Letter(Name[i]);
   const auto Run=[&](int M,float Y,float Deep,float Thick,FColor C){for(const auto& S:Strokes){ // the street's right is our -X
     const FVector A((.5f-S.X0)*SignW,Y,S.Z0*SignH),B((.5f-S.X1)*SignW,Y,S.Z1*SignH);FVector D=B-A;if(D.X<0)D=-D;Box(M,(A+B)*.5f,FVector(D.Size()+Thick,Deep,Thick),C,160,FRotator(FMath::RadiansToDegrees(FMath::Atan2(D.Z,D.X)),0,0));}};
   Run(TMetal,0,16,26,Steel);
   Lone(FVector::ZeroVector,{TEXT("neon"),FName(*FString::Printf(TEXT("neon_%d"),i))},[&]{Run(TGlow,-11,5,7,Hot);Run(TGlow,10,3,3.5f,Mix(Hot,.55f));}); // the tube to the street, and its back glow to us
   for(int e:{-1,1})Box(TRust,FVector(e*SignW*.36f,18,SignH*.5f-60),FVector(8,8,SignH+150),Rusty,140);  // posts, bolted to the inside of the parapet
  }
  for(float Z:{SignZ+26,SignZ+SignH*.5f,SignZ+SignH-26})Box(TRust,FVector(SignX-SignStep*3.5f,-680,Z),FVector(SignStep*8,6,8),Rusty,160);
  for(int i=0;i<4;i++)if(auto L=Light(FVector(SignX-135-SignStep*2*i,-600,290),FColor(255,96,58),1250,2900,.7f))L->ComponentTags.Add(TEXT("neon_lamp"));
  if(!Blind){FOwn Own(*this,FVector(-700,-660,0));FVector Last(SignX+90,-668,96);for(int i=0;i<16;i++){const FVector N=Last-FVector(138,0,R.FRandRange(-9,9));const FVector Sag=(Last+N)*.5f-FVector(0,0,12);Tube(TDark,Last,Sag,1.3f,1.3f,5,FColor(16,16,17),false);Tube(TDark,Sag,N,1.3f,1.3f,5,FColor(16,16,17),false);Last=N;}} // the feed
 }

 void RoofDress(){ // in the space of the roof's storey
  const FColor Grey(226,228,226);
  // ---- west: the wall of cooling towers splits the way in two, the water tower stands over the northern one
  Tall(TEXT("h_coolingtower"),FVector(-1150,-180,0),0,Grey);Tall(TEXT("h_coolingtower"),FVector(-1150,130,0),180,Grey);Solid(FVector(-1150,-25,235),FVector(268,40,470),0,TEXT("Metal"));
  Box(TConcrete,FVector(-1150,-25,3),FVector(330,650,6),FColor(108,106,100),200);WaterTower(FVector(-1180,720,0));
  Prop(TEXT("h_pump"),FVector(-820,1010,0),90);
  // ---- south: air handler and chiller with their backs to the parapet, a pocket between them
  Tall(TEXT("h_ahu"),FVector(-640,-545,0),90,Grey);Tall(TEXT("h_chiller"),FVector(80,-584,0),90,Grey);Solid(FVector(-640,-666,60),FVector(490,22,120),0,TEXT("Stone"));
  // ---- the middle: chest high
  Duct(FVector(-660,-436,0),FVector(-660,-110,0),false,true);Duct(FVector(-360,330,0),FVector(-60,330,0));
  Prop(TEXT("h_roofvent"),FVector(130,120,0));Prop(TEXT("h_roofvent"),FVector(130,232,0));
  // ---- north-east
  Tall(TEXT("h_satdish"),FVector(690,985,0),160);Tall(TEXT("h_satdish"),FVector(930,985,0),195);Prop(TEXT("h_roofvent"),FVector(820,724,0));Mast(FVector(1240,950,0),960);
  // ---- the floodlight of the pad, in the strip between its south edge and the parapet: the cold light of the last shots (s25, S.Here(264,-404,367) there) comes out of it.
  // No collider: nobody walks in that strip, and what climbs over the parapet passes about 90 beside it. The strip is 31 wide (coping to -671, pad from -640), so the foot is narrow.
  if(!Blind){const FVector P(1425,-656,0);const FRotator To(-32,122,0);const FColor Iron(92,94,94);FOwn Own(*this,P);Box(TConcrete,P+FVector(0,0,6),FVector(26,26,12),FColor(112,110,104),140);Tube(TMetal,P,P+FVector(0,0,462),5.5f,4,10,Iron);
   for(int i=0;i<3;i++){const float U=i*2*PI/3+.5f;Tube(TMetal,P+FVector(FMath::Cos(U)*11,FMath::Sin(U)*11,10),P+FVector(0,0,96),1.8f,1.8f,6,Iron);}Tube(TMetal,P+FVector(0,0,462),P+FVector(0,0,484),3,3,8,Iron);
   const FVector H=P+FVector(0,0,480),D=To.Vector();Box(TMetal,H+D*4,FVector(20,58,40),FColor(58,60,60),120,To);Box(TMetal,H+D*15,FVector(4,64,46),Iron,120,To);Box(TPlaster,H+D*17.5f,FVector(1.5f,54,36),FColor(232,238,244),120,To);Tube(TDark,H-D*6,P+FVector(4,0,300),1,1,5,FColor(18,18,19),false);}
  // ---- the shelter: the one warm lamp up here is theirs
  Prop(TEXT("h_worklight"),FVector(345,1040,0),115);Light(FVector(250,945,190),Warm,760,2400,.4f);
  // ---- red barrels: corner by the letters, the pocket, the north way, by hut B
  RedBarrel(FVector(-1520,-610,0),20);RedBarrel(FVector(-1310,-618,0),65);RedBarrel(FVector(-262,-622,0),70);RedBarrel(FVector(-1060,312,0),140);RedBarrel(FVector(1500,1010,0),0);
  // ---- every place the story and the infected have to reach: tested by the route check
  for(const FVector2D& P:{FVector2D(-1775,20),FVector2D(-1400,-560),FVector2D(-1150,-470),FVector2D(-900,-200),FVector2D(-820,400),FVector2D(-1180,600),FVector2D(-1480,900),FVector2D(-650,900),FVector2D(-560,-200),FVector2D(-262,-540),FVector2D(-210,440),FVector2D(-210,120),FVector2D(368,-560),FVector2D(330,60),FVector2D(0,930),FVector2D(520,800),FVector2D(1080,700),FVector2D(1400,800)})Check(FVector(P.X,P.Y,0));
  {TGuardValue<int> Always(Storey,0);Neon();}if(Blind)return; // the letters belong to no storey: the street sees them
  // ---- only to look at
  FOwn Own(*this,FVector(12,34,0));TGuardValue<int> G(Band,1);
  const FColor Lead(96,98,100);Pipe({FVector(-1000,-60,15),FVector(-745,-60,15),FVector(-745,460,15),FVector(-404,460,15),FVector(-404,600,15)},8,TMetal,Lead);Pipe({FVector(-1000,20,15),FVector(-775,20,15),FVector(-775,490,15),FVector(-404,490,15)},8,TMetal,Mix(Lead,.8f));
  Pipe({FVector(-394,-560,12),FVector(-330,-560,12),FVector(-330,-650,12),FVector(-140,-650,12)},6,TRust,Rusty);
  for(const auto& L:{FVector4(-960,560,-420,560),FVector4(330,560,330,900),FVector4(560,1010,560,560),FVector4(-1590,980,-1420,980)}){const FVector A(L.X,L.Y,5),B(L.Z,L.W,5);Box(TMetal,(A+B)*.5f,FVector(FVector::Dist(A,B),22,8),FColor(92,94,94),160,(B-A).Rotation());} // cable trays
  for(int i=0;i<13;i++){const float X=-1850+i*300;Tube(TBrass,FVector(X,1088,100),FVector(X,1088,176),1.1f,.5f,6,Gilt);} // lightning rods
  // The roofing: strips of felt with a seam every metre, patches, standing water, what the wind left.
  for(float X=-1900;X<1950;X+=192)Box(TDark,FVector(X,200,.3f),FVector(5,1740,.5f),FColor(26,27,28),160,FRotator::ZeroRotator,16);
  static const float Pools[][5]={{-1690,-300,520,380,15},{-1380,-540,460,260,170},{-860,-330,380,420,80},{-430,-90,560,430,35},{-60,-300,480,360,120},{240,330,360,420,60},{-560,740,420,300,95},{60,980,460,240,5},{560,690,420,260,150},{1160,800,520,300,20},{1480,650,300,300,70},{330,-330,320,460,10}};
  for(const auto& P:Pools)Stain(GPuddle,FVector(P[0],P[1],.7f),P[2],P[3],P[4],FColor(14,16,18));
  for(int i=0;i<18;i++)Stain(i%3?GDirt:GMoss,FVector(R.FRandRange(-1900,1500),R.FRandRange(-640,1040),.6f),R.FRandRange(160,420),R.FRandRange(140,320),R.FRandRange(0,360),i%3?FColor(74,72,66):Mould);
  Strew(Span(-1900,-640,400,-420),1,14,{LRubble,LLeaf,LPaper,LCans});Strew(Span(-1500,560,400,1040),1,16,{LRubble,LLeaf,LPaper});Strew(Span(450,560,1550,1040),1,12,{LRubble,LLeaf,LCans});
  Swing(FVector(1240,914,520),0,9,1.1f,[&]{Tube(TDark,FVector::ZeroVector,FVector(6,-10,-150),1.1f,1.1f,5,FColor(16,16,17),false);Tube(TDark,FVector(6,-10,-150),FVector(-8,-22,-260),1.1f,1.1f,5,FColor(16,16,17),false);});
 }

 // ---- the city, seen from up here: dark towers with a few people still awake, a red lamp on the high ones, streets that burn.
 // World space, no colliders. Highest to the west and north-west: that is behind Fields and Tompkins in the last scenes.
 void Skyline(float From=15500){
  if(Blind)return;FOwn Own(*this,FVector(777,555,0));TGuardValue<int> Horizon(Band,3);TGuardValue<int> S(Storey,0);const float Block=4300;
  for(int i=-13;i<=13;i++)for(int j=-13;j<=13;j++){
   const float X=i*Block+Block*.5f,Y=j*Block+Block*.5f,D=FMath::Sqrt(X*X+Y*Y);const float U=R.FRand(),V=R.FRand(),W=R.FRandRange(2300,3300),Dp=R.FRandRange(2300,3300),K=R.FRand();if(D<From||D>13.2f*Block||U<.16f+.30f*D/(13*Block))continue;
   const FVector2D To(X/D,Y/D);const float Town=FMath::Pow(FMath::Max(0.f,float(To.X*-.88+To.Y*.47)),3.f)*FMath::SmoothStep(14000.f,24000.f,D);float H=1900+3300*V*V+Town*(3200+9800*V)+(V>.93f?5200:0);
   const FColor C=Shade(K<.4f?FColor(92,74,64):K<.7f?FColor(104,100,92):FColor(64,68,74),.7f,1.1f);
   Box(TCityWin,FVector(X,Y,H*.5f),FVector(W,Dp,H),C,200,FRotator::ZeroRotator,16|32);Box(TConcrete,FVector(X,Y,H+30),FVector(W+60,Dp+60,60),Mix(C,.55f),300,FRotator::ZeroRotator,16);
   if(H>6200){const float N=R.FRandRange(900,2200),Q=R.FRandRange(.5f,.72f);Box(TCityWin,FVector(X,Y,H+N*.5f),FVector(W*Q,Dp*Q,N),C,200,FRotator::ZeroRotator,16|32);H+=N;Box(TConcrete,FVector(X,Y,H+20),FVector(W*Q+40,Dp*Q+40,40),Mix(C,.55f),300,FRotator::ZeroRotator,16);}
   if(H>9000){const float A=R.FRandRange(900,2000);Tube(TMetal,FVector(X,Y,H),FVector(X,Y,H+A),34,8,5,FColor(40,42,44),false);Box(TGlow,FVector(X,Y,H+A+30),FVector(90,90,90),FColor(190,24,14));}
   else if(V<.5f)Tube(TWood,FVector(X+W*.2f,Y-Dp*.2f,H+330),FVector(X+W*.2f,Y-Dp*.2f,H+760),200,200,10,FColor(58,48,40)); // a water tank, as on ours
  }
  // Streets on fire far below: only their glow on the walls between two rows of houses.
  static const float Burn[][3]={{-17200,8600,900},{-25800,-4300,1300},{-12900,21500,1100},{12900,17200,700},{25800,4300,1200},{4300,-30100,1000}};
  for(const auto& P:Burn)for(int k=0;k<4;k++)Box(TGlow,FVector(P[0]+R.FRandRange(-300,300),P[1]+R.FRandRange(-1500,1500),60+k*70),FVector(R.FRandRange(120,420),R.FRandRange(200,900),R.FRandRange(60,P[2]*.3f)),Mix(FColor(230,88,22),R.FRandRange(.25f,.7f)),300,FRotator::ZeroRotator,16);
 }
};
