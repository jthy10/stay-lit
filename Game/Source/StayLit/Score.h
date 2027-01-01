#pragma once
#include "CoreMinimal.h"
#include "Story.h"
#define SCORE_READY
class AField;class ARunner;class USoundBase;
// The film music of the campaign: what plays when, and how one piece gives way to the next. Scott Buckley's recordings, cut by
// Pipeline/Story/score_cut.py; the plan with every cue is Tools-local/CUES.md. Nothing here changes the match.
namespace FilmScore { // not Score: Ward.cpp has a function of that name
void Step(AField* S,ARunner* Me,float D);       // every frame of a campaign, on every machine that draws
float Beds();                                    // how much of the ordinary tension music is left beside it: 1 outside the campaign
USoundBase* Sfx(const TCHAR* Name);              // a recording a scene asks for by name, null when there is none
}
