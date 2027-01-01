// The camera of a cutscene, the light on the faces and in the room. Included by Cinema.cpp after CinemaStage.inl.
namespace Cine {
constexpr float Broad=16/9.f;
static float FovOf(float Mm){return FMath::RadiansToDegrees(2*FMath::Atan(18.f/FMath::Max(8.f,Mm)));} // across, on a film frame of 36 by 20
static double HalfTall(float Fov){return FMath::Tan(FMath::DegreesToRadians(Fov*.5))/Broad;}
static FVector HeadOf(FPlay& S,uint8 Who){const auto B=S.Body(Who);return B?S.Part(*B,EPart::Eyes,FVector::ZeroVector):FPlay::Fixed(S.Sheet.Base)+FVector(0,0,160);}
// Which way a face will point a moment from now: a cut made while somebody turns stands where the face arrives, not behind it.
static float FacingOf(FPlay& S,uint8 Who){
 const auto B=S.Body(Who);if(!B)return S.Sheet.Base.Yaw;const auto& A=*B->A;const auto Then=S.StepAt(A,LastAt(A.Steps,S.T+.3f),S.T+1.5f);const float Yaw=B->Rig?Then.Yaw:B->At.Yaw;float Off=FRotator::NormalizeAxis(float(B->Gaze.Rotation().Yaw)-B->At.Yaw),Look=B->Look;
 if(const int32 g=LastAt(A.Gazes,S.T+.3f);g>=0){const auto& G=A.Gazes[g];Look=G.Ahead?0:G.Head;if(!G.Ahead){const FVector D=S.At(G.What)-(Then.P+FVector(0,0,160));Off=D.SizeSquared2D()>100?FRotator::NormalizeAxis(float(D.Rotation().Yaw)+G.Right-Yaw):0;}}
 return Yaw+.6f*FMath::Clamp(Off,-70.f,70.f)*Look;
}
// The eyes of the player as they are in play, breath and all, so that the last picture of a scene is the first one of the game.
static FView EyesOfRunner(const ARunner* R){
 FView V;const float Weight=R->FullMotion?1.f:.3f,Breath=R->GetWorld()->GetTimeSeconds();const FRotator Aim=R->GetControlRotation();V.P=R->GetActorLocation()+FVector(0,0,72+.35*FMath::Sin(Breath*1.6)*Weight);
 V.Q=FRotator(FRotator::NormalizeAxis(Aim.Pitch)+.22*FMath::Sin(Breath*1.6+.8)*Weight,Aim.Yaw+.16*FMath::Sin(Breath*.9)*Weight,.25*FMath::Sin(Breath*.7)*Weight).Quaternion();V.Fov=R->ViewFov(0);V.Film=0;V.Focus=600;V.Stop=5.6f;return V;
}
static FView EyesOfActor(FPlay& S){ // in the head of the one we play
 const auto R=S.Mine.Get();FView V=R?EyesOfRunner(R):S.View;const auto B=S.Body(S.Me);if(!B)return V;V.P=HeadOf(S,S.Me);FRotator Q=(B->EyeAt-V.P).Rotation();Q.Pitch=FMath::Clamp(Q.Pitch,-52.,45.);
 const FQuat Want=Q.Quaternion();S.Aim=S.Jumped?Want:FQuat::Slerp(Want,S.Aim,FMath::Exp(-6.5f*S.HandsAt));V.Q=S.Aim;V.Film=0;return V;
}
static bool Blocked(FPlay& S,const FVector& From,const FVector& To,double Radius,double& Free){
 FHitResult H;FCollisionQueryParams Q(NAME_None,false);FCollisionObjectQueryParams O(ECC_WorldStatic);O.AddObjectTypesToQuery(ECC_WorldDynamic);const double Long=FVector::Dist(From,To);Free=Long;
 if(!S.World->SweepSingleByObjectType(H,From,To,FQuat::Identity,O,FCollisionShape::MakeSphere(Radius),Q))return false;if(H.bStartPenetrating){Free=0;return true;}Free=FMath::Max(0.,H.Distance-3);return true;
}
static void Clear(FPlay& S,FVector& P,const FVector& Safe){for(const double Wide:{7.,2.5}){double Free;if(!Blocked(S,Safe,P,Wide,Free))return;if(Free>1){P=Safe+(P-Safe).GetSafeNormal()*Free;return;}}} // a head can be close to a wall itself: then with a thinner feeler // out of walls it would brush on its way
// Someone's head or chest between the camera and the one it looks at.
static bool InWay(FPlay& S,const FVector& From,const FVector& To,uint8 A,uint8 B){for(auto& O:S.Bodies)if(O->A->Id!=A&&O->A->Id!=B&&O->Shown&&O->Rig){const FVector H=HeadOf(S,O->A->Id);if(FVector::DistSquared(H,From)<FMath::Square(46.)||FMath::PointDistToSegment(H,From,To)<20||FMath::PointDistToSegment(H-FVector(0,0,40),From,To)<24)return true;}return false;}
static float Closer(float Fov,double Was,double Is){return FMath::Min(82.f,float(2*FMath::RadiansToDegrees(FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Fov*.5))*Was/Is))));} // the same size in the frame from nearer by
// Where a camera has to stand for a shot, and what it looks at.
static void Place(FPlay& S,const FShot& Q,float Time,FMount& M){
 const auto& Sheet=S.Sheet;const double Tall=Q.Tall*1.12; // the black bars take a part of the height
 M.Set=true;M.Fov=FovOf(Q.Mm);
 if(Q.Kind==FShot::Free){
  const FVector To=S.At(Q.To),From=S.At(Q.From);M.Aim=M.Head=To;M.Off=FVector::ZeroVector;if(Q.Tall<=0){M.P=From;M.Dist=float(FVector::Dist(From,To));M.Yaw=float((To-From).Rotation().Yaw);return;}
  M.Dist=float(Tall*.5/HalfTall(M.Fov));FVector D=(From-To).GetSafeNormal(1e-3,FVector::ForwardVector);D.Z=FMath::Clamp(D.Z,-.75,.8);D.Normalize();double Free;if(Blocked(S,To+D*9,To+D*M.Dist,5,Free)&&Free>8){const float Was=M.Dist;M.Dist=float(Free+9);M.Fov=Closer(M.Fov,Was,M.Dist);}
  M.P=To+D*M.Dist;M.Yaw=float((-D).Rotation().Yaw);return;
 }
 const int32 a=LastAt(Sheet.Axes,Time);int32 Side=a>=0?Sheet.Axes[a].Side:1;if(Q.Crossed)Side=-Side;const FVector A=a>=0?HeadOf(S,Sheet.Axes[a].A):FVector::ZeroVector,B=a>=0?HeadOf(S,Sheet.Axes[a].B):FVector::ForwardVector;
 const FVector Right_=FRotationMatrix(FRotator(0,(B-A).Rotation().Yaw,0)).GetUnitAxis(EAxis::Y)*Side;const FVector H=HeadOf(S,Q.Who);const float Face=FacingOf(S,Q.Who);M.Head=H;
 if(Q.Kind==FShot::Shoulder){
  const FVector W=HeadOf(S,Q.With);
  if(Q.With==Q.Who||!Q.Who){
   const FRotator R(0,Face,0);const FVector F=R.Vector(),L=FRotationMatrix(R).GetUnitAxis(EAxis::Y);double Best=-1;const float Kept=M.Keep;for(const double s:{1.,-1.}){const double Hand_=s*((L|Right_)>=0?1:-1);const FVector P=W-F*(Q.Tall*.88)+L*36*Hand_+FVector(0,0,9+Q.Height);double Free;const bool Hit=Blocked(S,W,P,11,Free);const double Worth=Free+(Kept==0?(s>0?25:0):Hand_*Kept>0?60:0);if(Worth>Best){Best=Worth;M.Keep=float(Hand_);M.P=Hit?W+(P-W).GetSafeNormal()*FMath::Max(16.,Free):P;}} // one shot, one shoulder
   const auto Me=S.Body(Q.With);const FVector See=Me?Me->EyeAt:W+F*400;M.Aim=FMath::Lerp(W+F*420+FVector(0,0,-6),See,.55);M.Head=W;M.Dist=float(FVector::Dist(M.P,W));M.Off=FVector::ZeroVector;M.Yaw=Face;return;}
  const FVector D=(W-H).GetSafeNormal2D(),L=FVector(-D.Y,D.X,0)*((FVector(-D.Y,D.X,0)|Right_)>=0?1:-1);const double Dist=FMath::Max(Tall*.5/HalfTall(M.Fov),FVector::Dist2D(W,H)+46);M.P=H+D*Dist+L*(29+.12*Dist)+FVector(0,0,(W.Z-H.Z)*.55+7+Q.Height);
  double Free;if(Blocked(S,W+L*26,M.P,9,Free))M.P=W+L*26+(M.P-W-L*26).GetSafeNormal()*FMath::Max(10.,Free);M.Aim=H-L*5-FVector(0,0,Q.Tall*.14);M.Dist=float(FVector::Dist(M.P,H));M.Fov=FMath::Min(80.f,float(2*FMath::RadiansToDegrees(FMath::Atan(Tall*.5*Broad/M.Dist))));M.Yaw=Face;return;
 }
 FVector Mid=H;double Need=Tall*.5/HalfTall(M.Fov);const auto From=[&](double Yaw){return FRotator(0,Yaw,0).Vector();};
 TArray<FVector,TInlineAllocator<6>> Ways;
 if(Q.Kind==FShot::Pair){
  const FVector W=HeadOf(S,Q.With);Mid=(H+W)*.5;Mid.Z=FMath::Max(H.Z,W.Z)*.6+FMath::Min(H.Z,W.Z)*.4;const double Line=(W-H).Rotation().Yaw,Apart=FVector::Dist2D(W,H);const int32 s=a>=0&&(FRotationMatrix(FRotator(0,Line,0)).GetUnitAxis(EAxis::Y)|Right_)<0?-1:1;
  for(const float K:{1.f,.8f,1.2f,.6f,1.4f})Ways.Add(From(Line+s*Q.Angle*K));const double Q_=FMath::DegreesToRadians(Q.Angle);Need=FMath::Max(Need,(Apart*FMath::Abs(FMath::Sin(Q_))+58)*.5/(HalfTall(M.Fov)*Broad)+Apart*.5*FMath::Abs(FMath::Cos(Q_)));
 }else{
  const float s=(From(Face+Q.Angle)|Right_)>=(From(Face-Q.Angle)|Right_)?1.f:-1.f;for(const float K:{1.f,.75f,1.25f,.5f,1.5f})Ways.Add(From(Face+s*Q.Angle*K));Ways.Add(From(Face-s*Q.Angle));
 }
 // The first direction with room for it, or the one with the most.
 FVector Going=FVector::ZeroVector;if(Q.Goes)if(const auto G=S.Body(Q.Who)){Going=S.StepAt(*G->A,LastAt(G->A->Steps,S.T+.3f),S.T+4).P-G->At.P;Going.Z=0;} // who walks along with somebody needs room at the other end too
 double Best=-1;FVector D=Ways[0];for(const auto& W:Ways){const FVector P=Mid+W*Need+FVector(0,0,Q.Height);double Free,There;Blocked(S,Mid+W*12,P,10,Free);if(Going.SizeSquared()>100){Blocked(S,Mid+Going+W*12,P+Going,10,There);Free=FMath::Min(Free,There);}Free+=12;bool Full=InWay(S,P,Mid,Q.Who,Q.With);if(Going.SizeSquared()>100)for(int32 k=1;k<=4&&!Full;k++)Full=InWay(S,P+Going*(k*.25),Mid+Going*(k*.25),Q.Who,Q.With);if(Full)Free*=.6;if(Free>Best*1.08){Best=Free;D=W;}if(Free>=Need-1)break;}
 M.Dist=float(FMath::Clamp(Best,34.,FMath::Max(35.,Need)));if(M.Dist<Need-1)M.Fov=Closer(M.Fov,Need,M.Dist);
 M.Head=Mid;M.P=Mid+D*M.Dist+FVector(0,0,Q.Height*M.Dist/Need);M.Yaw=Face;
 // Eyes on the upper third, and room in front of the nose.
 const FVector Across(-D.Y,D.X,0);const double Room=Q.Kind==FShot::Pair?0:(From(Face)|Across)*Q.Tall*.17;M.Off=Across*Room-FVector(0,0,Q.Tall*FMath::GetMappedRangeValueClamped(FVector2D(30,220),FVector2D(.09,.33),double(Q.Tall)));M.Aim=Mid+M.Off;
}
// A shot as it is now: the mount, the small life in it, and the eye that follows.
static FView Look(FPlay& S,int32 i,float D){
 const auto& Cut=S.Sheet.Cuts[i];const auto& Q=Cut.To;auto& M=S.Mounts[i];const bool Coming=Cut.Kind==FScene::MoveTo||Cut.Kind==FScene::OutOf;const float Since=S.T-Cut.T,Still=Coming?FMath::Max(0.f,Since-Cut.Len):Since;
 const bool Own=Q.Kind==FShot::Shoulder&&(Q.With==Q.Who||!Q.Who);
 if(!M.Set||(Coming&&Since<Cut.Len*.8f)){FMount N;if(!S.Jumped)N.Keep=M.Keep;Place(S,Q,S.T,N);if(M.Set&&!S.Jumped){const float R=FMath::Exp(-5*D);N.P=FMath::Lerp(N.P,M.P,double(R));N.Fov=FMath::Lerp(N.Fov,M.Fov,R);}else S.Track=N.Aim;M=N;if(const auto G=S.Body(Q.Who))M.Stood=G->At.P;}
 FView V;V.P=M.P;V.Fov=M.Fov;V.Stop=Q.Stop;FVector Aim=M.Aim;
 if(Q.Kind==FShot::Free){Aim=S.At(Q.To);V.P=Q.Tall<=0?S.At(Q.From):M.P+(Aim-M.Head);}
 else if(Own){FMount N;if(!S.Jumped)N.Keep=M.Keep;Place(S,Q,S.T,N);M.Keep=N.Keep;const double R=S.Jumped?0:FMath::Exp(-6*D);
  // Round the head when he turns, never through it.
  const FVector X=M.P-M.Head,Y=N.P-N.Head;const double Ya=Y.Rotation().Yaw,Turn=Ya+FRotator::NormalizeAxis(X.Rotation().Yaw-Ya)*R;M.Head=FMath::Lerp(N.Head,M.Head,double(FMath::Exp(-14*D))*(S.Jumped?0:1));M.P=M.Head+FRotator(0,Turn,0).Vector()*FMath::Lerp(Y.Size2D(),X.Size2D(),R)+FVector(0,0,FMath::Lerp(Y.Z,X.Z,R));Clear(S,M.P,M.Head);M.Aim=FMath::Lerp(N.Aim,M.Aim,R);V.P=M.P;Aim=M.Aim;}
 else{const FVector H=Q.Kind==FShot::Pair?FVector((HeadOf(S,Q.Who)+HeadOf(S,Q.With))*.5):HeadOf(S,Q.Who);FVector Off=H-M.Head;if(Q.Kind==FShot::Pair)Off.Z=0;Aim=M.Aim+Off;if(Q.Goes){ // along with the feet, not with every nod and reach of the head
   const auto G=S.Body(Q.Who);const FVector Went=G?G->At.P-M.Stood:Off;V.P=M.P+FVector(Went.X,Went.Y,Went.Z*.5);Clear(S,V.P,G?FVector(G->At.P.X,G->At.P.Y,H.Z-8):H);}}
 const float Lazy=Q.Tall>0&&Q.Tall<60?4.2f:3.2f;S.Track=S.Jumped?Aim:FMath::Lerp(Aim,S.Track,double(FMath::Exp(-Lazy*D)));if(FVector::Dist(S.Track,Aim)>60&&!Coming)S.Track=Aim+(S.Track-Aim).GetClampedToMaxSize(60);
 const FVector Fwd=(S.Track-V.P).GetSafeNormal();if(Q.Push!=0&&!S.Calm)V.P+=Fwd*FMath::Clamp(double(Q.Push)*Still,-.35*M.Dist,.28*M.Dist);
 if(Q.Swing!=0){const FVector C=M.Head;V.P=C+FRotator(0,Q.Swing*Still,0).RotateVector(V.P-C);}
 V.Q=(S.Track-V.P).Rotation().Quaternion();if(Q.Tilt!=0)V.Q=V.Q*FQuat(FRotator(0,0,Q.Tilt));
 // focus: on the eyes of the one we look at, or on what the scene says
 const int32 p=LastAt(S.Sheet.Pulls,S.T);const auto Plane=[&](const FVector& P){return float(FMath::Max(12.,(P-V.P)|V.Q.GetForwardVector()));};float F=Plane(Q.HasSharp?S.At(Q.Sharp):Q.Kind==FShot::Free?S.At(Q.To):Own?M.Aim:HeadOf(S,Q.Who));
 if(p>=0&&S.Sheet.Pulls[p].T>=Cut.T-.01f)F=FMath::Lerp(F,Plane(S.At(S.Sheet.Pulls[p].To)),Soft((S.T-S.Sheet.Pulls[p].T)/S.Sheet.Pulls[p].Len));V.Focus=F;return V;
}
static float Eased(float K,EEase E){K=FMath::Clamp(K,0.f,1.f);switch(E){case EEase::Linear:return K;case EEase::Out:return 1-FMath::Square(1-K);case EEase::In:return K*K;case EEase::Snap:return 1-FMath::Pow(1-K,5);default:return K*K*K*(K*(6*K-15)+10);}}
static FVector Curve(const FVector& A,const FVector& B,const FVector& C,const FVector& E,double K){const double J=1-K;return A*(J*J*J)+B*(3*J*J*K)+C*(3*J*K*K)+E*(K*K*K);}
static FView Between(const FView& A,const FView& B,float K,float Turn){FView V;V.P=FMath::Lerp(A.P,B.P,double(K));V.Q=FQuat::Slerp(A.Q,B.Q,Turn);V.Fov=FMath::Lerp(A.Fov,B.Fov,K);V.Focus=1/FMath::Lerp(1/FMath::Max(10.f,A.Focus),1/FMath::Max(10.f,B.Focus),K);V.Stop=FMath::Lerp(A.Stop,B.Stop,K);V.Film=FMath::Lerp(A.Film,B.Film,K);return V;}
static void Film(FPlay& S,float D){
 S.HandsAt=D;const auto& Cuts=S.Sheet.Cuts;const int32 i=LastAt(Cuts,S.T);S.Mounts.SetNum(Cuts.Num());if(i<0){S.View=EyesOfActor(S);return;}
 const auto& Cut=Cuts[i];const bool New=i!=S.CutNow;if(S.Jumped)for(auto& M:S.Mounts)M.Set=false;if(New){S.CutFrom=S.View;S.CutNow=i;}
 const bool Under=New&&!S.Jumped&&i>0&&Cut.Kind!=FScene::CutTo&&Cuts[i-1].Kind==FScene::CutTo&&Cut.T-Cuts[i-1].T<.05f;if(Under)S.CutFrom=Look(S,i-1,D); // a cut with a move at the same moment: the move begins at the cut's picture, which would never be seen otherwise
 const float K=Cut.Len>0?(S.T-Cut.T)/Cut.Len:1;FView V;bool Shift=Under;const auto Me=S.Body(S.Me);
 switch(Cut.Kind){
 case FScene::InEyes:V=EyesOfActor(S);if(S.Mine.IsValid()&&!S.Jumped&&K<1&&!S.Apart){V=Between(S.CutFrom,V,Soft(K*1.15f),Soft(K*1.05f));V.Film=0;}break;
 case FScene::CutTo:V=Look(S,i,D);Shift=New;break;
 case FScene::MoveTo:{V=Look(S,i,D);if(K<1&&!S.Jumped){const float E=Eased(K,Cut.Ease);const FView A=S.CutFrom,B=V;V=Between(A,B,E,E);const auto& Q=Cut.To;if(Q.Kind==FShot::Size||Q.Kind==FShot::Pair){ // round the one we look at, not through
    const FVector H=S.Mounts[i].Head,X=A.P-H,Y=B.P-H;if(X.Size2D()>20&&Y.Size2D()>20){const double Ya=X.Rotation().Yaw,Yb=Ya+FRotator::NormalizeAxis(Y.Rotation().Yaw-Ya),R=FMath::Lerp(X.Size2D(),Y.Size2D(),double(E));V.P=H+FRotator(0,FMath::Lerp(Ya,Yb,double(E)),0).Vector()*R+FVector(0,0,FMath::Lerp(X.Z,Y.Z,double(E)));Clear(S,V.P,H);}}}break;}
 case FScene::OutOf:{
  const FView B=Look(S,i,D),A=EyesOfActor(S);if(K>=1||!Me||S.Jumped){V=B;Shift=!Me&&New;break;}
  // Sideways past the temple, still looking at the hand, then round. The head comes into the picture only when we are clear of it.
  const float E=Eased(K,EEase::Smooth);const FVector F=FRotator(0,Me->At.Yaw,0).Vector(),R(-F.Y,F.X,0);const double s=((B.P-A.P)|R)>=0?1:-1;V=Between(A,B,E,Soft((K-.16f)/.74f));V.P=Curve(A.P,A.P+R*s*44+F*4+FVector(0,0,3),B.P+(A.P+R*s*70-B.P)*.45,B.P,E);
  const FVector See=FMath::Lerp(A.P+A.Q.GetForwardVector()*70,S.Track,double(Soft(K*1.2f)));V.Q=FQuat::Slerp(V.Q,(See-V.P).Rotation().Quaternion(),.75f*FMath::Sin(UE_PI*Soft(K))); // the look stays on what he does
  Clear(S,V.P,A.P);break;}
 case FScene::BackIn:{
  const auto R=S.Mine.Get();const FView B=R?EyesOfRunner(R):EyesOfActor(S);if(!Me||K>=1){V=B;break;}
  // Round him at arm's length while the look turns to where he looks, and only then in from the side: by that time his head is beside the lens and not before it, so nobody sees him go (Clear).
  const FVector H=HeadOf(S,S.Me),F=FRotator(0,Me->At.Yaw,0).Vector(),L(-F.Y,F.X,0),From_=S.CutFrom.P-H;const auto Beside=[&](double s){return H+L*s*66-F*10+FVector(0,0,3);};
  if(New||S.InSide==0){const auto Room=[&](double s){double Free=66;const FVector P=Beside(s);if(!Blocked(S,H,P,7,Free))Free=66;for(const auto& O:S.Bodies)if(O->A->Id!=S.Me&&O->Shown&&O->Rig)Free=FMath::Min(Free,FVector::Dist(HeadOf(S,O->A->Id),P)+6);return FMath::Min(Free,58.);};const double s=(From_|L)>=0?1:-1;S.InSide=Room(-s)>Room(s)+8?-float(s):float(s);S.Tight=float(FMath::Clamp((58-Room(S.InSide))/10,0.,1.));}
  const double s=S.InSide,Turn=Soft(K/.68f),In=Soft((K-.5f)/.5f);V=Between(S.CutFrom,B,Eased(K,EEase::Smooth),float(Turn));
  const FVector X=Beside(s)-H;const double Ya=From_.Rotation().Yaw;double Round_=FRotator::NormalizeAxis(X.Rotation().Yaw-Ya);if(FMath::Abs(Round_)>170)Round_=FMath::Abs(Round_)*s;
  const FVector Way=H+FRotator(0,Ya+Round_*Turn,0).Vector()*FMath::Lerp(From_.Size2D(),X.Size2D(),Turn)+FVector(0,0,FMath::Lerp(From_.Z,X.Z,Turn));V.P=FMath::Lerp(Way,B.P,In);
  {const FRotator O=S.CutFrom.Q.Rotator(),N=B.Q.Rotator();double Y=FRotator::NormalizeAxis(N.Yaw-O.Yaw);if(FMath::Abs(Y)>140&&Y*s<0)Y+=360*s;Y=Y*Turn+s*32*S.Tight*FMath::Sin(UE_PI*FMath::Min(.5f,float(Soft(K*1.15f))))*(1-Soft((K-.8f)/.2f)); /* no room beside him: the look leans away from him while it passes, and comes back only when he is hidden (Clear) */if(Me->Close)S.Tight*=FMath::Exp(-7*D);V.Q=FRotator(FMath::Lerp(O.Pitch,N.Pitch,Turn),O.Yaw+Y,FMath::Lerp(O.Roll,N.Roll,Turn)).Quaternion();} // with the way round him, never against it
  // and round everybody else, 60 cm from his eyes; nearer only as far as the shot before began nearer or the eyes themselves are nearer
  for(const auto& O:S.Bodies)if(O->A->Id!=S.Me&&O->Shown&&O->Rig){const FVector At=HeadOf(S,O->A->Id)-FVector(0,0,3),Off=V.P-At;const auto Less=[&](const FVector& P_){return FMath::Max(0.,60-FVector::Dist(P_,At));};const double Keep=60-Less(S.CutFrom.P)*(1-Soft(K/.25f))-Less(B.P)*Soft((K-.75f)/.25f);if(const double Gap=Off.Size();Gap<Keep&&Gap>.1)V.P=At+(Off.Size2D()>4?FVector(Off.X,Off.Y,Off.Z*.5).GetSafeNormal():FVector(L*s))*Keep;}
  Clear(S,V.P,H+FVector(0,0,2));break;}
 }
 // the operator's hands
 const float Told=Cut.To.Unsteady>=0?Cut.To.Unsteady:Val(S.Sheet.Unsteady,S.T,.3f,&FScene::FKey::V),Much=Told*(S.Calm?.25f:1)*FMath::Clamp(V.Film*1.2f,0.f,1.f);if(Much>0){const float X=S.T,Long=FMath::Clamp(V.Fov/54.f,.35f,1.2f);const auto N=[&](float C,float R){return FMath::PerlinNoise1D(X*R+C*31.7f)+.35f*FMath::PerlinNoise1D(X*R*3.1f+C*11.3f);};
  V.P+=V.Q.RotateVector(FVector(N(1,.45f)*.6,N(2,.5f)*1.1,N(3,.55f)*1.1))*Much;V.Q=V.Q*FRotator(N(4,.6f)*.62f*Much*Long,N(5,.55f)*.75f*Much*Long,N(6,.4f)*.4f*Much*Long).Quaternion();}
 // shakes
 for(const auto& Q:S.Sheet.Cues)if(Q.Kind==FScene::CueShake&&Q.T<=S.T&&S.T-Q.T<1.6f){const float A=Q.V*FMath::Exp(-(S.T-Q.T)*4)*(Q.W>.5f?float(FMath::Clamp(500/FMath::Max(100.,FVector::Dist(S.At(Q.At),V.P)),0.,1.)):1)*(S.Calm?.3f:1);const float X=(S.T-Q.T)*23;V.Q=V.Q*FRotator(FMath::PerlinNoise1D(X+3)*4*A,FMath::PerlinNoise1D(X+9)*4*A,FMath::PerlinNoise1D(X+17)*5*A).Quaternion();V.P+=V.Q.RotateVector(FVector(0,FMath::PerlinNoise1D(X+23),FMath::PerlinNoise1D(X+31)))*6*A;}
 S.View=V;
 // our own head: seen from outside only, and it comes and goes when nobody looks at it
 if(Me){const FVector To=HeadOf(S,S.Me)-V.P;const double Gap=To.Size();const bool Out=(To.GetSafeNormal()|V.Q.GetForwardVector())<FMath::Cos(FMath::DegreesToRadians(V.Fov*.62));if(Cut.Kind==FScene::InEyes||Gap<12)S.HeadOff=true;else if(Gap>50||S.Jumped||Shift)S.HeadOff=Gap<26;else if(Out)S.HeadOff=Gap<26;}else S.HeadOff=false;
 if(Shift&&S.Mine.IsValid())if(auto PC=Cast<APlayerController>(S.Mine->GetController()))if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
}
// ---------------------------------------------------------------- light
template<class K> static K* Lamp_(FPlay& S,float Radius,float Size){auto L=NewObject<K>(S.C);L->SetMobility(EComponentMobility::Movable);L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(0);L->SetAttenuationRadius(Radius);L->SetSourceRadius(Size);L->SetSoftSourceRadius(Size*.6f);L->SetUseTemperature(true);L->SetCastShadows(false);L->SetVolumetricScatteringIntensity(0);L->RegisterComponent();return L;}
static USpotLightComponent* Spot(FPlay& S,float Radius,float Cone,float Size){auto L=Lamp_<USpotLightComponent>(S,Radius,Size);L->SetOuterConeAngle(Cone);L->SetInnerConeAngle(Cone*.35f);return L;}
static void Shine(ULightComponent* L,float Power,float Tone){const bool On=Power>.002f;if(L->IsVisible()!=On)L->SetVisibility(On);if(!On)return;L->SetIntensity(Power);L->SetTemperature(Tone);}
static void Lights(FPlay& S,float D){
 const auto& Sheet=S.Sheet;static float Scale=0;if(Scale<=0){Scale=1;FParse::Value(FCommandLine::Get(),TEXT("FaceLight="),Scale);}
 // The faces. A lamp stays where it was hung while a head turns; it only drifts after somebody who turns round.
 for(auto& B:S.Bodies){
  int32 k=-1,Was=-1;for(int32 i=0;i<Sheet.Lits.Num();i++)if(Sheet.Lits[i].Who==B->A->Id&&Sheet.Lits[i].T<=S.T){Was=k;k=i;}if(k<0||!B->Rig)continue;
  const auto &N=Sheet.Lits[k],&O=Sheet.Lits[Was<0?k:Was];const float K=Was<0?1.f:Soft((S.T-N.T)/FMath::Max(.05f,N.Len));const auto L=[&](float FScene::FLit::*M){return FMath::Lerp(O.*M,N.*M,K);};const bool Dark=Deep(B->A->Id);
  if(!B->Key){B->Key=Spot(S,520,46,Dark?34:20);B->Rim=Spot(S,480,40,Dark?26:14);B->Fill=Lamp_<UPointLightComponent>(S,330,7);for(ULightComponent* X:{(ULightComponent*)B->Key,(ULightComponent*)B->Rim,(ULightComponent*)B->Fill})X->SetLightingChannels(false,false,true);if(S.Preset>=2){B->Key->SetCastShadows(true);B->Key->ContactShadowLengthInWS=true;B->Key->ContactShadowLength=1.5f;}}
  const FVector H=HeadOf(S,B->A->Id)-FVector(0,0,8);if(S.Jumped)B->LightYaw=B->At.Yaw;else B->LightYaw+=FRotator::NormalizeAxis(B->At.Yaw-B->LightYaw)*(1-FMath::Exp(-1.6f*D));
  const float Near=float(FMath::Clamp(1.35-FVector::Dist(H,S.View.P)/1600,0.,1.))*(B->Shown?1:0)*FMath::Lerp(.35f,1.f,S.View.Film)*Scale,Side=L(&FScene::FLit::Side)*(Dark?1.15f:1),Up=L(&FScene::FLit::Up),Tone=L(&FScene::FLit::Tone),Key=L(&FScene::FLit::Key),s=Side>=0?1.f:-1.f;
  FVector A=H+FRotator(Up,B->LightYaw+Side,0).Vector()*175,R=H+FRotator(44,B->LightYaw-s*(180-FMath::Min(60.f,FMath::Abs(Side))*.7f),0).Vector()*165;
  // Who reads something on a wall would have his lamp behind that wall: it hangs in front of it instead, nearer and as much weaker.
  const auto Hang=[&](FVector& P){const double Far=FVector::Dist(H,P);double Free;if(Near<=.01f||!Blocked(S,H,P,6,Free))return 1.f;Free=FMath::Clamp(Free,45.,Far);P=H+(P-H)*(Free/Far);return float(FMath::Square(Free/Far));};const float KeyBy=Hang(A),RimBy=Hang(R);
  B->Key->SetWorldLocationAndRotation(A,(H-A).Rotation());B->Rim->SetWorldLocationAndRotation(R,(H-R).Rotation());const FVector C=(S.View.P-H).GetSafeNormal();B->Fill->SetWorldLocation(H+C*FMath::Min(95.,FVector::Dist(S.View.P,H)*.8)+FVector(0,0,14));
  Shine(B->Key,KeyBy*3.2f*Key*(Dark?1.45f:1)*Near,Tone);Shine(B->Rim,RimBy*4.2f*L(&FScene::FLit::Rim)*(Dark?1.6f:1)*Near,FMath::Clamp(Tone+1300,1700.f,12000.f));Shine(B->Fill,1.25f*L(&FScene::FLit::Fill)*(.35f+.65f*Key)*(Dark?1.9f:1)*Near,FMath::Lerp(Tone,5000.f,.4f));
 }
 for(auto& L:S.Lamps){
  int32 k=-1,Was=-1;for(int32 i=0;i<Sheet.Lamps.Num();i++){const auto& Q=Sheet.Lamps[i];if(Q.T<=S.T&&Q.At.Kind==L.Value.At.Kind&&Q.At.Id==L.Value.At.Id&&Q.At.P.Equals(L.Value.At.P,4)){Was=k;k=i;}}
  if(k<0){Shine(L.Key,0,3000);continue;}const auto& N=Sheet.Lamps[k];const float K=N.Len>0?Soft((S.T-N.T)/N.Len):1,From=Was<0?0:Sheet.Lamps[Was].Power;Shine(L.Key,FMath::Lerp(From,N.Power,K),N.Tone);L.Key->SetAttenuationRadius(FMath::Max(50.f,N.Radius));L.Key->SetWorldLocation(S.At(N.At));
 }
 for(int32 i=0;i<Sheet.Torches.Num();i++){const auto& Q=Sheet.Torches[i];auto& L=S.Torches[i].Key;bool Over=false;for(int32 j=i+1;j<Sheet.Torches.Num();j++)Over|=Sheet.Torches[j].T<=S.T&&Sheet.Torches[j].A.Kind==Q.A.Kind&&Sheet.Torches[j].A.Id==Q.A.Id&&Sheet.Torches[j].A.Part==Q.A.Part;
  if(Q.T>S.T||Over||Q.Power<=0){Shine(L,0,4000);continue;}const FVector A=S.At(Q.A),B=S.At(Q.B);const FQuat To=(B-A).Rotation().Quaternion();L->SetWorldLocationAndRotation(A,S.Jumped?To:FQuat::Slerp(To,L->GetComponentQuat(),FMath::Exp(-9*D)));Shine(L,Q.Power*150*Soft((S.T-Q.T)/FMath::Max(.02f,Q.Len)),Q.Tone);}
 for(int32 i=0;i<Sheet.Beams.Num();i++){const auto& Q=Sheet.Beams[i];auto M=S.Beams[i];const bool On=S.T>=Q.T&&S.T<Q.T+Q.Len;M->SetVisibility(On);if(!On)continue;const FVector A=S.At(Q.A),B=S.At(Q.B);M->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(B-A).ToQuat(),(A+B)*.5,FVector(.002,.002,FVector::Dist(A,B)/100)));}
 // The map's own lamps.
 if(Sheet.Dims.Num()){
  if(S.MapLamps.IsEmpty())for(TObjectIterator<ULightComponent> L;L;++L)if(L->GetWorld()==S.World&&L->GetOwner()!=S.C&&L->IsRegistered()&&!L->IsA<UDirectionalLightComponent>()&&!Cast<ARunner>(L->GetOwner()))S.MapLamps.Add({*L,L->Intensity});
  for(auto& M:S.MapLamps)if(auto L=M.L.Get()){float To=1;bool Any=false;for(const auto& Q:Sheet.Dims)if(Q.T<=S.T&&FVector::Dist(L->GetComponentLocation(),S.At(Q.At))<Q.Radius){Any=true;const float U=S.T-Q.T;float K=Soft(U/FMath::Max(.02f,Q.Len));if(Q.Flicker&&U<Q.Len+.9f)K=FMath::Clamp(K+(FMath::PerlinNoise1D(U*17)>.05f?-.75f:.2f)*(1-U/(Q.Len+.9f)),0.f,1.f);To=FMath::Lerp(To,Q.To,K);}if(Any)L->SetIntensity(M.Was*To);}
 }
}
// ---------------------------------------------------------------- the picture
// Whoever stands right against the lens without being what the shot is about is left out of the picture: nothing but a blur would fill a side of it. The shadow stays.
// Never the one who speaks. It is settled at the cut and holds for the whole shot; in the middle of one only somebody goes whose head is not in the picture anyway.
// Scenes that go back into the eyes through a short dark in any case: how far the head still is from the lens when it begins, in cm. For a scene whose picture shows a jump. -SceneDip=90: every scene, as a test.
static float DipAt(const FString& Name){static float Every=-1;if(Every<0){Every=0;FParse::Value(FCommandLine::Get(),TEXT("SceneDip="),Every);}if(Every>0)return Every;
 struct FDip{const TCHAR* Name;float At;};static constexpr FDip All[]={{TEXT("-"),0.f}}; // {TEXT("s01"),90.f}
 for(const auto& X:All)if(Name==X.Name)return X.At;return 0;}
