// The pieces every stop on the line is made of: platform, track, stairs, signs and the line map. Included by Ward.cpp after MapKit.inl.
//
// FStopKit sits between FMapBuilder and a town's builder (struct FTownBuilder:FStopKit), so all of it can be called like any other piece.
// A stop is built in HALL SPACE: the stop frame of TransitLine.h, turned round when the platform is on the -Y side, so the platform
// always lies towards +Y, its edge at y 163 and its floor at z 0. Colliders come from the plain numbers only and never from a random one.
struct FStopLook {
 const TCHAR* Name;                    // on the walls
 const TCHAR *Back,*Ahead;             // the stops at the -X and the +X end of the hall, as read on the signs
 int Here=0;                           // 0 Rockledge, 1 Harrow Street, 2 Pinewood, 3 Skybreak, 4 Meridian, for the line map
 int Kind=0;                           // 0 a tiled vault, 1 rock and timber, 2 cast concrete
 FColor Stripe=FColor(38,84,66);
 float Depth=600,Spring=330,Crown=560; // platform, height of the walls, top of the ceiling (Kind 1 and 2 are flat at Spring+40)
 float StairW=620;                     // clear width of the opening in the back wall, at x 0
};
struct FStopKit:FMapBuilder {
 static constexpr float SBed=-120,SEdge=163,SFar=-210,SHalf=2600,SPortal=2900,SArch=300,SBay=650;
 const FColor SWhite=FColor(205,200,182),SGrout=FColor(92,86,74),SBuff=FColor(190,150,84),SDry=FColor(136,130,120),SDamp=FColor(70,68,64),STactile=FColor(196,158,40),SLime=FColor(222,216,200),
  SBrass=FColor(150,118,62),SVerdigris=FColor(74,118,100),SEnamel=FColor(22,24,26),SInk=FColor(30,28,26),SCream=FColor(232,230,220),SAlarm=FColor(255,50,34),STungsten=FColor(255,196,120),SCool=FColor(206,228,218);
 // Turns building space into hall space for one stop.
 struct FHall:FTurn {FHall(FMapBuilder& In,const Night::FLineStop& S):FTurn(In,S.At,S.Yaw+(S.Side<0?180.f:0.f)){}};

 // ---- drawing helpers ---------------------------------------------------------------------------
 // A flat piece seen from the side To points at, whichever way its corners run.
 void Facet(int M,FVector A,FVector B,FVector C,FVector D,FVector To,FColor T,float Tile=200){
  FVector N=FVector::CrossProduct(B-A,C-A);if(N.SizeSquared()<1e-4)N=FVector::CrossProduct(C-A,D-A);if((N|To)<0)Quad(M,D,C,B,A,T,Tile);else Quad(M,A,B,C,D,T,Tile);
 }
 // Fills where Inside(x,z) is above zero, on the wall plane y=-Off facing -Y. Edges follow the shape, whole rows are one piece.
 void Shape(FTownRect A,float Cell,float Off,int M,FColor C,TFunctionRef<double(double,double)> Inside,float Tile=150){
  if(Blind)return;const int Nx=FMath::Max(1,FMath::CeilToInt(A.W()/Cell)),Nz=FMath::Max(1,FMath::CeilToInt(A.D()/Cell));const double Dx=A.W()/Nx,Dz=A.D()/Nz;
  TArray<double> V;V.SetNumUninitialized((Nx+1)*(Nz+1));for(int j=0;j<=Nz;j++)for(int i=0;i<=Nx;i++)V[j*(Nx+1)+i]=Inside(A.X0+i*Dx,A.Y0+j*Dz);
  const auto Put=[&](double X0,double Z0,double X1,double Z1){Quad(M,FVector(X0,-Off,Z0),FVector(X1,-Off,Z0),FVector(X1,-Off,Z1),FVector(X0,-Off,Z1),C,Tile);};
  for(int j=0;j<Nz;j++){int Run=-1;for(int i=0;i<=Nx;i++){
   const double* L=&V[j*(Nx+1)+FMath::Min(i,Nx-1)];const double Q[4]={L[0],L[1],L[Nx+2],L[Nx+1]};const bool Full=i<Nx&&Q[0]>0&&Q[1]>0&&Q[2]>0&&Q[3]>0;
   if(Full&&Run<0)Run=i;if(!Full&&Run>=0){Put(A.X0+Run*Dx,A.Y0+j*Dz,A.X0+i*Dx,A.Y0+(j+1)*Dz);Run=-1;}
   if(Full||i==Nx||(Q[0]<=0&&Q[1]<=0&&Q[2]<=0&&Q[3]<=0))continue;
   const FVector K[4]={FVector(A.X0+i*Dx,-Off,A.Y0+j*Dz),FVector(A.X0+(i+1)*Dx,-Off,A.Y0+j*Dz),FVector(A.X0+(i+1)*Dx,-Off,A.Y0+(j+1)*Dz),FVector(A.X0+i*Dx,-Off,A.Y0+(j+1)*Dz)};
   TArray<FVector,TInlineAllocator<8>> O;for(int k=0;k<4;k++){const int n=(k+1)&3;if(Q[k]>0)O.Add(K[k]);if((Q[k]>0)!=(Q[n]>0))O.Add(FMath::Lerp(K[k],K[n],Q[k]/(Q[k]-Q[n])));}
   for(int k=1;k+1<O.Num();k+=2)Quad(M,O[0],O[k],O[k+1],O[FMath::Min(k+2,O.Num()-1)],C,Tile);}}
 }
 // Grime under a ceiling.
 void Overhang(int Kind,FVector P,float W,float D,FColor T){TGuardValue<int> G(Band,2);T.A=uint8(R.RandRange(0,255));Sheet(TGrime,P+FVector(-W*.5,-D*.5,0),P+FVector(-W*.5,D*.5,0),P+FVector(W*.5,D*.5,0),P+FVector(W*.5,-D*.5,0),T,FVector2D(Kind+.004,Kind+.996));}
 // Tiles that have let go, down to the mortar, on a wall at y=0.
 void Bare(float X,float Z,int Count,float Off=.7f){
  TGuardValue<int> G(Band,1);constexpr float W=15,H=7.5f;TArray<FIntPoint> Has;FIntPoint P(0,0);
  for(int i=0;i<Count;i++){Has.AddUnique(P);const int D=R.RandRange(0,5);P.X+=D==0?1:D==1?-1:0;P.Y+=D==2||D==4?-1:D==3?1:0;P.X=FMath::Clamp(P.X,-7,7);P.Y=FMath::Clamp(P.Y,-9,9);}
  for(const auto& C:Has){const float A=X+C.X*W+(C.Y&1?W*.5f:0),B=Z+C.Y*H;Quad(TConcrete,FVector(A,-Off,B),FVector(A+W,-Off,B),FVector(A+W,-Off,B+H),FVector(A,-Off,B+H),Shade(FColor(112,102,88),.8f),130);}
 }
 // What sixty years of water did to a bay of wall W wide and H high.
 void Weather(float X,float W,float H){
  if(R.FRand()<.8f)Grime(GStreak,X+R.FRandRange(-.25f,.25f)*W,H*.62f,R.FRandRange(110,240),H*.7f,Mix(Streak,1.3f),3.8f);if(R.FRand()<.6f)Grime(GMold,X+R.FRandRange(-.2f,.2f)*W,58,R.FRandRange(180,340),R.FRandRange(100,170),Mould,1.f);
  if(R.FRand()<.45f)Grime(GRust,X+R.FRandRange(-.3f,.3f)*W,H*.7f,R.FRandRange(60,130),R.FRandRange(140,240),FColor(82,44,22),3.9f);if(R.FRand()<.5f)Grime(GCrack,X+R.FRandRange(-.2f,.2f)*W,R.FRandRange(110,230),R.FRandRange(160,300),R.FRandRange(160,280),FColor(26,22,18),1.2f);
  if(R.FRand()<.4f)Grime(GStreak,X+R.FRandRange(-.3f,.3f)*W,H*.6f,R.FRandRange(50,120),R.FRandRange(180,300),Mix(SLime,.5f),4.f);
 }

