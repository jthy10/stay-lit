// The old City Loop platform and the way to it. Included by MetroTerminal.inl.
//
// Opened in 1904, walled off when the trains grew too long for it: one tiled vault from wall to wall,
// carried on ribs, with leaded skylights along the crown. One of those has come down and lies in a
// heap across the platform edge, which makes it a way up from the track. North of the hall two
// passages and a block of staff rooms lead to platform 1.
struct FMetroVault:FMetroTunnels {
 // The vault is half an ellipse over the whole width: Spring is where it leaves the walls.
 static constexpr float LoopY=(VaultN+VaultS)*.5f,LoopHalf=(VaultN-VaultS)*.5f,Spring=250,LoopRise=370,LoopBay=450;
 static constexpr float FallX=VaultW+3.5f*LoopBay,FallY=-2690; // where the skylight fell
 const FColor LoopTile=FColor(198,190,164),LoopBrown=FColor(92,58,36),Brass=FColor(176,136,66),Oak=FColor(116,82,54);
 static FVector LoopArc(double X,double A,double In=0){return FVector(X,LoopY+(LoopHalf-In)*FMath::Cos(A),Spring+(LoopRise-In)*FMath::Sin(A));}
 // A plain tiled wall from A to B, seen from the left of that direction turned by Yaw. The colour band runs along the top.
 void LoopWall(FVector Mid,float Yaw,float L,float H,int Where,FColor Band_,TArray<FGap> Gaps={}){
  FTurn T(*this,Mid,Yaw);FSkin S;S.Out=S.In=TSubway;S.To=LoopTile;S.Ti=Mix(White,.86f);S.Frame=Oak;S.Trim=Band_;S.Age=.7f;
  const TArray<FGap> Holes=Gaps;WallRun(L,H,Gaps,S,Where);
  FOwn Own(*this,FVector(0,0,H));float From=-L*.5f;const auto Run=[&](float X0,float X1){
   if(X1-X0<8)return;const float X=(X0+X1)*.5f,W=X1-X0;
   Trim(TSubway,FVector(X,-2,17),FVector(W,5,34),LoopBrown);Trim(TSubway,FVector(X,-1.6f,38),FVector(W,4,7),Band_);
   if(H>200){Trim(TSubway,FVector(X,-1.6f,H-34),FVector(W,4,22),Band_);Trim(TSubway,FVector(X,-1.8f,H-18),FVector(W,4.4f,5),Buff);Trim(TSubway,FVector(X,-1.8f,H-50),FVector(W,4.4f,5),LoopBrown);}
   for(float U=X0+90;U<X1-60;U+=R.FRandRange(150,330)){const float K=R.FRand();
    if(K<.40f)Grime(GStreak,U,H-80,R.FRandRange(90,200),R.FRandRange(120,190),Streak,3);else if(K<.55f)Grime(GCrack,U,R.FRandRange(80,170),150,150,Mix(LoopTile,.3f),3);
    else if(K<.72f)Grime(GMold,U,60,R.FRandRange(130,260),110,Mould,3);else if(K<.82f)Grime(GFrost,U,H-70,110,140,Lime,3);else if(K<.88f)Grime(GBlood,U,110,120,130,Gore,3);
    if(R.FRand()<.45f)for(int k=0;k<5;k++)Box(TPlaster,FVector(U+R.FRandRange(-40,40),-.6f,R.FRandRange(50,H-60)),FVector(15.4f,1.6f,7.4f),Shade(FColor(96,88,76),.7f),90,FRotator::ZeroRotator,8);} // tiles gone from the bed
  };
  for(const auto& G:Holes){Run(From,G.X-G.W*.5f);From=G.X+G.W*.5f;}Run(From,L*.5f);
 }
 // A bronze lantern someone lit: small, warm and not to be missed in the dark.
 void LoopLantern(FVector P,float Power=2400,int Flicker=1){
  Tube(TMetal,P,P+FVector(0,0,4),9,8,9,Brass);Tube(TGlow,P+FVector(0,0,4),P+FVector(0,0,20),5,5,8,FColor(255,190,104));Tube(TMetal,P+FVector(0,0,20),P+FVector(0,0,28),9,3,9,Brass);
  Light(P+FVector(0,0,34),Tungsten,760,Power,.7f,Flicker);
 }
 void LoopBench(float X){
  const FVector P(X,VaultN-34,0);FOwn Own(*this,P);FTurn T(*this,P,180);const FColor C=Shade(Oak,.8f);
  for(int i=0;i<4;i++)Box(TWood,FVector(0,-14+i*11,46),FVector(230,9,4),Shade(C),140);for(int i=0;i<4;i++)Box(TWood,FVector(0,-22-i*2.f,58+i*13),FVector(230,4,10),Shade(C),140,FRotator(0,0,-8));
  for(int i=-2;i<3;i++){Box(TRust,FVector(i*56,2,22),FVector(6,40,44),FColor(40,58,46),140);if(i>-2&&i<2)Tube(TRust,FVector(i*56,-20,66),FVector(i*56,20,60),2,2,6,FColor(40,58,46));}
 }
 // Mosaic name tablet on a wall at y=0.
 void LoopTablet(FVector P,float K=1){
  FTurn T(*this,P,0);Box(TSubway,FVector(0,-2,0),FVector(330*K,6,96*K),Green,160,FRotator::ZeroRotator,8);Box(TSubway,FVector(0,-3,0),FVector(312*K,6,78*K),Buff,160,FRotator::ZeroRotator,8);Box(TSubway,FVector(0,-4,0),FVector(296*K,6,62*K),Navy,160,FRotator::ZeroRotator,8);
  for(int e:{-1,1})Box(TSubway,FVector(e*166*K,-3,0),FVector(16*K,9,112*K),LoopBrown,160,FRotator::ZeroRotator,8);Words(FVector(0,-7.8f,0),TEXT("CITY LOOP"),46*K,FColor(212,186,122));Grime(GDirt,30,-10,260*K,80*K,Soil,8.4f);
 }
 // Where a rib comes down over an opening it cannot have a pier: it ends on a corbel, on a flat arch of cut stones.
 void Corbel(){
  for(int k=0;k<9;k++){const float Out=k%2?15.f:16.4f,Z0=225.2f,Z1=254;const auto Joint=[](int i,bool Low){const float X=-146+292*i/9.f;return Low&&i>0&&i<9?X*.88f:X;};
   const float A=Joint(k,true),B=Joint(k+1,true),C=Joint(k+1,false),D=Joint(k,false);const int M=k%2?TSubway:TConcrete;const FColor T=k%2?Green:FColor(158,150,134);
   Quad(M,FVector(A,-Out,Z0),FVector(B,-Out,Z0),FVector(C,-Out,Z1),FVector(D,-Out,Z1),T,160);Quad(M,FVector(A,-Out,Z0),FVector(A,2,Z0),FVector(B,2,Z0),FVector(B,-Out,Z0),T,160);Quad(M,FVector(D,-Out,Z1),FVector(C,-Out,Z1),FVector(C,2,Z1),FVector(D,2,Z1),T,160);
   Quad(M,FVector(A,2,Z0),FVector(A,-Out,Z0),FVector(D,-Out,Z1),FVector(D,2,Z1),T,160);Quad(M,FVector(B,-Out,Z0),FVector(B,2,Z0),FVector(C,2,Z1),FVector(C,-Out,Z1),T,160);}
  Box(TConcrete,FVector(0,-6,265),FVector(50,22,22),FColor(158,150,134),160);Box(TConcrete,FVector(0,-11,287),FVector(66,34,22),FColor(158,150,134),160);
 }
 // ---- the hall ---------------------------------------------------------------------
 void LoopShell(){
  const float L=VaultE-VaultW,Mx=(VaultE+VaultW)*.5f;
  // Floors.
  Deck(FVector(Mx,(VaultN+VaultEdge)*.5f,-60),FVector(L,VaultN-VaultEdge,120));Deck(FVector(Mx,(VaultEdge+VaultS)*.5f,Bed-10),FVector(L,VaultEdge-VaultS,20),TEXT("Dirt"));
  for(float X=VaultW;X<VaultE;X+=LoopBay){Box(TTile,FVector(X+LoopBay*.5f,(VaultN+VaultEdge)*.5f+16,-3),FVector(LoopBay,VaultN-VaultEdge-32,6),Shade(FColor(150,142,124),.9f),190,FRotator::ZeroRotator,31);Box(TBallast,FVector(X+LoopBay*.5f,(VaultEdge+VaultS)*.5f,Bed-3),FVector(LoopBay,VaultEdge-VaultS,6),Shade(FColor(108,101,91),.85f),190,FRotator::ZeroRotator,31);
   Box(TSubway,FVector(X+LoopBay*.5f,VaultEdge+46,.1f),FVector(LoopBay-4,12,.8f),Green,160,FRotator::ZeroRotator,16);Box(TSubway,FVector(X+LoopBay*.5f,VaultN-22,.1f),FVector(LoopBay-4,12,.8f),Green,160,FRotator::ZeroRotator,16);
   for(int k=0;k<3;k++)Box(TConcrete,FVector(X+75+k*150,VaultEdge+15,-6),FVector(146,38,13),Shade(FColor(158,150,134),.8f),200);}
  {FTurn W(*this,FVector(Mx,VaultEdge,0),0);for(float X=-L*.5f;X<L*.5f;X+=LoopBay)Quad(TBrick,FVector(X,0,Bed),FVector(X+LoopBay,0,Bed),FVector(X+LoopBay,0,-10),FVector(X,0,-10),Shade(FColor(120,100,86),.8f));for(float X=-L*.5f+100;X<L*.5f;X+=260)Grime(X>0?GStreak:GMold,X+R.FRandRange(-40,40),-64,200,96,X>0?Streak:Mould,1.4f);}
  // Walls up to the springing.
  LoopWall(FVector(Mx,VaultN,0),0,L,Spring,0,Green,{{-2150-Mx,240,0,226,WayArch},{350-Mx,240,0,226,WayArch},{-900-Mx,176,0,226,WayDoor}});
  {TGuardValue<FTransform> Hold(F,F);LoopWall(FVector(Mx,VaultS,Bed),180,L,Spring-Bed,4,Green);}
  // East: the platform ends at a wall, the track goes on into the loop tunnel.
  LoopWall(FVector(VaultE,(VaultN+VaultEdge)*.5f-25,0),-90,VaultN-VaultEdge+50,Spring,0,Green);LoopWall(FVector(VaultE,VaultS+25,Bed),-90,50,Spring-Bed,0,Green);
  // Jambs where the hall's tile meets the walls of the tunnel and of the stair.
  const auto Jamb=[&](FVector A,FVector B){Box(TSubway,(A+B)*.5,B-A,LoopTile,300,FRotator::ZeroRotator,16);};
  Jamb(FVector(VaultE-.8f,-3265,Bed),FVector(VaultE+25,-3249.2f,Bed+Bore));Jamb(FVector(VaultE-.8f,-2600.8f,0),FVector(VaultE+25,-2585,Bed+Bore));
  Jamb(FVector(VaultW-26,-2000.8f,0),FVector(VaultW+.8f,-1985,438));Jamb(FVector(VaultW-26,-2465,0),FVector(VaultW+.8f,-2449.2f,396));Quad(TSubway,FVector(VaultW+.8f,-2600,0),FVector(VaultW+.8f,-2584,0),FVector(VaultW+.8f,-2584,Spring),FVector(VaultW+.8f,-2600,Spring),LoopTile,300);
  // West: the grand stair, and the other mouth of the loop, which has come in.
  LoopWall(FVector(VaultW,-1950,0),90,100,Spring,0,Green);LoopWall(FVector(VaultW,-2525,0),90,150,Spring,0,Green);LoopWall(FVector(VaultW,VaultS+25,Bed),90,50,Spring-Bed,0,Green);
  for(int e:{-1,1}){ // the lunettes above, and the lintels' arches
   const float X=e>0?VaultE:VaultW;Drape(TSubway,20,5,[&](int i,int j){const double Y=LoopY+e*LoopHalf*(1-2.*i/20),Q=FMath::Sqrt(FMath::Max(0.,1-FMath::Square((Y-LoopY)/LoopHalf)));return FVector(X,Y,Spring+LoopRise*Q*j/5);},LoopTile,300);
   Solid(FVector(X+e*14,LoopY,Spring+200),FVector(28,LoopHalf*2,400));if(e>0)Box(TConcrete,FVector(X+27,-2925,295),FVector(6,700,90),Damp);
   FTurn W(*this,FVector(X,LoopY,0),e>0?-90:90);const float C=(e>0?1:-1)*325.f;for(int k=0;k<19;k++){const double A=PI*(k+.5)/19;Box(k%2?TConcrete:TSubway,FVector(C+345*FMath::Cos(A),-7,Spring-20+110*FMath::Sin(A)),FVector(30,k%2?17.6f:16,46),k==9?Brass:k%2?FColor(158,150,134):Green,160,FRotator(FMath::RadiansToDegrees(FMath::Atan2(FMath::Cos(A)*110,FMath::Sin(A)*345))*-1,0,0));}
   LoopTablet(FVector(C*-.98f,-4,330),e>0?.9f:1);Words(FVector(0,-3,Spring+LoopRise-70),TEXT("1904"),62,Mix(Brass,1.1f));}
  // The vault. Bays 1, 3, 5 and 7 have a skylight; the one in bay 3 is a hole now.
  const double T0=FMath::Acos(150./LoopHalf);constexpr int Bays=int((VaultE-VaultW)/LoopBay);
  const auto Skin=[&](double X0,double X1,double A,double Z,int Nu,int Nv){Drape(TSubway,Nu,Nv,[&](int i,int j){return LoopArc(X0+(X1-X0)*i/Nu,A+(Z-A)*j/Nv);},LoopTile,300);};
  for(int k=0;k<Bays;k++){const double X=VaultW+k*LoopBay,M=X+LoopBay*.5;if(k%2==0){Skin(X,X+LoopBay,0,PI,4,30);continue;}
   Skin(X,X+LoopBay,0,T0,4,12);Skin(X,X+LoopBay,PI-T0,PI,4,12);Skin(X,M-110,T0,PI-T0,1,6);Skin(M+110,X+LoopBay,T0,PI-T0,1,6);LoopSkylight(M,k==3);}
  for(int k=0;k<=Bays;k++){const double X=FMath::Clamp(VaultW+k*double(LoopBay),VaultW+18.,VaultE-18.);const int N=26;const bool Over=FMath::Abs(X-350)<1; // over the way to platform 1
   for(int i=0;i<N;i++){const double A=PI*i/N,B=PI*(i+1)/N;const FVector P=LoopArc(X,A,9),Q=LoopArc(X,B,9),D=Q-P;const FRotator Way(0,0,-FMath::RadiansToDegrees(FMath::Atan2(D.Z,D.Y)));
    if(k==4&&i>9&&i<13)continue; // shaken loose when the skylight went
    if(Over&&!i){Burn(1);continue;} // the corbel is here
    Box(TSubway,(P+Q)*.5,FVector(40,D.Size()+3,18),i%2?LoopTile:Shade(FColor(212,206,184),.92f),160,Way);for(int e:{-1,1})Box(TSubway,(P+Q)*.5+FVector(e*23,0,0),FVector(i%3?7:8.4f,D.Size()+3,15),i%3?Green:LoopBrown,160,Way);}
   for(int s:{-1,1}){FTurn W(*this,FVector(X,s>0?VaultN:VaultS,s>0?0:Bed),s>0?0:180);const float H=s>0?Spring:Spring-Bed;if(Over&&s>0){Corbel();continue;}Box(TSubway,FVector(0,-7,H*.5f),FVector(44,14,H),LoopTile,160);Box(TConcrete,FVector(0,-10,H-8),FVector(62,22,26),FColor(158,150,134),160);Box(TConcrete,FVector(0,-10,16),FVector(56,20,32),LoopBrown,160);for(int e:{-1,1})Trim(TSubway,FVector(e*17,-15,H*.5f),FVector(5,3,H-60),Green);}}
  // Bullets and thrown acid stop at the vault as they should.
  const int N=12;for(int i=0;i<N;i++){const FVector P=LoopArc(0,PI*i/N,-9),Q=LoopArc(0,PI*(i+1)/N,-9),D=Q-P,M=(P+Q)*.5;const FRotator Way(0,0,-FMath::RadiansToDegrees(FMath::Atan2(D.Z,D.Y)));const bool Crown=i>=5&&i<=6;
   for(const FVector2D& S:Crown?TArray<FVector2D>{{VaultW,FallX-115},{FallX+115,VaultE}}:TArray<FVector2D>{{VaultW,VaultE}})Hull(FVector((S.X+S.Y)*.5,M.Y,M.Z),FVector(S.Y-S.X,D.Size()+6,20),Way,TEXT("Stone"),false);}
  Solid(FVector(FallX,LoopY,1010),FVector(300,400,20));
 }
 void LoopSkylight(double X,bool Fallen){
  FTurn T(*this,FVector(X,LoopY,0),0);const float Z=Spring+LoopRise,W=110,D=150,H=Fallen?1000.f:Z+56;const FColor Lead(44,48,46);
  for(int s=0;s<4;s++){FTurn Q(*this,s==0?FVector(0,-D,0):s==1?FVector(W,0,0):s==2?FVector(0,D,0):FVector(-W,0,0),s==0?180:s==1?-90:s==2?0:90);const float L=s%2?D*2:W*2;Quad(Fallen?TBrick:TSubway,FVector(-L*.5f,0,Z-14),FVector(L*.5f,0,Z-14),FVector(L*.5f,0,H),FVector(-L*.5f,0,H),Fallen?FColor(104,84,72):LoopTile);
   Box(TRust,FVector(0,-4,Z-12),FVector(L+10,12,14),FColor(52,74,60),160);if(Fallen)for(int k=0;k<3;k++)Grime(GStreak,R.FRandRange(-60,60),Z+90+k*90,110,120,Streak,2);}
  if(!Fallen){
   Quad(TGlow,FVector(-W,-D,H),FVector(-W,D,H),FVector(W,D,H),FVector(W,-D,H),FColor(30,42,48));FOwn Own(*this,FVector::ZeroVector);
   for(int i=1;i<5;i++)Box(TRust,FVector(-W+i*W*.4f,0,H-5),FVector(5,D*2,6),Lead,160);for(int i=1;i<7;i++)Box(TRust,FVector(0,-D+i*D*2/7,H-5),FVector(W*2,5,6),Lead,160);
   for(int i=0;i<5;i++)for(int j=0;j<7;j++)if(R.FRand()<.42f)Box(TDark,FVector(-W+(i+.5f)*W*.4f,-D+(j+.5f)*D*2/7,H-2),FVector(W*.38f,D*.27f,2),R.FRand()<.5f?FColor(14,15,14):FColor(48,58,50),160);
   Light(FVector(0,0,Z-90),FColor(120,156,176),1050,2300,.9f);return;
  }
  // The street far above, through what is left of the frame.
  Quad(TGlow,FVector(-W,-D,H),FVector(-W,D,H),FVector(W,D,H),FVector(W,-D,H),FColor(96,122,142));for(int i=0;i<5;i++)Box(TConcrete,FVector(-96+i*48,R.FRandRange(-90,90),H-30-i*9),FVector(R.FRandRange(60,130),R.FRandRange(70,150),26),Shade(Dry,.6f),200,FRotator(R.FRandRange(-24,24),R.FRandRange(0,90),R.FRandRange(-20,20)));
  for(int i=0;i<4;i++){const FVector P((i%2?1:-1)*W,-D+60+i*66,Z-6);Tube(TRust,P,P+FVector((i%2?-1:1)*R.FRandRange(20,60),R.FRandRange(-20,20),-R.FRandRange(40,120)),2.6f,2,5,Lead);}
  Swing(FVector(-60,-120,Z-10),20,3,.5f,[&](){Box(TRust,FVector(0,0,-70),FVector(5,5,140),Lead,160);Box(TRust,FVector(34,0,-120),FVector(68,4,5),Lead,160);Box(TGlass,FVector(30,0,-94),FVector(56,2,44),FColor(26,34,36),160);});
  Light(FVector(0,-60,430),FColor(150,186,210),1250,5200,1.2f);Noise(FAtmosphere::Drip,FVector(0,-90,20));
  if(!Blind&&!Baking()){auto S=Part<USpotLightComponent>(Root,At(FVector(10,40,H-60)));S->SetRelativeRotation(FRotator(-88,-90,0));S->SetLightColor(FLinearColor(.52f,.74f,1));S->SetIntensity(380000);S->SetAttenuationRadius(1700);S->SetInnerConeAngle(8);S->SetOuterConeAngle(15);S->SetVolumetricScatteringIntensity(9);S->SetSourceRadius(20);S->SetCastShadows(true);S->MaxDrawDistance=5600;S->MarkRenderStateDirty();LightCount++;}
 }
 // Track, its steps, the water lying in it and the collapsed west mouth.
 void LoopTrack(){
  const float Y=(VaultS+VaultEdge)*.5f;
  {TGuardValue<int> G(Band,1);for(float X=VaultW+30;X<VaultE;X+=68)if(FMath::Abs(X-FallX)>280)Box(TWood,FVector(X,Y+R.FRandRange(-6,6),Bed+3),FVector(24,250,10),Shade(FColor(74,58,44),.7f),150,FRotator(0,R.FRandRange(-2,2),0));}
  for(int s:{-1,1})for(float X=VaultW;X<VaultE;X+=LoopBay){Box(TRust,FVector(X+LoopBay*.5f,Y+s*72,Bed+11),FVector(LoopBay-1,7,8),Shade(FColor(98,62,42),.8f),160);Box(TRust,FVector(X+LoopBay*.5f,Y+s*72,Bed+7),FVector(LoopBay-1,15,3),FColor(70,44,32),160);}
  for(float X=VaultW;X<VaultE;X+=LoopBay){Box(TRust,FVector(X+LoopBay*.5f,VaultS+90,Bed+18),FVector(LoopBay-6,8,9),FColor(92,60,42),160);Box(TWood,FVector(X+LoopBay*.5f,VaultS+90,Bed+32),FVector(LoopBay-10,26,4),Shade(FColor(120,104,70),.8f),160);}
  for(const FVector& P:{FVector(-2350,-2632,Bed),FVector(120,-2632,Bed)}){ // steps, with a landing level with the platform
   Flight(P,0,-Bed,160,TConcrete,FColor(140,132,118),1,false);const float X=P.X+RunOf(-Bed);Deck(FVector(X+57,P.Y,-60),FVector(120,160,120));Box(TConcrete,FVector(X+57,P.Y,-60),FVector(120,160,120),FColor(140,132,118),200);}
  Quad(TWater,FVector(-640,VaultS,Bed+4),FVector(80,VaultS,Bed+4),FVector(80,VaultEdge,Bed+4),FVector(-640,VaultEdge,Bed+4),Stale,300);
  for(int i=0;i<7;i++)Stain(i%2?GPuddle:GDirt,FVector(R.FRandRange(-2400,700),R.FRandRange(-3200,-2700),Bed),R.FRandRange(220,420),200,R.FRandRange(0,360),i%2?FColor(16,17,15):Soil);
  Strew({VaultW+200,VaultS+60,VaultE-40,VaultEdge-60},Bed+1,44,{LRubble,LRubble,LPaper,LCans,LBone,LSplinter});
  // The west mouth: the tunnel beyond is full of the street.
  Solid(FVector(VaultW-30,Y,65),FVector(260,652,370));Drape(TYard,14,22,[&](int i,int j){const double U=double(i)/14,V=VaultEdge-60-660.*j/22;return FVector(VaultW+190-300*U+16*Rough(V,i*40,90),V,Bed-4+390*FMath::Pow(U,.8)+34*Rough(V,i*60,120)*FMath::Sin(U*PI));},FColor(92,82,70),240);
  for(int i=0;i<13;i++){const float U=R.FRand();Box(i%3?TConcrete:TAsphalt,FVector(VaultW+150-200*U,VaultS+80+R.FRandRange(0,560),Bed+330*U+10),FVector(R.FRandRange(70,190),R.FRandRange(60,140),R.FRandRange(16,34)),Shade(Dry,.6f),200,FRotator(R.FRandRange(10,46),R.FRandRange(-40,40),R.FRandRange(-20,20)));}
  for(int i=0;i<6;i++){const FVector P(VaultW+60,VaultS+100+i*96,Bed+R.FRandRange(120,250));Tube(TRust,P,P+FVector(R.FRandRange(60,150),R.FRandRange(-30,30),R.FRandRange(-40,40)),2,1.6f,5,Rusty,false);}
  Entry(FVector(-2480,-2925,Bed));Entry(FVector(640,-2925,Bed));Check(FVector(-1900,-2925,Bed));Check(FVector(500,-2925,Bed));
  {FTurn W(*this,FVector(-300,VaultS,Bed),180);Words(FVector(25,-4,64),TEXT("DO NOT CROSS THE LIVE RAIL"),24,FColor(150,40,30));Grime(GArt+ARun,420,150,150,150,Gore,3);Grime(GArt+AHands,-900,170,170,150,FColor(18,17,15),3);}
  for(float X:{-2125.f,-325.f}){FTurn W(*this,FVector(X,VaultS,60),180);LoopTablet(FVector(0,-4,20),1.1f);} // mid-bay, clear of the ribs
 }
 // The heap under the broken skylight. What is drawn and what is walked on come from the same slopes.
 void LoopFall(){
  FTurn T(*this,FVector(FallX,FallY,0),0);const float Top=42,Half=165,Side=215;
  const auto High=[&](double X,double Y){ // over the track, then down on to the platform
   const double Up=Y<-60?Bed+(Top-Bed)*(Y+430)/370:Y<60?Top:Top-Top*(Y-60)/150,Fall=FMath::Max(0.,FMath::Abs(X)-Half)/Side;return FMath::Min(Up,Top-(Top-Bed)*Fall);};
  Ramp(FVector(0,-430,Bed),FVector(0,-60,Top),Half*2,TEXT("Dirt"));Deck(FVector(0,0,Top-8),FVector(Half*2,124,16),TEXT("Dirt"));Ramp(FVector(0,210,0),FVector(0,60,Top),Half*2,TEXT("Dirt"));
  for(int e:{-1,1})Ramp(FVector(e*(Half+Side),-35,Bed),FVector(e*Half,-35,Top),350,TEXT("Dirt"));Solid(FVector(0,20,(Bed+Top-20)*.5f),FVector(Half*2-20,236,Top-20-Bed));
  Drape(TYard,38,32,[&](int i,int j){const double X=-400+800.*i/38,Y=-450+680.*j/32,E=FMath::Min(FMath::Min(i,38-i)/3.,FMath::Min(j,32-j)/3.);const double H=High(X,Y),Floor=Y<FMath::Abs(VaultEdge-FallY)?Bed:0;return FVector(X,Y,FMath::Max(H,Floor-6)+2+5*Rough(X+90,Y,46)*FMath::Min(1.,E)-(E<.5?8:0));},FColor(104,94,80),200);
  FOwn Own(*this,FVector::ZeroVector);
  for(int i=0;i<34;i++){const float X=R.FRandRange(-330,330),Y=R.FRandRange(-400,190);const float S=R.FRandRange(26,70);Box(i%4==0?TBrick:i%4==1?TSubway:TConcrete,FVector(X,Y,High(X,Y)-S*.12f+2),FVector(S*1.5f,S,S*.32f),Shade(i%4==0?FColor(120,84,70):i%4==1?LoopTile:Dry,.6f),160,FRotator(R.FRandRange(-9,9),R.FRandRange(0,180),R.FRandRange(-9,9)));}
  for(int i=0;i<3;i++){const float X=-120+i*110;Box(TRust,FVector(X,-150+i*90,High(X,-150+i*90)+8),FVector(210,6,8),FColor(48,52,50),160,FRotator(R.FRandRange(-6,6),20+i*47,0));} // the leaded frame itself
  Box(TGlass,FVector(60,40,Top+4),FVector(120,90,2),FColor(26,36,38),160,FRotator(4,24,3));Strew({-300,-380,300,190},Top*.2f,10,{LShard,LShard,LRubble});for(int i=0;i<12;i++)Drop(LShard,FVector(R.FRandRange(-160,160),R.FRandRange(-50,50),Top+1),1.3f);
  for(int i=0;i<4;i++)Drop(LWeed,FVector(R.FRandRange(-110,110),R.FRandRange(-60,60),Top),1.2f); // the one place down here with any daylight
  // A slab stood on end beside it: something to get behind on the open platform.
  Solid(FVector(-330,330,55),FVector(190,44,110));Box(TConcrete,FVector(-330,330,54),FVector(196,40,116),Dry,200,FRotator(5,0,6));for(int i=0;i<5;i++)Tube(TRust,FVector(-410+i*38,330,108),FVector(-408+i*38+R.FRandRange(-14,14),326+R.FRandRange(-16,16),108+R.FRandRange(20,54)),1.6f,1.4f,5,Rusty,false);
  Check(FVector(0,0,Top));
 }
 // The way in from the street: marble treads under what used to be a square.
 void LoopStair(){
  const float Y=-2225,W=450;FTurn T(*this,FVector(VaultW,Y,0),180); // +X climbs away from the hall
  Deck(FVector(12,0,-10),FVector(48,W,20));Flight(FVector(34,0,0),0,240,W,TConcrete,FColor(176,168,150),0,false);
  for(int s:{-1,1}){FTurn Q(*this,FVector(210,s*W*.5f,0),s>0?0:180);FSkin S;S.Out=S.In=TSubway;S.To=LoopTile;WallRun(420,480,{},S,4);Trim(TSubway,FVector(0,-2,250),FVector(420,5,24),Green);Box(TMetal,FVector(-30,-14,150),FVector(330,6,7),Brass,120,FRotator(s>0?37:-37,0,0));Grime(GStreak,-40,330,200,190,Streak,3);Grime(GMold,-120,60,170,110,Mould,3);}
  Box(TConcrete,FVector(210,0,488),FVector(440,W+40,16),Damp,300);Quad(TConcrete,FVector(2,W*.5f,Spring),FVector(2,-W*.5f,Spring),FVector(2,-W*.5f,482),FVector(2,W*.5f,482),Damp);
  // The plug. Two treads short of it the stair is still clean.
  Solid(FVector(330,0,240),FVector(200,W+20,500));
  Drape(TYard,16,16,[&](int i,int j){const double U=double(i)/16,V=(double(j)/16-.5)*(W+16);return FVector(178+210*U+18*Rough(V,i*30,80),V,118+360*FMath::Pow(U,.7)+30*Rough(V+40,i*44,90)*FMath::Sin(U*PI));},FColor(94,84,72),240);
  FOwn Own(*this,FVector::ZeroVector);
  static const float Slabs[][6]={{250,-120,250,34,14,300},{265,110,300,28,-20,280},{225,20,190,38,6,240},{300,-30,390,22,30,300},{215,-160,160,30,-34,170},{220,165,175,42,24,190}};
  for(const auto& Q:Slabs){Box(int(Q[5])%4?TAsphalt:TConcrete,FVector(Q[0],Q[1],Q[2]),FVector(170,Q[5]*.6f,24),Shade(Dry,.7f),200,FRotator(Q[3],Q[4],Q[4]*.4f));for(int k=0;k<3;k++)Tube(TRust,FVector(Q[0]-70,Q[1]-30+k*30,Q[2]-36),FVector(Q[0]-112,Q[1]-34+k*32,Q[2]-44+R.FRandRange(-16,10)),1.6f,1.4f,5,Rusty,false);}
  for(int i=0;i<22;i++){const float U=R.FRand();Box(i%3?TConcrete:TBrick,FVector(160+150*U,R.FRandRange(-200,200),120+280*U),FVector(R.FRandRange(30,80),R.FRandRange(26,60),R.FRandRange(14,36)),Shade(i%3?Dry:FColor(124,86,70),.6f),160,FRotator(R.FRandRange(-40,40),R.FRandRange(0,180),R.FRandRange(-40,40)));}
  Tube(TRust,FVector(150,-60,330),FVector(330,80,430),11,11,10,FColor(84,60,46));Tube(TMetal,FVector(140,150,150),FVector(300,90,420),7,5,8,FColor(40,58,46)); // a main and a lamp post
  Box(TGlow,FVector(232,40,452),FVector(4,54,9),FColor(126,152,170));Light(FVector(150,30,390),FColor(150,186,210),700,1700,1.6f);
  for(int i=0;i<8;i++)Drop(LRubble,FVector(R.FRandRange(-150,30),R.FRandRange(-190,190),.6f),R.FRandRange(.8f,1.7f));Stain(GDirt,FVector(-90,0,0),420,380,0,FColor(104,96,84));Stain(GDrag,FVector(-120,-60,0),120,300,80,Gore);
  Check(FVector(-60,0,0));Noise(FAtmosphere::Creak,FVector(200,0,300));
 }
 // What stands on the platform: benches, a ticket kiosk, dead chandeliers, and the people who came here last.
 void LoopFurnish(){
  for(float X:{-2575.f,-1675.f,-1225.f,-325.f,125.f}){LoopBench(X);Solid(FVector(X,VaultN-34,44),FVector(236,52,88),0,TEXT("Wood"));}
  for(int k=0;k<8;k+=2){const float X=VaultW+(k+.5f)*LoopBay;const bool Down=k==4;
   if(!Down){Tube(TMetal,FVector(X,LoopY,480),FVector(X,LoopY,Spring+LoopRise-4),1.6f,1.6f,6,Brass,false);Tube(TMetal,FVector(X,LoopY,Spring+LoopRise-14),FVector(X,LoopY,Spring+LoopRise),7,26,12,Brass);Model(TEXT("chandelier"),FVector(X,LoopY,290),k*17,1.4f,FColor(196,176,132));}
   else{FTurn T(*this,FVector(X-60,-2330,0),30);Model(TEXT("chandelier"),FVector(0,-60,58),0,1.4f,FColor(196,176,132),FRotator(0,0,78));Solid(FVector(0,0,45),FVector(150,150,90),0,TEXT("Metal"));for(int i=0;i<5;i++)Drop(LShard,FVector(R.FRandRange(-130,130),R.FRandRange(-120,120),.6f),1.2f);Stain(GRing,FVector::ZeroVector,260,240,0,Soil);
    FVector A(30,40,70);for(int i=0;i<7;i++){const FVector B=A+FVector(R.FRandRange(6,24),R.FRandRange(-16,16),i<3?-R.FRandRange(14,24):0);Tube(TMetal,A,B,1.6f,1.6f,5,Brass,false);A=B;if(A.Z<3)A.Z=3;}}}
  // Brass and oak ticket kiosk.
  {FTurn T(*this,FVector(-620,-2160,0),0);Solid(FVector(0,0,125),FVector(200,150,250),0,TEXT("Wood"));Box(TWood,FVector(0,0,50),FVector(196,146,100),Oak,150);for(int a:{-1,1})for(int b:{-1,1})Tube(TWood,FVector(a*92,b*67,100),FVector(a*92,b*67,226),6,6,8,Oak);Box(TWood,FVector(0,0,236),FVector(220,170,22),Mix(Oak,.8f),150);Box(TWood,FVector(0,0,256),FVector(180,130,18),Oak,150);Tube(TMetal,FVector(0,0,265),FVector(0,0,300),30,4,8,FColor(60,92,78));
   for(int s=0;s<4;s++){FTurn Q(*this,s==0?FVector(0,-68,0):s==1?FVector(92,0,0):s==2?FVector(0,68,0):FVector(-92,0,0),s*90);const float L=s%2?122:172;Box(TGlass,FVector(0,2,164),FVector(L,2,124),FColor(20,26,26),160);for(int i=0;i<int(L/16);i++)Tube(TMetal,FVector(-L*.5f+9+i*16,-2,102),FVector(-L*.5f+9+i*16,-2,226),1.1f,1.1f,5,Brass,false);Box(TMetal,FVector(0,-9,102),FVector(L+14,18,4),Brass,120);
    for(int e:{-1,1})Trim(TWood,FVector(e*L*.25f,-6,50),FVector(L*.4f,3,74),Mix(Oak,.72f));if(s%2==0)Words(FVector(0,-9,237),TEXT("TICKETS"),17,Mix(Brass,1.2f));}
   LoopLantern(FVector(60,-84,106),2300,1);
   {FTurn Q(*this,FVector(0,-74,0),0);Grime(GArt+ASearch,-40,54,84,84,FColor(168,60,20),2.4f);}Strew({-150,-140,150,140},.6f,8,{LPaper,LPaper,LCans});}
  Prop(TEXT("clock"),FVector(-1000-150,VaultN-24,0),180,1.05f,Worn(),TEXT("Wood"));
  {FTurn T(*this,FVector(-2480,-2130,0),0);Solid(FVector(0,0,50),FVector(76,76,100));Box(TConcrete,FVector(0,0,8),FVector(90,90,16),FColor(120,112,98),160);Box(TConcrete,FVector(0,0,54),FVector(66,66,84),FColor(150,142,126),160);Model(TEXT("bust"),FVector(0,0,96),0,.95f,FColor(150,132,96));{FTurn Q(*this,FVector(0,-34,0),0);Box(TMetal,FVector(0,-1,62),FVector(54,2,30),Brass,120);Words(FVector(0,-2.8f,67),TEXT("E. HARROW"),8.5f,FColor(40,28,14));Words(FVector(0,-2.8f,55),TEXT("HE DUG THE LOOP"),5.6f,FColor(40,28,14));}}
  // The opening day banner still hangs from the ribs.
  for(int k:{1,6}){const float X=VaultW+k*LoopBay+1;FTurn T(*this,FVector(X,LoopY,0),k==1?90:-90);Drape(TCloth,14,6,[&](int i,int j){const double U=double(i)/14-.5,V=double(j)/6;return FVector(U*520,-26+7*FMath::Sin(U*17+V*2),Spring+LoopRise-150-46*(1-4*U*U)+V*84);},FColor(96,30,26),200);Drape(TCloth,14,6,[&](int i,int j){const double U=.5-double(i)/14,V=double(j)/6;return FVector(U*520,-25+7*FMath::Sin(U*17+V*2),Spring+LoopRise-150-46*(1-4*U*U)+V*84);},FColor(70,22,20),200);
   Words(FVector(0,-36,Spring+LoopRise-150),TEXT("CITY LOOP  1904"),40,FColor(206,180,120));for(int e:{-1,1})Tube(TDark,FVector(e*258,-26,Spring+LoopRise-68),FVector(e*250,-10,Spring+LoopRise-34),1,1,4,FColor(40,34,26),false);}
  // The dead, laid out in a row by people who still had time for it.
  for(int i=0;i<6;i++)if(i!=3)Shroud(FVector(-1990+i*88,-2085,0),R.FRandRange(-6,6));LoopLantern(FVector(-1726,-1985,0),2100,2);{FTurn W(*this,FVector(-1675,VaultN,0),0);Words(FVector(0,-5,178),TEXT("SIX FROM THE LAST TRAIN"),17,FColor(38,30,24),0,SFresh);}
  Prop(TEXT("trolley"),FVector(-150,-2420,0),14,1,Worn());Model(TEXT("suitcase"),FVector(-160,-2424,48),30,1,Worn());Model(TEXT("suitcase_b"),FVector(-60,-2330,0),80,1,Worn(),FRotator(0,0,90));
  // The camp at the dead end of the platform: the lamps here were kept lit longest.
  {FTurn T(*this,FVector(690,-2100,0),90);Tent();}{FTurn T(*this,FVector(690,-2350,0),0);Prop(TEXT("crate_a"),FVector(40,50,0),4,1.1f,Worn(),TEXT("Wood"));LoopLantern(FVector(40,50,39),3400,1);Model(TEXT("chair"),FVector(-40,-30,0),150,1,Worn());Model(TEXT("boombox"),FVector(66,50,39),200,.5f,Worn());}
  {FTurn W(*this,FVector(VaultE,-2225,0),-90);Words(FVector(20,-9,150),TEXT("KEEP THE LAMPS LIT"),36,FColor(150,34,24),0,SFresh);Grime(GArt+ATally,230,110,120,100,FColor(26,24,20),3);Grime(GArt+AMissing,-190,120,120,140,FColor(180,172,150),3);}
  Festoon(FVector(360,VaultN-20,232),FVector(VaultE-14,-2480,226),FColor(255,186,104),11);Cache(FVector(735,-2470,0),0,1);Check(FVector(520,-2250,0));Noise(FAtmosphere::Radio,FVector(690,-2340,50));Strew({460,-2500,780,-1960},.6f,14,{LCans,LCans,LPaper,LSplinter});
  // The rest of the platform.
  for(int i=0;i<26;i++){const FVector P(R.FRandRange(VaultW+80,VaultE-80),R.FRandRange(VaultEdge+70,VaultN-60),0);const int K=R.RandRange(0,5);static const int Of[]={GDirt,GDirt,GPuddle,GDrag,GBlood,GMold};Stain(Of[K],P,R.FRandRange(180,380),R.FRandRange(150,280),R.FRandRange(0,360),K==2?FColor(18,18,16):K==3||K==4?Gore:K==5?Mould:Soil);}
  Strew({VaultW+60,VaultEdge+50,460,VaultN-60},.6f,58,{LPaper,LPaper,LRubble,LCans,LShard,LSplinter});Skeleton(FVector(-2230,-1960,.6f),30);Skeleton(FVector(230,-2480,.6f),200);
  Entry(FVector(-2690,-2020,0));Entry(FVector(-1500,-2000,0));Check(FVector(-2400,-2300,0));Check(FVector(-300,-2000,0));for(float X:{-2100.f,-700.f,300.f})Noise(X<-1000?FAtmosphere::Creak:FAtmosphere::Drip,FVector(X,-2300,10));
  // Red over the ways out, so they can be found from anywhere in the hall.
  for(float X:{-2150.f,350.f}){FTurn W(*this,FVector(X,VaultN,0),0);Box(TMetal,FVector(0,-14,252),FVector(150,16,34),FColor(26,26,24),160);Words(FVector(0,-23,252),TEXT("PLATFORM 1"),19,FColor(255,96,60),0,SLit);Light(FVector(0,-60,226),Alarm,560,1900,.9f,X<0?2:0);}
  {FTurn W(*this,FVector(-900,VaultN,0),0);Box(TMetal,FVector(0,-5,240),FVector(130,5,20),Brass,120);Words(FVector(0,-8.4f,240),TEXT("STAFF ONLY"),13,FColor(38,26,14));}
 }
 // ---- the passages and the staff block ---------------------------------------------------
 void LoopPassage(float X0,float X1,int Which){
  const float Y0=VaultN+24,Y1=South-30,M=(X0+X1)*.5f,L=Y1-Y0,My=(Y0+Y1)*.5f,H=280;const bool Second=Which==2;const FColor B=Second?Oxblood:Green;
  Deck(FVector(M,(VaultN+Y1)*.5f,-10),FVector(X1-X0,Y1-VaultN,20));Box(TTile,FVector(M,(VaultN+Y1)*.5f,-3),FVector(X1-X0,Y1-VaultN,6),FColor(140,132,116),190,FRotator::ZeroRotator,31);Box(TPlaster,FVector(M,My,H+10),FVector(X1-X0,L,20),Mix(White,.7f),300,FRotator::ZeroRotator,47);Solid(FVector(M,My,H+10),FVector(X1-X0+60,L,20));
  // The outer wall is plain; the one shared with the block has its corridor door, and in P2 a hole into the washroom.
  LoopWall(FVector(Second?X1:X0,My,0),Second?-90:90,L,H,4,B);{TArray<FGap> G;const float Door=-1403,Hole=-1700;if(!Second)G.Add({My-Door,176,0,226,WayDoor});else{G.Add({Door-My,176,0,226,WayArch});G.Add({Hole-My,176,0,220,WayBreach});}LoopWall(FVector(Second?X0:X1,My,0),Second?90:-90,L,H,0,B,G);}
  {TGuardValue<int> G(Band,1);for(int k=0;k<4;k++)Tube(k==1?TRust:TMetal,FVector(X0+24+k*17,Y0,H-14-k%2*8),FVector(X0+24+k*17,Y1,H-14-k%2*8),k==1?7:4,k==1?7:4,7,k==1?FColor(116,78,54):FColor(98,98,90),false);for(float Y=Y0+60;Y<Y1;Y+=150)Box(TRust,FVector(X0+50,Y,H-8),FVector(90,6,8),FColor(80,66,52),160);}
  Box(TMetal,FVector(M,My+80,H-6),FVector(20,132,8),FColor(120,122,116),160);Box(TGlow,FVector(M,My+80,H-12),FVector(9,122,4),FColor(150,172,166));Light(FVector(M,My+80,H-50),Cool,760,2600,.6f,Second?3:1);Noise(FAtmosphere::Buzz,FVector(M,My+80,H-40));
  {FTurn W(*this,FVector(Second?X1:X0,-1560,0),Second?-90:90);Board(FVector(0,-3,176),TEXT("CITY LOOP"),26,FColor(214,206,184),Navy,TMetal,TEXT("CLOSED 1945. NO TRAINS"));}
  // Boards that used to seal it lie where they were kicked in.
  for(int i=0;i<5;i++)Box(TWood,FVector(M+R.FRandRange(-90,90),VaultN+110+i*22,3+i),FVector(R.FRandRange(150,230),18,4),Shade(FColor(150,128,98),.6f),140,FRotator(0,R.FRandRange(-30,30),R.FRandRange(-2,2)));
  Strew({X0+20,Y0,X1-20,Y1},.6f,11,{LPaper,LCans,LRubble,LSplinter});Stain(Second?GBlood:GPuddle,FVector(M,My-60,0),230,190,30,Second?Gore:FColor(18,18,15));Stain(GDrag,FVector(M,My+120,0),110,260,R.FRandRange(-12,12),Gore);Check(FVector(M,My,0));
 }
 // Closets along the back wall. They are one collider: nobody gets to hide in one.
 void LoopStalls(FVector P,int N,int Open){
  FTurn T(*this,P,0);const float W=96,D=128;Solid(FVector(0,D*.5f,100),FVector(N*W+6,D,200),0,TEXT("Wood"));
  for(int i=0;i<=N;i++)Box(TMetal,FVector((i-N*.5f)*W,D*.5f,112),FVector(4,D,184),FColor(62,84,72),150);
  for(int i=0;i<N;i++){const float X=(i+.5f-N*.5f)*W;const bool Ajar=i==Open;if(!Ajar)Box(TMetal,FVector(X,D-3,110),FVector(W-12,4,170),Shade(FColor(70,94,80),.8f),150);else{Box(TMetal,FVector(X-W*.5f+10,D+22,110),FVector(5,54,170),FColor(70,94,80),150);Tube(TPlaster,FVector(X,44,0),FVector(X,44,38),13,19,12,FColor(176,172,158));Tube(TPlaster,FVector(X,44,38),FVector(X,44,42),22,22,14,FColor(150,146,132));Box(TPlaster,FVector(X,14,64),FVector(44,18,34),FColor(176,172,158),120);}
   FTurn Q(*this,FVector(X,D-.8f,0),180);if(!Ajar){Tube(TMetal,FVector(-30,-1,104),FVector(-30,-4,104),3,3,8,Brass);if(i%3==1)Grime(GBlood,0,90,70,100,Gore,2);else if(i%3==2)Grime(GArt+AHands,0,120,64,64,FColor(20,18,16),2);}}
  Box(TMetal,FVector(0,D-3,206),FVector(N*W,6,8),FColor(54,72,62),150);
 }
 void LoopBasins(FVector P,float Yaw,int N){
  FTurn T(*this,P,Yaw);Solid(FVector(0,24,45),FVector(N*76,46,90));for(int i=0;i<N;i++){const float X=(i+.5f-N*.5f)*76;Box(TPlaster,FVector(X,26,80),FVector(58,44,14),Shade(FColor(178,174,160),.8f),120);Box(TDark,FVector(X,26,87.3f),FVector(42,28,1),FColor(40,38,32),120);Tube(TMetal,FVector(X,14,87),FVector(X,20,100),2,2,6,FColor(130,128,118));Tube(TPlaster,FVector(X,22,0),FVector(X,22,74),7,9,9,FColor(160,156,142));}
  FTurn W(*this,FVector(0,1,0),180);for(int i=0;i<N;i++)Box(TGlass,FVector((i+.5f-N*.5f)*76,-2,150),FVector(54,3,70),FColor(50,60,60),160);Grime(GRust,0,60,N*60,70,Rusty,3);
 }
 // The hall's wall stops at the springing, lower than the ceilings behind it.
 void LoopBack(){
  for(float X=-2330;X<530;X+=715)Quad(TSubway,FVector(X+715,VaultN+25,244),FVector(X,VaultN+25,244),FVector(X,VaultN+25,284),FVector(X+715,VaultN+25,284),Mix(White,.8f));
  Box(TBrick,FVector(VaultW-150,(VaultS+VaultEdge)*.5f,90),FVector(20,760,440),FColor(70,58,50));for(float Y:{-2592.f,-3258.f})Box(TBrick,FVector(VaultW-85,Y,70),FVector(170,18,400),FColor(92,78,68));
 }
 void LoopBlock(){
  constexpr float X0=-1976,X1=176,Ya=-1876,Yb=-1306,Yc=-1500,H=280;const float M=(X0+X1)*.5f;
  Deck(FVector(M,(Ya+Yb)*.5f,-10),FVector(X1-X0+48,Yb-Ya+48,20));Solid(FVector(M,(Ya+Yb)*.5f,H+10),FVector(X1-X0,Yb-Ya,20));
  const float Cut[]={X0,-1388,-788,-318,X1};static const FColor Floors[]={FColor(150,146,130),FColor(112,100,82),FColor(118,84,60),FColor(150,146,130)};
  for(int i=0;i<4;i++){Box(i==1?TConcrete:i==2?TWood:TTile,FVector((Cut[i]+Cut[i+1])*.5f,(Ya+Yc)*.5f,-3),FVector(Cut[i+1]-Cut[i],Yc-Ya,6),Floors[i],i==2?200:150,FRotator::ZeroRotator,31);Box(TPlaster,FVector((Cut[i]+Cut[i+1])*.5f,(Ya+Yb)*.5f,H+10),FVector(Cut[i+1]-Cut[i],Yb-Ya,20),Mix(White,.62f),300,FRotator::ZeroRotator,47);}
  Box(TTile,FVector(M,(Yc+Yb)*.5f,-3),FVector(X1-X0+24,Yb-Yc,6),FColor(134,126,110),190,FRotator::ZeroRotator,31);
  // The passages' own walls close the ends. Corridor side of the rooms, then between them. The south wall of platform 1 is drawn from this side too.
  FSkin S;S.Out=TSubway;S.In=TSubway;S.To=Mix(White,.92f);S.Ti=Mix(White,.84f);S.Frame=Oak;S.Trim=Green;
  {FTurn T(*this,FVector(M,Yc,0),180);WallRun(X1-X0,H,{{M+1700,176,0,226,WayDoor},{M+1100,176,0,226,WayArch},{M+550,176,0,226,WayDoor},{M+70,176,0,226,WayDoor}},S,0);} // thickness runs into the rooms
  for(int i=1;i<4;i++){FTurn T(*this,FVector(Cut[i]+12,(Ya+Yc)*.5f-12,0),90);WallRun(Yc-Ya-24,H,{},S,0);}
  for(const FVector2D& Q:{FVector2D(X0,-1088),FVector2D(-912,X1)}){FTurn T(*this,FVector((Q.X+Q.Y)*.5f,Yb,0),0);const float L=Q.Y-Q.X;Quad(TSubway,FVector(-L*.5f,0,0),FVector(L*.5f,0,0),FVector(L*.5f,0,H),FVector(-L*.5f,0,H),S.To);Trim(TSubway,FVector(0,-2,60),FVector(L,4,18),Oxblood);Trim(TSubway,FVector(0,-2,12),FVector(L,4,24),LoopBrown);for(float X=-L*.5f+110;X<L*.5f-60;X+=230)Grime(R.FRand()<.5f?GStreak:GMold,X,R.FRandRange(110,190),160,150,R.FRand()<.5f?Streak:Mould,3);}
  Quad(TSubway,FVector(-1088,Yb,226),FVector(-912,Yb,226),FVector(-912,Yb,H),FVector(-1088,Yb,H),S.To);
  // Corridor.
  {TGuardValue<int> G(Band,1);for(int k=0;k<3;k++)Tube(k==2?TRust:TMetal,FVector(X0,Yb-22-k*16,H-14),FVector(X1,Yb-22-k*16,H-14),k==2?7:4,k==2?7:4,7,k==2?FColor(116,78,54):FColor(98,98,90),false);}
  for(float X:{-1560.f,-960.f,-240.f}){const bool On=X>-1000;Box(TMetal,FVector(X,-1420,H-6),FVector(132,20,8),FColor(120,122,116),160,FRotator(X<-1500?7:0,0,0));Box(On?TGlow:TGlass,FVector(X,-1420,H-12),FVector(122,9,4),On?FColor(150,172,166):FColor(40,44,42));if(On)Light(FVector(X,-1420,H-52),Cool,680,2100,.5f,X<-900?0:2);}
  Strew({X0+30,Yc+20,X1-30,Yb-20},.6f,24,{LPaper,LPaper,LCans,LRubble,LShard});for(int i=0;i<6;i++)Stain(i%2?GDrag:GDirt,FVector(X0+200+i*350,-1405,0),i%2?110:240,i%2?260:160,i%2?90:0,i%2?Gore:Soil);
  Check(FVector(-1800,-1403,0));Check(FVector(0,-1403,0));Check(FVector(-1000,-1403,0));
  static const TCHAR* Names[]={TEXT("GENTLEMEN"),TEXT("LOCKERS"),TEXT("CREW MESS"),TEXT("LADIES")};static const float Doors[]={-1700,-1100,-550,-70};
  {FTurn T(*this,FVector(0,Yc,0),180);for(int i=0;i<4;i++){Box(TMetal,FVector(-Doors[i],-4,246),FVector(130,5,24),FColor(34,44,38),120);Words(FVector(-Doors[i],-7.4f,246),Names[i],15,FColor(206,186,130));}Grime(GArt+AArrow,860,130,110,110,FColor(168,60,20),2.4f);}
  // Gentlemen.
  LoopStalls(FVector(-1610,Ya,0),4,2);LoopBasins(FVector(X0,-1640,0),-90,2);Stain(GPuddle,FVector(-1600,-1650,0),300,190,10,FColor(18,20,18));Light(FVector(-1600,-1640,210),Alarm,520,1500,.5f,3);Entry(FVector(-1560,-1640,0));Check(FVector(-1650,-1640,0));Noise(FAtmosphere::Drip,FVector(-1860,-1640,0));Strew({X0+60,-1740,-1420,-1540},.6f,7,{LPaper,LShard,LCans});
  // Lockers: the straight way through from platform 1 to the hall.
  for(int i=0;i<2;i++)Prop(TEXT("lockers"),FVector(-1336,-1606-i*157,0),-90,1,Worn());Prop(TEXT("lockers"),FVector(-838,-1604,0),90,.95f,Worn());Model(TEXT("handtruck"),FVector(-1290,-1845,0),20,1,Worn());Skeleton(FVector(-1180,-1800,.6f),70);Light(FVector(-1060,-1690,220),Tungsten,560,1700,.4f,2);Tube(TDark,FVector(-1060,-1690,H),FVector(-1060,-1690,246),1,1,4,FColor(20,20,20),false);Tube(TGlow,FVector(-1060,-1690,234),FVector(-1060,-1690,246),4,6,7,FColor(255,186,110));Check(FVector(-1050,-1700,0));Stain(GBlood,FVector(-960,-1780,0),210,200,40,Gore);Strew({-1340,-1840,-830,-1540},.6f,9,{LPaper,LCans,LSplinter});
  // Crew mess.
  Prop(TEXT("table"),FVector(-560,-1822,0),4,1.1f,Worn(),TEXT("Wood"));for(float a:{0.f,130.f})Model(TEXT("chair"),FVector(-560,-1822,0)+FRotator(0,a,0).Vector()*86,a+90,1,Worn());Model(TEXT("stove"),FVector(-730,-1840,0),0,1,Worn());Solid(FVector(-730,-1840,43),FVector(56,62,86),0,TEXT("Metal"));Prop(TEXT("cabinet"),FVector(-400,-1838,0),0,.95f,Worn(),TEXT("Wood"));LoopLantern(FVector(-548,-1816,88),1800,1);Cache(FVector(-370,-1600,0),2,1);Entry(FVector(-680,-1640,0));Check(FVector(-560,-1620,0));{FTurn W(*this,FVector(-560,Ya,0),180);Words(FVector(0,-4,196),TEXT("THEY COME BY THE LOOP"),20,Gore,0,SFresh);Grime(GArt+AMissing,120,120,100,120,FColor(180,172,150),2);}
  Strew({-740,-1840,-360,-1540},.6f,9,{LPaper,LCans,LCans,LSplinter});
  // Ladies: the pipe went, then the wall.
  LoopStalls(FVector(-160,Ya,0),3,0);LoopBasins(FVector(-294,-1610,0),-90,2);Quad(TWater,FVector(-290,Ya,1.4f),FVector(X1,Ya,1.4f),FVector(X1,Yc-24,1.4f),FVector(-290,Yc-24,1.4f),Stale,300);Entry(FVector(60,-1800,0));Check(FVector(20,-1650,0));Light(FVector(40,-1720,200),FColor(150,186,170),560,1500,.7f,3);Tube(TRust,FVector(80,-1790,H),FVector(80,-1790,236),6,6,8,Rusty,false);Pour(FVector(80,-1786,236),22,234);Noise(FAtmosphere::Drip,FVector(80,-1790,0));
  Cache(FVector(-1190,-1840,0),1,1);
 }
 void Vault(){
  LoopShell();LoopTrack();LoopFall();LoopStair();LoopFurnish();LoopPassage(-2300,-2000,1);LoopPassage(200,500,2);LoopBlock();LoopBack();Interiors+=2;TownRooms.Add(FVector(-1000,-2250,0));
 }
};
