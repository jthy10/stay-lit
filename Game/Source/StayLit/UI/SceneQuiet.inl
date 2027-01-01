// While a scene of the campaign plays, or the picture is black for one, nothing pops up over it. What is earned counts at once; the
// notices wait and come a moment after play goes on. The cards wait in StageStep (FeatScreens.inl), the short texts of the HUD here.
// Included by Ward.cpp after StoryHud.inl. Every player looks at their own screen, so it is the same for a guest.
namespace Lit {
bool SceneHold(const ARunner* P,const AField* S){return P&&S&&(ACinema::Busy(P)||(S->InStory()&&S->Tale&&S->Tale->Paused()));}
// A text that was up for less than this when the scene began has not been read yet, and comes again.
static constexpr double Unread=.6,Gone=-1e6;
static TArray<FCallout> KeptCalls;static int32 KeptXp=0;static TArray<ARunner::FMedal> KeptMedals;static int32 KeptNews=0;
static double* NewsAt(int32 i){return i==0?&News().At:i==1?&LuckNews().At:i==2?&JobNews().At:&BankNews().At;}
void HudHold(ARunner* P){
 const double Real=FPlatformTime::Seconds();const float Now=P->GetWorld()->GetTimeSeconds();static uint64 Frame=0;const bool Going=Frame+1>=GFrameCounter;Frame=GFrameCounter;static double From=0;static float Since=0;if(!Going){From=Real-Unread;Since=Now-float(Unread);}
 if(Since>Now)Since=Now-float(Unread); // another map, another clock
 auto& Call=Book().Call;if(Call.At>=From&&!Call.Text.IsEmpty()){if(KeptCalls.Num()>3)KeptCalls.RemoveAt(0);KeptCalls.Add(Call);Call.At=Gone;}
 if(P->XpSum&&P->XpAt>=Since){KeptXp+=P->XpSum;P->XpSum=0;P->XpAt=-99;}
 for(auto& M:P->Medals)if(M.At>=Since){KeptMedals.Add(M);M.At=-99;}
 for(int32 i=0;i<4;i++)if(double& At=*NewsAt(i);At>=From){KeptNews|=1<<i;At=Gone;}
}
// Play has gone on for a moment. One shout after the other, the rest at once. True when nothing is left. On the title there is no HUD:
// what matters there is the career level, and Levels hands it over for a card.
bool HudRelease(ARunner* P,bool Title,TArray<FString>& Levels){
 const double Real=FPlatformTime::Seconds();const float Now=P->GetWorld()->GetTimeSeconds();
 if(Title){for(const auto& C:KeptCalls)if(C.Text.StartsWith(TEXT("LEVEL ")))Levels.Add(C.Text);KeptCalls.Reset();KeptXp=KeptNews=0;KeptMedals.Reset();return true;}
 if(KeptXp){P->XpSum=(Now-P->XpAt<1.2f?P->XpSum:0)+KeptXp;P->XpAt=Now;KeptXp=0;}
 if(KeptMedals.Num()){while(KeptMedals.Num()>3)KeptMedals.RemoveAt(0);for(auto& M:KeptMedals){M.At=Now;P->Medals.Insert(M,0);}if(P->Medals.Num()>3)P->Medals.SetNum(3);KeptMedals.Reset();}
 for(int32 i=0;i<4;i++)if(KeptNews>>i&1)*NewsAt(i)=Real;KeptNews=0;
 auto& Call=Book().Call;if(KeptCalls.Num()&&Real-Call.At>2){Call=KeptCalls[0];Call.At=Real;KeptCalls.RemoveAt(0);UE_LOG(LogTemp,Display,TEXT("NOTICES shout %s"),*Call.Text);}
 return KeptCalls.IsEmpty();
}
}
