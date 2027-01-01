// Air you can see: dust, mist and embers whose motion lives in the vertex shader.
// Nothing here costs game time once it is made. Included by Ward.cpp.
// Whether this town has the new air: lit.Air in Air.inl says what the numbers mean.
static bool AirNew(int32 Map){static const auto Use=IConsoleManager::Get().FindTConsoleVariableDataInt(TEXT("lit.Air"));const int32 V=Use?Use->GetValueOnGameThread():0;return V==1||(V>=8&&Map>=3&&Map<31&&((V>>Map)&1));}
static int32 AirTown(){const auto S=GWorld?GWorld->GetGameState<AField>():nullptr;return S?S->District:0;}
static UMaterialInterface* AirLook(const TCHAR* Name){
 // Smoke with a lit side and a shaded side (Pipeline/Air), where it has been made.
 if(!FCString::Strcmp(Name,TEXT("M_Plume")))if(AirNew(AirTown()))if(auto Round=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Air/M_Vapour.M_Vapour"),nullptr,LOAD_NoWarn))return Round;
 return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Night/Surface/%s.%s"),Name,Name),nullptr,LOAD_NoWarn);}
// Count sprites, all at the origin; the material reads each one's place and seed from UV1 and UV2.
static UProceduralMeshComponent* Sprites(USceneComponent* Root,const TCHAR* Look,int32 Count,float Reach,int32 Seed,UMaterialInstanceDynamic** Tune=nullptr){
 auto Base=AirLook(Look);if(!Base)return nullptr;
 FRandomStream R(Seed);TArray<FVector> P,N;TArray<FVector2D> UV,A,B;TArray<int32> I;const int32 V=Count*4;P.Reserve(V);N.Reserve(V);UV.Reserve(V);A.Reserve(V);B.Reserve(V);I.Reserve(Count*6);
 for(int32 i=0;i<Count;i++){
  const FVector2D X(R.FRand(),R.FRand()),Y(R.FRand(),R.FRand());const int32 J=P.Num();
  // Spread by a hair, so no triangle is thrown away as empty before the shader moves it.
  for(int32 v=0;v<4;v++){P.Add(FVector(v&1,v>>1,0)*.01);N.Add(FVector::UpVector);UV.Add(FVector2D(v&1,v>>1));A.Add(X);B.Add(Y);}I.Append({J,J+1,J+2,J+2,J+1,J+3});
 }
 auto M=Part<UProceduralMeshComponent>(Root);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCastShadow(false);M->SetVisibleInRayTracing(false);M->bAffectDynamicIndirectLighting=false;
 M->CreateMeshSection(0,P,I,N,UV,A,B,TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>(),false);
 // Two far corners give the bounds their true size.
 M->CreateMeshSection(1,{FVector(-Reach),FVector(Reach),FVector(Reach)},{0,1,2},{FVector::UpVector,FVector::UpVector,FVector::UpVector},{},TArray<FColor>(),TArray<FProcMeshTangent>(),false);M->SetMeshSectionVisible(1,false);
 auto D=UMaterialInstanceDynamic::Create(Base,M);M->SetMaterial(0,D);if(Tune)*Tune=D;return M;
}
// Embers and smoke over an open flame.
static void FireColumn(USceneComponent* Root,FVector P,float Size=1){
 static const TCHAR* Kinds[]={TEXT("M_Embers"),TEXT("M_Plume")};
 for(int32 k=0;k<2;k++){
  UMaterialInstanceDynamic* D=nullptr;auto M=Sprites(Root,Kinds[k],k?14:46,k?520:360,900+k,&D);if(!M)continue;
  M->SetRelativeLocation(P);M->SetCullDistance(k?5200:3600);D->SetScalarParameterValue(TEXT("Height"),(k?430:270)*Size);D->SetScalarParameterValue(TEXT("Spread"),(k?22:26)*Size);D->SetScalarParameterValue(TEXT("Size"),k?32*Size:.85f);
  if(k&&D->GetBaseMaterial()&&D->GetBaseMaterial()->GetName()==TEXT("M_Vapour")){D->SetScalarParameterValue(TEXT("Rate"),.13f);D->SetScalarParameterValue(TEXT("Thick"),.34f);D->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.15f,.14f,.135f));} // soot: dark, and as warm as the fire below makes it
 }
}
struct FAirborne {
 TWeakObjectPtr<UProceduralMeshComponent> Dust,Mist;TWeakObjectPtr<UMaterialInstanceDynamic> DustLook,MistLook;TWeakObjectPtr<UStaticMeshComponent> Bank;
 float Shown=-1;bool Storming=false; // sheets of rain blow through instead of mist drifting
 void Make(USceneComponent* Root,int Map){
  UMaterialInstanceDynamic* D=nullptr;Storming=Map==6;
  if(auto M=Sprites(Root,TEXT("M_Motes"),Map==3?900:1500,1200,51,&D)){
   Dust=M;DustLook=D;D->SetVectorParameterValue(TEXT("Box"),FLinearColor(900,900,520));D->SetVectorParameterValue(TEXT("Drift"),Map==5?FLinearColor(16,9,-5):Map==4?FLinearColor(9,2,-4):FLinearColor(7,3,-1.5f));D->SetScalarParameterValue(TEXT("Size"),Map==5?.42f:Map==4?.36f:.32f);
   D->SetVectorParameterValue(TEXT("Tint"),Map==5?FLinearColor(.62,.56,.50):Map==3?FLinearColor(.82,.88,.95):Map==4?FLinearColor(.78,.75,.64):FLinearColor(.74,.72,.68));
  }
  if(auto M=Sprites(Root,TEXT("M_Wisp"),Map==3?46:34,3600,52,&D)){
   Mist=M;MistLook=D;D->SetVectorParameterValue(TEXT("Box"),FLinearColor(4600,4600,Map==3?900:640));D->SetVectorParameterValue(TEXT("Drift"),Map==3?FLinearColor(150,46,0):Map==6?FLinearColor(260,112,0):Map==5?FLinearColor(34,20,4):FLinearColor(22,9,0));D->SetScalarParameterValue(TEXT("Size"),Map==3?260:220);D->SetScalarParameterValue(TEXT("Reach"),2200);D->SetScalarParameterValue(TEXT("Sway"),40);
   D->SetVectorParameterValue(TEXT("Tint"),Map==3?FLinearColor(.74,.82,.90):Map==5?FLinearColor(.40,.31,.25):Map==4?FLinearColor(.44,.45,.38):FLinearColor(.50,.57,.66));
  }
  auto Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));auto Thick=AirLook(TEXT("M_Bank"));
  if(Cube&&Thick){
   auto C=Part<UStaticMeshComponent>(Root);C->SetStaticMesh(Cube);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->SetVisibleInRayTracing(false);C->bAffectDynamicIndirectLighting=false;C->SetWorldScale3D(FVector(120,120,16));
   auto L=UMaterialInstanceDynamic::Create(Thick,C);L->SetVectorParameterValue(TEXT("Tint"),Map==5?FLinearColor(.80,.66,.54):Map==4?FLinearColor(.80,.82,.70):FLinearColor(.80,.87,.94));L->SetScalarParameterValue(TEXT("Thick"),Tune(TEXT("BankLevel="),Map==3?.00080f:Map==5?.00095f:Map==4?.00055f:Map==6?.0021f:.00125f));C->SetMaterial(0,L);Bank=C;
  }
 }
 void Tick(const FVector& Eye,float Feet,float Cover,bool Below){
  for(auto C:{(USceneComponent*)Dust.Get(),(USceneComponent*)Mist.Get()})if(C)C->SetWorldLocation(Eye);
  if(Bank.IsValid())Bank->SetWorldLocation(FVector(Eye.X,Eye.Y,Feet+620));
  // Rooms are dusty; mist stays outside, and hangs again in the tunnels.
  if(FMath::IsNearlyEqual(Shown,Cover+Below*2,.02f))return;Shown=Cover+Below*2;
  if(DustLook.IsValid())DustLook->SetScalarParameterValue(TEXT("Amount"),FMath::Lerp(.45f,1.f,Cover));
  if(MistLook.IsValid())MistLook->SetScalarParameterValue(TEXT("Amount"),(Below?.16f:(Storming?.34f:.20f)*(1-Cover))*Tune(TEXT("WispLevel="),1));
 }
};
