"""What the bosses sound like: how each arrives, two beds for each fight, the Motorman's current and the Operator's aim.
python boss_sounds.py [Name Name...]     Any Python with numpy; no names builds everything. Every file is measured afterwards.
Bring them in with sounds_only.py, which takes whatever is new in Sounds.

Real recordings only, nothing sung or beeped: the first boss sounds had a two-note klaxon, a synthetic whistle and a horn sliding up and down, and
they read as placeholders. A rise is made by more of something and closer together, never by a climbing note.
  steel, brakes, couplings   the CC0 subway and freight recordings listed in ../Transit/sources.txt, as WAVs in RAIL
  current                    snaps cut from real metal, shots and thunder (arc and tear in dread_sounds.py)
  voices, boots              Blackwood/Audio (Sonniss)      wind, thunder, power lines   SKY (Sonniss, weather-sources.txt)
  blows                      gun shots slowed down, GUN (Sonniss)      echoes   Horn (CC0)"""
import os, sys
import numpy as np
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode=True
import dread_sounds as d
from dread_sounds import R, T, SKY, GUN, rec, rate, mono, wide, top, lev, eq, band, low, high, dirt, room, add, fade, ring, pts, punch, slow, even, bend, cloud, metal, wood, ground, shot, tail, crack, boom, voice, air, arc, tear, onset, save, sound, SPEC, MAKE
RAIL=os.environ.get("RAIL","D:/StayLitTransit/recordings/wav")
if os.environ.get("VOX"): d.VOX=os.environ["VOX"] # the recordings are not in the repository
def horn(id,a=0,b=1e3): return rec(RAIL,id,a,b-a)
d.horn=horn # the same recordings the tunnel echo comes from, without starting Blender to read them
def rail(name,a=0,l=60): return rec(RAIL,name,a,l)
def flatten(x,over=1.3):
    """Takes the singing out of squealing steel and whistling wind: a few times a tenth of a second, whatever stands far above its neighbours is
    pulled down to them. What is left is the scrape."""
    st=x.ndim==2; x=x if st else x[:,None]; n=4096; h=1024; w=np.sin(np.pi*(np.arange(n)+.5)/n); m=len(x); x=np.pad(x,((n,n),(0,0))); y=np.zeros_like(x); f=np.log(np.arange(n//2+1)+6.); g=np.linspace(f[0],f[-1],90); at=np.searchsorted(g,f).clip(0,89); c=np.maximum(1,np.bincount(at,minlength=90)); k=np.hanning(9); k/=k.sum()
    for i in range(0,len(x)-n,h):
        X=np.fft.rfft(x[i:i+n]*w[:,None],axis=0); a=np.sqrt((np.abs(X)**2).mean(1)); e=np.exp(np.bincount(at,np.log(a+1e-9),90)/c); e=np.interp(f,g,np.convolve(np.pad(np.where(np.bincount(at,minlength=90)>0,e,0),4,"edge"),k,"valid")); y[i:i+n]+=np.fft.irfft(X*np.minimum(1,e*over/(a+1e-12))[:,None],n,axis=0)*w[:,None]*h/n*2
    y=y[n:n+m]; return y if st else y[:,0]
def growl(x,hz=60,deep=.8,power=2):
    """Moving air or steel chopped by the mains, as a failing transformer does it."""
    g=1-deep+deep*np.abs(np.sin(np.pi*hz*np.arange(len(x))/R))**power; return x*d.col(g,x)
def slam(k=0,by=.6): x=top(rail("675302",(1.05,1.55,3.55)[k%3],1.1)); return fade(punch(rate(x[onset(x,.4):],by),.28,.03),.0005,.2) # two freight cars meeting
def blow(i=0,by=.38,hi=260): return top(punch(eq(rate(shot("Shotgun",i),by),low(hi,12)),.16))
def scrape(a,l,by,src="181868"): x=flatten(rail(src,a,l),1.1); return top(even(rate(x,by),.3,.6,False))
def groan(l,by=.5,at=13.): x=flatten(rail("661169",at,l*by+.2),1.6); return top(even(eq(rate(x,by),((40,-20),(90,0),(1500,0),(4000,-14))),.4,.6,False))[:int(l*R)] # a whole train giving way, slowly
def fire(s,seed=0,hz=(60,900)):
    """A furnace: moving air without its own colour, heavy at the bottom, flickering, with coals cracking in it."""
    x=flatten(np.concatenate([air(min(8.,s-k*8+.2),(seed+k)%3) for k in range(int(np.ceil(s/8)))])[:int(s*R)],1.1); q=np.random.default_rng(400+seed); g=.35+.65*slow(s,max(6,int(s*11)),401+seed)**1.3*(.5+.5*slow(s,max(4,int(s*3)),402+seed)); y=eq(x,((25,-20),(hz[0],0),(200,2),(hz[1],-5),(2600,-20),(8000,-46))); y=lev(y,-20)*g[:,None]
    c=np.zeros((int(s*R),2))
    for k in range(int(s*9)): add(c,top(d.snaps()[q.integers(len(d.snaps()))]),q.random()*max(.01,s-.02),q.uniform(.05,1)**2.2,q.uniform(-.8,.8))
    return y+lev(c,-33)
def breath(i,by,s): v=mono(rate(voice(i),by)); return fade(np.resize(v,int(s*R)) if len(v)>=s*R else np.pad(v,(0,int(s*R)-len(v))),.05,.2)

# ================ how each arrives. Heard flat, over a roll of thunder, as the name comes up.
@sound("BossIn4","hit",7.5)
def _(n,i): # the brakes of something with nobody left to stop it; the couplings run in one behind another; then all the current at once
    s=7.6; x=np.zeros((int(s*R),2)); b=scrape(3,2.4,.52)[:int(3.4*R)]; b2=scrape(19,2.6,.40)[:int(3.4*R)]; e=pts(3.4,(0,0),(.5,.25),(2.2,1),(3.05,.8),(3.4,0))[:,None]
    add(x,wide(b)[:len(e)]*e[:len(b)],0,.40,-.3); add(x,wide(b2)[:len(e)]*e[:len(b2)],.05,.42,.35); g=groan(3.6,.42); add(x,g*pts(len(g)/R,(0,0),(1.4,.7),(3,1),(3.6,0))[:len(g),None],0,.45)
    for k,(at,by,v,p) in enumerate(((3.18,.62,.75,-.7),(3.36,.55,.8,-.1),(3.52,.50,.9,.4),(3.74,.40,1.2,0))): add(x,slam(k,by),at,v,p); add(x,wide(blow(k%4,.36)),at,.5*v,p*.3)
    add(x,wide(top(eq(rate(boom()[:3*R],.62),low(300,12)))),3.74,.75); z=arc(2.8,pts(2.8,(0,1),(.35,.95),(.9,.35),(2.8,.02)),301); add(x,wide(top(z)),3.78,.42,.25); add(x,wide(tear(.7,1,.5)*np.exp(-T(.7)/.24)),3.78,.5,-.25)
    f=growl(groan(3.2,.30,16.),60,.7); add(x,f*pts(len(f)/R,(0,0),(.3,.8),(3.2,0))[:len(f),None],4.0,.42); save(n,room(dirt(x,1.6),.45,dull=2600)[:int(7.5*R)],end=1.6)
@sound("BossIn5","hit",6)
def _(n,i): # an iron door thrown open and the fire behind it getting air
    s=6; x=np.zeros((int(s*R),2)); h=wide(scrape(27,1.,.45)); add(x,h[:int(.9*R)]*np.linspace(.1,1,min(len(h),int(.9*R)))[:,None]**2,0,.35); add(x,slam(0,.45),.9,1.1); add(x,wide(top(punch(rate(metal(0),.33),.3))),.9,.9); add(x,wide(blow(1,.33)),.9,.8)
    f=fire(5,3); f=f*pts(5,(0,0),(.18,1),(.7,.75),(1.3,.95),(3,.5),(5,0))[:,None]; add(x,top(dirt(f,2.5)),.95,.85); v=mono(rate(voice(7),.44)); v=growl(v,23,.35); add(x,wide(top(dirt(v,3))),1.7,.42); save(n,room(dirt(x,1.6),.3,"hall",3000)[:int(s*R)],end=1.4)
@sound("BossIn3","hit",7)
def _(n,i): # guns a long way off that stopped years ago, wind in the wires, and a hatch
    s=7; x=np.zeros((int(s*R),2)); w=eq(even(rec(SKY,"w_wires",61,s+.1),.6,.6,False)[:int(s*R)],band(90,900)); w=flatten(w); add(x,lev(w,-24)*pts(s,(0,0),(1.2,1),(5,.8),(7,0))[:,None],0,1)
    for k,(at,v,p) in enumerate(((.35,.55,-.7),(1.32,.7,.6),(2.05,1.,0))): y=np.zeros((int(3.4*R),2)); add(y,wide(blow(k,.30,420)),0,1.); add(y,rate(tail("Shotgun",k%2),.45),.03,.5); y=eq(y,((30,-10),(50,0),(500,-3),(1800,-18),(5000,-40))); add(x,top(y),at,v,p)
    add(x,wide(top(punch(rate(metal(1),.42),.22))),2.75,.9); add(x,slam(1,.8),2.78,.5); add(x,wide(top(rate(rec(GUN,"SlidePistol",.36,.5),.5))),3.5,.55,.2); v=mono(rate(voice(8),.46)); add(x,wide(top(dirt(eq(v,band(120,1900,18)),3))),4.1,.38); save(n,room(dirt(x,1.5),.5,"hall",2200)[:int(s*R)],end=1.6)
@sound("BossIn6","hit",6)
def _(n,i): # a breath drawn in through far too much throat, a door off its hinges, and she is in the room
    s=6; x=np.zeros((int(s*R),2)); b=mono(rate(voice(9),.62))[::-1]; b=b[-int(1.5*R):]; add(x,wide(top(b))*np.linspace(0,1,len(b))[:,None]**1.6,.1,.55); r=eq(tail("Shotgun",0)[:int(1.2*R)][::-1],band(120,900,18)); add(x,top(r)*np.linspace(0,1,len(r))[:,None]**2,.4,.3)
    at=1.62; add(x,wide(top(punch(rate(wood(0),.42),.2))),at,1.); add(x,wide(top(punch(rate(metal(0),.5),.12))),at+.03,.5,.4); add(x,wide(blow(2,.36)),at,.9)
    for v,by,g,t,p in ((7,.66,1,0,-.3),(8,.58,.9,.03,.35),(5,.47,.8,.05,0),(6,.74,.5,.5,.6),(7,.40,.6,.6,-.5)): y=mono(rate(voice(v),by)); y=y[onset(y,.2):]; add(x,wide(lev(fade(y,.004,.25),-15)),at+.12+t,g,p)
    save(n,room(dirt(x,2.),.55,"hall",2600)[:int(s*R)],end=1.6)

# ================ the beds. Low is always there; Hot comes up before and during his moves, and never quite leaves in the second half.
def drops(x,make,count,seed,lo=.4,hi=1.):
    """Single things happening somewhere in a loop, never evenly."""
    q=np.random.default_rng(seed); s=len(x)/R
    for k in range(count): add(x,wide(make(k,q)),(k+q.uniform(.1,.9))*s/count,q.uniform(lo,hi),q.uniform(-.9,.9),True)
    return x
@sound("Boss4Low","loop",16,-22)
def _(n,i): # the dead line: power lines in the wind, the weight of the tunnel, a spark, steel letting go somewhere
    s=16; w=ring(rec(SKY,"w_power",30,s+3),s,3); w=even(eq(w,((30,-20),(60,0),(420,0),(1200,-16),(4000,-34)),True),.8,.7); u=even(eq(ring(rec(SKY,"t_deep",0,s+3),s,3),band(28,110),True),1.2,.95); q=np.random.default_rng(5)
    hum=growl(eq(even(ring(rail("587514",30,s+3),s,3),.5,.8),band(70,700),True),60,.75)*(.25+.75*slow(s,11,310))[:,None]; x=lev(w,-23)+lev(u,-22)+lev(hum,-27)
    z=np.zeros((s*R,2)); drops(z,lambda k,q:top(arc(.35,pts(.35,(0,1),(.12,.5),(.35,0)),320+k)),7,31,.15,1); g=np.zeros((s*R,2)); drops(g,lambda k,q:fade(groan(2.4,.34,12+2.2*k),.6,1.),3,32,.6,1.)
    x+=lev(z,-33)+lev(g,-29); save(n,room(eq(x,((22,-24),(36,0),(6000,0),(12000,-10)),True),.35,wrap=True,dull=1800),True,-22)
@sound("Boss4Hot","loop",8,-19)
def _(n,i): # the train that is him: motors straining, wheels over broken joints, current climbing the walls
    s=8; m=even(ring(rail("213891",56,s*.8+2),s*.8,2),.4,.85); m=rate(m,.8)[:s*R]; m=np.pad(m,((0,s*R-len(m)),(0,0)),"wrap"); m=dirt(eq(growl(m,60,.45),((30,-14),(55,0),(1400,0),(4000,-10),(10000,-26)),True),2.6); j=np.zeros((s*R,2)); q=np.random.default_rng(9)
    for b in range(10): # joints: a pair of axles, never quite in time
        t=(b+q.normal(0,.05))*.8
        for dt,v in ((0,1),(.15,.7)): add(j,wide(top(punch(rate(metal(b+int(dt>0)),.40),.09))),t+dt,v*q.uniform(.7,1),(-.35,.35)[b%2],True); add(j,wide(blow(b%4,.36,200)),t+dt,v*.8,0,True)
    z=arc(s,.18+.6*slow(s,13,330)**2,331,True); f=wide(scrape(8,3.6,.42)); h=np.zeros((s*R,2)); add(h,fade(f[:int(5*R)],2.,2.),1.5,1,.3,True)
    x=lev(m,-19)+lev(j,-18)+lev(wide(z),-29)+lev(h,-31); save(n,room(dirt(x,1.7),.3,wrap=True,dull=2400),True,-19)
@sound("Boss5Low","loop",12,-22)
def _(n,i): # a fire behind iron, and the iron
    s=12; f=ring(fire(s+2,7,(45,420)),s,2); u=even(eq(ring(rec(SKY,"t_deep",2,s+3),s,3),band(28,100),True),1.2,.95); g=np.zeros((s*R,2)); drops(g,lambda k,q:punch(rate(metal(k),.30+.05*k),.25),4,41,.3,1.); drops(g,lambda k,q:fade(groan(1.8,.40,17+k),.4,.8),2,42,.8,1.)
    save(n,room(lev(f,-20)+lev(u,-24)+lev(g,-29),.3,"hall",2000,True),True,-22)
@sound("Boss5Hot","loop",8,-19)
def _(n,i): # bellows: the fire is drawn, holds, and comes again, a little late each time
    s=8; f=ring(fire(s+2,17,(60,1500)),s,2); e=np.zeros(s*R); t=T(s)
    for at,w in ((.9,.7),(2.95,.8),(5.1,.65),(7.0,.75)):
        for o in (-s,0,s): e+=np.exp(-((t-at-o)/w)**2*1.8)
    x=lev(dirt(f,2.4)*(.30+.7*e)[:,None],-19); j=np.zeros((s*R,2)); [add(j,wide(blow(k,.30,170)),at-.35,1,0,True) for k,at in enumerate((.9,2.95,5.1,7.0))]; [add(j,wide(punch(rate(metal(k),.36),.2)),at-.33,.5,(-.4,.4)[k%2],True) for k,at in enumerate((.9,2.95,5.1,7.0))]
    save(n,room(dirt(x+lev(j,-21),1.6),.25,"hall",3000,True),True,-19)
@sound("Boss3Low","loop",16,-22)
def _(n,i): # wind in dead wires over an empty post; a line slapping its mast
    s=16; w=flatten(ring(rec(SKY,"w_wires",80,s+3),s,3)); w=even(eq(w,((50,-20),(90,0),(900,0),(2500,-16),(8000,-36)),True),.8,.5)*(.35+.65*slow(s,9,51))[:,None]; u=even(eq(ring(rec(SKY,"w_attic",12,s+3),s,3),band(30,130),True),1,.8); g=np.zeros((s*R,2)); drops(g,lambda k,q:punch(rate(metal(k),q.uniform(.55,.8)),.07),9,52,.15,1.); drops(g,lambda k,q:top(eq(rate(tail("Shotgun",k%2),.4),low(300,12))),3,53,.7,1.)
    save(n,room(lev(w,-21)+lev(u,-21)+lev(g,-28),.4,"hall",2200,True),True,-22)
@sound("Boss3Hot","loop",8,-19)
def _(n,i): # shelling that walks closer: heavy, uneven, with the ground answering
    s=8; x=np.zeros((s*R,2)); q=np.random.default_rng(61)
    for k,(at,v) in enumerate(((.15,1),(.72,.5),(1.7,.8),(2.15,.45),(3.3,.95),(4.45,.6),(4.8,.85),(6.1,.7),(7.05,.9),(7.4,.5))): add(x,wide(blow(k%4,(.30,.34,.38,.32)[k%4],320)),at,v,q.uniform(-.6,.6),True); add(x,wide(top(punch(eq(rate(ground(k),.42),low(500,12)),.09))),at+.07,.5*v,q.uniform(-.6,.6),True); add(x,top(eq(rate(tail("Shotgun",k%2)[:R],.5),low(600,12))),at+.02,.22*v,0,True)
    w=flatten(ring(rec(SKY,"w_wires",110,s+2),s,2)); w=even(eq(w,band(140,1300),True),.5,.6); u=even(eq(ring(rec(SKY,"w_harsh",6,s+2),s,2),band(35,200),True),.5,.8); save(n,room(dirt(lev(x,-18)+lev(w,-26)+lev(u,-23),1.7),.4,"hall",2000,True),True,-19)
@sound("Boss6Low","loop",12,-22)
def _(n,i): # something large breathing in a building that has stopped
    s=12; v=np.concatenate([mono(voice(k)) for k in (9,10,5,8)]); b=even(eq(cloud(v,s,1.1,26,.36,71),band(60,520),True),.6,.6); t=T(s); e=(.5-.5*np.cos(2*np.pi*(t/s*4+.10*np.sin(2*np.pi*t/s))))**1.5; a=even(eq(ring(rec(SKY,"w_attic",30,s+3),s,3),band(35,240),True),1,.8); w=eq(cloud(v,s,.16,90,.7,72),band(400,2600),True)
    save(n,room(lev(b*(.12+.88*e)[:,None],-21)+lev(a,-24)+lev(w*(.2+.8*e)[:,None],-33),.5,"hall",1700,True),True,-22)
@sound("Boss6Hot","loop",8,-19)
def _(n,i): # the same throat at a run, and the walls taking her weight
    s=8; v=np.concatenate([mono(voice(k)) for k in (6,7,8,5)]); b=even(cloud(v,s,.5,46,.52,81),.4,.6); b=dirt(eq(b,((60,-16),(110,0),(1800,0),(5000,-14),(11000,-34)),True),2.4); x=np.zeros((s*R,2)); q=np.random.default_rng(82)
    for k in range(18): at=.2+(k+q.normal(0,.06))*s/18; add(x,wide(top(punch(eq(rate(ground(k),.44),low(380,12)),.07))),at,q.uniform(.6,1),(-.3,.3)[k%2],True); add(x,wide(blow(k%4,.42,170)),at,.6*q.uniform(.5,1),0,True)
    p=np.zeros((s*R,2)); drops(p,lambda k,q:punch(rate(wood(k),.5),.09),5,83,.5,1.); save(n,room(dirt(lev(b,-21)+lev(x,-19)+lev(p,-26),1.7),.35,"hall",2600,True),True,-19)

# ================ the Motorman's current. Nothing here slides up or down; it gathers.
@sound("MotorMark0 MotorMark1 MotorMark2","hit",1.25)
def _(n,i): # the floor is live: a tick as it takes hold, then more and more of it until it comes down. The game stretches it to the warning's own length.
    s=1.25; u=T(s)/s; q=340+i; x=lev(arc(s,.10+.88*u**1.5,q),-20)*(.18+.82*u**1.3); g=mono(rail("587514",44+3*i,s+.1))[:len(u)]; g=growl(eq(g,((60,-14),(110,0),(1300,0),(4000,-14))),50,.92,3); x+=lev(g,-23)*(.10+.90*u**2); r=mono(eq(rec(SKY,"t_deep",1+i,s+.1),band(45,190)))[:len(u)]; x+=lev(r,-23)*u**1.6
    t=top(punch(rate(metal(i),.85),.02)); add(x,t[:int(.15*R)],0,.16); add(x,top(d.snaps()[i*3]),0,.4); save(n,dirt(x,2.2),stereo=False,trim=False,end=.004)
def wind(n,parts,s=1.):
    x=np.zeros((int(s*R),2)); [add(x,wide(p),at,g,pan) for p,at,g,pan in parts]; save(n,mono(room(dirt(x,2.),.18,dull=3000))[:int(s*R)],stereo=False,trim=False,end=.01)
@sound("MotorWind0","hit",1.)
def _(n,i): # the fans: a shoe dragged along the rail towards you, dry and flat
    u=T(1.); g=scrape(12,.9,.55)[:R]; g=wide(g)[:R]; wind(n,((g*(.25+.75*u[:len(g)]**1.4)[:,None],0,.75,0),(top(arc(1.,.35+.6*u,361)),0,.38,0),(slam(1,.7)[:R//2],.0,.6,0),(blow(0,.4),0,.6,0)))
@sound("MotorWind1","hit",1.)
def _(n,i): # the rings: the ground draws breath. All weight, no edge.
    u=T(1.); b=eq(rate(boom()[:int(.8*R)],.7),low(320,12))[:R][::-1]; g=growl(eq(rail("213891",60,1.1)[:R],band(45,420)),40,.7); wind(n,((top(b),1-len(b)/R,.9,0),(top(g)*(.1+.9*u[:len(g)]**2)[:,None],0,.7,0),(top(arc(1.,.05+.35*u**3,371)),0,.2,0),(blow(2,.32,170),0,.5,0)))
@sound("MotorWind2","hit",1.)
def _(n,i): # the strikes: it goes up the walls and along the pipes overhead
    x=np.zeros(R); q=np.random.default_rng(38)
    for k in range(13): add(x,top(punch(rate(metal(k),q.uniform(1.0,1.5)),.022)),.93*((k+q.random()*.7)/13)**.75,(.35+.65*k/13)*q.uniform(.6,1)); add(x,top(arc(.07,1.,380+k)),.93*((k+q.random()*.7)/13)**.75,.6*q.uniform(.5,1))
    t=tear(.95,3,.6)*np.linspace(.1,1,int(.95*R))**1.6; wind(n,((x,0,.8,0),(t,0,.45,0),(blow(3,.42),0,.4,0)))
@sound("MotorWave","hit",1.1)
def _(n,i): # a ring let go: one blow, and the crackle runs away from it along the floor
    s=1.15; u=T(s); x=np.zeros(len(u)); add(x,mono(blow(0,.36)),0,1.); add(x,mono(top(punch(eq(rate(boom()[:R],.8),low(700,12)),.16))),0,.7); add(x,top(punch(mono(rate(metal(1),.42)),.10)),0,.6); z=arc(s,np.clip(1.05*np.exp(-u/.55),0,1),391); k=np.clip(u/.7,0,1); x+=top(z)*(1-k)*.55+top(eq(z,low(1300,12)))*k*.4*np.exp(-u/.5); add(x,tear(.6,2,1.4)*np.exp(-T(.6)/.2),0,.45)
    save(n,mono(room(dirt(x,2),.4,dull=2600))[:int(1.1*R)],stereo=False,end=.35)
@sound("MotorArc0 MotorArc1","hit",1.)
def _(n,i): x=np.zeros(int(1.1*R)); add(x,tear(.45,4+i,.4+.6*i)*np.exp(-T(.45)/.11),0,1.); add(x,top(arc(.8,pts(.8,(0,1),(.15,.8),(.4,.3),(.8,0)),401+i)),0,.7); add(x,mono(blow(i,.55,500)),0,.6); add(x,top(punch(mono(rate(metal(i),.75)),.04)),0,.35); save(n,mono(room(dirt(x,2),.4,dull=3400))[:R],stereo=False,end=.4)
@sound("MotorJump0 MotorJump1","hit",.9)
def _(n,i): # gone from there, here: the air shuts behind him. The blow is at .35 s, where it always was.
    x=np.zeros(int(1.1*R)); m=int(.345*R); g=np.linspace(0,1,m)**2.2; b=mono(tail("Shotgun",i))[:int(.4*R)][::-1][-m:]; x[:m]+=(top(b)*.6+top(arc(.345,np.linspace(.15,1,m),410+i))[:m]*.5)*g; at=.35; add(x,mono(blow(i+1,.5,500)),at,1.); add(x,mono(slam(i,.75)),at,.7); add(x,tear(.3,i,.9)*np.exp(-T(.3)/.09),at,.7); add(x,top(arc(.45,np.exp(-T(.45)/.14),415+i)),at,.5)
    save(n,mono(room(dirt(x,2.),.35,dull=3000))[:int(.9*R)],stereo=False,trim=False,end=.25)
@sound("MotorCall","hit",4)
def _(n,i): # before the lights go: he bellows down the tunnel, and every brake on the line answers
    s=4; x=np.zeros((int(s*R),2))
    for v,by,g,t,p in ((7,.50,1,0,0),(8,.42,.9,.02,-.3),(5,.36,.8,.04,.3),(6,.62,.5,.0,0)): y=mono(rate(voice(v),by)); y=y[onset(y,.25):][:int(2.2*R)]; add(x,wide(lev(dirt(growl(fade(y,.004,.3),60,.35),4),-15)),t,g,p)
    b=wide(scrape(30,1.5,.5)); add(x,fade(b[:int(2.8*R)],.35,1.2),.25,.42,-.4); b=wide(scrape(4,1.3,.4)); add(x,fade(b[:int(2.8*R)],.5,1.2),.4,.4,.5); add(x,slam(2,.5),0,.7); add(x,wide(blow(1,.33)),0,.7); a=top(rail("675302",3.72,2.)); add(x,fade(eq(a,((200,-12),(600,0),(4000,0),(9000,-12))),.01,1.2),1.6,.22,.2)
    save(n,mono(room(dirt(x,1.8),.9,dull=2400))[:int(s*R)],stereo=False,end=1.2)
# ================ the Foreman's fire and the Operator's gun
@sound("FirePuff0 FirePuff1 FirePuff2","hit",.9)
def _(n,i): s=.9; f=fire(s,20+i,(70,1300))*pts(s,(0,0),(.05,1),(.25,.6),(.9,0))[:,None]; x=mono(top(dirt(f,2.6))); add(x,mono(blow(i,.42,200)),0,.55); save(n,x,stereo=False,end=.2)
@sound("GunSeek","hit",1.3)
def _(n,i): # he shoulders it: webbing, a safety catch, one breath behind a mask
    x=np.zeros(int(1.4*R)); add(x,top(mono(rate(rec(GUN,"SlidePistol",.36,.35),.62))),0,.8); add(x,top(punch(mono(rate(metal(0),1.1)),.02)),.02,.4); add(x,top(punch(mono(rate(ground(1),1.2)),.04)),.0,.4); b=mono(eq(air(.8,2),((150,-14),(420,0),(900,0),(2600,-14),(7000,-34)))); add(x,top(b)*np.sin(np.pi*np.linspace(0,1,len(b))**.7)**1.5,.42,.5); save(n,mono(room(x,.15,"hall",3500))[:int(1.3*R)],stereo=False,end=.3)
@sound("GunLock","hit",.8)
def _(n,i): # and has you: a bolt driven home, steel taking the strain
    x=np.zeros(int(.9*R)); add(x,top(mono(rate(rec(GUN,"SlidePistol",.38,.4),.5))),0,.9); add(x,top(punch(mono(rate(metal(1),.62)),.05)),0,.9); add(x,mono(blow(3,.5,300)),0,.7); g=mono(groan(.75,.9,15.)); add(x,top(g)*np.linspace(.1,1,len(g))**1.5,.1,.4); save(n,mono(room(dirt(x,1.8),.15,"hall",3500))[:int(.8*R)],stereo=False,trim=False,end=.03)

def singing(x):
    """The share of the sound that is one clean note at a time: a klaxon or a sine is over .6, rail squeal near .4, a blow under .3."""
    m=mono(x); n=3072; v=[]; e=[]
    for a in range(0,len(m)-n,n//2): p=np.abs(np.fft.rfft(m[a:a+n]*np.hanning(n),n*4))**2; p[:np.searchsorted(np.fft.rfftfreq(n*4,1/R),200)]=0; k=int(p.argmax()); e.append(p.sum()); v.append(p[max(0,k-8):k+9].sum()/(p.sum()+1e-15))
    v=np.array(v); e=np.array(e); return float((v*e).sum()/e.sum())
MINE=[n for n in SPEC if SPEC[n] and MAKE[n][0].__module__==__name__]
if __name__=="__main__":
    import time, wave
    names=[a for a in sys.argv[1:] if a in MINE] or MINE
    for n in names:
        t0=time.time(); fn,i=MAKE[n]; fn(n,i); r=d.measure(n)
        with wave.open(os.path.join(d.OUT,n+".wav")) as w: x=np.frombuffer(w.readframes(w.getnframes()),"<i2").reshape(-1,w.getnchannels())/32768.
        print("%-11s %5.2f s  peak %5.1f  rms %5.1f  note %.2f  bands %s  %s  (%.0f s)"%(n,r["s"],r["peak"],r["rms"],singing(x)," ".join("%.0f"%b for b in r["bands"]),", ".join(r["bad"]) or "ok",time.time()-t0),flush=True)
