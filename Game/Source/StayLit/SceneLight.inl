// The light of the cutscenes, set by hand like on a film set: scene by scene, hung on cuts and on lines of speech, never on seconds.
// Rules and the plans from above are in Tools-local/LIGHT.md. Included by Cinema.cpp after CinemaLens.inl.
//
// Two kinds of lamps. ROOM lamps stand where something in the set shines (a bracket over the phone, the window to the platform). They light
// everything, throw shadows with a real source size and put the men's own shadows on the wall. FACE lamps belong to one person and light
// only people: they come from the direction of one of the room lamps, but stand where a gaffer would push it: 24 to 66 degrees off the
// nose, on the side the camera is not on. So the near cheek falls into shade, and the wall stays darker than the face.
// Each has a key, a soft edge from behind, a weak wide fill, and a spark in the eyes that lights nothing else (no diffuse light at all).
// Powers are candela, what falls on a face is lux. Exposure stands still: 0 stops shows 3.5 lux on fair skin a little over the middle.
// A scene without a plan of its own gets the baseline (LightAny): the same rules, with the lamps the map really has near the stage.
// lit.SceneLight 0 (or -OldLight) leaves everything as it was, 1 lights only the scenes that have been passed (Passed), 2 all of them. The default is 0 until the first ones are. -LightLog writes what falls on each face.
#include "Components/RectLightComponent.h"
#include "SceneViewExtension.h"
static TAutoConsoleVariable<int32> SceneLight_(TEXT("lit.SceneLight"),0,TEXT("light of the cutscenes: 0 as it was, 1 only the scenes that have been passed, 2 all"));
namespace Cine {
static TAutoConsoleVariable<int32> FaceGuard_(TEXT("lit.FaceGuard"),1,TEXT("1: in no light, old or new, does the exposure of a cutscene open so far that a face burns white"));
static TAutoConsoleVariable<int32> RoomLight_(TEXT("lit.RoomLight"),1,TEXT("1: in the old light the wall behind whoever speaks gets a little light of its own, and heads get an edge against the dark"));
static TAutoConsoleVariable<int32> OwnTone_(TEXT("lit.OwnTone"),1,TEXT("1: Tompkins, Ruth and Danny keep their own skin tone: the lamps on them, not the picture, are turned down or up until it is right"));
enum class ELamp:uint8 {Spot,Ball,Pane}; // Pane: a window or a soft box, shines to one side
struct FLevel {float T,Len,V;};
struct FRoomLamp {
 FName Name;FSpot At,Aim;ELamp Kind=ELamp::Spot;float Power=0,Tone=3200,Reach=700,Cone=55,Size=6,Wide=60,High=60,Haze=0;
 bool Shadow=true,Motive=true,Wired=false;FSpot Wire;TArray<FLevel> Levels,Tones;ULocalLightComponent* L=nullptr;float Now=0,ToneNow=3200;TWeakObjectPtr<ULightComponent> Theirs;bool Sun=false; // Theirs: a lamp of the map or of the scene itself, only looked at. Sun: the moon, its Now is lux
 // Motive: a face may take its key or its edge from here
 FRoomLamp& Spread(float Degrees){Cone=Degrees;return *this;}
 FRoomLamp& Glow(float Cm){Size=Cm;return *this;}                        // radius of the glowing thing itself: how soft the shadows are
 FRoomLamp& Box(float W,float H){Kind=ELamp::Pane;Wide=W;High=H;return *this;}
 FRoomLamp& Bare(){Kind=ELamp::Ball;return *this;}
 FRoomLamp& Far(float Cm){Reach=Cm;return *this;}
 FRoomLamp& Air(float Much){Haze=Much;return *this;}                     // below .5 a soft glow, from there on the haze shows its beam (Air.inl picks those)
 FRoomLamp& Open(){Shadow=false;return *this;}                           // throws no shadows
 FRoomLamp& Plain(){Motive=false;return *this;}                          // no face is lit from here
 FRoomLamp& Mains(FSpot Where){Wired=true;Wire=Where;return *this;}      // goes up and down with the map's lamps there (S.Dim)
};
struct FFaceSet {float T=0,Len=.8f;uint8 Who=0;float Key=3.2f,Fill=.2f,Edge=1,Spark=1,Side=0,Up=0;FName From,Behind;};
struct FLook {float Saturation=1,Contrast=1;FVector4 Shade=FVector4(1,1,1,1),Middle=FVector4(1,1,1,1),High=FVector4(1,1,1,1);};
struct FLookKey {float T,Len;FLook L;};
struct FBeam {float Far=150,Share=1;bool Known=false;}; // where a face lamp hangs so that it reaches nobody else, and how much of it is left if there is no such place
struct FFaceRig {USpotLightComponent *Key=nullptr,*Edge=nullptr,*Fill=nullptr,*Spark=nullptr;FBeam KeyBy,EdgeBy,FillBy;float KeyYaw=0,KeyUp=35,EdgeYaw=0,ToKey=0,ToUp=35,ToEdge=0,Tone=3200,EdgeTone=6000,ToTone=3200,ToEdgeTone=6000;int32 KeyFrom=-1,EdgeFrom=-1,Cut=-2;float Room=0,ToRoom=0; // Room: what the lamps of the map put on this face by themselves, lux
 void Each(TFunctionRef<void(ULocalLightComponent*)> Do) const{Do(Key);Do(Edge);Do(Fill);Do(Spark);}
};
struct FTame {float To=1,Now=1,Raw=0;}; // how far a lamp that hangs too near to somebody is turned down
struct FWash {USpotLightComponent* L=nullptr;float To=0,Now=0,Tone=3200,NextPower=0,NextTone=3200;FVector P=FVector::ZeroVector,Aim=FVector::ZeroVector,NextP=FVector::ZeroVector,NextAim=FVector::ZeroVector;bool Moves=false;};
struct FHair {USpotLightComponent* L=nullptr;FBeam By;float Yaw=0,To=0,Now=0;int32 Cut=-9;};
struct FOwn {float K=1,To=1;}; // how far his own lamps are turned down or up
struct FGaffer {
 USpotLightComponent* Steel[2]={nullptr,nullptr};FWash Wash[2];TMap<int32,float> Pulled;TMap<uint8,FHair> Hair;TMap<uint8,FOwn> Skins;float Brightest=0,WashNext=0,OwnNext=0,OwnT=0;FVector WashFrom=FVector::ZeroVector,WashWay=FVector::ForwardVector;int32 WashCut=-9,OwnCut=-9;
 FPlay& S;bool On=false;TArray<TUniquePtr<FRoomLamp>> Room;TArray<FFaceSet> Faces;TArray<FLevel> Stops;TArray<FLookKey> Looks;TMap<uint8,FFaceRig> Rigs;
 struct FHouse {FSpot At;float Radius;TArray<FLevel> To;};TArray<FHouse> Houses;   // the map's own lamps, turned down around a place
 struct FFlag {FSpot At;FVector Size;float Yaw;};TArray<FFlag> Flags;              // things outside the picture that throw a shadow into it
 TMap<TWeakObjectPtr<ULightComponent>,FTame> Tamed;float Ev=0,ToEv=0,In=1,Told=0,Asked=0,Near=0;double Flipped=-99;bool KeepLamps=false,Base=false,Measured=false;TArray<FScene::FLit> Lits;TArray<FScene::FLamp> Lamps;                                      // KeepLamps: the scene's own S.Lamp calls stay (flashes, sirens, sparks)
 explicit FGaffer(FPlay& P):S(P){}
 // ---- when. A line's start, its end, an event, and the cut that belongs to a moment.
 float Line(const TCHAR* Id,float Off=0) const{for(const auto& V:S.Sheet.Voices)if(V.Id==Id)return V.T+Off;UE_LOG(LogTemp,Display,TEXT("LIGHT no line %s in this scene"),Id);return 1e6f;}
 float After(const TCHAR* Id,float Off=0) const{for(const auto& V:S.Sheet.Voices)if(V.Id==Id)return V.T+V.Len+Off;return 1e6f;}
 float Cut(float T,float Within=1.2f) const{float Best=T,Gap=Within;for(const auto& C:S.Sheet.Cuts)if(C.Kind==FScene::CutTo&&FMath::Abs(C.T-T)<Gap){Gap=FMath::Abs(C.T-T);Best=C.T;}return Best;}
 float Change(float T,float Within=1.5f) const{float Best=T,Gap=Within;for(const auto& C:S.Sheet.Cuts)if(FMath::Abs(C.T-T)<Gap){Gap=FMath::Abs(C.T-T);Best=C.T;}return Best;} // a move of the camera counts too
 float When(const TCHAR* Event) const{for(const auto& C:S.Sheet.Cues)if(C.Kind==FScene::CueEvent&&C.Name==Event)return C.T;return 1e6f;}
 // ---- what
 FRoomLamp& Lamp(const TCHAR* Name,FSpot At,FSpot Aim,float Power,float Tone){auto& L=*Room.Add_GetRef(MakeUnique<FRoomLamp>());L.Name=Name;L.At=At;L.Aim=Aim;L.Power=Power;L.Tone=Tone;return L;}
 void Set(const TCHAR* Name,float T,float Level,float Len=0,float Tone=0){for(auto& L:Room)if(L->Name==Name){L->Levels.Add({T,Len,Level});if(Tone>0)L->Tones.Add({T,Len,Tone});}}
 // How a face is lit from T on. Key: lux. Fill: share of the key. Edge: times the key. Who 0: everybody who has nothing of his own.
 FFaceSet& Face(uint8 Who,float T,float Key,float Fill=.2f,float Edge=1){auto& F=Faces.AddDefaulted_GetRef();F.Who=Who;F.T=T;F.Key=Key;F.Fill=Fill;F.Edge=Edge;return F;}
 void Stop(float T,float Much,float Len=0){Stops.Add({T,Len,Much});}
 void Look(float T,const FLook& L,float Len=0){Looks.Add({T,Len,L});}
 FHouse& House(FSpot At,float Radius,float To){auto& H=Houses.AddDefaulted_GetRef();H.At=At;H.Radius=Radius;H.To.Add({0,0,To});return H;}
 void Flag(FSpot At,FVector Size,float Yaw=0){Flags.Add({At,Size,Yaw});}
 const FFaceSet* FaceOf(uint8 Who,const FFaceSet** Before) const{const FFaceSet *Own=nullptr,*OwnWas=nullptr,*Any=nullptr,*AnyWas=nullptr;for(const auto& F:Faces)if(F.T<=S.T){if(F.Who==Who){OwnWas=Own;Own=&F;}else if(!F.Who){AnyWas=Any;Any=&F;}}*Before=Own?OwnWas:AnyWas;return Own?Own:Any;}
};
// ---------------------------------------------------------------- the looks of the chapters. Blacks stay deep with a little colour in them.
static FLook Chapter(int32 Which){
 FLook L;switch(Which){
 case 1:L.Shade=FVector4(.90,1.0,1.07,1);L.Middle=FVector4(1.0,1.0,1.0,1);L.High=FVector4(1.06,1.0,.91,1);L.Saturation=1.0f;L.Contrast=1.14f;break;  // Rockledge: amber inside, steel and rain outside
 case 2:L.Shade=FVector4(.90,1.05,.99,1);L.Middle=FVector4(1.0,1.01,.97,1);L.High=FVector4(1.06,1.0,.90,1);L.Saturation=.94f;L.Contrast=1.13f;break;   // Harrow: old tubes, tungsten
 case 3:L.Shade=FVector4(.96,.99,1.03,1);L.Middle=FVector4(1.02,1.0,.97,1);L.High=FVector4(1.08,.99,.87,1);L.Saturation=.88f;L.Contrast=1.12f;break;   // Pinewood: ash, and what still burns
 case 4:L.Shade=FVector4(.88,.99,1.12,1);L.Middle=FVector4(.98,1.0,1.03,1);L.High=FVector4(1.05,1.0,.93,1);L.Saturation=.93f;L.Contrast=1.10f;break;   // Skybreak: blue night, sodium
 case 5:L.Shade=FVector4(.95,.99,1.06,1);L.Middle=FVector4(1.02,1.0,.97,1);L.High=FVector4(1.07,1.0,.89,1);L.Saturation=1.0f;L.Contrast=1.12f;break;    // the hotel: gold, and rain on glass
 default:L.Shade=FVector4(.88,1.0,1.10,1);L.Middle=FVector4(.98,1.0,1.02,1);L.High=FVector4(1.02,1.0,.97,1);L.Saturation=.90f;L.Contrast=1.14f;}       // the roof: steel
 return L;
}
// ---------------------------------------------------------------- s08, the phone
static void LightPhone(FGaffer& G){
 auto& Q=G.S.Sheet;const FSpot Top=Q.Here(-58,-12,222);G.Look(0,Chapter(2));G.House(Q.Here(-60,90,222),420,.16f);
 // Over the telephone: he prays under it with the face to the wall. With his back to the wall it is the light on his hair and shoulders.
 FSpot Shade=Q.MarkOr(TEXT("booth_phone_lamp"),Q.Here(39,-8,191)),Strip=Q.MarkOr(TEXT("booth_map_lamp"),Q.Here(36,-150,213));Shade.P.Z-=3;Strip.P.Z-=3;
 G.Lamp(TEXT("phone"),Shade,Q.Here(2,-4,92),.6f,2900).Spread(66).Glow(5).Far(420).Air(.35f).Mains(Top);
 // Over the city map, to his left: the key while his family is on the line, and the light he reads the map by.
 G.Lamp(TEXT("map"),Strip,Q.Here(2,-58,118),2.4f,2850).Spread(68).Glow(9).Far(520).Air(.3f).Mains(Top);
 // The platform: what is left of its tubes. It comes in over the police locker in front of the side window, so a band of cold light
 // lies at the height of heads and shoulders, and along the back wall it shows every blister of the paint.
 G.Lamp(TEXT("hall"),Q.Here(-36,480,256),Q.Here(4,0,152),34,6400).Spread(28).Glow(8).Far(1100).Air(2.2f);
 // And the front glass, wide and weak: the colour of the shade in this room.
 G.Lamp(TEXT("glass"),Q.Here(-284,-30,186),Q.Here(60,0,120),1.6f,5600).Box(300,90).Far(620).Open();
 // The small lamp on the dispatcher's desk, behind the camera: for whoever turns into the room.
 G.Lamp(TEXT("desk"),Q.Here(-206,22,124),Q.Here(0,20,120),.7f,2500).Bare().Glow(9).Far(460).Open().Mains(Top);

 const float Hello=G.Line(TEXT("s08_04")),Her=G.Cut(G.Line(TEXT("s08_06"))),Other=G.Cut(G.Line(TEXT("s08_10"),1.9f),1.6f),Mia=G.Cut(G.Line(TEXT("s08_11"))),Dead=G.When(TEXT("phone_dead")),Gone=G.Cut(G.Line(TEXT("s08_16"))),Hangs=G.Change(G.After(TEXT("s08_16"),4.9f)),Map=G.Cut(G.Line(TEXT("s08_18"))),Read=G.Cut(G.Line(TEXT("s08_19"))),Doubt=G.Cut(G.Line(TEXT("s08_20"))),Yes=G.Cut(G.Line(TEXT("s08_21"))),Home=G.Cut(G.After(TEXT("s08_21"),.9f));
 // Waiting: the lamp over the phone and nothing else for him.
 G.Set(TEXT("map"),0,.45f);G.Face(Fields,0,2.3f,.14f,.9f).From=TEXT("phone");G.Face(Tompkins,0,2.5f,.18f,1.1f);G.Stop(0,-.1f);
 // "Hello?" The warm side of the room comes up so slowly that nobody sees it happen; the hall steps back.
 G.Set(TEXT("map"),Hello,1.1f,7);G.Set(TEXT("hall"),Hello,.7f,7);{auto& F=G.Face(Fields,Her,3.1f,.19f,.9f);F.From=TEXT("map");F.Behind=TEXT("phone");}
 // Seen from the side of the receiver the map lamp would stand beside the lens. There the desk lamp takes over.
 {auto& F=G.Face(Fields,Other,2.9f,.18f,1);F.From=TEXT("desk");F.Behind=TEXT("phone");}
 // Mia: the softest and warmest picture of the scene.
 G.Set(TEXT("map"),Mia,1.25f,3,2700);G.Set(TEXT("hall"),Mia,.5f,4);{auto& F=G.Face(Fields,Mia,3.4f,.26f,.8f);F.From=TEXT("map");F.Behind=TEXT("phone");}
 // The line dies: the mains drop by themselves (S.Dim), and what is left is the cold of the platform.
 G.Set(TEXT("hall"),Dead,1.25f,1.6f);G.Set(TEXT("glass"),Dead,1.5f,1.6f);G.Stop(Gone,-.35f);{auto& F=G.Face(Fields,Gone,1.9f,.12f,1.4f);F.From=TEXT("glass");F.Side=44;F.Behind=TEXT("hall");}{auto& F=G.Face(Tompkins,Gone,1.8f,.14f,1.5f);F.From=TEXT("glass");F.Side=-12;F.Behind=TEXT("hall");} // the glass is as wide as the wall: a little further along it, and it comes from the side
 {FLook L=Chapter(2);L.Saturation=.80f;G.Look(Dead,L,3.5f);}
 // The mains are back, but the room never gets as warm again.
 G.Set(TEXT("map"),Hangs,.5f,2,3200);G.Set(TEXT("phone"),Hangs,1,2,3200);{auto& F=G.Face(Fields,Hangs,2.3f,.13f,1.2f);F.From=TEXT("phone");F.Len=2;}{auto& F=G.Face(Tompkins,Hangs,2.7f,.18f,1.4f);F.From=TEXT("phone");F.Behind=TEXT("hall");F.Len=2;}
 // The map, and the sheet about the camp: now somebody reads, so there is light to read by.
 G.Set(TEXT("map"),Map,1.3f,0,3000);G.Stop(Map,-.1f);G.Face(Fields,Map,2.8f,.16f,1.1f).From=TEXT("map");G.Set(TEXT("hall"),Read,.9f);{auto& F=G.Face(Tompkins,Read,3,.2f,1.2f);F.From=TEXT("desk");F.Side=36;F.Behind=TEXT("hall");}
 {FLook L=Chapter(2);L.Saturation=.90f;G.Look(Map,L,3);}
 G.Face(Fields,Doubt,2.8f,.18f,1.1f);G.Face(Tompkins,Yes,3.2f,.2f,1.2f);G.Face(Fields,Home,2.9f,.2f,1);
}
// ---------------------------------------------------------------- s01, the pub
static void LightPub(FGaffer& G){
 auto& Q=G.S.Sheet;G.KeepLamps=true;G.Look(0,Chapter(1)); // the police car and the lamp outside are the scene's own
 const FSpot Window=Q.MarkOr(TEXT("pub_window"),Q.Here(-400,35,138,180));const auto Pane=[&](double Into,double Up){FSpot P=Window;P.P-=FRotator(0,Window.Yaw,0).Vector()*Into;P.P.Z=Q.Here(0).P.Z+Up;return P;}; // from the glass into the room
 const float Inside=G.Cut(4.6f,2),Tv=G.Cut(G.Line(TEXT("s01_04"),4),2),Glass=G.Cut(G.Line(TEXT("s01_09"),-1.5f),3),Out=G.After(TEXT("s01_09"),.7f),Bang=G.Line(TEXT("s01_10")),Fight=G.Line(TEXT("s01_11")),Still=G.Cut(G.Line(TEXT("s01_14"),-1),4);
 // The room steps back behind the bar once we are in it. From the street the window has to glow as the set has it.
 {auto& H=G.House(Q.Here(-90,90,220),900,1);H.To.Add({Inside,0,.55f});H.To.Add({Glass,2,.38f});H.To.Add({Out,0,.5f});H.To.Add({Bang,0,.32f});}
 // Pendants over the bar. Each man has the one beyond his friend, so the light crosses between them and both outer cheeks fall off.
 G.Lamp(TEXT("bar_right"),Q.Here(128,158,200),Q.Here(84,110,96),1.9f,2700).Spread(72).Glow(7).Far(520).Air(.3f);
 G.Lamp(TEXT("bar_left"),Q.Here(128,-262,200),Q.Here(84,-170,96),1.7f,2700).Spread(72).Glow(7).Far(520).Air(.3f);
 G.Lamp(TEXT("street"),Pane(-60,190),Pane(300,120),9,7600).Box(360,180).Far(1000);
 G.Lamp(TEXT("bar"),Q.Here(128,-55,200),Q.Here(86,-40,96),1.3f,2700).Spread(70).Glow(7).Far(420).Air(.3f);
 G.Lamp(TEXT("fire"),Q.Here(30,585,62),Q.Here(0,200,110),7,1900).Bare().Glow(20).Far(800).Open();
 G.Lamp(TEXT("tv"),Q.Here(250,262,228),Q.Here(72,0,150),3,9000).Box(70,42).Far(620).Open();
 G.Stop(0,.9f);G.Stop(Inside,0);G.Face(0,0,2.9f,.2f,1);G.Face(Fields,0,2.8f,.19f,.8f).Behind=TEXT("street");{auto& F=G.Face(Tompkins,0,2.9f,.2f,1.1f);F.From=TEXT("bar_right");F.Behind=TEXT("street");}G.Face(Barman,0,2.3f,.16f,.9f);
 // The news: the blue of the screen gets into the gold.
 G.Set(TEXT("tv"),0,.5f);G.Set(TEXT("tv"),Tv,1.5f,1);{auto& F=G.Face(Fields,Tv,2.3f,.16f,.9f);F.From=TEXT("tv");F.Behind=TEXT("fire");}G.Face(Fields,G.Cut(G.Line(TEXT("s01_05"))),2.7f,.17f,.9f).From=TEXT("bar_left");
 // At the glass the street lights him, and the warm room is only an edge behind his ear.
 G.Set(TEXT("street"),Glass,1.6f,2);G.Face(0,Glass,2.1f,.13f,1.3f).From=TEXT("street");{auto& F=G.Face(Fields,Glass,2.3f,.15f,1.3f);F.From=TEXT("street");F.Behind=TEXT("bar");}{auto& F=G.Face(Tompkins,Glass,2.4f,.18f,1.4f);F.From=TEXT("street");F.Behind=TEXT("bar_right");}
 {FLook L=Chapter(1);L.Saturation=.88f;G.Look(Glass,L,4);}G.Stop(Out,.6f);G.Stop(G.Cut(Out+5,3),0);
 // The fight: fire on one side, the broken window on the other, and the lamps over the bar swing out of it. Everything that moves stays readable.
 G.Set(TEXT("fire"),Fight,1.8f,1);G.Set(TEXT("bar"),Fight,.4f,.6f);G.Set(TEXT("bar_left"),Fight,.6f,.6f);G.Stop(Fight,.15f,.5f);for(const uint8 Who:{uint8(0),uint8(Fields),uint8(Tompkins)})G.Face(Who,Fight,2.7f,Who==Tompkins?.18f:.14f,1.5f).Len=.4f;
 // Afterwards nobody has lit the room again: half of the gold is gone.
 G.Set(TEXT("bar_right"),Still,.75f,2,3000);G.Stop(Still,0);G.Face(Fields,Still,2.5f,.16f,1.2f);G.Face(Tompkins,Still,2.7f,.2f,1.3f);
 {FLook L=Chapter(1);L.Saturation=.84f;L.High=FVector4(1.03,1.0,.95,1);G.Look(Still,L,3);}
}
// ---------------------------------------------------------------- every other scene, until it has a plan
// The lamps of the map near the stage are the reasons, the scene's own S.Lamp too. Nothing of the map is changed: the key follows what the
// place gives, and the exposure is set to the face, so the wall ends up about one and a half stops under it wherever we are.
static int32 ChapterOf(uint8 Scene){return Scene<=SDown?1:Scene<=SDeparture?2:Scene<=SArsenal?3:Scene<=SRide?4:Scene<=SReunion?5:6;}
static void LightAny(FGaffer& G){
 auto& S=G.S;G.Base=G.KeepLamps=true;G.Look(0,Chapter(ChapterOf(S.Sheet.Scene)));G.Face(0,0,1,.2f,1);const FVector Mid=S.At(S.Sheet.Base);
 const auto Add=[&](ULightComponent* L,bool Sun){auto& R=G.Lamp(*L->GetName(),FSpot(),FSpot(),0,3200);R.Theirs=L;R.Sun=Sun;};
 for(auto& L:S.Lamps)if(L.Key)Add(L.Key,false);for(auto& T:S.Torches)if(T.Key)Add(T.Key,false);
 for(TObjectIterator<ULightComponent> L;L;++L){if(L->GetWorld()!=S.World||L->GetOwner()==S.C||!L->IsRegistered()||!L->IsVisible()||Cast<ARunner>(L->GetOwner()))continue;const auto P=Cast<ULocalLightComponent>(*L);
  if(L->IsA<UDirectionalLightComponent>())Add(*L,true);else if(P&&P->AttenuationRadius>150&&FVector::Dist(P->GetComponentLocation(),Mid)<3200)Add(*L,false);}
}
typedef void (*FLightPlan)(FGaffer&);
static FLightPlan PlanOf(uint8 Scene){switch(Scene){
 case SLastCall:return &LightPub;
 case SPhone:return &LightPhone;
 default:return &LightAny;}}
// ---------------------------------------------------------------- hanging and working them
static int32 NewLight(){static const bool Old=FParse::Param(FCommandLine::Get(),TEXT("OldLight"));return Old?0:SceneLight_.GetValueOnGameThread();}
template<class K> static K* Hang_(FPlay& S,float Reach){
 auto L=NewObject<K>(S.C);L->SetMobility(EComponentMobility::Movable);L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(0);L->SetAttenuationRadius(Reach);L->SetUseTemperature(true);L->SetCastShadows(false);L->SetVolumetricScatteringIntensity(0);L->SetVisibility(false);return L;
}
static void Size_(ULocalLightComponent* L,float R){if(auto P=Cast<UPointLightComponent>(L)){P->SetSourceRadius(R);P->SetSoftSourceRadius(R*.5f);}}
static void OnlyPeople(ULocalLightComponent* L){L->SetLightingChannels(false,false,true);L->SetIndirectLightingIntensity(0);L->SetAffectReflection(false);} // no bounce: it would be seen on the wall
// What S.Dim has made of the map's lamps at a place.
static float Dimmed(FPlay& S,const FVector& P){
 float To=1;for(const auto& Q:S.Sheet.Dims)if(Q.T<=S.T&&FVector::Dist(P,S.At(Q.At))<Q.Radius){const float U=S.T-Q.T;float K=Soft(U/FMath::Max(.02f,Q.Len));if(Q.Flicker&&U<Q.Len+.9f)K=FMath::Clamp(K+(FMath::PerlinNoise1D(U*17)>.05f?-.75f:.2f)*(1-U/(Q.Len+.9f)),0.f,1.f);To=FMath::Lerp(To,Q.To,K);}return To;
}
static float Apart(double A,double B){return float(FRotator::NormalizeAxis(A-B));}
// A lamp somebody else has hung: how many candela it gives (the moon: lux), and how warm it is.
static float Strength(const ULightComponent* L,float As=-1){
 if(!L->IsVisible()||!L->IsRegistered())return 0;const auto P=Cast<ULocalLightComponent>(L);const float I=As<0?L->Intensity:As;if(!P)return I;
 switch(P->IntensityUnits){case ELightUnits::Candelas:return I;case ELightUnits::Lumens:return I/(4*UE_PI);default:return I*16/10000;}
}
static float Warmth(const ULightComponent* L){
 if(L->bUseTemperature)return FMath::Clamp(L->Temperature,2300.f,8600.f);const FLinearColor C(L->LightColor);const float Blue=C.B/FMath::Max(.02f,C.R);float A=1700,B=12000;
 for(int32 i=0;i<12;i++){const float M=(A+B)*.5f;const auto K=FLinearColor::MakeFromColorTemperature(M);(K.B/FMath::Max(.02f,K.R)<Blue?A:B)=M;}return FMath::Clamp(A,2300.f,8600.f); // no face goes as orange as a fire or as blue as a screen
}
static FVector Hangs(FPlay& S,const FRoomLamp& L,const FVector& H){const auto T=L.Theirs.Get();return L.Sun&&T?H-T->GetForwardVector()*1500:T?T->GetComponentLocation():S.At(L.At);}
static float LuxOf(FPlay& S,const FRoomLamp& L,const FVector& H){
 if(L.Now<=0)return 0;const FVector P=Hangs(S,L,H);const double D=FVector::Dist(P,H);if(L.Sun)return L.Now;const auto T=Cast<ULocalLightComponent>(L.Theirs.Get());const float Reach=T?T->AttenuationRadius:L.Reach;if(D>Reach)return 0;
 if(const auto Q=Cast<USpotLightComponent>(T);Q&&((H-P).GetSafeNormal()|Q->GetForwardVector())<FMath::Cos(FMath::DegreesToRadians(Q->OuterConeAngle)))return 0;
 return L.Now/FMath::Max(.12f,float(D*D/10000))*FMath::Square(1-float(FMath::Pow(D/Reach,4)));
}
static bool Hidden_(FPlay& S,const FRoomLamp& L,const FVector& H){double Free;const FVector W=Hangs(S,L,H);return Blocked(S,H,W,2,Free)&&Free<FVector::Dist(H,W)-60;}
// What the lamps of the map put on a place. Walls are asked only for the lamps that count.
static float LuxAt(FPlay& S,FGaffer& G,const FVector& H){float All=0;for(const auto& P:G.Room)if(P->Theirs.IsValid()){const float E=LuxOf(S,*P,H);if(E>=.03f)All+=P->Theirs->CastShadows&&Hidden_(S,*P,H)?E*.12f:E;}return All;} // most lamps of the maps throw no shadows: those shine through every wall
// Scenes whose new light has been looked at in pictures and found right. Only these are lit with lit.SceneLight 1. One line per chapter, filled as they are passed.
static bool Passed(uint8 Scene){static const TSet<uint8> Right={/* Rockledge: SLastCall,SPatient,SDown  Harrow Street: SPlatform,SMotorman,SShotgun,SPhone,SDeparture */};return Right.Contains(Scene);}
static bool Lit_(const FPlay& S){const int32 How=NewLight();return How>1||(How==1&&Passed(S.Sheet.Scene));}
static void Rigged(FPlay& S,FGaffer& G){
 PlanOf(S.Sheet.Scene)(G);
 InOrder(G.Stops);InOrder(G.Faces);InOrder(G.Looks);for(auto& H:G.Houses)InOrder(H.To);for(auto& L:G.Room){InOrder(L->Levels);InOrder(L->Tones);}
 // The lamps the scene was written with rest from now on.
 for(auto& B:S.Bodies){if(B->Key)Shine(B->Key,0,3000);if(B->Rim)Shine(B->Rim,0,3000);if(B->Fill)Shine(B->Fill,0,3000);}if(!G.KeepLamps)for(auto& L:S.Lamps)Shine(L.Key,0,3000);
 int32 Casting=0;const int32 Most=S.Preset>=2?8:S.Preset==1?3:2; // without ray tracing each shadow lamp costs about 1 ms: the first ones of a plan are the ones that matter
 for(auto& P:G.Room){auto& L=*P;if(const auto T=L.Theirs.Get()){L.Power=L.Now=Strength(T);L.ToneNow=Warmth(T);continue;}
  if(L.Kind==ELamp::Pane){auto R=Hang_<URectLightComponent>(S,L.Reach);R->SetSourceWidth(L.Wide);R->SetSourceHeight(L.High);R->SetBarnDoorAngle(88);R->SetBarnDoorLength(2);L.L=R;}
  else if(L.Kind==ELamp::Ball)L.L=Hang_<UPointLightComponent>(S,L.Reach);
  else{auto R=Hang_<USpotLightComponent>(S,L.Reach);R->SetOuterConeAngle(FMath::Min(79.f,L.Cone));R->SetInnerConeAngle(L.Cone*.3f);L.L=R;}
  Size_(L.L,L.Size);L.L->SetVolumetricScatteringIntensity(L.Haze);if(L.Shadow&&Casting<Most){Casting++;L.L->SetCastShadows(true);L.L->SetCastVolumetricShadow(L.Haze>=.5f&&S.Preset>=1);L.L->ContactShadowLengthInWS=true;L.L->ContactShadowLength=5;}
  L.L->RegisterComponent();}
 for(const auto& F:G.Flags){auto M=NewObject<UStaticMeshComponent>(S.C);M->SetMobility(EComponentMobility::Movable);M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"),nullptr,LOAD_NoWarn));M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetHiddenInGame(true);M->bCastHiddenShadow=true;M->bAffectDynamicIndirectLighting=false;M->RegisterComponent();M->SetWorldTransform(FTransform(FRotator(0,FPlay::FixedYaw(F.At)+F.Yaw,0),S.At(F.At),F.Size/100));}
 if((G.Houses.Num()||G.Base)&&S.MapLamps.IsEmpty())for(TObjectIterator<ULightComponent> L;L;++L)if(L->GetWorld()==S.World&&L->GetOwner()!=S.C&&L->IsRegistered()&&!L->IsA<UDirectionalLightComponent>()&&!Cast<ARunner>(L->GetOwner()))S.MapLamps.Add({*L,L->Intensity});
 UE_LOG(LogTemp,Display,TEXT("LIGHT scene %d: %d room lamps, %d with shadows, %d settings for faces, %d for exposure"),S.Sheet.Scene,G.Room.Num(),Casting,G.Faces.Num(),G.Stops.Num());
}
// Where the camera of this shot ends up. One that walks along is where it is.
static FVector CameraOf(FPlay& S){const int32 i=S.CutNow;if(S.Sheet.Cuts.IsValidIndex(i)&&S.Mounts.IsValidIndex(i)){const auto& C=S.Sheet.Cuts[i];if((C.Kind==FScene::MoveTo||C.Kind==FScene::OutOf)&&S.Mounts[i].Set&&!C.To.Goes)return S.Mounts[i].P;}return S.View.P;}
// Which lamp of the room this face takes its key from, and which its edge, and where a gaffer pushes them.
static void Choose(FPlay& S,FGaffer& G,uint8 Id,const FVector& H,const FFaceSet& F,FFaceRig& R){
 const double Face=FacingOf(S,Id),Cam=(CameraOf(S)-H).Rotation().Yaw;const float c=Apart(Cam,Face);int32 Best=-1,Back=-1;float Most=0,MostBack=0;const auto Way=[&](int32 i){return (Hangs(S,*G.Room[i],H)-H).Rotation();};
 const auto Light=[&](int32 i){const auto& L=*G.Room[i];float E=LuxOf(S,L,H);if(L.Theirs.IsValid()&&E>.05f&&Hidden_(S,L,H))E*=.1f;return FMath::Sqrt(E);}; // a lamp behind a wall is no reason
 for(int32 i=0;i<G.Room.Num();i++){const auto& L=*G.Room[i];if(!L.Motive)continue;const float y=Apart(Way(i).Yaw,Face),a=FMath::Abs(Apart(Way(i).Yaw,Cam));
  // From the camera it should come from the side, from the nose not further round than three quarters, and best from across the nose.
  float K=Light(i)*FMath::Exp(-FMath::Square((a-75)/45))*FMath::Exp(-FMath::Square(FMath::Max(0.f,FMath::Abs(y)-50)/38))*(c*y<=0?1.5f:1);if(!F.From.IsNone()&&L.Name==F.From)K=1e6f;if(K>Most){Most=K;Best=i;}}
 if(Most<.05f)Best=-1;float y=Best>=0?Apart(Way(Best).Yaw,Face):(c>=0?-48.f:48.f);const float Up=Best>=0?float(Way(Best).Pitch):35;
 if(F.Side!=0)y=F.Side;else y=(FMath::Abs(y)<12?(c>=0?-1.f:1.f):FMath::Sign(y))*FMath::Clamp(FMath::Abs(y),24.f,Deep(Id)?72.f:66.f);
 // A lamp beside the lens makes a face flat. Then the gaffer walks it round, rather to the side of the nose the camera is not on, until it comes from the side.
 if(F.Side==0&&FMath::Abs(Apart(y,c))<44&&FMath::Abs(c)<125){float Cost=1e6f,To=y;for(float q=-68;q<=68;q+=4){const float A=FMath::Abs(Apart(q,c)),N=FMath::Abs(q-y)+FMath::Max(0.f,46-A)*4+(q*c>0?15:0)+FMath::Max(0.f,16-FMath::Abs(q));if(N<Cost){Cost=N;To=q;}}y=To;}
 R.ToKey=float(Face+y);R.ToUp=F.Up!=0?F.Up:FMath::Clamp(Up,18.f,46.f);R.ToTone=Best>=0?G.Room[Best]->ToneNow:3600;R.KeyFrom=Best;float KeySide=FMath::Sign(Apart(R.ToKey,Cam));if(KeySide==0)KeySide=1;
 for(int32 i=0;i<G.Room.Num();i++){const auto& L=*G.Room[i];if(!L.Motive||i==Best)continue;const float a=Apart(Way(i).Yaw,Cam);float K=Light(i)*Soft((FMath::Abs(a)-75)/50)*(a*KeySide<0?1.5f:1);if(!F.Behind.IsNone()&&L.Name==F.Behind)K=1e6f;if(K>MostBack){MostBack=K;Back=i;}}
 const float e=Back>=0?Apart(Way(Back).Yaw,Cam):-KeySide*145;R.ToEdge=float(Cam+(FMath::Abs(e)<8?-KeySide:FMath::Sign(e))*FMath::Clamp(FMath::Abs(e),128.f,162.f));R.ToEdgeTone=Back>=0?G.Room[Back]->ToneNow:FMath::Min(9000.f,R.ToTone+2500);R.EdgeFrom=Back;if(G.Base)R.ToRoom=LuxAt(S,G,H);
}
// In the baseline no lamp of the map or of the scene may burn out a face: one that puts more than 7 lux on a head is turned down, slowly
// or at a cut. A flash stays a flash: what has just come on is left alone. Torches are not touched.
// A lamp hung for one person can hang right in front of somebody else: the weak fill of the man at the back is 95 cm before his face, and there stands
// the one with his back to us. At 25 cm even that is 15 lux: burnt necks, ears and foreheads. It goes nearer to its own man then, and as much weaker.
static void ClearOf(FPlay& S,FGaffer& G,float D,bool New){
 TArray<TPair<uint8,FVector>,TInlineAllocator<24>> Heads;for(const auto& B:S.Bodies)if(B->Shown&&B->Rig&&!Gone_(*B->A))Heads.Add({B->A->Id,HeadOf(S,B->A->Id)-FVector(0,0,6)});if(Heads.Num()<2)return;
 for(const auto& B:S.Bodies){if(!B->Rig||!B->Key||!B->Shown)continue;const uint8 Id=B->A->Id;const FVector H=HeadOf(S,Id)-FVector(0,0,8);int32 i=0;
  for(ULocalLightComponent* L:{(ULocalLightComponent*)B->Fill,(ULocalLightComponent*)B->Key,(ULocalLightComponent*)B->Rim}){const bool Fill=i==0;float& K=G.Pulled.FindOrAdd(Id*4+i++,1.f);if(!L||!L->IsVisible()){K=1;continue;}
   if(!Fill){ // a spot is aimed past the others: its cone is made so narrow that it ends before the next head. 13 degrees are still head and shoulders
    auto Q=CastChecked<USpotLightComponent>(L);const float Wide=i==2?46.f:40.f;if(K<2)K=Wide;const FVector P=L->GetComponentLocation(),Way=(H-P).GetSafeNormal();float To=Wide;
    for(const auto& O:Heads)if(O.Key!=Id){const double Far=FVector::Dist(P,O.Value);const float Off=float(FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp((O.Value-P).GetSafeNormal()|Way,-1.,1.))));if(Off<Wide&&L->Intensity/FMath::Max(.02f,float(Far*Far/10000))>1.2f)To=FMath::Min(To,FMath::Max(13.f,Off-4));}
    K=New?To:K+(To-K)*(1-FMath::Exp(-4*D));if(FMath::Abs(Q->OuterConeAngle-K)>.4f){Q->SetInnerConeAngle(K*.35f);Q->SetOuterConeAngle(K);}continue;}
   const FVector P=L->GetComponentLocation(),Way=(H-P).GetSafeNormal();const float Cd=L->Intensity,Most=Fill?1.6f:3.f;const auto Q=Cast<USpotLightComponent>(L);const float Edge=Q?FMath::Cos(FMath::DegreesToRadians(Q->OuterConeAngle)):-2;float To=1;
   for(;To>(Fill?.35f:.5f);To-=.1f){const FVector W=H+(P-H)*To;float Worst=0;for(const auto& O:Heads)if(O.Key!=Id){const double Far=FVector::Dist(W,O.Value);if(float((O.Value-W).GetSafeNormal()|Way)>Edge)Worst=FMath::Max(Worst,Cd*To*To/FMath::Max(.02f,float(Far*Far/10000)));}if(Worst<Most)break;}
   K=New?To:K+(To-K)*(1-FMath::Exp(-4*D));if(K<.99f){L->SetWorldLocation(H+(P-H)*K);L->SetIntensity(Cd*K*K);}}}
}
static void Tame_(FPlay& S,FGaffer& G,float D,bool New){
 if(!G.On)ClearOf(S,G,D,New);
 // What counts is what all lamps of the room together put on a head: a lamp in the scene and the map's own lamp often hang in the same shade.
 if(S.MapLamps.IsEmpty())for(TObjectIterator<ULightComponent> L;L;++L)if(L->GetWorld()==S.World&&L->GetOwner()!=S.C&&L->IsRegistered()&&!L->IsA<UDirectionalLightComponent>()&&!Cast<ARunner>(L->GetOwner()))S.MapLamps.Add({*L,L->Intensity});
 struct FOne {ULightComponent* L;float Raw;bool Map;float To;double Within=500;};TArray<FOne,TInlineAllocator<64>> All;G.Near-=D;const bool Ask=New||G.Near<=0;if(Ask)G.Near=.25f;
 const auto Take=[&](ULightComponent* L,float Raw,bool Map){if(Cast<ULocalLightComponent>(L)&&L->IsVisible())All.Add({L,Raw,Map,1});};
 for(auto& L:S.Lamps)if(L.Key)Take(L.Key,L.Key->Intensity,false);for(auto& M:S.MapLamps)if(auto L=M.L.Get())Take(L,M.Was*Dimmed(S,L->GetComponentLocation()),true);
 for(auto& L:S.Torches)if(L.Key&&L.Key->IsVisible())All.Add({L.Key,L.Key->Intensity,false,1,110}); // a torch counts only for a face right in front of it
 if(Ask)for(const auto& B:S.Bodies){if(!B->Shown||!B->Rig)continue;const FVector H=HeadOf(S,B->A->Id)-FVector(0,0,6);const float Most=Deep(B->A->Id)?11:8;float Sum=0;TArray<TPair<int32,float>,TInlineAllocator<16>> Mine;
  for(int32 i=0;i<All.Num();i++){const auto P=Cast<ULocalLightComponent>(All[i].L);const FVector W=P->GetComponentLocation();const double Far=FVector::Dist(H,W);if(Far>P->AttenuationRadius||Far>All[i].Within)continue;const float Cd=Strength(P,All[i].Raw),E=Cd/FMath::Max(.12f,float(Far*Far/10000));if(E<.4f)continue;
   if(const auto Q=Cast<USpotLightComponent>(P);Q&&((H-W).GetSafeNormal()|Q->GetForwardVector())<FMath::Cos(FMath::DegreesToRadians(Q->OuterConeAngle)))continue;double Free;if(P->CastShadows&&Blocked(S,H,W,2,Free)&&Free<Far-60)continue;Sum+=E;Mine.Add({i,E});}
  if(Sum>Most)for(const auto& M:Mine)if(M.Value>Sum*.12f)All[M.Key].To=FMath::Min(All[M.Key].To,Most/Sum);}
 for(const auto& O:All){auto K=G.Tamed.Find(O.L);if(Ask){if(O.To<1&&!K)K=&G.Tamed.Add(O.L);if(K){K->To=O.To;if(New)K->Now=K->To;}}if(!K)continue;
  if(O.Map&&O.L->Intensity<O.Raw*K->Now*.6f){K->Raw=O.Raw;continue;} // somebody else has just turned it down: a flicker, a blown fuse
  K->Raw=O.Raw;K->Now+=(K->To-K->Now)*(1-FMath::Exp(-(K->To<K->Now?3.f:.8f)*D));if(K->Now<.985f||K->To<1)O.L->SetIntensity(O.Raw*FMath::Lerp(1.f,K->Now,G.On?G.In:S.View.Film));}
}
// Everybody has the same lighting channel, so a lamp meant for one man lights his neighbour as well: among six people in a pub the sum was ten
// times what each should get. Therefore every face lamp is a narrow cone, and it hangs on this side of whoever stands in its way.
static void Beam_(FPlay& S,uint8 Me,const FVector& H,const FVector& U,double Want,float Half,float Go,FBeam& B){
 double Far=Want;float Share=1;for(const auto& O:S.Bodies){if(!O->Shown||!O->Rig||O->A->Id==Me)continue;const FVector V=HeadOf(S,O->A->Id)-FVector(0,0,6)-H;const double t=V|U;if(t<12||t>Want+25)continue;if((V-U*t).Size()>24+Half*FMath::Max(0.,Want-t)/Want)continue;if(t-28>=55)Far=FMath::Min(Far,t-28);else Share=.3f;}
 double Free;if(Blocked(S,H,H+U*Far,8,Free))Far=FMath::Clamp(Free,55.,Far);if(!B.Known){B.Known=true;B.Far=float(Far);B.Share=Share;}B.Far+=(float(Far)-B.Far)*Go;B.Share+=(Share-B.Share)*Go;
}
// Hangs it there, aims it, and gives it what it takes for so many lux on the face.
static void Hang(USpotLightComponent* L,const FVector& H,const FVector& U,const FBeam& B,float Half,float Lux,float Tone){
 const double Far=B.Far,Reach=Far+Half+70;const FVector P=H+U*Far,Aim=H-FVector(0,0,FMath::Clamp((Half-34)*.6,0.,45.));L->SetWorldLocationAndRotation(P,(Aim-P).Rotation());const float Cone=FMath::Clamp(float(FMath::RadiansToDegrees(FMath::Atan(Half/Far))),9.f,62.f);
 if(FMath::Abs(L->OuterConeAngle-Cone)>.4f){L->SetOuterConeAngle(Cone);L->SetInnerConeAngle(Cone*.6f);}if(FMath::Abs(L->AttenuationRadius-Reach)>3)L->SetAttenuationRadius(float(Reach));Shine(L,Lux*B.Share*float(Far*Far/10000)/FMath::Max(.2f,FMath::Square(1-float(FMath::Pow(Far/Reach,4)))),Tone);
}
static float KeyFor(float Room){return FMath::Clamp(Room*1.8f,1.5f,14.f);} // with what is there already: nearly three times the light of the wall beside him
static void Gaff(FPlay& S,float D){
 if(!S.Visual)return;if(!S.Gaffer)S.Gaffer=MakeShared<FGaffer>(S);auto& G=*S.Gaffer;
 // The switch works in the middle of a scene too, for two pictures of one moment: the scene's own lamps are put aside and given back.
 if(const bool On=Lit_(S);On!=G.On){
  if(On){if(G.Room.IsEmpty())Rigged(S,G);G.Lits=MoveTemp(S.Sheet.Lits);S.Sheet.Lits.Reset();if(!G.KeepLamps){G.Lamps=MoveTemp(S.Sheet.Lamps);S.Sheet.Lamps.Reset();}for(auto& B:S.Bodies){if(B->Key)Shine(B->Key,0,3000);if(B->Rim)Shine(B->Rim,0,3000);if(B->Fill)Shine(B->Fill,0,3000);}}
  else{S.Sheet.Lits=MoveTemp(G.Lits);if(!G.KeepLamps)S.Sheet.Lamps=MoveTemp(G.Lamps);for(auto& L:G.Room)if(L->L)Shine(L->L,0,3000);for(auto& R:G.Rigs){R.Value.Each([](ULocalLightComponent* X){Shine(X,0,3000);});R.Value.Cut=-2;}if(G.Houses.Num()||G.Base)for(auto& M:S.MapLamps)if(auto L=M.L.Get())L->SetIntensity(M.Was*Dimmed(S,L->GetComponentLocation()));}
  G.On=On;if(S.T>.5f)G.Flipped=FPlatformTime::Seconds();}
 const auto& Cuts=S.Sheet.Cuts;
 if(!G.On){if(FaceGuard_.GetValueOnGameThread())Tame_(S,G,D,S.Jumped||(Cuts.IsValidIndex(S.CutNow)&&Cuts[S.CutNow].Kind==FScene::CutTo&&S.Was<Cuts[S.CutNow].T));return;} // the old light: only the brake on the scene's lamps
 // In and out of the game's own light together with the camera.
 const int32 Cut=S.CutNow;const bool Any=Cuts.IsValidIndex(Cut),Fresh=Any&&Cuts[Cut].Kind==FScene::CutTo;G.In=Any&&Cuts[0].Kind==FScene::InEyes?Soft(S.T/1.2f):1;if(Any&&Cuts[Cut].Kind==FScene::BackIn)G.In*=1-Soft((S.T-Cuts[Cut].T)/FMath::Max(.1f,Cuts[Cut].Len));
 if(G.Base)Tame_(S,G,D,!G.Measured||S.View.Film<.05f||S.Jumped||(Fresh&&S.Was<Cuts[Cut].T));
 for(auto& P:G.Room){auto& L=*P;if(!L.L){const auto T=L.Theirs.Get();L.Now=T?Strength(T):0;L.Power=FMath::Max(L.Power,L.Now);continue;}const FVector A=S.At(L.At),B=S.At(L.Aim);L.Now=L.Power*Val(L.Levels,S.T,1.f,&FLevel::V)*(L.Wired?Dimmed(S,S.At(L.Wire)):1);L.ToneNow=Val(L.Tones,S.T,L.Tone,&FLevel::V);L.L->SetWorldLocationAndRotation(A,(B-A).Rotation());Shine(L.L,L.Now*G.In,L.ToneNow);}
 for(const auto& H:G.Houses){const FVector C=S.At(H.At);const float To=FMath::Lerp(1.f,Val(H.To,S.T,1.f,&FLevel::V),G.In);for(auto& M:S.MapLamps)if(auto L=M.L.Get()){const FVector P=L->GetComponentLocation();if(FVector::Dist(P,C)<H.Radius)L->SetIntensity(M.Was*Dimmed(S,P)*To);}}
 // ---- the faces
 static const bool Log=FParse::Param(FCommandLine::Get(),TEXT("LightLog"));const float Since=Any?S.T-Cuts[Cut].T:0;G.Told-=D;const bool Tell=Log&&(G.Told<=0||(Fresh&&Since>.28f&&S.Was-Cuts[Cut].T<=.28f));if(Tell)G.Told=1;
 const int32 Shot=Any&&Cuts[Cut].Kind==FScene::InEyes&&Cuts.IsValidIndex(Cut+1)?Cut+1:Cut;const uint8 Star=Any&&Cuts[Shot].To.Kind!=FShot::Free?Cuts[Shot].To.Who:0;
 // The baseline sets its exposure by what falls on the one we look at; in a picture without a face by the place we look at. Once per cut,
 // and while somebody walks or the lights change so slowly that no eye can follow it.
 if(G.Base){const bool First=!G.Measured||S.View.Film<.05f,New=First||S.Jumped||(Fresh&&S.Was<Cuts[Cut].T);G.Asked-=D;if(New||G.Asked<=0){G.Asked=.5f;const bool Him=Star&&S.Body(Star);const FVector P=Him?HeadOf(S,Star):S.Track-S.View.Q.GetForwardVector()*40;const float Lux=LuxAt(S,G,P),Want=FMath::Clamp(FMath::Log2((Him?Lux+KeyFor(Lux):FMath::Max(.8f,Lux*1.5f))/3.5f),-1.3f,3.3f);G.Measured=true;
  // At a cut it goes most of the way, not all of it: otherwise the same wall is light in one picture and dark in the next.
  if(First)G.Ev=G.ToEv=Want;else if(New)G.Ev=G.ToEv=FMath::Lerp(G.Ev,Want,FMath::Abs(Want-G.Ev)>1.4f?.85f:.6f);else if(FMath::Abs(Want-G.ToEv)>.7f)G.ToEv=Want;}G.Ev+=(G.ToEv-G.Ev)*(1-FMath::Exp(-.9f*D));}
 for(auto& B:S.Bodies){
  const uint8 Id=B->A->Id;if(!B->Rig)continue;const FFaceSet* Was=nullptr;const FFaceSet* F=G.FaceOf(Id,&Was);auto Known=G.Rigs.Find(Id);const FVector H=HeadOf(S,Id)-FVector(0,0,6),ToCam=S.View.P-H;const double Gap=ToCam.Size();
  const bool Seen=F&&B->Shown&&Gap<1100&&(Gap<90||((-ToCam).GetSafeNormal()|S.View.Q.GetForwardVector())>FMath::Cos(FMath::DegreesToRadians(FMath::Min(85.f,S.View.Fov*.75f))));
  if(!Seen){if(Known){Known->Each([](ULocalLightComponent* X){Shine(X,0,3000);});Known->Cut=-2;}continue;}
  const bool Dark=Deep(Id);if(!Known){if(G.Rigs.Num()>=8)continue;FFaceRig N;
   // Deep skin shows what it reflects: a larger pane gives a broad quiet sheen along cheekbone and brow, a small hard lamp only a spot.
   N.Key=Hang_<USpotLightComponent>(S,300);Size_(N.Key,Dark?44:25);
   N.Edge=Hang_<USpotLightComponent>(S,300);Size_(N.Edge,Dark?24:15);N.Fill=Hang_<USpotLightComponent>(S,300);Size_(N.Fill,30);N.Fill->SetSpecularScale(.35f);N.Spark=Hang_<USpotLightComponent>(S,200);Size_(N.Spark,5);N.Spark->SetDiffuseScale(0);
   N.Each([](ULocalLightComponent* X){OnlyPeople(X);});N.Key->ContactShadowLengthInWS=true;N.Key->ContactShadowLength=5;N.Key->SetCastShadows(S.Preset>=2);N.Edge->SetCastShadows(S.Preset>=2);N.Each([](ULocalLightComponent* X){X->RegisterComponent();});Known=&G.Rigs.Add(Id,N);}
  auto& R=*Known;
  // Chosen anew at a cut, and when somebody has turned away from his lamp; then it wanders round slowly instead of jumping.
  const bool Hard=S.Jumped||R.Cut==-2||(R.Cut!=Cut&&Fresh);if(Hard||R.Cut!=Cut||FMath::Abs(Apart(R.ToKey,FacingOf(S,Id)))>88||(F->T>S.Was&&F->T<=S.T)){Choose(S,G,Id,H,*F,R);if(S.Preset==1){const bool Cast=!Star||Star==Id;if(bool(R.Key->CastShadows)!=Cast)R.Key->SetCastShadows(Cast);}}R.Cut=Cut; // on High one face at a time has a key with shadows
  const float Go=Hard?1:1-FMath::Exp(-1.5f*D),Tint=Hard?1:1-FMath::Exp(-4*D);R.KeyYaw+=Apart(R.ToKey,R.KeyYaw)*Go;R.EdgeYaw+=Apart(R.ToEdge,R.EdgeYaw)*Go;R.KeyUp+=(R.ToUp-R.KeyUp)*Go;
  if(R.KeyFrom>=0)R.ToTone=G.Room[R.KeyFrom]->ToneNow;if(R.EdgeFrom>=0)R.ToEdgeTone=G.Room[R.EdgeFrom]->ToneNow;R.Tone+=(R.ToTone-R.Tone)*Tint;R.EdgeTone+=(R.ToEdgeTone-R.EdgeTone)*Tint;
  const auto Source=[&](int32 i){if(!G.Room.IsValidIndex(i))return 1.f;const auto& L=*G.Room[i];return FMath::Clamp(L.Now/FMath::Max(.01f,L.Power*Val(L.Levels,S.T,1.f,&FLevel::V)),0.f,1.f);}; // only the mains: levels are already in the numbers for the face
  const float K=!Was||Hard?1:Soft((S.T-F->T)/FMath::Max(.05f,F->Len));const auto Of_=[&](float FFaceSet::*M){return Was?FMath::Lerp(Was->*M,F->*M,K):F->*M;};const float Near=G.In*FMath::Lerp(.5f,1.f,S.View.Film)*FMath::Clamp(float(1.6-Gap/700),0.f,1.f);
  // Without a plan the key is as strong as the place asks for; infected stay half in the dark.
  R.Room+=(R.ToRoom-R.Room)*Go;const float Own=G.Base?FMath::Max(KeyFor(R.Room),2.4f*FMath::Pow(2.f,G.Ev))*(Gone_(*B->A)?.5f:1):1;
  const float Key=Own*Of_(&FFaceSet::Key)*(Dark?1.3f:1)*FMath::Lerp(G.Base?.5f:.2f,1.f,G.Base?FMath::Min(1.f,2.5f*Source(R.KeyFrom)):Source(R.KeyFrom)),Edge=Own*Of_(&FFaceSet::Key)*Of_(&FFaceSet::Edge)*(Dark?1.5f:1)*FMath::Lerp(.3f,1.f,Source(R.EdgeFrom)),Fill=Own*Of_(&FFaceSet::Key)*Of_(&FFaceSet::Fill)*(Dark?1.35f:1);
  const FVector C=ToCam.GetSafeNormal(),Side=FVector(-C.Y,C.X,0).GetSafeNormal()*(Apart(R.KeyYaw,C.Rotation().Yaw)>=0?-1:1); // the fill stands beside the lens, away from the key
  const double Frame=2*Gap*HalfTall(S.View.Fov); // how many centimetres of him fill the picture: as much of him has to be lit, and only close by is there an eye to see
  const float Half=FMath::Clamp(float(Frame*.5),36.f,105.f);const FVector ToKey=FRotator(R.KeyUp,R.KeyYaw,0).Vector(),ToEdge=FRotator(40,R.EdgeYaw,0).Vector(),ToFill=(C*.9+Side*.45+FVector(0,0,.1)).GetSafeNormal();
  if(Hard)R.KeyBy.Known=R.EdgeBy.Known=R.FillBy.Known=false;const float Glide=Hard?1:1-FMath::Exp(-4*D);Beam_(S,Id,H,ToKey,Dark?135:150,Half,Glide,R.KeyBy);Beam_(S,Id,H,ToEdge,150,Half,Glide,R.EdgeBy);Beam_(S,Id,H,ToFill,FMath::Clamp(Gap*.9,60.,170.),Half,Glide,R.FillBy);
  // Who only stands in the background lives on the light of the room.
  const float Rank=!Star||Star==Id||Id==Fields||Id==Tompkins?1:Gap<260?.7f:.35f;
  const float White=Val(S.Sheet.Whites,S.T,5200,&FScene::FKey::V);Hang(R.Key,H,ToKey,R.KeyBy,Half,Key*Near*Rank,FMath::Lerp(R.Tone,White,R.Tone<White?.35f:0.f)); // seen in s08: a lamp much warmer than the white of the camera makes skin orange // the fill is close to what the camera takes for white: a cold one turns dark cloth blue and the skin between the two lamps pink
  Hang(R.Edge,H,ToEdge,R.EdgeBy,Half,Edge*Near*Rank,FMath::Min(R.EdgeTone,White+2200));Hang(R.Fill,H,ToFill,R.FillBy,Half,Fill*Near*Rank,FMath::Lerp(R.Tone,White,.75f));
  const FVector Eye=H+C*FMath::Min(90.,Gap*.85)-Side*16+FVector(0,0,20);R.Spark->SetWorldLocationAndRotation(Eye,(H-Eye).Rotation());if(R.Spark->OuterConeAngle!=16){R.Spark->SetOuterConeAngle(16);R.Spark->SetInnerConeAngle(9);R.Spark->SetAttenuationRadius(140);}
  Shine(R.Spark,.55f*(G.Base?FMath::Pow(2.f,G.Ev):1)*Of_(&FFaceSet::Spark)*(Dark?1.35f:1)*Near*FMath::Clamp(float(1.5-Frame/190),0.f,1.f),FMath::Lerp(R.Tone,5600.f,.5f));
  if(Tell)UE_LOG(LogTemp,Display,TEXT("LIGHT %6.2f %s key %.1f lux from %s, %.0f off the nose, %.0f off the camera, %.0f up; fill 1:%.1f; edge %.1f from %s, %.0f off the camera; exposure %.2f, room %.1f lux"),S.T,Id<WhoCount?NameOf(Id):TEXT("extra"),Key*Near,R.KeyFrom>=0?*G.Room[R.KeyFrom]->Name.ToString():TEXT("nowhere"),Apart(R.KeyYaw,FacingOf(S,Id)),Apart(R.KeyYaw,C.Rotation().Yaw),R.KeyUp,Key/FMath::Max(.01f,Fill),Edge*Near,R.EdgeFrom>=0?*G.Room[R.EdgeFrom]->Name.ToString():TEXT("nowhere"),Apart(R.EdgeYaw,C.Rotation().Yaw),Val(G.Stops,S.T,0.f,&FLevel::V)-G.Ev,R.Room);
 }
}
// ---------------------------------------------------------------- the picture: exposure that stands still, and the grade
// -LightLog, in the old light too: once a second and at every cut EVERYTHING that shines on each face (also what somebody carries), the
// strongest lamps by name, what the exposure makes of it, and how much of the picture would be white. Skin: .42 is the middle, over 1.5 it burns.
// What the two limits of the exposure mean depends on a switch of the engine that this game leaves off: then they are plain brightness (white
// point, 1 = no change) and not stops. Zero or less would open the lens without end and make the picture white, so it can never get there.
static bool InStops(){static const auto V=IConsoleManager::Get().FindConsoleVariable(TEXT("r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange"));return V&&V->GetInt()==1;}
static float AsLimit(float Ev){Ev=FMath::Clamp(Ev,-3.f,8.f);return InStops()?Ev:FMath::Pow(2.f,Ev);}
static float AsStops(float Limit){return InStops()?Limit:FMath::Log2(FMath::Max(.0001f/.18f,Limit));}
static float Shed(FPlay& S,ULightComponent* L,const FVector& H,const FVector* Normal){
 if(!L->IsVisible()||L->bHiddenInGame||L->Intensity<=0)return 0;const auto P=Cast<ULocalLightComponent>(L);FVector W=P?P->GetComponentLocation():H-L->GetForwardVector()*3000;const FVector To=(W-H).GetSafeNormal();float E=Strength(L)*L->DiffuseScale;
 if(P){const double Far=FVector::Dist(W,H);if(Far>P->AttenuationRadius)return 0;E*=FMath::Square(1-float(FMath::Pow(Far/P->AttenuationRadius,4)))/FMath::Max(.02f,float(Far*Far/10000));const float c=float(-To|L->GetForwardVector());
  if(const auto Q=Cast<USpotLightComponent>(L)){const float Out=FMath::Cos(FMath::DegreesToRadians(Q->OuterConeAngle)),In=FMath::Cos(FMath::DegreesToRadians(FMath::Min(Q->InnerConeAngle,Q->OuterConeAngle-1)));E*=FMath::Square(FMath::Clamp((c-Out)/FMath::Max(.001f,In-Out),0.f,1.f));}else if(L->IsA<URectLightComponent>())E*=FMath::Max(0.f,c);}
 if(Normal)E*=FMath::Max(0.f,float(*Normal|To));if(E<.02f||!L->CastShadows)return E;double Free;return Blocked(S,H+To*8,W,1,Free)&&Free<FVector::Dist(H,W)-25?0:E;
}
// A muzzle flash, a grenade, a lamp of the scene that has only just come on (lightning, sparks, a siren): nobody sets a lens by those. Counted in,
// every shot closed the exposure, and with a shot a second it never opened again: the end of s25 was black for twelve seconds.
static bool Flashes(const FPlay& S,const ULightComponent* L){
 if(const auto O=L->GetOwner();O&&O->IsA<AGunFX>())return true;
 for(const auto& M:S.Lamps)if(M.Key==L){float T=-9;for(const auto& Q:S.Sheet.Lamps)if(Q.T<=S.T&&Q.Power>0&&Q.At.Kind==M.Value.At.Kind&&Q.At.Id==M.Value.At.Id&&Q.At.P.Equals(M.Value.At.P,4))T=FMath::Max(T,Q.T);return S.T>1&&S.T-T<.35f;}
 return false;
}
// How bright the brightest side of a face is that the camera can see: nose and both cheeks, every lamp, in lux.
static float OnFace(FPlay& S,uint8 Id,const TArray<ULightComponent*>& All,TFunctionRef<void(ULightComponent*,float)> Each){
 const FVector H=HeadOf(S,Id)-FVector(0,0,6),Eye=(S.View.P-H).GetSafeNormal();float Part[3]={0,0,0},Most=0;FVector Cheek[3];for(int32 q=0;q<3;q++)Cheek[q]=FRotator(0,FacingOf(S,Id)+(q-1)*55,0).Vector();
 for(auto K:All)if(K->LightingChannels.bChannel0||K->LightingChannels.bChannel2){const float E=Shed(S,K,H,nullptr);if(E<.05f)continue;const FVector Comes=K->IsA<UDirectionalLightComponent>()?-K->GetForwardVector():(K->GetComponentLocation()-H).GetSafeNormal();for(int32 q=0;q<3;q++)Part[q]+=E*FMath::Max(0.f,float(Comes|Cheek[q]));Each(K,E);}
 for(int32 q=0;q<3;q++)if((Cheek[q]|Eye)>.1f)Most=FMath::Max(Most,Part[q]);
 // Turned away: then it is his hair and his neck that burn, and white hair is twice as bright as skin.
 if((Cheek[1]|Eye)<.5f){float Back=0;for(auto K:All)if(K->LightingChannels.bChannel0||K->LightingChannels.bChannel2){const float E=Shed(S,K,H,nullptr);if(E<.05f)continue;const FVector Comes=K->IsA<UDirectionalLightComponent>()?-K->GetForwardVector():(K->GetComponentLocation()-H).GetSafeNormal();Back+=E*FMath::Max(0.f,float(Comes|Eye));}Most=FMath::Max(Most,Back*(Id==Segal?1.8f:.8f));}
 return Most;
}
static void EveryLamp(FPlay& S,TArray<ULightComponent*>& All){for(TObjectIterator<ULightComponent> L;L;++L)if(L->GetWorld()==S.World&&L->IsRegistered()&&L->IsVisible()&&!Flashes(S,*L))All.Add(*L);}
// What the eye of the camera makes of this picture, in stops against the middle: 35 looks into it. Lit: how bright each of them is.
static float Meter_(FPlay& S,const TArray<ULightComponent*>& All,float* Lit){
 const FVector C=S.View.P;float Sum=0;int32 Rays=0;const double T=HalfTall(S.View.Fov);
 for(int32 y=-2;y<=2;y++)for(int32 x=-3;x<=3;x++){const FVector Dir=(S.View.Q.GetForwardVector()+S.View.Q.GetRightVector()*(x/3.3*T*2.35)+S.View.Q.GetUpVector()*(y/2.5*T)).GetSafeNormal();FHitResult Hit;float E=0;
  if(S.World->LineTraceSingleByChannel(Hit,C,C+Dir*4000,ECC_Visibility)){const FVector Spot=Hit.ImpactPoint+Hit.ImpactNormal*3,N=Hit.ImpactNormal;for(auto K:All)if(K->LightingChannels.bChannel0)E+=Shed(S,K,Spot,&N);}
  const float V=E*.45f*1.4f/UE_PI;if(Lit)Lit[Rays]=V;Rays++;Sum+=FMath::Log2(FMath::Max(.004f,V));} // walls: half light, and what they throw at each other
 return Sum/Rays-FMath::Log2(.18f);
}
class FEyeReader:public FSceneViewExtensionBase{public:FEyeReader(const FAutoRegister& R):FSceneViewExtensionBase(R){}float Last=0;
 virtual void BeginRenderViewFamily(FSceneViewFamily& F) override{if(F.Views.Num()&&F.Views[0]&&F.Views[0]->bIsGameView&&!F.Views[0]->bIsSceneCapture&&F.Views[0]->State)Last=F.Views[0]->State->GetLastEyeAdaptationExposure();}};
