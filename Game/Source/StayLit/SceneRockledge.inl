// Rockledge. Included by Scenes.cpp. How a scene is written: Scenes.h; why it looks like this: Tools-local/CINEMA.md.
using namespace Cine;

// A named place, moved a little in its own directions; while the map does not have it, the same from Else.
static FSpot RidgeAt(Cine::FScene& S,const TCHAR* Name,FSpot Else,double Ahead=0,double Right=0,double Up=0,float Yaw=0){
 if(S.Has(Name))return S.Mark(Name,Ahead,Right,Up,Yaw);
 Else.P+=FRotator(0,Else.Yaw,0).RotateVector(FVector(Ahead,Right,Up));Else.Yaw+=Yaw;if(Up!=0)Else.Id=1;return Else;
}

// s01, the pub. What changes: two friends on holiday become two men who have to cross a dying city on foot.
// Three parts. The first is warm and slow, and what is coming only passes behind them. The second starts with one hand on the glass.
// The third is one shot without a cut, from the two of them into the player's eyes.
// The camera stays on the bar's side of them until they turn round: Tompkins on the left of the picture, Fields on the right.
SCENE(SLastCall,"pub"){
 // The arrow of the mark points over the bar. The window and the street door are in the wall behind the two; the television hangs at the right end of the bar.
 // The numbers here are those of StorySetsPub.inl: stools at 72, counter from 108 to 174, barman at 210, window at -400.
 const FSpot Window=S.MarkOr(TEXT("pub_window"),S.Here(-400,35,138,180)),Door=S.MarkOr(TEXT("pub_door"),S.Here(-290,475,0,180)),Tv=S.MarkOr(TEXT("pub_tv_screen"),S.Here(271,281,243,136)),Knob=S.MarkOr(TEXT("pub_door_handle"),S.Here(-386,483,104));
 const FSpot Street=S.MarkOr(TEXT("pub_street_victim"),S.Here(-1220,-35)),Back=S.MarkOr(TEXT("pub_back"),S.Here(230,425,0,0)),HomeA=S.MarkOr(TEXT("pub_glass_a"),S.Here(123,-43,110)),HomeB=S.MarkOr(TEXT("pub_glass_b"),S.Here(124,67,110));
 const FSpot TableA=S.MarkOr(TEXT("pub_table_a"),S.Here(-255,-55,0,180)),TableB=S.MarkOr(TEXT("pub_table_b"),S.Here(-80,265,0,180));
 // From the pane into the room, and to the right of someone who looks out. Without a height: on the floor. Negative: out on the pavement.
 const auto In_=[&](double Into,double Side,double Up=0,float Yaw=0){auto Q=RidgeAt(S,TEXT("pub_window"),Window,-Into,Side,0,Yaw);Q.P.Z=S.Here(0).P.Z+Up;Q.Id=Up!=0;return Q;};

 auto& F=S.Cast(Fields,S.MarkOr(TEXT("pub_stool_a"),S.Here(72,-55)),EDo::Stool);
 auto& T=S.Cast(Tompkins,S.MarkOr(TEXT("pub_stool_b"),S.Here(72,55)),EDo::Stool);
 auto& B=S.Cast(Barman,S.MarkOr(TEXT("pub_barman"),S.Here(210,0,0,180)),EDo::Stand);
 auto& P1=S.Cast(PatronA,RidgeAt(S,TEXT("pub_table_b"),TableB,-62,-23,.1,20),EDo::Sit); // a height of their own for all who sit: the search for the floor finds the seat of the chair
 auto& P2=S.Cast(PatronB,RidgeAt(S,TEXT("pub_table_a"),TableA,-22,62,.1,-70),EDo::Sit);  // by the window
 auto& P3=S.Cast(PatronC,RidgeAt(S,TEXT("pub_table_a"),TableA,-11,-65,.1,80),EDo::Sit);  // across from her
 auto& GlassA=S.Borrow(TEXT("glass_a"),TEXT("/Game/Night/Sets/P_pub_pint"),HomeA);auto& GlassB=S.Borrow(TEXT("glass_b"),TEXT("/Game/Night/Sets/P_pub_pint_half"),HomeB);
 // Outside. A man in the rain with his collar up; one who runs; the one under the lamp, and who lies there; four who come to the glass.
 auto& Late=S.Passer(5,In_(-170,330,0,90),EDo::Stand);auto& Runs=S.Passer(6,In_(-260,-420,0,-90),EDo::Stand);auto& Eats=S.Dead(3,Street,EDo::Feed);auto& Lies=S.Passer(2,RidgeAt(S,TEXT("pub_street_victim"),Street,48,0,0,90),EDo::Lie);
 auto& Z1=S.Dead(1,In_(-270,205,0,180),EDo::Lurch);auto& Z2=S.Dead(7,In_(-320,190,0,180),EDo::Lurch);auto& Z3=S.Dead(9,In_(-470,-150,0,180),EDo::Lurch);auto& Z4=S.Dead(0,In_(-480,20,0,180),EDo::Lurch);
 for(FActing* Z:{&Z1,&Z2,&Z3,&Z4,&Runs})Z->Show(false);
 Lies.Feel(EFeel::Calm);

 S.Line(Fields,Tompkins,-1);S.Hands(.15f);S.Cold(false);S.Balance(4200);
 S.Lamp(In_(-120,-40,250),8000,4,900,.1f);                                             // the street is cold, and a little of it comes in through the glass
 // Fields is paler and burns out first: he gets little more than half of what Tompkins gets.
 S.Lit(Fields,48,40,3000,.6f,.45f,.16f);S.Lit(Tompkins,-46,36,2900,1,.75f,.2f);S.Lit(Barman,40,40,2900,.8f);
 F.Do(EDo::Stool,.1f,.85f,2.3f);                                                        // the same take as his friend, at another place in it: two men and not one twice
 F.Gun(EGun::Away).Feel(EFeel::Calm).Breath(12).Look(S.Here(214,-30,146));T.Gun(EGun::Away).Feel(EFeel::Weary,.4f).Breath(12).Look(GlassB);B.Look(S.Here(150,40,112));
 F.Reach(Right,GlassA,.1f);T.Reach(Left,GlassB,.1f);P1.Look(PatronC);P2.Look(PatronC);P3.Look(PatronB);

 // ---- the street. Rain, a lit window, two backs at a bar. Somebody hurries home.
 S.Fade(1,0);S.Rain(.5f);S.Loop(TEXT("RainStreet"),In_(-880,-230,165),1,11);S.Loop(TEXT("PubSong"),S.MarkOr(TEXT("pub_jukebox"),S.Here(198,515,120)),.55f,150);S.Loop(TEXT("PubRoom"),S.Here(-120,60,130),.5f,62);
 S.Cut(Wide(RidgeAt(S,TEXT("pub_front"),S.Here(-1280,265),0,0,165),Window,30).At(5).Hand(0).Creep(9));
 S.In(1.6f,[&]{Late.Walk(In_(-170,-420,0,90),185);Late.Look(In_(-60,-300,40));});
 S.In(3,[&]{S.Sound(TEXT("SirenFar"),In_(-9000,-3000,300),.45f);});
 S.Fade(0,3);S.Wait(4.6f);

 // ---- in from the rain. One long shot from the drops on the pane, past the tables, round to the end of the bar.
 Late.Show(false);S.Rain(0);S.Loop(TEXT("RainWindow"),Window,.6f,75);
 S.Cut(Wide(In_(36,-60,150),S.Here(72,0,128),32).At(2.8f).On(Window).Hand(.1f));S.Wait(.9f);
 S.Pull(Tompkins,1.4f);
 S.Move(9.5f,Wide(S.Here(114,184,141),Of(Tompkins,EPart::Head,0,-14,-8),36).At(3.2f).On(Tompkins));
 S.In(1.4f,[&]{P1.Gesture(EDo::Laugh,2.5f);});S.In(2.2f,[&]{B.Walk(S.MarkOr(TEXT("pub_barman_b"),S.Here(210,-120,0,180)),75);});
 S.Wait(5.4f);
 T.LookAhead().Feel(EFeel::Wry,.7f);S.Speak(TEXT("s01_01"));
 S.In(1.3f,[&]{T.Glance(Window,1.6f).Gesture(EDo::Talk,2.4f);});S.In(2.2f,[&]{F.Feel(EFeel::Warm,.7f,1);});
 S.Wait(FMath::Max(S.Long(TEXT("s01_01"))+.45f,4.2f));                                 // not before the camera has arrived
 S.Cut(Wide(S.Here(176,14,141),Of(Fields,EPart::Eyes,0,0,-10),40).At(2.8f).On(Fields).Hand(.15f).Creep(1.5f));F.Look(S.Here(190,-34,126)).Feel(EFeel::Warm,.8f);   // over his glass, not into it: whoever leans on a bar and looks straight down shows us his crown
 S.In(.32f*S.Long(TEXT("s01_02")),[&]{F.Look(S.Here(190,-10,136));});S.In(.62f*S.Long(TEXT("s01_02")),[&]{F.Look(Tompkins,.15f).Feel(EFeel::Wry,.8f,.3f);});   // the pool to his glass, the book to nobody, the rest to him
 S.Say(TEXT("s01_02"),.25f);
 S.Cut(Wide(S.Here(186,34,141),Of(Tompkins,EPart::Eyes,0,0,-10),36).At(2.8f).On(Tompkins).Hand(.15f).Creep(1.5f));T.Look(Fields,.2f).Feel(EFeel::Hard,.3f);
 S.Say(TEXT("s01_03"),.1f);
 T.Look(GlassB).Take(Left,GlassB);T.Carry(Left,ECarry::Mouth,.8f).Feel(EFeel::Warm,.6f);S.In(.2f,[&]{T.Look(Fields,.05f);});S.Wait(1.5f);   // over the rim at his friend: with his eyes on the glass his head would follow it down

 // ---- the last ordinary minute. From behind the bar: them, the room, the wet window. What runs past out there, nobody sees.
 S.Cut(Wide(S.Here(240,4,150),S.Here(60,0,124),29).At(4).On(Fields).Hand(.1f).Creep(1.2f));
 // Both glasses get a place in the room and not one before the chest: whoever leans would tip it out.
 const FSpot HoldA=S.Here(105,-34,126),HoldB=S.Here(104,36,126);
 F.Take(Right,GlassA);F.Reach(Right,HoldA,.6f);F.Look(Tompkins);T.Reach(Left,HoldB,.8f);T.Look(Fields,.2f);
 // The two hands next to each other meet half way; one drinks, the other watches him do it. Nothing is said.
 S.In(.8f,[&]{F.Reach(Right,S.Here(104,-5,134),.55f).Feel(EFeel::Joy,.5f);T.Reach(Left,S.Here(104,5,134),.5f).Feel(EFeel::Joy,.5f);});S.In(1.35f,[&]{S.Sound(TEXT("GlassClink"),S.Here(104,0,138),.6f);});
 S.In(1.8f,[&]{F.Reach(Right,HoldA,.7f);T.Carry(Left,ECarry::Mouth,.7f);});S.In(3.1f,[&]{T.Reach(Left,HoldB,.7f);T.Look(S.Here(190,30,130));});
 S.In(2.1f,[&]{Runs.Show();Runs.Run(In_(-260,460,0,-90));});
 S.In(3.4f,[&]{S.Sound(TEXT("SirenPass"),In_(-700,0,120),.5f);S.Lamp(In_(-420,0,160),16000,60,900,.25f);});
 S.In(4,[&]{S.Lamp(In_(-420,0,160),16000,0,900,.4f);});S.In(4.4f,[&]{S.Lamp(In_(-420,0,160),16000,55,900,.2f);});S.In(4.9f,[&]{S.Lamp(In_(-420,0,160),16000,0,900,.7f);});
 S.From(TEXT("s01_04"),Tv);S.Wait(4.6f);
 S.Speak(TEXT("s01_04"));
 FSpot Stands=HomeA;Stands.P.Z+=8;                                                     // his hand is round the middle of it, its mark is the foot: the fingers stay there until it stands
 S.In(.9f,[&]{F.Reach(Right,Stands,.45f).Look(HomeA);});S.In(1.4f,[&]{F.Put(GlassA,HomeA,.05f).Feel(EFeel::Calm,1,1.2f);S.Sound(TEXT("GlassSet"),HomeA,.6f);});S.In(1.6f,[&]{F.Fingers(Right,EGrip::Open);});S.In(1.78f,[&]{F.Free(Right,.7f);});S.In(1.5f,[&]{F.Look(Tv,.3f);});
 S.Wait(2.5f);                                                                         // his head is up again before we go close
 Runs.Show(false);S.Cut(Wide(S.Here(186,-20,141),Of(Fields,EPart::Eyes,0,0,-1),38).At(2).On(Fields).Hand(.12f).Creep(2.2f));S.Lit(Fields,48,40,3000,.32f,.35f,.12f,.05f);F.Look(Tv,.2f).Feel(EFeel::Doubt,.7f,1);     // he hears it before he knows why
 S.Wait(1.5f);
 S.Cut(Wide(S.Here(-84,-140,150),Tv,32).At(2.8f).On(Tv));S.Wait(FMath::Max(1.6f,S.Long(TEXT("s01_04"))-4+.2f));   // between their shoulders
 S.Cut(Wide(S.Here(178,22,141),Of(Fields,EPart::Eyes,0,0,-10),38).At(2.8f).On(Fields).Hand(.15f));S.Say(TEXT("s01_05"),.35f);   // a fixed place, here and before: with his friend so near, a camera that finds its own side goes behind him
 T.Put(GlassB,HomeB).Free(Left,.6f).Look(Tv).Feel(EFeel::Doubt,.6f);
 S.Cut(Over(Barman,Tompkins).Lens(45));S.In(.5f,[&]{T.Look(Barman).Gesture(EDo::Talk,1.4f);});
 S.Say(TEXT("s01_06"),.2f);
 B.Look(Tompkins).Reach(Left,S.Here(214,-50,157),.5f,EGrip::Open).Feel(EFeel::Weary,.5f);S.In(.55f,[&]{S.Sound(TEXT("TvClick"),Tv,.5f);});
 S.Cut(Waist(Barman).Round(36));S.In(1.1f,[&]{B.Free(Left,.6f).Gesture(EDo::Talk,2);});
 P3.Do(EDo::Stand,.6f);S.In(.5f,[&]{P3.Walk(S.Here(56,196,0,0),120);P3.LookAhead();});             // the man from the table by the window goes for the next round: the window belongs to those two now
 S.Say(TEXT("s01_07"),.15f);

 // ---- the look. We come close to Fields, and the window behind him gets sharp.
 S.Sound(TEXT("CrowdFar"),In_(-2600,900,150),.35f);
 Runs.Show();Runs.Run(In_(-300,-420,0,90));S.Cut(Wide(S.Here(184,10,141),Of(Fields,EPart::Eyes,0,0,-5),40).At(2).On(Fields).Hand(.15f).Creep(4));S.Lit(Fields,48,40,3000,.48f,.42f,.14f,.05f);F.Look(Tompkins).Feel(EFeel::Worried,.5f);
 S.Pull(Street,.9f);S.Wait(1.5f);                                                     // something runs past out there while his face is soft
 F.Look(Window,.5f).Feel(EFeel::Worried,1,1);S.Wait(.45f);S.Sound(TEXT("StoolScrape"),Of(Fields,EPart::Feet),.6f);F.Do(EDo::Stand,.7f);F.Walk(S.Here(42,-82,0,180),75);S.Wait(.6f);
 // We turn with him: now from the room, his face against the warm bar, looking past us at what we have just stopped seeing.
 S.Cut(Wide(S.Here(-84,-8,150),Of(Fields,EPart::Eyes,0,0,-4),44).At(2).On(Fields).Hand(.2f).Creep(5));S.Wait(1.6f);
 S.Say(TEXT("s01_08"),.1f);
 Runs.Show(false);T.Look(Window,.5f).Feel(EFeel::Worried,.8f);S.In(.5f,[&]{T.Do(EDo::Stand,.9f);});
 S.Wait(.7f);

 // From outside, through the running drops: two faces come out of the warm light. We see that they see.
 // Fields is there first. Tompkins comes after him, a step behind, and looks at his friend and not yet at the street.
 const float Round=F.Walk(S.Here(-225,86,0,186),140),Go=Round+1.5f;S.In(Round-.3f,[&]{F.Walk(In_(58,36),110);});F.Look(Street,.2f);   // round the table, not through it
 S.In(1.1f,[&]{T.Walk(In_(132,-54),92);T.Look(Fields,.25f);});S.Wait(.5f);
 S.Lit(Fields,40,30,5200,.42f,.35f,.1f,2);S.Lit(Tompkins,-40,28,5000,1,.75f,.2f,2);
 S.Rain(.6f);S.Cut(Wide(In_(-105,2,156),In_(70,2,157),35).At(2.8f).On(Fields).Hand(0));
 S.Wait(Go);F.Lean(5,0,.9f).Feel(EFeel::Horror,.8f,1.3f).Breath(18);S.Wait(1.2f);
 // He reads it in that face first. One step forward, and then he sees it as well.
 T.Walk(In_(92,-35),62);T.Look(Street,.2f).Feel(EFeel::Doubt,.8f,.5f);S.In(.9f,[&]{T.Feel(EFeel::Horror,.9f,.9f).Breath(20,1.3f);F.Reach(Right,In_(3,60,148),.9f,EGrip::Flat);});S.Wait(1.9f);
 // The name is said to him, the rest to the glass.
 T.Look(Fields,.5f);S.In(.45f*S.Long(TEXT("s01_09")),[&]{T.Look(Street,.2f);});S.In(.75f*S.Long(TEXT("s01_09")),[&]{F.Glance(Tompkins,.7f);});
 S.Say(TEXT("s01_09"),.7f);
 S.Lamp(In_(-800,165,310),3000,26,900,.1f);
 // Then the thing itself: far away, under a lamp, small. Nobody moves for longer than is comfortable.
 S.Rain(0);S.Cut(Wide(In_(150,-5,166),Street,35).At(8).Hand(.1f));S.Wait(3.4f);
 S.Cut(Wide(In_(4,4,150),Of(Eats,EPart::Chest),85).At(4).Hand(.35f));S.Wait(1.1f);
 Eats.Do(EDo::Kneel,.9f).Look(In_(0,0,150),.4f);S.Event(TEXT("s01_look"));S.Wait(2.3f);

 // ---- one flat hand on the glass, from the side nobody was looking at.
 S.Lit(Fields,40,30,5200,.18f,.3f,.1f,.05f);                                            // so near the glass the light of the street is enough for him
 Z1.Show();Z1.Walk(In_(-34,98,0,180),240);
 S.Cut(Wide(In_(48,180,154),In_(34,40,151),32).At(4).On(Fields).Hand(.5f));S.Wait(1.1f);         // along the glass: them inside, and the dark on the other side of it
 Z1.Do(EDo::Claw,.1f).Reach(Right,In_(-3,88,158),.12f,EGrip::Flat).Look(Fields);S.Wait(.1f);
 S.Sound(TEXT("PalmOnGlass"),Window,1);S.Shake(.45f,Window);S.Hands(1.1f,.1f);
 F.Lean(-13,0,.14f).Free(Right,.15f).Feel(EFeel::Horror,1,.1f);F.Walk(In_(84,34),150);T.Lean(-9,0,.2f).Feel(EFeel::Horror,1,.12f);   // back from it, both, and still in the picture
 S.Wait(.55f);
 // The palm towards them: away, away. Places in the room and not before his chest: only there the fingers stand up.
 const FSpot Palm=S.Here(155,-146,153),Near_=S.Here(174,-143,149);B.Feel(EFeel::Horror,1,.2f).Look(Window).Reach(Right,Palm,.35f,EGrip::Flat);S.In(.55f,[&]{B.Reach(Right,Near_,.22f,EGrip::Flat);});S.In(.85f,[&]{B.Reach(Right,Palm,.2f,EGrip::Flat);});S.In(1.9f,[&]{B.Free(Right,.5f);});
 P1.Do(EDo::Stand,.35f);
 S.Speak(TEXT("s01_10"));S.Wait(.35f);S.Cut(Waist(Barman).Round(24).Hand(1));P3.Walk(S.Here(-240,52,0,180),165);P3.Look(Window);S.Wait(FMath::Max(.8f,S.Long(TEXT("s01_10"))-.3f));   // he wants to know what banged, and goes the wrong way
 // The whole pane, from the floor of the room: hands, then faces, then a crack that walks.
 for(FActing* Z:{&Z2,&Z3,&Z4})Z->Show();
 Z2.Walk(In_(-36,140,0,180),340);Z3.Walk(In_(-38,-70,0,180),340);Z4.Walk(In_(-46,20,0,180),340);F.Lean(0,0,.5f);T.Lean(0,0,.5f);F.Walk(In_(115,-65),150);T.Walk(In_(235,-155),170);
 S.Cut(Wide(In_(345,4,82),In_(0,20,150),28).At(5.6f).Hand(1).Dutch(3));
 S.In(.9f,[&]{Z2.Do(EDo::Claw,.15f).Reach(Left,In_(-3,150,170),.15f,EGrip::Flat).Reach(Right,In_(-3,122,150),.2f,EGrip::Flat);S.Sound(TEXT("GlassBang"),Window,1);S.Shake(.25f,Window);});
 S.In(1.4f,[&]{Z3.Do(EDo::Claw,.15f).Reach(Right,In_(-3,-80,162),.15f,EGrip::Flat);Z4.Do(EDo::Claw,.2f).Reach(Left,In_(-3,30,178),.15f,EGrip::Flat);S.Sound(TEXT("GlassBang"),Window,1,.93f);S.Shake(.3f,Window);});
 S.In(1.7f,[&]{S.Sound(TEXT("GlassCrack"),Window,1);});
 P2.Do(EDo::Stand,.4f).Look(Window).Feel(EFeel::Horror);S.In(.35f,[&]{P2.Walk(S.Here(-192,-128,.1,170),90);});P3.Feel(EFeel::Horror);P1.Run(RidgeAt(S,TEXT("pub_back"),Back,-85,10));   // she gets out from behind her chair; the young man does not wait to see more
 S.Wait(1.55f);
 // Fields has the nearest one by the shoulder before he has thought about it.
 F.Walk(S.Here(-262,104,0,-65),150);F.Look(PatronC).Feel(EFeel::Hard,1,.2f).Touch(Right,PatronC,EPart::Shoulder,.35f);
 S.Cut(Wide(S.Here(-318,-62,134),S.Here(-250,78,141),27).At(4).On(Fields).Hand(1.3f));S.Speak(TEXT("s01_11"));S.In(.5f,[&]{F.Gesture(EDo::Shove,.8f).Free(Right,.3f);P3.Run(Back);P3.LookAhead();});
 S.Wait(FMath::Max(1.1f,S.Long(TEXT("s01_11"))+.05f));
 F.Walk(S.Here(-120,-88,0,186),240);
 S.Cut(Wide(S.Here(24,-160,120),In_(0,0,140),26).At(5.6f).Hand(1.2f));S.Wait(.18f);
 S.Event(TEXT("pub_glass"));S.Event(TEXT("s01_glass"));S.Sound(TEXT("GlassBreakBig"),Window,1);S.Spray(TEXT("glass"),In_(0,-60,150),In_(260,-60,90),1.5f);S.Spray(TEXT("glass"),In_(0,70,140),In_(260,70,80),1.5f);S.Shake(.8f,Window);
 for(FActing* Z:{&Z1,&Z2,&Z3,&Z4})Z->Free(Left,.1f).Free(Right,.1f);
 F.Do(EDo::Duck,.08f);T.Do(EDo::Duck,.08f);P2.Do(EDo::Duck,.1f);S.In(.75f,[&]{F.Do(EDo::Ready,.35f);});S.Slow(.4f,.7f);S.Event(TEXT("tv_dead"));

 // ---- the fight. Short pictures, near people, and most of it to be heard. The song never stopped.
 S.Hands(1.4f,.1f);S.Lit(Fields,40,30,4600,.3f,.35f,.1f,.3f);S.Loop(TEXT("RainStreet"),Window,.8f,60);S.Sound(TEXT("CrowdPanic"),S.Here(-100,150,140),1);
 Z1.Walk(In_(80,-8,0,180),120);Z1.Do(EDo::Claw,.3f);S.In(.4f,[&]{Z3.Walk(In_(60,-80,0,180),110);});
 B.Run(RidgeAt(S,TEXT("pub_back"),Back,-30,-40));T.Walk(S.Here(-60,60,0,180),150);
 S.Wait(1.2f);                                                                         // the one wide picture of it: long enough to see where everybody is
 // What has her by the coat stays behind the camera. We see him see it, and we hear her stop.
 F.Look(PatronB).Feel(EFeel::Horror,1,.2f).Breath(30,1.5f);S.Cut(Waist(Fields).Round(40).Follow().Hand(1.4f));S.In(.25f,[&]{S.Sound(TEXT("ZombieAttack"),PatronB,1);});
 S.Wait(1.5f);P2.Show(false);Z2.Do(EDo::Feed,.4f);
 T.Gun(EGun::Up,2,.45f).Do(EDo::Ready,.3f).Look(Of(Z1,EPart::Chest)).Feel(EFeel::Afraid,1,.2f).Breath(32,1.6f);S.Sound(TEXT("HolsterDraw"),Tompkins,.7f);
 Z1.Walk(S.Here(-190,54,0,0),95);
 S.Cut(Behind(Tompkins).Lens(32).Hand(1.5f));
 S.Wait(.7f);T.Fire();S.Spray(TEXT("blood"),Of(Z1,EPart::Chest),Of(Z1,EPart::Back,-60),.7f);
 S.Wait(.42f);T.Fire();S.Spray(TEXT("blood"),Of(Z1,EPart::Chest),Of(Z1,EPart::Back,-60),.7f);S.Wait(.6f);   // it only rocks him
 S.Cut(Wide(S.Here(-116,-24,150),Of(Tompkins,EPart::Eyes,0,0,-7),35).At(2.8f).On(Tompkins).Hand(1.4f));T.Look(Of(Z1)).Feel(EFeel::Horror,1,.25f);Z1.Walk(S.Here(-162,81,0,0),45);   // his arms bridge the rest: any nearer and the faces go into each other
 S.Speak(TEXT("s01_12"));S.Wait(1.5f);
 S.Sound(TEXT("ChairFall"),S.Here(10,90,30),.8f);T.Lean(-16,4,.3f);S.Shake(.2f);        // a chair goes over behind him: there is nowhere further back
 S.Cut(Wide(S.Here(-91,-72,146),S.Here(-111,66,138),28).At(4).On(Tompkins).Hand(1.5f));Z1.Do(EDo::Claw,.15f).Reach(Left,Of(Tompkins,EPart::Chest,13,9,5),.35f).Look(Of(Tompkins,EPart::Mouth));T.Reach(Left,Of(Z1,EPart::Chest,12,0,11),.3f,EGrip::Flat);   // under his throat, to keep the mouth away
 F.Gun(EGun::Up,2,.4f).Look(Of(Z1,EPart::Head)).Feel(EFeel::Hard,1,.3f).TurnTo(Of(Z1,EPart::Chest),.4f);
 S.Wait(FMath::Max(.6f,S.Long(TEXT("s01_12"))-1.7f));
 S.Cut(Wide(S.Here(-64,14,150),Of(Fields,EPart::Eyes,0,0,-6),35).At(2.8f).On(Fields).Hand(.5f));S.Wait(.75f);                        // one breath, and the hand is still
 F.Fire();S.Spray(TEXT("blood"),Of(Z1,EPart::Head),Of(Z1,EPart::Head,-90),1);Z1.Free(Left,.1f).Do(EDo::Drop,.1f);S.Wait(.22f);
 S.Cut(Wide(S.Here(-140,136,146),Of(Tompkins,EPart::Eyes,0,0,-10),39).At(2.8f).On(Tompkins).Hand(1.2f));T.Free(Left,.4f).Lean(0,0,.5f).Look(Of(Z1,EPart::Head));S.In(.35f,[&]{S.Sound(TEXT("BodyFall"),S.Here(-140,75,0),.9f);});S.Wait(.95f);
 Z2.Show(false);S.Cut(Wide(S.Here(-40,20,150),Of(Fields,EPart::Eyes,0,0,-6),38).At(2.4f).On(Fields).Hand(1));F.Look(Tompkins);S.Speak(TEXT("s01_13"));S.In(.6f*S.Long(TEXT("s01_13")),[&]{F.Look(Of(Z3)).Gun(EGun::Up,2,.2f);});
 S.Wait(FMath::Max(.9f,S.Long(TEXT("s01_13"))-.45f));
 T.TurnTo(Of(Z3,EPart::Chest),.3f).Look(Of(Z3,EPart::Head)).Feel(EFeel::Hard,1,.2f);Z3.Walk(S.Here(-185,112,0,0),120);Z4.Walk(S.Here(-205,152,0,0),150);   // where there is room for them to fall
 S.Cut(Behind(Tompkins).Lens(32).Hand(1.4f));S.Wait(.65f);
 T.Fire();S.Spray(TEXT("blood"),Of(Z3,EPart::Head),Of(Z3,EPart::Head,-90),1);Z3.Do(EDo::Drop,.1f);S.Wait(.55f);
 F.Look(Of(Z4,EPart::Head)).TurnTo(Of(Z4,EPart::Chest),.25f);S.Wait(.35f);F.Fire();S.Spray(TEXT("blood"),Of(Z4,EPart::Head),Of(Z4,EPart::Head,-90),1);Z4.Do(EDo::Drop,.1f);S.Wait(.5f);
 S.Sound(TEXT("DoorBolt"),Back,.9f);for(FActing* P:{&P1,&P3,&B})P->Show(false);   // the others got out, and shut it behind them
 S.Event(TEXT("s01_quiet"));

 // ---- quiet. Rain on the floor, that song, two men breathing.
 F.Walk(S.Here(-96,-70,0,176),60);T.Walk(S.Here(-61,53,0,190),60);F.Do(EDo::Stand,1.4f);T.Do(EDo::Weary,1.6f);   // out of the shooting stance: shoulders down, heads up
 S.Hands(.4f,1.5f);S.Rain(0);S.Lit(Fields,42,35,3800,.55f,.4f,.12f,1.5f);S.Lit(Tompkins,-42,33,3500,1,.75f,.2f,1.5f);
 S.Cut(Wide(S.Here(150,-30,178),S.Here(-140,14,92),28).At(5.6f).Hand(.2f).Creep(3));
 F.Gun(EGun::Low,2,1.2f).Look(In_(40,20,20)).Breath(34,1.8f).Feel(EFeel::Horror,.5f,1.5f);S.In(.6f,[&]{T.Gun(EGun::Low,2,1.3f).Look(Of(Z1,EPart::Chest)).Breath(36,2);});
 S.Wait(3.6f);
 // It comes to both of them. Tompkins is the one who can say it.
 F.TurnTo(S.Here(30,46),1.1f);T.TurnTo(S.Here(50,-64),.9f);T.Look(S.Here(-40,-90,118)).Feel(EFeel::Afraid,.65f,1);
 S.Cut(Wide(S.Here(-58,-46,151),Of(Tompkins,EPart::Eyes,0,0,-6),34).At(2.4f).On(Tompkins).Hand(.35f).Creep(2));S.Wait(.6f);S.Event(TEXT("s01_hotel"));S.Wait(.4f);   // no window in this picture: the street outside changes now
 S.In(.55f,[&]{T.Look(Fields);});S.Speak(TEXT("s01_14"));S.Wait(FMath::Max(.8f,S.Long(TEXT("s01_14"))-1.1f));
 S.Cut(Wide(S.Here(-42,28,151),Of(Fields,EPart::Eyes,0,0,-6),36).At(2.4f).On(Fields).Hand(.3f).Creep(2));F.Look(Tompkins).Feel(EFeel::Afraid,.7f,.7f);S.Wait(2.2f);         // he was already there
 F.Look(Door,.2f).Feel(EFeel::Hard,.8f,1.4f);S.Wait(.5f);

 // ---- from here to the end nobody cuts. Two men, a room between them and a door; then behind them; then inside his head.
 const FSpot OutF=S.MarkOr(TEXT("s01_out_fields"),S.Here(-250,425,0,180)),OutT=S.MarkOr(TEXT("s01_out_tompkins"),S.Here(-220,515,0,180)),Pulls=RidgeAt(S,TEXT("pub_door"),Door,66,-9);
 S.Cut(Two(Fields,Tompkins).Lens(35).Hand(.45f));
 S.In(.2f,[&]{F.Look(Tompkins);});S.Speak(TEXT("s01_15"));
 S.Wait(S.Long(TEXT("s01_15"))*.62f);
 T.Look(Door,.4f);const float Way=T.Walk(Pulls,125);F.Look(Door,.4f);S.In(.35f,[&]{F.Walk(OutF,112);});
 S.Move(Way+1.1f,Two(Fields,Tompkins).Round(150).Lens(35).Follow().Hand(.5f));
 S.Wait(FMath::Max(Way+.3f,S.Long(TEXT("s01_15"))*.38f+.4f));
 T.Look(Fields).Feel(EFeel::Afraid,.6f);F.Look(Tompkins);S.Say(TEXT("s01_16"),.7f);
 F.Look(Knob,.2f).Feel(EFeel::Hard,1,.5f).Breath(20);T.Look(Knob).Lean(11,0,.7f).Reach(Left,Knob,.8f);
 S.Speak(TEXT("s01_17"));S.Event(TEXT("s01_go"));S.Wait(FMath::Max(.8f,S.Long(TEXT("s01_17"))-.9f));
 // He pulls the door to him and steps back with it; the cold comes in, and both guns come up.
 S.Sound(TEXT("DoorPubOpen"),Knob,1);S.Event(TEXT("pub_door"));T.Feel(EFeel::Hard,1,.6f).Lean(0,0,.6f);S.In(.2f,[&]{T.Free(Left,.5f);});
 F.Do(EDo::Ready,.6f);T.Do(EDo::Ready,.8f);F.Gun(EGun::Up,2,.7f);S.In(.5f,[&]{T.Gun(EGun::Up,2,.6f);});
 S.Leave(Fields,OutF);S.Leave(Tompkins,OutT);
 S.Into(2.1f);
}

