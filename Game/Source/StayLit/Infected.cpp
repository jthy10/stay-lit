#include "Infected.h"
#include "Story.h"
#include "Ward.h"
#include "Train.h"
#include "Mocap.h"
#include "Beast.h"
#include "GunFX.h"
#include "Fire.h"
#include "Folk.h"
#include "Face.h"
#include "TownNav.h"
#include "PutBack.h"
#include "ClimbLook.h"
#include "Algo/Count.h"
#include "Camera/CameraActor.h"
#include "Kismet/GameplayStatics.h"
#include "UI/LitTheme.h"
#include "Components/CapsuleComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "TimerManager.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "ProceduralMeshComponent.h"
using namespace Night;
// Clip numbers in Mocap.bin, grouped by what they are for.
static constexpr int32 CrawlClip=20,HookClip=28,RiseClip=31,FeedClip=33;
static const TArray<int32> Travels[KindCount]={{0,1,2,3},{4,5,6,7},{8,10,11,12},{14,15,16},{12},{17,18,19},{CrawlClip},{8,10,11,12},{0,1,2,3},{12}};
static const TArray<int32> Strolls={0,1,3,8,10,11};
static const float Targets[KindCount]={62,80,122,248,112,430,64,135,95,150};
static const TCHAR* Bodies[]={TEXT("Delivery_Male_01"),TEXT("Male_Adult_08"),TEXT("Female_Adult_01"),TEXT("Male_Adult_14"),TEXT("Medical_Female_01"),TEXT("Business_Male_06"),TEXT("Female_Adult_08"),TEXT("Male_Adult_18"),TEXT("Police_Male_06"),TEXT("Construction_Male_04")};
static USkeletalMesh* BodyMesh(int32 i){return LoadObject<USkeletalMesh>(nullptr,*FString::Printf(TEXT("/Game/Night/Infected/%s.%s"),Bodies[i],Bodies[i]));}
static UTexture* BodyTexture(int32 i,const TCHAR* Part){const FString N=FString::Printf(TEXT("T_%s_%s"),Bodies[i],Part);return LoadObject<UTexture>(nullptr,*FString::Printf(TEXT("/Game/Night/Infected/Textures/%s.%s"),*N,*N),nullptr,LOAD_NoWarn);}
namespace Night {
bool MakePerson(USkeletalMeshComponent* Mesh,int32 Body,const FLinearColor& Cloth){
 Body=FMath::Clamp(Body,0,int32(UE_ARRAY_COUNT(Bodies))-1);auto Asset=BodyMesh(Body);if(!Asset||Clips().IsEmpty())return false;
 Mesh->SetSkeletalMeshAsset(Asset);Mesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);Mesh->SetAnimInstanceClass(UInfectedAnim::StaticClass());Mesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;Mesh->bReceivesDecals=false;
 auto Flesh=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Infected/M_Infected.M_Infected"));auto Hair=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Infected/M_InfectedHair.M_InfectedHair"));
 const auto Rig=FRig::For(Asset);const auto Names=Mesh->GetMaterialSlotNames();
 for(int32 i=0;i<Names.Num();i++){
  const FString Name=Names[i].ToString();const bool IsHair=Name.Contains(TEXT("opacity")),IsHead=Name.Contains(TEXT("head"));
  if(Name.Contains(TEXT("helmet"))||Name.Contains(TEXT("tools"))){Mesh->ShowMaterialSection(i,i,false,0);continue;}
  auto M=UMaterialInstanceDynamic::Create(IsHair?Hair:Flesh,Mesh);Mesh->SetMaterial(i,M);
  if(auto T=BodyTexture(Body,IsHair?TEXT("opacity_D"):IsHead?TEXT("head_D"):TEXT("body_D")))M->SetTextureParameterValue(TEXT("Color"),T);if(IsHair)continue;
  if(auto T=BodyTexture(Body,IsHead?TEXT("head_N"):TEXT("body_N")))M->SetTextureParameterValue(TEXT("Normal"),T);
  M->SetScalarParameterValue(TEXT("Gore"),0);M->SetVectorParameterValue(TEXT("Cloth"),Cloth);M->SetVectorParameterValue(TEXT("Flesh"),FLinearColor(1.75f,1.12f,.84f));
  if(Rig){M->SetVectorParameterValue(TEXT("Forward"),FLinearColor(Rig->Face.GetForwardVector()));M->SetVectorParameterValue(TEXT("Right"),FLinearColor(Rig->Face.GetRightVector()));}
 }
 return true;
}
static USkeletalMesh* SurvivorMesh(int32 Look){
 static const TCHAR* Names[LookCount]={TEXT("Man1"),TEXT("Man2"),TEXT("Woman1"),TEXT("Woman2")};
 const TCHAR* Name=Names[FMath::Clamp(Look,0,LookCount-1)];return LoadObject<USkeletalMesh>(nullptr,*FString::Printf(TEXT("/Game/Night/Survivors/SK_%s.SK_%s"),Name,Name));
}
bool MakeSurvivor(USkeletalMeshComponent* Mesh,int32 Look){
 // The people of the campaign wear what they went out in, never a uniform.
 if(Look>=LookCount){if(!MakeCast(Mesh,uint8(Look-LookCount+1)))return false;Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->SetGenerateOverlapEvents(false);Mesh->SetBoundsScale(1.6f);return true;}
 auto Asset=SurvivorMesh(Look);if(!Asset||Clips().IsEmpty()||!FRig::For(Asset))return false;
 if(Mesh->GetSkeletalMeshAsset()!=Asset)Mesh->SetSkeletalMeshAsset(Asset);
 Mesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);Mesh->SetAnimInstanceClass(UInfectedAnim::StaticClass());Mesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
 Mesh->bReceivesDecals=false;Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->SetGenerateOverlapEvents(false);Mesh->SetBoundsScale(1.6f);return true;
}
FTransform ChestOf(const USkeletalMeshComponent* Mesh){
 const auto Rig=Mesh?FRig::For(Mesh->GetSkeletalMeshAsset()):nullptr;if(!Rig)return Mesh?Mesh->GetComponentTransform():FTransform::Identity;
 const int32 B=Rig->Bone[SSpine2];const FTransform T=Mesh->GetBoneTransform(B);
 return FTransform(T.GetRotation()*(Rig->Align[SSpine2]*Rig->Face.Inverse()*Rig->Rest[B].GetRotation()).Inverse(),T.GetLocation());
}
}
void AHollow::Preload(UObject* Owner,TArray<TObjectPtr<UObject>>& Keep){
 if(Keep.Num())return;Clips();
 for(int32 i=0;i<UE_ARRAY_COUNT(Bodies);i++){auto M=BodyMesh(i);Keep.Add(M);FRig::For(M);for(auto P:{TEXT("body_D"),TEXT("body_N"),TEXT("head_D"),TEXT("head_N"),TEXT("opacity_D")})Keep.Add(BodyTexture(i,P));}
 for(int32 i=0;i<LookCount;i++)if(auto M=SurvivorMesh(i)){Keep.Add(M);FRig::For(M);}
}
AHollow::AHollow(){
 PrimaryActorTick.bCanEverTick=true;bReplicates=true;SetReplicateMovement(true);
 Hull=CreateDefaultSubobject<UCapsuleComponent>(TEXT("Hull"));SetRootComponent(Hull);
 Hull->InitCapsuleSize(34,89);Hull->SetCollisionProfileName(TEXT("BlockAllDynamic"));Hull->SetGenerateOverlapEvents(false);
 for(auto C:{ECC_Pawn,ECC_Visibility,ECC_Camera,ECC_WorldDynamic,ECC_PhysicsBody})Hull->SetCollisionResponseToChannel(C,ECR_Ignore);
 Mesh=CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Mesh"));Mesh->SetupAttachment(Hull);
 Mesh->SetUsingAbsoluteLocation(true);Mesh->SetUsingAbsoluteRotation(true);Mesh->SetUsingAbsoluteScale(true);
 Mesh->SetGenerateOverlapEvents(false);Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->bReceivesDecals=false;
 SetNetUpdateFrequency(20);SetMinNetUpdateFrequency(8);SetNetCullDistanceSquared(FMath::Square(30000.));
}
void AHollow::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps)const{
 Super::GetLifetimeReplicatedProps(OutLifetimeProps);
 DOREPLIFETIME(AHollow,Elite);DOREPLIFETIME(AHollow,Sight);DOREPLIFETIME(AHollow,Stance);
 DOREPLIFETIME(AHollow,Kind);DOREPLIFETIME(AHollow,Variation);DOREPLIFETIME(AHollow,Health);DOREPLIFETIME(AHollow,Mood);DOREPLIFETIME(AHollow,Take);
 DOREPLIFETIME(AHollow,Limbs);DOREPLIFETIME(AHollow,Wounds);DOREPLIFETIME(AHollow,Impact);DOREPLIFETIME(AHollow,Trick);DOREPLIFETIME(AHollow,Ride);DOREPLIFETIME(AHollow,Grip);DOREPLIFETIME(AHollow,Full);DOREPLIFETIME(AHollow,ImpactPart);
}
#include "Specials.inl"
#include "Bosses.inl"
#include "Elites.inl"
#include "BossFree.inl"
// lit.ClimbGap: nobody starts up a ladder while the one before is less than this above, and nobody climbs closer behind. Big ones never wait, and no one waits long. 0: as it was.
static TAutoConsoleVariable<int32> ClimbGap(TEXT("lit.ClimbGap"),85,TEXT("centimetres between two on the same ladder"));
#include "ClimbHollow.inl"
void AHollow::BeginPlay(){Super::BeginPlay();Mesh->AddTickPrerequisiteActor(this);Seen=GetActorLocation();if(Kind>=0)Make();}
void AHollow::Make(){
 if(Kind<0||Mesh->GetSkeletalMeshAsset()||Clips().IsEmpty())return;
 Kind=FMath::Clamp(Kind,0,KindCount-1);
 // Neighbouring seeds start out alike, so scramble them before the first pick.
 FRandomStream R(int32(HashCombine(GetTypeHash(Variation*2654435),GetTypeHash(Kind*977+5))));for(int32 i=0;i<4;i++)R.FRand();
 const int32 Body=Kind==Titan?(Variation==6?4:Variation==5?9:8):Heavy()?(R.FRand()<.5f?0:9):R.RandHelper(UE_ARRAY_COUNT(Bodies));
 auto Asset=BodyMesh(Body);if(!Asset)return;
 Mesh->SetSkeletalMeshAsset(Asset);Mesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);Mesh->SetAnimInstanceClass(UInfectedAnim::StaticClass());
 const float Size=Heavy()?1.24f:R.FRandRange(.94f,1.06f);Mesh->SetWorldScale3D(FVector(Size));
 // The server needs exact bodies for hits even when nobody is looking.
 Mesh->VisibilityBasedAnimTickOption=HasAuthority()?EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones:EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
 if(HasAuthority()){
  Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Mesh->SetCollisionObjectType(ECC_PhysicsBody);Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);Mesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
 }
 auto Flesh=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Infected/M_Infected.M_Infected"));auto Hair=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Infected/M_InfectedHair.M_InfectedHair"));
 const auto Rig=FRig::For(Asset);const FVector Ahead=Rig?Rig->Face.GetForwardVector():FVector::ForwardVector,Side=Rig?Rig->Face.GetRightVector():FVector::RightVector;
 const FLinearColor Cloths[]={FLinearColor(1,1,1),FLinearColor(.62,.66,.72),FLinearColor(.75,.62,.5),FLinearColor(.5,.52,.48),FLinearColor(.85,.8,.74),FLinearColor(.45,.42,.44)};
 const FLinearColor Cloth=Cloths[R.RandHelper(6)]*R.FRandRange(.5f,.85f),Skin=FMath::Lerp(FLinearColor(1,.97,.9),FLinearColor(.70,.80,.72),R.FRand())*R.FRandRange(.72f,1.05f);
 const float Seed=R.FRandRange(0.f,20.f),Gore=R.FRandRange(.65f,1.15f);const auto Names=Mesh->GetMaterialSlotNames();
 for(int32 i=0;i<Names.Num();i++){
  const FString Name=Names[i].ToString();const bool IsHair=Name.Contains(TEXT("opacity")),IsHead=Name.Contains(TEXT("head"));
  if(Name.Contains(TEXT("helmet"))||Name.Contains(TEXT("tools"))){Mesh->ShowMaterialSection(i,i,false,0);continue;}
  auto M=UMaterialInstanceDynamic::Create(IsHair?Hair:Flesh,this);Mesh->SetMaterial(i,M);
  if(auto T=BodyTexture(Body,IsHair?TEXT("opacity_D"):IsHead?TEXT("head_D"):TEXT("body_D")))M->SetTextureParameterValue(TEXT("Color"),T);
  if(IsHair)continue;
  if(auto T=BodyTexture(Body,IsHead?TEXT("head_N"):TEXT("body_N")))M->SetTextureParameterValue(TEXT("Normal"),T);
  M->SetScalarParameterValue(TEXT("Seed"),Seed);M->SetScalarParameterValue(TEXT("Gore"),Gore);M->SetVectorParameterValue(TEXT("Cloth"),Cloth);M->SetVectorParameterValue(TEXT("Flesh"),Skin);
  M->SetVectorParameterValue(TEXT("Forward"),FLinearColor(Ahead));M->SetVectorParameterValue(TEXT("Right"),FLinearColor(Side));Skins.Add(M);
 }
 Leg=(Rig?Rig->Leg:80)*Size;Reach=Size;
 Gait[0]=Strolls[R.RandHelper(Strolls.Num())];Gait[1]=Travels[Kind][R.RandHelper(Travels[Kind].Num())];Gait[2]=23+R.RandHelper(5);
 Pace=FMath::Clamp(Targets[Kind]*R.FRandRange(.9f,1.12f)/Natural(Gait[1]),.75f,1.65f);
 Bias=R.FRandRange(-1.f,1.f);Lean=R.FRandRange(Kind>=Jogger&&Kind!=Crawler?2.f:-2.f,11.f);Voice=R.FRandRange(.5f,7.f);Poll=R.FRandRange(0.f,.4f);Twitch=R.FRandRange(0.f,100.f);
 if(auto A=Cast<UInfectedAnim>(Mesh->GetAnimInstance())){
  A->Want.Girth=Heavy()?1.24f:R.FRandRange(.86f,1.2f);A->Want.Limbs=Heavy()?1.18f:R.FRandRange(.86f,1.08f);A->Want.Jaw=R.FRandRange(.05f,.6f);
  A->Want.Clip=Gait[2];A->Want.Frame=R.FRandRange(0.f,80.f);A->Want.Fade=1;
 }
 if(Kind==Crawler||Limbs&Legless)Lower();
 if(Special())SpecialDress();
 Shown=255;ShowWounds();Animate(0);
}
FVector AHollow::Chest() const{if(BeastLow(this))return GetActorLocation()-FVector(0,0,35);return GetActorLocation()+FVector(0,0,Mood==Lying||Limbs&Legless||Kind==Crawler?-10:35);}
FVector AHollow::SkullPoint() const{
 const auto Rig=FRig::For(Mesh->GetSkeletalMeshAsset());if(!Rig)return Chest();
 const FTransform T=Mesh->GetBoneTransform(Rig->Bone[SHead]),N=Mesh->GetBoneTransform(Rig->Bone[SNeck]);
 return T.GetLocation()+(T.GetLocation()-N.GetLocation()).GetSafeNormal()*7*Reach;
}
float AHollow::Natural(int32 Clip) const{const FClip& C=Clips()[Clip];return FMath::Max(5.f,C.Distance*Leg*30/C.Frames);}
int32 AHollow::PickClip(float Speed) const{
 if(Kind==Crawler||Limbs&Legless)return CrawlClip;
 if(Speed<7)return Gait[2];
 if(Limbs&(LeftLeg|RightLeg))return (Limbs&LeftLeg?4:5)+(Variation&1?2:0);
 return Mood==Roaming||(Mood==Searching&&!Loud)?Gait[0]:Gait[1];
}
float AHollow::Swift(bool Stroll) const{
 auto S=GetWorld()->GetGameState<AField>();const float Skill=(.98f+.05f*(S?S->Difficulty:1)+(S?FMath::Min(.22f,.02f*S->Wave):0))*(GetWorld()->GetTimeSeconds()<Haste?1.35f:1.f); // Haste: a scream drives them on
 if(Kind==Crawler||Limbs&Legless)return Natural(CrawlClip)*1.65f*Skill;
 if(Limbs&(LeftLeg|RightLeg)){const int32 C=(Limbs&LeftLeg?4:5)+(Variation&1?2:0);return FMath::Min(Natural(C)*1.6f,Natural(Gait[1])*Pace)*Skill;}
 return Stroll?Natural(Gait[0])*1.05f:Natural(Gait[1])*Pace*Skill;
}
void AHollow::Lower(){
 if(Hull->GetUnscaledCapsuleHalfHeight()<40)return;
 Hull->SetCapsuleSize(34,34.5f);if(HasAuthority())SetActorLocation(GetActorLocation()-FVector(0,0,54.5),false,nullptr,ETeleportType::TeleportPhysics);
}
void AHollow::Lamed(){if(Limbs&Legless){Fade=.5f;Lower();}if(auto A=Cast<UInfectedAnim>(Mesh->GetAnimInstance())){A->Want.Hang[0]=Limbs&LeftArm?1:0;A->Want.Hang[1]=Limbs&RightArm?1:0;}}
void AHollow::ShowWounds(){
 static const FName Slots_[]={TEXT("Wound0"),TEXT("Wound1"),TEXT("Wound2"),TEXT("Wound3"),TEXT("Wound4"),TEXT("Wound5")};
 for(auto M:Skins)for(int32 i=0;i<FMath::Min(6,Wounds.Num());i++)M->SetVectorParameterValue(Slots_[i],FLinearColor(Wounds[i].Point.X,Wounds[i].Point.Y,Wounds[i].Point.Z,Wounds[i].Size*.1f));
}
void AHollow::Moved(){}
void AHollow::Become(uint8 Next,float Time){
 Mood=Next;Hold=Time;Struck=false;Still=0;
 if(Next==Striking||Next==Staggered||Next==Rising)Take=uint8(Take+1+FMath::RandRange(0,1));
 if(Next==Rising)Hold=Clips()[RiseClip+(Variation&1)].Frames/(30*1.35f);
}
void AHollow::Rouse(const FVector& Point,bool Known){
 if(Health<=0||!HasAuthority())return;
 Mark=Point;Loud=Loud||Known;Notice=1;
 if(Mood==Lying){Become(Rising);return;}
 if(Mood<Alert)Become(Alert,FMath::FRandRange(.35f,1.15f));
 else if(Mood==Searching&&Known)Become(Hunting);
}
void AHollow::Hear(const FVector& Point,float Loudness){
 if(Health<=0||Mood>=Hunting)return;
 const float Near=1-FVector::Dist(Point,GetActorLocation())/Loudness;if(Near<=0)return;
 if(Mood==Lying&&Near<.3f)return;
 Notice+=Near*1.5f;Mark=Point;
 if(Notice>.42f+.4f*FMath::Abs(Bias))Rouse(Point+FVector(FMath::FRandRange(-300.f,300.f),FMath::FRandRange(-300.f,300.f),0)*(1-Near),Near>.5f);
}
bool AHollow::Sees(const ARunner* R) const{
 FHitResult H;const FVector Eyes=GetActorLocation()+FVector(0,0,Mood==Lying||Hull->GetUnscaledCapsuleHalfHeight()<40?10:70);
 return !GetWorld()->LineTraceSingleByObjectType(H,Eyes,R->GetActorLocation()+FVector(0,0,R->bIsCrouched?20:55),FCollisionObjectQueryParams(ECC_WorldStatic));
}
// Sight, light and company, a few times a second.
void AHollow::Think(float D,AField* S){
 if((Poll-=D)>0)return;
 const FVector Pos=GetActorLocation();double Near=1e9;ARunner* Best=nullptr;bool InView=false;float Gain=0;
 for(TActorIterator<ARunner> It(GetWorld());It;++It){
  if(It->Life<=0||!It->GetController())continue;const FVector To=It->GetActorLocation()-Pos;const double Dist=To.Size();
  float Range=It->bIsCrouched&&!It->Sliding()?900:It->GetVelocity().SizeSquared2D()>260000?2300:1700;if(It->LampOn)Range+=800;
  if(Mood==Lying)Range=520;else if(Mood==Feeding)Range*=.5f;else if(Mood>=Alert)Range=4200;
  bool Spotted=false;
  if(Dist<Range&&(Mood>=Alert||Mood==Lying||Dist<240||(GetActorForwardVector()|To.GetSafeNormal())>.1)&&Sees(*It)){
   Spotted=true;Gain=FMath::Max(Gain,float(1-Dist/Range)*2.4f+.3f);
   // Shining the flashlight straight at one is a sure way to be noticed.
   if(It->LampOn&&Dist<2600&&(It->GetBaseAimRotation().Vector()|-To.GetSafeNormal())>.93)Gain+=1.6f;
  }
  if(Spotted!=InView?Spotted:Dist<Near){Near=Dist;Best=*It;InView=Spotted;}
 }
 const float Step=Near>7000?.9f:.24f;Poll=Step*FMath::FRandRange(.85f,1.15f);
 if(Mood<Alert){
  Notice=FMath::Max(0.f,Notice+(Gain>0?Gain:-.25f)*Step*(Mood==Lying?.5f:1.f));
  if(Notice>=1&&Best){
   Prey=Best;Rouse(Best->GetActorLocation(),true);
   for(TActorIterator<AHollow> O(GetWorld());O;++O)if(*O!=this&&O->Health>0&&O->Mood<Alert&&FVector::Dist(O->GetActorLocation(),Pos)<850)O->Notice+=FMath::FRandRange(.1f,.75f);
  }
  return;
 }
 if(InView){Lost=0;Prey=Best;Mark=Best->GetActorLocation();if(Mood==Searching){Loud=true;Become(Hunting);}}
 else Lost+=Step;
 if(Mood==Hunting){
  if(Horde||!Prey.IsValid()||!PreyLives(Cast<ACharacter>(Prey.Get())))Prey=Best;
  auto Folk=FolkNear(this,Near,InView);if(!Folk&&GetUniqueID()/8%2==0&&!Special()&&!Elite&&StoryAstray(GetWorld()->GetGameState<AField>())){double Least=1e18;for(TActorIterator<AFolk> F(GetWorld());F;++F)if(F->Kin()&&FVector::DistSquared(F->GetActorLocation(),Pos)<Least){Least=FVector::DistSquared(F->GetActorLocation(),Pos);Folk=*F;}} // the roof was left: every other one
  if(Folk){Prey=Folk;Mark=Folk->GetActorLocation();Lost=0;} // or one of the families
  if(!Horde&&Lost>10){Loud=false;Lost=0;Become(Searching,FMath::FRandRange(5.f,10.f));}
  if(!Best&&!Horde)Become(Waiting,4);
 }
}
FVector AHollow::Feet() const{return GetActorLocation()-FVector(0,0,Hull->GetScaledCapsuleHalfHeight());}
// Nothing solid between this one and what it is reaching for.
bool AHollow::Clear(const FVector& To) const{
 FHitResult H;return !GetWorld()->LineTraceSingleByObjectType(H,GetActorLocation()+FVector(0,0,Hull->GetScaledCapsuleHalfHeight()<50?0:40),To,FCollisionObjectQueryParams(ECC_WorldStatic));
}
// lit.RimFall 0: as it was, when one who got pushed over the edge of a hole made for the spot he stood on, and so stood there until the watch freed him.
// Only on Harrow Street, the stop of the night train there and the chapter that plays there included: that is where the crowd got stuck at the edge of the platforms. Elsewhere hardly anybody did, and it made Skybreak no better.
static TAutoConsoleVariable<int32> RimFall(TEXT("lit.RimFall"),1,TEXT("1: on Harrow Street whoever hangs over the edge of a hole lets himself slide off it. 2: everywhere. 0: nowhere"));
static bool RimOn(const UWorld* W){const int32 How=RimFall.GetValueOnGameThread();if(How!=1)return How>1;const auto S=W->GetGameState<AField>();const bool On=S&&S->District==4;static int32 Told=-9;if(S&&Told!=S->District){Told=S->District;UE_LOG(LogTemp,Display,TEXT("RIM map %d: %d"),Told,int32(On));}return On;}
// Over open air, whatever the shoulders may be resting on.
bool AHollow::Hanging() const{
 FHitResult Under;const FVector Sole=Feet()+FVector(0,0,20);return !GetWorld()->LineTraceSingleByObjectType(Under,Sole,Sole-FVector(0,0,85),FCollisionObjectQueryParams(ECC_WorldStatic));
}
// Hand over hand up a ladder or through a window: straight up, across, then gravity again.
double AHollow::Room_(const FVector& To,double Top,float* Pace_) const{
 double Least=1e9;const double Mine=Feet().Z;
 for(TActorIterator<AHollow> O(GetWorld());O;++O)if(*O!=this&&(O->Climbing||(!Climbing&&O->Await>0&&O->Mood==Hunting))&&O->Health>0&&FVector::DistSquared(O->Landing,To)<60*60){
  if(!O->Climbing){if(O->Queued>Queued+.02f)return 0;continue;} // whoever has waited longest goes first
  const double Z=O->Feet().Z;if(Z>=Top-4)continue; // over the edge already
  const double G=Climbing?Z-Mine:FMath::Max(0.,Z-Mine);if(G<0||(!Climbing&&Z<Mine-60)||(Climbing&&G==0&&GetUniqueID()<O->GetUniqueID())||G>=Least)continue;Least=G;if(Pace_)*Pace_=O->Kind==Sprinter?230:O->Kind==Jogger?190:140;}
 return Least;
}
void AHollow::Scale(float D){
 const FVector F=Feet();float Pull=Kind==Titan&&Variation==6?430:Kind==Sprinter?230:Kind==Jogger?190:140;FVector P=GetActorLocation();
 if(const int32 Gap=ClimbGap.GetValueOnGameThread();Gap>0&&!Heavy()&&Queued<3&&F.Z<Apex-4){float Next=Pull;const double Up=Room_(Landing,Apex,&Next);if(Up<Gap){const float Slow=FMath::Min(Pull,Up<Gap-20?Next*.7f:Next);Queued+=D*(1-Slow/Pull);Pull=Slow;}} // the pace of the one before, a little less until there is room
 const FVector Off=(Landing-F)*FVector(1,1,0);
 if(F.Z<Apex+3)P.Z+=FMath::Min(double(Pull*D),Apex+4-F.Z);
 else{P+=Off.GetSafeNormal()*FMath::Min(double(Pull*D*1.2f),Off.Size());if(Off.Size()<8){Climbing=false;Fall=0;Steer=0;Queued=0;}}
 SetActorLocation(P,false);if(!Off.IsNearlyZero(5))SetActorRotation(FRotator(0,Off.Rotation().Yaw,0));Stuck=0;
}
void AHollow::Walk(const FVector& Way,float Speed,float D,AField* S){
 const FVector Move=(Way*Speed+Push)*D;Push*=FMath::Exp(-5*D);if(Push.SizeSquared()<16)Push=FVector::ZeroVector;
 const FVector Before=GetActorLocation();FHitResult H;
 // Slide along whatever is touched, so a slope and the rail beside it do not cancel each other out.
 auto Slide=[&](FVector Left){for(int32 i=0;i<3&&!Left.IsNearlyZero(.01);i++){FHitResult Q;AddActorWorldOffset(Left,true,&Q);if(!Q.bBlockingHit)break;const FVector N=Q.ImpactNormal.Z>=.6?Q.ImpactNormal:Q.ImpactNormal.GetSafeNormal2D();if(N.IsNearlyZero())break;Left=FVector::VectorPlaneProject(Left*(1-Q.Time),N)+N*.25;}};
 if(!Move.IsNearlyZero(.001)){
  AddActorWorldOffset(Move,true,&H);
  if(H.bStartPenetrating)SetActorLocation(Before+(H.Normal+FVector(0,0,.2)).GetSafeNormal()*(H.PenetrationDepth+.6)+Move,false);
  else if(H.bBlockingHit&&H.ImpactNormal.Z>=.6)Slide(FVector::VectorPlaneProject(Move*(1-H.Time),H.ImpactNormal)+FVector(0,0,.3));
  else if(H.bBlockingHit){
   // Step over it: a small lift first, because a window or low doorway has no room for a full one.
   const FVector Rest=Move*(1-H.Time),Low=GetActorLocation();FHitResult Skip,Over;bool Stepped=false;const bool Dropping=Ledge&&Hanging(); // on the way down a hole: never climb back out
   if(!Dropping)for(const float Lift:{14.f,48.f}){
    AddActorWorldOffset(FVector(0,0,Lift),true,&Skip);AddActorWorldOffset(Rest.GetSafeNormal2D()*FMath::Max(4.,Rest.Size2D()),true,&Over);
    if(!Over.bBlockingHit||Over.Time>=.5f){AddActorWorldOffset(FVector(0,0,-Lift-2),true,&Skip);Stepped=true;break;}
    SetActorLocation(Low,false);
   }
   if(!Stepped){
    // Caught on a post or the end of a rail: shuffle towards whichever side opens the way.
    const FVector Along=Rest.GetSafeNormal2D(),Side(-Along.Y,Along.X,0);FVector Slip=FVector::ZeroVector;
    if(Stuck>.2f&&!Dropping)for(const float Reach2:{10.f,22.f,36.f}){for(const int32 E:{-1,1}){
     const FVector A=Low+Side*E*Reach2+FVector(0,0,3);FHitResult Q;FCollisionQueryParams Mine(NAME_None,false,this);
     if(!GetWorld()->SweepSingleByObjectType(Q,Low+FVector(0,0,3),A,FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),Hull->GetCollisionShape(-2),Mine)&&!GetWorld()->SweepSingleByObjectType(Q,A,A+Along*26,FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),Hull->GetCollisionShape(-1),Mine)){Slip=Side*E*FMath::Max(1.5,Move.Size2D());break;}}
     if(!Slip.IsZero())break;}
    if(Slip.IsZero())Slide(FVector::VectorPlaneProject(Rest,H.ImpactNormal.GetSafeNormal2D())+H.ImpactNormal.GetSafeNormal2D()*.25);else Slide(Slip);
   }
  }
 }
 // While on the ground the feet follow stairs and slopes down instead of hopping off them.
 FHitResult Floor;const bool Stood=Fall==0;const FVector Held=GetActorLocation();
 if(Stood){AddActorWorldOffset(FVector(0,0,-2-Move.Size2D()*1.1),true,&Floor);if(!Floor.bBlockingHit)SetActorLocation(Held,false);}
 if(!Stood||!Floor.bBlockingHit){Fall=FMath::Max(Fall-980*D,-1600.f);AddActorWorldOffset(FVector(0,0,Fall*D-1.5),true,&Floor);}
 // Perched on the rim of a hole with nothing underneath: tip over the edge instead of hanging there.
 if(Floor.bBlockingHit&&!Floor.bStartPenetrating){
  const FVector Off=(GetActorLocation()-Floor.ImpactPoint)*FVector(1,1,0),Out=Off.GetSafeNormal();
  if(Ledge&&Off.SizeSquared()>(RimOn(GetWorld())?1:144)&&Hanging())Slide(Out*(90*D+FMath::Max(0.,-(Move|Out))));
 }
 if(Floor.bBlockingHit&&Floor.ImpactNormal.Z>.5)Fall=0;
 const float Gone=FVector::Dist2D(GetActorLocation(),Before);
 if(Speed>20){Stuck=Gone<Speed*D*.3f?Stuck+D:FMath::Max(0.f,Stuck-2*D);}
 if(const FVector Out=GetActorLocation();Out.Z<-1400||BesideTower(S->District,Out,5400)){UE_LOG(LogTemp,Display,TEXT("PUTBACK infected kind %d from %s"),int32(Kind),*Out.ToCompactString());Rung=4;S->NoteStuck(this,4,false);if(S->Relocate(this,true)){Settle();S->NoteStuck(this,4,true);Rung=0;}else S->Withdraw(this);} // fell out of the map, or over the edge of the hotel's roof
}
// ---- getting unstuck
// Back to a clean start after being moved somewhere else.
void AHollow::Settle(){
 Climbing=Ledge=false;Fall=0;Steer=0;Stuck=0;Idle=Laps=Retry=0;Closest=FTownNav::Far;Push=FVector::ZeroVector;Anchor=GetActorLocation();
}
// A short way along the route, to a clear piece of floor that leads to the prey.
bool AHollow::Hop(AField* S){
 auto Nav=S->TownNav.Get();const auto Hunted=Cast<ACharacter>(Prey.Get());if(!Nav||!Hunted||Nav->First.IsEmpty())return false;
 const FVector From=Feet(),Goal_=Hunted->GetActorLocation();const double Tall=Hull->GetScaledCapsuleHalfHeight(),Wide=Hull->GetScaledCapsuleRadius();
 const auto& Cost=Nav->Route(Hunted,Goal_-FVector(0,0,Hunted->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),GetWorld()->GetTimeSeconds());
 // Someone may be watching: then it is only a step or two.
 const double Reach2=S->Unseen(From,900)?420:210;const int32 Ring=FMath::CeilToInt(Reach2/FTownNav::Size),X=FTownNav::Axis(From.X),Y=FTownNav::Axis(From.Y);
 TArray<TPair<double,int32>> Pick;
 for(int32 j=FMath::Max(0,Y-Ring);j<=FMath::Min(FTownNav::N-1,Y+Ring);j++)for(int32 i=FMath::Max(0,X-Ring);i<=FMath::Min(FTownNav::N-1,X+Ring);i++){
  const int32 C=j*FTownNav::N+i;
  for(int32 k=Nav->First[C];k<Nav->First[C+1];k++){
   if(!Cost.IsValidIndex(k)||Cost[k]==FTownNav::Far)continue;const FVector P=Nav->Point(k);const double Gap=FVector::Dist2D(P,From);
   if(Gap<60||Gap>Reach2||FMath::Abs(P.Z-From.Z)>160||FVector::Dist2D(P,Goal_)<250)continue;
   Pick.Emplace(Cost[k]*FTownNav::Unit+Gap*.5,k);
  }
 }
 Pick.Sort([](const TPair<double,int32>& A,const TPair<double,int32>& B){return A.Key<B.Key;});
 FCollisionQueryParams Mine(NAME_None,false,this);
 for(int32 n=0;n<FMath::Min(24,Pick.Num());n++){
  const FVector At=Nav->Point(Pick[n].Value);FHitResult Floor;
  if(!GetWorld()->LineTraceSingleByObjectType(Floor,At+FVector(0,0,60),At-FVector(0,0,60),FCollisionObjectQueryParams(ECC_WorldStatic),Mine)||Floor.bStartPenetrating||Floor.ImpactNormal.Z<.65)continue;
  const FVector P=Floor.ImpactPoint+FVector(0,0,Tall+4);
  if(GetWorld()->OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Wide,Tall),Mine))continue;
  SetActorLocation(P,false,nullptr,ETeleportType::TeleportPhysics);return true;
 }
 return false;
}
// Looks twice a second for one that is getting nowhere, whatever the reason: wedged, jittering, walking
// in circles, hanging on a ladder or without a route. Each step it takes to free it is stronger than the last.
void AHollow::Watch(float D,AField* S){
 if((Watched+=D)<.5f)return;const float Step=Watched;Watched=0;const FVector Pos=GetActorLocation();
 const auto Free=[&]{if(Rung){S->NoteStuck(this,Rung,true);Rung=0;}};
 const auto Rest=[&]{Free();Idle=Laps=Retry=0;Closest=FTownNav::Far;Anchor=Pos;};
 if(!Climbing&&(Mood==Staggered||Mood==Rising||Mood==Alert))return;
 const auto Hunted=Cast<ACharacter>(Prey.Get());
 if(!Climbing&&Mood!=Hunting&&Mood!=Searching){Rest();return;}
 if(!PreyLives(Hunted)){Rest();return;}
 const FVector To=Hunted->GetActorLocation()-Pos;const double Gap=To.Size2D();
 if(!Climbing&&Gap<118*Reach+60&&FMath::Abs(To.Z)<170&&Clear(Hunted->GetActorLocation())){Rest();return;}
 // Nearer along the route than ever before counts as progress, and so does ground covered.
 uint16 Cost=FTownNav::Far;
 if(auto Nav=S->TownNav.Get()){
  const auto& All=Nav->Route(Hunted,Hunted->GetActorLocation()-FVector(0,0,Hunted->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),GetWorld()->GetTimeSeconds());
  const int32 Here=Nav->Find(Feet());if(All.IsValidIndex(Here))Cost=All[Here];
 }
 if(FVector::DistSquared(Hunted->GetActorLocation(),PreyAt)>FMath::Square(400.)){PreyAt=Hunted->GetActorLocation();Closest=Cost;Laps=0;}
 // Queueing behind others, or already as near as the floor allows, is waiting rather than being stuck.
 float Rate=Cost<=15?.25f:1.f;
 if(Rate==1)for(TActorIterator<AHollow> O(GetWorld());O;++O){
  if(*O==this||O->Health<=0)continue;const FVector Off=O->GetActorLocation()-Pos;
  if(Off.SizeSquared()<FMath::Square(115.)&&((Off.GetSafeNormal2D()|Heading)>.3||(Off.GetSafeNormal2D()|To.GetSafeNormal2D())>.5)){Rate=.25f;break;}
 }
 const float Stride=FMath::Clamp(Swift(Mood==Searching)*1.1f,45.f,120.f);
 if(int32(Cost)+10<int32(Closest)){Closest=Cost;Idle=Laps=0;Anchor=Pos;}
 else{
  Laps=Mood==Searching?0:Laps+Step*Rate;
  if(FVector::DistSquared(Pos,Anchor)>FMath::Square(double(Stride))){Idle=0;Anchor=Pos;}else Idle+=Step*Rate;
 }
 const float Time=FMath::Max(Idle,Laps-10);
 if(Time<1){Free();return;}
 if(Time>2.5f&&Rung<1){
  Rung=1;S->NoteStuck(this,1,false);
  const FVector Ahead=To.GetSafeNormal2D(),Side=FVector(-Ahead.Y,Ahead.X,0)*(FMath::RandBool()?1:-1);
  Climbing=Ledge=false;Fall=0;Heading=(Side-Ahead*.4).GetSafeNormal2D();Push=Heading*260;Steer=.6f;return;
 }
 if(Time>5&&Rung<2){Rung=2;S->NoteStuck(this,2,false);if(Hop(S)){Climbing=Ledge=false;Fall=0;Steer=0;Push=FVector::ZeroVector;Anchor=GetActorLocation();}return;}
 if(Time>16){
  Rung=4;S->NoteStuck(this,4,false);if(S->Relocate(this,true)){Settle();Free();}else S->Withdraw(this);return;
 }
 if(Time>9&&(Retry-=Step)<=0){
  Retry=2;if(Rung<3){Rung=3;S->NoteStuck(this,3,false);}
  if(S->Relocate(this)){Settle();Free();}
 }
}
void AHollow::Act(float D,AField* S){
 if(Climbing){Cool-=D;Age+=D;Shock=FMath::Max(0.f,Shock-70*D);Scale(D);return;}
 const FVector Pos=GetActorLocation();Cool-=D;Hold-=D;Age+=D;Shock=FMath::Max(0.f,Shock-70*D);
 const FVector Core=S->Generator();auto Hunted=Cast<ACharacter>(Prey.Get());
 auto Turn=[&](const FVector& Way,float Rate){if(!Way.IsNearlyZero())SetActorRotation(FMath::RInterpTo(GetActorRotation(),FRotator(0,Way.Rotation().Yaw,0),D,Rate));};
 FVector Way=FVector::ZeroVector;float Speed=0;
 switch(Mood){
 case Lying:case Feeding:break;
 case Waiting:
  if(Hold<=0){if(FMath::FRand()<.6f){Goal=Pos+FRotator(0,FMath::FRandRange(0.f,360.f),0).Vector()*FMath::FRandRange(250.f,1100.f);Become(Roaming,FMath::FRandRange(5.f,14.f));}else Hold=FMath::FRandRange(3.f,9.f);}
  break;
 case Roaming:{
  Way=(Goal-Pos).GetSafeNormal2D();Speed=Swift(true);
  if((Steer-=D)<=0){Steer=.4f;if(S->TownNav.IsValid()&&!S->TownNav->Sight(Feet(),Feet()+Way*130))Hold=0;}
  if(Hold<=0||Stuck>.6f||FVector::Dist2D(Goal,Pos)<60){Stuck=0;Become(Waiting,FMath::FRandRange(2.f,10.f));}
  Turn(Way,2.2f);break;}
 case Alert:
  Turn(Mark-Pos,4);if(Hold<=0)Become(Loud||Horde?Hunting:Searching,FMath::FRandRange(9.f,15.f));
  break;
 case Rising:if(Hold<=0)Become(Loud||Horde?Hunting:Searching,12);break;
 case Staggered:if(Hold<=0)Become(Hunting);break;
 case Searching:
 case Hunting:{
  const bool Search=Mood==Searching;FVector To=Search?Mark:Hunted?Hunted->GetActorLocation():Core;const double High=FMath::Abs(To.Z-Pos.Z);const FVector Aim=To;To.Z=Pos.Z;const FVector Diff=To-Pos;const double Gap=Diff.Size2D();
  if(Search&&(Hold<=0||(Gap<170&&High<170)||Stuck>2)){Stuck=0;Loud=false;Notice=.3f;Become(Waiting,FMath::FRandRange(2.f,5.f));break;}
  const float Arm=(Hunted?118:150)*Reach;const bool Touch=Gap<Arm+25&&High<170&&(!Hunted||Clear(Aim));
  if(!Search&&Hunted&&Touch&&Cool<=0){Mark=Hunted->GetActorLocation();Become(Striking);break;}
  Speed=Gap<Arm&&Touch?0:Swift(Search&&!Loud);
  if((Steer-=D)<=0){
   Steer=.15f+.05f*FMath::Abs(Bias);Heading=Diff.GetSafeNormal2D();FTownNav::FStep Go;const AActor* Field=Search||Hunted?static_cast<const AActor*>(Hunted):S;
   if(!Field)for(TActorIterator<ARunner> It(GetWorld());It;++It)if(It->GetController()){Field=*It;break;}
   auto Nav=S->TownNav.Get();const FVector From=Feet();
   const auto Sole=[](const AActor* A){auto R=Cast<ACharacter>(A);return R?R->GetActorLocation()-FVector(0,0,R->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()):A->GetActorLocation();};
   // Jostled over a hole on the way past: let go if the floor below is the shorter way.
   if(!Ledge&&Nav&&Field&&Fall==0&&Hanging()){
    FHitResult Pit;const auto& Cost=Nav->Route(Field,Field==S?Core-FVector(0,0,90):Sole(Field),GetWorld()->GetTimeSeconds());
    if(GetWorld()->LineTraceSingleByObjectType(Pit,Pos,Pos-FVector(0,0,1300),FCollisionObjectQueryParams(ECC_WorldStatic))){
     const int32 Here=Nav->Find(From),Deep=Nav->Find(Pit.ImpactPoint);
     if(Deep>=0&&Cost.IsValidIndex(Deep)&&Cost[Deep]!=FTownNav::Far&&(Here<0||Cost[Deep]<Cost[Here])){
      Ledge=true;Landing=Pos;
      if(RimOn(GetWorld())){ // away from the edge he still rests on, far enough to come free of it
       FHitResult Rim;FCollisionQueryParams Mine(NAME_None,false,this);FVector Out=FVector::ZeroVector;
       if(GetWorld()->SweepSingleByObjectType(Rim,Pos+FVector(0,0,2),Pos-FVector(0,0,14),FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),Hull->GetCollisionShape(-1),Mine))Out=(Pos-Rim.ImpactPoint)*FVector(1,1,0);
       if(Out.SizeSquared()<.0004)Out=(Nav->Point(Deep)-Pos)*FVector(1,1,0);if(Out.SizeSquared()<1e-6)Out=GetActorForwardVector();Out=Out.GetSafeNormal2D();
       // Only where his body has room on the way out and below it lies floor that leads on, no deeper than the one he would have come to anyway. Otherwise as before.
       for(const double Away:{60.,45.}){FHitResult Wall,Below;const FVector To_=Pos+Out*Away;
        if(GetWorld()->SweepSingleByObjectType(Wall,Pos+FVector(0,0,4),To_+FVector(0,0,4),FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),Hull->GetCollisionShape(-3),Mine)||!GetWorld()->LineTraceSingleByObjectType(Below,To_,To_-FVector(0,0,1300),FCollisionObjectQueryParams(ECC_WorldStatic)))continue;
        const int32 Under=Nav->Find(Below.ImpactPoint,2,70);if(Under<0||!Cost.IsValidIndex(Under)||Cost[Under]==FTownNav::Far||Below.ImpactPoint.Z<Pit.ImpactPoint.Z-60)continue;Landing=To_;break;}}}
    }
   }
   // Once over the edge there is no changing its mind.
   if(Ledge&&Hanging())Heading=(Landing-Pos).GetSafeNormal2D();
   else if(Nav&&Field&&!(Gap<700&&Nav->Sight(From,Field==S?Core-FVector(0,0,90):Sole(Field)))&&Nav->Next(Nav->Route(Field,Field==S?Core-FVector(0,0,90):Sole(Field),GetWorld()->GetTimeSeconds()),From,Go)){
    Heading=(Go.To-Pos).GetSafeNormal2D();
    if(Go.Move==FTownNav::Climb&&Fall==0&&Mood==Hunting&&(ClimbGap.GetValueOnGameThread()<=0||Heavy()||(Queued+=Await>-.06f?.05f:.001f)>3||Room_(Go.To,Go.Apex)>=ClimbGap.GetValueOnGameThread())){Queued=Await=0;Climbing=true;Landing=Go.To;Apex=Go.Apex;return;}
    if(Go.Move!=FTownNav::Climb)Queued=0;else if(Queued>0){Steer=.05f;Await=.07f;Landing=Go.To;} // somebody is still too low on it
    Ledge=Go.Move==FTownNav::Drop;if(Ledge)Landing=Go.To;
   }else Ledge=false;
   // Shoulders keep a pack apart, and each one drifts a little off the straight line.
   FVector Apart=FVector::ZeroVector;
   for(TActorIterator<AHollow> O(GetWorld());O;++O){if(*O==this||O->Health<=0)continue;const FVector Off=(Pos-O->GetActorLocation())*FVector(1,1,0);const double G=Off.Size();if(G<105)Apart+=(G>1?Off/G:FVector(Bias,1-Bias,0))*(1-G/105)*1.3;}
   const float Weave=FMath::Sin(Age*(.7f+.3f*FMath::Abs(Bias))+Bias*9)*(Gap>500?.22f:.06f);
   Heading=(Heading+FVector::CrossProduct(FVector::UpVector,Heading)*(Ledge?0:Weave)+Apart.GetClampedToMaxSize(Ledge?.25:.9)).GetSafeNormal2D();
  }
  // Turning costs speed, so they swing wide instead of pivoting on the spot.
  Turn(Heading,Kind==Sprinter||Motorman()?6.f:Kind==Jogger?5.f:3.6f);const float Facing=float(GetActorForwardVector()|Heading);
  Way=(GetActorForwardVector()*.65+Heading*.35).GetSafeNormal2D();Speed*=FMath::GetMappedRangeValueClamped(FVector2f(-.2f,.8f),FVector2f(.15f,1.f),Facing);
  if(Ledge&&FVector::Dist2D(Landing,Pos)<20&&Hanging())Speed=0;
  if((Await-=D)>0){Speed=0;Stuck=0;}else if(Speed<=0)Turn(Diff,6);
  break;}
 case Striking:{
  const float Rate=Kind==Sprinter?1.55f:Motorman()?1.3f:Heavy()?.95f:1.25f,Length=Clips()[HookClip+Take%3].Frames/(30*Rate);
  if(!Struck&&Still==0)Hold=Length;Still+=D;Turn((Hunted?Hunted->GetActorLocation():Mark)-Pos,Still<Length*.4f?7.f:1.5f);
  const FVector To=(Hunted?Hunted->GetActorLocation():Mark)-Pos;
  if(Still<Length*.45f&&To.Size2D()>85*Reach){Way=GetActorForwardVector();Speed=FMath::Min(150.f,Swift(false)*.75f);}
  if(!Struck&&Still>=Length*.45f){
   Struck=true;
   if(Hunted){
    if(To.Size2D()<158*Reach&&FMath::Abs(To.Z)<175&&(GetActorForwardVector()|To.GetSafeNormal2D())>.35&&Clear(Hunted->GetActorLocation())&&PreyBites(Hunted)){
     static const int32 Bites[KindCount]={14,13,16,14,36,13,11,12,14,42};const float Skill[]={.7f,1,1.25f,1.55f};
     PreyStruck(Hunted,FMath::RoundToInt((Kind==Titan&&Variation==6?26:Bites[Kind])*(Motorman()?MotorHarm:Skill)[FMath::Clamp(S->Difficulty,0,3)]*(Limbs&(LeftArm|RightArm)?.6f:1)),Pos);if(Elite)if(auto R=Cast<ARunner>(Hunted))FBossKit::EliteStruck(this,R,S);
    }
   }
  }
  if(Hold<=0){Cool=Motorman()?.45f:Heavy()?1.1f:FMath::FRandRange(.15f,.7f);Become(Hunting);}
  break;}
 }
 if(Mood<Alert&&Speed==0&&Fall==0&&Push.IsZero()&&Age>1)return;
 Walk(Way,Speed,D,S);
}
void AHollow::Hit(int32 Damage,FVector Way,uint8 Part){
 if(Health<=0||!HasAuthority())return;
 // Shorted out, his fire put out, changing the magazine, or her chest open: the moment to pour it on.
 const bool Open=Kind==Titan&&((Variation==3&&Stance==GunHot)||(Variation==6&&Stance==HuntOpen));
 if(Open||(Kind==Titan&&(Variation==4||Variation==5)&&Mood==Staggered))Damage=Damage*8/5;
 if(Kind==Titan&&Variation==6&&Stance==HuntHolds&&Part==SHead){auto& M=FBossKit::Of(this);if(!M.Held.IsValid()||Bane!=M.Held)M.Popped=true;}
 Health-=Damage;Shock+=Damage;Notice=1;Loud=true;
 auto S=GetWorld()->GetGameState<AField>();
 if(Health<=0){
  Impact=Way.GetSafeNormal()*FMath::Clamp(150.f+Shock*4,220.f,900.f);if(Ride>=2&&S&&S->Train)Impact=Impact-S->Train->Car[1]->GetForwardVector()*(S->Train->Way>0?1200:-1200); // the tunnel takes it
 ImpactPart=Part;
  if(S)S->Killed(this);if(Elite&&S)FBossKit::EliteEnd(this,S);if(Special()&&S)SpecialDeath(S);
  SetReplicateMovement(false);SetLifeSpan(Ride>=2?1.5f:26);ForceNetUpdate();Collapse();return;
 }
 const float Limit=Kind==Titan?(Trick||Open?1e9f:Motorman()?1700.f:Variation==5?1100.f:FMath::Max(1100.f,Full*.125f)):Heavy()?170:Kind==Bloater?95:Kind==Sprinter?38:46;
 if(Mood!=Rising&&Mood!=Lying&&Shock>Limit&&Mood!=Staggered&&!(Limbs&Legless)&&Kind!=Crawler){
  Push+=Way.GetSafeNormal2D()*FMath::Min(330.f,90+Shock*1.6f);Shock*=.3f;Become(Staggered,FMath::FRandRange(.5f,.85f));
 }else if(Mood<Alert)Rouse(GetActorLocation()-Way*900,true);
 ForceNetUpdate();
}
uint8 AHollow::Shot(const FHitResult& H,const FVector& Way,int32 Tool,float Damage,bool& Head,float Distance){
 const auto Rig=FRig::For(Mesh->GetSkeletalMeshAsset());int32 Slot=SSpine1,Bone=Mesh->GetBoneIndex(H.BoneName);
 if(Rig&&Bone!=INDEX_NONE)Slot=Rig->SlotOf(Bone);
 // A bullet in the head body counts, and so does one close to the skull, because small bones share a
 // body with their neighbours. The face is further out than that distance, so it needs the first rule.
 Head=(Tool>=2&&Slot==SHead)||FVector::Dist(H.ImpactPoint,SkullPoint())<15.5f*Reach;if(Head)Slot=SHead;else if(Slot==SHead)Slot=SNeck;
 const bool Left=Slot==SThighL||Slot==SCalfL||Slot==SFootL,LegHit=Slot>=SThighL,ArmHit=Slot>=SArmL&&Slot<=SHandR&&Slot!=SClavicleR;
 if(Rig&&Wounds.Num()<6&&(Tool!=3||FMath::FRand()<.4f)){
  const int32 B=Bone!=INDEX_NONE&&!Head?Bone:Rig->Bone[Slot];FWoundMark W;W.Point=Rig->Rest[B].TransformPosition(Mesh->GetBoneTransform(B).InverseTransformPosition(H.ImpactPoint));W.Size=uint8((Tool==3?5.2f:Head?4.6f:3.6f)*10);Wounds.Add(W);ShowWounds();
 }
 float Real=Damage;
 if(Head){Real=Damage*(Kind==Titan?1.8f:Tool==3?2.6f:3);if(!Heavy()&&Tool!=3)Real=FMath::Max(Real,float(Health));}
 else if(LegHit){
  Real*=.7f;const int32 s=Left?0:1;LegHurt[s]+=Damage;const uint8 Bit=Left?LeftLeg:RightLeg;
  if(Kind!=Crawler&&!Heavy()&&!(Limbs&Legless)){
   const uint8 Was=Limbs;
   if(LegHurt[s]>=30)Limbs|=Bit;
   if(LegHurt[s]>=86||(Limbs&LeftLeg&&Limbs&RightLeg))Limbs|=Legless;
   if(Limbs!=Was){Lamed();if(Limbs&Legless&&Health>Real){Mood=Hunting;Hold=0;}}
  }
 }else if(ArmHit){
  Real*=.6f;const int32 s=Slot<=SHandL?0:1;ArmHurt[s]+=Damage;if(ArmHurt[s]>=48&&!Heavy()){Limbs|=s?RightArm:LeftArm;Lamed();}
 }
 if(Elite==ElitePlated&&FBossKit::Armoured(this,uint8(Slot),Way,Damage)){Real=Damage*.15f;Head=false;}
 const int32 Dealt=FMath::Max(1,FMath::RoundToInt(Real));Hit(Dealt,Way,uint8(Slot));
 if(Health>0)Flinch(uint8(Slot),Way,uint8(FMath::Clamp(Damage*1.4f,8.f,90.f)));
 return uint8(Slot);
}
void AHollow::Flinch_Implementation(uint8 Part,FVector_NetQuantizeNormal Way,uint8 Force){
 if(Health<=0)return;if(Elite==ElitePlated)FBossKit::Clang(this,Part,Way);
 const FVector L=GetActorRotation().UnrotateVector(Way);const float K=Force*(Heavy()?2.6f:6.5f);
 if(Part==SHead||Part==SNeck){Skull.Speed+=FVector3f(-L.X*K*1.2f,L.Y*K,L.Y*K*.6f);Torso.Speed+=FVector3f(-L.X*K*.35f,0,0);}
 else if(Part>=SThighL)Torso.Speed+=FVector3f(-K*.55f,0,(Part<SThighR?-1:1)*K*.5f);
 else{const float Side=Part>=SClavicleR?1.f:Part>=SClavicleL?-1.f:FMath::Sign(Bias)*.35f;Torso.Speed+=FVector3f(-L.X*K*.8f,L.X*Side*K*1.1f,L.Y*K*.7f);Skull.Speed+=FVector3f(L.X*K*.5f,0,0);}
 const float Cap=520;for(auto P:{&Torso,&Skull})P->Speed=P->Speed.GetClampedToMaxSize(Cap);
 if(auto F=AGunFX::Get(this))if(FMath::FRand()<.45f&&Voice<4.5f){Voice=5.5f;F->At(F->Vary(TEXT("Pain"),3),SkullPoint(),.75f,1-.06f*Bias);}
}
void AHollow::Speak(float D){
 auto F=AGunFX::Get(this);auto PC=GetWorld()->GetFirstPlayerController();if(!F||!PC||!PC->PlayerCameraManager)return;
 Voice-=D;if(Voice>0||FVector::DistSquared(PC->PlayerCameraManager->GetCameraLocation(),GetActorLocation())>FMath::Square(3600.))return;
 const float Pitch=(Heavy()?.72f:Kind==Bloater?.64f:Kind==Screamer?1.42f:1.f)*(1-.09f*Bias);const FVector Mouth=GetActorLocation()+FVector(0,0,70);
 if(Mood==Lying){Voice=8;return;}
 if(Mood==Feeding){Voice=FMath::FRandRange(2.2f,3.6f);F->At(F->Vary(TEXT("Feed"),3),Mouth-FVector(0,0,60),.6f,Pitch);return;}
 if(Mood>=Hunting&&FMath::FRand()<.6f){Voice=FMath::FRandRange(3.5f,9.f);F->At(F->Vary(TEXT("ZombieGroan"),4),Mouth,.5f,Pitch);}
 else{Voice=FMath::FRandRange(5.f,14.f);F->At(F->Vary(TEXT("Idle"),4),Mouth,Mood>=Hunting?.7f:.5f,Pitch);}
}
// The big ones are taller than some ceilings: over the train, inside the cars, under stairs and in low doorways. They look up a few
// times a second, a step ahead as well, and go down as far as they have to. Bodies only: the way they take is the same as ever.
void AHollow::Duck(float D,bool Up,bool Near){
 const float Tall=(Kind==Titan?186:182)*Reach;
 if((RoomPoll-=D)<=0){
  RoomPoll=Near?.07f:.3f;Room=9999;const FVector Sole=Seen-FVector(0,0,Hull->GetScaledCapsuleHalfHeight()),Ahead=GetActorForwardVector();FHitResult H;const FCollisionObjectQueryParams Solid(ECC_WorldStatic);
  if(Up)for(const double Way:{0.,55.,105.,-45.}){ // a wall in front is not a ceiling
   const FVector P=Sole+Ahead*Way+FVector(0,0,95);if(Way!=0&&GetWorld()->LineTraceSingleByObjectType(H,Sole+FVector(0,0,95),P,Solid))continue;
   if(GetWorld()->LineTraceSingleByObjectType(H,P,P+FVector(0,0,Tall-80),Solid)&&!H.bStartPenetrating&&H.ImpactNormal.Z<-.3)Room=FMath::Min(Room,float(95+H.Distance));}
  if(Up)if(const auto S=GetWorld()->GetGameState<AField>())for(const auto& L:S->Lows)if(FMath::Abs(Sole.Z-L.Floor)<70&&L.Area.IsInside(FVector2D(Sole)))Room=FMath::Min(Room,float(L.Top-Sole.Z));
 }
 // Bent double and on its knees it is a little over half as tall.
 const float Aim=Room>=Tall+4?0.f:FMath::Clamp((Tall+10-Room)/(Tall*.44f),.12f,1.f);Crouch=D<=0?Aim:FMath::FInterpTo(Crouch,Aim,D,Aim>Crouch?11.f:5.f);
}
void AHollow::Animate(float D){
 auto A=Cast<UInfectedAnim>(Mesh->GetAnimInstance());if(!A)return;FInfectedPose& W=A->Want;const auto& All=Clips();
 // Clients see positions a few times a second, so the body glides between them.
 const FVector Truth=GetActorLocation(),Was=Seen;
 if(Ride==2)Seen=Truth;else if(HasAuthority()){Seen.X=Truth.X;Seen.Y=Truth.Y;Seen.Z=FMath::Abs(Truth.Z-Seen.Z)>120?Truth.Z:FMath::FInterpTo(Seen.Z,Truth.Z,D,14);}
 else if(FVector::DistSquared(Truth,Seen)>90000)Seen=Truth;
 else FMath::CriticallyDampedSmoothing(Seen,SeenSpeed,Truth,FVector::ZeroVector,D,.11f);
 const auto Rig=FRig::For(Mesh->GetSkeletalMeshAsset());const float Yaw=GetActorRotation().Yaw,Before=Mesh->GetComponentRotation().Yaw+(Rig?Rig->Face.Rotator().Yaw:0);
 const float Face=D<=0||HasAuthority()?Yaw:Before+FMath::FindDeltaAngleDegrees(Before,Yaw)*(1-FMath::Exp(-11*D));
 const FVector Ahead=FRotator(0,Face,0).Vector();const FVector Step=Ride==2?FVector::ZeroVector:(Seen-Was)*FVector(1,1,0);
 const float Turned=FMath::Abs(FMath::FindDeltaAngleDegrees(Before,Face));
 const float Travelled=D>0?FMath::Max3(float(Step.Size()),Turned*.28f,Rise>.3f?float(FMath::Abs(Seen.Z-Was.Z))*.8f:0.f):0;LastTravel=FMath::FInterpTo(LastTravel,D>0?float(Step.Size())/D:0,D,9);
 Mesh->SetWorldLocationAndRotation(Seen-FVector(0,0,Hull->GetScaledCapsuleHalfHeight()+(Kind==Crawler||Limbs&Legless?-1:0)),FRotator(0,Face-(Rig?Rig->Face.Rotator().Yaw:0),0));
 // Going straight up means climbing, so the crawl cycle is turned to face the rungs.
 // lit.Climb: hands and feet on the rungs instead (Scaled, at the end of Tick).
 const float Lift=D>0?float(Seen.Z-Was.Z)/D:0;const bool OnRungs=Rungs(D,Lift);if(OnRungs)Rise=0;Rise=FMath::FInterpTo(Rise,!OnRungs&&Ride!=2&&Lift>70&&LastTravel<70?1.f:0.f,D,7);
 if(Rise>.02f){const FQuat Up(FRotator(0,Face,0).RotateVector(FVector::RightVector),-Rise*1.35f);const FVector Base=Mesh->GetComponentLocation();Mesh->SetWorldLocationAndRotation(Base+Ahead*(-12*Rise)+FVector(0,0,24*Rise),Up*Mesh->GetComponentQuat());}
 int32 Clip=0;bool Timed=false;float Rate=1;const bool Low=Kind==Crawler||Limbs&Legless||Rise>.5f;
 if(Mood==Lying||Mood==Rising){Clip=RiseClip+(Variation&1);Timed=true;Rate=Mood==Lying?0:1.35f;}
 else if(Mood==Feeding){Clip=FeedClip;Timed=true;Rate=0;}
 else if(Mood==Staggered)Clip=21+Take%2;
 else Clip=PickClip(LastTravel);
 if(Low&&Mood!=Lying)Clip=CrawlClip;
 if(Shown!=Mood){
  auto F=AGunFX::Get(this);const FVector Mouth=Truth+FVector(0,0,70);const float Pitch=(Heavy()?.74f:Kind==Bloater?.64f:Kind==Screamer?1.42f:1.f)*(1-.08f*Bias);
  if(Shown!=255&&F){
   if(Mood==Alert||(Mood==Rising)){F->At(F->Vary(TEXT("Alert"),4),Mouth,.85f,Pitch);Voice=4;}
   else if(Mood==Striking){F->At(F->Vary(TEXT("ZombieAttack"),4),Mouth,.8f,Pitch);Voice=3;}
  }
  if(Mood==Striking){W.Upper=HookClip+Take%3;W.UpperFrame=0;}
  if(Shown==255)W.Fade=1;Shown=Mood;
 }
 if(Clip!=W.Clip){
  const bool Match=All[Clip].Distance>0&&All[W.Clip].Distance>0;const float Phase=(W.Frame-All[W.Clip].Onset)/All[W.Clip].Frames;
  W.Old=W.Clip;W.OldFrame=W.Frame;W.Clip=Clip;W.Fade=D>0?0:1;
  W.Frame=Timed?0:Match?All[Clip].Onset+Phase*All[Clip].Frames:FMath::FRandRange(0.f,float(All[Clip].Frames));if(W.Frame<0)W.Frame+=All[Clip].Frames;
 }
 W.Fade=FMath::Min(1.f,W.Fade+D/FMath::Max(.05f,Fade));if(W.Fade>=1)Fade=.28f;
 const FClip& C=All[Clip];
 if(Clip==FeedClip){W.Frame+=FeedTurn*D*22;if(W.Frame>C.Frames-1){W.Frame=C.Frames-1;FeedTurn=-1;}else if(W.Frame<C.Frames*.35f&&FeedTurn<0)FeedTurn=1;}
 else if(Timed)W.Frame=Mood==Lying?0:FMath::Min(W.Frame+D*30*Rate,float(C.Frames-1));
 else if(C.Distance>0)W.Frame+=Travelled/(C.Distance*Leg)*C.Frames*(Mood==Staggered?1.2f:1.f);
 else W.Frame+=D*30*(.85f+.3f*FMath::Abs(Bias));
 if(!Timed&&W.Frame>=C.Frames)W.Frame=FMath::Fmod(W.Frame,float(C.Frames));
 // The gait being left behind keeps moving, so blends never freeze a leg.
 if(W.Fade<1&&All.IsValidIndex(W.Old)&&All[W.Old].Distance>0)W.OldFrame+=Travelled/(All[W.Old].Distance*Leg)*All[W.Old].Frames;
 const float Swing=Kind==Sprinter?1.55f:Motorman()?1.3f:Heavy()?.95f:1.25f;
 if(Ride==2&&W.Upper<0&&Mood!=Staggered){W.Upper=HookClip+FMath::RandHelper(3);W.UpperFrame=0;} // on the outside of the train the arms never stop reaching in
 if(W.Upper>=0){W.UpperFrame+=D*30*Swing;const float End=All[W.Upper].Frames;const bool Done=(Mood!=Striking&&Ride!=2)||W.UpperFrame>=End-6;W.UpperWeight=FMath::FInterpConstantTo(W.UpperWeight,Done?0.f:Low?.55f:1.f,D,Done?4.5f:8.f);if(Done&&W.UpperWeight<=0)W.Upper=-1;}
 Torso.Run(FMath::Min(D,.033f),150,13);Skull.Run(FMath::Min(D,.033f),190,14);
 const float T=GetWorld()->GetTimeSeconds()+Twitch,Jerk=FMath::Pow(FMath::Max(0.f,FMath::Sin(T*.83f)),24.f)*FMath::Sin(T*31)*9;
 const bool Up=Mood!=Lying&&Mood!=Rising&&Mood!=Feeding&&!Low;
 {float Bend=0;if(const auto S=GetWorld()->GetGameState<AField>())for(const FVector& P:S->Ducks)if(FMath::Abs(P.Z-Seen.Z)<160)Bend=FMath::Max(Bend,1-FMath::SmoothStep(70.f,170.f,float(FVector::Dist2D(P,Seen))));if(Heavy()){Duck(D,Up,D<=0||HasAuthority()||Mesh->WasRecentlyRendered(.3f));Bend=FMath::Max(Bend,FMath::Min(1.f,Crouch*1.55f));}Stoop=FMath::FInterpTo(Stoop,Up?Bend:0.f,D,9);}
 W.Torso=FRotator3f(Torso.At.X-(Up?Lean*(1-Stoop):0)-Stoop*(Heavy()?66:52),Torso.At.Y+(Up?Bias*6:0),Torso.At.Z+(Up?Bias*5:0)).Quaternion();
 FRotator3f Gaze(Skull.At.X+(Up?Lean*.7f:0)-Jerk*.4f+Crouch*(Heavy()?44:0),Skull.At.Y+Jerk,Skull.At.Z+Bias*15);
 if(Mood>=Alert&&Mood!=Rising){
  // Eyes stay on the nearest survivor while the body catches up.
  double Near=2200;FVector To=FVector::ZeroVector;for(TActorIterator<ARunner> It(GetWorld());It;++It)if(It->Life>0){const double G=FVector::Dist(It->GetActorLocation(),Truth);if(G<Near){Near=G;To=It->GetActorLocation()+FVector(0,0,55)-(Truth+FVector(0,0,Low?-10:75));}}
  if(Near<2200){const float Look=FMath::Clamp(FMath::FindDeltaAngleDegrees(Face,float(To.Rotation().Yaw)),-58.f,58.f);Gaze.Yaw+=Look*.8f;Gaze.Pitch+=FMath::Clamp(float(To.Rotation().Pitch),-25.f,Low?40.f:25.f)*.8f;}
 }
 W.Skull=FQuat4f::Slerp(W.Skull,Gaze.Quaternion(),D>0?1-FMath::Exp(-(Skull.Speed.SizeSquared()>900?40.f:7.f)*D):1.f);
 W.Jaw=FMath::FInterpTo(W.Jaw,Mood==Striking?1.1f:Mood==Alert?.9f:.15f+.35f*FMath::Abs(Bias)+.1f*FMath::Sin(T*1.7f),D,6);
 auto PC=GetWorld()->GetFirstPlayerController();const bool View=PC&&PC->PlayerCameraManager;const double Far=View?FVector::Dist(PC->PlayerCameraManager->GetCameraLocation(),Seen):9999;
 W.Plant=Up&&Far<(Crouch>.02f?4200:1900);W.Drop=W.Plant&&Rig?Crouch*.46f*Rig->Leg:0; // down on bent knees, with both feet still on the floor
 // Far ones, and those nobody can see, need fewer poses. Anything close stays at full rate.
 const bool Hidden=View&&Far>500&&!Mesh->WasRecentlyRendered(.3f);
 Mesh->SetComponentTickInterval(W.Beast.IsValid()?0:Hidden?.12f:Far>4200?.066f:Far>2400?.033f:0);
 const bool Shade=Far<(Mesh->CastShadow?2300:2000);if(Shade!=bool(Mesh->CastShadow))Mesh->SetCastShadow(Shade);
}
void AHollow::Collapse(){
 if(Down>0)return;Down=.001f;if(Elite)FBossKit::EliteOut(this);Hull->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 const auto Rig=FRig::For(Mesh->GetSkeletalMeshAsset());
 if(auto F=AGunFX::Get(this)){if(ImpactPart!=SHead||FMath::FRand()<.3f)F->At(F->Vary(TEXT("Death"),3),Chest(),.8f,(Heavy()?.74f:1.f)*(1-.08f*Bias));}
 Mesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
 Mesh->SetCollisionObjectType(ECC_PhysicsBody);Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);Mesh->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
 Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);Mesh->SetSimulatePhysics(true);Mesh->SetAllUseCCD(false);
 const FVector Going=GetActorForwardVector()*FMath::Min(LastTravel,420.f);Mesh->SetAllPhysicsLinearVelocity(Going*.75+FVector(Impact)*.22);
 if(Rig){const FName Bone=Mesh->GetBoneName(Rig->Bone[FMath::Min<int32>(ImpactPart,Slots-1)]);const FName Body=Mesh->GetBodyInstance(Bone)?Bone:Mesh->FindClosestBone(Mesh->GetBoneLocation(Bone),nullptr,0,true);Mesh->AddImpulse(FVector(Impact)*(ImpactPart==SHead?.55:.8),Body,true);}
 Mesh->WakeAllRigidBodies();
}
void AHollow::Tick(float D){
 Super::Tick(D);auto S=GetWorld()->GetGameState<AField>();if(!S||Kind<0||!Mesh->GetSkeletalMeshAsset())return;
 if(Health<=0){
  if(Down<=0)Collapse();const float Before=Down;Down+=D;if(Kind==Bloater&&Before<.14f&&Down>=.14f)Mesh->SetVisibility(false); // nothing much is left of it
  if(Before<1.6f&&Down>=1.6f)if(auto F=AGunFX::Get(this))F->Pool(Mesh->GetBoneLocation(Mesh->GetBoneName(FRig::For(Mesh->GetSkeletalMeshAsset())->Bone[SSpine2])));
  return;
 }
 if(S->Phase>=3)return;
 if(RideStep(D,S)){if(IsActorBeingDestroyed()||Health<=0)return;}
 else if(HasAuthority()){if(!FBossKit::Free(this,D,S)){if(IsActorBeingDestroyed())return;Think(D,S);if(!Special()||!SpecialStep(D,S))Act(D,S);}if(Health<=0||IsActorBeingDestroyed())return;if(!Night::BossOwn(this))Watch(D,S);if(IsActorBeingDestroyed())return;}
 if(!Night::Hosting())Speak(D);
 Animate(D);if(Special())SpecialLook(D);else if(Elite)FBossKit::EliteTick(this,D,S);Scaled(D);
}
