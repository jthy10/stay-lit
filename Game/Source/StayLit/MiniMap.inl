// A floor plan drawn from the district's own colliders, for the corner of the screen and the
// tablet. Included by Ward.cpp. North is +Y, which puts +X on the left, as seen from above.
#include "Places.inl"
static double SheetHalf(int32 Map){return Map==8?9800:Map==6?12500:Map==4?6000:Map==3?5300:5000;}
static const FPlace* PlaceAt(int32 Map,const FVector& Feet){
 for(const auto& P:Places)if(P.Map==Map&&Feet.X>=P.Min.X&&Feet.X<=P.Max.X&&Feet.Y>=P.Min.Y&&Feet.Y<=P.Max.Y&&Feet.Z>=P.Low&&Feet.Z<=P.High)return &P;
 return nullptr;
}
struct FSheet {
 static constexpr int32 N=1024;
 struct FBlock {FVector P,Up;FVector2D X,Y;double Hx,Hy,Hz,Low,High;bool Floor,Ramp;};
 TWeakObjectPtr<AField> Of;TSharedPtr<const TArray<FBlock>> Blocks;TStrongObjectPtr<UTexture2D> Picture;
 TFuture<TArray<FColor>> Work;double Half=5000,Level=-1e9,Next=0;float Settle=0;bool Shown=false;
 // Everything within reach of someone standing at height Z, as one picture. Runs off the game thread.
 static TArray<FColor> Paint(TSharedPtr<const TArray<FBlock>> All,double Half,double Z){
  TArray<float> Walk,Under,Roof,Wall,Small;for(auto* A:{&Walk,&Under,&Roof,&Wall,&Small})A->SetNumZeroed(N*N);const double Px=2*Half/N;
  for(const auto& B:*All){
   if(B.Low>Z+2600)continue;
   const double Rx=FMath::Abs(B.X.X)*B.Hx+FMath::Abs(B.Y.X)*B.Hy+Px,Ry=FMath::Abs(B.X.Y)*B.Hx+FMath::Abs(B.Y.Y)*B.Hy+Px;
   const auto Pixel=[&](double V){return FMath::FloorToInt32((Half-V)/Px);};
   const int32 U0=FMath::Max(0,Pixel(B.P.X+Rx)),U1=FMath::Min(N-1,Pixel(B.P.X-Rx)),V0=FMath::Max(0,Pixel(B.P.Y+Ry)),V1=FMath::Min(N-1,Pixel(B.P.Y-Ry));
   const bool Little=FMath::Max(B.Hx,B.Hy)<62,Cover=B.Low>Z+165&&B.Hx>60&&B.Hy>60;
   for(int32 v=V0;v<=V1;v++)for(int32 u=U0;u<=U1;u++){
    const FVector2D D(Half-(u+.5)*Px-B.P.X,Half-(v+.5)*Px-B.P.Y);const float K=float(FMath::Clamp(.5-FMath::Max(FMath::Abs(D|B.X)-B.Hx,FMath::Abs(D|B.Y)-B.Hy)/Px,0.,1.));if(K<=0)continue;
    const int32 I=v*N+u;const auto Put=[&](TArray<float>& To){To[I]=FMath::Max(To[I],K);};
    if(Cover){Put(Roof);continue;}
    const double Top=B.Ramp?B.P.Z+(B.Hz-(D.X*B.Up.X+D.Y*B.Up.Y))/B.Up.Z:B.High;
    if(B.Floor){if(FMath::Abs(Top-Z)<=(B.Ramp?230:80)){Put(Walk);continue;}if(Top<Z){Put(Under);continue;}}
    if(B.Low<Z+120&&Top>Z+70)Put(Little?Small:Wall);
   }
  }
  TArray<FColor> Out;Out.SetNumUninitialized(N*N);
  for(int32 I=0;I<N*N;I++){
   FVector4f C(7,9,11,170);const auto Mix=[&](float R,float G,float B,float A,float K){C+=(FVector4f(R,G,B,A)-C)*K;};
   Mix(24,29,33,200,Under[I]);Mix(FMath::Lerp(50.f,104.f,Roof[I]),FMath::Lerp(60.f,88.f,Roof[I]),FMath::Lerp(66.f,60.f,Roof[I]),238,Walk[I]);
   Mix(120,116,106,240,Small[I]*.55f);Mix(214,202,176,250,Wall[I]);
   Out[I]=FColor(uint8(C.X),uint8(C.Y),uint8(C.Z),uint8(C.W));
  }
  return Out;
 }
 void Gather(AField* S){
  Of=S;Half=SheetHalf(S->District);Level=-1e9;Shown=false;auto List=MakeShared<TArray<FBlock>>();TInlineComponentArray<UBoxComponent*> Boxes(S);List->Reserve(Boxes.Num());
  for(auto B:Boxes){
   if(B->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block||B->ComponentHasTag(TEXT("Low")))continue;const FTransform T=B->GetComponentTransform();const FVector H=B->GetScaledBoxExtent(),X=T.GetUnitAxis(EAxis::X),Y=T.GetUnitAxis(EAxis::Y),Up=T.GetUnitAxis(EAxis::Z);if(Up.Z<.3)continue;
   FBlock Q;Q.P=T.GetLocation();Q.Up=Up;Q.X=FVector2D(X).GetSafeNormal();Q.Y=FVector2D(Y).GetSafeNormal();Q.Hx=H.X*FVector2D(X).Size();Q.Hy=H.Y*FVector2D(Y).Size();Q.Hz=H.Z;Q.Ramp=Up.Z<.999;
   const double Rise=FMath::Abs(X.Z)*H.X+FMath::Abs(Y.Z)*H.Y+Up.Z*H.Z;Q.Low=Q.P.Z-Rise;Q.High=Q.P.Z+Rise;Q.Floor=B->ComponentHasTag(TEXT("Floor"));List->Add(Q);
  }
  Blocks=List;
 }
 // Follows the viewer from floor to floor. The old plan stays up until the new one is ready.
 void Step(AField* S,const FVector& Feet,bool Standing,float D){
  if(Of.Get()!=S){if(Work.IsValid())return Finish(false);Gather(S);}
  if(Work.IsValid()){if(Work.IsReady())Finish(true);return;}
  const double At=S->District==5&&Feet.Z<0&&Feet.Z>-320?(Feet.Z>-160?0:-320):Feet.Z; // on the roads into the quarry the ground beside you is no wall
  Settle=FMath::Abs(At-Level)>125&&(Standing||!Shown)?Settle+D:0;if(Settle<=(Shown?.25f:0))return;
  Settle=0;Next=FMath::RoundToDouble(At/10)*10;Work=Async(EAsyncExecution::ThreadPool,[All=Blocks,H=Half,Z=Next]{return Paint(All,H,Z);});
 }
 void Finish(bool Keep){
  if(!Work.IsReady())return;const TArray<FColor> P=Work.Get();Work.Reset();if(!Keep)return;
  if(!Picture.IsValid()){auto T=UTexture2D::CreateTransient(N,N,PF_B8G8R8A8);T->SRGB=true;T->NeverStream=true;T->LODGroup=TEXTUREGROUP_UI;T->CompressionSettings=TC_EditorIcon;T->Filter=TF_Bilinear;T->AddressX=T->AddressY=TA_Clamp;Picture.Reset(T);}
  auto& Mip=Picture->GetPlatformData()->Mips[0];FMemory::Memcpy(Mip.BulkData.Lock(LOCK_READ_WRITE),P.GetData(),P.Num()*4);Mip.BulkData.Unlock();Picture->UpdateResource();Level=Next;Shown=true;
 }
 FVector2D UV(const FVector2D& P) const{return FVector2D((Half-P.X)/(2*Half),(Half-P.Y)/(2*Half));}
};
static FSheet& Sheet(){static FSheet S;return S;}
static FVector FeetOf(const ARunner* P){return P->GetActorLocation()-FVector(0,0,P->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());}
// The round map in the corner. It turns with the player, so ahead is always up.
static void DrawMiniMap(UCanvas* Canvas,ARunner* P,AField* S,const FVector& Goal,const FLinearColor& GoalColor,FVector2D Mid,float R){
 auto& Q=Sheet();if(!Q.Shown||Q.Of.Get()!=S||!Q.Picture.IsValid()||!Q.Picture->GetResource())return;
 static float Reach=4200;Reach=FMath::FInterpTo(Reach,S->District==4?3000.f:P->AcousticRoom>0?2300.f:4200.f,P->FrameSeconds,2.5f);
 const float Yaw=float(FMath::DegreesToRadians(P->GetControlRotation().Yaw));const FVector2D Ahead(FMath::Cos(Yaw),FMath::Sin(Yaw)),Side(-Ahead.Y,Ahead.X),Here(P->GetActorLocation());const double K=Reach/R;
 const auto& B=Lit::Brush();const auto Tex=[](const FSlateBrush* X){auto T=Cast<UTexture2D>(X->GetResourceObject());return T?T->GetResource():nullptr;};
 const auto Stamp=[&](const FSlateBrush* X,FVector2D At,float Size,FLinearColor C,float Turn=0){auto T=Tex(X);if(!T)return;FCanvasTileItem I(At-FVector2D(Size,Size)*.5,T,FVector2D(Size,Size),C);I.BlendMode=SE_BLEND_Translucent;I.Rotation=FRotator(0,Turn,0);I.PivotPoint=FVector2D(.5,.5);Canvas->DrawItem(I);};
 Stamp(B.Disc,Mid,R*2.12f,FLinearColor(.004f,.006f,.008f,.82f));
 TArray<FCanvasUVTri> Fan;constexpr int32 Slices=56;Fan.Reserve(Slices);const auto At=[&](int32 i){const double A=2*PI*i/Slices;return FVector2D(FMath::Cos(A),FMath::Sin(A))*R;};const auto World=[&](FVector2D O){return Q.UV(Here+Side*O.X*K-Ahead*O.Y*K);};
 for(int32 i=0;i<Slices;i++){FCanvasUVTri T;const FVector2D X=At(i),Y=At(i+1);T.V0_Pos=Mid;T.V1_Pos=Mid+X;T.V2_Pos=Mid+Y;T.V0_UV=World(FVector2D::ZeroVector);T.V1_UV=World(X);T.V2_UV=World(Y);T.V0_Color=T.V1_Color=T.V2_Color=FLinearColor(1,1,1,.94f);Fan.Add(T);}
 FCanvasTriangleItem Map(Fan,Q.Picture->GetResource());Map.BlendMode=SE_BLEND_Translucent;Canvas->DrawItem(Map);
 // What the lamp lights: a soft cone ahead.
 Stamp(B.Cone,Mid,R*1.5f,Lit::Fade(Lit::Cream(),.16f));
 Stamp(B.Ring,Mid,R*2.12f,FLinearColor(.006f,.007f,.008f,1));Stamp(B.Hair,Mid,R*2.12f,Lit::Fade(Lit::Soft(),.75f));
 const auto Blip=[&](const FVector& To,const FSlateBrush* X,FLinearColor C,float Size,bool Hold,float Turn=0){
  const FVector2D D=FVector2D(To)-Here;FVector2D O(D|Side,-(D|Ahead));O/=K;const double L=O.Size(),Edge=R*.90;if(L>Edge){if(!Hold)return;O*=Edge/L;}
  Stamp(X,Mid+O,Size*1.5f,FLinearColor(0,0,0,.6f*C.A),Turn);Stamp(X,Mid+O,Size,C,Turn);};
 Blip(Night::Bench,B.Dot,Lit::Ember(),R*.115f,true);if(S->DepotOpen())Blip(S->Depot,B.Dot,Lit::Mix(Lit::Ember(),Lit::Cream(),.5f),R*.10f,true);
 if(!S->Armory.IsZero())Blip(S->Armory,B.Dot,Lit::Ember(),R*.10f,true);if(!S->Clinic.IsZero())Blip(S->Clinic,B.Dot,Lit::Teal(),R*.10f,true);
 for(TActorIterator<ARunner> O(P->GetWorld());O;++O)if(*O!=P&&O->GetPlayerState())Blip(O->GetActorLocation(),O->Life>0?B.Arrow:B.Dot,O->Life>0?Lit::Teal():Lit::Red(),R*.17f,true,float(FMath::RadiansToDegrees(-Yaw)+O->GetActorRotation().Yaw));
 if(S->Transit&&S->District!=4)Blip(Night::StopOf(S->District).Stairs,B.Dot,Lit::Cream(),R*.10f,true); // the way down to the train
 if(FVector::Dist2D(Goal,Night::Bench)>50&&FVector::Dist2D(Goal,S->Depot)>50){const float Beat=.72f+.28f*FMath::Sin(P->GetWorld()->GetTimeSeconds()*5);Blip(Goal,B.Dot,GoalColor*FLinearColor(1,1,1,Beat),R*.13f,true);}
 Stamp(B.Arrow,Mid,R*.21f,FLinearColor(0,0,0,.7f));Stamp(B.Arrow,Mid,R*.16f,FLinearColor::White);
 // North rides around the rim.
 {const FVector2D O=FVector2D(FVector2D(0,1)|Side,-(FVector2D(0,1)|Ahead))*R;const auto Type=Lit::Font(Lit::EFace::Bold,R*.17f);const FVector2D M(Lit::Measure(TEXT("N"),Type));Stamp(B.Disc,Mid+O,R*.25f,FLinearColor(.006f,.008f,.01f,.95f));
  static TStrongObjectPtr<UFont> Plain;if(!Plain.IsValid()){Plain.Reset(NewObject<UFont>(GetTransientPackage()));Plain->FontCacheType=EFontCacheType::Runtime;}
  FCanvasTextItem N(Mid+O-M*.5,FText::FromString(TEXT("N")),Type,Lit::Ember());N.Font=Plain.Get();N.BlendMode=SE_BLEND_Translucent;Canvas->DrawItem(N);}
}
// What the tablet needs to draw the whole district.
namespace Lit {
// Where to print the name of an area: its middle, or the emptiest open spot in it when a smaller area sits there.
static FVector2D NameSpot(const FPlace& A,double Z){
 const FVector2D Mid=(A.Min+A.Max)*.5;const double H=FMath::Clamp(Z+20,double(A.Low),double(A.High));
 if(PlaceAt(A.Map,FVector(Mid,H))==&A)return Mid;
 FVector2D Best=Mid;double Top=-1e9;
 for(int32 X=1;X<12;X++)for(int32 Y=1;Y<12;Y++){
  const FVector2D At(FMath::Lerp(A.Min.X,A.Max.X,X/12.),FMath::Lerp(A.Min.Y,A.Max.Y,Y/12.));if(PlaceAt(A.Map,FVector(At,H))!=&A)continue;
  double Free=1500;for(const auto& O:Places)if(O.Map==A.Map&&&O!=&A&&Z>=O.Low&&Z<=O.High){const FVector2D D=At-(O.Min+O.Max)*.5;Free=FMath::Min(Free,FMath::Max(FMath::Abs(D.X)*.6,FMath::Abs(D.Y)*2));}
  const double Score=Free-FVector2D::Distance(At,Mid)*.25;if(Score>Top){Top=Score;Best=At;}
 }
 return Best;
}
bool MapSheet(const ARunner* P,FSheetView& Out){
 const auto S=P?P->GetWorld()->GetGameState<AField>():nullptr;auto& Q=Sheet();if(!S||!Q.Shown||Q.Of.Get()!=S)return false;
 Out.Picture=Q.Picture.Get();Out.Here=Q.UV(FVector2D(P->GetActorLocation()));Out.Below=FeetOf(P).Z<-60||S->District==4;Out.Marks.Reset();Out.Names.Reset();
 // Facing +Y is up the page; +X is to the left.
 const FVector F=FRotator(0,P->GetControlRotation().Yaw,0).Vector();Out.Yaw=float(FMath::RadiansToDegrees(FMath::Atan2(-F.X,F.Y)));
 const double Z=Q.Level;for(const auto& A:Places)if(A.Map==S->District&&Z>=A.Low&&Z<=A.High)Out.Names.Add({A.Name,Q.UV(NameSpot(A,Z)),(A.Max.X-A.Min.X)*(A.Max.Y-A.Min.Y)});
 Out.Marks.Add({TEXT("SUPPLY CRATE"),Q.UV(FVector2D(Night::Bench)),0});if(!S->Depot.IsZero())Out.Marks.Add({S->DepotOpen()?TEXT("DEPOT OPEN"):TEXT("DEPOT CLOSED"),Q.UV(FVector2D(S->Depot)),S->DepotOpen()?1.:2.});
 if(!S->Armory.IsZero())Out.Marks.Add({TEXT("ARMORY"),Q.UV(FVector2D(S->Armory)),1});if(!S->Clinic.IsZero())Out.Marks.Add({TEXT("CLINIC"),Q.UV(FVector2D(S->Clinic)),1});
 {const auto& Stop=Night::StopOf(S->District);Out.Marks.Add({TEXT("NIGHT LINE"),Q.UV(FVector2D(S->District==4?Stop.At:Stop.Stairs)),5});}
 if(!S->Marathon&&!S->Exit.IsZero())Out.Marks.Add({TEXT("WAY OUT"),Q.UV(FVector2D(S->Exit)),3});
 for(TActorIterator<ARunner> O(P->GetWorld());O;++O)if(*O!=P&&O->GetPlayerState())Out.Marks.Add({O->DisplayName,Q.UV(FVector2D(O->GetActorLocation())),4});
 return true;
}
FString PlaceName(const ARunner* P){const auto S=P?P->GetWorld()->GetGameState<AField>():nullptr;const auto A=S?PlaceAt(S->District,FeetOf(P)+FVector(0,0,20)):nullptr;if(A&&S->InStory()&&S->District==6&&A->Min.X<=-4200&&A->Max.X>=4200)return TEXT("ROCKLEDGE"); // the story calls the woods by the town that stands in them
 return A?FString(A->Name):FString();}
bool Solo(const ARunner* P){return P&&P->GetNetMode()==NM_Standalone;}
}
