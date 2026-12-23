#pragma once
#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Climb.generated.h"
namespace Night {
// Foot of a ladder, the way its climber faces, and the height of the floor it reaches.
struct FLadder {FVector Foot,Into;double Top=0;};
}
// Walking plus ladders. Whether someone is climbing follows only from where they are and which
// way they push, so the owning client and the server always reach the same answer.
UCLASS()
class URunnerMove : public UCharacterMovementComponent {
 GENERATED_BODY()
public:
 virtual void UpdateCharacterStateBeforeMovement(float D) override;
 virtual void PhysCustom(float D,int32 Steps) override;
 virtual float GetMaxSpeed() const override;
 virtual bool IsMovingOnGround() const override {return Super::IsMovingOnGround();}
 bool Climbing() const {return MovementMode==MOVE_Custom;}
private:
 const Night::FLadder* Reach(double Grip) const;
};
