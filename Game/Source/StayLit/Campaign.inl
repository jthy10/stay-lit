// The rules of the campaign (Campaign.h): what happens in each kind of beat, the crew, checkpoints, and the few hooks the
// rest of Ward.cpp calls. Included by Ward.cpp after Transit.inl and LongNight.inl. The chapters are data, in Campaign.cpp.
#include "UObject/UObjectIterator.h"
static AField* FieldOf(const UObject* Any){const auto W=Any?Any->GetWorld():nullptr;return W?W->GetGameState<AField>():nullptr;}
ACampaign* ACampaign::Of(const UObject* Any){const auto S=FieldOf(Any);return S?S->Tale.Get():nullptr;}
static bool StoryTest(){static const bool On=FParse::Param(FCommandLine::Get(),TEXT("StoryTest"));return On;}
// ---- hooks -------------------------------------------------------------------------------------
static bool StoryHolds(const AField* S){return S&&S->Tale&&S->Tale->Paused();}
static bool StoryShown(const AField* S){return S&&S->Tale&&S->Tale->Scene;} // a scene, not a fade
static int32 StoryWave(const AField* S){if(!S->InStory())return S->Wave;return S->Tale&&StoryPays(S)?1000+S->Tale->Turn:-1;} // a number that changes with every wave
static int32 StoryNeed(const AField* S){return S->Tale?S->Tale->Need:0;}
static constexpr float StoryPatience=15; // the stand: so long may every player be away from the roof
bool Night::StoryAstray(const AField* S){return S&&S->InStory()&&S->Tale&&S->Tale->Astray>StoryPatience;}
static bool InStand(const AField* S){return S->InStory()&&S->Tale&&S->Tale->Now().Kind==Story::KStand&&!S->Tale->Veil;}
static TAutoConsoleVariable<int32> StandStep(TEXT("lit.StandStep"),2,TEXT("how hard the last stand is on Normal and above: 0 as first made, 1 and 2 with shorter pauses and more at once in the second and third push, 3 and 4 also with less let-up when the crew is pressed and some over the edge of the roof, above all in the third push, 5 and 6 the same from the first push on"));
// Which of these steps counts now: none on Easy and outside the last stand.
static bool InStand(const AField* S);
static int32 StandUp(const AField* S){static const int32 Told=[]{int32 V=-1;FParse::Value(FCommandLine::Get(),TEXT("-StandStep="),V);return V;}();return S->Difficulty>0&&InStand(S)?FMath::Clamp(Told>=0?Told:StandStep.GetValueOnGameThread(),0,6):0;}
// What the steps mean, for each of the three pushes: how much more at once, how long the director waits for a crew in trouble before he sends more, the share over the edge of the roof, how many waves stronger.
struct FStandWay {float More[3],Rest[3],Edge[3];int32 Hard[3];};
static const FStandWay& StandWay(const AField* S){static const FStandWay Ways[]={
 {{1,1,1},{3,3,3},{0,0,0},{0,0,0}},
 {{1,1.15f,1.25f},{3,3,3},{0,0,0},{0,0,0}},
 {{1,1.3f,1.5f},{3,3,3},{0,0,0},{0,0,0}},
 {{1,1.3f,1.5f},{3,2.5f,2},{0,.1f,.2f},{0,0,0}},
 {{1,1.3f,1.75f},{3,2.5f,1.5f},{0,.15f,.3f},{0,0,1}},
 {{1,1.45f,1.75f},{1,1,1},{.35f,.35f,.35f},{1,1,1}},
 {{1,1.6f,2},{0,0,0},{.5f,.5f,.5f},{2,2,2}}};return Ways[StandUp(S)];}
static int32 StandPush(const AField* S){return S->Tale?FMath::Clamp(S->Tale->Pushed,0,2):0;}
// How long the director waits for a crew in trouble before the next push.
static float StoryRest(const AField* S){return !InStand(S)?3.f:FMath::Min(3.f,StandWay(S).Rest[StandPush(S)]+.5f*S->Tale->Milder());}
static float StoryEdge(const AField* S){return !InStand(S)?0.f:StandWay(S).Edge[StandPush(S)]*(1-.25f*S->Tale->Milder());} // both fade with every fall
static int32 StoryCap(const AField* S,int32 Cap){return InStand(S)?FMath::Clamp(FMath::RoundToInt(Cap*S->Tale->Flow),4,52):Cap;}
// In the stand most of them come from where the one they are after is looking: seen coming, and not suddenly behind.
static float StoryFrom(const AField* S,const ARunner* R,float Angle){return InStand(S)&&R&&FMath::FRand()<.75f?FMath::DegreesToRadians(FRotator::ClampAxis(float(R->GetBaseAimRotation().Yaw)+FMath::FRandRange(-60.f,60.f))):Angle;}
static bool StoryPays(const AField* S){if(!S->InStory())return true;const uint8 K=S->Tale?S->Tale->Now().Kind:uint8(Story::KRest);return K==Story::KWave||K==Story::KBoss||K==Story::KEscort;}
static void StoryFell(AField* S,const TCHAR* Why){if(S->Tale)S->Tale->Fell(Why);}
static void StoryCross(AField* S){if(S->Tale)S->Tale->Cross();}
// One boss at the end of each town, met with what the story has handed out by then: less of him than on the endless line.
static float StoryBoss(const AField* S){static const float Share[]={.5f,.7f,.8f,.85f,1};return S->InStory()?Share[FMath::Clamp(S->Chapter,0,4)]:1;}
static bool StoryBossAt(AField* S,FVector& P){const FString Name=S->Tale?S->Tale->Now().Mark:FString();const auto M=S->Marks.Find(FName(*Name));if(!M)return false;P=M->P;return true;}
// The crates of the story sell what keeps you going, and what makes better what you found. No guns: those are found.
static bool StoryStock(const ARunner* P,int32 Which){
 if(Which==0||(Which>=4&&Which<=11))return true;if(Which>=1&&Which<=3){static const int32 Slot[]={0,3,5,4};return (P->Owned&(1<<Slot[Which]))!=0;}
 if(Which>=12&&Which<20)return (P->Owned&(1<<ForgeSlot[(Which-12)%4]))!=0&&(Which<16||P->AtCrate()>=2);return false;
}
bool AField::MarkAt(const FString& Name,FVector& P,float& Yaw){
 if(const auto M=Marks.Find(FName(*Name))){P=M->P;Yaw=M->Yaw;if(const auto On=M->On.Get()){P=On->GetComponentTransform().TransformPosition(P);Yaw=FRotator::NormalizeAxis(Yaw+On->GetComponentRotation().Yaw);}return true;} // on the train or the helicopter they are in its own space
 static TSet<FString> Said;const FString Key=FString::Printf(TEXT("%s on map %d"),*Name,District);if(!Name.IsEmpty()&&!Said.Contains(Key)){Said.Add(Key);UE_LOG(LogTemp,Warning,TEXT("STORY has no mark %s"),*Key);}
 return false;
}
void AField::OpenGate(FName Name){
 if(Name.IsNone())return;Opened.Add(Name);TArray<TWeakObjectPtr<UPrimitiveComponent>> All;Gates.MultiFind(Name,All);for(auto& C:All)if(C.IsValid())C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 if(All.Num())UE_LOG(LogTemp,Display,TEXT("STORY opens %s"),*Name.ToString());Gates.Remove(Name);
}
// After the builders: a crate at every place called crate_N, where the story lets its players stock up.
static void StoryPlaces(AField* S){
 Bench=FVector(-200,400,100);if(!S->InStory())return;FMapBuilder B;B.Field=S;B.Root=S->GetRootComponent();B.Air=S->Air;B.Colliders=91000;int32 N=0;
 for(const auto& M:S->Marks)if(M.Key.ToString().StartsWith(TEXT("crate_"))){
  FMapBuilder::FTurn T(B,M.Value.P,M.Value.Yaw);B.Solid(FVector(0,0,38),FVector(118,60,76),0,TEXT("Metal"));N++;if(B.Blind)continue;
  auto Base=Part<USceneComponent>(B.Root,B.At(FVector::ZeroVector));Base->SetRelativeRotation(FRotator(0,M.Value.Yaw,0));
  B.Stand(Base,TEXT("crate_long"),FVector(0,0,0),0,1.05f);B.Stand(Base,TEXT("crate_army_open"),FVector(-22,0,50),4,1);B.Stand(Base,TEXT("ammo_tin"),FVector(30,-6,50),12,1);B.Stand(Base,TEXT("medkit"),FVector(48,8,50),-10,1);
  B.Light(FVector(0,-30,130),FColor(255,196,120),620,2600,.4f);}
 UE_LOG(LogTemp,Display,TEXT("STORY %d places on map %d, %d crates"),S->Marks.Num(),S->District,N);
}
// ---- getting going -----------------------------------------------------------------------------
static int32 StoryBegin(AField* S,int32 Which){
 auto& Go=Story::Start();if(!S->HasAuthority())return Which;
 if(!Go.On&&S->StoryRoom>=0){Go.On=true;Go.Chapter=S->StoryRoom;Go.Who=S->HostWho;}
 if(!Go.On||Hosting()){S->Chapter=S->StoryRoom=-1;return Which;}
 Go.On=false;const auto& Book=Story::Saved();const bool Back=Go.Continue&&Book.Any;const int32 C=FMath::Clamp(Back?Book.Chapter:Go.Chapter,0,Story::Chapters-1);
 S->Transit=false;S->Marathon=true;S->Chapter=S->StoryRoom=C;S->HostWho=Go.Who==Story::Tompkins?Story::Tompkins:Story::Fields;
 FActorSpawnParameters How;How.Owner=S;auto T=S->GetWorld()->SpawnActor<ACampaign>(FVector::ZeroVector,FRotator::ZeroRotator,How);S->Tale=T;T->Chapter=uint8(C);T->Beat=uint8(FMath::Clamp(Back?Book.Beat:Go.Beat,0,Story::Beats(C).Num()-1));
 T->First.Owned=Story::GunsBy(C,T->Beat);T->First.Cash=C*2500;T->First.Rank=C;if(C>=4){T->First.Perks=QuickFeet|2;}T->First.Shells=48;T->First.Carbine=210;
 if(Back){T->First=Book.Kit;T->First.Owned|=Story::GunsBy(C,T->Beat);T->Pieces=uint8(Book.Pieces);T->Resume=Book.Left;}
 UE_LOG(LogTemp,Display,TEXT("STORY starts at chapter %d beat %d, host is %s"),C+1,T->Beat,Story::NameOf(S->HostWho));return Story::MapOf(C);
}
static void StoryBegun(AField* S){if(S->InStory()&&S->Tale&&S->HasAuthority())S->Tale->Begin(S->Tale->Beat);}
namespace Story {
bool On(const UObject* Any){const auto S=FieldOf(Any);return S&&S->InStory();}
void Restart(ARunner* By){const auto S=FieldOf(By);if(S&&S->Tale&&By->HasAuthority()&&!S->Tale->Paused())S->Tale->Fell(TEXT("asked for"));}
}
ACampaign::ACampaign(){PrimaryActorTick.bCanEverTick=true;bReplicates=true;bAlwaysRelevant=true;SetNetUpdateFrequency(20);}
void ACampaign::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps)const{
 Super::GetLifetimeReplicatedProps(OutLifetimeProps);DOREPLIFETIME(ACampaign,Chapter);DOREPLIFETIME(ACampaign,Beat);DOREPLIFETIME(ACampaign,Turn);DOREPLIFETIME(ACampaign,Spot);DOREPLIFETIME(ACampaign,Left);DOREPLIFETIME(ACampaign,Press);DOREPLIFETIME(ACampaign,Kin);DOREPLIFETIME(ACampaign,Families);DOREPLIFETIME(ACampaign,Halted);DOREPLIFETIME(ACampaign,Waiter);DOREPLIFETIME(ACampaign,Behind);DOREPLIFETIME(ACampaign,Fetching);
 DOREPLIFETIME(ACampaign,Pieces);DOREPLIFETIME(ACampaign,Piece);DOREPLIFETIME(ACampaign,Ready);DOREPLIFETIME(ACampaign,Players);DOREPLIFETIME(ACampaign,Veil);DOREPLIFETIME(ACampaign,Crate);DOREPLIFETIME(ACampaign,Scene);DOREPLIFETIME(ACampaign,SceneAt);
}
const Story::FBeat& ACampaign::Now() const{
 static const Story::FBeat Rolling=[]{Story::FBeat B;B.Kind=Story::KRide;B.Task=TEXT("Ride the night line");B.Note=TEXT("Reload and catch your breath.");return B;}();
 const auto& All=Story::Beats(Chapter);return All.IsValidIndex(Beat)?All[Beat]:Rolling;
}
bool ACampaign::Fighting() const{const auto S=FieldOf(this);return S&&S->Phase==1&&!Paused();}
bool ACampaign::Opened(FName Gate) const{const auto S=FieldOf(this);return S&&S->Opened.Contains(Gate);}
void ACampaign::EndPlay(const EEndPlayReason::Type Why){
#ifdef CINEMA_READY
 ACinema::OnDone().Remove(OnDone);ACinema::OnEvent().Remove(OnEvent);
#endif
 Super::EndPlay(Why);
}
static bool Alive_(const ARunner* R){return R&&R->GetController()&&R->Life>0;}
static TMap<TWeakObjectPtr<ARunner>,double> StoryLies;static TMap<TWeakObjectPtr<ARunner>,int32> StoryDowns; // who lies wounded in the last stand since when, and how often each has; for the log
static TArray<ARunner*> StoryCrew(const AField* S,bool Bots=true){TArray<ARunner*> A;for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(R->GetController()&&(Bots||!R->Bot))A.Add(*R);A.Sort([](const ARunner& X,const ARunner& Y){return int(X.Bot)*2+int(!X.IsLocallyControlled())<int(Y.Bot)*2+int(!Y.IsLocallyControlled());});return A;} // the host first, the partner last
static Story::FKit KitOf(const ARunner* R){Story::FKit K;K.Owned=R->Owned;K.Cash=R->Cash;K.Perks=R->Perks;K.PerkRanks=R->PerkRanks;K.Forge=R->Forge;K.Mods=R->Mods;K.Loads=R->Loads;K.Rank=R->Rank;K.Shells=R->Shells;K.Carbine=R->Carbine;K.Cells=R->Cells;return K;}
static void Outfit(ARunner* R,const Story::FKit& K){
 R->Owned=K.Owned;R->Cash=K.Cash;R->Perks=K.Perks;R->PerkRanks=K.PerkRanks;R->Forge=K.Forge;R->Mods=K.Mods;R->Loads=K.Loads;R->Rank=K.Rank;
 // Nobody starts a fight over without anything to shoot with.
 R->Shells=K.Owned&8?FMath::Max(K.Shells,24):0;R->Carbine=K.Owned&32?FMath::Max(K.Carbine,105):0;R->Cells=K.Owned&16?FMath::Max(K.Cells,80):0;for(int32 i=2;i<6;i++)R->Rounds[i]=R->Holds(i);if(!(R->Owned&(1<<R->Tool)))R->Tool=2;R->Clip=R->Holds(R->Tool);R->ReloadTime=0;R->Heat=R->Burnt=0;R->ApplyGait(R->GaitMode);R->ForceNetUpdate();
}
static void StoryPut(ARunner* R,const FVector& Feet,float Yaw){
 R->GetCharacterMovement()->StopMovementImmediately();R->SetActorLocation(Feet+FVector(0,0,R->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+5),false,nullptr,ETeleportType::TeleportPhysics);
 const FRotator Look(0,Yaw,0);R->SetActorRotation(Look);if(auto C=R->GetController()){C->SetControlRotation(Look);if(auto PC=Cast<APlayerController>(C))PC->ClientSetRotation(Look);}
}
static FVector Beside(int32 i,float Yaw){static const FVector Off[]={FVector(0,-58,0),FVector(0,58,0),FVector(-120,-58,0),FVector(-120,58,0)};return FRotator(0,Yaw,0).RotateVector(Off[i&3]);}
void ACampaign::Begin(int32 InBeat){
#ifdef CINEMA_READY
 OnDone=ACinema::OnDone().AddUObject(this,&ACampaign::OnScene);
#endif
 Going=true;for(auto R:StoryCrew(FieldOf(this)))Outfit(R,First);Beat=uint8(InBeat);Crew(0);Arrive();
 for(auto R:StoryCrew(FieldOf(this)))UE_LOG(LogTemp,Display,TEXT("STORY %s has guns %d cash %d perks %d damage %d shells %d rifle %d cells %d, pieces %d, at %s"),*R->DisplayName,R->Owned,R->Cash,R->Perks,R->Rank,R->Shells,R->Carbine,R->Cells,Pieces,*FeetOf(R).ToCompactString());
 Enter(InBeat);
}
// Where a chapter, or a save in the middle of one, puts its players: the last place the story led to.
void ACampaign::Arrive(){
 const auto S=FieldOf(this);const auto& All=Story::Beats(Chapter);
 // The crate stands where the last rest with a place put it, also after CONTINUE.
 for(int32 i=FMath::Min<int32>(Beat,All.Num()-1);i>=0;i--){FVector P;float Yaw;if(All[i].Kind==Story::KRest&&!All[i].Mark.IsEmpty()&&S->MarkAt(All[i].Mark,P,Yaw)){Crate=P+FVector(0,0,100);break;}}
 for(int32 i=FMath::Min<int32>(Beat,All.Num())-1;i>=0;i--)if(!All[i].Mark.IsEmpty()&&All[i].Kind!=Story::KBoss&&S->Marks.Contains(FName(*All[i].Mark))){Gather(All[i].Mark);return;}
 if(S->Marks.Contains(TEXT("station_arrive"))){Gather(TEXT("station_arrive"));return;}
 if(Chapter>0&&S->District!=Story::HotelMap){const FTransform T=StopFrame(S->District);int32 i=0;for(auto R:StoryCrew(S)){const float Yaw=T.Rotator().Yaw+(StopOf(S->District).Side>0?90:-90);StoryPut(R,T.TransformPosition(FVector(-60+120*i++,StopOf(S->District).Side*270,3)),Yaw);}return;}
 int32 i=0;for(auto R:StoryCrew(S))StoryPut(R,FVector(-800,130*i++,6),0);
}
void ACampaign::Gather(const FString& Mark){const auto S=FieldOf(this);FVector P;float Yaw;if(!S->MarkAt(Mark,P,Yaw))return;int32 i=0;for(auto R:StoryCrew(S))StoryPut(R,P+Beside(i++,Yaw),Yaw);}
// ---- the crew: one player and the partner, or two players ----------------------------------------
void ACampaign::Crew(float D){
 const auto S=FieldOf(this);auto Real=StoryCrew(S,false);ARunner* Bot=nullptr;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->Bot)Bot=*R;
 Players=uint8(FMath::Max(1,Real.Num()));const uint8 Other=S->HostWho==Story::Fields?Story::Tompkins:Story::Fields;
 for(int32 i=0;i<Real.Num();i++){const uint8 Is=i?Other:S->HostWho;if(Real[i]->Who!=Is){Real[i]->Who=Is;Real[i]->ForceNetUpdate();}
  if(!Met.Contains(Real[i])){Met.Add(Real[i]);if(Going&&i){Outfit(Real[i],Bot?KitOf(Bot):KitOf(Real[0]));if(D>0&&!Veil)StoryPut(Real[i],FeetOf(Real[0])+FVector(0,90,0),Real[0]->GetActorRotation().Yaw);}}}
 if(Real.Num()>1){if(Bot){if(auto C=Bot->GetController())C->Destroy();Bot->Destroy();}return;}
 if(!Bot&&Real.Num()&&(BotIn-=D)<=0){
  BotIn=1;FActorSpawnParameters How;How.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;const FVector At=Real[0]->GetActorLocation()+FVector(0,120,4);
  Bot=GetWorld()->SpawnActor<ARunner>(At,Real[0]->GetActorRotation(),How);if(!Bot)return;Bot->Bot=true;Bot->Who=Other;Bot->Figure=Other==Story::Fields?0:1;Bot->DisplayName=Story::Speaker(Other);Bot->Endless=true;Met.Add(Bot);
#ifdef FOLK_READY
  AController* Mind=GetWorld()->SpawnActor<APartnerMind>(How);
#else
  AController* Mind=GetWorld()->SpawnActor<AStoryHand>(How);
#endif
  if(Mind)Mind->Possess(Bot);Outfit(Bot,Going?KitOf(Real[0]):First);Bot->Stand(100,2);UE_LOG(LogTemp,Display,TEXT("STORY %s joins as the partner"),*Bot->DisplayName);
 }
 // He finds what he needs by himself: the same guns as the player, and never without ammunition for long.
 if(Bot&&Real.Num()&&D>0){Bot->Owned=Real[0]->Owned&~16;Bot->Rank=FMath::Max(0,Real[0]->Rank-1);if(!Fighting()){Bot->Shells=FMath::Max(Bot->Shells,32);Bot->Carbine=FMath::Max(Bot->Carbine,150);}}
}
// ---- one beat after the other -------------------------------------------------------------------
void ACampaign::Clear(){
 const auto S=FieldOf(this);TArray<AHollow*> Old;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)Old.Add(*Z);for(auto Z:Old)Z->Destroy();S->Owed.Reset();S->ClearHazards();S->Chief=nullptr;S->BossDue=S->BossRound=false;S->ChiefHealth=S->BossTries=0;S->PulseLeft=0;S->HordeRemaining=0;S->Phase=0;Need=0;
}
void ACampaign::Fight(int32 Size,int32 Hard,bool Boss){
 const auto S=FieldOf(this);static const float More[]={.75f,1,1.2f,1.4f};const float Hands=S->Crowd()/10.f;
 Need=FMath::Max(1,FMath::RoundToInt(Size*More[FMath::Clamp(S->Difficulty,0,3)]*(Hands>1?1+(Hands-1)*.7f:1)));if(StoryTest())Need=FMath::Min(Need,4);
 S->Wave=Hard;S->Phase=1;S->Clock=1;S->Reinforce=.8f;S->Seed=0;S->PulseLeft=0;S->Relax=0;S->Extra=0;S->Owed.Reset();S->DropsLeft=FMath::RandRange(3,4);S->BossRound=Boss;S->BossDue=Boss;S->BossIn=0;S->BossTries=S->ChiefHealth=0;S->HordeRemaining=Need+Boss;S->Looted=0;S->ForceNetUpdate();
 // The title of a chapter stands alone: whoever comes first comes when it has gone (StoryOver in StoryHud.inl).
 if(Titled!=Chapter){Titled=Chapter;S->Reinforce=TitleFrom+TitleFor;if(Boss)S->BossIn=TitleFrom+TitleFor;UE_LOG(LogTemp,Display,TEXT("STORY nobody comes for %.1f s, the title is up"),TitleFrom+TitleFor);}
}
void ACampaign::Keep(){
 KeptPieces=Pieces;Kept.Reset();for(auto R:StoryCrew(FieldOf(this))){FHold H;H.Kit=KitOf(R);H.P=FeetOf(R);H.Yaw=R->GetActorRotation().Yaw;Kept.Add(R,H);}
}
void ACampaign::Restore(){
 const auto S=FieldOf(this);Clear();ClearDrops(S);if(S->Train&&S->Train->Run)S->Train->Go(ERun::Away);S->LineCue=0;Pieces=KeptPieces;Kin=1;int32 i=0;
 for(auto R:StoryCrew(S)){R->Stand(100,3);if(const auto H=Kept.Find(R)){Outfit(R,H->Kit);StoryPut(R,H->P,H->Yaw);}else{const auto First_=Kept.CreateConstIterator();if(First_)StoryPut(R,First_->Value.P+Beside(i,First_->Value.Yaw),First_->Value.Yaw);}R->Cash+=250;i++;}
}
void ACampaign::Enter(int32 Which,bool Again){
 const auto S=FieldOf(this);const auto& All=Story::Beats(Chapter);if(!All.IsValidIndex(Which)){UE_LOG(LogTemp,Error,TEXT("STORY chapter %d has no beat %d"),Chapter+1,Which);return;}
 const float Had=Again&&Now().Kind==Story::KStand?Left:Resume>0?Resume:-1;Resume=0;Tries=Again?Tries+1:0;Pushed=-1;Lost.Reset();Netted=false;Scare=0;Peace=99;Flow=1;Astray=0;Halted=false;Waiter.Reset();Behind.Reset();Fetching=false;Idler.Reset();Beat=uint8(Which);Turn++;Since=GetWorld()->GetTimeSeconds();BeatFor=0;Near=0;Part=0;Left=-1;Press=0;Ready=0;Yes.Reset();Veil=0;VeilFor=0;Spot=FVector::ZeroVector;const auto& B=Now();
 for(auto R:StoryCrew(S)){if(R->Life<=0)R->Stand(60,3);R->Helping=false;}
 if(!Again)Keep();
 if(Now().Kind==Story::KReach||Now().Kind==Story::KUse||Now().Kind==Story::KRest){if(!Now().Size)Titled=Chapter;} // no fight in it: the title has all the time it needs
 FVector P;float Yaw;if(!B.Mark.IsEmpty()&&B.Kind!=Story::KBoss&&S->MarkAt(B.Mark,P,Yaw))Spot=P;
 UE_LOG(LogTemp,Display,TEXT("STORY chapter %d beat %d kind %d '%s' scene %d%s"),Chapter+1,Beat,B.Kind,B.Task,B.Scene,Again?TEXT(" again"):TEXT(""));
 using namespace Story;Later=0;const auto Bark_=[&](const TCHAR* Kind,float In){LaterKind=Kind;Later=In;};
 switch(B.Kind){
 case KScene:Clear();Play(B.Scene);if(B.Scene==SRoof)Families=true;break;
 case KWave:case KEscort:Fight(B.Size,B.Hard,false);if(B.Kind==KEscort)Families=true;if(B.Floor==3)Bark_(TEXT("floor3"),1.5f);else if(B.Floor==8)Bark_(TEXT("floor8"),1.5f);else if(FMath::RandBool())Bark_(TEXT("more"),6);break;
 case KBoss:Fight(B.Size,B.Hard,true);break;
 case KRest:S->Phase=0;Left=StoryTest()?1.f:B.Secs;if(!B.Mark.IsEmpty()){Crate=!Spot.IsZero()?FVector(Spot)+FVector(0,0,100):FVector::ZeroVector;}Spot=FVector::ZeroVector;Bark_(TEXT("shop"),3);break;
 case KReach:if(B.Size)Fight(B.Size,B.Hard,false);if(B.Floor>2)Bark_(TEXT("stairs"),2);break;
 case KStand:Families=true;Fight(20,5,false);{float Told_=0;Left=FParse::Value(FCommandLine::Get(),TEXT("Stand="),Told_)?Told_:StoryTest()?15.f:B.Secs;Whole=FMath::Max(1.f,Left);}Need=100000;
  // Ten minutes are long: whoever falls in the second or third push starts again in the lull before it, not at the beginning.
  if(Had>0){const float Gone=1-Had/Whole;Left=Whole*(1-(Gone<.31f?0:Gone<.65f?.31f:.65f));for(float M:{480.f,420.f,300.f,240.f,120.f,60.f})Part+=Left<M;UE_LOG(LogTemp,Display,TEXT("STORY the stand goes on with %.0f of %.0f s left, try %d, milder by %d"),Left,Whole,Tries+1,Milder());}break;
 case KFade:Clear();Veil=2;break;
 case KEnd:Clear();Veil=2;break;
 default:break;}
 if(B.Floor>=12)Families=Families||Which>BeatOf(ChHotel,SReunion);
#ifdef FOLK_READY
 if(B.Kind==KScene&&B.Scene==SLastLight){Families=false;AFolk::Clear(GetWorld());} // they flew off in the scene before: left standing, they would hang in the air where their seats were
#endif
 S->ForceNetUpdate();ForceNetUpdate();
}
void ACampaign::Advance(){
 const auto& B=Now();if(B.Gives)for(auto R:StoryCrew(FieldOf(this)))if(!(R->Owned&(1<<B.Gives))){
  R->Owned|=1<<B.Gives;if(int32* Stock=R->Spare(B.Gives))*Stock=B.Gives==3?32:150;R->Rounds[R->Tool]=R->Clip;R->Tool=B.Gives;R->ReloadTime=0;R->Clip=R->Rounds[B.Gives]=R->Holds(B.Gives);R->ForceNetUpdate();}
 if(Beat+1<Story::Beats(Chapter).Num())Enter(Beat+1);
}
void ACampaign::Fell(const TCHAR* Why){
 if(Veil||Beat==Aboard)return; // between two chapters there is nothing to go back to
 UE_LOG(LogTemp,Display,TEXT("STORY the crew fell in chapter %d beat %d: %s%s"),Chapter+1,Beat,Why,Now().Kind==Story::KStand?*FString::Printf(TEXT(", %.0f s left"),Left):TEXT(""));Scene=0;Veil=1;VeilFor=0;ForceNetUpdate();
}
void ACampaign::Cross(){const auto S=FieldOf(this);Chapter=uint8(FMath::Min(Chapter+1,Story::Chapters-1));S->Chapter=S->StoryRoom=Chapter;Beat=Aboard;Turn++;Crate=Spot=FVector::ZeroVector;ForceNetUpdate();}
// ---- scenes --------------------------------------------------------------------------------------
void ACampaign::Play(uint8 What){
 const auto S=FieldOf(this);Scene=What;SceneAt=GetWorld()->GetTimeSeconds();SceneFor=0;for(auto R:StoryCrew(S)){if(R->Life<=0)R->Stand(40,3);R->Helping=false;R->Immunity=FMath::Max(R->Immunity,2.f);}ForceNetUpdate();UE_LOG(LogTemp,Display,TEXT("STORY scene %d begins"),What);
 // Nobody infected stands about in a scene. Before most of them everything is cleared already; this is for those that begin in between: a piece picked up, the gun built, the train.
 {TArray<AHollow*> Left_;double Near_=1e9;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z){Left_.Add(*Z);for(auto R:StoryCrew(S))Near_=FMath::Min(Near_,FVector::Dist(R->GetActorLocation(),Z->GetActorLocation()));}
  for(auto Z:Left_)Z->Destroy();if(Left_.Num()){UE_LOG(LogTemp,Display,TEXT("STORY scene %d: %d infected taken away, the nearest was %.0f m off"),What,Left_.Num(),Near_*.01);}}
