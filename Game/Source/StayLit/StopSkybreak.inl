// The end of the line, under Skybreak: a bare concrete stop nobody ever finished, and the hut that keeps the snow off its stairs. Included by Ward.cpp.
//
// The hut stands between the crate and the second barracks with its mouth to the north. One straight way down: hut, eleven metres
// of stairs with a landing, platform. The train comes in from the west; the east end is walled up behind the buffers.
struct FSkyStop:FStorySets {
 static constexpr float SkyW=300,SkyDeep=800;     // clear width of the stairs, platform below the snow
 static constexpr double SkyX=-2340,SkyFoot=-2700; // centre line of the stairs, and the y of their lowest step
 const FColor SRaw=FColor(136,140,140),SCold=FColor(168,196,212),SDrift=FColor(208,218,228),SPrefab=FColor(112,124,130),SHull=FColor(150,74,40);
 static FStopLook SkyLook(){FStopLook L;L.Name=TEXT("SKYBREAK RELAY");L.Back=TEXT("PINEWOOD");L.Ahead=TEXT("END OF LINE");L.Here=3;L.Kind=2;L.Stripe=FColor(62,96,118);L.Depth=480;L.StairW=SkyW;return L;}
 static FDown SkyDown(){FDown D;D.Rise=SkyDeep;D.Wide=SkyW;D.Rest=280;return D;}
 static FTownRect SkyWell(){const FDown D=SkyDown();return Span(SkyX-SkyW*.5,SkyFoot+D.Open_(),SkyX+SkyW*.5,SkyFoot+D.Len()-4);} // the hole in the snow, all of it indoors
 // Water that came through the roof and froze on the way down a wall at y=0. Flat: beside the track, where nothing may stand out further than 28.
 void Icefall(float X,float Top,float W,float Base=0,bool Flat=false){const float K=Flat?.55f:1;
  const float Seed=X*3.1f+Top;Drape(TWater,14,12,[&](int i,int j){const double U=i/14.,V=j/12.,Side=FMath::Sin(PI*U),Wd=W*(.62+.5*FMath::Square(1-V)+.10*Rough(V*300+Seed,3,90));return FVector(X+(U-.5)*Wd,-1-K*Side*(7+20*FMath::Square(1-V)+9*Rough(U*W*2+Seed,V*160,46)),Base+(Top-Base)*V);},FColor(150,184,202),160);
  if(!Flat)Tube(TWater,FVector(X,-30,Base-2),FVector(X,-30,Base+5),W*.62f,W*.44f,18,FColor(140,172,190));if(!Flat)Stain(GFrost,FVector(X,-90,Base+.8f),W*2.2f,240,0,FColor(140,156,166));
  for(int i=0;i<9;i++){const float U=X+R.FRandRange(-.6f,.6f)*W,Y=-R.FRandRange(6,Flat?26:70);Tube(TWater,FVector(U,Y,Top+2),FVector(U,Y,Top-R.FRandRange(24,110)),R.FRandRange(3,6),.4f,6,FColor(170,198,212),false);}
 }
 void Icicles(FVector A,FVector B,int Count,float Long){for(int i=0;i<Count;i++){const FVector P=FMath::Lerp(A,B,double(R.FRand()));Tube(TWater,P,P-FVector(0,0,R.FRandRange(.2f,1.f)*Long),R.FRandRange(1.6f,4.2f),.3f,5,FColor(172,200,214),false);}}
 // Snow the wind has laid along a wall at y=0, L long: nothing solid in it.
 void Bank(float X,float L,float Out,float H,float Seed){Drape(TSnow,FMath::Max(6,int(L/40)),8,[&](int i,int j){const int N=FMath::Max(6,int(L/40));const double U=double(i)/N,V=j/8.,K=FMath::Min(1.,FMath::Min(U,1-U)*4+.1),Lump=1+.35*Rough(U*L+Seed,V*90,130);return FVector(X+(U-.5)*L,-Out*(1-V)*(.8+.3*Lump*K),-5+H*K*Lump*FMath::Pow(V,1.5));},SDrift,320);}

