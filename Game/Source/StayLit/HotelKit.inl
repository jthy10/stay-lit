// The Meridian, map 8: what its rooms are put together from. See Tools-local/HOTEL.md for the plan and the section.
// World space: the front faces -Y, x 0 y 0 lies in the lobby, floor 1 is z 0. Every door stands on the middle of a walking cell
// (x and y end in 25 or 75), because a doorway of 1 m leaves room for exactly one.
struct FHotelKit:FStorySets {
 static constexpr int Top=15,RoofLevel=16;
 static constexpr float HX=1976,HF=-676,HB=1076,CorS=80,CorN=320,PodB=2276; // inner faces: ends, front, back of the tower, the corridor, back of the podium
 static constexpr float ShaftIn=1600,StepY=500;                          // the stairs lie outside |x|=ShaftIn; their steps begin at StepY
 static float Hz(int Fl){static const float Z[]={0,0,640,1100,1430,1880,2280,2610,2940,3270,3600,3930,4260,4590,4920,5320,5740};return Z[Fl];}
 static float Up(int Fl){return Hz(Fl+1)-Hz(Fl);}
 // How a wall looks from one side: up to Dado the lower surface, a rail, then the upper one.
 struct FFace {int Hi=TPaper;FColor Ch=FColor(150,140,104);int Lo=TPanel;FColor Cl=FColor(112,84,62);float Dado=96;bool Moulded=true;};
 enum EWay{HOpen=20,HDoor,HDoorR,HShut,HFire,HHole,HWindow,HWeak,HFrame}; // HFrame: the casing of a fire door without leaves
 const FFace Hall_{TPaper,FColor(150,140,104),TPanel,FColor(112,84,62),96,true},Room_{TPaper,FColor(96,120,112),TFine,FColor(205,200,188),0,true},Bath_{TFine,FColor(205,200,188),TTile,FColor(196,200,190),150,false},
  Service_{TFine,FColor(168,170,158),TFine,FColor(92,112,104),110,false},Bare_{TConcrete,FColor(128,126,120),TConcrete,FColor(104,102,98),0,false},Stair_{TFine,FColor(176,174,162),TFine,FColor(84,98,96),120,false},
  Out_{TTerra,FColor(206,186,150),TTerra,FColor(206,186,150),0,false},Lobby_{TMarble,FColor(205,195,178),TMarble,FColor(96,84,74),110,true};
 const FFace Brick_{TCityBrick,FColor(150,112,94),TCityBrick,FColor(150,112,94),0,false};
 const FColor Walnut=FColor(112,84,62),Gilt=FColor(176,140,86),Ivory=FColor(205,200,188),Warm=FColor(255,196,128),Cold=FColor(196,220,226),Alarm=FColor(255,46,30);
 int Floor_=1,PaneStorey=-1; // PaneStorey: the storey glass belongs to while a wall outside is being built
 // Everything that belongs to one storey is drawn and hidden together, see HotelLive.
 struct FStorey {TGuardValue<int> S,N;FTurn T;FStorey(FHotelKit& In,int Fl):S(In.Storey,Fl),N(In.Floor_,Fl),T(In,FVector(0,0,Hz(Fl)),0){}};