 // ---- signs: on a wall at y=0 facing -Y unless they say otherwise -------------------------------------
 // The name of the station, set in small tiles.
 void NameTablet(FVector P,FColor Back,const FString& Name,float Size=40){
  FTurn T(*this,P,0);const float W=WordWidth(Name,Size)*1.02f+74,H=Size*1.85f;Quad(TSubway,FVector(-W*.5,-1.6,-H*.5),FVector(W*.5,-1.6,-H*.5),FVector(W*.5,-1.6,H*.5),FVector(-W*.5,-1.6,H*.5),Back,90);
  for(int e:{-1,1}){Box(TSubway,FVector(0,-2,e*(H*.5f+4)),FVector(W+18,4,9),SBuff,60);Box(TSubway,FVector(e*(W*.5f+4),-2,0),FVector(9,4,H),SBuff,60);Box(TSubway,FVector(0,-2,e*(H*.5f+11)),FVector(W+30,3,5),Mix(Back,.7f),60);Box(TSubway,FVector(e*(W*.5f+11),-2,0),FVector(5,3,H+20),Mix(Back,.7f),60);
   for(int k=0;k<3;k++)Box(TSubway,FVector(e*(W*.5f-16),-2.2,(k-1)*18),FVector(10,1.6,10),k==1?SBuff:Mix(SWhite,.9f),60,FRotator(45,0,0));}
  Words(FVector(0,-2.8f,0),Name,Size,FColor(226,206,152),0,SFresh);Grime(GStreak,R.FRandRange(-60,60),-10,170,140,Streak,3.6f);
 }
 // Clean print, for what has to be read: no wear in the letters, and twice over so thin strokes hold at a distance.
 void Print(FVector P,const FString& Text,float Size,FColor C){
  if(Blind||Baking()||Far(F.TransformPosition(P)))return;for(int s:{-1,1}){Words(P+FVector(s*Size*.012f,s*.05f,0),Text,Size,C,0,SFresh);auto L=Cast<UTextRenderComponent>(Root->GetAttachChildren().Last());if(L)if(auto D=Cast<UMaterialInstanceDynamic>(L->GetMaterial(0)))D->SetScalarParameterValue(TEXT("Age"),0);}
 }
 // A flat arrow. Way: 1 towards +X, -1 towards -X, 2 up, -2 down.
 void Arrow(FVector P,int Way,float S,FColor C){
  const auto At2=[&](float Along_,float Across){return Way==1||Way==-1?P+FVector(Way*Along_,0,Across):P+FVector(Across,0,(Way>0?1:-1)*Along_);};const FVector To(0,-1,0);
  Facet(TPlaster,At2(-S*.5f,-S*.09f),At2(S*.2f,-S*.09f),At2(S*.2f,S*.09f),At2(-S*.5f,S*.09f),To,C,90);Facet(TPlaster,At2(S*.02f,-S*.34f),At2(S*.5f,0),At2(S*.02f,S*.34f),At2(S*.16f,0),To,C,90);
 }
 // A black disc with a crescent: the mark of the night line.
 void NightMark(FVector P,float Rd,FColor Back,FColor Moon){
  FTurn T(*this,P,0);Shape(Span(-Rd,-Rd,Rd,Rd),Rd/7,0,TPlaster,Back,[&](double X,double Z){return Rd*.98-FMath::Sqrt(X*X+Z*Z);});
  Shape(Span(-Rd,-Rd,Rd,Rd),Rd/10,.4f,TPlaster,Moon,[&](double X,double Z){return FMath::Min(Rd*.66-FMath::Sqrt(X*X+Z*Z),FMath::Sqrt(FMath::Square(X+Rd*.3)+FMath::Square(Z-Rd*.12))-Rd*.52);});
 }
 // Black enamel hung across the way so it reads on the run, lettered on both faces. Up: length of its rods, 0 for none. Way: an arrow as seen from the -Y side.
 void HangSign(FVector P,float Yaw,const FString& A,const FString& B,float Up,int Way=0,bool Mark=true,float Size=22){
  TGuardValue<int> G(Band,1);FTurn T(*this,P,Yaw);FOwn Own(*this,FVector::ZeroVector);const float Text=FMath::Max(WordWidth(A,Size),WordWidth(B,Size*.52f)),L=Mark?Size*1.7f:0,Ar=Way?Size*1.9f:0,W=Text+L+Ar+34,H=Size*2.4f;
  if(Up>0)for(int e:{-1,1})Tube(TMetal,FVector(e*(W*.5f-16),0,H*.5f-2),FVector(e*(W*.5f-16),0,Up),1.5f,1.5f,6,FColor(50,52,50),false);Box(TMetal,FVector::ZeroVector,FVector(W,9,H),SEnamel,200);
  for(int s:{-1,1}){FTurn Face(*this,FVector(0,s*4.7f,0),s<0?0:180);Quad(TPlaster,FVector(-W*.5f+4,-.2f,H*.34f),FVector(W*.5f-4,-.2f,H*.34f),FVector(W*.5f-4,-.2f,H*.39f),FVector(-W*.5f+4,-.2f,H*.39f),FColor(214,210,196));
   const int Q=Way==1||Way==-1?(s<0?Way:-Way):Way;const float E=Q==1?1.f:-1.f; // the arrow stands at the end it points to, the mark at the other
   if(Q)Arrow(FVector(E*(W*.5f-Ar*.62f),-.5f,-H*.06f),Q,Size*1.35f,FColor(232,190,84));if(Mark)NightMark(FVector(-E*(W*.5f-L*.68f),-.5f,-H*.06f),Size*.62f,FColor(206,160,52),SEnamel);
   const float Mid=E*(L-Ar)*.5f;Words(FVector(Mid,-.7f,B.IsEmpty()?-H*.06f:H*.06f),A,Size,SCream,0,SFresh);if(!B.IsEmpty())Words(FVector(Mid,-.7f,-H*.31f),B,Size*.52f,FColor(200,198,186),0,SFresh);
   if(R.FRand()<.5f)Grime(GRust,R.FRandRange(-.4f,.4f)*W,4,44,H-14,Rusty,.9f);}
 }
 // Lit box over a way out: red letters that never went off.
 void ExitSign(FVector P,float Yaw,int Way=0,const TCHAR* Text=TEXT("EXIT TO STREET")){
  FTurn T(*this,P,Yaw);const float W=WordWidth(Text,17)+(Way?64:34);Box(TMetal,FVector(0,-6,0),FVector(W,12,32),FColor(40,40,38),120);Quad(TLit,FVector(-W*.5f+4,-12.4f,-12),FVector(W*.5f-4,-12.4f,-12),FVector(W*.5f-4,-12.4f,12),FVector(-W*.5f+4,-12.4f,12),FColor(96,20,12),90);
  Words(FVector(Way?-(Way>0?1:-1)*15:0,-13,0),Text,17,FColor(255,216,190),0,SLit);if(Way)Arrow(FVector((Way>0?1:-1)*(Way==2||Way==-2?1:1)*(W*.5f-24),-13,0),Way,22,FColor(255,210,180));Light(FVector(0,-60,-6),SAlarm,760,2300,.7f);
 }
 // A round clock on a wall, stopped.
 void WallClock(FVector P,float Rd,int Hour,int Min,FColor Case,bool Lit=false){
  FTurn T(*this,P,0);Tube(TMetal,FVector::ZeroVector,FVector(0,-Rd*.22f,0),Rd*1.16f,Rd*1.1f,32,Case);Tube(Lit?TLit:TPlaster,FVector(0,-Rd*.2f,0),FVector(0,-Rd*.24f,0),Rd,Rd*.98f,32,Lit?FColor(214,190,136):FColor(212,204,178));const float Y=-Rd*.25f;
  for(int k=0;k<12;k++){const float A=k*PI/6;Box(TDark,FVector(FMath::Sin(A)*Rd*.84f,Y,FMath::Cos(A)*Rd*.84f),FVector(k%3?Rd*.045f:Rd*.09f,.6f,Rd*.17f),SInk,60,FRotator(-k*30.f,0,0));}
  for(int h=0;h<2;h++){const float A=-(h?Min*PI/30:(Hour+Min/60.f)*PI/6),L=Rd*(h?.72f:.48f);Tube(TDark,FVector(FMath::Sin(A)*-L*.2f,Y-1.2f,FMath::Cos(A)*-L*.2f),FVector(FMath::Sin(A)*L,Y-1.2f,FMath::Cos(A)*L),Rd*(h?.03f:.045f),Rd*.02f,6,SInk);}
  Tube(TMetal,FVector(0,Y,0),FVector(0,Y-3,0),Rd*.07f,Rd*.05f,10,SBrass);Grime(GCrack,Rd*.2f,0,Rd*1.5f,Rd*1.6f,FColor(60,56,46),-Y+3.4f);
 }
 // Split-flap board, lettered on both faces. The night line is the only thing still running.
 void TrainBoard(FVector P,float Yaw,float Up,const TCHAR* To){
  TGuardValue<int> G(Band,1);FTurn T(*this,P,Yaw);const float W=300,H=104;if(Up>0)for(int e:{-1,1})Tube(TMetal,FVector(e*118,0,H*.5f-4),FVector(e*118,0,Up),2.4f,2.4f,7,SEnamel,false);Box(TMetal,FVector::ZeroVector,FVector(W,24,H),FColor(28,32,32),200);
  const FString Rows[]={FString(TEXT("LOCAL       CANCELLED")),FString(TEXT("NIGHT LINE  "))+To,FString(TEXT("EXPRESS     CANCELLED"))};
  for(int s:{-1,1}){FTurn Q(*this,FVector(0,s*12.f,0),s<0?0:180);Words(FVector(0,-.8f,40),TEXT("NEXT TRAIN"),14,FColor(232,206,140),0,SFresh);for(int k=0;k<3;k++){const float Z=18-k*26;Quad(TDark,FVector(-W*.5f+10,-.4f,Z-11),FVector(W*.5f-10,-.4f,Z-11),FVector(W*.5f-10,-.4f,Z+11),FVector(-W*.5f+10,-.4f,Z+11),FColor(12,13,13),90);
    Words(FVector(0,-.9f,Z),Rows[k],15,k==1?FColor(255,196,84):FColor(120,116,104),0,k==1?SLit:SPaint);Quad(TDark,FVector(-W*.5f+10,-1.2f,Z-.6f),FVector(W*.5f-10,-1.2f,Z-.6f),FVector(W*.5f-10,-1.2f,Z+.6f),FVector(-W*.5f+10,-1.2f,Z+.6f),FColor(4,4,4),90);}Grime(GStreak,60,0,120,90,Streak,1.6f);}
 }
 // A bill in a frame, half of them torn.
 void Bill(FVector P,int Kind,float K=1){
  FTurn T(*this,P,0);FOwn Own(*this,FVector::ZeroVector);const float W=122*K,H=176*K;struct FAd {const TCHAR *Top,*Name,*Foot;FColor Back,Mark,Text;};
  static const FAd Ads[]={{TEXT("SLEEP ABOARD"),TEXT("NIGHT LINE"),TEXT("HOME BEFORE MORNING"),FColor(28,38,66),FColor(222,190,110),FColor(230,220,190)},{TEXT("SEE THE PINES"),TEXT("PINEWOOD"),TEXT("AN HOUR FROM TOWN"),FColor(62,92,66),FColor(206,176,108),FColor(236,226,196)},
   {TEXT("ALWAYS COLD"),TEXT("POLLY POP"),TEXT("FIVE CENTS EVERYWHERE"),FColor(156,50,38),FColor(228,190,96),FColor(238,226,196)},{TEXT("ABOVE THE CLOUDS"),TEXT("SKYBREAK"),TEXT("LAST STOP ON THE LINE"),FColor(96,134,158),FColor(238,236,226),FColor(26,40,58)},
   {TEXT("THE CITY NEEDS"),TEXT("MOTORMEN"),TEXT("APPLY AT ANY BOOTH"),FColor(198,186,156),FColor(120,42,34),FColor(44,40,36)},{TEXT("DO NOT WAIT"),TEXT("GO BELOW"),TEXT("CIVIL DEFENCE OFFICE"),FColor(206,168,60),FColor(32,30,28),FColor(32,30,28)}};
  const auto& A=Ads[(Kind%6+6)%6];const bool Torn=Kind>5;const FColor Fr(74,68,56),Dim=Shade(A.Back,.75f,.95f);const float Seed=Kind*7.3f;
  Box(TDark,FVector(0,-1.5f,0),FVector(W+10,3,H+10),FColor(24,22,20),160);for(int e:{-1,1}){Box(TRust,FVector(e*(W*.5f+4),-4,0),FVector(7,6,H+14),Fr,140);Box(TRust,FVector(0,-4,e*(H*.5f+4)),FVector(W+14,6,7),Fr,140);}
  const auto Paper=[&](double X,double Z){const double Rag=5*Rough(X+Seed*90,Z,16)+2*Rough(Z,X+Seed*40,5);return FMath::Min3(W*.5-FMath::Abs(X),H*.5-FMath::Abs(Z),(Torn?Z+H*.10+X*.22:Z+H*.62-X*.5)+Rag);};
  Shape(Span(-W*.5,-H*.5,W*.5,H*.5),4,3.2f,TPlaster,FColor(176,170,150),[&](double X,double Z){return FMath::Min3(Paper(X,Z)+1.6,W*.5-FMath::Abs(X),H*.5-FMath::Abs(Z));});Shape(Span(-W*.5,-H*.5,W*.5,H*.5),4,3.5f,TPlaster,Dim,Paper);
  const double Cz=H*.12,Rr=W*.3;const FTownRect Mid=Span(-W*.45,Cz-W*.36,W*.45,Cz+W*.36);const auto Pic=[&](double X,double Z)->double{Z-=Cz;switch((Kind%6+6)%6){
    case 0:return FMath::Min(Rr-FMath::Sqrt(X*X+Z*Z),FMath::Sqrt(FMath::Square(X+Rr*.5)+FMath::Square(Z-Rr*.2))-Rr*.8);
    case 1:{double Best=-99;for(int k=-1;k<=1;k++){const double U=X-k*W*.26,Hi=k?W*.40:W*.62,V=Z+W*.3;const double Step=FMath::Fmod(FMath::Max(V,0.),Hi/3)/(Hi/3);Best=FMath::Max(Best,FMath::Min(FMath::Min(V,Hi-V),(Hi-V)*.30*(1.15-.45*Step)-FMath::Abs(U)));}return Best;}
    case 3:return FMath::Min(Z+W*.28,FMath::Max(W*.26-Z-FMath::Abs(X+W*.08)*1.05,W*.06-Z-FMath::Abs(X-W*.2)*.9));
    case 4:return FMath::Max(FMath::Min(Rr*.95-FMath::Sqrt(X*X+Z*Z),FMath::Sqrt(X*X+Z*Z)-Rr*.66),FMath::Min(Rr*1.35-FMath::Abs(X),Rr*.2-FMath::Abs(Z)));
    case 5:return FMath::Max(FMath::Min(W*.13-FMath::Abs(X),FMath::Min(Z+W*.02,W*.34-Z)),FMath::Min(Z+W*.33,(Z+W*.33)*.95-FMath::Abs(X)));
    default:return Rr-FMath::Sqrt(X*X+Z*Z);}};
  Shape(Mid,2.2f*K,3.9f,TPlaster,A.Mark,[&](double X,double Z){return FMath::Min(Pic(X,Z),Paper(X,Z)-.5);});const auto Fit_=[&](const TCHAR* S,float Most){return FMath::Min(Most,W*.86f/(FCString::Strlen(S)*.56f));};
  Words(FVector(0,-4.5f,H*.42f),A.Top,Fit_(A.Top,11*K),A.Text);if(!Torn){Words(FVector(0,-4.5f,-H*.26f),A.Name,Fit_(A.Name,24*K),A.Text);Words(FVector(0,-4.5f,-H*.41f),A.Foot,Fit_(A.Foot,9*K),A.Text);}
  Grime(GStreak,0,H*.1f,W,H*.8f,Streak,5.2f);if(Kind%2)Grime(GMold,R.FRandRange(-20,20),-H*.3f,W,H*.4f,Mould,5.f);
 }

