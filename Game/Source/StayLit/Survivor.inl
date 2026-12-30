// The body other players see: one of four survivors on the captured skeleton. Legs follow the way they move, the chest
// and the gun follow the way they look, and both hands are placed on the gun. Included by Ward.cpp.
// Holds are measured from the chest: forward, right, up.
static FTransform AimHold(int32 Tool,bool Small){
 const double Near=Small?.80:1;
 if(Tool==0)return FTransform(FRotationMatrix::MakeFromXZ(FVector(1,.25,-.1),FVector(.30,-.50,.81)).ToQuat(),FVector(31*Near,3,-7));
 if(Tool==2||Tool==4)return FTransform(FQuat::Identity,FVector(43*Near,4,Small?9:11));
 return FTransform(FQuat::Identity,FVector(Tool==3?24*Near:26*Near,11*Near,Small?6:8));
}
static FTransform LowHold(int32 Tool,bool Small){
 const double Near=Small?.84:1;if(Tool==0)return AimHold(0,Small);
 return Tool==2||Tool==4?FTransform(FRotator(-38,-16,0),FVector(27*Near,4,-18*Near)):FTransform(FRotator(-25,-42,8),FVector(Small?14:18,Small?11:13,Small?-13:-15));
}
// Puts the hands on a gun held at Hold. Load, 0 to 1, takes the left hand off to Aside, which is measured from the chest.
static void TakeHold(FInfectedPose& W,const FTransform& Hold,int32 Tool,float Load=0,const FVector& Aside=FVector::ZeroVector){
 W.Hold=true;
 const auto Grip=[&](int32 s,const FVector& Middle,FVector Fingers,FVector Palm){
  // Middle is where the closed hand goes around. The wrist sits behind the knuckles and to the back of the palm.
  Fingers.Normalize();Palm=(Palm-Fingers*(Palm|Fingers)).GetSafeNormal();W.Hand[s]=Hold.TransformPosition(Middle-Fingers*8.2-Palm*3.4);W.Palm[s]=Hold.GetRotation()*FRotationMatrix::MakeFromYZ(s?Fingers:-Fingers,-Palm).ToQuat();};
 if(Tool==0){Grip(1,FVector(0,0,-19),FVector(.80,-.10,.35),FVector(-.1,-1,0));Grip(0,FVector(0,0,9),FVector(.72,.30,.30),FVector(.1,1,0));}
 else{
  Grip(1,FVector(-2.2,.2,-5),FVector(.86,-.10,-.46),FVector(-.1,-1,-.1));
  if(Tool==2||Tool==4)Grip(0,FVector(-.6,-.8,-6.6),FVector(.82,.34,-.40),FVector(.1,1,.15));else Grip(0,FVector(Tool==3?28:19,0,Tool==3?-2.2:-.6),FVector(.62,.60,.34),FVector(-.1,.35,.93));
 }
 if(Load>0)W.Hand[0]=FMath::Lerp(W.Hand[0],Aside,double(Load));
}
// Where the gun is, seen from the right hand that holds it.
static FTransform InHand(const FInfectedPose& W,const FRig& R,const FTransform& Hold){
 const FQuat Turn=W.Palm[1]*R.Align[SHandR]*R.Face.Inverse()*R.Rest[R.Bone[SHandR]].GetRotation();return Hold.GetRelativeTransform(FTransform(Turn,W.Hand[1]));
}
void ARunner::SetFigure_Implementation(uint8 Which){Figure=FMath::Min<uint8>(Which,LookCount-1);ForceNetUpdate();}
void ARunner::Embody(float D){
 if(Hosting())return;auto& G=Guise;const bool Mine=IsLocallyControlled(),Up=Life>0;
 if(Mine&&GetController()&&(G.Ask-=D)<=0){G.Ask=1;if(Figure!=Lit::Prefs().Look)SetFigure(uint8(Lit::Prefs().Look));}
 const int32 Want=Figure<LookCount?int32(Figure):GetGameTimeSinceCreation()>3?0:-1;
 if(Want>=0&&G.Shown!=Want){
  G.Shown=Want;if(!Suit){Suit=Part<USkeletalMeshComponent>(Body);Suit->AddTickPrerequisiteActor(this);}
  if(!MakeSurvivor(Suit,Want)){UE_LOG(LogTemp,Error,TEXT("SURVIVOR %d is missing"),Want);return;}
  Suit->SetOwnerNoSee(true);Suit->SetCastHiddenShadow(true);G.Set=false;UE_LOG(LogTemp,Display,TEXT("SURVIVOR %s looks like %d"),*DisplayName,Want);
 }
 const auto Rig=Suit?FRig::For(Suit->GetSkeletalMeshAsset()):nullptr;auto Anim=Suit?Cast<UInfectedAnim>(Suit->GetAnimInstance()):nullptr;if(!Rig||!Anim)return;
 static const int32 Walk=ClipNamed(TEXT("Soldier_Walk")),Run=ClipNamed(TEXT("Soldier_Run")),Ready=ClipNamed(TEXT("Soldier_Ready")),Fallen=ClipNamed(TEXT("Soldier_Down"));if(Walk<0||Run<0||Ready<0||Fallen<0)return;
 auto& W=Anim->Want;const auto& All=Clips();const auto Move=GetCharacterMovement();const bool Small=G.Shown>1,Air=Up&&(Move->MovementMode==MOVE_Falling||Move->MovementMode==MOVE_Flying);
 const FVector V=GetVelocity();const float Speed=Up?float(V.Size2D()):0,Yaw=GetActorRotation().Yaw,Tilt=FMath::Clamp(float(FRotator::NormalizeAxis(GetBaseAimRotation().Pitch)),-58.f,62.f);const bool Going=Speed>25;
 // ---- legs: they face the way they go, or run backwards when that is closer
 if(!G.Set){G.Set=true;G.Hip=Yaw;W.Clip=Ready;W.Fade=1;G.Low=0;}
 float Off=FRotator::NormalizeAxis(G.Hip-Yaw),Goal=Off;
 if(Going){float M=FRotator::NormalizeAxis(V.Rotation().Yaw-Yaw);if(FMath::Abs(M)>112)G.Back=true;else if(FMath::Abs(M)<78)G.Back=false;if(G.Back)M=FRotator::NormalizeAxis(M+180);Goal=FMath::Clamp(M,-72.f,72.f);G.Turning=false;}
 else{G.Back=false;if(FMath::Abs(Off)>48||G.Moved)G.Turning=true;else if(FMath::Abs(Off)<5)G.Turning=false;if(G.Turning||!Up)Goal=0;}G.Moved=Going;
 Off=FMath::Clamp(FMath::FInterpTo(Off,Goal,D,Going?10.f:7.f),-80.f,80.f);G.Hip=Yaw+Off;
 const int32 Act=!Up?Fallen:Air?Run:!Going?Ready:bIsCrouched||Speed<(W.Clip==Run?215:255)?Walk:Run;
 if(Act!=W.Clip){
  const bool Match=All[Act].Distance>0&&All[W.Clip].Distance>0;const float Phase=(W.Frame-All[W.Clip].Onset)/All[W.Clip].Frames;
  W.Old=W.Clip;W.OldFrame=W.Frame;W.Fade=0;W.Clip=Act;W.Frame=Match?All[Act].Onset+Phase*All[Act].Frames:All[Act].Onset;
 }
 W.Fade=FMath::Min(1.f,W.Fade+D/(Act==Fallen||W.Old==Fallen?.45f:.2f));
 if(All[Act].Distance>0){
  const float Round=(Air?.35f:Speed/(All[Act].Distance*Rig->Leg))*D*(G.Back?-1:1);W.Frame=FMath::Fmod(W.Frame+Round*All[Act].Frames,float(All[Act].Frames));
  if(W.Old>=0&&All[W.Old].Distance>0)W.OldFrame=FMath::Fmod(W.OldFrame+Round*All[W.Old].Frames,float(All[W.Old].Frames));
 }
 W.Plant=Up&&!Air;G.Drop=FMath::FInterpTo(G.Drop,Up&&bIsCrouched?Rig->Leg*.40f:Going?0.f:Rig->Leg*.02f,D,11);W.Drop=Up?G.Drop:0;
 Body->SetRelativeLocation(FVector(0,0,-GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));Suit->SetRelativeRotation(FRotator(0,Off-Rig->Face.Rotator().Yaw,0));
 // ---- chest, head and gun
 G.Fired+=D;G.Kick*=FMath::Exp(-13*D);if(G.Shots>=0&&Shots>G.Shots){G.Kick=1;G.Fired=0;}G.Shots=Shots;
 const bool Loading=ReloadTime>0&&Up;const float T=Loading?FMath::Clamp(1-ReloadTime/FMath::Max(.01f,ReloadLength),0.f,1.f):0;if(!Mine)ReloadCues(Loading?FMath::Max(T,.001f):0,false);
 G.Low=FMath::FInterpTo(G.Low,Up&&Speed>560&&G.Fired>.7f&&!Loading?1.f:0.f,D,8);G.Load=FMath::FInterpTo(G.Load,Loading?1.f:0.f,D,9);G.Life+=D;
 const float Blade=(Tool==2||Tool==4?14.f:Tool==0?10.f:34.f)*(1-G.Low*.5f),Breath=FMath::Sin(G.Life*1.7f),Hunch=Going?-5.f*FMath::Min(1.f,Speed/430)-7*G.Low:0;
 if(Up){
  const FQuat4f Chest(FRotator3f(Tilt*.55f+Hunch-(bIsCrouched?9.f:0.f)+Breath*.5f+G.Kick*1.6f,-Off+Blade,0)),Face(FRotator3f(Tilt*.85f-2,-Off,Tool==3||Tool==5?5*(1-G.Low):0));
  W.Torso=Chest;W.Skull=Face*Chest.Inverse();
 }else{W.Torso=FQuat4f(FRotator3f(Breath*1.4f,0,0));W.Skull=FQuat4f(FRotator3f(Breath*1.5f,8*FMath::Sin(G.Life*.6f),0));}
 W.Upper=Ready;W.UpperFrame=0;W.UpperWeight=FMath::FInterpTo(W.UpperWeight,Up?.86f:0.f,D,9);W.Jaw=0;
 FTransform Hold=AimHold(Tool,Small);{const auto Low=LowHold(Tool,Small);Hold.SetLocation(FMath::Lerp(Hold.GetLocation(),Low.GetLocation(),double(G.Low)));Hold.SetRotation(FQuat::Slerp(Hold.GetRotation(),Low.GetRotation(),G.Low));}
 // Loading: the gun comes in and rolls over, and the left hand goes to a pouch and back.
 Hold.SetLocation(Hold.GetLocation()+FVector(-3.4*G.Kick-3*G.Load,-2*G.Load,Breath*.25-4*G.Load));Hold.SetRotation(FQuat(FRotator(2.6*G.Kick+14*G.Load,0,-24*G.Load))*Hold.GetRotation());
 float Away=0;FVector Aside=FVector::ZeroVector;
 if(Loading&&Tool>1){
  float Out,In,Bolt;ReloadMarks(Tool,ReloadEmpty,Out,In,Bolt);if(Tool==3){Out=.02f;In=.56f;Bolt=.9f;}
  const auto Ease=[](float X,float A,float B){return FMath::SmoothStep(A,B,X);};
  const FVector Pouch(13,-11,-27),Well=Hold.TransformPosition(Tool==3?FVector(9,-4,-9):FVector(Tool==5?6:-1,-4,-15));Away=Ease(T,Out-.16f,Out)*(1-Ease(T,In+.05f,Bolt+.12f));
  const float Down=Ease(T,Out,FMath::Lerp(Out,In,.42f))*(1-Ease(T,FMath::Lerp(Out,In,.58f),In));Aside=FMath::Lerp(Well,Pouch,double(Down));
 }
 W.Steady=true;W.Aim=FQuat(FRotator(Tilt,-Off,0));TakeHold(W,Hold,Tool,Away,Aside);W.Hold=Up;
 // ---- what is in the hands; the player's own shadow goes without
 if(Mine)return;
 if(RemoteTool!=GunLook()){
  if(Carry){TArray<USceneComponent*> Old;Carry->GetChildrenComponents(true,Old);for(auto Piece:Old)Piece->DestroyComponent();Carry->DestroyComponent();}
  if(RemoteTool<0){auto Soft=Bulb(Body,FVector(66,-24,165),FColor(200,220,239),155,9);Soft->SetVolumetricScatteringIntensity(0);}
  RemoteTool=GunLook();Carry=Part<USceneComponent>(Suit);Carry->AttachToComponent(Suit,FAttachmentTransformRules::KeepRelativeTransform,Suit->GetBoneName(Rig->Bone[SHandR]));Read(FString::Printf(TEXT("Carry%d"),GunLook()),Carry);
  TArray<USceneComponent*> Pieces;Carry->GetChildrenComponents(true,Pieces);CarryTubes=nullptr;
  if(Tool==4)for(auto Child:Pieces)if(auto Solid=Cast<UStaticMeshComponent>(Child))CarryTubes=Solid->CreateDynamicMaterialInstance(0);
  for(auto Child:Pieces)if(auto Prim=Cast<UPrimitiveComponent>(Child))Prim->SetOwnerNoSee(true);
  UE_LOG(LogTemp,Display,TEXT("Partner gear %d parts %d"),Tool,Pieces.Num());
 }
 if(Carry){Carry->SetRelativeTransform(InHand(W,*Rig,Hold));Carry->SetVisibility(Up,true);}
}
