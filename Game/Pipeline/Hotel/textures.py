"""Make the hotel's textures: dye scanned cloth and wood to the colours of the house, and pack roughness and metal.
python -I textures.py <ffmpeg> <folder with tex/ and art/>   (any Python with numpy; writes <folder>/set/<Slot>_Diff.png, _Nor.png, _Arm.png)
Sources are Poly Haven and ambientCG (CC0) and paintings the Metropolitan Museum gives away (CC0); see SOURCES.md."""
import os, subprocess, sys
import numpy as np
FF,ROOT=sys.argv[1:3]; TEX,OUT=ROOT+'/tex/',ROOT+'/set/'; os.makedirs(OUT,exist_ok=True); N=1024
def read(p,w=N,h=N,vf=''):
    b=subprocess.run([FF,'-v','error','-i',p,'-vf',(vf+',' if vf else '')+f'scale={w}:{h}:flags=area','-f','rawvideo','-pix_fmt','rgb24','-'],capture_output=True,check=True).stdout
    return np.frombuffer(b,np.uint8).reshape(h,w,3).astype(np.float32)/255
def write(name,a):
    a=np.clip(a*255+.5,0,255).astype(np.uint8); h,w=a.shape[:2]
    subprocess.run([FF,'-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s',f'{w}x{h}','-i','-',OUT+name+'.png'],input=a.tobytes(),check=True)
lin=lambda a: np.where(a<=.04045,a/12.92,((a+.055)/1.055)**2.4)
srgb=lambda a: np.where(a<=.0031308,a*12.92,1.055*np.clip(a,1e-6,None)**(1/2.4)-.055)
def cloud(seed,octaves=(4,8,16,32,64),n=N):
    """soft noise that repeats at the edges, mean .5"""
    r=np.random.default_rng(seed); s=np.zeros((n,n),np.float32); w=0
    for k,o in enumerate(octaves):
        g=r.random((o,o)).astype(np.float32); x=np.arange(n)/n*o; i=x.astype(int); f=x-i; f=f*f*(3-2*f); j=(i+1)%o
        a=g[i][:,i]*(1-f)+g[i][:,j]*f; b=g[j][:,i]*(1-f)+g[j][:,j]*f; a=a*(1-f[:,None])+b*f[:,None]; q=.62**k; s+=a*q; w+=q
    return s/w
def dyed(slot,src,colour,contrast=1.,rough=1.,sheen=0.):
    """keep the weave or the grain of a scan, change its colour; colour is linear"""
    d=lin(read(TEX+src+'/diff.jpg')); l=d.mean(2)/d.mean(); l=np.clip(1+(l-1)*contrast,.05,3)[...,None]
    write(slot+'_Diff',srgb(l*np.array(colour,np.float32))); write(slot+'_Nor',read(TEX+src+'/nor.png'))
    a=read(TEX+src+'/arm.jpg').copy(); a[...,1]=np.clip(a[...,1]*rough+sheen,0,1); a[...,2]=0; write(slot+'_Arm',a)
def ambient(slot,src,metal,colour=(1,1,1),rough=(1,0),keep=1.,mean=None):
    """keep: how much of the scan's own light and dark stays"""
    p=f'{TEX}{src}/{src}_1K-JPG_'; d=lin(read(p+'Color.jpg')); m=d.mean((0,1)); d=d if mean is None else d/m*np.array(mean,np.float32); m=m if mean is None else np.array(mean,np.float32); d=m*(1-keep)+d*keep; write(slot+'_Diff',srgb(d*np.array(colour,np.float32))); write(slot+'_Nor',read(p+'NormalGL.jpg'))
    r=read(p+'Roughness.jpg')[...,0]*rough[0]+rough[1]; write(slot+'_Arm',np.stack([np.ones_like(r),r,np.full_like(r,metal)],2))
