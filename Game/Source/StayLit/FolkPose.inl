// How they look: the walk and the fear of people without a gun, the hand a child holds, and what a survivor does with a
// quiet moment. Every machine works this out for itself. Included by Folk.cpp.
struct FMannerism {uint8 Was=0;float T=0,Calm=0,Check=0,Shake=0,Sit=0,Head=0,Tip=0,Notice=0,NoticeFor=0,Next=4;};
static TMap<TWeakObjectPtr<const ARunner>,FMannerism>& Manners(){static TMap<TWeakObjectPtr<const ARunner>,FMannerism> All;return All;}
#ifdef FACE_READY
static void Spoken(const AActor* By,FFaceWant& Q){if(const auto C=ACampaign::Of(By))if(C->SaidBy.Get()==By){const double At=By->GetWorld()->GetTimeSeconds()-C->SaidAt;if(At>=0&&At<C->SaidFor){Q.Line=C->SaidLine.ToString();Q.LineAt=float(At);}}}
#endif
// The eyes of the nearest other person, if anyone is close.
static bool Company(const AActor* Me,double Far,FVector& Out){
 double Least=Far;bool Any=false;const FVector At=Me->GetActorLocation();
 for(TActorIterator<ACharacter> C(Me->GetWorld());C;++C){if(*C==Me)continue;const auto R=Cast<ARunner>(*C);if(R&&(!R->GetPlayerState()&&!R->Bot))continue;const double G=FVector::Dist(C->GetActorLocation(),At);if(G<Least){Least=G;Any=true;Out=C->GetActorLocation()+FVector(0,0,C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-(R?22:14));}}
 return Any;
}
#include "Grip.h"
namespace Night {
void Leisure(ARunner* R,FInfectedPose& W,FTransform& Hold,float D){
 if(R)ClimbPerson(R,R->Suit,R->GetActorLocation()+R->GetBaseAimRotation().Vector()*600+FVector(0,0,60),D); // on a ladder both hands are on the rungs
 if(!R||!R->Who||R->Ours())return;auto& M=Manners().FindOrAdd(R);const bool Up=R->Life>0;const uint8 Now=Up?R->Rest:0;
 if(Now!=M.Was){M.Was=Now;M.T=0;}M.T+=D;
 const auto To=[&](float& V,bool On,float Rate){V=FMath::FInterpTo(V,On?1.f:0.f,D,Rate);if(V<.002f)V=0;};
 To(M.Calm,Now>0,Now?2.6f:9.f);To(M.Check,Now==2&&M.T<2.7f,4);To(M.Shake,Now==3&&M.T<1.25f,9);To(M.Sit,Now==4,3);
 const bool Long=R->Tool==3||R->Tool==5;const float Beat=R->GetWorld()->GetTimeSeconds();
 if(M.Calm>0){ // the gun hangs where the arms are at ease
  const FTransform Easy=NewGrips()&&R->Tool?Carriage(R->Tool,StanceEasy,false):Long?FTransform(FRotator(-31,-48,10),FVector(17,12,-19)):FTransform(FRotator(-52,-14,0),FVector(23,5,-27));
  Hold.SetLocation(FMath::Lerp(Hold.GetLocation(),Easy.GetLocation(),double(M.Calm)));Hold.SetRotation(FQuat::Slerp(Hold.GetRotation(),Easy.GetRotation(),M.Calm));
 }
 if(M.Check>0){ // turned over in the light, one side and then the other
  const float Roll=FMath::Lerp(-52.f,34.f,FMath::SmoothStep(1.2f,1.9f,M.T));const FTransform See(FRotator(17,Long?-34.f:-20.f,Roll),Long?FVector(27,9,-9):FVector(32,3,-7));
  Hold.SetLocation(FMath::Lerp(Hold.GetLocation(),See.GetLocation(),double(M.Check)));Hold.SetRotation(FQuat::Slerp(Hold.GetRotation(),See.GetRotation(),M.Check));
 }
 // The head: down at the gun, a shake that flings the water off, and a look at whoever is there.
 FVector Eyes=FVector::ZeroVector;const bool Someone=Up&&Company(R,Now?560:0,Eyes);if((M.Next-=D)<=0){M.NoticeFor=FMath::FRandRange(1.3f,2.6f);M.Next=M.NoticeFor+FMath::FRandRange(5.f,12.f);}M.NoticeFor-=D;
 const bool Seen=Someone&&M.NoticeFor>0&&Now!=2;To(M.Notice,Seen,4);
 if(Seen){const FVector Way=R->GetActorTransform().InverseTransformPosition(Eyes)-FVector(0,0,66);M.Head=FMath::FInterpTo(M.Head,FMath::Clamp(float(Way.Rotation().Yaw),-66.f,66.f),D,6);M.Tip=FMath::FInterpTo(M.Tip,FMath::Clamp(float(Way.Rotation().Pitch),-25.f,20.f),D,6);}
 const float Fling=M.Shake*FMath::Sin(M.T*21)*17;
 const FQuat4f Turn(FRotator3f(M.Tip*M.Notice-22*M.Check-6*M.Shake,M.Head*M.Notice+Fling,Fling*.35f));W.Skull=Turn*W.Skull;
 W.Torso=FQuat4f(FRotator3f(-3*M.Calm-9*M.Sit,Fling*.3f+M.Head*M.Notice*.16f,0))*W.Torso;
#ifdef FACE_READY
 if(R->Suit&&Up){FFaceWant Q;Spoken(R,Q);const bool Busy=!Q.Line.IsEmpty();const bool Tense=!Now&&!Busy;Q.Mood[Story::FcBrowDown]=Tense?.35f:.08f;Q.Mood[Story::FcSquint]=Tense?.2f:0;Q.Wet=Rainy(R->GetWorld()->GetGameState<AField>()?R->GetWorld()->GetGameState<AField>()->District:0)?.7f:.1f;Q.Dirt=.35f;
  Q.Gaze=Seen?Eyes:R->GetActorLocation()+R->GetBaseAimRotation().Vector()*700+FVector(0,0,60);Q.Gazing=true;FaceStep(R->Suit,R->Who,Q,D);}
#endif
}
}
void AFolk::Pose(float D){
 if(Hosting())return;auto M=GetMesh();Life+=D;
 if(!Dressed){
  if(!Who)return;Dressed=true;Tags.AddUnique(Story::NameOf(Who));const double Tall=TallOf(Who);if(!HasAuthority())GetCapsuleComponent()->SetCapsuleSize(Child()?20:26,Tall);
  bool Made=false;
#ifdef FACE_READY
  Made=MakeCast(M,Who);if(Made)M->SetRelativeScale3D(FVector(CastScale(Who))); // a grown-up stands in for a child until the child is built
#endif
  if(!Made){static const int32 Body[]={1,1,7,6,2,6,7,3};Made=MakePerson(M,Body[Who<8?Who:0],FLinearColor(.5f,.5f,.55f));if(Child())M->SetRelativeScale3D(FVector(Tall/90));} // only if MakeCast could make nobody at all; the same people as its own stand-ins
  const auto Rig=M->GetSkeletalMeshAsset()?FRig::For(M->GetSkeletalMeshAsset()):nullptr;const FRotator Turn(0,Rig?-Rig->Face.Rotator().Yaw:0,0);M->SetRelativeLocationAndRotation(FVector(0,0,-Tall),Turn);CacheInitialMeshOffset(FVector(0,0,-Tall),Turn);
  M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetGenerateOverlapEvents(false);M->SetBoundsScale(1.5f);M->AddTickPrerequisiteActor(this);UE_LOG(LogTemp,Display,TEXT("FOLK %s stands at %s"),Story::NameOf(Who),*Soles().ToCompactString());
 }
 const auto Rig=M->GetSkeletalMeshAsset()?FRig::For(M->GetSkeletalMeshAsset()):nullptr;auto Anim=Cast<UInfectedAnim>(M->GetAnimInstance());if(!Rig||!Anim)return;
 static const int32 Stand=ClipNamed(TEXT("Civil_Stand")),Walk=ClipNamed(TEXT("Civil_Walk")),Jog=ClipNamed(TEXT("Soldier_Walk")),Run=ClipNamed(TEXT("Soldier_Run")),Sneak=ClipNamed(TEXT("Soldier_Crouch")),Small=ClipNamed(TEXT("Civil_Cower")),Heels=ClipNamed(TEXT("Civil_Heels")),Sit=ClipNamed(TEXT("Civil_Sit"));
 if(FMath::Min3(FMath::Min3(Stand,Walk,Jog),FMath::Min3(Run,Sneak,Small),FMath::Min(Heels,Sit))<0)return;auto& W=Anim->Want;const auto& All=Clips();
 // ---- shots close by make them flinch
 for(TActorIterator<ARunner> R(GetWorld());R;++R){int32& N=Heard.FindOrAdd(*R);if(R->Shots>N&&N&&FVector::Dist(R->GetActorLocation(),GetActorLocation())<1300)Startle=FMath::Min(1.f,Startle+.45f*(1-Scare*.4f));N=R->Shots;}Startle*=FMath::Exp(-3.4f*D);
 Scare=FMath::FInterpTo(Scare,Fear/255.f,D,4);
 // ---- legs
 const FVector Seen=M->GetComponentLocation();const float Real=At.IsZero()||D<.001f?0:float((Seen-At).Size2D())/D,Tall=float(TallOf(Who))/84;At=Seen;Pace=FMath::Lerp(Pace,FMath::Min(Real,750.f),1-FMath::Exp(-D*11));const bool Going=Pace>26;
 const float V=Pace/Tall; // a child takes the steps of someone faster
 const int32 Act=Going?(Doing==Following&&Scare>.62f&&V<290?Sneak:V>335?Run:V>(W.Clip==Jog?165:195)?Jog:Walk):Doing==Cowering||Doing==Sheltering?Small:Doing==Waiting?Heels:Doing==Resting?Sit:Stand;
 if(W.Clip<0){W.Clip=Act;W.Frame=0;W.Fade=1;}
 if(Act!=W.Clip){const bool Match=All[Act].Distance>0&&All[W.Clip].Distance>0;const float Phase=(W.Frame-All[W.Clip].Onset)/All[W.Clip].Frames;W.Old=W.Clip;W.OldFrame=W.Frame;W.Fade=0;W.Clip=Act;W.Frame=Match?All[Act].Onset+Phase*All[Act].Frames:All[Act].Distance>0?All[Act].Onset:FMath::FRand()*All[Act].Frames;}
 W.Fade=FMath::Min(1.f,W.Fade+D/(All[Act].Distance>0&&W.Old>=0&&All[W.Old].Distance>0?.24f:.42f));
 if(All[Act].Distance>0){
  const float Made=Act==Run?430:Act==Jog?250:Act==Sneak?205:125,Ratio=FMath::Clamp(V/Made,.4f,1.6f);W.Stretch=FMath::FInterpTo(W.Stretch,FMath::Clamp(FMath::Pow(Ratio,.45f),.76f,1.15f),D,10);
  const float Round=Pace/FMath::Max(1.f,All[Act].Distance*Rig->Leg*W.Stretch)*D;W.Frame=FMath::Fmod(W.Frame+Round*All[Act].Frames+All[Act].Frames,float(All[Act].Frames));if(W.Old>=0&&All[W.Old].Distance>0)W.OldFrame=FMath::Fmod(W.OldFrame+Round*All[W.Old].Frames,float(All[W.Old].Frames));
 }else W.Frame=FMath::Fmod(W.Frame+D*30*.8f,float(All[Act].Frames));
 const bool Air=GetCharacterMovement()->MovementMode==MOVE_Falling||GetCharacterMovement()->MovementMode==MOVE_Flying,Down=Act==Small||Act==Heels||Act==Sit;W.Plant=!Air;W.Grip=Pace>300?9:15;W.Loose=0;W.Drop=Down?0:Rig->Leg*(.05f*Scare+.09f*Startle);W.Veer=0;W.Steady=true;W.Aim=FQuat::Identity;
 // ---- where they look: at what frightens them, over their shoulder, at each other
 if((GlanceFor-=D)<=0){
  GlanceFor=FMath::FRandRange(.7f,2.2f);double Least=1300;bool Foe=false;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Active()){const double G=FVector::Dist(Z->GetActorLocation(),GetActorLocation());if(G<Least){Least=G;Gaze=Z->SkullPoint();Foe=true;}}
  FVector Who_;if(!Foe){if(FMath::FRand()<.6f&&Company(this,Child()?500:700,Who_))Gaze=Who_;else Gaze=GetActorLocation()+FRotator(FMath::FRandRange(-12.f,6.f),GetActorRotation().Yaw+FMath::FRandRange(-75.f,75.f),0).Vector()*500+FVector(0,0,60);}
 }
 const FVector Way=GetActorTransform().InverseTransformPosition(Gaze)-FVector(0,0,TallOf(Who)*.85);const float Yaw_=FMath::Clamp(float(Way.Rotation().Yaw),-68.f,68.f)*(FMath::Abs(Way.Rotation().Yaw)>125?0:1);
 Turned=FMath::FInterpTo(Turned,Yaw_*(Act==Small?.25f:1.f),D,5.5f);Glance=FMath::FInterpTo(Glance,FMath::Clamp(float(Way.Rotation().Pitch),-32.f,24.f)*(Act==Small?.2f:1.f),D,5.5f);
 const float Breath=FMath::Sin(Life*(1.7f+2.6f*Scare)+Who),Shiver=Scare*.8f*FMath::Sin(Life*31+Who*2);
 W.Torso=FQuat4f(FRotator3f(-(Down?0:8*Scare)-9*Startle+Breath*(.6f+.9f*Scare),Turned*.22f+Shiver*.4f,0));W.Skull=FQuat4f(FRotator3f(Glance*.8f-13*Startle+(Down?0:4*Scare),Turned*.72f,Shiver));W.Jaw=0;W.UpperWeight=0;
 // ---- hand in hand
 AFolk* Other=nullptr;if(Child())Other=Hand.Get();else for(TActorIterator<AFolk> F(GetWorld());F;++F)if(F->Hand==this)Other=*F;
 const bool Holds=IsValid(Other)&&!Down&&!Air&&FVector::Dist2D(Other->GetActorLocation(),GetActorLocation())<82&&FMath::Abs(Other->Soles().Z-Soles().Z)<45&&Other->Doing==Following;
 Low=FMath::FInterpTo(Low,Holds?1.f:0.f,D,6);W.Hold=false;W.Hands=3;
 if(Low>.03f&&IsValid(Other)){
  const auto Bone_=[&](const AFolk* F,int32 b){const auto Q=FRig::For(F->GetMesh()->GetSkeletalMeshAsset());return Q?F->GetMesh()->GetBoneLocation(F->GetMesh()->GetBoneName(Q->Bone[b])):F->GetActorLocation();};
  const int32 s=GetActorTransform().InverseTransformPosition(Other->GetActorLocation()).Y>0?1:0;const AFolk* Kid=Child()?this:Other,*Big=Child()?Other:this;
  const FVector A=Big->GetActorLocation(),B=Kid->GetActorLocation(),Middle=FMath::Lerp(A,B,.52);const double High=FMath::Min(Kid->Soles().Z+TallOf(Kid->Who)*1.34,Big->Soles().Z+92);const FVector Meet(Middle.X,Middle.Y,High+(Child()?-3:3)+2*FMath::Sin(Life*4)*FMath::Min(1.f,Pace/200));
  const FTransform World=M->GetComponentTransform();const auto In=[&](const FVector& P){return Rig->Face.UnrotateVector(World.InverseTransformVectorNoScale(P));};
  const FVector Chest=Bone_(this,SSpine2),Wrist=Bone_(this,s?SHandR:SHandL),Goal=FMath::Lerp(Wrist,Meet+(Child()?FVector(0,0,-6):FVector(0,0,7)),double(Low));const double Size=World.GetScale3D().X;
  W.Hold=true;W.Hands=s?2:1;W.Hand[s]=In(Goal-Chest)/FMath::Max(.2,Size);
  FVector Fingers=Child()?FVector(.35,s?.35:-.35,.85):FVector(.25,s?.2:-.2,-.95),Palm=Child()?FVector(.1,s?1:-1,-.2):FVector(-.2,s?-1:1,0);Fingers.Normalize();Palm=(Palm-Fingers*(Palm|Fingers)).GetSafeNormal();W.Palm[s]=FRotationMatrix::MakeFromYZ(s?Fingers:-Fingers,-Palm).ToQuat();
 }
#ifdef FACE_READY
 FFaceWant Q;Spoken(this,Q);Q.Mood[Story::FcBrowSad]=.15f+.65f*Scare;Q.Mood[Story::FcBrowUp]=.45f*Scare+.4f*Startle;Q.Mood[Story::FcFrown]=.35f*Scare;Q.Mood[Story::FcBlinkL]=Q.Mood[Story::FcBlinkR]=.8f*FMath::Max(0.f,Startle-.3f);if(Q.Line.IsEmpty())Q.Mood[Story::FcOpen]=.12f*Scare+.2f*Startle;
 if(Kin())ClimbPerson(this,M,FVector::ZeroVector,D);if(Who==Story::Segal){Q.Mood[Story::FcBrowSad]=0;Q.Mood[Story::FcSquint]=.3f;}Q.Tears=Kin()?.25f+.3f*Scare:0;Q.Gaze=Gaze;Q.Gazing=true;FaceStep(M,Who,Q,D);
#endif
}
