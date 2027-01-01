// Skybreak Relay. Included by Scenes.cpp. How a scene is written: Scenes.h; the worked example is s08 in SceneHarrow.inl.
using namespace Cine;

// s14, the relay in the snow. What changes: he was right, and then he was not. The hope and its end are one shot:
// the camera walks backwards in front of two men who are nearly happy, and behind them the snow begins to stand up.
// We see it before they do. When they turn round, the camera is already behind them, and goes in.
SCENE(SSkybreak,"skybreak_arrive"){
 // The arrow points from the hut over the stairs out on to the plateau. There a drift lies in the way, so they go 40 degrees to the left of it.
 // The dead lie behind them, where the two came from: seven metres off, seen between the two and beside them. Nearer, nobody would believe that the men do not feel them.
 constexpr float Bend=-40;const auto Way=[&](double Ahead,double Right,double Up=0,float Yaw=0){const double C=FMath::Cos(FMath::DegreesToRadians(Bend)),N=FMath::Sin(FMath::DegreesToRadians(Bend));return S.Here(Ahead*C-Right*N,Ahead*N+Right*C,Up,Yaw+Bend);};
 auto& F=S.Cast(Fields,S.Here(-20,-40));auto& T=S.Cast(Tompkins,S.Here(-90,45));
 constexpr double Lies[6][3]={{-190,40,-60},{-230,-45,60},{-330,110,-70},{-310,-110,70},{-110,-330,30},{-120,350,-90}};   // ahead, right, yaw
 FActing* D[6];FSpot Hill[6];
 for(int32 i=0;i<6;i++){Hill[i]=Way(Lies[i][0],Lies[i][1],0,float(Lies[i][2]));D[i]=&S.Dead(i,Hill[i],EDo::Lie);D[i]->Sink(95,0).Show(false);}                                    // under the snow, not on it: nothing is to be seen before it moves
 const FSpot First=Of(Extras,EPart::Head),Next=Of(Extras+1,EPart::Head);
 F.Gun(EGun::Low,5,0).Feel(EFeel::Hard,.5f).Breath(18);T.Gun(EGun::Low,5,0).Feel(EFeel::Worried,.5f).Breath(20);
 S.Cold();S.Balance(6000);S.Line(Fields,Tompkins,-1);S.Hands(0);S.Loop(TEXT("Wind"),S.Here(500,0,200),.5f,10);
 S.Lit(Fields,46,38,6200,.8f,.8f);S.Lit(Tompkins,46,38,6200,.8f,.8f);

 // ---- white, and nothing on it
 S.Bars(true);S.Cut(Wide(S.Here(568,-646,400),Way(230,20,110)).Lens(28).At(8).Hand(0).Creep(0));S.Fade(1,0);
 S.In(1,[&]{F.Walk(Way(450,-48),90);T.Walk(Way(425,58),90);});
 S.Fade(0,1.8f);S.Wait(3.4f);

 // ---- from here to their eyes there is no cut
 S.Hands(.3f);S.Cut(Wide(Way(700,5,152),Way(430,5,138)).Lens(35).At(4).Creep(2));   // it stands on their way and they come up to it; a camera that walked along was squeezed against the snow
 T.Look(Way(1800,500,200)).Feel(EFeel::Relief,.5f,2);F.Look(Way(1500,-300,150));
 S.Wait(2.6f);S.Loop(TEXT("Wind"),S.Here(500,0,200),.12f,14);           // the wind drops: he is right, it is quiet
 T.Look(Fields).Feel(EFeel::Relief,.9f,1);S.Speak(TEXT("s14_01"));const float Hopes=S.Long(TEXT("s14_01"));
 S.In(Hopes*.42f,[&]{D[0]->Show().Do(EDo::Rise,.3f,.7f).Sink(0,3);S.Spray(TEXT("snow"),Hill[0],First,.5f);});   // small, soft, behind them
 S.In(Hopes*.72f,[&]{D[1]->Show().Do(EDo::Rise,.3f,.75f).Sink(0,2.8f);S.Spray(TEXT("snow"),Hill[1],Next,.6f);});
 S.Wait(Hopes*.62f);S.Sound(TEXT("SnowCreak"),Hill[0],.8f);
 F.Feel(EFeel::Worried,1,.3f).Breath(8,.4f);S.In(.2f,[&]{F.LookAway(28,2);});  // he stops breathing first
 S.Wait(Hopes*.38f-.15f);S.Pull(Of(Extras,EPart::Chest),.8f);
 F.Look(First,.5f);S.Wait(.8f);
 S.Event(TEXT("s14_moves"));S.Say(TEXT("s14_02"),.25f);T.Feel(EFeel::Horror,1,.7f);
 for(int32 i=2;i<6;i++)S.In(.22f*(i-2),[&]{D[i]->Show().Do(EDo::Rise,.2f,1.1f).Sink(0,2);S.Spray(TEXT("snow"),Hill[i],Of(uint8(Extras+i),EPart::Head),1);S.Sound(TEXT("SnowCreak"),Hill[i],.7f,.9f+.05f*i);});
 F.Turn(180+Bend,1.2f).LookAhead();T.TurnTo(Hill[1],1.4f).Look(Next);S.Hands(.8f,1.5f);S.Wait(1);
 for(int32 i=0;i<2;i++){D[i]->Do(EDo::Shuffle,.6f).Look(i?Tompkins:Fields);D[i]->Walk(Way(i?-45:0,i?-50:50),38);}   // on their way while he says it, and still more than four metres off at the end
 T.Breath(34,1.4f);F.Breath(28,1.2f).Gun(EGun::Up,5,.6f);S.Say(TEXT("s14_03"),0);
 for(int32 i=2;i<6;i++){D[i]->Do(EDo::Shuffle,.6f).Look(i%2?Fields:Tompkins);D[i]->Walk(Way(Lies[i][0]+95,Lies[i][1]*.75),42);}
 S.Sound(TEXT("ZombieGroan0"),Hill[0],.9f);T.Turn(180+Bend,.6f).Gun(EGun::Up,5,.4f);S.Leave(Fields,Way(450,-48,0,180));S.Leave(Tompkins,Way(425,58,0,180));
 S.Move(1.2f,Behind(Fields).Lens(35));S.Wait(.7f);
 S.In(.43f,[&]{S.Fade(1,.12f);});                                           // the dead of a scene are gone when it ends; the wave brings its own. Nobody sees one vanish. It begins with the short dark of the way back and holds to the end: one dark, not two
 S.Into(1);
}

