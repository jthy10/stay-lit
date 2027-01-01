// Harrow Street, the abandoned subway terminal (district 4).
//
// X runs along the tracks and the trains came from +X. Platform floors are at z 0, track beds at
// -120, the mezzanine at 500. Each part of the terminal has a file of its own, a layer on top of
// the one before; Make() at the bottom puts them together. Sizes that two parts share live here.
struct FMetroBase:FStorySets {
 // Heights: track bed, top of the rails, platform ceiling, mezzanine floor and ceiling, concourse
 // ceiling, and the ceiling and roof of a train car.
 static constexpr float Bed=-120,RailTop=-106,Lid=460,Mezz=500,MezzLid=820,HallLid=700,CarIn=225,CarTop=255;
 // The station box, and the platform edges in it from south to north.
 static constexpr float West=-3300,East=3300,South=-1276,SouthEdge=-686,IsleS=-340,IsleN=750,NorthEdge=1600,North=2150;
 static constexpr float TrackA=-513,TrackB=950,TrackC=1400,MidWall=1175;
 // The mezzanine over the platforms, the concourse behind the buffers, how far the tunnels go.
 static constexpr float MezzW=-2700,MezzE=2600,HallW=-4700,TailW=-5600,TunnelE=5600,JunctionW=4600;
 // The train: four cars at the platform; a fifth is off the rails in the tunnel.
 static constexpr float CarL=1500,CarW=310,CarPitch=1580,CarFirst=-2370;
 static constexpr int Cars=4;
 static constexpr float CarX(int I){return CarFirst+I*CarPitch;}
 // The old City Loop platform.
 static constexpr float VaultW=-2800,VaultE=800,VaultN=-1900,VaultEdge=-2550,VaultS=-3300;
 // Aged colours.
 const FColor White=FColor(205,200,182),Grout=FColor(92,86,74),Green=FColor(38,84,66),Oxblood=FColor(110,36,32),Navy=FColor(28,42,78),Buff=FColor(190,150,84),
  Post=FColor(52,78,66),Dry=FColor(136,130,120),Damp=FColor(70,68,64),Tactile=FColor(196,158,40),Lime=FColor(222,216,200),Stale=FColor(34,38,30),
  Stainless=FColor(150,154,155),Mustard=FColor(201,146,42),Cool=FColor(214,232,220),Tungsten=FColor(255,196,120),Alarm=FColor(255,50,34);
};
#include "MetroShell.inl"
#include "MetroTrain.inl"
#include "MetroTunnels.inl"
#include "MetroVault.inl"
#include "MetroHalls.inl"
#include "MetroDress.inl"
struct FMetroBuilder:FMetroDress {
 void Make(){
  SnowOn=0;WetOn=.35f;Rusted=.45f;Grubby=.55f;
  R.Initialize(401);Shell();R.Initialize(402);Train();R.Initialize(403);Tunnels();
  R.Initialize(404);Vault();R.Initialize(405);Halls();R.Initialize(406);Dressing();DispatchBooth();TrainShut();PowerSwitch();BoothMarks();Finish();
 }
};
static void BuildMetro(AField* Field){const double Start=FPlatformTime::Seconds();FMetroBuilder B;B.Field=Field;B.Root=Field->GetRootComponent();B.Air=Field->Air;TownRooms.Reset();B.Make();UE_LOG(LogTemp,Display,TEXT("HARROW STREET built in %.2fs"),FPlatformTime::Seconds()-Start);}
