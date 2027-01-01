#pragma once
#include "Mocap.h"
// The recordings that code asks for by number: the infected and the bosses use 0 to 33 (Infected.cpp, Bosses.inl, BossPatient.inl). Their places in
// Ward/Mocap.bin may never change. In v0.32.0 the ones behind them did, and the Operator glided about in a standing pose until v0.33.0.
// Everything from 34 on is asked for with ClipNamed. This is called once when the file is read, and says so in the log if something has moved.
namespace Night {
inline bool TakesInPlace(const TArray<FClip>& All){
 static const TCHAR* const Fixed[]={TEXT("Zombie_FW"),TEXT("Depressed_FW"),TEXT("104_41"),TEXT("Zombie_FW"),TEXT("LimpLeft_FW"),TEXT("LimpRight_FW"),TEXT("DragLeftLeg_FW"),TEXT("DragRightLeg_FW"),TEXT("Drunk_FW"),TEXT("Old_FW"),TEXT("LeanLeft_FW"),TEXT("LeanRight_FW"),TEXT("Stiff_FW"),TEXT("Zombie_FR"),TEXT("Drunk_FR"),TEXT("LimpLeft_FR"),TEXT("16_35"),TEXT("127_03"),TEXT("35_17"),TEXT("Rushed_FR"),TEXT("133_02"),TEXT("Drunk_BW"),TEXT("Zombie_BW"),TEXT("Zombie_ID"),TEXT("Drunk_ID"),TEXT("Depressed_ID"),TEXT("LeanRight_ID"),TEXT("DragLeftLeg_ID"),TEXT("Hook"),TEXT("Lunge"),TEXT("Reach"),TEXT("RiseFront"),TEXT("RiseSide"),TEXT("Feed")};
 bool Good=true;for(int32 i=0;i<int32(UE_ARRAY_COUNT(Fixed));i++)if(!All.IsValidIndex(i)||All[i].Name!=Fixed[i]){Good=false;UE_LOG(LogTemp,Error,TEXT("MOCAP number %d has to be %s and is %s: whoever asks for it by number moves wrongly"),i,Fixed[i],All.IsValidIndex(i)?*All[i].Name:TEXT("missing"));}
 return Good;
}
// For a number that is needed outside that table: gives the number of the name, and an error when there is none.
inline int32 NamedTake(const TCHAR* Name){const int32 i=ClipNamed(Name);if(i<0)UE_LOG(LogTemp,Error,TEXT("MOCAP there is no recording called %s"),Name);return FMath::Max(0,i);}
}