 // One flat piece of wall on the plane y=Y; Dir -1 faces -Y, 1 faces +Y.
 void Paper(float X0,float X1,float Z0,float Z1,float Y,int Dir,const FFace& S){
  const auto Bit=[&](float A,float B,int M,FColor C){if(B-A<.5f)return;if(Dir<0)Quad(M,FVector(X0,Y,A),FVector(X1,Y,A),FVector(X1,Y,B),FVector(X0,Y,B),C,200);else Quad(M,FVector(X1,Y,A),FVector(X0,Y,A),FVector(X0,Y,B),FVector(X1,Y,B),C,200);};
  const float D=S.Dado;Bit(Z0,FMath::Min(Z1,D),S.Lo,S.Cl);Bit(FMath::Max(Z0,D),Z1,S.Hi,S.Ch);if(!S.Moulded||X1-X0<8)return;
  const float X=(X0+X1)*.5f,W=X1-X0;if(Z0<1)Box(TPanel,FVector(X,Y+Dir*1.5f,7),FVector(W,3,14),Mix(Walnut,.8f),160,FRotator::ZeroRotator,16|(Dir<0?8:4));
  if(D>20&&Z0<D&&Z1>D)Box(TPanel,FVector(X,Y+Dir*2,D),FVector(W,4,7),Walnut,160,FRotator::ZeroRotator,Dir<0?8:4);
 }
 // A wall from A to B along X or Y, Thick deep. Near is the side on the right of the way from A to B (-Y when it runs towards +X, +X when it
 // runs towards +Y), Far the other. Gap.X counts from A.
 void Wall(FVector A,FVector B,float H,TArray<FGap> Gaps,const FFace& Near,const FFace& Far,float Thick=12,const TCHAR* Sound=TEXT("Stone")){
  const float L=FVector::Dist2D(A,B);if(L<4)return;FTurn T(*this,A,(B-A).Rotation().Yaw);const float E=Thick*.5f;Gaps.Sort([](const FGap& P,const FGap& Q){return P.X<Q.X;});
  const auto Piece=[&](float X0,float X1,float Z0,float Z1){if(X1-X0<1||Z1-Z0<1)return;for(float X=X0;X<X1-.5f;X+=1200){const float U=FMath::Min(X+1200,X1);Paper(X,U,Z0,Z1,-E,-1,Near);Paper(X,U,Z0,Z1,E,1,Far);}Solid(FVector((X0+X1)*.5f,0,(Z0+Z1)*.5f),FVector(X1-X0,Thick,Z1-Z0),0,Sound);};
  float From=0;for(const auto& G:Gaps){const float X0=G.X-G.W*.5f,X1=G.X+G.W*.5f,Z1=FMath::Min(G.Z1,H);Piece(From,X0,0,H);Piece(X0,X1,0,G.Z0);Piece(X0,X1,Z1,H);Way(G,Thick,Near,Far,H);From=X1;}
  Piece(From,L,0,H);
 }
 // What stands in an opening: casing, leaves, glass. Doors open towards +Y (the Far side); HDoor has its hinge at the low end, HDoorR at the high one.
 void Way(const FGap& G,float Thick,const FFace& Near,const FFace& Far,float H){
  const float X=G.X,W=G.W,Z0=G.Z0,Z1=FMath::Min(G.Z1,H),Hh=Z1-Z0,Zm=(Z0+Z1)*.5f,Deep=Thick+7;const bool Glass=G.Kind==HWindow;const int M=Glass||G.Kind==HFire||G.Kind==HFrame?TMetal:TPanel;const FColor C=Glass?FColor(74,62,44):G.Kind==HFire||G.Kind==HFrame?FColor(120,40,34):Mix(Walnut,.85f);const int Look=Near.Dado>100?1:0;
  if(G.Kind!=HHole&&G.Kind!=HWeak){
   for(int e:{-1,1})Box(M,FVector(X+e*(W*.5f-1),0,Zm),FVector(8,Deep,Hh),C,160);Box(M,FVector(X,0,Z1-1),FVector(W,Deep,8),C,160);if(Z0>5)Box(M,FVector(X,0,Z0+1),FVector(W,Deep+6,8),C,160);else Box(TBrass,FVector(X,0,.6f),FVector(W-8,Thick,1.6f),Gilt,100,FRotator::ZeroRotator,16);
  }
  switch(G.Kind){
   case HShut:Leaf(FVector(X-W*.5f+4,0,0),0,W-8,Hh-6,Look);Solid(FVector(X,0,Zm),FVector(W,8,Hh),0,TEXT("Wood"));break;
   case HDoor:case HDoorR:{const float Swung=96+R.FRandRange(-2,4);const bool Right=G.Kind==HDoorR;Leaf(FVector(X+(Right?1:-1)*(W*.5f-4),Thick*.5f-2,0),Right?180-Swung:Swung,W-10,Hh-6,Look);break;}
   case HFire:for(int e:{-1,1})Leaf(FVector(X+e*(W*.5f-4),Thick*.5f+2,0),e<0?174:6,W*.5f-6,Hh-6,2);break; // folded back flat against the wall
   case HWindow:{for(int e:{-1,1})Box(M,FVector(X+e*W*.17f,0,Zm),FVector(5,7,Hh),C,160);Box(M,FVector(X,0,Z0+Hh*.68f),FVector(W,7,5),C,160);
    {TGuardValue<int> Glass_(Storey,PaneStorey>=0?PaneStorey:Storey);Quad(TPane,FVector(X-W*.5f,0,Z0),FVector(X+W*.5f,0,Z0),FVector(X+W*.5f,0,Z1),FVector(X-W*.5f,0,Z1),FColor(40,50,50));}TGuardValue<bool> T(Seethrough,true);Solid(FVector(X,0,Zm),FVector(W,8,Hh),0,TEXT("Glass"));break;}
   case HHole:Ragged(X,W,Z0,Z1,Thick);break;
   case HWeak:WeakWall(FVector(X,0,Z0),0,W,Hh,Near.Hi,Far.Hi,Near.Ch,Far.Ch);break;
  }
 }
 // A door leaf hinged at P, turned by Swung, closed along +X. Kind: 0 a room door, 1 a painted service door, 2 a fire door with wired glass.
 void Leaf(FVector P,float Swung,float W,float H,int Kind,bool Hard=true){
  FTurn T(*this,P,Swung);const FColor C=Kind==2?FColor(128,44,36):Kind==1?FColor(120,126,116):Walnut;const int M=Kind==0?TPanel:TMetal;Box(M,FVector(W*.5f,0,H*.5f),FVector(W,5,H),C,160);
  if(Kind==2){for(int s:{-1,1})Paper(W*.5f-13,W*.5f+13,H*.56f,H*.86f,s*2.8f,s,FFace{TGlass,FColor(50,58,56),TGlass,FColor(50,58,56),0,false});Box(TSteelB,FVector(W*.5f,-6,H*.49f),FVector(W*.8f,5,6),FColor(190,190,188),100);}
  else for(float Z:{.27f,.70f})for(int s:{-1,1})Box(M,FVector(W*.5f,s*3,H*Z),FVector(W*.68f,1.6f,H*.32f),Mix(C,.86f),160);
  for(int s:{-1,1})Box(TBrass,FVector(W-9,s*6,H*.48f),FVector(12,4,3),Gilt,60);
  if(Hard&&FMath::Abs(Swung)>1)Solid(FVector(W*.5f,0,H*.5f),FVector(W,5,H),0,TEXT("Wood")); // a door that stands open is something to hide behind
 }
 // The torn edge of a hole knocked through lath and plaster.
 void Ragged(float X,float W,float Z0,float Z1,float Thick){
  if(Blind)return;FOwn Own(*this,FVector(X,0,Z0));TGuardValue<int> G(Band,1);
  for(int e:{-1,1})for(float Z=Z0;Z<Z1-2;Z+=17){const float P=R.FRandRange(2,16);Box(TFine,FVector(X+e*(W*.5f-P*.5f),0,Z+8),FVector(P+1,Thick,17),Ivory,120);if(R.FRand()<.6f)Box(TWood,FVector(X+e*(W*.5f-P*.5f-6),R.FRandRange(-2,2),Z+8),FVector(P+R.FRandRange(6,26),1.4f,4),Shade(FColor(150,124,92)),90,FRotator(R.FRandRange(-8,8),0,0));}
  for(float U=-W*.5f;U<W*.5f-2;U+=17){const float P=R.FRandRange(2,18);Box(TFine,FVector(X+U+8,0,Z1-P*.5f),FVector(17,Thick,P+1),Ivory,120);}
  for(int i=0;i<4;i++)Drop(LRubble,FVector(X+R.FRandRange(-.5f,.5f)*W,R.FRandRange(-70,70),.5f),.8f);Stain(GDirt,FVector(X,0,.4f),W*1.4f,190,0,FColor(150,146,136));
 }
 // What people stand on. Its surface is drawn by Lay. The edges of holes face into them.
 void Plate(FTownRect A,const TArray<FTownRect>& Holes,float Thick=20,const TCHAR* Sound=TEXT("Stone")){
  for(const auto& P:Minus({A},Holes)){const FVector C((P.X0+P.X1)*.5,(P.Y0+P.Y1)*.5,-Thick*.5),S(P.W(),P.D(),Thick);Deck(C,S,Sound);}
  for(const auto& H:Holes){const FVector P[4]={{H.X0,H.Y0,0},{H.X1,H.Y0,0},{H.X1,H.Y1,0},{H.X0,H.Y1,0}};for(int i=0;i<4;i++){if((i==0&&FMath::Abs(H.Y0-HF)<.5)||(i==1&&FMath::Abs(H.X1-HX)<.5)||(i==2&&FMath::Abs(H.Y1-HB)<.5)||(i==3&&FMath::Abs(H.X0+HX)<.5))continue; // that side is the outside wall itself, and two faces in one plane flicker
   const FVector& U=P[i],&V=P[(i+1)%4];const FVector D(0,0,Thick+16);Quad(TConcrete,V-D,U-D,U,V,FColor(120,116,108),200);}}
 }
 void Lay(FTownRect A,const TArray<FTownRect>& Holes,int M,FColor C,float Z=0){for(const auto& P:Minus({A},Holes))for(double X=P.X0;X<P.X1-.5;X+=1000){const double U=FMath::Min(X+1000,P.X1);Quad(M,FVector(X,P.Y0,Z),FVector(U,P.Y0,Z),FVector(U,P.Y1,Z),FVector(X,P.Y1,Z),C,200);}}
 void Ceiling(FTownRect A,float H,const TArray<FTownRect>& Holes,int M,FColor C,bool Hard=true){
  for(const auto& P:Minus({A},Holes)){for(double X=P.X0;X<P.X1-.5;X+=1000){const double U=FMath::Min(X+1000,P.X1);Quad(M,FVector(U,P.Y0,H),FVector(X,P.Y0,H),FVector(X,P.Y1,H),FVector(U,P.Y1,H),C,200);}
   if(Hard)Solid(FVector((P.X0+P.X1)*.5,(P.Y0+P.Y1)*.5,H+2),FVector(P.W(),P.D(),4),0,TEXT("Stone"));}
 }
 // Fallen ceiling, furniture and masonry that shuts a way for good.
 void Shut(FTownRect A,float H,int M=TConcrete,FColor C=FColor(130,124,114),float Low=0){ // Low: where the collider begins, so that whoever walks beneath keeps their headroom
  const FVector P((A.X0+A.X1)*.5,(A.Y0+A.Y1)*.5,0);Solid(P+FVector(0,0,(H+Low)*.5f),FVector(A.W(),A.D(),H-Low),0,TEXT("Stone"));if(Blind)return;FOwn Own(*this,P);TGuardValue<int> G(Band,1);
  const int Nx=FMath::Clamp(int(A.W()/22),6,40),Ny=FMath::Clamp(int(A.D()/22),6,40);const float Seed=R.FRandRange(0,900);
  Drape(M,Nx,Ny,[&](int i,int j){const double U=1-double(i)/Nx,V=double(j)/Ny,Side=FMath::Min(1.,FMath::Min(U,1-U)*A.W()/70);return FVector(A.X0-24+(A.W()+48)*U,A.Y0+A.D()*V,FMath::Max(0.,H*(.62+.34*Rough(U*A.W()+Seed,V*A.D(),70))*FMath::Sqrt(Side)));},C,200);
  for(int i=0;i<int(A.W()*A.D()/5200)+6;i++){const float W=R.FRandRange(30,130);Box(i%3==0?TWood:i%3==1?TFine:M,FVector(R.FRandRange(A.X0,A.X1),R.FRandRange(A.Y0+20,A.Y1-20),R.FRandRange(.25f,.8f)*H),FVector(W,R.FRandRange(12,60),R.FRandRange(4,14)),i%3==0?Shade(FColor(120,98,72)):Shade(C),160,FRotator(R.FRandRange(-40,40),R.FRandRange(0,360),R.FRandRange(-30,30)));}
  for(int i=0;i<5;i++){const FVector Q(R.FRandRange(A.X0,A.X1),R.FRandRange(A.Y0+20,A.Y1-20),H*.7f);Tube(TRust,Q,Q+FVector(R.FRandRange(-70,70),R.FRandRange(-60,60),R.FRandRange(10,80)),1.3f,1.3f,5,Rusty,false);}
 }
 // Plaster moulding where wall and ceiling meet, and a wooden rail below it to hang pictures from. A to B along the wall's face, the room on the right.
 void Cornice_(FVector A,FVector B,float Z,float Rail=0,float K=1,FColor C=FColor(205,200,188)){
  if(Blind)return;const float L=FVector::Dist2D(A,B);FTurn T(*this,FVector(A.X,A.Y,0),(B-A).Rotation().Yaw);Box(TFine,FVector(L*.5f,-8*K,Z-4*K),FVector(L,16*K,8*K),C,200);Box(TFine,FVector(L*.5f,-5*K,Z-12*K),FVector(L,10*K,8*K),Mix(C,.96f),200);Box(TFine,FVector(L*.5f,-2.5f*K,Z-21*K),FVector(L,5*K,10*K),C,200);
  if(Rail>0)Box(TPanel,FVector(L*.5f,-1.8f,Rail),FVector(L,3.6f,5),Walnut,160);
 }
 // A wall lamp that burns: the shade is the model's own, the light on the wall round it comes from here. Seen from close by only.
 void Sconce_(FVector P,float Yaw,bool On,FColor T=FColor::White,float Power=420){
  Model(TEXT("h_sconce"),P,Yaw,1,On?T:FColor(int(T.R*.42f),int(T.G*.40f),int(T.B*.36f)));if(!On)return;
  const FVector Way=FRotator(0,Yaw,0).RotateVector(FVector(0,1,0));if(auto L=Light(P+Way*26+FVector(0,0,24),Warm,330,Power,.15f)){L->MaxDrawDistance=2600;L->MarkRenderStateDirty();}
 }
 // A sign over the way to the stairs, on its own battery.
 void Exit_(FVector P,float Yaw,float Power=520){
  if(Blind)return;FTurn T(*this,P,Yaw);for(int e:{-1,1})Tube(TMetal,FVector(e*16,0,9),FVector(e*16,0,30),.6f,.6f,6,FColor(120,120,116),false);Box(TMetal,FVector::ZeroVector,FVector(46,7,18),FColor(168,166,158),160);
  for(int e:{0,1}){FTurn S(*this,FVector::ZeroVector,e*180);Box(TGlow,FVector(0,-3.6f,0),FVector(42,.6f,14),FColor(96,8,5),160);Words(FVector(0,-4.4f,0),TEXT("EXIT"),13,FColor(255,214,200),0,SLit);}
  if(auto L=Light(FVector(0,0,-16),Alarm,420,Power,.3f)){L->MaxDrawDistance=3600;L->MarkRenderStateDirty();}
 }
 // Water on a floor: some shallow pools that run into each other, not one black hole.
 void Wet_(FVector P,float W,float D,float Yaw=0,FColor C=FColor(50,53,54)){FTurn T(*this,P,Yaw);for(int i=0;i<4;i++){const float K=i?R.FRandRange(.34f,.6f):.7f;Stain(GPuddle,FVector(i?R.FRandRange(-.34f,.34f)*W:0,i?R.FRandRange(-.32f,.32f)*D:0,0),W*K,D*K,R.FRandRange(0,360),Shade(C,.85f,1.15f));}}
 // A ceiling fitting, on or dead. Flick as in Light().
 void Fitting_(FVector P,bool On,FColor C,float Radius=620,float Power=2600,int Flick=0,bool Strip=false){
  if(Strip){Box(TMetal,P-FVector(0,0,3),FVector(124,22,7),FColor(170,170,162),160);Box(On?TGlow:TGlass,P-FVector(0,0,8),FVector(114,14,3),On?Mix(C,.75f):FColor(60,64,62),160);}
  else{Tube(TBrass,P-FVector(0,0,4),P,19,17,28,Gilt);const int Bowl=On?TGlow:TFine;const FColor Milk=On?Mix(C,.8f):FColor(196,190,172);Tube(Bowl,P-FVector(0,0,9),P-FVector(0,0,4),16.5f,18,28,Milk);Tube(Bowl,P-FVector(0,0,14),P-FVector(0,0,9),10,16.5f,28,Milk);Tube(TBrass,P-FVector(0,0,16),P-FVector(0,0,14),2,2.6f,12,Gilt);} // a bowl of milk glass, white even when it is dead
  if(On)Light(P-FVector(0,0,54),C,Radius,Power*1.25f,.3f,Flick)->ComponentTags.AddUnique(TEXT("Grazing")); // well below the bowl: nearer to it the ceiling takes the light and the floor stays black
 }
 // What a lamp hangs on where the ceiling is higher than the lamp.
 void Rods_(FVector P,float Ceil,bool Strip=true){if(Blind)return;for(int e:{-1,1}){if(!Strip&&e>0)break;const FVector Q=P+FVector(Strip?e*46:0,0,0);Tube(TMetal,Q-FVector(0,0,2),FVector(Q.X,Q.Y,Ceil),.9f,.9f,6,FColor(96,96,92),false);Tube(TMetal,FVector(Q.X,Q.Y,Ceil-2),FVector(Q.X,Q.Y,Ceil),4,4,12,FColor(120,120,114));}}
 // ---- the fire stairs --------------------------------------------------------------------------------
 // Side -1 is stair A in the west, 1 is B in the east. Two flights to a storey: up along the outer wall, back along the inner one.
 static float FlightX(int Side,bool Second){return Side*(Second?1691.f:1891.f);}
 void StairWell(int Side,int Fl,bool Closed=false){ // landing, wall and light on storey Fl, in its own space. The flights are in Flights()
  const float H=Fl<=Top?Up(Fl):300.f,In=Side*ShaftIn,Out=Side*HX;const FTownRect Land=Span(In,CorN,Out,Closed?HB:StepY);Plate(Land,{});Lay(Land,{},TLino,FColor(150,146,128));
  Wall(FVector(In,CorN,0),FVector(In,HB,0),H,{},Side<0?(Fl>Top?Brick_:Room_):Stair_,Side<0?Stair_:Fl>Top?Brick_:Room_);
  if(Fl<=Top)Words(FVector(In-Side*-6.5f,410,190),FString::FromInt(Fl),60,FColor(150,40,30),Side<0?-90:90);
  Fitting_(FVector(Side*1790,410,H-20),Fl%3!=0,Fl==7?Alarm:Cold,560,1900,Fl%2?2:0,true);
 }
 void Flights(int Side,int Fl){
  const float H=Up(Fl)*.5f,Run=RunOf(H),X1=FlightX(Side,false),X2=FlightX(Side,true),Yt=StepY+Run;const FColor C(134,130,122);
  Flight(FVector(X1,StepY,0),90,H,170,TConcrete,C,Side<0?1:2,false);Flight(FVector(X2,Yt,H),-90,H,170,TConcrete,C,Side<0?1:2,false);
  const FTownRect Mid=Span(Side*ShaftIn,Yt,Side*HX,HB);FTurn T(*this,FVector(0,0,H),0);Plate(Mid,{});Lay(Mid,{},TLino,FColor(150,146,128),.2f);Ceiling(Mid,-20,{},TConcrete,Mix(C,.8f),false);
  Quad(TConcrete,FVector(Mid.X0,Mid.Y0,-20),FVector(Mid.X1,Mid.Y0,-20),FVector(Mid.X1,Mid.Y0,0),FVector(Mid.X0,Mid.Y0,0),C,200);Fitting_(FVector(Side*1790,HB-60,230),Fl%4!=1,Cold,520,1500,Fl%3==1?3:0,true);
 }
 // Nobody gets past here: the first flight from storey Fl and the top of the second are full of rubble and furniture.
 void StairShut(int Side,int Fl){
  const float Run=RunOf(Up(Fl)*.5f),X1=FlightX(Side,false),X2=FlightX(Side,true);Shut(Span(X1-84,StepY+6,X1+84,StepY+Run),235,TConcrete,FColor(130,124,114),45);FTurn T(*this,FVector(0,0,Up(Fl)),0);Shut(Span(X2-84,StepY+4,X2+84,StepY+96),190);
 }
 // ---- the lifts ------------------------------------------------------------------------------------
 // Three doors on the back wall of the lift lobby. Kind: 0 shut, 1 open on the empty shaft, 2 a car stuck here. The infected come out of 1 and 2.
 static float LiftX(int i){return -225+i*250.f;}
 void Lifts(int Fl,int A,int B,int C){
  const int Kind[3]={A,B,C};const float H=Up(Fl)-20,Y=566,Back=700;TArray<FGap> Gaps;for(int i=0;i<3;i++)Gaps.Add({LiftX(i)+400,112,0,214,HOpen});Wall(FVector(-400,560,0),FVector(400,560,0),H,Gaps,Fl<3?Lobby_:Hall_,Bare_);
  for(int i=0;i<3;i++){const float X=LiftX(i);
   if(!Kind[i]){for(int e:{-1,1})Box(TSteelB,FVector(X+e*26,562,105),FVector(51,4,210),FColor(176,150,104),160);Solid(FVector(X,562,107),FVector(112,8,214),0,TEXT("Metal"));Box(TFine,FVector(X,559.4f,152),FVector(36,.8f,20),FColor(222,216,196),100);Words(FVector(X,558.6f,152),TEXT("OUT OF ORDER"),4.8f,FColor(120,26,22));continue;} // no lift in this house runs any more: the way up is on foot
   const bool Car=Kind[i]==2;const float Ym=(Y+Back)*.5f,Dp=Back-Y;Deck(FVector(X,Ym,-10),FVector(190,Dp,20),TEXT("Metal"));Box(TSteelB,FVector(X,Ym,-2.3f),FVector(190,Dp,4.6f),FColor(120,118,112),160);
   for(int e:{-1,1})Solid(FVector(X+e*98,Ym,120),FVector(8,Dp,240),0,TEXT("Metal"));Solid(FVector(X,Back+4,120),FVector(200,8,240),0,TEXT("Metal"));Solid(FVector(X,Ym,238),FVector(200,Dp,6),0,TEXT("Metal"));
   const int M=Car?TPanel:TConcrete;const FColor Cw=Car?Walnut:FColor(56,55,52);for(int e:{-1,1})Box(M,FVector(X+e*96,Ym,118),FVector(6,Dp,236),Cw,160);Box(M,FVector(X,Back,118),FVector(196,6,236),Cw,160);Box(M,FVector(X,Ym,237),FVector(196,Dp,6),Mix(Cw,.7f),160);
   if(Car){Box(TBrass,FVector(X,Back-8,96),FVector(170,4,5),Gilt,90);Light(FVector(X,Y+60,205),Warm,420,1300,.3f,3);Box(TGlow,FVector(X,Y+60,232),FVector(80,30,4),Mix(Warm,.6f),100);}else for(int e:{-1,1})Tube(TMetal,FVector(X+e*22,Y+90,0),FVector(X+e*22,Y+90,236),1.4f,1.4f,6,FColor(52,48,42),false);
   Entry(FVector(X,Y+59,0));for(int e:{-1,1})Box(TSteelB,FVector(X+e*(Car?70:62),563,105),FVector(28,4,210),FColor(176,150,104),160);}
 }
};