 // ---- the line map -------------------------------------------------------------------------------
 // An enamelled case 5 m wide with what is left of the map inside. P is the middle of it on a wall that faces -Y after the turn. Here: 0 Rockledge, 1 Harrow Street,
 // 2 Pinewood, 3 Skybreak, 4 Meridian: the order the train calls in (LineOrder), not the one the track runs in. Meridian is on every map, but only the
 // story goes there: everywhere else it is a stop without service, like the old ones.
 // Everything on the paper is cut by the same tears as the paper, and no tear crosses a stop or its name.
 void LineMap(FVector P,float Yaw,int Here,bool Lamp_=true){
  FTurn T(*this,P,Yaw);FOwn Own(*this,FVector::ZeroVector);const float W=470,H=244;const FColor Case(58,78,68),Paper(240,232,204),Core(250,246,232),Night_(240,104,12),Gilt(255,196,84),Dead(150,142,124),Old(168,104,84),Sea(150,172,170),Park(158,170,126);
  // Case and the board behind the paper.
  Box(TWood,FVector(0,-2,0),FVector(W+6,4,H+6),FColor(70,58,44),190);for(int k=-2;k<=2;k++)Quad(TDark,FVector(k*94-.6f,-4.2f,-H*.5f),FVector(k*94+.6f,-4.2f,-H*.5f),FVector(k*94+.6f,-4.2f,H*.5f),FVector(k*94-.6f,-4.2f,H*.5f),FColor(24,20,16),90);
  Grime(GPeel,-150,60,190,120,FColor(120,110,88),4.5f);Grime(GMold,140,-70,200,110,Mould,4.6f);
  for(int e:{-1,1}){Box(TMetal,FVector(0,-9,e*(H*.5f+7)),FVector(W+30,18,15),Case,170);Box(TMetal,FVector(e*(W*.5f+7),-9,0),FVector(15,18,H+2),Case,170);Box(TMetal,FVector(0,-15,e*(H*.5f+.5f)),FVector(W,4,3),SBrass,120);Box(TMetal,FVector(e*(W*.5f+.5f),-15,0),FVector(3,4,H),SBrass,120);
   for(int g:{-1,1})Tube(TMetal,FVector(e*(W*.5f+7),-18,g*(H*.5f+7)),FVector(e*(W*.5f+7),-20.5f,g*(H*.5f+7)),4,3,10,SBrass);}
  // Reader's left is +X here, so the map is laid out in u, left to right, and u=-x.
  const auto Cap=[](double U,double Z,FVector2D A,FVector2D B){const FVector2D Q(U,Z),D=B-A;const double K=FMath::Clamp(((Q-A)|D)/FMath::Max(1e-6,D|D),0.,1.);return (Q-A-D*K).Size();};
  const auto Rag=[](double U,double Z){return 6*Rough(U+400,Z+90,24)+3*Rough(Z+70,U+800,8)+1.2*Rough(U*3+9,Z*3,8);};
  const auto Left=[&](double U,double Z){ // above zero where there is still paper
   double D=FMath::Min(W*.5-3-FMath::Abs(U),H*.5-3-FMath::Abs(Z));const double G=Rag(U,Z);
   D=FMath::Min(D,(372-(U+Z*1.55))*.54+G*1.1);D=FMath::Min(D,(U*.8+Z+262)*.78+G);                                 // the corners top right and bottom left
   D=FMath::Min(D,Cap(U,Z,{12,130},{-3,50})-FMath::Max(1.,3+(Z-50)*.13)+G*.7);                                         // strips pulled off by hand
   D=FMath::Min(D,Cap(U,Z,{74,-130},{62,-84})-FMath::Max(1.,9-(Z+84)*.10)+G*.8);D=FMath::Min(D,Cap(U,Z,{-228,40},{-206,52})-7+G);
   D=FMath::Min(D,FMath::Sqrt(FMath::Square(U+118)+FMath::Square(Z-18))-5+G*.6);return FMath::Min(D,FMath::Sqrt(FMath::Square(U-112)+FMath::Square(Z+30))-4+G*.6);};
  const FTownRect All=Span(-W*.5,-H*.5,W*.5,H*.5);const auto Ink=[&](FTownRect A,float Cell,float Off,FColor C,TFunctionRef<double(double,double)> In){Shape(Span(-A.X1,A.Y0,-A.X0,A.Y1),Cell,Off,TPlaster,C,[&](double X,double Z){return FMath::Min(In(-X,Z),Left(-X,Z)-.3);},170);};
  Shape(All,3.4f,5.2f,TPlaster,Core,[&](double X,double Z){return FMath::Min3(Left(-X,Z)+2.2+.8*Rough(X*2,Z*2,9),W*.5-3-FMath::Abs(X),H*.5-3-FMath::Abs(Z));},170);Shape(All,3.4f,5.6f,TPlaster,Paper,[&](double X,double Z){return Left(-X,Z);},170);
  // The harbour, the park, and the band across the top.
  Ink(Span(-232,-119,-20,-40),5,5.9f,Sea,[&](double U,double Z){return (-78-Z)+.16*(-U-120)+7*FMath::Sin(U*.045)-3*FMath::Sin(U*.11);});Ink(Span(20,-60,150,60),5,5.9f,Park,[&](double U,double Z){return FMath::Min(34-FMath::Abs(U-92-(Z+22)*.2)*.8,17-FMath::Abs(Z+30))*.9;});
  Ink(Span(-232,86,232,119),4,6.f,SEnamel,[&](double,double Z){return Z-88;});Ink(Span(-232,82,232,87),3,6.f,Night_,[&](double,double Z){return 1.6-FMath::Abs(Z-84.6);});
  const auto Say=[&](double U,double Z,const TCHAR* S,float Size,FColor C){Print(FVector(-U,-9.9f,Z),S,Size,C);};
  NightMark(FVector(212,-6.6f,103),11,Gilt,SEnamel);Say(-114,103,TEXT("HARROW TRANSIT"),19,FColor(240,234,214));Say(92,103,TEXT("NIGHT LINE"),19,Gilt);
  // Lines nobody has run for years, then the one that still does.
  const auto Line=[&](std::initializer_list<FVector2D> V,float Wd,FColor C,float Off,bool Dash=false){TArray<FVector2D> Q(V);FTownRect A{1e9,1e9,-1e9,-1e9};for(auto& K:Q){A.X0=FMath::Min(A.X0,K.X-Wd);A.X1=FMath::Max(A.X1,K.X+Wd);A.Y0=FMath::Min(A.Y0,K.Y-Wd);A.Y1=FMath::Max(A.Y1,K.Y+Wd);}
   Ink(A,FMath::Max(1.6f,Wd*.3f),Off,C,[&](double U,double Z){double D=1e9,Run=0;for(int i=0;i+1<Q.Num();i++){const FVector2D E=Q[i+1]-Q[i];const double L=E.Size(),K=((FVector2D(U,Z)-Q[i])|E)/L;const double Here_=Cap(U,Z,Q[i],Q[i+1]);if(Here_<D){D=Here_;if(Dash&&FMath::Fmod(Run+FMath::Clamp(K,0.,L),14.)>9)D+=Wd;}Run+=L;}return Wd*.5-D;});};
  const auto Dot=[&](FVector2D Q,float Rd,FColor C,float Off){Ink(Span(Q.X-Rd,Q.Y-Rd,Q.X+Rd,Q.Y+Rd),FMath::Max(.9f,Rd*.2f),Off,C,[&](double U,double Z){return Rd*.98-FMath::Sqrt(FMath::Square(U-Q.X)+FMath::Square(Z-Q.Y));});};
  static const FVector2D Stop[5]={{-176,-46},{-58,2},{66,2},{170,34},{212,8}};const bool Onward=Here>3||Field->Chapter>=0||FParse::Param(FCommandLine::Get(),TEXT("StorySets"));
  Line({{-176,-46},{-176,-72},{-150,-98},{-84,-98}},4.4f,Old,6.3f);Line({{-58,2},{-58,-40},{-30,-68},{40,-68}},4.4f,Dead,6.3f);Line({{-58,2},{-58,30},{-94,66},{-150,66}},4.4f,FColor(112,132,146),6.3f,true);Line({{66,2},{98,-30},{160,-30}},4.4f,Dead,6.3f,true);Line({{170,34},{186,34},{212,8}},4.4f,Dead,6.3f,true);
  for(const FVector2D& Q:{FVector2D(-128,-98),FVector2D(-84,-98),FVector2D(-10,-68),FVector2D(40,-68),FVector2D(-104,66),FVector2D(-150,66),FVector2D(160,-30),Stop[4]}){Dot(Q,3.6f,SInk,6.7f);Dot(Q,2.2f,Paper,6.9f);}
  Say(-128,-108,TEXT("FISH MARKET"),6,SInk);Say(-66,-90,TEXT("GULL ISLAND"),6,SInk);Say(-10,-78,TEXT("TANNERY"),6,SInk);Say(40,-59,TEXT("GASWORKS"),6,SInk);Say(-98,75,TEXT("OPERA"),6,SInk);Say(-152,75,TEXT("NAVY YARD"),6,SInk);Say(164,-40,TEXT("OLD QUARRY"),6,SInk);if(!Onward)Say(203,-17,TEXT("MERIDIAN"),6,SInk);
  Say(-36,-111,TEXT("HARBOR"),8,FColor(60,88,92));Say(66,-41,TEXT("THE PINES"),7,FColor(84,100,62));
  Line({{-176,-46},{-128,-46},{-80,2},{118,2},{150,34},{170,34}},17,SInk,6.4f);Line({{-176,-46},{-128,-46},{-80,2},{118,2},{150,34},{170,34}},11.5f,Night_,6.8f);
  for(int k=0;k<4;k++){const bool Change=k<2;Dot(Stop[k],Change?11.5f:8.5f,SInk,7.1f);if(Change)Dot(Stop[k],8.4f,FColor(240,236,222),7.4f);if(k==3)Dot(Stop[k],4.6f,FColor(240,236,222),7.4f);}
  // Stops the night train no longer calls at: a tick across the line.
  for(const FVector2D& Q:{FVector2D(-138,-46),FVector2D(-104,-22)}){Line({Q+FVector2D(-3,6),Q+FVector2D(3,-6)},2.4f,FColor(240,236,222),7.2f);}Say(-134,-60,TEXT("RESERVOIR CLOSED"),5.4f,FColor(110,60,48));Say(-76,-30,TEXT("COURT CLOSED"),5.4f,FColor(110,60,48));
  // The four that count stand on black plates, like the signs on the platforms: they read from across the hall.
  const auto Plate=[&](double U,double Z,const TCHAR* S,float Size){const double Hw=WordWidth(S,Size)*.5+5,Hh=Size*.72;Ink(Span(U-Hw,Z-Hh,U+Hw,Z+Hh),2.4f,7.f,SInk,[&](double A,double B){return FMath::Min(Hw-FMath::Abs(A-U),Hh-FMath::Abs(B-Z));});Say(U,Z,S,Size,FColor(246,240,222));};
  Plate(-171,-20,TEXT("ROCKLEDGE"),14);Plate(-1,24,TEXT("HARROW STREET"),13);Plate(72,-20,TEXT("PINEWOOD"),14);Plate(162,59,TEXT("SKYBREAK RELAY"),13);
  // The story rides on to Meridian. That stretch goes into a batch of its own, over the dead one, so the baked map stays the same for everybody.
  if(Onward){TGuardValue<int> Own_(SetBin,9);Line({{170,34},{186,34},{212,8}},17,SInk,6.45f);Line({{170,34},{186,34},{212,8}},11.5f,Night_,6.85f);Dot(Stop[4],8.5f,SInk,7.15f);Dot(Stop[4],4.6f,FColor(240,236,222),7.45f);Plate(203,-17,TEXT("MERIDIAN"),10);}
  // You are here: a red ring round the stop and a flag that points at it.
  {const FVector2D S=Stop[FMath::Clamp(Here,0,4)],D=Here<2?FVector2D(8,50):Here==2?FVector2D(6,40):Here==3?FVector2D(-45.5,-34):FVector2D(-36,-50);const FColor Red(186,30,20);const FVector2D C=S+D;const float Hw=51,Hh=9.5f;const double E=D.Y>0?1:-1;
   Ink(Span(S.X-18,S.Y-18,S.X+18,S.Y+18),1.4f,7.6f,Red,[&](double U,double Z){return 1.9-FMath::Abs(FMath::Sqrt(FMath::Square(U-S.X)+FMath::Square(Z-S.Y))-14.4);});
   Ink(Span(C.X-Hw,C.Y-32,C.X+Hw,C.Y+32),1.4f,7.6f,Red,[&](double U,double Z){const double Flag=FMath::Min(Hw-1-FMath::Abs(U-C.X),Hh-FMath::Abs(Z-C.Y)),V=(Z-S.Y)*E-17;return FMath::Max(Flag,FMath::Min(FMath::Min(V,FMath::Abs(D.Y)-17-V),V*.42-FMath::Abs(U-S.X)));});
   Print(FVector(-C.X,-9.9f,C.Y),TEXT("YOU ARE HERE"),12,FColor(250,246,232));}
  // Legend, in the corner that held.
  {const FTownRect L=Span(104,-112,224,-54);Ink(L,3,6.3f,SInk,[&](double U,double Z){return FMath::Min3(U-L.X0,L.X1-U,FMath::Min(Z-L.Y0,L.Y1-Z));});Ink(L,3,6.6f,Mix(Paper,1.04f),[&](double U,double Z){return FMath::Min3(U-L.X0,L.X1-U,FMath::Min(Z-L.Y0,L.Y1-Z))-1.4;});
   Line({{112,-67},{134,-67}},7,Night_,7.f);Say(180,-67,TEXT("NIGHT LINE"),7,SInk);Dot({123,-80},4.6f,SInk,7.f);Dot({123,-80},3.1f,FColor(240,236,222),7.2f);Say(180,-80,TEXT("CHANGE HERE"),7,SInk);Dot({123,-91},3.6f,SInk,7.f);Say(180,-91,TEXT("LOCAL STOP"),7,SInk);Line({{112,-103},{134,-103}},4,Dead,7.f,true);Say(180,-103,TEXT("NO SERVICE"),7,SInk);}
  // The two corners that tore still hang by a thread: the blank side of the sheet, curling away from the board.
  const auto Flap=[&](FVector2D A,FVector2D B,float Len,float Lean,FColor C){const FVector2D Way=(B-A).GetSafeNormal();for(int s:{0,1})Drape(TPlaster,9,8,[&](int i,int j){if(s)i=9-i;const double V=j/8.,K=i/9.;const FVector2D Q=FMath::Lerp(A,B,K);const double L=Len*V*(.45+.55*FMath::Sin(PI*FMath::Clamp(K*.9+.08,0.,1.)))*(1+.12*Rough(i*40+A.X,j*30,60)),Bow=FMath::Sin(V*PI*.62);
    return FVector(-(Q.X+Lean*L*.35+Way.X*2*FMath::Sin(V*5)),-7.5-20*Bow-5*V-3*FMath::Sin(K*6+V*4)*V-(s?0:.35),Q.Y-L*(.80+.2*V));},s?Mix(C,.8f):C,150,-1);};
  Flap({190,117},{231,92},30,.5f,FColor(204,198,178));Flap({-228,-84},{-196,-106},26,-.3f,FColor(196,188,166));Flap({-4,104},{22,108},34,.2f,Core);
  // Damp, dirt, a hand, what somebody wrote, and the glass that is left.
  Grime(GStreak,205,10,60,200,FColor(92,72,44),8.7f);Grime(GMold,40,-104,170,46,Mix(Mould,1.3f),8.8f);Grime(GRing,-96,-74,54,54,FColor(96,72,44),8.9f);Grime(GCrack,-222,-20,60,90,FColor(96,90,76),9.4f);
  Grime(GArt+AHands,-196,-28,56,60,Mix(Gore,1.5f),9.2f);Words(FVector(-6,-9.6f,-46),TEXT("DONT GET OFF"),12,FColor(150,20,14),0,SPaint);
  {const auto Pane=[&](std::initializer_list<FVector2D> V){const FVector2D* Q=V.begin();const int N=int(V.size());for(int k=1;k+1<N;k++)Facet(TGlass,FVector(-Q[0].X,-13,Q[0].Y),FVector(-Q[k].X,-13,Q[k].Y),FVector(-Q[k+1].X,-13,Q[k+1].Y),FVector(-Q[k+1].X,-13,Q[k+1].Y),FVector(0,-1,0),FColor(120,140,134),150);};
   Pane({{-234,-121},{-196,-121},{-214,-110},{-234,-84}});Pane({{234,121},{206,121},{222,108},{234,92}}); // only slivers: what is behind the glass reads black
for(int k=0;k<9;k++)Drop(LShard,FVector(R.FRandRange(-210,210),-R.FRandRange(20,70),-P.Z+.6f));}
  // A hooded tube on two arms over the case. It is failing.
  if(Lamp_){const float Z=H*.5f+44;for(int e:{-1,1})Tube(TMetal,FVector(e*120,0,Z-16),FVector(e*120,-44,Z),2,2,6,Case,false);Box(TMetal,FVector(0,-46,Z+5),FVector(300,22,3),Case,150);Box(TMetal,FVector(0,-58,Z-1),FVector(300,3,14),Case,150,FRotator(0,0,-16));Box(TGlow,FVector(0,-46,Z-2),FVector(270,4,4),FColor(255,226,170),160);
   for(int e:{-1,1})Light(FVector(e*112,-98,Z-30),FColor(255,236,206),560,2300,.25f,e<0?2:0);Noise(FAtmosphere::Buzz,FVector(0,-46,Z));}
 }

