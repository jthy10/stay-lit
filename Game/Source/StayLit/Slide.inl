// What a slide looks, sounds and feels like: the player's own view, and the dust and noise everyone gets. How it moves is
// in Climb.cpp, the pose others see in Survivor.inl. Included by Ward.cpp.
URunnerMove* ARunner::Legs() const{return Cast<URunnerMove>(GetCharacterMovement());}
bool ARunner::Sliding() const{if(Life<=0)return false;const auto M=Legs();return GetLocalRole()==ROLE_SimulatedProxy?Slide>0:M&&M->Slide.On;}
bool ARunner::CanJumpInternal_Implementation() const{return Sliding()?JumpIsAllowedInternal():Super::CanJumpInternal_Implementation();}
void ARunner::SlideStep(float D){
 if(GetWorld()->IsPaused())return;if(Life<=0)if(auto L=Legs())L->Slide=Night::FSlideState(); // a guest who went down in a slide must not get up in it
 const bool On=Sliding();const auto Move=GetCharacterMovement();
 const auto M=Legs();const bool Told=GetLocalRole()==ROLE_SimulatedProxy; // others only hear of it; the player and the server know it from the movement itself
 const bool New=On&&(Told?SlideSeen!=Slide:M->Slide.Time<SkidAge);SkidAge=!On?9.f:Told?(New?0.f:FMath::Min(8.f,SkidAge+D)):M->Slide.Time;
 if(HasAuthority()){if(New){SlideCount=SlideCount%250+1;Slide=SlideCount;if(auto S=GetWorld()->GetGameState<AField>())S->Noise(GetActorLocation(),900);}else if(!On)Slide=0;} // boots and cloth on concrete are heard
 if(New&&!HasAuthority())SlideCount=Told?Slide:uint8(SlideCount%250+1); // picks the recording
 SlideSeen=On?Slide:0;
 Skid=FMath::FInterpTo(Skid,On?1.f:0.f,D,On?14.f:9.f);
 if(Hosting())return;
 const bool Mine=IsLocallyControlled();const float Fast=GetVelocity().Size2D();const FVector Feet=GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-3),Way=GetVelocity().GetSafeNormal2D();auto F=AGunFX::Get(this);
 if(New){SkidDust=0;
  if(Mine){DipSpeed-=62;Trauma=FMath::Min(1.f,Trauma+.18f);Rise.Speed-=40;Roll.Speed-=45;}
  // The scrape is one recording as long as the longest slide, let go of early when this one ends.
  if(auto Old=Scrape.Get())Old->FadeOut(.06f,0);const FString Floor=Underfoot(this);const TCHAR* Kind=Floor==TEXT("Metal")?TEXT("SlideMetal"):Floor==TEXT("Water")||Floor==TEXT("Snow")?TEXT("SlideWet"):TEXT("SlideGo");
  USoundBase* Rub=MapSound(FString::Printf(TEXT("%s%d"),Kind,Kind[5]=='G'?SlideCount%3:Kind[5]=='M'?SlideCount%2:0));if(!Rub)Rub=MapSound(TEXT("SlideGo0"));
  if(Rub)Scrape=Mine?UGameplayStatics::SpawnSound2D(this,Rub,.55f,FMath::FRandRange(.95f,1.05f)):UGameplayStatics::SpawnSoundAttached(Rub,GetRootComponent(),NAME_None,FVector(0,0,-40),EAttachLocation::KeepRelativeOffset,false,1.f,FMath::FRandRange(.95f,1.05f),0,FAtmosphere::Spatial(this,2600));
  if(auto W=GroundStep(this,FootVariant++)){if(Mine)UGameplayStatics::PlaySound2D(this,W,.42f,.8f);else UGameplayStatics::PlaySoundAtLocation(this,W,Feet,FRotator::ZeroRotator,.8f,.8f,0,FAtmosphere::Spatial(this,2200));}
 }
 if(!On&&Scrape.IsValid()){Scrape->FadeOut(.12f,0);Scrape=nullptr;if(Life>0&&Move->IsMovingOnGround())if(auto W=MapSound(FString::Printf(TEXT("SlideEnd%d"),SlideCount%2))){if(Mine)UGameplayStatics::PlaySound2D(this,W,.4f);else UGameplayStatics::PlaySoundAtLocation(this,W,Feet,FRotator::ZeroRotator,.7f,1,0,FAtmosphere::Spatial(this,2000));}}
 if(On&&Scrape.IsValid())Scrape->SetVolumeMultiplier(FMath::Clamp(Fast/650,.25f,1.f)*(Move->IsMovingOnGround()?1.f:.1f));
 if(static const bool Test=FParse::Param(FCommandLine::Get(),TEXT("LitTest"));Test&&Mine){ // -LitTest: what every slide came to
  static FVector From;static float First=0,Top=0,Long=0;static bool Was=false;
  if(New&&!Was){From=Feet;First=Fast;Top=0;}if(On){Top=FMath::Max(Top,Fast);Long=M->Slide.Time;}else if(Was)UE_LOG(LogTemp,Display,TEXT("SLIDE %.2f s, %.0f cm along, %.0f cm down, speed %.0f top %.0f end %.0f"),Long,FVector::Dist2D(From,Feet),From.Z-Feet.Z,First,Top,Fast);Was=On;
 }
 if(On&&Move->IsMovingOnGround()&&Fast>250&&F&&(SkidDust-=D)<=0){SkidDust=.035f;F->Scuff(Feet+Way*FMath::FRandRange(18.f,62.f)+FVector(-Way.Y,Way.X,0)*FMath::FRandRange(-16.f,16.f),Way*Fast,FMath::Clamp((Fast-200)/600.f,.2f,1.f));}
}
// -SlideEdge, with or without -SlidePair: every four seconds back to the middle of the platform, then a slide straight off its edge (map 4).
static bool SlideOff(ARunner* P,float D){
 static const bool On=FParse::Param(FCommandLine::Get(),TEXT("SlideEdge"));if(!On)return false;static float Clock=0;static int32 Was=-1;const auto S=P->GetWorld()->GetGameState<AField>();const auto PC=P->GetController();if(!S||!PC||S->District<0)return false;Clock+=D;if(Clock<4)return false;
 const float T=FMath::Fmod(Clock,4.f);const int32 Lap=int32(Clock/4);const bool Boss=P->HasAuthority();P->Immunity=9;static bool Set=false;
 static float From=-2400,Gap=300;static const bool Told=[]{FParse::Value(FCommandLine::Get(),TEXT("EdgeFrom="),From);FParse::Value(FCommandLine::Get(),TEXT("EdgeGap="),Gap);return FParse::Param(FCommandLine::Get(),TEXT("EdgeWalk"));}();for(TActorIterator<ARunner> R(P->GetWorld());R;++R)R->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
 if(Boss){S->Clock=600;S->Phase=0;for(TActorIterator<AHollow> Z(P->GetWorld());Z;++Z)Z->Destroy();for(TActorIterator<ARunner> R(P->GetWorld());R;++R){R->Immunity=9;R->Life=100;}
  if(T<.2f&&!Set){Set=true;for(TActorIterator<ARunner> R(P->GetWorld());R;++R)R->SetActorLocation(FVector(From+Lap*Gap,60,95),false,nullptr,ETeleportType::TeleportPhysics);}if(T>1)Set=false;}
 else{if(T<.2f&&!Set){Set=true;P->SetActorLocation(FVector(From,60,95),false,nullptr,ETeleportType::TeleportPhysics);}if(T>1)Set=false;} // a guest goes there on both sides
 PC->SetControlRotation(FRotator(0,90,0));if(T>1.75f&&Was!=Lap){Was=Lap;if(!Told)P->SlideAsk=.2f;}
 static float Say=0;if((Say-=D)<=0&&T>1.6f&&T<3.6f){Say=.1f;const auto M=P->Legs();UE_LOG(LogTemp,Display,TEXT("EDGE %d %.2f x %.0f at %.0f feet %.0f eyes %.0f speed %.0f sliding %d ground %d"),Lap,T,P->GetActorLocation().X,P->GetActorLocation().Y,P->GetActorLocation().Z-P->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),P->Eye->GetComponentLocation().Z,P->GetVelocity().Size2D(),int32(M->Slide.On),int32(M->IsMovingOnGround()));}
 return T>1.f&&T<3.f;
}
// -SlidePair on a host and on a guest (map 4): both run up and down the middle platform and slide every three seconds, and each writes
// down, frame by frame, where the other one's body is drawn and where the network says it is. pair3.sh reads it.
static void SlideDrill(ARunner* P,float D){
 static float Clock=0,Next=3;static bool Out=true,Set=false;Clock+=D;const auto S=P->GetWorld()->GetGameState<AField>();const auto PC=P->GetController();if(!S||!PC||S->District<0||Clock<2)return;
 const double Lane=200;const FVector Q=P->GetActorLocation();P->Immunity=9;for(TActorIterator<ARunner> R(P->GetWorld());R;++R)R->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);if(P->HasAuthority()){S->Clock=600;S->Phase=0;for(TActorIterator<AHollow> Z(P->GetWorld());Z;++Z)Z->Destroy();for(TActorIterator<ARunner> R(P->GetWorld());R;++R){R->Immunity=9;R->Life=100;if(!Set||FMath::Abs(R->GetActorLocation().Y-200)>260||R->GetActorLocation().Z>300)R->SetActorLocation(FVector(*R==P?-900:-400,200,95),false,nullptr,ETeleportType::TeleportPhysics);}Set=true;}
 if(Q.X>820)Out=false;else if(Q.X<-1250)Out=true;PC->SetControlRotation(FRotator(0,(FVector(Out?1100:-1550,Lane,Q.Z)-Q).Rotation().Yaw,0));
 if((Next-=D)<=0){Next=3;P->SlideAsk=.2f;}
 for(TActorIterator<ARunner> R(P->GetWorld());R;++R)if(*R!=P){const FVector A=R->GetActorLocation(),M=R->GetMesh()->GetComponentLocation(),V=R->GetVelocity();const auto L=R->Suit?Cast<UInfectedAnim>(R->Suit->GetAnimInstance()):nullptr;
  UE_LOG(LogTemp,Display,TEXT("PAIR %.4f %.1f %.1f %.1f %.1f %.1f %.1f %d %d %.2f %.2f"),Clock,A.X,A.Y,A.Z,M.X,M.Y,V.Size2D(),int32(R->Slide),L?L->Want.Clip:-1,L?L->Want.Frame:0,L?L->Want.Stretch:0);}
}
