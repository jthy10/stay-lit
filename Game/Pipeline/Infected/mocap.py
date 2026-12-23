# Turns 100STYLE and CMU BVH takes into Content/Ward/Mocap.bin (numpy only).
#   python -I mocap.py STYLE_DIR CMU_DIR OUTPUT.bin [SHEET.png]
# Each clip holds component-space bone rotations relative to a T-pose, pelvis offset in leg
# lengths, and foot contacts. Loops travel at constant speed, so the game can drive the
# phase from distance covered and the feet stay where they land.
import sys,struct,zlib
import numpy as np
STYLE,CMU,OUT=sys.argv[1:4]
B=['Pelvis','Spine','Spine1','Spine2','Neck','Head','LClav','LArm','LFore','LHand','RClav','RArm','RFore','RHand','LThigh','LCalf','LFoot','RThigh','RCalf','RFoot']
S100=['Hips','Chest','Chest3','Chest4','Neck','Head','LeftCollar','LeftShoulder','LeftElbow','LeftWrist','RightCollar','RightShoulder','RightElbow','RightWrist','LeftHip','LeftKnee','LeftAnkle','RightHip','RightKnee','RightAnkle']
SCMU=['Hips','LowerBack','Spine','Spine1','Neck1','Head','LeftShoulder','LeftArm','LeftForeArm','LeftHand','RightShoulder','RightArm','RightForeArm','RightHand','LeftUpLeg','LeftLeg','LeftFoot','RightUpLeg','RightLeg','RightFoot']
M=np.array([[0,0,1],[-1,0,0],[0,1,0]],float)
L,R=np.array([0,-1.,0]),np.array([0,1.,0]);D=np.array([0,0,-1.])
CANON={7:L,8:L,9:L,11:R,12:R,13:R,14:D,15:D,17:D,18:D}
NEXT={7:8,8:9,11:12,12:13,14:15,15:16,17:18,18:19}
def axis(a,t):
    c,s=np.cos(t),np.sin(t);o,z=np.ones_like(c),np.zeros_like(c)
    m={'X':[o,z,z,z,c,-s,z,s,c],'Y':[c,z,s,z,o,z,-s,z,c],'Z':[c,-s,z,s,c,z,z,z,o]}[a]
    return np.stack(m,-1).reshape(t.shape+(3,3))
def between(a,b):
    a=a/np.linalg.norm(a);b=b/np.linalg.norm(b);v=np.cross(a,b);c=a@b
    k=np.array([[0,-v[2],v[1]],[v[2],0,-v[0]],[-v[1],v[0],0]]);return np.eye(3)+k+k@k/(1+c)
def quat(m):
    q=np.empty(m.shape[:-2]+(4,));q[...,3]=np.sqrt(np.maximum(1e-12,1+m[...,0,0]+m[...,1,1]+m[...,2,2]))/2
    q[...,0]=np.copysign(np.sqrt(np.maximum(0,1+m[...,0,0]-m[...,1,1]-m[...,2,2]))/2,m[...,2,1]-m[...,1,2])
    q[...,1]=np.copysign(np.sqrt(np.maximum(0,1-m[...,0,0]+m[...,1,1]-m[...,2,2]))/2,m[...,0,2]-m[...,2,0])
    q[...,2]=np.copysign(np.sqrt(np.maximum(0,1-m[...,0,0]-m[...,1,1]+m[...,2,2]))/2,m[...,1,0]-m[...,0,1])
    return q/np.linalg.norm(q,axis=-1,keepdims=True)
def lerpq(a,b,w):
    b=np.where((a*b).sum(-1,keepdims=True)<0,-b,b);q=a*(1-w)+b*w;return q/np.linalg.norm(q,axis=-1,keepdims=True)
def bvh(path):
    lines=open(path).read().split('\n');J=[];stack=[];i=0;cur=None;end=False
    while not lines[i].startswith('MOTION'):
        w=lines[i].split()
        if w:
            if w[0] in('ROOT','JOINT'):J.append(dict(n=w[1],p=stack[-1] if stack else -1,ch=[],o=None));cur=len(J)-1;end=False
            elif w[0]=='End':end=True
            elif w[0]=='{':stack.append(cur if not end else -9)
            elif w[0]=='}':
                stack.pop();end=False
            elif w[0]=='OFFSET' and not end:J[cur]['o']=np.array(list(map(float,w[1:4])))
            elif w[0]=='CHANNELS':J[cur]['ch']=w[2:]
        i+=1
    n=int(lines[i+1].split()[1]);dt=float(lines[i+2].split()[2])
    d=np.array([l.split() for l in lines[i+3:i+3+n] if l.strip()],float)
    return J,d,1/dt
