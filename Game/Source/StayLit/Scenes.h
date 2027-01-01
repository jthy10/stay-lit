#pragma once
#include "CoreMinimal.h"
#include "Story.h"
#include "Components/SceneComponent.h"
// How a cutscene is written. Read Tools-local/CINEMA.md for the choices and SceneHarrow.inl (s08, the phone) for a whole one.
//
//   SCENE(SPhone,"booth_phone"){                                    the scene, and the mark it is built around
//    auto& F=S.Cast(Fields,S.Here(0));                        who is there, where, looking along the mark's arrow
//    S.Eyes(F);                                               we start in the players' own eyes
//    F.Reach(Right,Phone);S.Wait(.7f);S.Out(2.6f,Waist(Fields));   the hand, then the camera leaves the head
//    S.Say(TEXT("s08_01"));                                   the line; the clock moves on to its end
//    S.Into(1.8f);}                                           back into the eyes
//
// There is one clock, S.Now, in seconds. Only S.Wait, S.Say, S.Eyes, S.Into and S.Fade move it. Everything else starts at S.Now
// and runs on by itself. S.In(.4f,[&]{...}) does something .4 s from now (negative: ago) without moving the clock.
// Never add up seconds by hand: lines get their length from the recorded voice, so hang things on lines.
// Places are centimetres from a mark: ahead (along its arrow), right, up from the floor. Yaw is in degrees from the arrow, clockwise.
// The same code runs on every machine and again for the checks, so: no randomness, no static variables, nothing changed in the world.
class AField;class UWorld;class USceneComponent;
namespace Cine {
using namespace Story;
constexpr int32 SkipUse=210;          // ARunner::Use action: this player wants to skip
constexpr uint8 Extras=64;            // from here on people without a name: infected, passers-by
constexpr uint8 TheBoss=100;           // the boss of this map
enum class EPart:uint8 {Feet,Hips,Chest,Shoulder,Head,Eyes,Mouth,LeftHand,RightHand,Back};
enum EHand:uint8 {Left,Right};
// How the fingers close. Pinch: a key, a card, paper. Tube: a receiver, a glass, a rail. Flat: on a wall, a shoulder, a map.
enum class EGrip:uint8 {Rest,Flat,Tube,Pinch,Fist,Point,Gun,Open};
// What the whole body does, from captured motion. First row: standing. Second: use these while someone speaks. Third: down. Fourth: once. Last: infected.
enum class EDo:uint8 {
 Stand,Weary,Wait,Ready,LookAbout,Listen,
 Talk,TalkMore,Explain,Quarrel,Argue,Greet,
 Stool,StoolLow,Kneel,Crouch,Sit,LeanBar,
 Phone,Drink,PickUp,Search,Inspect,Comfort,Cry,Laugh,Wave,FaceInHands,
 Shake,Rise,Fall,Duck,Shove,          // once each: a handshake; from lying to standing, 3 s; pulled or shot down backwards; a flinch under something; two hands push someone off
 Shuffle,Lurch,Feed,Claw,Lie,Drop,
 CallUp,CallDown,                     // the back and shoulders of a man who takes a telephone off the wall and hangs it up; PickUp and PutDown use them
 Count}; // Claw: both arms out for someone, holding on. Drop: dies where it stands and lies there
// What the face and the breath do. Hard: decided. Wry: a joke he does not quite mean.
enum class EFeel:uint8 {Calm,Warm,Worried,Afraid,Horror,Grief,Relief,Joy,Angry,Hard,Wry,Weary,Doubt,Count};
enum class EGun:uint8 {Away,Low,Up};   // Away: on the belt, out of sight
enum class ECarry:uint8 {Ear,Mouth,Chest,Side,Forehead,Belt,Read,OffEar}; // a place on one's own body. Read: held up before the eyes. OffEar: a receiver three centimetres from the ear
enum class EEase:uint8 {Smooth,Linear,Out,In,Snap};

// A place. It stands still, or it belongs to a person or a prop and goes with them. A name alone means their eyes.
struct FSpot {
 enum EKind:uint8 {World,Person,Prop} Kind=World;uint8 Id=0;EPart Part=EPart::Feet;
 FVector P=FVector::ZeroVector;float Yaw=0;       // World: where it is. Otherwise: how far off, in the person's or the prop's own directions
 TWeakObjectPtr<USceneComponent> On;FTransform Was; // World: what carries it (a train, a helicopter), and where that was when the scene was written
 FSpot()=default;FSpot(EWho Who):Kind(Person),Id(Who),Part(EPart::Eyes){}
};
FSpot Of(uint8 Who,EPart Part=EPart::Eyes,double Ahead=0,double Right=0,double Up=0);

// ---------------------------------------------------------------- shots
struct FShot {
 enum EKind:uint8 {Size,Shoulder,Pair,Free} Kind=Size;
 uint8 Who=0,With=0;                               // whom we look at, and the one they are with (or the shoulder in front)
 float Tall=110,Mm=40,Stop=2.8f;                   // how much of them fills the frame (cm), lens, aperture
 float Angle=32,Height=0,Tilt=0,Unsteady=-1,Push=1.6f,Swing=0;
 FSpot From,To,Sharp;bool Goes=false,Crossed=false,HasSharp=false;
 // Changes to a ready-made shot. They return the shot, so they can be strung together.
 FShot& Lens(float InMm){Mm=InMm;return *this;}
 FShot& At(float F){Stop=F;return *this;}
 FShot& Round(float Degrees){Angle=Degrees;return *this;}   // 0 straight into the face, 90 profile, 140 from behind
 FShot& Up(float Cm){Height=Cm;return *this;}               // camera above the eyes (negative: below, makes them strong)
 FShot& Dutch(float Degrees){Tilt=Degrees;return *this;}
 FShot& Hand(float Much){Unsteady=Much;return *this;}       // 0 tripod, .3 calm, .6 worried, 1 to 1.6 danger. Unset: what S.Hands says
 FShot& Creep(float CmPerSecond){Push=CmPerSecond;return *this;} // slow push in; negative pulls back
 FShot& Orbit(float DegreesPerSecond){Swing=DegreesPerSecond;return *this;}
 FShot& On(FSpot What){Sharp=What;HasSharp=true;return *this;} // what is sharp, when it is not the one we look at
 FShot& Follow(){Goes=true;return *this;}                   // walks along with them instead of only turning after them
 FShot& Flip(){Crossed=true;return *this;}                  // from the other side of the line. You need a reason
 FShot& Loose(float K){Tall*=K;return *this;}               // 1.2: a fifth more room around them
};
// One person, by size. The camera is on this scene's side of the line, eyes on the upper third, room in front of the nose.
FShot EyesOf(uint8 Who);  // 22 cm, 85 mm
FShot Tight(uint8 Who);   // the face, 85 mm
FShot Bust(uint8 Who);    // 50 mm
FShot Waist(uint8 Who);   // 40 mm
FShot Knees(uint8 Who);   // 35 mm
FShot Full(uint8 Who);    // 32 mm
FShot Over(uint8 Shoulder,uint8 Who);   // past the first one's shoulder, onto the second
FShot Two(uint8 A,uint8 B);             // both, from the side of the line
FShot Behind(uint8 Who);                // behind their shoulder, looking where they look. The way back into the eyes starts here
FShot Insert(FSpot What,FSpot From,float Tall=20);   // a thing, seen from the direction of From
FShot Wide(FSpot From,FSpot To,float Mm=26);         // the camera exactly at From, looking at To

// ---------------------------------------------------------------- props
class FScene;
struct FProp {
 FScene* S=nullptr;uint8 Id=0;FString Mesh;FName Tag;FSpot At;float Scale=1;FRotator Turn=FRotator::ZeroRotator;
 FTransform InHand=FTransform(FVector(8.2,0,3.4)); // where it sits in a closed hand: x along the fingers, y to the thumb, z out of the palm
 struct FKey {float T=0;int32 By=-1;EHand Hand=Right;FSpot To;float Blend=.12f;};TArray<FKey> Keys;TArray<TPair<float,bool>> Seen;
 FProp& Fits(FVector Offset,FRotator Rot=FRotator::ZeroRotator){InHand=FTransform(Rot,Offset);return *this;}
 bool Phone=false;FProp& Receiver(){Phone=true;return *this;} // the receiver of a telephone: the hand, every finger and ECarry::Ear fit it. Reach for the prop itself, both to take it and to hang it up
 FProp& Show(bool On=true);                         // from now on
 FProp& Cord(FSpot From,const TCHAR* Resting);      // a coiled cord from there to it while it is off its place. Resting: the tag of the one the map hangs there, hidden meanwhile
 FSpot Socket;FName Rests;
 FSpot Off(double Ahead,double Right,double Up) const {FSpot Q;Q.Kind=FSpot::Prop;Q.Id=Id;Q.P=FVector(Ahead,Right,Up);return Q;}
 operator FSpot() const {return Off(0,0,0);}
};

// ---------------------------------------------------------------- people
struct FHandled {float Contact=0,Moves=0,Done=0;}; // seconds from the call: the fingers touch it, it moves, the hand has arrived (or is free again)
struct FActing {
 FScene* S=nullptr;uint8 Id=0;int32 Body=-1;bool Alive=false; // Body: which stranger or infected
 // ---- what the body does
 FActing& Do(EDo What,float Blend=.45f,float Speed=1,float From=0);  // From: seconds into the captured take
 FActing& Gesture(EDo What,float Seconds=2.5f,float From=0,float Weight=1); // arms and shoulders only, over whatever the legs do
 float Walk(FSpot To,float Pace=140);                                // goes there and ends turned as To says. Gives back how long it takes
 float Run(FSpot To){return Walk(To,430);}
 FActing& Turn(float Yaw,float Seconds=.8f);                         // on the spot, stepping. Degrees from the scene's arrow
 FActing& TurnTo(FSpot What,float Seconds=.8f);
 FActing& Lean(float Forward,float Right=0,float Seconds=.8f);       // degrees
 FActing& Sink(float Cm,float Seconds=.6f);                          // bends the knees, feet stay
 // ---- eyes, head and chest. Eyes go first, the head follows, the chest a little: Chest is how much of the way (0 to 1)
 FActing& Look(FSpot What,float Chest=.25f);
 FActing& Glance(FSpot What,float Seconds=.9f);                      // and back again; the head moves less
 FActing& LookAway(float Right=25,float Down=18);                    // thinking, remembering, ashamed
 FActing& LookAhead();
 // ---- hands
 FActing& Reach(EHand Hand,FSpot What,float Seconds=.65f,EGrip Grip=EGrip::Tube); // palm to the thing, and stays on it
 FActing& Palm(EHand Hand,FVector Fingers,FVector Facing);           // for the latest Reach: which way the fingers point and the palm faces, in the scene's directions
 FActing& Carry(EHand Hand,ECarry Where,float Seconds=.7f);
 FActing& Touch(EHand Hand,uint8 Other,EPart Part=EPart::Shoulder,float Seconds=.7f);
 FActing& Hug(uint8 Other,float Seconds=.9f);                        // both arms round them. Both should do it, standing 32 to 40 cm apart
 FActing& Free(EHand Hand,float Seconds=.55f);                       // back to what the body does
 FActing& Fingers(EHand Hand,EGrip Grip);
 FActing& Take(EHand Hand,FProp& What,float Blend=.12f);             // from now it is in that hand
 FActing& Put(FProp& What,FSpot Where,float Blend=.2f);              // from now it is there
 // Taking something and putting it down as people do: first the eyes, then the back, then the arm; the hand opens on the way and closes finger by finger, and
 // from that picture on the thing is tied to it. Seconds: for all of it. Next: where the eyes go as soon as the hand has it. Hang sounds on what comes back: S.In(Up.Moves,...)
 FHandled PickUp(EHand Hand,FProp& What,ECarry Where,float Seconds=2.4f,const FSpot* Next=nullptr,EGrip Grip=EGrip::Tube);
 FHandled PutDown(EHand Hand,FProp& What,FSpot Where,float Seconds=2.7f,float Stays=.55f); // Stays: how long the hand rests on it afterwards
 FActing& Gun(EGun How,int32 Tool=2,float Seconds=.5f);              // 2 pistol, 3 shotgun, 5 rifle, 4 the Zappp!
 FActing& Fire();                                                     // one shot from the gun in hand: flash, light, sound, kick
 // ---- face, breath and skin
 FActing& Feel(EFeel What,float Much=1,float Seconds=.6f);
 FActing& Breath(float PerMinute,float Depth=1);                     // 14 calm, 24 frightened, 34 after a run
 FActing& Tears(float Much=1,float Seconds=4);
 FActing& Dirt(float Much);FActing& Blood(float Much);
 FActing& Show(bool On=true);
 operator uint8() const {return Id;}

