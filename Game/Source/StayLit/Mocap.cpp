#include "Mocap.h"
#include "Infected.h"
#include "Grip.h"
#include "JointRules.inl"
#include "JointCheck.h"
#include "Takes.h"
#include "Beast.h"
#include "Animation/AnimInstanceProxy.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Serialization/MemoryReader.h"
namespace Night {
// -NewHinges: knees and elbows of everybody that moves by captured motion stay on their hinge. Off until it is approved; the hands have a switch of their own (Grip.cpp).
static bool NewHinges(){static const bool On=FParse::Param(FCommandLine::Get(),TEXT("NewHinges"));return On;}
// Level shoulders in a sprint, for everybody. -OldSprint leaves the clip as it was recorded; so does the grip test without -NewHinges, which shows how it used to be.
static bool LevelSprint(){FString Show;static const bool On=!FParse::Param(FCommandLine::Get(),TEXT("OldSprint"))&&(NewHinges()||!FParse::Value(FCommandLine::Get(),TEXT("GripShow="),Show));return On;}
#include "Gait.inl"
// The knee bends forwards in every step of the walk, forwards and backwards, and the folded leg of the slide lies as a leg can lie. Hips and feet stay where they were.
// -OldGait brings the old legs back; so does the grip test without -NewGait, which shows how it used to be.
static bool NewGait(){FString Show;static const bool On=!FParse::Param(FCommandLine::Get(),TEXT("OldGait"))&&(FParse::Param(FCommandLine::Get(),TEXT("NewGait"))||!FParse::Value(FCommandLine::Get(),TEXT("GripShow="),Show));return On;}
const TArray<FClip>& Clips(){
 static const TArray<FClip> All=[]{
  TArray<FClip> Out;TArray<uint8> Bytes;
  if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Ward/Mocap.bin")))){UE_LOG(LogTemp,Error,TEXT("MOCAP file missing"));return Out;}
  FMemoryReader R(Bytes);int32 Magic=0,Count=0;R<<Magic<<Count;
  if(Magic!=0x4d4f4332||Count<1||Count>200){UE_LOG(LogTemp,Error,TEXT("MOCAP file not recognised"));return Out;}
  for(int32 c=0;c<Count;c++){
   FClip C;ANSICHAR Name[25]={};R.Serialize(Name,24);C.Name=ANSI_TO_TCHAR(Name);R<<C.Kind<<C.Frames<<C.Distance;
   if(C.Frames<1||C.Frames>2000||R.TotalSize()-R.Tell()<int64(C.Frames)*174){UE_LOG(LogTemp,Error,TEXT("MOCAP clip %s is damaged"),*C.Name);Out.Reset();return Out;}
   for(int32 f=0;f<C.Frames;f++){
    FVector3f H;R<<H.X<<H.Y<<H.Z;C.Hip.Add(H);uint8 Feet[2];R.Serialize(Feet,2);C.Feet.Add(Feet[0]|Feet[1]<<1);
    for(int32 b=0;b<Slots;b++){int16 Q[4];R.Serialize(Q,8);FQuat4f T(Q[0]/32767.f,Q[1]/32767.f,Q[2]/32767.f,Q[3]/32767.f);T.Normalize();C.Turn.Add(T);}
   }
   for(int32 f=0;f<C.Frames;f++)if((C.Feet[f]&1)&&!(C.Feet[(f+C.Frames-1)%C.Frames]&1)){C.Onset=f;break;}
   Out.Add(MoveTemp(C));
  }
  UE_LOG(LogTemp,Display,TEXT("MOCAP %d clips"),Out.Num());TakesInPlace(Out);
  // Soldier_Sprint came with both collarbones straight up into the neck and turned over, so every change into or out of it flipped the shoulders.
  if(LevelSprint())for(auto& C:Out)for(int32 f=0;f<C.Frames;f++)for(int32 s:{SClavicleL,SClavicleR}){const FQuat4f Chest=C.Turn[f*Slots+SSpine2];auto& Q=C.Turn[f*Slots+s];const FVector3f Side(0,s==SClavicleL?-1:1,0);if(((Chest.Inverse()*Q).RotateVector(Side)|Side)<.5f)Q=Chest;}
  if(NewGait())for(const auto& G:Gaits)for(auto& C:Out)if(C.Name==G.Name&&C.Frames==G.Frames)for(int32 f=0;f<C.Frames;f++)for(int32 s=0;s<6;s++){const int16* Q=G.Turn+(f*6+s)*4;FQuat4f T(Q[0]/32767.f,Q[1]/32767.f,Q[2]/32767.f,Q[3]/32767.f);T.Normalize();C.Turn[f*Slots+SThighL+s]=T;}
  return Out;
 }();
 return All;
}
int32 ClipNamed(const TCHAR* Name){const int32 i=Clips().IndexOfByPredicate([&](const FClip& C){return C.Name==Name;});return i;}
void FClip::Sample(float Frame,FQuat4f* Out,FVector3f& Pelvis,bool* Contact) const{
 const bool Loops=Kind<=7;
 float F=Loops?FMath::Fmod(Frame,float(Frames)):FMath::Clamp(Frame,0.f,float(Frames-1));if(F<0)F+=Frames;
 const int32 A=FMath::Min(FMath::FloorToInt(F),Frames-1),B=Loops?(A+1)%Frames:FMath::Min(A+1,Frames-1);const float T=F-A;
 Pelvis=FMath::Lerp(Hip[A],Hip[B],T);const uint8 Feet_=Feet[T<.5f?A:B];Contact[0]=(Feet_&1)!=0;Contact[1]=(Feet_&2)!=0;
 for(int32 i=0;i<Slots;i++)Out[i]=FQuat4f::Slerp(Turn[A*Slots+i],Turn[B*Slots+i],T);
}
TSharedPtr<FRig> FRig::For(USkeletalMesh* Mesh){
 static TMap<TWeakObjectPtr<USkeletalMesh>,TSharedPtr<FRig>> Known;
 if(!Mesh)return nullptr;if(auto Found=Known.Find(Mesh))return *Found;
 auto R=MakeShared<FRig>();const FReferenceSkeleton& Bones=Mesh->GetRefSkeleton();const int32 N=Bones.GetNum();
 R->Local=Bones.GetRefBonePose();R->Rest.SetNum(N);R->Parent.SetNum(N);R->Slot.Init(-1,N);
 for(int32 i=0;i<N;i++){R->Parent[i]=Bones.GetParentIndex(i);R->Rest[i]=R->Parent[i]<0?R->Local[i]:R->Local[i]*R->Rest[R->Parent[i]];}
 // The importer may turn the spaces of "Bip01 L Thigh" into other characters.
 auto Find=[&](const TCHAR* Name){
  auto Plain=[](FString S){FString T;for(TCHAR C:S)if(FChar::IsAlnum(C))T+=FChar::ToLower(C);return T;};
  const FString Want=Plain(FString(TEXT("Bip01"))+Name);
  for(int32 i=0;i<N;i++)if(Plain(Bones.GetBoneName(i).ToString())==Want)return i;
  return int32(INDEX_NONE);
 };
 static const TCHAR* Names[Slots]={TEXT("Pelvis"),TEXT("Spine"),TEXT("Spine1"),TEXT("Spine2"),TEXT("Neck"),TEXT("Head"),TEXT("LClavicle"),TEXT("LUpperArm"),TEXT("LForearm"),TEXT("LHand"),TEXT("RClavicle"),TEXT("RUpperArm"),TEXT("RForearm"),TEXT("RHand"),TEXT("LThigh"),TEXT("LCalf"),TEXT("LFoot"),TEXT("RThigh"),TEXT("RCalf"),TEXT("RFoot")};
 for(int32 s=0;s<Slots;s++){R->Align[s]=FQuat::Identity;R->Bone[s]=Find(Names[s]);if(R->Bone[s]<0){UE_LOG(LogTemp,Error,TEXT("MOCAP %s has no bone %s"),*Mesh->GetName(),Names[s]);Known.Add(Mesh,nullptr);return nullptr;}R->Slot[R->Bone[s]]=s;}
 auto At=[&](int32 S){return R->Rest[R->Bone[S]].GetLocation();};
 const FVector Right=(At(SThighR)-At(SThighL)).GetSafeNormal2D(),Ahead=FVector::CrossProduct(Right,FVector::UpVector);
 R->Face=FRotator(0,Ahead.Rotation().Yaw,0).Quaternion();
 auto Match=[&](int32 S,const FVector& End,const FVector& Canon){R->Align[S]=FQuat::FindBetweenNormals(R->Face.UnrotateVector((End-At(S)).GetSafeNormal()),Canon);};
 const int32 Knuckle[2]={Find(TEXT("LFinger2")),Find(TEXT("RFinger2"))};
 for(int32 Side=0;Side<2;Side++){
  const FVector Out(0,Side?1:-1,0);const int32 A=Side?SArmR:SArmL,L=Side?SThighR:SThighL;
  Match(A,At(A+1),Out);Match(A+1,At(A+2),Out);
  R->Align[A+2]=Knuckle[Side]>=0?FQuat::FindBetweenNormals(R->Face.UnrotateVector((R->Rest[Knuckle[Side]].GetLocation()-At(A+2)).GetSafeNormal()),Out):R->Align[A+1];
  if(const int32 Palm=Find(Side?TEXT("RPalm"):TEXT("LPalm"));Palm>=0&&Knuckle[Side]>=0){
   const FVector X=R->Face.UnrotateVector(R->Rest[Knuckle[Side]].GetLocation()-At(A+2)),Z=R->Face.UnrotateVector(R->Rest[Palm].GetLocation()-At(A+2));
   R->Align[A+2]=FRotationMatrix::MakeFromXZ(Out,FVector(0,0,-1)).ToQuat()*FRotationMatrix::MakeFromXZ(X,Z).ToQuat().Inverse();R->Palms=true;
  }
  Match(L,At(L+1),FVector(0,0,-1));Match(L+1,At(L+2),FVector(0,0,-1));
 }
 for(int32 Side=0;Side<2;Side++){ // a hand without a mark for its palm is read from its knuckles
  const int32 H=Side?SHandR:SHandL;for(int32 f=0;f<5;f++)for(int32 j=0;j<3;j++)R->Finger[Side][f][j]=Find(*FString::Printf(TEXT("%sFinger%d%s"),Side?TEXT("R"):TEXT("L"),f,j?*FString::FromInt(j):TEXT("")));
  R->Grasp[Side]=R->Align[H];const int32 a=R->Finger[Side][1][0],b=R->Finger[Side][4][0];if(R->Palms||Knuckle[Side]<0||a<0||b<0)continue;
  const FVector Out(0,Side?1:-1,0),X=R->Face.UnrotateVector(R->Rest[Knuckle[Side]].GetLocation()-At(H)),Across=R->Face.UnrotateVector(R->Rest[a].GetLocation()-R->Rest[b].GetLocation());FVector Z=FVector::CrossProduct(X,Across).GetSafeNormal();if(Z.Z>0||(FMath::Abs(Z.Z)<.25&&Z.Y*Out.Y>0))Z=-Z; // palms look down or to the body at rest
  R->Grasp[Side]=FRotationMatrix::MakeFromXZ(Out,FVector(0,0,-1)).ToQuat()*FRotationMatrix::MakeFromXZ(X,Z).ToQuat().Inverse();
 }
 R->Name=Mesh->GetName();FillGrips(*R);
 R->Thigh=FVector::Dist(At(SThighL),At(SCalfL));R->Calf=FVector::Dist(At(SCalfL),At(SFootL));R->Leg=R->Thigh+R->Calf;R->Ankle=(At(SFootL).Z+At(SFootR).Z)*.5;
 R->Jaw=Find(TEXT("MJaw"));
 // Rest the fingers in a loose claw instead of the flat hands of the scan pose. Fields and Tompkins close them round a grip, the first finger at the trigger;
 // the other people of the story let them hang. Scenes bend them themselves.
 const FString Whose=Mesh->GetName();const bool Grips=Whose==TEXT("SK_Fields")||Whose==TEXT("SK_Tompkins"),Person=Mesh->GetPathName().StartsWith(TEXT("/Game/Night/Cast/"));
 static constexpr float Hold[2][5][3]={{{26,20,18},{48,52,30},{52,56,32},{54,58,32},{56,60,34}},{{34,20,18},{28,30,14},{62,72,38},{68,76,40},{72,78,40}}};
 for(int32 Side=0;Side<2;Side++)for(int32 Finger=0;Finger<5;Finger++)for(int32 Joint=0;Joint<3;Joint++){
  const int32 B=Find(*FString::Printf(TEXT("%sFinger%d%s"),Side?TEXT("R"):TEXT("L"),Finger,Joint?*FString::FromInt(Joint):TEXT("")));if(B<0)continue;
  const FVector Along=R->Rest[B].GetLocation()-R->Rest[R->Parent[B]].GetLocation(),Palm=R->Face.RotateVector(FVector(0,0,-1));
  FVector Hinge=FVector::CrossProduct(Along,Person&&Finger==0?(Palm*.55-R->Face.RotateVector(FVector(.6,Side?-.3:.3,0))).GetSafeNormal():Palm).GetSafeNormal();if(Hinge.IsNearlyZero())continue;
  const float Bend=FMath::DegreesToRadians(Grips?Hold[Side][Finger][Joint]:Person?(Finger==0?8.f:Joint==1?24.f:10.f+3*Finger):Finger==0?14.f:Joint==1?46.f:26.f+3*Finger);
  const FQuat Parent=R->Rest[R->Parent[B]].GetRotation();
  R->Local[B].SetRotation(Parent.Inverse()*FQuat(Hinge,Bend)*Parent*R->Local[B].GetRotation());
 }
 UE_LOG(LogTemp,Display,TEXT("MOCAP rig %s: %d bones, leg %.1f, ankle %.1f, facing %.0f"),*Mesh->GetName(),N,R->Leg,R->Ankle,R->Face.Rotator().Yaw);
 Known.Add(Mesh,R);return R;
}
}
using namespace Night;
struct FInfectedProxy : public FAnimInstanceProxy {
 FInfectedPose Want;TSharedPtr<FRig> Rig;FArmState Arms;FJointWatch Watch;using FBones=TArray<FTransform,TInlineAllocator<128>>;
 FVector Planted[2],Drift[2]={FVector::ZeroVector,FVector::ZeroVector};bool Held[2]={false,false};int32 Stepping=-1;
 FInfectedProxy(UAnimInstance* I):FAnimInstanceProxy(I){}
 virtual void Initialize(UAnimInstance* I) override{FAnimInstanceProxy::Initialize(I);if(auto C=I->GetSkelMeshComponent())Rig=FRig::For(C->GetSkeletalMeshAsset());}
 virtual void PreUpdate(UAnimInstance* I,float D) override{FAnimInstanceProxy::PreUpdate(I,D);Want=CastChecked<UInfectedAnim>(I)->Want;Want.Step=D;}
 virtual bool Evaluate(FPoseContext& Out) override{
  Out.ResetToRefPose();
  FBones C;if(!Figure(C))return true;const FRig& R=*Rig;const FBoneContainer& Bones=Out.Pose.GetBoneContainer();
  for(FCompactPoseBoneIndex i:Out.Pose.ForEachBoneIndex()){
   const int32 M=Bones.MakeMeshPoseIndex(i).GetInt(),P=R.Parent[M];FTransform T=P<0?C[M]:C[M].GetRelativeTransform(C[P]);T.NormalizeRotation();Out.Pose[i]=T;
  }
  return true;
 }
 // The whole pose, every bone in the space of the component.
 bool Figure(FBones& C){
  const auto& All=Clips();if(!Rig||!All.IsValidIndex(Want.Clip))return false;
  const FRig& R=*Rig;FQuat4f D[Slots];FVector3f Hip;bool Contact[2];
  All[Want.Clip].Sample(Want.Frame,D,Hip,Contact);
  if(Want.Fade<1&&All.IsValidIndex(Want.Old)){
   FQuat4f E[Slots];FVector3f OldHip;bool OldContact[2];All[Want.Old].Sample(Want.OldFrame,E,OldHip,OldContact);
   const float T=Want.Fade*Want.Fade*(3-2*Want.Fade);for(int32 i=0;i<Slots;i++)D[i]=FQuat4f::Slerp(E[i],D[i],T);Hip=FMath::Lerp(OldHip,Hip,T);
   if(T<.5f){Contact[0]=OldContact[0];Contact[1]=OldContact[1];}
  }
  if(Want.Veer!=0){const FQuat4f Way(FVector3f::UpVector,FMath::DegreesToRadians(Want.Veer));for(int32 i=SThighL;i<Slots;i++)D[i]=Way*D[i];}
  if(Want.UpperWeight>0&&All.IsValidIndex(Want.Upper)){
   FQuat4f E[Slots];FVector3f Skip;bool None[2];All[Want.Upper].Sample(Want.UpperFrame,E,Skip,None);
   for(int32 i=SSpine;i<SThighL;i++)D[i]=FQuat4f::Slerp(D[i],E[i],Want.UpperWeight*(i==SSpine?.45f:i==SSpine1?.8f:1.f));
  }
  // Posture, hit reactions and gaze sit on top of the captured motion.
  for(int32 i=SSpine;i<SThighL;i++){
   const float Share=i==SSpine?.35f:i==SSpine1?.7f:1.f;D[i]=FQuat4f::Slerp(FQuat4f::Identity,Want.Torso,Share)*D[i];
   if(i==SNeck||i==SHead)D[i]=FQuat4f::Slerp(FQuat4f::Identity,Want.Skull,i==SNeck?.45f:1.f)*D[i];
  }
  // A ruined arm hangs from the shoulder.
  for(int32 s=0;s<2;s++)if(Want.Hang[s]>0){const FQuat4f Limp=D[SSpine2]*FQuat4f(FVector3f::ForwardVector,s?1.42f:-1.42f);const int32 A=s?SArmR:SArmL;for(int32 k=0;k<3;k++)D[A+k]=FQuat4f::Slerp(D[A+k],Limp,Want.Hang[s]*(k?.9f:.95f));}
  const int32 N=R.Local.Num();C.SetNumUninitialized(N);const FQuat Back=R.Face.Inverse();
  for(int32 i=0;i<N;i++){
   const int32 P=R.Parent[i],S=R.Slot[i];if(P<0){C[i]=R.Local[i];continue;}
   FVector L=C[P].TransformPosition(R.Local[i].GetLocation());FQuat Q=S>=0?R.Face*FQuat(D[S])*R.Align[S]*Back*R.Rest[i].GetRotation():C[P].GetRotation()*R.Local[i].GetRotation();
   if(S==SPelvis)L=R.Face.RotateVector(FVector(Hip)*R.Leg)-FVector(0,0,Want.Drop);
   if(i==R.Jaw)Q=R.Face*FQuat(FVector::RightVector,Want.Jaw*.55f)*Back*Q;
   Q.Normalize();
   // Biped bones run along X, so thickness is Y and Z.
   const float G=S==SSpine||S==SSpine1?Want.Girth:S==SPelvis||S==SSpine2?FMath::Lerp(1.f,Want.Girth,.55f):S==SThighL||S==SThighR||S==SCalfL||S==SCalfR||S==SArmL||S==SArmR||S==SForearmL||S==SForearmR?Want.Limbs:1.f;
   C[i]=FTransform(Q,L,FVector(1,G,G));
  }
  Feet(C,R,Contact);if(Want.Hold)Hands(C,R,R.Face*(Want.Steady?Want.Aim:FQuat(D[SSpine2])));
  if(NewHinges()&&!Want.OneLeg&&!Want.Beast.IsValid()){const uint64 T0=JointTest()?FPlatformTime::Cycles64():0;const int32 Put=Rules::Hinges(C,R,!Want.Hold);if(T0)JointTime(FPlatformTime::Cycles64()-T0,Put);}
  if(JointTest()&&!Want.OneLeg&&!Want.Beast.IsValid())JointCheck(R.Name,C.GetData(),R,Watch,Want.Step,false);if(Want.OneLeg)LegOnly(C,R);
  if(Want.Beast.IsValid())BeastPose(*Want.Beast,C,R,GetComponentTransform());
  return true;
 }
 // Shrinks all but the right leg, the one that is out in front in a slide, to a point in its hip.
 void LegOnly(TArray<FTransform,TInlineAllocator<128>>& C,const FRig& R){
  const FVector Mid=C[R.Bone[SThighR]].GetLocation();TArray<bool,TInlineAllocator<128>> Leg;Leg.Init(false,R.Parent.Num());
  for(int32 i=0;i<R.Parent.Num();i++){const int32 P=R.Parent[i];Leg[i]=i==R.Bone[SThighR]||(P>=0&&Leg[P]);if(!Leg[i]&&P>=0)C[i]=FTransform(C[i].GetRotation(),Mid,FVector(.01));}
 }
 // A gun carried as people do it: the butt goes with the shoulder, the head comes down to the sights, the elbows find a place where the wrists are straight, and the fingers lie on the metal.
 void Carried(FBones& C,const FRig& R,const FQuat& Chest){
  const auto& G=Want.Grips;const FVector Base=C[R.Bone[SSpine2]].GetLocation();const FQuat Torso=C[R.Bone[SSpine2]].GetRotation()*R.Rest[R.Bone[SSpine2]].GetRotation().Inverse()*R.Face*R.Align[SSpine2].Inverse();
  FVector Shift=FVector::ZeroVector;if(G.Shoulder>0){
   {const FBones Old=C;const int32 Cl=R.Bone[SClavicleR];C[Cl].SetRotation(FQuat(Torso.GetAxisX(),.3*G.Shoulder)*C[Cl].GetRotation());Rules::Follow(C,Old,R,Cl);} // the shoulder comes up to the gun
   const FVector Pocket=C[R.Bone[SArmR]].GetLocation()+Torso.RotateVector(FVector(8,-9,5)),Off=Pocket-(Base+Chest.RotateVector(G.Butt));Shift=Off.GetClampedToMaxSize(7)*G.Shoulder;}
  if(G.Cheek>0){const FVector Ahead=Chest.GetAxisX(),Eye=Rules::EyeOf(C,R);FVector Off=Base+Shift+Chest.RotateVector(G.Sight)-Eye;Off-=Ahead*(Off|Ahead);const FVector Goal=Eye+Off.GetClampedToMaxSize(14)*G.Cheek;for(int32 i=0;i<3;i++)Rules::Nestle(C,R,Goal,Ahead);}
  for(int32 s=1;s>=0;s--)if(Want.Hands&(1<<s)){
   Rules::Arm(C,R,s,Base+Shift+Chest.RotateVector(Want.Hand[s]),(Chest*Want.Palm[s]).GetNormalized(),Chest.RotateVector(G.Pole[s]),1-G.Free[s],Arms,Want.Step);
   if(const auto Grip=G.Thing[s]<0?nullptr:GripOf(G.Thing[s],s,R)){if(!s&&G.Round>0)Rules::Fingers(C,R,s,FrontGrip(G.Thing[s],R,G.Round),G.Shut[s],G.Pull);else Rules::Fingers(C,R,s,*Grip,G.Shut[s],G.Pull);}
  }
 }
 // Two bone IK for both arms, so the hands stay on the gun however the body breathes.
 void Hands(TArray<FTransform,TInlineAllocator<128>>& C,const FRig& R,const FQuat& Chest){
  if(Want.Grips.Thing[1]>=0&&NewGrips()){Carried(C,R,Chest);return;}Arms=FArmState();
  const FVector Base=C[R.Bone[SSpine2]].GetLocation();const FQuat Back=R.Face.Inverse();
  for(int32 s=0;s<2;s++)if(Want.Hands&(1<<s)){
   const int32 T=R.Bone[s?SArmR:SArmL],K=R.Bone[s?SForearmR:SForearmL],H=R.Bone[s?SHandR:SHandL];const TArray<FTransform,TInlineAllocator<128>> Was=C;
   const FVector Top=C[T].GetLocation(),Elbow=C[K].GetLocation(),Wrist=C[H].GetLocation();const double A=FVector::Dist(Top,Elbow),B=FVector::Dist(Elbow,Wrist);
   FVector Way=Base+Chest.RotateVector(Want.Hand[s])-Top;const double Span=FMath::Clamp(Way.Size(),12.,A+B-.4);Way.Normalize();const FVector Aim=Top+Way*Span;
   FVector Bend=Chest.RotateVector(FVector(-.35,s?.75:-.75,-1));Bend=(Bend-Way*(Bend|Way)).GetSafeNormal();const double Along=(A*A-B*B+Span*Span)/(2*Span);const FVector Joint=Top+Way*Along+Bend*FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
   C[T].SetRotation(FQuat::FindBetweenNormals((Elbow-Top).GetSafeNormal(),(Joint-Top).GetSafeNormal())*C[T].GetRotation());
   C[K].SetRotation(FQuat::FindBetweenNormals((Wrist-Elbow).GetSafeNormal(),(Aim-Joint).GetSafeNormal())*C[K].GetRotation());C[K].SetLocation(Joint);
   C[H].SetLocation(Aim);C[H].SetRotation((Chest*Want.Palm[s]*R.Align[s?SHandR:SHandL]*Back*R.Rest[H].GetRotation()).GetNormalized());
   if(R.Palms){ // half of a turned wrist is really the forearm turning
    const FQuat Twist=C[H].GetRotation()*(C[K].GetRotation()*Was[K].GetRotation().Inverse()*Was[H].GetRotation()).Inverse();const FVector Axis=(Aim-Joint).GetSafeNormal();
    C[K].SetRotation(FQuat(Axis,.5*FRotator::NormalizeAxis(FMath::RadiansToDegrees(Twist.GetTwistAngle(Axis)))*UE_PI/180)*C[K].GetRotation());
   }
   TArray<bool,TInlineAllocator<128>> Mine;Mine.Init(false,R.Parent.Num());Mine[T]=true;for(int32 i=T+1;i<R.Parent.Num();i++){const int32 P=R.Parent[i];if(P<0||!Mine[P])continue;Mine[i]=true;if(i!=K&&i!=H)C[i]=Was[i].GetRelativeTransform(Was[P])*C[P];}
  }
 }
 // Two bone IK: a planted foot keeps its place in the world and never sinks into the ground.
 void Feet(TArray<FTransform,TInlineAllocator<128>>& C,const FRig& R,const bool* Contact){
  if(!Want.Plant){Stepping=-1;Held[0]=Held[1]=false;Drift[0]=Drift[1]=FVector::ZeroVector;return;}
  const FTransform& World=GetComponentTransform();const FVector Ahead=R.Face.RotateVector(FRotator(0,Want.Veer,0).Vector());const double Floor=R.Ankle*(1-.5*Want.Loose),Middle=C[R.Bone[SPelvis]].GetLocation()|Ahead;
  for(int32 s=0;s<2;s++){
   const int32 T=R.Bone[s?SThighR:SThighL],K=R.Bone[s?SCalfR:SCalfL],F=R.Bone[s?SFootR:SFootL];
   const FVector Hip=C[T].GetLocation(),Knee=C[K].GetLocation(),Foot=C[F].GetLocation(),Step=Foot+Ahead*(((Foot|Ahead)-Middle)*(Want.Stretch-1));const FVector Now=World.TransformPosition(Step);
   if(Contact[s]&&Want.Loose<.5f){
    if(!Held[s]){Held[s]=true;Planted[s]=Now+Drift[s];}
    FVector Off=Planted[s]-Now;Off.Z=0;if(Off.SizeSquared()>FMath::Square(Want.Grip)){Off=Off.GetClampedToMaxSize(Want.Grip);Planted[s]=Now+Off;}
    if(Want.Steady&&Clips()[Want.Clip].Distance<=0){ // standing: a foot left in a bad place steps back under the body, one at a time
     if(Stepping<0&&Off.SizeSquared()>5*5)Stepping=s;if(Stepping==s){Off*=FMath::Exp(-9*Want.Step);Planted[s]=Now+Off;if(Off.SizeSquared()<1)Stepping=-1;}
    }else Stepping=-1;
    Drift[s]=Off;
   }else{Held[s]=false;Drift[s]*=FMath::Exp(-13*Want.Step);}
   FVector Aim=Step+World.InverseTransformVector(Drift[s])+FVector(0,0,Want.Drop*(1-Want.Loose));const double Lift=Stepping==s?FMath::Min(5.,Drift[s].Size()*.4):0;
   if(Aim.Z<Floor)Aim.Z=Floor;else if(Contact[s]&&Aim.Z>R.Ankle+5)Aim.Z=FMath::Lerp(Aim.Z,double(R.Ankle+5),.6);
   Aim.Z+=Lift;
   if(FVector::DistSquared(Aim,Foot)<.04)continue;
   const double A=FVector::Dist(Hip,Knee),B=FVector::Dist(Knee,Foot);FVector Way=Aim-Hip;double Span=FMath::Clamp(Way.Size(),8.,A+B-.3);
   if(Want.Steady){const double Soft=(A+B)*.955,Rest=(A+B)*.988-Soft;if(const double Long=Way.Size();Long>Soft)Span=Soft+Rest*(1-FMath::Exp((Soft-Long)/Rest));} // a knee never snaps straight
   Way.Normalize();Aim=Hip+Way*Span;
   FVector Bend=Knee-Hip;if(Want.Steady){const FVector Leg=(Foot-Hip).GetSafeNormal();Bend=Bend-Leg*(Bend|Leg)+R.Face.RotateVector(FVector::ForwardVector)*7;} // a straight leg has no say in where its knee goes
   Bend-=Way*(Bend|Way);if(!Bend.Normalize(1e-4))Bend=R.Face.RotateVector(FVector::ForwardVector);
   const double Along=(A*A-B*B+Span*Span)/(2*Span);const FVector Joint=Hip+Way*Along+Bend*FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
   const FQuat Sole=C[F].GetRotation();
   C[T].SetRotation(FQuat::FindBetweenNormals((Knee-Hip).GetSafeNormal(),(Joint-Hip).GetSafeNormal())*C[T].GetRotation());
   C[K].SetRotation(FQuat::FindBetweenNormals((Foot-Knee).GetSafeNormal(),(Aim-Joint).GetSafeNormal())*C[K].GetRotation());
   C[K].SetLocation(Joint);const FTransform Was=C[F];C[F].SetLocation(Aim);C[F].SetRotation(Sole);
   for(int32 i=F+1;i<R.Parent.Num();i++){int32 P=i;while(P>F)P=R.Parent[P];if(P==F)C[i]=C[i].GetRelativeTransform(Was)*C[F];}
  }
 }
};
FAnimInstanceProxy* UInfectedAnim::CreateAnimInstanceProxy(){return new FInfectedProxy(this);}

#include "GripTest.inl"
