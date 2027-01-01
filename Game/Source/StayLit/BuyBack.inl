// Buy-backs: while a round runs, anyone standing at the supply depot can pay to have a fallen teammate back at once.
// It works in every round, also in those in which the depot sells nothing. Included by Ward.cpp after LongNight.inl; the server and the screen read it from here.
static constexpr int32 BuyBackAct=207; // what ARunner::Use gets for it
static int32 BackPrice(const AField* S){return 1500+250*FMath::Max(1,S->Wave);}
static bool AtDepotDoor(const ARunner* P,const AField* S){return !S->Depot.IsZero()&&FVector::Dist2D(P->GetActorLocation(),S->Depot)<330&&FMath::Abs(P->GetActorLocation().Z-S->Depot.Z)<180;}
// Who would come back: the one who has been down the longest. Never in the story: there the two get each other up, and whoever bleeds out sends both back to the checkpoint.
static ARunner* FallenMate(const ARunner* P,const AField* S){
 if(!S||S->InStory()||P->Life<=0||(S->Phase!=1&&S->Phase!=2))return nullptr;ARunner* Best=nullptr;
 for(TActorIterator<ARunner> R(P->GetWorld());R;++R)if(*R!=P&&!R->Bot&&R->Life<=0&&(R->GetController()||R->GetPlayerState())&&(!Best||R->Bleed<Best->Bleed))Best=*R;return Best;
}
// The same, for someone who stands at the depot. Not while a teammate bleeds within reach: the same key gets that one up for nothing.
static ARunner* BuyBackReady(const ARunner* P,const AField* S){
 const auto Mate=FallenMate(P,S);if(!Mate||!AtDepotDoor(P,S))return nullptr;
 for(TActorIterator<ARunner> R(P->GetWorld());R;++R)if(*R!=P&&R->Life<=0&&R->Bleed>0&&FVector::Dist(R->GetActorLocation(),P->GetActorLocation())<220)return nullptr;return Mate;
}
static void BuyBack(ARunner* P,AField* S){
 const auto R=BuyBackReady(P,S);const int32 Price=BackPrice(S);if(!R||P->Cash<Price)return;P->Cash-=Price;P->FeatMark(Lit::MSpent);
 // On open floor beside whoever paid. Where there is none, where everyone starts.
 const auto W=P->GetWorld();FVector To=SpawnSpot(W,R);const FVector From=P->GetActorLocation();FCollisionQueryParams Skip(NAME_None,false,R);const FCollisionObjectQueryParams Solid(ECC_WorldStatic);
 for(int32 i=0;i<24;i++){
  const FVector Q=From+FRotator(0,i*45+(i/8)*15,0).Vector()*(110+(i/8)*55);FHitResult Floor;if(W->LineTraceTestByObjectType(From,Q,Solid)||!W->LineTraceSingleByObjectType(Floor,Q,Q-FVector(0,0,240),Solid)||Floor.ImpactNormal.Z<.7)continue;
  const FVector Spot=Floor.ImpactPoint+FVector(0,0,95);if(W->OverlapBlockingTestByChannel(Spot,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(34,91),Skip))continue;To=Spot;break;}
 R->GetCharacterMovement()->StopMovementImmediately();R->SetActorLocation(To,false,nullptr,ETeleportType::TeleportPhysics);R->Stand(MostLife(R),4);P->ForceNetUpdate();
 UE_LOG(LogTemp,Display,TEXT("BUYBACK %s brought %s back for %d in wave %d"),*P->DisplayName,*R->DisplayName,Price,S->Wave);
}
