"""Synthesise the subway terminal's sounds (original, no samples). Needs numpy; Blender's Python has it.
MapSound names, all in /Game/Night/Maps/Audio after sounds_only.py has run:
  beds, seamless and set to loop:  TunnelWind (16 s), ElectricHum (4 s), TunnelDrip (14 s)
                                   (they never end by themselves: play them as beds or fade them out)
  far off, one shot:               TrainRumble (11 s), RailScreech0-1, MetalGroan0-2
  the public address system:       PAChime, PAVoice0-1 (garbled speech, nobody can make it out)
  doors:                           DoorHiss
  the boss:                        MotorWhistle, RailArc"""
import os, wave
import numpy as np
R=32000; OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),"Sounds"); rng=np.random.default_rng(1904)
def t(s): return np.arange(int(R*s))/R
def noise(s,low,high,slope=0.0):
    n=int(R*s); f=np.fft.rfftfreq(n,1/R); mag=np.exp(-(np.maximum(0,low-f)/(low*.35+1))**2-(np.maximum(0,f-high)/(high*.35+1))**2)*np.maximum(f,20)**slope
    x=np.fft.irfft(mag*np.exp(2j*np.pi*rng.random(len(f))),n); return x/np.abs(x).max()
def slow(s,rate,seed):
    n=max(3,int(s*rate)); g=np.random.default_rng(seed).random(n); u=np.arange(int(R*s))/(R*s)*n; i=u.astype(int)%n; f=u%1; f=f*f*(3-2*f); return g[i]*(1-f)+g[(i+1)%n]*f
def tail(decay,dull=5):
    m=int(R*decay*2.2); k=rng.standard_normal(m)*np.exp(-np.arange(m)/(R*decay*.36)); k=np.convolve(k,np.ones(dull)/dull,"same"); return k
def room(x,decay,wet,dull=5):
    k=tail(decay,dull); n=len(x)+len(k); y=np.fft.irfft(np.fft.rfft(x,n)*np.fft.rfft(k,n),n); y/=np.abs(y).max()+1e-9; z=np.zeros(n); z[:len(x)]=x; return z*(1-wet)+y*wet*np.abs(x).max()
def ring(x,decay,wet,dull=5):
    """The same, wrapped round, for loops."""
    k=tail(decay,dull); k=np.pad(k,(0,max(0,len(x)-len(k))))[:len(x)]; y=np.fft.irfft(np.fft.rfft(x)*np.fft.rfft(k),len(x)); return x*(1-wet)+y/(np.abs(y).max()+1e-9)*wet*np.abs(x).max()
def save(name,x,level=.8,loop=False):
    x=x-x.mean(); x=x/(np.abs(x).max()+1e-9)*level
    if not loop: x=x[:np.flatnonzero(np.abs(x)>.0025)[-1]+1].copy() # no dead air after the echo
    if not loop: k=int(R*.004); x[:k]*=np.linspace(0,1,k); x[-k*20:]*=np.linspace(1,0,k*20)
    with wave.open(os.path.join(OUT,name+".wav"),"wb") as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(R); w.writeframes((x*32767).astype("<i2").tobytes())
def at(x,y,when,wrap=False):
    a=int(when*R)
    if wrap: np.add.at(x,(a+np.arange(len(y)))%len(x),y); return
    e=min(len(x),a+len(y))
    if e>a: x[a:e]+=y[:e-a]
def glide(f): return np.sin(2*np.pi*np.cumsum(f)/R)

# air moving through a long bore: the tube hums at its own notes
s=16; x=noise(s,30,240,-.5)*(.45+.55*slow(s,.5,1))
for f,a,k in ((58,.5,2),(87,.42,3),(131,.26,4),(196,.16,5),(294,.09,6)): x+=noise(s,f*.985,f*1.015)*a*slow(s,.6,k)**1.5
save("TunnelWind",x+noise(s,500,1700,-.3)*slow(s,.7,9)**3*.30,.7,True)
# something heavy going by behind the wall, slowly, with the floor joining in
s=11; T=t(s); swell=np.exp(-((T-5)/2.5)**2); x=noise(s,20,95,-.3)*swell*1.5+noise(s,90,420,-.6)*swell**1.6*.5; gap=.62
for k in range(16):
    for j,g in ((0,1),(.13,.8)):
        w=.6+k*gap+j; u=t(.22); at(x,(np.sin(2*np.pi*47*u)*np.exp(-u/.05)+noise(.22,150,900)*np.exp(-u/.018)*.35)*g*.8*np.exp(-((w-5)/2.4)**2),w)
