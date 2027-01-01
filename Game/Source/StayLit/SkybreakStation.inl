// Skybreak: a listening station on a white plateau. It heard something, answered, and was
// sealed from the inside. Service tunnels join the station, the dish, the silo and the cable house.
struct FSkybreakBuilder:FSkyStop {
 static constexpr double Deep=320,Edge=4600;
 FColor Pale=FColor(168,176,178),Steel=FColor(112,124,130),Orange=FColor(186,92,38);
 void Snowed(FBuild& B){B.S.Out=TConcrete;B.S.To=Shade(FColor(150,158,162),.25f);B.S.In=TPeel;B.S.Ti=FColor(134,150,152);B.S.Trim=FColor(120,130,136);B.S.Frame=FColor(96,108,114);B.FloorM=TTile;B.FloorT=FColor(120,126,126);B.Pane=230;B.Dark=.45f;B.Lit=.08f;B.Broken=.18f;B.Boarded=.16f;}
 // Drifts against the weather side, ice under the eaves.
 void Drifts(const FBuild& B){
  for(int s=0;s<4;s++){FTurn T(*this,FacePoint(s,B.W,B.D),FaceYaw(s));const float L=s%2?B.D:B.W;
   for(int i=0;i<int(L/210);i++){const float X=R.FRandRange(-.48f,.48f)*L;bool Door=false;for(const auto& G:B.Ways[s][0])Door|=FMath::Abs(G.X-X)<G.W*.5f+130;if(Door)continue;FTurn Q(*this,FVector(X,-34,0),R.FRandRange(-5,5));Mound(R.FRandRange(240,420),R.FRandRange(150,220),R.FRandRange(36,84),TSnow,FColor(206,216,226),X);}
   for(int i=0;i<int(L/60);i++)if(R.FRand()<.6f){const float X=R.FRandRange(-.5f,.5f)*L,Z=B.Levels*B.Rise+2;Tube(TWater,FVector(X,-18,Z),FVector(X,-18,Z-R.FRandRange(16,78)),R.FRandRange(2,5),.4f,5,FColor(170,196,210),false);}
   for(int i=0;i<int(L/420);i++)Grime(GStreak,R.FRandRange(-.46f,.46f)*L,B.Levels*B.Rise-R.FRandRange(20,70),R.FRandRange(160,300),R.FRandRange(60,120),FColor(128,142,152));}
  if(Blind)return;FTurn Top(*this,FVector(0,0,B.Levels*B.Rise+1),0);FOwn Own(*this,FVector::ZeroVector); // what the wind has left on the roof
  for(int i=0;i<int(B.W*B.D/52000);i++){const bool Side=i%2==1;FTurn Q(*this,FVector(R.FRandRange(-.5f,.5f)*(B.W-420),R.FRandRange(-.5f,.5f)*(B.D-300),0),(Side?90:0)+R.FRandRange(-14,14));Mound(R.FRandRange(280,430),R.FRandRange(190,290),R.FRandRange(10,22),TSnow,FColor(206,216,226),i*71);}
  for(int s=0;s<4;s++){FTurn Q(*this,FacePoint(s,B.W-150,B.D-150),FaceYaw(s));const float L=(s%2?B.D:B.W)-90;Mound(L,150,34,TSnow,FColor(206,216,226),s*313);}
 }
 void Station(){
  FBuild B;B.W=2000;B.D=1000;B.Levels=3;B.Deep=Deep;B.Hall=B.Twin=B.Mixed=B.Bare=true;Snowed(B);B.Cellar=RLab;const int Use[6]={ROffice,RLab,RBunk,RMess,RLab,RWard};for(int i=0;i<6;i++)B.Rooms[i]=Use[i];
  B.Ways[0][0].Add({0,240,0,250,WayArch});B.Ways[0][0].Add({640,178,0,226,WayBreach});B.Ways[2][0].Add({0,180,0,226,WayDoor});B.Ways[1][0].Add({-240,176,0,226,WayDoor});B.Ways[3][0].Add({220,176,0,226,WayBreach});B.Ways[2][1].Add({60,170,45,238,WayBroken});
  B.Dig.Add({-1122,-130,-976,130});B.Dig.Add({976,-130,1122,130});Mouths={{-1180,-130,-1121,130},{1121,-130,1180,130}};Structure(B);Mouths.Reset();Drifts(B);const float H=900+Lift;
  {
   FTurn Front(*this,FVector(0,-B.D*.5,0),0);Slab({-300,-260,300,-1},280,{},TSnow,FColor(214,222,230),TConcrete,B.S.To,26);for(float X:{-270.f,270.f}){Box(TConcrete,FVector(X,-230,134),FVector(34,34,268),B.S.To);Solid(FVector(X,-230,134),FVector(34,34,268));}
   Box(TMetal,FVector(0,-10,560),FVector(1180,14,110),FColor(44,58,68));Words(FVector(0,-20,560),TEXT("SKYBREAK RELAY 03"),74,FColor(196,212,220));Light(FVector(0,-150,250),FColor(255,60,44),900,3400,1.2f,2);Barricade(FVector(-240,-340,0),10,280);Sandbags(FVector(330,-380,0),-8,320);Grime(GArt+AStayLit,-560,200,240,240,FColor(24,26,30));Grime(GArt+ASearch,320,190,120,120,FColor(190,80,30));
   for(float X:{-820.f,820.f})Grime(GArt+AHazard,X,420,170,170,FColor(190,150,40));
  }
  FTurn Roof(*this,FVector(0,0,H),0);const FVector P(-420,-140,1.6f);for(int i=0;i<28;i++)if(R.FRand()<.8f){const float U=i*2*PI/28,V=(i+1)*2*PI/28;const FVector X(FMath::Cos(U),FMath::Sin(U),0),Y(FMath::Cos(V),FMath::Sin(V),0);Quad(TPlaster,P+X*250,P+X*274,P+Y*274,P+Y*250,Orange);}for(int e:{-1,1})Box(TPlaster,P+FVector(e*72,0,0),FVector(28,220,1),Orange);Box(TPlaster,P,FVector(130,28,1),Orange);
  for(int i=0;i<12;i++)Stain(GFrost,FVector(R.FRandRange(-900,900),R.FRandRange(-440,180),0),R.FRandRange(260,520),R.FRandRange(200,400),R.FRandRange(0,360),FColor(212,222,230));Small(FVector(420,-120,0),190);Small(FVector(760,-260,0),120);Cache(FVector(200,-330,0));for(int k=0;k<3;k++)Prop(TEXT("aircon"),FVector(560+k*96,300,0),k*3-4,1.1f,Worn());Prop(TEXT("searchlight"),FVector(-700,-330,0),40,2.2f);Check(FVector(-420,-140,0));Mast(FVector(0,-380,0),900,false);Floodlight(FVector(-800,-380,0),30,true);Strew({-940,-440,940,200},.6f,20,{LCans,LPaper,LRubble});
 }
 // A small dish on a post.
 void Small(FVector P,float Rad){
  FTurn T(*this,P,R.FRandRange(-60,60));Tube(TMetal,FVector::ZeroVector,FVector(0,0,Rad*1.2f),12,10,8,Steel,false);Solid(FVector(0,0,Rad*.6),FVector(60,60,Rad*1.2),0,TEXT("Metal"));const FQuat Q=FRotator(0,0,-52).Quaternion();const FVector C(0,0,Rad*1.3f);
  for(int k=0;k<2;k++)for(int i=0;i<16;i++){const float U=i*PI/8,V=(i+1)*PI/8,A=k*Rad*.5f,B=(k+1)*Rad*.5f,Za=A*A/Rad*.36f,Zb=B*B/Rad*.36f;const auto At3=[&](float r,float a,float z){return C+Q.RotateVector(FVector(FMath::Cos(a)*r,FMath::Sin(a)*r,z));};Quad(TMetal,At3(A,U,Za),At3(B,U,Zb),At3(B,V,Zb),At3(A,V,Za),Pale);Quad(TMetal,At3(A,V,Za-2),At3(B,V,Zb-2),At3(B,U,Zb-2),At3(A,U,Za-2),Mix(Pale,.6f));}
  Tube(TMetal,C,C+Q.RotateVector(FVector(0,0,Rad*.8f)),3,2,5,Steel);
 }
 // Lattice mast with a beacon and guy wires.
 void Mast(FVector P,float H,bool Guys){
  FTurn T(*this,P,R.FRandRange(0,90));const float W=H>1200?70:36;TGuardValue<int> G(Band,0);for(int k=0;k<3;k++){const float A=k*2.094f,B=(k+1)*2.094f;const FVector X(FMath::Cos(A)*W,FMath::Sin(A)*W,0),Y(FMath::Cos(B)*W,FMath::Sin(B)*W,0);Tube(TRust,X,X*.3f+FVector(0,0,H),5,3,5,Orange,false);for(float Z=0;Z<H-100;Z+=150){const float S=1-.7f*Z/H,S2=1-.7f*(Z+150)/H;Tube(TRust,X*S+FVector(0,0,Z),Y*S2+FVector(0,0,Z+150),2,2,4,int(Z/300)%2?Orange:Pale,false);Tube(TRust,X*S+FVector(0,0,Z),Y*S+FVector(0,0,Z),2,2,4,Steel,false);}}
  Solid(FVector(0,0,110),FVector(W*1.5,W*1.5,220),0,TEXT("Metal"));if(Guys)for(int k=0;k<3;k++){const float A=k*2.094f+.5f;Tube(TDark,FVector(FMath::Cos(A)*H*.36f,FMath::Sin(A)*H*.36f,0),FVector(0,0,H*.85f),1.4f,1.4f,3,FColor(30,34,38),false);}
  Tube(TGlow,FVector(0,0,H),FVector(0,0,H+22),9,9,8,FColor(255,40,28));Light(FVector(0,0,H+40),FColor(255,40,28),1100,1500,1.4f,5);
 }
 void Floodlight(FVector P,float Yaw,bool On){
  FTurn T(*this,P,Yaw);Tube(TMetal,FVector::ZeroVector,FVector(0,0,330),6,5,6,Steel,false);for(int e:{-1,1}){Box(TMetal,FVector(e*34,-6,338),FVector(58,18,42),FColor(50,56,60),160,FRotator(0,0,18));Box(On?TGlow:TGlass,FVector(e*34,-17,335),FVector(50,4,34),On?FColor(206,232,244):FColor(40,44,48),160,FRotator(0,0,18));}Solid(FVector(0,0,120),FVector(24,24,240),0,TEXT("Metal"));if(On)Light(FVector(0,-80,310),FColor(196,226,244),1600,12000,1.3f,R.FRand()<.3f?2:0);
 }
 // The great dish, laid flat to the sky. Stairs climb the pedestal and come out in the bowl.
 void Dish(FVector P){
  FTurn T(*this,P,0);const float Z=900,R0=430,R1=880,R2=1290,H1=150,H2=370;StairTower(3,300,TRust,FColor(120,128,132),330,true);
  FTurn Up(*this,FVector(0,0,Z),0);for(const auto& Q:Minus({{-R0,-R0,R0,R0}},{{-330,-330,330,330}})){const FVector M((Q.X0+Q.X1)*.5,(Q.Y0+Q.Y1)*.5,-7);Deck(M,FVector(Q.W(),Q.D(),14),TEXT("Metal"));Box(TMetal,M,FVector(Q.W(),Q.D(),14),Pale,220);}
  const int N=12;for(int i=0;i<N;i++){
   FTurn S(*this,FVector::ZeroVector,i*360.f/N+15);const float Tn=FMath::Tan(PI/N);const bool Gone=i==4||i==9;
   auto Panel=[&](float A,float B,float Za,float Zb,bool Hole){const FVector V[4]={{A,-A*Tn,Za},{B,-B*Tn,Zb},{B,B*Tn,Zb},{A,A*Tn,Za}};if(Hole){Quad(TMetal,FMath::Lerp(V[0],V[1],.0),FMath::Lerp(V[0],V[1],.3),FMath::Lerp(V[3],V[2],.45),V[3],Pale,300);return;}const int Nr=3,Nt=A<500?3:5;const auto Bow=[&](FVector P){const double K=1.017*P.X/FMath::Max(1.,P.Size2D());return FVector(P.X*K,P.Y*K,P.Z);};for(int a=0;a<Nr;a++)for(int b=0;b<Nt;b++){const auto Q=[&](double r,double s){return Bow(FMath::Lerp(FMath::Lerp(V[0],V[1],r),FMath::Lerp(V[3],V[2],r),s));};const double g=.012,r0=double(a)/Nr+g,r1=double(a+1)/Nr-g,s0=double(b)/Nt+g,s1=double(b+1)/Nt-g;Quad(TMetal,Q(r0,s0),Q(r1,s0),Q(r1,s1),Q(r0,s1),Shade(Pale,.78f,1.04f),300);}for(int b=0;b<Nt;b++){const auto E=[&](int i,double s,double Dz){return Bow(i?FMath::Lerp(V[1],V[2],s):FMath::Lerp(V[0],V[3],s))-FVector(0,0,Dz);};const double s0=double(b)/Nt,s1=double(b+1)/Nt;Quad(TMetal,E(0,s0,2.5),E(1,s0,2.5),E(1,s1,2.5),E(0,s1,2.5),Mix(Pale,.35f),300);Quad(TMetal,E(0,s1,9),E(1,s1,9),E(1,s0,9),E(0,s0,9),Mix(Pale,.5f),300);}Ramp(FVector(A-14,0,Za-4),FVector(B,0,Zb),2*B*Tn+4,TEXT("Metal"));};
   Panel(R0-20,R1,0,H1,false);Panel(R1,R2,H1,H2,Gone);
   if(!Gone){const float A=FMath::RadiansToDegrees(FMath::Atan2(H2-H1,R2-R1));for(int b=0;b<5;b++){const float D=(b-2)*6.f;FTurn Q(*this,FVector::ZeroVector,D);Box(TMetal,FVector(R2*1.017f+4,0,H2+6),FVector(16,2*R2*1.017f*FMath::Tan(PI/60)+4,34),Steel);}Solid(FVector(R2+6,0,H2+40),FVector(14,2*R2*Tn,110),0,TEXT("Metal"));Stain(GRust,FVector(R1*.8f,0,H1*.6f),10,10,0,Rusty);}
   for(int e:{-1,1}){Tube(TRust,FVector(R1,e*R1*Tn,H1-14),FVector(R2,e*R2*Tn,H2-14),8,7,5,Steel,false);}Tube(TRust,FVector(330,0,-560),FVector(R1,0,H1-20),11,9,6,Steel,false);Tube(TRust,FVector(330,0,-260),FVector(R2-60,0,H2-60),9,7,6,Steel,false);
  }
  // Feed horn on three legs, still turning over in the wind.
  for(int k=0;k<3;k++){const float A=k*2.094f+.3f;Tube(TRust,FVector(FMath::Cos(A)*820,FMath::Sin(A)*820,H1-20),FVector(FMath::Cos(A)*50,FMath::Sin(A)*50,820),9,7,7,Orange);Solid(FVector(FMath::Cos(A)*790,FMath::Sin(A)*790,H1+70),FVector(40,40,150),0,TEXT("Metal"));}Model(TEXT("feed"),FVector(0,0,700),0,1);Tube(TGlow,FVector(0,0,960),FVector(0,0,984),9,9,8,FColor(255,40,28));Light(FVector(0,0,1010),FColor(255,40,28),1700,3400,1.4f,5);Light(FVector(0,0,640),FColor(170,210,240),1500,5600,.7f,2);
  Noise(FAtmosphere::Creak,FVector(0,0,300));Noise(FAtmosphere::Ping,FVector(0,0,700));{FTurn C(*this,FVector(620,-120,64),30);Drop(LCans,FVector::ZeroVector);}Cache(FVector(560,-300,70));Cache(FVector(-700,60,96));Check(FVector(0,-380,2));Check(FVector(560,300,70));Check(FVector(700,0,96));Stain(GArt+AHelp,FVector(0,-395,1),60,60,0,Orange);
  // The way down when the stairs fill: a maintenance ladder where a panel tore away.
  {FTurn S(*this,FVector::ZeroVector,4*30+15);Ladder(FVector(R1+26,0,-Z),90,Z+H1-2,false);Light(FVector(R1-60,0,H1+190),FColor(255,170,80),700,2600,1,2);Stain(GArt+AArrow,FVector(R1-150,0,H1-24),120,120,-90,Orange);}
  // The breaker that wakes the plant: the first half of the way out.
  {FTurn S(*this,FVector(-330,300,0),0);Prop(TEXT("console"),FVector(0,60,0),180,.9f,FColor(210,204,190));Prop(TEXT("cabinet_elec"),FVector(-130,66,0),180,1.2f,Worn());Words(FVector(0,22,140),TEXT("MAIN BREAKER"),16,FColor(235,190,90),0,SLit);Light(FVector(0,-10,160),FColor(255,186,90),560,2800,.8f,1);Field->Lever=At(FVector(0,-60,90));}
  Field->LeverName=TEXT("The dish");Field->LeverTask=TEXT("Climb the dish and throw the main breaker");
  if(!Blind&&!Baking()&&Air.IsValid()){
   auto Sweep=Part<USpotLightComponent>(Root,At(FVector(0,0,760)));Sweep->SetLightColor(FLinearColor(.35f,.72f,1));Sweep->SetIntensity(52000);Sweep->SetAttenuationRadius(3600);Sweep->SetInnerConeAngle(5);Sweep->SetOuterConeAngle(13);Sweep->SetVolumetricScatteringIntensity(2.6f);Sweep->SetCastShadows(false);Sweep->MaxDrawDistance=9500;Sweep->MarkRenderStateDirty();
   auto Song=NewObject<UAudioComponent>(Field);Song->SetupAttachment(Root);Song->SetRelativeLocation(At(FVector(0,0,500)));Song->bAutoActivate=false;Song->SetSound(MapSound(TEXT("Carrier")));Song->AttenuationSettings=FAtmosphere::Spatial(Field,3600);Song->RegisterComponent();
   TWeakObjectPtr<USpotLightComponent> Ws(Sweep);TWeakObjectPtr<UAudioComponent> Wa(Song);const FVector Here=At(FVector(0,0,300));
   Air->Live.Add([Ws,Wa,Here,A=0.f,Hot=0.f](AField* S,const FVector& Eye,float D) mutable{ // it turns lazily, and hunts once the plant has power
    Hot=FMath::FInterpTo(Hot,S->Primed?1.f:0.f,D,.7f);A+=D*FMath::Lerp(16.f,95.f,Hot);if(Ws.IsValid()){Ws->SetWorldRotation(FRotator(FMath::Lerp(-38.f,24.f,Hot),A,0));Ws->SetIntensity(FMath::Lerp(30000.f,150000.f,Hot)*(.8f+.2f*FMath::Sin(A*.21f)));}
    if(auto C=Wa.Get()){const bool Near=FVector::DistSquared(Eye,Here)<FMath::Square(4200.);if(Near&&!C->IsPlaying())C->Play();if(!Near&&C->IsPlaying())C->Stop();C->SetVolumeMultiplier(.30f+.5f*Hot);C->SetPitchMultiplier(1+.25f*Hot);}});}
  FTurn Foot(*this,FVector(0,0,-Z),0);Light(FVector(0,-300,250),FColor(190,220,240),900,3000,1,1);for(int e:{-1,1})Sandbags(FVector(e*420,-420,0),e*20,260);
 }
 // Open to the sky on one side: three rings of catwalk round a missile that never left.
 void Silo(FVector P){
  const float H=620,In=440;FTurn T(*this,P,0);Pit({-H,-H,H,H});const FColor Con(118,126,130);FSkin S;S.Out=TConcrete;S.To=Con;
  Deck(FVector(0,0,-970),FVector(2*H,2*H,20),TEXT("Stone"));Box(TConcrete,FVector(0,0,-970),FVector(2*H,2*H,20),Mix(Con,.7f),300);Quad(TWater,FVector(-H,-H,-957),FVector(H,-H,-957),FVector(H,H,-957),FVector(-H,H,-957),FColor(60,78,84));
  for(int s=0;s<4;s++){FTurn W(*this,FacePoint(s,2*H,2*H)+FVector(0,0,-960),FaceYaw(s)+180);TArray<FGap> G;if(s%2)G.Add({0,250,640,868,WayArch});WallRun(2*H,960-1,G,S,4);for(int k=0;k<5;k++)Tube(k%2?TRust:TMetal,FVector(-480+k*46,-14,0),FVector(-480+k*46,-14,900),7,7,6,k%2?FColor(110,78,54):Steel,false);Grime(GStreak,200,520,420,560,Streak,1);Grime(GFrost,-200,800,420,300,FColor(96,110,120),1);Grime(GMold,120,120,460,240,Mould,1);if(!(s%2))Grime(GArt+(s?ABelow:ANoExit),s?-160:180,720,260,260,Orange,1.4f);}
  for(float Z:{-320.f,-640.f}){for(const auto& Q:Minus({{-H,-H,H,H}},{{-In,-In,In,In}})){const FVector M((Q.X0+Q.X1)*.5,(Q.Y0+Q.Y1)*.5,Z-5);Deck(M,FVector(Q.W(),Q.D(),10),TEXT("Metal"));Box(TRust,M,FVector(Q.W(),Q.D(),10),FColor(104,92,78),110);}
   const int Down=Z<-400?-1:1; // this ring's stairs down leave on the side Down faces
   for(int s=0;s<4;s++){FTurn W(*this,FacePoint(s,2*In,2*In)+FVector(0,0,Z),FaceYaw(s));const bool Own=s==(Down>0?2:0),Foot=Z>-400?false:s==2;if(Own||Foot){const float A=203,B=366;const int E=1;Rail(FVector(-In,0,0),FVector(Own&&false?0:-B,0,0),Steel);Rail(FVector(-A,0,0),FVector(A,0,0),Steel);Rail(FVector(B*E,0,0),FVector(In,0,0),Steel);}else Rail(FVector(-In,0,0),FVector(In,0,0),Steel);}
  }
  auto Down=[&](int Side,float Z){ // stairs from the ring at Z+320 to the ring or floor at Z
   FTurn W(*this,FVector(0,0,Z),Side>0?0:180);Flight(FVector(-203,In-80,0),0,320,150,TMetal,FColor(110,98,82),3,false);for(int e:{-1,1})for(float Zz:{0.f,320.f}){if((e<0)!=(Zz<1)||(Zz<1&&Z<-900))continue;const FVector M(e*285,In-80,Zz-5);Deck(M,FVector(162,160,10),TEXT("Metal"));Box(TRust,M,FVector(162,160,10),FColor(104,92,78),110);Rail(FVector(e*364,In-158,Zz),FVector(e*364,In-2,Zz),Steel);Rail(FVector(e*205,In-158,Zz),FVector(e*364,In-158,Zz),Steel);}
  };
  Down(1,-640);Down(-1,-960);
  Model(TEXT("rocket"),FVector(0,0,-902),20,.86f);Tube(TConcrete,FVector(0,0,-960),FVector(0,0,-900),170,150,18,Con);Solid(FVector(0,0,-500),FVector(210,210,920),0,TEXT("Metal"));Solid(FVector(0,0,-500),FVector(210,210,920),45,TEXT("Metal"));
  for(int k=0;k<4;k++){const float A=k*PI/2+PI/4;const FVector Q(FMath::Cos(A)*136,FMath::Sin(A)*136,-900);Tube(TRust,Q,Q+FVector(0,0,150),9,7,8,Orange);Box(TRust,Q+FVector(-FMath::Cos(A)*22,-FMath::Sin(A)*22,146),FVector(54,14,12),Orange,160,FRotator(0,FMath::RadiansToDegrees(A),0));}
  for(int s:{-1,1})for(int k=0;k<7;k++)Tube(TDark,FVector(s*(95+k*50),s*18,-300-14*FMath::Sin(k*PI/7)*3),FVector(s*(145+k*50),s*18,-300-14*FMath::Sin((k+1)*PI/7)*3),6,6,8,FColor(30,32,34),false);
  if(!Blind&&!Baking()&&Air.IsValid()){
   for(int k=0;k<2;k++){auto L=Part<USpotLightComponent>(Root,At(FVector(k?-500:500,k?500:-500,k?-560:-150)));L->SetLightColor(FLinearColor(1,.12f,.03f));L->SetIntensity(26000);L->SetAttenuationRadius(1700);L->SetInnerConeAngle(10);L->SetOuterConeAngle(26);L->SetVolumetricScatteringIntensity(3.4f);L->SetCastShadows(false);L->MaxDrawDistance=3600;L->MarkRenderStateDirty();TWeakObjectPtr<USpotLightComponent> W(L);Air->Live.Add([W,A=k*140.f](AField* S,const FVector& Eye,float D) mutable{A+=D*(S->Primed?250:120);if(W.IsValid()&&FVector::DistSquared(Eye,W->GetComponentLocation())<FMath::Square(3800.))W->SetWorldRotation(FRotator(-8,A,0));});}
   TWeakObjectPtr<AField> Wf(Field);const FVector Mid=At(FVector(0,0,-600));Air->Live.Add([Mid,Next=9.f](AField* S,const FVector& Eye,float D) mutable{if((Next-=D)>0)return;Next=FMath::FRandRange(17.f,34.f);if(FVector::DistSquared(Eye,Mid)<FMath::Square(1700.))if(auto W=MapSound(FMath::RandBool()?TEXT("Klaxon"):TEXT("Shift")))UGameplayStatics::SpawnSoundAtLocation(S,W,Mid,FRotator::ZeroRotator,.42f,FMath::FRandRange(.72f,.9f),0,FAtmosphere::Spatial(S,1900));});}
  // Half the blast door is still shut: a roof to cross, and a lip to look over.
  Slab({60,-H,double(H),double(H)},14,{},TMetal,FColor(96,108,114),TMetal,Mix(Steel,.6f),40);for(int i=0;i<9;i++)Box(TPlaster,FVector(76,-H+70+i*137.f,15.4f),FVector(24,70,1),i%2?FColor(30,30,30):FColor(196,150,40));Box(TRust,FVector(H*.5+30,0,20),FVector(400,60,14),Steel);
  Rail(FVector(-H,-H,0),FVector(-H,-90,0),Steel);Rail(FVector(-H,90,0),FVector(-H,H,0),Steel);Rail(FVector(-H,-H,0),FVector(50,-H,0),Steel);Rail(FVector(-H,H,0),FVector(50,H,0),Steel);
  for(float Z:{-90.f,-420.f,-740.f})Light(FVector(Z<-400?300:-330,Z<-600?-330:330,Z),Z<-600?FColor(255,60,40):FColor(180,216,236),1300,5200,1.2f,Z<-600?3:2);Swing(FVector(-320,0,-60),0,3,.4f,[&](){for(int k=0;k<12;k++)Tube(TRust,FVector(0,0,-k*30),FVector(0,0,-k*30-22),4,4,5,FColor(90,76,62),false);});
  Cache(FVector(530,-530,-640));Cache(FVector(-520,520,-960));Cache(FVector(-530,-530,-320));Check(FVector(530,0,-320));Check(FVector(-530,0,-640));Check(FVector(-300,-300,-960));Entry(FVector(400,400,-960));Entry(FVector(530,530,-640));Noise(FAtmosphere::Drip,FVector(-300,200,-940));Noise(FAtmosphere::Creak,FVector(200,200,-500));Noise(FAtmosphere::Buzz,FVector(300,300,-420));
  for(int i=0;i<4;i++)Shroud(FVector(-430+i*80,-300,-959),R.FRandRange(-20,20));for(int i=0;i<5;i++)Stain(i%2?GBlood:GDrag,FVector(530,-300+i*150,-320),160,240,i*30,Gore);
 }
 // A torn weather dome with the receiver still hanging inside.
 void Radome(FVector P){
  FTurn T(*this,P,0);const int N=12;const float Rd=560,L=2*Rd*FMath::Tan(PI/N);FSkin S;S.Out=TConcrete;S.In=TConcrete;S.To=S.Ti=FColor(146,154,158);S.Trim=S.Frame=Steel;
  Slab({-Rd,-Rd,Rd,Rd},Lift,{},TConcrete,FColor(110,116,118),TConcrete,Pale);
  for(int i=0;i<N;i++){FTurn W(*this,FVector(FMath::Sin(i*2*PI/N)*Rd,-FMath::Cos(i*2*PI/N)*Rd,Lift),i*360.f/N);TArray<FGap> G;if(i==0||i==6)G.Add({0,190,0,236,WayArch});if(i==3||i==9)G.Add({0,176,0,226,WayBreach});if(i==2||i==8)G.Add({0,150,45,238,WayBroken});WallRun(L+8,300,G,S,1);}
  Model(TEXT("radome"),FVector(0,0,299+Lift),0,.765f);
  // Gallery round the back half, up a straight flight.
  const float Z=280+Lift;Slab({-420,120,420,400},Z,{},TMetal,FColor(110,118,122),TMetal,Mix(Steel,.6f),12);Rail(FVector(-420,122,Z),FVector(140,122,Z),Steel);Rail(FVector(300,122,Z),FVector(420,122,Z),Steel);Rail(FVector(-418,122,Z),FVector(-418,398,Z),Steel);Rail(FVector(418,122,Z),FVector(418,398,Z),Steel);Rail(FVector(-418,398,Z),FVector(418,398,Z),Steel);for(float X:{-400.f,400.f}){Box(TMetal,FVector(X,140,Z*.5),FVector(20,20,Z),Steel);Solid(FVector(X,140,Z*.5),FVector(22,22,Z),0,TEXT("Metal"));}
  Flight(FVector(220,122-RunOf(280),Lift),90,280,150,TMetal,FColor(104,112,116),3,false);
  Swing(FVector(-120,-60,790),0,3,.35f,[&](){Tube(TDark,FVector::ZeroVector,FVector(0,0,-210),2,2,4,FColor(24,26,28),false);Tube(TMetal,FVector(0,0,-330),FVector(0,0,-210),190,40,18,FColor(150,158,162));Tube(TMetal,FVector(0,0,-420),FVector(0,0,-330),14,18,8,Orange);});
  {FTurn Q(*this,FVector(-300,398,Z),180);Item(IServer);}{FTurn Q(*this,FVector(-400,-235,Lift),-90);Item(IServer);}Light(FVector(0,240,Z+190),FColor(110,230,170),900,2600,1,3);Light(FVector(-60,-200,240),FColor(180,214,236),1000,3200,1,2);Cache(FVector(-120,300,Z));Check(FVector(60,300,Z));Check(FVector(-200,-250,Lift));Noise(FAtmosphere::Ping,FVector(0,0,400));Noise(FAtmosphere::Buzz,FVector(-300,380,Z+80));Skeleton(FVector(-260,-120,Lift+.6),70);Strew({-420,-420,420,420},Lift+.6f,26,{LPaper,LPaper,LCans,LRubble});for(int i=0;i<5;i++)Stain(i%2?GFrost:GPuddle,FVector(R.FRandRange(-300,300),R.FRandRange(-400,60),Lift),300,240,i*50,i%2?FColor(200,214,224):FColor(20,24,26));
 }
 void CableHouse(){
  FBuild B;B.W=1200;B.D=700;B.Levels=2;B.Rise=300;B.Deep=Deep;B.Hand=1;Snowed(B);B.S.To=FColor(146,124,112);B.S.Out=TBrick;B.Rooms[0]=RWorks;B.Rooms[1]=ROffice;B.Cellar=RStore;B.Bare=true;
  B.Ways[0][0].Add({0,300,0,270,WayGone});B.Ways[2][0].Add({-460,176,0,226,WayDoor});B.Ways[1][0].Add({-150,176,0,226,WayBreach});B.Ways[3][0].Add({150,176,0,226,WayDoor});B.Dig.Add({-722,-130,-576,130});B.Dig.Add({576,-130,722,130});Mouths={{-780,-130,-721,130},{721,-130,780,130}};Structure(B);Mouths.Reset();Drifts(B);const float H=600+Lift;
  FTurn Top(*this,FVector(0,0,H),0);for(int e:{-1,1}){Tube(TRust,FVector(e*150,-250,0),FVector(e*110,-250,420),16,14,8,Orange,false);Solid(FVector(e*150,-250,110),FVector(36,36,220),0,TEXT("Metal"));}Box(TRust,FVector(0,-250,420),FVector(320,40,40),Orange);for(int e:{-1,1}){Tube(TRust,FVector(e*90-6,-250,392),FVector(e*90+6,-250,392),58,58,20,Steel);Tube(TDark,FVector(e*90,-250,360),FVector(e*90,-6500,1500),3.5f,3.5f,5,FColor(24,26,30),false);}
  Field->Exit=At(FVector(0,-190,100));Field->ExitName=TEXT("The cable car");Field->ExitTask=TEXT("Reach the cable car on the roof of the cable house");
  {FTurn Dock(*this,FVector(0,-300,0),0);for(int k=0;k<9;k++)Box(TPlaster,FVector(-264+k*66,-20,.9f),FVector(34,30,.8f),k%2?FColor(24,24,22):FColor(196,150,40),160,FRotator(0,24,0));Prop(TEXT("console"),FVector(-420,30,0),-90,.8f,Worn());Prop(TEXT("lamp_yard"),FVector(330,30,0),0,1.5f);Light(FVector(0,30,240),FColor(150,255,180),900,3600,1.2f,1);}
  if(!Blind&&!Baking()){
   auto Car=Part<USceneComponent>(Root,FVector::ZeroVector);TMap<int32,FBatch> Loose;const FTransform Old=F;F=FTransform::Identity;Into=&Loose;const FColor Body(196,70,40),Cream(206,202,188);
   Tube(TRust,FVector(0,0,0),FVector(0,0,-196),7,7,10,Steel,false);Box(TRust,FVector(0,0,4),FVector(26,150,16),Steel);for(int e:{-1,1})Tube(TRust,FVector(-9,e*56,8),FVector(9,e*56,8),17,17,14,Steel);
   Box(TMetal,FVector(0,0,-204),FVector(236,346,16),Cream);Box(TMetal,FVector(0,0,-436),FVector(230,340,18),Mix(Steel,.6f));for(int a:{-1,1})for(int b:{-1,1})Box(TMetal,FVector(a*110,b*165,-318),FVector(12,12,220),Body);
   for(int b:{-1,1}){Box(TMetal,FVector(0,b*168,-384),FVector(214,6,88),Body);Box(TMetal,FVector(0,b*169,-346),FVector(214,8,10),Cream);Box(TGlass,FVector(0,b*168,-278),FVector(206,3,122),FColor(40,52,58));}
   for(int b:{-1,1}){Box(TMetal,FVector(-112,b*112,-384),FVector(6,110,88),Body);Box(TGlass,FVector(-112,b*112,-278),FVector(3,110,122),FColor(40,52,58));}Box(TMetal,FVector(112,0,-384),FVector(6,330,88),Body);Box(TGlass,FVector(112,0,-278),FVector(3,320,122),FColor(40,52,58));
   for(int e:{-1,1})Box(TWood,FVector(e*76,0,-392),FVector(40,300,6),FColor(140,112,80));Box(TGlow,FVector(0,0,-214),FVector(30,120,4),FColor(255,196,120));Into=nullptr;F=Old;for(auto& Pair:Loose)if(auto M=Pair.Value.Draw(Car,Layer(Pair.Key),FVector::ZeroVector,0,false,Paint(Pair.Key)))M->SetCullDistance(12000);
   auto Lamp0=Bulb(Car,FVector(0,0,-250),FColor(255,206,140),900,4200);Lamp0->SetVolumetricScatteringIntensity(1.6f);
   auto Haul=NewObject<UAudioComponent>(Field);Haul->SetupAttachment(Root);Haul->SetRelativeLocation(At(FVector(0,-250,300)));Haul->bAutoActivate=false;Haul->SetSound(MapSound(TEXT("Winch")));Haul->AttenuationSettings=FAtmosphere::Spatial(Field,5200);Haul->RegisterComponent();
   TWeakObjectPtr<USceneComponent> Wc(Car);TWeakObjectPtr<UAudioComponent> Wh(Haul);const FVector Far=At(FVector(90,-2300,734)),Home=At(FVector(90,-470,436));const float Turn=F.Rotator().Yaw+90;
   if(Air.IsValid())Air->Live.Add([Wc,Wh,Far,Home,Turn,K=0.f,C=0.f](AField* S,const FVector&,float D) mutable{const float Goal=S->Primed?1.f:0.f,Was=K;C+=D;K=FMath::FInterpConstantTo(K,Goal,D,.075f);if(!Wc.IsValid())return;const float E=K*K*(3-2*K);Wc->SetRelativeLocation(FMath::Lerp(Far,Home,double(E)));Wc->SetRelativeRotation(FRotator(FMath::Sin(C*1.1f)*FMath::Lerp(3.2f,.8f,E),Turn,FMath::Sin(C*.8f)*FMath::Lerp(2.6f,.5f,E)));
    if(auto A=Wh.Get()){if(K!=Was&&!A->IsPlaying())A->Play();if(K==Was&&A->IsPlaying())A->FadeOut(.6f,0);}});
  }
  Noise(FAtmosphere::Creak,FVector(90,-900,200));
  Rail(FVector(-300,-300,0),FVector(-180,-300,0),Steel);Rail(FVector(196,-300,0),FVector(320,-300,0),Steel);Cache(FVector(-420,-200,0));Check(FVector(0,-100,0));Light(FVector(0,-160,300),FColor(255,170,96),1000,3000,1,2);
  FTurn Front(*this,FVector(0,-B.D*.5,0),0);Box(TMetal,FVector(0,-10,310),FVector(560,12,66),FColor(40,52,60));Words(FVector(0,-18,310),TEXT("CABLE HOUSE"),44,FColor(196,208,214));Light(FVector(0,-90,250),FColor(255,170,96),800,2400,1,1);
 }
 void Barracks(FVector P,int Seed){
  FTurn T(*this,P,90);R.Initialize(Seed);FBuild B;B.W=960;B.D=600;B.Levels=2;B.Hand=Seed%2?1:-1;Snowed(B);B.S.Out=TRust;B.S.To=Seed%2?FColor(104,128,136):FColor(140,106,84);B.Rooms[0]=RBunk;B.Rooms[1]=Seed%2?RMess:RCamp;B.Ways[0][0].Add({float(-B.Hand*80),178,0,226,WayDoor});B.Ways[2][0].Add({float(-B.Hand*354),174,0,226,WayBreach});B.Ways[B.Hand>0?1:3][0].Add({float(-B.Hand*110),174,0,226,WayDoor});B.Ways[0][1].Add({float(B.Hand*250),150,45,238,WayBroken});Structure(B);Drifts(B);
  FTurn Front(*this,FVector(0,-B.D*.5,0),0);Slab({B.Hand*250.-190,-180,B.Hand*250.+190,-1},300+Lift,{},TMetal,Steel,TMetal,Mix(Steel,.6f),10);const bool Aside=Seed==8;Rail(FVector(B.Hand*250-186,-176,300+Lift),FVector(B.Hand*250+(Aside?186:20),-176,300+Lift),Steel); /* in front of barracks B the roof over the ramp is too near for a climber: its ladder stands at the side */ if(Aside)Ladder(FVector(B.Hand*250+194,-90,0),90,300+Lift);else Ladder(FVector(B.Hand*250+110,-184,0),0,300+Lift);for(float X:{-180.f,180.f})Tube(TRust,FVector(B.Hand*250+X,-170,0),FVector(B.Hand*250+X,-170,292),6,6,6,Steel,false);Words(FVector(-B.Hand*300,-34,286),Seed%2?TEXT("BARRACKS A"):TEXT("BARRACKS B"),30,FColor(210,216,216));
 }
 // What the wind piled up across the ways between buildings: heaps you can run over or crouch behind, none of them in line.
 template<int N> void Heaps(const double (&All)[N][4]){for(const auto& H:All)Dune(FVector(H[0],H[1],0),float(37+FMath::Fmod(H[0]*.37+H[1]*.21,26.)),float(H[2]),float(H[3]),TSnow,FColor(206,216,226));}
 // Where people kept walking between them.
 void Path(FVector A,FVector Z){
  const FVector D=Z-A;const float L=D.Size2D();FTurn T(*this,A,D.Rotation().Yaw);
  for(float X=90;X<L;X+=300){if(R.FRand()<.5f)Stain(R.FRand()<.5f?GDrag:GBlood,FVector(X,0,2),150,260,90,Gore);Drop(LCans,FVector(X,R.FRandRange(-60,60),1));}if(L>900)Check(FVector(L*.5,0,0));
 }

