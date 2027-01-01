// Things that move when they are shot: cabinet doors swing on their hinges and in the end come off, and small
// things on floors, tables and walls are knocked away. All of it is for show. Nothing here has a collider,
// stops a bullet or crosses the network, so each machine moves its own. Included by Ward.cpp.
#ifdef BREAK_LINKED
static void BreakLook(AField* S,const FVector& From,uint8 Weapon,const TArray<FShotMark>& Marks);static void BreakThing(AField* S,AField::FLoose& L,const FVector& Way,const FVector& At,int32 Weapon); // Breakage.inl
#endif
static bool Crosses(const FVector& A,const FVector& B,const FVector& Mid,const FQuat& Q,const FVector& Half,FVector& At){
 if(FMath::PointDistToSegmentSquared(Mid,A,B)>Half.SizeSquared())return false;
 const FVector P=Q.UnrotateVector(A-Mid),E=Q.UnrotateVector(B-Mid);FVector N;float T;FVector H;
 if(!FMath::LineExtentBoxIntersection(FBox(-Half,Half),P,E,FVector::ZeroVector,H,N,T))return false;At=Mid+Q.RotateVector(H);return true;
}
void AField::Shove(FLoose& L,const FVector& Way,const FVector& At,float Force){
 auto F=AGunFX::Get(this);
 if(!L.Body.IsValid()){ // it leaves its set and gets a body of its own
  const auto Set=L.Set.Get();if(!Set||!Set->GetStaticMesh())return;
  auto C=SingleProp(this,Set->GetStaticMesh(),L.Tint,[Set](int32 k){return Set->GetMaterial(k);});C->SetCullDistances(3500,4200);L.Body=C;
  FTransform Gone;Set->GetInstanceTransform(L.Id,Gone,true);Gone.SetScale3D(FVector(.0001));Set->UpdateInstanceTransform(L.Id,Gone,true,true,true);
 }
 const float Heft=FMath::Clamp(float(42/FMath::Max(12.,L.Size.Size()*.5)),.55f,1.7f);
 L.V=L.V*.4f+Way*Force*Heft*FMath::FRandRange(.85f,1.2f)+FVector(0,0,Force*Heft*FMath::FRandRange(.35f,.65f));
 L.Spin=(FVector::CrossProduct(At-L.P,Way)*.28f+FVector::CrossProduct(FVector::UpVector,Way)*4+FMath::VRand()*2.5f)*Heft;L.Spin=L.Spin.GetClampedToMaxSize(15);
 L.Live=true;L.Settling=false;L.Age=0;L.Bounces=0;if(L.Kind==3&&L.Hiss<=0)L.Hiss=2.6f;
 if(F)F->At(F->Vary(L.Kind==2?TEXT("HitWood"):TEXT("HitMetal"),2),At,.9f,FMath::FRandRange(.9f,1.15f));
}
void AField::Knock(const FVector& From,uint8 Weapon,const TArray<FShotMark>& Dents){
 auto F=AGunFX::Get(this);if(F)F->Aim(From,Weapon);
#ifdef BREAK_LINKED
 BreakLook(this,From,Weapon,Dents);
#endif
 if(!Loose.Num()&&!Swings.Num())return;const float Force=Weapon==3?250:Weapon==5?230:Weapon==0?190:200;TArray<int32,TInlineAllocator<8>> Moved;
 for(int32 m=0;m<Dents.Num();m++){
  const FVector Way=(FVector(Dents[m].Point)-From).GetSafeNormal(),End=FVector(Dents[m].Point)+Way*7;FVector At;
  for(int32 i=0;i<Loose.Num();i++)if(Loose[i].Kind!=255&&!Moved.Contains(i)&&Crosses(From,End,Loose[i].P,Loose[i].Q,Loose[i].Size*.5+FVector(1),At)){
   Moved.Add(i);auto& L=Loose[i];const FQuat Q=L.Q;const FVector P=Q.UnrotateVector(At-L.P)/L.Size.ComponentMax(FVector(1)); // the side it went in by
   const int32 Side=FMath::Abs(P.X)>FMath::Abs(P.Y)?(FMath::Abs(P.X)>FMath::Abs(P.Z)?0:2):FMath::Abs(P.Y)>FMath::Abs(P.Z)?1:2;FVector N=FVector::ZeroVector;N[Side]=P[Side]<0?-1:1;const double Cap=FMath::Min(L.Size[(Side+1)%3],L.Size[(Side+2)%3])*.45;
#ifdef BREAK_LINKED
   if(L.Kind>=5){BreakThing(this,L,Way,At,Weapon);continue;}
#endif
   Shove(L,Way,At,Force);if(F&&L.Body.IsValid()){L.Body->SetWorldTransform(FTransform(L.Q,L.P-L.Q.RotateVector(L.Mid),FVector(L.Scale)));F->Stick(L.Body.Get(),At,Q.RotateVector(N),L.Kind==2?ESurface::Wood:ESurface::Metal,float(L.Size[Side]),float(Cap));}}
  if(Weapon!=3&&m)continue; // one bullet through several bodies still pushes a door once
  for(int32 i=Swings.Num()-1;i>=0;i--){
   auto& D=Swings[i];const auto Door=D.Door.Get();if(!Door){Swings.RemoveAtSwap(i);continue;}
   const FTransform T=Door->GetComponentTransform();const FVector Mid(D.Size.X*.5,0,D.Size.Z*.5+2);if(!Crosses(From,End,T.TransformPosition(Mid),T.GetRotation(),D.Size*.5+FVector(0,1.5,0),At))continue;
   // Farther from the hinge it turns more easily.
   const float Turn=float(FVector::DotProduct(FVector::CrossProduct(At-T.GetLocation(),Way),T.GetUnitAxis(EAxis::Z))/D.Size.X);
   D.Speed=FMath::Clamp(D.Speed+Turn*(Weapon==3?2.6f:7.5f),-12.f,12.f);D.Live=true;D.Hits++;if(F){const FVector N=T.GetUnitAxis(EAxis::Y);F->Stick(Door,At,(N|Way)>0?-N:N,ESurface::Metal,float(D.Size.Y),float(FMath::Min(D.Size.X,D.Size.Z)*.45));}if(F)F->At(F->Vary(TEXT("HitMetal"),2),At,1.f,FMath::FRandRange(.75f,.9f));
   if(D.Hits<(Weapon==3?14:7))continue;
   FLoose L;L.Body=Door;L.Size=D.Size;L.Mid=Mid;L.Q=T.GetRotation();L.P=T.TransformPosition(Mid);Swings.RemoveAtSwap(i);Shove(L,Way,At,240);Loose.Add(L); // the hinges give
  }
 }
}
void AField::StepLoose(float D){
 D=FMath::Min(D,.05f);if(D<=0)return;auto F=AGunFX::Get(this);const FCollisionObjectQueryParams Fixed(ECC_WorldStatic);
 for(auto& S:Swings)if(S.Live)if(auto Door=S.Door.Get()){
  S.Angle+=S.Speed*D;S.Speed*=FMath::Exp(-1.15f*D);constexpr float Wide=2.55f;
  if(S.Angle<0||S.Angle>Wide){if(F&&FMath::Abs(S.Speed)>1.2f)F->At(F->Vary(TEXT("HitMetal"),2),Door->GetComponentLocation(),FMath::Min(.7f,FMath::Abs(S.Speed)*.1f),.65f);S.Angle=FMath::Clamp(S.Angle,0.f,Wide);S.Speed*=-.5f;}
  else if(F&&FMath::Abs(S.Speed)>.5f&&FMath::FRand()<D*.7f)F->At(TEXT("Hinge"),Door->GetComponentLocation(),.35f,FMath::FRandRange(.85f,1.15f));
  if(FMath::Abs(S.Speed)<.03f)S.Live=false;Door->SetWorldTransform(FTransform(FQuat(FVector::UpVector,S.Angle))*S.Hinge);
 }
 for(auto& L:Loose){
  if(L.Hiss>0){L.Hiss-=D;if(F){const FVector Way=(L.Q.GetUpVector()+FMath::VRand()*.35f).GetSafeNormal();for(int32 i=0;i<2;i++)F->Steam(L.P+L.Q.GetUpVector()*L.Size.Z*.4,Way,FMath::Min(1.f,L.Hiss));if(L.Live&&!L.Settling)L.V-=Way*420*D;}}
  if(!L.Live)continue;const auto Body=L.Body.Get();if(!Body){L.Live=false;continue;}
  if(L.Settling){
   L.Still+=D;const float K=FMath::Clamp(L.Still/.17f,0.f,1.f),E=K*K*(3-2*K);L.Q=FQuat::Slerp(L.Was,L.Goal,E);L.P.Z=FMath::Lerp(L.FromZ,L.ToZ,E);if(K>=1)L.Live=false;
  }else{
   L.Age+=D;L.V.Z-=980*D;const float Turn=float(L.Spin.Size());if(Turn>.01f)L.Q=(FQuat(L.Spin/Turn,Turn*D)*L.Q).GetNormalized();
   const FVector Go=L.V*D,Dir=Go.GetSafeNormal();const double Round=FMath::Max(1.2,L.Size.GetMin()*.5);FHitResult H;
   if(GetWorld()->LineTraceSingleByObjectType(H,L.P,L.P+Go+Dir*Round,Fixed)&&!H.bStartPenetrating){
    const FVector N=H.ImpactNormal;const double In=L.V|N;L.P=H.ImpactPoint+N*Round;
    if(In<0){L.V-=N*In*1.34;L.V-=(L.V-N*(L.V|N))*.3;L.Spin=L.Spin*.55f+FVector::CrossProduct(N,L.V)*.02f;}
    if(F&&In<-70&&L.Bounces<4){
     const float Loud=FMath::Clamp(float(-In)/600,.12f,.8f);
     if(L.Kind==4&&!L.Bounces){F->At(TEXT("Wreck"),L.P,1.f,FMath::FRandRange(.94f,1.06f));F->Embers(L.P,.6f);}else F->At(F->Vary(L.Kind==2?TEXT("HitWood"):TEXT("HitMetal"),2),L.P,Loud,FMath::FRandRange(.7f,.95f));}
    L.Bounces++;
    if(N.Z>.6&&(L.V.Size()<150||L.Bounces>7)){ // it lies down on whichever side is nearest the floor
     int32 Side=2;double Best=0;for(int32 i=0;i<3;i++){const double V=L.Q.RotateVector(FVector(i==0,i==1,i==2)).Z;if(FMath::Abs(V)>FMath::Abs(Best)){Best=V;Side=i;}}
     const FVector Axis=L.Q.RotateVector(FVector(Side==0,Side==1,Side==2))*(Best<0?-1:1);L.Was=L.Q;L.Goal=FQuat::FindBetweenNormals(Axis,N)*L.Q;L.FromZ=float(L.P.Z);L.ToZ=float(H.ImpactPoint.Z+L.Size[Side]*.5);L.Still=0;L.Settling=true;}
   }else L.P+=Go;
   if(L.Age>9)L.Live=false;
  }
  Body->SetWorldTransform(FTransform(L.Q,L.P-L.Q.RotateVector(L.Mid),FVector(L.Scale)));
 }
}
void AField::Fling(const FVector& P,const FQuat& Q,const FVector& V){
 auto Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Night/Props/P_tablet.P_tablet"),nullptr,LOAD_NoWarn);if(!Mesh)return;
 int32 Old=-1,Num=0;for(int32 i=0;i<Loose.Num();i++)if(Loose[i].Kind==4){if(Old<0)Old=i;Num++;}
 if(Num>=5){if(auto B=Loose[Old].Body.Get())B->DestroyComponent();Loose.RemoveAt(Old);}
 FLoose L;L.Kind=4;L.Size=FVector(33,20,3.2);L.Mid=FVector(0,0,1.6);L.P=P;L.Q=Q;L.V=V;L.Spin=Q.GetAxisX()*FMath::FRandRange(7.f,10.f)+Q.GetAxisZ()*FMath::FRandRange(-4.f,-2.f);L.Live=true;
 L.Body=SingleProp(this,Mesh,FLinearColor::White,[Mesh](int32 k){return Mesh->GetMaterial(k);});L.Body->SetWorldTransform(FTransform(Q,P-Q.RotateVector(L.Mid)));Loose.Add(L);
}
