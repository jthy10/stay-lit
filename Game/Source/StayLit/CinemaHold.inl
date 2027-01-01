// How somebody holds the receiver of a telephone. Solved outside the game on the real head and the real hand: the receiver is
// laid on ear and cheek first, the hand is worked out from the handle, and every joint closes until its skin touches.
// All of it is for a right hand, in centimetres; the left one is its mirror image. Included by Cinema.cpp.
struct FHeldShape {
 FVector Wrist;FQuat Hand;          // the hand with the receiver at the ear, seen from the head: x ahead, y right, z up
 FVector Middle;FQuat Turn;         // the thing in the hand: the hand lies flat, x to the thumb's side, y along the fingers, z out of its back
 FVector Elbow;FQuat4f Joint[5][3]; // where the elbow hangs; the turn of every finger joint, in the same directions as Middle
 bool Stands=false,Sides=true,Front=false; // Stands: it has to stay upright in the hand. Sides: alike on both sides of its x, or else of its y. Front: its -y is turned to the face
};
static const FHeldShape& Receiver(){
 static const FHeldShape K={FVector(15.350,15.649,-0.375),FQuat(0.22773,0.33541,0.83782,0.36563),FVector(-1.799,9.002,-4.570),FQuat(-0.34845,0.63614,0.01035,0.68833),FVector(.55,.42,-.72),{
  {{0.0684f,0.0207f,-0.0442f,0.9965f},{-0.0001f,0.0001f,0.0001f,1.0000f},{-0.0016f,0.0019f,0.0023f,1.0000f}},
  {{-0.1201f,-0.0034f,0.0000f,0.9928f},{-0.4440f,-0.0324f,0.0000f,0.8954f},{-0.3122f,-0.0228f,0.0000f,0.9497f}},
  {{-0.4412f,-0.0315f,0.0000f,0.8969f},{-0.4685f,-0.0299f,0.0000f,0.8829f},{-0.2897f,-0.0185f,-0.0000f,0.9569f}},
  {{-0.5000f,-0.0279f,0.0000f,0.8656f},{-0.3360f,-0.0161f,0.0000f,0.9417f},{-0.2162f,-0.0104f,0.0000f,0.9763f}},
  {{-0.3978f,-0.0311f,0.0000f,0.9170f},{-0.3176f,-0.0211f,0.0000f,0.9480f},{-0.1927f,-0.0128f,0.0000f,0.9812f}}}};
 return K;
}
// The same fingers on the way to something, loosely open, and with one of them out to press a key. From the open hand to the one above they
// can go in a straight line: on the way nothing enters the handle.
struct FFingerSet {FQuat4f Joint[5][3];};
static const FFingerSet& HalfOpen(){static const FFingerSet K={{
  {{-0.0856f,0.0169f,-0.0355f,0.9956f},{-0.0243f,0.0301f,0.0353f,0.9986f},{-0.0404f,0.0500f,0.0588f,0.9962f}},
  {{-0.0610f,-0.0017f,0.0000f,0.9981f},{-0.1646f,-0.0120f,0.0000f,0.9863f},{-0.0783f,-0.0057f,0.0000f,0.9969f}},
  {{-0.1474f,-0.0105f,0.0000f,0.9890f},{-0.2499f,-0.0159f,0.0000f,0.9681f},{-0.1303f,-0.0083f,0.0000f,0.9914f}},
  {{-0.2161f,-0.0121f,0.0000f,0.9763f},{-0.3169f,-0.0152f,-0.0000f,0.9483f},{-0.1734f,-0.0083f,-0.0000f,0.9848f}},
  {{-0.2496f,-0.0195f,0.0000f,0.9681f},{-0.2834f,-0.0188f,0.0000f,0.9588f},{-0.1475f,-0.0098f,0.0000f,0.9890f}}}};return K;}
