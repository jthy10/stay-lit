// The film music of the campaign. Two parts. The scenes have a cue sheet: at this line, or this turn of the scene, that piece from there.
// It is worked out from the scene's own clock every frame, so a late guest, a skip and a slow machine all hear the right thing.
// Play has kinds instead (quiet, building, fight, boss, the roof), and moves between them on the bar lines of what is playing.
// The rule behind both: music comes for what somebody feels and leaves before it is used up. There is more silence here than music.
#include "Score.h"
#include "Ward.h"
#include "Infected.h"
#include "Campaign.h"
#include "Cinema.h"
#include "Scenes.h"
#include "UI/LitPrefs.h"
#include "UI/LitUI.h"
#include "Components/AudioComponent.h"
#include "Containers/Ticker.h"
#include "Misc/DelayedAutoRegister.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "EngineUtils.h"
namespace FilmScore {
// Seconds and bar length of every cue. Loops go on until told otherwise.
struct FTrack {const TCHAR* Name;float Len,Bar;bool Loop;};
static const FTrack Tracks[]={
 {TEXT("TownCalm"),36,1.5f,true},{TEXT("TownTense"),72,1.5f,true},{TEXT("TownFight"),48,1.5f,true},{TEXT("TownEnd"),15.3f,0,false},
 {TEXT("HillTense"),30.72f,1.92f,true},{TEXT("HillFight"),61.44f,1.92f,true},{TEXT("HillEnd"),15.4f,0,false},
 {TEXT("TowerTense"),32,2,true},{TEXT("TowerFight"),48,2,true},{TEXT("TowerEnd"),13.9f,0,false},
 {TEXT("BossIn"),40,4/3.f,false},{TEXT("BossA"),64,4/3.f,true},{TEXT("BossAEnd"),10.9f,0,false},{TEXT("BossB"),61.44f,1.92f,true},{TEXT("BossBEnd"),13.6f,0,false},
 {TEXT("RestLonely"),64,4,true},{TEXT("RestDark"),59.08f,24/13.f,true},{TEXT("RestHotel"),50,0,true},
 {TEXT("RoofWait"),81,1.5f,false},{TEXT("RoofStand"),328.8f,240/176.f,false},
 {TEXT("Home"),143.4f,0,false},{TEXT("Duty"),77.6f,0,false},{TEXT("Solo"),85.5f,0,false},{TEXT("Air"),72,0,false},{TEXT("Rise"),48.1f,1.895f,false},{TEXT("Wonder"),30.3f,0,false},
 {TEXT("Big"),59,0,false},{TEXT("Dread"),27.5f,0,false},{TEXT("Low"),42,0,true}};
static const FTrack* Track(const TCHAR* Name){for(const auto& T:Tracks)if(!FCString::Strcmp(T.Name,Name))return &T;return nullptr;}
// Pieces that belong together play together: the tense and the fighting version share tempo, key and bar lines, and only their volumes
// change. The boss comes in with an introduction that runs into his loop.
struct FSet {const TCHAR *Name,*Tense,*Hot,*End,*In;};
static const FSet Sets[]={
 {TEXT("Town"),TEXT("TownTense"),TEXT("TownFight"),TEXT("TownEnd"),TEXT("")},{TEXT("Hill"),TEXT("HillTense"),TEXT("HillFight"),TEXT("HillEnd"),TEXT("")},{TEXT("Tower"),TEXT("TowerTense"),TEXT("TowerFight"),TEXT("TowerEnd"),TEXT("")},
 {TEXT("Patient"),TEXT("BossA"),TEXT(""),TEXT("BossAEnd"),TEXT("BossIn")},{TEXT("Giant"),TEXT("BossB"),TEXT(""),TEXT("BossBEnd"),TEXT("")}};
static const FSet* SetOf(FName Name){for(const auto& T:Sets)if(Name==T.Name)return &T;return nullptr;}

// ---- the scenes. At: "" from the start, "s08_05" as that line begins, "<s08_16" as it ends, "!s22_door" at that turn of the scene; Off seconds later
// (or earlier). Play "" is silence. Volume is against speech: .5 sits under talk, 1 carries the picture. In and Out are fades, Out of whatever was
// there before. On: the music goes on into play when the scene is over, and the rules take it from there.
struct FTurn {uint8 Scene;const TCHAR* At;float Off;const TCHAR* Play;float Volume,In,Out,From;bool On;};
using namespace Story;
static const FTurn Turns[]={
 // The pub has only the song in the room. A low note comes in under it, unnoticed, when the man outside lifts his head.
 {SLastCall,TEXT("!s01_look"),0,TEXT("Low"),.45f,5,1,0,false},{SLastCall,TEXT("!s01_glass"),0,TEXT("Town"),1.05f,.01f,.05f,0,false},{SLastCall,TEXT("!s01_quiet"),0,TEXT(""),0,0,.06f,0,false},
 {SLastCall,TEXT("!s01_hotel"),.6f,TEXT("RestLonely"),.5f,3,1,16,false},{SLastCall,TEXT("!s01_go"),0,TEXT("Town"),.85f,.3f,1.2f,0,true},
 // Patient Zero: a string rise with no top, then his own music from its first beat.
 {SPatient,TEXT(""),0,TEXT("Dread"),.75f,2,2,0,false},{SPatient,TEXT("!s03_seen"),0,TEXT("Patient"),1,.01f,.12f,0,true},
 {SDown,TEXT(""),0,TEXT(""),0,0,2,0,false},{SDown,TEXT("s04_06"),0,TEXT("RestLonely"),.55f,3,1,32,true},
 {SPlatform,TEXT(""),0,TEXT(""),0,0,2.5f,0,false},{SPlatform,TEXT("s05_03"),-.6f,TEXT("Low"),.55f,3,1,0,false},
 {SMotorman,TEXT(""),0,TEXT("Dread"),.7f,2,2,0,false},{SMotorman,TEXT("!s06_seen"),0,TEXT("Patient"),1,.01f,.12f,0,true},
 {SShotgun,TEXT(""),0,TEXT(""),0,0,3,0,false},
 // The phone. Nothing until she says his name back; then the piano that is theirs from now on. The dead line takes it away in the middle of a phrase.
 {SPhone,TEXT(""),0,TEXT(""),0,0,2,0,false},{SPhone,TEXT("s08_05"),.2f,TEXT("Home"),.5f,1.2f,1,0,false},{SPhone,TEXT("!phone_dead"),0,TEXT(""),0,0,.12f,0,false},
 {SPhone,TEXT("s08_21"),0,TEXT("Air"),.5f,3,1,48,true},
 {SDeparture,TEXT(""),0,TEXT(""),0,0,2.5f,0,false},{SDeparture,TEXT("!s09_talk"),0,TEXT("Duty"),.6f,.6f,1,0,true},
 {SPinewood,TEXT(""),0,TEXT("Low"),.5f,3,2,0,false},{SPinewood,TEXT("s10_01"),0,TEXT(""),0,0,5,0,false},
 {SForeman,TEXT(""),0,TEXT(""),0,0,1.5f,0,false},{SForeman,TEXT("!s11_seen"),0,TEXT("Giant"),1,.01f,.1f,0,true},
 {SKey,TEXT(""),0,TEXT(""),0,0,3,0,false},
 {SArsenal,TEXT("!arsenal_open"),.3f,TEXT("Air"),.6f,1.5f,2,48,false},{SArsenal,TEXT("!s13_note"),0,TEXT(""),0,0,.35f,0,false},
 // He hopes, and the music hopes with him. The snow moves, and it stops as if a hand were laid on it.
 {SSkybreak,TEXT(""),1,TEXT("Air"),.55f,2.5f,2,0,false},{SSkybreak,TEXT("!s14_moves"),0,TEXT(""),0,0,.08f,0,false},
 {SRadio,TEXT(""),0,TEXT(""),0,0,2,0,false},{SOperator,TEXT(""),0,TEXT(""),0,0,2,0,false},{SOperator,TEXT("!s16_seen"),.1f,TEXT("Giant"),1,.01f,.1f,0,true},
 {SDeal,TEXT(""),0,TEXT(""),0,0,2.5f,0,false},{SDeal,TEXT("s17_04"),.2f,TEXT("Solo"),.5f,2.5f,1,0,false},{SDeal,TEXT("!s17_paper"),0,TEXT(""),0,0,4,0,false},{SDeal,TEXT("s17_15"),0,TEXT("Solo"),.5f,2.5f,1,60,true},
 {SRide,TEXT(""),0,TEXT(""),0,0,2.5f,0,false},{SRide,TEXT("!s18_talk"),0,TEXT("Duty"),.65f,1,1,20,false},{SRide,TEXT("!train_open"),-4,TEXT(""),0,0,4,0,false},
 // Rain and nothing else. Then one window, and the tune from the phone.
 {SHotel,TEXT(""),0,TEXT(""),0,0,2.5f,0,false},{SHotel,TEXT("!s19_window"),.1f,TEXT("Home"),.8f,.5f,1,0,true},
 {SLobby,TEXT(""),0,TEXT("RestHotel"),.55f,4,2.5f,0,true},{SPart,TEXT(""),.3f,TEXT("Wonder"),.6f,.6f,1,0,true},{SZappp,TEXT(""),0,TEXT("Wonder"),.75f,1.2f,1,0,true},
 // The door: silence while they knock and ask. It opens, and the tune is whole for the first time.
 {SReunion,TEXT(""),0,TEXT(""),0,0,2,0,false},{SReunion,TEXT("!s22_door"),0,TEXT("Home"),.9f,.5f,1,42,false},{SReunion,TEXT("!s22_business"),0,TEXT("Tower"),.5f,3,5,0,true},
 {SRoof,TEXT(""),0,TEXT(""),0,0,2,0,false},{SRoof,TEXT("!s23_ten"),0,TEXT("RoofWait"),.6f,2.5f,1,0,true},
 // Hope at its loudest, and then two men understand. That and the empty roof are the two silences of the film.
 {SSegal,TEXT(""),0,TEXT(""),0,0,3,0,false},{SSegal,TEXT("!s24_light"),0,TEXT("Rise"),1,.05f,1.5f,0,false},{SSegal,TEXT("!s24_four"),0,TEXT(""),0,0,1.6f,0,false},
 {SLastLight,TEXT(""),0,TEXT(""),0,0,1,0,false},{SLastLight,TEXT("!s25_beers"),0,TEXT("Home"),.55f,2,1,0,false},{SLastLight,TEXT("!s25_last"),-1,TEXT("Big"),1.1f,1.2f,2,0,false},
 {SLastLight,TEXT("!s25_black"),0,TEXT(""),0,0,.01f,0,false},{SLastLight,TEXT("!title"),0,TEXT(""),0,0,.01f,0,true}};

// ---- what is playing
struct FVoice {TWeakObjectPtr<UAudioComponent> C;const FTrack* T=nullptr;float V=0,Goal=0,Rate=1;double At=0;float From=0;bool Begun=false,Dumb=false;}; // Dumb: no sound card or no file; it runs on unheard, so the plan stays the same. At: when it begins, by the audio clock
struct FDeck {FName Name;const FSet* Set=nullptr;TArray<FVoice> V;double T0=0;float Bar=0,Level=0,Goal=1,Rate=1;bool Leaving=false;};
static struct FBand {
 TArray<FDeck> Decks;TWeakObjectPtr<UWorld> World;FTSTicker::FDelegateHandle Watch;double Seen=0;
 float Poll=0,Heat=0,Pain=0,Low=0,Duck=1,Bang=0,Say=0,Room=1;int32 Life=100,Near=0,Far=0;bool Hot=false,Fought=false;double HotAt=0,QuietAt=0,Calm0=-1;
 FName Asked;double AskAt=0;FString Why;int32 Turn=-1;uint8 Scene=0;int32 Beat=-1;
 struct FAsk {FName Name;float Volume=1,In=2,Out=2,From=0;bool Bar=false,End=false;} Next;bool Waits=false;double NextAt=0;
} B;
static bool Told(){static const bool On=FParse::Param(FCommandLine::Get(),TEXT("ScoreLog"));return On;}
static USoundBase* Load(const TCHAR* Name){return LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/Story/Score/%s.%s"),Name,Name),nullptr,LOAD_NoWarn);}
static double Clock(){return B.World.IsValid()?B.World->GetAudioTimeSeconds():0;} // stands still while the match is paused, and so does the music
static void Begin(FVoice& V,double Now){
 V.Begun=V.Dumb=true;auto W=Load(V.T->Name);if(!W){UE_LOG(LogTemp,Warning,TEXT("SCORE %s is missing"),V.T->Name);return;}
 if(auto S=Cast<USoundWave>(W)){S->bLooping=V.T->Loop;S->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;}
 float From=V.From+float(Now-V.At);if(V.T->Loop)From=FMath::Fmod(From,V.T->Len);else if(From>=V.T->Len)return;
 auto C=UGameplayStatics::CreateSound2D(B.World.Get(),W,.001f);if(!C)return;
 C->SoundClassOverride=Lit::ScoreClass();C->bAutoDestroy=true;C->bIsUISound=false;C->Play(FMath::Max(0.f,From));V.C=C;V.Dumb=false;
}
static void Add(FDeck& D,const TCHAR* Name,double At,float From,float V){if(const auto T=Track(Name)){FVoice N;N.T=T;N.At=At;N.From=From;N.V=N.Goal=V;N.Rate=2;D.V.Add(N);}}
static FDeck* Lead(){return B.Decks.Num()&&!B.Decks.Last().Leaving?&B.Decks.Last():nullptr;}
static FName Playing(){auto D=Lead();return D?D->Name:NAME_None;}
static void Leave(FDeck& D,float Out){D.Leaving=true;D.Goal=0;D.Rate=1/FMath::Max(.01f,Out);}
// Now: the old piece goes in Out seconds, the new one is there after In.
static void Change(const FBand::FAsk& A,double Now){
 if(Told())UE_LOG(LogTemp,Display,TEXT("SCORE %7.2f %s -> %s (%s) from %.1f volume %.2f in %.2f out %.2f"),Now,*Playing().ToString(),*A.Name.ToString(),*B.Why,A.From,A.Volume,A.In,A.Out);
 const FSet* Old=Lead()?Lead()->Set:nullptr;const bool Rang=A.End&&Old&&Lead()->Level>.2f;for(auto& D:B.Decks)if(!D.Leaving)Leave(D,Rang?.25f:A.Out);else if(A.Name.IsNone()&&A.Out<.2f)Leave(D,A.Out);
 if(Rang){FDeck E;E.Name=Old->End;E.T0=Now;E.Level=E.Goal=.9f;Add(E,Old->End,Now,0,1);B.Decks.Add(E);Leave(B.Decks.Last(),1);auto& D=B.Decks.Last();D.Goal=.9f;D.Rate=0;} // its own last chord, left to ring
 if(A.Name.IsNone())return;
 FDeck D;D.Name=A.Name;D.Set=SetOf(A.Name);D.T0=Now-A.From;D.Goal=A.Volume;D.Rate=A.Volume/FMath::Max(.01f,A.In);if(A.In<=.02f)D.Level=A.Volume;
 if(D.Set){
  const float In=*D.Set->In?Track(D.Set->In)->Len:0;if(In>0&&A.From<In)Add(D,D.Set->In,Now,A.From,1);
  const bool Two=*D.Set->Hot!=0;Add(D,D.Set->Tense,D.T0+In,0,Two&&B.Hot?0:1);if(Two)Add(D,D.Set->Hot,D.T0+In,0,B.Hot?1:0);D.Bar=Track(D.Set->Tense)->Bar;
 }else{Add(D,*A.Name.ToString(),Now,A.From,1);if(D.V.Num())D.Bar=D.V[0].T->Bar;}
 if(D.V.Num())B.Decks.Add(D);
}
static void Ask(const FBand::FAsk& A,const TCHAR* Why){
 if(A.Name==Playing()){if(auto D=Lead()){D->Goal=A.Volume;D->Rate=FMath::Max(.05f,FMath::Abs(D->Goal-D->Level)/FMath::Max(.3f,A.In));}B.Waits=false;return;}
 if(B.Waits&&B.Next.Name==A.Name)return;
 const double Now=Clock();B.Why=Why;auto D=Lead();if(!A.Bar||!D||D->Bar<=0||D->Level<.08f){B.Waits=false;Change(A,Now);return;}
 B.Next=A;B.Waits=true;B.NextAt=D->T0+(FMath::FloorToDouble((Now-D->T0)/D->Bar)+1)*D->Bar; // on the next bar line
}
static void Quiet(float Out,const TCHAR* Why,bool End=false){if(B.Waits&&B.Next.Name.IsNone())return;B.Waits=false;if(!Lead())return;FBand::FAsk A;A.Out=Out;A.End=End;A.Bar=End;Ask(A,Why);}
static void Mix(float M,float D){
 const double Now=Clock();
 if(B.Waits&&Now>=B.NextAt-.5*D){B.Waits=false;Change(B.Next,B.NextAt);}
 // Hot or tense is decided at bar lines too: up at once, down over a bar.
 if(auto L=Lead();L&&L->Set&&*L->Set->Hot&&L->Bar>0){
  const bool Line=FMath::FloorToInt64((Now-L->T0)/L->Bar)!=FMath::FloorToInt64((Now-D-L->T0)/L->Bar);const float H=B.Hot?1.f:0.f;
  if(Line&&L->V.Num()>1&&L->V.Last().Goal!=H){L->V.Last().Goal=H;L->V.Last().Rate=H>0?1/.35f:1/L->Bar;auto& T=L->V[L->V.Num()-2];T.Goal=1-H;T.Rate=H>0?1/L->Bar:1/.6f;if(Told())UE_LOG(LogTemp,Display,TEXT("SCORE %7.2f %s goes %s (heat %.2f, near %d)"),Now,*L->Name.ToString(),B.Hot?TEXT("hot"):TEXT("tense"),B.Heat,B.Near);}
 }
 const float Shut=FMath::SmoothStep(.35f,1.f,B.Low); // nearly dead: the music goes under water and leaves the heart alone
 for(int32 i=B.Decks.Num()-1;i>=0;i--){
  auto& K=B.Decks[i];K.Level=FMath::FInterpConstantTo(K.Level,K.Goal,D,K.Rate);bool Any=false;
  for(auto& V:K.V){
   if(!V.Begun){if(Now<V.At-.5*D){Any=true;continue;}Begin(V,Now);}
   auto C=V.C.Get();if(V.Dumb?!V.T->Loop&&Now-V.At+V.From>=V.T->Len:!C||!C->IsPlaying())continue;Any=true;V.V=FMath::FInterpConstantTo(V.V,V.Goal,D,V.Rate);if(!C)continue;
   C->SetVolumeMultiplier(FMath::Max(.001f,M*K.Level*FMath::Sin(V.V*HALF_PI)*B.Duck*(1-.45f*Shut)));C->SetLowPassFilterEnabled(Shut>.02f);if(Shut>.02f)C->SetLowPassFilterFrequency(20000*FMath::Pow(.035f,Shut));
  }
  if(!Any||(K.Leaving&&K.Goal<=0&&K.Level<=0)){for(auto& V:K.V)if(V.C.IsValid())V.C->Stop();B.Decks.RemoveAt(i);}
 }
}
static void Hush(){for(auto& K:B.Decks)for(auto& V:K.V)if(V.C.IsValid())V.C->FadeOut(.5f,0);B.Decks.Reset();B.Waits=false;B.Room=1;B.Turn=-1;B.Scene=0;B.Beat=-1;B.Hot=B.Fought=false;B.Heat=B.Pain=B.Low=0;B.Calm0=-1;}

// ---- what is going on
static void Look(AField* S,ARunner* Me,float D){
 if(Me->Life<B.Life)B.Pain=FMath::Min(1.f,B.Pain+(B.Life-Me->Life)/50.f);B.Life=Me->Life;B.Pain=FMath::Max(0.f,B.Pain-D*.1f);
 const float Low=Me->Life<=0?1.f:FMath::Clamp((38-Me->Life)/30.f,0.f,1.f);B.Low=FMath::FInterpTo(B.Low,Low,D,2.5f);
 if((B.Poll-=D)>0)return;B.Poll=.2f;const FVector P=Me->GetActorLocation();float Sum=0;B.Near=B.Far=0;
 for(TActorIterator<AHollow> Z(S->GetWorld());Z;++Z){if(!Z->Active())continue;const FVector To=Z->GetActorLocation()-P;const double G=To.Size2D();if(FMath::Abs(To.Z)>420){B.Far++;continue;}if(G<1500){Sum+=float(1-G/1500)*(Z->Heavy()?2.2f:1.f);B.Near++;}else B.Far++;}
 const float Goal=FMath::Clamp(Sum/4.2f+.35f*B.Pain+.2f*Low+.015f*FMath::Min(B.Far,12),0.f,1.f);B.Heat=FMath::FInterpTo(B.Heat,Goal,.2f,Goal>B.Heat?1.5f:.35f);
 const double Now=Clock();if(!B.Hot&&B.Heat>.5f){B.Hot=true;B.HotAt=Now;}else if(B.Hot&&B.Heat<.24f&&Now-B.HotAt>9)B.Hot=false; // a fight does not end because one second was quiet
}
// When a moment of a scene comes: "" its start, "s08_05" as that line begins, "<s08_16" as it ends, "!s22_door" at that turn.
static bool When(const Cine::FScene& F,const TCHAR* Mark,float& At){
 if(!*Mark){At=0;return true;}
 if(*Mark==TEXT('!')){for(const auto& C:F.Cues)if(C.Kind==Cine::FScene::CueEvent&&C.Name==Mark+1){At=C.T;return true;}return false;}
 const bool End=*Mark==TEXT('<');const FName Id(Mark+(End?1:0));for(const auto& V:F.Voices)if(V.Id==Id){At=V.T+(End?V.Len:0);return true;}return false;
}
// Which line of the sheet the scene has reached. False when this scene has no music of its own to say.
static bool Scened(const Cine::FScene& F,float T){
 if(F.Scene!=B.Scene){B.Scene=F.Scene;B.Turn=-1;}
 int32 Best=-1;float BestT=-1e9f;
 for(int32 i=0;i<UE_ARRAY_COUNT(Turns);i++){
  const auto& L=Turns[i];if(L.Scene!=F.Scene)continue;float At=0;const bool Have=When(F,L.At,At);At+=L.Off;
  if(!Have){static TSet<int32> Said;if(!Said.Contains(i)){Said.Add(i);UE_LOG(LogTemp,Warning,TEXT("SCORE scene %d has no %s"),F.Scene,L.At);}continue;}
  if(At<=T&&At>=BestT){Best=i;BestT=At;}
 }
 if(Best<0||Best==B.Turn)return Best>=0;
 B.Turn=Best;const auto& L=Turns[Best];const FString Why=FString::Printf(TEXT("scene %d %s"),L.Scene,L.At);
 B.Hot=L.Volume>1;B.HotAt=Clock()+30; // a cue louder than the picture starts at full strength
 if(!*L.Play){B.Waits=false;Quiet(L.Out,*Why);return true;}
 FBand::FAsk A;A.Name=L.Play;A.Volume=L.Volume;A.In=L.In;A.Out=L.Out;A.From=L.From+FMath::Max(0.f,T-BestT-.05f); // somebody who came late starts where the others are
 if(A.Name==Playing()&&L.From>0)Quiet(L.Out,TEXT("again")); // the same piece from another place
 B.Why=Why;Ask(A,*Why);return true;
}
static bool RollDue=false; // the story has just ended here, and the credits are on their way
static void Played(AField* S,ACampaign* T,ARunner* Me){
 const auto& N=T->Now();const double Now=Clock();const int32 Mark=T->Chapter*100+T->Beat;const bool New=B.Beat!=Mark;if(New){B.Beat=Mark;B.Calm0=Now;}
 const bool Tower=T->Chapter==ChHotel,Hill=T->Chapter==ChPinewood||T->Chapter==ChSkybreak;const FName Lead_=Playing();const bool War=S->Phase==1;
 const FName Fight=Tower?(N.Floor>=8&&N.Floor<12?TEXT("Town"):TEXT("Tower")):Hill?TEXT("Hill"):TEXT("Town"); // past the seventh floor it eases, and the first town's music comes back
 if(T->Veil){Quiet(T->Veil==1?2.5f:3.f,T->Veil==1?TEXT("the crew fell"):TEXT("next chapter"));B.Fought=false;return;}
 // The roof runs backwards from the last second: a climb, the trial, its first half once more, and to its end.
 if(N.Kind==KStand&&T->Left>=0){
  static constexpr float Drop=286.5f,Half=171.8f;const float L=T->Left;const TCHAR* P=L>Drop+Half?TEXT("RoofWait"):TEXT("RoofStand");float At;
  if(L<=Drop)At=Drop-L;else if(L<=Drop+Half)At=Drop+Half-L;else{At=Drop+Half+81-L;while(At<0)At+=63;} // the last sixty-three seconds of the climb go round until it is time
  auto D=Lead();const float Is=D&&D->Name==P?float(Now-D->T0):-99;const bool Turned=FMath::Abs(Is-At)>1.2f;
  if(Turned&&!(L>Drop+Half+81&&Is>=0&&Is<79)){ // while there is time the climb goes on from wherever the scene left it
   FBand::FAsk A;A.Name=P;A.Volume=L<60?1.1f:.95f;A.From=At;A.In=Lead_.IsNone()?2.f:.05f;A.Out=Lead_==P?.6f:1.4f;if(Lead_==P)Quiet(.6f,TEXT("roof, again"));Ask(A,TEXT("roof"));}
  B.Fought=false;return;
 }
 if(N.Kind==KEnd){RollDue=true;return;} // a second later the match is gone: the credits have their music from Roll, on the title screen
 // A boss has one piece for as long as he stands, and its last chord as he falls.
 const FName Boss=Hill?TEXT("Giant"):TEXT("Patient");const bool Chief=IsValid(S->Chief)&&S->Chief->Health>0;
 if(Chief){B.Fought=true;FBand::FAsk A;A.Name=Boss;A.In=.05f;A.Out=.3f;A.Bar=true;A.From=Lead_==Boss?0:Boss==TEXT("Patient")?8:0;Ask(A,TEXT("boss"));return;}
 if(Lead_==Boss){if(N.Kind==KBoss&&!B.Fought&&Now-B.Calm0<10)return;B.Fought=false;Quiet(1,TEXT("boss down"),true);B.QuietAt=Now;return;} // he may be a moment late on the field
 if(N.Kind==KBoss&&!B.Fought&&Now-B.QuietAt<15)return; // his last chord is not run over by what he leaves behind
 if(War){
  // Not at the bell but when the first of them is close, and never for the last three: they are worse in silence.
  const bool Few=S->HordeRemaining<=3&&B.Near==0;if(!B.Fought&&B.Near<2&&B.Heat<.12f&&N.Kind!=KEscort&&Lead_!=Fight){if(!Lead_.IsNone()&&Now-B.Calm0>6)Quiet(6,TEXT("wave begins"));return;}
  if(S->HordeRemaining<=3&&B.Fought&&Lead_!=Fight&&B.Near<3)return; // and once they have been left in silence they keep it
  if(Few&&Now-B.HotAt>12){if(Lead_==Fight)Quiet(5,TEXT("the last few"));return;}
  B.Fought=true;FBand::FAsk A;A.Name=Fight;A.Volume=.95f;A.In=.6f;A.Out=2;A.Bar=true;Ask(A,TEXT("fight"));return;
 }
 if(B.Fought){B.Fought=false;B.Hot=false;B.QuietAt=Now;if(Lead_==Fight)Quiet(1,TEXT("cleared"),true);return;}
 // Afterwards: breath and rain first. Then one quiet piece, twice at most, and silence again.
 if(N.Kind==KRest||N.Kind==KReach||N.Kind==KUse){
  if(B.Near>=2&&N.Kind!=KRest){FBand::FAsk A;A.Name=Fight;A.Volume=.7f;A.In=2;A.Bar=true;Ask(A,TEXT("they follow"));B.QuietAt=Now;return;}
  if(Lead_==Fight&&B.Near==0){if(Now-B.Calm0>5)Quiet(5,TEXT("nobody near"));return;}
  static const FName Rests[]={TEXT("TownCalm"),TEXT("RestLonely"),TEXT("RestDark"),TEXT("RestLonely"),TEXT("RestHotel")};const FName Rest=T->Families?FName(TEXT("Duty")):Rests[FMath::Min<int32>(T->Chapter,4)];
  const double Since=Now-FMath::Max(B.QuietAt,B.Calm0);
  if(Lead_.IsNone()&&N.Kind==KRest&&Since>14&&Since<20){FBand::FAsk A;A.Name=Rest;A.Volume=.6f;A.In=5;Ask(A,TEXT("quiet"));}
  else if(Lead_==Rest&&Since>95)Quiet(9,TEXT("said enough"));
 }else if(!Lead_.IsNone()&&N.Kind==KRide&&Now-B.Calm0>20)Quiet(6,TEXT("ride"));
}
void Step(AField* S,ARunner* Me,float D){
 if(!S||!Me||!S->GetWorld()||S->GetWorld()->GetNetMode()==NM_DedicatedServer)return;auto T=S->Tale.Get();const Cine::FScene* F=ACinema::Sheet(Me);if((!T||S->Chapter<0)&&!F){Hush();return;} // a scene has its music without a campaign round it too: films and tests start one alone
 if(B.World.Get()!=S->GetWorld()){B.Decks.Reset();Hush();B.World=S->GetWorld();}
 B.Seen=FPlatformTime::Seconds();
 // The menu takes the match away without a word to us, so somebody has to notice that nobody asks for music any more.
 if(!B.Watch.IsValid())B.Watch=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float){
  if(!B.Decks.Num()&&B.Room>=1)return true;const auto W=B.World.Get();if(!W){B.Decks.Reset();B.Room=1;return true;}if(!W->IsPaused()&&FPlatformTime::Seconds()-B.Seen>1.5)Hush();return true;}),.5f);
 D=FMath::Min(D,.1f);Look(S,Me,D);
 const float At=F?ACinema::Clock(Me):-1;bool Talks=false;
 if(F&&At>=0){Scened(*F,At);for(const auto& V:F->Voices)if(At>V.T-.12f&&At<V.T+V.Len){Talks=true;break;}B.Fought=false;B.Beat=-1;}
 else{
  if(B.Scene){ // the scene is over, played or skipped: what may stay stays
   const bool Stay=B.Turn>=0&&Turns[B.Turn].On;B.Scene=0;B.Turn=-1;B.QuietAt=Clock();if(!Stay&&!(T&&T->Veil))Quiet(1.5f,TEXT("scene over"));
   if(auto L=Lead();L&&L->Set)L->Goal=.95f,L->Rate=.3f;
  }
  if(T){Played(S,T,Me);const double W=S->GetWorld()->GetTimeSeconds();Talks=W>=T->SaidAt-.05&&W<T->SaidAt+T->SaidFor;}
 }
 // Room for the voice, and for the big sounds: a blast is louder for the hole it leaves in the music.
 B.Bang=FMath::Max(B.Bang-D*1.1f,FMath::Clamp((Me->Trauma-.45f)*1.6f,0.f,1.f));
 // The phone call is the measure, the owner likes it: music at a quarter under a voice, however large the cue is between the lines.
 const float Under=F&&Lead()?FMath::Min(.5f,.25f/FMath::Max(.25f,Lead()->Goal)):.5f,Duck=(Talks?Under:1.f)*(1-.4f*B.Bang);B.Duck=FMath::FInterpConstantTo(B.Duck,Duck,D,Duck<B.Duck?3.5f:F?.35f:.8f);
 Mix(Me->MusicLevel/55.f*.62f,D);
 // The game's own dread steps back while a piece with drums plays, and is all there is when nothing does.
 auto L=Lead();const float Room=F?0.f:!L||L->Level<.05f?1.f:L->Set||L->Name==TEXT("RoofStand")?.15f:.45f;B.Room=FMath::FInterpConstantTo(B.Room,Room,D,F?2.f:.6f);
 if(Told()&&(B.Say-=D)<=0){B.Say=4;FString All;for(const auto& K:B.Decks)for(const auto& V:K.V)if(V.Begun)All+=FString::Printf(TEXT(" %s%s %.2f"),V.T->Name,V.Dumb?TEXT("(unheard)"):TEXT(""),K.Level*FMath::Sin(V.V*HALF_PI));
  UE_LOG(LogTemp,Display,TEXT("SCORE %7.2f now%s | chapter %d beat %d kind %d scene %d at %.1f | heat %.2f near %d far %d low %.2f duck %.2f beds %.2f"),Clock(),All.IsEmpty()?TEXT(" silence"):*All,T?int32(T->Chapter):-1,T?int32(T->Beat):-1,T?int32(T->Now().Kind):-1,F?F->Scene:0,At,B.Heat,B.Near,B.Far,B.Low,B.Duck,B.Room);}
}
// ---- what the town itself sounds like while people talk. The rain, the tunnel air and the match's own music are made for running and shooting; under a
// quiet voice they are as loud as the voice. In a scene the air stays, far back, the match's music and the crowd go, and where a scene wants silence there is silence.
// Their owners set these volumes every frame, so this comes after everybody has had their turn, and gives back what it took.
struct FStill {uint8 Scene;const TCHAR *From,*To;};
static const FStill Stills[]={{SPhone,TEXT("!phone_dead"),TEXT("s08_17")},{SSegal,TEXT("!s24_four"),TEXT("s24_05")},{SLastLight,TEXT("!s25_black"),TEXT("!title")}};
static void Settle(UWorld* W,AField* S,const Cine::FScene* F,float T,float D,bool Still=false){
 struct FTook {float Base,Put;};static TMap<TWeakObjectPtr<UAudioComponent>,FTook> Took;static float K=1;static TWeakObjectPtr<UWorld> Was;if(Was.Get()!=W){Was=W;Took.Reset();K=Still?0:1;}
 float Goal=Still?0:F?.22f:1.f;if(F)for(const auto& Q:Stills){float A,E;if(Q.Scene==F->Scene&&When(*F,Q.From,A)&&When(*F,Q.To,E)&&T>=A&&T<E)Goal=0;}
 K=FMath::FInterpConstantTo(K,Goal,D,Goal<=0?6.f:Goal<K?1.4f:.5f);if(!F&&!Still&&K>=1){for(auto& Q:Took)if(auto C=Q.Key.Get();C&&FMath::IsNearlyEqual(C->VolumeMultiplier,Q.Value.Put,1e-4f))C->SetVolumeMultiplier(Q.Value.Base);Took.Reset();return;}
 for(TObjectIterator<UAudioComponent> I;I;++I){ // Horde: the crowd out there is an effect, not a bed, and it was as loud as a phone call
  auto C=*I;if(C->GetWorld()!=W||!C->IsPlaying())continue;const bool Horde=C->Sound&&(C->Sound->GetFName()==TEXT("HordeFar")||C->Sound->GetFName()==TEXT("HordeNear"));if(!Horde&&C->SoundClassOverride!=Lit::ScoreClass())continue;bool Mine=false;for(const auto& Q:B.Decks)for(const auto& V:Q.V)Mine|=V.C.Get()==C;if(Mine)continue;
  auto& Q=Took.FindOrAdd(C,FTook{C->VolumeMultiplier,-1});if(!FMath::IsNearlyEqual(C->VolumeMultiplier,Q.Put,1e-4f))Q.Base=C->VolumeMultiplier; // its owner has spoken since
  Q.Put=FMath::Max(.0001f,Q.Base*(C==S->ScoreMusic||(Horde&&!(F&&F->Scene==SLastLight))?FMath::Min(K,K<1?FMath::Max(0.f,(K-.22f)/.78f):1.f):K));C->SetVolumeMultiplier(Q.Put);
 }
}
// The credits roll on the title screen, where the menu has a theme of its own. That one keeps still, and the families' tune is played once, from its first
// note to its last: it rings out as the last words come to rest (the page takes about 146 seconds, its last words rest at 138, where the piece has its last note). True while this is so.
static bool Roll(UWorld* W,AField* S,ARunner* Me,float D){
 static TWeakObjectPtr<UWorld> In;static bool Rolls=false;const bool Page=S->District<0&&Me->Menu==Lit::CreditsMenu;
 if(!Page){
  if(Rolls){ // sent away: it does not break off
   Rolls=false;if(S->District>=0||In.Get()!=W){Hush();return false;}Quiet(1.2f,TEXT("back to the menu"));
  }
  if(S->District<0&&In.Get()==W&&B.World.Get()==W&&B.Decks.Num()){B.Seen=FPlatformTime::Seconds();Mix(Me->MusicLevel/55.f*.62f,D);}
  if(S->District<0&&RollDue&&W->GetTimeSeconds()<4)return true;if(S->District<0)RollDue=false;return false; // the title is up, the credits come in a moment
 }
 RollDue=false;if(!Rolls){Rolls=true;In=W;Hush();B.World=W;B.Duck=1;B.Low=0;FBand::FAsk A;A.Name=TEXT("Home");A.Volume=.95f;A.In=.02f;Ask(A,TEXT("credits"));}
 B.Seen=FPlatformTime::Seconds();Mix(Me->MusicLevel/55.f*.62f,D);
 if(Told()&&(B.Say-=D)<=0){B.Say=4;UE_LOG(LogTemp,Display,TEXT("SCORE %7.2f now %s | credits"),Clock(),Lead()?*Playing().ToString():TEXT("silence"));}
 return true;
}
// The campaign calls Step. A scene started by itself (-Scene= for films and checks) has nobody who does, so it is done from here, and only then.
static FDelayedAutoRegisterHelper Afterwards(EDelayedRegisterRunPhase::EndOfEngineInit,[]{FWorldDelegates::OnWorldPostActorTick.AddLambda([](UWorld* W,ELevelTick,float D){
 if(!W||!W->IsGameWorld()||W->GetNetMode()==NM_DedicatedServer||W->IsPaused())return;const auto PC=W->GetFirstPlayerController();const auto Me=PC?Cast<ARunner>(PC->GetPawn()):nullptr;if(!Me)return;
 static const bool Alone=[]{FString N;return FParse::Value(FCommandLine::Get(),TEXT("Scene="),N);}();
 for(TActorIterator<AField> S(W);S;++S){const bool Credits=Roll(W,*S,Me,FMath::Min(D,.1f));if(Alone&&!Credits&&!S->Tale&&S->District>=0)Step(*S,Me,D);const auto F=ACinema::Sheet(Me);Settle(W,*S,F,F?ACinema::Clock(Me):-1,FMath::Min(D,.1f),Credits);break;}});});
