"""Fear and boss sounds: tension beds, crowds, stings and the Motorman, made from real recordings.
python dread_sounds.py [Name Name...]     Any Python with numpy; no names builds everything. Every file is measured afterwards.

The recordings: zombie voices, boots and guns in Blackwood/Audio (Sonniss, see sources.json there), wind and thunder in
D:/StayLitWeather/raw (Sonniss, see weather-sources.txt), gun shots in D:/StayLitArsenal/pistol-sounds/src, and the train horns and
tunnel echoes in Horn (CC0, see Horn/sources.txt). Blender decodes the horn MP3s once into the cache folder.
Loops are built on a circle: whatever runs past the end lands on the beginning, echoes included, so there is no seam."""
import os, struct, subprocess, sys, time, wave
import numpy as np
R=48000; HERE=os.path.dirname(os.path.abspath(__file__)); OUT=os.path.join(HERE,"Sounds"); WORK=os.path.join(HERE,"..","..","..","Tools-local","maps","dread"); CACHE=os.path.join(WORK,"cache")
BLENDER=os.environ.get("BLENDER","C:/Users/jthy1/Documents/Codex/2026-12-21/new-chat/work/blender-4.5.18-windows-x64/blender.exe")
VOX=os.path.join(HERE,"..","Blackwood","Audio"); SKY="D:/StayLitWeather/raw"; GUN="D:/StayLitArsenal/pistol-sounds/src"; HORNS=("554501","577321","723526","846029","537673")
if "--decode" in sys.argv: # inside Blender
    import aud
    for h in HORNS: d=np.array(aud.Sound.file(os.path.join(HERE,"Horn",h+".mp3")).resample(R,True).data(),dtype=np.float32); np.save(os.path.join(CACHE,h+".npy"),d.reshape(len(d),-1))
    sys.exit()
os.makedirs(CACHE,exist_ok=True); rng=np.random.default_rng(1)

# ---- reading
def rate(x,by):
    """Play faster (by > 1: higher and shorter) or slower, without aliasing."""
    x=np.asarray(x,float)
    if by==1: return x
    p=256; x=np.concatenate([np.zeros((p,)+x.shape[1:]),x,np.zeros((p,)+x.shape[1:])]); n=len(x); m=max(2,int(round(n/by))); X=np.fft.rfft(x,axis=0); k=m//2+1; Y=np.zeros((k,)+x.shape[1:],complex); j=min(k,len(X)); Y[:j]=X[:j]
    y=np.fft.irfft(Y,m,axis=0)*m/n; q=int(p/by); return y[q:m-q]
_kept={}
def rec(folder,name,a=0,l=60):
    """One stretch of a recording at 48 kHz, stereo. Only the asked part is read from the disk."""
    key=(name,a,l)
    if key in _kept: return _kept[key].copy()
    with open(os.path.join(folder,name+".wav"),"rb") as f:
        f.read(12)
        while True:
            h=f.read(8); s=struct.unpack("<I",h[4:])[0]
            if h[:4]==b"fmt ": _,ch,sr,_,_,bits=struct.unpack("<HHIIHH",f.read(s+(s&1))[:16])
            elif h[:4]==b"data": break
            else: f.seek(s+(s&1),1)
        by=bits//8*ch; f.seek(min(s,int(a*sr)*by),1); d=f.read(max(0,min(s-int(a*sr)*by,int(l*sr)*by))); d=d[:len(d)//by*by]
    if bits==16: x=np.frombuffer(d,"<i2")/32768.
    elif bits==32: x=np.frombuffer(d,"<i4")/2.**31
    else: q=np.frombuffer(d,"u1").reshape(-1,3).astype(np.int32); x=((q[:,0]<<8|q[:,1]<<16|q[:,2]<<24)>>8)/2.**23
    x=x.reshape(-1,ch)[:,:2]; x=np.repeat(x,2,1) if ch==1 else x; x=rate(x,sr/R); _kept[key]=x; return x.copy()
def horn(id,a=0,b=1e3):
    p=os.path.join(CACHE,id+".npy")
    if not os.path.exists(p): subprocess.run([BLENDER,"-b","--factory-startup","-P",os.path.abspath(__file__),"--","--decode"],check=True,stdout=subprocess.DEVNULL)
    return np.array(np.load(p,mmap_mode="r")[int(a*R):int(b*R)],float)
def mono(x): return x.mean(1) if x.ndim==2 else x
def wide(x): return np.repeat(x[:,None],2,1) if x.ndim==1 else x

# ---- shaping
def rms(x): return np.sqrt((x**2).mean()+1e-20)
def lev(x,db): return x*10**(db/20)/rms(x)
def top(x,to=1.): return x*to/(np.abs(x).max()+1e-12)
def col(g,x): return g[:,None] if x.ndim==2 else g
def eq(x,curve,wrap=False):
    """Zero-phase filter from (Hz, dB) points, straight lines on a log scale."""
    n=len(x) if wrap else len(x)+R//2; f=np.fft.rfftfreq(n,1/R); hz,db=zip(*curve); g=10**(np.interp(np.log(np.maximum(f,4)),np.log(hz),db)/20); return np.fft.irfft(np.fft.rfft(x,n,axis=0)*col(g,x),n,axis=0)[:len(x)]
def band(lo,hi,s=24): return ((lo/4,-2*s),(lo/2,-s),(lo,0),(hi,0),(hi*2,-s),(hi*4,-2*s))
def low(hi,s=24): return ((hi,0),(hi*2,-s),(hi*4,-2*s))
def high(lo,s=24): return ((lo/4,-2*s),(lo/2,-s),(lo,0))
def flat(x,wrap=False):
    """Takes the colour out of a recording of moving air, so a throat can colour it instead."""
    X=np.fft.rfft(x,axis=0); f=np.fft.rfftfreq(len(x),1/R); e=np.geomspace(60,16000,40); p=np.abs(X)**2; p=p.mean(1) if p.ndim==2 else p; g=[np.sqrt(p[(f>=a)&(f<b)].mean()) for a,b in zip(e,e[1:])]; h=np.interp(np.log(np.maximum(f,1)),np.log(np.sqrt(e[1:]*e[:-1])),np.log(g))
    return top(np.fft.irfft(X*col(np.exp(-h)*(f>50)*(f<15000),x),len(x),axis=0))
