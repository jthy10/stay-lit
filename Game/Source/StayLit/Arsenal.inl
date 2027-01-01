// First-person weapons: one skinned set for each gun, both arms included, with every motion in a
// single animation. The game decides where in that animation to be, so hands, magazine and sound
// keep the same clock. Built by Pipeline/Guns/viewmodels.py; frames below count 24 a second.
struct FArmSet {FVector Hip,Aim;float Wide;FVector End,Port;int32 Lower,Drop;};
static const FArmSet& ArmSet(int32 Tool){ // hip and aimed place, lens the gun is drawn with, muzzle, ejection port, first frame and length of the lowering move
 static const FArmSet Sets[]={
  {{53,14.7,-21.2},{53,14.7,-21.2},95,{},{},100,6},{{53,17.2,-24.9},{53,17.2,-24.9},95,{},{},0,0},
  {{36,4.6,-6.6},{34,0,-5.8},80,{9.8,0,3.9},{.9,1.4,4.6},120,9},
  {{32,5.6,-8.9},{19,0,-7.85},80,{67,0,3.9},{10,1.8,4.4},71,8},
  {{33,5.2,-7.9},{31,0,-10.1},80,{23,0,4.75},{},120,9},
  {{33,5.6,-10.2},{21,0,-10.42},80,{49,0,5.7},{7,2,5.9},108,6}};
 // The other starting pistols: Marksman, Snap and Night watch, with its silencer.
 static const FArmSet Sidearms[]={
  {{36,4.6,-6.6},{34,0,-6.4},80,{16.4,0,4.1},{1.2,1.5,4.3},120,9},{{36,4.6,-6.6},{34,0,-5.25},80,{6.5,0,3.8},{-.5,1.4,4.4},120,9},{{36,4.6,-6.6},{34,0,-6.05},80,{29.9,0,4.4},{1.5,1.5,5},120,9}};
 if(Tool>20&&Tool<24)return Sidearms[Tool-21];
 return Sets[FMath::Clamp(Tool,0,5)];
}
// When the magazine leaves, when it seats, and when the bolt or slide goes home, as parts of the whole reload.
static void ReloadMarks(int32 Tool,bool Empty,float& Out,float& In,float& Bolt){
 if(Tool==5){Out=Empty?.21f:.25f;In=Empty?.53f:.60f;Bolt=.76f;}
 else{const bool Slide=Empty&&Tool==2;Out=Slide?.20f:.22f;In=Slide?.71f:.75f;Bolt=.78f;}
}
bool ARunner::BuildArms(){
 Arms=nullptr;Tubes=nullptr;const FString Name=FString::Printf(TEXT("SK_View%d"),GunLook());
 auto Skin=LoadObject<USkeletalMesh>(nullptr,*FString::Printf(TEXT("/Game/Night/Guns/View/%s.%s"),*Name,*Name),nullptr,LOAD_NoWarn);
 auto Moves=LoadObject<UAnimSequence>(nullptr,*FString::Printf(TEXT("/Game/Night/Guns/View/%s_Anim.%s_Anim"),*Name,*Name),nullptr,LOAD_NoWarn);
 if(!Skin||!Moves)return false;
 Arms=Part<USkeletalMeshComponent>(View);Arms->SetSkeletalMeshAsset(Skin);Arms->SetCollisionEnabled(ECollisionEnabled::NoCollision);Arms->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;Arms->SetBoundsScale(4);
 Arms->SetAnimationMode(EAnimationMode::AnimationSingleNode);Arms->SetAnimation(Moves);Arms->SetPlayRate(0);Arms->Play(false);Arms->SetPosition(0,false);
 // The pickaxe is built by the game; this puts the glove around its grip.
 if(Tool==0)Arms->SetRelativeLocationAndRotation(FVector(-3.8743,-.7147,4.2073),FQuat(-.5484722,.3263925,.0473962,.7683748));
 if(Tool==4){const int32 i=Arms->GetMaterialIndex(TEXT("checker"));if(i!=INDEX_NONE)Tubes=Arms->CreateDynamicMaterialInstance(i);}
 if(Tool==3)Arms->HideBoneByName(TEXT("slug"),PBO_None);
 for(int32 i=0;i<Who;i++)Arms->ComponentTags.Add(TEXT("Who"));WearSleeves(this,Arms,GunLook()); // as many tags as the number of the person: another one, and the arms are built again
 DrawClock=0;StockAway=false;ShellShown=false;LoadTail=9;WasLoading=false;return true;
}
void ARunner::PoseArms(float T,float D){
 if(!Arms)return;const bool Loading=ReloadTime>0;const auto& Set=ArmSet(GunLook());DrawClock+=D;float F=0;
 const float Shot=SinceShot*24;
 if(Loading){
  if(!WasLoading)FirstShell=true;else if(T<LastLoad-.3f)FirstShell=false;LastLoad=T;LoadTail=0;DrawClock=9;
  if(Tool==5)F=ReloadEmpty?55+53*T:7+48*T;
  else if(Tool==3)F=FirstShell?28+24*T:T<.364f?52+8*T/.364f:38+14*(T-.364f)/.636f;
  else if(Tool==2&&ReloadEmpty)F=79+41*T;
  else F=T<.8f?11+33*T/.8f:112+8*(T-.8f)/.2f;
 }else{
  LoadTail+=D;
  if(Tool==3){
   static const float When[]={0,.10f,.17f,.30f,.35f,.50f,.62f},Frame[]={0,4,14,16.2f,20,24,28};
   if(PumpClock>=0&&PumpClock<.62f){int32 i=0;while(i<5&&PumpClock>When[i+1])i++;F=FMath::Lerp(Frame[i],Frame[i+1],(PumpClock-When[i])/(When[i+1]-When[i]));}
   else if(LoadTail<.38f)F=52+18*LoadTail/.38f;
  }else if(Tool==5&&Shot<5)F=Shot;
  else if(Tool==2){if(Predicted<=0)F=68+FMath::Min(Shot,11.f);else if(Shot<11)F=Shot;}
  if(F==0&&DrawClock<.26f)F=Set.Lower+Set.Drop*(1-DrawClock/.26f);
 }
 WasLoading=Loading;Arms->SetPosition(F/24,false);
 // Up close the stock and the charging handle are beside your cheek, not in front of the sight.
 if(Tool==5&&(Zoom>.45f)!=StockAway){StockAway=!StockAway;for(const TCHAR* B:{TEXT("stock"),TEXT("handle"),TEXT("handle2")})if(StockAway)Arms->HideBoneByName(B,PBO_None);else Arms->UnHideBoneByName(B);}
 if(Tool==3){const bool See=Loading&&F>=37&&F<46;if(See!=ShellShown){ShellShown=See;if(See)Arms->UnHideBoneByName(TEXT("slug"));else Arms->HideBoneByName(TEXT("slug"),PBO_None);}}
}
// ---- ray gun heat. The server owns it and it runs whether or not the gun is in hand, so putting the gun away gains nothing.
static constexpr float HeatShot=.055f,HeatLock=2.6f;
void ARunner::HeatStep(float D){
 SinceHeat+=D;if(Burnt>0){Burnt=FMath::Max(0.f,Burnt-D);Heat=Burnt/HeatLock;}else if(Heat>0&&SinceHeat>.3f)Heat=FMath::Max(0.f,Heat-.5f*D);
}
void ARunner::AddHeat(){
 SinceHeat=0;Heat+=HeatShot;if(Heat<.999f)return;
 Heat=1;Burnt=HeatLock;Life=FMath::Min(Life,FMath::Max(1,Life-4));Recovery=0;ForceNetUpdate();if(GetController())Feat(Lit::NBurn,0,0); // a burnt hand, never a death
}
void ARunner::ShowHeat(float D){
 if(Hosting())return;const bool Mine=Ours(),Locked=Burnt>0;HotSeen=Mine&&SinceShot<.25f&&!Locked?FMath::Max(HotSeen,Heat):FMath::FInterpTo(HotSeen,Heat,D,9);
 const bool Out=Tool==4&&Life>0;auto M=Mine?Tubes.Get():CarryTubes.Get();if(Out&&M){M->SetScalarParameterValue(TEXT("Heat"),FMath::Clamp(HotSeen,0.f,1.f));M->SetScalarParameterValue(TEXT("Charge"),Mine?FMath::Exp(-SinceShot*9):0);}
 if(Locked!=WasBurnt){WasBurnt=Locked;if(Locked&&Out)if(auto F=AGunFX::Get(this)){
  if(Mine){F->Cue(TEXT("RayBurn"),.95f);Trauma=1;Back.Speed-=60;Rise.Speed+=130;Roll.Speed-=120;}else F->At(TEXT("RayBurn"),GetActorLocation()+FVector(0,0,40),.9f,1,1);}}
 if(Locked&&Out&&(SteamClock-=D)<=0){SteamClock=.05f;const USceneComponent* Gun=Mine?View.Get():Carry.Get();if(Gun)if(auto F=AGunFX::Get(this)){const FTransform At=Gun->GetComponentTransform();const float Side=FMath::RandBool()?1:-1;F->Steam(At.TransformPosition(FVector(FMath::FRandRange(-8.f,-3.f),2.6*Side,7.5)),(At.GetUnitAxis(EAxis::Z)+At.GetUnitAxis(EAxis::Y)*.7*Side).GetSafeNormal(),Burnt/HeatLock);}}
}