float Beds(){return FPlatformTime::Seconds()-B.Seen>1.5?1.f:B.Room;}

// ---- recordings the scenes ask for. New ones are in Story/Sfx under that very name; the rest are recordings the game already had.
USoundBase* Sfx(const TCHAR* Name){
 static TMap<FName,TWeakObjectPtr<USoundBase>> Known;static TSet<FName> None;const FName Key(Name);if(auto Was=Known.Find(Key))if(Was->IsValid())return Was->Get();if(None.Contains(Key))return nullptr;
 static const TMap<FName,const TCHAR*> Older={
  {TEXT("WindSnow"),TEXT("Maps/Audio/Blizzard")},{TEXT("RainStreet"),TEXT("Maps/Audio/RainNear")},{TEXT("RainRoof"),TEXT("Maps/Audio/RainRoof")},{TEXT("RainBed"),TEXT("Maps/Audio/RainNear")},{TEXT("Thunder"),TEXT("Maps/Audio/Thunder0")},
  {TEXT("SirenFar"),TEXT("Maps/Audio/Siren")},{TEXT("LampBuzz"),TEXT("Maps/Audio/Buzz")},{TEXT("RailHum"),TEXT("Maps/Audio/ElectricHum")},{TEXT("RailArc"),TEXT("Maps/Audio/RailArc")},{TEXT("TrainDeep"),TEXT("Maps/Audio/TrainRumble")},{TEXT("BreakerThrow"),TEXT("Maps/Audio/Breaker")},
  {TEXT("TrainInside"),TEXT("Transit/Audio/RunIn")},{TEXT("TrainAway"),TEXT("Transit/Audio/RunOut")},{TEXT("RailJoint"),TEXT("Transit/Audio/Clack0")},{TEXT("TrainBrake"),TEXT("Transit/Audio/Brake0")},{TEXT("TrainDoors"),TEXT("Transit/Audio/DoorOpen")},
  {TEXT("ShotgunRack"),TEXT("Guns/Audio/Pump0")},{TEXT("HolsterDraw"),TEXT("Guns/Audio/Draw")},{TEXT("TitanRoar"),TEXT("Maps/Audio/BossIn5")},{TEXT("TitanStep"),TEXT("Maps/Audio/MotorStep0")},{TEXT("Radio"),TEXT("Maps/Audio/Radio0")},
  {TEXT("Pump"),TEXT("Guns/Audio/Pump1")},{TEXT("HitMetal"),TEXT("Guns/Audio/HitMetal0")},{TEXT("ZombieAttack"),TEXT("CombatAudio/ZombieAttack0")},{TEXT("ZombieGroan"),TEXT("CombatAudio/ZombieGroan1")}};
 USoundBase* W=nullptr;const auto Try=[&](const FString& Path){if(!W){const FString Leaf=FPaths::GetBaseFilename(Path);W=LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/Night/%s.%s"),*Path,*Leaf),nullptr,LOAD_NoWarn);}};
 Try(FString(TEXT("Story/Sfx/"))+Name);if(auto Else=Older.Find(Key))Try(*Else);if(W)Known.Add(Key,W);else None.Add(Key);return W;
}
}
