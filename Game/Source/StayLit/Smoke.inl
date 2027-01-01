// The smoke a bloater leaves behind, and what it does to someone who breathes it. Included by Ward.cpp.
// A burst leaves a cloud for about seven seconds. It does no harm. It slows whoever stands in it (Winded in Hazards.inl), clouds
// their eyes and makes them cough: the gun goes down, a hand comes up to the mouth, three coughs, and the gun comes back.
//
// Every machine keeps its own list of clouds, filled by the burst itself. The server decides who breathes how much (Smoke) and who
// coughs (Cough). The player's own game works out the same Smoke for itself (SmokeSeen): both sides then slow down at the same
// place and not a moment apart, so nothing is pulled back. Clouds are timed by the world's clock, which stands still in a pause.
// Lit::Calm() and "camera movement" off leave a mild blur and a paler picture: nothing doubles, sways or jerks.
namespace Night { void SmokePuff(AGunFX* F,const FVector& P,const FVector& V,float Size,float Grow,float Life,const FColor& C); } // Specials.inl
static constexpr float FumeStay=7.6f,FumeThin=6.6f,FumeWide=290,FumeHigh=190; // seconds it is drawn, seconds it chokes, and how far it reaches
static constexpr float CoughLong=1.6f,CoughTimes[]={.38f,.72f,1.04f};static constexpr int32 FumeMost=8;
struct FFumes {FVector P=FVector::ZeroVector;double Born=0;float Next=0;};
static TMap<TWeakObjectPtr<const AField>,TArray<FFumes>>& AllFumes(){static TMap<TWeakObjectPtr<const AField>,TArray<FFumes>> All;return All;}
static void SmokeAt(AField* S,const FVector& P){
 auto& All=AllFumes();for(auto It=All.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();
 auto& Q=All.FindOrAdd(S);if(Q.Num()>=FumeMost)Q.RemoveAt(0);FFumes C;C.P=P;C.Born=S->GetWorld()->GetTimeSeconds();Q.Add(C);
}
static void SmokeGone(const AField* S){if(auto Q=AllFumes().Find(S))Q->Reset();}
// Whether this survivor has their head in one. It does not come through walls.
static bool SmokeAround(const AField* S,const ARunner* R){
 const auto Q=AllFumes().Find(S);if(!Q||Q->IsEmpty())return false;const double Now=S->GetWorld()->GetTimeSeconds();const FVector Head=R->GetActorLocation()+FVector(0,0,R->bIsCrouched?20:55);
 for(const auto& C:*Q){
  const float Age=float(Now-C.Born);if(Age<.2f||Age>FumeThin||FMath::Abs(Head.Z-C.P.Z)>FumeHigh||FVector::Dist2D(Head,C.P)>FumeWide*FMath::Min(1.f,.55f+Age*.6f))continue;
  FHitResult H;if(!S->GetWorld()->LineTraceSingleByObjectType(H,C.P+FVector(0,0,20),Head,FCollisionObjectQueryParams(ECC_WorldStatic)))return true;
 }
 return false;
}
// Thin and sickly, in the colour of the burst, turning slowly on the spot. A handful of large puffs for each cloud, fewer when it
// is far away or there are many. The faint light is what makes it a warning in the dark.
static void SmokeDraw(AField* S,ARunner* P,float D){
 const auto Q=AllFumes().Find(S);auto F=AGunFX::Get(S);if(!Q||Q->IsEmpty()||!F)return;const double Now=S->GetWorld()->GetTimeSeconds();const FVector Eyes=P->Eye->GetComponentLocation();const auto Any=[](float A,float B){return FMath::FRandRange(A,B);};
 for(int32 i=Q->Num()-1;i>=0;i--){
  auto& C=(*Q)[i];const float Age=float(Now-C.Born);if(Age>FumeStay||Age<0){Q->RemoveAt(i);continue;}
  const double Far=FVector::Dist(Eyes,C.P);if(Far>5200)continue;const float There=FMath::Min(1.f,Age*2.5f)*FMath::Clamp((FumeStay-Age)/1.8f,0.f,1.f);
  F->Glimmer(C.P+FVector(0,0,25),FLinearColor(.72f,.85f,.12f),170*There,430);
  if((C.Next-=D)>0)continue;C.Next=(Far>2600?.22f:.11f)*FMath::Max(1.f,Q->Num()/3.f);if(There<.05f)continue;
  const float A=Any(0,2*PI),R=FumeWide*.86f*FMath::Min(1.f,.4f+Age*.6f)*FMath::Sqrt(Any(0,1));const FVector Out(FMath::Cos(A),FMath::Sin(A),0),At=C.P+Out*R+FVector(0,0,Any(-62,80));
  if(FVector::DistSquared(At,Eyes)<FMath::Square(85.))continue; // one right on the lens would be a flash of plain colour
  const uint8 G=uint8(Any(108,134));Night::SmokePuff(F,At,FVector(-Out.Y,Out.X,0)*Any(10,26)+Out*Any(-6,14)+FVector(0,0,Any(2,14)),Any(48,76),Any(46,84),Any(2.2f,3.2f),FColor(uint8(G*.94f),G,uint8(G*.34f),uint8(Any(74,112)*There)));
 }
}
// ---- the fit: what each survivor needs for it, and for their own eyes
struct FLungs {
 int32 Said=0;float Nod=0,NodSpeed=0,Doubt=0;bool Sought=false,Veiled=false;
 TWeakObjectPtr<UPoseableMeshComponent> Hand;TWeakObjectPtr<USkeletalMeshComponent> Bare;TArray<FName> Left;FVector Knuckle=FVector::ZeroVector;FQuat Turn=FQuat::Identity;
 FVector4 Rich=FVector4(1,1,1,1),RichSet=Rich,Hard=Rich,HardSet=Rich;float Focus=0,FocusSet=0,Stop=0,StopSet=0;
};
static FLungs& LungsOf(const ARunner* R){
 static TMap<TWeakObjectPtr<const ARunner>,FLungs> All;if(auto Found=All.Find(R))return *Found;
 for(auto It=All.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();return All.Add(R);
}
static float CoughEase(float T,float A,float B){return FMath::SmoothStep(A,B,T);}
// Three takes a voice: CoughM0 to 2 for the two men, CoughF0 to 2 for the two women. Without them the fit is silent.
static USoundBase* CoughSound(AField* S,bool Man,int32 Take){
 static TSet<FString> Missing;const FString Name=FString::Printf(TEXT("Cough%s%d"),Man?TEXT("M"):TEXT("F"),Take);if(Missing.Contains(Name))return nullptr;
 auto W=LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/Guns/Audio/%s.%s"),*Name,*Name),nullptr,LOAD_NoWarn);if(W)S->Loaded.AddUnique(W);else Missing.Add(Name);return W;
}
// The left arm leaves the gun as one piece. A copy of the arms in the pose they are in right now, with everything but that arm
// folded away, hangs on the head; the arms themselves go on without it, so a reload, a shot or a swap of guns never notices.
static void CoughHand(ARunner* P,FLungs& L){
 auto Arms=P->Arms.Get();if(!Arms||!Arms->GetSkeletalMeshAsset()||Arms->GetNumComponentSpaceTransforms()<1||!P->View->GetVisibleFlag()){UE_LOG(LogTemp,Display,TEXT("COUGH without a hand"));return;}
 auto H=NewObject<UPoseableMeshComponent>(P);H->SetupAttachment(P->Eye);H->SetSkinnedAssetAndUpdate(Arms->GetSkeletalMeshAsset());H->SetCollisionEnabled(ECollisionEnabled::NoCollision);H->SetBoundsScale(4);
 H->SetOnlyOwnerSee(true);H->SetCastShadow(false);H->SetLightingChannels(Arms->LightingChannels.bChannel0,Arms->LightingChannels.bChannel1,Arms->LightingChannels.bChannel2);
 for(int32 i=0;i<Arms->GetNumMaterials();i++)H->SetMaterial(i,Arms->GetMaterial(i));
 H->RegisterComponent();H->CopyPoseFromSkeletalComponent(Arms);
 TArray<FName> Names;H->GetBoneNames(Names);const auto Spot=[&](const TCHAR* Part,FVector& Out){for(FName N:Names)if(N.ToString().StartsWith(Part)){Out=H->GetBoneLocationByName(N,EBoneSpaces::ComponentSpace);return true;}return false;};
 FVector Wrist,Middle,First,Last;
 if(!Spot(TEXT("L_wrist"),Wrist)||!Spot(TEXT("L_middle1"),Middle)||!(Spot(TEXT("L_point1"),First)||Spot(TEXT("L_index1"),First))||!(Spot(TEXT("L_pink1"),Last)||Spot(TEXT("L_pinky1"),Last)||Spot(TEXT("L_ring1"),Last))){
  FString All;for(FName N:Names)All+=N.ToString()+TEXT(" ");UE_LOG(LogTemp,Display,TEXT("COUGH no left hand on %s: %s"),*GetNameSafe(Arms->GetSkeletalMeshAsset()),*All);H->DestroyComponent();return;}
 L.Left.Reset();const auto Place=[](const FString& T){int32 At=INDEX_NONE;return T.FindLastChar(TEXT('_'),At)?FCString::Atoi(*T+At+1):0;};int32 Left=999,Most=999;
 for(FName N:Names){const FString T=N.ToString();if(T.StartsWith(TEXT("L_")))Left=FMath::Min(Left,Place(T));if(T.StartsWith(TEXT("R_")))Most=FMath::Min(Most,Place(T));}
 for(int32 i=0;i<Names.Num();i++){
  const FString T=Names[i].ToString();
  // The joints of the fingers hang on neither arm, and with both hands on a pistol the nearer wrist can be the wrong one. The number
  // at the end of a name is its place in the first skeleton, where all of the left arm comes before the right.
  if(T.StartsWith(TEXT("L_"))||(T.StartsWith(TEXT("Joint"))&&Place(T)>=Left&&Place(T)<Most))L.Left.Add(Names[i]);}
 // Bones the arm hangs on keep their size, or the arm would shrink with them.
 TSet<FName> Keep(L.Left);for(FName N:L.Left)for(FName Up=H->GetParentBone(N);!Up.IsNone()&&!Keep.Contains(Up);Up=H->GetParentBone(Up))Keep.Add(Up);
 const FTransform Palm(FQuat::Identity,Wrist*.35+Middle*.65,FVector(.001)); // a few points of the glove lean on the gun or the other hand: all that is folded away goes inside the palm, where a stretched corner cannot show
 for(FName N:Names)if(!Keep.Contains(N))H->SetBoneTransformByName(N,Palm,EBoneSpaces::ComponentSpace);
 // The pickaxe was made for a hand low on the handle: its sleeve ends in sight. That arm goes on straight, out of the picture.
 FVector Bend;if(P->Tool==0&&Spot(TEXT("L_elbow"),Bend))for(FName N:L.Left)if(N.ToString().StartsWith(TEXT("L_arm"))){
  FName Fore;for(FName M:L.Left)if(M.ToString().StartsWith(TEXT("L_elbow")))Fore=M;const FTransform Kept=H->GetBoneTransformByName(Fore,EBoneSpaces::ComponentSpace);FTransform Up=H->GetBoneTransformByName(N,EBoneSpaces::ComponentSpace);
  const FQuat Straight=FQuat::FindBetweenNormals((Up.GetLocation()-Bend).GetSafeNormal(),(Bend-Wrist).GetSafeNormal());Up.SetLocation(Bend+Straight.RotateVector(Up.GetLocation()-Bend));Up.SetRotation(Straight*Up.GetRotation());
  H->SetBoneTransformByName(N,Up,EBoneSpaces::ComponentSpace);H->SetBoneTransformByName(Fore,Kept,EBoneSpaces::ComponentSpace);break;}
 H->RefreshBoneTransforms();WearSleeves(P,H,P->GunLook());
 // How far the hand has to turn: fingers across the face and up a little, palm to the mouth, thumb on top.
 L.Knuckle=Middle;L.Turn=FRotationMatrix::MakeFromXY(FVector(.10,.88,.46),FVector(.22,-.44,.87)).ToQuat()*FRotationMatrix::MakeFromXY(Middle-Wrist,First-Last).ToQuat().Inverse();L.Hand=H;
}
static void CoughBare(ARunner* P,FLungs& L,bool Off){ // the arm that left is not drawn on the gun
 if(auto Was=L.Bare.Get())if(!Off||Was!=P->Arms){for(FName N:L.Left)Was->UnHideBoneByName(N);}L.Bare.Reset();
 if(Off&&P->Arms&&L.Hand.IsValid()){for(FName N:L.Left)P->Arms->HideBoneByName(N,PBO_None);L.Bare=P->Arms.Get();}
}
// Only the hand goes, for a menu or another gun. The fit itself runs on: the server counts it too, and takes no shots until it is over.
static void CoughDrop(ARunner* P){auto& L=LungsOf(P);CoughBare(P,L,false);if(auto H=L.Hand.Get()){DropSleeves(H);H->DestroyComponent();}L.Hand.Reset();}
static void CoughEnd(ARunner* P){if(P->CoughAt<0)return;P->CoughAt=-1;CoughDrop(P);}
// Called once the gun has its place for this frame: it goes down and away, and the hand comes up.
static void CoughView(ARunner* P){
 auto& L=LungsOf(P);const float T=P->CoughAt,Down=CoughEase(T,0,.26f)-CoughEase(T,1.22f,1.58f),Up=CoughEase(T,.05f,.33f)-CoughEase(T,1.2f,1.55f);
 P->View->SetRelativeLocation(P->View->GetRelativeLocation()+FVector(-2.5,3.2,-9.5)*Down);P->View->SetRelativeRotation(P->View->GetRelativeRotation().Quaternion()*FRotator(-27*Down,7*Down,16*Down).Quaternion());
 if((L.Bare.IsValid()||L.Bare.IsStale())&&L.Bare.Get()!=P->Arms){CoughDrop(P);return;} // another gun, whose bones have other names
 auto H=L.Hand.Get();if(!H||!P->Arms)return;if(!L.Bare.IsValid())CoughBare(P,L,true);
 const FTransform From=P->Arms->GetComponentTransform().GetRelativeTransform(P->Eye->GetComponentTransform());
 const FVector Mouth=FVector(12.2,.6,-7.3)+FVector(-1.5,-.2,.7)*FMath::Clamp(L.Nod,-.4f,1.2f),Size=FMath::Lerp(From.GetScale3D(),FVector(.5),double(Up));const FQuat Turn=FQuat::Slerp(From.GetRotation(),L.Turn,Up);
 const FVector Hand=FMath::Lerp(From.TransformPosition(L.Knuckle),Mouth,double(Up))+FVector(1.5,-3,-2)*FMath::Sin(Up*PI);
 H->SetRelativeTransform(FTransform(Turn,Hand-Turn.RotateVector(L.Knuckle*Size),Size));
}
// Reduced motion, or the camera's own switch: no swaying and nothing double. -SmokeCalm shows that without touching the settings.
static bool SmokeFull(const ARunner* P){static const bool Still=FParse::Param(FCommandLine::Get(),TEXT("SmokeCalm"));return P->FullMotion&&!Lit::Calm()&&!Still;}
// The head: down with every cough, and unsteady for as long as the smoke is in it.
static void SmokeHead(ARunner* P,FRotator& Look){
 if(P->CoughAt<0&&P->SmokeSeen<=0)return;const bool Full=SmokeFull(P);const float T=P->GetWorld()->GetTimeSeconds(),Dizzy=Full?FMath::SmoothStep(.1f,1.f,P->SmokeSeen):0;
 Look.Pitch=FMath::Clamp(Look.Pitch-LungsOf(P).Nod*(Full?3.6f:.8f)+.5f*Dizzy*FMath::Sin(T*1.13f),-89.,89.);Look.Yaw+=.7f*Dizzy*FMath::Sin(T*.81f+1);Look.Roll+=1.7f*Dizzy*FMath::Sin(T*1.31f);
}
// The eyes: soft, pale, and two of everything, drifting apart and together. M_Haze (Pipeline/Bodycam/haze.py) does all of it in one
// pass. Without it the lens pulls the colours apart, the camera loses its focus and the grade goes pale, which is close.
static void SmokeEyes(ARunner* P){
 auto& L=LungsOf(P);const float K=FMath::SmoothStep(0.f,1.f,P->SmokeSeen);auto& PP=P->Eye->PostProcessSettings;if(K<=0&&!L.Veiled)return;
 const bool Full=SmokeFull(P),Lens=(P->PostEffects&32)!=0;const float T=P->GetWorld()->GetTimeSeconds(),Drift=.5f+.38f*FMath::Sin(T*1.55f)+.12f*FMath::Sin(T*3.7f+1),Jolt=FMath::Max(0.f,L.Nod);
 if(!L.Sought){L.Sought=true;static const bool Plain=FParse::Param(FCommandLine::Get(),TEXT("NoHaze"));if(!Plain)if(auto Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Bodycam/M_Haze.M_Haze"),nullptr,LOAD_NoWarn))P->Haze=UMaterialInstanceDynamic::Create(Base,P);UE_LOG(LogTemp,Display,TEXT("SMOKE eyes with %s"),P->Haze?TEXT("M_Haze"):TEXT("the lens"));}
 if(P->Haze){
  P->Haze->SetScalarParameterValue(TEXT("Breath"),K);P->Haze->SetScalarParameterValue(TEXT("Soft"),K*(Full?3.4f:2.2f));
  P->Haze->SetScalarParameterValue(TEXT("ApartX"),Full?K*(.0025f+.0145f*Drift+.005f*Jolt):0);P->Haze->SetScalarParameterValue(TEXT("ApartY"),Full?K*.0038f*FMath::Sin(T*.93f+1):0);
  PP.AddBlendable(P->Haze,K>.001f?1:0);L.Veiled=K>0;return;}
 // What the settings page wrote since the last frame is the new state to go back to.
 if(!L.Veiled||PP.ColorSaturation!=L.RichSet)L.Rich=PP.ColorSaturation;if(!L.Veiled||PP.ColorContrast!=L.HardSet)L.Hard=PP.ColorContrast;
 if(!L.Veiled||PP.DepthOfFieldFocalDistance!=L.FocusSet)L.Focus=PP.DepthOfFieldFocalDistance;if(!L.Veiled||PP.DepthOfFieldFstop!=L.StopSet)L.Stop=PP.DepthOfFieldFstop;
 L.Veiled=K>0;const bool Sharp=L.Focus<=0;
 PP.ColorSaturation=L.RichSet=L.Veiled?FVector4(L.Rich.X*(1-.05f*K),L.Rich.Y,L.Rich.Z*(1-.22f*K),L.Rich.W*(1-.5f*K)):L.Rich;PP.ColorContrast=L.HardSet=L.Veiled?FVector4(L.Hard.X,L.Hard.Y,L.Hard.Z,L.Hard.W*(1-.2f*K)):L.Hard;
 PP.DepthOfFieldFocalDistance=L.FocusSet=L.Veiled?FMath::Lerp(Sharp?600.f:L.Focus,12.f,K):L.Focus;PP.DepthOfFieldFstop=L.StopSet=L.Veiled?FMath::Lerp(Sharp?32.f:L.Stop,Full?4.8f:7.5f,K):L.Stop; // in focus right before the face, or the hand at the mouth would be a smear
 if(auto M=P->LensMaterial.Get()){M->SetScalarParameterValue(TEXT("Fringe"),(Lens?.0009f:0)+(Full?K*(.006f+.034f*Drift+.012f*Jolt):0));M->SetScalarParameterValue(TEXT("Shade"),(Lens?.62f:0)*(1-.5f*K));}
}
// ---- -SmokeTest, alone in a district: a bloater dies beside the survivor, who breathes it, slows down, coughs, walks out of it and is
// as before. Then the same while immune. Runs without a screen in about 25 s.
static void SmokeTest(ARunner* P,AField* S,float D){
 static const bool Wanted=FParse::Param(FCommandLine::Get(),TEXT("SmokeTest"));static int32 Turn=0,Bad=0,Fits=0,Shots=0;static uint8 Last=0;static float Time=0,First=0,Second=0,Long=0,Low=9999;static FVector Home=FVector::ZeroVector;
 if(!Wanted||Turn<0||S->District<0||!S->TownNav.IsValid()||P->GetWorld()->GetTimeSeconds()<3)return;
 const auto Ok=[&](const TCHAR* What,bool Good,double Got){Bad+=!Good;UE_LOG(LogTemp,Display,TEXT("SMOKE %s %s, %.2f"),Good?TEXT("PASS"):TEXT("FAIL"),What,Got);};const auto Go=[&]{Turn++;Time=0;};
 const auto Move=P->GetCharacterMovement();const float Walk=430*Quick(P);
 // Beside them, where nothing stands between.
 const auto Burst=[&]{const FVector Me=P->GetActorLocation();for(int32 i=0;i<24;i++){const FVector Q=Me+FRotator(0,i*15.f,0).Vector()*190;FHitResult H;if(P->GetWorld()->LineTraceSingleByObjectType(H,Me,Q,FCollisionObjectQueryParams(ECC_WorldStatic))||!P->GetWorld()->LineTraceSingleByObjectType(H,Q,Q-FVector(0,0,260),FCollisionObjectQueryParams(ECC_WorldStatic)))continue;
   if(auto Z=S->Spawn(H.ImpactPoint,Bloater,Hunting,true)){Z->Hit(9999,FVector::ForwardVector);return true;}}return false;};
 S->Phase=0;S->Clock=90;if(Turn<6)P->Life=100;const bool New=Time==0;Time+=D;
 switch(Turn){
 case 0:P->Immunity=0;Home=P->GetActorLocation();P->ApplyGait(0);Ok(TEXT("walks at full speed before"),FMath::IsNearlyEqual(Move->MaxWalkSpeed,Walk,.1f),Move->MaxWalkSpeed);Ok(TEXT("a bloater bursts"),Burst(),0);Last=P->Cough;Shots=P->Shots;Go();break;
 case 1:
  P->Immunity=0;P->Clip=12;P->AutoFire=P->Coughing();Low=FMath::Min(Low,Move->MaxWalkSpeed);if(P->Cough!=Last){Last=P->Cough;Fits++;(Fits==1?First:Second)=Time;}Long=FMath::Max(Long,P->CoughAt);
  if(Time<6)return;P->AutoFire=false;
  Ok(TEXT("the smoke fills the lungs"),P->Smoke>.99f,P->Smoke);Ok(TEXT("it takes the speed down to 60%"),FMath::IsNearlyEqual(Low,Walk*.6f,1.f),Low/Walk);P->ApplyGait(1);Ok(TEXT("and the sprint too"),FMath::IsNearlyEqual(Move->MaxWalkSpeed,700*Quick(P)*.6f,1.f),Move->MaxWalkSpeed);P->ApplyGait(0);
  Ok(TEXT("the first fit comes with the first breath"),First>.1f&&First<1.2f,First);Ok(TEXT("the second three to four seconds later"),Fits==2&&Second-First>3&&Second-First<4.2f,Second-First);Ok(TEXT("a fit lasts its time"),Long>1.5f&&Long<1.7f,Long);
  Ok(TEXT("no shot during a fit"),P->Shots==Shots,P->Shots-Shots);Go();break;
 case 2:if(New)P->SetActorLocation(Home+FVector(0,0,900),false,nullptr,ETeleportType::TeleportPhysics);P->GetCharacterMovement()->Velocity=FVector::ZeroVector;if(P->Smoke>0&&Time<4){P->SetActorLocation(Home+FVector(0,0,900),false,nullptr,ETeleportType::TeleportPhysics);return;}
  Ok(TEXT("outside it clears in two and a half seconds"),Time>2.2f&&Time<2.8f,Time);Ok(TEXT("the old speed is back exactly"),Move->MaxWalkSpeed==430*Quick(P)&&Move->MaxWalkSpeedCrouched==205*Quick(P),Move->MaxWalkSpeed);P->SetActorLocation(Home,false,nullptr,ETeleportType::TeleportPhysics);Go();break;
 case 3:P->Immunity=0;if(Time<4)return;Ok(TEXT("the cloud is gone after eight seconds"),P->Smoke==0&&!SmokeAround(S,P),P->Smoke);Ok(TEXT("the fit is over"),!P->Coughing(),P->CoughAt);Last=P->Cough;P->Immunity=9;Ok(TEXT("another bursts"),Burst(),0);Go();break;
 case 4:P->Immunity=9;if(Time<2)return;Ok(TEXT("someone immune breathes nothing"),P->Smoke==0&&P->Cough==Last&&SmokeAround(S,P),P->Smoke);P->Immunity=0;Go();break;
 case 5:P->Immunity=0;if(Time<1)return;Ok(TEXT("and does once that is over"),P->Smoke>.9f&&P->Coughing(),P->Smoke);P->Life=0;P->Bleed=25;Go();break;
 case 6:P->Life=0;if(Time<.2f)return;Ok(TEXT("someone down stops coughing"),P->Smoke==0&&!P->Coughing(),P->CoughAt);P->Life=100;UE_LOG(LogTemp,Display,TEXT("SMOKE TEST done, %d failed"),Bad);Turn=-1;break;
 }
}
// -SmokePair on a host and a guest: bloaters burst beside the guest, who walks to and fro through what they leave. Both write down
// what they think of the guest twice a second; the numbers have to agree but for the time a message takes.
static void SmokePair(ARunner* P,AField* S,float D){
 static const bool Wanted=FParse::Param(FCommandLine::Get(),TEXT("SmokePair"));static float Say=0,Next=9,Clock=0;if(!Wanted||S->District<0)return;Clock+=D;
 if(!P->HasAuthority()){const float Way=FMath::Fmod(Clock,5.f)<2.5f?1:-1;P->AddMovementInput(FVector(1,0,0),Way);if((Say-=D)<=0){Say=.5f;UE_LOG(LogTemp,Display,TEXT("PAIR guest breathed %.2f of %.2f, may walk %.0f, walks %.0f, fit %.2f at %.0f"),P->SmokeSeen,P->Smoke,P->GetCharacterMovement()->MaxWalkSpeed,P->GetVelocity().Size2D(),P->CoughAt,P->GetActorLocation().X);}return;}
 ARunner* A=nullptr;for(TActorIterator<ARunner> R(P->GetWorld());R;++R)if(*R!=P&&R->GetController())A=*R;if(!A){Clock=0;return;}
 S->Phase=0;S->Clock=90;P->Immunity=9;A->Immunity=0;A->Life=100;
 if(Clock>Next){Next=Clock+12;S->Effect(FxBurst,A->GetActorLocation()+FVector(60,60,0),A->GetActorLocation(),420);UE_LOG(LogTemp,Display,TEXT("PAIR a burst"));}
 if((Say-=D)<=0){Say=.5f;UE_LOG(LogTemp,Display,TEXT("PAIR host: guest breathed %.2f, may walk %.0f, walks %.0f, fit %.2f at %.0f"),A->Smoke,A->GetCharacterMovement()->MaxWalkSpeed,A->GetVelocity().Size2D(),A->CoughAt,A->GetActorLocation().X);}
}
void ARunner::SmokeStep(float D){
 auto S=GetWorld()->GetGameState<AField>();if(!S||GetWorld()->IsPaused())return;const bool Mine=Ours(),Boss=HasAuthority();
 static float Hold=9;static const bool Told=[]{FParse::Value(FCommandLine::Get(),TEXT("CoughHold="),Hold);return FParse::Param(FCommandLine::Get(),TEXT("Breathe"));}(); // test steps make the survivor immune; -Breathe lets the smoke through all the same, -CoughHold=.5 stops the fit there for a picture
 // ---- how much is in the lungs: half a second to fill them, two and a half to clear them
 const bool In=(Boss||Mine)&&S->District>=0&&S->Phase<3&&Life>0&&SmokeAround(S,this);const auto Fill=[&](float X,bool Breathes){return Life<=0?0.f:Breathes?FMath::Min(1.f,X+2*D):FMath::Max(0.f,X-.4f*D);};
 const float Was=SmokeSeen;
 if(Boss)SmokeSeen=Smoke=Fill(Smoke,In&&(Immunity<=0||Told));
 else if(Mine){ // the server may know better, for one: someone who just got up is immune for a while
  auto& L=LungsOf(this);if(Life<=0||GetGameTimeSinceCreation()<1)L.Doubt=1.5f;else L.Doubt=In&&Smoke<=0?L.Doubt+D:Smoke>0?0.f:FMath::Max(0.f,L.Doubt-D);if(L.Doubt>1.5f)L.Doubt=1.5f;SmokeSeen=Fill(SmokeSeen,In&&L.Doubt<.6f);
 }else SmokeSeen=FMath::FInterpTo(SmokeSeen,Smoke,D,8);
 if(SmokeSeen!=Was){ApplyGait(GaitMode);if(Shaken>0)GetCharacterMovement()->MaxWalkSpeed*=.55f;}
 // ---- a fit on the first breath, and another every three to four seconds in there
 if(Boss){CoughNext=FMath::Max(0.f,CoughNext-D);if(In&&Smoke>.4f&&CoughNext<=0){Cough=Cough%250+1;CoughNext=FMath::FRandRange(3.1f,4.f);ForceNetUpdate();}}
 const bool Busy=Mine&&!Hosting()&&(Menu!=0||Fetch>=0||!View->GetVisibleFlag());if(Life<=0)CoughEnd(this);else if(Busy&&CoughAt>=0)CoughDrop(this);
 if(CoughSeen!=Cough){
  const bool Old=GetGameTimeSinceCreation()<1;CoughSeen=Cough;
  if(!Old&&Life>0){CoughEnd(this);CoughAt=0;auto& L=LungsOf(this);L.Said=0;if(Mine&&!Hosting()&&!Busy){CoughHand(this,L);if(auto F=AGunFX::Get(this))F->Cue(TEXT("Pocket"),.5f,1.15f);}}
 }else if(CoughAt>=0&&(CoughAt=FMath::Min(CoughAt+D,FMath::Max(Hold,CoughAt)))>=CoughLong)CoughEnd(this);
 if(!Hosting()){
  auto& L=LungsOf(this);
  if(CoughAt>=0&&L.Said<int32(UE_ARRAY_COUNT(CoughTimes))&&CoughAt>=CoughTimes[L.Said]){
   static const float Force[]={1,.78f,.92f};const int32 k=L.Said++;L.NodSpeed+=34*Force[k];
   if(auto W=CoughSound(S,Figure<2||Figure==255,(Cough+k)%3)){ // each of the four has a voice of their own
    const float Pitch=(Figure==1?.94f:Figure==3?1.05f:1.f)*FMath::FRandRange(.98f,1.02f);if(Mine)UGameplayStatics::PlaySound2D(this,W,.8f*Force[k],Pitch);else UGameplayStatics::PlaySoundAtLocation(this,W,GetActorLocation()+FVector(0,0,62),FRotator::ZeroRotator,1.1f*Force[k],Pitch,0,FAtmosphere::Spatial(this,2600));}
   if(Mine&&SmokeFull(this))Trauma=FMath::Max(Trauma,.24f);
  }
  for(int32 i=0;i<3;i++){const float Step_=FMath::Min(D,.06f)/3;L.NodSpeed+=(-L.Nod*260-L.NodSpeed*23)*Step_;L.Nod+=L.NodSpeed*Step_;}
  if(Mine){SmokeEyes(this);SmokeDraw(S,this,D);}
 }
 if(Mine&&Boss)SmokeTest(this,S,D);if(Mine)SmokePair(this,S,D);
}
