#include "Scenes.h"
#include "Ward.h"
#include "Campaign.h"
#include "Components/SceneComponent.h"
// The builder: what a scene writes down. Playing it is in Cinema.cpp. The scenes themselves are at the end of this file.
namespace Cine {
FSceneEntry& SceneAt(uint8 Scene){static FSceneEntry All[Story::SceneCount];return All[Scene<Story::SceneCount?Scene:0];}
FSpot Of(uint8 Who,EPart Part,double Ahead,double Right,double Up){FSpot Q;Q.Kind=FSpot::Person;Q.Id=Who;Q.Part=Part;Q.P=FVector(Ahead,Right,Up);return Q;}

// ---------------------------------------------------------------- shots
static FShot Sized(uint8 Who,float Tall,float Mm,float Stop,float Angle){FShot Q;Q.Who=Who;Q.Tall=Tall;Q.Mm=Mm;Q.Stop=Stop;Q.Angle=Angle;return Q;}
FShot EyesOf(uint8 Who){return Sized(Who,22,85,2.4f,22);}
FShot Tight(uint8 Who){return Sized(Who,40,85,2.4f,26);}
FShot Bust(uint8 Who){return Sized(Who,70,50,2.4f,30);}
FShot Waist(uint8 Who){return Sized(Who,110,40,2.8f,34);}
FShot Knees(uint8 Who){return Sized(Who,155,35,3.2f,36);}
FShot Full(uint8 Who){return Sized(Who,232,32,4,38);}
FShot Over(uint8 Shoulder,uint8 Who){FShot Q=Sized(Who,78,50,2.8f,0);Q.Kind=FShot::Shoulder;Q.With=Shoulder;Q.Push=.8f;return Q;}
FShot Behind(uint8 Who){FShot Q=Sized(Who,110,32,4,0);Q.Kind=FShot::Shoulder;Q.With=Who;Q.Push=0;Q.Goes=true;return Q;}
FShot Two(uint8 A,uint8 B){FShot Q=Sized(A,120,35,4,90);Q.Kind=FShot::Pair;Q.With=B;return Q;}
FShot Insert(FSpot What,FSpot From,float Tall){FShot Q=Sized(0,Tall,85,2.8f,0);Q.Kind=FShot::Free;Q.To=What;Q.From=From;Q.Push=.5f;return Q;}
FShot Wide(FSpot From,FSpot To,float Mm){FShot Q=Sized(0,0,Mm,8,0);Q.Kind=FShot::Free;Q.From=From;Q.To=To;Q.Push=0;Q.Unsteady=.12f;return Q;}

// ---------------------------------------------------------------- places
static FVector Turned(const FSpot& Base,double A,double R,double U){return Base.P+FRotator(0,Base.Yaw,0).RotateVector(FVector(A,R,U));}
static FSpot Fixed(const FSpot& Base,double A,double R,double U,float Yaw){FSpot Q;Q.On=Base.On;Q.Was=Base.Was;Q.P=Turned(Base,A,R,U);Q.Yaw=FRotator::NormalizeAxis(Base.Yaw+Yaw);if(U!=0)Q.Id=1;return Q;} // Id 1: this height was asked for, do not look for the floor
// A mark on something that moves is kept in the directions of what carries it. A scene that plays aboard takes everything along.
FSpot Read(const AField::FMark& M,USceneComponent* Aboard){
 FSpot Q;Q.P=M.P;Q.Yaw=M.Yaw;if(auto On=M.On.Get()){Q.On=On;Q.Was=On->GetComponentTransform();Q.P=Q.Was.TransformPosition(M.P);Q.Yaw=FRotator::NormalizeAxis(Q.Was.Rotator().Yaw+M.Yaw);}else if(Aboard){Q.On=Aboard;Q.Was=Aboard->GetComponentTransform();}return Q;
}
FSpot FScene::Here(double A,double R,double U,float Yaw) const{return Fixed(Base,A,R,U,Yaw);}
bool FScene::Has(const TCHAR* Name) const{return Field&&Field->Marks.Contains(Name);}
FSpot FScene::Mark(const TCHAR* Name,double A,double R,double U,float Yaw){
 const auto M=Field?Field->Marks.Find(Name):nullptr;if(!M){Fault(FString::Printf(TEXT("no mark %s"),Name));return Here(A,R,U,Yaw);}
 return Fixed(Read(*M,Aboard.Get()),A,R,U,Yaw);
}
FSpot FScene::MarkOr(const TCHAR* Name,const FSpot& Else) const{
 const auto M=Field?Field->Marks.Find(Name):nullptr;if(!M)return Else;FSpot Q=Read(*M,Aboard.Get());Q.Id=Else.Id;return Q;
}

// ---------------------------------------------------------------- people and things
FActing& FScene::Who(uint8 Id){
 for(auto& P:People)if(P->Id==Id)return *P;
 Fault(FString::Printf(TEXT("%s is used before being cast"),Id<Story::WhoCount?Story::NameOf(Id):*FString::FromInt(Id)));
 auto& P=*People.Add_GetRef(MakeUnique<FActing>());P.S=this;P.Id=Id;P.P=P.P0=Base.P;P.Yaw=P.Yaw0=Base.Yaw;P.Begin=P.Stand=Base;return P;
}
FActing& FScene::Cast(uint8 Id,FSpot At,EDo Doing){
 for(auto& P:People)if(P->Id==Id){Fault(FString::Printf(TEXT("%s is cast twice"),Story::NameOf(Id)));return *P;}
 auto& P=*People.Add_GetRef(MakeUnique<FActing>());P.S=this;P.Id=Id;P.P=P.P0=At.P;P.Yaw=P.Yaw0=At.Yaw;P.Begin=P.Stand=At;if(At.Id==1)P.Shows.Add({-1,0,1,1});
 P.Do(Doing,0);if(Now>0){P.Shows.Add({0,0,0});P.Show();}return P;
}
FActing& FScene::Dead(int32 Body,FSpot At,EDo Doing){
 uint8 Id=Extras;for(const auto& P:People)if(P->Id>=Extras&&P->Id<TheBoss)Id=FMath::Max<uint8>(Id,P->Id+1);if(Id>=TheBoss){Fault(TEXT("more than 36 infected"));Id=TheBoss-1;}
 auto& P=Cast(Id,At,Doing);P.Body=FMath::Clamp(Body,0,9);return P;
}
FActing& FScene::Passer(int32 Body,FSpot At,EDo Doing){auto& P=Dead(Body,At,Doing);P.Alive=true;return P;}
FActing& FScene::Boss(FSpot At,EDo Doing){auto& P=Cast(TheBoss,At,Doing);P.Body=100;return P;}
FProp& FScene::Prop(const TCHAR* Mesh,FSpot At,FRotator Turn,float Scale){
 auto& P=*Props.Add_GetRef(MakeUnique<FProp>());P.S=this;P.Id=uint8(Props.Num()-1);P.Mesh=Mesh;P.At=At;P.Turn=Turn;P.Scale=Scale;P.Keys.Add({0,-1,Right,At,0});if(Now>0){P.Seen.Add({0,false});P.Show();}return P;
}
FProp& FScene::Borrow(const TCHAR* Tag,const TCHAR* Else,FSpot At,FRotator Turn){auto& P=Prop(Else,At,Turn);P.Tag=Tag;return P;}
FProp& FProp::Cord(FSpot From,const TCHAR* Resting){Socket=From;Rests=Resting;return *this;}
FProp& FProp::Show(bool On){Seen.Add({S->Now,On});return *this;}

// ---------------------------------------------------------------- acting
FActing& FActing::Do(EDo What,float Blend,float Speed,float From){Acts.Add({S->Now,Blend,Speed,From,0,1,What});return *this;}
FActing& FActing::Gesture(EDo What,float Seconds,float From,float Weight){Arms.Add({S->Now,.35f,1,From,Seconds,Weight,What});return *this;}
float FActing::Walk(FSpot To,float Pace){
 if(To.Kind!=FSpot::World){S->Fault(TEXT("Walk needs a place that stands still"));return 0;}
 const double Far=FVector::Dist2D(P,To.P);if(Far<8){Turn(FRotator::NormalizeAxis(To.Yaw-S->Base.Yaw),.6f);return .6f;}
 FStep Q;Q.T=S->Now;Q.A=P;Q.B=To.P;Q.YawA=Yaw;Q.YawB=To.Yaw;Q.Pace=FMath::Max(Pace,30.f);Q.Len=float(Far/Q.Pace)+.45f;Q.From=Stand;Q.To=To;Steps.Add(Q);Stand=To;P=To.P;Yaw=To.Yaw;S->Until(S->Now+Q.Len);return Q.Len;
}
FActing& FActing::Turn(float To,float Seconds){FStep Q;Q.T=S->Now;Q.A=Q.B=P;Q.YawA=Yaw;Q.YawB=FRotator::NormalizeAxis(S->Base.Yaw+To);Q.Pace=0;Q.Len=FMath::Max(.2f,Seconds);Q.From=Stand;Stand.Yaw=Q.YawB;Q.To=Stand;Steps.Add(Q);Yaw=Q.YawB;return *this;}
static FVector Now_(const FScene& S,const FSpot& Q){ // roughly where a place is right now, for turning towards it
 if(Q.Kind==FSpot::Person)for(const auto& P:S.People)if(P->Id==Q.Id)return P->P;
 if(Q.Kind==FSpot::Prop&&S.Props.IsValidIndex(Q.Id)){const auto& K=S.Props[Q.Id]->Keys.Last();if(K.By>=0){for(const auto& P:S.People)if(P->Id==K.By)return P->P;}return K.To.Kind==FSpot::World?K.To.P:S.Base.P;}
 return Q.P;
}
FActing& FActing::TurnTo(FSpot What,float Seconds){const FVector To=Now_(*S,What)-P;return To.SizeSquared2D()<9?*this:Turn(FRotator::NormalizeAxis(float(To.Rotation().Yaw)-S->Base.Yaw),Seconds);}
FActing& FActing::Lean(float Forward,float Right,float Seconds){Leans.Add({S->Now,Seconds,Forward,Right});return *this;}
FActing& FActing::Sink(float Cm,float Seconds){Sinks.Add({S->Now,Seconds,Cm});return *this;}
FActing& FActing::Look(FSpot What,float Chest){Gazes.Add({S->Now,What,Chest,1});return *this;}
FActing& FActing::Glance(FSpot What,float Seconds){
 FGaze Was;if(Gazes.Num())Was=Gazes.Last();else Was.Ahead=true;Gazes.Add({S->Now,What,.05f,.55f});Was.T=S->Now+Seconds;Gazes.Add(Was);return *this;
}
FActing& FActing::LookAway(float Right,float Down){FGaze G;if(Gazes.Num())G=Gazes.Last();else G.Ahead=true;G.T=S->Now;G.Right=Right;G.Down=Down;G.Head=.8f;Gazes.Add(G);return *this;}
FActing& FActing::LookAhead(){FGaze G;G.T=S->Now;G.Ahead=true;Gazes.Add(G);return *this;}
FActing& FActing::Reach(EHand Hand,FSpot What,float Seconds,EGrip Grip){FGoal G;G.T=S->Now;G.Len=FMath::Max(.08f,Seconds);G.What=What;G.Grip=Grip;Goals[Hand].Add(G);Curls[Hand].Add({S->Now,Grip==EGrip::Tube||Grip==EGrip::Pinch?EGrip::Rest:Grip});if(Grip==EGrip::Tube||Grip==EGrip::Pinch)Curls[Hand].Add({S->Now+G.Len*.8f,Grip});return *this;}
FActing& FActing::Palm(EHand Hand,FVector Fingers,FVector Facing){if(Goals[Hand].Num()){auto& G=Goals[Hand].Last();const FRotator R(0,S->Base.Yaw,0);G.Posed=true;G.Fingers=R.RotateVector(Fingers.GetSafeNormal());G.Facing=R.RotateVector(Facing.GetSafeNormal());}return *this;}
FActing& FActing::Carry(EHand Hand,ECarry Where,float Seconds){FGoal G;G.T=S->Now;G.Len=FMath::Max(.08f,Seconds);G.Own=true;G.Where=Where;Goals[Hand].Add(G);return *this;}
FActing& FActing::Touch(EHand Hand,uint8 Other,EPart Part,float Seconds){return Reach(Hand,Of(Other,Part),Seconds,Part==EPart::LeftHand||Part==EPart::RightHand?EGrip::Tube:EGrip::Flat);}
FActing& FActing::Hug(uint8 Other,float Seconds){
 Reach(Right,Of(Other,EPart::Back,0,-7,4),Seconds,EGrip::Flat);S->In(.12f,[&]{Reach(Left,Of(Other,EPart::Back,0,8,-12),Seconds,EGrip::Flat);});Lean(6,0,Seconds*.8f);return *this;
}
FActing& FActing::Free(EHand Hand,float Seconds){FGoal G;G.T=S->Now;G.Len=FMath::Max(.08f,Seconds);G.On=false;Goals[Hand].Add(G);Curls[Hand].Add({S->Now+.1f,EGrip::Rest});return *this;}
FActing& FActing::Fingers(EHand Hand,EGrip Grip){Curls[Hand].Add({S->Now,Grip});return *this;}
FActing& FActing::Take(EHand Hand,FProp& What,float Blend){What.Keys.Add({S->Now,Id,Hand,FSpot(),Blend});return *this;}
FActing& FActing::Put(FProp& What,FSpot Where,float Blend){What.Keys.Add({S->Now,-1,Right,Where,Blend});return *this;}
FHandled FActing::PickUp(EHand Hand,FProp& What,ECarry Where,float Seconds,const FSpot* Next,EGrip Grip){
 const float K=Seconds/2.4f;FHandled O;O.Contact=1.18f*K;O.Moves=O.Contact+.14f;O.Done=O.Moves+1.08f*K;const float Was=Leans.Num()?Leans.Last().V:0,Was_=Leans.Num()?Leans.Last().W:0,r=Hand==Right?1:-1;
 Look(What,.3f);if(What.Phone&&Hand==Right)Arms.Add({S->Now,.35f,.4f/K,.07f,3.1f*K,.75f,EDo::CallUp}); // the body is a recording of somebody who answers a telephone, slowed down; hand and fingers are put where they belong
 S->In(.22f*K,[&]{Lean(Was+5,Was_+2*r,.9f*K);});
 S->In(.33f*K,[&]{Reach(Hand,What,.85f*K,Grip);Goals[Hand].Last().Way=1;auto& C=Curls[Hand];C.Last().T=S->Now+.85f*K-.03f;C.Add({S->Now+.38f*K,EGrip::Open});});
 S->In(O.Contact,[&]{Take(Hand,What,.05f);});
 S->In(O.Moves,[&]{Carry(Hand,Where,1.08f*K);Goals[Hand].Last().Way=2;Lean(Was,Was_,1.1f*K);});
 S->In(O.Moves+.08f,[&]{if(Next)Look(*Next);else LookAhead();});
 return O;
}
FHandled FActing::PutDown(EHand Hand,FProp& What,FSpot Where,float Seconds,float Stays){
 const float K=Seconds/2.7f;FHandled O;O.Moves=.3f*K;O.Contact=1.9f*K;O.Done=O.Contact+Stays+.75f*K;const float Was=Leans.Num()?Leans.Last().V:0,Was_=Leans.Num()?Leans.Last().W:0;
 Look(Where,.3f);if(What.Phone&&Hand==Right)Arms.Add({S->Now,.35f,.34f/K,0,O.Done,.75f,EDo::CallDown});
 S->In(O.Moves,[&]{if(What.Phone)Reach(Hand,What,O.Contact-O.Moves);else Reach(Hand,Where,O.Contact-O.Moves);Goals[Hand].Last().Way=3;Curls[Hand].Pop();Curls[Hand].Last().Grip=EGrip::Tube;Lean(Was+4,Was_,1.2f*K);});
 S->In(O.Contact,[&]{Put(What,Where,.05f);});
 S->In(O.Contact+Stays,[&]{Fingers(Hand,EGrip::Open);Lean(Was,Was_,1.1f*K);});
 S->In(O.Contact+Stays+.17f,[&]{Free(Hand,.9f*K);});
 return O;
}
FActing& FActing::Gun(EGun How,int32 Tool,float Seconds){Guns.Add({S->Now,Seconds,float(How),0,Tool});return *this;}
FActing& FActing::Fire(){if(!Guns.Num()||Guns.Last().V==0)S->Fault(TEXT("Fire without a gun in hand"));Shots.Add(S->Now);return *this;}
FActing& FActing::Feel(EFeel What,float Much,float Seconds){Feels.Add({S->Now,Seconds,Much,0,int32(What)});return *this;}
FActing& FActing::Breath(float PerMinute,float Depth){Breaths.Add({S->Now,2,PerMinute,Depth});return *this;}
FActing& FActing::Tears(float Much,float Seconds){Wets.Add({S->Now,Seconds,Much});return *this;}
FActing& FActing::Dirt(float Much){Filth=Much;return *this;}
FActing& FActing::Blood(float Much){Gore=Much;return *this;}
FActing& FActing::Show(bool On){Shows.Add({S->Now,0,On?1.f:0.f});return *this;}

// ---------------------------------------------------------------- speech
static const Story::FLine* Words(const TCHAR* Id){
 if(const auto L=Story::LineOf(Id))return L;
#if !__has_include("StoryLines.inl")
 static const Story::FLine Rows[]={
#include "SceneWords.inl"
 };for(const auto& R:Rows)if(!FCString::Stricmp(R.Id,Id))return &R;
#endif
 return nullptr;
}
float FScene::Long(const TCHAR* Line) const{
 const auto L=Words(Line);if(!L)return 1.5f;if(L->Secs>.1f)return L->Secs;
 int32 Words=1,Stops=0;for(const TCHAR* C=L->Text;*C;C++){Words+=*C==' ';Stops+=*C=='.'||*C=='?'||*C=='!'||*C==',';}return FMath::Max(.7f,Words*.31f+Stops*.12f);
}
float FScene::Speak(const TCHAR* Line){
 const auto L=Words(Line);if(!L){Fault(FString::Printf(TEXT("no line %s in the script"),Line));return 1.5f;}
 FVoice V;V.Id=Line;V.Who=Story::WhoIs(L->Who);V.Text=L->Text;V.T=Now;V.Len=Long(Line);Voices.Add(V);Until(V.T+V.Len);return V.Len;
}
float FScene::Say(const TCHAR* Line,float Gap){const float L=Speak(Line);Now=FMath::Max(Now,Now+L+Gap);Until(Now);return L;}
void FScene::From(const TCHAR* Line,FSpot At){Sources.Add(Line,At);}

// ---------------------------------------------------------------- camera
void FScene::Line(uint8 A,uint8 B,int32 Side){Axes.Add({Now,A,B,Side<0?-1:1});}
void FScene::Cut(FShot To){Cuts.Add({Now,0,To,CutTo,EEase::Snap});}
void FScene::Move(float Seconds,FShot To,EEase Ease){if(!Cuts.Num())Fault(TEXT("Move before the first Cut"));Cuts.Add({Now,FMath::Max(.1f,Seconds),To,MoveTo,Ease});Until(Now+Seconds);}
void FScene::Pull(FSpot To,float Seconds){Pulls.Add({Now,FMath::Max(.05f,Seconds),To});}
void FScene::Hands(float Much,float Seconds){Unsteady.Add({Now,Seconds,Much});}
void FScene::Eyes(FActing& Lead,float Seconds){if(Now>0)Fault(TEXT("Eyes must come first"));Leader=Leader?Leader:Lead.Id;Cuts.Add({Now,Seconds,FShot(),InEyes,EEase::Smooth});Wait(Seconds);}
void FScene::Out(float Seconds,FShot To){if(!Cuts.Num()||Cuts.Last().Kind!=InEyes)Fault(TEXT("Out without Eyes"));Cuts.Add({Now,Seconds,To,OutOf,EEase::Smooth});Bars(true);Until(Now+Seconds);}
void FScene::Into(float Seconds){
 // Everyone ends where they stand afterwards, so the eyes we go into are already in the right place.
 for(uint8 Id:{uint8(Fields),uint8(Tompkins)})for(auto& P:People)if(P->Id==Id){
  if(const auto L=Leaves.Find(Id)){if(FVector::Dist2D(L->P,P->P)>8)P->Walk(*L,FMath::Max(120.f,float(FVector::Dist2D(L->P,P->P))/FMath::Max(.4f,Seconds-.6f)));else if(FMath::Abs(FRotator::NormalizeAxis(L->Yaw-P->Yaw))>4)P->Turn(L->Yaw-Base.Yaw,Seconds*.6f);}
  P->LookAhead();for(EHand H:{Left,Right})if(P->Goals[H].Num()&&P->Goals[H].Last().On)P->Free(H,.5f);
 }
 Cuts.Add({Now,Seconds,FShot(),BackIn,EEase::Smooth});Bars(false);Wait(Seconds);End=Now;
}
void FScene::Bars(bool On){BarKeys.Add({Now,.9f,On?1.f:0.f});}

// ---------------------------------------------------------------- light, picture, sound
void FScene::Lit(uint8 Id,float Side,float Up,float Tone,float Key,float Rim,float Fill,float Seconds){Lits.Add({Now,Seconds,Id,Side,Up,Tone,Key,Rim,Fill});}
void FScene::Lamp(FSpot At,float Tone,float Power,float Radius,float Seconds){Lamps.Add({Now,Seconds,At,Tone,Power,Radius});}
void FScene::Dim(FSpot At,float Radius,float To,float Seconds,bool Flicker){Dims.Add({Now,Seconds,At,Radius,To,Flicker});}
void FScene::Torch(FSpot At,FSpot Toward,float Power,float Tone,float Seconds){Torches.Add({Now,Seconds,At,Toward,Power,Tone});}
void FScene::Balance(float Kelvin,float Seconds){Whites.Add({Now,Seconds,Kelvin});}
void FScene::Grade(float Exposure,float Saturation,float Contrast,float Seconds){Grades.Add({Now,Seconds,Exposure,Saturation,Contrast});}
void FScene::Fade(float To,float Seconds,bool White){Fades.Add({Now,Seconds,To,White?1.f:0.f});Wait(Seconds);}
void FScene::Slow(float Rate,float Seconds){Slows.Add({Now,Seconds,FMath::Clamp(Rate,.05f,1.f)});}
void FScene::Shake(float Much,FSpot From){FCue Q;Q.T=Now;Q.Kind=CueShake;Q.At=From;Q.V=Much;Q.W=From.P.IsZero()&&From.Kind==FSpot::World?0:1;Cues.Add(Q);}
void FScene::Sound(const TCHAR* Name,FSpot At,float Volume,float Pitch){FCue Q;Q.T=Now;Q.Kind=CueSound;Q.Name=Name;Q.At=At;Q.V=Volume;Q.W=Pitch;Cues.Add(Q);}
void FScene::Loop(const TCHAR* Name,FSpot At,float Volume,float Seconds){FCue Q;Q.T=Now;Q.Kind=CueLoop;Q.Name=Name;Q.At=At;Q.V=Volume;Q.W=Seconds;Cues.Add(Q);}
void FScene::Wire(const TCHAR* Name,const FProp& Receiver,float Volume){FCue Q;Q.T=Now;Q.Kind=CueWire;Q.Name=Name;for(int32 i=0;i<Props.Num();i++)if(&*Props[i]==&Receiver){Q.At.Kind=FSpot::Prop;Q.At.Id=uint8(i);}Q.V=Volume;Q.W=600;Cues.Add(Q);}
void FScene::Hush(const TCHAR* Name){for(int32 i=Cues.Num()-1;i>=0;i--)if(auto& Q=Cues[i];Q.Kind==CueWire&&Q.Name==Name&&Q.T<=Now){Q.W=FMath::Max(.03f,Now-Q.T);return;}}
void FScene::Split(const TCHAR* Line,const TCHAR* From,float At){Splits.Add(FName(Line),FSplit{At,FString(From)});}
void FScene::Spray(const TCHAR* Kind,FSpot At,FSpot Toward,float Much){FCue Q;Q.T=Now;Q.Kind=CueSpray;Q.Name=Kind;Q.At=At;Q.To=Toward;Q.V=Much;Cues.Add(Q);}
void FScene::Beam(FSpot From,FSpot To,float Seconds){Beams.Add({Now,Seconds,From,To});}
void FScene::Cold(bool On){Colds.Add({Now,1,On?1.f:0.f});}
void FScene::Rain(float Much){Rains.Add({Now,1,Much});}
void FScene::Event(const TCHAR* Name){FCue Q;Q.T=Now;Q.Kind=CueEvent;Q.Name=Name;Cues.Add(Q);}
void FScene::Ride(USceneComponent* On){Aboard=On;if(On){Base.On=On;Base.Was=On->GetComponentTransform();}}
void FScene::Leave(uint8 Id,FSpot At){Leaves.Add(Id,At);}
void FScene::Then(uint8 Which){Next=Which;Until(Now);}
}
// ---------------------------------------------------------------- the scenes, a file for each chapter
#if __has_include("SceneRockledge.inl")
#include "SceneRockledge.inl"
#endif
#include "SceneHarrow.inl"
#if __has_include("ScenePinewood.inl")
#include "ScenePinewood.inl"
#endif
#if __has_include("SceneSkybreak.inl")
#include "SceneSkybreak.inl"
#endif
#if __has_include("SceneHotel.inl")
#include "SceneHotel.inl"
#endif
