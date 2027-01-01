// The player's books, read and replaced as a whole for the account (Account.cpp). Included by Ward.cpp after Stats.inl.
static bool SavePlayerProfile(const FString& DisplayName,bool SaveRules,bool Endless,int32 Difficulty);
namespace Lit {
static const TCHAR* const PickKeys[CareerPicks]={TEXT("finish"),TEXT("title"),TEXT("pistol")};
struct FTaleKey {const TCHAR* Name;int32 Story::FSave::*Of;};struct FTaleKit {const TCHAR* Name;int32 Story::FKit::*Of;};
// The same names as in Campaign.txt.
static const FTaleKey TaleKeys[]={{TEXT("reached"),&Story::FSave::Reached},{TEXT("chapter"),&Story::FSave::Chapter},{TEXT("beat"),&Story::FSave::Beat},{TEXT("pieces"),&Story::FSave::Pieces},{TEXT("who"),&Story::FSave::Who},{TEXT("difficulty"),&Story::FSave::Difficulty},{TEXT("played"),&Story::FSave::Played},{TEXT("wins"),&Story::FSave::Wins},{TEXT("left"),&Story::FSave::Left}};
static const FTaleKit TaleKits[]={{TEXT("guns"),&Story::FKit::Owned},{TEXT("cash"),&Story::FKit::Cash},{TEXT("perks"),&Story::FKit::Perks},{TEXT("ranks"),&Story::FKit::PerkRanks},{TEXT("forge"),&Story::FKit::Forge},{TEXT("mods"),&Story::FKit::Mods},{TEXT("loads"),&Story::FKit::Loads},{TEXT("damage"),&Story::FKit::Rank},{TEXT("shells"),&Story::FKit::Shells},{TEXT("rifle"),&Story::FKit::Carbine},{TEXT("cells"),&Story::FKit::Cells}};
FBooks BooksNow(){
 FBooks B;const auto& C=Career();B.Xp=C.Total;for(int32 k=0;k<CareerPicks;k++)B.Picks.Add(PickKeys[k],C.Picks[k]);
 B.Stats=Stats().V;
 const auto& F=Book();for(int32 i=0;i<F.Have.Num();i++)if(F.Have[i]||F.When[i])B.Feats.Add(Feats()[i].Id.ToString().ToLower(),{F.Have[i],F.When[i]});B.Places=F.Seen;
 const auto& S=Story::Saved();if(S.Any||S.Reached||S.Wins){for(const auto& K:TaleKeys)B.Story.Add(K.Name,S.*K.Of);for(const auto& K:TaleKits)B.Story.Add(K.Name,S.Kit.*K.Of);B.Story.Add(TEXT("going"),S.Any);}
 return B;
}
// Another number whenever the campaign has written its file. The seconds played do not count, they run all the time.
uint32 BooksTale(){const auto& S=Story::Saved();uint32 H=S.Any;for(const auto& K:TaleKeys)if(K.Of!=&Story::FSave::Played)H=HashCombine(H,uint32(S.*K.Of));for(const auto& K:TaleKits)H=HashCombine(H,uint32(S.Kit.*K.Of));return H;}
void BooksTurn(int32 Chapter,int32 Beat,int32 Left){auto& S=Story::Saved();S.Any=true;S.Chapter=Chapter;S.Beat=Beat;S.Left=Left;S.Reached=FMath::Max(S.Reached,Chapter);Story::Save();}
void BooksSave(){Career().Save();Stats().Save();Book().Save();}
void BooksPut(const FBooks& B,bool Tale){
 auto& C=Career();C.Total=FMath::Clamp<int64>(B.Xp,0,CareerMost);C.Started=C.Changed=true;for(int32 k=0;k<CareerPicks;k++){const auto P=B.Picks.Find(PickKeys[k]);C.Picks[k]=P&&*P>=0&&*P<CareerCount(ECareerPick(k))?int32(*P):0;}C.Touch(0);C.Save();
 auto& S=Stats();const int64 Since=S.V.FindRef(TEXT("since"));S.V=B.Stats;if(!S.V.Contains(TEXT("since")))S.V.Add(TEXT("since"),Since>0?Since:FDateTime::UtcNow().ToUnixTimestamp());S.Touch(0);S.Save();
 auto& F=Book();for(int32 i=0;i<F.Have.Num();i++){const auto V=B.Feats.Find(Feats()[i].Id.ToString().ToLower());F.Have[i]=V?int32(FMath::Clamp<int64>(V->Key,0,Feats()[i].Goal)):0;F.When[i]=V?V->Value:0;}F.Seen=B.Places;F.Dirty=true;F.Save();
 if(!Tale)return;auto& T=Story::Saved();T=Story::FSave();
 if(B.Story.Num()){ // the same limits as when the file is read
  for(const auto& K:TaleKeys)if(const auto V=B.Story.Find(K.Name))T.*K.Of=int32(FMath::Clamp<int64>(*V,0,MAX_int32));for(const auto& K:TaleKits)if(const auto V=B.Story.Find(K.Name))T.Kit.*K.Of=int32(FMath::Clamp<int64>(*V,0,MAX_int32));
  T.Any=B.Story.FindRef(TEXT("going"))!=0;T.Chapter=FMath::Min(T.Chapter,Story::Chapters-1);T.Reached=FMath::Clamp(T.Reached,T.Chapter,Story::Chapters-1);T.Beat=FMath::Min(T.Beat,Story::Beats(T.Chapter).Num()-1);T.Pieces&=Story::PieceAll;
  T.Who=FMath::Clamp<int32>(T.Who,Story::Fields,Story::Tompkins);T.Difficulty=FMath::Min(T.Difficulty,3);T.Left=FMath::Min(T.Left,600);T.Kit.Owned=(T.Kit.Owned&61)|5;T.Kit.Cash=FMath::Min(T.Kit.Cash,999999);}
 Story::Save();
}
void BooksAdd(int32 Kills,int32 Xp){auto& S=Stats();S.Add(TEXT("kills"),Kills);S.Add(TEXT("seconds"),Kills);S.Add(TEXT("map6.kills"),Kills);S.Best(TEXT("map6.wave"),Kills/10);S.Best(TEXT("best.wave"),Kills/10);auto& C=Career();C.Total=FMath::Min(CareerMost,C.Total+Xp);C.Touch(15);for(int32 i=0;i<Kills;i++)Book().Add(TEXT("kills5000"));}
}
// Every frame, for the player of this PC.
static void AccountName(ARunner* P);
static void AccountFrame(ARunner* P){const auto S=P->GetWorld()->GetGameState<AField>();Lit::AccountQuiet(!S||S->District<0,S&&S->Phase>=3);Lit::AccountStep(P);AccountName(P);}
// While logged in the survivor carries the name of the account. Rooms and lobbies show that one.
static void AccountName(ARunner* P){
 const auto& A=Lit::Account();if(A.State!=Lit::EAccount::In||A.Name.IsEmpty()||P->LocalDisplayName==A.Name)return;
 P->LocalDisplayName=A.Name;SavePlayerProfile(A.Name,false,false,1);P->SetDisplayName(A.Name);if(auto Link=ULobbyLink::Get(P))if(Link->Active())Link->SetName(A.Name);
}
