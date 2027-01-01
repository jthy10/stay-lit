"""Cuts the campaign's film score out of Scott Buckley's recordings (CC BY 4.0, see SOURCES-score.md).
python score_cut.py [Name ...]      Any Python with numpy; no names cuts everything. Needs ffmpeg.
Nothing is composed or synthesised here: every cue is one stretch of a finished piece, cut on its own bar lines, faded, and brought to one loudness.
A loop is cut from bar line to bar line. Its last moments fade into what the piece plays just before the loop's first bar, so the turn is the piece's own."""
import json, os, re, subprocess, sys
import numpy as np
HERE=os.path.dirname(os.path.abspath(__file__)); OUT=os.path.join(HERE,"Score"); RAW=os.environ.get("SCORE_RAW","D:/StayLitCampaign/score/mp3")
FF=os.environ.get("FFMPEG","D:/EarthCraft-promo-v2/downloads/ffmpeg/ffmpeg-9.1-essentials_build/bin/ffmpeg.exe"); R=32000; LOUD=-18.0; TOP=-1.5
# name: file, from, to (seconds in the piece), loop?, fade in, fade out, turn (seconds over which a loop closes)
def bars(t0,length,a,b): return (t0+a*length,t0+b*length)
N=("sb_nightfall",.663,1.5); D=("sb_red",.028,1.92); W=("HourOfTheWitch",.024,2.0); J=("Juggernaut",.020,1.92); G=("sb_goliath",.104,4/3); E=("sb_monomyth_7_theencounter",.747,1.5); F=("sb_monomyth_11_thefury",.332,240/176); S=("sb_monomyth_6_thespacesbetween",1.380,4.0); L=("TheLongDark",1.433,24/13)
def on(p,a,b,loop=True,fi=.004,fo=.0,turn=.35): return (p[0],)+bars(p[1],p[2],a,b)+(loop,fi,fo,turn)
CUES={
 # the towns: one piece in C minor, 160 beats a minute, at three heights
 "TownCalm":on(N,56,80), "TownTense":on(N,8,56), "TownFight":on(N,116,148), "TownEnd":(N[0],N[1]+164*1.5,262.0,False,.004,3,0),
 # the mountain: F minor, 125
 "HillTense":on(D,52,68), "HillFight":on(D,68,100), "HillEnd":(D[0],D[1]+100*1.92,207.5,False,.004,3,0),
 # the hotel: B flat, 120
 "TowerTense":on(W,4,20), "TowerFight":on(W,72,96), "TowerEnd":(W[0],W[1]+100*2.0,214.0,False,.004,4,0),
 # the bosses
 "BossIn":on(G,0,30,False), "BossA":on(G,84,132), "BossAEnd":(G[0],G[1]+276*4/3,379.0,False,.01,3,0), "BossB":on(J,76,108), "BossBEnd":(J[0],J[1]+108*1.92,221.0,False,.004,3,0),
 # quiet
 "RestLonely":on(S,8,24,turn=1.5), "RestDark":on(L,8,40,turn=.9), "RestHotel":("Anabasis_I",159.0,209.0,True,.004,0,4.0),
 # the roof: a slow climb, then the last trial; its drop falls on the last second
 "RoofWait":on(E,90,144,False,2.5,.05), "RoofStand":("sb_monomyth_11_thefury",F[1]+60*F[2],411.0,False,.004,6,0),
 # the scenes
 "Home":("sb_monomyth_12_therestoration",17.6,161.0,False,.02,6,0), "Duty":("sb_monomyth_3_thethingsthatbindushere",.6,78.2,False,.004,3,0), "Solo":("sb_monomyth_4_thevision",79.0,164.5,False,.6,4,0),
 "Air":("sb_monomyth_5_theexodus",1.268,73.3,False,.02,3,0), "Rise":("sb_monomyth_10_therise",114.9,163.0,False,.03,5,0), "Wonder":("sb_monomyth_10_therise",1.191,31.5,False,.02,3,0),
 "Big":("Echoes",233.0,292.0,False,1.0,6,0), "Dread":("sb_fading",434.0,461.5,False,16,.3,0), "Low":("sb_fading",8.0,50.0,True,.004,0,5.0)}
def read(f,a,b):
    """Exactly from a to b, with the piece's own sound before and after for the turn of a loop."""
    n=int(round((b-a)*R)); p=subprocess.run([FF,"-nostdin","-v","error","-i",f,"-af","aresample=%d:resampler=swr:filter_size=64,atrim=start_sample=%d:end_sample=%d"%(R,round(a*R),round(a*R)+n),"-ac","2","-f","f32le","-"],capture_output=True)
    x=np.frombuffer(p.stdout,np.float32).reshape(-1,2).astype(float); return np.vstack([x,np.zeros((n-len(x),2))]) if len(x)<n else x[:n]
def loudness(x):
    p=subprocess.run([FF,"-hide_banner","-nostats","-f","f32le","-ar",str(R),"-ac","2","-i","-","-af","ebur128=peak=true","-f","null","-"],input=x.astype(np.float32).tobytes(),capture_output=True).stderr.decode("utf8","ignore"); s=p[p.rfind("Summary:"):]
    return float(re.search(r"I:\s+(-?[\d.]+) LUFS",s).group(1)),float(re.search(r"Peak:\s+(-?[\d.]+|-inf) dBFS",s).group(1).replace("-inf","-99"))
def cut(name):
    f,a,b,loop,fi,fo,turn=CUES[name]; f=os.path.join(RAW,f+".mp3"); x=read(f,a,b); n=int(turn*R)
    if loop:
        pre=read(f,a-turn,a); w=np.linspace(0,1,n)[:,None]; x[-n:]=x[-n:]*np.cos(w*np.pi/2)+pre*np.sin(w*np.pi/2)
    else:
        k=int(fi*R); x[:k]*=np.sin(np.linspace(0,1,k)*np.pi/2)[:,None]**2; k=int(fo*R)
        if k: x[-k:]*=np.cos(np.linspace(0,1,k)*np.pi/2)[:,None]**2
    I,P=loudness(x); g=LOUD-I; held=max(0,P+g-TOP) # a quiet piece with one high peak: the peak is held down a little rather than the whole left quiet
    y=x*10**(g/20)
    p=subprocess.run([FF,"-nostdin" if False else "-y","-v","error","-f","f32le","-ar",str(R),"-ac","2","-i","-"]+(["-af","alimiter=level=false:limit=%.4f:attack=4:release=120:latency=true"%10**(TOP/20)] if held>0 else [])+["-c:a","libvorbis","-q:a","7",os.path.join(OUT,name+".ogg")],input=y.astype(np.float32).tobytes(),capture_output=True)
    if p.returncode: print(p.stderr.decode()); return None
    z=y; s=int(R*.02); jump=np.abs(z[0]-z[-1]).max() if loop else 0; flat=np.abs(np.diff(z[-s:],axis=0)).max()
    print("%-11s %6.2f s  was %6.1f LUFS  gain %+5.1f  peak held %4.1f dB%s"%(name,len(x)/R,I,g,held,"  turn: step %.4f, usual %.4f"%(jump,flat) if loop else ""),flush=True); return len(x)/R
if __name__=="__main__":
    os.makedirs(OUT,exist_ok=True); t=[cut(n) for n in (sys.argv[1:] or CUES)]; print("%d cues, %.1f minutes"%(len(t),sum(filter(None,t))/60))
