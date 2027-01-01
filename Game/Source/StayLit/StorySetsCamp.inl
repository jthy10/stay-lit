 // ---- Pinewood: the arsenal and the empty pad ----------------------------------------------------------
 // Behind the lodge, under the rock. Arsenal space: steel door towards -Y at x 120, rifle rack on the back wall, bench under the window in the
 // -X wall (right of whoever faces the rack), and through that window the pad, 11 m away behind the lodge, with nobody on it. Inside x -286..286, y -236..236, 270 high.
 void Arsenal(){
  if(!Tale())return;FSet Own(*this,2);Listen();Grubby=.4f;Rusted=.4f;FTurn T(*this,ArsenalSpot,ArsenalYaw);const float W=620,D=520,H=290,Hw=W*.5f,Hd=D*.5f;const FColor Con(122,118,108),In(140,140,124),Steel(72,82,70);
  const FHole Door{120,150,0,226},Glass{-60,190,104,206};
  {FTurn A(*this,FVector(0,-Hd,0),0);Clean(W,H,{Door},TConcrete,Con,TConcrete,In);Frame(Door,Steel,1,1,TMetal,30);Words(FVector(-120,-1.5f,182),TEXT("ARSENAL"),46,FColor(196,186,150),0,SPaint);Words(FVector(-120,-1.5f,146),TEXT("AUTHORIZED KEYHOLDERS ONLY"),14,FColor(196,186,150),0,SPaint);
   Gate(TEXT("arsenal"),FVector(Door.X,12,113),FVector(150,10,226));Leaf(Thing(TEXT("arsenal_door"),FVector(Door.X-72,10,1),FRotator::ZeroRotator,TEXT("arsenal_door"),nullptr,true),TEXT("arsenal"),TEXT("arsenal_open"),TEXT("arsenal_shut"),100,.55f);
   Mark(TEXT("arsenal_door"),FVector(Door.X,-90,0),90);Mark(TEXT("arsenal_door_2"),FVector(Door.X-95,-100,0),70);Mark(TEXT("arsenal_door_lock"),FVector(Door.X+52,0,106),-90);Light(FVector(Door.X,-60,262),FColor(255,190,120),640,3200,.7f);}
  {FTurn A(*this,FVector(0,Hd,0),180);Clean(W,H,{},TConcrete,Con,TConcrete,In);}{FTurn A(*this,FVector(Hw,0,0),90);Clean(D-48,H,{},TConcrete,Con,TConcrete,In);}
  {FTurn A(*this,FVector(-Hw,0,0),-90);Clean(D-48,H,{Glass},TConcrete,Con,TConcrete,In);Frame(Glass,Steel,1,1,TMetal);for(int i=1;i<9;i++)Tube(TMetal,FVector(Glass.X-95+i*21,4,104),FVector(Glass.X-95+i*21,4,206),1.1f,1.1f,6,FColor(60,64,58),false);TGuardValue<bool> G(Seethrough,true);Solid(FVector(Glass.X,12,155),FVector(190,12,102),0,TEXT("Metal"));Mark(TEXT("arsenal_window"),FVector(Glass.X,34,156),-90);}
  Slab({-Hw+24,-Hd+24,Hw-24,Hd-24},2,{},TConcrete,FColor(104,100,92),TConcrete,Con,4);Box(TConcrete,FVector(0,0,H+10),FVector(W+50,D+50,22),Con,300);Solid(FVector(0,0,H+10),FVector(W+50,D+50,22));Box(TConcrete,FVector(0,0,H-3),FVector(W-48,D-48,5),In,300);
  Thing(TEXT("arsenal_racks"),FVector(-20,234,2));for(int k:{-6,-5,-3,4,5,7})Standing(5,FVector(20-25*k,206,92),nullptr); // what the keyholders had to leave
  Solid(FVector(-20,214,100),FVector(460,40,200),0,TEXT("Metal"));Taken(Standing(5,FVector(20,206,92),TEXT("rifle")),TEXT("arsenal_rifle"));Taken(Standing(5,FVector(-30,206,92),TEXT("rifle_2")),TEXT("arsenal_rifle_2"));
  Thing(TEXT("arsenal_bench"),FVector(-284,60,2),FRotator(0,90,0));Solid(FVector(-250,60,46),FVector(68,200,92),0,TEXT("Wood"));Thing(TEXT("note"),FVector(-244,58,94.3f),FRotator(0,98,0),TEXT("note"));Thing(TEXT("arsenal_logbook"),FVector(-248,108,94),FRotator(0,84,0));
  Light(FVector(-222,60,196),FColor(255,196,128),420,2300,.4f);Light(FVector(-40,40,248),FColor(255,204,140),640,2600,.4f,2);
  {const FVector L(-40,40,H-6);Tube(TMetal,L-FVector(0,0,7),L,15,15,14,Steel);Tube(TGlow,L-FVector(0,0,18),L-FVector(0,0,7),7,10,12,FColor(255,190,112));for(int i=0;i<4;i++){const float U=i*PI/2;const FVector O(FMath::Cos(U),FMath::Sin(U),0);Tube(TMetal,L+O*13-FVector(0,0,6),L+O*8-FVector(0,0,21),.6f,.6f,5,Steel,false);Tube(TMetal,L+O*8-FVector(0,0,21),L-FVector(0,0,21),.6f,.6f,5,Steel,false);}} // the caged lamp that light comes from
  for(int i=0;i<3;i++)Crate(FVector(240,-40+i*90,2),56,i*7-6);
  Mark(TEXT("arsenal"),FVector(20,60,2),90);Mark(TEXT("arsenal_rack"),FVector(20,206,138),-90);Mark(TEXT("arsenal_rack_2"),FVector(-30,206,138),-90);Mark(TEXT("arsenal_note"),FVector(-170,60,2),180);Mark(TEXT("arsenal_note_paper"),FVector(-244,58,96),0);Check(FVector(0,0,2));Interiors++;
  // The pad: nobody on it. Swept in a round, two lines where the skids stood, the drums still there.
  {const FVector C(-1090,0,0);TGuardValue<int> G(Band,1);const auto Round=[&](float R0,float R1,FColor K,float Z){for(int i=0;i<48;i++){const float A=i*PI/24,B=A+PI/24;Quad(TConcrete,C+FVector(FMath::Cos(A)*R0,FMath::Sin(A)*R0,Z),C+FVector(FMath::Cos(A)*R1,FMath::Sin(A)*R1,Z),C+FVector(FMath::Cos(B)*R1,FMath::Sin(B)*R1,Z),C+FVector(FMath::Cos(B)*R0,FMath::Sin(B)*R0,Z),K,220);}};
   Round(0,400,FColor(96,94,88),3);Round(346,368,FColor(188,184,166),3.6f);for(int e:{-1,1})Box(TPlaster,C+FVector(e*78,0,3.4f),FVector(30,260,1),FColor(188,184,166),200);Box(TPlaster,C+FVector(0,0,3.4f),FVector(130,30,1),FColor(188,184,166),200);
   for(int e:{-1,1})Stain(GTyre,C+FVector(0,e*108,4),520,30,0,FColor(20,20,18));for(int i=0;i<4;i++)Model(i%2?TEXT("drum_blue"):TEXT("drum_plastic"),C+FVector(150+i*62,330-i*44,0),i*50);Solid(C+FVector(243,264,44),FVector(230,70,88),-35,TEXT("Metal"));
   // A windsock and two lamps say what this round is for.
   Tube(TMetal,C+FVector(-300,250,0),C+FVector(-300,250,430),4,3,10,FColor(170,166,150));{const FVector A=C+FVector(-296,249,418),Wind(0.86f,-.12f,-.5f);for(int i=0;i<4;i++)Tube(TCloth,A+Wind*(i*36),A+Wind*(i*36+36),17-i*2.4f,14.6f-i*2.4f,14,i%2?FColor(196,190,176):FColor(206,84,30),false,60);}for(int e:{-1,1}){const FVector Q=C+FVector(e*250,-290,0);Tube(TMetal,Q,Q+FVector(0,0,120),3,3,8,FColor(60,62,56));Box(TGlow,Q+FVector(0,0,126),FVector(16,16,12),FColor(255,214,150));Light(Q+FVector(0,0,140),FColor(255,206,140),620,2400,.5f);}
   Mark(TEXT("pad_empty"),C+FVector(300,-60,4),180);Mark(TEXT("arsenal_pad"),C+FVector(0,0,40),0);}
 }
 void CampMarks(){
  if(!Tale())return;
  Mark(TEXT("pinewood_arrive"),FVector(430,-640,0),90);Mark(TEXT("pine_arrive"),FVector(430,-640,0),90);Mark(TEXT("pinewood_view"),FVector(900,-1500,640),104);Mark(TEXT("camp_1"),FVector(-200,900,0),90);Mark(TEXT("camp_2"),FVector(-1300,2200,0),70);
  Mark(TEXT("crate_1"),FVector(-540,1010,0),90);Mark(TEXT("crate_2"),FVector(-1040,2380,0),-90); // supply crates of the rules: open side towards the camp, yaw as a builder turns, not a look
  Mark(TEXT("boss_watch"),FVector(-60,1010,0),90);Mark(TEXT("boss_watch_2"),FVector(60,980,0),90);Mark(TEXT("boss"),FVector(-20,2130,0),-90);Mark(TEXT("foreman_in"),FVector(-20,2130,0),-90);Mark(TEXT("foreman_fall"),FVector(-20,1700,0),-90);Mark(TEXT("key"),FVector(-20,1640,0),90);Mark(TEXT("key_thing"),FVector(-20,1700,4),0);Mark(TEXT("board"),FVector(430,-760,0),-90);
  Taken(Thing(TEXT("arsenal_key"),FVector(-20,1700,2),FRotator(0,24,0),TEXT("key"),nullptr,true),TEXT("key_taken"));
 }