def load(path,names,frames=None):
    J,d,fps=bvh(path)
    if frames:d=d[frames[0]:frames[1]]
    step=max(1,round(fps/30));d=d[::step];k=0;G=[];P=[]
    for j in J:
        rot=np.broadcast_to(np.eye(3),(len(d),3,3));pos=np.broadcast_to(j['o'],(len(d),3)).copy()
        for c in j['ch']:
            v=d[:,k];k+=1
            if c.endswith('position'):pos[:,'XYZ'.index(c[0])]=v+(0 if j['p']<0 else j['o']['XYZ'.index(c[0])])
            else:rot=rot@axis(c[0],np.radians(v))
        if j['p']<0:G.append(rot);P.append(pos)
        else:G.append(G[j['p']]@rot);P.append(P[j['p']]+np.einsum('nij,nj->ni',G[j['p']],pos))
    at={j['n']:i for i,j in enumerate(J)};ids=[at[n] for n in names]
    rest=[]
    for j in J:rest.append((rest[j['p']] if j['p']>=0 else 0)+j['o'])
    rest=np.array(rest)@M.T
    g=np.stack([M@G[i]@M.T for i in ids],1);p=np.stack([P[i]@M.T for i in ids],1)
    leg=sum(np.linalg.norm(J[ids[x]]['o']) for x in(15,16))
    for b,c in CANON.items():
        s=rest[ids[NEXT[b]]]-rest[ids[b]] if b in NEXT else rest[ids[b]]-rest[ids[b-1]]
        g[:,b]=g[:,b]@between(c,s)
    return g,p/leg
def yaw(a):
    c,s=np.cos(a),np.sin(a);return np.array([[c,-s,0],[s,c,0],[0,0,1]])
