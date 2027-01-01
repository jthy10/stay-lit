// What the campaign adds to the four towns: the pub in Rockledge, the dispatch booth in Harrow Street, the arsenal and its empty pad in
// Pinewood, the relay hut and the helicopter at Skybreak. Included by Ward.cpp after Shops.inl; each town calls its own set last of all.
//
// They are only built in the campaign (Tale()), so the other modes keep their collision. Everything a set draws goes into batches of its own
// (SetBin), so no baked piece of the town changes; bake with -StorySets and the sets are baked beside it. A set starts its own random numbers.
// Thing() is a model of Pipeline/Sets that stands alone and can be taken, opened or moved: it carries its name as a ComponentTag.
// StorySetsTable.inl has the sizes. Until a model is imported a plain block of its size stands in for it.
#include "StorySetsTable.inl"
struct FStorySets:FShopKit {
 static bool Asked(){static const bool On=FParse::Param(FCommandLine::Get(),TEXT("StorySets"));return On;}
 bool Tale() const{return Asked()||Field->Chapter>=0;}
 struct FSet { // while it lives, the numbers and the batches are the set's own
  FStorySets& B;FRandomStream R;int Bin;float Wet,Grub,Rst;
  FSet(FStorySets& In,int Id):B(In),R(In.R),Bin(In.SetBin),Wet(In.WetOn),Grub(In.Grubby),Rst(In.Rusted){B.SetBin=Id;B.R.Initialize(7100+Id);}
  ~FSet(){B.R=R;B.SetBin=Bin;B.WetOn=Wet;B.Grubby=Grub;B.Rusted=Rst;}
 };
 // ---- events of the cutscenes, as the sets hear them ----
 static TMap<FName,int32>& Heard(){static TMap<FName,int32> H;return H;} // the number says which came last
 static TMap<FName,double>& HeardAt(){static TMap<FName,double> H;return H;} // and this one when, in the world's seconds
 static int32 When(const TCHAR* Name){const auto N=Heard().Find(FName(Name));return N?*N:0;}
 static bool Heard(const TCHAR* Name){return When(Name)>0;}
 static bool Filming(AField* S){
#ifdef CINEMA_READY
  return ACinema::Busy(S);
#else
  return false;
#endif
 }
 // The first scene of the story plays: the last evening on which everything is still whole. The same on every machine.
 static bool LastCall(AField* S){
#ifdef CINEMA_READY
  const auto Film=ACinema::Of(S);return ACinema::Busy(S)&&Film&&Film->Scene==Story::SLastCall;
#else
  return false;
#endif
 }
 // Seconds since an event of the scene that runs, -1 while it is still to come. Read from the script and its clock, not from what was heard:
 // a guest who comes late never hears the events before him.
 static float Behind(AField* S,const TCHAR* Name){
#ifdef CINEMA_READY
  if(const auto Q=ACinema::Sheet(S))for(const auto& C:Q->Cues)if(C.Kind==Cine::FScene::CueEvent&&C.Name==Name){const float T=ACinema::Clock(S)-C.T;return T>=0?T:-1;}
#endif
  return -1;
 }
 void Listen(){
  Heard().Reset();HeardAt().Reset();if(Blind||Baking())return;
#ifdef CINEMA_READY
  static bool On=false;if(!On){On=true;ACinema::OnEvent().AddLambda([](AField* S,FName N){static int32 Turn=0;Heard().Add(N,++Turn);if(S&&S->GetWorld())HeardAt().Add(N,S->GetWorld()->GetTimeSeconds());});}
#endif
 }
 // ---- models that stand alone ----
 TMap<FString,UMaterialInstanceDynamic*> SetLooks;
 UMaterialInterface* SetLook(UMaterialInterface* M,bool Out){
  if(!M)return M;auto& D=SetLooks.FindOrAdd(M->GetPathName()+(Out?TEXT("^"):TEXT("_")));if(!D){D=UMaterialInstanceDynamic::Create(M,Field);D->SetScalarParameterValue(TEXT("Snow"),Out?SnowOn:0);D->SetScalarParameterValue(TEXT("Soot"),0);D->SetScalarParameterValue(TEXT("Wet"),Out?WetOn:0);D->SetScalarParameterValue(TEXT("Dirt"),Grubby);D->SetScalarParameterValue(TEXT("Rust"),Rusted);}return D;
 }
 static UStaticMesh* SetMesh(const TCHAR* Name){return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Night/Sets/P_%s.P_%s"),Name,Name),nullptr,LOAD_NoWarn);}
 static FVector SetSize(const TCHAR* Name){const auto S=SetSizes().Find(Name);return S?*S:FVector(20);}
 UStaticMeshComponent* Thing(const TCHAR* Name,FVector P,FRotator Turn=FRotator::ZeroRotator,const TCHAR* Tag=nullptr,USceneComponent* On=nullptr,bool Out=false,float Cull=0,FVector Scale=FVector::OneVector){
  if(Blind||Baking()||(!On&&Far(At(P))))return nullptr;auto Mesh=SetMesh(Name);const FVector S=SetSize(Name);const bool Stand=!Mesh;if(Stand&&(FCString::Strstr(Name,TEXT("pane"))||FCString::Strstr(Name,TEXT("glass"))||FCString::Strstr(Name,TEXT("blur"))))return nullptr; // a block in place of glass would hide what is behind it
  if(Stand){Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"),nullptr,LOAD_NoWarn);UE_LOG(LogTemp,Warning,TEXT("SETS no model %s yet"),Name);if(!Mesh)return nullptr;}
  const FVector Q=On?P:At(P);auto C=Part<UStaticMeshComponent>(On?On:Root,Stand?Q+(On?Turn:FRotator(F.GetRotation()*Turn.Quaternion())).RotateVector(FVector(0,0,S.Z*.5)):Q);
  C->SetMobility(EComponentMobility::Movable);C->SetRelativeRotation(On?Turn.Quaternion():F.GetRotation()*Turn.Quaternion());C->SetRelativeScale3D(Stand?S/100:Scale);C->SetStaticMesh(Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->bAffectDistanceFieldLighting=false;
  if(Stand)C->SetMaterial(0,Night::Finish(6));else for(int k=0;k<Mesh->GetStaticMaterials().Num();k++)C->SetMaterial(k,SetLook(Mesh->GetMaterial(k),Out));
  const double Big=S.GetMax();if(Cull<=0)Cull=Big<16?1100:Big<45?2200:Big<130?4200:Big<340?7000:0;if(Cull>0)C->SetCullDistance(Cull);C->SetCastShadow(Big>9);if(Tag)C->ComponentTags.Add(Tag);return C;
 }
 // One of the players' own guns standing on its butt, muzzle up, its side to the room: what a hero takes from a rack is the gun he then holds. P is under the butt.
 UStaticMeshComponent* Standing(int Which,FVector P,const TCHAR* Tag,float Yaw=0,float Lean=0){
  if(Blind||Baking()||Far(At(P)))return nullptr;auto Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Night/Guns/View/SM_Carry%d.SM_Carry%d"),Which,Which),nullptr,LOAD_NoWarn);if(!Mesh)return nullptr;
  const FBox B=Mesh->GetBoundingBox();const FQuat Q=F.GetRotation()*(FRotator(0,Yaw,0).Quaternion()*FRotator(90-Lean,0,0).Quaternion());auto C=Part<UStaticMeshComponent>(Root,At(P)-Q.RotateVector(FVector(B.Min.X,B.GetCenter().Y,B.GetCenter().Z)));
  C->SetMobility(EComponentMobility::Movable);C->SetRelativeRotation(Q);C->SetStaticMesh(Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->bAffectDistanceFieldLighting=false;C->SetCullDistance(3200);if(Tag)C->ComponentTags.Add(Tag);return C;
 }
 // Many of one kind, drawn together.
 void Things(const TCHAR* Name,const TArray<FTransform>& Where){
  if(Blind||Baking()||Where.IsEmpty())return;auto Mesh=SetMesh(Name);if(!Mesh){for(const auto& W:Where)Thing(Name,W.GetLocation(),W.Rotator());return;}
  auto C=NewObject<UInstancedStaticMeshComponent>(Field);C->SetupAttachment(Root);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->bAffectDistanceFieldLighting=false;C->NumCustomDataFloats=3;
  for(int k=0;k<Mesh->GetStaticMaterials().Num();k++)C->SetMaterial(k,SetLook(Mesh->GetMaterial(k),false));const float Big=SetSize(Name).GetMax(),Cull=Big<16?1100:Big<45?2200:Big<130?4200:7000;C->SetCullDistances(int32(Cull*.85f),int32(Cull));C->SetCastShadow(Big>9);C->RegisterComponent();
  const float White[3]={1,1,1};for(const auto& W:Where)C->SetCustomData(C->AddInstance(W*F),MakeArrayView(White,3),false);C->MarkRenderStateDirty();
 }
 void Alive(TFunction<void(AField*,const FVector&,float)> Step){if(!Blind&&!Baking()&&Air.IsValid())Air->Live.Add(MoveTemp(Step));}
 // The leaf of a story door. The rules open the way (Opened), but a scene that plays at that moment opens it with its own event, when the hand is there.
 void Leaf(UStaticMeshComponent* C,const TCHAR* Door,const TCHAR* Open,const TCHAR* Shut,float Angle,float PerSecond){
  if(!C)return;Alive([W=TWeakObjectPtr<UStaticMeshComponent>(C),Base=C->GetRelativeRotation(),Door=FName(Door),Open,Shut,Angle,PerSecond,Now=0.f,Want=0.f,Calm=0.f](AField* S,const FVector&,float D) mutable{
   if(!W.IsValid())return;const bool Film=Filming(S);Calm=Film?0:Calm+D;const int32 O=When(Open),X=When(Shut);if(Film){if(O||X)Want=O>X;}else if(Calm>1.5f)Want=S->Opened.Contains(Door);
   if(Now==Want)return;Now=FMath::FInterpConstantTo(Now,Want,D,PerSecond);W->SetRelativeRotation(Base+FRotator(0,Angle*FMath::SmoothStep(0.f,1.f,Now),0));});
 }
 // Something a scene takes for good on an event.
 void Taken(UStaticMeshComponent* C,const TCHAR* On){if(C)Alive([W=TWeakObjectPtr<UStaticMeshComponent>(C),On](AField*,const FVector&,float){if(W.IsValid()&&W->IsVisible()&&Heard(On))W->SetVisibility(false);});}
 // ---- walls with clean openings ----
 struct FHole {float X,W,Z0,Z1;};
 // A wall on y=0 facing -Y, 24 thick. The solid parts are drawn and stop everything; what fills a hole is up to the caller.
 void Clean(float L,float H,TArray<FHole> Holes,int Out,FColor To,int In,FColor Ti){
  Holes.Sort([](const FHole& A,const FHole& B){return A.X<B.X;});
  const auto Piece=[&](float X0,float X1,float Z0,float Z1){if(X1-X0<1||Z1-Z0<1)return;const FVector C((X0+X1)*.5f,0,(Z0+Z1)*.5f),S(X1-X0,0,Z1-Z0);
   Box(Out,C+FVector(0,7,0),S+FVector(0,14,0),To,300,FRotator::ZeroRotator,8);{TGuardValue<int> G(Band,1);Box(In,C+FVector(0,19,0),S+FVector(0,10,0),Ti,260,FRotator::ZeroRotator,4);}Solid(C+FVector(0,12,0),S+FVector(0,24,0),0,Ring(Out));};
  float From=-L*.5f;for(const auto& G:Holes){Piece(From,G.X-G.W*.5f,0,H);Piece(G.X-G.W*.5f,G.X+G.W*.5f,0,G.Z0);Piece(G.X-G.W*.5f,G.X+G.W*.5f,G.Z1,H);From=G.X+G.W*.5f;}Piece(From,L*.5f,0,H);
 }
 // A frame round a hole and sashes in it; Bars across and down.
 void Frame(const FHole& G,FColor C,int Across,int Down,int M=TWood,float Deep=20){
  const float Zm=(G.Z0+G.Z1)*.5f,Hh=G.Z1-G.Z0;for(int e:{-1,1})Box(M,FVector(G.X+e*(G.W*.5f-4),9,Zm),FVector(8,Deep,Hh),C,130);for(float Z:{G.Z0+4,G.Z1-4})if(Z>6)Box(M,FVector(G.X,9,Z),FVector(G.W,Deep,8),C,130);
  for(int i=1;i<Across;i++)Box(M,FVector(G.X-G.W*.5f+G.W*i/Across,9,Zm),FVector(4.5f,7,Hh),C,130);for(int i=1;i<Down;i++)Box(M,FVector(G.X,9,G.Z0+Hh*i/Down),FVector(G.W,7,4.5f),C,130);
 }
#include "StorySetsPub.inl"
#include "StorySetsEvening.inl"
#include "StorySetsBooth.inl"
#include "StorySetsCamp.inl"
#include "StorySetsRelay.inl"
#include "StorySetsHeli.inl"
};
