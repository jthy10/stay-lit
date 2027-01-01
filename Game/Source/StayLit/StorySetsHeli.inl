 // ---- the helicopter ----------------------------------------------------------------------------
 // Own space: X where the nose points, Y right, the ground between the skids is zero. The side door is on the right, its opening centred at
 // (24,110), sill 78 high; it slides back 130 to open. Where it flies is a pure function of the time since the scene's event, so every machine
 // sees the same and a skipped scene can go straight to the end.
 struct FHeliPose {FVector P=FVector::ZeroVector;FRotator R=FRotator::ZeroRotator;float Spin=0;bool Seen=true,Beam=false;};
 static float HeliEase(float U){U=FMath::Clamp(U,0.f,1.f);return U*U*(3-2*U);}
 static FHeliPose HeliFar(float T){ // from 250 m ahead to a hover over the pad's left front corner in 9 s; it turns its nose round in the last third
  const FVector A(22000,-9000,6000),B(400,-300,1500);const float U=FMath::Clamp(T/9,0.f,1.f),S=1-FMath::Pow(1-U,2.3f),V=FMath::Pow(1-U,1.3f);FHeliPose H;H.P=FMath::Lerp(A,B,S);H.P+=FVector(18*FMath::Sin(T*1.1f),24*FMath::Sin(T*.8f+1),14*FMath::Sin(T*1.7f))*U;
  H.R=FRotator(-9*V+11*FMath::Sin(PI*FMath::Clamp((U-.45f)/.55f,0.f,1.f)),FMath::Lerp(158.f,24.f,HeliEase((T-5.4f)/3.6f)),-13*FMath::Sin(PI*HeliEase((T-5.4f)/3.6f)));H.Spin=1;H.Beam=true;return H;
 }
 static FHeliPose HeliLand(float T,float Before){ // down in 5.2 s against the wind: the right skid at 4.3, the left at 5.2
  const FHeliPose A=HeliFar(Before);FHeliPose H;const float K=HeliEase(T/4.1f),Roll=3*HeliEase((T-2.6f)/1.5f)*(1-HeliEase((T-4.45f)/.75f)),Sway=HeliEase(T/.8f)*(1-HeliEase((T-3)/1.2f));
  H.P=FVector(FMath::Lerp(A.P.X,0.,K),FMath::Lerp(A.P.Y,0.,K),A.P.Z*FMath::Square(1-FMath::Clamp(T/4.3f,0.f,1.f)))+FVector(20*FMath::Sin(T*2.1f),34*FMath::Sin(T*1.6f),0)*Sway;H.P.Z+=110*FMath::Sin(FMath::DegreesToRadians(Roll));
  H.R=FRotator(FMath::Lerp(A.R.Pitch,0.,HeliEase(T/1.5f))+4*FMath::Sin(PI*FMath::Clamp(T/4.1f,0.f,1.f)),A.R.Yaw*(1-HeliEase(T/3.4f)),FMath::Lerp(A.R.Roll,0.,HeliEase(T/1.2f))+4*FMath::Sin(T*1.9f)*Sway+Roll);H.Spin=1;H.Beam=T<3.6f;return H;
 }
 static FHeliPose HeliUp(float T){ // twelve metres in 5 s, then nose down and away over the edge
  FHeliPose H;const float U=FMath::Max(0.f,T-5),A=FMath::Min(T,5.f);const FVector Way=FVector(3600,500,0).GetSafeNormal();H.P=Way*(300*U*U)+FVector(16*FMath::Sin(A*1.7f),22*FMath::Sin(A*1.3f),0)*HeliEase(A/2);
  H.P.Z=48*A*A+1000*(1-FMath::Exp(-U/2.4f))+60*U;H.R=FRotator(-14*HeliEase((T-4)/2),8*HeliEase((T-3)/3),3*FMath::Sin(A*1.4f)*HeliEase(A)*(1-HeliEase(U)));H.Spin=1;H.Beam=T>2.5f;H.Seen=T<25;return H;
 }
 // Flying false: it stands on its pad under snow, rotor still. True: not there until the scene calls it.
 void Helicopter(FVector P,float Yaw,bool Flying){
  if(!Tale())return;Listen();struct FSeat {const TCHAR* N;FVector P;float Yaw;};
  static const FSeat Seats[]={{TEXT("heli_door_edge"),{24,104,78},90},{TEXT("heli_seat_1"),{-52,30,78},0},{TEXT("heli_seat_2"),{-10,74,78},90},{TEXT("heli_seat_3"),{58,74,78},90},{TEXT("heli_seat_4"),{-52,-34,78},0},{TEXT("heli_pilot"),{142,40,78},0},{TEXT("heli_window"),{24,102,142},90}};
  {FTurn T(*this,P,Yaw);
   Mark(TEXT("heli_door"),FVector(24,190,0),-90);
   for(const auto& S:Seats)Mark(S.N,S.P,S.Yaw);
   if(!Flying){Solid(FVector(40,0,120),FVector(420,226,240),0,TEXT("Metal"));Solid(FVector(-420,0,190),FVector(500,60,90),0,TEXT("Metal"));}}
  if(Blind||Baking())return;auto Pivot=Part<USceneComponent>(Root,At(P));Pivot->SetMobility(EComponentMobility::Movable);Pivot->SetRelativeRotation(F.GetRotation()*FRotator(0,Yaw,0).Quaternion());Pivot->ComponentTags.Add(TEXT("heli"));
  // Models look to their own -Y; a quarter turn makes that the nose.
  const FRotator Q(0,90,0);const bool Out=!Flying;const auto Bit=[&](const TCHAR* N,FVector At_){auto C=Thing(N,At_,Q,N,Pivot,Out,60000);return C;};
  Bit(TEXT("heli_body"),FVector::ZeroVector);Bit(TEXT("heli_cabin"),FVector::ZeroVector);Bit(TEXT("heli_glass"),FVector::ZeroVector);auto Door=Bit(TEXT("heli_side_door"),FVector::ZeroVector);auto Rotor=Bit(TEXT("heli_rotor"),FVector(0,0,322));auto Tail=Bit(TEXT("heli_tail_rotor"),FVector(-742,-30,262));auto Blur=Bit(TEXT("heli_blur"),FVector(0,0,330));
  if(Blur)Blur->SetVisibility(false);
  for(const auto& S:Seats){auto& M=Field->Marks.Add(FName(S.N));M.P=S.P;M.Yaw=S.Yaw;M.On=Pivot;} // from here on they ride with it
  auto Beam=NewObject<USpotLightComponent>(Field);Beam->SetupAttachment(Pivot);Beam->SetMobility(EComponentMobility::Movable);Beam->SetRelativeLocation(FVector(196,0,45)); /* below the glass (49 to 51), which would stand in its own light */ Beam->SetIntensityUnits(ELightUnits::Candelas);Beam->SetIntensity(90000);Beam->SetAttenuationRadius(9000);Beam->SetInnerConeAngle(5);Beam->SetOuterConeAngle(9);Beam->SetLightColor(FColor(226,236,255));Beam->SetVolumetricScatteringIntensity(1.6f);Beam->SetCastShadows(true);Beam->RegisterComponent();Beam->SetVisibility(false);
  const auto Lamp_=[&](FVector A,FColor C,float Rd,float Power){auto L=NewObject<UPointLightComponent>(Field);L->SetupAttachment(Pivot);L->SetMobility(EComponentMobility::Movable);L->SetRelativeLocation(A);L->SetLightColor(C);L->SetAttenuationRadius(Rd);L->SetIntensity(Power);L->SetCastShadows(false);L->RegisterComponent();return L;};
  auto Cabin=Lamp_(FVector(10,10,196),FColor(255,196,140),260,900);auto Red=Lamp_(FVector(98,-122,113),FColor(255,30,18),150,60),Green=Lamp_(FVector(98,122,113),FColor(40,255,90),150,60),Flash=Lamp_(FVector(-600,0,330),FColor(255,60,40),900,0);
  const FTransform Pad(Pivot->GetRelativeRotation(),Pivot->GetRelativeLocation());
  Alive([=,W=TWeakObjectPtr<USceneComponent>(Pivot),Turn=0.f,Slid=Flying?0.f:1.f,Shown=true,Fast=false](AField* S,const FVector&,float D) mutable{
   if(!W.IsValid())return;const double Now=S->GetWorld()->GetTimeSeconds();const auto Ago=[&](const TCHAR* N){const auto A=HeardAt().Find(FName(N));return A?float(Now-*A):-1.f;};const bool Film=Filming(S);
   const float Far_=Ago(TEXT("heli_far")),Land=Ago(TEXT("heli_land")),Shut=Ago(TEXT("heli_shut")),Up=Ago(TEXT("heli_up"));FHeliPose H;
   if(Flying){
    // A scene that was skipped fires what is left of it in one moment and ends: then only the last state counts.
    if(Up>=0)H=HeliUp(!Film&&Up<2?99:Up);else if(Land>=0)H=HeliLand(Film?Land:99,FMath::Min(9.f,Far_>=0?Far_-Land:9.f));else if(Far_>=0)H=HeliFar(Film?Far_:99);else H.Seen=false;
   }
   if(H.Seen!=Shown){Shown=H.Seen;W->SetVisibility(Shown,true);Fast=false;if(Blur)Blur->SetVisibility(false);}if(!Shown)return;
   if(Flying){W->SetRelativeLocationAndRotation(Pad.TransformPosition(H.P),Pad.GetRotation()*H.R.Quaternion());}
   // Over half speed the eye sees a disc and no blades.
   if(H.Spin>0){Turn=FMath::Fmod(Turn+D*H.Spin*2340,360.f);if(Rotor)Rotor->SetRelativeRotation(FRotator(0,90+Turn,0));if(Tail)Tail->SetRelativeRotation(FRotator(FMath::Fmod(Turn*5,360.f),90,0));}
   if(Fast!=(H.Spin>.5f)){Fast=!Fast;if(Blur)Blur->SetVisibility(Fast);}
   const float Want=Shut>=0?1-HeliEase(Shut/.75f):(Flying?1.f:0.f);if(Door)Door->SetRelativeLocation(FVector(-130*Want,Want>0?9*FMath::Min(1.f,Want*6):0,0));
   if(Beam->IsVisible()!=H.Beam)Beam->SetVisibility(H.Beam);if(H.Beam){const FVector Aim=Up>=0?FVector(0,FMath::Lerp(-900.,900.,FMath::Clamp((Up-2.5)/3.5,0.,1.)),0):FVector(160*FMath::Sin(Now*.9),130*FMath::Sin(Now*.7+1),0)-FVector(FMath::Max(0.f,300-Far_*40),0,0);const FVector From=Pad.InverseTransformPosition(W->GetRelativeTransform().TransformPosition(Beam->GetRelativeLocation()));Beam->SetRelativeRotation(H.R.Quaternion().Inverse()*(Aim-From).ToOrientationQuat());}
   Flash->SetIntensity(Flying&&FMath::Fmod(Now,1.1)<.09?5200:0);const float Lit=Flying?1:0;Cabin->SetIntensity(900*Lit);Red->SetIntensity(60*Lit);Green->SetIntensity(60*Lit); // weak: people stand half a metre from them in the farewell
  });
 }