def smooth(x,n):
    k=np.hanning(n+2)[1:-1];k/=k.sum();return np.stack([np.convolve(np.pad(c,(n//2,n-1-n//2),'edge'),k,'valid') for c in x.T],1)
def contacts(p):
    out=np.zeros((len(p),2))
    for s,b in((0,16),(1,19)):
        v=np.linalg.norm(np.gradient(p[:,b],axis=0),axis=1)*30;h=p[:,b,2]-np.percentile(p[:,b,2],3)
        out[:,s]=(v<max(.45,np.percentile(v,35)))&(h<.13)
    return out
def loop(g,p,lo,hi,travel=True):
    q=quat(g);w=np.ones(20);w[[14,15,17,18]]=3;w[[16,19,0]]=2
    v=np.gradient(q,axis=0)*4;best=(9e9,0,0);n=len(q);fwd=p[:,0,:2]
    for lag in range(lo,min(hi,n-18)):
        s=np.arange(12,n-lag-3);e=s+lag;t=fwd[e]-fwd[s];d=np.linalg.norm(t,axis=1)
        if travel:
            m=fwd[s+lag//2]-fwd[s];bend=np.abs(m[:,0]*t[:,1]-m[:,1]*t[:,0])/np.maximum(d,.01)**2;bad=(d<.25)|(bend>.05)
        else:bend=d*.4;bad=d>9
        dot=np.abs((q[s]*q[e]).sum(-1));c=((1-dot)*w).sum(1)+.01*np.abs(v[s]-v[e]).sum((1,2))+bend*.6+bad*9
        k=int(np.argmin(c))
        if c[k]<best[0]:best=(float(c[k]),int(s[k]),int(e[k]))
    c,s,e=best;N=min(10,s,(e-s)//3);G=g[s:e];P=p[s:e].copy();Q=q[s:e].copy()
    d=p[e,0,:2]-p[s,0,:2];dist=np.linalg.norm(d) if travel else 0
    if travel:face=np.arctan2(d[1],d[0])
    else:
        f=g[s:e,0,:,0].mean(0);face=np.arctan2(f[1],f[0])
    line=p[s,0,:2]+np.outer(np.arange(e-s)/(e-s),d);off=P[:,0].copy();off[:,:2]-=line;feet=contacts(p[s-3:e+3])[3:-3]
    pre=p[s-N:s,0].copy();pre[:,:2]-=p[s,0,:2]+np.outer(np.arange(-N,0)/(e-s),d)
    for k in range(N):
        a=(k+1)/(N+1);a=a*a*(3-2*a);i=e-s-N+k;Q[i]=lerpq(Q[i],q[s-N+k],a);off[i]=off[i]*(1-a)+pre[k]*a
    return turn(Q,off,-face),feet,dist,c,(s,e)
def turn(Q,off,a):
    h=np.array([0,0,np.sin(a/2),np.cos(a/2)]);x,y,z,w=h
    r=np.stack([w*Q[...,0]-z*Q[...,1],w*Q[...,1]+z*Q[...,0],w*Q[...,2]+z*Q[...,3],w*Q[...,3]-z*Q[...,2]],-1)
    return r,off@yaw(a).T
CL=[]
def add(name,kind,data):
    (Q,off),feet,dist,c,span=data;T=len(Q)/30;CL.append((name,kind,Q,off,feet,dist))
    print(f'{name:14s} kind {kind} {T:5.2f}s speed {dist/T*90:6.1f} cm/s seam {c:.3f} height {off[:,2].mean():.2f} frames {span}',flush=True)
import csv
cuts={r['STYLE_NAME']:r for r in csv.DictReader(open(STYLE+'/Frame_Cuts.csv',encoding='utf-8-sig'))}
def style(n,m,lo,hi,kind,travel=True,part=(0,1)):
    r=cuts[n];a,b=int(r[m+'_START']),int(r[m+'_STOP']);a,b=a+int((b-a)*part[0]),a+int((b-a)*part[1])
    g,p=load(f'{STYLE}/{n}_{m}.bvh',S100,(a,min(b,a+3600)));p[...,2]-=np.percentile(p[:,[16,19],2],3)-.09
    add(f'{n}_{m}',kind,loop(g,p,lo,hi,travel))
def cmu(n,a,b,lo,hi,kind,travel=True):
    g,p=load(f'{CMU}/{n}.bvh',SCMU,(int(a*120),int(b*120) if b else None));p[...,2]-=np.percentile(p[:,[16,19],2],3)-.09
    add(n,kind,loop(g,p,lo,hi,travel))
def once(name,file,a,b,kind,names=SCMU,rate=120,face=None,reverse=False):
    g,p=load(file,names,(int(a*rate),int(b*rate)));p[...,2]-=np.percentile(p[:,[16,19],2],3)-.09
    i=len(g)-1 if face=='end' else 0;f=g[i,0,:,0];
    if abs(f[2])>.7:f=g[i,0,:,2]*-np.sign(f[2])
    q=quat(g);off=p[:,0].copy();off[:,:2]-=off[i,:2]
    add(name,kind,(turn(q,off,-np.arctan2(f[1],f[0])),contacts(p),0,0,(a,b)))
# kinds: 0 shamble 1 limp 2 walk 3 jog 4 sprint 5 crawl 6 backwards 7 idle 8 attack 9 rise 10 feed
if __name__=='__main__':
    if len(sys.argv)>5:exec(open(sys.argv[5]).read())
    else:
        style('Zombie','FW',80,170,0);style('Depressed','FW',60,140,0);cmu('104_41',.5,None,40,140,0);style('Zombie','FW',80,170,0,part=(.55,1))
        style('LimpLeft','FW',50,130,1);style('LimpRight','FW',50,130,1);style('DragLeftLeg','FW',50,140,1);style('DragRightLeg','FW',50,140,1)
        style('Drunk','FW',60,170,2);style('Old','FW',50,120,2);style('LeanLeft','FW',50,120,2);style('LeanRight','FW',50,120,2);style('Stiff','FW',50,120,2)
        style('Zombie','FR',36,90,3);style('Drunk','FR',36,100,3);style('LimpLeft','FR',36,90,3);cmu('16_35',.05,None,14,70,3)
        cmu('127_03',.3,None,14,60,4);cmu('35_17',.05,None,14,70,4);style('Rushed','FR',18,60,4)
        cmu('133_02',3.3,8,20,80,5)
        style('Drunk','BW',25,110,6);style('Zombie','BW',25,110,6)
        style('Zombie','ID',90,240,7,False);style('Drunk','ID',90,240,7,False);style('Depressed','ID',90,240,7,False);style('LeanRight','ID',90,240,7,False);style('DragLeftLeg','ID',90,240,7,False)
        once('Hook',CMU+'/02_05.bvh',1.0,2.1,8);once('Lunge',CMU+'/76_01.bvh',5.7,7.0,8);once('Reach',CMU+'/02_05.bvh',6.6,7.7,8)
        once('RiseFront',CMU+'/140_01.bvh',.4,4.6,9,face='end');once('RiseSide',CMU+'/139_16.bvh',.4,3.6,9,face='end')
        once('Feed',CMU+'/111_03.bvh',1.75,2.95,10)
    with open(OUT,'wb') as f:
        f.write(struct.pack('<ii',0x4d4f4332,len(CL)))
        for name,kind,Q,off,feet,dist in CL:
            n=name.encode()[:23].ljust(24,b'\0');f.write(n+struct.pack('<iif',kind,len(Q),dist))
            for i in range(len(Q)):f.write(off[i].astype('<f4').tobytes()+bytes(feet[i].astype(np.uint8))+(np.clip(Q[i],-1,1)*32767).astype('<i2').tobytes())
    if len(sys.argv)>4 and sys.argv[4]!='-':
        W,H=170,150;img=np.full((H*len(CL),W*10,3),18,np.uint8)
        off0=[(0,0,0)]*20
        BL={1:(0,0,.13),2:(0,0,.15),3:(0,0,.17),4:(0,0,.22),5:(0,0,.1),7:None,14:None}
        def fk(q,o):
            m=np.zeros((20,3,3));x,y,z,w=q.T
            m[:]=np.stack([1-2*(y*y+z*z),2*(x*y-w*z),2*(x*z+w*y),2*(x*y+w*z),1-2*(x*x+z*z),2*(y*z-w*x),2*(x*z-w*y),2*(y*z+w*x),1-2*(x*x+y*y)],-1).reshape(20,3,3)
            P=np.zeros((21,3));P[0]=o;c=lambda a,b,v:P.__setitem__(b,P[a]+m[a]@np.array(v))
            c(0,1,(0,0,.13));c(1,2,(0,0,.17));c(2,3,(0,0,.17));c(3,4,(0,0,.24));c(4,5,(0,0,.08));c(5,20,(.06,0,.2))
            for s,a in((-1,6),(1,10)):
                P[a]=P[3]+m[3]@np.array([0,s*.05,.18]);c(a,a+1,(0,s*.15,0));c(a+1,a+2,(0,s*.33,0));c(a+2,a+3,(0,s*.28,0))
            for s,a in((-1,14),(1,17)):
                P[a]=P[0]+m[0]@np.array([0,s*.1,0]);c(a,a+1,(0,0,-.5));c(a+1,a+2,(0,0,-.5))
            return P,m
        LN=[(0,1),(1,2),(2,3),(3,4),(4,5),(5,20),(6,7),(7,8),(8,9),(10,11),(11,12),(12,13),(14,15),(15,16),(17,18),(18,19)]
        for r,(name,kind,Q,off,feet,dist) in enumerate(CL):
            for c in range(10):
                P,m=fk(Q[int(c*(len(Q)-1)/9)],off[int(c*(len(Q)-1)/9)]);a=np.radians(35)
                X=(P[:,0]*np.cos(a)+P[:,1]*np.sin(a))*62+W/2+c*W;Y=H-12-P[:,2]*62+r*H
                toe=[(P[b],P[b]+m[b]@np.array([.16,0,-.08])) for b in(16,19)]
                seg=[(X[i],Y[i],X[j],Y[j],(255,120,90) if i in(10,11,12,17,18) else (120,190,255) if i in(6,7,8,14,15) else (240,240,240)) for i,j in LN]
                for u,v in toe:seg.append(((u[0]*np.cos(a)+u[1]*np.sin(a))*62+W/2+c*W,H-12-u[2]*62+r*H,(v[0]*np.cos(a)+v[1]*np.sin(a))*62+W/2+c*W,H-12-v[2]*62+r*H,(200,200,80)))
                for x0,y0,x1,y1,col in seg:
                    t=np.linspace(0,1,60);xx=(x0+(x1-x0)*t).astype(int);yy=(y0+(y1-y0)*t).astype(int);k=(xx>0)&(xx<img.shape[1]-1)&(yy>0)&(yy<img.shape[0]-1);img[yy[k],xx[k]]=col;img[yy[k],xx[k]+1]=col
        raw=b''.join(b'\0'+img[y].tobytes() for y in range(img.shape[0]));ch=lambda t,d:struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d))
        open(sys.argv[4],'wb').write(b'\x89PNG\r\n\x1a\n'+ch(b'IHDR',struct.pack('>IIBBBBB',img.shape[1],img.shape[0],8,2,0,0,0))+ch(b'IDAT',zlib.compress(raw))+ch(b'IEND',b''))
