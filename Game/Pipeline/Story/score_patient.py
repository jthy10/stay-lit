"""Patient Zero's own sounds, cut out of recordings of real people and animals (all CC0, see SOURCES-score.md): hands, nails, breath, throat, call, joints.
python -I score_patient.py <folder with the downloads> <ffmpeg.exe>.  Writes Pz/<Name>.ogg, one channel, dry. Only cutting, joining, fading, level, and rumble taken off."""
import sys,os,subprocess,numpy as np
SRC,FF=sys.argv[1:3];OUT=os.path.dirname(os.path.abspath(__file__))+"/Pz";os.makedirs(OUT,exist_ok=True);R=44100
# name: recording, pieces (from, to) joined by a short crossing, loudest 50 ms in dB, fade out, low cut in Hz
ALL={"PzShriek0":(320740,[(.27,1.05),(2.78,3.22)],-10,.06,120),"PzShriek1":(320740,[(4.33,5.15),(7.28,7.74)],-10,.06,120),
"PzClick0":(688417,[(4.59,5.345)],-15,.03,120),"PzClick1":(688417,[(8.70,9.785)],-15,.03,120),"PzClick2":(688417,[(10.035,10.77)],-15,.03,120),
"PzPalm0":(51148,[(1.77,1.93)],-12,.06,60),"PzPalm1":(51148,[(.30,.50)],-12,.08,60),"PzPalm2":(51148,[(1.16,1.31)],-12,.06,60),"PzPalm3":(51148,[(3.58,3.71)],-12,.05,60),
"PzNail0":(569255,[(26.59,26.75)],-18,.05,500),"PzNail1":(569255,[(27.13,27.28)],-18,.05,500),"PzNail2":(569255,[(28.01,28.16)],-18,.05,500),"PzNail3":(569255,[(33.01,33.15)],-18,.05,500),
"PzBreath0":(844097,[(3.88,4.50)],-19,.06,150),"PzBreath1":(844097,[(4.29,4.83)],-19,.06,150),
"PzSniff0":(516473,[(.72,1.26)],-21,.05,200),"PzSniff1":(516473,[(2.54,3.31)],-21,.05,200),"PzSniff2":(516473,[(4.42,5.10)],-21,.05,200),
"PzCrack0":(621977,[(0,.60)],-15,.06,100),"PzCrack1":(449608,[(1.0,1.68)],-15,.06,100)}
SCRAPE={"PzNail0":3.88,"PzNail1":5.76,"PzNail2":7.56,"PzNail3":11.05} # the nail ticks, then drags: stone on rock, recording 354094, laid under the tick
def load(i,cut):
    r=subprocess.run([FF,"-nostdin","-v","error","-i","%s/%d.mp3"%(SRC,i),"-af","highpass=f=%d,highpass=f=%d"%(cut,cut),"-ac","1","-ar",str(R),"-f","f32le","-"],capture_output=True);return np.frombuffer(r.stdout,np.float32).astype(float)
for n,(i,parts,level,out,cut) in ALL.items():
    w=load(i,cut);x=np.zeros(0)
    for a,b in parts:
        y=w[int(a*R):int(b*R)].copy();k=int(.07*R)
        if len(x): h=np.linspace(0,np.pi/2,k);x=np.r_[x[:-k],x[-k:]*np.cos(h)+y[:k]*np.sin(h),y[k:]]
        else: x=y
    if n in SCRAPE:
        a=int(.035*R);m=len(x)-a;z=load(354094,700)[int(SCRAPE[n]*R):][:m].copy();z*=np.minimum(1,np.arange(m)/(.01*R))*np.linspace(1,.25,m);x[a:]+=z*(.11*np.abs(x).max()/np.sqrt((z**2).mean()))
    f=int(.003*R);o=int(out*R);x[:f]*=np.linspace(0,1,f);x[-o:]*=np.linspace(1,0,o)**1.5;k=int(.05*R)
    loud=max(np.sqrt((x[j:j+k]**2).mean()) for j in range(0,len(x)-k,k//4));g=min(10**(level/20)/loud,1.6/np.abs(x).max());x*=g;c=.84 # a sharp tick may lean on the ceiling a little
    x=np.where(np.abs(x)<c*.6,x,np.sign(x)*(c*.6+c*.4*np.tanh((np.abs(x)-c*.6)/(c*.4))))
    subprocess.run([FF,"-nostdin","-v","error","-y","-f","f32le","-ar",str(R),"-ac","1","-i","-","-c:a","libvorbis","-q:a","7",OUT+"/"+n+".ogg"],input=x.astype(np.float32).tobytes(),check=True)
    S=np.abs(np.fft.rfft(x))**2;q=np.fft.rfftfreq(len(x),1/R);e=20*np.log10(np.array([np.sqrt((x[j:j+441]**2).mean())+1e-5 for j in range(0,len(x)-441,441)]));print("%-10s %.2f s, peak %.2f, gain %+.0f dB, middle of the sound %5.0f Hz, by 30 ms:"%(n,len(x)/R,np.abs(x).max(),20*np.log10(g),(S*q).sum()/S.sum())," ".join("%.0f"%v for v in e[::3][:38]))
