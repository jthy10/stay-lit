// THE OPERATOR, map 3: a duel. He is a dead soldier who still knows how to use a gun. Included inside FBossKit (BossKit.inl), all static.
// He never comes at you. He takes a place with a view of someone, sweeps a laser onto them, holds it, and fires where it points.
// The aim follows at AimPace, slower than anybody runs, so running sideways beats it and standing or creeping does not. Walls stop it.
//   Volleying  the aimed burst. The first one at someone he has not shot at lately is a warning: close, and it hits nobody.
//   Raging     someone hid: fire walks along the edge of their cover from one side to the other. Leave on the side it has passed.
//   Charging   he moves: always after two bursts, at once if someone camps, and to a place that sees behind their cover.
//   Slamming   the butt of the gun for whoever stands next to him.
//   Calling    angry only: smoke at his feet, and he is somewhere else when it clears.
// Hurt him by WideShare of his health while the laser is on someone and that burst goes wide. After three bursts the barrel is too hot:
// he stands and changes the magazine, and everything hurts him more. Body shots count at all other times as well.
// Returning (BossLap): the laser is violet and settles ahead of whoever runs. Turn back or stop short and it is in the wrong place. The third time
// he walks as he fires and throws smoke from the start, the fourth he hardly waits between bursts. A slide is faster than his aim and lower than he expects.
#include "SoldierBody.inl"
struct FGunKit {float Seek=1,Pace=1,Rest=.7f,Hot=3.2f;int32 Bursts=3;bool Leads=false,Walks=false,Smokes=false;}; // Seek and Pace: shares of AimSeek and AimPace. Bursts: how many until the barrel is too hot
static FGunKit GunKit(int32 Lap,bool Late){
 FGunKit K;K.Leads=Lap>0;K.Walks=K.Smokes=Lap>1;if(Lap==2){K.Seek=.88f;K.Pace=1.05f;K.Rest=.5f;K.Hot=2.9f;}if(Lap>=3){K.Seek=.78f;K.Pace=1.1f;K.Rest=.28f;K.Hot=2.6f;K.Bursts=4;}
 if(Late){K.Seek*=.82f;K.Pace*=1.12f;K.Rest*=.643f;K.Hot*=.85f;K.Bursts++;K.Walks=K.Smokes=true;}return K;
}
static FGunKit GunKit(const AHollow* Z){return GunKit(BossLap(Z->GetWorld()->GetGameState<AField>()),Z->Health*2<Z->Full);}
static constexpr float AimSeek=.95f,AimLock=.42f,AimPace=270,GunRate=.085f,GunFar=3600,ButtWait=.55f,ButtReach=205,EdgeSeek=.85f;
static constexpr int32 GunRounds=14,EdgeRounds=22,GunHarm=7,GunMost=56; // GunMost: from one burst to one survivor, on any difficulty
static FVector GunAt(const AHollow* Z,const FVector& Aim){const FVector P=Z->GetActorLocation()+FVector(0,0,70);return P+(Aim-P).GetSafeNormal()*85;}
// From inside his own body, so a gun poked through a wall sees nothing.
static bool GunSees(const AHollow* Z,const ARunner* R){return Up(R)&&FVector::Dist(Z->GetActorLocation(),R->GetActorLocation())<GunFar&&Plain(Z->GetWorld(),Z->GetActorLocation()+FVector(0,0,70),R);}
// Whoever he can see and has not shot at for the longest. Nobody is left out, and nobody gets all of it.
static ARunner* GunPick(AHollow* Z,FMind& M,bool& Sees){
 const float Now=Z->GetWorld()->GetTimeSeconds();ARunner* Best=nullptr;double Least=1e18;Sees=false;
 for(TActorIterator<ARunner> R(Z->GetWorld());R;++R){
  if(!Up(*R))continue;auto& K=M.Known.FindOrAdd(*R);if(FVector::DistSquared2D(K.At,R->GetActorLocation())>FMath::Square(260.)){K.At=R->GetActorLocation();K.Since=Now;}
  const bool See=GunSees(Z,*R);const double Gap=FVector::Dist(Z->GetActorLocation(),R->GetActorLocation()),Cost=(See?0:1e6)+Gap*.4-FMath::Min(40.f,Now-K.Shot)*120;if(Cost<Least){Least=Cost;Best=*R;Sees=See;}}
 return Best;
}
// Floor with a line to them, from another side than now, neither in their lap nor out of reach.
static bool GunSpot(AHollow* Z,AField* S,ARunner* R,double Want,FVector& Out){
 auto Nav=S->TownNav.Get();if(!Nav)return false;const FVector T=R->GetActorLocation(),Pos=Z->GetActorLocation();const double Now=Z->GetWorld()->GetTimeSeconds();
 const auto& Cost=Nav->Route(R,Sole(R),Now);const float Here=(Pos-T).Rotation().Yaw;double Best=-1e9;int32 Traces=0;
 for(int32 Try=0;Try<140&&Traces<26;Try++){
  const float A=Any(0,360),G=Any(620,1900);FVector P;if(!FloorAt(Nav,T+FRotator(0,A,0).Vector()*G,P)||FMath::Abs(P.Z-Sole(R).Z)>650||!Reaches(Cost,Nav,P,G*2.6+900))continue;
  const double Go=FVector::Dist2D(P,Pos);if(Go<320)continue;const double Round=FMath::Abs(FMath::FindDeltaAngleDegrees(Here,A));
  double Score=-FMath::Abs(Round-Want)*8-FMath::Abs(G-1150)*.7-Go*.25-FMath::Abs(P.Z-Sole(R).Z)*.4;for(TActorIterator<ARunner> O(Z->GetWorld());O;++O)if(*O!=R&&Up(*O)&&FVector::Dist(O->GetActorLocation(),P)<480)Score-=900;
  if(Score<=Best)continue;Traces++;if(!Plain(Z->GetWorld(),P+FVector(0,0,160),R)||!Room(Z,P))continue;Best=Score;Out=P;}
 return Best>-1e8;
}
// The two sides of what someone hides behind: the first points beside them that he can see.
static bool GunEdge(const AHollow* Z,const ARunner* R,FVector& A,FVector& B){
 const FVector From=Z->GetActorLocation()+FVector(0,0,70),T=Chest(R),Side=FVector::CrossProduct(FVector::UpVector,(T-From).GetSafeNormal2D());FHitResult H;bool Got[2]={false,false};FVector E[2];
 for(int32 s=0;s<2;s++)for(double Off=40;Off<=320&&!Got[s];Off+=35){const FVector Q=T+Side*(s?Off:-Off);if(!Ray(Z->GetWorld(),From,Q,H)){Got[s]=true;E[s]=Q+Side*(s?40:-40);}}
 if(!Got[0]&&!Got[1]){for(double Rise=30;Rise<=130;Rise+=25)if(!Ray(Z->GetWorld(),From,T+FVector(0,0,Rise),H)){A=T+FVector(0,0,Rise+15)-Side*130;B=A+Side*260;return true;}return false;} // only over the top
 if(Got[0]&&Got[1]){A=E[0];B=E[1];if(FMath::RandBool())Swap(A,B);}else{const int32 s=Got[1];A=E[s]+Side*(s?190:-190);B=E[s]-Side*(s?70:-70);}
 return true;
}
static void GunShoot(AHollow* Z,FMind& M,AField* S,bool Harmless){
 const FVector Muz=GunAt(Z,M.Aim),Back=Z->GetActorLocation()+FVector(0,0,70);const FVector Way=FMath::VRandCone((M.Aim-Back).GetSafeNormal(),FMath::DegreesToRadians(.45f));FVector End=Back+Way*6000;FHitResult H;
 TArray<FShotMark> Marks;FShotMark& K=Marks.AddDefaulted_GetRef();const bool Met=Ray(Z->GetWorld(),Back,End,H);if(Met)End=H.ImpactPoint;K.Point=End;K.Normal=Met?H.ImpactNormal:FVector::UpVector;K.Surface=Met?BossSurface(H):uint8(ESurface::None);
 // The first body on the way stops it. Someone right in front of the muzzle counts too.
 ARunner* Struck=nullptr;double Near=1e18;FVector At=End;
 for(TActorIterator<ARunner> R(Z->GetWorld());R;++R){if(!Up(*R))continue;const FVector C=R->GetActorLocation();const double Half=R->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-34;FVector A,B;
  FMath::SegmentDistToSegmentSafe(Back,End,C-FVector(0,0,Half),C+FVector(0,0,Half),A,B);if(FVector::DistSquared(A,B)<FMath::Square(37.)&&FVector::DistSquared(A,Back)<Near){Near=FVector::DistSquared(A,Back);Struck=*R;At=A;}}
 if(Struck&&!Harmless){K.Point=At;K.Surface=uint8(ESurface::Flesh);int32& Sum=M.Dealt.FindOrAdd(Struck);const int32 Harm=FMath::Min(GunMost-Sum,FMath::RoundToInt(GunHarm*TitanHarm[FMath::Clamp(S->Difficulty,0,3)]));if(Harm>0&&Struck->Immunity<=0){Sum+=Harm;Struck->Hurt(Harm,Z->GetActorLocation());}}
 S->Volley(nullptr,Muz,5,Marks);
}
static bool GunBegin(AHollow* Z,FMind& M,AField* S,ARunner* R,uint8 Move){
 const float Now=Z->GetWorld()->GetTimeSeconds();const FVector Pos=Z->GetActorLocation();const double Gap=FVector::Dist2D(Pos,R->GetActorLocation());const bool See=GunSees(Z,R);auto& K=M.Known.FindOrAdd(R);
 switch(Move){
 case Volleying:{
  if(!See)return false;M.Warning=Now-K.Shot>14;K.Shot=Now;const FVector Side=FVector::CrossProduct(FVector::UpVector,(R->GetActorLocation()-Pos).GetSafeNormal2D());M.Off=Side*(FMath::RandBool()?520:-520)-FVector(0,0,60);
  const double V=R->GetVelocity()|Side;M.From=Side*((FMath::Abs(V)>60?V<0:FMath::RandBool())?125:-125);M.Aim=Chest(R)+M.Off;M.Spot=FVector::ZeroVector; // a warning goes by behind them
  if(GunKit(Z).Walks&&S->TownNav.IsValid()){const int32 First=FMath::RandBool()?1:-1;for(const int32 s:{First,-First}){const FVector Q=Z->Feet()+Side*(s*420);if(S->TownNav->Sight(Z->Feet(),Q)){M.Spot=Q;break;}}}
  break;}
 case Raging:if(See||Gap>2900||!GunEdge(Z,R,M.From,M.To))return false;K.Shot=Now;M.Aim=M.From;M.Warning=false;M.Spot=FVector::ZeroVector;M.Pressed=true;break;
 case Charging:{FVector P;M.Close=false;if(GunSpot(Z,S,R,See?70:115,P))Z->TrickAt=P;else if(!See){Z->TrickAt=Sole(R);M.Close=true;}else return false;M.Pressed=false;break;}
 case Slamming:if(Gap>190||FMath::Abs(R->GetActorLocation().Z-Pos.Z)>120||!Z->Clear(R->GetActorLocation()))return false;M.Butted=Now;break;
 case Calling:M.Smoked=Now;break;}
 M.Quarry=R;M.Dealt.Reset();M.Shots=0;M.Wide=false;M.Late=Z->Health*2<Z->Full;Z->Crash=Z->Health-Z->Full*WideShare;Z->Trick=Move;Z->TrickFor=0;Z->TrickStep=0;Z->Steer=0;Z->Stuck=0;Z->ForceNetUpdate();
 static const TCHAR* Names[]={TEXT(""),TEXT("throws smoke"),TEXT(""),TEXT("moves"),TEXT("swings the gun"),TEXT("aims"),TEXT("presses cover")};UE_LOG(LogTemp,Display,TEXT("BOSS operator %s from %.0f away%s"),Names[Move],Gap,Move==Volleying&&M.Warning?TEXT(", a warning"):TEXT(""));return true;
}
#include "OperatorFight.inl"
#include "OperatorTest.inl"
static bool OperatorStep(AHollow* Z,float D,AField* S){
 if(OpWalk(Z,D,S)||OpFace(Z,D,S))return true;OpDuel(Z,D,S);OpHands(Z,D,S);if(Soldiers(Z))return OperatorFight(Z,D,S);
 FMind& M=Of(Z);const float Now=Z->GetWorld()->GetTimeSeconds();const bool Late=Z->Health*2<Z->Full;const FGunKit Kit=GunKit(Z);const FVector Pos=Z->GetActorLocation();
 if(Late&&!Z->Wrath){Z->Wrath=true;Z->TrickCool=FMath::Min(Z->TrickCool,.4f);M.Smoked=-99;UE_LOG(LogTemp,Display,TEXT("BOSS second phase with %d of %d"),Z->Health,Z->Full);}
 const auto End=[&](float Rest){Z->Trick=NoTrick;Z->TrickFor=0;Z->TrickStep=0;Z->TrickCool=Rest;Z->Stuck=0;Z->Steer=0;Z->ForceNetUpdate();};
 if(Z->Climbing)return false;
 if(Z->Mood==Staggered||Z->Mood==Rising){if(Z->Trick)End(.5f);Stand(Z,GunMoves);return false;}
 Z->Cool-=D;Z->Hold-=D;Z->Age+=D;Z->Shock=FMath::Max(0.f,Z->Shock-70*D);if(Z->Stuck<.8f)Z->Idle=Z->Laps=0;if(Z->Mood!=Hunting)Z->Become(Hunting);
 FVector Way=FVector::ZeroVector;float Speed=0;auto R=M.Quarry.Get();
 const auto Aim=[&](const FVector& To){M.Aim=To;Z->Sight=To;};
 if(M.Hot>0){ // the opening: he stands where he is and changes the magazine
  M.Hot-=D;Stand(Z,GunHot);if(Up(R))Turn(Z,R->GetActorLocation()-Pos,D,2);if(M.Hot<=0){Stand(Z,GunMoves);Z->TrickCool=.25f;UE_LOG(LogTemp,Display,TEXT("BOSS operator has loaded"));}
  Stride(Z,Way,0,D,S);return true;}
 if(!Z->Trick){
  Stand(Z,GunMoves);bool See=false;if(Up(R)&&GunSees(Z,R)){Turn(Z,R->GetActorLocation()-Pos,D,5);Aim(Chest(R));}
  if((Z->TrickCool-=D)<=0&&Z->Fall==0&&!Z->Ledge){
   R=GunPick(Z,M,See);
   if(R){Z->Prey=R;const auto Try=[&](uint8 Move){return GunBegin(Z,M,S,R,Move);};
    if(Z->NextMove>=0){const uint8 Told=BossMove(3,Z->NextMove);if(Try(Told))Z->NextMove=-1;else Z->TrickCool=.3f;} // asked for by a test
    else{
     ARunner* Beside=nullptr;for(TActorIterator<ARunner> O(Z->GetWorld());O;++O)if(Up(*O)&&FVector::Dist(O->GetActorLocation(),Pos)<180)Beside=*O;
     const auto K=M.Known.FindOrAdd(R);const bool Camps=See&&Now-K.Since>7&&K.Shot>K.Since; // shot at once already and still in the same place
     if(Beside&&Now-M.Butted>2.6f&&GunBegin(Z,M,S,Beside,Slamming)){}
     else if(Kit.Smokes&&Now-M.Smoked>(Late?15:22)&&Try(Calling)){}
     else if(M.Path<=0&&(Camps||(M.Bursts>0&&M.Bursts%2==0&&!M.Close))&&Try(Charging))M.Path=1; // Path: he has moved since the last burst
     else if(See&&Try(Volleying))M.Path=0;
     else if(!See&&!M.Pressed&&Try(Raging)){}
     else if(!Try(Charging))Z->TrickCool=.3f;}
   }else Z->TrickCool=.5f;}
  if(!Z->Trick){Stride(Z,Way,0,D,S);return true;}
 }
 Z->TrickFor+=D;const float T=Z->TrickFor;R=M.Quarry.Get();
 switch(Z->Trick){
 case Volleying:case Raging:{
  const FGunKit Shot=GunKit(BossLap(S),M.Late); // as he was when he began to aim
  const bool Edge=Z->Trick==Raging;const float Seek=(Edge?EdgeSeek:AimSeek+(M.Warning?.2f:0))*Shot.Seek,Fires=Seek+AimLock;const int32 Most=Edge?EdgeRounds:GunRounds+(M.Late?3:0);
  if(!Up(R)&&T<Fires){End(.3f);break;}
  if(!M.Wide&&T<Fires&&Z->Health<=Z->Crash){M.Wide=true;UE_LOG(LogTemp,Display,TEXT("BOSS operator is hurt, the burst goes wide"));}
  Stand(Z,M.Wide?GunWide:T<Seek?GunSeeks:T<Fires?GunLocks:GunFires);
  if(Edge&&!M.Wide)Aim(T<Fires?FVector(M.From):FMath::Lerp(M.From,M.To,double(FMath::Clamp((T-Fires)/(Most*GunRate),0.f,1.f))));
  else if(Up(R)&&!M.Wide){
   FVector To=Chest(R);if(Shot.Leads)To+=(R->GetVelocity()*FVector(1,1,0)*.42).GetClampedToMaxSize(300);if(M.Warning)To+=M.From;
   if(T<Seek){const double K=1-FMath::InterpEaseOut(0.,1.,T/Seek,2.2f);Aim(To+M.Off*K);} // the sweep
   else if(GunSees(Z,R)||T<Fires)Aim(M.Aim+(To-M.Aim).GetClampedToMaxSize(AimPace*Shot.Pace*D)); // gone behind something: it stays where they went
  }
  const bool Walks=Shot.Walks&&T>=Fires&&!M.Spot.IsZero()&&FVector::Dist2D(Z->Feet(),M.Spot)>60;if(Walks){Way=(M.Spot-Z->Feet()).GetSafeNormal2D();Speed=175;} // angry, he walks as he fires
  Turn(Z,Walks?Way:M.Aim-Pos,D,9);
  if(T>=Fires){
   if(M.Wide){if(M.Shots==0){const FVector Side=FVector::CrossProduct(FVector::UpVector,(M.Aim-Pos).GetSafeNormal2D());M.Aim+=Side*(FMath::RandBool()?260:-260)+FVector(0,0,70);}Aim(M.Aim+FMath::VRand()*FVector(60,60,40)*FMath::Min(1.f,D*20));}
   while(M.Shots<Most&&T>=Fires+M.Shots*GunRate){M.Shots++;GunShoot(Z,M,S,M.Warning||M.Wide);}
   if(M.Shots>=Most){M.Bursts++;if(M.Bursts>=Shot.Bursts){M.Bursts=0;M.Path=0;M.Hot=Shot.Hot;UE_LOG(LogTemp,Display,TEXT("BOSS operator overheats"));End(.2f);Stand(Z,GunHot);}else End(Shot.Rest);}
  }
  break;}
 case Charging:{
  Stand(Z,GunMoves);const bool See=Up(R)&&GunSees(Z,R);
  if(FVector::Dist2D(Z->Feet(),Z->TrickAt)<65||T>(M.Close?9.f:7.f)||(M.Close&&See&&T>.4f)||!Travel(Z,S,Z->TrickAt,D,Way)||Z->Stuck>1.6f){const bool Jam=Z->Stuck>1.6f;End(Jam?1.f:.15f);Way=FVector::ZeroVector;break;}
  if(Z->Climbing)return true;Speed=M.Late?455:385;Turn(Z,Way,D,7);const FVector Ahead=Pos+Way*700+FVector(0,0,50);Aim(See&&(Way|(R->GetActorLocation()-Pos).GetSafeNormal2D())>.1?Chest(R):Ahead);
  break;}
 case Slamming:
  Stand(Z,GunButt);if(T<ButtWait*.7f&&Up(R))Turn(Z,R->GetActorLocation()-Pos,D,8);
  if(T>=ButtWait&&!Z->TrickStep){Z->TrickStep=1;TArray<ARunner*> All;for(TActorIterator<ARunner> O(Z->GetWorld());O;++O)All.Add(*O);for(auto O:All){const FVector To=O->GetActorLocation()-Pos;
    if(!Up(O)||O->Immunity>0||To.Size2D()>ButtReach||FMath::Abs(To.Z)>150||(To.GetSafeNormal2D()|Z->GetActorForwardVector())<.15||!Z->Clear(O->GetActorLocation()))continue;O->Hurt(FMath::RoundToInt(20*TitanHarm[FMath::Clamp(S->Difficulty,0,3)]),Pos);if(O->Life>0)O->LaunchCharacter(To.GetSafeNormal2D()*640+FVector(0,0,210),true,true);}}
  if(T>ButtWait+.45f)End(.2f);break;
 case Calling:
  Stand(Z,GunSmoke);if(T>.55f){End(.05f);Stand(Z,GunMoves);if(Up(R)&&GunBegin(Z,M,S,R,Charging))M.Path=1;}break;
 }
 if(!Z->Climbing)Stride(Z,Way,Speed,D,S);return true;
}
// ---- on screen
// A lens that looks forward: a shallow dome, brightest in the middle. The glow material makes everything nearly five times as bright, and by night the
// picture is opened up as well: anything lighter than this turns white.
static void LensAt(FGear& G,const FVector& Mid,float R,bool Again){
 constexpr int32 N=20;const FColor Ring[4]={Again?FColor(16,2,44):FColor(92,2,0),Again?FColor(12,1,34):FColor(58,1,0),Again?FColor(7,0,22):FColor(30,0,0),Again?FColor(3,0,10):FColor(13,0,0)};const float At[4]={0,.34f,.7f,1};
 const auto P=[&](int32 i,int32 k){const float A=2*PI*i/N,Q=At[k];return Mid+FVector(R*.35f*(1-Q*Q),FMath::Cos(A)*R*Q,FMath::Sin(A)*R*Q);};
 for(int32 k=0;k<3;k++)for(int32 i=0;i<N;i++){const int32 S=G.P.Num();G.Quad(P(i,k),P(i+1,k),P(i+1,k+1),P(i,k+1),Ring[k]);G.C[S+2]=G.C[S+3]=Ring[k+1];}}
