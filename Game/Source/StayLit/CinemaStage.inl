// Who and what is on the stage, worked out from the clock alone wherever possible. Included by Cinema.cpp.
namespace Cine {
static float Soft(float K){K=FMath::Clamp(K,0.f,1.f);return K*K*(3-2*K);}
template<class K> static int32 LastAt(const TArray<K>& A,float T){for(int32 i=A.Num()-1;i>=0;i--)if(A[i].T<=T)return i;return -1;}
// A value with keys: it goes to each one from where the one before it left off.
template<class K> static float Val(const TArray<K>& A,float T,float Else,float K::*M){const int32 i=LastAt(A,T);if(i<0)return Else;const float From=i?A[i-1].*M:Else;return FMath::Lerp(From,A[i].*M,A[i].Len>0?Soft((T-A[i].T)/A[i].Len):1.f);}
template<class K> static void InOrder(TArray<K>& A){A.StableSort([](const K& X,const K& Y){return X.T<Y.T;});}
static bool Deep(uint8 Who){return Who==Tompkins||Who==Ruth||Who==Danny;} // deep brown skin: it takes a larger and stronger key, and lives from the rim
static bool Gone_(const FActing& A){return A.Id>=Extras&&!A.Alive;} // one of the infected
struct FTake {const TCHAR* Name;bool Plant=true,Back=false;const TCHAR* Gait=nullptr;}; // Back: once, and then what they did before
static const FTake& TakeOf(EDo Do){
 static const FTake All[int32(EDo::Count)]={{TEXT("Stand")},{TEXT("Weary")},{TEXT("Wait")},{TEXT("Ready")},{TEXT("LookAbout")},{TEXT("Listen")},
  {TEXT("Talk")},{TEXT("TalkMore")},{TEXT("Explain")},{TEXT("Quarrel")},{TEXT("Argue")},{TEXT("Wave"),true,true},
  {TEXT("Stool"),false},{TEXT("StoolLow"),false},{TEXT("Kneel"),false},{TEXT("Crouch")},{TEXT("Sit")},{TEXT("LeanBar")},
  {TEXT("Phone")},{TEXT("Drink"),true,true},{TEXT("PickUp"),true,true},{TEXT("Search")},{TEXT("Inspect"),true,true},{TEXT("Comfort")},{TEXT("Cry")},{TEXT("Laugh")},{TEXT("Wave"),true,true},{TEXT("FaceInHands"),false},
  {TEXT("Shake"),true,true},{TEXT("Rise"),false,true},{TEXT("Fall"),false},{TEXT("Duck"),true,true},{TEXT("Shove"),true,true},
  {TEXT("Zombie_ID"),true,false,TEXT("Zombie_FW")},{TEXT("Drunk_ID"),true,false,TEXT("Drunk_FW")},{TEXT("Feed"),false},{TEXT("Reach"),true,false,TEXT("Zombie_FW")},{TEXT("Lie"),false},{TEXT("Fall"),false},{TEXT("CallUp"),true,true},{TEXT("CallDown"),true,true}};
 return All[int32(Do)<int32(EDo::Count)?int32(Do):0];
}
// A hand is fastest after a third of its way and brakes for the rest.
static float Grab(float U){U=1-FMath::Pow(1-FMath::Clamp(U,0.f,1.f),1.6f);return U*U*U*(U*(6*U-15)+10);}
struct FSeg {float T=0,Blend=.4f,Speed=1,From=0,Len=0,Weight=1;int32 Clip=-1;EDo Do=EDo::Stand;};
struct FPlace {FVector P=FVector::ZeroVector;float Yaw=0,Speed=0,Gone=0,Pace=0;bool Walking=false,High=false,Climb=false;float In=0,Left=0;}; // Climb: on the way from a height that was given, over an edge
// Everything people sit on in the scenes, by the marks of the map, measured at the models: where the middle of the seat is from the mark, how high its surface, which way one looks from it, from the middle to the front edge,
// half the width, from the front edge to the back rest, how far behind the edge the joints of the hips belong, and a rest for the feet: how high, how far ahead of the hips.
struct FChairKind {const TCHAR* Mark;double Ahead,Right,Up;float Yaw;double Front,Half,Depth,Deep,Rail,Ring;};
static const TArray<FChairKind>& ChairKinds(){static const TArray<FChairKind> All=[]{TArray<FChairKind> Q;
  for(const TCHAR* N:{TEXT("pub_stool_a"),TEXT("pub_stool_b")})Q.Add({N,0,0,76,0,17,17,40,19.5,25.5,14});
  const auto Chair=[&](const TCHAR* N,float A){const double X=FMath::DegreesToRadians(double(A));Q.Add({N,66*FMath::Cos(X),66*FMath::Sin(X),46.5,A+180,21.5,20,39.5,23.5,0,0});};Chair(TEXT("pub_table_a"),110);Chair(TEXT("pub_table_a"),260);Chair(TEXT("pub_table_b"),30);Chair(TEXT("pub_table_b"),200);
  for(double Y:{-60.,-20.,20.,60.})Q.Add({TEXT("train_ride"),-42,Y,44,0,21,19,42,26.5,0,0});
  for(const TCHAR* N:{TEXT("heli_seat_2"),TEXT("heli_seat_3")})Q.Add({N,-38,0,42.5,0,22,25,41,26,0,0});for(const TCHAR* N:{TEXT("heli_seat_1"),TEXT("heli_seat_4")})Q.Add({N,-10,0,42.5,0,22,23,41,26,0,0});Q.Add({TEXT("heli_pilot"),-6,0,38.5,0,22,23,41,26,0,0}); /* the foam gives under him: his hair stays clear of the roof */return Q;}();return All;}
struct FChair {const FChairKind* Is=nullptr;FSpot At;int32 Act=-1;FVector Edge=FVector::ZeroVector,Ahead=FVector::ForwardVector;double Top=0,Ground=0,Fore=0;float On=0;}; // At: the middle of its front edge, at the height of the mark; the rest as it is now
struct FBody {
 FVector Aside=FVector::ZeroVector; // how far they have been moved so that nobody is in anybody
 FChair Chair;TMap<float,float> Found[2]; // Found: how far the surface lay from the written place of a hand

 FActing* A=nullptr;USkeletalMeshComponent* Mesh=nullptr;UActAnim* Anim=nullptr;TSharedPtr<FRig> Rig;AHollow* Boss=nullptr;TWeakObjectPtr<AHollow> Boss_;TArray<FSeg> Acts,Arms;
 TMap<int32,UStaticMeshComponent*> Guns;FPlace At;FTransform Stage;float Size=1,Seed=0,Breath=0,Look=0,Chest=0,Far=0,GroundZ=0;FVector GroundAt=FVector(1e9),Gaze=FVector::ForwardVector,Speed=FVector::ZeroVector;
 float Curl[2][5]={},Solved[2][5]={},Loose[2][5]={};FQuat4f Ready[2][5][3];const FHeldShape* Shape[2]={nullptr,nullptr};bool Close=false;float Gripped[2]={0,0};float Out=0,Turns[4]={};FVector Before[2]={FVector::ZeroVector,FVector::ZeroVector},Was_[2]={FVector::ZeroVector,FVector::ZeroVector};bool Shown=true,Real=false,Fresh=true;float LightYaw=0,Glance=0,Side=0,High=0,StoodYaw=0;FVector EyeAt=FVector::ZeroVector;float Sole[2]={0,0};float Missed=0;FString MissedHow;TMap<float,bool> Touch[2];FVector Aimed[2];float AimedFor[2]={-1,-1}; // Touch: which shoulder a hand chose, per goal. Aimed: where the last picture wanted the hand
 UPointLightComponent* Fill=nullptr;USpotLightComponent *Key=nullptr,*Rim=nullptr;UMaterialInstanceDynamic* Skin=nullptr;
 // Bones as they were drawn last.
 // Is there a head to be seen, asked of the body itself: an order to hide it reaches the picture only when the body has been posed with it.
 bool HasHead() const{return Rig&&Mesh&&Shown&&Mesh->IsVisible()&&Mesh->GetBoneTransform(Rig->Bone[SHead]).GetScale3D().X>.1;}
 FTransform Bone(int32 Slot) const{const int32 B=Rig->Bone[Slot];const FTransform T=Mesh->GetBoneTransform(B);return FTransform(T.GetRotation()*(Rig->Align[Slot]*Rig->Face.Inverse()*Rig->Rest[B].GetRotation()).Inverse(),T.GetLocation(),FVector(Size));}
};
struct FThing {FProp* P=nullptr;USceneComponent* C=nullptr;TWeakObjectPtr<USceneComponent> Is;const FHeldShape* Hold=nullptr;double Tall=0,Wide=0;bool Own=true;int32 Key=-2;FTransform Rel0,Home,Was;FVector Middle=FVector::ZeroVector;bool Seen=true;UProceduralMeshComponent* Wire=nullptr;TWeakObjectPtr<USceneComponent> Resting;FVector Tail=FVector::ZeroVector;};
struct FView {FVector P=FVector::ZeroVector;FQuat Q=FQuat::Identity;float Fov=60,Focus=300,Stop=2.8f,Film=1;}; // Film: 0 in someone's eyes, 1 a camera
struct FMount {float Keep=0;bool Set=false;FVector P=FVector::ZeroVector,Head=FVector::ZeroVector,Aim=FVector::ZeroVector;float Fov=60,Dist=200,Yaw=0;FVector Off=FVector::ZeroVector,Stood=FVector::ZeroVector;}; // Stood: where the one it follows was then

struct FGaffer;
struct FPlay {
 TSharedPtr<FGaffer> Gaffer;                          // the light of this scene, per shot (SceneLight.inl)
 ACinema* C=nullptr;AField* Field=nullptr;UWorld* World=nullptr;FScene Sheet;TArray<TUniquePtr<FBody>> Bodies;TArray<TUniquePtr<FThing>> Things;
 double T0=0;float Real=0,T=0,Was=-1,Length=0;bool Visual=true,Jumped=true,Lingers=false,Apart=false;float LingerFor=0;int32 Preset=1;float InSide=0,Tight=0,Dip=0,GapWas=-1,Veil=0,Lift=.06f;bool Dips=false;bool Calm=false;
 uint8 Me=0;TWeakObjectPtr<ARunner> Mine;TArray<TPair<TWeakObjectPtr<ARunner>,uint8>> Crew;TArray<TWeakObjectPtr<AActor>> Hidden;TSet<uint8> Placed;
 TArray<TPair<UPointLightComponent*,FScene::FLamp>> Lamps;TArray<TPair<USpotLightComponent*,int32>> Torches;TArray<UStaticMeshComponent*> Beams;
 struct FMapLamp {TWeakObjectPtr<ULightComponent> L;float Was;};TArray<FMapLamp> MapLamps;TArray<TPair<TWeakObjectPtr<UAudioComponent>,int32>> Loops;TMap<FName,TWeakObjectPtr<UAudioComponent>> Spoken;int8 Town=-1;struct FWire {TWeakObjectPtr<UAudioComponent> A;FSpot At;float Until,V,Ear=1,Under=1;};TArray<FWire> Wires;
 // camera
 TArray<FMount> Mounts;FView View,CutFrom;int32 CutNow=-1,ClearAt=-2;FQuat Aim=FQuat::Identity;FVector Track=FVector::ZeroVector;float Shaken=0,LensWas[5]={0,0,0,0,0},Dark=0,HandsAt=0;bool HeadOff=false;TArray<FString> Seen;
 float FaceNow=0;

