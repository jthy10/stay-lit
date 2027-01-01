// Outside the Meridian: the station under the avenue, the avenue, the forecourt, the city round it.
static UProceduralMeshComponent* AirSteam(USceneComponent* Root,FVector P,float Size,FLinearColor Tint,float Thick); // Air.inl, which comes later
struct FHotelStreet:FHotelFloors {
 static constexpr float AvW=1200,AvS=-7600,CrS=-2400,CrN=-1200,Front=-800; // half the avenue, its south end, the cross street, the building line
 // A city building: a collider and four sheets of windows. Edges on multiples of 200, height of 330.
 void Block_(FTownRect A,float H,FColor C,bool Hard=true,float From=0){
  const FVector P((A.X0+A.X1)*.5,(A.Y0+A.Y1)*.5,0);if(Hard)Solid(P+FVector(0,0,H*.5f),FVector(A.W(),A.D(),H),0,TEXT("Stone"));if(Blind)return;
  const auto Side=[&](FVector U,FVector V){const FVector D(0,0,1);const int N=FMath::Max(1,int(H/2310));for(int k=0;k<N;k++){const float Za=FMath::Lerp(From,H,float(k)/N),Zb=FMath::Lerp(From,H,float(k+1)/N);Quad(TCityWin,U+D*Za,V+D*Za,V+D*Zb,U+D*Zb,C,200);}};
  Side(FVector(A.X0,A.Y0,0),FVector(A.X1,A.Y0,0));Side(FVector(A.X1,A.Y0,0),FVector(A.X1,A.Y1,0));Side(FVector(A.X1,A.Y1,0),FVector(A.X0,A.Y1,0));Side(FVector(A.X0,A.Y1,0),FVector(A.X0,A.Y0,0));
  const float Own_Z=((int(FMath::Abs(A.X0))/100*2+int(FMath::Abs(A.Y0))/100)%5)*1.3f; // the ledges of neighbours run into each other: never at one height
  Box(TConcrete,P+FVector(0,0,H+20+Own_Z),FVector(A.W()+30,A.D()+30,40),Mix(C,.8f),300);Box(TConcrete,P+FVector(A.W()*.1,0,H+150),FVector(A.W()*.3,A.D()*.3,260),Mix(C,.6f),300);
  if(From>1){Box(TCityBrick,P+FVector(0,0,From*.5f),FVector(A.W(),A.D(),From),Mix(C,.9f),300,FRotator::ZeroRotator,48);Box(TConcrete,P+FVector(0,0,From+Own_Z),FVector(A.W()+24,A.D()+24,26),Mix(C,.8f),300);}
 }
 // A shop front before a house wall, facing -Y: plinth, show window, door, fascia with the name, awning. How_: 0 the light still burns, 1 dark,
 // 2 the shutter is down, 3 boarded up. It stands 44 out from the wall, with one collider.
 void Shop_(FVector P,float Yaw,float W,int How_,const TCHAR* Name,FColor C,FColor Lamp_=FColor(255,206,140)){
  const float D=44,L=-W*.5f,E=W*.5f,Dx=E-74,X0=L+18,X1=Dx-66,Xm=(X0+X1)*.5f,Ww=X1-X0;FTurn T(*this,P,Yaw);FOwn Own(*this,FVector::ZeroVector);Solid(FVector(0,-D*.5f,166),FVector(W,D,332),0,TEXT("Stone"));
  if(How_!=2)Solid(FVector(0,-D-60,232),FVector(W,104,10),0,TEXT("Cloth")); // the awning, far over everybody's head: the rain asks for something solid to stop at
  if(Blind)return;
  const FColor Wood_=Mix(C,.62f);for(float X:{L+9,X1+9,E-9})Box(TPanel,FVector(X,-D*.5f,131),FVector(18,D,262),Wood_,160);Box(TMarble,FVector(Xm,-D*.5f,27),FVector(Ww+4,D-4,54),FColor(76,72,68),200);
  Box(TFine,FVector(0,-D*.5f-3,291),FVector(W,D+6,58),C,200);Box(TConcrete,FVector(0,-D*.5f-6,326),FVector(W+8,D+20,12),FColor(128,122,112),200);for(float Z:{264.f,318.f})Box(TBrass,FVector(0,-D-7,Z),FVector(W-8,2,3),Gilt,100);
  Words(FVector(0,-D-7.4f,291),Name,38,How_==0?FColor(255,222,166):FColor(206,192,160),0,How_==0?SLit:SPaint);
  // the door, back in its recess
  Box(TDark,FVector(Dx+8,-3,131),FVector(116,5,262),FColor(14,14,15),160);Leaf(FVector(Dx-42,-16,0),0,100,214,1,false);Box(TPanel,FVector(Dx+8,-16,220),FVector(116,8,10),Wood_,160);Quad(TPane,FVector(Dx-50,-16,225),FVector(Dx+66,-16,225),FVector(Dx+66,-16,262),FVector(Dx-50,-16,262),FColor(40,50,50));
  if(How_==2){for(float Z=58;Z<258;Z+=12)Box(TMetal,FVector(Xm,-D+7,Z+5),FVector(Ww,5,10.4f),Shade(FColor(120,124,120)),160,FRotator(0,0,14));Box(TMetal,FVector(Xm,-D+8,258),FVector(Ww,14,14),FColor(96,98,96),160);Grime(GRust,Xm,120,Ww*.8f,150,Rusty,D-3);}
  else{
   if(How_==0)Quad(TLit,FVector(X0,-3,56),FVector(X1,-3,56),FVector(X1,-3,262),FVector(X0,-3,262),Mix(Lamp_,.42f),200);else Box(TFine,FVector(Xm,-3,158),FVector(Ww,4,208),FColor(70,66,60),160);
   Box(TWood,FVector(Xm,-D*.5f+2,57),FVector(Ww,D-8,5),FColor(120,96,70),140);for(int s:{0,1}){const float Z=s?140:59.5f;if(s)Box(TWood,FVector(Xm,-12,137),FVector(Ww-20,18,4),FColor(120,96,70),140);
    for(float X=X0+20;X<X1-16;X+=R.FRandRange(22,46)){const float Hh=R.FRandRange(12,s?40:62),Rd=R.FRandRange(4,11);const FColor Q=Shade(R.FRand()<.5f?C:FColor(168,150,120),.6f,1.3f);if(R.FRand()<.5f)Box(TFine,FVector(X,s?-12:-20,Z+Hh*.5f),FVector(Rd*1.8f,14,Hh),Q,60,FRotator(0,R.FRandRange(-16,16),0));else Tube(TFine,FVector(X,s?-12:-20,Z),FVector(X,s?-12:-20,Z+Hh),Rd*.75f,Rd*.5f,12,Q);}}
   if(How_==3)for(int i=0;i<8;i++)Box(TWood,FVector(Xm+R.FRandRange(-6,6),-D+R.FRandRange(-1,2),70+i*25),FVector(Ww+R.FRandRange(-6,20),3,19),Shade(FColor(150,122,88)),120,FRotator(R.FRandRange(-3.5f,3.5f),0,0));
   else Quad(TPane,FVector(X0,-D+5,54),FVector(X1,-D+5,54),FVector(X1,-D+5,262),FVector(X0,-D+5,262),FColor(40,50,50));
   for(float U:{0.f,.5f,1.f})Box(TSteelB,FVector(FMath::Lerp(X0+2,X1-2,U),-D+5,158),FVector(4,6,208),FColor(150,146,136),100);Box(TSteelB,FVector(Xm,-D+5,212),FVector(Ww,6,4),FColor(150,146,136),100);
   // awning in strips, front edge at 206
   const int N=FMath::Max(4,int(W/38));const float Sw=W/N;const auto Sag=[&](float X){return 3*FMath::Sin(X*.031f+Yaw);};for(int i=0;i<N;i++){if(How_&&R.FRand()<.12f)continue;const float A=L+i*Sw,B=A+Sw;const FColor K=i%2?Mix(C,.9f):FColor(196,188,170);Sheet(TCloth,FVector(A,-D-112,206+Sag(A)),FVector(B,-D-112,206+Sag(B)),FVector(B,-D-8,258),FVector(A,-D-8,258),K);const float Dn=R.FRandRange(15,19);Sheet(TCloth,FVector(A,-D-112,206+Sag(A)-Dn),FVector(B,-D-112,206+Sag(B)-Dn),FVector(B,-D-112,206+Sag(B)),FVector(A,-D-112,206+Sag(A)),K);}
   Tube(TMetal,FVector(L,-D-112,206),FVector(E,-D-112,206),1.4f,1.4f,6,FColor(120,120,116));for(float X:{L+3,E-3})Tube(TMetal,FVector(X,-D-2,206),FVector(X,-D-112,206),1.2f,1.2f,6,FColor(120,120,116));}
  if(How_==0){Light(FVector(Xm,-D-60,150),Lamp_,560,2300,.5f,R.FRand()<.3f?1:0);
   // a sign that hangs out over the pavement, read from both ways
   FTurn B(*this,FVector(L+24,-D-46,392),90);Box(TMetal,FVector::ZeroVector,FVector(76,9,44),Mix(C,.7f),160);Tube(TMetal,FVector(46,0,14),FVector(38,0,14),1.6f,1.6f,6,FColor(80,80,78));for(int e:{0,1}){FTurn Q(*this,FVector::ZeroVector,e*180);Words(FVector(0,-5.2f,0),TEXT("OPEN"),22,FColor(255,120,70),0,SLit);}Light(FVector(0,0,-40),FColor(255,110,70),380,900,.6f);}
 }
 void Shops(){
  static const TCHAR* Names[]={TEXT("LUNCHEONETTE"),TEXT("CITY LOANS"),TEXT("HALE & SONS TAILORS"),TEXT("PHARMACY"),TEXT("RECORDS"),TEXT("SHOE REPAIR"),TEXT("LIQUORS"),TEXT("CAMERAS"),TEXT("SQUARE BAKERY"),TEXT("BOOKS & MAPS"),TEXT("FURS"),TEXT("HARDWARE")};
  static const FColor Coats_[]={FColor(120,40,36),FColor(40,66,86),FColor(44,78,58),FColor(132,104,52),FColor(70,54,84),FColor(98,62,40)};static const int How[]={0,2,3,1,0,2,3,0,1,2,1,3};
  static const FColor Lamps_[]={FColor(255,206,140),FColor(200,226,236),FColor(255,178,110)};
  const float Ys[]={AvS,-6400,-5000,-3600,CrS};for(int e:{0,1})for(int k=0;k<4;k++){const float A=Ys[k]+(k?40:260),B=Ys[k+1]-40,W=(B-A)/3;for(int i=0;i<3;i++){const int N=(e*5+k*3+i)%12;Shop_(FVector(e?AvW:-AvW,A+W*(i+.5f),12),e?-90:90,W-14,How[N],Names[N],Coats_[(N*5+e)%6],Lamps_[(N+k)%3]);}}
  for(int i=0;i<3;i++)Shop_(FVector(-2300-i*440,Front,12),0,420,How[(i*4+3)%12],Names[(i*4+3)%12],Coats_[i+1]);for(int i=0;i<2;i++)Shop_(FVector(2690+i*440,Front,12),0,420,i?2:0,Names[i?5:8],Coats_[4-i]);
 }
 // Lines on the road, worn by tyres.
 void Paint_(){
  if(Blind)return;const auto Bar=[&](float X,float Y,float W,float D,FColor C){Quad(TAsphalt,FVector(X-W*.5f,Y-D*.5f,.75f),FVector(X+W*.5f,Y-D*.5f,.75f),FVector(X+W*.5f,Y+D*.5f,.75f),FVector(X-W*.5f,Y+D*.5f,.75f),C,400);};
  const FColor White_(255,252,240),Yellow(255,196,60);for(float Y=AvS+300;Y<CrS-420;Y+=520)for(int e:{-1,1})Bar(e*450,Y,13,230,White_);for(int e:{-1,1})Bar(e*13,(AvS+CrS)*.5f-120,11,CrS-AvS-560,Yellow);
  for(int i=0;i<14;i++){const float X=-845+i*130;Bar(X,CrS-150,58,260,White_);}Bar(0,CrS-330,1780,34,White_);
 }
 // Steam out of the street: the city's pipes still run hot.
 void Steaming(FVector P){
  Model(TEXT("manhole"),P+FVector(0,0,-3),20);if(Blind)return;Light(P+FVector(0,0,90),FColor(255,184,120),420,700,1.4f);const FVector W=At(P+FVector(0,0,6));
  if(Baking()||Far(At(P))||AirSteam(Root,At(P),1.6f,FLinearColor(.70f,.73f,.76f),.26f))return; // without its material: the puffs a hot gun makes
  Alive([W,Wait=0.f](AField* A,const FVector& Eye,float Step) mutable{if((Wait-=Step)>0)return;Wait=.09f;if(FVector::DistSquared(Eye,W)>FMath::Square(4200.))return;if(auto Fx=AGunFX::Get(A))Fx->Steam(W+FVector(FMath::FRandRange(-22.f,22.f),FMath::FRandRange(-22.f,22.f),0),FVector(FMath::FRandRange(-.12f,.12f),FMath::FRandRange(-.12f,.12f),1),1.5f);});
 }
 void Station(){
  static const FStopLook L={TEXT("MERIDIAN SQUARE"),TEXT("SKYBREAK RELAY"),TEXT("END OF LINE"),4,0,FColor(120,40,46),600,330,560,620};FOwn Own(*this,FVector(17,17,0));const auto& S=Night::StopOf(8);FDown D;D.Rise=float(-S.At.Z);
  FHall H(*this,S);Hall(L);Furnish(L,-1,{1,2,1,1,2,1,0});const FVector Foot=FootOf(L);Descent(L,Foot,90,D);const auto W=D.WellRect();Pit(Span(-D.Wide*.5-46,Foot.Y+W.X0-20,D.Wide*.5+46,Foot.Y+D.Len()+44));
  // a wall round the opening above, 1 m high, open at the top step
  {FTurn T(*this,FVector(0,Foot.Y,D.Rise),0);const float Y0=W.X0-20,Y1=D.Len();for(int e:{-1,1}){Solid(FVector(e*(D.Wide*.5f+23),(Y0+Y1)*.5f,52),FVector(46,Y1-Y0,104),0,TEXT("Stone"));Box(TMarble,FVector(e*(D.Wide*.5f+23),(Y0+Y1)*.5f,50),FVector(46,Y1-Y0,100),FColor(150,142,130),200);Box(TBrass,FVector(e*(D.Wide*.5f+23),(Y0+Y1)*.5f,103),FVector(56,Y1-Y0+8,7),Gilt,160);}
   Solid(FVector(0,Y0-3,52),FVector(D.Wide+92,46,104),0,TEXT("Stone"));Box(TMarble,FVector(0,Y0-3,50),FVector(D.Wide+92,46,100),FColor(150,142,130),200);Box(TBrass,FVector(0,Y0-3,103),FVector(D.Wide+100,56,7),Gilt,160);
   Quad(TConcrete,FVector(-D.Wide*.5,Y1-6,.4),FVector(D.Wide*.5,Y1-6,.4),FVector(D.Wide*.5,Y1+44,.4),FVector(-D.Wide*.5,Y1+44,.4),FColor(150,142,130),200);Deck(FVector(0,Y1+22,-12),FVector(D.Wide+92,46,24));} // the pit reaches 44 past the last step
  Mark(TEXT("station_arrive"),FVector(0,330,0),90);
 }
 void Streets(){
  const FColor Tar(96,98,102),Kerb(132,130,124);
  Ground(Span(-900,AvS,900,CrS),TAsphalt,.2f,Tar,400);Ground(Span(-3800,CrS,3800,CrN),TAsphalt,.2f,Tar,400);Ground(Span(1995,CrN,2400,2600),TAsphalt,.2f,Tar,400);
  for(int e:{-1,1}){Ground(Span(e*900,AvS,e*AvW,CrS),TConcrete,12,Kerb,300);Deck(FVector(e*1050,(AvS+CrS)*.5f,4),FVector(300,CrS-AvS,16));Box(TConcrete,FVector(e*900,(AvS+CrS)*.5f,5.5f),FVector(16,CrS-AvS,14),Mix(Kerb,.9f),300);}
  Ground(Span(-3800,CrN,1995,-700),TConcrete,12,Kerb,300);Deck(FVector(-902,-950,4),FVector(5796,500,16));Box(TConcrete,FVector(-902,CrN,5.5f),FVector(5796,16,14),Mix(Kerb,.9f),300);Ground(Span(2400,CrN,3800,Front),TConcrete,12,Kerb,300);Deck(FVector(3100,-1000,4),FVector(1400,400,16));
  // neighbours
  static const FColor Cs[]={FColor(120,104,90),FColor(104,98,96),FColor(132,112,92),FColor(96,90,88),FColor(126,116,106)};
  const float Ys[]={AvS,-6400,-5000,-3600,CrS};const float Hs[2][4]={{2970,4290,3630,5280},{3960,2640,4950,3300}};for(int e=0;e<2;e++)for(int k=0;k<4;k++)Block_(e?Span(AvW,Ys[k],3800,Ys[k+1]):Span(-3800,Ys[k],-AvW,Ys[k+1]),Hs[e][k],Cs[(k+e*2)%5],true,330);
  Block_(Span(-3800,Front,-2000,2400),2640,Cs[1],true,330);Block_(Span(2400,Front,3800,2600),3300,Cs[3],true,330);Block_(Span(-3800,2400,2400,4000),1980,Cs[4]);Block_(Span(-3800,-9400,3800,AvS),3960,Cs[2],true,330);
  // both ends of the cross street: what the city piled up when it still hoped to hold
  for(int e:{-1,1}){Shut(Span(e*2700,CrS,e*3000,Front),300);Solid(FVector(e*3000,-1600,600),FVector(40,1700,1200),0,TEXT("Stone"));}
  Shops();Paint_();for(const FVector& P:{FVector(190,-5650,0),FVector(-250,-2850,0),FVector(640,-1500,0)})Steaming(P);
  Coach(FVector(-330,-4320,0),68,940,FColor(150,146,130),TEXT("14  CROSSTOWN"),false); // it stopped across the road and people got out
  // the skyline
  if(!Blind){FOwn Own(*this,FVector(5,9,0));for(int i=0;i<26;i++){const float A=i*2*PI/26+R.FRandRange(-.08f,.08f),D=R.FRandRange(7200,11000);const double X=FMath::GridSnap(FMath::Cos(A)*D,200.),Y=FMath::GridSnap(FMath::Sin(A)*D-1500,200.);const int W=R.RandRange(4,8)*200,H=R.RandRange(12,30)*330;if(FMath::Abs(X)<4600&&Y>-10000&&Y<4600)continue;Block_(Span(X-W,Y-W,X+W,Y+W),H,Shade(Cs[i%5],.6f,.9f),false);}}
  // the way in
  {const FColor C=Gilt;Box(TBrass,FVector(0,-890,372),FVector(900,390,26),C,160);Box(TTerra,FVector(0,-890,398),FVector(880,370,26),FColor(120,40,46),160);for(int e:{-1,1}){Tube(TBrass,FVector(e*410,-1060,12),FVector(e*410,-1060,360),9,9,14,C);Solid(FVector(e*410,-1060,186),FVector(18,18,350),0,TEXT("Metal"));}Solid(FVector(0,-890,385),FVector(900,390,50),0,TEXT("Metal"));Lay(Span(-200,-1190,200,-700),{},TCarpet,FColor(110,28,34),12.8f);
   for(int e:{-1,0,1})Fitting_(FVector(e*280,-890,358),e<1,Warm,700,3600,e<0?1:0);Words(FVector(0,-1086,386),TEXT("THE MERIDIAN"),44,FColor(255,196,110),0,SLit);}
  Mark(TEXT("street"),FVector(0,-6700,0),90);Mark(TEXT("entrance"),FVector(0,-1300,0),90);
  for(int e:{-1,1})for(int k=0;k<4;k++){const float Y=-6900+k*1300;Model(TEXT("h_citylight"),FVector(e*940,Y,12),e>0?90:-90);Solid(FVector(e*940,Y,290),FVector(20,20,560),0,TEXT("Metal"));if((k*2+(e>0))%3)Light(FVector(e*770,Y,760),FColor(255,170,96),2000,17000,.9f,k==2?2:0);}
  // where they come from: doorways in the side streets and the alley
  for(const FVector& P:{FVector(-1075,-7475,12),FVector(1075,-7475,12),FVector(2225,2325,0),FVector(2225,-575,0),FVector(-2575,-1525,0),FVector(2575,-1525,0),FVector(-2575,-975,12)})Entry(P);
  for(const FVector& P:{FVector(0,-6700,0),FVector(700,-5000,0),FVector(-700,-3500,0),FVector(0,-1800,0),FVector(-2400,-1800,0),FVector(2400,-1800,0),FVector(2200,1725,0),FVector(0,-1000,12)})Check(P);
  // what stands on the pavements
  for(const FVector& P:{FVector(-930,-2480,12),FVector(930,-2480,12),FVector(-930,-1130,12),FVector(930,-1130,12)})Prop(TEXT("h_trafficlight"),P,P.Y<-2000?0:180,1,FColor::White,TEXT("Metal"),.5f);Prop(TEXT("h_foodcart"),FVector(-1030,-5850,12),-90);Prop(TEXT("h_foodcart"),FVector(700,-930,12),10);for(int i=0;i<5;i++)Prop(TEXT("h_newsbox"),FVector(i<3?980:-980,-6300+i*330+(i%3)*56,12),i<3?90:-90);Prop(TEXT("hydrant"),FVector(-960,-3400,12),0);for(const FVector& P:{FVector(-1120,-4700,12),FVector(1120,-3300,12)})Prop(TEXT("bench_street"),P,P.X<0?-90:90,1,FColor::White,TEXT("Wood"));for(int i=0;i<4;i++)Prop(TEXT("barrier_striped"),FVector(-420+i*260+(i>1?120:0),-2560,0),i*7-10);Prop(TEXT("h_luggage_cart"),FVector(-330,-960,12),30);Prop(TEXT("h_luggage_cart"),FVector(520,-1080,12),100);for(const FVector& P:{FVector(-1130,-6200,12),FVector(1130,-5200,12),FVector(-1500,-860,12),FVector(1650,-850,12)})Prop(TEXT("trashbag"),P,P.X*.1f,1,FColor::White,TEXT("Cloth"));Prop(TEXT("bin"),FVector(2330,600,0),90);Prop(TEXT("bin"),FVector(2330,820,0),90);Prop(TEXT("container"),FVector(2280,1240,0),90);
  RedBarrel(FVector(-600,-5080,0),20);
  {FOwn Own(*this,FVector(3,3,0));for(const FVector4& W:{FVector4(420,-6100,80,1),FVector4(-480,-5300,-100,0),FVector4(300,-4500,20,1),FVector4(-560,-3300,95,1),FVector4(560,-3100,70,0),FVector4(-1500,-1900,10,1),FVector4(1500,-1650,170,0),FVector4(-520,-2050,40,1)})Car(FVector(W.X,W.Y,0),W.Z,W.W>0);}
 }
};