// s15, a voice. Hardly a scene: a handheld in the snow, one lit window far off, and we leave the eyes only while he answers.
SCENE(SRadio,"skybreak_radio"){
 // The arrow points over the handheld to the relay hut, whose window is the only warm light up here.
 const FSpot Lies=S.MarkOr(TEXT("skybreak_radio_set"),S.Here(54,10,84)),Hut=S.MarkOr(TEXT("hut_window_out"),S.Here(4200,0,250));
 const bool Other=S.Leader==Tompkins;                                        // he picks it up and holds it out for Fields to speak into
 auto& F=S.Cast(Fields,Other?S.Here(6,-80,0,40):S.Here(8,-12));auto& T=S.Cast(Tompkins,Other?S.Here(8,-12):S.Here(-40,96,0,-30));auto& Me=S.Who(Other?Tompkins:Fields);
 auto& Set=S.Borrow(TEXT("handset"),TEXT("/Game/Night/Sets/P_handheld"),Lies).Fits(FVector(7,1,4));
 S.Cold();S.Balance(6000);S.Line(Fields,Tompkins,1);S.Hands(.4f);S.Lit(Fields,-46,34,5600,.8f,.8f);S.Lit(Tompkins,44,34,5600,.7f,.8f);
 F.Gun(EGun::Low,5,0).Breath(24).Feel(EFeel::Worried,.6f).Look(Lies);T.Gun(EGun::Low,5,0).Breath(24).Feel(EFeel::Worried,.5f).Look(Lies);Me.Gun(EGun::Away,5,0);
 S.Sound(TEXT("Radio0"),Lies,.8f);S.Eyes(Me,.8f);
 Me.Lean(42,0,.6f).Reach(Right,Lies,.6f);S.Wait(.65f);Me.Take(Right,Set).Lean(0,0,.7f).Carry(Right,ECarry::Read,.7f);
 S.From(TEXT("s15_01"),Set);S.Speak(TEXT("s15_01"));const float Calls=S.Long(TEXT("s15_01"));
 S.In(Calls*.45f,[&]{F.Look(Hut);T.Look(Hut);});                             // "locked in the relay hut": and there it is
 S.Wait(Calls-.5f);
 S.Out(1.9f,Bust(Fields).Round(40).Lens(40));if(!Other)F.Carry(Right,ECarry::Mouth,.6f);else{T.TurnTo(Of(Fields),.8f).Reach(Right,S.Here(26,-50,148),.8f);F.Look(Set);}   // held out to him, at a place that stays
 S.Wait(.8f);F.Feel(EFeel::Hard,.8f);S.Sound(TEXT("RadioKey"),Set,.5f);S.Speak(TEXT("s15_02"));S.In(.8f,[&]{F.Look(Hut);});S.Wait(S.Long(TEXT("s15_02"))+.1f);
 S.From(TEXT("s15_03"),Set);S.Speak(TEXT("s15_03"));T.Look(Fields).Feel(EFeel::Wry,.6f);F.Feel(EFeel::Wry,.4f,.8f);
 S.Wait(S.Long(TEXT("s15_03"))*.4f);F.TurnTo(Hut,.8f).Look(Hut);T.TurnTo(Hut,.9f).Look(Hut);if(Other)T.Carry(Right,ECarry::Chest,.7f);
 S.Cut(Other?Wide(S.Here(-84,28,168),S.Here(300,10,160)).Lens(35):Behind(Me).Lens(35));    // a cut: a camera that swung round drew the edge of his face through the picture. Behind Tompkins there is Fields: a place of its own, past the other shoulder, that stays
 S.Wait(FMath::Max(1.f,S.Long(TEXT("s15_03"))*.6f-.4f));
 Me.Carry(Right,ECarry::Belt,.5f);S.In(.4f,[&]{Set.Show(false);Me.Free(Right,.3f).Gun(EGun::Low,5,.5f);});
 S.Into(1.7f);
}