 // ---- on the snow ----------------------------------------------------------------------------------
 void SkyHut(){
  const FTownRect Well=SkyWell();const double South=Well.Y0-40,North=-1200,Mid=(South+North)*.5,Long=North-South,Eave=226,Ridge=456,In=SkyW*.5,Wide=In+66;
  FTurn T(*this,FVector(SkyX,0,0),0);const double Pitch=FMath::RadiansToDegrees(FMath::Atan2(Ridge-Eave,Wide)),Slope=FMath::Sqrt(FMath::Square(Ridge-Eave)+Wide*Wide);
  // What stops you: two side walls, the wall behind the well, a roof too steep to stand on, the gable, and the door that hangs beside the way in.
  for(int s:{-1,1}){Solid(FVector(s*(In+20),Mid,Eave*.5-2),FVector(40,Long,Eave+4));Hull(FVector(s*Wide*.5,Mid+20,(Eave+Ridge)*.5),FVector(Slope+8,Long+90,14),FRotator(-s*Pitch,0,0),TEXT("Metal"),false);}
  Solid(FVector(0,South+20,Ridge*.5-30),FVector(SkyW+80,40,Ridge-60));Solid(FVector(0,North-14,320),FVector(SkyW,28,140),0,TEXT("Metal"));Solid(FVector(In+170,North+22,118),FVector(306,18,236),0,TEXT("Metal"));
  Entry(FVector(0,-960,0));Check(FVector(0,-1310,0));
  FOwn Own(*this,FVector(7,-1300,0));
  // Cast walls, dark below, with the board marks still in them.
  for(int s:{-1,1})for(int o:{0,1}){FTurn W(*this,FVector(s*(In+(o?40:0)),Mid,0),(s>0)==(o>0)?90:-90);const float L=Long;for(int k=0;k<4;k++){const float A=-L*.5f+L*k/4,B=A+L/4;Quad(TConcrete,FVector(A,0,0),FVector(B,0,0),FVector(B,0,86),FVector(A,0,86),Shade(Mix(SRaw,.66f),.92f,1.06f),260);Quad(TConcrete,FVector(A,0,86),FVector(B,0,86),FVector(B,0,Eave),FVector(A,0,Eave),Shade(SRaw,.88f,1.05f),260);Box(TDark,FVector(B-1,-.3f,Eave*.5f),FVector(2,.6f,Eave),FColor(44,46,46));}
   for(int k=0;k<5;k++)Grime(k%3==0?GStreak:k%3==1?GMold:GRust,(k-2)*L/5.4f,k%3==1?60:146,R.FRandRange(150,260),k%3==1?150:170,k%3==0?Mix(Streak,1.3f):k%3==1?Mould:Mix(Rusty,.9f),1.2f);}
  {FTurn W(*this,FVector(0,South+40,0),180);Quad(TConcrete,FVector(-In,0,0),FVector(In,0,0),FVector(In,0,Eave),FVector(-In,0,Eave),SRaw,260);Facet(TMetal,FVector(-In,0,Eave),FVector(In,0,Eave),FVector(0,0,Ridge-20),FVector(0,0,Ridge-20),FVector(0,-1,0),Mix(SPrefab,.7f),200);
   Words(FVector(0,-1.2f,196),TEXT("NIGHT LINE"),34,FColor(214,150,40),0,SPaint);Arrow(FVector(0,-1.4f,140),-2,64,FColor(214,150,40));}
  {FTurn W(*this,FVector(0,South,0),0);Quad(TConcrete,FVector(-In-40,0,0),FVector(In+40,0,0),FVector(In+40,0,Eave),FVector(-In-40,0,Eave),SRaw,260);Facet(TMetal,FVector(-Wide,0,Eave),FVector(Wide,0,Eave),FVector(0,0,Ridge),FVector(0,0,Ridge),FVector(0,-1,0),SPrefab,200);Bank(0,460,170,130,3);}
  // Six frames of steel with folded sheets over them, and the snow that has not slid off yet.
  for(int s:{-1,1}){const FRotator Q(-s*Pitch,0,0);for(int k=0;k<6;k++){const double Y=South+16+(Long+24)*k/5;Box(TRust,FVector(s*(Wide*.5-6),Y,(Eave+Ridge)*.5-13),FVector(Slope,12,16),SHull,150,Q);Box(TRust,FVector(s*(In-7),Y,Eave*.5),FVector(14,14,Eave),SHull,150);}
   const double Y0=South-24,Yl=Long+108;for(int k=0;k<8;k++){const double Y=Y0+Yl*(k+.5)/8;Box(TMetal,FVector(s*Wide*.5,Y,(Eave+Ridge)*.5),FVector(Slope+6,Yl/8-1,3),Shade(SPrefab,.82f,1.06f),200,Q);for(int e:{-1,1})Box(TMetal,FVector(s*Wide*.5,Y+e*Yl/32,(Eave+Ridge)*.5)+Q.RotateVector(FVector(0,0,3)),FVector(Slope+6,7,5),Mix(SPrefab,.8f),200,Q);}
   const FVector Dn=FVector(s*Wide,0,Eave-Ridge).GetSafeNormal(),Up(-Dn.Z*s,0,FMath::Abs(Dn.X));Drape(TSnow,10,26,[&](int i,int j){const double U=i/10.,V=j/26.,Y=s>0?Y0+8+(Yl-16)*V:Y0+Yl-8-(Yl-16)*V,Edge=FMath::Min(1.,FMath::Min(FMath::Min(U,1-U)*4.5,FMath::Min(V,1-V)*9)),From=Slope*(.02+.12*Rough(Y,s*90,150)),To=Slope*(s<0?1.05:.80+.30*Rough(Y,s*40,190));
     return FVector(0,Y,Ridge)+Dn*FMath::Lerp(From,To,U)+Up*(2+Edge*((s<0?17:11)+9*Rough(U*Slope,Y,85)));},SDrift,320);
   Icicles(FVector(s*(Wide+3),Y0+20,Eave-3),FVector(s*(Wide+3),Y0+Yl-20,Eave-3),26,62);}
  // The front: gable, lit name, and the sliding door pushed back for good.
  {FTurn W(*this,FVector(0,North,0),180);Facet(TMetal,FVector(-Wide+8,0,Eave+4),FVector(Wide-8,0,Eave+4),FVector(0,0,Ridge-6),FVector(0,0,Ridge-6),FVector(0,-1,0),Mix(SPrefab,.9f),200);
   for(int s:{-1,1}){Box(TConcrete,FVector(s*(In+20),-3,Eave*.5f),FVector(44,10,Eave),Mix(SRaw,.9f),200);for(int k=0;k<7;k++)Box(TPlaster,FVector(s*(In+20),-8.6f,24+k*30),FVector(40,.8f,13),k%2?FColor(28,28,28):FColor(196,150,44),90,FRotator(s*24,0,0));}
   Box(TMetal,FVector(0,-12,274),FVector(412,18,66),SEnamel,200);for(int e:{-1,1})Box(TMetal,FVector(0,-16,274+e*35),FVector(424,26,6),SHull,150);NightMark(FVector(158,-21.6f,274),26,FColor(214,160,52),SEnamel);Words(FVector(-26,-22,276),TEXT("NIGHT LINE"),47,FColor(255,206,120),0,SLit);
   Words(FVector(0,-1.6f,332),TEXT("SKYBREAK RELAY"),19,FColor(222,226,226),0,SFresh);Grime(GRust,-90,300,90,120,Rusty,2.f);Icicles(FVector(-200,-24,240),FVector(200,-24,240),16,34);Light(FVector(0,-120,262),FColor(255,196,116),1000,5200,1.2f);
   // seen from outside the door hangs to the left of the way in
   const float Dx=-(In+170);Box(TRust,FVector(Dx*.52f,-30,246),FVector(660,8,12),FColor(84,76,68),150);for(int k=0;k<3;k++)Tube(TMetal,FVector(Dx-100+k*100,-24,250),FVector(Dx-100+k*100,-36,250),9,9,12,SPrefab);Box(TMetal,FVector(Dx,-24,122),FVector(296,8,226),Mix(SHull,.82f),220);for(float Z:{14.f,122.f,230.f})Box(TRust,FVector(Dx,-29,Z),FVector(296,6,12),SHull,150);for(int e:{-1,1})Box(TRust,FVector(Dx+e*143,-29,122),FVector(10,6,226),SHull,150);
   Words(FVector(Dx,-29.4f,176),TEXT("KEEP SHUT"),30,FColor(222,214,190),0,SPaint);Words(FVector(Dx,-29.4f,140),TEXT("IT COMES UP THE STAIRS"),13,FColor(160,26,18),0,SPaint);Grime(GArt+AHands,Dx+60,92,90,96,Mix(Gore,1.4f),29.8f);Grime(GRust,Dx-70,90,150,170,Rusty,29.6f);Box(TRust,FVector(Dx-150,-24,122),FVector(12,14,250),FColor(84,76,68),150);}
  {FTurn W(*this,FVector(In+170,North+12,0),0);Box(TMetal,FVector(0,-2,122),FVector(296,4,226),Mix(SHull,.6f),220);Bank(0,330,190,140,31);}
  // Drifts heaped against it on every side but the way in.
  {FTurn W(*this,FVector(-In-40,Mid-20,0),-90);Bank(0,Long+60,118,132,11);}{FTurn W(*this,FVector(In+40,Mid-30,0),90);Bank(0,Long-20,150,150,23);}
  // Indoors: a slab with the snow blown over it, dying lamps, a pipe and a tray of cable that go down with the stairs.
  Quad(TConcrete,FVector(-In,Well.Y1,.8f),FVector(In,Well.Y1,.8f),FVector(In,North+20,.8f),FVector(-In,North+20,.8f),Mix(SRaw,.8f),240);for(int i=0;i<4;i++)Stain(GFrost,FVector(R.FRandRange(-90,90),-1390+i*70,1.2f),R.FRandRange(180,300),R.FRandRange(120,200),R.FRandRange(0,360),FColor(214,224,232));
  for(int s:{-1,1}){FTurn W(*this,FVector(s*(In-3),North-90,0),s>0?90:-90);Bank(0,200,s>0?96:60,s>0?34:22,s*17);}{FTurn W(*this,FVector(20,-1130,0),12);Mound(330,170,11,TSnow,SDrift,5);}
  for(int k=0;k<3;k++){const double Y=-1290-k*270;Tube(TDark,FVector(0,Y,Ridge-16),FVector(0,Y,336),1,1,5,FColor(16,16,16),false);Tube(TRust,FVector(0,Y,322),FVector(0,Y,338),22,6,14,FColor(64,74,72),false);const bool On=k!=1;Tube(On?TGlow:TGlass,FVector(0,Y,314),FVector(0,Y,326),5,4,9,On?SCold:FColor(80,84,84));if(On)Light(FVector(0,Y,292),k?FColor(255,186,110):FColor(200,224,236),900,k?3600:4200,.8f,k?2:0);}
  Noise(FAtmosphere::Creak,FVector(0,Mid,Ridge));Noise(FAtmosphere::Buzz,FVector(0,-1290,310));
  // A mast on the ridge with a red lamp that goes round, so the way down shows from the crate through the snow.
  {const FVector P(0,North-60,Ridge-10);Tube(TRust,P,P+FVector(0,0,250),7,5,8,SHull);for(int s:{-1,1})Tube(TDark,P+FVector(0,0,200),FVector(s*Wide*.7,North-260,Eave+80),1.2f,1.2f,4,FColor(24,26,28),false);Tube(TMetal,P+FVector(0,0,250),P+FVector(0,0,262),24,24,14,SEnamel);Tube(TGlow,P+FVector(0,0,262),P+FVector(0,0,296),14,12,14,FColor(255,38,24));Tube(TMetal,P+FVector(0,0,296),P+FVector(0,0,306),19,8,14,SEnamel);Light(P+FVector(0,0,330),FColor(255,46,30),1500,4200,1.4f);
   if(!Blind&&!Baking()&&Air.IsValid())for(int k=0;k<2;k++){auto L=Part<USpotLightComponent>(Root,At(P+FVector(0,0,280)));L->SetLightColor(FLinearColor(1,.10f,.04f));L->SetIntensity(36000);L->SetAttenuationRadius(2600);L->SetInnerConeAngle(9);L->SetOuterConeAngle(22);L->SetVolumetricScatteringIntensity(3.f);L->SetCastShadows(false);L->MaxDrawDistance=6500;L->MarkRenderStateDirty();
     TWeakObjectPtr<USpotLightComponent> W(L);Air->Live.Add([W,A=k*180.f](AField*,const FVector& Eye,float D) mutable{A=FMath::Fmod(A+D*150,360.f);if(W.IsValid()&&FVector::DistSquared(Eye,W->GetComponentLocation())<FMath::Square(6500.))W->SetWorldRotation(FRotator(-7,A,0));});}}
 }

