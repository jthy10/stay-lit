// Lobbed acid, acid pools, blasts and what they look like. Included by Ward.cpp before Director.inl.
// EEffect is in Infected.h. For callers:
// - Harm and ToSurvivors are what is really dealt: scale them for the difficulty before calling (HarmScale: .7, 1, 1.25, 1.55).
// - Entries may be put straight into Acids (P, Left, Radius, Harm for each half second); show those with FxFire, which burns for 7 s,
//   or for as many seconds as To is centimetres above At: Effect(FxFire,At,At+FVector(0,0,Left),Radius).
// - A negative Size on FxLob, FxSplash and FxPool means fire instead of acid. Lob does this by itself for the boss of district 5.
//   On FxMark it is the ring of the Foreman's following fire, which also licks at whoever stands in it.
// - Lob: a direct hit does Harm at the middle of Radius and 35% at its edge. With Pool it leaves acid of the same
//   radius for 7 s that does 30% of Harm twice a second. Overlapping pools do not add up. It bursts on the first wall it meets.
//   The game draws the lob, the splash and the pool itself, so do not call Effect for those.
// - Blast only hurts; call Effect for what it looks like. Patient Zero's acid is 165 cm and 15, a bloater 420 cm, 45 and 190.
// - Summon returns how many it could place: at most 38 alive, and 6+2*Wave (30 at most) called in each wave.
// - Effect: FxFire, FxSlam, FxShock and FxScream take a radius in Size and may be repeated about four times a second.
static constexpr float AcidStay=7;static constexpr int32 AcidMost=14;
// The cloud a bloater leaves, and the pace of someone with a chest full of it: 1, down to .6. The player and the server
// each work it out for themselves, and ApplyGait uses it for every gait, so it is gone exactly when the smoke is (Smoke.inl).
static void SmokeAt(AField* S,const FVector& P);static void SmokeGone(const AField* S);
static float Winded(const ARunner* R){return 1-.4f*FMath::SmoothStep(.12f,.75f,R->SmokeSeen);}
static void FeatBlast(ARunner* Who,int32 Kills,int32 Heavies,double Far); // in Feats.inl
static float HarmScale(const AField* S){static const float Skill[]={.7f,1,1.25f,1.55f};return Skill[FMath::Clamp(S->Difficulty,0,3)];}
// A boss sound from Pipeline/Maps/boss_sounds.py, one of its Takes at random, or an older one until it has been brought in.
namespace Night {FString BossSound(const TCHAR* Name,int32 Takes,const TCHAR* Else){const FString First=Takes?FString::Printf(TEXT("%s0"),Name):FString(Name);return !*MapHas(*First,TEXT(""))?FString(Else):Takes?FString::Printf(TEXT("%s%d"),Name,FMath::RandHelper(Takes)):First;}}
void AField::Effect_Implementation(uint8 Kind,FVector_NetQuantize At,FVector_NetQuantize To,float Size){
 if(Kind==FxBurst&&Phase<3)SmokeAt(this,At); // on every machine, so nobody has to be told about the cloud
 if(Hosting()||Phase>=3)return;auto F=AGunFX::Get(this);if(!F)return;F->Show(Kind,At,To,Size);
 const auto Play=[&](const TCHAR* Name,float Volume,float Pitch,float Range){if(auto W=MapSound(Name))UGameplayStatics::PlaySoundAtLocation(this,W,At,FRotator::ZeroRotator,Volume,Pitch,0,FAtmosphere::Spatial(this,Range));};
 const auto Flat=[&](const TCHAR* Name,float Volume,float Pitch){if(auto W=MapSound(Name))UGameplayStatics::PlaySound2D(this,W,Volume,Pitch);};
 const auto Shake=[&](double Range,float Most){if(!Lit::Calm())if(auto PC=GetWorld()->GetFirstPlayerController())if(auto P=Cast<ARunner>(PC->GetPawn()))P->Trauma=FMath::Min(1.f,P->Trauma+Most*FMath::Clamp(float(1.3-FVector::Dist(P->GetActorLocation(),At)/Range),0.f,1.f));};
 // The Motorman bellows down the tunnel before he calls, and the brakes of the whole line answer. Nobody else is heard that far.
 if(Kind==FxScream&&District==4&&IsValid(Chief)&&FVector::Dist2D(Chief->GetActorLocation(),At)<200)Play(*Night::BossSound(TEXT("MotorCall"),0,TEXT("MotorRoar0")),2.f,1.f,9000);
 if(Kind==FxShock&&District==4){Play(*Night::BossSound(TEXT("MotorArc"),2,TEXT("RailArc")),Size>1000?1.f:1.6f,1.f,4000);if(Size>1000)Play(*Night::BossSound(TEXT("MotorWave"),0,TEXT("MotorRing")),1.9f,FMath::FRandRange(.96f,1.04f),4500);}
 switch(Kind){
 case FxSplash:if(Size>0)Play(TEXT("StepWater1"),1.6f,.62f,2600);break;
 case FxBurst:Play(TEXT("StepWater3"),2.f,.45f,4000);Play(TEXT("Thunder0"),1.1f,1.5f,5000);Shake(1500,.7f);break;
 case FxScream:Shake(1800,.55f);break;
 case FxSlam:Play(TEXT("Thunder0"),1.6f,.8f,6000);Shake(FMath::Max(1800.,Size*3.),.95f);break;
 case FxNuke:if(Air.IsValid())Air->Flash=1;Flat(TEXT("Thunder0"),3.f,.7f);Flat(TEXT("Thunder1"),3.f,.8f);Shake(1e6,1);break;
 case FxShock:Shake(1200,.4f);break;
 case FxStrike:Shake(900,.75f);break;
 case FxMark:if(Size<0)for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&FVector::Dist2D(R->GetActorLocation(),At)<150&&FMath::Abs(R->GetActorLocation().Z-At.Z)<260)F->Blaze(R->GetActorLocation());break;
 case FxBlink:Shake(1100,.4f);break;
 case FxDark:if(Air.IsValid()){Air->Flash=1;Air->Dark=Size;}Flat(TEXT("Blackout"),1.5f,1.f);break; // To the last lamp, for Size seconds
 case FxChiefIn:if(Air.IsValid())Air->Flash=1;Flat(TEXT("Thunder1"),3.f,.7f);{ // each arrives with a sound of their own, by the boss who stands there
  int32 Who=District;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Kind==Titan&&FVector::Dist2D(Z->GetActorLocation(),At)<200){Who=Z->Variation;break;}
  const FString In=Night::BossSound(*FString::Printf(TEXT("BossIn%d"),Who),0,TEXT(""));if(!In.IsEmpty())Flat(*In,1.25f,1.f);else F->Cue(TEXT("Wreck"),1.3f,.45f);}
  Shake(1e6,.35f);break;
 case FxChiefDown:Flat(TEXT("Thunder1"),2.4f,1.f);Play(TEXT("TreeFall"),2.f,.7f,9000);Shake(4000,.9f);break;
 }
}
void AField::Lob(const FVector& From,const FVector& To,float Flight,float Radius,int32 Harm,bool Pool){
 if(!HasAuthority()||Lobs.Num()>=40)return;FLob L;L.From=From;L.To=To;L.Flight=FMath::Max(.15f,Flight);L.Radius=Radius;L.Harm=Harm;L.Pool=Pool;
 L.Fire=District==5&&IsValid(Chief)&&FVector::DistSquared(Chief->GetActorLocation(),From)<FMath::Square(600.);Lobs.Add(L);Effect(FxLob,From,To,L.Fire?-L.Flight:L.Flight);
}
void AField::Blast(const FVector& At,float Radius,int32 ToSurvivors,int32 ToInfected,ARunner* Who,AHollow* Skip){
 if(!HasAuthority()||Phase>=3||Radius<=0)return;
 const auto Open=[&](const FVector& Q){FHitResult H;for(double Up:{35.,-35.})if(!GetWorld()->LineTraceSingleByObjectType(H,At+FVector(0,0,25),Q+FVector(0,0,Up),FCollisionObjectQueryParams(ECC_WorldStatic)))return true;return false;};
 const auto Part=[&](double Gap){return FMath::Lerp(1.f,.35f,FMath::Clamp(float((Gap-60)/FMath::Max(1.f,Radius-60)),0.f,1.f));};
 if(ToSurvivors>0){TArray<ARunner*> All;for(TActorIterator<ARunner> R(GetWorld());R;++R)All.Add(*R);
  for(auto R:All){if(!R->GetController()||R->Life<=0||R->Immunity>0)continue;const double Gap=FVector::Dist(R->GetActorLocation(),At+FVector(0,0,60));if(Gap<Radius&&Open(R->GetActorLocation()))R->Hurt(FMath::Max(1,FMath::RoundToInt(ToSurvivors*Part(Gap))),At);}}
#ifdef BREAK_LINKED
 BreakBlast(this,At,Radius,Who); // red barrels near it
#endif
 if(ToInfected<=0)return;
 TArray<AHollow*> All;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(*Z!=Skip&&Z->Health>0&&FVector::DistSquared(Z->GetActorLocation(),At)<FMath::Square(double(Radius)))All.Add(*Z);
 int32 Fell=0,Heavies=0;double Far=0;
 for(auto Z:All){
  if(!IsValid(Z)||Z->Health<=0||!Open(Z->GetActorLocation()))continue;const FVector Way=Z->GetActorLocation()-At;
  Z->Bane=Who;Z->Hit(FMath::Max(1,FMath::RoundToInt(ToInfected*(Z->Kind==Bloater?1.6f:1.f)*Part(Way.Size()))),(Way.GetSafeNormal2D()+FVector(0,0,.5)).GetSafeNormal());
  if(Z->Health<=0&&Who){Who->Credit(Z,false);Fell++;Heavies+=Z->Heavy();Far=FMath::Max(Far,FVector::Dist(Who->GetActorLocation(),Z->GetActorLocation()));}
 }
 if(Fell){Who->XP+=10*Fell;Who->Award(10*Fell,0,0);FeatBlast(Who,Fell,Heavies,Far);}
}
void AField::StepHazards(float D){
 for(int32 i=Fuses.Num()-1;i>=0;i--){
  if((Fuses[i].Left-=D)>0)continue;const FFuse Q=Fuses[i];Fuses.RemoveAt(i); // new fuses go on the end and wait for the next frame
  Effect(FxBurst,Q.P,Q.P,420);Blast(Q.P,420,FMath::RoundToInt(45*HarmScale(this)),190,Q.Who.Get(),Q.From.Get());
 }
 for(int32 i=Lobs.Num()-1;i>=0;i--){
  FLob& L=Lobs[i];const FVector A=LobPoint(L.From,L.To,L.Age/L.Flight);L.Age+=D;const float T=FMath::Min(1.f,L.Age/L.Flight);const FVector B=LobPoint(L.From,L.To,T);
  FHitResult H;const bool Met=GetWorld()->LineTraceSingleByObjectType(H,A,B,FCollisionObjectQueryParams(ECC_WorldStatic));if(!Met&&T<1)continue;
  const FLob Was=L;Lobs.RemoveAt(i);const FVector P=Met?H.ImpactPoint+H.ImpactNormal*8:B;
  Effect(FxSplash,P,P,Was.Fire?-Was.Radius:Was.Radius);Blast(P,Was.Radius,Was.Harm,0,nullptr);
  if(Was.Pool&&GetWorld()->LineTraceSingleByObjectType(H,P+FVector(0,0,20),P-FVector(0,0,420),FCollisionObjectQueryParams(ECC_WorldStatic))&&H.ImpactNormal.Z>.6){
   if(Acids.Num()>=AcidMost)Acids.RemoveAt(0);FAcid Q;Q.P=H.ImpactPoint;Q.Left=AcidStay;Q.Radius=Was.Radius;Q.Harm=FMath::Max(1,FMath::RoundToInt(Was.Harm*.3f));Acids.Add(Q);Effect(FxPool,Q.P,Q.P,Was.Fire?-Q.Radius:Q.Radius);
  }
 }
 if(Acids.IsEmpty())return;
 for(int32 i=Acids.Num()-1;i>=0;i--)if((Acids[i].Left-=D)<=0)Acids.RemoveAt(i);
 if((AcidClock-=D)>0)return;AcidClock=.5f;
 for(TActorIterator<ARunner> R(GetWorld());R;++R){
  if(!R->GetController()||R->Life<=0||R->Immunity>0)continue;const FVector Sole=R->GetActorLocation()-FVector(0,0,R->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());int32 Worst=0;FVector From=Sole;
  for(const auto& Q:Acids)if(FVector::Dist2D(Q.P,Sole)<Q.Radius&&FMath::Abs(Q.P.Z-Sole.Z)<70&&Q.Harm>Worst){Worst=Q.Harm;From=Q.P;}
  if(Worst)R->Hurt(Worst,From);
 }
}
void AField::ClearHazards(){Lobs.Reset();Acids.Reset();Fuses.Reset();AcidClock=0;SmokeGone(this);}
int32 AField::Summon(const FVector& Near,int32 Count){
 if(!HasAuthority()||Phase>=3)return 0;
 int32 Alive=0,Made=0;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)Alive+=Z->Health>0;
 ARunner* Target=nullptr;double Best=1e18;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController()&&R->Life>0){const double G=FVector::DistSquared(R->GetActorLocation(),Near);if(G<Best){Best=G;Target=*R;}}
 if(!Target)return 0;const int32 Most=FMath::Min(30,6+2*Wave);const FVector To=Near-Target->GetActorLocation();const float Side=FMath::Atan2(float(To.Y),float(To.X));
 // The Motorman's whistle carries down the line: his come running out of the tunnels, wherever one is hidden enough.
 const bool Whistle=District==4&&IsValid(Chief)&&Chief->Trick==Calling;TArray<FVector> Line;
 if(Whistle)for(const auto& E:Entries)if(E.Z<60&&(E.X>3300||E.X<-3300&&E.Y>750||E.X>800&&E.Y<-2600)&&FVector::Dist2D(E,Target->GetActorLocation())<5200)Line.Add(E);
 const auto Down=[&](FVector& P){
  const auto& Cost=TownNav->Route(Target,Target->GetActorLocation()-FVector(0,0,90),GetWorld()->GetTimeSeconds());
  for(int32 Try=0;Try<8&&Line.Num();Try++){
   const int32 C=TownNav->Find(Line[FMath::RandHelper(Line.Num())]+FVector(FMath::FRandRange(-160.f,160.f),FMath::FRandRange(-120.f,120.f),0),2,80);if(C<0||Cost[C]==FTownNav::Far)continue;
   const FVector At=TownNav->Point(C);FHitResult H;if(!GetWorld()->LineTraceSingleByObjectType(H,At+FVector(0,0,60),At-FVector(0,0,60),FCollisionObjectQueryParams(ECC_WorldStatic))||H.ImpactNormal.Z<.65||H.bStartPenetrating)continue;
   if(GetWorld()->OverlapBlockingTestByChannel(H.ImpactPoint+FVector(0,0,95),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(35,87))||!Unseen(H.ImpactPoint,Closest()))continue;P=H.ImpactPoint;return true;}
  return false;};
 for(int32 i=0;i<Count&&Alive<38&&Extra<Most;i++){
  FVector P;bool Found=Whistle&&Down(P);if(Whistle)UE_LOG(LogTemp,Display,TEXT("BOSS whistle: %s %s, %d mouths near"),Found?TEXT("tunnel"):TEXT("elsewhere"),Found?*P.ToCompactString():TEXT(""),Line.Num());
  for(int32 Try=0;Try<4&&!Found;Try++)Found=FindSpawn(Target->GetActorLocation(),Closest(),Closest()*1.8,Try<2?Side:-1.f,P);if(!Found)continue;
  const float Roll=FMath::FRand()+(Whistle?.3f:0);if(auto Z=Spawn(P,Roll<.45f?Jogger:(Roll<.7f||Whistle)&&Wave>=2?Sprinter:Walker,Hunting,true)){Z->SetActorRotation((Target->GetActorLocation()-P).Rotation());Alive++;Made++;Extra++;}
 }
 if(Made)Howl(Near);return Made;
}
// ---- -SpecialTest: each special in turn against a survivor who stands still. Runs without a screen in about 40 s.
void AField::SpecialTest(ARunner* P,float D){
 static int32 Turn=0,Bad=0,Mark=0,Had=0;static float Time=0;static bool Seen=false;static TArray<TWeakObjectPtr<AHollow>> Mine;if(Turn<0)return;
 const auto Check=[&](const TCHAR* What,bool Good){Bad+=!Good;UE_LOG(LogTemp,Display,TEXT("SPECIAL %s %s"),Good?TEXT("PASS"):TEXT("FAIL"),What);};
 const auto Next=[&]{for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)Z->Destroy();ClearHazards();Mine.Reset();P->Life=100;Extra=0;Seen=false;Time=0;Turn++;};
 // Somewhere on foot with a clear view of the survivor, about Want away.
 const auto Place=[&](double Want){const FVector Me=P->GetActorLocation();for(double R:{Want,Want*.8,Want*1.2})for(int32 i=0;i<24;i++){
   FVector Q=Me+FRotator(0,i*15.f,0).Vector()*R;FHitResult H;if(!GetWorld()->LineTraceSingleByObjectType(H,Q+FVector(0,0,60),Q-FVector(0,0,300),FCollisionObjectQueryParams(ECC_WorldStatic))||H.ImpactNormal.Z<.8)continue;Q=H.ImpactPoint;
   if(FMath::Abs(Q.Z-(Me.Z-90))>90||GetWorld()->LineTraceSingleByObjectType(H,Q+FVector(0,0,150),Me+FVector(0,0,50),FCollisionObjectQueryParams(ECC_WorldStatic))||GetWorld()->OverlapBlockingTestByChannel(Q+FVector(0,0,95),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(38,87)))continue;return Q;}
  UE_LOG(LogTemp,Display,TEXT("SPECIAL no clear place %.0f away"),Want);return Me+FVector(Want,0,-90);};
 const auto Put=[&](const FVector& At,int32 Kind){auto Z=Spawn(At,Kind,Hunting,true);if(Z){Z->Prey=P;Z->TrickCool=.2f;Z->SetActorRotation(FRotator(0,(P->GetActorLocation()-At).Rotation().Yaw,0));Mine.Add(Z);}return Z;};
 const auto Count=[&]{int32 N=0;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)N+=Z->Health>0;return N;};
 Phase=0;Clock=90;Wave=FMath::Max(Wave,5);P->Immunity=0;P->Recovery=0;const bool First=Time==0;Time+=D;
 switch(Turn){
 case 0:Next();break;
 case 1:if(First)Lob(P->GetActorLocation()+FVector(0,0,170),P->GetActorLocation()-FVector(0,0,80),.5f,170,16,true);
  if(Acids.Num()){Check(TEXT("a lob lands and harms"),P->Life<100);P->Life=100;Time=0;Turn=2;}else if(Time>2){Check(TEXT("a lob leaves a pool"),false);Next();Turn=3;}break;
 case 2:if(!Seen&&Time>1.2f){Seen=true;Check(TEXT("the pool harms"),P->Life<100&&P->Life>60);}P->Life=FMath::Max(P->Life,50);
  if(Acids.IsEmpty()&&!Had){Had=1;P->Life=100;Mark=int32(Time*10);}if(Had&&Time*10>Mark+10){Check(TEXT("the pool runs out"),P->Life==100);Had=0;Next();}else if(Time>11){Check(TEXT("the pool runs out"),false);Had=0;Next();}break;
 case 3:Next();break;
 case 4:if(First){Put(Place(900),Screamer);}if(Count()>1){Check(TEXT("a scream calls more in"),true);Next();}else if(Time>7){Check(TEXT("a scream calls more in"),false);Next();}break;
 case 5:if(First)Put(Place(900),Screamer);
  if(!Seen&&Mine.Num()&&Mine[0].IsValid()&&Mine[0]->Trick==Calling){Seen=true;Time=1;Mine[0]->Hit(60,FVector::ForwardVector);}
  if(Seen&&Time>3.5f){Check(TEXT("a broken scream calls nobody"),Count()==1);Next();}else if(Time>8){Check(TEXT("a screamer screams"),false);Next();}break;
 case 6:if(First){const FVector Q=Place(1000);auto B=Put(Q,Bloater);Put(Q+FVector(0,90,0),Walker);Put(Q-FVector(0,90,0),Walker);Mark=P->Eliminations;if(B){B->Bane=P;B->Hit(9999,FVector::ForwardVector);}}
  if(Time>1){int32 Dead=0;for(int32 i=1;i<Mine.Num();i++)Dead+=!Mine[i].IsValid()||Mine[i]->Health<=0;Check(TEXT("a dead bloater takes others along"),Dead>0);Check(TEXT("the shooter is paid for them"),P->Eliminations-Mark==Dead);Check(TEXT("a far burst spares the survivor"),P->Life==100);Next();}break;
 case 7:if(First){const FVector Q=Place(1000);for(int32 i=0;i<4;i++)Put(Q+FVector(0,(i-1.5)*85,0),Bloater);Mark=P->Eliminations;if(Mine.Num()&&Mine[0].IsValid()){Mine[0]->Bane=P;Mine[0]->Hit(9999,FVector::ForwardVector);}}
  if(Time>3){Check(TEXT("a chain of bursts ends"),Fuses.IsEmpty());Check(TEXT("the chain spreads"),P->Eliminations-Mark>=1);Next();}break;
 case 8:if(First)Put(Place(420),Bloater);if(P->Life<100||Time>8){Check(TEXT("a bloater bursts beside its prey"),P->Life<100&&Mine.Num()&&(!Mine[0].IsValid()||Mine[0]->Health<=0));Next();}break;
 default:UE_LOG(LogTemp,Display,TEXT("SPECIAL TEST done, %d failed"),Bad);Turn=-1;Wave=0;Clock=10;
 }
}
