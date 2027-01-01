// What joints can do. Elbows and knees are hinges, a turned hand turns the forearm, and nothing bends further than it does in a
// person. Works on bones in the space of the component. Included by Mocap.cpp and CinemaPose.inl.
namespace Night {
struct FArmState {float Swing[2]={0,0};bool Set[2]={false,false};};
namespace Rules {
inline FQuat Frame(const FVector& X,const FVector& Z){return FRotationMatrix::MakeFromXZ(X,Z).ToQuat();}
// Everything below bone From goes along with it; the bones in Done are set already.
template<class B> void Follow(B& C,const B& Old,const FRig& R,int32 From,int32 D0=-1,int32 D1=-1){
 TArray<bool,TInlineAllocator<160>> Mine;Mine.Init(false,R.Parent.Num());Mine[From]=true;
 for(int32 i=From+1;i<R.Parent.Num();i++){const int32 P=R.Parent[i];if(P<0||!Mine[P])continue;Mine[i]=true;if(i!=D0&&i!=D1)C[i]=Old[i].GetRelativeTransform(Old[P])*C[P];}
}
// The neck gives way until the right eye is near the line of sight, and the shoulders go along. What it turns away, the head turns back half.
template<class B> FVector EyeOf(const B& C,const FRig& R){const int32 H=R.Bone[SHead];return C[H].GetLocation()+(C[H].GetRotation()*R.Rest[H].GetRotation().Inverse()*R.Face*R.Align[SHead].Inverse()).RotateVector(FVector(9.5,3.2,9.9)*(R.Leg/83));}
template<class B> void Nestle(B& C,const FRig& R,const FVector& Goal,const FVector& Ahead){
 const int32 N=R.Bone[SNeck],H=R.Bone[SHead];const FVector Root=C[N].GetLocation(),Eye=EyeOf(C,R);FVector Off=Goal-Eye;Off-=Ahead*(Off|Ahead);if(Off.SizeSquared()<.04)return;
 const FVector Arm=Eye-Root;const FVector Axis=FVector::CrossProduct(Arm,Arm+Off);if(Axis.SizeSquared()<1e-3)return;const double A=FMath::Min(FMath::Acos(FMath::Clamp(Arm.GetSafeNormal()|(Arm+Off).GetSafeNormal(),-1.,1.)),.30);
 const B Old=C;C[N].SetRotation(FQuat(Axis.GetSafeNormal(),A)*C[N].GetRotation());Follow(C,Old,R,N);const B Mid=C;C[H].SetRotation(FQuat(Axis.GetSafeNormal(),-.6*A)*C[H].GetRotation());Follow(C,Mid,R,H);
}
inline float Over(double V,double Free,double Most){return float(FMath::Max(0.,FMath::Abs(V)-Free)/(Most-Free));}
// How far a hand is turned against a forearm that is not turned itself: about the arm, towards palm or back, and to the side (degrees).
inline FVector Wrist(const FQuat& Free,const FQuat& Hand,const FVector& Along,const FQuat& Palm){
 const FQuat D=(Hand*Free.Inverse()).GetNormalized();const double T=FMath::UnwindRadians(D.GetTwistAngle(Along));FQuat S=(D*FQuat(Along,-T)).GetNormalized();if(S.W<0)S=-S;const FVector V=S.ToRotationVector();
 return FVector(FMath::RadiansToDegrees(T),FMath::RadiansToDegrees(V|Palm.GetAxisX()),FMath::RadiansToDegrees(V|Palm.GetAxisZ()));
}
// Puts a hand where it belongs. To: the wrist. Palm: the hand, canonical, already in the component's space. Pole: where the elbow would
// like to be. Set: 1 the hand keeps its own turn, 0 it hangs on the arm as it was. The elbow swings about the line from shoulder to wrist until the wrist is comfortable.
template<class B> void Arm(B& C,const FRig& R,int32 s,FVector To,const FQuat& Palm,FVector Pole,double Set,FArmState& Was,float Step,FVector* Tell=nullptr){
 const int32 T=R.Bone[s?SArmR:SArmL],K=R.Bone[s?SForearmR:SForearmL],H=R.Bone[s?SHandR:SHandL],Cl=R.Bone[s?SClavicleR:SClavicleL];
 const double L1=FVector::Dist(R.Rest[T].GetLocation(),R.Rest[K].GetLocation()),L2=FVector::Dist(R.Rest[K].GetLocation(),R.Rest[H].GetLocation());
 {// the shoulder goes along before the arm is stretched
  const FVector Root=C[Cl].GetLocation(),Top=C[T].GetLocation();const double Far=FVector::Dist(Top,To)/(L1+L2);
  if(Far>.84){const FVector A=(Top-Root).GetSafeNormal(),Z=(To-Root).GetSafeNormal();const FVector Axis=FVector::CrossProduct(A,Z);if(Axis.SizeSquared()>1e-4){const B Old=C;C[Cl].SetRotation(FQuat(Axis.GetSafeNormal(),FMath::Min((Far-.84)*1.9,.30))*C[Cl].GetRotation());Follow(C,Old,R,Cl);}}
 }
 const B Old=C;const FVector Top=C[T].GetLocation();FVector Way=To-Top;const double Long=Way.Size(),Soft=(L1+L2)*.945,Rest=(L1+L2)*.992-Soft;if(!Way.Normalize())Way=FVector(0,0,-1);
 const double Span=FMath::Max(13.,Long>Soft?Soft+Rest*(1-FMath::Exp((Soft-Long)/Rest)):Long);To=Top+Way*Span;
 // A hand that goes where the elbow wants to be sends it back and out instead of round to the other side.
 const FQuat Turned=(C[R.Bone[SSpine2]].GetRotation()*R.Rest[R.Bone[SSpine2]].GetRotation().Inverse()*R.Face*R.Align[SSpine2].Inverse()).GetNormalized();
 Pole.Normalize();{const double Same=FMath::SmoothStep(.72,.97,Pole|Way);if(Same>0)Pole=FMath::Lerp(Pole,Turned.RotateVector(FVector(-.75,s?.6:-.6,.2)),Same);}
 Pole-=Way*(Pole|Way);if(!Pole.Normalize(1e-3)){Pole=FVector(0,0,-1)-Way*(-Way.Z);if(!Pole.Normalize(1e-3))Pole=FVector(1,0,0);}
 const double Along=FMath::Clamp((L1*L1-L2*L2+Span*Span)/(2*Span),-L1,L1),Out=FMath::Sqrt(FMath::Max(0.,L1*L1-Along*Along));
 const FVector U0=(R.Rest[K].GetLocation()-R.Rest[T].GetLocation()).GetSafeNormal(),F0=(R.Rest[H].GetLocation()-R.Rest[K].GetLocation()).GetSafeNormal();
 FVector N0=FVector::CrossProduct(U0,F0);if(!N0.Normalize(1e-3))N0=R.Face.RotateVector(FVector(0,0,s?-1:1)); // an arm that rests quite straight bends forward
 const FQuat UpFree=Frame(U0,N0).Inverse()*R.Rest[T].GetRotation(),LowFree=Frame(F0,N0).Inverse()*R.Rest[K].GetRotation(),Hang=R.Rest[K].GetRotation().Inverse()*R.Rest[H].GetRotation();
 const FQuat Full=(Palm*R.Grasp[s]*R.Face.Inverse()*R.Rest[H].GetRotation()).GetNormalized();
 FVector J,F,N;FQuat Low;const auto At=[&](double Deg){J=Top+Way*Along+FQuat(Way,FMath::DegreesToRadians(Deg)).RotateVector(Pole)*Out;F=(To-J).GetSafeNormal();N=FVector::CrossProduct((J-Top).GetSafeNormal(),F);if(!N.Normalize(1e-3))N=FVector::CrossProduct(Pole,Way);Low=Frame(F,N)*LowFree;};
 // the elbow and the forearm stay out of the trunk
 const FVector Chest=C[R.Bone[SSpine2]].GetLocation();
 const auto Inside=[&]{static constexpr double At_[3]={0,.33,.7},Thin[3]={1,.9,.8};double O=0;for(int32 i=0;i<3;i++){const FVector Q=Turned.UnrotateVector(J+(To-J)*At_[i]-Chest);O+=FMath::Square(FMath::Max(0.,1-FMath::Sqrt(FMath::Square((Q.X-1)/(17*Thin[i]))+FMath::Square(Q.Y/(25*Thin[i])))));}return float(O*26);};
 const auto Cost=[&](double Deg){At(Deg);const FVector W=Wrist(Low*Hang,Full,F,Palm);return float(Set)*(FMath::Square(Over(W.X,50,90))*3+FMath::Square(Over(W.Y,20,60))*3+FMath::Square(Over(W.Z,14,36))*2)+FMath::Square(float(Deg)/32)+Inside();};
 double Best=0;float Least=1e9f;for(int32 i=-4;i<=4;i++){const float V=Cost(i*16);if(V<Least){Least=V;Best=i*16;}}
 {const float A=Cost(Best-16),B_=Least,D=Cost(Best+16),Q=A+D-2*B_;if(Q>1e-4f)Best+=FMath::Clamp(8*(A-D)/Q,-8.f,8.f);}
 Was.Swing[s]=Was.Set[s]?FMath::Lerp(float(Best),Was.Swing[s],FMath::Exp(-9*Step)):float(Best);Was.Set[s]=true;At(Was.Swing[s]);
 C[T].SetRotation((Frame((J-Top).GetSafeNormal(),N)*UpFree).GetNormalized());const FQuat Free=(Low*Hang).GetNormalized(),Hand=FQuat::Slerp(Free,Full,Set);const FVector W=Wrist(Free,Hand,F,Palm);if(Tell)*Tell=W;
 C[K].SetLocation(J);C[K].SetRotation((FQuat(F,FMath::DegreesToRadians(FMath::Clamp(W.X,-85.,85.)*.5))*Low).GetNormalized()); // half of a turned hand is the forearm turning
 C[H].SetLocation(To);C[H].SetRotation(Hand);Follow(C,Old,R,T,K,H);
}
// Knees and elbows that bend beside their hinge, as captured motion on another body does. The limb is turned about its own length first, which
// moves nothing; only what is further out swings the joint back. Hands and feet stay where they are, and a limb that bends properly is not touched.
template<class B> int32 Hinges(B& C,const FRig& R,bool ArmsToo){
 static constexpr int32 Limb[4][3]={{SThighL,SCalfL,SFootL},{SThighR,SCalfR,SFootR},{SArmL,SForearmL,SHandL},{SArmR,SForearmR,SHandR}};static const FVector Axis[4]={FVector(0,1,0),FVector(0,1,0),FVector(0,0,1),FVector(0,0,-1)};int32 Put=0;
 for(int32 i=0;i<(ArmsToo?4:2);i++){
  const int32 T=R.Bone[Limb[i][0]],K=R.Bone[Limb[i][1]],E=R.Bone[Limb[i][2]];const FVector Top=C[T].GetLocation(),J=C[K].GetLocation(),End=C[E].GetLocation();
  const FVector U=(J-Top).GetSafeNormal(),F=(End-J).GetSafeNormal();FVector N=FVector::CrossProduct(U,F);const double Sin=N.Size();if(Sin<.12&&(U|F)>0)continue;N/=FMath::Max(Sin,1e-4);
  const FVector A=(C[T].GetRotation()*R.Rest[T].GetRotation().Inverse()*R.Face*R.Align[Limb[i][0]].Inverse()).RotateVector(Axis[i]);
  const double Off=FMath::Atan2(U|FVector::CrossProduct(A,N),A|N),Free=.42;if(FMath::Abs(Off)<=Free)continue;
  const double Most=(Off>0?Off-Free:Off+Free)*((U|F)>0?FMath::SmoothStep(.12,.25,Sin):1.),Roll=FMath::Clamp(Most,-.65,.65),Swing=Roll-Most;const B Old=C;Put++;
  FQuat Up=FQuat(U,Roll)*C[T].GetRotation();
  if(FMath::Abs(Swing)>1e-3){
   const FVector Line=(End-Top).GetSafeNormal(),To=Top+FQuat(Line,Swing).RotateVector(J-Top);Up=FQuat::FindBetweenNormals(U,(To-Top).GetSafeNormal())*Up;
   C[K].SetRotation((FQuat::FindBetweenNormals(F,(End-To).GetSafeNormal())*C[K].GetRotation()).GetNormalized());C[K].SetLocation(To);
  }
  C[T].SetRotation(Up.GetNormalized());Follow(C,Old,R,T,K,E);
 }
 return Put;
}
// Lays the fingers round what the hand holds. Shut: 0 open, 1 as solved, for each finger from the thumb on. Pull: 0 the first finger lies along the frame, 1 on the trigger.
template<class B> void Fingers(B& C,const FRig& R,int32 s,const FGrip& G,const float* Shut,float Pull){
 const int32 H=R.Bone[s?SHandR:SHandL];const FQuat Back=R.Face.Inverse(),Palm=C[H].GetRotation()*R.Rest[H].GetRotation().Inverse()*R.Face*R.Grasp[s].Inverse();
 for(int32 f=0;f<5;f++){
  FQuat A=FQuat::Identity;for(int32 j=0;j<3;j++){
   const int32 b=R.Finger[s][f][j];if(b<0)break;FQuat4f Q=G.Turn[f*3+j];if(f==1&&G.Trigger&&Pull>0)Q=FQuat4f::Slerp(Q,G.Pull[j],Pull);if(Shut[f]<1)Q=FQuat4f::Slerp(FQuat4f::Identity,Q,FMath::Lerp(j?.45f:.25f,1.f,Shut[f])); // an open hand is still a little bent
   A=A*FQuat(Q);const int32 P=R.Parent[b];C[b]=FTransform((Palm*A*R.Grasp[s]*Back*R.Rest[b].GetRotation()).GetNormalized(),C[P].TransformPosition(R.Local[b].GetLocation()));
  }
 }
}
}
}
