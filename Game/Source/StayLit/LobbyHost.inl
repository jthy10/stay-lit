// Matches run by the lobby server: a headless copy of the game with no player of its own.
// It takes seats, names and rules only from the server that started it. Included by Ward.cpp.
namespace Night {
bool Hosting(){static const bool On=FParse::Param(FCommandLine::Get(),TEXT("LobbyServer"));return On;}
static FString RoomFolder(){FString Path;FParse::Value(FCommandLine::Get(),TEXT("LitRoom="),Path);return Path;}
static int32 RoomSeats(){int32 Seats=2;FParse::Value(FCommandLine::Get(),TEXT("LitSeats="),Seats);return FMath::Clamp(Seats,2,8);}
// The server owns the socket each player arrives through and files their name under its port.
// The file is used up on arrival, so one line admits exactly one player.
static FString RoomName(const FString& Address){
 int32 Colon=INDEX_NONE;if(!Address.FindLastChar(TEXT(':'),Colon))return FString();
 const FString Port=Address.Mid(Colon+1);if(Port.IsEmpty()||!Port.IsNumeric())return FString();
 const FString Path=RoomFolder()/TEXT("players")/Port+TEXT(".txt");FString Name;
 if(!FFileHelper::LoadFileToString(Name,*Path))return FString();
 IFileManager::Get().Delete(*Path);return Name.Left(20);
}
// An open place to stand near the generator, clear of walls and of everyone already there.
static FVector SpawnSpot(UWorld* World,const AActor* Self){
 if(const auto S=World->GetGameState<AField>())if(const auto T=S->Train.Get();T&&T->Carrying())return T->Car[1]->GetComponentTransform().TransformPosition(FVector(FMath::FRandRange(-420.f,420.f),0,97)); // between two towns
 FCollisionQueryParams Skip(SCENE_QUERY_STAT(SpawnSpot),false,Self);
 for(int32 i=0;i<40;i++){
  const int32 Side=(i%5+1)/2*(i%2?1:-1),Row=i/5;const FVector P(-800+(Row%2?1:-1)*((Row+1)/2)*115,Side*130,104);FHitResult Floor;
  if(FVector::Dist2D(P,Gen)<260||World->OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(34,91),Skip))continue;
  if(World->LineTraceSingleByObjectType(Floor,P,P-FVector(0,0,190),FCollisionObjectQueryParams(ECC_WorldStatic),Skip))return P;
 }
 return FVector(-800,0,104);
}
}
APlayerController* ALitMode::Login(UPlayer* NewPlayer,ENetRole Remote,const FString& Portal,const FString& Options,const FUniqueNetIdRepl& UniqueId,FString& Error){
 auto Line=Cast<UNetConnection>(NewPlayer);
 if(!Hosting()||!Line)return Super::Login(NewPlayer,Remote,Portal,Options,UniqueId,Error);
 const FString Name=RoomName(Line->LowLevelGetRemoteAddress(true));
 if(Name.IsEmpty()||UGameplayStatics::HasOption(Options,TEXT("SpectatorOnly"))){Error=TEXT("Join through a lobby");return nullptr;}
 auto PC=Super::Login(NewPlayer,Remote,Portal,Options,UniqueId,Error);
 if(PC&&PC->PlayerState)PC->PlayerState->SetPlayerName(Name);
 return PC;
}
void ALitMode::ChangeName(AController* Other,const FString& Name,bool Changed){if(!Hosting())Super::ChangeName(Other,Name,Changed);}
// Development builds let any client run console commands on the server. Nobody needs that here.
void ALitController::ServerExecRPC_Implementation(const FString&){}
void ALitController::ServerToggleAILogging_Implementation(){}
void ALitController::ServerPause_Implementation(){if(!Hosting())Super::ServerPause_Implementation();}
void AField::OpenRoom(){
 FParse::Value(FCommandLine::Get(),TEXT("LitLevel="),Difficulty);Difficulty=FMath::Clamp(Difficulty,0,3);FriendlyFire=false;Public=true;
 if(GEngine){GEngine->SetMaxFPS(30);if(GEngine->GameViewport)GEngine->GameViewport->bDisableWorldRendering=true;}
}
void AField::Report(float D){
 if((ReportTimer-=D)>0)return;ReportTimer=1;
 int32 Players=0;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController())Players++;
 const FString Path=RoomFolder()/TEXT("state.json"),Text=FString::Printf(TEXT("{\"ready\":%s,\"phase\":%d,\"wave\":%d,\"players\":%d}"),District>=0&&Constructed==District?TEXT("true"):TEXT("false"),Phase,Wave,Players);
 if(FFileHelper::SaveStringToFile(Text,*(Path+TEXT(".new")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))IFileManager::Get().Move(*Path,*(Path+TEXT(".new")),true,true);
}
// Anyone who bled out during a horde is back on their feet once it is beaten.
void AField::ReturnFallen(){
 for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life<=0&&R->GetController()){
  if(!InStory())R->SetActorLocation(SpawnSpot(GetWorld(),*R),false,nullptr,ETeleportType::TeleportPhysics); // in the story they get up where they lie, not at the other end of the town
  R->Stand(65,4);
 }
}
// With no host in the match, more than half of those standing have to want the next horde.
void AField::CallHorde(ARunner* Who){
 if(Phase!=0)return;Who->Calling=true;int32 Up=0;Calls=0;
 for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController()&&R->Life>0){Up++;Calls+=R->Calling;}
 if(Calls*2>Up){Next();for(TActorIterator<ARunner> R(GetWorld());R;++R)R->Calling=false;Calls=0;}
}
// How much larger a horde is, in tenths. Two or fewer survivors face the usual numbers.
#ifndef NIGHT_TARGET
int32 AField::Crowd() const{
 if(!Public)return 10;int32 Players=0;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController())Players++;
 return 10+3*FMath::Max(0,Players-2);
}
#endif
