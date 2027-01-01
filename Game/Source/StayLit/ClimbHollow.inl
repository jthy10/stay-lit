// The climb of the infected, as it looks: who gets the climbing body, and when. Included by Infected.cpp. What it looks like is in ClimbLook.cpp.
// A guest is told nothing about a climb. They see somebody rise without walking, and find the ladder or the edge next to them by themselves.
bool AHollow::Rungs(float D,float Lift){
 const auto S=GetWorld()->GetGameState<AField>();static const bool Always=FParse::Param(FCommandLine::Get(),TEXT("ClimbTest"));
 if(D<=0||!ClimbOn()||!S||Ride==2||Health<=0||Mood==Lying){if(Climber){Climber.Reset();if(auto A=Cast<UInfectedAnim>(Mesh->GetAnimInstance()))A->Want.Beast.Reset();}return false;}
 const float Kept=Climber&&!Climber->Live&&(HasAuthority()?Climbing:Lift>60&&LastTravel<90&&Climber->On<.5f)?Climber->On:0.f;if(Kept>0)Climber.Reset(); // the next ladder begins before the last one has faded
 if(!Climber){
  if(HasAuthority()?!Climbing:Lift<60||LastTravel>90)return false;if(BeastLow(this))return false;
  // Near enough for somebody to see it. The server looks at every survivor, because it judges their shots by this body.
  bool Near=Always;if(!Near)for(TActorIterator<ARunner> R(GetWorld());R&&!Near;++R)Near=FVector::DistSquared(R->GetActorLocation(),Seen)<FMath::Square(HasAuthority()?4300.:4000.);if(!Near)return false;
  auto New=MakeShared<FClimber>();FClimbAsk Q;Q.Field=S;Q.Self=this;Q.Feet=Seen-FVector(0,0,Hull->GetScaledCapsuleHalfHeight());if(HasAuthority())Q.Landing=Landing;Q.D=D;New->On=Kept;if(!New->Find(Q)){if(auto A=Cast<UInfectedAnim>(Mesh->GetAnimInstance()))A->Want.Beast.Reset();return false;}
  // Close behind another one: on the other side of the ladder from them, so head and legs pass each other.
  if(New->Way.Rungs){double Least=230;for(TActorIterator<AHollow> O(GetWorld());O;++O)if(*O!=this&&O->Climber&&O->Climber->Way.Rungs&&O->Climber->Cross<.5&&FVector::DistSquared(O->Climber->Way.Foot,New->Way.Foot)<900){const double G=O->Seen.Z-Seen.Z;if(G>-40&&G<Least){Least=G;New->Shift=O->Climber->Shift>0?-1:1;}}}
  Climber=New;
  if(Always&&New->Way.Rungs){const auto& W=New->Way;FString Line;for(double Y=5;Y<170;Y+=15){FHitResult H;const FVector P=W.Foot+W.Into*Y+FVector(0,0,W.Edge+70);FCollisionQueryParams Mine(NAME_None,false,this);Line+=GetWorld()->LineTraceSingleByObjectType(H,P,P-FVector(0,0,260),FCollisionObjectQueryParams(ECC_WorldStatic),Mine)?FString::Printf(TEXT(" %.0f:%.0f%s"),Y,H.ImpactPoint.Z-W.Foot.Z,H.bStartPenetrating?TEXT("!"):TEXT("")):FString::Printf(TEXT(" %.0f:-"),Y);}
   UE_LOG(LogTemp,Display,TEXT("CLIMBTEST WAY host %d at %s edge %.0f top %.0f floor %.0f end %.0f thin %d, behind%s"),int32(HasAuthority()),*W.Foot.ToCompactString(),W.Edge,W.Top,W.Floor,W.End,int32(W.Thin),*Line);}
 }
 // Set down somewhere else in one frame: nothing of the old climb is left.
 if(const FVector Now=GetActorLocation();!Climber->Told.IsZero()&&FVector::DistSquared(Now,Climber->Told)>150*150){Climber.Reset();if(auto A=Cast<UInfectedAnim>(Mesh->GetAnimInstance()))A->Want.Beast.Reset();return false;}else Climber->Told=Now;
 FClimber& C=*Climber;C.Still=FMath::Abs(Lift)<15&&LastTravel<15?C.Still+D:0;
 const bool Was_=C.Live;C.Live=HasAuthority()?Climbing:C.Live&&C.Rise<C.Way.Top+22&&C.Cross<.98&&Lift>-90&&C.Still<.4f;if(BeastLow(this))C.Live=false;
 if(Always&&Was_&&!C.Live&&C.Way.Rungs)UE_LOG(LogTemp,Display,TEXT("CLIMBTEST OVER host %d edge %.0f top %.0f rise %.0f cross %.2f lift %.0f travel %.0f still %.2f in %.0f"),int32(HasAuthority()),C.Way.Edge,C.Way.Top,C.Rise,C.Cross,Lift,LastTravel,C.Still,(Seen-C.Way.Foot)|C.Way.Into);
 C.On=FMath::Clamp(C.On+(C.Live?D/.2f:-D/.24f),0.f,1.f);if(!C.Live&&C.On<=0){if(!HasAuthority()&&Always)ClimbTold();Climber.Reset();if(auto A=Cast<UInfectedAnim>(Mesh->GetAnimInstance()))A->Want.Beast.Reset();return false;}
 return true;
}
void AHollow::Scaled(float D){
 if(!Climber)return;auto A=Cast<UInfectedAnim>(Mesh->GetAnimInstance());const auto Rig=FRig::For(Mesh->GetSkeletalMeshAsset());if(!A||!Rig)return;FClimber& C=*Climber;
 ClimbMeasure(D);
 FClimbAsk Q;Q.Field=GetWorld()->GetGameState<AField>();Q.Self=this;Q.Feet=Seen-FVector(0,0,Hull->GetScaledCapsuleHalfHeight());Q.D=D;Q.Jaw=A->Want.Jaw;Q.Limbs=Limbs;Q.Low=Kind==Crawler||Limbs&Legless;Q.Live=C.Live;
 // Each hand and foot passes a rung anyway. Two steps at once only for legs that are long enough, or the knee ends up at the chin.
 Q.Rungs=Reach>1.3f||(Kind==Titan&&Variation==6)?2:1;
 double Near=2600;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0)if(const double G=FVector::Dist(R->GetActorLocation(),Seen);G<Near){Near=G;Q.Look=R->GetActorLocation()+FVector(0,0,55);}
 A->Want.Beast=C.Step(Q,*Rig,Mesh->GetComponentScale().X);A->Want.Plant=false;C.Placed=Mesh->GetComponentTransform();
}
// ---- the test: -ClimbTest sends one up every ladder and edge of the town and writes down how well hands and feet hold. -ClimbLook=<n,n> takes pictures of those instead.
struct FClimbTally {double Hand=0,Foot=0,Slide=0,Time=0,Gap=0,Least=1e9,Most=-1e9;int32 N=0,Hands=0,Feet=0,Missed=0,Loose=0;int32 Shots=0,Struck=0;double Over=0,DrawnRise=-99,DrawnCross=0;FVector2D Where[2];FVector Was[BeastLimbs];double Id[BeastLimbs]={-1,-1,-1,-1};};
static TMap<const AHollow*,FClimbTally>& Tallies(){static TMap<const AHollow*,FClimbTally> T;return T;}
void AHollow::ClimbTold(){ // the same numbers as a guest has them
 const auto M=Tallies().Find(this);if(!M)return;const FClimber& C=*Climber;UE_LOG(LogTemp,Display,TEXT("CLIMBTEST GUEST kind %d limbs %d rungs %d edge %.0f, seen to %.0f/%.2f: hands off %.1f, feet off %.1f, %d of %d over 3 cm, sliding %.1f cm/s, %d pictures"),Kind,Limbs,int32(C.Way.Rungs),C.Way.Edge,C.Rise,C.Cross,M->Hand,M->Foot,M->Missed,M->Hands+M->Feet,M->Time>0?M->Slide/M->Time:-1.,M->N);Tallies().Remove(this);}