static float RealStops(float Bias){static TSharedPtr<FEyeReader,ESPMode::ThreadSafe> Eye;if(!FApp::CanEverRender())return 99;if(!Eye)Eye=FSceneViewExtensions::NewExtension<FEyeReader>();return Eye->Last>0?Bias-FMath::Log2(Eye->Last):99;}
// The sums above see only lamps and take every wall for half light. The eye of the card sees black windows and dark boards, and opens by up to
// one and a half stops more: in s01 the back of Tompkins' head was four times as bright as the log said. So where there is a card its own exposure
// counts. Only for the first moment after a cut it still belongs to the picture before; then the sum counts, a stop and a half on the dark side: in s25
// it had learned from the sky and set both faces two stops too bright at every cut, and a face that comes up is no fault, one that flashes is.
static float EyeOff=-.8f;static uint8 EyeScene=255;
static float EyeGain(const FPlay& S,const FPostProcessSettings& PP,float Metered,float Since){
 if(EyeScene!=S.Sheet.Scene){EyeScene=S.Sheet.Scene;EyeOff=-.8f;}
 const float Low=AsStops(PP.AutoExposureMinBrightness),Top=FMath::Max(Low,AsStops(PP.AutoExposureMaxBrightness)),Real=RealStops(PP.AutoExposureBias);
 if(Since>.6f&&Real<90&&Real>-14&&FMath::Abs(Real-Metered)<5){if(Real>Low+.2f&&Real<Top-.2f)EyeOff=FMath::Lerp(EyeOff,FMath::Clamp(Real-Metered,-2.2f,1.2f),.35f);return FMath::Pow(2.f,PP.AutoExposureBias-Real);}
 const float Sum=FMath::Clamp(Metered+FMath::Min(EyeOff,-.8f),Low,Top);if(Since>.15f&&Real<90&&Real>-14&&FMath::Abs(Real-Metered)<5)return FMath::Pow(2.f,PP.AutoExposureBias-(Since<.3f?FMath::Min(Real,Sum):Real));
 return FMath::Pow(2.f,PP.AutoExposureBias-(Since<=.15f&&Real<90?FMath::Max(Low,Sum-1.5f):Sum)); // it cannot open further than Low
}
// The lamps that were hung for this face alone.
static void OwnLamps(FPlay& S,uint8 Id,TArray<ULightComponent*>& Mine){
 if(S.Gaffer&&S.Gaffer->On){if(const auto R=S.Gaffer->Rigs.Find(Id))for(ULightComponent* L:{(ULightComponent*)R->Key,(ULightComponent*)R->Fill})if(L&&L->IsVisible())Mine.Add(L);return;}
 if(const auto B=S.Body(Id))for(ULightComponent* L:{(ULightComponent*)B->Key,(ULightComponent*)B->Fill,(ULightComponent*)B->Rim})if(L&&L->IsVisible())Mine.Add(L);
}
static bool Framed(FPlay& S,uint8 Id,double Within){const FVector To=HeadOf(S,Id)-FVector(0,0,6)-S.View.P;return To.Size()<Within&&(To.GetSafeNormal()|S.View.Q.GetForwardVector())>FMath::Cos(FMath::DegreesToRadians(FMath::Min(80.f,S.View.Fov*.6f)));}
static float SkinOf(uint8 Id){return Deep(Id)?.2f:.45f;}
// The safety for every light, the old one too: a dark wall behind a lit man makes the metering open up until his face is white. Here the face
// has the last word: the exposure opens only as far as the brightest skin in the picture can stand. It never makes anything brighter.
static void Guard(FPlay& S,UCameraComponent* Film,float D){
 struct FState {const FPlay* Of=nullptr;float T=0,Next=0,Now=0,To=0;int32 Shot=-9;};static FState G;auto& PP=Film->PostProcessSettings;if(!FaceGuard_.GetValueOnGameThread()||S.View.Film<.02f)return;
 const bool New=G.Of!=&S||S.T<G.T||S.Jumped||S.CutNow!=G.Shot;if(New&&(G.Of!=&S||S.T<G.T))G.Now=G.To=0;G.Of=&S;G.T=S.T;const bool Hard=New&&S.Sheet.Cuts.IsValidIndex(S.CutNow)&&S.Sheet.Cuts[S.CutNow].Kind==FScene::CutTo;G.Shot=S.CutNow;G.Next-=D;
 if(New||G.Next<=0){G.Next=.2f;TArray<ULightComponent*> All;EveryLamp(S,All);
  float Most=0;const auto& Cuts=S.Sheet.Cuts;const uint8 Star=Cuts.IsValidIndex(S.CutNow)&&Cuts[S.CutNow].To.Kind!=FShot::Free?Cuts[S.CutNow].To.Who:0;
  // The first close picture of the game, Fields and the hotel pool: the pub's own lamp hangs 60 cm before his brow. Here the eye opens nearly half a stop less.
  float Brow=1;if(S.Sheet.Scene==SLastCall)for(const auto& V:S.Sheet.Voices)if(V.Id==TEXT("s01_02")&&LastAt(Cuts,V.T+V.Len*.5f)==S.CutNow)Brow=1.38f;
  // A pale neighbour may be a little brighter when the picture belongs to somebody with deep skin, so that this one does not sink into the dark with him.
  for(auto& B:S.Bodies)if(B->Shown&&B->Rig&&!Gone_(*B->A)&&Framed(S,B->A->Id,600)){const uint8 Id=B->A->Id;float E;if(OwnTone_.GetValueOnGameThread()){TArray<ULightComponent*> Mine,Rest;OwnLamps(S,Id,Mine);for(auto K:All)if(!Mine.Contains(K))Rest.Add(K);E=OnFace(S,Id,Rest,[](ULightComponent*,float){})*(Deep(Id)?2:1)+.3f*OnFace(S,Id,Mine,[](ULightComponent*,float){});}else E=OnFace(S,Id,All,[](ULightComponent*,float){});
    Most=FMath::Max(Most,E*SkinOf(Id)*.75f/UE_PI*(Star&&Deep(Star)&&!Deep(Id)?.72f:1)*(Id==Fields?Brow:1));}
  // Nothing may pump while somebody walks past the lens: small changes are not followed at all, and once it has closed it stays so until the light has really gone.
  if(New||Most>G.To*1.12f||Most<G.To*.6f)G.To=Most;}
 const float Since=S.Sheet.Cuts.IsValidIndex(S.CutNow)?S.T-S.Sheet.Cuts[S.CutNow].T:9;const bool AtCut=S.Sheet.Cuts.IsValidIndex(S.CutNow)&&S.Sheet.Cuts[S.CutNow].Kind==FScene::CutTo&&Since<.12f;
 G.Now=Hard||AtCut||G.Now<=0?G.To:FMath::Max(.02f,G.Now)*FMath::Pow(FMath::Max(.02f,G.To)/FMath::Max(.02f,G.Now),1-FMath::Exp(-(G.To>G.Now?1.5f:.6f)*D));if(G.Now<=0)return; // at a cut at once, inside a shot over seconds
 // Lightning lasts a fifth of a second. The eye of the game closes for it and then needs three seconds to see again: in s25 both faces were black from 9 to 12 s.
 if(!(S.Gaffer&&S.Gaffer->On)){const float W=AtCut||Since<.4f?0:S.View.Film;PP.bOverride_AutoExposureSpeedUp=PP.bOverride_AutoExposureSpeedDown=true;PP.AutoExposureSpeedUp=FMath::Lerp(2.6f,.7f,W);PP.AutoExposureSpeedDown=FMath::Lerp(1.1f,2.2f,W);if(S.Sheet.Scene==SLastLight&&S.CutNow>0&&Since<2.5f){PP.AutoExposureSpeedUp=.6f;PP.AutoExposureSpeedDown=7;}}
 constexpr float Burns=.7f;const float Least=G.Now*FMath::Pow(2.f,PP.AutoExposureBias)/Burns,As=InStops()?FMath::Log2(FMath::Max(.001f,Least)):Least; // the white point below which this skin would pass .8
 if(As>PP.AutoExposureMinBrightness){const float Was=InStops()?PP.AutoExposureMinBrightness:FMath::Max(.02f,PP.AutoExposureMinBrightness);if(As>Was){PP.bOverride_AutoExposureMinBrightness=PP.bOverride_AutoExposureMaxBrightness=true;PP.AutoExposureMinBrightness=FMath::Lerp(Was,As,S.View.Film);PP.AutoExposureMaxBrightness=FMath::Max(PP.AutoExposureMaxBrightness,PP.AutoExposureMinBrightness*(InStops()?1.f:1.01f)+(InStops()?.01f:0.f));}}
}
// ---- Tompkins, Ruth and Danny keep their own skin. Skin that dark gets twice the light in many a scene, and then it is no longer theirs: light brown
// and washed out. Seen in pictures: at .22 in these numbers the lit side of his face is .3 to .4 on the screen, as in his portrait. So the lamps
// hung for him are turned until he is there; the picture and everybody else in it stay as they are.
// Pale skin is only held down: under a night sky at .42, in a room at .55. There too it is the lamp that gives way and not the picture.
static float AimOf(const FPlay& S,uint8 Id){static const TSet<uint8> Night={SSkybreak,SRadio,SOperator,SHotel,SRoof,SSegal,SLastLight};return Deep(Id)?.25f:Night.Contains(S.Sheet.Scene)?.34f:.42f;}
static void Tone_(FPlay& S,UCameraComponent* Film,float D){
 if(!S.Gaffer||!OwnTone_.GetValueOnGameThread()||S.View.Film<.02f)return;auto& G=*S.Gaffer;const int32 Cut=S.CutNow;const auto& Cuts=S.Sheet.Cuts;const float Since=Cuts.IsValidIndex(Cut)?S.T-Cuts[Cut].T:9,Fresh=Cuts.IsValidIndex(Cut)&&Cuts[Cut].Kind==FScene::CutTo?Since:9; // Fresh: only a real cut counts, not the beginning of a move
 bool Anyone=false;for(auto& B:S.Bodies)Anyone|=B->Shown&&B->Rig&&Framed(S,B->A->Id,900);const bool New=Cut!=G.OwnCut||S.Jumped||S.T<G.OwnT,Hard=S.Jumped||(Cuts.IsValidIndex(Cut)&&Cuts[Cut].Kind==FScene::CutTo&&Since<.15f);G.OwnCut=Cut;G.OwnT=S.T;G.OwnNext-=D;if(!Anyone)return;
 if(New||Hard||G.OwnNext<=0){G.OwnNext=Since<.7f?.1f:.5f;TArray<ULightComponent*> All;EveryLamp(S,All);const float Gain=EyeGain(S,Film->PostProcessSettings,Meter_(S,All,nullptr),Fresh);
  uint8 Calls=0;if(S.Sheet.Scene==SSegal)for(const auto& V:S.Sheet.Voices)if(V.Id==TEXT("s24_08")&&LastAt(Cuts,V.T+.05f)==Cut)Calls=Mia; // "Daddy!": she has the line, and sat there as the darkest of the four
  float Lift=1;if(S.Sheet.Scene==SLastLight&&Cut>0)for(const auto& V:S.Sheet.Voices)if(V.Id==TEXT("s25_04")&&S.T<V.T+V.Len-.35f)Lift=1.8f; // after the helicopter's light only the night is left: until the line about the two beers is over the faces get a stop more
  for(auto& B:S.Bodies){const uint8 Id=B->A->Id;if(!B->Shown||!B->Rig||Gone_(*B->A)||!Framed(S,Id,900))continue;TArray<ULightComponent*> Mine,Rest;OwnLamps(S,Id,Mine);if(Mine.IsEmpty())continue;for(auto K:All)if(!Mine.Contains(K))Rest.Add(K);
   // Seen from behind: a neck in the light of his own lamps is a pale pink neck in a white jacket (s01 after the fight, s04 at the map). A third less than a face,
   // and while the exposure is only a guess just after a cut, which is mostly too low, rather a stop too dark than too bright.
   const bool Behind=(FRotator(0,FacingOf(S,Id),0).Vector()|(S.View.P-HeadOf(S,Id)).GetSafeNormal())<.1f;const float Turned=Behind?.7f:1.f;
   const float Of=SkinOf(Id)*.75f/UE_PI*Gain*(Behind&&Deep(Id)&&Fresh<.15f?1.3f:1),His=OnFace(S,Id,Mine,[](ULightComponent*,float){})*Of,Others=OnFace(S,Id,Rest,[](ULightComponent*,float){})*Of;auto& X=G.Skins.FindOrAdd(Id);if(His>.004f){const bool Lost=!Deep(Id)&&!Behind&&(His+Others)<.16f;const float To=FMath::Clamp(((Lost?.18f:AimOf(S,Id)*Turned*(Deep(Id)?Lift:1))-Others)/His,.1f,(Deep(Id)||Lost?2.4f:1.f)*Lift)*(Id==Calls&&Calls?1.45f:1.f);if(Hard||FMath::Abs(To-X.To)>.12f*X.To)X.To=To;}}}
 // s25, back to back: his cheek toward us lies in the shade of his own arm and gun while he aims. So little from the camera's side that his eye can be read.
 float Aims=0;if(S.Sheet.Scene==SLastLight)for(const auto& V:S.Sheet.Voices)if(V.Id==TEXT("s25_07")&&Cuts.IsValidIndex(Cut)&&Cuts[Cut].T>V.T)Aims=.7f*FMath::Clamp(1-(S.T-V.T-7.5f),0.f,1.f);
 bool Rain=false;if(S.Sheet.Scene==SSegal)for(const auto& V:S.Sheet.Voices)if(V.Id==TEXT("s24_07")&&LastAt(Cuts,V.T+.05f)==Cut)Rain=true; // "Keep the light on for me.": he stands in the rain before a lamp; less of it on him, and nearly the white of the camera
 for(auto& P:G.Skins){const bool Wet=Rain&&P.Key==Fields;auto& X=P.Value;X.K=Hard||(Fresh<1&&X.To<X.K)?X.To:X.K+(X.To-X.K)*(1-FMath::Exp(-(Fresh<1?7.5f:Since<2?3.5f:1.3f)*D));TArray<ULightComponent*> Mine;OwnLamps(S,P.Key,Mine);const float Warmest=Val(S.Sheet.Whites,S.T,5200,&FScene::FKey::V)-(Wet?400:1200);for(auto L:Mine){L->SetIntensity(L->Intensity*FMath::Lerp(1.f,X.K*(Wet?.85f:1.f),S.View.Film));if(L->bUseTemperature&&L->Temperature<Warmest)L->SetTemperature(FMath::Lerp(L->Temperature,Warmest,Wet?.9f:.6f));}
  if(Aims>0&&P.Key==Tompkins)if(const auto B=S.Body(Tompkins);B&&B->Fill){B->Fill->SetVisibility(true);B->Fill->SetIntensity(FMath::Max(B->Fill->Intensity,Aims));}} // a lamp far warmer than the white of the camera makes skin orange // they are set anew in every frame before this
}
// ---- the room behind them, in the old light. The guard keeps a face from burning, and with that a wall of dark boards sinks into black. So the
// wall behind whoever speaks gets a patch of warm light beside his darker cheek and a little of the night on his other side, as much as is missing
// until it lies at about a seventh of the face; and a head gets an edge from behind. Hung at a cut and then left alone: nothing wanders on a wall.
struct FRoomSet {float Boards=0,Share=.14f,Warm=3000,Cold=7600;}; // Boards: how much of the light the walls give back; 0: no walls here, only the edges
static const FRoomSet* RoomOf(uint8 Scene){
 static const TMap<uint8,FRoomSet> Rooms={{SDeal,{.06f,.105f,2900,7600}},{SKey,{.12f,.13f,3300,6800}},{SReunion,{.25f,.16f,3000,7400}},{SSkybreak,{0.f}},{SRoof,{0.f}},{SSegal,{0.f}},{SLastLight,{0.f}}};return Rooms.Find(Scene);
}
static void Walls_(FPlay& S,float D){
 if(!S.Gaffer)return;auto& G=*S.Gaffer;const auto Out=[&]{for(auto L:G.Steel)if(L)Shine(L,0,3000);for(auto& W:G.Wash)if(W.L&&W.Now>0){W.Now=0;Shine(W.L,0,3000);}for(auto& P:G.Hair)if(P.Value.L&&P.Value.Now>0){P.Value.Now=0;Shine(P.Value.L,0,3000);}};
 const auto Set=RoomOf(S.Sheet.Scene);if(!Set||G.On||S.View.Film<.02f||!RoomLight_.GetValueOnGameThread()){Out();return;}
 const auto& Cuts=S.Sheet.Cuts;const int32 Cut=S.CutNow;const bool Any=Cuts.IsValidIndex(Cut),New=S.Jumped||Cut!=G.WashCut,Hard=S.Jumped||(New&&Any&&Cuts[Cut].Kind==FScene::CutTo);const uint8 Star=Any&&Cuts[Cut].To.Kind!=FShot::Free?Cuts[Cut].To.Who:0;G.WashCut=Cut;G.WashNext-=D;
 const FVector Eye=S.View.P,Way=S.View.Q.GetForwardVector();
 if(New||G.WashNext<=0){G.WashNext=.5f;TArray<ULightComponent*> All;EveryLamp(S,All);for(auto& W:G.Wash)All.Remove(W.L);for(auto& P:G.Hair)All.Remove(P.Value.L);for(auto L:G.Steel)All.Remove(L);
  uint8 Him=0;double Best=1e9;float Most=0;for(auto& B:S.Bodies)if(B->Shown&&B->Rig&&!Gone_(*B->A)&&Framed(S,B->A->Id,900)){const uint8 Id=B->A->Id;const float E=OnFace(S,Id,All,[](ULightComponent*,float){});if(!Deep(Id))Most=FMath::Max(Most,E*SkinOf(Id)*.75f/UE_PI);else if(Most<=0)Most=FMath::Min(.45f,E*SkinOf(Id)*.75f/UE_PI);const double Far=FVector::Dist(HeadOf(S,Id),Eye)*(Id==Star?.1:1);if(Far<Best){Best=Far;Him=Id;}
    // the edge: from behind, on the side where nobody and no wall is in its way. White hair needs none.
    if(Id==Segal||(G.Hair.Num()>=5&&!G.Hair.Contains(Id)))continue;auto& X=G.Hair.FindOrAdd(Id);const FVector H=HeadOf(S,Id)-FVector(0,0,2);const double Cam=(Eye-H).Rotation().Yaw;
    if(!X.L){X.L=Hang_<USpotLightComponent>(S,320);Size_(X.L,Deep(Id)?26:16);OnlyPeople(X.L);X.L->SetCastShadows(S.Preset>=2);X.L->RegisterComponent();}
    if(Hard||X.Cut<0||FMath::Abs(Apart(X.Yaw,Cam))<115){double Free_[2];for(int32 q=0;q<2;q++){const FVector U=FRotator(44,Cam+(q?146:-146),0).Vector();if(!Blocked(S,H,H+U*150,6,Free_[q]))Free_[q]=150;for(const auto& O:S.Bodies)if(O->Shown&&O->Rig&&O->A->Id!=Id){const FVector V=HeadOf(S,O->A->Id)-H;if((V|U)>10&&(V-U*(V|U)).Size()<34)Free_[q]-=70;}}
     const int32 q=Free_[1]>Free_[0]+5||(FMath::Abs(Free_[1]-Free_[0])<=5&&Apart(FacingOf(S,Id),Cam)>0)?1:0;X.Yaw=float(Cam+(q?146:-146));X.By.Known=false;X.Cut=Cut;}
    X.To=FMath::Clamp(E*(Deep(Id)?1.3f:.7f),Deep(Id)?3.5f:1.f,Deep(Id)?11.f:7.f);}
  if(Most>0)G.Brightest=Most;const float Face=G.Brightest>0?G.Brightest:.9f;const bool Went=New||FVector::Dist(Eye,G.WashFrom)>110||(Way|G.WashWay)<.93;
  if(Set->Boards>0&&Went){G.WashFrom=Eye;G.WashWay=Way;const double T=HalfTall(S.View.Fov)*2.35;const FVector R=S.View.Q.GetRightVector(),Up=S.View.Q.GetUpVector();double Mid=0,Dark=1;
   if(Him){const FVector H=HeadOf(S,Him)-FVector(0,0,6),To=H-Eye;Mid=FMath::Clamp((To|R)/FMath::Max(1.,To|Way)/T,-.8,.8);float L=0,Q=0;for(auto K:All)if((K->LightingChannels.bChannel0||K->LightingChannels.bChannel2)&&!K->IsA<UDirectionalLightComponent>()){const float E=Shed(S,K,H,nullptr);if(E>.05f)(((K->GetComponentLocation()-H)|R)>0?Q:L)+=E;}Dark=Q>L?-1:1;if(FMath::Abs(Mid+Dark*.55)>1.05)Dark=-Dark;}
   for(int32 i=0;i<2;i++){auto& W=G.Wash[i];const double x=FMath::Clamp(Mid+(i?-Dark:Dark)*.55,-.95,.95);const FVector Dir=(Way+R*(x*T)+Up*(HalfTall(S.View.Fov)*.25)).GetSafeNormal();FHitResult Hit;FCollisionQueryParams Q(NAME_None,false);float Power=0;
    if(S.World->LineTraceSingleByChannel(Hit,Eye,Eye+Dir*900,ECC_Visibility,Q)&&FMath::Abs(Hit.ImpactNormal.Z)<.6){const FVector N=Hit.ImpactNormal,Spot=Hit.ImpactPoint+N*3;float Has=0;for(auto K:All)if(K->LightingChannels.bChannel0)Has+=Shed(S,K,Spot,&N);
     const float Want=Face*Set->Share*UE_PI/Set->Boards*(i?.5f:1.f),Lack=FMath::Clamp(Want-Has,0.f,i?7.f:14.f);double From=95;FVector P;
     for(;;){P=Spot+N*From+FVector(0,0,78)+(N^FVector::UpVector)*(i?-34:34);bool In=false;const FVector A=(Spot-P).GetSafeNormal();for(auto& B:S.Bodies)if(B->Shown&&B->Rig){const FVector V=HeadOf(S,B->A->Id)-P;In|=(V.GetSafeNormal()|A)>FMath::Cos(FMath::DegreesToRadians(50.f))&&V.Size()<260;}if(!In||From<45)break;From-=17;} // nobody may stand in it: then it hangs closer to the wall
     double Free;const FVector Off=Spot+N*6;if(Blocked(S,Off,P,4,Free))P=Off+(P-Off).GetSafeNormal()*FMath::Max(25.,Free);const double Far=FVector::Dist(P,Spot);const float c=FMath::Max(.3f,float((P-Spot).GetSafeNormal()|N));Power=Lack*float(Far*Far/10000)/c;W.NextP=P;W.NextAim=Spot;W.NextTone=i?Set->Cold:Set->Warm;
     static const bool Log=FParse::Param(FCommandLine::Get(),TEXT("LightLog"));if(Log)UE_LOG(LogTemp,Display,TEXT("WALL %6.2f shot %d %s: has %.1f lux, wants %.1f, lamp %.1f cd at %.0f cm, face %.2f"),S.T,Cut,i?TEXT("cold"):TEXT("warm"),Has,Want,Power,Far,Face);}
    W.NextPower=Power;W.Moves=true;if(!W.L&&Power>0){W.L=Hang_<USpotLightComponent>(S,420);Size_(W.L,12);W.L->SetSpecularScale(0);W.L->SetOuterConeAngle(58);W.L->SetInnerConeAngle(6);W.L->SetAffectReflection(false);W.L->RegisterComponent();}}}
 }
 for(auto& W:G.Wash)if(W.L){if(W.Moves&&(Hard||W.Now<=0)){W.Moves=false;W.P=W.NextP;W.Aim=W.NextAim;W.To=W.NextPower;W.Tone=W.NextTone;if(Hard)W.Now=W.To;if(W.To>0)W.L->SetWorldLocationAndRotation(W.P,(W.Aim-W.P).Rotation());}
  const float To=W.Moves?0:W.To;W.Now+=(To-W.Now)*(1-FMath::Exp(-2.2f*D));if(W.Moves&&W.Now<.03f*FMath::Max(1.f,W.To))W.Now=0;Shine(W.L,W.Now*S.View.Film,W.Tone);} // a camera that travels: one patch goes out softly and another one comes on
 for(auto& P:G.Hair){auto& X=P.Value;const auto B=S.Body(P.Key);if(!B||!B->Shown||!B->Rig||!Framed(S,P.Key,900)){X.Now=0;X.Cut=-9;Shine(X.L,0,3000);continue;}
  const FVector H=HeadOf(S,P.Key)-FVector(0,0,2),U=FRotator(44,X.Yaw,0).Vector();Beam_(S,P.Key,H,U,150,34,Hard?1:1-FMath::Exp(-4*D),X.By);X.Now+=(X.To-X.Now)*(Hard?1:1-FMath::Exp(-2*D));const float White=Val(S.Sheet.Whites,S.T,5200,&FScene::FKey::V);Hang(X.L,H,U,X.By,34,X.Now*S.View.Film*FMath::Clamp(float(1.6-FVector::Dist(H,Eye)/700),0.f,1.f),FMath::Min(6800.f,White+1500));}
 // The last shots of the story: two guns, black before a black sky. A narrow cold edge on the gun and the arm in front, from behind and from the muzzle's side; the face is outside its cone.
 if(S.Sheet.Scene==SLastLight){float From=1e6f;for(const auto& C:S.Sheet.Cues)if(C.Kind==FScene::CueEvent&&C.Name==TEXT("s25_last"))From=C.T;int32 i=0;
  if(S.T>=From)for(auto& L:S.Lamps)if(L.Key&&L.Key->IsVisible()&&L.Value.Tone>8000){const bool Mast=L.Value.Power>40;L.Key->SetIntensity(L.Key->Intensity*(Mast?.6f:.5f));L.Key->SetVolumetricScatteringIntensity(Mast?.45f:.8f);} // the floodlight on its mast (60 cd, five metres from the two), or its old place among the infected (26 cd): held down so that their heads do not go white. Its glow in the rain makes the shot and stays, a third less; the edge on the guns comes from the two below
  for(const uint8 Id:{uint8(Fields),uint8(Tompkins)}){auto& L=G.Steel[i++];const auto B=S.Body(Id);if(S.T<From||!B||!B->Shown||!B->Rig){if(L)Shine(L,0,3000);continue;}
   if(!L){L=Hang_<USpotLightComponent>(S,330);Size_(L,5);L->SetCastShadows(S.Preset>=2);L->SetAffectReflection(false);L->SetIndirectLightingIntensity(0);L->RegisterComponent();L->SetOuterConeAngle(12);L->SetInnerConeAngle(5);}
   const FVector Hand=S.At(Of(Id,EPart::LeftHand)),Head=HeadOf(S,Id),Aim=Hand+(Hand-Head).GetSafeNormal2D()*14;const double Cam=(Eye-Aim).Rotation().Yaw,Muzzle=(Hand-Head).Rotation().Yaw;const float Side=Apart(Muzzle,Cam)>=0?1.f:-1.f;
   const FVector P=Aim+FRotator(20,Cam+Side*138,0).Vector()*185;L->SetWorldLocationAndRotation(P,(Aim-P).Rotation());const auto X=G.Hair.Find(Id);Shine(L,FMath::Max(7.f,X?X->To*1.5f:7.f)*3.42f*S.View.Film,7200);}}
}
// What the picture was really exposed for in the last frame (only with a picture, and only for -LightLog): the sums above guess the walls.
static void Ledger(FPlay& S,UCameraComponent* Film,float D){
 static const bool Log=FParse::Param(FCommandLine::Get(),TEXT("LightLog"));static float Next=0,Due=-1;static int32 Shot=-9;if(!Log)return;
 if(S.CutNow!=Shot){Shot=S.CutNow;Due=.3f;}Next-=D;const bool AtCut=Due>0&&Due<=D;Due-=D;if(Next>0&&!AtCut)return;Next=1;
 TArray<ULightComponent*> All;for(TObjectIterator<ULightComponent> L;L;++L)if(L->GetWorld()==S.World&&L->IsRegistered()&&L->IsVisible())All.Add(*L);
 const auto& PP=Film->PostProcessSettings;float White=0,Lit[35];const float Metered=Meter_(S,All,Lit),Low=AsStops(PP.AutoExposureMinBrightness),Top_=AsStops(PP.AutoExposureMaxBrightness),Ev=FMath::Clamp(Metered,FMath::Min(Low,Top_),Top_),Gain=EyeGain(S,PP,Metered,S.Sheet.Cuts.IsValidIndex(Shot)?S.T-S.Sheet.Cuts[Shot].T:9);const int32 Rays=35;for(int32 i=0;i<Rays;i++)White+=Lit[i]*Gain>2.5f?1:0;
 UE_LOG(LogTemp,Display,TEXT("LEDGER %6.2f shot %d picture: metered %.1f, used %.1f (%.1f to %.1f), bias %.2f, white %.0f%%, really %.1f"),S.T,Shot,Metered,Ev,Low,Top_,PP.AutoExposureBias,White/Rays*100,RealStops(PP.AutoExposureBias));
 for(auto& B:S.Bodies){const uint8 Id=B->A->Id;if(!B->Shown||!B->Rig||!Framed(S,Id,900))continue;const FVector H=HeadOf(S,Id)-FVector(0,0,6);float Carried=0;TArray<TPair<float,ULightComponent*>> Top;
  const float Total=OnFace(S,Id,All,[&](ULightComponent* K,float E){if(Cast<APawn>(K->GetOwner()))Carried+=E;Top.Add({E,K});});
  Top.Sort([](const TPair<float,ULightComponent*>& A,const TPair<float,ULightComponent*>& Q){return A.Key>Q.Key;});FString Who;for(int32 i=0;i<FMath::Min(3,Top.Num());i++){auto K=Top[i].Value;Who+=FString::Printf(TEXT("  %.1f %s/%s %.0fcm"),Top[i].Key,K->GetOwner()?*K->GetOwner()->GetClass()->GetName():TEXT("-"),*K->GetName(),FVector::Dist(K->GetComponentLocation(),H));}
  UE_LOG(LogTemp,Display,TEXT("LEDGER %6.2f shot %d %s: %.1f lux (%.1f carried), skin %.2f |%s"),S.T,Shot,Id<WhoCount?NameOf(Id):TEXT("extra"),Total,Carried,Total*SkinOf(Id)*.75f/UE_PI*Gain,*Who);}
}
static void Develop(FPlay& S,UCameraComponent* Film,float D){
 struct FTell {FPlay& S;UCameraComponent* F;float D;~FTell(){if(S.Visual){Walls_(S,D);Guard(S,F,D);Tone_(S,F,D);Ledger(S,F,D);}}} Tell{S,Film,D}; // after everything else has been set
 if(!S.Visual||!S.Gaffer||!S.Gaffer->On)return;auto& G=*S.Gaffer;auto& PP=Film->PostProcessSettings;const float W=S.View.Film*G.In;
 // The eye may not open further than the value worked out for this shot, but it may always close: if the place is brighter than the sums say,
 // the picture is metered as before and never goes white. It is there at once after a cut, then it moves so slowly that nothing pumps.
 const float Stop=Val(G.Stops,S.T,0.f,&FLevel::V)+Val(S.Sheet.Grades,S.T,0.f,&FScene::FKey::V)+S.FaceNow*.5f,Safe=.6f;const int32 Now=S.CutNow;const float Since=S.Sheet.Cuts.IsValidIndex(Now)?S.T-S.Sheet.Cuts[Now].T:9;
 PP.bOverride_AutoExposureMinBrightness=PP.bOverride_AutoExposureMaxBrightness=true;PP.AutoExposureMinBrightness=FMath::Lerp(InStops()?PP.AutoExposureMinBrightness:FMath::Max(.02f,PP.AutoExposureMinBrightness),AsLimit(G.Ev-Safe-FMath::Min(0.f,Stop)),W);PP.AutoExposureMaxBrightness=FMath::Max(PP.AutoExposureMaxBrightness,FMath::Lerp(PP.AutoExposureMaxBrightness,AsLimit(G.Ev+3),W));
 if(W>.9f){PP.bOverride_AutoExposureSpeedUp=PP.bOverride_AutoExposureSpeedDown=true;PP.AutoExposureSpeedUp=PP.AutoExposureSpeedDown=FPlatformTime::Seconds()-G.Flipped<4?500:Since<.25f?20:.5f;} // switched over in a held picture: there at once, even when time hardly moves
 // Instead of the bias Picture() has set, not on top of it. Deep skin in focus still gets half a share more.
 PP.bOverride_AutoExposureBias=true;PP.AutoExposureBias=FMath::Lerp(PP.AutoExposureBias,FMath::Max(0.f,Stop)-Safe,W);
 // The game lifts shade and holds lamps down so that one can play in it. A film may be dark.
 PP.bOverride_LocalExposureHighlightContrastScale=PP.bOverride_LocalExposureShadowContrastScale=true;PP.LocalExposureHighlightContrastScale=FMath::Lerp(PP.LocalExposureHighlightContrastScale,.88f,W);PP.LocalExposureShadowContrastScale=FMath::Lerp(PP.LocalExposureShadowContrastScale,.95f,W);
 const int32 i=LastAt(G.Looks,S.T);if(i<0)return;const auto &N=G.Looks[i].L,&O=G.Looks[i?i-1:i].L;const float K=i&&G.Looks[i].Len>0?Soft((S.T-G.Looks[i].T)/G.Looks[i].Len):1;
 const auto Mix=[&](FVector4& To,const FVector4 FLook::*M){const FVector4 A=O.*M,B=N.*M;for(int32 q=0;q<4;q++)To[q]=FMath::Lerp(To[q],FMath::Lerp(A[q],B[q],double(K)),double(W));};
 PP.bOverride_ColorGainShadows=PP.bOverride_ColorGainMidtones=PP.bOverride_ColorGainHighlights=PP.bOverride_ColorSaturation=PP.bOverride_ColorContrast=true;Mix(PP.ColorGainShadows,&FLook::Shade);Mix(PP.ColorGainMidtones,&FLook::Middle);Mix(PP.ColorGainHighlights,&FLook::High);
 const float Sat=Val(S.Sheet.Grades,S.T,1.f,&FScene::FKey::W),Con=Val(S.Sheet.Grades,S.T,1.f,&FScene::FKey::U);PP.ColorSaturation.W=FMath::Lerp(float(PP.ColorSaturation.W),FMath::Lerp(O.Saturation,N.Saturation,K)*Sat,W);PP.ColorContrast.W=FMath::Lerp(float(PP.ColorContrast.W),FMath::Lerp(O.Contrast,N.Contrast,K)*Con,W);
}
}