 // ---- below ------------------------------------------------------------------------------------------
 void SkyHall(const Night::FLineStop& Stop,const FStopLook& L){
  FHall T(*this,Stop);Hall(L);const float Yb=SEdge+L.Depth,Top=L.Spring+40;
  // The line ends here: a wall across the mouth of the tunnel that was never dug, and buffers in front of it.
  Solid(FVector(SHalf+60,0,105),FVector(40,424,454),0,TEXT("Stone"));{const FVector S=PropSize(TEXT("rail_buffer"));Solid(FVector(2480,0,SBed+S.Z*.5f+6),FVector(S.X-10,S.Y-10,S.Z),0,TEXT("Metal"));}
  for(float X:{-2300.f,-1300.f,-500.f,500.f,1300.f,2300.f})Check(FVector(X,SEdge+240,0));Check(FVector(0,Yb-90,0));Cache(FVector(-2440,Yb-80,0),0,1);Cache(FVector(2440,Yb-80,0),2,1);
  {TGuardValue<int> G(Band,1);const FVector S=PropSize(TEXT("subway_bench"));FTurn W(*this,FVector(650,Yb-46,0),180);Model(TEXT("subway_bench"),FVector::ZeroVector,0,1,Worn());Solid(FVector(0,0,S.Z*.5f),FVector(S.X-8,S.Y,S.Z),0,TEXT("Wood"));}
  FOwn Own(*this,FVector(5,0,0));
  {TGuardValue<int> G(Band,1);Model(TEXT("rail_buffer"),FVector(2480,0,SBed+6),0,1,FColor(190,96,64));}
  {FTurn W(*this,FVector(SHalf+40,0,0),-90);Quad(TConcrete,FVector(-210,0,SBed),FVector(210,0,SBed),FVector(210,0,330),FVector(-210,0,330),Mix(SRaw,.72f),260);Words(FVector(0,-1.2f,214),TEXT("END OF LINE"),44,FColor(206,60,40),0,SPaint);for(int e:{-1,1})Box(TPlaster,FVector(0,-.8f,96),FVector(250,1,26),FColor(176,44,30),120,FRotator(e*38,0,0));Icefall(-120,330,110,SBed+4);Icefall(110,330,70,SBed+4);Light(FVector(0,-150,190),SAlarm,900,3000,1.2f,5);}
  // The wall across the track: the name in stencil, cable trays along its whole length, water that froze where it came in.
  {FTurn W(*this,FVector(0,SFar,0),180);for(int k:{-2,0,2}){Quad(TPlaster,FVector(k*650-226,-.8f,140),FVector(k*650+226,-.8f,140),FVector(k*650+226,-.8f,206),FVector(k*650-226,-.8f,206),Shade(FColor(196,200,196),.8f,.95f),160);Words(FVector(k*650,-1.4f,173),L.Name,45,FColor(38,52,64),0,SPaint);Grime(GStreak,k*650+90,150,330,190,FColor(96,110,118),1.8f);}
   for(float Z:{40.f,66.f}){Box(TMetal,FVector(0,-13,Z),FVector(SHalf*2-20,24,2.4f),Mix(SPrefab,.7f),200);Box(TMetal,FVector(0,-24,Z+3),FVector(SHalf*2-20,2,8),Mix(SPrefab,.8f),200);for(int c=0;c<3;c++)Tube(TDark,FVector(-SHalf+12,-6-c*6,Z+4),FVector(SHalf-12,-6-c*6,Z+4),2.4f,2.4f,6,c==1?FColor(96,40,28):FColor(24,26,28),false);}
   for(float X=-SHalf+70;X<SHalf;X+=260)Box(TRust,FVector(X,-12,52),FVector(5,22,48),SHull,120);for(float X:{-1950.f,-470.f,860.f,1890.f})Icefall(X,Top-4,R.FRandRange(110,190),SBed+4,true);for(int k:{-3,-1,1,3}){Grime(GArt+AHazard,k*650,176,120,120,FColor(190,150,40),1.4f);}}
  // The bed of the tunnel mouth reaches under the platform's side of it as well.
  for(int e:{-1,1})Quad(TConcrete,FVector(e*(SHalf+150)-150,SEdge-8,SBed+1),FVector(e*(SHalf+150)+150,SEdge-8,SBed+1),FVector(e*(SHalf+150)+150,212,SBed+1),FVector(e*(SHalf+150)-150,212,SBed+1),SDamp,240);
  // The walls of a flat-roofed hall stop short of its ceiling: a beam of the same concrete closes the slot.
  for(int s:{0,1}){FTurn W(*this,FVector(0,s?Yb:SFar,0),s?0:180);Box(TConcrete,FVector(0,-1,L.Spring+18),FVector(SHalf*2,10,46),Mix(SRaw,.78f),260);}
  // The back wall: pipes under the ceiling with their lagging gone, one map, one bench.
  {FTurn W(*this,FVector(0,Yb,0),0);for(int s:{-1,1}){const float A=s*(SkyW*.5f+36),B=s*(SHalf-20);Tube(TRust,FVector(A,-26,Top-20),FVector(B,-26,Top-20),13,13,12,FColor(120,86,62),false);Tube(TMetal,FVector(A,-26,Top-46),FVector(B,-26,Top-46),8,8,10,SPrefab,false);for(float X=140;X<SHalf-200;X+=325)Icicles(FVector(s*(X+100),-26,Top-52),FVector(s*(X+260),-26,Top-52),5,30);}
   LineMap(FVector(-650,0,166),0,L.Here);for(int k:{-3,-2,2,3}){Words(FVector(k*650,-1.2f,196),L.Name,30,FColor(38,52,64),0,SPaint);Grime(GStreak,k*650+110,170,200,230,Mix(Streak,1.3f),3.8f);Grime(GMold,k*650-80,60,320,130,Mould,1.6f);}Icefall(1000,Top-4,170);Icefall(-1690,Top-4,130);Words(FVector(650,-1.3f,150),TEXT("THE LAST TRAIN IS NOT THE LAST"),15,FColor(140,24,18),0,SPaint);
   ExitSign(FVector(0,-2,SArch+24),0,2);}
  // Lamps, three of them alive and one of those only just.
  {const int State[]={1,0,2,1,0,1,2};for(int k=-3;k<=3;k++)Pendant(FVector(k*650,SEdge+200,L.Spring-30),70,State[k+3],2,FColor(202,226,234),5600,1150);}
  HangSign(FVector(-980,SEdge+280,L.Spring-62),90,TEXT("TO PINEWOOD"),TEXT("NIGHT LINE   STAND CLEAR OF THE EDGE"),100);HangSign(FVector(420,SEdge+280,L.Spring-62),90,TEXT("NIGHT LINE"),TEXT("ALL TRAINS LEAVE FROM THIS PLATFORM"),100);
  // Cold air falls down the stairs and leaves its snow at the foot of them.
  {FTurn W(*this,FVector(0,Yb-70,0),4);Mound(420,250,16,TSnow,SDrift,9);}for(int i=0;i<16;i++)Stain(GFrost,FVector(R.FRandRange(-SHalf+200,SHalf-200),R.FRandRange(SEdge+110,Yb-60),.9f),R.FRandRange(220,460),R.FRandRange(160,300),R.FRandRange(0,360),FColor(132,146,156));
  Skeleton(FVector(720,Yb-150,.6f),20);Shroud(FVector(-1180,Yb-110,0),90);Shroud(FVector(-1290,Yb-116,0),84);{TGuardValue<int> G(Band,1);Model(TEXT("suitcase"),FVector(840,Yb-70,0),30,.95f,FColor(96,86,70));}
  Noise(FAtmosphere::Drip,FVector(1000,Yb-60,10));Noise(FAtmosphere::Creak,FVector(-900,0,Top));Noise(FAtmosphere::Buzz,FVector(650,SEdge+200,300));
 }
 // Snow that came in at the door lies along both walls of the upper flight, deepest at the top.
 void SkySpill(const FDown& D){
  const double Run=D.Run(),Half=D.Half(),X0=Run+D.Rest-120,X1=D.Len()+110;const auto Foot=[&](double X){return Half+Half*FMath::Clamp((X-Run-D.Rest)/Run,0.,1.);};
  for(int s:{-1,1})Drape(TSnow,34,7,[&](int i,int j){const double U=i/34.,V=s<0?j/7.:1-j/7.,X=FMath::Lerp(X0,X1,U),Out=(s<0?96:54)*(.35+.65*U)*(1+.4*Rough(X+s*70,3,120)),Y=s*(D.Wide*.5-2-Out*V);const double Tip=FMath::Min(1.,FMath::Min(U,1-U)*6);return FVector(X,Y,Foot(X)-8+Tip*FMath::Pow(1-V,.7)*(20+26*U)*(1+.35*Rough(X,V*60+s*9,110)));},SDrift,260);
  for(int s:{-1,1}){FTurn W(*this,FVector(D.Run()+D.Rest*.5f,s*D.Wide*.5f,D.Half()),s<0?180:0);Icefall(s*70.f,250,80);}
 }
 // Canes with amber reflectors and a finger post, from the crate to the hut. They go round the relay hut of the campaign (StorySetsRelay.inl), whose floor lies across the straight way.
 void SkyTrail(){
  const FVector Top(SkyX,-1200,0);Pointer(FVector(-660,-110,0),Top,TEXT("NIGHT LINE"),FColor(240,190,90),FColor(26,30,34));FOwn Own(*this,FVector(-700,-420,0));
  const FVector A(-760,-420,0),B(SkyX+260,-1010,0);const float L=FVector::Dist2D(A,B);for(float X=0;X<=L;X+=230){FVector P=FMath::Lerp(A,B,double(X/L));if(P.X>-1700&&P.X<-790)P.Y=-320;Tube(TWood,P,P+FVector(R.FRandRange(-7,7),R.FRandRange(-7,7),168),2.4f,1.8f,6,FColor(120,60,30),false);Tube(TGlow,P+FVector(0,0,152),P+FVector(0,0,166),3.2f,3.2f,6,FColor(255,176,60));}
 }
 void SkyBuild(){
  const FStopLook L=SkyLook();const auto& Stop=Night::StopOf(3);const FDown D=SkyDown();FOwn Own(*this,FVector(SkyX,SkyFoot,0));SkyHall(Stop,L);
  Descent(L,FVector(SkyX,SkyFoot,-SkyDeep),90,D);{FTurn T(*this,FVector(SkyX,SkyFoot,-SkyDeep),90);FOwn Snow(*this,FVector(20,0,0));SkySpill(D);}SkyHut();SkyTrail();
 }
};