// s03, Patient Zero. What changes: the men see where all this began, and one of them says something brave.
// Dread first (sound, a silhouette, a foot), one clear look, and back into the eyes.
// It ends standing exactly on patient_gate: the real one is put there in the same frame.
SCENE(SPatient,"patient_gate"){
 // The arrow of the mark points out of the smoke at the players.
 const FSpot Stand=S.MarkOr(TEXT("patient_stand"),S.Here(2300,0,0,180));const auto Near=[&](double A,double R,double U=0,float Yaw=0){return RidgeAt(S,TEXT("patient_stand"),Stand,A,R,U,Yaw);};
 auto& F=S.Cast(Fields,Near(0,-62),EDo::Stand);auto& T=S.Cast(Tompkins,Near(-28,66),EDo::Stand);auto& Z=S.Boss(S.Here(-620),EDo::Shuffle);
 S.Line(Fields,Tompkins,-1);S.Hands(.5f);S.Lit(Fields,40,32,4600,.55f,.7f,.12f);S.Lit(Tompkins,-40,32,4600,1,.75f,.18f);
 F.Gun(EGun::Low,2).Breath(22).Feel(EFeel::Worried).Look(S.Here(0,0,150));T.Gun(EGun::Low,2).Breath(24).Feel(EFeel::Worried).Look(S.Here(0,0,150));
 for(int32 i=-1;i<=1;i++)S.Spray(TEXT("smoke"),S.Here(-160,170*i,40),S.Here(100,190*i,130),2.2f);
 S.Lamp(S.Here(-900,40,230),6500,190,1700,.6f);                                        // from behind: a shape before a face
 S.Loop(TEXT("StreetHum"),S.Here(0),.6f,16);
 S.Eyes(S.Leader==Tompkins?T:F,1);
 S.Sound(TEXT("BarefootWet"),S.Here(-500),1);S.Shake(.12f);S.Wait(.35f);
 Z.Walk(S.Here(0),95);
 S.Out(2.2f,Two(Fields,Tompkins).Round(152).Lens(35).Up(-22));
 S.In(1,[&]{S.Sound(TEXT("BarefootWet"),S.Here(-400),1);S.Shake(.12f);});S.In(1.4f,[&]{S.Sound(TEXT("DripStand"),S.Here(-400),.8f);});
 S.Wait(1.5f);T.Look(Of(Z));F.Look(Of(Z));S.Say(TEXT("s03_01"),.2f);
 // What we hold back: a bare foot in the wet, and the thing that is dragged. Not the face yet.
 S.Cut(Wide(S.Here(120,60,16),Of(TheBoss,EPart::Feet,0,0,24),50).At(2.8f).Hand(.2f));S.In(.35f,[&]{S.Sound(TEXT("BarefootWet"),Of(TheBoss),1);S.Shake(.2f);});S.Wait(1.35f);
 S.Cut(Bust(Fields).Round(26).Up(-8));F.Feel(EFeel::Horror,.7f,.5f);S.Say(TEXT("s03_02"),.15f);
 // The clear look. From low down, slowly closer; the eyes find them.
 S.Event(TEXT("s03_seen"));S.Lit(TheBoss,-46,30,4800,2.2f,1.6f,.3f,.2f);
 Z.Do(EDo::Weary,.1f);S.Cut(Waist(TheBoss).Round(20).Up(-46).Lens(50).Hand(.15f).Creep(12));   // it stands quite still, arms down: worse than reaching
 Z.Look(S.Here(300,-200,60));S.Wait(.9f);Z.Look(Fields,.4f);S.Wait(1.5f);
 S.Cut(Bust(Tompkins).Round(24).Up(-10).Hand(.7f));T.Feel(EFeel::Hard,1,.6f).Look(Of(Z));S.Say(TEXT("s03_03"),.1f);
 // Home, over the player's shoulder, with a long lens that brings it up to them: that height against theirs.
 S.Cut(Behind(S.Leader==Tompkins?Tompkins:Fields).Lens(70).Up(-14).Hand(.5f));Z.Do(EDo::Claw,.4f);S.Sound(TEXT("ZombieAttack"),Of(TheBoss),1,.7f);S.Shake(.35f,Of(TheBoss));S.Wait(.9f);
 S.In(.8f,[&]{F.Do(EDo::Ready,.5f);T.Do(EDo::Ready,.6f);F.Gun(EGun::Up,2,.5f);T.Gun(EGun::Up,2,.6f);});   // the guns come up once we are nearly in his head: before that they are only fingers at the edge
 S.Leave(Fields,Near(0,-62));S.Leave(Tompkins,Near(-28,66));
 S.Into(1.7f);
}

