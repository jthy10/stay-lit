// The body of a fighter with a gun: legs that go where he goes, hips that turn part of the way, a chest and a gun that stay on what he looks at,
// feet that stay where they land. The same rules as for the survivors (ARunner::Embody), made to fit any AHollow. Included inside FBossKit, all static.
// The server moves him with Stride, which lets him gather and lose speed as somebody with weight does; everybody draws him with Soldier.
// The recordings are asked for by name. By number he glided about without a step from v0.32.0 on, because the file had got a new order.
// What he does with himself and his gun in this frame. Aim: the place he looks at, zero for straight ahead. Small: 1 on bent knees. Low: 1 the gun is
// down across the body, for running. Load: 1 his left hand is at the magazine. Trip: 0 that hand is at the gun, 1 at his pouch. Peek: leans out, right is plus.
struct FBearing {FVector Aim=FVector::ZeroVector;float Small=0,Low=0,Load=0,Trip=0,Kick=0,Bash=0,Peek=0,Jaw=.1f;int32 Gun=5;
 float Fist=0,Dive=0,Sit=0;int32 Arm=0;}; // Gun 0: bare hands, the rifle hangs on his back. Fist: -1 drawn back, 1 struck out, with Arm (0 left). Dive: thrown forward. Sit: 1 he sits on somebody