save("TrainRumble",room(x+noise(s,1800,5200)*swell**3*.05,1.6,.35,25),.9)
# flanges on a curve
for i in range(2):
    s=3.4+i*.8; T=t(s); f=(1480-260*i)*(1+.05*slow(s,2.5,20+i)+.012*np.sin(2*np.pi*6.3*T)); env=np.sin(np.pi*T/s)**1.5*(.35+.65*slow(s,9,22+i))
    x=sum(glide(f*m)*a for m,a in ((1,1),(1.51,.5),(2.02,.42),(2.74,.25),(3.9,.12)))*env+noise(s,1500,6500)*env**2*.35; save("RailScreech%d"%i,room(x,2.6,.72,9),.65)
# doors and duty valves letting go of their air
s=1.7; T=t(s); x=noise(s,1200,8500,-.1)*(np.exp(-T/.32)*(1-np.exp(-T/.012)))*.8+noise(s,250,1100)*np.exp(-T/.14)*.35
for w,g in ((.02,.9),(1.02,1),(1.10,.5)): u=t(.3); at(x,(np.sin(2*np.pi*88*u)*np.exp(-u/.045)+np.sin(2*np.pi*410*u)*np.exp(-u/.03)*.5+noise(.3,300,3500)*np.exp(-u/.01)*.7)*g,w)
save("DoorHiss",room(x,.7,.28),.7)
# a transformer with a loose plate: 60 Hz and its family
s=4; T=t(s); x=sum(np.sin(2*np.pi*60*k*T+k)*a for k,a in ((1,.5),(2,1),(3,.22),(4,.5),(6,.3),(8,.16),(10,.1),(14,.06)))*(.86+.14*np.sin(2*np.pi*.5*T)); x+=np.sign(np.sin(2*np.pi*120*T))*noise(s,900,3200)*.22*slow(s,3,31)
save("ElectricHum",x,.5,True)
# water finding its way down through the brick, in a big hard room
s=14; x=np.zeros(int(R*s))
for k in range(26):
    f=rng.choice((620,780,930,1120,1390,1700))*rng.uniform(.94,1.06); u=t(.13); d=glide(f*(1+1.0*u/.13))*np.exp(-u/.022); d[:60]+=rng.standard_normal(60)*.25; at(x,d*rng.uniform(.15,1)**1.4,rng.random()*s,True)
for k in range(5): # one leak keeps time
    u=t(.12); at(x,glide(840*(1+.9*u/.12))*np.exp(-u/.024)*.55,.8+k*2.8,True)
save("TunnelDrip",ring(x,2.4,.5)+noise(s,2200,6500)*(.35+.65*slow(s,2,41))*.018,.6,True)
# riveted steel with the street sitting on it
for i in range(3):
    s=3.6+.7*i; T=t(s); f=(52+17*i)*(1+.30*slow(s,1.6,50+i)-.10*T/s); ph=2*np.pi*np.cumsum(f)/R; grip=slow(s,19,60+i)**2.2
    x=sum(np.sin(ph*k*(1+.0007*k*k))/k**.65*slow(s,5,70+i*20+k) for k in range(1,19))*grip*np.sin(np.pi*T/s)**.6
    for k in range(3+i): u=t(.5); at(x,sum(np.sin(2*np.pi*q*u)*np.exp(-u/d) for q,d in ((113,.12),(287,.09),(533,.05),(1210,.02)))*rng.uniform(.4,1.1),rng.uniform(.3,s-.7))
    save("MetalGroan%d"%i,room(x,2.4,.55,11),.8)
