#include "Train.h"
// A scene with two players in a real campaign, without anybody at the keys. Each game has its own orders:
//  -CrewTest            say on both machines how everybody stands while a scene plays and after it, and whether the world is given back
//  -CrewSkip=12         this player holds SPACE at that second of the scene
//  -CrewQuit=20         this game is gone at that second, as if the plug were pulled; -CrewLeave=20 leaves properly
//  -CrewHit             the host tries to hurt everybody twice a second while the scene plays, and puts an infected before each of them when it ends
//  -CrewWait=2          the clock of the scene stands still at that second until the second player is there, and -CrewExtra=6 seconds longer
//  -CrewKey=12          as -CrewSkip, but with the real key, which is then never let go of again: the next scene must not be skipped by it
//  -CrewPage=15         this player opens the page of Escape at that second and closes it -CrewPageFor=5 seconds later (real ones), or never with 0
//  -CrewGc=8            everything nobody holds is cleared away every so many seconds of a scene
//  -CrewRide            the host puts everybody on the train as soon as it is open, for the scenes on the way
struct FCrewTest {
 bool On=false,Hit=false,Was=false,Asked=false,Told=false,Ride=false;float Wait=-1,Extra=6,Here=0,Ahead=0,Skip=-1,Quit=-1,Leave=-1,After=-1,Next=0,Key=-1,Page=-1,PageFor=5,Gc=0,Swept=0,PageAt=0;double Shut=0;int32 Lost=0,Paged=0;TMap<TWeakObjectPtr<ARunner>,int32> Life;
 FCrewTest(){const TCHAR* L=FCommandLine::Get();On=FParse::Param(L,TEXT("CrewTest"));Hit=FParse::Param(L,TEXT("CrewHit"));FParse::Value(L,TEXT("CrewSkip="),Skip);FParse::Value(L,TEXT("CrewQuit="),Quit);FParse::Value(L,TEXT("CrewKey="),Key);FParse::Value(L,TEXT("CrewPage="),Page);FParse::Value(L,TEXT("CrewPageFor="),PageFor);FParse::Value(L,TEXT("CrewGc="),Gc);FParse::Value(L,TEXT("CrewLeave="),Leave);FParse::Value(L,TEXT("CrewWait="),Wait);FParse::Value(L,TEXT("CrewExtra="),Extra);Ride=FParse::Param(L,TEXT("CrewRide"));}
 static FCrewTest& Get(){static FCrewTest T;return T;}
 bool Holds(UWorld* W,float T,float D){ // server
  if(Wait<0||T<Wait)return false;int32 People=0;for(TActorIterator<ARunner> R(W);R;++R)if(!R->Bot)if(const auto PC=Cast<APlayerController>(R->GetController()))People+=PC->IsLocalController()||PC->HasClientLoadedCurrentWorld();
  if(People>1&&(Here+=D)>Extra){Wait=-1;UE_LOG(LogTemp,Display,TEXT("CREW host lets the scene go on at %.1f"),T);return false;}return true;}
 void Step(ARunner* Me,AField* F){
  if(!On||F->District<0||F->Constructed!=F->District)return;const auto W=Me->GetWorld();const float D=FApp::GetDeltaTime();const bool Host=Me->HasAuthority();const auto C=ACinema::Of(Me);const bool Plays=C&&C->Now;
  const auto Say=[&](const FString& T){UE_LOG(LogTemp,Display,TEXT("CREW %s %s"),Host?TEXT("host"):TEXT("guest"),*T);};
  const auto Crew=[&]{FString T;for(TActorIterator<ARunner> R(W);R;++R)T+=FString::Printf(TEXT(" [%s%s%s life %d safe %.1f at %.0f %.0f %.0f%s]"),NameOf(ACinema::RoleOf(*R)),R->Bot?TEXT(" partner"):TEXT(""),*R==Me?TEXT(" me"):TEXT(""),R->Life,R->Immunity,R->GetActorLocation().X,R->GetActorLocation().Y,R->GetActorLocation().Z,R->IsHidden()?TEXT(" hidden"):TEXT(""));return T;};
  if(Host&&Ride&&!Plays&&F->Tale&&F->Tale->Now().Kind==Story::KRide&&F->Train&&F->Train->Run==uint8(Night::ERun::Open)){TArray<ARunner*> All;for(TActorIterator<ARunner> R(W);R;++R)if(!F->Train->Inside(R->GetActorLocation(),5))All.Add(*R);if((Here+=D)>3)for(auto R:All)F->Train->Seat(R);}
  if(Plays&&!Was){Was=true;Asked=Told=false;After=-1;Lost=0;Paged=Me->Menu;Say(FString::Printf(TEXT("scene %s begins here at %.1f, page %d, leader %s"),*ScriptName(C->Scene),C->Now->T,Me->Menu,NameOf(C->Leader))+Crew());}
  if(Plays&&Me->Menu!=Paged){Paged=Me->Menu;Say(FString::Printf(TEXT("page %d at %.2f"),Paged,C->Now->T));}
  if(Host)for(TActorIterator<ARunner> R(W);R;++R){int32& L=Life.FindOrAdd(*R,R->Life);if(R->Life<L&&(Plays||After>=0)){if(Plays)Lost++;Say(FString::Printf(TEXT("%s %s loses %d, %s"),Plays?TEXT("BAD"):TEXT("note"),NameOf(ACinema::RoleOf(*R)),L-R->Life,Plays?TEXT("in the scene"):*FString::Printf(TEXT("%.1f s after it"),After)));}L=R->Life;}
  if(Plays){
   {static float Off=0;const auto PC=Cast<APlayerController>(Me->GetController());Off=PC&&PC->GetViewTarget()!=C?Off+D:0;if(Off>1){Off=-1e6f;Say(FString::Printf(TEXT("BAD: the picture is not in the scene at %.1f but with %s"),C->Now->T,*GetNameSafe(PC->GetViewTarget())));}}
   const float T=C->Now->T;static float Dusk=-1;if(Dusk<0){Dusk=0;FParse::Value(FCommandLine::Get(),TEXT("CrewDark="),Dusk);} /* -CrewDark=1.5: asks that long after the start by the real clock, while everybody still waits in the dark */ if((Skip>=0&&T>=Skip||Dusk>0&&FPlatformTime::Seconds()-C->Opened>Dusk)&&!Asked){Asked=true;Say(FString::Printf(TEXT("holds SPACE at %.1f"),T));Me->Use(SkipUse,FRotator::ZeroRotator);}
   if(Key>=0&&T>=Key){Say(FString::Printf(TEXT("presses SPACE at %.1f and keeps it down"),T));Key=-1;if(const auto PC=Cast<APlayerController>(Me->GetController())){FInputKeyEventArgs Q(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::SpaceBar,IE_Pressed,FPlatformTime::Cycles64());Q.AmountDepressed=1;PC->InputKey(Q);}}
   if(Gc>0&&FMath::Abs(T-Swept)>Gc){Swept=T;int32 Loud=0;for(const auto& A:C->Sounds)Loud+=IsValid(A)&&A->IsPlaying();Say(FString::Printf(TEXT("clears away at %.1f, %d sounds play"),T,Loud));GEngine->ForceGarbageCollection(true);}
   if(Page>=0&&T>=Page){Page=-1;PageAt=T;Me->Menu=2;Shut=PageFor>0?FPlatformTime::Seconds()+PageFor:1e18;Say(FString::Printf(TEXT("opens the page at %.2f"),T));}
   if(Shut>0&&FPlatformTime::Seconds()>Shut){Shut=0;Me->Menu=0;Say(FString::Printf(TEXT("closes the page at %.2f, the scene went on for %.2f s behind it, asked %d of %d"),T,T-PageAt,C->Asking,C->Asked));}
   if(Quit>=0&&T>=Quit){Say(FString::Printf(TEXT("is gone at %.1f"),T));GLog->Flush();FPlatformMisc::RequestExit(true);return;}
   if(Leave>=0&&T>=Leave){Leave=-1;Say(FString::Printf(TEXT("leaves at %.1f"),T));if(const auto PC=Cast<APlayerController>(Me->GetController()))PC->ConsoleCommand(TEXT("quit"));return;}
   if((Next-=D)<=0){Next=.5f;if(Host&&Hit){TArray<ARunner*> All;for(TActorIterator<ARunner> R(W);R;++R)All.Add(*R);for(auto R:All)R->Hurt(7,R->GetActorLocation()+FVector(100,0,0));}}
   return;}
  if(Was){Was=false;After=0;Say(FString::Printf(TEXT("scene ends here, asked %d of %d, hurt in it %d"),C?C->Asking:0,C?C->Asked:0,Lost)+Crew());
   if(Host&&Hit){TArray<ARunner*> All;for(TActorIterator<ARunner> R(W);R;++R)All.Add(*R);FActorSpawnParameters How;How.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    for(auto R:All)if(auto Z=W->SpawnActor<AHollow>(R->GetActorLocation()+R->GetActorForwardVector()*130,FRotator(0,R->GetActorRotation().Yaw+180,0),How)){Z->Kind=Walker;Z->Make();}}}
  if(After>=0&&(After+=D)>1.2f&&!Told){Told=true;FString Bad;const auto PC=Cast<APlayerController>(Me->GetController());
   if(PC&&PC->GetViewTarget()!=Me)Bad+=TEXT(", the picture is not in my eyes");for(TActorIterator<ARunner> R(W);R;++R)if(R->IsHidden()&&R->GetController())Bad+=FString::Printf(TEXT(", %s cannot be seen"),NameOf(ACinema::RoleOf(*R)));
   if(C){TInlineComponentArray<USceneComponent*> Left(C);if(Left.Num()>2&&!C->Next&&C->Early.IsEmpty())Bad+=FString::Printf(TEXT(", %d things of the scene are left over"),Left.Num()-2);if(C->Stilled.Num())Bad+=TEXT(", infected still held");if(C->Since>0&&!C->Now){Bad+=Host?TEXT(", the clock still runs"):TEXT("");Ahead=After;}}
   if(ACinema::Busy(Me))Bad+=TEXT(", still busy");FHitResult H;const FVector P=Me->GetActorLocation();if(!W->LineTraceSingleByObjectType(H,P,P-FVector(0,0,300),FCollisionObjectQueryParams(ECC_WorldStatic)))Bad+=TEXT(", nothing under my feet");
   Say((Bad.IsEmpty()?FString(TEXT("OK, everything given back")):TEXT("BAD")+Bad)+Crew());}
  if(Ahead>0&&After>Ahead+.3f){if(C&&C->Since>0&&!C->Now&&After<6)Ahead=After;else{Say(FString::Printf(TEXT("%s: my scene was over %.1f s before the host's"),After<6?TEXT("note"):TEXT("BAD"),Ahead));Ahead=0;}}
  if(After>12)After=-1;
 }
};
