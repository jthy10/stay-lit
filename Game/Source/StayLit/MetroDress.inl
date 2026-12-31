// Signs, lights, litter, stashes and stories at platform level. Included by MetroTerminal.inl.
//
// Everything here stands on the shell's platforms and in the bed of tracks 2 and 3. Colliders use fixed
// places only. Anything that could close a platform stands halfway between two columns and leaves 250 or
// more on at least one side, so the 66 metres break up into rooms without ever becoming dead ends.
struct FMetroDress:FMetroHalls {
 const FColor Enamel=FColor(22,24,26),Cream=FColor(222,214,190),Ink=FColor(30,28,26);
 struct FLine {const TCHAR* Name;const TCHAR* Mark;FColor C;};
 FLine Harbor() const{return {TEXT("HARBOR LINE"),TEXT("H"),FColor(150,40,34)};}
 FLine Cross() const{return {TEXT("CROSSTOWN"),TEXT("C"),FColor(44,118,84)};}
 FLine NorthL() const{return {TEXT("NORTH LINE"),TEXT("N"),FColor(48,76,150)};}
 // A model where there is one, or what the kit can build. The collider is ours either way.
 void Thing(const TCHAR* Name,FVector P,float Yaw,FVector Size,const TCHAR* Ring_,TFunctionRef<void()> Else){
  FTurn T(*this,P,Yaw);if(Size.X>1)Solid(FVector(0,0,Size.Z*.5),Size,0,Ring_);FOwn Own(*this,FVector::ZeroVector);
  if(PropSizes().Contains(Name)){const FVector S=PropSize(Name);Model(Name,FVector::ZeroVector,0,Size.X>1?FMath::Clamp(float(FMath::Min3(Size.X/S.X,Size.Y/S.Y,Size.Z/S.Z)),.75f,1.3f):1.f,Worn());}else Else();
 }

 // ---- fittings: free standing or against a wall at y=0, facing +Y -----------------------------
 void Seat(FVector P,float Yaw,bool Broken=false){
  Thing(TEXT("subway_bench"),P,Yaw,FVector(236,54,84),TEXT("Wood"),[&](){
   const FColor C=Shade(FColor(122,86,54),.7f);
   for(int e:{-1,0,1}){Box(TRust,FVector(e*100,0,21),FVector(7,46,42),FColor(58,60,56),120);Box(TRust,FVector(e*100,-20,62),FVector(7,6,46),FColor(58,60,56),120,FRotator(0,0,-8));Tube(TMetal,FVector(e*100,-18,60),FVector(e*100,22,60),2,2,6,FColor(120,122,118));}
   for(int k=0;k<4;k++)if(!Broken||k!=2)Box(TWood,FVector(0,-16+k*12,45),FVector(232,10,4),Shade(C,.85f),130);
   for(int k=0;k<3;k++)if(!Broken||k!=1)Box(TWood,FVector(Broken&&k==0?14:0,-22-k*1.6f,60+k*11),FVector(232,3.5f,9),Shade(C,.85f),130,FRotator(Broken&&k==0?-7:0,0,-8));});
 }
 void Vend(FVector P,float Yaw,FColor C,const TCHAR* Brand){
  {FTurn T(*this,P,Yaw);Solid(FVector(0,0,323),FVector(96,78,274),0,TEXT("Metal"));} // nobody waits out the night on top
  Thing(TEXT("vending"),P,Yaw,FVector(96,78,186),TEXT("Metal"),[&](){
   Box(TRust,FVector(0,0,93),FVector(94,74,186),C,170);Box(TDark,FVector(-13,37.6f,112),FVector(58,2,118),FColor(16,17,18),160);
   for(int k=0;k<4;k++){Box(TMetal,FVector(-13,36,66+k*28),FVector(54,1.5f,2),FColor(110,112,108),120);for(int i=0;i<4;i++)if(R.FRand()<.35f)Tube(TMetal,FVector(-33+i*13,38.4f,67+k*28),FVector(-33+i*13,38.4f,79+k*28),3.2f,3.2f,7,Shade(i%2?FColor(160,60,40):FColor(70,110,120)));}
   Quad(TGlass,FVector(16,39.6f,54),FVector(-42,39.6f,54),FVector(-42,39.6f,171),FVector(16,39.6f,171),FColor(60,74,76));
   Box(TMetal,FVector(32,38,118),FVector(18,2,44),FColor(132,134,130),120);Box(TDark,FVector(-13,38.2f,26),FVector(56,2,22),FColor(12,12,12),120);});
  if(PropSizes().Contains(TEXT("vending")))return;FTurn T(*this,P,Yaw);Words(FVector(0,40.4f,179),Brand,11,Cream,180);{FTurn W(*this,FVector(0,40,0),180);Grime(GRust,12,40,70,90,Rusty,1);}
 }
 void Litterbin(FVector P,bool Over=false){
  FOwn Own(*this,P);if(Over){Model(TEXT("bin"),P+FVector(0,0,28),R.FRandRange(0,360),1,Worn(),FRotator(0,0,86));for(int i=0;i<3;i++)Drop(i%2?LCans:LPaper,P+FVector(R.FRandRange(-60,60),R.FRandRange(-60,60),.6f));return;}
  Model(TEXT("bin"),P,R.FRandRange(-12,12),1,Worn());Solid(P+FVector(0,0,45),FVector(70,52,90),0,TEXT("Metal"));
 }
 void Bags(FVector P,float Yaw,int Kind){
  FTurn T(*this,P,Yaw);FOwn Own(*this,FVector::ZeroVector);static const FColor Hides[]={FColor(150,98,62),FColor(86,96,110),FColor(118,52,46),FColor(180,170,140)};
  Model(TEXT("suitcase"),FVector(-22,0,0),R.FRandRange(-20,20),.95f,Shade(Hides[Kind&3],.8f));Model(TEXT("suitcase_b"),FVector(26,18,Kind&1?12:0),R.FRandRange(40,110),.85f,Shade(Hides[(Kind+1)&3],.8f),Kind&1?FRotator(0,0,82):FRotator::ZeroRotator);
  if(Kind&2){Soft(TCloth,FVector(10,-40,0),FVector(54,34,8),Shade(FColor(70,84,112),.7f),FRotator(0,R.FRandRange(0,90),0),.5f,.3f);Soft(TCloth,FVector(54,-20,0),FVector(26,18,7),Shade(FColor(150,120,90),.7f),FRotator(0,R.FRandRange(0,90),0),.6f,.3f);}
  Drop(LPaper,FVector(30,-30,.6f),.8f);
 }

 // ---- light -------------------------------------------------------------------------------------
 // A twin tube on two rods. State: 0 dead, 1 steady, 2 failing, 3 dead and hanging by one end.
 void Lum(FVector P,int State,FColor C=FColor(206,228,218),float Power=7600,float Reach=1250){
  TGuardValue<int> G(Band,1);const bool On=State==1||State==2;const float Drop_=Lid-P.Z;
  {FOwn Own(*this,P);FTurn T(*this,P,0);const FColor Case=Shade(FColor(150,152,142),.7f);const FRotator Q(State==3?-38:0,0,0);const FVector Mid=State==3?FVector(-12,0,-48):FVector::ZeroVector;
   for(int e:{-1,1})if(State!=3||e<0)Tube(TMetal,FVector(e*78,0,State==3?-4:2),FVector(e*78,0,Drop_),1.1f,1.1f,5,FColor(60,62,58),false);
   if(State==3)Tube(TDark,FVector(78,0,Drop_),FVector(52,6,-70),1,1,4,FColor(14,14,14),false);
   Box(TRust,Mid,FVector(186,24,7),Case,160,Q);Box(TMetal,Mid+Q.RotateVector(FVector(0,0,-4)),FVector(180,30,2),Mix(Case,.8f),160,Q);
   for(int s:{-1,1})if(State!=3||s<0)Box(On?TGlow:TGlass,Mid+Q.RotateVector(FVector(0,s*7,-8)),FVector(168,3.4f,3.4f),On?(State==2&&s>0?Mix(C,.35f):Mix(C,.82f)):FColor(96,100,96),160,Q);}
  if(!On)return;Light(P-FVector(0,0,26),C,Reach,Power,.55f,State==2?1+R.RandRange(0,2):0);if(State==2)Noise(FAtmosphere::Buzz,P-FVector(0,0,20));
 }
 // Emergency bulkhead on a wall at y=0 facing -Y: red, small, and still on after everything else failed.
 void Exitlamp(FVector P,float Yaw,bool Lit=true){
  FTurn T(*this,P,Yaw);Tube(TRust,FVector(0,0,0),FVector(0,-7,0),15,14,12,FColor(70,66,58));Tube(Lit?TGlow:TGlass,FVector(0,-7,0),FVector(0,-15,0),10.5f,6,12,Lit?FColor(220,40,24):FColor(60,18,14));
  for(int k=0;k<3;k++){const float A=k*PI/3;Tube(TMetal,FVector(FMath::Cos(A)*13,-9,FMath::Sin(A)*13),FVector(-FMath::Cos(A)*13,-16,-FMath::Sin(A)*13),.8f,.8f,4,FColor(80,78,70),false);}
  Tube(TDark,FVector(0,-3,14),FVector(0,-3,90),1.3f,1.3f,5,FColor(20,20,20),false);if(Lit)Light(FVector(0,-46,0),Alarm,820,2600,.8f);
 }
 void Lantern(FVector P,bool Lit=true,float Power=2400){
  FTurn T(*this,P,0);Tube(TRust,FVector::ZeroVector,FVector(0,0,5),8,8,10,FColor(74,60,44));Tube(Lit?TGlow:TGlass,FVector(0,0,6),FVector(0,0,18),4,3,8,Lit?FColor(255,176,84):FColor(50,48,40));Tube(TRust,FVector(0,0,20),FVector(0,0,26),7,3,10,FColor(74,60,44));
  for(int k=0;k<4;k++){const float A=k*PI/2+.4f;Tube(TMetal,FVector(FMath::Cos(A)*7,FMath::Sin(A)*7,5),FVector(FMath::Cos(A)*6,FMath::Sin(A)*6,21),.7f,.7f,4,FColor(90,80,60),false);}
  if(Lit)Light(FVector(0,0,46),Tungsten,760,Power,.5f,4);
 }