def plain(slot,colour,rough,metal=0.,smudge=.05,mottle=.03,seed=1):
    """enamel, porcelain, plated metal: one colour with the finger marks and the unevenness real ones have"""
    n=512; c=cloud(seed,(2,4,8,16,32,64),n); f=cloud(seed+9,(3,6,40,90),n); l=1+(c-.5)*2*mottle
    write(slot+'_Diff',srgb(l[...,None]*np.array(colour,np.float32))); r=np.clip(rough+(f-.5)*2*smudge+np.clip(c-.55,0,1)*smudge*2,.02,1); write(slot+'_Arm',np.stack([np.ones_like(r),r,np.full_like(r,metal)],2))
def main():
    dyed('Walnut','american_walnut_veneer',(.115,.052,.024),1.5,.8)
    dyed('Burl','rosewood_veneer1',(.150,.058,.022),1.0,.6)
    dyed('Oak','oak_veneer_01',(.33,.20,.105),1.0,.9)
    dyed('Timber','oak_veneer_01',(.22,.165,.115),1.3,1.3)
    dyed('Linen','stretch_poplin',(.70,.69,.66),.8)
    dyed('Terry','terry_cloth',(.68,.665,.63),1.1)
    dyed('Taupe','rough_linen',(.205,.160,.118),1.3)
    dyed('Velvet','velour_velvet',(.016,.075,.072),1.5)
    dyed('Burgundy','velour_velvet',(.135,.012,.018),1.5)
    dyed('Runner','floral_jacquard',(.150,.075,.030),2.2,.8)
    dyed('Leather','brown_leather',(.045,.024,.015),1.0)
    dyed('Canvas','hessian_380',(.40,.35,.26),1.1)
    dyed('Stave','weathered_planks',(.085,.062,.045),1.2)
    ambient('Marble','Marble014',0); ambient('MarbleBlack','Marble016',0)
    ambient('Brass','Metal007',1,(1,1,1),(.9,.10),.75,(.56,.41,.185)); ambient('Steel','Metal009',1,(1.0,1.0,1.0),(.45,.17),.35); ambient('Plated','Metal012',1,(.88,.88,.88),(1,.04))
    plain('Gilt',(.62,.42,.15),.30,1,.10,.12,3); plain('Porcelain',(.74,.735,.71),.10,0,.05,.02,4); plain('Enamel',(.60,.60,.57),.32,0,.08,.04,5)
    plain('Lacquer',(.006,.006,.007),.07,0,.05,.2,6); plain('Black',(.022,.022,.023),.48,0,.08,.15,7); plain('Mirror',(.86,.88,.87),.03,1,.012,.01,8); plain('Shade',(.62,.52,.36),.85,0,.05,.05,9)
    plain('Grey',(.16,.165,.17),.42,0,.08,.08,10); plain('Rubber',(.018,.018,.018),.80,0,.08,.2,11)
    for slot,f,w,h in (('PrintLarge','435839.jpg',1024,640),('PrintTall','437980.jpg',768,1024),('PrintWide','437310.jpg',1024,768)):
        if not os.path.exists(ROOT+'/art/'+f): print('no picture',f); continue
        write(slot+'_Diff',srgb(lin(read(ROOT+'/art/'+f,w,h,f'crop=min(iw\\,ih*{w/h:.4f})*.94:min(ih\\,iw/{w/h:.4f})*.94'))*.9)); r=np.full((64,64),.38); write(slot+'_Arm',np.stack([r*0+1,r,r*0],2))
    # some scans carry roughness alone; the game's material wants shade, roughness and metal in one picture
    for a in sorted(os.listdir(ROOT+'/raw')) if os.path.exists(ROOT+'/raw') else []:
        d=f'{ROOT}/raw/{a}/textures'
        for f in os.listdir(d) if os.path.exists(d) else []:
            if '_rough_' in f: r=read(d+'/'+f)[...,0]; write(os.path.splitext(f)[0]+'_Arm',np.stack([r*0+1,r,r*0],2))
    print('TEXTURES',len(os.listdir(OUT)))
main()
