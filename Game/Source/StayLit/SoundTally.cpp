// Eight seconds into every town, one line in the log with the sounds that are running and the endless ones among them by name. On the night line
// the same program goes from town to town, so whatever a town leaves behind shows here as a number that grows. Once a town, costs nothing.
#include "Ward.h"
#include "ActiveSound.h"
#include "AudioDevice.h"
#include "AudioThread.h"
#include "Engine/ObjectLibrary.h"
#include "Engine/World.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"
static void Tally(UWorld* W,int32 Town,int32 Stop){
 auto Device=W->GetAudioDeviceRaw();if(!Device)return;
 FAudioThread::RunCommandOnAudioThread([Device,Town,Stop]{
  TMap<FString,int32> Endless;int32 All=0,Loops=0;for(const FActiveSound* A:Device->GetActiveSounds())if(A&&A->GetSound()){All++;if(A->IsLooping()){Loops++;Endless.FindOrAdd(A->GetSound()->GetName())++;}}
  Endless.KeySort([](const FString& A,const FString& B){return A<B;});FString Names;for(const auto& E:Endless)Names+=E.Value>1?FString::Printf(TEXT(" %s x%d"),*E.Key,E.Value):TEXT(" ")+E.Key;
  UE_LOG(LogTemp,Display,TEXT("SOUNDS town %d, stop %d: %d running, %d endless:%s"),Town,Stop,All,Loops,*Names);});
}
// The net under all of it, once a second: an endless sound that was started without anybody to hold it can never be stopped by the one who started it. That was the hive.
// Each is named once, so that the place can be mended. Only the two that made the hive are stopped; anything else goes on, as it may well belong there.
static void Net(UWorld* W){
 auto Device=W->GetAudioDeviceRaw();if(!Device)return;
 FAudioThread::RunCommandOnAudioThread([Device]{
  const auto Known=[](const FActiveSound* A){const FName N=A->GetSound()->GetFName();return N==TEXT("Buzz")||N==TEXT("Howl");};static TSet<FName> Told;TArray<FActiveSound*> Stray;for(FActiveSound* A:Device->GetActiveSounds())if(A&&A->GetSound()&&A->IsLooping()&&!A->GetAudioComponentID()&&!A->IsPreviewSound())Stray.Add(A);
  for(auto A:Stray){if(!Told.Contains(A->GetSound()->GetFName())){Told.Add(A->GetSound()->GetFName());UE_LOG(LogTemp,Warning,TEXT("SOUND %s is endless and nobody holds it%s"),*A->GetSound()->GetName(),Known(A)?TEXT(": stopped"):TEXT(""));}if(Known(A))Device->AddSoundToStop(A);}});
}
#if !UE_BUILD_SHIPPING
// -SoundLoops: every recording of the game that is marked as endless, by name.
static void Marked(){
 auto L=UObjectLibrary::CreateLibrary(USoundWave::StaticClass(),false,false);L->AddToRoot();L->LoadAssetsFromPath(TEXT("/Game/Night"));TArray<USoundWave*> All;L->GetObjects(All);TArray<FString> Names;for(auto S:All)if(S->bLooping)Names.Add(S->GetPathName().RightChop(12));
 Names.Sort();for(const auto& N:Names)UE_LOG(LogTemp,Display,TEXT("LOOPMARK %s"),*N);UE_LOG(LogTemp,Display,TEXT("LOOPMARK done, %d of %d recordings"),Names.Num(),All.Num());L->RemoveFromRoot();
}
#endif
static struct FTally {FTally(){FWorldDelegates::OnWorldPostActorTick.AddLambda([](UWorld* W,ELevelTick,float D){
 static TWeakObjectPtr<UWorld> Last;static int32 Town=-1,Stops=0;static float Wait=0;if(!W||!W->IsGameWorld()||IsRunningDedicatedServer())return;const auto S=W->GetGameState<AField>();if(!S)return;
 if(Last.Get()!=W){Last=W;Town=-1;Stops=0;}
 static float Beat=1;if((Beat-=D)<=0){Beat=1;Net(W);}
#if !UE_BUILD_SHIPPING
 static bool Asked=FParse::Param(FCommandLine::Get(),TEXT("SoundLoops"));if(Asked){Asked=false;Marked();}
#endif
 const int32 Now=S->Constructed==S->District?S->District:-1;
 if(Now!=Town){Town=Now;Wait=Now>=0?8:0;}
 if(Wait>0&&(Wait-=D)<=0)Tally(W,Town,++Stops);});}} OneTally;
