// Pinewood. Included by Scenes.cpp. How a scene is written: Scenes.h; the worked example is s08 in SceneHarrow.inl.
using namespace Cine;

// s10, Pinewood seen for the first time. What changes: a man with a plan and a man who has met plans before walk into the same smoke.
// Wide and still first: the mountain, and two people who are small on it. Then ash in a palm, the plan, and their eyes.
SCENE(SPinewood,"pinewood_arrive"){
 // The arrow points from the porch of the stop up into the camp.
 const FSpot Camp=S.MarkOr(TEXT("camp_1"),S.Here(3200,0,200));
 auto& F=S.Cast(Fields,S.Here(-60,-40));auto& T=S.Cast(Tompkins,S.Here(-190,70));
 F.Gun(EGun::Low,3,0).Dirt(.4f);T.Gun(EGun::Low,3,0).Dirt(.4f);
 F.Feel(EFeel::Hard,.4f).Breath(18);T.Feel(EFeel::Weary,.6f).Breath(20);
 S.Line(Fields,Tompkins,-1);S.Hands(0);S.Loop(TEXT("WindPines"),S.Here(600,0,300),.6f,24);
 S.Lit(Fields,48,34,2600,.8f);S.Lit(Tompkins,48,34,2600,.8f);        // the only light up here is what still burns

 // ---- the mountain. Nobody speaks; the ash comes down on all of it.
 S.Bars(true);S.Cut(Wide(S.Here(260,-220,640),Camp).Lens(28).At(8).Hand(0).Creep(0));S.Fade(1,0);   // over the open ground in front of the porch: from behind the stop one sees its roof and nothing else
 S.In(1.4f,[&]{F.Walk(S.Here(330,-45),125);T.Walk(S.Here(285,75),118);F.Look(Camp,.1f);T.Look(Camp,.1f);});
 S.Sound(TEXT("TrainRumble"),S.Here(-900,0,-300),.35f);                  // the train is leaving without them
 S.Fade(0,1.6f);S.Wait(.6f);
 S.Move(4.6f,Wide(S.Here(40,-230,190),S.Here(700,230,150)).Lens(28).At(8).Hand(0));   // down out of the sky, to the height of the men
 S.Wait(4.3f);

 // ---- a palm held out. He takes it for snow, and then he smells it.
 S.Hands(.35f);S.Cut(Waist(Tompkins).Round(34).Lens(40).Follow());
 T.Reach(Left,Of(Tompkins,EPart::Chest,46,-14,-4),.8f,EGrip::Flat).Palm(Left,FVector(1,0,0),FVector(0,0,1));T.Look(Of(Tompkins,EPart::LeftHand));
 S.Spray(TEXT("ash"),Of(Tompkins,EPart::LeftHand,0,0,40),Of(Tompkins,EPart::LeftHand),.4f);
 S.Wait(1.5f);T.Fingers(Left,EGrip::Pinch);S.Wait(.6f);
 T.Look(Camp).Feel(EFeel::Doubt,.8f);S.In(.5f,[&]{T.Free(Left,.8f);});
 S.Say(TEXT("s10_01"),.35f);

 // ---- the plan. He looks at the hill and not at his friend.
 S.Cut(Bust(Fields).Round(32));F.Feel(EFeel::Hard,.7f).Look(Camp);
 S.In(.5f,[&]{F.Gesture(EDo::Explain,2.4f);});S.In(1.4f,[&]{F.Glance(Tompkins,1.1f);});
 S.Speak(TEXT("s10_02"));S.Wait(S.Long(TEXT("s10_02"))-1.2f);T.Look(Fields,.4f).Feel(EFeel::Wry,.6f);S.Wait(.7f);
 S.Cut(Bust(Tompkins).Round(26));  // the one who listens
 S.Wait(.5f);const float Ahead=F.Walk(S.Here(560,-30),135);F.LookAhead();
 S.Wait(.9f);T.LookAway(10,14);S.Say(TEXT("s10_03"),.5f);              // said to nobody: Fields is already up the road

 // ---- and up after him
 T.Walk(S.Here(470,70),150);T.LookAhead();
 S.Cut(Behind(Fields).Lens(35));S.Wait(FMath::Clamp(Ahead-2.6f,1.2f,2.2f));
 F.Gun(EGun::Up,3,.6f);T.Gun(EGun::Up,3,.7f);
 S.Into(1.9f);
}

