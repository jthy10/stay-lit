// What the announcer says: plain station announcements, the kind everybody has heard. Phrases are spoken one by one: [text, pause after in s].
// Keep each under about seven seconds; the game never lets two run at once (Say in Train.inl). No jokes: that was tried, and it did not sound like a station.
export const VOICE={am_michael:.65,am_onyx:.35}
export const LINES={
 Board_4:[["This is Harrow Street.",0.32],["The train is now ready to board.",0.3],["All aboard, please.",0]],
 Boss_4:[["Your attention, please.",0.22],["The train now approaching is for passengers at Harrow Street.",0.24],["Please stand clear of the platform edge.",0]],
 Last_4:[["Your attention, please.",0.26],["The train now standing at Harrow Street will depart in fifteen seconds.",0]],
 Arrive_4:[["Now arriving at Harrow Street.",0.36],["Please mind the gap.",0]],
 Board_6:[["This is Blackridge.",0.32],["The train is now ready to board.",0.3],["All aboard, please.",0]],
 Boss_6:[["Your attention, please.",0.22],["The train now approaching is for passengers at Blackridge.",0.24],["Please stand clear of the platform edge.",0]],
 Last_6:[["Your attention, please.",0.26],["The train now standing at Blackridge will depart in fifteen seconds.",0]],
 Arrive_6:[["Now arriving at Blackridge.",0.36],["Please mind the gap.",0]],
 Board_5:[["This is Pinewood.",0.32],["The train is now ready to board.",0.3],["All aboard, please.",0]],
 Boss_5:[["Your attention, please.",0.22],["The train now approaching is for passengers at Pinewood.",0.24],["Please stand clear of the platform edge.",0]],
 Last_5:[["Your attention, please.",0.26],["The train now standing at Pinewood will depart in fifteen seconds.",0]],
 Arrive_5:[["Now arriving at Pinewood.",0.36],["Please mind the gap.",0]],
 Board_3:[["This is Skybreak Relay.",0.32],["The train is now ready to board.",0.3],["All aboard, please.",0]],
 Boss_3:[["Your attention, please.",0.22],["The train now approaching is for passengers at Skybreak Relay.",0.24],["Please stand clear of the platform edge.",0]],
 Last_3:[["Your attention, please.",0.26],["The train now standing at Skybreak Relay will depart in fifteen seconds.",0]],
 Arrive_3:[["Now arriving at Skybreak Relay.",0.36],["Please mind the gap.",0]],
 Lost:[["This train has now departed.",0.3],["Please wait for the next service.",0]],
 Shut:[["Please stand clear of the closing doors.",0]],
 Ride0:[["Please stand clear of the doors while the train is in motion.",0]],
 Ride1:[["Please remain seated during any loss of lighting.",0]],
 Ride2:[["Please report anything suspicious to a member of staff.",0]],
 Ride3:[["This is the Night Line, calling at all stations.",0]],
 Ride4:[["Please take all your belongings with you when leaving the train.",0]],
 Ride5:[["We apologize for tonight's delay.",0]]}
// spoken over the station's loudspeakers, after the two notes; the rest come from the small speaker in the car
export const SHOUT=n=>/^(Board|Boss|Last|Lost)/.test(n)
