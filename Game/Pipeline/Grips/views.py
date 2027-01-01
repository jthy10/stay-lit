import sys;sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from kit import *
def gun(s):
    z=np.load(__import__('os').environ['GRIPS']+'/guns/g%s.npz'%s);P=z['P']*100;P[:,1]*=-1;T=z['T'][:,::-1];return P,T,z['M']
COL=np.array([(.45,.46,.48),(.62,.5,.36),(.36,.5,.62),(.5,.6,.4)])
def grid(img,x0,x1,y0,y1,flip=False):
    h,w,_=img.shape
    for c in range(int(np.ceil(x0)),int(x1)+1):
        x=int((c-x0)/(x1-x0)*w);x=w-1-x if flip else x
        if 0<=x<w: img[:,x]=img[:,x]*(.35 if c%10==0 else .6 if c%5==0 else .88)
        if c==0 and 0<=x<w: img[:,x]=(1,0,0)
    for c in range(int(np.ceil(y0)),int(y1)+1):
        y=int((y1-c)/(y1-y0)*h)
        if 0<=y<h: img[y]=img[y]*(.35 if c%10==0 else .6 if c%5==0 else .88)
        if c==0 and 0<=y<h: img[y]=(1,0,0)
    return img
def side(s,x0,x1,z0,z1,px=14,axis='y'):
    P,T,M=gun(s);to=np.array([(x0+x1)/2,0,(z0+z1)/2]);w=int((x1-x0)*px);h=int((z1-z0)*px)
    im=picture([(P,T,COL[M%4])],to+np.array([0,-200.,0]),to,x1-x0,(w,h));return grid(im,x0,x1,z0,z1,True)
def top(s,x0,x1,y0,y1,px=14,up=1):
    P,T,M=gun(s);to=np.array([(x0+x1)/2,(y0+y1)/2,0]);w=int((x1-x0)*px);h=int((y1-y0)*px)
    im=picture([(P,T,COL[M%4])],to+np.array([0,0,200.*up]),to,x1-x0,(w,h),up=(0,-1,0) if up>0 else (0,1,0));return grid(im,x0,x1,-y1,-y0) if up>0 else grid(im,x0,x1,y0,y1)
if __name__=='__main__':
    for s in sys.argv[1:]:
        P,_,_=gun(s);a=P.min(0)-1;b=P.max(0)+1;px=1500/(b[0]-a[0]);px=min(px,40)
        u=side(s,a[0],b[0],a[2],b[2],px);v=top(s,a[0],b[0],a[1],b[1],px,-1);save(__import__('os').environ['GRIPS']+'/out/g%s_side.png'%s,np.concatenate([u,v]));print(s,a.round(1),b.round(1))
