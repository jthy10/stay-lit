// The body other players see: one of four survivors on the captured skeleton. Legs follow the way they move, the chest
// and the gun follow the way they look, and both hands are placed on the gun. Included by Ward.cpp.
// Holds are measured from the chest: forward, right, up.
#include "Grip.h"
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
// In play; the title screen still uses the two above.
static FTransform Carried(int32 Tool,bool Small,bool Low){return Tool&&Night::NewGrips()?Night::Carriage(Tool,Low?Night::StanceRun:Night::StanceAim,Small):Low?LowHold(Tool,Small):AimHold(Tool,Small);}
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
#ifdef CINEMA_READY
 if(ACinema::Hides(this))return; // a scene has its own body for them
#endif
 if(Hosting())return;auto& G=Guise;const bool Mine=Ours(),Up=Life>0&&!LiesUnder(this);
 if(Mine&&GetController()&&(G.Ask-=D)<=0){G.Ask=1;if(Figure!=Lit::Prefs().Look)SetFigure(uint8(Lit::Prefs().Look));}
 // The light for the gun in one's own hands hangs behind every runner's shoulder, at full strength on the others: it turned a grey jacket white.
 static const float Mates=Tune(TEXT("MateLamp="),0);if(WeaponFill&&!Mine)WeaponFill->SetIntensity(3360*Mates); // nothing at all leaves the scene; the own one is set by LightHands. -MateLamp=1 shows how it was
 const int32 Want=Who?LookCount+int32(Who)-1:Figure<LookCount?int32(Figure):GetGameTimeSinceCreation()>3?0:-1;
 if(Want>=0&&G.Shown!=Want){
  G.Shown=Want;if(!Suit){Suit=Part<USkeletalMeshComponent>(Body);Suit->AddTickPrerequisiteActor(this);}
  if(!MakeSurvivor(Suit,Want)){UE_LOG(LogTemp,Error,TEXT("SURVIVOR %d is missing"),Want);return;}
  Suit->SetOwnerNoSee(true);Suit->SetCastHiddenShadow(true);G.Set=false;UE_LOG(LogTemp,Display,TEXT("SURVIVOR %s looks like %d"),*DisplayName,Want);
 }
 const auto Rig=Suit?FRig::For(Suit->GetSkeletalMeshAsset()):nullptr;auto Anim=Suit?Cast<UInfectedAnim>(Suit->GetAnimInstance()):nullptr;if(!Rig||!Anim)return;
 static const int32 Walk=ClipNamed(TEXT("Soldier_Walk")),Run=ClipNamed(TEXT("Soldier_Run")),Sprint=ClipNamed(TEXT("Soldier_Sprint")),Rear=ClipNamed(TEXT("Soldier_Back")),Sneak=ClipNamed(TEXT("Soldier_Crouch")),Creep=ClipNamed(TEXT("Soldier_Creep")),
  Skids=ClipNamed(TEXT("Soldier_Slide")),Ready=ClipNamed(TEXT("Soldier_Ready")),Fallen=ClipNamed(TEXT("Soldier_Down")),Heels=ClipNamed(TEXT("Civil_Heels"));if(FMath::Min3(FMath::Min3(Walk,Run,Sprint),FMath::Min3(Rear,Sneak,Creep),FMath::Min3(Skids,Ready,Fallen))<0)return;
 auto& W=Anim->Want;const auto& All=Clips();const auto Move=GetCharacterMovement();const bool Small=G.Shown==2||G.Shown==3,Air=Up&&(Move->MovementMode==MOVE_Falling||Move->MovementMode==MOVE_Flying),Down=Up&&Sliding();
 // What arrives over the network comes in steps. The body follows evened out copies of it, and the feet follow the ground that really goes by.
 const FVector Told=GetVelocity(),Seen=GetMesh()->GetComponentLocation();const float Yaw=GetMesh()->GetComponentRotation().Yaw,Pitch=FMath::Clamp(float(FRotator::NormalizeAxis(GetBaseAimRotation().Pitch)),-58.f,62.f);
 if(!G.Set){G.Set=true;G.Hip=Yaw;G.V=Told;G.At=Seen;G.Look=Pitch;G.Pace=float(Told.Size2D());W.Clip=Ready;W.Fade=1;G.Low=0;}
 const FVector Was=G.V;G.V=FMath::Lerp(G.V,Told,1-FMath::Exp(-D*(Mine?30.f:12.f)));G.Look=FMath::Lerp(G.Look,Pitch,1-FMath::Exp(-D*(Mine?40.f:16.f)));const float Tilt=G.Look;
 const float Speed=Up?float(G.V.Size2D()):0,Real=D>.001f?float((Seen-G.At).Size2D())/D:Speed;G.At=Seen;G.Pace=FMath::Lerp(G.Pace,FMath::Clamp(Real,Speed*.75f,Speed*1.25f),1-FMath::Exp(-D*14));const bool Going=Speed>25;
 // ---- legs: they go the way the body goes, or run backwards when that is closer. The hips turn part of the way and the spine turns back.
 float Off=FRotator::NormalizeAxis(G.Hip-Yaw),Goal=Off,Way=0;
 if(Going){
  float M=FRotator::NormalizeAxis(G.V.Rotation().Yaw-Yaw);if(Down)G.Back=false;else if(FMath::Abs(M)>118)G.Back=true;else if(FMath::Abs(M)<96)G.Back=false;if(G.Back)M=FRotator::NormalizeAxis(M+180);
  Way=M;Goal=Down?FMath::Clamp(M,-85.f,85.f):FMath::Clamp(M*.6f,-62.f,62.f);G.Turning=false;
 }else{G.Back=false;if(FMath::Abs(Off)>48||G.Moved)G.Turning=true;else if(FMath::Abs(Off)<5)G.Turning=false;if(G.Turning||!Up)Goal=0;}G.Moved=Going;
 Off=FMath::Clamp(FMath::FInterpTo(Off,Goal,D,Going?10.f:7.f),-88.f,88.f);G.Hip=Yaw+Off;W.Veer=FMath::FInterpTo(W.Veer,Going?FMath::Clamp(Way-Goal,-46.f,46.f):0.f,D,10);
 const bool Fast=Speed>(W.Clip==Sprint?525:575),Slow=Speed<(W.Clip==Walk?325:285);
 const int32 Act=!Up?Fallen:Down?Skids:Air?(Fast&&!G.Back?Sprint:Run):!Going?(Rest==4&&Heels>=0?Heels:Ready):bIsCrouched?(G.Back?Creep:Sneak):G.Back?Rear:Fast?Sprint:Slow?Walk:Run;
 if(Act!=W.Clip){
  const bool Match=All[Act].Distance>0&&All[W.Clip].Distance>0;const float Phase=(W.Frame-All[W.Clip].Onset)/All[W.Clip].Frames;
  W.Old=W.Clip;W.OldFrame=W.Frame;W.Fade=0;W.Clip=Act;W.Frame=Match?All[Act].Onset+Phase*All[Act].Frames:All[Act].Onset;
 }
 W.Fade=FMath::Min(1.f,W.Fade+D/(Act==Fallen||W.Old==Fallen?.45f:Act==Heels||W.Old==Heels?.6f:Act==Skids?.18f:W.Old==Skids?.26f:W.Old==Ready?.14f:.22f));
 W.Stretch=FMath::FInterpTo(W.Stretch,1,D,8);
 if(All[Act].Distance>0){
  // The speed the clip was fitted to. Faster or slower is shared between longer steps and quicker ones, as people do it.
  const float Made=Act==Sprint?700:Act==Run?430:Act==Rear?380:Act==Walk?250:205,Ratio=FMath::Clamp(G.Pace/Made,.35f,1.5f);if(!Air)W.Stretch=FMath::FInterpTo(W.Stretch,FMath::Clamp(FMath::Pow(Ratio,.45f),.72f,1.14f),D,12);
  const float Round=(Air?.30f:G.Pace/(All[Act].Distance*Rig->Leg*W.Stretch))*D*(G.Back?-1:1);W.Frame=FMath::Fmod(W.Frame+Round*All[Act].Frames,float(All[Act].Frames));
  if(W.Old>=0&&All[W.Old].Distance>0)W.OldFrame=FMath::Fmod(W.OldFrame+Round*All[W.Old].Frames,float(All[W.Old].Frames));
 }else if(Act==Skids)W.Frame=FMath::Clamp((620-Speed)/300,0.f,1.f);
 if(Air){G.Flew=true;G.Fall=FMath::Max(G.Fall,-float(Told.Z));}else if(G.Flew){G.Flew=false;G.Dip=FMath::Clamp(G.Fall/7000,.02f,.17f);G.Fall=0;}G.Dip*=FMath::Exp(-6.5f*D); // knees give on landing
 G.Skid=FMath::FInterpTo(G.Skid,Down?1.f:0.f,D,Down?16.f:9.f);W.Loose=G.Skid<.01f?0:G.Skid;W.Grip=FMath::GetMappedRangeValueClamped(FVector2f(430,700),FVector2f(18,7),Speed);
 const bool Posed=Act==Sneak||Act==Creep||Act==Skids||Act==Heels;W.Plant=Up&&!Air;G.Drop=FMath::FInterpTo(G.Drop,!Up||Posed?0.f:bIsCrouched?Rig->Leg*.345f:Going?0.f:Rig->Leg*.02f,D,11);W.Drop=Up?G.Drop+(Air?0:G.Dip*Rig->Leg):0;
 // ---- the whole body leans into a start, a stop and a turn, and lies along the ground it slides on
 {const FVector Push=D>.001f?FRotator(0,-Yaw,0).RotateVector(G.V-Was)/D:FVector::ZeroVector;FVector2D Bow(Push.X,Push.Y);Bow=Up&&!Air&&!Down?Bow*(Going?.0065:.003):FVector2D::ZeroVector;if(Bow.SizeSquared()>49)Bow=Bow.GetSafeNormal()*7;
  float Grade=0;
  if(Down){ // how the floor falls away along the slide, from a step behind to a step ahead, so stairs count as a slope
   const FVector Along=G.V.GetSafeNormal2D(),Foot=Seen+FVector(0,0,45);FHitResult Front,Behind;FCollisionQueryParams Skip(NAME_None,false,this);const FCollisionObjectQueryParams Solid(ECC_WorldStatic);const FVector Deep(0,0,-140);
   if(GetWorld()->LineTraceSingleByObjectType(Front,Foot+Along*62,Foot+Along*62+Deep,Solid,Skip)&&GetWorld()->LineTraceSingleByObjectType(Behind,Foot-Along*34,Foot-Along*34+Deep,Solid,Skip)&&!Front.bStartPenetrating&&!Behind.bStartPenetrating)Grade=FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(float(Behind.ImpactPoint.Z-Front.ImpactPoint.Z),96.f)),-34.f,34.f);
  }
  G.Grade=FMath::FInterpTo(G.Grade,Grade,D,12);G.Lean=FMath::Lerp(G.Lean,Bow,1-FMath::Exp(-D*7));}
 const float Ahead=FMath::DegreesToRadians(Off+W.Veer);const FVector2D Tip=G.Lean+FVector2D(FMath::Cos(Ahead),FMath::Sin(Ahead))*G.Grade;const FQuat Whole=(Tip.IsNearlyZero(.01)?FQuat::Identity:FQuat(FVector(-Tip.Y,Tip.X,0).GetSafeNormal(),FMath::DegreesToRadians(Tip.Size())))*FQuat(FRotator(0,Off,0)),Plumb=Whole.Inverse();
 Body->SetRelativeLocation(FVector::ZeroVector);Suit->SetRelativeRotation(Whole*FQuat(FRotator(0,-Rig->Face.Rotator().Yaw,0)));
 // ---- chest, head and gun
 G.Fired+=D;G.Kick*=FMath::Exp(-13*D);if(G.Shots>=0&&Shots>G.Shots){G.Kick=1;G.Fired=0;}G.Shots=Shots;
 const bool Loading=ReloadTime>0&&Up;const float T=Loading?FMath::Clamp(1-ReloadTime/FMath::Max(.01f,ReloadLength),0.f,1.f):0;if(!Mine)ReloadCues(Loading?FMath::Max(T,.001f):0,false);
 G.Low=FMath::FInterpTo(G.Low,Up&&Speed>560&&!Down&&G.Fired>.7f&&!Loading?1.f:0.f,D,8);G.Load=FMath::FInterpTo(G.Load,Loading?1.f:0.f,D,9);G.Life+=D;
 const float Blade=(Tool==2||Tool==4?14.f:Tool==0?10.f:34.f)*(1-G.Low*.5f),Breath=FMath::Sin(G.Life*1.7f),Hunch=Down||!Going||Posed?0:-4.f*FMath::Min(1.f,Speed/430)-3*G.Low;
 if(Up){
  const FQuat4f Upright(Plumb*FQuat(FRotator(0,Off,0))),Chest(FRotator3f(Tilt*.55f+Hunch-(bIsCrouched&&!Posed?9.f:0.f)+Breath*.5f+G.Kick*1.6f,-Off+Blade,0)),Face=Upright*FQuat4f(FRotator3f(Tilt*.85f-2,-Off,Tool==3||Tool==5?5*(1-G.Low):0));
  W.Torso=Chest;W.Skull=Face*Chest.Inverse();
  if(CoughAt>=0){float Nod=0;for(const float Hack:{.38f,.72f,1.04f})if(CoughAt>Hack)Nod+=FMath::Exp(-(CoughAt-Hack)*9)*FMath::Min(1.f,(CoughAt-Hack)*25);W.Skull=FQuat4f(FRotator3f(-11*Nod,0,0))*W.Skull;} // the head goes down with every cough
 }else{W.Torso=FQuat4f(FRotator3f(Breath*1.4f,0,0));W.Skull=FQuat4f(FRotator3f(Breath*1.5f,8*FMath::Sin(G.Life*.6f),0));}
 W.Upper=Ready;W.UpperFrame=0;W.UpperWeight=FMath::FInterpTo(W.UpperWeight,!Up?0.f:Down?.12f:Posed?.6f:Going?FMath::Lerp(.62f,.38f,G.Low):.86f,D,9);W.Jaw=0;
 W.Grips.Sunk=FMath::FInterpTo(W.Grips.Sunk,G.Low,D,10); // raising a gun starts softly
 const float Sinks=Night::NewGrips()?W.Grips.Sunk:G.Low;FTransform Hold=Carried(Tool,Small,false);{const auto Low=Carried(Tool,Small,true);Hold.SetLocation(FMath::Lerp(Hold.GetLocation(),Low.GetLocation(),double(Sinks)));Hold.SetRotation(FQuat::Slerp(Hold.GetRotation(),Low.GetRotation(),Sinks));}
 // Coughing: the gun sinks and the left hand goes to the mouth.
 const float Fit=CoughAt<0?0.f:FMath::SmoothStep(0.f,.3f,CoughAt)-FMath::SmoothStep(1.22f,1.56f,CoughAt);
 if(Fit>0){const auto Sunk=Carried(Tool,Small,true);Hold.SetLocation(FMath::Lerp(Hold.GetLocation(),Sunk.GetLocation(),double(Fit)));Hold.SetRotation(FQuat::Slerp(Hold.GetRotation(),Sunk.GetRotation(),Fit));}
 // Loading: the gun comes in and rolls over, and the left hand goes to a pouch and back.
 Hold.SetLocation(Hold.GetLocation()+FVector(-3.4*G.Kick-3*G.Load,-2*G.Load,Breath*.25-4*G.Load));Hold.SetRotation(FQuat(FRotator(2.6*G.Kick+14*G.Load,0,-24*G.Load))*Hold.GetRotation());
 if(All[Act].Distance>0&&!Air){ // the arms carry the gun, so it answers every step
  const float Beat=2*UE_PI*(W.Frame-All[Act].Onset)/All[Act].Frames,Much=FMath::Clamp(Speed/430,0.f,1.f)*(1+1.3f*G.Low);Hold.SetLocation(Hold.GetLocation()+FVector(.4*FMath::Sin(2*Beat),1.15*FMath::Sin(Beat),-.7*FMath::Cos(2*Beat-.6f))*Much);Hold.SetRotation(FQuat(FRotator(.5*FMath::Sin(2*Beat),1.1*FMath::Sin(Beat),1.6*FMath::Sin(Beat))*Much)*Hold.GetRotation());
 }
 float Away=0;FVector Aside=FVector::ZeroVector;
 if(Loading&&Tool>1){
  float Out,In,Bolt;ReloadMarks(Tool,ReloadEmpty,Out,In,Bolt);if(Tool==3){Out=.02f;In=.56f;Bolt=.9f;}
  const auto Ease=[](float X,float A,float B){return FMath::SmoothStep(A,B,X);};
  const FVector Pouch(13,-11,-27),Well=Hold.TransformPosition(Tool==3?FVector(9,-4,-9):FVector(Tool==5?6:-1,-4,-15));Away=Ease(T,Out-.16f,Out)*(1-Ease(T,In+.05f,Bolt+.12f));
  const float Low_=Ease(T,Out,FMath::Lerp(Out,In,.42f))*(1-Ease(T,FMath::Lerp(Out,In,.58f),In));Aside=FMath::Lerp(Well,Pouch,double(Low_));
 }
