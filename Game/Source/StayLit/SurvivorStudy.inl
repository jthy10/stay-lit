// -LitTest -Vista -SurvivorStudy: the four survivors go through everything they do in a match, with a picture of each,
// on whichever map is open. -Film=<number> takes one of them in 14 pictures, a twentieth of a second apart (with -benchmark -fps=60), the camera going along. -Side=<degrees> turns the camera around them. Included by Ward.cpp.
void ARunner::SurvivorStudy(float Time){
 struct FAct{const TCHAR* Name;int32 Tool;float Way,Speed,Pitch;int32 Mode;}; // Mode: 1 crouched, 2 loading, 3 down, 4 in the air, 5 just fired, 6 sliding, 7 coughing
 static const FAct Acts[]={{TEXT("stand"),5,0,0,0,0},{TEXT("shotgun"),3,0,0,0,0},{TEXT("pistol"),2,0,0,0,0},{TEXT("raygun"),4,0,0,0,0},{TEXT("pickaxe"),0,0,0,0,0},{TEXT("walk"),5,0,250,0,0},{TEXT("run"),5,0,430,0,0},{TEXT("sprint"),5,0,700,0,0},
  {TEXT("back"),5,180,300,0,0},{TEXT("left"),5,-90,400,0,0},{TEXT("crouch"),5,0,0,0,1},{TEXT("sneak"),2,30,205,0,1},{TEXT("up"),5,0,0,45,0},{TEXT("under"),3,0,0,-40,0},{TEXT("load1"),5,0,0,0,2},{TEXT("load2"),5,0,0,0,2},{TEXT("down"),5,0,0,0,3},{TEXT("jump"),5,0,430,0,4},{TEXT("fire"),5,0,0,0,5},
  {TEXT("slide"),5,0,760,0,6},{TEXT("slidepistol"),2,0,420,10,6},{TEXT("slideside"),5,60,700,0,6},{TEXT("diagonal"),5,45,430,0,0},{TEXT("backrun"),5,180,430,0,0},{TEXT("backleft"),5,-135,430,0,0},{TEXT("creep"),5,180,205,0,1},{TEXT("cough"),5,0,0,0,7},{TEXT("coughpistol"),2,0,0,0,7},{TEXT("sneakrun"),5,0,205,0,1}};
 static TArray<TWeakObjectPtr<ARunner>> Cast_;static TWeakObjectPtr<ACameraActor> Lens;static FVector Home;static float Side=40;static bool Taken=false;static int32 Last=-1;
 auto PC=Cast<APlayerController>(Controller);auto S=GetWorld()->GetGameState<AField>();if(!PC||!S||Time<4)return;Immunity=2;S->Clock=900;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)Z->SetActorHiddenInGame(true);
 const float Each=1.55f,Now=Time-4.5f;static int32 First=-1,Many=99;if(First<0){First=0;FParse::Value(FCommandLine::Get(),TEXT("Act="),First);FParse::Value(FCommandLine::Get(),TEXT("Acts="),Many);}const int32 Turn=FMath::FloorToInt(Now/Each),i=Turn<0?-1:Turn>=Many?999:Turn+First;
 if(!Lens.IsValid())FParse::Value(FCommandLine::Get(),TEXT("Side="),Side);
 const auto Place=[&](int32 k){return Side>60?FVector((k-1.5)*175,0,0):FVector(0,(k-1.5)*125,0);}; // one behind another when seen from the side
 if(!Lens.IsValid()){
  float Far=430;FParse::Value(FCommandLine::Get(),TEXT("Far="),Far);Home=GetActorLocation();FActorSpawnParameters How;How.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  for(int32 k=0;k<LookCount;k++){auto R=GetWorld()->SpawnActor<ARunner>(Home+Place(k),FRotator::ZeroRotator,How);R->Figure=uint8(k);R->SetActorEnableCollision(false);Cast_.Add(R);}
  const FVector At=Home+FRotator(0,Side,0).Vector()*Far+FVector(0,0,25);Lens=GetWorld()->SpawnActor<ACameraActor>(At,(Home-FVector(0,0,8)-At).Rotation(),How);auto C=Lens->GetCameraComponent();C->PostProcessSettings=Eye->PostProcessSettings;C->SetFieldOfView(66);C->bConstrainAspectRatio=false;
  Bulb(C,FVector(60,-160,150),FColor(255,236,214),1500,Side>60?26000:9000);Bulb(C,FVector(520,260,170),FColor(196,216,255),1200,5000);PC->SetViewTarget(Lens.Get());PC->ConsoleCommand(TEXT("showhud"));PC->ConsoleCommand(TEXT("r.MotionBlurQuality 0"));C->PostProcessSettings.MotionBlurAmount=0;C->PostProcessSettings.bOverride_MotionBlurAmount=true;SetActorHiddenInGame(true);SetActorLocation(Home-FVector(0,0,0),false);
 }
 static int32 Film=-2;if(Film==-2){Film=-1;FParse::Value(FCommandLine::Get(),TEXT("Film="),Film);}
 if(i<0)return;if(i>=int32(UE_ARRAY_COUNT(Acts))){PC->ConsoleCommand(TEXT("quit"));return;}
 const auto& A=Acts[Film>=0?FMath::Min(Film,int32(UE_ARRAY_COUNT(Acts))-1):i];const float In=Film>=0?Now:Now-Turn*Each;static int32 Frames=0,Shot_=0;static FVector Stand;if(Stand.IsZero())Stand=Lens->GetActorLocation();if(i!=Last){Last=i;Taken=false;}
 for(int32 k=0;k<Cast_.Num();k++)if(auto R=Cast_[k].Get()){
  const FVector Go=FRotator(0,A.Way,0).Vector()*A.Speed;R->Tool=A.Tool;R->Life=A.Mode==3?0:100;R->Immunity=2;R->Bleed=A.Mode==3?20:0;
  R->SetActorLocationAndRotation(Home+Place(k)+FVector(0,0,A.Mode==4?70:0)+Go*(In-1.2),FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);R->SetRemoteViewPitch(A.Pitch);
  R->GetCharacterMovement()->SetMovementMode(A.Mode==4?MOVE_Falling:MOVE_Walking);R->GetCharacterMovement()->Velocity=Go;R->bIsCrouched=A.Mode==1;if(A.Mode==7)R->CoughAt=.76f;if(auto L=R->Legs()){L->Slide.On=A.Mode==6&&In>(Film>=0?1.05f:.4f);L->Slide.Time=1;}
  R->ReloadLength=2;R->ReloadTime=A.Mode==2?2*(1-(In<.3f?.02f:(i%2?.36f:.62f))):0;if(A.Mode==5&&In>1.17f&&!Taken)R->Shots++;
 }
 if(Film>=0){
  Lens->SetActorLocation(Stand+FRotator(0,A.Way,0).Vector()*A.Speed*(In-1.2),false);if(In>1&&Frames++%3==0){if(Shot_++<14)PC->ConsoleCommand(TEXT("shot"));else if(Shot_>18)PC->ConsoleCommand(TEXT("quit"));}return;
 }
 if(!Taken&&In>1.2f){Taken=true;UE_LOG(LogTemp,Display,TEXT("SURVIVOR STUDY %d %s"),i,A.Name);
  for(int32 k=0;k<Cast_.Num();k+=2)if(auto R=Cast_[k].Get())if(auto M=R->Suit.Get())if(const auto Rig=FRig::For(M->GetSkeletalMeshAsset())){ // heights above the floor of hips, knees and ankles, and how far apart the feet are
   const auto At=[&](int32 b){return M->GetBoneLocation(M->GetBoneName(Rig->Bone[b]))-M->GetComponentLocation();};const auto P=At(SPelvis),K0=At(SCalfL),K1=At(SCalfR),F0=At(SFootL),F1=At(SFootR);
   UE_LOG(LogTemp,Display,TEXT("  legs %d: hips %.1f knees %.1f %.1f ankles %.1f %.1f (least %.1f) apart %.1f leg %.1f drop %.1f"),k,P.Z,K0.Z,K1.Z,F0.Z,F1.Z,Rig->Ankle,FVector::Dist2D(F0,F1),Rig->Leg,R->Guise.Drop);}PC->ConsoleCommand(TEXT("shot"));}
}