 // What belongs to the map or to the match can be gone from one picture to the next. Called before anything else is done with it.
 void Recount(){
  for(auto& H:Things)if(H->C&&!H->Is.IsValid()){H->C=nullptr;H->Resting=nullptr;}
  for(auto& B:Bodies)if(B->Boss&&!B->Boss_.IsValid()){B->Boss=nullptr;B->Mesh=nullptr;B->Anim=nullptr;B->Rig=nullptr;B->Skin=nullptr;B->Guns.Reset();}
 }
 FBody* Body(uint8 Id){for(auto& B:Bodies)if(B->A->Id==Id)return B.Get();return nullptr;}
 // ---------------------------------------------------------------- places
 static FVector Fixed(const FSpot& S){const auto On=S.On.Get();return On?On->GetComponentTransform().TransformPosition(S.Was.InverseTransformPosition(S.P)):S.P;}
 static float FixedYaw(const FSpot& S){const auto On=S.On.Get();return On?FRotator::NormalizeAxis(S.Yaw+On->GetComponentRotation().Yaw-S.Was.Rotator().Yaw):S.Yaw;}
 FVector Part(const FBody& B,EPart Which,const FVector& Off,const FVector* Near=nullptr) const{
  const auto Face=[&](ESlot S,const FVector& O){return B.Bone(S).TransformPosition(O);};const FQuat Yaw(FRotator(0,B.At.Yaw,0));FVector P;FQuat Q=Yaw;
  if(!B.Mesh||!B.Rig)return B.At.P+FVector(0,0,Which==EPart::Feet?0:Which==EPart::Hips?95:Which==EPart::Chest||Which==EPart::Back?128:Which==EPart::Shoulder?146:165)+Yaw.RotateVector(Off);
  switch(Which){
  case EPart::Feet:P=B.At.P;break;case EPart::Hips:P=Face(SPelvis,FVector(0,0,3));break;case EPart::Chest:P=Face(SSpine2,FVector(9,0,7));break;
  case EPart::Shoulder:{const FVector L=Face(SArmL,FVector(0,2,6)),R=Face(SArmR,FVector(0,-2,6));P=Near&&FVector::DistSquared(*Near,L)<FVector::DistSquared(*Near,R)?L:R;break;}
  case EPart::Head:P=Face(SHead,FVector(1,0,8));Q=B.Bone(SHead).GetRotation();break;case EPart::Eyes:P=Face(SHead,FVector(9,0,8));Q=B.Bone(SHead).GetRotation();break;case EPart::Mouth:P=Face(SHead,FVector(10.5,0,1));Q=B.Bone(SHead).GetRotation();break;
  case EPart::LeftHand:P=Face(SHandL,FVector(0,-8.2,-3.4));break;case EPart::RightHand:P=Face(SHandR,FVector(0,8.2,-3.4));break;
  case EPart::Back:P=Face(SSpine2,FVector(-12,0,4));break;default:P=B.At.P;}
  if(Which==EPart::Eyes||Which==EPart::Head||Which==EPart::Mouth)Q=FQuat(FRotator(0,Q.Rotator().Yaw,0));return P+Q.RotateVector(Off);
 }
 FVector At(const FSpot& S,const FVector* Near=nullptr){
  if(S.Kind==FSpot::Person){if(auto B=Body(S.Id))return Part(*B,S.Part,S.P,Near);return Fixed(Sheet.Base)+FVector(0,0,160);}
  if(S.Kind==FSpot::Prop){if(!Things.IsValidIndex(S.Id))return Fixed(Sheet.Base);const auto& H=*Things[S.Id];if(!H.C)return Fixed(H.P->At)+S.P;const FTransform X=H.C->GetComponentTransform();return X.TransformPosition(H.Middle)+X.GetRotation().RotateVector(S.P);}
  return Fixed(S);
 }
 bool Floor(const FVector& P,double& Z,double Up=70,double Low=150,bool Fine=false) const{ // Fine: the steps one sees, not the slope one walks on
  // Whoever sits on a stool starts inside it: what the line begins in does not count.
  TArray<FHitResult> All;FCollisionQueryParams Q(NAME_None,Fine);FCollisionObjectQueryParams O(ECC_WorldStatic);O.AddObjectTypesToQuery(ECC_WorldDynamic);World->LineTraceMultiByObjectType(All,P+FVector(0,0,Up),P-FVector(0,0,Low),O,Q);for(const auto& H:All)if(!H.bStartPenetrating){Z=H.ImpactPoint.Z;return true;}return false;
 }
 // Where somebody is after their step number i began. A walk speeds up, goes along and slows down.
 FPlace StepAt(const FActing& A,int32 i,float Time) const{
  FPlace O;if(i<0){O.P=Fixed(A.Begin);O.Yaw=FixedYaw(A.Begin);O.High=A.Begin.Id==1;return O;}
  const auto& S=A.Steps[i];const FPlace From=StepAt(A,i-1,FMath::Min(Time,S.T));const float U=FMath::Max(0.f,Time-S.T);O=From;O.Walking=false;O.Speed=0;const float To=FixedYaw(S.To);
  if(S.Pace<=0){O.Yaw=FRotator::NormalizeAxis(From.Yaw+FRotator::NormalizeAxis(To-From.Yaw)*Soft(U/S.Len));return O;}
  const FVector End=Fixed(S.To);const double Far=FMath::Max(1.,FVector::Dist2D(From.P,End));const float Up=FMath::Min(.4f,.45f*S.Len),Off=FMath::Min(.5f,.5f*S.Len),V=float(Far)/(S.Len-(Up+Off)*.5f);
  const float X=U<Up?V*U*U/(2*Up):U<S.Len-Off?V*(U-Up*.5f):U<S.Len?float(Far)-V*FMath::Square(S.Len-U)/(2*Off):float(Far);O.Speed=U<Up?V*U/Up:U<S.Len-Off?V:U<S.Len?V*(S.Len-U)/Off:0;
  O.P=FMath::Lerp(From.P,End,double(X)/Far);O.Gone=X;O.Pace=V;O.High=S.To.Id==1;O.In=U;O.Left=S.Len-U;O.Walking=U<S.Len&&Far>=90;O.Climb=O.Walking&&From.High;
  if(Far<90)O.Yaw=FRotator::NormalizeAxis(From.Yaw+FRotator::NormalizeAxis(To-From.Yaw)*Soft(U/S.Len));
  else{const float Way=float((End-From.P).Rotation().Yaw),Turning=FMath::Min(.5f,S.Len*.3f),Ending=FMath::Min(.65f,S.Len*.35f);const float Y=From.Yaw+FRotator::NormalizeAxis(Way-From.Yaw)*Soft(U/Turning);O.Yaw=FRotator::NormalizeAxis(Y+FRotator::NormalizeAxis(To-Y)*Soft((U-(S.Len-Ending))/Ending));}
  return O;
 }
 FPlace Last(const FActing& A) const{return StepAt(A,A.Steps.Num()-1,1e6f);}
 // ---------------------------------------------------------------- hands
 struct FHand {bool On=false;uint8 Space=0;FVector P=FVector::ZeroVector;FQuat Q=FQuat::Identity;FVector Elbow=FVector(-.4,.55,-1);float Ease=0;bool Gun=false;};
 static FHand Grasp(int32 s,uint8 Space,const FVector& Thing,FVector Fingers,FVector Palm,double Along,double Out){
  Fingers=Fingers.GetSafeNormal(1e-4,FVector::ForwardVector);Palm-=Fingers*(Palm|Fingers);if(!Palm.Normalize(1e-3))Palm=FVector(0,0,-1)-Fingers*(-Fingers.Z);Palm.Normalize();
  FHand H;H.On=true;H.Space=Space;H.P=Thing-Fingers*Along-Palm*Out;H.Q=FRotationMatrix::MakeFromYZ(s?Fingers:-Fingers,-Palm).ToQuat();return H;
 }
 const FThing* Holdable(const FActing::FGoal& G) const{return !G.Own&&G.What.Kind==FSpot::Prop&&G.What.P.IsNearlyZero()&&Things.IsValidIndex(G.What.Id)&&Things[G.What.Id]->Hold&&(Things[G.What.Id]->P->Phone||Things[G.What.Id]->Hold->Stands)&&Things[G.What.Id]->C?Things[G.What.Id].Get():nullptr;}
 static FTransform Resting(const FThing& H){return H.Home;}
 // What is in this hand at that moment, if it is something with a hold of its own.
 const FThing* InHand(const FBody& B,int32 s,float At_) const{for(const auto& Q:Things)if(Q->Hold&&Q->C){const int32 q=LastAt(Q->P->Keys,At_);if(q>=0&&Q->P->Keys[q].By==B.A->Id&&(Q->P->Keys[q].Hand==Right)==(s==1))return Q.Get();}return nullptr;}
 // A glass or a cup, its middle at a place and upright whatever the arm does: the forearm comes from behind and a little from below. Tip: degrees towards the mouth.
 static FHand Upright(int32 s,uint8 Space,const FHeldShape& K,const FVector& Middle,FVector Ahead,double Tip=0){
  Ahead.Z=0;Ahead=Ahead.GetSafeNormal(1e-3,FVector::ForwardVector);const double r=s?1:-1;const FVector F=Ahead*.966+FVector(0,0,.259),P(Ahead.Y*r,-Ahead.X*r,0);FQuat Q=FRotationMatrix::MakeFromYZ(s?F:-F,-P).ToQuat();Q=FQuat::FindBetweenNormals((Q*TurnIn(s,K)).GetAxisZ(),FVector::UpVector)*Q;if(Tip)Q=FQuat(FVector(0,1,0),-FMath::DegreesToRadians(Tip))*Q;
  FHand H;H.On=true;H.Space=Space;H.Q=Q;H.P=Middle-Q.RotateVector(Side_(s,K.Middle));H.Ease=.5f;return H;
 }
 // A radio: its front to the face, its top a little away from it. At is the top of its box, the aerial stands above that.
 static FHand Fronted(int32 s,uint8 Space,const FThing& U,const FVector& At,double Tip){
  const auto& K=*U.Hold;const FQuat Lie=FQuat(FVector(0,1,0),FMath::DegreesToRadians(Tip))*FRotationMatrix::MakeFromYZ(FVector(1,0,0),FVector(0,0,1)).ToQuat(),Q=(Lie*TurnIn(s,K).Inverse()).GetNormalized();const double Box=FMath::Min(12.5,U.Tall*2);
  FHand H;H.On=true;H.Space=Space;H.Q=Q;H.P=At+Lie.RotateVector(FVector(0,0,U.Tall-Box))-Q.RotateVector(Side_(s,K.Middle));H.Ease=.6f;return H;
 }
 FHand Goal(FBody& B,int32 s,const FActing::FGoal& G){
  if(G.On&&G.Own&&(G.Where==ECarry::Mouth||G.Where==ECarry::Chest||G.Where==ECarry::Read))if(const auto U=InHand(B,s,G.T+.03f);U&&U->Hold->Front){const double Q=s?1:-1;
   return G.Where==ECarry::Mouth?Fronted(s,1,*U,FVector(15.5,Q*2,-2),14):G.Where==ECarry::Chest?Fronted(s,2,*U,FVector(25,Q*7,2),38):Fronted(s,1,*U,FVector(31,Q*6,-9),24);}
  if(!G.On)return FHand();const double r=s?1:-1;
  if(G.Own)switch(G.Where){
   case ECarry::OffEar:case ECarry::Ear:{const auto& K=Receiver();FHand H;H.On=true;H.Space=1;H.P=Side_(s,K.Wrist+(G.Where==ECarry::OffEar?FVector(1.4,2.8,-1.2):FVector::ZeroVector));H.Q=Side_(s,K.Hand);H.Ease=1;const int32 q=LastAt(B.A->Feels,T);const EFeel Now_=q>=0?EFeel(B.A->Feels[q].I):EFeel::Calm;const bool Hard=Now_==EFeel::Afraid||Now_==EFeel::Grief;
    H.Elbow=K.Elbow+FVector(0,.07*FMath::Sin(T*.31f+B.Seed*6)+.04*FMath::Sin(T*.83f+B.Seed*9)-(Hard?.16*Soft((T-B.A->Feels[q].T)/2.5f):0),0);return H;} // the elbow sinks and rises a little, and comes closer on hard news. All of it fixed to the head: the receiver lies on the ear whatever the head does
   case ECarry::Mouth:if(const auto U=InHand(B,s,G.T+.03f);U&&U->Hold->Stands){const double a=.55;const FVector Lips(10.8,0,0);FHand Drinks=Upright(s,1,*U->Hold,Lips+FVector(FMath::Cos(a),0,FMath::Sin(a))*U->Wide-FVector(-FMath::Sin(a),0,FMath::Cos(a))*U->Tall,FVector(-.2,-r,0),31.5);Drinks.Elbow=FVector(.05,.2,-1);return Drinks;}return Grasp(s,1,FVector(12,r*1,0),FVector(-.15,-r*.75,.6),FVector(-1,0,-.1),9,2.6);
   case ECarry::Forehead:return Grasp(s,1,FVector(11.5,r*2,12),FVector(-.1,-r*.8,.55),FVector(-1,0,-.25),9,2.4);
   case ECarry::Chest:if(const auto U=InHand(B,s,G.T+.03f);U&&U->Hold->Stands)return Upright(s,2,*U->Hold,FVector(20,r*5,-3),FVector(.4,-r*.9,0));return Grasp(s,2,FVector(14,r*3,1),FVector(.05,-r*.85,.45),FVector(-1,0,0),9,2.6);
   case ECarry::Side:return Grasp(s,2,FVector(8,r*27,-50),FVector(.25,-r*.05,-1),FVector(.1,-r,0),8.2,3.4);
   case ECarry::Belt:return Grasp(s,2,FVector(13,r*17,-40),FVector(.7,-r*.5,-.4),FVector(-.3,-r,.1),8.2,3.4);
   default:return Grasp(s,1,FVector(37,r*9,-9),FVector(.35,-r*.35,.8),FVector(-.55,-r*.75,.15),11,3);}
  // A thing with a hold of its own is taken where it rests, exactly as it will lie in the hand: nothing slides when the fingers close.
  if(const FThing* H=Holdable(G);H&&H->P->Phone){const auto& K=Receiver();const FTransform X=Resting(*H);const FQuat In=B.Stage.GetRotation().Inverse()*X.GetRotation()*TurnIn(s,K).Inverse();FHand Q;Q.On=true;Q.Q=In.GetNormalized();Q.P=B.Stage.InverseTransformPosition(X.TransformPosition(H->Middle))-Q.Q.RotateVector(Side_(s,K.Middle));Q.Elbow=FVector(-.05,.35,-1);Q.Ease=1;return Q;}
  const FVector Top=B.Rig?B.Stage.InverseTransformPosition(B.Bone(s?SArmR:SArmL).GetLocation()):FVector(0,r*18,145),Asker=B.Stage.GetLocation()+B.Stage.GetRotation().RotateVector(FVector(10,r*20,145));
  FVector Want=At(G.What,&Asker); // the nearer shoulder, chosen once: it stays the same one when they turn round
  if(G.What.Kind==FSpot::Person&&G.What.Part==EPart::Shoulder)if(const auto O=Body(G.What.Id);O&&O->Rig){const FVector Le=O->Bone(SArmL).GetLocation(),Ri=O->Bone(SArmR).GetLocation();bool* Left=B.Touch[s].Find(G.T);if(!Left)Left=&B.Touch[s].Add(G.T,FVector::DistSquared(Want,Le)<FVector::DistSquared(Want,Ri));Want=At(G.What,*Left?&Le:&Ri);}
  // While the thing is in this very hand, the place it was taken from counts: a hand does not run after itself.
  if(G.What.Kind==FSpot::Prop&&Things.IsValidIndex(G.What.Id)){const auto& Q=*Things[G.What.Id]->P;const int32 q=LastAt(Q.Keys,T);if(q>=0&&Q.Keys[q].By==B.A->Id&&(Q.Keys[q].Hand==Right)==(s==1)){if(!B.Before[s].IsZero())Want=B.Before[s];}else B.Before[s]=Want;}
  const FVector L=B.Stage.InverseTransformPosition(Want);FVector D=L-Top;D=D.GetSafeNormal(1e-3,FVector::ForwardVector);FVector Flat(D.X,D.Y,0);Flat=Flat.GetSafeNormal(1e-3,FVector::ForwardVector);const FVector In(0,-r,0),Up(0,0,1);const bool Someone=G.What.Kind==FSpot::Person;
  // A glass: the hand goes to where it can close round it, and with a glass in it the glass arrives at the place, not the wrist.
  {const FThing* U=Holdable(G);FVector Middle=L;if(U)Middle=B.Stage.InverseTransformPosition(U->Key>0?Want:Resting(*U).TransformPosition(U->Middle));else{U=InHand(B,s,G.T-.02f);if(U&&!U->Hold->Stands)U=nullptr;}
   if(U)return Upright(s,0,*U->Hold,Middle,Flat+In*.5);}
  double Along=8.2,Out=3.4;FVector F,P;
  switch(G.Grip){
  case EGrip::Flat:Along=9;Out=2.5;if(Someone&&G.What.Part==EPart::Back){F=In*.85+Up*.25+D*.2;const auto O=Body(G.What.Id);P=O&&O->Rig?B.Stage.InverseTransformPosition(O->Bone(SSpine2).GetLocation())-L:-Flat;P.Z*=.3;}else if(Someone){F=D*.8+Flat*.5;P=-Up+D*.25;}else{F=Up*.92+Flat*.12-In*.18;P=Flat;}break;
  case EGrip::Point:Along=16;Out=5;F=D;P=-Up*.85+In*.4;break;
  case EGrip::Pinch:Along=13.2;Out=2.6;F=D*.95-Up*.12;P=In*.8-Up*.45;break;
  case EGrip::Rest:Along=9;Out=2.6;F=Flat*.9-Up*.1;P=-Up;break;
  default:F=D*.8+Flat*.25+Up*.12+In*.15;P=In;}
  if(G.Posed){const FQuat Q=B.Stage.GetRotation();F=Q.UnrotateVector(G.Fingers);P=Q.UnrotateVector(G.Facing);}
  // The place of a hand on something of the map is written by eye. The hand looks for the surface itself, on its way and until it lies there, because he still turns and steps meanwhile: along the palm, or along the finger that points.
  double Off=0;if(!Someone&&G.What.Kind!=FSpot::Prop&&World&&(G.Grip==EGrip::Flat||G.Grip==EGrip::Rest||G.Grip==EGrip::Point||G.Grip==EGrip::Pinch)){const bool Tip=G.Grip==EGrip::Point||G.Grip==EGrip::Pinch;const FVector Way=(Tip?F:P).GetSafeNormal();
   const float* Had=B.Found[s].Find(G.T);if(Had)Off=*Had;if((!Had||(T<G.T+G.Len+.3f&&T>G.T))&&B.Rig&&!Way.IsZero()){const FVector From=B.Stage.TransformPosition(L),To=B.Stage.GetRotation().RotateVector(Way);double Best=11;for(int32 i=0;i<2&&Best>=11;i++){TArray<FHitResult> All;FCollisionQueryParams Q(NAME_None,i==0);FCollisionObjectQueryParams O(ECC_WorldStatic);O.AddObjectTypesToQuery(ECC_WorldDynamic);World->LineTraceMultiByObjectType(All,From-To*11,From+To*11,O,Q);
      for(const auto& H:All)if(!H.bStartPenetrating&&(H.ImpactNormal|To)<-.4&&H.GetActor()!=C){const double Is=(H.ImpactPoint-From)|To;if(FMath::Abs(Is)<FMath::Abs(Best))Best=Is;}}
    const bool First=!Had;if(First)Off=FMath::Abs(Best)<11?Best:0;else if(FMath::Abs(Best)<11)Off=FMath::Lerp(Off,Best,1-FMath::Exp(-14*FMath::Clamp(double(T-Was),0.,.1)));B.Found[s].Add(G.T,float(Off));if(First&&FMath::Abs(Off)>1)UE_LOG(LogTemp,Display,TEXT("HANDS %.2f %d%s: moved %.1f cm onto what is there"),T,B.A->Id,s?TEXT("R"):TEXT("L"),Off);}
   return Grasp(s,0,L+Way*Off,F,P,Along,Out);}
  return Grasp(s,0,L,F,P,Along,Out);
 }
 static FTransform AimHold(int32 Tool){return Tool==2||Tool==4?FTransform(FQuat::Identity,FVector(43,4,11)):FTransform(FQuat::Identity,FVector(Tool==3?24:26,11,8));}
 static FTransform LowHold(int32 Tool){return Tool==2||Tool==4?FTransform(FRotator(-38,-12,0),FVector(34,2,-19)):FTransform(FRotator(-25,-42,8),FVector(18,13,-15));}
 static FHand OnGun(int32 s,const FTransform& Hold,int32 Tool,const FRig* R=nullptr){ // the same places as in play (Survivor.inl)
  if(const auto H=R?Night::GripOf(Tool,s,*R):nullptr){ // solved on the real gun (Grip.h), the same as Night::TakeGun
   FHand O;O.On=O.Gun=true;O.Space=2;O.P=Hold.TransformPosition(H->P);O.Q=Hold.GetRotation()*H->Q;O.Elbow=FVector(-.1,.75,-1);O.Ease=.5f;
   if(Tool==3||Tool==5){const double Off=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Hold.GetRotation().GetAxisX().X,-1.,1.))),Shoulder=1-FMath::SmoothStep(4.,64.,Off);O.Elbow=s?FVector(-.2,FMath::Lerp(.15,.5,Shoulder),-1):FVector(-.05,FMath::Lerp(.85,.5,Shoulder),-.9);
    if(!s){const auto F=Night::FrontGrip(Tool,*R,1-Shoulder);O.P=Hold.TransformPosition(F.P);O.Q=Hold.GetRotation()*F.Q;}}
   O.Q=(O.Q*R->Grasp[s]*R->Align[s?SHandR:SHandL].Inverse()).GetNormalized();return O;}
  const auto Grip=[&](const FVector& M,FVector F,FVector P){F.Normalize();P=(P-F*(P|F)).GetSafeNormal();FHand H;H.On=true;H.Space=2;if(!s)H.Elbow=Tool==2||Tool==4?FVector(-.05,.8,-.8):FVector(-.05,.85,-.9); /* the front arm stays outside the body */ H.P=Hold.TransformPosition(M-F*8.2-P*3.4);H.Q=Hold.GetRotation()*FRotationMatrix::MakeFromYZ(s?F:-F,-P).ToQuat();return H;};
  if(s)return Grip(FVector(-2.2,.2,-5),FVector(.86,-.10,-.46),FVector(-.1,-1,-.1));
  return Tool==2||Tool==4?Grip(FVector(-.6,-.8,-6.6),FVector(.82,.34,-.40),FVector(.1,1,.15)):Grip(FVector(Tool==3?28:19,0,Tool==3?-2.2:-.6),FVector(.62,.60,.34),FVector(-.1,.35,.93));
 }
 void Hands(FBody& B,FActPose& W,float D){
  const auto& A=*B.A;const int32 g=LastAt(A.Guns,T);const auto Of_=[&](int32 i){return i<0?EGun::Away:EGun(int32(A.Guns[i].V+.5f));};const EGun Now=Of_(g),Old=Of_(g-1);const int32 Tool=g<0?2:Now==EGun::Away&&g>0?A.Guns[g-1].I:A.Guns[g].I;const float K=g<0?1.f:Soft((T-A.Guns[g].T)/FMath::Max(.1f,A.Guns[g].Len));
  const FRig* Own_=Night::NewGrips()&&B.Rig&&Night::GripOf(Tool,1,*B.Rig)?B.Rig.Get():nullptr;W.Gun=Own_?Tool:-1;
  const auto Hold=[&](EGun H){return Own_?Night::Carriage(Tool,H==EGun::Up?Night::StanceAim:Night::StanceLow,false):H==EGun::Up?AimHold(Tool):LowHold(Tool);};
  const auto Stand_=[&](const FTransform& H,float Share){const bool Long=Own_&&(Tool==3||Tool==5);W.Round=Long?Night::GoneRound(H,Tool):0;W.Blade=Long?34*(1-W.Round)*Share:0;W.Butt=Long?H.TransformPosition(Night::StockOf(Tool)):FVector::ZeroVector;W.Sight=H.TransformPosition(Night::SightOf(Tool));};
  for(int32 s=0;s<2;s++){
   FHand From,To;float V=1;
   if(Now!=EGun::Away&&Old!=EGun::Away){FTransform H;H.Blend(Hold(Old),Hold(Now),K);To=From=OnGun(s,H,Tool,Own_);Stand_(H,1);}else{Stand_(Hold(Now!=EGun::Away?Now:Old),Now!=EGun::Away?K:Old!=EGun::Away?1-K:0);if(Old!=EGun::Away)From=OnGun(s,Hold(Old),Tool,Own_);if(Now!=EGun::Away)To=OnGun(s,Hold(Now),Tool,Own_);V=K;}
   const auto& Goals=A.Goals[s];if(const int32 i=LastAt(Goals,T);i>=0){const FHand Gun=K>.5f?To:From;const auto Pick=[&](int32 j){if(j<0)return Gun;const FHand H=Goal(B,s,Goals[j]);return H.On?H:Gun;};From=Pick(i-1);To=Pick(i);V=Grab((T-Goals[i].T)/Goals[i].Len);if(Goals[i].Way)W.Hand[s].Bow=Goals[i].Way!=1?FVector(-.95,.3,.3):To.P.Z>112?FVector(.1,.55,-.6):FVector(-.1,.35,.75);
    // The bones are those of the last picture, so they are held against what the last picture wanted.
    if(V>=1&&Goals[i].On&&!Goals[i].Own&&B.Rig&&!B.Fresh){const FVector Wish=B.Stage.TransformPosition(To.P);const FTransform Hand=B.Bone(s?SHandR:SHandL);const auto Tell=[&](const TCHAR* What,double Off,const FVector& Aim){B.Missed=float(Off);const FVector L=B.Stage.InverseTransformPosition(Aim),Top=B.Stage.InverseTransformPosition(B.Bone(s?SArmR:SArmL).GetLocation()),Is=B.Stage.InverseTransformPosition(Hand.GetLocation());
      B.MissedHow=FString::Printf(TEXT("%s %s, wants %.0f %.0f %.0f, is at %.0f %.0f %.0f, shoulder %.0f %.0f %.0f"),s?TEXT("right"):TEXT("left"),What,L.X,L.Y,L.Z,Is.X,Is.Y,Is.Z,Top.X,Top.Y,Top.Z);};
     if(!Jumped&&B.AimedFor[s]==Goals[i].T){const double Off=FVector::Dist(B.Aimed[s],Hand.GetLocation()),Leap=FVector::Dist(B.Aimed[s],Wish);if(Off>5.5&&Off>B.Missed)Tell(TEXT("is short"),Off,B.Aimed[s]);if(Leap>12&&Leap>B.Missed){Tell(TEXT("jumps"),Leap,Wish);}}
     B.Aimed[s]=Wish;B.AimedFor[s]=Goals[i].T;}else B.AimedFor[s]=-1;
    if(V>=1&&!Jumped&&Goals[i].On&&Goals[i].Own&&Goals[i].Where==ECarry::Ear&&B.Rig&&!B.Fresh)if(const double Off=FVector::Dist(B.Bone(SHead).TransformPosition(To.P),B.Bone(s?SHandR:SHandL).GetLocation());Off>3&&Off>B.Missed){B.Missed=float(Off);B.MissedHow=FString::Printf(TEXT("the receiver is off the ear by %.1f"),Off);}}
   {const float On_=To.On&&To.Gun?1.f:0.f;B.Gripped[s]=Jumped?On_:FMath::Lerp(On_,B.Gripped[s],FMath::Exp(-11*D));W.Grip[s]=B.Gripped[s];}
   auto& H=W.Hand[s];H.W=V;H.From=From.On;H.FromSpace=From.Space;H.A=From.P;H.QA=From.Q;H.To=To.On;H.ToSpace=To.Space;H.B=To.P;H.QB=To.Q;H.Elbow=FMath::Lerp(From.Elbow,To.Elbow,double(V));H.Ease=FMath::Lerp(From.Ease,To.Ease,V);
   static const float Shapes[][5]={{.12f,.20f,.26f,.32f,.36f},{.05f,.03f,.04f,.05f,.08f},{.55f,.60f,.62f,.65f,.68f},{.55f,.46f,.52f,.62f,.70f},{.80f,.95f,.95f,.95f,.95f},{.60f,.03f,.80f,.86f,.88f},{.50f,.42f,.60f,.65f,.68f},{.02f,.15f,.13f,.15f,.20f}};
   // Fingers do not move as one: the middle ones close first and the thumb last, and they let go from the little finger on.
   static const float Closes[5]={.12f,.05f,0,.02f,.07f},Order[5]={.11f,.085f,.055f,.03f,0},Lead=.16f; // round a handle the little finger comes first, the forefinger and the thumb last, and all of it begins on the last ten centimetres of the way
   const auto GripAt=[&](float At){const int32 c=LastAt(A.Curls[s],At),q=LastAt(Goals,At);return c>=0&&(!Goals.Num()||q<0||Goals[q].On||A.Curls[s][c].Grip!=EGrip::Rest)?A.Curls[s][c].Grip:Now!=EGun::Away?EGrip::Gun:EGrip::Rest;};
   for(int32 f=0;f<5;f++){B.Curl[s][f]=FMath::Lerp(Shapes[int32(GripAt(T-Closes[f]))][f]+.02f*FMath::Sin(T*.7f+f+s*2+B.Seed),B.Curl[s][f],Jumped?0.f:FMath::Exp(-13*D));W.Curl[s][f]=B.Curl[s][f];}
   // A receiver in this hand, or just put back with the hand still on it: until the fingers open or the hand goes elsewhere.
   const auto Shut=[&](float At)->const FHeldShape*{for(const auto& Q:Things)if(Q->Hold&&Q->C){const auto& Keys=Q->P->Keys;const int32 q=LastAt(Keys,At);const auto Mine_=[&](int32 k){return k>=0&&Keys[k].By==A.Id&&(Keys[k].Hand==Right)==(s==1);};if(Mine_(q))return Q->Hold;if(!Mine_(q-1))continue;
     float Until=1e6f;for(const auto& C:A.Curls[s])if(C.T>Keys[q].T&&(C.Grip==EGrip::Open||C.Grip==EGrip::Rest))Until=FMath::Min(Until,C.T);for(const auto& G:Goals)if(G.T>Keys[q].T)Until=FMath::Min(Until,G.T);if(At<Until)return Q->Hold;}return nullptr;};
   const auto Holds_=Shut(T+Lead);if(Holds_)B.Shape[s]=Holds_;const auto& Firm=B.Shape[s]?*B.Shape[s]:Receiver();const EGrip Shape=GripAt(T);
   for(int32 f=0;f<5;f++){const float To_=Shut(Holds_?T+Lead-Order[f]:T-.11f+Order[f])?1.f:0.f,K_=Jumped?0.f:FMath::Exp(-20*D),L_=Jumped?0.f:FMath::Exp(-13*D);B.Solved[s][f]=FMath::Lerp(To_,B.Solved[s][f],K_);
    B.Loose[s][f]=FMath::Lerp(To_>0||Shape==EGrip::Open||Shape==EGrip::Point?1.f:0.f,B.Loose[s][f],L_);W.Solved[s][f]=FMath::Max(B.Loose[s][f],B.Solved[s][f]);
    for(int32 j=0;j<3;j++){auto& R_=B.Ready[s][f][j];const FQuat4f Want_=(Shape==EGrip::Point?OneKey():HalfOpen()).Joint[f][j];R_=Jumped||B.Loose[s][f]<.02f?Want_:FQuat4f::Slerp(Want_,R_,L_);W.Joint[s][f][j]=Side_(s,FQuat4f::Slerp(R_,Firm.Joint[f][j],B.Solved[s][f]));}}
   if(static const bool Log=FParse::Param(FCommandLine::Get(),TEXT("HandLog"));Log&&B.Rig&&!B.Fresh&&LastAt(Goals,T)>=0&&Goals[LastAt(Goals,T)].Way){const FVector Is=B.Bone(s?SHandR:SHandL).GetLocation();float Gap=-1;if(To.On&&To.Space==0)Gap=float(FVector::Dist(Is,B.Stage.TransformPosition(To.P)));else if(To.On&&To.Space==1)Gap=float(FVector::Dist(Is,B.Bone(SHead).TransformPosition(To.P)));
    const FQuat Turn_=(To.Space==1?B.Bone(SHead).GetRotation():B.Stage.GetRotation())*To.Q;const float Bent=To.On&&To.Space<2?float(FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp((Is-B.Bone(s?SForearmR:SForearmL).GetLocation()).GetSafeNormal()|Turn_.RotateVector(FVector(0,s?1:-1,0)),-1.,1.)))):-1; // the wrist, once the hand is there
    const FVector Top_=B.Stage.InverseTransformPosition(B.Bone(s?SArmR:SArmL).GetLocation()),Joint_=B.Stage.InverseTransformPosition(B.Bone(s?SForearmR:SForearmL).GetLocation()),Here_=B.Stage.InverseTransformPosition(Is),Points_=B.Stage.GetRotation().UnrotateVector(Turn_.RotateVector(FVector(0,s?1:-1,0)));
    UE_LOG(LogTemp,Display,TEXT("ARM %.3f %d%s %.1f %.1f %.1f  %.1f %.1f %.1f  %.1f %.1f %.1f  %.3f %.3f %.3f"),T,B.A->Id,s?TEXT("R"):TEXT("L"),Top_.X,Top_.Y,Top_.Z,Joint_.X,Joint_.Y,Joint_.Z,Here_.X,Here_.Y,Here_.Z,Points_.X,Points_.Y,Points_.Z);
    UE_LOG(LogTemp,Display,TEXT("HAND %.3f %d%s way %d done %.3f at %.2f %.2f %.2f speed %.0f left %.2f bend %.0f fingers %.2f %.2f %.2f %.2f %.2f"),T,A.Id,s?TEXT("R"):TEXT("L"),Goals[LastAt(Goals,T)].Way,V,Is.X,Is.Y,Is.Z,D>0?FVector::Dist(Is,B.Was_[s])/D:0.,Gap,Bent,B.Solved[s][0],B.Solved[s][1],B.Solved[s][2],B.Solved[s][3],B.Solved[s][4]);B.Was_[s]=Is;}
  }
  if(!Visual||!B.Rig)return;
  const EGun Seen_=K>.45f?Now:Old;if(Seen_!=EGun::Away&&!B.Guns.Contains(Tool)){
   auto G=NewObject<UStaticMeshComponent>(C);G->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Night/Guns/View/SM_Carry%d.SM_Carry%d"),Tool,Tool),nullptr,LOAD_NoWarn));G->SetCollisionEnabled(ECollisionEnabled::NoCollision);G->SetLightingChannels(true,false,true);G->RegisterComponent();
   G->AttachToComponent(B.Mesh,FAttachmentTransformRules::KeepRelativeTransform,B.Mesh->GetBoneName(B.Rig->Bone[SHandR]));const FTransform H=AimHold(Tool);const FHand R=OnGun(1,H,Tool);
   const FTransform Hung=H.GetRelativeTransform(FTransform(R.Q*B.Rig->Align[SHandR]*B.Rig->Face.Inverse()*B.Rig->Rest[B.Rig->Bone[SHandR]].GetRotation(),R.P));G->SetRelativeTransform(Own_?Night::GunInHand(*B.Rig,Tool,Hung):Hung);B.Guns.Add(Tool,G);}
  for(auto& G:B.Guns)G.Value->SetVisibility(B.Shown&&!B.Close&&Seen_!=EGun::Away&&G.Key==Tool&&!B.Mesh->IsPSOPrecaching()); // never a gun without its man
 }
 // ---------------------------------------------------------------- the body
 int32 ClipFor(EDo Do,uint8 Id) const{static TMap<FString,int32> Known;FString N=TakeOf(Do).Name;if(Do==EDo::Stand&&Id%2==0)N=TEXT("Shift");if(auto K=Known.Find(N))return *K;const int32 i=TakeNamed(*N);Known.Add(N,i);return i;}
 static float Gone(const FSeg& S,float Time,float Seed){
  const auto K=ClipOf(S.Clip);if(!K)return 0;const float F=(S.From+(Time-S.T)*S.Speed)*30;if(K->Kind<=7)return F+Seed*K->Frames;
  if(S.Do==EDo::Feed){const float N=K->Frames-1,X=FMath::Fmod(F*.8f+Seed*N,2*N);return X>N?2*N-X:X;}if(S.Do==EDo::Claw)return FMath::Min(F,K->Frames*.42f+2.5f*FMath::Sin(Time*3+Seed*9));return FMath::Clamp(F,0.f,float(K->Frames-1));
 }
 void Plan(FBody& B){
  FSeg Rest;Rest.Clip=ClipFor(Gone_(*B.A)?EDo::Shuffle:EDo::Stand,B.A->Id);Rest.T=-10;Rest.Do=Gone_(*B.A)?EDo::Shuffle:EDo::Stand;
  for(int32 i=0;i<B.A->Acts.Num();i++){const auto& Q=B.A->Acts[i];FSeg S;S.T=Q.T;S.Blend=Q.Blend<=.021f?.0001f:FMath::Max(.05f,Q.Blend);/* .02 means at once: with a cut nobody is seen on the way */S.Speed=Q.Speed;S.From=Q.From;S.Do=Q.What;S.Clip=ClipFor(Q.What,B.A->Id);if(i==0&&Q.T<=0)S.T=-10;
   if(i==0&&Q.T<=0&&TakeOf(Q.What).Back)S.T=0;B.Acts.Add(S);if(!TakeOf(Q.What).Back){Rest=S;continue;}
   const auto K=ClipOf(S.Clip);const float End=S.T+(K?K->Frames/30.f-S.From:1)/FMath::Max(.1f,S.Speed)-.5f;if(i+1<B.A->Acts.Num()&&B.A->Acts[i+1].T<=End)continue;FSeg R=Rest;if(!TakeOf(R.Do).Plant&&Q.What==EDo::Rise){R.Do=EDo::Stand;R.Clip=ClipFor(EDo::Stand,B.A->Id);}R.T=End;R.Blend=.5f;R.From=0;B.Acts.Add(R);Rest=R;}
  if(B.Acts.IsEmpty())B.Acts.Add(Rest);
  for(const auto& Q:B.A->Arms){FSeg S;S.T=Q.T;S.Blend=.35f;S.Speed=Q.Speed;S.From=Q.From;S.Len=Q.Len;S.Weight=Q.Weight;S.Do=Q.What;S.Clip=ClipFor(Q.What,B.A->Id);B.Arms.Add(S);}
 }
 static bool Sits(EDo Do){return Do==EDo::Sit||Do==EDo::Stool||Do==EDo::StoolLow;}
 // The seat nearest to somebody who sits down there. Nobody is moved further than this.
 void TakeSeat(FBody& B,int32 Act,const FVector& P){
  B.Chair=FChair();B.Chair.Act=Act;double Best=80;if(Field)for(const auto& K:ChairKinds())if(const auto M=Field->Marks.Find(K.Mark)){
   FSpot Q;Q.P=M->P;Q.Yaw=M->Yaw;if(const auto On=M->On.Get()){Q.On=On;Q.Was=On->GetComponentTransform();Q.P=Q.Was.TransformPosition(M->P);Q.Yaw=FRotator::NormalizeAxis(Q.Was.Rotator().Yaw+M->Yaw);}
   Q.P+=FRotator(0,Q.Yaw,0).RotateVector(FVector(K.Ahead,K.Right,0));Q.Yaw=FRotator::NormalizeAxis(Q.Yaw+K.Yaw);const double Far=FVector::Dist2D(Q.P,P);if(Far<Best&&FMath::Abs(Q.P.Z-P.Z)<110){Best=Far;Q.P+=FRotator(0,Q.Yaw,0).Vector()*K.Front;B.Chair.Is=&K;B.Chair.At=Q;}}
  UE_LOG(LogTemp,Display,TEXT("SEAT %.2f %d: %s"),T,B.A->Id,B.Chair.Is?*FString::Printf(TEXT("%s, %.0f cm from where they were put"),B.Chair.Is->Mark,Best):TEXT("sits on nothing that is known"));
 }
 // Two people who touch: cloth gives by three centimetres, a head or a throat by none. What is more than that moves both of them apart, whoever wrote the scene; those who sit only along their bench.
 void KeepApart(float D){
  static constexpr struct {int32 From,To;double Thick;} L[]={{SThighL,SCalfL,7.5},{SThighR,SCalfR,7.5},{SArmL,SForearmL,4.6},{SArmR,SForearmR,4.6},{SPelvis,SSpine2,11},{SNeck,SHead,5.5},{SHead,SHead,8}};
  const int32 N=UE_ARRAY_COUNT(L);const auto End=[&](const FBody& B,int32 i,bool To){return i==N-1?B.Bone(SHead).TransformPosition(FVector(1,0,8)):B.Bone(To?L[i].To:L[i].From).GetLocation();};const auto Is=[&](const FBody& B){return B.A->Id<WhoCount&&B.Rig&&B.Mesh&&B.Shown&&!B.Fresh;};
  if(Jumped){for(auto& B:Bodies)B->Aside=FVector::ZeroVector;return;}TArray<FVector,TInlineAllocator<16>> Push;Push.Init(FVector::ZeroVector,Bodies.Num());TArray<bool,TInlineAllocator<16>> Near;Near.Init(false,Bodies.Num());
  for(int32 a=0;a<Bodies.Num();a++)for(int32 b=a+1;b<Bodies.Num();b++){const FBody &A=*Bodies[a],&B=*Bodies[b];if(!Is(A)||!Is(B))continue;const FVector PA=A.Bone(SPelvis).GetLocation(),PB=B.Bone(SPelvis).GetLocation();if(FVector::Dist(PA,PB)>130)continue;double Most=-9;FVector Heads=FVector::ZeroVector;
   for(int32 i=0;i<N;i++)for(int32 j=0;j<N;j++){FVector P,Q;FMath::SegmentDistToSegmentSafe(End(A,i,false),End(A,i,true),End(B,j,false),End(B,j,true),P,Q);const double Is_=L[i].Thick*A.Size+L[j].Thick*B.Size-FVector::Dist(P,Q)-(i>=N-2||j>=N-2?0:2.5);if(Is_>Most){Most=Is_;Heads=i>=N-2&&j>=N-2?End(A,N-1,false)-End(B,N-1,false):FVector::ZeroVector;}}
   if(Most>-2)Near[a]=Near[b]=true;if(Most<=0)continue;FVector Way(PA.X-PB.X,PA.Y-PB.Y,0);Heads.Z=0;if(Heads.Size()>3)Way=Heads; /* in an embrace two heads make room sideways, past each other */if(!Way.Normalize())Way=FVector(1,0,0);Push[a]+=Way*Most*.5;Push[b]-=Way*Most*.5;}
  for(int32 i=0;i<Bodies.Num();i++){auto& B=*Bodies[i];if(Near[i])B.Aside+=Push[i]*(1-FMath::Exp(-9*D));else B.Aside*=FMath::Exp(-.8*D);const bool Sat=B.Chair.On>.5f;if(Sat){const FVector S(-B.Chair.Ahead.Y,B.Chair.Ahead.X,0);B.Aside=S*(B.Aside|S);}B.Aside=B.Aside.GetClampedToMaxSize(Sat?8:18);}
 }
 void Pose(FBody& B,float D){
  const auto& A=*B.A;FActPose W;const FPlace Now=StepAt(A,LastAt(A.Steps,T),T);const bool Snap=Jumped||B.Fresh;
  FVector P=Now.P;double Z;if(!Now.High){if(FVector::DistSquared(P,B.GroundAt)>4){B.GroundAt=P;if(Floor(P,Z))B.GroundZ=float(Z-P.Z);}P.Z+=B.GroundZ;}
  {const int32 q=FMath::Max(0,LastAt(B.Acts,T));const bool Is=B.Acts.IsValidIndex(q)&&Sits(B.Acts[q].Do),Did=q>0&&Sits(B.Acts[q-1].Do);const float V=q>0&&B.Acts[q].Blend>.021f?Soft((T-B.Acts[q].T)/B.Acts[q].Blend):1;/* at once means from the very first picture after the cut */B.Chair.On=Is&&Did?1:Is?V:Did?1-V:0;
   if(Is&&!Did&&B.Chair.Act!=q)TakeSeat(B,q,P);else if(Is&&Did&&(B.Chair.Act<0||FVector::Dist2D(Fixed(B.Chair.At),P)>130))TakeSeat(B,q,P);
   if(!B.Chair.Is)B.Chair.On=0;if(B.Chair.On>0){auto& C_=B.Chair;const auto& K_=*C_.Is;const FVector E=Fixed(C_.At);C_.Ahead=FRotator(0,FixedYaw(C_.At),0).Vector();C_.Edge=E;C_.Ground=E.Z;C_.Top=E.Z+K_.Up;
    const FVector Side=FVector(-C_.Ahead.Y,C_.Ahead.X,0);const double Off=FMath::Clamp((P-E)|Side,-FMath::Max(0.,K_.Half-(K_.Half>22?6:17)),FMath::Max(0.,K_.Half-(K_.Half>22?6:17)));C_.Fore=FCString::Strncmp(K_.Mark,TEXT("heli"),4)==0?FMath::Clamp(((P-E)|C_.Ahead)+K_.Front,0.,14.):0;/* on the bench of the helicopter a child sits nearer to the edge, so that an arm fits behind */FVector To=E-C_.Ahead*(K_.Deep-C_.Fore)+Side*Off;To.Z=E.Z;P=FMath::Lerp(P,To,double(C_.On));}}P+=B.Aside;
  if(!Snap&&D>0){if(FMath::Abs(P.Z-B.At.P.Z)<60)P.Z=FMath::Lerp(P.Z,B.At.P.Z,FMath::Exp(-14*D));B.Speed=(P-B.At.P)/D;}else B.Speed=FVector::ZeroVector;
  B.At=Now;B.At.P=P;B.Stage=FTransform(FRotator(0,Now.Yaw,0),P,FVector(B.Size));B.Shown=true;for(const auto& S:A.Shows)if(S.T<=T&&S.T>=0)B.Shown=S.V>.5f;
  if(!Visual||!B.Rig)return;
  const int32 i=LastAt(B.Acts,T);const FSeg& Act=B.Acts[FMath::Max(0,i)];const float K=Soft((T-Act.T)/Act.Blend);const FTake& Take=TakeOf(Act.Do);
  int32 m=0;if(i>0&&K<1){const auto& O=B.Acts[i-1];W.Body[m++]={O.Clip,Gone(O,T,B.Seed),1};}W.Body[m]={Act.Clip,Gone(Act,T,B.Seed),m?K:1};
  if(Now.Walking){
   const bool Fast=Now.Pace>300;const TCHAR* Gait=Gone_(A)?Fast?TEXT("Zombie_FR"):Take.Gait?Take.Gait:TEXT("Zombie_FW"):Fast?TEXT("Run"):TEXT("Walk");static TMap<FString,int32> Known;int32* G=Known.Find(Gait);if(!G)G=&Known.Add(Gait,TakeNamed(Gait));
   if(const auto L=ClipOf(*G)){const float Own=L->Distance*B.Rig->Leg*B.Size*30/L->Frames,Quick=Now.Pace/FMath::Max(20.f,Own);W.Stretch=FMath::Clamp(FMath::Pow(Quick,.55f),.7f,1.45f);W.Body[2]={*G,L->Onset+Now.Gone/(L->Distance*B.Rig->Leg*B.Size*W.Stretch)*L->Frames,Soft(FMath::Min(Now.In/.35f,Now.Left/.4f))};W.Moving=W.Body[2].W>.35f;}
  }
  for(int32 a=0,n=0;a<B.Arms.Num()&&n<2;a++){const auto& S=B.Arms[a];const float V=Soft(FMath::Min((T-S.T)/.4f,(S.T+S.Len-T)/.5f));if(V>0)W.Arms[n++]={S.Clip,Gone(S,T,0),V*S.Weight};}
  W.Plant=Take.Plant&&(K>.5f||i<1||TakeOf(B.Acts[i-1].Do).Plant);W.Flow=B.Speed.SizeSquared()<FMath::Square(260.)?B.Speed:FVector::ZeroVector;
  if(B.Chair.On>0){const auto& C_=B.Chair;W.Seat=C_.On;W.Hips=float((C_.Top-P.Z)/B.Size)+10;W.Edge=float((C_.Is->Deep-C_.Fore)*FMath::Max(.3,C_.Ahead|B.Stage.GetRotation().GetForwardVector())/B.Size);W.Rail=float(C_.Is->Rail/B.Size);W.Ring=float(C_.Is->Ring/B.Size);if(C_.On>.5f)W.Plant=true;} // 10: from the joint of the hip to the seat of the trousers, measured at the models
  else{const auto Rests=[](EDo Do){return Do==EDo::Kneel||Do==EDo::Feed||Do==EDo::Lie?1.f:Do==EDo::Drop||Do==EDo::Fall||Do==EDo::Rise?-1.f:0.f;};const float Is=Rests(Act.Do),Did=i>0?Rests(B.Acts[i-1].Do):Is;W.Rest=i>0?FMath::Lerp(Did,Is,K):Is;W.Keeps=Act.Do!=EDo::Kneel;W.Legs=Act.Do==EDo::Feed||Act.Do==EDo::Kneel;if(const auto L=ClipOf(Act.Clip);L&&(Act.Do==EDo::Drop||Act.Do==EDo::Fall))W.Limp=float(FMath::SmoothStep(.6,.97,double(Gone(Act,T,B.Seed))/FMath::Max(1,L->Frames-1)));}
  // breath
  const int32 b=LastAt(A.Breaths,T);const float Rate=Val(A.Breaths,T,15,&FActing::FKey::V),Depth=b>=0?Val(A.Breaths,T,1,&FActing::FKey::W):1;const float Before=B.Breath;B.Breath+=D*Rate/60;const float X=FMath::Frac(B.Breath);W.Breath=Gone_(A)?0:Depth*(X<.42f?FMath::Lerp(-1.f,1.f,Soft(X/.42f)):FMath::Lerp(1.f,-1.f,Soft((X-.42f)/.5f)));
  if(!Gone_(A)&&Val(Sheet.Colds,T,0,&FScene::FKey::V)>.5f&&FMath::Frac(Before)<.48f&&X>=.48f&&B.Shown&&!B.Fresh)if(auto F=AGunFX::Get(World)){const FVector M=Part(B,EPart::Mouth,FVector(3,0,0));F->Steam(M,B.Bone(SHead).GetRotation().GetForwardVector()-FVector(0,0,.2),.10f+.07f*Depth);}
  // posture
  float Kick=0;for(float S:A.Shots)if(S<=T)Kick=FMath::Max(Kick,FMath::Exp(-(T-S)*9));
  // What somebody feels is in the back, the shoulders and the head as well, not only in the face: stoop, shoulders up, head down.
  static const float Bearing[int32(EFeel::Count)][3]={{0,0,0},{1,0,0},{2,2,2},{3,6,0},{-4,8,-2},{8,1,11},{2,-3,3},{-2,0,-3},{4,3,-1},{-1,0,-1},{0,1,0},{6,-2,5},{1,1,3}};
  float Carried[3]={0,0,0};if(const int32 q=LastAt(A.Feels,T);q>=0&&!Gone_(A)){const float V=Soft((T-A.Feels[q].T)/FMath::Max(.5f,A.Feels[q].Len*1.6f));for(int32 j=0;j<3;j++){const auto Is=[&](int32 k){return k<0?0.f:Bearing[FMath::Clamp(A.Feels[k].I,0,int32(EFeel::Count)-1)][j]*A.Feels[k].V;};Carried[j]=FMath::Lerp(Is(q-1),Is(q),V);}}
  // At the telephone the head stays up, the receiver has been brought to it: what he feels is in brows, eyes and mouth.
  float Calls=0;for(int32 s=0;s<2;s++){const auto& Q=A.Goals[s];const int32 q=LastAt(Q,T);const auto Ear=[&](int32 k){return k>=0&&Q[k].On&&Q[k].Own&&Q[k].Where==ECarry::Ear?1.f:0.f;};if(q>=0)if(const float To_=FMath::Lerp(Ear(q-1),Ear(q),Soft((T-Q[q].T)/Q[q].Len));To_>Calls){Calls=To_;W.Tilt=(s?8.f:-8.f)*Calls;}}W.Crane=12*Calls; // the head comes the last bit to meet it
  Carried[0]*=1-.6f*Calls;Carried[2]*=1-.9f*Calls;
  W.Shrug=Carried[1];W.Bow=Carried[2];
  W.Spine=FQuat4f(FRotator3f(-Carried[0]-3.5f*Calls-Val(A.Leans,T,0,&FActing::FKey::V)+3.5f*Kick,0,Val(A.Leans,T,0,&FActing::FKey::W)));W.Drop=Val(A.Sinks,T,0,&FActing::FKey::V);
  // the look: the eyes are there at once, the head follows, and the chest a little
  const int32 g=LastAt(A.Gazes,T);const int32 u=LastAt(A.Guns,T);const bool Aims=u>=0&&A.Guns[u].V>1.5f;const FVector Eyes=Part(B,EPart::Eyes,FVector::ZeroVector),Ahead=B.Stage.GetRotation().GetForwardVector();float Head=0,Chest=0;FVector Way=Ahead;const bool Own=g>=0&&!A.Gazes[g].Ahead&&A.Gazes[g].What.Kind==FSpot::Person&&A.Gazes[g].What.Id==A.Id;
  if(g>=0){const auto& G=A.Gazes[g];Way=G.Ahead?Ahead*300+FVector(0,0,-12):At(G.What,&Eyes)-Eyes;
   if(Own){FVector L=B.Stage.GetRotation().UnrotateVector(Way);L.X=FMath::Max(L.X,20.);Way=B.Stage.GetRotation().RotateVector(L);} // the eyes of someone who bends are in front of his own chest: he looks down at his hand, not round
   if(Way.SizeSquared()<100)Way=Ahead*100;FRotator R=Way.Rotation();R.Yaw+=G.Right;R.Pitch=FMath::Clamp(R.Pitch-G.Down,-70.,60.);Way=R.Vector()*FMath::Max(60.,Way.Size());Head=G.Ahead?.35f:G.Head;Chest=G.Ahead||(G.What.Kind==FSpot::Person&&G.What.Id==A.Id)?0:Aims?.9f:G.Chest;if(Now.Walking)Chest*=.5f;}
  // Nobody looks into the lens: an eye line that would meet it passes beside it, on the side it was already on.
  if(View.Film>.5f&&!Snap){const FVector Lens=(View.P-Eyes).GetSafeNormal(),D=Way.GetSafeNormal();if((Lens|D)>.978){const float Off=FRotator::NormalizeAxis(float(D.Rotation().Yaw-Lens.Rotation().Yaw));FRotator R=Way.Rotation();R.Yaw=Lens.Rotation().Yaw+(Off<0?-12:12);Way=R.Vector()*Way.Size();}}
  // The look turns within the shoulders and never swaps sides behind the back: past a hundred degrees it stays on the side it is on until the body has turned.
  {FRotator R=Way.Rotation();if(Own)R.Pitch=FMath::Max(R.Pitch,-30.);R.Pitch=FMath::Lerp(R.Pitch,FMath::Clamp(R.Pitch,-9.,12.),double(Calls));float Rel=FRotator::NormalizeAxis(float(R.Yaw)-Now.Yaw);if(!Snap)B.Side=FMath::Clamp(B.Side+FRotator::NormalizeAxis(B.StoodYaw-Now.Yaw),-170.f,170.f);B.StoodYaw=Now.Yaw;
   if(!Snap&&FMath::Abs(Rel)>100&&Rel*B.Side<0&&FMath::Abs(B.Side)>25)Rel=B.Side>0?100:-100;Rel=FMath::Clamp(Rel,-100.f,100.f);if(!Snap)Rel=FMath::Lerp(B.Side,Rel,float(FMath::Clamp(Way.Size2D()/22,0.,1.))); // straight down has no side
   if(Snap){B.Side=Rel;B.High=float(R.Pitch);B.Look=Head;B.Chest=Chest;B.LightYaw=Now.Yaw;for(float& Q:B.Turns)Q=0;}else{ // a head has weight: it gets going, is fastest in the middle and settles; the eyes were there long before
    const auto Ease=[&](float& Is,float To_,int32 i,float Time){FMath::CriticallyDampedSmoothing(Is,B.Turns[i],To_,0.f,FMath::Min(D,.05f),Time);};Ease(B.Side,Rel,0,.17f);Ease(B.High,float(R.Pitch),1,.17f);Ease(B.Look,Head,2,.17f);Ease(B.Chest,Chest,3,.36f);}
   B.Gaze=FRotator(B.High,Now.Yaw+B.Side,0).Vector();}
  W.Gazing=B.Look>.01f;W.Gaze=B.Stage.GetRotation().UnrotateVector(B.Gaze);W.Head=B.Look;W.Chest=B.Chest;W.Call=Calls;B.EyeAt=Eyes+Way;
  // speech: a small nod on the stresses, and without a face at least the jaw
  float Loud=0;for(const auto& V:Sheet.Voices)if(V.Who==A.Id&&T>=V.T&&T<V.T+V.Len){const float S=T-V.T;Loud=(.5f+.5f*FMath::Sin(S*21+FMath::Sin(S*7)*2))*(.55f+.45f*FMath::PerlinNoise1D(S*2.3f+B.Seed*50))*FMath::Clamp(FMath::Min(S,V.Len-S)*8,0.f,1.f);W.Nod=-1.8f*FMath::PerlinNoise1D(S*1.7f+B.Seed*31);}
  W.Jaw=B.Real?0:Loud;{const float In_=FMath::Frac(B.Breath);B.Out=FMath::Max(Loud*.8f,In_>.45f?FMath::Sin((In_-.45f)/.55f*UE_PI)*FMath::Clamp(Depth,.3f,1.f):0.f);}
  Hands(B,W,D);
  {const int32 Step_=LastAt(A.Steps,T);const auto On=B.Chair.On>.5f&&B.Chair.At.On.IsValid()?B.Chair.At.On.Get():Step_>=0?A.Steps[Step_].To.On.Get():A.Begin.On.Get();W.Rides=On!=nullptr;if(On)W.Ride=FTransform(On->GetComponentQuat(),On->GetComponentLocation());}
  W.Stage=B.Stage;W.Snap=Snap;for(int32 s=0;s<2;s++){if(W.Plant&&!Now.High&&B.Chair.On<=0&&!Now.Walking){const FVector F=B.Anim->Sole[s];double Q;if(!Snap&&Floor(FVector(F.X,F.Y,P.Z),Q,28,28,true))B.Sole[s]=FMath::FInterpTo(B.Sole[s],float(FMath::Clamp(Q-P.Z,-18.,18.)),D,12);}else B.Sole[s]=FMath::FInterpTo(B.Sole[s],0.f,D,12);W.Floor[s]=B.Sole[s]/B.Size;}
  {const int32 Cut_=LastAt(Sheet.Cuts,T);W.Headless=A.Id==Me&&(HeadOff||Cut_<0||Sheet.Cuts[Cut_].Kind==FScene::InEyes);} // straight from the cut and not from what the camera said a picture ago: nobody sees his own head from within
B.Anim->Want=W;
  B.Mesh->SetWorldTransform(FTransform(B.Stage.GetRotation()*B.Rig->Face.Inverse(),P,FVector(B.Size)));B.Mesh->SetVisibility(B.Shown&&!B.Close);
  {bool Soon=B.Shown||B.Fresh||Jumped;for(const auto& S:A.Shows)Soon|=S.V>.5f&&S.T>T&&S.T<T+.6f;if(B.Mesh->IsComponentTickEnabled()!=Soon)B.Mesh->SetComponentTickEnabled(Soon);} // who is hidden costs nothing until just before they come in
#ifdef FACE_READY
  if(B.Real){
   static const float Moods[int32(EFeel::Count)][FaceCount]={
    // open wide round press bite tongue teeth upper lower | smile frown | blink l r | brow up down sad | squint sneer
    {},{0,0,0,0,0,0,0,0,0, .35f,0, 0,0, .05f,0,.08f, .15f,0},{0,0,0,.08f,0,0,0,0,0, 0,.18f, 0,0, .15f,.12f,.50f, 0,0},{.06f,.12f,0,0,0,0,0,0,.05f, 0,.20f, 0,0, .55f,0,.65f, 0,0},{.24f,.10f,0,0,0,0,0,0,.08f, 0,.15f, 0,0, .90f,0,.55f, 0,0},
    {0,.10f,0,.15f,0,0,0,0,.05f, 0,.60f, .12f,.12f, .10f,0,1, .35f,.08f},{.04f,0,0,0,0,0,0,0,0, .38f,0, .05f,.05f, .20f,0,.50f, .10f,0},{0,.10f,0,0,0,0,.05f,.05f,0, .85f,0, 0,0, .18f,0,.05f, .42f,0},{0,0,0,.20f,0,0,.05f,0,0, 0,.20f, 0,0, 0,.95f,0, .30f,.45f},
    {0,0,0,.28f,0,0,0,0,0, 0,.08f, 0,0, 0,.50f,0, .30f,.05f},{0,0,0,.05f,0,0,0,0,0, .38f,0, 0,0, .25f,0,.05f, .15f,0},{0,0,0,0,0,0,0,0,0, 0,.18f, .16f,.16f, 0,0,.25f, .05f,0},{0,0,.05f,.10f,0,0,0,0,0, 0,.18f, 0,0, 0,.30f,.18f, .20f,0}};
   FFaceWant F;const int32 f=LastAt(A.Feels,T);const auto Mood=[&](int32 k,int32 i_){return k<0?0.f:Moods[FMath::Clamp(A.Feels[k].I,0,int32(EFeel::Count)-1)][i_]*A.Feels[k].V;};const float V=f<0?1.f:Soft((T-A.Feels[f].T)/FMath::Max(.05f,A.Feels[f].Len));for(int32 q=0;q<FaceCount;q++)F.Mood[q]=FMath::Lerp(Mood(f-1,q),Mood(f,q),V);
   for(const auto& V_:Sheet.Voices)if(V_.Who==A.Id&&T>=V_.T&&T<V_.T+V_.Len+.1f){F.Line=V_.Id.ToString();F.LineAt=T-V_.T;}
   if(!F.Line.IsEmpty())for(const int32 q:{int32(FcWide),int32(FcTeeth),int32(FcUpper),int32(FcLower),int32(FcSmile)})F.Mood[q]*=q==FcSmile?.4f:.25f; // while he speaks the feeling is in brows and eyes: stretched corners under words are bared teeth
   F.Gazing=true;F.Gaze=B.EyeAt;F.Tears=Val(A.Wets,T,0,&FActing::FKey::V);F.Dirt=A.Filth;F.Blood=A.Gore;FaceStep(B.Mesh,A.Id,F,D);
  }
#endif
  B.Fresh=false;
 }
 // ---------------------------------------------------------------- props
 void Carry(FThing& H,float D){
  if(!H.C)return;const auto& P=*H.P;const int32 k=LastAt(P.Keys,T);const auto& Key=P.Keys[FMath::Max(0,k)];bool Show_=true;for(const auto& S:P.Seen)if(S.Key<=T)Show_=S.Value;
  FBody* B=Key.By>=0?Body(uint8(Key.By)):nullptr;if(B&&(!B->Rig||!B->Mesh))B=nullptr;
  if(H.Key!=k){
   if(B){const FTransform Old=H.C->GetComponentTransform();if(!H.Own)if(auto Q=Cast<UPrimitiveComponent>(H.C))Q->SetMobility(EComponentMobility::Movable);H.C->AttachToComponent(B->Mesh,FAttachmentTransformRules::KeepWorldTransform,B->Mesh->GetBoneName(B->Rig->Bone[Key.Hand==Right?SHandR:SHandL]));H.Rel0=H.C->GetRelativeTransform();}
   else{const FTransform Old=H.C->GetComponentTransform();if(H.Key>=0){H.C->AttachToComponent(C->GetRootComponent(),FAttachmentTransformRules::KeepWorldTransform);}H.Rel0=Old;}
   H.Key=k;}
  const float W=Jumped||k<=0?1.f:Soft((T-Key.T)/FMath::Max(.02f,Key.Blend));
  if(B){const float Tie=Jumped||k<=0||Key.Blend<=.02f?1.f:Soft((T-Key.T-.12f)/FMath::Max(Key.Blend,.5f)); // tied to the hand just as it was touched; it finds its place in the palm on the way
   const int32 s=Key.Hand==Right;const double r=s?1:-1;const auto& R=*B->Rig;const int32 Bone=R.Bone[s?SHandR:SHandL];
   const FQuat Axes=FRotationMatrix::MakeFromXZ(FVector(0,r,0),FVector(0,0,-1)).ToQuat(),Own=(R.Align[s?SHandR:SHandL]*R.Face.Inverse()*R.Rest[Bone].GetRotation()).Inverse();
   FTransform In=P.InHand;const FVector S=H.C->GetComponentScale()/B->Size;In.SetScale3D(FVector::OneVector);FQuat Q=Own*Axes*In.GetRotation();FVector Mid=Own.RotateVector(Axes.RotateVector(In.GetLocation()));if(H.Hold){const auto& K=*H.Hold;Q=Own*TurnIn(s,K);Mid=Own.RotateVector(Side_(s,K.Middle));}FTransform To(Q,Mid-Q.RotateVector(H.Middle*S),H.Rel0.GetScale3D());FTransform X;X.Blend(H.Rel0,To,Tie);H.C->SetRelativeTransform(X);
  }else{
   FTransform To;const bool Back=!H.Own&&(k<=0||FVector::Dist(At(Key.To),At(P.At))<6);
   if(Back){if(k<=0){Show(H,Show_);return;}To=H.Home;}else{To=FTransform(FRotator(0,Key.To.Kind==FSpot::World?FixedYaw(Key.To):0,0).Quaternion()*P.Turn.Quaternion(),At(Key.To),H.Own?FVector(P.Scale):H.Home.GetScale3D());if(!H.Own)To.SetLocation(To.GetLocation()-To.TransformVector(H.Middle));}
   if(W<1){FTransform X;X.Blend(H.Rel0,To,W);To=X;}H.C->SetWorldTransform(To);
  }
  Show(H,Show_);Cord(H);
 }
 static void Show(FThing& H,bool On){if(H.Seen!=On){H.Seen=On;H.C->SetVisibility(On,true);}}
 // The live cord of a telephone: a coil along a hanging line, drawn anew each frame while the receiver is away.
 void Cord(FThing& H){
  if(H.P->Rests.IsNone()||!H.C)return;const int32 k=H.Key;const bool Away=k>0&&(H.P->Keys[k].By>=0||T<H.P->Keys[k].T+H.P->Keys[k].Blend);
  if(!H.Wire){if(!Away)return;for(TObjectIterator<USceneComponent> Q;Q;++Q)if(Q->GetWorld()==World&&Q->IsRegistered()&&Q->ComponentHasTag(H.P->Rests)){H.Resting=*Q;break;}
   H.Wire=NewObject<UProceduralMeshComponent>(C);H.Wire->SetupAttachment(C->GetRootComponent());H.Wire->SetCollisionEnabled(ECollisionEnabled::NoCollision);H.Wire->SetLightingChannels(true,false,true);H.Wire->RegisterComponent();UMaterialInterface* M=nullptr;if(auto Q=Cast<UPrimitiveComponent>(H.Resting.Get()))M=Q->GetMaterial(0);H.Wire->SetMaterial(0,M?M:LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/M_Base.M_Base")));
   const auto Box=H.C->CalcBounds(FTransform::Identity);const FVector E=Box.BoxExtent;const int32 a=E.X>E.Y?(E.X>E.Z?0:2):(E.Y>E.Z?1:2);FVector One=FVector::ZeroVector;One[a]=E[a]*.98;H.Tail=H.Home.TransformVector(One).Z<0?Box.Origin+One:Box.Origin-One;}
  H.Wire->SetVisibility(Away);if(auto Q=H.Resting.Get())Q->SetVisibility(!Away,true);if(!Away)return;
  const FVector A=At(H.P->Socket),B=H.C->GetComponentTransform().TransformPosition(H.Tail);const double Far=FVector::Dist(A,B),Sag=FMath::Max(3.,(95-Far)*.42);const FVector Mid=(A+B)*.5-FVector(0,0,Sag*2);constexpr int32 Turns=52,Per=8,Sides=5,N=Turns*Per;
  if(H.Wire->GetNumSections()&&!Jumped&&!H.Wire->WasRecentlyRendered(.4f)&&GFrameCounter%12)return; // out of the picture it only keeps roughly up
  const bool First=!H.Wire->GetNumSections();TArray<FVector> P,Nn;TArray<int32> I;TArray<FVector2D> Uv;TArray<FColor> Col;P.Reserve((N+1)*Sides);FVector Up(0,1,0);const auto On=[&](double U){return A*((1-U)*(1-U))+Mid*(2*U*(1-U))+B*(U*U);};const auto Helix=[&](double U){const FVector D=((Mid-A)*(2*(1-U))+(B-Mid)*(2*U)).GetSafeNormal(),X=FVector::CrossProduct(D,FVector(.3,.9,.1)).GetSafeNormal(),Y=FVector::CrossProduct(D,X);const double W=U*Turns*2*UE_PI,R=.62*FMath::Clamp(FMath::Min(U,1-U)*18,0.,1.);return On(U)+(X*FMath::Cos(W)+Y*FMath::Sin(W))*R;};
  for(int32 i=0;i<=N;i++){const double U=double(i)/N;const FVector O=Helix(U),D=(Helix(U+.0004)-Helix(U-.0004)).GetSafeNormal(),X=FVector::CrossProduct(D,FVector(.2,.1,.97)).GetSafeNormal(),Y=FVector::CrossProduct(D,X);for(int32 s=0;s<Sides;s++){const double W=s*2*UE_PI/Sides;const FVector Q=X*FMath::Cos(W)+Y*FMath::Sin(W);P.Add(O+Q*.19);Nn.Add(Q);Uv.Add(FVector2D(double(s)/Sides,U*20));Col.Add(FColor(14,14,14));if(First&&i<N){const int32 a=i*Sides+s,b=i*Sides+(s+1)%Sides;I.Append({a,b,a+Sides,b,b+Sides,a+Sides});}}}
  if(H.Wire->GetNumSections())H.Wire->UpdateMeshSection(0,P,Nn,Uv,Col,TArray<FProcMeshTangent>());else H.Wire->CreateMeshSection(0,P,I,Nn,Uv,Col,TArray<FProcMeshTangent>(),false);
 }
};
}
