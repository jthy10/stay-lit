"""Synthesise the ash, metal and water footsteps and the set-piece sounds (original, no samples). Needs numpy; Blender's Python has it."""
import os, wave
import numpy as np
R=32000; OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),"Sounds"); rng=np.random.default_rng(77)
def noise(s,low,high,slope=0.0):
    n=int(R*s); f=np.fft.rfftfreq(n,1/R); mag=np.exp(-(np.maximum(0,low-f)/(low*.35+1))**2-(np.maximum(0,f-high)/(high*.35+1))**2)*np.maximum(f,20)**slope
    x=np.fft.irfft(mag*np.exp(2j*np.pi*rng.random(len(f))),n); return x/np.abs(x).max()
def slow(s,rate,seed):
    n=max(3,int(s*rate)); g=np.random.default_rng(seed).random(n); u=np.arange(int(R*s))/(R*s)*n; i=u.astype(int)%n; f=u%1; f=f*f*(3-2*f); return g[i]*(1-f)+g[(i+1)%n]*f
def t(s): return np.arange(int(R*s))/R
def room(x,decay,wet):
    m=int(R*decay*2.2); k=rng.standard_normal(m)*np.exp(-np.arange(m)/(R*decay*.36)); n=len(x)+m; y=np.fft.irfft(np.fft.rfft(x,n)*np.fft.rfft(k,n),n); y/=np.abs(y).max()+1e-9; z=np.zeros(n); z[:len(x)]=x; return z*(1-wet)+y*wet*np.abs(x).max()
def save(name,x,level=.8,loop=False):
    x=x/(np.abs(x).max()+1e-9)*level
    if not loop: k=int(R*.004); x[:k]*=np.linspace(0,1,k); x[-k*10:]*=np.linspace(1,0,k*10)
    with wave.open(os.path.join(OUT,name+".wav"),"wb") as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(R); w.writeframes((x*32767).astype("<i2").tobytes())
def at(x,y,when):
    a=int(when*R); e=min(len(x),a+len(y)); x[a:e]+=y[:e-a]
for i in range(4):
    # ash: a soft, dry puff with grit and a little charcoal snapping under the sole
    T=t(.34); x=noise(.34,140,1500,-.35)*np.exp(-T/.055)*(1-np.exp(-T/.006))+noise(.34,1800,6500)*np.exp(-((T-.05)/.045)**2)*.32
    for k in range(5+i): m=int(R*.006); a=rng.uniform(.015,.17); at(x,rng.standard_normal(m)*np.exp(-np.arange(m)/(m*.2))*rng.uniform(.1,.4),a)
    save("StepAsh%d"%i,x,.7)
    # grating: heel and toe strike a plate that rings briefly
    x=np.zeros(int(R*.5))
    for when,g in ((0,1),(.075+.01*i,.55)):
        T=t(.42); y=sum(a*np.sin(2*np.pi*f*(1+.03*i)*T+rng.random()*6)*np.exp(-T/d) for f,a,d in ((182,.9,.05),(411,.8,.07),(733,.55,.09),(1290,.35,.07),(2240,.22,.05),(3610,.12,.03)))+noise(.42,300,5000)*np.exp(-T/.012)*.9; at(x,y*g,when)
    save("StepMetal%d"%i,room(x,.35,.18),.7)
    # water: a slap, then the splash falling back
    x=np.zeros(int(R*.62)); T=t(.6); at(x,noise(.6,220,2600,-.2)*np.exp(-T/.05)*(1-np.exp(-T/.004)),0); at(x,noise(.5,900,7000)*np.exp(-((t(.5)-.12)/.09)**2)*.45*(.4+slow(.5,50,i+3)),.02)
    for k in range(9): T=t(.05); f=rng.uniform(600,1900); at(x,np.sin(2*np.pi*np.cumsum(f*(1+1.6*T/.05))/R)*np.exp(-T/.012)*rng.uniform(.05,.22),rng.uniform(.06,.45))
    save("StepWater%d"%i,x,.7)
# a heavy breaker thrown, then the plant winding up
T=t(3.2); x=np.zeros(int(R*3.2)); k=t(.3); at(x,(noise(.3,80,3000)*np.exp(-k/.02)+np.sin(2*np.pi*96*k)*np.exp(-k/.08))*1.2,.0); at(x,noise(.3,200,4000)*np.exp(-k/.015)*.6,.16); f=28+52*np.clip((T-.3)/2,0,1)**.7; ph=2*np.pi*np.cumsum(f)/R; x+=sum(np.sin(ph*n)/n for n in range(1,9))*np.clip((T-.25)/1.6,0,1)*.35; save("Breaker",room(x,.9,.25),.85)
# winch and cable under load, seamless
s=6; T=t(s); x=sum(np.sin(2*np.pi*np.round(f*s)/s*T)*a for f,a in ((58,1),(116,.6),(174,.4),(290,.25),(466,.12)))*(.75+.25*slow(s,9,3))+noise(s,300,2600)*(.2+.3*(np.sin(2*np.pi*11*T)>.4))*.5; save("Winch",x,.6,True)
# a tree going over, far away: cracks, a long rush, the ground
s=5.5; x=np.zeros(int(R*s))
for k in range(26): m=int(R*.05); a=(rng.random()**.6)*2.4; at(x,noise(.05,250,3600)*np.exp(-np.arange(m)/(R*.008))*rng.uniform(.2,1)*(.3+a/3),a)
at(x,noise(1.7,200,2600,-.3)*np.sin(np.pi*t(1.7)/1.7*.75)**2*.9,1.5); k=t(1.6); at(x,noise(1.6,26,190,-.5)*np.exp(-k/.32)*2.2,3.05); at(x,noise(1.6,300,3000)*np.exp(-k/.2)*.5,3.05); save("TreeFall",room(x,1.8,.3),.9)
# the mine shifting overhead
s=5; T=t(s); x=noise(s,22,120,-.4)*np.sin(np.pi*T/s)**.8*(.4+slow(s,6,21))
for k in range(18): m=int(R*.03); at(x,noise(.03,400,3500)*np.exp(-np.arange(m)/(R*.004))*rng.uniform(.05,.35),rng.uniform(.6,4.4))
save("Shift",room(x,1.5,.35),.8)
# the dish: a carrier sweeping under the static
s=8; T=t(s); g=np.round(220+90*np.sin(2*np.pi*T/s)); ph=2*np.pi*np.cumsum(g-g.mean()+220)/R; x=np.sin(ph+1.5*np.sin(2*np.pi*3*T))*.35*(.3+slow(s,1.4,31))+noise(s,900,3800)*.22*(.3+slow(s,3,32))+np.sin(2*np.pi*55*T)*.3; save("Carrier",x,.5,True)
# flare or alarm klaxon
s=2.4; T=t(s); f=310+110*(np.sin(2*np.pi*T/1.2)>0); x=np.sign(np.sin(2*np.pi*np.cumsum(f)/R))*.4+np.sin(2*np.pi*np.cumsum(f*2)/R)*.3; save("Klaxon",room(x*np.minimum(1,T/.03),1.2,.4),.6)