 // ---- signs ---------------------------------------------------------------------------------------
 void Disc(FVector P,float Rad,const FLine& L,float Yaw){FTurn T(*this,P,Yaw);Tube(TPlaster,FVector(0,0,0),FVector(0,-1,0),Rad,Rad,22,L.C);Words(FVector(0,-1.5f,-.4f),L.Mark,Rad*1.5f,FColor(236,232,218),0,SFresh);}
 // Black enamel, white rule, hung across the platform so it reads on the run. Lean: one rod has gone.
 void Hang(FVector P,float Yaw,const FString& A,const FString& B,std::initializer_list<FLine> Lines,float Lean=0){
  TGuardValue<int> G(Band,1);FTurn T(*this,P,Yaw);{FOwn Own(*this,FVector::ZeroVector);
   const float Marks=float(Lines.size())*31,Text=FMath::Max(WordWidth(A,19),WordWidth(B,10)),W=Text+Marks+34,H=46;
   for(int e:{-1,1})if(!Lean||e<0)Tube(TMetal,FVector(e*(W*.5f-16),0,H*.5f-2),FVector(e*(W*.5f-16),0,Lid-P.Z),1.5f,1.5f,6,FColor(50,52,50),false);
   FTurn Q(*this,FVector::ZeroVector,0);const FTransform Old=F;if(Lean)F=FTransform(FRotator(-Lean,0,0),FVector(0,0,-W*.5f*FMath::Sin(FMath::DegreesToRadians(Lean))))*F;
   Box(TMetal,FVector::ZeroVector,FVector(W,9,H),Enamel,200);
   for(int s:{-1,1}){FTurn Face(*this,FVector(0,s*4.7f,0),s<0?0:180);Quad(TPlaster,FVector(-W*.5f+4,-.2f,15),FVector(W*.5f-4,-.2f,15),FVector(W*.5f-4,-.2f,17.4f),FVector(-W*.5f+4,-.2f,17.4f),FColor(214,210,196));
    float X=-W*.5f+24;for(const auto& L:Lines){Disc(FVector(X,-.4f,-4),12.5f,L,0);X+=31;}const float Mid=(X-12+W*.5f-6)*.5f;Words(FVector(Mid,-.6f,B.IsEmpty()?-4:2),A,19,FColor(232,230,220),0,SFresh);if(!B.IsEmpty())Words(FVector(Mid,-.6f,-15),B,10,FColor(200,198,186),0,SFresh);
    if(R.FRand()<.4f)Grime(GRust,R.FRandRange(-.4f,.4f)*W,8,40,H-18,Rusty,.9f);}
   F=Old;}
 }
 void Poster(FVector P,float Yaw,int Kind,float K=1){
  FTurn T(*this,P,Yaw);FOwn Own(*this,FVector::ZeroVector);const float W=122*K,H=182*K;
  struct FAdvert {const TCHAR *Top,*Name,*Foot;FColor Back,Mark,Text;int Shape;};
  static const FAdvert Ads[]={
   {TEXT("ALWAYS COLD"),TEXT("POLLY POP"),TEXT("FIVE CENTS EVERYWHERE"),FColor(156,50,38),FColor(228,190,96),FColor(238,226,196),0},
   {TEXT("WAKE UP TO"),TEXT("ORDE'S TEA"),TEXT("ONE POT, SIX CUPS"),FColor(196,164,92),FColor(66,82,52),FColor(52,34,24),1},
   {TEXT("SLEEP SOUNDLY"),TEXT("MARROWGATE"),TEXT("FIRE AND LIFE ASSURANCE"),FColor(38,54,78),FColor(206,196,164),FColor(218,208,176),2},
   {TEXT("NOW PLAYING"),TEXT("NIGHT FERRY"),TEXT("AT THE ORPHEUM"),FColor(30,34,38),FColor(170,56,44),FColor(214,196,150),3},
   {TEXT("FOR WHITER WHITES"),TEXT("BRIGHTSUDS"),TEXT("KIND TO HANDS"),FColor(120,168,170),FColor(232,228,212),FColor(28,58,74),0},
   {TEXT("THE CITY NEEDS"),TEXT("MOTORMEN"),TEXT("APPLY AT ANY BOOTH"),FColor(198,186,156),FColor(120,42,34),FColor(44,40,36),2},
   {TEXT("STOP THAT COUGH"),TEXT("DR. FENWICKE"),TEXT("LOZENGES"),FColor(82,104,74),FColor(214,184,104),FColor(232,222,190),1},
   {TEXT("SEE THE COAST"),TEXT("GULL ISLAND"),TEXT("HARBOR LINE, LAST STOP"),FColor(66,124,150),FColor(232,196,120),FColor(240,232,208),3}};
  const auto& A=Ads[Kind&7];const FColor Fr=FColor(74,68,56);
  Box(TDark,FVector(0,-1.5f,0),FVector(W+10,3,H+10),FColor(24,22,20),160);for(int e:{-1,1}){Box(TRust,FVector(e*(W*.5f+4),-4,0),FVector(7,6,H+14),Fr,140);Box(TRust,FVector(0,-4,e*(H*.5f+4)),FVector(W+14,6,7),Fr,140);}
  const float Low=Kind>7?-H*.12f:-H*.5f; // from 8 on the foot of the bill is torn away
  const FColor Faded=Shade(A.Back,.75f,.95f);Quad(TPlaster,FVector(-W*.5f,-3.4f,Low),FVector(W*.5f,-3.4f,Low+(Kind>7?H*.16f:0)),FVector(W*.5f,-3.4f,H*.5f),FVector(-W*.5f,-3.4f,H*.5f),Faded,150);
  const float Y=-4.1f,Zc=H*.10f;if(A.Shape==0){Tube(TPlaster,FVector(0,-3.5f,Zc),FVector(0,Y,Zc),W*.34f,W*.34f,28,A.Mark);Tube(TPlaster,FVector(0,Y,Zc),FVector(0,Y-.3f,Zc),W*.22f,W*.22f,28,Faded);}
  else if(A.Shape==1){for(int k=0;k<3;k++)Box(TPlaster,FVector(0,Y,Zc-W*.2f+k*W*.13f),FVector(W*(.5f+k*.08f),.8f,W*.12f),Mix(A.Mark,.9f+k*.1f),150);Tube(TPlaster,FVector(W*.34f,-3.5f,Zc),FVector(W*.34f,Y,Zc),W*.10f,W*.10f,16,A.Mark);}
  else if(A.Shape==2){Box(TPlaster,FVector(0,Y,Zc),FVector(W*.42f,.8f,W*.42f),A.Mark,150,FRotator(45,0,0));Box(TPlaster,FVector(0,Y-.6f,Zc),FVector(W*.24f,.8f,W*.24f),Faded,150,FRotator(45,0,0));}
  else{Tube(TPlaster,FVector(W*.2f,-3.5f,H*.24f),FVector(W*.2f,Y,H*.24f),W*.13f,W*.13f,20,A.Mark);for(int k=0;k<3;k++)Box(TPlaster,FVector(-W*.05f*k,Y,Zc-W*.16f-k*W*.1f),FVector(W*(.84f-.1f*k),.8f,W*.05f),Mix(A.Mark,.75f-k*.12f),150);}
  const auto Fit_=[&](const TCHAR* S,float Most){return FMath::Min(Most,W*.86f/(FCString::Strlen(S)*.56f));};
  Words(FVector(0,-5,H*.42f),A.Top,Fit_(A.Top,10*K),A.Text);if(Kind<8){Words(FVector(0,-5,-H*.26f),A.Name,Fit_(A.Name,24*K),A.Text);Words(FVector(0,-5,-H*.42f),A.Foot,Fit_(A.Foot,9*K),A.Text);}
  Grime(Kind%3?GPeel:GMold,R.FRandRange(-20,20),-H*.2f,W,H*.6f,Kind%3?FColor(64,58,48):Mould,5.6f);Grime(GStreak,0,H*.1f,W,H*.8f,Streak,5.9f);
 }
 // The lines as they were: Harbor along the water, Crosstown over it, North up the hill, and the loop nobody rides.
 void Routes(FVector P,float Yaw){
  FTurn T(*this,P,Yaw);FOwn Own(*this,FVector::ZeroVector);const FColor Fr(64,70,66);Box(TMetal,FVector(0,-3,0),FVector(134,6,166),Fr,150);Quad(TPlaster,FVector(-61,-6.4f,-77),FVector(61,-6.4f,-77),FVector(61,-6.4f,77),FVector(-61,-6.4f,77),FColor(128,122,104),150);
  const auto Way=[&](std::initializer_list<FVector2D> V,FColor C,const std::initializer_list<const TCHAR*> Stops){const FVector2D* A=V.begin();const auto S=Stops.begin();const int N=int(V.size());for(int i=0;i<N;i++){const FVector Q(A[i].X,-7,A[i].Y);if(i+1<N)Tube(TPlaster,Q,FVector(A[i+1].X,-7,A[i+1].Y),2.3f,2.3f,6,C,false);Tube(TPlaster,FVector(Q.X,-7,Q.Z),FVector(Q.X,-9.4f,Q.Z),4,4,12,Ink);Tube(TPlaster,FVector(Q.X,-7,Q.Z),FVector(Q.X,-9.5f,Q.Z),2.5f,2.5f,10,FColor(236,232,218));if(i<int(Stops.size()))Words(FVector(Q.X+(Q.X>20?-13:13),-8,Q.Z+5),S[i],4.2f,Ink);}};
  Way({{-50,-46},{-30,-34},{0,-10},{30,-2},{50,20}},Harbor().C,{TEXT("GULL ISLAND"),TEXT("FISH MARKET"),TEXT("HARROW ST"),TEXT("CUSTOMS"),TEXT("NAVY YARD")});
  Way({{-52,8},{-26,2},{0,-10},{28,-30},{46,-56}},Cross().C,{TEXT("GASWORKS"),TEXT("OPERA"),TEXT(""),TEXT("TANNERY"),TEXT("PARADE")});
  Way({{0,-10},{4,14},{-8,36},{-30,50}},NorthL().C,{TEXT(""),TEXT("COURT"),TEXT("RESERVOIR"),TEXT("BLACKRIDGE")});
  for(int k=0;k<14;k+=2){const float A=k*2*PI/14,B=(k+1)*2*PI/14;Tube(TPlaster,FVector(FMath::Cos(A)*17,-7,-10+FMath::Sin(A)*13),FVector(FMath::Cos(B)*17,-7,-10+FMath::Sin(B)*13),1,1,4,Buff,false);}
  Tube(TPlaster,FVector(0,-7,-10),FVector(0,-9.4f,-10),5,5,14,Ink);Words(FVector(0,-7.4f,68),TEXT("YOU ARE HERE"),8,FColor(150,40,34));
  Grime(GCrack,14,10,110,120,FColor(60,56,48),9.6f);Grime(GStreak,-10,14,110,120,Streak,9.9f);Grime(GBlood,-24,-30,60,80,Gore,10.2f); // the glass went long ago
 }
 // Papers taped up by people still looking for each other.
 void Missing(FVector P,float Yaw,int N){FTurn T(*this,P,Yaw);FOwn Own(*this,FVector::ZeroVector);for(int k=0;k<N;k++){const float X=(k-(N-1)*.5f)*34+R.FRandRange(-7,7),Z=R.FRandRange(-26,26);if(k%4==2){Grime(GArt+AMissing,X,Z,52,60,FColor(196,186,160),1.5f);continue;}
   Box(TPlaster,FVector(X,-1,Z),FVector(22,.6f,29),Shade(FColor(196,188,162),.7f),60,FRotator(R.FRandRange(-9,9),0,0));Box(TPlaster,FVector(X,-1.6f,Z+3),FVector(13,.4f,14),Shade(FColor(84,78,70),.6f),60);Words(FVector(X,-2.2f,Z-9),k%2?TEXT("SEEN HER?"):TEXT("MISSING"),3.6f,FColor(120,30,24));}}
 void Clock_(FVector P,float Yaw,int Hour,int Min){
  TGuardValue<int> G(Band,1);FTurn T(*this,P,Yaw);if(PropSizes().Contains(TEXT("station_clock"))){Model(TEXT("station_clock"),FVector(0,0,-PropSize(TEXT("station_clock")).Z*.5));for(int e:{-1,1})Tube(TMetal,FVector(e*10,0,20),FVector(e*10,0,Lid-P.Z),1.5f,1.5f,6,Enamel,false);return;}
  Tube(TRust,FVector(0,-9,0),FVector(0,9,0),31,31,24,FColor(52,60,54),false);for(int e:{-1,1})Tube(TMetal,FVector(e*10,0,29),FVector(e*10,0,Lid-P.Z),1.5f,1.5f,6,Enamel,false);
  for(int s:{-1,1}){FTurn Q(*this,FVector(0,s*9.f,0),s<0?0:180);Tube(TPlaster,FVector(0,.5f,0),FVector(0,-.4f,0),30,29,28,FColor(212,204,178));for(int k=0;k<12;k++){const float A=k*PI/6;Box(TDark,FVector(FMath::Sin(A)*25,-.8f,FMath::Cos(A)*25),FVector(k%3?1.4f:2.6f,.6f,5),Ink,60,FRotator(-k*30.f,0,0));}
   for(int h=0;h<2;h++){const float A=h?Min*PI/30:(Hour+Min/60.f)*PI/6,L=h?21:14;Tube(TDark,FVector(0,-1.2f,0),FVector(FMath::Sin(A)*L,-1.2f,FMath::Cos(A)*L),h?.9f:1.4f,.7f,5,Ink);}Grime(GCrack,4,0,44,50,FColor(60,56,46),1.8f);}
 }
 // Split-flap board over the middle of the island. Every line says the same thing, except one.
 void Departures(FVector P,float Yaw){
  TGuardValue<int> G(Band,1);FTurn T(*this,P,Yaw);const float W=330,H=108;for(int e:{-1,1})Tube(TMetal,FVector(e*130,0,H*.5f-4),FVector(e*130,0,Lid-P.Z),2.4f,2.4f,7,Enamel,false);Box(TMetal,FVector::ZeroVector,FVector(W,24,H),FColor(28,32,32),200);
  static const TCHAR* Rows[][3]={{TEXT("11:42"),TEXT("GULL ISLAND"),TEXT("CANCELLED")},{TEXT("11:50"),TEXT("PARADE"),TEXT("CANCELLED")},{TEXT("11:56"),TEXT("BLACKRIDGE"),TEXT("CANCELLED")},{TEXT("12:07"),TEXT("NOT IN SERVICE"),TEXT("BOARDING")}};
  for(int s:{-1,1}){FTurn Q(*this,FVector(0,s*12.2f,0),s<0?0:180);Words(FVector(0,-.6f,42),TEXT("HARROW STREET   DEPARTURES"),12,FColor(236,190,90),0,SLit);
   for(int r=0;r<4;r++){const float Z=22-r*20;Box(TDark,FVector(0,-.4f,Z),FVector(W-16,1,16),FColor(12,13,13),160);const FColor C=r==3?FColor(255,96,60):FColor(214,196,140);for(int c=0;c<3;c++)Words(FVector(c==0?-126:c==1?-22:106,-1.4f,Z-.6f),Rows[r][c],12,C,0,r==3?SLit:SPaint);for(int k=0;k<18;k++)Box(TDark,FVector(-148+k*17.4f,-1,Z),FVector(.7f,.6f,16),FColor(30,32,32),60);}}
 }

