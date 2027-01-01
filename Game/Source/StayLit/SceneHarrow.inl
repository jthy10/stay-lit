// Harrow Street. Included by Scenes.cpp. s08 is also the worked example of how a scene is written: see Scenes.h.
using namespace Cine;

// s08, the phone. What changes: two men who hoped become two men who know where to go.
// One shot out of the player's eyes to Claire's first word, few cuts after it, and the longest look at the man who listens.
SCENE(SPhone,"booth_phone"){
 // The booth. The arrow of the mark points at the telephone on the wall.
 const FSpot Cradle=S.MarkOr(TEXT("booth_phone_receiver"),S.Here(50,10,142)),Map=S.MarkOr(TEXT("booth_map_sheet"),S.Here(40,-150,165)),Notice=S.MarkOr(TEXT("booth_notice"),S.Here(40,125,155)),Switch=S.MarkOr(TEXT("booth_lever_handle"),S.Here(48,-75,118));
 auto& F=S.Cast(Fields,S.Here(5,-15)); // the receiver hangs to the right of his right shoulder, so that the wrist stays straight
 auto& T=S.Cast(Tompkins,S.Here(-62,88,0,-35),EDo::Wait);
 auto& Phone=S.Borrow(TEXT("receiver"),TEXT("P_receiver"),Cradle).Receiver().Cord(S.MarkOr(TEXT("booth_phone_cord"),S.Here(50,-6,121)),TEXT("cord"));
 S.Line(Fields,Tompkins,1);S.Hands(.45f);S.Cold(false);
 S.Lit(Fields,-50,38,4900,.68f,1.1f,.3f);S.Lit(Tompkins,42,35,3900,1,1);S.Lamp(S.Here(-40,-20,228),3600,12,420);
 S.Loop(TEXT("StationRoom"),S.Here(-160,0,210),.5f,125); // the hall behind the glass: under the silences there is a room, not nothing
 S.Balance(4300);S.Lamp(S.Here(-245,70,185),8200,30,520);S.Lamp(S.Here(-245,-130,185),8200,22,480); // cold light of the dead hall through the glass, against the warm lamp
 F.Feel(EFeel::Worried,.7f).Breath(20).Look(Cradle);T.Feel(EFeel::Worried,.6f).Look(Cradle).Gun(EGun::Low,3);

 // ---- in his eyes. The hand comes up, closes on the receiver, lifts it.
 S.Eyes(F,1.1f);
 const FSpot Keys_=S.Here(60,-14,140);const auto Up=F.PickUp(Right,Phone,ECarry::Ear,2.4f,&Keys_); // eyes, back, arm, fingers; then it has weight; then it comes to his ear
 S.In(Up.Moves,[&]{S.Sound(TEXT("PhoneLift"),Cradle,.8f);});S.In(Up.Moves+.1f,[&]{S.Wire(TEXT("DialTone"),Phone,.65f);});
 S.Wait(Up.Contact-.1f);S.Speak(TEXT("s08_01"));S.Split(TEXT("s08_01"),TEXT("Dial tone"),2.5f);
 S.Wait(.45f);
 S.Out(2.8f,Waist(Fields).Round(98).Lens(35).Up(-6));     // round his left side, the receiver stays in the picture
 S.In(.9f,[&]{F.Reach(Left,S.Here(57,-32,124),.9f,EGrip::Flat);}); // the other hand low on the wall, the elbow bent: he holds himself up
 S.Wait(S.Long(TEXT("s08_01"))-.45f+.2f);
 F.Feel(EFeel::Joy,.6f,.3f).Look(Tompkins,.3f);
 T.Walk(S.Here(-38,66,0,-40),110);T.Look(Fields).Feel(EFeel::Worried);
 S.Say(TEXT("s08_02"),.15f);
 // Dialling. He knows the number by heart; his lips move before the words do.
 const FSpot Pad=S.MarkOr(TEXT("booth_phone_keys"),S.Here(50,2,128));const FVector Right_=S.Here(0,1).P-S.Here(0).P,Wall_=S.Here(-1).P-S.Here(0).P;
 F.Look(Pad).Feel(EFeel::Worried).Reach(Left,Pad,.45f,EGrip::Point);
 for(int32 i=0;i<4;i++){static const double Y[]={0,-1.7,1.7,0},Z[]={1.7,-1.7,0,-3.4};FSpot Key=Pad,Off=Pad;Key.P+=Right_*Y[i]+FVector(0,0,Z[i]);Off.P=Key.P+Wall_*1.6;S.In(.36f+.24f*i,[&]{F.Reach(Left,Off,.11f,EGrip::Point);});S.In(.47f+.24f*i,[&]{F.Reach(Left,Key,.09f,EGrip::Point);});} // off the last key, over the next, down on it
 for(int32 i=0;i<4;i++)S.In(.55f+.24f*i,[&]{S.Sound(TEXT("PhoneKey"),Cradle,.5f,1+.03f*(i%3));});
 S.In(.55f,[&]{S.Hush(TEXT("DialTone"));}); // the first key takes the tone away
 S.Wait(1.5f);F.Free(Left,1.1f).Lean(5,-2,1.6f);
 S.Move(5,Bust(Fields).Round(80));                        // we come closer as he prays
 S.Wire(TEXT("PhoneRing"),Phone,.5f);
 S.Say(TEXT("s08_03"),.55f);F.LookAway(-8,30).Feel(EFeel::Afraid,.7f);
 S.Wire(TEXT("PhoneRing"),Phone,.5f);S.Wait(1.3f);

 // ---- "...Hello?" Nobody moves. We stay on the one who hears it.
 S.Hush(TEXT("PhoneRing"));S.Speak(TEXT("s08_04"));S.In(.35f,[&]{F.LookAhead().Feel(EFeel::Relief,1,.8f).Breath(26,1.5f);S.Hands(.2f);});
 S.Wait(S.Long(TEXT("s08_04"))+.7f);
 F.Turn(-118,1.3f).Free(Left).Tears(.5f,6);               // his back to the wall, to be alone with her
 S.Say(TEXT("s08_05"),.1f);
 S.Cut(Tight(Fields).Round(28).Creep(1.2f));
 F.LookAway(12,14);S.Say(TEXT("s08_06"),.35f);
 F.LookAway(6,26).Feel(EFeel::Afraid);                   // only his head sinks: an arm would hide the face we came for
 S.Say(TEXT("s08_07"),.15f);
 S.In(.9f,[&]{F.Feel(EFeel::Relief,1,.7f).Look(Tompkins);});
 S.Speak(TEXT("s08_08"));S.Wait(1.7f); // in the pause after "She's right here": "Ruth and Danny too" comes at 2.1, the door at 5.9
 S.Cut(Wide(S.Here(-80,-20,161),Of(Tompkins,EPart::Eyes,-1.5,-3,-2),45).On(Tompkins).At(2.8f).Hand(.3f));T.Look(Fields).Feel(EFeel::Worried,.8f,.2f);S.In(.9f,[&]{T.Feel(EFeel::Relief,.75f,.5f);});S.In(4.6f,[&]{T.Feel(EFeel::Afraid,.7f,.9f);});   // alone in the picture: he hears the names of his own, and then what stands before the door
 S.Wait(S.Long(TEXT("s08_08"))-1.7f);
 T.Walk(S.Here(-42,60,0,-55),120);T.Gesture(EDo::Explain,2);
 S.Say(TEXT("s08_09"),.1f);
 F.Gesture(EDo::Listen,1.5f).Look(Tompkins);S.Speak(TEXT("s08_10"));
 S.In(.8f,[&]{T.Feel(EFeel::Relief,1,.6f).Tears(.6f,5).Look(Of(Fields,EPart::Chest));});
 S.In(1,[&]{F.LookAhead().LookAway(10,20);});              // he turns his eyes off Tompkins before the cut, or we would see the back of his head
 S.Wait(1.9f);S.Cut(Bust(Fields).Round(42).Flip());   // from the side of the receiver: his face, the thing at his ear, and behind him the one she means
 F.Feel(EFeel::Afraid,.9f,1.2f);
 S.Wait(S.Long(TEXT("s08_10"))-1.9f+.6f);

 // ---- Mia. The closest shot of the scene, and no cut until he has promised.
 S.Cut(Tight(Fields).Round(22).Loose(.9f).Creep(1.8f).Hand(.2f));
 S.In(.5f,[&]{F.Feel(EFeel::Warm,1,.8f).Tears(.9f,5).Look(S.Here(-160,-120,120));});
 S.Say(TEXT("s08_11"),.6f);
 S.Say(TEXT("s08_12"),.2f);S.Say(TEXT("s08_13"),.2f);
 F.Feel(EFeel::Warm,.9f);S.Say(TEXT("s08_14"),.35f);
 // The lights go, there and here.
 S.Dim(S.Here(0,0,230),600,.25f,.4f,true);S.Shake(.15f);F.Feel(EFeel::Worried,1,.4f);
 S.Say(TEXT("s08_15"),0);
 S.Wire(TEXT("PhoneDead"),Phone,1);S.Event(TEXT("phone_dead"));S.Wait(.7f); // somebody's receiver goes down, the line clicks, nothing; then the dial tone, the same as at the start. It goes on in his hand until he hangs up
 // He does not understand it at once. Then he calls her, and nobody answers. No line, no music: only what his face does.
 F.LookAhead().Feel(EFeel::Worried,1,.3f);S.In(.4f,[&]{F.LookAway(-22,2);});S.Wait(.5f); // in the silence, before the tone: he listens harder, his eyes go to the side
 S.Cut(Bust(Fields).Round(34).Hand(.35f).Creep(.8f));
 S.Say(TEXT("s08_16"),.55f);
 F.Feel(EFeel::Horror,.8f,.5f).Breath(8,.4f);S.Wait(1.1f);  // he holds his breath to hear better
 F.Carry(Right,ECarry::OffEar,.7f);S.Wait(.8f);            // it comes off his ear, no more than that
 F.Breath(16,2).Carry(Right,ECarry::Read,1.6f).Look(Of(Fields,EPart::RightHand)).Feel(EFeel::Grief,.9f,1.6f);T.Look(Of(Fields,EPart::Chest));
 S.Wait(2.5f);                                            // he looks at the dead thing in his hand

 // ---- what now. He hangs up as if it could break.
 S.Dim(S.Here(0,0,230),600,1,1.5f);S.Move(4.8f,Wide(S.Here(-24,-116,158),S.Here(-12,20,152),32).On(Of(Fields)).At(6.3f).Hand(.3f)); // along the wall: both faces, one behind the other
 F.Turn(-25,2.1f);T.Walk(S.Here(-34,42,0,-5),60);S.Wait(1.2f); // a step closer: the hand goes round to the far shoulder
 const auto Down=F.PutDown(Right,Phone,Cradle,3.9f,1.2f);S.Wait(Down.Contact);S.Hush(TEXT("PhoneDead"));S.Sound(TEXT("PhoneHang"),Cradle,.6f); // the hand stays on it: that is the picture to hold
 S.In(.25f,[&]{T.Touch(Left,Fields,EPart::Shoulder,1.1f).Look(Fields).Lean(8,0,1.1f);});S.Wait(1.7f);
 F.Feel(EFeel::Hard,.8f,1.8f);S.In(1.4f,[&]{T.Fingers(Left,EGrip::Rest);});S.In(2.1f,[&]{T.Fingers(Left,EGrip::Flat);}); // a small squeeze
 S.Say(TEXT("s08_17"),.9f);
 T.Free(Left,.9f).Lean(0,0,.9f);const float There=F.Walk(S.Here(4,-124,0,-12),110);F.Look(Map);
 // Measured on the printed sheet: where we are, and the ring round where they are. His finger looks for a road between them, and there is none.
 const FVector Along=S.Here(0,1).P-S.Here(0,0).P;auto Station=Map,Town=Map;Station.P+=Along*6.5;Station.P.Z-=3.6;Town.P+=Along*27.8;Town.P.Z+=29.7;
 S.In(There*.6f,[&]{F.Reach(Right,Station,.7f,EGrip::Point);});S.In(There*.6f+1.1f,[&]{F.Reach(Right,Town,1.5f,EGrip::Point).Look(Town);});const auto Front=S.Here(-85,-205,185);S.Lamp(Front,4600,15,330);
 S.Cut(Wide(S.Here(22,-272,160),Of(Fields,EPart::Eyes,8,0,-14),35).On(Fields).At(4).Hand(.3f)); // along the wall: his face, his finger and the map
 S.Say(TEXT("s08_18"),.1f);
 const float Over_=T.Walk(S.Here(10,112,0,10),130);T.Do(EDo::Stand).Look(Notice);auto Below=Notice;Below.P.Z-=15;S.In(Over_*.7f,[&]{T.Reach(Left,Below,.6f,EGrip::Point);});
 // Over his shoulder, so that we can read it ourselves; then his face as it dawns on him, and behind him the man who has to believe it.
 S.Lit(Tompkins,-42,30,4300,1.15f,1,.35f,.1f);S.Lamp(Front,4600,0,330);
 S.Cut(Wide(S.Here(-50,152,168),S.Here(56,119,153),55).On(Notice).At(4).Hand(.4f));S.Wait(1.7f); // he speaks only when we see his face
 S.Cut(Wide(S.Here(2,-8,158),S.Here(14,104,162),35).On(Of(Tompkins)).At(5.6f).Hand(.35f));S.Speak(TEXT("s08_19"));S.In(.8f,[&]{F.Free(Right).Look(Tompkins);});S.In(.6f,[&]{T.Free(Left,.8f);});S.In(1.1f,[&]{T.Turn(-38,1).Look(Fields,.4f);}); // from between them: he reads, then he turns round to the other one and to us
 S.Wait(S.Long(TEXT("s08_19"))+.1f);S.Lit(Fields,-50,38,4900,.55f,1,.3f,.1f);
 F.Free(Right).TurnTo(Tompkins,.9f).Look(Tompkins).Feel(EFeel::Doubt);
 S.Cut(Bust(Fields).Round(30));S.Say(TEXT("s08_20"),.2f);
 T.Free(Left).TurnTo(Fields,.7f).Look(Fields).Feel(EFeel::Hard);
 S.Cut(Bust(Tompkins).Round(26).Up(-10));S.Say(TEXT("s08_21"),.9f);
 // He almost smiles, goes to the switch, and we go home behind his eyes.
 F.Feel(EFeel::Wry,.7f,.8f);S.Cut(Bust(Fields).Round(35));S.Wait(1);
 const float Back_=F.Walk(S.MarkOr(TEXT("booth_lever"),S.Here(2,-70)),120);F.Look(Switch);
 S.Move(2.2f,Behind(Fields).Lens(35));S.Wait(FMath::Max(Back_,1.6f)-.3f);
 F.Reach(Right,Switch,.6f).Lean(9,0,.8f);S.Speak(TEXT("s08_22"));S.Wait(.7f);
 S.In(.05f,[&]{F.Reach(Right,Switch.Kind==FSpot::World?S.MarkOr(TEXT("booth_lever_down"),S.Here(46,-75,96)):Switch,.25f);S.Sound(TEXT("BreakerThrow"),Switch,1);S.Shake(.12f);S.Event(TEXT("line_on"));});
 S.Wait(.7f);F.Free(Right,.5f).Lean(0,0,.7f);
 S.Leave(Fields,S.Here(-95,-50,0,180));S.Leave(Tompkins,S.Here(-40,70,0,180));   // they turn to the door, and that is what the player sees first
 // Two steps away from the wall first: then the way back into his eyes is straight, over his shoulder, and not round him through the things on the wall.
 const float Off_=F.Walk(S.Here(-95,-50,0,180),115);F.LookAhead();T.Turn(180,1).LookAhead();S.Move(Off_+.2f,Behind(Fields).Lens(32));S.Wait(Off_+.35f);
 S.Into(1.7f);
}