// s04, down. What changes: they stop defending a street and choose a direction. It ends the chapter, so it goes to black and not into the eyes.
SCENE(SDown,"subway_stairs"){
 // The arrow of the mark points down the stairs. The street and what lies in it are behind.
 const FSpot Below=S.MarkOr(TEXT("subway_stairs_down"),S.Here(420,0,-250));const FSpot Dead_=S.Here(-900,-160,40),Dark=S.Here(600,0,20);   // Dark: where they look when they look down there, without hiding their faces
 auto& F=S.Cast(Fields,S.Here(-70,-44,0,170),EDo::Stand);auto& T=S.Cast(Tompkins,S.Here(-46,52,0,192),EDo::Weary);
 S.Line(Fields,Tompkins,1);S.Hands(.55f);S.Balance(4300);S.Lit(Fields,-42,34,4300,.55f,.6f,.12f);S.Lit(Tompkins,40,34,4300,1,.75f,.18f);
 F.Gun(EGun::Low,2).Breath(30,1.6f).Dirt(.5f).Feel(EFeel::Weary).Look(Dead_);T.Gun(EGun::Low,2).Breath(34,2).Dirt(.5f).Feel(EFeel::Afraid,.6f).Look(Dead_);
 S.Eyes(S.Leader==Tompkins?T:F,1);
 S.Out(2.4f,Two(Fields,Tompkins).Lens(35));S.Wait(1.1f);
 S.Say(TEXT("s04_01"),.35f);
 // Rain. Then under it something that is not rain.
 S.Loop(TEXT("TrainDeep"),Below,.9f,24);F.Feel(EFeel::Doubt,.8f,.8f);
 S.Speak(TEXT("s04_02"));S.In(S.Long(TEXT("s04_02"))*.45f,[&]{F.LookAway(-30,24);});
 S.Wait(S.Long(TEXT("s04_02"))*.55f);S.Cut(Bust(Fields).Round(34).Loose(1.15f).Hand(.2f));S.Wait(S.Long(TEXT("s04_02"))*.45f+.5f);T.TurnTo(Below,.9f).Look(Dark);S.Wait(1);
 S.Spray(TEXT("steam"),Below,S.Here(100,0,120),1);S.Sound(TEXT("SteamVent"),Below,.5f);S.Shake(.1f);
 T.Feel(EFeel::Doubt);F.Free(Left,.6f).Look(Dark);S.In(.5f,[&]{F.TurnTo(Below,.9f);});
 S.Line(Fields,Tompkins,-1);S.Cut(Wide(S.Here(112,2,146),Of(Tompkins,EPart::Eyes,0,0,-9),50).At(2.4f).On(Tompkins).Hand(.4f));S.Say(TEXT("s04_03"),.4f);   // they have turned round, so the camera has too: it looks up at them out of the stairs
 F.Feel(EFeel::Hard,.7f,1);
 // The old map of the lines on the side wall. First past his friend's shoulder: him and the map. Then from the map: two men reading it.
 const FSpot Lines=S.Here(-110,-628,185);const float Says=S.Long(TEXT("s04_04"));
 F.TurnTo(Lines,.8f).Look(Lines);T.TurnTo(Lines,1.1f).Look(Lines);S.Cut(Over(Tompkins,Fields).Lens(50));S.Speak(TEXT("s04_04"));S.Wait(FMath::Max(1.3f,Says*.38f));
 S.Lit(Fields,42,34,4300,.55f,.6f,.12f,.05f);S.Cut(Wide(S.Here(0,-195,150),Of(Fields,EPart::Eyes,0,-14,-9),38).At(3.2f).On(Fields).Hand(.3f).Creep(2));
 S.In(Says*.3f,[&]{F.Look(Tompkins);});S.In(Says*.45f,[&]{F.TurnTo(Below,.9f);T.TurnTo(Below,.9f);});S.Wait(FMath::Max(.8f,Says-FMath::Max(1.3f,Says*.38f))+.45f);S.Lit(Fields,-42,34,4300,.55f,.6f,.12f,.05f);
 S.Cut(Bust(Tompkins).Round(30));T.Look(Dark).Feel(EFeel::Wry,.8f);S.In(S.Long(TEXT("s04_05"))*.6f,[&]{T.Look(Fields);});S.Say(TEXT("s04_05"),.5f);
 // The title of the thing, said by a man who does not know it is one. No push, no music: only his face.
 S.Cut(Wide(S.Here(75,-5,150),Of(Fields,EPart::Eyes,0,0,-8),34).At(2.4f).On(Fields).Hand(.2f).Creep(1.5f));F.Look(Tompkins).Feel(EFeel::Hard,.4f);S.In(S.Long(TEXT("s04_06"))*.6f,[&]{F.Feel(EFeel::Wry,.7f,.5f);});S.Say(TEXT("s04_06"),.8f);
 // Two backs, one light, and a hole in the ground.
 S.Torch(Of(Fields,EPart::LeftHand),Of(Fields,EPart::Chest,600,0,-260),1);
 F.Walk(Below,95);S.In(.7f,[&]{T.Walk(RidgeAt(S,TEXT("subway_stairs_down"),Below,-70,34),95);});F.LookAhead();T.LookAhead();
 S.Cut(Wide(S.Here(-330,30,196),S.Here(170,0,96),30).At(5.6f).Hand(.1f));S.Wait(.15f);S.Move(3.3f,Wide(S.Here(-345,30,200),S.Here(170,0,38),30).At(5.6f).Hand(.1f));S.Wait(3.4f);   // it sinks with them; not in the same moment as the cut, or the move starts from the last picture
 S.Fade(1,2);S.Wait(.5f);
}
