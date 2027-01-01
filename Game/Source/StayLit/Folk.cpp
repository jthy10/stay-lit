#include "Folk.h"
#include "ClimbLook.h"
#include "Ward.h"
#include "Campaign.h"
#include "Cinema.h"
#include "Face.h"
#include "Train.h"
#include "Mocap.h"
#if __has_include("Breakage.h")
#include "Breakage.h"
#endif
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/CoreDelegates.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "TimerManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
using namespace Night;
// ---- what everyone here shares
static FVector SoleOf(const ACharacter* C){return C->GetActorLocation()-FVector(0,0,C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());}
static bool IsPlayer(const ARunner* R){return IsValid(R)&&!R->Bot&&R->GetController();}
// The nearest one with a gun. Players first; the partner only when no player is up.
static ARunner* Guard(const UWorld* W,const FVector& At){
 ARunner* Best=nullptr;double Least=1e18;for(TActorIterator<ARunner> R(W);R;++R){if(!R->GetController())continue;const double G=FVector::Dist(R->GetActorLocation(),At)+(R->Life<=0?1e6:0)+(R->Bot?1e5:0);if(G<Least){Least=G;Best=*R;}}return Best;
}
static bool Staged(const UObject* Any){
#ifdef CINEMA_READY
 if(ACinema::Busy(Any))return true;
#endif
 const auto C=ACampaign::Of(Any);return C&&C->Paused();
}
static bool Bark(AActor* By,const TCHAR* Kind,float Gap){const auto C=ACampaign::Of(By);return C&&C->Bark(Kind,Gap,By);}
static void Barrels(const UWorld* W,TArray<FVector>& Out,float& Radius){
#ifdef BREAK_READY
 LiveBarrels(W,Out,Radius);
#endif
}
// Whether a bullet from one place would reach another. Friend: somebody of ours is in the way.
static bool OpenLine(const AActor* Of,const FVector& From,const FVector& To,bool& Friend,double Slack=34){
 FCollisionQueryParams Q(NAME_None,false,Of);FHitResult H;Friend=false;
 for(int32 i=0;i<6;i++){
  if(!Of->GetWorld()->LineTraceSingleByChannel(H,From,To,ECC_Visibility,Q)||Cast<AHollow>(H.GetActor()))return true;
  if(Cast<ACharacter>(H.GetActor())){Friend=true;return false;}
  if(H.GetComponent()&&H.GetComponent()->ComponentHasTag(TEXT("Thin"))){Q.AddIgnoredComponent(H.GetComponent());continue;}
  return FVector::Dist(H.ImpactPoint,To)<Slack;
 }
 return false;
}
// The player or one of the families stands close to the line of fire.
static bool InTheWay(const ARunner* B,const ARunner* P,const FVector& From,const FVector& Way,double Gap){
 const auto Near=[&](const FVector& C,double Room){const double Along=(C-From)|Way;return Along>0&&Along<Gap+60&&FMath::PointDistToSegment(C,From,From+Way*Gap)<Room;};
 if(P->Life>0&&Near(P->GetActorLocation(),64))return true;for(TActorIterator<AFolk> F(B->GetWorld());F;++F)if(Near(F->GetActorLocation(),54))return true;return false;
}
static bool PutAt(ACharacter* C,const FVector& Floor){
 FCollisionQueryParams Q(NAME_None,false,C);FHitResult H;const auto W=C->GetWorld();const double Half=C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),Wide=C->GetCapsuleComponent()->GetScaledCapsuleRadius();
 if(!W->LineTraceSingleByObjectType(H,Floor+FVector(0,0,60),Floor-FVector(0,0,60),FCollisionObjectQueryParams(ECC_WorldStatic),Q)||H.bStartPenetrating||H.ImpactNormal.Z<.65)return false;
 const FVector P=H.ImpactPoint+FVector(0,0,Half+3);if(W->OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Wide,Half),Q))return false;
 auto Move=C->GetCharacterMovement();Move->StopMovementImmediately();C->SetActorLocation(P,false,nullptr,ETeleportType::TeleportPhysics);if(Move->MovementMode!=MOVE_Walking)Move->SetMovementMode(MOVE_Walking);C->ForceNetUpdate();return true;
}
// Breaks off whatever was under way. Somebody in the middle of a climb must not stay in the air: they fall, or with Up are at once where the climb was going.
static void LetGo(ACharacter* C,FStride& T,bool Up){if(T.Climbing&&!(Up&&PutAt(C,T.Landing)))C->GetCharacterMovement()->SetMovementMode(MOVE_Falling);T=FStride();}
static bool Hidden(const ARunner* P,const FVector& Floor){
 const FVector Eyes=P->GetActorLocation()+FVector(0,0,70),To=Floor+FVector(0,0,95)-Eyes;if((To.GetSafeNormal()|P->GetControlRotation().Vector())<.3)return true;
 FHitResult H;const FVector Side=FVector::CrossProduct(To.GetSafeNormal2D(),FVector::UpVector)*38;
 for(double Up:{170.,95.,20.})for(int32 s=-1;s<=1;s++)if(!P->GetWorld()->LineTraceSingleByObjectType(H,Eyes,Floor+Side*s+FVector(0,0,Up),FCollisionObjectQueryParams(ECC_WorldStatic)))return false;return true;
}
// Puts someone who was left behind close to the player again, where the player does not see it happen. Blunt: behind their back will do.
static bool Rejoin(ACharacter* C,ARunner* P,AField* S,bool Blunt,double Close,double Far){
 auto& Nav=*S->TownNav;const FVector His=SoleOf(P),View=P->GetControlRotation().Vector().GetSafeNormal2D();if(!Blunt&&!Hidden(P,SoleOf(C)))return false; // still in sight: let them run
 const auto& Cost=Nav.Route(P,His,P->GetWorld()->GetTimeSeconds());const double Least=Blunt?FMath::Min(300.,Close):Close;const int32 Ring=FMath::CeilToInt(Far/FTownNav::Size),X=FTownNav::Axis(His.X),Y=FTownNav::Axis(His.Y);TArray<TPair<double,int32>> All;
 for(int32 j=FMath::Max(0,Y-Ring);j<=FMath::Min(FTownNav::N-1,Y+Ring);j++)for(int32 i=FMath::Max(0,X-Ring);i<=FMath::Min(FTownNav::N-1,X+Ring);i++)for(int32 c=j*FTownNav::N+i,k=Nav.First[c];k<Nav.First[c+1];k++){
  if(!Cost.IsValidIndex(k)||Cost[k]==FTownNav::Far||Nav.Nodes[k].Slope)continue;const FVector A=Nav.Point(k);const double Foot=Cost[k]*FTownNav::Unit,G=FVector::Dist2D(A,His);if(G<Least||Foot>Far||FMath::Abs(A.Z-His.Z)>400)continue;
  All.Emplace(FMath::Abs(Foot-Close*1.3)+((A-His).GetSafeNormal2D()|View)*500,k);
 }
 All.Sort([](const TPair<double,int32>& A,const TPair<double,int32>& B){return A.Key<B.Key;});
 for(int32 n=0,Looks=0;n<All.Num()&&Looks<60;n+=1+n/40){Looks++;const FVector A=Nav.Point(All[n].Value);if((Blunt?((A-His).GetSafeNormal2D()|View)<.25:Hidden(P,A))&&PutAt(C,A))return true;}
 return false;
}
// The place so many steps further along a route, never past a climb.
static int32 Along(const FTownNav& Nav,const TArray<uint16>& Cost,int32 From,int32 Steps){
 if(!Cost.IsValidIndex(From)||Cost[From]==FTownNav::Far||Steps<=0)return -1;const int32 End=FMath::Max(0,int32(Cost[From])-Steps);int32 I=From;
 for(int32 n=0;n<200&&Cost[I]>End;n++){int32 Best=-1;for(int32 w=0;w<8;w++){const int32 Q=Nav.Nodes[I].Next[w];if(Q>=0&&Cost[Q]<Cost[I]&&(Best<0||Cost[Q]<Cost[Best]))Best=Q;}if(Best<0)break;I=Best;}
 return I;
}
// Into or out of a car: along it to the nearest door, then straight through.
static FVector ThroughDoor(const ATrain* T,const FVector& Me,const FVector& To){
 const UBoxComponent* Door=nullptr;double Least=1e18;for(const auto& B:T->Doors)if(B){const FVector A=B->GetComponentLocation();const double G=FVector::Dist2D(A,Me)+FVector::Dist2D(A,To);if(G<Least){Least=G;Door=B;}}
 if(!Door)return (To-Me).GetSafeNormal2D();const FTransform Q=T->Car[1]->GetComponentTransform();const FVector D=Q.InverseTransformPosition(Door->GetComponentLocation()),A=Q.InverseTransformPosition(Me);
 const double Side=A.Y<D.Y?-1:1;FVector Goal=FMath::Abs(A.X-D.X)>22?FVector(D.X,D.Y+Side*FMath::Max(48.,FMath::Min(110.,FMath::Abs(A.Y-D.Y))),0):FVector(D.X,D.Y-Side*120,0);
 return Q.TransformVectorNoScale((Goal-A)*FVector(1,1,0)).GetSafeNormal2D();
}
// One frame of the way to To along the steps in Cost: which way to push, or zero when there, or while a climb moves the body by itself.
static FVector Steer(ACharacter* C,FStride& T,const FTownNav& Nav,const TArray<uint16>& Cost,const FVector& To,double Near,float D,float Pull){
 auto Move=C->GetCharacterMovement();const FVector F=SoleOf(C);
 if(T.Climbing){
  FVector P=C->GetActorLocation();const FVector Off=(T.Landing-F)*FVector(1,1,0);
  if(F.Z<T.Apex+3&&Off.Size()>8)P.Z+=FMath::Min(double(Pull*D),T.Apex+4-F.Z);
  else if(Off.Size()>4)P+=Off.GetSafeNormal()*FMath::Min(double(Pull*D),Off.Size());
  else if(F.Z>T.Landing.Z+8)P.Z-=FMath::Min(double(Pull*1.5f*D),F.Z-T.Landing.Z-3);
  else{T.Climbing=false;T.Poll=0;Move->SetMovementMode(MOVE_Walking);}
  C->SetActorLocation(P,false);Move->Velocity=FVector::ZeroVector;return FVector::ZeroVector;
 }
 const double Gap=FVector::Dist2D(To,F);const bool Level=FMath::Abs(To.Z-F.Z)<90;
 if(Gap<Near&&Level){T.Jam=T.Sum=T.Poll=T.Slipping=0;T.Was=F;return FVector::ZeroVector;}
 if((T.Poll-=D)<=0){
  T.Poll=.1f;FTownNav::FStep G;T.Drop=T.Lost=false;
  if(Gap<900&&Level&&Nav.Sight(F,To))T.Head=(To-F).GetSafeNormal2D();
  else if(Nav.Next(Cost,F,G)){
   if(G.Move==FTownNav::Climb&&Move->IsMovingOnGround()){T.Climbing=true;T.Landing=G.To;T.Apex=G.Apex;Move->StopMovementImmediately();Move->SetMovementMode(MOVE_Flying);return FVector::ZeroVector;}
   T.Head=(G.To-F).GetSafeNormal2D();T.Drop=G.Move==FTownNav::Drop;if(T.Head.IsNearlyZero())T.Head=(To-F).GetSafeNormal2D();
  }else{T.Lost=true;T.Head=(To-F).GetSafeNormal2D();}
 }
 // Getting nowhere: round the corner of whatever it is, then over it, then a step along the route that nobody will miss.
 if((T.Sum+=D)>=.4f){const double Gone=FVector::Dist(F,T.Was);T.Jam=Gone<34?T.Jam+T.Sum:FMath::Max(0.f,T.Jam-1.5f*T.Sum);T.Was=F;T.Sum=0;
  if(T.Jam>.7f){const FVector Side(-T.Head.Y,T.Head.X,0);T.Slip=(Side*(FMath::RandBool()?1:-1)+T.Head*.45).GetSafeNormal();T.Slipping=.38f;if(T.Jam>1.1f&&!T.Drop)C->Jump();}
  if(T.Jam>2.6f){
   const int32 Here=Nav.Find(F);if(Cost.IsValidIndex(Here)&&Cost[Here]!=FTownNav::Far)for(int32 Steps:{10,16,22}){const int32 N=Along(Nav,Cost,Here,Steps);if(N>=0&&N!=Here&&PutAt(C,Nav.Point(N))){T.Jam=1.f;T.Poll=0;T.Slipping=0;break;}}
  }
 }
 if(T.Slipping>0){T.Slipping-=D;return T.Slip;}
 return T.Head;
}
#include "Partner.inl"
// ---- what the infected ask
namespace Night {
bool PreyLives(const ACharacter* C){if(!IsValid(C))return false;if(const auto R=Cast<ARunner>(C))return R->Life>0;return Cast<AFolk>(C)!=nullptr;}
bool PreyBites(const ACharacter* C){if(const auto R=Cast<ARunner>(C))return R->Life>0&&R->Immunity<=0;return Cast<AFolk>(C)!=nullptr;}
void PreyStruck(ACharacter* C,int32 Damage,const FVector& From){if(auto R=Cast<ARunner>(C))R->Hurt(Damage,From);else if(auto F=Cast<AFolk>(C))F->Struck(From);}
// Most go for whoever has a gun. One in four has eyes for the families, and any of them takes what is right beside it. But never more than
// two at a time (three on the hard levels, one when it already looks bad): the rest go on to the crew, however many there are.
ACharacter* FolkNear(const AHollow* Z,double Crew,bool Seen){
 if(Z->Special()||Z->Elite)return nullptr;AFolk* Best=nullptr;double Least=1e18;const FVector At=Z->GetActorLocation();
 for(TActorIterator<AFolk> F(Z->GetWorld());F;++F)if(F->Kin()){const double G=FVector::Dist(F->GetActorLocation(),At);if(G<Least&&FMath::Abs(F->GetActorLocation().Z-At.Z)<500){Least=G;Best=*F;}}
 if(!Best||!(Least<Crew*.5||(Z->GetUniqueID()/8%4==0&&Least<FMath::Min(1600.,Crew*1.5+350))))return nullptr;
 const auto S=Z->GetWorld()->GetGameState<AField>();const auto T=ACampaign::Of(S);int32 Most=S&&S->Difficulty>=2?3:2,N=0;if(T&&T->Kin<.4f)Most=1;
 int32 Out=0;for(TActorIterator<AHollow> O(Z->GetWorld());O;++O)if(O->Active()){Out++;if(*O!=Z&&Cast<AFolk>(O->Hunts())&&FVector::DistSquared(O->GetActorLocation(),Best->GetActorLocation())<FMath::Square(1900.))N++;}
 Most=FMath::Min(Most,FMath::Max(1,Out/3)); // and never more than a third of those that are out
 return N<Most?Best:nullptr;
}
}
// ---- the families and the pilot
AFolk::AFolk(){
 PrimaryActorTick.bCanEverTick=true;bReplicates=true;bUseControllerRotationYaw=false;AutoPossessAI=EAutoPossessAI::Disabled;
 GetCapsuleComponent()->InitCapsuleSize(26,84);GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
 auto M=GetCharacterMovement();M->bRunPhysicsWithNoController=true;M->MaxAcceleration=1500;M->BrakingDecelerationWalking=1300;M->GroundFriction=7;M->MaxStepHeight=51;M->GravityScale=2;M->JumpZVelocity=600;M->bCanWalkOffLedges=true;
 GetMesh()->SetRelativeLocation(FVector(0,0,-84));
}
void AFolk::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const{Super::GetLifetimeReplicatedProps(OutLifetimeProps);DOREPLIFETIME(AFolk,Who);DOREPLIFETIME(AFolk,Doing);DOREPLIFETIME(AFolk,Fear);DOREPLIFETIME(AFolk,Hand);}
FVector AFolk::Soles() const{return SoleOf(this);}
static double TallOf(uint8 Who){return Who==Story::Mia?64:Who==Story::Danny?74:Who==Story::Segal?88:84;}
AFolk* AFolk::Place(AField* S,uint8 Who,FVector P,float Yaw){
 if(!S||!S->HasAuthority()||!Who||Who>=Story::WhoCount)return nullptr;AFolk* F=nullptr;for(TActorIterator<AFolk> It(S->GetWorld());It;++It)if(It->Who==Who)F=*It;
 const FVector At=P+FVector(0,0,TallOf(Who)+3);
 if(!F){FActorSpawnParameters Q;Q.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;F=S->GetWorld()->SpawnActor<AFolk>(At,FRotator(0,Yaw,0),Q);if(!F)return nullptr;F->Who=Who;F->Tags.AddUnique(Story::NameOf(Who));F->GetCapsuleComponent()->SetCapsuleSize(Who==Story::Mia||Who==Story::Danny?20:26,TallOf(Who));}
 F->GetCharacterMovement()->StopMovementImmediately();F->SetActorLocationAndRotation(At,FRotator(0,Yaw,0),false,nullptr,ETeleportType::TeleportPhysics);if(F->GetCharacterMovement()->MovementMode!=MOVE_Walking)F->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 F->Stride=FStride();F->Hides=F->Stay=false;F->Doing=Standing;F->Grabbed=0;F->ForceNetUpdate();return F;
}
void AFolk::Gather(AField* S,FVector P,float Yaw){
 const FQuat Turn(FRotator(0,Yaw,0));const struct {uint8 Who;double X,Y;} Set[]={{Story::Claire,0,-42},{Story::Mia,4,-94},{Story::Ruth,-14,44},{Story::Danny,2,96}};AFolk* Made[4]={};
 // Side by side where there is room. With a wall in the way each takes the nearest free bit of floor instead, never the inside of the wall.
 const auto Nav=S->TownNav.Get();const int32 Root=Nav&&!Nav->First.IsEmpty()?Nav->Find(P,6,90):-1;TArray<int32> Free;if(Root>=0){Free.Add(Root);for(int32 k=0;k<Free.Num()&&Free.Num()<160;k++)for(int32 w=0;w<8;w++)if(const int32 Q=Nav->Nodes[Free[k]].Next[w];Q>=0&&!Nav->Nodes[Q].Slope)Free.AddUnique(Q);}
 TArray<FVector,TInlineAllocator<4>> Taken;const bool Open=Root>=0&&FVector::Dist2D(Nav->Point(Root),P)<36;
 for(int32 i=0;i<4;i++){
  FVector A=P+Turn.RotateVector(FVector(Set[i].X,Set[i].Y,0));
  if(Root>=0&&!(Open&&Nav->Sight(P,A)))for(const int32 Q:Free){const FVector C=Nav->Point(Q);bool Good=true;for(const FVector& T:Taken)Good&=FVector::Dist2D(T,C)>56;if(Good){A=C;break;}}
  Taken.Add(A);Made[i]=Place(S,Set[i].Who,A,Yaw);if(Made[i])Made[i]->Doing=Following;}
 if(Made[1])Made[1]->Hand=Made[0];if(Made[3])Made[3]->Hand=Made[2];
}
void AFolk::Clear(UWorld* W){TArray<AFolk*> All;for(TActorIterator<AFolk> F(W);F;++F)if(F->Kin())All.Add(*F);for(auto F:All)F->Destroy();}
// Who is there follows from where the story stands: the families once they walk with the crew, the pilot in his hut.
void AFolk::Step(AField* S,float D){
 const auto T=ACampaign::Of(S);if(!S||!S->HasAuthority()||!T||S->District<0||!S->TownNav.IsValid()||S->TownNav->First.IsEmpty())return;auto W=S->GetWorld();
 static int32 Town=-1;static TWeakObjectPtr<UWorld> In;static uint8 Turn=0;if(Town!=S->District||In.Get()!=W){Town=S->District;In=W;TArray<AFolk*> All;for(TActorIterator<AFolk> F(W);F;++F)All.Add(*F);for(auto F:All)F->Destroy();} // a new town starts empty
 if(Staged(S))return;int32 N=0;bool Hid=false;double Far=0;AFolk* Pilot=nullptr;
 for(TActorIterator<AFolk> F(W);F;++F){if(F->Who==Story::Segal)Pilot=*F;if(!F->Kin())continue;N++;Hid|=F->Hides;if(const auto P=Guard(W,F->GetActorLocation()))Far=FMath::Max(Far,FVector::Dist(P->GetActorLocation(),F->GetActorLocation()));}
 if(T->Families){
  ARunner* P=nullptr;for(TActorIterator<ARunner> R(W);R;++R)if(IsPlayer(*R)){P=*R;break;}if(!P)return;
  if(N<4||(T->Turn!=Turn&&Far>1800)){const auto At=N?nullptr:S->Marks.Find(TEXT("family_hall"));const bool Room=At&&FVector::Dist(At->P,P->GetActorLocation())<1500;Gather(S,Room?At->P:SoleOf(P)-P->GetActorForwardVector()*130,Room?At->Yaw:P->GetActorRotation().Yaw);Hid=false;}
  if(const auto At=S->Marks.Find(TEXT("roof_shelter"));At&&T->Now().Kind==Story::KStand&&!Hid)Shelter(W,At->P);
 }else if(N)Clear(W);
 if(!Pilot&&T->Chapter==Story::ChSkybreak)if(const auto At=S->Marks.Find(TEXT("hut_segal")))Place(S,Story::Segal,At->P,At->Yaw);
 Turn=T->Turn;
}
void AFolk::Shelter(UWorld* W,FVector P){int32 i=0;for(TActorIterator<AFolk> F(W);F;++F)if(F->Kin()){F->Hides=true;F->Stay=false;F->Refuge=P+FVector(0,(i-1.5)*58,0);F->Stride.Goal=-1;i++;}}
void AFolk::Order(UWorld* W,ARunner* By){const bool On=!Staying(W);for(TActorIterator<AFolk> F(W);F;++F)if(F->Kin()&&!F->Hides){F->Stay=On;F->Quiet=On?F->Quiet:9;}UE_LOG(LogTemp,Display,TEXT("FOLK told to %s"),On?TEXT("stay"):TEXT("come"));}
bool AFolk::Staying(const UWorld* W){for(TActorIterator<AFolk> F(W);F;++F)if(F->Kin()&&F->Stay)return true;return false;}
float AFolk::Danger(const UWorld* W){
 int32 N=0;float Held=0;TArray<AFolk*,TInlineAllocator<8>> All;for(TActorIterator<AFolk> F(W);F;++F)if(F->Kin()){All.Add(*F);if(F->Grabbed>0)Held=1;}if(All.IsEmpty())return 0;
 for(TActorIterator<AHollow> Z(W);Z;++Z)if(Z->Active()&&Z->Mood!=Staggered&&Cast<AFolk>(Z->Hunts()))for(const auto F:All){const FVector Off=F->GetActorLocation()-Z->GetActorLocation();if(Off.SizeSquared2D()<FMath::Square(150.)&&FMath::Abs(Off.Z)<150){N++;break;}}
 const float M=N+Held;return M<=0?0:M<2?.5f:M<3?.75f:1.f; // one upon them leaves the crew some twenty seconds to come, a crowd about ten
}
void AFolk::Struck(const FVector& From){Grabbed=1.2f;Threat=From;Fear=255;Quiet=0;if(Who==Story::Mia||FMath::FRand()<.4f)Bark(this,TEXT("b_mia_door"),45);}
void AFolk::Think(float D,AField* S){
 auto Move=GetCharacterMovement();Grabbed=FMath::Max(0.f,Grabbed-D);
 if(Staged(this)){LetGo(this,Stride,false);Move->StopMovementImmediately();return;}
 if(!S||S->District<0||!S->TownNav.IsValid()||S->TownNav->First.IsEmpty())return;auto& Nav=*S->TownNav;const FVector Me=SoleOf(this);
 auto P=Guard(GetWorld(),Me);if(!P)return;const FVector His=SoleOf(P);const double Air=FVector::Dist(Me,His);
 const auto Face=[&](const FVector& To,float Rate){if(!To.IsNearlyZero(1))SetActorRotation(FMath::RInterpTo(GetActorRotation(),FRotator(0,To.Rotation().Yaw,0),D,Rate));};
 if(!Kin()){Doing=Standing;if(Air<650)Face((His-Me)*FVector(1,1,0),2.2f);return;} // the pilot turns to whoever comes close
 // ---- what is coming for them
 if((Poll-=D)<=0){
  Poll=.18f;Near=9999;FHitResult H;const FVector Eyes=GetActorLocation()+FVector(0,0,45);
  for(TActorIterator<AHollow> Z(GetWorld());Z;++Z){if(!Z->Active())continue;const FVector A=Z->GetActorLocation();const double G=FVector::Dist(A,GetActorLocation());if(G>1000||G>=Near||FMath::Abs(A.Z-GetActorLocation().Z)>330)continue;
   if(G>260&&GetWorld()->LineTraceSingleByObjectType(H,Eyes,A+FVector(0,0,40),FCollisionObjectQueryParams(ECC_WorldStatic)))continue;Near=G;Threat=A;}
  const float Want=FMath::Clamp(float(1.25-Near/800),Doing==Cowering||Hides?.45f:.2f,1.f)*255;Fear=uint8(FMath::Clamp(FMath::RoundToInt(FMath::FInterpTo(float(Fear),Want,Poll,Want>Fear?6.f:.6f)),0,255));
 }
 Quiet=Near<720?0:Quiet+D;AFolk* Old=Child()?Hand.Get():nullptr;if(!IsValid(Old))Old=nullptr;
 const auto Quick=[&](float V){Move->MaxWalkSpeed=V;};const auto Push=[&](const FVector& Way){if(!Way.IsNearlyZero())AddMovementInput(Way,1);};
 // ---- the roof: they go behind the machine house and stay down
 if(Hides){
  if(Stride.Goal<0||Stride.Field.Num()!=Nav.Nodes.Num()){Stride.Goal=FMath::Max(0,Nav.Find(Refuge,5));Nav.Search(Stride.Goal,Stride.Field);}
  const FVector Way=Steer(this,Stride,Nav,Stride.Field,Refuge,60,D,200);Quick(470);Push(Way);Doing=Way.IsNearlyZero()&&!Stride.Climbing?Sheltering:Following;
  if(!Way.IsNearlyZero())Face(Way,9);else if(Near<900)Face(Threat-GetActorLocation(),4);return;
 }
 // ---- left behind
 Apart=Air>2500?Apart+D:0;if(Air>2200||Stride.Jam>4.5f)Lonely+=D;else Lonely=0;
 if(Lonely>4&&!Stay&&P->GetCharacterMovement()->IsMovingOnGround()){Lonely=3;if(Rejoin(this,P,S,Air>4000||Apart>7,420,1500)){Stride=FStride();Lonely=0;Catches++;UE_LOG(LogTemp,Display,TEXT("FOLK %s caught up at %s"),Story::NameOf(Who),*SoleOf(this).ToCompactString());return;}}
 // ---- down and wait while they are near, on when it is clear or when the crew has gone on without them
 const uint8 Was=Doing;const bool Hush=Quiet<1.5f&&Air<1500;
 if(Stay){Doing=Quiet<1.5f?Cowering:Waiting;Stride.Jam=0;Face((Near<900?Threat-GetActorLocation():His-Me)*FVector(1,1,0),4);return;}
 if(Hush&&!Stride.Climbing&&(!Old||FVector::Dist(Old->GetActorLocation(),GetActorLocation())<230)){
  Doing=Cowering;Stride.Jam=0;Face((Old?Old->GetActorLocation():Threat)-GetActorLocation(),4);
  // Never on their own in the open: they shuffle up to whoever guards them.
  if(!Child()&&Air>620&&Near>330)Push(Steer(this,Stride,Nav,Nav.Route(P,His,GetWorld()->GetTimeSeconds()),His,500,D,200));Quick(230);if(GetVelocity().Size2D()>60)Doing=Following;return;
 }
 Doing=Following;
 if(Was==Cowering&&Quiet<8){if(Who==Story::Claire)Bark(this,TEXT("b_claire_go"),30);else if(Who==Story::Ruth)Bark(this,TEXT("b_ruth_go"),34);}
 if(Who==Story::Danny&&Near<900&&FVector::CrossProduct(P->GetControlRotation().Vector(),Threat-P->GetActorLocation()).Z<-200)Bark(this,TEXT("b_danny_go"),40);
 // ---- walking: grown-ups behind the crew, each child beside its own
 const float Fast=Air>900?560:Air>520?430:Air>330?300:210;FVector Way=FVector::ZeroVector;
 if(Old&&FVector::Dist(Old->GetActorLocation(),GetActorLocation())<420&&!Old->Stride.Climbing){
  const FVector Go=Old->GetVelocity()*FVector(1,1,0),Ahead=Go.Size()>40?Go.GetSafeNormal():Old->GetActorForwardVector(),Side(-Ahead.Y,Ahead.X,0),Base=Old->Soles();FVector To=Base+Side*46+Ahead*4;
  if(!Nav.Sight(Base,Base+Side*78))To=Nav.Sight(Base,Base-Side*78)?Base-Side*46:Base-Ahead*58;
  const FVector Off=(To-Me)*FVector(1,1,0);Quick(FMath::Clamp(float(Go.Size()+Off.Size()*3.2),60.f,600.f));if(Off.Size()>14)Way=Nav.Sight(Me,To)?Off.GetSafeNormal():Steer(this,Stride,Nav,Nav.Route(P,His,GetWorld()->GetTimeSeconds()),His,150,D,200);Stride.Jam=0;
  Push(Way);Face(Go.Size()>40?Ahead:Old->GetActorForwardVector(),8);return;
 }
 Way=Steer(this,Stride,Nav,Nav.Route(P,His,GetWorld()->GetTimeSeconds()),His,Who==Story::Claire?230:Who==Story::Ruth?350:300,D,200);Quick(Fast);
 for(TActorIterator<AFolk> F(GetWorld());F;++F)if(*F!=this&&F->Hand!=this&&Hand!=*F){const FVector Off=(Me-SoleOf(*F))*FVector(1,1,0);if(Off.Size()<78&&!Way.IsNearlyZero())Way=(Way+Off.GetSafeNormal()*.6).GetSafeNormal();}
 Push(Way);if(GetVelocity().Size2D()>40)Face(GetVelocity()*FVector(1,1,0),7);else if(Air>140)Face((His-Me)*FVector(1,1,0),1.6f);
}
void AFolk::Tick(float D){
 Super::Tick(D);auto S=GetWorld()->GetGameState<AField>();if(HasAuthority())Think(D,S);
 // Nobody is ever blocked by them, on any machine, and they do not block each other.
 if((Walls-=D)<=0){Walls=1;for(TActorIterator<ACharacter> C(GetWorld());C;++C)if(*C!=this){C->MoveIgnoreActorAdd(this);MoveIgnoreActorAdd(*C);}}
 Pose(D);
}
#include "FolkPose.inl"
#include "PartnerTest.inl"