// s11, the Foreman. Short: hear him, see how big he is, see the key, go. The man who needs the key looks at it before we do.
SCENE(SForeman,"boss"){
 // The arrow is the way he comes, and he ends on the mark. The two stand 10 m in front of him, facing him.
 const FSpot Post=S.MarkOr(TEXT("boss_watch"),S.Here(1000,-60,0,180)),Mate=S.MarkOr(TEXT("boss_watch_2"),S.Here(985,85,0,180));
 const FSpot Neck=Of(TheBoss,EPart::Chest,14,0,-6),Face=Of(TheBoss,EPart::Head);
 auto& F=S.Cast(Fields,Post,EDo::Ready);auto& T=S.Cast(Tompkins,Mate,EDo::Ready);
 auto& B=S.Boss(S.Here(-460),EDo::Lurch);
 S.Prop(TEXT("/Game/Night/Sets/P_arsenal_key"),Neck);                                       // it hangs on him until somebody takes it
 F.Gun(EGun::Up,3,0).Feel(EFeel::Worried,.8f).Breath(26).Look(Face);
 T.Gun(EGun::Up,3,0).Feel(EFeel::Afraid,.7f).Breath(28).Look(Face);
 S.Line(Fields,TheBoss,1);S.Hands(.7f);S.Loop(TEXT("FireBig"),Of(TheBoss,EPart::Chest),.7f,18);
 S.Lamp(Of(TheBoss,EPart::Chest,60),1900,60,900);S.Lit(Fields,-40,20,2100,.9f);S.Lit(Tompkins,-40,20,2100,.9f);
 const auto Step=[&](float Much){S.Sound(TEXT("MotorStep0"),Of(TheBoss,EPart::Feet),1);S.Shake(Much,Of(TheBoss,EPart::Feet));S.Spray(TEXT("ember"),Of(TheBoss,EPart::Feet),Of(TheBoss,EPart::Chest),.6f);};

 // ---- we hear him first
 S.Eyes(F,.9f);B.Walk(S.Here(-120),105);Step(.14f);S.Wait(.8f);Step(.18f);
 // ---- how big: their shoulders, and what stands between the trees
 S.Out(2.1f,Over(Fields,TheBoss).Up(-45).Loose(5.2f).At(5.6f));S.Event(TEXT("s11_seen"));
 S.Wait(1);Step(.2f);S.In(1,[&]{Step(.22f);});
 S.Say(TEXT("s11_01"),.2f);
 // ---- the clear look, from below, and the thing he wears
 F.Look(Of(TheBoss,EPart::Chest)).Feel(EFeel::Hard);
 const float Sees=FMath::Min(1.1f,S.Long(TEXT("s11_02"))*.45f);
 S.Cut(Bust(Fields).Round(24).Hand(.5f));S.Speak(TEXT("s11_02"));S.Wait(Sees);
 S.Cut(Insert(Neck,Of(TheBoss,EPart::Chest,220,-50,-30),46).Lens(70).Hand(.4f));S.Wait(1.2f);
 S.Move(1.7f,Bust(TheBoss).Round(18).Up(-60).Lens(40));                   // up from the key to his face
 S.Wait(FMath::Max(1.4f,S.Long(TEXT("s11_02"))-Sees-1.2f));
 B.Lean(-9,0,.5f).Feel(EFeel::Angry);S.Sound(TEXT("BossIn5"),Of(TheBoss,EPart::Mouth),1);S.Shake(.45f,Face);S.Spray(TEXT("ember"),Of(TheBoss,EPart::Mouth),Of(TheBoss,EPart::Mouth,100),1);
 S.Wait(.9f);
 S.Cut(Bust(Tompkins).Round(28).Up(-8));T.Feel(EFeel::Wry,.8f,.4f);
 S.Say(TEXT("s11_03"),.1f);S.Sound(TEXT("Pump0"),Of(Tompkins,EPart::RightHand),.9f);
 // ---- and back, with him coming on
 B.Lean(6,0,.6f).Walk(S.Here(0),150);F.Look(Face);
 S.Cut(Behind(Fields).Lens(35).Hand(.8f));S.Wait(.7f);
 S.Into(1.6f);
}

