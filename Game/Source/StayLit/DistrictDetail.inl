// Modular district architecture. Visual pieces are batched by material; only solid
// buildings and obstacles receive collision so their trim stays inexpensive.
struct FDistrictDetail {
 UWorld* World;
 USceneComponent* Root;
 FBatch Masonry, Timber, Metal, Dark, Glow, Pavement;
 int32 Buildings=0, Details=0;

 static void Box(FBatch& Batch,const FVector& Center,const FVector& Size,FColor Tint,float Tile=180.f){
  const FVector Half=Size*.5;
  FVector Vertices[8];
  for(int Index=0;Index<8;Index++)Vertices[Index]=Center+FVector(Index&1?Half.X:-Half.X,Index&2?Half.Y:-Half.Y,Index&4?Half.Z:-Half.Z);
  const int32 Faces[6][4]={{0,4,6,2},{1,3,7,5},{0,1,5,4},{2,6,7,3},{0,2,3,1},{4,5,7,6}};
  for(const auto& Face:Faces){
   const FVector A=Vertices[Face[0]],B=Vertices[Face[1]],C=Vertices[Face[2]],D=Vertices[Face[3]];
   const FVector Normal=FVector::CrossProduct(B-A,C-A).GetSafeNormal();
   const double U=FVector::Distance(A,B)/Tile,V=FVector::Distance(A,D)/Tile;
   const int32 Start=Batch.P.Num();
   Batch.P.Append({A,B,C,D});Batch.N.Append({Normal,Normal,Normal,Normal});
   Batch.UV.Append({FVector2D(0,0),FVector2D(U,0),FVector2D(U,V),FVector2D(0,V)});
   Batch.C.Append({Tint,Tint,Tint,Tint});Batch.I.Append({Start,Start+2,Start+1,Start,Start+3,Start+2});
  }
 }

 bool FindGround(FVector2D Point,float& Ground) const{
  FHitResult Hit;
  const FVector Top(Point.X,Point.Y,1100),Bottom(Point.X,Point.Y,-500);
  if(!World->LineTraceSingleByChannel(Hit,Top,Bottom,ECC_Visibility)||Hit.ImpactNormal.Z<.85)return false;
  Ground=Hit.ImpactPoint.Z;
  return Ground>-200&&Ground<450;
 }

 bool RoomFor(const FVector& Center,const FVector& Size) const{
  FVector Half=Size*.5;
  Half.Z=FMath::Max(5.,Half.Z-12.);
  return !World->OverlapBlockingTestByChannel(Center,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeBox(Half));
 }

 void Solid(const FVector& Center,const FVector& Size){
  auto Collision=Part<UBoxComponent>(Root,Center);
  Collision->SetBoxExtent(Size*.5);
  Collision->SetCollisionProfileName(TEXT("BlockAll"));
  Collision->SetGenerateOverlapEvents(false);
  Collision->ComponentTags.Add(TEXT("DistrictBuilding"));
 }

 void Sign(const FVector& Point,int32 Face,const TCHAR* Wording,float Size=36){
  auto Label=Part<UTextRenderComponent>(Root,Point);
  Label->SetRelativeRotation(FRotator(0,Face<0?-90:90,0));
  Label->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
  Label->SetVerticalAlignment(EVerticalTextAligment::EVRTA_TextCenter);
  Label->SetWorldSize(Size);Label->SetTextRenderColor(FColor(200,174,128));
  Label->SetText(FText::FromString(Wording));
 }

