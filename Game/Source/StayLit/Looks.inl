// What the four graphics presets do. Cinematic and Melt my GPU trace rays: every lamp throws shadows and light goes round corners.
// Low and High run on cards that cannot. They used to run the same light on thinner rations, which cost a GTX 1060 23 ms a frame
// on either of them and shimmered. Now High takes its bounced light from fixed points in the room and Low from the sky and the
// lamps alone: nothing in either depends on what was on the screen a moment ago. The time that saves goes into sharper pictures
// and into real shadows from the lamps closest by. Every number can be tried without a build: -ExecCmds="r.Name value" wins over it.
struct FLean {const TCHAR* Name;float Low,High;};
static constexpr float Keep=-9999; // what the engine has, as on the two presets above
static const FLean Leans[]={
 // Bounced light: none on Low, from a grid of points on High.
 {TEXT("r.Lumen.DiffuseIndirect.Allow"),0,1},{TEXT("r.Lumen.FinalGatherMethod"),0,0},{TEXT("r.DistanceFieldAO"),0,1},{TEXT("r.AOQuality"),0,1},
 {TEXT("r.LumenScene.SurfaceCache.AtlasSize"),2048,2048},{TEXT("r.LumenScene.SurfaceCache.CardTexelDensityScale"),50,50},{TEXT("r.LumenScene.SurfaceCache.CardMinResolution"),2,2},{TEXT("r.LumenScene.SurfaceCache.CardMaxResolution"),256,256},
 {TEXT("r.LumenScene.SurfaceCache.CardClipSphereCulling.Radius"),2500,2500}, // the same cards whichever way one looks
 {TEXT("r.LumenScene.DirectLighting.MaxLightsPerTile"),4,4},{TEXT("r.LumenScene.DirectLighting.UpdateFactor"),128,128},{TEXT("r.LumenScene.Radiosity.UpdateFactor"),128,128},{TEXT("r.LumenScene.Radiosity.ProbeSpacing"),4,4},{TEXT("r.LumenScene.Radiosity.HemisphereProbeResolution"),3,3},
 {TEXT("r.Lumen.TraceMeshSDFs.Allow"),0,0},
 {TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO.DownsampleFactor"),1,1},{TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO.HorizonSearch.SliceCount"),1,1},{TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO.BentNormal"),0,0},{TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO.HorizonSearch.HZB"),1,1},{TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO.HorizonSearch.ForegroundSampleRejectPower"),1.5f,1.5f},{TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO.FoliageOcclusionStrength"),1,1},
 {TEXT("r.Lumen.TranslucencyVolume.GridPixelSize"),128,128},{TEXT("r.Lumen.TranslucencyVolume.TraceFromVolume"),0,0},{TEXT("r.Lumen.TranslucencyVolume.ShareRadianceCacheWithOpaque"),1,1},{TEXT("r.Lumen.TranslucencyVolume.SpatialFilter"),0,0},{TEXT("r.Lumen.TranslucencyVolume.RadianceCache.ProbeResolution"),8,8},{TEXT("r.Lumen.TranslucencyVolume.RadianceCache.GridResolution"),12,12},{TEXT("r.Lumen.TranslucencyVolume.RadianceCache.NumProbesToTraceBudget"),30,30},
 // Smoke and glass take their light from a coarser grid.
 {TEXT("r.TranslucencyLightingVolume.Dim"),32,32},{TEXT("r.TranslucencyLightingVolume.Blur"),0,0},
 // Putting small pictures together into a big one: the full treatment took 4.5 of the 23 ms.
 {TEXT("r.TSR.History.UpdateQuality"),1,1},{TEXT("r.TSR.RejectionAntiAliasingQuality"),1,1},{TEXT("r.TSR.ReprojectionField"),0,0},
 {TEXT("r.BloomQuality"),4,4},{TEXT("r.Bloom.ScreenPercentage"),35,35},
 // Shadow maps: room for the lamps close by, at half their size.
 {TEXT("r.Shadow.Virtual.MaxPhysicalPages"),1024,2048},{TEXT("r.Shadow.Virtual.ResolutionLodBiasLocal"),1,0},{TEXT("r.Shadow.Virtual.MarkCoarsePagesLocal"),2,2},{TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"),2,4},{TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayLocal"),2,3},
};
static void SetLeans(int32 Preset){
 static TMap<FName,float> Was;for(const auto& L:Leans){auto Var=IConsoleManager::Get().FindConsoleVariable(L.Name);if(!Var){UE_LOG(LogTemp,Warning,TEXT("LOOK no %s in this engine"),L.Name);continue;}
  float* Own=Was.Find(L.Name);if(!Own)Own=&Was.Add(L.Name,Var->GetFloat());const float Want=Preset==0?L.Low:Preset==1?L.High:Keep;PresentationCVar(L.Name,Want==Keep?*Own:Want);}
}
// What the card has to give. -Card=4096 in a test makes it a smaller one.
static FRHIMemoryStats CardMemory(){
 FRHIMemoryStats M;if(!GDynamicRHI)return M;RHIGetMemoryStats(M);
 static int32 Card=-1;if(Card<0){Card=0;if(FParse::Param(FCommandLine::Get(),TEXT("LitTest")))FParse::Value(FCommandLine::Get(),TEXT("Card="),Card);}
 if(Card>0){const uint64 All=uint64(Card)*1024*1024;M.AvailableLocal=All>M.UsedLocal?All-M.UsedLocal:0;M.BudgetLocal=All;}
 return M;
}
// Textures are the one thing that can shrink without a new preset: on Low, a card that runs full gives up a quarter of them at a time.
static float TextureShare=1;
static int32 TexturePool(int32 Preset){
 static int32 Card=-1;if(Card<0&&GDynamicRHI)Card=int32(CardMemory().BudgetLocal/(1024*1024)); // once, or a second program would change the picture
 static const int32 Pools[3][4]={{450,500,550,600},{800,1000,1200,1400},{1200,1800,2000,3200}}; // 2 GB, 4 GB, 6 GB and up; the largest town needs about 800
 return FMath::Max(300,FMath::RoundToInt(Pools[Card>3700||Card<=0?2:Card>2400?1:0][FMath::Clamp(Preset,0,3)]*TextureShare));
}
// A cutscene has few people in it, stands still and is looked at closely: there the time goes into the faces.
static bool Staged=false;
// With MegaLights every lamp can throw real shadows for a fixed cost. Lower presets keep
// the few authored shadow casters.
bool ARunner::SolidLamps() const{static int32 Force=-1;static bool Read=false;if(!Read){Read=true;FParse::Value(FCommandLine::Get(),TEXT("Lamps="),Force);}return Force>=0?Force!=0:GraphicsPreset>=2;}
void ARunner::ShadowLights(AField* S){
 if(!S)S=GetWorld()->GetGameState<AField>();if(!S)return;
 const bool All=SolidLamps();
 TInlineComponentArray<UPointLightComponent*> Lights(S);
 // Without ray tracing only a few get one: the lamps close by that a wall or a floor hides, since those are what would shine through it.
 // One in plain view gets none: its own fitting would throw a black disc as wide as a table on the ceiling. A lamp has to stay hidden for
 // two looks in a row before its shadows come on, so that nothing switches back and forth on a doorstep.
 // Under the open sky there is nothing for the fitting to darken, so lit.Lamps lets the nearest street lamps throw shadows in plain view too:
 // that is what sets people, benches and trees down on the ground.
 static int32 Told=-2,Show=-1;if(Told==-2){Told=-1;FParse::Value(FCommandLine::Get(),TEXT("Few="),Told);FParse::Value(FCommandLine::Get(),TEXT("Show="),Show);}
 const int32 Few=Told>=0?Told:(GraphicsPreset==0?3:5);static const auto Plain=IConsoleManager::Get().RegisterConsoleVariable(TEXT("lit.Lamps"),0,TEXT("street lamps in plain view that throw shadows on Low and High, about 1 ms each on a GTX 1060"));const int32 Seen=Show>=0?Show:Staged?0:Plain->GetInt(); /* a scene brings its own, SceneLight.inl */const double Reach=1300,Afar=1800;const FName Dark(TEXT("Hidden")),Sky(TEXT("OpenSky")),Roof(TEXT("UnderRoof")),Vessel(TEXT("Vessel"));
 const FVector From=Eye->GetComponentLocation();TArray<TPair<double,UPointLightComponent*>> Close,Open;
 if(!All&&Few+Seen>0)for(auto L:Lights){
  const FVector At=L->GetComponentLocation();const double G=FVector::Dist(At,From)*(L->CastShadows?.75:1);if(!L->IsVisible()||L->ComponentHasTag(Vessel)||(L->Intensity<=0&&!L->CastShadows)||L->AttenuationRadius<=150||G>=Afar){L->ComponentTags.Remove(Dark);continue;}
  FHitResult H;FCollisionQueryParams Skip(NAME_None,false,this);const FVector Way=(From-At).GetSafeNormal(); // stop short of the lamp: its own fitting does not hide it
  const bool Hid=GetWorld()->LineTraceSingleByObjectType(H,From,At+Way*FMath::Min(45.,FVector::Dist(At,From)*.5),FCollisionObjectQueryParams(ECC_WorldStatic),Skip)&&!(H.GetComponent()&&H.GetComponent()->ComponentHasTag(TEXT("Thin")));
  if(!Hid){L->ComponentTags.Remove(Dark);if(Seen<=0)continue;
   // Tall lamps only: a fire or a lantern near the ground throws a hard ring from the thing it stands in.
   if(!L->ComponentHasTag(Sky)&&!L->ComponentHasTag(Roof)){const FCollisionObjectQueryParams Fixed(ECC_WorldStatic);
    L->ComponentTags.Add(GetWorld()->LineTraceSingleByObjectType(H,At+FVector(0,0,70),At+FVector(0,0,900),Fixed,Skip)||GetWorld()->LineTraceSingleByObjectType(H,At-FVector(0,0,45),At-FVector(0,0,230),Fixed,Skip)?Roof:Sky);}
   if(L->ComponentHasTag(Sky))Open.Add({G,L});continue;}
  if(G>=Reach){L->ComponentTags.Remove(Dark);continue;}
  if(L->ComponentHasTag(Dark))Close.Add({G,L});else L->ComponentTags.Add(Dark);
 }
 Close.Sort([](const auto& A,const auto& B){return A.Key<B.Key;});if(Close.Num()>Few)Close.SetNum(Few);const int32 Behind=Close.Num();
 Open.Sort([](const auto& A,const auto& B){return A.Key<B.Key;});if(Open.Num()>Seen)Open.SetNum(Seen);Close.Append(Open);
 for(auto L:Lights){
  if(!L->ComponentHasTag(TEXT("Surveyed"))){L->ComponentTags.Add(TEXT("Surveyed"));if(L->CastShadows)L->ComponentTags.Add(TEXT("Shadowed"));}
  const bool Want=All||L->ComponentHasTag(TEXT("Shadowed"))||Close.ContainsByPredicate([L](const auto& Q){return Q.Value==L;});
  if(bool(L->CastShadows)!=Want)L->SetCastShadows(Want);
  L->SetCastVolumetricShadow(MakeArrayView(Close.GetData(),Behind).ContainsByPredicate([L](const auto& Q){return Q.Value==L;})); // or the fog in a cellar glows from the lamp in the street above
  Night::ContactShadow(L,Want&&!L->ComponentHasTag(TEXT("Grazing"))?14.f:0.f); // close under a ceiling the short screen trace darkens the half of it that lies towards the eye, with a hard edge at the lamp
 }
}
#include "RayLook.inl" // rays, lens and film stock on top of the presets
void ARunner::ApplyPresentation(){
 if(!BlackwoodPresentation)return;

 SetLeans(GraphicsPreset);
 PresentationCVar(TEXT("r.ScreenPercentage"),GraphicsPreset==0?67:GraphicsPreset==1?85:100);
 PresentationCVar(TEXT("r.DynamicRes.FrameTimeBudget"),16.f);
 PresentationCVar(TEXT("r.DynamicRes.MinScreenPercentage"),GraphicsPreset>=2?62:(GraphicsPreset?62:54)+(Staged?12:0));
 PresentationCVar(TEXT("r.DynamicRes.MaxScreenPercentage"),GraphicsPreset>=1?100:Staged?85:72);
 PresentationCVar(TEXT("r.DynamicRes.OperationMode"),GraphicsPreset==3?0:2);
 PresentationCVar(TEXT("r.RayTracing.Enable"),GraphicsPreset>=2?1:0);
 PresentationCVar(TEXT("r.Lumen.HardwareRayTracing"),GraphicsPreset>=2?1:0);
 PresentationCVar(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"),GraphicsPreset==0?32:GraphicsPreset==1?22:GraphicsPreset==2?16:8);
 PresentationCVar(TEXT("r.VolumetricFog.GridPixelSize"),GraphicsPreset==0?16:GraphicsPreset==1?10:GraphicsPreset==2?8:4);
 PresentationCVar(TEXT("r.VolumetricFog.GridSizeZ"),GraphicsPreset==0?48:GraphicsPreset==1?64:GraphicsPreset==2?80:128);
 PresentationCVar(TEXT("r.Lumen.Reflections.Allow"),GraphicsPreset==0?0:1);
 PresentationCVar(TEXT("r.Lumen.Reflections.DownsampleFactor"),GraphicsPreset>=2?1:2);
 PresentationCVar(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),GraphicsPreset==3?-1:GraphicsPreset==2?0:1);
 // The town's meshes cannot tell the streamer how large their textures lie on them, so it kept walls, ground and snow at a fraction of
 // their size: smeared surfaces with sharp things standing on them. What is in use is loaded in full, as far as the card has room.
 PresentationCVar(TEXT("r.Streaming.PoolSize"),TexturePool(GraphicsPreset));
 PresentationCVar(TEXT("r.Streaming.FullyLoadUsedTextures"),1); // the pool above still sets the limit
 PresentationCVar(TEXT("r.TSR.History.ScreenPercentage"),GraphicsPreset==3?200:100);
 // Soft shadow edges come from many rays per light; each preset spends what it can.
 PresentationCVar(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),GraphicsPreset==0?4:GraphicsPreset==3?12:8);
 PresentationCVar(TEXT("r.Shadow.Virtual.SMRT.RayCountLocal"),GraphicsPreset<2?4:GraphicsPreset==3?12:8);
 auto& PP=Eye->PostProcessSettings;
 PP.bOverride_bMegaLights=true;PP.bMegaLights=SolidLamps();
 // Without bounced light the corners need more shade than the engine gives them.
 PP.bOverride_AmbientOcclusionIntensity=PP.bOverride_AmbientOcclusionRadius=GraphicsPreset==0;PP.AmbientOcclusionIntensity=.85f;PP.AmbientOcclusionRadius=120;
 const bool Lens=(PostEffects&32)!=0,Graded=(PostEffects&8)!=0;
 PP.AutoExposureBias=-.8f;
 if(FParse::Param(FCommandLine::Get(),TEXT("LitTest"))){
  FParse::Value(FCommandLine::Get(),TEXT("ExposureBias="),PP.AutoExposureBias);
  FParse::Value(FCommandLine::Get(),TEXT("ExposureMin="),PP.AutoExposureMinBrightness);
  FParse::Value(FCommandLine::Get(),TEXT("ExposureMax="),PP.AutoExposureMaxBrightness);
 }
 // Physically based bloom: no threshold, so only light that is truly bright spreads.
 PP.bOverride_BloomMethod=true;PP.BloomMethod=BM_SOG;PP.bOverride_BloomThreshold=true;PP.BloomThreshold=-1;
 PP.BloomIntensity=PostEffects&1?.36f:0;
 // Reflections: Lumen from High up, from the screen alone on Low.
 PP.bOverride_ReflectionMethod=true;PP.ReflectionMethod=GraphicsPreset==0?EReflectionMethod::ScreenSpace:EReflectionMethod::Lumen;
 PP.bOverride_ScreenSpaceReflectionQuality=true;PP.ScreenSpaceReflectionQuality=35;PP.bOverride_ScreenSpaceReflectionMaxRoughness=true;PP.ScreenSpaceReflectionMaxRoughness=.45f;
 PP.bOverride_LumenReflectionQuality=true;PP.LumenReflectionQuality=GraphicsPreset==3?2.f:1.f;
 PP.bOverride_LumenMaxRoughnessToTraceReflections=true;PP.LumenMaxRoughnessToTraceReflections=GraphicsPreset==3?.6f:GraphicsPreset==2?.42f:.32f;
 PP.bOverride_LumenRayLightingMode=true;PP.LumenRayLightingMode=GraphicsPreset==3?ELumenRayLightingModeOverride::HitLightingForReflections:ELumenRayLightingModeOverride::SurfaceCache;
 // Local exposure holds detail in lamps and dark doorways within the same frame.
 PP.bOverride_LocalExposureHighlightContrastScale=true;PP.LocalExposureHighlightContrastScale=Graded?.80f:1.f;
 PP.bOverride_LocalExposureShadowContrastScale=true;PP.LocalExposureShadowContrastScale=Graded?.88f:1.f;
 PP.bOverride_LocalExposureDetailStrength=true;PP.LocalExposureDetailStrength=Graded?1.08f:1.f;
 PP.bOverride_DepthOfFieldFocalDistance=true;
 PP.DepthOfFieldFocalDistance=PostEffects&2?600.f:0.f;
 PP.bOverride_DepthOfFieldFstop=true;
 PP.DepthOfFieldFstop=5.6f;
 // Only what is far away goes soft. The gun is a hand's width from the lens and would turn to fog.
 PresentationCVar(TEXT("r.DOF.Kernel.MaxForegroundRadius"),0.f);
 PP.bOverride_MotionBlurAmount=true;
 // Per-pixel velocity, camera and objects alike, as from a 180 degree shutter at 30 frames.
 // The blur length follows real time, so it looks the same at any frame rate.
 PP.MotionBlurAmount=PostEffects&4?.6f:0.f;
 PP.bOverride_MotionBlurMax=true;PP.MotionBlurMax=4.f;
 PP.bOverride_MotionBlurTargetFPS=true;PP.MotionBlurTargetFPS=30;
 PP.bOverride_MotionBlurPerObjectSize=true;PP.MotionBlurPerObjectSize=0;
 PresentationCVar(TEXT("r.MotionBlurQuality"),PostEffects&4?(GraphicsPreset==0?2:GraphicsPreset==3?4:3):0);
 // Each district has its own grade: shadows lean one way, lamps and fire the other, and black is black.
 // Rockledge: teal shade against sodium light. Pinewood: slate shade against fire. Skybreak: clean, cold blue.
 // Harrow Street: the green of old tubes in the shade against tungsten.
 const auto Place=GetWorld()->GetGameState<AField>();const int32 Where=!Graded||!Place?-1:Place->District>=0?Place->District:Lit::Prefs().Map==TransitMap?LineOrder[0]:Lit::Prefs().Map;const bool Town=Where==6,Forest=Where==5,Snow=Where==3,Metro=Where==4;
 const FVector4 Even(1,1,1,1);
 PP.ColorSaturation=Graded?FVector4(1,1,1,Forest?.88:Snow?.90:Metro?.94:1.04):Even;
 PP.bOverride_ColorContrast=true;PP.ColorContrast=Graded?FVector4(1,1,1,Snow?1.10:Town?1.20:Metro?1.14:1.12):Even;
 PP.bOverride_ColorOffset=true;PP.ColorOffset=FVector4(0,0,0,0);
 PP.bOverride_ColorSaturationShadows=true;PP.ColorSaturationShadows=Graded?FVector4(1,1,1,.86):Even;
 PP.bOverride_ColorGainShadows=true;PP.ColorGainShadows=Town?FVector4(.80,1.02,1.12,.96):Forest?FVector4(.95,1.0,1.06,1):Snow?FVector4(.90,1.0,1.12,1):Metro?FVector4(.90,1.04,1.0,1):Even;
 PP.bOverride_ColorGainMidtones=true;PP.ColorGainMidtones=Town?FVector4(1.0,1.0,.99,1.02):Forest?FVector4(1.03,.99,.95,1.02):Snow?FVector4(.98,1.0,1.03,1.02):Metro?FVector4(1.0,1.01,.97,1.02):Even;
 PP.bOverride_ColorGainHighlights=true;PP.ColorGainHighlights=Town?FVector4(1.12,1.0,.86,1.06):Forest?FVector4(1.09,.99,.87,1):Snow?FVector4(1.02,1.0,.98,1):Metro?FVector4(1.07,1.0,.90,1.02):Even;
 PP.bOverride_ColorCorrectionShadowsMax=true;PP.ColorCorrectionShadowsMax=.10f;PP.bOverride_ColorCorrectionHighlightsMin=true;PP.ColorCorrectionHighlightsMin=.45f;
 PP.bOverride_FilmToe=true;PP.FilmToe=Graded?.56f:.55f;
 PP.FilmShoulder=Graded?.20f:.26f;
 PP.FilmGrainIntensity=0;PP.VignetteIntensity=0;
 PP.bOverride_LensFlareIntensity=true;PP.LensFlareIntensity=0;
 PP.bOverride_SceneFringeIntensity=true;PP.SceneFringeIntensity=0;
 if(!LensMaterial)if(auto Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/Bodycam/M_Lens.M_Lens"),nullptr,LOAD_NoWarn)){LensMaterial=UMaterialInstanceDynamic::Create(Base,this);PP.AddBlendable(LensMaterial,1);}
 LensWarp=Lens&&LensMaterial?.24f:0;
 if(LensMaterial){
  LensMaterial->SetScalarParameterValue(TEXT("Lens"),LensWarp);
  LensMaterial->SetScalarParameterValue(TEXT("Fringe"),Lens?.0009f:0);
  LensMaterial->SetScalarParameterValue(TEXT("Shade"),Lens?.62f:0);
  LensMaterial->SetScalarParameterValue(TEXT("Sharp"),Lens?Tune(TEXT("Sharp="),GraphicsPreset==0?.72f:GraphicsPreset==1?.64f:.55f):0); // a picture put together from fewer pixels is softer
  LensMaterial->SetScalarParameterValue(TEXT("Noise"),PostEffects&16?Tune(TEXT("Grain="),GraphicsPreset==0?.034f:GraphicsPreset==1?.042f:.052f):0);
 }
 LightPoll=0;
 UE_LOG(LogTemp,Display,TEXT("BLACKWOOD graphics preset %d, internal screen percentage %.0f, hardware ray tracing %d"),GraphicsPreset,IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"))->GetFloat(),IConsoleManager::Get().FindConsoleVariable(TEXT("r.Lumen.HardwareRayTracing"))->GetInt());
 RayLook(this,Staged);
}
// For trying things out in one run: -1 is what the game chooses.
static TAutoConsoleVariable<float> TrySky(TEXT("lit.Sky"),-1,TEXT("sky light, 1 is the engine's")),TryBounce(TEXT("lit.Bounce"),-1,TEXT("light thrown up by the ground, 1 is the game's")),TryLeak(TEXT("lit.Leak"),-1,TEXT("share of that light which High keeps close to the ground")),TrySharp(TEXT("lit.Sharp"),-1,TEXT("how much the lens sharpens"));
// Neither Low nor High knows that snow under a moon throws light back up, so whoever stood against it was a black cut-out.
// The lower half of the sky, which nobody sees, gets the colour of the ground: Low reads it directly, High through what its rays leave out.
static void GroundLight(ARunner* R,const AField* S){
 static TWeakObjectPtr<USkyLightComponent> Last;static FLinearColor Now(-1,0,0);static float Kept=-1;if(!S||!S->Air||!S->Air->Fill.IsValid())return;
 auto Fill=S->Air->Fill.Get();const bool Low=R->GraphicsPreset<2;const float K=TryBounce.GetValueOnGameThread();const int32 Where=S->District;
 const FLinearColor Want=!Low?FLinearColor::Black:(Where==3?FLinearColor(.20f,.27f,.34f):Where==5?FLinearColor(.050f,.032f,.020f):Where==4?FLinearColor::Black:FLinearColor(.010f,.013f,.018f))*(K>=0?K:1.f);
 if(Fill!=Last.Get()||!Want.Equals(Now,1e-5f)){Last=Fill;Now=Want;Fill->SetLowerHemisphereColor(Want);Fill->RecaptureSky();}
 const float L=TryLeak.GetValueOnGameThread(),Leak=R->GraphicsPreset!=1?0:L>=0?L:Where==3?.35f:.15f;
 if(Leak!=Kept){Kept=Leak;auto& PP=R->Eye->PostProcessSettings;PP.bOverride_LumenSkylightLeaking=PP.bOverride_LumenFullSkylightLeakingDistance=Leak>0;PP.LumenSkylightLeaking=Leak;PP.LumenFullSkylightLeakingDistance=300;}
}
static void StepLook(ARunner* R,float D){
 // Once more when a town is there: a guest asks for the settings before they hear where they are, and got the colours of the map chosen last.
 static int32 Seen=-2;const auto Place=R->GetWorld()->GetGameState<AField>();const int32 There=!Place||Place->District<0?-1:Place->Constructed==Place->District?Place->District:Seen;
 if(const bool On=ACinema::Busy(R);On!=Staged||There!=Seen){Staged=On;Seen=There;R->ApplyPresentation();}
 static float Worst=0,Next=0,Calm=0;static int32 Frames=0;static double From=FPlatformTime::Seconds();const float Real=FApp::GetDeltaTime();Worst=FMath::Max(Worst,Real);Frames++;Next-=Real;Calm-=Real;
 if(Next<=0){
  Next=2;const auto M=CardMemory();const auto Free=M.AvailableLocal/(1024*1024);
  if(R->GraphicsPreset==0&&M.BudgetLocal>0&&Free<256&&TextureShare>.4f&&Calm<=0){Calm=8;TextureShare*=.75f;PresentationCVar(TEXT("r.Streaming.PoolSize"),TexturePool(0));UE_LOG(LogTemp,Warning,TEXT("LOOK card is full: %llu MB free of %llu, textures down to %d MB"),Free,M.BudgetLocal/(1024*1024),TexturePool(0));}
  static const bool Tell=FParse::Param(FCommandLine::Get(),TEXT("LookLog"));
  if(Tell){const auto& T=IStreamingManager::Get().GetRenderAssetStreamingManager();const double Now=FPlatformTime::Seconds();UE_LOG(LogTemp,Display,TEXT("LOOK preset %d, card %llu MB free of %llu, textures want %lld of %lld MB, over %lld, still loading %d, %.0f fps, longest frame %.0f ms"),R->GraphicsPreset,Free,M.BudgetLocal/(1024*1024),T.GetRequiredPoolSize()>>20,T.GetPoolSize()>>20,T.GetMemoryOverBudget()>>20,T.GetNumWantingResources(),Frames/FMath::Max(.01,Now-From),Worst*1000);From=Now;}
  Worst=0;Frames=0;
 }
 // Light from the sky. High gets more of it: its grid of points keeps less than it should, and streets and stairs without a lamp went black.
 // Low has nothing that keeps the sky out of a building, so there it goes down as one steps inside, slowly enough not to be noticed.
 static float Sky=-1,Told=-1;const bool In=R->AcousticRoom>0;const float Try=TrySky.GetValueOnGameThread(),Want=Try>=0?Try:R->GraphicsPreset==0?(In?.6f:1.2f):R->GraphicsPreset==1?1.7f:1.f;
 Sky=Sky<0||R->GraphicsPreset>1?Want:FMath::FInterpConstantTo(Sky,Want,Real,.6f);
 if(FMath::Abs(Sky-Told)>.015f||(Sky==Want&&Told!=Want)){Told=Sky;PresentationCVar(TEXT("r.SkylightIntensityMultiplier"),Sky);}
 if((R->LightPoll-=D)>0)return;
 if(const float K=TrySharp.GetValueOnGameThread();K>=0&&R->LensMaterial)R->LensMaterial->SetScalarParameterValue(TEXT("Sharp"),K);
 R->LightPoll=.6f;R->ShadowLights();GroundLight(R,R->GetWorld()->GetGameState<AField>());
 // Rain streaks thinner than a pixel break into dots on a small picture: tell them how wide one is, a centimetre from the eye.
 const auto S=R->GetWorld()->GetGameState<AField>();const auto GVP=R->GetWorld()->GetGameViewport();FVector2D Size(1920,1080);if(GVP)GVP->GetViewportSize(Size);if(!S||!S->Air||Size.X<1)return;
 static const auto Share=IConsoleManager::Get().FindTConsoleVariableDataFloat(TEXT("r.ScreenPercentage"));
 const float Pixel=R->GraphicsPreset>2?0:2*FMath::Tan(FMath::DegreesToRadians(R->Eye->FieldOfView*.5f))/float(Size.X*FMath::Clamp(Share?Share->GetValueOnGameThread():100.f,50.f,100.f)*.01);
 for(auto& W:S->Air->Falls)if(auto M=W.Get())M->SetScalarParameterValue(TEXT("Pixel"),Pixel*.8f);
}
