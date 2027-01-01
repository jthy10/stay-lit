// How much trouble you are in, and what that sounds and feels like. Included by Ward.cpp after Atmosphere.inl. Every machine works it
// out for its own player; nothing here affects play, and a server without a screen never runs it.
//
// Fear climbs in a second or two and lets go slowly, so there is a build, a peak and a release. It comes from what is around you:
// how many, how near, on how many sides; how hard and how recently you were hit; how little life is left; a boss. On it hang
//   beds     a low dread, strings, drums that speed up, a tone that never stops rising while you are surrounded, and the crowd itself, heard from where it is
//   body     a heartbeat that quickens, above all when you run hurt, and ringing ears after a heavy hit
//   moments  one right behind you; the ring closing; a breath let out when it is over; and near silence while the last few are still out there
// The weather and the ordinary score step back as it rises. Music sets the beds' volume, Effects everything that is really there.
// Reduced motion (Lit::Calm) keeps the sound and drops what it does to the picture.
uint8 BossState(const AHollow* Z,const ARunner* Who); // in BossKit.inl; this file sits inside namespace Night already
struct FDread {
 struct FBed {TWeakObjectPtr<UAudioComponent> C;float V=0;};
 TMap<FName,FBed> Beds;
 float Fear=0,Beat=0,Pain=0,Flee=0,Poll=0,Heart=0,Peak=0,Quiet=0,Deaf=0,Forced=-1,Say=0;
 float Press=0,Round=0,Far=0,Low=0;int32 Life=100,Sides=0,Near=0;bool Boss=false,Last=false,Ringed=false;
 float Stir=0,Rest=0; // how close the boss is to doing something, and how long he has done nothing
 FVector Crowd=FVector::ZeroVector;float Behind=0,Ring=0,Blow=0,Sigh=0; // seconds until each may be heard again
 void Hush(){for(auto& B:Beds)if(B.Value.C.IsValid())B.Value.C->Stop();Beds.Reset();Fear=Beat=Pain=Flee=Peak=Quiet=Deaf=Press=Round=Far=Low=0;Life=100;Ringed=false;}
 // A loop that fades towards a volume, starts when it is first wanted and stops when it is not.
 void Bed(AField* S,const TCHAR* Name,float Goal,float D,bool Music,float Pitch=1,const FVector* At=nullptr,float Rate=1.6f){
  auto& B=Beds.FindOrAdd(Name);B.V=FMath::FInterpConstantTo(B.V,Goal,D,Goal>B.V?Rate:Rate*.45f);auto C=B.C.Get();
  if(B.V<.004f){if(C){C->Stop();B.C.Reset();}return;}
  if(!C||!C->IsPlaying()){
   auto W=MapSound(Name);if(!W)return;const float From=FMath::FRandRange(0.f,FMath::Max(.1f,W->GetDuration()*.8f));
   if(At){C=UGameplayStatics::SpawnSoundAtLocation(S,W,*At,FRotator::ZeroRotator,.001f,1,From,FAtmosphere::Spatial(S,3800));if(C)C->bAutoDestroy=true;}
   else if(Music)C=Score(S,W,.001f,From);else C=UGameplayStatics::SpawnSound2D(S,W,.001f,1,From);
   B.C=C;}
  if(!C)return;C->SetVolumeMultiplier(FMath::Max(.001f,B.V));C->SetPitchMultiplier(Pitch);if(At)C->SetWorldLocation(*At);
 }
 void Look(AField* S,ARunner* P){
  const FVector Me=P->GetActorLocation(),Ahead=P->GetControlRotation().Vector().GetSafeNormal2D();float Sum=0,Outer=0;uint32 Around=0;FVector Mid=FVector::ZeroVector;double Close=1e9;const AHollow* Sneak=nullptr;Near=0;
  for(TActorIterator<AHollow> Z(S->GetWorld());Z;++Z){
   if(!Z->Active())continue;const FVector To=Z->GetActorLocation()-Me;const double G=To.Size2D();if(FMath::Abs(To.Z)>420){if(G<2600)Outer+=.5f;continue;}
   if(G<1300){const float W=float(1-G/1300)*(Z->Heavy()?2.2f:1);Sum+=W;Mid+=Z->GetActorLocation()*W;Near++;}else if(G<4200)Outer++;
   if(G<850)Around|=1u<<(FMath::FloorToInt(FMath::UnwindDegrees(float(To.Rotation().Yaw))/45+8)&7);
   if(G<330&&(To.GetSafeNormal2D()|Ahead)<-.35&&G<Close){Close=G;Sneak=*Z;}
  }
  Sides=FMath::CountBits(uint64(Around));Press=FMath::Clamp(Sum/6.5f,0.f,1.f);Round=FMath::Clamp((Sides-2)/4.f,0.f,1.f)*FMath::Clamp(Near/6.f,0.f,1.f);Far=FMath::Clamp(Outer/14,0.f,1.f);
  if(Sum>.01f)Crowd=Mid/Sum;
  Boss=IsValid(S->Chief)&&S->Chief->Health>0&&FVector::Dist(S->Chief->GetActorLocation(),Me)<4200;Last=S->Phase==1&&S->Wave>1&&!Boss&&S->HordeRemaining>0&&S->HordeRemaining<=3&&Near==0;
  const bool Out=P->Life<=0&&P->Bleed<=0;Low=Out?0.f:P->Life<=0?1.f:FMath::Clamp((55-P->Life)/45.f,0.f,1.f);
  // Running from them: fast, away from where most of them are, with some of them still there.
  const FVector V=P->GetVelocity()*FVector(1,1,0);const bool Runs=P->Life>0&&V.SizeSquared()>FMath::Square(380.)&&Near>0&&((Crowd-Me).GetSafeNormal2D()|V.GetSafeNormal())<-.15&&(Pain>.3f||Low>.25f||Press>.5f);
  Flee=FMath::Clamp(Flee+(Runs?.22f:-.05f),0.f,1.f);
  if(Sneak&&Behind<=0&&P->Life>0&&Fear>.12f){ // it was not there a moment ago
   Behind=FMath::FRandRange(11.f,19.f);if(auto F=AGunFX::Get(S)){F->At(F->Vary(TEXT("StingBehind"),3),Sneak->GetActorLocation()+FVector(0,0,60),1.15f,FMath::FRandRange(.94f,1.05f),1);if(!Lit::Calm())P->Trauma=FMath::Max(P->Trauma,.35f);}
   UE_LOG(LogTemp,Verbose,TEXT("DREAD behind you at %.0f"),Close);}
 }
 void Tick(AField* S,ARunner* P,float D){
  D=FMath::Min(D,.1f);if(FilmScore::Beds()<.02f){Hush();Life=P->Life;return;} // a scene has the sound to itself: no heartbeat under it because something stood near
  const bool Calm=Lit::Calm();auto F=AGunFX::Get(S);const auto Flat=[&](const FString& Name,float Volume,float Pitch=1){if(F)F->Cue(Name,Volume,Pitch);};
  for(float* T:{&Behind,&Ring,&Blow,&Sigh})*T=FMath::Max(0.f,*T-D);
  if(P->Life<Life){
   const int32 Took=Life-P->Life;Pain=FMath::Min(1.f,Pain+Took/55.f);
   if(Took>=24&&Blow<=0&&P->Life>0){Blow=7;Deaf=1;Flat(F?F->Vary(TEXT("StingHurt"),2):FString(),.85f);Flat(TEXT("EarRing"),.4f+.3f*Low);}
  }
  Life=P->Life;Pain=FMath::Max(0.f,Pain-D*.085f);Deaf=FMath::Max(0.f,Deaf-D*.4f);
  if((Poll-=D)<=0){Poll=.12f;Look(S,P);}
  float Goal=.50f*Press+.30f*Round+.28f*Pain+.42f*Low*(Near>0||Pain>.05f?1.f:.45f)+.15f*Flee+(Boss?.30f:0);if(S->Phase!=1)Goal*=.7f;if(P->Life<=0)Goal=P->Bleed>0?FMath::Max(Goal,.7f):0; // waiting for the next wave is not frightening
  Goal=Forced>=0?Forced:FMath::Min(1.f,Goal);Fear=Goal>Fear?FMath::FInterpTo(Fear,Goal,D,1.7f):FMath::FInterpConstantTo(Fear,Goal,D,.11f);
  // The ring closes: once, and not again until it has properly opened.
  if(Round>.7f&&Press>.6f){if(!Ringed&&Ring<=0){Ringed=true;Ring=40;Flat(F?F->Vary(TEXT("StingSwarm"),2):FString(),.8f);if(!Calm)P->Trauma=FMath::Max(P->Trauma,.5f);}}else if(Round<.3f)Ringed=false;
  // And the breath let out when it is over.
  if(Fear>.62f)Peak=FMath::Min(6.f,Peak+D);if(Fear<.24f){if(Peak>3&&Sigh<=0&&P->Life>0){Sigh=30;Flat(TEXT("Relief"),.7f);}Peak=0;}
  const auto Rise=[&](float From,float To){return FMath::SmoothStep(From,To,Fear);};const float M=P->MusicLevel/55.f;
#ifdef SCORE_READY
  const float Q=M*FilmScore::Beds(); // they make room for the music of the campaign
#else
  const float Q=M;
#endif
  const float Winded=FMath::Max(FMath::SmoothStep(.4f,1.f,Flee),.8f*FMath::SmoothStep(.55f,1.f,Pain));
  Quiet=FMath::FInterpConstantTo(Quiet,Last&&Fear<.3f?1.f:0.f,D,.4f);static const bool Beds_=*MapHas(TEXT("Boss4Low"),TEXT(""))!=0;const bool Own=Boss&&(Beds_||S->District==4);
  Bed(S,TEXT("DreadLow"),Q*.62f*Rise(.10f,.55f),D,true,.96f+.08f*Fear,nullptr,.5f);
  Bed(S,TEXT("DreadStrings"),Q*.32f*Rise(.38f,.85f),D,true,.97f+.08f*Fear,nullptr,.4f);
  Bed(S,TEXT("DreadDrums"),Q*.60f*(Own?0.f:FMath::Max3(Rise(.46f,.8f),Boss?.6f:0.f,.8f*Winded)),D,true,.9f+.24f*Fear,nullptr,.6f);
  Bed(S,TEXT("DreadRise"),Q*(Boss?0.f:.17f)*FMath::Max(Round,Low*.7f)*Rise(.35f,.7f),D,true,1,nullptr,.25f);
  // Every boss has two beds. The low one is the place and what is wrong with it. The hot one comes up while he makes up his mind, is loudest
  // through his warnings, and in the second half never quite goes away, and is slower and heavier. When he is open to be hurt both drop: shoot.
  if(!Beds_)Bed(S,TEXT("BossBed"),M*(Own?.45f:0.f),D,true,1,nullptr,.5f);
  else{
   const AHollow* Z=Boss?S->Chief.Get():nullptr;const uint8 State=Z?BossState(Z,P):0;const bool Open_=Z&&(Z->Mood==Staggered||State==3||State==7),Moves=Z&&(Z->Trick||State);Rest=Moves?0.f:Rest+D;
   const float To=!Z||Open_?0.f:Moves?1.f:Z->Variation==6?FMath::Clamp((Z->LastTravel-430)/300,0.f,1.f):.75f*FMath::SmoothStep(.5f,2.2f,Rest);Stir=FMath::FInterpTo(Stir,To,D,To>Stir?2.4f:1.2f);
   const bool Late=Z&&Z->Health*2<Z->Full;const float Left=Open_?.35f:1.f;static const TCHAR* Names[][2]={{TEXT("Boss3Low"),TEXT("Boss3Hot")},{TEXT("Boss4Low"),TEXT("Boss4Hot")},{TEXT("Boss5Low"),TEXT("Boss5Hot")},{TEXT("Boss6Low"),TEXT("Boss6Hot")}};
   for(int32 i=0;i<4;i++){const bool Him=Z&&Z->Variation==i+3;Bed(S,Names[i][0],Him?M*Left*(.80f-.25f*Stir):0.f,D,true,1,nullptr,.6f);Bed(S,Names[i][1],Him?M*Left*(Late?.34f+.36f*Stir:.52f*Stir):0.f,D,true,Late?.92f:1.f,nullptr,.9f);}
  }
  Bed(S,TEXT("LastOne"),Q*.55f*Quiet,D,true,1,nullptr,.2f);
  Bed(S,TEXT("HordeNear"),.85f*FMath::SmoothStep(.28f,.95f,Press),D,false,1,&Crowd,.9f);
  Bed(S,TEXT("HordeFar"),.34f*FMath::SmoothStep(.3f,1.f,Far)*(1-.7f*Press),D,false,1,nullptr,.3f);
  // Sixty beats a minute at rest, a hundred and fifty at the worst of it.
  Beat*=FMath::Exp(-D*7);const float Heard=FMath::Max(FMath::SmoothStep(.34f,.8f,Fear),FMath::SmoothStep(.2f,.8f,Low),.9f*Winded);
  if((Heart-=D*(60+90*FMath::Max3(Fear,Low*.6f,Winded*.85f))/60)<=0){Heart+=1;if(Heard>.02f){Beat=Heard;Flat(F?F->Vary(TEXT("Heart"),2):FString(),.95f*Heard,.96f+.08f*Fear);}}
  if((Say-=D)<=0){Say=1;static const bool Told=FParse::Param(FCommandLine::Get(),TEXT("DreadLog"));if(Told){int32 On=0;for(auto& B:Beds)On+=B.Value.C.IsValid()&&B.Value.C->IsPlaying();UE_LOG(LogTemp,Display,TEXT("DREAD %.2f near %d sides %d press %.2f round %.2f pain %.2f low %.2f flee %.2f boss %d last %d beds %d"),Fear,Near,Sides,Press,Round,Pain,Low,Flee,int32(Boss),int32(Last),On);}}
 }
 // How much of the weather and the ordinary score is left.
 float Room() const {return FMath::Max(.12f,(1-.42f*Fear)*(1-.75f*Quiet)*(1-.8f*Deaf));}
};
static FDread& Dread(){static FDread One;return One;}
