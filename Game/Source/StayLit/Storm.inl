// The thunderstorm over Rockledge: rain in two depths that lamps and torches light up, and lightning
// that strikes in several strokes, lights the whole sky and leaves a channel you can see.
// Included by Ward.cpp before Atmosphere.inl.
static USceneComponent* Downpour(USceneComponent* Root,FAtmosphere* Air){
 auto Look=AirLook(TEXT("M_Downpour"));if(!Look)return Drizzle(Root);
 FRandomStream R(74159);const auto Dyn=[&](float Near,float Thick){auto D=UMaterialInstanceDynamic::Create(Look,Root);D->SetScalarParameterValue(TEXT("Near"),Near);D->SetScalarParameterValue(TEXT("Thick"),Thick);Air->Falls.Add(D);return D;};
 const auto Streaks=[&](FBatch& B,int Count,double In,double Out,double High,float H0,float H1,float W0,float W1){
  for(int i=0;i<Count;i++){
   const double A=R.FRandRange(0,2*PI),D=FMath::Sqrt(FMath::Lerp(In*In,Out*Out,double(R.FRand())));const FVector C(FMath::Cos(A)*D,FMath::Sin(A)*D,High);
   // Far streaks face the middle; close ones face anywhere, since you walk among them.
   const double Turn=In>0?A+PI*.5:R.FRandRange(0,PI);const float Wide=R.FRandRange(W0,W1);const FVector X=FVector(FMath::Cos(Turn),FMath::Sin(Turn),0)*Wide,L=FVector(-.28,-.1214,1)*R.FRandRange(H0,H1);
   const FColor Col(uint8(R.RandRange(0,255)),uint8(R.RandRange(0,255)),uint8(R.RandRange(60,255)),uint8(Wide*100));const int J=B.P.Num(); // the normal and alpha carry the side and width of the streak: M_Downpour widens what is thinner than a pixel
   for(int k=0;k<4;k++){const int U=k&1,V=k>>1;B.P.Add(C+X*(2*U-1)+L*(2*V-1));B.UV.Add(FVector2D(U,V));B.N.Add(X.GetSafeNormal());B.C.Add(Col);}B.I.Append({J,J+1,J+2,J+2,J+1,J+3});
  }};
 FBatch Close;Streaks(Close,15000,0,1750,700,13,34,.20f,.42f);
 FBatch Rings; // the rings on the ground are a piece of their own: Air.inl hides them while a scene looks down from high above
 for(int i=0;i<3000;i++){const FVector C(R.FRandRange(-1580,1580),R.FRandRange(-1580,1580),.86);const FColor Col(uint8(R.RandRange(0,255)),uint8(R.RandRange(0,255)),0);const float Rad=R.FRandRange(5,14);
  for(int k=0;k<=8;k++){const double A=k*2*PI/8;const int J=Rings.P.Num();Rings.P.Add(C);Rings.P.Add(C+FVector(FMath::Cos(A),FMath::Sin(A),0)*Rad);Rings.UV.Add(FVector2D(0,0));Rings.UV.Add(FVector2D(0,1));for(int n=0;n<2;n++){Rings.N.Add(FVector::UpVector);Rings.C.Add(Col);}if(k)Rings.I.Append({J-2,J-1,J+1});}}
 FBatch Away;Streaks(Away,7600,1500,4300,700,60,150,.7f,1.7f);
 auto M=Close.Draw(Root,14,FVector::ZeroVector,0,false,Dyn(70,Tune(TEXT("RainNear="),1.45f)));auto N=Away.Draw(M,14,FVector::ZeroVector,0,false,Dyn(420,Tune(TEXT("RainFar="),.95f)));auto O=Rings.Draw(M,14,FVector::ZeroVector,0,false,Dyn(70,Tune(TEXT("RainNear="),1.45f)));if(O)O->ComponentTags.Add(TEXT("Rings"));
 for(auto C:{M,N,O})if(C){C->SetCastShadow(false);C->bAffectDynamicIndirectLighting=false;C->TranslucencySortPriority=C==N?-1:0;}return M;
}
// A channel from the cloud to the ground: a jagged line with a few branches that give up on the way.
static UProceduralMeshComponent* Channel(AField* Field,const FVector& Foot,const FVector& Eye,float High,UMaterialInstanceDynamic*& Look){
 auto Base=AirLook(TEXT("M_Bolt"));if(!Base)return nullptr;FBatch B;const FVector Side=FVector::CrossProduct(FVector::UpVector,(Eye-Foot).GetSafeNormal2D());
 const auto Line=[&](auto& Self,FVector A,FVector Z,float W,float Bright,int Deep)->void{
  const int N=Deep?9:26;FVector Was=A;const double Step=(Z-A).Size()/N;
  for(int i=1;i<=N;i++){const double U=double(i)/N;FVector P=FMath::Lerp(A,Z,U);if(i<N)P+=Side*FMath::FRandRange(-1.f,1.f)*Step*.62+FVector(0,0,FMath::FRandRange(-.25f,.25f)*Step);
   const FVector D=(P-Was).GetSafeNormal(),X=FVector::CrossProduct(D,(Eye-Was).GetSafeNormal()).GetSafeNormal()*W*(Deep?1-U*.7:1.),O=D*W*.25;const int J=B.P.Num();const uint8 K=uint8(255*FMath::Clamp(Bright*(Deep?1-.8*U:1.),0.,1.));
   B.P.Append({Was-X-O,Was+X-O,P-X+O,P+X+O});B.UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(0,1),FVector2D(1,1)});for(int k=0;k<4;k++){B.N.Add(FVector::UpVector);B.C.Add(FColor(K,K,K));}B.I.Append({J,J+1,J+2,J+2,J+1,J+3});
   if(Deep<2&&i>2&&i<N-3&&FMath::FRand()<(Deep?.12f:.26f)){const double Run=(Z-A).Size()*FMath::FRandRange(.12f,.34f)*(Deep?.5:1.);Self(Self,P,P+Side*Run*(FMath::RandBool()?.75:-.75)-FVector(0,0,Run*.8),W*.55f,Bright*.6f,Deep+1);}
   Was=P;}};
 Line(Line,Foot+FVector(0,0,High)+Side*FMath::FRandRange(-900.f,900.f),Foot,34,1,0);
 Look=UMaterialInstanceDynamic::Create(Base,Field);auto M=B.Draw(Field->GetRootComponent(),14,FVector::ZeroVector,0,false,Look);if(M){M->SetCastShadow(false);M->SetBoundsScale(1);}return M;
}
// Near: overhead, with the crack on top of the flash. Otherwise somewhere behind the town.
void FAtmosphere::Strike(AField* Field,const FVector& Eye,bool Near,float Loud){
 auto World=Field->GetWorld();Strokes.Reset();float At=0;const bool Calm=Lit::Calm();const int N=Calm?1:FMath::RandRange(2,Near?5:4);for(int i=0;i<N;i++){Strokes.Add(FVector2f(At,(Calm?.35f:Near?1.f:.62f)*(i?FMath::FRandRange(.45f,1.f):.8f)));At+=FMath::FRandRange(.05f,.17f);}StrokeClock=0;
 if(auto Old=Trace.Get())Old->DestroyComponent();TraceLook.Reset();
 if(Near||FMath::FRand()<.6f){
  // Mostly ahead of whoever is watching: a strike behind you is only a flash.
  const float Yaw=Field->GetWorld()->GetFirstPlayerController()?Field->GetWorld()->GetFirstPlayerController()->GetControlRotation().Yaw+FMath::FRandRange(-75.f,75.f):FMath::FRandRange(0.f,360.f);const double Far=Near?FMath::FRandRange(3800.f,5600.f):FMath::FRandRange(8000.f,12000.f);
  UMaterialInstanceDynamic* L=nullptr;if(auto M=Channel(Field,FVector(Eye.X,Eye.Y,0)+FRotator(0,Yaw,0).Vector()*Far,Eye,Near?5200:9000,L)){Trace=M;TraceLook=L;}
 }
 TWeakObjectPtr<AField> Weak(Field);const auto Later=[&](float Wait,FString Name,float V,float Pitch){FTimerHandle T;World->GetTimerManager().SetTimer(T,FTimerDelegate::CreateLambda([Weak,Name,V,Pitch](){if(Weak.IsValid())if(auto W=MapSound(Name))UGameplayStatics::PlaySound2D(Weak.Get(),W,V,Pitch);}),FMath::Max(.01f,Wait),false);};
 const float Muted=(Cover>.7f?.5f:1.f)*FMath::Min(Loud,1.6f);if(Loud<=0)return;
 if(Near){Later(FMath::FRandRange(.05f,.35f),FString::Printf(TEXT("Thunder%d"),FMath::RandRange(0,1)),.95f*Muted,FMath::FRandRange(1.f,1.2f));Later(FMath::FRandRange(.5f,.9f),FString::Printf(TEXT("Storm%d"),FMath::RandRange(0,3)),.8f*Muted,FMath::FRandRange(.85f,1.f));}
 else Later(FMath::FRandRange(.9f,3.2f),FString::Printf(TEXT("Storm%d"),FMath::RandRange(0,3)),.62f*Muted,FMath::FRandRange(.8f,1.02f));
}
void FAtmosphere::Thunderstorm(AField* Field,const FVector& Eye,float D,float Loud){
 if((Storm-=D)<=0){static const float Every=Tune(TEXT("StormEvery="),0);Storm=Every>0?Every:FMath::FRandRange(7.f,21.f);Strike(Field,Eye,FMath::FRand()<.4f,Loud);}
 if(Flash>=1){Flash=0;Strike(Field,Eye,true,0);} // someone called for one: the opening of a night, or a nuke
 static const bool Held=FParse::Param(FCommandLine::Get(),TEXT("HoldBolt"));
 StrokeClock+=D;float Lit=0;for(const auto& S:Strokes){const float T=StrokeClock-S.X;if(T>=0)Lit=FMath::Max(Lit,S.Y*FMath::Exp(-T*(T<.05f?3:11)));}if(Lit<.01f)Lit=0;if(Held&&Strokes.Num())Lit=.8f;
 if(Lit==LitWas)return;LitWas=Lit;const float Open=Below?0.f:FMath::Lerp(1.f,.35f,Cover);
 // The sky is the lamp: cloud, haze and rain all catch it, and the light that throws the shadows is the moon's own.
 if(Moon.IsValid())Moon->SetIntensity(MoonPower+Lit*Open*Tune(TEXT("BoltMoon="),9));
 if(Dome.IsValid())Dome->SetScalarParameterValue(TEXT("Level"),SkyPower+Lit*Tune(TEXT("BoltSky="),5));
 if(Fog.IsValid())Fog->SetInscatteringTextureTint(FogTint*(1+Lit*Tune(TEXT("BoltFog="),9)));
 for(auto& W:Falls)if(auto M=W.Get())M->SetScalarParameterValue(TEXT("Flash"),Lit*.5f);
 if(auto L=TraceLook.Get())L->SetScalarParameterValue(TEXT("Power"),Lit);if(Lit<=0)if(auto T=Trace.Get()){T->DestroyComponent();Trace.Reset();}
}
