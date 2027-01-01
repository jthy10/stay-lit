#include "Beast.h"
#include "Engine/World.h"
#include "Components/PrimitiveComponent.h"
namespace Night {
// ---- the bones
void BeastPose(const FBeastPose& P,TArray<FTransform,TInlineAllocator<128>>& C,const FRig& R,const FTransform& World){
 if(P.On<=0)return;const int32 N=R.Local.Num();const FQuat Back=R.Face.Inverse(),In=(World.GetRotation()*R.Face).Inverse();
 const auto Way=[&](const FVector& V){return In.RotateVector(V).GetSafeNormal();}; // a direction of the world in the captured frame
 const auto Put=[&](const FVector& V){return World.InverseTransformPosition(V);};
 FQuat D[Slots];const FQuat H=In*P.HipQ,Ch=In*P.ChestQ;D[SPelvis]=H;D[SSpine]=FQuat::Slerp(H,Ch,.3);D[SSpine1]=FQuat::Slerp(H,Ch,.65);D[SSpine2]=D[SClavicleL]=D[SClavicleR]=Ch;D[SHead]=In*P.Head;D[SNeck]=FQuat::Slerp(Ch,D[SHead],.5);
 const auto Turned=[&](int32 i,int32 S){return (R.Face*D[S]*R.Align[S]*Back*R.Rest[i].GetRotation()).GetNormalized();};
 const auto Long=[&](int32 A,int32 B){return FVector::Dist(R.Rest[R.Bone[A]].GetLocation(),R.Rest[R.Bone[B]].GetLocation());};
 TArray<FTransform,TInlineAllocator<128>> B;B.SetNumUninitialized(N);FVector Shift=FVector::ZeroVector;FQuat ToeQ[2];for(int32 s=0;s<2;s++)ToeQ[s]=FRotationMatrix::MakeFromXZ(Way(P.Toe[s]),Way(P.Up[FootL+s])).ToQuat();
 const auto Limb=[&](int32 s,bool Foot,const FVector& Root){
  const int32 T=Foot?(s?SThighR:SThighL):s?SArmR:SArmL,k=(Foot?FootL:HandL)+s;const double L1=Long(T,T+1),L2=Long(T+1,T+2);
  FVector To=Put(P.Tip[k])-Root;const double Span=FMath::Clamp(To.Size(),FMath::Abs(L1-L2)+3,(L1+L2)*.995);if(!To.Normalize())To=FVector(0,0,-1);
  FVector Pole=R.Face.RotateVector(Way(P.Pole[k]));Pole-=To*(Pole|To);if(!Pole.Normalize(1e-3)){Pole=FVector(0,0,1)-To*To.Z;Pole.Normalize();}
  const double A=FMath::Clamp((L1*L1-L2*L2+Span*Span)/(2*Span),-L1,L1);const FVector J=To*A+Pole*FMath::Sqrt(FMath::Max(0.,L1*L1-A*A)),U=Back.RotateVector(J.GetSafeNormal()),F=Back.RotateVector((To*Span-J).GetSafeNormal()),Bulge=Back.RotateVector(Pole);
  FVector Xu=F-U*(F|U),Xf=U-F*(U|F);if(!Xu.Normalize(1e-2)){Xu=-Bulge-U*(-Bulge|U);Xu.Normalize();}if(!Xf.Normalize(1e-2)){Xf=Bulge-F*(Bulge|F);Xf.Normalize();}
  if(Foot){D[T]=FRotationMatrix::MakeFromZX(-U,-Xu).ToQuat();D[T+1]=FRotationMatrix::MakeFromZX(-F,Xf).ToQuat();D[T+2]=FRotationMatrix::MakeFromXZ(Way(P.Along[k]),Way(P.Up[k])).ToQuat();return;}
  const double g=s?1:-1;const FQuat Low=FRotationMatrix::MakeFromYX(F*g,-Xf).ToQuat(),Hand=FRotationMatrix::MakeFromYZ(Way(P.Along[k])*g,Way(P.Up[k])).ToQuat();
  // A turned hand is the forearm turning, and a little of the upper arm.
  FVector Zh=Hand.GetAxisZ();Zh-=F*(Zh|F);double Turn=0;if(Zh.Normalize(1e-2))Turn=FMath::Atan2(FVector::CrossProduct(Low.GetAxisZ(),Zh)|F,Low.GetAxisZ()|Zh);Turn=FMath::Clamp(Turn,-2.4,2.4);
  D[T]=FQuat(U,Turn*.18)*FRotationMatrix::MakeFromYX(U*g,Xu).ToQuat();D[T+1]=FQuat(F,Turn*.55)*Low;D[T+2]=Hand*R.Grasp[s]*R.Align[T+2].Inverse();
 };
 for(int32 Pass=0;Pass<2;Pass++){ // first only the trunk, to find where the pelvis has to be
  for(int32 i=0;i<N;i++){
   const int32 Par=R.Parent[i],S=R.Slot[i];if(Par<0){B[i]=R.Local[i];continue;}
   FVector L=B[Par].TransformPosition(R.Local[i].GetLocation());if(S==SPelvis)L=Shift;
   if(Pass)for(int32 s=0;s<2;s++){if(S==(s?SArmR:SArmL))Limb(s,false,L);if(S==(s?SThighR:SThighL))Limb(s,true,L);
    if(S==(s?SClavicleR:SClavicleL)){ // the shoulder blade goes with the arm: forward when it reaches, up out of the back when it is pushed in
     const int32 T=s?SArmR:SArmL;const FVector Top=L+Turned(i,S).RotateVector(R.Local[R.Bone[T]].GetLocation()),To=Put(P.Tip[HandL+s]);const double Far=FVector::Dist(Top,To)/(Long(T,T+1)+Long(T+1,T+2));
     FVector Axis=FVector::CrossProduct((Top-L).GetSafeNormal(),(To-L).GetSafeNormal());if(Axis.Normalize(1e-2))D[S]=FQuat(Back.RotateVector(Axis),Far>.82?FMath::Min((Far-.82)*2.4,.5):-FMath::Min((.82-Far)*1.7,.58))*Ch;}}
   if(Pass&&S==SNeck){const FVector A=D[SSpine2].GetAxisZ();FVector W=Back.RotateVector(Put(P.Skull)-L).GetSafeNormal();if(FMath::Acos(FMath::Clamp(A|W,-1.,1.))>1.25)W=FQuat(FVector::CrossProduct(A,W).GetSafeNormal(),1.25).RotateVector(A); // further back than any neck goes, but not through the shoulders
    D[SNeck]=FQuat::FindBetweenNormals(D[SNeck].GetAxisZ(),W)*D[SNeck];}
   FQuat Q=S>=0?Turned(i,S):(B[Par].GetRotation()*R.Local[i].GetRotation()).GetNormalized();
   if(Pass&&S<0)for(int32 s=0;s<2;s++)if(Par==R.Bone[s?SFootR:SFootL])Q=(R.Face*ToeQ[s]*Back*R.Rest[i].GetRotation()).GetNormalized(); // toes stay flat under a raised heel
   if(i==R.Jaw)Q=(FQuat(R.Face.RotateVector(D[SHead].GetAxisY()),P.Jaw*.55f)*Q).GetNormalized();
   B[i]=FTransform(Q,L,C[i].GetScale3D());
   if(!Pass&&(S==SArmL||S==SArmR||S==SThighL||S==SThighR))Shift-=L*.25;
  }
  if(!Pass)Shift+=Put((P.Hip+P.Chest)*.5);
 }
 if(P.On>=1){C=MoveTemp(B);return;}
 // Between the two every joint turns from one to the other, so it gets up as a body does and does not fade.
 const TArray<FTransform,TInlineAllocator<128>> Old=C;for(int32 i=0;i<N;i++){const int32 Par=R.Parent[i];if(Par<0)continue;FTransform T;T.Blend(Old[i].GetRelativeTransform(Old[Par]),B[i].GetRelativeTransform(B[Par]),P.On);T.SetScale3D(FVector::OneVector);T=T*C[Par];T.SetScale3D(Old[i].GetScale3D());T.NormalizeRotation();C[i]=T;}
}
// ---- the walk. All lengths are for a body the size of Patient Zero (1.24), times Size.
static constexpr float HandLong=13,HandHigh=7.5f,FootLong=17,FootHigh=12.5f; // from the wrist to the fingertips it stands on, and how high the wrist is then; the same from ankle to ball
static float Turning(float A,float B){return FMath::FindDeltaAngleDegrees(A,B);}
static double Wave(double P,double Top){return FMath::Cos(2*UE_PI*(P-Top));}
void FBeast::Land(int32 i){auto& Q=L[i];Q.Down=true;Q.Solo=false;Q.Hover=0;Q.U=0;Q.S=0;Q.At=Q.To;Q.N=Q.ToN;Q.Way=Q.ToWay;FBeastStep S;S.Limb=i;S.P=Q.At;S.N=Q.N;S.Fast=Speed;S.Floor=Q.Floor;Steps.Add(S);}
// Where a hand or foot will come down: under the shoulder or hip it will have by then, on whatever is there. Left: seconds until then. Half: seconds from there until the body is over it.
void FBeast::Aim(int32 i,const FBeastAsk& A,const FVector& G,float Yaw,float Left,float Half){
 auto& Q=L[i];const bool Hand=i<FootL;const double Side=i%2?1:-1,X=Hand?Trunk*.44+Now.HandX*Size-Now.Back*Size:-Trunk*.56+Now.FootX*Size-Now.Back*Size,Y=(Hand?Now.HandY:Now.FootY)*Size*Side,Z=Hand?FrontZ:RearZ;
 const float Then=Yaw+FMath::Clamp(Spin*(Left+Half),-50.f,50.f);const FQuat T(FRotator(0,Then,0));const FVector Root=G+FQuat(FRotator(0,Yaw,0)).RotateVector(FVector(Hand?Trunk*.44-Now.Back*Size:-Trunk*.56-Now.Back*Size,Side*11*Size,0));
 const FVector Ahead=(V*(Left+Half)).GetClampedToMaxSize(190*Size);FVector P=G+Ahead+T.RotateVector(FVector(X,Y,0)+Q.Stray);P.Z=Z;
 // Hands and feet point where it goes; creeping, the fingers turn in and the feet out.
 Q.ToWay=T.RotateVector(FRotator(0,Side*FMath::Lerp(Hand?-16.f:28.f,Hand?4.f:8.f,Gallop),0).Vector());
 FHitResult H;FCollisionQueryParams Mine(NAME_None,false,A.Self);const FCollisionObjectQueryParams Solid(ECC_WorldStatic);Q.ToN=FVector::UpVector;
 // A wall in the way is something to hold on to.
 const FVector High(0,0,38*Size);FVector From=Root;From.Z=Z;const FVector Over=P-From;if(A.World->LineTraceSingleByObjectType(H,From+High,P+High+Over.GetSafeNormal()*10,Solid,Mine)&&!H.bStartPenetrating&&H.ImpactNormal.Z<.45){
  if(Hand&&FVector::Dist2D(H.ImpactPoint,From)>16*Size){Q.To=H.ImpactPoint+FVector(0,0,(18+14*(i%2))*Size*(1-Gallop));Q.ToN=H.ImpactNormal;const FVector Rise=FVector::UpVector-Q.ToN*Q.ToN.Z;Q.ToWay=(Rise.GetSafeNormal()+Q.ToWay*.2).GetSafeNormal();Q.ToWay=(Q.ToWay-Q.ToN*(Q.ToWay|Q.ToN)).GetSafeNormal();Q.Floor=H.GetComponent();return;}
  P=H.ImpactPoint+H.ImpactNormal*12*Size;P.Z=Z;}
 if(A.World->LineTraceSingleByObjectType(H,P+FVector(0,0,72*Size),P-FVector(0,0,90*Size),Solid,Mine)&&!H.bStartPenetrating&&H.ImpactNormal.Z>.5){Q.To=H.ImpactPoint;Q.ToN=H.ImpactNormal;Q.Floor=H.GetComponent();}else{Q.To=P;Q.Floor=nullptr;}
 Q.ToWay=(Q.ToWay-Q.ToN*(Q.ToWay|Q.ToN)).GetSafeNormal();
}
TSharedPtr<FBeastPose,ESPMode::ThreadSafe> FBeast::Step(const FBeastAsk& A,const FRig& R,float Scale,float D){
 Steps.Reset();if(A.On<=0||!A.World){Live=false;return nullptr;}Size=Scale/1.24f;
 const auto Long=[&](int32 P,int32 Q){return float(FVector::Dist(R.Rest[R.Bone[P]].GetLocation(),R.Rest[R.Bone[Q]].GetLocation()))*Scale;};
 if(Live&&FVector::DistSquared(Was,A.Ground)>FMath::Square(170.))Live=false; // put somewhere else
 const bool First=!Live;if(First){Live=true;Trunk=(R.Rest[R.Bone[SArmL]].GetLocation().Z+R.Rest[R.Bone[SArmR]].GetLocation().Z-R.Rest[R.Bone[SThighL]].GetLocation().Z-R.Rest[R.Bone[SThighR]].GetLocation().Z)*.5f*Scale;Arm=Long(SArmL,SForearmL)+Long(SForearmL,SHandL);Leg=Long(SThighL,SCalfL)+Long(SCalfL,SFootL);
  Was=A.Ground;WasYaw=A.Yaw;V=FVector::ZeroVector;Speed=Spin=Gallop=Lean=Wall=0;FrontZ=RearZ=A.Ground.Z;Gaze=FRotator(0,A.Yaw,0);SkullAt=FVector::ZeroVector;}
 D=FMath::Clamp(D,.0005f,.1f);Time+=D;const auto To=[&](float& X,float Y,float K){X=FMath::Lerp(Y,X,FMath::Exp(-K*D));};
 {const FVector Go=(A.Ground-Was)*FVector(1,1,0)/D;V=FMath::Lerp(Go,V,double(FMath::Exp(-14*D)));To(Spin,FMath::Clamp(Turning(WasYaw,A.Yaw)/D,-400.f,400.f),10);Was=A.Ground;WasYaw=A.Yaw;Speed=V.Size();}
 const FVector G=A.Ground,F=FRotator(0,A.Yaw,0).Vector(),Side(-F.Y,F.X,0);const bool Runs=A.Mode==BeastRuns;
 const float Want=Runs?FMath::SmoothStep(330.f,470.f,Speed):0;To(Gallop,Want,Want>Gallop?9.f:6.f);const float g=Gallop,Trot=(1-g)*FMath::SmoothStep(140.f,240.f,Speed);
 // ---- how it holds itself. Creeping: belly low, hands and feet far out, so that elbows and knees stand above the back. Running: hips high, everything under it.
 FStance W;switch(A.Mode){ // Hip, Chest, HandX, HandY, FootX, FootY, Round, Heel, Back
 case BeastSniffs:W={60,33,16,44,16,42,-6,24,6};break;
 case BeastHolds:W={56,40,18,42,14,44,-14,26,8};break;
 case BeastCalls:W={46,64,10,30,22,46,-26,26,10};break; // the front goes up, the back hollow, all of it behind the voice
 case BeastCoils:W={44,32,16,38,34,40,22,40,20};break;
 case BeastLands:W={46,36,22,42,30,46,16,30,4};break;
 case BeastFalls:W={58,21,34,50,2,38,-4,40,-6};break;
 default:W={54,43,20,41,17,43,-13,22,0};}
 if(Trot>0){const FStance T={58,46,18,34,20,38,-8,34,0};const auto M=[&](float& X,float Y){X=FMath::Lerp(X,Y,Trot);};M(W.Hip,T.Hip);M(W.Chest,T.Chest);M(W.HandX,T.HandX);M(W.HandY,T.HandY);M(W.FootX,T.FootX);M(W.FootY,T.FootY);M(W.Round,T.Round);M(W.Heel,T.Heel);}
 if(g>0){const FStance T={77,59,5,15,9,25,0,42,0};const auto M=[&](float& X,float Y){X=FMath::Lerp(X,Y,g);};M(W.Hip,T.Hip);M(W.Chest,T.Chest);M(W.HandX,T.HandX);M(W.HandY,T.HandY);M(W.FootX,T.FootX);M(W.FootY,T.FootY);M(W.Round,T.Round);M(W.Heel,T.Heel);M(W.Back,0);}
 {const float K=First?1000.f:A.Mode==BeastCalls||A.Mode==BeastLands||A.Mode==BeastFalls?16.f:A.Mode==BeastHolds?11.f:7.f;float *X=&Now.Hip,*Y=&W.Hip;for(int32 i=0;i<9;i++)To(X[i],Y[i],K);}
 // ---- the rhythm. Which limb is when: left foot, right foot, right hand, left hand in a gallop, turned round with the side it leads on.
 if(FMath::Abs(Spin)>25)Lead=Spin>0?1:-1;
 const float Creep[4]={.25f,.75f,0,.5f},Scut[4]={.5f,0,0,.5f},Race[4]={Lead>0?.61f:.49f,Lead>0?.49f:.61f,Lead>0?0.f:.11f,Lead>0?.11f:0.f};
 for(int32 i=0;i<4;i++){const float Goal=g>.5f?Race[i]:Trot>.5f?Scut[i]+(i<2?.06f:0):Creep[i];float Off=FMath::Frac(Goal-L[i].Off+.5f)-.5f;L[i].Off=First?Goal:FMath::Frac(L[i].Off+Off*(1-FMath::Exp(-7*D))+1);}
 const float Stride=FMath::Lerp(FMath::Lerp(62+.34f*Speed,70+.13f*Speed,Trot),FMath::Lerp(215.f,345.f,FMath::Clamp((Speed-400)/380,0.f,1.f)),g)*Size;Duty=FMath::Lerp(FMath::Lerp(.70f,.53f,Trot),FMath::Lerp(.42f,.27f,FMath::Clamp((Speed-400)/380,0.f,1.f)),g);
 // No two strides are alike: now and then one comes too early.
 const bool Moves=Speed>14;const float Uneven=1+(.10f*FMath::Sin(Time*1.7f)+.07f*FMath::Sin(Time*4.3f))*(1-.5f*g),Freq=Moves?Speed/Stride*Uneven*Hitch:0,Next=FMath::Frac(Phase+Freq*D);if(Next<Phase)Hitch=FMath::FRand()<.16f?1.28f:1;Phase=Next;
 // ---- hands and feet
 int32 Up=0;for(const auto& Q:L)Up+=!Q.Down;const double Past=Duty/FMath::Max(.3f,2*Freq);
 for(int32 i=0;i<4;i++){auto& Q=L[i];const bool Hand=i<FootL;const float q=FMath::Frac(Phase-Q.Off+1),Air=1-Duty;
  if(First){Aim(i,A,G,A.Yaw,0,0);Q.Down=true;Q.Solo=Q.Spent=false;Q.At=Q.To;Q.N=Q.ToN;Q.Way=Q.ToWay;Q.U=Q.S=Q.Hover=0;continue;}
  if(q<Duty)Q.Spent=false;
  const auto Lift=[&](bool Solo){Q.Down=false;Q.Solo=Solo;Q.Spent=true;Q.U=0;Q.Hover=0;Q.From=Q.At;Q.FromN=Q.N;Q.FromWay=Q.Way;Q.Skid=0;Q.Stray=FVector(FMath::FRandRange(-7.f,7.f),FMath::FRandRange(-4.f,4.f),0)*Size;Up++;Aim(i,A,G,A.Yaw,0,Moves?float(Past):0);};
  const FVector Root=G+F*((Hand?Trunk*.44:-Trunk*.56)-Now.Back*Size)+Side*((i%2?11:-11)*Size);const double Off=FVector::Dist2D(Q.At,Root);
  if(Q.Down){
   if(Q.Skid>0){Q.Skid-=D;Q.At+=(Side*(i%2?1.:-1.)*.8+V.GetSafeNormal()*.6)*(115*Size*FMath::Min(D,.05f));}
   Q.S=Moves?FMath::Clamp(q/Duty,0.f,1.f):FMath::Max(0.f,Q.S-2*D);
   if(Moves&&q>=Duty&&!Q.Spent)Lift(false);
   else if(Off>(Hand?Arm*.97:Leg*.92))Lift(true); // it would be torn off its place: step at once
   else if(!Moves&&Up<(A.Mode==BeastCoils||A.Mode==BeastLands||A.Mode==BeastFalls||A.Mode==BeastCalls?2:1)){const FVector Had=Q.To,HadN=Q.ToN,HadW=Q.ToWay;const auto Fl=Q.Floor;Aim(i,A,G,A.Yaw,0,0);if(FVector::Dist2D(Q.To,Q.At)>(A.Mode==BeastProwls||A.Mode==BeastSniffs?30:19)*Size)Lift(true);else{Q.To=Had;Q.ToN=HadN;Q.ToWay=HadW;Q.Floor=Fl;}}
  }
  if(!Q.Down){
   if(Q.Solo)Q.U+=D/(Speed>300?.12f:A.Mode==BeastProwls||A.Mode==BeastSniffs?.34f:.17f);
   else if(Moves)Q.U=FMath::Max(Q.U,q>=Duty?(q-Duty)/Air:1.f);
   else if((Q.Hover+=D)>.75f)Q.U+=D/.55f; // stopped in the middle of a step: the hand stays in the air for a moment
   if(Q.U<.82f||Q.Solo){const float Left=Q.Solo?0:Moves?(1-Q.U)*Air/FMath::Max(.3f,Freq):0;Aim(i,A,G,A.Yaw,Left,Moves?Past:0);}
   if(Q.U>=1){Land(i);if(Hand&&g>.6f&&FMath::FRand()<.11f)Q.Skid=.07f;} // a hand that slips a little before it holds
  }
 }
 // ---- the trunk, over what the hands and feet stand on
 float Fz=0,Rz=0,Fn=0,Rn=0;for(int32 i=0;i<4;i++){const auto& Q=L[i];const float Z=Q.Down?(Q.N.Z>.5?Q.At.Z:G.Z):Q.ToN.Z>.5?Q.To.Z:G.Z;(i<2?Fz:Rz)+=Z;(i<2?Fn:Rn)+=1;}Fz=FMath::Clamp(Fz/Fn,float(G.Z)-55,float(G.Z)+55);Rz=FMath::Clamp(Rz/Rn,float(G.Z)-55,float(G.Z)+55);To(FrontZ,Fz,First?1000.f:9.f);To(RearZ,Rz,First?1000.f:9.f);
 {FHitResult H;const FVector E=G+FVector(0,0,48*Size);float Near=0;const float Need=Trunk*.44f+40*Size;if(A.World->LineTraceSingleByObjectType(H,E,E+F*Need,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false,A.Self))&&H.ImpactNormal.Z<.45)Near=FMath::Min(Need-H.Distance,52*Size);To(Wall,Near,Near>Wall?16.f:7.f);} // a nose at a wall goes back and up instead of through it
 const double p=Phase,Flex=g*Wave(p,.95),Creeps=(1-g)*FMath::Min(1.f,Speed/70),Breath=FMath::Sin(Time*(Runs?9:2.3f))*(A.Mode==BeastHolds?.25f:1.f);
 const double Curl=FMath::Max(0.,Flex),HipZ=RearZ+Size*(Now.Hip+3*Curl+g*6*Wave(p,.68)+Creeps*1.6*Wave(2*p,.2)),ChestZ=FrontZ+Size*(Now.Chest+g*4*Wave(p,.2)+Creeps*1.6*Wave(2*p,.45)+Breath*.9)+Wall*.55;
 const double Base=FMath::RadiansToDegrees(FMath::Atan2(ChestZ-HipZ,double(Trunk))),Bend=-Now.Round; // Round above 0: the back stands up; below: it hangs through
 To(Lean,FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan(Speed*FMath::DegreesToRadians(Spin)/980.f)),-24.f,24.f),8);
 const float Twist=float(Creeps*11*Wave(p,Trot>.5f?0:.25)),Hips=float(Creeps*9*Wave(p,0)),Roll=float(Creeps*5*Wave(p,.5))+g*float(3*Wave(p,.3))*Lead;
 const FRotator HipR(Base-Bend*.5+Flex*25+Curl*21,A.Yaw+Hips,Lean*.8f-Roll),ChestR(Base+Bend*.5-Flex*15-Curl*15,A.Yaw+Twist,Lean+Roll);
 const auto Lying=[](const FRotator& Q){const FVector X=Q.Vector(),Z=FRotationMatrix(Q).GetUnitAxis(EAxis::Z);return FRotationMatrix::MakeFromZX(X,-Z).ToQuat();};
 auto O=MakeShared<FBeastPose,ESPMode::ThreadSafe>();O->On=A.On;O->Jaw=A.Jaw;O->HipQ=Lying(HipR);O->ChestQ=Lying(ChestR);
 const double Cut=Trunk*FMath::Cos(FMath::DegreesToRadians(Base));const FVector Mid=G-F*(Now.Back*Size+Wall*.9)+Side*(Creeps*3*Wave(p,0)*Size);
 O->Hip=Mid-F*Cut*.56;O->Hip.Z=HipZ;O->Chest=Mid+F*Cut*.44;O->Chest.Z=ChestZ;
 // ---- the head. It is where the creature is: still while the body works under it, and quick when it turns.
 {const FVector Neck=O->Chest+F*9*Size;const FRotator See=(A.Look-(Neck+F*14*Size)).Rotation();const float Most=104;FRotator Goal(FMath::Clamp(FRotator::NormalizeAxis(See.Pitch),-72.,55.),A.Yaw+FMath::Clamp(Turning(A.Yaw,See.Yaw),-Most,Most),A.Tilt);
  const float K=1-FMath::Exp(-A.Snap*D);Gaze.Pitch+=FRotator::NormalizeAxis(Goal.Pitch-Gaze.Pitch)*K;Gaze.Yaw+=Turning(Gaze.Yaw,Goal.Yaw)*K;Gaze.Roll+=Turning(Gaze.Roll,Goal.Roll)*K;const float Held=Turning(A.Yaw,Gaze.Yaw);if(FMath::Abs(Held)>Most)Gaze.Yaw=A.Yaw+FMath::Clamp(Held,-Most,Most);
  const float Shiver=A.Mode==BeastHolds||A.Mode==BeastProwls?FMath::Pow(FMath::Max(0.f,FMath::Sin(Time*1.13f)),30.f)*FMath::Sin(Time*88)*2.2f:0;O->Head=FRotator(Gaze.Pitch,Gaze.Yaw+Shiver,Gaze.Roll+Shiver).Quaternion();
  // Its place is measured from the ground, not from the chest, and follows slowly in height: that is what keeps it level in a gallop.
  const double Down=FMath::Clamp(-Gaze.Pitch/70.,0.,1.);FVector Seat(Trunk*.44-(Now.Back*Size+Wall*.9)+(21-6*Down)*Size,0,(Now.Chest+FMath::Lerp(12.,-8.,Down)+7*g)*Size+Wall*.55);if(A.Mode==BeastCalls)Seat+=FVector(-4,0,8)*Size;
  Seat=FVector(Seat.X,Turning(A.Yaw,Gaze.Yaw)*.11*Size,Seat.Z+FrontZ-G.Z);SkullAt=SkullAt.IsZero()?Seat:FMath::Lerp(Seat,SkullAt,double(FMath::Exp(-(g>.5f?7.f:12.f)*D)));O->Skull=G+FQuat(FRotator(0,A.Yaw,0)).RotateVector(SkullAt);}
 // ---- where wrists and ankles are
 for(int32 i=0;i<4;i++){const auto& Q=L[i];const bool Hand=i<FootL;const double s=i%2?1:-1;FVector P=Q.At,Nn=Q.N,Wy=Q.Way;float Roll_=0,Fold=0;
  const float Heel=Hand?6.f:Now.Heel;
  if(Q.Down)Roll_=Heel+FMath::SmoothStep(.55f,1.f,Q.S)*(Hand?46.f:30.f)*FMath::Max(g,.35f);
  else{const float U=FMath::Clamp(Q.U,0.f,1.f),Sm=U*U*(3-2*U);
   // Creeping it lifts high, hangs there and stabs down. Running it folds up tight and is thrown forward.
   const float Go=FMath::Lerp(FMath::SmoothStep(.12f,.86f,U),Hand?Sm:FMath::SmoothStep(.17f,1.f,U),g),High=FMath::Lerp(FMath::Pow(FMath::Sin(UE_PI*FMath::Min(1.f,U<.5f?U*1.25f:.625f+(U-.5f)*.75f)),.75f)*(Hand?25.f:20.f)*(1-.45f*Trot),Hand?FMath::Sin(UE_PI*U)*24.f:FMath::Sin(UE_PI*FMath::Pow(U,1.5f))*34.f-5*FMath::Sin(UE_PI*FMath::Min(1.f,U*3.5f)),g)*Size*(Q.Solo&&g<.5f?.6f:1.f);
   Nn=FMath::Lerp(Q.FromN,Q.ToN,double(Go)).GetSafeNormal();Wy=FMath::Lerp(Q.FromWay,Q.ToWay,double(Go)).GetSafeNormal();P=FMath::Lerp(Q.From,Q.To,double(Go))+Nn*High+Side*s*(FMath::Sin(UE_PI*U)*(Hand?4:9)*Size*g);if(!Hand)P-=F*(20*g*Size*FMath::Sin(UE_PI*FMath::Min(1.f,U*2.1f))); // thrown out straight behind first
   Roll_=FMath::Lerp(Heel+(Hand?46.f:30.f)*FMath::Max(g,.35f),Heel,U)+FMath::Sin(UE_PI*U)*(Hand?FMath::Lerp(34.f,62.f,g):FMath::Lerp(12.f,38.f,g));}
  // Turned about the fingertips or the ball of the foot, which are what stands there.
  const float a=FMath::DegreesToRadians(Roll_);const FVector Dir=Wy*FMath::Cos(a)-Nn*FMath::Sin(a),Top=Nn*FMath::Cos(a)+Wy*FMath::Sin(a);
  O->Tip[i]=P-Dir*(Hand?HandLong:FootLong)*Size+Top*(Hand?HandHigh:FootHigh)*Size;O->Along[i]=Dir;O->Up[i]=Top;if(!Hand)O->Toe[i-FootL]=Q.Down?(Wy-Nn*FMath::Tan(a*.12f)).GetSafeNormal():FMath::Lerp(Dir,Wy,.35).GetSafeNormal();
  // Elbows back and out, knees forward and out; low down both stand up beside the body like the legs of a spider.
  const FVector Out=Side*s;O->Pole[i]=Hand?FMath::Lerp(Out*.75+FVector(0,0,1.)-F*.45,-F*1.+Out*.42+FVector(0,0,.25),double(g)):FMath::Lerp(Out*.8+FVector(0,0,1.)+F*.25,F*1.+Out*.30+FVector(0,0,.35),double(g));
 }
 return O;
}
}
#include "HAL/IConsoleManager.h"
static TAutoConsoleVariable<int32> PatientWay(TEXT("stay.Patient"),1,TEXT("Patient Zero: 0 on two legs as in v0.32.2, 1 on all fours. The host decides."));
bool Night::BeastOn(){static const int32 Told=FParse::Param(FCommandLine::Get(),TEXT("OldPatient"))?0:FParse::Param(FCommandLine::Get(),TEXT("NewPatient"))?1:-1;return Told>=0?Told!=0:PatientWay.GetValueOnGameThread()!=0;}