// Bones of the last picture against the places they were meant to hold then.
void AHollow::ClimbMeasure(float D){
 static const bool On=FParse::Param(FCommandLine::Get(),TEXT("ClimbTest"));if(!On)return;if(!HasAuthority())Mesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;if(!HasAuthority()||Climber->On>=1)if(auto K=Tallies().Find(this))K->Over=FMath::Max(K->Over,Climber->Cross);if(Climber->On<1)return;auto& T=Tallies().FindOrAdd(this);const auto Rig=FRig::For(Mesh->GetSkeletalMeshAsset());const FClimber& C=*Climber;T.N++;
 static constexpr int32 Ends[BeastLimbs]={SHandL,SHandR,SFootL,SFootR};double Worst=0;
 for(int32 i=0;i<BeastLimbs;i++){const FVector P=C.Placed.TransformPosition(Mesh->GetBoneLocation(Mesh->GetBoneName(Rig->Bone[Ends[i]]),EBoneSpaces::ComponentSpace));if(C.Holds&(1<<i)&&T.Id[i]==C.Spot[i]){const double Off=FVector::Dist(P,C.Tip[i]);double& M=i<FootL?T.Hand:T.Foot;if(Off>M){M=Off;T.Where[i<FootL?0:1]=FVector2D(C.Rise,C.Cross);}(i<FootL?T.Hands:T.Feet)++;T.Missed+=Off>3;Worst=FMath::Max(Worst,FVector::Dist(P,T.Was[i]));}T.Id[i]=C.Holds&(1<<i)?C.Spot[i]:-1;T.Was[i]=P;}
 static const bool Draw=FParse::Param(FCommandLine::Get(),TEXT("ClimbBones"));if(Draw&&(FMath::Abs(C.Rise-T.DrawnRise)>14||FMath::Abs(C.Cross-T.DrawnCross)>.12)){T.DrawnRise=C.Rise;T.DrawnCross=C.Cross;FString L;for(int32 i=0;i<Slots;i++){const FVector Q=C.Placed.TransformPosition(Mesh->GetBoneLocation(Mesh->GetBoneName(Rig->Bone[i]),EBoneSpaces::ComponentSpace))-C.Way.Foot;L+=FString::Printf(TEXT(" %.0f,%.0f,%.0f"),Q|C.Way.Side,Q|C.Way.Into,Q.Z);}
  UE_LOG(LogTemp,Display,TEXT("CLIMBBONES %d kind %d limbs %d rungs %d edge %.0f face %.0f rise %.0f cross %.2f holds %d:%s"),GetUniqueID(),Kind,Limbs,int32(C.Way.Rungs),C.Way.Edge,C.Way.Face,C.Rise,C.Cross,C.Holds,*L);}
 // A shot from behind at the head one sees has to hit the head.
 if(T.N%9==0){const FVector Skull_=SkullPoint(),From=Skull_-C.Way.Into*220+FVector(0,0,30);FHitResult H;T.Shots++;T.Struck+=Mesh->LineTraceComponent(H,From,Skull_+(Skull_-From).GetSafeNormal()*20,FCollisionQueryParams(NAME_None,false));}
 if(C.Cross<=0&&(C.Holds||C.Rise!=0)&&C.Rise<C.Way.Top-100&&((!(C.Holds&3)&&!(Limbs&(LeftArm|RightArm)))||(!(C.Holds&12)&&!(Limbs&Legless))))T.Loose++; // hangs in the air
 T.Slide+=Worst;T.Time+=D;if(C.Rise>90&&C.Rise<C.Way.Edge-90){const double G=C.Way.Face-((Mesh->GetBoneLocation(Mesh->GetBoneName(Rig->Bone[SSpine2]))-C.Way.Foot)|C.Way.Into);T.Least=FMath::Min(T.Least,G);T.Most=FMath::Max(T.Most,G);}
}
struct FClimbDrill {
 struct FOne {int32 Link=-1,Kind=0,Part=0;bool Up=false;float Idle=0;uint8 Limbs=0;TWeakObjectPtr<AHollow> Z;float Age=0;bool Began=false;};TArray<FOne> Wait,Run;bool Made=false,Told=false;float Time=0,Sum[4]={0,0,0,0};int32 Good=0,Bad=0,Lost=0;
};
void AHollow::ClimbDrill(UWorld* W,float D){
 // Nobody dies while this runs, host or guest. -ClimbLamp: a light at the head of a guest who takes pictures, because the lamps of the test stand on the host only.
 if(W->GetNetMode()==NM_Client){static TWeakObjectPtr<UPointLightComponent> Lamp;static const bool Lit=FParse::Param(FCommandLine::Get(),TEXT("ClimbLamp"));const auto Me=W->GetFirstPlayerController();if(Lit&&Me&&Me->GetPawn()&&!Lamp.IsValid()){auto L=NewObject<UPointLightComponent>(Me->GetPawn());L->SetupAttachment(Me->GetPawn()->GetRootComponent());L->SetMobility(EComponentMobility::Movable);L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(16);L->SetAttenuationRadius(1600);L->SetCastShadows(false);L->RegisterComponent();L->SetRelativeLocation(FVector(40,50,90));Lamp=L;}return;}
 for(TActorIterator<ARunner> R(W);R;++R){R->Life=100;R->Immunity=9;}
 static FClimbDrill T;const auto S=W->GetGameState<AField>();const auto PC=W->GetFirstPlayerController();const auto P=PC?Cast<ARunner>(PC->GetPawn()):nullptr;if(!S||!P||!S->TownNav.IsValid()||S->TownNav->Links.IsEmpty())return;const auto& Nav=*S->TownNav;
 static const float Later=[]{float V=4;FParse::Value(FCommandLine::Get(),TEXT("ClimbWait="),V);return V;}();if((T.Time+=D)<Later)return;
 // -ClimbCrowd=<link>: eight of them after a player who stands at the top. Only counts how close they come to each other on the way up.
 static const int32 Crowd_=[]{int32 N=-1;FParse::Value(FCommandLine::Get(),TEXT("ClimbCrowd="),N);return N;}();
 // -ClimbFilm=<link>: three, one behind the other, every nine seconds, seen from the side.
 static const int32 Film_=[]{int32 N=-1;FParse::Value(FCommandLine::Get(),TEXT("ClimbFilm="),N);return N;}();
 if(Nav.Links.IsValidIndex(Film_)){static TWeakObjectPtr<ACameraActor> Cam;static TArray<TWeakObjectPtr<AHollow>> Three;for(TActorIterator<AHollow> O(W);O;++O)if(!Three.Contains(*O))O->Destroy(); // only the three of the film
  static float Next=0;static int32 k=0;const auto& L=Nav.Links[Film_];const FVector A=Nav.Point(L.From),B=Nav.Point(L.To),In=(B-A).GetSafeNormal2D(),Right(-In.Y,In.X,0);
  if(!Cam.IsValid()){Cam=W->SpawnActor<ACameraActor>();Cam->GetCameraComponent()->bConstrainAspectRatio=false;Cam->GetCameraComponent()->SetFieldOfView(62);const FVector Mid=A+In*50+FVector(0,0,(B.Z-A.Z)*.5+95);FVector Way=(Right*.9-In*.5+FVector(0,0,.06)).GetSafeNormal();double Far=(B.Z-A.Z)*.62+330;FHitResult H;
   for(int32 s=0;s<2;s++){if(!W->LineTraceSingleByObjectType(H,Mid-In*60,Mid-In*60+Way*Far,FCollisionObjectQueryParams(ECC_WorldStatic)))break;if(s==0)Way=(-Right*.9-In*.5+FVector(0,0,.06)).GetSafeNormal();else Far=FMath::Max(250.,H.Distance-15);}
   Cam->SetActorLocationAndRotation(Mid-In*60+Way*Far,(-Way).Rotation());auto Lamp=NewObject<UPointLightComponent>(Cam.Get());Lamp->SetupAttachment(Cam->GetRootComponent());Lamp->SetMobility(EComponentMobility::Movable);Lamp->SetIntensityUnits(ELightUnits::Candelas);Lamp->SetIntensity(45);Lamp->SetAttenuationRadius(2200);Lamp->SetLightColor(FLinearColor(1,.86f,.7f));Lamp->RegisterComponent();Lamp->SetWorldLocation(Mid+Way*Far*.55+Right*120+FVector(0,0,170));PC->SetViewTarget(Cam.Get());}
  P->SetActorLocation(B+In*260+FVector(0,0,92),false,nullptr,ETeleportType::TeleportPhysics);if(auto M=P->GetMesh())M->SetVisibility(false,true);
  static constexpr int32 Who_[]={Walker,Shambler,Walker};if((Next-=D)<=0){if(k==3){for(auto& Z:Three)if(Z.IsValid())Z->Destroy();Three.Reset();k=0;}if(auto Z=S->Spawn(A,Who_[k],Hunting,false)){Z->Health=Z->Full=90000;Z->Climbing=true;Z->Landing=B;Z->Apex=L.Apex;Z->Fall=0;Three.Add(Z);UE_LOG(LogTemp,Display,TEXT("CLIMBTEST FILM number %d starts"),k);}k++;Next=k==3?7.1f:.95f;}
  return;}
 if(Nav.Links.IsValidIndex(Crowd_)){static TArray<TWeakObjectPtr<AHollow>> All;static TMap<TPair<int32,int32>,float> Least;static int32 Round_=0;static float For=0,Together=0,Any=0;static TMap<int32,float> Up_,Stood;static TArray<float> Came,Waits;static int32 Sent=0;static TSet<TPair<int32,int32>> Inside;static const int32 Many=[]{int32 N=8;FParse::Value(FCommandLine::Get(),TEXT("ClimbMany="),N);return N;}();const auto& L=Nav.Links[Crowd_];const FVector Top=Nav.Point(L.To),Low_=Nav.Point(L.From);
  P->SetActorLocation(Top+(Top-Low_).GetSafeNormal2D()*120+FVector(0,0,92),false,nullptr,ETeleportType::TeleportPhysics);For+=D;
  if(For>35||All.IsEmpty()){for(auto& Q:Up_)Came.Add(Q.Value);for(auto& Q:Stood)Waits.Add(Q.Value);Up_.Reset();Stood.Reset();for(auto Z:All)if(Z.IsValid())Z->Destroy();All.Reset();For=0;if(Round_++>=4){TArray<float> G;for(auto& Q:Least)G.Add(Q.Value);G.Sort();int32 Near=0;for(float V:G)Near+=V<70;UE_LOG(LogTemp,Display,TEXT("CLIMBTEST CROWD link %d: %d pairs were on it together, %d of them closer than 70 cm, closest %.0f, middle %.0f; closer than that in %.0f%% of the climbing time"),Crowd_,G.Num(),Near,G.Num()?G[0]:-1.f,G.Num()?G[G.Num()/2]:-1.f,100*Together/FMath::Max(.01f,Any));
    Came.Sort();Waits.Sort();float Sum=0;for(float V:Came)Sum+=V;UE_LOG(LogTemp,Display,TEXT("CLIMBTEST CROWD gap %d: %d pairs came closer than 50 cm on the same side; %d of %d arrived, on average after %.2f s, half of them by %.2f, the last %.2f; stood at the foot: longest %.2f s, middle %.2f, %d of them longer than 1 s"),ClimbGap.GetValueOnGameThread(),Inside.Num(),Came.Num(),Sent,Sum/FMath::Max(1,Came.Num()),Came.Num()?Came[Came.Num()/2]:-1.f,Came.Num()?Came.Last():-1.f,Waits.Num()?Waits.Last():0.f,Waits.Num()?Waits[Waits.Num()/2]:0.f,int32(Algo::CountIf(Waits,[](float V){return V>1;})));PC->ConsoleCommand(TEXT("quit"));return;}
   static constexpr int32 Mix[]={Walker,Shambler,Walker,Jogger,Walker,Sprinter,Limper,Walker};FRandomStream Same(77+Round_);for(int32 i=0;i<Many;i++)for(int32 Try=0;Try<4000;Try++){const int32 N=Same.RandHelper(Nav.Nodes.Num());const FVector A=Nav.Point(N);if(FMath::Abs(A.Z-Low_.Z)<40&&FVector::Dist2D(A,Low_)>150&&FVector::Dist2D(A,Low_)<650){if(auto Z=S->Spawn(A,Mix[i%8],Hunting,true)){Sent++;Z->Health=Z->Full=90000;All.Add(Z);}break;}}}
  for(auto& Q:All)if(auto Z=Q.Get()){const int32 Id=int32(Z->GetUniqueID());if(Z->Await>0)Stood.FindOrAdd(Id)+=D;if(!Z->Climbing&&!Up_.Contains(Id)&&FMath::Abs(Z->Feet().Z-Top.Z)<45)Up_.Add(Id,For);}
  bool Some=false,Close=false;for(int32 i=0;i<All.Num();i++)for(int32 k=0;k<i;k++){const auto A=All[i].Get(),B=All[k].Get();if(!A||!B)continue;Some|=A->Climbing||B->Climbing;if(!A->Climbing||!B->Climbing||FVector::Dist2D(A->Landing,B->Landing)>60)continue;const float G=float(FVector::Dist(A->GetActorLocation(),B->GetActorLocation()));Close|=G<70;if(G<50&&!(A->Climber&&B->Climber&&A->Climber->Shift!=B->Climber->Shift)&&A->Feet().Z<A->Apex-4&&B->Feet().Z<B->Apex-4&&!Inside.Contains({int32(A->GetUniqueID()),int32(B->GetUniqueID())})){UE_LOG(LogTemp,Display,TEXT("CLIMBTEST INSIDE %.0f apart: kind %d at %.0f side %.0f, kind %d at %.0f side %.0f, edge %.0f"),G,A->Kind,A->Feet().Z-Low_.Z,A->Climber?A->Climber->Shift:9.,B->Kind,B->Feet().Z-Low_.Z,B->Climber?B->Climber->Shift:9.,A->Apex-Low_.Z);Inside.Add({int32(A->GetUniqueID()),int32(B->GetUniqueID())});}float& M=Least.FindOrAdd({int32(A->GetUniqueID()),int32(B->GetUniqueID())},1e6f);M=FMath::Min(M,G);}
  Any+=Some?D:0;Together+=Close?D:0;return;}static FString Look;
 if(!T.Made){T.Made=true;FParse::Value(FCommandLine::Get(),TEXT("ClimbLook="),Look,false);TArray<FString> Want;Look.ParseIntoArray(Want,TEXT(","));
  static constexpr int32 Kinds[]={Walker,Sprinter,Jogger,Shambler,Brute,Crawler,Walker,Walker};int32 k=0;
  for(int32 i=0;i<Nav.Links.Num();i++){const auto& L=Nav.Links[i];if(L.Move!=FTownNav::Climb||Nav.Nodes[L.To].Z<Nav.Nodes[L.From].Z+40&&L.Apex<Nav.Nodes[L.From].Z+40)continue;if(Want.Num()&&!Want.Contains(FString::FromInt(i)))continue;
   if(!Want.Num())UE_LOG(LogTemp,Display,TEXT("CLIMBTEST link %d from %s to %s, over %.0f"),i,*Nav.Point(L.From).ToCompactString(),*Nav.Point(L.To).ToCompactString(),L.Apex);
   for(int32 Two=0;Two<(Want.Num()?3:2);Two++){if(Two==2&&L.Apex-Nav.Nodes[L.From].Z<480)break;FClimbDrill::FOne One;One.Link=i;One.Part=Two;const int32 q=Want.Num()?(Two==1?1:0):k++%8;One.Kind=Kinds[q];One.Limbs=q==6?LeftArm:q==7?Legless|LeftLeg|RightLeg:0;T.Wait.Add(One);}}
  UE_LOG(LogTemp,Display,TEXT("CLIMBTEST %d climbs to do"),T.Wait.Num());}
 const bool Shots=!Look.IsEmpty();
 while(T.Run.Num()<(Shots?1:10)&&T.Wait.Num()){auto One=T.Wait[0];T.Wait.RemoveAt(0);const auto& L=Nav.Links[One.Link];const FVector From=Nav.Point(L.From);auto Z=S->Spawn(From+FVector(0,0,2),One.Kind,Hunting,false);if(!Z){T.Lost++;continue;}
  if(One.Limbs){Z->Limbs=One.Limbs;Z->Lamed();}Z->SetActorLocation(From+FVector(0,0,Z->Hull->GetScaledCapsuleHalfHeight()+2),false,nullptr,ETeleportType::TeleportPhysics);Z->Health=Z->Full=90000;Z->Mood=Hunting;Z->Climbing=true;Z->Landing=Nav.Point(L.To);Z->Apex=L.Apex;Z->Fall=0;if(Shots&&One.Part==2){Z->SetActorLocation(Z->GetActorLocation()+FVector(0,0,340));static constexpr int32 Below[]={Shambler,Limper};for(int32 i=0;i<2;i++)if(auto Q=S->Spawn(From,Below[i],Hunting,false)){Q->SetActorLocation(From+FVector(i?6:-6,0,Q->Hull->GetScaledCapsuleHalfHeight()+2+170*i));Q->Health=Q->Full=90000;Q->Climbing=true;Q->Landing=Z->Landing;Q->Apex=Z->Apex;Q->Fall=0;}}
  One.Z=Z;Tallies().Remove(Z);T.Run.Add(One);}
 for(int32 i=T.Run.Num()-1;i>=0;i--){auto& One=T.Run[i];auto Z=One.Z.Get();One.Age+=D;if(Z&&Z->Climber)One.Began=true;if(Z&&!Z->Climbing&&FVector::Dist2D(Z->Feet(),Nav.Point(Nav.Links[One.Link].To))<60&&FMath::Abs(Z->Feet().Z-Nav.Point(Nav.Links[One.Link].To).Z)<45)One.Up=true;if(Z&&One.Age>.3f&&!Z->Climbing&&!Z->Climber)One.Idle+=D;const bool Done=!Z||(One.Idle>0&&(One.Up||One.Idle>1.5f))||One.Age>25; // behind a parapet he still has to come down
  if(Shots&&Z)ClimbShots(W,PC,Z,One.Part);if(!Done)continue;
  if(Z){const auto M=Tallies().Find(Z);const auto& L=Nav.Links[One.Link];const FVector End=Z->Feet();const bool Ok=M&&One.Began&&One.Up&&M->Hand<2&&M->Foot<2&&!M->Loose&&M->Over>.8;(Ok?T.Good:T.Bad)++;
   UE_LOG(LogTemp,Display,TEXT("CLIMBTEST %s link %d kind %d limbs %d size %.2f rise %.0f: hands off %.1f (at %.0f/%.2f), feet off %.1f (at %.0f/%.2f), %d of %d over 3 cm, sliding %.1f cm/s, chest %.0f to %.0f from the rungs, %d pictures, over the edge %.2f, in the air %d, %d of %d shots at the head hit, %s, ends %.0f from its place"),Ok?TEXT("good"):TEXT("BAD"),One.Link,One.Kind,One.Limbs,Z->Reach,L.Apex-Nav.Nodes[L.From].Z,M?M->Hand:-1.,M?M->Where[0].X:0,M?M->Where[0].Y:0,M?M->Foot:-1.,M?M->Where[1].X:0,M?M->Where[1].Y:0,M?M->Missed:0,M?M->Hands+M->Feet:0,M&&M->Time>0?M->Slide/M->Time:-1.,M?M->Least:-1.,M?M->Most:-1.,M?M->N:0,M?M->Over:0.,M?M->Loose:0,M?M->Struck:0,M?M->Shots:0,One.Up?TEXT("arrived"):TEXT("DID NOT ARRIVE"),FVector::Dist2D(End,Nav.Point(L.To)));Z->Destroy();}
  T.Run.RemoveAt(i);}
 if(!T.Told&&T.Made&&T.Wait.IsEmpty()&&T.Run.IsEmpty()){T.Told=true;UE_LOG(LogTemp,Display,TEXT("CLIMBTEST DONE %d good, %d bad, %d could not start"),T.Good,T.Bad,T.Lost);PC->ConsoleCommand(TEXT("quit"));}
}
// The pictures, in slow motion: 0 the whole body from the side in the middle, 1 and 2 a hand and a foot close up, 3 and 4 the edge from the side and from behind,
// 5 and 6 on the way over it, 7 three on one ladder, 8 the same from the eyes of somebody who looks down at them.
void AHollow::ClimbShots(UWorld* W,APlayerController* PC,AHollow* Z,int32 Part){
 static TWeakObjectPtr<ACameraActor> Cam;static TWeakObjectPtr<AHollow> Of;static int32 Shot=0;static double Due=0;static bool Ready=false;if(!Z->Climber)return;const FClimber& C=*Z->Climber;const double Now=FPlatformTime::Seconds(),E=C.Way.Edge;
 if(!Cam.IsValid()){Cam=W->SpawnActor<ACameraActor>();Cam->GetCameraComponent()->bConstrainAspectRatio=false;auto L=NewObject<UPointLightComponent>(Cam.Get());L->SetupAttachment(Cam->GetRootComponent());L->SetMobility(EComponentMobility::Movable);L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(14);L->SetAttenuationRadius(1400);L->SetCastShadows(false);L->RegisterComponent();L->SetRelativeLocation(FVector(0,80,60));}
 static const TArray<int32> Plan[3]={{0,1,2,3,4,5,6},{0,3,5},{7,8}};const auto& Mine_=Plan[FMath::Clamp(Part,0,2)];
 if(Of.Get()!=Z){Of=Z;Shot=0;Ready=false;PC->SetViewTarget(Cam.Get());}if(Shot>=Mine_.Num()){UGameplayStatics::SetGlobalTimeDilation(W,1);return;}const int32 k=Mine_[Shot];
 const double At=k<3?E*.5:k<7?C.Way.Top-4:E-60,Over=k==5?.4:k==6?.72:0,Left=At-C.Rise;const bool There=Left<=0&&C.Cross>=Over;UGameplayStatics::SetGlobalTimeDilation(W,There?.01f:Left>60?1.f:.1f);
 const FVector Base=C.Way.Foot,In=C.Way.Into,Right=C.Way.Side,Up(0,0,1),Body=Base+In*(k>4?5:-25)+Up*(FMath::Min(C.Rise,E-20)+(k>4?70:92));FVector Mid=Body,Way=Right-In*.35+Up*.12;double Far=k>4?290:340,Wide=50;
 if(k==1||k==2){int32 i=k==1?HandR:FootR;if(!(C.Holds&(1<<i)))i--;Mid=C.Tip[i]+Up*(k==1?5:-4)+In*4;Way=(i%2?1:-1)*Right*.8-In*.75+Up*.35;Far=75;Wide=45;if(k==2){Way=(i%2?1:-1)*Right-In*.12-Up*.02;Mid=C.Tip[i]-Up*8+In*8;Wide=38;}} // the foot exactly from the side
 if(k==4){Way=-In*.93+Right*.36+Up*.2;}if(k==7){Mid=Base-In*25+Up*FMath::Max(150.,C.Rise-90);Far=620;Way=Right-In*.5+Up*.1;}
 Way.Normalize();FHitResult H;FCollisionQueryParams Skip(NAME_None,false,Z);if(W->LineTraceSingleByObjectType(H,Mid,Mid+Way*Far,FCollisionObjectQueryParams(ECC_WorldStatic),Skip)&&k!=1&&k!=2)Far=FMath::Max(120.,H.Distance-15);
 FVector From=Mid+Way*Far;if(k==8){From=Base+In*16+Up*(E+155);Mid=Base-In*42+Up*(C.Rise-40);Wide=80;}
 Cam->GetCameraComponent()->SetFieldOfView(Wide);Cam->SetActorLocationAndRotation(From,(Mid-From).Rotation());if(!There){Ready=false;return;}if(!Ready){Ready=true;Due=Now+.8;return;}if(Now<Due)return;
 PC->ConsoleCommand(TEXT("shot"));UE_LOG(LogTemp,Display,TEXT("CLIMBTEST picture kind %d, view %d, at %.0f of %.0f, across %.2f, holds %d"),Z->Kind,k,C.Rise,E,C.Cross,C.Holds);Shot++;Ready=false;
}
static const bool ClimbTestOn=[]{FCoreDelegates::OnPostEngineInit.AddLambda([]{if(FParse::Param(FCommandLine::Get(),TEXT("ClimbTest")))FWorldDelegates::OnWorldTickStart.AddLambda([](UWorld* W,ELevelTick,float D){if(W&&W->IsGameWorld())AHollow::ClimbDrill(W,D);});});return true;}();