 bool Building(FVector2D Lot,FVector Size,int32 Face,int32 Style){
  float Ground=0;if(!FindGround(Lot,Ground)||Ground>100)return false;
  const FVector Center(Lot.X,Lot.Y,Ground+Size.Z*.5);
  if(!RoomFor(Center,Size+FVector(50,50,0)))return false;
  const bool Interior=Style>=30&&Style%4==0;
  const FColor Brick[]={FColor(162,150,134),FColor(146,107,87),FColor(111,122,124),FColor(160,153,138)};
  if(Interior){
   const float Wall=26,Door=150,Half=Size.X*.5;
   auto WallPiece=[&](FVector P,FVector S){Solid(P,S);Box(Masonry,P,S,Brick[Style%4],150);};
   for(int Side:{-1,1}){
    WallPiece(FVector(Lot.X+Side*(Half-Wall*.5),Lot.Y,Center.Z),FVector(Wall,Size.Y,Size.Z));
    WallPiece(FVector(Lot.X+Side*(Half+Door*.5)*.5,Lot.Y+Face*(Size.Y*.5-Wall*.5),Center.Z),FVector(Half-Door*.5,Wall,Size.Z));
   }
   WallPiece(FVector(Lot.X,Lot.Y-Face*(Size.Y*.5-Wall*.5),Center.Z),FVector(Size.X,Wall,Size.Z));
   WallPiece(FVector(Lot.X,Lot.Y+Face*(Size.Y*.5-Wall*.5),Ground+(Size.Z+230)*.5),FVector(Door,Wall,Size.Z-230));
   WallPiece(FVector(Lot.X,Lot.Y,Ground+Size.Z-24),FVector(Size.X,Size.Y,48));
   Box(Timber,FVector(Lot.X,Lot.Y,Ground+3),FVector(Size.X-55,Size.Y-55,6),FColor(126,108,83));
   const FVector Counter(Lot.X+Size.X*.27,Lot.Y-Face*Size.Y*.17,Ground+51);
   Solid(Counter,FVector(120,225,102));Box(Timber,Counter,FVector(120,225,102),FColor(112,90,70));
   for(int Shelf=0;Shelf<3;Shelf++)Box(Timber,FVector(Lot.X-Size.X*.34,Lot.Y-Face*Size.Y*.24,Ground+40+Shelf*70),FVector(85,160,15),FColor(97,82,67));
  }else{
   Solid(Center,Size);Box(Masonry,Center,Size,Brick[Style%4],150);
  }
  if(!Interior)Box(Masonry,FVector(Lot.X,Lot.Y,Ground+24),FVector(Size.X+22,Size.Y+22,48),FColor(64,65,64));
  Box(Metal,FVector(Lot.X,Lot.Y,Ground+Size.Z+19),FVector(Size.X+54,Size.Y+54,38),FColor(70,73,72));
  Box(Masonry,FVector(Lot.X,Lot.Y,Ground+Size.Z-36),FVector(Size.X+24,Size.Y+24,23),FColor(138,124,110));
  // Recessed pitched roof courses distinguish smaller homes from mill buildings.
  if(Style>=30&&Style%3!=0&&Size.Z<570){
   for(int Course=0;Course<6;Course++)
    Box(Metal,FVector(Lot.X,Lot.Y,Ground+Size.Z+43+Course*19),FVector(Size.X+48,Size.Y+45-Course*Size.Y*.14,22),FColor(76,72,65),120);
  }
  // Roof vent and tall exhaust stack break up the silhouette.
  Box(Metal,FVector(Lot.X+Size.X*.26,Lot.Y+Size.Y*.19,Ground+Size.Z+66),FVector(110,85,76),FColor(78,83,84));
  Box(Masonry,FVector(Lot.X-Size.X*.28,Lot.Y-Size.Y*.27,Ground+Size.Z+103),FVector(65,65,206),FColor(86,76,70));
  const float Front=Lot.Y+Face*(Size.Y*.5+3);
  const int32 Stories=Size.Z>570?3:2;
  for(int32 Story=0;Story<Stories;Story++){
   const float Height=Ground+140+Story*235;
   if(Height+65>Ground+Size.Z)break;
   for(int32 Window=-1;Window<=1;Window++){
    const float X=Lot.X+Window*Size.X*.30;
    const bool Door=Story==0&&Window==0;
    if(Interior&&Door)continue;
    const float Z=Door?Ground+103:Height;
    Box(Dark,FVector(X,Front,Z),FVector(Door?105:116,13,Door?205:128),FColor(26,30,29),100);
    Box(Masonry,FVector(X,Front+Face*9,Z+66),FVector(142,24,12),FColor(122,113,98));
    if(!Door)Box(Masonry,FVector(X,Front+Face*9,Z-67),FVector(145,29,13),FColor(104,99,89));
    if((Style+Story+Window+1)%3==0){
     for(int32 Board=0;Board<3;Board++)Box(Timber,FVector(X,Front+Face*15,Z-43+Board*42),FVector(139,14,24),FColor(145,137,119),100);
    }else{
     Box(Metal,FVector(X,Front+Face*12,Z),FVector(8,10,126),FColor(86,85,76));
     Box(Metal,FVector(X,Front+Face*12,Z),FVector(111,10,7),FColor(86,85,76));
     if(Story>0&&Window==-1&&Style%3==0)Box(Glow,FVector(X,Front+Face*5,Z),FVector(92,5,104),FColor(96,61,30));
    }
   }
   if(Story>0)Box(Masonry,FVector(Lot.X,Front,Height-111),FVector(Size.X+8,24,16),FColor(91,85,79));
  }
  for(int32 Side:{-1,1}){
   const float X=Lot.X+Side*(Size.X*.5+3);
   for(int32 Story=0;Story<Stories;Story++){
    const float Z=Ground+145+Story*235;
    if(Z+50>Ground+Size.Z)break;
    for(int32 Window:{-1,1}){
     const float Y=Lot.Y+Window*Size.Y*.24;
     Box(Dark,FVector(X,Y,Z),FVector(13,108,108),FColor(25,28,28));
     Box(Masonry,FVector(X+Side*9,Y,Z-56),FVector(24,136,13),FColor(106,100,92));
     if((Style+Window+Story)%2==0)Box(Timber,FVector(X+Side*15,Y,Z),FVector(15,134,29),FColor(120,111,94));
    }
   }
   Box(Metal,FVector(X,Lot.Y-Face*Size.Y*.32,Ground+Size.Z*.5),FVector(18,18,Size.Z-20),FColor(60,64,63));
  }
  if(Style%3==0){
   const TCHAR* Names[]={TEXT("MILL & SUPPLY"),TEXT("GENERAL STORE"),TEXT("COUNTY PHARMACY"),TEXT("NIGHT MARKET"),TEXT("BAKERY"),TEXT("BLACKRIDGE INN"),TEXT("APOTHECARY"),TEXT("POST OFFICE")};
   Box(Timber,FVector(Lot.X,Front+Face*10,Ground+245),FVector(Size.X*.55,20,64),FColor(123,104,82));
   Sign(FVector(Lot.X,Front+Face*25,Ground+245),Face,Names[(Style/3)%8]);
  }
  if(Style%2==1&&Style<60){
   const FVector LampPoint(Lot.X+Size.X*.28,Front+Face*42,Ground+240);
   Box(Metal,LampPoint+FVector(0,0,14),FVector(36,46,16),FColor(68,69,64));
   Box(Glow,LampPoint,FVector(27,38,11),FColor(218,145,63));
   auto Lamp=Bulb(Root,LampPoint,FColor(255,169,104),740,3400);
   Lamp->SetSourceRadius(12);Lamp->SetVolumetricScatteringIntensity(.55f);
  }
  if(Style%3==0){
   // Aged shop canopy with mounting brackets, gutter and an irregular awning edge.
   Box(Metal,FVector(Lot.X,Front+Face*45,Ground+208),FVector(Size.X*.51,90,14),FColor(110,106,91));
   for(int32 Side:{-1,1})Box(Metal,FVector(Lot.X+Side*Size.X*.23,Front+Face*36,Ground+191),FVector(12,80,45),FColor(74,77,71));
  }
  if(Size.Z>540&&Style%3==1){
   // An elevated, rusted fire escape breaks up the second-floor facade.
   const float X=Lot.X-Size.X*.34,Y=Front+Face*52,Z=Ground+335;
   Box(Metal,FVector(X,Y,Z),FVector(184,105,17),FColor(95,88,76));
   for(int32 Side:{-1,1}){
    Box(Metal,FVector(X+Side*83,Y+Face*42,Z+48),FVector(9,9,93),FColor(93,91,79));
    Box(Metal,FVector(X+Side*83,Y,Z+92),FVector(10,105,8),FColor(93,91,79));
   }
   Box(Metal,FVector(X,Y+Face*44,Z+92),FVector(174,9,9),FColor(93,91,79));
   for(int32 Rung=0;Rung<10;Rung++)Box(Metal,FVector(X+72,Y+Face*44,Z-245+Rung*24),FVector(42,9,8),FColor(94,87,75));
   for(int32 Side:{-1,1})Box(Metal,FVector(X+72+Side*21,Y+Face*44,Z-121),FVector(8,8,252),FColor(94,87,75));
  }
  Buildings++;
  return true;
 }

