// Whoever falls out of the town (the far end of a train tunnel) or over the edge of the hotel's roof is put back where they last stood safely.
// For everybody the server moves: players, guests, the AI partner and the families. Included by Ward.cpp, called by AField::Tick, which does not
// come this far while a scene runs. "Safely" means: walked there, level ground all round (no parapet, no rim), room to stand, and on the net the
// infected walk on, so it is inside the map. Each place is used once, so nobody is put back to the same spot for ever.
// Tests, only with -LitTest: -FallTest=x,y,z;x,y,z puts everybody there, one place every six seconds from second 20 on (-FallFrom=).
// -FallHorde=x,y,z does it with one infected every five seconds. PUTBACK in the log is a real one, PUTBACK watch the count once a minute.
static TAutoConsoleVariable<int32> PutBackSwitch(TEXT("lit.PutBack"),1,TEXT("1: who falls out of the town or off the hotel's roof gets back to the last safe footing. 0: only from below the town, and to the start, as before."));
namespace Night {bool PutBackOn(){return PutBackSwitch.GetValueOnGameThread()>0;}}
struct FFooting {TArray<FVector,TInlineAllocator<12>> Feet;double Next=0,Last=-100;};
static FVector SolesOf(const ACharacter* C){return C->GetActorLocation()-FVector(0,0,C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());}
static bool RoomAt(const ACharacter* C,const FVector& Feet){
 const auto Own=C->GetCapsuleComponent();const float Tall=GetDefault<ACharacter>(C->GetClass())->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();FCollisionQueryParams Skip(NAME_None,false,C);
 return !C->GetWorld()->OverlapBlockingTestByChannel(Feet+FVector(0,0,Tall+5),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Own->GetScaledCapsuleRadius(),Tall),Skip);
}
static int32 Unsafe(AField* S,const ACharacter* C){ // 0 is safe ground, the numbers are for the test's log
 const auto Mv=C->GetCharacterMovement();const auto Floor=C->GetMovementBase();if(!Mv->IsMovingOnGround()||!Mv->CurrentFloor.IsWalkableFloor()||!Floor||!Floor->GetName().StartsWith(TEXT("Town")))return 1;
 const FVector Feet=SolesOf(C);if(BesideTower(S->District,Feet)||(S->TownNav.IsValid()&&S->TownNav->Nodes.Num()&&S->TownNav->Find(Feet,1,60)<0))return 2;
 for(int32 i=0;i<8;i++){const FVector P=Feet+FRotator(0,i*45.f,0).Vector()*75;FHitResult H;if(!S->GetWorld()->LineTraceSingleByObjectType(H,P+FVector(0,0,45),P-FVector(0,0,60),FCollisionObjectQueryParams(ECC_WorldStatic)))return 3;}
 return RoomAt(C,Feet)?0:4;
}
static bool SafeGround(AField* S,const ACharacter* C){return Unsafe(S,C)==0;}
static void StepPutBack(AField* S){
 static TMap<TWeakObjectPtr<ACharacter>,FFooting> All;static int32 Fired=0;static double Tell=0,Before=0;const double Now=S->GetWorld()->GetTimeSeconds();if(Now<Before){All.Reset();Fired=0;Tell=0;}Before=Now; // another town: start anew
 static const bool Test=FParse::Param(FCommandLine::Get(),TEXT("LitTest"));int32 Seen=0,Spots=0;
 static const auto SpotsIn=[](const TCHAR* Key){TArray<FVector> V;FString L;if(!Test||!FParse::Value(FCommandLine::Get(),Key,L,false))return V;TArray<FString> A,N;L.ParseIntoArray(A,TEXT(";"));for(const auto& X:A){X.ParseIntoArray(N,TEXT(","));if(N.Num()>2)V.Add(FVector(FCString::Atof(*N[0]),FCString::Atof(*N[1]),FCString::Atof(*N[2])));}return V;};
 static const TArray<FVector> Drops=SpotsIn(TEXT("FallTest=")),Horde=SpotsIn(TEXT("FallHorde="));static int32 Drop=0;static const float From=[]{float F=20;FParse::Value(FCommandLine::Get(),TEXT("FallFrom="),F);return F;}();const bool Push=Drops.IsValidIndex(Drop)&&Now>From+Drop*6;
 for(TActorIterator<ACharacter> It(S->GetWorld());It;++It){
  ACharacter* C=*It;const auto R=Cast<ARunner>(C);if(!(R?R->GetController()!=nullptr:C->IsA<AFolk>())||C->IsHidden()||C->GetAttachParentActor()||(S->Train&&S->Train->Inside(C->GetActorLocation())))continue;
  auto& G=All.FindOrAdd(C);Seen++;
  if(Push){const FVector To=Drops[Drop]+FVector(Seen*80-80,0,0);const auto On=C->GetMovementBase();UE_LOG(LogTemp,Warning,TEXT("FALL TEST %d (unsafe %d, on %s, mode %d, %d places) %s from %s to %s"),Drop,Unsafe(S,C),On?*On->GetName():TEXT("nothing"),int32(C->GetCharacterMovement()->MovementMode),G.Feet.Num(),*C->GetName(),*C->GetActorLocation().ToCompactString(),*To.ToCompactString());C->SetActorLocation(To,false,nullptr,ETeleportType::TeleportPhysics);}
  else if(Now>G.Next&&PutBackOn()&&(!R||R->Life>0)){G.Next=Now+.5;const FVector Feet=SolesOf(C);if((!G.Feet.Num()||FVector::Dist(G.Feet.Last(),Feet)>150)&&SafeGround(S,C)){if(G.Feet.Num()>11)G.Feet.RemoveAt(0);G.Feet.Add(Feet);}}
  Spots+=G.Feet.Num();const FVector At=C->GetActorLocation();if(At.Z>-1700&&!BesideTower(S->District,At))continue;
  // The newest place is one to three metres from the edge. Again within ten seconds: one further back each time, because used ones are gone.
  FVector Feet=FVector::ZeroVector;const TCHAR* Kind_=TEXT("footing");while(G.Feet.Num()&&Feet.IsZero()){const FVector P=G.Feet.Pop();if(RoomAt(C,P))Feet=P;}
  if(Feet.IsZero()&&S->InStory()&&PutBackOn()){Kind_=TEXT("beside a friend");for(TActorIterator<ARunner> F(S->GetWorld());F&&Feet.IsZero();++F)if(*F!=C&&F->Life>0&&F->GetController()&&SafeGround(S,*F))for(int32 i=0;i<8&&Feet.IsZero();i++){const FVector P=SolesOf(*F)+FRotator(0,i*45.f,0).Vector()*72;if(RoomAt(C,P))Feet=P;}}
  if(Feet.IsZero()){Kind_=TEXT("start");Feet=SpawnSpot(S->GetWorld(),C)-FVector(0,0,90);}
  Fired++;const double Since=Now-G.Last;G.Last=Now;
  UE_LOG(LogTemp,Warning,TEXT("PUTBACK %d %s%s from %s to %s (%s, %.1f s after the last one, %d places left, life %d)"),Fired,*C->GetName(),R?(R->Bot?TEXT(" partner"):R->IsLocallyControlled()?TEXT(" host"):TEXT(" guest")):TEXT(" family"),*At.ToCompactString(),*Feet.ToCompactString(),Kind_,FMath::Min(Since,999.),G.Feet.Num(),R?R->Life:0);
  C->GetCharacterMovement()->StopMovementImmediately();C->SetActorLocation(Feet+FVector(0,0,C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+4),false,nullptr,ETeleportType::TeleportPhysics);C->ForceNetUpdate();
 }
 if(Push)Drop++;
 if(Horde.Num()){static double Due=25;static int32 Sent=0;if(Now>Due){Due=Now+5;for(TActorIterator<AHollow> Z(S->GetWorld());Z;++Z)if(Z->Active()&&Z->Horde){const FVector To=Horde[Sent%Horde.Num()];UE_LOG(LogTemp,Warning,TEXT("FALL HORDE %d from %s to %s, wave %d, left %d"),++Sent,*Z->GetActorLocation().ToCompactString(),*To.ToCompactString(),S->Wave,S->HordeRemaining);Z->SetActorLocation(To,false,nullptr,ETeleportType::TeleportPhysics);break;}}}
 if(Test&&Now>Tell){Tell=Now+60;UE_LOG(LogTemp,Warning,TEXT("PUTBACK watch %.0f s: %d people, %d places kept, %d put back so far, wave %d, phase %d"),Now,Seen,Spots,Fired,S->Wave,S->Phase);}
}
