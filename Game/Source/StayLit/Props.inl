 // ---- props: real models, instanced ---------------------------------------------
 // Included inside FMapBuilder. Models come from Pipeline/Props; PropTable.inl holds their sizes
 // so the server can place the same colliders without ever loading a mesh. Every model stands
 // with the middle of its base at the origin. Furniture faces +Y, vehicles face +X.
 struct FPropSet {TArray<FTransform> At;TArray<FLinearColor> Tint;};
 TMap<FString,FPropSet> Props;
 float SnowOn=0,SootOn=0,WetOn=0,Grubby=.35f,Rusted=.5f; // what the weather does to anything left outside
 static FVector PropSize(const TCHAR* Name){auto S=PropSizes().Find(Name);if(!S)S=HotelSizes().Find(Name);checkf(S,TEXT("No such prop %s"),Name);return *S;}
 // Decoration draws its own numbers from where it stands, so changing it never moves the map.
 struct FOwn {
  FMapBuilder& B;FRandomStream Old;
  FOwn(FMapBuilder& In,FVector P):B(In),Old(In.R){const FVector Q=B.At(P);B.R.Initialize(FMath::RoundToInt32(Q.X)*73856093^FMath::RoundToInt32(Q.Y)*19349663^FMath::RoundToInt32(Q.Z)*83492791);}
  ~FOwn(){B.R=Old;}
 };
 void Model(const TCHAR* Name,FVector P,float Yaw=0,float Scale=1,FColor T=FColor::White,FRotator Lean=FRotator::ZeroRotator){
  if(Blind||Baking()||Far(F.TransformPosition(P)))return;check(!Into);
  auto& S=Props.FindOrAdd(Storey?FString::Printf(TEXT("%s#%d"),Name,Storey):FString(Name));S.At.Add(FTransform((FRotator(0,Yaw,0).Quaternion()*Lean.Quaternion()),P,FVector(Scale))*F);S.Tint.Add(FLinearColor(T));
 }
 // The hose cabinet with its door as a part of its own, left ajar, which swings when it is shot.
 void HoseBox(FVector P,float Yaw,FColor C){Model(TEXT("fire_hose"),P,Yaw,1,C);FTurn T(*this,P,Yaw);Model(TEXT("fire_hose_door"),FVector(-37,10.5f,0),0,1,C);}
 // A model with a collider of its own size. Tight < 1 leaves out handles and feet.
 void Prop(const TCHAR* Name,FVector P,float Yaw=0,float Scale=1,FColor T=FColor::White,const TCHAR* Surface=TEXT("Metal"),float Tight=.94f){
  const FVector S=PropSize(Name)*Scale;Model(Name,P,Yaw,Scale,T);Solid(P+FVector(0,0,S.Z*.5),FVector(FMath::Max(12.,S.X*Tight),FMath::Max(12.,S.Y*Tight),S.Z),Yaw,Surface);
 }
 // A chain hoist hanging from a gantry of its own. Only the machine and the feet are solid: the way beneath is open.
 void Hoist(FVector P,float Yaw,FColor T){
  Model(TEXT("crane"),P,Yaw,1,T);FTurn G(*this,P,Yaw);Solid(FVector(0,0,352),FVector(420,96,186),0,TEXT("Metal"));const FColor C(150,112,48),Dim=Mix(C,.7f);
  Box(TRust,FVector(0,0,452),FVector(760,7,44),C,160);for(float Z:{430.f,474.f})Box(TRust,FVector(0,0,Z),FVector(760,28,5),C,160);
  for(int e:{-1,1}){for(int s:{-1,1}){Tube(TRust,FVector(e*345,s*150,0),FVector(e*345,s*16,470),9,8,12,C);Box(TConcrete,FVector(e*345,s*150,5),FVector(52,46,10),FColor(116,112,104),120);Box(TRust,FVector(e*345,s*150,11),FVector(34,30,3),Dim,120);Solid(FVector(e*345,s*138,95),FVector(26,38,190),0,TEXT("Metal"));Tube(TRust,FVector(e*345,s*12,330),FVector(e*250,s*2,432),4,4,8,Dim);}
   Tube(TRust,FVector(e*345,-82,240),FVector(e*345,82,240),5,5,8,Dim);Box(TRust,FVector(e*345,0,462),FVector(26,56,40),Dim,120);Box(TRust,FVector(e*382,0,456),FVector(5,34,54),Dim,120);}
 }
 // The largest that fits a space, never far from its true size.
 static float Fit(const TCHAR* Name,FVector Room,float Low=.8f,float High=1.25f){const FVector S=PropSize(Name);return FMath::Clamp(float(FMath::Min3(Room.X/S.X,Room.Y/S.Y,Room.Z/S.Z)),Low,High);}
 FColor Worn(float Low=.72f){return Shade(FColor(235,232,226),Low,1.06f);}
 template<int N> const TCHAR* Any(const TCHAR* const (&Of)[N]){return Of[R.RandRange(0,N-1)];}

 // Cloth, sacks and stuffing: a box with every edge rounded over. C is the middle of the base.
 void Soft(int M,FVector C,FVector S,FColor T,FRotator Q=FRotator::ZeroRotator,float Round=.42f,float Lump=.05f){
  if(Blind)return;FOwn Own(*this,C);FTurn Move(*this,C,0);const FTransform Old=F;F=FTransform(Q)*F;const float Seed=R.FRandRange(0,900);
  auto Pow=[&](double V){return FMath::Sign(V)*FMath::Pow(FMath::Abs(V),double(Round));};
  Drape(M,16,8,[&](int i,int j){const double A=-(i%16)*2*PI/16,E=PI*(j/8.-.5),K=1+Lump*Rough(FMath::Cos(A)*60+Seed,FMath::Sin(A)*60+j*23,40);
   return FVector(S.X*.5*Pow(FMath::Cos(A))*Pow(FMath::Cos(E))*K,S.Y*.5*Pow(FMath::Sin(A))*Pow(FMath::Cos(E))*K,S.Z*.5*(1+Pow(FMath::Sin(E))*K));},T,150);
  F=Old;
 }
 // ---- signs: part of the board or wall they are on -----------------------------------
 enum ELetters{SPaint,SFresh,SLit};
 void Words(FVector P,const FString& Text,float Size,FColor C,float Yaw=0,int Look=SPaint){
  if(Blind||Baking()||Far(F.TransformPosition(P)))return;
  auto L=Part<UTextRenderComponent>(Root,F.TransformPosition(P));L->SetRelativeRotation(F.GetRotation()*FRotator(0,Yaw-90,0).Quaternion());
  if(auto M=LoadObject<UMaterialInterface>(nullptr,Look==SLit?TEXT("/Game/Night/Props/M_LetteringLit.M_LetteringLit"):TEXT("/Game/Night/Props/M_Lettering.M_Lettering"),nullptr,LOAD_NoWarn)){
   if(Look==SFresh){auto D=UMaterialInstanceDynamic::Create(M,Field);D->SetScalarParameterValue(TEXT("Age"),.18f);M=D;}L->SetTextMaterial(M);}
  L->SetHorizontalAlignment(EHTA_Center);L->SetVerticalAlignment(EVRTA_TextCenter);L->SetWorldSize(Size);L->SetTextRenderColor(C);L->SetText(FText::FromString(Text));L->SetCullDistance(5200);L->SetCastShadow(false);if(Storey)L->ComponentTags.Add(StoreyTag(Storey));
 }
 static float WordWidth(const FString& Text,float Size){return (Text.Len()+(Text.Contains(TEXT("ROCKLEDGE"))?1:0))*Size*.56f;} // its boards were baked one letter wider
 // A board on a wall (y=0, facing -Y): frame, bolts, painted letters and rust running from it.
 void Board(FVector P,const FString& Text,float Size,FColor Ink,FColor Back,int M=TWood,const FString& Under=FString(),int Look=SPaint){
  FTurn T(*this,P,0);const float W=FMath::Max(WordWidth(Text,Size),WordWidth(Under,Size*.55f))+Size*1.1f,H=Size*(Under.IsEmpty()?1.6f:2.3f);
  if(M==TWood){const int N=FMath::Max(1,int(H/22));for(int i=0;i<N;i++)Box(TWood,FVector(R.FRandRange(-2,2),-4,(i+.5f)*H/N-H*.5f),FVector(W+R.FRandRange(-3,3),4,H/N-1),Shade(Back,.85f),170);}
  else Box(M,FVector(0,-4,0),FVector(W,3,H),Back,200);
  const FColor Edge=Mix(Back,.55f);for(int e:{-1,1}){Box(M,FVector(0,-6,e*(H*.5f)),FVector(W+6,6,5),Edge,160);Box(M,FVector(e*(W*.5f),-6,0),FVector(5,6,H+5),Edge,160);}
  for(int a:{-1,1})for(int b:{-1,1})Tube(TMetal,FVector(a*(W*.5f-9),-6,b*(H*.5f-8)),FVector(a*(W*.5f-9),-8,b*(H*.5f-8)),2.4f,1.8f,6,FColor(90,80,70));
  const float Face=M==TWood?-6.5f:-5.9f;Words(FVector(0,Face,Under.IsEmpty()?0:Size*.42f),Text,Size,Ink,0,Look);if(!Under.IsEmpty())Words(FVector(0,Face,-Size*.66f),Under,Size*.55f,Mix(Ink,.85f),0,Look);
  Grime(GRust,R.FRandRange(-.4f,.4f)*W,-H*.5f-26,60,70,Rusty,.9f);if(R.FRand()<.6f)Grime(GStreak,R.FRandRange(-.3f,.3f)*W,0,W*.5f,H,Streak,7.2f);
 }
 // A signpost whose board points at something, lettered on both faces.
 void Pointer(FVector P,FVector Target,const FString& Text,FColor Ink=FColor(214,206,184),FColor Back=FColor(58,76,70),float High=226){
  const FVector A=At(P),Way=(Target-A).GetSafeNormal2D();const float Yaw=float(F.InverseTransformVectorNoScale(Way).Rotation().Yaw);FTurn T(*this,P,Yaw);
  const float S=22,W=FMath::Max(120.f,WordWidth(Text,S)+44);Tube(TRust,FVector::ZeroVector,FVector(0,0,High+26),4.5f,4,8,FColor(96,84,72));
  Box(TMetal,FVector(W*.5f-24,0,High),FVector(W,3,40),Back,180);for(int s:{-1,1}){const FVector U(W-24,s*1.5f,High+20),V(W-24,s*1.5f,High-20),N(W+12,s*1.5f,High);if(s<0)Quad(TMetal,V,N,U,U,Back,180);else Quad(TMetal,U,N,V,V,Back,180);Words(FVector(W*.5f-28,s*2.f,High),Text,S,Ink,s<0?0:180,SFresh);}
  Solid(FVector(0,0,High*.5f),FVector(12,12,High),0,TEXT("Metal"));Stain(GRust,FVector::ZeroVector,70,60,0,Rusty);
 }
 // ---- crates, drums and street furniture ------------------------------------------------
 void Crate(FVector P,float S,float Yaw,bool Hard=true){
  FOwn Own(*this,P);FTurn T(*this,P,Yaw);
  if(S>60){const float K=S/82.5f;for(int k=0;k<2;k++)for(int e:{-1,1})Model(TEXT("crate_a"),FVector(R.FRandRange(-2,2),e*20.8f*K,k*35.2f*K),R.FRandRange(-3,3)+(R.FRand()<.5f?180:0),K,Worn());
   if(R.FRand()<.4f)Model(R.FRand()<.5f?TEXT("crate_fish"):TEXT("carton"),FVector(0,0,70.5f*K),R.FRandRange(-40,40),.9f,Worn());}
  else{const float K=S/52;Model(TEXT("crate_army"),FVector(0,0,0),R.FRandRange(-6,6),K*.72f,Worn());Model(TEXT("crate_army"),FVector(0,0,30.3f*.72f*K),R.FRandRange(-12,12),K*.70f,Worn());}
  if(Hard)Solid(FVector(0,0,S*.44f),FVector(S,S,S*.88f),0,TEXT("Wood"));
 }
 void Barrel(FVector P,bool Hard=true){
  FOwn Own(*this,P);static const TCHAR* Kinds[]={TEXT("drum_blue"),TEXT("drum_blue"),TEXT("drum_blue"),TEXT("drum_plastic")};const TCHAR* Name=Any(Kinds);
  Model(Name,P,R.FRandRange(0,360),Fit(Name,FVector(58,58,90)),Worn(.6f));if(Hard)Solid(P+FVector(0,0,44),FVector(52,52,88),0,TEXT("Metal"));
 }
 void Bench(FVector P,float Yaw){FTurn T(*this,P,Yaw);FOwn Own(*this,FVector::ZeroVector);Model(TEXT("bench_red"),FVector(0,4,0),0,1.25f,Worn());Solid(FVector(0,4,30),FVector(144,60,60),0,TEXT("Wood"));}
 void Car(FVector P,float Yaw,bool Wreck){
  FTurn T(*this,P,Yaw);FOwn Own(*this,FVector::ZeroVector);
  static const FColor Coats[]={FColor(92,30,26),FColor(44,62,72),FColor(116,108,92),FColor(38,54,42),FColor(74,74,78),FColor(130,96,44),FColor(150,146,136),FColor(28,36,58)};static const TCHAR* Kinds[]={TEXT("car_sedan"),TEXT("car_wagon"),TEXT("car_pickup"),TEXT("car_sedan")};
  Model(Wreck?TEXT("car_wreck"):Any(Kinds),FVector::ZeroVector,0,1,Shade(Coats[R.RandRange(0,7)],.7f));
  Solid(FVector(0,0,48),FVector(464,190,96),0,TEXT("Metal"));Solid(FVector(-22,0,118),FVector(190,150,46),0,TEXT("Metal"));Stain(GPuddle,FVector(120,0,0),170,150,R.FRandRange(0,90),FColor(12,11,10));
 }
 void Lamp(FVector P,float Yaw,bool On,FColor C=FColor(255,158,82)){
  FTurn T(*this,P,Yaw);Model(TEXT("streetlamp"),FVector::ZeroVector,0,1.06f);Solid(FVector(0,0,200),FVector(24,24,400),0,TEXT("Metal"));
  if(On)Light(FVector(0,-40,352),C,1850,15500,.6f);
 }
 void Pallet(FVector P,float Yaw,int Count){
  FTurn T(*this,P,Yaw);for(int k=0;k<Count;k++){FTurn L(*this,FVector(R.FRandRange(-3,3),R.FRandRange(-3,3),k*14.5f),R.FRandRange(-4,4));const FColor C=Shade(FColor(146,126,98),.6f);
   for(int i=0;i<3;i++)Box(TWood,FVector(0,-42+i*42,5),FVector(118,9,9),Mix(C,.8f),130);for(int i=0;i<7;i++)if(R.FRand()>.06f)Box(TWood,FVector(-52+i*17.4f,0,11),FVector(12,94,2.4f),Shade(C),130);}
 }
 void Sacks(FVector P,float Yaw,int Rows){FTurn T(*this,P,Yaw);for(int k=0;k<Rows;k++)for(int e:{-1,1})Model(TEXT("cement"),FVector(k%2?e*2.f:e*24.f,k%2?e*24.f:0,k*16.5f),(k%2?90:0)+R.FRandRange(-7,7),1,Worn());}
 void Clutter(FVector P,float Yaw){
  FTurn T(*this,P,Yaw);const int Pick=R.RandRange(0,5);FOwn Own(*this,FVector::ZeroVector);
  switch(Pick){
   case 0:Skip(FVector::ZeroVector,0);break;
   case 1:Barrel(FVector(-34,0,0));Barrel(FVector(32,6,0));if(R.FRand()<.5f)Model(TEXT("jerrycan"),FVector(0,-46,0),R.FRandRange(-40,40),1,Worn());break;
   case 2:Crate(FVector(-46,0,0),78,8);Crate(FVector(40,4,0),62,-14);break;
   case 3:Pallet(FVector::ZeroVector,0,R.RandRange(3,5));if(R.FRand()<.5f)Sacks(FVector(0,0,58),0,2);Solid(FVector(0,0,36),FVector(120,90,72),0,TEXT("Wood"));break;
   case 4:for(int i=0;i<4;i++)Model(TEXT("trashbag"),FVector(-54+i*36,R.FRandRange(-12,12),0),R.FRandRange(0,360),R.FRandRange(.7f,1.05f));Model(TEXT("carton"),FVector(20,-44,0),R.FRandRange(0,90),1.2f,Worn());break;
   default:Prop(R.FRand()<.6f?TEXT("bin"):TEXT("bin_clean"),FVector::ZeroVector,R.FRandRange(-30,30),1,Worn());Model(TEXT("trashbag"),FVector(52,8,0),R.FRandRange(0,360),.8f);
  }
 }
 // A rubbish skip: sloped steel sides, ribs, lifting pins and a bent lid.
 void Skip(FVector P,float Yaw){
  FTurn T(*this,P,Yaw);const FColor C=Shade(FColor(46,74,62),.7f);
  for(int s:{-1,1}){Box(TRust,FVector(0,s*44,66),FVector(178,4,100),C,170,FRotator(0,0,s*4));Box(TRust,FVector(s*88,0,66),FVector(4,88,100),C,170,FRotator(s*-3,0,0));Box(TRust,FVector(0,s*49,117),FVector(188,8,7),Mix(C,.8f),170);Box(TRust,FVector(s*92,0,117),FVector(8,98,7),Mix(C,.8f),170);
   for(int i=0;i<5;i++)Box(TRust,FVector(-76+i*38,s*49,64),FVector(7,6,98),Mix(C,.85f),170,FRotator(0,0,s*4));Tube(TRust,FVector(s*92,-20,88),FVector(s*106,-20,88),6,6,10,Rusty);for(int e:{-1,1})Tube(TDark,FVector(s*70-5,e*34,7),FVector(s*70+5,e*34,7),8,8,10,FColor(18,18,18));}
  Box(TRust,FVector(0,0,14),FVector(176,86,5),Mix(C,.5f),170);Box(TRust,FVector(-44,26,128),FVector(90,58,3),Mix(C,1.1f),170,FRotator(0,0,-22));
  for(int i=0;i<4;i++)Model(TEXT("trashbag"),FVector(-58+i*38,R.FRandRange(-10,14),58+R.FRandRange(0,14)),R.FRandRange(0,360),.85f);Solid(FVector(0,0,62),FVector(188,100,124),0,TEXT("Metal"));Stain(GPuddle,FVector(40,-80,0),170,120,0,FColor(14,14,11));
 }
 void BurnBarrel(FVector P,bool Alight){
  Model(TEXT("drum_fire"),P,0,1.03f);Solid(P+FVector(0,0,44),FVector(52,52,88),0,TEXT("Metal"));Stain(GSoot,P,190,190,0,FColor(12,11,10));
  if(!Alight)return;if(!Blind)if(auto Fire=TorchFlame(Root,At(P+FVector(0,0,46)))){Fire->SetCullDistance(6000);FireColumn(Root,At(P+FVector(0,0,88)));}
  if(auto Glow=Light(P+FVector(0,0,130),FColor(255,140,58),900,5200,1.1f,4))Glow->ComponentTags.AddUnique(TEXT("Vessel"));Noise(FAtmosphere::Fire,P+FVector(0,0,90)); // Looks.inl: no hard ring from its own barrel
 }
 void Sandbags(FVector P,float Yaw,float L){
  FTurn T(*this,P,Yaw);FOwn Own(*this,FVector::ZeroVector);for(int Row=0;Row<4;Row++){const int N=int(L/50)-(Row%2);for(int i=0;i<N;i++)Soft(TCloth,FVector((i-(N-1)*.5f)*50,R.FRandRange(-2,2),Row*20-1),FVector(55,34,25),Shade(FColor(112,98,70),.7f),FRotator(R.FRandRange(-3,3),R.FRandRange(-5,5),0),.55f,.12f);}
  Solid(FVector(0,0,42),FVector(L-10,34,84),0,TEXT("Dirt"));
 }
 void Tent(){ // a ridge tent two metres long: sagging canvas, poles, guys and pegs, open at the front
  FOwn Own(*this,FVector::ZeroVector);const FColor C=Shade(FColor(86,92,66),.6f);
  for(int e:{-1,1}){Drape(TCloth,8,6,[&](int i,int j){const double U=e*(i/8.-.5),V=j/6.;const double Sag=FMath::Sin(V*PI)*(9+5*FMath::Sin(i*PI/8.))+3*Rough(i*30+e*70,j*30,60);return FVector(U*206,e*(1-V)*92-e*Sag,V*134-Sag*.5-(i>0&&i<8?5*V*FMath::Sin(i*PI/8.):0));},C,150);
   Drape(TCloth,8,6,[&](int i,int j){const double U=-e*(i/8.-.5),V=j/6.;const double Sag=FMath::Sin(V*PI)*(9+5*FMath::Sin(i*PI/8.))+3*Rough((8-i)*30+e*70,j*30,60);return FVector(U*206,e*(1-V)*91-e*(Sag+1),V*133-Sag*.5-(i>0&&i<8?5*V*FMath::Sin(i*PI/8.):0));},Mix(C,.55f),150);
   Tube(TWood,FVector(e*100,0,0),FVector(e*100,0,142),2.6f,2.4f,7,FColor(110,90,66));for(int s:{-1,1})Tube(TDark,FVector(e*100,0,136),FVector(e*168,s*70,0),.7f,.7f,4,FColor(120,112,92),false);for(int s:{-1,1})Tube(TWood,FVector(e*168,s*70,-2),FVector(e*172,s*72,14),1.5f,2,5,FColor(90,72,52));}
  Soft(TCloth,FVector(0,26,0),FVector(180,58,15),Shade(FColor(58,66,84)));Soft(TCloth,FVector(-66,26,12),FVector(40,46,13),FColor(132,124,108));Soft(TCloth,FVector(20,-26,0),FVector(150,46,11),Shade(FColor(84,70,52)),FRotator(0,6,0));
  Drop(LCans,FVector(130,20,0));Model(TEXT("suitcase"),FVector(-128,-36,0),70,.9f,Worn());Solid(FVector(0,0,50),FVector(196,96,100),0,TEXT("Dirt"));
 }
 // A body under a sheet: the cloth falls over head, chest, hands and feet.
 void Shroud(FVector P,float Yaw){
  FTurn T(*this,P,Yaw);FOwn Own(*this,FVector::ZeroVector);const FColor C=Shade(FColor(128,122,108),.6f);const float Seed=R.FRandRange(0,500);
  Drape(TCloth,10,26,[&](int i,int j){const double V=-96+j*7.6,U=(i/10.-.5)*2;auto Bump=[&](double At,double Wide,double Hi){return Hi*FMath::Exp(-FMath::Square((V-At)/Wide));};
   const double H=Bump(-76,17,20)+Bump(-38,26,24)+Bump(-2,22,19)+Bump(40,30,16)+Bump(80,14,18)+3,W=20+Bump(-42,20,13)+Bump(0,26,10)+Bump(60,30,2)+4*Rough(j*22+Seed,U*40,50);const double S=FMath::Max(0.,1-U*U);
   return FVector(-U*(W+10),V,FMath::Max(2.2,H*FMath::Pow(S,.62)+2.2*Rough(U*60+Seed,V*1.6,26)*S));},C,110);
  Stain(GBlood,FVector(R.FRandRange(-12,12),-20,1),150,170,R.FRandRange(0,360),Gore);
 }
 // ---- vehicles you can climb into ----------------------------------------------------------
 // The bus and the ambulance come in one length each; colliders follow the model.
 void Coach(FVector P,float Yaw,float Wish,FColor C,const TCHAR* Name,bool Stripe){
  FTurn T(*this,P,Yaw);FOwn Own(*this,FVector::ZeroVector);const bool Bus=Wish>650;const float L=Bus?940:560,W=236,H=292,Fl=46,Dr=L*.5f-250;
  Model(Bus?TEXT("bus"):TEXT("ambulance"),FVector::ZeroVector,0,1,C);
  Deck(FVector(0,0,Fl-6),FVector(L,W,12),TEXT("Metal"));Deck(FVector(0,0,H),FVector(L,W,10),TEXT("Metal"));
  for(int S:{-1,1}){const float Y=S*(W*.5f-3);auto Side=[&](float X0,float X1){Solid(FVector((X0+X1)*.5f,Y,166),FVector(X1-X0,10,256),0,TEXT("Metal"));};if(S<0){Side(-L*.5f,Dr-88);Side(Dr+88,L*.5f);}else Side(-L*.5f,L*.5f);
   FTurn Q(*this,FVector(0,S*W*.5f,0),S<0?0:180);if(Name)Words(FVector(-S*60,-1.6f,262),Name,24,FColor(26,24,20));Grime(GRust,-L*.2f,100,180,150,Rusty,2.6f);Grime(GBlood,L*.2f,120,130,110,Gore,2.6f);}
  Solid(FVector(L*.5f-3,0,166),FVector(10,W,256),0,TEXT("Metal"));Solid(FVector(L*.5f+24,0,70),FVector(48,W-20,140),0,TEXT("Metal"));
  for(FVector Q:{FVector(Dr,-W*.5f-26,0),FVector(-L*.5f-26,0,0)}){const bool Rear=Q.Y==0;const FVector S=Rear?FVector(52,150,24):FVector(168,52,24);
   for(int k=0;k<3;k++)Box(TWood,Q+FVector(Rear?-17+k*17:0,Rear?0:-17+k*17,20),Rear?FVector(15,150,5):FVector(168,15,5),Shade(FColor(120,104,82)),140);for(int e:{-1,1})Box(TWood,Q+FVector(Rear?0:e*66,Rear?e*58:0,9),Rear?FVector(46,8,18):FVector(8,46,18),FColor(84,70,54),140);Deck(Q+FVector(0,0,12),S,TEXT("Wood"));}
  Strew({-L*.5+30,-90,L*.5-60,90},Fl+.6f,8,{LPaper,LCans,LShard});Stain(GBlood,FVector(-L*.1f,0,Fl),190,130,0,Gore);
 }
 // A shipping container with its doors standing open at -X: a box to climb on or hide in.
 void Freight(FVector P,float Yaw,FColor C,const TCHAR* Name,bool Shut=false){
  FTurn T(*this,P,Yaw);Model(Shut?TEXT("container"):TEXT("container_open"),FVector::ZeroVector,0,1,C);
  if(Shut){Solid(FVector(0,0,129),FVector(606,244,258),0,TEXT("Metal"));Deck(FVector(0,0,254),FVector(606,244,12),TEXT("Metal"));}
  else{Deck(FVector(0,0,8),FVector(606,244,16),TEXT("Metal"));Deck(FVector(0,0,254),FVector(606,244,12),TEXT("Metal"));for(int s:{-1,1})Solid(FVector(0,s*118,130),FVector(606,10,240),0,TEXT("Metal"));Solid(FVector(299,0,130),FVector(10,240,240),0,TEXT("Metal"));}
  if(Name)for(int s:{-1,1}){FTurn Q(*this,FVector(0,s*122.4f,0),s<0?0:180);Words(FVector(60,-.4f,196),Name,40,FColor(206,208,200));Words(FVector(-190,-.4f,216),FString::Printf(TEXT("SKBU %d%d"),4100+FMath::Abs(int(P.X))%800,FMath::Abs(int(P.Y))%90+10),13,FColor(200,202,196));}
 }
 // ---- furniture: back to a wall at y=0, facing +Y ------------------------------
 enum EItem{IShelf,ICounter,IBed,IWardrobe,IDesk,ISofa,IKitchen,IGurney,ILockers,IFiles,ITable,ICrates,IBarrels,IRack,ISink,ICabinet,IMattress,IEngine,ITelly,IBodies,IServer,IBunk,IWorkbench,IPallet,ITub,IFridge,ITOTAL};
 static FVector Footprint(int I){
  static const FVector S[ITOTAL]={{140,60,206},{190,68,104},{150,210,80},{116,74,224},{178,88,76},{182,84,80},{250,66,92},{72,196,92},{156,80,192},{124,86,134},{150,104,78},{140,92,120},{136,70,90},{190,62,196},{150,62,88},{122,64,118},{104,206,0},{198,100,188},{134,60,128},{200,190,0},{66,82,203},{128,218,191},{206,78,94},{124,104,74},{84,176,62},{80,72,178}};return S[I];
 }
 void Item(int I){
  const FVector S=Footprint(I);const float W=S.X,D=S.Y,H=S.Z,Y=D*.5f+3;FOwn Own(*this,FVector::ZeroVector);
  static const FColor Woods[]={FColor(118,88,62),FColor(96,72,52),FColor(134,106,76),FColor(82,66,54)};static const FColor Paints[]={FColor(96,108,98),FColor(126,118,100),FColor(82,96,108),FColor(132,104,72)};
  const FColor A=Shade(Woods[R.RandRange(0,3)],.7f),P=Shade(Paints[R.RandRange(0,3)],.7f),Dim(38,38,36),White(168,164,150),Linen=Shade(FColor(142,132,114),.6f);
  if(H>1)Solid(FVector(0,Y,H*.5f),FVector(W,D,H),0,I==IRack||I==ILockers||I==IFiles||I==IServer||I==IEngine||I==IBarrels||I==IGurney||I==IBunk?TEXT("Metal"):TEXT("Wood"));
  auto Put=[&](const TCHAR* Name,float X,float Yy,float Z,float Yaw=0,float K=1,FColor T=FColor::White){Model(Name,FVector(X,Yy,Z),Yaw,K,T);};
  // Odds and ends along a surface.
  auto Things=[&](float Z,float Span,float Depth,int Count){static const TCHAR* Bits[]={TEXT("cans"),TEXT("bottles"),TEXT("carton"),TEXT("toolbox"),TEXT("ammo_tin"),TEXT("cans"),TEXT("crate_milk"),TEXT("jerrycan_red"),TEXT("gas_small")};
   for(int k=0;k<Count;k++)if(R.FRand()<.7f){const TCHAR* Name=Any(Bits);Put(Name,(k+.5f)/Count*Span-Span*.5f+R.FRandRange(-4,4),Depth+R.FRandRange(-5,5),Z,R.FRandRange(-25,25),Fit(Name,FVector(Span/Count*.9f,40,40),.5f,1.f),Worn());}};
  switch(I){
   case IShelf:if(R.FRand()<.65f)Put(TEXT("bookshelf"),0,Y,0,0,1,Worn());else{Put(TEXT("shelf_grey"),-18,16,0,0,.98f,Worn());Put(TEXT("carton"),52,34,0,R.FRandRange(-20,20),1.1f,Worn());Put(TEXT("carton"),50,34,38,R.FRandRange(-20,20),.9f,Worn());}Drop(LPaper,FVector(0,D+30,0));break;
   case ICounter:B(TWood,0,Y,6,W-14,D-12,88,A);B(TWood,0,Y,0,W-22,D-20,7,Mix(A,.5f));B(TWood,0,Y,94,W,D,6,Mix(A,.7f));for(int k=0;k<4;k++){Box(TWood,FVector(-W*.36f+k*W*.24f,D-1,50),FVector(W*.2f,3,66),Mix(A,.75f),130);Box(TWood,FVector(-W*.36f+k*W*.24f,D+.6f,50),FVector(W*.15f,2,52),Mix(A,.95f),130);}
    Put(TEXT("till"),W*.24f,Y,100,R.FRandRange(-12,12),.72f,Worn());Things(100,W*.5f,Y,3);break;
   case IBed:if(R.FRand()<.6f){Put(TEXT("bed_iron"),0,Y,0,0,1,Worn());Soft(TCloth,FVector(0,Y,40),FVector(84,184,18),Linen);Soft(TCloth,FVector(6,Y+26,53),FVector(92,120,11),Shade(FColor(78,72,62),.6f),FRotator(0,R.FRandRange(-6,6),1),.5f,.14f);}else Put(TEXT("bed_carved"),0,Y,0,0,1,Worn());if(R.FRand()<.35f)Stain(GBlood,FVector(0,D+30,0),130,90,R.FRandRange(0,90),Gore);break;
   case IWardrobe:if(R.FRand()<.6f)Put(TEXT("dresser"),0,Y,0,0,.88f,Worn());else Put(TEXT("drawers"),0,Y-6,0,0,1.02f,Worn());break;
   case IDesk:Put(TEXT("desk_steel"),0,Y,0,0,.89f,Worn());if(R.FRand()<.4f)Put(TEXT("receiver"),-34,Y-8,70,R.FRandRange(-10,10),.7f,Worn());else if(R.FRand()<.4f)Put(TEXT("radio"),40,Y-8,70,R.FRandRange(-10,10),.62f,Worn());Things(70,W*.4f,Y,2);Drop(LPaper,FVector(R.FRandRange(-40,40),D+40,0));
    {const bool Over=R.FRand()<.4f;Model(R.FRand()<.6f?TEXT("chair"):TEXT("chair_school"),FVector(R.FRandRange(-24,24),D+44,Over?24:0),R.FRandRange(130,230),.96f,Worn(),Over?FRotator(0,0,86):FRotator::ZeroRotator);}break;
   case ISofa:if(R.FRand()<.6f)Put(TEXT("sofa"),0,Y,0,0,1.12f,Worn());else Put(TEXT("sofa_black"),0,Y,0,0,1,Worn());break;
   case IKitchen:B(TWood,18,Y-2,8,W-60,D-10,78,P);B(TWood,18,Y-4,0,W-66,D-20,9,Mix(P,.4f));Box(TConcrete,FVector(18,Y,89),FVector(W-52,D,6),White,160);for(int k=0;k<4;k++)Box(TWood,FVector(-W*.24f+k*W*.19f,D-3,50),FVector(W*.165f,4,64),Mix(P,.85f),130,FRotator(0,k==2?R.FRandRange(0,40):0,0));
    B(TMetal,W*.18f,Y,90,56,40,3,Dim);Tube(TMetal,FVector(W*.18f,14,92),FVector(W*.18f,14,120),1.8f,1.8f,8,White,false);Tube(TMetal,FVector(W*.18f,14,120),FVector(W*.18f,32,116),1.8f,1.8f,8,White);Put(TEXT("stove"),-W*.5f+30,Y,0,0,1.06f,Worn());Things(92,W*.4f,Y,4);for(int k=0;k<3;k++){Box(TWood,FVector(-W*.3f+k*W*.3f,18,181),FVector(W*.27f,34,62),Mix(P,.9f),130,FRotator(k==1&&R.FRand()<.4f?7:0,0,0));Box(TWood,FVector(-W*.3f+k*W*.3f,36,181),FVector(W*.21f,3,50),Mix(P,1.05f),130,FRotator(k==1?2:0,0,0));}break;
   case IGurney:Put(TEXT("gurney"),0,Y,0,90,.98f,Worn());if(R.FRand()<.4f)Stain(GBlood,FVector(10,Y,.4f),120,150,R.FRandRange(0,90),Gore);break;
   case ILockers:Put(TEXT("lockers"),0,Y,0,0,1,P);break;
   case IFiles:Put(TEXT("filing"),0,Y,0,0,1,P);Drop(LPaper,FVector(0,D+34,0));break;
   case ITable:Put(TEXT("table"),0,Y,0,0,1.12f,Worn());for(int e:{-1,1})if(R.FRand()<.75f){const bool Over=R.FRand()<.3f;Model(TEXT("chair"),FVector(e*70,Y+R.FRandRange(-14,14),Over?22:0),e*90+R.FRandRange(-24,24)+180,.94f,Worn(),Over?FRotator(0,0,84):FRotator::ZeroRotator);}Things(88,90,Y,3);break;
   case ICrates:Put(TEXT("crate_long"),0,Y-10,0,0,1.08f,Worn());Put(TEXT("crate_a"),-24,Y-8,50,R.FRandRange(-9,9),.95f,Worn());Put(TEXT("crate_army"),20,Y-8,84,R.FRandRange(-20,20),.9f,Worn());Put(R.FRand()<.5f?TEXT("crate_fish"):TEXT("crate_milk"),44,Y+30,0,R.FRandRange(-20,20),1,Worn());if(R.FRand()<.5f)Put(TEXT("ammo_tin"),50,Y-6,50,20,1,Worn());break;
   case IBarrels:Barrel(FVector(-34,Y,0),false);Barrel(FVector(34,Y+2,0),false);if(R.FRand()<.4f)Put(TEXT("jerrycan"),0,D+18,0,R.FRandRange(-50,50),1,Worn());Stain(GDirt,FVector(0,Y+20,0),190,150,0,FColor(20,17,13));break;
   case IRack:Put(TEXT("shelf_wide"),0,Y,0,0,.8f,Worn());break;
   case ISink:Soft(TPlaster,FVector(-30,Y-6,66),FVector(60,46,20),White,FRotator::ZeroRotator,.35f,0);Tube(TMetal,FVector(-30,12,86),FVector(-30,12,100),2,2,8,White);Tube(TMetal,FVector(-30,12,100),FVector(-30,30,97),2,1.6f,8,White);Tube(TMetal,FVector(-30,24,0),FVector(-30,24,66),3,3,8,Dim,false);
    Box(TWood,FVector(-30,2,142),FVector(58,3,70),Mix(White,.6f),130);Box(TGlass,FVector(-30,4,142),FVector(50,2,62),FColor(40,46,48));Soft(TPlaster,FVector(42,Y+4,0),FVector(38,54,41),White,FRotator::ZeroRotator,.4f,0);Box(TPlaster,FVector(42,14,58),FVector(42,20,38),White,120);Grime(GRust,-30,40,40,60,Rusty,-1);break;
   case ICabinet:Put(TEXT("cabinet"),0,Y,0,0,1,Worn());Put(TEXT("medkit"),-20,Y,118,R.FRandRange(-20,20),1,Worn());Things(118,70,Y,3);break;
   case IMattress:Soft(TCloth,FVector(0,Y,0),FVector(W-4,D-10,19),Linen,FRotator::ZeroRotator,.3f,.06f);Soft(TCloth,FVector(8,Y+18,15),FVector(W-6,D*.6f,10),Shade(FColor(64,76,58),.6f),FRotator(0,R.FRandRange(-12,12),0),.5f,.2f);Soft(TCloth,FVector(0,34,16),FVector(56,34,13),Linen,FRotator(0,R.FRandRange(-10,10),0));Put(TEXT("suitcase_b"),W*.5f+22,60,0,R.FRandRange(0,60),.85f,Worn());Put(TEXT("candlestick"),-W*.5f-14,50,0,0,.6f);Stain(GBlood,FVector(0,Y,19),70,110,20,Gore);break;
   case IEngine:Put(TEXT("generator"),0,Y,0,0,1,P);Stain(GPuddle,FVector(20,D+20,0),170,120,0,FColor(14,12,9));break;
   case ITelly:Put(TEXT("sideboard"),0,Y,0,0,1,Worn());Put(R.FRand()<.5f?TEXT("tv_wood"):TEXT("tv"),R.FRandRange(-20,20),Y,83,R.FRandRange(-9,9),1,Worn());break;
   case IBodies:for(int k=0;k<3;k++)Shroud(FVector(-66+k*66,Y+R.FRandRange(-8,8),0),R.FRandRange(-8,8));break;
   case IServer:Put(TEXT("rack_tape"),0,Y,0,0,1,P);break;
   case IBunk:Put(TEXT("bed_ward"),0,Y,0,90,1,P);break;
   case IWorkbench:for(int e=0;e<4;e++)Box(TWood,FVector(0,12+e*21,88),FVector(W,20,8),Shade(A,.8f),130);for(int a:{-1,1})for(int b:{-1,1})Box(TWood,FVector(a*(W*.5f-12),Y+b*(D*.5f-12),42),FVector(11,11,84),Mix(A,.8f),130);Box(TWood,FVector(0,Y,20),FVector(W-20,D-20,4),Mix(A,.8f),130);Box(TWood,FVector(0,D-6,74),FVector(W-24,5,14),Mix(A,.75f),130);
    Put(TEXT("toolbox"),-W*.3f,Y,92,R.FRandRange(-20,20),1,Worn());Put(TEXT("ammo_tin"),W*.1f,Y,92,R.FRandRange(-50,50),1,Worn());Put(TEXT("compressor"),W*.18f,Y,23,90,.6f,Worn());Things(92,60,Y,2);Box(TWood,FVector(0,2,152),FVector(W*.92f,3,80),Mix(A,.7f),130);Model(TEXT("sledge"),FVector(-W*.3f,8,112),0,.8f);Model(TEXT("pick"),FVector(0,8,108),0,.8f);Model(TEXT("spade"),FVector(W*.24f,8,108),0,.8f);break;
   case IPallet:Pallet(FVector(0,Y,0),0,2);if(R.FRand()<.6f)Sacks(FVector(0,Y,30),0,R.RandRange(2,3));else{Put(TEXT("crate_b"),0,Y,30,90,.95f,Worn());Put(TEXT("carton"),20,Y,75,20,1,Worn());}break;
   case ITub:Soft(TPlaster,FVector(0,Y,4),FVector(W,D,60),White,FRotator::ZeroRotator,.3f,0);Quad(TWater,FVector(-W*.36f,Y-D*.42f,64.6f),FVector(W*.36f,Y-D*.42f,64.6f),FVector(W*.36f,Y+D*.42f,64.6f),FVector(-W*.36f,Y+D*.42f,64.6f),FColor(70,40,30));Grime(GRust,0,40,60,70,Rusty,-1);break;
   default:Soft(TMetal,FVector(0,Y-2,3),FVector(W,D-6,H-3),White,FRotator::ZeroRotator,.16f,0);Soft(TMetal,FVector(0,D-2,60),FVector(W-4,12,H-66),FColor(156,154,144),FRotator::ZeroRotator,.2f,0);Box(TMetal,FVector(W*.36f,D+7,112),FVector(4,5,44),Dim,120);Grime(GRust,0,40,60,80,Rusty,-D-7);
  }
 }
 // ---- stashes and depots --------------------------------------------------------------------
 // A place worth searching. Kind 0 ammunition, 1 cash, 2 healing; Tier 0 to 2, better where it is worse to be.
 void Cache(FVector P,int Kind=-1,int Tier=-1){Field->Caches.Add(At(P));Field->Stashes.Add({At(P),int8(Kind),int8(Tier)});}
 UStaticMeshComponent* Stand(USceneComponent* On,const TCHAR* Name,FVector P,float Yaw=0,float Scale=1,FColor T=FColor::White){
  auto M=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Night/%s/P_%s.P_%s"),HotelSizes().Contains(Name)?TEXT("Hotel"):TEXT("Props"),Name,Name),nullptr,LOAD_NoWarn);if(!M)return nullptr;
  auto C=Part<UStaticMeshComponent>(On,P);C->SetStaticMesh(M);C->SetRelativeRotation(FRotator(0,Yaw,0));C->SetRelativeScale3D(FVector(Scale));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCullDistance(4200);const FLinearColor K(T);for(int i=0;i<3;i++)C->SetCustomPrimitiveDataFloat(i,(&K.R)[i]);return C;
 }
 void Stashes(){
  if(Field->Cut>0){Field->Stashes.Empty();return;}
  // Keep them apart, at most one bit each in what the server sends.
  // The hand-picked ones first, then whatever is farthest from the rest, so every district gets its share.
  const TArray<FStash> All=Field->Stashes;TArray<FStash> Keep;
  for(int Pass=0;Pass<2;Pass++)while(Keep.Num()<48){int Best=-1;double Far=650;for(int i=0;i<All.Num();i++){if(!Pass&&All[i].Tier<0)continue;double Gap=1e6;for(const auto& K:Keep)Gap=FMath::Min(Gap,FVector::Dist(K.P,All[i].P));if(Gap>Far){Far=Gap;Best=i;}}if(Best<0)break;Keep.Add(All[Best]);}
  static const int Turn[]={0,1,2,1,0,1,0,2};
  for(int i=0;i<Keep.Num();i++){auto& S=Keep[i];const double Far=FVector::Dist2D(S.P,FVector(-800,80,0));if(S.Tier<0)S.Tier=int8(FMath::Clamp(int(Far>(Field->District==6?4200:2600))+int(S.P.Z<-150||S.P.Z>(Field->District==4?480:520)),0,2));if(S.Kind<0)S.Kind=int8(Turn[i%8]);}
  Field->Stashes=MoveTemp(Keep);if(Blind||Baking())return;
  auto World=Field->GetWorld();const FCollisionObjectQueryParams Fixed(ECC_WorldStatic);
  for(int i=0;i<Field->Stashes.Num();i++){
   auto& S=Field->Stashes[i];FHitResult H;FVector P=S.P;if(World->LineTraceSingleByObjectType(H,P+FVector(0,0,70),P-FVector(0,0,160),Fixed))P.Z=H.ImpactPoint.Z;
   // Back it up against the nearest wall.
   double Best=190;float Yaw=float(i*67%360);FVector Spot=P;for(int k=0;k<8;k++){const FVector D=FRotator(0,k*45,0).Vector();if(World->LineTraceSingleByObjectType(H,P+FVector(0,0,42),P+FVector(0,0,42)+D*Best,Fixed)&&FMath::Abs(H.ImpactNormal.Z)<.3&&!H.bStartPenetrating){Best=H.Distance;Spot=H.ImpactPoint+H.ImpactNormal*44;Yaw=float(H.ImpactNormal.Rotation().Yaw)-90;}}
   Spot.Z=P.Z;auto Base=Part<USceneComponent>(Root,Spot);Base->SetRelativeRotation(FRotator(0,Yaw,0));auto Full=Part<USceneComponent>(Base,FVector::ZeroVector);S.Full=Full;
   const FColor Glow=S.Kind==0?FColor(255,150,50):S.Kind==1?FColor(90,255,120):FColor(120,200,255);
   if(S.Kind==0){Stand(Base,TEXT("crate_army_open"),FVector::ZeroVector,0,1.05f);for(int k=0;k<2+S.Tier;k++)Stand(Full,TEXT("ammo_tin"),FVector(-26+k*17,2,k==3?27:6),R.FRandRange(-8,8),.95f);if(S.Tier>1)Stand(Full,TEXT("crate_army"),FVector(74,4,0),14,.8f);}
   else if(S.Kind==1){Stand(Base,TEXT("crate_a"),FVector(0,-6,0),0,.9f);Stand(Full,S.Tier?TEXT("suitcase"):TEXT("till"),FVector(-14,-6,32),S.Tier?8:-6,S.Tier?.7f:.5f);}
   else{Stand(Base,TEXT("crate_milk"),FVector(-6,0,0),90,1.5f);Stand(Base,TEXT("crate_fish"),FVector(44,0,0),4,1.1f);for(int k=0;k<1+S.Tier;k++)Stand(Full,TEXT("medkit"),FVector(k==1?46:-4,0,(k==1?30:40)+(k==2?10:0)),k*16-6,.95f);}
   {TMap<int32,FBatch> Loose;const FTransform Old=F;F=FTransform::Identity;Into=&Loose;R.Initialize(i+90);
    if(S.Kind==1)for(int k=0;k<5+S.Tier*4;k++){const FVector Q(12+(k%3)*9,-12+(k/3%2)*17,32+k/6*3.4f);Box(TPlaster,Q+FVector(0,0,1.7f),FVector(7.4f,15.6f,3.1f),Shade(FColor(112,136,96),.8f),60,FRotator(0,R.FRandRange(-9,9),0));Box(TPlaster,Q+FVector(0,0,1.75f),FVector(7.7f,3,3.3f),FColor(186,176,140),60);}
    Tube(TGlow,FVector(34,26,2.4f),FVector(20,30,2.4f),1.1f,1.1f,7,Glow); // a chemical light left as a marker
    Into=nullptr;F=Old;for(auto& Pair:Loose)if(auto M=Pair.Value.Draw(Full,Layer(Pair.Key),FVector::ZeroVector,0,false,Paint(Pair.Key)))M->SetCullDistance(3600);}
   auto L=Bulb(Full,FVector(26,44,34),Glow,330,520);L->SetSourceRadius(3);L->SetCastShadows(false);L->SetVolumetricScatteringIntensity(.3f);L->MaxDrawDistance=3000;L->MaxDistanceFadeRange=900;L->MarkRenderStateDirty();
  }
 }
 // The second supply crate: a booth that raises its shutters on every other wave.
 void Depot(FVector P,float Yaw,const TCHAR* Where){
  Field->Depot=At(P);FTurn T(*this,P,Yaw);const float W=250,D=170,H=266;const FColor C(72,88,82),Dim=Mix(C,.6f);
  Solid(FVector(0,40+D*.5f,H*.5f),FVector(W+16,D,H),0,TEXT("Metal"));
  for(int s:{-1,1}){Box(TRust,FVector(s*(W*.5f+3),40+D*.5f,H*.5f),FVector(9,D,H),C,170);for(int k=0;k<4;k++)Box(TRust,FVector(s*(W*.5f+9),60+k*42,H*.5f),FVector(5,7,H-10),Dim,170);Box(TRust,FVector(s*(W*.5f+2),38,H*.5f),FVector(14,14,H),Dim,170);}
  Box(TRust,FVector(0,38+D,H*.5f),FVector(W,8,H),Dim,170);Box(TRust,FVector(0,30+D*.5f,H+4),FVector(W+46,D+54,8),C,170,FRotator(0,0,-2));Box(TWood,FVector(0,46,46),FVector(W-4,8,92),FColor(110,92,68),140);Box(TWood,FVector(0,36,95),FVector(W,46,6),FColor(134,112,84),140);
  for(int k=0;k<3;k++){Model(TEXT("crate_long"),FVector(-56,150,k*50),k*5-4,1.05f,Worn());Model(TEXT("crate_army"),FVector(62,150,k*31),k*7-6,1,Worn());}Model(TEXT("ammo_tin"),FVector(-84,32,98),12);Model(TEXT("medkit"),FVector(-40,32,98),-10);Model(TEXT("radio"),FVector(78,40,98),-12,.7f);Model(TEXT("genset"),FVector(W*.5f+74,96,0),0,1,Worn());Solid(FVector(W*.5f+74,96,36),FVector(96,66,72),0,TEXT("Metal"));
  for(int e:{-1,1})Tube(TRust,FVector(e*96,26,H),FVector(e*96,26,H+82),3,3,8,Dim);Board(FVector(0,20,H+50),TEXT("SUPPLY DEPOT"),30,FColor(232,196,120),FColor(40,48,46),TMetal,Where,SLit);
  Tube(TRust,FVector(-W*.5f,40+D,0),FVector(-W*.5f,40+D,620),6,4.5f,8,FColor(104,88,74));Solid(FVector(-W*.5f,40+D,310),FVector(14,14,620),0,TEXT("Metal"));Tube(TGlass,FVector(-W*.5f,40+D,620),FVector(-W*.5f,40+D,646),11,8,10,FColor(60,60,54));
  Stain(GTyre,FVector(0,-140,0),260,220,90,Field->District==3?FColor(150,162,174):FColor(16,15,13));Check(FVector(0,-60,0));if(Blind||Baking())return;
  auto Doors=Part<USceneComponent>(Root,At(FVector(0,20,0)));Doors->SetRelativeRotation(FRotator(0,F.Rotator().Yaw+180,0));for(int s:{-1,1})Stand(Doors,s<0?TEXT("shutter"):TEXT("shutter_tag"),FVector(s*58,0,0),0,1.04f);
  auto Glow=Light(FVector(0,-30,226),FColor(255,196,120),900,5200,.5f),Beacon=Light(FVector(-W*.5f,40+D,660),FColor(90,255,150),2600,14000,2.4f);Glow->SetMobility(EComponentMobility::Movable);Beacon->MaxDrawDistance=12000;Beacon->MarkRenderStateDirty();
  TWeakObjectPtr<USceneComponent> Wd(Doors);TWeakObjectPtr<UPointLightComponent> Wg(Glow),Wb(Beacon);const FVector Home=Doors->GetRelativeLocation();
  if(Air.IsValid())Air->Live.Add([Wd,Wg,Wb,Home,Up=0.f](AField* S,const FVector&,float Dt) mutable{const bool Open=S->DepotOpen();Up=FMath::FInterpConstantTo(Up,Open?1.f:0.f,Dt,.5f);if(!Wd.IsValid())return;
   Wd->SetRelativeLocation(Home+FVector(0,0,Up*132));Wd->SetRelativeScale3D(FVector(1,1,1-.52f*Up));if(Wg.IsValid())Wg->SetIntensity(5200*Up);if(Wb.IsValid()){Wb->SetLightColor(Open?FLinearColor(.1f,1,.3f):FLinearColor(1,.08f,.03f));Wb->SetIntensity((Open?14000.f:3500.f)*FMath::Pow(FMath::Max(0.f,FMath::Sin(S->GetWorld()->GetTimeSeconds()*2.4f)),3.f));}});
 }
 // Water falling from a roof edge or a broken gutter: P is where it leaves the roof.
 TArray<FTransform> Pours;
 void Pour(FVector P,float W,float H){
  if(!Blind&&!Baking())Pours.Add(FTransform(FRotator(0,0,90),P-FVector(0,0,H*.5),FVector(W/100,H/100,1))*F);
  Stain(GPuddle,FVector(P.X,P.Y,P.Z-H),W+90,110,0,FColor(20,22,22));
 }
 // A string of bulbs that sags between two posts.
 void Festoon(FVector A,FVector B,FColor C,int Bulbs,bool On=true){
  FVector Last=A;const double Sag=FVector::Dist(A,B)*.045;for(int i=1;i<=Bulbs;i++){const double U=double(i)/Bulbs;const FVector Q=FMath::Lerp(A,B,U)-FVector(0,0,4*Sag*U*(1-U));Tube(TDark,Last,Q,.9f,.9f,4,FColor(16,16,16),false);if(i<Bulbs){Tube(TDark,Q,Q-FVector(0,0,7),1.6f,1.6f,5,FColor(20,20,20),false);Tube(On&&i%5!=3?TGlow:TGlass,Q-FVector(0,0,15),Q-FVector(0,0,7),2.2f,3.4f,7,On&&i%5!=3?C:FColor(40,40,36));}Last=Q;}
  if(On)Light((A+B)*.5-FVector(0,0,Sag+30),C,900,2600,.5f);
 }
 // One small scene for every building that can be entered. The wall is at y=0 and the room is towards +Y.
 void Tale(int Kind){
  FOwn Own(*this,FVector::ZeroVector);auto Glow=[&](FVector P,FColor C,float Power){Light(P,C,430,Power,.5f,4);};
  auto Low=[&](int Art,float X,FColor C){FTurn W(*this,FVector(0,1,0),180);Grime(GArt+Art,X,50,74,74,C,1.2f);};
  auto Candle=[&](FVector P,float H,bool Lit){Tube(TPlaster,P,P+FVector(0,0,H),2.4f,2.1f,7,FColor(190,180,150));if(Lit)Tube(TGlow,P+FVector(0,0,H),P+FVector(0,0,H+5),1.2f,.2f,5,FColor(255,176,84),false);};
  switch(Kind){
   case 0:Model(TEXT("table"),FVector(0,54,34),6,1,Worn(),FRotator(0,0,88));Skeleton(FVector(6,22,.6f),12);Model(TEXT("ammo_tin"),FVector(54,24,0),30,1,Worn());for(int i=0;i<16;i++){const FVector Q(R.FRandRange(-60,60),R.FRandRange(10,96),1);const float A=R.FRandRange(0,6.2f);Tube(TMetal,Q,Q+FVector(FMath::Cos(A)*4,FMath::Sin(A)*4,0),.9f,.9f,5,FColor(196,150,70));}Low(ATally,-48,FColor(180,172,150));break;
   case 1:Model(TEXT("crate_a"),FVector(0,24,0),0,1,Worn());Model(TEXT("candelabra"),FVector(-4,24,35),14,.62f,Worn());for(int i=0;i<7;i++)Candle(FVector(-46+i*15,R.FRandRange(44,66),0),R.FRandRange(5,15),i%3!=1);Drop(LPaper,FVector(10,60,.6f),.7f);Glow(FVector(0,56,52),FColor(255,150,72),620);Low(AMissing,52,FColor(196,186,160));break;
   case 2:Model(TEXT("suitcase"),FVector(-40,30,0),8,1,Worn());Model(TEXT("suitcase_b"),FVector(-6,44,0),-24,.9f,Worn());Model(TEXT("carton"),FVector(42,30,0),14,1.1f,Worn());Model(TEXT("chair_school"),FVector(74,50,0),200,.8f,Worn());Soft(TCloth,FVector(-6,76,0),FVector(40,30,9),FColor(120,52,44),FRotator(0,20,0));Low(AEvac,10,FColor(170,40,26));break;
   case 3:Model(TEXT("crate_a"),FVector(0,26,0),0,1.1f,Worn());Model(TEXT("radio"),FVector(-6,26,38),6,.72f,Worn());Model(TEXT("chair"),FVector(10,84,0),188,.95f,Worn());Drop(LPaper,FVector(-46,50,.6f),.8f);Box(TGlow,FVector(-14,45,58),FVector(9,1.5f,4),FColor(255,130,50));Glow(FVector(-6,62,64),FColor(255,140,64),360);Noise(FAtmosphere::Radio,FVector(0,30,50));break;
   case 4:Soft(TCloth,FVector(0,44,0),FVector(176,76,17),FColor(118,112,96),FRotator(0,3,0),.3f,.06f);Soft(TCloth,FVector(24,46,13),FVector(120,80,10),FColor(74,84,78),FRotator(0,-6,0),.5f,.2f);Model(TEXT("medkit"),FVector(-70,96,0),24,1,Worn());Model(TEXT("bottles"),FVector(-20,100,0),8,.8f,Worn());Stain(GBlood,FVector(-40,48,17),70,60,30,Gore);Low(AHelp,66,Gore);break;
   case 5:Model(TEXT("cask"),FVector(0,52,0),0,.86f,Worn());Model(TEXT("stool"),FVector(-58,56,0),20,1,Worn());Model(TEXT("stool"),FVector(56,70,0),70,1,Worn());for(int i=0;i<5;i++)Box(TPlaster,FVector(-12+i*6,48+(i%2)*9,75.4f),FVector(6,9,.4f),FColor(190,184,166),60,FRotator(0,i*31,0));Candle(FVector(14,62,75),9,true);Model(TEXT("cans"),FVector(-14,66,75),40,.8f,Worn());Glow(FVector(0,56,112),FColor(255,158,84),520);break;
   case 6:Model(TEXT("toolbox"),FVector(-40,30,0),12,1,Worn());Model(TEXT("jerrycan_red"),FVector(6,26,0),-14,1,Worn());Model(TEXT("jerrycan"),FVector(34,34,0),24,1,Worn());for(int i=0;i<4;i++)Model(TEXT("bottles"),FVector(-20+i*3,66+i*9,0),i*17,.7f,Worn());Soft(TCloth,FVector(58,66,0),FVector(44,30,8),FColor(150,140,118));Low(AStayLit,-4,FColor(214,150,60));break;
   default:Model(TEXT("wheelchair"),FVector(-20,60,0),24,1,Worn());Model(TEXT("extinguisher"),FVector(50,22,0),0,1,Worn());Drop(LShard,FVector(30,70,.6f));{FTurn W(*this,FVector(0,1,0),180);Grime(GClaw,-10,56,100,84,Gore,1.2f);}Stain(GDrag,FVector(20,100,.6f),90,170,20,Gore);
  }
 }
 // ---- drawing the props ----------------------------------------------------------------------
 void FinishProps(){
  if(Blind||Baking())return;auto World=Field->GetWorld();const FCollisionObjectQueryParams Fixed(ECC_WorldStatic);TMap<FString,UMaterialInstanceDynamic*> Looks;int Count=0,Kinds=0;
  auto Look=[&](UMaterialInterface* M,bool Out)->UMaterialInterface*{if(!M)return M;auto& D=Looks.FindOrAdd(M->GetPathName()+(Out?TEXT("^"):TEXT("_")));if(!D){D=UMaterialInstanceDynamic::Create(M,Field);D->SetScalarParameterValue(TEXT("Snow"),Out?SnowOn:0);D->SetScalarParameterValue(TEXT("Soot"),SootOn*(Out?1.f:.6f));D->SetScalarParameterValue(TEXT("Wet"),Out?WetOn:0);D->SetScalarParameterValue(TEXT("Dirt"),Grubby);D->SetScalarParameterValue(TEXT("Rust"),Rusted);}return D;};
  for(auto& Pair:Props){
   FString Key=Pair.Key,Level;int Of=0;if(Pair.Key.Split(TEXT("#"),&Key,&Level))Of=FCString::Atoi(*Level); // "sofa#4": the ones on the hotel's fourth storey
   const FString Path=FString::Printf(TEXT("/Game/Night/%s/P_%s.P_%s"),HotelSizes().Contains(Key)?TEXT("Hotel"):TEXT("Props"),*Key,*Key);auto Mesh=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn);if(!Mesh){UE_LOG(LogTemp,Error,TEXT("PROP missing %s"),*Key);continue;}
   const FVector S=PropSize(*Key);const double Big=S.GetMax();const int32 Moves=LooseKind(Key);
   if(Key.EndsWith(TEXT("_door"))&&Key!=TEXT("h_door")){
    for(int i=0;i<Pair.Value.At.Num();i++){
     AField::FSwing D;D.Hinge=Pair.Value.At[i]*Root->GetComponentTransform();D.Size=S;const FVector At=D.Hinge.GetLocation();D.Angle=.28f+.5f*FMath::Frac(float(FMath::Abs(At.X)*.013+FMath::Abs(At.Y)*.031));
     auto C=SingleProp(Field,Mesh,Pair.Value.Tint[i],[&](int32 k){return Look(Mesh->GetMaterial(k),false);});C->SetCullDistances(3500,4200);C->SetWorldTransform(FTransform(FQuat(FVector::UpVector,D.Angle))*D.Hinge);D.Door=C;Field->Swings.Add(D);Count++;}
    continue;
   }UInstancedStaticMeshComponent* Sets[2]={};
   for(int i=0;i<Pair.Value.At.Num();i++){
    const FTransform& T=Pair.Value.At[i];FHitResult H;const FVector Top=T.TransformPosition(FVector(0,0,S.Z))+FVector(0,0,14);
    const int Out=Top.Z>-120&&!World->LineTraceSingleByObjectType(H,Top,Top+FVector(0,0,1500),Fixed);auto& C=Sets[Out];
    if(!C){C=NewObject<UInstancedStaticMeshComponent>(Field);C->SetupAttachment(Root);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->NumCustomDataFloats=3;C->ShadowCacheInvalidationBehavior=EShadowCacheInvalidationBehavior::Static;C->bAffectDistanceFieldLighting=false;
     for(int k=0;k<Mesh->GetStaticMaterials().Num();k++)C->SetMaterial(k,Look(Mesh->GetMaterial(k),Out!=0));if(Big<340){const int32 Far=Big<60?2600:Big<130?4200:6800;C->SetCullDistances(int32(Far*.85f),Far);}C->RegisterComponent();Kinds++;if(Of)C->ComponentTags.Add(StoreyTag(Of));}
    const int32 Id=C->AddInstance(T);const FLinearColor& K=Pair.Value.Tint[i];const float Data[3]={K.R,K.G,K.B};C->SetCustomData(Id,MakeArrayView(Data,3),false);Count++;
    if(Moves>=0){const FTransform W=T*Root->GetComponentTransform();AField::FLoose L;L.Set=C;L.Id=Id;L.Scale=float(W.GetScale3D().X);L.Size=S*L.Scale;L.Mid=FVector(0,0,S.Z*.5)*L.Scale;L.Q=W.GetRotation();L.P=W.GetLocation()+L.Q.RotateVector(L.Mid);L.Tint=K;L.Kind=uint8(Moves);Field->Loose.Add(L);}
   }
   for(auto C:Sets)if(C)C->MarkRenderStateDirty();
  }
  if(Pours.Num())if(auto Sheet=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")))if(auto M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Props/M_Runoff.M_Runoff"),nullptr,LOAD_NoWarn)){
   auto C=NewObject<UInstancedStaticMeshComponent>(Field);C->SetupAttachment(Root);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Sheet);C->SetMaterial(0,M);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->bAffectDistanceFieldLighting=false;C->SetCullDistances(2600,3400);C->RegisterComponent();for(const auto& Q:Pours)C->AddInstance(Q);}
  Pours.Empty();
  UE_LOG(LogTemp,Display,TEXT("MAP props %d of %d kinds in %d sets"),Count,Props.Num(),Kinds);Props.Empty();
 }
