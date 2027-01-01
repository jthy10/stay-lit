#include "LitPrefs.h"
#include "AudioDevice.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Sound/AudioSettings.h"
#include "Sound/SoundClass.h"
#include "UObject/StrongObjectPtr.h"
namespace Lit {
struct FActRow {const TCHAR *Id,*Name;FKey Default;};
static const TArray<FActRow>& Table(){
 static const TArray<FActRow> T={
  {TEXT("Forward"),TEXT("Move forward"),EKeys::W},{TEXT("Backward"),TEXT("Move back"),EKeys::S},{TEXT("Left"),TEXT("Move left"),EKeys::A},{TEXT("Right"),TEXT("Move right"),EKeys::D},
  {TEXT("Sprint"),TEXT("Sprint"),EKeys::LeftShift},{TEXT("Crouch"),TEXT("Crouch"),EKeys::LeftControl},{TEXT("Slide"),TEXT("Slide (while sprinting)"),EKeys::LeftAlt},{TEXT("Jump"),TEXT("Jump"),EKeys::SpaceBar},
  {TEXT("Fire"),TEXT("Fire"),EKeys::LeftMouseButton},{TEXT("Aim"),TEXT("Aim"),EKeys::RightMouseButton},{TEXT("Reload"),TEXT("Reload"),EKeys::R},{TEXT("Torch"),TEXT("Flashlight"),EKeys::F},
  {TEXT("Crate"),TEXT("Supply crate"),EKeys::E},{TEXT("Revive"),TEXT("Revive (hold)"),EKeys::V},{TEXT("CallWave"),TEXT("Start the wave"),EKeys::N},
  {TEXT("Slot1"),TEXT("Pickaxe"),EKeys::One},{TEXT("Slot2"),TEXT("Pistol"),EKeys::Two},{TEXT("Slot3"),TEXT("Shotgun"),EKeys::Three},{TEXT("Slot4"),TEXT("Assault rifle"),EKeys::Four},{TEXT("Slot5"),TEXT("Ray gun"),EKeys::Five}};
 return T;
}
static const TCHAR* Section=TEXT("NightShift");
FPrefs& Prefs(){static FPrefs One;static bool Read=false;if(!Read){Read=true;One.Load();}return One;}
FPrefs::FPrefs(){ResetKeys();}
void FPrefs::ResetKeys(){for(int32 i=0;i<Acts;i++)Keys[i]=Table()[i].Default;}
const TCHAR* ActName(EAct A){return Table()[A].Name;}
void FPrefs::Load(){
 const auto Int=[](const TCHAR* Name,int32& Out,int32 Low,int32 High){GConfig->GetInt(Section,Name,Out,GGameUserSettingsIni);Out=FMath::Clamp(Out,Low,High);};
 Int(TEXT("District"),Map,3,7);
 Look=-1;Int(TEXT("Survivor"),Look,-1,3);if(Look<0){Look=FPlatformTime::Cycles()/7%4;GConfig->SetInt(Section,TEXT("Survivor"),Look,GGameUserSettingsIni);}
 FParse::Value(FCommandLine::Get(),TEXT("Look="),Look);Look=FMath::Clamp(Look,0,3);
 Int(TEXT("Master"),Master,0,100);Int(TEXT("Effects"),Effects,0,100);Int(TEXT("FieldOfView"),Fov,FovLow,FovHigh);
 // Everyone starts from the wider view once. 104 was the old default, and what was saved for anyone who never chose.
 int32 Range=0;GConfig->GetInt(Section,TEXT("FieldOfViewRange"),Range,GGameUserSettingsIni);if(Range<1){Fov=FMath::Max(Fov,130);GConfig->SetInt(Section,TEXT("FieldOfView"),Fov,GGameUserSettingsIni);GConfig->SetInt(Section,TEXT("FieldOfViewRange"),1,GGameUserSettingsIni);}
 Int(TEXT("FrameLimit"),FrameLimit,0,240);Int(TEXT("TextSize"),TextSize,90,130);Int(TEXT("ColorSet"),Colors,0,2);
 GConfig->GetBool(Section,TEXT("VSync"),VSync,GGameUserSettingsIni);GConfig->GetBool(Section,TEXT("MiniMap"),MiniMap,GGameUserSettingsIni);GConfig->GetBool(Section,TEXT("Subtitles"),Subtitles,GGameUserSettingsIni);GConfig->GetBool(Section,TEXT("ReducedMotion"),Calm,GGameUserSettingsIni);GConfig->GetBool(Section,TEXT("CloseWhenHit"),AutoShut,GGameUserSettingsIni);
 for(int32 i=0;i<Acts;i++){FString Name;if(GConfig->GetString(Section,*(FString(TEXT("Key"))+Table()[i].Id),Name,GGameUserSettingsIni)){const FKey K(*Name);if(K.IsValid()&&Bindable(K))Keys[i]=K;}}
 // Slide got its own key in v0.32.1. Whoever already used that key for something else keeps it there, except for crouch, which used to be the slide.
 FString Had;if(!GConfig->GetString(Section,TEXT("KeySlide"),Had,GGameUserSettingsIni)){
  const auto Taken=[&](const FKey& K,int32 But){for(int32 i=0;i<Acts;i++)if(i!=But&&Keys[i]==K)return true;return false;};
  if(Keys[Crouching]==Keys[Gliding])for(const FKey& K:{EKeys::LeftControl,EKeys::C,EKeys::X})if(!Taken(K,Crouching)){Keys[Crouching]=K;break;}
  if(Taken(Keys[Gliding],Gliding))for(const FKey& K:{EKeys::C,EKeys::X,EKeys::Z,EKeys::RightAlt})if(!Taken(K,Gliding)){Keys[Gliding]=K;break;}
 }
}
void FPrefs::Save() const{
 const auto Int=[](const TCHAR* Name,int32 V){GConfig->SetInt(Section,Name,V,GGameUserSettingsIni);};
 Int(TEXT("District"),Map);Int(TEXT("Survivor"),Look);Int(TEXT("Master"),Master);Int(TEXT("Effects"),Effects);Int(TEXT("FieldOfView"),Fov);Int(TEXT("FrameLimit"),FrameLimit);Int(TEXT("TextSize"),TextSize);Int(TEXT("ColorSet"),Colors);
 GConfig->SetBool(Section,TEXT("VSync"),VSync,GGameUserSettingsIni);GConfig->SetBool(Section,TEXT("MiniMap"),MiniMap,GGameUserSettingsIni);GConfig->SetBool(Section,TEXT("Subtitles"),Subtitles,GGameUserSettingsIni);GConfig->SetBool(Section,TEXT("ReducedMotion"),Calm,GGameUserSettingsIni);GConfig->SetBool(Section,TEXT("CloseWhenHit"),AutoShut,GGameUserSettingsIni);
 for(int32 i=0;i<Acts;i++)GConfig->SetString(Section,*(FString(TEXT("Key"))+Table()[i].Id),*Keys[i].ToString(),GGameUserSettingsIni);
 GConfig->Flush(false,GGameUserSettingsIni);
}
void FPrefs::Apply(UWorld* World) const{
 if(auto V=IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync")))if(V->GetInt()!=int32(VSync))V->Set(int32(VSync),ECVF_SetByGameOverride);
 if(GEngine)GEngine->SetMaxFPS(FrameLimit);
 if(World)if(auto Device=World->GetAudioDeviceRaw())Device->SetTransientPrimaryVolume(Master*.01f);
 if(auto All=GetDefault<UAudioSettings>()->GetDefaultSoundClass())All->Properties.Volume=Effects*.01f;
}
USoundClass* ScoreClass(){
 static TStrongObjectPtr<USoundClass> One;
 if(!One.IsValid()){One.Reset(NewObject<USoundClass>(GetTransientPackage(),TEXT("LitScore")));if(GEngine)if(auto Device=GEngine->GetMainAudioDevice())Device->RegisterSoundClass(One.Get());}
 return One.Get();
}
FString KeyName(const FKey& K){
 static const TMap<FName,const TCHAR*> Short={{TEXT("LeftMouseButton"),TEXT("LMB")},{TEXT("RightMouseButton"),TEXT("RMB")},{TEXT("MiddleMouseButton"),TEXT("MMB")},{TEXT("ThumbMouseButton"),TEXT("MOUSE 4")},{TEXT("ThumbMouseButton2"),TEXT("MOUSE 5")},
  {TEXT("LeftShift"),TEXT("SHIFT")},{TEXT("RightShift"),TEXT("R SHIFT")},{TEXT("LeftControl"),TEXT("CTRL")},{TEXT("RightControl"),TEXT("R CTRL")},{TEXT("LeftAlt"),TEXT("ALT")},{TEXT("RightAlt"),TEXT("R ALT")},{TEXT("SpaceBar"),TEXT("SPACE")},{TEXT("CapsLock"),TEXT("CAPS")},{TEXT("BackSpace"),TEXT("BACKSPACE")},
  {TEXT("One"),TEXT("1")},{TEXT("Two"),TEXT("2")},{TEXT("Three"),TEXT("3")},{TEXT("Four"),TEXT("4")},{TEXT("Five"),TEXT("5")},{TEXT("Six"),TEXT("6")},{TEXT("Seven"),TEXT("7")},{TEXT("Eight"),TEXT("8")},{TEXT("Nine"),TEXT("9")},{TEXT("Zero"),TEXT("0")}};
 if(auto Found=Short.Find(K.GetFName()))return *Found;
 return K.GetDisplayName(false).ToString().ToUpper();
}
bool Bindable(const FKey& K){
 return K.IsDigital()&&!K.IsGamepadKey()&&!K.IsTouch()&&K!=EKeys::Escape&&K!=EKeys::F11&&K!=EKeys::Enter&&K!=EKeys::I&&K!=EKeys::LeftCommand&&K!=EKeys::RightCommand&&K!=EKeys::MouseScrollUp&&K!=EKeys::MouseScrollDown&&K!=EKeys::Tilde&&K!=EKeys::AnyKey;
}
void Bind(EAct A,const FKey& K){
 auto& P=Prefs();for(int32 i=0;i<Acts;i++)if(i!=A&&P.Keys[i]==K)P.Keys[i]=P.Keys[A];P.Keys[A]=K;P.Save();
}
}
