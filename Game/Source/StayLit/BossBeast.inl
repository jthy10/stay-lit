// PATIENT ZERO on all fours. Included inside FBossKit (BossKit.inl) after BossPatient.inl, all static. The body itself is in Beast.h and Beast.cpp.
// She arrives on her feet, goes down on her hands and SEARCHES: creeps, stops dead in the middle of a step, smells the ground, scuttles sideways. Her head
// turns first and the rest of her follows. The first time in a fight that can be watched from a distance, later it is short. Then she has SEEN you: half a second
// of nothing, the head on you, her call, and she comes at a gallop, zigzag while she is far. Out of her sight for long enough and she has to search again.
// She gets up for what she does with her hands (reach, hold, blows, shedding), for the leap and for as long as her chest is open, and lands on all fours.
// stay.Patient 0, or -OldPatient: on two legs, as in v0.32.2. The server decides, guests follow what it sends (Stance and Sight).
static constexpr float BeastSlow=420,BeastRise=6.2f; // in the place of HuntSlow and HuntRise: she starts a little faster and gets to the same top speed sooner, because now she stops before she comes
struct FHunt {
 FBeast Body;
 // the server
 uint8 State=0,Do=0;float For=0,DoFor=0,InView=0,Blind=0,Chased=0,Swap=0,Zig=0;int32 Times=0,Side=1,Was=0;bool Smelt=false;FVector Point=FVector::ZeroVector,Move=FVector::ZeroVector;TWeakObjectPtr<ARunner> Target;
 // every machine
 bool Ever=false;uint8 Shown=255;float On=0,Rear=0,Clock=0,Scan=0,ScanYaw=0,Tilt=0,Breath=0,Snort=0;FVector Look=FVector::ZeroVector;
 TWeakObjectPtr<AActor> Edge;float Seek=0,Rim=0,RimTo=0;FLinearColor RimTint=FLinearColor::White;bool Rimmed=false; // the lamp light on her outline, see BeastRim
};
static FHunt& Beast(const AHollow* Z){
 static TMap<TWeakObjectPtr<const AHollow>,TUniquePtr<FHunt>> All;if(auto Found=All.Find(Z))return **Found;
 for(auto It=All.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();return *All.Add(Z,MakeUnique<FHunt>());
}
// Down on her hands right now, on any machine: where others aim, and what she can look over.
static bool Low(const AHollow* Z){if(!Z||Z->Kind!=Titan||Z->Variation!=6||Z->Health<=0||Z->Stance==HuntStands)return false;const auto& B=Beast(Z);return B.Ever&&B.On>.5f;}
static bool Fours(const AHollow* Z){return (Z->HasAuthority()?BeastOn():Beast(Z).Ever)&&Z->Ride==0;} // a guest goes by what she has been seen doing, not by a setting of their own
static uint8 Runs(const AHollow* Z){return Fours(Z)?uint8(HuntGallops):uint8(HuntRuns);}
static void BeastTold(AHollow* Z){auto& B=Beast(Z);B.State=3;B.For=B.Blind=B.Chased=0;B.Times=FMath::Max(1,B.Times);} // for tests: she has found them
static FVector Brow(const AHollow* Z){return Z->Feet()+Z->GetActorForwardVector()*40+FVector(0,0,72);}
static bool Spies(const AHollow* Z,const ARunner* R){FHitResult H;return R&&(!Ray(Z->GetWorld(),Brow(Z),R->GetActorLocation()+FVector(0,0,R->bIsCrouched?20:55),H)||!Ray(Z->GetWorld(),Brow(Z),R->GetActorLocation(),H));}
// Before she chases. True when it has moved her itself.
static bool BeastHunt(AHollow* Z,FMind& M,AField* S,ARunner* Q,bool See,float Run,float D){
 if(!Fours(Z)||!Q)return false;auto& B=Beast(Z);
 const bool Hurt=B.Was>0&&Z->Health<B.Was;B.Was=Z->Health;
 if(Z->Climbing||Z->Ledge||Z->Fall!=0||Z->Mood!=Hunting){if(Z->Mood==Striking)B.State=3;if(B.State==3)Stand(Z,HuntGallops);return false;} // the old way knows ladders, edges and blows
 const FVector Pos=Z->GetActorLocation(),Foot=Z->Feet();const double Gap=FVector::Dist(Q->GetActorLocation(),Pos);const auto Rest=[&]{Z->Cool-=D;Z->Age+=D;Z->Shock=FMath::Max(0.f,Z->Shock-70*D);};
 const auto Still=[&]{Z->Idle=Z->Laps=0;Z->Stuck=0;BossStill(Z,.3f);};const auto Go=[&](uint8 To){B.State=To;B.For=0;B.DoFor=0;};
 B.For+=D;
 switch(B.State){
 case 0:Rest();Still();Stand(Z,HuntStands);if(B.For>(S->InStory()?.5f:.9f)){Go(1);B.InView=0;}Z->Walk(FVector::ZeroVector,0,D,S);return true; // on two feet, as the scene before left her
 case 1:{
  M.Chase=0;const bool First=!B.Times,Spy=Gap<3400&&Spies(Z,Q);if(Spy)B.InView+=D;
  // Shot, too close, or looked at for long enough: she has you. The first time she takes longer, so that you can watch her.
  const float Long=First?3.6f:.9f;const double Close=Q->bIsCrouched?380:First?800:950;if(Hurt||(Spy&&(Gap<Close||(B.InView>Long&&(Q->bIsCrouched?Gap<1100:Gap<2700))))||B.For>(First?20.f:10.f)){
   B.Smelt=!Spy&&!Hurt;const float Took=B.For;Go(2);B.Point=Q->GetActorLocation();UE_LOG(LogTemp,Display,TEXT("BOSS patient %s after %.1f s of search, %.0f away"),Hurt?TEXT("is hurt and has found them"):Spy?TEXT("has seen them"):TEXT("has their scent"),Took,Gap);break;}
  const bool Far=!Spy&&Gap>1300; // nobody sees her yet: then quickly nearer
  if((B.DoFor-=D)<=0){ // creep, stop, and then one of three
   const uint8 Old=B.Do;const float Dice=FMath::FRand();B.Do=Old==0||Old==2?1:Far?(Dice<.85f?0:3):Dice<.42f?0:Dice<.68f?2:3; // 0 creep, 1 stop, 2 scuttle aside, 3 smell
   B.DoFor=B.Do==0?(Far?Any(1.8f,2.8f):Any(1.1f,1.9f)):B.Do==1?(Far?Any(.25f,.5f):Any(.5f,1.25f)):B.Do==2?Any(.32f,.6f):Any(.9f,1.4f);B.Side=FMath::RandBool()?1:-1;
   // Where the head goes. Now and then it is nearly right.
   const float Off=FMath::FRand()<.3f?Any(-12,12):B.Side*Any(25,95);B.Point=Brow(Z)+FRotator(0,(FMath::FRand()<.4f?(Q->GetActorLocation()-Pos).Rotation().Yaw:Z->GetActorRotation().Yaw)+Off,0).Vector()*700+FVector(0,0,Any(-60,70));
  }
  const float Since=B.DoFor;FVector Way=FVector::ZeroVector;float Speed=0;Rest();
  if(B.Do==1||B.Do==3){Still();Stand(Z,B.Do==1?HuntFreezes:HuntSniffs);if(B.Do==1&&Since<.35f)Turn(Z,B.Point-Pos,D,2.5f);}
  else{
   Stand(Z,HuntProwls);if(!Travel(Z,S,Sole(Q),D,Way)){B.State=3;return false;}if(Z->Climbing)return false;
   Speed=B.Do==2?410:Far?(First?430:470):(First?105:165);
   if(B.Do==2){const FVector Out=FRotator(0,B.Side*62,0).RotateVector(Way);if(S->TownNav->Sight(Foot,Foot+Out*150)){Way=Out;}else if(S->TownNav->Sight(Foot,Foot+FRotator(0,-B.Side*62,0).RotateVector(Z->Heading)*150)){B.Side=-B.Side;Way=FRotator(0,B.Side*62,0).RotateVector(Z->Heading);}Turn(Z,Z->Heading,D,1.5f);} // the body stays as it lies, only the legs go
   else{B.Point=Brow(Z)+Way*600;Turn(Z,Way,D,Far?5:2.4f);const float Facing=float(Z->GetActorForwardVector()|Way);Speed*=FMath::GetMappedRangeValueClamped(FVector2f(.3f,.9f),FVector2f(.1f,1.f),Facing);Way=(Z->GetActorForwardVector()*.5+Way*.5).GetSafeNormal2D();}
   if(Gap<150)Speed=0;
  }
  Z->Sight=B.Point;Z->Walk(Way,Speed,D,S);return true;}
 case 2:{ // nothing at all, then her call
  const bool First=!B.Times;const float Quiet=First?.55f:.38f,Call=First?.95f:.6f;Rest();Still();Z->Sight=Q->GetActorLocation()+FVector(0,0,45);Stand(Z,B.For<Quiet?HuntFreezes:HuntCalls);if(B.For>Quiet*.5f)Turn(Z,Q->GetActorLocation()-Pos,D,B.For<Quiet?3:7);
  if(B.For>Quiet+Call){Go(3);B.Times++;B.Blind=B.Chased=0;M.Chase=FMath::Max(M.Chase,BeastRise*.22f);M.Blind=0;Z->TrickCool=FMath::Max(Z->TrickCool,1.2f);Stand(Z,HuntGallops);}
  Z->Walk(FVector::ZeroVector,0,D,S);return true;}
 default:break;}
 if(B.State!=3)return true;
 Stand(Z,HuntGallops);Z->Sight=Q->GetActorLocation()+FVector(0,0,45);B.Chased+=D;B.Blind=See?0:B.Blind+D;
 if(!S->InStory()||B.Chased>4)if(B.Blind>3.6f&&M.Chase<=.01f&&B.Chased>6&&Gap>700){UE_LOG(LogTemp,Display,TEXT("BOSS patient has lost them"));Go(1);B.InView=0;B.Do=0;return true;}
 return false;
}
// Instead of the plain run while there is open ground between: the change to someone else, head first, and the zigzag.
static bool BeastRun(AHollow* Z,FMind& M,AField* S,ARunner* Q,bool See,float Run,float D){
 if(!Fours(Z)||!Q)return false;auto& B=Beast(Z);if(Z->Climbing||Z->Ledge||Z->Fall!=0||Z->Mood!=Hunting||B.State!=3||Z->Trick)return false;
 const FVector Pos=Z->GetActorLocation(),Foot=Z->Feet(),To=Q->GetActorLocation()-Pos;const double Gap=To.Size2D();const auto Rest=[&]{Z->Cool-=D;Z->Age+=D;Z->Shock=FMath::Max(0.f,Z->Shock-70*D);};
 if(B.Target.Get()!=Q){if(B.Target.IsValid()&&Gap>350)B.Swap=.6f;B.Target=Q;}
 if((B.Swap-=D)>0){ // the head is on the new one already; she digs in, and only then comes round
  const FVector Way=Z->GetActorForwardVector();if(B.Swap<.34f)Turn(Z,To,D,7);M.Chase=FMath::Min(M.Chase,BeastRise*.45f);Rest();Z->Walk(Way,S->TownNav->Sight(Foot,Foot+Way*90)?Run*FMath::Clamp(B.Swap,.12f,.6f):0,D,S);return true;}
 const FVector Straight=To.GetSafeNormal2D();if(Gap<820||!See||Run<430||!S->TownNav->Sight(Foot,Sole(Q)))return false;
 if((B.Zig-=D)<=0){B.Zig=Any(.42f,.85f);B.Side=-B.Side;}
 const float Wide=30*FMath::Clamp(float(Gap-700)/700,.35f,1.f);FVector Way=FRotator(0,B.Side*Wide,0).RotateVector(Straight);
 if(!S->TownNav->Sight(Foot,Foot+Way*240)){B.Side=-B.Side;B.Zig=.5f;Way=FRotator(0,B.Side*Wide,0).RotateVector(Straight);if(!S->TownNav->Sight(Foot,Foot+Way*240))return false;}
 // The others keep their distance from her, and she from them.
 FVector Apart=FVector::ZeroVector;for(TActorIterator<AHollow> O(Z->GetWorld());O;++O){if(*O==Z||O->Health<=0)continue;const FVector Off=(Pos-O->GetActorLocation())*FVector(1,1,0);const double G=Off.Size();if(G<130&&G>1)Apart+=Off/G*(1-G/130);}
 Way=(Way+Apart.GetClampedToMaxSize(.6)).GetSafeNormal2D();Turn(Z,Way,D,4.2f);Z->Heading=Way;Rest();Z->Walk((Z->GetActorForwardVector()*.65+Way*.35).GetSafeNormal2D(),Run,D,S);return true;
}
// ---- on screen
static FString Voiced(const TCHAR* Name,int32 Takes,const TCHAR* Else,int32 Other,AGunFX* F){ // one of our own recordings if it is there
 static TMap<FString,bool> Has;bool* Is=Has.Find(Name);if(!Is){const FString N=FString::Printf(TEXT("%s0"),Name);Is=&Has.Add(Name,LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/Maps/Audio/%s.%s"),*N,*N),nullptr,LOAD_NoWarn)!=nullptr);}
 return *Is?F->Vary(Name,Takes):Else?Other>0?F->Vary(Else,Other):FString(Else):FString();}
static void Say(AGunFX* F,const FString& Name,const FVector& P,float Volume,float Pitch,int32 Reach=1){if(!Name.IsEmpty())F->At(Name,P,Volume,Pitch,Reach);}
// A hand or a foot comes down: what it sounds like, and what flies up behind it.
static void Tread(AGunFX* F,AHollow* Z,const FBeastStep& Q,const FVector& V){
 const auto Is=[&](const TCHAR* K){return Q.Floor.IsValid()&&Q.Floor->ComponentHasTag(K);};const bool Hand=Q.Limb<FootL,Snow=Is(TEXT("Snow")),Soft=Is(TEXT("Dirt"))||Is(TEXT("Ash")),Metal=Is(TEXT("Metal")),Wood=Is(TEXT("Wood")),Pool=Is(TEXT("Water")),Wet=Pool||(F->Wet&&!Snow&&!Wood&&Q.N.Z>.75);
 const float Hard=FMath::Clamp(Q.Fast/700,0.f,1.1f),Loud=.28f+1.25f*Hard;
 const FString Ground=Snow?F->Vary(TEXT("StepSnow"),2):Pool?F->Vary(TEXT("StepWater"),4):Metal?F->Vary(TEXT("StepMetal"),4):Soft?F->Vary(TEXT("StepGround"),2):Wood?F->Vary(TEXT("StepWood"),2):F->Vary(TEXT("StepConcrete"),2);
 F->At(Ground,Q.P,Loud,(Hand?1.12f:.74f)*Any(.94f,1.06f),Hard>.5f?2:1);if(Wet&&!Pool&&Hard>.3f)F->At(F->Vary(TEXT("StepWater"),4),Q.P,Loud*.55f,Any(.95f,1.15f),1);
 if(Hand){Say(F,Voiced(TEXT("PzPalm"),4,Hard>.4f?TEXT("HitFlesh"):nullptr,3,F),Q.P,Loud*.5f,Any(.95f,1.1f),1);if(!Snow&&!Soft&&!Pool)Say(F,Voiced(TEXT("PzNail"),4,nullptr,0,F),Q.P,.35f+.5f*Hard,Any(.93f,1.1f),1);}
 if(Hard>.45f)Shake(Z,.05f+.09f*Hard,650);
 if(Eye(Z)>4200||Hard<.3f)return;const FVector Off=-V.GetSafeNormal();const FColor Dust=Snow?FColor(208,218,230):Soft?FColor(62,50,38):Wood?FColor(112,88,60):FColor(112,108,102);
 if(Wet)for(int32 i=0;i<int32(9*Hard)+3;i++){AGunFX::FMote M;const float A=Any(0,2*PI);M.P=Q.P+Q.N;M.V=FVector(FMath::Cos(A),FMath::Sin(A),0)*Any(30,150)+Off*Any(40,260)+Q.N*Any(110,330);M.Life=Any(.3f,.6f);M.Size=Any(.3f,.85f);M.Fall=980;M.C=FColor(120,136,150,150);F->Emit(AGunFX::Drop,M);}
 if(!Metal&&(!Wet||Soft||Snow)){const int32 Clods=int32((Soft||Snow?11:5)*Hard);for(int32 i=0;i<Clods;i++){AGunFX::FMote M;M.P=Q.P+Q.N*2;M.V=Off*Any(90,420)+FVector(Any(-90,90),Any(-90,90),0)+Q.N*Any(90,340);M.Life=Any(.4f,.9f);M.Size=Any(.35f,Soft||Snow?1.5f:.8f);M.Fall=980;M.Drag=.5f;M.C=Dust;M.C.A=255;F->Emit(AGunFX::Drop,M);}
  for(int32 i=0;i<(Snow?4:2);i++)Puff(F,Q.P+Q.N*6,Off*Any(30,150)+Q.N*Any(25,80),Any(6,11),Any(40,80),Any(.5f,1.f),FColor(Dust.R,Dust.G,Dust.B,uint8((Snow?120:70)*Hard)));}
}
// In the dark between two lamps only her eyes could be seen. The nearest street lamp draws the edge of her back, shoulders and head: a small light behind her as you see her, for nobody
// but her, in that lamp's colour and with its strength. No lamp near, no edge, so she never shines by herself. stay.PatientRim: candela, 0 off.
static float& BeastRimShow(){static float K=1;return K;}
static void BeastRim(AHollow* Z,FHunt& B,float D){
 static TAutoConsoleVariable<float> Strong(TEXT("stay.PatientRim"),5,TEXT("Patient Zero: how strongly a street lamp draws her outline, 0 off"));
 if(!FApp::CanEverRender())return;auto World=Z->GetWorld();const auto PC=World->GetFirstPlayerController();if(!PC||!PC->PlayerCameraManager)return;const FVector Pos=Z->GetActorLocation();
 if((B.Seek-=D)<=0){B.Seek=.5f;B.RimTo=0;
  for(TObjectIterator<ULocalLightComponent> L;L;++L){const auto O=L->GetOwner();if(L->GetWorld()!=World||!O||O->IsA<APawn>()||O->IsA<AGunFX>()||O->IsA<AHollow>()||O->IsA<ACameraActor>()||O==B.Edge.Get()||!L->IsRegistered()||!L->IsVisible()||!L->LightingChannels.bChannel0||L->AttenuationRadius<500)continue;
   const double Gap=FVector::Dist(L->GetComponentLocation(),Pos);if(Gap>3000)continue;const float Cd=L->IntensityUnits==ELightUnits::Candelas?L->Intensity:L->IntensityUnits==ELightUnits::Lumens?L->Intensity/(4*UE_PI):L->Intensity*16/10000;
   const float K=FMath::Clamp(Cd/3,0.f,1.f)*(1-FMath::SmoothStep(1000.f,3000.f,float(Gap)));if(K<=B.RimTo)continue;FLinearColor C=L->GetLightColor();if(L->bUseTemperature)C*=FLinearColor::MakeFromColorTemperature(L->Temperature);const float Top=FMath::Max3(C.R,C.G,C.B);if(Top<=0)continue;B.RimTo=K;B.RimTint=FMath::Lerp(C*(1/Top),FLinearColor::White,.25f);}}
 const float Near=FMath::SmoothStep(350.f,700.f,float(Eye(Z))),Want=Z->Ride||Z->IsHidden()||Z->Health<=0?0:B.RimTo*Near*BeastRimShow()*Strong.GetValueOnGameThread();B.Rim=FMath::FInterpConstantTo(B.Rim,Want,D,FMath::Max(.5f,2*Strong.GetValueOnGameThread()));
 auto A=B.Edge.Get();const bool Lit=B.Rim>.02f;if(Lit!=B.Rimmed){B.Rimmed=Lit;Z->ForEachComponent<UMeshComponent>(true,[&](UMeshComponent* M){M->SetLightingChannels(true,false,Lit);});}
 if(!Lit){if(A)A->GetRootComponent()->SetVisibility(false);return;}
 if(!A){A=World->SpawnActor<AActor>();if(!A)return;auto L=NewObject<UPointLightComponent>(A);L->SetMobility(EComponentMobility::Movable);A->SetRootComponent(L);L->SetCastShadows(false);L->SetIntensityUnits(ELightUnits::Candelas);L->SetAttenuationRadius(320);L->SetSourceRadius(14);L->SetSpecularScale(.2f);L->SetVolumetricScatteringIntensity(0);L->SetIndirectLightingIntensity(0);L->SetAffectReflection(false);L->SetLightingChannels(false,false,true);L->RegisterComponent();B.Edge=A;}
 A->SetLifeSpan(.7f); // goes out by itself when she is gone
 const FVector Away=(Pos-PC->PlayerCameraManager->GetCameraLocation()).GetSafeNormal2D();auto L=Cast<UPointLightComponent>(A->GetRootComponent());L->SetWorldLocation(Z->Feet()+Away*120+FVector(0,0,150));L->SetLightColor(B.RimTint);L->SetIntensity(B.Rim);L->SetVisibility(true);
}
static void BeastLook(AHollow* Z,AGunFX* F,UInfectedAnim* A,const FRig& Rig,float D){
 auto& B=Beast(Z);const uint8 St=Z->Stance;FInfectedPose& W=A->Want;if(St>=HuntGallops){B.Ever=true;B.Look=FVector::ZeroVector;}if(!B.Ever){W.Beast.Reset();return;}BeastRim(Z,B,D);BeastHeld(Z,B,D);
 const uint8 Old=B.Shown;if(St!=Old){B.Shown=St;B.Clock=0;}B.Clock+=D;const float T=B.Clock;auto& Body=B.Body;const FVector Ahead=Z->GetActorForwardVector(),Ground=Z->Mesh->GetComponentLocation(),Head=Z->SkullPoint();const float Hot=Of(Z).Hot;
 if(F&&St!=Old)switch(St){
 case HuntCalls:Say(F,Voiced(TEXT("PzShriek"),2,TEXT("Alert"),4,F),Head,2.2f,Any(.96f,1.05f)*(Voiced(TEXT("PzShriek"),2,nullptr,0,F).IsEmpty()?1.45f:1),2);Shake(Z,.3f,1800);break;
 case HuntFreezes:if(FMath::FRand()<.55f)Say(F,Voiced(TEXT("PzClick"),3,TEXT("Idle"),4,F),Head,.9f,Voiced(TEXT("PzClick"),3,nullptr,0,F).IsEmpty()?1.5f:Any(.92f,1.08f),1);break;
 case HuntSniffs:Say(F,Voiced(TEXT("PzSniff"),3,TEXT("Feed"),3,F),Head,.9f,Voiced(TEXT("PzSniff"),3,nullptr,0,F).IsEmpty()?1.4f:Any(.94f,1.06f),1);break;
 case HuntProwls:if(Old==HuntStands)Say(F,Voiced(TEXT("PzCrack"),2,TEXT("HitFlesh"),3,F),Head,1.4f,.9f,1);break;}
 // ---- on her hands, or up?
 const bool Hangs=Z->Climbing||Z->Rise>.05f||Z->Ride>0,Coils=St==HuntLeaps&&Z->Sight.IsZero(),Landed=St==HuntOpen&&Old!=255&&T<.42f&&B.Look.Z>1e8;if(St==HuntLeaps&&!Z->Sight.IsZero())B.Look=FVector(0,0,1e9); // Look remembers that she was in the air
 if(Z->Mood==Striking)B.Rear=.55f;else if((B.Rear-=D)<0)B.Rear=0;
 const bool Down=!Hangs&&!B.Rear&&(St==HuntGallops||St==HuntProwls||St==HuntSniffs||St==HuntFreezes||St==HuntCalls||Coils||Landed||(Coils&&Old==HuntLeaps));
 B.On=FMath::Clamp(B.On+(Down?D/(Landed||St==HuntLeaps?.14f:.34f):-D/(St==HuntLeaps?.16f:.27f)),0.f,1.f);if(!Down&&B.On<=0){W.Beast.Reset();Body.Live=false;if(St!=HuntLeaps&&St!=HuntOpen)B.Look=FVector::ZeroVector;return;}
 FBeastAsk Q;Q.On=B.On*B.On*(3-2*B.On);Q.Ground=Ground;Q.Yaw=Z->Mesh->GetComponentRotation().Yaw+Rig.Face.Rotator().Yaw;Q.Self=Z;Q.World=Z->GetWorld();const FVector Brows=Ground+Ahead*45+FVector(0,0,70);
 Q.Mode=Z->Mood==Staggered?BeastFalls:Coils?BeastCoils:Landed?BeastLands:St==HuntGallops?BeastRuns:St==HuntSniffs?BeastSniffs:St==HuntFreezes?BeastHolds:St==HuntCalls?BeastCalls:BeastProwls;
 const bool Knows=!Z->Sight.IsZero()&&St!=HuntHolds;Q.Look=Knows?FVector(Z->Sight):Brows+Ahead*800;
 if((B.Scan-=D)<=0){B.Scan=Any(.4f,1.3f);B.ScanYaw=FMath::FRand()<.35f?0:Any(-58,58);B.Tilt=FMath::FRand()<.3f?Any(40,78)*(FMath::RandBool()?1:-1):Any(-16,16);}
 switch(Q.Mode){
 case BeastRuns:Q.Snap=16;Q.Jaw=.5f+.5f*Hot+.15f*FMath::Sin(T*9);break;                                     // dead level, on you, whatever the rest of her does
 case BeastProwls:if(Z->LastTravel<300)Q.Look=Brows+FRotator(0,Q.Yaw+B.ScanYaw,0).Vector()*700;Q.Tilt=B.Tilt*.5f;Q.Snap=13;Q.Jaw=.25f;break;
 case BeastHolds:Q.Tilt=B.Tilt;Q.Snap=T<.1f?4:26;Q.Jaw=.12f;break;                                             // it snaps round and stays
 case BeastSniffs:Q.Look=Ground+Ahead*62+FRotator(0,Q.Yaw,0).RotateVector(FVector(8*FMath::Sin(T*5),20*FMath::Sin(T*3.1f),0));Q.Snap=9;Q.Jaw=.3f+.15f*FMath::Sin(T*22);break;
 case BeastCalls:Q.Look.Z+=FVector::Dist2D(Q.Look,Brows)*.12;Q.Tilt=6*FMath::Sin(T*41);Q.Snap=20;Q.Jaw=1.9f;break;
 case BeastCoils:if(const auto Me=Mine(Z);!Knows&&Me)Q.Look=Me->GetActorLocation();Q.Snap=14;Q.Jaw=.5f;break;
 case BeastLands:Q.Snap=10;Q.Jaw=.9f;break;
 case BeastFalls:Q.Look=Ground+Ahead*90;Q.Tilt=48*(Z->Take%2?1:-1);Q.Snap=12;Q.Jaw=1.3f;break;}
 W.Beast=Body.Step(Q,Rig,Z->Mesh->GetComponentScale().X,D);W.Plant=false;W.Hold=false;Z->Crouch=0;
 BeastNote(Z,B,W.Beast.Get(),D);if(!F)return;
 if(B.On>.6f)for(const auto& P:Body.Steps)Tread(F,Z,P,Body.V);
 if(Q.Mode==BeastRuns&&Body.Gallop>.5f&&(B.Breath-=D)<=0){B.Breath=.46f;Say(F,Voiced(TEXT("PzBreath"),2,nullptr,0,F),Head,1.1f,Any(1.2f,1.33f)*(1+.08f*Hot),1);}
}
#include "BossBeastShow.inl"
