// Elites: ordinary infected with one thing more to deal with. Included by Infected.cpp after Bosses.inl. The director sets Elite right after
// Spawn; everything else happens here, on the first frame that sees it. Not for screamers, bloaters or bosses. Each is worth three.
//   Plated    steel on the chest and head turns bullets until it breaks. The legs, the back and explosions are open all along.
//   Blazing   leaves fire where it walks and one last pool of it where it falls. Shoot it from afar and do not follow it.
//   Charged   crackles for half a second when someone is near, then shocks them and whoever stands by them. Keep your distance, or apart.
//   Leech     heals every other infected near it, shown by the threads. It goes first.
// Stance: Plated, one for a broken chest plate and two for a broken helmet. Charged, one while it is about to go off.
static constexpr float FlameStep=130,ShockWait=.5f,ShockRest=1.7f,ShockWide=230,ShockHop=280,LeechWide=520;
void AHollow::Marked(){} // see EliteTick: the body may not be there yet when this arrives
static FLinearColor EliteTone(uint8 E){return E==EliteBlazing?FLinearColor(1,.36f,.06f):E==EliteCharged?FLinearColor(.22f,.55f,1):E==EliteLeech?FLinearColor(.62f,.12f,1):FLinearColor(.80f,.90f,1);}
bool FBossKit::Covered(const AHollow* Z,uint8 Slot,const FVector& Way){
 if(Slot==SHead)return !(Z->Stance&2);return Slot<=SClavicleR&&Slot!=SArmL&&Slot!=SForearmL&&Slot!=SHandL&&!(Z->Stance&1)&&(Way.GetSafeNormal2D()|Z->GetActorForwardVector())<.2;
}
bool FBossKit::Armoured(AHollow* Z,uint8 Slot,const FVector& Way,float Damage){
 if(!Covered(Z,Slot,Way))return false;const int32 k=Slot==SHead;float& Left=Of(Z).Plate[k];if((Left-=Damage)<=0){Z->Stance|=k?2:1;Z->ForceNetUpdate();}return true;
}
void FBossKit::Clang(AHollow* Z,uint8 Slot,const FVector& Way){
 auto F=AGunFX::Get(Z);if(!F||!Covered(Z,Slot,Way))return;const FVector P=Slot==SHead?Z->SkullPoint():Z->Mesh->GetBoneLocation(Z->Mesh->GetBoneName(FRig::For(Z->Mesh->GetSkeletalMeshAsset())->Bone[SSpine2])),At=P-Way*18;
 F->At(F->Vary(TEXT("HitMetal"),2),At,1.3f,Any(1.05f,1.3f),1);for(int32 i=0;i<7;i++){AGunFX::FMote M;M.P=At;M.V=(-Way+FMath::VRand()*.9).GetSafeNormal()*Any(160,480);M.Life=Any(.12f,.32f);M.Size=Any(.2f,.45f);M.Fall=700;M.Drag=1.5f;M.Streak=true;M.C=FColor(255,215,140,255);F->Emit(AGunFX::Spark,M);}
}
void FBossKit::EliteDress(AHollow* Z){
 FMind& M=Of(Z);M.Dressed=true;static const float More[]={1,1,1.5f,1.5f,1.8f};
 if(Z->HasAuthority()){Z->Health=FMath::RoundToInt(Z->Health*More[Z->Elite]);Z->Full=FMath::RoundToInt(Z->Full*More[Z->Elite]);M.Plate[0]=Z->Full*.9f;M.Plate[1]=Z->Full*.6f;Z->ForceNetUpdate();}
 if(Hosting())return;const auto Add=[&](int32 k,USceneComponent* C){if(C)M.Parts[k].Add(C);};const FLinearColor T=EliteTone(Z->Elite);const FColor Lit=FLinearColor(T.R*.8f,T.G*.8f,T.B*.8f).ToFColor(false);
 FRandomStream R(Z->Variation*7+Z->Elite);const auto Sac=[&](FGear& G,const FVector& C,const FVector& Out,float S){ // a lump standing out of the body
  const FVector Up=FMath::Abs(Out.Z)>.9?FVector::ForwardVector:FVector::UpVector,A=FVector::CrossProduct(Out,Up).GetSafeNormal(),B=FVector::CrossProduct(A,Out);const auto P=[&](int32 i,int32 k){const float Q=2*PI*i/8,V=k*PI*.5f/3;return C+(A*FMath::Cos(Q)+B*FMath::Sin(Q))*S*FMath::Cos(V)+Out*S*FMath::Sin(V);};
  for(int32 k=0;k<3;k++)for(int32 i=0;i<8;i++)G.Quad(P(i,k),P(i+1,k),P(i+1,k+1),P(i,k+1),Lit);};
 switch(Z->Elite){
 case ElitePlated:{
  const FColor Steel(40,43,47),Dark(13,14,16);
  {FGear G;G.Plate(22,23.5f,-82,82,-21,13,.04f,1.2f,Steel);G.Plate(23.4f,24.9f,-60,60,-4,-1,0,.7f,Dark);G.Plate(23.2f,24.7f,-60,60,8,10.5f,0,.7f,Dark);for(const int32 s:{-1,1}){G.Block(FVector(2,s*21,12),FVector(15,9,3),Steel);for(const float H:{-15.f,3.f})G.Block(FVector(22.6,s*9,H),FVector(1.2,1.6,1.6),Dark);}Add(0,G.Hang(Z,SSpine2,Solid,FVector::ZeroVector));}
  {FGear G;G.Plate(13.8f,11.6f,-180,180,-3,17,.03f,.9f,Steel);G.Plate(12.6f,10.6f,-180,180,16.5f,21,.12f,.9f,Dark);G.Block(FVector(3,0,20.5),FVector(17,15,1.4),Steel);G.Block(FVector(15.2,0,8.4),FVector(1.8,16,5),Dark);Add(1,G.Hang(Z,SHead,Solid,FVector(0,0,8)));}
  {FGear G;G.Block(FVector(16.4,0,8.4),FVector(.8,13.5,2),Lit);Add(1,G.Hang(Z,SHead,Glow,FVector(0,0,8)));}break;}
 case EliteCharged:{
  FGear G;for(int32 i=0;i<6;i++)G.Block(FVector(-14.5,0,-16+i*6.4),FVector(4,3.2,2.6),Lit);for(const int32 s:{-1,1}){G.Block(FVector(13.6,s*6.5,6),FVector(1,2.4,8),Lit);G.Block(FVector(0,s*19,12.5),FVector(5,5,2.4),Lit);}Add(1,G.Hang(Z,SSpine2,Glow,FVector::ZeroVector));
  EyesOn(Z,Lit);break;}
 case EliteLeech:{
  FGear G;for(int32 i=0;i<9;i++){const float A=R.FRandRange(-2.2f,2.2f),H=R.FRandRange(-14,12);const FVector Out(FMath::Cos(A),FMath::Sin(A),0);Sac(G,FVector(Out.X*12.5,Out.Y*15,H),Out,R.FRandRange(3,6.2f));}Sac(G,FVector(-12,-6,8),FVector(-.9,-.2,.3).GetSafeNormal(),9);Sac(G,FVector(-12,7,0),FVector(-.9,.3,.1).GetSafeNormal(),7.5f);Add(1,G.Hang(Z,SSpine2,Glow,FVector::ZeroVector));
  EyesOn(Z,Lit);break;}
 case EliteBlazing:{
  EyesOn(Z,Lit);break;}
 }
 const FLinearColor Flesh=Z->Elite==EliteBlazing?FLinearColor(.10f,.055f,.04f):Z->Elite==EliteCharged?FLinearColor(.46f,.58f,.80f):Z->Elite==EliteLeech?FLinearColor(.62f,.44f,.74f):FLinearColor(.70f,.72f,.74f),Cloth=Z->Elite==EliteBlazing?FLinearColor(.05f,.04f,.035f):Z->Elite==EliteCharged?FLinearColor(.12f,.18f,.30f):Z->Elite==EliteLeech?FLinearColor(.18f,.10f,.22f):FLinearColor(.24f,.25f,.26f);
 for(auto K:Z->Skins){K->SetVectorParameterValue(TEXT("Flesh"),Flesh);K->SetVectorParameterValue(TEXT("Cloth"),Cloth);}
}
void FBossKit::EliteStruck(AHollow* Z,ARunner* R,AField*){if(Z->Elite==EliteCharged&&R->Life>0)R->Shaken=FMath::Max(R->Shaken,.8f);}
void FBossKit::EliteTick(AHollow* Z,float D,AField* S){
 if(Z->Elite>=EliteCount||!Z->Mesh->GetSkeletalMeshAsset())return;FMind& M=Of(Z);if(!M.Dressed)EliteDress(Z);
 const float Skill=TitanHarm[FMath::Clamp(S->Difficulty,0,3)];const FVector Pos=Z->GetActorLocation();const bool Low=Z->Kind==Crawler||Z->Limbs&Legless;const FVector Chest_=Z->Chest();
 if(Z->HasAuthority())switch(Z->Elite){
 case EliteBlazing:{
  const FVector F=Z->Feet();if(Z->Fall!=0||Z->Climbing||FVector::DistSquared2D(F,M.Was)<FMath::Square(double(FlameStep)))break;M.Was=F;int32 Lit=0;for(const auto& A:S->Acids)Lit+=A.Left<=4.f;if(Lit>=10)break;
  AField::FAcid A;A.P=F;A.Left=3;A.Radius=70;A.Harm=FMath::Max(1,FMath::RoundToInt(4*Skill));S->Acids.Add(A);S->Effect(FxFire,F,F+FVector(0,0,3),70);break;}
 case EliteCharged:{
  M.Charge-=D;const bool Able=Z->Mood>=Hunting&&Z->Mood!=Staggered&&Z->Mood!=Rising;if(Z->Stance&&!Able){Z->Stance=0;M.Charge=ShockRest;break;} // knocked about, it loses the charge
  TArray<ARunner*> Near;for(TActorIterator<ARunner> R(Z->GetWorld());R;++R)if(Up(*R)&&FVector::Dist(R->GetActorLocation(),Pos)<ShockWide&&Z->Clear(R->GetActorLocation()))Near.Add(*R);
  if(!Z->Stance){if(Able&&M.Charge<=0&&Near.Num()){Z->Stance=1;M.Charge=ShockWait;Z->ForceNetUpdate();}break;}
  if(M.Charge>0)break;Z->Stance=0;M.Charge=ShockRest;Z->ForceNetUpdate();TSet<ARunner*> Done;
  const auto Zap=[&](ARunner* R,int32 Harm){if(Done.Contains(R)||R->Immunity>0)return;Done.Add(R);R->Shaken=FMath::Max(R->Shaken,.8f);R->Hurt(FMath::RoundToInt(Harm*Skill),Pos);};
  for(auto R:Near)Zap(R,12);TArray<ARunner*> Hop;for(TActorIterator<ARunner> R(Z->GetWorld());R;++R)if(Up(*R)&&!Done.Contains(*R))for(auto O:Near)if(FVector::Dist(O->GetActorLocation(),R->GetActorLocation())<ShockHop){Hop.AddUnique(*R);break;}for(auto R:Hop)Zap(R,8);break;}
 case EliteLeech:
  if((M.Heal-=D)>0||Z->Mood==Staggered||Z->Mood==Lying)break;M.Heal=.5f;for(TActorIterator<AHollow> O(Z->GetWorld());O;++O)if(*O!=Z&&O->Health>0&&O->Kind!=Titan&&O->Full>0&&O->Health<O->Full&&FVector::Dist(O->GetActorLocation(),Pos)<LeechWide){O->Health=FMath::Min(O->Full,O->Health+FMath::Max(3,O->Full*8/100));}break;
 }
 // ---- on screen
 auto F=AGunFX::Get(Z);if(!F)return;const double Far=Eye(Z);const float Now=Z->GetWorld()->GetTimeSeconds()+Z->Twitch;const FLinearColor T=EliteTone(Z->Elite);const float Away=FMath::Clamp(float(Far-1000)/2000,0.f,1.f);
 if(M.Shown!=Z->Stance){const uint8 Was=M.Shown,Is=Z->Stance;M.Shown=Is;
  if(Z->Elite==ElitePlated)for(int32 k=0;k<2;k++)if((Is&~Was)&(1<<k)){for(auto& P:M.Parts[k])if(auto C=P.Get())C->SetVisibility(false);const FVector At=k?Z->SkullPoint():Chest_;F->At(TEXT("Wreck"),At,1.3f,1.35f,1);F->At(F->Vary(TEXT("MetalGroan"),3),At,.9f,1.9f,1);
    for(int32 i=0;i<16;i++){AGunFX::FMote Q;Q.P=At;Q.V=FMath::VRand()*Any(180,520)+FVector(0,0,150);Q.Life=Any(.25f,.6f);Q.Size=Any(.3f,.9f);Q.Fall=900;Q.Drag=1;Q.Streak=true;Q.C=i%3?FColor(255,205,130,255):FColor(150,156,162,255);F->Emit(AGunFX::Spark,Q);}}
  if(Z->Elite==EliteCharged){
   if(Is)F->At(Night::BossSound(TEXT("MotorMark"),3,TEXT("MotorCharge")),Chest_,1.f,1.9f,1);
   else if(Z->Mood!=Staggered&&Z->Mood!=Rising){F->At(Night::BossSound(TEXT("MotorArc"),2,TEXT("RailArc")),Chest_,1.3f,1.2f,1);ARunner* First=nullptr;for(int32 i=0;i<7;i++)F->Jolt(Chest_,Chest_+FVector(Any(-1,1),Any(-1,1),Any(-.5f,.4f)).GetSafeNormal()*Any(90,210));F->Glimmer(Chest_,T,9000,700);
    for(TActorIterator<ARunner> R(Z->GetWorld());R;++R)if(R->Life>0&&FVector::Dist(R->GetActorLocation(),Pos)<ShockWide+20&&Z->Clear(R->GetActorLocation())){First=*R;for(int32 i=0;i<3;i++)F->Jolt(Chest_,R->GetActorLocation()+FMath::VRand()*18);if(R->Ours()&&!Z->HasAuthority()&&R->Immunity<=0)R->Shaken=FMath::Max(R->Shaken,.8f);}
    if(First)for(TActorIterator<ARunner> R(Z->GetWorld());R;++R)if(*R!=First&&R->Life>0&&FVector::Dist(R->GetActorLocation(),First->GetActorLocation())<ShockHop){F->Jolt(First->GetActorLocation(),R->GetActorLocation());if(R->Ours()&&!Z->HasAuthority()&&R->Immunity<=0)R->Shaken=FMath::Max(R->Shaken,.8f);}}}
 }
 // Each can be told by ear before it is seen.
 if((M.Sound-=D)<=0&&Far<2600)switch(Z->Elite){
  case ElitePlated:M.Sound=Any(.8f,1.3f);if(Z->LastTravel>20)F->At(F->Vary(TEXT("StepMetal"),2),Z->Feet(),1.1f,Any(.6f,.72f),1);break;
  case EliteBlazing:M.Sound=Any(1.1f,1.5f);if(FireReady()){M.Sound=Any(2.2f,3.6f);F->At(BossSound(TEXT("FirePuff"),3,TEXT("RayBurn")),Chest_,.3f,Any(1.05f,1.3f),1);break;}F->At(TEXT("RayBurn"),Chest_,.55f,Any(.42f,.5f),1);break; // the crackle itself comes with the flames
  case EliteCharged:{ // one hum that it carries about, and that ends with it. Once it was a new one every second: the recording is endless, so they all stayed and hummed like a hive
   M.Sound=Any(.06f,.4f);if(Z->Health<=0)break;auto H=M.Hum.Get();
   if(!H||!H->IsPlaying()){const auto W=F->Sound(TEXT("Buzz"));H=W?UGameplayStatics::SpawnSoundAttached(W,Z->GetRootComponent(),NAME_None,FVector(0,0,30),EAttachLocation::KeepRelativeOffset,true,.8f,Any(1.1f,1.4f),Any(0,1),F->Reaches[1]):nullptr;M.Hum=H;}
   if(H)H->AdjustVolume(.03f,Z->Stance?Any(.9f,1.3f):FMath::FRand()<.3f?Any(.9f,1.1f):Any(.3f,.65f));break;} // it spits and crackles instead of droning
  case EliteLeech:M.Sound=1.15f;F->At(TEXT("Heart0"),Chest_,1.4f,.62f,1);F->At(F->Vary(TEXT("Feed"),3),Chest_,.45f,.5f,1);break;}
 if(Far>3000)if(auto H=M.Hum.Get()){H->FadeOut(.4f,0);M.Hum=nullptr;}
 if(Z->Elite==EliteBlazing&&FireReady()){FireBody(Z,F,1,Low?.8f:1.f);return;} // in every frame, so that the flames stay on the body
 if(Far>4500||(M.Next-=D)>0)return;M.Next=Far>2200?.09f:.05f;const float H=Low?25:95;
 switch(Z->Elite){
 // Told apart from thirty metres in the dark: what is thin up close is drawn thicker the further away it is.
 case ElitePlated:if(!(Z->Stance&2)){const FVector Slit=Z->SkullPoint()+Z->GetActorForwardVector()*19,Side=Z->GetActorRightVector()*8.5;F->Glimmer(Slit+Z->GetActorForwardVector()*5,T,220+1100*Away,260+200*Away);if(Away>0)Line(F,Slit-Side*(1+Away*.5),Slit+Side*(1+Away*.5),.7f+2.6f*Away,FColor(225,240,255,255),M.Next+.02f);}break;
 case EliteBlazing:for(int32 i=0;i<(Far>2200?2:3);i++)F->Embers(Pos+FVector(Any(-19,19),Any(-19,19),Any(-H*.85f,H*.75f)),-Any(17,34));if(FMath::FRand()<.5f)F->Embers(Chest_+FVector(Any(-20,20),Any(-20,20),20),1);F->Glimmer(Chest_+FVector(0,0,20),T,1500+500*FMath::Sin(Now*19)*FMath::Sin(Now*7),620);break;
 case EliteCharged:{const bool Set=Z->Stance!=0;for(int32 i=0;i<(Set?4:1);i++)if(Set||FMath::FRand()<.55f)F->Jolt(Pos+FVector(Any(-22,22),Any(-22,22),Any(-H*.8f,H*.9f)),Pos+FVector(Any(-44,44),Any(-44,44),Any(-H*.9f,H))*(Set?1.6:1.));if(Set){Hoop(F,Z->Feet()+FVector(0,0,7),ShockWide,18,1.6f,FColor(90,170,255,255));}F->Glimmer(Chest_,T,Set?5200:(700+500*(FMath::Sin(Now*37)>.3f))*(1+1.5f*Away),Set?700:480);
  if(Away>0)for(int32 k=0;k<2;k++){FVector Was=Pos+FVector(Any(-30,30),Any(-30,30),H*.95f);for(int32 i=1;i<=5;i++){const FVector P=Pos+FVector(Any(-38,38),Any(-38,38),H*(.95f-1.8f*i/5));Line(F,Was,P,.8f+2.f*Away,FColor(110,185,255,255),M.Next+.02f);Was=P;}}break;}
 case EliteLeech:{int32 Tied=0;for(TActorIterator<AHollow> O(Z->GetWorld());O&&Tied<5;++O)if(*O!=Z&&O->Health>0&&O->Kind!=Titan&&FVector::Dist(O->GetActorLocation(),Pos)<LeechWide){Tied++;const FVector A=Chest_,B=O->Chest(),Side=FVector::CrossProduct((B-A).GetSafeNormal(),FVector::UpVector);FVector Was=A;
    for(int32 i=1;i<=6;i++){const double K=i/6.;const FVector P=FMath::Lerp(A,B,K)+FVector(0,0,-46*4*K*(1-K)*.5)+Side*FMath::Sin(Now*6+K*7)*7*FMath::Sin(K*PI);Line(F,Was,P,1.3f,FColor(175,50,255,210),M.Next+.02f);Was=P;}
    const double Q=FMath::Frac(Now*1.3f);F->Glimmer(FMath::Lerp(A,B,Q),T,300,220);}
   F->Glimmer(Chest_,T,1100+500*FMath::Sin(Now*5.5f),560);break;}
 }
}
void FBossKit::EliteEnd(AHollow* Z,AField* S){
 S->Points+=2*Z->Worth;Z->Worth*=3;if(auto Who=Z->Bane.Get())if(Who->GetController())Who->Medal(MedalElite,Z->Elite);
 if(Z->Elite==EliteBlazing){const FVector F=Z->Feet();AField::FAcid A;A.P=F;A.Left=5;A.Radius=115;A.Harm=FMath::Max(1,FMath::RoundToInt(5*TitanHarm[FMath::Clamp(S->Difficulty,0,3)]));S->Acids.Add(A);S->Effect(FxFire,F,F+FVector(0,0,5),115);}
}
void FBossKit::EliteOut(AHollow* Z){FMind& M=Of(Z);if(auto H=M.Hum.Get())H->FadeOut(.15f,0);M.Hum=nullptr;const int32 Glows=Z->Elite==ElitePlated?0:1;if(Glows)for(auto& P:M.Parts[1])if(auto C=P.Get())C->SetVisibility(false);if(auto F=AGunFX::Get(Z);F&&Z->Elite==EliteCharged)for(int32 i=0;i<8;i++)F->Jolt(Z->GetActorLocation(),Z->GetActorLocation()+FMath::VRand()*Any(60,150));}