 // ---- lamps ---------------------------------------------------------------------------------------
 // A pendant: P is the lamp, Up the length of its stem. State 0 dead, 1 steady, 2 failing. Kind as for the look of a stop.
 void Pendant(FVector P,float Up,int State,int Kind,FColor C=FColor(255,214,150),float Power=6800,float Reach=1200){
  {TGuardValue<int> G(Band,1);const bool On=State>0;if(Kind==0){ // brass gallery with four opal globes
    Tube(TMetal,P,P+FVector(0,0,Up),2.2f,2.2f,8,SBrass,false);Tube(TMetal,P+FVector(0,0,Up-8),P+FVector(0,0,Up),12,20,14,SBrass);Tube(TMetal,P-FVector(0,0,12),P+FVector(0,0,6),4,9,12,SBrass);Tube(TMetal,P-FVector(0,0,22),P-FVector(0,0,12),1,5,10,SBrass);
    for(int k=0;k<4;k++){const float A=k*PI/2+.4f;const FVector O(FMath::Cos(A),FMath::Sin(A),0),Q=P+O*46+FVector(0,0,-4);Tube(TMetal,P+FVector(0,0,-6),P+O*28+FVector(0,0,-15),1.6f,1.6f,6,SBrass,false);Tube(TMetal,P+O*28+FVector(0,0,-15),Q,1.6f,1.6f,6,SBrass,false);Tube(TMetal,Q-FVector(0,0,2),Q+FVector(0,0,3),7,8,10,SBrass);
     const bool Lit=On&&!(State==2&&k==1)&&k!=2;if(k==2&&State!=1)continue;const float Rs[]={7,12,13.5f,12,7,.5f};for(int j=0;j<5;j++)Tube(Lit?TGlow:TGlass,Q+FVector(0,0,3+j*5),Q+FVector(0,0,8+j*5),Rs[j],Rs[j+1],12,Lit?Mix(C,.8f):FColor(150,150,138),false);}}
   else if(Kind==1){Tube(TDark,P+FVector(0,0,16),P+FVector(0,0,Up),1,1,5,FColor(16,16,16),false);Tube(TRust,P+FVector(0,0,2),P+FVector(0,0,16),24,6,16,FColor(64,74,62),false);Tube(TRust,P+FVector(0,0,16),P+FVector(0,0,2),5,23,16,Mix(SDry,.8f),false);Tube(On?TGlow:TGlass,P-FVector(0,0,6),P+FVector(0,0,6),4,3,9,On?C:FColor(80,80,72));}
   else{for(int e:{-1,1})Tube(TMetal,P+FVector(e*78,0,0),P+FVector(e*78,0,Up),1.1f,1.1f,5,FColor(60,62,58),false);Box(TRust,P,FVector(186,24,7),FColor(130,132,124),160);for(int s:{-1,1})Box(On?TGlow:TGlass,P+FVector(0,s*7,-6),FVector(168,3.4f,3.4f),On?(State==2&&s>0?Mix(C,.35f):Mix(C,.82f)):FColor(96,100,96),160);}}
  if(!State)return;Light(P-FVector(0,0,Kind?26:44),C,Reach,Power,.5f,State==2?1+(int(FMath::Abs(P.X))/50)%3:0);if(State==2)Noise(FAtmosphere::Buzz,P);
 }
 // A bracket lamp on a wall at y=0.
 void Sconce(FVector P,int State,FColor C=FColor(255,196,120),float Power=2600,float Reach=760){
  FTurn T(*this,P,0);Tube(TMetal,FVector::ZeroVector,FVector(0,-4,0),11,9,12,SBrass);Tube(TMetal,FVector(0,-3,-4),FVector(0,-20,-12),2,2,7,SBrass,false);Tube(TMetal,FVector(0,-20,-12),FVector(0,-20,-2),2,6,8,SBrass);const float Rs[]={6,11,12.5f,10,.5f};for(int j=0;j<4;j++)Tube(State?TGlow:TGlass,FVector(0,-20,-2+j*6),FVector(0,-20,4+j*6),Rs[j],Rs[j+1],12,State?Mix(C,.8f):FColor(140,140,128),false);
  if(State)Light(FVector(0,-48,12),C,Reach,Power,.45f,State==2?2:0);
 }
 // The lamp on a post that says there is a way down here: a green globe with a white foot.
 void GlobePost(FVector P,bool On,FColor C=FColor(64,170,104),float H=258){
  {FTurn T(*this,P,0);Solid(FVector(0,0,H*.5f),FVector(26,26,H),0,TEXT("Metal"));const FColor Iron_(38,58,48);Tube(TMetal,FVector::ZeroVector,FVector(0,0,16),20,18,12,Iron_);Tube(TMetal,FVector(0,0,16),FVector(0,0,60),13,8,12,Iron_);Tube(TMetal,FVector(0,0,60),FVector(0,0,H-34),6,5,12,Iron_);Tube(TMetal,FVector(0,0,H-40),FVector(0,0,H-26),6,17,12,Iron_);
   for(float Z:{60.f,H*.55f})Tube(TMetal,FVector(0,0,Z-4),FVector(0,0,Z+4),9,9,12,Iron_);const float Rs[]={14,21,24,21,13,1};for(int j=0;j<5;j++)Tube(On?TGlow:TGlass,FVector(0,0,H-26+j*9),FVector(0,0,H-17+j*9),Rs[j],Rs[j+1],16,On?(j<2?FColor(214,226,206):Mix(C,.9f)):FColor(60,80,66),false);Tube(TMetal,FVector(0,0,H+18),FVector(0,0,H+30),4,.5f,8,Iron_);}
  if(On)Light(P+FVector(0,0,H+44),C,1100,5200,1.1f);
 }

