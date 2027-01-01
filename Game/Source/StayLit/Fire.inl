// Fire that looks like burning fuel: the Foreman's, and what the blazing infected leave behind. Included by GunFX.cpp. Drawn only.
//
// The flames are a gas simulation (Pipeline/Fire/burn.py and flames.py) played back on upright cards: Content/Ward/Fire.bin holds the
// pictures of every kind already packed for the graphics card, and is read from there as it is, so nothing has to be imported. They are drawn with
// the engine's plain see-through material (colour times brightness, laid over what is behind it and not added to it, which is what
// keeps the oranges deep). That material cannot fade a card out, so nothing here fades: flames grow out of the floor, and sink back
// into it, as real ones do. The pictures themselves are clear along their edges and at their foot.
//
// A patch is some cards of different heights spread over exactly the circle that hurts, a scorch beneath that glows while it burns and
// cools to black afterwards, flakes and thin smoke. Neighbouring patches share their lamps. The server says how long it burns (Left).
struct FFires {
 enum {Strip,Row,Islands,Tall,Lick,Flake,Looks}; // as in flames.py: a tongue or three, a long row of them, a few low ones far apart, a high blaze, one that clings, an ember
 struct FClip {float U=0,V=0,W=0,H=0,Rate=30,Wide=1,High=1,Top=.5f,Span=.7f;int32 Across=1,Count=1;}; // where it is on the sheet, its size in cm, how high the flames reach in it and how much of its width burns
 struct FCard {FVector P=FVector::ZeroVector,Drift=P;float High=40,Fat=1,Age=0,Wait=0,Life=1,Phase=0,Rate=1,Seed=0;int32 Clip=0;bool Flip=false,Last=false;};
 struct FPatch {FVector P=FVector::ZeroVector;float Radius=70,Age=0,Life=7,Puff=0,Spit=0,Seed=0;TArray<FCard> Cards;};
 struct FHeld {FVector P=FVector::ZeroVector,V=P,Swing=P;double Set=0;float High=0,Want=0,Trail=1,Phase=0,Rate=1,Seed=0,Wide=0,Spit=0;int32 Clip=0;bool Flip=false;};
 struct FFlake {FVector P,V;float Age=0,Life=1,Size=.3f,Seed=0;};
 struct FScorch {TWeakObjectPtr<UDecalComponent> D;TWeakObjectPtr<UMaterialInstanceDynamic> M;float Age=0,Burn=1,Size=100,Seed=0;bool Live=false;};
 struct FQuad {FVector P,X,Y;float U0,U1,V0,V1;double Far;};
 struct FLight {FVector P;float Power,Seed;};
 static constexpr int32 Rooms[3]={128,384,1000},PatchMost=80,FlakeMost=110,ScorchMost=48; // a patch may never go missing while it still hurts: the Foreman after four players keeps about 48 alight
 TArray<FClip> Clips;TArray<int32> Kinds[Looks];UTexture2D* Sheet=nullptr;UTexture2D* Burnt=nullptr;UTexture2D* Glow=nullptr;bool Tried=false,Past=false; // rooted: they outlive every map
 TWeakObjectPtr<AGunFX> Owner;TWeakObjectPtr<UProceduralMeshComponent> Mesh;int32 Shown=-1;
 TArray<FPatch> Patches;TArray<FCard> Loose;TMap<uint64,FHeld> Held;TArray<FFlake> Flakes;TArray<FScorch> Scorches;TArray<FLight> Lights,Lit_;TArray<FQuad> Quads;TWeakObjectPtr<UAudioComponent> Crackle[2];TWeakObjectPtr<UStaticMeshComponent> Hot[3];bool Ending[2]={};
 double Now=0;int32 Most=0,Seen=0;double Spent=0,Real=0;