static void Clear(FPlay& S,float D){
 const auto& V=S.View;const FShot* Q=S.Sheet.Cuts.IsValidIndex(S.CutNow)?&S.Sheet.Cuts[S.CutNow].To:nullptr;const bool New=S.Jumped||S.ClearAt!=S.CutNow;S.ClearAt=S.CutNow;
 const double Wide=FMath::Tan(FMath::DegreesToRadians(V.Fov*.5));uint8 Talks=0;for(const auto& L:S.Sheet.Voices)if(S.T>=L.T&&S.T<L.T+L.Len&&!S.Sheet.Sources.Contains(L.Id))Talks=L.Who;
 for(auto& B:S.Bodies){if(!B->Rig||!B->Mesh)continue;const uint8 Id=B->A->Id;bool Hide=false;
  if(Q&&B->Shown&&V.Film>.9f&&Id!=Talks&&!(Q->Kind!=FShot::Free&&(Id==Q->Who||Id==Q->With))&&!(Q->HasSharp&&Q->Sharp.Kind==FSpot::Person&&Q->Sharp.Id==Id)){
   double Gap=FVector::Dist(HeadOf(S,Id),V.P)-12;for(const auto& P:{TPair<int32,double>(SArmL,9),TPair<int32,double>(SArmR,9),TPair<int32,double>(SSpine2,17),TPair<int32,double>(SForearmL,6),TPair<int32,double>(SForearmR,6)})Gap=FMath::Min(Gap,FVector::Dist(B->Bone(P.Key).GetLocation(),V.P)-P.Value);
   Hide=Gap<(New?40:32);
   if(!New){const FVector H=V.Q.UnrotateVector(HeadOf(S,Id)-V.P);const double R=12.5/(FMath::Max(1.,H.X)*Wide);if(B->Close)Hide=true;else if(Hide&&H.X>6&&FMath::Abs(H.Y)/(H.X*Wide)<1+R&&FMath::Abs(H.Z)/(H.X*Wide)<.57+R)Hide=false;}}
  // The way back into the eyes: nothing of the man himself may hang before the lens, no inside of a head and no collar. He goes as a whole when all of him, arms and gun too, has left the picture. Where he cannot leave it in time the picture dips to dark for a fifth of a second and he goes in the dark: never before anybody's eyes.
  if(Id==S.Me){const bool In_=B->Shown&&S.Sheet.Cuts.IsValidIndex(S.CutNow)&&S.Sheet.Cuts[S.CutNow].Kind==FScene::BackIn&&S.T>S.Sheet.Cuts[S.CutNow].T;if(!In_||New){S.Dip=0;S.Dips=false;S.GapWas=-1;}else if(B->Close)S.Dip=FMath::Max(0.f,S.Dip-D/.1f);
   if(In_){if(B->Close&&!New)Hide=true;else if(!Hide){const float Done=(S.T-S.Sheet.Cuts[S.CutNow].T)/FMath::Max(.05f,S.Sheet.Cuts[S.CutNow].Len);const double Gap=FVector::Dist(HeadOf(S,Id),V.P);
     const auto Off=[&](const FVector& P_,double Thick){const FVector X_=V.Q.UnrotateVector(P_-V.P);return X_.X<4||FMath::Abs(X_.Y)>X_.X*Wide+Thick||FMath::Abs(X_.Z)>X_.X*Wide*.5625+Thick;};
     const auto Deep_=[&](const FVector& P_){const FVector X_=V.Q.UnrotateVector(P_-V.P);return X_.X>4&&FMath::Abs(X_.Y)<X_.X*Wide*.8&&FMath::Abs(X_.Z)<X_.X*Wide*.45;}; // well inside the picture, not a tip at its edge
     const bool Out=Off(HeadOf(S,Id),13);bool Rest=true,Big=false;for(const auto& P:{TPair<int32,double>(SArmL,12),TPair<int32,double>(SArmR,12),TPair<int32,double>(SForearmL,7),TPair<int32,double>(SForearmR,7),TPair<int32,double>(SHandL,9),TPair<int32,double>(SHandR,9),TPair<int32,double>(SSpine2,17)}){const FVector At=B->Bone(P.Key).GetLocation();Rest&=Off(At,P.Value);Big|=Deep_(At);}
     for(auto& G:B->Guns)if(G.Value&&G.Value->IsVisible()&&G.Value->GetStaticMesh()){Rest&=Off(G.Value->Bounds.Origin,G.Value->Bounds.SphereRadius*.7);const FBox Box=G.Value->GetStaticMesh()->GetBoundingBox();const FVector Mid=Box.GetCenter(),E=Box.GetExtent(),Along=E.X>=E.Y&&E.X>=E.Z?FVector(E.X,0,0):E.Y>=E.Z?FVector(0,E.Y,0):FVector(0,0,E.Z);for(const double K:{-.95,-.5,0.,.5,.95})Big|=Deep_(G.Value->GetComponentTransform().TransformPosition(Mid+Along*K));}
     const double Soon=Gap+(S.GapWas>0&&D>.001f?FMath::Min(0.,(Gap-S.GapWas)/D*.12):0);S.GapWas=float(Gap);const TCHAR* How=nullptr;
     const float By=DipAt(ScriptName(S.Sheet.Scene));
     if(By<=0&&Out&&Rest&&(Gap<64||(Done>.35f&&Gap<140))){Hide=true;How=TEXT("outside the picture");}
     else if(By<=0&&Out&&!Big&&Gap<50&&!S.Dips){Hide=true;How=TEXT("outside the picture, a tip of arm or gun at its edge");}
     else{if(!S.Dips&&(By>0?Gap<By:Done>.4f&&(Out?Big&&Soon<50:Soon<58)))S.Dips=true;if(S.Dips)S.Dip=FMath::Min(1.f,S.Dip+D/.1f);if(Gap<(Out?40:47))S.Dip=1;if(S.Dip>=1){Hide=true;How=Out?TEXT("DIP TO DARK, arm or gun in the picture"):TEXT("DIP TO DARK, head in the picture");}}
     if(Hide)UE_LOG(LogTemp,Display,TEXT("BACK %s at %.2f: %s gone, head %.0f cm from the lens, %s"),*ScriptName(S.Sheet.Scene),S.T,NameOf(Id),Gap,How);}}}
  // NEAR: for the tests, how near the lens comes to every head of the scene, whether it is seen or not.
  static const bool Tells=FParse::Param(FCommandLine::Get(),TEXT("SceneCheck"));if(Tells&&B->Shown&&!B->Fresh&&S.Sheet.Cuts.IsValidIndex(S.CutNow)){static TMap<FString,double> Had;static double Play=-1;if(Play!=S.T0){Play=S.T0;Had.Reset();}const double Gap=FVector::Dist(B->Bone(SHead).TransformPosition(FVector(1,0,8)),V.P);const bool Gone=Hide||(Id==S.Me&&S.HeadOff);const FVector N_=V.Q.UnrotateVector(B->Bone(SHead).TransformPosition(FVector(1,0,8))-V.P);const bool Sees=N_.X>2&&FMath::Abs(N_.Y)<N_.X*Wide+9&&FMath::Abs(N_.Z)<N_.X*Wide*.5625+9;const auto K_=S.Sheet.Cuts[S.CutNow].Kind;
   if(double& Was_=Had.FindOrAdd(FString::Printf(TEXT("%d %d %d %d"),Id,S.CutNow,Gone,Sees),75);Gap<Was_-2){Was_=Gap;UE_LOG(LogTemp,Display,TEXT("NEAR %s %.2f %.0f cm %s, %s, %s, shot at %.1f, %s"),*ScriptName(S.Sheet.Scene),S.T,Gap,Id<WhoCount?NameOf(Id):*FString::FromInt(Id),Gone?TEXT("hidden"):TEXT("VISIBLE"),K_==FScene::BackIn?TEXT("way in"):K_==FScene::OutOf?TEXT("way out"):K_==FScene::InEyes?TEXT("eyes"):TEXT("shot"),S.Sheet.Cuts[S.CutNow].T,Sees?TEXT("in the picture"):TEXT("outside the picture"));}}
  // The lens in a head that is still there: dark until it is gone, a picture or two at the start of a scene.
  if(Id==S.Me){if(!Hide&&B->HasHead()&&FVector::Dist(HeadOf(S,Id),V.P)<24)S.Veil=1;else S.Veil=D>0?FMath::Max(0.f,S.Veil-D/S.Lift):0;}
  // START: for the tests, the first second of every scene. What counts is what is there to be seen, not what was ordered.
  if(Tells&&S.T<1.2f){static double Play_=-1;static int32 Near_=0;static float Veiled=0;static bool Said=false;static FString Whose;if(Play_!=S.T0){Play_=S.T0;Near_=0;Veiled=0;Said=false;Whose.Reset();}
   if(S.T<1&&!Hide&&B->HasHead()&&S.Veil<.99f&&FVector::Dist(B->Bone(SHead).TransformPosition(FVector(1,0,8)),V.P)<20){Near_++;if(!Whose.Contains(NameOf(Id)))Whose+=FString(TEXT(" "))+NameOf(Id);}if(Id==S.Me&&S.Veil>.5f)Veiled+=D;
   if(S.T>=1&&!Said){Said=true;UE_LOG(LogTemp,Display,TEXT("START %s: %d pictures nearer than 20 cm to a visible head%s, dark for %.2f s, leader %s"),*ScriptName(S.Sheet.Scene),Near_,*Whose,Veiled,NameOf(S.Me));}}
  if(Hide!=B->Close){B->Close=Hide;B->Mesh->SetCastHiddenShadow(Hide);B->Mesh->SetVisibility(B->Shown&&!Hide);for(auto& G:B->Guns)if(Hide)G.Value->SetVisibility(false);}}
}
static void Picture(FPlay& S,UCameraComponent* Film,float D){ Clear(S,D);
 const auto R=S.Mine.Get();auto& V=S.View;Film->SetWorldLocationAndRotation(V.P,V.Q);Film->SetFieldOfView(FMath::Clamp(V.Fov,8.f,130.f));if(!R)return;
 auto& PP=Film->PostProcessSettings;PP=R->Eye->PostProcessSettings;
 // Focus like a real lens, in scenes only and not on Low. The opening closes while the camera goes back to the eyes, so at the end nothing is left to switch. Who has the effect on in play keeps it.
 static const bool Lens_=FParse::Param(FCommandLine::Get(),TEXT("SceneBokeh")); // off until the sheets of all chapters are seen
 const bool Own=(R->PostEffects&2)!=0,Bokeh=Own||(Lens_&&R->GraphicsPreset>0&&V.Film>.02f);
 PP.bOverride_DepthOfFieldFocalDistance=PP.bOverride_DepthOfFieldFstop=PP.bOverride_DepthOfFieldSensorWidth=true;PP.DepthOfFieldSensorWidth=36;static const bool Sharp_=FParse::Param(FCommandLine::Get(),TEXT("SceneSharp"));PP.MotionBlurAmount*=Sharp_?0.f:FMath::Lerp(1.f,.55f,V.Film);PP.bOverride_MotionBlurMax=true;PP.MotionBlurMax=FMath::Lerp(PP.MotionBlurMax,1.8f,V.Film); // a quick hand close to the lens must not fall apart into streaks
 PP.DepthOfFieldFocalDistance=Bokeh?V.Focus:0;PP.DepthOfFieldFstop=FMath::Lerp(Own?5.6f:32.f,V.Stop,V.Film);
 if(auto C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.DOF.Kernel.MaxForegroundRadius")))C->Set(V.Film>.5f?.02f:0.f,ECVF_SetByCode);
 if(const float Much=Val(S.Sheet.Rains,S.T,0,&FScene::FKey::V)*V.Film;Much>.02f){auto& M=S.C->LensRain;if(!M)if(auto Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Cinema/M_LensRain.M_LensRain"),nullptr,LOAD_NoWarn))M=UMaterialInstanceDynamic::Create(Base,S.C);if(M){M->SetScalarParameterValue(TEXT("Much"),Much);M->SetScalarParameterValue(TEXT("Seconds"),S.T+40);PP.AddBlendable(M,1);}}
 {const float Was=PP.bOverride_WhiteTemp?PP.WhiteTemp:6500;PP.bOverride_WhiteTemp=true;PP.WhiteTemp=FMath::Lerp(Was,Val(S.Sheet.Whites,S.T,5200,&FScene::FKey::V),V.Film);} // a camera is set to the room it films in

 // Exposure belongs to the face that is sharp: deep skin gets a little more, and only while it is what we look at.
 const int32 i=S.CutNow;const bool Any=S.Sheet.Cuts.IsValidIndex(i);float Face=0;if(Any&&V.Film>.3f){const auto& Q=S.Sheet.Cuts[i].To;if(Q.Kind!=FShot::Free&&Q.Tall<180)Face=Deep(Q.Who)?.38f:Q.Kind==FShot::Pair&&Deep(Q.With)?.2f:0;}const bool Cut=S.Jumped||(Any&&S.Sheet.Cuts[i].Kind==FScene::CutTo&&S.T-S.Sheet.Cuts[i].T<.05f);S.FaceNow=Cut?Face:FMath::FInterpTo(S.FaceNow,Face,D,2.5f);
 PP.bOverride_AutoExposureBias=true;PP.AutoExposureBias+=Val(S.Sheet.Grades,S.T,0,&FScene::FKey::V)+S.FaceNow;PP.bOverride_ColorSaturation=PP.bOverride_ColorContrast=true;PP.ColorSaturation.W*=Val(S.Sheet.Grades,S.T,1,&FScene::FKey::W);PP.ColorContrast.W*=Val(S.Sheet.Grades,S.T,1,&FScene::FKey::U);
 if(auto M=R->LensMaterial.Get()){static const TCHAR* const N[]={TEXT("Lens"),TEXT("Fringe"),TEXT("Shade"),TEXT("Sharp"),TEXT("Noise")};static const float To[]={0,.35f,.55f,.2f,.6f};for(int32 q=0;q<5;q++)M->SetScalarParameterValue(N[q],S.LensWas[q]*FMath::Lerp(1.f,To[q],V.Film));}
}
}
