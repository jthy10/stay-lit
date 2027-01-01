"""The recorded sounds the campaign's scenes ask for: cut out of field recordings (all CC0, see SOURCES-score.md), trimmed, levelled, loops joined.
Run with Blender's Python:  python -I score_sfx.py <folder with the downloads> <ffmpeg.exe>.  Writes Sfx/<Name>.ogg, one channel, because every one of them has a place in the world.
Only cutting, fading, level and tone (low pass for what is far away). The one exception is DialTone, which is two steady tones in a real exchange too."""
import sys,os,subprocess,json,numpy as np
SRC,FF=sys.argv[1],sys.argv[2];HERE=os.path.dirname(os.path.abspath(__file__));OUT=HERE+"/Sfx";os.makedirs(OUT,exist_ok=True);R=44100
# name: recording, from, to, loudest 50 ms in dB, filter. L: a loop, its last second and a half laid over its beginning.
ONE={
"GlassSet":(235498,0,1.1,-20),"GlassClink":(404477,0,.8,-18),"StoolScrape":(485145,0,2.8,-18),"SirenPass":(882918,0,9.2,-15),"TvClick":(693861,0,.9,-18),"PalmOnGlass":(757520,0,1.2,-16),
"GlassBang":(406261,0,1.6,-13),"GlassCrack":(418194,0,.7,-15),"GlassBreakBig":(448004,0,4.1,-11),"ChairFall":(210443,0,1.3,-15),"DoorBolt":(217607,0,1.1,-16),"CrowdPanic":(491405,12.4,16.4,-14),
"CrowdFar":(675052,2.5,11,-18,"lowpass=f=2600"),"BodyFall":(417994,0,1.8,-14),"DoorPubOpen":(125958,0,1.95,-15),"BarefootWet":(197404,2.0,2.7,-18),"DripStand":(104348,1,3.6,-17),"SteamVent":(398077,.4,4,-16),
"StepsBallast":(565717,0,4.6,-17),"PaCrackle":(154654,1.8,3.4,-16),"KeyTurn":(553258,.1,1.3,-18),"LockerOpen":(442370,0,2.2,-16),"ShotgunTake":(620936,1.5,2.7,-17),"GunTake":(620936,4.4,5.4,-17),
"KeyTake":(440440,0,1,-19),"PaperOpen":(711853,0,2.2,-21),"PaperRoll":(447931,0,1.4,-19),"RadioHunt":(552160,2.6,6.4,-18),"RadioKey":(47646,0,.4,-19),"DoorPound":(550427,0,1.75,-12),
"Sizzle":(478800,0,.8,-18),"DoorHeavy":(385192,0,3.2,-15),"DoorWood":(527582,4.2,6.6,-16),"DoorOpen":(527582,0,2.6,-17),"SnowCreak":(665084,0,2.4,-17),"LaserOn":(557509,0,.6,-22),"MugSet":(426364,0,.5,-20),
"Tap":(838083,.1,.4,-21),"KnockDoor":(629987,0,.7,-15),"BedScrape":(735684,.4,3.6,-16),"CoilIn":(880839,.8,1.6,-16),"HeliDoor":(845142,0,2.6,-14),"FistMetal":(144510,0,1.0,-12),"StairBang":(880543,1.5,2.8,-11),
"Cup":(565917,1.75,2.5,-20),"LiftButton":(331212,.2,1.3,-22),"HeliIn":(437148,50,79,-14),"HeliOut":(330655,76,106,-14),"PhoneLift":(406233,0,.8,-19),"PhoneHang":(406233,2.3,3.3,-17),"PhoneKey":(502506,0,.15,-22),
"PhoneRing":(337658,0,2.1,-22),"PhoneDead":(453267,0,1.6,-22),"PiecePick":(128277,0,1.5,-18)}
LOOP={
"RainWindow":(81819,2,42,-24),"PubRoom":(237398,60,100,-25),"StreetHum":(721812,1,11.5,-30),"StationRoom":(154853,1,18,-32),"WindPines":(843927,30,75,-26),"FireBig":(698209,10,45,-22),"StoveFire":(532191,3,40,-27),
"ZapppHum":(616084,20.6,25.4,-25),"Rotor":(454051,5,35,-20),"RotorFar":(541482,30,70,-24,"lowpass=f=1500"),"HotelAir":(509477,30,70,-30),"HotelAlarm":(613650,5,45,-32,"lowpass=f=1200"),"CityWet":(723695,58,100,-26)}
def load(p,a,b,f=""):
    r=subprocess.run([FF,"-nostdin","-v","error","-i",p,"-af",(f+"," if f else "")+"atrim=%g:%g"%(a,b),"-ac","1","-ar",str(R),"-f","f32le","-"],capture_output=True);x=np.frombuffer(r.stdout,np.float32).astype(np.float64)
    if len(x)<R*.05: raise SystemExit("nothing in "+p+" "+r.stderr.decode()[:200])
    return x-x.mean()
