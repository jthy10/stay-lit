#include "ClimbLook.h"
#include "Ward.h"
#include "Infected.h"
#include "Engine/World.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
namespace Night {
static TAutoConsoleVariable<int32> ClimbCvar(TEXT("lit.Climb"),1,TEXT("1: hand over hand on real rungs and over the edge. 0: as it was, the crawl turned upright"));
bool ClimbOn(){return ClimbCvar.GetValueOnGameThread()!=0;}
static double Ease(double T){T=FMath::Clamp(T,0.,1.);return T*T*(3-2*T);}
// A ladder close by, or else one of the edges people climb over without one.
bool FClimber::Find(const FClimbAsk& A){
 if(!A.Field)return false;const auto W=A.Field->GetWorld();const FCollisionObjectQueryParams Solid(ECC_WorldStatic);FCollisionQueryParams Mine(NAME_None,false,A.Self);FHitResult H;double Best=1e9;Way=FClimbWay();
 const auto Set=[&](const FVector& Foot,const FVector& Into){Way.Foot=Foot;Way.Into=Into;Way.Side=FVector(-Into.Y,Into.X,0);};
 for(const auto& L:A.Field->Ladders){const FVector Off=A.Feet-L.Foot;const double Y=Off|L.Into,X=FMath::Abs(Off|FVector(-L.Into.Y,L.Into.X,0));
  if(X>75||Y>45||Y<-125||Off.Z<-60||A.Feet.Z>L.Top-15||X+FMath::Abs(Y+45)>=Best)continue;Best=X+FMath::Abs(Y+45);Set(L.Foot,L.Into);Way.Edge=L.Top-L.Foot.Z;Way.Rungs=true;}
 if(!Way.Rungs){
  FVector To=FVector::ZeroVector;double Apex=0;
  for(const auto& Q:A.Field->Hops)for(int32 Turn=0;Turn<(Q.Both?2:1);Turn++){const FVector S=Turn?Q.B:Q.A,T=Turn?Q.A:Q.B;const double Far=FVector::Dist2D(S,A.Feet)+.7*FMath::Abs(A.Feet.Z-S.Z)+(A.Landing.IsZero()||FVector::Dist2D(T,A.Landing)<80?0:60),Top=FMath::Max3(Q.Apex,S.Z,T.Z);
   if(Far>150||FVector::Dist2D(S,A.Feet)>95||Far>=Best||A.Feet.Z<S.Z-60||A.Feet.Z>Top-25||FVector::Dist2D(S,T)<10)continue;Best=Far;To=T;Apex=Top;Set(FVector(A.Feet.X,A.Feet.Y,S.Z),(T-S).GetSafeNormal2D());}
  if(Best>1e8)return false;
  // Where the wall is: looked for at several heights, because there may be a hole under the sill.
  const double Long=FMath::Max(60.,(To-Way.Foot)|Way.Into);double Near=Long*.55;for(const double Up:{.35,.6,.85,.15})if(W->LineTraceSingleByObjectType(H,Way.Foot+FVector(0,0,(Apex-Way.Foot.Z)*Up+4),Way.Foot+Way.Into*Long+FVector(0,0,(Apex-Way.Foot.Z)*Up+4),Solid,Mine)&&!H.bStartPenetrating){Near=H.Distance;break;}
  Way.Foot+=Way.Into*Near;Way.Face=0;Way.Edge=Apex-Way.Foot.Z;Way.End=FMath::Max(25.,(To-Way.Foot)|Way.Into);Way.Floor=To.Z-Way.Foot.Z;
 }
 // The edge itself, as it was built, and what comes behind it.
 const FVector High=Way.Foot+FVector(0,0,Way.Edge+70);const auto Under=[&](double Y,double& Z){if(!W->LineTraceSingleByObjectType(H,High+Way.Into*Y,High+Way.Into*Y-FVector(0,0,190),Solid,Mine)||H.bStartPenetrating)return false;Z=H.ImpactPoint.Z-Way.Foot.Z;return true;};
 double Z=0,Behind=0;Way.Top=Way.Edge;if(Under(9,Z)||Under(16,Z))Way.Edge=Z;Way.Top=FMath::Min(Way.Top,Way.Edge);Way.Thin=!Under(30,Behind)||Behind<Way.Edge-12;
 if(Way.Edge-(A.Feet.Z-Way.Foot.Z)<30||Way.Edge<30)return false; // not an edge for hands
 if(!A.Landing.IsZero())Way.Aside=FMath::Clamp((A.Landing-Way.Foot)|Way.Side,-60.,60.);if(!A.Landing.IsZero())Way.End=FMath::Clamp((A.Landing-Way.Foot)|Way.Into,25.,160.);
 if(Way.Rungs){Way.Floor=Under(Way.End,Behind)?Behind:Way.Edge;if(Way.Floor>Way.Edge-12)for(const double Y:{62.,95.})if(Under(Y,Behind)&&Behind<Way.Edge-12&&Behind>Way.Edge-75){Way.Floor=Behind;break;}
  // A parapet may fall away behind like a roof. A guest does not know where the climber comes down, so they look on to the foot of that slope; the server knows how high it is.
  if(A.Landing.IsZero()){if(Way.Floor<Way.Edge-12)for(double Y=Way.End+8;Y<135&&Under(Y,Behind)&&Behind<Way.Floor-.5&&Behind>Way.Edge-75;Y+=8){Way.Floor=Behind;Way.End=Y;}}
  else if(const double Z_=A.Landing.Z-Way.Foot.Z;Z_<Way.Edge-12&&Z_>Way.Edge-75)Way.Floor=FMath::Min(Way.Floor,Z_);
  if(Way.Floor>Way.Edge-75)Way.Top=FMath::Min(Way.Top,Way.Floor);} // a ladder to a roof goes on to the top of the parapet, the way up does not
 Begun=(A.Feet-Way.Foot)|Way.Into;Was=A.Feet.Z;Cross=0;for(double& S:Spot)S=-1;return true;
}
TSharedPtr<FBeastPose,ESPMode::ThreadSafe> FClimber::Step(const FClimbAsk& A,const FRig& R,float Scale){
 // Whoever is knocked off, has arrived or is taken away lets go in the same moment: the last picture goes along with the body while it fades.
 if(!A.Live&&Loose){auto Out=MakeShared<FBeastPose,ESPMode::ThreadSafe>(Kept);const FVector Gone=A.Feet-Left;for(FVector* V:{&Out->Hip,&Out->Chest,&Out->Skull,&Out->Tip[0],&Out->Tip[1],&Out->Tip[2],&Out->Tip[3]})*V+=Gone;Out->On=float(Ease(On));Holds=0;return Out;}
 const double s=Scale,Real=A.Feet.Z-Way.Foot.Z,Up_=Real+FMath::Max(0.,Way.Edge-Way.Top)*Ease((Real-Way.Top+130)/130);const FVector Off=A.Feet-Way.Foot,F=Way.Into,X=Way.Side,Up(0,0,1);const double Y=Off|F,Aside=Off|X;
 const auto Bone=[&](int32 S){return R.Rest[R.Bone[S]].GetLocation();};const auto Long=[&](int32 P,int32 Q){return FVector::Dist(Bone(P),Bone(Q))*s;};
 const double Leg=R.Leg*s,Ank=R.Ankle*s,Arm=Long(SArmL,SForearmL)+Long(SForearmL,SHandL),Trunk=(Bone(SArmL).Z+Bone(SArmR).Z-Bone(SThighL).Z-Bone(SThighR).Z)*.5*s,E=Way.Edge;
 Rise=Real;if(A.D>0&&(A.Feet.Z-Was)/A.D>40&&Cross<.06)Begun=Y;Was=A.Feet.Z;
 if(Real>Way.Top-12)Cross=FMath::Max(Cross,FMath::Clamp((Y-Begun)/FMath::Max(20.,Way.End-Begun),0.,1.));const double u=Cross;
 // ---- the steps. In each one a hand and the foot on the other side move up, the other two hold. S is how far the body rises meanwhile.
 const int32 n=FMath::Max(1,A.Rungs);const double G=Way.Gap,S=n*G,HipY=(Way.Rungs?-48:-40)*s,Front=Way.Rungs?Way.Face-7*s:-10*s,Dy=Front-HipY,Down=FMath::Sqrt(FMath::Max(100.,FMath::Square(.94*Leg)-Dy*Dy)),Sole=Way.Rungs?2.2+Ank-1.4*s:0; // the arch rests on the rung, the heel hangs a little behind and below it
 const double Lean=Way.Rungs?16:7;
 const double FootC=Way.First+G*FMath::RoundToDouble((S+Leg+Ank-3-Sole-Down-Way.First)/G),HipUp=FootC-S+Sole+Down; // the lowest foot hangs on a leg that is nearly straight and never longer
 // The drawn body stays a little behind at the top: there it pulls itself over instead of standing in the air before the edge.
 const double Span=FMath::Clamp(E,40.,125.*s),Lag=FMath::Min(60*s+HipUp-(Leg+Ank-3),.64*Span),b=FMath::Max(0.,FMath::Min(Up_-Lag*Ease((Up_-E+Span)/Span),E-Lag)),m=Ease((Up_-E+85*s)/(85*s));
 const double ArmY=Way.Face-4*s-(HipY+Trunk*FMath::Sin(FMath::DegreesToRadians(Lean*.9))),Reach_=FMath::Sqrt(FMath::Max(100.,FMath::Square(.94*Arm)-ArmY*ArmY)),HandC=Way.First+G*FMath::FloorToDouble((HipUp+Trunk*.94+Reach_+7*s-Way.First)/G);
 const double LastRung=Way.First+G*FMath::FloorToDouble((E+4-Way.First)/G),LastFoot=Way.First+G*FMath::FloorToDouble((E-12-Way.First)/G);
 struct FSpot {FVector P,Along,Back;double Id;};
 const auto At=[&](double Right,double Into,double Z){return Way.Foot+X*Right+F*Into+Up*Z;};
 const auto Hand=[&](int32 i,double Z){const double Q=i==HandR?1:-1;FSpot T;
  if(Z>FMath::Min(LastRung,E-10)+.5&&Z<E+12)Z=FMath::Min(LastRung,E-10); // flat on the edge the wrist is higher than on a rung: not before the arm is long enough
  if(Z>=E+12){T.Along=(Way.Thin?F*.75-Up*.65:F+Up*.06-X*Q*.12).GetSafeNormal();T.Back=Way.Thin?(Up*.75+F*.65).GetSafeNormal():Up;T.P=At(Q*(Way.Rungs?20:23*s),Way.Thin?5:11*s,E+1)-T.Along*8.2*s+T.Back*3.2*s;T.Id=1e5;return T;}
  T.Along=(Up*.93+F*(Way.Rungs?.3:.1)-X*Q*.12).GetSafeNormal();T.Back=-(F-T.Along*(F|T.Along)).GetSafeNormal();T.P=At(Way.Rungs?FMath::Clamp(Q*15+Shift*14,-17.5,17.5):Q*19*s,Way.Face,Z)-T.Along*8.2*s+T.Back*3.2*s;T.Id=Z;return T;};
 const auto Foot=[&](int32 i,double Z){const double Q=i==FootR?1:-1;FSpot T;T.Back=Up;T.Along=(F+X*Q*.2).GetSafeNormal();
  if(Z<Way.First-.5){T.P=At(Q*11*s,-34*s,Ank);T.Id=-2;return T;}
  Z=FMath::Min(Z,FMath::Max(Way.First,LastFoot));if(!Way.Rungs){T.Along=(F*.72+Up*.69+X*Q*.15).GetSafeNormal();T.Back=(Up*.72-F*.69).GetSafeNormal();}
  T.P=At(Way.Rungs?FMath::Clamp(Q*11*s+Shift*12,-16.,16.):Q*11*s,Way.Rungs?Front:-10*s,Z+(Way.Rungs?Sole:0));T.Id=Z;return T;};
 // Where limb i is when the body has come to height B. Out: how far it is off its hold, 0 when it holds.
 const auto Gait=[&](int32 i,double B,double& Away){
  const bool IsHand=i<FootL;const int32 P=i==HandR||i==FootL?0:1,j=FMath::FloorToInt32(B/S);const double C=IsHand?HandC:FootC;const auto Spot_=[&](int32 k){const double Z=(k+1)*S+C;return IsHand?Hand(i,Z):Foot(i,Z);};Away=0;
  if((j&1)!=P)return Spot_(j-1);
  const double T=(B/S-j-.06)/.88;FSpot A0=Spot_(j-2),B0=Spot_(j);if(T<=0||A0.Id==B0.Id)return A0;if(T>=1)return B0;
  const double K=Ease(T);Away=FMath::Sin(UE_PI*T);FSpot Q;Q.P=FMath::Lerp(A0.P,B0.P,K)-F*Away*(IsHand?8:13)*s;Q.Along=FMath::Lerp(A0.Along,B0.Along,K).GetSafeNormal();Q.Back=FMath::Lerp(A0.Back,B0.Back,K).GetSafeNormal();Q.Id=-1;return Q;};
 // ---- hips, back and head
 const double Beat=FMath::Sin(UE_PI*b/S)*(1-m),Over=Ease(u),End=A.Low?24*s:Leg*.965+Ank,Pitch=FMath::Lerp(FMath::Lerp(Lean,58.,m),A.Low?74.:10.,Ease((u-.3)/.65)),Floor=Way.Floor<E-25?FMath::Max(Way.Floor,Real):E;
 auto Out=MakeShared<FBeastPose,ESPMode::ThreadSafe>();FBeastPose& P=*Out;
 P.Hip=At(FMath::Lerp(Beat*3*s+Shift*16*(1-m),Aside,Over),FMath::Lerp(HipY,Y,Over),FMath::Lerp(b+HipUp,Floor+End,Ease((u-.17)/.75)));
 const double Yaw=F.Rotation().Yaw;const FVector Hip_=P.Hip;const auto Bend=[&](double More,double Sink){const double V=FMath::Max(Pitch,FMath::Min(Pitch+More,80.));P.Hip=Hip_-Up*Sink;P.HipQ=FQuat(FRotator(-V*.6,Yaw+Beat*4,Beat*3));P.ChestQ=FQuat(FRotator(-V,Yaw-Beat*9,-Beat*4));P.Chest=P.Hip+(P.HipQ.GetAxisZ()*.45+P.ChestQ.GetAxisZ()*.55).GetSafeNormal()*Trunk;};Bend(0,0);
 // A hand that holds lower than the arm comes down to: he bends over for it, as far as it takes, and then goes down in the knees. A low wall needs that.
 const double Free=Ease((u-.17)/.35);if(Free<1){const auto Short=[&]{double Most=0;for(int32 i:{HandL,HandR})if(!(A.Limbs&(i==HandR?RightArm:LeftArm))){double Away=0;const FVector Root=P.Chest+P.ChestQ.GetAxisY()*(i==HandR?17:-17)*s,T=Gait(i,b,Away).P;if(T.Z<Root.Z)Most=FMath::Max(Most,FVector::Dist(Root,T)-.97*Arm);}return Most;};
  double More=0,Sink=0;while(Short()>0&&More<60)Bend(More+=1.5,0);while(Short()>0&&Sink<32*s)Bend(More,Sink+=1);if(More>0)Bend(More*(1-Free),Sink*(1-Free));}
 {const FVector Neck=P.Chest+P.ChestQ.GetAxisZ()*6*s;FRotator L=(A.Look.IsZero()?F+Up*.7:A.Look-Neck).Rotation();L.Yaw=Yaw+FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw,L.Yaw),-50.,50.);L.Pitch=FMath::Clamp(L.Pitch,-12.,FMath::Lerp(52.,20.,m));L.Roll=0;P.Head=FQuat(L);P.Skull=Neck+(P.ChestQ.GetAxisZ()*.5+Up*.8).GetSafeNormal()*18*s-F*3*s;P.Jaw=A.Jaw;}
 // ---- hands
 Holds=0;const auto Give=[&](int32 i,const FSpot& T){P.Tip[i]=T.P;P.Along[i]=T.Along;P.Up[i]=T.Back;};
 for(int32 i:{HandL,HandR}){
  const double Q=i==HandR?1:-1;const FVector Root=P.Chest+P.ChestQ.GetAxisY()*Q*17*s;double Away=0;FSpot T=Gait(i,b,Away);bool Held=Away<=0;
  FSpot Hang;Hang.Along=(F*.45-Up*.9).GetSafeNormal();Hang.Back=(X*Q+F*.2).GetSafeNormal();Hang.P=Root+X*Q*9*s+F*(A.Low?34:20)*s-Up*FMath::Min(A.Low?30*s:.78*Arm,FMath::Max(12*s,Root.Z-Way.Foot.Z-Floor-6*s));Hang.Id=-1;
  if(A.Limbs&(i==HandR?RightArm:LeftArm)){T=Hang;T.P=Root+X*Q*5*s-Up*.96*Arm;T.Along=-Up;Held=false;}
  else if(Free>0){T.P=FMath::Lerp(T.P,Hang.P,Free);T.Along=FMath::Lerp(T.Along,Hang.Along,Free).GetSafeNormal();T.Back=FMath::Lerp(T.Back,Hang.Back,Free).GetSafeNormal();Held=false;}
  Give(i,T);P.Pole[i]=(X*Q*(.75+.1*m)-F*(.3+.4*m)+Up*(-.75+.9*m*(1-Free))).GetSafeNormal();if(Held){Holds|=1<<i;Spot[i]=T.Id;}else Spot[i]=-1;
 }
 // ---- feet. At the top the one that is on its way comes up on the edge, the knee before the chest. The other one pushes until the body is over and follows.
 const double Turn=FMath::Max(0.,E-Lag*Ease((Span-30*s)/Span)-30*s);const int32 Step_=FMath::FloorToInt32(Turn/S);const int32 Knee=(Step_&1)?FootR:FootL;const double Last=FMath::Min(b,(Step_+1)*S-.01),Past=u>=1?Y-Way.End:0;
 for(int32 i:{FootL,FootR}){
  const double Q=i==FootR?1:-1;double Away=0;FSpot T=Gait(i,Last,Away);bool Held=Away<=0;FSpot Flat;Flat.Along=(F+X*Q*.16).GetSafeNormal();Flat.Back=Up;Flat.Id=2e5;double Knee_=0;
  const double Back_=A.Low?-52*s:0;const auto Move=[&](const FVector& To,double K,double High){ // up first and then across, so no foot goes through the edge
   const double KZ=Ease(K*1.7),KY=Ease((K-.22)/.78);const FVector D=To-T.P;T.P+=Up*(D.Z*KZ+High*FMath::Sin(UE_PI*FMath::Clamp(K,0.,1.)))+(D-Up*D.Z)*KY;T.Along=FMath::Lerp(T.Along,Flat.Along,Ease(K)).GetSafeNormal();T.Back=FMath::Lerp(T.Back,Flat.Back,Ease(K)).GetSafeNormal();T.Id=Flat.Id;};
  if(A.Limbs&Legless){const FVector Root=P.Hip+X*Q*9*s;T.P=Root+(-Up*(1-Over)-F*(.12+Over)).GetSafeNormal()*.95*Leg;T.P.Z=FMath::Max(T.P.Z,u>.5?Way.Foot.Z+Floor+6*s:T.P.Z);T.Along=(F*(1-Over)-Up*.5-F*Over*.6).GetSafeNormal();T.Back=(Up*(1-Over)+F*.4).GetSafeNormal();Held=false;}
  else if(i==Knee){const double K=Ease((Up_-E+50*s)/(46*s)),K2=(u-.7)/.3;if(K>0){Move(At(Q*8*s,Way.Thin?-6*s:3*s,E+Ank),K,0);Held=K>=1&&K2<=0;Knee_=K*(1-Over);}if(K2>0){Move(At(Way.Aside+Q*11*s,Way.End+6*s+Back_+Past,Floor+Ank),K2,9*s);Held=false;}}
  else if(const double K=(u-.13)/.5;K>0){Move(At(Way.Aside+Q*11*s,Way.End-16*s+Back_+Past,Floor+Ank),K,12*s);Held=K>=1&&u<1;}
  // Pushed up as far as the leg goes: the toes come off and it follows.
  if(m>0&&!(A.Limbs&Legless)){const FVector Root=P.Hip+P.HipQ.GetAxisY()*Q*9*s,Out_=T.P-Root;if(Out_.Size()>.985*Leg){T.P=Root+Out_.GetSafeNormal()*.985*Leg;if(Out_.Size()>.985*Leg+1.5){Held=false;T.Along=FMath::Lerp(T.Along,-Up,FMath::Min(.5,(Out_.Size()-.985*Leg)/(30*s))).GetSafeNormal();}}}
  Give(i,T);P.Toe[i-FootL]=T.Along;P.Pole[i]=(F*.85+X*Q*((Way.Rungs?.75:.5)-(Way.Rungs?.57:.32)*Knee_)+Up*(.15+.4*Knee_)).GetSafeNormal();if(Held){Holds|=1<<i;Spot[i]=T.Id;}else Spot[i]=-1;
 }
 for(int32 i=0;i<BeastLimbs;i++)Tip[i]=P.Tip[i];
 P.On=On>=1?1.f:float(Ease(On));Kept=P;Left=A.Feet;Loose=true;return Out;
}
// Players climb with a movement of their own, the partner and the families fly up by hand; both arrive at every guest as a movement mode.
bool ClimbPerson(ACharacter* C,USkeletalMeshComponent* Mesh,const FVector& Look,float D){
 static TMap<TWeakObjectPtr<ACharacter>,TSharedPtr<FClimber>> All;auto Anim=Mesh?Cast<UInfectedAnim>(Mesh->GetAnimInstance()):nullptr;const auto Rig=Mesh?FRig::For(Mesh->GetSkeletalMeshAsset()):nullptr;if(!Anim||!Rig||D<=0)return false;
 const auto Mode=C->GetCharacterMovement()->MovementMode;const bool Up=(Mode==MOVE_Custom||Mode==MOVE_Flying)&&ClimbOn();auto Found=All.Find(C);if(!Up&&!Found)return false;
 FClimbAsk Q;Q.Field=C->GetWorld()->GetGameState<AField>();Q.Self=C;Q.Feet=(C->GetMesh()?C->GetMesh()->GetComponentLocation():C->GetActorLocation()-FVector(0,0,C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));Q.Look=Look;Q.D=D;Q.Jaw=0;Q.Live=Up;
 if(!Found){for(auto It=All.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();auto New=MakeShared<FClimber>();if(!New->Find(Q))return false;Found=&All.Add(C,New);}
 FClimber& K=**Found;K.On=FMath::Clamp(K.On+(Up?D/.18f:-D/.22f),0.f,1.f);if(K.On<=0){All.Remove(C);Anim->Want.Beast.Reset();return false;}
 Anim->Want.Beast=K.Step(Q,*Rig,Mesh->GetComponentScale().X);Anim->Want.Plant=false;return true;
}
}
