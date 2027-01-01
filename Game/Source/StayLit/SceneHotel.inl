// The hotel and the ending. Included by Scenes.cpp.
using namespace Cine;

// Somebody is somewhere else from one frame to the next. Only at a cut that does not show it.
static void Set_(FActing& Who,const FSpot& Where,EDo Doing=EDo::Stand){Who.Walk(Where,1000000);if(Who.Steps.Num()){auto& Q=Who.Steps.Last();Q.T=FMath::Max(0.f,Q.T-.002f);Q.Len=.001f;}Who.Do(Doing,.02f);} // Walk alone takes at least .45 s, and one would see them slide
// Drops on the lens from this cut on; S.Rain takes a second. None in close shots.
static void Drops_(Cine::FScene& S,float Much){S.Rain(Much);S.Rains.Last().Len=.01f;}
// The first heads over the far edge of the pad, seen at the end of s24 and at the beginning of s25.
// An infected comes over an edge at (X,Y): N points outwards, Top is the height of the edge, Foot where it stands below. It comes up to it bent double, puts both hands on
// top, lays the chest over, gets the knees up and only then stands. Waits: it is at the edge already. Gives back how long it takes.
static float Mount_(Cine::FScene& S,FActing& Z,double X,double Y,double Nx,double Ny,double Top,double Foot,float Face,bool Waits){
 const auto At=[&](double Out,double Side,double Up){return S.Here(X+Nx*Out+Ny*Side,Y+Ny*Out-Nx*Side,Up,Face);};
 float T=0;
 if(!Waits){Z.Sink(72,.02f);T=Z.Walk(At(36,0,Foot),75);S.In(T*.45f,[&]{Z.Sink(0,T*.5f);});}
 S.In(T,[&]{Z.Lean(46,0,.5f).Reach(Left,At(-10,-24,Top+2),.5f,EGrip::Flat).Reach(Right,At(-10,24,Top+2),.6f,EGrip::Flat);});
 T+=.65f;float Up=0;   // the .1 below: a height of nought means "look for the floor", and he would fall to the lower one and then jump up
 S.In(T,[&]{Up=Z.Walk(At(-46,0,Top+.1),62);Z.Sink(58,Up*.95f);S.In(Up*.3f,[&]{Z.Free(Left,.3f).Free(Right,.4f);});S.In(Up,[&]{Z.Sink(0,.9f).Lean(0,0,.9f);});});
 return T+Up;
}
static TArray<FActing*> First_(Cine::FScene& S){TArray<FActing*> Z;static const float Y[]={-210,40,305};for(int32 i=0;i<3;i++){auto& Q=S.Dead(i,S.Here(684,Y[i],-100,180),i==1?EDo::Claw:EDo::Lurch);Z.Add(&Q);}return Z;}
static void Rest_(Cine::FScene& S,float Seconds){S.Wait(FMath::Max(0.f,Seconds));}
// Light: S.Lit already gives deep brown skin more key and rim. What a scene adds is the angle: 58 degrees or more to the side for Tompkins, Ruth and Danny.
// A child's arms do not reach a grown man's shoulders: round the waist.
static void Cling_(FActing& Child,uint8 Man,float Seconds=.6f){Child.Reach(Right,Of(Man,EPart::Back,6,-7,-40),Seconds,EGrip::Flat).Reach(Left,Of(Man,EPart::Back,6,8,-50),Seconds,EGrip::Flat).Lean(5,0,Seconds);}
// Everything on Segal's radio comes out of Fields' hand.
static void Radio_(Cine::FScene& S,const TCHAR* Line){S.Sound(TEXT("Radio"),Of(Fields,EPart::RightHand),.5f);S.From(Line,Of(Fields,EPart::RightHand));}

// s19, up into the rain. What changes: a tower too high to climb becomes a place where someone is waiting.
// The scene belongs to the window. The camera finds it at the end of a long climb with nothing alive in it, and holds it.
SCENE(SHotel,"street"){
 const FSpot Window=S.MarkOr(TEXT("family_window"),S.Here(5624,200,4420,180));
 const auto Near=[&](double Out,double Side,double Up){return S.Has(TEXT("family_window"))?S.Mark(TEXT("family_window"),Out,Side,Up):S.Here(5624-Out,200-Side,4420+Up);};
 auto& F=S.Cast(Fields,S.Here(0,-45));auto& T=S.Cast(Tompkins,S.Here(-30,62));
 S.Line(Fields,Tompkins,-1);S.Hands(.4f);S.Cold();S.Rain(.5f);
 S.Loop(TEXT("RainBed"),S.Here(0,0,200),.8f,60);S.Loop(TEXT("CityWet"),S.Here(1500,0,200),.5f,60);
 S.Lit(Fields,-48,40,5200,.45f,.8f);S.Lit(Tompkins,58,38,5200,.5f,.8f);
 F.Feel(EFeel::Weary).Breath(24).Look(S.Here(900,0,260));T.Feel(EFeel::Weary).Breath(26).Look(S.Here(900,0,260));

 // ---- in his eyes: the doors, then up, and up
 S.Eyes(F,.9f);
 F.Look(S.Here(5600,0,2600),.4f);T.Look(S.Here(5600,0,2600),.4f);S.Sound(TEXT("Thunder"),S.Here(3000,-4000,4000),.6f);S.Wait(.9f);
 F.Walk(S.Here(150,-50),90);T.Walk(S.Here(120,66),90);
 S.Out(3.4f,Wide(S.Here(-330,30,62),S.Here(1400,40,620),24));    // two small men under a wall of dark windows
 S.Wait(3.7f);
 // ---- the climb, all of it one travel
 F.Feel(EFeel::Afraid,.5f,1.5f);T.Feel(EFeel::Afraid,.6f,1.5f);
 S.In(1.1f,[&]{S.Speak(TEXT("s19_01"));});
 S.Move(6.5f,Wide(Near(1500,-520,-3300),Near(0,-120,-2700),28),EEase::In);S.Wait(6.5f);
 S.In(2.2f,[&]{S.Sound(TEXT("Thunder"),Near(4000,3000,0),.35f,.8f);});
 S.In(4.6f,[&]{S.Event(TEXT("s19_window"));});
 S.Move(6.5f,Wide(Near(620,130,-70),Window,40),EEase::Out);S.Wait(6.5f);
 S.Wait(1.4f);                                                   // only the rain, and the light
 S.Speak(TEXT("s19_02"));S.Wait(.9f);
 F.Look(Window,.5f).Feel(EFeel::Doubt,.8f,.2f);
 Drops_(S,0);S.Cut(Bust(Fields).Round(34).Up(-14));                          // from below: rain in his face, and he does not blink
 S.In(.5f,[&]{F.Feel(EFeel::Relief,.8f,1.2f);T.Look(Window,.5f);});
 Rest_(S,S.Long(TEXT("s19_02"))-.9f+.5f);
 // ---- whose light it is
 T.Feel(EFeel::Grief,.5f,.6f).Tears(.5f,4);S.Cut(Tight(Tompkins).Round(30).Up(-10).Creep(1));
 S.Wait(.35f);S.Say(TEXT("s19_03"),.5f);
 S.Cut(Insert(Window,Near(400,60,-60),170).Hand(.5f));S.Wait(1.5f);   // it moves. Somebody is holding it
 S.Cut(Tight(Fields).Round(26).Up(-8).Creep(1.4f).Hand(.2f));F.Tears(.4f,3);
 S.Say(TEXT("s19_04"),1);
 F.Feel(EFeel::Hard,.8f,.7f);T.Feel(EFeel::Hard,.7f,.7f);
 // ---- and down again to the doors they have to go through
 F.Look(S.Here(5600,0,200),.3f).Gun(EGun::Low,5);S.In(.25f,[&]{T.Look(S.Here(5600,0,200),.3f).Gun(EGun::Low,3);});
 S.Cut(Behind(Fields).Lens(32).Loose(1.35f));S.Wait(.8f);
 F.LookAhead().Gun(EGun::Up,5);T.LookAhead().Gun(EGun::Up,3);
 S.Into(1.8f);
}

