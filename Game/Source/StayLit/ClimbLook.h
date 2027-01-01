#pragma once
#include "CoreMinimal.h"
#include "Beast.h"
class AField;
// How a body looks on a ladder, over a window sill and over the edge of a roof. Only the picture: where somebody climbs, how fast and when is settled
// elsewhere and stays as it was. Everything follows from how high they are and never from the time, so a hand that holds stays where it holds at any speed.
namespace Night {
// What is climbed. Found once, when the climb begins. All heights count from Foot.
struct FClimbWay {
 FVector Foot=FVector::ZeroVector,Into=FVector::ForwardVector,Side=FVector::RightVector; // Foot lies in the plane of the ladder or wall, Into leads through it
 double Edge=0,Top=0,First=26,Gap=29,Face=-4,End=62,Floor=0,Aside=0; // the edge above and how high the way up goes (less, when there is a parapet on top); the lowest rung, from rung to rung, where the rungs are in front of the plane; where the climber comes down behind the edge, how high that is and how far to the side
 bool Rungs=false,Thin=false; // Thin: a parapet or sill that fingers reach over
};
struct FClimbAsk {
 const AField* Field=nullptr;const AActor* Self=nullptr;
 FVector Feet=FVector::ZeroVector,Landing=FVector::ZeroVector,Look=FVector::ZeroVector; // Landing: where the climb ends, zero when nobody has said so (a guest). Look: a place, zero for straight up
 float D=0,Jaw=.2f;int32 Rungs=1;uint8 Limbs=0;bool Low=false,Live=false; // Rungs: how many at a time. Limbs: what is lost (ELimb). Low: it goes on crawling up there. Live: still climbing
};
struct FClimber {
 FClimbWay Way;float On=0;uint8 Holds=0;FVector Tip[BeastLimbs];double Spot[BeastLimbs]={-1,-1,-1,-1};FTransform Placed; // Holds: which hands and feet are holding now, Tip where wrist and ankle belong, Spot what they hold, Placed where the body stood in that picture
 bool Live=true;float Still=0;FVector Told=FVector::ZeroVector; // Told: where the actor was in the last frame. Live: still on the way. Still: seconds without moving
 double Shift=0; // -1 or 1: keeps to that side of the ladder, because somebody is close above on the other one
 double Rise=0,Cross=0; // how high the soles are above Foot, and how much of the way over the edge is done (0 to 1)
 bool Find(const FClimbAsk& A);
 TSharedPtr<FBeastPose,ESPMode::ThreadSafe> Step(const FClimbAsk& A,const FRig& R,float Scale);
private:
 double Begun=0,Was=0;FBeastPose Kept;FVector Left=FVector::ZeroVector;bool Loose=false; // Kept, Left: the last picture and where the soles were in it, for whoever lets go
};
bool ClimbOn(); // lit.Climb
// The same for a survivor or one of the families, seen from outside. True while that body is climbing; then its pose is set (Want.Beast).
bool ClimbPerson(class ACharacter* C,class USkeletalMeshComponent* Mesh,const FVector& Look,float D);
}
