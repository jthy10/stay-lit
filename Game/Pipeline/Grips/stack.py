import sys;sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
import zlib,struct,numpy as np
def rd(f):
    b=open(f,'rb').read();w,h=struct.unpack('>II',b[16:24]);o=8;d=b''
    while o<len(b):
        n=struct.unpack('>I',b[o:o+4])[0]
        if b[o+4:o+8]==b'IDAT':d+=b[o+8:o+8+n]
        o+=12+n
    r=np.frombuffer(zlib.decompress(d),np.uint8).reshape(h,w*3+1)[:,1:].reshape(h,w,3);return (r/255.)**2.2
if __name__=='__main__':
    from kit import save
    save(sys.argv[1],np.concatenate([rd(f) for f in sys.argv[2:]]))