// s20, the lobby. What changes: nothing, and that is the point. This morning lies under broken glass, and they go on.
SCENE(SLobby,"lobby"){
 const bool Laid=S.Has(TEXT("lobby_table"));
 const auto By=[&](double Ahead,double Side,double Up,float Yaw=0){return Laid?S.Mark(TEXT("lobby_table"),Ahead,Side,Up,Yaw):S.Here(260+Ahead,240+Side,Up,Yaw);};
 const FSpot Cup=S.MarkOr(TEXT("lobby_table_cup"),By(46,12,77,0)),Lift=S.MarkOr(TEXT("lobby_lift"),S.Here(900,0)),Press=S.Has(TEXT("lobby_lift"))?S.Mark(TEXT("lobby_lift"),63,-72):S.Here(907,48),Button=S.MarkOr(TEXT("lobby_lift_button"),S.Here(955,60,115)),Stairs=S.MarkOr(TEXT("lobby_stairs"),S.Here(700,-600));
 auto& F=S.Cast(Fields,Laid?By(-60,-110,0,30):S.Here(40,-60));auto& T=S.Cast(Tompkins,Laid?By(80,-52,0,90):By(0,0,0,0));   // at the side of the table: a chair stands in front of it. Fields begins beside him: whoever plays him leaves his eyes here, and from the door that flight went twelve metres, through the luggage cart
 auto& Mug=S.Borrow(TEXT("cup"),TEXT("/Game/Night/Sets/P_cup"),Cup).Fits(FVector(6,0,3));
 S.Line(Tompkins,Fields,1);S.Hands(.35f);S.Balance(4500);
 S.Loop(TEXT("RainBed"),S.Here(-300,0,200),.3f,40);S.Loop(TEXT("HotelAir"),S.Here(300,0,250),.6f,40);
 S.Lit(Tompkins,-58,26,2700,.6f,.6f);S.Lit(Fields,48,38,2900,.5f,.5f,.14f);   // from the lamps on the pillars and the one before the lifts, always from the side the camera is not on
 T.Feel(EFeel::Weary,.8f).Look(Cup);F.Feel(EFeel::Calm).Look(Lift);
 S.Dim(Cup,900,.55f,3,true);

 S.Eyes(T,1);
 T.Lean(26,3,.7f).Sink(15,.7f).Reach(Right,Cup,.7f);S.Wait(.75f);T.Take(Right,Mug);S.Sound(TEXT("Cup"),Cup,.6f);S.Wait(.1f);
 T.Carry(Right,ECarry::Chest,.9f).Lean(0).Sink(0,.9f).Look(By(80,2,78));
 F.Walk(Lift,150);
 S.Out(2.6f,Waist(Tompkins).Round(58).Lens(35).Loose(1.15f));   // he is close, and his friend already walks off behind him
 S.Speak(TEXT("s20_01"));S.Wait(FMath::Max(S.Long(TEXT("s20_01")),2.6f)+.9f);
 Set_(F,Press);S.Line(Tompkins,Fields,-1);F.Look(Button);S.In(.9f,[&]{F.Reach(Right,Button,.6f,EGrip::Point);});
 S.Lit(Tompkins,50,26,2700,.6f,.6f,.14f,.02f);S.Cut(Bust(Tompkins).Round(30).Creep(1.2f));T.Look(By(110,30,85)).LookAway(8,4);S.Wait(1.7f);   // as long as he can afford to
 S.Sound(TEXT("LiftButton"),Button,.7f);S.Wait(.35f);
 S.Cut(Waist(Fields).Round(42));F.Free(Right).TurnTo(Tompkins,1).Look(Tompkins).Feel(EFeel::Hard,.6f);
 // We hear the cup go back to where it stood, as if somebody would come and clear it away.
 const float Told=S.Long(TEXT("s20_02"))+.35f;S.In(FMath::Max(.1f,Told-2.1f),[&]{T.Lean(26,3,.5f).Sink(15,.5f).Put(Mug,Cup,.6f);S.In(.55f,[&]{S.Sound(TEXT("Cup"),Cup,.5f,.9f);});S.In(.75f,[&]{T.Free(Right,.5f).Lean(0,0,.6f).Sink(0,.6f).TurnTo(Fields,.9f).Look(Fields);});});
 S.Say(TEXT("s20_02"),.35f);
 S.Cut(Bust(Tompkins).Round(36).Lens(50));T.Feel(EFeel::Wry,.6f,.8f);
 S.Say(TEXT("s20_03"),.7f);
 T.Feel(EFeel::Weary,.9f,.7f).Lean(0).TurnTo(Stairs,1).Gun(EGun::Low,3);F.TurnTo(Stairs,.9f).Look(Stairs).Gun(EGun::Low,5);
 S.Wait(.6f);S.Cut(Behind(Tompkins).Lens(28).Loose(1.3f));S.Wait(.7f);
 T.LookAhead().Gun(EGun::Up,3);F.LookAhead().Gun(EGun::Up,5);
 S.Into(1.7f);
}

// One piece of the Zappp!. Six to eight seconds: a hand, a thing that should not exist, and on.
// The same for all three; only the thing and the colour of its light differ. Whoever pressed Use is in it.
SCENE(SPart,"piece_coil"){
 const ACampaign* Tale=ACampaign::Of(S.World);static int32 Tried=0;   // without a campaign (tests with -Scene=part+part+part) the coil, the cell and the lens in turn
 const uint8 Which=Tale?(Tale->Piece?Tale->Piece:uint8(PieceCoil)):uint8(1<<(Tried++%3));
 const TCHAR* const Name=Which==PieceCell?TEXT("piece_cell"):Which==PieceLens?TEXT("piece_lens"):TEXT("piece_coil");
 const float Tone=Which==PieceCell?9000:Which==PieceLens?6500:2400;
 S.Base=S.MarkOr(Name,S.Base);
 const FSpot Lies=S.MarkOr(*FString::Printf(TEXT("%s_thing"),Name),S.Here(58,0,96));
 // One lies on a stand, one on a machine, one on the floor of the empty pool: as near as his arm needs it, and down on one knee for the last.
 const bool Low=Lies.P.Z-S.Base.P.Z<45;const double Gone=FVector::Dist2D(S.Base.P,Lies.P);
 auto& L=S.Cast(S.Leader?S.Leader:uint8(Fields),S.Here(FMath::Max(0.,Gone-(Low?44:56))));
 auto& Thing=S.Borrow(Name,*FString::Printf(TEXT("P_%s"),Name),Lies).Fits(FVector(8.2,0,5),FRotator(0,90,0));   // 18 cm, across the palm
 S.Hands(.4f);S.Lit(L,-52,34,3200,.8f);S.Balance(4300);L.Feel(EFeel::Doubt,.6f).Look(Lies);
 S.Lamp(Thing.Off(0,0,6),Tone,.15f,220,.6f);

 S.Eyes(L,.35f);
 if(Low){L.Do(EDo::Kneel,.7f).Lean(44,6,.7f).Sink(10,.7f);S.Wait(.5f);}else if(Lies.P.Z-S.Base.P.Z<95)L.Lean(20,4,.7f).Sink(18,.7f);
 L.Reach(Right,Lies,.6f);S.Wait(.65f);
 L.Take(Right,Thing);S.In(.2f,[&]{if(Low)L.Do(EDo::Stand,1);L.Lean(0,0,.9f).Sink(0,.9f);});S.Sound(TEXT("PiecePick"),Lies,.8f);S.Lamp(Thing.Off(0,0,6),Tone,.7f,320,.5f);   // it wakes as he touches it
 L.Carry(Right,ECarry::Read,.9f).Look(Of(L,EPart::RightHand));
 S.Out(1.9f,Bust(L).Round(48).Lens(45).On(Thing));
 S.In(1.5f,[&]{L.Feel(EFeel::Joy,.45f,.7f);});
 S.Pull(Of(L),.6f);S.Wait(2.5f);
 S.In(.5f,[&]{L.Carry(Right,ECarry::Belt,.7f).LookAhead();});
 S.In(1.15f,[&]{Thing.Show(false);S.Lamp(Thing.Off(0,0,6),Tone,0,320,.1f);L.Free(Right,.4f);});
 S.Into(1.6f);
}

// s21, the three pieces. What changes: a joke with three p's becomes the best chance they have.
// Only the light moves: first on their hands, then on two faces, then it is in the player's own hands.
SCENE(SZappp,"workbench"){
 const bool Bench=S.Has(TEXT("workbench_top"));
 const auto Bench_=[&](double Ahead,double Side,double Up){return Bench?S.Mark(TEXT("workbench_top"),-Ahead,-Side,Up,180):S.Here(98+Ahead,Side,92+Up);};
 const FSpot Top=Bench_(0,0,0);
 auto& T=S.Cast(Tompkins,S.Here(36,-26,0,8));auto& F=S.Cast(Fields,S.Here(38,47,0,-26));
 auto& L=S.Leader==Fields?F:T;auto& O=S.Leader==Fields?T:F;const bool Mine=S.Leader!=Fields;
 auto& Body=S.Prop(TEXT("/Game/Night/Guns/View/SM_Carry4"),Bench_(0,0,6),FRotator(0,90,0));
 auto& Coil=S.Prop(TEXT("P_piece_coil"),Bench_(-12,-30,0)).Fits(FVector(8.2,0,5),FRotator(0,90,0));   // their origin is the underside
 auto& Cell=S.Prop(TEXT("P_piece_cell"),Bench_(0,9,8));auto& Lens=S.Prop(TEXT("P_piece_lens"),Bench_(-10,30,0)).Fits(FVector(8.2,0,5),FRotator(0,90,0));
 S.Line(Tompkins,Fields,-1);S.Hands(.35f);S.Balance(4300);S.Lamp(S.Here(-220,-160,230),8200,8,520);
 S.Lit(Tompkins,58,28,3000,.7f,.7f);S.Lit(Fields,-40,30,3000,.7f);S.Lamp(Bench_(-6,0,70),3000,2.5f,360);
 T.Feel(EFeel::Hard,.6f).Look(Coil).Lean(22).Sink(10);F.Feel(EFeel::Doubt).Look(Coil).Lean(5);

 // The player's hand brings the last piece to the bench: the coil if he is Tompkins, the lens if he is Fields.
 S.Eyes(L,.6f);
 L.Reach(Right,(Mine?Coil:Lens).Off(0,0,5),.6f,EGrip::Pinch);S.Wait(.65f);L.Take(Right,Mine?Coil:Lens);
 if(!Mine)S.In(.1f,[&]{T.Reach(Right,Coil.Off(0,0,5),.4f,EGrip::Pinch);S.In(.42f,[&]{T.Take(Right,Coil);});});
 S.In(.55f,[&]{T.Reach(Right,Bench_(-6,-24,10),.7f,EGrip::Pinch).Reach(Left,Bench_(-14,-26,4),.7f,EGrip::Flat);});
 S.Out(2,Two(Tompkins,Fields).Lens(35).Up(-22));              // from across the bench, low, over the thing
 S.Speak(TEXT("s21_01"));const float Fiddle=S.Long(TEXT("s21_01"));
 S.In(Fiddle*.45f,[&]{T.Reach(Right,Bench_(-6,-16,14),.3f,EGrip::Pinch).Feel(EFeel::Doubt,.8f,.2f);});
 S.Wait(Fiddle*.62f);S.Cut(Insert(Bench_(0,-14,10),S.Here(168,-62,152),36));  // it goes in
 T.Reach(Right,Bench_(0,-15,8),.3f,EGrip::Pinch);S.In(.28f,[&]{T.Put(Coil,Bench_(0,-15,8),.08f);S.Sound(TEXT("CoilIn"),Top,1);});
 if(!Mine)S.In(.1f,[&]{F.Reach(Right,Bench_(0,24,8),.35f,EGrip::Pinch);});
 S.In(.5f,[&]{(Mine?T:F).Put(Lens,Bench_(0,24,8),.18f);});
 S.Wait(Fiddle*.38f+.35f);
 // ---- it wakes. The lamp over the bench gives way to it.
 T.Free(Right,.5f).Free(Left,.5f);F.Free(Right,.5f);
 S.Loop(TEXT("ZapppHum"),Top,.9f,14);S.Lamp(Bench_(0,0,14),9000,.3f,420,.3f);
 S.In(.4f,[&]{S.Lamp(Bench_(0,0,14),9000,1.1f,560,2.8f);S.Lamp(Bench_(-6,0,70),3000,.5f,360,2.4f);});
 S.Dim(Top,700,.3f,2.2f,true);S.Lit(Tompkins,-30,-22,8000,.35f,.4f,.1f,2);S.Lit(Fields,30,-22,8000,.28f,.35f,.08f,2);
 T.Look(Body).Feel(EFeel::Relief,.5f,1.4f).Lean(14,0,1.8f).Sink(0,1.8f);F.Look(Body).Feel(EFeel::Worried,.7f,.4f).Lean(-6,3,.9f);
 S.Cut(Wide(S.Here(168,10,150),Of(Fields,EPart::Eyes,0,0,-1),40).On(Fields));S.Wait(.7f);S.Say(TEXT("s21_02"),.3f);
 S.Cut(Wide(S.Here(168,40,150),Of(Tompkins,EPart::Eyes,0,0,-1),42).On(Tompkins));T.Look(Fields,.1f);S.Speak(TEXT("s21_03"));
 S.In(.9f,[&]{T.Look(Body);});S.Wait(S.Long(TEXT("s21_03"))+.7f);
 // ---- and up it comes
 S.Cut(Two(Tompkins,Fields).Lens(35).Up(-18));L.Lean(24,0,.5f).Reach(Right,Bench_(-8,L.Id==Fields?6:-6,8),.55f,EGrip::Gun);S.Wait(.6f);
 Body.Show(false);Coil.Show(false);Cell.Show(false);Lens.Show(false);L.Gun(EGun::Low,4,.1f).Free(Right,.3f).Lean(0);
 S.Sound(TEXT("RayCell"),Top,.9f);S.Lamp(Bench_(0,0,14),9000,0,560,.3f);S.Lamp(Of(L,EPart::RightHand,24,0,10),9000,.8f,560,.2f);S.Dim(Top,700,1,1.6f);
 O.Look(Of(L,EPart::RightHand)).Lean(0);S.Wait(.8f);
 S.In(.9f,[&]{L.Gun(EGun::Up,4,.7f).LookAhead();});L.Turn(180,1.2f);O.Turn(180,1.4f).LookAhead();   // the way on is behind them
 S.Move(1.4f,Behind(L).Lens(35));S.Wait(1.2f);
 S.Into(1.7f);
}

