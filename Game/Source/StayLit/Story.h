#pragma once
#include "CoreMinimal.h"
// The campaign: what its rules, cutscenes, people, maps and screens agree on. Nothing here has code of its own.
class AField;class ARunner;class UCanvas;
namespace Story {
enum EChapter:int32 {ChRockledge,ChHarrow,ChPinewood,ChSkybreak,ChHotel,Chapters};
constexpr int32 HotelMap=8;           // the skyscraper; 3 to 6 are the four towns, 7 is the whole night line
inline int32 MapOf(int32 Chapter){static const int32 M[Chapters]={6,4,5,3,HotelMap};return M[FMath::Clamp(Chapter,0,Chapters-1)];}
// Everyone who can be seen. The order is saved nowhere, but the model names follow it: /Game/Night/Cast/SK_<Name>.
enum EWho:uint8 {Nobody,Fields,Tompkins,Claire,Mia,Ruth,Danny,Segal,Barman,PatronA,PatronB,PatronC,WhoCount};
inline const TCHAR* NameOf(uint8 Who){static const TCHAR* const N[]={TEXT(""),TEXT("Fields"),TEXT("Tompkins"),TEXT("Claire"),TEXT("Mia"),TEXT("Ruth"),TEXT("Danny"),TEXT("Segal"),TEXT("Barman"),TEXT("PatronA"),TEXT("PatronB"),TEXT("PatronC")};return N[Who<WhoCount?Who:0];}
// The cutscenes, in the order of Pipeline/Story/script.txt. SPart is used for each of the three pieces.
enum EScene:uint8 {SNone,SLastCall,SPatient,SDown,SPlatform,SMotorman,SShotgun,SPhone,SDeparture,SPinewood,SForeman,SKey,SArsenal,SSkybreak,SRadio,SOperator,SDeal,SRide,SHotel,SLobby,SPart,SZappp,SReunion,SRoof,SSegal,SLastLight,SceneCount};
// The pieces of the Zappp!, one bit each: second, fifth and fourteenth floor.
enum EPiece:uint8 {PieceCoil=1,PieceCell=2,PieceLens=4,PieceAll=7};
// What the mouth can do. These are the names of the morph targets on every face, each 0 to 1. Lips.bin holds the first eleven for every line.
enum EFace:uint8 {FcOpen,FcWide,FcRound,FcPress,FcBite,FcTongue,FcTeeth,FcUpper,FcLower,FcSmile,FcFrown,FcBlinkL,FcBlinkR,FcBrowUp,FcBrowDown,FcBrowSad,FcSquint,FcSneer,FaceCount};
inline const TCHAR* FaceName(int32 F){static const TCHAR* const N[FaceCount]={TEXT("Open"),TEXT("Wide"),TEXT("Round"),TEXT("Press"),TEXT("Bite"),TEXT("Tongue"),TEXT("Teeth"),TEXT("Upper"),TEXT("Lower"),TEXT("Smile"),TEXT("Frown"),TEXT("BlinkL"),TEXT("BlinkR"),TEXT("BrowUp"),TEXT("BrowDown"),TEXT("BrowSad"),TEXT("Squint"),TEXT("Sneer")};return N[F];}
}
