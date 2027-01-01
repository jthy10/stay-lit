#include "Climb.h"
#include "Ward.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
using namespace Night;
static constexpr float ClimbSpeed=235,RungSpeed=420;
const FLadder* URunnerMove::Reach(double Grip) const{
 const auto S=GetWorld()?GetWorld()->GetGameState<AField>():nullptr;if(!S||!UpdatedComponent||!CharacterOwner)return nullptr;
 const FVector P=UpdatedComponent->GetComponentLocation();const double Feet=P.Z-CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
 for(const auto& L:S->Ladders){
  if(Feet<L.Foot.Z-30||Feet>L.Top+48)continue;const FVector Off=(P-L.Foot)*FVector(1,1,0);
  const double Ahead=-(Off|L.Into),Side=FMath::Abs(Off|FVector::CrossProduct(FVector::UpVector,L.Into));
  if(Side<46&&Ahead>-30&&Ahead<Grip)return &L;
 }
 return nullptr;
}
void URunnerMove::UpdateCharacterStateBeforeMovement(float D){
 // Someone who slides is as low as someone who crouches, whatever the crouch key says.
 const bool Asked=bWantsToCrouch;if(CharacterOwner&&UpdatedComponent&&CharacterOwner->GetLocalRole()!=ROLE_SimulatedProxy)StepSlide(D);if(Slide.On)bWantsToCrouch=true;bCanWalkOffLedgesWhenCrouching=Slide.On; // a slide goes over an edge; someone who crouches there does not
 Super::UpdateCharacterStateBeforeMovement(D);bWantsToCrouch=Asked;
 if(!CharacterOwner||MovementMode==MOVE_None)return;
 const FVector Push=Acceleration.GetSafeNormal2D();
 if(MovementMode==MOVE_Custom){if(!Reach(96))SetMovementMode(MOVE_Falling);return;}
 const auto L=Reach(74);if(!L)return;
 const double Feet=UpdatedComponent->GetComponentLocation().Z-CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
 const bool Onto=(Push|L->Into)>.45;
 // Walking back over the top edge is climbing down. A run or a leap still goes over it.
 if(MovementMode==MOVE_Falling&&!Slide.On&&Velocity.Z<=0&&Velocity.Z>=-250&&Feet>L->Top-90&&Feet<L->Top+6&&(Push|L->Into)<-.3)if(const auto R=Cast<ARunner>(CharacterOwner);!R||R->GaitMode!=1){SetMovementMode(MOVE_Custom,1);return;}
 // Pushing into the rungs takes hold; so does falling past them, which becomes a slide.
 if((Onto&&Feet<L->Top-25&&(MovementMode==MOVE_Walking||MovementMode==MOVE_NavWalking||Velocity.Z<260))||(MovementMode==MOVE_Falling&&Velocity.Z<-250&&(Push|L->Into)>-.3))SetMovementMode(MOVE_Custom,1);
}
float URunnerMove::GetMaxSpeed() const{return MovementMode==MOVE_Custom?ClimbSpeed:Super::GetMaxSpeed();}
void URunnerMove::PhysCustom(float D,int32 Steps){
 if(D<MIN_TICK_TIME||!CharacterOwner)return;
 const auto L=Reach(96);if(!L){SetMovementMode(MOVE_Falling);StartNewPhysics(D,Steps);return;}
 const FVector P=UpdatedComponent->GetComponentLocation(),Push=Acceleration.GetSafeNormal2D();const double Feet=P.Z-CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
 const double Way=Push|L->Into;
 if(Way<-.3&&Feet<L->Foot.Z+4){SetMovementMode(MOVE_Walking);StartNewPhysics(D,Steps);return;} // at the foot, whatever slants there
 if(Feet>L->Top+34){ // over the edge: step onto the floor above
  Velocity=L->Into*330+FVector(0,0,60);SetMovementMode(MOVE_Falling);StartNewPhysics(D,Steps);return;
 }
 const FVector Off=(P-L->Foot)*FVector(1,1,0),Across=FVector::CrossProduct(FVector::UpVector,L->Into);
 Velocity=L->Into*(-46-(Off|L->Into))*7-Across*(Off|Across)*7+FVector(0,0,Way>.3?ClimbSpeed:Way<-.3?-RungSpeed:Push.IsNearlyZero()?0:-60);
 FHitResult H;SafeMoveUpdatedComponent(Velocity*D,UpdatedComponent->GetComponentQuat(),true,H);
 if(H.bBlockingHit){
  // a low ceiling over the top, as above the train in Harrow Street: high enough to step off all the same
  if(Way>.3&&H.ImpactNormal.Z<-.7&&Feet>L->Top-2){Velocity=L->Into*330;SetMovementMode(MOVE_Falling);return;}
  if(Way<-.3&&H.ImpactNormal.Z>.7){SetMovementMode(MOVE_Walking);return;}
  SlideAlongSurface(Velocity*D,1-H.Time,H.Normal,H,true);
 }
}
// ---- sliding
// A sprint and the crouch key. The numbers come from the shooters people know, scaled to these speeds: a push at the
// start, a moment of glide, then friction that bites harder the faster it goes. On the flat that is about a second and
// seven metres from a sprint back into a sprint.
static constexpr double SlideFrom=550,SlideLand=450; // slowest run it starts from, on the ground and out of the air
static constexpr double SlidePush=130,SlidePushMost=950,SlideMost=1050; // what the push adds, up to where, and the fastest of all
static constexpr double SlideRise=430,SlideStop=300; // slow enough to get up and run on, or to end up crouched
static constexpr float SlideGlide=.25f,SlideFresh=2,SlideWait=.4f,SlideLong=1.6f,SlideHang=.6f;
static constexpr double SlideHill=.55,SlideTurn=60; // share of the height that turns into speed; degrees a second
double URunnerMove::Soles() const{return UpdatedComponent->GetComponentLocation().Z-CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();}
void URunnerMove::EndSlide(){if(!Slide.On)return;Slide.On=false;Slide.Lock=SlideWait;Slide.Air=0;Slide.Owed=0;}
void URunnerMove::StepSlide(float D){
 Slide.Since=FMath::Min(9.f,Slide.Since+D);Slide.Lock=FMath::Max(0.f,Slide.Lock-D);
 const auto R=Cast<ARunner>(CharacterOwner);if(!R||R->Life<=0){EndSlide();return;}
 const bool Ground=MovementMode==MOVE_Walking;const double Fast=Velocity.Size2D();const FVector Push=Acceleration.GetSafeNormal2D(),Way=Velocity.GetSafeNormal2D();
 if(Slide.On){
  const float Hung=Slide.Air;Slide.Time+=D;Slide.Air=Ground?0:Slide.Air+D;if(Ground&&Hung>0)Slide.Feet=Soles(); // a fall is not a slope
  const bool Up=!bWantsToCrouch&&(Push|Way)>.1; // running on: get up while there is still some speed to run with
  const bool Done=(Ask&&Slide.Time>.3f)||((Push|Way)<-.5&&Slide.Time>.15f); // crouch again, or pulling back, ends it early
  const bool Falls=Slide.Owed>1; // going down it lasts as long as the slope does
  if(Done||MovementMode==MOVE_Custom||Slide.Air>SlideHang||(Ground&&Fast<(Up?SlideRise:SlideStop))||(Slide.Time>SlideLong&&!Falls))EndSlide();
  return;
 }
 // The server is a little easier to please than the player's own game, so that a slide that began on screen never gets taken back.
 // So is a move played back after a correction: it is on its way to that server, and has to come out the same.
 const bool Judge=(CharacterOwner->HasAuthority()&&!CharacterOwner->IsLocallyControlled())||CharacterOwner->bClientUpdating;if(!Ask||!Ground||Slide.Lock>(Judge?.05f:0))return;
 // Whoever only walks crouches, however quick their perks have made them.
 const double Least=R->GaitMode==1?SlideFrom:FMath::Max(SlideLand+50,double(MaxWalkSpeed)*1.08);
 if(Fast<Least-(Judge?70:0))return;
 const bool Fresh=Slide.Since>SlideFresh-(Judge?.05f:0);Slide.On=true;Slide.Time=Slide.Air=0;Slide.Since=0;Slide.Owed=0;Slide.Feet=Soles();
 const double Go=Fresh?FMath::Max(Fast,FMath::Min(Fast+SlidePush,SlidePushMost)):Fast;Velocity.X=Way.X*Go;Velocity.Y=Way.Y*Go;
}
void URunnerMove::CalcVelocity(float D,float Friction,bool Fluid,float Braking){
 if(!Slide.On||MovementMode!=MOVE_Walking||Fluid||!CharacterOwner||CharacterOwner->GetLocalRole()==ROLE_SimulatedProxy||D<MIN_TICK_TIME){Super::CalcVelocity(D,Friction,Fluid,Braking);return;}
 double Fast=Velocity.Size2D();if(Fast<1)return;FVector Way=Velocity.GetSafeNormal2D();const FVector Push=Acceleration.GetSafeNormal2D();
 if(!Push.IsNearlyZero()&&(Push|Way)>-.2){ // leaning steers it a little
  const double Off=FMath::RadiansToDegrees(FMath::Atan2(Way.X*Push.Y-Way.Y*Push.X,Push|Way));Way=Way.RotateAngleAxis(FMath::Clamp(Off,-SlideTurn*D,SlideTurn*D),FVector::UpVector);}
 // Height becomes speed and speed becomes height. Measured at the soles and not from the floor's angle, because a
 // stair is flat on every step. It is paid out over about a tenth of a second, so stairs feel like a slope.
 const double Now=Soles();Slide.Owed+=FMath::Clamp(Slide.Feet-Now,-60.,60.);Slide.Feet=Now;const double Paid=Slide.Owed*FMath::Min(1.,D*10.);Slide.Owed-=Paid;
 Fast+=Paid*SlideHill*-GetGravityZ()/FMath::Max(Fast,250.);
 if(Slide.Time>SlideGlide)Fast-=(300+.35*Fast)*D;
 Velocity=Way*FMath::Clamp(Fast,0.,SlideMost);
}
bool URunnerMove::CanAttemptJump() const{return Slide.On?IsJumpAllowed()&&IsMovingOnGround():Super::CanAttemptJump();}
bool URunnerMove::DoJump(bool Replaying,float D){
 const bool Was=Slide.On;if(!Super::DoJump(Replaying,D))return false;
 if(Was){if(!Replaying){Leapt=Slide;Leaps=true;}EndSlide();Velocity.Z=JumpZVelocity*.92f;} // up from the ground, but all the speed comes along
 return true;
}
// ---- what each move tells the server: the slide key and the pace, so both change speed on the same step
class FRunnerMove : public FSavedMove_Character {
public:
 typedef FSavedMove_Character Super;FSlideState Slide;bool Ask=false;uint8 Pace=0;
 virtual void Clear() override{Super::Clear();Slide=FSlideState();Ask=false;Pace=0;}
 virtual void SetMoveFor(ACharacter* C,float D,FVector const& Push,FNetworkPredictionData_Client_Character& Data) override{
  Super::SetMoveFor(C,D,Push,Data);if(const auto M=Cast<URunnerMove>(C->GetCharacterMovement())){Slide=M->Leaps?M->Leapt:M->Slide;M->Leaps=false;Ask=M->Ask;} // a jump has already ended the slide by now, and has to find it again when it is played back
 if(const auto R=Cast<ARunner>(C))Pace=R->GaitMode;}
 virtual void PrepMoveFor(ACharacter* C) override{Super::PrepMoveFor(C);if(const auto M=Cast<URunnerMove>(C->GetCharacterMovement()))M->Slide=Slide;}
 // The server is only told of the key when it did something here. Pressed a moment too early it did nothing, and the server, being
 // easier to please, would have begun a slide nobody saw and pulled the player into it.
 virtual void PostUpdate(ACharacter* C,EPostUpdateMode Mode) override{
  Super::PostUpdate(C,Mode);if(Mode==PostUpdate_Record&&Ask)if(const auto M=Cast<URunnerMove>(C->GetCharacterMovement()))Ask=M->Slide.On!=Slide.On;
  // While a slide is young it is asked for again with every move, so one the server had to refuse at first still begins.
  if(Mode==PostUpdate_Record)if(const auto M=Cast<URunnerMove>(C->GetCharacterMovement());M&&M->Slide.On&&M->Slide.Time<.2f)Ask=true;}
 virtual uint8 GetCompressedFlags() const override{return Super::GetCompressedFlags()|(Ask?FLAG_Custom_0:0)|uint8((Pace&3)<<5);}
 virtual bool CanCombineWith(const FSavedMovePtr& New,ACharacter* C,float Most) const override{
  const auto N=static_cast<const FRunnerMove*>(New.Get());return !Slide.On&&!N->Slide.On&&!Ask&&!N->Ask&&Pace==N->Pace&&Super::CanCombineWith(New,C,Most);}
 virtual void CombineWith(const FSavedMove_Character* Old,ACharacter* C,APlayerController* PC,const FVector& From) override{ // the two are played again as one, from where the older began
  Super::CombineWith(Old,C,PC,From);Slide=static_cast<const FRunnerMove*>(Old)->Slide;if(const auto M=Cast<URunnerMove>(C->GetCharacterMovement()))M->Slide=Slide;}
};
class FRunnerMoves : public FNetworkPredictionData_Client_Character {
public:
 FRunnerMoves(const UCharacterMovementComponent& M):FNetworkPredictionData_Client_Character(M){}
 virtual FSavedMovePtr AllocateNewMove() override{return FSavedMovePtr(new FRunnerMove());}
};
FNetworkPredictionData_Client* URunnerMove::GetPredictionData_Client() const{
 if(!ClientPredictionData){auto Mine=const_cast<URunnerMove*>(this);Mine->ClientPredictionData=new FRunnerMoves(*this);}
 return ClientPredictionData;
}
void URunnerMove::UpdateFromCompressedFlags(uint8 Flags){
 Super::UpdateFromCompressedFlags(Flags);Ask=(Flags&FSavedMove_Character::FLAG_Custom_0)!=0;
 if(const auto R=Cast<ARunner>(CharacterOwner))if(const uint8 Pace=(Flags>>5)&3;Pace!=R->GaitMode)R->ApplyGait(Pace);
}
bool URunnerMove::ClientUpdatePositionAfterServerUpdate(){
 // Playing old moves again also plays their keys and pace; what is held right now comes back afterwards.
 const auto R=Cast<ARunner>(CharacterOwner);const bool Asked=Ask;const uint8 Pace=R?R->GaitMode:0;const float Walk=MaxWalkSpeed,Low=MaxWalkSpeedCrouched;
 const FVector From=CharacterOwner->GetActorLocation();const bool Done=Super::ClientUpdatePositionAfterServerUpdate();Ask=Asked;
 static const bool Told=FParse::Param(FCommandLine::Get(),TEXT("SlidePair"));if(Told&&Done)UE_LOG(LogTemp,Display,TEXT("PAIR corrected by %.1f, sliding %d"),FVector::Dist(From,CharacterOwner->GetActorLocation()),int32(Slide.On));if(R)R->GaitMode=Pace;MaxWalkSpeed=Walk;MaxWalkSpeedCrouched=Low;return Done;
}
