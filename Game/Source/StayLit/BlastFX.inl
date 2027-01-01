// A barrel going up, and whatever flies about when something breaks. Included by GunFX.cpp after Fire.inl. Drawn only.
//
// The ball of fire is a gas simulation of its own (Pipeline/Fire/blast.py and ball.py), two out of doors and one under a ceiling, read from
// Content/Ward/Blast.bin as Fire.bin is. It plays on one card that is lit by the lamps around it (M_Blast): each point knows how much fire
// shines out of it, how much light from above and from the left gets there, and how much it hides. When it has burnt out, smoke that hangs
// takes over. Then sparks, the dust that is pushed along the ground, the lid, burnt ground, and light on everything around.
// Without Blast.bin or M_Blast it is made of the flames from Fire.bin and smoke.
struct FBlasts {
 struct FClip {int32 Kind=0,Count=64,Across=8;float Wide=800,High=800,Most=36;float At[64]={};UTexture2D* Sheet=nullptr;};
 struct FBall {FVector P=FVector::ZeroVector;float Age=0,Size=1,Seed=0,Puff=0;int32 Clip=-1;bool Flip=false,Low=false,Live=false;TWeakObjectPtr<UProceduralMeshComponent> Card;TWeakObjectPtr<UMaterialInstanceDynamic> Paint;};
 struct FBit {FVector P,V,Spin;FQuat Q=FQuat::Identity;float Age=99,Size=1,Life=9;int32 Kind=0,Bounces=0;bool Rest=true;};
 struct FHole {TWeakObjectPtr<UDecalComponent> D;TWeakObjectPtr<USceneComponent> Host;FVector P,N,Grain;float R=5,Age=0;int32 Kind=0,Cell=0;bool Live=false,Held=false;};
 struct FDrip {FVector P,N;float Left=0,Next=0;};struct FSaid {FString Name;FVector P;float In=0,Volume=1,Pitch=1;};
 static constexpr int32 Balls=6,Each[Night::ChipKinds]={54,34,54,40,30,18,6},HolesMost=72;
 TArray<FClip> Clips;UMaterialInterface* Ink=nullptr;UMaterialInterface* HolePaint=nullptr;UStaticMesh* Shapes[Night::ChipKinds]={};UStaticMesh* Wreck=nullptr;bool Tried=false; // rooted: they outlive every map
 TWeakObjectPtr<AGunFX> Owner;TArray<FBall> All;TArray<FBit> Bits;TWeakObjectPtr<UInstancedStaticMeshComponent> Sets[Night::ChipKinds];int32 Turn[Night::ChipKinds]={};
 TArray<FHole> Holes;TArray<FDrip> Drips;TArray<FSaid> Later;TMap<int32,TWeakObjectPtr<UStaticMeshComponent>> Wrecks;TWeakObjectPtr<UPointLightComponent> Sun;TMap<int32,float> Spit;
 struct FSteam {FVector P;float Left=0,Next=0;};TArray<FSteam> Steams; // wet ground that was hot for a moment