 // What the calls above leave behind; the player reads it, scenes do not.
 struct FAct {float T,Blend,Speed,From,Len,Weight;EDo What;};TArray<FAct> Acts,Arms;
 struct FStep {float T,Len;FVector A,B;float YawA,YawB,Pace;FSpot From,To;};TArray<FStep> Steps;
 struct FGaze {float T;FSpot What;float Chest=.25f,Head=1,Right=0,Down=0;bool Ahead=false;};TArray<FGaze> Gazes;
 struct FGoal {float T,Len;FSpot What;bool On=true,Own=false,Posed=false;ECarry Where=ECarry::Ear;EGrip Grip=EGrip::Tube;FVector Fingers=FVector::ZeroVector,Facing=FVector::ZeroVector;uint8 Way=0;};TArray<FGoal> Goals[2];
 struct FCurl {float T;EGrip Grip;};TArray<FCurl> Curls[2];
 struct FKey {float T,Len,V,W=0;int32 I=0;};TArray<float> Shots;TArray<FKey> Leans,Sinks,Guns,Feels,Breaths,Wets,Shows;float Filth=0,Gore=0;
 FSpot Begin,Stand;                                  // the same as places, for floors that move
 FVector P0=FVector::ZeroVector,P=FVector::ZeroVector;float Yaw0=0,Yaw=0; // where they start, and where they are at S.Now
};

// ---------------------------------------------------------------- the scene
struct FVoice {FName Id;uint8 Who=0;FString Text;float T=0,Len=0;};
class FScene {
public:
 AField* Field=nullptr;UWorld* World=nullptr;uint8 Scene=0;float Now=0,End=0;FSpot Base;
 // ---- places
 FSpot Here(double Ahead,double Right=0,double Up=0,float Yaw=0) const;                       // from this scene's own mark
 FSpot Mark(const TCHAR* Name,double Ahead=0,double Right=0,double Up=0,float Yaw=0);         // from another one
 FSpot MarkOr(const TCHAR* Name,const FSpot& Else) const;                                     // that mark, or Else while the map does not have it
 bool Has(const TCHAR* Name) const;
 // ---- people and things
 FActing& Cast(uint8 Who,FSpot At,EDo Doing=EDo::Stand);
 FActing& Dead(int32 Body,FSpot At,EDo Doing=EDo::Shuffle);                                   // an infected. Body 0 to 9 picks the person they were
 FActing& Passer(int32 Body,FSpot At,EDo Doing=EDo::Stand);                                   // a living stranger, same bodies as Dead
 FActing& Boss(FSpot At,EDo Doing=EDo::Stand);                                                // the boss of this map in his own body, dress and size; id TheBoss. End him at the mark "boss", the real one appears there
 FActing& Who(uint8 Id);
 FProp& Prop(const TCHAR* Mesh,FSpot At,FRotator Turn=FRotator::ZeroRotator,float Scale=1);   // "P_receiver" from Night/Props, or a full path
 FProp& Borrow(const TCHAR* Tag,const TCHAR* Else,FSpot At,FRotator Turn=FRotator::ZeroRotator); // takes the one the map has under this component tag, and gives it back
 // ---- the clock
 void Wait(float Seconds){Now+=Seconds;Until(Now);}
 void In(float Seconds,TFunctionRef<void()> Do){const float Was=Now;Now=FMath::Max(0.f,Now+Seconds);Do();Until(Now);Now=Was;}
 // ---- speech. Who speaks comes from the script. Say waits for the end and Gap more; Gap may be negative to be interrupted.
 float Say(const TCHAR* Line,float Gap=.3f);
 float Speak(const TCHAR* Line);                    // without waiting. Gives back the length
 float Long(const TCHAR* Line) const;               // how long it is
 void From(const TCHAR* Line,FSpot At);             // a voice without a body (television, loudspeaker, radio) comes from here. Say it before the line
 // ---- camera
 void Line(uint8 A,uint8 B,int32 Side=1);           // the line between two people; the camera stays on this side of it: 1 right of A looking at B, -1 left
 void Cut(FShot To);
 void Move(float Seconds,FShot To,EEase Ease=EEase::Smooth); // travels there in one shot, round people and not through them
 void Pull(FSpot To,float Seconds=.6f);             // focus goes there, until the next cut or move
 void Hands(float Much,float Seconds=.5f);          // how unsteady the operator is from now on
 void Eyes(FActing& Lead,float Seconds=1.1f);       // first of all: everyone is in their own eyes and walks to their place. Lead is whose hands do it
 void Out(float Seconds,FShot To);                  // everyone's camera leaves their eyes and ends in this shot
 void Into(float Seconds=1.9f);                     // everyone goes back into their own eyes, and the scene ends there
 void Bars(bool On);                                // the black bars; they come by themselves with Out and go with Into
 // ---- light, picture and sound
 // The face light that follows someone. Side: degrees from where they look, positive to their right. Tone: Kelvin.
 void Lit(uint8 Who,float Side=45,float Up=35,float Tone=3200,float Key=1,float Rim=.6f,float Fill=.18f,float Seconds=.8f);
 void Lamp(FSpot At,float Tone,float Power,float Radius=500,float Seconds=.4f);     // a real light in the room, in candela. The same place again changes it; 0 puts it out
 void Torch(FSpot At,FSpot Toward,float Power,float Tone=4300,float Seconds=.15f);     // a beam from here to there, both may move (a flashlight in a hand). Power 0 puts it out; 1 is a good flashlight, .3 a child's
 void Dim(FSpot At,float Radius,float To,float Seconds,bool Flicker=false);         // the map's own lamps around a place
 void Balance(float Kelvin,float Seconds=0);    // the light that looks white to the camera: 5200 when nobody says; lower turns lamps from orange to warm and the hall or the night blue
 void Grade(float Exposure,float Saturation=1,float Contrast=1,float Seconds=1);    // Exposure in stops
 void Fade(float To,float Seconds,bool White=false);                                // 1 black, 0 clear. Moves the clock
 void Slow(float Rate,float Seconds);                                               // this many seconds of real time at this rate; do not put a line over it
 void Shake(float Much,FSpot From=FSpot());                                         // .3 a door, .6 a blast near by, 1 on top of us
 void Sound(const TCHAR* Name,FSpot At,float Volume=1,float Pitch=1);               // a name AGunFX knows, or a full path
 void Loop(const TCHAR* Name,FSpot At,float Volume,float Seconds);                  // a bed under the scene that fades in and out
 void Wire(const TCHAR* Name,const FProp& Receiver,float Volume);                    // out of a receiver: goes where it goes, full at somebody's ear, quieter and thinner off it, lower while someone speaks. Until Hush, or the end of the scene
 void Hush(const TCHAR* Name);                                                      // the line of that name is cut off here
 void Split(const TCHAR* Line,const TCHAR* From,float At);                          // the subtitle of a line in two parts: the second begins with these words, so many seconds into it
 void Spray(const TCHAR* Kind,FSpot At,FSpot Toward,float Much=1);                  // "blood" "glass" "spark" "steam" "smoke" "dust" "muzzle" "snow" "ash" "ember"
 void Beam(FSpot From,FSpot To,float Seconds);                                       // a red sighting laser. Both ends may move
 void Cold(bool On=true);                                                           // breath can be seen
 void Rain(float Much);                                                             // drops on the lens
 // ---- the game. Everyone who listens to ACinema::OnEvent hears it, on every machine; also when the scene is skipped.
 void Event(const TCHAR* Name);
 void Ride(USceneComponent* Aboard);                // everything happens aboard this and moves with it (marks that move do it by themselves)
 void Then(uint8 Next);                             // that scene follows at once, with no frame of play between. Instead of Into
 void Leave(uint8 Who,FSpot At);                    // where a player stands afterwards. Unsaid: where the person was at the end, looking the same way