// s12, the key. One shot. A hand goes into the ash, and we come out of the head to find the other one standing over us.
// Whoever pressed Use takes it. Fields says it is hot either way: if it was Tompkins, he drops it into Fields' palm.
SCENE(SKey,"key"){
 // The arrow points at the key, which lies just in front of the feet.
 const FSpot Lies=S.MarkOr(TEXT("key_thing"),S.Here(60,0,4)),Door=S.MarkOr(TEXT("arsenal_door"),S.Here(1690,-1510));
 const bool Other=S.Leader==Tompkins;const uint8 Low=Other?Tompkins:Fields,High=Other?Fields:Tompkins;
 S.Cast(Low,S.Here(16),EDo::Kneel);S.Cast(High,S.Here(-150,150,0,-50),EDo::Weary);
 auto& F=S.Who(Fields);auto& T=S.Who(Tompkins);auto& Kneels=S.Who(Low);auto& Stands=S.Who(High);
 auto& Key=S.Borrow(TEXT("key"),TEXT("/Game/Night/Sets/P_arsenal_key"),Lies).Fits(FVector(9,2,2));
 S.Line(Low,High,-1);S.Hands(.35f);
 F.Dirt(.7f).Breath(30,1.3f).Feel(EFeel::Weary,.8f).Look(Lies);T.Dirt(.7f).Breath(28).Feel(EFeel::Weary).Look(Lies);
 Kneels.Gun(EGun::Away,3,0);Stands.Gun(EGun::Low,3,0);
 S.Lamp(S.Here(95,-20,14),1900,16,260);S.Lit(Low,32,-10,2000,.7f,.5f);S.Lit(High,-36,24,2300,.7f);  // coals light a face from below

 S.Eyes(Kneels,1.1f);
 Kneels.Lean(48,0,.75f).Sink(6,.7f).Reach(Right,Lies,.75f,EGrip::Pinch);S.Wait(.8f);
 S.Spray(TEXT("ash"),Lies,S.Here(52,8,60),.6f);S.Sound(TEXT("KeyTake"),Lies,.8f);Kneels.Take(Right,Key);S.Event(TEXT("key_taken"));S.Wait(.2f);
 Kneels.Lean(0,0,1).Sink(0,.9f).Carry(Right,ECarry::Read,.9f).Look(Key);
 S.Out(2.6f,Waist(Low).Round(62).Lens(35).Up(-12));                       // low over the coals, the key stays in the picture
 if(Other){                                                               // he holds it up, and Fields puts his palm under it
  F.Walk(S.Here(22,75,0,-90),110);F.Look(Key);S.Wait(.6f);T.Reach(Right,S.Here(22,34,114),.7f,EGrip::Pinch);S.Wait(.7f);   // up to where a standing man can take it
  F.Gun(EGun::Away,3,.3f).Lean(24,0,.5f).Reach(Left,S.Here(22,35,102),.5f,EGrip::Flat).Palm(Left,FVector(0,-1,0),FVector(0,0,1));S.Wait(.55f);F.Take(Left,Key,.15f).Lean(0,0,.9f).Carry(Left,ECarry::Read,.8f);T.Free(Right,.5f);
 }
 S.In(.1f,[&]{S.Sound(TEXT("Sizzle"),Key,.6f);F.Feel(EFeel::Angry,.6f,.2f);});
 S.Wait(Other?.35f:.7f);S.Say(TEXT("s12_01"),.2f);
 if(!Other){S.In(.1f,[&]{F.Reach(Left,Key,.5f,EGrip::Flat);});            // from one hand to the other
  T.Walk(S.Here(0,78,0,-72),110);T.Look(Fields);S.Wait(1);}
 // A hand under his arm. He comes up, and the picture with him.
 Kneels.Do(EDo::Stand,1.1f).Free(Left,.8f).Look(Of(High)).Feel(EFeel::Wry,.5f);Stands.Touch(Other?Right:Left,Low,EPart::Shoulder,.6f);
 S.Move(1.5f,Two(Low,High).Lens(35));
 S.Wait(1);S.Speak(TEXT("s12_02"));
 S.In(.7f,[&]{Stands.Free(Other?Right:Left,.6f);T.Look(Door,.5f);});S.In(1,[&]{F.Look(Door,.4f).Carry(Other?Left:Right,ECarry::Side,.8f);});
 S.Wait(S.Long(TEXT("s12_02")));
 Kneels.TurnTo(Door,.9f);Stands.Walk(S.Here(210,-50,0,-42),130);Stands.LookAhead();     // he goes ahead, and there is the way
 S.Wait(.6f);S.Move(1.5f,Behind(Low).Lens(35));S.Wait(1.1f);
 S.Into(1.7f);
}

