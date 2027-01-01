 // ---- Rockledge: the Rockledge Pub ----------------------------------------------------------
 // The end house of the row on Mill Street. Pub space: X along the front, the street lies towards -Y, the floor is at Lift.
 // Inside x -556..556, y -346..346, 325 high. The bar runs along the back wall. Whoever sits at it has the
 // television and the staff door to the right (-X), the big window right behind and the street door behind to the right (x -380).
 // That one reads a paint colour as the eye does, the older ones take the number for the light it throws back. Coat() turns a colour so that the wall
 // stays about as bright, a tenth darker. The alpha says how neglected a wall is and stays.
 static FColor Coat(FColor C){if(!OldPlaster())return C;FColor Q=FLinearColor(C.R/255.f*.9f,C.G/255.f*.9f,C.B/255.f*.9f).ToFColor(true);Q.A=C.A;return Q;}
 static constexpr float PubW=1160,PubD=740,PubH=330;
 FColor PubOak=FColor(74,42,24),PubDark=FColor(46,25,15),PubGreen=FColor(24,46,38),PubCream=FColor(206,186,142),PubWall=Coat(FColor(206,186,142,60)),PubGilt=FColor(206,162,78);
 // Clean plaster comes with the hotel's surfaces. Until it is there, plain render: the town's own plaster is cracked and stained, and in a warm room the stains look like blood.
 // The close-up plaster (Surface/M_OldPlaster) takes its place as soon as it is in the game: Paint() in MapKit.inl hands it out outside the hotel.
 int PubFine() const{static const int M=Blind||OldPlaster()||LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Hotel/M_PlasterFine.M_PlasterFine"),nullptr,LOAD_NoWarn)?TFine:TConcrete;return M;}
 void Pub(){
  if(!Tale())return;FSet Own(*this,0);Listen();WetOn=0;Grubby=.05f;Rusted=.05f;FTurn T(*this,PubSpot,PubYaw);FTurn Up(*this,FVector(0,0,Lift),0);
  PubShell();PubFront();PubBar();PubRoom();PubLights();PubMarks();
 }
 // A leaf of the front door, hinged at its own edge. Shut while the first scene plays, until somebody opens it.
 void PubLeaf(float X,int Side){
  const bool Handle=Side<0;auto C=Thing(TEXT("pub_door"),FVector(X,16,1),FRotator(0,Side>0?180:0,0),Handle?TEXT("pub_door"):TEXT("pub_door_2"));if(!C)return;const FRotator Base=C->GetRelativeRotation();
  Alive([W=TWeakObjectPtr<UStaticMeshComponent>(C),Base,Side,Open=1.f](AField* S,const FVector&,float D) mutable{if(!W.IsValid())return;const bool Shut=LastCall(S)&&Behind(S,TEXT("pub_door"))<0;
   const float Want=Shut?0:1;if(Open==Want)return;Open=FMath::FInterpConstantTo(Open,Want,D,Shut?99.f:2.2f);W->SetRelativeRotation(Base+FRotator(0,Side*-104*FMath::SmoothStep(0.f,1.f,Open),0));});
 }
 void PubShell(){
  const float Hw=PubW*.5f,Hd=PubD*.5f;const FColor Brick(172,138,122),Paper(112,104,72);
  const FHole Door{-380,174,0,226},Big{60,380,40,236},Side{400,230,84,236};
  {FTurn A(*this,FVector(0,-Hd,0),0);Clean(PubW,PubH,{Door,Big,Side},TBrick,Brick,PubFine(),PubWall);Frame(Big,PubGreen,3,1);Frame(Side,PubGreen,2,1);Frame(Door,PubGreen,1,1,TWood,30);}
  const FHole Staff{330,104,0,212};{FTurn A(*this,FVector(0,Hd,0),180);Clean(PubW,PubH,{Staff},TBrick,Brick,PubFine(),PubWall);Frame(Staff,PubDark,1,1,TWood,28);
   // A dark passage behind it, just deep enough to lose sight of whoever runs through.
   FTurn In(*this,FVector(Staff.X,0,0),0);Box(TPlaster,FVector(0,-196,110),FVector(130,8,224),Mix(PubCream,.4f),260);for(int e:{-1,1})Box(TPlaster,FVector(e*62,-96,110),FVector(8,200,224),Mix(PubCream,.45f),260);Box(TWood,FVector(0,-96,2),FVector(124,200,5),PubDark,160);Box(TWood,FVector(0,-96,222),FVector(130,206,8),PubDark,160);Solid(FVector(0,-94,112),FVector(134,212,226));Solid(FVector(0,12,106),FVector(104,20,212),0,TEXT("Wood"));}
  {FTurn A(*this,FVector(Hw,0,0),90);Clean(PubD-48,PubH,{},TBrick,Brick,PubFine(),PubWall);}
  {FTurn A(*this,FVector(-Hw,0,0),-90);Clean(PubD-48,PubH,{},TBrick,Brick,PubFine(),PubWall);}
  Slab({-Hw+24,-Hd+24,Hw-24,Hd-24},0,{},TWood,FColor(96,62,40),TWood,PubDark,16);
  // Ceiling: smoke-yellow plaster between dark beams.
  Box(PubFine(),FVector(0,0,PubH-1),FVector(PubW-48,PubD-48,8),Coat(FColor(150,128,88,60)),300);for(int i=0;i<6;i++)Box(TWood,FVector(-464+i*186,0,PubH-18),FVector(20,PubD-48,26),PubDark,150);Box(TWood,FVector(0,-40,PubH-32),FVector(PubW-48,26,30),PubDark,150);
  Solid(FVector(0,0,PubH+4),FVector(PubW,PubD,16),0,TEXT("Wood"));
  // Panelling to the height of a chair rail, all round but for the openings.
  const auto Panels=[&](FVector P,float Yaw,float L){FTurn A(*this,P,Yaw);TGuardValue<int> G(Band,1);const int N=FMath::Max(1,FMath::RoundToInt(L/62));Box(TWood,FVector(0,-1.5f,54),FVector(L,3,108),PubOak,150,FRotator::ZeroRotator,8);Box(TWood,FVector(0,-3,111),FVector(L,8,6),PubDark,150);Box(TWood,FVector(0,-3,8),FVector(L,6,16),PubDark,150);
   for(int i=0;i<N;i++){const float X=-L*.5f+(i+.5f)*L/N,Wd=L/N;Box(TWood,FVector(X,-4,60),FVector(Wd-16,3,72),Shade(PubOak,.9f,1.15f),120);Box(TWood,FVector(X+Wd*.5f,-4,60),FVector(5,4,92),PubDark,120);}};
  Panels(FVector(0,Hd-24,0),0,PubW-50);Panels(FVector(Hw-24,0,0),-90,PubD-50);Panels(FVector(-Hw+24,0,0),90,PubD-50);
  {const float Y=-Hd+24;Panels(FVector(-512,Y,0),180,86);Panels(FVector(-212,Y,0),180,158);Panels(FVector(268,Y,0),180,30);}
  Interiors++;Check(FVector(-200,-40,0));Entry(FVector(-380,-Hd-120,0));Entry(FVector(60,-Hd-120,0));
 }
 void PubFront(){
  const float Hd=PubD*.5f,Hw=PubW*.5f;FTurn A(*this,FVector(0,-Hd,0),0);const FColor Stone(128,120,106),Brick(172,138,122);
  // Shop front: pilasters, stall risers, fascia with the name in gilt, a cornice.
  for(float X:{-566.f,-486.f,-274.f,-146.f,266.f,528.f,566.f}){Box(TWood,FVector(X,-7,122),FVector(24,14,244),PubGreen,170);Box(TWood,FVector(X,-9,12),FVector(30,18,24),PubDark,150);Box(TWood,FVector(X,-9,236),FVector(30,18,12),PubGreen,150);}
  Box(TWood,FVector(60,-4,20),FVector(384,8,36),PubGreen,170);Box(TWood,FVector(400,-4,42),FVector(236,8,80),PubGreen,170);for(float Z:{40.f})Box(TConcrete,FVector(60,-8,Z-1),FVector(396,22,5),Stone,200);Box(TConcrete,FVector(400,-8,83),FVector(246,22,5),Stone,200);
  Box(TWood,FVector(0,-14,272),FVector(PubW-6,28,54),PubGreen,190);Box(TWood,FVector(0,-19,302),FVector(PubW+6,40,9),PubDark,170);Box(TWood,FVector(0,-16,244),FVector(PubW+2,34,5),PubDark,170);
  Words(FVector(0,-29,272),TEXT("THE ROCKLEDGE PUB"),44,PubGilt,0,SFresh);for(int e:{-1,1})Words(FVector(e*430,-29,272),e<0?TEXT("ALES"):TEXT("SPIRITS"),20,PubGilt,0,SFresh);
  // The house above: three sash windows, a string course, a slate roof.
  const float H=PubH+290;Box(TBrick,FVector(0,Hd,PubH+146),FVector(PubW,PubD,292),Brick,300,FRotator::ZeroRotator,16|32);Solid(FVector(0,Hd,PubH+150),FVector(PubW,PubD,300));
  for(int i=-1;i<=1;i++)Window(i*360,PubH+140,104,150,PubCream,false);Trim(TConcrete,FVector(0,-10,PubH+8),FVector(PubW,20,14),Stone);Trim(TConcrete,FVector(0,-12,H-8),FVector(PubW+6,28,20),Stone);
  {FTurn M(*this,FVector(0,Hd,0),0);Gable(TBrick,PubW,PubD,H,210,24,Brick,FColor(92,96,104));Hull(FVector(0,-PubD*.25f,H+105),FVector(PubW,430,16),FRotator(0,0,-29.6f),TEXT("Wood"),false);Hull(FVector(0,PubD*.25f,H+105),FVector(PubW,430,16),FRotator(0,0,29.6f),TEXT("Wood"),false);Chimney(FVector(-420,60,H+60),190);Chimney(FVector(430,60,H+60),190);}
  Tube(TMetal,FVector(-Hw+22,-12,0),FVector(-Hw+22,-12,H-20),6,6,8,FColor(40,46,42),false);Box(TBrick,FVector(Hw+16,Hd,H*.5f),FVector(34,PubD-60,H),Mix(Brick,.6f),300);Solid(FVector(Hw+16,Hd,H*.5f),FVector(34,PubD-40,H));
  Thing(TEXT("pub_sign"),FVector(-560,-4,372),FRotator::ZeroRotator,TEXT("pub_sign"),nullptr,true);
  for(float X:{-380.f,-60.f,200.f,420.f}){Thing(TEXT("pub_swan"),FVector(X,-28,300),FRotator::ZeroRotator,nullptr,nullptr,true);}
  for(float X:{-380.f,180.f})Light(FVector(X,-92,300),FColor(255,190,112),760,2600,.7f);
  PubLeaf(-463,-1);PubLeaf(-297,1);
  // Panes that can go: whole until the scene breaks them, then what is left hangs in the frame. The match goes on without the glass.
  auto Whole=Thing(TEXT("pub_pane"),FVector(60,10,40),FRotator::ZeroRotator,TEXT("pub_pane")),Left=Thing(TEXT("pub_pane_broken"),FVector(60,10,40),FRotator::ZeroRotator,TEXT("pub_pane_broken"));if(Left)Left->SetVisibility(false);
  Thing(TEXT("pub_pane_side"),FVector(400,10,84));
  Alive([W=TWeakObjectPtr<UStaticMeshComponent>(Whole),L=TWeakObjectPtr<UStaticMeshComponent>(Left),Gone=false](AField* S,const FVector&,float) mutable{const bool Now=LastCall(S)?Behind(S,TEXT("pub_glass"))>=0:Gone||Heard(TEXT("pub_glass"))||S->Phase==1;if(Now==Gone)return;Gone=Now;if(W.IsValid())W->SetVisibility(!Gone);if(L.IsValid())L->SetVisibility(Gone);}); // while the scene plays only its own blow counts
 }
 void PubBar(){
  // The counter: customers at y below 148, the barman between 214 and 288.
  Thing(TEXT("pub_counter"),FVector(173,180,0));Solid(FVector(173,181,55),FVector(766,66,110),0,TEXT("Wood"));Thing(TEXT("pub_backbar"),FVector(200,345,0));for(int i=-1;i<=1;i++)Thing(i?TEXT("pub_bottles_a"):TEXT("pub_bottles_b"),FVector(200+i*236,345,0));Thing(TEXT("pub_board"),FVector(-217,345,146));Thing(TEXT("pub_tent"),FVector(236,172,110),FRotator(0,8,0));Thing(TEXT("pub_tent"),FVector(-168,176,110),FRotator(0,-14,0));Solid(FVector(200,318,150),FVector(712,56,300),0,TEXT("Wood"));
  {auto D=Thing(TEXT("pub_back_door"),FVector(-380,336,1),FRotator::ZeroRotator,TEXT("pub_back_door"));if(D){const FRotator Base=D->GetRelativeRotation();Alive([W=TWeakObjectPtr<UStaticMeshComponent>(D),Base,Open=-1.f](AField* S,const FVector&,float) mutable{if(!W.IsValid())return;float Want=0;
#ifdef CINEMA_READY
   const auto Film=ACinema::Of(S);if(ACinema::Busy(S)&&Film&&Film->Scene==Story::SLastCall)Want=1;
#endif
   if(Open==Want)return;Open=Want;W->SetRelativeRotation(Base+FRotator(0,82*Open,0));});}}
  TArray<FTransform> Stools;for(float X:{-140.f,-50.f,40.f,150.f,250.f,340.f,430.f})Stools.Add(FTransform(FRotator(0,X*1.7f,0),FVector(X,112,0)));Things(TEXT("pub_stool"),Stools);for(const auto& S:Stools)Solid(S.GetLocation()+FVector(0,0,38),FVector(30,30,76),0,TEXT("Wood"));
  for(float X:{-60.f,300.f})Thing(TEXT("pub_taps"),FVector(X,190,110));Thing(TEXT("pub_till"),FVector(470,192,110),FRotator(0,180,0));
  Thing(TEXT("pub_pint_half"),FVector(28,164,110.3f),FRotator(0,30,0),TEXT("glass_b"));Thing(TEXT("pub_pint"),FVector(138,163,110.3f),FRotator(0,200,0),TEXT("glass_a"));
  TArray<FTransform> Mats;for(FVector P:{FVector(28,164,110),FVector(138,163,110),FVector(-120,166,110),FVector(236,170,110),FVector(352,161,110)})Mats.Add(FTransform(FRotator(0,P.X*3,0),P-FVector(0,0,.05)));Things(TEXT("pub_mat"),Mats);
  TArray<FTransform> Pints;for(FVector P:{FVector(-118,168,110.3),FVector(352,163,110.3),FVector(378,172,110),FVector(-152,190,110)})Pints.Add(FTransform(FRotator(0,P.X,0),P));Things(TEXT("pub_pint_empty"),Pints);
 }
 void PubRoom(){
  // Two tables on the floor, a booth under the side window, fire, jukebox, coats by the door.
  const auto Table=[&](FVector P,std::initializer_list<float> Sides){Thing(TEXT("pub_table"),P);Solid(P+FVector(0,0,37),FVector(66,66,74),0,TEXT("Wood"));for(float A:Sides){const FVector W=FRotator(0,A,0).Vector();Thing(TEXT("pub_chair"),P+W*66,FRotator(0,A-90,0));Solid(P+W*66+FVector(0,0,24),FVector(40,40,48),A,TEXT("Wood"));}Thing(TEXT("pub_mat_b"),P+FVector(14,-10,74));Thing(TEXT("pub_pint"),P+FVector(14,-10,74.4));Thing(TEXT("pub_pint_empty"),P+FVector(-16,12,74));Thing(TEXT("pub_candle"),P+FVector(0,2,74));};
  Table(FVector(150,-215,0),{20,170});Table(FVector(-170,-40,0),{-60,110});
  for(float Y:{-318.f,-78.f}){Thing(TEXT("pub_bench"),FVector(462,Y,0),FRotator(0,Y<-200?180:0,0));Solid(FVector(462,Y+(Y<-200?-1:1)*4,50),FVector(186,52,100),0,TEXT("Wood"));}Thing(TEXT("pub_table_long"),FVector(466,-198,0));Solid(FVector(466,-198,38),FVector(170,64,76),0,TEXT("Wood"));
  Thing(TEXT("pub_pint"),FVector(430,-180,76));Thing(TEXT("pub_whisky"),FVector(500,-214,76));Thing(TEXT("pub_candle"),FVector(462,-198,76));
  // The wall of the booth is panelled to above the heads, so the side window shows dark wood and not a lit wall from the street.
  {TGuardValue<int> G(Band,1);FTurn A(*this,FVector(554,-234,0),-90);Box(TWood,FVector(0,-1.5f,158),FVector(218,3,96),PubOak,150,FRotator::ZeroRotator,8);Box(TWood,FVector(0,-4,208),FVector(222,10,6),PubDark,150);for(int i=0;i<=4;i++)Box(TWood,FVector(-106+i*53,-3.5f,158),FVector(7,4,96),PubDark,130);}
  Thing(TEXT("pub_fireplace"),FVector(-555,60,0),FRotator(0,90,0));Solid(FVector(-530,60,62),FVector(54,176,124),0,TEXT("Stone"));if(!Blind)if(auto Fire=TorchFlame(Root,At(FVector(-528,60,18))))Fire->SetCullDistance(3500);Noise(FAtmosphere::Fire,FVector(-520,60,40));
  Thing(TEXT("pub_jukebox"),FVector(-516,238,0),FRotator(0,90,0),TEXT("pub_jukebox"));Solid(FVector(-520,238,75),FVector(64,92,150),0,TEXT("Wood"));
  Thing(TEXT("pub_coats"),FVector(-554,-190,130),FRotator(0,90,0));Thing(TEXT("pub_dartboard"),FVector(554,64,173),FRotator(0,-90,0));
  for(int i=0;i<6;i++){static const float Px[]={-436,-496},Pz[]={190,180};if(i<2)Thing(*FString::Printf(TEXT("pub_picture_%d"),i),FVector(Px[i],345,Pz[i]),FRotator::ZeroRotator);}Thing(TEXT("pub_picture_2"),FVector(555,-60,196),FRotator(0,-90,0));Thing(TEXT("pub_picture_3"),FVector(-555,60,206),FRotator(0,90,0));
  // The television, on its bracket over the end of the bar.
  Thing(TEXT("pub_tv"),FVector(-205,322,206),FRotator(0,54,0),TEXT("pub_tv"));auto Glass=Thing(TEXT("pub_tv_screen"),FVector(-205,322,206),FRotator(0,54,0),TEXT("pub_tv_screen"));
  auto Glow=Light(FVector(-160,284,232),FColor(150,186,255),520,1500,.35f);
  if(Glow&&Glass)Alive([L=TWeakObjectPtr<UPointLightComponent>(Glow),G=TWeakObjectPtr<UStaticMeshComponent>(Glass),M=Glass->CreateDynamicMaterialInstance(0),Dead=false](AField* S,const FVector&,float) mutable{if(!L.IsValid())return;Dead=LastCall(S)?Behind(S,TEXT("tv_dead"))>=0:Dead||Heard(TEXT("tv_dead"));const float C=S->GetWorld()->GetTimeSeconds(),K=Dead?0:.72f+.22f*FMath::PerlinNoise1D(C*1.7f)+.10f*FMath::PerlinNoise1D(C*9);L->SetIntensity(1500*K);if(M)M->SetScalarParameterValue(TEXT("On"),K);});
 }
 void PubLights(){
  for(float X:{-60.f,150.f,360.f}){Thing(TEXT("pub_lamp"),FVector(X,176,PubH-5));Light(FVector(X,170,206),FColor(255,198,138),430,2000,.35f);}
  Light(FVector(200,300,180),FColor(255,190,126),460,1700,.2f);Light(FVector(60,-250,214),FColor(255,198,142),640,2400,.35f); // the last one stands behind the big window: from the street the glass glows and the backs at the bar are dark against it
  Light(FVector(-506,60,46),FColor(255,122,44),620,2300,.4f,4);
  for(float X:{-100.f,240.f}){Thing(TEXT("pub_sconce"),FVector(X+(X<0?-100:32),-345,176),FRotator(0,180,0));}Light(FVector(-200,-316,190),FColor(255,194,132),420,1000,.25f);Thing(TEXT("pub_lamp"),FVector(462,-198,PubH-5));Light(FVector(462,-198,196),FColor(255,192,130),400,650,.3f);Thing(TEXT("pub_lamp"),FVector(-60,-150,PubH-5));Thing(TEXT("pub_lamp"),FVector(150,-215,PubH-5));Light(FVector(-60,-150,210),FColor(255,194,134),520,1600,.3f);
 }
 // What the town had standing where the pub stands in the story: drawn pines and what lies about on the ground. Nothing of it stops anybody, so only the picture changes.
 void PubClear(){
  if(!Tale()||Blind||Baking())return;FTurn T(*this,PubSpot,PubYaw);const FTransform Room=F;TArray<UHierarchicalInstancedStaticMeshComponent*> All;Field->GetComponents(All);int32 Trees=0,Bits=0;
  for(auto C:All){const auto Mesh=C->GetStaticMesh();if(!Mesh)continue;const bool Pine=Mesh->GetName().StartsWith(TEXT("Pine_"));const FVector Mid=Mesh->GetBoundingBox().GetCenter();TArray<int32> Out;
   for(int32 i=0;i<C->GetInstanceCount();i++){FTransform At_;C->GetInstanceTransform(i,At_,true);const auto In=[&](FVector P,double M){P=Room.InverseTransformPosition(P);return FMath::Abs(P.X)<PubW*.5+M&&FMath::Abs(P.Y)<PubD*.5+M;};
    const FVector Trunk=At_.TransformPosition(FVector(Mid.X,Mid.Y,0)),P=At_.GetLocation();if(Pine?In(Trunk,70)||In(P,70):In(P,10)&&P.Z<Lift+20)Out.Add(i);}
   if(Out.Num()){(Pine?Trees:Bits)+=Out.Num();C->RemoveInstances(Out);}}
  UE_LOG(LogTemp,Display,TEXT("SETS pub: %d pines and %d bits of litter taken out of the room"),Trees,Bits);PubEvening();
 }
 void PubMarks(){
  Mark(TEXT("pub"),FVector(95,40,0),90);Mark(TEXT("pub_stool_a"),FVector(150,112,0),90);Mark(TEXT("pub_stool_b"),FVector(40,112,0),90);Mark(TEXT("pub_bar"),FVector(95,70,0),90);Mark(TEXT("pub_barman"),FVector(95,250,0),-90);Mark(TEXT("pub_barman_b"),FVector(215,250,0),-90);Mark(TEXT("pub_back"),FVector(-330,270,0),90);
  Mark(TEXT("pub_bar_top"),FVector(95,164,110),-90);Mark(TEXT("pub_glass_a"),FVector(138,163,110),-90);Mark(TEXT("pub_glass_b"),FVector(28,164,110),-90);
  Mark(TEXT("pub_tv"),FVector(-130,60,0),105);Mark(TEXT("pub_tv_screen"),FVector(-197,316,232),-36);Mark(TEXT("pub_window"),FVector(60,-360,138),-90);Mark(TEXT("pub_window_stand"),FVector(-40,-270,0),-90);
  Mark(TEXT("pub_table_a"),FVector(150,-215,0),-90);Mark(TEXT("pub_table_b"),FVector(-170,-40,0),-90);Mark(TEXT("pub_booth"),FVector(462,-198,0),180);Mark(TEXT("pub_jukebox"),FVector(-420,238,0),180);
  Mark(TEXT("pub_door"),FVector(-380,-250,0),-90);Mark(TEXT("pub_door_handle"),FVector(-388,-346,104),90);Mark(TEXT("pub_out"),FVector(-380,-480,-Lift),-90);Mark(TEXT("pub_front"),FVector(-170,-1240,-Lift),84);
  Mark(TEXT("street_first"),FVector(-60,-1000,-Lift),90);Mark(TEXT("pub_street_victim"),FVector(130,-1180,-Lift),90);Mark(TEXT("s01_out_fields"),FVector(-330,-210,0),-90);Mark(TEXT("s01_out_tompkins"),FVector(-420,-180,0),-90);
  Lamp(FVector(250,-1240,-Lift),0,true,FColor(255,186,112));
 }
 void TownMarks(){ // out in the town, world space
  if(!Tale())return;
  Mark(TEXT("patient_gate"),FVector(-4200,4700,0),0);Mark(TEXT("patient_in"),FVector(-4200,4700,0),0);Mark(TEXT("zero"),FVector(-4200,4700,0),0);Mark(TEXT("patient_stand"),FVector(-1950,4720,0),180);Mark(TEXT("patient_stand_2"),FVector(-2030,4600,0),180);Mark(TEXT("patient_fall"),FVector(-2500,4700,0),0);
  Mark(TEXT("subway_stairs"),FVector(1750,1120,12),90);Mark(TEXT("metro_stairs"),FVector(1750,1120,12),90);Mark(TEXT("stairs"),FVector(1750,1060,12),90);Mark(TEXT("subway_stairs_down"),FVector(1750,1430,-132),90);
 }
