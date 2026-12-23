// Pacing for the night: supply runs through a district of idle infected, then hordes that
// arrive in pulses from one side at a time. Included by Ward.cpp.
FVector AField::Generator() const{return Gen;}
void AField::Volley_Implementation(ARunner* Shooter,FVector_NetQuantize Origin,uint8 Weapon,const TArray<FShotMark>& Marks){
 auto F=AGunFX::Get(this);if(!F||Marks.IsEmpty())return;
 const bool Mine=Shooter&&Shooter->IsLocallyControlled();const FVector From=Shooter?Shooter->Muzzle():FVector(Origin);
 if(!Mine)F->Fire(Weapon,From,(FVector(Marks[0].Point)-From).GetSafeNormal(),false,Shooter&&Shooter->Indoors());
 int32 Flesh=0,Hard=0;
 for(int32 i=0;i<Marks.Num();i++){
  const FVector At=Marks[i].Point,Way=(At-FVector(Origin)).GetSafeNormal();const auto Surface=ESurface(Marks[i].Surface);
  if(i<3)F->Trace(From,At,Weapon);
  if(Surface==ESurface::Flesh||Surface==ESurface::Head){
   F->Blood(At,Way,Surface,Weapon==3?.55f:1,Flesh++>1);
   if(Mine){Shooter->HitFlash=1;Shooter->HitKind=FMath::Max(Shooter->HitFlash>.9f?Shooter->HitKind:0,Surface==ESurface::Head?1:0);}
  }else if(Surface!=ESurface::None)F->Strike(At,Marks[i].Normal,Way,Surface,Hard++>1);
 }
}
void AField::Blast_Implementation(FVector_NetQuantize From,FVector_NetQuantize To){
 auto F=AGunFX::Get(this);if(!F)return;F->Trace(From,To,7);
 if(auto Zap=LoadObject<USoundBase>(nullptr,TEXT("/Game/Night/report2.report2"),nullptr,LOAD_NoWarn))UGameplayStatics::PlaySoundAtLocation(this,Zap,From,1.f,.7f,0,SpatialAttenuation(this,true));
}
void AField::Howl_Implementation(FVector_NetQuantize From){if(auto F=AGunFX::Get(this))F->At(TEXT("HordeCall"),From,1.2f,FMath::FRandRange(.93f,1.05f),2);}
// ---- supplies
void AField::BuildSupplies(){
 for(auto C:Stashes)if(C.IsValid())C->DestroyComponent();
 Stashes.Reset();if(GetNetMode()==NM_DedicatedServer)return;
 auto Crate=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/NextIteration/M_weathered_planks.M_weathered_planks"),nullptr,LOAD_NoWarn);
 for(const auto& S:Supplies){
  if(S.Taken)continue;
  auto Root=Part<USceneComponent>(RootComponent,S.Point);Root->SetRelativeRotation(FRotator(0,FMath::Fmod(S.Point.X*.37+S.Point.Y*.61,360.),0));Stashes.Add(Root);
  auto Box=[](FBatch& B,const FVector& C,const FVector& H,FColor T){
   for(int32 a=0;a<3;a++)for(int32 s:{-1,1}){FVector N(0,0,0);N[a]=s;const int32 u=(a+1)%3,v=(a+2)%3,Start=B.P.Num();for(int32 k=0;k<4;k++){FVector P=C;P[a]+=s*H[a];P[u]+=(k&1?1:-1)*H[u];P[v]+=(k>>1?1:-1)*H[v];B.P.Add(P);B.N.Add(N);B.UV.Add(FVector2D(P[u],P[v])/90);B.C.Add(T);}if(s>0)B.I.Append({Start,Start+2,Start+1,Start+1,Start+2,Start+3});else B.I.Append({Start,Start+1,Start+2,Start+1,Start+3,Start+2});}
  };
  FBatch Wood,Paint,Glow;
  Box(Wood,FVector(0,0,24),FVector(42,29,24),FColor(170,150,122));Box(Wood,FVector(0,0,50),FVector(44,31,2.5),FColor(140,120,96));
  for(int32 x:{-1,1})Box(Paint,FVector(30*x,0,26),FVector(2.4,30.5,26),FColor(38,42,40));
  const FColor Can(150,26,16);Box(Paint,FVector(-14,58,22),FVector(17,8.5,22),Can);Box(Paint,FVector(-14,58,47),FVector(9,2,2.4),Can);Box(Paint,FVector(-3,58,46),FVector(3,3,3),FColor(30,30,30));
  const FColor Extra=S.Kind==0?FColor(62,74,44):S.Kind==1?FColor(120,112,92):FColor(214,212,204);
  Box(Paint,FVector(8,0,61),FVector(17,11,8.5),Extra);if(S.Kind==2){Box(Paint,FVector(8,0,70),FVector(6,1.8,.4),FColor(170,16,14));Box(Paint,FVector(8,0,70),FVector(1.8,6,.4),FColor(170,16,14));}
  Box(Glow,FVector(-28,-18,56),FVector(3,3,3.5),FColor(255,196,90));
  Wood.Draw(Root,11,FVector::ZeroVector,0,false,Crate);Paint.Draw(Root,0);Glow.Draw(Root,2);
  auto L=Bulb(Root,FVector(-28,-18,82),FColor(255,190,96),620,1500);L->SetVolumetricScatteringIntensity(1.6f);L->MaxDrawDistance=7000;L->MaxDistanceFadeRange=1500;L->MarkRenderStateDirty();
  TArray<USceneComponent*> All;Root->GetChildrenComponents(true,All);for(auto C:All)Stashes.Add(C);
 }
}
void AField::PlaceSupplies(){
 Supplies.Reset();if(!TownNav.IsValid())return;
 int32 Players=0;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController())Players++;
 const auto Cost=TownNav->Route(this,Gen-FVector(0,0,90),GetWorld()->GetTimeSeconds());
 const double Near=District==6?3600:2300,FarOut=District==6?9500:6500;const int32 Want=3+(Players>1?1:0);
 TArray<int32> Spots,Hidden;
 // Basements, roofs and landmarks first: worth the trip, and never empty handed.
 for(const FVector& P:Caches){const int32 C=TownNav->Find(P,2,80);if(C>=0&&Cost[C]!=FTownNav::Far&&Cost[C]*FTownNav::Unit>Near*.7)Hidden.Add(C);}
 for(int32 C=0;C<Cost.Num();C++){
  const double Walk=Cost[C]*FTownNav::Unit;if(Cost[C]==FTownNav::Far||Walk<Near||Walk>FarOut)continue;
  // Against a wall but with room to stand, so a stash never plugs a passage.
  int32 Walls=0;for(int32 Q:TownNav->Nodes[C].Next)Walls+=Q<0;if(Walls>=2&&Walls<=4)Spots.Add(C);
 }
 for(int32 Try=0;Try<900&&Supplies.Num()<Want&&Spots.Num()+Hidden.Num();Try++){
  const bool Deep=Hidden.Num()&&(Spots.IsEmpty()||(Try<300&&Supplies.Num()%3!=2));
  const FVector At=TownNav->Point(Deep?Hidden[FMath::RandHelper(Hidden.Num())]:Spots[FMath::RandHelper(Spots.Num())]);bool Free=FVector2D::Distance(FVector2D(At),FVector2D(Bench))>700&&FVector2D::Distance(FVector2D(At),FVector2D(Exit))>400;
  for(const auto& S:Supplies)Free&=FVector::Dist(At,S.Point)>(Try<600?(District==6?3200:1700):700);
  FHitResult Floor;if(!Free||!GetWorld()->LineTraceSingleByObjectType(Floor,At+FVector(0,0,70),At-FVector(0,0,60),FCollisionObjectQueryParams(ECC_WorldStatic))||Floor.bStartPenetrating)continue;
  FSupply S;S.Point=Floor.ImpactPoint;S.Kind=Supplies.Num()%3;Supplies.Add(S);
 }
 BuildSupplies();ForceNetUpdate();
 // Each stash has company: some asleep on the ground, some feeding, some just standing.
 for(const auto& S:Supplies)for(int32 i=0;i<FMath::Min(5,2+Wave/2);i++){
  const double A=FMath::FRandRange(0.f,2*PI),R=FMath::FRandRange(130.f,560.f);const FVector Q=S.Point+FVector(FMath::Cos(A),FMath::Sin(A),0)*R;const int32 C=TownNav->Find(Q,0,60);
  if(C<0||Cost[C]==FTownNav::Far||!TownNav->Sight(Q,S.Point)||!Unseen(TownNav->Point(C),Closest()*.7))continue;
  auto Z=Spawn(TownNav->Point(C),PickKind(false),i==0?Feeding:FMath::FRand()<.4f?Lying:Waiting,false);if(Z)Z->SetActorRotation(FRotator(0,FMath::FRandRange(0.f,360.f),0));
 }
 UE_LOG(LogTemp,Display,TEXT("DIRECTOR supplies %d of %d from %d spots and %d hiding places"),Supplies.Num(),Want,Spots.Num(),Hidden.Num());
}
// ---- spawning
// True only when no survivor, up or down, could see someone standing there or is close by.
bool AField::Unseen(const FVector& Feet,double Min) const{
 for(TActorIterator<ARunner> R(GetWorld());R;++R){
  if(!R->GetController())continue;const FVector Eyes=R->GetActorLocation()+FVector(0,0,72);const double Gap=FVector::Dist2D(Eyes,Feet);
  if(Gap<Min)return false;
  const FVector Side=FVector::CrossProduct((Feet-Eyes).GetSafeNormal2D(),FVector::UpVector)*46;FHitResult H;
  for(double Up:{185.,95.,22.})for(int32 s=-1;s<=1;s++)if(!GetWorld()->LineTraceSingleByObjectType(H,Eyes,Feet+Side*s+FVector(0,0,Up),FCollisionObjectQueryParams(ECC_WorldStatic)))return false;
 }
 return true;
}
bool AField::FindSpawn(const FVector& Around,double Min,double Max,float Heading,FVector& Out){
 if(!TownNav.IsValid())return false;
 const AActor* Field=this;FVector Root=Gen;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController()&&FVector::DistSquared2D(R->GetActorLocation(),Around)<100){Field=*R;Root=Around;}
 const auto& Cost=TownNav->Route(Field,Root-FVector(0,0,90),GetWorld()->GetTimeSeconds());
 for(int32 Try=0;Try<18;Try++){
  int32 C=-1;
  // Every third look goes to a drain, cellar or broken window, whichever floor it is on.
  if(Try%3==0&&Entries.Num()){const FVector& E=Entries[FMath::RandHelper(Entries.Num())];const double G=FVector::Dist2D(E,Around);if(G>Min&&G<Max*1.25)C=TownNav->Find(E,2,80);}
  else{
   const float A=Heading<0?FMath::FRandRange(0.f,2*PI):Heading+FMath::FRandRange(-.6f,.6f);const double R=FMath::Sqrt(FMath::FRandRange(Min*Min,Max*Max));
   const FVector Spot=Around+FVector(FMath::Cos(A),FMath::Sin(A),0)*R;if(FMath::Max(FMath::Abs(Spot.X),FMath::Abs(Spot.Y))>FTownNav::Half)continue;
   const int32 Q=FTownNav::Cell(Spot),Floors=TownNav->First[Q+1]-TownNav->First[Q];if(Floors)C=TownNav->First[Q]+FMath::RandHelper(Floors);
  }
  if(C<0||Cost[C]==FTownNav::Far||Cost[C]*FTownNav::Unit>Max*2.4)continue;const FVector At=TownNav->Point(C);if(FVector::Dist2D(At,Around)<Min*.95)continue;
  FHitResult Floor;if(!GetWorld()->LineTraceSingleByObjectType(Floor,At+FVector(0,0,60),At-FVector(0,0,60),FCollisionObjectQueryParams(ECC_WorldStatic))||Floor.ImpactNormal.Z<.65||Floor.bStartPenetrating)continue;
  const FVector P=Floor.ImpactPoint;if(GetWorld()->OverlapBlockingTestByChannel(P+FVector(0,0,95),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(35,87))||!Unseen(P,Closest()))continue;
  Out=P;return true;
 }
 return false;
}
AHollow* AField::Spawn(const FVector& Point,int32 Kind,uint8 Mood,bool Horde){
 const float Skill[]={.8f,1.f,1.2f,1.45f};static const int32 Hp[]={72,62,84,72,620,56,48};
 FActorSpawnParameters How;How.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
 auto Z=GetWorld()->SpawnActor<AHollow>(Point+FVector(0,0,92),FRotator(0,FMath::FRandRange(0.f,360.f),0),How);if(!Z)return nullptr;
 Spawned++;double Gap=1e9;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController())Gap=FMath::Min(Gap,FVector::Dist2D(R->GetActorLocation(),Point));
 // Kept as a running check that nothing ever appears in front of a survivor.
 if(!Unseen(Point,Closest()*.69)){Exposed++;UE_LOG(LogTemp,Warning,TEXT("DIRECTOR exposed spawn %.0f away at %s"),Gap,*Point.ToCompactString());}
 Z->Variation=FMath::RandRange(0,239);Z->Kind=Kind;Z->Horde=Horde;Z->Mood=Mood;Z->Health=FMath::RoundToInt(Hp[Kind]*Skill[FMath::Clamp(Difficulty,0,3)]*(1+.05f*FMath::Max(0,Wave-3)));
 Z->Make();Z->ForceNetUpdate();if(FParse::Param(FCommandLine::Get(),TEXT("LitSoak")))UE_LOG(LogTemp,Display,TEXT("SPAWN kind %d mood %d horde %d at %.0f %s"),Kind,Mood,int(Horde),Gap,*Point.ToCompactString());return Z;
}
int32 AField::PickKind(bool Horde) const{
 const int32 W=FMath::Max(1,Wave);
 const float Odds[]={FMath::Max(12.f,30.f-3*W),FMath::Max(8.f,18.f-W),30,FMath::Min(28.f,4.f+4*W),0,W<2?0:FMath::Min(10.f,1.5f*W),Horde?7.f:11.f};
 float Roll=0;for(float O:Odds)Roll+=O;Roll*=FMath::FRand();for(int32 i=0;i<7;i++)if((Roll-=Odds[i])<=0)return i;return Walker;
}
void AField::Relocate(AHollow* Z){
 const FVector Feet=Z->GetActorLocation()-FVector(0,0,90);if(Feet.Z>-1200&&!Unseen(Feet,900))return;
 TArray<ARunner*> Up;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->GetController())Up.Add(*R);
 FVector P;if(Up.Num()&&FindSpawn(Up[FMath::RandHelper(Up.Num())]->GetActorLocation(),Closest(),Closest()*2.2,-1,P))Z->SetActorLocation(P+FVector(0,0,Z->Hull->GetScaledCapsuleHalfHeight()+4),false,nullptr,ETeleportType::TeleportPhysics);
 else if(Feet.Z<-1200)Z->Destroy();
}
void AField::Noise(const FVector& Point,float Loudness){if(HasAuthority())for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)Z->Hear(Point,Loudness);}
void AField::Killed(AHollow* Z){
 const bool Boss=Z->Kind==Brute;Kills++;Scrap+=Boss?6:1;Combo=FMath::Min(5,Combo+1);Chain=4;
 Points+=(Boss?500:100)*Combo*(Bonus>0?2:1);if(Kills%12==0)Bonus=15;Heat=FMath::Min(1.2f,Heat+.02f);
}
void AField::Batter(int32 Damage){Grid=FMath::Max(0,Grid-Damage);}
void AField::Smash(const FVector& Point){
 // A barricade takes three hits, boards and torches take one.
 const int32 Gone=Parts.RemoveAll([&](auto& E){return E.Point.Equals(Point,3)&&(E.Kind!=8||++E.Wear>=3);});if(Gone){BuildParts();Network();}
}
// ---- pacing
void AField::Direct(float D){
 // Heat is how hard the players are pressed right now; it decides when the next wave of a horde is fair.
 Heat=0;int32 Dead=0,Idle=0,Hunters=0;AHollow* Oldest=nullptr;
 for(TActorIterator<AHollow> Z(GetWorld());Z;++Z){if(Z->Health<=0){Dead++;if(!Oldest||Z->Down>Oldest->Down)Oldest=*Z;}else if(Z->Horde)Hunters++;else Idle++;}
 for(TActorIterator<ARunner> R(GetWorld());R;++R){
  if(!R->GetController())continue;int32 Near=0;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Active()&&FVector::DistSquared(Z->GetActorLocation(),R->GetActorLocation())<FMath::Square(750.))Near++;
  R->Stress=FMath::Clamp(R->Stress-.05f*D+Near*.018f*D,0.f,1.2f);Heat=FMath::Max(Heat,R->Life<=0?1.f:R->Stress+Near*.05f);
 }
 if(Dead>15&&Oldest&&Oldest->Down>3)Oldest->Destroy();
 if(Phase==1)HordeRemaining=Hunters+(Marathon?FMath::Max(0,HordeTarget()-Seed):0);
 Fuel=FMath::Max(0.f,Fuel-D*100/(District==6?290:240));
 if(Fuel<=0){if(Powered)Network();Leak+=D*1.4f;while(Leak>=1){Leak--;Batter(1);}}
 Reinforce-=D;if((Census-=D)<=0){
  Census=2;
  for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(!Z->Horde&&Z->Health>0){double Gap=1e9;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController())Gap=FMath::Min(Gap,FVector::Dist2D(R->GetActorLocation(),Z->GetActorLocation()));if(Gap>11000)Z->Destroy();}
 }
 if(Phase==0){if(Reinforce<=0){Reinforce=.7f;if(Idle<(District==6?FMath::Min(18,9+Wave):FMath::Min(10,5+Wave)))Quiet(.7f);}
  // Nothing has happened for a while: a few of them come looking.
  Calm=Heat>.18f?0:Calm+D;if(Calm>26&&Wave>0){Calm=0;FVector P;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->GetController()){const FVector At=R->GetActorLocation();if(FindSpawn(At,Closest(),Closest()*1.9,-1,P))for(int32 i=0;i<FMath::RandRange(1,3);i++)if(auto Z=Spawn(P+FVector(i*70,0,0),i==0?Walker:PickKind(false),Waiting,false))Z->Rouse(At,false);break;}}
 }else Siege(D);
}
void AField::Quiet(float D){
 TArray<ARunner*> Up;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->GetController())Up.Add(*R);if(Up.IsEmpty())return;
 FVector P;if(!FindSpawn(Up[FMath::RandHelper(Up.Num())]->GetActorLocation(),Closest()*1.1,District==6?6000:4200,-1,P))return;
 const float Roll=FMath::FRand();const int32 Size=Roll<.3f?1:Roll<.7f?2:3;const uint8 First=Roll<.22f?Feeding:Roll<.45f?Lying:Roll<.7f?Roaming:Waiting;
 for(int32 i=0;i<Size;i++){
  const FVector At=P+(i?FRotator(0,i*150+Roll*360,0).Vector()*FMath::FRandRange(90.f,190.f):FVector::ZeroVector);if(i&&(TownNav->Find(At,0,40)<0||!TownNav->Sight(P,At)||!Unseen(At,Closest())))continue;
  if(auto Z=Spawn(At,PickKind(false),First==Roaming?uint8(Waiting):First,false)){if(First==Feeding&&i)Z->SetActorRotation((P-At).Rotation());}
 }
}
void AField::Siege(float D){
 if(Reinforce>0)return;
 int32 Alive=0;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Health>0)Alive++;
 const int32 Cap=FMath::Min(38,11+Wave*3+Difficulty*2);
 if(Alive>=Cap||(Marathon&&Seed>=HordeTarget())){Reinforce=.6f;return;}
 TArray<ARunner*> Up;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->GetController())Up.Add(*R);if(Up.IsEmpty())return;
 ARunner* Target=Up[Seed%Up.Num()];
 if(PulseLeft<=0){
  // Let a struggling team breathe before the next push, but never for long.
  if(Heat>.7f&&Alive>3&&Relax<13){Relax+=.5f;Reinforce=.5f;return;}
  if(Alive>Cap*.65f){Reinforce=.6f;return;}
  Relax=0;Misses=0;PulseLeft=FMath::RandRange(4,6)+FMath::Min(8,Wave);PulseAngle=FMath::FRandRange(0.f,2*PI);
  Howl(Target->GetActorLocation()+FVector(FMath::Cos(PulseAngle),FMath::Sin(PulseAngle),.1)*3000);Reinforce=Phase==2?.6f:1.8f;return;
 }
 FVector P;const double Out=Closest()*(District==6?1.9:1.8);
 if(!FindSpawn(Target->GetActorLocation(),Closest(),Out,Misses>5?-1:PulseAngle,P)){Misses++;Reinforce=.12f;return;}
 const bool Boss=Wave>=4&&((Seed==4&&Wave%2==0)||Seed%29==28);
 if(auto Z=Spawn(P,Boss?Brute:PickKind(true),Hunting,true)){Seed++;PulseLeft--;Z->SetActorRotation((Target->GetActorLocation()-P).Rotation());}
 Reinforce=PulseLeft>0?FMath::FRandRange(.18f,.8f)*(1.2f-.12f*Difficulty):FMath::Max(2.2f,FMath::FRandRange(5.f,9.f)-.5f*Wave)*(Phase==2?.5f:1.f);
}
void AField::Fresh(){
 TArray<AHollow*> Old;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)Old.Add(*Z);for(auto Z:Old)Z->Destroy();
 Wave=0;Clock=75;Phase=0;Points=0;Kills=0;Grid=250;Fuel=65;Scrap=8;Boards=16;Torches=6;Pulse=0;Bonus=0;Combo=0;Chain=0;Seed=0;PulseLeft=0;Heat=0;Calm=0;Relax=0;Reinforce=2;Leak=0;HordeRemaining=0;
 Parts.Reset();BuildParts();Network();
 int32 Index=0;for(TActorIterator<ARunner> P(GetWorld());P;++P){
  P->Life=100;P->Personal=0;P->Shots=0;P->Hits=0;P->Headshots=0;P->Eliminations=0;P->Rank=0;P->Owned=47;P->Tool=2;P->Clip=12;P->Rounds={0,0,12,6,8,30,0,0,0};P->ReloadTime=0;P->Bleed=0;P->Aid=0;P->Helping=false;P->Immunity=3;P->Recovery=0;P->Shells=18;P->Carbine=90;P->Cells=16;P->Cans=0;P->Stress=0;
  P->SetActorLocation(FVector(-800,162*Index++,100),false,nullptr,ETeleportType::TeleportPhysics);P->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 }
 PlaceSupplies();
}
