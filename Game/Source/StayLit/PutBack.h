#pragma once
#include "CoreMinimal.h"
namespace Night {
bool PutBackOn(); // lit.PutBack, 1 by default. 0: as before, only whoever is below z -1700 comes back, to the start
// Outside the walls of the hotel, between the roof of the ballroom and its own. Nobody walks there: whoever is in this space has gone over the edge of the roof.
// Infected come up over the window cleaners' cradles (floor at 5510), so for them it ends below those: Top=5400.
inline bool BesideTower(int32 District,const FVector& P,double Top=5650){return District==8&&PutBackOn()&&P.Z>1350&&P.Z<Top&&(FMath::Abs(P.X)>2030||P.Y<-740||P.Y>1140);}
}
