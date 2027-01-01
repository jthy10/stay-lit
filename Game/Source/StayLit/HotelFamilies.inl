// Floor 12: 1204, where two families have lived since it began, and the hallway outside, which knows it.
// Everything here is called in the space of the storey: z 0 is floor 12, x and y are the world. Owner: the writer of the last scenes.
//
// 1204 is the stage of s22. What the scene needs, and nothing may stand in: the passage and the strip x -385..-150 from the door to
// y -505 (people walk and kneel there), and between it and the east wall, y -200..-480, nothing higher than about 80 (the cameras).
// The beds stood against the door until a minute ago: one is back by the bathroom wall, the other was shoved under the window.
//
//   x -394      -267 -255                  -6
//      | passage  | tub (full of water)     |   y  74
//      |          : door     basin   toilet |
//      |          +-------------------------+   y -150
//      |  free          | bed, head north   |
//      |                |-------------------|   y -374
//      |                      dresser, TV   |
//      | phone                minibar       |
//      | bed, head west | desk  | wardrobe  |   y -676
//      +------------= window =--------------+
struct FHotelFamilies:FHotelFurnish {
 // ---- a child's drawing, 30 x 21, taped to a wall: in the plane y 0, facing -Y. U to the right as one looks at it, V up, in cm from the middle.
 int Wax_=0; // every stroke lies a hair over the one before, or they flicker through each other
 void Crayon(std::initializer_list<FVector2D> P,FColor C,float W=.55f){
  const FVector2D* A=P.begin();const float Deep=-.6f-.02f*Wax_++;for(int i=1;i<int(P.size());i++){const FVector2D D=(A[i]-A[i-1]).GetSafeNormal()*W*.5f,N(-D.Y,D.X);const auto Q=[&](FVector2D V){return FVector(-V.X+R.FRandRange(-.16f,.16f),Deep,V.Y+R.FRandRange(-.16f,.16f));};FVector V[4]={Q(A[i-1]-D-N),Q(A[i]+D-N),Q(A[i]+D+N),Q(A[i-1]-D+N)};
   if(FVector::CrossProduct(V[1]-V[0],V[2]-V[0]).Y>0)Swap(V[1],V[3]);Quad(TFine,V[0],V[1],V[2],V[3],C,60);}
 }
 void Person(float U,float V,float H,FColor Coat,FColor Hair,bool Skirt=false,bool Star=false,FColor Skin=FColor(228,178,146)){ // V: the feet
  const float K=H/12;const auto P=[&](float X,float Y){return FVector2D(U+X*K,V+Y*K);};const FColor Ink(40,38,44);
  Crayon({P(-1.4f,0),P(-.6f,4.4f),P(0,4.6f),P(.6f,4.4f),P(1.4f,0)},Ink,.45f);Crayon({P(-3.4f,5.4f),P(0,7.6f),P(3.4f,5.4f)},Ink,.45f);
  if(Skirt){Crayon({P(0,8.2f),P(-2.1f,3.9f),P(2.1f,3.9f),P(0,8.2f)},Coat,1.1f*K);Crayon({P(0,7),P(0,4)},Coat,1.9f*K);}else Crayon({P(0,8.2f),P(0,4.6f)},Coat,2.3f*K);
  Crayon({P(-.75f,10),P(.75f,10)},Skin,2.3f*K);Crayon({P(-1.3f,10),P(-.7f,11.4f),P(.7f,11.4f),P(1.3f,10),P(.7f,8.7f),P(-.7f,8.7f),P(-1.3f,10)},Ink,.45f);Crayon({P(-1.2f,11.1f),P(0,11.8f),P(1.2f,11.1f)},Hair,1.1f*K);Crayon({P(-.6f,9.7f),P(0,9.3f),P(.6f,9.7f)},FColor(190,40,36),.35f);for(int e:{-1,1})Crayon({P(e*.5f-.12f,10.45f),P(e*.5f+.12f,10.45f)},FColor(24,22,26),.38f);
  if(Star)Crayon({P(.5f,7.3f),P(1.5f,7.3f),P(.7f,6.6f),P(1,7.8f),P(1.3f,6.6f),P(.5f,7.3f)},FColor(224,176,40),.4f);
 }
 void Drawing(FVector P,float Yaw,int Which,float Tilt=0){
  if(Blind)return;FTurn T(*this,P,Yaw);const FTransform Old=F;F=FTransform(FRotator(Tilt,0,0))*F;
  const FColor Paper_(226,222,208),Ink(40,38,44),Sun(236,184,38),Red(186,44,38),Blue(48,84,160),Green(58,122,62),Brown(112,72,44),Night_(34,38,72),Fair(196,150,70),Dark(122,78,50);Wax_=0;
  Quad(TFine,FVector(-15,-.5,-10.5),FVector(15,-.5,-10.5),FVector(15,-.5,10.5),FVector(-15,-.5,10.5),Paper_,200);
  for(int e:{-1,1})Quad(TFine,FVector(e*12-2.2,-.7,8.6),FVector(e*12+2.2,-.7,8.6),FVector(e*12+2.2,-.7,12),FVector(e*12-2.2,-.7,12),FColor(196,186,150),200);
  using V=FVector2D;const auto Up_=[&](float U,float W,float Rd,FColor C){for(int k=0;k<7;k++){const float A=k*PI/3.5f;Crayon({V(U+FMath::Cos(A)*Rd,W+FMath::Sin(A)*Rd),V(U+FMath::Cos(A)*Rd*1.8f,W+FMath::Sin(A)*Rd*1.8f)},C,.5f);}for(int k=0;k<4;k++){const float A=k*PI/4;Crayon({V(U-FMath::Cos(A)*Rd*.5f,W-FMath::Sin(A)*Rd*.5f),V(U+FMath::Cos(A)*Rd*.5f,W+FMath::Sin(A)*Rd*.5f)},C,Rd*.85f);}};
  switch(Which){
   case 0:Crayon({V(-6,-7),V(-6,1),V(0,6),V(6,1),V(6,-7),V(-6,-7)},Red,.8f);Crayon({V(-1.2f,-7),V(-1.2f,-2.5f),V(1.6f,-2.5f),V(1.6f,-7)},Brown);Crayon({V(-4.6f,-1),V(-4.6f,-3.6f),V(-2.4f,-3.6f),V(-2.4f,-1),V(-4.6f,-1)},Blue);Crayon({V(-14,-7.4f),V(-7,-7),V(3,-7.5f),V(14,-7)},Green,1.2f);Up_(10.5f,6.5f,1.7f,Sun);Crayon({V(10,-7),V(10,-1)},Brown,1.1f);Crayon({V(8,0),V(12,1.4f),V(8.4f,2.6f),V(11,3.6f)},Green,1.6f);break;     // home
   case 1:Person(-10,-8,14,Blue,Brown,false,true);Person(-4,-8,12.6f,Red,Fair,true);Person(.6f,-8,8.6f,Sun,Fair,true);Crayon({V(5,-8),V(5,7)},FColor(170,166,150),.3f);Up_(11,5.5f,1.6f,Sun);Crayon({V(6.6f,-6),V(8.6f,-3.8f),V(10.6f,-6),V(12.6f,-3.8f)},Green,.9f);break;                   // Mia: her father with his star, her mother, she herself
   case 2:Person(-9.5f,-8,14.4f,Green,Ink,false,true,Dark);Person(-3,-8,12.4f,FColor(128,60,130),Ink,true,false,Dark);Person(2.4f,-8,9.4f,Red,Ink,false,false,Dark);Crayon({V(8,-7),V(8,2),V(13,2),V(13,-7),V(8,-7)},Brown);Crayon({V(8.6f,-4),V(12.4f,-4)},Sun,3);Crayon({V(8.4f,3),V(12.6f,3)},FColor(190,186,176),1.6f);break;   // Danny: his father, his mother, he himself, and a very large beer
   case 3:for(int i=0;i<9;i++)Crayon({V(-14,9.4f-i*2.1f),V(14,9-i*2.1f)},Night_,1.9f);Crayon({V(-4,-10),V(-4,7),V(4,7),V(4,-10)},FColor(150,140,128),.9f);for(int i=0;i<5;i++)for(int e:{-1,1})if(i!=4||e>0)Crayon({V(e*2-.7f,-7+i*2.7f),V(e*2+.7f,-7+i*2.7f)},Ink,1.3f);Crayon({V(1.1f,3.8f),V(2.9f,3.8f)},Sun,2.2f);Up_(2,3.8f,1.9f,Sun);break;                    // the tower at night, one window lit
   case 4:Crayon({V(-13,-2),V(-5,-2),V(-5,-4.4f),V(-13,-4.4f),V(-13,-2)},Red,.9f);Crayon({V(-5,-1.6f),V(-3,-.6f),V(-3,-5.8f),V(-5,-4.8f)},Ink,.8f);for(int i=-3;i<=3;i++)Crayon({V(-2,-3.2f+i*.5f),V(14,-3.2f+i*2.5f)},Sun,1);break;                                              // a flashlight
   case 5:Crayon({V(-14,-3),V(-10,-2),V(-6,-3.4f),V(-2,-2),V(2,-3.4f),V(6,-2),V(10,-3.4f),V(14,-2.4f)},Blue,1);for(int i=0;i<3;i++)Crayon({V(-14,-5-i*1.9f),V(14,-5.2f-i*1.9f)},Blue,1.3f);Crayon({V(-6,-1.6f),V(-4,-4),V(4,-4),V(6,-1.6f),V(-6,-1.6f)},Brown,1);Crayon({V(0,-1.6f),V(0,7),V(5,-.4f),V(0,-.4f)},Red,.8f);Up_(-10,6,1.7f,Sun);break;  // the holiday
   default:for(int i=0;i<34;i++)Crayon({V(-12+(i%17)*.8f+R.FRandRange(-1,1),R.FRandRange(-8,-2)),V(-7+(i%17)*1.1f+R.FRandRange(-1,1),R.FRandRange(2,8))},Ink,1.2f);Crayon({V(-13,-9),V(13,8.6f)},Red,1);Crayon({V(-13,8.6f),V(13,-9)},Red,1);break;                                                     // what is in the hallway, crossed out
  }
  F=Old;
 }
 // A flat rag of paper with a hand's writing. In the plane of the wall, facing -Y.
 void Note_(FVector P,float Yaw,std::initializer_list<const TCHAR*> Lines){
  if(Blind)return;FTurn T(*this,P,Yaw);Quad(TFine,FVector(-11,0,-8),FVector(11,0,-8),FVector(11,0,8),FVector(-11,0,8),FColor(222,216,196),200);Quad(TFine,FVector(-2.4,-.2,6),FVector(2.4,-.2,6),FVector(2.4,-.2,9.4),FVector(-2.4,-.2,9.4),FColor(196,186,150),200);
  float Z=4.4f;for(const TCHAR* L:Lines){Words(FVector(0,-.6,Z-1),L,2.5f,FColor(26,28,52));Z-=3.8f;}
 }
 void Bear(FVector P,float Yaw){if(Blind)return;FTurn T(*this,P,Yaw);const FColor Fur(140,96,58),Pale(188,152,108);Soft(TCloth,FVector(0,0,0),FVector(15,12,17),Fur,FRotator::ZeroRotator,.7f);Soft(TCloth,FVector(0,1,14),FVector(12,11,11),Fur,FRotator::ZeroRotator,.8f);Soft(TCloth,FVector(0,6,16),FVector(5,4,4),Pale,FRotator::ZeroRotator,.8f);
  for(int e:{-1,1}){Soft(TCloth,FVector(e*4.6,1,22),FVector(4,3,4),Fur,FRotator::ZeroRotator,.8f);Soft(TCloth,FVector(e*8.5,3,7),FVector(5,5,10),Fur,FRotator(e*24,0,0),.7f);Soft(TCloth,FVector(e*5,9,0),FVector(6,12,6),Fur,FRotator::ZeroRotator,.7f);Tube(TDark,FVector(e*2.2,6,21),FVector(e*2.2,7,21),.7f,.5f,6,FColor(12,10,10));}}
 void Mug(FVector P,FColor C){Tube(TFine,P,P+FVector(0,0,8),3.6f,4,12,C,false);Tube(TDark,P+FVector(0,0,6.6),P+FVector(0,0,6.7),3.6f,3.6f,12,FColor(30,20,14));}
 void Candle_(FVector P,float H,bool On){Tube(TFine,P,P+FVector(0,0,H),2.6f,2.5f,10,FColor(214,200,166));Tube(TBrass,P,P+FVector(0,0,1),6,6,14,Gilt);if(On){Tube(TGlow,P+FVector(0,0,H+.6f),P+FVector(0,0,H+4),.9f,.15f,8,FColor(255,170,70),false);}}