def loud(x):
    k=int(.05*R);n=max(1,len(x)//k);return max(np.sqrt((x[i*k:(i+1)*k]**2).mean()) for i in range(n))
def save(n,x):
    r=subprocess.run([FF,"-nostdin","-v","error","-y","-f","f32le","-ar",str(R),"-ac","1","-i","-","-c:a","libvorbis","-q:a","7",OUT+"/"+n+".ogg"],input=x.astype(np.float32).tobytes(),capture_output=True)
    if r.returncode: raise SystemExit(r.stderr.decode())
only=set(sys.argv[3:]);tot=0
for n,v in {**ONE,**LOOP}.items():
    if only and n not in only: continue
    x=load("%s/%d.mp3"%(SRC,v[0]),v[1],v[2],v[4] if len(v)>4 else "");e=np.abs(x);note=""
    if n in ONE:
        top=e.max();on=np.nonzero(e>top*.05)[0];a=max(0,on[0]-int(.012*R));last=np.nonzero(e>top*.006)[0][-1];x=x[a:min(len(x),last+int(.05*R))].copy()
        i=min(len(x)//4,int((.5 if n.startswith("Heli") and n!="HeliDoor" else .004)*R));o=min(len(x)//3,int((3 if n=="HeliOut" else .02 if n=="PhoneRing" else .18)*R));x[:i]*=np.linspace(0,1,i);x[-o:]*=np.linspace(1,0,o)**1.5
        g=10**(v[3]/20)/loud(x);c=.84;g=min(g,2*c/np.abs(x).max());x*=g # a sharp tick may lean on the ceiling, by 6 dB at most
        if np.abs(x).max()>c: x=np.where(np.abs(x)<c*.6,x,np.sign(x)*(c*.6+c*.4*np.tanh((np.abs(x)-c*.6)/(c*.4))))
    else:
        k=int((.5 if n in("ZapppHum",) else 1.5)*R);h=np.linspace(0,np.pi/2,k);y=x[:-k].copy();y[:k]=x[:k]*np.sin(h)+x[-k:]*np.cos(h);x=y;s=np.sqrt((x**2).mean());g=min(10**(v[3]/20)/s,10**(-1.5/20)/np.abs(x).max());x*=g
        note="loop, step at the join %.5f against %.5f"%(abs(x[0]-x[-1]),np.abs(np.diff(x)).mean())
    save(n,x);tot+=len(x)/R;print("%-14s %6.2f s  peak %5.1f  loudest %5.1f  gain %+5.1f  %s"%(n,len(x)/R,20*np.log10(np.abs(x).max()),20*np.log10(loud(x)),20*np.log10(g),note))
# The song in the pub: William Thomas, about 1912, as it would come out of the small speaker over the bar. The recording is pubsong.mp3 beside the folder with the downloads.
if os.path.exists(SRC+"/../pubsong.mp3") and (not only or "PubSong" in only):
    x=load(SRC+"/../pubsong.mp3",0,179,"highpass=f=230,lowpass=f=4200");on=np.nonzero(np.abs(x)>np.abs(x).max()*.05)[0];x=x[max(0,on[0]-2000):on[-1]+R//2];x=x[:int(110*R)].copy();o=2*R;x[-o:]*=np.linspace(1,0,o);x*=min(10**(-23/20)/np.sqrt((x**2).mean()),.84/np.abs(x).max());save("PubSong",x);tot+=len(x)/R;print("PubSong %.1f s"%(len(x)/R))
# The dial tone of an American landline: 350 and 440 Hz together. Two seconds hold whole waves of both, so the loop has no seam.
if not only or "DialTone" in only:
    s=np.arange(2*R)/R;x=np.sin(2*np.pi*350*s)+np.sin(2*np.pi*440*s);x*=10**(-22/20)/np.sqrt((x**2).mean());save("DialTone",x);tot+=2;print("DialTone 2.0 s, loop")
print("%d s in all"%tot)