// In a hug the two stand about 42 cm apart and 15 to the side of each other, so that the heads lie side by side and the face we look at stays free. The men look past them over the shoulder, the others hide their face there, and everybody leans a little to their own right: whoever looks at the other one pulls his head into theirs.
// s22, the door. What changes: everything they have walked for is on the other side of four centimetres of wood, and then it is not.
// Two families one after the other, never at once: Ruth hits George in the doorway and they fall out of the way; behind them,
// at the end of the passage, stands Mia with her light. We follow Fields to her and stay low, at her height, until he stands up.
SCENE(SReunion,"room_1204"){
 // The room, from where Mia stands towards the door, in line with the passage (its wall is 69 cm to the left as we come in, the free
 // floor is to the right and starts 290 behind the door). Ahead is nearer to the door, Side is further into the open, away from that wall.
 const auto Room=[&](double Ahead,double Side,double Up=0,float Yaw=0){return S.Here(540-Ahead,Side+10,Up,180-Yaw);};
 const FSpot Gap=S.MarkOr(TEXT("family_door_gap"),S.Here(56,0,2)),Knob=S.MarkOr(TEXT("family_door_knob"),S.Here(54,36,100));
 auto& F=S.Cast(Fields,S.Here(4,-40,0,14));auto& T=S.Cast(Tompkins,S.Here(-16,46,0,-14));
 auto& R=S.Cast(Ruth,S.Here(150,6,0,180));auto& D=S.Cast(Danny,Room(64,34));   // on the line through the passage: its corner is 58 to that side

 auto& C=S.Cast(Claire,Room(-22,-14));auto& M=S.Cast(Mia,Room(10,0));
 auto& L=S.Leader==Tompkins?T:F;const double Side=S.Leader==Tompkins?22:-20;
 auto& Torch=S.Borrow(TEXT("flashlight"),TEXT("/Game/Night/Sets/P_flashlight"),Of(Mia,EPart::RightHand)).Fits(FVector(8,0,3.4),FRotator(0,90,0));
 M.Take(Right,Torch,.01f);M.Reach(Right,Of(Mia,EPart::Chest,24,7,-10),.01f).Palm(Right,FVector(0,1,.1),FVector(0,0,1)).Look(S.Here(60,0,150)).Feel(EFeel::Afraid,.8f);
 C.Touch(Left,Mia,EPart::Shoulder,.01f);C.Feel(EFeel::Afraid).Look(S.Here(60,0,150)).Dirt(.4f);
 R.Feel(EFeel::Hard).Look(Knob).Dirt(.4f);D.Feel(EFeel::Afraid,.7f).Look(S.Here(60,0,150));
 S.Line(Fields,Tompkins,-1);S.Hands(.5f);S.Balance(4400);
 S.Loop(TEXT("HotelAir"),S.Here(-60,0,200),.5f,140);
 S.Lit(Fields,40,30,4800,.7f);S.Lit(Tompkins,-58,30,4800,.7f,.7f);S.Lamp(S.Here(-90,-150,215),8200,10,460);
 S.Torch(Torch.Off(8,0,0),S.Here(60,0,40),.3f);S.Lamp(Gap,3300,1.6f,130,.1f);
 const FSpot Wood=S.Here(56,0,158);   // the door, at the height of their eyes
 F.Feel(EFeel::Afraid).Breath(28).Look(Wood);T.Feel(EFeel::Afraid).Breath(30).Look(Wood);

 // ---- his own hand on the door
 S.Eyes(L,.5f);
 L.Reach(Right,S.Here(44,Side,150),.45f,EGrip::Fist);S.Wait(.45f);
 for(int32 i=0;i<4;i++){S.In(.3f*i,[&]{L.Reach(Right,S.Here(57,Side,150),.1f,EGrip::Fist);});S.In(.3f*i+.1f,[&]{S.Sound(TEXT("KnockDoor"),S.Here(58,Side,150),1);});S.In(.3f*i+.13f,[&]{L.Reach(Right,S.Here(44,Side,150),.15f,EGrip::Fist);});}
 S.Wait(.55f);S.Speak(TEXT("s22_01"));
 S.Out(2.8f,Wide(S.Here(8,-178,150),S.Here(22,30,152),40).At(4));  // along the door: two men and a piece of wood
 S.In(1.1f,[&]{L.Reach(Right,S.Here(57,Side,140),.5f,EGrip::Flat);});
 S.Wait(FMath::Max(2.8f,S.Long(TEXT("s22_01"))));
 S.Wait(1.6f);                                                    // nothing. Long enough to think the worst
 F.Look(Gap);S.In(.15f,[&]{T.Look(Gap);});
 S.Lamp(Gap,3300,.2f,130,.35f);S.In(.6f,[&]{S.Lamp(Gap,3300,2,130,.3f);});
 S.Cut(Insert(Gap,S.Here(-60,-50,26),46).Lens(50));F.Free(Right,.3f);Set_(F,S.Here(-112,-62,0,16),EDo::Listen);Set_(T,S.Here(-2,42,0,-8));S.In(1.45f,[&]{F.Look(Tompkins);});S.Wait(1.5f);            // someone stands in the light behind it
 S.Cut(Wide(S.Here(26,-165,156),Of(Tompkins,EPart::Eyes),50).On(Tompkins));T.Look(S.Here(56,20,158));S.Say(TEXT("s22_02"),.25f);
 T.Feel(EFeel::Relief,.9f,.5f).Tears(.8f,4).Lean(4,0,1.1f).Reach(Left,S.Here(55,24,124),.8f,EGrip::Flat);   // upright, one hand flat on the wood in front of his own shoulder
 S.Cut(Wide(S.Here(26,-165,156),Of(Tompkins,EPart::Eyes),70).On(Tompkins).Hand(.2f));S.Wait(.45f);
 S.Say(TEXT("s22_03"),.35f);
 S.In(.2f,[&]{T.Feel(EFeel::Joy,.8f,.3f);});S.Say(TEXT("s22_04"),.1f);
 // ---- the beds. We hear them go and watch two faces hear it.
 S.Sound(TEXT("BedScrape"),S.Here(150,0,30),1);S.Shake(.08f,Knob);
 Set_(F,S.Here(-62,-46,0,14));S.Cut(Wide(S.Here(48,175,158),S.Here(-30,0,164),40).On(Fields).Hand(.3f));
 F.Free(Right,.8f).Free(Left,.8f).Look(Tompkins).Feel(EFeel::Afraid,.9f,.5f);S.In(1.1f,[&]{F.Look(Wood);});T.Free(Left,.8f).Free(Right,.8f).Lean(0).Look(Wood);
 F.Walk(S.Here(-26,-46,0,14),80);T.Walk(S.Here(-34,40,0,-14),80);
 S.Move(3,Wide(S.Here(44,168,158),S.Here(-30,0,164),45).On(Fields));S.Wait(2.3f);
 S.Sound(TEXT("BedScrape"),S.Here(170,0,30),.7f,1.1f);S.Wait(1.1f);

 // ---- it opens. Light on two faces first.
 S.Event(TEXT("family_door"));S.Sound(TEXT("DoorOpen"),Knob,.9f);S.Lamp(Gap,3300,0,130,.4f);
 S.Lamp(S.Here(190,0,190),2900,26,620,1);S.Lit(Fields,8,14,2900,.9f,.5f,.2f,.9f);S.Lit(Tompkins,-8,14,2900,.9f,.7f,.18f,.9f);S.Lit(Ruth,-60,30,3400,.8f,1);S.Lit(Danny,58,26,3000,.8f,1);
 S.In(.35f,[&]{S.Event(TEXT("s22_door"));});S.Wait(.9f);
 T.Look(Ruth);T.Feel(EFeel::Relief,1,.4f);R.Look(Tompkins).Feel(EFeel::Grief,.8f,.5f).Tears(1,1);
 S.Cut(Wide(S.Here(-150,-26,154),S.Here(170,4,138),24).Hand(.6f));  // over them into the light. She is already moving
 S.In(.3f,[&]{R.Run(S.Here(8,12,0,160));});S.In(.75f,[&]{R.Hug(Tompkins,.35f).LookAhead().Lean(4,7,.4f);T.Hug(Ruth,.4f).Look(S.Here(300,-45,158)).Lean(2,9,.4f);});
 S.Wait(1.5f);
 S.In(.1f,[&]{const float A=D.Run(S.Here(30,16,0,150));S.In(A,[&]{const float B=D.Walk(S.Here(-28,100,0,190),260);S.In(B-.1f,[&]{Cling_(D,Tompkins,.5f);});});});
 T.Walk(S.Here(-54,86,0,-40),70);R.Walk(S.Here(-32,45,0,140),70);S.In(.5f,[&]{T.Look(S.Here(240,-160,156));});     // he carries her out of the doorway, and it is empty
 S.Wait(1);F.Look(Mia).Feel(EFeel::Horror,.25f,.5f);S.Wait(.9f);
 // The end of the passage: a very small person with a light.
 S.Line(Fields,Mia,1);
 S.Torch(Torch.Off(8,0,0),Of(Fields,EPart::Chest),.3f);S.Lit(Mia,-46,24,2900,.9f,.8f);S.Lit(Claire,-50,30,2900,.8f,.8f);
 M.Feel(EFeel::Doubt,.6f,.4f).Look(Fields);C.Look(Fields).Feel(EFeel::Relief,.7f,1.4f).Tears(1,2);
 const float Sill=F.Walk(S.Here(30,2),115),In_=Sill+float(FVector::Dist2D(S.Here(30,2).P,Room(112,3).P))/115;S.In(FMath::Max(.05f,Sill-.1f),[&]{F.Walk(Room(112,3,0,180),115);});   // through the middle of the doorway
 S.Cut(Wide(S.Here(-130,-16,144),Room(0,0,112),35).Hand(.5f));S.Move(FMath::Max(1.6f,In_-.8f),Wide(S.Here(236,-24,128),Room(0,0,104),42));   // after him into the room and down to her height; the frame of the door stays clear of the lens
 S.Wait(FMath::Max(1.6f,In_-.9f));
 // ---- her height from here on
 S.In(FMath::Min(.9f,FMath::Max(.1f,In_-1.6f)),[&]{F.Do(EDo::Kneel,.9f);});F.Feel(EFeel::Relief,1,.8f).Tears(1,2);
 S.In(.5f,[&]{S.Torch(Torch.Off(8,0,0),Of(Fields,EPart::Hips),.25f,4300,.8f);});
 S.Cut(Bust(Mia).Round(30).Up(-4).Creep(1.2f).Hand(.2f));S.Wait(.9f);
 S.In(.5f,[&]{M.Feel(EFeel::Warm,1,.8f);});S.Say(TEXT("s22_05"),.5f);
 S.Cut(Wide(S.Here(548,105,116),Of(Fields,EPart::Eyes),42).On(Fields).Hand(.2f));S.Wait(.3f);S.Speak(TEXT("s22_06"));   // past Mia, from the open side of the room
 S.In(1.4f,[&]{F.Look(Of(Mia,EPart::RightHand));});S.In(2.4f,[&]{F.Look(Mia).Feel(EFeel::Grief,.6f,.8f);});
 S.Wait(S.Long(TEXT("s22_06"))+.3f);
 M.Walk(Room(54,-22,0,0),85);C.Free(Left,.6f);S.In(.25f,[&]{F.Reach(Right,Of(Mia,EPart::Back,0,-7,-16),.8f,EGrip::Flat).Reach(Left,Of(Mia,EPart::Back,0,8,-34),.8f,EGrip::Flat).Lean(-16,8,.6f).Look(S.Here(800,110,116));M.Hug(Fields,.7f).LookAhead().Lean(4,7,.6f);});
 S.In(.4f,[&]{S.Torch(Torch.Off(8,0,0),Torch.Off(200,0,30),.22f,4300,.6f);});   // her light goes wild over the ceiling behind his back
 S.Cut(Tight(Fields).Round(30).Up(6).Hand(.2f));S.Wait(3.2f);      // the longest look of the campaign with nothing said
 // ---- Claire has not moved
 F.Look(Claire,.05f);C.Look(Fields);S.Torch(Torch.Off(8,0,0),Torch.Off(200,0,30),.03f,4300,.05f);S.Cut(Tight(Claire).Round(28).Up(-6).Creep(1));S.Wait(.9f);
 S.Say(TEXT("s22_07"),.7f);
 S.Line(Fields,Claire,1);
 F.Free(Right,.8f).Free(Left,.9f).Do(EDo::Stand,1.1f);M.Free(Left).Free(Right).Carry(Right,ECarry::Chest);Set_(M,Room(30,44,0,-60));M.Look(Claire).Feel(EFeel::Joy,.8f);
 S.In(.7f,[&]{F.Walk(Room(62,-12,0,180),75);});C.Walk(Room(-12,-12,0,0),50);
 S.Cut(Wide(S.Here(596,62,158),Of(Fields,EPart::Eyes),45).On(Fields).Hand(.2f));S.Wait(1.5f);   // she stays at the edge of the picture when she comes to him
 F.Look(Claire).Feel(EFeel::Wry,.35f,.6f);S.Say(TEXT("s22_08"),.35f);   // the line he had ready on the train. It comes out differently
 C.Walk(Room(18,-31,0,0),110);C.Feel(EFeel::Relief,1,.4f).Hug(Fields,.7f).LookAhead().Lean(4,7,.6f);S.In(.1f,[&]{F.Hug(Claire,.7f).Look(S.Here(900,70,156)).Lean(2,9,.6f).Feel(EFeel::Relief);});
 S.In(.7f,[&]{M.Walk(Room(62,24,0,-90),70);});S.In(1.2f,[&]{M.Reach(Left,Of(Fields,EPart::Back,0,8,-48),.7f,EGrip::Flat);});   // the other hand holds the light
 // Both families in one picture, the only time: his in front, the other in the doorway. Then the focus goes to them.
 Set_(T,Room(206,38,0,196));Set_(D,Room(160,52,0,30));Set_(R,Room(214,-30,0,140));T.Free(Left,.1f).Free(Right,.1f);D.Free(Left,.1f).Free(Right,.1f);R.Free(Left,.1f).Free(Right,.1f);
 T.Look(Ruth).Touch(Right,Danny,EPart::Shoulder,.4f);R.Look(Tompkins).Touch(Right,Tompkins,EPart::Chest,.3f);D.Look(Tompkins);
 T.Feel(EFeel::Warm);D.Feel(EFeel::Worried,.6f);R.Feel(EFeel::Warm).Tears(1,1);
 S.Lit(Tompkins,-58,30,3200,.9f,.7f);S.Lit(Ruth,58,30,3200,.9f,.7f);S.Lit(Danny,58,24,3200,.9f,.7f);
 S.Cut(Wide(Room(-96,46,138),Room(70,-2,145),33).At(2.2f).On(Claire));S.Wait(2.6f);
 S.Sound(TEXT("ZombieGroan"),S.Here(-60,-1200,120),.6f,.85f);S.In(.5f,[&]{S.Pull(Danny,.7f);D.Look(S.Here(-60,-300,130)).Feel(EFeel::Afraid,.8f,.3f);});S.In(.8f,[&]{T.Look(S.Here(-60,-300,150));});
 S.Wait(1.6f);

 // ---- the hallway again. It has been there all the time.
 S.Line(Danny,Tompkins,-1);S.Event(TEXT("s22_business"));
 R.Free(Right,.02f);D.Look(Tompkins).Feel(EFeel::Hard,.35f,.5f);S.Cut(Wide(S.Here(374,-50,128),Of(Danny,EPart::Eyes),52).On(Danny));S.Wait(.3f);S.Say(TEXT("s22_09"),.45f);
 T.Look(Danny).Feel(EFeel::Warm,.6f).Free(Right,.02f);S.Cut(Over(Danny,Tompkins).Lens(60));S.Wait(.4f);F.Free(Left,.02f).Free(Right,.02f);C.Free(Left,.02f).Free(Right,.02f);M.Free(Left,.02f);Set_(F,Room(72,-14,0,40),EDo::Ready);F.Look(Ruth).Feel(EFeel::Hard,.8f,.6f);S.Say(TEXT("s22_10"),.8f);
 C.Look(Fields);M.Look(Fields);C.Touch(Left,Mia,EPart::Shoulder,.9f);
 T.Look(Fields).Free(Right,.5f);R.Look(Fields);D.Look(Fields);
 S.Line(Fields,Ruth,-1);S.Cut(Wide(S.Here(365,112,150),Of(Fields,EPart::Eyes),35).On(Fields).Hand(.5f));   // between the two he talks to: he turns from the one to the other and never away from us
 S.In(1.6f,[&]{F.Look(Danny);});S.In(3,[&]{F.Look(Mia).Gesture(EDo::Explain,2);});
 S.Say(TEXT("s22_11"),.2f);
 R.Free(Right,.3f);R.Carry(Left,ECarry::Forehead,.35f);S.In(.7f,[&]{R.Free(Left,.5f).Feel(EFeel::Hard,.9f,.4f);});   // the back of her hand over her eyes, and that was that
 S.Cut(Bust(Ruth).Round(30).Up(-8));S.Wait(.6f);S.Say(TEXT("s22_12"),.35f);
 T.Feel(EFeel::Wry,.8f,.4f).Look(Ruth);
 // Out: the two of them first, the door ahead.
 F.LookAhead().Gun(EGun::Low,5);T.LookAhead().Gun(EGun::Low,3).Free(Right,.3f);
 Set_(F,Room(120,-30,0,0),EDo::Ready);Set_(T,Room(108,40,0,0),EDo::Ready);Set_(R,Room(20,64,0,0));Set_(D,Room(34,96,0,0));C.Free(Left,.02f);Set_(C,Room(-70,66,0,0));Set_(M,Room(-52,100,0,0));   // nobody where the camera comes in behind him
 S.Cut(Behind(L).Lens(32).Loose(1.25f));S.Wait(.7f);
 F.Gun(EGun::Up,5);T.Gun(EGun::Up,3);
 S.Into(1.8f);
}