 void Room1204(){
  const FColor T(236,230,220),Oak=FColor::White,Curtain_(128,52,50);FOwn Own(*this,FVector(-200,-300,20));
  // ---- colliders first: the same on every machine
  Prop(TEXT("h_bed_slept"),FVector(-92,-267,0),180,1,T,TEXT("Wood"));Prop(TEXT("h_bed_slept"),FVector(-286,-592,0),-90,1,T,TEXT("Wood"));
  Prop(TEXT("h_nightstand"),FVector(-372,-484,0),-90,1,Oak,TEXT("Wood"));Prop(TEXT("h_dresser"),FVector(-31,-443,0),90,1,Oak,TEXT("Wood"));Prop(TEXT("h_minibar"),FVector(-32,-535,0),90);
  Prop(TEXT("h_wardrobe"),FVector(-37,-618,0),90,1,Oak,TEXT("Wood"));Prop(TEXT("h_desk"),FVector(-124,-647,0),0,.92f,Oak,TEXT("Wood"));Prop(TEXT("h_deskchair"),FVector(-132,-578,0),196,1,T,TEXT("Wood"),.8f);
  Prop(TEXT("h_tub"),FVector(-95,30,0),180);Prop(TEXT("h_toilet"),FVector(-50,-108,0),0,1,Oak,TEXT("Stone"));Prop(TEXT("h_vanity"),FVector(-138,-117,0),0,1,Oak,TEXT("Stone"));Leaf(FVector(-251,-61,0),-88,80,204,0);Prop(TEXT("trashbag"),FVector(-220,47,0),0,.84f,FColor::White,TEXT("Cloth"));
  // The light they kept on in the window. The scene and the player find the room by it.
  Model(TEXT("h_lamp_bed"),FVector(-164,-652,70),0);Light(FVector(-164,-640,112),Warm,760,3000,.5f);
  Light(FVector(-176,-112,116),FColor(255,172,96),330,620,.4f);Fitting_(FVector(-330,-40,282),true,Warm,620,2300);Fitting_(FVector(-200,-400,282),false,Warm);
  Sconce_(FVector(-385,-330,176),-90,true,Oak,1100);Light(FVector(-215,-330,214),Warm,640,1500,.3f); // the wall with the drawings, and a glow for the rest: from the door one sees at once that somebody lives here
  Fragile(FTelly,FVector(-12,-443,124),FVector(98,7,58),90);if(Blind)return;

  // ---- a normal hotel room
  Model(TEXT("h_mirror"),FVector(-138,-141,112),0);Model(TEXT("h_mirror_tall"),FVector(-391,-208,18),-90);Model(TEXT("h_picture_large"),FVector(-391,-592,176),-90,.9f);Model(TEXT("h_picture_a"),FVector(-92,-158.5f,168),180);Model(TEXT("h_towels"),FVector(-13,-52,120),90);
  Box(TDark,FVector(-9.6f,-443,124),FVector(5,98,58),FColor(14,14,15),160);Box(TGlass,FVector(-12.4f,-443,125),FVector(.8f,92,51),FColor(16,18,20),160);Tube(TDark,FVector(-8,-430,80),FVector(-8,-430,96),.8f,.8f,6,FColor(12,12,12),false);
  Box(TBrass,FVector(-200,-662,268),FVector(330,3,3),Gilt,100);Curtain(-326,76,266,62,-662,Curtain_);Curtain(-88,76,266,56,-662,Curtain_);
  Box(TBrass,FVector(-95,-9,204),FVector(172,2.4f,2.4f),Gilt,100);Curtain(-34,24,202,44,-9,FColor(206,200,184));
  Quad(TWater,FVector(-168,4,43),FVector(-22,4,43),FVector(-22,56,43),FVector(-168,56,43),FColor(36,48,50),200);  // the tub is their well

  // ---- six people, and nobody knows for how long
  Soft(TCloth,FVector(-96,-318,61),FVector(150,96,13),FColor(122,58,46),FRotator(0,6,0),.5f,.16f);Soft(TCloth,FVector(-60,-236,64),FVector(84,70,15),FColor(70,88,104),FRotator(0,-24,0),.6f,.2f);
  Soft(TCloth,FVector(-250,-585,61),FVector(104,140,13),FColor(66,96,82),FRotator(0,-5,0),.5f,.16f);Soft(TCloth,FVector(-214,-640,66),FVector(58,44,13),FColor(206,170,92),FRotator(0,18,0),.6f,.2f);Soft(TCloth,FVector(-330,-640,72),FVector(40,58,14),T,FRotator(0,8,0),.62f);
  Bear(FVector(-338,-566,64),-62);
  Model(TEXT("suitcase"),FVector(-10,-604,222),84,1,T,FRotator(0,0,90));Model(TEXT("suitcase_b"),FVector(-10,-612,246),97,1,T,FRotator(0,0,90));Model(TEXT("suitcase_b"),FVector(-222,-106,0),90,.9f,T);
  Model(TEXT("h_phone"),FVector(-372,-482,58),-78);Note_(FVector(-393.4f,-484,104),90,{TEXT("9 FOR OUTSIDE"),TEXT("LET IT RING")});
  // the larder on the dresser: counted, in rows
  for(int i=0;i<3;i++)Model(TEXT("cans"),FVector(-22-i*10,-480+(i%2)*7,80),90+R.FRandRange(-6,6),1,Worn());Model(TEXT("bottles"),FVector(-17,-430,80),90,.86f,T);Model(TEXT("medkit"),FVector(-34,-396,80),78,.8f);for(int i=0;i<6;i++)Mug(FVector(-24-(i%2)*11,-522-(i/2)*12,60),i%3==0?FColor(196,190,176):i%3==1?FColor(92,112,128):FColor(150,70,56));
  for(int k=0;k<4;k++)Tube(TFine,FVector(-46,-452+(k%2),80+k*1.3f),FVector(-46,-452+(k%2),81.3f+k*1.3f),7,11,18,FColor(206,202,190));Model(TEXT("carton"),FVector(-108,-398,0),12,.9f,Worn());
  // the desk: Danny's and Mia's
  for(int i=0;i<4;i++)Box(TFine,FVector(-118+i*7,-644+(i%2)*9,70.3f+i*.22f),FVector(30,21,.2f),FColor(226,222,208),200,FRotator(0,R.FRandRange(-34,34),0));static const FColor Wax[]={FColor(186,44,38),FColor(48,84,160),FColor(236,184,38),FColor(58,122,62),FColor(34,38,72),FColor(128,60,130)};
  for(int i=0;i<9;i++){const FVector Q(R.FRandRange(-136,-78),R.FRandRange(-668,-626),71.6f);const float A=R.FRandRange(0,2*PI);Tube(TFine,Q,Q+FVector(FMath::Cos(A)*7,FMath::Sin(A)*7,0),.5f,.5f,6,Wax[i%6]);}
  Candle_(FVector(-176,-126,88),9,true);Candle_(FVector(-80,-668,70),6,false);Candle_(FVector(-388+9,-467,58),5,false);
  // toothbrushes, six of them, and what is left of the soap
  Tube(TGlass,FVector(-104,-130,88),FVector(-104,-130,98),3.4f,3.8f,12,FColor(120,130,130),false);for(int i=0;i<6;i++){const float A=i*PI/3;Tube(TFine,FVector(-104,-130,89),FVector(-104+FMath::Cos(A)*5,-130+FMath::Sin(A)*5,107),.45f,.45f,5,Wax[i]);}
  // Pictures, at the height a child reaches. The best place, by the window, is for the two fathers.
  Drawing(FVector(-372,-675.6f,132),180,1,3);Drawing(FVector(-372,-675.4f,158),180,2,-4);
  Drawing(FVector(-393.6f,-282,112),90,0,-3);Drawing(FVector(-393.6f,-318,104),90,5,4);Drawing(FVector(-393.6f,-322,130),90,3,-2);Drawing(FVector(-393.6f,-357,116),90,4,5);Drawing(FVector(-393.6f,-394,108),90,6,-7);
  Drawing(FVector(-267.4f,-102,116),-90,5,-4);Drawing(FVector(-267.4f,-136,108),-90,0,6);Drawing(FVector(-67.6f,-590,134),-90,3,3);
  // where the beds were dragged to the door and back
  for(int e:{-1,1}){Stain(GDrag,FVector(-331+e*34,-60,.3f),34,250,0,FColor(70,64,56));Stain(GDrag,FVector(-300+e*40,-330,.3f),34,330,e*6-14,FColor(70,64,56));}Stain(GDirt,FVector(-330,30,.4f),110,90,0,FColor(82,76,66));Stain(GDirt,FVector(-270,-420,.4f),220,200,40,FColor(92,86,76));
  Strew(Span(-380,-500,-200,-170),.5f,5,{LPaper});
 }