# ---- the public address: horn speakers, half of them torn, in an empty hall
def horn(x,drive=2.2):
    n=len(x); f=np.fft.rfftfreq(n,1/R); m=np.exp(-(np.maximum(0,480-f)/150)**2-(np.maximum(0,f-2900)/500)**2)*(1+.9*np.exp(-((f-1250)/190)**2)+.7*np.exp(-((f-2300)/160)**2)); y=np.fft.irfft(np.fft.rfft(x)*m,n); y/=np.abs(y).max()+1e-9; return np.tanh(y*drive)
s=4.2; T=t(s); x=np.zeros(int(R*s)); wow=1+.007*np.sin(2*np.pi*.9*T)
for f,w in ((659.3,.15),(523.3,.85),(392,1.55)):
    u=t(2.2); at(x,sum(np.sin(2*np.pi*f*m*u)*a*np.exp(-u/d) for m,a,d in ((1,1,.75),(2,.35,.4),(3.01,.18,.22),(4.2,.08,.1))),w)
save("PAChime",room(horn(np.interp(np.cumsum(wow)-1,np.arange(len(x)),x),1.6)+noise(s,600,2800)*.03,2.8,.45),.6)
VOW=((730,1090,2440),(530,1840,2480),(390,1990,2550),(570,840,2410),(440,1020,2240),(300,870,2240),(640,1190,2390))
for i in range(2): # the cadence of an announcement; the words are gone
    s=6.4+i; n=int(R*s); src=np.zeros(n); T=t(s); w=.35; syll=[]
    while w<s-.9:
        d=rng.uniform(.10,.21); syll.append((w,d,VOW[rng.integers(7)],rng.random()<.45)); w+=d+rng.choice((.02,.03,.05,.34),p=(.4,.3,.18,.12))
    pitch=(104+9*i)*(1+.16*slow(s,2.2,80+i)-.10*T/s); buzz=np.zeros(n); ph=np.cumsum(pitch)/R; hits=np.flatnonzero(np.diff(np.floor(ph))); buzz[hits]=1; buzz=np.convolve(buzz,np.exp(-np.arange(200)/28.),"same")
    for w,d,V,hiss in syll:
        a=int(w*R); m=int(d*R); seg=buzz[a:a+m]+rng.standard_normal(m)*.012; f=np.fft.rfftfreq(m,1/R); H=sum(g/(1+((f-c)/b)**2) for c,b,g in zip(V,(75,100,140),(1,.62,.3))); y=np.fft.irfft(np.fft.rfft(seg)*H,m)*np.sin(np.pi*np.arange(m)/m)**.5; src[a:a+m]+=y/(np.abs(y).max()+1e-9)*rng.uniform(.6,1)
        if hiss: h=noise(.07,2000,2900)*np.sin(np.pi*t(.07)/.07)*.35; at(src,h,max(0,w-.05))
    y=horn(src,3.2); drop=slow(s,8,90+i); y*=np.where(drop<.2,.06,1)*(.7+.3*np.sign(np.sin(2*np.pi*(31+6*i)*T))*(slow(s,1.5,95+i)>.62)) # a torn cone and a bad joint
    y+=noise(s,500,3000)*.05+np.sin(2*np.pi*120*T)*.03; late=np.zeros(n+int(.23*R)); late[:n]+=y; late[int(.23*R):]+=y*.42; save("PAVoice%d"%i,room(late,2.6,.42),.6)
# ---- the Motorman
s=1.5; T=t(s); blow=np.minimum(1,T/.05)*np.minimum(1,(1.35-T).clip(0)/.12); trill=.55+.45*np.sin(2*np.pi*27*T); f=np.minimum(1,.93+T/.6)
x=(glide(2350*f)*.8+glide(2790*f)*.55+glide(4700*f)*.15)*blow*trill+noise(s,1900,5200)*blow*.3; save("MotorWhistle",room(x,2.8,.5),.75)
s=.9; T=t(s); saw=((120*T)%1)*2-1; x=(np.sign(saw)*.5+noise(s,900,7500)*(slow(s,140,99)>.42)*1.1)*np.exp(-T/.2)+noise(s,50,300)*np.exp(-T/.07)*1.4; save("RailArc",room(x,1.3,.3),.85)
print(len([f for f in os.listdir(OUT)]),"sounds")