// ================================================================ the rest of the station (writer A)
// A named place, moved a little in its own directions; while the map does not have it, the same from Else.
static FSpot HarrowAt(Cine::FScene& S,const TCHAR* Name,FSpot Else,double Ahead=0,double Right=0,double Up=0,float Yaw=0){
 if(S.Has(Name))return S.Mark(Name,Ahead,Right,Up,Yaw);
 Else.P+=FRotator(0,Else.Yaw,0).RotateVector(FVector(Ahead,Right,Up));Else.Yaw+=Yaw;if(Up!=0)Else.Id=1;return Else;
}

// s05, the platform. What changes: the way out is there and does not work, and something else works here.
SCENE(SPlatform,"platform"){
 // The arrow of the mark points at the doors of the dead train. The booth is to the right along the platform; the other track and its tunnel are behind to the left.
 const FSpot Pane=S.MarkOr(TEXT("platform_train_door"),S.Here(260,0,150,180)),Booth=S.MarkOr(TEXT("platform_booth_window"),S.Here(-60,-1500,170)),Far_=S.MarkOr(TEXT("platform_tracks"),S.Here(420,2300,-110,90));
 const FSpot Floor=S.Here(0);const auto AtDoor=[&](double Off,double R,double U,float Yaw=0){auto Q=HarrowAt(S,TEXT("platform_train_door"),Pane,Off,R,0,Yaw);Q.P.Z=Floor.P.Z+U;Q.Id=U!=0;return Q;}; // out from the door glass; its arrow points at the platform
 auto& F=S.Cast(Fields,S.Here(-40,-70,0,-14),EDo::Stand);auto& T=S.Cast(Tompkins,S.Here(-20,44),EDo::Stand);auto& M=S.Boss(Far_,EDo::Stand);M.Show(false);   // he walks his beat, upright, as he always did
 S.Line(Fields,Tompkins,-1);S.Hands(.4f);S.Lit(Fields,-44,38,4000,.55f,.6f,.14f);S.Lit(Tompkins,40,38,4000,1,.75f,.18f);
 F.Gun(EGun::Low,2).Breath(18).Dirt(.4f).Feel(EFeel::Worried,.6f).Look(Pane);T.Gun(EGun::Low,2).Breath(20).Dirt(.4f).Feel(EFeel::Relief,.7f).Look(Pane);
 S.Loop(TEXT("StationRoom"),S.Here(0,0,200),.7f,34);S.Loop(TEXT("LampBuzz"),S.Here(0,-300,330),.4f,34);
 S.Eyes(S.Leader==Tompkins?T:F,1);
 const float Go=T.Walk(AtDoor(50,0,0,180),130); // up to the glass
 S.Out(2.4f,Wide(S.Here(-250,120,168),S.Here(230,0,130),28).At(5.6f).On(Tompkins));
 S.Speak(TEXT("s05_01"));S.In(FMath::Max(.3f,Go-.4f),[&]{T.Gun(EGun::Away).Reach(Right,AtDoor(1,-27,150),.6f,EGrip::Flat).Lean(8);});
 S.Wait(FMath::Max(Go+.5f,2.6f));
 // Along the glass: his face comes to it, and hope goes out of it.
 S.Cut(Wide(AtDoor(27,92,152),Of(Tompkins,EPart::Eyes,0,0,-4),33).At(2.4f).On(Tompkins).Hand(.1f));T.Look(AtDoor(-200,60,150)).Feel(EFeel::Doubt,.9f,1.2f);S.Lit(Tompkins,46,20,4200,1,.75f,.18f,.2f);
 S.Wait(FMath::Max(1.6f,S.Long(TEXT("s05_01"))-FMath::Max(Go+.5f,2.6f)+.5f));
 // Fields has not looked at the train at all.
 F.TurnTo(Booth,.8f).Look(Booth);S.Cut(Waist(Fields).Round(40));S.In(.6f,[&]{F.Reach(Left,Of(Fields,EPart::Chest,46,-14,16),.5f,EGrip::Point);});
 S.Speak(TEXT("s05_02"));S.Wait(S.Long(TEXT("s05_02"))*.5f);
 S.Cut(Wide(Of(Fields,EPart::Head,24,30,6),Booth,40).At(5.6f).On(Booth));S.Wait(S.Long(TEXT("s05_02"))*.5f+.3f);F.Free(Left,.6f);
 // Steps on the ballast, while we still look at the warm window. Then a lamp in the tunnel goes out.
 S.Sound(TEXT("StepsBallast"),Far_,.9f);S.Dim(Far_,900,.15f,.2f,true);S.Wait(.3f);
 T.Free(Right,.4f).Lean(0).TurnTo(Far_,.8f).Look(Far_).Feel(EFeel::Afraid,.6f,.7f).Gun(EGun::Low,2);S.Wait(.6f);S.Cut(Wide(AtDoor(172,34,152),Of(Tompkins,EPart::Eyes,0,0,-7),34).At(2.4f).On(Tompkins).Hand(.4f));S.Wait(.8f);   // both look at the tunnel now, so we stand on that side
 S.Say(TEXT("s05_03"),.1f);
 M.Show();M.Walk(HarrowAt(S,TEXT("platform_tracks"),Far_,700),80);
 S.Lamp(HarrowAt(S,TEXT("platform_tracks"),Far_,950,0,200),9000,120,1300,.3f);           // light behind him, so that he is only a shape: a cap, shoulders, too tall
 S.Cut(Wide(S.Here(-160,-95,152),Of(TheBoss,EPart::Chest),85).At(8).Hand(.15f));S.Wait(1.4f);
 S.Spray(TEXT("spark"),Of(TheBoss,EPart::LeftHand),Of(TheBoss,EPart::Feet),1);S.Sound(TEXT("RailArc"),Of(TheBoss),.5f);S.Wait(1.9f);
 S.Lamp(HarrowAt(S,TEXT("platform_tracks"),Far_,950,0,200),9000,0,1300,.15f);M.Show(false);S.Wait(.5f);
 F.TurnTo(Far_,.6f).Look(Far_).Feel(EFeel::Hard,.9f);S.Cut(Wide(S.Here(-158,-138,150),Of(Fields,EPart::Eyes,0,0,-8),42).At(2.4f).On(Fields).Hand(.3f));S.Wait(.3f);S.Say(TEXT("s05_04"),.7f);
 F.Do(EDo::Ready,.6f).Gun(EGun::Up,2,.6f);T.Do(EDo::Ready,.7f).Gun(EGun::Up,2,.7f);
 S.Cut(Behind(S.Leader==Tompkins?Tompkins:Fields).Lens(32));S.Wait(.5f);S.Into(1.8f);
}

