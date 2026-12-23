#include "Climb.h"
#include "Ward.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
using namespace Night;
static constexpr float ClimbSpeed=235,SlideSpeed=420;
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
 Super::UpdateCharacterStateBeforeMovement(D);
 if(!CharacterOwner||MovementMode==MOVE_None)return;
 const FVector Push=Acceleration.GetSafeNormal2D();
 if(MovementMode==MOVE_Custom){if(!Reach(96))SetMovementMode(MOVE_Falling);return;}
 const auto L=Reach(74);if(!L)return;
 const double Feet=UpdatedComponent->GetComponentLocation().Z-CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
 const bool Onto=(Push|L->Into)>.45;
 // Pushing into the rungs takes hold; so does falling past them, which becomes a slide.
 if((Onto&&Feet<L->Top-25&&(MovementMode==MOVE_Walking||MovementMode==MOVE_NavWalking||Velocity.Z<260))||(MovementMode==MOVE_Falling&&Velocity.Z<-250&&(Push|L->Into)>-.3))SetMovementMode(MOVE_Custom,1);
}
float URunnerMove::GetMaxSpeed() const{return MovementMode==MOVE_Custom?ClimbSpeed:Super::GetMaxSpeed();}
void URunnerMove::PhysCustom(float D,int32 Steps){
 if(D<MIN_TICK_TIME||!CharacterOwner)return;
 const auto L=Reach(96);if(!L){SetMovementMode(MOVE_Falling);StartNewPhysics(D,Steps);return;}
 const FVector P=UpdatedComponent->GetComponentLocation(),Push=Acceleration.GetSafeNormal2D();const double Feet=P.Z-CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
 const double Way=Push|L->Into;
 if(Feet>L->Top+34){ // over the edge: step onto the floor above
  Velocity=L->Into*330+FVector(0,0,60);SetMovementMode(MOVE_Falling);StartNewPhysics(D,Steps);return;
 }
 const FVector Off=(P-L->Foot)*FVector(1,1,0),Across=FVector::CrossProduct(FVector::UpVector,L->Into);
 Velocity=L->Into*(-46-(Off|L->Into))*7-Across*(Off|Across)*7+FVector(0,0,Way>.3?ClimbSpeed:Way<-.3?-SlideSpeed:Push.IsNearlyZero()?0:-60);
 FHitResult H;SafeMoveUpdatedComponent(Velocity*D,UpdatedComponent->GetComponentQuat(),true,H);
 if(H.bBlockingHit){
  if(Way<-.3&&H.ImpactNormal.Z>.7){SetMovementMode(MOVE_Walking);return;}
  SlideAlongSurface(Velocity*D,1-H.Time,H.Normal,H,true);
 }
}
