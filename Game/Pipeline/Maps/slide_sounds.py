"""The player's slide: down onto a hip, the scrape while it lasts, and back up.
python slide_sounds.py [Name Name...]     Any Python with numpy; no names builds everything. Bring them in with sounds_only.py.

Recordings: a soldier's boots and gear on concrete and metal, boots on ground, single splashes in a puddle (Blackwood/Audio, Sonniss, see
sources.json there; set VOX to the folder that has the WAVs), a pistol slide (GUN) and moving air (SKY). There is no recording of a slide among
them, so the scrape is hundreds of short pieces of those boots, laid over each other thickly and evenly, with heavy cloth under them.
The game fades a slide out in .12 s when it ends early, so the scrape is there from the first tenth of a second."""
import os, sys
import numpy as np
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode=True
import boss_sounds as b, dread_sounds as d
from dread_sounds import R, T, GUN, rec, rate, mono, top, lev, eq, band, low, high, add, fade, pts, punch, slow, save, sound, MAKE, SPEC, dirt, air, onset
def step(kind,i): return mono(d.hit(d.VOX,"Step%s%d"%(kind,i%2)))
def grit(kinds,s,seed,n=520,grain=(.018,.06)):
    """Boots dragging: small pieces from after each footfall, all brought to about one loudness, close enough together that none stands alone."""
    q=np.random.default_rng(seed); x=np.zeros(int((s+.1)*R)); src=[step(k,i)[int(.012*R):int(.34*R)] for k in kinds for i in (0,1)]
    for k in range(int(n*s)):
        y=src[q.integers(len(src))]; m=int(q.uniform(*grain)*R); a=int(q.integers(0,len(y)-m)); g=y[a:a+m]*np.hanning(m); add(x,lev(rate(g,q.uniform(.85,1.35)),-20)*q.uniform(.4,1),(k+q.random())/n)
    return d.flat(b.flatten(x[:int(s*R)],1.4)) # and without the boots' own weight, so each surface can be given its colour
def drag(s,seed,bright,dull,kinds,stick=26):
    """The scrape of a slide: bright and thick at speed, then slower, lower and quieter. bright and dull are its two ends, in filter points."""
    u=T(s)/s; g=grit(kinds,s,seed); a=lev(eq(g,bright),-20); z=lev(eq(rate(np.concatenate([g,g]),.62)[:len(u)],dull),-20); q=slow(s,int(s*stick),seed+1); r=slow(s,int(s*9),seed+2); w=np.clip(u*1.35,0,1)
    catch=1-(.25+.45*u)*q**2-.25*r # boots catch and let go, more so as he slows
    cloth=lev(eq(b.flatten(mono(air(s+.1,seed%3)))[:len(u)],((90,-16),(220,0),(900,0),(2600,-9),(7000,-26))),-20)*(.55+.45*slow(s,int(s*14),seed+3))
    e=pts(s,(0,0),(.045,1),(.35*s,.80),(.7*s,.42),(.93*s,.10),(s,0)); return (a*(1-w)**.7+z*w**.8*.9+cloth*.55)*catch*e
def down(i,hard="Concrete"): # a heel, then a hip and everything on the belt, a tenth of a second later
    x=np.zeros(int(.5*R)); add(x,top(punch(step(hard,i),.035)),0,.75); add(x,top(punch(eq(rate(step("Ground",i),.62),low(420,12)),.055)),.055,1.); add(x,top(punch(eq(rate(step("Wood",i),.8),band(90,700,12)),.04)),.06,.45); g=mono(rec(GUN,"SlidePistol",.40,.09)); add(x,eq(top(g),((700,-10),(1500,0),(5000,-4),(9000,-20))),.075,.12); add(x,eq(top(punch(step("Metal",i+1),.03)),band(500,4200,12)),.09,.18); return x
CON=((160,-14),(420,-2),(900,0),(2200,-1),(4500,-6),(8000,-13),(13000,-26)); CONLOW=((90,-10),(180,0),(600,0),(1500,-9),(4000,-24),(9000,-42))
def go(n,x,s): save(n,x[:int(s*R)],stereo=False,rmsdb=None,peak=-6,trim=False,end=.12)
@sound("SlideGo0 SlideGo1 SlideGo2","hit",1.7)
def _(n,i): x=np.zeros(int(1.8*R)); add(x,lev(drag(1.68-.06*(i==1),500+7*i,CON,CONLOW,("Concrete","Ground")),-24.),.02); add(x,down(i),0,.36); go(n,dirt(x,1.3),1.7)
@sound("SlideMetal0 SlideMetal1","hit",1.7)
def _(n,i): # the plate booms a little under him, and its edges tick past
    s=1.68; x=np.zeros(int(1.8*R)); m=drag(s,540+7*i,((160,-6),(330,0),(1600,0),(4200,-4),(9000,-14),(14000,-26)),((90,-8),(160,0),(600,0),(1900,-9),(6000,-28)),("Metal","Concrete"),32); add(x,lev(m,-24.),.02); q=np.random.default_rng(550+i); at=.10
    while at<1.35: add(x,top(punch(eq(rate(step("Metal",int(q.integers(2))),q.uniform(.8,1.15)),((150,-8),(300,0),(2600,0),(6000,-12))),.02)),at,.11*(1-at/1.6)*q.uniform(.5,1)); at+=(.075+.13*(at/1.4)**1.5)*q.uniform(.8,1.25)
    add(x,down(i,"Metal"),0,.36); go(n,dirt(x,1.3),1.7)