// s13, the arsenal. What changes: for half a minute they have everything they came for. Then he reads the note, and it was never here.
// The rifles are seen in their faces first. The note is heard over the empty pad. Nobody makes a speech about it.
SCENE(SArsenal,"arsenal"){
 // The arrow points at the wall of rifles, 1.5 m away. The door is behind us and to the left, the bench with the note on the right wall, and
 // over it the window with the pad outside.
 const FSpot Rack=S.MarkOr(TEXT("arsenal_rack"),S.Here(146,0,138)),Second=S.MarkOr(TEXT("arsenal_rack_2"),S.Here(146,50,138)),Bench=S.Here(2,204,0,90),
  Paper=S.MarkOr(TEXT("arsenal_note_paper"),S.Here(-2,264,96,-90)),Pad=S.MarkOr(TEXT("arsenal_pad"),S.Here(-60,1110,40)),Glass=S.MarkOr(TEXT("arsenal_window"),S.Here(0,296,156,90)),
  Front=S.Here(-360,-140),Beside=S.MarkOr(TEXT("arsenal_door_2"),S.Here(-420,-5,0,-20)),Lock=S.MarkOr(TEXT("arsenal_door_lock"),S.Here(-320,-152,106,180)),Sill=S.Here(-310,-100);
 const bool Other=S.Leader==Tompkins;                                       // the one who pressed Use has the key in his hand
 auto& F=S.Cast(Fields,Other?Beside:Front);auto& T=S.Cast(Tompkins,Other?Front:Beside);auto& Me=S.Who(Other?Tompkins:Fields);
 auto& Key=S.Prop(TEXT("/Game/Night/Sets/P_arsenal_key"),Lock).Fits(FVector(9,2,2));auto& Note=S.Borrow(TEXT("note"),TEXT("/Game/Night/Sets/P_note"),Paper).Fits(FVector(10,2,2));
 F.Gun(EGun::Low,3,0).Dirt(.7f).Feel(EFeel::Hard,.4f).Look(Lock);T.Gun(EGun::Low,3,0).Dirt(.7f).Feel(EFeel::Doubt,.5f).Look(Lock);
 Me.Gun(EGun::Away,3,0).Take(Right,Key,0);
 S.Line(Fields,Tompkins,-1);S.Hands(.35f);S.Balance(4400);S.Dim(S.Here(0,0,220),420,0,0);
 S.Lit(Fields,48,36,3300);S.Lit(Tompkins,-46,36,3300,.9f);

 // ---- a hand, the key, the lock
 S.Eyes(Me,.9f);Me.Reach(Right,Lock,.7f,EGrip::Pinch);S.Wait(.8f);
 S.Sound(TEXT("KeyTurn"),Lock,.9f);S.Wait(.6f);S.Sound(TEXT("DoorBolt"),Lock,1);S.Event(TEXT("arsenal_open"));Key.Show(false);
 Me.Lean(14,0,.4f).Reach(Left,Lock,.4f,EGrip::Flat).Free(Right,.6f);S.Wait(.5f);
 // ---- in the dark, from among the rifles. The door opens a picture of two men; then the lamps catch.
 S.Bars(true);S.Cut(Wide(S.Here(128,34,148),S.Here(-290,-94,152)).Lens(35).At(2.8f).Hand(.2f));
 S.Sound(TEXT("DoorHeavy"),Lock,.9f);
 Me.Lean(0,0,.4f).Free(Left);const float In_=Me.Walk(Sill,110);auto& After=S.Who(Other?Fields:Tompkins);const float Mate=After.Walk(S.Here(-385,-92),110);F.Look(Rack);T.Look(Rack);   // one after the other, a door is a door
 S.In(In_-.4f,[&]{Me.Walk(Me.Id==Tompkins?S.Here(-96,-96):S.Here(-100,-10),105);});S.In(FMath::Max(Mate,In_)-.2f,[&]{After.Walk(After.Id==Tompkins?S.Here(-96,-96):S.Here(-100,-10),115);});
 S.Wait(1.3f);S.Sound(TEXT("Breaker"),S.Here(-296,-10,140),.7f);S.Dim(S.Here(0,0,220),420,1,1.1f,true);
 S.In(.7f,[&]{T.Feel(EFeel::Doubt,.35f,.5f);F.Feel(EFeel::Relief,.4f,.8f);});
 S.Wait(2.6f);
 S.Cut(Wide(S.Here(-190,-180,162),Rack).Lens(28).At(4));S.Wait(.25f);
 const float Near=T.Walk(S.Here(84,-12),120),Rumor=S.Long(TEXT("s13_01"));   // he goes to them as to an altar
 S.Move(3.4f,Wide(S.Here(-60,-146,152),S.Here(140,-6,142)).Lens(35).At(4));
 S.Say(TEXT("s13_01"),.1f);S.Wait(FMath::Max(.2f,Near-Rumor-.2f));
 T.Gun(EGun::Away,3,.3f).Reach(Right,Rack,.6f);S.Wait(.7f);
 S.Event(TEXT("arsenal_rifle"));S.Sound(TEXT("GunTake"),Rack,.9f);T.Free(Right,.4f).Gun(EGun::Low,5,.4f).Feel(EFeel::Wry,.35f,.8f);S.Wait(.5f);
 T.Turn(180,1.1f).Look(Fields);
 S.Cut(Bust(Fields).Round(30));F.Look(Tompkins).Feel(EFeel::Warm,.6f);S.Speak(TEXT("s13_02"));
 S.In(S.Long(TEXT("s13_02"))*.5f,[&]{F.Look(S.Here(40,-220,50),.4f);});  // he is already looking at the boxes
 S.Wait(S.Long(TEXT("s13_02"))-.1f);

 // ---- the note. He stops in the middle of a step.
 const float To=F.Walk(Bench,120);F.Gun(EGun::Away,3,.5f);S.Cut(Wide(S.Here(-60,-110,150),S.Here(84,-12,145)).Lens(28).At(2.8f).Hand(.25f));T.Look(Of(Tompkins,EPart::RightHand,10)).Feel(EFeel::Wry,.4f,.4f);S.Wait(1.3f);   // the man with the rifle; the other one is already on his way
 S.Cut(Wide(S.Here(-150,64,150),Of(Fields,EPart::Chest,0,0,12)).Lens(35).At(2.8f).Hand(.3f));
 S.Wait(FMath::Max(.3f,To*.7f-1.3f));F.Look(Paper).Feel(EFeel::Doubt,.7f,.5f);S.Wait(To*.3f+.5f);
 F.Lean(10,0,.5f).Reach(Right,Paper,.55f,EGrip::Pinch);S.Wait(.6f);S.Sound(TEXT("PaperOpen"),Paper,.7f);F.Take(Right,Note).Lean(0,0,.6f).Carry(Right,ECarry::Read,.8f).Look(Of(Fields,EPart::Chest,75,8,12)).Turn(165,1.1f);
 S.Wait(1.1f);S.In(1.6f,[&]{T.Look(Fields).Feel(EFeel::Relief,.35f,1);});
 const float Reads=S.Long(TEXT("s13_03"));S.Event(TEXT("s13_note"));S.Speak(TEXT("s13_03"));S.Split(TEXT("s13_03"),TEXT("It's twenty below"),Reads*.53f);
 S.Move(3.6f,Bust(Fields).Round(38));S.In(1.5f,[&]{F.Feel(EFeel::Worried,.8f,1.5f);});
 S.Wait(Reads*.26f);
 // What the note is about: a ring on the ground, a windsock, nothing. The longest look in the scene, and his voice over it.
 S.Cut(Wide(Glass,Pad).Lens(78).At(5.6f).Hand(.15f).Creep(1));S.Loop(TEXT("WindPines"),Pad,.5f,Reads*.42f);
 S.Wait(Reads*.38f);
 S.Cut(Waist(Fields).Round(24).Lens(50).Creep(1.4f).Hand(.2f));                      // "Nothing dead walks in that cold." He wants it to be so.
 S.In(Reads*.2f,[&]{F.Look(S.Here(-90,330,158)).Feel(EFeel::Doubt,.7f,1.2f);});
 S.Wait(Reads*.36f+1);                                                      // and he goes on looking out
 S.Cut(Waist(Tompkins).Round(28));T.Feel(EFeel::Weary,.9f,.7f).LookAway(-14,20).Do(EDo::Weary,.8f);
 S.Wait(.5f);S.Say(TEXT("s13_04"),.5f);

 // ---- what they choose to believe
 F.Carry(Right,ECarry::Chest,.8f).TurnTo(Tompkins,1).Look(Tompkins);
 S.Cut(Over(Tompkins,Fields).Lens(50));S.Say(TEXT("s13_05"),.35f);
 S.Cut(Tight(Tompkins).Round(26));T.Look(Fields).Feel(EFeel::Worried,.7f);S.Say(TEXT("s13_06"),0);
 S.Wait(.9f);                                                               // the question stands in the room
 S.Cut(Wide(S.Here(-150,-60,152),Of(Fields,EPart::Chest,0,0,12)).Lens(38).At(2.8f).Hand(.3f));F.Put(Note,Paper).Free(Right,.4f);
 const float There=F.Walk(S.Here(84,68),130);T.Walk(S.Here(82,-24,0,180),60);F.Look(Second).Feel(EFeel::Hard,1,.7f);S.Wait(There-.2f);
 F.Reach(Right,Second,.45f);S.Wait(.5f);S.Event(TEXT("arsenal_rifle_2"));S.Sound(TEXT("GunTake"),Second,.9f);
 F.Free(Right,.3f).Gun(EGun::Low,5,.35f);S.Wait(.45f);
 F.Turn(180,1).Look(Tompkins);S.Wait(.5f);S.Say(TEXT("s13_07"),.05f);S.Sound(TEXT("MagInRifle"),Of(Fields,EPart::RightHand),1);
 // ---- out of the door they came in by, with something in their hands
 F.LookAhead();T.LookAhead();
 F.Walk(S.Here(-60,0,0,-150),115);T.Walk(S.Here(-20,-100,0,-168),110);S.Leave(Fields,S.Here(-60,0,0,-150));S.Leave(Tompkins,S.Here(-20,-100,0,-168));                // and the door is what they see
 S.Wait(.5f);S.Cut(Behind(Fields).Lens(35));S.Wait(1);F.Gun(EGun::Up,5,.5f);T.Gun(EGun::Up,5,.6f);
 S.Into(1.8f);
}
