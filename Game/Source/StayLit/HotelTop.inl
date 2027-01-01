// The roof of the Meridian as the rules need it: slab, parapet, stair huts, machine house, helipad and the ways in for the horde.
// Storey 16; its surface is z 0 here and 5740 above the street. What dresses it is in HotelRoof.inl.
struct FHotelTop:FHotelStreet {
 static FVector Ledge(int i){static const FVector P[]={{420,-700,0},{-1810,-700,0},{-2000,-350,-90},{-2000,100,-90},{2000,-450,90},{2000,100,90},{-620,1100,180},{1370,1100,180}};return P[i];} // x and y on the outer face of the parapet, yaw looking in
 void Crown(){
  FStorey S(*this,RoofLevel);const auto Sh=Shafts_();Plate(Span(-2000,-700,2000,1100),Sh);Lay(Span(-2000,-700,2000,1100),Sh,TDark,FColor(42,42,44));for(int s:{-1,1})StairWell(s,RoofLevel);
  {TGuardValue<int> O(Storey,0);Wall(FVector(-2000,-688,0),FVector(2000,-688,0),105,{},Out_,Out_,24);Wall(FVector(2000,1088,0),FVector(-2000,1088,0),105,{},Out_,Out_,24);Wall(FVector(-1988,HB,0),FVector(-1988,HF,0),105,{},Out_,Out_,24);Wall(FVector(1988,HF,0),FVector(1988,HB,0),105,{},Out_,Out_,24);
   for(int s:{-1,1}){Box(TConcrete,FVector(0,s*888+200,108),FVector(4030,34,9),FColor(150,142,126),300);Box(TConcrete,FVector(s*1988,200,108),FVector(34,1740,9),FColor(150,142,126),300);}}
  // stair huts over A and B
  for(int s:{-1,1}){const float A=FMath::Min(s*ShaftIn,s*HX),B=FMath::Max(s*ShaftIn,s*HX);Wall(FVector(A,CorN,0),FVector(B,CorN,0),300,{{s*1775-A,180,0,212,s<0?HFrame:HFire}},Brick_,Stair_);Wall(FVector(B,HB-6,0),FVector(A,HB-6,0),300,{},Brick_,Stair_);if(s<0)Wall(FVector(A+6,HB,0),FVector(A+6,CorN,0),300,{},Brick_,Stair_);else Wall(FVector(B-6,CorN,0),FVector(B-6,HB,0),300,{},Brick_,Stair_);
   Box(TConcrete,FVector((A+B)*.5f,(CorN+HB)*.5f,310),FVector(B-A+40,HB-CorN+40,24),FColor(140,134,122),300);Solid(FVector((A+B)*.5f,(CorN+HB)*.5f,310),FVector(B-A+40,HB-CorN+40,24),0,TEXT("Stone"));Rail(FVector(s*1802,StepY-2,0),FVector(s*1964,StepY-2,0),FColor(90,92,90),TMetal);
   Light(FVector(s*1775,CorN-50,250),s<0?Warm:Alarm,900,3400,.9f,s<0?0:2);}
  // machine house; the families hide behind it. 250 free between it and the pad
  {const FVector C(-75,695,0);Solid(C+FVector(0,0,170),FVector(650,270,340),0,TEXT("Stone"));Box(TCityBrick,C+FVector(0,0,170),FVector(650,270,340),FColor(150,112,94),300);Box(TConcrete,C+FVector(0,0,350),FVector(700,320,22),FColor(140,134,122),300);}
  // helipad: a deck 100 up with steps on the west and the north side. What one sees ends 2 mm under what one stands on, the paint lies 3 mm
  // on the steel and is flat: from a camera near the ground a letter with a height of its own looks like a plate that hovers.
  {const FVector C(1150,-235,0);Deck(C+FVector(0,0,92),FVector(1300,810,16),TEXT("Metal"));Box(TSteelB,C+FVector(0,0,90.8f),FVector(1300,810,18),FColor(104,108,108),300);for(int a:{-1,0,1})for(int b:{-1,1})Box(TMetal,C+FVector(a*600,b*365,41),FVector(24,24,82),FColor(80,84,82),160);Solid(C+FVector(0,0,41),FVector(1280,790,82),0,TEXT("Metal"));Box(TDark,C+FVector(0,0,40),FVector(1240,750,78),FColor(20,20,22),300);
   const float Run=RunOf(100);Flight(FVector(500-Run,-235,0),0,100,220,TMetal,FColor(110,114,112),0,false);Flight(FVector(1000,170+Run,0),-90,100,220,TMetal,FColor(110,114,112),0,false);
   {FTurn T(*this,C+FVector(0,0,100.1f),0);const auto Strip_=[&](float X,float W,float L){Quad(TPlaster,FVector(X-W,-L,0),FVector(X+W,-L,0),FVector(X+W,L,0),FVector(X-W,L,0),FColor(206,200,184),200);};for(int k=0;k<40;k++){const float A=k*PI/20,B=(k+1)*PI/20;Quad(TPlaster,FVector(FMath::Cos(A)*330,FMath::Sin(A)*330,0),FVector(FMath::Cos(A)*356,FMath::Sin(A)*356,0),FVector(FMath::Cos(B)*356,FMath::Sin(B)*356,0),FVector(FMath::Cos(B)*330,FMath::Sin(B)*330,0),FColor(206,200,184),200);}
    for(int e:{-1,1})Strip_(e*90,22,150);Strip_(0,68,22);for(int a:{-1,1})for(int b:{-1,1}){Tube(TGlow,FVector(a*630,b*385,0),FVector(a*630,b*385,12),6,4,10,FColor(60,190,90));Light(FVector(a*610,b*370,40),FColor(90,255,130),420,700,.8f);}}
   Mark(TEXT("helipad"),C+FVector(0,0,100),0);Check(C+FVector(0,0,100));
   Field->Hops.Add({At(FVector(1890,-235,0)),At(FVector(1730,-235,100)),0,true});} // from the strip in the east on to the pad
  // window cleaners' cradles hanging below the parapet: out of sight, and the infected climb over from them
  for(int i=0;i<8;i++){const FVector L=Ledge(i);FTurn T(*this,FVector(L.X,L.Y,0),L.Z);const float Dn=-230;Deck(FVector(0,-80,Dn-6),FVector(220,130,12),TEXT("Metal"));Box(TSteelB,FVector(0,-80,Dn-6),FVector(220,130,10),FColor(150,152,150),160);Box(TSteelB,FVector(0,-142,Dn+45),FVector(220,5,90),FColor(150,152,150),160);for(int e:{-1,1}){Tube(TMetal,FVector(e*100,-80,Dn),FVector(e*100,-80,150),1.6f,1.6f,6,FColor(60,60,60),false);Box(TMetal,FVector(e*100,-10,152),FVector(10,190,12),FColor(150,120,50),160);
    // what carries the arm: a clamp over the coping (5 out, 29 in, top 112.5), a short post and a strut
    const FColor Iron(74,72,68),Yellow(150,120,50);Box(TMetal,FVector(e*100,12,114.5f),FVector(24,42,4),Iron,120);for(float Y:{-7.f,31.f})Box(TMetal,FVector(e*100,Y,97),FVector(24,4,38),Iron,120);Box(TMetal,FVector(e*100,12,131),FVector(10,14,32),Yellow,160);Tube(TMetal,FVector(e*100,32,100),FVector(e*100,72,148),2.6f,2.6f,8,Yellow,false);}
   Field->Hops.Add({At(FVector(0,-80,Dn)),At(FVector(0,85,0)),At(FVector(0,0,125)).Z,false});Entry(FVector(0,-80,Dn));Mark(*FString::Printf(TEXT("roof_edge_%d"),i+1),FVector(0,0,112),90);}
  Mark(TEXT("roof"),FVector(-1775,20,0),-90);Mark(TEXT("roof_door"),FVector(-1775,190,0),90);Mark(TEXT("roof_middle"),FVector(-300,-200,0),0);Mark(TEXT("roof_shelter"),FVector(0,930,0),90);Mark(TEXT("roof_cover"),FVector(0,930,0),-90);Mark(TEXT("roof_edge"),FVector(-1000,-600,0),-90);CrateMark(15,FVector(-1530,360,0),0);
  Entry(FVector(1775,410,0));for(const FVector& Q:{FVector(-1775,20,0),FVector(-300,-200,0),FVector(0,930,0),FVector(-1000,800,0),FVector(1000,700,0),FVector(1775,200,0)})Check(Q);
 }
};