 // ---- the sheet
 static UTexture2D* Picture(const uint8*& At,const uint8* End,bool Colour){
  int32 Head[4];if(At+16>End)return nullptr;FMemory::Memcpy(Head,At,16);At+=16;const int32 W=Head[0],H=Head[1],Mips=Head[2],Packed=Head[3];
  if(W<16||W>8192||H<16||H>8192||Mips<1||Mips>12||Packed<1||At+Packed>End)return nullptr;
  int64 Size=0;for(int32 i=0;i<Mips;i++)Size+=int64(FMath::Max(4,W>>i))*FMath::Max(4,H>>i);TArray64<uint8> Raw;Raw.SetNumUninitialized(Size);
  if(!FCompression::UncompressMemory(NAME_Zlib,Raw.GetData(),Size,At,Packed))return nullptr;At+=Packed;
  auto T=UTexture2D::CreateTransient(W,H,PF_DXT5);if(!T)return nullptr;T->SRGB=Colour;T->NeverStream=true;T->Filter=TF_Trilinear;T->AddressX=T->AddressY=TA_Clamp;auto D=T->GetPlatformData();const uint8* From=Raw.GetData();
  for(int32 i=0;i<Mips;i++){const int32 w=FMath::Max(4,W>>i),h=FMath::Max(4,H>>i),n=w*h;if(i)D->Mips.Add(new FTexture2DMipMap(w,h,1));auto& M=D->Mips[i];M.BulkData.Lock(LOCK_READ_WRITE);FMemory::Memcpy(M.BulkData.Realloc(n),From,n);M.BulkData.Unlock();From+=n;}
  T->UpdateResource();return T;
 }
 bool Load(){
  if(Tried)return Sheet&&!Past;Tried=true;if(!FApp::CanEverRender()||FParse::Param(FCommandLine::Get(),TEXT("OldFire")))return false;const double Began=FPlatformTime::Seconds();
  TArray<uint8> File;if(!FFileHelper::LoadFileToArray(File,*(FPaths::ProjectContentDir()/TEXT("Ward/Fire.bin")),FILEREAD_Silent)||File.Num()<64){UE_LOG(LogTemp,Warning,TEXT("FIRE no Fire.bin, the old sprites burn instead"));return false;}
  const uint8* At=File.GetData();const uint8* End=At+File.Num();int32 Head[2];FMemory::Memcpy(Head,At,8);At+=8;if(Head[0]!=0x33524946||Head[1]<1||Head[1]>32||At+Head[1]*48>End)return false; // "FIR3"
  for(int32 i=0;i<Head[1];i++){float V[12];FMemory::Memcpy(V,At,48);At+=48;FClip C;C.U=V[1];C.V=V[2];C.W=V[3];C.H=V[4];C.Across=FMath::Max(1,int32(V[5]));C.Count=FMath::Max(1,int32(V[6]));C.Rate=V[7];C.Wide=V[8];C.High=V[9];C.Top=V[10];C.Span=V[11];const int32 K=FMath::Clamp(int32(V[0]),0,Looks-1);Kinds[K].Add(Clips.Add(C));}
  for(const auto& K:Kinds)if(K.IsEmpty())return false;
  auto A=Picture(At,End,true);auto B=A?Picture(At,End,false):nullptr;auto C=B?Picture(At,End,false):nullptr;if(!C)return false;for(auto T:{A,B,C})T->AddToRoot();Sheet=A;Burnt=B;Glow=C;
  UE_LOG(LogTemp,Display,TEXT("FIRE %d kinds of flame on a %dx%d sheet, %.0f ms"),Clips.Num(),A->GetSizeX(),A->GetSizeY(),(FPlatformTime::Seconds()-Began)*1000);return true;
 }
 int32 Pick(int32 Look) const{const auto& K=Kinds[FMath::Clamp(Look,0,Looks-1)];return K[FMath::RandHelper(K.Num())];}
 void Own(AGunFX* F){if(Owner.Get()==F)return;Owner=F;Mesh=nullptr;Shown=-1;Patches.Reset();Loose.Reset();Held.Reset();Flakes.Reset();Scorches.Reset();for(auto& C:Crackle)C=nullptr;for(auto& C:Hot)C=nullptr;}
 void Hush(){Patches.Reset();Loose.Reset();Held.Reset();Flakes.Reset();for(auto& S:Scorches){S.Live=false;if(auto D=S.D.Get())D->SetVisibility(false);}
  for(int32 i=0;i<2;i++)if(auto C=Crackle[i].Get();C&&!Ending[i]){Ending[i]=true;C->FadeOut(.35f,0);}} // nothing steps the fires behind a loading screen, so nobody else would end their sound
 static int32 Level(const UWorld* W){const auto PC=W->GetFirstPlayerController();const auto P=PC?Cast<ARunner>(PC->GetPawn()):nullptr;return P?P->GraphicsPreset:2;}
 // Never the same twice, and never a pulse: three speeds of noise. Calm keeps only a slow breath.
 static float Flicker(double T,float Seed){if(Lit::Calm())return 1+.07f*FMath::PerlinNoise1D(float(T*1.1+Seed));return 1+.26f*FMath::PerlinNoise1D(float(T*2.6+Seed))+.20f*FMath::PerlinNoise1D(float(T*6.7+Seed*3))+.12f*FMath::PerlinNoise1D(float(T*14.3+Seed*7));}