// s23, the roof. What changes: they have done it, and it is ten minutes too early.
// Ends with a child's flashlight in her father's hand: nobody says a word about it. It comes back in s24.
SCENE(SRoof,"roof"){
 const FSpot Door=S.MarkOr(TEXT("roof_door"),S.Here(-170,0,0,180)),Behind_=S.MarkOr(TEXT("roof_shelter"),S.Here(-910,1775));
 auto& F=S.Cast(Fields,S.Here(0,-20));auto& T=S.Cast(Tompkins,S.Here(-252,-45,0,180));
 auto& C=S.Cast(Claire,S.Here(70,66,0,-130));auto& M=S.Cast(Mia,S.Here(92,20,0,170));auto& R=S.Cast(Ruth,S.Here(105,186,0,-130));auto& D=S.Cast(Danny,S.Here(148,206,0,-140));
 auto& Set=S.Borrow(TEXT("radio"),TEXT("/Game/Night/Sets/P_radio"),Of(Fields,EPart::Hips,6,18,4)).Fits(FVector(6,-6,3),FRotator(0,0,90));   // the small handheld; it stands in the fist, its front to his face
 auto& Torch=S.Borrow(TEXT("flashlight"),TEXT("/Game/Night/Sets/P_flashlight"),Of(Mia,EPart::RightHand)).Fits(FVector(8,0,3.4),FRotator(0,90,0));M.Take(Right,Torch,.01f);
 S.Line(Fields,Claire,-1);S.Hands(.5f);S.Cold();S.Rain(.6f);
 S.Loop(TEXT("RainRoof"),S.Here(0,0,250),.9f,80);
 S.Lit(Fields,-44,34,5400,.45f,.8f);S.Lit(Claire,44,32,5400,.45f,.8f);S.Lit(Tompkins,-58,34,3000,.5f,.6f);S.Lit(Ruth,-58,32,5400,.5f,.8f);S.Lit(Danny,58,28,5400,.5f,.8f);S.Lit(Mia,40,26,4300,.4f,.7f);
 F.Feel(EFeel::Relief,.7f).Breath(30).Look(Mia);C.Feel(EFeel::Relief,.6f).Breath(28).Look(Fields);M.Feel(EFeel::Warm).Look(Fields);
 T.Feel(EFeel::Worried).Breath(30).Look(Door).Gun(EGun::Low,3);R.Look(Danny);D.Look(S.Here(900,0,300)).Feel(EFeel::Joy,.4f);
 S.Torch(Torch.Off(8,0,0),Of(Fields,EPart::Hips),.05f);

 S.Event(TEXT("roof_shut"));                                      // the leaves of the stair door close behind them; s23_door throws them open again
 S.Eyes(F,.5f);
 F.Reach(Right,Set,.5f);S.Wait(.5f);F.Take(Right,Set);F.Reach(Right,Of(Fields,EPart::Mouth,17,13,-10),.6f);S.Sound(TEXT("Radio"),Of(Fields,EPart::RightHand),.6f);
 S.Out(4.2f,Waist(Fields).Round(44).Lens(35).Loose(1.2f));S.Wait(.5f);S.Speak(TEXT("s23_01"));   // it leaves his eyes slowly, before he speaks
 S.In(.4f,[&]{F.Look(Claire);});S.In(1.3f,[&]{F.Look(Mia).Feel(EFeel::Joy,.6f,.5f);});
 S.Wait(FMath::Max(3.2f,S.Long(TEXT("s23_01")))+.2f);
 // The answer. They all hear hope in it; he hears the number.
 F.LookAway(-10,8).Reach(Right,Of(Fields,EPart::Chest,27,13,2),.7f);Radio_(S,TEXT("s23_02"));const float Ten=S.Long(TEXT("s23_02"));S.Speak(TEXT("s23_02"));
 Drops_(S,0);S.Cut(Wide(S.Here(60,-142,132),S.Here(105,38,138),35).On(Claire));C.Feel(EFeel::Joy,.7f,.6f);S.Wait(Ten*.52f);
 S.Cut(Bust(Fields).Round(28).Creep(1.4f));S.In(Ten*.38f,[&]{S.Event(TEXT("s23_ten"));F.Feel(EFeel::Hard,.8f,.6f).LookAway(-24,3);});S.Wait(Ten*.48f+.45f);
 // ---- the stair door
 S.Sound(TEXT("StairBang"),Door,1);S.Shake(.18f,Door);T.Reach(Left,S.Here(-291,-25,132),.25f,EGrip::Flat).Lean(8,0,.3f);
 T.Look(Fields).Feel(EFeel::Afraid,.8f,.2f);
 S.Cut(Waist(Tompkins).Round(46).Lens(35).Hand(1));S.Wait(.35f);S.Say(TEXT("s23_03"),.1f);
 F.Carry(Right,ECarry::Side,.5f).Look(Claire);F.TurnTo(Claire,.6f);C.Look(Of(Tompkins,EPart::Chest)).Feel(EFeel::Afraid,.7f,.3f);
 S.Cut(Wide(S.Here(175,90,158),S.Here(-9,-4,160),45).On(Fields));S.Speak(TEXT("s23_04"));S.In(.8f,[&]{F.Look(Ruth);});S.In(1.4f,[&]{F.Look(Claire);R.Touch(Right,Danny,EPart::Shoulder,.5f);R.Look(Behind_);});
 S.Wait(S.Long(TEXT("s23_04"))+.1f);
 // ---- she knows him
 C.Walk(S.Here(48,20,0,-150),120);C.Look(Fields).Touch(Right,Fields,EPart::Chest,.5f);C.Feel(EFeel::Angry,.45f,.3f).Tears(.6f,2);R.Free(Right,.3f);{const float A=R.Walk(S.Here(-380,425),150),B=D.Walk(S.Here(-355,408),128);S.In(A,[&]{R.Walk(S.Here(-395,1080),150);});S.In(B,[&]{D.Walk(S.Here(-370,1040),140);});}   // round the cooling towers

 S.Cut(Tight(Claire).Round(56).Creep(1.2f));S.Wait(.5f);S.Say(TEXT("s23_05"),.6f);
 S.Cut(Tight(Fields).Round(26).Hand(.2f));F.Touch(Left,Claire,EPart::Shoulder,.7f).Feel(EFeel::Warm,.9f,.5f);S.Wait(.35f);
 S.Say(TEXT("s23_06"),.2f);S.In(.1f,[&]{F.LookAway(14,14);});S.Wait(.8f);   // he cannot look at her after it
 // ---- the light changes hands
 C.Free(Right,.5f);F.Free(Left,.5f);F.Look(Mia);F.TurnTo(Mia,.5f);M.Walk(S.Here(64,-22,0,180),110);M.Look(Fields).Feel(EFeel::Hard,.35f);
 S.Cut(Wide(S.Here(31,-172,134),S.Here(31,-22,146),28).On(Mia));S.Wait(.7f);   // from the side: he, she, and between them what changes hands
 M.Reach(Right,S.Here(33,-36,106),.6f);F.Sink(16,.7f);S.Wait(.3f);
 F.Reach(Left,Torch,.5f);S.Wait(.35f);S.Move(1.3f,Wide(S.Here(33,-150,124),S.Here(33,-22,131),34).On(Mia));S.Wait(.2f);   // closer, both faces and the two hands
 F.Take(Left,Torch,.15f);M.Free(Right,.6f);S.Wait(1.2f);
 S.Cut(Bust(Fields).Round(34).Up(-6));F.Look(Of(Fields,EPart::LeftHand)).Feel(EFeel::Grief,.35f,.6f);{const float A=M.Run(S.Here(-360,415)),B=C.Run(S.Here(-385,440));S.In(A,[&]{M.Run(S.Here(-372,840));});S.In(B,[&]{C.Run(S.Here(-402,880));});}S.Wait(1.4f);
 F.Carry(Left,ECarry::Belt,.6f).Feel(EFeel::Hard,.9f,.6f);S.In(.6f,[&]{Torch.Show(false);Set.Show(false);S.Torch(Torch.Off(8,0,0),Torch.Off(100,0,0),0);F.Free(Left,.4f).Free(Right,.4f);});
 // ---- two men and a door
 T.Free(Left,.2f).Lean(0,0,.2f);Set_(T,S.Here(40,62,0,180),EDo::Ready);T.Look(Door).Gun(EGun::Low,3);F.Turn(180,.9f).Look(Door);S.Wait(.4f);
 Set_(F,S.Here(62,-34,0,180),EDo::Ready);S.Cut(Behind(Fields).Lens(30).Loose(1.35f));F.Gun(EGun::Low,5);S.Wait(.6f);
 S.Sound(TEXT("StairBang"),Door,1);S.Shake(.22f,Door);S.Spray(TEXT("dust"),Door,S.Here(0,0,120),.5f);
 S.Event(TEXT("s23_door"));
 F.LookAhead().Gun(EGun::Up,5);T.LookAhead().Gun(EGun::Up,3);
 S.Into(1.7f);
}

