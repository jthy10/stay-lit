// What a place costs while it is played (test only). -PaceFile=<lines "name x y z yaw pitch crowd [command;command]">: at each place wait until nothing loads any more, stand still for 20 s,
// turn once round in 20 s, then with crowd > 0 the same turn with that many infected about, then six seconds of firing, and say the numbers. "arrive" are the seconds before: what is seen for the first time shows there. The engine's own profile of the same seconds lies in Saved/Profiling/CSV, its column Pace says
// which part a frame belongs to (1 still, 2 turning, 3 infected arrive, 4 turning among them, 5 firing).
#include "ProfilingDebugging/CsvProfiler.h"
#include "RHIStats.h"
#include "DynamicResolutionState.h"
static void StepPace(ARunner* R){
 static int32 On=-1;static TArray<TArray<FString>> L;static FString File;static float For=20;if(On==0)return; // -PaceFor=<seconds> for each part
 if(On<0){On=FParse::Param(FCommandLine::Get(),TEXT("LitTest"))&&FParse::Value(FCommandLine::Get(),TEXT("PaceFile="),File)&&R->GetNetMode()==NM_Standalone;if(!On)return;FParse::Value(FCommandLine::Get(),TEXT("PaceFor="),For);
  TArray<FString> A;FFileHelper::LoadFileToStringArray(A,*File);for(const auto& S:A){TArray<FString> V;S.ParseIntoArrayWS(V);if(V.Num()>=7)L.Add(V);}}
 const auto PC=Cast<APlayerController>(R->GetController());const auto S=R->GetWorld()->GetGameState<AField>();if(!PC||!S||!S->TownNav.IsValid()||R->GetWorld()->GetTimeSeconds()<3)return;
 static int32 At=-1,Part=9;static double Since=0,Was=0,Busy=0;static TArray<float> T;static double Sum[6]={},Free=1e9;static TArray<TWeakObjectPtr<AHollow>> Crowd;
 const double Now=FPlatformTime::Seconds(),Frame=Now-Was;Was=Now;R->Immunity=2;R->Life=100;S->Phase=0;S->Clock=90; // no waves of its own: the crowd below is the same every time
 const auto Go=[&](int32 To){Part=To;Since=Now;T.Reset();for(auto& Q:Sum)Q=0;Free=1e9;R->AutoFire=To==5;};
 const auto Num=[&](int32 i){return FCString::Atod(*L[At][i]);};
 const auto Clear=[&]{for(auto& Z:Crowd)if(Z.IsValid())Z->Destroy();Crowd.Reset();};
 if(Part==9){ // on to the next place
  Clear();if(++At>=L.Num()){UE_LOG(LogTemp,Display,TEXT("PACE DONE"));On=0;PC->ConsoleCommand(TEXT("quit"));return;}
  FString Say;for(int32 i=7;i<L[At].Num();i++)Say+=L[At][i]+TEXT(" ");TArray<FString> Each;Say.ParseIntoArray(Each,TEXT(";"));
  for(auto C:Each){C.TrimStartAndEndInline();if(C.RemoveFromStart(TEXT("look "))){R->GraphicsPreset=FMath::Clamp(FCString::Atoi(*C),0,3);R->ApplyPresentation();}else PC->ConsoleCommand(C);}
  Busy=Now;Go(0);}
 R->GetCharacterMovement()->SetMovementMode(MOVE_Flying);R->GetCharacterMovement()->Velocity=FVector::ZeroVector;R->SetActorEnableCollision(false);R->SetActorLocation(FVector(Num(1),Num(2),Num(3)),false,nullptr,ETeleportType::TeleportPhysics);
 const double Long=Now-Since;PC->SetControlRotation(FRotator(Num(5),Num(4)+(Part==2||Part==4?FMath::Min(Long/For,1.)*360:0),0));
#if CSV_PROFILER
 CSV_CUSTOM_STAT_GLOBAL(Pace,float(Part),ECsvCustomStatOp::Set);
#endif
 const auto Take=[&]{T.Add(float(Frame*1000));Free=FMath::Min(Free,double(FPlatformMemory::GetStats().AvailablePhysical>>20));};
 if(Part==0){ // settled: nothing has been missing for three seconds
  if(IStreamingManager::Get().GetRenderAssetStreamingManager().GetNumWantingResources()>0)Busy=Now;
  if(Long>.1)Take();if(Long<8||(Now-Busy<3&&Long<40))return;{int32 Slow=0,Bad=0;float Top=0;for(float Q:T){Slow+=Q>50;Bad+=Q>150;Top=FMath::Max(Top,Q);}UE_LOG(LogTemp,Display,TEXT("PACE %s preset %d arrive: settled after %.0f s, %d frames over 50 ms, %d over 150, longest %.0f ms, free memory %.0f MB"),*L[At][0],R->GraphicsPreset,Long,Slow,Bad,Top,Free);}
#if CSV_PROFILER
  FCsvProfiler::Get()->BeginCapture(-1,FString(),FString::Printf(TEXT("%02d_%s_p%d.csv"),At,*L[At][0],R->GraphicsPreset));
#endif
  Go(1);return;}
 if(Part==3){ // they have four seconds to get going
  if(Long>.02)Take();if(Long<4)return;int32 Slow=0;float Top=0;for(float Q:T){Slow+=Q>50;Top=FMath::Max(Top,Q);}UE_LOG(LogTemp,Display,TEXT("PACE %s preset %d infected come: %d frames over 50 ms, longest %.0f ms"),*L[At][0],R->GraphicsPreset,Slow,Top);Go(4);return;}
 if(Long>(Part==5?.02:.5)){Take();FDynamicResolutionStateInfos I;GEngine->GetDynamicResolutionCurrentStateInfos(I);
  Sum[0]+=FPlatformTime::ToMilliseconds(GGameThreadTime);Sum[1]+=FPlatformTime::ToMilliseconds(GRenderThreadTime);Sum[2]+=FPlatformTime::ToMilliseconds(GRHIThreadTime);Sum[3]+=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());Sum[4]+=GNumDrawCallsRHI[0];Sum[5]+=I.ResolutionFractionApproximations[GDynamicPrimaryResolutionFraction]*100;}
 if(Long<(Part==5?FMath::Min(6.f,For):For)||T.Num()<2)return;
 // Lamps whose light reaches into the picture, and how many of them throw shadows
 int32 Lit=0,Cast_=0,Worst=FMath::Max(1,T.Num()/100);const FVector Eye=R->Eye->GetComponentLocation(),Way=PC->GetControlRotation().Vector();const double Half=FMath::DegreesToRadians(R->Eye->FieldOfView*.5+8);
 for(TObjectIterator<UPointLightComponent> K;K;++K)if(K->GetWorld()==R->GetWorld()&&K->IsVisible()&&K->Intensity>0){const FVector D=K->GetComponentLocation()-Eye;const double G=D.Size(),Rad=K->AttenuationRadius;
  if(G<Rad||(FMath::Acos(FMath::Clamp((D/G)|Way,-1.,1.))<Half+FMath::Asin(FMath::Min(1.,Rad/G)))){Lit++;Cast_+=K->CastShadows;}}
 const int32 n=T.Num();double All=0,Bad=0;for(float Q:T)All+=Q;T.Sort(TGreater<float>());for(int32 i=0;i<Worst;i++)Bad+=T[i];const auto M=CardMemory();const auto P=FPlatformMemory::GetStats();
 UE_LOG(LogTemp,Display,TEXT("PACE %s preset %d %s: %.1f fps, lowest 1%% %.1f, longest %.0f ms | game %.1f draw %.1f rhi %.1f gpu %.1f ms at %.0f%% size | %.0f draws, %d lights reach the view, %d with shadows | card %llu MB, memory %llu MB, at least %.0f MB free | infected %d"),
  *L[At][0],R->GraphicsPreset,Part==1?TEXT("still"):Part==2?TEXT("turn"):Part==4?TEXT("crowd"):TEXT("fire"),1000*n/All,1000*Worst/Bad,T[0],Sum[0]/n,Sum[1]/n,Sum[2]/n,Sum[3]/n,Sum[5]/n,Sum[4]/n,Lit,Cast_,uint64(M.UsedLocal>>20),uint64(P.UsedPhysical>>20),Free,Crowd.Num());
 const int32 Want=int32(Num(6));if(Part==1){Go(2);return;}
 if(Part==2&&Want>0){ // from the same rings as in the pursuit test, on the floor one stands on
  const auto& Nav=*S->TownNav;const int32 Mine=Nav.Find(FVector(Num(1),Num(2),Num(3)-90),3,120);TArray<int32> Ring;
  if(Mine>=0){TArray<uint16> Cost;Nav.Search(Mine,Cost,420);for(int32 I=0;I<Cost.Num();I++)if(Cost[I]!=Night::FTownNav::Far&&Cost[I]>40&&Cost[I]<300&&FMath::Abs(Nav.Point(I).Z-Nav.Point(Mine).Z)<150)Ring.Add(I);}
  FRandomStream Dice(7);for(int32 k=0;k<Want&&Ring.Num();k++)if(auto Z=S->Spawn(Nav.Point(Ring[Dice.RandHelper(Ring.Num())]),0,3,true)){Z->Rouse(R->GetActorLocation(),true);Crowd.Add(Z);}
  Go(3);return;}
 if(Part==4){Go(5);return;}
 R->AutoFire=false;
#if CSV_PROFILER
 FCsvProfiler::Get()->EndCapture();
#endif
 Part=9;
}
