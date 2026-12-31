// What the Operator (BossOperator.inl), Patient Zero (BossPatient.inl) and the elites (Elites.inl) are built from. Included by Bosses.inl.
// ---- what the Operator, Patient Zero and the elites share
// The order of the Stance values each of them sends, so every machine can draw and sound what the server is doing.
namespace Night {
enum EGunStance:uint8 {GunMoves,GunSeeks,GunLocks,GunFires,GunHot,GunWide,GunButt,GunSmoke}; // the Operator
enum EHuntStance:uint8 {HuntRuns,HuntOpen,HuntReaches,HuntHolds,HuntLeaps,HuntSheds};         // Patient Zero
// How often this match has been round the line, or how often this town has had its boss outside of Transit. From one on a boss comes back changed.
int32 BossLap(const AField* S){
 static const int32 Told=[]{int32 N=-1;FParse::Value(FCommandLine::Get(),TEXT("Lap="),N);return N;}();if(Told>=0||!S)return FMath::Max(0,Told);
 return S->Transit?S->Towns/LineStops:FMath::Max(0,(S->Wave-1)/5);
}
uint8 BossSurface(const FHitResult& H); // in BossWave.inl
constexpr float WideShare=.022f,GrabShare=.025f,LoseShare=.03f; // how much of his health throws the Operator off his aim, breaks her reach, and breaks her hold
// The same for the bar on screen: what it would take right now, or nothing.
float BossShare(const AHollow* Z){return !Z||Z->Kind!=Titan?0:Z->Variation==3?(Z->Stance==GunSeeks||Z->Stance==GunLocks?WideShare:0):Z->Variation==6?(Z->Stance==HuntReaches?GrabShare:Z->Stance==HuntHolds?LoseShare:0):0;}
// 1 the Operator aims, 2 he presses, 3 he is open; 4 she reaches, 5 she holds Who, 6 she holds someone else, 7 she is open, 8 she is coming down.
uint8 BossState(const AHollow* Z,const ARunner* Who);
}
struct FMind { // kept beside the actor, so that the header stays as it is
 // both
 FVector Aim=FVector::ZeroVector,Off=FVector::ZeroVector,Spot=FVector::ZeroVector,Was=FVector::ZeroVector;TWeakObjectPtr<ARunner> Quarry;
 struct FSeen {FVector At=FVector::ZeroVector;float Since=0,Shot=-99;};TMap<TWeakObjectPtr<ARunner>,FSeen> Known;
 float Clock=0,Next=0,Sound=0;uint8 Shown=0;
 // the Operator
 TMap<TWeakObjectPtr<ARunner>,int32> Dealt;struct FCloud {FVector P;float Age=0,Next=0;};TArray<FCloud> Clouds;
 int32 Shots=0,Bursts=0;float Hot=0,Smoked=-99,Butted=-99,LastView=-99;bool Warning=false,Wide=false,Pressed=false,Close=false,Late=false;double Path=0;FVector From=FVector::ZeroVector,To=FVector::ZeroVector;
 // Patient Zero
 float Chase=0,Blind=0,Swap=0,Open=0,OpenAt=0,Reached=-99,Shed=-99,Dropped=-99,Bite=0;int32 Mashed=0,Need=0,Bites=0,Foot=0;bool Air=false,Popped=false;TWeakObjectPtr<ARunner> Held;
 // elites
 float Charge=0,Heal=0,Plate[2]={0,0};FVector Lit=FVector(1e9);bool Dressed=false;TArray<TWeakObjectPtr<USceneComponent>> Parts[2];
};
struct FBossKit {
 static FMind& Of(const AHollow* Z){
  static TMap<TWeakObjectPtr<const AHollow>,TUniquePtr<FMind>> All;if(auto Found=All.Find(Z))return **Found;
  for(auto It=All.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();return *All.Add(Z,MakeUnique<FMind>());
 }
 static float Any(float A,float B){return FMath::FRandRange(A,B);}
 static FVector Sole(const ARunner* R){return R->GetActorLocation()-FVector(0,0,R->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());}
 static FVector Chest(const ARunner* R){return R->GetActorLocation()+FVector(0,0,R->bIsCrouched?5:20);}
 static bool Up(const ARunner* R){return R&&R->Life>0&&R->GetController();}
 // A straight line for a bullet or an eye. Fences and railings are mostly air, as they are for the survivors' own shots.
 static bool Ray(const UWorld* W,const FVector& A,const FVector& B,FHitResult& H){
  FCollisionQueryParams Skip;for(int32 i=0;i<8;i++){if(!W->LineTraceSingleByObjectType(H,A,B,FCollisionObjectQueryParams(ECC_WorldStatic),Skip))return false;if(!H.GetComponent()||!H.GetComponent()->ComponentHasTag(TEXT("Thin")))return true;Skip.AddIgnoredComponent(H.GetComponent());}return true;}
 static bool Plain(const UWorld* W,const FVector& A,const ARunner* R){FHitResult H;return !Ray(W,A,Chest(R),H)||!Ray(W,A,R->GetActorLocation()+FVector(0,0,R->bIsCrouched?24:62),H);}
 static bool Room(const AHollow* Z,const FVector& Floor,bool Alone=true){FCollisionQueryParams Mine(NAME_None,false,Z);if(!Alone)for(TActorIterator<ARunner> R(Z->GetWorld());R;++R)Mine.AddIgnoredActor(*R);return !Z->GetWorld()->OverlapBlockingTestByChannel(Floor+FVector(0,0,97),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(35,87),Mine);}
 static void Turn(AHollow* Z,const FVector& Way,float D,float Rate){if(!Way.IsNearlyZero())Z->SetActorRotation(FMath::RInterpTo(Z->GetActorRotation(),FRotator(0,Way.Rotation().Yaw,0),D,Rate));}
 static void Stand(AHollow* Z,uint8 Stance){if(Z->Stance!=Stance){Z->Stance=Stance;Z->ForceNetUpdate();}}
 // Along the floor, up ladders and off edges to any place, not only to whoever it hunts. False when there is no way.
 static bool Travel(AHollow* Z,AField* S,const FVector& Goal,float D,FVector& Way){
  auto Nav=S->TownNav.Get();if(!Nav)return false;
  if((Z->Steer-=D)<=0){Z->Steer=.15f;const FVector F=Z->Feet();FTownNav::FStep Go;
   if(Z->Ledge&&Z->Hanging())Z->Heading=(Z->Landing-Z->GetActorLocation()).GetSafeNormal2D();
   else if(Nav->Sight(F,Goal)){Z->Heading=(Goal-F).GetSafeNormal2D();Z->Ledge=false;}
   else if(Nav->Next(Nav->Route(Z,Goal,Z->GetWorld()->GetTimeSeconds()),F,Go)){
    Z->Heading=(Go.To-F).GetSafeNormal2D();if(Go.Move==FTownNav::Climb&&Z->Fall==0){Z->Climbing=true;Z->Landing=Go.To;Z->Apex=Go.Apex;return true;}
    Z->Ledge=Go.Move==FTownNav::Drop;if(Z->Ledge)Z->Landing=Go.To;
   }else return false;}
  Way=Z->Heading;return true;
 }
 // One floor point at most this far from a place, picked by direction and distance.
 static bool FloorAt(const FTownNav* Nav,const FVector& Near,FVector& Out){
  if(FMath::Max(FMath::Abs(Near.X),FMath::Abs(Near.Y))>FTownNav::Half-100)return false;const int32 C=FTownNav::Cell(Near),N=Nav->First[C+1]-Nav->First[C];if(N<=0)return false;Out=Nav->Point(Nav->First[C]+FMath::RandHelper(N));return true;}
 static bool Reaches(const TArray<uint16>& Cost,const FTownNav* Nav,const FVector& P,double Most){const int32 i=Nav->Find(P,1,60);return Cost.IsValidIndex(i)&&Cost[i]!=FTownNav::Far&&Cost[i]*FTownNav::Unit<Most;}
 // ---- pictures
 static void Line(AGunFX* F,const FVector& A,const FVector& B,float Size,const FColor& C,float Life=.055f){
  AGunFX::FMote M;M.P=(A+B)*.5;M.V=(B-A).GetSafeNormal()*.01;M.Life=Life;M.Size=Size;M.Grow=FMath::Max(1.f,float((B-A).Size())*.5f);M.Streak=true;M.C=C;F->Emit(AGunFX::Spark,M);}
 static void Puff(AGunFX* F,const FVector& P,const FVector& V,float Size,float Grow,float Life,const FColor& C){
  AGunFX::FMote M;M.P=P;M.V=V;M.Life=Life;M.Size=Size;M.Grow=Grow;M.Drag=1.6f;M.Turn=Any(0,360);M.Spin=Any(-14,14);M.Seed=Any(0,1);M.C=C;F->Emit(AGunFX::Smoke,M);}
 static void Hoop(AGunFX* F,const FVector& P,float R,int32 N,float Size,const FColor& C){for(int32 k=0;k<N;k++){const float A=2*PI*k/N,B=2*PI*(k+1)/N;Line(F,P+FVector(FMath::Cos(A),FMath::Sin(A),0)*R,P+FVector(FMath::Cos(B),FMath::Sin(B),0)*R,Size,C);}}
 static ARunner* Mine(const AHollow* Z){auto PC=Z->GetWorld()->GetFirstPlayerController();return PC?Cast<ARunner>(PC->GetPawn()):nullptr;}
 static double Eye(const AHollow* Z){auto PC=Z->GetWorld()->GetFirstPlayerController();return PC&&PC->PlayerCameraManager?FVector::Dist(PC->PlayerCameraManager->GetCameraLocation(),Z->GetActorLocation()):1e9;}
 static void Shake(const AHollow* Z,float Most,double Range){if(auto R=Mine(Z);R&&!Lit::Calm())R->Trauma=FMath::Max(R->Trauma,Most*FMath::Clamp(float(1.2-FVector::Dist(R->GetActorLocation(),Z->GetActorLocation())/Range),0.f,1.f));}
 // Things to wear, built from flat pieces in the rest pose and hung on one bone: forward, right and up from that bone.
 struct FGear {
  TArray<FVector> P;TArray<int32> I;TArray<FColor> C;
  void Quad(const FVector& A,const FVector& B,const FVector& D,const FVector& E,FColor T){const int32 S=P.Num();P.Append({A,B,D,E});C.Append({T,T,T,T});I.Append({S,S+1,S+2,S,S+2,S+3,S,S+2,S+1,S,S+3,S+2});}
  void Block(const FVector& Mid,const FVector& Size,FColor T){const FVector E=Size*.5;for(int32 a=0;a<3;a++)for(const int32 s:{-1,1}){FVector O(0),U(0),V(0);O[a]=E[a]*s;U[(a+1)%3]=E[(a+1)%3];V[(a+2)%3]=E[(a+2)%3];Quad(Mid+O-U-V,Mid+O+U-V,Mid+O+U+V,Mid+O-U+V,T);}}
  // A bent plate standing around the bone: half as wide as Deep and Wide say, from one angle to another, thinner towards the rim.
  void Plate(float Deep,float Wide,float From,float To,float Low,float High,float Taper,float Thick,FColor T){
   constexpr int32 N=10,K=4;const auto At=[&](int32 i,int32 k,float Out){const float A=FMath::DegreesToRadians(FMath::Lerp(From,To,float(i)/N)),V=float(k)/K,S=1-Taper*FMath::Square(2*V-1);return FVector(FMath::Cos(A)*(Deep+Out)*S,FMath::Sin(A)*(Wide+Out)*S,FMath::Lerp(Low,High,V));};
   for(int32 i=0;i<N;i++)for(int32 k=0;k<K;k++){Quad(At(i,k,Thick),At(i+1,k,Thick),At(i+1,k+1,Thick),At(i,k+1,Thick),T);if(k==0||k==K-1){const int32 e=k?K:0;Quad(At(i,e,0),At(i+1,e,0),At(i+1,e,Thick),At(i,e,Thick),T);}}
   for(const int32 i:{0,N})for(int32 k=0;k<K;k++)Quad(At(i,k,0),At(i,k,Thick),At(i,k+1,Thick),At(i,k+1,0),T);}
  USceneComponent* Hang(AHollow* Z,int32 Slot,const TCHAR* Look,const FVector& Mid){
   const auto Rig=FRig::For(Z->Mesh->GetSkeletalMeshAsset());if(!Rig||P.IsEmpty())return nullptr;const int32 Bone=Rig->Bone[Slot];TArray<FVector> Nor;TArray<FVector2D> Uv;Nor.Init(FVector::UpVector,P.Num());Uv.Init(FVector2D(.5,.5),P.Num());
   for(int32 i=0;i+3<P.Num();i+=4){FVector Q=FVector::CrossProduct(P[i+1]-P[i],P[i+2]-P[i]).GetSafeNormal();if(Q.IsZero())Q=FVector::UpVector;if((Q|(P[i]-Mid))<0)Q=-Q;for(int32 k=0;k<4;k++)Nor[i+k]=Q;}
   auto M=NewObject<UProceduralMeshComponent>(Z);M->CreateMeshSection(0,P,I,Nor,Uv,C,TArray<FProcMeshTangent>(),false);if(auto L=LoadObject<UMaterialInterface>(nullptr,Look))M->SetMaterial(0,L);
   M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetupAttachment(Z->Mesh,Z->Mesh->GetBoneName(Bone));const FTransform& Rest=Rig->Rest[Bone];M->SetRelativeTransform(FTransform(Rig->Face,Rest.GetLocation())*Rest.Inverse());M->RegisterComponent();return M;}
 };
 static constexpr const TCHAR* Solid=TEXT("/Game/Night/M_Base.M_Base");static constexpr const TCHAR* Glow=TEXT("/Game/Night/M_Glow.M_Glow");
#include "BossOperator.inl"
#include "BossPatient.inl"
 // ---- Elites.inl
 static void EliteTick(AHollow* Z,float D,AField* S);static bool Covered(const AHollow* Z,uint8 Slot,const FVector& Way);static bool Armoured(AHollow* Z,uint8 Slot,const FVector& Way,float Damage);static void Clang(AHollow* Z,uint8 Slot,const FVector& Way);static void EliteDress(AHollow* Z);static void EliteEnd(AHollow* Z,AField* S);static void EliteOut(AHollow* Z);static void EliteStruck(AHollow* Z,ARunner* R,AField* S);
};
// For tests only. 0: he has shot at nobody yet, 1: he has shot at everyone, 2: one burst from overheating, 3: she starts from a jog and may do anything, 4: she is at full speed.
namespace Night {void BossTold(AHollow* Z,uint8 What);}
void Night::BossTold(AHollow* Z,uint8 What){
 auto& M=FBossKit::Of(Z);if(What<2)for(TActorIterator<ARunner> R(Z->GetWorld());R;++R){auto& K=M.Known.FindOrAdd(*R);K.Shot=What?float(Z->GetWorld()->GetTimeSeconds()):-99;K.Since=Z->GetWorld()->GetTimeSeconds();}
 if(What<2)M.Bursts=0;if(What==2){M.Bursts=FBossKit::GunBursts-1;for(TActorIterator<ARunner> R(Z->GetWorld());R;++R)M.Known.FindOrAdd(*R).Shot=Z->GetWorld()->GetTimeSeconds();}if(What==3){M.Chase=M.Open=0;M.Reached=M.Shed=-99;}if(What==4)M.Chase=FBossKit::HuntRise;
}
uint8 Night::BossState(const AHollow* Z,const ARunner* Who){
 if(!Z||Z->Kind!=Titan)return 0;if(Z->Variation==3)return Z->Stance==GunHot?3:Z->Trick==Raging&&Z->Stance!=GunWide?2:Z->Stance==GunSeeks||Z->Stance==GunLocks?1:0;
 if(Z->Variation==6)return Z->Stance==HuntOpen?7:Z->Stance==HuntReaches?4:Z->Stance==HuntHolds?FBossKit::Holding(Z,Who)?5:6:Z->Stance==HuntLeaps?8:0;return 0;
}