// A tube around it, open at the front.
static void TubeAt(FGear& G,const FVector& Mid,float R,float Hole,float Long,float Deep,FColor T,FColor Inside){
 constexpr int32 N=20;for(int32 i=0;i<N;i++){const auto P=[&](float X,int32 a,float Q){const float A=2*PI*a/N;return Mid+FVector(X,FMath::Cos(A)*Q,FMath::Sin(A)*Q);};
  G.Quad(P(-Long,i,R),P(-Long,i+1,R),P(0,i+1,R),P(0,i,R),T);G.Quad(P(0,i,R),P(0,i+1,R),P(0,i+1,Hole),P(0,i,Hole),T);G.Quad(P(0,i,Hole),P(0,i+1,Hole),P(-Deep,i+1,Hole),P(-Deep,i,Hole),Inside);}}
// Light goes evenly round where two faces meet at a flat angle. Real edges stay.
static void Rounded(USceneComponent* C){
 auto M=Cast<UProceduralMeshComponent>(C);const auto Q=M?M->GetProcMeshSection(0):nullptr;if(!Q)return;FProcMeshSection New=*Q;const auto& V=Q->ProcVertexBuffer;
 for(int32 i=0;i<V.Num();i++){FVector Sum=FVector::ZeroVector;for(int32 j=0;j<V.Num();j++)if(FVector::DistSquared(V[i].Position,V[j].Position)<.0025&&(V[i].Normal|V[j].Normal)>.75)Sum+=V[j].Normal;if(!Sum.IsNearlyZero())New.ProcVertexBuffer[i].Normal=Sum.GetSafeNormal();}
 M->SetProcMeshSection(0,New);}
