"""Harrow Street's far-off train horn: TrainHorn0-2, stereo. Real freight horns heard down a real 300 m tunnel (all CC0, see Horn/sources.txt).
Run with Blender, whose aud module reads the MP3s: blender -b --factory-startup -P metro_horn.py. Bring in with sounds_only.py."""
import os, wave, aud
import numpy as np
R=48000; HERE=os.path.dirname(os.path.abspath(__file__)); OUT=os.path.join(HERE,"Sounds"); rng=np.random.default_rng(1904)
def load(id):
    s=aud.Sound.file(os.path.join(HERE,"Horn",id+".mp3")).resample(R,aud.RESAMPLE_QUALITY_HIGH) if hasattr(aud,"RESAMPLE_QUALITY_HIGH") else aud.Sound.file(os.path.join(HERE,"Horn",id+".mp3")).resample(R,True)
    d=np.array(s.data(),dtype=np.float64); d=d.reshape(len(d),-1); return d if d.shape[1]==2 else np.repeat(d[:,:1],2,1)
def shape(x,curve):
    n=len(x)*2; return np.fft.irfft(np.fft.rfft(x,n,axis=0)*curve(np.fft.rfftfreq(n,1/R))[:,None],n,axis=0)[:len(x)]
def conv(x,k):
    n=1<<int(np.ceil(np.log2(len(x)+len(k)))); return np.fft.irfft(np.fft.rfft(x,n,axis=0)*np.fft.rfft(k,n,axis=0),n,axis=0)[:len(x)+len(k)-1]
def cut(x,a,b,up=.05,down=.5):
    y=x[int(a*R):int(b*R)].copy(); u=int(up*R); d=int(down*R); y[:u]*=(np.linspace(0,1,u)**2)[:,None]; y[-d:]*=(np.cos(np.linspace(0,np.pi,d))*.5+.5)[:,None]; return y
def slower(x,by):
    """Lower and longer, as a bigger, heavier horn."""
    i=np.arange(int(len(x)*by))/by; i=i[i<len(x)-1]; return np.stack([np.interp(i,np.arange(len(x)),x[:,c]) for c in (0,1)],1)
def echo(id):
    k=load(id); a=int(np.abs(k).max(1).argmax()); k=k[max(0,a-24):]; k=shape(k,lambda f:np.clip((f-70)/80,0,1))
    e=np.sqrt(np.convolve((k**2).mean(1),np.ones(2400)/2400,"same")); floor=np.median(e[-R//2:]); end=np.flatnonzero(e>floor*2.2); end=int(end[-1]) if len(end) else len(k)
    print("echo",id,"%.2f s used, %.0f dB over its noise"%(end/R,20*np.log10(e.max()/(floor+1e-12)))); k=k[:end]; k*=(np.linspace(1,0,len(k))**.6)[:,None]; return k/np.sqrt((k**2).sum(0).mean())
TUNNEL=echo("846029"); HALL=echo("537673")
def far(name,parts,down,dry,wet,hall):
    x=np.zeros((int(R*(max(w+len(p)/R*down for w,p in parts)+.2)),2))
    for w,p in parts: p=slower(p,down); p=p/np.sqrt(np.sort((p**2).mean(1))[-len(p)//2:].mean()); a=int(w*R); x[a:a+len(p)]+=p[:len(x)-a]
    x=shape(x,lambda f:np.clip((f-110)/120,0,1)/np.sqrt(1+(f/2300)**3.2)) # distance eats the top; the rasp in the middle stays
    # air moving between here and there: the level and the brightness wander
    g=rng.standard_normal(int(len(x)/R*5)+3); g=np.interp(np.arange(len(x))/R*5,np.arange(len(g)),g); soft=shape(x,lambda f:1/(1+(f/700)**2)); m=np.clip(.32+.2*g,0,.85)[:,None]; x=(x*(1-m)+soft*m)*(1+.10*g)[:,None]
    t=conv(x,TUNNEL); h=conv(t,HALL); n=len(h); y=np.zeros((n,2)); r=lambda z:z/np.sqrt((z**2).mean())
    lv=np.sqrt((x**2).mean()*len(x)); y[:len(x)]+=x*dry; y[:len(t)]+=t*(lv/np.sqrt((t**2).sum()/2)/1)*np.sqrt(1)*wet; y+=h*(lv/np.sqrt((h**2).sum()/2))*hall
    for w,gain,c in ((.47,.30,0),(.93,.20,1),(1.52,.12,0)): # the far ends answer, one side and then the other
        a=int(w*R); z=soft*gain; m=min(n-a,len(z)); y[a:a+m,c]+=z[:m,c]; y[a:a+m,1-c]+=z[:m,1-c]*.35
    y/=np.abs(y).max(); y=np.tanh(y*1.6); y*=.9/np.abs(y).max(); y=y[:np.flatnonzero(np.abs(y).max(1)>.003)[-1]+1]; m=int(R*1.0); y[-m:]*=(np.linspace(1,0,m)**1.5)[:,None]
    with wave.open(os.path.join(OUT,name+".wav"),"wb") as w: w.setnchannels(2); w.setsampwidth(2); w.setframerate(R); w.writeframes((y*32767).astype("<i2").tobytes())
    print(name,"%.1f s rms %.3f"%(len(y)/R,np.sqrt((y**2).mean())))
a=load("554501"); b=load("577321"); c=load("723526")
far("TrainHorn0",((0,cut(a,2.98,6.6)),(4.3,cut(a,9.82,13.9))),1.06,.75,.75,.35)
far("TrainHorn1",((0,cut(b,7.95,11.6)),(3.6,cut(b,18.4,22.2))),1.09,.75,.75,.35)
far("TrainHorn2",((0,cut(c,3.65,9.4)),),1.04,.7,.8,.4)
