// The body of someone in a cutscene: captured motion, and over it the breath, the look, the hands on things and the feet on
// the ground. Runs on a worker thread. Included by Cinema.cpp.
static const TArray<FClip>& ActingClips(){
 static const TArray<FClip> All=[]{
  TArray<FClip> Out;TArray<uint8> Bytes;if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Ward/Acting.bin")))){UE_LOG(LogTemp,Error,TEXT("ACTING file missing"));return Out;}
  FMemoryReader R(Bytes);int32 Magic=0,Count=0;R<<Magic<<Count;if(Magic!=0x4d4f4332||Count<1||Count>200)return Out;
  for(int32 c=0;c<Count;c++){
   FClip C;ANSICHAR Name[25]={};R.Serialize(Name,24);C.Name=ANSI_TO_TCHAR(Name);R<<C.Kind<<C.Frames<<C.Distance;if(C.Frames<1||C.Frames>2000||R.TotalSize()-R.Tell()<int64(C.Frames)*174){Out.Reset();return Out;}
   for(int32 f=0;f<C.Frames;f++){
    FVector3f H;R<<H.X<<H.Y<<H.Z;C.Hip.Add(H);uint8 Feet[2];R.Serialize(Feet,2);C.Feet.Add(Feet[0]|Feet[1]<<1);
    for(int32 b=0;b<Slots;b++){int16 Q[4];R.Serialize(Q,8);FQuat4f T(Q[0]/32767.f,Q[1]/32767.f,Q[2]/32767.f,Q[3]/32767.f);T.Normalize();C.Turn.Add(T);}
   }
   for(int32 f=0;f<C.Frames;f++)if((C.Feet[f]&1)&&!(C.Feet[(f+C.Frames-1)%C.Frames]&1)){C.Onset=f;break;}
   Out.Add(MoveTemp(C));
  }
  UE_LOG(LogTemp,Display,TEXT("ACTING %d takes"),Out.Num());return Out;
 }();
 return All;
}
// Numbers from 1000 are takes made for scenes, the others are those of the match.
static const FClip* ClipOf(int32 i){if(i<0)return nullptr;const auto& A=i>=1000?ActingClips():Clips();return A.IsValidIndex(i%1000)?&A[i%1000]:nullptr;}
static int32 TakeNamed(const TCHAR* Name){const int32 i=ActingClips().IndexOfByPredicate([&](const FClip& C){return C.Name==Name;});return i>=0?1000+i:ClipNamed(Name);}
// Finger joints of one model: which bone, about what it bends, and how it is when the hand is flat.
struct FFingers {int32 Bone[2][5][3];FQuat Flat[2][5][3];FVector Hinge[2][5][3];FQuat Flip[2][5][3];bool Any=false;TBitArray<> Joint;
 static TSharedPtr<FFingers> For(USkeletalMesh* Mesh,const FRig& R){
  static TMap<TWeakObjectPtr<USkeletalMesh>,TSharedPtr<FFingers>> Known;if(auto F=Known.Find(Mesh))return *F;auto Out=MakeShared<FFingers>();const auto& Ref=Mesh->GetRefSkeleton();const auto Local=Ref.GetRefBonePose();Out->Joint.Init(false,Ref.GetNum());
  const auto Find=[&](const FString& Name){for(int32 i=0;i<Ref.GetNum();i++){FString T;for(TCHAR C:Ref.GetBoneName(i).ToString())if(FChar::IsAlnum(C))T+=FChar::ToLower(C);if(T==Name)return i;}return int32(INDEX_NONE);};
  for(int32 s=0;s<2;s++)for(int32 f=0;f<5;f++)for(int32 j=0;j<3;j++){
   const int32 B=Find(FString::Printf(TEXT("bip01%sfinger%d%s"),s?TEXT("r"):TEXT("l"),f,j?*FString::FromInt(j):TEXT("")));Out->Bone[s][f][j]=B;if(B<0)continue;Out->Any=true;Out->Joint[B]=true;
   const int32 P=R.Parent[B];const FQuat Parent=R.Rest[P].GetRotation();Out->Flat[s][f][j]=Local[B].GetRotation();
   Out->Flip[s][f][j]=(Parent.Inverse()*R.Face*R.Align[s?SHandR:SHandL].Inverse()).GetNormalized(); // from the directions of the flat hand to those of the parent bone
   // The thumb folds across the palm, the others towards it.
   const FVector Hand=R.Rest[R.Bone[s?SHandR:SHandL]].GetLocation(),Along=(R.Rest[B].GetLocation()-(j?R.Rest[P].GetLocation():Hand)).GetSafeNormal(),Down=R.Face.RotateVector(FVector(0,0,-1)),Ahead=R.Face.RotateVector(FVector(1,0,0));
   const FVector To=f==0?(Down*.55-Ahead*.6+R.Face.RotateVector(FVector(0,s?.3:-.3,0))).GetSafeNormal():Down;Out->Hinge[s][f][j]=Parent.UnrotateVector(FVector::CrossProduct(Along,To).GetSafeNormal());
  }
  Known.Add(Mesh,Out);return Out;
 }
};
struct FActProxy : public FAnimInstanceProxy {
 using FBones=TArray<FTransform,TInlineAllocator<160>>;
 FActPose Want;TSharedPtr<FRig> Rig;TSharedPtr<FFingers> Fingers;
 FVector Held[2],Out[2],Origin[2];float HeldYaw[2]={0,0},OriginYaw[2]={0,0},Stride[2]={1,1};FVector Drift[2]={FVector::ZeroVector,FVector::ZeroVector};bool Down[2]={false,false},Was=false,Fresh=true;
 FActProxy(UAnimInstance* I):FAnimInstanceProxy(I){for(int32 s=0;s<2;s++)Held[s]=Out[s]=Origin[s]=FVector::ZeroVector;}
 virtual void Initialize(UAnimInstance* I) override{FAnimInstanceProxy::Initialize(I);if(auto C=I->GetSkelMeshComponent())if(auto M=C->GetSkeletalMeshAsset()){Rig=FRig::For(M);if(Rig)Fingers=FFingers::For(M,*Rig);}Fresh=true;}
 virtual void PreUpdate(UAnimInstance* I,float D) override{FAnimInstanceProxy::PreUpdate(I,D);Want=CastChecked<UActAnim>(I)->Want;Want.Step=FMath::Max(D,.0001f);}
 virtual void PostUpdate(UAnimInstance* I) const override{FAnimInstanceProxy::PostUpdate(I);auto A=CastChecked<UActAnim>(I);A->Sole[0]=Out[0];A->Sole[1]=Out[1];}
 static FQuat4f Turn(float Pitch,float Yaw,float Roll=0){return FQuat4f(FRotator3f(Pitch,Yaw,Roll));}
 // Turns everything from the waist up by Q, a third of it in each bone of the back.
 static void Bend(FQuat4f* D,const FQuat4f& Q){for(int32 i=SSpine;i<SThighL;i++)D[i]=FQuat4f::Slerp(FQuat4f::Identity,Q,i==SSpine?.3f:i==SSpine1?.65f:1.f)*D[i];}
 FVector Set_=FVector::ZeroVector; // what brings the hips onto the seat, or the knees to the floor
 void Build(FBones& C,const FRig& R,const FQuat4f* D,const FVector3f& Hip) const{
  const int32 N=R.Local.Num();const FQuat Back=R.Face.Inverse();C.SetNumUninitialized(N);
  for(int32 i=0;i<N;i++){
   const int32 P=R.Parent[i],S=R.Slot[i];if(P<0){C[i]=R.Local[i];continue;}
   FVector L=C[P].TransformPosition(R.Local[i].GetLocation());FQuat Q=S>=0?R.Face*FQuat(D[S])*R.Align[S]*Back*R.Rest[i].GetRotation():C[P].GetRotation()*R.Local[i].GetRotation();
   if(S==SPelvis)L=R.Face.RotateVector(FVector(Hip)*R.Leg)-FVector(0,0,Want.Drop)+Set_;
   if(i==R.Jaw)Q=R.Face*FQuat(FVector::RightVector,Want.Jaw*.55f)*R.Face.Inverse()*Q;
   Q.Normalize();C[i]=FTransform(Q,L);
  }
  if(Fingers&&Fingers->Any)for(int32 s=0;s<2;s++)for(int32 f=0;f<5;f++)for(int32 j=0;j<3;j++){
   const int32 B=Fingers->Bone[s][f][j];if(B<0)continue;const int32 P=R.Parent[B];const float K=Want.Curl[s][f],Deg=f==0?FMath::Lerp(4.f,j==0?26.f:j==1?38.f:46.f,K):FMath::Lerp(j==0?4.f:6.f,j==0?72.f:j==1?96.f:62.f,K);
   FQuat Turned(Fingers->Hinge[s][f][j],FMath::DegreesToRadians(Deg));if(Want.Solved[s][f]>.001f){const FQuat& X=Fingers->Flip[s][f][j];Turned=FQuat::Slerp(Turned,X*FQuat(Want.Joint[s][f][j])*X.Inverse(),Want.Solved[s][f]);}
   C[B]=FTransform((C[P].GetRotation()*Turned*Fingers->Flat[s][f][j]).GetNormalized(),C[P].TransformPosition(R.Local[B].GetLocation()));
   for(int32 i=B+1;i<N;i++)if(R.Parent[i]==B&&!Fingers->Joint[i])C[i]=R.Local[i]*C[B];
  }
 }
 FQuat GunTurn_=FQuat::Identity;FVector GunOff_=FVector::ZeroVector; // the way of the gun while the chest is turned behind it, and what brings its butt to the shoulder
 float Sunk=0;FTransform Rode=FTransform::Identity;bool Riding=false; // how far the hips have come down for the legs; where the train was under the feet
 float Shoulder[2][2]={};bool Raised=false; // how far each shoulder has come forward and up
 virtual bool Evaluate(FPoseContext& Pose) override{
  Pose.ResetToRefPose();if(!Rig||!ClipOf(Want.Body[0].Clip))return true;const FRig& R=*Rig;
  FQuat4f D[Slots];FVector3f Hip(0,0,1.18f);bool Contact[2]={true,true};bool First=true;
  for(const auto& B:Want.Body)if(const auto C=ClipOf(B.Clip);C&&(B.W>0||First)){
   FQuat4f E[Slots];FVector3f H;bool Feet[2];C->Sample(B.Frame,E,H,Feet);if(First){for(int32 i=0;i<Slots;i++)D[i]=E[i];Hip=H;Contact[0]=Feet[0];Contact[1]=Feet[1];First=false;continue;}
   for(int32 i=0;i<Slots;i++)D[i]=FQuat4f::Slerp(D[i],E[i],B.W);Hip=FMath::Lerp(Hip,H,B.W);if(B.W>.5f){Contact[0]=Feet[0];Contact[1]=Feet[1];}
  }
  for(const auto& B:Want.Arms)if(const auto C=ClipOf(B.Clip);C&&B.W>0){
   FQuat4f E[Slots];FVector3f H;bool Feet[2];C->Sample(B.Frame,E,H,Feet);const FQuat4f Level=D[SPelvis]*E[SPelvis].Inverse(),Flat=FQuat4f(FVector3f::UpVector,FMath::DegreesToRadians(Level.Rotator().Yaw)); // the arms belong to the way these hips face
   for(int32 i=SSpine;i<SThighL;i++)D[i]=FQuat4f::Slerp(D[i],Flat*E[i],B.W*(i==SSpine?.25f:i==SSpine1?.55f:i==SSpine2?.85f:i==SNeck||i==SHead?.35f:1.f));
  }
  Bend(D,Want.Spine);
  // The breath lifts the chest and the shoulders.
  D[SSpine2]=Turn(1.3f*Want.Breath,0)*D[SSpine2];D[SClavicleL]=Turn(0,0,2.4f*Want.Breath+Want.Shrug)*D[SClavicleL];D[SClavicleR]=Turn(0,0,-2.4f*Want.Breath-Want.Shrug)*D[SClavicleR];
  if(Want.Gazing){
   const auto Way=[](const FQuat4f& Q){return FVector(Q.GetForwardVector()).Rotation();};const FRotator To=Want.Gaze.Rotation();
   // With a receiver at the ear the head hardly turns on the shoulders: the chest turns with it, and ear, hand and elbow stay together.
   const float Off=FRotator::NormalizeAxis(To.Yaw-Way(D[SSpine2]).Yaw),Along_=FMath::Lerp(FMath::Clamp(Off*Want.Chest,-55.f,55.f),FMath::Clamp(Off*.85f,-62.f,62.f),Want.Call);Bend(D,Turn(FMath::Clamp(float(To.Pitch),-40.f,30.f)*.22f*Want.Chest,Along_));
   const FRotator Body=Way(D[SSpine2]);const float Most=FMath::Lerp(68.f,16.f,Want.Call),Side=FMath::Clamp(float(FRotator::NormalizeAxis(To.Yaw-Body.Yaw)),-Most,Most),High=FMath::Clamp(float(To.Pitch),-48.f,42.f);
   const FQuat4f Aim=Turn(High-2,float(Body.Yaw)+Side,Side*.07f),Half=FQuat4f::Slerp(Turn(float(Body.Pitch)*.5f,float(Body.Yaw)),Aim,.45f);
   D[SNeck]=FQuat4f::Slerp(D[SNeck],Half,.6f*Want.Head);D[SHead]=FQuat4f::Slerp(D[SHead],Aim,.86f*Want.Head);
  }
  if(Want.Crane!=0){D[SNeck]=Turn(-Want.Crane,0)*D[SNeck];D[SHead]=Turn(Want.Crane*1.3f,0)*D[SHead];} // the head comes forward and a little down, the face stays level
  if(Want.Tilt!=0)D[SHead]=D[SHead]*Turn(0,0,Want.Tilt);
  D[SHead]=Turn(Want.Nod-Want.Bow,0)*D[SHead];D[SNeck]=Turn(Want.Nod*.4f,0)*D[SNeck];
  Set_=FVector::ZeroVector;if(Want.Seat>0)Want.Drop*=1-Want.Seat;FBones C;Build(C,R,D,Hip);
  // Whoever sits has the joints of the hips over the seat, at its height; whoever kneels or lies touches the floor with what is lowest.
  if(Want.Seat>0||(Want.Rest!=0&&!Want.Moving))Sunk=0;
  if(Want.Seat>0){const FVector Is=R.Face.UnrotateVector((C[R.Bone[SThighL]].GetLocation()+C[R.Bone[SThighR]].GetLocation())*.5);Set_=R.Face.RotateVector(FVector(-Is.X,-Is.Y,Want.Hips-Is.Z))*Want.Seat;Build(C,R,D,Hip);}
  else if(Want.Rest!=0&&!Want.Moving){const double Low=Lowest(C,R,Want.Legs)+(Want.Keeps?Want.Drop:0);if(Want.Rest>0||Low<0){Set_=FVector(0,0,-Low*FMath::Abs(Want.Rest));Build(C,R,D,Hip);}}
  // The take has its own legs: where they were longer than these, the soles would hang over the floor. The hips come down as far as the leg that carries needs to reach it.
  else{float Need=0;if(Want.Plant)for(int32 s=0;s<2;s++){if(Want.Moving&&!Contact[s])continue;const FVector H=C[R.Bone[s?SThighR:SThighL]].GetLocation(),K=C[R.Bone[s?SCalfR:SCalfL]].GetLocation();FVector F=C[R.Bone[s?SFootR:SFootL]].GetLocation();const double Long=(FVector::Dist(H,K)+FVector::Dist(K,F))*.972;
    if(!Fresh&&!Want.Snap&&!Want.Moving)F=R.Face.RotateVector(Want.Stage.InverseTransformPosition(Out[s]));Need=FMath::Max(Need,float(H.Z-(Want.Moving?FMath::Max(double(R.Ankle),F.Z):double(R.Ankle))-Want.Floor[s]-FMath::Sqrt(FMath::Max(100.,Long*Long-FVector::DistSquared2D(H,F)))));}
   Need=FMath::Clamp(Need,0.f,Want.Moving?7.f:14.f);Sunk+=(Need-Sunk)*(Want.Snap||Fresh?1.f:1-FMath::Exp(-(Want.Moving?(Need>Sunk?7.f:2.5f):Need>Sunk?14.f:6.f)*Want.Step)); /* who walks is lower as a whole and does not bob with every step */ if(Sunk>.05f){Set_=FVector(0,0,-Sunk);Build(C,R,D,Hip);}}
  // The shoulder goes along before the arm is straight: forward for something far, up for something high.
  // It has weight of its own: it follows the hand softly and does not start anew with every new place the hand goes to.
  {bool Any=false;for(int32 s=0;s<2;s++){const auto& H=Want.Hand[s];float Ahead_=0,Up=0;
   if(H.To&&H.W>0&&H.ToSpace==1)Ahead_=14*Want.Call*H.Ease; // the shoulder comes forward under a receiver
   else if(H.To&&H.W>0&&H.ToSpace==0){const FVector Way=R.Face.UnrotateVector(R.Face.RotateVector(H.B)-C[R.Bone[s?SArmR:SArmL]].GetLocation());const double Front=FMath::Clamp(Way.X/20,0.,1.);
    Ahead_=float(FMath::Max(FMath::Clamp((Way.Size()/ArmOf(C,R,s)-.66)*42,0.,11.)*H.W,17.*FMath::Clamp(double(H.Ease),0.,1.))*Front);Up=float(FMath::Clamp(Way.Z*.16,0.,8.)*H.W);}
   const float K_=Want.Snap||!Raised?1.f:1-FMath::Exp(-9*Want.Step);Shoulder[s][0]+=(Ahead_-Shoulder[s][0])*K_;Shoulder[s][1]+=(Up-Shoulder[s][1])*K_;
   if(Shoulder[s][0]+Shoulder[s][1]<.2f)continue;const int32 K=s?SClavicleR:SClavicleL;D[K]=Turn(0,s?-Shoulder[s][0]:Shoulder[s][0],s?-Shoulder[s][1]:Shoulder[s][1])*D[K];Any=true;}Raised=true;if(Any)Build(C,R,D,Hip);}
  // Something just out of reach: the back goes along instead of the arm coming off. Twice, because the shoulder comes down as well as ahead.
  for(int32 Pass=0;Pass<2;Pass++){FVector Lean=FVector::ZeroVector;for(int32 s=0;s<2;s++)if(const auto& H=Want.Hand[s];H.To&&H.W>0&&H.ToSpace==0){
    const FVector Top=C[R.Bone[s?SArmR:SArmL]].GetLocation(),To=R.Face.RotateVector(H.B);const double Long=ArmOf(C,R,s)*.94,Far=FVector::Dist(Top,To);if(Far>Long)Lean+=R.Face.UnrotateVector((To-Top).GetSafeNormal())*(Far-Long)*H.W;}
   Lean.Z=0;if(const double Much=Lean.Size();Much>.3){const FVector Axis=FVector::CrossProduct(FVector::UpVector,Lean/Much);const double A=FMath::Min(Much/48.,Pass?.22:.48);Bend(D,FQuat4f(FQuat(Axis,A)));D[SHead]=FQuat4f(FQuat(Axis,-.6*A))*D[SHead];Build(C,R,D,Hip);}}
  // A long gun is aimed with the left shoulder ahead and the butt in the right one, as in play (Mocap.cpp, Carried): square behind it the front arm is a hand too short.
  GunTurn_=FQuat(D[SSpine2]);GunOff_=FVector::ZeroVector;
  if(Want.Blade>.05f){const float Up=Want.Blade/34;const FQuat4f Face_=D[SHead],Neck_=D[SNeck];Bend(D,Turn(0,Want.Blade));D[SNeck]=FQuat4f::Slerp(Neck_,D[SNeck],.5f);D[SHead]=Face_;const FQuat Torso(D[SSpine2]);D[SClavicleR]=FQuat4f(FQuat(Torso.GetAxisX(),.3*Up))*D[SClavicleR];Build(C,R,D,Hip);
   const FVector Pocket=R.Face.UnrotateVector(C[R.Bone[SArmR]].GetLocation()-C[R.Bone[SSpine2]].GetLocation())+Torso.RotateVector(FVector(8,-9,5));GunOff_=(Pocket-GunTurn_.RotateVector(Want.Butt)).GetClampedToMaxSize(OldArms()?14:7)*Up;
   if(!OldArms()){const FVector Base=C[R.Bone[SSpine2]].GetLocation(),Along=R.Face.RotateVector(GunTurn_.GetAxisX()),Eye=Night::Rules::EyeOf(C,R);FVector Off=Base+R.Face.RotateVector(GunTurn_.RotateVector(Want.Sight)+GunOff_)-Eye;Off-=Along*(Off|Along);const FVector Goal=Eye+Off.GetClampedToMaxSize(14)*(Up*1.00f);for(int32 i=0;i<3;i++)Night::Rules::Nestle(C,R,Goal,Along);}} // the cheek comes to the stock, and the shoulders with it
  // Before the arms of play (-OldArms): both hands get to the gun: first each shoulder comes along, as in play (JointRules, Arm), and what is still missing the gun comes nearer. Never an arm that ends before its grip.
  if(OldArms()&&Want.Gun>=0){const auto OnIt=[&](int32 s){const auto& H=Want.Hand[s];return H.To&&H.ToSpace==2&&Want.Grip[s]>.01f?H.W*Want.Grip[s]:0.f;};const auto Goal_=[&](int32 s){return C[R.Bone[SSpine2]].GetLocation()+R.Face.RotateVector(GunTurn_.RotateVector(Want.Hand[s].B)+GunOff_);};const auto Top_=[&](int32 s){return C[R.Bone[s?SArmR:SArmL]].GetLocation();};
   for(int32 s=0;s<2;s++)if(const float W=OnIt(s);W>0){const int32 Cl=R.Bone[s?SClavicleR:SClavicleL];const FVector Root=C[Cl].GetLocation(),To=Goal_(s);const double Far=FVector::Dist(Top_(s),To)/ArmOf(C,R,s);if(Far<.84)continue;
    const FVector Axis=FVector::CrossProduct((Top_(s)-Root).GetSafeNormal(),(To-Root).GetSafeNormal());if(Axis.SizeSquared()<1e-4)continue;const FBones Old=C;C[Cl].SetRotation(FQuat(Axis.GetSafeNormal(),FMath::Min((Far-.84)*1.9,.30)*W)*C[Cl].GetRotation());Night::Rules::Follow(C,Old,R,Cl);}
   for(int32 Pass=0;Pass<3;Pass++){FVector Nearer=FVector::ZeroVector;for(int32 s=0;s<2;s++)if(const float W=OnIt(s);W>0){const FVector Way=Top_(s)-Goal_(s);const double Much=Way.Size()-.93*ArmOf(C,R,s);if(Much>0)Nearer+=Way.GetSafeNormal()*Much*W;}if(Nearer.IsNearlyZero(.05))break;GunOff_+=R.Face.UnrotateVector(Nearer.GetClampedToMaxSize(14));}}
  // The fall ends with the body: an arm that still stands in the air then sinks to the floor beside it, upper arm first.
  if(Want.Limp>0)for(int32 s=0;s<2;s++){const FVector Mid=C[R.Bone[SSpine2]].GetLocation();const auto& Grasp=Want.Hand[s];const double W=Want.Limp*(1-(Grasp.From?1-Grasp.W:0)-(Grasp.To?Grasp.W:0))*(1-FMath::SmoothStep(32.,62.,Mid.Z)); /* W alone is how far the last change has come: 1 for a hand that was let go as well */if(W<.01)continue;const int32 Bones_[3]={R.Bone[s?SArmR:SArmL],R.Bone[s?SForearmR:SForearmL],R.Bone[s?SHandR:SHandL]};
   FVector Outward=C[Bones_[0]].GetLocation()-Mid;Outward.Z=0;if(!Outward.Normalize())continue;
   for(int32 k=0;k<2;k++){const FVector From=C[Bones_[k]].GetLocation(),To=C[Bones_[k+1]].GetLocation();const double Long=FVector::Dist(From,To),Rests=k?4:5.5;if(To.Z<Rests+.5||Long<1)continue;FVector Flat(To.X-From.X,To.Y-From.Y,0);const double In=Flat|Outward;if(In<Long*.25)Flat+=Outward*(Long*.25-In);Flat.Normalize();
    const double Fall_=FMath::Clamp(Rests-From.Z,-Long*.97,Long*.5);const FVector Way=Flat*FMath::Sqrt(Long*Long-Fall_*Fall_)+FVector(0,0,Fall_);const FBones Old=C;C[Bones_[k]].SetRotation(FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals((To-From)/Long,Way/Long),W)*C[Bones_[k]].GetRotation());Night::Rules::Follow(C,Old,R,Bones_[k]);}
   static const bool Says=FParse::Param(FCommandLine::Get(),TEXT("HoldTest"));if(static float Said[2]={};Says&&Want.Limp>.99f&&(Said[s]+=Want.Step)>1){Said[s]=0;UE_LOG(LogTemp,Display,TEXT("LAIN %s %s elbow %.0f, hand %.0f above the floor, sunk %.2f"),*R.Name,s?TEXT("right"):TEXT("left"),C[Bones_[1]].GetLocation().Z,C[Bones_[2]].GetLocation().Z,W);}}
  // The arms on a gun are solved as in play. What is still missing then, the gun comes nearer, by six centimetres at the most: the butt stays in the shoulder.
  if(Want.Gun<0||Want.Snap||Fresh)GunArms_=Night::FArmState();
  {const FBones Before=C;const Night::FArmState Was_=GunArms_;FVector Near_=FVector::ZeroVector;const FVector Shoulder_=GunOff_;for(int32 Pass=0;;Pass++){for(int32 s=0;s<2;s++)Hand(C,R,D,s);if(Want.Gun<0||Pass==3||OldArms())break;
    FVector Missing=FVector::ZeroVector;for(int32 s=0;s<2;s++)if(const auto& H=Want.Hand[s];H.To&&H.ToSpace==2&&Want.Grip[s]>.01f)Missing+=(R.Face.UnrotateVector(C[R.Bone[s?SHandR:SHandL]].GetLocation()-C[R.Bone[SSpine2]].GetLocation())-GunTurn_.RotateVector(H.B)-GunOff_)*FMath::SmoothStep(.9f,1.f,H.W*Want.Grip[s]);
    if(Missing.Size()<.35)break;const FVector More=(Near_+Missing*1.1).GetClampedToMaxSize(6);if(More.Equals(Near_,.1))break;Near_=More;GunOff_=Shoulder_+Near_;C=Before;GunArms_=Was_;}}
  // -HoldTest: says so when a hand that belongs on a gun does not get there.
  static const bool Tells=FParse::Param(FCommandLine::Get(),TEXT("HoldTest"));if(Tells&&Want.Gun>=0)for(int32 s=0;s<2;s++){const auto& H=Want.Hand[s];if(!H.To||H.ToSpace!=2||H.W<.99f||Want.Grip[s]<.99f)continue;
   const double Off=FVector::Dist(C[R.Bone[s?SHandR:SHandL]].GetLocation(),C[R.Bone[SSpine2]].GetLocation()+R.Face.RotateVector(GunTurn_.RotateVector(H.B)+GunOff_));if(Off>1)UE_LOG(LogTemp,Display,TEXT("GUN %s %s hand %.1f cm short, gun %d, chest turned %.0f"),*R.Name,s?TEXT("right"):TEXT("left"),Off,Want.Gun,Want.Blade);
   if(!s)if(static float Said=0;(Said+=Want.Step)>.5f){Said=0;UE_LOG(LogTemp,Display,TEXT("GUNAT %s gun %d turned %.0f, moved %s, left shoulder %s, its hand %s"),*R.Name,Want.Gun,Want.Blade,*GunOff_.ToCompactString(),*R.Face.UnrotateVector(C[R.Bone[SArmL]].GetLocation()-C[R.Bone[SSpine2]].GetLocation()).ToCompactString(),*(GunTurn_.RotateVector(H.B)+GunOff_).ToCompactString());}}
  // On a gun every finger lies where it was solved for this hand and this gun; coming and going they change over softly.
  if(Want.Gun>=0)for(int32 s=0;s<2;s++)if(const auto G=Want.Grip[s]>.01f?Night::GripOf(Want.Gun,s,R):nullptr){static constexpr float Shut[5]={1,1,1,1,1};const FBones Was_=C;if(!s&&Want.Round>0)Night::Rules::Fingers(C,R,s,Night::FrontGrip(Want.Gun,R,Want.Round),Shut,0);else Night::Rules::Fingers(C,R,s,*G,Shut,0);
   if(Want.Grip[s]<.999f)for(int32 q=0;q<5;q++)for(int32 j=0;j<3;j++){const int32 b=R.Finger[s][q][j];if(b<0)break;C[b]=FTransform(FQuat::Slerp(Was_[b].GetRotation(),C[b].GetRotation(),Want.Grip[s]).GetNormalized(),C[R.Parent[b]].TransformPosition(R.Local[b].GetLocation()));}}
  Feet(C,R,Contact);
  const FBoneContainer& Bones=Pose.Pose.GetBoneContainer();
  for(FCompactPoseBoneIndex i:Pose.Pose.ForEachBoneIndex()){const int32 M=Bones.MakeMeshPoseIndex(i).GetInt(),P=R.Parent[M];FTransform T=P<0?C[M]:C[M].GetRelativeTransform(C[P]);if(Want.Headless&&R.Slot[M]==SHead)T.SetScale3D(FVector(.001));T.NormalizeRotation();Pose.Pose[i]=T;}
  return true;
 }
 // The lowest place of a body, skin and trousers included, from the joints.
 static double Lowest(const FBones& C,const FRig& R,bool Legs=false){
  static constexpr struct {int32 Slot;double Thick;} All[]={{SPelvis,11},{SThighL,9.5},{SThighR,9.5},{SCalfL,5.5},{SCalfR,5.5},{SFootL,5},{SFootR,5},{SSpine1,11},{SSpine2,12},{SArmL,6},{SArmR,6},{SForearmL,4.5},{SForearmR,4.5},{SHandL,3},{SHandR,3},{SHead,5}};
  double Z=1e9;for(int32 i=Legs?3:0,n=Legs?7:int32(UE_ARRAY_COUNT(All));i<n;i++)Z=FMath::Min(Z,C[R.Bone[All[i].Slot]].GetLocation().Z-All[i].Thick);return Z;
 }
 static double ArmOf(const FBones& C,const FRig& R,int32 s){return FVector::Dist(C[R.Bone[s?SArmR:SArmL]].GetLocation(),C[R.Bone[s?SForearmR:SForearmL]].GetLocation())+FVector::Dist(C[R.Bone[s?SForearmR:SForearmL]].GetLocation(),C[R.Bone[s?SHandR:SHandL]].GetLocation());}
 void Follow(FBones& C,const FBones& Old,const FRig& R,int32 From,std::initializer_list<int32> Done) const{
  TArray<bool,TInlineAllocator<160>> Mine;Mine.Init(false,R.Parent.Num());Mine[From]=true;
  for(int32 i=From+1;i<R.Parent.Num();i++){const int32 P=R.Parent[i];if(P<0||!Mine[P])continue;Mine[i]=true;bool Set=false;for(int32 d:Done)Set|=d==i;if(!Set)C[i]=Old[i].GetRelativeTransform(Old[P])*C[P];}
 }
 Night::FArmState GunArms_;
 // The arms on a gun: those of play, or the way it was before, with -OldArms. To go back for good: OldFirst=true (then -NewArms shows the others).
 static bool OldArms(){static constexpr bool OldFirst=false;static const bool Is=OldFirst?!FParse::Param(FCommandLine::Get(),TEXT("NewArms")):FParse::Param(FCommandLine::Get(),TEXT("OldArms"));return Is;}
 void Hand(FBones& C,const FRig& R,const FQuat4f* D,int32 s){
  const auto& H=Want.Hand[s];if(!H.From&&!H.To)return;const FBones Old=C;const FQuat Back=R.Face.Inverse();
  const int32 T=R.Bone[s?SArmR:SArmL],K=R.Bone[s?SForearmR:SForearmL],B=R.Bone[s?SHandR:SHandL];const FVector Top=C[T].GetLocation(),Elbow=C[K].GetLocation(),Wrist=C[B].GetLocation();const FQuat Mine(D[s?SHandR:SHandL]);
  const auto Place=[&](bool On,uint8 Space,const FVector& P,const FQuat& Q,FVector& At,FQuat& To){
   if(!On){At=Wrist;To=Mine;return;}if(!Space){At=R.Face.RotateVector(P);To=Q;return;}
   const int32 S=Space==1?SHead:SSpine2;const FQuat Own=Space==1?FQuat(D[S]):GunTurn_;At=C[R.Bone[S]].GetLocation()+R.Face.RotateVector(Own.RotateVector(P)+(Space==1?FVector::ZeroVector:GunOff_));To=Own*Q;};
  FVector A,Z;FQuat QA,QZ;Place(H.From,H.FromSpace,H.A,H.QA,A,QA);Place(H.To,H.ToSpace,H.B,H.QB,Z,QZ);const double W=H.W,Far=FVector::Dist(A,Z);
  FVector Aim=FMath::Lerp(A,Z,W)+R.Face.RotateVector(Side_(s,H.Bow))*FMath::Min(Far*.16,9.)*4*W*(1-W); // hands travel in an arc
  const FQuat Hold=FQuat::Slerp(QA,QZ,W);const double Set=FMath::Lerp(H.From?1.:0.,H.To?1.:0.,W);
  const FVector Wish=Aim;const double L1=FVector::Dist(Top,Elbow),L2=FVector::Dist(Elbow,Wrist);FVector Way=Aim-Top;const double Long=Way.Size(),Soft=(L1+L2)*.93,Rest=(L1+L2)*.995-Soft;Way.Normalize();const double Span=FMath::Max(14.,Long>Soft?Soft+Rest*(1-FMath::Exp((Soft-Long)/Rest)):Long);Aim=Top+Way*Span;
  const FVector Arm=(Wrist-Top).GetSafeNormal();FVector Side=(Elbow-Top)-Arm*((Elbow-Top)|Arm);Side=Side.GetSafeNormal()*(1.2-Set)+R.Face.RotateVector(FQuat(D[SSpine2]).RotateVector(Side_(s,H.Elbow)))*Set;Side-=Way*(Side|Way);if(!Side.Normalize(1e-4))Side=FVector(0,0,-1);
  // Who holds something that says how the hand lies swings the elbow until the wrist is straight, as far as the arm can comfortably go.
  if(H.Ease>.01f&&W>.01){const double In=FMath::Clamp((L1*L1-L2*L2+Span*Span)/(2*Span),-L1,L1),Off=FMath::Sqrt(FMath::Max(0.,L1*L1-In*In));const FVector Points=R.Face.RotateVector(Hold.RotateVector(FVector(0,s?1:-1,0)));double Sum=0,All=0;
   for(int32 i=-12;i<=12;i++){const double Swing=i*.13;const FVector J=Top+Way*In+FQuat(Way,Swing).RotateVector(Side)*Off;const double Bend=FMath::Acos(FMath::Clamp((Aim-J).GetSafeNormal()|Points,-1.,1.))/.38,Up=FMath::Max(0.,J.Z-Top.Z+5)/7,Cost=Bend*Bend+FMath::Square(Swing/.9)+Up*Up,Say=FMath::Exp(-1.6*Cost);Sum+=Say*Swing;All+=Say;}
   if(All>1e-12)Side=FQuat(Way,Sum/All*H.Ease*Set).RotateVector(Side);}
  const double Along=FMath::Clamp((L1*L1-L2*L2+Span*Span)/(2*Span),-L1,L1);const FVector Joint=Top+Way*Along+Side*FMath::Sqrt(FMath::Max(0.,L1*L1-Along*Along));
  C[T].SetRotation(FQuat::FindBetweenNormals((Elbow-Top).GetSafeNormal(),(Joint-Top).GetSafeNormal())*C[T].GetRotation());
  C[K].SetRotation(FQuat::FindBetweenNormals((Wrist-Elbow).GetSafeNormal(),(Aim-Joint).GetSafeNormal())*C[K].GetRotation());C[K].SetLocation(Joint);
  const FQuat Free=C[K].GetRotation()*Old[K].GetRotation().Inverse()*Old[B].GetRotation(),Full=(R.Face*Hold*R.Align[s?SHandR:SHandL]*Back*R.Rest[B].GetRotation()).GetNormalized();C[B].SetLocation(Aim);C[B].SetRotation(FQuat::Slerp(Free,Full,Set));
  const FVector Axis=(Aim-Joint).GetSafeNormal();const FQuat Twist=C[B].GetRotation()*Free.Inverse();C[K].SetRotation(FQuat(Axis,.5*FMath::UnwindRadians(Twist.GetTwistAngle(Axis)))*C[K].GetRotation()); // half of a turned wrist is the forearm turning
  Follow(C,Old,R,T,{K,B});
  // On a gun the arm is the one of play: elbow and forearm stay out of the trunk, the shoulder goes along and the wrist stays comfortable. Coming and going the two change over.
  const float On=Want.Gun<0||OldArms()?0.f:Want.Grip[s];if(On<.01f){GunArms_.Set[s]=false;return;}
  const FBones Plain=C;C=Old;const FQuat Gun_=R.Face*GunTurn_;const bool Long_=Want.Gun==3||Want.Gun==5;const FVector Pole=Long_?(s?FVector(-.45,FMath::Lerp(-.1,.15,double(Want.Round)),-1):FVector(0,-.35,-1)):FVector(-.1,s?.75:-.75,-1);
  Night::Rules::Arm(C,R,s,Wish,(R.Face*Hold*R.Align[s?SHandR:SHandL]*R.Grasp[s].Inverse()).GetNormalized(),Gun_.RotateVector(Pole),Set,GunArms_,Want.Step);
  if(On<.999f){const FBones Full_=C;C=Old;for(const int32 b:{R.Bone[s?SClavicleR:SClavicleL],T,K,B}){const FBones Mid_=C;const int32 P=R.Parent[b];C[b]=FTransform(FQuat::Slerp(Plain[b].GetRotation(),Full_[b].GetRotation(),On).GetNormalized(),C[P].TransformPosition(R.Local[b].GetLocation()));Night::Rules::Follow(C,Mid_,R,b);}}
 }
 // Feet stay where they are put. Someone who stands and is moved or turned takes a step when a foot is too far from where
 // it belongs, one at a time; someone who walks keeps the foot that carries him where it landed.
 void Feet(FBones& C,const FRig& R,const bool* Contact){
  const FQuat Back=R.Face.Inverse();const float Yaw=float(Want.Stage.Rotator().Yaw);const auto Away=[&](const FVector& P){return Want.Stage.TransformPosition(Back.RotateVector(P));};const auto Home=[&](const FVector& P){return R.Face.RotateVector(Want.Stage.InverseTransformPosition(P));};
  const FVector Ahead=R.Face.RotateVector(FVector::ForwardVector);const double Middle=C[R.Bone[SPelvis]].GetLocation()|Ahead;FVector Goal[2];float Error[2]={0,0};
  // In a train that runs or a helicopter that flies the feet go along with the floor they stand on.
  if(Want.Rides&&Riding&&!Fresh){const FTransform Way=Rode.Inverse()*Want.Ride;const float Turned=float(Way.Rotator().Yaw);for(int32 s=0;s<2;s++){for(FVector* P:{&Held[s],&Out[s],&Origin[s]})*P=Way.TransformPosition(*P);HeldYaw[s]+=Turned;OriginYaw[s]+=Turned;}}Riding=Want.Rides;Rode=Want.Ride;
  for(int32 s=0;s<2;s++){const FVector Foot=C[R.Bone[s?SFootR:SFootL]].GetLocation();Goal[s]=Foot+Ahead*(((Foot|Ahead)-Middle)*(Want.Stretch-1))+FVector(0,0,Want.Drop+(Want.Seat>0?0.f:Sunk));
   if(Want.Seat>0){ // on a seat the feet stand on the floor before it, no nearer than its edge and no farther than the leg reaches, or on the ring of a stool
    Goal[s].Z-=Set_.Z;const double Is=Goal[s]|Ahead,Far=FMath::Sqrt(FMath::Max(100.,FMath::Square(.94*(R.Thigh+R.Calf))-FMath::Square(double(Want.Hips)-R.Ankle-Want.Rail))),To_=Want.Rail>0?Want.Ring:FMath::Clamp(Is,FMath::Min(double(Want.Edge)+5,Far),Far);Goal[s]+=Ahead*(To_-Is)*Want.Seat;}}
  if(Fresh||Want.Snap||!Want.Plant){
   for(int32 s=0;s<2;s++){Held[s]=Out[s]=Away(Goal[s]);HeldYaw[s]=Yaw;Stride[s]=1;Drift[s]=FVector::ZeroVector;Down[s]=false;}Fresh=false;Was=Want.Moving;if(!Want.Plant)return;
  }
  if(Was!=Want.Moving){for(int32 s=0;s<2;s++){Held[s]=Out[s];HeldYaw[s]=Yaw;Stride[s]=1;Down[s]=false;const FVector Off=Out[s]-Away(Goal[s]);Drift[s]=FVector(Off.X,Off.Y,0);}Was=Want.Moving;}
  if(!Want.Moving){
   for(int32 s=0;s<2;s++)Error[s]=FVector::Dist2D(Held[s],Away(Goal[s]))+FMath::Abs(FRotator::NormalizeAxis(Yaw-HeldYaw[s]))*.32f;
   const int32 s=Error[0]>Error[1]?0:1;if(Stride[0]>=1&&Stride[1]>=1&&Error[s]>7.5f){Stride[s]=0;Origin[s]=Held[s];OriginYaw[s]=HeldYaw[s];}
  }
  for(int32 s=0;s<2;s++){
   const FVector To=Away(Goal[s]);FVector Put=To;float Toe=Yaw;double Lift=0;
   if(Want.Moving){
    if(Contact[s]){if(!Down[s]){Down[s]=true;Held[s]=To+Drift[s];HeldYaw[s]=Yaw;}FVector Off=Held[s]-To;Off.Z=0;if(Off.SizeSquared()>FMath::Square(14.)){Off=Off.GetClampedToMaxSize(14);Held[s]=To+Off;}Drift[s]=Off;Toe=HeldYaw[s]+FMath::Clamp(FRotator::NormalizeAxis(Yaw-HeldYaw[s])*.3f,-12.f,12.f);}
    else{Down[s]=false;Drift[s]*=FMath::Exp(-12*Want.Step);HeldYaw[s]=Yaw-FRotator::NormalizeAxis(Yaw-HeldYaw[s])*FMath::Exp(-14*Want.Step);Toe=HeldYaw[s];}
    Put=To+Drift[s];
   }else if(Stride[s]<1){
    Stride[s]=FMath::Min(1.f,Stride[s]+Want.Step/(Error[s]>26?.24f:.32f));const float K=FMath::SmoothStep(0.f,1.f,Stride[s]);Put=FMath::Lerp(Origin[s],To+Want.Flow*(1-Stride[s])*.3,double(K));Toe=OriginYaw[s]+FRotator::NormalizeAxis(Yaw-OriginYaw[s])*K;Lift=FMath::Sin(Stride[s]*UE_PI)*FMath::Clamp(2.5+FVector::Dist2D(Origin[s],To)*.12,2.5,9.);Held[s]=Put;HeldYaw[s]=Toe;
   }else{Put=FVector(Held[s].X,Held[s].Y,To.Z);Toe=HeldYaw[s];}
   Out[s]=Put;FVector Aim=Home(Put);Aim.Z+=Want.Floor[s];const double Floor=R.Ankle+Want.Floor[s]+Want.Rail*Want.Seat;if(Aim.Z<Floor)Aim.Z=Floor;else if(!Want.Moving)Aim.Z=Floor+(Aim.Z-Floor)*(Want.Seat>.5f?0.:.1);else if(Contact[s]&&Aim.Z>Floor+3)Aim.Z=FMath::Lerp(Aim.Z,Floor+1,.6);Aim.Z+=Lift;Leg(C,R,s,Aim,FRotator::NormalizeAxis(Toe-Yaw));
  }
 }
 void Leg(FBones& C,const FRig& R,int32 s,FVector Aim,float Toe) const{
  const int32 T=R.Bone[s?SThighR:SThighL],K=R.Bone[s?SCalfR:SCalfL],F=R.Bone[s?SFootR:SFootL];const FBones Old=C;const FVector Hip=C[T].GetLocation(),Knee=C[K].GetLocation(),Foot=C[F].GetLocation();
  const double A=FVector::Dist(Hip,Knee),B=FVector::Dist(Knee,Foot);FVector Way=Aim-Hip;const double Long=Way.Size(),Soft=(A+B)*.965,Rest=(A+B)*.995-Soft;const double Span=FMath::Max(10.,Long>Soft?Soft+Rest*(1-FMath::Exp((Soft-Long)/Rest)):Long);Way.Normalize();Aim=Hip+Way*Span;
  const FVector Line=(Foot-Hip).GetSafeNormal();FVector Out_=Knee-Hip;Out_=Out_-Line*(Out_|Line)+R.Face.RotateVector(FRotator(0,Toe*.6,0).Vector())*7;Out_-=Way*(Out_|Way);if(!Out_.Normalize(1e-4))Out_=R.Face.RotateVector(FVector::ForwardVector);
  const double Along=FMath::Clamp((A*A-B*B+Span*Span)/(2*Span),-A,A);const FVector Joint=Hip+Way*Along+Out_*FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
  C[T].SetRotation(FQuat::FindBetweenNormals((Knee-Hip).GetSafeNormal(),(Joint-Hip).GetSafeNormal())*C[T].GetRotation());C[K].SetRotation(FQuat::FindBetweenNormals((Foot-Knee).GetSafeNormal(),(Aim-Joint).GetSafeNormal())*C[K].GetRotation());C[K].SetLocation(Joint);
  C[F].SetLocation(Aim);C[F].SetRotation(FQuat(FVector::UpVector,FMath::DegreesToRadians(Toe))*Old[F].GetRotation());Follow(C,Old,R,T,{K,F});
 }
};
FAnimInstanceProxy* UActAnim::CreateAnimInstanceProxy(){return new FActProxy(this);}
