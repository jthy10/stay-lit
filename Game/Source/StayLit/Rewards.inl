// Big moments: which medal is earned when, and what it is called. The picture is in UI/FeatScreens.inl (strips, cards and the
// full screen) and UI/FeatHud.inl (the shouts under the crosshair), the sounds in Pipeline/Guns/Stings (one riff, and a cut out of it). Included by Ward.cpp after Feats.inl.
// Every medal names the deed. Ordinary kills stay small; only what is rare takes the screen.
namespace Lit {
static const int32 StreakMarks[]={10,25,50,100,200,300,400,500};
static const TCHAR* StreakName(int32 N){return N>=200?TEXT("NOTHING CAN TOUCH YOU"):N>=100?TEXT("UNTOUCHABLE"):N>=50?TEXT("NIGHT TERROR"):N>=25?TEXT("NO MERCY"):TEXT("ON A TEAR");}
static FMoment Medal_(uint8 Kind,int32 Size,const TCHAR* Over,const FString& Name,const FString& Line,const TCHAR* Icon,int32 Plate,const TCHAR* Sting){FMoment M;M.Kind=Kind;M.Size=Size;M.Over=Over;M.Name=Name;M.Line=Line;M.Icon=Icon;M.Plate=Plate;M.Sting=Sting;return M;}
static void HeadsMedal(int32 Row){Book().Tell(Medal_(MedalHeads,1,TEXT("HEAD SHOTS IN A ROW"),FString::Printf(TEXT("DEAD EYE x%d"),Row),TEXT("Every one between the eyes."),TEXT("head"),Row>=25?2:Row>=10?1:4,TEXT("")));}
static void CleanMedal(int32 Wave,int32 Kills){Book().Tell(Medal_(MedalUntouched,1,TEXT("WAVE CLEARED"),TEXT("NOT A SCRATCH"),FString::Printf(TEXT("%d kills in wave %d, and nothing laid a hand on you."),Kills,Wave),TEXT("shield"),1,TEXT("")));}
static void RescueMedal(const FString& Name,bool Revived){Book().Tell(Medal_(MedalSaviour,1,Revived?TEXT("REVIVE"):TEXT("SAVED A TEAMMATE"),Revived?TEXT("BACK ON THEIR FEET"):TEXT("GUARDIAN"),Revived?FString(TEXT("You went back for them.")):FString::Printf(TEXT("%s is still breathing because of you."),Name.IsEmpty()?TEXT("Someone"):*Name),Revived?TEXT("revive"):TEXT("shield"),1,TEXT("RewardLong")));}
static void BossMedal(int32 Home){
 struct FFell {int32 Home;const TCHAR *Name,*Line,*Icon;};static const FFell Fell[]={{4,TEXT("THE MOTORMAN IS DOWN"),TEXT("This service has been withdrawn."),TEXT("train")},{5,TEXT("THE FOREMAN IS DOWN"),TEXT("The fire went out with him."),TEXT("flame")},{3,TEXT("THE OPERATOR IS DOWN"),TEXT("Nothing left on that line but static."),TEXT("snow")},{6,TEXT("PATIENT ZERO IS DOWN"),TEXT("It ends where it began."),TEXT("boss")}};
 for(const auto& F:Fell)if(F.Home==Home){Book().Tell(Medal_(MedalBoss,3,TEXT("BOSS DOWN"),F.Name,F.Line,F.Icon,2,TEXT("RewardRiff")));return;}
 Book().Tell(Medal_(MedalBoss,3,TEXT("BOSS DOWN"),TEXT("IT IS DEAD"),TEXT("Whatever it was."),TEXT("boss"),2,TEXT("RewardRiff")));
}
}
// ---- the server decides
// Told once for each mark, and from the start again after being hurt.
static void StreakMedal(ARunner* P){
 static TMap<TWeakObjectPtr<ARunner>,int32> Had;if(!P->HasAuthority()||!P->GetController())return;if(Had.Num()>32)for(auto It=Had.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();
 int32& Told=Had.FindOrAdd(P,0);if(P->Streak<Told)Told=0;int32 Best=0;for(int32 Mark:Lit::StreakMarks)if(P->Streak>=Mark&&Mark>Told)Best=Mark;if(Best){Told=Best;P->Medal(MedalStreak,Best);}
}
// Did this one stand over somebody who was badly hurt or down?
static void CloseLook(const AHollow* Z,TWeakObjectPtr<ARunner>& Saved){
 for(TActorIterator<ARunner> R(Z->GetWorld());R;++R)if(R->Life<=30&&(R->Life>0||R->Bleed>0)&&FVector::DistSquared(R->GetActorLocation(),Z->GetActorLocation())<FMath::Square(260.)){Saved=*R;return;}
}
static void ShotMedals(ARunner* P,const FFeatShot& T){
 StreakMedal(P);struct FRest {double Close=-99,Saved=-99;};static TMap<TWeakObjectPtr<ARunner>,FRest> Rests;auto& Q=Rests.FindOrAdd(P);const double Now=P->GetWorld()->GetTimeSeconds();if(Q.Close>Now+1||Q.Saved>Now+1)Q=FRest();
 if(auto R=T.Saved.Get();R&&R!=P&&Now-Q.Saved>4){Q.Saved=Now;P->Medal(MedalSaviour,R->GetPlayerState()?R->GetPlayerState()->GetPlayerId():0);}
 // The bullet or the pick had less than two and a half metres to go.
 if(P->Life>0&&P->Life<=25&&T.Near<250&&Now-Q.Close>1.5){Q.Close=Now;P->Medal(MedalClose,P->Life);}
}
// ---- the survivor's own game shows it, and counts it towards the achievements
void ARunner::Medal_Implementation(uint8 Kind,int32 A){
 using namespace Lit;if(!IsLocallyControlled()||Hosting())return;auto& B=Book();auto& M=Match();const int32 Low=A&255,High=(A>>8)&255;UE_LOG(LogTemp,Display,TEXT("MEDAL %d with %d"),Kind,A);
 switch(Kind){
 case MedalStreak:for(const TCHAR* Id:{TEXT("streak25"),TEXT("streak50"),TEXT("streak100"),TEXT("streak200")})B.Reach(Id,A);
  B.Tell(Medal_(Kind,A>=100?3:1,TEXT("KILLING STREAK"),StreakName(A),FString::Printf(TEXT("%d kills without a scratch."),A),TEXT("flame"),A>=200?3:A>=100?2:A>=50?1:A>=25?0:4,A>=100?TEXT("RewardRiff"):TEXT("RewardLong")));break;
 case MedalMulti:B.Say(FString::Printf(TEXT("%d KILLS"),A),A>=12?5:A>=8?4:A>=5?3:2,true,A);break;
 case MedalHeads:HeadsMedal(FMath::Max(1,A));break;
 case MedalCollateral:B.Say(FString::Printf(TEXT("COLLATERAL x%d"),A),FMath::Clamp(A,1,4),true,A);break;
 case MedalClose:B.Add(TEXT("close10"));B.Tell(Medal_(Kind,1,TEXT("CLOSE CALL"),TEXT("NOT TODAY"),FString::Printf(TEXT("%d health left, and it was right on top of you."),A),TEXT("heart"),4,TEXT("")));break;
 case MedalSaviour:{FString Name;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetPlayerState()&&R->GetPlayerState()->GetPlayerId()==A&&*R!=this)Name=R->DisplayName;B.Add(TEXT("guard10"));RescueMedal(Name,false);break;}
 case MedalBoss:BossMedal(A);break;
 case MedalElite:{static const TCHAR* Sorts[]={TEXT("ELITE"),TEXT("PLATED ELITE"),TEXT("BLAZING ELITE"),TEXT("CHARGED ELITE"),TEXT("LEECH")};static const TCHAR* Lines[]={TEXT("One of the bad ones."),TEXT("Armour and all."),TEXT("Put out for good."),TEXT("The current stops here."),TEXT("It has had its last drink.")};const int32 E=FMath::Clamp(Low,0,int32(EliteCount)-1);
  B.Add(TEXT("elite1"));B.Add(TEXT("elite50"));if(E)M.Elites|=1<<E;B.Reach(TEXT("elites4"),FMath::CountBits(uint64(M.Elites)));B.Tell(Medal_(Kind,1,TEXT("ELITE DOWN"),Sorts[E],Lines[E],TEXT("elite"),1,TEXT("RewardLong")));break;}
 case MedalJob:{static const TCHAR* Lines[]={TEXT("Clean work."),TEXT("Head shots delivered."),TEXT("You held the ground."),TEXT("Nobody touched you."),TEXT("Faster than they could stand up."),TEXT("The worst of them are gone.")};for(const TCHAR* Id:{TEXT("job1"),TEXT("job10"),TEXT("job50")})B.Add(Id);
  B.Tell(Medal_(Kind,1,TEXT("BONUS"),TEXT("JOB DONE"),Lines[FMath::Clamp(Low,0,int32(JobCount)-1)],TEXT("job"),2,TEXT("RewardLong")));break;}
 case MedalBoon:{static const TCHAR* Names[]={TEXT("MARROW"),TEXT("HOLLOW POINT"),TEXT("ADRENALINE"),TEXT("VAMPIRE"),TEXT("LAST STAND"),TEXT("LOOTER"),TEXT("QUICK HANDS"),TEXT("THORNS"),TEXT("CHAIN"),TEXT("BANKER"),TEXT("STEADY"),TEXT("PACK")};static_assert(UE_ARRAY_COUNT(Names)==BoonCount,"a name for every boon");
  const int32 N=FMath::Clamp(High,1,3);B.Add(TEXT("boon1"));B.Reach(TEXT("boon3"),N);B.Tell(Medal_(Kind,1,TEXT("BOON"),FString(Names[FMath::Clamp(Low,0,int32(BoonCount)-1)])+(N>1?FString::Printf(TEXT(" %d"),N):FString()),N==3?TEXT("As strong as it gets."):TEXT("Yours until the night is over."),TEXT("boon"),N==3?2:N==2?1:0,TEXT("RewardLong")));break;}
 case MedalForge:{static const TCHAR* Kinds[]={TEXT("SPECIAL"),TEXT("FIRE"),TEXT("SHOCK"),TEXT("FROST"),TEXT("BLAST")};static const TCHAR* Guns[]={TEXT("pickaxe"),TEXT("gun"),TEXT("pistol"),TEXT("shotgun"),TEXT("ray gun"),TEXT("rifle")};const int32 L=FMath::Clamp(High,0,int32(LoadCount)-1);
  B.Add(TEXT("load1"));if(L)M.Loads|=1<<L;B.Reach(TEXT("loads4"),FMath::CountBits(uint64(M.Loads)));B.Tell(Medal_(Kind,1,TEXT("SPECIAL ROUNDS"),FString(Kinds[L])+TEXT(" ROUNDS"),FString::Printf(TEXT("Loaded in the %s."),Guns[FMath::Clamp(Low,0,5)]),TEXT("forge"),0,TEXT("RewardLong")));break;}
 case MedalLap:B.Reach(TEXT("lap1"),1);B.Reach(TEXT("lap3"),A);B.Tell(Medal_(Kind,3,TEXT("THE NIGHT LINE"),A>1?FString::Printf(TEXT("LAP %d DONE"),A):FString(TEXT("FULL CIRCLE")),A>1?TEXT("The same stops. Worse passengers."):TEXT("Back where it started. They have been waiting."),TEXT("lap"),2,TEXT("RewardRiff")));break;
 case MedalFinale:B.Reach(TEXT("lastline"),1);B.Tell(Medal_(Kind,3,TEXT("THE LAST STAND"),TEXT("MORNING COMES"),TEXT("The night line has been stopped. You are still here."),TEXT("dawn"),2,TEXT("RewardRiff")));break;
 case MedalUntouched:CleanMedal(FMath::Max(1,A),0);break;
 }
}
// Steps for -LitRun: "medal kind n" shows a medal, "callout text" a shout, "chain n" the shout for that many kills. True when it was one of these.
namespace Lit {static bool RewardCue(ARunner* P,const FString& Verb,const FString& Value){
 if(Verb==TEXT("callout")){Book().Say(Value,3);return true;}
 if(Verb==TEXT("chain")){auto& M=Match();M.Chain=FMath::Max(0,FCString::Atoi(*Value)-1);M.LastKill=P->GetWorld()->GetTimeSeconds();KillNews(M,1|2<<23,5,M.LastKill);return true;}
 if(Verb!=TEXT("medal"))return false;TArray<FString> V;Value.ParseIntoArrayWS(V);P->Medal_Implementation(uint8(V.Num()?FCString::Atoi(*V[0]):0),V.Num()>1?FCString::Atoi(*V[1]):0);return true;}}