 // A rescue flight that nearly made it. It lies on its side of the pad, still burning.
 void Chopper(FVector P,float Yaw){
  FTurn T(*this,P,Yaw);Model(TEXT("helicopter"),FVector::ZeroVector,0,1,FColor(222,214,204));
  Solid(FVector(60,0,110),FVector(560,230,220),0,TEXT("Metal"));Solid(FVector(-400,0,150),FVector(420,90,120),0,TEXT("Metal"));
  {FOwn Own(*this,FVector::ZeroVector);Stain(GSoot,FVector(60,0,1),980,760,0,FColor(12,12,13));for(int i=0;i<7;i++){const float A=R.FRandRange(0,6.28f),D=R.FRandRange(380,760);FTurn Q(*this,FVector(FMath::Cos(A)*D,FMath::Sin(A)*D,1),R.FRandRange(0,360));Box(TMetal,FVector(0,0,7),FVector(R.FRandRange(50,130),R.FRandRange(30,70),3),Shade(FColor(150,140,132),.6f),120,FRotator(R.FRandRange(-22,22),0,R.FRandRange(-18,18)));Stain(GSoot,FVector::ZeroVector,150,120,0,FColor(20,20,20));}
   for(int i=0;i<3;i++)Model(TEXT("medkit"),FVector(250+i*46,-250-i*30,0),i*50,1,Worn());Model(TEXT("gurney"),FVector(330,-330,0),24,1,Worn());}
  Stain(GDrag,FVector(120,-210,1),130,300,20,Gore);Skeleton(FVector(150,-330,.6),40);if(!Blind)if(auto Fire=TorchFlame(Root,At(FVector(190,60,190)))){Fire->SetCullDistance(6000);FireColumn(Root,At(FVector(190,60,220)));}Light(FVector(170,0,280),FColor(255,140,60),1300,7000,1.6f,4);Noise(FAtmosphere::Fire,FVector(120,0,160));Cache(FVector(60,-260,0),2,2);Strew({-500,-400,500,400},.6f,30,{LSplinter,LShard,LRubble,LCans});
 }
 // Two fuel lines on sleepers. Chest high, so they stop a bullet and a runner; every third bay lifts over your head to let traffic through.
 void Lines(FVector A,FVector Z,int First=1){
  const FVector D=Z-A;const float L=D.Size2D();FTurn T(*this,A,D.Rotation().Yaw);const int N=FMath::Max(2,int(L/300));const float S=L/N;const FColor Fat(132,120,96),Thin(120,58,44);
  for(int i=0;i<N;i++){const float X=i*S;const bool Up=i%3==First;const float H0=54,H1=Up?276:54;
   for(int e:{-1,1}){const float Y=e*30,Rd=e<0?24:15;const FColor C=e<0?Fat:Thin;if(Up){Tube(TRust,FVector(X+30,Y,H0),FVector(X+30,Y,H1),Rd,Rd,14,C,false);Tube(TRust,FVector(X+S-30,Y,H1),FVector(X+S-30,Y,H0),Rd,Rd,14,C,false);Tube(TRust,FVector(X+30-Rd,Y,H1),FVector(X+S-30+Rd,Y,H1),Rd,Rd,14,C,true);
     for(float Q:{X+30,X+S-30}){Tube(TRust,FVector(Q-Rd-5,Y,H0),FVector(Q+Rd+5,Y,H0),Rd+4,Rd+4,14,Mix(C,.7f));Tube(TRust,FVector(Q,Y,H1-Rd-6),FVector(Q,Y,H1+Rd+3),Rd+3,Rd+3,14,Mix(C,.7f));}}
    const float X0=Up?X-2:X-2,X1=Up?X+30:X+S+2;Tube(TRust,FVector(X0,Y,H0),FVector(X1,Y,H0),Rd,Rd,14,C,false);if(Up)Tube(TRust,FVector(X+S-30,Y,H0),FVector(X+S+2,Y,H0),Rd,Rd,14,C,false);
    if(!Up){Tube(TRust,FVector(X+S*.5f-4,Y,H0),FVector(X+S*.5f+4,Y,H0),Rd+7,Rd+7,14,Mix(C,.75f));Box(TSnow,FVector(X+S*.5f,Y,H0+Rd-1),FVector(S*.9f,Rd*1.1f,9),FColor(206,216,226),200,FRotator::ZeroRotator,16);}}
   for(float Q:{X+16,X+S-16}){Box(TConcrete,FVector(Q,0,12),FVector(26,124,24),FColor(112,118,120));Box(TRust,FVector(Q,0,27),FVector(14,112,8),Steel);}
   if(Up){for(float Q:{X+30,X+S-30}){Box(TRust,FVector(Q,0,138),FVector(12,12,276),Steel);Solid(FVector(Q,0,140),FVector(54,110,280),0,TEXT("Metal"));}Box(TRust,FVector(X+S*.5f,0,H1-34),FVector(S-60,8,14),Steel);{FTurn W(*this,FVector(X+S*.5f,-56,H1-36),0);Box(TMetal,FVector::ZeroVector,FVector(120,3,26),FColor(190,150,44),150);Words(FVector(0,-2.2f,0),TEXT("LOW PIPE"),17,FColor(24,22,20));}}
   else Solid(FVector(X+S*.5f,0,48),FVector(S,110,96),0,TEXT("Metal"));
   for(int End:{0,1})if(i==(End?N-1:0))for(int e:{-1,1})Flange(TRust,FVector(End?L+2:-2,e*30,H0),FVector(1,0,0),e<0?24:15,Mix(e<0?Fat:Thin,.7f),7);
   if(R.FRand()<.5f){FTurn W(*this,FVector(X+S*.5f,-54,40),0);Tube(TRust,FVector(0,-4,0),FVector(0,-16,0),3,3,6,Thin);for(int k=0;k<8;k++){const float P=k*PI/4,Q=(k+1)*PI/4;Tube(TRust,FVector(FMath::Cos(P)*15,-16,FMath::Sin(P)*15),FVector(FMath::Cos(Q)*15,-16,FMath::Sin(Q)*15),2,2,5,FColor(150,34,24),false);}}}
  Strew({0,-120,double(L),120},.6f,int(L/160),{LCans,LRubble});
 }
 // Cables in a tray on leaning poles, humming, with ice hanging from it.
 void Tray(FVector A,FVector Z,float H=340){
  const FVector D=Z-A;const float L=D.Size2D();FTurn T(*this,A,D.Rotation().Yaw);const int N=FMath::Max(1,int(L/520));const float S=L/N;
  for(int i=0;i<=N;i++){const float X=i*S;Tube(TWood,FVector(X,0,-4),FVector(X+R.FRandRange(-8,8),0,H+30),13,10,9,Shade(FColor(98,86,72)),true);Solid(FVector(X,0,H*.5f),FVector(26,26,H),0,TEXT("Wood"));Box(TRust,FVector(X,0,H-8),FVector(9,80,9),Steel);Mound(150,120,24,TSnow,FColor(204,214,224),X);
   if(i<N){for(int e:{-1,1})Box(TMetal,FVector(X+S*.5f,e*26,H+2),FVector(S,3,12),Steel,160);for(float Q=20;Q<S;Q+=74)Box(TMetal,FVector(X+Q,0,H-2),FVector(5,52,3),Steel,160);for(int k=0;k<4;k++)for(int q=0;q<4;q++){const auto Sag=[&](float U){return H+5-9*FMath::Sin(U*PI)*(k%2);};Tube(TDark,FVector(X+S*q/4,-16+k*10,Sag(q/4.f)),FVector(X+S*(q+1)/4,-16+k*10,Sag((q+1)/4.f)),k%2?3.4f:2.2f,k%2?3.4f:2.2f,6,k%2?FColor(22,24,26):FColor(80,34,26),false);}
    for(int k=0;k<int(S/34);k++)if(R.FRand()<.5f){const float Q=X+R.FRandRange(0,S);Tube(TWater,FVector(Q,27,H-4),FVector(Q,27,H-4-R.FRandRange(10,58)),R.FRandRange(1.4f,3.4f),.3f,5,FColor(170,196,210),false);}
    if(i%2)Noise(FAtmosphere::Buzz,FVector(X+S*.5f,0,H));}}
 }
 // A machine the snow took: what shows is real, the rest is a drift.
 void Buried(const TCHAR* Name,FVector P,float Yaw,float Sink,FColor C,FRotator Lean=FRotator(0,0,7)){
  FTurn T(*this,P,Yaw);const FVector S=PropSize(Name);Model(Name,FVector(0,0,-Sink),0,1,C,Lean);Solid(FVector(0,0,(S.Z-Sink)*.45f),FVector(S.X*.9f,S.Y*.86f,(S.Z-Sink)*.9f),0,TEXT("Metal"));
  FOwn Own(*this,FVector::ZeroVector);for(int e:{-1,1}){FTurn Q(*this,FVector(0,e*S.Y*.5f,0),R.FRandRange(-4,4));Mound(S.X*1.25f,190,R.FRandRange(60,96),TSnow,FColor(206,216,226),P.X+e*70);}FTurn Q(*this,FVector(-S.X*.5f-20,0,0),90);Mound(S.Y*1.3f,200,80,TSnow,FColor(206,216,226),P.Y);
 }
 // Six desks facing a wall of green traces. Now and then every needle jumps at once, and the lights go with it.
 void Listening(){
  FTurn T(*this,FVector(4030,-1075,0),0);const FColor Case(196,196,176);
  for(int e:{-1,1}){Prop(TEXT("console"),FVector(190,e*170,0),90,1,Case);Model(TEXT("chair"),FVector(96,e*150,0),90+e*24,1,Worn());Model(TEXT("receiver"),FVector(214,e*300,.5f),90,1.1f,Worn());}
  for(int k=0;k<4;k++)Prop(TEXT("rack_tape"),FVector(-180+k*72,-384,0),0,1,Case);Prop(TEXT("cabinet_wide"),FVector(70,392,0),180,1.1f,Worn());
  for(int k=0;k<3;k++)Tube(TDark,FVector(-200,-330+k*14,1.5f),FVector(170,-200+k*150,1.5f),2,2,5,FColor(20,22,22),false);Strew({-240,-300,150,260},.6f,26,{LPaper,LPaper,LPaper,LCans});Skeleton(FVector(110,-60,.6f),80);
  {FTurn W(*this,FVector(-120,-424,0),180);Words(FVector(0,-3,206),TEXT("IT ANSWERS AT 03:00"),19,FColor(150,24,18));}
  Tube(TMetal,FVector(286,0,226),FVector(286,0,250),16,34,14,Steel);
  if(Blind||Baking()||!Air.IsValid())return;
  auto Green=Light(FVector(230,0,150),FColor(96,255,170),1000,5200,1.6f),White=Light(FVector(-60,0,226),FColor(206,232,220),900,2600,.7f);TWeakObjectPtr<UPointLightComponent> Wg(Green),Ww(White);const FVector Mid=At(FVector(200,0,120));
  Air->Live.Add([Wg,Ww,Mid,Next=7.f,Go=0.f](AField* S,const FVector& Eye,float D) mutable{const bool Near=FVector::DistSquared(Eye,Mid)<FMath::Square(1500.);if(!Near)return;Next-=D;Go=FMath::Max(0.f,Go-D);if(Next<=0){Next=FMath::FRandRange(19.f,33.f);Go=4.2f;if(auto W=MapSound(TEXT("Radio1")))UGameplayStatics::SpawnSoundAtLocation(S,W,Mid,FRotator::ZeroRotator,.8f,.62f,0,FAtmosphere::Spatial(S,1700));}
   const float C=S->GetWorld()->GetTimeSeconds();if(Wg.IsValid())Wg->SetIntensity(Go>0?9000*(.35f+.65f*FMath::Abs(FMath::Sin(C*13)*FMath::Sin(C*3.1f))):3000+700*FMath::Sin(C*2));if(Ww.IsValid())Ww->SetIntensity(Go>0?120:2400);});
 }
 void Tunnels(){
  FSkin S;S.Out=TConcrete;S.To=FColor(120,128,130);TGuardValue<int> G(Band,1);
  const TArray<FRoomRect> Rooms={{-1580,2570,2280,2830},{2280,2280,2960,2940},{2960,2570,3740,2830},{3480,-3080,3740,2570},
   {3322,-3080,3480,-2820},{720,-3080,2078,-2820},{-4080,-3080,-720,-2820},{-4080,-2820,-3820,2830},
   {-500,2830,500,3420},{3740,-1500,4320,-650},{-2900,-3560,-2200,-3080}};
  const TArray<FVector> Lids={{200,2760,0},{3610,-450,0},{4236,-690,0},{-3950,-300,0},{1400,-2890,0}};for(const auto& P:Lids)Shafts.Add({P.X-66,P.Y-118,P.X+66,P.Y});Shafts.Add({2434,2282,2566,2400});
  Mouths={{-1640,2570,-1579,2830},{2077,-3080,2140,-2820},{3260,-3080,3323,-2820},{660,-3080,721,-2820},{-721,-3080,-660,-2820},{-3821,2570,-3760,2830},{-2020,-2821,-1780,-2760}};
  Burrow(Rooms,-Deep,Deep-Crust,S,TConcrete,FColor(98,104,106));Shafts.Reset();Mouths.Reset();for(const auto& P:Lids){Manhole(P,0,Deep);Check(FVector(P.X,P.Y-60,-Deep));}Manhole(FVector(2500,2400,0),0,Deep);
  FTurn Down(*this,FVector(0,0,-Deep),0);
  auto Duct=[&](FVector P,float Yaw,float L){FTurn T(*this,P,Yaw);for(float X=0;X<L-10;X+=520){const float K=FMath::Min(520.f,L-X);if(R.FRand()<.42f){const bool Rd=R.FRand()<.4f;Box(TMetal,FVector(X+260,0,255),FVector(126,22,10),Steel);Box(TGlow,FVector(X+260,0,247),FVector(110,14,6),Rd?FColor(190,30,20):FColor(170,206,220));Light(FVector(X+260,0,206),Rd?FColor(255,50,36):FColor(176,214,232),800,2600,1.1f,1+R.RandRange(0,2));Noise(FAtmosphere::Buzz,FVector(X+260,0,220));}
    Strew({X,-110,X+K,110},.6f,5,{LPaper,LCans,LRubble,LBone});if(R.FRand()<.4f)Stain(R.FRand()<.4f?GBlood:GFrost,FVector(X+R.FRandRange(0,K),0,1),240,190,R.FRandRange(0,360),R.FRand()<.4f?Gore:FColor(190,206,216));if(R.FRand()<.3f)Noise(FAtmosphere::Drip,FVector(X+100,30,0));if(R.FRand()<.12f)Skeleton(FVector(X+200,70,.6),R.FRandRange(0,360));if(R.FRand()<.12f)Shroud(FVector(X+300,-70,0),90);}};
  Duct(FVector(-1570,2700,0),0,3840);Duct(FVector(3610,2560,0),-90,5380);Duct(FVector(730,-2950,0),0,1330);Duct(FVector(-4070,-2950,0),0,3340);Duct(FVector(-3950,-2810,0),90,5380);
  // Steam and fuel keep to the walls, turn with the corners and leave through the roof. In the south tunnel they run low,
  // so two ways out of it are under a pipe: the hideout, and the cutting up to the snow.
  {const FColor Pale_(150,158,160),Rs(116,84,60);const float U=259;
   Pipe({{-1556,2804,U},{-1556,2804,216},{-530,2804,216},{-530,2804,U}},17,TMetal,Pale_,U);Pipe({{530,2804,U},{530,2804,216},{2254,2804,216},{2254,2804,U}},17,TMetal,Pale_,U);Pipe({{-1556,2591,U},{-1556,2591,214},{2254,2591,214},{2254,2591,U}},12,TRust,Rs,U);
   Pipe({{2990,2804,U},{2990,2804,216},{3714,2804,216},{3714,-624,216},{3714,-624,U}},17,TMetal,Pale_,U);Pipe({{3714,-1530,U},{3714,-1530,216},{3714,-3054,216},{3350,-3054,216},{3350,-3054,U}},17,TMetal,Pale_,U);
   Pipe({{2990,2591,U},{2990,2591,214},{3501,2591,214},{3501,-2841,214},{3350,-2841,214},{3350,-2841,U}},12,TRust,Rs,U);
   Pipe({{746,-3054,U},{746,-3054,216},{2046,-3054,216},{2046,-3054,U}},17,TMetal,Pale_,U);Pipe({{746,-2841,U},{746,-2841,214},{2046,-2841,214},{2046,-2841,U}},12,TRust,Rs,U);
   Pipe({{-746,-3056,U},{-746,-3056,172},{-3300,-3056,172},{-3300,-3056,216},{-4055,-3056,216},{-4055,2804,216},{-4055,2804,U}},15,TMetal,Pale_,U);
   Pipe({{-746,-2843,U},{-746,-2843,172},{-2200,-2843,172},{-2200,-2843,214},{-3843,-2843,214},{-3843,2546,214},{-3843,2546,U}},14,TRust,Rs,U);
   DuckUnder(FVector(-2900,-3056,172),FVector(-2200,-3056,172),15);DuckUnder(FVector(-2022,-2843,172),FVector(-1778,-2843,172),14);
   // The silo's arches are lower and narrower than the passages that end at them.
   for(double X:{2070.,3330.}){Box(TConcrete,FVector(X,-2950,245),FVector(18,262,36),FColor(104,112,114),200);for(int s:{-1,1})Box(TConcrete,FVector(X,-2950+s*128,130),FVector(18,8,262),FColor(104,112,114),200);}}
  for(const FVector& P:{FVector(-600,2700,0),FVector(1500,2700,0),FVector(3610,900,0),FVector(3610,-2000,0),FVector(-2000,-2950,0),FVector(-3950,1200,0),FVector(-3950,-1700,0)})Check(P);
  // Listening room: the last recordings, and the people who made them.
  Dress({3750,-1490,4310,-660},RLab,{{3740,-1300,3900,-850}},9);{FTurn W(*this,FVector(4319,-1075,0),90);Quad(TPlaster,FVector(-280,-3,70),FVector(280,-3,70),FVector(280,-3,215),FVector(-280,-3,215),FColor(60,74,72));for(int i=0;i<13;i++)Tube(TGlow,FVector(-250+i*40,-5,140+FMath::Sin(i*1.3f)*50),FVector(-210+i*40,-5,140+FMath::Sin((i+1)*1.3f)*50),1.4f,1.4f,3,FColor(90,220,150),false);Grime(GArt+ABelow,0,140,150,150,Gore,7);}Light(FVector(4180,-1075,180),FColor(110,230,170),900,3000,1.2f,3);Noise(FAtmosphere::Radio,FVector(4200,-1075,100));Listening();Cache(FVector(4240,-1400,0),1,2);Check(FVector(3860,-1075,0));Entry(FVector(3860,-760,0));
  Dress({-490,2840,490,3410},RBunk,{{-490,2830,490,2990}},10);Cache(FVector(0,3300,0));Light(FVector(0,3080,200),FColor(255,170,96),900,2600,1,2);Dress({-2890,-3550,-2210,-3090},RCamp,{{-2890,-3200,-2210,-3080}},8);BurnBarrel(FVector(-2280,-3480,0),true);Cache(FVector(-2820,-3470,0));Check(FVector(-2550,-3180,0));{FTurn W(*this,FVector(-2550,-3560,0),180);Grime(GArt+ATally,0,130,330,150,FColor(30,32,34),1.4f);}
  Entry(FVector(1000,2700,0));Entry(FVector(3610,-2900,0));Entry(FVector(-3950,-2900,0));Entry(FVector(-3950,2600,0));
 }
 void Grounds(){
  R.Initialize(606);Path(FVector(-1350,1250,0),FVector(1150,1420,0));Path(FVector(1650,-500,0),FVector(1650,-1900,0));Path(FVector(-2050,-700,0),FVector(-2050,900,0));
  Heaps({{-2230,-420,560,118},{-1890,190,430,84},{-2290,830,640,138},{-1120,1500,600,124},{-130,1560,420,78},{780,1230,540,132},{1560,-690,520,120},{1700,-1290,380,72},{1500,-1880,560,136}});
  Freight(FVector(-700,-1650,0),12,FColor(168,84,58),TEXT("NORDVIK"));Freight(FVector(620,-1560,0),-24,FColor(84,128,146),TEXT("SKYBREAK"));Freight(FVector(640,-1540,260),64,FColor(188,152,76),TEXT("ARCTIC FREIGHT"),true);Ladder(FVector(518,-1372,0),156,260);Freight(FVector(1500,900,0),84,FColor(96,136,112),TEXT("HALVORSEN"));Freight(FVector(-900,3700,0),4,FColor(150,150,146),TEXT("POLAR LINE"),true);Cache(FVector(447,-1459,262));
  Chopper(FVector(700,2150,0),-28);Coach(FVector(-300,-2000,0),-16,700,FColor(150,82,40),TEXT("SNOW CREW 2"),true);Car(FVector(-1050,-2250,0),40,true);Car(FVector(2350,-1500,0),100,true);Car(FVector(-1000,1900,0),-20,true);Coach(FVector(1050,-4000,0),8,760,FColor(96,108,100),TEXT("PERSONNEL"),false);
  Mast(FVector(-1500,3850,0),2100,true);Mast(FVector(4100,900,0),1700,true);Mast(FVector(-700,-4100,0),1900,true);Small(FVector(1500,3500,0),240);Small(FVector(1050,3850,0),200);
  for(int i=0;i<3;i++){const FVector P(-1560+i*330,-3700,0);FTurn T(*this,P,90);const FColor C=Shade(FColor(158,164,160),.8f);Tube(TRust,FVector(-190,0,128),FVector(190,0,128),112,112,28,C,false);for(int e:{-1,1}){Tube(TRust,FVector(e*190,0,128),FVector(e*214,0,128),112,84,28,Mix(C,.9f),true);Box(TConcrete,FVector(e*120,0,18),FVector(40,170,44),FColor(112,118,120));Tube(TRust,FVector(e*96-5,0,128),FVector(e*96+5,0,128),115,115,28,Mix(C,.7f));}
   Solid(FVector(0,0,120),FVector(424,216,240),0,TEXT("Metal"));Tube(TRust,FVector(60,0,238),FVector(60,0,262),26,26,14,Steel);Box(TSnow,FVector(-40,0,238),FVector(240,96,12),FColor(208,218,228),200,FRotator::ZeroRotator,16);{FTurn W(*this,FVector(0,-113,0),0);Words(FVector(0,-1,150),FString::Printf(TEXT("AVTUR %d"),i+1),34,FColor(120,34,26));Grime(GRust,60,70,160,130,Rusty,2);}}
  {const FVector P(-400,3350,0);FTurn T(*this,P,0);const float Z=520;for(int a:{-1,1})for(int b:{-1,1}){Tube(TRust,FVector(a*190,b*190,0),FVector(a*160,b*160,Z+240),11,9,6,Steel,false);Solid(FVector(a*184,b*184,110),FVector(30,30,220),0,TEXT("Metal"));}for(int s=0;s<4;s++){FTurn W(*this,FacePoint(s,346,346),FaceYaw(s));Box(TRust,FVector(0,0,Z*.5f),FVector(600,6,10),Steel,160,FRotator(s%2?56:-56,0,0));if(s)Rail(FVector(-172,4,Z),FVector(172,4,Z),Steel);else Rail(FVector(-172,4,Z),FVector(50,4,Z),Steel);}Slab({-174,-174,174,174},Z,{},TMetal,Steel,TMetal,Mix(Steel,.6f),12);Box(TRust,FVector(0,0,Z+248),FVector(400,400,8),FColor(110,70,48),200,FRotator(3,0,0));Ladder(FVector(110,-178,0),0,Z,true);Cache(FVector(-90,90,Z));Check(FVector(0,30,Z));Light(FVector(0,0,Z+200),FColor(206,232,244),900,2600,1,2);}
  for(const FVector& P:{FVector(-480,-760,0),FVector(820,560,0)})BurnBarrel(P,true);Floodlight(FVector(-420,620,0),-40,true);Floodlight(FVector(600,-620,0),140,true);Floodlight(FVector(-1150,-1050,0),60,true);Floodlight(FVector(-1900,1500,0),20,true);Floodlight(FVector(2050,1500,0),-60,true);Floodlight(FVector(1900,-2650,0),110,true);
  Sandbags(FVector(-1200,-1750,0),24,320);Sandbags(FVector(900,-900,0),-30,300);Wire(FVector(-1900,-1750,0),FVector(-1450,-1850,0));Wire(FVector(1000,250,0),FVector(1300,560,0));for(int i=0;i<8;i++)Shroud(FVector(-2350+(i%4)*84,1750+(i/4)*216,0),R.FRandRange(-8,8));Noise(FAtmosphere::Radio,FVector(-1150,-1700,60));Noise(FAtmosphere::Ping,FVector(1500,3500,200));Noise(FAtmosphere::Radio,FVector(-2700,2000,120));
  Yard();
  Fence(FVector(-4300,-3500,0),FVector(-1900,-3500,0),true,true);Fence(FVector(4350,-2200,0),FVector(4350,1700,0),true,true);Fence(FVector(1700,4250,0),FVector(4200,4250,0),true);
  for(const FVector& P:{FVector(-2600,700,0),FVector(1900,700,0),FVector(600,-4200,0),FVector(-3600,-4100,0),FVector(1900,-3900,0)}){FTurn T(*this,P,R.FRandRange(0,360));Boulder(FVector::ZeroVector,190,TRock,FColor(92,102,114),TSnow,FColor(200,210,222));Boulder(FVector(170,110,0),96,TRock,FColor(92,102,114),TSnow,FColor(200,210,222));Boulder(FVector(-190,60,0),70,TRock,FColor(92,102,114),TSnow,FColor(200,210,222));}
 }
 // The open ground. Drifts, fuel lines and dead machines cut it into lanes, so each crossing is a choice:
 // the pipes are quick but loud and narrow, the lee of the drifts is hidden but slow, the trenches are safe until they are not.
 void Yard(){
  const FColor Drift(208,218,228);constexpr float Wind=37;
  static const float Waves[][5]={{-1480,260,820,132,0},{-260,-560,760,120,8},{420,180,700,110,-6},{-1300,-2480,760,130,4},{980,-2330,900,140,-8},{2260,-760,700,120,6},{950,3350,640,130,-4},{1520,2280,760,126,5},{-880,2480,640,112,0},{3330,1260,760,126,8},{-3080,620,620,110,-8},{1420,-3560,820,140,3},{-2900,-3000,560,104,5},{-1180,3060,560,100,9},{2220,1160,520,96,-10}};
  for(const auto& W:Waves)Dune(FVector(W[0],W[1],0),Wind+W[4],W[2],W[3],TSnow,Drift);
  Lines(FVector(-1230,-3440,0),FVector(-1230,-2860,0),0);Lines(FVector(-1700,-1190,0),FVector(1300,-1130,0),1);Lines(FVector(-1180,760,0),FVector(1240,700,0),1);Lines(FVector(1980,-2150,0),FVector(1980,-420,0),2);Lines(FVector(2300,1480,0),FVector(3500,1700,0),1);
  Tray(FVector(-1560,2250,0),FVector(2060,480,0));Tray(FVector(2060,-60,0),FVector(620,-2520,0));Tray(FVector(-2380,-300,0),FVector(-640,-2560,0));
  Buried(TEXT("snowcat"),FVector(-560,1240,0),150,34,FColor(214,96,44));Buried(TEXT("loader"),FVector(1180,-420,0),-60,60,FColor(206,160,60),FRotator(-4,0,9));Buried(TEXT("snowcat"),FVector(3100,-900,0),20,70,FColor(190,190,180),FRotator(5,0,-10));Buried(TEXT("car_pickup"),FVector(-2500,-2550,0),70,40,FColor(120,60,44));Buried(TEXT("loader"),FVector(-300,-3720,0),200,40,FColor(206,160,60));
  Hoist(FVector(-1750,-1720,0),32,Worn());for(const FVector& P:{FVector(-980,-1420,0),FVector(880,-1240,0),FVector(1740,560,0)})Clutter(P,R.FRandRange(0,360));
  // Where people made a stand, and how far they got.
  {FTurn T(*this,FVector(360,1080,0),18);Sandbags(FVector(0,-60,0),0,300);Sandbags(FVector(-170,60,0),80,200);Prop(TEXT("searchlight"),FVector(60,30,0),30,2.2f);Prop(TEXT("crate_army"),FVector(-60,40,0),12,1,Worn());for(int i=0;i<3;i++)Shroud(FVector(130+i*76,120,0),R.FRandRange(-8,8));Drop(LBone,FVector(-30,-190,1));Cache(FVector(40,90,0),0,1);}
  {FTurn T(*this,FVector(2520,-1980,0),-30);for(int i=0;i<4;i++)Model(TEXT("drum_blue"),FVector(i*66-90,R.FRandRange(-12,12),i==2?26:0),R.FRandRange(0,360),1,Worn(),i==2?FRotator(0,0,90):FRotator::ZeroRotator);Solid(FVector(0,0,44),FVector(270,60,88),0,TEXT("Metal"));Stain(GPuddle,FVector(30,-90,0),260,190,20,FColor(14,12,9));}
  Depot(FVector(3180,-1560,0),-90,TEXT("SILO ROAD"));
  const FVector Dp=Field->Depot,Di(2700,2300,0),Ca(0,-2500,0),St(-2700,2100,0),Si(2700,-2300,0),Ra(2700,-300,0);
  Pointer(FVector(-470,-250,0),Dp,TEXT("DEPOT  SILO"));Pointer(FVector(-480,-262,0),Ca,TEXT("CABLE HOUSE"),FColor(214,206,184),FColor(96,44,34),182);Pointer(FVector(-560,560,0),Di,TEXT("DISH"));Pointer(FVector(-572,568,0),St,TEXT("STATION"),FColor(214,206,184),FColor(96,44,34),182);
  Pointer(FVector(1540,-260,0),Dp,TEXT("DEPOT"));Pointer(FVector(1530,-250,0),Ra,TEXT("RADOME"),FColor(214,206,184),FColor(96,44,34),182);Pointer(FVector(2280,-2100,0),Dp,TEXT("DEPOT"));Pointer(FVector(1300,1850,0),Di,TEXT("DISH"));Pointer(FVector(2050,1800,0),Ca,TEXT("CABLE HOUSE"),FColor(214,206,184),FColor(96,44,34));Pointer(FVector(420,-2300,0),Dp,TEXT("DEPOT"));
  // Marker canes with reflectors: follow them when you cannot see your hands.
  const auto Canes=[&](FVector A,FVector Z,FColor C){const float L=FVector::Dist2D(A,Z);for(float X=0;X<L;X+=260){const FVector P=FMath::Lerp(A,Z,double(X/L));Tube(TWood,P,P+FVector(R.FRandRange(-6,6),R.FRandRange(-6,6),150),2.2f,1.8f,6,FColor(120,60,30),false);Tube(TGlow,P+FVector(0,0,138),P+FVector(0,0,148),2.8f,2.8f,6,C);}};
  Canes(FVector(-420,-420,0),FVector(-120,-2380,0),FColor(255,120,40));Canes(FVector(1500,1500,0),FVector(2380,2250,0),FColor(90,200,255));Canes(FVector(1420,-1950,0),FVector(2060,-2500,0),FColor(255,60,40));Canes(FVector(-1700,1560,0),FVector(-2240,2060,0),FColor(150,255,170));
 }
 // A guard post in the lee of the great dish, the one corner nobody had a reason to walk to. Armory or clinic, by lot; open ground all round it.
 // Its light stands on a mast low enough to be seen beneath the bowl. Dice of its own: nothing else on the snow moves.
 static constexpr double PostX=3760,PostY=3760;
 void Outpost(){
  const FVector P(PostX,PostY,0);FOwn Own(*this,P);ChanceShop(P,-45,EShop::Snow,460,true,300);
  {FTurn T(*this,P,-45);for(int e:{-1,1}){Sandbags(FVector(e*330,-170,0),e*24,240);Model(TEXT("jerrycan"),FVector(e*262,120,0),e*30,1,Worn());}Stain(GDrag,FVector(60,-210,1.3f),110,300,20,Gore);Shroud(FVector(-330,40,0),8);}
  // Canes lead there from both sides of the dish.
  const auto Canes=[&](FVector A,FVector Z){const float L=FVector::Dist2D(A,Z);for(float X=0;X<L;X+=260){const FVector Q=FMath::Lerp(A,Z,double(X/L));Tube(TWood,Q,Q+FVector(R.FRandRange(-6,6),R.FRandRange(-6,6),150),2.2f,1.8f,6,FColor(120,60,30),false);Tube(TGlow,Q+FVector(0,0,138),Q+FVector(0,0,148),2.8f,2.8f,6,FColor(255,210,90));}};
  Canes(FVector(2150,4090,0),FVector(3420,3960,0));Canes(FVector(4060,1980,0),FVector(3960,3420,0));
  Pointer(FVector(2000,3960,0),P,TEXT("GUARD POST"));Pointer(FVector(4080,1840,0),P,TEXT("GUARD POST"));
 }
 void Land(){
  // The well under the hut is cut out of the ground, then forgotten: what lies about on the snow must fall as it did before there was a stop.
  const double E=Edge+300;Pits.Add(SkyWell());Ground({-E,-E,E,E},TSnow,0,FColor(196,206,218),520);Earth({-E,-E,E,E},0,TEXT("Snow"));Pits.Pop();R.Initialize(42);const FTownRect Hut_=Span(SkyX-230,-2180,SkyX+520,-1120),Post_=Span(PostX-260,PostY-260,PostX+360,PostY+360);
  for(int i=0;i<190;i++){FVector P(R.FRandRange(-Edge,Edge),R.FRandRange(-Edge,Edge),1.2f);if(Hut_.Has(P.X,P.Y,300)||Post_.Has(P.X,P.Y,240))P=FVector(-4500,-4500,-500);bool Hole=false;for(const auto& C:Pits)Hole|=C.Has(P.X,P.Y,240);if(Hole)continue;const float K=R.FRand();if(K<.4f)Stain(GDirt,P,R.FRandRange(260,520),R.FRandRange(200,360),R.FRandRange(0,360),FColor(70,74,80));else if(K<.52f)Stain(GDirt,P,420,300,R.FRandRange(0,360),FColor(96,104,114));else if(K<.60f)Stain(R.FRand()<.5f?GDrag:GBlood,P,170,320,R.FRandRange(0,360),Gore);else if(K<.8f){FTurn Q(*this,P,R.FRandRange(0,360));Mound(R.FRandRange(300,620),R.FRandRange(200,340),R.FRandRange(14,30),TSnow,FColor(204,214,224),i*91);}}
  // Where feet and tracks have worn the snow down to the ice.
  const auto Track=[&](FVector A,FVector Z,float W){const FVector D=Z-A;const float L=D.Size2D(),Yaw=D.Rotation().Yaw;for(float X=0;X<L;X+=230){FVector P=FMath::Lerp(A,Z,double(X/L))+FVector(0,0,1.2f);bool Hole=false;for(const auto& C:Pits)Hole|=C.Has(P.X,P.Y,170);if(!Hole)Stain(GTyre,P,300,W,Yaw+90>180?Yaw-90:Yaw+90,FColor(150,162,174));}};
  Track(FVector(-2650,1900,0),FVector(-700,300,0),240);Track(FVector(-300,-300,0),FVector(-100,-2400,0),260);Track(FVector(100,150,0),FVector(2000,150,0),260);Track(FVector(1500,1500,0),FVector(2350,2200,0),240);Track(FVector(2900,-600,0),FVector(2900,-2250,0),260);
 }
 void Make(){
  SnowOn=.8f;WetOn=.15f;Rusted=.35f;Grubby=.25f;
  Field->Entries.Append({FVector(-4200,3900,0),FVector(4250,3900,0),FVector(4200,-4100,0),FVector(-4200,-4000,0),FVector(0,-4300,0),FVector(0,4300,0)});
  R.Initialize(41);{FTurn T(*this,FVector(-2700,2700,0),0);Station();}R.Initialize(42);{FTurn T(*this,FVector(0,-2950,0),0);CableHouse();}R.Initialize(43);Dish(FVector(2700,2750,0));R.Initialize(44);Silo(FVector(2700,-2950,0));R.Initialize(45);Radome(FVector(2700,250,0));
  Barracks(FVector(-3100,-600,0),7);Barracks(FVector(-3100,-1800,0),8);R.Initialize(46);Tunnels();Decline(FVector(-1900,-2260,0),-90,240,Deep,TSnow,FColor(196,206,216));Grounds();SkyBuild();Outpost();Land();Rim(Edge,TRock,FColor(150,158,168),980,TSnow,FColor(206,216,226));RelayHut();RelayMarks();Finish();
 }
};
static void BuildSkybreak(AField* Field){const double Start=FPlatformTime::Seconds();FSkybreakBuilder B;B.Field=Field;B.Root=Field->GetRootComponent();B.Air=Field->Air;TownRooms.Reset();B.Make();UE_LOG(LogTemp,Display,TEXT("SKYBREAK station built in %.2fs"),FPlatformTime::Seconds()-Start);}
