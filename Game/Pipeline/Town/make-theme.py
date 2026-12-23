# Original Stay Lit main-menu theme, synthesised from scratch. 80 BPM, D minor, 72 s.
# Every layer is written into a circular buffer and the hall is a circular
# convolution, so the end runs into the beginning without a seam.
import numpy as np, wave, sys, os
SR=48000; BEAT=60/80; BARS=24; T=BARS*4*BEAT; N=int(SR*T); rng=np.random.default_rng(13)
t=np.arange(N)/SR; dry=np.zeros((N,2)); wet=np.zeros((N,2))
hz=lambda m:440*2**((m-69)/12)
def add(sig,at,gain=1.,pan=0.,send=.5):
    i=(int(at*SR)+np.arange(len(sig)))%N
    lr=np.stack([sig*np.sqrt((1-pan)/2),sig*np.sqrt((1+pan)/2)],1)*gain
    np.add.at(dry,i,lr*(1-send*.5)); np.add.at(wet,i,lr*send)
def lowpass(x,fc,order=2):
    f=np.fft.rfftfreq(len(x),1/SR); return np.fft.irfft(np.fft.rfft(x)/(1+(f/fc)**(2*order))**.5,len(x))
def bandpass(x,lo,hi):
    f=np.fft.rfftfreq(len(x),1/SR); return np.fft.irfft(np.fft.rfft(x)*np.exp(-(np.log(np.maximum(f,1)/np.sqrt(lo*hi))/np.log(hi/lo)*1.8)**2),len(x))
def saw(f,n,detune=0,vib=0.,rate=5.1):
    x=np.arange(n)/SR; ph=f*(1+detune)*x+rng.random()+vib*f*np.sin(2*np.pi*rate*x+rng.random()*6)/(2*np.pi*rate)
    out=np.zeros(n)
    for k in range(1,min(40,int(9000/f))): out+=np.sin(2*np.pi*k*ph)/k
    return out
def env(n,a,r):
    e=np.ones(n); a,r=int(a*SR),int(r*SR); e[:a]=np.sin(np.linspace(0,np.pi/2,a))**2; e[-r:]*=np.cos(np.linspace(0,np.pi/2,r))**2; return e
bar=4*BEAT
# Harmony: two bars each, Dm Bb Gm A | Dm Eb Gm A/C# ...
roots=[38,34,31,33,38,39,31,37,38,34,39,33]
chord=[(50,57,62,65),(50,58,62,65),(50,55,58,62),(49,57,61,64),(50,57,62,65),(51,55,58,63),(50,55,58,62),(49,55,58,64),(50,57,62,69),(50,58,65,70),(51,58,63,67),(49,57,61,67)]
power=np.interp(np.arange(BARS),[0,4,8,12,16,20,22,23],[.12,.35,.62,.55,1,1,.6,.2])
# Sub drone that breathes under everything.
for c,r in enumerate(roots):
    n=int(SR*(2*bar+1.2)); x=np.arange(n)/SR
    d=np.sin(2*np.pi*hz(r)*x)+.5*np.sin(2*np.pi*hz(r-12 if r>36 else r)*x+.4)+.22*lowpass(saw(hz(r),n,.002)+saw(hz(r),n,-.003),260)
    add(d*env(n,1.0,1.2)*(.8+.2*np.sin(2*np.pi*.31*x)),c*2*bar,.17,0,.25)
# Low strings and brass swell.
for c,ch in enumerate(chord):
    p=power[c*2]; n=int(SR*(2*bar+1.6))
    for v,m in enumerate(ch):
        s=sum(saw(hz(m),n,d,.0035) for d in(-.004,.0005,.0045)); s=lowpass(s,500+1500*p)
        add(s*env(n,1.5,1.6),c*2*bar,.020+.024*p,(v-1.5)*.42,.75)
    if p>.5:
        for m in(roots[c],roots[c]+12):
            s=saw(hz(m),n,.001)+saw(hz(m),n,-.0015); swell=np.linspace(.15,1,n)**1.6
            add(lowpass(s,900)*swell*env(n,.3,.5),c*2*bar,.05*p,rng.uniform(-.2,.2),.55)
# Ghost choir: vowel formants over breathy, unsteady voices.
for c,ch in enumerate(chord):
    if c in(0,1): continue
    n=int(SR*(2*bar+2)); p=power[c*2]
    for m in ch[1:]:
        for sgn in(-1,1):
            s=saw(hz(m+12),n,sgn*.005,.011,4.6+rng.random())+rng.normal(0,.25,n)
            s=bandpass(s,480,760)*1.2+bandpass(s,950,1250)*.7+bandpass(s,2500,2950)*.18
            add(s*env(n,2.0,2.0),c*2*bar,.030+.035*p,sgn*.65,1.)
