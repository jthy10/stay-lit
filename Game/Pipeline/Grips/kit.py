# small tools: the model in the player's directions (x ahead, y right, z up, centimetres) and a plain picture of triangles
import numpy as np,struct,zlib,json
def load(f):
    z=np.load(f,allow_pickle=True);c=lambda V:np.stack([V[...,2],-V[...,0],V[...,1]],-1)
    return dict(P=c(z['P']),T=z['T'],W=z['W'],M=z['M'],slots=[str(s) for s in z['slots']],bones=[str(b) for b in z['bones']],at=c(z['bpos']),parent=z['parent'],D={str(s):c(z['D'][i]) for i,s in enumerate(z['shapes'])},C=z['C'])
def glb(f):
    b=open(f,'rb').read();n=struct.unpack('<I',b[12:16])[0];j=json.loads(b[20:20+n]);B=b[28+n:];V=[];I=[];o=0
    def acc(a):
        a=j['accessors'][a];v=j['bufferViews'][a['bufferView']];t={5126:'<f4',5123:'<u2',5125:'<u4',5121:'u1'}[a['componentType']];k={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}[a['type']];s=v.get('byteOffset',0)+a.get('byteOffset',0)
        return np.frombuffer(B,t,a['count']*k,s).reshape(-1,k)
    for m in j['meshes']:
        for p in m['primitives']:
            q=acc(p['attributes']['POSITION']).astype(float);V.append(q);I.append(acc(p['indices']).reshape(-1,3).astype(int)+o);o+=len(q)
    return np.concatenate(V),np.concatenate(I),j
def picture(parts,eye,to,wide,size=(700,800),up=(0,0,1)):
    """parts: (P,T,colour); orthographic, wide = centimetres across"""
    w,h=size;f=np.array(to,float)-eye;f/=np.linalg.norm(f);r=np.cross(up,f);r/=np.linalg.norm(r);u=np.cross(f,r);img=np.full((h,w,3),.86);zb=np.full((h,w),1e9);L=-f*.6+r*-.45+u*.65;L/=np.linalg.norm(L)
    for P,T,col in parts:
        q=P-np.array(to,float);x=(q@r)/wide*w+w/2;y=h/2-(q@u)/wide*w;d=q@f;n=np.cross(P[T[:,1]]-P[T[:,0]],P[T[:,2]]-P[T[:,0]]);n/=np.linalg.norm(n,axis=1)[:,None]+1e-9;s=.28+.72*np.abs(n@L);col=np.asarray(col,float)
        X=x[T];Y=y[T];Z=d[T];ok=(X.max(1)>0)&(X.min(1)<w)&(Y.max(1)>0)&(Y.min(1)<h)
        for t in np.nonzero(ok)[0]:
            a,b=X[t],Y[t];x0,x1=int(max(0,a.min())),int(min(w-1,a.max()+1));y0,y1=int(max(0,b.min())),int(min(h-1,b.max()+1));A=(a[1]-a[0])*(b[2]-b[0])-(a[2]-a[0])*(b[1]-b[0])
            if abs(A)<1e-9 or x1<x0 or y1<y0:continue
            gx,gy=np.meshgrid(np.arange(x0,x1+1),np.arange(y0,y1+1));e1=((gx-a[0])*(b[2]-b[0])-(a[2]-a[0])*(gy-b[0]))/A;e2=((a[1]-a[0])*(gy-b[0])-(gx-a[0])*(b[1]-b[0]))/A;e0=1-e1-e2;m=(e0>=-1e-6)&(e1>=-1e-6)&(e2>=-1e-6)
            if not m.any():continue
            zz=e0*Z[t,0]+e1*Z[t,1]+e2*Z[t,2];S=zb[y0:y1+1,x0:x1+1];m&=zz<S;S[m]=zz[m];img[y0:y1+1,x0:x1+1][m]=(col[t] if col.ndim==2 else col)*s[t]
    return img
def save(f,img):
    a=(np.clip(img,0,1)**(1/2.2)*255).astype(np.uint8);h,w,_=a.shape;raw=b''.join(b'\0'+a[i].tobytes() for i in range(h));k=lambda t,d:struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d));open(f,'wb').write(b'\x89PNG\r\n\x1a\n'+k(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+k(b'IDAT',zlib.compress(raw,6))+k(b'IEND',b''))
