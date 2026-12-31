// What the old man says. Phrases are spoken one by one: [text, pause after in s, options]. ph: written in phonemes. call: how far the first words are drawn out.
export const VOICE={am_santa:.5,am_onyx:.5}
const AB=[['ˈɔːːl əbˈɔːːɹd! ˈɔːːl əbˈɔːːɹd! lˈæst kˈɔːl!',.2,{ph:1,call:[1.4,1.15]}]]
export const LINES={
 Board_4:[...AB,['Leaving Harrow Street!',.16],["The last train out, and I do mean the last!",0]],
 Board_6:[...AB,['Leaving Blackridge!',.16],['Leave your umbrellas, and leave the slow ones!',0]],
 Board_5:[...AB,['Leaving Pinewood!',.16],['No smoking! This town has smoked enough!',0]],
 Board_3:[...AB,['Leaving Skybreak Relay!',.16],["Miss it, and we will find you in the spring!",0]],
 Boss_4:[['Harrow Street!',.3],['Your train is on its way!',.32],['Put the big one down, and I will stop for you!',0]],
 Boss_6:[['Blackridge!',.3],['Your train is on its way!',.32],['Get that big fellow off my line!',0]],
 Boss_5:[['Pinewood!',.3],['Your train is on its way!',.32],['Drop the big one, or I roll right through!',0]],
 Boss_3:[['Skybreak Relay!',.3],['Your train is coming up the mountain!',.32],['Finish the big one first!',0]],
 Last_4:[['Harrow Street! Fifteen seconds!',.26],['Move your feet!',0]],
 Last_6:[['Blackridge! Fifteen seconds!',.26],['Run like the rain is chasing you!',0]],
 Last_5:[['Pinewood! Fifteen seconds!',.26],['Run like it is still burning!',0]],
 Last_3:[['Skybreak! Fifteen seconds!',.26],['I do not wait for cold feet!',0]],
 Lost:[['Nobody?',.75],['Then I will come round again.',0]],
 Arrive_4:[['Now arriving at Harrow Street.',.42],['Mind the gap.',.34],['Mind everything else.',0]],
 Arrive_6:[['Now arriving at Blackridge.',.42],['It is raining.',.36],['That is the good news.',0]],
 Arrive_5:[['Now arriving at Pinewood.',.42],['If you smell smoke,',.18],['that is just Pinewood.',0]],
 Arrive_3:[['Now arriving at Skybreak Relay.',.42],['End of the line.',.34],['It bites, and so do they.',0]],
 Shut:[['Doors are closing.',.36],['Keep your fingers. You will need them.',0]],
 Ride0:[['There are no tickets tonight.',.42],['There is nobody left to check them.',0]],
 Ride1:[['If the lights go out, sit still.',.4],['They come back.',.5],['Usually.',0]],
 Ride2:[['Thirty years on this line.',.42],['Never once been early.',0]],
 Ride3:[['That bump was nothing.',.45],['It was somebody. But it was nothing.',0]],
 Ride4:[['The lost property is full.',.45],['It is mostly shoes.',0]],
 Ride5:[['The next stop is worse.',.45],['It is always worse.',0]]}
export const SHOUT=n=>/^(Board|Boss|Last|Lost)/.test(n)
