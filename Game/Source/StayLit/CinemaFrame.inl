// What a shot really shows, found by calculation: no picture and no graphics card needed (-NullRHI -SceneCheck is enough).
// Included by Cinema.cpp after CinemaLens.inl and called from Inspect, about eight times a second. For everybody the shot is about, who speaks,
// or whose hand is at work, head and chest are put into the frame as the lens sees them, black bars taken off. It reports, when it lasts half a second:
//   a head outside the picture over a chest that is inside, a head cut by an edge (not in close-ups, where that is wanted),
//   somebody else's head, neck or shoulders in front of the face, a speaker or a two-shot seen from behind, a subject who is not in his own shot.
// -SceneWhere writes four times a second where the camera, heads, chests and hands are, in the coordinates of S.Here (ahead, right, up): new camera places can be worked out from that.
// As a NOTE only, because it can be wanted: a speaker whose head is smaller than a tenth of the picture, a hand that works outside it.
namespace Cine {
static void Framing(FPlay& S,TFunctionRef<void(const FString&)> Say,TFunctionRef<FString(uint8)> Name){
 auto& Q=S.Sheet;static const bool Where=FParse::Param(FCommandLine::Get(),TEXT("SceneWhere"));static float Due=0,Last=0;static int32 Seen=-1;const bool Again=Seen!=int32(Q.Scene)||S.T<Last-.5f;Seen=Q.Scene;Last=S.T;if(Again)Due=0;   // the next scene, or the same once more
 if(Where){if(S.T>=Due){Due=S.T+.24f;const auto In=[&](FVector P){if(auto O=Q.Base.On.Get())P=Q.Base.Was.TransformPosition(O->GetComponentTransform().InverseTransformPosition(P));P=FRotator(0,Q.Base.Yaw,0).UnrotateVector(P-Q.Base.P);return FString::Printf(TEXT("%.0f,%.0f,%.0f"),P.X,P.Y,P.Z);};
  FString L=FString::Printf(TEXT("WHERE %s %.2f camera %s to %s fov %.1f"),*ScriptName(Q.Scene),S.T,*In(S.View.P),*In(S.View.P+S.View.Q.GetForwardVector()*100),S.View.Fov);
  for(const auto& B:S.Bodies)if(B->Rig&&B->Shown){const FVector H=HeadOf(S,B->A->Id);L+=FString::Printf(TEXT(" | %s %s face %s chest %s waist %s left %s right %s"),*Name(B->A->Id).Replace(TEXT(" "),TEXT("_")),*In(H),*In(H+B->Bone(SHead).GetRotation().GetForwardVector()*100),*In(B->Bone(SSpine2).GetLocation()),*In(B->Bone(SSpine1).GetLocation()),*In(B->Bone(SHandL).GetLocation()),*In(B->Bone(SHandR).GetLocation()));}
  UE_LOG(LogTemp,Display,TEXT("%s"),*L);}}
 if(!Q.Cuts.IsValidIndex(S.CutNow))return;const auto& Cut=Q.Cuts[S.CutNow];const FShot& Shot=Cut.To;const FView& V=S.View;
 if((Cut.Kind!=FScene::CutTo&&Cut.Kind!=FScene::MoveTo)||S.T<Cut.T+Cut.Len+.25f||V.Film<.95f||(Shot.Kind==FShot::Free&&Shot.Tall>0))return; // in somebody's eyes, on the way, or a thing in close-up
 static TMap<FString,int32> Lasts;static int32 Of_=-1;static float At_=0;if(Of_!=int32(Q.Scene)||S.T<At_-.5f)Lasts.Reset();Of_=Q.Scene;At_=S.T;
 const auto Count=[&](const FString& What,bool Note=false){const FString Text=FString::Printf(TEXT("%s in the shot at %.1f"),*What,Cut.T);if(++Lasts.FindOrAdd(Text)!=5)return;
  if(Note){UE_LOG(LogTemp,Display,TEXT("NOTE scene %s at %.1f: %s"),*ScriptName(Q.Scene),S.T,*Text);}else Say(Text);};
 uint8 Talks=0;for(const auto& L:Q.Voices)if(S.T>=L.T&&S.T<L.T+L.Len&&!Q.Sources.Contains(L.Id))Talks=L.Who;
 const double Wide=FMath::Tan(FMath::DegreesToRadians(V.Fov*.5)),Half=FMath::Lerp(9/16.,1/2.39,FMath::Clamp(double(Val(Q.BarKeys,S.T,0,&FScene::FKey::V)),0.,1.)); // everything in halves of the picture's width
 struct FIn {bool Ahead=false;double X=0,Y=0,Far=0;};
 const auto At=[&](const FVector& P){FIn I;const FVector L=V.Q.UnrotateVector(P-V.P);I.Far=L.X;I.Ahead=L.X>12;if(I.Ahead){I.X=L.Y/(L.X*Wide);I.Y=L.Z/(L.X*Wide);}return I;};
 const auto Inside=[&](const FIn& I){return I.Ahead&&FMath::Abs(I.X)<1&&FMath::Abs(I.Y)<Half;};
 for(const auto& B:S.Bodies){
  if(!B->Rig||!B->Shown)continue;const uint8 Id=B->A->Id;const FVector Face=HeadOf(S,Id);const FIn H=At(Face),C=At(B->Bone(SSpine2).GetLocation());const double R=H.Ahead?12.5/(H.Far*Wide):0;
  const bool Own=Shot.Kind!=FShot::Free&&(Id==Shot.Who||(Shot.Kind==FShot::Pair&&Id==Shot.With))&&!(Shot.Kind==FShot::Shoulder&&Shot.Who==Shot.With),Speaks=Id==Talks&&!(Shot.Kind==FShot::Shoulder&&Id==Shot.With);
  bool Works=false;if(Shot.Kind==FShot::Free)for(int32 s=0;s<2;s++)if(const int32 g=LastAt(B->A->Goals[s],S.T);g>=0){const auto& G=B->A->Goals[s][g];if(!G.On||G.Own||S.T>G.T+G.Len+1)continue;Works=true;
   if(Inside(C)&&!Inside(At(B->Bone(s?SHandR:SHandL).GetLocation())))Count(FString::Printf(TEXT("the %s hand of %s works outside the picture"),s?TEXT("right"):TEXT("left"),*Name(Id)),true);}
  if(!Own&&!Speaks&&!Works)continue;
  if(!Inside(H)){
   if(Inside(C))Count(FString::Printf(TEXT("the head of %s is outside the picture"),*Name(Id)));else if(Own)Count(FString::Printf(TEXT("%s is not in the picture"),*Name(Id)));
   continue;}
  if(R<Half*.42){if(FMath::Abs(H.Y)+R>Half+R*.35)Count(FString::Printf(TEXT("the head of %s is cut by the %s edge"),*Name(Id),H.Y>0?TEXT("upper"):TEXT("lower")));if(FMath::Abs(H.X)+R>1+R*.5)Count(FString::Printf(TEXT("the head of %s is cut by the side"),*Name(Id)));}
  if(Speaks&&R<Half*.1)Count(FString::Printf(TEXT("%s speaks with a head of %.0f percent of the picture's height"),*Name(Id),100*R/Half),true);
  if(((Speaks&&(Own||Shot.Kind==FShot::Free))||(Own&&Shot.Kind==FShot::Pair))&&(B->Bone(SHead).GetRotation().GetForwardVector()|(V.P-Face).GetSafeNormal())<-.25)Count(FString::Printf(TEXT("%s is seen from behind"),*Name(Id)));
  for(const auto& O:S.Bodies)if(O.Get()!=B.Get()&&O->Rig&&O->Shown){const FVector Top=HeadOf(S,O->A->Id),Low=O->Bone(SSpine1).GetLocation();bool Hides=false;
   for(int32 k=0;k<4&&!Hides;k++){const FIn I=At(FMath::Lerp(Top,Low,k/3.));const double Thick=k==0?11:k==1?10:19;if(I.Ahead&&I.Far<H.Far-10)Hides=FVector2D(I.X-H.X,I.Y-H.Y).Size()<Thick/(I.Far*Wide)+R*.15;}
   if(Hides)Count(FString::Printf(TEXT("%s stands in front of the face of %s"),*Name(O->A->Id),*Name(Id)));}
 }
}
}