// s16, the Operator. He does not come at them. He stands still in the falling snow and does what he always did: he listens, he finds, he sends.
SCENE(SOperator,"boss"){
 // The mark is where he stands, the arrow the way he looks: at them.
 const FSpot Post=S.MarkOr(TEXT("boss_watch"),S.Here(1100,-50,0,180)),Mate=S.MarkOr(TEXT("boss_watch_2"),S.Here(1120,70,0,180));
 const FSpot Face=Of(TheBoss,EPart::Head),Muzzle=Of(TheBoss,EPart::RightHand,45,0,4);
 auto& F=S.Cast(Fields,Post,EDo::Ready);auto& T=S.Cast(Tompkins,Mate,EDo::Ready);auto& B=S.Boss(S.Here(0),EDo::Stand);
 F.Gun(EGun::Low,5,0).Breath(24).Feel(EFeel::Worried,.7f).Look(Face);T.Gun(EGun::Low,5,0).Breath(26).Feel(EFeel::Worried,.8f).Look(Face);
 B.Gun(EGun::Low,5,0).Look(S.Here(300,-900,150));                            // half turned away: he is listening to something else
 S.Cold();S.Balance(6000);S.Line(Fields,TheBoss,1);S.Hands(.35f);S.Loop(TEXT("Wind"),S.Here(500,0,200),.45f,18);
 S.Lit(Fields,-44,34,5800,.8f,.8f);S.Lit(Tompkins,-44,34,5800,.8f,.8f);S.Lamp(S.Here(-160,60,300),6500,70,1100);

 S.Eyes(F,.8f);S.From(TEXT("s16_01"),Of(Fields,EPart::Chest));S.Speak(TEXT("s16_01"));const float Told=S.Long(TEXT("s16_01"));
 S.Wait(.5f);S.Out(2.2f,Over(Fields,TheBoss).Loose(3.6f).Up(-14).At(5.6f).Hand(.2f));S.Wait(FMath::Max(2.3f,Told*.5f-.5f));
 // ---- one look: a dark shape before the lit wall, one red point, and it comes round to us
 S.Cut(Wide(S.Here(330,-190,128),S.Here(0,0,158)).Lens(50).Creep(3).Hand(.15f));S.Event(TEXT("s16_seen"));S.Sound(TEXT("RadioHunt"),Face,.6f);
 S.Wait(.9f);B.Look(Fields,.6f);S.In(.7f,[&]{B.Gun(EGun::Up,5,.5f);});S.Wait(FMath::Max(1.5f,Told*.5f-.9f));
 // ---- it has found them. Both see it, and only one of them moves.
 // It comes over the snow behind them, between the two, and up onto his coat. There it ends, at the cloth.
 // Only with Red: until the beam is red and has its point (Cinema.cpp) the shot comes without it. Then it is the rifle they see.
 constexpr bool Red=false;S.Cut(Two(Fields,Tompkins).Lens(50).Loose(.85f).Hand(.3f));
 if(Red){S.Sound(TEXT("LaserOn"),Muzzle,.7f);constexpr int32 Steps=18;constexpr float Step=.032f;
 for(int32 i=0;i<Steps;i++){const double K=FMath::SmoothStep(0.,1.,double(i)/Steps);S.In(.1f+i*Step,[&]{S.Beam(Muzzle,S.Here(1500-382*K,20-60*K,20+99*K),Step);});}
 S.In(.1f+Steps*Step,[&]{S.Beam(Muzzle,Of(Fields,EPart::Chest,10,4,2),1.05f);});
 S.Wait(.8f);F.Look(Of(Fields,EPart::Chest,30,4,0),.25f);T.Look(Of(Fields,EPart::Chest)).Feel(EFeel::Horror,1,.2f);S.Wait(.55f);}
 else{S.Wait(.45f);T.Feel(EFeel::Horror,1,.2f);S.Wait(.5f);}
 T.TurnTo(Fields,.25f).Do(EDo::Shove,.12f);S.Wait(.3f);F.Run(S.Here(1080,-210,0,180));F.Lean(18,0,.3f);S.Hands(1.3f,.2f);S.Wait(.3f);
 B.Fire();S.Shake(.35f,Of(Tompkins,EPart::Chest));S.Spray(TEXT("snow"),S.Here(1130,-40,60),S.Here(1130,-40,200),1.4f);S.Wait(.12f);B.Fire();
 T.Do(EDo::Duck,.15f).Run(S.Here(1130,150,0,180));S.Wait(.4f);
 S.Lit(Tompkins,-22,6,6000,1.8f,.7f,.8f,.05f);                              // what the snow throws back: he is down on it
 S.Cut(Waist(Tompkins).Round(34).Hand(1.2f));T.Look(Fields).Feel(EFeel::Afraid,1,.2f).Breath(36,1.4f);S.Say(TEXT("s16_02"),0);
 F.Lean(0,0,.4f).Look(Face).Gun(EGun::Up,5,.4f);T.Do(EDo::Ready).Look(Face).Gun(EGun::Up,5,.4f);B.Look(Fields);
 S.Cut(Behind(Fields).Lens(35).Hand(1));S.Wait(.5f);
 S.Into(1.5f);
}

