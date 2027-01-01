#pragma once
#include "CoreMinimal.h"
#include "Story.h"
// Faces, eyes and mouths. Owner: cast. The head meshes carry one morph target for each Story::EFace, four for where the eyes look
// (LookL LookR LookU LookD, lids included, each full at 25 degrees) and Breath for the chest, so nothing here touches a bone.
class USkeletalMeshComponent;
#define FACE_READY
namespace Night {
// Dresses the component as this person: mesh, animation class, materials. Whoever has no model of their own yet is played by an
// ordinary grown-up in everyday clothes, never by a soldier; CastScale is then the size that makes children of them, otherwise 1.
bool MakeCast(USkeletalMeshComponent* Mesh,uint8 Who);
bool HasOwnBody(uint8 Who);
// The one list of who stands in for whom until the own body is there, healthy skin and plain clothes. MakeCast uses it by itself.
int32 StandIn(uint8 Who);
bool MakeStandIn(USkeletalMeshComponent* Mesh,uint8 Who);
float CastScale(uint8 Who);
struct FFaceWant{
 FString Line;float LineAt=0;             // the spoken line and how far its sound has played, seconds
 float Mood[Story::FaceCount]={};          // feeling, already blended; see FaceFeel
 FVector Gaze=FVector::ZeroVector;bool Gazing=false; // a point in the world to look at
 float Blink=1;                            // how often: 0 never, 1 as people do, 2 nervous
 float Tears=0,Blood=0,Wet=0,Dirt=0;
};
// Call every frame after the body has been posed. Far or unseen faces cost next to nothing.
void FaceStep(USkeletalMeshComponent* Mesh,uint8 Who,const FFaceWant& Want,float D);
// Small turn of the head that goes with the voice and with breath, degrees. Add it to the head's own movement.
FRotator FaceNod(const USkeletalMeshComponent* Mesh);
enum class EFaceFeel:uint8 {Calm,Fear,Grief,Anger,Relief,Joy,Pain,Count};
// Adds a feeling to Mood; several can be laid over each other.
void FaceFeel(EFaceFeel What,float Amount,float (&Mood)[Story::FaceCount]);
}