#ifdef CINEMA_READY
 // Whoever pressed the key is the one who reaches for the thing; a scene nobody called has the first of the crew.
 const auto Crew_=StoryCrew(S);ARunner* Lead=Hand.Get();Hand=nullptr;if(!Lead||Lead->Life<=0)Lead=Crew_.Num()?Crew_[0]:nullptr;Led=Lead;if(!ACinema::Play(S,What,Lead))UE_LOG(LogTemp,Warning,TEXT("STORY scene %d cannot be played"),What);
#endif
}
void ACampaign::OnScene(AField* S,uint8 What,bool Skipped){if(HasAuthority()&&S==FieldOf(this))SceneDone(What,Skipped);}
void ACampaign::OnNews(AField* S,FName What){if(S==FieldOf(this))S->OpenGate(What);}
void ACampaign::SceneDone(uint8 What,bool Skipped){
 if(!Scene||Scene!=What)return;Scene=0;const auto& B=Now();UE_LOG(LogTemp,Display,TEXT("STORY scene %d done%s after %.1f s"),What,Skipped?TEXT(", skipped,"):TEXT(""),SceneFor);for(auto R:StoryCrew(FieldOf(this)))R->Immunity=FMath::Max(R->Immunity,1.5f);
 if(What==Story::SPart){Piece=0;if(Pieces==Story::PieceAll){Hand=Led;Play(Story::SZappp);}}
 else if(What==Story::SZappp){for(auto R:StoryCrew(FieldOf(this),false)){R->Owned|=16;R->Cells=200;R->Rounds[R->Tool]=R->Clip;R->Tool=4;R->ReloadTime=0;R->Clip=R->Rounds[4]=R->Holds(4);R->ForceNetUpdate();}}
 else if(B.Kind==Story::KRide){Part=3;Veil=2;}
 else if(B.Kind==Story::KScene&&B.Scene==What)Advance();
 ForceNetUpdate();
}
struct FTaleTest;static void StoryTestStep(ACampaign* T,AField* S,float D);static void StorySeenStep(ACampaign* T,AField* S);
// ---- the clock of the story -----------------------------------------------------------------------
void ACampaign::Tick(float D){
 Super::Tick(D);const auto S=FieldOf(this);if(!S||S->Tale!=this)return;
 if(HasAuthority()&&Going){
  Crew(D);
  if(Scene){
   SceneFor+=D;
#ifdef CINEMA_READY
   static const bool Hurry=StoryTest()||(FParse::Param(FCommandLine::Get(),TEXT("LitSoak"))&&!FParse::Param(FCommandLine::Get(),TEXT("SoakScenes")));if(Hurry&&SceneFor>1)for(auto R:StoryCrew(S,false))ACinema::Skip(R);
   if(Scene&&SceneFor>2&&!ACinema::Busy(this))SceneDone(Scene,false); // it ended without a word, or never began
#else
   if(SceneFor>(StoryTest()?.5f:3.f))SceneDone(Scene,false);
#endif
  }else if(Veil)StepVeil(D);else StepBeat(D);
#ifdef FOLK_READY
  AFolk::Step(S,D); // the families and the pilot
#endif
 }
 if(HasAuthority()&&Going&&StoryTest())StoryTestStep(this,S,D);
 if(StoryTest())StorySeenStep(this,S);
 Show(D);
}
void ACampaign::StepVeil(float D){
 const auto S=FieldOf(this);VeilFor+=D;
 if(Veil==1){if(VeilFor>(StoryTest()?.2f:2.2f)){Restore();Enter(Beat,true);if(Veil==1){UE_LOG(LogTemp,Error,TEXT("STORY chapter %d beat %d could not begin again, the picture comes back anyway"),Chapter+1,Beat);Veil=0;VeilFor=0;}}return;}
 const uint8 Kind=Now().Kind;if(Kind==Story::KRide){StepRide(D);return;}
 if(Kind==Story::KFade&&VeilFor>1.2f&&S->Constructed==S->District){ // the old town goes behind a black picture
  const int32 Next_=Story::MapOf(FMath::Min(Chapter+1,Story::Chapters-1));VeilFor=0;Part=9;S->ChangeTown(Next_);}
}
// The lesser kin of the bosses: a few marked ones in the hard fights, more of them in the last stand, never more than three at once.
static void StorySpawned(AField* S,AHollow* Z){
 const auto T=S->Tale.Get();if(!T||Z->Kind>Crawler||StoryTest())return;const bool Stand=T->Now().Kind==Story::KStand;if(!Stand&&S->Wave<5)return;
 int32 Now_=0;for(TActorIterator<AHollow> O(S->GetWorld());O;++O)Now_+=O->Health>0&&O->Elite>0;if(Now_>=3)return;
 if(FMath::FRand()<(Stand?.03f+.01f*(S->Wave-5):.03f))MakeElite(S,Z,uint8(1+FMath::RandHelper(FMath::Min(EliteCount-1,Stand?4:2))));
}
int32 ACampaign::Milder() const{const auto S=FieldOf(this);return S?FMath::Clamp(S->Difficulty<2?Tries:Tries-2,0,4):0;}
void ACampaign::StepBeat(float D){
 const auto S=FieldOf(this);const auto& B=Now();BeatFor+=D;using namespace Story;
 if(Later>0&&(Later-=D)<=0)Bark(*LaterKind,20);
 const auto Up=StoryCrew(S,false);if((B.Kind==KReach||B.Kind==KUse)&&!Spot.IsZero())StepFree(D);
 switch(B.Kind){
 case KWave:case KBoss:case KEscort:
  // The last few do not keep anybody waiting: they walk as fast as their legs go. Within what their steps can show.
  if(B.Kind!=KBoss&&Part==0&&S->Phase==1&&S->Seed>=Need&&S->HordeRemaining<=3){Part=1;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Health>0&&!Z->Heavy())Z->Pace=FMath::Max(Z->Pace,FMath::Min(1.65f,Z->Pace*1.5f));}
  StepNet(D);
  if(BeatFor>1&&S->Phase==0){Bark(TEXT("clear"),25);Advance();}break;
 case KRest:Left=FMath::Max(0.f,Left-D);if(Up.Num()&&Ready>=Up.Num())Left=FMath::Min(Left,1.f);if(Left<=0)Advance();break;
 case KReach:{
  if(Spot.IsZero()){if(BeatFor>2)Advance();break;}
  int32 In=0,All=0;for(auto R:Up)if(R->Life>0){All++;const FVector Off=FeetOf(R)-FVector(Spot);In+=Off.Size2D()<420&&FMath::Abs(Off.Z)<190;}
  Near=In?Near+D:0;if(StoryTest()&&BeatFor>1.5f&&!In)Gather(B.Mark);// Whoever is at the goal waits for the others. Those who are close get ten seconds; those further off than 15 m half a minute, less if they do not move at all, and never while infected are
  // at them. In the hotel somebody may be after a piece of the Zappp: as long as one is missing nobody is fetched but who has stood still for a whole minute. Who lies wounded is fetched at once.
  const auto Far_=[&](const ARunner* R){return FVector::Dist(FeetOf(R),FVector(Spot))>1500;};const bool Hunt_=Chapter==ChHotel&&Pieces!=PieceAll;ARunner* Front=nullptr;ARunner* Last=nullptr;bool Hold=false,Soon=true;
  for(auto R:Up)if(R->Life>0){auto& Q=Idler.FindOrAdd(R,FIdle{FeetOf(R),R->GetBaseAimRotation(),R->Shots,0.f});if(FVector::Dist(Q.P,FeetOf(R))>40||Q.Shots!=R->Shots||!Q.Aim.Equals(R->GetBaseAimRotation(),2)){Q={FeetOf(R),R->GetBaseAimRotation(),R->Shots,0.f,Q.Base,Q.Held,Q.Shove,Q.Fired,Q.Ring,Q.Toil};}else Q.For+=D; // a step, a look around or a shot, and they are there
   if(FVector::Dist(Q.Base,FeetOf(R))>300){Q.Base=FeetOf(R);Q.Held=0;}else Q.Held+=D; // how long not more than 3 m from one place, whatever they do there
   if(!Far_(R)){if(!Front)Front=R;continue;}Last=R;bool Fight_=false;for(TActorIterator<AHollow> Z(GetWorld());Z&&!Fight_;++Z)Fight_=Z->Active()&&FVector::Dist(Z->GetActorLocation(),R->GetActorLocation())<1000;
   Hold|=Fight_||(Hunt_?Q.For<60&&Q.Held<60:Near<30&&Q.For<20);Soon&=!Fight_&&(Hunt_?Q.For>=50||Q.Held>=50:Near>=20||Q.For>=10);}
  Fetching=In&&Last&&Front&&Soon;
  const FString W_=In&&Last&&Front?Front->DisplayName:FString(),L_=In&&Last&&Front?Last->DisplayName:FString();if(W_!=Waiter||L_!=Behind){Waiter=W_;Behind=L_;if(!W_.IsEmpty())UE_LOG(LogTemp,Display,TEXT("STORY %s is at the goal and waits for %s"),*W_,*L_);}
  if(All&&(In==All||(Near>10&&!Hold))){for(auto R:Up)if(Far_(R)){UE_LOG(LogTemp,Display,TEXT("STORY %s is fetched to the goal, life %d, %.0f s waited, still for %.0f s, in one place for %.0f s"),*R->DisplayName,R->Life,Near,Idler.Contains(R)?Idler[R].For:0.f,Idler.Contains(R)?Idler[R].Held:0.f);StoryPut(R,FVector(Spot)+Beside(1,0),R->GetActorRotation().Yaw);}Waiter.Reset();Behind.Reset();Fetching=false;Advance();}break;}
 case KUse:if(Spot.IsZero()){if(BeatFor>2)Advance();}else if(StoryTest()&&BeatFor>1){Gather(B.Mark);if(Up.Num())Used(Up[0],211);}break;
 case KStand:{
  for(auto R:StoryCrew(S)){if(R->Life>0){if(const double* W=StoryLies.Find(R)){UE_LOG(LogTemp,Display,TEXT("STORY STAND %s is up again after %.0f s"),*R->DisplayName,S->GetWorld()->GetTimeSeconds()-*W);StoryLies.Remove(R);}}
   else if(!StoryLies.Contains(R)){StoryLies.Add(R,S->GetWorld()->GetTimeSeconds());StoryDowns.FindOrAdd(R)++;UE_LOG(LogTemp,Display,TEXT("STORY STAND %s is down at height %.0f, %.0f s left, clock %s"),*R->DisplayName,FeetOf(R).Z,Left,Halted?TEXT("stands"):TEXT("runs"));}}
  // Three pushes with two short lulls between them. Each is harder than the one before.
  // The clock runs only while one of the players is on the roof or on the stairs right under it; whoever lies there wounded counts. The partner alone does not.
  // On the floor below it only stands still. Further down than that for fifteen seconds, and they go for the families (StoryAstray).
  if(const auto Top=S->Marks.Find(TEXT("roof"));Top&&!StoryTest()){
   bool Here=false,Close=false,Able=false;for(auto R:Up){const FVector F=FeetOf(R);const double Low=F.Z-Top->P.Z;Here|=Low>-60||(Low>-400&&FMath::Abs(F.X)>1600);Close|=Low>-470;Able|=R->Life>0;}
   if(Up.Num()&&Halted==Here){Halted=!Here;UE_LOG(LogTemp,Display,TEXT("STORY the stand: %s, %.0f s left"),Halted?TEXT("nobody is on the roof, the clock stands"):TEXT("back on the roof, the clock runs"),Left);}
   if(Here)Astray=0;else if(Close)Astray=FMath::Max(0.f,Astray-D*3);else if(Able){if(Astray<=StoryPatience&&Astray+D>StoryPatience){UE_LOG(LogTemp,Display,TEXT("STORY the stand: too long away, they go for the families"));}Astray+=D;}}
  const float Gone=1-Left/Whole;if(!Halted)Left=FMath::Max(0.f,Left-D);const int32 Push=Gone<.31f?0:Gone<.65f?1:2;// harder by lit.StandStep or -StandStep (StandWay); the pauses are 36, 24, then 12 s
  const int32 Up_=StandUp(S);const float Near_=.02f*FMath::Min(2,Up_),From[]={0,.35f-Near_,.69f-Near_},To[]={.29f,.63f,1.01f};const bool Lull=Gone<From[Push]||Gone>To[Push];
  static const int32 Hard[]={5,7,9};
  static int32 Soft=-99,Less=100;if(Soft==-99){Soft=0;FParse::Value(FCommandLine::Get(),TEXT("-StandSoft="),Soft);FParse::Value(FCommandLine::Get(),TEXT("-StandPress="),Less);} // for measuring only: weaker ones, or fewer at a time in percent
  // Every fall makes the next try a little milder, four times at most, on the two hard levels from the third fall on: weaker ones, slightly fewer at a time,
  // and more patience for the families (StepKin). Nobody is told. Each push is a checkpoint with what the crew has at that moment.
  if(Pushed<0)Pushed=Push;else if(Push>Pushed){Pushed=Push;Keep();SaveIn=.5f;UE_LOG(LogTemp,Display,TEXT("STORY the stand, push %d: kept"),Push+1);}
  const int32 Mild=Milder();S->Wave=FMath::Max(2,Hard[Push]+StandWay(S).Hard[Push]-Soft-Mild);Need=S->Seed+60;const float In=FMath::Clamp((Gone-From[Push])/(To[Push]-From[Push]),0.f,1.f);Press=Lull?0:FMath::Min(1.f,.3f+.2f*Push+.4f*In)*Less*.01f*(1-.07f*Mild);if(Lull)S->Reinforce=FMath::Max(S->Reinforce,.6f);
  // The first push begins slowly and stays a quarter below the full number; the peak is in the last three minutes.
  Flow=(Push==0?.3f+.45f*FMath::Min(1.f,In*1.6f):Push==1?.7f+.2f*In:Left>180?.85f:1.05f)*StandWay(S).More[Push]*Less*.01f*(1-.07f*Mild);
  if(Tries)Flow*=FMath::Clamp(.45f+.55f*BeatFor/40,0.f,1.f); // after a fall nobody stands in the middle of the crowd at once: forty seconds until it is back
  // The last minutes are said out loud.
  static const TPair<float,const TCHAR*> Marks_[]={{480.f,TEXT("b_f_eight")},{420.f,TEXT("b_segal_1")},{300.f,TEXT("b_t_five")},{240.f,TEXT("b_segal_2")},{120.f,TEXT("b_f_two")},{60.f,TEXT("b_t_one")}};for(int32 i=0;i<6;i++)if(Part==i&&Left<Marks_[i].Key){if(Bark(Marks_[i].Value,0)||Left<Marks_[i].Key-12)Part++;break;} // waits up to 12 s while somebody else talks
  if(Left<=0){for(auto R:StoryCrew(S))UE_LOG(LogTemp,Display,TEXT("STORY STAND held at try %d, step %d: %s life %d, down %d times, shells %d rifle %d cells %d, families %.2f"),Tries+1,Up_,*R->DisplayName,R->Life,StoryDowns.FindRef(R),R->Shells,R->Carbine,R->Cells,Kin);Clear();Advance();}break;}
 case KRide:StepRide(D);break;
 default:break;}
 StepKin(D);
}
// The train: call it, ride, and get off in the next chapter. Transit's own rules drive it (StepLine).
void ACampaign::StepRide(float D){
 const auto S=FieldOf(this);const auto T=S->Train.Get();if(!T)return;const float A=T->Age();
 if(Part==0){if(S->Phase==1)return;Part=1;S->LineCue=2;S->Trickle=6;T->Call(S->District,S->District,int8(FaceWay(S->District,Story::MapOf(FMath::Min(S->Chapter+1,Story::Chapters-1)))));}
 if(Part==1&&T->Part()==ERun::Away&&!S->LineCue)Part=0; // it left without anybody: the next one comes
 if(Part==1&&StoryTest()&&T->Part()==ERun::Open&&A>1)for(auto R:StoryCrew(S))if(!T->Inside(R->GetActorLocation()))T->Seat(R);
 if(Part==1&&T->Part()==ERun::Tunnel&&A>1.5f){Part=2;if(const uint8 What=Now().Scene)Play(What);else Part=3;}
 if(Beat==Aboard&&T->Part()==ERun::Open&&T->From==S->District&&A>.6f){S->LineCue=0;if(Veil){Beat=0;Arrive();}Enter(0);}
}
// Somebody who has a way to go, pushes forward for eight seconds and gets nowhere, or walks for forty-five without getting more than 3 m away, with nothing alive near and
// without a shot: set to the next free place along the way.
// Only where the task is to go somewhere, so nobody is moved who leans against a wall and fights.
void ACampaign::StepFree(float D){
 const auto S=FieldOf(this);if(!S->TownNav.IsValid()||S->TownNav->First.IsEmpty()||StoryTest())return;auto& Nav=*S->TownNav;const double Now_=GetWorld()->GetTimeSeconds();
 for(auto R:StoryCrew(S,false)){
  if(R->Life<=0)continue;auto& Q=Idler.FindOrAdd(R,FIdle{FeetOf(R),R->GetBaseAimRotation(),R->Shots,0.f});const auto M=Cast<URunnerMove>(R->GetCharacterMovement());
  const bool Stuck_=M&&!M->Climbing()&&M->GetCurrentAcceleration().Size2D()>200&&R->GetVelocity().Size()<35&&Q.Fired==R->Shots;if(Q.Fired!=R->Shots)Q.Shove=Q.Toil=0;Q.Fired=R->Shots;
  if(const FVector To_=FeetOf(R)-FVector(Spot);To_.Size2D()<(Now().Kind==Story::KReach?420:250)&&FMath::Abs(To_.Z)<190){Q.Shove=Q.Toil=0;continue;} // there already: whoever walks about while the others come is left alone
  Q.Shove=Stuck_?Q.Shove+D:FMath::Max(0.f,Q.Shove-D*(R->GetVelocity().Size2D()>150?8:1));
  if(FVector::Dist(Q.Ring,FeetOf(R))>300||Q.Shove<=0&&Q.Toil<=0){Q.Ring=FeetOf(R);Q.Toil=0;}if(M&&M->GetCurrentAcceleration().Size2D()>200)Q.Toil+=D;if(Q.Toil<45&&Q.Shove<8)continue;const bool Round=Q.Shove<8;
  bool Near_=false;for(TActorIterator<AHollow> Z(GetWorld());Z&&!Near_;++Z)Near_=Z->Active()&&FVector::Dist(Z->GetActorLocation(),R->GetActorLocation())<1200;if(Near_){Q.Shove=FMath::Min(Q.Shove,4.f);Q.Toil=FMath::Min(Q.Toil,20.f);continue;}
  // along the way to the goal; without one, or where no way leads on, any place near that has one
  const FVector Me=FeetOf(R);const auto& Cost=Nav.Route(this,FVector(Spot),Now_);const auto Fits=[&](const FVector& P){FCollisionQueryParams Skip;Skip.AddIgnoredActor(R);return !GetWorld()->OverlapBlockingTestByChannel(P+FVector(0,0,R->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+5),FQuat::Identity,ECC_Pawn,R->GetCapsuleComponent()->GetCollisionShape(3),Skip);};
  int32 Best=-1;double Least=1e18;const int32 Mine=Nav.Find(Me,5);const int32 Here=Mine>=0&&Cost[Mine]!=FTownNav::Far?Cost[Mine]:60000;
  for(int32 i=0;i<Nav.Nodes.Num();i++){if(Cost[i]==FTownNav::Far||Cost[i]>=Here)continue;const FVector P=Nav.Point(i);const double G=FVector::Dist(P,Me);if(G<(Round?320:110)||G>(Round?1200:600))continue;const double Worth=G+FMath::Abs(P.Z-Me.Z)*1.5;if(Worth<Least&&Fits(P)){Least=Worth;Best=i;}}
  Q.Toil=0;if(Best<0){Q.Shove=2;UE_LOG(LogTemp,Warning,TEXT("STORY %s pushes at %s and gets nowhere, no free place found"),*R->DisplayName,*Me.ToCompactString());continue;}
  const FVector To=Nav.Point(Best);UE_LOG(LogTemp,Display,TEXT("STORY %s %s at %s and got nowhere: set to %s, %.0f on"),*R->DisplayName,Round?TEXT("went round for 45 s"):TEXT("pushed for 8 s"),*Me.ToCompactString(),*To.ToCompactString(),FVector::Dist(Me,To));Q.Shove=0;
  R->GetCharacterMovement()->StopMovementImmediately();R->SetActorLocation(To+FVector(0,0,R->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+5),false,nullptr,ETeleportType::TeleportPhysics);R->ForceNetUpdate();}
}
// The net: when only one or two of a wave are left and for eight seconds no player had a free line to one of them although somebody is within 15 m, or it stood still
// that long without being looked at, or was at the families that long and nobody hurt it, it is put into the open near a player, never before anybody's eyes. Until a player looks at it, six seconds at most, the families lose nothing.
// -NetTest hides the last ones on purpose and holds them there until the net strikes.
void ACampaign::StepNet(float D){
 const auto S=FieldOf(this);if(S->Phase!=1||S->Seed<Need||S->HordeRemaining>2||S->HordeRemaining<1||StoryTest()){if(Lost.Num())Lost.Reset();Netted=false;return;}
 if((NetPoll-=D)>0)return;const float Step=.5f;NetPoll=Step;Netted=false;static const bool Test=FParse::Param(FCommandLine::Get(),TEXT("NetTest"));
 const auto Free=[&](const ARunner* R,const FVector& Mid,double Half){const FVector Eyes=R->GetActorLocation()+FVector(0,0,60);FHitResult H;for(double Up:{.75,.0})if(!GetWorld()->LineTraceSingleByObjectType(H,Eyes,Mid+FVector(0,0,Half*Up),FCollisionObjectQueryParams(ECC_WorldStatic)))return true;return false;};
 TArray<ARunner*> Crew_;for(auto R:StoryCrew(S,false))if(R->Life>0)Crew_.Add(R);if(Crew_.IsEmpty())return;
 // somebody who has not stirred for ten seconds sees nothing; unless nobody else is there
 TArray<ARunner*> Awake;for(auto R:Crew_){auto& Q=Idler.FindOrAdd(R,FIdle{FeetOf(R),R->GetBaseAimRotation(),R->Shots,0.f});if(FVector::Dist(Q.P,FeetOf(R))>40||Q.Shots!=R->Shots||!Q.Aim.Equals(R->GetBaseAimRotation(),2))Q={FeetOf(R),R->GetBaseAimRotation(),R->Shots,0.f,Q.Base,Q.Held,Q.Shove,Q.Fired,Q.Ring,Q.Toil};else Q.For+=Step;if(Q.For<10)Awake.Add(R);}if(Awake.IsEmpty())Awake=Crew_;
 for(TActorIterator<AHollow> Z(GetWorld());Z;++Z){
  if(Z->Health<=0||Z->Kind==Night::Titan)continue;const double Half=Z->Hull->GetScaledCapsuleHalfHeight();FVector Me=Z->GetActorLocation();FLost* Q=Lost.Find(*Z);
  if(!Q){Q=&Lost.Add(*Z);
   if(Test&&S->TownNav.IsValid())for(int32 Try=0;Try<4000;Try++){const FVector P=S->TownNav->Point(FMath::RandHelper(S->TownNav->Nodes.Num()))+FVector(0,0,Half+4);bool Hid=false;for(auto R:Crew_)Hid|=FVector::Dist(P,R->GetActorLocation())<1200;for(auto R:Crew_)if(Hid&&Free(R,P,Half))Hid=false;if(Hid){Me=P;UE_LOG(LogTemp,Display,TEXT("STORY NET test hides kind %d at %s"),Z->Kind,*P.ToCompactString());break;}}
   Q->At=Me;}
  if(Test&&!Q->Struck){Z->SetActorLocation(Q->At,false,nullptr,ETeleportType::TeleportPhysics);Me=Q->At;}
  bool Open=false,Looked=false,Close=false;for(auto R:Awake){const bool F=Free(R,Me,Half);Open|=F;Close|=FVector::Dist(R->GetActorLocation(),Me)<1500;Looked|=F&&(R->GetBaseAimRotation().Vector()|(Me-R->GetActorLocation()).GetSafeNormal())>.5;}
  if(Open)Q->Blind=0;else if(Close)Q->Blind+=Step;if(Looked||FVector::Dist(Me,Q->At)>50){Q->At=Me;Q->Still=0;}else Q->Still+=Step;
#ifdef FOLK_READY
  if(Cast<AFolk>(Z->Hunts())&&AFolk::Danger(GetWorld())>0&&!Looked&&Z->Health==Q->Had)Q->Bite+=Step;else Q->Bite=0;Q->Had=Z->Health; // at the families, and nobody hurts it
#endif
  if(Q->Struck&&Q->Moved){Q->Out+=Step;if(Looked||Q->Out>=6){UE_LOG(LogTemp,Display,TEXT("STORY NET: %s %.1f s after it was put into the open"),Looked?TEXT("a player looks at it"):TEXT("nobody looked at it"),Q->Out);Q->Struck=Q->Moved=false;Q->Blind=Q->Still=Q->Bite=Q->Out=0;Q->At=Me;}}
  if(!Q->Struck&&(Q->Blind>=8||Q->Still>=8||Q->Bite>=8)){Q->Struck=true;Q->Moved=false;Q->Out=0;UE_LOG(LogTemp,Display,TEXT("STORY NET strikes: kind %d at %s, without a free line %.1f s, still %.1f s, at the families %.1f s, mood %d, %d left"),Z->Kind,*Me.ToCompactString(),Q->Blind,Q->Still,Q->Bite,int32(Z->Mood),S->HordeRemaining);}
  if(Q->Struck&&!Q->Moved){
   if(Looked&&!Test){Q->Struck=false;Q->Blind=Q->Still=Q->Bite=0;Q->Hid=0;continue;} // found after all
   if(S->Reveal(*Z,Awake)){Q->Moved=true;Q->Out=0;Q->At=Z->GetActorLocation();double Gap=1e9,Dot=-1;bool F=false;for(auto R:Crew_){const FVector To=Q->At-R->GetActorLocation();Gap=FMath::Min(Gap,To.Size());Dot=FMath::Max(Dot,double(R->GetBaseAimRotation().Vector()|To.GetSafeNormal()));F|=Free(R,Q->At,Half);}
    UE_LOG(LogTemp,Display,TEXT("STORY NET put it to %s, %.0f from a player, free line %d, direction of looking %.2f"),*Q->At.ToCompactString(),Gap,int32(F),Dot);}
   // Hidden once and still no open place ten seconds later (everybody in a small closed room): the wave does not wait for it any longer.
   else if((Q->Out+=Step)>=10&&Q->Hid>0){UE_LOG(LogTemp,Display,TEXT("STORY NET gives up on kind %d at %s: taken away, %d left before"),Z->Kind,*Me.ToCompactString(),S->HordeRemaining);Lost.Remove(*Z);Z->Destroy();continue;}
   else if(Q->Out>=10){Q->Out=0;Q->Hid++;const bool Done=S->Relocate(*Z,true);UE_LOG(LogTemp,Display,TEXT("STORY NET found no open place, hidden one instead: %d"),int32(Done));}}
  Netted|=Q->Struck;}
}
void ACampaign::StepKin(float D){
#ifdef FOLK_READY
 if(!Families||StoryTest())return;const float In=Netted?0:AFolk::Danger(GetWorld()); // nothing is taken from them by somebody the crew cannot find (StepNet)
 // A warning before it is a loss. From full to lost with two at them (Danger 1): 40 s on Easy, 20 on Normal, 15 and 12 on the two hard ones. It comes back once they are cleared.
 static const float Drop[]={.025f,.05f,.066f,.082f},Back[]={.12f,.08f,.07f,.06f};const int32 Lv=FMath::Clamp(FieldOf(this)->Difficulty,0,3);
 // No loss without a chance: nothing counts while every player lies on the ground, and each new attack leaves at least twelve seconds on Normal, however low it already was.
 bool Able=false;for(auto R:StoryCrew(FieldOf(this),false))Able|=R->Life>0;double Gap=1e9;if(In>0)for(auto R:StoryCrew(FieldOf(this),false))for(TActorIterator<AFolk> F(GetWorld());F;++F)if(F->Kin()&&R->Life>0)Gap=FMath::Min(Gap,FVector::Dist(R->GetActorLocation(),F->GetActorLocation()));
 if(In>0){if(Peace>3){Scare=0;Kin=FMath::Max(Kin,FMath::Min(1.f,12*Drop[Lv]));UE_LOG(LogTemp,Display,TEXT("STORY families attacked: danger %.2f, meter %.2f, a player %.0f away"),In,Kin,Gap);}Scare+=D;Peace=0;}
 else {if(Peace<=3&&Peace+D>3&&Scare>0){UE_LOG(LogTemp,Display,TEXT("STORY families free again: %.0f s under attack, meter %.2f"),Scare,Kin);}Peace+=D;}
 if(Able||In<=0)Kin=FMath::Clamp(Kin+(In>0?-In*D*Drop[Lv]*(1-.15f*Milder()):Back[Lv]*D),0.f,1.f);
 // Claire calls Fields and Ruth calls Tompkins, never more often than every 15 s between them. For one player only their own calls, for two they take turns.
 if(In>0){
  const auto Last=[&](const TCHAR* Kind){const double* At=SaidWhen.Find(FName(Kind));return At?*At:-999.;};const double Time=GetWorld()->GetTimeSeconds(),C=Last(TEXT("b_claire_help")),R=Last(TEXT("b_ruth_help"));
  if(Time-FMath::Max(C,R)>15){const bool Hers=Players>1?C<=R:FieldOf(this)->HostWho!=Story::Tompkins;AFolk* Caller=nullptr;for(TActorIterator<AFolk> F(GetWorld());F;++F)if(F->Who==(Hers?Story::Claire:Story::Ruth))Caller=*F;
   if(Caller)Bark(Hers?TEXT("b_claire_help"):TEXT("b_ruth_help"),15,Caller);}}
 if(Kin<=0){UE_LOG(LogTemp,Display,TEXT("STORY families lost: %.1f s under attack, danger %.2f, the nearest player on their feet %.0f away"),Scare,In,Gap);for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Health>0&&Cast<AFolk>(Z->Hunts()))UE_LOG(LogTemp,Display,TEXT("STORY one of them: kind %d at %s, life %d, mood %d, hunts %s at %s"),Z->Kind,*Z->GetActorLocation().ToCompactString(),Z->Health,int32(Z->Mood),*Z->Hunts()->GetName(),*Z->Hunts()->GetActorLocation().ToCompactString());Fell(TEXT("the families were lost"));}
