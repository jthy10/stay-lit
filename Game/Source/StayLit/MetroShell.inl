// The structure: platforms, track beds, walls, columns, slabs, stairs. Included by MetroTerminal.inl.
//
// Riveted steel under a concrete slab, dug as one long box. Colliders come from the plain numbers
// here; everything drawn on top of them, every missing tile and streak, is only for looking at.
struct FMetroShell:FMetroBase {
 enum EFacing{ToNorth,ToSouth,ToEast,ToWest}; // which way the seen side of a wall looks
 TArray<FTownRect> Voids;                     // openings in the slab: stairs, wells
 TArray<FTownRect> Flights;                   // where stairs stand on the platforms
 const FTownRect WellA=Span(-1000,-700,900,-326),WellB=Span(-600,850,1100,1500);
 static bool Within(double V,double A,double B){return V>A&&V<B;}

 // ---- walls ----------------------------------------------------------------------------------
 // Turns building space so that X runs along the wall and its seen side is y=0 facing -Y.
 static float FacingYaw(int Way){return Way==ToSouth?0.f:Way==ToNorth?180.f:Way==ToEast?90.f:-90.f;}
 static FVector FacingAt(int Way,float At){return Way==ToSouth||Way==ToNorth?FVector(0,At,0):FVector(At,0,0);}
 static float Along(int Way,float V){return Way==ToNorth||Way==ToWest?-V:V;}
 // A few dozen tiles that have let go, down to the mortar.
 void Bald(float X,float Z,int Count,float Off=-.7f){
  TGuardValue<int> G(Band,1);constexpr float W=15,H=7.5f;TArray<FIntPoint> Has;FIntPoint P(0,0);
  for(int i=0;i<Count;i++){Has.AddUnique(P);const int D=R.RandRange(0,5);P.X+=D==0?1:D==1?-1:0;P.Y+=D==2||D==4?-1:D==3?1:0;P.X=FMath::Clamp(P.X,-8,8);P.Y=FMath::Clamp(P.Y,-12,12);}
  for(const auto& C:Has){const float A=X+C.X*W+(C.Y&1?W*.5f:0),B=Z+C.Y*H;Quad(TConcrete,FVector(A,Off,B),FVector(A+W,Off,B),FVector(A+W,Off,B+H),FVector(A,Off,B+H),Shade(FColor(112,102,88),.8f),130);}
 }
 // The name of the station, set in small tiles.
 void Tablet(float X,float Z,FColor Field_,const TCHAR* Name,float W=300){
  FTurn T(*this,FVector(X,0,Z),0);const float H=84;
  Quad(TSubway,FVector(-W*.5,-1.6,-H*.5),FVector(W*.5,-1.6,-H*.5),FVector(W*.5,-1.6,H*.5),FVector(-W*.5,-1.6,H*.5),Field_,90);
  for(int e:{-1,1}){Box(TSubway,FVector(0,-2,e*(H*.5f+4)),FVector(W+18,4,9),Buff,60);Box(TSubway,FVector(e*(W*.5f+4),-2,0),FVector(9,4,H),Buff,60);Box(TSubway,FVector(0,-2,e*(H*.5f+11)),FVector(W+30,3,5),Mix(Green,.8f),60);Box(TSubway,FVector(e*(W*.5f+11),-2,0),FVector(5,3,H+20),Mix(Green,.8f),60);
   for(int k=0;k<3;k++)Box(TSubway,FVector(e*(W*.5f-16),-2.2,(k-1)*18),FVector(10,1.6,10),k==1?Buff:Mix(White,.9f),60,FRotator(45,0,0));}
  Words(FVector(0,-2.6,0),Name,W<240?25:46,FColor(214,192,140));
  Grime(GStreak,R.FRandRange(-70,70),-10,190,150,Streak,3.6f);if(R.FRand()<.5f)Bald(R.FRandRange(-120,80),R.FRandRange(-20,20),R.RandRange(8,26),-3.f);
 }
 // One straight wall. Openings are given along the wall in world numbers: Span(from,z0,to,z1).
 void Side(int Way,float At_,float A,float B,float Z0,float Z1,TArray<FTownRect> Open,FColor Stripe,bool Plain=false){
  FTurn T(*this,FacingAt(Way,At_),FacingYaw(Way));for(auto& O:Open)O=Span(Along(Way,O.X0),O.Y0,Along(Way,O.X1),O.Y1);
  const FTownRect All=Span(Along(Way,A),Z0,Along(Way,B),Z1);const float Foot=Z0<0?0:Z0;
  for(const auto& P:Minus({All},Open)){
   Solid(FVector((P.X0+P.X1)*.5,15,(P.Y0+P.Y1)*.5),FVector(P.W(),30,P.D()),0,TEXT("Stone"));
   for(double X=P.X0;X<P.X1-1;){
    const double N=FMath::Min(P.X1,(FMath::FloorToDouble((X+.5)/500)+1)*500);
    Box(TConcrete,FVector((X+N)*.5,15,(P.Y0+P.Y1)*.5),FVector(N-X,30,P.D()),Mix(Dry,.8f),260,FRotator::ZeroRotator,4);
    const auto Zone=[&](float Lo,float Hi,int M,FColor C,float Tile){Lo=FMath::Max(double(Lo),P.Y0);Hi=FMath::Min(double(Hi),P.Y1);if(Hi-Lo>.5f)Quad(M,FVector(X,0,Lo),FVector(N,0,Lo),FVector(N,0,Hi),FVector(X,0,Hi),C,Tile);};
    if(Plain){Zone(Z0,Z1,TPlaster,Shade(Dry,.9f),300);X=N;continue;}
    const FColor W=Shade(FColor(205,200,182),.92f,1.04f);
    Zone(Z0,Foot,TConcrete,Damp,240);Zone(Foot,Foot+16,TConcrete,Mix(Damp,.75f),200);Zone(Foot+16,Foot+66,TSubway,Mix(W,.66f),120);Zone(Foot+66,Foot+252,TSubway,W,120);Zone(Foot+252,Foot+292,TSubway,Shade(Stripe,.9f),90);Zone(Foot+292,Z1,TPeel,Shade(FColor(158,150,130),.88f),300);
    const auto Lip=[&](float Z,float H,float D,FColor C){if(Z>P.Y0&&Z<P.Y1)Box(TSubway,FVector((X+N)*.5,-D*.5,Z),FVector(N-X,D,H),C,60,FRotator::ZeroRotator,8);};
    Lip(Foot+250,5,2.4f,Buff);Lip(Foot+294,7,3.4f,Buff);Lip(Foot+66,2,.5f,Mix(Grout,.6f)); // the last is how high the water once stood
    X=N;
   }
  }
  if(Plain)return;
  const auto Clear=[&](double X,double Half){for(const auto& O:Open)if(X+Half>O.X0&&X-Half<O.X1)return false;return X-Half>All.X0&&X+Half<All.X1;};
  // Pilasters on the column lines, then what sixty years of water did to each bay.
  for(double X=FMath::CeilToDouble((All.X0-100)/500)*500+100;X<All.X1;X+=500){
   const double Q=Along(Way,1)>0?X:X-200;if(Clear(Q,30)){Box(TSubway,FVector(Q,-3,Foot+133),FVector(46,6,234),Shade(Mix(White,.9f),.94f),120,FRotator::ZeroRotator,8|16);Box(TConcrete,FVector(Q,-4,Foot+262),FVector(56,8,26),Mix(Buff,.9f),90,FRotator::ZeroRotator,8);Box(TConcrete,FVector(Q,-4,Foot+10),FVector(54,8,20),Mix(Damp,.9f),90,FRotator::ZeroRotator,8);Box(TConcrete,FVector(Q,-3,(Foot+275+Z1)*.5),FVector(40,6,Z1-Foot-275),Mix(Dry,.85f),200,FRotator::ZeroRotator,8);}
   const double M=Q+250;if(!Clear(M,190))continue;const float H=Z1-Foot;
   if(R.FRand()<.8f)Grime(GStreak,M+R.FRandRange(-150,150),Foot+H*.62f,R.FRandRange(120,260),H*.7f,Mix(Streak,1.3f),3.8f);
   if(R.FRand()<.55f)Grime(GMold,M+R.FRandRange(-120,120),Foot+60,R.FRandRange(200,360),R.FRandRange(110,190),Mould,1.f);
   if(R.FRand()<.4f)Grime(GRust,M+R.FRandRange(-180,180),Foot+H*.7f,R.FRandRange(70,150),R.FRandRange(160,260),FColor(82,44,22),3.9f);
   if(R.FRand()<.45f)Grime(GCrack,M+R.FRandRange(-120,120),Foot+R.FRandRange(120,240),R.FRandRange(180,320),R.FRandRange(180,300),FColor(26,22,18),1.2f);
   if(R.FRand()<.35f)Grime(GStreak,M+R.FRandRange(-150,150),Foot+H*.6f,R.FRandRange(60,130),R.FRandRange(200,330),Mix(Lime,.55f),4.f);
   if(R.FRand()<.6f)Bald(M+R.FRandRange(-170,130),Foot+R.FRandRange(60,230),R.RandRange(18,90));
   if(R.FRand()<.4f)Bald(M+R.FRandRange(-170,130),Foot+R.FRandRange(30,110),R.RandRange(12,50));
  }
 }
 // ---- floors and ceilings --------------------------------------------------------------------
 // Drawn in panels, so no single tint runs the length of the station.
 void Panels(const FTownRect& A,float Z,const TArray<FTownRect>& Holes,int M,FColor C,float Wx,float Wy,bool Down=false,float Tile=240){
  for(const auto& P:Minus({A},Holes))for(double X=P.X0;X<P.X1-.5;){const double N=FMath::Min(P.X1,(FMath::FloorToDouble((X+.5)/Wx)+1)*Wx);
   for(double Y=P.Y0;Y<P.Y1-.5;){const double K=FMath::Min(P.Y1,(FMath::FloorToDouble((Y+.5)/Wy)+1)*Wy);const FColor T=Shade(C,.90f,1.06f);
    if(Down)Quad(M,FVector(X,Y,Z),FVector(X,K,Z),FVector(N,K,Z),FVector(N,Y,Z),T,Tile);else Quad(M,FVector(X,Y,Z),FVector(N,Y,Z),FVector(N,K,Z),FVector(X,K,Z),T,Tile);Y=K;}
   X=N;}
 }
 // Grime on a ceiling.
 void Over(int Kind,FVector P,float W,float D,FColor T){
  TGuardValue<int> G(Band,2);T.A=uint8(R.RandRange(0,255));
  Sheet(TGrime,P+FVector(-W*.5,-D*.5,0),P+FVector(-W*.5,D*.5,0),P+FVector(W*.5,D*.5,0),P+FVector(W*.5,-D*.5,0),T,FVector2D(Kind+.004,Kind+.996));
 }
 void Platform(const FTownRect& A,FColor C){
  Deck(FVector((A.X0+A.X1)*.5,(A.Y0+A.Y1)*.5,Bed*.5-10),FVector(A.W(),A.D(),-Bed+20));Panels(A,0,{},TConcrete,C,250,300);
  // Expansion joints, and the damp that comes up through them.
  for(double X=A.X0+80;X<A.X1;X+=500)Quad(TDark,FVector(X-1.2,A.Y0,.25),FVector(X+1.2,A.Y0,.25),FVector(X+1.2,A.Y1,.25),FVector(X-1.2,A.Y1,.25),FColor(40,36,32));
  for(int i=0,N=int(A.W()*A.D()/420000);i<N;i++){const FVector P(R.FRandRange(A.X0+150,A.X1-150),R.FRandRange(A.Y0+110,A.Y1-110),.4);const float K=R.FRand();
   Stain(K<.35f?GDirt:K<.42f?GPuddle:K<.55f?GDirt:K<.75f?GCrack:K<.88f?GMold:GRing,P,R.FRandRange(150,380),R.FRandRange(130,300),R.FRandRange(0,360),K<.35f?FColor(60,54,46):K<.55f?FColor(20,20,18):K<.75f?FColor(28,24,20):K<.88f?Mould:FColor(40,37,32));}
 }
 // The edge of a platform: worn stone, the yellow strip, and refuges for anyone caught on the track.
 void Edge(int Way,float Y,float X0,float X1,bool Refuges){
  const int In=Way==ToNorth?-1:1;
  for(float X=X0;X<X1-1;X+=61){const float N=FMath::Min(X1,X+61);const float K=R.FRand();if(K<.035f)continue;const float Lo=Y+In*20,Hi=Y+In*81;Quad(TConcrete,FVector(X+.5,FMath::Min(Lo,Hi),.7),FVector(N-.5,FMath::Min(Lo,Hi),.7),FVector(N-.5,FMath::Max(Lo,Hi),.7),FVector(X+.5,FMath::Max(Lo,Hi),.7),K<.2f?Shade(Mix(Tactile,.62f)):Shade(Tactile,.8f,1.02f),60);}
  FTurn T(*this,FVector(0,Y,0),FacingYaw(Way));const float A=FMath::Min(Along(Way,X0),Along(Way,X1)),B=FMath::Max(Along(Way,X0),Along(Way,X1));
  for(float X=A;X<B-1;X+=250){const float N=FMath::Min(B,X+250),M=(X+N)*.5f;
   Box(TConcrete,FVector(M,6,-9),FVector(N-X-1,26,19),Shade(FColor(150,142,126),.86f),160,FRotator::ZeroRotator,8);
   const auto Face=[&](float P,float Q,float Lo,float Hi,FColor C){if(Q-P>1)Quad(TConcrete,FVector(P,0,Lo),FVector(Q,0,Lo),FVector(Q,0,Hi),FVector(P,0,Hi),C,220);};
   const FColor C=Shade(Damp,.85f);if(!Refuges||N-X<200){Face(X,N,Bed,-18,C);continue;}
   Face(X,M-44,Bed,-18,C);Face(M+44,N,Bed,-18,C);Face(M-44,M+44,-34,-18,C);
   Quad(TConcrete,FVector(M-44,62,Bed),FVector(M+44,62,Bed),FVector(M+44,62,-34),FVector(M-44,62,-34),FColor(24,22,20),200);
   Quad(TConcrete,FVector(M-44,0,Bed),FVector(M-44,62,Bed),FVector(M-44,62,-34),FVector(M-44,0,-34),Mix(C,.6f),200);Quad(TConcrete,FVector(M+44,62,Bed),FVector(M+44,0,Bed),FVector(M+44,0,-34),FVector(M+44,62,-34),Mix(C,.6f),200);
   Quad(TBallast,FVector(M-44,0,Bed+2),FVector(M+44,0,Bed+2),FVector(M+44,62,Bed+2),FVector(M-44,62,Bed+2),FColor(64,59,53),200);
   if(R.FRand()<.5f)Grime(GRust,X+30,-62,60,90,Mix(Rusty,.3f),.9f);
  }
 }
 // ---- track ----------------------------------------------------------------------------------
 void Rails(float Y,float X0,float X1,int Third){
  for(float X=X0;X<X1-1;X+=780){const float N=FMath::Min(X1,X+780),M=(X+N)*.5f;
   for(int s:{-1,1}){Box(TRust,FVector(M,Y+s*75,-115),FVector(N-X,13,2.4),Mix(Rusty,.8f),160);Box(TRust,FVector(M,Y+s*75,-111),FVector(N-X,2.6,7),Mix(Rusty,.7f),160);Box(TMetal,FVector(M,Y+s*75,RailTop-1.8),FVector(N-X-.8,6.6,3.6),FColor(112,86,66),120);
    Box(TRust,FVector(X+4,Y+s*75,-111),FVector(44,5.4,6),Mix(Rusty,.6f),90);}
   if(Third){const float K=Y+Third*140;Box(TRust,FVector(M,K,-108),FVector(N-X,7,9),FColor(84,60,46),160);if(R.FRand()<.8f)Box(TWood,FVector(M,K-Third*3,-93),FVector(N-X-14,25,4),Shade(FColor(120,108,84),.7f),160,FRotator(R.FRandRange(-.3f,.3f),0,R.FRandRange(-3,3)));
    for(float U=X+60;U<N;U+=300){Box(TConcrete,FVector(U,K,-117),FVector(18,20,10),FColor(140,130,116),60);Tube(TRust,FVector(U,K+Third*11,-118),FVector(U,K+Third*11,-94),1.6f,1.6f,5,Rusty,false);}}
  }
 }
 void Bedding(const FTownRect& A){
  for(double X=A.X0;X<A.X1-1;X+=600)for(double Y=A.Y0;Y<A.Y1-1;Y+=425){const double W=FMath::Min(600.,A.X1-X),D=FMath::Min(425.,A.Y1-Y);
   Drape(TBallast,12,9,[&](int i,int j){const double U=X+W*i/12,V=Y+D*j/9;const double Gutter=FMath::Max(0.,1-FMath::Abs(V-MidWall)/70);return FVector(U,V,Bed+1.5+4.5*Rough(U,V,90)+3*Rough(V,U,31)-Gutter*5);},Shade(FColor(110,104,96),.9f),200);}
 }
 // A short flight out of the pit, knocked together from sleepers, with a landing at the top.
 void Steps(float X,float Y,float Yaw){
  FTurn T(*this,FVector(X,Y,Bed),Yaw);const float Run=RunOf(-Bed);Flight(FVector::ZeroVector,0,-Bed,160,TWood,FColor(118,98,74),0,false);
  Deck(FVector(Run+24,0,-Bed*.5f),FVector(66,160,-Bed),TEXT("Wood"));for(int i=0;i<4;i++)Box(TWood,FVector(Run-1+i*16.4f,0,-Bed-2.5f),FVector(15.6,166,5),Shade(FColor(118,98,74),.75f),150);
  for(int i=0;i<4;i++)Box(TWood,FVector(Run+24,-81,14+i*29),FVector(66,5,27),Shade(FColor(92,76,58),.7f),150);for(int i=0;i<4;i++)Box(TWood,FVector(Run+57,0,14+i*29),FVector(5,160,27),Shade(FColor(92,76,58),.7f),150);
  Fill(-Bed,160,4);for(int e:{-1,1})Tri(-Bed,e*79.f,e,TWood,FColor(70,58,44),FColor(70,58,44));
  Tube(TRust,FVector(10,-74,0),FVector(10,-74,96),2.6f,2.6f,6,Rusty);Tube(TRust,FVector(Run,-74,120),FVector(Run,-74,212),2.6f,2.6f,6,Rusty);Tube(TRust,FVector(10,-74,94),FVector(Run,-74,210),2.6f,2.6f,6,Tactile);
 }
 // ---- stairs ---------------------------------------------------------------------------------
 // No crawl space under a stair: steps of collision follow the ramp up from below.
 void Fill(float Rise,float Wide,int N){const float Run=RunOf(Rise);for(int k=1;k<N;k++){const float H=Rise*k/N-22;if(H>8)Solid(FVector(Run*(k+.5f)/N-2,0,H*.5f),FVector(Run/N,Wide-4,H),0,TEXT("Stone"));}}
 // The triangular wall beside a stair, on its -Y (E=-1) or +Y side.
 void Tri(float Rise,float Y,int E,int M,FColor C,FColor Stripe){
  const float Run=RunOf(Rise);const int N=FMath::Max(2,int(Run/90));
  const auto Strip=[&](float A,float B,float Lo,float Hi,int S,FColor T){ // the part of this column of wall between two heights, under the slope
   const float Ha=FMath::Clamp(Rise*A/Run-8,Lo,Hi),Hb=FMath::Clamp(Rise*B/Run-8,Lo,Hi);if(Ha-Lo<.5f&&Hb-Lo<.5f)return;
   const FVector P(A,Y,Lo),Q(B,Y,Lo),U(B,Y,Hb),V(A,Y,Ha);if(E<0)Quad(S,P,Q,U,V,T,120);else if(V.Z-Lo<.5f)Quad(S,Q,P,U,U,T,120);else Quad(S,Q,P,V,U,T,120);};
  for(int i=0;i<N;i++){const float A=Run*i/N,B=Run*(i+1)/N;if(M!=TSubway){Strip(A,B,0,Rise,M,C);continue;}
   Strip(A,B,0,16,TConcrete,Mix(Damp,.75f));Strip(A,B,16,66,M,Mix(C,.66f));Strip(A,B,66,252,M,C);Strip(A,B,252,292,M,Stripe);Strip(A,B,292,Rise,TPeel,FColor(150,142,122));}
 }
 // Hole is what the stair needs open above it. Walls: 1 -Y side, 2 +Y side, as rails.
 void Stairs(FVector Foot,float Yaw,float Wide,int Open,FColor Stripe){
  FTurn T(*this,Foot,Yaw);const float Run=RunOf(Mezz);Flight(FVector::ZeroVector,0,Mezz,Wide,TConcrete,FColor(140,132,118),Open,false);Fill(Mezz,Wide,12);
  Solid(FVector(Run-14,0,(Lid-4)*.5f),FVector(24,Wide,Lid-4),0,TEXT("Stone"));
  for(int e:{-1,1})Tri(Mezz,e*(Wide*.5f+.2f),e,TSubway,White,Stripe);
  {FTurn B(*this,FVector(Run,0,0),90);const float H=Wide*.5f;const auto Zone=[&](float Lo,float Hi,int M,FColor C){Quad(M,FVector(-H,0,Lo),FVector(H,0,Lo),FVector(H,0,Hi),FVector(-H,0,Hi),C,120);};
   Zone(0,16,TConcrete,Mix(Damp,.75f));Zone(16,66,TSubway,Mix(White,.66f));Zone(66,252,TSubway,White);Zone(252,292,TSubway,Stripe);Zone(292,Lid,TPeel,FColor(150,142,122));Box(TSubway,FVector(0,-1.5,294),FVector(Wide,3,7),Buff,60);
   Grime(GStreak,20,250,Wide*.7f,330,Mix(Streak,1.3f),1.2f);Grime(GMold,-20,60,Wide*.9f,140,Mould);Bald(R.FRandRange(-90,30),110,40);Tablet(0,196,Stripe,TEXT("HARROW ST"),FMath::Min(200.f,Wide-70));}
  // Worn brass nosings.
  const int N=FMath::RoundToInt(Mezz/18.5f);for(int i=0;i<N;i++)Box(TMetal,FVector(Run/N*i-1,0,Mezz/N*(i+1)-1.2f),FVector(4,Wide-14,2.6),FColor(122,104,66),60);
 }
 void Escalators(){
  const FVector Foot(-3335,580,0);const float Run=RunOf(Mezz),L=FMath::Sqrt(Run*Run+Mezz*Mezz),Wide=320;FTurn T(*this,Foot,0);const FRotator Q(FMath::RadiansToDegrees(FMath::Atan2(Mezz,Run)),0,0);
  const FColor Tread(74,76,78),Skirt(120,122,120);Ramp(FVector(-8,0,0),FVector(Run-12,0,Mezz),Wide,TEXT("Metal"));Fill(Mezz,Wide,12);Solid(FVector(Run-14,0,(Lid-4)*.5f),FVector(24,Wide,Lid-4),0,TEXT("Stone"));
  const int N=25;for(int i=0;i<N;i++)for(int s:{-1,1}){if(s>0&&(i==9||i==10||i==17))continue;const float X=Run*i/N,Z=Mezz*(i+1)/N;Box(TMetal,FVector(X+Run/N*.5f,s*76,Z-3),FVector(Run/N+2,118,5),Shade(Tread,.85f),60);Box(TMetal,FVector(X+1,s*76,Z-Mezz/N*.5f),FVector(3,118,Mezz/N),Mix(Tread,.4f),60);Box(TConcrete,FVector(X+2,s*76,Z-.6f),FVector(3,116,1.4),Shade(Mix(Tactile,.8f)),60);}
  const FVector Mid(Run*.5f,0,Mezz*.5f);Box(TDark,Mid+FVector(0,0,-28),FVector(L,Wide-8,4),FColor(20,18,16),200,Q);
  Box(TMetal,Mid+FVector(0,0,8),FVector(L,34,14),Skirt,160,Q);for(int e:{-1,1}){Box(TMetal,Mid+FVector(0,e*148,8),FVector(L,24,20),Skirt,160,Q);
   Box(TSteel,Mid+FVector(0,e*156,52),FVector(L,5,84),Shade(Stainless,.7f),180,Q);Box(TDark,Mid+FVector(0,e*156,98),FVector(L,12,9),FColor(24,22,21),160,Q);
   Hull(Mid+FVector(0,e*157,50),FVector(L,8,96),Q,TEXT("Metal"),false);Tri(Mezz,e*(Wide*.5f+.2f),e,TSubway,White,Green);}
  {FTurn B(*this,FVector(Run,0,0),90);Quad(TSubway,FVector(-160,0,0),FVector(160,0,0),FVector(160,0,Lid),FVector(-160,0,Lid),White,120);Grime(GStreak,0,240,240,380,Mix(Streak,1.3f),1);Bald(-60,170,70);}
  // A ten centimetre ledge would hold a player and nothing else, so the wall comes out to the edge.
  Solid(FVector(Run*.5f+40,165,Lid*.5f),FVector(Run-80,10,Lid),0,TEXT("Stone"));{FTurn W(*this,FVector(0,170,0),180);Quad(TSubway,FVector(-Run,0,0),FVector(-80,0,0),FVector(-80,0,Lid),FVector(-Run,0,Lid),White,120);}
 }
 // ---- steel ----------------------------------------------------------------------------------
 // A riveted column, drawn once and stood wherever one is needed.
 void Riveted(float H,float Low,FColor C,bool Slim){
  const float S=Slim?11.f:15.f,W=S*2;Box(TConcrete,FVector(0,0,9),FVector(W+16,W+16,18),Mix(Dry,.7f),90);Box(TRust,FVector(0,0,20),FVector(W+10,W+10,4),Mix(Rusty,.8f),90);
  const auto Shaft=[&](float A,float B,int M,FColor T){for(int e:{-1,1})Box(M,FVector(e*S,0,(A+B)*.5f),FVector(3,W,B-A),T,200);Box(M,FVector(0,0,(A+B)*.5f),FVector(W-3,3,B-A),Mix(T,.85f),200);for(int e:{-1,1})for(int g:{-1,1})Box(M,FVector(e*(S-4.6f),g*3.4f,(A+B)*.5f),FVector(6,4,B-A),Mix(T,.92f),200);};
  Shaft(20,Low,TRust,FColor(66,45,33));Shaft(Low,H-26,TMetal,C);
  for(int e:{-1,1})for(int g:{-1,1})for(float Z=34;Z<H-34;Z+=Slim?34:26){const FVector P(e*(S+1.4f),g*(S-5),Z);Tube(Z<Low?TRust:TMetal,P,P+FVector(e*1.8f,0,0),2.2f,1.3f,5,Z<Low?FColor(62,42,31):Mix(C,1.12f));}
  for(int e:{-1,1}){const FVector A(e*(S+1),0,H-70),B(e*(S+34),0,H-26);Box(TMetal,(A+B)*.5,FVector(56,W*.7f,3),C,120,FRotator(e*53,0,0));}
  Box(TMetal,FVector(0,0,H-24),FVector(W+26,W+12,5),Mix(C,.9f),120);Box(TMetal,FVector(0,0,H-11),FVector(W+6,W,22),Mix(C,.8f),120);
 }
 bool Stands(double X,double Y) const{ // clear of stairs, the crate and where people start
  for(const auto& S:Flights)if(X>S.X0-60&&X<S.X1+60&&Y>S.Y0-190&&Y<S.Y1+190)return false;
  const auto Near=[&](double A,double B,double D){return FMath::Square(X-A)+FMath::Square(Y-B)<D*D;};
  return !(Near(-200,400,320)||Near(0,0,320)||Near(-260,160,320)||Near(-800,0,320)||Near(-800,81,320)||Near(-800,162,320));
 }
 void Steel(){
  struct FRow{float Y;FColor C;};const FColor Coal(58,54,50);
  for(const FRow& W:{FRow{-860,Mix(Oxblood,1.15f)},FRow{-130,Post},FRow{530,Post},FRow{1740,FColor(48,62,92)}}){TArray<FTransform> At_;
   for(int k=-6;k<=6;k++){const float X=100+500*k;if(!Stands(X,W.Y))continue;Solid(FVector(X,W.Y,Lid*.5f),FVector(40,40,Lid),0,TEXT("Metal"));At_.Add(FTransform(FRotator(0,k%2?180:0,0),FVector(X,W.Y,0)));Stain(GRust,FVector(X+R.FRandRange(-12,12),W.Y,.5),130,120,R.FRandRange(0,360),FColor(74,40,20));if(R.FRand()<.5f)Stain(GPuddle,FVector(X+R.FRandRange(-60,60),W.Y+R.FRandRange(-50,50),.5),170,130,R.FRandRange(0,360),FColor(22,21,18));}
   Crowd(At_,0,true,[&]{Riveted(Lid,62,W.C,false);});}
  {TArray<FTransform> At_;for(int k=-6;k<=6;k++){const float X=100+500*k;if(X>WellB.X0-20&&X<WellB.X1+20)continue;Solid(FVector(X,MidWall,(Bed+Lid)*.5f),FVector(32,32,Lid-Bed),0,TEXT("Metal"));At_.Add(FTransform(FRotator(0,90,0),FVector(X,MidWall,Bed)));}
   Crowd(At_,0,true,[&]{Riveted(Lid-Bed,150,FColor(96,92,80),true);});}
  // Cross beams on every column line, girders along the rows. The roofs of the train are a way
  // through, so nothing hangs over them.
  TArray<FTownRect> Out=Voids;Out.Add(Span(West-40,WellA.Y0,East+40,WellA.Y1));
  const auto Beam=[&](FTownRect A,FColor C){for(const auto& P:Minus({A},Out)){const bool X=P.W()>P.D();if(FMath::Max(P.W(),P.D())<60)continue;for(double U=X?P.X0:P.Y0;U<(X?P.X1:P.Y1)-1;U+=1000){const double E=FMath::Min(U+1000,X?P.X1:P.Y1),M=(U+E)*.5,L=E-U;const FVector Q=X?FVector(M,(P.Y0+P.Y1)*.5,0):FVector((P.X0+P.X1)*.5,M,0);
    const FColor T=Shade(C,.85f);Box(TMetal,Q+FVector(0,0,425),X?FVector(L,26,3):FVector(26,L,3),T,200);Box(TMetal,Q+FVector(0,0,443),X?FVector(L,3,34):FVector(3,L,34),Mix(T,.85f),200);
    if(R.FRand()<.7f)Over(GRust,Q+FVector(0,0,423.2),X?R.FRandRange(150,400):40,X?40:R.FRandRange(150,400),FColor(88,48,24));}}};
  for(int k=-6;k<=6;k++){const float X=100+500*k;Beam(Span(X-13,South,X+13,North),k>1&&k<4?FColor(74,64,54):Coal);}
  for(float Y:{-860.f,-130.f,530.f,MidWall,1740.f})Beam(Span(West,Y-13,East,Y+13),Coal);
 }
 void Ceiling(){
  // Shallow concrete arches between the beams.
  TArray<FTownRect> Out=Voids;Out.Add(Span(West-40,WellA.Y0,East+40,WellA.Y1));const auto Arch=[](double X){const double T=(X-100)/500-FMath::FloorToDouble((X-100)/500);return 436+20*FMath::Sin(PI*T);};
  for(int k=-7;k<=6;k++){const FTownRect Bay=Span(FMath::Max(double(West),100.+500*k),South,FMath::Min(double(East),600.+500*k),North);
   for(const auto& P:Minus({Bay},Out))for(double Y=P.Y0;Y<P.Y1-1;){const double K=FMath::Min(P.Y1,(FMath::FloorToDouble((Y+1)/600)+1)*600);const FColor C=Shade(FColor(142,134,116),.84f,1.04f);const int N=FMath::Max(1,int(P.W()/62));
    for(int i=0;i<N;i++){const double A=P.X0+P.W()*i/N,B=P.X0+P.W()*(i+1)/N;Quad(TPeel,FVector(A,Y,Arch(A)),FVector(A,K,Arch(A)),FVector(B,K,Arch(B)),FVector(B,Y,Arch(B)),C,300);}
    if(P.W()>300){const FVector M((P.X0+P.X1)*.5,(Y+K)*.5,444);const float Z=R.FRand();if(Z<.7f)Over(Z<.2f?GCrack:Z<.4f?GMold:Z<.55f?GPeel:GSoot,M+FVector(R.FRandRange(-90,90),R.FRandRange(-160,160),0),R.FRandRange(150,230),R.FRandRange(160,340),Z<.2f?FColor(22,18,15):Z<.4f?Mould:Z<.55f?FColor(120,110,92):FColor(20,18,16));
     if(R.FRand()<.22f){ // spalled down to the bars
      const FVector Q=M+FVector(R.FRandRange(-60,60),R.FRandRange(-120,120),6);Over(GSoot,Q+FVector(0,0,-5),240,220,FColor(40,34,28));for(int b=0;b<6;b++){Tube(TRust,Q+FVector(-70,b*20-50,R.FRandRange(-12,-6)),Q+FVector(70+R.FRandRange(-30,20),b*20-50+R.FRandRange(-6,6),R.FRandRange(-26,-6)),1.1f,1.1f,5,Rusty,false);if(b<4)Tube(TRust,Q+FVector(b*36-56,-60,-8),Q+FVector(b*36-56,60,-9),.9f,.9f,5,Rusty,false);}
      const bool Pit_=Within(Q.Y,SouthEdge,IsleS)||Within(Q.Y,IsleN,NorthEdge);Strew(Span(Q.X-90,Q.Y-90,Q.X+90,Q.Y+90),Pit_?Bed+3:.5f,7,{LRubble});}}
    Y=K;}}
  // Lime grows where water finds a joint, and paints the floor below.
  for(int i=0;i<34;i++){const float X=100+500*R.RandRange(-6,6)+R.FRandRange(-9,9),Y=R.FRandRange(South+60,North-60);bool Bad=Within(Y,-720,-310);for(const auto& V:Voids)Bad|=V.Has(X,Y,40);for(const auto& V:Flights)Bad|=V.Has(X,Y,60);if(Bad)continue;
   const float Floor_=Within(Y,IsleN,NorthEdge)?Bed+4:.6f;for(int s=0;s<9;s++){const FVector P(X+R.FRandRange(-10,10),Y+R.FRandRange(-46,46),424);Tube(TPlaster,P,P-FVector(0,0,R.FRandRange(6,38)),R.FRandRange(1.2f,2.6f),.3f,5,Shade(Lime,.8f),false);}
   Stain(GDirt,FVector(X,Y,Floor_),R.FRandRange(90,150),R.FRandRange(80,130),R.FRandRange(0,360),Mix(Lime,.62f));Stain(GPuddle,FVector(X+20,Y,Floor_),190,150,R.FRandRange(0,360),FColor(24,24,20));if(i%3==0)Noise(FAtmosphere::Drip,FVector(X,Y,Floor_+10));}
 }
 // ---- the mezzanine ---------------------------------------------------------------------------
 void Guard(const FTownRect& A,int Sides){ // 1 -Y, 2 +X, 4 +Y, 8 -X
  const auto L=[&](FVector P,FVector Q){Rail(P,Q,Shade(Mix(Post,1.1f),.8f),TMetal,104);Box(TConcrete,(P+Q)*.5+FVector(0,0,5),FVector(FMath::Abs(P.X-Q.X)+10,FMath::Abs(P.Y-Q.Y)+10,10),Mix(Dry,.8f),120);};const float Z=Mezz;
  if(Sides&1)L(FVector(A.X0,A.Y0,Z),FVector(A.X1,A.Y0,Z));if(Sides&2)L(FVector(A.X1,A.Y0,Z),FVector(A.X1,A.Y1,Z));if(Sides&4)L(FVector(A.X0,A.Y1,Z),FVector(A.X1,A.Y1,Z));if(Sides&8)L(FVector(A.X0,A.Y0,Z),FVector(A.X0,A.Y1,Z));
 }
 void Mezzanine(){
  const FTownRect Floor_=Span(MezzW-30,South-30,MezzE+30,North+30),Box_=Span(West-30,South-30,East+30,North+30);
  for(const auto& P:Minus({Floor_},Voids))Deck(FVector((P.X0+P.X1)*.5,(P.Y0+P.Y1)*.5,Mezz-20),FVector(P.W(),P.D(),40));
  TArray<FTownRect> Rest=Voids;Rest.Add(Floor_);for(const auto& P:Minus({Box_},Rest))Solid(FVector((P.X0+P.X1)*.5,(P.Y0+P.Y1)*.5,Mezz-20),FVector(P.W(),P.D(),40),0,TEXT("Stone"));
  Panels(Floor_,Mezz,Voids,TTile,FColor(104,96,80),250,283,false,170);
  Panels(Span(West,WellA.Y0,East,WellA.Y1),Lid,Voids,TPeel,FColor(120,112,98),500,400,true);
  for(const auto& V:Voids){ // the cut edges of the slab, with a steel angle under the lip
   const double Zm=(Lid+Mezz)*.5-6;for(int s=0;s<4;s++){FTurn T(*this,FVector((V.X0+V.X1)*.5,(V.Y0+V.Y1)*.5,0),FaceYaw(s));const double W=s%2?V.D():V.W(),D=s%2?V.W():V.D();for(double X=-W*.5;X<W*.5-1;X+=600){const double N=FMath::Min(W*.5,X+600);Box(TConcrete,FVector((X+N)*.5,-D*.5-6,Zm),FVector(N-X,12,Mezz-Lid+14),Shade(Dry,.75f),200,FRotator::ZeroRotator,4|32);Box(TMetal,FVector((X+N)*.5,-D*.5+1,Lid-10),FVector(N-X,3,14),FColor(58,40,30),160);}}}
  // Lid, with a grid of beams.
  Solid(FVector((MezzW+MezzE)*.5,(South+North)*.5,MezzLid+15),FVector(MezzE-MezzW+60,North-South+60,30),0,TEXT("Stone"));Panels(Span(MezzW,South,MezzE,North),MezzLid,{},TPeel,FColor(150,142,124),500,425,true,300);
  for(int k=-5;k<=4;k++){const float X=100+500*k;for(float Y=South;Y<North-1;Y+=1142){Box(TConcrete,FVector(X,Y+571,MezzLid-14),FVector(34,1142,28),Shade(FColor(140,132,114),.85f),240,FRotator::ZeroRotator,32);if(R.FRand()<.5f)Over(GRust,FVector(X,Y+R.FRandRange(200,900),MezzLid-28.8),38,R.FRandRange(140,320),FColor(84,46,24));}}
  for(float Y:{-500.f,437.f,1300.f})for(int k=-6;k<=4;k++){const float A=FMath::Max(MezzW,117.f+500*k),B=FMath::Min(MezzE,583.f+500*k);Box(TConcrete,FVector((A+B)*.5f,Y,MezzLid-10),FVector(B-A,28,20),FColor(132,124,108),240,FRotator::ZeroRotator,32);}
  for(int i=0;i<44;i++){const float K=R.FRand();Over(K<.3f?GCrack:K<.55f?GMold:K<.8f?GPeel:GRing,FVector(-150+500*R.RandRange(-5,5)+R.FRandRange(-60,60),R.FRandRange(South+200,North-200),MezzLid-1),R.FRandRange(180,320),R.FRandRange(180,320),K<.3f?FColor(24,20,16):K<.55f?Mould:K<.8f?FColor(110,100,84):FColor(120,96,62));}
  for(int i=0;i<46;i++){const FVector P(R.FRandRange(MezzW+150,MezzE-150),R.FRandRange(South+150,North-150),Mezz+.4);bool Bad=false;for(const auto& V:Voids)Bad|=V.Has(P.X,P.Y,190);if(Bad)continue;const float K=R.FRand();Stain(K<.4f?GDirt:K<.6f?GCrack:K<.8f?GPuddle:GMold,P,R.FRandRange(180,380),R.FRandRange(150,300),R.FRandRange(0,360),K<.4f?FColor(64,56,46):K<.6f?FColor(28,24,20):K<.8f?FColor(20,20,17):Mould);}
  Side(ToNorth,South,MezzW,MezzE,Mezz,MezzLid,{},Green);Side(ToSouth,North,MezzW,MezzE,Mezz,MezzLid,{},Green);
  Side(ToWest,MezzE,South,North,Mezz,MezzLid,{Span(1500,Mezz,1900,Mezz+300),Span(-1000,Mezz,-600,Mezz+300)},Green);Side(ToEast,MezzW,South,North,Mezz,MezzLid,{Span(1500,Mezz,1900,Mezz+300),Span(410,Mezz,750,Mezz+300)},Green);
  // Over the escalators the roof is raised to let people through.
  {const float A=-3130,B=MezzW-30;Solid(FVector((A+B)*.5f,580,MezzLid+15),FVector(B-A+60,400,30),0,TEXT("Stone"));Side(ToEast,A,410,750,Lid,MezzLid,{},Green,true);Side(ToNorth,410,A-30,B,Lid,MezzLid,{},Green,true);Side(ToSouth,750,A-30,B,Lid,MezzLid,{},Green,true);Panels(Span(A,410,B,750),MezzLid,{},TPeel,FColor(140,132,114),500,425,true);}
  // Rails. The gaps over the train are where they gave way.
  Guard(WellA,2|8);for(const auto& P:{FVector2D(-1000,-300),FVector2D(-100,900)})Guard(Span(P.X,WellA.Y1,P.Y,WellA.Y1+1),1);for(const auto& P:{FVector2D(-1000,400),FVector2D(580,900)})Guard(Span(P.X,WellA.Y0,P.Y,WellA.Y0+1),1);
  Guard(WellB,1|4|8);Guard(Span(WellB.X1,1100,WellB.X1+1,WellB.Y1),8);
  Guard(Voids[2],1|4|8);Guard(Voids[3],1|4|2);Guard(Voids[4],4|8);Guard(Voids[5],1|2);
 }
 // Where the slab over the crosstown tracks has folded down: one more way up, and a landmark.
 void Fold(){
  const float X0=312,X1=WellB.X1,Y0=WellB.Y0,W=250,Yc=Y0+W*.5f;Ramp(FVector(X0,Yc,Bed),FVector(X1,Yc,Mezz),W);
  const float Rise=Mezz-Bed,Run=X1-X0;for(int k=1;k<14;k++){const float H=Rise*k/14-26;Solid(FVector(X0+Run*(k+.5f)/14,Yc,Bed+H*.5f),FVector(Run/14,W-6,H),0,TEXT("Stone"));}
  Deck(FVector(695,800,Bed*.5f),FVector(810,100,-Bed)); // fallen in against the platform, level with it
  {FOwn Own(*this,FVector(X0,Yc,0));const float Pitch=FMath::RadiansToDegrees(FMath::Atan2(Rise,Run));const FVector Up=FRotator(Pitch,0,0).RotateVector(FVector(0,0,1));
   const auto On=[&](float K){return FMath::Lerp(FVector(X0,Yc,Bed),FVector(X1,Yc,Mezz),double(K));};const float L=FMath::Sqrt(Rise*Rise+Run*Run);
   const float Cut[]={0,.31f,.66f,1};for(int i=0;i<3;i++){const float M=(Cut[i]+Cut[i+1])*.5f,S=(Cut[i+1]-Cut[i])*L;Box(TConcrete,On(M)-Up*(19+i%2*1.5f),FVector(S-5,W+(i==1?14:-6),38),Shade(Dry,.8f),220,FRotator(Pitch+(i==1?.5f:-.3f),i==1?.8f:-.6f,i==1?.7f:-.5f));
    Quad(TTile,On(Cut[i])+Up*.8f+FVector(6,-W*.5+8,0),On(Cut[i+1])+Up*.8f+FVector(-8,-W*.5+8,0),On(Cut[i+1])+Up*.8f+FVector(-8,W*.5-8,0),On(Cut[i])+Up*.8f+FVector(6,W*.5-8,0),Shade(FColor(104,96,80),.8f),170);
    if(i)for(int b=0;b<11;b++){const FVector P=On(Cut[i])-Up*R.FRandRange(6,26)+FVector(-4,b*23-115,0);Tube(TRust,P+FVector(-16,0,-10),P+FVector(R.FRandRange(14,30),R.FRandRange(-8,8),R.FRandRange(14,40)),1.2f,1.2f,5,Rusty,false);}}
   for(int k=0;k<9;k++){const float K=.08f+k*.1f;const FVector P=On(K)+Up*1.6f+FVector(0,R.FRandRange(-60,60),0),A=FRotator(Pitch,0,0).RotateVector(FVector(R.FRandRange(60,120),0,0)),D(0,R.FRandRange(50,100),0);TGuardValue<int> G(Band,2);const int Kind=k%3==0?GCrack:k%3==1?GDirt:GMold;FColor T=k%3==0?FColor(24,20,17):k%3==1?FColor(52,46,38):Mould;T.A=uint8(R.RandRange(0,255));Sheet(TGrime,P-A-D,P+A-D,P+A+D,P-A+D,T,FVector2D(Kind+.004,Kind+.996));if(k%2)for(int q=0;q<5;q++)Drop(LRubble,On(K+R.FRandRange(-.04f,.04f))+FVector(0,R.FRandRange(-110,110),1),.8f);}
   for(int b=0;b<12;b++){const FVector P(X1+4,Y0+10+b*21,Mezz-R.FRandRange(6,32));Tube(TRust,P,P+FVector(-R.FRandRange(18,46),R.FRandRange(-8,8),-R.FRandRange(4,30)),1.2f,1.2f,5,Rusty,false);}
   // What holds it up: slabs on edge, beams and everything that came down with them.
   for(int k=0;k<20;k++){const float K=R.FRandRange(.12f,.96f);const FVector P=On(K);const float H=(P.Z-Bed)*R.FRandRange(.35f,.85f);const int e=R.FRand()<.35f?-1:1;Box(TConcrete,FVector(P.X,Yc+e*(W*.5f-14),Bed+H*.5f),FVector(R.FRandRange(60,150),R.FRandRange(18,34),H),Shade(Dry,.6f),200,FRotator(R.FRandRange(-16,16),R.FRandRange(-8,8),e*R.FRandRange(-9,3)));}
   for(int k=0;k<16;k++){const float K=k/16.f;const FVector P=On(K);for(int e:{-1,1}){Quad(TConcrete,FVector(P.X,Yc+e*(W*.5f-20),Bed),FVector(P.X+Run/16,Yc+e*(W*.5f-20),Bed),On(K+1/16.f)+FVector(0,e*(W*.5f-20),-30),P+FVector(0,e*(W*.5f-20),-30),FColor(58,54,48),240);if(e>0)Quad(TConcrete,FVector(P.X+Run/16,Yc+W*.5f-20,Bed),FVector(P.X,Yc+W*.5f-20,Bed),P+FVector(0,W*.5f-20,-30),On(K+1/16.f)+FVector(0,W*.5f-20,-30),FColor(58,54,48),240);}}
   Panels(Span(290,750,1100,850),0,{},TConcrete,FColor(104,98,88),160,100);Quad(TConcrete,FVector(290,850,Bed),FVector(290,750,Bed),FVector(290,750,0),FVector(290,850,0),Damp,200);
   Heap(FVector(420,801,0),200,60,14,TConcrete,Dry);Heap(FVector(820,800,0),420,70,26,TConcrete,Dry);Heap(FVector(700,1140,Bed),620,70,60,TConcrete,Dry);Heap(FVector(330,1010,Bed),150,220,30,TConcrete,Dry);
   Box(TMetal,FVector(560,1128,-10),FVector(520,24,24),FColor(74,64,54),200,FRotator(18,4,12));Strew(Span(250,860,1150,1480),Bed+4,60,{LRubble,LRubble,LSplinter,LShard});Strew(Span(340,900,900,1060),40,10,{LRubble});
   Stain(GDirt,FVector(480,1200,Bed+5),420,260,20,FColor(120,114,102));Stain(GDirt,FVector(260,560,.6),520,300,8,FColor(150,144,132));}
 }
 // ---- all of it -------------------------------------------------------------------------------
 void Shell(){
  const FColor Floor_(134,126,112);
  Voids={WellA,WellB,Span(1400,44,1774,356),Span(-2174,44,-1800,356),Span(1950,South-30,2324,-1000),Span(-1524,1874,-1150,North+30),Span(-3130,410,-2712,750)};
  Flights={Span(1150,50,1785,350),Span(-2185,50,-1550,350),Span(1700,-1266,2335,-1006),Span(-1535,1880,-900,2140),Span(-3335,410,-2700,750)};
  // Platforms and track beds; each floor runs on under the walls it meets.
  Platform(Span(West-30,South-30,East+30,SouthEdge),Floor_);Platform(Span(West-30,IsleS,East+30,IsleN),Floor_);Platform(Span(West-30,NorthEdge,East+30,North+30),Floor_);
  Deck(FVector((West+East)*.5,(IsleN+NorthEdge)*.5,Bed-10),FVector(East-West+60,NorthEdge-IsleN,20),TEXT("Dirt"));Deck(FVector(105,(SouthEdge+IsleS)*.5,Bed-10),FVector(6450,IsleS-SouthEdge,20),TEXT("Dirt"));
  Bedding(Span(West-30,IsleN,East+30,NorthEdge));Bedding(Span(3080,SouthEdge,East+30,IsleS));Quad(TConcrete,FVector(-3120,SouthEdge,Bed+1),FVector(3080,SouthEdge,Bed+1),FVector(3080,IsleS,Bed+1),FVector(-3120,IsleS,Bed+1),FColor(50,46,42),240);
  Rails(TrackB,West-30,East+30,1);Rails(TrackC,West-30,East+30,-1);Rails(TrackA,2900,East+30,0);
  {TArray<FTransform> At_;for(float Y:{TrackB,TrackC})for(float X=West-10;X<East+30;X+=66)At_.Add(FTransform(FRotator(R.FRandRange(-.6f,.6f),R.FRandRange(-3,3),R.FRandRange(-.8f,.8f)),FVector(X,Y+R.FRandRange(-9,9),-122)));for(float X=3160;X<East+30;X+=66)At_.Add(FTransform(FVector(X,TrackA,-122)));Crowd(At_,5200,false,[&]{Box(TWood,FVector(0,0,3),FVector(25,252,10),FColor(84,68,54),150);for(int s:{-1,1})Box(TRust,FVector(0,s*75,8),FVector(20,34,2),Rusty,60);});}
  for(float X:{-2900.f,-2050.f,-1150.f,1400.f,2450.f}){const float L=R.FRandRange(260,620);Quad(TWater,FVector(X-L*.5,1130,Bed+.5),FVector(X+L*.5,1130,Bed+.5),FVector(X+L*.5,1220,Bed+.5),FVector(X-L*.5,1220,Bed+.5),Stale,240);Stain(GPuddle,FVector(X+60,1300,Bed+5),380,240,R.FRandRange(0,360),FColor(18,18,15));}
  Strew(Span(West,IsleN+40,East,NorthEdge-40),Bed+5,130,{LPaper,LCans,LRubble,LSplinter,LBone});
  Edge(ToNorth,SouthEdge,West,East,false);Edge(ToSouth,IsleS,West,East,false);Edge(ToNorth,IsleN,West-30,East+30,true);Edge(ToSouth,NorthEdge,West-30,East+30,true);
  // The west end of the train stands against the buffer, and boards carry on from its door.
  Deck(FVector(-3225,TrackA,Bed*.5),FVector(210,IsleS-SouthEdge,-Bed),TEXT("Wood"));for(int i=0;i<13;i++)Box(TWood,FVector(-3322+i*16.2f,TrackA,-2),FVector(15.2,IsleS-SouthEdge-2,4),Shade(FColor(126,106,80),.7f),160);
  for(int e:{-1,1})for(int i=0;i<5;i++)Box(TConcrete,FVector(-3124,TrackA+e*(20+i*30),-20),FVector(3,30,26),i%2?FColor(176,34,26):White,60);
  // Its east end lets down to the track.
  Deck(FVector(3131,TrackA,Bed*.5),FVector(38,IsleS-SouthEdge,-Bed),TEXT("Wood"));for(int i=0;i<3;i++)Box(TWood,FVector(3119+i*12.4f,TrackA,-2),FVector(11.6,IsleS-SouthEdge-2,4),Shade(FColor(126,106,80),.7f),160);for(int i=0;i<4;i++)Box(TWood,FVector(3151,TrackA,-104+i*28),FVector(3,IsleS-SouthEdge-2,26),Shade(FColor(92,76,58),.7f),160);
  Flight(FVector(3302,-431,Bed),180,-Bed,160,TWood,FColor(118,98,74),0,false);{FTurn T(*this,FVector(3302,-431,Bed),180);Fill(-Bed,160,4);for(int e:{-1,1})Tri(-Bed,e*79.f,e,TWood,FColor(70,58,44),FColor(70,58,44));}
  // Outer walls
  const float D=88;Side(ToNorth,South,West,East,0,Lid,{Span(-2300,0,-2000,280),Span(200,0,500,280),Span(-1000-D,0,-1000+D,226)},Oxblood);
  Side(ToSouth,North,West,East,0,Lid,{Span(-2400-D,0,-2400+D,226),Span(2000-D,0,2000+D,226)},Navy);
  Side(ToWest,East,South-30,SouthEdge,0,Lid,{Span(-1000,0,SouthEdge,300)},Oxblood);Side(ToWest,East,SouthEdge,-300,Bed,Lid,{Span(SouthEdge,Bed,-300,330)},Green);Side(ToWest,East,-300,IsleN,0,Lid,{Span(300-D,0,300+D,226)},Green);
  Side(ToWest,East,IsleN,NorthEdge,Bed,Lid,{Span(IsleN,Bed,1145,330),Span(1205,Bed,NorthEdge,330)},Navy);Side(ToWest,East,NorthEdge,North+30,0,Lid,{},Navy);
  Side(ToEast,West,IsleN,NorthEdge,Bed,Lid,{Span(IsleN,Bed,1145,330),Span(1205,Bed,NorthEdge,330)},Navy);Side(ToEast,West,NorthEdge,North+30,0,Lid,{Span(1900-D,0,1900+D,226)},Navy);
  // The arcade between the platforms and the ticket hall, open from floor to lintel.
  {TArray<FTownRect> Open;const float Piers[]={-1260,-960,-650,-365,20};for(int i=0;i<4;i++)Open.Add(Span(Piers[i]+30,0,Piers[i+1]-30,380));Open.Add(Span(50,0,IsleN,380));Side(ToEast,West,South,IsleN,0,HallLid,Open,Green,true);
   for(float Y:Piers){for(int s=0;s<4;s++){FTurn T(*this,FVector(West-15,Y,0),s*90.f);const float H=(s%2?15:30)+3.f,U=(s%2?30:15)+3.f;const auto Zone=[&](float Lo,float Hi,int M,FColor C){Quad(M,FVector(-U,-H,Lo),FVector(U,-H,Lo),FVector(U,-H,Hi),FVector(-U,-H,Hi),C,120);};if(Y<-1200&&s==0)continue;
     FTurn T2(*this,FVector::ZeroVector,0);const float A=s%2?33:18,B=s%2?18:33;const auto Z2=[&](float Lo,float Hi,int M,FColor C){Quad(M,FVector(-A,-B,Lo),FVector(A,-B,Lo),FVector(A,-B,Hi),FVector(-A,-B,Hi),C,120);};(void)Zone;Z2(0,20,TConcrete,Mix(Damp,.75f));Z2(20,66,TSubway,Mix(White,.66f));Z2(66,300,TSubway,White);Z2(300,340,TSubway,Green);Z2(340,380,TConcrete,Buff);Grime(GStreak,0,200,A*2,300,Mix(Streak,1.2f),B+1);}
    Box(TConcrete,FVector(West-15,Y,388),FVector(50,84,18),Mix(Buff,.9f),120);}
   for(int e:{-1,1})Box(TSubway,FVector(West-15+e*17,(South+IsleN)*.5f,420),FVector(4,IsleN-South,36),Green,90);}
  Escalators();Stairs(FVector(1150,200,0),0,300,3,Green);Stairs(FVector(-1550,200,0),180,300,3,Green);Stairs(FVector(1700,-1136,0),0,260,2,Oxblood);Stairs(FVector(-900,2010,0),180,260,2,Navy);
  Steps(-1276,831,0);Steps(1724,831,0);Steps(524,1519,180);Steps(-2676,1519,0);Steps(2824,1519,0);
  Steel();Ceiling();Mezzanine();Fold();
  for(const FVector& P:{FVector(-1400,-1100,0),FVector(1000,-1100,0),FVector(-2400,-200,0),FVector(2500,200,0),FVector(-2000,1800,0),FVector(1200,1900,0),FVector(-2200,950,Bed),FVector(2300,1400,Bed),FVector(3240,-600,Bed),FVector(-2400,-900,Mezz),FVector(2300,900,Mezz),FVector(0,600,Mezz),FVector(0,1800,Mezz)})Check(P);
 }
};