@sound("SlideWet0","hit",1.7)
def _(n,i): # concrete with a sheet of water on it: thrown up at once, then hissing off to the sides
    s=1.68; x=np.zeros(int(1.8*R)); w=mono(rec(d.VOX,"StepWater",0,25.8)); e=np.convolve(w**2,np.ones(2400)/2400,"same"); hits=[]
    for _k in range(9): a=int(e.argmax()); hits.append(top(w[max(0,a-1800):a+int(.42*R)])); e[max(0,a-R//2):a+R//2]=0
    q=np.random.default_rng(560); z=np.zeros(int(s*R)+R)
    for k in range(420): y=hits[q.integers(9)]; m=int(q.uniform(.03,.09)*R); a=int(q.integers(0,len(y)-m)); add(z,lev(rate(y[a:a+m]*np.hanning(m),q.uniform(.8,1.4)),-20)*q.uniform(.4,1),(k+q.random())*s/420)
    z=b.flatten(z[:int(s*R)],1.5); u=T(s)/s; spray=lev(eq(z,((250,-10),(600,0),(5000,0),(10000,-10))),-20)*pts(s,(0,0),(.05,1),(.4,.8),(1.1,.3),(s,0))
    add(x,lev(drag(s,565,CON,CONLOW,("Concrete","Ground")),-26.),.02); add(x,lev(spray,-24.),.02); add(x,fade(hits[0],.002,.1),.03,.30); add(x,fade(hits[1],.002,.1),.12,.16); add(x,down(1),0,.28); go(n,dirt(x,1.3),1.7)
@sound("SlideEnd0 SlideEnd1","hit",.36)
def _(n,i): # a boot found under him, pushed off, and the gear dropping back into place
    x=np.zeros(int(.5*R)); g=grit(("Concrete","Ground"),.2,580+i); add(x,lev(eq(g,CON),-22)*pts(.2,(0,0),(.03,.7),(.09,1),(.2,0)),0,.9); add(x,top(punch(step("Concrete",i+1),.045)),.105,.42); add(x,top(punch(eq(rate(step("Ground",i),.8),low(500,12)),.04)),.105,.28); add(x,eq(top(punch(step("Metal",i),.02)),band(700,5000,12)),.19,.09); add(x,eq(top(mono(rec(GUN,"SlidePistol",.41,.06))),band(900,5000,12)),.215,.07)
    save(n,x[:int(.36*R)],stereo=False,peak=-7,trim=False,end=.08)
MINE=[n for n in SPEC if MAKE[n][0].__module__==__name__]
if __name__=="__main__":
    import wave
    def show(p):
        with wave.open(p) as w: r=w.getframerate(); x=np.frombuffer(w.readframes(w.getnframes()),"<i2").reshape(-1,w.getnchannels()).mean(1)/32768.
        k=int(.05*r); e=[np.sqrt((x[a:a+k]**2).mean()) for a in range(0,len(x)-k,k)]; f=np.fft.rfftfreq(len(x),1/r); P=np.abs(np.fft.rfft(x))**2
        return "%.2f s  peak %5.1f  loudest 50 ms %5.1f  whole %5.1f  middle of the sound %4.0f Hz  every .2 s %s"%(len(x)/r,d.db(abs(x).max()),d.db(max(e)),d.db(np.sqrt((x**2).mean())),f[np.searchsorted(P.cumsum(),P.sum()/2)]," ".join("%.0f"%d.db(np.sqrt((x[a:a+4*k]**2).mean())) for a in range(0,len(x)-2*k,4*k)))
    for n in [a for a in sys.argv[1:] if a in MINE] or MINE: fn,i=MAKE[n]; fn(n,i); print("%-12s"%n,show(os.path.join(d.OUT,n+".wav")),flush=True)
    for n in ("StepAsh0","StepMetal0","StepWater1"): print("%-12s"%n,show(os.path.join(d.OUT,n+".wav")),"  (a footstep, to compare)")
