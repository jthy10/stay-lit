# Tiling noise plus atlases (2x2) of blood splats and bullet holes. python -I fx-textures.py OUT_DIR
import sys,struct,os
import numpy as np
O=sys.argv[1];os.makedirs(O,exist_ok=True)
def write(n,a):
    a=(np.clip(a,0,1)*255).astype(np.uint8);h,w,c=a.shape;a=a[...,[2,1,0,3]];open(f'{O}/{n}.tga','wb').write(struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,w,h,32,40)+a.tobytes())
def noise(n,base,oct,seed,ridge=False):
    r=np.random.default_rng(seed);out=np.zeros((n,n));amp=1;tot=0
    for o in range(oct):
        k=base<<o
        if k>n:break
        g=r.random((k,k));x=np.arange(n)*k/n;i=x.astype(int)%k;f=x-np.floor(x);f=f*f*f*(f*(f*6-15)+10);j=(i+1)%k
        v=(g[np.ix_(i,i)]*(1-f)+g[np.ix_(i,j)]*f)*(1-f[:,None])+(g[np.ix_(j,i)]*(1-f)+g[np.ix_(j,j)]*f)*f[:,None]
        out+=amp*(1-abs(2*v-1) if ridge else v);tot+=amp;amp*=.52
    out/=tot;lo,hi=np.percentile(out,[1,99]);return np.clip((out-lo)/(hi-lo),0,1)
st=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
write('T_Noise',np.stack([noise(512,4,7,1),noise(512,8,6,2),noise(512,5,6,3,True),noise(512,24,4,4)],-1))
N=512;y,x=np.mgrid[0:N,0:N]/N*2-1.;ang=np.arctan2(y,x);rad=np.hypot(x,y)
def splat(s):
    r=np.random.default_rng(s);h=np.zeros((N,N));w=noise(N,6,5,s+50)-.5;w2=noise(N,6,5,s+90)-.5;X=x+w*.16;Y=y+w2*.16
    for _ in range(9):
        a,d=r.uniform(0,6.28),abs(r.normal(0,.13));q=r.uniform(.07,.2);h+=np.exp(-(((X-d*np.cos(a))**2+(Y-d*np.sin(a))**2)/q**2)*1.6)
    for _ in range(46): # thrown droplets, stretched away from the centre
        a,d=r.uniform(0,6.28),r.uniform(.28,.88);q=r.uniform(.006,.034)*(1.25-d);e=1+3.2*r.random();c,t=np.cos(a),np.sin(a);u=(X-d*c)*c+(Y-d*t)*t;v=-(X-d*c)*t+(Y-d*t)*c;h+=1.5*np.exp(-((u/(q*e))**2+(v/q)**2))
        if r.random()<.4:
            u0=np.clip(x*c+y*t,0,d);h+=.8*np.exp(-((-(X)*t+Y*c)/(q*.45))**2)*(u0>.12)*(u0<d)*np.clip(1-abs(u0-d*.6)/(d*.5),0,1)
    m=st(.42,.6,h)*(1-st(.86,.97,rad));return np.stack([m,np.clip(h*.45,0,1)*m,noise(N,10,5,s+7),m],-1)
def hole(s):
    w=noise(N,7,5,s+3)-.5;c=noise(N,5,5,s+13,True);e=rad*(1+w*.7);core=1-st(.07,.10,rad*(1+w*.35));chip=1-st(.24,.36,e+.10*np.sin(ang*5+s)*w*4)
    crack=st(.80,.93,c)*(1-st(.3,.75,rad));soot=(1-st(.1,.8,rad))*.45;m=np.maximum(np.maximum(chip,crack*.8),soot);return np.stack([core,chip*(1-core),np.maximum(chip*.9,crack),m*(1-st(.82,.97,rad))],-1)
at=lambda f,s:np.concatenate([np.concatenate([f(s),f(s+1)],1),np.concatenate([f(s+2),f(s+3)],1)],0)
write('T_Blood',at(splat,11));write('T_Hole',at(hole,31))