def dirt(x,drive): return np.tanh(top(x)*drive)/np.tanh(drive)
def conv(x,k,wrap=None):
    """Echo. wrap: on a circle of the loop's own length."""
    k=wide(k); x=wide(x)
    if wrap: q=np.zeros((wrap,2)); np.add.at(q,np.arange(len(k))%wrap,k); return np.fft.irfft(np.fft.rfft(x,axis=0)*np.fft.rfft(q,axis=0),wrap,axis=0)
    m=len(x)+len(k)-1; n=1<<int(np.ceil(np.log2(m))); return np.fft.irfft(np.fft.rfft(x,n,axis=0)*np.fft.rfft(k,n,axis=0),n,axis=0)[:m]
_ir={}
def ir(which):
    if which not in _ir:
        k=horn({"tunnel":"846029","hall":"537673"}[which]); a=int(np.abs(k).max(1).argmax()); k=k[max(0,a-24):a+int((4.5 if which=="tunnel" else 2)*R)]; k=eq(k,high(60)); k*=(np.linspace(1,0,len(k))**1.2)[:,None]; _ir[which]=k/np.sqrt((k**2).sum(0).mean())
    return _ir[which]
def room(x,wet,which="tunnel",dull=5000,wrap=False,late=0):
    """Dry plus real echo; wet is the echo's energy against the dry sound's."""
    y=conv(x,ir(which),len(x) if wrap else None); y=eq(y,low(dull,12),wrap); y=np.roll(y,int(late*R),0) if wrap else np.concatenate([np.zeros((int(late*R),2)),y]); d=np.zeros_like(y); d[:len(x)]=wide(x); return d+y*wet*np.sqrt((wide(x)**2).sum()/((y**2).sum()+1e-20))
def add(x,y,at,gain=1.,pan=0.,wrap=False):
    """pan -1..1 when x is stereo."""
    a=int(round(at*R)); y=y*gain
    if x.ndim==1: y=mono(y)
    else: y=wide(y)*np.array([np.cos((pan+1)*np.pi/4),np.sin((pan+1)*np.pi/4)])*1.414
    if wrap: i=(a+np.arange(len(y)))%len(x); np.add.at(x,i,y); return
    if a<0: y=y[-a:]; a=0
    e=min(len(x),a+len(y))
    if e>a: x[a:e]+=y[:e-a]
def fade(x,up=.004,down=.02,p=1.):
    x=x.copy(); u=max(1,int(up*R)); d=max(1,int(down*R)); x[:u]*=col(np.linspace(0,1,u)**p,x); x[-d:]*=col(np.linspace(1,0,d)**p,x); return x
def ring(x,s,k=2.):
    """Continuous recording to a loop: its overrun is crossfaded over its beginning."""
    n=int(s*R); k=int(k*R); assert len(x)>=n+k,(len(x)/R,s); u=np.linspace(0,np.pi/2,k); y=x[:n].copy(); y[:k]=x[:k]*col(np.sin(u),x)+x[n:n+k]*col(np.cos(u),x); return y
def T(s): return np.arange(int(round(s*R)))/R
def pts(s,*p): a,b=zip(*p); return np.interp(T(s),a,b)
def punch(x,tau,hold=.012):
    """A slowed hit drags its whole room along; this lets it go again."""
    t=np.maximum(0,np.arange(len(x))/R-hold); return x*col(np.exp(-t/tau),x)
def slow(s,n,seed):
    """Smooth random 0..1 with n knots on a circle."""
    g=np.random.default_rng(seed).random(n); u=T(s)/s*n; i=u.astype(int)%n; f=u%1; f=f*f*(3-2*f); return g[i]*(1-f)+g[(i+1)%n]*f