 // ---- damage ----------------------------------------------------------------------------------------
 // A piece of the plaster ceiling that has come down: what fell, and the lath it left behind.
 void Fallen(FVector P,float Yaw,float W,float D){
  FTurn T(*this,P,Yaw);FOwn Own(*this,FVector::ZeroVector);const FColor C=Shade(FColor(164,156,138),.8f);
  {TGuardValue<int> G(Band,2);const FQuat Q(FVector::UpVector,0);for(int k=0;k<2;k++)Sheet(TGrime,FVector(-W*.6f,D*.6f,441-k*.4f),FVector(W*.6f,D*.6f,441-k*.4f),FVector(W*.6f,-D*.6f,441-k*.4f),FVector(-W*.6f,-D*.6f,441-k*.4f),k?FColor(40,34,28):FColor(92,80,62),FVector2D((k?GPeel:GMold)+.004,(k?GPeel:GMold)+.996));}
  for(int k=0;k<3;k++)Box(TPlaster,FVector(R.FRandRange(-.3f,.3f)*W,R.FRandRange(-.3f,.3f)*D,5+k*7),FVector(R.FRandRange(70,130),R.FRandRange(50,100),4),Shade(C,.75f),170,FRotator(R.FRandRange(-11,11),R.FRandRange(0,180),R.FRandRange(-11,11)));
  for(int k=0;k<8;k++)Box(TConcrete,FVector(R.FRandRange(-.6f,.6f)*W,R.FRandRange(-.6f,.6f)*D,4),FVector(R.FRandRange(14,42),R.FRandRange(10,30),R.FRandRange(5,16)),Shade(FColor(136,126,110),.6f),120,FRotator(R.FRandRange(-30,30),R.FRandRange(0,180),R.FRandRange(-20,20)));
  for(int k=0;k<3;k++)Drop(LRubble,FVector(R.FRandRange(-.7f,.7f)*W,R.FRandRange(-.7f,.7f)*D,.6f),1.2f);Stain(GDirt,FVector(0,0,0),W*1.7f,D*1.9f,R.FRandRange(0,360),FColor(150,142,124));
  for(int k=0;k<4;k++){const FVector A(R.FRandRange(-.5f,.5f)*W,R.FRandRange(-.4f,.4f)*D,444);FVector L=A;const int N=R.RandRange(3,6);for(int i=0;i<N;i++){const FVector M=L+FVector(R.FRandRange(-10,10),R.FRandRange(-8,8),-R.FRandRange(10,24));Tube(k%2?TDark:TRust,L,M,1.1f,1,4,k%2?FColor(16,16,16):Rusty,false);L=M;}}
 }
 void Cable(FVector A,FVector B,float Sag,float Rad=1.8f){FVector L=A;for(int i=1;i<=8;i++){const double U=i/8.;const FVector Q=FMath::Lerp(A,B,U)-FVector(0,0,4*Sag*U*(1-U));Tube(TDark,L,Q,Rad,Rad,5,FColor(18,18,18),false);L=Q;}}
 void Seep(FVector P,float W,int Icicles){ // water through the roof, lime hanging where it comes through and a fan of it below
  FTurn T(*this,P,0);FOwn Own(*this,FVector::ZeroVector);for(int k=0;k<Icicles;k++){const FVector Q(R.FRandRange(-.5f,.5f)*W,R.FRandRange(-16,16),Lid-P.Z);Tube(TPlaster,Q,Q-FVector(0,0,R.FRandRange(8,38)),R.FRandRange(1.2f,2.6f),.3f,5,Shade(Lime,.75f),false);}
  Stain(GPuddle,FVector(0,0,0),W+120,150,0,FColor(24,26,24));Stain(GRing,FVector(12,6,0),W*.9f,120,40,FColor(44,42,37));
 }
 void Wreckline(float X0,float Y0,float Y1,int Kind){ // what people pulled across the platform when it started
  const float L=Y1-Y0,Mid=(Y0+Y1)*.5f;Solid(FVector(X0,Mid,84),FVector(86,L,168),0,TEXT("Wood"));Solid(FVector(X0,Mid,314),FVector(86,L,292),0,TEXT("Wood"));FTurn T(*this,FVector(X0,Mid,0),90);FOwn Own(*this,FVector::ZeroVector);const float H=L*.5f;
  static const TCHAR* Big[]={TEXT("lockers"),TEXT("filing"),TEXT("shelf_grey"),TEXT("bench_red"),TEXT("table"),TEXT("trolley"),TEXT("cabinet_wide")};float X=-H+8;int k=Kind;
  while(X<H-40){const TCHAR* N=Big[k++%7];const FVector S=PropSize(N);const bool Side=S.Z>150&&k%2;const float W=Side?S.Z:S.X;if(X+W>H+34){if(X>H-90)break;X+=20;if(k>Kind+14)break;continue;}
   if(Side)Model(N,FVector(X+W,R.FRandRange(-8,8),S.X*.5f),0,1,Worn(),FRotator(90,0,0));else Model(N,FVector(X+W*.5f,R.FRandRange(-10,10),0),R.FRandRange(-9,9)+(k%2?180:0),1,Worn());
   if(S.Z<140||Side)Model(k%2?TEXT("chair"):TEXT("crate_b"),FVector(X+W*.5f,R.FRandRange(-12,12),(Side?S.X:S.Z)-3),R.FRandRange(0,180),1,Worn(),FRotator(R.FRandRange(-8,8),0,k%2?R.FRandRange(60,110):0));X+=W+5;}
  for(int s:{-1,1})for(int i=0;i<3;i++){const float W=FMath::Min(L*.9f,R.FRandRange(190,280));Box(TWood,FVector(R.FRandRange(-.5f,.5f)*(L-W),s*46,40+i*42+R.FRandRange(-8,8)),FVector(W,4,R.FRandRange(14,20)),Shade(FColor(140,116,84),.6f),140,FRotator(R.FRandRange(-10,10),0,s*R.FRandRange(-4,4)));}
  Drop(LSplinter,FVector(0,-90,.6f));Drop(LSplinter,FVector(-60,90,.6f));Stain(GBlood,FVector(40,-110,0),170,130,R.FRandRange(0,90),Gore);Stain(GDrag,FVector(-50,120,0),100,220,10,Gore);
 }
 // Two desks and what was stacked on them: up onto the desk, up onto the boxes, and over. There is a gap between them for whoever would rather walk.
 void Stand(float X,float Y0,float Y1){
  TGuardValue<int> G(Band,1);const float A=Y0+100,B=Y1-100;
  for(float Y:{A,B}){Model(TEXT("desk_steel"),FVector(X,Y,0),90,1,FColor(206,204,196));Deck(FVector(X,Y,39.4f),FVector(94,198,78.8f),TEXT("Metal"));
   for(int s:{-1,1})Field->Hops.Add({At(FVector(X+s*100,Y+(Y==A?45:-45),0)),At(FVector(X,Y+(Y==A?45:-45),79)),0,false});}
  Model(TEXT("crate_b"),FVector(X+4,A-36,78.8f),0,1,FColor(214,206,192));Deck(FVector(X+4,A-36,102),FVector(53,116,46.4f),TEXT("Wood"));
  Model(TEXT("crate_army"),FVector(X-2,B+54,78.8f),86,1,FColor(210,206,196));Deck(FVector(X-2,B+54,93.8f),FVector(54,82,30),TEXT("Wood"),0);
  FOwn Own(*this,FVector(X,A,0));Model(TEXT("cans"),FVector(X+20,A+62,78.8f),40,.9f,Worn());Model(TEXT("medkit"),FVector(X-18,B-60,78.8f),70,1,Worn());for(int k=0;k<4;k++)Box(TPlaster,FVector(X+R.FRandRange(-30,30),(k%2?A+40:B-30)+R.FRandRange(-30,30),79.4f),FVector(21,29,.5f),Shade(FColor(190,184,164),.75f),60,FRotator(0,R.FRandRange(0,180),0));
  Model(TEXT("chair"),FVector(X-92,A-50,18),R.FRandRange(0,180),1,Worn(),FRotator(0,0,88));Drop(LPaper,FVector(X-70,B,.6f));Drop(LPaper,FVector(X+80,A,.6f));Drop(LSplinter,FVector(X+70,B+30,.6f));Stain(GBlood,FVector(X+110,A+10,0),170,130,R.FRandRange(0,90),Gore);Stain(GDrag,FVector(X-120,B-60,0),100,220,80,Gore);
 }