 void Utility(FVector2D Point,int32 Style){
  float Ground=0;if(!FindGround(Point,Ground))return;
  const FVector Size=Style%3==0?FVector(105,72,155):Style%3==1?FVector(115,80,87):FVector(65,52,107);
  const FVector Center(Point.X,Point.Y,Ground+Size.Z*.5);
  if(!RoomFor(Center,Size+FVector(30,30,0)))return;
  Solid(Center,Size);
  const FColor Tint=Style%3==1?FColor(105,93,72):FColor(77,90,84);
  Box(Style%3==1?Timber:Metal,Center,Size,Tint);
  Box(Metal,Center+FVector(0,0,Size.Z*.5),FVector(Size.X+8,Size.Y+8,12),FColor(63,67,67));
  Box(Dark,Center+FVector(Size.X*.5+3,0,0),FVector(8,Size.Y*.57,Size.Z*.57),FColor(32,36,36));
  if(Style%3==0)for(int32 Slot=0;Slot<4;Slot++)Box(Metal,Center+FVector(Size.X*.5+9,0,Slot*14-21),FVector(8,Size.Y*.57,5),FColor(116,118,109));
  else if(Style%3==1)for(int32 Side:{-1,1})Box(Metal,Center+FVector(0,Side*Size.Y*.36,Size.Z*.5+4),FVector(Size.X+7,14,8),FColor(78,75,65));
  Details++;
 }