struct FBody {
 FInfectedPose Kept;bool On=false,Back=false,Turning=false,Moved=false;FVector At=FVector::ZeroVector,V=FVector::ZeroVector,Go=FVector::ZeroVector;FVector2D Lean=FVector2D::ZeroVector;
 bool Forced=false;FBearing Force;float Hand=0,Dive=0,Sit=0,Fist=0;int32 Was=0;float HandT=0;bool Slung=false;TWeakObjectPtr<UStaticMeshComponent> Side;float Yaw=0,Hip=0,Pace=0,Drop=0,Low=0,Load=0,Small=0,Life=0,Peek=0,Tilt=0,Said=0;int32 Foot=-1;
};
static FBody& BodyOf(const AHollow* Z){
 static TMap<TWeakObjectPtr<const AHollow>,TUniquePtr<FBody>> All;if(auto Found=All.Find(Z))return **Found;
 for(auto It=All.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();return *All.Add(Z,MakeUnique<FBody>());
}
static constexpr float GainSpeed=1500,LoseSpeed=2100; // centimetres a second in a second
// One step over the floor. What he wants is a direction and a speed; what he gets follows it with weight. Says how fast he is going.
static float Stride(AHollow* Z,const FVector& Way,float Speed,float D,AField* S){
 auto& B=BodyOf(Z);const FVector Want=Way.GetSafeNormal2D()*Speed,Off=Want-B.Go;const float Most=((Want|B.Go)<0||Want.SizeSquared()<B.Go.SizeSquared()?LoseSpeed:GainSpeed)*D;
 B.Go+=Off.GetClampedToMaxSize(Most);const float Fast=float(B.Go.Size());const FVector Was=Z->GetActorLocation();Z->Walk(Fast>1?B.Go/Fast:FVector::ZeroVector,Fast,D,S);
 if(D>0&&Fast>60){const float Real=float(FVector::Dist2D(Z->GetActorLocation(),Was))/D;if(Real<Fast*.5f)B.Go*=FMath::Max(.35f,Real/Fast);} // something is in the way: no run-up against a wall
 return Fast;
}
static void Halt(AHollow* Z){BodyOf(Z).Go=FVector::ZeroVector;}
// Where the gun is, measured from the chest along the aim.
static FTransform SoldierHold(int32 Gun,float Low,bool New){
 const auto Mix=[](const FTransform& A,const FTransform& B,float K){return FTransform(FQuat::Slerp(A.GetRotation(),B.GetRotation(),K),FMath::Lerp(A.GetLocation(),B.GetLocation(),double(K)));};
 if(New)return Low<.5f?Mix(Carriage(Gun,StanceAim,false),Carriage(Gun,StanceLow,false),Low*2):Mix(Carriage(Gun,StanceLow,false),Carriage(Gun,StanceRun,false),Low*2-1);
 return Gun==2?Mix(FTransform(FQuat::Identity,FVector(43,4,11)),FTransform(FRotator(-38,-16,0),FVector(27,4,-18)),Low):Mix(FTransform(FQuat::Identity,FVector(26,11,8)),FTransform(FRotator(-25,-42,8),FVector(18,13,-15)),Low);
}
// What his fist is meant for: the face of whoever lies under him, the chest of whoever stands within reach in front of him.
static bool FistAt(const AHollow* Z,bool Sits,FVector& Out){
 const ARunner* Best=nullptr;double Near=Sits?200:185;const FVector At=Z->GetActorLocation();for(TActorIterator<ARunner> R(Z->GetWorld());R;++R){if(Sits?!Floored(Z,*R):R->Life<=0||((R->GetActorLocation()-At).GetSafeNormal2D()|Z->GetActorForwardVector())<.4)continue;if(const double G=FVector::Dist2D(R->GetActorLocation(),At);G<Near){Near=G;Best=*R;}}
 if(!Best)return false;Out=Best->GetActorLocation()+FVector(0,0,Sits?-50:32);const auto Rig=Best->Suit?FRig::For(Best->Suit->GetSkeletalMeshAsset()):nullptr;
 if(Rig)if(const FVector P=Best->Suit->GetBoneLocation(Best->Suit->GetBoneName(Rig->Bone[Sits?SHead:SSpine2]));FVector::Dist(P,Best->GetActorLocation())<190)Out=P+FVector(0,0,Sits?6:4);
 return true;}
// False while something else has the body: knocked about, getting up, on a ladder.
static bool Soldier(AHollow* Z,float D,const FBearing& Q){
 auto A=Cast<UInfectedAnim>(Z->Mesh->GetAnimInstance());const auto Rig=FRig::For(Z->Mesh->GetSkeletalMeshAsset());if(!A||!Rig)return false;auto& B=BodyOf(Z);FInfectedPose& W=A->Want;
 static const int32 Walk_=NamedTake(TEXT("Soldier_Walk")),Run_=NamedTake(TEXT("Soldier_Run")),Sprint_=NamedTake(TEXT("Soldier_Sprint")),Rear=NamedTake(TEXT("Soldier_Back")),Sneak=NamedTake(TEXT("Soldier_Crouch")),Creep=NamedTake(TEXT("Soldier_Creep")),Ready=NamedTake(TEXT("Soldier_Ready"));
 const FVector Seen=Z->Seen;const float Size=float(Z->Mesh->GetComponentScale().X),Stood=float(Z->GetActorRotation().Yaw);
 if(Z->Mood==Staggered||Z->Mood==Rising||Z->Climbing||Z->Rise>.3f){if(B.On){B.On=false;W.Hold=W.Steady=false;W.Veer=0;W.Stretch=1;W.Loose=0;W.Grip=18;W.Upper=-1;W.UpperWeight=0;W.Grips=FHolding();}B.Go=FVector::ZeroVector;return false;}
 const FVector Gun=Seen+FVector(0,0,70);const bool Aims=!Q.Aim.IsZero()&&FVector::DistSquared2D(Q.Aim,Seen)>900;const FRotator To=Aims?(Q.Aim-Gun).Rotation():FRotator(0,Stood,0);
 if(!B.On){B.On=true;B.At=Seen;B.V=FVector::ZeroVector;B.Yaw=B.Hip=Stood;B.Pace=0;B.Tilt=0;B.Lean=FVector2D::ZeroVector;B.Kept=W;B.Kept.Upper=-1;B.Kept.UpperWeight=0;B.Kept.Veer=0;B.Kept.Stretch=1;}
 // AHollow::Animate has just chosen a gait of its own. The body goes on from where it was instead.
 W.Clip=B.Kept.Clip;W.Old=B.Kept.Old;W.Frame=B.Kept.Frame;W.OldFrame=B.Kept.OldFrame;W.Fade=B.Kept.Fade;W.Upper=B.Kept.Upper;W.UpperWeight=B.Kept.UpperWeight;W.Veer=B.Kept.Veer;W.Stretch=B.Kept.Stretch;
 const auto& All=Clips();D=FMath::Max(D,1e-4f);B.Life+=D;
 FVector Gone=(Seen-B.At)*FVector(1,1,0);B.At=Seen;if(Gone.SizeSquared()>200*200)Gone=FVector::ZeroVector; // set down somewhere else
 const FVector Was=B.V;B.V=FMath::Lerp(B.V,Gone/D,1-FMath::Exp(-D*(Z->HasAuthority()?20.f:12.f)));
 // The eyes and the gun come round quickly, but never in one frame.
 const float Round_=FMath::FindDeltaAngleDegrees(B.Yaw,float(To.Yaw));B.Yaw=FRotator::NormalizeAxis(B.Yaw+FMath::Clamp(Round_*(1-FMath::Exp(-D*13)),-(B.Pace>22?440:300)*D,(B.Pace>22?440:300)*D));const float Yaw=B.Yaw;
 B.Tilt=FMath::Lerp(B.Tilt,Aims?FMath::Clamp(float(FRotator::NormalizeAxis(To.Pitch)),-50.f,50.f):0.f,1-FMath::Exp(-D*14));
 const float Speed=float(B.V.Size2D());B.Pace=FMath::Lerp(B.Pace,Speed,1-FMath::Exp(-D*16));const bool Going=Speed>22;B.Small=FMath::FInterpTo(B.Small,FMath::Max(Q.Small,Z->Crouch),D,8);const bool Small=B.Small>.5f;
 // ---- legs: they go the way the body goes, or backwards when that is closer. The hips turn part of the way and the spine turns back.
 const float HipWas=B.Hip;float Off=FRotator::NormalizeAxis(B.Hip-Yaw),Goal=Off,Way=0;
 if(Going){
  float M=FRotator::NormalizeAxis(B.V.Rotation().Yaw-Yaw);if(FMath::Abs(M)>118)B.Back=true;else if(FMath::Abs(M)<96)B.Back=false;if(B.Back)M=FRotator::NormalizeAxis(M+180);
  Way=M;Goal=FMath::Clamp(M*.6f,-62.f,62.f);B.Turning=false;
 }else{B.Back=false;if(FMath::Abs(Off)>42||B.Moved)B.Turning=true;else if(FMath::Abs(Off)<5)B.Turning=false;if(B.Turning)Goal=0;}B.Moved=Going;
 {const float To_=FMath::FInterpTo(Off,Goal,D,Going?10.f:6.f);Off=Going?To_:Off+FMath::Clamp(To_-Off,-200*D,200*D);}Off=FMath::Clamp(Off,-88.f,88.f);B.Hip=Yaw+Off;W.Veer=FMath::FInterpTo(W.Veer,Going?FMath::Clamp(Way-Goal,-46.f,46.f):0.f,D,10);
 const float K=Speed/Size;const bool Fast=K>(W.Clip==Sprint_?500:550),Slow=K<(W.Clip==Walk_?325:285);
 // Turning on the spot is done with small steps, not by swivelling on both soles.
 const float Swing=FMath::Abs(FMath::FindDeltaAngleDegrees(HipWas,B.Hip));const bool Steps=!Going&&B.Turning&&!Small&&B.Sit<.1f&&FMath::Abs(Off)>9;
 const int32 Act=Steps?Walk_:!Going?Ready:Small?(B.Back?Creep:Sneak):B.Back?Rear:Fast?Sprint_:Slow?Walk_:Run_;
 if(!All.IsValidIndex(W.Clip))W.Clip=Act;
 if(Act!=W.Clip){
  const bool Match=All[Act].Distance>0&&All[W.Clip].Distance>0;const float Phase=(W.Frame-All[W.Clip].Onset)/All[W.Clip].Frames;
  W.Old=W.Clip;W.OldFrame=W.Frame;W.Fade=0;W.Clip=Act;W.Frame=Match?All[Act].Onset+Phase*All[Act].Frames:All[Act].Onset;
 }
 W.Fade=FMath::Min(1.f,W.Fade+D/(W.Old==Ready?.16f:Act==Ready?.26f:.22f));
 if(All[Act].Distance>0){
  // The speed each recording was fitted to. Faster or slower is shared between longer steps and quicker ones.
  const float Made=(Act==Sprint_?700:Act==Run_?430:Act==Rear?380:Act==Walk_?250:205)*Size,Ratio=Steps?.12f:FMath::Clamp(B.Pace/Made,.35f,1.5f);W.Stretch=FMath::FInterpTo(W.Stretch,FMath::Clamp(FMath::Pow(Ratio,.45f),Steps?.34f:.72f,1.14f)*(Act==Run_?.86f:1),D,12); // running he takes shorter, quicker steps than the one who was recorded: no leg far out in front
  const float Turn_=(Steps?Swing*.62f:float(Gone.Size()))/(All[Act].Distance*Rig->Leg*Size*W.Stretch)*(B.Back?-1:1);W.Frame=FMath::Fmod(W.Frame+Turn_*All[Act].Frames,float(All[Act].Frames));
  if(All.IsValidIndex(W.Old)&&All[W.Old].Distance>0)W.OldFrame=FMath::Fmod(W.OldFrame+Turn_*All[W.Old].Frames,float(All[W.Old].Frames));
 }else W.Stretch=FMath::FInterpTo(W.Stretch,1,D,8);
 const bool Posed=Act==Sneak||Act==Creep;W.Loose=0;W.Grip=FMath::GetMappedRangeValueClamped(FVector2f(430,700),FVector2f(18,7),K);W.Plant=Eye(Z)<4200;
 B.Drop=FMath::FInterpTo(B.Drop,Posed?0.f:Small?Rig->Leg*.345f:Going?0.f:Rig->Leg*.025f,D,10);W.Drop=FMath::Lerp(B.Drop,Rig->Leg*.52f,B.Sit);if(B.Sit>.01f)Z->Mesh->AddWorldOffset(Z->GetActorForwardVector()*B.Sit*34);
 // ---- the whole body leans into a start, a stop and a turn, by a few degrees and no more
 {const FVector Push=FRotator(0,-Yaw,0).RotateVector(B.V-Was)/D;FVector2D Bow(Push.X,Push.Y);Bow*=Going?.0055:.003;if(Bow.SizeSquared()>49)Bow=Bow.GetSafeNormal()*7;B.Lean=FMath::Lerp(B.Lean,Bow,1-FMath::Exp(-D*7));}
 B.Peek=FMath::FInterpTo(B.Peek,Q.Peek,D,7);B.Dive=FMath::FInterpTo(B.Dive,Q.Dive,D,9);B.Sit=FMath::FInterpTo(B.Sit,Q.Sit,D,7);B.Fist=FMath::FInterpTo(B.Fist,Q.Fist,D,Q.Fist>B.Fist?26.f:11.f);const FVector2D Tip=B.Lean+FVector2D(B.Dive*30,B.Peek*9);
 const FQuat Whole=(Tip.IsNearlyZero(.01)?FQuat::Identity:FQuat(FVector(-Tip.Y,Tip.X,0).GetSafeNormal(),FMath::DegreesToRadians(Tip.Size())))*FQuat(FRotator(0,Off,0)),Plumb=Whole.Inverse();
 Z->Mesh->SetWorldRotation(FQuat(FRotator(0,Yaw,0))*Whole*FQuat(FRotator(0,-Rig->Face.Rotator().Yaw,0)));
 // ---- chest, head and gun
 B.Low=FMath::FInterpTo(B.Low,Q.Low,D,Q.Low>B.Low?6.f:9.f);B.Load=FMath::FInterpTo(B.Load,Q.Load,D,9);
 const float Tilt=B.Tilt,Blade=Q.Gun==0?B.Fist*(Q.Arm?-30.f:30.f)*(1-.4f*B.Sit):(Q.Gun==2?14.f:34.f)*(1-B.Low*.5f),Breath=FMath::Sin(B.Life*1.7f),Hunch=!Going||Posed?0:-4.f*FMath::Min(1.f,K/430)-3*B.Low,Bent=Small&&!Posed?-9.f*B.Small:0.f;
 const FQuat4f Upright(Plumb*FQuat(FRotator(0,Off,0))),Chest(FRotator3f(Tilt*.55f*(1-B.Sit)-B.Sit*34-(Q.Gun==0?6.f+5*FMath::Max(0.f,B.Fist):0.f)+Hunch+Bent+Breath*.6f+Q.Kick*1.5f+Q.Bash*-12+Z->Torso.At.X*.5f,-Off+Blade+Q.Bash*-34+Z->Torso.At.Y*.5f,B.Peek*7+Z->Torso.At.Z*.5f)),Face=Upright*FQuat4f(FRotator3f(Tilt*.85f-2-14*B.Load*(1-Q.Trip*.4f),-Off,(Q.Gun==5?5*(1-B.Low):0)+B.Peek*4));
 W.Torso=Chest;W.Skull=Face*Chest.Inverse();W.Upper=Ready;W.UpperFrame=0;W.UpperWeight=FMath::FInterpTo(W.UpperWeight,Posed?.6f:Going?FMath::Lerp(.62f,.38f,B.Low):.86f,D,9);W.Jaw=Q.Jaw;
 const FGrip* Known=NewGrips()?GripOf(Q.Gun,1,*Rig):nullptr;FTransform Hold=SoldierHold(Q.Gun,B.Low,Known!=nullptr);
 Hold.SetLocation(Hold.GetLocation()+FVector(-3*Q.Kick-3*B.Load+14*Q.Bash,-2*B.Load,Breath*.25-4*B.Load+(Q.Bash<0?-Q.Bash*16:Q.Bash*4)));Hold.SetRotation(FQuat(FRotator(1.6f*Q.Kick+14*B.Load+Q.Bash*-46,Q.Bash*30,-24*B.Load))*Hold.GetRotation());
 if(All[Act].Distance>0){ // the arms carry the gun, so it answers every step
  const float Beat=2*UE_PI*(W.Frame-All[Act].Onset)/All[Act].Frames,Much=FMath::Clamp(K/430,0.f,1.f)*(1+1.3f*B.Low);Hold.SetLocation(Hold.GetLocation()+FVector(.4*FMath::Sin(2*Beat),1.15*FMath::Sin(Beat),-.7*FMath::Cos(2*Beat-.6f))*Much);Hold.SetRotation(FQuat(FRotator(.5*FMath::Sin(2*Beat),1.1*FMath::Sin(Beat),1.6*FMath::Sin(Beat))*Much)*Hold.GetRotation());}
 const FVector Pouch(13,-11,-27),Well=Hold.TransformPosition(FVector(Q.Gun==2?-1:8,-5,-15)),Aside=FMath::Lerp(Well,Pouch,double(Q.Trip));
 W.Steady=true;W.Aim=Plumb*FQuat(FRotator(Tilt,0,0));W.Hands=3;
 if(Q.Gun==0){ // fists: a guard in front of the chin, one of them drawn back and struck out
  W.Grips=FHolding();FVector Meant;const bool Real=B.Fist>0&&FistAt(Z,B.Sit>.3f,Meant);if(Real){const FTransform World=Z->Mesh->GetComponentTransform();Meant=W.Aim.UnrotateVector(Rig->Face.UnrotateVector(World.InverseTransformVectorNoScale(Meant-Z->Mesh->GetBoneLocation(Z->Mesh->GetBoneName(Rig->Bone[SSpine2])))))/FMath::Max(.2,World.GetScale3D().X);Meant-=Meant.GetSafeNormal()*9;} // the knuckles, not the wrist
  for(int32 s=0;s<2;s++){const double X=s?1:-1;const bool Hits=s==Q.Arm;const FVector Guard=FMath::Lerp(FVector(27,X*12,8),FVector(42,X*26,10),double(B.Dive)),Drawn=FMath::Lerp(FVector(5,X*29,0),FVector(14,X*30,26),double(B.Sit)),Out=FMath::Lerp(FVector(57,-X*3,13),FVector(50,X*2,-10),double(B.Sit));FVector P=Guard;if(Hits)P=B.Fist<0?FMath::Lerp(Guard,Drawn,double(-B.Fist)):FMath::Lerp(Guard,Real&&Meant.X>15?Meant:Out,double(FMath::Min(1.f,B.Fist)));
   const float Flat=Hits?FMath::Max(0.f,B.Fist):0.f;FVector Fi=FMath::Lerp(FVector(.55,-X*.25,.8),FVector(1,0,-.05),double(FMath::Max(Flat,B.Dive))).GetSafeNormal(),Pa=FMath::Lerp(FVector(-.3,-X,0),FVector(0,-X*.3,-1),double(Flat));Pa=(Pa-Fi*(Pa|Fi)).GetSafeNormal();W.Hand[s]=P;W.Palm[s]=FRotationMatrix::MakeFromYZ(s?Fi:-Fi,-Pa).ToQuat();W.Grips.Pole[s]=FVector(-.2,X*.8,-.8);if(B.Dive<.3f&&GripOf(2,s,*Rig))W.Grips.Thing[s]=2;}
 }else if(Known)TakeGun(W,*Rig,Hold,Q.Gun,B.Load,Aside);
 else{
  W.Grips=FHolding();const auto Grip=[&](int32 s,const FVector& Middle,FVector Fingers,FVector Palm){Fingers.Normalize();Palm=(Palm-Fingers*(Palm|Fingers)).GetSafeNormal();W.Hand[s]=Hold.TransformPosition(Middle-Fingers*8.2-Palm*3.4);W.Palm[s]=Hold.GetRotation()*FRotationMatrix::MakeFromYZ(s?Fingers:-Fingers,-Palm).ToQuat();};
  Grip(1,FVector(-2.2,.2,-5),FVector(.86,-.10,-.46),FVector(-.1,-1,-.1));if(Q.Gun==2)Grip(0,FVector(-.6,-.8,-6.6),FVector(.82,.34,-.40),FVector(.1,1,.15));else Grip(0,FVector(19,0,-.6),FVector(.62,.60,.34),FVector(-.1,.35,.93));
  if(B.Load>0)W.Hand[0]=FMath::Lerp(W.Hand[0],Aside,double(B.Load));
 }
 W.Hold=true;
 // The handgun is a second thing in the same hand; the rifle hangs across his back meanwhile.
 if(Z->Weapon&&!B.Side.IsValid())if(auto Look=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Night/Guns/View/SM_Carry2.SM_Carry2"),nullptr,LOAD_NoWarn)){auto H=NewObject<UStaticMeshComponent>(Z);H->SetStaticMesh(Look);H->SetCollisionEnabled(ECollisionEnabled::NoCollision);H->SetupAttachment(Z->Mesh,Z->Mesh->GetBoneName(Rig->Bone[SHandR]));H->SetVisibility(false);H->RegisterComponent();B.Side=H;}
 const bool Slung=Q.Gun!=5;if(Z->Weapon&&Slung!=B.Slung){B.Slung=Slung;Z->Weapon->AttachToComponent(Z->Mesh,FAttachmentTransformRules::KeepRelativeTransform,Z->Mesh->GetBoneName(Rig->Bone[Slung?SSpine2:SHandR]));
  if(Slung){const FTransform& Rest=Rig->Rest[Rig->Bone[SSpine2]];Z->Weapon->SetRelativeTransform(FTransform(FQuat(Rig->Face)*FQuat(FRotator(-58,90,0)),Rest.GetLocation()+FQuat(Rig->Face).RotateVector(FVector(-27,-4,4)))*Rest.Inverse());}}
 if(auto H=B.Side.Get())if(H->GetVisibleFlag()!=(Q.Gun==2))H->SetVisibility(Q.Gun==2);
 if(auto Piece=Q.Gun==5?ToRawPtr(Z->Weapon):Q.Gun==2?B.Side.Get():nullptr){const FQuat Turned=W.Palm[1]*Rig->Align[SHandR]*Rig->Face.Inverse()*Rig->Rest[Rig->Bone[SHandR]].GetRotation();const FTransform Else=Hold.GetRelativeTransform(FTransform(Turned,W.Hand[1]));Piece->SetRelativeTransform(Known?GunInHand(*Rig,Q.Gun,Else):Else);}
 B.Kept=W;
 // Boots on the floor, twice a stride, and harder when he runs.
 if(auto F=AGunFX::Get(Z)){const int32 Foot=All[Act].Distance>0&&Going?int32(FMath::Frac((W.Frame-All[Act].Onset)/All[Act].Frames+1)*2):-1;if(Foot>=0&&B.Foot>=0&&Foot!=B.Foot&&Eye(Z)<3200)F->At(F->Vary(TEXT("StepGround"),2),Seen-FVector(0,0,80),Small?.45f:.7f+.5f*FMath::Min(1.f,K/500),.82f,2);B.Foot=Foot;}
 static const bool Log=FParse::Param(FCommandLine::Get(),TEXT("StrideLog"));
 if(Log&&(B.Said-=D)<=0){B.Said=.1f;UE_LOG(LogTemp,Display,TEXT("STRIDE %s speed %.0f frame %.1f stretch %.2f hips %.0f veer %.0f back %d low %.1f small %.1f"),*All[Act].Name,Speed,W.Frame,W.Stretch,Off,W.Veer,int32(B.Back),B.Low,B.Small);}
 return true;
}