# Racing string ostinato, sul ponticello.
fig=[0,7,8,7,0,7,12,8]
for b in range(4,22):
    r=roots[b//2]; r+=24 if r<37 else 12
    for k in range(16):
        n=int(SR*.21); m=r+fig[(k)%8]+(12 if b>=16 and k%4==2 else 0); acc=1 if k%4==0 else .55
        s=lowpass(saw(hz(m),n,.002)+saw(hz(m),n,-.004)+rng.normal(0,.12,n),1100+2600*power[b]*acc)
        add(s*np.exp(-np.arange(n)/SR*13)*env(n,.006,.05),b*bar+k*BEAT/4,.075*power[b]*acc,.45*(-1)**k,.4)
# Taiko and doom hits.
def drum(f,length,click):
    n=int(SR*length); x=np.arange(n)/SR; ph=2*np.pi*(f*x+f*1.6*.045*(1-np.exp(-x/.045)))
    return np.tanh(1.7*np.sin(ph)*np.exp(-x/(length*.24)))+click*lowpass(rng.normal(0,1,n),1800)*np.exp(-x/.018)
for b in range(BARS):
    p=power[b]
    if b%4==0 or b in(18,22): add(drum(34,3.4,.7),b*bar,.62 if b else .5,0,.65)
    if 8<=b<22:
        for beat,g in((0,1),(1.5,.6),(2,.8),(3,.55),(3.5,.75))if b%2==0 else((0,1),(.75,.5),(1.5,.7),(2.5,.8),(3,.6),(3.25,.6),(3.5,.8),(3.75,.9)):
            add(drum(62+rng.uniform(-3,3),.8,.8),b*bar+beat*BEAT,.36*p*g,rng.uniform(-.5,.5),.45)
    elif b<8 or b>=22:
        for beat in(0,.42): add(drum(48,.5,.05),b*bar+beat*BEAT,.30,0,.15)     # heartbeat
# A broken music box carries the tune.
tune=[(2,0,74),(2,1.5,77),(2,3,76),(3,1,69),(4,0,70),(4,1.5,74),(4,3,73),(5,1,69),(6,0,67),(6,1.5,70),(6,3,69),(7,1,61),(12,0,74),(12,1.5,77),(12,3,81),(13,1,80),(14,0,79),(14,1.5,75),(14,3,74),(15,1,73),(22,0,74),(22,1.5,77),(22,3,76),(23,1,69),(0,2,62),(1,2,61)]
for b,beat,m in tune:
    n=int(SR*3.2); x=np.arange(n)/SR; f=hz(m+12)*(1+rng.normal(0,.0035))
    s=sum(a*np.sin(2*np.pi*f*r*x)*np.exp(-x*d) for r,a,d in((1,1,1.8),(2.76,.45,3.8),(5.4,.22,7.5),(1.006,.5,1.6)))
    add(s*env(n,.002,.4),b*bar+beat*BEAT+rng.uniform(0,.03),.085,rng.uniform(-.4,.4),1.)
# High violins shriek into the climax, then again before the loop turns over.
for start,length,top in((13.0,3*bar,86),(20.0,2*bar,87)):
    n=int(SR*length); x=np.linspace(0,1,n)
    for k in range(7):
        f=hz(top-9+rng.uniform(-1,1)+x*(8+k*.35)); ph=np.cumsum(f)/SR
        s=sum(np.sin(2*np.pi*j*ph)/j for j in range(1,7))*(1+.5*np.sin(2*np.pi*(9+k)*x*length))
        add(s*x**2.4*env(n,.2,.06),start*bar,.017,(k-3)/3.4,.8)
# Whispering wind.
wind=bandpass(rng.normal(0,1,N),260,900); add(wind*(.5+.5*np.sin(2*np.pi*3*t/T+1)),0,.05,-.6,.6)
wind=bandpass(rng.normal(0,1,N),420,1500); add(wind*(.5+.5*np.sin(2*np.pi*4*t/T+3)),0,.03,.6,.6)
# Four-second stone hall.
n=int(SR*4.2); x=np.arange(n)/SR
for ch in range(2):
    ir=lowpass(rng.normal(0,1,n)*np.exp(-x*1.55),3600); ir[:int(.021*SR)]=0; ir/=np.sqrt((ir**2).sum())
    pad=np.zeros(N); pad[:n]=ir
    dry[:,ch]+=.75*np.fft.irfft(np.fft.rfft(wet[:,ch])*np.fft.rfft(pad),N)
f=np.fft.rfftfreq(N,1/SR)
for ch in range(2): dry[:,ch]=np.fft.irfft(np.fft.rfft(dry[:,ch])*(f/28)**2/(1+(f/28)**2),N)
mix=dry/np.percentile(np.abs(dry),99.7)*.8; mix=np.tanh(mix*1.15); mix*=.89/np.abs(mix).max()
out=sys.argv[1]
with wave.open(out,'wb') as w: w.setnchannels(2);w.setsampwidth(2);w.setframerate(SR);w.writeframes((mix*32767).astype('<i2').tobytes())
r=[20*np.log10(np.sqrt((mix[int(i*bar*2*SR):int((i+1)*bar*2*SR)]**2).mean())) for i in range(12)]
F=np.abs(np.fft.rfft(mix.mean(1)))**2; b=lambda lo,hi:10*np.log10(F[(f>=lo)&(f<hi)].sum()/F.sum())
print('level per two bars dB',' '.join(f'{v:.0f}' for v in r)); print('bands dB sub/low/mid/high/air',*(round(b(*p)) for p in((20,80),(80,250),(250,1000),(1000,4000),(4000,12000)))); print('seam',np.abs(mix[0]-mix[-1]).max(),'typical step',np.abs(np.diff(mix[:,0])).mean())
