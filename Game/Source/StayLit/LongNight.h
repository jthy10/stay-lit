#pragma once
#include "CoreMinimal.h"
// The long night: what gives a match past the first lap something to play for. The rules are in LongNight.inl and the
// special infected in Elites.inl. Everything here is shared by the server, the pictures and the screens.
namespace Night {
// What is different about a round. One bit each in AField::Twist.
enum ETwist:int32 {TwistNone=0,TwistFog=1,TwistRunners=2,TwistPlated=4,TwistDark=8,TwistSwarm=16,TwistVolatile=32,TwistHunted=64};
// Special rounds in a gun, four bits a slot in ARunner::Loads.
enum ELoad:uint8 {LoadPlain,LoadFire,LoadShock,LoadFrost,LoadBlast,LoadCount};
// What sets one infected apart beyond its kind, AHollow::Elite.
enum EElite:uint8 {ElitePlain,ElitePlated,EliteBlazing,EliteCharged,EliteLeech,EliteCount};
// The job on offer during a round, AField::Job.
enum EJob:uint8 {JobNone,JobHeads,JobHold,JobUntouched,JobFast,JobElites,JobCount};
// Boons picked on the train, two bits each in ARunner::Boons. BoonOffer holds three of these plus one.
enum EBoon:uint8 {BoonMarrow,BoonHollowPoint,BoonAdrenaline,BoonVampire,BoonLastStand,BoonLooter,BoonQuickHands,BoonThorns,BoonChain,BoonBanker,BoonSteady,BoonPack,BoonCount};
// Big moments told to one survivor, ARunner::Medal. A is a number that goes with it, such as how long the streak is.
enum EMedal:uint8 {MedalStreak,MedalMulti,MedalHeads,MedalCollateral,MedalClose,MedalSaviour,MedalBoss,MedalElite,MedalJob,MedalBoon,MedalForge,MedalLap,MedalFinale,MedalUntouched,MedalCount};
// ---- how hard it is. The game, the bosses and -EconomyTest all read it from here.
// A lap is one run along the line: out to Skybreak in waves 1 to 12, then nine waves for each way back.
inline int32 LapOf(int32 Wave){const int32 Stop=FMath::Max(0,Wave-1)/3;return Stop<4?0:(Stop-4)/3+1;}
// How much larger a horde is for a crew of this size, in tenths. Two people kill more than twice as fast as one alone.
inline int32 CrewScale(int32 Crew){static const int32 K[]={10,16,22,28};return Crew<=4?K[FMath::Max(1,Crew)-1]:28+4*(Crew-4);}
// How many come in a wave. Past the first way out the count grows at half the pace: what comes is worse instead.
inline int32 HordeSize(int32 Wave,int32 Scale,int32 Difficulty,bool Line,bool Boss){
 static const int32 Base[]={10,16,20,26},Step[]={5,8,10,12};const int32 D=FMath::Clamp(Difficulty,0,3);const float W=Line?FMath::Min(Wave,12)+.5f*FMath::Max(0,Wave-12):float(Wave);
 const int32 Most=Line?150+FMath::RoundToInt(15.f*(Scale-10)):Scale>10?200:150;return FMath::Min(Most,FMath::FloorToInt(Scale*(Base[D]+W*Step[D])/10))*(Boss?11:20)/20;}
// How many are up at once. The most a crew of four meets is what the frame rate has room for.
inline int32 HordeCap(int32 Wave,int32 Scale,int32 Difficulty,bool Boss){const int32 Most=Scale<=10?38:Scale<=16?44:Scale<=22?48:50;return FMath::Min(Most,(16+Wave*4+Difficulty*2)*(20+Scale)/30)*(Boss?11:20)/20;}
// Ordinary ones stay quick to kill; the big and the special ones carry the weight of later laps.
inline float Toughness(int32 Wave,bool Line,bool Big){const float Old=1+.05f*FMath::Max(0,Wave-3);if(!Line||Wave<=12)return Old;return 1.45f*FMath::Pow(1.06f,float(Wave-12))*(Big?FMath::Pow(1.3f,float(LapOf(Wave))):1.f);}
// Special rounds: four bits a slot in ARunner::Loads hold 0 for none, else the kind and how strong, 1 to 3. Never compare them with ELoad directly.
inline int32 LoadBits(int32 Loads,int32 Slot){return Loads>>(Slot*4)&15;}
inline int32 LoadKind(int32 Bits){return Bits?(Bits-1)/3+1:0;}
inline int32 LoadTier(int32 Bits){return Bits?(Bits-1)%3+1:0;}
// Slot 0 fires nothing, so its bits count the lost luggage opened this round.
inline int32 BoonIn(int32 Boons,int32 Boon){return Boons>>(Boon*2)&3;}
// More kinds of ARunner::Note, after those in Infected.h.
enum ENightNote:uint8 {NoteLuck=20,NoteFinale,NoteJob,NoteBank,NoteBoon};
// What is in a lost suitcase.
enum ELuck:uint8 {LuckRubbish,LuckCash,LuckRoll,LuckAmmo,LuckDamage,LuckDouble,LuckPerk,LuckForge,LuckLoad,LuckJackpot,LuckCount};
inline int32 TwistPay(int32 Twist){static const int32 P[]={15,25,30,25,15,30,50};int32 Sum=0;for(int32 i=0;i<7;i++)if(Twist>>i&1)Sum+=P[i];return Sum;}
constexpr int32 FinaleTowns=6; // stops behind you when the train is back at the first one for the last stand
// The damage rank. Four big steps, and once the line has been won small ones without end, each 4% dearer: about one wave's pay at any time, so cash always has somewhere to go.
constexpr float RankStep=.06f;
inline float RankGain(int32 Rank){return 1+.25f*FMath::Min(Rank,4)+RankStep*FMath::Max(0,Rank-4);}
inline int32 RankPrice(int32 Rank){static const int32 First[]={2500,5500,9000,13000};return Rank<4?First[FMath::Max(0,Rank)]:FMath::RoundToInt(20000*FMath::Pow(1.04f,float(FMath::Min(Rank-4,120)))/250)*250;}
inline float LapHarm(int32 Wave){return FMath::Min(1.6f,1+.15f*LapOf(Wave));}
}
// One big title in the middle of the screen at a time. Whoever wants to draw one asks first, every frame, with its rank: the highest is drawn and the rest wait.
// 5 a boss, 4 the name of a stop, 3 the last stand, 2 a twist, 1 a wave begins or is cleared. 0 is for the small lines, which wait for all of them.
inline bool MiddleFree(int32 Rank){static int32 Top=0,Was=0;static uint64 Frame=0;if(Frame!=GFrameCounter){Was=Frame+1==GFrameCounter?Top:0;Top=0;Frame=GFrameCounter;}Top=FMath::Max(Top,Rank);return Rank>=FMath::Max(Top,Was);}