static const FFingerSet& OneKey(){static const FFingerSet K={{
  {{0.1277f,0.1710f,0.1089f,0.9709f},{-0.0357f,0.0442f,0.0520f,0.9970f},{-0.0611f,0.0756f,0.0889f,0.9913f}},
  {{-0.1391f,-0.0039f,0.0000f,0.9903f},{-0.2074f,-0.0151f,0.0000f,0.9781f},{-0.1043f,-0.0076f,0.0000f,0.9945f}},
  {{-0.5137f,-0.0366f,0.0000f,0.8572f},{-0.6547f,-0.0417f,0.0000f,0.7547f},{-0.3576f,-0.0228f,0.0000f,0.9336f}},
  {{-0.5438f,-0.0304f,0.0000f,0.8387f},{-0.6812f,-0.0327f,0.0000f,0.7314f},{-0.3742f,-0.0179f,0.0000f,0.9272f}},
  {{-0.5430f,-0.0424f,0.0000f,0.8387f},{-0.6677f,-0.0443f,0.0000f,0.7431f},{-0.3738f,-0.0248f,-0.0000f,0.9272f}}}};return K;}
// Other things people hold in a scene, by the name of their model. The note and the key are held by an edge, the glass and the cups round the body.
static const FHeldShape* ShapeOf(const FString& Model){
 static const FHeldShape Glass={FVector::ZeroVector,FQuat::Identity,FVector(-0.586,8.092,-5.531),FQuat(0.49918,0.58102,0.51039,0.39081),FVector(-.1,.4,-1),{
  {{-0.3109f,0.3610f,-0.1958f,0.8572f},{-0.0352f,0.0436f,0.0513f,0.9971f},{-0.0006f,0.0007f,0.0008f,1.0000f}},
  {{-0.1201f,-0.0034f,0.0000f,0.9928f},{-0.2233f,-0.0163f,0.0000f,0.9746f},{-0.1645f,-0.0120f,0.0000f,0.9863f}},
  {{-0.2761f,-0.0197f,0.0000f,0.9609f},{-0.1722f,-0.0110f,0.0000f,0.9850f},{-0.1410f,-0.0090f,-0.0000f,0.9900f}},
  {{-0.2474f,-0.0138f,0.0000f,0.9688f},{-0.1487f,-0.0071f,0.0000f,0.9889f},{-0.0999f,-0.0048f,0.0000f,0.9950f}},
  {{-0.0113f,-0.0009f,0.0000f,0.9999f},{-0.2498f,-0.0166f,0.0000f,0.9681f},{-0.1927f,-0.0128f,0.0000f,0.9812f}}},true,true};
 static const FHeldShape Mug={FVector::ZeroVector,FQuat::Identity,FVector(0.133,8.222,-7.809),FQuat(0.76264,-0.13629,0.61002,-0.16639),FVector(-.1,.4,-1),{
  {{-0.3795f,0.2380f,-0.2541f,0.8572f},{-0.0423f,0.0524f,0.0616f,0.9958f},{-0.0363f,0.0450f,0.0528f,0.9969f}},
  {{-0.3222f,-0.0091f,0.0000f,0.9466f},{-0.0858f,-0.0063f,0.0000f,0.9963f},{-0.0523f,-0.0038f,0.0000f,0.9986f}},
  {{-0.3577f,-0.0255f,0.0000f,0.9335f},{-0.0669f,-0.0043f,0.0000f,0.9978f},{-0.1174f,-0.0075f,0.0000f,0.9931f}},
  {{-0.2584f,-0.0144f,-0.0000f,0.9659f},{-0.1217f,-0.0058f,0.0000f,0.9925f},{-0.0999f,-0.0048f,0.0000f,0.9950f}},
  {{-0.0973f,-0.0076f,-0.0000f,0.9952f},{-0.1103f,-0.0073f,0.0000f,0.9939f},{-0.1174f,-0.0078f,0.0000f,0.9931f}}},true,false};
 static const FHeldShape Torch={FVector::ZeroVector,FQuat::Identity,FVector(-1.254,7.329,-3.412),FQuat(0.50079,0.17083,0.25444,0.80950),FVector(-.1,.4,-1),{
  {{0.0944f,0.1964f,-0.1357f,0.9665f},{-0.0018f,0.0022f,0.0026f,1.0000f},{-0.0082f,0.0102f,0.0120f,0.9998f}},
  {{-0.0477f,-0.0013f,-0.0000f,0.9989f},{-0.4440f,-0.0324f,0.0000f,0.8954f},{-0.3122f,-0.0228f,0.0000f,0.9497f}},
  {{-0.3215f,-0.0229f,0.0000f,0.9466f},{-0.4947f,-0.0315f,0.0000f,0.8685f},{-0.3124f,-0.0199f,0.0000f,0.9497f}},
  {{-0.4293f,-0.0240f,0.0000f,0.9028f},{-0.3569f,-0.0171f,0.0000f,0.9340f},{-0.2394f,-0.0115f,0.0000f,0.9709f}},
  {{-0.4081f,-0.0319f,0.0000f,0.9124f},{-0.2917f,-0.0194f,0.0000f,0.9563f},{-0.1927f,-0.0128f,0.0000f,0.9812f}}},false,false};
 static const FHeldShape Key={FVector::ZeroVector,FQuat::Identity,FVector(3.409,11.799,-6.936),FQuat(-0.11062,0.69840,-0.11062,0.69840),FVector(-.1,.4,-1),{
  {{0.1002f,0.1139f,-0.0229f,0.9882f},{0.0000f,0.0000f,0.0000f,1.0000f},{0.0000f,0.0000f,0.0000f,1.0000f}},
  {{-0.3419f,-0.0097f,-0.0000f,0.9397f},{-0.5285f,-0.0386f,0.0000f,0.8480f},{-0.3411f,-0.0249f,0.0000f,0.9397f}},
  {{-0.4373f,-0.0312f,-0.0000f,0.8988f},{-0.6006f,-0.0383f,0.0000f,0.7986f},{-0.3738f,-0.0238f,0.0000f,0.9272f}},
  {{-0.4992f,-0.0279f,0.0000f,0.8660f},{-0.6150f,-0.0295f,0.0000f,0.7880f},{-0.3742f,-0.0179f,0.0000f,0.9272f}},
  {{-0.5135f,-0.0401f,0.0000f,0.8572f},{-0.5865f,-0.0389f,-0.0000f,0.8090f},{-0.3576f,-0.0237f,0.0000f,0.9336f}}},false,false};
 static const FHeldShape Note={FVector::ZeroVector,FQuat::Identity,FVector(6.283,9.206,-10.094),FQuat(0.19971,0.59808,-0.71987,0.29018),FVector(-.1,.4,-1),{
  {{0.0652f,0.3368f,-0.0537f,0.9378f},{0.0000f,0.0000f,0.0000f,1.0000f},{-0.0005f,0.0006f,0.0007f,1.0000f}},
  {{-0.4538f,-0.0128f,-0.0000f,0.8910f},{-0.1043f,-0.0076f,0.0000f,0.9945f},{-0.0348f,-0.0025f,0.0000f,0.9994f}},
  {{-0.4836f,-0.0345f,0.0000f,0.8746f},{-0.1216f,-0.0078f,0.0000f,0.9925f},{-0.0435f,-0.0028f,0.0000f,0.9990f}},
  {{-0.5291f,-0.0296f,0.0000f,0.8480f},{-0.3416f,-0.0164f,0.0000f,0.9397f},{-0.1734f,-0.0083f,-0.0000f,0.9848f}},
  {{-0.5430f,-0.0424f,0.0000f,0.8387f},{-0.4374f,-0.0290f,0.0000f,0.8988f},{-0.2414f,-0.0160f,0.0000f,0.9703f}}},false,false};
 static const FHeldShape Radio={FVector::ZeroVector,FQuat::Identity,FVector(3.246,9.614,-5.403),FQuat(0.34064,0.67478,0.48965,0.43461),FVector(-.1,.4,-1),{
  {{-0.1565f,0.2851f,-0.2443f,0.9135f},{0.0000f,0.0000f,0.0000f,1.0000f},{-0.1568f,0.1942f,0.2281f,0.9411f}},
  {{-0.1745f,-0.0049f,0.0000f,0.9846f},{-0.0896f,-0.0065f,0.0000f,0.9960f},{-0.1174f,-0.0086f,0.0000f,0.9931f}},
  {{-0.2230f,-0.0159f,0.0000f,0.9747f},{-0.2630f,-0.0168f,0.0000f,0.9646f},{-0.1927f,-0.0123f,0.0000f,0.9812f}},
  {{-0.2121f,-0.0119f,0.0000f,0.9772f},{-0.2342f,-0.0112f,0.0000f,0.9721f},{-0.1412f,-0.0068f,0.0000f,0.9900f}},
  {{-0.0476f,-0.0037f,0.0000f,0.9989f},{-0.2149f,-0.0143f,0.0000f,0.9765f},{-0.1927f,-0.0128f,0.0000f,0.9812f}}},false,true,true};
 static const FHeldShape Roll={FVector::ZeroVector,FQuat::Identity,FVector(-0.414,7.893,-5.077),FQuat(0.07572,0.04413,0.14522,0.98551),FVector(-.1,.4,-1),{
  {{-0.1856f,0.2506f,-0.2611f,0.9135f},{-0.0521f,0.0645f,0.0758f,0.9937f},{-0.1189f,0.1472f,0.1730f,0.9666f}},
  {{-0.1879f,-0.0053f,0.0000f,0.9822f},{-0.2497f,-0.0182f,0.0000f,0.9681f},{-0.2390f,-0.0175f,0.0000f,0.9709f}},
  {{-0.3107f,-0.0222f,-0.0000f,0.9502f},{-0.2367f,-0.0151f,-0.0000f,0.9715f},{-0.1927f,-0.0123f,0.0000f,0.9812f}},
  {{-0.2872f,-0.0161f,0.0000f,0.9577f},{-0.2151f,-0.0103f,-0.0000f,0.9765f},{-0.1175f,-0.0056f,0.0000f,0.9931f}},
  {{-0.1333f,-0.0104f,-0.0000f,0.9910f},{-0.1915f,-0.0127f,0.0000f,0.9814f},{-0.1410f,-0.0094f,0.0000f,0.9900f}}},false,true};
 const auto Is=[&](const TCHAR* N){return Model.Contains(N);};
 return Is(TEXT("pub_pint"))?&Glass:Is(TEXT("P_tin_mug"))||Is(TEXT("Sets/P_cup"))?&Mug:Is(TEXT("P_flashlight"))?&Torch:Is(TEXT("P_arsenal_key"))?&Key:Is(TEXT("Sets/P_note"))?&Note:Is(TEXT("P_handheld"))||Is(TEXT("Sets/P_radio"))?&Radio:Is(TEXT("P_blueprint_roll"))?&Roll:nullptr;
}
static FVector Side_(int32 s,const FVector& V){return s?V:FVector(V.X,-V.Y,V.Z);}
static FQuat Side_(int32 s,const FQuat& Q){return s?Q:FQuat(-Q.X,Q.Y,-Q.Z,Q.W);}
static FQuat4f Side_(int32 s,const FQuat4f& Q){return s?Q:FQuat4f(-Q.X,Q.Y,-Q.Z,Q.W);}
// A thing that is alike on both sides of one of its axes can be turned into the left hand instead of being mirrored.
static FQuat TurnIn(int32 s,const FHeldShape& K){const FVector Z=Side_(s,K.Turn.GetAxisZ());return s?K.Turn:K.Sides?FRotationMatrix::MakeFromYZ(Side_(s,K.Turn.GetAxisY()),Z).ToQuat():FRotationMatrix::MakeFromXZ(Side_(s,K.Turn.GetAxisX()),Z).ToQuat();}
