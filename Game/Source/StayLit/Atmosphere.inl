// The living part of a district: weather that follows whoever is watching, lights that fail,
// things that swing, and a soundscape of beds, sources and distant events.
static USoundBase* MapSound(const FString& Name){return LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/Maps/Audio/%s.%s"),*Name,*Name),nullptr,LOAD_NoWarn);}
// The first of two recordings that is there, asked for once.
static const TCHAR* MapHas(const TCHAR* Name,const TCHAR* Else){static TMap<FName,bool> Known;const FName Key(Name);const bool* Was=Known.Find(Key);if(Was)return *Was?Name:Else;const bool There=MapSound(Name)!=nullptr;Known.Add(Key,There);UE_LOG(LogTemp,Display,TEXT("MAP sound %s: %s"),Name,There?TEXT("there"):Else);return There?Name:Else;}
void FAtmosphere::Tick(AField* Field,APawn* Viewer,float D){
 auto World=Field->GetWorld();Clock+=D;const int Map=Field->District;const FVector Eye=Watch.Get(Viewer->GetPawnViewLocation()),Feet=Watch.IsSet()?Eye-FVector(0,0,140):Viewer->GetActorLocation()-FVector(0,0,90);
 const auto Runner=Cast<ARunner>(Viewer);const float Loud=(Runner?Runner->RainLevel/50.f:1.f)*Quieter;
 if((Poll-=D)<=0){
  Poll=.2f;Below=Feet.Z<-140||Map==4;FCollisionQueryParams Skip(NAME_None,false,Viewer);FHitResult H;int Hits=0;bool Roof=false;
  for(int i=0;i<5;i++){const FVector Way=i?FVector(i==1?.8:i==2?-.8:0,i==3?.8:i==4?-.8:0,1):FVector(0,0,1);if(World->LineTraceSingleByObjectType(H,Eye,Eye+Way*650,FCollisionObjectQueryParams(ECC_WorldStatic),Skip)){Hits++;Roof|=!i;}}
  if(Shelter.Num()&&Eye.Z<300){int Dry=0;for(int i=0;i<5;i++)if(Shelter.Contains(Square(Eye.X+(i==1?150:i==2?-150:0),Eye.Y+(i==3?150:i==4?-150:0)))){Dry++;Roof|=!i;}Hits=FMath::Max(Hits,Dry);}
  CoverGoal=Below?1:Hits/5.f;
  if(Falling.IsValid()){
   const bool Rain=Rainy(Map);Falling->SetVisibility(!(Roof&&Hits>2)&&!Below,true);
   Falling->SetWorldLocation(Rain?FVector(FMath::GridSnap(Eye.X,400.),FMath::GridSnap(Eye.Y,400.),Feet.Z>140?Feet.Z+2:2.8):FVector(Eye.X,Eye.Y,Feet.Z-60));
  }
  const auto Near=[&](const FVector& P,double R){return FVector::DistSquared(P,Eye)<R*R;};
  if(Loud>0)for(auto& S:Sources){
   if((S.Next-=.2f)>0)continue;const bool Bell=S.Kind==FAtmosphere::Bell;if(!Near(S.P,Bell?7000:1700)){S.Next=FMath::FRandRange(.2f,1.4f);continue;}
   static const TCHAR* Names[]={TEXT("Drip%d"),TEXT("Creak%d"),TEXT("Wood%d"),TEXT("Buzz"),TEXT("Flies"),TEXT("Radio%d"),TEXT("Bell"),TEXT("Ping%d"),TEXT("Embers")};static const int Takes[]={4,3,3,0,0,2,0,2,0};
   static const float Gap0[]={.7f,5,6,0,0,14,24,9,0},Gap1[]={3.4f,16,19,0,0,34,60,20,0},Level[]={.30f,.34f,.36f,.13f,.24f,.32f,.5f,.4f,.34f};
   const FString Name=Takes[S.Kind]?FString::Printf(TEXT("%s%d"),*FString(Names[S.Kind]).LeftChop(2),FMath::RandRange(0,Takes[S.Kind]-1)):FString(Names[S.Kind]);auto Wave=MapSound(Name);if(!Wave){S.Next=1e9f;continue;}
   const bool Loop=Gap1[S.Kind]<=0;
   // Beds are looping recordings, so each visit plays a short stretch and fades.
   auto C=UGameplayStatics::SpawnSoundAtLocation(Field,Wave,S.P,FRotator::ZeroRotator,Level[S.Kind]*FMath::Min(Loud,1.6f),FMath::FRandRange(.9f,1.1f),0,Spatial(Field,Bell?6500:1500));
   if(C&&Loop){C->FadeIn(.3f,1);C->FadeOut(6.4f,0);S.Next=5.6f;}else S.Next=FMath::FRandRange(Gap0[S.Kind],Gap1[S.Kind]);
  }
  // Something far off, now and then.
  if((Event-=.2f)<=0&&Loud>0){
   Event=FMath::FRandRange(11.f,27.f);TArray<FString> Pool;
   if(Map==4&&(Field->Transit||(Field->Train&&Field->Train->Run)))Pool={MapHas(TEXT("MetalGroan0"),TEXT("Creak0")),MapHas(TEXT("MetalGroan2"),TEXT("Creak2"))}; // the old loudspeakers keep quiet where trains are announced
   else if(Map==4)Pool={MapHas(TEXT("MetalGroan0"),TEXT("Creak0")),MapHas(TEXT("MetalGroan1"),TEXT("Creak1")),MapHas(TEXT("MetalGroan2"),TEXT("Creak2")),MapHas(TEXT("RailScreech1"),TEXT("Ping0")),MapHas(TEXT("PAVoice0"),TEXT("Radio0")),MapHas(TEXT("PAVoice1"),TEXT("Radio1")),MapHas(TEXT("PAChime"),TEXT("Ping1")),MapHas(TEXT("DoorHiss"),TEXT("Drip2"))};
   else if(CoverGoal>.7f)Pool={TEXT("Creak0"),TEXT("Creak1"),TEXT("Wood0"),TEXT("Wood1"),TEXT("Wood2"),Below?TEXT("Drip2"):TEXT("Creak2")};
   else if(Rainy(Map))Pool={TEXT("Siren"),TEXT("Creak1"),TEXT("Wood1"),TEXT("Bell")};else if(Map==5)Pool={TEXT("Wood0"),TEXT("Wood1"),TEXT("Wood2"),TEXT("Creak0")};else Pool={TEXT("Ping0"),TEXT("Ping1"),TEXT("Creak0"),TEXT("Creak2"),TEXT("Radio1")};
   const float A=FMath::FRandRange(0.f,2*PI),R=Map==4?1500:CoverGoal>.7f?700:2600;if(auto Wave=MapSound(Pool[FMath::RandHelper(Pool.Num())]))UGameplayStatics::SpawnSoundAtLocation(Field,Wave,Eye+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,CoverGoal>.7f?180:300),FRotator::ZeroRotator,.5f*FMath::Min(Loud,1.5f),FMath::FRandRange(.86f,1.04f),0,Spatial(Field,5200));
  }
 }
 Cover=FMath::FInterpTo(Cover,CoverGoal,D,2.4f);
 Airborne.Tick(Eye,Feet.Z,Cover,Below);
 if(Map==3){
  // Calm, then a siren, then a whiteout everyone shares: it runs on the server's clock.
  static constexpr float Round=96;const float T=float(FMath::Fmod(double(World->GetGameState()?World->GetGameState()->GetServerWorldTimeSeconds():Clock)+8.,double(Round)));
  const float Goal=FParse::Param(FCommandLine::Get(),TEXT("Whiteout"))?1.f:FMath::SmoothStep(54.f,66.f,T)*(1-FMath::SmoothStep(80.f,92.f,T));Whiteout=Goal;
  if(T>=49&&T<52&&Warned<=0&&Loud>0){Warned=20;if(auto W=MapSound(TEXT("Klaxon")))UGameplayStatics::SpawnSoundAtLocation(Field,W,FVector(-2700,2300,1200),FRotator::ZeroRotator,.8f*FMath::Min(Loud,1.5f),.8f,0,Spatial(Field,9000));}Warned-=D;
  // Players keep about twelve metres in the worst of it; beacons and lamps still carry further.
  if(Fog.IsValid()&&FMath::Abs(Goal-FogSeen)>.01f){FogSeen=Goal;Fog->SetFogDensity(FogPower*FMath::Lerp(.62f,1.9f,Goal));Fog->SetVolumetricFogExtinctionScale(FMath::Lerp(.7f,1.7f,Goal));if(Dome.IsValid())Dome->SetScalarParameterValue(TEXT("Storm"),FMath::Lerp(.18f,1.f,Goal));}
  if(Squall.IsValid()&&Falling.IsValid()){const bool Show=Goal>.12f&&Falling->GetVisibleFlag();if(Squall->GetVisibleFlag()!=Show)Squall->SetVisibility(Show,true);Squall->SetWorldLocation(FVector(Eye.X+70,Eye.Y-50,Feet.Z-90));}
 }
 for(auto& L:Live)L(Field,Eye,D);
 for(int32 i=0;i<Field->Stashes.Num();i++)if(auto C=Field->Stashes[i].Full.Get()){const bool Show=!(Field->Looted&(1ull<<i));if(C->GetVisibleFlag()!=Show)C->SetVisibility(Show,true);}
 // Open sky stops at the door: indoors is lit by lamps, windows and your own torch.
 if(Fill.IsValid())Fill->SetIntensity(FillPower*FMath::Lerp(1.f,Below?.13f:.40f,Cover));
 if(Rainy(Map))Thunderstorm(Field,Eye,D,Loud);
 if(Scatter.IsValid()){
  Flash=FMath::Max(0.f,Flash-D*2.3f);const float Bolt=Flash>.72f||(Flash>.3f&&Flash<.5f)?Flash:0;
  Scatter->SetIntensity(ScatterPower*(1-(Below?1.f:.8f)*Cover)+Bolt*(Below?0.f:FMath::Lerp(5.5f,.8f,Cover)));
 }
 // Under Harrow Street a flash is the supply failing: the lamps drop, catch, sag and come back, and dust shakes loose.
 float Grid=1;
 if(Map==4){
  if(Dark>0&&Dip>0&&Dip<1.6f)Dip=1.6f;
  if(Flash>=1&&Dip<=0){Dip=2.8f;Lamps.Reset();TSet<UPointLightComponent*> Own;for(auto& L:Flickers)Own.Add(L.L.Get());TInlineComponentArray<UPointLightComponent*> All(Field);for(auto L:All)if(!Own.Contains(L))Lamps.Add({L,L->Intensity,L->Intensity});}
  Flash=0;
  if(Dip>0){
   Dip=FMath::Max(0.f,Dip-D);if(Dark>0&&Dip<1.6f){Dark-=D;Dip=1.6f;}const float T=2.8f-Dip; // held at the bottom while it is dark
   Grid=FMath::Lerp(1.f,.10f,FMath::SmoothStep(0.f,.18f,T));Grid=FMath::Max(Grid,.55f*FMath::SmoothStep(.45f,.6f,T)*(1-FMath::SmoothStep(.75f,.95f,T)));Grid=FMath::Lerp(Grid,1.f,FMath::SmoothStep(1.7f,2.8f,T));
   for(auto& L:Lamps)if(auto C=L.C.Get();C&&C->Intensity==L.Last){L.Last=L.Full*(Dip>0?Grid:1);C->SetIntensity(L.Last);}else L.C.Reset();Shed=9; // one that something else runs is left to it
  }
  if(Shed>0){Shed=FMath::Max(0.f,Shed-D);if(Airborne.DustLook.IsValid())Airborne.DustLook->SetScalarParameterValue(TEXT("Amount"),1+2.2f*Shed/9);}
 }
 // A dark round (TwistDark): the town's lamps sink to a glow and come back when it is over. Harrow Street does this through Dark.
 else if(const float Want=Field->Twist&TwistDark?.16f:1.f;Want<1||Gone<1){
  if(Gone>=1){Lamps.Reset();TSet<UPointLightComponent*> Own;for(auto& L:Flickers)Own.Add(L.L.Get());TInlineComponentArray<UPointLightComponent*> All(Field);for(auto L:All)if(!Own.Contains(L))Lamps.Add({L,L->Intensity,L->Intensity});}
  Gone=FMath::FInterpConstantTo(Gone,Want,D,.45f);Grid=Gone;
  for(auto& L:Lamps)if(auto C=L.C.Get();C&&C->Intensity==L.Last){L.Last=L.Full*Gone;C->SetIntensity(L.Last);}else L.C.Reset(); // one that something else runs is left to it
  if(Gone>=1)Lamps.Reset();
 }
 // On Low and High most lamps throw no shadow, so a failing one next door shines through the wall and the plaster here pulses for no reason.
 // There it only flickers while you can see it, and otherwise burns at its average. Two lines of sight a frame are enough.
 const bool Solid=!Runner||Runner->SolidLamps();
 if(!Solid)for(int32 i=0;i<2&&Flickers.Num();i++){
  auto& L=Flickers[Looked=(Looked+1)%Flickers.Num()];auto C=L.L.Get();if(!C)continue;const FVector At=C->GetComponentLocation();if(FVector::DistSquared(At,Eye)>FMath::Square(5600.))continue;
  L.Open=C->CastShadows||!World->LineTraceTestByObjectType(Eye,At+(Eye-At).GetSafeNormal()*30,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(NAME_None,false,Viewer));
 }
 for(auto& L:Flickers){
  auto C=L.L.Get();if(!C||FVector::DistSquared(C->GetComponentLocation(),Eye)>FMath::Square(5600.))continue;const float T=Clock+L.Seed;float K=1;
  switch(L.Mode){
   case 1:{const float N=FMath::PerlinNoise1D(T*1.7f);K=N>.28f?(FMath::Frac(T*17)<.5f?.12f:.9f):1;break;}                    // loose tube
   case 2:{const float N=FMath::PerlinNoise1D(T*.6f+4);K=N>.18f?FMath::Clamp(.4f+FMath::PerlinNoise1D(T*23)*1.2f,.02f,1.f):1;break;} // failing ballast
   case 3:K=.42f+.36f*FMath::Sin(T*.9f)+(FMath::PerlinNoise1D(T*9)>.42f?-.4f:0);break;                                    // dying supply
   case 4:K=1+.13f*FMath::Sin(T*13)+.09f*FMath::Sin(T*29.7f)+.2f*FMath::PerlinNoise1D(T*4);break;                          // flame
   default:K=FMath::Pow(FMath::Max(0.f,FMath::Sin(T*2.1f)),4.f);                                                          // beacon
  }
  L.Clear=FMath::FInterpConstantTo(L.Clear,Solid||L.Open?1.f:0.f,D,3.f);
  if(L.Clear<1)K=FMath::Lerp(L.Mode==2?.85f:L.Mode==3?.42f:L.Mode==1||L.Mode==4?1.f:.38f,K,L.Clear);
  C->SetIntensity(L.Power*Grid*FMath::Max(0.f,K));
 }
 const float Wind=(Map==3?1.3f+1.4f*Whiteout:1.f)*FMath::Lerp(1.f,.45f,Cover)*(1+.6f*FMath::PerlinNoise1D(Clock*.23f));
 for(auto& S:Swings){
  auto C=S.C.Get();if(!C)continue;const double Off=FVector::DistSquared(C->GetComponentLocation(),Eye);if(Off>FMath::Square(3600.))continue;
  // Moving one costs the frame a transform for each of its meshes, so only those in view swing, the far ones on every third frame.
  if(Off>FMath::Square(1400.)&&(GFrameCounter+int32(S.Seed*7))%3)continue;auto Seen=C->GetNumChildrenComponents()?Cast<UPrimitiveComponent>(C->GetChildComponent(0)):nullptr;if(Seen&&!Seen->WasRecentlyRendered(.25f))continue;
  const float T=(Clock+S.Seed)*S.Rate*2.2f,A=S.Amp*Wind;FRotator Q=S.Base;
  if(S.Mode==2)Q.Yaw+=A*3*FMath::Sin(T*.5f);else if(S.Mode==1)Q=(S.Base.Quaternion()*FRotator(0,0,A*FMath::Sin(T)).Quaternion()).Rotator();
  else Q=(S.Base.Quaternion()*FRotator(A*FMath::Sin(T)*.6f,A*.4f*FMath::Sin(T*.31f),A*FMath::Sin(T*.83f+1)).Quaternion()).Rotator();
  C->SetRelativeRotation(Q);
 }
 // Weather is layered from long recordings of different lengths. Outside: a far wash, close drops and wind that
 // comes and goes. A roof takes the top off all of it and brings in what is heard underneath.
 auto Bed=[&](TWeakObjectPtr<UAudioComponent>& Slot,const TCHAR* Name,float Volume,float From=3){
  auto C=Slot.Get();if(!C||!C->IsPlaying()){if(auto W=MapSound(Name)){C=Score(Field,W,.001f,FMath::FRandRange(0.f,From));Slot=C;}}if(C)C->SetVolumeMultiplier(FMath::Max(.001f,Volume));return C;
 };
 const auto Layer=[&](const TCHAR* Name,float Volume,float Muffle=20000){
  auto& B=Beds.FindOrAdd(Name);const bool Fresh=!B.C.IsValid();auto C=Bed(B.C,Name,Loud*Volume,20);if(!C)return;
  if(Fresh||FMath::Abs(B.Muffle/Muffle-1)>.03f){B.Muffle=Muffle;C->SetLowPassFilterEnabled(Muffle<19000);C->SetLowPassFilterFrequency(Muffle);}
 };
 const float In=Below?1.f:FMath::SmoothStep(.2f,1.f,Cover),Through=20000*FMath::Pow(Below?.012f:.035f,In); // down to 700 Hz behind walls, 240 Hz under the street
 // Two slow drifts that never line up make the gusts; one swell every ten seconds or so.
 const float Gust=FMath::Clamp(.5f+1.1f*FMath::PerlinNoise1D(Clock*.17f)+.5f*FMath::PerlinNoise1D(Clock*.43f+31),0.f,1.f);
 if(Map==4){ // air moving through miles of tunnel, and the hum of what is still live
  Bed(Outside,MapHas(TEXT("TunnelWind"),TEXT("Wind")),Loud*(.12f+.13f*Gust));Bed(Under,MapHas(TEXT("TunnelDrip"),TEXT("Below")),Loud*.26f);
 }else if(Rainy(Map)){
  const float Out=Below?.05f:FMath::Lerp(1.f,.40f,In);
  Layer(TEXT("RainFar"),.19f*Out,Through);Layer(TEXT("RainNear"),(.24f+.09f*Gust)*Out,Through);
  Layer(TEXT("RainRoof"),(Below?.04f:.24f)*In);Layer(TEXT("WindTown"),(.08f+.26f*Gust*Gust)*(Below?.1f:FMath::Lerp(1.f,.6f,In)),Through);
  Bed(Under,TEXT("Below"),Loud*(Below?.30f:.08f)*In);
 }else if(Map==3){
  const float Out=Below?.08f:FMath::Lerp(1.f,.36f,In),Blow=FMath::Max(.35f*Gust,Whiteout*(.72f+.28f*Gust));
  Layer(TEXT("Blizzard"),(.30f+.26f*Whiteout+.10f*Gust)*Out,Through);Layer(TEXT("Gale"),.62f*Blow*Blow*Out,Through);
  Layer(TEXT("Howl"),(.09f+.20f*Gust+.24f*Whiteout*Gust)*(Below?.25f:FMath::Lerp(1.f,.6f,In)),FMath::Max(Through,1400.f));
  Layer(TEXT("StormIn"),(.20f+.10f*Gust+.24f*Whiteout)*In*(Below?.5f:1.f));Bed(Under,TEXT("Below"),Loud*(Below?.30f:.08f)*In);
 }else{
  Bed(Outside,TEXT("Embers"),Loud*.34f*(Below?.06f:FMath::Lerp(1.f,.34f,Cover)));
  Bed(Under,Below||Cover>.6f?TEXT("Below"):TEXT("Wind"),Loud*(Below?.34f:.17f)*FMath::Lerp(.8f,1.f,Cover));
 }
}
void FAtmosphere::Hush(){for(auto& B:{Outside,Under})if(B.IsValid())B->Stop();for(auto& B:Beds)if(B.Value.C.IsValid())B.Value.C->Stop();Beds.Reset();}
USoundAttenuation* FAtmosphere::Spatial(UObject* Owner,float Range){
 auto Settings=NewObject<USoundAttenuation>(Owner);auto& A=Settings->Attenuation;A.bAttenuate=A.bSpatialize=true;A.AttenuationShapeExtents=FVector(120,0,0);A.FalloffDistance=Range;A.bEnableOcclusion=true;A.OcclusionTraceChannel=ECC_Visibility;A.OcclusionLowPassFilterFrequency=1700;A.OcclusionVolumeAttenuation=.5f;A.OcclusionInterpolationTime=.2f;A.bEnableReverbSend=true;A.ReverbWetLevelMin=.1f;A.ReverbWetLevelMax=.4f;return Settings;
}
// Snow or ash around the viewer; the material makes it fall and drift.
static UProceduralMeshComponent* Flurry(USceneComponent* Root,const TCHAR* Look,int Count,float Size){
 FRandomStream R(4417);FBatch G;
 for(int i=0;i<Count;i++){
  const uint8 B=uint8(R.RandRange(0,255));const FVector P(R.FRandRange(-1500,1500),R.FRandRange(-1500,1500),900-B/255.*900);const FColor C(uint8(R.RandRange(0,255)),uint8(R.RandRange(0,255)),B);const float S=Size*R.FRandRange(.5f,1.5f),A=R.FRandRange(0,6.28f);
  const FVector X(FMath::Cos(A)*S,FMath::Sin(A)*S,0),Z(0,0,S);const int J=G.P.Num();
  G.P.Append({P-X-Z,P+X-Z,P-X+Z,P+X+Z});G.UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(0,1),FVector2D(1,1)});for(int k=0;k<4;k++){G.N.Add(FVector::UpVector);G.C.Add(C);}G.I.Append({J,J+1,J+2,J+2,J+1,J+3});
 }
 return G.Draw(Root,14,FVector::ZeroVector,0,false,LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Night/Maps/M_%s.M_%s"),Look,Look)));
}