 // ---- places people made -------------------------------------------------------------------------------
 void Bed_(FVector P,float Yaw,int Kind){FTurn T(*this,P,Yaw);FOwn Own(*this,FVector::ZeroVector);static const FColor Rugs[]={FColor(92,60,52),FColor(62,78,92),FColor(98,92,60),FColor(76,64,88)};
  Soft(TCloth,FVector(0,0,0),FVector(76,182,13),Shade(FColor(138,128,108),.6f),FRotator(0,R.FRandRange(-3,3),0),.35f,.06f);Soft(TCloth,FVector(4,-20,9),FVector(82,116,10),Shade(Rugs[Kind&3],.7f),FRotator(0,R.FRandRange(-14,14),0),.5f,.2f);Soft(TCloth,FVector(0,72,10),FVector(50,30,11),Shade(FColor(160,152,132),.7f),FRotator(0,R.FRandRange(-10,10),0));if(Kind&1)Stain(GBlood,FVector(10,-110,0),90,120,20,Gore);}
 void Kiosk(FVector P,float Yaw,const TCHAR* Name,FColor C,bool News){ // open to both sides, 330 x 190
  FTurn T(*this,P,Yaw);Solid(FVector(0,0,132),FVector(336,196,264),0,TEXT("Metal"));TGuardValue<int> G(Band,1);FOwn Own(*this,FVector::ZeroVector);const FColor Dim=Mix(C,.55f);
  Box(TWood,FVector(0,0,8),FVector(330,191.6f,16),FColor(60,54,46),160);Box(TRust,FVector(0,0,252),FVector(350,212,10),Dim,170);Box(TRust,FVector(0,0,262),FVector(300,160,12),Mix(C,.4f),170);
  for(int a:{-1,1})for(int b:{-1,1})Box(TRust,FVector(a*161,b*91,130),FVector(12,12,236),C,150);
  for(int a:{-1,1}){Box(TWood,FVector(a*160,0,62),FVector(6,176,96),C,150);for(int k=0;k<5;k++)Box(TWood,FVector(a*164,-68+k*34,62),FVector(3,28,84),Dim,130);Box(TWood,FVector(a*160,0,170),FVector(4,170,116),Mix(C,.6f),150);{FTurn W(*this,FVector(a*165,0,0),a>0?90:-90);Poster(FVector(0,-2,160),0,News?4:6,.56f);}}
  for(int b:{-1,1}){FTurn W(*this,FVector(0,b*91.f,0),b<0?0:180);Box(TWood,FVector(0,0,54),FVector(310,8,100),C,150);for(int k=0;k<6;k++)Box(TWood,FVector(-128+k*51,-5,54),FVector(44,2,84),Dim,130);Box(TWood,FVector(0,-10,106),FVector(318,34,5),FColor(110,88,62),140);Box(TMetal,FVector(0,-8,232),FVector(322,8,30),Enamel,200);Words(FVector(0,-12.6f,232),Name,20,FColor(232,206,140));
   if(b<0){for(int k=0;k<9;k++)Box(TRust,FVector(-79,-4,212-k*11.5f),FVector(146,3,10.6f),Shade(FColor(110,116,108),.85f),130,FRotator(0,0,10));Grime(GArt+AStayLit,-78,166,120,70,FColor(200,150,70),7);}
   for(int k=0;k<5;k++)if(R.FRand()<.6f){if(News)Box(TPlaster,FVector(-120+k*58,-10,111+R.FRandRange(0,3)),FVector(30,24,5),Shade(FColor(176,170,150),.7f),60,FRotator(0,R.FRandRange(-20,20),0));else Model(k%2?TEXT("bottles"):TEXT("cans"),FVector(-120+k*58,-10,108),R.FRandRange(0,360),.8f,Worn());}
   Grime(GRust,R.FRandRange(-90,90),60,150,110,Rusty,8);Drop(LPaper,FVector(R.FRandRange(-120,120),-70,.6f));Drop(LShard,FVector(R.FRandRange(-120,120),-60,.6f));}
  Model(TEXT("shelf_grey"),FVector(-60,30,16),0,.95f,Worn());Model(TEXT("shelf_grey"),FVector(70,30,16),180,.95f,Worn());
 }
 void Fixtures(){
  // Island: over the middle, clear of both stairs. Every third one or so is dead; the failing ones stand between.
  struct FLum {float X;int S;};
  for(const FLum& L:{FLum{-3130,0},{-2660,1},{-2340,3},{-1180,2},{-650,0},{-150,1},{350,0},{850,2},{1980,1},{2480,0},{2860,2}})Lum(FVector(L.X,200,398),L.S);
  for(const FLum& L:{FLum{-3000,1},{-2500,0},{-1980,2},{-1500,3},{-1000,1},{-500,0},{0,2},{500,0},{960,1},{1450,0},{2640,2},{3100,0}})Lum(FVector(L.X,-1010,398),L.S,FColor(226,226,200));
  for(const FLum& L:{FLum{-3050,0},{-2620,1},{-2100,0},{-1720,2},{-560,1},{-100,0},{400,2},{900,3},{1450,1},{1900,0},{2380,2}})Lum(FVector(L.X,1900,398),L.S,FColor(196,218,232));
  // What the tubes throw about between the beams. Without it whoever stands under a dead one is only a hole in the picture.
  for(const FVector& P:{FVector(-2250,-560,325),FVector(-450,-560,325),FVector(1450,-560,325),FVector(-2500,1250,230),FVector(-700,1250,230),FVector(1500,1250,230),FVector(2950,480,300)}){auto L=Light(P,FColor(150,176,178),2600,5200,.1f);L->SetCastShadows(false);L->SetSpecularScale(.1f);}
  // Red at every stair, door and opening: the way to somewhere is never dark.
  for(const FVector& P:{FVector(-1000,South+3,262),FVector(-2150,South+3,316)})Exitlamp(P,180);for(const FVector& P:{FVector(-2400,North-3,262),FVector(2000,North-3,262)})Exitlamp(P,0);Exitlamp(FVector(East-3,300,262),90);
 }