// s06, the Motorman. What changes: the station itself turns against them. Lights first, then the rail, then the man.
// He ends standing exactly on motorman_rise: the real one is put there in the same frame.
SCENE(SMotorman,"motorman_rise"){
 // The arrow of the mark points from the rails at the players.
 const FSpot Stand=S.MarkOr(TEXT("motorman_stand"),S.Here(1500,0,110,180));const auto Near=[&](double A,double R,double U=0,float Yaw=0){return HarrowAt(S,TEXT("motorman_stand"),Stand,A,R,U,Yaw);};
 const FSpot Horn=S.MarkOr(TEXT("platform_speaker"),Near(300,-250,330));
 auto& F=S.Cast(Fields,Near(0,-64),EDo::Stand);auto& T=S.Cast(Tompkins,Near(-24,62),EDo::Stand);auto& M=S.Boss(S.Here(-520),EDo::Stand);
 S.Line(Fields,Tompkins,-1);S.Hands(.5f);S.Lit(Fields,42,34,5200,.5f,.75f,.12f);S.Lit(Tompkins,-42,34,5200,1,.75f,.18f);
 F.Gun(EGun::Low,2).Breath(22).Dirt(.5f).Feel(EFeel::Worried).Look(Horn);T.Gun(EGun::Low,2).Breath(24).Dirt(.5f).Feel(EFeel::Worried).Look(Horn);
 S.Eyes(S.Leader==Tompkins?T:F,.9f);
 S.Sound(TEXT("PaCrackle"),Horn,.9f);S.From(TEXT("s06_01"),Horn);S.Speak(TEXT("s06_01"));
 S.Dim(S.Here(0),900,.05f,.3f,true);S.In(.8f,[&]{S.Dim(Near(700,0),700,.1f,.3f,true);});S.In(1.5f,[&]{S.Dim(Near(0,0),700,.3f,.4f,true);}); // the dark comes towards them, lamp by lamp
 S.Wait(.3f);S.Out(2.1f,Two(Fields,Tompkins).Round(120).Lens(32).Up(-20));
 S.In(1,[&]{F.Look(S.Here(-300,0,150));T.Look(S.Here(-300,0,150));});S.Wait(FMath::Max(2.1f,S.Long(TEXT("s06_01"))-.3f));
 // The rail. Something in it has woken up.
 S.Loop(TEXT("RailHum"),S.Here(0),.8f,14);S.Cut(Wide(S.Here(210,70,16),S.Here(-200,0,112),26).At(4).Hand(.2f));M.Do(EDo::Lurch,.1f);M.Walk(S.Here(-230),165);
 for(int32 i=0;i<5;i++)S.In(.18f+.21f*i,[&]{S.Spray(TEXT("spark"),S.Here(-260+110*i,60,6),S.Here(-200+110*i,60,70),.8f);S.Lamp(S.Here(-120,40,90),11000,i%2?9:45,900,.06f);S.Sound(TEXT("RailArc"),S.Here(-260+110*i,60,6),.7f,1+.05f*(i%3));});
 S.Wait(1.7f);
 // The clear look: cap, coat, and the current climbing him.
 S.Event(TEXT("s06_seen"));S.Lit(TheBoss,-48,36,7000,.2f,1,.14f,.2f);S.Lamp(S.Here(-120,40,90),11000,5,900,.1f);
 S.Cut(Wide(S.Here(116,55,80),S.Here(-230,0,195),30).At(3.5f).On(Of(TheBoss,EPart::Eyes)).Hand(.2f).Creep(6));M.Do(EDo::Weary,.1f).Lean(5,7,.1f).Look(S.Here(200,120,40));   // he stands there with heavy arms, and only the current in one hand moves
 for(int32 i=0;i<4;i++){S.In(.25f+.45f*i,[&]{M.Fingers(Right,EGrip::Fist);});S.In(.37f+.45f*i,[&]{M.Fingers(Right,EGrip::Open);});}
 S.Wait(.7f);
 S.Spray(TEXT("spark"),Of(TheBoss,EPart::Shoulder),Of(TheBoss,EPart::Head,0,0,60),1.4f);S.Sound(TEXT("RailArc"),Of(TheBoss),.9f);M.Look(Fields,.4f);S.Wait(1.5f);
 S.Cut(Bust(Tompkins).Round(26).Up(-8).Hand(1));M.Lean(0,0,.5f).Do(EDo::Lurch,.4f).Walk(S.Here(0),115);T.Feel(EFeel::Horror,.7f,.2f).Look(Of(TheBoss)).Do(EDo::Ready,.4f).Gun(EGun::Up,2,.4f);S.Say(TEXT("s06_02"),0);
 // Both of them and all of him in one picture, and home.
 M.Do(EDo::Claw,.3f);S.Spray(TEXT("spark"),Of(TheBoss,EPart::RightHand),S.Here(200,0,0),2);S.Shake(.4f,Of(TheBoss));
 F.Feel(EFeel::Hard,1,.2f).Look(Of(TheBoss)).Do(EDo::Ready,.4f).Gun(EGun::Up,2,.4f);S.Dim(Near(0,0),700,1,1);S.Dim(Near(700,0),700,1,1.2f);S.Dim(S.Here(0),900,1,1.4f);
 S.Cut(Bust(Fields).Round(28).Up(-8).Loose(1.15f).Hand(1));S.Speak(TEXT("s06_03"));S.Wait(FMath::Max(.9f,S.Long(TEXT("s06_03"))-.7f));   // his face while he says it; only then over the shoulder, on the way home
 S.Cut(Behind(S.Leader==Tompkins?Tompkins:Fields).Lens(28).Up(-10).Hand(1.1f));S.Wait(.45f);
 S.Leave(Fields,Near(0,-64));S.Leave(Tompkins,Near(-24,62));
 S.Into(1.6f);
}

