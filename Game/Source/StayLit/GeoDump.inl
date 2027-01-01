// -GeoDump (a test, without a picture): builds the town with everything that is drawn and writes it down, so that a program can look for
// things that hang in the air, holes in floors and walls without a collider. Saved/Geo<map>.bin: what the builder draws, triangle by triangle.
// Saved/Geo<map>.txt: every collider, every model with its box, and the places the builder named. Read by Tools-local/geo.
// Included by MapKit.inl.
static bool GeoDumping(){static const bool On=FParse::Param(FCommandLine::Get(),TEXT("GeoDump"));return On;}
static void GeoDumpBatches(const AField* S,const TMap<int32,FBatch>& All){
 if(!GeoDumping())return;const FString File=FPaths::ProjectSavedDir()/FString::Printf(TEXT("Geo%d.bin"),S->District);TUniquePtr<FArchive> A(IFileManager::Get().CreateFileWriter(*File));if(!A)return;
 for(const auto& Q:All){int32 Key=Q.Key,Np=Q.Value.P.Num(),Ni=Q.Value.I.Num();*A<<Key<<Np<<Ni;for(const FVector& V:Q.Value.P){FVector3f F(V);*A<<F.X<<F.Y<<F.Z;}for(const FColor& K:Q.Value.C){uint32 U=K.DWColor();*A<<U;}for(int32 I:Q.Value.I)*A<<I;}
 UE_LOG(LogTemp,Display,TEXT("GEO %d pieces in %s"),All.Num(),*File);
}
// The last line of the run: what has its own component. Loose ones are written triangle by triangle too, Geo<map>_loose.bin, numbered by their line in the text.
static void GeoDumpThings(const AField* S){
 if(!GeoDumping())return;TArray<FString> Out;TUniquePtr<FArchive> A(IFileManager::Get().CreateFileWriter(*(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Geo%d_loose.bin"),S->District))));
 const auto Put=[&](const TCHAR* Kind,const USceneComponent* C,const FTransform& T,const FBox& B,const FString& Name){
  const FVector P=T.GetLocation(),K=T.GetScale3D(),M=B.GetCenter(),E=B.GetExtent();const FQuat Q=T.GetRotation();FString Tags;for(const FName& N:C->ComponentTags)Tags+=TEXT(",")+N.ToString();const auto Body=Cast<UPrimitiveComponent>(C);
  Out.Add(FString::Printf(TEXT("%s|%s|%s|%.2f %.2f %.2f|%.5f %.5f %.5f %.5f|%.3f %.3f %.3f|%.2f %.2f %.2f|%.2f %.2f %.2f|%d|%d"),Kind,*Name,*Tags,P.X,P.Y,P.Z,Q.X,Q.Y,Q.Z,Q.W,K.X,K.Y,K.Z,M.X,M.Y,M.Z,E.X,E.Y,E.Z,Body?int32(Body->GetCollisionEnabled()):0,C->IsVisible()?1:0));};
 for(TActorIterator<AActor> It(S->GetWorld());It;++It){
  TInlineComponentArray<UPrimitiveComponent*> All(*It);for(auto C:All){
   if(auto B=Cast<UBoxComponent>(C)){Put(TEXT("box"),C,C->GetComponentTransform(),FBox(-B->GetUnscaledBoxExtent(),B->GetUnscaledBoxExtent()),C->GetName());continue;}
   if(auto Many=Cast<UInstancedStaticMeshComponent>(C)){if(auto M=Many->GetStaticMesh())for(int32 i=0;i<Many->GetInstanceCount();i++){FTransform T;if(Many->GetInstanceTransform(i,T,true))Put(TEXT("many"),C,T,M->GetBoundingBox(),M->GetName());}continue;}
   if(auto One=Cast<UStaticMeshComponent>(C)){if(auto M=One->GetStaticMesh();M&&!M->GetName().StartsWith(TEXT("SM_"))||(M&&!C->ComponentTags.ContainsByPredicate([](const FName& N){return N.ToString().StartsWith(TEXT("Bin"));})))Put(TEXT("mesh"),C,C->GetComponentTransform(),M->GetBoundingBox(),M->GetName());continue;}
   if(auto Loose=Cast<UProceduralMeshComponent>(C);Loose&&!C->ComponentTags.ContainsByPredicate([](const FName& N){return N.ToString().StartsWith(TEXT("Bin"));})){
    FBox B(ForceInit);for(int32 i=0;i<Loose->GetNumSections();i++)if(const auto Sec=Loose->GetProcMeshSection(i))B+=Sec->SectionLocalBox;if(!B.IsValid)continue;
    for(int32 i=0;A&&i<Loose->GetNumSections();i++)if(const auto Sec=Loose->GetProcMeshSection(i)){int32 Key=Out.Num(),Np=Sec->ProcVertexBuffer.Num(),Ni=Sec->ProcIndexBuffer.Num();*A<<Key<<Np<<Ni;for(const auto& V:Sec->ProcVertexBuffer){FVector3f F(C->GetComponentTransform().TransformPosition(V.Position));*A<<F.X<<F.Y<<F.Z;}for(const auto& V:Sec->ProcVertexBuffer){uint32 U=V.Color.DWColor();*A<<U;}for(uint32 I:Sec->ProcIndexBuffer){int32 J=int32(I);*A<<J;}}
    Put(TEXT("loose"),C,C->GetComponentTransform(),B,C->GetName());}
  }}
 for(const auto& M:S->Marks)Out.Add(FString::Printf(TEXT("mark|%s||%.1f %.1f %.1f|%.1f"),*M.Key.ToString(),M.Value.P.X,M.Value.P.Y,M.Value.P.Z,M.Value.Yaw));
 const auto Spots=[&](const TCHAR* Kind,const TArray<FVector>& All){for(const auto& P:All)Out.Add(FString::Printf(TEXT("%s|||%.1f %.1f %.1f|0"),Kind,P.X,P.Y,P.Z));};Spots(TEXT("check"),S->Checks);Spots(TEXT("entry"),S->Entries);Spots(TEXT("cache"),S->Caches);
 for(const auto& L:S->Ladders)Out.Add(FString::Printf(TEXT("ladder|||%.1f %.1f %.1f|%.1f|%.3f %.3f"),L.Foot.X,L.Foot.Y,L.Foot.Z,L.Top,L.Into.X,L.Into.Y));
 for(const auto& H:S->Hops)Out.Add(FString::Printf(TEXT("hop|||%.1f %.1f %.1f|%d|%.1f %.1f %.1f"),H.A.X,H.A.Y,H.A.Z,H.Both?1:0,H.B.X,H.B.Y,H.B.Z));
 const FString File=FPaths::ProjectSavedDir()/FString::Printf(TEXT("Geo%d.txt"),S->District);FFileHelper::SaveStringArrayToFile(Out,*File);UE_LOG(LogTemp,Display,TEXT("GEO %d things in %s"),Out.Num(),*File);A.Reset();FPlatformMisc::RequestExit(false);
}
