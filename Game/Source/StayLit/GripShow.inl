// -LitTest -Vista -GripShow=aim+run+easy -GripGuns=5+3: Fields and Tompkins hold every gun named in every way named, with pictures
// from all sides and close up on each hand. -GripFilm instead takes one man through the changes, a picture every twentieth of a second.
// Without a picture (-NullRHI -JointTest) the same changes are only counted. Included by JointCheck.cpp.
struct FGripShow {
 struct FShot{int32 Who,Gun;FString Way;int32 View;};
 TWeakObjectPtr<UWorld> In;TWeakObjectPtr<ACameraActor> Lens;TWeakObjectPtr<ARunner> Men[2];TArray<FShot> Shots;FVector Home=FVector::ZeroVector;int32 At=-1,Frame=0,Pics=0;float T=0,All=0;bool Film=false,Done=false,Sights=false,Path=false;FVector Low=FVector::ZeroVector,High=FVector::ZeroVector;struct FSole{bool On=false;FVector At=FVector::ZeroVector;} Soles[2];
 static FGripShow& Get(){static FGripShow S;return S;}
 static UPointLightComponent* Lamp(AActor* On,const FVector& P,const FColor& C,float Power){auto L=NewObject<UPointLightComponent>(On);L->SetMobility(EComponentMobility::Movable);L->RegisterComponent();L->SetWorldLocation(P);L->SetLightColor(C);L->SetIntensityUnits(ELightUnits::Unitless);L->SetIntensity(Power);L->SetAttenuationRadius(1200);L->SetSourceRadius(14);return L;}
 void Put(ARunner* R,int32 Gun,const FString& Way,bool Seen){
  const float Pace=Way==TEXT("run")?700:Way==TEXT("jog")?430:Way==TEXT("walk")?250:Way==TEXT("back")?-380:0;const int32 Tool=Gun>20?2:Gun;R->Tool=Tool;R->Sidearm=Gun>20?uint8(Gun-20):0;R->Life=100;R->Immunity=2;R->Rest=Way==TEXT("easy")?1:Way==TEXT("see")?2:0;
  // "upwalk", "uprun", "downwalk", "downrun", "backup": over the stairs of -GripStairs=x,y,z,x,y,z (foot and head of them), with the feet held against the real ground.
  const bool Climbs=Path&&(Way.StartsWith(TEXT("up"))&&Way!=TEXT("up")||Way.StartsWith(TEXT("down"))&&Way!=TEXT("down")||Way==TEXT("backup"));
  if(Climbs){
   const bool Falls=Way.StartsWith(TEXT("down"));const float Fast=Way.EndsWith(TEXT("run"))?430:Way==TEXT("backup")?-380:250;const FVector A=Falls?High:Low,B=Falls?Low:High,Flat=(B-A).GetSafeNormal2D();FVector P=A+Flat*FMath::Min(T*FMath::Abs(Fast),float(FVector::Dist2D(A,B)));
   FHitResult H;const float Half=R->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();if(R->GetWorld()->LineTraceSingleByObjectType(H,FVector(P.X,P.Y,FMath::Lerp(A.Z,B.Z,FMath::Min(1.,T*FMath::Abs(Fast)/FMath::Max(1.,FVector::Dist2D(A,B))))+70),FVector(P.X,P.Y,FMath::Min(A.Z,B.Z)-120),FCollisionObjectQueryParams(ECC_WorldStatic)))P.Z=H.ImpactPoint.Z;
   R->SetActorLocationAndRotation(P+FVector(0,0,Half+2),(Fast<0?-Flat:Flat).Rotation(),false,nullptr,ETeleportType::TeleportPhysics);R->SetRemoteViewPitch(0);R->SetActorHiddenInGame(!Seen);R->GetCharacterMovement()->SetMovementMode(MOVE_Walking);R->GetCharacterMovement()->Velocity=Flat*FMath::Abs(Fast);R->bIsCrouched=false;R->ReloadTime=0;return;
  }
  R->SetActorLocationAndRotation(Home,FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);R->SetRemoteViewPitch(Way==TEXT("up")?45:Way==TEXT("down")?-40:0);R->SetActorHiddenInGame(!Seen);
  R->GetCharacterMovement()->SetMovementMode(MOVE_Walking);R->GetCharacterMovement()->Velocity=FVector(Pace,0,0);R->bIsCrouched=Way==TEXT("crouch");R->ReloadLength=2;if(!Way.StartsWith(TEXT("load")))R->ReloadTime=0;
 }
 void Begin(UWorld* W,APlayerController* PC,ARunner* P){
  In=W;Home=P->GetActorLocation();FActorSpawnParameters How;How.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  for(int32 k=0;k<2;k++){auto R=W->SpawnActor<ARunner>(Home,FRotator::ZeroRotator,How);R->Who=k?Story::Tompkins:Story::Fields;R->Figure=uint8(k);R->SetActorEnableCollision(false);Men[k]=R;}
  auto C=W->SpawnActor<ACameraActor>(Home+FVector(300,0,0),FRotator(0,180,0),How);Lens=C;auto K=C->GetCameraComponent();K->PostProcessSettings=P->Eye->PostProcessSettings;K->PostProcessSettings.MotionBlurAmount=0;K->PostProcessSettings.bOverride_MotionBlurAmount=true;K->bConstrainAspectRatio=false;PC->SetViewTarget(C);
  Lamp(C,Home+FVector(210,190,150),FColor(255,236,214),9000);Lamp(C,Home+FVector(190,-240,60),FColor(200,218,255),4000);Lamp(C,Home+FVector(-240,-90,190),FColor(220,230,255),7000);
  PC->ConsoleCommand(TEXT("showhud"));P->SetActorHiddenInGame(true);P->SetActorEnableCollision(false);
  const auto List=[](const TCHAR* Key,const TCHAR* Else){FString S;if(!FParse::Value(FCommandLine::Get(),Key,S,false))S=Else;TArray<FString> L;S.ParseIntoArray(L,TEXT("+"));return L;};
  Film=FParse::Param(FCommandLine::Get(),TEXT("GripFilm"));const auto Guns=List(TEXT("GripGuns="),TEXT("5+3+2")),Ways=List(TEXT("GripShow="),TEXT("aim+run+easy")),Who=List(TEXT("GripWho="),TEXT("0+1")),Views=List(TEXT("GripViews="),Film?TEXT("0"):TEXT("0+1+2+3+4+5"));
  {FString S;TArray<FString> N;if(FParse::Value(FCommandLine::Get(),TEXT("GripStairs="),S,false)&&S.ParseIntoArray(N,TEXT(","))==6){const auto V=[&](int32 i){return FCString::Atod(*N[i]);};Low=FVector(V(0),V(1),V(2));High=FVector(V(3),V(4),V(5));Path=true;}}
  for(const auto& w:Who)for(const auto& g:Guns)for(const auto& y:Ways)for(const auto& v:Views)Shots.Add({FCString::Atoi(*w)&1,FCString::Atoi(*g),y,FCString::Atoi(*v)});
  UE_LOG(LogTemp,Display,TEXT("GRIPSHOW begins, %d steps, new grips %d"),Shots.Num(),NewGrips());
 }
 // Each foot against the ground under it: how deep it is in, how far both are off it, and how far a standing one slips from one picture to the next.
 void Soles_(ARunner* R,float D){
  const auto Rig=R->Suit?FRig::For(R->Suit->GetSkeletalMeshAsset()):nullptr;if(!Rig||D<=0||T<.35f){Soles[0].On=Soles[1].On=false;return;}
  double Gap[2]={99,99};for(int32 s=0;s<2;s++){
   const FVector P=R->Suit->GetBoneLocation(R->Suit->GetBoneName(Rig->Bone[s?SFootR:SFootL]));FHitResult H;FCollisionQueryParams Q;Q.AddIgnoredActor(Men[0].Get());Q.AddIgnoredActor(Men[1].Get());
   if(R->GetWorld()->LineTraceSingleByObjectType(H,P+FVector(0,0,60),P-FVector(0,0,120),FCollisionObjectQueryParams(ECC_WorldStatic),Q))Gap[s]=P.Z-H.ImpactPoint.Z-Rig->Ankle*R->Suit->GetComponentScale().Z;
   auto& Was=Soles[s];const bool On=Gap[s]<1.5;if(On&&Was.On){const double Slip=FVector::Dist2D(P,Was.At)/D/30;if(Slip>1.2)JointNote(Rig->Name,s?TEXT("right foot slips on the ground"):TEXT("left foot slips on the ground"),Slip,FString::Printf(TEXT("(%.1f cm in a thirtieth)"),Slip));}
   if(Gap[s]<-3)JointNote(Rig->Name,s?TEXT("right foot in the ground"):TEXT("left foot in the ground"),-Gap[s],FString::Printf(TEXT("(%.1f cm deep)"),-Gap[s]));Was.On=On;Was.At=P;}
  Steps_++;if(FMath::Min(Gap[0],Gap[1])>5)JointNote(Rig->Name,TEXT("both feet off the ground"),FMath::Min(Gap[0],Gap[1]),FString::Printf(TEXT("(%.1f cm)"),FMath::Min(Gap[0],Gap[1])));
 }
 int32 Steps_=0;
 void Look(ARunner* R,int32 View){
  const auto Rig=R->Suit?FRig::For(R->Suit->GetSkeletalMeshAsset()):nullptr;const auto Bone=[&](int32 s){return Rig?R->Suit->GetBoneLocation(R->Suit->GetBoneName(Rig->Bone[s])):Home+FVector(30,0,40);};
  FVector To=Home+FVector(14,0,30),Way;float Wide=44;double Far=330;
  switch(View){case 0:Way=FVector(.86,.5,.12);break;case 1:Way=FVector(.02,1,.05);break;case 2:Way=FVector(.3,-1,.05);break;case 3:Way=FVector(.35,0,1);Far=270;break;
   case 4:To=Bone(SHandR)+FVector(6,0,0);Way=FVector(.25,1,.2);Far=75;Wide=36;break;default:To=Bone(SHandL)+FVector(5,0,0);Way=FVector(.35,-1,-.1);Far=75;Wide=36;}
  const FVector From=To+Way.GetSafeNormal()*Far;Lens->SetActorLocationAndRotation(From,(To-From).Rotation());Lens->GetCameraComponent()->SetFieldOfView(Wide);
 }
 // View 6 is what the player sees of their own hands, 7 and 8 the same hands from the right and from the left.
 // "sight" looks through the sights there, "load30" stops the reload at 30 of 100.
 void Own(APlayerController* PC,ARunner* P,int32 Gun,const FString& Way,float Left,bool On,int32 Side){
  if(const bool Aims=On&&Way==TEXT("sight");Aims!=Sights){Sights=Aims;PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::RightMouseButton,Aims?IE_Pressed:IE_Released,Aims?1.f:0.f));}
  if(!On){if(PC->GetViewTarget()!=Lens.Get()){PC->SetViewTarget(Lens.Get());P->SetActorHiddenInGame(true);}return;}
  P->Owned|=8|16|32;P->Tool=Gun>20?2:Gun;P->Sidearm=Gun>20?uint8(Gun-20):0;P->Shells=64;P->Carbine=300;if(Way.StartsWith(TEXT("load"))){P->ReloadLength=2;P->ReloadTime=Left;}else P->ReloadTime=0;
  if(Side){TArray<USceneComponent*> Parts;P->View->GetChildrenComponents(true,Parts);for(auto C:Parts)if(auto M=Cast<UPrimitiveComponent>(C))M->SetOnlyOwnerSee(false);if(P->Suit)P->Suit->SetVisibility(false,true);P->SetActorHiddenInGame(false);if(PC->GetViewTarget()!=Lens.Get())PC->SetViewTarget(Lens.Get());
   const FTransform E=P->Eye->GetComponentTransform();const FVector To=E.TransformPositionNoScale(FVector(34,4,-13)),From=To+E.TransformVectorNoScale(FVector(-.12,Side,.06))*58;Lens->SetActorLocationAndRotation(From,(To-From).Rotation());Lens->GetCameraComponent()->SetFieldOfView(54);return;}
  if(PC->GetViewTarget()!=P){PC->SetViewTarget(P);P->SetActorHiddenInGame(false);}
 }
 void Step(UWorld* W,float D){
  const auto PC=W->GetFirstPlayerController();auto S=W->GetGameState<AField>();if(Done||!PC||!S||W->GetTimeSeconds()<4)return;const auto P=Cast<ARunner>(PC->GetPawn());if(!P)return;if(!In.IsValid())Begin(W,PC,P);if(In.Get()!=W)return;
  P->Immunity=2;S->Clock=900;for(TActorIterator<AHollow> Z(W);Z;++Z)Z->SetActorHiddenInGame(true);T+=D;All+=D;
  const float Each=At<0?2.5f:Film?1.1f:At>0&&Shots[At].Way==Shots[At-1].Way&&Shots[At].Gun==Shots[At-1].Gun&&Shots[At].Who==Shots[At-1].Who?.45f:1.5f;
  if(T>=Each){T=0;At++;{FScopeLock Lock(&Gate);Stage=Shots.IsValidIndex(At)?FString::Printf(TEXT(" in %d %s"),Shots[At].Gun,*Shots[At].Way):FString();}if(At>=Shots.Num()){Done=true;UE_LOG(LogTemp,Display,TEXT("GRIPSHOW done, %d pictures, feet measured %d times"),Pics,Steps_);PC->ConsoleCommand(TEXT("quit"));return;}UE_LOG(LogTemp,Display,TEXT("GRIPSHOW %d: man %d gun %d %s from %d at picture %d"),At,Shots[At].Who,Shots[At].Gun,*Shots[At].Way,Shots[At].View,Pics);}
  const auto& Q=Shots[FMath::Max(At,0)];if(JointTest()&&At>=0)if(auto R=Men[Q.Who].Get())Soles_(R,D);for(int32 k=0;k<2;k++)if(auto R=Men[k].Get())Put(R,Q.Gun,Q.Way,k==Q.Who&&Q.View<6);const auto R=Men[Q.Who].Get();if(!R)return;
  const float Left=Q.Way==TEXT("load")?2*(1-FMath::Min(.99f,T/Each)):Q.Way.StartsWith(TEXT("load"))?2-FCString::Atoi(*Q.Way+4)*.02f:0;if(Left>0)R->ReloadTime=Left;Look(R,Q.View);Own(PC,P,Q.Gun,Q.Way,Left,At>=0&&Q.View>=6,Q.View==7?1:Q.View==8?-1:0);if(At<0)return;
  const float Next=Film?0:Each-.06f;const auto Snap=[&](const FString& Name){FScreenshotRequest::RequestScreenshot(Name,false,false);Pics++;};
  if(Film){if(Frame++%3==0)Snap(FString::Printf(TEXT("film_%04d"),Pics));}else if(T>=Next&&T-D<Next)Snap(FString::Printf(TEXT("%s_%d_%s_%d"),Q.Who?TEXT("t"):TEXT("f"),Q.Gun,*Q.Way,Q.View));
 }
};
static const bool GripShowOn=[]{
 FCoreDelegates::OnPostEngineInit.AddLambda([]{FString S;if(FParse::Value(FCommandLine::Get(),TEXT("GripShow="),S,false))FWorldDelegates::OnWorldTickStart.AddLambda([](UWorld* W,ELevelTick,float D){if(W&&W->IsGameWorld())FGripShow::Get().Step(W,D);});});return true;
}();
