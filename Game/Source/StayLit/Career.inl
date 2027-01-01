// Permanent XP, levels and what they unlock. Included by Ward.cpp after Upgrades.inl.
// The player's own game counts and saves it (Saved/Career.txt). The server is only told what to show and
// which pistol was picked, so nothing here may make a survivor plainly stronger.
#include "UI/LitCareer.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"
// ---- starting pistols, picked on the career page. Each has its own model (ARunner::GunLook) and trades one thing for another.
struct FSidearm {const TCHAR* Name;const TCHAR* Note;int32 Level;float Power,Pace;int32 Rounds;float Loud;}; // times the standard damage, time between shots, magazine, times the noise
static const FSidearm SidearmList[]={
 {TEXT("SIG P320"),TEXT("12 rounds. The one everybody starts with."),1,1,1,12,1},
 {TEXT("Marksman"),TEXT("Hits 40% harder. Slower to fire, 10 rounds."),6,1.4f,1.5f,10,1},
 {TEXT("Snap"),TEXT("Fires a third faster, 16 rounds. Hits 28% softer."),12,.72f,.75f,16,1},
 {TEXT("Night watch"),TEXT("Heard from half as far. Hits 12% softer."),18,.88f,1,12,.5f}};
static const FSidearm& SidearmOf(int32 i){return SidearmList[i>=0&&i<int32(UE_ARRAY_COUNT(SidearmList))?i:0];}
static int32 SidearmRounds(int32 Sidearm){return SidearmOf(Sidearm).Rounds;}
static float SidearmPower(const ARunner* P){return P->Tool==2&&!P->Modded(2)?SidearmOf(P->Sidearm).Power:1;}
static float SidearmPace(const ARunner* P){return P->Tool==2&&!P->Modded(2)?SidearmOf(P->Sidearm).Pace:1;}
static float SidearmLoud(const ARunner* P){return P->Tool==2?SidearmOf(P->Sidearm).Loud:1;}
namespace Lit {
void Chime(AActor* Near,int32 Tier);
constexpr int64 CareerStride=800,CareerMost=100000000;
// Level 2 at 800, 10 at 64,800 and 50 at 1,920,800. A kill gives 10, a head shot 30.
int64 CareerNeeds(int32 Level){const int64 N=FMath::Clamp(Level,1,CareerTop)-1;return CareerStride*N*N;}
static int32 LevelAt(int64 Total){int32 L=1;while(L<CareerTop&&Total>=CareerNeeds(L+1))L++;return L;}
// ---- what there is to unlock. The order is saved and sent, so only ever add to the end.
struct FFinish {const TCHAR* Name;int32 Level;FLinearColor Base,Second,Third;float Keep,Gloss;int32 Pattern;}; // Keep: how much of the gun's own picture shows. Pattern: 1 blocks, 2 stripes, 3 streaks
static const FFinish FinishList[]={
 {TEXT("FACTORY"),1,{.05f,.05f,.055f},{},{},1,1,0},
 {TEXT("DESERT TAN"),2,{.20f,.135f,.07f},{},{},.7f,1.15f,0},
 {TEXT("OLIVE DRAB"),5,{.055f,.07f,.026f},{},{},.7f,1.2f,0},
 {TEXT("ARCTIC"),9,{.46f,.50f,.54f},{.24f,.29f,.34f},{.62f,.65f,.67f},.5f,1.05f,1},
 {TEXT("WOODLAND"),15,{.05f,.07f,.028f},{.13f,.09f,.045f},{.012f,.014f,.01f},.6f,1.2f,1},
 {TEXT("BLOOD MOON"),22,{.17f,.008f,.006f},{.03f,.002f,.002f},{.30f,.02f,.012f},.6f,.75f,3},
 {TEXT("HAZARD"),32,{.55f,.27f,.012f},{.012f,.012f,.012f},{},.5f,.95f,2},
 {TEXT("LAST LIGHT"),45,{.52f,.30f,.07f},{.75f,.50f,.16f},{.33f,.17f,.03f},.9f,.55f,3}};
static const TArray<FUnlock>& CareerList(ECareerPick P){
 static const TArray<FUnlock> All[CareerPicks]={
  []{TArray<FUnlock> A;for(const auto& F:FinishList){FUnlock U;U.Name=F.Name;U.Level=F.Level;U.Tone=F.Base;U.Second=F.Pattern?F.Second:F.Base;A.Add(U);}return A;}(),
  []{TArray<FUnlock> A;const auto Add=[&](const TCHAR* Name,int32 Level,const TCHAR* Feat=nullptr){FUnlock U;U.Name=Name;U.Level=Level;if(Feat){U.Feat=Feat;const int32 i=FeatIndex(U.Feat);if(Feats().IsValidIndex(i))U.Line=Feats()[i].Name;}A.Add(U);};
   Add(TEXT("NEW ARRIVAL"),1);Add(TEXT("NIGHT SHIFT"),4);Add(TEXT("STREETWISE"),8);Add(TEXT("HARD CASE"),14);Add(TEXT("STREET SWEEPER"),20);Add(TEXT("GRAVEDIGGER"),28);Add(TEXT("OLD GUARD"),38);Add(TEXT("STAYED LIT"),50);
   Add(TEXT("SHARPSHOOTER"),1,TEXT("heads500"));Add(TEXT("GIANT KILLER"),1,TEXT("brute25"));Add(TEXT("MEDIC"),1,TEXT("revive25"));Add(TEXT("INSOMNIAC"),1,TEXT("nightmare10"));Add(TEXT("END OF THE LINE"),1,TEXT("lastline"));return A;}(),
  []{TArray<FUnlock> A;for(const auto& S:SidearmList){FUnlock U;U.Name=FString(S.Name).ToUpper();U.Line=S.Note;U.Level=S.Level;A.Add(U);}return A;}()};
 return All[FMath::Clamp(int32(P),0,CareerPicks-1)];
}
int32 CareerCount(ECareerPick P){return CareerList(P).Num();}
const FUnlock& CareerItem(ECareerPick P,int32 i){const auto& A=CareerList(P);return A[FMath::Clamp(i,0,A.Num()-1)];}
// The server cannot see achievements, so it only checks the level.
static bool LevelOpens(ECareerPick P,int32 i,int32 Level){return i>=0&&i<CareerCount(P)&&Level>=CareerItem(P,i).Level;}
// ---- the save file: a first line, then a name and a number on each line
struct FCareerBook {
 FString Path;bool Paper=false,Started=false,Dirty=false,Changed=false;double SaveAt=0;int64 Total=0;int32 Picks[CareerPicks]={};
 static const TCHAR* Head(){return TEXT("STAY LIT CAREER 1");}
 static bool Read(const FString& File,int64& Xp,int32 (&Pick)[CareerPicks],bool& Start){
  TArray<FString> Lines;if(!FPaths::FileExists(File)||!FFileHelper::LoadFileToStringArray(Lines,*File)||Lines.IsEmpty()||Lines[0].TrimStartAndEnd()!=Head())return false;
  static const TCHAR* Keys[]={TEXT("finish"),TEXT("title"),TEXT("pistol")};bool Counted=false;
  for(int32 i=1;i<Lines.Num();i++){
   TArray<FString> V;Lines[i].ParseIntoArrayWS(V);if(V.Num()!=2||V[1].Len()>12||!V[1].IsNumeric())continue;const int64 N=FCString::Atoi64(*V[1]);if(N<0)continue;
   if(V[0]==TEXT("xp")){Xp=FMath::Max(Xp,FMath::Min(N,CareerMost));Counted=true;}else if(V[0]==TEXT("started"))Start|=N!=0;
   else for(int32 k=0;k<CareerPicks;k++)if(V[0]==Keys[k]&&N<CareerCount(ECareerPick(k)))Pick[k]=int32(N);
  }
  return Counted;
 }
 void Load(){if(Paper&&!Read(Path,Total,Picks,Started))Read(Path+TEXT(".bak"),Total,Picks,Started);}
 void Touch(double Wait){const double At=FPlatformTime::Seconds()+Wait;SaveAt=Dirty?FMath::Min(SaveAt,At):At;Dirty=true;}
 void Save(){
  if(!Dirty)return;Dirty=false;if(!Paper)return;
  // Two games can be open on one computer. The higher total stands.
  int32 Theirs[CareerPicks]={};for(int32 k=0;k<CareerPicks;k++)Theirs[k]=Picks[k];
  int64 Unread=0;bool Ever=false;const bool Held=AccountHolds(),Sound=Held?Read(Path,Unread,Theirs,Ever):Read(Path,Total,Theirs,Started);if(!Changed&&!Held) // with an account this file is only a copy
   for(int32 k=0;k<CareerPicks;k++)Picks[k]=Theirs[k];
  FString Out=FString(Head())+LINE_TERMINATOR+FString::Printf(TEXT("xp %lld"),Total)+LINE_TERMINATOR+FString::Printf(TEXT("started %d"),int32(Started))+LINE_TERMINATOR
   +FString::Printf(TEXT("finish %d"),Picks[0])+LINE_TERMINATOR+FString::Printf(TEXT("title %d"),Picks[1])+LINE_TERMINATOR+FString::Printf(TEXT("pistol %d"),Picks[2])+LINE_TERMINATOR;
  const FString Temp=Path+FString::Printf(TEXT(".%u.tmp"),FPlatformProcess::GetCurrentProcessId());auto& Files=IFileManager::Get();
  if(!FFileHelper::SaveStringToFile(Out,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)){UE_LOG(LogTemp,Warning,TEXT("CAREER could not be saved"));Touch(15);return;}
  if(Sound)Files.Copy(*(Path+TEXT(".bak")),*Path,true); // a broken file never replaces a good copy
  if(!Files.Move(*Path,*Temp,true)){UE_LOG(LogTemp,Warning,TEXT("CAREER could not be saved"));Files.Delete(*Temp,false,true,true);Touch(15);}
  else Changed=false;
 }
};
static FCareerBook& Career(){
 static FCareerBook B=[]{FCareerBook N;N.Path=FPaths::ProjectSavedDir()/TEXT("Career.txt");N.Paper=!IsRunningDedicatedServer()&&!Night::Hosting()&&OwnSave(FCommandLine::Get());N.Load();
  // What was earned before levels existed counts once.
  if(!N.Started){N.Started=true;N.Total=FMath::Min(CareerMost,N.Total+int64(FeatScore())*10);N.Touch(1);UE_LOG(LogTemp,Display,TEXT("CAREER starts at %lld"),N.Total);}return N;}();
 return B;
}
// ---- one match, as this game sees it
struct FCareerMatch {TWeakObjectPtr<const AField> In;int32 Phase=-1,Wave=0,From=1;int64 Gained=0;double Rose=-99;};
static FCareerMatch& Run(){static FCareerMatch M;return M;}
int64 CareerTotal(){return Career().Total;}
int32 CareerLevel(){return LevelAt(Career().Total);}
float CareerPart(){const int32 L=CareerLevel();if(L>=CareerTop)return 1;const int64 A=CareerNeeds(L);return float(double(Career().Total-A)/double(CareerNeeds(L+1)-A));}
int64 CareerGained(){return Run().Gained;}
bool CareerOpen(ECareerPick P,int32 i){if(!LevelOpens(P,i,CareerLevel()))return false;const FName F=CareerItem(P,i).Feat;return F.IsNone()||FeatDone(FeatIndex(F));}
int32 CareerChosen(ECareerPick P){const int32 i=Career().Picks[P];return CareerOpen(P,i)?i:0;}
void CareerChoose(ECareerPick P,int32 i){if(!CareerOpen(P,i))return;auto& B=Career();if(B.Picks[P]==i)return;B.Picks[P]=i;B.Changed=true;B.Touch(1);}
FString CareerNext(){
 const int32 L=CareerLevel();int32 Best=CareerTop+1;for(int32 k=0;k<CareerPicks;k++)for(const auto& U:CareerList(ECareerPick(k)))if(U.Level>L)Best=FMath::Min(Best,U.Level);
 if(Best>CareerTop)return FString();FString Out;for(int32 k=0;k<CareerPicks;k++)for(const auto& U:CareerList(ECareerPick(k)))if(U.Level==Best)Out+=(Out.IsEmpty()?TEXT(""):TEXT(", "))+U.Name;
 return FString::Printf(TEXT("Level %d: %s"),Best,*Out);
}
TArray<FString> CareerNews(){TArray<FString> Out;const int32 L=CareerLevel();for(int32 k=0;k<CareerPicks;k++)for(const auto& U:CareerList(ECareerPick(k)))if(U.Level>Run().From&&U.Level<=L)Out.Add(U.Name);return Out;}
FString CareerBadge(const ARunner* P){return P?FString::Printf(TEXT("LV %d  %s"),P->Level,*CareerItem(Titles,P->Title).Name):FString();}
// ---- finishes. The guns' own colour picture is drawn over a new base, so wear and markings still show. Needs a
// screen, so it only happens where there is one. The scans fix which parts are metal; that part stays as it was.
static UTexture* Repaint(UObject* World,UTexture* Own,int32 Which){
 static TMap<TPair<FName,int32>,TStrongObjectPtr<UTextureRenderTarget2D>> Made;auto Flat=Cast<UTexture2D>(Own);if(!Flat||!Flat->GetResource())return Own;
 auto& Slot=Made.FindOrAdd({Flat->GetFName(),Which});if(Slot.IsValid())return Slot.Get();
 const auto& F=FinishList[Which];constexpr int32 Side=1024;Flat->SetForceMipLevelsToBeResident(20);Flat->WaitForStreaming();
 auto To=NewObject<UTextureRenderTarget2D>(GetTransientPackage());To->RenderTargetFormat=RTF_RGBA8_SRGB;To->ClearColor=F.Base;To->TargetGamma=1;To->InitAutoFormat(Side,Side);To->UpdateResourceImmediate(true);
 UCanvas* C=nullptr;FVector2D Size;FDrawToRenderTargetContext Draw;UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(World,To,C,Size,Draw);
 if(C){
  FRandomStream R(977+Which*31);const auto Patch=[&](FVector2D At,FVector2D S,const FLinearColor& Q,float Turn=0){FCanvasTileItem T(At,S,Q.CopyWithNewOpacity(1));T.BlendMode=SE_BLEND_Opaque;T.Rotation=FRotator(0,Turn,0);T.PivotPoint=FVector2D(.5,.5);C->DrawItem(T);};
  if(F.Pattern==1)for(int32 i=0;i<240;i++){ // clumps of square blocks
   FVector2D P(R.RandHelper(64)*16,R.RandHelper(64)*16);const auto& Q=i%5<3?F.Second:F.Third;for(int32 k=0;k<5;k++){Patch(P,FVector2D((1+R.RandHelper(4))*16,(1+R.RandHelper(2))*16),Q);P+=FVector2D((R.RandHelper(5)-2)*16,(R.RandHelper(3)-1)*16);}}
  else if(F.Pattern==2)for(int32 i=-12;i<26;i++)Patch(FVector2D(i*80-600,Side*.5-20),FVector2D(1600,40),F.Second,45);
  else if(F.Pattern==3)for(int32 i=0;i<320;i++)Patch(FVector2D(R.FRandRange(-80,Side),R.FRandRange(0,Side)),FVector2D(R.FRandRange(30,220),R.FRandRange(1,7)),i%3?F.Second:F.Third,R.FRandRange(-14,14));
  FCanvasTileItem Top(FVector2D::ZeroVector,Flat->GetResource(),Size,FLinearColor(F.Keep,F.Keep,F.Keep,1));Top.BlendMode=SE_BLEND_Additive;C->DrawItem(Top);
 }
 UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(World,Draw);Slot=TStrongObjectPtr<UTextureRenderTarget2D>(To);return To;
}
static void Wear(UObject* World,UMeshComponent* Gun,int32 Which){
 Which=FMath::Clamp(Which,0,int32(UE_ARRAY_COUNT(FinishList))-1);
 for(int32 i=0;i<Gun->GetNumMaterials();i++){
  auto M=Gun->GetMaterial(i);if(!M)continue;auto Mine=Cast<UMaterialInstanceDynamic>(M);UMaterialInterface* Bare=Mine?Mine->Parent.Get():M;const FString Name=Bare?Bare->GetName():FString();
  if(!Name.StartsWith(TEXT("M_Pistol"))&&Name!=TEXT("M_Rifle")&&Name!=TEXT("M_Shotgun")&&Name!=TEXT("M_RayGun"))continue; // not gloves, lens or shells
  if(!Which&&!Mine)continue;UTexture* Own=nullptr;if(!Bare->GetTextureParameterValue(FMaterialParameterInfo(TEXT("Color")),Own)||!Own)continue;
  if(!Mine)Mine=Gun->CreateDynamicMaterialInstance(i);if(!Mine)continue;
  Mine->SetTextureParameterValue(TEXT("Color"),Which?Repaint(World,Own,Which):Own);Mine->SetScalarParameterValue(TEXT("Gloss"),FinishList[Which].Gloss);
 }
}
}
void ARunner::TakeSidearm(){
 Sidearm=NextSidearm;const int32 Most=Holds(2);if(Rounds.IsValidIndex(2))Rounds[2]=Most;if(Tool==2)Clip=Most;
}
void ARunner::SetCareer_Implementation(int32 InLevel,uint8 InTitle,uint8 InWrap,uint8 InSidearm){
 using namespace Lit;Level=FMath::Clamp(InLevel,1,CareerTop);
 Title=LevelOpens(Titles,InTitle,Level)?InTitle:0;Wrap=LevelOpens(Finishes,InWrap,Level)?InWrap:0;NextSidearm=LevelOpens(Pistols,InSidearm,Level)?InSidearm:0;
 // A new pistol comes with the next match. The first message after arriving counts at once, if nothing was fired.
 const auto S=GetWorld()->GetGameState<AField>();
 if(Shots==0&&ReloadTime<=0&&NextSidearm!=Sidearm&&(!SidearmSet||(S&&(S->District<0||S->Wave==0))))TakeSidearm();SidearmSet=true;
}
void ARunner::CareerGain(int32 Amount){
 using namespace Lit;if(Amount<=0||!Ours()||Hosting())return;
 auto& B=Career();auto& M=Run();const int32 Was=LevelAt(B.Total);B.Total=FMath::Min(CareerMost,B.Total+Amount);M.Gained+=Amount;B.Touch(15);
 if(const int32 New=LevelAt(B.Total);New>Was){
  B.Touch(1);M.Rose=FPlatformTime::Seconds();Book().Say(FString::Printf(TEXT("LEVEL %d"),New),3);Chime(this,New%10?1:3);CareerAt=0;UE_LOG(LogTemp,Display,TEXT("CAREER level %d at %lld"),New,B.Total);}
}
static void CareerTest(ARunner* P);static void AccountFrame(ARunner* P); // AccountBooks.inl
void ARunner::CareerStep(float D){
 using namespace Lit;if(Hosting())return;const bool Mine=Ours();
 if(FApp::CanEverRender()){
  USceneComponent* Gun=Mine?static_cast<USceneComponent*>(Arms.Get()):Carry.Get();const int32 Want=Mine?CareerChosen(Finishes):int32(Wrap);
  if(Gun&&(WornOn!=Gun||Worn!=Want)){
   WornOn=Gun;Worn=Want;if(auto Solid=Cast<UMeshComponent>(Gun))Wear(this,Solid,Want);TArray<USceneComponent*> Pieces;Gun->GetChildrenComponents(true,Pieces);for(auto C:Pieces)if(auto Solid=Cast<UMeshComponent>(C))Wear(this,Solid,Want);}
 }
 if(!Mine||!GetController())return;AccountFrame(this);
 auto& B=Career();auto& M=Run();const auto S=GetWorld()->GetGameState<AField>();
 // Tell the server until it shows the same thing.
 if((CareerAt-=D)<=0){CareerAt=1;const int32 L=CareerLevel(),T=CareerChosen(Titles),W=CareerChosen(Finishes),G=CareerChosen(Pistols);if(Level!=L||Title!=T||Wrap!=W||SentSidearm!=G){SentSidearm=G;SetCareer(L,uint8(T),uint8(W),uint8(G));}}
 if(S&&S->District>=0&&!S->Stage){
  if(M.In!=S||S->Wave<M.Wave){M=FCareerMatch();M.In=S;M.From=CareerLevel();}
  // A wave counts when this game watched it end. Whoever joins in the break, or loses, saw no such thing.
  else if(M.Phase==1&&M.Wave==S->Wave&&S->Wave>0&&(S->Phase==0||S->Phase==2))CareerGain(50+10*S->Wave);
  M.Wave=S->Wave;
  if(S->Phase>=3&&M.Phase<3)B.Touch(0);M.Phase=S->Phase;
 }
 if(B.Dirty&&FPlatformTime::Seconds()>B.SaveAt)B.Save();
 if(S&&S->District>=0&&HasAuthority()&&GetNetMode()==NM_Standalone&&GetWorld()->GetTimeSeconds()>4)if(static const bool Test=FParse::Param(FCommandLine::Get(),TEXT("CareerTest"));Test)CareerTest(this);
}
static void CareerSave(const ARunner* P){if(P->Ours()&&!Hosting())Lit::Career().Save();}
// A slim bar under the match XP, at the bottom left. It lights up for a moment after a new level.
template<class FT,class FC,class FR> static void DrawCareerHud(ARunner* P,AField* S,float W,float H,float F,const FT& Text,const FC& Centered,const FR& Rect){
 const float New=FMath::Clamp(1-float(FPlatformTime::Seconds()-Lit::Run().Rose-3)/1.5f,0.f,1.f);const FLinearColor C=Lit::Mix(FLinearColor(1,.86f,.22f,.8f),FLinearColor::White,New);
 Text(FString::Printf(TEXT("LV %d"),Lit::CareerLevel()),.148f,.936f,1.04f,C);
 Rect(.033f,.9605f,.142f,.0036f,FLinearColor(.02f,.02f,.02f,.72f));Rect(.033f,.9605f,.142f*Lit::CareerPart(),.0036f,C);
}
// -CareerTest: checks the rules on books of its own. The save checks need a -userdir.
static void CareerTest(ARunner* P){
 using namespace Lit;static bool Ran=false;if(Ran)return;Ran=true;int32 Bad=0;
 const auto Check=[&](const TCHAR* What,bool Ok){Bad+=!Ok;UE_LOG(LogTemp,Display,TEXT("CAREER %s %s"),Ok?TEXT("PASS"):TEXT("FAIL"),What);};
 bool Rising=true,Edges=true;for(int32 L=2;L<=CareerTop;L++){Rising&=CareerNeeds(L)>CareerNeeds(L-1);if(L>2)Rising&=CareerNeeds(L)-CareerNeeds(L-1)>CareerNeeds(L-1)-CareerNeeds(L-2);Edges&=LevelAt(CareerNeeds(L))==L&&LevelAt(CareerNeeds(L)-1)==L-1;}
 Check(TEXT("each level takes more than the last"),Rising);Check(TEXT("levels start where they should"),Edges);Check(TEXT("level stops at 50"),LevelAt(CareerMost)==CareerTop&&LevelAt(0)==1);
 Check(TEXT("8 finishes, 13 titles, 4 pistols"),CareerCount(Finishes)==8&&CareerCount(Titles)==13&&CareerCount(Pistols)==4);
 bool Real=true;for(int32 i=0;i<CareerCount(Titles);i++){const FName F=CareerItem(Titles,i).Feat;Real&=F.IsNone()||FeatIndex(F)>=0;}Check(TEXT("title achievements exist"),Real);
 // gain, through the real path
 {auto& B=Career();const int64 Was=B.Total;const int32 L=CareerLevel();const int32 More=int32(FMath::Max<int64>(10,CareerNeeds(FMath::Min(L+1,CareerTop))-Was));P->Award_Implementation(More,0,0);
  Check(TEXT("an award counts in full"),B.Total==Was+More);Check(TEXT("it brings a level"),CareerLevel()==FMath::Min(L+1,CareerTop));Check(TEXT("nothing for zero or less"),(P->CareerGain(0),P->CareerGain(-50),B.Total==Was+More));}
 // which runs may write
 Check(TEXT("a player's own game saves"),OwnSave(TEXT("StayLit")));Check(TEXT("a plain test run does not"),!OwnSave(TEXT("StayLit -LitTest"))&&!OwnSave(TEXT("StayLit -LitSoak"))&&!OwnSave(TEXT("StayLit -LitRun=\"9:quit\"")));Check(TEXT("a career test without a folder does not"),!OwnSave(TEXT("StayLit -CareerTest"))&&OwnSave(TEXT("StayLit -CareerTest -userdir=C:/x")));
 // the file
 if(Career().Paper){
  auto& Files=IFileManager::Get();const FString Path=FPaths::ProjectSavedDir()/TEXT("CareerTest.txt");const auto Clean=[&]{Files.Delete(*Path,false,true,true);Files.Delete(*(Path+TEXT(".bak")),false,true,true);};Clean();
  const auto Open=[&]{FCareerBook B;B.Path=Path;B.Paper=true;B.Load();return B;};
  {auto B=Open();B.Total=5000;B.Started=true;B.Picks[Finishes]=2;B.Changed=true;B.Touch(0);B.Save();}
  {auto B=Open();Check(TEXT("saved and read back"),B.Total==5000&&B.Started&&B.Picks[Finishes]==2);B.Total=4000;B.Touch(0);B.Save();}
  {auto B=Open();Check(TEXT("a lower total never wins"),B.Total==5000);}
  {FFileHelper::SaveStringToFile(FString(FCareerBook::Head())+TEXT("\nfinish x\n???\nxp 6000\ntitle 999\npistol -3\n"),*Path);auto B=Open();Check(TEXT("bad lines cost only themselves"),B.Total==6000&&B.Picks[Titles]==0&&B.Picks[Pistols]==0&&B.Picks[Finishes]==0);}
  {FFileHelper::SaveStringToFile(TEXT("rubbish"),*Path);auto B=Open();Check(TEXT("a broken file falls back to the copy"),B.Total==5000);}
  {FCareerBook B;B.Path=Path;B.Paper=false;Clean();B.Total=9;B.Touch(0);B.Save();Check(TEXT("nothing is written without leave"),!FPaths::FileExists(Path));}
  Clean();
 }else Check(TEXT("save checks need -userdir"),false);
 // the server
 {const int32 Life=P->Life,Shots=P->Shots,L=P->Level;const uint8 T=P->Title,W=P->Wrap,G=P->Sidearm,N=P->NextSidearm;P->Shots=1;
  P->SetCareer_Implementation(9999,255,255,255);Check(TEXT("the server limits every value"),P->Level==CareerTop&&!P->Title&&!P->Wrap&&!P->NextSidearm);
  P->SetCareer_Implementation(-5,3,7,3);Check(TEXT("and what a level has not opened"),P->Level==1&&!P->Title&&!P->Wrap&&!P->NextSidearm);
  P->Tool=2;P->Clip=1;P->SetCareer_Implementation(50,7,7,2);Check(TEXT("no fresh magazine in the middle of a match"),P->Clip==1&&P->Sidearm==G&&P->NextSidearm==2&&P->Wrap==7&&P->Title==7);
  P->TakeSidearm();Check(TEXT("the pistol changes with the next match"),P->Sidearm==2&&P->Clip==SidearmRounds(2));
  P->Level=L;P->Title=T;P->Wrap=W;P->NextSidearm=G;P->TakeSidearm();P->NextSidearm=N;P->Shots=Shots;P->Life=Life;}
 const auto& A=SidearmList;Check(TEXT("magazines"),SidearmRounds(0)==12&&SidearmRounds(1)==10&&SidearmRounds(2)==16&&SidearmRounds(99)==12);
 bool Fair=true;for(int32 i=1;i<int32(UE_ARRAY_COUNT(A));i++){const float Speed=A[i].Power/A[i].Pace;Fair&=Speed<=1.001f&&(A[i].Power<1||A[i].Pace>1);}Check(TEXT("no pistol is plainly better"),Fair);
 UE_LOG(LogTemp,Display,TEXT("CAREER TEST done, %d failed"),Bad);
}