#endif
}
// ---- what players do -------------------------------------------------------------------------------
uint8 ACampaign::PieceNear(const FVector& P) const{
 const auto S=FieldOf(this);if(!S||Chapter!=Story::ChHotel)return 0;static const TPair<uint8,const TCHAR*> All[]={{Story::PieceCoil,TEXT("piece_coil")},{Story::PieceCell,TEXT("piece_cell")},{Story::PieceLens,TEXT("piece_lens")}};
 for(auto& Q:All)if(!(Pieces&Q.Key))if(const auto M=S->Marks.Find(Q.Value);M&&FVector::Dist2D(M->P,P)<190&&FMath::Abs(M->P.Z-P.Z)<190)return Q.Key;return 0;
}
static bool AtMark(const AField* S,const ARunner* R,const TCHAR* Name,double Far=190){const auto M=S->Marks.Find(Name);const FVector P=FeetOf(R);return M&&FVector::Dist2D(M->P,P)<Far&&FMath::Abs(M->P.Z-P.Z)<190;}
static bool Builds(const AField* S,const ACampaign* T,const ARunner* R){return T->Pieces==Story::PieceAll&&!(R->Owned&16)&&AtMark(S,R,TEXT("workbench"));}
bool ACampaign::Wants(const ARunner* R) const{
 const auto S=FieldOf(this);if(!S||!R||R->Life<=0||Paused()||S->Phase==1)return false;const FVector P=FeetOf(R);
 if(Now().Kind==Story::KUse&&!Spot.IsZero()){const FVector Off=P-FVector(Spot);if(Off.Size2D()<210&&FMath::Abs(Off.Z)<190)return true;}
 return PieceNear(P)||Builds(S,this,R);
}
void ACampaign::Used(ARunner* R,int32 Act){
 const auto S=FieldOf(this);if(!S||Paused())return;
 if(Act==212){if(Now().Kind!=Story::KRest)return;if(Yes.Contains(R))Yes.Remove(R);else Yes.Add(R);Ready=0;for(auto Q:StoryCrew(S,false))Ready+=Yes.Contains(Q);ForceNetUpdate();return;}
 if(!Wants(R))return;
 Hand=R;
 if(const uint8 Got=PieceNear(FeetOf(R))){Pieces|=Got;Piece=Got;Play(Story::SPart);return;}
 if(Builds(S,this,R)){Play(Story::SZappp);return;}
 if(Now().Kind==Story::KUse)Advance();
 Hand=nullptr;
}
static bool StoryUse(ARunner* P,AField* S,int32 Act){
 if(Act==214||Act==215){ // this player has opened a page during a scene, or closed it: nobody waits for them
#ifdef CINEMA_AWAY
  ACinema::Away(P,Act==214);
#endif
  return true;}
 if(Act==210){
#ifdef CINEMA_READY
  ACinema::Skip(P);
#else
  if(S->Tale&&S->Tale->Scene)S->Tale->SceneDone(S->Tale->Scene,true);
#endif
  return true;}
 if(!S->InStory()||!S->Tale)return false;if(S->Tale->Paused())return Act!=61;if(P->Life<=0)return Act!=61;
 if(Act==20){S->Tale->Used(P,212);return true;}if(Act==211||Act==212){S->Tale->Used(P,Act);return true;}
#ifdef FOLK_READY
 if(Act==213){AFolk::Order(S->GetWorld(),P);return true;}
#endif
 return false;
}
// The Use key at something the story waits for.
static bool StoryKey(ARunner* P,AField* S){if(!S->Tale||!S->Tale->Wants(P))return false;P->Use(211,FRotator::ZeroRotator);if(auto F=AGunFX::Get(P))F->Cue(TEXT("Draw"),1.f,1.1f);return true;}
// Every frame of the player's own game, before any key is read. True: a scene or a black picture has them.
static bool StoryTick(ARunner* P,AField* S,float D){
#ifdef CINEMA_READY
 if(ACinema::Holds(P,D))return true;
#endif
 const auto T=S->Tale.Get();if(!S->InStory()||!T)return false;const auto PC=Cast<APlayerController>(P->GetController());
 if(T->Veil==2&&S->Constructed==S->District&&P->Built!=S->District){P->Built=S->District;P->Use(180+S->District,FRotator::ZeroRotator);} // this machine has the new town standing
 if(!T->Paused()){if(PC&&P->Menu==0&&PC->WasInputKeyJustPressed(EKeys::H)&&T->Families)P->Use(213,FRotator::ZeroRotator);return false;}
 if(P->Menu==3)P->Menu=0;
#ifndef CINEMA_READY
 static float Hold=0;if(T->Scene&&PC&&PC->IsInputKeyDown(EKeys::SpaceBar)){if((Hold+=D)>.7f){Hold=-9;P->Use(210,FRotator::ZeroRotator);}}else Hold=0;
#endif
 // Nobody is ever locked in behind a black picture: after ten seconds of it Escape opens the pause page.
 static float Dark=0;Dark=T->Veil?Dark+D:0;if(Dark>10&&PC&&P->Menu==0&&PC->WasInputKeyJustPressed(EKeys::Escape))P->Menu=2;
 return P->Menu==0; // the pause menu still works
}
// ---- what is said in play ---------------------------------------------------------------------------
bool ACampaign::Bark(const TCHAR* Kind,float Gap,AActor* By){
 const auto S=FieldOf(this);const double Time=GetWorld()->GetTimeSeconds();if(!HasAuthority()||Paused()||Time<Hushed)return false;double& When=SaidWhen.FindOrAdd(FName(Kind),-999.);if(Time-When<Gap)return false;
 FString Id;const auto Crew_=StoryCrew(S);if(FString(Kind).StartsWith(TEXT("b_"))){Id=Kind;const uint8 Is=Id.StartsWith(TEXT("b_f_"))?Story::Fields:Id.StartsWith(TEXT("b_t_"))?Story::Tompkins:0;if(!By)for(auto R:Crew_)if(R->Who==Is)By=R;}
 else{const auto Has=[&](ARunner* R){return Alive_(R)&&Story::LineOf(FName(*FString::Printf(TEXT("b_%s_%s"),R->Who==Story::Fields?TEXT("f"):TEXT("t"),Kind)));};auto Who=Cast<ARunner>(By);
  if(!Who){TArray<ARunner*> Can;for(auto R:Crew_)if(Has(R))Can.Add(R);if(Can.Num())Who=Can[FMath::RandHelper(Can.Num())];}if(!Who||!Has(Who))return false;By=Who;Id=FString::Printf(TEXT("b_%s_%s"),Who->Who==Story::Fields?TEXT("f"):TEXT("t"),Kind);}
 const auto Line=Story::LineOf(FName(*Id));if(!Line)return false;When=Time;Hushed=Time+Line->Secs+.8;Say(FName(*Id),By);return true;
}
void ACampaign::Say_Implementation(FName Line,AActor* By){
 const auto L=Story::LineOf(Line);if(!L||Hosting())return;SaidAt=GetWorld()->GetTimeSeconds();SaidFor=L->Secs;SaidLine=Line;SaidBy=By;
 const FString Name=Line.ToString();const auto Wave=LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/Story/Voice/%s.%s"),*Name,*Name),nullptr,LOAD_NoWarn);if(!Wave)return;
 const auto Me=Cast<ARunner>(By);if(!By||(Me&&Me->Ours())){UGameplayStatics::PlaySound2D(this,Wave,1.f);return;}
 static TStrongObjectPtr<USoundAttenuation> Air;if(!Air.IsValid()){Air.Reset(NewObject<USoundAttenuation>());Air->Attenuation.AttenuationShapeExtents=FVector(500);Air->Attenuation.FalloffDistance=5200;}
 UGameplayStatics::SpawnSoundAttached(Wave,By->GetRootComponent(),NAME_None,FVector(0,0,70),EAttachLocation::KeepRelativeOffset,true,1.15f,1,0,Air.Get());
}
// ---- every machine ------------------------------------------------------------------------------------
void ACampaign::Freeze(bool On){
 if(!On&&!Froze)return;Froze=On;if(On){for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->IsActorTickEnabled()){Z->SetActorTickEnabled(false);if(Z->Mesh)Z->Mesh->bPauseAnims=true;Still.Add(*Z);}return;}
 for(auto& Q:Still)if(auto Z=Q.Get()){Z->SetActorTickEnabled(true);if(Z->Mesh)Z->Mesh->bPauseAnims=false;}Still.Reset();
}
// While a town is taken down there is no floor.
void ACampaign::HoldFeet(bool On){if(On==Held&&!On)return;Held=On;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(HasAuthority()||R->IsLocallyControlled()){auto M=R->GetCharacterMovement();if(On){if(M->MovementMode!=MOVE_None)M->DisableMovement();}else if(R->Life>0&&M->MovementMode==MOVE_None)M->SetMovementMode(MOVE_Walking);}}
// The people and things of the scene that comes next are loaded while the players are still busy with what is before it.
static void WarmNext(const ACampaign* T,AField* S,float D){
#ifdef CINEMA_READY
 static float Wait=0;static int32 Turn=-1;static bool Told=false;if(Turn!=T->Turn){Turn=T->Turn;Told=false;Wait=0;}if(Told||T->Scene||Hosting()||(Wait-=D)>0)return;Wait=.5f;
 const auto& All=Story::Beats(T->Chapter);const auto& B=T->Now();const int32 Next=T->Beat==ACampaign::Aboard?0:T->Beat+1;uint8 What=0;
 if(B.Kind==Story::KRide)What=B.Scene;if(!What&&All.IsValidIndex(Next)&&All[Next].Kind==Story::KScene)What=All[Next].Scene;if(!What&&(B.Floor==2||B.Floor==5||B.Floor==14))What=Story::SPart;
 Told=!What||ACinema::Warm(S,What);
#endif
}
// Places in the middle car for the scenes under way: three on a bench, the window across from it, two at the door. In the space of the car: it moves.
static void TrainPlaces(AField* S){
 const auto T=S->Train.Get();if(!T||T->Car.Num()<2)return;using C=FMetroTrain;const auto Put=[&](const TCHAR* N,FVector P,float Yaw){AField::FMark M;M.P=P;M.Yaw=Yaw;M.On=T->Car[1];S->Marks.Add(N,M);};
 // At the middle door on the side that opens at the next stop, looking out. Which side that is shows only when the ride begins, so it is looked at again.
 {const float Out=Night::StopOf(T->To).Side>0?1:-1;const auto Was=S->Marks.Find(TEXT("train_exit"));if(!Was||Was->P.Y*Out<0){Put(TEXT("train_exit"),FVector(0,Out*70,0),Out*90);Put(TEXT("train_exit_2"),FVector(-64,Out*16,0),Out*65);}}
 if(S->Marks.Contains(TEXT("train_ride")))return;
 for(int32 Side:{-1,1})for(int32 g:{1,2})if(C::Seated(C::CCommuter,Side,g)){
  const float X=g==1?-250.f:250.f;const TPair<const TCHAR*,float> All[]={{TEXT("train_ride"),0.f},{TEXT("train_ride_a"),-52.f},{TEXT("train_ride_b"),52.f}};
  for(const auto& Q:All)Put(Q.Key,FVector(X+Side*Q.Value,Side*76,0),Side>0?-90.f:90.f);
  Put(TEXT("train_window"),FVector(X+Side*90,-Side*146,150),Side>0?90.f:-90.f);return;} // the pane right of straight ahead, facing the bench: straight ahead is a pier
}
void ACampaign::Show(float D){
 const auto S=FieldOf(this);const auto PC=GetWorld()->GetFirstPlayerController();const auto Me=PC?Cast<ARunner>(PC->GetPawn()):nullptr;
#ifdef CINEMA_READY
 if(!OnEvent.IsValid())OnEvent=ACinema::OnEvent().AddUObject(this,&ACampaign::OnNews);
#endif
 Freeze(Paused());HoldFeet(Veil==2&&Now().Kind!=Story::KRide);
 if(HasAuthority()&&Part==9&&Veil==2&&Beat==Aboard&&S->Constructed==S->District&&!S->Swapping){bool All=true;for(auto R:StoryCrew(S,false))All&=R->Ours()||R->Built==S->District;if(All||VeilFor>90){Beat=0;Arrive();Enter(0);}}
 if(S->Constructed==S->District){TrainPlaces(S);WarmNext(this,S,D);}
 if(S->Constructed==S->District){ // doors, for whoever joins late as well
  if(SeenTurn!=Turn){SeenTurn=Turn;if(!HasAuthority()&&StoryTest())UE_LOG(LogTemp,Display,TEXT("STORY GUEST sees chapter %d beat %d on map %d as %s, %d gates"),Chapter+1,Beat,S->District,Me?Story::NameOf(Me->Who):TEXT("nobody"),S->Gates.Num());Since=GetWorld()->GetTimeSeconds();SaveIn=1;const auto& All=Story::Beats(Chapter);for(int32 i=0;Beat!=Aboard&&i<=Beat&&i<All.Num();i++)if(*All[i].Opens&&!S->Opened.Contains(All[i].Opens))S->OpenGate(All[i].Opens);
   if(Beat!=Aboard&&Now().Kind==Story::KEnd){auto& Book=Story::Saved();if(HasAuthority()||Wrote)Book.Any=false;Book.Wins++;Book.Reached=Story::Chapters-1;Story::Save();SaveIn=-1;}}
  Bench=!Crate.IsZero()?FVector(Crate):S->Marks.Contains(TEXT("crate"))?S->Marks[TEXT("crate")].P+FVector(0,0,100):FVector(-200,400,100);
 }
 // Whatever happens after the last scene: when neither the credits nor the title came within five seconds, the title opens.
 if(!Hosting()&&!StoryTest()&&Beat!=Aboard&&Now().Kind==Story::KEnd&&(Over+=D)>(HasAuthority()&&Players>1?9.f:6.2f)){Over=-60;UE_LOG(LogTemp,Error,TEXT("STORY the credits did not open, back to the title"));UGameplayStatics::OpenLevel(this,FName(TEXT("/Game/Night/DriveIn")));return;}
 if(!Me||Hosting())return;auto& Book=Story::Saved();static float Count=0;if((Count+=D)>=1){Book.Played+=int32(Count);Count-=int32(Count);}
 // The player's own file, on the player's own machine: a second after a beat has begun, when everything has arrived.
 if(SaveIn>0&&!Veil&&(SaveIn-=D)<=0&&Beat!=Aboard){SaveIn=-1;Book.Reached=FMath::Max<int32>(Book.Reached,Chapter);
  // A guest who is further on alone keeps that place: then only the chapters reached are noted.
  // -SoakOwn=4:6, only for the test player: as if this guest had come that far alone before.
  if(static bool Once=true;Once&&!HasAuthority()&&FParse::Param(FCommandLine::Get(),TEXT("LitSoak"))){Once=false;FString V,A,B;if(FParse::Value(FCommandLine::Get(),TEXT("SoakOwn="),V)&&V.Split(TEXT(":"),&A,&B)){Book=Story::FSave();Book.Any=true;Book.Chapter=Book.Reached=FMath::Clamp(FCString::Atoi(*A)-1,0,Story::Chapters-1);Book.Beat=FCString::Atoi(*B);Book.Pieces=2;Book.Wins=3;Book.Kit.Cash=4321;Story::Save();}}
  static uint32 Copied=0;if(!HasAuthority()&&Copied!=GetUniqueID()){Copied=GetUniqueID();Story::CopySave();}
  if(!HasAuthority()&&!Wrote&&Book.Any&&Book.Chapter*1000+Book.Beat>Chapter*1000+Beat){Book.Pieces|=Pieces;UE_LOG(LogTemp,Display,TEXT("STORY GUEST keeps an own place: chapter %d beat %d, the host is at chapter %d beat %d"),Book.Chapter+1,Book.Beat,Chapter+1,Beat);Story::Save();return;}
  if(!HasAuthority()&&!Wrote)UE_LOG(LogTemp,Display,TEXT("STORY GUEST takes the host's place: chapter %d beat %d, own was %d beat %d"),Chapter+1,Beat,Book.Any?Book.Chapter+1:0,Book.Beat);
  Wrote=true;Book.Chapter=Chapter;Book.Beat=Beat;Book.Left=Now().Kind==Story::KStand&&Left>0?FMath::CeilToInt(Left):0;Book.Pieces=!HasAuthority()&&Book.Any?Book.Pieces|Pieces:Pieces;Book.Any=true;Book.Who=Me->Who?Me->Who:Story::Fields;Book.Difficulty=S->Difficulty;Book.Reached=FMath::Max<int32>(Book.Reached,Chapter);Book.Kit=KitOf(Me);Story::Save();}
 // The host goes last: a guest who loses the host first would get an error message where the credits belong.
 if(Beat!=Aboard&&Now().Kind==Story::KEnd&&!Told&&GetWorld()->GetTimeSeconds()-Since>(HasAuthority()&&Players>1?4.:1.2)){Told=true;UE_LOG(LogTemp,Display,TEXT("STORY the end, on to the credits, pieces %d"),Pieces);if(StoryTest())return;
#ifdef LIT_STORY
  Lit::Credits(Me);
#else
  Me->LeaveMatch();
#endif
  return;}
#ifdef SCORE_READY
 FilmScore::Step(S,Me,D);
#endif
}
// ---- -StoryTest: the campaign plays itself -------------------------------------------------------------------
// Scenes are skipped, waves are short and fall over by themselves, everyone is carried to where they have to go. What is tested is the story:
// every beat begins, can be finished and leads to the next, the places exist and can be walked to, falling goes back to the same beat.
// What the player must be able to see and hear, written down by every machine for itself in -StoryTest: the train of each ride, and the thing or the
// people a beat is about. A machine without a graphics card builds none of it, so there it only says that it did not look (story.sh look has one).
struct FStorySeen {
 static bool Drawn(const USceneComponent* C){
  const auto P=Cast<UPrimitiveComponent>(C);if(!P||!P->IsRegistered()||!P->IsVisible()||!P->GetOwner()||P->GetOwner()->IsHidden()||P->GetComponentScale().IsNearlyZero())return false;
  if(const auto I=Cast<UInstancedStaticMeshComponent>(P))if(!I->GetInstanceCount())return false;
  if(const auto M=Cast<UStaticMeshComponent>(P))return M->GetStaticMesh()!=nullptr;
  if(const auto M=Cast<USkinnedMeshComponent>(P))return M->GetSkinnedAsset()!=nullptr;return false;}
 // Pieces of someone that are drawn, the biggest one's radius with them.
 static int32 Body(const AActor* A,float& Big){int32 N=0;Big=0;if(!A||A->IsHidden())return 0;TInlineComponentArray<UMeshComponent*> All(A);for(auto C:All)if(Drawn(C)){N++;Big=FMath::Max(Big,float(C->Bounds.SphereRadius));}return N;}
 // Parts with this tag that are drawn, or hang from something with it, near a place.
 static int32 Tagged(UWorld* W,FName Tag,const FVector& At,double Reach){
  int32 N=0;for(TObjectIterator<UMeshComponent> I;I;++I){const auto C=*I;if(C->GetWorld()!=W||FVector::DistSquared(C->Bounds.Origin,At)>Reach*Reach)continue;
   bool Is=false;for(const USceneComponent* Q=C;Q&&!Is;Q=Q->GetAttachParent())Is=Q->ComponentHasTag(Tag);if(Is&&Drawn(C))N++;}return N;}
 static void Step(ACampaign* T,AField* S){
  static bool Asked=false,Over=false;static int32 Good=0,Bad=0,Turn=-1,Chapter=0,Beat=0;static uint8 Had=0,PieceSeen=0;static double Next=0;static TMap<FString,int32> Want; // what this beat has to show, and the most that was seen of it
  static int32 Stage=0,Parts=0,Fewest=0,Lamps=0,Shown=0,Empty=0,Hidden=0;static bool Loud=false,Within=false,Built=false,Deaf=false;static double Since=0;
  if(Over)return;const auto W=T->GetWorld();const auto PC=W->GetFirstPlayerController();
  if(!FApp::CanEverRender()){if(!Asked){Asked=true;UE_LOG(LogTemp,Display,TEXT("STORY SEEN not looked at: no graphics card in this run"));}return;}
  if(!PC||!PC->PlayerCameraManager)return;const FVector Eye=PC->PlayerCameraManager->GetCameraLocation();const auto& B=T->Now();const bool Aboard=T->Beat==ACampaign::Aboard;
  const auto Say=[&](bool Ok,const FString& What){Ok?Good++:Bad++;if(Ok){UE_LOG(LogTemp,Display,TEXT("STORY PASS seen in chapter %d beat %d: %s"),Chapter+1,Beat,*What);}else{UE_LOG(LogTemp,Error,TEXT("STORY FAIL not seen in chapter %d beat %d: %s"),Chapter+1,Beat,*What);}};
  if(!Asked){Asked=true;Had=T->Pieces;}
  if(Turn!=T->Turn){
   for(const auto& Q:Want)Say(Q.Value>0,FString::Printf(TEXT("%s, %d"),*Q.Key,Q.Value));
   Want.Reset();Turn=T->Turn;Chapter=T->Chapter;Beat=T->Beat;
   if(!Aboard){
    if(B.Kind==Story::KUse&&(B.Mark==TEXT("key")||B.Mark==TEXT("phone")))Want.Add(B.Mark,0);
    if(B.Kind==Story::KUse&&T->Chapter==Story::ChSkybreak){Want.Add(TEXT("Segal"),0);Want.Add(TEXT("the helicopter"),0);}
    if(B.Kind==Story::KBoss)Want.Add(TEXT("the boss"),0);
    if(T->Families&&(B.Kind==Story::KEscort||B.Kind==Story::KStand))Want.Add(TEXT("the families"),0);}
   if(B.Kind==Story::KEnd&&!Aboard){Over=true;UE_LOG(LogTemp,Display,TEXT("STORY SEEN %d there, %d missing"),Good,Bad);return;}}
  if(W->GetRealTimeSeconds()<Next)return;Next=W->GetRealTimeSeconds()+.2;
  // The three pieces: seen while they lay there, asked for once they are taken.
  static const TPair<uint8,const TCHAR*> Zap[]={{Story::PieceCoil,TEXT("piece_coil")},{Story::PieceCell,TEXT("piece_cell")},{Story::PieceLens,TEXT("piece_lens")}};
  if(T->Chapter==Story::ChHotel)for(const auto& Q:Zap){FVector P;float Yaw;
   if(T->Pieces&Q.Key){if(!(Had&Q.Key)){Had|=Q.Key;Say((PieceSeen&Q.Key)!=0,Q.Value);}}
   else if(!(PieceSeen&Q.Key)&&S->MarkAt(Q.Value,P,Yaw)&&FVector::Dist(P,Eye)<4000&&Tagged(W,Q.Value,P,400)>0)PieceSeen|=Q.Key;}
  for(auto& Q:Want){if(Q.Value>0)continue;float Big=0;FVector P;float Yaw;
   if(Q.Key==TEXT("key")||Q.Key==TEXT("phone"))Q.Value=Tagged(W,FName(*Q.Key),FVector(T->Spot),300);
   else if(Q.Key==TEXT("the helicopter")){if(S->MarkAt(TEXT("heli_pad"),P,Yaw)){const int32 N=Tagged(W,TEXT("heli"),P,900);Q.Value=N>2?N:0;}}
   else if(Q.Key==TEXT("the boss")){for(TActorIterator<AHollow> Z(W);Z;++Z)if(Z->Heavy()&&Z->Health>0&&FVector::Dist(Z->GetActorLocation(),Eye)<9000)if(const int32 N=Body(*Z,Big);Big>60)Q.Value=N;}
   else {const bool Kin=Q.Key==TEXT("the families");int32 N=0;for(TActorIterator<AFolk> F(W);F;++F)if((Kin?F->Kin():F->Who==Story::Segal)&&(!Kin||FVector::Dist(F->GetActorLocation(),Eye)<4000)&&Body(*F,Big)&&Big>30)N++;Q.Value=N>=(Kin?4:1)?N:0;}}
  // The train: from the platform until the doors close, then inside, in the tunnel.
  const auto Tr=S->Train.Get();if(!Tr||!Tr->Look)return;const auto Part=Tr->Part();const int32 Now_=Part==Night::ERun::Tunnel?2:Part==Night::ERun::Coming||Part==Night::ERun::Open?1:0;
  if(Stage&&Now_!=Stage){const double For=W->GetRealTimeSeconds()-Since;
   if(For>1.5||Stage==2){const TCHAR* Where=Stage==2?TEXT("inside, in the tunnel"):TEXT("from the platform");
    Say(Built&&Fewest>=5&&!Empty&&!Hidden&&Shown>0,FString::Printf(TEXT("train %s: %d parts drawn, %d in the emptiest car, %d without a mesh, %d hidden, %d on the picture, over %.0f s"),Where,Parts,Fewest,Empty,Hidden,Shown,For));
    Say(Lamps>=9,FString::Printf(TEXT("train %s: %d of 9 lamps lit"),Where,Lamps));
    if(Deaf){UE_LOG(LogTemp,Warning,TEXT("STORY SEEN train %s: its sound was not looked at, there is no sound device"),Where);}else Say(Loud,FString::Printf(TEXT("train %s: its sound plays"),Where));
    if(Stage==2)Say(Within,TEXT("the player is inside the train"));}
   Stage=0;}
  if(!Now_||(Now_==1&&FVector::Dist(Tr->Car[1]->GetComponentLocation(),Eye)>6000))return; // still far down the tunnel
  if(!Stage){Stage=Now_;Since=W->GetRealTimeSeconds();Parts=Fewest=Lamps=Shown=0;Empty=Hidden=0;Loud=Within=Built=false;Deaf=!W->GetAudioDeviceRaw();}
  static int32 Said=0;const double For_=W->GetRealTimeSeconds()-Since;const auto& L=*Tr->Look;Built|=L.Dressed;int32 N=0,Least=9999,Seen=0,Bare=0,Off=0;TInlineComponentArray<UMeshComponent*> All(Tr);
  for(const auto& Car:Tr->Car){int32 In=0;for(auto C:All)if(C->IsAttachedTo(Car)){
    if(Drawn(C)){In+=FVector::Dist(C->Bounds.Origin,Eye)<6000;Seen+=C->WasRecentlyRendered(1);}
    else {bool Glow=false;for(const auto& G:L.Glows)Glow|=G.Get()==C;const auto M=Cast<UStaticMeshComponent>(C);if(M&&!M->GetStaticMesh())Bare++;else if(!Glow){Off++;const auto I=Cast<UInstancedStaticMeshComponent>(C);if(Said<9&&Stage&&For_>3){Said++;UE_LOG(LogTemp,Display,TEXT("STORY SEEN not drawn in the train: %s, mesh %s, %d copies, visible %d, size %s"),*C->GetName(),M?*GetNameSafe(M->GetStaticMesh()):TEXT("-"),I?I->GetInstanceCount():-1,C->IsVisible(),*C->GetComponentScale().ToCompactString());}}}}N+=In;Least=FMath::Min(Least,In);}
  if(N>=Parts){Parts=N;Fewest=Least;Empty=Bare;Hidden=Off;}Shown=FMath::Max(Shown,Seen);
  int32 Lit_=0;for(const auto& Q:L.Lamps)if(const auto C=Q.Get())Lit_+=C->IsVisible()&&C->Intensity>1;Lamps=FMath::Max(Lamps,Lit_);
  for(const auto& Q:{L.Idle,L.In,L.Out,L.Motor})if(const auto C=Q.Get())Loud|=C->IsPlaying()&&C->VolumeMultiplier>.01f;
  Within|=Now_==2&&Tr->Inside(Eye,40);
 }
};
static void StorySeenStep(ACampaign* T,AField* S){FStorySeen::Step(T,S);}
struct FTaleTest {
 static void Step(ACampaign* T,AField* S,float D){
  static int32 Turn=-1,Good=0,Bad=0,Was=0,WasBeat=0,Fallen=0;static float At=0,Kill=0;static bool Walked=false,Over=false,Forced=false;static double Began=FPlatformTime::Seconds();static int32 Purse=0,Want=-1;if(Over)return;
  const auto Crew_=StoryCrew(S);for(auto R:Crew_){R->Life=100;R->Immunity=9;}
  if(Turn!=T->Turn){
   if(Turn>=0&&!Forced&&Want<0){Good++;UE_LOG(LogTemp,Display,TEXT("STORY PASS chapter %d beat %d after %.1f s"),Was+1,WasBeat,At);}
   Turn=T->Turn;Was=T->Chapter;WasBeat=T->Beat;At=0;Walked=Forced=false;
   for(auto R:Crew_){const FVector P=FeetOf(R);FHitResult H;if(T->Beat!=ACampaign::Aboard&&!S->GetWorld()->LineTraceSingleByObjectType(H,P+FVector(0,0,60),P-FVector(0,0,260),FCollisionObjectQueryParams(ECC_WorldStatic))){Bad++;UE_LOG(LogTemp,Error,TEXT("STORY FAIL chapter %d beat %d: %s stands on nothing at %s"),Was+1,WasBeat,*R->DisplayName,*P.ToCompactString());}}
   if(Want>=0){const int32 Has=Crew_.Num()?Crew_[0]->Cash:0,Kept_=T->Kept.Num()&&Crew_.Num()&&T->Kept.Contains(Crew_[0])?T->Kept[Crew_[0]].Kit.Cash:-1;if(T->Beat!=Want||Has!=Kept_+250){Bad++;UE_LOG(LogTemp,Error,TEXT("STORY FAIL after falling: beat %d instead of %d, cash %d, kept %d"),T->Beat,Want,Has,Kept_);}else UE_LOG(LogTemp,Display,TEXT("STORY PASS falling goes back to beat %d"),Want);Want=-1;}
   if(Crew_.Num()<2){Bad++;UE_LOG(LogTemp,Error,TEXT("STORY FAIL the crew is %d"),Crew_.Num());}
  }
  At+=D;const auto& B=T->Now();const auto Me=Crew_.Num()?Crew_[0]:nullptr;if(!Me)return;
  if(!Walked&&At>.3f&&(B.Kind==Story::KReach||B.Kind==Story::KUse)&&!FVector(T->Spot).IsZero()&&S->TownNav.IsValid()){
   Walked=true;TArray<uint16> Cost;const int32 To=S->TownNav->Find(T->Spot,6,140),From=S->TownNav->Find(FeetOf(Me),6);S->TownNav->Search(To,Cost);
   if(To<0||From<0||Cost[From]==FTownNav::Far){Bad++;UE_LOG(LogTemp,Error,TEXT("STORY FAIL chapter %d beat %d: no way from %s to %s"),Was+1,WasBeat,*FeetOf(Me).ToCompactString(),*FVector(T->Spot).ToCompactString());}
   else UE_LOG(LogTemp,Display,TEXT("STORY WAY chapter %d beat %d: %.0f m to %s"),Was+1,WasBeat,Cost[From]*FTownNav::Unit*.01f,*B.Mark);}
  // The three pieces are picked up on their floors, and the gun is built when the last one is there.
  if(T->Chapter==Story::ChHotel&&!T->Paused()&&S->Phase==0&&T->Beat!=ACampaign::Aboard){
   static int32 Tried=0;static bool Asked=false,Sent=false;static const struct{int32 Floor;uint8 Bit;const TCHAR* Mark;} Q[]={{2,Story::PieceCoil,TEXT("piece_coil")},{5,Story::PieceCell,TEXT("piece_cell")},{14,Story::PieceLens,TEXT("piece_lens")}};
   for(const auto& P:Q)if(B.Floor>=P.Floor&&!(Tried&P.Bit)&&!(T->Pieces&P.Bit)&&S->Marks.Contains(P.Mark)&&(B.Floor>P.Floor||(At>(FApp::CanEverRender()?3.f:.6f)&&FMath::Abs(FeetOf(Me).Z-S->Marks[P.Mark].P.Z)<350))){Tried|=P.Bit;const FVector Stood=FeetOf(Me);TArray<FVector> Spots;for(auto R:Crew_)Spots.Add(FeetOf(R));
    if(S->TownNav.IsValid()){TArray<uint16> Cost;const int32 To=S->TownNav->Find(S->Marks[P.Mark].P,6,140),From=S->TownNav->Find(Stood,6);S->TownNav->Search(To,Cost);if(To<0||From<0||Cost[From]==FTownNav::Far){Bad++;UE_LOG(LogTemp,Error,TEXT("STORY FAIL %s cannot be walked to"),P.Mark);}}
    T->Gather(P.Mark);T->Used(Me,211);for(int32 n=0;n<Crew_.Num();n++)StoryPut(Crew_[n],Spots[n],Crew_[n]->GetActorRotation().Yaw);if(T->Pieces&P.Bit){Good++;UE_LOG(LogTemp,Display,TEXT("STORY PASS %s is picked up"),P.Mark);}else{Bad++;UE_LOG(LogTemp,Error,TEXT("STORY FAIL %s cannot be picked up"),P.Mark);}return;}
   if(T->Pieces==Story::PieceAll&&!Asked){if(!Sent&&!(Me->Owned&16)&&S->Marks.Contains(TEXT("workbench"))){Sent=true;T->Gather(TEXT("workbench"));T->Used(Me,211);return;}Asked=true;if(Me->Owned&16&&Me->Tool==4){Good++;UE_LOG(LogTemp,Display,TEXT("STORY PASS the Zappp is in hand"));}else{Bad++;UE_LOG(LogTemp,Error,TEXT("STORY FAIL three pieces and no Zappp"));}}
  }
  // Once in every chapter the crew falls, and has to be back at the same beat with the same money.
  if(!(Fallen&(1<<Was))&&B.Kind==Story::KWave&&At>.6f&&!T->Paused()){Fallen|=1<<Was;Purse=Me->Cash;Want=T->Beat;T->Fell(TEXT("a test"));return;}
  if((Kill-=D)<0&&!T->Paused()){Kill=.15f;for(TActorIterator<AHollow> Z(S->GetWorld());Z;++Z)if(Z->Health>0&&Z->GetGameTimeSinceCreation()>(Z->Heavy()?2:.6f)){Z->Health=1;Z->Hit(9999,FVector::ForwardVector,1);if(Z->Health>0){Z->Health=0;S->Killed(*Z);Z->Destroy();}break;}}
  if(B.Kind==Story::KEnd&&At>2){Over=true;UE_LOG(LogTemp,Display,TEXT("STORY DONE %d passed, %d failed, %.0f s"),Good,Bad,FPlatformTime::Seconds()-Began);if(auto PC=Cast<APlayerController>(Me->GetController()))PC->ConsoleCommand(TEXT("quit"));return;}
  const float Most=T->Beat==ACampaign::Aboard||B.Kind==Story::KRide||B.Kind==Story::KFade?200:70;
  if(At>Most){Bad++;Forced=true;UE_LOG(LogTemp,Error,TEXT("STORY FAIL chapter %d beat %d kind %d does not end: phase %d, left %d, need %d, seed %d, scene %d, veil %d"),Was+1,WasBeat,B.Kind,S->Phase,S->HordeRemaining,T->Need,S->Seed,T->Scene,T->Veil);At=0;T->Scene=0;T->Veil=0;T->Clear();T->Advance();}
 }
};
static void StoryTestStep(ACampaign* T,AField* S,float D){FTaleTest::Step(T,S,D);}
// -LitSoak -Campaign: the machine that plays the other modes for hours plays the story too, for real: it walks, shoots and can die
// (with -SoakMortal), so the log says how hard each beat is and how long it takes.
// The walking map for the test player: the field's own, or on a guest's machine, which has none, one made for the test.
static void SoakPress(ARunner* P,Lit::EAct Act,bool Down){if(const auto PC=Cast<APlayerController>(P->GetController()))PC->InputKey(FInputKeyEventArgs::CreateSimulated(Lit::Key(Act),Down?IE_Pressed:IE_Released,Down?1.f:0.f));}
// The test player before a ladder, a window or an edge: pushes forward like anybody, and presses the jump key when that is not enough. Each one is written down. True: it may be lifted after all (40 s without
// success, and then it is a fault of the place).
static bool SoakClimb(ARunner* P,const FVector& To,bool Climb){
 static FVector Goal=FVector::ZeroVector,From=FVector::ZeroVector;static double Since=-1,Jumped=0;static int32 Leaps=0;static bool Down=false;const double Now=P->GetWorld()->GetTimeSeconds();const FVector Me=FeetOf(P);
 if(Down){Down=false;SoakPress(P,Lit::Jumping,false);}
 if(Since>=0&&Me.Z>Goal.Z-25&&FVector::Dist2D(Me,Goal)<190){UE_LOG(LogTemp,Display,TEXT("STORY CLIMB done by hand, %.0f high, %.1f s, %d jumps, from %s to %s"),Goal.Z-From.Z,Now-Since,Leaps,*From.ToCompactString(),*Goal.ToCompactString());Since=-1;}
 if(!Climb){if(Since>=0&&(FVector::Dist2D(Me,From)>500||Now-Since>60))Since=-1;return false;}
 if(Since<0||!Goal.Equals(To,30)){Goal=To;From=Me;Since=Now;Jumped=Now;Leaps=0;}
 const auto Legs=Cast<URunnerMove>(P->GetCharacterMovement());if(Legs&&Legs->Climbing()){Jumped=Now;return false;}
 if(P->GetVelocity().Size2D()<60&&Now-Jumped>.5&&Legs&&Legs->IsMovingOnGround()){Jumped=Now;Leaps++;Down=true;SoakPress(P,Lit::Jumping,true);}
 if(Now-Since<40)return false;UE_LOG(LogTemp,Error,TEXT("STORY CLIMB cannot be done by hand, %.0f high, %d jumps, from %s to %s, stands at %s"),Goal.Z-From.Z,Leaps,*From.ToCompactString(),*Goal.ToCompactString(),*Me.ToCompactString());Since=-1;return true;
}
static FTownNav* SoakNav(AField* S){
 if(S->TownNav.IsValid())return S->TownNav.Get();if(S->HasAuthority()||!S->InStory()||S->Constructed!=S->District)return nullptr;
 static TSharedPtr<FTownNav> Own;static int32 For=-1;if(For!=S->District){For=S->District;Own=MakeShared<FTownNav>();Own->Build(S,S->Hops);}return Own.Get();
}
// -Skill=0, 1, 2: a weak, an average and a good player. They turn and aim differently well, step back sooner or later, and all but the weak one shoot the barrel
// beside a crowd. Without the switch it aims as in the other modes.
static int32 SoakSkill(){static int32 V=-2;if(V==-2){V=-1;FParse::Value(FCommandLine::Get(),TEXT("-Skill="),V);V=FMath::Min(V,2);}return V;}
static void SoakAim(ARunner* P,AField* S,AHollow* Foe,FVector& Facing,float& Quick){
 const int32 K=SoakSkill();if(K<0)return;static const float Turns[]={5,8,13},Heads[]={.15f,.4f,.75f},Off[]={34,17,6};static double Next=0;static FVector Miss=FVector::ZeroVector;static bool Up=false;
 const auto W=S->GetWorld();const double Time=W->GetTimeSeconds();const FVector Eye=P->Eye->GetComponentLocation();
 if(Time>=Next||Next>Time+2){Next=Time+.35;Miss=FMath::VRand()*FMath::FRand()*Off[K]*(1+FVector::Dist(Eye,Foe->GetActorLocation())/2500);Up=FMath::FRand()<Heads[K];}
 Quick=Turns[K];Facing=(Up?Foe->SkullPoint():Foe->Chest())+Miss;if(!K)return;
 TArray<FVector> Drums;float Reach=0;LiveBarrels(W,Drums,Reach);
 for(const FVector& M:Drums){const double G=FVector::Dist(M,Eye);if(G<Reach+150||G>2200)continue;int32 Crowd=0;for(TActorIterator<AHollow> Z(W);Z;++Z)Crowd+=Z->Health>0&&FVector::Dist(Z->GetActorLocation(),M)<Reach*.8;
  FHitResult H;FCollisionQueryParams Q;Q.AddIgnoredActor(P);if(Crowd>=(K>1?3:4)&&(!W->LineTraceSingleByChannel(H,Eye,M,ECC_Visibility,Q)||FVector::Dist(H.ImpactPoint,M)<70)){Facing=M;break;}}
}
// The test player hears the call too: after a moment (weak 5 s, average 3, good 1.5) it goes to the families and shoots whoever is at them, unless someone is at itself.
static bool SoakGuards(ARunner* P,AField* S,FVector& Where){
#ifdef FOLK_READY
 static double From=0,Last=-99;static bool Goes=false;const auto T=S->Tale.Get();const double Time=S->GetWorld()->GetTimeSeconds();if(P->Bot||!T||!T->Families||P->Life<=0)return false;
 if(Time<Last-5){Last=-99;Goes=false;}if(AFolk::Danger(S->GetWorld())>0){if(Time-Last>3)From=Time;Last=Time;}else if(Time-Last>1.5){Goes=false;return false;}
 static const double After[]={5,3,1.5};if(Time-From<After[SoakSkill()<0?1:SoakSkill()])return false;FVector Sum=FVector::ZeroVector;int32 N=0;for(TActorIterator<AFolk> F(S->GetWorld());F;++F)if(F->Kin()){Sum+=F->GetActorLocation();N++;}if(!N)return false;Where=Sum/N-FVector(0,0,90);
 // somebody who still does not see him after four seconds goes up to him; with -SoakDull not even then
 static const bool Dull=FParse::Param(FCommandLine::Get(),TEXT("SoakDull"));if(!Dull&&Time-From>After[SoakSkill()<0?1:SoakSkill()]+4){double Best=1500;for(TActorIterator<AHollow> Z(S->GetWorld());Z;++Z)if(Z->Health>0&&Cast<AFolk>(Z->Hunts())){const double G=FVector::Dist(Z->GetActorLocation(),Where);if(G<Best){Best=G;Where=Z->GetActorLocation()-FVector(0,0,90);}}}
 if(!Goes){Goes=true;UE_LOG(LogTemp,Display,TEXT("STORY SOAK goes to the families, %.0f away, meter %.2f"),FVector::Dist(Where,FeetOf(P)),T->Kin);}return true;
#else
 return false;
#endif
}
// -SoakTale: the whole story through the menu. It opens the campaign page, presses Enter on BEGIN or CONTINUE, and with -SoakQuit=2:5,5:20 it leaves by the pause page
// some ten seconds into that chapter and beat, lands on the title and goes on from there. What it returns goes the way of the other scripted steps.
static FString SoakKeys(ARunner* P,AField* S,const FString& Given){
 static const bool On=FParse::Param(FCommandLine::Get(),TEXT("SoakTale"));if(!On||!Given.IsEmpty())return Given;
 static TArray<FIntPoint> Quits;static bool Read=false;static double Next=0;static int32 Step=0,Last=-2;const double Now=FPlatformTime::Seconds();
 if(!Read){Read=true;FString L;FParse::Value(FCommandLine::Get(),TEXT("SoakQuit="),L,false);TArray<FString> A;L.ParseIntoArray(A,TEXT(","));for(const auto& Q:A){FString C,B;if(Q.Split(TEXT(":"),&C,&B))Quits.Add(FIntPoint(FCString::Atoi(*C),FCString::Atoi(*B)));}}
 static FString Order;static bool Asked=false,Again=false;static TSet<int32> Did;static int32 Back=0;if(!Asked){Asked=true;FParse::Value(FCommandLine::Get(),TEXT("SoakPieces="),Order);Again=FParse::Param(FCommandLine::Get(),TEXT("SoakRestart"));}
 const int32 Where=S->District<0?-1:0;if(Where!=Last){Last=Where;Step=0;Next=Now+6;}
 // the rest waits until the pieces are taken: this clock is the real one, and a server plays much faster than that
 if(const auto A=S->Tale.Get();A&&Where==0&&!Order.IsEmpty()&&A->Chapter==Story::ChHotel&&A->Now().Kind==Story::KRest&&!A->Paused())A->Left=FMath::Max(A->Left,12.f);
 if(Now<Next)return FString();
 if(Where<0){if(P->Menu==16)return FString();const int32 Do=Step++;Next=Now+(Do<2?2.5:30);if(Step>=3)Step=0;if(Do==1)UE_LOG(LogTemp,Display,TEXT("STORY SOAK on the campaign page, file %s: %s, chapter %d beat %d, %d s left in the stand, played %d s"),Story::Reread()?TEXT("read"):TEXT("none"),Story::Saved().Any?TEXT("CONTINUE"):TEXT("BEGIN"),Story::Saved().Chapter+1,Story::Saved().Beat,Story::Saved().Left,Story::Saved().Played);
  // Without a picture there is no menu page: then the same is done that its button does. With a picture the real page is used.
  if(!FApp::CanEverRender()){if(Do<2)return FString();auto& G=Story::Start();G=Story::FStart();G.On=true;G.Continue=Story::Saved().Any;G.Chapter=G.Continue?Story::Saved().Chapter:0;G.Who=G.Continue?uint8(Story::Saved().Who):uint8(Story::Fields);S->Transit=S->Marathon=false;if(G.Continue){S->Difficulty=Story::Saved().Difficulty;}P->Menu=0;S->BeginNight(Story::MapOf(G.Chapter));return FString();}
  return Do==0?TEXT("menu 15"):Do==1?TEXT("nothing"):TEXT("key Enter");}
 const auto T=S->Tale.Get();if(!T)return FString();
 // -SoakPieces=312: at the first rest of the hotel it takes the three pieces in that order, each where it lies. -SoakRestart: RESTART FROM CHECKPOINT once in every beat, and while the train is under way.
 if(!Order.IsEmpty()&&T->Chapter==Story::ChHotel&&T->Now().Kind==Story::KRest&&!T->Paused()&&S->Phase!=1&&P->Life>0){static const TCHAR* const Mark[]={TEXT("piece_coil"),TEXT("piece_cell"),TEXT("piece_lens")};
  const int32 N=Order[0]-TEXT('1');T->Left=FMath::Max(T->Left,12.f);if(N<0||N>2||(T->Pieces&(1<<N))){Order.RightChopInline(1);}else{FVector At;float Yaw;if(S->MarkAt(Mark[N],At,Yaw)){StoryPut(P,At,Yaw);T->Used(P,211);UE_LOG(LogTemp,Display,TEXT("STORY SOAK takes %s, pieces now %d"),Mark[N],T->Pieces);}Order.RightChopInline(1);}
  if(Order.IsEmpty())Back=1;Next=Now+1;return FString();}
 if(Back&&!T->Paused()){Back=0;StoryCue(P,S,TEXT("goto"),T->Now().Mark.IsEmpty()?FString(TEXT("lobby")):T->Now().Mark);} // and back to where the crew was
 if(Again&&!T->Scene&&T->Veil!=1){const auto Tr=S->Train.Get();const int32 Key=T->Beat==ACampaign::Aboard?90000+T->Chapter:T->Chapter*1000+T->Beat+(Tr&&Tr->Part()==ERun::Tunnel?50000:0);if(!Did.Contains(Key)&&(T->BeatFor>3||T->Beat==ACampaign::Aboard)){Did.Add(Key);UE_LOG(LogTemp,Display,TEXT("STORY SOAK asks for the checkpoint in chapter %d beat %d, veil %d, train part %d"),T->Chapter+1,T->Beat,T->Veil,Tr?int32(Tr->Part()):-1);P->Menu=2;return TEXT("click 95");}}
 if(Step==1){Step=2;Next=Now+5;return TEXT("click 20");}if(Quits.Num()&&!T->Paused()&&T->Chapter+1==Quits[0].X&&T->Beat>=Quits[0].Y&&T->BeatFor>10){UE_LOG(LogTemp,Display,TEXT("STORY SOAK leaves for the menu in chapter %d beat %d, cash %d, shells %d, rifle %d"),T->Chapter+1,T->Beat,P->Cash,P->Shells,P->Carbine);Quits.RemoveAt(0);Step=1;Next=Now+1;return TEXT("menu 2");}
 return FString();
}
static void SoakFoe(ARunner* P,AField* S,AHollow*& Foe){
#ifdef FOLK_READY
 FVector At;if(!SoakGuards(P,S,At)||(Foe&&FVector::Dist(Foe->GetActorLocation(),P->GetActorLocation())<260))return;double Best=700;for(TActorIterator<AHollow> Z(S->GetWorld());Z;++Z)if(Z->Health>0&&Cast<AFolk>(Z->Hunts())){const double G=FVector::Dist(Z->GetActorLocation(),At);FHitResult H;if(G<Best&&!S->GetWorld()->LineTraceSingleByObjectType(H,P->GetActorLocation()+FVector(0,0,60),Z->GetActorLocation()+FVector(0,0,30),FCollisionObjectQueryParams(ECC_WorldStatic))){Best=G;Foe=*Z;}}
#endif
}
// -SoakLadders: every ladder of the map, and every edge, window and step that is jumped, one after the other. It is put before each, and has to get up by pushing forward (and with the jump key) like anybody.
static bool SoakLadders(ARunner* P,AField* S,FVector& Want){
 static const bool On=FParse::Param(FCommandLine::Get(),TEXT("SoakLadders"));if(!On||!P->HasAuthority())return false;struct FTry {FVector From,To;double Top;bool Rungs;};
 static TArray<FTry> All;static int32 At=-2,Good=0,Bad=0,Go=0,Ways=0,Well=0,Ill=0;static bool Grip=false;static FVector Roof=FVector::ZeroVector;static double Since=0,Leapt=0;static bool Down=false;const double Now=S->GetWorld()->GetTimeSeconds();P->Life=100;P->Immunity=5;Want=FeetOf(P);
 if(At==-2){if(Now<6||S->Tale->Paused())return true;At=-1;S->Tale->SetActorTickEnabled(false);S->Phase=0;S->Clock=9999;for(const auto& L:S->Ladders)All.Add({L.Foot-L.Into*64,L.Foot+L.Into*70+FVector(0,0,L.Top-L.Foot.Z),L.Top,true});
  for(const auto& H:S->Hops){bool Ladder=false;for(const auto& L:S->Ladders)Ladder|=FVector::Dist2D(L.Foot,H.A)<75;if(!Ladder&&FMath::Abs(H.B.Z-H.A.Z)>30&&FMath::Abs(H.B.Z-H.A.Z)<170){const bool Up=H.B.Z>H.A.Z;All.Add({Up?H.A:H.B,Up?H.B:H.A,FMath::Max(H.A.Z,H.B.Z),false});}}UE_LOG(LogTemp,Display,TEXT("STORY LADDERS map %d: %d ladders, %d in all with the edges"),S->District,S->Ladders.Num(),All.Num());}
 if(Down){Down=false;SoakPress(P,Lit::Jumping,false);}for(TActorIterator<AHollow> Z(S->GetWorld());Z;++Z)if(Z->Health>0&&FVector::Dist(Z->GetActorLocation(),P->GetActorLocation())<700)Z->Destroy();
 const FVector Me=FeetOf(P);bool Next=At<0;if(At>=0&&At<All.Num()){const auto& Q=All[At];const FVector Way=((Q.To-Q.From)*FVector(1,1,0)).GetSafeNormal();const bool Top=P->GetCharacterMovement()->IsMovingOnGround()&&(Me.Z>Q.Top-20||(Me.Z>Q.Top-75&&((Me-Q.To)|Way)>-10)); /* a roof lies up to 75 below its own parapet */const double Most=8+(Q.Top-Q.From.Z)/100;
  // Down again, three ways at most: back over the edge and on, as with the key held; over it and push at the rungs at once; slowly over it. Whoever reaches the bottom without the rungs has fallen.
  if(Ways){const auto Rungs_=Cast<URunnerMove>(P->GetCharacterMovement());const bool On_=Rungs_&&Rungs_->Climbing(),Floor_=P->GetCharacterMovement()->IsMovingOnGround(),Low_=Me.Z<Q.From.Z+60&&Floor_;Grip|=On_;
   if((Low_&&Grip)||Ways>3){(Ways>3?Ill:Well)++;if(Ways>3){UE_LOG(LogTemp,Error,TEXT("STORY LADDER %d BAD DOWN: %.0f high, from %s"),At,Q.Top-Q.From.Z,*Roof.ToCompactString());}else{UE_LOG(LogTemp,Display,TEXT("STORY LADDER %d down well, way %d, %.1f s"),At,Ways,Now-Since);}Ways=0;Next=true;}
   else if(Low_||Now-Since>Most+3){UE_LOG(LogTemp,Display,TEXT("STORY LADDER %d way %d down: %s, at %s, on the rungs %d"),At,Ways,Low_?TEXT("fell past the rungs"):TEXT("does not get down"),*Me.ToCompactString(),On_);Ways++;Grip=false;Since=Now;StoryPut(P,Roof,float(Way.Rotation().Yaw));return true;}
   else if(On_)P->AddMovementInput(-Way,1);
   else if(!Floor_){if(Ways<3)P->AddMovementInput(Ways==2?Way:-Way,1);}
   else{P->AddMovementInput(-Way,Ways==3?.35f:1);if(P->GetVelocity().Size2D()<40&&Now-Since>.5&&Now-Leapt>.8){Leapt=Now;Down=true;SoakPress(P,Lit::Jumping,true);}}
   if(!Next)return true;}
  else if(!Top&&Now-Since>Most&&Go<2){Go++;const auto C=P->GetCapsuleComponent();FHitResult H;FCollisionQueryParams Skip;Skip.AddIgnoredActor(P);const auto Legs=Cast<URunnerMove>(P->GetCharacterMovement());const FVector Mid=P->GetActorLocation();
    auto Hit=[&](const FVector& To_){return S->GetWorld()->SweepSingleByChannel(H,Mid,To_,FQuat::Identity,ECC_Pawn,C->GetCollisionShape(-1),Skip)?FString::Printf(TEXT("%s/%s at %s"),*GetNameSafe(H.GetActor()),*GetNameSafe(H.GetComponent()),*H.ImpactPoint.ToCompactString()):FString(TEXT("nothing"));};const FString Fore=Hit(Mid+Way*40),Over=Hit(Mid+FVector(0,0,60));
    UE_LOG(LogTemp,Display,TEXT("STORY LADDER %d try %d failed: stands at %s, on the rungs %d, before it %s, above it %s"),At,Go,*Me.ToCompactString(),Legs&&Legs->Climbing(),*Fore,*Over);
    StoryPut(P,Q.From+FVector(-Way.Y,Way.X,0)*(Go==1?18:-18)-Way*30,float(Way.Rotation().Yaw));if(auto PC=P->GetController())PC->SetControlRotation(FRotator(0,Way.Rotation().Yaw,0));Since=Now;return true;}
  if(!Next&&(Top||Now-Since>Most)){(Top?Good:Bad)++;if(Top){UE_LOG(LogTemp,Display,TEXT("STORY LADDER %d good: %s %.0f high in %.1f s, at %s"),At,Q.Rungs?TEXT("ladder"):TEXT("edge"),Q.Top-Q.From.Z,Now-Since,*Q.From.ToCompactString());}else{UE_LOG(LogTemp,Error,TEXT("STORY LADDER %d BAD: %s %.0f high, from %s to %s, stands at %s"),At,Q.Rungs?TEXT("ladder"):TEXT("edge"),Q.Top-Q.From.Z,*Q.From.ToCompactString(),*Q.To.ToCompactString(),*Me.ToCompactString());}if(Top&&Q.Rungs){Ways=1;Grip=false;Since=Now;Roof=Me+Way*25;return true;}Next=true;}
  else if(!Next){P->AddMovementInput(Way,1);if(!Q.Rungs&&Now-Leapt>.7&&Now-Since>.35&&P->GetCharacterMovement()->IsMovingOnGround()){Leapt=Now;Down=true;SoakPress(P,Lit::Jumping,true);}}}
 if(Next&&At<All.Num()){Go=0;if(++At<All.Num()){const auto& Q=All[At];StoryPut(P,Q.From,float((Q.To-Q.From).Rotation().Yaw));if(auto PC=P->GetController())PC->SetControlRotation(FRotator(0,(Q.To-Q.From).Rotation().Yaw,0));Since=Now;}else{UE_LOG(LogTemp,Display,TEXT("STORY LADDERS map %d: %d good, %d bad, down %d good, %d bad"),S->District,Good,Bad,Well,Ill);UE_LOG(LogTemp,Display,TEXT("SOAK DONE"));if(auto PC=Cast<APlayerController>(P->GetController()))PC->ConsoleCommand(TEXT("quit"));}}
 return true;
}
static void StorySoak(ARunner* P,AField* S,FVector& Want){
 if(SoakLadders(P,S,Want))return;
 const auto T=S->Tale.Get();static int32 Turn=-1,Falls=0,Life=100,Was=-1;static float Wait=0;static double At=0;const double Time=S->GetWorld()->GetTimeSeconds();
 if(Turn!=T->Turn){const int32 Here=T->Chapter*100+T->Beat;Falls+=Was==Here;Was=Here;if(Turn>=0)UE_LOG(LogTemp,Display,TEXT("STORY SOAK beat took %.0f s, lowest life %d, falls so far %d, cash %d, rounds %d %d"),Time-At,Life,Falls,P->Cash,P->Shells,P->Carbine);Turn=T->Turn;At=Time;Life=100;Wait=0;}
 Life=FMath::Min(Life,P->Life);
 // The last stand, push by push: how near it came to a loss.
 {static int32 Push=-1,Mine=100,His=100,Shots0=0,Hits0=0,Kills0=0;static float Low=1,Whole=1,Up_=0,All_=0;const bool On=T->Now().Kind==Story::KStand&&T->Left>=0;if(On)Whole=FMath::Max(Whole,T->Left);const float Gone=On?1-T->Left/Whole:0;const int32 Now_=On?T->Turn*10+(Gone<.31f?0:Gone<.65f?1:2):-1;
  if(Now_!=Push){if(Push>=0)UE_LOG(LogTemp,Display,TEXT("STORY STAND push %d over: families lowest %.2f, player lowest %d, partner lowest %d, hits %d of %d shots, %d kills, %d losses so far, %.0f of %.0f s on the roof"),Push%10+1,Low,Mine,His,P->Hits-Hits0,P->Shots-Shots0,S->Kills-Kills0,Falls,Up_,All_);Push=Now_;Up_=All_=0;Low=1;Mine=His=100;Hits0=P->Hits;Shots0=P->Shots;Kills0=S->Kills;}
  // and one line for the whole of it: how long the roof was held, the longest time it was not, who fell, what was left.
  static float Held=0,Full=0,Gap_=0,Most=0,Kin_=1;static int32 Mine_=0,His_=0,Try=-1;static TWeakObjectPtr<ACampaign> Tale_;
  if(On&&(Try!=T->Turn||Tale_!=T)){Try=T->Turn;Tale_=T;Held=Full=Gap_=Most=0;Kin_=1;Mine_=His_=0;StoryLies.Reset();StoryDowns.Reset();}
  if(Try>=0&&Try!=T->Turn){UE_LOG(LogTemp,Display,TEXT("STORY STAND RESULT %s, level %d, skill %d: roof held %.0f of %.0f s, longest away %.0f s, families lowest %.2f, downs player %d partner %d, left shells %d rifle %d cells %d, families %.2f"),T->Now().Kind==Story::KStand?TEXT("lost"):TEXT("won"),S->Difficulty,SoakSkill(),Held,Full,Most,Kin_,Mine_,His_,P->Shells,P->Carbine,P->Cells,T->Kin);Try=-1;}
  if(On&&!T->Paused()){const float D=S->GetWorld()->GetDeltaSeconds();All_+=D;Full+=D;if(FeetOf(P).Z>T->Spot.Z-60)Up_+=D;if(T->Halted){Gap_+=D;Most=FMath::Max(Most,Gap_);}else{Held+=D;Gap_=0;}Kin_=FMath::Min(Kin_,T->Kin);
   Mine_=His_=0;for(const auto& N:StoryDowns)(N.Key.Get()==P?Mine_:His_)+=N.Value;
   // -SoakDown=90: the partner is struck down 90 s into the stand.
   static float Strike=-2;if(Strike<-1){Strike=-1;FParse::Value(FCommandLine::Get(),TEXT("SoakDown="),Strike);}if(Strike>0&&T->BeatFor>Strike&&P->HasAuthority())for(auto R:StoryCrew(S))if(R!=P&&R->Life>0){R->Immunity=0;R->Hurt(999,R->GetActorLocation()+FVector(100,0,0));if(R->Life<=0)Strike=-1;}}
  if(On&&!T->Veil){Low=FMath::Min(Low,T->Kin);Mine=FMath::Min(Mine,P->Life);for(auto R:StoryCrew(S))if(R!=P)His=FMath::Min(His,R->Life);}}
 if(T->Paused())return;
 // Says where it stands, and against what, when it has a way to go and has not got a metre further in twenty seconds.
 {static FVector Spot_=FVector::ZeroVector;static double Since_=0;if(FVector::Dist(Spot_,FeetOf(P))>100||FVector(T->Spot).IsZero()||FVector::Dist(FeetOf(P),FVector(T->Spot))<420){Spot_=FeetOf(P);Since_=Time;}else if(Time-Since_>20){Since_=Time;FString By;const FVector Mid=P->GetActorLocation();FCollisionQueryParams Skip;Skip.AddIgnoredActor(P);for(int32 i=0;i<8;i++){FHitResult H;const FVector Way=FRotator(0,i*45.f,0).Vector();if(S->GetWorld()->SweepSingleByChannel(H,Mid,Mid+Way*40,FQuat::Identity,ECC_Pawn,P->GetCapsuleComponent()->GetCollisionShape(-2),Skip))By+=FString::Printf(TEXT(" %d:%s"),i*45,*GetNameSafe(H.GetActor()));}
  const auto Nav=SoakNav(S);FTownNav::FStep Go;const bool Way_=Nav&&Nav->Next(Nav->Route(P->GetController(),FVector(T->Spot),Time),FeetOf(P),Go);UE_LOG(LogTemp,Error,TEXT("STORY SOAK STANDS at %s for 20 s, goal %.0f away, next step %s (way %d, move %d), around it%s"),*FeetOf(P).ToCompactString(),FVector::Dist(FeetOf(P),FVector(T->Spot)),*Go.To.ToCompactString(),int32(Way_),int32(Go.Move),*By);}}
 // -SoakWall: at the start of every way it walks against the nearest wall for twenty seconds, to see whether StepFree takes it away from there. -SoakRound: it walks to and fro instead, for a minute.
 {static const bool Wall=FParse::Param(FCommandLine::Get(),TEXT("SoakWall")),Round=FParse::Param(FCommandLine::Get(),TEXT("SoakRound"));const auto K=T->Now().Kind;if((Wall||Round)&&(K==Story::KReach||K==Story::KUse)&&T->BeatFor>1&&T->BeatFor<(Round?60:20)){Want=FeetOf(P);P->AddMovementInput(Round?FVector(FMath::Sin(Time*6)>0?1:-1,0,0):FVector(0,1,0),1);return;}}
 const auto& B=T->Now();if(!FVector(T->Spot).IsZero())Want=FVector(T->Spot);else if(B.Kind!=Story::KRest)Want=FeetOf(P);else Want=FVector(T->Crate).IsZero()?FeetOf(P):FVector(T->Crate)-FVector(0,0,100); // at a rest to the crate and no further
 // -SoakStray=60:70: a minute into the stand it goes three floors down for seventy seconds, to see what the rules make of that.
 if(B.Kind==Story::KStand){static FVector2f Stray=[]{FString V,A,C;FVector2f O(-1,0);if(FParse::Value(FCommandLine::Get(),TEXT("SoakStray="),V)&&V.Split(TEXT(":"),&A,&C))O=FVector2f(FCString::Atof(*A),FCString::Atof(*C));return O;}();FVector At_;float Yaw_;static FString Where=TEXT("floor_13");static int32 Fall=[]{FParse::Value(FCommandLine::Get(),TEXT("SoakStrayTo="),Where);return int32(FParse::Param(FCommandLine::Get(),TEXT("SoakStrayFall")));}();if(Stray.X>=0&&T->BeatFor>Stray.X&&T->BeatFor<Stray.X+Stray.Y&&(Where==TEXT("floor_15")?(At_=FVector(T->Spot)+FVector(775,100,-420),true):S->MarkAt(Where,At_,Yaw_))){Want=At_;if(Fall&&P->HasAuthority()&&FMath::Abs(FeetOf(P).Z-At_.Z)<60){P->Immunity=0;P->Hurt(999,P->GetActorLocation()+FVector(100,0,0));Fall=P->Life>0;}return;}}
 static const bool Idle=FParse::Param(FCommandLine::Get(),TEXT("SoakIdle"));if(Idle&&B.Kind==Story::KReach){Want=FeetOf(P);return;} // fights along, and makes tea whenever there is a way to go
 // Once in every beat with a goal: what has to be climbed on the shortest way there.
 {static int32 Told_=-1;if(Told_!=T->Turn&&T->BeatFor>1&&(B.Kind==Story::KReach||B.Kind==Story::KUse)&&!FVector(T->Spot).IsZero())if(const auto Nav=SoakNav(S)){Told_=T->Turn;const auto& Cost=Nav->Route(P->GetController(),FVector(T->Spot),Time);FVector At_=FeetOf(P);int32 N=0,i=0;for(;i<3000;i++){FTownNav::FStep Go;if(!Nav->Next(Cost,At_,Go)||Go.To.Equals(At_,1))break;if(Go.Move==FTownNav::Climb){N++;UE_LOG(LogTemp,Display,TEXT("STORY WAY chapter %d beat %d has a climb of %.0f from %s to %s"),T->Chapter+1,T->Beat,Go.To.Z-At_.Z,*At_.ToCompactString(),*Go.To.ToCompactString());}At_=Go.To;}
  UE_LOG(LogTemp,Display,TEXT("STORY WAY chapter %d beat %d to %s: %d climbs, ends %.0f from the goal"),T->Chapter+1,T->Beat,*B.Mark,N,FVector::Dist(At_,FVector(T->Spot)));}}
 // -SoakFeet=1: fetches the three pieces of the Zappp on foot, each when the story comes past it (floors 2, 5 and 14). -SoakFeet=2: walks past them all, and goes back down for them from the last rest
 // under the roof. Everything it uses it then uses with the key itself, and nobody puts it anywhere.
 static const int32 Feet=[]{int32 N=0;FParse::Value(FCommandLine::Get(),TEXT("SoakFeet="),N);return N;}();
 if(Feet&&T->Chapter==Story::ChHotel){static const struct {uint8 Bit;int32 Floor;const TCHAR* Mark;} All[]={{Story::PieceCoil,2,TEXT("piece_coil")},{Story::PieceCell,5,TEXT("piece_cell")},{Story::PieceLens,14,TEXT("piece_lens")}};
  static uint8 Had=0,Goes=0;static double Left=0,Told=0;static FVector From=FVector::ZeroVector,Seen_=FVector::ZeroVector;static float Ran=0;const FVector Me=FeetOf(P);Ran+=float(FMath::Min(200.,FVector::Dist(Me,Seen_)));Seen_=Me;
  if(const uint8 New=T->Pieces&~Had){Had=T->Pieces;for(auto& Q:All)if(New&Q.Bit)UE_LOG(LogTemp,Display,TEXT("STORY FEET has %s, pieces %d, %.0f s and %.0f m after it set out, in beat %d, life %d"),Q.Mark,T->Pieces,Time-Left,Ran*.01f,T->Beat,P->Life);Goes=0;}
  int32 Go=-1;if(S->Phase!=1&&(B.Kind==Story::KReach||B.Kind==Story::KRest))for(int32 i=0;i<3;i++){const auto& Q=All[Feet==2?2-i:i];if(!(T->Pieces&Q.Bit)&&(Feet==2?B.Floor>=14&&T->Beat>=37:B.Floor>=Q.Floor)){Go=Feet==2?2-i:i;break;}}
  FVector At_;float Yaw_;if(Go>=0&&S->MarkAt(All[Go].Mark,At_,Yaw_)){if(Goes!=All[Go].Bit){Goes=All[Go].Bit;Left=Told=Time;From=Me;Ran=0;UE_LOG(LogTemp,Display,TEXT("STORY FEET sets out for %s from %s, %.0f away, in beat %d"),All[Go].Mark,*Me.ToCompactString(),FVector::Dist(Me,At_),T->Beat);}
   Want=At_;if(Time-Told>60){Told=Time;UE_LOG(LogTemp,Display,TEXT("STORY FEET still on the way to %s after %.0f s, at %s"),All[Go].Mark,Time-Left,*Me.ToCompactString());}}}
 static bool Press_=false;if(Press_){Press_=false;SoakPress(P,Lit::Crate,false);}
 if(T->Wants(P)&&(Wait+=S->GetWorld()->GetDeltaSeconds())>.5f){Wait=0;if(Feet){Press_=true;SoakPress(P,Lit::Crate,true);}else P->Use(211,FRotator::ZeroRotator);}
 // The train, on foot like a person: to the platform side of the nearest door, through it once it is open, and out again at the next stop. Nobody puts the test player inside.
 if(const auto Tr=S->Train.Get();Tr||B.Kind==Story::KRide){
  const FVector Me=FeetOf(P);const bool In=Tr&&Tr->Inside(P->GetActorLocation(),5),Open=Tr&&Tr->Part()==ERun::Open,Ride=B.Kind==Story::KRide||T->Beat==ACampaign::Aboard;const auto& Stop=StopOf(S->District);const FTransform Frame(FRotator(0,Stop.Yaw,0),Stop.At);
  static bool Was_=false;if(In!=Was_){Was_=In;UE_LOG(LogTemp,Display,TEXT("STORY SOAK walks %s the train at %s, life %d"),In?TEXT("into"):TEXT("out of"),*Me.ToCompactString(),P->Life);}
  if(Ride!=In){double Near=1e18;FVector Out=Me,Door=Me;for(int32 Car=-1;Car<=1;Car++)for(int32 k=-1;k<=1;k++){const double X=Car*1580+k*500;const FVector O=Frame.TransformPosition(FVector(X,Stop.Side*265,0));const double G=FVector::DistSquared(O,Me);if(G<Near){Near=G;Out=O;Door=Frame.TransformPosition(FVector(X,0,0));}}
   if(Ride){Want=Out;if(Open&&FVector::Dist2D(Me,Out)<330&&FMath::Abs(Me.Z-Out.Z)<160){const FVector L=Frame.InverseTransformPosition(Me),D=Frame.InverseTransformPosition(Out);const FVector Go_=FMath::Abs(L.X-D.X)>25?Out:Door;P->AddMovementInput((Go_-Me).GetSafeNormal2D(),1);Want=Me;return;}}
   else if(Open){const FVector L=Frame.InverseTransformPosition(Me),D=Frame.InverseTransformPosition(Out);P->AddMovementInput((FMath::Abs(L.X-D.X)>25?Frame.TransformVector(FVector(D.X-L.X,0,0)):Out-Me).GetSafeNormal2D(),1);Want=Me;return;}
   else {Want=Me;return;}}
  else if(In){Want=Me;return;}
 }
 // Helps the other one up, as anybody would: goes there, and stays until they stand.
 if(!P->Bot){ARunner* Hurt=nullptr;for(TActorIterator<ARunner> R(S->GetWorld());R;++R)if(*R!=P&&R->Life<=0&&R->Bleed>0)Hurt=*R;static bool Aids=false;static double Asked=0;
  if(Hurt&&P->Life>0){const double Far=FVector::Dist(FeetOf(Hurt),FeetOf(P));Want=Far<200?FeetOf(P):FeetOf(Hurt);if(Far<200){if(!Aids){Aids=true;UE_LOG(LogTemp,Display,TEXT("STORY SOAK helps %s up, %.0f s left"),*Hurt->DisplayName,Hurt->Bleed);}if(!P->Helping&&FMath::Abs(Time-Asked)>.5){Asked=Time;P->Use(60,FRotator::ZeroRotator);}}return;}
  if(Aids){Aids=false;P->Use(61,FRotator::ZeroRotator);}}
 // Gives way like a person: with someone infected closer than about four metres it goes to whichever free spot nearby is furthest from all of them.
 static double Until=0;static FVector Away=FVector::ZeroVector;if(Time<Until-5)Until=0;
 if(const auto Nav=SoakNav(S);Nav&&S->Phase==1&&Time>=Until){
  const FVector Me=FeetOf(P);TArray<FVector> Foes;double Close=1e9,Best=0;for(TActorIterator<AHollow> Z(S->GetWorld());Z;++Z)if(Z->Health>0){const double G=FVector::Dist(Z->GetActorLocation(),P->GetActorLocation());if(G<1600)Foes.Add(Z->GetActorLocation());Close=FMath::Min(Close,G);}
  static const float Give[]={220,280,340};if(Close<Give[FMath::Max(0,SoakSkill()<0?1:SoakSkill())])for(int32 i=0;i<24;i++){const float R=i<12?650:350;const FVector Q=Me+FRotator(0,i*30.f,0).Vector()*R;const int32 N=Nav->Find(Q,2,140);if(N<0)continue;const FVector At_=Nav->Point(N);
   if(FVector::Dist(At_,Q)>200||!Nav->Sight(Me,At_)||(B.Kind==Story::KStand&&(At_.Z<T->Spot.Z-60||FVector::Dist2D(At_,FVector(T->Spot))>3600)))continue;double Gap=1e9;for(const auto& Z:Foes)Gap=FMath::Min(Gap,FVector::Dist(Z,At_));if(Gap>Best){Best=Gap;Away=At_;Until=Time+.8;}}}
 if(Time<Until)Want=Away;
 else if(FVector Kin_;SoakGuards(P,S,Kin_))Want=FVector::Dist(Kin_,FeetOf(P))>420?Kin_:FeetOf(P);
}
// ---- cues for staged pictures and tests: "chapter 2 5", "beat 7", "scene 4", "who 2", "goto lobby", "piece 1", "fell" ----
static bool StoryCue(ARunner* P,AField* S,const FString& Verb,const FString& Value){
 const auto T=S->Tale.Get();if(!T||!P->HasAuthority())return false;const int32 N=FCString::Atoi(*Value);
 if(Verb==TEXT("beat")){T->Clear();T->Scene=0;T->Beat=uint8(FMath::Clamp(N,0,Story::Beats(T->Chapter).Num()-1));P->Owned|=Story::GunsBy(T->Chapter,T->Beat);T->Arrive();T->Enter(T->Beat);return true;}
 if(Verb==TEXT("next")){T->Clear();T->Advance();return true;}if(Verb==TEXT("scene")){T->Play(uint8(N));return true;}
 if(Verb==TEXT("goto")){T->Gather(Value);return true;}if(Verb==TEXT("piece")){T->Pieces|=uint8(N);return true;}if(Verb==TEXT("fell")){T->Fell(TEXT("a cue"));return true;}
 if(Verb==TEXT("say")){T->Say(FName(*Value),nullptr);return true;}if(Verb==TEXT("left")){T->Left=float(N);return true;}
 return false;
}