static void OperatorDress(AHollow* Z){
 if(BossLap(Z->GetWorld()->GetGameState<AField>())<=0)for(auto M:Z->Skins)M->SetVectorParameterValue(TEXT("Cloth"),FLinearColor(.52f,.57f,.43f)); // faded field cloth: in snow light black legs cannot be read
 Z->NextMove=-1;Z->Gait[0]=NamedTake(TEXT("Soldier_Walk"));Z->Gait[1]=NamedTake(TEXT("Soldier_Run"));Z->Gait[2]=NamedTake(TEXT("Soldier_Ready"));Z->Lean=0;Z->Bias=.02f;Z->TrickCool=1.2f;if(Hosting())return;const auto Rig=FRig::For(Z->Mesh->GetSkeletalMeshAsset());if(!Rig||Z->Weapon)return;const bool Again=BossLap(Z->GetWorld()->GetGameState<AField>())>0;
 auto W=NewObject<UStaticMeshComponent>(Z);if(auto Gun=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Night/Guns/View/SM_Carry5.SM_Carry5"),nullptr,LOAD_NoWarn))W->SetStaticMesh(Gun);
 W->SetCollisionEnabled(ECollisionEnabled::NoCollision);W->SetupAttachment(Z->Mesh,Z->Mesh->GetBoneName(Rig->Bone[SHandR]));W->RegisterComponent();Z->Weapon=W;
 // What makes a rifle into something heavier: a long thick barrel with a shroud, a box of rounds, and the laser under it.
 const FColor Iron(6,6,7),Dull(13,14,13),Green(9,11,6);FGear G;for(int32 i=0;i<8;i++){const float A=2*PI*i/8,B=2*PI*(i+1)/8;const auto P=[&](float X,float Q,float R_){return FVector(X,FMath::Cos(Q)*R_,5.7+FMath::Sin(Q)*R_);};
  G.Quad(P(30,A,2.5f),P(30,B,2.5f),P(58,B,2.5f),P(58,A,2.5f),Iron);G.Quad(P(58,A,2.5f),P(58,B,2.5f),P(58,B,1.5f),P(58,A,1.5f),Dull);G.Quad(P(58,A,1.5f),P(58,B,1.5f),P(76,B,1.5f),P(76,A,1.5f),Iron);G.Quad(P(72,A,2.4f),P(72,B,2.4f),P(79,B,2.4f),P(79,A,2.4f),Dull);}
 G.Block(FVector(9,-6.5,-6),FVector(19,10,15),Green);G.Block(FVector(9,-6.5,2),FVector(20,11,1.4),Dull);G.Block(FVector(40,0,.6),FVector(13,3.4,3.4),Iron);for(const int32 s:{-1,1})G.Block(FVector(55,s*3.4,.2),FVector(20,1.3,1.3),Dull);
 const auto Rigid=[&](FGear& Q,const TCHAR* Look){auto M=NewObject<UProceduralMeshComponent>(Z);TArray<FVector> N;TArray<FVector2D> U;U.Init(FVector2D(.5,.5),Q.P.Num());N.Init(FVector::UpVector,Q.P.Num());for(int32 i=0;i+3<Q.P.Num();i+=4){FVector X=FVector::CrossProduct(Q.P[i+1]-Q.P[i],Q.P[i+2]-Q.P[i]).GetSafeNormal();if((X|((Q.P[i]+Q.P[i+2])*.5-FVector(Q.P[i].X,0,5)))<0)X=-X;for(int32 k=0;k<4;k++)N[i+k]=X;}
  M->CreateMeshSection(0,Q.P,Q.I,N,U,Q.C,TArray<FProcMeshTangent>(),false);if(auto L=LoadObject<UMaterialInterface>(nullptr,Look))M->SetMaterial(0,L);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetupAttachment(W);M->RegisterComponent();};
 Rigid(G,Solid);FGear Dot;LensAt(Dot,FVector(46.7,0,.6),.8f,Again);Rigid(Dot,Glow);
 // A soldier's helmet with a headset, one eye of it lit.
 FGear Hat;constexpr int32 Sides=36,Rows=6;const auto Band=[&](int32 i,float V,float In){const float A=2*PI*i/Sides;return FVector(FMath::Cos(A)*(13.4f-.3f*V-In)+V,FMath::Sin(A)*(11.6f-.3f*V-In),8.5f+6.5f*V);};
 for(int32 i=0;i<Sides;i++){Hat.Quad(Band(i,0,0),Band(i+1,0,0),Band(i+1,1,0),Band(i,1,0),Green);Hat.Quad(Band(i,0,0),Band(i+1,0,0),Band(i+1,0,.7f),Band(i,0,.7f),Green);}
 for(int32 k=0;k<Rows;k++)for(int32 i=0;i<Sides;i++){const auto P=[&](int32 a,int32 b){const float A=2*PI*a/Sides,V=b*PI*.5f/Rows;return FVector(FMath::Cos(A)*13.1*FMath::Cos(V)+1,FMath::Sin(A)*11.3*FMath::Cos(V),15+8.4*FMath::Sin(V));};Hat.Quad(P(i,k),P(i+1,k),P(i+1,k+1),P(i,k+1),Green);}
 for(const int32 s:{-1,1})Hat.Block(FVector(0,s*10.6,5.5),FVector(6,3.4,8),Iron);Hat.Block(FVector(-2,-11.4,18),FVector(1,1,22),Iron);Hat.Block(FVector(13,4,9.6),FVector(3.6,2.2,2.6),Iron);TubeAt(Hat,FVector(16.3,4,7.6),1.45f,.95f,4.6f,1.4f,Iron,FColor(2,2,2));Rounded(Hat.Hang(Z,SHead,Solid,FVector(0,0,8)));
 // What he carried on duty: a vest with a plate and three pouches, and the radio on his back.
 FGear Vest;Vest.Plate(14.6f,18.5f,-62,62,-16,9,.04f,1,Green);for(int32 k=-1;k<=1;k++){Vest.Block(FVector(17-FMath::Abs(k)*1.6,k*8,-11),FVector(4.5,6.4,11),Dull);Vest.Block(FVector(17.6-FMath::Abs(k)*1.6,k*8,-7),FVector(4.6,6.8,2.6),Green);}Vest.Block(FVector(-17,0,-2),FVector(9,20,27),Green);Vest.Block(FVector(-17,0,8),FVector(9.6,20.6,3),Dull);Vest.Block(FVector(-16,-8,26),FVector(.8,.8,34),Iron);Vest.Hang(Z,SSpine2,Solid,FVector::ZeroVector);
 FGear Lens;LensAt(Lens,FVector(15.4,4,7.6),.95f,Again);Lens.Hang(Z,SHead,Glow,FVector(0,0,8));
}
static void OperatorLook(AHollow* Z,float D){
 OpGuest(Z,D);
 auto F=AGunFX::Get(Z);auto A=Cast<UInfectedAnim>(Z->Mesh->GetAnimInstance());const auto Rig=FRig::For(Z->Mesh->GetSkeletalMeshAsset());if(!A||!Rig)return;FMind& M=Of(Z);const uint8 Now_=Z->Mood==Staggered?uint8(GunMoves):Z->Stance;const bool Again=BossLap(Z->GetWorld()->GetGameState<AField>())>0;const FVector Pos=Z->GetActorLocation();
 const FColor Beam=Again?FColor(170,70,255,255):FColor(255,38,22,255);const FLinearColor Tone=Again?FLinearColor(.45f,.12f,1):FLinearColor(1,.10f,.05f);
 // The aim comes a few times a second; between those it glides.
 const FVector Told=Z->Sight;if(M.Was.IsZero()||FVector::DistSquared(M.Was,Told)>FMath::Square(1600.))M.Was=Told;else M.Was=FMath::VInterpTo(M.Was,Told,D,Z->HasAuthority()?30:16);
 if(M.Shown!=Now_){const uint8 Old=M.Shown;M.Shown=Now_;M.Clock=0;M.Foot=0;if(Old==GunSmoke){M.Clouds.Add({Z->Feet()});if(F)F->At(TEXT("DoorHiss"),Pos,1.6f,.9f,2);}
  if(F)switch(Now_){
  case GunSeeks:F->At(BossSound(TEXT("GunSeek"),0,TEXT("Draw")),Pos+FVector(0,0,70),2.2f,1,2);break;
  case GunLocks:F->At(BossSound(TEXT("GunLock"),0,TEXT("Hinge")),Pos+FVector(0,0,70),1.8f,1,2);F->At(TEXT("BoltRifle"),Pos+FVector(0,0,50),1.4f,.8f,2);break;
  case GunWide:F->At(F->Vary(TEXT("Pain"),3),Pos+FVector(0,0,80),1.6f,.7f,2);F->At(TEXT("HitMetal1"),Pos+FVector(0,0,50),1.2f,.7f,2);break;
  case GunHot:if(Soldiers(Z)&&int32(Z->Grip.Y)==HandOpen){F->At(F->Vary(TEXT("Pain"),3),Pos+FVector(0,0,80),1.7f,.7f,2);break;}F->At(TEXT("RayBurn"),Pos+FVector(0,0,50),1.7f,.8f,2);F->At(F->Vary(TEXT("Dry"),3),Pos+FVector(0,0,50),1.8f,.8f,2);break;
  case GunButt:F->At(F->Vary(TEXT("ZombieAttack"),4),Pos+FVector(0,0,80),1.4f,.75f,2);break;
  case GunSmoke:F->At(TEXT("MagOutRifle"),Pos,1.4f,.7f,2);break;}
 }
 M.Clock+=D;const float T=M.Clock,HotTime=GunKit(BossLap(Z->GetWorld()->GetGameState<AField>()),false).Hot;
 // ---- the body: legs where he goes, chest and gun where he aims (SoldierBody.inl)
 const FVector Gun=Pos+FVector(0,0,70);const bool Fires=Now_==GunFires||(Now_==GunWide&&T>.45f&&T<1.8f),Aims=Now_==GunSeeks||Now_==GunLocks||Now_==GunFires||Now_==GunWide;
 FBearing Be;Be.Aim=Aims||Now_==GunMoves||Now_==GunHot?M.Was:FVector::ZeroVector;if(Told.IsZero())Be.Aim=FVector::ZeroVector;const float Runs=FMath::Clamp((Z->LastTravel-150)/200,0.f,1.f);
 Be.Small=Now_==GunHot;Be.Low=Aims||Now_==GunHot||Now_==GunButt?0.f:Now_==GunSmoke?.5f:FMath::Lerp(.3f,.95f,Runs);Be.Kick=Fires?.5f+.5f*FMath::Sin(T*2*PI/GunRate):0;Be.Load=Now_==GunHot&&T<HotTime*.85f?1:0;Be.Trip=.5f-.5f*FMath::Cos(FMath::Clamp((T-.45f)/1.3f,0.f,1.f)*2*PI);
 if(Now_==GunButt)Be.Bash=T<ButtWait?-FMath::Min(1.f,T/ButtWait*1.4f):FMath::Max(0.f,1-(T-ButtWait)*3.5f);Be.Jaw=Now_==GunWide?1.f:.15f;
 // As a soldier he has more to show: knees, looking out, the handgun, his fists (OperatorFight.inl).
 const int32 Told_=Soldiers(Z)?int32(Z->Grip.X):0,Hand=Told_?int32(Z->Grip.Y):0;auto& Body=BodyOf(Z);if(Told_)OperatorShow(Z,Be,Told_,Hand,Now_,D);const bool Small=Be.Gun==2;if(Body.Forced)Be=Body.Force;Soldier(Z,D,Be);
 if(!F)return;const FTransform Piece=Small&&Body.Side.IsValid()?Body.Side->GetComponentTransform():Z->Weapon?Z->Weapon->GetComponentTransform():FTransform(Gun);const FVector Muzzle=Piece.TransformPosition(Small?FVector(17,0,5):FVector(79,0,5.7)),Lens=Piece.TransformPosition(Small?FVector(12,0,1):FVector(49,0,.6));auto Me=Mine(Z);
 // ---- smoke he left behind
 for(int32 i=M.Clouds.Num()-1;i>=0;i--){auto& C=M.Clouds[i];if((C.Age+=D)>6.5f){M.Clouds.RemoveAt(i);continue;}if((C.Next-=D)>0)continue;C.Next=.05f;const float R=FMath::Min(1.f,C.Age*1.6f)*300;
  for(int32 k=0;k<2;k++){const float Q=Any(0,2*PI),O=R*FMath::Sqrt(Any(0,1));Puff(F,C.P+FVector(FMath::Cos(Q)*O,FMath::Sin(Q)*O,Any(20,210)),FVector(Any(-24,24),Any(-24,24),Any(4,28)),Any(50,80),Any(60,110),Any(1.2f,1.9f),FColor(118,122,126,uint8(170*FMath::Min(1.f,(6.5f-C.Age)*.8f))));}}
 if((M.Next-=D)<=0){M.Next=.033f;
  if(Now_==GunSeeks||Now_==GunLocks||Now_==GunFires||(Now_==GunWide&&T<.9f)){ // the laser: thin and searching, then steady, thick and bright
   const bool Set=Now_==GunLocks||Now_==GunFires;const FVector Way=(M.Was-Lens).GetSafeNormal();FVector End=Lens+Way*5200;FHitResult H;const bool Met=Ray(Z->GetWorld(),Lens,End,H);if(Met)End=H.ImpactPoint;const float Beat=Set?(FMath::Sin(T*60)>0?1.f:.55f):.65f+.2f*FMath::Sin(T*23);
   FColor C=Beam;C.A=uint8(255*Beat);Line(F,Lens,End,Set?1.5f:.7f,C,.05f);if(Set)Line(F,Lens,End,.45f,FColor(255,225,220,255),.05f);if(Met){F->Glimmer(End+H.ImpactNormal*12,Tone,Set?900:260,Set?260:150);Hoop(F,End+H.ImpactNormal,Set?5:3,6,1.4f,C);}
   F->Glimmer(Lens+Way*8,Tone,Set?2400:700,Set?520:300);
   // On you: the lens stares straight back.
   if(Me){const FVector E=Me->Eye?Me->Eye->GetComponentLocation():Me->GetActorLocation();if((Way|(E-Lens).GetSafeNormal())>.9985){F->Glimmer(Lens+Way*30,Tone,Set?15000:5200,900);if(!Lit::Calm())Me->Trauma=FMath::Max(Me->Trauma,Set?.22f:.1f);}}
  }
  if(Now_==GunHot&&Hand!=HandOpen){F->Steam(FMath::Lerp(Lens,Muzzle,double(Any(0,1))),FVector(Any(-.3f,.3f),Any(-.3f,.3f),1),1);F->Steam(Muzzle,FVector(Any(-.3f,.3f),Any(-.3f,.3f),1),.8f);F->Glimmer(Muzzle,FLinearColor(1,.32f,.05f),1700*FMath::Max(.15f,1-T/HotTime),330);Line(F,Piece.TransformPosition(FVector(58,0,5.7)),Muzzle,1.8f,FColor(255,86,20,uint8(230*FMath::Max(0.f,1-T/HotTime))),.05f);}
 }
 if(Fires&&(M.Sound-=D)<=0){M.Sound=Small?.3f:GunRate*2;if(Small)F->At(F->Vary(TEXT("ShotPistol"),5),Muzzle,1,Any(.9f,1.f),2);else F->At(F->Vary(TEXT("ShotMarksman"),5),Muzzle,.75f,Any(.58f,.64f),2);if(Eye(Z)<2600)Shake(Z,.24f,1800);F->Eject(5,Piece.TransformPosition(FVector(7,3,6)),Piece.GetUnitAxis(EAxis::Y),FVector::ZeroVector);}
 // Changing the magazine, by ear: out, in, bolt.
 if(Now_==GunHot&&Hand!=HandOpen){static const float When[]={.45f,1.75f,2.3f};static const TCHAR* What[]={TEXT("MagOutRifle"),TEXT("MagInRifle"),TEXT("BoltRifle")};while(M.Foot<3&&T>=When[M.Foot]){F->At(What[M.Foot],Pos+FVector(0,0,40),1.9f,.8f,2);M.Foot++;}}
}
