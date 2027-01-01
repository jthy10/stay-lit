// THE OPERATOR AS A SOLDIER. Included inside FBossKit (BossKit.inl) after BossOperator.inl, all static. lit.Operator 1 switches him to this, 0 is his old duel.
// What he knows, where he goes and when he shoots is decided in Tactics.cpp, which is not tied to him. Here is what he does with his body and his guns.
//   Gun      bursts from behind cover. The laser comes first and settles on you: break the line, run sideways, or hurt him and he ducks back.
//            With an empty rifle, or up close, the handgun. He loads behind something, and while he loads everything hurts him more.
//   Hands    whoever stands beside him gets a fist, another one and the butt of the gun. Each is seen coming; a step back is enough.
//   Tackle   (lit.OperatorHands 1) out of a rush or from behind he throws somebody down and sits on them. Jump key: fight back. A mate can shoot him off.
//            Never the same one twice running, never somebody who is nearly dead, and it kills nobody.
//   After a tackle, a long burst or a change of stage he is off balance for a moment.
// Told to every machine through Grip: X = what he looks like (bits below) + 64*what he has just decided + 1024*a count, Y = what his hands do, Z = who he sits on.
enum EOpLook:int32 {OpSmall=1,OpRight=2,OpLeft=4,OpPistol=8,OpLoads=16,OpNew=32};
enum EOpHand:int32 {HandNone,HandJab,HandCross,HandButt,HandLunge,HandOver,HandOpen,HandSmoke};
struct FDuel {
 FFighter Head;int32 Hand=HandNone,Blows=0,Stage=0,Calls=0,Said=0,Fired=0,Mashed=0,Need=0,Hits=0,Loop=0;float T=0,Rest=0,Stood=0,NoWay=0,OpenFor=0,Next=0,Bite=0,Flinch=0,ShotAt=-99;bool Done=false,Air=false,Began=false,Aims=false;float Nearest=9999;double Tackled=-99,Ducks=-99;
 TWeakObjectPtr<ARunner> Held,Before;FVector Off=FVector::ZeroVector,StoodAt=FVector::ZeroVector;int32 Was=0;uint8 Step=255;
 // for tests: harm done with the rifle, the handgun, fists and on the ground, tackles and how they ended
 int32 Harm[4]={0,0,0,0},Tackles=0,Thrown=0,Lunges=0,Aimed=0,Ducked=0;
};
static FDuel& DuelOf(const AHollow* Z){
 static TMap<TWeakObjectPtr<const AHollow>,TUniquePtr<FDuel>> All;if(auto Found=All.Find(Z))return **Found;
 for(auto It=All.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();return *All.Add(Z,MakeUnique<FDuel>());}
static int32 Town(const AHollow* Z){const auto S=Z->GetWorld()->GetGameState<AField>();return S?S->District:-1;}
static bool Soldiers(const AHollow* Z){return Z&&Z->Kind==Titan&&Z->Variation==3&&!Z->Ride&&(Z->HasAuthority()?OperatorOn(Town(Z)):(int32(Z->Grip.X)&OpNew)!=0);}
// How much life somebody has left. In the test fights both lives are counted beside the game.
static inline float Trial=-1;static float LifeOf(const ARunner* R){return Trial>=0?Trial:float(R->Life);}
static constexpr float PunchWait=.5f,ButtSwing=.58f,LungeWait=.42f,LungeRun=.6f,OverMost=4.2f;static constexpr int32 OverLeave=18; // OverLeave: what somebody on the ground keeps in any case
static TWeakObjectPtr<AHollow>& Sitter(){static TWeakObjectPtr<AHollow> Who;return Who;} // the one who sits on somebody, if there is one
static bool Floored(const AHollow* Z,const ARunner* R){return Z&&R&&Z->Health>0&&Z->Kind==Titan&&Z->Variation==3&&int32(Z->Grip.Y)==HandOver&&R->Life>0&&R->GetPlayerState()&&int32(Z->Grip.Z)==R->GetPlayerState()->GetPlayerId()+1;}
// Keeps somebody where they are, on the server and in their own game, for as long as he is on them. Lets go by itself, whatever becomes of him.
static void Down(AHollow* Z,ARunner* R){
 UWorld* W=Z->GetWorld();TSharedRef<FTimerHandle> H=MakeShared<FTimerHandle>();
 W->GetTimerManager().SetTimer(*H,[H,Z_=TWeakObjectPtr<AHollow>(Z),R_=TWeakObjectPtr<ARunner>(R),W_=TWeakObjectPtr<UWorld>(W)]{
  auto Who=R_.Get();if(Who&&Floored(Z_.Get(),Who)){auto M=Who->GetCharacterMovement();M->MaxWalkSpeed=M->MaxWalkSpeedCrouched=1;M->JumpZVelocity=150;Pinned(Who);TapWatch(Who);return;}
  if(Who){PinBook.Remove(Who);Who->GetCharacterMovement()->JumpZVelocity=730;Who->ApplyGait(Who->GaitMode);}FTimerHandle Own=*H;if(auto World=W_.Get())World->GetTimerManager().ClearTimer(Own);
 },.016f,true,0);}
// One round. What is in the way stops it, walls and bodies alike.
static void OpShoot(AHollow* Z,FMind& M,FDuel& Q,AField* S,bool Small){
 const FVector Back=Z->GetActorLocation()+FVector(0,0,Z->Crouch>.5f?40:70),Way=FMath::VRandCone((M.Aim-Back).GetSafeNormal(),FMath::DegreesToRadians(Small?1.5f:1.15f)),Muz=Back+Way*85;FVector End=Back+Way*6000;FHitResult H;
 TArray<FShotMark> Marks;FShotMark& K=Marks.AddDefaulted_GetRef();const bool Met=Ray(Z->GetWorld(),Back,End,H);if(Met)End=H.ImpactPoint;K.Point=End;K.Normal=Met?H.ImpactNormal:FVector::UpVector;K.Surface=Met?BossSurface(H):uint8(ESurface::None);
 ARunner* Struck=nullptr;double Near=1e18;FVector At=End;
 for(TActorIterator<ARunner> R(Z->GetWorld());R;++R){if(!Up(*R))continue;const FVector C=R->GetActorLocation();const double Half=R->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-34;FVector A,B;
  FMath::SegmentDistToSegmentSafe(Back,End,C-FVector(0,0,Half),C+FVector(0,0,Half),A,B);if(FVector::DistSquared(A,B)<FMath::Square(36.)&&FVector::DistSquared(A,Back)<Near){Near=FVector::DistSquared(A,Back);Struck=*R;At=A;}}
 if(Struck){K.Point=At;K.Surface=uint8(ESurface::Flesh);int32& Sum=M.Dealt.FindOrAdd(Struck);const float Skill=TitanHarm[FMath::Clamp(S->Difficulty,0,3)];const int32 Harm=FMath::Min(FMath::RoundToInt32((Small?20:28)*FMath::Max(1.f,Skill))-Sum,FMath::RoundToInt32((Small?8:7)*Skill));
  if(Harm>0&&Struck->Immunity<=0){Sum+=Harm;Q.Harm[Small]+=Harm;Struck->Hurt(Harm,Z->GetActorLocation());}}
 S->Volley(nullptr,Muz,Small?2:5,Marks);Q.Head.Shot_();if(Small)Q.Head.Rounds++; // the handgun never runs out, it is only weaker
}
// A blow with the hands. True when it met somebody.
static bool OpBlow(AHollow* Z,FDuel& Q,AField* S,double Reach,int32 Harm,double Push){
 const FVector Pos=Z->GetActorLocation();bool Met=false;TArray<ARunner*> All;for(TActorIterator<ARunner> O(Z->GetWorld());O;++O)All.Add(*O);
 for(auto O:All){const FVector To=O->GetActorLocation()-Pos;if(!Up(O)||O->Immunity>0||To.Size2D()>Reach||FMath::Abs(To.Z)>130||(To.GetSafeNormal2D()|Z->GetActorForwardVector())<.55||!Z->Clear(O->GetActorLocation()))continue;
  const int32 H=FMath::RoundToInt32(Harm*TitanHarm[FMath::Clamp(S->Difficulty,0,3)]);Q.Harm[2]+=H;O->Hurt(H,Pos);Met=true;if(O->Life>0)O->LaunchCharacter(To.GetSafeNormal2D()*Push+FVector(0,0,Push*.25),true,false);}
 return Met;}
// May he throw this one down here? Level ground between and behind, nothing in the way, and it is their turn.
static bool OpMay(AHollow* Z,FDuel& Q,AField* S,ARunner* R){
 if(OperatorHands.GetValueOnGameThread()<=0||!Up(R)||!R->GetPlayerState()||R->Immunity>0||LifeOf(R)<40||R==Q.Before.Get()||Z->GetWorld()->GetTimeSeconds()-Q.Tackled<24)return false;
 const FVector F=Z->Feet(),T=Sole(R),Way=(T-F).GetSafeNormal2D();const double Gap=FVector::Dist2D(F,T);if(Gap<120||Gap>345||FMath::Abs(T.Z-F.Z)>35||R->GetCharacterMovement()->IsFalling()||!S->TownNav.IsValid())return false;
 const int32 n=S->TownNav->Find(T,1,40);if(n<0||S->TownNav->Nodes[n].Slope||!S->TownNav->Sight(F,T)||!S->TownNav->Sight(T,T+Way*130))return false;
 for(TActorIterator<AHollow> O(Z->GetWorld());O;++O)if(*O!=Z&&O->Kind==Titan&&O->Health>0)return false;return true;} // not while another boss is about
// For tests (-OpHalts): every time he has been on one spot for a second and a half, what he wanted there. Once more when it is over.
static void OpHalts(AHollow* Z,FDuel& Q,AField* S,float D,float Speed){
#if !UE_BUILD_SHIPPING
 static const bool On=FParse::Param(FCommandLine::Get(),TEXT("OpHalts"));if(!On)return;struct FStood {FVector Key=FVector::ZeroVector;float Value=0;};static TMap<TWeakObjectPtr<AHollow>,FStood> All;auto& H=All.FindOrAdd(Z);const FVector P=Z->GetActorLocation();const auto& O=Q.Head.Order;
 if(FVector::Dist(P,H.Key)>60){if(H.Value>=1.5f)UE_LOG(LogTemp,Display,TEXT("OPHALT over after %.1f s"),H.Value);H.Key=P;H.Value=0;return;}const float Was=H.Value;H.Value+=D;if(int32(Was/1.5f)==int32(H.Value/1.5f))return;
 static const TCHAR* Names[]={TEXT("go"),TEXT("hide"),TEXT("out"),TEXT("fire"),TEXT("along"),TEXT("in"),TEXT("load"),TEXT("scan"),TEXT("charge"),TEXT("stalk")};const uint8 St=Q.Head.Step();auto T=Q.Head.Target.Get();auto K=T?Q.Head.Of(T):nullptr;auto Nav=S->TownNav.Get();double Long=-2;const float Now=Z->GetWorld()->GetTimeSeconds();
 if(O.Moves&&Nav){const auto& C=Nav->Route(Z,O.Go,Now);const int32 i=Nav->Find(Z->Feet());Long=Nav->Sight(Z->Feet(),O.Go)?FVector::Dist2D(O.Go,P):C.IsValidIndex(i)&&C[i]!=FTownNav::Far?C[i]*FTownNav::Unit:-1;}
 UE_LOG(LogTemp,Display,TEXT("OPHALT %.1f s at %s, %s, step %s for %.1f s, hand %d; %s; wanted %.0f, real %.0f; sees %d, last known %.1f s ago, %.0f away, %.0f higher; stuck %.1f ledge %d fall %.0f rest %.1f cover %d"),H.Value,*P.ToCompactString(),GoalName(Q.Head.Goal),St<10?Names[St]:TEXT("none"),Q.Head.StepFor(),Q.Hand,O.Moves?*FString::Printf(TEXT("goes to %s, way %.0f"),*O.Go.ToCompactString(),Long):O.Loads?TEXT("loads"):O.Fires?TEXT("fires"):O.Aims?TEXT("aims"):TEXT("stands"),Speed,Z->LastTravel,K?int32(K->See):-1,K?Now-K->HeardAt:-1.f,K?FVector::Dist2D(K->At,P):-1,K?K->At.Z-Z->Feet().Z:0,Z->Stuck,int32(Z->Ledge),Z->Fall,Q.Rest,int32(Q.Head.InCover()));
#endif
}
static bool OperatorFight(AHollow* Z,float D,AField* S){
 FMind& M=Of(Z);FDuel& Q=DuelOf(Z);FFighter& Head=Q.Head;const float Now=Z->GetWorld()->GetTimeSeconds(),Skill=TitanHarm[FMath::Clamp(S->Difficulty,0,3)];const FVector Pos=Z->GetActorLocation();const float Left=float(Z->Health)/FMath::Max(1,Z->Full);
 if(!Q.Began){Q.Began=true;Q.Was=Z->Health;const int32 Lap=BossLap(S);auto& T=Head.Temper;T.Load=3;T.Mag=30;Head.Rounds=30;if(Lap>0){T.Lead-=.06f*FMath::Min(Lap,2);T.Hide*=.85f;T.RushRest*=.85f;T.Burst++;}UE_LOG(LogTemp,Display,TEXT("BOSS operator fights as a soldier, time %d, hands %d"),Lap,OperatorHands.GetValueOnGameThread());}
 if(Z->Climbing)return false;
 int32 Looks=OpNew;const auto Tell=[&]{const int32 Who=Q.Hand==HandOver&&Q.Held.IsValid()&&Q.Held->GetPlayerState()?Q.Held->GetPlayerState()->GetPlayerId()+1:0;const FVector G(Looks+64*(Q.Said&15)+1024*(Q.Calls&3),Q.Hand,Who);if(!G.Equals(Z->Grip,.5)){const bool Soon=int32(Z->Grip.Y)!=Q.Hand;Z->Grip=G;if(Soon)Z->ForceNetUpdate();}};
 const auto Hands=[&](int32 What){Q.Hand=What;Q.T=0;Q.Done=false;};
 const auto Winded=[&](float For){Hands(HandOpen);Q.OpenFor=For;Head.Drop(.1f);M.Hot=For;};
 if(Z->Mood==Staggered||Z->Mood==Rising){Q.Held=nullptr;Hands(HandNone);Head.Drop(.2f);Z->Trick=NoTrick;Stand(Z,GunMoves);M.Hot=0;Tell();return false;}
 Z->Cool-=D;Z->Hold-=D;Z->Age+=D;Z->Shock=FMath::Max(0.f,Z->Shock-70*D);if(Z->Mood!=Hunting)Z->Become(Hunting);Z->Idle=Z->Laps=0;
 if(Z->Health<Q.Was)Head.Hurt(float(Q.Was-Z->Health)/FMath::Max(1,Z->Full));Q.Was=Z->Health;Q.T+=D;Q.Rest-=D;
 // ---- three stages. Between them he throws smoke, is off balance for a moment, and gets bolder
 if(const int32 Stage=Left>.66f?0:Left>.33f?1:2;Stage>Q.Stage&&Q.Hand!=HandOver){Q.Stage=Stage;auto& T=Head.Temper;T.Bold=Stage*.45f;T.Lead-=.05f;T.RushRest-=3;T.Burst++;if(Stage==2){T.Hide*=.75f;T.Turns=2;}if(Z->Health*2<Z->Full)Z->Wrath=true;Winded(1.9f);M.Late=Stage==2;UE_LOG(LogTemp,Display,TEXT("BOSS operator, stage %d with %d of %d"),Stage+1,Z->Health,Z->Full);}
 FVector Way=FVector::ZeroVector;float Speed=0;uint8 Stance_=GunMoves;const auto Aim=[&](const FVector& To){M.Aim=To;Z->Sight=To;};const auto Crouch_=[&](bool On){if(On)Looks|=OpSmall;};
 const auto Finish=[&]{Stand(Z,Stance_);Z->Trick=Q.Hand==HandSmoke?Calling:Q.Hand&&Q.Hand!=HandOpen?Slamming:Stance_==GunSeeks||Stance_==GunLocks||Stance_==GunFires?(Head.Order.Along?Raging:Volleying):NoTrick;if(!Z->Climbing){Stride(Z,Way,Speed,D,S);OpHalts(Z,Q,S,D,Speed);}Tell();return true;};
 auto R=Q.Held.Get();
 // ---- what his hands are doing goes before everything else
 switch(Q.Hand){
 case HandOpen:Stance_=GunHot;if(auto T=Head.Target.Get())Turn(Z,T->GetActorLocation()-Pos,D,1.5f);M.Hot=FMath::Max(0.f,Q.OpenFor-Q.T);if(Q.T>=Q.OpenFor){M.Hot=0;if(Q.Stage>0){Hands(HandSmoke);}else Hands(HandNone);Head.Drop(0);Head.Wish=GoalFallBack;}return Finish();
 case HandSmoke:Stance_=GunSmoke;if(Q.T>.55f)Hands(HandNone);return Finish();
 case HandJab:case HandCross:case HandButt:{
  const float Wait=Q.Hand==HandButt?ButtSwing:PunchWait-(Q.Hand==HandCross?.08f:0);auto T=Head.Target.Get();if(Up(T)){Aim(Chest(T));if(Q.T<Wait*.75f){Turn(Z,T->GetActorLocation()-Pos,D,9);const double Gap=FVector::Dist2D(T->GetActorLocation(),Pos);if(Gap>125&&Gap<260){Way=(T->GetActorLocation()-Pos).GetSafeNormal2D();Speed=150;}}}
  if(!Q.Done&&Q.T<Wait&&Q.Flinch-Z->Health>Z->Full*.014f){UE_LOG(LogTemp,Display,TEXT("BOSS operator hit before his blow"));Hands(HandNone);Q.Rest=.8f;Q.Blows=0;Head.Wish=GoalFallBack;return Finish();} // hitting back takes it away from him
  if(!Q.Done&&Q.T>=Wait){Q.Done=true;const bool Met=OpBlow(Z,Q,S,Q.Hand==HandButt?190:172,Q.Hand==HandButt?16:11,Q.Hand==HandButt?560:190);UE_LOG(LogTemp,Display,TEXT("BOSS operator strikes%s"),Met?TEXT(" and hits"):TEXT(""));}
  if(Q.T>=Wait+.26f){const bool Near=Up(T)&&FVector::Dist2D(T->GetActorLocation(),Pos)<215;if(Near&&Q.Hand<HandButt){Q.Flinch=Z->Health;Hands(Q.Hand+1);}else{const bool All=Q.Hand==HandButt;Hands(HandNone);Q.Rest=All?1.7f:1.f;Head.Drop(0);Head.Wish=GoalFallBack;}}
  return Finish();}
 case HandLunge:{
  auto T=Head.Target.Get();if(!Up(T)){Hands(HandNone);return Finish();}Aim(Chest(T));const FVector To=T->GetActorLocation()-Pos;
  if(Q.Flinch-Z->Health>Z->Full*.02f){UE_LOG(LogTemp,Display,TEXT("BOSS operator shot out of his leap"));Winded(1.4f);return Finish();}
  if(Q.T<LungeWait){Turn(Z,To,D,10);Crouch_(true);Q.Nearest=9999;return Finish();}
  if(Q.Nearest>9000)BodyOf(Z).Go=Z->GetActorForwardVector()*640; // he pushes off, he does not gather speed
  Q.Nearest=FMath::Min(Q.Nearest,float(To.Size2D()));
  Turn(Z,To,D,3);Way=Z->GetActorForwardVector();Speed=800;
  if(To.Size2D()<105&&FMath::Abs(To.Z)<60&&(To.GetSafeNormal2D()|Way)>.3&&T->Immunity<=0&&Z->Clear(T->GetActorLocation())&&!T->Sliding()){
   int32 Mates=0;for(TActorIterator<ARunner> O(Z->GetWorld());O;++O)Mates+=*O!=T&&Up(*O);
   Q.Held=Q.Before=T;Q.Tackled=Now;TapStart(T);Q.Mashed=0;Q.Need=Mates;Q.Hits=0;Q.Bite=.75f;Q.Air=true;Q.Flinch=Z->Health;Q.Tackles++;Hands(HandOver);Halt(Z);T->GetCharacterMovement()->StopMovementImmediately();Tell();Z->ForceNetUpdate();Sitter()=Z;Down(Z,T);UE_LOG(LogTemp,Display,TEXT("BOSS operator has one on the ground"));return Finish();}
  if(Q.T>LungeWait+LungeRun){UE_LOG(LogTemp,Display,TEXT("BOSS operator leapt past, %.0f away at the nearest, they move %.0f"),Q.Nearest,T->GetVelocity().Size2D());Winded(1.5f);}
  return Finish();}
 case HandOver:{
  const auto Off=[&](const TCHAR* Why,bool Thrown){UE_LOG(LogTemp,Display,TEXT("BOSS operator off them after %.1f s: %s"),Q.T,Why);if(Up(R))R->Immunity=FMath::Max(R->Immunity,1.6f);Q.Held=nullptr;Q.Thrown+=Thrown;Q.Tackled=Now;
   const FVector Away=Up(R)?(Pos-R->GetActorLocation()).GetSafeNormal2D():-Z->GetActorForwardVector();Z->Push+=Away*(Thrown?420:260);if(Thrown)Winded(2.6f);else{Hands(HandNone);Head.Drop(.1f);Head.Wish=GoalFallBack;}};
  if(!Up(R)||FVector::Dist2D(R->GetActorLocation(),Pos)>260){Off(TEXT("nobody there"),false);return Finish();}
  const FVector To=R->GetActorLocation()-Pos;Turn(Z,To,D,10);if(To.Size2D()>62){Way=To.GetSafeNormal2D();Speed=170;}Aim(Sole(R)+FVector(0,0,25));
  if(const int32 n=Taps(R);n>Q.Mashed){Q.Mashed=n;Z->Health=FMath::Max(1,Z->Health-Z->Full/400);Q.Was=Z->Health;Z->Flinch(SHead,-To.GetSafeNormal(),2);}
  if((Q.Bite-=D)<=0&&Q.Hits<5){Q.Bite=.68f;Q.Hits++;const int32 Harm=FMath::Min(FMath::RoundToInt32(6*Skill),int32(LifeOf(R))-OverLeave);if(Harm>0){Q.Harm[3]+=Harm;R->Hurt(Harm,Pos);}}
  if(R->Bot?Q.T>2.4f:TapFree(R,Q.Need?16:10,Q.Need?3:1))Off(TEXT("they threw him off"),true);else if(Q.Flinch-Z->Health>Z->Full*.03f)Off(TEXT("somebody got him off"),true);else if(Q.T>OverMost)Off(TEXT("he has had enough"),false);
  return Finish();}
 }
 // ---- the rest of him does what his head says
 if(Z->Fall!=0||Z->Ledge){if(!Head.Order.Moves||!Travel(Z,S,Head.Order.Go,D,Way)){Way=FVector::ZeroVector;if(Z->Fall==0)Z->Ledge=false;} // nothing leads him over this edge any more: he thinks again
  Speed=300;return Finish();}
 {const auto Is=Head.Target.Get();Head.Mercy=!Up(Is)?1:LifeOf(Is)<40?1.9f:LifeOf(Is)<75?1.4f:1;}Head.Think(Z,S,D);const FOrder& O=Head.Order;auto T=Head.Target.Get();if(T)Z->Prey=T;if(O.Call){Q.Said=O.Call;Q.Calls++;UE_LOG(LogTemp,Display,TEXT("BOSS operator: %s, %d rounds"),GoalName(O.Call),Head.Rounds);}
 if(O.Small)Looks|=OpSmall;if(O.Peek>0)Looks|=OpRight;if(O.Peek<0)Looks|=OpLeft;if(O.Pistol)Looks|=OpPistol;
 if(O.Close&&Up(T)&&Q.Rest<=0){ // near enough for his hands
  if(OpMay(Z,Q,S,T)&&(Head.Goal==GoalRush||Head.Goal==GoalSneak)){Q.Flinch=Z->Health;Q.Lunges++;Hands(HandLunge);Head.Used(Head.Goal,Now);UE_LOG(LogTemp,Display,TEXT("BOSS operator leaps at one"));return Finish();}
  if(FVector::Dist2D(T->GetActorLocation(),Pos)<178&&Z->Clear(T->GetActorLocation())){Q.Flinch=Z->Health;Hands(HandJab);return Finish();}
 }
 if(O.Moves){if(Travel(Z,S,O.Go,D,Way)){Speed=O.Speed;Q.NoWay=0;}else{Way=FVector::ZeroVector;if((Q.NoWay+=D)>.25f){Q.NoWay=0;UE_LOG(LogTemp,Display,TEXT("TACTICS no way from %s to %s, %s"),*Z->Feet().ToCompactString(),*O.Go.ToCompactString(),GoalName(Head.Goal));Head.Barred();}}if(Z->Climbing){Tell();return true;}}
 // He says so while he stands on purpose, but never for long: who neither shoots, loads nor gets about for three seconds is stuck, whatever he may think.
 if(FVector::DistSquared(Pos,Q.StoodAt)>60*60||O.Fires||O.Loads||O.Aims){Q.StoodAt=Pos;Q.Stood=0;}else Q.Stood+=D;
 if(!O.Moves&&Head.Goal!=GoalNone&&Q.Stood<3)BossStill(Z,.3f);
 const FVector Front=O.Look.IsZero()?(Way.IsNearlyZero()?Z->GetActorForwardVector():Way):(O.Look-Pos).GetSafeNormal2D();Turn(Z,Front,D,O.Aims?9:7);
 if(O.Aims&&Up(T)){
  // The laser sweeps in from the side and follows at a pace of its own, slower than anybody runs.
  const FVector Side=FVector::CrossProduct(FVector::UpVector,(O.Look-Pos).GetSafeNormal2D());FVector To=O.Look;if(auto K=Head.Of(T);K&&K->See)To=Chest(T);
  if(!Q.Aims){Q.Aims=true;Q.Off=Side*(FMath::RandBool()?260:-260)-FVector(0,0,45);Q.Flinch=Z->Health;M.Dealt.Reset();Q.Fired=0;Q.Aimed++;M.Aim=To+Q.Off;}
  if(O.Along){const float P=O.Fires?FMath::Clamp(Q.Fired/14.f,0.f,1.f):0;Aim(To+Side*FMath::Lerp(-120.,120.,double(P)));}
  else if(O.Lead<1)Aim(To+Q.Off*FMath::Square(1-FMath::Min(1.f,O.Lead*1.25f)));else Aim(M.Aim+(To-M.Aim).GetClampedToMaxSize(AimPace*1.15*D));
  Stance_=O.Fires?GunFires:O.Lead>.6f?GunLocks:GunSeeks;
  if(!O.Fires&&Now-Q.Ducks>6&&Q.Flinch-Z->Health>Z->Full*WideShare){Q.Ducks=Now;Q.Ducked++;UE_LOG(LogTemp,Display,TEXT("BOSS operator is hurt and ducks back"));Head.Back();}
  if(O.Fires&&Now>=Q.ShotAt){Q.ShotAt=Now+(O.Pistol?.3f:GunRate);Q.Fired++;OpShoot(Z,M,Q,S,O.Pistol);if(O.Along&&Head.Rounds<=0)Head.Wish=GoalLoad;}
 }else{Q.Aims=false;Aim(O.Look.IsZero()?Pos+Front*900+FVector(0,0,40):O.Look);}
 Q.Step=Head.Step();M.Hot=O.Loads?.1f:0;if(O.Loads){Stance_=GunHot;Looks|=OpLoads;}
 return Finish();
}
// The same words the headless fights count: how he fought, in one line.
static void OpSum(const AHollow* Z){
 const auto& Q=DuelOf(Z);const auto& H=Q.Head;FString Say;for(int32 g=1;g<Goals;g++)Say+=FString::Printf(TEXT(" %s %d/%.0fs"),GoalName(uint8(g)),H.Chosen[g],H.Spent[g]);
 UE_LOG(LogTemp,Display,TEXT("OPSUM alive %.0f s, behind cover %.0f s, rifle %d handgun %d fists %d ground %d, aimed %d ducked %d, lunges %d tackles %d thrown %d, thinking %.3f ms on average %.2f at worst;%s"),H.Alive,H.HidFor,Q.Harm[0],Q.Harm[1],Q.Harm[2],Q.Harm[3],Q.Aimed,Q.Ducked,Q.Lunges,Q.Tackles,Q.Thrown,H.Cost/FMath::Max(1,H.Frames),H.Dearest,*Say);
}
// ---- on screen: what Grip says, made into a bearing, and what it sounds like.
static void OperatorShow(AHollow* Z,FBearing& Be,int32 Told,int32 Hand,uint8 Now_,float D){
 auto& B=BodyOf(Z);auto& Q=DuelOf(Z);auto F=AGunFX::Get(Z);const FVector Pos=Z->GetActorLocation();if(B.Was!=Hand){B.Was=Hand;B.HandT=0;Q.Loop=0;if(Hand==HandOver){Sitter()=Z;if(!Z->HasAuthority()&&Floored(Z,Mine(Z)))Down(Z,Mine(Z));}
  if(F)switch(Hand){case HandJab:case HandCross:F->At(TEXT("Draw"),Pos+FVector(0,0,40),.9f,.8f,2);break;case HandButt:F->At(F->Vary(TEXT("ZombieAttack"),4),Pos+FVector(0,0,80),1.1f,.8f,2);break;
   case HandLunge:F->At(F->Vary(TEXT("Alert"),4),Pos+FVector(0,0,80),1.8f,.72f,2);break;case HandOver:F->At(F->Vary(TEXT("HitFlesh"),3),Pos,1.6f,.55f,2);break;}}
 B.HandT+=D;const float T=B.HandT;const auto Hit=[&](float At){if(!F||T<At||Q.Loop)return;Q.Loop=1;F->At(F->Vary(TEXT("HitFlesh"),3),Pos+Z->GetActorForwardVector()*80+FVector(0,0,40),1.2f,.7f,2);F->At(TEXT("Whoosh0"),Pos+FVector(0,0,50),.9f,1.3f,2);};
 // He says over the radio what he is about to do: a click for most things, a burst of noise when he comes for somebody. Creeping up it is the only warning.
 const int32 Call=(Told/1024)&3,What=(Told/64)&15;if(Call!=Q.Next){const bool First=Q.Next<0;Q.Next=float(Call);if(F&&!First){const bool Comes=What==GoalRush||What==GoalSneak||What==GoalFlank;F->At(FString::Printf(TEXT("Radio%d"),Comes?0:1),Pos+FVector(0,0,60),Comes?1.5f:.8f,Comes?1.f:1.15f,2);}}
 Be.Small=(Told&OpSmall)||(Told&OpLoads)?1:0;Be.Peek=Told&OpRight?1:Told&OpLeft?-1:0;Be.Gun=Told&OpPistol?2:5;Be.Load=Told&OpLoads?Be.Load:0;
 switch(Hand){
 case HandJab:case HandCross:{const float W=Hand==HandCross?PunchWait-.08f:PunchWait;Be.Gun=0;Be.Arm=Hand==HandCross;Be.Fist=T<W-.07f?-FMath::Min(1.f,T/.22f):T<W+.1f?1:0;Be.Low=0;Hit(W);break;}
 case HandButt:Be.Gun=0;Be.Arm=0;Be.Fist=T<ButtSwing-.07f?-FMath::Min(1.f,T/.3f)*1.25f:T<ButtSwing+.14f?1.1f:0;Be.Low=0;Hit(ButtSwing);break;
 case HandLunge:Be.Gun=0;Be.Low=0;Be.Small=T<LungeWait?1:0;Be.Dive=T<LungeWait?.15f:1;Be.Jaw=1.3f;break;
 case HandOver:{Be.Gun=0;Be.Low=0;Be.Small=0;Be.Sit=1;const float P=FMath::Fmod(FMath::Max(0.f,T-.07f),.68f);const int32 n=int32(FMath::Max(0.f,T-.07f)/.68f);Be.Arm=n&1;Be.Fist=P<.56f?-FMath::Min(1.f,P/.25f):1;if(P<.56f)Q.Loop=0;else Hit(0);Be.Jaw=.8f;break;}
 case HandOpen:Be.Gun=5;Be.Low=.9f;Be.Small=.55f;Be.Bash=.15f*FMath::Sin(T*5);Be.Jaw=1;Be.Aim=FVector::ZeroVector;break;
 }
}
