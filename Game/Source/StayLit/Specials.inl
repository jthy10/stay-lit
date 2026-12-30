// Spitter, screamer and bloater. Included by Infected.cpp. Titans are passed on to Bosses.inl.
// Spitter: holds 3.5 to 16 m away while it can see its prey and lobs acid every 3 to 4.5 s.
// Screamer: stops for 1.8 s and calls in 3 to 5 more unless it is hurt by 40 or staggered first.
// Bloater: swells for .9 s within 2.6 m and bursts; it also bursts whenever it dies.
static constexpr float SpitTime=.8f,CallTime=1.8f,SwellTime=.9f,HasteTime=6;
void AHollow::Tricked(){
 TrickSeen=0;if(Kind==Titan)return;auto F=AGunFX::Get(this);if(!F)return;
 const FVector Mouth=GetActorLocation()+FVector(0,0,70);
 if(Trick==Spitting){F->At(F->Vary(TEXT("Feed"),3),Mouth,1.3f,.62f);F->At(F->Vary(TEXT("Alert"),4),Mouth,.7f,.8f);Voice=4;}
 else if(Trick==Calling){F->At(TEXT("HordeCall"),Mouth,1.1f,1.55f,2);F->At(F->Vary(TEXT("Alert"),4),Mouth,1.4f,1.5f,2);Voice=6;}
 else if(Trick==Swelling){F->At(F->Vary(TEXT("Pain"),3),Mouth,1.3f,.55f);F->At(F->Vary(TEXT("Feed"),3),Mouth,1.2f,.45f);Voice=6;}
}
bool AHollow::SpecialStep(float D,AField* S){
 if(Kind==Titan)return TitanStep(D,S);
 TrickCool-=D;const auto Set=[&](uint8 Next){if(Trick==Next)return;Trick=Next;Tricked();ForceNetUpdate();};
 auto Hunted=Cast<ARunner>(Prey.Get());
 // Knocked about, climbing, falling or without prey: whatever it was about to do is off.
 if(Climbing||Ledge||Mood!=Hunting||!Hunted||Hunted->Life<=0){if(Trick!=NoTrick){Set(NoTrick);TrickCool=FMath::Max(TrickCool,Kind==Screamer?7.f:2.f);}return false;}
 const FVector Pos=GetActorLocation(),To=Hunted->GetActorLocation()-Pos;const double Gap=To.Size2D();const bool View=Lost<.3f;
 // Stands its ground for this frame. Standing on purpose is not being stuck.
 const auto Stay=[&](float Rate,float Speed=0){
  Cool-=D;Hold-=D;Age+=D;Shock=FMath::Max(0.f,Shock-70*D);Idle=Laps=0;Anchor=Pos;Stuck=0;Steer=0;
  SetActorRotation(FMath::RInterpTo(GetActorRotation(),FRotator(0,To.Rotation().Yaw,0),D,Rate));Walk(Speed>0?To.GetSafeNormal2D():FVector::ZeroVector,Speed,D,S);return true;};
 if(Kind==Spitter){
  if(Trick==Spitting){
   if((TrickFor-=D)>.18f)TrickAt=Hunted->GetActorLocation()-FVector(0,0,80)+(Hunted->GetVelocity()*FVector(1,1,0)).GetClampedToMaxSize(520)*.4;
   if(TrickFor<=0){
    static const float Skill[]={.7f,1,1.25f,1.55f};const FVector From=SkullPoint()+GetActorForwardVector()*14;S->Lob(From,TrickAt,FMath::Clamp(float(FVector::Dist(From,TrickAt))/1150,.5f,1.5f),170,FMath::RoundToInt(16*Skill[FMath::Clamp(S->Difficulty,0,3)]),true);
    Set(NoTrick);TrickCool=FMath::FRandRange(3.f,4.5f);
   }
   return Stay(7);
  }
  if(View&&TrickCool<=0&&Gap>250&&Gap<1750){Set(Spitting);TrickFor=SpitTime;return Stay(7);}
  // The last few come to you, so a wave never waits for one that keeps its distance.
  if(View&&Gap>350&&Gap<1600&&(S->Phase!=1||S->HordeRemaining>3))return Stay(5);
  return false;
 }
 if(Kind==Screamer){
  if(Trick==Calling){
   if(Health<TrickStep-40){Set(NoTrick);TrickCool=7;if(!(Limbs&Legless))Become(Staggered,.7f);return false;}
   if((TrickFor-=D)<=0){
    Set(NoTrick);TrickCool=FMath::FRandRange(15.f,21.f);S->Effect(FxScream,SkullPoint(),Pos,900);
    const float Until=GetWorld()->GetTimeSeconds()+HasteTime;for(TActorIterator<AHollow> O(GetWorld());O;++O)if(O->Health>0&&*O!=this&&FVector::DistSquared(O->GetActorLocation(),Pos)<FMath::Square(1500.)){O->Haste=Until;O->Rouse(Hunted->GetActorLocation(),true);}
    S->Summon(Pos,FMath::RandRange(3,5));
   }
   return Stay(5);
  }
  if(View&&TrickCool<=0&&Gap>180&&Gap<2600){Set(Calling);TrickFor=CallTime;TrickStep=Health;return Stay(6);}
  return false;
 }
 if(Kind==Bloater){
  if(Trick==Swelling){
   if((TrickFor-=D)<=0){Bane=nullptr;Hit(Health+1,FVector::UpVector);return true;}
   return Stay(5,Gap>120?55.f:0.f);
  }
  if(Gap<260&&FMath::Abs(To.Z)<170&&Clear(Hunted->GetActorLocation())){Set(Swelling);TrickFor=SwellTime;return Stay(5);}
 }
 return false;
}
void AHollow::SpecialDress(){
 if(Kind==Titan){TitanDress();return;}
 const auto Rig=FRig::For(Mesh->GetSkeletalMeshAsset());const float Size=(Kind==Bloater?1.17f:Kind==Screamer?1.09f:.98f)+.03f*Bias;
 Mesh->SetWorldScale3D(FVector(Size));Leg=(Rig?Rig->Leg:80)*Size;Reach=Size;Pace=FMath::Clamp(Targets[Kind]*(1+.08f*Bias)/Natural(Gait[1]),.6f,1.65f);
 Lean=Kind==Spitter?19.f:Kind==Bloater?-7.f:4.f;
 const FLinearColor Skin=Kind==Spitter?FLinearColor(.50f,.92f,.30f):Kind==Screamer?FLinearColor(1.25f,1.28f,1.34f):FLinearColor(.88f,.86f,.38f);
 const FLinearColor Cloth=Kind==Spitter?FLinearColor(.20f,.30f,.14f):Kind==Screamer?FLinearColor(.95f,.95f,1):FLinearColor(.34f,.33f,.16f);
 for(auto M:Skins){M->SetVectorParameterValue(TEXT("Flesh"),Skin);M->SetVectorParameterValue(TEXT("Cloth"),Cloth);M->SetScalarParameterValue(TEXT("Gore"),Kind==Bloater?.75f:Kind==Screamer?.35f:1.f);}
 if(auto A=Cast<UInfectedAnim>(Mesh->GetAnimInstance())){A->Want.Girth=Kind==Bloater?1.62f:Kind==Screamer?.74f:.96f;A->Want.Limbs=Kind==Bloater?1.3f:Kind==Screamer?.76f:.9f;}
}
void AHollow::SpecialLook(float D){
 TrickSeen+=D;if(Kind==Titan){TitanLook(D);return;}
 auto A=Cast<UInfectedAnim>(Mesh->GetAnimInstance());if(!A)return;auto& W=A->Want;
 if(Kind==Bloater)W.Girth=Trick==Swelling?1.62f+.55f*FMath::Min(1.f,TrickSeen/SwellTime)+.05f*FMath::Sin(TrickSeen*38):1.62f+.03f*FMath::Sin(Twitch+GetWorld()->GetTimeSeconds()*2.6f);
 if(Trick==Calling){W.Jaw=1.5f;W.Skull=FQuat4f::Slerp(W.Skull,FRotator3f(24+3*FMath::Sin(TrickSeen*47),4*FMath::Sin(TrickSeen*39),0).Quaternion(),.6f);}
 else if(Trick==Spitting)W.Jaw=1.35f;
 // Only the few lights nearest the camera are ever lit, see AGunFX::Glimmer.
 auto F=AGunFX::Get(this);if(!F)return;const auto PC=GetWorld()->GetFirstPlayerController();if(!PC||!PC->PlayerCameraManager||FVector::DistSquared(PC->PlayerCameraManager->GetCameraLocation(),Seen)>FMath::Square(3000.))return;
 const FVector Mouth=SkullPoint()+GetActorForwardVector()*16;
 if(Kind==Spitter){
  const float K=Trick==Spitting?FMath::Min(1.f,TrickSeen/SpitTime):0;F->Glimmer(Mouth-FVector(0,0,9),FLinearColor(.25f,1,.08f),70+900*K,160+260*K);
  if(K>0&&FMath::FRand()<D*26)F->Drool(Mouth,K);
 }else if(Kind==Bloater){const float K=Trick==Swelling?.5f+.5f*FMath::Sin(TrickSeen*TrickSeen*30):0;F->Glimmer(Chest()+GetActorForwardVector()*38,FLinearColor(.75f,.9f,.10f),60+1100*K*(Trick==Swelling),190+200*K);}
 else if(Trick==Calling)F->Glimmer(Mouth,FLinearColor(.75f,.86f,1),260+160*FMath::Sin(TrickSeen*44),420);
}
void AHollow::SpecialDeath(AField* S){
 Trick=NoTrick;if(Kind==Titan){TitanDeath(S);return;}
 // Lit now, burst a moment later from StepHazards, so a row of bloaters goes off one after another and never inside another blast.
 if(Kind==Bloater)S->Fuses.Add({GetActorLocation(),.1f,Bane,this});
}