 // ---- what the player reads
 TArray<TUniquePtr<FActing>> People;TArray<TUniquePtr<FProp>> Props;TArray<FVoice> Voices;
 enum ECut:uint8 {CutTo,MoveTo,InEyes,OutOf,BackIn};struct FCut {float T,Len;FShot To;ECut Kind;EEase Ease;};TArray<FCut> Cuts;
 struct FPull {float T,Len;FSpot To;};TArray<FPull> Pulls;
 struct FKey {float T,Len,V,W=0,U=0;};TArray<FKey> Unsteady,BarKeys,Grades,Fades,Slows,Colds,Rains,Whites;
 struct FLit {float T,Len;uint8 Who;float Side,Up,Tone,Key,Rim,Fill;};TArray<FLit> Lits;
 struct FLamp {float T,Len;FSpot At;float Tone,Power,Radius;};TArray<FLamp> Lamps;
 struct FTorch {float T,Len;FSpot A,B;float Power,Tone;};TArray<FTorch> Torches;
 struct FBeam {float T,Len;FSpot A,B;};TArray<FBeam> Beams;
 struct FDim {float T,Len;FSpot At;float Radius,To;bool Flicker;};TArray<FDim> Dims;
 enum ECue:uint8 {CueEvent,CueSound,CueLoop,CueSpray,CueShake,CueWire};struct FCue {float T;ECue Kind;FString Name;FSpot At,To;float V=1,W=1;};TArray<FCue> Cues;
 struct FAxis {float T;uint8 A,B;int32 Side;};TArray<FAxis> Axes;
 TMap<uint8,FSpot> Leaves;TMap<FName,FSpot> Sources;struct FSplit{float At;FString From;};TMap<FName,FSplit> Splits;TWeakObjectPtr<USceneComponent> Aboard;uint8 Next=0,Leader=0; /* whose player pressed Use (Fields or Tompkins), known before the scene is written */ TArray<FString> Faults;
 void Until(float T){End=FMath::Max(End,T);}
 void Fault(const FString& What){Faults.AddUnique(What);}
 FScene()=default;FScene(const FScene&)=delete;FScene& operator=(const FScene&)=delete;
};
using FWrite=void(*)(FScene&);
struct FSceneEntry {FWrite Write=nullptr;const TCHAR* Mark=TEXT("");};
FSceneEntry& SceneAt(uint8 Scene);
struct FSceneRegister {FSceneRegister(uint8 Scene,const TCHAR* Mark,FWrite Write){auto& E=SceneAt(Scene);E.Write=Write;E.Mark=Mark;}};
}
// One scene. Name is its Story::EScene, At the mark it is built around.
#define SCENE(Name,At) static void Play_##Name(Cine::FScene& S);static Cine::FSceneRegister Register_##Name(Story::Name,TEXT(At),&Play_##Name);static void Play_##Name(Cine::FScene& S)
