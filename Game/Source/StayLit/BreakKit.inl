 // ---- things that burst, break and get holes --------------------------------------------------
 // Included inside FMapBuilder, right after Props.inl. All of it takes building space, like Solid, draws no numbers from R, and is
 // the same on a machine without a screen. What happens to them when they are shot is in Breakage.inl.
 UPrimitiveComponent* LastHull() const{return Colliders>0?Cast<UPrimitiveComponent>(StaticFindObjectFast(UBoxComponent::StaticClass(),Field,FName(*FString::Printf(TEXT("Town%d_%d"),Field->District,Colliders-1)))):nullptr;}
 // An explosive barrel. P is the middle of its foot. Red means explosive everywhere, so nothing else may use the red drum. 32 a map at most.
 void RedBarrel(FVector P,float Yaw=0){
  auto& B=Breakables();if(Baking()){Solid(P+FVector(0,0,44),FVector(54,54,88),Yaw,TEXT("Metal"));return;}
  B.Own(Field);B.Snow=SnowOn;B.Soot=SootOn;B.Wet=WetOn;if(B.Drums.Num()>=32){UE_LOG(LogTemp,Error,TEXT("BREAK more than 32 red barrels"));return;}
  if(Far(At(P)))return;const int Was=Colliders;Solid(P+FVector(0,0,44),FVector(54,54,88),Yaw,TEXT("Metal"));
  FDrum D;D.P=Root->GetComponentTransform().TransformPosition(At(P));D.Yaw=float(F.Rotator().Yaw)+Yaw;if(Colliders>Was)D.Hull=LastHull();
  if(!Blind)if(auto C=Stand(Root,TEXT("drum_red"),At(P),D.Yaw)){C->SetCullDistance(9000);D.Look=C;}
  B.Drums.Add(D);
 }
 // Something that breaks when a shot crosses this box. C is its middle. Only for show, and it has no collider.
 void Fragile(EFragile What,FVector C,FVector Size,float Yaw=0){
  if(Blind||Baking()||Far(At(C)))return;AField::FLoose L;L.Kind=uint8(FragileFirst+What);L.Size=Size;L.Q=Root->GetComponentQuat()*F.GetRotation()*FQuat(FVector::UpVector,FMath::DegreesToRadians(Yaw));L.P=Root->GetComponentTransform().TransformPosition(At(C));Field->Loose.Add(L);
 }
 // A piece of lath and plaster that shots go through, 12 cm thick, with holes one can see and shoot through. P is the middle of its foot,
 // the front faces -Y. It belongs into an opening of the same size. Bullets pass (Thin), people and infected do not.
 void WeakWall(FVector P,float Yaw,float W,float H,int Front,int Back,FColor TF,FColor TB){
  FTurn T(*this,P,Yaw);const int Was=Colliders;{TGuardValue<bool> G(Seethrough,true);Solid(FVector(0,0,H*.5f),FVector(W,12,H),0,TEXT("Stone"));}
  if(Baking())return;auto& B=Breakables();B.Own(Field);if(Far(At(FVector::ZeroVector)))return;if(B.Walls.Num()>=32){UE_LOG(LogTemp,Error,TEXT("BREAK more than 32 weak walls"));return;}
  FWeak O;O.At=F;O.W=W;O.H=H;O.Front=Front;O.Back=Back;O.TF=TF;O.TB=TB;if(Colliders>Was)O.Hull=LastHull();O.Stale=true;B.Walls.Add(O);
 }
 // Where they stand in each town: against walls and cover, never in a way through (found in the plan of the map, -MapPlan, then chosen by hand; -BreakFind searches in the game). Called by Finish.
 void RedBarrels(){
  struct FSpot {int32 Town;double X,Y,Z;float Yaw;};static const FSpot All[]={
#include "BreakSpots.inl"
   {0,0,0,0,0}};
#if !UE_BUILD_SHIPPING
  if(FParse::Param(FCommandLine::Get(),TEXT("BreakFind"))&&!Baking())Breakables().Own(Field); // the search needs its actor before there is a barrel
  // -BreakSpots="x,y,z,yaw;..." tries other places than those of the table, without a new build
  FString Own;if(FParse::Value(FCommandLine::Get(),TEXT("BreakSpots="),Own,false)){TArray<FString> Lines;Own.ParseIntoArray(Lines,TEXT(";"));for(const auto& L:Lines){TArray<FString> V;L.ParseIntoArray(V,TEXT(","));if(V.Num()>3)RedBarrel(FVector(FCString::Atod(*V[0]),FCString::Atod(*V[1]),FCString::Atod(*V[2])),FCString::Atof(*V[3]));}return;}
#endif
  for(const auto& S:All)if(S.Town==Field->District)RedBarrel(FVector(S.X,S.Y,S.Z),S.Yaw);
 }