// s24, the helicopter. What changes: six people become four and two.
// The scene belongs to the two men, and the wives find out last. One picture carries it: the look between them after "four".
SCENE(SSegal,"helipad"){
 // The nose points along the arrow and the open door is on the right. By the door: along the hull, then away from it.
 const bool Bird=S.Has(TEXT("heli_seat_2"));const auto Bench=[&](double Along,double Ahead=0,float Turn=0){return Bird?S.Mark(TEXT("heli_seat_2"),Ahead,-10-Along,.1,Turn):S.Here(Along,74+Ahead,78,90+Turn);};   // along the open side: Claire, Mia, Danny, Ruth
 const auto Ride=[&](double X,double Y,double Z){return Bird?S.Mark(TEXT("heli_seat_2"),Y-74,-10-X,Z-78):S.Here(X,Y,Z);};   // a place in the cabin that flies with it
 // The marks are the edge of the cabin floor. With the hips 42 further in they sit on the cushions, and no leg goes through the closed door.
 const auto Seat=[&](FActing& Who,double Along,double In,float From,float Turn=0){Set_(Who,Bench(Along,In,Turn),EDo::Sit);Who.Do(EDo::Sit,.02f,.1f,From);};   // slowed down: at full speed the take lifts an arm
 const FSpot Warm_=Ride(20,6,188),Pilot=S.Has(TEXT("heli_pilot"))?S.Mark(TEXT("heli_pilot"),-8,-6,-12,4):S.Here(134,34,66,4),Sill=S.MarkOr(TEXT("heli_door_edge"),S.Here(24,110,78));
 const FSpot High=S.Here(400,-300,1500);
 auto& F=S.Cast(Fields,S.Here(-572,180,0,-8),EDo::Ready);auto& T=S.Cast(Tompkins,S.Here(-560,56,0,10),EDo::Ready);
 auto& C=S.Cast(Claire,S.Here(-575,290,0,-30));auto& M=S.Cast(Mia,S.Here(-553,326,0,-30));auto& R=S.Cast(Ruth,S.Here(-612,338,0,-30));auto& D=S.Cast(Danny,S.Here(-578,386,0,-30));
 auto& P=S.Cast(Segal,Pilot,EDo::Sit);P.Lean(-16,-38,.02f);   // the roof falls off at his side, at the height of his hair it is 63 from the middle: he sits low and keeps his head in
 const auto Row=[&](double In){Seat(C,-29,In,0,10);Seat(M,4,In+12,.2f);Seat(D,39,In+12,.5f);Seat(R,77,In,1,-12);C.Free(Left,.02f);R.Free(Right,.02f);};   // -38: the middle of the two seats. Two seats for four: the mothers turn outwards, so that everybody has their own knees, and the children sit 12 further forward, so that nobody's arm is in anybody. The mothers' hands stay in their laps: they sit too close for an arm round a child, it folds up and the hand hangs in the air
 auto& Torch=S.Borrow(TEXT("flashlight"),TEXT("/Game/Night/Sets/P_flashlight"),Of(Fields,EPart::Hips,10,18,2)).Fits(FVector(8,0,3.4),FRotator(0,90,0));Torch.Show(false);
 S.Line(Fields,Tompkins,1);S.Hands(.8f);S.Cold();S.Rain(.8f);S.Loop(TEXT("RainRoof"),S.Here(0,0,250),.8f,100);
 S.Lit(Fields,-42,36,5600,.45f,.8f);S.Lit(Tompkins,58,36,5600,.5f,.8f);S.Lit(Claire,-40,34,5600,.4f,.8f);S.Lit(Mia,36,30,5600,.4f,.8f);S.Lit(Ruth,58,34,5600,.45f,.8f);S.Lit(Danny,-58,32,5600,.45f,.8f);
 F.Gun(EGun::Low,5).Feel(EFeel::Weary).Breath(34,1.3f).Dirt(.7f);T.Gun(EGun::Low,3).Feel(EFeel::Weary).Breath(36,1.3f).Dirt(.7f);

 // ---- white light, from above, in his own eyes
 S.Event(TEXT("heli_far"));S.Sound(TEXT("HeliIn"),High,1);
 S.Eyes(F,.8f);F.Look(High,.3f);T.Look(High,.3f);
 S.In(.3f,[&]{S.Lamp(S.Here(-300,0,900),6200,1200,2200,1.2f);S.Event(TEXT("s24_light"));});
 S.Wait(1.1f);
 Radio_(S,TEXT("s24_01"));S.Speak(TEXT("s24_01"));
 F.Feel(EFeel::Joy,.8f,.7f);T.Feel(EFeel::Joy,.9f,.7f);
 S.Out(3,Wide(S.Here(-900,60,70),S.Here(-100,40,520),28));        // over their shoulders into the rain, and there it is
 S.In(2.4f,[&]{C.Look(High).Feel(EFeel::Joy,.7f);M.Look(High).Feel(EFeel::Joy,1);R.Look(High).Feel(EFeel::Joy,.7f);D.Look(High).Feel(EFeel::Joy,1);});   // well before the cut: the heads are up when we see them, and the light from above reaches the faces
 S.Wait(FMath::Max(3.8f,S.Long(TEXT("s24_01"))+.5f));
 Drops_(S,0);S.Cut(Wide(S.Here(-340,232,112),S.Here(-572,331,134),32).On(Mia));S.Wait(1.7f);
 // ---- down it comes, and it does not want to
 Drops_(S,.5f);S.Event(TEXT("heli_land"));S.Loop(TEXT("Rotor"),S.Here(0,0,300),1,60);
 S.Cut(Wide(S.Here(-850,-200,120),S.Here(300,-120,1100),28).Hand(1.1f));S.Move(3.2f,Wide(S.Here(-846,-196,126),S.Here(0,100,190),28));   // it comes down into the picture
 F.Free(Left,.5f).Look(S.Here(0,0,400));S.In(4.3f,[&]{S.Shake(.35f,S.Here(0,90));S.Sound(TEXT("HitMetal"),S.Here(0,90),1,.6f);});S.In(5.2f,[&]{S.Shake(.25f,S.Here(0,-90));S.Spray(TEXT("steam"),S.Here(0,0,10),S.Here(-300,0,60));});
 S.Wait(5.8f);

 // ---- everybody runs, towards us and the open door
 S.Lamp(S.Here(-300,0,900),6200,300,2200,1.5f);S.Lamp(Warm_,3000,3,420,.5f);
 T.Run(S.Here(104,205,0,-110));S.In(.2f,[&]{F.Run(S.Here(-68,176,0,-70));});F.Look(Danny);T.Look(Ruth);{const FSpot In=S.Here(24,110,165);C.Look(In);R.Look(In);M.Look(In);}   // to the door, no longer up
 Set_(D,S.Here(-590,366,0,-30));D.Look(Mia);C.Do(EDo::Stand,.3f);R.Do(EDo::Stand,.3f);
 S.In(.44f,[&]{D.Run(S.Here(-6,232));});S.In(.48f,[&]{M.Run(S.Here(22,166));});S.In(.75f,[&]{R.Run(S.Here(72,282));});S.In(1.2f,[&]{C.Run(S.Here(16,296));});
 S.Cut(Wide(S.Here(236,440,150),S.Here(-324,212,132),30).Hand(1).On(Fields));F.Feel(EFeel::Hard);S.Say(TEXT("s24_02"),.7f);

 // ---- 1. The open door, warm inside. Four on the bench, a man in the rain on each side. This is the picture everything after it is measured by.
 Drops_(S,0);S.Hands(.15f,.02f);
 D.Free(Left,.02f);Row(-38);F.Gun(EGun::Away,5,.02f);T.Gun(EGun::Away,3,.02f);Set_(F,S.Here(-46,185,0,-68));Set_(T,S.Here(94,185,0,-112));
 C.Look(Fields).Feel(EFeel::Relief,.8f);M.Look(Fields).Feel(EFeel::Afraid,.4f);D.Look(Tompkins).Feel(EFeel::Afraid,.4f);R.Look(Tompkins).Feel(EFeel::Relief,.8f);F.Look(Mia).Feel(EFeel::Relief,.7f);T.Look(Ruth).Feel(EFeel::Relief,.7f);
 S.Lit(Fields,-38,20,3000,.34f,.5f,.14f,.02f);S.Lit(Tompkins,38,20,3000,.5f,.5f,.16f,.02f);S.Lit(Segal,40,20,3000,.5f,.5f);S.Lit(Claire,40,24,3000,.45f,.5f);S.Lit(Mia,36,20,3000,.45f,.5f);S.Lit(Ruth,-50,24,3000,.5f,.6f);S.Lit(Danny,-50,20,3000,.5f,.6f);
 S.Cut(Wide(S.Here(24,400,138),S.Here(24,84,152),30));
 P.Look(Tompkins,.5f).Feel(EFeel::Hard,.6f);S.Wait(2.6f);
 // Through his open side window, from where Tompkins stands. He turns his head to them and no more.
 Set_(T,S.Here(70,262,0,-100));
 S.Cut(Wide(S.Here(88,190,178),Of(Segal,EPart::Eyes,0,0,-5),50).On(Segal).Hand(.4f));S.Say(TEXT("s24_03"),-.35f);
 // Both men from the door, their faces to the light. He counts, and that is all they ever say about it.
 S.Event(TEXT("s24_four"));S.Line(Fields,Tompkins,1);F.Feel(EFeel::Calm,1,.3f);T.Feel(EFeel::Calm,1,.3f).Look(Segal);
 Row(-38);Set_(F,S.Here(-30,232,0,-88));Set_(T,S.Here(78,232,0,-92));S.Cut(Wide(S.Here(24,100,160),S.Here(24,232,158),28).Hand(.1f));
 S.In(.35f,[&]{F.Look(Claire,.05f);});S.In(.9f,[&]{F.Look(Mia,.05f);});S.In(1.45f,[&]{F.Look(Danny,.05f);T.Look(Fields,.3f);});S.In(2,[&]{F.Look(Ruth,.05f);});
 S.In(2.6f,[&]{F.Look(Tompkins,.3f);});S.In(3.4f,[&]{T.Feel(EFeel::Warm,.6f,.6f);F.Feel(EFeel::Warm,.5f,.6f);});
 S.Wait(4.8f);

 // ---- 2. Ruth does the sum and gets it wrong. Over his shoulder, from his left: her boy sits beside her. Nobody else is near the lens.
 P.Look(S.Here(900,40,170),.02f);S.Line(Tompkins,Ruth,-1);Row(-38);Set_(F,S.Here(-150,262,0,-60));Set_(T,S.Here(58,168,0,-82));T.Look(Ruth).Lean(6,0,.05f);R.Look(Tompkins,.25f).Feel(EFeel::Hard).Lean(24,0,.05f);D.Look(Tompkins);
 S.Cut(Wide(S.Here(-90,290,158),S.Here(68,122,173),43).On(Ruth));S.Wait(.3f);S.Say(TEXT("s24_04"),.5f);
 // ---- 4. He alone. The light from the cabin is on him.
 Row(-38);Set_(T,S.Here(66,190,0,-90));T.Look(Ruth).Lean(3,0,.05f).Feel(EFeel::Warm,1,.5f).Tears(.7f,3);
 S.Cut(Wide(S.Here(6,86,158),Of(Tompkins,EPart::Eyes,0,0,-4),45).On(Tompkins));S.Wait(.8f);S.Say(TEXT("s24_05"),.7f);
 Row(-38);Set_(T,S.Here(58,168,0,-82));T.Lean(6,0,.05f);R.Feel(EFeel::Doubt,.8f,.2f);D.Look(Ruth);
 S.Cut(Wide(S.Here(-90,290,158),S.Here(68,122,173),43).On(Ruth));S.In(.8f,[&]{R.Feel(EFeel::Horror,.6f,.9f).Tears(1,1.5f);});S.Wait(2.6f);

 // ---- 3. The same from the other side: Claire, and Mia between them
 S.Line(Fields,Claire,1);R.Lean(0,0,.05f);C.Free(Left,.02f);Set_(T,S.Here(198,268,0,-120));Set_(F,S.Here(-10,168,0,-98));F.Look(Claire).Lean(6,0,.05f).Feel(EFeel::Grief,.4f);
 C.Look(Fields).Feel(EFeel::Horror,.6f,.5f).Tears(1,2).Lean(24,0,.05f);M.Look(Fields);D.Look(Fields);
 S.Cut(Wide(S.Here(138,290,158),S.Here(-20,122,174),43).On(Claire));S.Wait(.3f);S.Say(TEXT("s24_06"),.6f);
 // The light goes home, in the same picture
 S.Move(1.8f,Wide(S.Here(138,290,158),S.Here(-20,122,166),43).On(Claire));C.Look(Torch).Lean(12,0,1);F.Look(Mia).Feel(EFeel::Warm,1,.6f).Lean(12,0,.8f);Torch.Show();F.Reach(Right,Torch,.45f);
 S.In(.47f,[&]{F.Take(Right,Torch,.05f);F.Reach(Right,Of(Mia,EPart::Chest,34,0,5),.8f);M.Look(Torch).Lean(8,0,.8f);});
 S.In(.9f,[&]{M.Reach(Right,Torch,.6f);S.In(.62f,[&]{M.Take(Right,Torch,.1f);M.Look(Fields);});S.In(.9f,[&]{F.Free(Right,.7f);M.Carry(Right,ECarry::Chest,.7f).Lean(0,0,.7f);});});
 S.In(2.9f,[&]{S.Torch(Torch.Off(8,0,0),Of(Fields,EPart::Chest),.05f,4300,.08f);});   // it is dark as it changes hands. She switches it on herself
 S.Wait(3.6f);
 // ---- 4. And he alone
 Set_(F,S.Here(-20,190,0,-80));F.Look(Mia).Lean(5,0,.05f).Feel(EFeel::Warm,.9f,.5f).Tears(.7f,2);
 Row(-38);C.Lean(0,0,.05f);D.Lean(0,0,.05f);   // behind the lens, all of them
 S.Cut(Wide(S.Here(24,90,156),Of(Fields,EPart::Eyes,0,0,2),45).On(Fields));S.Wait(.9f);S.Say(TEXT("s24_07"),1.1f);

 // ---- 5. Her face while the door is still open. Nobody talks over her, however long she calls.
 S.Line(Fields,Tompkins,1);C.Lean(0,0,.05f).Look(Fields);R.Look(Fields);D.Look(Fields);M.Look(Fields).Lean(6,0,.05f).Feel(EFeel::Afraid,.8f,.3f).Tears(1,1);
 Set_(F,S.Here(-28,162,0,-88));Set_(T,S.Here(190,240,0,-120));F.Look(Mia).Lean(3,0,.05f).Reach(Right,S.Here(-34,124,140),.5f);
 S.Cut(Wide(S.Here(95,262,160),S.Here(13,54,176),55).On(Mia).Hand(.3f));S.Wait(.35f);S.Say(TEXT("s24_08"),.35f);S.Event(TEXT("heli_shut"));S.Sound(TEXT("HeliDoor"),Sill,1);F.Reach(Right,S.Here(20,126,140),.7f);S.Wait(.8f);   // he shuts it himself, and it goes past her face
 // Then what she sees: through the window the two get smaller. The lens is in front of all four, so no sleeve is in the way.
 M.Lean(0,0,.05f);D.Look(Tompkins);R.Look(Tompkins);Set_(T,S.Here(60,215,0,-92));T.Look(Segal).Feel(EFeel::Hard);
 S.Cut(Wide(Ride(13,91,172),Ride(23,213,164),24).Hand(.3f));
 S.In(.1f,[&]{F.Free(Right,.5f);F.Walk(S.Here(4,318,0,-88),120);});
 S.Wait(.6f);S.Say(TEXT("s24_09"),.1f);
 S.Event(TEXT("heli_up"));S.Sound(TEXT("HeliOut"),S.Here(0,0,300),1);S.Shake(.15f,S.Here(0,0,100));T.Walk(S.Here(47,322,0,-92),120);F.Look(Mia,.3f);T.Look(Ruth,.3f);F.Feel(EFeel::Grief,.5f,1);T.Feel(EFeel::Grief,.5f,1);
 S.Move(1.7f,Wide(Ride(13,91,176),Ride(23,213,142),24).Hand(.5f),EEase::In);S.Wait(1.7f);   // the look goes down after them
 // ---- 6. From the roof: two backs, and a light that climbs. At the far edge the first ones put their hands over the rim.
 Drops_(S,.5f);Set_(F,S.Here(-16,300,0,12));Set_(T,S.Here(60,372,0,4));F.Look(Ride(24,102,142));T.Look(Ride(24,102,142));
 First_(S);S.Lamp(S.Here(-300,0,900),6200,900,2200,.05f);
 S.Cut(Wide(S.Here(-600,372,72),S.Here(60,190,250),20));S.Move(3,Wide(S.Here(-606,376,70),S.Here(100,170,335),20),EEase::Out);S.Wait(3.1f);
 S.Then(SLastLight);
}

