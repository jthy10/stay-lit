// Written by Pipeline/Sets/table.py. Width, depth and height of every model of the story sets in centimetres.
static const TMap<FString,FVector>& SetSizes(){
 static const TMap<FString,FVector> Sizes={
  {TEXT("pub_counter"),FVector(766.0,65.0,111.3)},{TEXT("pub_backbar"),FVector(715.0,54.0,293.0)},{TEXT("pub_stool"),FVector(35.4,35.6,76.9)},{TEXT("pub_taps"),FVector(52.0,20.2,42.9)},{TEXT("pub_till"),FVector(42.0,41.0,41.5)},{TEXT("pub_whisky"),FVector(8.0,8.0,9.0)},{TEXT("pub_pint"),FVector(8.4,8.4,15.0)},{TEXT("pub_pint_empty"),FVector(8.4,8.4,15.0)},{TEXT("pub_pint_half"),FVector(8.4,8.4,15.0)},{TEXT("pub_mat"),FVector(9.5,9.5,0.3)},
  {TEXT("pub_bottles_a"),FVector(201.6,25.2,130.6)},{TEXT("pub_bottles_b"),FVector(201.1,26.0,130.6)},{TEXT("pub_board"),FVector(46.0,5.4,62.5)},{TEXT("pub_tent"),FVector(10.0,8.7,12.6)},{TEXT("pub_mat_b"),FVector(9.5,9.5,0.3)},
  {TEXT("pub_table"),FVector(72.0,72.0,74.0)},{TEXT("pub_table_long"),FVector(170.0,62.0,76.0)},{TEXT("pub_chair"),FVector(42.0,49.2,90.8)},{TEXT("pub_bench"),FVector(188.0,51.7,118.0)},{TEXT("pub_candle"),FVector(7.6,7.6,8.0)},{TEXT("pub_fireplace"),FVector(178.0,48.5,147.9)},{TEXT("pub_jukebox"),FVector(90.0,65.3,152.0)},{TEXT("pub_coats"),FVector(138.6,22.4,125.4)},{TEXT("pub_dartboard"),FVector(109.4,19.9,62.0)},
  {TEXT("pub_picture_0"),FVector(54.0,3.2,42.0)},{TEXT("pub_picture_1"),FVector(42.0,3.2,54.0)},{TEXT("pub_picture_2"),FVector(70.0,3.2,52.0)},{TEXT("pub_picture_3"),FVector(80.0,3.2,58.0)},{TEXT("pub_tv"),FVector(78.0,43.0,82.1)},{TEXT("pub_tv_screen"),FVector(70.2,1.4,44.2)},{TEXT("pub_lamp"),FVector(38.0,38.0,96.2)},{TEXT("pub_sconce"),FVector(12.0,16.8,22.5)},{TEXT("pub_door"),FVector(84.2,18.0,222.0)},{TEXT("pub_back_door"),FVector(100.2,18.0,208.0)},{TEXT("pub_sign"),FVector(12.0,99.0,89.5)},{TEXT("pub_swan"),FVector(20.0,66.5,31.3)},
  {TEXT("pub_pane"),FVector(376.0,0.2,194.0)},{TEXT("pub_pane_broken"),FVector(376.0,0.6,194.0)},{TEXT("pub_pane_side"),FVector(226.0,0.0,148.0)},
  {TEXT("booth_glass"),FVector(526.0,0.1,132.0)},{TEXT("booth_glass_side"),FVector(136.0,0.1,132.0)},{TEXT("booth_door"),FVector(143.0,17.8,220.0)},{TEXT("booth_lamp"),FVector(40.2,40.2,32.0)},{TEXT("booth_desk"),FVector(474.0,76.6,105.6)},{TEXT("booth_chair"),FVector(52.9,53.3,95.6)},{TEXT("booth_mic"),FVector(19.7,33.8,36.3)},{TEXT("booth_mug"),FVector(11.7,8.1,9.2)},{TEXT("booth_log"),FVector(45.0,31.0,3.0)},{TEXT("phone_body"),FVector(24.6,14.8,39.1)},{TEXT("phone_receiver"),FVector(6.0,6.9,25.2)},{TEXT("phone_cord"),FVector(5.4,10.2,30.9)},{TEXT("booth_map"),FVector(117.8,4.1,122.5)},{TEXT("booth_board"),FVector(90.0,5.6,94.0)},{TEXT("booth_lever_box"),FVector(30.0,10.6,130.0)},{TEXT("booth_lever"),FVector(12.8,16.6,29.5)},{TEXT("booth_clock"),FVector(34.4,5.0,34.4)},
  {TEXT("locker_body"),FVector(76.0,48.0,192.0)},{TEXT("locker_door"),FVector(70.9,7.4,178.0)},
  {TEXT("arsenal_door"),FVector(147.0,19.7,220.0)},{TEXT("arsenal_racks"),FVector(460.0,38.0,200.0)},{TEXT("arsenal_bench"),FVector(200.0,66.4,148.2)},{TEXT("note"),FVector(21.0,15.0,0.7)},{TEXT("arsenal_logbook"),FVector(32.6,23.5,3.1)},
  {TEXT("heli_body"),FVector(234.6,1057.4,321.3)},{TEXT("heli_cabin"),FVector(210.9,568.4,164.9)},{TEXT("heli_glass"),FVector(216.2,381.2,137.1)},{TEXT("heli_side_door"),FVector(32.4,128.4,126.4)},{TEXT("heli_rotor"),FVector(34.4,1080.0,27.4)},{TEXT("heli_tail_rotor"),FVector(9.5,168.0,15.4)},{TEXT("heli_blur"),FVector(1080.0,1080.0,6.0)},
  {TEXT("hut_door"),FVector(146.0,20.4,216.0)},{TEXT("hut_table"),FVector(130.0,82.4,79.7)},{TEXT("blueprint"),FVector(81.0,58.0,3.1)},{TEXT("hut_lamp"),FVector(36.0,36.0,76.0)},{TEXT("hut_stove"),FVector(95.0,60.5,265.9)},{TEXT("hut_bunk"),FVector(201.0,89.5,66.0)},{TEXT("hut_radio"),FVector(170.0,60.0,160.9)},{TEXT("handheld"),FVector(6.5,4.7,22.1)},{TEXT("blueprint_roll"),FVector(58.0,6.0,6.0)},{TEXT("tin_mug"),FVector(11.2,8.2,8.6)},{TEXT("arsenal_key"),FVector(12.5,13.8,1.1)},
  {TEXT("cup"),FVector(11.2,8.2,8.6)},
  {TEXT("flashlight"),FVector(21.8,5.8,5.3)},
  {TEXT("handset"),FVector(6.5,4.7,22.1)},
  {TEXT("headset"),FVector(19.5,15.8,20.0)},
  {TEXT("radio"),FVector(6.5,4.7,22.1)},
  {TEXT("badge"),FVector(6.8,0.8,8.6)},
 };return Sizes;
}
// Where each set stands: the middle of its floor, world space.
static const FVector PubSpot(-1090,3820,0),BoothSpot(200,200,0),ArsenalSpot(1370,3680,0),HutSpot(-1120,-680,0),HeliSpot(-1760,980,0);static constexpr float PubYaw=180,BoothYaw=0,ArsenalYaw=0,HutYaw=-90;
