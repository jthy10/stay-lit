#pragma once
#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Climb.generated.h"
namespace Night {
// Foot of a ladder, the way its climber faces, and the height of the floor it reaches.
struct FLadder {FVector Foot,Into;double Top=0;};
// A slide in progress and what is left of the last one. Every move a client sends remembers how this stood when the
// move began, so a correction from the server plays the same slide again instead of losing it.
struct FSlideState {
 bool On=false;
 float Time=0,Air=0; // seconds in this slide, and off the ground in it
 float Since=9,Lock=0; // since the last one began (a fresh push takes a while to come back), and until the next may begin
 double Feet=0,Owed=0; // height of the soles a step ago, and height gained or lost that has not become speed yet
};
}
// Walking, ladders and sliding. Whether someone climbs or slides follows only from where they are, how fast, and what
// they press, so the owning client and the server always reach the same answer.
UCLASS()
class URunnerMove : public UCharacterMovementComponent {
 GENERATED_BODY()
public:
 virtual void UpdateCharacterStateBeforeMovement(float D) override;
 virtual void PhysCustom(float D,int32 Steps) override;
 virtual float GetMaxSpeed() const override;
 virtual bool IsMovingOnGround() const override {return Super::IsMovingOnGround();}
 bool Climbing() const {return MovementMode==MOVE_Custom;}
 // ---- sliding
 Night::FSlideState Slide;
 Night::FSlideState Leapt;bool Leaps=false; // how the slide stood that a jump has just ended, until the move is written down
 bool Ask=false; // the player wants to slide, or is done with the slide they are in
 virtual void CalcVelocity(float D,float Friction,bool Fluid,float Braking) override;
 virtual bool CanAttemptJump() const override;
 virtual bool DoJump(bool Replaying,float D) override;
 virtual void UpdateFromCompressedFlags(uint8 Flags) override;
 virtual bool ClientUpdatePositionAfterServerUpdate() override;
 virtual class FNetworkPredictionData_Client* GetPredictionData_Client() const override;
private:
 const Night::FLadder* Reach(double Grip) const;
 double Soles() const;
 void StepSlide(float D);
 void EndSlide();
};
