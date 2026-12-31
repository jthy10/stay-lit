// Low and High light the place without ray tracing, and that kind of Lumen only sees meshes that have distance fields.
// The town's own meshes are far too big for one, so it saw nothing beyond the edges of the screen: every wall
// brightened and dimmed as the view turned. Here the colliders stand in for the town: plain boxes nobody sees,
// with exact distance fields, that stop light and throw it back. Ray tracing uses the real meshes and never meets them.
static bool Echoed(){static int32 On=-1;if(On<0){On=1;FParse::Value(FCommandLine::Get(),TEXT("Echoes="),On);}return On!=0;}
static UInstancedStaticMeshComponent* EchoBoxes(AActor* Owner,USceneComponent* To,const TArray<FTransform>& At){
 auto Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));if(!Cube||At.IsEmpty())return nullptr;
 auto C=NewObject<UInstancedStaticMeshComponent>(Owner);C->SetupAttachment(To);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Cube);
 if(auto Base=Cube->GetMaterial(0)){auto M=UMaterialInstanceDynamic::Create(Base,C);M->SetVectorParameterValue(TEXT("Color"),FLinearColor(.17f,.155f,.14f));C->SetMaterial(0,M);}
 C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->bVisibleInRayTracing=false;C->bVisibleInReflectionCaptures=false;C->bReceivesDecals=false;
 C->bAffectDynamicIndirectLighting=true;C->bAffectDistanceFieldLighting=true;C->bAffectIndirectLightingWhileHidden=true;C->SetHiddenInGame(true);C->ComponentTags.Add(TEXT("Echo"));
 C->AddInstances(At,false,false,false);C->RegisterComponent();return C;
}
static void EchoTown(AField* S){
 if(!Echoed()||Hosting()||!FApp::CanEverRender())return;const FTransform Home=S->GetRootComponent()->GetComponentTransform();
 // The biggest walls, floors and roofs only. Trim and furniture hardly matter to the light, and all ten thousand boxes
 // of Blackridge halve the frame rate of an older card; this many cost it two or three milliseconds.
 int32 Most=1300;FParse::Value(FCommandLine::Get(),TEXT("EchoMost="),Most);
 TArray<TPair<double,UBoxComponent*>> Pick;TInlineComponentArray<UBoxComponent*> All(S);for(auto B:All){
  const FVector E=B->GetUnscaledBoxExtent();if(!B->ComponentHasTag(TEXT("DistrictBuilding"))||B->ComponentHasTag(TEXT("Thin"))||B->ComponentHasTag(TEXT("Low"))||E.Z>620||E.GetMin()<=0)continue; // light goes through railings, and the tall ones are the edge of the map
  Pick.Add({E.X*E.Y*E.Z/E.GetMin(),B});} // the area of its broadest side
 Pick.Sort([](const auto& A,const auto& B){return A.Key>B.Key;});if(Pick.Num()>Most)Pick.SetNum(Most);
 TArray<FTransform> At;for(const auto& Q:Pick){const FVector E=Q.Value->GetUnscaledBoxExtent();FTransform T=Q.Value->GetComponentTransform().GetRelativeTransform(Home);T.SetScale3D(FVector(FMath::Max(E.X,5.),FMath::Max(E.Y,5.),FMath::Max(E.Z,5.))/50);At.Add(T);}
 EchoBoxes(S,S->GetRootComponent(),At);UE_LOG(LogTemp,Display,TEXT("ECHO %d of %d boxes stand in for the town"),At.Num(),All.Num());
}