 void Street(FVector2D Point,int32 Face,bool Lit){
  float Z=0;if(!FindGround(Point,Z))return;
  const FVector P(Point.X,Point.Y,Z);
  Box(Metal,P+FVector(0,0,230),FVector(18,18,460),FColor(77,76,69));
  Box(Metal,P+FVector(0,Face*75,453),FVector(18,160,15),FColor(85,83,74));
  Box(Glow,P+FVector(0,Face*144,440),FVector(46,52,14),FColor(202,142,73));
  if(Lit){auto Light=Bulb(Root,P+FVector(0,Face*144,420),FColor(255,166,91),1000,3600);Light->SetCastShadows(false);}
  Details++;
 }
 void Bench(FVector2D Point){
  float Z=0;if(!FindGround(Point,Z))return;
  const FVector P(Point.X,Point.Y,Z);
  Box(Timber,P+FVector(0,0,51),FVector(175,52,12),FColor(137,105,74));
  Box(Timber,P+FVector(0,26,90),FVector(175,12,49),FColor(107,86,66));
  for(int Side:{-1,1})Box(Metal,P+FVector(Side*72,0,25),FVector(13,53,50),FColor(73,77,72));
  Solid(P+FVector(0,0,32),FVector(175,55,64));Details++;
 }
 void Plaza(FVector2D Point,bool Market){
  float Z=0;if(!FindGround(Point,Z))return;
  const FVector P(Point.X,Point.Y,Z);
  Box(Masonry,P+FVector(0,0,2),FVector(2400,2000,5),FColor(128,124,111),120);
  for(int Edge:{-1,1}){
   Box(Masonry,P+FVector(Edge*1160,0,9),FVector(42,1960,18),FColor(107,103,94));
   Box(Masonry,P+FVector(0,Edge*970,9),FVector(2300,42,18),FColor(107,103,94));
   Street(Point+FVector2D(Edge*1080,Edge*830),-Edge,true);
   Bench(Point+FVector2D(Edge*690,Edge*750));
  }
  if(Market){
   for(int Y:{-1,1})for(int X:{-1,0,1}){
    const FVector Stall=P+FVector(X*680,Y*540,0);
    Box(Timber,Stall+FVector(0,0,51),FVector(350,150,102),FColor(136,101,72));
    Solid(Stall+FVector(0,0,51),FVector(350,150,102));
    for(int A:{-1,1})for(int B:{-1,1})Box(Timber,Stall+FVector(A*194,B*112,130),FVector(15,15,260),FColor(101,78,57));
    for(int Strip=0;Strip<8;Strip++)Box(Strip%2?Timber:Metal,Stall+FVector(-192+Strip*55,0,262),FVector(55,270,18),Strip%2?FColor(129,85,61):FColor(83,88,81));
    for(int Crate=0;Crate<3;Crate++)Box(Timber,Stall+FVector((Crate-1)*102,0,121),FVector(82,65,37),FColor(103,81,53));
    Details++;
   }
   Sign(P+FVector(0,-915,235),-1,TEXT("BLACKRIDGE MARKET"),56);
  }else{
   for(int Segment=0;Segment<8;Segment++){
    const float Angle=Segment*PI/4;const FVector At=P+FVector(FMath::Cos(Angle)*98,FMath::Sin(Angle)*98,52);
    Box(Masonry,At,FVector(83,83,104),FColor(105,104,96),75);
    Box(Masonry,At+FVector(0,0,54),FVector(92,92,14),FColor(152,143,125),75);
   }
   Solid(P+FVector(0,0,53),FVector(264,264,106));
   Box(Dark,P+FVector(0,0,94),FVector(125,125,4),FColor(16,25,24));
   for(int Side:{-1,1})Box(Timber,P+FVector(Side*120,0,161),FVector(21,24,322),FColor(107,83,59));
   Box(Timber,P+FVector(0,0,318),FVector(290,25,26),FColor(108,78,57));
   Box(Metal,P+FVector(0,0,341),FVector(335,260,22),FColor(72,77,74));
   Box(Timber,P+FVector(0,0,219),FVector(10,10,190),FColor(126,107,82));
   Sign(P+FVector(0,-915,235),-1,TEXT("FOUNDERS SQUARE"),56);
   Details++;
  }
 }
 void RelayTower(FVector2D Point,int32 Style){
  float Ground=0;if(!FindGround(Point,Ground))return;
  const FVector Base(Point.X,Point.Y,Ground+42);
  if(!RoomFor(Base,FVector(220,220,84)))return;
  Solid(Base,FVector(220,220,84));
  Box(Masonry,Base,FVector(220,220,84),FColor(88,91,89));
  const float Height=Style?520:750;
  for(int32 X:{-1,1})for(int32 Y:{-1,1}){
   Box(Metal,FVector(Point.X+X*77,Point.Y+Y*77,Ground+84+Height*.5),FVector(18,18,Height),FColor(77,87,91));
  }
  for(int32 Level=1;Level<=4;Level++){
   const float Z=Ground+84+Height*Level/4;
   for(int32 Side:{-1,1}){
    Box(Metal,FVector(Point.X+Side*77,Point.Y,Z),FVector(13,170,14),FColor(101,108,107));
    Box(Metal,FVector(Point.X,Point.Y+Side*77,Z),FVector(170,13,14),FColor(101,108,107));
   }
  }
  Box(Metal,FVector(Point.X,Point.Y,Ground+84+Height+37),FVector(28,28,74),FColor(99,105,107));
  Box(Glow,FVector(Point.X,Point.Y,Ground+84+Height+78),FVector(33,33,20),FColor(191,36,23));
  auto Beacon=Bulb(Root,FVector(Point.X,Point.Y,Ground+84+Height+82),FColor(255,41,18),310,190);
  Beacon->SetVolumetricScatteringIntensity(.75f);
  Details++;
 }
 void Finish(bool Blackridge){
  if(Masonry.P.Num())Masonry.Draw(Root,8,FVector::ZeroVector,0,false,Surface(TEXT("Concrete")));
  if(Timber.P.Num()){
   auto Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/NextIteration/M_weathered_planks.M_weathered_planks"),nullptr,LOAD_NoWarn);
   Timber.Draw(Root,11,FVector::ZeroVector,0,false,Material);
  }
  if(Metal.P.Num())Metal.Draw(Root,6,FVector::ZeroVector,0,false,Surface(TEXT("Metal")));
  if(Dark.P.Num())Dark.Draw(Root,0);
  if(Glow.P.Num())Glow.Draw(Root,2);
  if(Pavement.P.Num()){
   auto Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Blackwood/M_Asphalt.M_Asphalt"),nullptr,LOAD_NoWarn);
   Pavement.Draw(Root,12,FVector::ZeroVector,0,false,Material);
  }
  UE_LOG(LogTemp,Display,TEXT("DISTRICT detail: %d buildings, %d utility props, Blackridge %d"),Buildings,Details,int32(Blackridge));
 }
};

