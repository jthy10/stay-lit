 // ---- Rockledge on the last normal evening ---------------------------------------------------
 // The town is built as the ruin it is afterwards. While the first scene plays, and only then, what the ruin left lying about is hidden and
 // whole things stand in front of the broken ones: windows, doors, parked cars, burning lamps. Whether that is so follows from the scene alone
 // (LastCall), so it ends with it at the latest, also when it is skipped, and a guest who comes late sees the same. Nothing here has a collider.
 // The baked pieces stay as they are: grime, sacking and rust are pieces of their own and go as a whole; what is part of a wall gets covered.
 enum {EveAll,EveHomeA,EveHomeB,EveHomeC,EveShopA,EveShopB,EveLast,EveSets}; // the lit ones go dark one after the other once the pane is gone
 void PubEvening(){
  if(!Tale()||Blind||Baking()||!Air.IsValid())return;
  FSet Own(*this,6);const FTransform Old=F;F=FTransform::Identity;typedef TWeakObjectPtr<USceneComponent> FHeld;
  TArray<FHeld> Town,Mine[EveSets];TMap<int32,FBatch> Loose[EveSets];
  const FVector Victim(-1220,5000,0),Eyes[]={FVector(-1150,4300,160),FVector(-920,5060,160)};               // the window from inside, and the first picture from across the street
  const auto InTown=[](double X0,double X1,double Y0,double Y1){return X1>-4000&&X0<1500&&Y1>4150&&Y0<8000;}; // Mill Street and the highway north of it
  // What goes. The key of a piece says what it is made of and which part of the town it covers, see Bin().
  const FName BinTag(TEXT("Bin")),LitterTag(TEXT("Litter"));TInlineComponentArray<UPrimitiveComponent*> All(Field);
  for(auto C:All){
   int32 Key=-1;for(const FName& T:C->ComponentTags)if(T.GetComparisonIndex()==BinTag.GetComparisonIndex()&&T.GetNumber()>0)Key=T.GetNumber()-1;bool Gone=C->ComponentHasTag(LitterTag);
   if(Key>=0&&Key/16%16!=12){const int M=Key%65536/1024,Tier=Key/256%4;const double Cell=Tier==1||Tier==2?2000:4000,X=Key/16%16*Cell-12000,Y=Key%16*Cell-12000;
    Gone=M==TGrime||((M==TCloth||M==TRust||M==TGlow||M==TMetal)&&InTown(X,X+Cell,Y,Y+Cell));}
   if(const auto I=Cast<UInstancedStaticMeshComponent>(C))if(const auto Mesh=I->GetStaticMesh()){static const TSet<FString> War={TEXT("P_car_wreck"),TEXT("P_bench_red"),TEXT("P_trashbag"),TEXT("P_cement"),TEXT("P_crate_army"),TEXT("P_drum_fire"),TEXT("P_barrier"),TEXT("P_jerrycan"),TEXT("P_wheelchair")};Gone|=War.Contains(Mesh->GetName());}
   if(Cast<UTextRenderComponent>(C)&&FVector::Dist2D(C->GetComponentLocation(),FVector(690,5140,0))<260)Gone=true; // the letters of the signpost at the crossing, whose boards are metal
   if(Gone)Town.Add(C);
  }
  // The army's cold floodlights. The street lamps, warm, stay.
  TInlineComponentArray<UPointLightComponent*> Bulbs(Field);for(auto L:Bulbs){const FVector P=L->GetComponentLocation();const FLinearColor C=L->GetLightColor();if(C.B>=C.R&&InTown(P.X,P.X,P.Y,P.Y)&&FVector::Dist2D(P,PubSpot)>750)Town.Add(L);}
  const auto Burn=[&](int G,FVector P,FColor C,float Radius,float Power,float Haze){if(auto L=Light(P,C,Radius,Power,Haze)){L->SetVisibility(false);Mine[G].Add(L);}};
  // Every street lamp in sight burns, and one more light stands over the man who feeds: he has to be read from across the street.
  if(const auto Lamps=Props.Find(TEXT("streetlamp")))for(const auto& T:Lamps->At){
   if(FVector::Dist2D(T.GetLocation(),Victim)>3600)continue;const FVector Head=T.TransformPosition(FVector(0,-38,332));bool Lit=false;for(auto L:Bulbs)Lit|=FVector::Dist2D(L->GetComponentLocation(),Head)<90;if(!Lit)Burn(EveAll,Head,FColor(255,158,82),1850,15500,.6f);
   // The lantern itself: its panes glow, a little outside the glass and inside the iron bars.
   FTurn A(*this,T.GetLocation(),T.Rotator().Yaw);const float K=T.GetScale3D().Z;TGuardValue<TMap<int32,FBatch>*> In(Into,&Loose[EveAll]);FVector V[8];for(int i=0;i<8;i++){const float Hw=i&4?17.6f:9.7f;V[i]=FVector(i&1?Hw:-Hw,i&2?Hw:-Hw,i&4?350.f:315.f)*K;}Hexa(TGlow,V,FColor(255,148,58));}
  Burn(EveAll,FVector(-1255,5045,330),FColor(255,190,120),950,24000,.9f);
  // Openings in the walls that one of the two views can see, the nearest first.
  struct FSeen {const FPane* P;FVector At;double D;};TArray<FSeen> Seen;
  for(const auto& P:Panes){const FVector A=P.F.TransformPosition(FVector(P.X,P.Front,(P.Z0+P.Z1)*.5f)),N=P.F.TransformVectorNoScale(FVector(0,-1,0));if(A.Z<0||A.Z>1000)continue;
   for(const FVector& E:Eyes)if(((E-A)|N)>0&&FVector::Dist2D(E,A)<3900){Seen.Add({&P,A,FVector::Dist2D(A,Victim)});break;}}
  Seen.Sort([](const FSeen& A,const FSeen& B){return A.D!=B.D?A.D<B.D:A.At.Z<B.At.Z;});
  TArray<FVector> LitHomes,LitShops;int Near=0; // Near: windows beside the man in the street, as one sees him through the pub's glass. Three of them are lit whatever the dice say
  const auto Apart=[](const TArray<FVector>& Of,const FVector& P,double D){for(const FVector& Q:Of)if(FVector::Dist(P,Q)<D)return false;return true;};
  // The lit surface takes these numbers as light, not as screen colours, and the film's lens cools them: they have to be far more orange than they should look.
  static const FColor Glows[]={FColor(168,62,10),FColor(176,78,16),FColor(150,60,14),FColor(140,66,18)},Paints[]={FColor(58,74,66),FColor(82,44,36),FColor(52,60,78),FColor(104,92,72)};
  for(const auto& S:Seen){
   const FPane& P=*S.P;F=P.F;const float X=P.X,W=P.W,H=P.Z1-P.Z0,Zm=(P.Z0+P.Z1)*.5f,Y=P.Front;const int Pick=int(FMath::Abs(S.At.X)*.37+FMath::Abs(S.At.Y)*.61+S.At.Z*.17)%97;const FColor Paint_=Paints[Pick%4],Cream(196,184,156);
   const bool Pub_=FVector::Dist2D(S.At,PubSpot)<700,Door=P.Kind==WayShut||P.Kind==WayDoor||P.Kind==WayArch,Hole=P.Kind==WayBreach||P.Kind==WayGone,Shop=!Door&&!Hole&&!Pub_&&W>190&&P.Z0<90;
   const bool Beside=!Pub_&&!Door&&!Hole&&Near<3&&S.At.X>-1760&&S.At.X<-1440&&S.At.Y>4900&&S.At.Y<7000&&S.At.Z<420&&P.F.TransformVectorNoScale(FVector(0,-1,0)).X>.7;
   int Lit=-1;
   if(Pub_){if(FMath::Abs(S.At.X-PubSpot.X)>100)Lit=S.At.X<PubSpot.X?EveLast:EveHomeC;}
   else if(Beside){Lit=Near==1?EveHomeC:EveLast;Near++;(Shop?LitShops:LitHomes).Add(S.At);}
   else if(Shop){if(LitShops.Num()<2&&Apart(LitShops,S.At,500)){Lit=LitShops.Num()?EveShopB:EveShopA;LitShops.Add(S.At);}}
   else if(!Door&&!Hole&&LitHomes.Num()<9&&Pick%3&&Apart(LitHomes,S.At,300)){Lit=LitHomes.Num()%4==3?EveLast:EveHomeA+LitHomes.Num()%4;LitHomes.Add(S.At);}
   {TGuardValue<TMap<int32,FBatch>*> In(Into,&Loose[EveAll]);
    if(Hole){Box(P.Wall,FVector(X,-2.5f,Zm),FVector(W+46,4,H+24),P.Tint,300);continue;}
    if(Door){const int N=W>150?2:1;Box(TWood,FVector(X,Y-2,Zm),FVector(W+12,5,H+6),Mix(Paint_,.6f),130);
     for(int i=0;i<N;i++){const float Wd=(W-6)/N,Xi=X-W*.5f+3+(i+.5f)*Wd;Box(TWood,FVector(Xi,Y-5,Zm),FVector(Wd-4,3,H-6),Paint_,130);for(float Z:{.27f,.70f})Box(TWood,FVector(Xi,Y-7,P.Z0+H*Z),FVector(Wd*.66f,2,H*.3f),Mix(Paint_,.75f),120);Box(TBrass,FVector(Xi+(i?-1:1)*(Wd*.5f-11),Y-9,P.Z0+H*.46f),FVector(4,6,12),FColor(150,128,84),100);}
     continue;}
    // A whole window: its frame stands out just far enough for the boards to be behind it, and shutters or posts hide their ends.
    Box(TGlass,FVector(X,Y-1,Zm),FVector(W,2,H),FColor(17,21,25),200);
    for(int e:{-1,1}){Box(TWood,FVector(X+e*(W*.5f+2),(Y-7)*.5f,Zm),FVector(8,7-Y,H+10),Cream,130);Box(TWood,FVector(X,(Y-7)*.5f,Zm+e*(H*.5f+2)),FVector(W+8,7-Y,8),Cream,130);Box(TWood,FVector(X+e*(W*.5f+21),Y-2.5f,Zm),FVector(30,6,H+12),Shop?Mix(Paint_,.8f):Paint_,110);}
    const int N=FMath::Max(2,FMath::RoundToInt(W/(Shop?130.f:62.f)));for(int i=1;i<N;i++)Box(TWood,FVector(X-W*.5f+W*i/N,Y-5,Zm),FVector(4.5f,5,H),Cream,130);if(!Shop)Box(TWood,FVector(X,Y-5,P.Z0+H*.56f),FVector(W,5,5),Cream,130);}
   if(Lit<0)continue;
   TGuardValue<TMap<int32,FBatch>*> In(Into,&Loose[Lit]);const FColor Glow=Shop?FColor(176,84,20):Mix(Glows[Pick%4],.75f+.04f*(Pick%9));Box(TLit,FVector(X,Y-2.4f,Zm),FVector(W,.6f,H),Glow);
   if(Shop){ // shelves with goods, dark against the light
    for(float Z:{.30f,.58f}){Box(TDark,FVector(X,Y-3,P.Z0+H*Z),FVector(W-14,.8f,3),FColor(14,11,9));for(float U=-W*.5f+18;U<W*.5f-14;U+=R.FRandRange(13,27)){const float Hi=R.FRandRange(9,H*.17f);Box(TDark,FVector(X+U,Y-3,P.Z0+H*Z+Hi*.5f),FVector(R.FRandRange(6,13),.8f,Hi),FColor(18,14,11));}}
    TGuardValue<TMap<int32,FBatch>*> Off(Into,nullptr);Burn(Lit,FVector(X,Y-76,P.Z1-24),FColor(255,176,98),760,3000,.5f);
   }else for(int e:{-1,1}){const float Wd=W*(.24f+.03f*((Pick+e+3)%5));Box(TLit,FVector(X+e*(W-Wd)*.5f,Y-3,Zm),FVector(Wd,.6f,H),Mix(Glow,.36f));} // curtains, half drawn
   if(Beside&&!Shop){TGuardValue<TMap<int32,FBatch>*> Off(Into,nullptr);Burn(Lit,FVector(X,Y-60,P.Z0+H*.4f),FColor(255,160,78),480,1500,.4f);} // its light on the sill and the pavement
  }
  F=FTransform::Identity;
  for(int G=0;G<EveSets;G++)for(auto& Pair:Loose[G])if(auto C=Pair.Value.Draw(Root,Layer(Pair.Key),FVector::ZeroVector,0,false,Paint(Pair.Key))){C->SetCastShadow(false);C->SetVisibility(false);Mine[G].Add(C);}
  // Parked cars: three in the middle, as one parks on a wide main street (the road block is behind them), the others along the kerb.
  static const TCHAR* Kinds[]={TEXT("car_sedan"),TEXT("car_wagon"),TEXT("car_pickup")};struct FPark {FVector P;float Yaw;int Kind;FColor C;};
  for(const FPark& Q:{FPark{{-700,6090,0},75,0,FColor(92,30,26)},FPark{{-470,6110,0},72,1,FColor(150,146,136)},FPark{{-240,6090,0},77,2,FColor(44,62,72)},FPark{{-1200,6280,0},91,1,FColor(38,54,42)},FPark{{-1205,7020,0},-89,0,FColor(130,96,44)},FPark{{405,5760,0},-91,2,FColor(116,108,92)},FPark{{405,7160,0},88,0,FColor(74,74,78)}}){
   const TCHAR* K=Kinds[Q.Kind];auto Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Night/Props/P_%s.P_%s"),K,K),nullptr,LOAD_NoWarn);if(!Mesh)continue;
   auto C=NewObject<UInstancedStaticMeshComponent>(Field);C->SetupAttachment(Root);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->bAffectDistanceFieldLighting=false;C->NumCustomDataFloats=3;for(int k=0;k<Mesh->GetStaticMaterials().Num();k++)C->SetMaterial(k,SetLook(Mesh->GetMaterial(k),true));
   C->SetVisibility(false);C->RegisterComponent();const FLinearColor T(Q.C);const float Data[3]={T.R,T.G,T.B};C->SetCustomData(C->AddInstance(FTransform(FRotator(0,Q.Yaw,0),Q.P)),MakeArrayView(Data,3),false);C->MarkRenderStateDirty();Mine[EveAll].Add(C);}
  F=Old;UE_LOG(LogTemp,Display,TEXT("SETS evening: %d openings covered, %d homes and %d shops lit, %d of them beside the man, %d pieces of the town step aside"),Seen.Num(),LitHomes.Num(),LitShops.Num(),Near,Town.Num());
  TArray<TArray<FHeld>> Sets;for(auto& M:Mine)Sets.Add(MoveTemp(M));
  Air->Live.Add([Town=MoveTemp(Town),Sets=MoveTemp(Sets),Hid=TArray<FHeld>(),Was=false,Dark=0](AField* S,const FVector&,float) mutable{
   // The scene ends on the street in full view, so the ruin comes back before that, at an event whose picture has no window in it. Without the event it comes back with the end.
   const bool Film=LastCall(S),Now=Film&&Behind(S,TEXT("s01_hotel"))<0;const auto Show=[&](int G,bool On){for(auto& C:Sets[G])if(C.IsValid())C->SetVisibility(On);};
   if(Now!=Was){
    Was=Now;Dark=0;for(int G=0;G<EveSets;G++)Show(G,Now);
    if(Now){for(auto& C:Town)if(C.IsValid()&&C->GetVisibleFlag()){C->SetVisibility(false);Hid.Add(C);}}
    else{for(auto& C:Hid)if(C.IsValid())C->SetVisibility(true);Hid.Reset();}
   }
   if(!Now)return;const float T=Behind(S,TEXT("s01_glass"));static const float Out[EveSets]={0,4,9,15,6.5f,21,0};
   for(int G=0;G<EveSets;G++)if(Out[G]>0&&T>Out[G]&&!(Dark&1<<G)){Dark|=1<<G;Show(G,false);}});
 }