 // The corridor side of the leaf, in the space of the leaf: hinge at x 0, 92 wide, the corridor at +Y. They have been at it for days.
 void LeafMarks(){
  if(Blind)return;FOwn Own(*this,FVector(46,4,90));const FColor Raw(176,140,98);
  for(int i=0;i<13;i++){const float X=R.FRandRange(14,74),Z=R.FRandRange(58,168),L=R.FRandRange(12,38),Lean=R.FRandRange(-16,16);for(int k=0;k<4;k++)Box(TWood,FVector(X+k*2.6f+R.FRandRange(-.4f,.4f),4,Z+R.FRandRange(-3,3)),FVector(.8f,.7f,L*R.FRandRange(.7f,1)),Mix(Raw,R.FRandRange(.6f,1)),80,FRotator(Lean,0,0));}
  FTurn S(*this,FVector(46,4.2f,0),180);Grime(GArt+AHands,4,118,74,86,Mix(Gore,.7f),.4f);Grime(GBlood,-12,66,60,84,Gore,.5f);
 }

 // The hallway of floor 12. It comes on top of what every guest floor has. 190 stay free all the way.
 void Families_(const FPlan& P){
  FOwn Own(*this,FVector(-700,200,20));const FColor T=FColor::White;
  // Somebody shut the corridor on both sides once, and somebody pulled it open again.
  Prop(TEXT("h_dresser"),FVector(-1060,289,0),180,1,T,TEXT("Wood"));Prop(TEXT("h_dresser"),FVector(-740,111,0),0,1,T,TEXT("Wood"));Solid(FVector(66,115,36),FVector(150,52,72),0,TEXT("Metal"));if(Blind)return;
  Model(TEXT("h_easychair"),FVector(-1072,286,164),24,1,T,FRotator(0,0,178));Soft(TCloth,FVector(-742,96,80),FVector(150,20,88),FColor(206,200,186),FRotator(0,0,6),.3f,.05f);Model(TEXT("h_deskchair"),FVector(-690,118,80),200,1,T,FRotator(0,0,8));
  Model(TEXT("h_trolley_food"),FVector(140,115,36),90,.9f,T,FRotator(0,0,90));for(int k=0;k<5;k++){const FVector Q(R.FRandRange(-60,40),R.FRandRange(110,170),.6f);Tube(TFine,Q,Q+FVector(0,0,1.2f),7,11,16,FColor(206,202,190));}
  // a string with tins across the way: cut on one side
  for(int i=0;i<7;i++){const FVector A(-1180+FMath::Sin(i*1.3f)*7,308-i*26,1.4f),B(-1180+FMath::Sin((i+1)*1.3f)*7,282-i*26,1.4f);Tube(TDark,A,B,.35f,.35f,4,FColor(150,140,120),false);if(i%2)Model(TEXT("cans"),A+FVector(6,0,0),R.FRandRange(0,360),.8f,Worn(),FRotator(0,0,86));}Tube(TDark,FVector(-1180,308,1.4f),FVector(-1180,313,42),.35f,.35f,4,FColor(150,140,120),false);
  for(float X:{-190.f,-158.f})Model(TEXT("pot"),FVector(X,108,0),X,.9f,Worn());   // rain water, from the ceiling
  Stain(GPuddle,FVector(-172,130,.5f),150,110,0,FColor(18,22,22));
  Note_(FVector(-475,85.2f,150),180,{TEXT("GONE DOWN"),TEXT("FOR WATER"),TEXT("BACK BY 6")});Note_(FVector(325,85.2f,150),180,{TEXT("NOBODY HERE"),TEXT("PLEASE GO ON")});
  for(int i=0;i<2;i++)Shroud(FVector(-1520+i*230,121,0),i?-84:92);               // the first ones were still laid out, with a sheet over them
  // What came after them. It walks up from the stairs and from the lifts, and it all ends at one door.
  for(int i=0;i<9;i++){const float X=-1560+i*142;Stain(i%3==1?GPuddle:GDrag,FVector(X,200+FMath::Sin(i*1.9f)*46,.6f),i%3==1?150:270,i%3==1?120:84,FMath::Sin(i*2.3f)*13,Mix(Gore,.45f+.05f*i));}
  for(int i=0;i<4;i++)Stain(GDrag,FVector(-215-i*26,500-i*104,.7f),84,210,-14,Mix(Gore,.8f));Stain(GBlood,FVector(-325,128,.8f),210,130,0,Gore);Stain(GDrag,FVector(-325,170,.9f),130,190,4,Gore);
  {FTurn S(*this,FVector(-325,86,0),180);for(int e:{-1,1}){Grime(GClaw,e*82,112,64,104,FColor(26,20,16),.9f);Grime(GBlood,e*76,70,60,90,Gore,1.1f);}Grime(GArt+AHands,-98,142,78,88,Mix(Gore,.8f),1.3f);Grime(GDrag,112,96,150,46,Mix(Gore,.8f),1.2f);}
  {FTurn S(*this,FVector(-347,314,0),0);Grime(GClaw,0,120,76,96,FColor(26,20,16),.9f);Grime(GBlood,8,80,70,80,Gore,1.1f);}
  Strew(Span(-1500,96,-420,306),.6f,16,{LPaper,LSplinter,LRubble});Strew(Span(-420,96,-230,250),.6f,8,{LSplinter,LSplinter,LRubble});Noise(FAtmosphere::Flies,FVector(-1400,121,40));
 }
};