static void DressDistrict(AField* Field){
 FDistrictDetail Detail{Field->GetWorld(),Field->GetRootComponent()};
 const bool Blackridge=Field->District==6;
 if(Blackridge){
  BuildTown(Field);
 }else if(Field->District==5){
  // Fit smaller sheds into actual clearings between the existing six homes.
  // The outermost forest is not walkable in every direction, so verify each lot.
  const FVector2D Lots[]={
   {-2700,-2700},{-2700,-1900},{-1900,-1900},{-1100,-1900},
   {1300,-2300},{2100,-2300},{2900,-1900},{2900,-2700},
   {-1100,1700},{1300,1700},{2100,1700},{2900,2500},
   {-2700,2900},{2900,2900},{1300,-1500},{-2700,-1500}
  };
  int32 Placed=0;
  for(int32 Index=0;Index<UE_ARRAY_COUNT(Lots)&&Placed<8;Index++){
   const FVector2D Lot=Lots[Index];
   if(Detail.Building(Lot,FVector(355,280,270),Lot.Y>0?-1:1,Index))Placed++;
  }
  const FVector2D Homes[]={{-634,-1010},{2240,-1260},{-1720,-2670},{634,1010},{-2240,1260},{1720,2670}};
  for(int32 Index=0;Index<UE_ARRAY_COUNT(Homes);Index++){
   const FVector2D Home=Homes[Index];
   for(int32 Side:{-1,1})Detail.Utility(Home+FVector2D(Side*555,Home.Y>0?-330:330),Index);
  }
 }else if(Field->District==3){
  // Keep the exposed relay route open; add believable maintenance equipment
  // and industrial silhouettes on the broad ground around the relay.
  for(int32 Side:{-1,1})for(int32 Slot:{-2,-1,1,2}){
   Detail.Utility(FVector2D(Slot*430,Side*1220),Slot+3);
  }
  Detail.RelayTower(FVector2D(1450,-1550),0); Detail.RelayTower(FVector2D(550,1450),1);
 }
 for(int32 Side:{-1,1})for(int32 Slot=0;Slot<5;Slot++){
  Detail.Utility(FVector2D(-1380+Slot*630,Side*(Field->District==3?680:1540)),Slot+(Side>0?2:0));
 }
 Detail.Finish(Blackridge);
}
