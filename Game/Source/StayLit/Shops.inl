// The armory and the clinic: small shops far from the start. What they look like, for every map that has one. Included by Ward.cpp after TransitStop.inl.
//
// FarShop() builds one of a given kind. ChanceShop() builds one that can be either: walls, counter, lamp and all collision once, and the
// parts that differ for both kinds, as components tagged ShopArmory and ShopClinic, which AField::ShowShop() shows or hides.
// Shop space: P is on the floor where the customer stands, facing the counter, which lies towards +Y. The counter starts at y=56 and
// the back wall ends at y=246; the width is W plus 20. Under a roof of its own it is 345 high and the sign reaches 410.
enum class EShop:uint8 {Town,Camp,Snow,Metro};
struct FShopKit:FStopKit {
 struct FShopLook {int Wall,Roof;FColor Wt,Rt,Post;};
 static const FShopLook& ShopLook(EShop S){static const FShopLook L[]={{TRust,TDark,FColor(84,92,96),FColor(46,47,48),FColor(58,64,68)},{TWood,TShingle,FColor(118,94,66),FColor(92,86,78),FColor(88,68,48)},{TMetal,TSnow,FColor(148,158,162),FColor(186,196,208),FColor(92,102,108)},{TSubway,TMetal,FColor(205,200,182),FColor(74,80,76),FColor(38,70,58)}};return L[int(S)];}
 float ShopEave=0; // how far the shop's own awning reaches out, set by ShopBody(): the sign hangs on its edge
 bool Fitting=false; // on while the parts of one kind are being drawn
 // Everything Draw makes ends up in components with this tag, and nothing of it in a baked piece. No collision may be built in there.
 void Fitted(const TCHAR* Tag,TFunctionRef<void()> Draw){
  if(Blind||Baking())return;FOwn Own(*this,FVector::ZeroVector);const int Was=Root->GetAttachChildren().Num(),Hard=Colliders;TMap<int32,FBatch> Loose;
  {TGuardValue<bool> G(Fitting,true);Into=&Loose;Draw();Into=nullptr;}UE_CLOG(Hard!=Colliders,LogTemp,Error,TEXT("SHOP %s adds %d colliders the server does not have"),Tag,Colliders-Hard);
  for(auto& Pair:Loose)if(auto M=Pair.Value.Draw(Root,Layer(Pair.Key),FVector::ZeroVector,0,false,Paint(Pair.Key))){M->SetCastShadow(false);M->SetCullDistance(7000);if(Pair.Key==TGrime)M->SetTranslucentSortPriority(1);}
  const auto& All=Root->GetAttachChildren();for(int i=Was;i<All.Num();i++)if(All[i])All[i]->ComponentTags.Add(Tag);
 }
 // A model that may be one of those parts.
 void Piece(const TCHAR* Name,FVector P,float Yaw=0,float Scale=1){
  if(!Fitting){Model(Name,P,Yaw,Scale,Worn());return;}
  const FColor C=Worn();if(!Far(F.TransformPosition(P)))Stand(Root,Name,F.TransformPosition(P),F.Rotator().Yaw+Yaw,Scale,C);
 }
 void Beacon(FVector P,FColor A,FColor B,float Rate){ // turns from one colour to the other, or breathes when they are the same
  auto L=Light(P,A,3600,24000,2.6f);if(Blind||Baking())return;L->SetMobility(EComponentMobility::Movable);L->MaxDrawDistance=15000;L->MaxDistanceFadeRange=2500;L->MarkRenderStateDirty();
  if(Air.IsValid())Air->Live.Add([Wl=TWeakObjectPtr<UPointLightComponent>(L),Ca=FLinearColor::FromSRGBColor(A),Cb=FLinearColor::FromSRGBColor(B),Two=A!=B,Rate](AField* S,const FVector&,float){if(!Wl.IsValid())return;
   const float C=FMath::Sin(S->GetWorld()->GetTimeSeconds()*Rate);if(Two)Wl->SetLightColor(C>0?Ca:Cb);Wl->SetIntensity(24000*(Two?.25f+.75f*FMath::Abs(C):.8f+.2f*C));});
 }
 // Welded mesh in a steel frame on the plane y=0, from X0 to X1. Bullets pass, people do not.
 void Mesh(float X0,float X1,float Z0,float Z1,FColor C){
  const float W=X1-X0,X=(X0+X1)*.5f;const int N=FMath::Max(1,int(W/150));{TGuardValue<int> G(Band,1);for(float U=X0+24;U<X1-6;U+=24)Tube(TMetal,FVector(U,0,Z0),FVector(U,0,Z1),.7f,.7f,4,C,false);for(float Z=Z0+24;Z<Z1-6;Z+=24)Tube(TMetal,FVector(X0,1,Z),FVector(X1,1,Z),.7f,.7f,4,C,false);}
  for(float Z:{Z0+2,Z1-2})Box(TMetal,FVector(X,0,Z),FVector(W,6,6),Mix(C,.8f),160);for(int i=0;i<=N;i++)Box(TMetal,FVector(X0+W*i/N,0,(Z0+Z1)*.5f),FVector(6,6,Z1-Z0),Mix(C,.8f),160);
  if(!Fitting){TGuardValue<bool> Gappy(Seethrough,true);Solid(FVector(X,0,(Z0+Z1)*.5f),FVector(W,10,Z1-Z0),0,TEXT("Metal"));} // ShopBody() has it already
 }
 // A bulb behind bars, hanging at P.
 void CageLamp(FVector P,FColor C){
  Tube(TMetal,P+FVector(0,0,12),P+FVector(0,0,24),13,9,12,FColor(54,58,56));Tube(TGlow,P-FVector(0,0,12),P+FVector(0,0,12),6,7,10,C);
  for(int k=0;k<8;k++){const float A=k*PI/4;const FVector O(FMath::Cos(A)*11,FMath::Sin(A)*11,0);Tube(TMetal,P+O+FVector(0,0,12),P+O-FVector(0,0,14),.8f,.8f,4,FColor(48,50,48),false);Tube(TMetal,P+O-FVector(0,0,14),P-FVector(0,0,20),.8f,.8f,4,FColor(48,50,48),false);}
 }
 // One of the players' own guns, hung up. X runs along the barrel.
 void HungGun(int Which,FVector P,float Yaw,float Pitch=0,float Scale=1){
  if(Blind||Baking()||Far(F.TransformPosition(P)))return;auto M=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Night/Guns/View/SM_Carry%d.SM_Carry%d"),Which,Which),nullptr,LOAD_NoWarn);if(!M)return;
  auto C=Part<UStaticMeshComponent>(Root,F.TransformPosition(P));C->SetStaticMesh(M);C->SetRelativeRotation(F.GetRotation()*FRotator(Pitch,Yaw,0).Quaternion());C->SetRelativeScale3D(FVector(Scale));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->SetCullDistance(3200);
 }
 void Star(FVector P,float Rd,FColor C){
  FTurn T(*this,P,0);const auto In=[](double X,double Z,double Rr){const double K=FMath::Abs(FMath::Frac(FMath::Atan2(X,Z)/(2*PI/5)+10.5)-.5)*2;return FMath::Lerp(Rr,Rr*.42,K)-FMath::Sqrt(X*X+Z*Z);};
  Shape(Span(-Rd,-Rd,Rd,Rd),Rd/12,0,TMetal,Mix(C,.45f),[&](double X,double Z){return In(X,Z,Rd);},90);Shape(Span(-Rd,-Rd,Rd,Rd),Rd/12,1.2f,TMetal,C,[&](double X,double Z){return In(X,Z,Rd*.84);},90);
 }
 void Cross(FVector P,float S,FColor C){Box(TGlow,P,FVector(S*.34f,3,S),C);Box(TGlow,P,FVector(S,3.4f,S*.34f),C);}
 // Walls, counter, lamp bracket and every collider. The same for both kinds, or players and server would disagree after a change.
 void ShopBody(EShop Style,float W,bool Roofed,float Mast,bool Niche=false){
  const auto& L=ShopLook(Style);const FColor Dim=Mix(L.Wt,.7f);const float Y0=56,Y1=Niche?211:246,Hx=W*.5f,Yc=(Y0+Y1)*.5f,Top=Niche?296:300,Zt=Niche?250:286;ShopEave=Roofed?(Style==EShop::Metro?30:96):0;
  Box(L.Wall,FVector(0,Y0+26,46),FVector(W,46,92),L.Wt,170);Box(TWood,FVector(0,Y0+23,95),FVector(W+8,62,7),FColor(128,104,76),150);Solid(FVector(0,Y0+26,49),FVector(W,54,98),0,Ring(L.Wall));
  Solid(FVector(0,(Y0+53+Y1)*.5f,50),FVector(W,Y1-Y0-53,100),0,Ring(L.Wall));Box(TDark,FVector(0,(Y0+49+Y1)*.5f,98),FVector(W,Y1-Y0-49,4),FColor(40,40,38),160);
  if(!Niche){Box(L.Wall,FVector(0,Y1-4,150),FVector(W+20,8,300),L.Wt,190);Solid(FVector(0,Y1-5,150),FVector(W+20,10,300),0,Ring(L.Wall));}
  for(int e:{-1,1}){Box(L.Wall,FVector(e*(Hx+5),Yc,Top*.5f),FVector(10,Y1-Y0,Top),L.Wt,190);Solid(FVector(e*(Hx+5),Yc,Top*.5f),FVector(10,Y1-Y0,Top),0,Ring(L.Wall));Box(TMetal,FVector(e*(Hx+5),Y0+2,Top*.5f),FVector(16,12,Top+(Niche?2:10)),L.Post,160);}
  Box(TMetal,FVector(0,Y0+2,Niche?274:304),FVector(W+(Niche?8:26),14,Niche?46:36),L.Post,170); // the lintel the sign hangs on
  {TGuardValue<bool> Gappy(Seethrough,true);Solid(FVector(0,Y0+4,(164+Top)*.5f),FVector(W,8,Top-164),0,TEXT("Metal"));for(int e:{-1,1})Solid(FVector(e*(Hx*.5f+40),Y0+4,131),FVector(Hx-80,8,66),0,TEXT("Metal"));}
  if(Roofed){const float Out=ShopEave;const FVector C(0,(Y1-Out+Y0)*.5f,332),S(W+70,Y1-Y0+Out+26,10);Box(L.Roof==TSnow?TMetal:L.Roof,C,S,L.Roof==TSnow?Dim:L.Rt,200,FRotator(0,0,-2.5f));Solid(C,S,0,Ring(L.Wall));
   if(L.Roof==TSnow)Soft(TSnow,C+FVector(0,6,3),FVector(S.X-8,S.Y-8,20),L.Rt,FRotator(0,0,-2.5f),.3f,.08f);for(int e:{-1,1})if(Out>50)Tube(TMetal,FVector(e*(Hx+4),Y0,262),FVector(e*(Hx+4),Y0-Out+14,322),3,3,8,L.Post,false);}
  for(int e:{-1,1}){Grime(GRust,e*Hx*.6f,40,70,80,Rusty,-Y0+4);Stain(GDirt,FVector(e*Hx*.5f,-10,0),190,150,e*20,Soil);}
  if(Mast>0){const FVector P(Hx-14,Y1-20,300);Tube(TRust,P,P+FVector(0,0,Mast),6,4,8,Mix(L.Post,1.2f));for(int k=1;k<int(Mast/90);k++)Box(TRust,P+FVector(0,0,k*90),FVector(30,3,3),Mix(L.Post,1.2f),90);}
  Check(FVector::ZeroVector);
 }
 // What tells one from the other: 1 guns behind mesh, 2 medicine behind a pale grille.
 void ShopParts(int Kind,float W,bool Roofed,float Mast,bool Niche=false){
  const bool Guns=Kind==1;const float Y0=56,Y1=Niche?211:246,Hx=W*.5f,By=Y1-(Niche?3:9),Zt=Niche?250:286,Ls=Niche?26:40;const FColor Navy(26,38,62),Teal(28,92,82),White(190,196,186),Steel(84,92,96),Ink=Guns?FColor(255,214,130):FColor(206,255,232),Back=Guns?Navy:Teal;
  const int Np=FMath::Max(3,int(W/96));for(int i=0;i<Np;i++)Box(Guns?TRust:TPlaster,FVector(-Hx+(i+.5f)*W/Np,Y0+1.5f,46),FVector(W/Np-10,4,76),Guns?Mix(Navy,1.7f):White,150);
  if(Guns)for(int k=0;k<int(W/30);k++){const float X=-Hx+k*30;Quad(TPlaster,FVector(X,Y0-1,77),FVector(X+14,Y0-1,77),FVector(X+20,Y0-1,84),FVector(X+6,Y0-1,84),FColor(204,158,40));}else Box(TPlaster,FVector(0,Y0-1,58),FVector(W-12,2,16),Teal,150);
  {FTurn S(*this,FVector(0,ShopEave>0?Y0-ShopEave-24:Y0-7,Niche?274:ShopEave>0?354:352),0);Board(FVector::ZeroVector,Guns?TEXT("ARMORY"):TEXT("CLINIC"),Ls,Ink,Back,TMetal,FString(),SLit);if(Guns)for(int e:{-1,1})Star(FVector(e*(WordWidth(TEXT("ARMORY"),Ls)*.5f+Ls*1.65f),0,0),Ls*.75f,FColor(206,164,72));else for(int e:{-1,1})Cross(FVector(e*(WordWidth(TEXT("CLINIC"),Ls)*.5f+Ls*1.65f),-3,0),Ls*1.15f,FColor(80,255,160));}
  if(Guns){
   {FTurn Fr(*this,FVector(0,Y0+4,0),0);Mesh(-Hx,-80,98,Zt,Steel);Mesh(80,Hx,98,Zt,Steel);Mesh(-80,80,164,Zt,Steel);}
   Box(TWood,FVector(0,By,194),FVector(W-16,4,186),FColor(112,92,68),150);for(float Z:{251.f,203.f,153.f})Box(TMetal,FVector(0,By-5,Z),FVector(W-30,6,4),Mix(Steel,.7f),140);
   static const int Long[]={5,3,4};const int N=FMath::Max(2,int((W-60)/120));for(int i=0;i<N;i++)for(int j=0;j<2;j++)HungGun(Long[(i+j)%3],FVector(-(N-1)*60.f+i*120-28,By-11,j?208:256),0,0,1.25f);
   static const int Short[]={2,21,22,23};const int M=int((W-60)/76);for(int i=0;i<M;i++)HungGun(Short[i%4],FVector(-(M-1)*38.f+i*76-6,By-11,160),0,8,1.25f);
   for(float X=-Hx+60;X<Hx-40;X+=150){Piece(TEXT("crate_army"),FVector(X,By-40,100),R.FRandRange(-6,6),.9f);if(X+72<Hx-14)Piece(TEXT("ammo_tin"),FVector(X+72,By-52,100),R.FRandRange(-20,20));}
   Piece(TEXT("ammo_tin"),FVector(-Hx+34,Y0+26,99),12);Piece(TEXT("ammo_tin"),FVector(-Hx+54,Y0+28,99),-4);Piece(TEXT("toolbox"),FVector(Hx-40,Y0+26,99),-14);HungGun(5,FVector(42,Y0+22,103),172);
  }else{
   {FTurn Fr(*this,FVector(0,Y0+4,0),0);const FColor Pale(176,186,180);Mesh(-Hx,-80,98,Zt,Pale);Mesh(80,Hx,98,Zt,Pale);} // a grille: the kit's glass is black at night and would hide the shelves
   for(float X:{-Hx+3,-80.f,80.f,Hx-3})Box(TMetal,FVector(X,Y0+4,(98+Zt)*.5f),FVector(6,6,Zt-98),Teal,150);Box(TMetal,FVector(0,Y0+4,166),FVector(W,6,5),Teal,150);
   Box(TPlaster,FVector(0,By,194),FVector(W-10,4,190),White,150);static const FColor Tins[]={FColor(190,196,190),FColor(54,120,108),FColor(172,60,44),FColor(60,96,150),FColor(196,164,84)};
   for(int k=0;k<4;k++){const float Z=112+k*43;Box(TPlaster,FVector(0,By-18,Z),FVector(W-12,32,3),FColor(170,178,170),140);
    for(float X=-Hx+14;X<Hx-24;){const float S=R.FRandRange(9,20);if(R.FRand()<.88f){const FColor C=Shade(Tins[R.RandRange(0,4)],.8f);const float H=R.FRandRange(13,30),Xm=X+S*.5f;if(R.FRand()<.4f){Tube(TPlaster,FVector(Xm,By-20,Z+1.5f),FVector(Xm,By-20,Z+H*.8f),S*.42f,S*.42f,8,C);Tube(TPlaster,FVector(Xm,By-20,Z+H*.8f),FVector(Xm,By-20,Z+H),S*.3f,S*.3f,8,White);}else Box(TPlaster,FVector(Xm,By-19,Z+1.5f+H*.5f),FVector(S-1,18,H),C,60);}X+=S+1;}}
   Piece(TEXT("medkit"),FVector(-Hx+46,Y0+26,99),8);Piece(TEXT("medkit"),FVector(-Hx+46,Y0+26,109),-6);Piece(TEXT("till"),FVector(Hx-44,Y0+28,99),4,.6f);
  }
  // Warm and low over guns, cold and even over medicine.
  const FColor Glow=Guns?FColor(255,196,124):FColor(214,240,232);
  if(Guns)for(int e:{-1,1})CageLamp(FVector(e*Hx*.55f,Y0-16,Zt+2),FColor(255,206,140));else for(int e:{-1,1})Box(TGlow,FVector(e*Hx*.5f,Y0-10,Zt+4),FVector(Hx*.7f,10,5),FColor(206,236,224));
  Light(FVector(0,-26,Zt-10),Glow,1100,6200,.6f);Light(FVector(0,Y0+80,Zt-12),Guns?FColor(255,216,170):Glow,440,Guns?6000:2800,.25f);
  if(Mast>0){const FVector P(Hx-14,Y1-20,300+Mast);if(Guns){Tube(TGlow,P+FVector(-13,0,4),P+FVector(-13,0,40),10,9,12,FColor(255,36,24));Tube(TGlow,P+FVector(13,0,4),P+FVector(13,0,40),10,9,12,FColor(60,110,255));Beacon(P+FVector(0,-40,60),FColor(255,44,30),FColor(56,110,255),3.1f);}
   else{for(float s:{1.f,0.f}){const float Q=s>0?1.16f:1,Yy=s>0?14:20;Box(s>0?TMetal:TGlow,P+FVector(0,0,60),FVector(44*Q,Yy,130*Q),s>0?FColor(22,34,32):FColor(70,255,150));Box(s>0?TMetal:TGlow,P+FVector(0,0,60),FVector(130*Q,Yy+.6f,44*Q),s>0?FColor(22,34,32):FColor(70,255,150));}Beacon(P+FVector(0,-60,60),FColor(70,255,150),FColor(70,255,150),1.7f);}}
 }
 static float ShopYaw(float Yaw){return FRotator::NormalizeAxis(Yaw-90);} // the way the counter looks
 // The same shop as a fitting for a room a map builds itself: against a wall at y=0 facing -Y, W plus 20 wide, 170 deep, 297 high.
 // ShopCounter() is the shared half with ALL the collision; the other two are the tagged halves and may be called in any order after it.
 // The customer stands at (0,-NicheOut,0): that is the point for ShopSpot. The map makes walls, floor, ways in and the lamp outside.
 static constexpr float NicheOut=211;
 void ShopCounter(EShop Style,float W=440){FTurn T(*this,FVector(0,-NicheOut,0),0);FOwn Own(*this,FVector::ZeroVector);ShopBody(Style,W,false,0,true);}
 void ArmoryLook(float W=440){FTurn T(*this,FVector(0,-NicheOut,0),0);Fitted(TEXT("ShopArmory"),[&](){ShopParts(1,W,false,0,true);});}
 void ClinicLook(float W=440){FTurn T(*this,FVector(0,-NicheOut,0),0);Fitted(TEXT("ShopClinic"),[&](){ShopParts(2,W,false,0,true);});}
 // Kind: 1 the armory, 2 the clinic, and it stays that. Mast: height of a pole on the roof with a light seen from far off, or 0.
 void FarShop(int Kind,FVector P,float Yaw,EShop Style,float W=460,bool Roofed=true,float Mast=0){
  FTurn T(*this,P,Yaw);FOwn Own(*this,FVector::ZeroVector);ShopBody(Style,W,Roofed,Mast);ShopParts(Kind,W,Roofed,Mast);
  (Kind==1?Field->Armory:Field->Clinic)=At(FVector::ZeroVector);(Kind==1?Field->ArmoryYaw:Field->ClinicYaw)=ShopYaw(float(F.Rotator().Yaw));
 }
 // One of the two, drawn by lot every night.
 void ChanceShop(FVector P,float Yaw,EShop Style,float W=460,bool Roofed=true,float Mast=0){
  FTurn T(*this,P,Yaw);FOwn Own(*this,FVector::ZeroVector);ShopBody(Style,W,Roofed,Mast);
  Fitted(TEXT("ShopArmory"),[&](){ShopParts(1,W,Roofed,Mast);});Fitted(TEXT("ShopClinic"),[&](){ShopParts(2,W,Roofed,Mast);});
  Field->ShopSpot=At(FVector::ZeroVector);Field->SpotYaw=ShopYaw(float(F.Rotator().Yaw));
 }
};