// s17, the deal. What changes: a man who has got used to dying alone decides to come back for strangers. It is Segal's scene.
// Out of the storm into the one warm room on the mountain. He is funny until they say "alive"; then he is quiet, and then he is theirs.
SCENE(SDeal,"hut"){
 // The arrow points over the table (70 to 150 ahead, -35 to 95 right) at the place where he stands. Door behind us, bunk on the left,
 // stove in the far right corner, radio on the wall behind him. The camera keeps to the right half, so nobody stands there: Fields in the
 // middle of the table, Tompkins to the left of him.
 const FSpot Top=S.MarkOr(TEXT("hut_table_sheet"),S.Here(110,30,79)),Host=S.Here(167,20,0,180),Front=S.Here(-271,-18),Beside=S.MarkOr(TEXT("hut_door_2"),S.Here(-318,72,0,-14)),
  Wood=S.MarkOr(TEXT("hut_door_wood"),S.Here(-228,-30,150,180)),Bulb=S.Here(110,30,196),Stove=S.Here(286,256,70),Sill=S.Here(-215,-30);
 const bool Other=S.Leader==Tompkins;auto& F=S.Cast(Fields,Other?Beside:Front);auto& T=S.Cast(Tompkins,Other?Front:Beside);auto& Me=S.Who(Other?Tompkins:Fields);
 auto& G=S.Cast(Segal,S.Here(-135,-46,0,176));
 auto& Mug=S.Prop(TEXT("/Game/Night/Sets/P_tin_mug"),S.Here(136,8,78)).Fits(FVector(6,0,4));auto& Cup=S.Prop(TEXT("/Game/Night/Sets/P_tin_mug"),S.Here(136,46,78)).Fits(FVector(6,0,4));
 auto& Roll=S.Borrow(TEXT("blueprint_roll"),TEXT("/Game/Night/Sets/P_blueprint_roll"),S.MarkOr(TEXT("hut_shelf"),S.Here(308,10,121))).Fits(FVector(6,0,3));
 auto& Sheet=S.Borrow(TEXT("blueprint"),TEXT("/Game/Night/Sets/P_blueprint"),Top);Sheet.Show(false);
 F.Gun(EGun::Low,5,0).Dirt(.6f).Breath(28,1.2f).Feel(EFeel::Worried,.6f).Look(Wood);T.Gun(EGun::Low,5,0).Dirt(.6f).Breath(30,1.2f).Feel(EFeel::Afraid,.4f).Look(Wood);Me.Gun(EGun::Away,5,0);
 G.Feel(EFeel::Doubt,.6f).Breath(16).Look(Of(Me));
 S.Line(Segal,Fields,-1);S.Hands(.3f);S.Cold();
 S.Lamp(Bulb,2700,38,560);S.Lit(Segal,44,36,2800,1,.7f);S.Lit(Fields,-44,34,2800,.95f,.6f);S.Lit(Tompkins,-40,34,2800,.9f,.6f);

 // ---- a fist on a door in a blizzard
 S.Eyes(Me,.8f);Me.Reach(Right,Wood,.5f,EGrip::Fist);S.Wait(.5f);
 S.Sound(TEXT("DoorPound"),Wood,.9f);S.Wait(.8f);
 Me.Free(Right,.5f);S.Wait(.7f);S.Sound(TEXT("DoorBolt"),Wood,1);S.Event(TEXT("hut_open"));S.Wait(.9f);   // warm light falls out on them, and a man in it
 S.Out(2.4f,Wide(S.Here(-370,-60,168),S.Here(-200,-30,148)).Lens(40));G.Look(Tompkins);S.In(.9f,[&]{G.Look(Fields).Feel(EFeel::Warm,1,.8f);});
 S.Wait(1.2f);S.Speak(TEXT("s17_01"));const float Glad=S.Long(TEXT("s17_01"));
 S.Wait(Glad*.55f);S.Cut(Two(Fields,Tompkins).Lens(40));T.Feel(EFeel::Wry,.7f,.5f).Look(Segal);F.Feel(EFeel::Relief,.6f,.6f).Look(Segal);
 S.Wait(Glad*.45f+.5f);

 // ---- inside. The door shuts and the wind is somebody else's business.
 S.Cold(false);S.Balance(4300);S.In(3.7f,[&]{S.Event(TEXT("hut_shut"));S.Sound(TEXT("DoorWood"),Wood,.9f);});S.Loop(TEXT("StoveFire"),Stove,.5f,95);
 // From the stove, over the table: the open door with the night in it, and three men coming at us out of it.
 S.Dim(Bulb,450,.1f,.2f);S.Lamp(Bulb,3200,0,560,.2f);S.Lamp(S.Here(70,-190,225),3200,9,560,.2f);S.Lamp(S.Here(10,284,165),8200,7,540,.2f);       // one warm lamp, and the cold of the night at the window, as in s08
 S.Lit(Segal,44,36,3600,1.5f,.6f,.2f,.2f);S.Lit(Fields,-44,36,3700,1.5f,.5f,.2f,.2f);S.Lit(Tompkins,-40,35,3600,1.5f,.7f,.3f,.2f);
 S.Cut(Wide(S.Here(222,190,165),S.Here(-60,-24,116)).Lens(24).At(5.6f).Hand(.15f));
 const float Side=G.Walk(S.Here(60,-76),125);S.In(Side-.4f,[&]{const float Past=G.Walk(S.Here(200,-70),125);S.In(Past-.4f,[&]{G.Walk(Host,110);});});G.LookAhead();   // round the end of the table
 const float Step=Me.Walk(Sill,120);auto& After=S.Who(Other?Fields:Tompkins);S.In(.9f,[&]{After.Walk(Sill,130);});
 S.In(Step-.4f,[&]{Me.Walk(Me.Id==Tompkins?S.Here(38,-42,0,16):S.Here(24,40,0,-6),110);});S.In(2.3f,[&]{After.Walk(After.Id==Tompkins?S.Here(38,-42,0,16):S.Here(24,40,0,-6),115);});F.Gun(EGun::Away,5,.6f);T.Gun(EGun::Away,5,.6f);F.Look(Segal);T.Look(Stove);
 S.Wait(4.6f);G.Lean(36,0,.55f).Sink(11,.55f).Reach(Right,Mug,.6f);S.Wait(.65f);G.Take(Right,Mug).Reach(Right,S.Here(107,-26,98),.8f);   // coffee, before names
 T.Lean(32,0,.7f).Reach(Right,S.Here(98,-28,98),.8f);S.Wait(.85f);T.Take(Right,Mug).Lean(0,0,.8f).Carry(Right,ECarry::Chest,.8f).Feel(EFeel::Relief,.8f).Look(Mug);G.Carry(Right,ECarry::Belt,.7f).Reach(Left,Cup,.7f);S.In(.75f,[&]{G.Take(Left,Cup).Lean(0,0,.8f).Sink(0,.8f).Carry(Left,ECarry::Chest,.8f);});   // the other cup is his: something to hold on to
 // Fields has no time for coffee.
 S.Cut(Bust(Fields).Round(28));F.Look(Segal).Feel(EFeel::Hard,.8f).Lean(6,0,.8f);S.Say(TEXT("s17_02"),.2f);
 S.Cut(Bust(Segal).Round(30).Creep(1.2f));G.Feel(EFeel::Warm,.3f,.6f);S.Wait(.6f);G.LookAway(-12,20).Feel(EFeel::Grief,.5f,1);S.Wait(.6f);
 G.Look(Fields);S.Say(TEXT("s17_03"),.35f);
 S.Cut(Bust(Tompkins).Round(26).Up(-8));T.Carry(Right,ECarry::Side,.7f).Feel(EFeel::Angry,.7f,.3f).Look(Segal);S.Say(TEXT("s17_04"),.1f);

 // ---- he decides. Nobody helps him with it, and we do not cut until he has.
 S.Cut(Wide(S.Here(40,104,154),Of(Segal,EPart::Head,0,0,0)).Lens(50).At(2.8f).Creep(1.6f).Hand(.15f));   // past Fields, his face is free

 G.Look(Tompkins).Feel(EFeel::Doubt,.8f,.6f);S.Wait(1.1f);G.Look(Fields);S.Wait(.9f);G.LookAway(8,26).Feel(EFeel::Grief,.4f,.8f).Carry(Left,ECarry::Mouth,.7f);S.Wait(1.3f);G.Carry(Left,ECarry::Chest,.6f);   // a swallow, to win a second
 G.Feel(EFeel::Hard,.8f,.7f).Look(Fields);S.Wait(.4f);
 S.In(S.Long(TEXT("s17_05"))*.42f,[&]{G.Free(Right,.4f).Gesture(EDo::Explain,3);});S.In(S.Long(TEXT("s17_05"))*.42f+3.1f,[&]{G.Carry(Right,ECarry::Belt,.7f);});
 S.Say(TEXT("s17_05"),.3f);
 S.Cut(Tight(Fields).Round(24));F.Feel(EFeel::Afraid,.6f,.6f);S.Say(TEXT("s17_06"),.7f);
 S.Cut(Bust(Segal).Round(28));G.Feel(EFeel::Warm,.7f,.8f);S.Wait(.3f);S.Event(TEXT("s17_promise"));S.Speak(TEXT("s17_07"));S.Wait(S.Long(TEXT("s17_07"))*.7f);
 S.Cut(Wide(S.Here(150,114,152),Of(Fields,EPart::Head,0,0,-8)).Lens(50).At(2.8f).Hand(.25f));F.Feel(EFeel::Relief,1,.8f).Breath(14,1.4f);G.Lean(16,0,.6f).Put(Cup,S.Here(138,66,79),.7f);S.In(1,[&]{G.Lean(0,0,.6f).Free(Left,.5f).Free(Right,.5f);});S.Wait(S.Long(TEXT("s17_07"))*.3f+1.2f);

 // ---- the blueprint. Paper over a table, a cup to hold it down, and three heads under one lamp.
 const float Fetch=G.Walk(S.Here(238,14,0,0),110);G.Look(Roll);S.Cut(Wide(S.Here(66,150,152),Of(Segal,EPart::Chest,0,0,20)).Lens(40).At(2.8f).Hand(.3f));S.Wait(Fetch*.6f);
 S.Speak(TEXT("s17_08"));G.Reach(Right,Roll,.6f);S.Wait(.65f);G.Take(Right,Roll);const float Back_=G.Walk(Host,110);G.Free(Right,.5f).Look(Top);S.Wait(Back_-.1f);
 G.Reach(Right,S.Here(136,4,82),.6f,EGrip::Rest).Reach(Left,S.Here(136,48,82),.6f,EGrip::Rest).Lean(32,0,.6f);S.Wait(.5f);
 S.Cut(Insert(Sheet,S.Here(50,0,196),96).Lens(40).At(4).Hand(.1f));
 S.Event(TEXT("s17_paper"));S.Sound(TEXT("PaperRoll"),Top,.8f);Roll.Show(false);Sheet.Show();
 F.Lean(9,0,.9f).Look(Sheet);T.Put(Mug,S.Here(92,-28,79),.3f).Lean(9,3,1).Look(Sheet).Free(Right,.5f);S.Sound(TEXT("MugSet"),Mug,.6f);
 S.Wait(.5f);S.Move(4.1f,Insert(Sheet.Off(-6,10,0),S.Here(78,10,215),42).Lens(42).At(3.4f).Hand(.1f));S.Wait(2.1f);  // slowly along the lines somebody loved
 S.In(.7f,[&]{G.Lean(10,0,.7f).Free(Left,.5f).Free(Right,.5f);});S.Say(TEXT("s17_09"),.2f);
 S.Cut(Wide(S.Here(40,104,154),Of(Segal,EPart::Head,0,0,-2)).Lens(42).At(2.8f).Hand(.25f));G.Look(Tompkins).Feel(EFeel::Wry,.5f);S.In(.3f,[&]{G.Gesture(EDo::Explain,3.4f);});S.Speak(TEXT("s17_10"));const float Fella=S.Long(TEXT("s17_10"));
 S.Wait(Fella*.62f);S.Cut(Wide(S.Here(202,108,152),S.Here(28,17,155)).Lens(35).At(3.4f).Hand(.25f));T.Look(Fields).Feel(EFeel::Joy,.6f,.8f);F.Look(Segal).Feel(EFeel::Doubt,.8f,.4f);S.Wait(Fella*.38f+.2f);
 S.Say(TEXT("s17_11"),.15f);
 G.Feel(EFeel::Hard,.6f).Look(Sheet).Lean(54,0,.8f).Sink(8,.8f);F.Lean(0,0,.8f);T.Lean(0,0,.8f);S.Speak(TEXT("s17_12"));const float Three=S.Long(TEXT("s17_12"));
 S.Cut(Waist(Segal).Round(34).Lens(40));S.Wait(Three*.36f);
 S.Cut(Insert(Sheet,S.Here(56,2,172),66).Lens(60).Hand(.15f));             // one finger, three times
 constexpr double Taps[3][2]={{-8,-14},{-6,3},{-9,18}};
 for(int32 i=0;i<3;i++){G.Reach(Right,Sheet.Off(Taps[i][0],Taps[i][1],1),.28f,EGrip::Point);S.In(.3f,[&]{S.Sound(TEXT("Tap"),Sheet,.5f);});S.Wait(Three*.2f);}
 S.Wait(Three*.04f+.3f);G.Lean(10,0,.9f).Sink(0,.8f).Free(Right,.6f);
 S.Cut(Wide(S.Here(112,96,152),Of(Tompkins,EPart::Head,0,0,-3)).Lens(45).At(2.8f).Hand(.25f));T.Look(Fields).Feel(EFeel::Joy,.5f);S.Say(TEXT("s17_13"),.2f);
 S.Cut(Bust(Fields).Round(30));F.Look(Sheet).Feel(EFeel::Wry,.5f,.6f);S.In(.3f,[&]{F.Look(Tompkins);});S.Say(TEXT("s17_14"),.5f);

 // ---- a hand, and what it means
 F.Lean(0,0,.7f);T.Lean(0,0,.7f);G.Lean(0,0,.6f).Free(Right,.5f);
 // Over the table and over the paper, from the side: one on the left, one on the right, the hands in the middle.
 F.Walk(S.Here(52,38,0,-2),90);T.Walk(S.Here(-30,-48,0,12),80);F.Look(Segal);T.Look(Segal);G.Look(Fields);
 S.Cut(Wide(S.Here(112,226,148),S.Here(106,30,140)).Lens(28).At(4));S.Wait(1.1f);
 // Both hands go to one place in the room: a hand that follows a hand that follows it never comes to rest.
 const auto Clasp=[&](double Up,float Quick){G.Reach(Right,S.Here(107,30,Up),Quick);F.Reach(Right,S.Here(107,30,Up),Quick);};
 F.Lean(15,0,.5f);G.Lean(25,0,.5f);Clasp(108,.5f);S.In(.6f,[&]{Clasp(103,.16f);});S.In(.8f,[&]{Clasp(110,.18f);});S.In(1.02f,[&]{Clasp(105,.18f);});S.In(1.25f,[&]{Clasp(108,.25f);});
 G.Look(Fields).Feel(EFeel::Warm,.9f);F.Feel(EFeel::Warm,.7f);
 S.Wait(1.5f);S.Cut(Wide(S.Here(58,112,154),Of(Segal,EPart::Head,0,0,0)).Lens(42).At(2.8f).Hand(.25f));S.Speak(TEXT("s17_15"));S.Wait(S.Long(TEXT("s17_15"))*.6f);
 S.Cut(Tight(Fields).Round(26));S.Wait(S.Long(TEXT("s17_15"))*.4f+.8f);       // he does not say thank you. It is all there.
 // ---- and out into it again
 F.Lean(0,0,.6f).Free(Right,.5f);G.Lean(0,0,.6f).Free(Right,.5f);F.Walk(S.Here(-70,-20,0,180),115);T.Walk(S.Here(-110,-95,0,180),115);F.LookAhead();T.LookAhead();F.Gun(EGun::Low,5,.7f);T.Gun(EGun::Low,5,.7f);
 S.Wait(1);S.Cut(Behind(Fields).Lens(35));S.Wait(.65f);S.Event(TEXT("hut_open"));S.Sound(TEXT("DoorWood"),Wood,.8f);
 S.Into(1.9f);
}

