# Decays the Rocketbox clothing and faces. python -I textures.py AVATARS_DIR OUTPUT_DIR
# Colour alpha marks bare skin, so the material can wet it and tint cloth separately.
import sys,os,glob,struct
import numpy as np
src,dst=sys.argv[1:3];os.makedirs(dst,exist_ok=True)
def read(p):
    b=open(p,'rb').read();n,_,k=b[0],b[1],b[2];w,h,bpp,desc=struct.unpack('<HHBB',b[12:18]);assert k==2,(p,k)
    a=np.frombuffer(b,np.uint8,w*h*bpp//8,18+n).reshape(h,w,bpp//8)[...,[2,1,0]+([3] if bpp==32 else [])];return a if desc&32 else a[::-1]
def write(p,a):
    h,w,c=a.shape;a=a[...,[2,1,0]+([3] if c==4 else [])];open(p,'wb').write(struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,w,h,c*8,32|(8 if c==4 else 0))+a.tobytes())
def half(a):return a.reshape(a.shape[0]//2,2,a.shape[1]//2,2,-1).mean((1,3))
def noise(n,base,oct,seed):
    r=np.random.default_rng(seed);out=np.zeros((n,n));amp=1;tot=0
    for o in range(oct):
        k=base<<o;g=r.random((k,k));x=np.arange(n)*k/n;i=x.astype(int)%k;f=x-np.floor(x);f=f*f*(3-2*f);j=(i+1)%k
        a=g[np.ix_(i,i)]*(1-f)+g[np.ix_(i,j)]*f;b=g[np.ix_(j,i)]*(1-f)+g[np.ix_(j,j)]*f;out+=amp*(a*(1-f[:,None])+b*f[:,None]);tot+=amp;amp*=.55
    return (out/tot).astype(np.float32)
def step(a,b,x):t=np.clip((x-a)/(b-a),0,1);return t*t*(3-2*t)
def main(d,idx):
    name=os.path.basename(d)
    for kind in('body','head','opacity'):
        f=glob.glob(f'{d}/*_{kind}_color.tga')
        if not f:continue
        a=read(f[0]).astype(np.float32)/np.float32(255)
        if kind=='opacity':
            a=half(a) if a.shape[0]>1024 else a;a[...,:3]*=.55;write(f'{dst}/T_{name}_{kind}_D.tga',(np.clip(a,0,1)*255).astype(np.uint8));continue
        if kind=='body' and a.shape[0]<2048 or kind=='head':a=half(a) if a.shape[0]>2048 else a
        n=a.shape[0];c=a[...,:3];r,g,b=c[...,0],c[...,1],c[...,2];mx,mn=c.max(-1),c.min(-1);sat=(mx-mn)/(mx+1e-4)
        hue=(g-b)/(r-b+1e-4)
        skin=step(.02,.09,r-g)*step(.0,.05,g-b+.01)*step(.22,.36,mx)*step(.12,.22,sat)*(1-step(.62,.78,sat))*step(.12,.25,hue)*(1-step(.78,.95,hue))
        if kind=='head':skin=np.maximum(skin,step(.18,.4,mx)*.75*step(.0,.05,r-b))
        s=skin.reshape(n//8,8,n//8,8).mean((1,3))
        for _ in range(3):s=(s+np.roll(s,1,0)+np.roll(s,-1,0)+np.roll(s,1,1)+np.roll(s,-1,1))/5
        keep=np.repeat(np.repeat(step(.25,.6,s),8,0),8,1);skin=skin*keep
        l=(c*[.3,.59,.11]).sum(-1);m1,m2,m3=noise(n,6,6,idx*7+1),noise(n,24,5,idx*7+2),noise(n,3,7,idx*7+3)
        # Bloodless skin with livid blotches, dark veins and sunken contrast.
        pale=np.stack([l*.80+.02,l*.80+.028,l*.72+.028],-1)*(.72+.5*l[...,None]);liv=np.stack([l*.52,l*.40,l*.44],-1)
        w=step(.5,.66,m1)[...,None]*.75;flesh=pale*(1-w)+liv*w
        vein=(1-step(.0,.018,np.abs(m2-.5)))*step(.45,.6,m3);flesh*=1-.45*vein[...,None];flesh*=1-.35*step(.55,.75,m2)[...,None]
        dirt=step(.42,.68,m3)[...,None];cloth=c*(1-.18*dirt)*.82;gray=(cloth*[.3,.59,.11]).sum(-1,keepdims=True)
        cloth=gray+(cloth-gray)*.72;mud=np.array([.105,.082,.06]);k=dirt*(.35+.35*m1[...,None]);cloth=cloth*(1-k)+mud*k
        out=cloth*(1-skin[...,None])+flesh*skin[...,None]
        res=np.concatenate([np.clip(out,0,1),skin[...,None]],-1).astype(np.float32);write(f'{dst}/T_{name}_{kind}_D.tga',(res*255).astype(np.uint8))
        q=read(glob.glob(f'{d}/*_{kind}_normal.tga')[0]);write(f'{dst}/T_{name}_{kind}_N.tga',q[...,:3].copy())
        print(name,kind,n,'skin %.2f'%skin.mean(),flush=True)
main(sys.argv[3],int(sys.argv[4]))
