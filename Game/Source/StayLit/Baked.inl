// District geometry baked to Nanite. The builder still describes every piece from its seeds; a
// baked mesh only stands in for a piece when both agree, so changed map code falls back to
// drawing at run time until it is baked again:
// Delete Content/Night/Baked/District<N>_* first, then, one district at a time:
//   UnrealEditor-Cmd StayLit.uproject /Game/Night/DriveIn -game -NullRHI -Arena=N -BakeTown   (N = 6, 5, 3)
// Included by Ward.cpp before MapKit.inl.
static bool Baking(){
#if WITH_EDITOR
 static const bool On=FParse::Param(FCommandLine::Get(),TEXT("BakeTown"));return On;
#else
 return false;
#endif
}
struct FBakery {
 struct FEntry {int32 Count=0;double Sum[4]={};};
 int32 District=-1;TMap<FString,FEntry> Known;
 static FEntry Measure(const FBatch& G){
  FEntry E;E.Count=G.P.Num();for(int32 i=0;i<G.P.Num();i++){const double K=1+i%7;E.Sum[0]+=G.P[i].X*K;E.Sum[1]+=G.P[i].Y*K;E.Sum[2]+=G.P[i].Z*K;E.Sum[3]+=(G.C[i].R+2.*G.C[i].G+3.*G.C[i].B)*K;}return E;
 }
 FString Table() const{return FPaths::ProjectContentDir()/TEXT("Ward")/FString::Printf(TEXT("Baked%d.txt"),District);}
 FString Folder(int32 M) const{return FString::Printf(TEXT("/Game/Night/Baked/District%d_%02d"),District,M);}
 void Open(int32 Which){
  District=Which;Known.Reset();if(Baking())return;TArray<FString> Lines;FFileHelper::LoadFileToStringArray(Lines,*Table());
  for(const auto& L:Lines){TArray<FString> V;L.ParseIntoArrayWS(V);if(V.Num()<6)continue;FEntry E;E.Count=FCString::Atoi(*V[1]);for(int32 i=0;i<4;i++)E.Sum[i]=FCString::Atod(*V[2+i]);Known.Add(V[0],E);}
 }
 UStaticMesh* Find(const FString& Name,const FBatch& G,int32 M) const{
  const auto Was=Known.Find(Name);if(!Was)return nullptr;const FEntry Is=Measure(G);bool Same=Is.Count==Was->Count;
  for(int32 i=0;i<4;i++)Same&=FMath::Abs(Is.Sum[i]-Was->Sum[i])<=1+.02*Is.Count;
  if(!Same){UE_LOG(LogTemp,Warning,TEXT("MAP baked piece %s is out of date (%d for %d; off by %.1f %.1f %.1f %.1f)"),*Name,Is.Count,Was->Count,Is.Sum[0]-Was->Sum[0],Is.Sum[1]-Was->Sum[1],Is.Sum[2]-Was->Sum[2],Is.Sum[3]-Was->Sum[3]);return nullptr;}
  return LoadObject<UStaticMesh>(nullptr,*(Folder(M)+TEXT(".")+Name),nullptr,LOAD_NoWarn);
 }
#if WITH_EDITOR
 TMap<int32,UPackage*> Boxes;TMap<FString,FEntry> Made;TMap<int32,TArray<UStaticMesh*>> Meshes;TSet<UPackage*> Looks;
 void Add(const FString& Name,const FBatch& G,UMaterialInterface* Look,int32 M){
  if(!Look||G.I.IsEmpty()||(Look->GetBlendMode()!=BLEND_Opaque&&Look->GetBlendMode()!=BLEND_Masked))return;
  if(auto Base=Look->GetMaterial())if(!Base->bUsedWithNanite){Base->bUsedWithNanite=true;Looks.Add(Base->GetPackage());}
  auto& Box=Boxes.FindOrAdd(M);if(!Box){Box=CreatePackage(*Folder(M));Box->AddToRoot();}
  FMeshDescription D;FStaticMeshAttributes A(D);A.Register();const auto Group=D.CreatePolygonGroup();A.GetPolygonGroupMaterialSlotNames()[Group]=TEXT("Look");
  auto Spot=A.GetVertexPositions();auto Nor=A.GetVertexInstanceNormals();auto Col=A.GetVertexInstanceColors();auto Uv=A.GetVertexInstanceUVs();TArray<FVertexInstanceID> Ids;
  for(int32 i=0;i<G.P.Num();i++){const auto V=D.CreateVertex();Spot[V]=FVector3f(G.P[i]);const auto I=D.CreateVertexInstance(V);Nor[I]=FVector3f(G.N[i]);Col[I]=FVector4f(FLinearColor(G.C[i]));Uv.Set(I,0,FVector2f(G.UV[i]));Ids.Add(I);}
  for(int32 i=0;i+2<G.I.Num();i+=3){const FVertexInstanceID T[3]={Ids[G.I[i]],Ids[G.I[i+1]],Ids[G.I[i+2]]};D.CreateTriangle(Group,MakeArrayView(T,3));}
  auto S=NewObject<UStaticMesh>(Box,*Name,RF_Public|RF_Standalone);FStaticMaterial Slot(Look,TEXT("Look"),TEXT("Look"));Slot.UVChannelData=FMeshUVChannelInfo(1.f);S->GetStaticMaterials().Add(Slot);
  auto& Src=S->AddSourceModel();auto& B=Src.BuildSettings;B.bRecomputeNormals=false;B.bRecomputeTangents=true;B.bUseMikkTSpace=true;B.bGenerateLightmapUVs=false;B.bUseFullPrecisionUVs=true;B.DistanceFieldResolutionScale=0;B.MaxLumenMeshCards=0;
  S->CreateMeshDescription(0,MoveTemp(D));S->CommitMeshDescription(0);
  // Ray traced shadows use the fallback mesh, so it keeps every triangle.
  auto N=S->GetNaniteSettings();N.bEnabled=true;N.FallbackTarget=ENaniteFallbackTarget::PercentTriangles;N.FallbackPercentTriangles=1;S->SetNaniteSettings(N);
  S->bGenerateMeshDistanceField=false;S->CreateBodySetup();S->GetBodySetup()->CollisionTraceFlag=CTF_UseSimpleAsComplex;S->SetLightingGuid();
  Meshes.FindOrAdd(M).Add(S);Made.Add(Name,Measure(G));
 }
 static bool Write(UPackage* P,UObject* Main){
  FSavePackageArgs How;How.TopLevelFlags=RF_Public|RF_Standalone;How.SaveFlags=SAVE_NoError;P->MarkPackageDirty();
  return UPackage::SavePackage(P,Main,*FPackageName::LongPackageNameToFilename(P->GetName(),FPackageName::GetAssetPackageExtension()),How);
 }
 void Save(){
  int32 Bad=0;TArray<UStaticMesh*> All;for(auto& B:Meshes)All.Append(B.Value);UStaticMesh::BatchBuild(All,true);
  for(auto S:All)if(!S->HasValidNaniteData()){Bad++;UE_LOG(LogTemp,Error,TEXT("BAKE no Nanite data for %s"),*S->GetName());}
  for(auto& B:Boxes)if(!Write(B.Value,nullptr)){Bad++;UE_LOG(LogTemp,Error,TEXT("BAKE could not save %s"),*B.Value->GetName());}
  for(auto P:Looks)if(!Write(P,nullptr)){Bad++;UE_LOG(LogTemp,Error,TEXT("BAKE could not save %s"),*P->GetName());}
  FString Text;for(const auto& E:Made)Text+=FString::Printf(TEXT("%s %d %.3f %.3f %.3f %.3f\n"),*E.Key,E.Value.Count,E.Value.Sum[0],E.Value.Sum[1],E.Value.Sum[2],E.Value.Sum[3]);
  if(!Bad)FFileHelper::SaveStringToFile(Text,*Table());
  UE_LOG(LogTemp,Display,TEXT("BAKE DONE district %d: %d meshes in %d packages, %d materials, %d problems"),District,All.Num(),Boxes.Num(),Looks.Num(),Bad);FPlatformMisc::RequestExit(false);
 }
#else
 void Add(const FString&,const FBatch&,UMaterialInterface*,int32){}
 void Save(){}
#endif
};
#if WITH_EDITOR
// One-off: -game -NullRHI -Arena=6 -TrimMachines cuts the old generator and receiver out of the older Blackridge meshes.
static void TrimMachines(){
 int32 Bad=0;TArray<FString> Paths;for(int32 L:{0,6,8,11,12,16,18,19,20,21,22})Paths.Add(FString::Printf(TEXT("/Game/Night/Blackwood/Meshes/SM_Layer%02d"),L));
 for(const auto Name:{TEXT("Original"),TEXT("weathered_peeling_timber"),TEXT("weathered_planks"),TEXT("wood_planks")})Paths.Add(FString(TEXT("/Game/Night/NextIteration/Meshes/SM_"))+Name);
 for(const auto& Path:Paths){
  auto S=LoadObject<UStaticMesh>(nullptr,*(Path+TEXT(".")+FPaths::GetBaseFilename(Path)),nullptr,LOAD_NoWarn);auto D=S?S->GetMeshDescription(0):nullptr;if(!D){Bad++;UE_LOG(LogTemp,Error,TEXT("TRIM cannot read %s"),*Path);continue;}
  const FVector Scale=S->GetSourceModel(0).BuildSettings.BuildScale3D;const FBox Before=S->GetBoundingBox();TArray<FTriangleID> Gone;
  for(const auto Id:D->Triangles().GetElementIDs()){
   bool In=true;double Mid=0;for(const auto V:D->GetTriangleVertices(Id)){const FVector P=FVector(D->GetVertexPosition(V))*Scale;Mid+=P.Z/3;In&=P.Z>-30&&P.Z<420&&(P.Size2D()<230||FVector2D::Distance(FVector2D(P),FVector2D(1100,0))<230);}
   if(In&&Mid>12)Gone.Add(Id);
  }
  const int32 All=D->Triangles().Num();UE_LOG(LogTemp,Display,TEXT("TRIM %s: %d of %d triangles, size %s"),*S->GetName(),Gone.Num(),All,*Before.GetSize().ToCompactString());
  if(Gone.IsEmpty()||Gone.Num()==All)continue;
  D->DeleteTriangles(Gone);FElementIDRemappings Map;D->Compact(Map);S->CommitMeshDescription(0);S->Build(true);
  if(!S->HasValidNaniteData()||!FBakery::Write(S->GetPackage(),S)){Bad++;UE_LOG(LogTemp,Error,TEXT("TRIM could not save %s"),*Path);}
 }
 UE_LOG(LogTemp,Display,TEXT("TRIM DONE %d problems"),Bad);FPlatformMisc::RequestExit(false);
}
#endif
static FBakery& Bakery(int32 District){static FBakery One;if(One.District!=District)One.Open(District);return One;}
