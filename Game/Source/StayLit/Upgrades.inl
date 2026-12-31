// Perks, gun upgrades and drops. Included by Ward.cpp after BossWave.inl. Perk bits and note kinds are in Infected.h.
// Prices are in ListPrice() in Ward.cpp. The bits of Perks above the first eight count second winds already used.
#include "Drops.h"
static float Quick(const ARunner* P){static const float K[]={1,1.12f,1.14f,1.16f,1.18f,1.20f};return ByRank(PerkRank(P,2),K)*(1+.03f*BoonOf(P,BoonAdrenaline)*FMath::Min(5,P->Streak/5));}
// What one survivor's damage is multiplied by: ranks bought, and double damage while it lasts.
static float Might(const ARunner* P,const AField* S){return RankGain(P->Rank)*(S&&S->Fury>0?2.f:1.f);}
static int32 WindsUsed(const ARunner* P){return (P->Perks>>8)&15;}
struct FBurning {TWeakObjectPtr<AHollow> Z;TWeakObjectPtr<ARunner> Who;float Left=0,Next=0,Harm=0;int32 Spread=0;};
// Fires, a nuke still going off, and when the last drop fell. Server only, and for one match.
struct FUpgradeState {TWeakObjectPtr<AField> Owner;TArray<FBurning> Fires;TArray<TWeakObjectPtr<AHollow>> Doomed;float Show=0,Fell=-99,NukeStep=0;bool Nuking=false;};
static FUpgradeState& Upgrade(AField* S){static FUpgradeState U;if(U.Owner.Get()!=S){U=FUpgradeState();U.Owner=S;}return U;}
void ARunner::Credit(AHollow* Z,bool Head){
 Eliminations++;Personal+=Z->Worth;Streak++;if(Z->Kind==Titan)return; // the boss pays everyone, see BossWave.inl
 // An elite is worth three, a dangerous round pays for its danger, and each rank of Scavenger adds a tenth.
 const auto S=GetWorld()->GetGameState<AField>();const int32 Pay=(Z->Heavy()?300:Head?80:60)*(Z->Elite?3:1);Earn(FMath::RoundToInt(Pay*(Has(Scavenger)?1.15f+.1f*PerkRank(this,5):1.f)*NightPay(S)),true);NightCredit(this,S,Z,Head);
}
// ---- firing
// Harm is what each half second takes, 0 for what a dragon's breath shell does. Spread: how many more catch fire from it when it dies.
static void Ignite(AField* S,AHollow* Z,ARunner* Who,float Harm=0,int32 Spread=0){
 if(Z->Health<=0)return;auto& U=Upgrade(S);
 if(auto Old=U.Fires.FindByPredicate([Z](const FBurning& B){return B.Z.Get()==Z;})){Old->Left=4;Old->Who=Who;Old->Harm=FMath::Max(Old->Harm,Harm);Old->Spread=FMath::Max(Old->Spread,Spread);return;}
 if(U.Fires.Num()<40)U.Fires.Add({Z,Who,4.f,.5f,Harm,Spread});
}
// A few more bodies near the one that was hit, each within five metres of the last and in plain view of it.
static TArray<AHollow*> ArcFrom(AField* S,AHollow* First,int32 Most=3){
 TArray<AHollow*> Out;AHollow* At=First;
 for(int32 i=0;i<Most;i++){
  AHollow* Best=nullptr;double Gap=500;
  for(TActorIterator<AHollow> Z(S->GetWorld());Z;++Z){if(*Z==First||Z->Health<=0||Out.Contains(*Z))continue;const double G=FVector::Dist(Z->GetActorLocation(),At->GetActorLocation());FHitResult H;
   if(G<Gap&&!S->GetWorld()->LineTraceSingleByObjectType(H,At->Chest(),Z->Chest(),FCollisionObjectQueryParams(ECC_WorldStatic))){Gap=G;Best=*Z;}}
  if(!Best)break;Out.Add(Best);At=Best;
 }
 return Out;
}
// Volley carries these too: weapon 8 is a flame at every mark, 9 an arc from the origin through the marks.
static void UpgradeLook(AGunFX* F,const FVector& Origin,uint8 Weapon,const TArray<FShotMark>& Marks){
 FVector From=Origin;for(const auto& M:Marks){if(Weapon==8)F->Blaze(M.Point);else{F->Jolt(From,M.Point);From=M.Point;}}
}
// ---- second wind
static bool CatchBreath(ARunner* P){
 if(!P->Has(SecondWind))return false;
 const int32 Used=FMath::Min(15,WindsUsed(P)+1);P->Perks=(P->Perks&~(SecondWind|(15<<8)))|(Used<<8);P->Life=40+15*(P->PerkRanks>>12&15);P->Immunity=3;P->Recovery=0;P->ForceNetUpdate();
 if(P->GetController())P->Note(NoteWind,0);
 if(auto S=P->GetWorld()->GetGameState<AField>()){
  TArray<AHollow*> Near;for(TActorIterator<AHollow> Z(P->GetWorld());Z;++Z)if(Z->Health>0&&FVector::Dist(Z->GetActorLocation(),P->GetActorLocation())<340)Near.Add(*Z);
  for(auto Z:Near){Z->Shove((Z->GetActorLocation()-P->GetActorLocation()).GetSafeNormal2D()*(Z->Heavy()?160:460));if(!Z->Heavy()&&Z->Active()&&Z->Mood!=Rising)Z->Become(Staggered,.8f);}
  S->Effect(FxShock,P->GetActorLocation(),P->GetActorLocation(),340);
 }
 return true;
}
// ---- drops
static const TCHAR* DropNames[]={TEXT("MAX AMMO"),TEXT("DOUBLE DAMAGE"),TEXT("DOUBLE CASH"),TEXT("NUKE")};
static const TCHAR* DropLines[]={TEXT("Every gun is full."),TEXT("Everything you fire hits twice as hard."),TEXT("Kills and hits pay double."),TEXT("$400 for everyone.")};
static FLinearColor DropTone(int32 Kind){static const FLinearColor C[]={FLinearColor(.25f,1,.35f),FLinearColor(1,.16f,.08f),FLinearColor(1,.75f,.12f),FLinearColor(.75f,.95f,1)};return C[FMath::Clamp(Kind,0,DropCount-1)];}
static void ClearDrops(AField* S){
 TArray<ADrop*> Old;for(TActorIterator<ADrop> D(S->GetWorld());D;++D)Old.Add(*D);for(auto D:Old)D->Destroy();
 auto& U=Upgrade(S);U=FUpgradeState();U.Owner=S;
}
static ADrop* LeaveDrop(AField* S,const FVector& Near,int32 Kind){
 FHitResult Floor;if(!S->GetWorld()->LineTraceSingleByObjectType(Floor,Near+FVector(0,0,20),Near-FVector(0,0,420),FCollisionObjectQueryParams(ECC_WorldStatic))||Floor.bStartPenetrating||Floor.ImpactNormal.Z<.6||Floor.ImpactPoint.Z<-1300)return nullptr;
 // It must lie somewhere a survivor can walk to.
 if(S->TownNav.IsValid()){
  const int32 C=S->TownNav->Find(Floor.ImpactPoint,3,90);if(C<0)return nullptr;bool Open=false,Any=false;
  for(TActorIterator<ARunner> R(S->GetWorld());R&&!Open;++R)if(R->GetController()&&R->Life>0){Any=true;const auto& Cost=S->TownNav->Route(*R,FeetOf(*R),S->GetWorld()->GetTimeSeconds());Open=Cost.IsValidIndex(C)&&Cost[C]!=FTownNav::Far;}
  if(Any&&!Open)return nullptr;
 }
 FActorSpawnParameters How;How.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
 auto D=S->GetWorld()->SpawnActor<ADrop>(Floor.ImpactPoint,FRotator::ZeroRotator,How);if(D){D->Kind=Kind;D->Dress();D->ForceNetUpdate();UE_LOG(LogTemp,Display,TEXT("DROP %s at %s"),DropNames[Kind],*Floor.ImpactPoint.ToCompactString());}
 return D;
}
void AField::MaybeDrop(AHollow* Z){
 auto& U=Upgrade(this);if(!HasAuthority()||U.Nuking)return;const bool Sure=Z->Kind==Titan;const float Now=GetWorld()->GetTimeSeconds();
 const auto Who=Z->Bane.Get();
 if(!Sure&&(DropsLeft<=0||Now-U.Fell<6||FMath::FRand()>(Who&&Who->Has(Scavenger)?.04f+.01f*PerkRank(Who,5):.03f)*(Who?1+.5f*BoonOf(Who,BoonLooter):1.f)))return;
 const float Roll=FMath::FRand();const int32 Kind=Roll<.34f?MaxAmmo:Roll<.62f?DoubleDamage:Roll<.88f?DoubleCash:Nuke;
 if(LeaveDrop(this,Z->GetActorLocation(),Kind)){U.Fell=Now;if(!Sure)DropsLeft--;}
}
void AField::Collect(ARunner* Who,ADrop* D){
 if(!HasAuthority()||!D||D->IsActorBeingDestroyed()||D->Kind<0||D->Kind>=DropCount)return;
 const int32 Kind=D->Kind;const FVector At=D->GetActorLocation();D->Destroy();UE_LOG(LogTemp,Display,TEXT("DROP %s taken by %s"),DropNames[Kind],Who?*Who->DisplayName:TEXT("nobody"));
 Effect(FxPickup,At+FVector(0,0,60),At,80);TArray<ARunner*> All;for(TActorIterator<ARunner> R(GetWorld());R;++R)if(R->GetController())All.Add(*R);
 float Longer=0;for(auto R:All)Longer=FMath::Max(Longer,8.f*BoonOf(R,BoonLooter));
 if(Kind==MaxAmmo)for(auto R:All){
  for(int32 T=2;T<=5;T++)if(R->Owned&(1<<T)){R->Rounds[T]=R->Holds(T);if(auto Stock=R->Spare(T))*Stock=R->Carries(T);}
  if(R->Tool>=2&&R->Tool<=5){R->Clip=R->Holds(R->Tool);R->ReloadTime=0;}
 }else if(Kind==DoubleDamage)Fury=FMath::Max(Fury,25.f+Longer);
 else if(Kind==DoubleCash)Bonus=FMath::Max(Bonus,25.f+Longer);
 else{
  // The nearest go first and the rest follow within a second or so, which is also kinder to the frame rate.
  auto& U=Upgrade(this);U.Doomed.Reset();TArray<AHollow*> Order;for(TActorIterator<AHollow> Z(GetWorld());Z;++Z)if(Z->Health>0)Order.Add(*Z);
  Order.Sort([At](const AHollow& A,const AHollow& B){return FVector::DistSquared(A.GetActorLocation(),At)>FVector::DistSquared(B.GetActorLocation(),At);});
  for(auto Z:Order)U.Doomed.Add(Z);U.NukeStep=.15f;Effect(FxNuke,At+FVector(0,0,60),At,3000);for(auto R:All)R->Earn(400);
 }
 for(auto R:All)R->Note(NotePickup,Kind);ForceNetUpdate();
}
// Kills without paying for each one, and without the explosions or calls a special would leave behind.
static void NukeOne(AField* S,AHollow* Z){
 auto& U=Upgrade(S);TGuardValue<bool> Going(U.Nuking,true);const int32 Points=S->Points,Combo=S->Combo;const float Bonus=S->Bonus,Chain=S->Chain;
 Z->Killer()=nullptr;if(Z->Kind==Titan)Z->Hit(FMath::Min(600,FMath::Max(1,Z->Motorman()?(Z->Health-1)*5/8:Z->Health-1)),FVector::UpVector); // he takes more while shorted out
 else if(Z->Heavy())Z->Hit(600,FVector::UpVector);
 else{const int32 Was=Z->Kind;if(Z->Special())Z->Kind=Walker;Z->Hit(Z->Health,(FVector(FMath::FRandRange(-1.f,1.f),FMath::FRandRange(-1.f,1.f),.6f)).GetSafeNormal());Z->Kind=Was;}
 S->Points=Points+(Z->Health<=0?20:0);S->Combo=Combo;S->Bonus=Bonus;S->Chain=Chain;
}
static void StepUpgrades(AField* S,float D){
 auto& U=Upgrade(S);
 // ---- drops underfoot
 TArray<TPair<ARunner*,ADrop*>> Got;
 for(TActorIterator<ADrop> P(S->GetWorld());P;++P)for(TActorIterator<ARunner> R(S->GetWorld());R;++R){
  if(R->Life<=0||!R->GetController())continue;const FVector Off=FeetOf(*R)-P->GetActorLocation();if(Off.Size2D()<112&&FMath::Abs(Off.Z)<150){Got.Emplace(*R,*P);break;}}
 for(auto& G:Got)S->Collect(G.Key,G.Value);
 // ---- a nuke going off
 if(U.Doomed.Num()&&(U.NukeStep-=D)<=0){U.NukeStep=.04f;for(int32 i=0;i<2&&U.Doomed.Num();i++)if(auto Z=U.Doomed.Pop().Get())if(Z->Health>0)NukeOne(S,Z);}
 // ---- burning
 for(int32 i=U.Fires.Num()-1;i>=0;i--){
  FBurning B=U.Fires[i];auto Z=B.Z.Get();auto Who=B.Who.Get();B.Left-=D;B.Next-=D;
  if(!Z||Z->Health<=0||B.Left<=0){U.Fires.RemoveAtSwap(i);continue;}
  if(B.Next<=0){
   B.Next+=.5f;U.Fires[i]=B;if(Who)Z->Killer()=Who;
   Z->Hit(FMath::RoundToInt(FMath::Max(B.Harm,9*(Who?Might(Who,S):1))),(Z->GetActorLocation()-(Who?Who->GetActorLocation():Z->GetActorLocation()-FVector(1,0,0))).GetSafeNormal());
   if(Z->Health<=0&&Who){Who->Credit(Z,false);Who->XP+=10;if(Who->GetController())Who->Award(10,0,0);FFeatShot Tale;Tale.Fell(Z,false,0);FeatShot(Who,Tale,3,false);}
  }else U.Fires[i]=B;
 }
 if(U.Fires.Num()&&(U.Show-=D)<=0){
  U.Show=.18f;TArray<FShotMark> Marks;for(const auto& B:U.Fires)if(auto Z=B.Z.Get())if(Z->Health>0&&Marks.Num()<24)Marks.AddDefaulted_GetRef().Point=Z->Chest();
  if(Marks.Num())S->Volley(nullptr,Marks[0].Point,8,Marks);
 }
}
// ---- on screen
struct FUpgradeNews {int32 Kind=-1;double At=-99;};
static FUpgradeNews& News(){static FUpgradeNews N;return N;}
namespace Lit {static void NightNote(ARunner* P,uint8 Kind,int32 A);}
void ARunner::Note_Implementation(uint8 Kind,int32 A){
 if(!IsLocallyControlled()||Hosting())return;if(Kind>=NoteLuck){Lit::NightNote(this,Kind,A);return;}News()={Kind==NoteDragged?int32(DropCount)+1:Kind==NoteWind?int32(DropCount):FMath::Clamp(A,0,DropCount-1),FPlatformTime::Seconds()};if(Kind==NoteDragged){Trauma=.6f;return;}
 if(auto F=AGunFX::Get(this)){F->Cue(TEXT("Draw"),1.1f,Kind==NoteWind?.7f:1.25f);F->Cue(TEXT("RayCell"),.8f,Kind==NoteWind?.6f:1.3f);}
 if(Kind==NoteWind)Trauma=1;
}
template<class FT,class FC,class FR> static void DrawUpgradeHud(ARunner* P,AField* S,float W,float H,float F,const FT& Text,const FC& Centered,const FR& Rect){
 const FLinearColor Mint(.38f,.93f,.76f),Paper(.9f,.92f,.9f),Quiet(.62f,.68f,.7f);
 const float Age=float(FPlatformTime::Seconds()-News().At);
 if(News().Kind>DropCount){if(Age<4){const float A=FMath::Clamp((4-Age)*2,0.f,1.f);Centered(TEXT("DRAGGED ABOARD"),.5,.462,2.6f,FLinearColor(1,.55f,.25f,A));Centered(TEXT("They hauled you through the last door. A quarter of your cash is still on the platform."),.5,.52,1.3f,Paper.CopyWithNewOpacity(A));}}
 else if(News().Kind>=0&&Age<2.8f){
  const float A=FMath::Clamp((2.8f-Age)*2,0.f,1.f);const bool Wind=News().Kind==DropCount;const FLinearColor C=Wind?FLinearColor(1,.55f,.25f):DropTone(News().Kind);
  Centered(Wind?FString(TEXT("SECOND WIND")):FString(DropNames[News().Kind]),.5,.462,2.6f,C.CopyWithNewOpacity(A));Centered(Wind?FString(TEXT("Back on your feet. That one is used up.")):FString(DropLines[News().Kind]),.5,.52,1.3f,Paper.CopyWithNewOpacity(A));
 }
 // What this survivor owns, stacked above the damage line.
 float Y=.806f;static const struct{int32 Bit;const TCHAR* Name;} Perk[]={{SecondWind,TEXT("SECOND WIND")},{QuickFeet,TEXT("QUICK FEET")},{FieldMedic,TEXT("FIELD MEDIC")},{Scavenger,TEXT("SCAVENGER")},{DeepPockets,TEXT("DEEP POCKETS")}};
 for(const auto& Q:Perk)if(P->Has(Q.Bit)){const int32 Rank=PerkRank(P,FMath::FloorLog2(uint32(Q.Bit)));Text(Rank>1?FString::Printf(TEXT("%s %d"),Q.Name,Rank):FString(Q.Name),.817f,Y,.95f,Quiet);Y-=.023f;}
 if(S->Fury>0){const bool Late=S->Fury<5&&FMath::Fmod(S->Fury,.5f)<.2f;Text(FString::Printf(TEXT("DOUBLE DAMAGE  %.0fs"),S->Fury),.817f,Y-.01f,1.25f,DropTone(DoubleDamage).CopyWithNewOpacity(Late?.35f:1.f));}
 // Drops in view say what they are.
 if(const auto PC=Cast<APlayerController>(P->GetController()))for(TActorIterator<ADrop> D(P->GetWorld());D;++D){
  if(D->Kind<0||D->Kind>=DropCount)continue;const double Gap=FVector::Dist(D->GetActorLocation(),P->GetActorLocation());FVector2D Spot;
  if(Gap<4500&&PC->ProjectWorldLocationToScreen(D->GetActorLocation()+FVector(0,0,125),Spot)&&(Spot=P->LensPoint(Spot,FVector2D(W,H))).X>W*.05&&Spot.X<W*.95&&Spot.Y>H*.265&&Spot.Y<H*.78)
   Centered(FString::Printf(TEXT("%s  %.0fs"),DropNames[D->Kind],FMath::Max(0.f,ADrop::Stay-D->Age)),float(Spot.X)/W,float(Spot.Y)/H,1.15f,DropTone(D->Kind));
 }
}