 // ---- what burns
 FCard Card(int32 Look,const FVector& P,float High,float Life){FCard C;C.Clip=Pick(Look);C.P=P;C.High=High;C.Life=Life;C.Phase=Any(0,400);C.Rate=Any(.9f,1.25f)*FMath::Clamp(FMath::Sqrt(55/FMath::Max(12.f,High)),.72f,1.35f);C.Fat=Any(.88f,1.18f);C.Flip=FMath::RandBool();C.Seed=Any(0,100);return C;} // small flames are quicker than large ones
 void Patch(AGunFX* F,const FVector& Floor,float Radius,float Left){
  Own(F);const UWorld* W=F->GetWorld();const FCollisionObjectQueryParams Solid(ECC_WorldStatic);FHitResult H;const int32 Fine=Level(W);
  if(Patches.Num()>=PatchMost)Patches.RemoveAt(0);FPatch Q;Q.P=Floor;Q.Radius=Radius;Q.Life=FMath::Max(.6f,Left);Q.Seed=Any(0,100);
  const float Crowd=Patches.Num()>28?.6f:Patches.Num()>14?.8f:1.f;const int32 N=FMath::Clamp(FMath::RoundToInt((Fine<=0?5.f:Fine==1?6.f:7.f)*Crowd*FMath::Pow(Radius/70,1.05f)),4,20);const float Spin=Any(0,2*PI),Big=Radius<100?1.f:Radius<140?1.25f:1.5f;
  for(int32 i=0;i<N;i++){
   const float Out=FMath::Sqrt((i+.45f)/N),A=Spin+i*2.39996f+Any(-.35f,.35f);FVector P=Floor+FVector(FMath::Cos(A),FMath::Sin(A),0)*Radius*.86f*Out;const FVector Mid=Floor+FVector(0,0,32),Edge=P+FVector(0,0,32);
   if(W->LineTraceSingleByObjectType(H,Mid,Edge,Solid)){if(H.Distance<24)continue;P=FMath::Lerp(Mid,Edge,double((H.Distance-22)/FMath::Max(1.f,float(FVector::Dist(Mid,Edge)))));}
   if(!W->LineTraceSingleByObjectType(H,FVector(P.X,P.Y,Floor.Z+45),FVector(P.X,P.Y,Floor.Z-60),Solid)||H.ImpactNormal.Z<.5)continue;P.Z=H.ImpactPoint.Z; // no flames over an edge
   const bool Rim=Out>.80f&&i%3==0,High=Big>1.3f&&Out<.55f&&i%2==0;const float Tall_=High?Any(85,125):(Rim?Any(16,28):FMath::Lerp(64.f,34.f,Out)*Any(.55f,1.3f))*Big;
   FCard C=Card(High?Tall:Rim?Islands:Strip,P,Tall_,Q.Life);C.Wait=Out*Radius*.0030f+Any(0,.07f);C.Life=Q.Life-FMath::Square(Any(0,1))*FMath::Min(1.3f,Q.Life*.32f);if(i<3)C.Life=Q.Life;C.Last=C.Life>Q.Life-.5f;Q.Cards.Add(C);}
  Patches.Add(MoveTemp(Q));Scorch(F,Floor,Radius*1.35f,FMath::Max(.6f,Left));
 }
 void Scorch(AGunFX* F,const FVector& P,float Size,float Burn){
  FHitResult H;if(!F->GetWorld()->LineTraceSingleByObjectType(H,P+FVector(0,0,40),P-FVector(0,0,90),FCollisionObjectQueryParams(ECC_WorldStatic)))return;auto Base=MarkPaint(true);if(!Base)return;
  int32 Pick_=-1;float Old=-1;for(int32 i=0;i<Scorches.Num();i++){if(!Scorches[i].Live){Pick_=i;break;}if(Scorches[i].Age-Scorches[i].Burn>Old){Old=Scorches[i].Age-Scorches[i].Burn;Pick_=i;}}
  if((Pick_<0||Scorches[Pick_].Live)&&Scorches.Num()<ScorchMost){Pick_=Scorches.Num();auto D=NewObject<UDecalComponent>(F);D->SetupAttachment(F->GetRootComponent());D->SetFadeScreenSize(.002f);D->RegisterComponent();auto M=UMaterialInstanceDynamic::Create(Base,D);M->SetTextureParameterValue(TEXT("Shape"),Burnt);M->SetTextureParameterValue(TEXT("Relief"),Glow);D->SetDecalMaterial(M);auto& S=Scorches.AddDefaulted_GetRef();S.D=D;S.M=M;}
  if(!Scorches.IsValidIndex(Pick_))return;auto& S=Scorches[Pick_];auto D=S.D.Get();auto M=S.M.Get();if(!D||!M){Scorches.RemoveAt(Pick_);return;}
  S.Live=true;S.Age=0;S.Burn=Burn;S.Size=Size;S.Seed=Any(0,100);const auto& L=MarkLooks[MScorch];const auto Put=[M](const TCHAR* N,float V){M->SetScalarParameterValue(N,V);};
  Put(TEXT("Cell"),MScorch*4+FMath::RandRange(0,3));Put(TEXT("Soot"),1);Put(TEXT("Spread"),0);Put(TEXT("Hole"),0);Put(TEXT("Metal"),0);Put(TEXT("Rough"),L.Rough);Put(TEXT("Side"),Size*2);Put(TEXT("Heat"),0);Put(TEXT("Fade"),0);M->SetVectorParameterValue(TEXT("Bare"),L.Bare);M->SetVectorParameterValue(TEXT("Dust"),L.Dust);
  D->DecalSize=FVector(26,Size,Size);D->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXY(-H.ImpactNormal,FVector(FMath::Cos(S.Seed),FMath::Sin(S.Seed),0)).ToQuat(),H.ImpactPoint));D->SetVisibility(true);
 }
 void Hold(AGunFX* F,uint64 Key,const FVector& P,float High,float Trail,int32 Look,float Wide){
  Own(F);auto Q=Held.Find(Key);if(!Q){if(Held.Num()>520)return;Q=&Held.Add(Key);Q->P=P;Q->Clip=Pick(Look<0?Lick:Look);Q->Phase=Any(0,400);Q->Rate=Any(.95f,1.3f);Q->Flip=FMath::RandBool();Q->Seed=Any(0,100);if(Look==Tall)Q->High=High*.75f;} // the wall hurts from its first moment, so it does not have to grow first
  else if(const double Gap=Now-Q->Set;Gap>1e-4){const FVector V=(P-Q->P)/Gap;if(V.SizeSquared()<FMath::Square(3000.))Q->V=FMath::Lerp(Q->V,V,FMath::Min(1.,Gap*14));}
  Q->P=P;Q->Set=Now;Q->Want=High;Q->Trail=Trail;Q->Wide=Wide;
 }
 void Fly(const FVector& P,const FVector& V,float Life){if(Flakes.Num()<FlakeMost){FFlake Q;Q.P=P;Q.V=V;Q.Life=Life;Q.Size=Any(.16f,.34f);Q.Seed=Any(0,100);Flakes.Add(Q);}}
 static void Reek(AGunFX* F,const FVector& P,float Size,float Thick){AGunFX::FMote S;S.P=P;S.V=FVector(Any(-14,14),Any(-14,14),Any(70,125));S.Life=Any(1.3f,2.3f);S.Size=Size;S.Grow=Size*Any(3.2f,5.f);S.Drag=.55f;S.Turn=Any(0,360);S.Spin=Any(-22,22);S.Seed=Any(0,1);const uint8 G=uint8(Any(30,46));S.C=FColor(G+7,G+2,G,uint8(FMath::Clamp(Thick,0.f,150.f)));F->Emit(AGunFX::Smoke,S);}

 // ---- onto the screen
 // Upright and turned to the camera about the vertical, leaning towards it only as far as it is looked down on, so nobody sees a card from above.
 void Stand(const FVector& P,float High,float Wide,const FClip& C,float Frame,bool Flip,const FVector& Lean,const FVector& Eye){
  const FVector To=P-Eye;const double Far=To.Size();if(High<1.5f||Far<38||Quads.Num()>=Rooms[2])return;
  const FVector Way=To/Far,Right=FVector::CrossProduct(FVector::UpVector,FVector(Way.X,Way.Y,0).GetSafeNormal(UE_SMALL_NUMBER,FVector::ForwardVector));const double Down=FMath::Clamp(-Way.Z,0.,1.);
  FVector Up=FMath::Lerp(FVector::UpVector,(FVector::UpVector-Way*Way.Z).GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector),.85*FMath::SmoothStep(.25,.85,Down)).GetSafeNormal();
  const float Near=FMath::Clamp(float((Far-38)/70),0.f,1.f);const int32 k=int32(Frame)%C.Count;const float U=C.U+(k%C.Across)*C.W,V=C.V+(k/C.Across)*C.H;
  FQuad Q;Q.P=P-Up*High*.025;Q.X=Right*Wide*.5*(.35f+.65f*Near);Q.Y=Up*High*Near+Lean;Q.U0=Flip?U+C.W:U;Q.U1=Flip?U:U+C.W;Q.V0=V;Q.V1=V+C.H;Q.Far=Far;Quads.Add(Q);
 }
 // Height of the flames themselves, not of the card.
 void Flame(const FCard& Q,const FVector& P,float High,const FVector& Lean,const FVector& Eye){const FClip& C=Clips[Q.Clip];const float Card_=High/C.Top;Stand(P,Card_,Card_*C.Wide/C.High*Q.Fat,C,Q.Phase+Q.Age*C.Rate*Q.Rate,Q.Flip,Lean,Eye);}
 // How much of itself a flame is at this moment: up with a flare, down with a last lick.
 static float Grown(const FCard& Q){
  const float T=Q.Age-Q.Wait,Left=Q.Life-Q.Age;if(T<=0||Left<=0)return 0;const float Up=FMath::Min(1.f,T/.26f),Rise=Up*Up*(3-2*Up)*(1+.22f*FMath::Sin(FMath::Min(1.f,T/.45f)*PI)),End=Q.Last?.30f:.55f;if(Left>=End)return Rise;
  const float K=Left/End;return Rise*FMath::Pow(K,.8f)*(1+(Q.Last?.35f:.15f)*FMath::Sin(K*PI*2.5f)*K);
 }
 void Draw(AGunFX* F){
  auto M=Mesh.Get();if(Quads.IsEmpty()){if(M&&Shown>=0){M->SetVisibility(false);Shown=-1;}return;}
  if(!M){
   auto Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent.Widget3DPassThrough_Translucent"));if(!Base)return;
   M=NewObject<UProceduralMeshComponent>(F);M->SetupAttachment(F->GetRootComponent());M->SetUsingAbsoluteLocation(true);M->SetUsingAbsoluteRotation(true);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCastShadow(false);M->SetVisibleInRayTracing(false);M->bAffectDynamicIndirectLighting=false;M->SetTranslucentSortPriority(1);M->SetReceivesDecals(false);M->RegisterComponent();M->SetWorldTransform(FTransform::Identity);Mesh=M;
   auto D=UMaterialInstanceDynamic::Create(Base,M);static float Bright=3.1f;FParse::Value(FCommandLine::Get(),TEXT("FireBright="),Bright);D->SetTextureParameterValue(TEXT("SlateUI"),Sheet);D->SetVectorParameterValue(TEXT("TintColorAndOpacity"),FLinearColor(Bright,Bright,Bright,1));D->SetVectorParameterValue(TEXT("BackColor"),FLinearColor(0,0,0,0));D->SetScalarParameterValue(TEXT("OpacityFromTexture"),1);
   for(int32 s=0;s<3;s++){const int32 N=Rooms[s];TArray<FVector> P,Nn;TArray<FVector2D> UV;TArray<int32> I;P.SetNumZeroed(N*4);Nn.Init(FVector::UpVector,N*4);UV.SetNumZeroed(N*4);I.Reserve(N*6);for(int32 q=0;q<N;q++){const int32 v=q*4;P[v+1]=FVector(.01,0,0);P[v+2]=FVector(0,.01,0);I.Append({v,v+1,v+2,v+2,v+1,v+3});}M->CreateMeshSection(s,P,I,Nn,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),false);M->SetMaterial(s,D);M->SetMeshSectionVisible(s,false);}
  }
  Quads.Sort([](const FQuad& A,const FQuad& B){return A.Far>B.Far;});const int32 s=Quads.Num()<=Rooms[0]?0:Quads.Num()<=Rooms[1]?1:2,N=Rooms[s];Most=FMath::Max(Most,Quads.Num());
  TArray<FVector> P,Nn;TArray<FVector2D> UV;P.SetNumUninitialized(N*4);Nn.Init(FVector::UpVector,N*4);UV.SetNumUninitialized(N*4);
  for(int32 q=0;q<N;q++){if(q>=Quads.Num()){for(int32 v=0;v<4;v++){P[q*4+v]=Quads[0].P;UV[q*4+v]=FVector2D::ZeroVector;}continue;}
   const FQuad& Q=Quads[q];P[q*4]=Q.P-Q.X;P[q*4+1]=Q.P+Q.X;P[q*4+2]=Q.P-Q.X+Q.Y;P[q*4+3]=Q.P+Q.X+Q.Y;UV[q*4]=FVector2D(Q.U0,Q.V1);UV[q*4+1]=FVector2D(Q.U1,Q.V1);UV[q*4+2]=FVector2D(Q.U0,Q.V0);UV[q*4+3]=FVector2D(Q.U1,Q.V0);}
  M->UpdateMeshSection(s,P,Nn,UV,TArray<FColor>(),TArray<FProcMeshTangent>());
  if(Shown!=s){for(int32 k=0;k<3;k++)M->SetMeshSectionVisible(k,k==s);if(Shown<0)M->SetVisibility(true);Shown=s;}
 }
 void Step(AGunFX* F,float D,const FVector& Eye){
  Own(F);Now+=D;Seen++;Real+=FApp::GetDeltaTime();Quads.Reset();Lights=MoveTemp(Lit_);Lit_.Reset();if(!Sheet||Past)return;const double Began=FPlatformTime::Seconds();const bool Calm=Lit::Calm();const int32 Fine=Level(F->GetWorld());
  // ---- burning ground
  for(int32 i=Patches.Num()-1;i>=0;i--){
   FPatch& Q=Patches[i];Q.Age+=D;if(Q.Age>=Q.Life){Patches.RemoveAt(i);continue;}const double Far=FVector::Dist(Q.P,Eye);if(Far>7000)continue;const float On=FMath::Min(1.f,Q.Age*3)*FMath::Min(1.f,(Q.Life-Q.Age)*1.6f);
   for(auto& C:Q.Cards){C.Age=Q.Age;const float G=Grown(C);if(G<=.02f)continue;const float Gust=1+.16f*FMath::PerlinNoise1D(float(Now*1.7+C.Seed));Flame(C,C.P,C.High*G*Gust,FVector(FMath::PerlinNoise1D(float(Now*.6+Q.Seed)),FMath::PerlinNoise1D(float(Now*.5+Q.Seed+40)),0)*C.High*.30,Eye);}
   Lights.Add({Q.P,On*(Q.Radius/70),Q.Seed});if(Far>3200)continue;
   if((Q.Spit-=D)<=0){Q.Spit=Any(.10f,.42f)*70/Q.Radius*(Fine<=0?2:1);const float A=Any(0,2*PI),R=Q.Radius*Any(0,.8f);Fly(Q.P+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,Any(8,40)),FVector(Any(-26,26),Any(-26,26),Any(90,230)),Any(.45f,1.5f));}
   if((Q.Puff-=D)<=0){Q.Puff=Any(.26f,.5f)*(Fine<=0?1.7f:1)*FMath::Max(1.f,Patches.Num()/6.f);const float A=Any(0,2*PI),R=Q.Radius*Any(0,.6f);Reek(F,Q.P+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,Any(45,80)),Any(13,22)*FMath::Sqrt(Q.Radius/70),(Fine<=0?85:120)*On);}
  }
  for(int32 i=Loose.Num()-1;i>=0;i--){FCard& C=Loose[i];C.Age+=D;if(C.Age>=C.Life){Loose.RemoveAtSwap(i);continue;}C.P+=C.Drift*D;C.Drift*=FMath::Exp(-1.6*D);Flame(C,C.P,C.High*Grown(C),-C.Drift*.12,Eye);}
  // ---- flames that cling to something. They swing after it, and the faster it goes the further they are drawn out.
  for(auto It=Held.CreateIterator();It;++It){
   FHeld& Q=It.Value();const float Gone=float(Now-Q.Set);const float Want=Gone>.13f?0:Q.Want;Q.High+=(Want-Q.High)*FMath::Min(1.f,D*(Want>Q.High?11.f:8.f));if(Gone>.13f&&Q.High<2){It.RemoveCurrent();continue;}
   Q.Phase+=D*Clips[Q.Clip].Rate*Q.Rate;Q.Swing=FMath::Lerp(Q.Swing,Q.V,FMath::Min(1.f,D*7));const FVector P=Q.P+Q.V*FMath::Min(Gone,.07f);FVector Lean=-Q.Swing*.24*Q.Trail;Lean.Z*=.5;if(const FVector Away=(P-Eye).GetSafeNormal2D();(Lean|Away)>0)Lean-=Away*(Lean|Away)*.9;const float High=Q.High*(1+.18f*FMath::PerlinNoise1D(float(Now*3.1+Q.Seed)));Lean=Lean.GetClampedToMaxSize(High*1.25);
   const FClip& C=Clips[Q.Clip];const float Card_=High/C.Top;Stand(P,Card_*(1-.25f*FMath::Min(1.f,float(Lean.Size())/FMath::Max(1.f,High))),Q.Wide>0?Q.Wide/C.Span:Card_*C.Wide/C.High,C,Q.Phase,Q.Flip,Lean/C.Top,Eye);
   if((Q.Spit-=D)<=0){Q.Spit=Any(.5f,1.9f);if(FVector::DistSquared(P,Eye)<FMath::Square(2600.))Fly(P+FVector(Any(-8,8),Any(-8,8),High*.4f),Q.V*.35+FVector(Any(-30,30),Any(-30,30),Any(80,200)),Any(.35f,1.1f));}
  }
  // ---- flakes: thin, tumbling on the hot air, gone within a second or so
  {const FClip& C=Clips[Kinds[Flake][0]];for(int32 i=Flakes.Num()-1;i>=0;i--){
   FFlake& Q=Flakes[i];Q.Age+=D;if(Q.Age>=Q.Life){Flakes.RemoveAtSwap(i);continue;}const FVector W=Q.P*.011+FVector(Q.Seed,0,Now*.9);
   Q.V+=FVector(FMath::PerlinNoise3D(W),FMath::PerlinNoise3D(W+FVector(31,7,0)),.25*FMath::PerlinNoise3D(W+FVector(5,53,0)))*900*D;Q.V.X*=FMath::Exp(-1.9*D);Q.V.Y*=FMath::Exp(-1.9*D);Q.V.Z=FMath::FInterpTo(Q.V.Z,70.,D,1.3f);Q.P+=Q.V*D;
   if(Quads.Num()>=Rooms[2])break;const FVector To=Q.P-Eye;const double Far=To.Size();if(Far<50)continue;const float K=1-Q.Age/Q.Life,Wink=FMath::PerlinNoise1D(float(Now*9+Q.Seed*5))>-.35f?1.f:.35f,S=FMath::Max(Q.Size,float(Far)*.00042f)*FMath::Min(1.f,K*2.4f)*Wink;
   const FVector Way=To/Far,Along=Q.V-Way*(Q.V|Way);const double Run=Along.Size();FQuad A;A.Y=(Run>1?Along/Run:FVector::UpVector)*(S*2.2+FMath::Min(Run*.012,5.));A.X=FVector::CrossProduct(A.Y.GetSafeNormal(),Way)*S;A.P=Q.P-A.Y*.5;A.U0=C.U;A.U1=C.U+C.W;A.V0=C.V;A.V1=C.V+C.H;A.Far=Far;Quads.Add(A);}}
  // ---- scorches: embers under the flames, a glowing edge once they are out, then only soot
  for(auto& S:Scorches)if(S.Live){
   auto Dd=S.D.Get();auto M=S.M.Get();if(!Dd||!M){S.Live=false;continue;}S.Age+=D;const float After=S.Age-S.Burn;if(After>34){S.Live=false;Dd->SetVisibility(false);continue;}
   const float Heat=After<0?FMath::Min(1.f,S.Age*1.6f)*(.54f+.12f*(Flicker(Now,S.Seed)-1)):.62f*FMath::Exp(-After*.75f);if(After<6)M->SetScalarParameterValue(TEXT("Heat"),Heat<.05f?0:Heat);M->SetScalarParameterValue(TEXT("Fade"),FMath::Min(1.f,S.Age*2.2f)*FMath::Clamp((34-After)/8,0.f,1.f));}
  // ---- light: patches that touch share a lamp, and StepHazards hands out six for everything there is
  const float Reach=340;for(int32 i=0;i<Lights.Num();i++){auto& A=Lights[i];if(A.Power<=0)continue;FVector Sum=A.P*A.Power;float Total=A.Power;for(int32 k=i+1;k<Lights.Num();k++){auto& B=Lights[k];if(B.Power>0&&FVector::DistSquared(A.P,B.P)<FMath::Square(Reach)){Sum+=B.P*B.Power;Total+=B.Power;B.Power=0;}}
   A.P=Sum/Total;A.Power=Total;if(Total<.02f)continue;const float Share=FMath::Pow(Total,.72f),Beat=Flicker(Now,A.Seed);const FVector Sway=Calm?FVector::ZeroVector:FVector(FMath::PerlinNoise1D(float(Now*3.3+A.Seed)),FMath::PerlinNoise1D(float(Now*2.9+A.Seed+9)),.6f*FMath::PerlinNoise1D(float(Now*4.1+A.Seed+5)))*22;
   F->Glimmer(Sum/Total+FVector(0,0,74)+Sway,FLinearColor(1,.40f,.10f),1900*Share*Beat,FMath::Min(1100.f,430+130*Share));}
  Crackles(F,Eye);Shimmer(F,Eye,Fine);Draw(F);Spent+=FPlatformTime::Seconds()-Began;
 }
 // Hot air over the three nearest fires, High and Ultra only. M_Heat comes from Pipeline/Fire/heat.py; a copy of the game without it has no shimmer.
 void Shimmer(AGunFX* F,const FVector& Eye,int32 Fine){
  static UMaterialInterface* Air=nullptr;static UStaticMesh* Card=nullptr;static bool Asked=false;if(!Asked){Asked=true;Air=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Bodycam/M_Heat.M_Heat"),nullptr,LOAD_NoWarn|LOAD_Quiet);if(Air){Air->AddToRoot();Card=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));if(Card)Card->AddToRoot();}}if(!Air||!Card)return;
  TArray<const FLight*,TInlineAllocator<16>> Near;if(Fine>=2)for(const auto& L:Lights)if(L.Power>.3f&&FVector::DistSquared(L.P,Eye)<FMath::Square(1600.)&&FVector::DistSquared(L.P,Eye)>FMath::Square(90.))Near.Add(&L);Near.Sort([&](const FLight& A,const FLight& B){return FVector::DistSquared(A.P,Eye)<FVector::DistSquared(B.P,Eye);});
  for(int32 i=0;i<3;i++){auto C=Hot[i].Get();if(i>=Near.Num()){if(C)C->SetVisibility(false);continue;}
   if(!C){C=NewObject<UStaticMeshComponent>(F);C->SetupAttachment(F->GetRootComponent());C->SetUsingAbsoluteLocation(true);C->SetUsingAbsoluteRotation(true);C->SetUsingAbsoluteScale(true);C->SetStaticMesh(Card);C->SetMaterial(0,UMaterialInstanceDynamic::Create(Air,C));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->SetVisibleInRayTracing(false);C->SetTranslucentSortPriority(2);C->RegisterComponent();Hot[i]=C;}
   const auto& L=*Near[i];const float Size=FMath::Min(3.2f,1.5f+.45f*L.Power);const FVector Back=(Eye-L.P).GetSafeNormal2D();C->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZX(Back,FVector::CrossProduct(FVector::UpVector,Back)).ToQuat(),L.P+FVector(0,0,95)+Back*30,FVector(Size,1.9,1)));if(auto M=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)))M->SetScalarParameterValue(TEXT("Amount"),FMath::Min(1.f,L.Power));C->SetVisibility(true);}
 }
 // The recording of a fire, held to the two that are loudest from here and moved along with them.
 void Crackles(AGunFX* F,const FVector& Eye){
  static USoundBase* Wave=nullptr;static bool Asked=false;if(!Asked){Asked=true;Wave=LoadObject<USoundBase>(nullptr,TEXT("/Game/Night/Maps/Audio/Embers.Embers"),nullptr,LOAD_NoWarn);if(Wave)Wave->AddToRoot();}if(!Wave)return;
  const auto Loud=[&](const FLight& L){return L.Power/(1e5+FVector::DistSquared(L.P,Eye));};const FLight* Best[2]={};for(const auto& L:Lights){if(L.Power<.05f||FVector::DistSquared(L.P,Eye)>FMath::Square(3200.))continue;if(!Best[0]||Loud(L)>Loud(*Best[0])){Best[1]=Best[0];Best[0]=&L;}else if(!Best[1]||Loud(L)>Loud(*Best[1]))Best[1]=&L;}
  // Each keeps to the fire it has, as long as that is one of the two.
  if(Best[1]&&Crackle[0].IsValid()&&Crackle[1].IsValid()&&FVector::DistSquared(Crackle[0]->GetComponentLocation(),Best[0]->P)>FVector::DistSquared(Crackle[0]->GetComponentLocation(),Best[1]->P))Swap(Best[0],Best[1]);
  for(int32 i=0;i<2;i++){auto C=Crackle[i].Get();
   if(!Best[i]){if(C&&!Ending[i]){Ending[i]=true;C->FadeOut(.35f,0);}continue;}
   if(!C){C=NewObject<UAudioComponent>(F);C->SetupAttachment(F->GetRootComponent());C->SetUsingAbsoluteLocation(true);C->bAutoActivate=false;C->bAutoDestroy=false;C->SetSound(Wave);C->AttenuationSettings=F->Reaches[1];C->RegisterComponent();Crackle[i]=C;}
   C->SetWorldLocation(Best[i]->P);if(Ending[i]||!C->IsPlaying()){Ending[i]=false;C->SetPitchMultiplier(Any(.94f,1.12f));C->FadeIn(.2f,1,Any(0,3));}C->SetVolumeMultiplier(FMath::Clamp(.42f*FMath::Sqrt(Best[i]->Power),.2f,1.1f));}
 }
};
static FFires& Fires(){static FFires F;return F;}
static uint64 FireKey(const void* Who,int32 Slot){return (uint64(PointerHash(Who))<<20)^uint64(uint32(Slot));}
bool Night::FireReady(){return Fires().Load();}
void Night::FireWarm(AGunFX* F){Fires().Load();Fires().Own(F);}
void Night::FirePatch(AGunFX* F,const FVector& Floor,float Radius,float Left){if(F&&Fires().Load())Fires().Patch(F,Floor,Radius,Left);}
void Night::FireTongue(AGunFX* F,const FVector& Base,float High,float Life,const FVector& Drift,int32 Look){auto& X=Fires();if(!F||!X.Load()||X.Loose.Num()>=150)return;X.Own(F);auto C=X.Card(Look>=0?Look:High>85?FFires::Tall:High>24?FFires::Lick:FFires::Islands,Base,High,Life);C.Drift=Drift;X.Loose.Add(C);}
void Night::FireHold(AGunFX* F,const void* Who,int32 Slot,const FVector& Base,float High,float Trail,int32 Look,float Wide){if(F&&Fires().Load())Fires().Hold(F,FireKey(Who,Slot),Base,High,Trail,Look,Wide);}
void Night::FireSpark(AGunFX* F,const FVector& P,const FVector& V,float Life){if(F&&Fires().Load()){Fires().Own(F);Fires().Fly(P,V,Life);}}
void Night::FireHush(){Fires().Hush();}
// Where someone burns: the slot, how far behind the bone and above it, how high, and how far out of the body towards whoever looks. The first five are what is left of it far away.
void Night::FireBody(AHollow* Z,AGunFX* F,float Size,float Heat){
 struct FSpot {int32 Slot;float Back,Up,High,Near;};static const FSpot Spots[]={{SSpine2,11,2,66,-6},{SHead,3,3,44,-5},{SSpine,-4,-6,50,19},{SClavicleL,4,-2,46,8},{SClavicleR,4,-2,52,8},{SSpine2,-2,-14,40,21},{SForearmL,1,-3,38,7},{SForearmR,1,-3,42,7},{SThighL,-2,-20,44,14},{SThighR,-2,-16,38,14},{SCalfL,2,-10,32,9},{SCalfR,2,-10,34,9},{SArmR,3,-3,38,9},{SArmL,3,-5,34,9}};
 if(!F||!Fires().Load()||!Z->Mesh||!Z->Mesh->GetSkeletalMeshAsset())return;const auto Rig=FRig::For(Z->Mesh->GetSkeletalMeshAsset());if(!Rig.IsValid())return;
 const auto PC=Z->GetWorld()->GetFirstPlayerController();const FVector Eye=PC&&PC->PlayerCameraManager?PC->PlayerCameraManager->GetCameraLocation():FVector::ZeroVector;const double Far=FVector::Dist(Eye,Z->GetActorLocation());if(Far>7000)return;
 const float Bulk=Z->Kind==Titan?2.1f:1.f,Up=Z->Kind==Titan?1.3f:1.f;const int32 N=Far>2400?5:int32(UE_ARRAY_COUNT(Spots));const FVector Ahead=Z->GetActorForwardVector();
 if(Far<4200)Fires().Lit_.Add({Z->GetActorLocation()+FVector(0,0,-10)*Size,.62f*Size*Heat,float(PointerHash(Z)&255)});
 for(int32 i=0;i<N;i++){const auto& S=Spots[i];const int32 B=Rig->Bone[S.Slot];if(B<0)continue;FVector P=Z->Mesh->GetBoneLocation(Z->Mesh->GetBoneName(B));P+=(-Ahead*S.Back+FVector(0,0,S.Up)+(Eye-P).GetSafeNormal2D()*S.Near*(S.Near>0?Bulk:1.f))*Size;FireHold(F,Z,i,P,S.High*Up*Size*Heat*(Far>2400?1.35f:1.f));}
}
#if !UE_BUILD_SHIPPING
// For pictures and times, alone in a district: "blaze trail count ahead [seconds]" lays a trail across the view, "blaze pool radius ahead [seconds]"
// one patch, "blaze clear" puts all out, "blaze level|old|calm n" switches the graphics, the sprites from before and reduced motion, both as the server does it and with the harm. "blaze row count ahead" is the trail on the way ahead. "blaze time name" writes down how long a frame took since the last one.
static FAutoConsoleCommandWithWorldAndArgs BlazeTest(TEXT("blaze"),TEXT(""),FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& V,UWorld* W){
 const auto PC=W?W->GetFirstPlayerController():nullptr;const auto P=PC?PC->GetPawn():nullptr;const auto S=W?W->GetGameState<AField>():nullptr;if(!P||!S||V.IsEmpty())return;const auto N=[&](int32 i,float Else){return V.IsValidIndex(i)?FCString::Atof(*V[i]):Else;};auto& X=Fires();
 if(V[0]==TEXT("clear")){S->Acids.Reset();X.Hush();return;}
 if(V[0]==TEXT("level")){if(auto R=Cast<ARunner>(P)){R->GraphicsPreset=FMath::Clamp(int32(N(1,2)),0,3);R->ApplyPresentation();}for(const TCHAR* C:{TEXT("r.DynamicRes.OperationMode 0"),TEXT("t.MaxFPS 0"),TEXT("r.VSync 0")})PC->ConsoleCommand(C);return;}
 if(V[0]==TEXT("old")){X.Hush();X.Past=N(1,1)!=0;return;}if(V[0]==TEXT("calm")){Lit::Prefs().Calm=N(1,1)!=0;return;}
 if(V[0]==TEXT("wall")){const FRotator Y(0,PC->GetControlRotation().Yaw,0);const FVector On=Y.Vector(),Side=FRotationMatrix(Y).GetUnitAxis(EAxis::Y);const float Ahead=N(1,600),Left=N(2,2); // a piece of the Foreman's wall, 7 m out from him and standing still, on any map
  for(TActorIterator<AGunFX> F(W);F;++F)for(int32 i=0;i<7;i++){const FVector Q=P->GetActorLocation()+On*Ahead+Side*61*(i-3.);FHitResult H;if(!W->LineTraceSingleByObjectType(H,Q,Q-FVector(0,0,300),FCollisionObjectQueryParams(ECC_WorldStatic)))continue;const float High=110*(1+.22f*FMath::Sin(i*2.1f));
   for(int32 e=0;e<2;e++){const uint64 Key=9000001+i*2+e;X.Hold(*F,Key,H.ImpactPoint+On*9*((i*2+e*3)%5)-FVector(0,0,4),e?High*.5f:High,.32f,int32(e?Night::FlameRow:Night::FlameTall),e?120.f:0.f);if(auto Q2=X.Held.Find(Key))Q2->Set+=Left;}}return;}
 if(V[0]==TEXT("time")){UE_LOG(LogTemp,Display,TEXT("BLAZE time %s: %.2f ms a frame over %d frames, %.3f ms of it for the fire, %d cards at most"),V.IsValidIndex(1)?*V[1]:TEXT(""),1000*X.Real/FMath::Max(1,X.Seen),X.Seen,1000*X.Spent/FMath::Max(1,X.Seen),X.Most);X.Real=0;X.Spent=0;X.Seen=0;X.Most=0;return;}
 const FRotator Yaw(0,PC->GetControlRotation().Yaw,0);const FVector On=Yaw.Vector(),Side=FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y),Mid=P->GetActorLocation()+On*N(2,500);const bool Pool=V[0]==TEXT("pool"),Row=V[0]==TEXT("row");const int32 Count=Pool?1:int32(N(1,5));const float Radius=Pool?N(1,170):70,Left=N(3,Pool?7:3.4f);
 for(int32 i=0;i<Count;i++){const FVector Q=Mid+(Row?On*130*i:Side*130*(i-(Count-1)*.5));FHitResult H;if(!W->LineTraceSingleByObjectType(H,Q+FVector(0,0,60),Q-FVector(0,0,400),FCollisionObjectQueryParams(ECC_WorldStatic)))continue;AField::FAcid A;A.P=H.ImpactPoint;A.Left=Left;A.Radius=Radius;A.Harm=4;S->Acids.Add(A);S->Effect(Night::FxFire,A.P,A.P+FVector(0,0,Left),Radius);}}));
#endif