// s07, the shotgun. What changes: for the first time today something is on their side. One shot, no cut: hand, locker, gun, home.
SCENE(SShotgun,"booth_locker"){
 // The arrow of the mark points at the locker. Whoever pressed Use opens it; Tompkins finds her in any case.
 const FSpot Handle=S.MarkOr(TEXT("booth_locker_handle"),S.Here(50,18,118)),Rack=S.MarkOr(TEXT("booth_locker_gun"),S.Here(62,-6,128)),Door=S.MarkOr(TEXT("booth_door_in"),S.Here(-260,60,0,180));
 const bool Him=S.Leader==Tompkins;                                                    // the one at the handle, and the one beside him
 auto& F=S.Cast(Fields,Him?S.Here(-8,-46,0,40):S.Here(20,-6),EDo::Stand);auto& T=S.Cast(Tompkins,Him?S.Here(20,-6):S.Here(-52,70,0,-35),EDo::Stand);FActing& L=Him?T:F;
 auto& Gun=S.Borrow(TEXT("shotgun"),TEXT("/Game/Night/Guns/View/SM_Carry3"),Rack);
 S.Line(Fields,Tompkins,1);S.Hands(.35f);S.Lit(Fields,-40,38,3300,.6f,.5f,.16f);S.Lit(Tompkins,40,38,3200,1,.75f,.2f);S.Lamp(S.Here(-60,0,228),3000,12,420);S.Balance(4300);
 F.Gun(EGun::Away).Breath(16).Dirt(.5f).Feel(EFeel::Weary,.6f).Look(Handle);T.Gun(EGun::Away).Breath(16).Dirt(.5f).Feel(EFeel::Weary,.6f).Look(Handle);
 S.Eyes(L,.9f);
 L.Reach(Right,Handle,.6f);S.Wait(.68f);S.Sound(TEXT("KeyTurn"),Handle,.8f);S.Wait(.3f);
 S.Out(2.6f,Wide(S.Here(-125,-4,158),S.Here(84,-2,140),24).At(4).On(Rack).Hand(.3f));   // straight back out of his head: he steps aside, and there they stand in the open locker
 S.Event(TEXT("locker_door"));S.Sound(TEXT("LockerOpen"),Handle,.8f);L.Reach(Right,S.Here(30,44,112),.8f);S.In(.55f,[&]{L.Free(Right,.5f);if(!Him)F.Walk(S.Here(-10,-46,0,40),85);});S.In(Him?.7f:1.2f,[&]{T.Walk(S.Here(23,21,0,-12),Him?60:95);});   // one to the left, one to the right of it
 S.Lamp(S.Here(42,-6,140),3000,.7f,220,.35f);T.Look(Rack).Feel(EFeel::Doubt,.4f);F.Look(Rack);                            // light falls out of the locker on both
 S.Wait(1.3f);T.Feel(EFeel::Joy,.8f,.7f);S.Speak(TEXT("s07_01"));
 S.In(S.Long(TEXT("s07_01"))*.45f,[&]{T.Reach(Left,Rack,.7f);});
 S.In(S.Long(TEXT("s07_01"))*.45f+.75f,[&]{Gun.Show(false);S.Sound(TEXT("ShotgunTake"),Rack,.8f);T.Free(Left,.1f).Gun(EGun::Low,3,.35f).Look(Of(Tompkins,EPart::RightHand,20),.1f);});
 S.Wait(S.Long(TEXT("s07_01"))+.35f);
 S.Move(3.2f,Wide(S.Here(-135,-8,162),S.Here(0,2,160),24).At(4).On(Tompkins).Hand(.3f));T.Walk(S.Here(-8,62,0,-84),60);F.Walk(S.Here(-12,-60,0,86),50);   // further back on the same line: two profiles, and the open locker between them
 S.Lamp(S.Here(-190,20,225),3100,26,620,1.5f);                                         // the room is not black when we get home
 F.Look(Tompkins).Feel(EFeel::Wry,.9f,.5f);S.Speak(TEXT("s07_02"));S.In(S.Long(TEXT("s07_02"))*.7f,[&]{T.Look(Fields).Feel(EFeel::Warm,1);});S.Wait(S.Long(TEXT("s07_02"))+.45f);
 T.Look(Of(Tompkins,EPart::RightHand,20),.1f);S.Speak(TEXT("s07_03"));
 S.Wait(S.Long(TEXT("s07_03"))+.3f);
 // There are two of them in there. He takes the other one, and the camera goes after him.
 T.Walk(S.Here(-22,68,0,-84),75);F.Walk(S.Here(21,-15,0,4),110);S.In(.5f,[&]{F.Look(Rack).Reach(Left,Rack,.6f);});S.In(1.2f,[&]{F.Free(Left,.1f).Gun(EGun::Low,3,.35f);S.Sound(TEXT("ShotgunTake"),Rack,.6f);});
 S.Wait(1.5f);S.Move(1.4f,Behind(L).Lens(32));
 // The other one is already looking at the door. Whoever plays racks it, and that is the full stop. He does not turn: the camera stands behind him.
 (Him?F:T).TurnTo(Door,1).Look(Door);F.Feel(EFeel::Hard,.8f);T.Feel(EFeel::Hard,.7f);
 S.Wait(.9f);S.Sound(TEXT("ShotgunRack"),Of(L,EPart::Chest),.9f);S.Wait(.35f);
 (Him?F:T).Gun(EGun::Up,3,.6f);S.Into(1.9f);   // his own stays low: raised, it lies across the way back into his eyes
}

