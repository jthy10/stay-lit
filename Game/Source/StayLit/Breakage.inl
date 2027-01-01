// Red barrels, walls with real holes in them, and things that break. Included by Ward.cpp after Upgrades.inl.
//
// The server decides what barrels and thin walls do and sends it as a few bits (ABreakage), so everybody sees the same ones standing and
// looks through the same holes. Vases, lamps, pictures and the like are only for show: each machine works them out from the marks of a
// shot, as Knock.inl does. How it all looks is in BlastFX.inl. For map builders: BreakKit.inl.
//   A barrel: one bullet makes it leak and burn, two seconds later it goes. A second bullet, three pellets at once or the ray gun set it
//   off there and then, another blast close by after a moment. It hurts whoever has nothing solid in between. It is back two rounds later.
FBreakables& Night::Breakables(){static FBreakables B;return B;}
void FBreakables::Own(AField* S){if(Field.Get()==S&&Town==S->District)return;*this=FBreakables();Field=S;Town=S->District;if(S->HasAuthority()&&!S->Stage)if(auto B=ABreakage::Of(S)){B->Town=Town;B->Gone=B->Alight=0;B->Holes.Reset();B->ForceNetUpdate();}}
static bool Breaks(const AField* S){return Breakables().Field.Get()==S&&Breakables().Town==S->District;}
static constexpr float DrumFuse=2.1f;static constexpr int32 HolesMost=420,HolesEach=48;
int32 Night::BreakKind(const FString& Prop){
 static const TMap<FString,int32> Kinds={{TEXT("h_vase"),BreakChina},{TEXT("h_vase_tall"),BreakChina},{TEXT("bottles"),BreakChina},{TEXT("h_lamp_bed"),BreakLamp},{TEXT("h_floorlamp"),BreakLamp},{TEXT("h_sconce"),BreakLamp},{TEXT("h_worklight"),BreakLamp},{TEXT("h_mirror"),BreakMirror},{TEXT("h_mirror_tall"),BreakMirror},
  {TEXT("h_sofa"),BreakSoft},{TEXT("h_lounge"),BreakSoft},{TEXT("h_easychair"),BreakSoft},{TEXT("h_bed"),BreakSoft},{TEXT("h_bed_slept"),BreakSoft},{TEXT("armchair"),BreakSoft},{TEXT("sofa"),BreakSoft},{TEXT("h_phone"),0},{TEXT("h_towels"),2},{TEXT("h_umbrellas"),2}};
 if(Prop.StartsWith(TEXT("h_picture")))return BreakPicture;const auto K=Kinds.Find(Prop);return K?*K:-1;
}
// ---- what is hit
// Where a shot from A to B goes through a thin wall: across from its middle and up from its foot.
static bool Pierces(const AField* S,const FWeak& W,const FVector& A,const FVector& B,FVector2f& At){
 const FTransform T=W.At*S->GetRootComponent()->GetComponentTransform();const FVector P=T.InverseTransformPosition(A),Q=T.InverseTransformPosition(B);
 if((P.Y>0)==(Q.Y>0))return false;const FVector H=FMath::Lerp(P,Q,P.Y/(P.Y-Q.Y));if(FMath::Abs(H.X)>W.W*.5-3||H.Z<3||H.Z>W.H-3)return false;At=FVector2f(float(H.X),float(H.Z));return true;
}
static float Bore(uint8 Weapon){return Weapon==3?4.4f:Weapon==4?10.f:Weapon==5?4.2f:3.4f;}
static bool Onto(const FDrum& D,const FVector& P){const FVector L=FRotator(0,-D.Yaw,0).RotateVector(P-D.P);return FMath::Abs(L.X)<31&&FMath::Abs(L.Y)<31&&L.Z>-4&&L.Z<93;}
static void BreakShots(AField* S,ARunner* Who,uint8 Weapon,const FVector& From,const TArray<FShotMark>& Marks){
 if(!Breaks(S)||Weapon<2||Weapon>5)return;auto B=ABreakage::Of(S);if(!B)return;auto& All=Breakables();static const float Harm[]={0,0,34,14,100,31};
 for(int32 i=0;i<All.Drums.Num();i++){
  auto& D=All.Drums[i];if(B->Gone>>i&1)continue;float Sum=0;FVector At=FVector::ZeroVector;for(const auto& M:Marks)if(ESurface(M.Surface)==ESurface::Metal&&Onto(D,M.Point)){Sum+=Harm[Weapon];At=M.Point;}
  if(Sum>0)B->Hurt(i,Who,Sum,At);}
 for(int32 i=0;i<All.Walls.Num();i++){
  TArray<FVector2f,TInlineAllocator<12>> Had;for(const auto& M:Marks){FVector2f At;if(!Pierces(S,All.Walls[i],From,M.Point,At)||Had.ContainsByPredicate([&](const FVector2f& H){return FVector2f::DistSquared(H,At)<2;}))continue;Had.Add(At);B->Punch(i,At,Bore(Weapon));}}
}
// Another blast: barrels close to it go up one after the other, those farther away catch fire.
static void BreakBlast(AField* S,const FVector& At,float Radius,ARunner* Who){
 if(!Breaks(S))return;auto B=ABreakage::Of(S);if(!B)return;auto& All=Breakables();
 for(int32 i=0;i<All.Drums.Num();i++){
  auto& D=All.Drums[i];if(B->Gone>>i&1)continue;const FVector Mid=D.P+FVector(0,0,46);const double Gap=FVector::Dist(Mid,At);if(Gap>Radius)continue;
  FHitResult H;FCollisionQueryParams Skip;for(const auto& O:All.Drums)if(auto C=O.Hull.Get())Skip.AddIgnoredComponent(C);if(S->GetWorld()->LineTraceSingleByObjectType(H,At+FVector(0,0,20),Mid,FCollisionObjectQueryParams(ECC_WorldStatic),Skip))continue;
  if(!D.Who.IsValid())D.Who=Who;const bool Close=Gap<Radius*.7;const float Fuse=Close?.09f+float(Gap)/2600+FMath::FRandRange(0.f,.13f):FMath::FRandRange(1.1f,2.2f);
  if(!Close&&!(B->Alight>>i&1)){B->Alight|=1<<i;B->Lit(uint8(i),Mid+(At-Mid).GetSafeNormal2D()*28);}if(D.Fuse<0||D.Fuse>Fuse)D.Fuse=Fuse;}
 for(int32 i=0;i<All.Walls.Num();i++){const auto& W=All.Walls[i];const FVector L=(W.At*S->GetRootComponent()->GetComponentTransform()).InverseTransformPosition(At);const FVector2f P(FMath::Clamp(float(L.X),-W.W*.5f,W.W*.5f),FMath::Clamp(float(L.Z),0.f,W.H));if(FVector::Dist(L,FVector(P.X,0,P.Y))<Radius*.55)B->Punch(i,P,FMath::FRandRange(34.f,46.f));}
}
void Night::LiveBarrels(const UWorld* W,TArray<FVector>& Middles,float& Radius){Middles.Reset();Radius=DrumHurts;const auto& B=Breakables();const auto S=B.Field.Get();if(!S||S->GetWorld()!=W||!Breaks(S))return;const auto A=ABreakage::Of(S);if(!A)return;for(int32 i=0;i<B.Drums.Num();i++)if(const auto& D=B.Drums[i];!(A->Gone>>i&1))Middles.Add(D.P+FVector(0,0,46));}
// ---- the server's part
ABreakage::ABreakage(){PrimaryActorTick.bCanEverTick=true;bReplicates=true;bAlwaysRelevant=true;SetNetUpdateFrequency(12);SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));}
ABreakage* ABreakage::Of(const UObject* Any){
 auto W=Any?Any->GetWorld():nullptr;if(!W||W->bIsTearingDown)return nullptr;static TWeakObjectPtr<ABreakage> Kept;if(Kept.IsValid()&&Kept->GetWorld()==W&&!Kept->IsActorBeingDestroyed())return Kept.Get();
 for(TActorIterator<ABreakage> B(W);B;++B){Kept=*B;return *B;}if(W->GetNetMode()==NM_Client)return nullptr;auto B=W->SpawnActor<ABreakage>();Kept=B;return B;
}
void ABreakage::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const{Super::GetLifetimeReplicatedProps(OutLifetimeProps);DOREPLIFETIME(ABreakage,Town);DOREPLIFETIME(ABreakage,Gone);DOREPLIFETIME(ABreakage,Alight);DOREPLIFETIME(ABreakage,Holes);}
void ABreakage::Hurt(int32 i,ARunner* Who,float Harm,const FVector& At){
 auto& All=Breakables().Drums;if(!HasAuthority()||!All.IsValidIndex(i)||Gone>>i&1)return;auto& D=All[i];if(Who)D.Who=Who;
 if(Harm>=40||Alight>>i&1){D.Fuse=0;return;} // it goes in the next frame, so that a chain never runs through itself
 Alight|=1<<i;D.Fuse=DrumFuse;Lit(uint8(i),At);ForceNetUpdate();
}
void ABreakage::Punch(int32 Wall,FVector2f At,float R){
 auto& All=Breakables().Walls;if(!HasAuthority()||!All.IsValidIndex(Wall))return;const auto& W=All[Wall];
 const auto Pack=[&](FVector2f P,float Size){return uint32(Wall)|uint32(FMath::Clamp(FMath::RoundToInt((P.X/W.W+.5f)*511),0,511))<<5|uint32(FMath::Clamp(FMath::RoundToInt(P.Y/W.H*511),0,511))<<14|uint32(FMath::Clamp(FMath::RoundToInt(Size*4),1,511))<<23;};
 const auto Where=[&](uint32 V){return FVector2f((float(V>>5&511)/511-.5f)*W.W,float(V>>14&511)/511*W.H);};const auto Size=[](uint32 V){return float(V>>23)/4;};
 int32 Near=-1,Count=0;float Best=1e9f;for(int32 i=0;i<Holes.Num();i++)if(int32(Holes[i]&31)==Wall){Count++;const float G=FVector2f::Distance(Where(Holes[i]),At)-Size(Holes[i]);if(G<Best){Best=G;Near=i;}}
 // A shot through a hole that is there already takes a little off its rim; one close beside it breaks out what stood between.
 if(Near>=0&&(Best<R*.4f||Count>=HolesEach||Holes.Num()>=HolesMost)){const FVector2f P=Where(Holes[Near]);const float Old=Size(Holes[Near]);if(Best<-Old*.55f)return;const float New=FMath::Min(52.f,FMath::Sqrt(Old*Old+R*R)*1.04f);Holes[Near]=Pack(FMath::Lerp(P,At,R*R/(Old*Old+R*R)*.6f),New);}
 else if(Holes.Num()<HolesMost)Holes.Add(Pack(At,R*FMath::FRandRange(.85f,1.25f)));
 ForceNetUpdate();
}
void ABreakage::Blow(int32 i){
 auto& All=Breakables();auto S=All.Field.Get();if(!S||!All.Drums.IsValidIndex(i)||Gone>>i&1)return;auto& D=All.Drums[i];const FVector Foot=D.P,Mid=Foot+FVector(0,0,46);ARunner* Who=D.Who.Get();
 Gone|=1<<i;Alight&=~(1<<i);D.Fuse=-1;D.Who=nullptr;D.Back=Round+2;if(auto C=D.Hull.Get())C->SetCollisionEnabled(ECollisionEnabled::NoCollision);D.Gone=Hosting()||!FApp::CanEverRender();Booms++;
 ForceNetUpdate();Boom(uint8(i),Mid,uint8(FMath::RandRange(0,255)));if(S->Phase>=3)return;
 const auto W=S->GetWorld();const auto Open=[&](const FVector& Q){FHitResult H;FCollisionQueryParams Skip;for(const auto& O:All.Drums)if(auto C=O.Hull.Get())Skip.AddIgnoredComponent(C);for(double Up:{40.,-25.})if(!W->LineTraceSingleByObjectType(H,Mid+FVector(0,0,20),Q+FVector(0,0,Up),FCollisionObjectQueryParams(ECC_WorldStatic),Skip))return true;return false;};
 TArray<ARunner*> Crew;for(TActorIterator<ARunner> R(W);R;++R)Crew.Add(*R);
 for(auto R:Crew){
  if(!IsValid(R)||!R->GetController()||R->Life<=0)continue;const double Gap=FVector::Dist(R->GetActorLocation(),Mid);if(Gap>DrumHurts*1.35||!Open(R->GetActorLocation()))continue;
  const float Near=1-FMath::Clamp(float((Gap-90)/(DrumHurts-90)),0.f,1.f);const FVector Way=((R->GetActorLocation()-Mid).GetSafeNormal2D()+FVector(0,0,.42)).GetSafeNormal();R->LaunchCharacter(Way*(170+430*Near),false,false);
  if(Gap>DrumHurts||R->Immunity>0)continue;float Harm=(16+66*FMath::Pow(Near,1.25f))*HarmScale(S);if(!Cast<APlayerController>(R->GetController()))Harm=FMath::Min(Harm,30.f);else if(Who&&R!=Who&&!S->FriendlyFire)Harm*=.4f; // nobody is to be killed by a stranger's barrel
  R->Hurt(FMath::Max(1,FMath::RoundToInt(Harm)),Mid);}
 const int32 Before=Who?Who->Eliminations:0;TArray<AHollow*> Burning;for(TActorIterator<AHollow> Z(W);Z;++Z)if(Z->Health>0&&FVector::Dist(Z->GetActorLocation(),Mid)<DrumHurts*.85&&Open(Z->GetActorLocation()))Burning.Add(*Z);
 S->Blast(Mid,DrumKills,0,FMath::RoundToInt(250*HarmScale(S)*Toughness(S->Wave,S->Transit,false)),Who); // the barrels around it follow, by way of BreakBlast
 for(auto Z:Burning)if(IsValid(Z)&&Z->Health>0){Z->Killer()=Who;Ignite(S,Z,Who);}
 if(Who)Fell+=Who->Eliminations-Before;S->Noise(Mid,6500);
 // What was in it burns on the ground for a while.
 FHitResult H;if(S->Acids.Num()<AcidMost&&W->LineTraceSingleByObjectType(H,Foot+FVector(0,0,30),Foot-FVector(0,0,60),FCollisionObjectQueryParams(ECC_WorldStatic))&&H.ImpactNormal.Z>.7){AField::FAcid A;A.P=H.ImpactPoint;A.Left=6.5f;A.Radius=115;A.Harm=FMath::Max(1,FMath::RoundToInt(4*HarmScale(S)));S->Acids.Add(A);S->Effect(FxFire,A.P,A.P+FVector(0,0,A.Left),A.Radius);}
}
static bool Crowded(AField* S,const FVector& P){for(TActorIterator<ACharacter> C(S->GetWorld());C;++C)if(FVector::DistSquared(C->GetActorLocation(),P)<FMath::Square(260.))return true;return false;}
void ABreakage::Restock(){Gone=Alight=0;Holes.Reset();for(auto& D:Breakables().Drums){D.Fuse=-1;D.Back=-1;D.Who=nullptr;if(auto C=D.Hull.Get())C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);if(Hosting()||!FApp::CanEverRender())D.Gone=false;}ForceNetUpdate();}
// Why a barrel that went up is not put back yet, or null when it may be. Nobody is to see it appear or find it under their feet; but a place that
// somebody always looks at must not stay empty for good, so with their back turned, far off, or two rounds later still, seeing it no longer counts.
static const TCHAR* StillGone(AField* S,const FDrum& Q,int32 Round){
 if(Q.Back<0)return TEXT("it was never written down");if(Round<Q.Back)return TEXT("its round has not come");if(S->Phase!=0)return TEXT("a fight is on");if(Crowded(S,Q.P))return TEXT("somebody stands there");
 if(S->Unseen(Q.P,300))return nullptr;const bool Late=Round>=Q.Back+2;
 for(TActorIterator<ARunner> R(S->GetWorld());R;++R){if(!Cast<APlayerController>(R->GetController()))continue;const FVector To=Q.P-R->GetActorLocation();const double Gap=To.Size();if(Gap<600)return TEXT("somebody is within six metres");
  if(!Late&&Gap<4500&&(R->GetControlRotation().Vector()|To/Gap)>.25)return TEXT("somebody looks that way");}
 return nullptr;
}
void ABreakage::Server(float D){
 auto& All=Breakables();auto S=All.Field.Get();if(!S||!Breaks(S))return;Town=S->District;if(S->Wave<LastWave&&!S->InStory())Restock();LastWave=S->Wave; // a new night: everything stands again
 // Rounds are counted here: in the campaign Wave only says how hard a fight is, and goes up and down.
 const bool Fight=S->Phase==1;if(Fight&&!Fought)Round++;Fought=Fight;
 for(int32 i=0;i<All.Drums.Num();i++){
  auto& Q=All.Drums[i];
  if(Gone>>i&1){if(Round>=Q.Back&&S->Phase==0&&!StillGone(S,Q,Round)){Gone&=~(1<<i);Q.Back=-1;if(auto C=Q.Hull.Get())C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);if(Hosting()||!FApp::CanEverRender())Q.Gone=false;ForceNetUpdate();}continue;}
  if(Q.Fuse>=0&&(Q.Fuse-=D)<=0)Blow(i);
  else if(Q.Fuse<0&&S->District==5&&S->Acids.Num())for(const auto& A:S->Acids)if(FVector::Dist2D(A.P,Q.P)<A.Radius+30&&FMath::Abs(A.P.Z-Q.P.Z)<80){Alight|=1<<i;Q.Fuse=3.2f;Lit(uint8(i),Q.P+FVector(0,0,30)+(A.P-Q.P).GetSafeNormal2D()*28);break;}} // the Foreman's fire
}
// ---- everybody's part
void ABreakage::Lit_Implementation(uint8 i,FVector_NetQuantize At){auto F=AGunFX::Get(this);auto& All=Breakables().Drums;if(!F||!All.IsValidIndex(i))return;auto& D=All[i];D.Leak=At;F->At(F->Vary(TEXT("HitMetal"),2),At,1.1f,.62f,1);F->At(Night::BossSound(TEXT("FirePuff"),3,TEXT("RayBurn")),At,1.1f,1.1f,1);}
void ABreakage::Boom_Implementation(uint8 i,FVector_NetQuantize At,uint8 Seed_){
 {FKick K;K.P=At;Kicks.Add(K);}if(Hosting())return;auto& All=Breakables();auto S=All.Field.Get();auto F=AGunFX::Get(this);if(!S||!F)return;const auto W=GetWorld();
 F->Explode(At,Seed_);
 if(All.Drums.IsValidIndex(i)){auto& D=All.Drums[i];D.Leak=FVector::ZeroVector;D.Burn=0;}
 // Whatever stands around is thrown about or breaks.
 for(int32 k=S->Loose.Num()-1;k>=0;k--){auto& L=S->Loose[k];const double Gap=FVector::Dist(L.P,At);if(Gap>460)continue;FHitResult H;if(W->LineTraceSingleByObjectType(H,FVector(At)+FVector(0,0,20),L.P,FCollisionObjectQueryParams(ECC_WorldStatic))&&FVector::Dist(H.ImpactPoint,L.P)>L.Size.Size()*.6)continue;
  const FVector Way=(L.P-FVector(At)).GetSafeNormal();if(L.Kind>=BreakChina&&L.Kind!=4)BreakThing(S,L,Way,L.P-Way*L.Size.GetMin()*.5,99);else if(L.Kind<BreakChina)S->Shove(L,(Way+FVector(0,0,.3)).GetSafeNormal(),L.P-FVector(0,0,L.Size.Z*.3),float(FMath::Lerp(620.,190.,Gap/460)));}
 for(auto& D:S->Swings)if(auto Door=D.Door.Get()){const double Gap=FVector::Dist(Door->GetComponentLocation(),At);if(Gap<600){D.Speed+=FMath::FRandRange(6.f,11.f)*float(1-Gap/650);D.Live=true;}}
 // The one who looks on: the ground jumps, longer and harder the nearer it is, and ears ring close by.
 auto PC=W->GetFirstPlayerController();auto P=PC?Cast<ARunner>(PC->GetPawn()):nullptr;if(!P)return;const double Gap=FVector::Dist(P->GetActorLocation(),At);FHitResult H;const bool Shut=W->LineTraceSingleByObjectType(H,FVector(At)+FVector(0,0,30),P->GetActorLocation()+FVector(0,0,60),FCollisionObjectQueryParams(ECC_WorldStatic));
 Rock=FMath::Max(Rock,FMath::Clamp(float(1.15-Gap/3600),0.f,1.f)*(Shut?.7f:1.f));if(Lit::Calm())Rock*=.25f;
 if(Gap<620&&!Shut&&P->Life>0){auto& T=Dread();if(T.Blow<=0){T.Blow=7;F->Cue(TEXT("EarRing"),.75f*float(1-Gap/900));}T.Deaf=FMath::Max(T.Deaf,float(1.35-Gap/900));}
 if(GetNetMode()==NM_Client&&P->Life>0&&!Shut&&Gap<DrumHurts*1.35){const float Near=1-FMath::Clamp(float((Gap-90)/(DrumHurts-90)),0.f,1.f);P->LaunchCharacter(((P->GetActorLocation()-FVector(At)).GetSafeNormal2D()+FVector(0,0,.42)).GetSafeNormal()*(170+430*Near),false,false);}
}
// Those a blast has killed do not fold up where they stood.
void ABreakage::Throw(float D){
 for(int32 k=Kicks.Num()-1;k>=0;k--){auto& K=Kicks[k];if((K.Age+=D)>.5f){Kicks.RemoveAtSwap(k);continue;}
  for(TActorIterator<AHollow> Z(GetWorld());Z;++Z){if(Z->Down<=0||Z->Down>.4f||K.Done.Contains(*Z)||!Z->Mesh->IsSimulatingPhysics())continue;const FVector To=Z->Mesh->Bounds.Origin-K.P;const double Gap=To.Size();if(Gap>DrumKills+60)continue;K.Done.Add(*Z);
   const FVector Way=(To.GetSafeNormal2D()+FVector(0,0,FMath::FRandRange(.45,.85))).GetSafeNormal();Z->Mesh->SetAllPhysicsLinearVelocity(Way*FMath::Lerp(980.,300.,FMath::Clamp(Gap/DrumKills,0.,1.))*(Z->Heavy()?.55:1),true);Z->Mesh->SetAllPhysicsAngularVelocityInDegrees(FMath::VRand()*FMath::FRandRange(120.f,420.f),true);}}
}
static void DrawWeak(AField* S,FWeak& W);
void ABreakage::Show(float D){
 auto& All=Breakables();auto S=All.Field.Get();if(!S||Town!=All.Town||S->District!=All.Town)return;auto F=AGunFX::Get(this);if(!F)return;
 if(Rock>0){Rock=FMath::Max(0.f,Rock-D*1.15f);if(auto PC=GetWorld()->GetFirstPlayerController())if(auto P=Cast<ARunner>(PC->GetPawn()))P->Trauma=FMath::Max(P->Trauma,FMath::Min(1.f,Rock));}
 for(int32 i=0;i<All.Drums.Num();i++){
  auto& Q=All.Drums[i];const bool Off=Gone>>i&1;
  if(!Q.Dressed){Q.Dressed=true;if(auto C=Q.Look.Get()){FHitResult H;const FVector Top=Q.P+FVector(0,0,104);const bool Out=Top.Z>-120&&!GetWorld()->LineTraceSingleByObjectType(H,Top,Top+FVector(0,0,1500),FCollisionObjectQueryParams(ECC_WorldStatic));
    for(int32 k=0;k<C->GetNumMaterials();k++)if(auto M=C->CreateDynamicMaterialInstance(k)){M->SetScalarParameterValue(TEXT("Snow"),Out?All.Snow:0);M->SetScalarParameterValue(TEXT("Soot"),All.Soot*.5f);M->SetScalarParameterValue(TEXT("Wet"),Out?All.Wet:0);}}}
  if(Off!=Q.Gone){Q.Gone=Off;Q.Burn=0;if(auto C=Q.Look.Get())C->SetVisibility(!Off);if(GetNetMode()==NM_Client)if(auto C=Q.Hull.Get())C->SetCollisionEnabled(Off?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryAndPhysics);F->DrumLeft(i,Q.P,Off);UE_LOG(LogTemp,Display,TEXT("BREAK barrel %d %s"),i,Off?TEXT("gone"):TEXT("back"));}
  if(Off||!(Alight>>i&1)){Q.Burn=0;continue;}Q.Burn+=D;F->DrumBurns(i,Q.P,Q.Leak.IsZero()?Q.P+FVector(0,28,50):Q.Leak,Q.Burn,D);}
 // ---- walls: the holes are sent as a list, each machine cuts them for itself
 uint32 Sum=GetTypeHash(Holes.Num());for(uint32 V:Holes)Sum=HashCombineFast(Sum,V);
 if(Sum!=Seen){Seen=Sum;for(auto& W:All.Walls){TArray<FPunch> New;const int32 Me=int32(&W-All.Walls.GetData());for(uint32 V:Holes)if(int32(V&31)==Me)New.Add({FVector2f((float(V>>5&511)/511-.5f)*W.W,float(V>>14&511)/511*W.H),float(V>>23)/4});
   if(New.Num()!=W.Holes.Num()||FMemory::Memcmp(New.GetData(),W.Holes.GetData(),New.Num()*sizeof(FPunch))){W.Holes=MoveTemp(New);W.Stale=true;}}UE_LOG(LogTemp,Display,TEXT("BREAK holes %d sum %08x"),Holes.Num(),Sum);}
 for(auto& W:All.Walls){W.Wait-=D;if(W.Stale&&W.Wait<=0){W.Stale=false;W.Wait=.09f;DrawWeak(S,W);}}
}
void ABreakage::Tick(float D){
 Super::Tick(D);D=FMath::Min(D,.1f);if(HasAuthority())Server(D);Throw(D);if(!Hosting()&&FApp::CanEverRender())Show(D);
 BreakTest(D);
}
// ---- a wall one can shoot through
// Two skins of plaster on laths with studs between them. Whole parts are one large face; around the holes the edge is followed on a fine
// grid, with the thickness of the plaster showing, and splintered laths reaching into the gap.
static void DrawWeak(AField* S,FWeak& W){
 for(auto& M:W.Mesh)if(auto C=M.Get())C->DestroyComponent();W.Mesh.Reset();FMapBuilder B;B.Field=S;B.Root=S->GetRootComponent();B.F=W.At;TMap<int32,FBatch> Sets;B.Into=&Sets;
 constexpr float Cell=20,Fine=1.25f;constexpr int32 N=16;const float X0=-W.W*.5f,X1=W.W*.5f;const FColor Core(206,196,176);
 for(int32 Side=0;Side<2;Side++){
  const float Y0=Side?6.f:-6.f,Y1=Side?4.4f:-4.4f;const int M=Side?W.Back:W.Front;const FColor T=Side?W.TB:W.TF;
  // How far a point is from the nearest edge: above zero there is plaster. Each hole breaks out wider on one of the two sides.
  const auto At=[&](float X,float Z){float V=1e9f;for(int32 i=0;i<W.Holes.Num();i++){const auto& H=W.Holes[i];const float R=H.R*((i*7+Side)%2?1.75f:1.2f);const FVector2f D=FVector2f(X,Z)-H.At;if(FMath::Abs(D.X)>R*2+Cell*2||FMath::Abs(D.Y)>R*2+Cell*2)continue;
    const float Rough=.36f*FMath::PerlinNoise2D(FVector2D(X*.11+i*3.7+Side*9,Z*.11))+.20f*FMath::PerlinNoise2D(FVector2D(X*.31+i,Z*.31+Side*5));V=FMath::Min(V,D.Size()-R*(1+Rough*FMath::Min(1.6f,.8f+4/H.R)));}return V;};
  const auto Face=[&](FVector A,FVector C,FVector D,FVector E){if(Side)B.Quad(M,A,E,D,C,T);else B.Quad(M,A,C,D,E,T);};
  const int32 NX=FMath::CeilToInt(W.W/Cell),NZ=FMath::CeilToInt(W.H/Cell);
  for(int32 z=0;z<NZ;z++){float From=X0;const float A0=z*Cell,A1=FMath::Min(W.H,A0+Cell);
   for(int32 x=0;x<=NX;x++){
    const float C0=X0+x*Cell,C1=FMath::Min(X1,C0+Cell);bool Cut=x==NX;if(!Cut)for(const auto& H:W.Holes){const FVector2f Q(FMath::Clamp(H.At.X,C0,C1),FMath::Clamp(H.At.Y,A0,A1));if(FVector2f::Distance(Q,H.At)<H.R*2.6f+2){Cut=true;break;}}if(!Cut)continue;
    const float Till=FMath::Min(C0,X1);if(Till>From+.01f)Face(FVector(From,Y0,A0),FVector(Till,Y0,A0),FVector(Till,Y0,A1),FVector(From,Y0,A1));From=C1;if(x==NX)break;
    float V[N+1][N+1];for(int32 j=0;j<=N;j++)for(int32 i=0;i<=N;i++)V[j][i]=At(FMath::Lerp(C0,C1,float(i)/N),FMath::Lerp(A0,A1,float(j)/N));
    for(int32 j=0;j<N;j++)for(int32 i=0;i<N;i++){
     const FVector2f P[4]={{FMath::Lerp(C0,C1,float(i)/N),FMath::Lerp(A0,A1,float(j)/N)},{FMath::Lerp(C0,C1,float(i+1)/N),FMath::Lerp(A0,A1,float(j)/N)},{FMath::Lerp(C0,C1,float(i+1)/N),FMath::Lerp(A0,A1,float(j+1)/N)},{FMath::Lerp(C0,C1,float(i)/N),FMath::Lerp(A0,A1,float(j+1)/N)}};const float Q[4]={V[j][i],V[j][i+1],V[j+1][i+1],V[j+1][i]};
     if(Q[0]>0&&Q[1]>0&&Q[2]>0&&Q[3]>0){int32 k=i;while(k+1<N&&V[j][k+2]>0&&V[j+1][k+2]>0)k++;const float R=FMath::Lerp(C0,C1,float(k+1)/N);Face(FVector(P[0].X,Y0,P[0].Y),FVector(R,Y0,P[1].Y),FVector(R,Y0,P[2].Y),FVector(P[3].X,Y0,P[3].Y));i=k;continue;}
     if(Q[0]<=0&&Q[1]<=0&&Q[2]<=0&&Q[3]<=0)continue;
     TArray<FVector2f,TInlineAllocator<6>> O;TArray<bool,TInlineAllocator<6>> Edge;for(int32 k=0;k<4;k++){const int32 n=(k+1)%4;if(Q[k]>0){O.Add(P[k]);Edge.Add(false);}if((Q[k]>0)!=(Q[n]>0)){O.Add(FMath::Lerp(P[k],P[n],Q[k]/(Q[k]-Q[n])));Edge.Add(true);}}
     for(int32 k=1;k+1<O.Num();k++)Face(FVector(O[0].X,Y0,O[0].Y),FVector(O[k].X,Y0,O[k].Y),FVector(O[k+1].X,Y0,O[k+1].Y),FVector(O[k+1].X,Y0,O[k+1].Y));
     for(int32 k=0;k<O.Num();k++){const int32 n=(k+1)%O.Num();if(!Edge[k]||!Edge[n])continue;const FVector a(O[k].X,Y0,O[k].Y),b(O[n].X,Y0,O[n].Y),c(O[n].X,Y1,O[n].Y),d(O[k].X,Y1,O[k].Y);if(Side)B.Quad(TPlaster,a,b,c,d,Core,60);else B.Quad(TPlaster,a,d,c,b,Core,60);}}}}
  // Laths: 34 mm of wood, 9 mm of air. Drawn where they can be seen, and broken off a little inside the hole in the plaster.
  if(W.Holes.IsEmpty())continue;const float L0=Side?3.5f:-4.3f;
  for(int32 r=0;r*4.3f+3.8f<W.H;r++){const float Z=r*4.3f+2.1f;TArray<FVector2f,TInlineAllocator<8>> Runs;for(const auto& H:W.Holes)if(FMath::Abs(H.At.Y-Z)<H.R*2.7f+3)Runs.Add(FVector2f(FMath::Max(X0,H.At.X-H.R*3-4),FMath::Min(X1,H.At.X+H.R*3+4)));if(Runs.IsEmpty())continue;
   Runs.Sort([](const FVector2f& A,const FVector2f& C){return A.X<C.X;});for(int32 k=1;k<Runs.Num();k++)if(Runs[k].X<=Runs[k-1].Y){Runs[k-1].Y=FMath::Max(Runs[k-1].Y,Runs[k].Y);Runs.RemoveAt(k--);}
   for(auto& Run:Runs){TArray<FVector2f,TInlineAllocator<8>> Off;for(int32 i=0;i<W.Holes.Num();i++){const auto& H=W.Holes[i];const float R=H.R*(.72f+.45f*FMath::PerlinNoise1D(r*1.7f+i*5.3f)),Up=FMath::Abs(H.At.Y-Z);if(Up<R)Off.Add(FVector2f(H.At.X-FMath::Sqrt(R*R-Up*Up)-1.6f*FMath::PerlinNoise1D(r*3.1f+i),H.At.X+FMath::Sqrt(R*R-Up*Up)+1.6f*FMath::PerlinNoise1D(r*2.3f+i+9)));}
    Off.Sort([](const FVector2f& A,const FVector2f& C){return A.X<C.X;});float A=Run.X;const FColor Tone=FMapBuilder::Mix(FColor(150,118,82),.8f+.3f*FMath::Abs(FMath::PerlinNoise1D(r*.7f+Side*3)));
    const auto Lath=[&](float a,float b,bool Tl,bool Tr){if(b-a<.6f)return;const float s=Tl?1.7f:0,e=Tr?1.7f:0;const float Y=L0,Yb=L0+.8f;const FVector V_[8]={{a+s,Y,Z-1.7},{b,Y,Z-1.7},{a+s,Yb,Z-1.7},{b,Yb,Z-1.7},{a,Y,Z+1.7},{b-e,Y,Z+1.7},{a,Yb,Z+1.7},{b-e,Yb,Z+1.7}};B.Hexa(TWood,V_,Tone,90);};
    for(const auto& O:Off){if(O.X>A)Lath(A,FMath::Min(O.X,Run.Y),A>Run.X,true);A=FMath::Max(A,O.Y);}if(A<Run.Y)Lath(A,Run.Y,A>Run.X,false);}}
 }
 if(W.Holes.Num())for(float X=X0+4;X<X1;X+=40)B.Box(TWood,FVector(X,0,W.H*.5f),FVector(4.6f,6.6f,W.H),FColor(142,112,78),120);
 B.Into=nullptr;for(auto& Pair:Sets)if(Pair.Value.I.Num())if(auto M=Pair.Value.Draw(B.Root,FMapBuilder::Layer(Pair.Key),FVector::ZeroVector,0,false,B.Paint(Pair.Key))){M->SetCullDistance(6000);W.Mesh.Add(M);}
}
// ---- things that break, for show only
static void Douse(AField* S,const FVector& P,double Reach,int32 Most){
 for(int32 n=0;n<Most;n++){UPointLightComponent* Best=nullptr;double Gap=Reach;TInlineComponentArray<UPointLightComponent*> All(S);for(auto L:All)if(!L->ComponentHasTag(TEXT("Shot"))){const double G=FVector::Dist(L->GetComponentLocation(),P);if(G<Gap){Gap=G;Best=L;}}
  if(!Best)return;Best->ComponentTags.Add(TEXT("Shot"));Best->SetIntensity(0);Best->SetVisibility(false);if(S->Air.IsValid())S->Air->Flickers.RemoveAll([Best](const FAtmosphere::FFlicker& F){return F.L.Get()==Best;});}
}
static void Vanish(AField::FLoose& L){if(auto B=L.Body.Get()){B->DestroyComponent();L.Body=nullptr;return;}if(auto Set=L.Set.Get()){FTransform T;Set->GetInstanceTransform(L.Id,T,true);T.SetScale3D(FVector(.0001));Set->UpdateInstanceTransform(L.Id,T,true,true,true);}}
static void BreakThing(AField* S,AField::FLoose& L,const FVector& Way,const FVector& At,int32 Weapon){
 auto F=AGunFX::Get(S);if(!F||L.Kind==255)return;const int32 Hits=L.Bounces++;const bool Hard=Weapon>=90;
 FVector In=L.Q.UnrotateVector(-Way);int32 Side=0;const FVector Rel=L.Q.UnrotateVector(At-L.P)/L.Size.ComponentMax(FVector(1));Side=FMath::Abs(Rel.X)>FMath::Abs(Rel.Y)?(FMath::Abs(Rel.X)>FMath::Abs(Rel.Z)?0:2):FMath::Abs(Rel.Y)>FMath::Abs(Rel.Z)?1:2;FVector Nl=FVector::ZeroVector;Nl[Side]=Rel[Side]<0?-1:1;const FVector N=L.Q.RotateVector(Nl);USceneComponent* Host=L.Body.IsValid()?static_cast<USceneComponent*>(L.Body.Get()):S->GetRootComponent();
 switch(L.Kind){
 case BreakChina:Vanish(L);L.Kind=255;F->Chips(ChipChina,L.P,Way,FMath::Clamp(int32(L.Size.Size()*.4),9,26),210,FMath::Clamp(float(L.Size.GetMax())*.10f,2.f,6.f),L.Size*.42,L.Q);F->At(TEXT("HitGlass0"),L.P,1.f,FMath::FRandRange(1.12f,1.3f));break;
 case BreakLamp:Vanish(L);L.Kind=255;Douse(S,L.P+FVector(0,0,L.Size.Z*.3),130,1);F->Chips(ChipChina,L.P,Way,10,200,3.4f,L.Size*.35,L.Q);F->Chips(ChipGlass,L.P+FVector(0,0,L.Size.Z*.3),Way,9,240,1.9f,FVector(7),L.Q);F->Embers(L.P+FVector(0,0,L.Size.Z*.3),.7f);F->At(TEXT("HitGlass0"),L.P,1.f,1.35f);break;
 case BreakMirror:case FragileFirst+FPane:{F->Chips(ChipGlass,At,-Way*.4+N*.3,Hits?14:7,130,3.2f,FVector(9),L.Q);F->At(TEXT("HitGlass0"),At,1.f,FMath::FRandRange(.95f,1.1f));
   if(!Hits&&!Hard){F->Crack(Host,At,N,float(FMath::Min(38.,FMath::Min(L.Size[(Side+1)%3],L.Size[(Side+2)%3])*.7)));break;}
   F->Chips(ChipGlass,L.P,FVector(0,0,-.3)+N*.25,30,70,5.f,L.Size*.45,L.Q);F->At(TEXT("HitGlass0"),L.P,1.25f,.8f);if(L.Set.IsValid())S->Shove(L,(Way*.2+N+FVector(0,0,.2)).GetSafeNormal(),At,60);L.Kind=L.Set.IsValid()?2:255;break;}
 case BreakPicture:F->Crack(Host,At,N,float(FMath::Min(15.,FMath::Min(L.Size[(Side+1)%3],L.Size[(Side+2)%3])*.45)));F->Chips(ChipGlass,At,N,6,110,2.f,FVector(5),L.Q);F->At(TEXT("HitGlass0"),At,.6f,1.25f);if(Hits||Hard||Weapon==3){S->Shove(L,(N+Way*.2).GetSafeNormal(),At,70);L.Kind=2;}break;
 case BreakSoft:case FragileFirst+FCushion:F->Tear(Host,At,N,Hits);F->Chips(ChipDown,At,N-Way*.2,Hard?26:Weapon==3?9:7,120,2.6f,FVector(4),L.Q);F->At(F->Vary(TEXT("HitDirt"),2),At,.8f,1.25f);break;
 case FragileFirst+FTelly:F->Crack(Host,At,N,float(FMath::Min(26.,FMath::Min(L.Size[(Side+1)%3],L.Size[(Side+2)%3])*.6)));F->Chips(ChipGlass,At,N,12,150,2.4f,FVector(9),L.Q);F->Embers(At,Hits?.4f:1.2f);F->At(TEXT("HitGlass0"),At,1.1f,.85f);if(!Hits){Douse(S,L.P,140,1);F->At(TEXT("Wreck"),At,.9f,1.1f);}break;
 case FragileFirst+FPipe:F->At(F->Vary(TEXT("HitMetal"),2),At,1.f,.8f);if(Hits<4)F->Leak(At,N,FMath::FRandRange(9.f,16.f));break;
 case FragileFirst+FFuse:F->Embers(At,1.6f);F->At(TEXT("Wreck"),At,1.1f,.9f);if(!Hits){Douse(S,L.P,900,3);F->At(TEXT("MotorArc0"),At,.8f,1.2f,1);}break;
 default:break;}
}
// From Knock, on every machine that draws: what a shot throws out of a thin wall it goes through.
static void BreakLook(AField* S,const FVector& From,uint8 Weapon,const TArray<FShotMark>& Marks){
 if(!Breaks(S))return;auto F=AGunFX::Get(S);if(!F||Weapon<2||Weapon>5)return;int32 Said=0;
 for(const auto& W:Breakables().Walls)for(const auto& M:Marks){FVector2f At;if(!Pierces(S,W,From,M.Point,At))continue;bool Free=false;for(const auto& H:W.Holes)Free|=FVector2f::Distance(H.At,At)<H.R*.6f;if(Free)continue;
  const FTransform T=W.At*S->GetRootComponent()->GetComponentTransform();const FVector P=T.TransformPosition(FVector(At.X,0,At.Y)),N=T.TransformVectorNoScale(FVector(0,-1,0)),Way=(FVector(M.Point)-From).GetSafeNormal(),Out=(N|Way)>0?N:-N;
  F->Plaster(P-Out*6,-Out,Said?.5f:1.f,Said>1);F->Plaster(P+Out*6,Out,Said?.7f:1.4f,true);F->Chips(ChipWood,P+Out*6,Out,Said?1:3,220,2.4f,FVector(2),FQuat::Identity);Said++;}
}
#include "BreakTest.inl"