def even(x,win=.4,pull=.8,wrap=True):
    """Rides the level so no single moment sticks out."""
    e=mono(x)**2; n=len(e); k=int(win*R); w=np.hanning(k); w/=w.sum(); q=np.zeros(n if wrap else n+k); q[:k]=w; s=np.fft.irfft(np.fft.rfft(e,len(q))*np.fft.rfft(q),len(q)); s=np.roll(s,-k//2)[:n]; s=np.sqrt(np.maximum(s,0)+1e-9*e.max()); return x*col(np.clip((np.median(s)/s)**pull,.05,6),x)
def wob(x,pos):
    """Read x at moving positions (in samples)."""
    pos=np.clip(pos,0,len(x)-2); i=pos.astype(int); f=pos-i; return x[i]*col(1-f,x)+x[i+1]*col(f,x)
def bend(x,r):
    """Changing speed; r is the speed at every output sample."""
    p=np.cumsum(r); p-=p[0]; return wob(x,p[p<len(x)-2])
def cloud(src,s,grain,count,pitch,seed,spread=.8):
    """Overlapping pieces of a recording, scattered round a loop: the sound goes on for ever without a repeat you can hear."""
    q=np.random.default_rng(seed); x=np.zeros((int(s*R),2)); src=rate(src,pitch); g=int(grain*R); w=np.hanning(g)
    for k in range(count): a=int(q.integers(0,max(1,len(src)-g))); add(x,mono(src[a:a+g])*w[:len(src[a:a+g])],(k+q.random())*s/count,q.uniform(.5,1),q.uniform(-spread,spread),True)
    return x

# ---- the recordings, cut to what is useful
def onset(x,thr=.3): return max(0,int(np.flatnonzero(np.abs(mono(x))>np.abs(mono(x)).max()*thr)[0])-48)
def hit(folder,name,a=0,l=2.,thr=.25): x=rec(folder,name,a,l); return top(x[onset(x,thr):])
def metal(i): return hit(VOX,"StepMetal%d"%(i%2))
def wood(i): return hit(VOX,"StepWood%d"%(i%2))
def ground(i): return hit(VOX,"StepGround%d"%(i%2))
def shot(kind,i=0): return hit(GUN,"Shot%s%d"%(kind,i))
def tail(kind,i=0): return hit(GUN,"TailIn%s%d"%(kind,i))
def crack(): return hit(SKY,"t_crack",5.8,7,.35)
def boom(): return hit(SKY,"t_boom",5.8,7,.35)
PHRASES=(("ZombieAttack0",.15,.52),("ZombieAttack0",.83,1.55),("ZombieAttack0",2.4,1.65),("ZombieAttack0",4.59,1.62),("ZombieAttack0",6.68,1.1),("ZombieAttack1",.16,1.02),("ZombieAttack1",1.4,1.3),("ZombieAttack1",3.15,1.25),("ZombieAttack1",4.87,1.4),("ZombieGroan0",0,1.62),("ZombieGroan1",0,1.65))
def voice(i): n,a,l=PHRASES[i%len(PHRASES)]; return fade(top(rec(VOX,n,a,l)),.008,.08)
def blast(i): return top({0:lambda:horn("723526",4.2,8.8),1:lambda:horn("554501",3.3,6.2),2:lambda:horn("723526",20,24),3:lambda:horn("577321",18.8,22)}[i]())
def air(s,seed=0): return flat(rec(SKY,"w_harsh",4+seed*9,s+.1))[:int(s*R)]
_snaps=[]
def snaps():
    """Tiny hard clicks out of real metal and thunder: what an arc is made of."""
    if not _snaps:
        for x in (rec(GUN,"SlidePistol",.40,.08),crack()[:R//2],shot("Pistol",1)[:R//8],shot("Rifle",0)[:R//8],rec(VOX,"Rifle",0,.4),metal(0)[:R//6]):
            x=eq(mono(x),((500,-40),(1100,-6),(1800,0),(7000,0),(12000,-16))); n=int(.005*R); e=np.convolve(x**2,np.ones(48),"same")
            for _ in range(7): a=int(e.argmax()); a=max(0,a-40); g=x[a:a+n].copy(); e[max(0,a-n):a+n]=0; g=g*np.exp(-np.arange(len(g))/(.0011*R)); _snaps.append(top(g))
    return _snaps
def arc(s,dens,seed,wrap=False,hz=120):
    """Current jumping a gap: snaps on both halves of the mains wave, missing beats, never even. dens 0..1 over time."""
    q=np.random.default_rng(seed); n=len(T(s)); x=np.zeros(n+R//50); d=np.broadcast_to(dens,n) if np.ndim(dens)==0 else dens; g=snaps(); on=slow(s,max(4,int(s*22)),seed+7)
    for k in range(int(s*hz)):
        a=int((k+q.normal(0,.09))/hz*R)%n; p=float(d[a])
        if on[a]<1-p*1.05: continue
        for _ in range(1+q.poisson(1.6*p)): b=(a+int(q.exponential(.0012)*R))%n; y=g[q.integers(len(g))]*q.uniform(.15,1)**1.5*(.4+.6*p); x[b:b+len(y)]+=y
    x[:R//50]+=x[n:] if wrap else 0; return x[:n]

# ---- saving and measuring
def save(name,x,loop=False,rmsdb=None,trim=True,stereo=True,peak=-1.,end=.03):
    x=wide(x) if stereo else mono(x); x=x-x.mean(0)
    if loop:
        x=lev(x,rmsdb); c=10**(-1.5/20)
        for _ in range(3): a=np.abs(x); x=np.where(a>c*.6,np.sign(x)*(c*.6+c*.4*np.tanh((a-c*.6)/(c*.4))),x); x=lev(x-x.mean(0),rmsdb)
    else:
        if trim: m=np.abs(x).max(1) if stereo else np.abs(x); i=np.flatnonzero(m>m.max()*.006); x=x[max(0,i[0]-24):i[-1]+1]
        x=fade(x,.0005,end); x=x-x.mean(0)*col(np.hanning(len(x))*2,x); x=lev(x,rmsdb) if rmsdb is not None else top(x,10**(peak/20)); m=np.abs(x).max(); x=x*min(1,10**(-1/20)/m)
    d=np.random.default_rng(5); q=np.round(x*32767+(d.random(x.shape)-d.random(x.shape))*.5).clip(-32768,32767).astype("<i2")
    with wave.open(os.path.join(OUT,name+".wav"),"wb") as w: w.setnchannels(2 if stereo else 1); w.setsampwidth(2); w.setframerate(R); w.writeframes(q.tobytes())
def db(v): return 20*np.log10(v+1e-9)
def measure(name):
    kind,want,level=SPEC[name]; loop=kind=="loop"
    with wave.open(os.path.join(OUT,name+".wav"),"rb") as w: ch=w.getnchannels(); assert w.getframerate()==R; x=np.frombuffer(w.readframes(w.getnframes()),"<i2").reshape(-1,ch)/32768.
    m=x.mean(1); n=len(x); P=np.abs(np.fft.rfft(m))**2; f=np.fft.rfftfreq(n,1/R); P[f<15]=0; tot=P.sum(); bands=[10*np.log10(P[(f>=a)&(f<b)].sum()/tot+1e-9) for a,b in ((20,80),(80,200),(200,600),(600,2000),(2000,5000),(5000,20000))]
    r=dict(name=name,s=n/R,ch=ch,peak=db(np.abs(x).max()),rms=db(rms(x)),dc=db(np.abs(x.mean(0)).max()),cen=(P*f).sum()/tot,bands=bands); bad=[]
    # A hiss bed is a top end that never lets go: the quietest tenth of the level above 4 kHz against the whole sound.
    F=np.fft.rfft(m,axis=0)*(f>4000); h=np.fft.irfft(F,n); w=int(.04*R); e=np.sqrt((h[:n//w*w].reshape(-1,w)**2).mean(1)); r["hiss"]=db(np.percentile(e,10)/rms(m)); r["crest"]=r["peak"]-r["rms"]
    e=np.abs(m); r["onset"]=float(np.flatnonzero(e>e.max()*.5)[0])/R
    if r["peak"]>-.9: bad.append("peak")
    if int((np.abs(x)>=.9999).sum()): bad.append("clipped")
    if r["dc"]<-900 or r["dc"]>-60: bad.append("dc")
    if r["hiss"]>-30 and name!="EarRing": bad.append("hiss")
    if abs(r["s"]-want)>(.0001 if loop else .6 if want>1.5 else .25): bad.append("length")
    if loop:
        d=np.abs(np.diff(x,axis=0)); j=np.abs(x[0]-x[-1]); s2=np.abs((x[1]-x[0])-(x[-1]-x[-2])); d2=np.abs(np.diff(x,2,axis=0)); r["jump"]=float((j/np.percentile(d,99,axis=0)).max()); r["slope"]=float((s2/np.percentile(d2,99,axis=0)).max()); k=int(.05*R)
        y=np.concatenate([x[-R:],x[:R]]); g=np.array([db(rms(y[i:i+k]))-db(rms(y[i-k:i])) for i in range(k,len(y)-k,k)]); r["seam"]=db(rms(x[:k]))-db(rms(x[-k:])); r["usual"]=float(np.percentile(np.abs([db(rms(x[i:i+k]))-db(rms(x[i-k:i])) for i in range(k,n-k,k)]),95))
        if name in ("BossBed","DreadDrums"): r["usual"]=max(abs(db(rms(x[i:i+k]))-db(rms(x[i-k:i]))) for i in range(R//2,n,R//2)) # these start on a beat: compare with the other beats
        if r["jump"]>1.5 or r["slope"]>1.5: bad.append("seam")
        if abs(r["seam"])>max(3,r["usual"]): bad.append("seam level")
        if abs(r["rms"]-level)>1: bad.append("level")
    elif kind=="hit" and r["peak"]<-1.3: bad.append("quiet")
    if name in BEATS:
        r["hit"]=struck(name,m)
        if r["hit"]<4: bad.append("smeared")
    if kind=="hit" and n>R*.6 and name[:-1] not in ("MotorBlink",) and name!="MotorCharge": # it has to let go
        q=n//4; r["fall"]=db(rms(m[-q:]))-db(rms(m[:q]))
    r["bad"]=bad; return r
BEATS=dict(DreadDrums=[k*.5 for k in range(16)],BossBed=[k*.5 for k in range(32)],Blackout=[.40,.74,1.16],Heart0=[.19],Heart1=[.205],MotorBlink0=[.35],MotorBlink1=[.35],StingBehind0=[.16],StingBehind1=[.22],StingBehind2=[.12])
def struck(name,m):
    """How far each hit stands above the 60 ms before it: the median, in dB."""
    k=int(.06*R); y=np.resize(m,len(m)*(2+2*R//len(m))); y=np.roll(y,R); d=[db(rms(y[R+int(t*R):R+int(t*R)+k]))-db(rms(y[R+int(t*R)-k-240:R+int(t*R)-240])) for t in BEATS[name]]; return float(np.median(d))
SPEC={}; MAKE={}
def sound(names,kind,want,level=None):
    def deco(fn):
        for i,n in enumerate(names.split()): SPEC[n]=(kind,want,level); MAKE[n]=(fn,i)
        return fn
    return deco

# ================ beds
@sound("DreadLow","loop",24,-20)
def _(n,i):
    s=24; N=s*R; a=ring(rec(SKY,"t_deep",0,27),s,3); a=even(a,1.2,.95); deep=even(rate(ring(rec(SKY,"w_attic",2,2*s+3),2*s,3),2.),1,.8)[:N]
    beast=cloud(np.concatenate([voice(5),voice(7),voice(9)]),s,1.6,34,.27,11); beast=eq(even(beast,.8,.7),band(55,330),True)
    engine=cloud(horn("723526",40,46),s,2.2,26,.6,12); engine=eq(even(engine,.8,.8),band(40,260),True)
    breath=.30+.70*(slow(s,9,3)*.55+(.5-.5*np.cos(2*np.pi*(T(s)/s*5+.12*np.sin(2*np.pi*T(s)/s*2))))*.45)
    x=lev(eq(a,band(38,170),True),-20)+lev(eq(deep,band(35,160),True),-26)+lev(beast,-22)*breath[:,None]*1.5+lev(engine,-24)*(1.2-breath)[:,None]
    x=dirt(x*breath[:,None],1.6); x=room(x,.35,wrap=True,dull=700); save(n,eq(x,((18,-40),(32,-6),(42,0),(130,0),(210,5),(400,4),(700,-10),(2000,-40)),True),True,-20)
@sound("DreadStrings","loop",20,-20)
def _(n,i):
    s=20; w=rec(SKY,"w_wires",70,12); w=np.concatenate([w,rec(SKY,"w_howl",0,8)*3]); x=np.zeros((s*R,2)); H=horn("554501",10.2,13.4); H2=blast(0)
    # The horn's own chord, smeared and stacked on itself a semitone and a tritone apart; the bow shivers at its own speed on each.
    for k,(src,p,g) in enumerate(((H,.75,1),(H,.75*2**(1/12),.9),(H2,.75*2**(-6/12),.8),(H2,.75*2**(-5/12),.55),(H,1.5*2**(1/12),.22))):
        y=even(cloud(src,s,.55,int(s*9),p,30+k,.9),.5,.7); f=int(s*(9.1+1.3*k)); shiver=.55+.45*np.sin(2*np.pi*f*T(s)/s+k+2*slow(s,30,40+k)); swell=.15+.85*slow(s,7+k,50+k)**1.4; x+=lev(y,-20)*g*(shiver*swell)[:,None]
    wire=even(cloud(eq(w,band(380,1500)),s,.7,150,.94,61),.6,.6); wire2=even(cloud(eq(w,band(380,1500)),s,.7,150,.94*2**(1/12),62),.6,.6)
    x+=lev(wire,-24)*(.3+.7*slow(s,8,63))[:,None]+lev(wire2,-25)*(.3+.7*slow(s,9,64))[:,None]
    x=dirt(eq(x,band(170,1800),True),2.2); x=room(x,.8,wrap=True,dull=2600); save(n,eq(x,((70,-40),(150,-8),(240,0),(1300,0),(2200,-7),(4000,-20),(9000,-45)),True),True,-20)
@sound("DreadDrums","loop",8,-20)
def _(n,i):
    x=np.zeros((8*R,2)); S=.125
    kick=[top(punch(eq(rate(ground(k),.5),low(320,12)),.09)) for k in (0,1)]; deep=rate(shot("Shotgun",0),.33); deep=top(punch(eq(deep,low(260,12)),.13)); door=[fade(punch(rate(metal(k),r),.10),.0005,.2) for k,r in ((0,.40),(1,.47),(0,.55),(1,.36))]; plank=[fade(top(punch(rate(wood(k),r),.05)),.0005,.1) for k,r in ((0,.5),(1,.62),(1,.44))]
    pat=dict(K="x..x..x...x.x...x..x..x...x.xx..x..x..x...x.x...x..x..x.x.x.xxx.",D="....x......x........x.....x.x.......x......x....x...x...x..x..x.",W="..x...x.x..x..x...x..x..x..x..xx..x...x.x..x..x...x.x.x..x.xx.xx"); q=np.random.default_rng(4)
    for k in range(64):
        t=k*S; acc=1. if k%16==0 else .8 if k%4==0 else .6; late=0 if k%4==0 else q.normal(0,.004)
        if pat["K"][k]=="x": add(x,kick[k%2],t,acc*.6,0,True); add(x,deep,t,acc*(.6 if k%8==0 else .22),0,True)
        if pat["D"][k]=="x": add(x,door[q.integers(4)],t+abs(late),acc*q.uniform(1.2,1.6),q.uniform(-.6,.6),True)
        if pat["W"][k]=="x": add(x,plank[q.integers(3)],t+abs(late),acc*q.uniform(.7,1.05),q.uniform(-.8,.8),True)
    x=eq(x,((25,-24),(45,-5),(130,-4),(260,6),(1000,8),(2500,-3),(6000,-24),(12000,-45)),True); x=dirt(x,1.7); x=room(x,.5,wrap=True,dull=1500); save(n,x,True,-19.5)
@sound("DreadRise","loop",24,-20)
def _(n,i):
    s=24; L=11; src=lev(even(cloud(blast(0),L,.5,130,.62,71),.3,.95),-20)+lev(even(cloud(eq(rec(SKY,"w_wires",50,9),band(250,900)),L,.6,110,.8,72),.4,.9),-23); src=eq(src,band(230,620,30),True); src=np.vstack([src,src[:2]]); x=np.zeros((s*R,2)); u=T(s)/s
    # Position in the source grows as 2^(t/s), so after one lap every voice stands exactly where the next one began: a rise without an end.
    for v in np.arange(-3,3.01,.5):
        o=v+u; g=np.exp(-.5*((o-.15)/.85)**2)-np.exp(-.5*(3.15/.85)**2); g=np.where((o>-3)&(o<3.3),np.maximum(g,0),0)
        if g.max()<=0: continue
        p=(s/np.log(2)*2.**o*R)%(L*R); x+=wob(src,p)*g[:,None]*(1 if v%1==0 else .7)
    x=dirt(x,1.5); x=room(x,.5,wrap=True,dull=3000); save(n,eq(x,((50,-20),(110,0),(1500,0),(3500,-10),(8000,-36)),True),True,-20)
def crowd(s=18):
    if "crowd" not in _kept:
        q=np.random.default_rng(666); near=np.zeros((s*R,2)); N=150
        for k in range(N):
            v=voice(int(q.integers(11))); v=v*(1 if q.random()<.5 else -1); a=int(q.uniform(0,.35)*len(v)); b=int(q.uniform(.6,1)*len(v)); v=fade(v[a:b],.03,.12); v=rate(v,2**q.uniform(-.95,.32)); d=q.random()**.7 # 0 at your ear, 1 at the back
            v=lev(v,-20); v=eq(v,((60,-20),(120,0),(1800,0),(5200-3000*d,-2),(12000,-14-12*d))); add(near,v,(k+q.random())*s/N,(1-.85*d),q.uniform(-1,1)*(1-.3*d),True)
        # Throats and teeth right in front: the wet, clicking ends of the snarls.
        wet=np.concatenate([rec(VOX,"ZombieAttack0",4.6,1.6),rec(VOX,"ZombieAttack1",1.75,.45)*1.5,rec(VOX,"ZombieAttack0",6.7,1.0)]); near+=lev(cloud(eq(wet,band(500,3800)),s,.13,240,.8,667),-21)*.6
        _kept["crowd"]=near
    return _kept["crowd"].copy()
@sound("HordeNear","loop",18,-20)
def _(n,i): x=dirt(even(crowd(),.7,.35),1.8); x=room(x,.35,"hall",4000,True); save(n,eq(x,((50,-20),(100,0),(2600,0),(5000,-7),(12000,-26)),True),True,-20)
@sound("HordeFar","loop",18,-20)
def _(n,i): x=eq(crowd(),((60,-24),(130,-2),(220,0),(520,0),(1000,-9),(2200,-24),(6000,-55)),True); x=room(even(x,1,.4),2.2,wrap=True,dull=1100); x=conv(x,ir("hall"),len(x)); save(n,x*(.6+.4*slow(18,7,81))[:,None],True,-20)
@sound("LastOne","loop",16,-34)
def _(n,i):
    s=16; w=ring(rec(SKY,"w_wires",50,s+3),s,3); X=np.fft.rfft(w,axis=0); f=np.fft.rfftfreq(s*R,1/R); note=np.zeros((s*R,2))
    for hz,g in ((739,1),(783,.55),(1477,.25),(2218,.10)): b=np.fft.irfft(X*np.exp(-((f-hz)/2.2)**2)[:,None],s*R,axis=0); note+=lev(b,-20)*g
    e=np.zeros(s*R); u=T(s)
    for c,l,g in ((3.2,1.7,1),(8.6,1.3,.6),(12.4,1.9,.85)): e+=g*np.exp(-((u-c)/l*1.6)**2)
    x=room(note*e[:,None],1.6,wrap=True,dull=3000); bed=lev(eq(ring(rec(SKY,"w_howl",0,s+3),s,3),band(70,240),True),-20); save(n,lev(x,-20)+bed*.12,True,-34)
@sound("BossBed","loop",16,-20)
def _(n,i):
    s=16; x=np.zeros((s*R,2)); q=np.random.default_rng(13); joint=[fade(punch(rate(metal(k),r),.045),.0005,.12) for k,r in ((0,.62),(1,.70),(0,.52),(1,.58))]; thud=top(punch(eq(rate(shot("Shotgun",1),.4),low(240,12)),.10)); heavy=top(punch(eq(rate(ground(0),.5),low(400,12)),.07))
    for b in range(32): # two axles over every joint, the next carriage answering on the half beat
        t=b*.5
        for dt,g,p in ((0,1,-.25),(.125,.75,-.15),(.25,.55,.3),(.3125,.42,.4)): add(x,joint[(b+int(dt*16))%4],t+dt,g*(1 if b%2==0 else .8)*q.uniform(.9,1.05),p,True)
        add(x,thud,t,.95 if b%4==0 else .6,0,True); add(x,heavy,t+.25,.45,0,True)
        if b%8==7: add(x,punch(rate(tail("Shotgun",0)[:R],.7),.2),t+.25,.4,.2,True)
    clatter=dirt(x,2.); eng=even(cloud(horn("723526",40,46),s,1.5,40,.7,14),.5,.9); eng=dirt(eq(eng,band(45,420),True),3); pulse=.45+.55*np.exp(-((T(s)*8)%1)*2.2); pulse=np.convolve(np.r_[pulse[-240:],pulse,pulse[:240]],np.ones(241)/241,"same")[240:-240]
    h=np.zeros((s*R,2))
    for at,p in ((0,(.5,.5*2**(1/12),.5*2**(6/12))),(8,(.47,.5*2**(3/12),.47*2**(6/12)))):
        for k,r in enumerate(p): y=rate(blast((0,2,0)[k]),r)[:int(5.5*R)]; y=lev(y,-20)*pts(len(y)/R,(0,0),(1.6,.8),(2.6,1),(4.2,.45),(5.5,0))[:len(y),None]; add(h,y,at+.2,1,(-.5,.5,0)[k],True)
    h=eq(dirt(h,5),((80,-20),(140,0),(1500,0),(3500,-12),(9000,-40)),True)
    d=np.zeros(s*R)
    for b,l,g in ((3.5,.35,.8),(7,.5,.9),(7.75,.2,1),(11.5,.3,.7),(14.5,.25,.8),(15.5,.5,1),(19.5,.35,.8),(23,.5,.9),(23.75,.2,1),(27.5,.4,.8),(30,.3,.8),(31,.5,1)): a=int(b*.5*R); m=int(l*R*.8); d[a:a+m]=g*np.linspace(1,.4,m)
    z=wide(arc(s,d,15,True)); x=lev(clatter,-17)+lev(eng,-26)*pulse[:,None]+lev(h,-25)+lev(z,-31)
    x=room(x,.28,wrap=True,dull=2500); save(n,dirt(eq(x,((22,-24),(40,0),(5000,0),(9000,-6),(15000,-24)),True),1.5),True,-19.5)
# ================ one-shots
@sound("Heart0 Heart1","hit",.5)
def _(n,i):
    x=np.zeros(int(.5*R))
    for at,k,r,g,hi in ((0,i,.50-.03*i,1,170),(.19+.015*i,1-i,.66,.7,210)): y=mono(rate(ground(k),r))[:R//2]; w=mono(rate(shot("Shotgun",2+i),.36))[:R//2]; y=top(eq(y,((30,-12),(48,0),(hi,0),(hi*2,-13),(900,-40))))+.7*top(eq(w,((35,-6),(60,0),(130,0),(300,-20),(900,-50)))); y=y[:int(.24*R)]; add(x,fade(top(punch(y,.038,.03)),.003,.10),at,g)
    save(n,dirt(x,1.6),stereo=False,end=.06)
@sound("StingBehind0 StingBehind1 StingBehind2","hit",1.6)
def _(n,i):
    x=np.zeros(int(2.4*R)); v,r=((voice(7),.80),(voice(8),.74),(voice(5),.70))[i]; up=(.16,.22,.12)[i]; v=mono(rate(v,r)); v=v[onset(v,.2):]
    rush=mono(voice((3,4,3)[i]))[:int(up*1.2*R)][::-1]; rush=rate(rush,1.2)[:int(up*R)]; rush=eq(rush,band(300,4000)); add(x,top(rush)*np.linspace(.2,1,len(rush))**1.4,0,1.) # drawn in
    add(x,dirt(v,3),up,.95); add(x,mono(rate(v,.5))[:R],up,.45); b=punch(eq(mono(rate(shot("Shotgun",i),.35)),low(300,12)),.18); add(x,top(b),up,1.); add(x,top(eq(mono(rate(metal(i),.4)),low(900,12))),up,.35)
    save(n,mono(room(eq(dirt(x,1.7),((3000,0),(6000,-7),(12000,-16))),.30,"hall",2600))[:int((1.75,1.95,1.55)[i]*R)],stereo=False,end=.55)
@sound("StingSwarm0 StingSwarm1","hit",3)
def _(n,i):
    x=np.zeros((int(3.1*R),2)); root=(.5,.445)[i]
    for k,(b,r,p) in enumerate(((0,1,-.2),(2,2**(1/12),.6),(0,2**(6/12),-.7),(1,2**(-1/12),.2),(2,2**(-6/12),0),(1,2**(13/12)*.75,.8))):
        y=rate(blast(b),root*r); y=y[int(.3*R):int(3.2*R)]; y=lev(y,-20); m=len(y)/R; bendy=np.interp(np.arange(len(y))/R,(0,.12,1.6,3),(.94,1,1,.90)); y=bend(y,bendy); add(x,fade(y,.006,.2),0,.8 if k<4 else .6,p)
    e=pts(3.1,(0,1),(.25,.75),(1.1,.85),(1.9,.4),(3.1,0)); x=dirt(x*e[:,None],4.5); x=eq(x,((50,-14),(90,0),(2600,0),(5000,-10),(10000,-30)))
    b=punch(rate(boom()[:2*R],.6),.6,.05); b=eq(b,low(420,12)); y=lev(x,-14); add(y,top(b),0,.75); add(y,top(eq(rate(shot("Shotgun",i),.45),low(900,12))),0,.6); save(n,room(dirt(y,1.7),.45,dull=2200)[:int(3*R)],end=.7)
@sound("StingHurt0 StingHurt1","hit",1.5)
def _(n,i):
    x=np.zeros((int(1.6*R),2)); a=top(punch(eq(rate(shot("Shotgun",i+1),.38),low(330,12)),.12)); b=top(punch(eq(rate(ground(i),.45),low(700,12)),.09)); c=top(punch(eq(rate(wood(i),.7),band(120,1400,12)),.05)); add(x,fade(a,.0005,.3),0,1); add(x,b,.004,.8); add(x,c,0,.5,(-.4,.4)[i])
    # The world goes under: a crowd-and-wind tail whose top closes, then a drawn-back swell that dies.
    w=rate(np.concatenate([boom()[R//2:2*R],]),.8)[:int(1.5*R)]; dull=eq(w,low(170,18)); mid=eq(w,band(200,900,12)); g=np.exp(-T(len(w)/R)/.09)[:len(w),None]; add(x,top(dull)*pts(len(w)/R,(0,.5),(.4,.3),(1.5,0))[:len(w),None]+top(mid)*g,.01,.55)
    r=eq(tail("Shotgun",i)[:int(.7*R)][::-1],band(150,700,18)); add(x,fade(top(r)*np.linspace(0,1,len(r))[:,None]**2,.01,.12),.35,.2,(.3,-.3)[i]); save(n,room(dirt(x,1.7),.22,dull=700)[:int(1.5*R)],end=.4)
@sound("EarRing","tone",5,-26)
def _(n,i):
    s=5; N=1<<18; src=eq(fade(tail("Rifle",0)[:R],.001,.2),high(2600,48)); X=np.fft.rfft(np.vstack([src,np.zeros((N-len(src),2))]),axis=0); f=np.fft.rfftfreq(N,1/R); x=np.zeros((N,2))
    # A real shot rung through very narrow resonances, a few cycles apart, like an ear that has been hit.
    for hz,g,d in ((3910,1,3.2),(3913.1,.3,3.4),(4702,.45,2.4),(5561,.35,1.8),(5564.4,.15,2.0),(3120,.18,1.4)): a=1/(np.pi*d); H=1/(1j*(f-hz)+a/2); y=np.fft.irfft(X*H[:,None],N,axis=0); x+=top(y)*g*np.array([1,.86 if g>.4 else 1.1])
    x=x[:s*R]; save(n,x*pts(s,(0,0),(.12,1),(1.5,.8),(5,0))[:,None],rmsdb=-26,trim=False,end=.8)
@sound("Relief","soft",6)
def _(n,i):
    s=6; x=np.zeros((s*R,2)); a=air(3.2,1); u=T(3.2)
    for lo,hi,d in ((1200,3600,.22),(500,1500,.55),(180,700,1.0)): add(x,lev(eq(a,band(lo,hi,12)),-20)*((1-np.exp(-u/.035))*np.exp(-u/d))[:,None],0,(.45,.8,1.1)[(1200,500,180).index(lo)])
    m=rate(tail("Shotgun",0),.42); m=bend(m,np.linspace(1.1,.72,len(m))); add(x,fade(lev(eq(m,band(90,900,12)),-18),.03,.5)*np.exp(-T(len(m)/R)/1.1)[:len(m),None],.0,.7)
    h=horn("554501",10.2,13.4); y=np.zeros((int(5*R),2)) # the horn's low chord, slow and dull, left hanging far down the line
    for r,p in ((.5,-.4),(.75,.4),(.375,0)): z=rate(h,r); z=eq(z,((70,-12),(110,0),(420,0),(900,-16),(2500,-45))); add(y,fade(lev(z[:len(y)],-20),1.1,2.2),0,1,p)
    add(x,y,.7,.55); x=room(x,1.3,dull=1800); save(n,x[:s*R],peak=-3,end=2.2)
# ================ the Motorman
@sound("MotorStep0 MotorStep1 MotorStep2","hit",.7)
def _(n,i):
    x=np.zeros(int(.8*R)); r=(1,.92,1.07)[i]; add(x,top(punch(eq(rate(ground(i),.40*r),low(420,12)),.10)),0,1); add(x,top(punch(eq(rate(shot("Shotgun",i),.42*r),low(260,12)),.11)),0,.8); add(x,top(punch(rate(metal(i),.56*r),.08)),.002,.8); add(x,top(punch(rate(metal(i+1),.8*r),.05)),.055,.28)
    z=arc(.16,np.linspace(.95,.1,int(.16*R)),200+i); add(x,top(z),.035,.30); save(n,mono(room(dirt(x,1.8),.22,dull=2200))[:int(.7*R)],stereo=False,end=.2)
@sound("MotorCharge","hit",1.25)
def _(n,i):
    s=1.25; N=len(T(s)); u=T(s)/s; x=np.zeros(N); e=u**1.6
    for b,a0,a1,g in ((0,.35,1.5,1),(2,.35*2**(1/12),1.5*2**(6/12),.7)): y=bend(mono(blast(b)),a0*(a1/a0)**(u**1.3))[:N]; y=lev(y,-20); x[:len(y)]+=y*(.12+.88*e[:len(y)])*g
    gate=.55+.45*np.sign(np.sin(2*np.pi*np.cumsum(30+90*u)/R)); gate=np.convolve(gate,np.ones(60)/60,"same"); x=dirt(x*gate,5); z=arc(s,.15+.85*u,210); x=lev(eq(x,((90,-20),(160,0),(3500,0),(8000,-16))),-20)*(.2+.8*e)+lev(z*(.2+.8*e),-22); x=dirt(x,5); save(n,x*(.35+.65*u),stereo=False,trim=False,end=.002)
def tear(s,seed,start=.6):
    """The thunder's own top end, chopped by the mains: air being ripped open."""
    c=eq(mono(crack())[int(start*R):int(start*R)+len(T(s))],((700,-30),(1500,0),(6000,4),(11000,-10))); c=even(c,.03,.8,False); u=T(s)[:len(c)]; return top(c*(np.abs(np.sin(2*np.pi*60*u+seed))**3+.08))
@sound("MotorStrike0 MotorStrike1 MotorStrike2","hit",1.4)
def _(n,i):
    x=np.zeros(int(1.6*R)); r=(1,.88,1.12)[i]; add(x,top(rate(mono(shot("Rifle",i*2)),.8*r)),0,.9); add(x,top(punch(mono(rate(shot("Shotgun",i),.62*r)),.12)),0,.9); add(x,punch(top(mono(rate(crack()[:int(1.3*R)],1.15*r))),.22,.03),0,.8)
    d=.42; add(x,tear(d,i,.3+.5*i)*np.exp(-T(d)/.14),.004,.6); add(x,top(arc(.6,np.exp(-T(.6)/.22),220+i)),.01,.55); add(x,top(punch(eq(mono(rate(shot("Shotgun",3),.33)),low(200,12)),.2)),0,.6); x=dirt(x,2); save(n,mono(room(x,.55,dull=3500))[:int(1.4*R)],stereo=False,end=.5)
@sound("MotorBlink0 MotorBlink1","hit",.9)
def _(n,i):
    x=np.zeros(int(1.1*R)); m=int(.345*R); g=np.linspace(0,1,m)**2.4; back=mono(tail("Shotgun",i))[:int(.5*R)][::-1]; back=bend(back,np.linspace(1.1,1.6,len(back)))[-m:]; hum=bend(mono(blast(2)),np.linspace(.5,1.9,m))[:m]
    x[:m]+=(top(back)*.55+top(dirt(hum,4))*.25+top(arc(.345,np.linspace(.2,1,m),230+i))[:m]*.35)*g*.8; at=.35; r=(1,.86)[i]
    add(x,top(punch(mono(rate(shot("Shotgun",i+1),.55*r)),.09)),at,1); add(x,top(punch(mono(rate(metal(i),.62*r)),.08)),at,.6); add(x,tear(.25,i,.9)*np.exp(-T(.25)/.08),at,.6); add(x,top(arc(.4,np.exp(-T(.4)/.13),235+i)),at,.5); add(x,top(punch(eq(mono(rate(ground(i),.4)),low(300,12)),.12)),at,.7)
    y=dirt(x,1.9); y[:int(at*R)]*=.9; y=mono(room(y,.35,dull=3000)); save(n,y[:int(.9*R)],stereo=False,trim=False,end=.25)
@sound("MotorRing","hit",1.1)
def _(n,i):
    s=1.15; N=len(T(s)); u=T(s); x=np.zeros(N); body=bend(mono(blast(2)),1.7*np.exp(-u*1.1)+.25)[:N]; body=dirt(body,6)*(np.abs(np.sin(2*np.pi*60*u[:len(body)]))**2*.8+.2); x[:len(body)]+=top(body)*np.exp(-u[:len(body)]/.38)*.6
    z=arc(s,np.clip(1.05*np.exp(-u/.6),0,1),240); far=eq(z,low(1500,12)); k=np.clip(u/.8,0,1); x+=top(z)*(1-k)*.7+top(far)*k*.35*np.exp(-u/.5); add(x,tear(.5,2,1.4)*np.exp(-T(.5)/.16),0,.5); add(x,top(punch(eq(mono(rate(shot("Shotgun",2),.45)),low(400,12)),.12)),0,.7); save(n,mono(room(dirt(x,1.8),.35,dull=3000))[:int(1.1*R)],stereo=False,end=.35)
@sound("MotorRoar0 MotorRoar1","hit",2)
def _(n,i):
    v=(voice(8),voice(7))[i]; w=(voice(5),voice(6))[i]; x=np.zeros(int(2.2*R)); base=(.62,.58)[i]
    for y,r,g,at in ((v,base,1,0),(v,base*2**(-6/12),.8,0),(w,base*.8,.7,.02),(w,base*.45,.6,0),(voice(9),.42,.5,.05)): y=mono(rate(y,r)); y=y[onset(y,.25):]; add(x,fade(lev(y,-20),.004,.2),at,g)
    e=pts(2.2,(0,1),(1.3,1),(2.0,.25),(2.2,0)); x=dirt(even(x,.15,.5,False)*e,5); z=arc(2.2,.35+.6*slow(2.2,14,250+i),251+i); buzz=.62+.38*np.abs(np.sin(2*np.pi*60*T(2.2)))**2; x=x*buzz; x=lev(eq(x,((40,-12),(60,0),(2500,0),(6000,-13))),-16)+lev(z*e*(np.abs(x)*.9+.1),-28); h=np.zeros_like(x); add(h,lev(dirt(rate(blast(0),.32)[:2*R],4),-26)*pts(2,(0,0),(.4,1),(2,0))[:,None],0); x=x+h
    save(n,mono(room(dirt(x,2),.5,dull=2500))[:int(2.0*R)],stereo=False,end=.5)
@sound("Blackout","hit",3)
def _(n,i):
    s=3.1; x=np.zeros((int(s*R),2))
    for k,(at,p,g) in enumerate(((0,-.7,1),(.40,.5,.92),(.74,-.2,.95),(1.16,.75,.85),(1.22,0,.9))):
        r=(1,.94,1.05,.9,.8)[k]; add(x,top(punch(rate(metal(k),.58*r),.09)),at,g*.9,p); add(x,top(punch(rate(shot("Shotgun",k%4),.5*r),.10)),at,g*.8,p*.4); add(x,top(rate(rec(GUN,"SlidePistol",.41,.1),.5)),at-.0+.001,g*.25,p); add(x,top(arc(.2,np.linspace(1,.1,int(.2*R)),260+k)),at+.015,g*.30,p)
    m=horn("723526",40,46); r=pts(1.9,(0,1.0),(.3,.9),(1.9,.10)); y=bend(m,r); y=dirt(eq(y,((60,-6),(120,0),(1200,0),(4000,-20))),3); y=y*pts(1.9,(0,.8),(.4,.7),(1.9,0))[:len(y),None]; add(x,y,1.16,.26); q=eq(cloud(m,1.3,.6,14,1.,16),band(70,900,12)); add(x,fade(lev(q,-20),.02,.08),0,.35)
    save(n,room(dirt(x,1.7),.4,dull=2200)[:3*R],end=.9)

def report(rows):
    out=["# Dread sounds, measured","","Peak and RMS in dBFS. Bands are dB against the whole sound: 20-80, 80-200, 200-600, 600-2k, 2-5k, 5-20k Hz. Hiss: quietest tenth of the level above 4 kHz against the whole (over -30 fails).","Seam: step over the join in units of the file's own 99th-percentile step / the same for slope / level change over the join in dB (95 % of ordinary 50 ms steps stay under the bracket).","","| File | s | ch | Peak | RMS | DC | Centroid | Bands | Hiss | Half-peak at | Seam | Hit over before | Last quarter | Verdict |","|---|---|---|---|---|---|---|---|---|---|---|---|---|---|"]
    for r in rows: out.append("| %s | %.3f | %d | %.1f | %.1f | %.0f | %.0f | %s | %.0f | %.3f | %s | %s | %s | %s |"%(r["name"],r["s"],r["ch"],r["peak"],r["rms"],r["dc"],r["cen"]," ".join("%.0f"%b for b in r["bands"]),r["hiss"],r["onset"],"%.2f / %.2f / %+.1f (%.1f)"%(r["jump"],r["slope"],r["seam"],r["usual"]) if "jump" in r else "","%+.1f"%r["hit"] if "hit" in r else "","%+.0f"%r["fall"] if "fall" in r else "",", ".join(r["bad"]) or "ok"))
    return "\n".join(out)+"\n"
if __name__=="__main__":
    names=[a for a in sys.argv[1:] if a in SPEC]; unknown=[a for a in sys.argv[1:] if a not in SPEC]; assert not unknown,unknown; start=time.time()
    for n in names or SPEC: t0=time.time(); fn,i=MAKE[n]; fn(n,i); print("%-14s %.1f s"%(n,time.time()-t0),flush=True)
    rows=[measure(n) for n in SPEC if os.path.exists(os.path.join(OUT,n+".wav"))]; text=report(rows); open(os.path.join(WORK,"report.md"),"w",encoding="utf-8").write(text); print(text+"%d files, %.0f s; failing: %s"%(len(rows),time.time()-start,[r["name"] for r in rows if r["bad"]] or "none"))