// s25, the last light. What changes: the noise. Then two friends finish the conversation from the bar.
// Few cuts, long ones. The camera leaves when they begin to shoot and never comes back. We do not see how it ends.
SCENE(SLastLight,"helipad"){
 auto& F=S.Cast(Fields,S.Here(-16,365,0,-90));auto& T=S.Cast(Tompkins,S.Here(94,372,0,-90));
 F.Gun(EGun::Low,5,.01f).Dirt(.8f);T.Gun(EGun::Low,3,.01f).Dirt(.8f);
 const FSpot Gone=S.Here(3600,500,2200);
 S.Line(Fields,Tompkins,-1);S.Hands(.15f);S.Cold();S.Rain(.7f);
 S.Loop(TEXT("RotorFar"),S.Here(900,100,900),.8f,9);S.Loop(TEXT("RainRoof"),S.Here(0,0,250),.55f,95);
 S.Lit(Fields,-46,34,5000,.45f,.9f);S.Lit(Tompkins,58,34,5000,.5f,.9f);
 F.Feel(EFeel::Grief,.4f).Breath(20).Look(Gone,.4f).Tears(.6f,2);T.Feel(EFeel::Grief,.4f).Breath(22).Look(Gone,.4f).Tears(.6f,2);

 const auto Three=First_(S);   // they hang on the far edge all through the talk, and neither of the two turns round
 // ---- the noise leaves. They walk into the empty circle where it stood.
 S.Cut(Wide(S.Here(-620,140,60),S.Here(200,60,300),26));
 S.In(1.2f,[&]{F.Walk(S.Here(0,-48,0,0),85);F.Look(Gone,.4f);});S.In(1.7f,[&]{T.Walk(S.Here(-6,50,0,0),85);T.Look(Gone,.4f);});
 S.In(5,[&]{S.Event(TEXT("s25_alone"));});S.Wait(8.2f);
 // ---- one shot for the first three lines. They look after the light, not at each other.
 Drops_(S,0);S.Cut(Wide(S.Here(300,-34,128),S.Here(0,2,146),40).At(4));S.Move(13,Wide(S.Here(205,-16,142),S.Here(0,2,152),45).At(3.5f));
 S.Wait(2.4f);S.Say(TEXT("s25_01"),.9f);
 S.Say(TEXT("s25_02"),.7f);
 T.Glance(Fields,1.2f);T.Feel(EFeel::Wry,.8f,.6f);S.Wait(.35f);S.Say(TEXT("s25_03"),.6f);F.Feel(EFeel::Wry,.5f,.7f);
 S.Sound(TEXT("ZombieGroan"),S.Here(-900,700,-200),.4f,.8f);S.Wait(1.5f);   // neither of them turns round
 // ---- the bar
 S.Event(TEXT("s25_beers"));S.Cut(Wide(S.Here(245,110,158),S.Here(0,6,138),40).On(Fields));S.Move(6,Wide(S.Here(226,102,156),S.Here(0,4,140),40).On(Fields));F.LookAway(10,12).Feel(EFeel::Wry,.7f,.5f);   // from Tompkins' side, because that is where he will look
 S.Wait(.5f);
 S.In(1.6f,[&]{F.Look(Tompkins);});S.Speak(TEXT("s25_04"));S.Wait(S.Long(TEXT("s25_04"))-.3f);
 T.Look(Fields).Feel(EFeel::Joy,.5f,.9f);S.Cut(Waist(Tompkins).Round(30).Loose(1.15f).Creep(1));S.Wait(1.7f);   // from the waist, so that one sees both hands on the gun
 S.Say(TEXT("s25_05"),.1f);S.Sound(TEXT("Pump"),Of(Tompkins,EPart::RightHand),.9f);S.Wait(.8f);

 // ---- over every edge. The pad reaches 650 along the arrow and about 405 to the sides; the places are written for a square.
 static const float Ring[24][2]={{-690,-420},{-690,160},{-690,560},{690,-520},{690,-60},{690,380},{-390,690},{-120,690},{260,690},{560,690},{-560,-690},{-200,-690},{180,-690},{520,-690},{-690,-120},{690,190},{-300,690},{60,690},{-20,-690},{370,-690},{-690,370},{690,-300},{420,690},{-390,-690}};
 TArray<FActing*> Circle;
 for(int32 i=0;i<24;i++){
  const double X=Ring[i][0],Y=Ring[i][1]*.64,Far=FMath::Sqrt(X*X+Y*Y);const float Face=float(FMath::RadiansToDegrees(FMath::Atan2(-Y,-X))),Late=.4f+.31f*float((i*7)%24);
  const bool West=X<-600&&FMath::Abs(Y)<130,North=Y>400&&FMath::Abs(X+150)<130,Wall=Y<-400;const double Foot=1.27*100+30; // the steps are as long as RunOf(100)
  const double Nx=!Wall&&Y<=400?FMath::Sign(X):0,Ny=Wall?-1:Y>400?1:0,Ex=Nx!=0?Nx*650:X,Ey=Wall?-500:Ny!=0?405:Y;const float In_Face=float(FMath::RadiansToDegrees(FMath::Atan2(-Ny,-Nx)));   // its edge, and straight over it
  const FSpot From=West?S.Here(-650-Foot,Y,-100,Face):North?S.Here(X,405+Foot,-100,Face):Wall?S.Here(X,-560,-110,In_Face):S.Here(Ex+Nx*150,Ey+Ny*150,-100,In_Face);
  const FSpot Rim=West?S.Here(-625,Y,0,Face):S.Here(X,382,0,Face);
  auto& Z=S.Dead(i%5,From,i%3?EDo::Shuffle:EDo::Lurch);Z.Show(false);Circle.Add(&Z);const double Stop=FMath::Min(230.+38*((i*5)%7)+(i==3?110:0),Far*.8);
  S.In(Late,[&]{Z.Show();const float Up=West||North?Z.Walk(Rim,80):Mount_(S,Z,Ex,Ey,Nx,Ny,Wall?12:0,Wall?-110:-100,In_Face,false);S.In(Up,[&]{const float In_=Wall?Z.Walk(S.Here(X,-380,.1,Face),60):0.f;S.In(In_,[&]{Z.Walk(S.Here(X*Stop/Far,Y*Stop/Far,0,Face),42+5*float(i%4));});});});
  if(i%4!=1)S.In(Late+15+.4f*float(i%6),[&]{Z.Do(i%2?EDo::Claw:EDo::Lurch,.6f);});   // the others get shot, and stay down
  if(i%4==1)S.In(12+1.15f*float(i),[&]{Z.Do(EDo::Drop,.1f);});
 }
 for(int32 i=0;i<Three.Num();i++){static const float Y[]={-210,40,305};const double y=Y[i];auto& Z=*Three[i];S.In(.3f+.9f*i,[&]{const float Up=Mount_(S,Z,650,y,1,0,0,-100,180,true);S.In(Up,[&]{Z.Walk(i?S.Here(330,y*.6,0,180):S.Here(540,-203,0,160),44);});});}
 S.Sound(TEXT("HordeCall"),S.Here(-800,-300,-100),.7f);
 S.Cut(Wide(S.Here(-560,430,34),S.Here(120,-140,120),28).Hand(.3f));F.Feel(EFeel::Calm,1,.6f);T.Feel(EFeel::Calm,1,.6f);
 S.In(1.1f,[&]{F.Turn(-100,1.3f).LookAhead();});S.In(1.3f,[&]{T.Turn(84,1.3f).LookAhead();});S.Wait(3.4f);   // back to back
 S.Cut(Tight(Fields).Round(30).Creep(1).Hand(.15f));F.Glance(Tompkins,1.6f);S.Wait(.6f);S.Say(TEXT("s25_06"),.5f);
 S.Cut(Tight(Tompkins).Round(30).Creep(1).Hand(.15f));T.Feel(EFeel::Warm,.7f,.5f);S.Wait(.6f);S.Say(TEXT("s25_07"),.8f);
 T.Feel(EFeel::Hard,.9f,.3f);F.Feel(EFeel::Hard,.9f,.3f);F.Gun(EGun::Up,5,.4f);T.Gun(EGun::Up,3,.45f);

 // ---- up and away. They are still shooting.
 S.Event(TEXT("s25_last"));
 S.Lamp(S.Here(264,-404,367),8200,60,1300,.1f);S.In(6.5f,[&]{S.Lamp(S.Here(264,-404,367),8200,0,1300,2);});   // the floodlight on its mast beside the pad (HotelRoof.inl), cold and from behind: an edge along his sleeve and the rifle, which is black before a black sky
 S.Cut(Wide(S.Here(-190,150,40),S.Here(10,0,150),28).Hand(.3f));S.Wait(.45f);
 // Bursts that come further and further apart. A rifle and a shotgun; you can tell them from each other to the end.
 static const float Rifle[]={0,.13f,.26f,1.1f,1.23f,1.36f,1.49f,2.6f,2.73f,3.7f,3.83f,3.96f,5.1f,5.23f,6.3f,6.43f,6.56f,7.6f,7.73f,8.9f,9.03f,10.1f,10.23f,10.36f,11.5f,11.63f,13};
 static const float Pump_[]={.6f,1.8f,3.1f,4.4f,5.7f,7.1f,8.3f,9.5f,10.9f,12.3f};
 // Once the roof is dark the shots are the only light: each one shows the ring, and each time it is narrower.
 const auto Flash=[&](const FSpot& At_,float When){if(When<6.5f)return;S.In(When,[&]{S.Lamp(At_,3500,120,950,.02f);});S.In(When+.07f,[&]{S.Lamp(At_,3500,0,950,.06f);});};
 for(float At:Rifle){S.In(At,[&]{F.Fire();});Flash(S.Here(50,-70,165),At);}for(float At:Pump_){S.In(At,[&]{T.Fire();});Flash(S.Here(-60,75,165),At);}
 for(int32 i=0;i<6;i++){S.In(1.5f+2.1f*i,[&]{F.Turn(-100+float((i*53)%90)-45,.7f);});S.In(1.2f+2.1f*i,[&]{T.Turn(84+float((i*47)%90)-45,.7f);});}
 // The ring closes, and nine more come over the edges behind it. None of them ever gets there while we look.
 for(int32 i=0;i<24;i++)if(i%4!=1){const double X=Ring[i][0],Y=Ring[i][1]*.64,Far=FMath::Sqrt(X*X+Y*Y),Near=165+22*((i*5)%7)+(i==14||i==20?60:i==3?80:i==16?50:0);auto& Z=*Circle[i];S.In(3+.35f*float((i*7)%12),[&]{Z.Walk(S.Here(X*Near/Far,Y*Near/Far,0),24);});}
 for(int32 i=0;i<9;i++){const double A=.35+i*2*UE_PI/9,X=590*FMath::Cos(A),Y=372*FMath::Sin(A);const float Face=float(FMath::RadiansToDegrees(A))+180;auto& Z=S.Dead((i+2)%5,S.Here(X,Y,0,Face),EDo::Shuffle);Z.Show(false);const bool Busy=i==1||i==7;const double In_=Busy?.8:.55;S.In(Busy?10.f:4.5f,[&]{Z.Show();Z.Walk(S.Here(X*In_,Y*In_,0,Face),34);});}
 S.Wait(1.9f);
 // In legs: in one travel the look turns later than the camera rises, and they fall out of the picture. Everything is sharp, so that no drop near the lens becomes a ring.
 S.Move(3.2f,Wide(S.Here(-420,330,330),S.Here(0,0,125),28).At(16),EEase::In);
 S.In(4,[&]{S.Event(TEXT("neon_dim"));S.Grade(-.2f,.8f,1,5);});S.In(5.5f,[&]{S.Dim(S.Here(0,0,60),1400,0,2.5f,true);});S.In(8,[&]{S.Event(TEXT("neon_out"));});
 S.Wait(3.2f);S.Move(3.2f,Wide(S.Here(-560,400,910),S.Here(0,0,60),28).At(16),EEase::Linear);
 S.Wait(3.2f);S.Move(2.8f,Wide(S.Here(-480,330,1400),S.Here(0,0,30),26).At(16),EEase::Linear);
 S.Wait(2.8f);S.Move(2.8f,Wide(S.Here(-420,280,1645),S.Here(0,0,0),24).At(16),EEase::Out);S.Wait(2.8f);   // the pad in the middle, the two in its circle
 S.Wait(1.4f);                                                    // the roof is dark. Rain
 F.Fire();S.Wait(.09f);                                           // one more. And we will never know whose it was the last of
 S.Event(TEXT("s25_black"));S.Fade(1,.01f);S.Wait(3);
 S.Event(TEXT("title"));S.Wait(.1f);
}
