#pragma once
#include "CoreMinimal.h"
// Tells whoever has a page open in a match that something is coming for them, or already has them: the supply crate and every other station,
// the pause pages, settings, the guide and so on. Before the first blow a plate at the top says where it comes from, with its voice from that
// side; after it the edge of the screen on that side turns red, the page jolts once, and the plate shows the life that is left and the key that
// closes everything at once. Every machine works it out for its own player. lit.HitWarning 0 takes all of it away.
class ARunner;class AField;class ULitUI;class SWidget;
namespace Lit {
struct FHitWarn {static void Step(ULitUI* U,ARunner* P,AField* S,float D);}; // once a frame, after the page is up and before its keys are read
bool InDanger();                 // hit a moment ago, or about to be, with a page open
TSharedRef<SWidget> WarnSheet(); // lies over every page and never takes a click
}