 void Isle(){
  Hang(FVector(-3050,-20,336),90,TEXT("TICKET HALL"),TEXT("STREET  LOCKERS  LOST PROPERTY"),{});Hang(FVector(-2380,560,338),90,TEXT("PLATFORMS 2 AND 3"),TEXT("GASWORKS   OPERA   PARADE"),{Cross()});Hang(FVector(-1330,200,330),90,TEXT("TICKETS UPSTAIRS"),TEXT("PLATFORMS 1 AND 4 OVER THE BRIDGE"),{Harbor(),NorthL()},9);
  Hang(FVector(-560,-60,344),90,TEXT("PLATFORM 2"),TEXT("PARADE  VIA TANNERY"),{Cross()});Hang(FVector(-560,520,344),90,TEXT("PLATFORM 3"),TEXT("GASWORKS  VIA OPERA"),{Cross()});Hang(FVector(1010,200,334),90,TEXT("TICKETS UPSTAIRS"),TEXT("PLATFORMS 1 AND 4 OVER THE BRIDGE"),{Harbor(),NorthL()});
  Hang(FVector(2260,540,338),90,TEXT("PLATFORM 3"),TEXT("GASWORKS  VIA OPERA"),{Cross()},14);Hang(FVector(2900,120,338),90,TEXT("STAFF ONLY"),TEXT("SIGNAL ROOM"),{});
  Departures(FVector(-980,200,352),90);Clock_(FVector(420,200,352),90,11,58);
  // News on the way in, coffee on the way out.
  Kiosk(FVector(-2650,190,0),0,TEXT("HARROW NEWS"),FColor(48,84,66),true);Kiosk(FVector(2330,200,0),0,TEXT("COFFEE  SANDWICHES"),FColor(122,54,42),false);
  for(const FVector& P:{FVector(-1240,-96,0),FVector(-1240,496,0)}){Seat(P,P.Y>200?180:0,P.Y>200);}Seat(FVector(450,-96,0),0);Seat(FVector(1960,496,0),180,true);Seat(FVector(-2150,-96,0),0);
  Litterbin(FVector(-1450,-60,0));Litterbin(FVector(650,520,0),true);Litterbin(FVector(2060,-50,0));Litterbin(FVector(-2860,-60,0),true);
  // The last stand on this platform: a line across the middle, a fire behind it, and a way left open on each side.
  Stand(850,-60,460);BurnBarrel(FVector(610,110,0),true);{TGuardValue<int> G(Band,1);Bed_(FVector(690,330,0),84,0);Model(TEXT("crate_army_open"),FVector(600,410,0),20,1,Worn());Model(TEXT("radio"),FVector(760,20,0),60,.8f,Worn());Model(TEXT("cans"),FVector(640,200,0),30,1,Worn());}Noise(FAtmosphere::Radio,FVector(760,20,60));Stain(GSoot,FVector(610,110,0),260,240,30,FColor(14,12,11));
  // Someone counted the days on the stair wall, then stopped.
  Festoon(FVector(600,-130,392),FVector(1100,-130,380),FColor(255,190,110),11);
  // Queue for a train that never opened its doors: luggage in a line to the edge.
  for(int k=0;k<5;k++)Bags(FVector(-1880+k*96,-262+(k%2)*24,0),k*37,k);Bags(FVector(-700,640,0),20,2);Bags(FVector(1500,650,0),120,1);Bags(FVector(2700,-240,0),70,3);Bags(FVector(-3060,300,0),15,0);
  {TGuardValue<int> G(Band,1);Prop(TEXT("trolley"),FVector(-1690,410,0),0,1,Worn());Model(TEXT("suitcase"),FVector(-1700,406,40),10,.9f,Worn());Model(TEXT("wheelchair"),FVector(1620,-210,0),-60,1,Worn());Model(TEXT("wetfloor"),FVector(-420,660,0),30,1);Model(TEXT("wetfloor"),FVector(2920,-120,24),30,1,FColor::White,FRotator(0,0,84));}
  Shroud(FVector(1930,-220,0),80);Skeleton(FVector(3020,560,.6f),130);Skeleton(FVector(-2020,640,.6f),20);
  // The guard's last line, in front of the signal room.
  Sandbags(FVector(3010,40,0),90,230);Sandbags(FVector(2890,560,0),90,250);{TGuardValue<int> G(Band,1);Prop(TEXT("floodlight"),FVector(3120,-30,0),200,1.4f,Worn());Model(TEXT("ammo_tin"),FVector(3070,60,0),20);Model(TEXT("ammo_tin"),FVector(3076,86,0),-30);Model(TEXT("crate_army"),FVector(3090,520,0),10,1,Worn());}
  for(int k=0;k<9;k++){FOwn Own(*this,FVector(2800+k*7,k*31,0));const FVector Q(2960+R.FRandRange(-70,70),40+R.FRandRange(-90,90),1);Tube(TMetal,Q,Q+FVector(4,2,0),.9f,.9f,5,FColor(196,150,70));}
  Lantern(FVector(-3190,60,0),true,2600);Lantern(FVector(1880,650,0),false);
  Fallen(FVector(-1700,-230,0),12,180,130);Fallen(FVector(1480,-240,0),70,200,120);Fallen(FVector(560,640,0),-20,190,120);Fallen(FVector(-2440,650,0),30,180,110);Fallen(FVector(2560,640,0),0,190,120);
  Seep(FVector(-2080,-60,0),120,14);Seep(FVector(1700,620,0),160,18);Seep(FVector(2780,-90,0),110,12);for(const FVector& P:{FVector(-2080,-60,0),FVector(1700,620,0),FVector(2780,-90,0)})Noise(FAtmosphere::Drip,P);
  for(int k=0;k<6;k++){const float X=-2900+k*1000;Cable(FVector(X,-130,421),FVector(X+500,-130,421),k%2?56:22);Cable(FVector(X+500,530,421),FVector(X+1000,530,421),k%3?18:70,1.4f);}
  for(const FVector& P:{FVector(-3000,200,0),FVector(-1000,-240,0),FVector(700,640,0),FVector(2000,-200,0),FVector(3150,300,0),FVector(2600,640,0)})Check(P);
  Cache(FVector(2960,430,0),0,1);
 }
 void One(){ // platform 1, Harbor Line
  const float W=South;
  Hang(FVector(-2700,-960,338),90,TEXT("PLATFORM 1"),TEXT("GULL ISLAND  VIA FISH MARKET"),{Harbor()});Hang(FVector(-1190,-960,338),90,TEXT("PLATFORM 1"),TEXT("NAVY YARD  VIA CUSTOMS"),{Harbor()},11);Hang(FVector(720,-960,338),90,TEXT("PLATFORM 1"),TEXT("GULL ISLAND  VIA FISH MARKET"),{Harbor()});Hang(FVector(1560,-1010,336),90,TEXT("TICKETS UPSTAIRS"),TEXT("PLATFORMS 2, 3 AND 4"),{Cross(),NorthL()});
  // Pilasters stand at 100+500k along both walls. Whatever is flat on the tiles goes between them.
  int K=0;for(float X:{-3165.f,-3022.f,-160.f,-10.f,3198.f}){Poster(FVector(X,W+1,152),180,(K*3+1)%8+(K%4==2?8:0));K++;}
  for(float X:{-2650.f,-1650.f,-650.f,850.f,1350.f,2850.f}){FTurn T(*this,FVector(X,W,0),180);FOwn Own(*this,FVector::ZeroVector);Tablet(0,172,Oxblood,TEXT("HARROW ST"));}
  Routes(FVector(-1232,W+1,150),180);Routes(FVector(2460,W+1,150),180);Missing(FVector(1664,W+1,190),180,2);
  // Seats and machines along the wall; Seat has its back to -Y already.
  for(float X:{-2820.f,-560.f,820.f,2820.f})Seat(FVector(X,W+36,0),0,X>2000);Vend(FVector(-2452,W+42,0),0,FColor(52,86,104),TEXT("CRISPS"));Vend(FVector(1106,W+48,0),-3,FColor(146,44,36),TEXT("POLLY POP"));
  Thing(TEXT("payphone_wall"),FVector(-1961,W+20,PropSizes().Contains(TEXT("payphone_wall"))?98:96),0,FVector(0,0,0),nullptr,[&](){Model(TEXT("payphone"),FVector::ZeroVector,0,1,Worn());});{FTurn T(*this,FVector(-267.5f,W+10.4f,92),0);FOwn Own(*this,FVector::ZeroVector);HoseBox(FVector::ZeroVector,0,Worn());}
  Litterbin(FVector(-3020,W+40,0));Litterbin(FVector(960,W+44,0),true);Litterbin(FVector(2560,W+40,0));
  // Families waited here for the all clear: beds along the tiles, a washing line, a name for every place.
  Bed_(FVector(-1960,W+106,0),0,0);Bed_(FVector(-1860,W+106,0),2,1);Bed_(FVector(-1640,W+106,0),-3,2);Bed_(FVector(-1540,W+106,0),4,3);Bags(FVector(-1740,W+60,0),0,1);Lantern(FVector(-1750,W+130,0));
  Wreckline(-1250,W+10,-1010,1);{FTurn T(*this,FVector(-1590,W,0),180);Grime(GArt+ATally,0,62,170,100,FColor(34,32,30),5);}
  Festoon(FVector(-1900,-880,360),FVector(-1420,-880,352),FColor(255,186,106),9,false);
  for(int k=0;k<4;k++){const float X=-1840+k*96;Drape(TCloth,5,6,[&](int i,int j){return FVector(X+i*13,-880+FMath::Sin(i*.9+k)*3+j*.6,316-j*11);},k%2?FColor(120,112,96):FColor(84,92,110),120);Drape(TCloth,5,6,[&](int i,int j){return FVector(X+65-i*13,-880.6+FMath::Sin((5-i)*.9+k)*3+j*.6,316-j*11);},k%2?FColor(120,112,96):FColor(84,92,110),120);}
  // The stair at 1700 was the way out until the street came down.
  {FTurn T(*this,FVector(1390,W,0),180);Grime(GArt+ANoExit,0,374,250,120,Gore,5);}Shroud(FVector(1330,W+130,0),86);Shroud(FVector(1330,W+206,0),94);Bags(FVector(2440,-1080,0),50,2);Bags(FVector(340,-1010,0),20,3);Bags(FVector(3080,-1140,0),-30,0);
  {TGuardValue<int> G(Band,1);Prop(TEXT("barrier_striped"),FVector(2480,-960,0),70,1,Worn());Model(TEXT("barrier"),FVector(-3085,-1110,0),80,1,Worn());Solid(FVector(-3085,-1110,50),FVector(50,150,100),0,TEXT("Metal"));}
  Skeleton(FVector(-300,-1150,.6f),200);Skeleton(FVector(2960,-1190,.6f),0);Stain(GDrag,FVector(-900,-1000,0),120,300,80,Gore);Stain(GDrag,FVector(-660,-960,0),120,300,96,Gore);Stain(GBlood,FVector(-420,-950,0),240,190,0,Gore);
  Fallen(FVector(150,-1130,0),6,210,140);Fallen(FVector(-2400,-1000,0),60,190,120);Fallen(FVector(2700,-1130,0),-14,200,130);Seep(FVector(560,-1080,0),140,15);Seep(FVector(-3060,-900,0),110,10);Noise(FAtmosphere::Drip,FVector(560,-1080,0));Noise(FAtmosphere::Creak,FVector(150,-1130,440));Noise(FAtmosphere::Flies,FVector(1330,-1100,40));
  for(int k=0;k<5;k++)Cable(FVector(-2900+k*1000,-860,421),FVector(-2400+k*1000,-860,421),k%2?18:64);
  for(const FVector& P:{FVector(-3100,-1000,0),FVector(-1700,-960,0),FVector(-300,-1000,0),FVector(1000,-1050,0),FVector(2500,-820,0),FVector(3150,-900,0)})Check(P);
  Cache(FVector(2940,-1130,0),2,1);
 }
 void Four(){ // platform 4, North Line
  const float W=North;
  Hang(FVector(-2900,1900,338),90,TEXT("PLATFORM 4"),TEXT("BLACKRIDGE  VIA RESERVOIR"),{NorthL()});Hang(FVector(-820,1800,336),90,TEXT("TICKETS UPSTAIRS"),TEXT("PLATFORMS 1, 2 AND 3"),{Harbor(),Cross()});Hang(FVector(560,1900,338),90,TEXT("PLATFORM 4"),TEXT("BLACKRIDGE  VIA RESERVOIR"),{NorthL()},12);Hang(FVector(1700,1900,338),90,TEXT("PLATFORM 4"),TEXT("BLACKRIDGE  VIA RESERVOIR"),{NorthL()});
  int K=0;for(float X:{-3180.f,-3035.f,-2055.f,-298.f,-155.f,700.f,844.f,1836.f,2200.f,2343.f}){Poster(FVector(X,W-1,152),0,(K*5+2)%8+(K%3==1?8:0));K++;}
  for(float X:{-2680.f,-650.f,350.f,1350.f,2850.f}){FTurn T(*this,FVector(X,W,0),0);FOwn Own(*this,FVector::ZeroVector);Tablet(0,172,Navy,TEXT("HARROW ST"));}
  Routes(FVector(-10,W-1,150),0);Routes(FVector(1697,W-1,150),0);Missing(FVector(-1790,W-1,190),0,4);
  Seat(FVector(-2960,W-36,0),180);Seat(FVector(-1880,W-36,0),180,true);Seat(FVector(560,W-36,0),180);Vend(FVector(-2180,W-42,0),180,FColor(52,86,104),TEXT("CRISPS"));Vend(FVector(1560,W-42,0),177,FColor(146,44,36),TEXT("POLLY POP"));Litterbin(FVector(-2740,W-40,0));Litterbin(FVector(1690,W-44,0),true);Litterbin(FVector(-600,W-40,0));
  // The dressing station: this platform took the wounded. The far beds are the ones under sheets.
  {TGuardValue<int> G(Band,1);for(int k=0;k<3;k++){const float X=-40+k*150;Model(TEXT("gurney"),FVector(X,W-106,0),90+k*3,1,Worn());Solid(FVector(X,W-106,46),FVector(66,188,92),0,TEXT("Metal"));Stain(GBlood,FVector(X+20,W-230,0),130,120,k*50,Gore);}
   Prop(TEXT("cabinet"),FVector(410,W-36,0),180,1,Worn());Model(TEXT("medkit"),FVector(400,W-40,118),150);Model(TEXT("medkit"),FVector(36,W-60,0),70);Model(TEXT("wheelchair"),FVector(330,W-200,0),30,1,Worn());}
  for(int k=0;k<4;k++)Shroud(FVector(-460+k*82,W-120,0),(k*7)%11-5);Noise(FAtmosphere::Flies,FVector(-330,W-120,40));{FTurn T(*this,FVector(330,W,0),0);Grime(GArt+AQuarantine,0,372,280,120,FColor(150,34,24),5);}Lantern(FVector(480,W-70,0),true,3000);
  // The curtain between the living and the rest hangs from the ceiling with no collider, so it only looks closed.
  for(int s:{-1,1})Drape(TCloth,14,7,[&](int i,int j){const double U=(s>0?i:14-i)/14.;return FVector(-132+FMath::Sin(U*19)*7+(s>0?.4:0),1890+U*230,408-j*50-(i%3)*4);},FColor(58,56,46),140);Tube(TRust,FVector(-132,1880,410),FVector(-132,2148,410),1.6f,1.6f,6,Rusty,false);
  // Two lines across: the first held, the second did not.
  Wreckline(1330,1890,W-10,5);Wreckline(-1660,1900,W-10,0);BurnBarrel(FVector(1180,2070,0),false);Sandbags(FVector(860,1880,0),90,200);Bed_(FVector(960,W-106,0),180,1);Bed_(FVector(1070,W-106,0),183,2);
  {FTurn T(*this,FVector(1000,W,0),0);Grime(GArt+AStayLit,0,190,180,110,FColor(214,150,60),1.8f);}{FTurn T(*this,FVector(-1760,W,0),0);Grime(GArt+AHelp,0,372,200,116,Gore,5);}
  // The depot, and the lamp over it that shows from down the platform whether it is open.
  Depot(FVector(2790,1930,0),0,TEXT("HARROW STREET"));{const FVector P(2790,1900,400);Tube(TMetal,P+FVector(0,0,8),FVector(P.X,P.Y,Lid),2,2,6,Enamel,false);Tube(TRust,P,P+FVector(0,0,10),9,6,10,FColor(60,60,54));Tube(TGlass,P-FVector(0,0,14),P,5,8,10,FColor(80,90,80));
   auto L=Light(P-FVector(0,0,30),FColor(255,40,24),1500,2400,1.2f);if(!Blind&&!Baking()&&Air.IsValid()){L->SetMobility(EComponentMobility::Movable);TWeakObjectPtr<UPointLightComponent> Wl(L);Air->Live.Add([Wl](AField* S,const FVector&,float){if(!Wl.IsValid())return;const bool Open=S->DepotOpen();Wl->SetLightColor(Open?FLinearColor(.1f,1,.3f):FLinearColor(1,.08f,.03f));Wl->SetIntensity((Open?7600.f:2200.f)*(.35f+.65f*FMath::Pow(FMath::Max(0.f,FMath::Sin(S->GetWorld()->GetTimeSeconds()*2.4f)),2.f)));});}}
  Pointer(FVector(1880,1660,0),Field->Depot,TEXT("DEPOT"));Bags(FVector(2260,2050,0),30,1);Bags(FVector(-2560,1700,0),70,2);Bags(FVector(-1300,1800,0),10,3);
  Skeleton(FVector(-3000,1760,.6f),60);Skeleton(FVector(1500,1700,.6f),250);Stain(GDrag,FVector(1500,1820,0),130,320,60,Gore);Stain(GDrag,FVector(-1480,1790,0),110,280,85,Gore);
  Fallen(FVector(-2300,1960,0),20,180,120);Fallen(FVector(760,1960,0),0,190,130);Fallen(FVector(-900,1700,0),80,120,170);Seep(FVector(-2020,1850,0),130,14);Seep(FVector(1960,1880,0),120,12);Noise(FAtmosphere::Drip,FVector(-2020,1850,0));Noise(FAtmosphere::Creak,FVector(760,1960,440));
  for(int k=0;k<6;k++)Cable(FVector(-2900+k*1000,1740,421),FVector(-2400+k*1000,1740,421),k%2?60:20);
  for(const FVector& P:{FVector(-3150,1850,0),FVector(-2400,2050,0),FVector(-1300,1720,0),FVector(100,1840,0),FVector(1000,1820,0),FVector(2000,2050,0),FVector(3150,1850,0)})Check(P);
  Cache(FVector(1000,1980,0),2,2);
 }
 // The bed of tracks 2 and 3. Track 2 is always clear, for the night train; what lies about is on track 3. Every line of posts can be crossed.
 void Rails_(){
  const float Z=Bed;FTurn T(*this,FVector(0,0,Z),0);
  // A flat wagon of sleepers and rail that the night gang never finished unloading.
  {FTurn W(*this,FVector(1860,TrackC,0),0);Deck(FVector(0,0,40.5f),FVector(640,216,81),TEXT("Metal"));Solid(FVector(-37,-1,115),FVector(250,196,68),0,TEXT("Wood"));
   // Up on to the bed at both ends and from the clear track.
   for(const auto& P:{FVector4(-395,0,-285,0),FVector4(395,0,265,0),FVector4(115,-175,115,-75)})Field->Hops.Add({At(FVector(P.X,P.Y,0)),At(FVector(P.Z,P.W,81)),0,false});TGuardValue<int> G(Band,1);FOwn Own(*this,FVector::ZeroVector);Box(TRust,FVector(0,0,74),FVector(640,216,14),FColor(86,66,46),170);for(int s:{-1,1})Box(TRust,FVector(0,s*96,60),FVector(640,12,26),FColor(70,54,40),170);
   for(int a:{-1,1})for(int e:{-1,1}){const FVector Q(a*215+e*52,0,41);Tube(TMetal,Q-FVector(0,84,0),Q+FVector(0,84,0),6,6,8,FColor(60,56,50),false);for(int s:{-1,1}){Tube(TRust,Q+FVector(0,s*66,0),Q+FVector(0,s*76,0),27,27,20,FColor(84,70,58));Tube(TRust,Q+FVector(0,s*76,0),Q+FVector(0,s*66,0),26,27,20,FColor(60,50,42));}}
   for(int r=0;r<4;r++)for(int k=0;k<8-r;k++)Box(TWood,FVector(-40+(r%2)*6,-88+r*11+k*25,90+r*17),FVector(R.FRandRange(236,256),22,15),Shade(FColor(74,62,50),.6f),150,FRotator(0,R.FRandRange(-2,2),0));
   for(int k=0;k<5;k++)Box(TRust,FVector(196,-70+k*30,88),FVector(230,7,13),Shade(FColor(120,78,52),.7f),150,FRotator(0,R.FRandRange(-1,1),0));for(int e:{-1,1})Tube(TRust,FVector(e*320,0,66),FVector(e*346,0,66),9,12,10,FColor(60,52,44));
   Model(TEXT("toolbox"),FVector(-240,40,81),20,1,Worn());Model(TEXT("sledge"),FVector(-230,-40,86),30,1,Worn(),FRotator(90,0,0));Prop(TEXT("crate_a"),FVector(-230,-70,81),80,1,Worn(),TEXT("Wood"));}
  Lantern(FVector(1470,1400,0),true,2600);
  // Sleepers thrown across track 3 and, further on, track 2.
  const auto Stack=[&](FVector P,float Yaw,int N){Solid(P+FVector(0,0,N*8.5f),FVector(250,128,N*17),Yaw,TEXT("Wood"));FTurn S(*this,P,Yaw);FOwn Own(*this,FVector::ZeroVector);for(int r=0;r<N;r++)for(int k=0;k<5;k++)if(r%2)Box(TWood,FVector(-100+k*50,0,8+r*17),FVector(24,128,15),Shade(FColor(74,62,50),.6f),150,FRotator(0,R.FRandRange(-3,3),0));else Box(TWood,FVector(0,-52+k*26,8+r*17),FVector(250,22,15),Shade(FColor(74,62,50),.6f),150,FRotator(0,R.FRandRange(-2,2),0));};
  Stack(FVector(-1950,TrackC+40,0),4,6);Stack(FVector(-2850,TrackB-20,0),-5,5);Stack(FVector(1180,TrackC+30,0),82,6);Stack(FVector(2830,TrackC+40,0),12,7);
  for(int k=0;k<4;k++){FOwn Own(*this,FVector(-1700+k*60,0,0));Box(TWood,FVector(-1660+k*66,TrackC-20+R.FRandRange(-50,50),12+k*3),FVector(250,22,15),Shade(FColor(74,62,50),.6f),150,FRotator(R.FRandRange(-3,3),60+R.FRandRange(-30,30),0));}
  // Red and one amber signal: the posts carry them, so the tunnel ends are told apart from the middle.
  for(const FVector& P:{FVector(-3130,1130,0),FVector(3130,1220,0)}){const bool Up=P.X>0;FTurn S(*this,P,Up?-90:90);Solid(FVector(0,0,125),FVector(14,14,250),0,TEXT("Metal"));Light(FVector(0,-60,236),Alarm,1300,5200,1.1f);
   if(PropSizes().Contains(TEXT("signal_head"))){Model(TEXT("signal_head"),FVector::ZeroVector,180,1,Worn());Tube(TGlow,FVector(0,-5,227),FVector(0,-9,227),8.5f,8.5f,14,FColor(230,36,20));continue;}
   Tube(TRust,FVector(0,0,0),FVector(0,0,250),5,5,8,FColor(70,72,66),false);Box(TRust,FVector(0,0,262),FVector(32,24,96),FColor(36,38,36),150);
   for(int k=0;k<3;k++){const bool Lit=k==2;Tube(TRust,FVector(0,-12,290-k*28),FVector(0,-26,291-k*28),11,11,12,FColor(28,30,28),false);Tube(Lit?TGlow:TGlass,FVector(0,-12,290-k*28),FVector(0,-14,290-k*28),9,9,14,Lit?FColor(230,36,20):k?FColor(60,44,14):FColor(14,40,24));}}
  Exitlamp(FVector(-2700,IsleEdge+1,84),180,false);Exitlamp(FVector(860,NorthEdge-1,84),0);
  for(const auto& V:{FVector4(-2300,960,420,240),FVector4(-900,1390,520,230),FVector4(300,960,460,250),FVector4(1500,980,520,240),FVector4(2700,1400,480,260)})Stain(GPuddle,FVector(V.X,V.Y,1),V.Z,V.W,4,FColor(22,24,20));
  {FOwn Own(*this,FVector(7,0,0));Strew({-3200,790,3200,1130},1,46,{LPaper,LCans,LRubble,LPaper,LSplinter,LBone});Strew({-3200,1220,3200,1560},1,46,{LPaper,LCans,LRubble,LRubble,LSplinter,LShard});}
  Skeleton(FVector(-1200,1290,1),40);Skeleton(FVector(860,1270,1),160);Skeleton(FVector(2420,1250,1),-20);Bags(FVector(-80,1240,0),40,1);Bags(FVector(1340,1220,0),-20,2);
  {FTurn W(*this,FVector(-2650,IsleEdge+.5f,0),180);Grime(GArt+ARun,0,64,170,90,Gore,1.6f);}{FTurn W(*this,FVector(1500,NorthEdge-1,0),0);Grime(GArt+AGod,0,64,200,90,FColor(30,28,26),1.6f);}{FTurn W(*this,FVector(-100,NorthEdge-1,0),0);Grime(GClaw,0,70,200,100,Gore,1.6f);}
  Noise(FAtmosphere::Drip,FVector(-900,1390,0));Noise(FAtmosphere::Drip,FVector(1500,980,0));Noise(FAtmosphere::Creak,FVector(1860,TrackC,90));
  for(const FVector& P:{FVector(-3150,950,0),FVector(-2300,1000,0),FVector(-900,1000,0),FVector(300,1000,0),FVector(1500,1000,0),FVector(3150,1400,0)})Check(P);
 }
 // The one line still running stops at platform 3. From the crate, from both stairs and from the concourse the signs and the arrows
 // on the floor lead to it, and a map of the line stands near the crate and beside the stairs of the outer platforms.
 void NightLine(){
  const auto Case=[&](FVector P,float Yaw){FTurn T(*this,P,Yaw);Solid(FVector(0,0,148),FVector(500,30,296),0,TEXT("Metal"));};Case(FVector(0,-150,0),180);Case(FVector(1395,South+16,0),180);Case(FVector(-590,North-16,0),0);
  FOwn Own(*this,FVector(9,955,0));const TCHAR *Name=TEXT("NIGHT LINE"),*To=TEXT("PLATFORM 3");
  LineMap(FVector(0,-136,166),180,0);LineMap(FVector(1395,South+30,166),180,0,false);LineMap(FVector(-590,North-30,166),0,0,false);
  {FTurn T(*this,FVector(0,-165,0),0);Box(TWood,FVector(0,-2,166),FVector(496,5,270),FColor(66,54,42),190);Quad(TWood,FVector(-240,28.2f,40),FVector(240,28.2f,40),FVector(240,28.2f,292),FVector(-240,28.2f,292),FColor(66,54,42),190);for(int e:{-1,0,1})Box(TRust,FVector(e*236,2,150),FVector(12,16,300),FColor(58,78,68),150);Words(FVector(0,-5.5f,190),Name,38,FColor(206,160,52),0,SPaint);Words(FVector(0,-5.5f,140),TEXT("THIS PLATFORM  OTHER SIDE"),15,FColor(214,206,184),0,SPaint);}
  // Hung across the platform: the arrow points at the track from either side.
  for(float X:{-2840.f,-960.f,560.f,1960.f})HangSign(FVector(X,210,316),90,Name,To,Lid-316,1);
  // Along the edge, facing whoever comes from the crate: here.
  for(float X:{-1350.f,-150.f,1240.f})HangSign(FVector(X,672,312),0,Name,TEXT("TRAINS STOP HERE"),Lid-312,-2,true,24);
  // From the outer platforms it is up the stairs and over the bridge, then down again.
  HangSign(FVector(980,-970,316),90,Name,TEXT("UPSTAIRS  PLATFORM 3"),Lid-316,2);HangSign(FVector(-420,1800,316),90,Name,TEXT("UPSTAIRS  PLATFORM 3"),Lid-316,2);
  HangSign(FVector(1960,200,Mezz+248),90,Name,To,MezzLid-Mezz-248,-2);HangSign(FVector(-2350,200,Mezz+248),90,Name,To,MezzLid-Mezz-248,-2);
  // Paint on the floor, worn by the feet that followed it.
  for(float X:{-1000.f,-420.f,300.f,1240.f})for(int k=0;k<3;k++){const float Y=330+k*130;const FColor C=Shade(FColor(206,160,52),.62f,.86f);const FVector Up(0,0,1);Facet(TPlaster,FVector(X-9,Y,.7f),FVector(X+9,Y,.7f),FVector(X+9,Y+52,.7f),FVector(X-9,Y+52,.7f),Up,C,90);Facet(TPlaster,FVector(X-34,Y+44,.7f),FVector(X+34,Y+44,.7f),FVector(X,Y+88,.7f),FVector(X,Y+88,.7f),Up,C,90);}
 }
 void Dressing(){
  // Dust, damp and what was dropped, over everything; thicker toward the tunnels.
  {FOwn Own(*this,FVector(3,1,0));struct FRun {FTownRect A;int N;};
   for(const FRun& Q:{FRun{{-3250,-330,3250,730},64},FRun{{-3250,-1240,3250,-700},52},FRun{{-3250,1620,3250,2120},52}}){
    for(int k=0;k<Q.N;k++){const FVector P(R.FRandRange(Q.A.X0+90,Q.A.X1-90),R.FRandRange(Q.A.Y0+70,Q.A.Y1-70),0);const float K=R.FRand(),S=R.FRandRange(150,360);if(K<.42f)Stain(GDirt,P,S*1.3f,S,R.FRandRange(0,360),K<.2f?FColor(120,112,96):Soil);else if(K<.62f)Stain(FVector2D(P.X+650,P.Y-80).Size()<420?GDirt:GPuddle,P,S,S*.6f,R.FRandRange(0,360),FColor(24,26,24));else if(K<.72f)Stain(GBlood,P,S*.7f,S*.6f,R.FRandRange(0,360),Gore);else if(K<.82f)Stain(GDrag,P,100,S,R.FRandRange(0,360),Gore);else if(K<.92f)Stain(GMold,P,S,S*.8f,R.FRandRange(0,360),Mould);else Stain(GRing,P,S*.6f,S*.6f,0,FColor(74,68,56));}
    Strew({Q.A.X0+60,Q.A.Y0+50,Q.A.X1-60,Q.A.Y1-50},.6f,Q.N+24,{LPaper,LPaper,LCans,LRubble,LShard,LPaper,LSplinter});}}
  Isle();One();Four();Rails_();Fixtures();NightLine();
 }
};