 // ---- the hall ------------------------------------------------------------------------------------
 // A wall at y=0 from X0 to X1, H high, in the look of the stop. Open: where there is none of it, (from,z0)-(to,z1).
 void StopWall(const FStopLook& L,float X0,float X1,float Z0,float H,const TArray<FTownRect>& Open){
  for(const auto& P:Minus({Span(X0,Z0,X1,H)},Open))for(double X=P.X0;X<P.X1-1;){const double N=FMath::Min(P.X1,(FMath::FloorToDouble((X+.5+SBay*.5)/SBay)+1)*SBay-SBay*.5);
   const auto Zone=[&](float Lo,float Hi,int M,FColor C,float Tile){Lo=FMath::Max(double(Lo),P.Y0);Hi=FMath::Min(double(Hi),P.Y1);if(Hi-Lo>.5f)Quad(M,FVector(X,0,Lo),FVector(N,0,Lo),FVector(N,0,Hi),FVector(X,0,Hi),C,Tile);};
   const auto Lip=[&](float Z,float Hh,float D,int M,FColor C){if(Z>P.Y0&&Z<P.Y1)Box(M,FVector((X+N)*.5,-D*.5,Z),FVector(N-X,D,Hh),C,60,FRotator::ZeroRotator,8);};
   if(L.Kind==0){const FColor W=Shade(SWhite,.92f,1.04f);Zone(Z0,0,TConcrete,SDamp,240);Zone(0,16,TConcrete,Mix(SDamp,.75f),200);Zone(16,72,TSubway,Mix(L.Stripe,.62f),120);Zone(72,H-62,TSubway,W,120);Zone(H-62,H-24,TSubway,Shade(L.Stripe,.9f),90);Zone(H-24,H,TSubway,Mix(W,.9f),120);Lip(72,4,2.f,TSubway,SBuff);Lip(H-62,5,2.4f,TSubway,SBuff);Lip(H-24,5,2.4f,TSubway,SBuff);Lip(H-3,14,13,TConcrete,FColor(150,142,122));}
   else if(L.Kind==2){const FColor W=Shade(FColor(142,144,140),.86f,1.05f);Zone(Z0,0,TConcrete,SDamp,240);Zone(0,96,TConcrete,Mix(W,.62f),260);Zone(96,H-70,TConcrete,W,260);Zone(H-70,H-46,TPlaster,Shade(L.Stripe,.85f),160);Zone(H-46,H,TConcrete,Mix(W,.85f),260);for(double J=X+2;J<N;J+=162.5)Quad(TDark,FVector(J-1,-.3,FMath::Max(0.,P.Y0)),FVector(J+1,-.3,FMath::Max(0.,P.Y0)),FVector(J+1,-.3,P.Y1),FVector(J-1,-.3,P.Y1),FColor(40,38,36),90);}
   else{const FColor C=Shade(FColor(112,106,98),.88f,1.06f);const int Nx=FMath::Max(1,int((N-X)/54)),Nz=FMath::Max(1,int(P.D()/56));Drape(TRock,Nx,Nz,[&](int i,int j){const double U=X+(N-X)*i/Nx,V=P.Y0+P.D()*j/Nz;const FVector Q=At(FVector(U,0,V));const double Edge=FMath::Min3(1.,FMath::Min(U-P.X0,P.X1-U)/60,1.);return FVector(U,-2-FMath::Max(0.,9+15*Rough(Q.X+Q.Y,V+Q.X*.3,120)+8*Rough(V,Q.X-Q.Y,44))*FMath::Clamp(Edge,0.,1.),V);},C,260);}
   X=N;}
 }
 double Vault(const FStopLook& L,double Y) const{const double A=(L.Depth+SEdge-SFar)*.5,T=FMath::Clamp((Y-SFar-A)/A,-1.,1.);return L.Kind?L.Spring+40:L.Spring+(L.Crown-L.Spring)*FMath::Sqrt(FMath::Max(0.,1-T*T));}
 // Everything solid, and the big surfaces: bed, platform, four walls, ceiling, the two throats. Stairs start in the opening in the back wall.
 void Hall(const FStopLook& L){
  const float Yb=SEdge+L.Depth,Top=L.Kind?L.Spring+40:L.Crown,Half=L.StairW*.5f,Mid=(SFar+Yb)*.5f;const FVector To(0,0,-1);
  // ---- colliders
  Solid(FVector(0,(SFar+SEdge)*.5f,SBed-30),FVector(SPortal*2,SEdge-SFar+80,60),0,TEXT("Stone"));Deck(FVector(0,(SEdge+Yb+40)*.5f,SBed*.5f-10),FVector(SHalf*2,Yb+40-SEdge,-SBed+20));
  Solid(FVector(0,SFar-20,(Top+SBed)*.5f),FVector(SHalf*2+40,40,Top-SBed),0,TEXT("Stone"));
  for(int e:{-1,1}){Solid(FVector(e*(Half+SHalf)*.5f+e*10,Yb+20,Top*.5f),FVector(SHalf-Half+20,40,Top),0,TEXT("Stone"));Solid(FVector(e*(SHalf+20),(210+Yb+40)*.5f,(Top+SBed)*.5f),FVector(40,Yb+40-210,Top-SBed),0,TEXT("Stone"));
   Solid(FVector(e*(SHalf+20),0,(330+Top)*.5f+5),FVector(40,440,Top-330+10),0,TEXT("Stone"));for(int s:{-1,1})Solid(FVector(e*(SHalf+SPortal)*.5f,s*230,105),FVector(SPortal-SHalf,40,450),0,TEXT("Stone"));Solid(FVector(e*(SHalf+SPortal)*.5f,0,350),FVector(SPortal-SHalf,500,40),0,TEXT("Stone"));}
  Solid(FVector(0,Yb+20,(SArch+Top)*.5f+20),FVector(L.StairW,40,Top-SArch-40),0,TEXT("Stone"));Solid(FVector(0,Mid,Top+20),FVector(SHalf*2+80,Yb-SFar+80,40),0,TEXT("Stone"));
  FOwn Own(*this,FVector(3,0,0));
  // ---- floor
  for(float X=-SHalf;X<SHalf-1;X+=260)for(float Y=SEdge+20;Y<Yb-1;){const float N=FMath::Min(Yb,Y+290);Quad(TConcrete,FVector(X,Y,0),FVector(X+260,Y,0),FVector(X+260,N,0),FVector(X,N,0),Shade(L.Kind==1?FColor(112,106,96):FColor(136,130,118),.9f,1.06f),240);Y=N;}
  if(L.Kind==0){ // a border of dark marble round the platform, and a star under each lamp
   for(float Y:{SEdge+96,Yb-54})Quad(TTile,FVector(-SHalf,Y,.5f),FVector(SHalf,Y,.5f),FVector(SHalf,Y+22,.5f),FVector(-SHalf,Y+22,.5f),Mix(L.Stripe,.8f),110);}
  for(float X=-SHalf+80;X<SHalf;X+=520)Quad(TDark,FVector(X-1.2,SEdge+66,.3),FVector(X+1.2,SEdge+66,.3),FVector(X+1.2,Yb,.3),FVector(X-1.2,Yb,.3),FColor(40,36,32));
  // The edge: coping, the yellow strip with pieces gone, and where the doors come to rest.
  for(float X=-SHalf;X<SHalf-1;X+=65){if(R.FRand()<.04f)continue;Quad(TConcrete,FVector(X+.5,SEdge+22,.8),FVector(X+64.5,SEdge+22,.8),FVector(X+64.5,SEdge+66,.8),FVector(X+.5,SEdge+66,.8),R.FRand()<.2f?Shade(Mix(STactile,.6f)):Shade(STactile,.78f,1.02f),60);}
  for(int c=-1;c<=1;c++)for(int d=-1;d<=1;d++){const float X=c*1580+d*500;const auto Mark=[&](float A,float B,float C,float D){Quad(TPlaster,FVector(A,B,1.f),FVector(C,B,1.f),FVector(C,D,1.f),FVector(A,D,1.f),Shade(FColor(206,204,190),.6f,.9f),90);};for(int e:{-1,1}){Mark(X+e*84-4,SEdge+70,X+e*84+4,SEdge+164);Mark(FMath::Min(X+e*84,X+e*50),SEdge+164,FMath::Max(X+e*84,X+e*50),SEdge+172);}}
  // Its face, with rungs let into it where no door ever stops: 2 near the middle, 2 near the ends.
  static const float Rung[]={-2360,-790,790,2360};{FTurn T(*this,FVector(0,SEdge,0),0);const FColor C=Shade(SDamp,.8f);float X=-SHalf;const auto Face=[&](float A,float B,float Lo,float Hi){Quad(TConcrete,FVector(A,0,Lo),FVector(B,0,Lo),FVector(B,0,Hi),FVector(A,0,Hi),C,220);};
   for(float K:Rung){Face(X,K-46,SBed,-18);Face(K-46,K+46,-30,-18);X=K+46;for(int e:{-1,1})Facet(TConcrete,FVector(K+e*46,0,SBed),FVector(K+e*46,40,SBed),FVector(K+e*46,40,-30),FVector(K+e*46,0,-30),FVector(-e,0,0),Mix(C,.6f),200);Quad(TConcrete,FVector(K-46,40,SBed),FVector(K+46,40,SBed),FVector(K+46,40,-30),FVector(K-46,40,-30),FColor(26,24,22),200);
    for(int e:{-1,1})Box(TRust,FVector(K+e*24,7,-66),FVector(5,5,100),FColor(126,100,52),120);for(float Z=-108;Z<-20;Z+=22)Box(TRust,FVector(K,7,Z),FVector(46,4,4),FColor(136,108,56),120);const FVector P=At(FVector(K,-4,SBed)),Way=F.TransformVectorNoScale(FVector(0,1,0));Field->Ladders.Add({P,Way,P.Z-SBed});}
   Face(X,SHalf,SBed,-18);for(float U=-SHalf;U<SHalf-1;U+=260)Box(TConcrete,FVector(U+130,11,-9),FVector(259,22,19),Shade(FColor(156,148,130),.86f),160,FRotator::ZeroRotator,8);}
  // ---- track
  for(float X=-SPortal;X<SPortal-1;X+=580)Drape(TBallast,12,8,[&](int i,int j){const double U=X+580*i/12.,V=SFar+(SEdge-SFar)*j/8.;return FVector(U,V,SBed+2+4.5*Rough(U,V,90)+3*Rough(V,U,31));},Shade(FColor(110,104,96),.9f),200);
  // In the tunnel mouths the bed is as wide as the opening, and the platform shows its cut end. Skybreak (Kind 2) lays its own.
  if(L.Kind!=2)for(int e:{-1,1}){const float X0=e>0?SHalf:-SPortal;Drape(TBallast,6,2,[&](int i,int j){const double U=X0+(SPortal-SHalf)*i/6.,V=SEdge+49*j/2.;return FVector(U,V,SBed+2+4.5*Rough(U,V,90)+3*Rough(V,U,31));},FColor(96,90,84),200);
   Facet(TConcrete,FVector(e*SHalf,SEdge,SBed),FVector(e*SHalf,212,SBed),FVector(e*SHalf,212,0),FVector(e*SHalf,SEdge,0),FVector(e,0,0),Mix(SDamp,.9f),220);}
  for(float X=-SPortal+20;X<SPortal;X+=64)if(R.FRand()>.06f)Box(TWood,FVector(X,R.FRandRange(-4,4),SBed+4),FVector(23,248,8),Shade(FColor(84,68,54),.6f),180,FRotator(0,R.FRandRange(-2,2),0));
  for(float X=-SPortal;X<SPortal-1;X+=725){const float M=X+362.5f;for(int s:{-1,1}){Box(TRust,FVector(M,s*75,-111),FVector(725,13,2.4),Mix(Rusty,.8f),160);Box(TRust,FVector(M,s*75,-108.5f),FVector(725,2.6,5),Mix(Rusty,.7f),160);Box(TMetal,FVector(M,s*75,-107.4f),FVector(724,6.6,2.8),FColor(126,108,92),120);}
   Box(TRust,FVector(M,-140,-109),FVector(725,7,9),FColor(84,60,46),160);if(R.FRand()<.8f)Box(TWood,FVector(M,-143,-95),FVector(711,25,4),Shade(FColor(120,108,84),.7f),160);for(float U=X+60;U<X+725;U+=300)Box(TConcrete,FVector(U,-140,-117),FVector(18,20,10),FColor(140,130,116),60);}
  for(int k=0;k<9;k++)Stain(k%2?GPuddle:GDirt,FVector(R.FRandRange(-2700,2700),R.FRandRange(-120,120),SBed+7),R.FRandRange(200,420),R.FRandRange(120,190),R.FRandRange(0,360),FColor(24,24,20));Strew(Span(-2700,SFar+20,2700,SEdge-20),SBed+8,60,{LPaper,LCans,LRubble,LPaper,LSplinter,LBone});
  // ---- walls
  const float Wh=L.Kind?Top:L.Spring; // under a flat ceiling the walls go all the way up
  {FTurn T(*this,FVector(0,SFar,0),180);StopWall(L,-SHalf,SHalf,SBed,Wh,{});for(int k=-3;k<=3;k++)Weather(k*SBay,SBay,L.Spring);}
  {FTurn T(*this,FVector(0,Yb,0),0);StopWall(L,-SHalf,SHalf,0,Wh,{Span(-Half,0,Half,SArch)});for(int k=-3;k<=3;k++)if(k)Weather(k*SBay,SBay-80,L.Spring);}
  for(int e:{-1,1}){FTurn T(*this,FVector(e*SHalf,0,0),e>0?-90:90);const auto Sx=[&](double Y){return e>0?-Y:Y;}; // along this wall, world y
   StopWall(L,FMath::Min(Sx(210),Sx(Yb)),FMath::Max(Sx(210),Sx(Yb)),SBed,L.Spring,{});for(int i=0;i<24;i++){const double A=FMath::Lerp(double(SFar),double(Yb),i/24.),B=FMath::Lerp(double(SFar),double(Yb),(i+1)/24.);Facet(L.Kind==1?TRock:L.Kind?TConcrete:TSubway,FVector(Sx(A),0,L.Spring),FVector(Sx(B),0,L.Spring),FVector(Sx(B),0,Vault(L,B)),FVector(Sx(A),0,Vault(L,A)),FVector(0,-1,0),Mix(L.Kind?FColor(128,124,116):SWhite,.82f),L.Kind?260:120);}
   // The mouth of the tunnel: a heavy frame, then bare concrete going into the dark.
   const FColor Fr=L.Kind==0?Mix(L.Stripe,.9f):L.Kind==1?FColor(84,66,48):FColor(120,120,114);const int Fm=L.Kind==0?TSubway:L.Kind==1?TWood:TConcrete;for(int s:{-1,1})Box(Fm,FVector(s*(210+22),-8,105),FVector(44,16,450),Fr,120);Box(Fm,FVector(0,-8,352),FVector(508,16,44),Fr,120);if(L.Kind==0)Box(TConcrete,FVector(0,-12,356),FVector(60,24,66),FColor(160,150,128),90);
   for(int s:{-1,1})Facet(TConcrete,FVector(s*210,0,SBed),FVector(s*210,300,SBed),FVector(s*210,300,330),FVector(s*210,0,330),FVector(-s,0,0),FColor(84,80,72),260);Facet(TConcrete,FVector(-210,0,330),FVector(210,0,330),FVector(210,300,330),FVector(-210,300,330),To,FColor(70,66,60),260);
   for(int s:{-1,1})Tube(TDark,FVector(s*204,0,60),FVector(s*204,300,60),3,3,6,FColor(18,18,18),false);
   {const float Y=Sx(SEdge+130);NightMark(FVector(Y,-.8f,196),26,FColor(206,160,52),SEnamel);Words(FVector(Sx(Yb-190),-1.2f,206),e>0?L.Ahead:L.Back,30,L.Kind?SCream:SInk,0,SPaint);Words(FVector(Sx(Yb-190),-1.2f,170),TEXT("KEEP BACK FROM THE EDGE"),13,FColor(150,36,26),0,SPaint);}
   Light(FVector(Sx(-150),-50,250),SAlarm,900,2600,1.f);Tube(TMetal,FVector(Sx(-190),-4,250),FVector(Sx(-190),-16,250),13,12,12,FColor(40,40,38));Tube(TGlow,FVector(Sx(-190),-16,250),FVector(Sx(-190),-20,250),8,7,12,FColor(230,36,20));}
  // ---- ceiling
  if(L.Kind==0){const int N=24;const double A=(Yb-SFar)*.5;const auto Pt=[&](int i,double In){const double Q=PI*i/N;return FVector(0,Mid-(A-In)*FMath::Cos(Q),L.Spring+(L.Crown-L.Spring-In)*FMath::Sin(Q));};
   for(int k=0;k<16;k++){const float X0=-SHalf+k*325.f,X1=X0+325;const float Seed=R.FRandRange(0,900);for(int i=0;i<N;i++){const double Rot=Rough(k*140+Seed,i*60,110);const int M=Rot>.42?TConcrete:Rot>.30?TPeel:TSubway;const FColor C=M==TSubway?Shade(Mix(SWhite,i<2||i>N-3?.78f:.9f),.9f,1.04f):Shade(FColor(120,110,94),.8f);const FVector P=Pt(i,0),Q=Pt(i+1,0);const FVector Dn(0,Mid-(P.Y+Q.Y)*.5,L.Spring-(P.Z+Q.Z)*.5-1);
     Facet(M,FVector(X0,P.Y,P.Z),FVector(X1,P.Y,P.Z),FVector(X1,Q.Y,Q.Z),FVector(X0,Q.Y,Q.Z),Dn,C,120);}}
   // Ribs of glazed tile, edged in cream, standing on piers against both walls.
   for(int k=0;k<8;k++){const float X=-2275+k*SBay;for(int i=0;i<N;i++){const FVector P=Pt(i,16),Q=Pt(i+1,16),U=Pt(i,0),V=Pt(i+1,0);const FVector Dn(0,Mid-(P.Y+Q.Y)*.5,L.Spring-(P.Z+Q.Z)*.5-1);const auto Strip=[&](float A_,float B_,FColor C,float Lift_){Facet(TSubway,FVector(X+A_,P.Y,P.Z-Lift_),FVector(X+B_,P.Y,P.Z-Lift_),FVector(X+B_,Q.Y,Q.Z-Lift_),FVector(X+A_,Q.Y,Q.Z-Lift_),Dn,C,90);};
      Strip(-34,-22,SBuff,0);Strip(-22,22,Shade(L.Stripe,.85f,1.05f),.5f);Strip(22,34,SBuff,0);for(int e:{-1,1})Facet(TSubway,FVector(X+e*34,P.Y,P.Z),FVector(X+e*34,Q.Y,Q.Z),FVector(X+e*34,V.Y,V.Z),FVector(X+e*34,U.Y,U.Z),FVector(e,0,0),Mix(SBuff,.7f),90);}
    for(int s:{0,1}){FTurn T(*this,FVector(X,s?Yb:SFar,0),s?0:180);if(s&&FMath::Abs(X)<Half+30){continue;}Box(TSubway,FVector(0,-8,(L.Spring+(s?0:SBed))*.5f),FVector(68,16,L.Spring-(s?0:SBed)),Shade(L.Stripe,.85f),100,FRotator::ZeroRotator,8);for(int e:{-1,1})Box(TSubway,FVector(e*30,-9,L.Spring*.5f),FVector(9,18,L.Spring),SBuff,60,FRotator::ZeroRotator,8);Box(TConcrete,FVector(0,-14,L.Spring-8),FVector(92,28,26),FColor(164,154,132),90);Box(TConcrete,FVector(0,-11,10),FVector(84,22,20),Mix(SDry,.8f),90);if(s)Solid(FVector(0,-9,L.Spring*.5f),FVector(72,18,L.Spring),0,TEXT("Stone"));}}
   // Leaded lights in the crown: the street used to shine through them.
   for(float X:{-1300.f,0.f,1300.f}){const double Z=Pt(N/2,0).Z-7;for(int a=0;a<5;a++)for(int b=0;b<3;b++){const FVector C(X-160+a*80,Mid-70+b*70,Z);if((a*7+b*3+int(X))%6==1){Box(TDark,C+FVector(0,0,2),FVector(74,64,2),FColor(6,8,10),90);continue;}Quad(TLit,C+FVector(-37,-32,0),C+FVector(-37,32,0),C+FVector(37,32,0),C+FVector(37,-32,0),(a+b)%2?FColor(40,60,66):FColor(54,72,64),90);Tube(TMetal,C+FVector(-37,-32,-1),C+FVector(37,32,-1),1,1,4,SInk,false);Tube(TMetal,C+FVector(37,-32,-1),C+FVector(-37,32,-1),1,1,4,SInk,false);}
    for(int a=0;a<=5;a++)Box(TMetal,FVector(X-200+a*80,Mid,Z-3),FVector(6,216,8),SBrass,90);for(int b=0;b<=3;b++)Box(TMetal,FVector(X,Mid-105+b*70,Z-3),FVector(406,6,8),SBrass,90);Light(FVector(X,Mid,Z-60),FColor(130,170,190),1100,2400,.9f);}}
  else{const float Z=Top;for(float X=-SHalf;X<SHalf-1;X+=325)for(int j=0;j<4;j++){const float A=FMath::Lerp(SFar,Yb,j/4.f),B=FMath::Lerp(SFar,Yb,(j+1)/4.f);if(L.Kind==2){Quad(TConcrete,FVector(X,A,Z),FVector(X,B,Z),FVector(X+325,B,Z),FVector(X+325,A,Z),Shade(FColor(120,120,114),.86f),300);continue;}
     const int N=6;for(int i=0;i<N;i++){const float U=X+325.f*i/N;if(R.FRand()<.07f){Quad(TRock,FVector(U,A,Z),FVector(U,B,Z),FVector(U+54,B,Z),FVector(U+54,A,Z),FColor(60,56,50),260);continue;}Box(TWood,FVector(U+27,(A+B)*.5f,Z-5+R.FRandRange(-2,2)),FVector(51,B-A+8,6),Shade(FColor(104,82,60),.62f),190,FRotator(0,R.FRandRange(-.8f,.8f),0));}}
   for(int k=0;k<8;k++){const float X=-2275+k*SBay;if(L.Kind==2){Box(TConcrete,FVector(X,Mid,Z-20),FVector(60,Yb-SFar,40),FColor(126,126,120),260);for(int s:{0,1})if(!s||FMath::Abs(X)>Half+30){Box(TConcrete,FVector(X,s?Yb-12:SFar+10,Z*.5f+(s?0:SBed*.5f)),FVector(60,s?24:20,Z-(s?0:SBed)),FColor(132,132,126),260);if(s)Solid(FVector(X,Yb-12,Z*.5f),FVector(62,24,Z),0,TEXT("Stone"));}continue;}
     // A set of timbers: two posts and a log over them, wedged and dogged.
     Tube(TWood,FVector(X,SFar,Z-24),FVector(X,Yb,Z-26),21,19,12,Shade(FColor(110,84,60),.8f));for(int s:{0,1})if(!s||FMath::Abs(X)>Half+30){const float Y=s?Yb-19:SFar+16;Tube(TWood,FVector(X,Y,s?0:SBed),FVector(X,Y,Z-42),19,17,12,Shade(FColor(112,88,62),.8f),false);if(s)Solid(FVector(X,Y,Z*.5f),FVector(40,42,Z),0,TEXT("Wood"));for(int e:{-1,1})Box(TWood,FVector(X+e*46,Y,Z-74),FVector(96,13,13),Shade(FColor(98,76,54),.7f),150,FRotator(e*-45,0,0));Box(TRust,FVector(X,Y-(s?20:-18),Z-48),FVector(9,3,40),Rusty,90);}}}
  // Damp, dirt, blood and what people dropped.
  for(int i=0;i<18;i++){const FVector P(R.FRandRange(-SHalf+150,SHalf-150),R.FRandRange(SEdge+150,Yb-110),.4);const float K=R.FRand();Stain(K<.35f?GDirt:K<.55f?GPuddle:K<.72f?GCrack:K<.85f?GMold:GRing,P,R.FRandRange(150,360),R.FRandRange(130,280),R.FRandRange(0,360),K<.35f?FColor(60,54,46):K<.55f?FColor(20,20,18):K<.72f?FColor(28,24,20):K<.85f?Mould:FColor(40,37,32));}
  Strew(Span(-SHalf+60,SEdge+90,SHalf-60,Yb-40),.6f,70,{LPaper,LPaper,LCans,LRubble,LShard,LPaper,LSplinter});for(float X:{-1750.f,420.f,1900.f}){Stain(GPuddle,FVector(X,SEdge+260,.4f),230,170,20,FColor(18,20,18));Noise(FAtmosphere::Drip,FVector(X,SEdge+260,8));}Noise(FAtmosphere::Creak,FVector(-600,0,L.Spring));Noise(FAtmosphere::Creak,FVector(1500,Mid,L.Spring));
 }
 // Benches, signs, maps, lamps and the people who waited: what every platform has, in the bays between the piers.
 // MapBay: the bay (-3..3, not 0) the line map hangs in. States: the seven lamps from -X to +X.
 void Furnish(const FStopLook& L,int MapBay,std::initializer_list<int> States){
  const float Yb=SEdge+L.Depth;FOwn Own(*this,FVector(5,0,0));const FColor Lamp_=L.Kind==2?SCool:L.Kind==1?FColor(255,190,112):FColor(255,214,150);
  {int k=-3;for(int S:States){const float X=k*SBay,Y=SEdge+L.Depth*(L.Kind?.45f:.5f),Z=L.Kind?L.Spring-28:330;if(S>=0)Pendant(FVector(X,Y,Z),Vault(L,Y)-Z,S,L.Kind,Lamp_);k++;}}
  {FTurn T(*this,FVector(0,SFar,0),180);for(int k:{-2,0,2})NameTablet(FVector(k*SBay,L.Kind==1?-26.f:0.f,176),L.Stripe,L.Name);int Q=0;for(int k:{-3,-1,1,3})for(int e:{-1,1})Bill(FVector(k*SBay+e*96,L.Kind==1?-26.f:-1.f,156),(Q++*5+1)%12);
   for(int k:{-1,1})Sconce(FVector(k*SBay,L.Kind==1?-26.f:0.f,232),k>0?2:1,Lamp_,2400,800);}
  {FTurn T(*this,FVector(0,Yb,0),0);const float Y=L.Kind==1?-26.f:0.f;for(int k:{-3,-2,-1,1,2,3}){const float X=k*SBay;if(k==MapBay){LineMap(FVector(X,Y,166),0,L.Here);continue;}
    NameTablet(FVector(X,Y,214),L.Stripe,L.Name,34);if(k==-MapBay){Bill(FVector(X-170,Y-1,118),3,.8f);Bill(FVector(X+170,Y-1,118),8,.8f);}
    {TGuardValue<int> G(Band,1);const FVector S=PropSize(TEXT("subway_bench"));Model(TEXT("subway_bench"),FVector(X,-46,0),180,1,Worn());Solid(FVector(X,-46,S.Z*.5f),FVector(S.X-8,S.Y,S.Z),0,TEXT("Wood"));}}
   for(int e:{-1,1}){TGuardValue<int> G(Band,1);const float X=e*(L.StairW*.5f+62);Model(TEXT("bin"),FVector(X,-46,0),e*8,1,Worn());Solid(FVector(X,-46,45),FVector(66,50,90),0,TEXT("Metal"));}
   ExitSign(FVector(0,-2,SArch+22),0,2);}
  // Hung low over the way so they read from the train and from the stairs.
  const float Sz=L.Kind?L.Spring-56:272;for(int e:{-1,1}){const float Y=SEdge+300;HangSign(FVector(e*980,Y,Sz),90,e>0?FString(TEXT("TO "))+L.Ahead:FString(TEXT("TO "))+L.Back,TEXT("NIGHT LINE   STAND CLEAR OF THE EDGE"),Vault(L,Y)-Sz);}
  TrainBoard(FVector(-430,SEdge+230,L.Kind?L.Spring-66:286),0,Vault(L,SEdge+230)-(L.Kind?L.Spring-66:286),L.Ahead);
  {TGuardValue<int> G(Band,1);Model(TEXT("suitcase"),FVector(-1180,SEdge+330,0),30,.95f,FColor(150,98,62));Model(TEXT("suitcase_b"),FVector(-1120,SEdge+372,0),100,.85f,FColor(86,96,110),FRotator(0,0,82));Model(TEXT("suitcase"),FVector(1720,Yb-120,0),-14,.9f,FColor(118,52,46));Model(TEXT("trashbag"),FVector(2470,Yb-80,0),20,1,Worn());Model(TEXT("trashbag"),FVector(2420,Yb-130,0),120,.9f,Worn());}
  Skeleton(FVector(-1980,SEdge+190,.6f),70);Skeleton(FVector(2160,SEdge+420,.6f),200);Shroud(FVector(1120,Yb-150,0),92);Shroud(FVector(-1540,Yb-130,0),80);Stain(GDrag,FVector(620,SEdge+240,.4f),120,320,70,Gore);Noise(FAtmosphere::Flies,FVector(1120,Yb-150,30));
  for(float X:{-2300.f,-1300.f,-500.f,500.f,1300.f,2300.f})Check(FVector(X,SEdge+260,0));Check(FVector(0,Yb-90,0));Cache(FVector(-2440,Yb-90,0),0,1);Cache(FVector(2300,Yb-70,0),2,1);
 }

