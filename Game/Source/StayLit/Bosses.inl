// The boss of each district. Included by Infected.cpp after Specials.inl.
// One kind, Titan, whose Variation is the district it was made for: 6 PATIENT ZERO, 5 THE FOREMAN, 3 THE OPERATOR, 4 THE MOTORMAN.
// Between moves it walks, climbs and strikes like any other infected (Act). A move takes over until it ends.
//          first            second            third
//   6      Volleying acid   Calling others    Charging: one lunge
//   5      Charging wall    Slamming ground   Raging: throws fire
//   3      Slamming scream  Charging bursts   Calling others
//   4      Raging: live arc  Slamming pulse   Calling: whistles down the tunnels
// The Motorman never charges, so no doorway, pit or parked train can catch him in the middle of a move.
// His current runs along the floor: sidestep the arc, jump the pulse, and keep off the track beds, where it spreads.
static constexpr float ArcStep=150,ArcPace=1500,ArcWide=95,ArcLock=.6f,PulseGap=.95f;static constexpr int32 ArcMost=12;
// Where the current runs from here: floor points one step apart, up to the first wall or drop. The same on every machine.
static void ArcLine(const AActor* From,FVector P,const FVector& Way,TArray<FVector>& Out){
 const FCollisionObjectQueryParams Solid(ECC_WorldStatic);const UWorld* W=From->GetWorld();FHitResult H;Out.Reset();Out.Add(P);
 for(int32 i=0;i<ArcMost;i++){
  FVector Next=P+Way*ArcStep;const bool Wall=W->LineTraceSingleByObjectType(H,P+FVector(0,0,75),Next+FVector(0,0,75),Solid);
  if(Wall){if(H.Distance<20)break;Next=P+Way*(H.Distance-4);} // right up to it, so nobody is safe with their back to a wall
  if(!W->LineTraceSingleByObjectType(H,Next+FVector(0,0,75),Next-FVector(0,0,260),Solid))break;
  P=H.ImpactPoint;Out.Add(P);if(Wall)break;}
}
static float ArcSpread(const FVector& A,const FVector& B){return FMath::Max(A.Z,B.Z)<-80?ArcWide*1.6f:ArcWide;} // rails carry it sideways
static constexpr float TitanHarm[]={.7f,1,1.25f,1.55f};
static uint8 TitanMove(int32 Map,int32 Turn){
 static const uint8 Moves[4][3]={{Volleying,Calling,Charging},{Charging,Slamming,Raging},{Slamming,Charging,Calling},{Raging,Slamming,Calling}};
 return Moves[Map==6?0:Map==5?1:Map==4?3:2][Turn%3];
}
// Seconds of warning before a move does anything.
static float TitanWarning(int32 Map,uint8 Move){
 if(Map==4)return Move==Calling?1.4f:1.25f;
 switch(Move){case Volleying:return 1.f;case Calling:return 1.4f;case Raging:return .9f;case Slamming:return Map==3?1.15f:.95f;case Charging:return Map==6?.65f:Map==5?1.f:.8f;}return 1;
}
bool AHollow::TitanStep(float D,AField* S){
 const bool Late=Health*2<Full;const int32 Map=Variation;auto Hunted=Cast<ARunner>(Prey.Get());const FVector Pos=GetActorLocation();
 if(Late&&!Wrath){
  Wrath=true;Pace*=1.4f;TrickCool=.6f;S->Effect(FxScream,Pos+FVector(0,0,90),Pos,900);UE_LOG(LogTemp,Display,TEXT("BOSS second phase with %d of %d"),Health,Full);
 }
 const auto End=[&](float Rest){Trick=NoTrick;TrickFor=0;TrickStep=0;TrickCool=Rest*(Late?.62f:1.f);Struck=false;Stuck=0;Steer=0;};
 if(Climbing||Mood==Staggered||Mood==Rising){if(Trick)End(2);return false;}
 if(!Trick){
  if((TrickCool-=D)>0||Mood!=Hunting||Fall!=0||Ledge||!Hunted||Hunted->Life<=0)return false;
  const FVector To=Hunted->GetActorLocation()-Pos;const double Gap=To.Size2D(),High=FMath::Abs(To.Z);const bool View=Sees(Hunted);
  const auto Open=[&]{return View&&High<150&&(!S->TownNav.IsValid()||S->TownNav->Sight(Feet(),Hunted->GetActorLocation()-FVector(0,0,Hunted->GetCapsuleComponent()->GetScaledCapsuleHalfHeight())));};
  // Moves take turns. One that would be wasted from here is passed over.
  for(int32 i=0;i<3;i++){
   const uint8 Move=TitanMove(Map,NextMove+i);bool Fits=false;
   switch(Move){
   case Volleying:Fits=View&&Gap>420&&Gap<2700;break;
   case Raging:Fits=View&&Gap>380&&Gap<(Map==4?1650:2500)&&(Map!=4||High<230);break;
   case Calling:Fits=Gap<3500&&S->Extra<FMath::Min(30,6+2*S->Wave);break;
   case Slamming:Fits=High<190&&Gap<(Map==3?640:Map==4?430:360)&&View;break;
   case Charging:Fits=Gap>(Map==6?230:330)&&Gap<(Map==6?760:Map==5?2200:1700)&&Open();break;}
   if(!Fits)continue;
   NextMove=(NextMove+i+1)%3;Trick=Move;TrickFor=0;TrickStep=0;Struck=false;TrickAt=Hunted->GetActorLocation();ForceNetUpdate();
   if(Move==Calling)S->Effect(FxScream,Pos+FVector(0,0,90),Pos,1200);
   break;
  }
  if(!Trick){TrickCool=.3f;return false;}
  if(Map==4)UE_LOG(LogTemp,Display,TEXT("BOSS move %d from %.0f away"),Trick,Gap);
 }
 // ---- a move is running: Act is skipped, so its clocks run here
 Cool-=D;Age+=D;Shock=FMath::Max(0.f,Shock-70*D);Idle=Laps=0;TrickFor+=D;
 const float Warn=TitanWarning(Map,Trick),T=TrickFor-Warn,Skill=TitanHarm[FMath::Clamp(S->Difficulty,0,3)];
 const FVector Mark_=Hunted?Hunted->GetActorLocation():TrickAt;FVector Way=FVector::ZeroVector;float Speed=0;
 const auto Face=[&](const FVector& To,float Rate){const FVector W=(To-Pos).GetSafeNormal2D();if(!W.IsNearlyZero())SetActorRotation(FMath::RInterpTo(GetActorRotation(),FRotator(0,W.Rotation().Yaw,0),D,Rate));};
 const auto Sole=[](const ARunner* R){return R->GetActorLocation()-FVector(0,0,R->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());};
 // Running into someone: hurts once for each rush and throws them aside.
 const auto Ram=[&](int32 Harm,const FVector& Along){
  if(Struck)return;
  for(TActorIterator<ARunner> R(GetWorld());R;++R){
   if(R->Life<=0||R->Immunity>0||!R->GetController())continue;const FVector To=R->GetActorLocation()-GetActorLocation();
   if(To.Size2D()>135||FMath::Abs(To.Z)>170||(To.GetSafeNormal2D()|Along)<.1||!Clear(R->GetActorLocation()))continue;
   Struck=true;R->Hurt(FMath::RoundToInt(Harm*Skill),Pos);if(R->Life>0){const FVector Side(-Along.Y,Along.X,0);R->LaunchCharacter(Along*360+Side*((To|Side)>0?320:-320)+FVector(0,0,190),true,true);}
  }
 };
 const auto Flame=[&](const FVector& At,float Left,float Radius){AField::FAcid A;A.P=At;A.Left=Left;A.Radius=Radius;A.Harm=FMath::Max(1,FMath::RoundToInt(5*Skill));S->Acids.Add(A);S->Effect(FxFire,At,At+FVector(0,0,Left),Radius);};
 const auto Lead=[&](float Flight,float Loose){ // where they will be, give or take
  FVector At=Hunted?Sole(Hunted)+Hunted->GetVelocity()*FVector(1,1,0)*Flight*.55:TrickAt-FVector(0,0,90);const float A=FMath::FRandRange(0.f,2*PI);At+=FVector(FMath::Cos(A),FMath::Sin(A),0)*Loose*FMath::Sqrt(FMath::FRand());
  FHitResult Floor;if(GetWorld()->LineTraceSingleByObjectType(Floor,At+FVector(0,0,70),At-FVector(0,0,400),FCollisionObjectQueryParams(ECC_WorldStatic)))At=Floor.ImpactPoint;return At;};
 const FVector Mouth=Pos+FVector(0,0,75*Reach)+GetActorForwardVector()*45;
 switch(Trick){
 case Volleying:{
  Face(Mark_,5);const int32 Shots=Late?5:3;
  if(T>=.3f*TrickStep&&TrickStep<Shots){const float Flight=FMath::Clamp(float(FVector::Dist2D(Pos,Mark_))/1150,.7f,1.7f);S->Lob(Mouth,Lead(Flight,TrickStep?210:60),Flight,165,FMath::RoundToInt(15*Skill),TrickStep%2==0);TrickStep++;}
  if(T>.3f*Shots+.5f)End(5);break;}
 case Raging:{
  if(Map==4){ // the line is set a moment before it runs, and he stands still until it has
   if(T<-ArcLock){Face(Mark_,6);break;}
   if(!TrickStep){TrickStep=1;TrickAt=(Mark_-Pos).GetSafeNormal2D();if(TrickAt.IsNearlyZero())TrickAt=GetActorForwardVector();}
   SetActorRotation(FRotator(0,TrickAt.Rotation().Yaw,0));
   if(T>=0){if(T-D<0&&Hunted&&FParse::Param(FCommandLine::Get(),TEXT("BossTest"))){TArray<FVector> L;ArcLine(this,Feet(),TrickAt,L);UE_LOG(LogTemp,Display,TEXT("BOSS arc from %s, %d steps to %s, player %s"),*Feet().ToCompactString(),L.Num()-1,*L.Last().ToCompactString(),*Sole(Hunted).ToCompactString());}
    TArray<TPair<FVector,FVector>> Live;TArray<FVector> Line;const int32 Side=Late?1:0;
    for(int32 k=-Side;k<=Side;k++){ArcLine(this,Feet(),FRotator(0,28*k,0).RotateVector(TrickAt),Line);
     for(int32 i=1;i<Line.Num();i++){const float When=i*ArcStep/ArcPace;if(When>T-D&&When<=T)Live.Add({Line[i-1],Line[i]});}}
    if(Live.Num()){TArray<ARunner*> All;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->Immunity<=0&&R->GetController())All.Add(*R);
     for(auto R:All){const FVector Q=Sole(R);for(const auto& L:Live){
      const FVector Along=(L.Value-L.Key)*FVector(1,1,0);const double K=((Q-L.Key)|Along)/FMath::Max(1.,Along.SizeSquared());if(K<0||K>=1)continue;
      const FVector At=FMath::Lerp(L.Key,L.Value,K);if(FVector::Dist2D(At,Q)>ArcSpread(L.Key,L.Value)||FMath::Abs(At.Z-Q.Z)>60)continue;
      R->Hurt(FMath::RoundToInt(26*Skill),At);break;}}}
   }
   if(T>ArcMost*ArcStep/ArcPace+.1f)End(4.2f);break;
  }
  Face(Mark_,5);const int32 Shots=Late?4:2;
  if(T>=.35f*TrickStep&&TrickStep<Shots){const float Flight=FMath::Clamp(float(FVector::Dist2D(Pos,Mark_))/1100,.75f,1.7f);const FVector At=Lead(Flight,TrickStep?260:60);S->Lob(Mouth,At,Flight,150,FMath::RoundToInt(13*Skill),false);Embers.Add({At,T+Flight});TrickStep++;}
  // The fire starts where each one lands.
  for(int32 i=Embers.Num()-1;i>=0;i--)if(T>=Embers[i].Value){Flame(Embers[i].Key,Late?9:6,150);Embers.RemoveAt(i);}
  if(TrickStep>=Shots&&Embers.IsEmpty())End(4.5f);break;}
 case Calling:
  Face(Mark_,2);if(T>=0&&!TrickStep){TrickStep=1;const int32 Came=S->Summon(Mark_,Late?6:4);UE_LOG(LogTemp,Display,TEXT("BOSS called %d"),Came);}
  if(T>.8f)End(5.5f);break;
 case Slamming:
  if(T<-.25f)Face(Mark_,3.5f);
  if(Map==4){ // through the floor: anyone off the ground at that moment is spared. Two in a row when he is angry.
   if(TrickStep<(Late?2:1)&&T>=TrickStep*PulseGap){
    TrickStep++;const float Wide=Late?600:520;const FVector At=Feet()+FVector(0,0,14);S->Effect(FxShock,At,At,Wide);
    TArray<ARunner*> All;for(TActorIterator<ARunner> R(GetWorld());R;++R)All.Add(*R);
    for(auto R:All)if(R->Life>0&&R->Immunity<=0&&R->GetController()&&!R->GetCharacterMovement()->IsFalling()&&FVector::Dist2D(R->GetActorLocation(),Pos)<Wide&&FMath::Abs(Sole(R).Z-At.Z)<150&&Clear(R->GetActorLocation())){R->Shaken=1.5f;R->Hurt(FMath::RoundToInt(22*Skill),At);}
   }
   if(T>(Late?PulseGap:0)+.7f)End(4.5f);break;
  }
  if(T>=0&&!TrickStep){
   TrickStep=1;
   if(Map==3){
    const float Wide=Late?820:680;const FVector At=Pos+FVector(0,0,40);S->Effect(FxShock,At,At,Wide);S->Blast(At,Wide,FMath::RoundToInt(24*Skill),0,nullptr,this);
    for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Life>0&&R->Immunity<=0&&FVector::Dist(R->GetActorLocation(),Pos)<Wide&&Clear(R->GetActorLocation())){R->Shaken=1.6f;R->LaunchCharacter((R->GetActorLocation()-Pos).GetSafeNormal2D()*620+FVector(0,0,210),true,true);}
   }else{
    const float Wide=Late?500:420;const FVector At=Feet()+GetActorForwardVector()*70+FVector(0,0,25);S->Effect(FxSlam,At,At,Wide);S->Blast(At,Wide,FMath::RoundToInt(42*Skill),0,nullptr,this);
    if(Late)for(int32 i=0;i<4;i++)Flame(Feet()+FRotator(0,GetActorRotation().Yaw+45+90*i,0).Vector()*260,5,120);
   }
  }
  if(T>.8f)End(4.5f);break;
 case Charging:{
  const int32 Rushes=Map==3?(Late?5:3):1;const float Run=Map==3?.27f:Map==6?.55f:2.f,Rest=Map==3?.36f:.4f,Part=Run+Rest,In=T-TrickStep*Part;
  // The line is set a moment before it runs, so a late sidestep works.
  if(In<-.2f){Face(Mark_,7);TrickAt=(Mark_-Pos).GetSafeNormal2D();
   if(Map==3&&TrickStep<Rushes-1)TrickAt=FRotator(0,TrickStep%2?-34:34,0).RotateVector(TrickAt);Struck=false;break;}
  if(TrickAt.SizeSquared()>1.5)TrickAt=GetActorForwardVector(); // knew no line yet
  if(In<0){Face(Pos+TrickAt*300,9);break;}
  if(In<Run){
   SetActorRotation(FRotator(0,TrickAt.Rotation().Yaw,0));Speed=Map==3?1500:Map==6?1000:Late?1080:930;
   const FVector Was=Pos;Walk(TrickAt,Speed,D,S);if(IsActorBeingDestroyed())return true;Stuck=0;
   const double Gone=(GetActorLocation()-Was)|TrickAt;Ram(Map==5?36:Map==6?28:20,TrickAt);
   if(Map==5){
    if(Late&&(Retry-=D)<=0){Retry=.24f;if(Fall==0)Flame(Feet(),4,110);}
    // Into a wall: he is the one who pays for it.
    Crash=D>0&&Gone<Speed*D*.3?Crash+D:0;
    if(Crash>.07f&&In>.12f){
     Crash=0;const FVector At=GetActorLocation()+TrickAt*60;S->Effect(FxSlam,At,At,170);End(3.4f);Shock=0;Become(Staggered,2.3f);UE_LOG(LogTemp,Display,TEXT("BOSS hit a wall"));ForceNetUpdate();
    }
   }
   return true;
  }
  // Between rushes he picks the next line.
  if(In<Part-.12f&&TrickStep+1<Rushes){Face(Mark_,12);TrickAt=(Mark_-Pos).GetSafeNormal2D();if(TrickStep+1<Rushes-1)TrickAt=FRotator(0,TrickStep%2?34:-34,0).RotateVector(TrickAt);}
  if(In>=Part){if(++TrickStep>=Rushes)End(Map==6?4.2f:5);else Struck=false;}
  break;}
 }
 if(!Trick)ForceNetUpdate();
 Walk(Way,Speed,D,S);return true;
}
// The Motorman's cap: built here, in the rest pose, and hung on the head bone.
static void MotorCap(AHollow* Z){
 const auto Rig=FRig::For(Z->Mesh->GetSkeletalMeshAsset());if(!Rig||Hosting()||Z->FindComponentByClass<UProceduralMeshComponent>())return;const int32 Bone=Rig->Bone[SHead];if(Bone<0)return;
 TArray<FVector> P;TArray<int32> I;TArray<FColor> C;constexpr int32 N=28;const FColor Blue(7,9,18),Band(4,4,6),Peak(3,3,4),Brass(120,84,28);
 const auto Quad=[&](const FVector& A,const FVector& B,const FVector& D,const FVector& E,FColor T){const int32 S=P.Num();P.Append({A,B,D,E});C.Append({T,T,T,T});I.Append({S,S+1,S+2,S,S+2,S+3,S,S+2,S+1,S,S+3,S+2});}; // both sides
 const auto Ring=[](float A,float Wide,float Z_,float Lean){const float X=FMath::Cos(A),Y=FMath::Sin(A);return FVector(X*10.9*Wide+2,Y*9.2*Wide,Z_+X*Lean);};
 static const float Shape[][3]={{1,14.6f,0},{1.01f,17.2f,.2f},{1.02f,17.5f,.2f},{1.34f,20,.9f},{1.30f,21,1},{.55f,21.9f,.6f},{0,21.8f,0}};
 for(int32 k=0;k+1<int32(UE_ARRAY_COUNT(Shape));k++)for(int32 i=0;i<N;i++){const float A=2*PI*i/N,B=2*PI*(i+1)/N;const auto& U=Shape[k];const auto& V=Shape[k+1];Quad(Ring(A,U[0],U[1],U[2]),Ring(B,U[0],U[1],U[2]),Ring(B,V[0],V[1],V[2]),Ring(A,V[0],V[1],V[2]),k==0?Band:Blue);}
 for(int32 i=0;i<12;i++){const auto Lip=[&](int32 j,float Out){const float A=(j/12.f*2-1)*1.15f,K=FMath::Cos(A/1.15f*PI*.5f);FVector Q=Ring(A,1+Out*(.12f+.48f*K),15,0);Q.Z-=Out*(.6f+1.7f*K);return Q;};Quad(Lip(i,0),Lip(i+1,0),Lip(i+1,1),Lip(i,1),Peak);}
 Quad(FVector(13.9,-1.7,17),FVector(13.9,1.7,17),FVector(16.6,1.4,19.8),FVector(16.6,-1.4,19.8),Brass);
 TArray<FVector> Nor;TArray<FVector2D> Uv;TArray<FProcMeshTangent> Tan;Nor.Init(FVector::UpVector,P.Num());Uv.Init(FVector2D(.5,.5),P.Num());const FVector Mid(2,0,12);
 for(int32 i=0;i+3<P.Num();i+=4){FVector Q=FVector::CrossProduct(P[i+1]-P[i],P[i+2]-P[i]).GetSafeNormal();if(Q.IsZero())Q=FVector::UpVector;if((Q|(P[i]-Mid))<0)Q=-Q;for(int32 k=0;k<4;k++)Nor[i+k]=Q;}
 auto Cap=NewObject<UProceduralMeshComponent>(Z);Cap->CreateMeshSection(0,P,I,Nor,Uv,C,Tan,false);if(auto M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Night/M_Base.M_Base")))Cap->SetMaterial(0,M);
 Cap->SetCollisionEnabled(ECollisionEnabled::NoCollision);Cap->SetupAttachment(Z->Mesh,Z->Mesh->GetBoneName(Bone));const FTransform& Head=Rig->Rest[Bone];
 Cap->SetRelativeTransform(FTransform(Rig->Face,Head.GetLocation())*Head.Inverse());Cap->RegisterComponent();
}
void AHollow::TitanDress(){
 const int32 Map=Variation;const float Was=Mesh->GetComponentScale().X,Size=1.42f;Mesh->SetWorldScale3D(FVector(Size));Leg*=Size/FMath::Max(.1f,Was);Reach=Size;Bias*=.3f;
 const FLinearColor Flesh=Map==4?FLinearColor(.34f,.36f,.42f):Map==6?FLinearColor(.62f,.86f,.50f):Map==5?FLinearColor(.17f,.11f,.09f):FLinearColor(.58f,.74f,.95f),Cloth=Map==4?FLinearColor(.10f,.13f,.24f):Map==6?FLinearColor(.55f,.66f,.60f):Map==5?FLinearColor(.16f,.12f,.10f):FLinearColor(.16f,.20f,.28f);
 for(auto M:Skins){M->SetVectorParameterValue(TEXT("Flesh"),Flesh);M->SetVectorParameterValue(TEXT("Cloth"),Cloth);M->SetScalarParameterValue(TEXT("Gore"),Map==6?.55f:.6f);}
 if(auto A=Cast<UInfectedAnim>(Mesh->GetAnimInstance())){A->Want.Girth=Map==3?1.05f:Map==4?1.18f:1.36f;A->Want.Limbs=Map==3?1.12f:Map==4?1.38f:1.3f;}
 if(Map==4)MotorCap(this);
 if(!Night::Hosting()&&!FindComponentByClass<UPointLightComponent>()){
  auto L=NewObject<UPointLightComponent>(this);L->SetupAttachment(Hull);L->SetRelativeLocation(FVector(95,0,70));L->SetLightColor(Map==4?FLinearColor(.42f,.70f,1):Map==6?FLinearColor(.45f,1,.2f):Map==5?FLinearColor(1,.38f,.08f):FLinearColor(.25f,.65f,1));
  L->SetAttenuationRadius(620);L->SetSourceRadius(20);L->SetCastShadows(false);L->SetIntensity(500);L->RegisterComponent();
 }
}
// What the Motorman's current looks like. Drawn from where he stands and faces, so nothing extra is sent.
static void MotorLook(AHollow* Z,AGunFX* F,uint8 Trick,float T,bool Late,float D,float& Next){
 if(!F||(Next-=D)>0)return;Next=.06f;const FVector Pos=Z->GetActorLocation(),Sole=Pos-FVector(0,0,Z->Hull->GetScaledCapsuleHalfHeight());const auto Any=[](float A,float B){return FMath::FRandRange(A,B);};
 const FLinearColor Blue(.30f,.62f,1);
 if(FMath::FRand()<(Late?.55f:.25f))F->Jolt(Pos+FVector(Any(-30,30),Any(-30,30),Any(-40,95)),Pos+FVector(Any(-48,48),Any(-48,48),Any(-85,100)));
 if(Trick==Raging&&T>=-ArcLock){
  TArray<FVector> Line;const int32 Side=Late?1:0;const float Front=T*ArcPace/ArcStep;
  for(int32 k=-Side;k<=Side;k++){
   ArcLine(Z,Sole,FRotator(0,28*k,0).RotateVector(Z->GetActorForwardVector()),Line);const FVector Lift(0,0,7);
   if(T<0)for(int32 i=1,From=0;i<Line.Num();i++){ // the warning: both edges of the lane it is about to take, and a crackle down the middle
    const FVector Across=FVector::CrossProduct((Line[i]-Line[i-1]).GetSafeNormal2D(),FVector::UpVector)*ArcSpread(Line[i-1],Line[i]);
    if(i==Line.Num()-1||FMath::Abs(Line[i+1].Z-Line[i].Z)>6){for(int32 e:{-1,1})F->Trace(Line[From]+Lift+Across*e,Line[i]+Lift+Across*e,4);From=i+1<Line.Num()&&FMath::Abs(Line[i+1].Z-Line[i].Z)>6?i+1:i;}
    if(FMath::FRand()<(Late?.12f:.3f)){const FVector P=FMath::Lerp(Line[i-1],Line[i],double(Any(0,.5f)))+Lift;F->Jolt(P,P+(Line[i]-Line[i-1])*.5+Across*Any(-.5f,.5f));}
    if(i%4==2)F->Glimmer(Line[i]+FVector(0,0,24),Blue,420,340);
   }else for(int32 i=1;i<Line.Num();i++)if(i<=Front+1&&i>Front-(Late?1.4f:2.2f)){
    const FVector A=Line[i-1]+Lift,B=Line[i]+Lift,Across=FVector::CrossProduct((B-A).GetSafeNormal2D(),FVector::UpVector)*ArcSpread(Line[i-1],Line[i])*.8;
    F->Jolt(A,B);F->Jolt(A+Across*Any(.4f,1),B-Across*Any(0,.8f));if(!Late){F->Jolt(A-Across*Any(.4f,1),B+Across*Any(0,.8f));F->Jolt((A+B)*.5,(A+B)*.5+FVector(Any(-30,30),Any(-30,30),Any(60,130)));}F->Glimmer(B+FVector(0,0,40),Blue,5200,560);
   }
  }
 }
 if(Trick==Slamming&&T<(Late?PulseGap:0)){ // the ring shows how far it will reach; a second one closes in on him as the pulse comes
  const float Wide=Late?600:520,Wind=FMath::Clamp(T<0?1+T/1.25f:T/PulseGap,0.f,1.f);static int32 Half=0;Half^=1;
  const auto Chord=[&](float R,float Turn,float Part){const FVector P=Sole+FRotator(0,Turn,0).Vector()*R+FVector(0,0,8),Q=Sole+FRotator(0,Turn+Part,0).Vector()*R+FVector(0,0,8);F->Jolt(P,Q);};
  for(int32 i=0;i<12;i++)F->Trace(Sole+FRotator(0,i*30,0).Vector()*Wide+FVector(0,0,8),Sole+FRotator(0,(i+1)*30,0).Vector()*Wide+FVector(0,0,8),4); // steady, so it reads at a glance; Trace skips anything under 250
  for(int32 i=0;i<6;i++)Chord(Wide,(i*2+Half)*30,30);
  for(int32 i=0;i<3;i++)Chord(Wide*(1-Wind)*.9f+40,Any(0,360),26);
  F->Glimmer(Sole+FVector(0,0,50),Blue,900+4200*Wind*Wind,Wide*1.1f);
 }
 if(Trick==Calling)F->Glimmer(Pos+FVector(0,0,110),FLinearColor(1,.85f,.6f),1500,600);
}
void AHollow::TitanLook(float D){
 auto F=AGunFX::Get(this);const int32 Map=Variation;const FVector At=GetActorLocation()+FVector(0,0,70);
 if(TitanSeen!=Trick){
  TitanSeen=Trick;TrickSeen=0;
  if(F)switch(Trick){
  case Volleying:F->At(F->Vary(TEXT("Feed"),3),At,1.3f,.6f,2);break;
  case Charging:F->At(F->Vary(TEXT("Alert"),4),At,1.4f,Map==3?.85f:.58f,2);break;
  case Slamming:F->At(Map==3?TEXT("HordeCall"):*F->Vary(TEXT("ZombieAttack"),4),At,1.4f,Map==3?1.45f:.55f,2);break;
  case Raging:F->At(F->Vary(TEXT("ZombieAttack"),4),At,1.4f,.62f,2);break;}
 }
 TrickSeen+=D;const float Warn=TitanWarning(Map,Trick),T=TrickSeen-Warn;const bool Late=Health*2<Full;
 if(Map==4){MotorLook(this,F,Trick,T,Late,D,EmberFor);
  if(!HasAuthority()&&Trick==Slamming)for(int32 k=0;k<(Late?2:1);k++)if(T>=k*PulseGap&&T-D<k*PulseGap)if(auto PC=GetWorld()->GetFirstPlayerController())if(auto R=Cast<ARunner>(PC->GetPawn()))if(R->Life>0&&R->Immunity<=0&&!R->GetCharacterMovement()->IsFalling()&&FVector::Dist2D(R->GetActorLocation(),GetActorLocation())<(Late?600:520)&&Clear(R->GetActorLocation()))R->Shaken=1.5f;}
 // Scream: each player's own game slows its own survivor, so the server and the client agree.
 if(!HasAuthority()&&Map==3&&Trick==Slamming&&T>=0&&T-D<0)if(auto PC=GetWorld()->GetFirstPlayerController())if(auto R=Cast<ARunner>(PC->GetPawn()))if(R->Life>0&&FVector::Dist(R->GetActorLocation(),GetActorLocation())<(Late?820:680)&&Clear(R->GetActorLocation()))R->Shaken=1.6f;
 const float Now=GetWorld()->GetTimeSeconds(),Wind=Trick?FMath::Clamp(TrickSeen/Warn,0.f,1.f):0;
 if(auto L=FindComponentByClass<UPointLightComponent>()){
  const float Beat=Map==5?.8f+.2f*FMath::Sin(Now*17)*FMath::Sin(Now*7.3f):Map==3?(FMath::Sin(Now*23)>.92f?.3f:1.f):Map==4?(FMath::Sin(Now*31)*FMath::Sin(Now*12.7f)>.3f?.35f:1.f):.85f+.15f*FMath::Sin(Now*3);
  L->SetIntensity((Late?900:500)*Beat*(1+2.5f*Wind*Wind));
 }
 if(F&&Map==5&&(EmberFor-=D)<=0){EmberFor=.07f;F->Embers(GetActorLocation()+FVector(FMath::FRandRange(-24.f,24.f),FMath::FRandRange(-24.f,24.f),FMath::FRandRange(-50.f,95.f)),Trick==Charging&&T>0?1.6f:Late?1.2f:.8f);}
 auto A=Cast<UInfectedAnim>(Mesh->GetAnimInstance());if(!A||!Trick)return;FInfectedPose& W=A->Want;
 // Lean back through the warning, then throw everything forward.
 const float Snap=T<0?0:FMath::Exp(-T*3.5f);float Tilt=0,Nod=0;
 switch(Trick){
 case Volleying:case Raging:{if(Map==4){Tilt=T<0?26*Wind:-38*Snap;Nod=T<0?14*Wind:-10*Snap;break;}const float Beat=T<0?0:FMath::Abs(FMath::Sin(T*PI/(Trick==Raging?.35f:.3f)));Tilt=T<0?24*Wind:-16*Beat;Nod=T<0?20*Wind:-10*Beat;break;}
 case Calling:Tilt=26*Wind;Nod=30*Wind;break;
 case Slamming:Tilt=T<0?30*Wind:-46*Snap;Nod=T<0?18*Wind:-12*Snap;break;
 case Charging:Tilt=T<0?-20*Wind:-30;Nod=14;break;}
 W.Torso=FRotator3f(Tilt,0,0).Quaternion()*W.Torso;W.Skull=FRotator3f(Nod*.6f,0,0).Quaternion()*W.Skull;W.Jaw=1.3f;
 if(Trick==Slamming||Trick==Raging||(Trick==Charging&&T<0)){ // arms go up with the warning and come down on the beat
  const float Frames=Clips()[HookClip].Frames;W.Upper=HookClip;W.UpperFrame=T<0?Frames*.38f*Wind:FMath::Min(Frames-1,Frames*(.38f+T*1.1f));W.UpperWeight=FMath::Min(1.f,Wind*3)*(T<.7f?1.f:FMath::Max(0.f,1-(T-.7f)*4));
 }
}
void AHollow::TitanDeath(AField*){Trick=NoTrick;Impact=FVector(Impact)*.5;}
// Flames licking off a body, for one that burns.
void AGunFX::Embers(const FVector& Point,float Strength){
 const auto Any=[](float A,float B){return FMath::FRandRange(A,B);};
 for(int32 i=0;i<2;i++){FMote M;M.P=Point+FMath::VRand()*9;M.V=FVector(Any(-18,18),Any(-18,18),Any(70,170));M.Life=Any(.4f,.95f);M.Size=Any(.3f,.7f)*Strength;M.Drag=.8f;M.Fall=-60;M.Streak=true;M.C=FColor(255,uint8(Any(90,170)),30,230);Emit(Spark,M);}
 if(FMath::FRand()<.5f){FMote M;M.P=Point;M.V=FVector(Any(-10,10),Any(-10,10),Any(50,110));M.Life=Any(.5f,1.1f);M.Size=Any(6,10)*Strength;M.Grow=Any(12,26);M.Drag=1.2f;M.Fall=-30;M.Turn=Any(0,360);M.Spin=Any(-30,30);M.Seed=Any(0,1);M.C=FColor(44,30,24,uint8(Any(50,95)));Emit(Smoke,M);}
}