#ifdef FOLK_READY
 Night::Leisure(this,W,Hold,D);
#endif
 W.Steady=true;W.Aim=Plumb*FQuat(FRotator(Tilt,0,0));
 if(Night::NewGrips()&&Night::GripOf(GunLook(),1,*Rig)){Night::TakeGun(W,*Rig,Hold,GunLook(),Away,Aside);W.Grips.Pull=G.Fired<.5f?1.f:0.f;}else{const float Keep=W.Grips.Sunk;W.Grips=Night::FHolding();W.Grips.Sunk=Keep;TakeHold(W,Hold,Tool,Away,Aside);}W.Hold=Up;
 if(Fit>0&&Up){
  const FVector Fingers=FVector(.1,.86,.5).GetSafeNormal();FVector Flat(-1,0,0);Flat=(Flat-Fingers*(Flat|Fingers)).GetSafeNormal();
  const auto Joint=[&](int32 b){return Suit->GetBoneLocation(Suit->GetBoneName(Rig->Bone[b]),EBoneSpaces::ComponentSpace);};
  const FVector Mouth=(Rig->Face*W.Aim).UnrotateVector(Joint(SHead)-Joint(SSpine2))+FVector(12,0,Who||Figure<2?-2.5:1.5);
  W.Hand[0]=FMath::Lerp(W.Hand[0],Mouth-Fingers*8.2-Flat*3.4,double(Fit));W.Palm[0]=FQuat::Slerp(W.Palm[0],FRotationMatrix::MakeFromYZ(-Fingers,-Flat).ToQuat(),Fit);
 }
 // ---- the player's own legs in a slide: the same body with only the leg that is out in front, a little ahead, to the left of the gun and tipped up, where a level look can find it
 if(Mine&&(!Boots||Boots->GetSkeletalMeshAsset()!=Suit->GetSkeletalMeshAsset())){
  if(!Boots){Boots=Part<USkeletalMeshComponent>(Body);Boots->AddTickPrerequisiteActor(this);}
  if(MakeSurvivor(Boots,G.Shown)){Boots->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;Boots->SetOnlyOwnerSee(true);Boots->SetCastShadow(false);Boots->SetVisibility(false);}
 }
 if(Mine&&Boots){
  const bool Show=Up&&G.Skid>.06f;if(Boots->IsVisible()!=Show)Boots->SetVisibility(Show);
  if(Show)if(auto Legs_=Cast<UInfectedAnim>(Boots->GetAnimInstance())){Legs_->Want=W;Legs_->Want.Hold=false;Legs_->Want.OneLeg=true;const FVector Out=FRotator(0,Off+W.Veer,0).Vector();static const float Fore=Tune(TEXT("BootFore="),20),Side_=Tune(TEXT("BootSide="),-52),High=Tune(TEXT("BootHigh="),12),Lift=Tune(TEXT("BootLift="),16);
   Boots->SetRelativeLocationAndRotation((Out*Fore+FVector(-Out.Y,Out.X,0)*Side_+FVector(0,0,High))*G.Skid,FRotator(Lift*G.Skid,Out.Rotation().Yaw,0).Quaternion()*FRotator(0,Out.Rotation().Yaw,0).Quaternion().Inverse()*Suit->GetRelativeRotation().Quaternion());
   static const bool Said=FParse::Param(FCommandLine::Get(),TEXT("BootLog"));if(Said)for(int32 Toe:{SFootL,SFootR}){const FVector Spot_=Eye->GetComponentTransform().InverseTransformPosition(Boots->GetBoneLocation(Boots->GetBoneName(Rig->Bone[Toe])));UE_LOG(LogTemp,Display,TEXT("BOOT %d at %.0f %.0f %.0f from the eye, skid %.2f drawn %d"),Toe,Spot_.X,Spot_.Y,Spot_.Z,G.Skid,Boots->WasRecentlyRendered()?1:0);}}
 }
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
 if(Carry){Carry->SetRelativeTransform(Night::NewGrips()?Night::GunInHand(*Rig,GunLook(),InHand(W,*Rig,Hold)):InHand(W,*Rig,Hold));Carry->SetVisibility(Up&&!W.Beast.IsValid(),true);}
}
