"""The Meridian's chandeliers: two crowns of brass arms, candle bulbs that burn, chains and drops of cut glass. blender -b -P lustre.py -- <out> [names]
The origin lies under the lowest ball, like every prop; the hook is at the top."""
import sys,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from kit import *
FLAME=(1.,.66,.30); ICE=(.86,.92,.96)
def drop(x,y,z,l,r=.010,turn_=0.):
    """one cut drop hanging from z down, eight-sided and pointed"""
    lathe([(0,0),(r*.35,-l*.10),(r,-l*.62),(r*.72,-l*.82),(0,-l)],(x,y,z),'Z',6,'Glass',ICE,smooth=5)
def bead(x,y,z,r=.0075): lathe([(0,-r),(r*.8,-r*.45),(r,0),(r*.8,r*.45),(0,r)],(x,y,z),'Z',6,'Glass',ICE,smooth=5)
def chain(a,b,sag,n):
    A,B=Vector(a),Vector(b)
    for i in range(n+1): t=i/n; p=A.lerp(B,t); bead(p.x,p.y,p.z-sag*4*t*(1-t))
def lustre(name,lit=True):
    fresh(120); Z=.30
    # the stem: turned balls and vases, the hook, a bowl of glass with a ball beneath
    lathe([(0,.055),(.018,.060),(.030,.075),(.034,.092),(.026,.110),(.012,.120),(.012,.135),(.060,.150),(.085,.172),(.090,.190),(.070,.205),(.028,.220),(.022,.260),(.040,.285),(.064,.310),(.070,.340),(.056,.370),(.030,.395),(.018,.430),(.018,.560),(.040,.585),(.054,.620),(.048,.655),(.026,.690),(.016,.720),(.016,.860),(.030,.880),(.075,.892),(.082,.905),(.060,.920),(.024,.940),(.012,.965),(.012,1.13),(0,1.13)],n=32,mat='Brass')
    lathe([(0,0),(.016,.006),(.026,.022),(.028,.032),(.020,.050),(0,.058)],n=10,mat='Glass',tint=ICE,smooth=5)
    tube([(.022*math.sin(i*pi/8),0,1.150-.022*math.cos(i*pi/8)) for i in range(16)],.005,'Brass',n=8,closed=True)
    def crown(n,R,z,rise,phase,hang):
        tips=[]
        for i in range(n):
            a=2*pi*i/n+phase; c,s=math.cos(a),math.sin(a); P=soft([(.045,z),(R*.30,z-.085),(R*.62,z-.095),(R*.90,z-.01),(R,z+rise)],6) if False else soft([(.045*c,.045*s,z),(R*.30*c,R*.30*s,z-.085),(R*.62*c,R*.62*s,z-.095),(R*.90*c,R*.90*s,z-.015),(R*c,R*s,z+rise)],6)
            tube(P,.0095,'Brass',n=10); x,y,h=R*c,R*s,z+rise
            lathe([(0,-.012),(.018,-.008),(.050,.002),(.058,.012),(.055,.014),(.030,.006),(.016,.010),(.0145,.030),(0,.030)],(x,y,h),'Z',22,'Brass'); lathe([(0,.028),(.0115,.028),(.0115,.110),(.0095,.113),(0,.113)],(x,y,h),'Z',14,'Porcelain')
            lathe([(0,.112),(.0085,.114),(.0150,.130),(.0165,.146),(.0120,.168),(.0050,.190),(0,.198)],(x,y,h),'Z',14,'Lamp' if lit else 'Glass',FLAME if lit else ICE)
            for k in range(6): b=k*pi/3+a; drop(x+.052*math.cos(b),y+.052*math.sin(b),h+.008,.062,.0085)
            q=(R*.62*c,R*.62*s,z-.103); bead(*q); drop(q[0],q[1],q[2]-.006,.085,.012); tips.append((x,y,h-.004))
        for i in range(n): chain(tips[i],tips[(i+1)%n],hang,13)
        for i in range(n): chain(tips[i],(.030*math.cos(2*pi*i/n+phase),.030*math.sin(2*pi*i/n+phase),z+rise+.22),.06,14)
    crown(8,.60,.36,.075,0,.075); crown(6,.33,.66,.070,pi/6,.050)
    for R,z,n,l in ((.086,.186,20,.075),(.078,.898,18,.060)):
        for i in range(n): a=2*pi*i/n; drop(R*math.cos(a),R*math.sin(a),z,l,.0085)
    finish(name)
if __name__=='__main__': run(dict(h_chandelier=lambda n:lustre(n,True),h_chandelier_dead=lambda n:lustre(n,False)))
