#include "Cinema.h"
#include "Engine/OverlapResult.h"
#include "Ward.h"
#include "Campaign.h"
#include "Engine/NetConnection.h"
#include "Infected.h"
#include "Mocap.h"
#include "Grip.h"
#include "JointRules.inl"
#include "GunFX.h"
#include "Face.h"
#include "Score.h"
#include "UI/LitPrefs.h"
#include "UI/LitTheme.h"
#include "Animation/AnimInstanceProxy.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "CanvasItem.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Net/UnrealNetwork.h"
#include "Serialization/MemoryReader.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectIterator.h"
#include "UnrealClient.h"
using namespace Night;
static FString ScriptName(int32 Which); // further down; the lines for the tests use it
#include "CinemaHold.inl"
#include "CinemaPose.inl"
#include "CinemaStage.inl"
#include "CinemaLens.inl"
#include "SceneLight.inl"
using namespace Cine;
static const FName CastTag(TEXT("CutsceneCast"));
// ---------------------------------------------------------------- getting ready
static USoundBase* Heard(const FString& Name){
 static TMap<FString,TWeakObjectPtr<USoundBase>> Known;static TSet<FString> Missing;if(const auto K=Known.Find(Name))if(K->IsValid())return K->Get();if(Missing.Contains(Name))return nullptr;USoundBase* S=nullptr;const bool Whole=Name.StartsWith(TEXT("/")); // a full path is taken as it is: a doubled slash is fatal
#ifdef SCORE_READY
 if(!Whole)S=FilmScore::Sfx(*Name);
#endif
 if(Whole)S=LoadObject<USoundBase>(nullptr,*(Name.Contains(TEXT("."))?Name:Name+TEXT(".")+FPaths::GetCleanFilename(Name)),nullptr,LOAD_NoWarn);
 if(!Whole)for(const TCHAR* In:{TEXT("Story/Sfx"),TEXT("Guns/Audio"),TEXT("CombatAudio"),TEXT("Maps/Audio"),TEXT("Blackwood/Audio"),TEXT("Transit/Audio")})if(!S)S=LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/%s/%s.%s"),In,*Name,*Name),nullptr,LOAD_NoWarn);
 if(!S)UE_LOG(LogTemp,Display,TEXT("FAULT sound %s is not there"),*Name);if(S)Known.Add(Name,S);else Missing.Add(Name);return S;
}
static UAudioComponent* Sounding(FPlay& S,USoundBase* W,const FVector& P,USceneComponent* On,FName Bone,float Volume,float Pitch,float Near=260,float Far=3600){
 if(!W)return nullptr;static TStrongObjectPtr<USoundAttenuation> Room[2];auto& A=Room[Near>500];if(!A.IsValid()){A.Reset(NewObject<USoundAttenuation>(GetTransientPackage()));auto& T=A->Attenuation;T.bAttenuate=true;T.bSpatialize=true;T.AttenuationShapeExtents=FVector(Near,0,0);T.FalloffDistance=Far;T.DistanceAlgorithm=EAttenuationDistanceModel::NaturalSound;T.dBAttenuationAtMax=-34;T.NonSpatializedRadiusStart=Near*.8f;T.NonSpatializedRadiusEnd=Near*.3f;}
 UAudioComponent* C=On?UGameplayStatics::SpawnSoundAttached(W,On,Bone,FVector::ZeroVector,EAttachLocation::KeepRelativeOffset,false,Volume,Pitch,0,A.Get()):UGameplayStatics::SpawnSoundAtLocation(S.World,W,P,FRotator::ZeroRotator,Volume,Pitch,0,A.Get());
 if(C){S.C->Sounds.RemoveAll([](const auto& Q){return !IsValid(Q)||!(Q->IsPlaying()||Q->IsActive());});S.C->Sounds.Add(C);}return C;
}
// The script has no s02 and calls the floor scenes "part", so its numbers are not the places in EScene. Tests and logs use those of the script.
static FString ScriptName(int32 Which){return Which==SPart?FString(TEXT("part")):FString::Printf(TEXT("s%02d"),Which<=1||Which>SPart?Which:Which+1);}
static int32 FromScript(FString Name){Name=Name.ToLower();if(Name==TEXT("part"))return SPart;Name.RemoveFromStart(TEXT("s"));const FString Full=FString::Printf(TEXT("s%02d"),FCString::Atoi(*Name));for(int32 i=1;i<SceneCount;i++)if(ScriptName(i)==Full)return i;return SNone;}
static bool Dress(USkeletalMeshComponent* M,uint8 Who,float& Size,bool& Real){
 Size=1;
#ifdef FACE_READY
 if(MakeCast(M,Who)){Size=CastScale(Who);Real=HasOwnBody(Who);return true;}
#endif
 Size=CastScale(Who);Real=false;return MakeStandIn(M,Who); // people in everyday clothes, never the soldiers
}
// Full textures from the first picture on: nothing else in the game asks for them before somebody is seen, and then a coat is grey for half a second.
static void Sharpen(USceneComponent* C,float Seconds){if(auto M=Cast<UMeshComponent>(C))M->PrestreamTextures(Seconds,true);}
static void Embody_(FPlay& S,FBody& B){
 const uint8 Id=B.A->Id;auto M=B.Mesh;float Size=1;bool Ok=false;
 if(Id==TheBoss){
  auto Z=S.World->SpawnActorDeferred<AHollow>(AHollow::StaticClass(),FTransform(B.A->P0+FVector(0,0,95)),S.C,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);if(!Z)return;
  Z->SetReplicates(false);Z->Kind=Titan;Z->Variation=S.Field->District;Z->Health=0;Z->Full=1;Z->Tags.Add(CastTag);Z->FinishSpawning(FTransform(B.A->P0+FVector(0,0,95)));Z->SetActorTickEnabled(false);Z->SetActorEnableCollision(false);B.Boss=Z;B.Boss_=Z;B.Mesh=M=Z->Mesh;Ok=M->GetSkeletalMeshAsset()!=nullptr;Size=float(M->GetComponentScale().X);
 }else{
  M=B.Mesh=NewObject<USkeletalMeshComponent>(S.C);M->SetupAttachment(S.C->GetRootComponent());M->SetUsingAbsoluteLocation(true);M->SetUsingAbsoluteRotation(true);M->RegisterComponent();
  if(Id<WhoCount)Ok=Dress(M,Id,Size,B.Real);
  else{static const FLinearColor Cloth[]={FLinearColor(.75f,.72f,.70f),FLinearColor(.45f,.48f,.55f),FLinearColor(.62f,.52f,.42f),FLinearColor(.40f,.42f,.38f)};Ok=MakePerson(M,B.A->Body,Cloth[Id%4]);if(Ok&&!B.A->Alive)for(int32 i=0;i<M->GetNumMaterials();i++)if(auto Q=Cast<UMaterialInstanceDynamic>(M->GetMaterial(i))){Q->SetScalarParameterValue(TEXT("Gore"),.7f+.4f*FMath::Frac(Id*.37f));Q->SetScalarParameterValue(TEXT("Seed"),Id*1.7f);Q->SetVectorParameterValue(TEXT("Flesh"),FLinearColor(.74f,.80f,.72f));}}
 }
 if(!Ok){S.Sheet.Fault(FString::Printf(TEXT("no body for %d"),Id));return;}
 M->SetAnimInstanceClass(UActAnim::StaticClass());B.Anim=Cast<UActAnim>(M->GetAnimInstance());B.Rig=FRig::For(M->GetSkeletalMeshAsset());if(!B.Anim){B.Rig=nullptr;return;}
 M->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;M->bEnableUpdateRateOptimizations=false;M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetGenerateOverlapEvents(false);M->SetBoundsScale(1.8f);M->bReceivesDecals=false;M->SetLightingChannels(true,false,true);M->SetCastShadow(true);M->AddTickPrerequisiteActor(S.C);B.Size=Size;
}
static FVector FeetOf_(const ARunner* R){return R->GetActorLocation()-FVector(0,0,R->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());}
static void Settle(FPlay& S,AActor* A,uint8 Who){ // where somebody stands once the scene is over
 const auto B=S.Body(Who);if(!B||S.Placed.Contains(Who))return;S.Placed.Add(Who);FVector P;float Yaw;bool High;
 if(const auto L=S.Sheet.Leaves.Find(Who)){P=FPlay::Fixed(*L);Yaw=FPlay::FixedYaw(*L);High=L->Id==1;}else{const auto E=S.Last(*B->A);P=E.P;Yaw=E.Yaw;High=E.High;}
 double Z;if(!High&&S.Floor(P,Z))P.Z=Z;float Half=92;if(auto C=Cast<ACharacter>(A)){Half=C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2;const auto Legs=C->GetCharacterMovement();Legs->StopMovementImmediately();if(Legs->MovementMode==MOVE_Flying)Legs->SetMovementMode(MOVE_Walking);} // whoever was on a ladder is not any more
 const FRotator Look_(0,Yaw,0);A->SetActorLocationAndRotation(P+FVector(0,0,Half),Look_,false,nullptr,ETeleportType::TeleportPhysics);
 if(auto R=Cast<ARunner>(A))if(auto Q=R->GetController()){Q->SetControlRotation(Look_);if(auto PC=Cast<APlayerController>(Q);PC&&!PC->IsLocalController())PC->ClientSetRotation(Look_);}
}
static void SettleAll(FPlay& S){
 for(auto& Q:S.Crew)if(auto R=Q.Key.Get();R&&(S.C->HasAuthority()||R->Ours()))Settle(S,R,Q.Value);
 if(S.C->HasAuthority())for(auto& A:S.Hidden)if(A.IsValid()&&!A->IsA<ARunner>())for(uint8 w=1;w<WhoCount;w++)if(A->ActorHasTag(NameOf(w)))Settle(S,A.Get(),w);
}
static float SceneTime(const Cine::FScene& S,float Real){
 float R=0,T=0;for(const auto& Q:S.Slows){const float Gap=FMath::Max(0.f,Q.T-T);if(R+Gap>=Real)return T+Real-R;R+=Gap;T+=Gap;if(R+Q.Len>=Real)return T+(Real-R)*Q.V;R+=Q.Len;T+=Q.Len*Q.V;}return T+Real-R;
}
// The scene as text, for whoever writes it.
static void Told(const FPlay& S){
 const auto& Q=S.Sheet;const auto N=[](uint8 Id){return Id<WhoCount?FString(NameOf(Id)):Id==TheBoss?FString(TEXT("the boss")):FString::Printf(TEXT("extra %d"),Id-Extras);};struct FRow{float T;FString Text;};TArray<FRow> Rows;
 for(const auto& C:Q.Cuts){static const TCHAR* const K[]={TEXT("cut to"),TEXT("move to"),TEXT("eyes"),TEXT("out of the eyes to"),TEXT("into the eyes")};static const TCHAR* const Of_[]={TEXT("shot of"),TEXT("over the shoulder onto"),TEXT("two with"),TEXT("free")};const bool Shot=C.Kind!=Cine::FScene::InEyes&&C.Kind!=Cine::FScene::BackIn;Rows.Add({C.T,FString::Printf(TEXT("camera %s %s %.1fs"),K[C.Kind],Shot?*FString::Printf(TEXT("%s %s, %.0f cm, %.0f mm"),Of_[C.To.Kind],C.To.Kind==FShot::Free?TEXT(""):*N(C.To.Who),C.To.Tall,C.To.Mm):TEXT(""),C.Len)});}
 for(const auto& V:Q.Voices)Rows.Add({V.T,FString::Printf(TEXT("voice  %s %s %.1fs: %s"),*V.Id.ToString(),*N(V.Who),V.Len,*V.Text)});for(const auto& C:Q.Cues)if(C.Kind==Cine::FScene::CueEvent)Rows.Add({C.T,FString::Printf(TEXT("event  %s"),*C.Name)});
 Rows.StableSort([](const FRow& A,const FRow& B){return A.T<B.T;});UE_LOG(LogTemp,Display,TEXT("SHEET scene %s, %.1f seconds, %d cuts, %d voices, %d people"),*ScriptName(Q.Scene),Q.End,Q.Cuts.Num(),Q.Voices.Num(),Q.People.Num());for(const auto& R:Rows)UE_LOG(LogTemp,Display,TEXT("SHEET %6.2f %s"),R.T,*R.Text);
}
// Mistakes that can be read off the page.
static void Proof(FPlay& S){
 auto& Q=S.Sheet;for(int32 i=0;i<Q.Voices.Num();i++)for(int32 j=i+1;j<Q.Voices.Num();j++){const auto &A=Q.Voices[i],&B=Q.Voices[j];const float Both=FMath::Min(A.T+A.Len,B.T+B.Len)-FMath::Max(A.T,B.T);if(Both>(A.Who==B.Who?.02f:.7f))Q.Fault(FString::Printf(TEXT("%s and %s are spoken over each other for %.1f s"),*A.Id.ToString(),*B.Id.ToString(),Both));}
 if(Q.Cuts.IsEmpty())Q.Fault(TEXT("no camera"));else if(Q.Cuts[0].T>.02f)Q.Fault(TEXT("no camera at the start"));if(Q.Cuts.Num()&&!Q.Next&&Q.Cuts.Last().Kind!=Cine::FScene::BackIn&&Val(Q.Fades,Q.End,0,&Cine::FScene::FKey::V)<.9f)Q.Fault(TEXT("ends neither in the eyes nor in black"));
 for(const auto& V:Q.Voices)if(V.T+V.Len>Q.End+.05f)Q.Fault(FString::Printf(TEXT("%s is cut off by the end"),*V.Id.ToString()));for(const auto& L:Q.Slows)for(const auto& V:Q.Voices)if(L.T<V.T+V.Len&&L.T+L.Len*L.V>V.T)Q.Fault(FString::Printf(TEXT("slow motion under %s"),*V.Id.ToString()));
}
// A hand that is about to take something, or to put it down, moves like one, also where a scene says no more than Reach and Take: it opens on the way,
// comes from above to what lies and from below to what hangs, and lifts the thing away before it turns with it.
static void Handy(Cine::FScene& Q){
 using namespace Cine;for(auto& A:Q.People)for(int32 s=0;s<2;s++){auto& Goals=A->Goals[s];TArray<FActing::FCurl> More;float Took=-9;
  for(int32 i=0;i<Goals.Num();i++){auto& G=Goals[i];if(G.Way)continue;if(G.Own&&G.On){if(G.T-Took<.7f)G.Way=2;continue;}
   const float From=G.T+FMath::Min(.1f,G.Len*.5f),To=G.T+G.Len+.35f;
   for(const auto& P:Q.Props)for(int32 k=0;k<P->Keys.Num();k++){const auto& K=P->Keys[k];const auto Ours=[&](const FProp::FKey& W){return W.By==A->Id&&(W.Hand==Right)==(s==1);};
    if(Ours(K)){if(G.On&&K.T>=From&&K.T<=To){G.Way=1;Took=K.T;if(G.Len>.3f)More.Add({G.T+G.Len*.38f,EGrip::Open});}}
    else if(k>0&&Ours(P->Keys[k-1])){if(G.On&&K.T>=From&&K.T<=To)G.Way=3;else if(!G.On&&G.T>=K.T-.02f&&G.T-K.T<1)More.Add({G.T,EGrip::Open});}}}
  if(More.Num()){A->Curls[s].Append(More);InOrder(A->Curls[s]);}}
}
static void Happen(FPlay& S,const Cine::FScene::FCue& Q,bool Late);
void ACinema::Start(){
 const auto F=GetWorld()->GetGameState<AField>();if(Now){Stop(false);if(Now)Stop(false);}Begun=Turn;Hold=-1;Opened=FPlatformTime::Seconds();Now=MakeShared<FPlay>();if(NextOne==Scene){Next.Reset();Warmed=Scene;}auto& S=*Now;S.C=this;S.T0=Opened;S.Field=F;S.World=GetWorld();S.Town=int8(F->District);S.Visual=!Hosting();S.Calm=Lit::Calm();auto& Q=S.Sheet;Q.Field=F;Q.World=S.World;Q.Scene=Scene;Q.Leader=Leader;
 for(const auto& Seat:Seats)if(Seat.Runner){S.Crew.Add({Seat.Runner.Get(),Seat.Who});if(Seat.Runner->Ours()){S.Mine=Seat.Runner.Get();S.Me=Seat.Who;S.Preset=Seat.Runner->GraphicsPreset;}}
 HeldFrom=FPlatformTime::Seconds();Behind=0;Said=false;const auto& Entry=SceneAt(Scene);ARunner* First=nullptr;for(const auto& Seat:Seats)if(Seat.Runner&&(!First||Seat.Who==Leader))First=Seat.Runner;
 if(const auto M=F->Marks.Find(Entry.Mark)){Q.Base.P=M->P;Q.Base.Yaw=M->Yaw;if(auto On=M->On.Get()){Q.Base.On=On;Q.Base.Was=On->GetComponentTransform();Q.Base.P=Q.Base.Was.TransformPosition(M->P);Q.Base.Yaw=FRotator::NormalizeAxis(Q.Base.Was.Rotator().Yaw+M->Yaw);}}
 else{Q.Fault(FString::Printf(TEXT("no mark %s, played where the leader stands"),Entry.Mark));if(First){Q.Base.P=FeetOf_(First);Q.Base.Yaw=float(First->GetControlRotation().Yaw);}}
 if(const auto Tale=ACampaign::Of(this)){if(HasAuthority())Detail=Tale->Piece;else if(Detail)Tale->Piece=Detail;} // a guest can hear of the scene before they hear which piece was found
 Entry.Write(Q);
 for(auto& P:Q.People){InOrder(P->Acts);InOrder(P->Arms);InOrder(P->Steps);InOrder(P->Gazes);InOrder(P->Leans);InOrder(P->Sinks);InOrder(P->Guns);InOrder(P->Feels);InOrder(P->Breaths);InOrder(P->Wets);InOrder(P->Shows);for(int32 s=0;s<2;s++){InOrder(P->Goals[s]);InOrder(P->Curls[s]);}}
 for(auto& P:Q.Props){InOrder(P->Keys);P->Seen.StableSort([](const TPair<float,bool>& A,const TPair<float,bool>& B){return A.Key<B.Key;});}
 Handy(Q);
 InOrder(Q.Cuts);InOrder(Q.Voices);InOrder(Q.Pulls);InOrder(Q.Unsteady);InOrder(Q.BarKeys);InOrder(Q.Grades);InOrder(Q.Whites);InOrder(Q.Fades);InOrder(Q.Slows);InOrder(Q.Colds);InOrder(Q.Rains);InOrder(Q.Lits);InOrder(Q.Lamps);InOrder(Q.Torches);InOrder(Q.Dims);InOrder(Q.Cues);InOrder(Q.Axes);
 Ahead=0;if(HasAuthority())FParse::Value(FCommandLine::Get(),TEXT("SceneFrom="),Ahead); // tests: begin at this second of the scene
 S.Real=FMath::Max(0.f,float(F->GetServerWorldTimeSeconds()-Since)+Ahead);if(S.Real<.5f)S.Real=0;S.T=SceneTime(Q,S.Real);S.Was=S.Real>0?S.T-.05f:-1;S.Jumped=true;Proof(S);
 for(auto& P:Q.People){auto& B=*S.Bodies.Add_GetRef(MakeUnique<FBody>());B.A=P.Get();B.Seed=FMath::Frac(P->Id*.618f+Scene*.13f);}
 // From where they stand in play to their first place, during the time in their own eyes.
 if(Q.Cuts.Num()&&Q.Cuts[0].Kind==Cine::FScene::InEyes&&S.Real<=0)for(auto& C:S.Crew)if(auto B=S.Body(C.Value))if(auto R=C.Key.Get()){
  FSpot From;From.P=FeetOf_(R);From.Yaw=float(R->GetControlRotation().Yaw);auto& A=*B->A;const FVector To=FPlay::Fixed(A.Begin);const double Far=FVector::Dist2D(From.P,To);double Free;
  if(Far<650&&FMath::Abs(From.P.Z-To.Z)<70&&!Blocked(S,From.P+FVector(0,0,80),To+FVector(0,0,80),14,Free)){FActing::FStep Step;Step.T=0;Step.Len=Q.Cuts[0].Len*1.05f;Step.Pace=float(Far/Step.Len);if(Step.Pace<1)Step.Pace=1;Step.From=From;Step.To=A.Begin;A.Steps.Insert(Step,0);A.Begin=From;}
  else if(R->Ours()){Cine::FScene::FKey K;K.T=0;K.Len=0;K.V=1;Q.Fades.Insert(K,0);K.T=.12f;K.Len=.45f;K.V=0;Q.Fades.Insert(K,1);S.Apart=true;}}
 for(auto& B:S.Bodies){if(S.Visual)Embody_(S,*B);S.Plan(*B);}
 for(auto& C:S.Crew)if(auto R=C.Key.Get()){R->GetCharacterMovement()->StopMovementImmediately();R->Immunity=FMath::Max(R->Immunity,3.f);if(S.Visual)S.Hidden.Add(R);}
 for(TActorIterator<AActor> A(S.World);A;++A)if(!A->IsA<ARunner>()&&A->Tags.Num())for(uint8 w=1;w<WhoCount;w++)if(A->ActorHasTag(NameOf(w))&&S.Body(w))S.Hidden.AddUnique(*A);
 Told(S);for(const auto& T:Q.Faults)UE_LOG(LogTemp,Display,TEXT("FAULT scene %s: %s"),*ScriptName(Scene),*T);
 if(!S.Visual)return;
 for(auto& A:S.Hidden)if(A.IsValid())A->SetActorHiddenInGame(true);
 for(auto& P:Q.Props){
  auto& H=*S.Things.Add_GetRef(MakeUnique<FThing>());H.P=P.Get();H.Hold=P->Phone?&Receiver():ShapeOf(P->Mesh);
  if(!P->Tag.IsNone())for(TObjectIterator<USceneComponent> C;C;++C)if(C->GetWorld()==S.World&&C->IsRegistered()&&C->ComponentHasTag(P->Tag)){H.C=*C;H.Is=*C;H.Own=false;H.Home=C->GetComponentTransform();const auto Box=C->CalcBounds(FTransform::Identity);H.Middle=Box.Origin;break;}
  if(!H.C){if(!P->Tag.IsNone())Q.Fault(FString::Printf(TEXT("the map has no %s, %s stands in"),*P->Tag.ToString(),*P->Mesh));
   const FString Path=P->Mesh.StartsWith(TEXT("/"))?P->Mesh:TEXT("/Game/Night/Props/")+P->Mesh;auto Mesh=LoadObject<UStaticMesh>(nullptr,*(Path+TEXT(".")+FPaths::GetCleanFilename(Path)),nullptr,LOAD_NoWarn);if(!Mesh){Q.Fault(FString::Printf(TEXT("no model %s"),*P->Mesh));UE_LOG(LogTemp,Display,TEXT("FAULT scene %s: no model %s"),*ScriptName(Scene),*P->Mesh);}
   auto C=NewObject<UStaticMeshComponent>(this);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetLightingChannels(true,false,true);C->SetupAttachment(GetRootComponent());C->RegisterComponent();C->SetWorldScale3D(FVector(P->Scale));H.C=C;H.Is=C;if(Mesh)H.Middle=Mesh->GetBounds().Origin;
   C->SetWorldTransform(FTransform(FRotator(0,P->At.Kind==FSpot::World?FPlay::FixedYaw(P->At):0,0).Quaternion()*P->Turn.Quaternion(),S.At(P->At),FVector(P->Scale)));H.Home=C->GetComponentTransform();}
 }
 for(const auto& L:Q.Lamps){bool Known=false;for(const auto& K:S.Lamps)Known|=K.Value.At.Kind==L.At.Kind&&K.Value.At.Id==L.At.Id&&K.Value.At.P.Equals(L.At.P,4);if(!Known){auto P=Lamp_<UPointLightComponent>(S,L.Radius,8);P->SetVolumetricScatteringIntensity(.6f);if(S.Preset>=2&&S.Lamps.Num()<2)P->SetCastShadows(true);S.Lamps.Add({P,L});}}
 for(int32 i=0;i<Q.Torches.Num();i++){auto L=Spot(S,2600,21,3);L->SetInnerConeAngle(7);L->SetVolumetricScatteringIntensity(1.4f);L->SetCastShadows(S.Preset>=1&&i==0);S.Torches.Add({L,i});}
 for(int32 i=0;i<Q.Beams.Num();i++){auto M=NewObject<UStaticMeshComponent>(this);M->SetMobility(EComponentMobility::Movable);M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));if(auto G=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/M_Glow.M_Glow"))){auto D=UMaterialInstanceDynamic::Create(G,this);D->SetVectorParameterValue(TEXT("Color"),FLinearColor(.06f,.0004f,.0002f));M->SetMaterial(0,D);}M->SetCastShadow(false);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetVisibility(false);M->RegisterComponent();S.Beams.Add(M);}
 for(const auto& V:Q.Voices)if(auto W=LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/Story/Voice/%s.%s"),*V.Id.ToString(),*V.Id.ToString()),nullptr,LOAD_NoWarn))Kept.Add(W);
 for(const auto& C:Q.Cues)if(C.Kind==Cine::FScene::CueSound||C.Kind==Cine::FScene::CueLoop)if(auto W=Heard(C.Name))Kept.Add(W);
 for(auto& B:S.Bodies)if(B->Mesh){Sharpen(B->Mesh,600);TArray<USceneComponent*> Kids;B->Mesh->GetChildrenComponents(true,Kids);for(auto C:Kids)Sharpen(C,600);}for(auto& H:S.Things){Sharpen(H->C,600);if(H->C&&H->Hold){const FVector E=H->C->CalcBounds(FTransform(FQuat::Identity,FVector::ZeroVector,H->C->GetComponentScale())).BoxExtent;H->Tall=E.Z;H->Wide=FMath::Min(E.X,E.Y);}}
 if(const auto R=S.Mine.Get())Watch(R);
 // Whoever starts in the middle still gets what has changed in the world by then, and the sounds that go on.
 if(S.Real>0)for(const auto& C:Q.Cues)if(C.T<=S.Was&&(C.Kind==Cine::FScene::CueEvent||((C.Kind==Cine::FScene::CueLoop||C.Kind==Cine::FScene::CueWire)&&C.T+C.W>S.T)))Happen(S,C,true);
}
// This player's eyes become the camera of the scene.
void ACinema::Watch(ARunner* R){
 auto& S=*Now;auto& Q=S.Sheet;
 S.View=EyesOfRunner(R);S.View.P=R->Eye->GetComponentLocation();S.View.Q=R->Eye->GetComponentQuat();S.View.Fov=R->Eye->FieldOfView;S.CutFrom=S.View;S.Aim=S.View.Q; // just as play left it: sights up, in a slide, in a shake
 R->Menu=0;R->Zoom=0;R->Back=R->Rise=R->Roll=R->Twist=ARunner::FSway();Paged=false;if(R->GetNetMode()==NM_ListenServer)R->Use(215,FRotator::ZeroRotator); // a guest says so once they can draw it (Tick)
 if(auto M=R->LensMaterial.Get()){static const TCHAR* const N[]={TEXT("Lens"),TEXT("Fringe"),TEXT("Shade"),TEXT("Sharp"),TEXT("Noise")};for(int32 i=0;i<5;i++)M->GetScalarParameterValue(FHashedMaterialParameterInfo(N[i]),S.LensWas[i]);}
 if(!LensKept){LensKept=true;for(int32 i=0;i<5;i++)LensWas[i]=S.LensWas[i];}else for(int32 i=0;i<5;i++)S.LensWas[i]=LensWas[i];
 Picture(S,Film,0);if(auto PC=Cast<APlayerController>(R->GetController())){PC->SetViewTarget(this);if(S.Real>0||Q.Cuts.IsEmpty()||Q.Cuts[0].Kind!=Cine::FScene::InEyes)if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();}
}
// Whoever joins while a scene plays is taken along: the server gives them a role and a place at the end, their own machine the picture.
void ACinema::Latecomers(){
 auto& S=*Now;if(HasAuthority())for(TActorIterator<ARunner> R(GetWorld());R;++R){bool Known=false;for(const auto& Seat:Seats)Known|=Seat.Runner==*R;if(Known||!R->GetController())continue;
  TSet<uint8> Taken;for(const auto& Seat:Seats)if(Seat.Runner)Taken.Add(Seat.Who);FSeat Seat;Seat.Runner=*R;Seat.Who=Taken.Contains(Fields)?Tompkins:Fields;Seats.Add(Seat);S.Crew.Add({*R,Seat.Who});R->GetCharacterMovement()->StopMovementImmediately();if(!R->Bot)Asked++;ForceNetUpdate();}
 if(S.Visual&&!S.Mine.IsValid())for(const auto& Seat:Seats)if(auto R=Seat.Runner.Get();R&&R->Ours()&&R->GetController()){S.Mine=R;S.Me=Seat.Who;S.Preset=R->GraphicsPreset;S.Hidden.AddUnique(R);R->SetActorHiddenInGame(true);S.Jumped=true;Watch(R);break;}
 // The engine gives a newcomer their body a moment after that, and turns the picture back to it: they would look at the street and read our subtitles. The scene keeps the picture as long as it plays.
 if(const auto R=S.Visual?S.Mine.Get():nullptr)if(auto PC=Cast<APlayerController>(R->GetController());PC&&PC->IsLocalController()&&PC->GetViewTarget()!=this){UE_LOG(LogTemp,Display,TEXT("SCENE %s: the picture was with %s and comes back to the scene"),*ScriptName(Scene),*GetNameSafe(PC->GetViewTarget()));PC->SetViewTarget(this);if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();}
}
// Something that happens at one moment. Late: it is over by now, only what changes the world still counts.
// What comes out of a receiver. At the ear it is close to us as well, off it only the thin top of it is left.
static void OnWires(FPlay& S,float D){
 if(S.Wires.IsEmpty())return;bool Talks=false;for(const auto& V:S.Sheet.Voices)Talks|=S.T>V.T-.08f&&S.T<V.T+V.Len;
 for(int32 i=S.Wires.Num()-1;i>=0;i--){auto& L=S.Wires[i];const auto A=L.A.Get();if(!A){S.Wires.RemoveAt(i);continue;}if(S.T>=L.Until){A->bAutoDestroy=true;A->FadeOut(.02f,0);S.Wires.RemoveAt(i);continue;}
  float Ear=0;for(const auto& B:S.Bodies)for(int32 s=0;s<2;s++){const auto& G=B->A->Goals[s];if(const int32 g=LastAt(G,S.T);g>=0&&G[g].On&&G[g].Own&&G[g].Where==ECarry::Ear)Ear=1;}
  const float K=S.Jumped?1:1-FMath::Exp(-7*D);L.Ear+=(Ear-L.Ear)*K;L.Under+=((Talks?.45f:1.f)-L.Under)*(S.Jumped?1:1-FMath::Exp(-14*D));A->SetWorldLocation(S.At(L.At));A->SetVolumeMultiplier(L.V*FMath::Lerp(.4f,1.f,L.Ear)*L.Under);A->SetHighPassFilterFrequency(FMath::Lerp(1100.f,220.f,L.Ear));}
}
static void Quiet(FPlay& S){for(auto& L:S.Wires)if(const auto A=L.A.Get()){A->bAutoDestroy=true;A->FadeOut(.02f,0);}S.Wires.Empty();}
static void Happen(FPlay& S,const Cine::FScene::FCue& Q,bool Late){
 if(Q.Kind==Cine::FScene::CueEvent){UE_LOG(LogTemp,Display,TEXT("SCENE event %s"),*Q.Name);ACinema::OnEvent().Broadcast(S.Field,FName(*Q.Name));return;}
 if(!S.Visual||Late&&Q.Kind!=Cine::FScene::CueLoop&&Q.Kind!=Cine::FScene::CueWire)return;const FVector P=S.At(Q.At);auto F=AGunFX::Get(S.World);
 if(Q.Kind==Cine::FScene::CueSound)Sounding(S,Heard(Q.Name),P,nullptr,NAME_None,Q.V,Q.W);
 else if(Q.Kind==Cine::FScene::CueLoop){if(auto A=Sounding(S,Heard(Q.Name),P,nullptr,NAME_None,Q.V,1,900,5000)){A->bAutoDestroy=false;A->FadeIn(FMath::Min(1.f,Q.W*.08f),1);S.Loops.Add({A,int32((Q.T+Q.W)*10)});}}
 else if(Q.Kind==Cine::FScene::CueWire){
  const auto W=Heard(Q.Name);if(!W)return;const float In=S.T-Q.T;if(!W->IsLooping()&&In>=W->GetDuration())return; // who comes late hears it from where it is by now
  if(auto A=Sounding(S,W,P,nullptr,NAME_None,Q.V,1)){A->bAutoDestroy=false;A->SetHighPassFilterEnabled(true);if(In>.1f)A->Play(W->IsLooping()?0:In);S.Wires.Add({A,Q.At,Q.T+Q.W,Q.V});}}
 else if(Q.Kind==Cine::FScene::CueSpray&&F){const FVector To=S.At(Q.To),W=(To-P).GetSafeNormal(1e-3,FVector::UpVector);const float M=Q.V;const FString& K=Q.Name;
  if(K==TEXT("blood"))F->Blood(P,W,ESurface::Flesh,M);else if(K==TEXT("glass"))F->Strike(P,W,-W,ESurface::Glass);else if(K==TEXT("spark")){F->Strike(P,W,-W,ESurface::Steel,true);if(M>1)F->Jolt(P,To);}else if(K==TEXT("steam"))F->Steam(P,W,M);else if(K==TEXT("smoke"))F->Wisp(P,M);else if(K==TEXT("dust"))F->Scuff(P,W,M);else if(K==TEXT("muzzle"))F->Fire(5,P,W,false,false);
  // Snow and ash give no light: snow is a pale cloud that sinks, ash a few grey puffs.
  else if(K==TEXT("snow"))for(int32 i=0;i<FMath::CeilToInt(9*M);i++)F->Steam(P+FMath::VRand()*FMath::FRand()*14*M,(FMath::VRand()*.8f-FVector(0,0,1.2f)).GetSafeNormal(),0);else if(K==TEXT("ash"))for(int32 i=0;i<FMath::CeilToInt(3*M);i++)F->Scuff(P+FMath::VRand()*6,W*30,.55f);else F->Embers(P,M);}
}
// ---------------------------------------------------------------- what the tests look at
#include "CinemaFrame.inl"
// A forearm or hand that goes through a chest or a head. Through the own one: the hand stays where it was while the body turns away from it, or it reaches for something on the far side. Through somebody
// else's: they stand too close. Whoever has a hand on the other one on purpose is named too, but marked, because arms round somebody always touch. Each line says whether the camera sees the place.
static void Through(const FBody& B,FPlay& S,TFunctionRef<void(const FString&)> Say,TFunctionRef<FString(uint8)> Name){
 if(B.Fresh)return;static TMap<int32,float> Since_;const auto& V=S.View;const double Wide=FMath::Tan(FMath::DegreesToRadians(V.Fov*.5));const float Cut=S.Sheet.Cuts.IsValidIndex(S.CutNow)?S.Sheet.Cuts[S.CutNow].T:0.f;
 for(const auto& Other:S.Bodies){const auto& O=*Other;const bool Own=&O==&B;if(!O.Rig||!O.Shown||O.Fresh||(B.A->Id>=WhoCount&&O.A->Id>=WhoCount))continue;
  const FVector Low=O.Bone(SSpine).GetLocation(),High=O.Bone(SNeck).GetLocation(),Up=(High-Low).GetSafeNormal(),Skull=O.Bone(SHead).TransformPosition(FVector(2,0,8));if(FVector::Dist(Low,B.Bone(SSpine).GetLocation())>130)continue;
  FVector Across=O.Bone(SArmR).GetLocation()-O.Bone(SArmL).GetLocation();Across=(Across-Up*(Across|Up)).GetSafeNormal();const FVector Front=Across^Up;const double Tall=FVector::Dist(Low,High)-6;
  for(int32 s=0;s<2;s++){const FVector E=B.Bone(s?SForearmR:SForearmL).GetLocation(),H=B.Bone(s?SHandR:SHandL).GetLocation();double Deep[2]={9,9};FVector Where[2]={H,H};
   for(double k=.1;k<1.05;k+=.1){const FVector At_=FMath::Lerp(E,H,k),P=At_-Low;const double U=P|Up,D=U>0&&U<Tall?FMath::Square((P|Across)/13)+FMath::Square(((P|Front)-3)/9):9,K=FVector::DistSquared(At_,Skull)/FMath::Square(Own?6.5:8.);if(D<Deep[0]){Deep[0]=D;Where[0]=At_;}if(K<Deep[1]){Deep[1]=K;Where[1]=At_;}}
   for(int32 i=0;i<2;i++){float& At=Since_.FindOrAdd(((B.A->Id*256+O.A->Id)*2+s)*2+i,-1);const bool In=Deep[i]<(i?1.:Own?.6:.5);if(!In||At<0||S.T<At-1){At=In?S.T:-1;continue;}if(S.T-At<.25f)continue;
    const auto& Goals=B.A->Goals[s];const int32 g=LastAt(Goals,S.T);const bool Meant=!Own&&g>=0&&Goals[g].On&&Goals[g].What.Kind==FSpot::Person&&Goals[g].What.Id==O.A->Id;const FVector L=V.Q.UnrotateVector(Where[i]-V.P);const bool Seen=L.X>4&&FMath::Abs(L.Y)<L.X*Wide&&FMath::Abs(L.Z)<L.X*Wide/2.39;
    Say(FString::Printf(TEXT("%s: the %s arm of %s goes through %s %s, in the shot at %.1f, %s"),Meant?TEXT("TOUCH"):TEXT("ARM"),s?TEXT("right"):TEXT("left"),*Name(B.A->Id),Own?TEXT("their own"):*(TEXT("the one of ")+Name(O.A->Id)+TEXT(":")),i?TEXT("head"):TEXT("chest"),Cut,Seen?TEXT("in the picture"):TEXT("outside the picture")));}}}
}
// What people touch: the seat under those who sit, the floor under those who stand, kneel and lie, and what a hand lies on. Measured from the bones as they are drawn, with the thickness of the body from the models, and
// for the seats with the numbers of the models themselves. Only what lasts counts: nobody is caught in the middle of a step.
static void Contacts(FPlay& S,TFunctionRef<void(const FString&)> Say,TFunctionRef<FString(uint8)> Name){
 static TMap<FString,float> Since_;const auto& V=S.View;const double Wide=FMath::Tan(FMath::DegreesToRadians(V.Fov*.5));const float Cut=S.Sheet.Cuts.IsValidIndex(S.CutNow)?S.Sheet.Cuts[S.CutNow].T:0.f;
 const auto Seen=[&](const FVector& P){const FVector L=V.Q.UnrotateVector(P-V.P);return L.X>4&&FMath::Abs(L.Y)<L.X*Wide&&FMath::Abs(L.Z)<L.X*Wide/2.39?TEXT("in the picture"):TEXT("outside the picture");};
 const auto Lasts=[&](const FString& Key,bool Is,float Time){float& At=Since_.FindOrAdd(Key,-1);if(!Is||At<0||S.T<At-1){At=Is?S.T:-1;return false;}return S.T-At>Time;};
 // The nearest surface to this height, of the map as it is seen and as it is walked on.
 const auto Under=[&](const FVector& P,double& Z){double Best=1e9;for(int32 i=0;i<2;i++){TArray<FHitResult> All;FCollisionQueryParams Q(NAME_None,i==1);FCollisionObjectQueryParams O(ECC_WorldStatic);O.AddObjectTypesToQuery(ECC_WorldDynamic);S.World->LineTraceMultiByObjectType(All,P+FVector(0,0,30),P-FVector(0,0,60),O,Q);
  for(const auto& H:All)if(!H.bStartPenetrating&&H.ImpactNormal.Z>.5&&FMath::Abs(H.ImpactPoint.Z-P.Z)<FMath::Abs(Best)){Best=H.ImpactPoint.Z-P.Z;Z=H.ImpactPoint.Z;}}return Best<1e8;};
 // -SoleLog: twice a second the height of both soles of everybody over the floor as it is walked on and as it is seen, so that a floating foot can be told from a missing shadow.
 if(static const bool Log=FParse::Param(FCommandLine::Get(),TEXT("SoleLog"));Log)for(const auto& Each:S.Bodies){const auto& B=*Each;if(!B.Rig||!B.Shown||B.Fresh)continue;const FString Half_=FString::Printf(TEXT("sole %d %d"),B.A->Id,int32(S.T*2));if(S.Seen.Contains(Half_))continue;S.Seen.Add(Half_);FString Line;
  for(int32 s=0;s<2;s++){const FVector F=B.Bone(s?SFootR:SFootL).GetLocation(),P(F.X,F.Y,F.Z-B.Rig->Ankle*B.Size);Line+=s?TEXT("; right"):TEXT("left");for(int32 i=0;i<2;i++){TArray<FHitResult> All;FCollisionQueryParams Q(NAME_None,i==1);FCollisionObjectQueryParams O(ECC_WorldStatic);O.AddObjectTypesToQuery(ECC_WorldDynamic);S.World->LineTraceMultiByObjectType(All,P+FVector(0,0,30),P-FVector(0,0,90),O,Q);
    double Best=1e9;FString On=TEXT("nothing");for(const auto& H:All)if(!H.bStartPenetrating&&H.ImpactNormal.Z>.5&&FMath::Abs(P.Z-H.ImpactPoint.Z)<FMath::Abs(Best)){Best=P.Z-H.ImpactPoint.Z;const auto M=Cast<UStaticMeshComponent>(H.GetComponent());On=M&&M->GetStaticMesh()?M->GetStaticMesh()->GetName():H.GetComponent()?H.GetComponent()->GetName():TEXT("?");}
    Line+=FString::Printf(TEXT(" %s %.1f (%s)"),i?TEXT("seen"):TEXT("walked"),Best<1e8?Best:99.,*On);}Line+=FString::Printf(TEXT(" %s"),Seen(P));}
  UE_LOG(LogTemp,Display,TEXT("SOLE %.1f %s%s: %s"),S.T,*Name(B.A->Id),B.At.Walking?TEXT(", walking"):TEXT(""),*Line);}
 for(const auto& Each:S.Bodies){auto& B=*Each;if(!B.Rig||!B.Shown||B.Fresh||B.A->Id==TheBoss)continue;const auto& R=*B.Rig;const double K=B.Size;const FString Who=Name(B.A->Id);const int32 q=FMath::Max(0,LastAt(B.Acts,S.T));if(!B.Acts.IsValidIndex(q))continue;const EDo Do=B.Acts[q].Do;const bool Settled=S.T-B.Acts[q].T>B.Acts[q].Blend+.3f;if(!Settled||B.At.Walking||B.At.Climb||Val(B.A->Sinks,S.T,0,&FActing::FKey::V)>1)continue;
  const auto Tell=[&](const TCHAR* Part,bool Is,const FVector& P,const FString& What){if(Lasts(FString::Printf(TEXT("%d %s"),B.A->Id,Part),Is,.5f))Say(FString::Printf(TEXT("CONTACT: %s, in the shot at %.1f, %s"),*What,Cut,Seen(P)));};
  // (the knees are looked at in every frame, see Knees_)
  const auto Gap=[](double G){return FString::Printf(TEXT("%.0f cm %s"),FMath::Abs(G),G>0?TEXT("above"):TEXT("below"));};
  const FVector Foot[2]={B.Bone(SFootL).GetLocation(),B.Bone(SFootR).GetLocation()};double Sole[2]={Foot[0].Z-R.Ankle*K,Foot[1].Z-R.Ankle*K};
  if(FPlay::Sits(Do)){
   const FVector Hip=(B.Bone(SThighL).GetLocation()+B.Bone(SThighR).GetLocation())*.5;Tell(TEXT("seat"),!B.Chair.Is,Hip,Who+TEXT(" sits on nothing that is known"));if(!B.Chair.Is)continue;
   const auto& C=B.Chair;const double High=Hip.Z-10*K-C.Top;Tell(TEXT("hips"),FMath::Abs(High)>2,Hip,FString::Printf(TEXT("%s sits %s the seat (%s)"),*Who,*Gap(High),C.Is->Mark));
   double Least=1;for(int32 i=0;i<2;i++){const FVector H=B.Bone(i?SThighR:SThighL).GetLocation(),N=B.Bone(i?SCalfR:SCalfL).GetLocation();int32 On=0;for(int32 j=0;j<20;j++){const FVector P=FMath::Lerp(H,N,j/19.);if(((C.Edge-P)|C.Ahead)>0&&P.Z-C.Top<14*K&&P.Z-C.Top>4*K)On++;}Least=FMath::Min(Least,On/20.);}
   Tell(TEXT("thigh"),Least<(C.Is->Ring>0?.24:C.Fore>3?.15:.33),Hip,FString::Printf(TEXT("only %.0f percent of a thigh of %s lies on the seat (%s)"),Least*100,*Who,C.Is->Mark));
   const double Back=C.Is->Depth-((C.Edge-Hip)|C.Ahead);if(C.Is->Rail<=0)Tell(TEXT("back"),Back<14*K,Hip,FString::Printf(TEXT("the hips of %s are %.0f cm inside the back rest (%s)"),*Who,15*K-Back,C.Is->Mark));
   for(int32 i=0;i<2;i++){const double Off=Sole[i]-C.Ground-C.Is->Rail;Tell(i?TEXT("sole r"):TEXT("sole l"),FMath::Abs(Off)>2,Foot[i],FString::Printf(TEXT("the %s foot of %s, who sits, is %s %s"),i?TEXT("right"):TEXT("left"),*Who,*Gap(Off),C.Is->Rail>0?TEXT("the ring"):TEXT("the floor")));}
  }else if(Do==EDo::Kneel||Do==EDo::Feed){
   double Best=1e9;FVector At_=Foot[0];for(int32 b:{int32(SCalfL),int32(SCalfR)}){const FVector P=B.Bone(b).GetLocation()-FVector(0,0,5.5*K);double Z;if(Under(P,Z)&&FMath::Abs(P.Z-Z)<FMath::Abs(Best)){Best=P.Z-Z;At_=P;}}if(Do==EDo::Feed)for(int32 i=0;i<2;i++){const FVector P(Foot[i].X,Foot[i].Y,Sole[i]);double Z;if(Under(P,Z)&&FMath::Abs(P.Z-Z)<FMath::Abs(Best)){Best=P.Z-Z;At_=P;}} /* some squat */ Tell(TEXT("knee"),Best<1e8&&FMath::Abs(Best)>(Do==EDo::Feed?6:2),At_,FString::Printf(TEXT("the lower knee of %s is %s the floor"),*Who,*Gap(Best)));
  }else if(Do==EDo::Lie||((Do==EDo::Drop||Do==EDo::Fall)&&S.T-B.Acts[q].T>3)){
   static constexpr struct {int32 Slot;double Thick;} All[]={{SPelvis,11},{SSpine2,12},{SHead,5},{SCalfL,5.5},{SCalfR,5.5},{SFootL,5},{SFootR,5}};double Low=1e9;FVector At_=Foot[0];for(const auto& Q:All){const FVector P=B.Bone(Q.Slot).GetLocation()-FVector(0,0,Q.Thick*K);double Z;if(Under(P,Z)&&P.Z-Z<Low){Low=P.Z-Z;At_=P;}}
   Tell(TEXT("lie"),Low<1e8&&(Low>3||Low<-4),At_,FString::Printf(TEXT("%s lies %s the floor"),*Who,*Gap(Low)));
  }else if(TakeOf(Do).Plant){
   double G[2]={1e9,1e9};for(int32 i=0;i<2;i++){double Z;if(Under(FVector(Foot[i].X,Foot[i].Y,Sole[i]),Z))G[i]=Sole[i]-Z;}const int32 i=FMath::Abs(G[0])<FMath::Abs(G[1])?0:1;if(G[i]<1e8)Tell(TEXT("stand"),FMath::Abs(G[i])>2,Foot[i],FString::Printf(TEXT("%s stands %s the floor"),*Who,*Gap(G[i])));
   const int32 j=1-i;if(G[j]<1e8)Tell(TEXT("stand 2"),G[j]<-3,Foot[j],FString::Printf(TEXT("the %s foot of %s is %s the floor"),j?TEXT("right"):TEXT("left"),*Who,*Gap(G[j])));
  }
  // A hand that has arrived on something of the map: is there a surface where the palm or the finger is? Looked for along the palm, along the fingers and straight down.
  for(int32 s=0;s<2;s++){const auto& Goals=B.A->Goals[s];const int32 g=LastAt(Goals,S.T);if(g<0||!Goals[g].On||Goals[g].Own||Goals[g].What.Kind==FSpot::Person||S.T<Goals[g].T+Goals[g].Len+.2f||S.Holdable(Goals[g])||S.InHand(B,s,S.T))continue; // with a glass in it the glass stands there and not the palm
   const FTransform H=B.Bone(s?SHandR:SHandL);const double To_=s?1:-1;const bool Tip=Goals[g].Grip==EGrip::Point||Goals[g].Grip==EGrip::Pinch;const FVector P=H.TransformPosition(FVector(0,(Tip?17.5:8.2)*To_,Tip?-1.5:-3.4)),Ways[3]={H.TransformVectorNoScale(FVector(0,0,-1)),H.TransformVectorNoScale(FVector(0,To_,0)),FVector(0,0,-1)};double Best=1e9;FString Thing;
   for(const FVector& W:Ways)for(int32 i=0;i<2;i++){TArray<FHitResult> All;FCollisionQueryParams Q(NAME_None,i==1);FCollisionObjectQueryParams O(ECC_WorldStatic);O.AddObjectTypesToQuery(ECC_WorldDynamic);S.World->LineTraceMultiByObjectType(All,P-W*12,P+W*12,O,Q);for(const auto& T:All)if(!T.bStartPenetrating&&T.GetComponent()){const double Off=(T.ImpactPoint-P)|W;if(FMath::Abs(Off)<FMath::Abs(Best)){Best=Off;Thing=T.GetComponent()->GetName();}}}for(const auto& H_:S.Things)if(const auto M_=Cast<UPrimitiveComponent>(H_->C);M_&&M_->IsVisible()&&M_->Bounds.GetBox().ExpandBy(3).IsInside(P))Best=0; /* the fingers are at a thing of the scene, on the bench or in the hand */
   Tell(s?TEXT("hand r"):TEXT("hand l"),Best<1e8&&FMath::Abs(Best)>1.5,P,FString::Printf(TEXT("the %s hand of %s is %.0f cm %s (%s), reached for at %.1f"),s?TEXT("right"):TEXT("left"),*Who,FMath::Abs(Best),Best>0?TEXT("off what it lies on"):TEXT("inside what it lies on"),*Thing,Goals[g].T));}
 }
}
// Somebody in somebody else (a leg through a leg, a forearm across a throat), and a head with its hair in a roof, a beam or a door frame. The top of the hair comes from the model itself.
static void Bodies_(FPlay& S,TFunctionRef<void(const FString&)> Say,TFunctionRef<FString(uint8)> Name){
 static TMap<FString,float> Since_;const auto& V=S.View;const double Wide=FMath::Tan(FMath::DegreesToRadians(V.Fov*.5));const float Cut=S.Sheet.Cuts.IsValidIndex(S.CutNow)?S.Sheet.Cuts[S.CutNow].T:0.f;
 const auto Tell=[&](const FString& Key,bool Is,const FVector& P,TFunctionRef<FString()> What){float& At=Since_.FindOrAdd(Key,-1);if(!Is||At<0||S.T<At-1){At=Is?S.T:-1;return;}if(S.T-At<.25f)return;const FVector L=V.Q.UnrotateVector(P-V.P);const bool Seen=L.X>4&&FMath::Abs(L.Y)<L.X*Wide&&FMath::Abs(L.Z)<L.X*Wide/2.39;
  if(const FString Once=FString::Printf(TEXT("%s %d %d"),*Key,S.CutNow,Seen);!S.Seen.Contains(Once)){S.Seen.Add(Once);Say(FString::Printf(TEXT("%s, in the shot at %.1f, %s"),*What(),Cut,Seen?TEXT("in the picture"):TEXT("outside the picture")));}};
 static constexpr struct {int32 From,To;double Thick;const TCHAR* N;bool Arm;} Limbs[]={{SThighL,SCalfL,7.5,TEXT("left thigh"),false},{SThighR,SCalfR,7.5,TEXT("right thigh"),false},{SCalfL,SFootL,5,TEXT("left calf"),false},{SCalfR,SFootR,5,TEXT("right calf"),false},{SForearmL,SHandL,3.6,TEXT("left forearm"),true},{SForearmR,SHandR,3.6,TEXT("right forearm"),true},{SArmL,SForearmL,4.6,TEXT("left upper arm"),false},{SArmR,SForearmR,4.6,TEXT("right upper arm"),false},{SNeck,SHead,5.5,TEXT("throat"),false},{SPelvis,SSpine2,11,TEXT("body"),false},{SHead,SHead,8,TEXT("head"),false}};
 const int32 N_=UE_ARRAY_COUNT(Limbs);const auto End=[&](const FBody& B,int32 i,bool To){return i==N_-1?B.Bone(SHead).TransformPosition(FVector(1,0,8)):B.Bone(To?Limbs[i].To:Limbs[i].From).GetLocation();};
 for(int32 a=0;a<S.Bodies.Num();a++){const auto& A=*S.Bodies[a];if(!A.Rig||!A.Shown||A.Fresh)continue;
  for(int32 b=a+1;b<S.Bodies.Num();b++){const auto& B=*S.Bodies[b];if(!B.Rig||!B.Shown||B.Fresh||(A.A->Id>=WhoCount&&B.A->Id>=WhoCount)||FVector::Dist(A.Bone(SPelvis).GetLocation(),B.Bone(SPelvis).GetLocation())>150)continue;
   for(int32 i=0;i<N_;i++)for(int32 j=0;j<N_;j++){if((Limbs[i].Arm&&j>=N_-2)||(Limbs[j].Arm&&i>=N_-2))continue; /* arms against chest and head: Through() */ FVector P,Q;FMath::SegmentDistToSegmentSafe(End(A,i,false),End(A,i,true),End(B,j,false),End(B,j,true),P,Q);const double Deep=Limbs[i].Thick*A.Size+Limbs[j].Thick*B.Size-FVector::Dist(P,Q);
    Tell(FString::Printf(TEXT("%d %d %d %d"),A.A->Id,B.A->Id,i,j),Deep>3,(P+Q)*.5,[&]{return FString::Printf(TEXT("BODY: the %s of %s is %.0f cm deep in the %s of %s"),Limbs[i].N,*Name(A.A->Id),Deep,Limbs[j].N,*Name(B.A->Id));});}}
  // the head: crown, forehead, back and sides, from the middle of the skull outwards
  static TMap<const USkeletalMesh*,double> Crown_;const auto M=A.Mesh->GetSkeletalMeshAsset();if(!M)continue;double* Crown=Crown_.Find(M);if(!Crown){const auto Box=M->GetImportedBounds().GetBox();Crown=&Crown_.Add(M,FMath::Clamp(Box.Max.Z-A.Rig->Rest[A.Rig->Bone[SHead]].GetLocation().Z,14.,34.));UE_LOG(LogTemp,Display,TEXT("CROWN %s: hair %.1f cm over the joint of the head"),*Name(A.A->Id),*Crown);}
  const FTransform H=A.Bone(SHead);const FVector Mid=H.TransformPosition(FVector(1,0,8));const FVector Ends[]={FVector(1,0,*Crown),FVector(8,0,*Crown-4),FVector(-7,0,*Crown-4),FVector(1,6,*Crown-3.5),FVector(1,-6,*Crown-3.5),FVector(-10.5,0,9),FVector(1,8,8),FVector(1,-8,8)};
  double Deep=0;FVector Where=Mid;FString Thing;const UPrimitiveComponent* In=nullptr;
  for(const auto& E:Ends){const FVector P=H.TransformPosition(E);TArray<FHitResult> All;FCollisionQueryParams Q(NAME_None,true);FCollisionObjectQueryParams O(ECC_WorldStatic);O.AddObjectTypesToQuery(ECC_WorldDynamic);S.World->LineTraceMultiByObjectType(All,Mid,P,O,Q);for(const auto& T:All)if(T.GetComponent()&&T.GetActor()!=S.C&&!(T.GetActor()&&T.GetActor()->IsA<AHollow>())){const double Off=FVector::Dist(T.ImpactPoint,P);if(Off>Deep){Deep=Off;Where=P;In=T.GetComponent();const auto X=Cast<UStaticMeshComponent>(T.GetComponent());Thing=X&&X->GetStaticMesh()?X->GetStaticMesh()->GetName():T.GetComponent()->GetName();}}}
  // Whose chest goes through the same thing walks through a gate that only the campaign opens: no roof.
  if(In){const FVector C=A.Bone(SSpine2).GetLocation(),X=FRotator(0,A.At.Yaw,0).Vector()*45;TArray<FHitResult> All;FCollisionQueryParams Q(NAME_None,true);FCollisionObjectQueryParams O(ECC_WorldStatic);O.AddObjectTypesToQuery(ECC_WorldDynamic);S.World->LineTraceMultiByObjectType(All,C-X,C+X,O,Q);for(const auto& T:All)if(T.GetComponent()==In){Deep=0;break;}}
  // the helicopter has no collision and is not there without a picture: its roof from the model, by the place along the nose and from the middle
  if(const auto Seat=S.Field?S.Field->Marks.Find(TEXT("heli_seat_2")):nullptr;Seat&&A.Chair.Is&&A.Chair.On>.9f&&FCString::Strncmp(A.Chair.Is->Mark,TEXT("heli"),4)==0){FTransform Is;if(const auto On=Seat->On.Get())Is=On->GetComponentTransform();else{const FRotator R(0,Seat->Yaw-90,0);Is=FTransform(R,Seat->P-R.RotateVector(FVector(-10,74,78)));}
   for(int32 e=0;e<5;e++){const FVector P=H.TransformPosition(Ends[e]),L=Is.InverseTransformPosition(P);const double y=FMath::Abs(L.Y);const double Back=FMath::GetMappedRangeValueClamped(FVector2D(60,90),FVector2D(215,199),y),Front=FMath::GetMappedRangeValueClamped(FVector2D(32,80),FVector2D(213,196),y),Roof=FMath::Lerp(Back,FMath::Min(Back,Front),FMath::Clamp((L.X-115)/15,0.,1.));if(L.Z-Roof>Deep){Deep=L.Z-Roof;Where=P;Thing=TEXT("the roof of the helicopter");}}}
  Tell(FString::Printf(TEXT("%d roof"),A.A->Id),Deep>.7&&Val(A.A->Sinks,S.T,0,&FActing::FKey::V)<=1,Where,[&]{return FString::Printf(TEXT("ROOF: head or hair of %s is %.0f cm in %s"),*Name(A.A->Id),Deep,*Thing);});}
}
// KNEE: a knee that bends or stretches faster than legs do (900 degrees a second over a tenth of one; a run has about 600), or hips that drop or jump. In every frame, because such a jerk is over in two.
static void Knees_(FPlay& S,TFunctionRef<void(const FString&)> Say,TFunctionRef<FString(uint8)> Name){
 struct FWas {double T=-1,Turn[2]={0,0},Hip=0;int32 Cut=-9;};static TMap<int32,FWas> All;const auto& V=S.View;const double Wide=FMath::Tan(FMath::DegreesToRadians(V.Fov*.5));
 for(const auto& Each:S.Bodies){const auto& B=*Each;auto& W=All.FindOrAdd(B.A->Id);if(!B.Rig||!B.Shown||B.Fresh||S.Jumped||B.A->Id>=WhoCount){W.T=-1;continue;}if(W.T>=0&&S.T-W.T<.095&&S.T>=W.T)continue;double Turn[2];
  for(int32 s=0;s<2;s++){const FVector H=B.Bone(s?SThighR:SThighL).GetLocation(),K=B.Bone(s?SCalfR:SCalfL).GetLocation(),F=B.Bone(s?SFootR:SFootL).GetLocation();Turn[s]=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp((K-H).GetSafeNormal()|(F-K).GetSafeNormal(),-1.,1.)));}
  const double Hip=B.Bone(SPelvis).GetLocation().Z-B.Stage.GetLocation().Z,Past=S.T-W.T;if(W.T>=0&&Past>.05&&Past<.2&&W.Cut==S.CutNow){const FVector L=V.Q.UnrotateVector(B.Bone(SCalfL).GetLocation()-V.P);const TCHAR* Seen=L.X>4&&FMath::Abs(L.Y)<L.X*Wide&&FMath::Abs(L.Z)<L.X*Wide/2.39?TEXT("in the picture"):TEXT("outside the picture");
   for(int32 s=0;s<2;s++)if(const double Fast=FMath::Abs(Turn[s]-W.Turn[s])/Past;Fast>900)Say(FString::Printf(TEXT("KNEE: the %s knee of %s turns %.0f degrees in a tenth of a second%s, %s"),s?TEXT("right"):TEXT("left"),*Name(B.A->Id),FMath::Abs(Turn[s]-W.Turn[s]),B.At.Walking?TEXT(", walking"):TEXT(""),Seen));
   if(FMath::Abs(Hip-W.Hip)/Past>130)Say(FString::Printf(TEXT("KNEE: the hips of %s jump %.0f cm in a tenth of a second%s, %s"),*Name(B.A->Id),FMath::Abs(Hip-W.Hip),B.At.Walking?TEXT(", walking"):TEXT(""),Seen));}
  W.T=S.T;W.Turn[0]=Turn[0];W.Turn[1]=Turn[1];W.Hip=Hip;W.Cut=S.CutNow;}
}
// Somebody on the telephone: where the receiver lies, in centimetres, and whether face and receiver are whole in the picture, also while the camera still comes round.
static void OnPhone(FPlay& S,TFunctionRef<void(const FString&)> Say,TFunctionRef<FString(uint8)> Name){
 auto& Q=S.Sheet;const auto& V=S.View;const double Wide=FMath::Tan(FMath::DegreesToRadians(V.Fov*.5)),Half=FMath::Lerp(9/16.,1/2.39,FMath::Clamp(double(Val(Q.BarKeys,S.T,0,&Cine::FScene::FKey::V)),0.,1.));
 static double Play=-1;static TMap<FString,int32> Lasts;if(Play!=S.T0){Play=S.T0;Lasts.Reset();}if(!Q.Cuts.IsValidIndex(S.CutNow))return;const auto& Cut=Q.Cuts[S.CutNow];
 for(const auto& H:S.Things){const int32 k=LastAt(H->P->Keys,S.T);const auto C=Cast<UStaticMeshComponent>(H->C);if(k<0||!C||!C->GetStaticMesh()||H->P->Keys[k].By<0)continue;const auto B=S.Body(uint8(H->P->Keys[k].By));if(!B||!B->Rig||!B->Shown)continue;
  const int32 s=H->P->Keys[k].Hand==Right,g=LastAt(B->A->Goals[s],S.T);if(g<0)continue;const auto& G=B->A->Goals[s][g];if(!G.On||!G.Own||G.Where!=ECarry::Ear||S.T<G.T+G.Len+.15f)continue;
  const FBox Box=C->GetStaticMesh()->GetBoundingBox();const FVector E=Box.GetExtent();const int32 a=E.X>E.Y&&E.X>E.Z?0:E.Y>E.Z?1:2;FVector End=FVector::ZeroVector;End[a]=E[a]-2.6;const FTransform X=C->GetComponentTransform();
  const FTransform Head=B->Bone(SHead);const FVector Lips=Head.TransformPosition(FVector(11.3,0,2)),Ear=Head.TransformPosition(FVector(1.5,s?7.2:-7.2,7.2)),Palm=B->Bone(s?SHandR:SHandL).TransformPosition(FVector(0,8.2*(s?1:-1),-3.4));FVector M=X.TransformPosition(Box.GetCenter()+End),O=X.TransformPosition(Box.GetCenter()-End);if(FVector::Dist(M,Ear)<FVector::Dist(O,Ear))Swap(M,O);
  // the same all through the call, twice a second, from the bones and the receiver as they are drawn
  if(static const bool Log=FParse::Param(FCommandLine::Get(),TEXT("HandLog"));Log)if(const FString Half_=FString::Printf(TEXT("ear %d %d"),B->A->Id,int32(S.T*2));!S.Seen.Contains(Half_)){S.Seen.Add(Half_);const FVector A_=Head.InverseTransformPosition(O)-FVector(1.5,s?7.2:-7.2,7.2),L_=Head.InverseTransformPosition(M)-FVector(11.3,0,2);
   UE_LOG(LogTemp,Display,TEXT("EAR %.2f %s: earpiece %.2f ahead and %.2f above the opening of the ear, %.2f out from it; mouthpiece %.1f before, %.1f aside, %.1f below the lips; hand %.2f from the middle of the handle"),S.T,*Name(B->A->Id),A_.X,A_.Z,FMath::Abs(A_.Y),L_.X,FMath::Abs(L_.Y),-L_.Z,FMath::Abs((Palm-(M+O)*.5)|(M-O).GetSafeNormal()));}
  if(const FString Key=FString::Printf(TEXT("phone %d %d"),B->A->Id,S.CutNow);!S.Seen.Contains(Key)){S.Seen.Add(Key);const FVector L=Head.InverseTransformPosition(M)-FVector(11.3,0,2);UE_LOG(LogTemp,Display,TEXT("PHONE %.1f %s: middle of the mouthpiece %.1f cm from the lips (%.1f before, %.1f aside, %.1f below), earpiece %.1f from the ear, hand %.1f from the middle of the handle; model %s %s half %s at %s, head %s, palm %s"),S.T,*Name(B->A->Id),L.Size(),L.X,FMath::Abs(L.Y),-L.Z,FVector::Dist(O,Ear),FMath::Abs((Palm-(M+O)*.5)|(M-O).GetSafeNormal()),*C->GetStaticMesh()->GetName(),*Box.GetCenter().ToCompactString(),*E.ToCompactString(),*X.ToHumanReadableString().Replace(TEXT("\n"),TEXT(" ")),*Head.GetLocation().ToCompactString(),*Palm.ToCompactString());}
  bool Talks=false;for(const auto& W:Q.Voices)Talks|=S.T>=W.T&&S.T<W.T+W.Len&&W.Who==B->A->Id;if(!Talks||Cut.Kind==Cine::FScene::InEyes||Cut.Kind==Cine::FScene::BackIn||V.Film<.95f||(Cut.Kind!=Cine::FScene::CutTo&&S.T<Cut.T+Cut.Len*.65f))continue;
  const auto Out=[&](const FVector& P,double R){const FVector L=V.Q.UnrotateVector(P-V.P);if(L.X<12)return true;const double F=1/(L.X*Wide);return FMath::Abs(L.Y)*F+R*F>1||FMath::Abs(L.Z)*F+R*F>Half;};
  const bool Close=Cut.To.Kind==FShot::Size&&Cut.To.Tall<50;FString What;if(Out(Head.TransformPosition(FVector(3,0,Close?6:10)),Close?6:10))What=TEXT("the face");if(Out(M,2))What+=What.IsEmpty()?TEXT("the mouthpiece"):TEXT(" and the mouthpiece");if(Out(O,2))What+=What.IsEmpty()?TEXT("the earpiece"):TEXT(" and the earpiece");
  if(What.IsEmpty())continue;const FString Text=FString::Printf(TEXT("%s of %s is not whole in the picture while speaking, in the shot at %.1f"),*What,*Name(B->A->Id),Cut.T);if(++Lasts.FindOrAdd(Text)==4)Say(Text);}
}
static void Inspect(FPlay& S,bool Alone){ // Alone: a test plays this scene by itself, no campaign that would have opened the way
 static const TCHAR* const Parts[]={TEXT("chest"),TEXT("knees")};auto& Q=S.Sheet;const auto Say=[&](const FString& T){if(Q.Faults.Num()<900&&!Q.Faults.Contains(T)){Q.Faults.Add(T);UE_LOG(LogTemp,Display,TEXT("FAULT scene %s at %.1f: %s"),*ScriptName(Q.Scene),S.T,*T);}};
 FCollisionObjectQueryParams O(ECC_WorldStatic);const auto Name=[](uint8 Id){return Id<WhoCount?FString(NameOf(Id)):FString::FromInt(Id);};
 const auto Solid=[&](const FVector& P,float Wide){
  TArray<FOverlapResult> In;S.World->OverlapMultiByObjectType(In,P,FQuat::Identity,O,FCollisionShape::MakeSphere(Wide));
  for(const auto& R:In){const auto X=R.GetComponent();if(!X)continue;
   if(X->ComponentHasTag(TEXT("Gate"))){FString Gate=TEXT("?");if(S.Field)for(const auto& G:S.Field->Gates)if(G.Value.Get()==X)Gate=G.Key.ToString();if(!Alone)return TEXT("the closed gate ")+Gate;
    if(const FString Key=TEXT("gate ")+Gate;!S.Seen.Contains(Key)){S.Seen.Add(Key);UE_LOG(LogTemp,Display,TEXT("NOTE scene %s: gate %s is closed, the test has no campaign"),*ScriptName(Q.Scene),*Gate);}continue;}
   const auto M=Cast<UStaticMeshComponent>(X);return M&&M->GetStaticMesh()?M->GetStaticMesh()->GetName():X->GetName();}
  return FString();};
 for(auto& B:S.Bodies)if(B->Rig&&B->Shown){const FVector C[2]={B->Bone(SSpine1).GetLocation(),B->At.P+FVector(0,0,48)};const EDo Do=B->Acts[FMath::Max(0,LastAt(B->Acts,S.T))].Do;const bool Climbs=B->A->Id>=WhoCount&&B->At.Climb;const bool Buried=Val(B->A->Sinks,S.T,0,&FActing::FKey::V)>1; /* lies in the snow on purpose */ for(int32 i=Do==EDo::Drop?1:0;!Buried&&i<(TakeOf(Do).Plant&&B->Chair.On<=0&&Do!=EDo::Sit&&Do!=EDo::Drop&&!Climbs?2:1);i++)if(const FString What=Solid(C[i],7);!What.IsEmpty())Say(FString::Printf(TEXT("%s stands in something solid (%s, in %s)"),*Name(B->A->Id),Parts[i],*What));
  Through(*B,S,Say,Name);double Z;if(!B->At.High&&!Climbs&&!S.Floor(B->At.P,Z))Say(FString::Printf(TEXT("no floor under %s"),*Name(B->A->Id)));if(const FString Key=FString::Printf(TEXT("hand %d %d"),B->A->Id,S.CutNow);B->Missed>9&&!S.Seen.Contains(Key)){S.Seen.Add(Key);Say(FString::Printf(TEXT("a hand of %s stays %.0f cm short (%s)"),*Name(B->A->Id),FMath::RoundToFloat(B->Missed/5)*5,*B->MissedHow));}B->Missed=0;}
 for(int32 i=0;i<S.Bodies.Num();i++)for(int32 j=i+1;j<S.Bodies.Num();j++){auto &A=*S.Bodies[i],&B=*S.Bodies[j];if(A.Rig&&B.Rig&&A.Shown&&B.Shown&&FVector::Dist(A.Bone(SSpine1).GetLocation(),B.Bone(SSpine1).GetLocation())<21)Say(FString::Printf(TEXT("%s and %s stand in each other, backs %.0f cm apart, feet %.0f"),*Name(A.A->Id),*Name(B.A->Id),FVector::Dist(A.Bone(SSpine1).GetLocation(),B.Bone(SSpine1).GetLocation()),FVector::Dist2D(A.At.P,B.At.P)));}
 const auto& V=S.View;if(!Q.Cuts.IsValidIndex(S.CutNow))return;const auto& Cut=Q.Cuts[S.CutNow];Framing(S,Say,Name);OnPhone(S,Say,Name);
 // A fault that only grows or shrinks is one fault: it is named again only when it is half as bad again.
 const auto Worst=[&](const FString& T){FString K;double N=0;bool In=false;for(int32 i=0;i<T.Len();i++){const bool Num=FChar::IsDigit(T[i]);if(Num&&!In&&i&&T[i-1]==TEXT(' ')&&T.Mid(i,6).Contains(TEXT(" cm")))In=true;if(In&&Num){N=N*10+(T[i]-TEXT('0'));continue;}In=false;K.AppendChar(T[i]);}
  static double Play=-1;static TMap<FString,double> Had;if(Play!=S.T0){Play=S.T0;Had.Reset();}if(const double* W=Had.Find(K);W&&N<=*W*1.5+1)return;Had.Add(K,N);Say(T);};
 Contacts(S,Worst,Name);Bodies_(S,Say,Name);if(const FString What=Solid(V.P,4);!What.IsEmpty())Say(FString::Printf(TEXT("the camera of the shot at %.1f is inside something (%s)"),Cut.T,*What));
 if(Cut.Kind==Cine::FScene::CutTo||Cut.Kind==Cine::FScene::MoveTo){
  for(auto& B:S.Bodies)if(B->Rig&&B->Shown&&FVector::Dist(HeadOf(S,B->A->Id),V.P)<24)Say(FString::Printf(TEXT("the camera of the shot at %.1f is in the face of %s"),Cut.T,*Name(B->A->Id)));
  // a wide lens near a head or a hand makes a balloon of it: none wider than 50 degrees closer than 60 cm
  if(V.Fov>50.5f&&V.Film>.95f&&S.T>Cut.T+Cut.Len)for(auto& B:S.Bodies)if(B->Rig&&B->Shown&&!B->Close)for(int32 i=0;i<3;i++){const FVector P=i?B->Bone(i==1?SHandL:SHandR).GetLocation():HeadOf(S,B->A->Id),L=V.Q.UnrotateVector(P-V.P);const double W=FMath::Tan(FMath::DegreesToRadians(V.Fov*.5)),R_=i?8:11;
   if(L.Size()<60&&L.X>4&&FMath::Abs(L.Y)-R_<L.X*W&&FMath::Abs(L.Z)-R_<L.X*W/2.39)Say(FString::Printf(TEXT("the lens of the shot at %.1f is too wide (over 50 degrees) for %s of %s, nearer than 60 cm"),Cut.T,i?TEXT("a hand"):TEXT("the head"),*Name(B->A->Id)));}
  if(Cut.To.Kind==FShot::Size&&S.T>Cut.T+Cut.Len+.4f)if(auto B=S.Body(Cut.To.Who);B&&B->Rig){const FVector H=HeadOf(S,Cut.To.Who),D=V.P-H;double Free;if(Blocked(S,V.P,H-D.GetSafeNormal()*-14,2,Free))Say(FString::Printf(TEXT("something is between the camera and %s in the shot at %.1f"),*Name(Cut.To.Who),Cut.T));if(Cut.To.Tall<90&&Cut.To.Angle<80&&(B->Bone(SHead).GetRotation().GetForwardVector()|D.GetSafeNormal())<-.1)Say(FString::Printf(TEXT("the shot at %.1f sees %s from behind"),Cut.T,*Name(Cut.To.Who)));}}
}
struct FSceneTest {int32 One=0;float Film=0;bool Check=false,Any=false,Alone=false;TArray<int32> Queue;int32 Pictures=0;float Next=0;FSceneTest(){const TCHAR* L=FCommandLine::Get();FString N;if(FParse::Value(L,TEXT("Scene="),N,false)){TArray<FString> V;N.ParseIntoArray(V,TEXT("+"));for(const auto& S:V)Queue.Add(FromScript(S));}FParse::Value(L,TEXT("SceneFilm="),Film);Check=FParse::Param(L,TEXT("SceneCheck"));Any=Queue.Num()||Check;}
 static FSceneTest& Get(){static FSceneTest T;return T;}
 void Go(ARunner* R,AField* F){
  // -SceneWait: so many frames first, for a film whose camera has to be running
  if(Any&&R->HasAuthority()){R->Immunity=600;F->Clock=600;} // from the first frame on: no wave may begin and nobody may die while a film waits for its picture
  if(!Any||!R->HasAuthority()||F->District<0||F->Constructed!=F->District||R->GetWorld()->GetTimeSeconds()<4||ACinema::Busy(R))return;static int32 Frames=0,Hang=-1;if(Hang<0){Hang=0;FParse::Value(FCommandLine::Get(),TEXT("SceneWait="),Hang);}if(Frames++<Hang)return;static bool Set=false;static float Wait=0;
  if(!Set){Set=true;if(Film>0||Check){FApp::SetUseFixedTimeStep(true);FApp::SetFixedDeltaTime(1/30.);}if(Check&&Queue.IsEmpty())for(int32 i=1;i<SceneCount;i++){const int32 n=i==SPart?20:i<=1||i>SPart?i:i+1,Home=n<5?6:n<10?-1:n<14?5:n<19?3:8;if(SceneAt(i).Write&&F->Marks.Contains(SceneAt(i).Mark)&&(Home<0||Home==F->District))Queue.Add(i);}}
  if((Wait+=FApp::GetDeltaTime())<1)return;Wait=0;R->Immunity=600;F->Clock=600;if(Queue.IsEmpty()){static int32 Bye=0;if(!Bye++)UE_LOG(LogTemp,Display,TEXT("SCENE TEST done"));if(!Check&&Film<=0)Any=false;else if(Bye>3){GLog->Flush();FPlatformMisc::RequestExit(true);}return;} // at once: a polite end first waits for every shader still being made
  const int32 Which=Queue[0];Queue.RemoveAt(0);Next=0;if(static const bool Other=[]{FString N;return FParse::Value(FCommandLine::Get(),TEXT("Who="),N)&&N==TEXT("2");}();Other)R->Who=Tompkins; /* the second player sees every scene as Tompkins */const bool Plays=ACinema::Play(F,uint8(Which),R);Alone=true;if(!Plays)UE_LOG(LogTemp,Display,TEXT("FAULT scene %s cannot be played"),*ScriptName(Which));
 }
 // -SceneSide=90 looks at the first man's head and hands from that many degrees to his right instead of through the camera of the scene; 0+90+180+45 takes turns,
 // one every -SceneEach seconds. -SceneClose: how far away. -SceneHand=R or L looks at that hand, S from hip height at each of those who sit, in turn. For looking at a grip or a movement, not for a film.
 void Aside(FPlay& S){
  static TArray<float> Sides;static float Each=.5f,Near=95;static bool Read=false;static int32 Hand=-1;if(!Read){Read=true;FString L;if(FParse::Value(FCommandLine::Get(),TEXT("SceneHand="),L))Hand=L.StartsWith(TEXT("F"))?3:L.StartsWith(TEXT("S"))?2:L.StartsWith(TEXT("L"))?0:1;if(FParse::Value(FCommandLine::Get(),TEXT("SceneSide="),L,false)){TArray<FString> V;L.ParseIntoArray(V,TEXT("+"));for(const auto& Q:V)Sides.Add(FCString::Atof(*Q));}FParse::Value(FCommandLine::Get(),TEXT("SceneEach="),Each);FParse::Value(FCommandLine::Get(),TEXT("SceneClose="),Near);}
  if(Sides.IsEmpty()||S.Bodies.IsEmpty()||!S.Bodies[0]->Rig)return;const int32 Turn_=int32((S.T+Each*.4f)/Each);
  if(Hand==3){TArray<FBody*> All;for(const auto& O:S.Bodies)if(O->Rig&&O->Shown&&!O->Fresh&&O->A->Id<WhoCount)All.Add(O.Get());if(All.IsEmpty())return;const auto& O=*All[(Turn_/Sides.Num())%All.Num()]; // the faces of everybody, one after the other, in the light of their scene
   const FVector At=HeadOf(S,O.A->Id)+FRotator(0,O.At.Yaw,0).Vector()*4-FVector(0,0,3);FVector P=At+FRotator(0,O.At.Yaw+Sides[Turn_%Sides.Num()],0).Vector()*Near+FVector(0,0,Near*.06);Clear(S,P,At);S.View.P=P;S.View.Q=(At-P).Rotation().Quaternion();S.View.Fov=46;S.View.Film=1;S.View.Focus=float(FVector::Dist(At,P));S.View.Stop=11;S.HeadOff=false;
   static int32 Told=-1;if(Told!=Turn_){Told=Turn_;UE_LOG(LogTemp,Display,TEXT("FACEVIEW %s %.2f %s %.0f"),*ScriptName(S.Sheet.Scene),S.T,NameOf(O.A->Id),Sides[Turn_%Sides.Num()]);}return;}
  if(Hand==2){TArray<FBody*> Sit;for(const auto& O:S.Bodies){const int32 q=LastAt(O->Acts,S.T);if(O->Rig&&O->Shown&&!O->Fresh&&q>=0&&FPlay::Sits(O->Acts[q].Do))Sit.Add(O.Get());}if(Sit.IsEmpty())return;const auto& O=*Sit[(Turn_/Sides.Num())%Sit.Num()];
   const FVector Hip=(O.Bone(SThighL).GetLocation()+O.Bone(SThighR).GetLocation())*.5+FRotator(0,O.At.Yaw,0).Vector()*15-FVector(0,0,8);FVector P=Hip+FRotator(0,O.At.Yaw+Sides[Turn_%Sides.Num()],0).Vector()*Near+FVector(0,0,12);S.View.P=P;S.View.Q=(Hip-P).Rotation().Quaternion();S.View.Fov=58;S.View.Film=1;S.View.Focus=float(Near);S.View.Stop=16;S.HeadOff=false;return;}
  auto& B=*S.Bodies[0];const float Yaw=B.At.Yaw;const FVector Ahead=FRotator(0,Yaw,0).Vector(),At=Hand>=0?S.Part(B,Hand?EPart::RightHand:EPart::LeftHand,FVector::ZeroVector):HeadOf(S,B.A->Id)+Ahead*(Near>80?12:4)-FVector(0,0,Near>80?7:3);const float Turn=Sides[int32((S.T+Each*.4f)/Each)%Sides.Num()];
  FVector P=At+FRotator(0,Yaw+Turn,0).Vector()*Near+FVector(0,0,Near*.06);Clear(S,P,At);S.View.P=P;S.View.Q=(At-P).Rotation().Quaternion();S.View.Fov=46;S.View.Film=1;S.View.Focus=float(FVector::Dist(At,P));S.View.Stop=11;S.HeadOff=false;}
 void Step(FPlay& S){
  static float Look_=0;if(!Any)return;if(Check)Knees_(S,[&](const FString& T_){if(S.Sheet.Faults.Num()<900&&!S.Sheet.Faults.Contains(T_)){S.Sheet.Faults.Add(T_);UE_LOG(LogTemp,Display,TEXT("FAULT scene %s at %.1f: %s"),*ScriptName(S.Sheet.Scene),S.T,*T_);}},[](uint8 Id){return Id<WhoCount?FString(NameOf(Id)):FString::FromInt(Id);});if((Look_-=FApp::GetDeltaTime())<=0){Look_=.12f;Inspect(S,Alone);}if(Film<=0)return;bool Shoot=false;
  // -SceneTo: the last second of it that is wanted; the game closes then
  static float Last=-1;if(Last<0){Last=0;FParse::Value(FCommandLine::Get(),TEXT("SceneTo="),Last);}if(Last>0&&S.T>Last){static int32 Bye=0;if(++Bye==20){GLog->Flush();FPlatformMisc::RequestExit(true);}return;}
  if(S.T>=Next){Shoot=true;Next=FMath::Max(Next+Film,S.T);}for(const auto& C:S.Sheet.Cuts)if(C.Kind==Cine::FScene::CutTo&&S.T>=C.T+.3f&&S.Was<C.T+.3f)Shoot=true;
  if(Shoot)FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s_%06.2f.png"),*ScriptName(S.Sheet.Scene),S.T),true,false);
 }
};
#include "CinemaCrew.inl"
// ---------------------------------------------------------------- playing
ACinema::ACinema(){PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.TickGroup=TG_PrePhysics;bReplicates=true;bAlwaysRelevant=true;SetNetUpdateFrequency(20);SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Stage")));Film=CreateDefaultSubobject<UCameraComponent>(TEXT("Film"));Film->SetupAttachment(RootComponent);Film->SetUsingAbsoluteLocation(true);Film->SetUsingAbsoluteRotation(true);}
void ACinema::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const{Super::GetLifetimeReplicatedProps(OutLifetimeProps);DOREPLIFETIME(ACinema,Turn);DOREPLIFETIME(ACinema,Scene);DOREPLIFETIME(ACinema,Leader);DOREPLIFETIME(ACinema,Since);DOREPLIFETIME(ACinema,Going);DOREPLIFETIME(ACinema,Cutoff);DOREPLIFETIME(ACinema,Asking);DOREPLIFETIME(ACinema,Asked);DOREPLIFETIME(ACinema,Seats);DOREPLIFETIME(ACinema,Detail);}
TMulticastDelegate<void(AField*,uint8,bool)>& ACinema::OnDone(){static TMulticastDelegate<void(AField*,uint8,bool)> D;return D;}
TMulticastDelegate<void(AField*,FName)>& ACinema::OnEvent(){static TMulticastDelegate<void(AField*,FName)> D;return D;}
ACinema* ACinema::Of(const UObject* Any){const auto W=Any?Any->GetWorld():nullptr;if(!W)return nullptr;static TMap<TWeakObjectPtr<UWorld>,TWeakObjectPtr<ACinema>> Known;if(auto K=Known.Find(W))if(K->IsValid())return K->Get();for(TActorIterator<ACinema> C(W);C;++C){Known.Add(W,*C);return *C;}return nullptr;}
bool ACinema::Busy(const UObject* Any){const auto C=Of(Any);return C&&(C->Now.IsValid()||(C->Since>0&&C->Turn!=C->Begun&&C->Cutoff!=C->Turn));}
const Cine::FScene* ACinema::Sheet(const UObject* Any){const auto C=Of(Any);return C&&C->Now?&C->Now->Sheet:nullptr;}
float ACinema::Clock(const UObject* Any){const auto C=Of(Any);return C&&C->Now?C->Now->T:-1;}
void ACinema::Mouths(const UObject* Any,TFunctionRef<void(uint8,const FVector&,const FVector&,float)> Each){const auto C=Of(Any);if(!C||!C->Now||!C->Now->Visual)return;auto& S=*C->Now;if(Val(S.Sheet.Colds,S.T,0,&Cine::FScene::FKey::V)<=.5f)return;for(auto& B:S.Bodies)if(B->Rig&&B->Shown&&!B->Fresh&&!Gone_(*B->A)&&B->A->Id!=TheBoss)Each(B->A->Id,S.Part(*B,EPart::Mouth,FVector(2,0,0)),B->Bone(SHead).GetRotation().GetForwardVector(),B->Out);}
uint8 ACinema::RoleOf(const ARunner* R){
 if(!R)return 0;if(R->Who)return R->Who;const auto C=Of(R);if(C)for(const auto& S:C->Seats)if(S.Runner==R)return S.Who;
 if(R->GetNetMode()==NM_Standalone)return Fields;int32 Before=0;for(TActorIterator<ARunner> O(R->GetWorld());O;++O)if(*O!=R&&O->GetUniqueID()<R->GetUniqueID())Before++;return Before%2?Tompkins:Fields;
}
bool ACinema::Play(AField* S,uint8 Which,ARunner* Lead){
 if(!S||!S->HasAuthority()||Which>=SceneCount||!SceneAt(Which).Write)return false;FSceneTest::Get().Alone=false;auto C=Of(S);if(!C){FActorSpawnParameters Q;Q.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;C=S->GetWorld()->SpawnActor<ACinema>(Q);if(!C)return false;}
 TArray<FSeat> Seats;TSet<uint8> Taken;for(TActorIterator<ARunner> R(S->GetWorld());R;++R){FSeat Seat;Seat.Runner=*R;Seat.Who=RoleOf(*R);if(Taken.Contains(Seat.Who))Seat.Who=Taken.Contains(Fields)?Tompkins:Fields;Taken.Add(Seat.Who);Seats.Add(Seat);}
 C->Seats=Seats;C->Scene=Which;C->Leader=Fields;for(const auto& Seat:Seats)if(Seat.Runner==Lead)C->Leader=Seat.Who;C->Turn=C->Turn==255?1:C->Turn+1;C->Cutoff=0;C->Asking=0;C->Wants.Empty();C->Prepared.Empty();C->Asked=0;for(const auto& Seat:Seats)if(!Seat.Runner->Bot)C->Asked++;C->Since=FMath::Max(.001,double(S->GetServerWorldTimeSeconds()));C->ForceNetUpdate();C->Start();return true;
}
void ACinema::Skip(ARunner* R){
 const auto C=Of(R);if(!C||!C->HasAuthority()||C->Since<=0||!C->Now||C->Now->Lingers||!R||R->Bot)return;
 if(FPlatformTime::Seconds()-C->Opened<.85&&!FApp::UseFixedTimeStep())return; // nobody can have held the key that long in this scene: it was meant for the one before, and came late over the line
 C->Wants.Add(R);C->Poll();
}
void ACinema::Away(ARunner* R,bool Reads){const auto C=Of(R);if(!C||!C->HasAuthority()||!R)return;if(Reads)C->Reading.Add(R);else{C->Reading.Remove(R);C->Prepared.Add(R);}if(C->Now&&C->Wants.Num())C->Poll();}
void ACinema::Pass(ARunner* R){const auto C=Of(R);if(!C||!C->Now||!R)return;R->Menu=0;C->Hold=-1;R->Use(SkipUse,FRotator::ZeroRotator);}
// Somebody whose line has been dead for five seconds: they still stand here until the engine gives them up, half a minute later.
static bool Lost_(const ARunner* R){const auto PC=Cast<APlayerController>(R->GetController());const auto Line=PC&&!PC->IsLocalController()?PC->GetNetConnection():nullptr;return Line&&FPlatformTime::Seconds()-Line->LastReceiveRealtime>5;}
// How many want to skip, of those who are here now and have no page open: whoever has left no longer counts, so nobody waits for them.
void ACinema::Poll(){
 const uint8 Were=Asking,Of_=Asked;Asking=Asked=0;for(TActorIterator<ARunner> P(GetWorld());P;++P)if(!P->Bot&&P->GetController()&&!Lost_(*P)&&(Wants.Contains(*P)||!Reading.Contains(*P))){Asked++;Asking+=Wants.Contains(*P);}
 if(Asking&&Asking>=Asked)Cutoff=Turn;if(Were!=Asking||Of_!=Asked||Cutoff==Turn)ForceNetUpdate();
}
// Nobody can be hit while a scene plays, nor while the picture finds its way back into their eyes. The server says so for everybody: it does not hear a guest's keys or menus.
void ACinema::Spare(float Seconds){for(TActorIterator<ARunner> R(GetWorld());R;++R)R->Immunity=FMath::Max(R->Immunity,Seconds);}
static void PutBack(){if(auto C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.DOF.Kernel.MaxForegroundRadius")))C->Set(0.f,ECVF_SetByCode);} // the one setting of the engine a scene touches; everything else sits on its own camera
void ACinema::Stop(bool Skipped){
 if(!Now)return;const auto Keep=Now;auto& S=*Keep;S.Recount();const bool Moved=GetWorld()->GetGameState<AField>()&&GetWorld()->GetGameState<AField>()->District!=S.Town,Ended=S.Lingers||Moved; // Moved: the town it played in is gone, so nobody is put anywhere and nothing is made up for
 if(!Ended){for(const auto& Q:S.Sheet.Cues)if(Q.Kind==Cine::FScene::CueEvent&&Q.T>(HeldFrom>0?S.Was:S.T))Happen(S,Q,true);SettleAll(S);} // skipped while it was still dark: what belongs to the first moment has not happened yet either
 for(auto& V:S.Spoken)if(const auto A=V.Value.Get();A&&Skipped)A->FadeOut(.15f,0);
 if(!Ended&&S.Sheet.Next&&!Skipped){S.Lingers=true;return;} // the last picture stays until the next scene takes over
 Still(false);Quiet(S);
 for(auto& L:S.Loops)if(const auto A=L.Key.Get()){A->bAutoDestroy=true;A->FadeOut(Skipped?.2f:.9f,0);}for(auto& M:S.MapLamps)if(M.L.IsValid())M.L->SetIntensity(M.Was);
 for(auto& H:S.Things)if(H->C&&!H->Own)Sharpen(H->C,0);
 for(auto& H:S.Things)if(H->Resting.IsValid())H->Resting->SetVisibility(true,true);
 for(auto& H:S.Things)if(H->C&&!H->Own){const auto& Last=H->P->Keys.Last();if(H->Key>0||Skipped){H->C->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);if(Last.By>=0||Last.To.P.Equals(H->P->At.P,6))H->C->SetWorldTransform(H->Home);}if(!H->P->Seen.IsEmpty())H->C->SetVisibility(H->P->Seen.Last().Value,true);}
 for(auto& B:S.Bodies)if(B->Boss)B->Boss->Destroy();TArray<USceneComponent*> All;GetComponents(All);for(auto C:All)if(C!=RootComponent&&C!=Film)C->DestroyComponent();Kept.Empty();
 for(auto& A:S.Hidden)if(A.IsValid())A->SetActorHiddenInGame(false);
 if(const auto R=S.Mine.Get()){
  const FView V=EyesOfRunner(R);R->Eye->SetWorldLocationAndRotation(V.P,V.Q);R->Eye->SetFieldOfView(V.Fov);R->EyeHeight=R->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+72;R->DrawClock=0;R->LeadYaw=R->LeadPitch=0;
  if(auto M=R->LensMaterial.Get()){static const TCHAR* const N[]={TEXT("Lens"),TEXT("Fringe"),TEXT("Shade"),TEXT("Sharp"),TEXT("Noise")};for(int32 i=0;i<5;i++)M->SetScalarParameterValue(N[i],S.LensWas[i]);}LensKept=false;if(const auto Keys=Cast<APlayerController>(R->GetController()))R->WaitRelease|=Keys->IsInputKeyDown(Lit::Key(Lit::Fire));PutBack();if(Paged&&R->GetNetMode()!=NM_Standalone)R->Menu=0;Paged=false; // the page of a scene does not outlive it: play has begun around whoever reads
  if(auto PC=Cast<APlayerController>(R->GetController())){PC->SetViewTarget(R);if(Skipped&&PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();}
 }
 Black=Skipped||Val(S.Sheet.Fades,S.Sheet.End,0,&Cine::FScene::FKey::V)>.5f?1:0;BlackAt=FPlatformTime::Seconds();SkippedAt=Skipped?BlackAt:0;Now.Reset();
}
void ACinema::EndPlay(const EEndPlayReason::Type Why){if(Now&&Now->Visual)PutBack();if(Now)Quiet(*Now);for(auto& A:Sounds)if(IsValid(A))A->Stop();Sounds.Empty();Now.Reset();Super::EndPlay(Why);}
void ACinema::Tick(float D){
 Super::Tick(D);const auto F=GetWorld()->GetGameState<AField>();if(!F)return;if(Black>0){ // by the real clock, also when the first pictures after a scene come slowly; one single long picture does not eat it all
  const double Real=FPlatformTime::Seconds();Black=FMath::Max(0.f,Black-float(FApp::UseFixedTimeStep()?D:FMath::Min(Real-BlackAt,.3))/.6f);BlackAt=Real;
  if(Black<=0&&SkippedAt>0){UE_LOG(LogTemp,Display,TEXT("SCENE %s skipped, the black over the picture was gone %.2f s of real time later"),*ScriptName(Scene),Real-SkippedAt);SkippedAt=0;}}
 if(Turn!=Begun&&Since>0&&F->District>=0&&F->Constructed==F->District){if(Cutoff==Turn)Begun=Turn;else Start();}
 if(!Now&&Next&&GFrameCounter%4==0)WarmOne();
 if(!Now)return;const auto Keep=Now;auto& S=*Keep;auto& Q=S.Sheet;S.Recount();
 if(F->District!=S.Town||F->Constructed!=S.Town){UE_LOG(LogTemp,Display,TEXT("SCENE %s ends, its town is no longer there"),*ScriptName(Scene));if(HasAuthority()){Since=0;Cutoff=Turn;}Stop(true);return;}
 if(!S.Lingers){Still(true);Latecomers();if(HasAuthority()){if(Wants.Num())Poll();Spare(1.5f);}}
 if(S.Lingers){if((S.LingerFor+=D)>1.5f){S.Lingers=true;Stop(false);}return;}
 if(Cutoff==Turn&&Begun==Turn){const uint8 Which=Scene;if(HasAuthority()){Since=0;Spare(3);}Stop(true);if(HasAuthority())OnDone().Broadcast(F,Which,true);return;}
 // The server's clock leads. Small gaps are made up without anybody noticing, large ones at once.
 if(HasAuthority()&&FCrewTest::Get().Holds(GetWorld(),S.T,D))Since+=D;
 const bool First=S.Was<0;if(!First){const float Goal=Since>0?float(F->GetServerWorldTimeSeconds()-Since)+Ahead:S.Real+D;const float Off=Goal-(S.Real+D);if(HasAuthority()||Off>.5f||Off<-3){S.Jumped|=FMath::Abs(Off)>.5f;S.Real=Goal;}else S.Real+=D*FMath::Clamp(1+Off*.8f,Off<-.5f?.4f:.85f,1.15f);} // never back by a little: then it rather goes slower
 // Nothing begins before everybody can be drawn: until then it is dark, without a sound, and the clock stands. Right after an update no machine knows the shaders yet. The server waits for its guests too, never longer than 4.5 s; whoever joins later has the dark to themselves.
 bool Held=false,Dark=false;if(HeldFrom>0){static const bool Filming=FSceneTest::Get().Any;const double Gone=FPlatformTime::Seconds()-HeldFrom;bool Mine=Unready(false)?Gone<(Filming?90:4):Gone<(Filming?90:2.5)&&Unready(true);
  if(Mine)Behind=3;else if(Behind>0){Behind--;Mine=true;} // what was missing comes into the picture a moment after its shaders are there
  if(!Mine&&!Said)if(const auto R=S.Mine.Get()){Said=true;static const bool Mute=FParse::Param(FCommandLine::Get(),TEXT("SceneMute"));if(!HasAuthority()&&!Mute)R->Use(215,FRotator::ZeroRotator);}
  if(HasAuthority()){Held=S.Real<=Ahead+D*1.5f&&(Mine||(Gone<4.5&&Waits()));if(Held){Since=FMath::Max(.001,double(F->GetServerWorldTimeSeconds()));S.Real=Ahead;}else Going=Turn;}
  else{Held=Mine||(Going!=Turn&&Gone<6);if(First)S.Real=Since>0?FMath::Max(0.f,float(F->GetServerWorldTimeSeconds()-Since)):0;}
  Dark=Held&&(Mine||Gone>.4);if(Dark&&Gone>.3)S.Lift=.25f; // only waiting for a guest's word: the first picture stands still for that moment, no blink of black between two scenes
  if(!Held){UE_LOG(LogTemp,Display,TEXT("SCENE waited %.2f s%s, %s"),Gone,Unready(false)?TEXT(", somebody still has no shaders"):Unready(true)?TEXT(", something is not sharp yet"):TEXT(""),*ScriptName(Scene));HeldFrom=0;if(HasAuthority())ForceNetUpdate();}}
 S.T=SceneTime(Q,S.Real);
 if(S.T>=Q.End&&!First){S.T=Q.End;for(const auto& C:Q.Cues)if(C.T>S.Was&&C.T<=S.T)Happen(S,C,false);const uint8 Which=Scene;if(HasAuthority()){Since=0;Spare(3);}Stop(false);if(HasAuthority()){OnDone().Broadcast(F,Which,false);ForceNetUpdate();}return;}
 if(!Held)for(const auto& C:Q.Cues)if(C.T>S.Was&&C.T<=S.T)Happen(S,C,S.T-C.T>.5f);
 for(const auto& C:Q.Cuts)if(C.Kind==Cine::FScene::BackIn&&S.T>=C.T&&S.Placed.IsEmpty())SettleAll(S);
 if(S.Visual)S.KeepApart(D);for(auto& B:S.Bodies)S.Pose(*B,D);
 if(S.Visual){
  for(auto& H:S.Things)S.Carry(*H,D);
  if(!Held)for(const auto& V:Q.Voices)if(V.T>S.Was&&V.T<=S.T&&S.T-V.T<.4f)if(auto W=LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/Story/Voice/%s.%s"),*V.Id.ToString(),*V.Id.ToString()),nullptr,LOAD_NoWarn)){
   UAudioComponent* A=nullptr;const auto B=S.Body(V.Who);if(const auto From=Q.Sources.Find(V.Id))A=Sounding(S,W,S.At(*From),nullptr,NAME_None,2,1,900,5000);else if(B&&B->Rig)A=Sounding(S,W,FVector::ZeroVector,B->Mesh,B->Mesh->GetBoneName(B->Rig->Bone[SHead]),2,1);else if((A=UGameplayStatics::SpawnSound2D(this,W,1.7f))!=nullptr)Sounds.Add(A);if(A)S.Spoken.Add(V.Id,A);}
  if(!Held)for(auto& B:S.Bodies)for(float T:B->A->Shots)if(T>S.Was&&T<=S.T)if(auto G=AGunFX::Get(this)){const int32 g=LastAt(B->A->Guns,S.T);if(g>=0)if(auto M=B->Guns.Find(B->A->Guns[g].I)){const FTransform X=(*M)->GetComponentTransform();const int32 Tool=B->A->Guns[g].I;G->Fire(Tool,X.TransformPosition(FVector(Tool==2?17:Tool==4?30:52,0,3)),X.GetUnitAxis(EAxis::X),false,true);}}
  for(auto& L:S.Loops)if(const auto A=L.Key.Get();A&&S.T*10>L.Value){A->bAutoDestroy=true;A->FadeOut(.35f,0);L.Key=nullptr;}
  OnWires(S,D);Cine::Film(S,D);FSceneTest::Get().Aside(S);Lights(S,D);Gaff(S,D);Picture(S,Film,D);Develop(S,Film,D);if(Dark)S.Veil=1;if(!Held)FSceneTest::Get().Step(S);
 }
 S.Jumped=(First||Held)&&S.Visual;if(!Held){S.Was=FMath::Max(S.Was,S.T);if(First)S.Was=FMath::Max(S.Was,0.f);}
}
// ---------------------------------------------------------------- getting ready
bool ACinema::Warm(AField* S,uint8 Which){
 if(!S||Which>=SceneCount||!SceneAt(Which).Write)return true;auto C=Of(S);if(!C){if(!S->HasAuthority())return false;FActorSpawnParameters Q;Q.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;C=S->GetWorld()->SpawnActor<ACinema>(Q);if(!C)return false;}
 if(Hosting()||C->Warmed==Which||C->NextOne==Which)return true;auto N=MakeShared<Cine::FScene>();N->Field=S;N->World=S->GetWorld();N->Scene=Which;N->Leader=Fields;const auto& Entry=SceneAt(Which);if(const auto M=S->Marks.Find(Entry.Mark)){N->Base.P=M->P;N->Base.Yaw=M->Yaw;}
 for(auto& O:C->Early)if(auto M=Cast<USkeletalMeshComponent>(O.Get()))M->DestroyComponent();C->Early.Empty();
 Entry.Write(*N);C->Next=N;C->NextOne=Which;C->NextAt=0;C->Warmed=0;return true;
}
// One person, thing or sound at a time, so that it is not felt in play.
void ACinema::WarmOne(){
 const auto N=Next;if(!N)return;int32 i=NextAt++;
 if(i<N->People.Num()){
  const auto& A=*N->People[i];if(A.Id==TheBoss)return;auto M=NewObject<USkeletalMeshComponent>(this);M->SetupAttachment(GetRootComponent());M->SetVisibility(false);M->RegisterComponent();float Size;bool Real=false;if(A.Id<WhoCount)Dress(M,A.Id,Size,Real);else MakePerson(M,A.Body,FLinearColor::White);
  M->SetLightingChannels(true,false,true);M->SetComponentTickEnabled(false);M->PrecachePSOs();Sharpen(M,120);Early.Add(M);if(auto Q=M->GetSkeletalMeshAsset())Early.Add(Q);return;
 }
 i-=N->People.Num();
 if(i<N->Props.Num()){const auto& P=*N->Props[i];const FString Path=P.Mesh.StartsWith(TEXT("/"))?P.Mesh:TEXT("/Game/Night/Props/")+P.Mesh;if(auto Q=LoadObject<UStaticMesh>(nullptr,*(Path+TEXT(".")+FPaths::GetCleanFilename(Path)),nullptr,LOAD_NoWarn))Early.Add(Q);return;}
 i-=N->Props.Num();
 if(i<N->Voices.Num()){const FString Id=N->Voices[i].Id.ToString();if(auto W=LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/Story/Voice/%s.%s"),*Id,*Id),nullptr,LOAD_NoWarn))Early.Add(W);return;}
 i-=N->Voices.Num();
 if(i<N->Cues.Num()){const auto& C=N->Cues[i];if(C.Kind==Cine::FScene::CueSound||C.Kind==Cine::FScene::CueLoop)if(auto W=Heard(C.Name))Early.Add(W);return;}
 Warmed=NextOne;NextOne=0;Next.Reset();
}
// The infected of the running game are not in the picture: hidden, silent and held where they are. The dead stay lying.
void ACinema::Still(bool On){
 if(!On){for(auto& Q:Stilled)if(auto Z=Q.Get()){Z->SetActorHiddenInGame(false);Z->CustomTimeDilation=1;TInlineComponentArray<UAudioComponent*> A(Z);for(auto V:A)V->SetPaused(false);}Stilled.Empty();return;}
 for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->GetOwner()!=this&&!Z->ActorHasTag(CastTag)&&Z->Health>0&&!Z->IsHidden()&&!Stilled.Contains(*Z)){
  Stilled.Add(*Z);Z->SetActorHiddenInGame(true);Z->CustomTimeDilation=.0001f;TInlineComponentArray<UAudioComponent*> A(*Z);for(auto V:A)V->SetPaused(true);}
}
// Whether somebody or something of this scene could not be drawn yet.
bool ACinema::Waits() const{for(const auto& Seat:Seats)if(const auto R=Seat.Runner.Get();R&&!R->Bot&&!R->IsLocallyControlled()&&R->GetController()&&!Lost_(R)&&!Prepared.Contains(R))return true;return false;}
bool ACinema::Unready(bool Sharp) const{static float Late=-1;if(Late<0){Late=0;FParse::Value(FCommandLine::Get(),TEXT("SceneLate="),Late);}if(Late>0&&FPlatformTime::Seconds()-HeldFrom<Late)return true; // tests: a slow machine, and with -SceneMute one that never says it is ready
 if(!Now||!Now->Visual)return false;const auto Lacks=[](USceneComponent* C){const auto P=Cast<UPrimitiveComponent>(C);return P&&P->IsPSOPrecaching();};
 for(const auto& B:Now->Bodies)if(B->Mesh){if(Lacks(B->Mesh))return true;TArray<USceneComponent*> Worn;B->Mesh->GetChildrenComponents(true,Worn);for(auto C:Worn)if(Lacks(C))return true;for(const auto& G:B->Guns)if(Lacks(G.Value))return true;}
 for(const auto& H:Now->Things)if(Lacks(H->C))return true;if(!Sharp)return false;
 // and the coats and faces in full: whatever they wear has to be read from the disk first
 const auto Blurred=[](USceneComponent* C){const auto M=Cast<UMeshComponent>(C);if(!M)return false;TArray<UTexture*> All;M->GetUsedTextures(All,GetCachedScalabilityCVars().MaterialQualityLevel);for(const auto T:All)if(const auto Q=Cast<UTexture2D>(T);Q&&Q->IsStreamable()&&(Q->HasPendingInitOrStreaming()||!Q->IsFullyStreamedIn()))return true;return false;};
 for(const auto& B:Now->Bodies)if(Blurred(B->Mesh))return true;return false;
}
// ---------------------------------------------------------------- hooks
bool ACinema::Hides(const ARunner* R){const auto C=Of(R);return C&&C->Now&&C->Now->Visual;}
bool ACinema::Holds(ARunner* R,float D){
 if(const auto F=R->GetWorld()->GetGameState<AField>())if(R->Ours()){FSceneTest::Get().Go(R,F);FCrewTest::Get().Step(R,F);}
 const auto C=Of(R);if(!C||!C->Now)return false;const auto PC=Cast<APlayerController>(R->GetController());if(!PC)return true;
 if(const bool Page=R->Menu!=0;Page!=C->Paged){C->Paged=Page;if(R->GetNetMode()!=NM_Standalone&&(Page||R->HasAuthority()||C->HeldFrom<=0||C->Said))R->Use(Page?214:215,FRotator::ZeroRotator);} // a guest whose picture is not ready yet says "closed" together with "ready" (Tick): the server could not tell one from the other
 if(R->Menu!=0){C->Hold=-1;return false;} // the page has the keys. Alone the whole world stands still behind it, and the scene with it
 if(PC->WasInputKeyJustPressed(EKeys::Escape)||PC->WasInputKeyJustPressed(EKeys::Gamepad_Special_Right)){R->Menu=2;C->Hold=-1;C->Prompt=0;return true;}
 R->Immunity=FMath::Max(R->Immunity,1.f);const bool Down=PC->IsInputKeyDown(EKeys::SpaceBar)||PC->IsInputKeyDown(EKeys::Enter)||PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Right);
 if(PC->WasInputKeyJustPressed(EKeys::AnyKey))C->Prompt=3;C->Prompt=FMath::Max(0.f,C->Prompt-D);if(Down&&C->Hold>=0){if((C->Hold+=D)>.9f){C->Hold=-1;R->Use(SkipUse,FRotator::ZeroRotator);}}else if(!Down)C->Hold=0;
 return true;
}
bool ACinema::Hud(AHUD* H,UCanvas* C){
 const auto A=Of(H);if(!A||!C)return false;const float W=C->SizeX,T=C->SizeY;if(!A->Now){if(A->Black>0)H->DrawRect(FLinearColor(0,0,0,Soft(A->Black)),0,0,W,T);return A->Black>.5f;} // the display of the match comes with the picture, not before it
 const auto& S=*A->Now;const auto& Q=S.Sheet;
 const float Bar=Val(Q.BarKeys,S.T,0,&Cine::FScene::FKey::V)*FMath::Max(0.f,(T-W/2.39f)*.5f);if(Bar>0){H->DrawRect(FLinearColor::Black,0,0,W,Bar);H->DrawRect(FLinearColor::Black,0,T-Bar,W,Bar+1);}
 if(const float Dark_=FMath::Max(FMath::SmoothStep(0.f,1.f,S.Dip),S.Veil);Dark_>0)H->DrawRect(FLinearColor(0,0,0,Dark_),0,0,W,T); // the short dark on the way back into the eyes (Clear)
 const int32 f=LastAt(Q.Fades,S.T);if(f>=0){const float V=Val(Q.Fades,S.T,0,&Cine::FScene::FKey::V),White=Q.Fades[f].V>0||f==0?Q.Fades[f].W:Q.Fades[f-1].W;if(V>0)H->DrawRect(FLinearColor(White,White,White,V),0,0,W,T);}
 if(A->Paged)return true; // no words behind the page
 const auto Stays=[](const FVoice& V){return FMath::Max(V.Len+.3f,1.3f);}; // a word like "Hello?" has to be read too; the next line still takes over at once
 const FVoice* Now_=nullptr;for(const auto& V:Q.Voices)if(S.T>=V.T&&S.T<V.T+Stays(V))Now_=&V;
 FString Words;if(Now_){Words=Now_->Text;if(const auto P=Q.Splits.Find(Now_->Id))if(const int32 i=Words.Find(P->From);i>0)Words=S.T<Now_->T+P->At?Words.Left(i).TrimEnd():Words.Mid(i);}
 if(Now_)StoryHud::Subtitle(C,Now_->Who,Words,FMath::Clamp(FMath::Min((S.T-Now_->T)/.12f,(Now_->T+Stays(*Now_)-S.T)/.25f),0.f,1.f),FMath::Max(.90f,1-Bar/T*.35f));
 if(A->Prompt>0||A->Asking>0){
  static TStrongObjectPtr<UFont> Plain;if(!Plain.IsValid()){Plain.Reset(NewObject<UFont>(GetTransientPackage()));Plain->FontCacheType=EFontCacheType::Runtime;}
  const FString Text=A->Asking>0&&A->Asked>1?FString::Printf(TEXT("%d of %d want to skip. Hold SPACE"),A->Asking,A->Asked):FString(TEXT("Hold SPACE to skip"));const auto Type=Lit::Font(Lit::EFace::Bold,12*T/1080,10);const float Alpha=A->Asking>0?1.f:FMath::Clamp(A->Prompt,0.f,1.f),Wide=float(Lit::Measure(Text,Type).X);
  FCanvasTextItem Item(FVector2D(W*.97f-Wide,T*.035f),FText::FromString(Text),Type,FLinearColor(.9f,.88f,.82f,.85f*Alpha));Item.Font=Plain.Get();Item.BlendMode=SE_BLEND_Translucent;C->DrawItem(Item);if(A->Hold>0)H->DrawRect(FLinearColor(.9f,.88f,.82f,.9f),W*.97f-Wide,T*.062f,Wide*FMath::Min(1.f,A->Hold/.9f),2);}
 return true;
}
