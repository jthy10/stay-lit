// The campaign's own hands. The arms of every gun are part of its model and wear gloves; Fields and Tompkins are not soldiers.
// Their bare hands and jacket sleeves (Pipeline/Folk/arms.py) have the same bones, so they follow the gun's arms through every
// reload, shot and draw, and only the gloves are switched off. Without the models or their cloth the gloves stay.
static int32 SleeveSet(int32 Look){return Look==0||Look==3||Look==5?Look:2;} // the pistols and the Zappp share one set of bones
static void WearSleeves(ARunner* P,USkinnedMeshComponent* On,int32 Look){
 if(!P||!On||(P->Who!=1&&P->Who!=2))return;const TCHAR* Name=P->Who==1?TEXT("Fields"):TEXT("Tompkins");
 const FString Mesh=FString::Printf(TEXT("SK_Arms_%s%d"),Name,SleeveSet(Look)),Cloth=FString::Printf(TEXT("MI_Arms_%s"),Name),Plain=FString::Printf(TEXT("MI_%s_body"),Name);
 auto Skin=LoadObject<USkeletalMesh>(nullptr,*FString::Printf(TEXT("/Game/Night/Cast/Arms/%s.%s"),*Mesh,*Mesh),nullptr,LOAD_NoWarn);
 auto Look_=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Night/Cast/Arms/%s.%s"),*Cloth,*Cloth),nullptr,LOAD_NoWarn);if(!Look_)Look_=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Night/Cast/%s.%s"),*Plain,*Plain),nullptr,LOAD_NoWarn);
 const int32 Gloves=On->GetMaterialIndex(TEXT("gloves"));if(!Skin||!Look_||Gloves==INDEX_NONE){UE_LOG(LogTemp,Display,TEXT("SLEEVES none for %s (%d %d %d)"),*Mesh,Skin!=nullptr,Look_!=nullptr,Gloves);return;}
 auto S=NewObject<USkeletalMeshComponent>(P);S->SetupAttachment(On);S->ComponentTags.Add(TEXT("Sleeves"));S->SetSkeletalMeshAsset(Skin);S->SetCollisionEnabled(ECollisionEnabled::NoCollision);S->SetGenerateOverlapEvents(false);
 S->SetOnlyOwnerSee(true);S->SetCastShadow(false);S->SetLightingChannels(On->LightingChannels.bChannel0,On->LightingChannels.bChannel1,On->LightingChannels.bChannel2);S->bUseAttachParentBound=true;
 for(int32 i=0;i<S->GetNumMaterials();i++)S->SetMaterial(i,Look_);
 S->RegisterComponent();S->SetLeaderPoseComponent(On);S->SetVisibility(On->GetVisibleFlag());
 for(int32 L=0;L<On->GetNumLODs();L++)On->ShowMaterialSection(Gloves,INDEX_NONE,false,L);
 // The engine leaves out what still waits for its shaders, and at the start of a chapter the hands once stayed out until the gun was put
 // away and drawn again. So they are looked after until they have been drawn for a while.
 struct FMind{FTimerHandle T;double Born=0;int32 Good=0;bool Told=false;};auto Mind=MakeShared<FMind>();Mind->Born=FPlatformTime::Seconds();
 if(auto W=P->GetWorld();W&&W->GetNetMode()!=NM_DedicatedServer&&FApp::CanEverRender())W->GetTimerManager().SetTimer(Mind->T,FTimerDelegate::CreateWeakLambda(S,[S,Mind]{
  const double Age=FPlatformTime::Seconds()-Mind->Born;if(!S->GetVisibleFlag())return;
  if(S->GetSceneProxy()){if(++Mind->Good==1&&Mind->Told)UE_LOG(LogTemp,Display,TEXT("SLEEVES drawn after %.1fs"),Age);if(Mind->Good>20)S->GetWorld()->GetTimerManager().ClearTimer(Mind->T);return;}
  if(Age>.5&&!Mind->Told){Mind->Told=true;UE_LOG(LogTemp,Display,TEXT("SLEEVES not drawn yet, waiting for shaders %d"),S->IsPSOPrecaching());}
  if(!S->IsPSOPrecaching())S->MarkRenderStateDirty();}),.25f,true);
}
template<class F> static void EachSleeve(USceneComponent* On,F Do){if(On)for(auto C:TArray<TObjectPtr<USceneComponent>>(On->GetAttachChildren()))if(auto S=Cast<USkeletalMeshComponent>(C);S&&S->ComponentHasTag(TEXT("Sleeves")))Do(S);}
static void DropSleeves(USceneComponent* On){EachSleeve(On,[](USkeletalMeshComponent* S){S->DestroyComponent();});} // a component that goes leaves its children behind
static void SoakSleeves(USceneComponent* On,float Wet){EachSleeve(On,[Wet](USkeletalMeshComponent* S){for(int32 i=0;i<S->GetNumMaterials();i++)if(auto M=S->CreateDynamicMaterialInstance(i))M->SetScalarParameterValue(TEXT("Wet"),.7f*Wet);});}
