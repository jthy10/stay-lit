// Pacing for the night: a short break at the supply crate, then a wave that arrives in
// fast pulses from one side at a time. Included by Ward.cpp.
FVector AField::Generator() const{return Gen;}
// ---- small questions about a survivor that everything from here on asks
static int32 BoonOf(const ARunner* P,int32 Boon){return BoonIn(P->Boons,Boon);}
static int32 PerkRank(const ARunner* P,int32 i){return P->Perks>>i&1?1+(P->PerkRanks>>(i*4)&15):0;} // i in the order of the crate: hands, armor, feet, wind, medic, scavenger, pockets
static int32 MostLife(const ARunner* P){return 100+25*BoonOf(P,BoonMarrow);}
static float ByRank(int32 Rank,const float (&Of)[6]){return Of[FMath::Clamp(Rank,0,5)];}
static float HandsPace(const ARunner* P){static const float K[]={1,.62f,.55f,.49f,.43f,.38f};return ByRank(PerkRank(P,0),K);}
static float ArmorLets(const ARunner* P){static const float K[]={1,.65f,.57f,.50f,.45f,.40f};return ByRank(PerkRank(P,1),K);}
static float MedicWait(const ARunner* P){static const float K[]={6,3.5f,2.9f,2.3f,1.8f,1.3f};return ByRank(PerkRank(P,4),K);}
static float MedicPace(const ARunner* P){static const float K[]={1,2,2.5f,3,3.5f,4};return ByRank(PerkRank(P,4),K);}
// The rest of the long night, in LongNight.inl.
static void NightFresh(AField* S);static void NightKilled(AField* S,AHollow* Z);static int32 NightKind(AField* S);static void NightSpawned(AField* S,AHollow* Z);
static void NightCredit(ARunner* P,AField* S,AHollow* Z,bool Head);static float NightPay(const AField* S);static float BoonPower(const ARunner* P,const AField* S);static int32 NightHarm(ARunner* P,int32 Damage);static void NightHurt(ARunner* P);
static bool LineEnd(const AField* S){return S->Transit&&S->District==LineOrder[0]&&S->Towns>=FinaleTowns;}
static bool LastStand_(const AField* S){return S->Finale==1;}
void AField::Volley_Implementation(ARunner* Shooter,FVector_NetQuantize Origin,uint8 Weapon,const TArray<FShotMark>& Dents){
#ifdef BREAK_READY
 if(HasAuthority())BreakShots(this,Shooter,Weapon,Origin,Dents);
#endif
 auto F=AGunFX::Get(this);if(!F||Dents.IsEmpty())return;if(Weapon>=8){UpgradeLook(F,Origin,Weapon,Dents);return;}
 const bool Mine=Shooter&&Shooter->Ours();const FVector From=Shooter?Shooter->Muzzle():FVector(Origin);
 if(!Mine)F->Fire(Weapon,From,(FVector(Dents[0].Point)-From).GetSafeNormal(),false,Shooter&&Shooter->Indoors(),Shooter&&Weapon==2?int32(Shooter->Sidearm):0);
 int32 Flesh=0,Hard=0;Knock(Origin,Weapon,Dents);
 for(int32 i=0;i<Dents.Num();i++){
  const FVector At=Dents[i].Point,Way=(At-FVector(Origin)).GetSafeNormal();const auto Surface=ESurface(Dents[i].Surface);
  // One bullet can leave several marks as it passes through bodies, but it draws one streak.
  if(Weapon==3?i<3:i==Dents.Num()-1)F->Trace(From,At,Weapon);
  if(Surface==ESurface::Flesh||Surface==ESurface::Head){
   F->Blood(At,Way,Surface,Weapon==3?.55f:1,Flesh++>1);
  }else if(Surface!=ESurface::None)F->Strike(At,Dents[i].Normal,Way,Surface,Hard++>1);
 }
}
void AField::Howl_Implementation(FVector_NetQuantize From){if(auto F=AGunFX::Get(this))F->At(TEXT("HordeCall"),From,1.2f,FMath::FRandRange(.93f,1.05f),2);}
// ---- how many
static float StoryRest(const AField* S);static float StoryEdge(const AField* S);static int32 StoryNeed(const AField* S);static int32 StoryCap(const AField* S,int32 Cap);static float StoryFrom(const AField* S,const ARunner* R,float Angle); // Campaign.inl
int32 AField::Crowd() const{int32 Crew=0;for(TActorIterator<ARunner> R(GetWorld());R;++R)Crew+=R->GetController()&&!R->Bot;return CrewScale(Crew);}
// A guest cannot count the others, so it is told by what is left when the wave begins.
int32 AField::HordeTarget() const{if(InStory()&&HasAuthority())return StoryNeed(this);return HasAuthority()?HordeSize(Wave,Crowd(),Difficulty,Transit,BossWave(Wave)&&!LastStand_(this))*(Twist&TwistSwarm?3:2)/2:HordeRemaining;}
// ---- spawning
// True only when no survivor, up or down, could see someone standing there or is close by.
bool AField::Unseen(const FVector& Feet,double Min) const{
 for(TActorIterator<ARunner> R(GetWorld());R;++R){
  if(!R->GetController())continue;const FVector Eyes=R->GetActorLocation()+FVector(0,0,72);const double Gap=District==Story::HotelMap?FVector::Dist(Eyes,Feet+FVector(0,0,95)):FVector::Dist2D(Eyes,Feet);
  if(Gap<(R->Bot?Min*.7:Min))return false;if(R->Bot)continue; // the partner is no spectator: only how near it is counts
  const FVector Side=FVector::CrossProduct((Feet-Eyes).GetSafeNormal2D(),FVector::UpVector)*46;FHitResult H;
  for(double Up:{185.,95.,22.})for(int32 s=-1;s<=1;s++)if(!GetWorld()->LineTraceSingleByObjectType(H,Eyes,Feet+Side*s+FVector(0,0,Up),FCollisionObjectQueryParams(ECC_WorldStatic)))return false;
 }
 return true;
}
static bool InStand(const AField* S);
static TAutoConsoleVariable<float> StandEdge(TEXT("lit.StandEdge"),0,TEXT("the last stand: this share of all looks for a place to start goes to the cradles below the roof edge instead of the stairs. 0: as it was"));
bool AField::FindSpawn(const FVector& Around,double Min,double Max,float Heading,FVector& Out){
 if(!TownNav.IsValid())return false;const bool Tower=District==Story::HotelMap;if(Tower)Min*=.35; // the way counts there, not the straight line
 // The campaign never stands still because nowhere is hidden: after some seconds of looking, far enough away has to do.
 const bool Bare=InStory()&&Misses>60;const auto Away=[&](const FVector& P){for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController()){const FVector Way=P-R->GetActorLocation();if(Way.Size()<Closest()*(R->Bot?.7:1.25)||(!R->Bot&&Misses<120&&(Way.GetSafeNormal2D()|R->GetBaseAimRotation().Vector().GetSafeNormal2D())>.3))return false;}return true;}; // and not before anybody's eyes, unless there is no end to the looking
 const AActor* Field=this;FVector Root=Gen;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController()&&FVector::DistSquared2D(R->GetActorLocation(),Around)<100){Field=*R;Root=Around;}
 for(TActorIterator<AFolk> F(GetWorld());F&&Field==this;++F)if(FVector::DistSquared(F->GetActorLocation(),Around)<100){Field=*F;Root=Around;}
 // In the story nobody starts within some eight seconds' run of the families: over the ground, not through the wall. Less only when nothing else is to be found.
 const AFolk* Dear=nullptr;const double Berth=Misses>60?900:Misses>25?1600:2600,Now=GetWorld()->GetTimeSeconds();if(InStory()&&Tale&&Tale->Families)for(TActorIterator<AFolk> F(GetWorld());F&&!Dear;++F)if(F->Kin())Dear=*F;
 if(Dear)TownNav->Route(Dear,Dear->Soles(),Now); // first, so that the list of routes does not grow under the one below
 const auto& Cost=TownNav->Route(Field,Root-FVector(0,0,90),Now);const TArray<uint16>* Safe=Dear?&TownNav->Route(Dear,Dear->Soles(),Now):nullptr;
 // Settled once for each of them: most looks for a place behind the stairs fail, so a share of the looks would send nearly all over the edge.
 const float Edge=FMath::Max(StandEdge.GetValueOnGameThread(),InStand(this)?StoryEdge(this):0.f);const bool Over=Edge>0&&InStand(this)&&FMath::FRand()<Edge;
 for(int32 Try=0;Try<18;Try++){
  int32 C=-1;
  // Every third look goes to a drain, cellar or broken window, whichever floor it is on.
  if(Over&&Try<9){TArray<int32,TInlineAllocator<16>> Rim;const double Top=Tale->Spot.Z;for(int32 k=0;k<Entries.Num();k++)if(Entries[k].Z>Top-330&&Entries[k].Z<Top-100)Rim.Add(k);if(Rim.Num())C=TownNav->Find(Entries[Rim[FMath::RandHelper(Rim.Num())]],2,80);}
  else if(Try%3==0&&Entries.Num()){const FVector& E=Entries[FMath::RandHelper(Entries.Num())];const double G=FVector::Dist2D(E,Around);if(G>Min&&G<Max*1.25&&(!Tower||FMath::Abs(E.Z-Around.Z)<700))C=TownNav->Find(E,2,80);}
  else{
   const float A=Heading<0?FMath::FRandRange(0.f,2*PI):Heading+FMath::FRandRange(-.6f,.6f);const double R=FMath::Sqrt(FMath::FRandRange(Min*Min,Max*Max));
   const FVector Spot=Around+FVector(FMath::Cos(A),FMath::Sin(A),0)*R;if(FMath::Max(FMath::Abs(Spot.X),FMath::Abs(Spot.Y))>FTownNav::Half)continue;
   const int32 Q=FTownNav::Cell(Spot),Floors=TownNav->First[Q+1]-TownNav->First[Q];if(Floors)C=TownNav->First[Q]+FMath::RandHelper(Floors);
   if(Tower&&Floors){int32 Near[8],N=0;for(int32 k=0;k<Floors&&N<8;k++)if(FMath::Abs(TownNav->Nodes[TownNav->First[Q]+k].Z-Root.Z+90)<700)Near[N++]=TownNav->First[Q]+k;C=N?Near[FMath::RandHelper(N)]:-1;} // this storey, or one next to it
  }
  if(C<0||Cost[C]==FTownNav::Far||Cost[C]*FTownNav::Unit>Max*2.4)continue;if(Safe&&(*Safe)[C]!=FTownNav::Far&&(*Safe)[C]*FTownNav::Unit<Berth)continue;const FVector At=TownNav->Point(C);if((Tower?FVector::Dist(At,Around):FVector::Dist2D(At,Around))<Min*.95)continue;
  FHitResult Floor;if(!GetWorld()->LineTraceSingleByObjectType(Floor,At+FVector(0,0,60),At-FVector(0,0,60),FCollisionObjectQueryParams(ECC_WorldStatic))||Floor.ImpactNormal.Z<.65||Floor.bStartPenetrating)continue;
  const FVector P=Floor.ImpactPoint;if(GetWorld()->OverlapBlockingTestByChannel(P+FVector(0,0,95),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(35,87))||!(Bare?Away(P):Unseen(P,Closest())))continue;
  Out=P;return true;
 }
 return false;
}
AHollow* AField::Spawn(const FVector& Point,int32 Kind,uint8 Mood,bool Horde){
 const float Skill[]={.8f,1.f,1.2f,1.45f};static const int32 Hp[]={72,62,84,72,620,56,48,110,210,5200};
 FActorSpawnParameters How;How.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
 auto Z=GetWorld()->SpawnActor<AHollow>(Point+FVector(0,0,92),FRotator(0,FMath::FRandRange(0.f,360.f),0),How);if(!Z)return nullptr;
 Spawned++;double Gap=1e9;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController())Gap=FMath::Min(Gap,FVector::Dist2D(R->GetActorLocation(),Point));
 // Kept as a running check that nothing ever appears in front of a survivor.
 if(!Unseen(Point,Closest()*.69)){Exposed++;UE_LOG(LogTemp,Warning,TEXT("DIRECTOR exposed spawn %.0f away at %s"),Gap,*Point.ToCompactString());}
 Z->Variation=Kind==Titan?District:FMath::RandRange(0,239);Z->Kind=Kind;Z->Horde=Horde;Z->Mood=Mood;Z->Health=FMath::RoundToInt(Hp[Kind]*Skill[FMath::Clamp(Difficulty,0,3)]*Toughness(Wave,Transit,Kind==Brute||Kind==Titan));Z->Full=Z->Health;
 Z->Make();Z->ForceNetUpdate();if(FParse::Param(FCommandLine::Get(),TEXT("LitSoak")))UE_LOG(LogTemp,Display,TEXT("SPAWN kind %d mood %d horde %d at %.0f %s"),Kind,Mood,int(Horde),Gap,*Point.ToCompactString());return Z;
}
int32 AField::PickKind(bool Horde) const{
 const int32 W=FMath::Max(1,Wave);
 if(Horde&&Seed==6&&(W==2||W==3))return W==2?Bloater:Screamer; // each new kind is sure to show up in its first wave
 if(Horde&&Twist&TwistRunners&&FMath::FRand()<.75f)return FMath::FRand()<.55f?Sprinter:Jogger;
 if(Horde&&Twist&TwistSwarm&&FMath::FRand()<.8f){static const int32 Weak[]={Shambler,Limper,Walker,Jogger,Crawler};return Weak[FMath::RandHelper(5)];}
 // A few specials at a time, more for a larger crowd.
 int32 Up[KindCount]={};if(Horde)for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Health>0&&Z->Kind>=0&&Z->Kind<KindCount)Up[Z->Kind]++;
 const auto Rare=[&](int32 K,int32 From,int32 Most,float Odd){return !Horde||W<From||Up[K]*10>=Most*Crowd()?0.f:Odd;};
 // Early waves are mostly walkers; runners take over as the night goes on.
 const float Odds[]={FMath::Max(3.f,18.f-4*W),FMath::Max(3.f,12.f-3*W),28,FMath::Min(46.f,14.f+6*W),0,W<2?0:FMath::Min(24.f,3.f+3*W),Horde?5.f:9.f,
  Rare(Screamer,3,2,FMath::Min(5.f,1.f+.4f*W)),Rare(Bloater,2,4,FMath::Min(9.f,2.5f+.6f*W))};
 float Roll=0;for(float O:Odds)Roll+=O;Roll*=FMath::FRand();for(int32 i=0;i<int32(UE_ARRAY_COUNT(Odds));i++)if((Roll-=Odds[i])<=0)return i;return Walker;
}
// Moves one to a hidden, reachable place near a survivor. Without Force it stays put while anyone can see it.
bool AField::Relocate(AHollow* Z,bool Force){
 const FVector Feet=Z->Feet();if(!Force&&Feet.Z>-1200&&!Unseen(Feet,900))return false;
 TArray<ARunner*> Up;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->GetController())Up.Add(*R);
 FVector P;if(!Up.Num()||!FindSpawn(Up[FMath::RandHelper(Up.Num())]->GetActorLocation(),Closest(),Closest()*2.2,-1,P))return false;
 Z->SetActorLocation(P+FVector(0,0,Z->Hull->GetScaledCapsuleHalfHeight()+4),false,nullptr,ETeleportType::TeleportPhysics);return true;
}
// Nothing could free it: take it away and let the wave send the same one again from somewhere better.
// The nearest floor to where it is that leads to a player, in the open for one of them, 4 m or more from all of them and not where anybody looks.
bool AField::Reveal(AHollow* Z,const TArray<ARunner*>& For){
 TArray<ARunner*> Up;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&!R->Bot&&R->GetController())Up.Add(*R);if(!Z||!TownNav.IsValid()||Up.IsEmpty()||For.IsEmpty())return false;
 const FVector From=Z->GetActorLocation();const double Tall=Z->Hull->GetScaledCapsuleHalfHeight(),Wide=Z->Hull->GetScaledCapsuleRadius();TArray<TPair<double,int32>> All;
 const auto& Cost=TownNav->Route(For[0],For[0]->GetActorLocation()-FVector(0,0,For[0]->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),GetWorld()->GetTimeSeconds());
 for(int32 i=0;i<TownNav->Nodes.Num();i++){if(Cost[i]==FTownNav::Far||Cost[i]*FTownNav::Unit>4000)continue;const FVector P=TownNav->Point(i)+FVector(0,0,90);double Near=1e9;for(auto R:Up)Near=FMath::Min(Near,FVector::Dist(P,R->GetActorLocation()));double Far=1e9;for(auto R:For)Far=FMath::Min(Far,FVector::Dist(P,R->GetActorLocation()));if(Near>=430&&Far<1500)All.Add({FVector::DistSquared(P,From),i});}
 All.Sort([](const TPair<double,int32>& A,const TPair<double,int32>& B){return A.Key<B.Key;});int32 Looks=0;
 for(const auto& Q:All){
  if(Looks>400)break;const FVector At=TownNav->Point(Q.Value);bool Open=false,Seen=false;
  for(auto R:Up){const FVector Eyes=R->GetActorLocation()+FVector(0,0,60);FHitResult H;Looks++;
   const bool Free=!GetWorld()->LineTraceSingleByObjectType(H,Eyes,At+FVector(0,0,110),FCollisionObjectQueryParams(ECC_WorldStatic))&&!GetWorld()->LineTraceSingleByObjectType(H,Eyes,At+FVector(0,0,50),FCollisionObjectQueryParams(ECC_WorldStatic));
   if((R->GetBaseAimRotation().Vector().GetSafeNormal2D()|(At-Eyes).GetSafeNormal2D())>.4)Seen=true;else Open|=Free&&For.Contains(R);}
  if(!Open||Seen)continue;
  FHitResult Floor;if(!GetWorld()->LineTraceSingleByObjectType(Floor,At+FVector(0,0,60),At-FVector(0,0,60),FCollisionObjectQueryParams(ECC_WorldStatic))||Floor.ImpactNormal.Z<.65||Floor.bStartPenetrating)continue;
  const FVector P=Floor.ImpactPoint+FVector(0,0,Tall+6);if(GetWorld()->OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Wide+6,Tall)))continue;
  bool Full=false;for(TActorIterator<APawn> O(GetWorld());O&&!Full;++O)Full=FVector::Dist(O->GetActorLocation(),P)<150;for(TActorIterator<AHollow> O(GetWorld());O&&!Full;++O)Full=*O!=Z&&O->Health>0&&FVector::Dist(O->GetActorLocation(),P)<120;if(Full)continue;
  Z->SetActorLocation(P,false,nullptr,ETeleportType::TeleportPhysics);Z->Settle();Z->Rung=0;Z->ForceNetUpdate();return true;}
 return false;
}
void AField::Withdraw(AHollow* Z){
 NoteStuck(Z,5,true);if(Z->Kind==Titan){ChiefHealth=Z->Health;ChiefFull=Z->Full;Chief=nullptr;BossDue=true;BossIn=.5f;BossTries=0;}else if(Z->Horde&&Phase>0)Owed.Add({Z->Kind,Z->Health});Z->Destroy();
}
// ---- where they get stuck
// Written to the log and to Saved/Stuck/<district>.csv, so the places themselves can be put right.
void AField::NoteStuck(AHollow* Z,int32 Stage_,bool Freed){
 static const TCHAR* Ways[]={TEXT("none"),TEXT("nudge"),TEXT("hop"),TEXT("relocate"),TEXT("forced"),TEXT("withdrawn")};
 const int32 How=FMath::Clamp(Stage_,0,5);const FVector P=Freed?Z->Caught:Z->GetActorLocation();
 if(Freed){StuckFreed[How]++;Z->Noted=false;}
 else if(!Z->Noted){
  Z->Noted=true;
  StuckTimes++;Z->Caught=P;FStuckSpot* Spot=StuckSpots.FindByPredicate([&](const FStuckSpot& Q){return FVector::DistSquared(Q.P,P)<FMath::Square(250.);});
  if(Spot)Spot->Count++;else if(StuckSpots.Num()<400)StuckSpots.Add({P,1});
 }
 UE_LOG(LogTemp,Display,TEXT("%s map %d wave %d at (%.0f, %.0f, %.0f) kind %d mood %d %s %s"),Freed?TEXT("UNSTUCK"):TEXT("STUCK"),District,Wave,P.X,P.Y,P.Z,Z->Kind,int32(Z->Mood),Freed?TEXT("by"):TEXT("trying"),Ways[How]);
 const FString File=FPaths::ProjectSavedDir()/TEXT("Stuck")/FString::Printf(TEXT("%d.csv"),District);const int64 Size=IFileManager::Get().FileSize(*File);if(Size>1024*1024)return;
 FString Line=Size<=0?TEXT("time,wave,map,x,y,z,kind,mood,event,stage\n"):TEXT("");
 Line+=FString::Printf(TEXT("%s,%d,%d,%.0f,%.0f,%.0f,%d,%d,%s,%s\n"),*FDateTime::UtcNow().ToIso8601(),Wave,District,P.X,P.Y,P.Z,Z->Kind,int32(Z->Mood),Freed?TEXT("freed"):TEXT("stuck"),Ways[How]);
 FFileHelper::SaveStringToFile(Line,*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
}
void AField::StuckReport(){
 if(StuckTimes>0){
  UE_LOG(LogTemp,Display,TEXT("STUCK SUMMARY map %d: %d times, freed by nudge %d, hop %d, relocate %d, forced %d, withdrawn %d"),District,StuckTimes,StuckFreed[1],StuckFreed[2],StuckFreed[3],StuckFreed[4],StuckFreed[5]);
  StuckSpots.Sort([](const FStuckSpot& A,const FStuckSpot& B){return A.Count>B.Count;});
  for(int32 i=0;i<FMath::Min(8,StuckSpots.Num());i++)UE_LOG(LogTemp,Display,TEXT("STUCK SPOT %d times at (%.0f, %.0f, %.0f)"),StuckSpots[i].Count,StuckSpots[i].P.X,StuckSpots[i].P.Y,StuckSpots[i].P.Z);
 }
 StuckSpots.Reset();StuckNow=StuckTimes=0;for(int32& N:StuckFreed)N=0;
}
void AField::EndPlay(const EEndPlayReason::Type Why){StuckReport();Super::EndPlay(Why);}
void AField::Noise(const FVector& Point,float Loudness){if(HasAuthority())for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)Z->Hear(Point,Loudness);}
void AField::Killed(AHollow* Z){
 const bool Boss=Z->Heavy();Kills++;Combo=FMath::Min(5,Combo+1);Chain=4;
 Z->Worth=(Boss?500:100)*Combo*(Bonus>0?2:1);Points+=Z->Worth;if(Kills%12==0)Bonus=FMath::Max(Bonus,15.f);Heat=FMath::Min(1.2f,Heat+.02f);if(Z->Kind==Titan)ChiefFell(Z);MaybeDrop(Z);NightKilled(this,Z);
}
// ---- pacing
void AField::Direct(float D){
 // Heat is how hard the players are pressed right now; it decides when the next wave of a horde is fair.
 Heat=0;int32 Dead=0,Hunters=0,Held=0;AHollow* Oldest=nullptr;
 for(TActorIterator<AHollow> Z(GetWorld());Z;++Z){if(Z->Health<=0){Dead++;if(!Oldest||Z->Down>Oldest->Down)Oldest=*Z;}else{Hunters++;Held+=Z->Rung>0;}}StuckNow=Held;
 for(TActorIterator<ARunner> R(GetWorld());R;++R){
  if(!R->GetController())continue;int32 Near=0;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Active()&&FVector::DistSquared(Z->GetActorLocation(),R->GetActorLocation())<FMath::Square(750.))Near++;
  R->Stress=FMath::Clamp(R->Stress-.05f*D+Near*.018f*D,0.f,1.2f);Heat=FMath::Max(Heat,R->Life<=0?1.f:R->Stress+Near*.05f);
 }
 if(Dead>15&&Oldest&&Oldest->Down>3)Oldest->Destroy();
 if(Phase==1)HordeRemaining=Hunters+FMath::Max(0,HordeTarget()-Seed)+Owed.Num()+BossDue;
 Reinforce-=D;if(Phase!=0)Siege(D);
}
void AField::Siege(float D){
 if(Reinforce>0)return;
 int32 Alive=0;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Health>0)Alive++;
 const int32 Scale=Crowd();const bool Duel=Phase==1&&BossWave(Wave)&&(!LastStand_(this)||Chief);const int32 Cap=StoryCap(this,FMath::Min(52,HordeCap(Wave,Scale,Difficulty,Duel)*(Twist&TwistSwarm?23:20)/20));const float Hurry=30.f/(20+Scale); // fewer at once around a boss, and a larger crew is given less time between them
 if(Alive>=Cap||(Phase==1&&Seed>=HordeTarget()&&Owed.IsEmpty())){Reinforce=.3f;return;}
 TArray<ARunner*> Up;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->GetController())Up.Add(*R);if(Up.IsEmpty())return;
 ARunner* Target=Up[Seed%Up.Num()];
 if(PulseLeft<=0){
  // Let a struggling team breathe before the next push, but never for long.
  if(Heat>.9f&&Alive>6&&Relax<StoryRest(this)){Relax+=.5f;Reinforce=.5f;return;}
  if(Alive>Cap*.8f){Reinforce=.3f;return;}
  Relax=0;Misses=0;PulseLeft=FMath::RoundToInt((FMath::RandRange(7,10)+FMath::Min(12,2*Wave))/Hurry);PulseAngle=StoryFrom(this,Target,FMath::FRandRange(0.f,2*PI));
  Howl(Target->GetActorLocation()+FVector(FMath::Cos(PulseAngle),FMath::Sin(PulseAngle),.1)*3000);Reinforce=.6f;return;
 }
 FVector P;const double Out=Closest()*(District==6?1.9:1.8);FVector Around=Target->GetActorLocation();if(Seed%2&&StoryAstray(this))for(TActorIterator<AFolk> F(GetWorld());F;++F)if(F->Kin()){Around=F->GetActorLocation();break;} // nobody holds the roof: every other one comes there
 if(!FindSpawn(Around,Closest(),Out,Misses>5?-1:PulseAngle,P)){Misses++;Reinforce=.12f;return;}
 if(Misses>60)Misses=42; // the next one looks for a hidden place again first
 // One that had to be withdrawn comes back first, just as hurt as it was.
 if(Owed.Num()){const FOwed Back=Owed.Last();if(auto Z=Spawn(P,Back.Kind,Hunting,true)){Owed.Pop();Z->Health=Back.Health;PulseLeft--;Z->SetActorRotation((Target->GetActorLocation()-P).Rotation());}Reinforce=.3f;return;}
 const bool Boss=Wave>=4&&!Duel&&((Seed==4&&Wave%2==0)||Seed%29==28);const int32 Told=NightKind(this);
 if(auto Z=Spawn(P,Told>=0?Told:Boss?Brute:PickKind(true),Hunting,true)){NightSpawned(this,Z);Seed++;PulseLeft--;Z->SetActorRotation((Target->GetActorLocation()-P).Rotation());}
 Reinforce=PulseLeft>0?FMath::FRandRange(.08f,.35f)*Hurry:FMath::Max(.8f,FMath::FRandRange(2.f,3.5f)-.2f*Wave)*Hurry*(Phase==2?.5f:Duel?1.6f:1.f);
}
void AField::Fresh(){
 RollShop();NightFresh(this);
 if(Transit){LineCue=0;LineSaid=0;Towns=0;if(Train&&Train->Run)Train->Go(ERun::Away);if(District!=LineOrder[0]){District=LineOrder[0];OnDistrict();}} // a new night starts at the first stop
 StuckReport();Owed.Reset();ClearHazards();ClearDrops(this);Chief=nullptr;BossDue=false;BossIn=0;BossTries=ChiefHealth=ChiefFull=0;Extra=0;DropsLeft=0;Fury=0;
 TArray<AHollow*> Old;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)Old.Add(*Z);for(auto Z:Old)Z->Destroy();
 Wave=0;Clock=10;Phase=0;Points=0;Kills=0;Bonus=0;Combo=0;Chain=0;Seed=0;PulseLeft=0;Heat=0;Relax=0;Reinforce=0;HordeRemaining=0;Looted=0;Primed=false;
 int32 Index=0;for(TActorIterator<ARunner> P(GetWorld());P;++P){
  P->FeatFresh();
  P->Life=100;P->Personal=0;P->Shots=0;P->Hits=0;P->Headshots=0;P->Eliminations=0;P->Rank=0;P->Owned=FParse::Param(FCommandLine::Get(),TEXT("Loadout"))?61:5;P->Cash=0;P->XP=0;P->Perks=0;P->Mods=0;P->Forge=0;P->PerkRanks=P->Loads=P->Boons=P->BoonOffer=P->Streak=0;P->Sidearms=0;P->Tool=2;P->Clip=12;P->Rounds={0,0,12,6,40,30,0,0,0};P->TakeSidearm();P->Heat=P->Burnt=0;P->ReloadTime=0;P->Bleed=0;P->Aid=0;P->Helping=false;P->Immunity=3;P->Recovery=0;P->Shells=P->Owned&8?24:0;P->Carbine=P->Owned&32?120:0;P->Cells=P->Owned&16?16:0;P->Stress=0;
  P->SetActorLocation(FVector(-800,162*Index++,100),false,nullptr,ETeleportType::TeleportPhysics);P->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 }
}