 bool Load(){
  if(Tried)return Clips.Num()&&Ink;Tried=true;if(!FApp::CanEverRender())return false;const double Began=FPlatformTime::Seconds();const auto Keep=[](UObject* O){if(O)O->AddToRoot();};
  static const TCHAR* Names[Night::ChipKinds]={TEXT("bit_plaster"),TEXT("bit_wood"),TEXT("bit_glass"),TEXT("bit_china"),TEXT("bit_down"),TEXT("bit_metal"),TEXT("drum_lid")};
  for(int32 i=0;i<Night::ChipKinds;i++){Shapes[i]=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Night/Props/P_%s.P_%s"),Names[i],Names[i]),nullptr,LOAD_NoWarn|LOAD_Quiet);Keep(Shapes[i]);}
  Wreck=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Night/Props/P_drum_burst.P_drum_burst"),nullptr,LOAD_NoWarn|LOAD_Quiet);Keep(Wreck);HolePaint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Marks/M_Hole.M_Hole"),nullptr,LOAD_NoWarn|LOAD_Quiet);Keep(HolePaint);
  Ink=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Bodycam/M_Blast.M_Blast"),nullptr,LOAD_NoWarn|LOAD_Quiet);Keep(Ink);
  TArray<uint8> File;if(!Ink||!FFileHelper::LoadFileToArray(File,*(FPaths::ProjectContentDir()/TEXT("Ward/Blast.bin")),FILEREAD_Silent)||File.Num()<300){UE_LOG(LogTemp,Warning,TEXT("BLAST no Blast.bin or M_Blast, plain flames instead"));return false;}
  const uint8* At=File.GetData();const uint8* End=At+File.Num();int32 Head[2];FMemory::Memcpy(Head,At,8);At+=8;if(Head[0]!=0x31534C42||Head[1]<1||Head[1]>6||At+Head[1]*288>End)return false; // "BLS1"
  for(int32 i=0;i<Head[1];i++){float V[72];FMemory::Memcpy(V,At,288);At+=288;auto& C=Clips.AddDefaulted_GetRef();C.Kind=int32(V[0]);C.Wide=V[1];C.High=V[2];C.Count=FMath::Clamp(int32(V[4]),2,64);C.Across=FMath::Clamp(int32(V[5]),1,16);C.Most=V[6];FMemory::Memcpy(C.At,V+8,256);}
  for(auto& C:Clips){C.Sheet=FFires::Picture(At,End,false);if(!C.Sheet){Clips.Reset();return false;}C.Sheet->AddToRoot();}
  UE_LOG(LogTemp,Display,TEXT("BLAST %d balls of fire, %.0f ms"),Clips.Num(),(FPlatformTime::Seconds()-Began)*1000);return true;
 }
 void Own(AGunFX* F){if(Owner.Get()==F)return;Owner=F;All.Reset();Bits.Reset();Holes.Reset();Drips.Reset();Later.Reset();Wrecks.Reset();Spit.Reset();Steams.Reset();Sun=nullptr;for(auto& S:Sets)S=nullptr;FMemory::Memzero(Turn);}
 void Wipe(){ // the town is gone
  for(auto& B:All){B.Live=false;if(auto C=B.Card.Get())C->SetVisibility(false);}for(auto& B:Bits){B.Age=B.Life;B.Rest=true;}for(auto& S:Sets)if(auto C=S.Get())C->SetVisibility(false);
  for(auto& H:Holes)Hide(H);for(auto& W:Wrecks)if(auto C=W.Value.Get())C->DestroyComponent();Wrecks.Reset();Drips.Reset();Later.Reset();Spit.Reset();Steams.Reset();if(auto L=Sun.Get())L->SetVisibility(false);}

 // ---- pieces
 UInstancedStaticMeshComponent* Set(AGunFX* F,int32 K){
  if(auto C=Sets[K].Get())return C;Load();auto Mesh=Shapes[K];if(!Mesh)return nullptr;
  auto C=NewObject<UInstancedStaticMeshComponent>(F);C->SetupAttachment(F->GetRootComponent());C->SetUsingAbsoluteLocation(true);C->SetUsingAbsoluteRotation(true);C->SetStaticMesh(Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(K>=Night::ChipMetal);C->SetVisibleInRayTracing(false);C->bAffectDynamicIndirectLighting=false;C->SetReceivesDecals(false);C->RegisterComponent();C->SetWorldTransform(FTransform::Identity);
  TArray<FTransform> T;T.Init(FTransform(FQuat::Identity,FVector(0,0,-90000),FVector(.0001)),Each[K]);C->AddInstances(T,false,true);C->SetVisibility(false);Sets[K]=C;return C;
 }
 void Throw(AGunFX* F,int32 K,const FVector& P,const FVector& Way,int32 N,float Speed,float Size,const FVector& Spread,const FQuat& Q){
  using namespace Night;Own(F);if(!Set(F,K))return;if(FFires::Level(F->GetWorld())<=0&&K<ChipMetal)N=(N+1)/2;if(Bits.IsEmpty())for(int32 k=0;k<ChipKinds;k++)for(int32 i=0;i<Each[k];i++)Bits.AddDefaulted_GetRef().Kind=k;
  int32 First=0;for(int32 k=0;k<K;k++)First+=Each[k];
  for(int32 i=0;i<FMath::Min(N,Each[K]);i++){auto& B=Bits[First+Turn[K]++%Each[K]];B.P=P+Q.RotateVector(FVector(Any(-1,1),Any(-1,1),Any(-1,1))*Spread);const FVector W=(Way+FMath::VRand()*.75f).GetSafeNormal();B.V=W*Speed*Any(.35f,1.25f)+FVector(0,0,Speed*Any(.05f,.35f));B.Spin=FMath::VRand()*Any(4,16);B.Q=FQuat(FMath::VRand(),Any(0,6));B.Age=0;B.Life=K==ChipLid?60:K==ChipDown?Any(5,9):Any(9,18);B.Size=K==ChipLid?1:Size/5*Any(.5f,1.45f);B.Bounces=0;B.Rest=false;}
 }
 void StepBits(AGunFX* F,float D){
  using namespace Night;if(Bits.IsEmpty())return;const FCollisionObjectQueryParams Fixed(ECC_WorldStatic);const auto W=F->GetWorld();int32 i=0;const FTransform Away(FQuat::Identity,FVector(0,0,-90000),FVector(.0001));
  for(int32 K=0;K<ChipKinds;K++){auto C=Sets[K].Get();bool Moved=false,Some=false;
   for(int32 n=0;n<Each[K];n++,i++){auto& B=Bits[i];if(B.Age>=B.Life)continue;B.Age+=D;const float Left=B.Life-B.Age;if(Left<=0){if(C)C->UpdateInstanceTransform(n,Away,true,false,true);Moved=true;continue;}Some=true;
    if(B.Rest&&Left>.6f)continue; // they shrink into the ground at the end, a few at a time
    if(!B.Rest){const bool Light=K==ChipDown,Lid=K==ChipLid;B.V.Z-=(Light?120:980)*D;if(Light){B.V*=FMath::Exp(-3.4*D);B.V+=FVector(FMath::PerlinNoise1D(B.Age*1.3f+n),FMath::PerlinNoise1D(B.Age*1.1f+n*3),0)*160*D;B.Spin=B.Spin.GetClampedToMaxSize(3);}else B.V*=FMath::Exp(-.25*D);
     const float R=float(B.Spin.Size());if(R>.01f)B.Q=(FQuat(B.Spin/R,R*D)*B.Q).GetNormalized();const FVector To=B.P+B.V*D;FHitResult H;
     if(W->LineTraceSingleByObjectType(H,B.P,To+B.V.GetSafeNormal()*(Lid?9:1),Fixed)&&!H.bStartPenetrating){const FVector N=H.ImpactNormal;const double In=B.V|N;B.P=H.ImpactPoint+N*(Lid?3.5:.35+B.Size*.4);B.V=(B.V-N*In*(Lid?1.42:1.3))*(Lid?.62:.5);B.Spin*=.6;
      if(Lid&&In<-110&&B.Bounces<5)F->At(F->Vary(TEXT("BlastLid"),2),B.P,FMath::Clamp(float(-In)/500,.25f,1.f),Any(.92f,1.1f),1);
      if(++B.Bounces>7||(N.Z>.6&&B.V.Size()<70)||(Light&&N.Z>.5)){B.Rest=true;const FVector Up=B.Q.GetAxisZ();B.Q=FQuat::FindBetweenNormals(Up,Up.Z<0&&!Lid?-N:N)*B.Q;}
     }else B.P=To;if(B.P.Z<-60000)B.Age=B.Life;}
    if(C){C->UpdateInstanceTransform(n,FTransform(B.Q,B.P,FVector(B.Size*FMath::Min(1.f,Left/.6f))),true,false,true);Moved=true;}}
   if(C){if(Moved)C->MarkRenderInstancesDirty();if(C->IsVisible()!=Some)C->SetVisibility(Some);}}
 }
 // ---- holes with depth in plaster, thin wood and upholstery (kinds 0, 1, 2). Hits close together make one larger hole. False: the usual mark does.
 static void Hide(FHole& H){H.Live=false;H.Host=nullptr;if(auto D=H.D.Get()){D->SetVisibility(false);if(auto A=D->GetOwner())if(D->GetAttachParent()!=A->GetRootComponent())D->AttachToComponent(A->GetRootComponent(),FAttachmentTransformRules::KeepWorldTransform);}}
 bool Bite(AGunFX* F,int32 Kind,const FVector& P,const FVector& N,FVector Grain,float R,USceneComponent* Host){
  Own(F);Load();if(!HolePaint)return false;
  for(auto& H:Holes)if(H.Live&&H.Kind==Kind&&H.Host.Get()==Host&&(H.N|N)>.95&&FMath::Abs((P-H.P)|N)<6){const double Gap=FVector::Dist(H.P,P);if(Gap>(H.R+R)*.8)continue;
    const float Was=H.R;H.R=FMath::Min(Kind?17.f:31.f,FMath::Sqrt(H.R*H.R+R*R)*1.05f);H.P=FMath::Lerp(H.P,P,double(R*R/(Was*Was+R*R)*.7f));H.Age=0;Put(H);return true;}
  const int32 Most=FFires::Level(F->GetWorld())<=0?36:HolesMost;int32 Pick=-1;for(int32 i=0;i<Holes.Num();i++){if(!Holes[i].D.IsValid()){Holes.RemoveAtSwap(i--);Pick=-1;continue;}if(!Holes[i].Live)Pick=i;}
  if(Pick<0&&Holes.Num()<Most){auto D=NewObject<UDecalComponent>(F);D->SetupAttachment(F->GetRootComponent());D->SetFadeScreenSize(.003f);D->SortOrder=2;D->RegisterComponent();D->SetDecalMaterial(UMaterialInstanceDynamic::Create(HolePaint,D));Pick=Holes.Num();Holes.AddDefaulted_GetRef().D=D;}
  if(Pick<0){float Old=-1;for(int32 i=0;i<Holes.Num();i++)if(const float V=Holes[i].Age/(4+Holes[i].R);V>Old){Old=V;Pick=i;}}if(Pick<0)return false;
  auto& H=Holes[Pick];Hide(H);auto D=H.D.Get();Grain=(Grain-N*(Grain|N)).GetSafeNormal();if(Grain.IsZero()){FVector U;N.FindBestAxisVectors(Grain,U);}
  H.P=P;H.N=N;H.Grain=Grain;H.R=R;H.Kind=Kind;H.Age=0;H.Live=true;H.Host=Host;H.Held=Host!=nullptr;H.Cell=Kind==0?FMath::RandRange(0,7):Kind==1?FMath::RandRange(8,11):FMath::RandRange(12,15);if(Host)D->AttachToComponent(Host,FAttachmentTransformRules::KeepWorldTransform);Put(H);D->SetVisibility(true);return true;
 }
 static void Put(FHole& H){
  auto D=H.D.Get();if(!D)return;const float Half=H.R*2.1f;D->DecalSize=FVector(7,Half,Half);const FMatrix Axes=FRotationMatrix::MakeFromXY(-H.N,H.Grain);D->SetWorldTransform(FTransform(Axes.ToQuat(),H.P));D->MarkRenderStateDirty();
  if(auto M=Cast<UMaterialInstanceDynamic>(D->GetDecalMaterial())){M->SetScalarParameterValue(TEXT("Cell"),H.Cell);M->SetScalarParameterValue(TEXT("Side"),Half*2);M->SetScalarParameterValue(TEXT("Deep"),H.Kind==0?FMath::Clamp(H.R*.7f,2.5f,6.5f):H.Kind==1?3.f:2.2f);M->SetVectorParameterValue(TEXT("AxisV"),FLinearColor(H.Grain));M->SetVectorParameterValue(TEXT("AxisU"),FLinearColor(FVector::CrossProduct(H.N,H.Grain)));M->SetVectorParameterValue(TEXT("AxisN"),FLinearColor(H.N));M->SetVectorParameterValue(TEXT("Mid"),FLinearColor(H.P));}
 }

 // ---- the ball
 FBall* Free(AGunFX* F){
  for(auto& B:All)if(!B.Live&&B.Card.IsValid())return &B;
  if(All.Num()>=Balls){FBall* Old=&All[0];for(auto& B:All)if(B.Age>Old->Age)Old=&B;return Old;}
  auto C=NewObject<UProceduralMeshComponent>(F);C->SetupAttachment(F->GetRootComponent());C->SetUsingAbsoluteLocation(true);C->SetUsingAbsoluteRotation(true);C->SetUsingAbsoluteScale(true);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->SetVisibleInRayTracing(false);C->bAffectDynamicIndirectLighting=false;C->SetReceivesDecals(false);C->SetTranslucentSortPriority(2);C->RegisterComponent();
  const FVector N(-1,0,0);C->CreateMeshSection(0,{FVector(0,-50,0),FVector(0,50,0),FVector(0,-50,100),FVector(0,50,100)},{0,1,2,2,1,3},{N,N,N,N},{FVector2D(0,1),FVector2D(1,1),FVector2D(0,0),FVector2D(1,0)},TArray<FColor>(),TArray<FProcMeshTangent>(),false);
  auto M=UMaterialInstanceDynamic::Create(Ink,C);C->SetMaterial(0,M);C->SetVisibility(false);auto& B=All.AddDefaulted_GetRef();B.Card=C;B.Paint=M;return &B;
 }
 static float Shine(float T){return T<.05f?T/.05f:T<.32f?1.f:FMath::Exp(-(T-.32f)*5.6f);} // how brightly it burns at each moment
 static void Soot(AGunFX* F,const FVector& P,float Out,float Up,float Size,float Grow,float Life,int32 A,int32 Grey){AGunFX::FMote M;const FVector W=FMath::VRand();M.P=P+W*FVector(Out,Out,Out*.5);M.V=FVector(W.X*40,W.Y*40,Up);M.Life=Life;M.Size=Size;M.Grow=Grow;M.Drag=.55f;M.Fall=-3;M.Turn=Any(0,360);M.Spin=Any(-7,7);M.Seed=Any(0,1);M.C=FColor(uint8(Grey+3),uint8(Grey+1),uint8(Grey),uint8(A));F->Emit(AGunFX::Smoke,M);}
 void Go(AGunFX* F,const FVector& Mid,uint8 Seed){
  using namespace Night;Own(F);const auto W=F->GetWorld();const FCollisionObjectQueryParams Fixed(ECC_WorldStatic);FHitResult H;const FVector Foot=Mid-FVector(0,0,46);const int32 Fine=FFires::Level(W);FRandomStream R(Seed*7919+13);
  const bool Low=W->LineTraceSingleByObjectType(H,Mid+FVector(0,0,45),Mid+FVector(0,0,560),Fixed);const float Roof=Low?float(H.ImpactPoint.Z-Foot.Z):0;const auto PC=W->GetFirstPlayerController();const FVector Eye=PC&&PC->PlayerCameraManager?PC->PlayerCameraManager->GetCameraLocation():Foot;const double Far=FVector::Dist(Eye,Mid);
  if(Load()){
   auto B=Free(F);B->P=Foot;B->Age=0;B->Puff=0;B->Seed=Any(0,100);B->Low=Low;B->Flip=R.FRand()<.5f;B->Live=true;TArray<int32,TInlineAllocator<6>> Fit;for(int32 i=0;i<Clips.Num();i++)if((Clips[i].Kind==1)==Low)Fit.Add(i);if(Fit.IsEmpty())Fit.Add(0);
   B->Clip=Fit[R.RandHelper(Fit.Num())];const auto& C=Clips[B->Clip];B->Size=Low?FMath::Clamp(Roof/FMath::Max(1.f,C.High),.7f,1.6f):R.FRandRange(.94f,1.08f);
   if(auto M=B->Paint.Get()){M->SetTextureParameterValue(TEXT("Sheet"),C.Sheet);M->SetScalarParameterValue(TEXT("Across"),C.Across);M->SetScalarParameterValue(TEXT("Rows"),FMath::DivideAndRoundUp(C.Count,C.Across));M->SetScalarParameterValue(TEXT("Most"),C.Most);M->SetScalarParameterValue(TEXT("Flip"),B->Flip?1:0);}
  }else{
   auto& B=All.AddDefaulted_GetRef();B.P=Foot;B.Live=true;B.Low=Low;B.Seed=Any(0,100);
   for(int32 i=0;i<26;i++){const float A=Any(0,2*PI),Q=Any(20,210);const FVector V(FMath::Cos(A),FMath::Sin(A),0);FireTongue(F,Foot+V*Q+FVector(0,0,Any(0,Low?60:150)),Any(140,Low?230:340),Any(.4f,.9f),V*160+FVector(0,0,Any(60,200)));}
   for(int32 i=0;i<14;i++)Soot(F,Mid,90,190,60,190,Any(1.6f,2.8f),190,16);
  }
  F->Flare(Mid+FVector(0,0,70),FLinearColor(1,.80f,.55f),120000,3200,.13f); // the first instant, white, over before one has understood it
  // Sparks: fast ones that streak, slow ones that fall burning.
  const int32 Many=Fine<=0?34:70;for(int32 i=0;i<Many;i++){AGunFX::FMote M;FVector V=FMath::VRand();V.Z=FMath::Abs(V.Z)*.9+.08;M.P=Mid+V*30;M.V=V*Any(500,2300);M.Life=Any(.3f,1.25f);M.Size=Any(.28f,.62f);M.Drag=1.5f;M.Fall=820;M.Streak=true;M.C=FColor(255,uint8(Any(130,200)),uint8(Any(40,96)),245);F->Emit(AGunFX::Spark,M);}
  for(int32 i=0;i<(Fine<=0?12:30);i++){FVector V=FMath::VRand();V.Z=FMath::Abs(V.Z);FireSpark(F,Mid+V*60,V*Any(140,620),Any(.9f,2.4f));}
  // The shock: dust driven along the ground, water out of the puddles.
  const bool Puddles=F->Wet&&!Low;const int32 Ring=Fine<=0?14:26;for(int32 i=0;i<Ring;i++){const float A=2*PI*(i+Any(0,.7f))/Ring;const FVector V(FMath::Cos(A),FMath::Sin(A),0);if(W->LineTraceSingleByObjectType(H,Mid,Mid+V*130,Fixed))continue;AGunFX::FMote M;M.P=Foot+V*70+FVector(0,0,14);M.V=V*Any(1100,1700)+FVector(0,0,Any(10,60));M.Life=Any(.9f,1.7f);M.Size=22;M.Grow=Any(80,150);M.Drag=3.3f;M.Fall=6;M.Turn=Any(0,360);M.Spin=Any(-20,20);M.Seed=Any(0,1);M.C=Puddles?FColor(142,152,162,72):FColor(112,102,90,96);F->Emit(AGunFX::Smoke,M);}
  if(Puddles)for(int32 i=0;i<44;i++){const float A=Any(0,2*PI);const FVector V(FMath::Cos(A),FMath::Sin(A),0);AGunFX::FMote M;M.P=Foot+V*Any(90,420)+FVector(0,0,3);M.V=V*Any(80,340)+FVector(0,0,Any(120,420));M.Life=Any(.4f,.8f);M.Size=Any(.4f,1.2f);M.Fall=980;M.C=FColor(130,146,160,150);F->Emit(AGunFX::Drop,M);}
  Throw(F,ChipLid,Mid+FVector(0,0,48),FVector(R.FRandRange(-.5f,.5f),R.FRandRange(-.5f,.5f),1.7f),1,Low?700:1250,1,FVector::ZeroVector,FQuat::Identity);Throw(F,ChipMetal,Mid,FVector(0,0,.7),Fine<=0?6:12,900,7,FVector(12),FQuat::Identity);
  F->Burn(Mid,215,7);if(Puddles&&Steams.Num()<8)Steams.Add({Foot,13,1.4f});
  for(int32 i=0;i<7;i++){const float A=Any(0,2*PI);const FVector P=Mid+FVector(FMath::Cos(A),FMath::Sin(A),0)*Any(60,260);if(!W->LineTraceSingleByObjectType(H,Mid,P,Fixed)&&W->LineTraceSingleByObjectType(H,P,P-FVector(0,0,120),Fixed)&&H.ImpactNormal.Z>.6)FireTongue(F,H.ImpactPoint,Any(18,58),Any(1.2f,3.8f),FVector::ZeroVector,FlameLow);} // splashes that burn on
  // What one hears: the blow itself close by, only its rumble from afar, a little later; then what rains down again.
  const float Late=float(Far/34000),K=FMath::Clamp(float((Far-1400)/2600),0.f,1.f);const FString Near=F->Vary(Low?TEXT("BlastIn"):TEXT("BlastNear"),Low?2:3);
  if(K<1)Later.Add({Near,Mid,Late,.95f*(1-.7f*K),Any(.95f,1.05f)});if(K>0||!Low)Later.Add({F->Vary(TEXT("BlastFar"),3),Mid,Late+.02f,.25f+1.45f*K,Any(.94f,1.05f)});Later.Add({F->Vary(TEXT("BlastRain"),2),Mid,Late+.55f,.8f,Any(.94f,1.06f)});
 }
 void Step(AGunFX* F,float D,const FVector& Eye){
  Own(F);const auto W=F->GetWorld();const int32 Fine=FFires::Level(W);float Best=0;FVector Where=FVector::ZeroVector;
  for(int32 i=Later.Num()-1;i>=0;i--)if((Later[i].In-=D)<=0){const FSaid S=Later[i];Later.RemoveAtSwap(i);F->At(S.Name,S.P,S.Volume,S.Pitch,2);}
  for(auto& B:All){
   if(!B.Live)continue;B.Age+=D;const float T=B.Age,Top=B.Low?170.f:240.f;
   // Fire lights what is around it, unsteadily and sinking from yellow to red. Hardly the fog: that is drawn over the smoke and would glow in the middle of it.
   const float S=Shine(T)*(1+.22f*FMath::PerlinNoise1D(T*17+B.Seed));if(S>.012f){const FVector P=B.P+FVector(0,0,60+FMath::Min(T*1.6f,1.f)*Top);const FLinearColor C(1,.30f+.26f*S,.05f+.14f*S*S);const float Watts=52000*S*B.Size;if(Watts>Best&&Fine>=1){Best=Watts;Where=P;}F->Glimmer(P,C,Fine>=1?Watts*.35f:Watts,2300,.06f);}
   // The smoke that stays when the pictures end.
   if(T>.35f&&T<2.3f&&(B.Puff-=D)<=0){B.Puff=Fine<=0?.22f:.11f;const float K=FMath::Min(1.f,(T-.35f)/1.3f);if(B.Low)Soot(F,B.P+FVector(Any(-260,260),Any(-260,260),200),70,10,60,Any(120,190),Any(6.f,11.f),int32(Any(95,150)),16);else Soot(F,B.P+FVector(0,0,150+430*K),90+70*K,Any(60,120),70,Any(150,250),Any(9.f,16.f),int32(Any(120,185)),13);}
   auto C=B.Card.Get();auto M=B.Paint.Get();if(!C||!M||!Clips.IsValidIndex(B.Clip)){if(T>2.5f)B.Live=false;continue;}
   const auto& Q=Clips[B.Clip];const float End=Q.At[Q.Count-1],Slow=T<1.2f?T:1.2f+(T-1.2f)*.72f;if(Slow>=End){B.Live=false;C->SetVisibility(false);continue;}
   int32 k=0;while(k+2<Q.Count&&Q.At[k+1]<=Slow)k++;const float Frame=k+FMath::Clamp((Slow-Q.At[k])/FMath::Max(.001f,Q.At[k+1]-Q.At[k]),0.f,1.f);
   const FVector To=B.P+FVector(0,0,Q.High*B.Size*.35)-Eye;const double Far=FMath::Max(1.,To.Size());const FVector Way=To/Far,Flat=FVector(Way.X,Way.Y,0).GetSafeNormal(UE_SMALL_NUMBER,FVector::ForwardVector);
   const FVector Up=FMath::Lerp(FVector::UpVector,(FVector::UpVector-Way*Way.Z).GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector),B.Low?.25:.6).GetSafeNormal();
   C->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZX(Up,Flat).ToQuat(),B.P-FVector(0,0,4),FVector(1,Q.Wide*B.Size/100,Q.High*B.Size/100)));
   M->SetScalarParameterValue(TEXT("Frame"),Frame);M->SetScalarParameterValue(TEXT("Fade"),FMath::Clamp((End-Slow)/.75f,0.f,1.f)*FMath::Clamp(float((Far-60)/160),0.f,1.f));if(!C->IsVisible())C->SetVisibility(true);
  }
  All.RemoveAll([](const FBall& B){return !B.Live&&!B.Card.IsValid();});
  if(Best>0&&!Sun.IsValid()){auto L=NewObject<UPointLightComponent>(F);L->SetupAttachment(F->GetRootComponent());L->SetUsingAbsoluteLocation(true);L->SetCastShadows(true);L->SetSourceRadius(60);L->SetVolumetricScatteringIntensity(.06f);L->SetAttenuationRadius(2600);L->SetLightColor(FLinearColor(1,.50f,.17f));L->SetIntensity(0);L->RegisterComponent();Sun=L;}
  if(auto L=Sun.Get()){if(Best>0){L->SetWorldLocation(Where);L->SetIntensity(Best);if(!L->IsVisible())L->SetVisibility(true);}else if(L->IsVisible())L->SetVisibility(false);}
  for(int32 i=Steams.Num()-1;i>=0;i--){auto& S=Steams[i];if((S.Left-=D)<=0){Steams.RemoveAtSwap(i);continue;}if((S.Next-=D)>0||FVector::DistSquared(S.P,Eye)>FMath::Square(4000.))continue;S.Next=Fine<=0?.3f:.15f;
   const float A=Any(0,2*PI),Out=Any(20,190);AGunFX::FMote M;M.P=S.P+FVector(FMath::Cos(A)*Out,FMath::Sin(A)*Out,6);M.V=FVector(Any(-8,8),Any(-8,8),Any(30,62));M.Life=Any(1.6f,3.f);M.Size=Any(8,16);M.Grow=Any(30,52);M.Drag=.5f;M.Turn=Any(0,360);M.Spin=Any(-12,12);M.Seed=Any(0,1);M.C=FColor(128,136,144,uint8(52*FMath::Min(1.f,S.Left/7)));F->Emit(AGunFX::Smoke,M);}
  // water from a pipe
  for(int32 i=Drips.Num()-1;i>=0;i--){auto& P=Drips[i];P.Left-=D;if(P.Left<=0){Drips.RemoveAtSwap(i);continue;}if(FVector::DistSquared(P.P,Eye)>FMath::Square(3000.)||(P.Next-=D)>0)continue;P.Next=.016f;const float K=FMath::Min(1.f,P.Left/4);
   for(int32 k=0;k<3;k++){AGunFX::FMote M;M.P=P.P+P.N*2;M.V=(P.N+FMath::VRand()*.10f)*Any(190,290)*K;M.Life=Any(.45f,.85f);M.Size=Any(.35f,.8f);M.Fall=980;M.C=FColor(150,166,176,130);F->Emit(AGunFX::Drop,M);}
   if(FMath::FRand()<.12f){AGunFX::FMote M;M.P=P.P+P.N*12;M.V=P.N*Any(60,120);M.Life=Any(.4f,.8f);M.Size=4;M.Grow=Any(14,26);M.Drag=2;M.Fall=60;M.Turn=Any(0,360);M.Seed=Any(0,1);M.C=FColor(170,182,190,40);F->Emit(AGunFX::Smoke,M);}}
  for(auto& H:Holes)if(H.Live){H.Age+=D;if(!H.D.IsValid()||(H.Held&&!H.Host.IsValid()))Hide(H);}
  StepBits(F,D);
 }
};
static FBlasts& Blasts(){static FBlasts B;return B;}
void AGunFX::Explode(const FVector& Mid,uint8 Seed){Blasts().Go(this,Mid,Seed);}
void AGunFX::Chips(int32 Kind,const FVector& P,const FVector& Way,int32 Count,float Speed,float Size,const FVector& Spread,const FQuat& Q){Blasts().Throw(this,Kind,P,Way,Count,Speed,Size,Spread,Q);}
void AGunFX::Crack(USceneComponent* Host,const FVector& P,const FVector& N,float Size){auto& S=Scars();S.Own(this);S.Place(this,MGlass,P,N,Size,4,FVector::ZeroVector,0,Host);}
void AGunFX::Tear(USceneComponent* Host,const FVector& P,const FVector& N,int32 Hits){
 auto& S=Scars();S.Own(this);if(!Blasts().Bite(this,2,P,N,FMath::VRand(),Any(2.6f,3.8f),Host))S.Place(this,MDirt,P,N,6,6,FVector::ZeroVector,.3f,Host);
 for(int32 i=0;i<3;i++){FMote M;M.P=P+N*4;M.V=N*Any(20,80)+FMath::VRand()*15;M.Life=Any(.8f,1.8f);M.Size=Any(4,7);M.Grow=Any(20,38);M.Drag=2.6f;M.Turn=Any(0,360);M.Seed=Any(0,1);M.C=FColor(150,144,134,uint8(Any(40,70)));Emit(Smoke,M);}
}
void AGunFX::Leak(const FVector& P,const FVector& N,float Seconds){auto& B=Blasts();B.Own(this);if(B.Drips.Num()>7)B.Drips.RemoveAt(0);B.Drips.Add({P,N,Seconds,0});}
// Plaster that is blown out of a wall: a cone of dust that then hangs, crumbs, and pieces with paint on one side.
void AGunFX::Plaster(const FVector& P,const FVector& N,float Amount,bool Quiet){
 const int32 Puffs=FMath::RoundToInt((Quiet?3:6)*Amount);for(int32 i=0;i<Puffs;i++){FMote M;M.P=P+N*Any(2,9);M.V=(N+FMath::VRand()*.38f)*Any(60,330);M.Life=Any(.7f,2.6f);M.Size=Any(4,8);M.Grow=Any(24,56);M.Drag=3.4f;M.Fall=7;M.Turn=Any(0,360);M.Spin=Any(-16,16);M.Seed=Any(0,1);M.C=FColor(176,168,154,uint8(Any(60,115)));Emit(Smoke,M);}
 for(int32 i=0;i<(Quiet?5:12);i++){FMote M;M.P=P+N*2;M.V=(N+FMath::VRand()*.7f)*Any(90,420);M.Life=Any(.4f,.9f);M.Size=Any(.3f,1.f);M.Fall=980;M.Drag=.6f;M.C=FColor(190,182,166,255);Emit(Drop,M);}
 Chips(Night::ChipPlaster,P+N*3,N,FMath::RoundToInt((Quiet?2:5)*Amount),230,2.6f,FVector(3),FQuat::Identity);if(!Quiet)At(TEXT("HitStone1"),P,.7f,1.15f,0);
}
void AGunFX::DrumBurns(int32 i,const FVector& Foot,const FVector& From,float Since,float D){
 using namespace Night;const FVector Out=FVector(From.X-Foot.X,From.Y-Foot.Y,0).GetSafeNormal(UE_SMALL_NUMBER,FVector::ForwardVector);const float K=FMath::Min(1.f,Since/1.6f);Blasts().Own(this);auto& Next=Blasts().Spit.FindOrAdd(i);
 FireHold(this,this,5200+i*4,From+Out*4-FVector(0,0,6),34+44*K,.5f,FlameLick);FireHold(this,this,5201+i*4,Foot+FVector(0,0,86),12+58*K,.5f,FlameRow,46);if(K>.45f)FireHold(this,this,5202+i*4,Foot+Out*46,40*K,0,FlameLow,70);
 Glimmer(Foot+Out*45+FVector(0,0,80),FLinearColor(1,.42f,.11f),(1500+4200*K)*FFires::Flicker(Since,float(i)),760);
 if((Next-=D)>0)return;Next=.055f;FireTongue(this,From+Out*10,Any(26,44)*(.7f+.6f*K),Any(.18f,.32f),Out*Any(240,420)+FVector(0,0,-30),FlameTongue);if(FMath::FRand()<.5f)FireSpark(this,From+Out*8,Out*Any(120,420)+FVector(0,0,Any(20,160)),Any(.3f,.9f));if(FMath::FRand()<.45f)FFires::Reek(this,Foot+FVector(0,0,110),Any(16,26),130*K);
}
void AGunFX::DrumLeft(int32 i,const FVector& Foot,bool Gone){
 auto& B=Blasts();B.Own(this);B.Load();auto& Kept=B.Wrecks.FindOrAdd(i);auto C=Kept.Get();if(!Gone||!B.Wreck){if(C)C->SetVisibility(false);return;}
 if(!C){C=NewObject<UStaticMeshComponent>(this);C->SetupAttachment(GetRootComponent());C->SetUsingAbsoluteLocation(true);C->SetUsingAbsoluteRotation(true);C->SetStaticMesh(B.Wreck);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCullDistance(7000);C->RegisterComponent();for(int32 k=0;k<C->GetNumMaterials();k++)if(auto M=C->CreateDynamicMaterialInstance(k)){M->SetScalarParameterValue(TEXT("Soot"),1);M->SetScalarParameterValue(TEXT("Rust"),1);M->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.34f,.27f,.24f));}Kept=C;}
 C->SetWorldLocationAndRotation(Foot,FRotator(0,i*137.f,0));C->SetVisibility(true);if(!B.All.ContainsByPredicate([&](const FBlasts::FBall& O){return O.Live&&FVector::DistSquared(O.P,Foot)<2500;}))Burn(Foot+FVector(0,0,40),200,5); // for whoever came later
}
static bool Pierce(AGunFX* F,int32 Tool,int32 Kind,const FVector& P,const FVector& N,const FVector& Way,const FVector& Grain,float Thick,USceneComponent* Host){
 if(Tool!=2&&Tool!=3&&Tool!=5)return false;const float R=Tool==5?Any(4.6f,6.6f):Tool==3?Any(2.6f,4.2f):Any(3.4f,5.f);
 if(Kind==MPlaster){
  if(!Blasts().Bite(F,0,P,N,FMath::Abs(N.Z)<.8?FVector::CrossProduct(FVector::UpVector,N):FVector::ZeroVector,R,Host))return false; // laths lie level in a wall
  const bool Many=Tool==3;if(N.Z<-.7){F->Chips(Night::ChipPlaster,P-FVector(0,0,3),FVector(0,0,-1),Many?1:4,60,4.2f,FVector(9,9,1),FQuat::Identity);F->Plaster(P,N,Many?.3f:.8f,true);} // out of a ceiling it simply falls
  else F->Plaster(P,N,Many?.45f:Tool==5?1.2f:.9f,true);return true;}
 if(Kind==MWood&&Thick<9&&!Host){if(!Blasts().Bite(F,1,P,N,Grain,R*.62f,Host))return false;F->Chips(Night::ChipWood,P+N*2,N-Way*.4,Tool==3?1:3,240,3.f,FVector(1.5),FQuat::Identity);F->Chips(Night::ChipWood,P-N*(Thick+2),Way,Tool==3?1:4,300,3.4f,FVector(1.5),FQuat::Identity);return true;}
 return false;
}
static void BlastWipe(){Blasts().Wipe();}
static void BlastWarm(AGunFX* F){auto& B=Blasts();B.Own(F);B.Load();for(int32 K=0;K<Night::ChipKinds;K++)B.Set(F,K);}
