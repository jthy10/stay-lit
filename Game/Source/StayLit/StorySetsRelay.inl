 // ---- Skybreak: the relay hut and the helicopter ----------------------------------------------------------
 // Hut space: door towards -Y, table in the middle, stove in the -X corner, bunk along +X, radio on the back wall, window in the -X wall. Inside x -276..276, y -276..276, 262 high.
 void RelayHut(){
  if(!Tale())return;FSet Own(*this,3);Listen();Grubby=.3f;Rusted=.3f;FTurn T(*this,HutSpot,HutYaw);const float W=600,D=600,H=276,Hw=W*.5f,Hd=D*.5f;const FColor Red(120,44,34),Pine(150,112,70),Steel(92,102,104);
  const FHole Door{60,150,0,220},Glass{40,150,96,200};
  {FTurn A(*this,FVector(0,-Hd,0),0);Clean(W,H,{Door},TMetal,Red,TWood,Pine);Frame(Door,Steel,1,1,TMetal,30);Words(FVector(-150,-1.5f,190),TEXT("SKYBREAK RELAY"),30,FColor(214,210,196),0,SPaint);
   Gate(TEXT("hut"),FVector(Door.X,12,110),FVector(150,10,220));Leaf(Thing(TEXT("hut_door"),FVector(Door.X-72,10,1),FRotator::ZeroRotator,TEXT("hut_door"),nullptr,true),TEXT("hut"),TEXT("hut_open"),TEXT("hut_shut"),96,1.2f);Mark(TEXT("hut_door_2"),FVector(Door.X-95,-104,0),76);Mark(TEXT("hut_door_wood"),FVector(Door.X,2,150),-90);
   Mark(TEXT("hut_door"),FVector(Door.X,-90,0),90);Mark(TEXT("hut_yard"),FVector(Door.X,-520,0),90);Mark(TEXT("hut_door_handle"),FVector(Door.X+54,0,104),-90);Light(FVector(Door.X,-50,250),FColor(255,186,110),700,3400,.8f);}
  {FTurn A(*this,FVector(0,Hd,0),180);Clean(W,H,{},TMetal,Red,TWood,Pine);}{FTurn A(*this,FVector(Hw,0,0),90);Clean(D-48,H,{},TMetal,Red,TWood,Pine);}
  {FTurn A(*this,FVector(-Hw,0,0),-90);Clean(D-48,H,{Glass},TMetal,Red,TWood,Pine);Frame(Glass,FColor(196,190,170),2,1);TGuardValue<bool> G(Seethrough,true);Solid(FVector(Glass.X,12,148),FVector(150,12,104),0,TEXT("Metal"));Mark(TEXT("hut_window"),FVector(Glass.X,10,148),-90);Mark(TEXT("hut_window_out"),FVector(Glass.X,-6,150),-90);Light(FVector(Glass.X,-30,150),FColor(255,190,112),420,900,.6f);}
  Slab({-Hw+24,-Hd+24,Hw-24,Hd-24},2,{},TWood,FColor(118,86,56),TWood,Pine,4);Box(TMetal,FVector(0,0,H+12),FVector(W+60,D+60,20),Steel,240);Box(TSnow,FVector(0,0,H+30),FVector(W+40,D+40,26),FColor(214,222,230),300);Solid(FVector(0,0,H+16),FVector(W+60,D+60,30),0,TEXT("Metal"));Box(TWood,FVector(0,0,H-3),FVector(W-48,D-48,5),Pine,160);
  Thing(TEXT("hut_table"),FVector(0,40,2));Solid(FVector(0,40,40),FVector(130,80,76),0,TEXT("Wood"));{auto Sheet=Thing(TEXT("blueprint"),FVector(0,40,78.6f),FRotator::ZeroRotator,TEXT("blueprint"));if(Sheet){Sheet->SetVisibility(false);Alive([W=TWeakObjectPtr<UStaticMeshComponent>(Sheet),Out=false](AField*,const FVector&,float) mutable{if(!Out&&W.IsValid()&&Heard(TEXT("s17_paper"))){Out=true;W->SetVisibility(true);}});}}
  Taken(Thing(TEXT("blueprint_roll"),FVector(20,238,121),FRotator(0,12,0),TEXT("blueprint_roll")),TEXT("s17_paper"));Thing(TEXT("tin_mug"),FVector(44,58,78.2f),FRotator(0,130,0));Mark(TEXT("hut_shelf"),FVector(20,238,121),-90);Mark(TEXT("hut_view"),FVector(236,-236,168),135);Thing(TEXT("hut_lamp"),FVector(0,40,H-6));Light(FVector(0,40,190),FColor(255,184,104),620,3600,.5f);
  Thing(TEXT("hut_stove"),FVector(-225,215,2),FRotator(0,45,0));Solid(FVector(-228,218,60),FVector(76,76,120),0,TEXT("Metal"));Light(FVector(-190,180,40),FColor(255,120,44),420,1500,.4f,4);
  Thing(TEXT("hut_bunk"),FVector(228,120,2),FRotator(0,-90,0));Solid(FVector(230,130,30),FVector(90,200,60),0,TEXT("Wood"));Thing(TEXT("hut_radio"),FVector(-40,250,2));Solid(FVector(-40,244,60),FVector(170,60,120),0,TEXT("Metal"));Thing(TEXT("handheld"),FVector(-100,236,82),FRotator(0,20,0),TEXT("handheld"));
  Mark(TEXT("hut"),FVector(30,-70,2),90);Mark(TEXT("hut_2"),FVector(-90,-20,2),60);Mark(TEXT("hut_segal"),FVector(10,120,2),-90);Mark(TEXT("hut_table"),FVector(0,-30,2),90);Mark(TEXT("hut_table_sheet"),FVector(0,40,79),-90);Mark(TEXT("hut_stove"),FVector(-170,150,2),135);Mark(TEXT("hut_radio"),FVector(-40,170,2),90);Check(FVector(0,-120,2));Interiors++;
 }
 // Segal's machine, where it can be seen from the train and from the hut's yard: nose to the hut, a night's snow on it.
 void RelayHeli(){
  if(!Tale())return;Helicopter(HeliSpot,-90,false);FSet Own(*this,3);FTurn T(*this,HeliSpot,-90);const FColor Snow(206,216,226);
  {FTurn Q(*this,FVector(-75,0,271),0);Mound(190,66,16,TSnow,Snow,81);}{FTurn Q(*this,FVector(-440,0,223),0);Mound(300,34,14,TSnow,Snow,82);}{FTurn Q(*this,FVector(96,0,221),0);Mound(96,120,13,TSnow,Snow,83);}
  for(int e:{-1,1}){FTurn Q(*this,FVector(10,e*118,0),e*3);Mound(390,120,e>0?22:46,TSnow,Snow,71+e);}{FTurn Q(*this,FVector(-560,40,0),12);Mound(330,210,40,TSnow,Snow,75);} // lower on the door's side: somebody has been in and out
 }
 void RelayMarks(){
  if(!Tale())return;RelayHeli();
  Mark(TEXT("heli_pad"),HeliSpot,-90);Mark(TEXT("crate_1"),FVector(-1510,-1090,0),180);Mark(TEXT("sky_arrive"),FVector(-2340,-900,0),50);Mark(TEXT("skybreak_arrive"),FVector(-2340,-900,0),50);Mark(TEXT("board"),FVector(-2340,-1300,0),-90);Mark(TEXT("sky_train"),FVector(-2340,-1300,0),-90);
  Mark(TEXT("boss_watch"),FVector(790,60,0),0);Mark(TEXT("boss_watch_2"),FVector(800,-60,0),0);Mark(TEXT("boss"),FVector(1940,20,0),180);Mark(TEXT("operator_in"),FVector(1940,20,0),180);Mark(TEXT("skybreak_view"),FVector(-1750,-330,420),215);
  // Where the dead stand up out of the snow, both sides of the first steps.
  static const FVector2D Out(-2340,-900);const FVector Way=FRotator(0,50,0).Vector(),Side(-Way.Y,Way.X,0);static const float Fwd[]={150,230,320,380,440,500},Off[]={260,-240,330,-330,210,-260};for(int i=0;i<6;i++){const FVector P=FVector(Out.X,Out.Y,0)+Way*Fwd[i]+Side*Off[i];Mark(*FString::Printf(TEXT("snow_%d"),i+1),P,(-Side*Off[i]).Rotation().Yaw);}
  // A handheld on a crate, and from there the one lit window.
  {const FVector P(-960,360,0);FTurn T(*this,P,-190);{TGuardValue<int> Own(SetBin,3);Crate(FVector(0,54,0),76,8);}Thing(TEXT("handheld"),FVector(10,54,77),FRotator(0,30,0),TEXT("handset"));Mark(TEXT("skybreak_radio"),FVector(0,0,0),90);Mark(TEXT("skybreak_radio_set"),FVector(10,54,84),-90);}
 }