// s09, the last train. What changes: nothing. They sit down for the first time, and it catches up with them.
// Four pictures. No hurry, no push; the light of the tunnel does the moving.
SCENE(SDeparture,"train_ride"){
 // The arrow of the mark points across the aisle from the bench by the window. It moves with the car.
 auto& F=S.Cast(Fields,S.MarkOr(TEXT("train_ride_a"),S.Here(0,-52)),EDo::Sit);auto& T=S.Cast(Tompkins,S.MarkOr(TEXT("train_ride_b"),S.Here(0,50)),EDo::Sit);
 S.Line(Fields,Tompkins,-1);S.Hands(.3f);S.Lit(Fields,40,46,3500,.5f,.45f,.16f);S.Lit(Tompkins,-40,46,3500,1,.75f,.18f);
 F.Do(EDo::Sit,.1f,.14f);T.Do(EDo::Sit,.1f,.14f,1);                                     // almost standing still: too tired to move their hands. Any faster and the take gets to where he lifts an arm
 F.Gun(EGun::Away).Breath(11,1.3f).Dirt(.6f).Feel(EFeel::Weary).LookAway(6,14);T.Gun(EGun::Away).Breath(12,1.5f).Dirt(.6f).Feel(EFeel::Weary).Look(S.Here(260,40,150));
 S.Loop(TEXT("TrainInside"),S.Here(0,0,100),.8f,48);
 // Lamps of the tunnel go by outside the glass behind them, slower and slower apart as the scene goes on.
 float At=.6f;for(int32 i=0;i<10;i++){for(int32 k=0;k<3;k++){S.In(At+.13f*k,[&]{S.Lamp(S.Here(-95,170-170*k,185),k==1?3900:3700,9,420,.15f);});S.In(At+.13f*k+.12f,[&]{S.Lamp(S.Here(-95,170-170*k,185),3700,0,420,.34f);});}S.In(At+.2f,[&]{S.Sound(TEXT("RailJoint"),S.Here(0,0,0),.35f,1-.02f*(i%3));});At+=1.7f+.09f*i;}
 S.Fade(1,0);S.Cut(Wide(S.Here(120,-420,150),S.Here(-10,20,104),30).At(5.6f).Hand(.2f).Creep(3));
 S.From(TEXT("s09_01"),S.Here(80,-200,225));S.Speak(TEXT("s09_01"));S.Fade(0,2);
 S.Wait(FMath::Max(2.5f,S.Long(TEXT("s09_01"))-2+1.4f));
 // Side by side, a seat between them. Nobody looks at anybody. From a little to the side: straight in front of them stands a pole of the car.
 S.Event(TEXT("s09_talk"));S.Cut(Wide(S.Here(205,64,118),S.Here(20,-5,106),42).At(4).On(Tompkins).Creep(1.6f).Hand(.2f));
 S.Wait(1.8f);T.LookAway(-4,20);S.In(1.6f,[&]{T.Feel(EFeel::Wry,.5f,1.2f);});
 S.Say(TEXT("s09_02"),1.5f);                                                            // he lets it stand in the room
 S.Cut(Bust(Fields).Round(30).Hand(.15f).Creep(1));F.Feel(EFeel::Grief,.35f,1.6f);S.Wait(1.3f);F.Look(S.Here(240,-90,112));
 S.Say(TEXT("s09_03"),2.2f);
 // The whole car, empty but for two. Tompkins puts his head back against the glass.
 T.Lean(-9,0,1.8f).Look(S.Here(120,60,215),.1f);F.Look(Tompkins,.1f);S.In(1.9f,[&]{F.LookAway(-10,20);});
 S.Cut(Wide(S.Here(96,-560,158),S.Here(0,30,100),26).At(8).Hand(.15f).Creep(-5));S.Wait(3.4f);
 S.Fade(1,2.4f);S.Wait(.4f);
}