// s18, the ride. Two men too tired to look at each other, side by side, facing a black window. What changes: they allow themselves to think of the door opening.
// One long shot, one close one, and a light that is not the train's.
SCENE(SRide,"train_ride"){
 // The arrow points across the aisle from the bench. The mark rides with the car. The pane they look at is a little to the right, the door
 // two metres to the left, on Fields' side: he goes first and nobody crosses. The aisle is about 75 ahead.
 const FSpot Pane=S.MarkOr(TEXT("train_window"),S.Here(222,90,150,180)),Room=S.Here(0,0,220);
 auto& F=S.Cast(Fields,S.MarkOr(TEXT("train_ride_a"),S.Here(0,-52)),EDo::Sit);auto& T=S.Cast(Tompkins,S.MarkOr(TEXT("train_ride_b"),S.Here(0,50)),EDo::Sit);
 F.Gun(EGun::Away,5,0).Dirt(.8f).Breath(13).Feel(EFeel::Weary).Look(Pane);T.Gun(EGun::Away,5,0).Dirt(.8f).Breath(13).Feel(EFeel::Weary).LookAway(6,30);
 S.Line(Fields,Tompkins,-1);S.Hands(.3f);S.Cold(false);S.Balance(4500);S.Loop(TEXT("TrainInside"),S.Here(0),.6f,40);
 S.Lit(Fields,40,38,4300,.6f,.4f,.12f);S.Lit(Tompkins,40,38,4300,.6f,.4f,.12f);
 S.Bars(true);S.Cut(Wide(S.Here(140,75,117),S.Here(0,7,106)).Lens(28).At(4).Creep(1.4f));S.Fade(1,0);S.Fade(0,1.6f);   // from the aisle: farther back a partition of the car stands in front of the lens
 for(const float At:{1.1f,2.9f,3.3f,6.1f}){S.In(At,[&]{S.Dim(Room,600,.45f,.06f);});S.In(At+.2f,[&]{S.Dim(Room,600,1,.12f);});}   // the current comes and goes
 S.Wait(2.6f);T.Look(Pane);S.Wait(1.2f);                                     // four seconds of nothing. It is the first rest they have had.
 S.Event(TEXT("s18_talk"));T.Glance(Fields,1.2f);S.Say(TEXT("s18_01"),1.5f);
 S.Cut(Tight(Fields).Round(26).Creep(1).Hand(.2f));F.LookAway(-6,16).Feel(EFeel::Grief,.35f,1.5f);S.Wait(1.1f);
 F.Feel(EFeel::Warm,.6f,1).Tears(.35f,4);S.Say(TEXT("s18_02"),1.2f);
 S.Cut(Bust(Tompkins).Round(28).Creep(1));T.Look(Fields).Feel(EFeel::Warm,.9f,.6f);S.Wait(.5f);S.In(.1f,[&]{T.Feel(EFeel::Joy,.5f,.5f);});
 S.Speak(TEXT("s18_03"));S.Wait(S.Long(TEXT("s18_03"))+.4f);T.Look(Pane).Feel(EFeel::Worried,.4f,2);

 // ---- the city. It comes in at the window and lies on their faces: it is burning.
 S.Lamp(Pane,2200,.1f,600,.1f);S.Lamp(Pane,2200,34,600,2.6f);S.Lit(Fields,18,14,2200,1,.4f,.1f,2.6f);S.Lit(Tompkins,18,14,2200,1,.4f,.1f,2.6f);
 S.Cut(Wide(S.Here(140,22,122),S.Here(0,0,108)).Lens(30).At(2.8f).Creep(1.4f));F.Look(Pane).Feel(EFeel::Hard,.7f,2.4f);T.Look(Pane);S.Wait(2.6f);
 S.Sound(TEXT("TrainBrake"),S.Here(0),.7f);S.Lamp(Pane,2200,0,600,1.4f);
 F.Do(EDo::Stand,1.1f);S.In(.4f,[&]{T.Do(EDo::Stand,1.1f);});S.Wait(.45f);
 S.Cut(Wide(S.Here(72,170,152),Of(Fields,EPart::Chest,0,0,10)).Lens(35).At(2.8f).Hand(.3f));S.Wait(.85f);     // down the length of the car, before his head leaves the picture; then after them
 const float There=F.Walk(S.MarkOr(TEXT("train_exit"),S.Here(146,-250,0,0)),115);S.In(.6f,[&]{T.Walk(S.MarkOr(TEXT("train_exit_2"),S.Here(92,-186,0,-25)),115);T.LookAhead();});F.LookAhead();
 F.Gun(EGun::Low,5,.8f);T.Gun(EGun::Low,5,.8f);
 S.Wait(FMath::Max(There-.3f,1.9f));
 S.Cut(Wide(S.Here(60,-300,165),S.Here(190,-245,150)).Lens(35));S.Wait(1);   // past his other shoulder: on this side stands Tompkins
 S.Sound(TEXT("TrainDoors"),Of(Fields,EPart::Chest,120),.9f);S.Event(TEXT("train_open"));F.Gun(EGun::Up,5,.6f);T.Gun(EGun::Up,5,.6f);
 S.Into(1.9f);
}
