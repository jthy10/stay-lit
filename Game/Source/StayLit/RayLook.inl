// What rays and lens add on top of a graphics preset. Included by Looks.inl, called last in ApplyPresentation.
// In play the top two presets can have mirrors that show what is really there, people included. A cutscene stands still and has few people in it,
// so it may take 30 pictures a second and spends the time on shadows, skin and lens; a film that is recorded may take as long as it likes.
// Without a card that traces rays the first parts fall away by themselves, and Low and High keep what quality measured for them.
namespace RayUse {
enum ERayPart:int32 {RayMirrors=1,RayLamps=2,RayGlass=4,RayCorners=8,RaySkin=16,RayLens=32,RayHistory=64,RayEdges=256,RayPace=512,RayTraced=RayMirrors|RayLamps|RayGlass|RayCorners,RayEvery=895};
enum class ERay:uint8 {Play,Scene,Film};
struct FRayRow {const TCHAR* Name;int32 Part;bool Theirs;float Cinematic,Melt,Staged,Filmed;}; // Theirs: the preset writes it too, each time, so there is nothing to give back
static const FRayRow Rows[]={
 // What is seen in a mirror is lit where the ray lands. Hard shadows in there are enough in play and have less grain.
 {TEXT("r.Lumen.HardwareRayTracing.HitLighting.ShadowMode"),RayMirrors,false,1,2,2,2},
 // Lamps: one pixel in four is traced in play, every second one in a scene, all of them in a film. Hair, leaves and wire throw the shadow they are drawn with, not that of the whole card.
 {TEXT("r.MegaLights.DownsampleMode"),RayLamps,false,Keep,1,1,0},{TEXT("r.MegaLights.HardwareRayTracing.EvaluateMaterialMode"),RayLamps,false,Keep,1,1,1},
 // Where a hand meets the phone or a collar the neck: rays instead of what happens to be on the screen.
 {TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO.HardwareRayTracing"),RayCorners,false,Keep,Keep,1,1},{TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"),RayCorners,true,Keep,Keep,8,8},
 // Light under the skin at full size, or a close face loses its pores.
 {TEXT("r.SSS.HalfRes"),RaySkin,false,Keep,Keep,0,0},{TEXT("r.SSS.Quality"),RaySkin,false,Keep,Keep,1,1},
 // The blur of a real lens: round discs, also where things are only a little out of focus.
 {TEXT("r.DOF.Gather.EnableBokehSettings"),RayLens,false,Keep,Keep,1,1},{TEXT("r.DOF.Gather.RingCount"),RayLens,false,Keep,Keep,5,5},{TEXT("r.DOF.Recombine.EnableBokehSettings"),RayLens,false,Keep,Keep,1,1},{TEXT("r.DOF.Recombine.Quality"),RayLens,false,Keep,Keep,2,2},
 {TEXT("r.Bloom.ScreenPercentage"),RayLens,true,Keep,Keep,50,100},
 // The picture is kept at twice its size between frames and with enough steps for dark walls.
 {TEXT("r.TSR.History.ScreenPercentage"),RayHistory,true,Keep,Keep,200,200},{TEXT("r.TSR.History.R11G11B10"),RayHistory,false,Keep,Keep,0,0},{TEXT("r.TSR.RejectionAntiAliasingQuality"),RayHistory,true,Keep,Keep,3,3},
 // Shadow maps, for the moon and for cards without rays.
 {TEXT("r.Shadow.Virtual.SMRT.RayCountLocal"),RayEdges,true,Keep,Keep,Keep,16},{TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayLocal"),RayEdges,true,Keep,Keep,Keep,8},{TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),RayEdges,true,Keep,Keep,Keep,16},{TEXT("r.Shadow.Virtual.ResolutionLodBiasLocal"),RayEdges,true,Keep,Keep,Keep,-1},
 // 30 pictures a second in a scene, and no smaller picture than four fifths to get there.
 {TEXT("r.DynamicRes.FrameTimeBudget"),RayPace,true,Keep,Keep,32,Keep},{TEXT("r.DynamicRes.MinScreenPercentage"),RayPace,true,Keep,Keep,80,Keep},
};
static int32 Asked=-1; // lit.Ray: what is allowed, to hold two pictures of one moment against each other. Nothing said: what the two lines below name
static constexpr int32 Proven=0; // parts that have shown in pictures and frame times that they may run in play
static constexpr int32 Approved=0; // the same for cutscenes and films; RayEvery once the pictures of s08 are approved
static constexpr bool OneQueue=true; // Lumen next to the shadow maps on the card's second queue is where the picture of 31 December hung, so it waits its turn. Back to false only if that costs more than a twentieth of the frame
static bool Filming(){static const bool On=[]{FString F;return FParse::Value(FCommandLine::Get(),TEXT("Film="),F);}();return On;}
static bool Hotel(const ARunner* R){const auto S=R->GetWorld()->GetGameState<AField>();return (S&&S->District>=0?S->District:Lit::Prefs().Map)==Story::HotelMap;}
static bool Traces(){static const auto On=IConsoleManager::Get().FindConsoleVariable(TEXT("r.RayTracing.Enable"));return GRHISupportsRayTracing&&GRHISupportsRayTracingShaders&&On&&On->GetInt()>0;}
}
#if !UE_BUILD_SHIPPING
// -RayTest="p3|0|shot|895|shot|p2|0|shot|lights" in a scene: holds it two seconds after it began and goes through the list. A number is lit.Ray, p and a number the preset,
// shot lets the light settle, takes a picture and writes down what it cost; lights writes down every lamp that reaches the middle of the picture, for there is room for sixteen shadows in one spot; anything else goes to the console. How long a start takes does not matter, and one start shows everything.
static void RayLights(APlayerController* PC){
 FVector P;FRotator Q;PC->GetPlayerViewPoint(P,Q);FHitResult Hit;const FVector End=P+Q.Vector()*600;FCollisionQueryParams How;How.bTraceComplex=true;const FVector At=PC->GetWorld()->LineTraceSingleByChannel(Hit,P,End,ECC_Visibility,How)?Hit.ImpactPoint:P+Q.Vector()*150;
 int32 All=0,Dark=0;for(TObjectIterator<ULocalLightComponent> L;L;++L)if(L->GetWorld()==PC->GetWorld()&&L->IsVisible()&&L->Intensity>0&&L->AttenuationRadius>FVector::Dist(L->GetComponentLocation(),At)){All++;Dark+=L->CastShadows;
  UE_LOG(LogTemp,Display,TEXT("RAYS light %s of %s, shadow %d, intensity %.0f, radius %.0f, away %.0f"),*L->GetName(),*GetNameSafe(L->GetOwner()),int32(L->CastShadows),L->Intensity,L->AttenuationRadius,FVector::Dist(L->GetComponentLocation(),At));}
 UE_LOG(LogTemp,Display,TEXT("RAYS %d lights reach %s, %d of them with a shadow"),All,*At.ToCompactString(),Dark);
}
static void RayTest(ARunner* R){
 static bool Begun=false;FString Plan;if(Begun||!FParse::Value(FCommandLine::Get(),TEXT("RayTest="),Plan,false))return;Begun=true;
 struct FRun {TWeakObjectPtr<ARunner> R;TArray<FString> Steps;int32 At=0,Part=0;double Next=0;};auto T=MakeShared<FRun>();T->R=R;Plan.TrimQuotes().ParseIntoArray(T->Steps,TEXT("|"));T->Next=FPlatformTime::Seconds()+2;
 float Settle=6;FParse::Value(FCommandLine::Get(),TEXT("RaySettle="),Settle);
 FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([T,Settle](float){
  auto P=T->R.Get();auto PC=P?Cast<APlayerController>(P->GetController()):nullptr;const double Now=FPlatformTime::Seconds();if(!PC)return false;if(Now<T->Next)return true;
  if(!T->Part&&!T->At)UGameplayStatics::SetGlobalTimeDilation(P,.001f);
  if(!T->Steps.IsValidIndex(T->At)){UE_LOG(LogTemp,Display,TEXT("RAYS test done"));FPlatformMisc::RequestExit(false);return false;}
  const FString& S=T->Steps[T->At];
  if(S==TEXT("shot")){static const float Waits[]={0,.7f,1.3f};if(T->Part==0)T->Next=Now+Settle;else{PC->ConsoleCommand(T->Part==1?TEXT("shot"):TEXT("profilegpu"));T->Next=Now+Waits[T->Part];}if(++T->Part>2){T->Part=0;T->At++;}return true;}
  UE_LOG(LogTemp,Display,TEXT("RAYS test %s"),*S);T->At++;
  if(S==TEXT("lights"))RayLights(PC);else if(S.IsNumeric()){RayUse::Asked=FCString::Atoi(*S);P->ApplyPresentation();}else if(S.Len()==2&&S[0]=='p'){P->GraphicsPreset=S[1]-'0';P->ApplyPresentation();}else PC->ConsoleCommand(S);
  return true;}),.05f);
}
#endif
static void RayLook(ARunner* R,bool InScene){
 using namespace RayUse;
#if !UE_BUILD_SHIPPING
 if(InScene)RayTest(R);
#endif
 const ERay Use=InScene?(RayUse::Filming()?ERay::Film:ERay::Scene):ERay::Play;const int32 Preset=R->GraphicsPreset;const bool Rich=Preset>=2;
 const int32 May=RayUse::Asked>=0?RayUse::Asked:Use==ERay::Play?Proven:Approved;int32 Parts=May;if(!Rich||!RayUse::Traces())Parts=0; // on a card without rays lens, skin and history cost time and nobody could tell the pictures apart
 // The rows run on every preset, so that each gives back what a scene took.
 static TMap<FName,float> Was;
 for(const auto& Q:RayUse::Rows){
  auto Var=IConsoleManager::Get().FindConsoleVariable(Q.Name);if(!Var){static TSet<FName> Told;bool Known=false;Told.Add(Q.Name,&Known);if(!Known)UE_LOG(LogTemp,Warning,TEXT("RAYS no %s in this engine"),Q.Name);continue;}
  const float Want=!(Parts&Q.Part)?Keep:Use==ERay::Film?Q.Filmed:Use==ERay::Scene?Q.Staged:Preset==3?Q.Melt:Q.Cinematic;
  if(Q.Theirs){if(Want!=Keep)PresentationCVar(Q.Name,Want);continue;}
  float* Own=Was.Find(Q.Name);if(!Own)Own=&Was.Add(Q.Name,Var->GetFloat());PresentationCVar(Q.Name,Want==Keep?*Own:Want);
 }
 if(OneQueue&&Rich)PresentationCVar(TEXT("r.Lumen.AsyncCompute"),0);
 auto& PP=R->Eye->PostProcessSettings;const bool Close=Use!=ERay::Play;
 PP.bOverride_LumenMaxReflectionBounces=PP.bOverride_LumenMaxRefractionBounces=(Parts&RayMirrors)!=0;
 if(Parts&RayMirrors){
  // Without this the mirrors show the room as coarse patches and nobody in it.
  PP.LumenRayLightingMode=Use==ERay::Film?ELumenRayLightingModeOverride::HitLighting:ELumenRayLightingModeOverride::HitLightingForReflections;
  PP.LumenMaxRoughnessToTraceReflections=Use==ERay::Film?.8f:Close||Preset==3?.6f:.45f;PP.LumenReflectionQuality=Close||Preset==3?2.f:1.f;
  PP.LumenMaxReflectionBounces=Use==ERay::Film?2:1;PP.LumenMaxRefractionBounces=Use==ERay::Film?2:0; // a mirror in a mirror is another shader, and the card needs most of a minute to make it
 }else if(Preset==3&&(Close||Hotel(R))){
  // Scenes and the tower are new, and mirrors lit where the ray lands have not run there for long: they get those of the preset below. The four towns keep theirs.
  PP.LumenRayLightingMode=ELumenRayLightingModeOverride::SurfaceCache;PP.LumenMaxRoughnessToTraceReflections=.42f;PP.LumenReflectionQuality=1;
 }
 PP.bOverride_LumenFrontLayerTranslucencyReflections=true;PP.LumenFrontLayerTranslucencyReflections=(Parts&RayGlass)!=0; // panes and bottles mirror the room
 PP.bOverride_LumenFinalGatherQuality=PP.bOverride_LumenSceneDetail=(Parts&RayCorners)&&Close;PP.LumenFinalGatherQuality=Use==ERay::Film?4.f:2.f;PP.LumenSceneDetail=2;
 // Bright things spread as they do in glass: a small hard core and long faint rays.
 const bool Spread=Close&&(Parts&RayLens);PP.BloomMethod=Spread?BM_FFT:BM_SOG;PP.bOverride_BloomConvolutionScatterDispersion=PP.bOverride_BloomConvolutionIntensity=Spread;PP.BloomConvolutionScatterDispersion=1;PP.BloomConvolutionIntensity=.6f;
 // A shutter that is open half the time, 180 degrees, at 30 pictures a second: always in scenes, whose camera takes its blur from here.
 if(PP.MotionBlurAmount>0&&(Close||(May&RayLens)))PP.MotionBlurAmount=.5f;
 UE_LOG(LogTemp,Display,TEXT("RAYS %s, preset %d, traced %d, parts %d"),Use==ERay::Film?TEXT("film"):Use==ERay::Scene?TEXT("scene"):TEXT("play"),Preset,int32(RayUse::Traces()),Parts);
}
#if !UE_BUILD_SHIPPING
// lit.Ray 895 is the whole look, 0 the one before it, 894 the whole look without its mirrors, alone: what the game chooses.
static FAutoConsoleCommandWithWorldAndArgs TryRays(TEXT("lit.Ray"),TEXT("parts of the look: 1 mirrors, 2 lamps, 4 glass, 8 corners, 16 skin, 32 lens, 64 history, 256 shadow edges, 512 pace"),FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& V,UWorld* W){
 RayUse::Asked=V.Num()?FCString::Atoi(*V[0]):-1;if(auto PC=W?W->GetFirstPlayerController():nullptr)if(auto R=Cast<ARunner>(PC->GetPawn()))R->ApplyPresentation();}));
#endif