 // ---- the way down ----------------------------------------------------------------------------------
 // Two flights and a landing, climbing +X from a foot at P, where the platform is behind -X. Rise: all of it. Wide: between the walls.
 // Everything beneath is solid. The first flight has a sloping vault over it; from Open_ on it lies open to the floor above, which needs a hole
 // from Open_ to Len(), Wide across (WellRect), with something to lean on round it.
 struct FDown {float Rise=770,Wide=620,Rest=300;float Half() const{return Rise*.5f;}float Run() const{return Half()*1.27f;}float Open_() const{return Run()+90;}float Len() const{return Run()*2+Rest;}FTownRect WellRect() const{return Span(Open_(),-Wide*.5f,Len()-4,Wide*.5f);}};
 void Descent(const FStopLook& L,FVector P,float Yaw,const FDown& D){
  FTurn T(*this,P,Yaw);const float H=D.Half(),Run=D.Run(),W=D.Wide,X2=Run+D.Rest,Len=D.Len(),Xo=D.Open_(),Low=SArch-26,Hi=D.Rise-92;const FColor St=L.Kind==1?FColor(118,96,70):L.Kind==2?FColor(128,128,122):FColor(158,150,132);const int Sm=L.Kind==1?TWood:TConcrete;
  // Colliders: ramps, landing, blocks beneath, side walls up to just under the floor above, the lid over the first flight.
  Flight(FVector::ZeroVector,0,H,W,Sm,St,0,false);Deck(FVector(Run+D.Rest*.5f-4,0,H*.5f),FVector(D.Rest+4,W,H));Flight(FVector(X2,0,H),0,H,W,Sm,St,0,false);Solid(FVector(X2+Run*.5f,0,H*.5f-12),FVector(Run,W,H-24),0,TEXT("Stone"));
  for(int f=0;f<2;f++)for(int k=1;k<12;k++){const float Z=H*k/12-24;if(Z>8)Solid(FVector(f*X2+Run*(k+.5f)/12-2,0,f*H+Z*.5f),FVector(Run/12,W-4,Z),0,TEXT("Stone"));}
  for(int s:{-1,1})Solid(FVector((Len-44)*.5f,s*(W*.5f+20),(D.Rise-6)*.5f),FVector(Len+44,40,D.Rise-6),0,TEXT("Stone"));Solid(FVector(Len+18,0,(D.Rise-6)*.5f),FVector(40,W+80,D.Rise-6),0,TEXT("Stone"));
  {const FVector A(-46,0,Low+44),B(Xo,0,Hi+44);Hull((A+B)*.5+FVector(0,0,12),FVector((B-A).Size()+10,W+40,24),FRotator(FMath::RadiansToDegrees(FMath::Atan2(B.Z-A.Z,B.X-A.X)),0,0),TEXT("Stone"),false);}
  FOwn Own(*this,FVector(9,0,0));const auto Foot=[&](double X){return X<=0?0.:X<Run?H*X/Run:X<X2?double(H):FMath::Min(double(D.Rise),H+H*(X-X2)/Run);};const auto Lid_=[&](double X){return X>=Xo?double(D.Rise):FMath::Lerp(double(Low),double(Hi),(X+44)/(Xo+44));};
  // Walls that follow the steps: dark foot, tile, a stripe at shoulder height.
  TArray<double> Xs;for(double X=-44;X<Len-1;X+=60)Xs.Add(X);for(double K:{0.,double(Run),double(X2),double(Xo),double(Len)})Xs.AddUnique(K);Xs.Sort();
  for(int s:{-1,1}){const double Y=s*W*.5;const FVector To(0,-s,0);for(int i=0;i+1<Xs.Num();i++){const double A=Xs[i],B=Xs[i+1],Fa=Foot(A+.01),Fb=Foot(B-.01),La=Lid_(A+.01),Lb=Lid_(B-.01);
    const auto Zone=[&](double Lo,double Up,int M,FColor C,float Tile){const double Aa=FMath::Min(Fa+Lo,La),Ab=FMath::Min(Fa+Up,La),Ba=FMath::Min(Fb+Lo,Lb),Bb=FMath::Min(Fb+Up,Lb);if(Ab-Aa<.5&&Bb-Ba<.5)return;Facet(M,FVector(A,Y,Aa),FVector(B,Y,Ba),FVector(B,Y,Bb),FVector(A,Y,Ab),To,C,Tile);};
    if(L.Kind==0){const FColor C=Shade(SWhite,.93f,1.03f);Zone(-4,16,TConcrete,Mix(SDamp,.75f),200);Zone(16,72,TSubway,Mix(L.Stripe,.62f),120);Zone(72,190,TSubway,C,120);Zone(190,214,TSubway,L.Stripe,90);Zone(214,999,TSubway,Mix(C,.94f),120);}
    else if(L.Kind==1){Zone(-4,999,TRock,Shade(FColor(112,106,98),.88f,1.05f),260);}else{Zone(-4,90,TConcrete,FColor(92,92,88),260);Zone(90,999,TConcrete,Shade(FColor(142,144,140),.92f,1.03f),260);}}
   // A brass rail along each wall, on brackets.
   const auto Bar=[&](double A,double B){const FVector P0(A,Y-s*9,Foot(A)+92),P1(B,Y-s*9,Foot(B-.01)+92);Tube(L.Kind==1?TWood:TMetal,P0,P1,L.Kind==1?4.5f:3.2f,L.Kind==1?4.5f:3.2f,9,L.Kind==1?FColor(122,94,64):SBrass);const int N=FMath::Max(1,int((B-A)/130));for(int i=0;i<=N;i++){const FVector Q=FMath::Lerp(P0,P1,i/double(N));Tube(TMetal,Q-FVector(0,0,3),FVector(Q.X,Y,Q.Z-11),1.6f,1.6f,6,Mix(SBrass,.7f),false);}};Bar(4,Run);Bar(Run,X2);Bar(X2,Len-10);
   {FTurn Q(*this,FVector(0,Y,0),s<0?180:0);const double E=s<0?-1:1;for(int i=0;i<6;i++){const double X=(i+.5)*Len/6,Z=Foot(X)+R.FRandRange(100,170);if(R.FRand()<.75f)Grime(i%3==1?GMold:GStreak,E*X,Z,R.FRandRange(110,220),R.FRandRange(140,220),i%3==1?Mould:Mix(Streak,1.3f),1.6f);if(L.Kind==0&&R.FRand()<.6f)Bare(E*X+40,Z-30,R.RandRange(10,40));}}}
  {FTurn B(*this,FVector(Len-1.5f,0,0),0);} // the last riser meets the floor above
  // The lid: a low vault that climbs with the steps, on ribs.
  {const int N=10,M=L.Kind==1?TWood:L.Kind==2?TConcrete:TSubway;const double Bow=L.Kind==0?40:0;const auto Pt=[&](double X,int i,double In){const double U=-1+2.*i/N;return FVector(X,U*W*.5,Lid_(FMath::Min(X,Xo-.1))+Bow*FMath::Sqrt(FMath::Max(0.,1-U*U))-In);};const FColor C=L.Kind==1?FColor(100,78,56):L.Kind==2?FColor(118,118,112):Mix(SWhite,.86f);const int Seg=7;
   for(int k=0;k<Seg;k++){const double A=-44+(Xo+44)*k/Seg,B=-44+(Xo+44)*(k+1)/Seg;for(int i=0;i<N;i++)Facet(M,Pt(A,i,0),Pt(B,i,0),Pt(B,i+1,0),Pt(A,i+1,0),FVector(0,0,-1),Shade(C,.88f,1.04f),120);
    if(k)for(int i=0;i<N;i++){if(L.Kind==0){Facet(TSubway,Pt(A-14,i,7),Pt(A+14,i,7),Pt(A+14,i+1,7),Pt(A-14,i+1,7),FVector(0,0,-1),L.Stripe,90);for(int e:{-1,1})Facet(TSubway,Pt(A+e*14,i,7),Pt(A+e*14,i+1,7),Pt(A+e*14,i+1,0),Pt(A+e*14,i,0),FVector(e,0,0),SBuff,90);}else if(i==0)Box(M,FVector(A,0,Lid_(A)-10),FVector(20,W,20),Mix(C,.9f),160);}}
   // The edge of the floor above, over the landing.
   Facet(L.Kind==1?TWood:TConcrete,FVector(Xo,-W*.5,Hi-4),FVector(Xo,W*.5,Hi-4),FVector(Xo,W*.5,D.Rise),FVector(Xo,-W*.5,D.Rise),FVector(1,0,0),FColor(150,142,124),200);}
  // Worn brass on every step, and light enough to run by.
  if(L.Kind!=1){const int N=FMath::RoundToInt(H/18.5f);for(int f=0;f<2;f++)for(int i=0;i<N;i++)Box(TMetal,FVector(f*X2+Run/N*i-1,0,f*H+H/N*(i+1)-1.1f),FVector(4,W-14,2.8f),FColor(132,112,70),60);}
  Quad(L.Kind==0?TTile:TConcrete,FVector(Run-4,-W*.5,H+.4f),FVector(X2,-W*.5,H+.4f),FVector(X2,W*.5,H+.4f),FVector(Run-4,W*.5,H+.4f),L.Kind==0?FColor(150,142,124):Mix(St,.9f),170);if(L.Kind==0)for(float E:{12.f,D.Rest-28})Quad(TTile,FVector(Run+E,-W*.5+20,H+.8f),FVector(Run+E+16,-W*.5+20,H+.8f),FVector(Run+E+16,W*.5-20,H+.8f),FVector(Run+E,W*.5-20,H+.8f),Mix(L.Stripe,.8f),90);
  for(int s:{-1,1}){FTurn Q(*this,FVector(Run+D.Rest*.5f,s*W*.5f,H),s<0?180:0);Sconce(FVector(0,L.Kind==1?-6.f:0.f,206),s<0?1:2,STungsten,3000,820);FTurn S(*this,FVector((s<0?1:-1)*(D.Rest*.5f+Run*.55f),0,-H*.45f),0);Sconce(FVector(0,L.Kind==1?-6.f:0.f,206),s<0?2:1,STungsten,2800,780);}
  HangSign(FVector(Xo-14,0,Hi-32),90,TEXT("TRAINS"),TEXT("HARROW TRANSIT NIGHT LINE"),0,-2,true,24);
  for(int i=0;i<16;i++){const double X=R.FRandRange(10,Len-20);Drop(i%4==1?LRubble:i%4==2?LCans:LPaper,FVector(X,R.FRandRange(-W*.44f,W*.44f),Foot(X)+3));}Stain(GDrag,FVector(Run+120,-W*.2f,H+.8f),130,300,84,Gore);Stain(GPuddle,FVector(Run+160,W*.24f,H+.8f),260,190,30,FColor(18,20,18));Noise(FAtmosphere::Drip,FVector(Run+160,W*.24f,H+4));Skeleton(FVector(Run+70,W*.38f,H+1),20);
  Check(FVector(Run+D.Rest*.5f,0,H));
 }
 // Where the first step of the way down stands, in hall space, for a look: just inside the opening in the back wall. Turn it by 90.
 static FVector FootOf(const FStopLook& L){return FVector(0,SEdge+L.Depth+44,0);}
};
