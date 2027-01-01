 // ---- Harrow Street: the dispatch booth ----------------------------------------------------------
 // An island on platforms 2 and 3. Booth space: glass front towards -Y and the dead train, door in the +X side, everything a scene needs on the
 // back wall: telephone at x 0, lever at 75, city map at 150, notices at -125. Inside x -296..296, y -176..176, 268 high.
 static constexpr float BoothW=640,BoothD=400,BoothH=276;
 void DispatchBooth(){
  if(!Tale())return;FSet Own(*this,1);Listen();WetOn=0;Grubby=.3f;Rusted=.25f;FTurn T(*this,BoothSpot,BoothYaw);
  const float Hw=BoothW*.5f,Hd=BoothD*.5f;const FColor Tile(205,200,182),Green(38,70,58),Trim_(24,38,34),Cream=Coat(FColor(166,155,126,130)),Dado=Coat(FColor(60,80,70,150)),Grey(92,96,92);
  const FHole Front{0,540,96,232},Left{-88,150,96,232},Door{35,150,0,226};
  // Tiled to the sill, steel frames and wired glass above it, a flat roof with a lit name on all sides.
  {FTurn A(*this,FVector(0,-Hd,0),0);Clean(BoothW,BoothH,{Front},TSubway,Tile,PubFine(),Cream);Frame(Front,Green,5,1,TMetal);Thing(TEXT("booth_glass"),FVector(0,12,96));{TGuardValue<bool> G(Seethrough,true);Solid(FVector(0,12,164),FVector(540,12,136),0,TEXT("Metal"));}}
  {FTurn A(*this,FVector(0,Hd,0),180);Clean(BoothW,BoothH,{},TSubway,Tile,PubFine(),Cream);}
  {FTurn A(*this,FVector(-Hw,0,0),-90);Clean(BoothD-48,BoothH,{Left},TSubway,Tile,PubFine(),Cream);Frame(Left,Green,2,1,TMetal);Thing(TEXT("booth_glass_side"),FVector(Left.X,10,96));TGuardValue<bool> G(Seethrough,true);Solid(FVector(Left.X,12,164),FVector(150,12,136),0,TEXT("Metal"));}
  {FTurn A(*this,FVector(Hw,0,0),90);Clean(BoothD-48,BoothH,{Door},TSubway,Tile,PubFine(),Cream);Frame(Door,Green,1,1,TMetal,30);
   Gate(TEXT("booth"),FVector(Door.X,12,113),FVector(150,10,226));Leaf(Thing(TEXT("booth_door"),FVector(Door.X+71,10,1),FRotator::ZeroRotator,TEXT("booth_door")),TEXT("booth"),TEXT("booth_open"),TEXT("booth_shut"),-94,1.1f);Mark(TEXT("booth_door_in"),FVector(Door.X,150,2),-90);
   Mark(TEXT("booth_door"),FVector(Door.X,-110,0),90);Mark(TEXT("booth_door_knob"),FVector(Door.X-64,2,106),-90);}
  // Painted plaster inside, green to the height of a hand and cream above, with a dark line between, as in every office of the line.
  {const auto Low=[&](FVector P,float Yaw,float L,float H){FTurn A(*this,P,Yaw);TGuardValue<int> G(Band,1);Box(PubFine(),FVector(0,-.3f,H*.5f),FVector(L,.6f,H),Dado,230,FRotator::ZeroRotator,8);Box(TWood,FVector(0,-.6f,H+1.2f),FVector(L,1.2f,2.4f),Trim_,140);Box(TWood,FVector(0,-.8f,6),FVector(L,1.6f,12),Trim_,140);};
   Low(FVector(0,Hd-24,0),0,BoothW-48,102);Low(FVector(0,-Hd+24,0),180,BoothW-48,92);Low(FVector(-Hw+24,0,0),90,BoothD-48,92);
   const float Y0=-Hd+24,Y1=Hd-24,D0=Door.X-Door.W*.5f-2,D1=Door.X+Door.W*.5f+2;Low(FVector(Hw-24,(Y0+D0)*.5f,0),-90,D0-Y0,102);Low(FVector(Hw-24,(Y1+D1)*.5f,0),-90,Y1-D1,102);}
  Slab({-Hw+24,-Hd+24,Hw-24,Hd-24},2,{},TTile,FColor(92,88,80),TConcrete,Grey,4);
  Box(TMetal,FVector(0,0,BoothH+6),FVector(BoothW+40,BoothD+40,14),Green,220);Box(PubFine(),FVector(0,0,BoothH-4),FVector(BoothW-48,BoothD-48,5),Coat(FColor(128,120,98,130)),200);Solid(FVector(0,0,BoothH+6),FVector(BoothW+40,BoothD+40,16),0,TEXT("Metal"));
  for(int s=0;s<4;s++){FTurn A(*this,FacePoint(s,BoothW+40,BoothD+40),FaceYaw(s));const float L=s%2?BoothD+40:BoothW+40;Box(TMetal,FVector(0,2,BoothH-8),FVector(L,6,40),Trim_,200);Box(TMetal,FVector(0,-2,BoothH-28),FVector(L+4,5,4),Green,200);Words(FVector(0,-2,BoothH-7),s%2?TEXT("DISPATCH"):TEXT("LINE DISPATCH"),27,FColor(255,214,150),0,SLit);}
  // One lamp hangs in front of the telephone: it is the light on the face of whoever calls. The other one, over the locker, is failing.
  for(const FVector2D& L:{FVector2D(12,58),FVector2D(-196,20)}){Thing(TEXT("booth_lamp"),FVector(L.X,L.Y,BoothH-6));Light(FVector(L.X,L.Y,BoothH-52),FColor(255,214,158),620,L.X<0?1900:3000,.35f,L.X<0?2:0);}
  // The desk under the front glass, the diagram of the line on its slope, a chair.
  Thing(TEXT("booth_desk"),FVector(-20,-172,2),FRotator(0,180,0));Solid(FVector(-20,-134,48),FVector(476,76,96),0,TEXT("Metal"));Light(FVector(-20,-96,128),FColor(255,150,70),230,420,.1f);
  Thing(TEXT("booth_chair"),FVector(70,-58,2),FRotator(0,24,0));Solid(FVector(70,-58,30),FVector(44,44,60),0,TEXT("Metal"));
  Thing(TEXT("booth_mic"),FVector(120,-140,80),FRotator(0,180,0));Thing(TEXT("booth_mug"),FVector(-190,-122,80));Thing(TEXT("booth_log"),FVector(20,-116,80),FRotator(0,8,0));
  // Back wall. Everything on it is at a height a standing man reaches.
  {FTurn A(*this,FVector(0,Hd-24,0),0);Tube(TMetal,FVector(8,-1.6f,155),FVector(8,-1.6f,BoothH-4),.95f,.95f,12,FColor(104,116,106),false);Thing(TEXT("phone_body"),FVector(0,0,120),FRotator::ZeroRotator,TEXT("phone"));Thing(TEXT("phone_receiver"),FVector(0,0,120),FRotator::ZeroRotator,TEXT("receiver"));Thing(TEXT("phone_cord"),FVector(0,0,120),FRotator::ZeroRotator,TEXT("cord"));Mark(TEXT("booth_phone_cord"),FVector(-4,-4,118),-90);Thing(TEXT("booth_map"),FVector(150,-1,108),FRotator::ZeroRotator,TEXT("map"));Thing(TEXT("booth_board"),FVector(-128,-1,106));
   Thing(TEXT("booth_lever_box"),FVector(75,0,92));{auto Arm=Thing(TEXT("booth_lever"),FVector(75,-3,124),FRotator::ZeroRotator,TEXT("lever")); // stands out from the wall; thrown down it closes the feeder
    if(Arm){const FQuat Base=Arm->GetRelativeRotation().Quaternion();const auto Way=[](float K){return FQuat(FVector(1,0,0),FMath::DegreesToRadians(-75*(1-K)));};Arm->SetRelativeRotation(Base*Way(0));Alive([W=TWeakObjectPtr<UStaticMeshComponent>(Arm),Base,Way,Now=0.f](AField*,const FVector&,float Dt) mutable{if(Now>=1||!W.IsValid()||!Heard(TEXT("line_on")))return;Now=FMath::Min(1.f,Now+Dt/.22f);W->SetRelativeRotation(Base*Way(Now*Now));});}}Thing(TEXT("booth_clock"),FVector(-20,-1,212));
   Mark(TEXT("booth_phone"),FVector(0,-60,2),90);Mark(TEXT("phone"),FVector(0,-60,2),90);Mark(TEXT("booth_phone_receiver"),FVector(-8.2f,-14,138),-90);Mark(TEXT("booth_phone_keys"),FVector(4,-8,135),-90);Mark(TEXT("booth_map"),FVector(150,-80,2),90);Mark(TEXT("booth_map_sheet"),FVector(150,-3,160),-90);
   Mark(TEXT("booth_notices"),FVector(-128,-75,2),90);Mark(TEXT("booth_notice"),FVector(-118,-3,152),-90);Mark(TEXT("booth_lever"),FVector(75,-62,2),90);Mark(TEXT("booth_lever_handle"),FVector(75,-30,128),-90);Mark(TEXT("booth_lever_down"),FVector(75,-14,99),-90);
   // Two small lamps on this wall, for whoever reads here at night: a shade on a bracket over the telephone, off the same conduit, and a picture lamp over the map.
   // Their light is for play and goes out while a scene runs: that hangs its own ones at the two marks, a finger under the glass. The glass glows either way.
   Tube(TMetal,FVector(8,-1.6f,208),FVector(8,-18.5f,208),.8f,.8f,10,FColor(104,116,106));Tube(TMetal,FVector(8,0,208),FVector(8,-1.8f,208),3,3,16,FColor(104,116,106));Tube(TMetal,FVector(8,-1.8f,198),FVector(8,-13,207.6f),.45f,.45f,8,FColor(104,116,106),false);
   Thing(TEXT("booth_lamp"),FVector(8,-17.5f,207.4f),FQuat(FVector(1,0,0),FMath::DegreesToRadians(-12.f)).Rotator(),nullptr,nullptr,false,0,FVector(.4f));
   {const FColor Old_(132,108,66);Tube(TBrass,FVector(150,0,236),FVector(150,-1.6f,236),3.2f,3.2f,18,Old_);const FVector Neck[]={{150,-1.6f,236},{150,-9,239.5f},{150,-17,238},{150,-22.5f,231},{150,-24,221}};for(int i=0;i<4;i++)Tube(TBrass,Neck[i],Neck[i+1],.75f,.75f,10,Old_,false);
    Tube(TBrass,FVector(128,-24,219.4f),FVector(172,-24,219.4f),2.9f,2.9f,20,Old_);Box(TGlow,FVector(150,-23.6f,216.7f),FVector(39,3.4f,1.4f),FColor(255,190,112));}
   for(const FVector& L:{FVector(8,-21,190),FVector(150,-22,212)})if(auto Lit_=Light(L,FColor(255,206,146),300,L.X<50?900:1000,.1f);Lit_&&Lit_->Intensity>0)Alive([W=TWeakObjectPtr<UPointLightComponent>(Lit_)](AField* A,const FVector&,float){if(W.IsValid()&&bool(W->GetVisibleFlag())==Filming(A))W->SetVisibility(!Filming(A));});
   Mark(TEXT("booth_phone_lamp"),FVector(8,-20.5f,193),-90);Mark(TEXT("booth_map_lamp"),FVector(150,-23.6f,215),-90);}
  // The transit police locker on the end wall.
  {FTurn A(*this,FVector(-Hw+24,96,0),90);Thing(TEXT("locker_body"),FVector(0,-24,2));Solid(FVector(0,-24,98),FVector(76,48,192),0,TEXT("Metal"));{auto L=Thing(TEXT("locker_door"),FVector(-36,-48,8),FRotator::ZeroRotator,TEXT("locker_door"));if(L)Alive([W=TWeakObjectPtr<UStaticMeshComponent>(L),Base=L->GetRelativeRotation(),Now=0.f](AField*,const FVector&,float Dt) mutable{if(Now>=1||!W.IsValid()||!Heard(TEXT("locker_door")))return;Now=FMath::Min(1.f,Now+Dt*1.25f);W->SetRelativeRotation(Base+FRotator(0,-112*FMath::InterpEaseOut(0.f,1.f,Now,2.f),0));});}
   Standing(3,FVector(8,-30,22),TEXT("shotgun"));Standing(3,FVector(-14,-20,22),nullptr);
   Mark(TEXT("booth_locker"),FVector(0,-112,2),90);Mark(TEXT("booth_locker_handle"),FVector(28,-50,104),-90);Mark(TEXT("booth_locker_gun"),FVector(8,-30,96),-90);}
  Mark(TEXT("booth"),FVector(40,20,2),90);Mark(TEXT("booth_wide"),FVector(190,-90,2),150);Check(FVector(0,30,2));Interiors++;
 }
 // The dead train beside the platform: the three doorways of its second car towards the platform are shut, and the car behind them is dark but for
 // one tube at its far end (MetroTrain.inl turns its lamps down). The other cars stay open, so everyone still gets across.
 void TrainShut(){
  if(!Tale())return;FSet Own(*this,4);const FVector Car(-790,-513,0);const FColor Steel(99,103,104),Cream(180,169,144),Gum(17,17,17),Pale(58,70,68),Red(110,36,32),Gold(150,106,44);
  {FTurn T(*this,Car,0);int i=0;for(float X:{-600.f,-300.f,0.f,300.f,600.f})for(int e:{-1,1})if(i++!=0)Box(TGlass,FVector(X,e*52,217.4f),FVector(161,17,5.4f),FColor(70,74,70),300);} // dead tubes over the lit ones
  for(float At_:{-500.f,0.f,500.f}){FTurn T(*this,Car+FVector(At_,155,0),180);Solid(FVector(0,5,100),FVector(140,10,200),0,TEXT("Metal"));
   for(int e:{-1,1}){const float In=e*.8f,Out=e*69.6f,A=e*14.f,B=e*57.f;const auto Panel=[&](float X0,float X1,float Z0,float Z1){const FVector M((X0+X1)*.5f,0,(Z0+Z1)*.5f),S(FMath::Abs(X1-X0),3,Z1-Z0);Box(TSteel,M+FVector(0,3.5f,0),S,Steel,140,FRotator::ZeroRotator,8);Box(TMetal,M+FVector(0,6.5f,0),S,Cream,170,FRotator::ZeroRotator,4);};
    Panel(In,Out,1.6f,92);Panel(In,Out,178,198);Panel(In,A,92,178);Panel(B,Out,92,178);const float Mid=(A+B)*.5f;
    for(float Z:{92.f,178.f})Box(TDark,FVector(Mid,5,Z),FVector(47,8.6f,4),Gum,100);for(float X:{A,B})Box(TDark,FVector(X,5,135),FVector(4,8.6f,88),Gum,100);
    const float X0=FMath::Min(A,B),X1=FMath::Max(A,B);Quad(TGlass,FVector(X0,4.4f,92),FVector(X1,4.4f,92),FVector(X1,4.4f,178),FVector(X0,4.4f,178),Pale);Quad(TGlass,FVector(X1,5.6f,92),FVector(X0,5.6f,92),FVector(X0,5.6f,178),FVector(X1,5.6f,178),Pale);
    Box(TMetal,FVector((In+Out)*.5f,1.6f,70),FVector(68.6f,1,14),Red,160,FRotator::ZeroRotator,8);Box(TMetal,FVector((In+Out)*.5f,1.6f,80.5f),FVector(68.6f,1,5),Gold,160,FRotator::ZeroRotator,8);
    Box(TDark,FVector(e*1.1f,4.6f,99.6f),FVector(2.2f,7.4f,196),Gum,100); // the rubber lips meet in the middle
    Words(FVector(Mid,1.5f,186),TEXT("STAND CLEAR"),4.6f,FColor(150,30,24),0,SFresh);Grime(GDirt,Mid,122,42,56,FColor(60,56,46),-4.1f);Grime(GStreak,Mid,40,58,74,FColor(46,40,34),-1.8f);}}
 }
 // The switch for the platform feeder, which the story asks for: a steel cabinet on the flank of the western stairs, towards the dead train.
 // Flat on the wall, so nobody walks into it. Its lamp is red while the line is dead and green from then on, its lever lies down.
 static bool PowerOn(AField* S){
  const auto T=ACampaign::Of(S);if(!T||T->Chapter!=Story::ChHarrow)return false;const auto& All=Story::Beats(Story::ChHarrow);for(int32 i=0;i<All.Num();i++)if(All[i].Kind==Story::KUse&&All[i].Mark==TEXT("power"))return T->Beat>i;return false;
 }
 void PowerSwitch(){
  if(!Tale())return;FSet Own(*this,4);WetOn=0;Grubby=.3f;Rusted=.3f;FTurn T(*this,FVector(-1930,49.6f,0),0);const FColor Steel(84,96,90),Dark(30,36,34),Yellow(206,160,40);
  Box(TMetal,FVector(0,-4,150),FVector(112,8,136),Steel,170);Box(TMetal,FVector(0,-8.6f,150),FVector(104,1.2f,128),Mix(Steel,.82f),170,FRotator::ZeroRotator,8);for(int e:{-1,1})Tube(TMetal,FVector(e*40,-4,218),FVector(e*40,-4,300),2.2f,2.2f,14,FColor(104,116,106),false);
  Box(TMetal,FVector(0,-9.6f,202),FVector(96,1,17),Dark,120);Words(FVector(0,-10.4f,202),TEXT("PLATFORM POWER"),10,FColor(236,222,180),0,SLit);
  for(int i=0;i<8;i++)Box(TMetal,FVector(-45.5f+i*13,-9.5f,90),FVector(6.5f,.8f,7),Yellow,80,FRotator(24,0,0));Words(FVector(-24,-9.6f,112),TEXT("DANGER 600 VOLTS"),5.2f,FColor(214,60,40),0,SFresh);
  Thing(TEXT("booth_lever_box"),FVector(26,-9,76));if(auto Arm=Thing(TEXT("booth_lever"),FVector(26,-12,108),FRotator::ZeroRotator,TEXT("power_lever"))){
   const FQuat Base=Arm->GetRelativeRotation().Quaternion();const auto Way=[](float K){return FQuat(FVector(1,0,0),FMath::DegreesToRadians(-75*(1-K)));};Arm->SetRelativeRotation(Base*Way(0));
   Alive([W=TWeakObjectPtr<UStaticMeshComponent>(Arm),Base,Way,Now=0.f](AField* S,const FVector&,float D) mutable{const float Want=PowerOn(S)?1:0;if(Now==Want||!W.IsValid())return;Now=FMath::FInterpConstantTo(Now,Want,D,4.5f);W->SetRelativeRotation(Base*Way(Now));});}
  Tube(TMetal,FVector(-26,-9,168),FVector(-26,-13,168),5.4f,5.4f,20,Dark);Tube(TGlass,FVector(-26,-13,168),FVector(-26,-19,168),4,2.6f,18,FColor(190,186,176));
  if(auto L=Light(FVector(-26,-27,168),FColor(255,54,30),420,620,.1f);L&&L->Intensity>0)Alive([W=TWeakObjectPtr<UPointLightComponent>(L),Was=false](AField* S,const FVector&,float) mutable{const bool Is=PowerOn(S);if(Is==Was||!W.IsValid())return;Was=Is;W->SetLightColor(Is?FColor(90,255,130):FColor(255,54,30));});
  Light(FVector(0,-46,262),FColor(255,206,146),420,900,.25f);{FTurn L(*this,FVector(0,0,262),0);Tube(TMetal,FVector(0,0,8),FVector(0,-40,14),1.1f,1.1f,12,Dark,false);Tube(TMetal,FVector(0,-42,14),FVector(0,-42,4),3,11,22,Dark,false);Tube(TGlow,FVector(0,-42,5),FVector(0,-42,0),3.4f,2.8f,16,FColor(255,196,120));}
  Mark(TEXT("power_lever"),FVector(26,-38,112),-90);
 }
 void BoothMarks(){ // on the platforms, world space
  if(!Tale())return;
  Mark(TEXT("platform"),FVector(-790,-60,0),-90);Mark(TEXT("platform_arrive"),FVector(-790,-60,0),-90);Mark(TEXT("platform_booth_view"),FVector(-620,-190,0),24);Mark(TEXT("platform_train_door"),FVector(-790,-359,150),90);Mark(TEXT("platform_tracks"),FVector(-2300,1080,-120),180);
  Mark(TEXT("motorman_rise"),FVector(-700,955,-120),-12);Mark(TEXT("motorman_in"),FVector(-700,955,-120),-12);Mark(TEXT("motorman_stand"),FVector(700,660,0),168);Mark(TEXT("platform_booth_window"),FVector(BoothSpot.X,BoothSpot.Y-BoothD*.5f,164),-90);Mark(TEXT("platform_speaker"),FVector(400,560,380),180);
  Mark(TEXT("power"),FVector(-1930,-30,0),90);Mark(TEXT("board"),FVector(0,690,0),90);Mark(TEXT("train_board"),FVector(0,690,0),90);
 }
