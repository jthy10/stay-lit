"""The three parts of the Zappp!: what is left of a weapon nobody should have built. blender -b -P pieces.py -- <out> [names]
Each lies along X, about 18 cm long, for one hand: a wound coil with a hot heart, a power cell full of cold light, a focusing lens."""
import sys,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from kit import *
COPPER=(1.,.60,.42); AMBER=(1.,.46,.12); COLD=(.22,.72,1.); GREEN=(.55,1.,.62); RED=(.62,.10,.07)
def ring(x,z,r,w,mat='Brass',tint=(1,1,1),b=.0012,n=40): return lathe([(0,-w/2),(r-b,-w/2),(r,-w/2+b),(r,w/2-b),(r-b,w/2),(0,w/2)],(x,0,z),'X',n,mat,tint)
def grip(x,z,r,w,k,mat='Grey'):
    """a knurled ring"""
    ring(x,z,r-.0012,w,mat); [box((x,(r-.0006)*math.sin(2*pi*i/k),z+(r-.0006)*math.cos(2*pi*i/k)),(w*.86,.0022,.0026),mat,bevel=.0004,rot=(-2*pi*i/k,0,0),seg=1) for i in range(k)]
def helix(x0,x1,z,r,wire,turns,mat,tint=(1,1,1),phase=0.,per=20,grow=0.):
    n=int(turns*per); return tube([(lerp(x0,x1,i/n),(r+grow*i/n)*math.sin(2*pi*turns*i/n+phase),z+(r+grow*i/n)*math.cos(2*pi*turns*i/n+phase)) for i in range(n+1)],wire,mat,tint,8)
def bolts(x,z,r,k,side,mat='Plated'):
    for i in range(k): a=2*pi*(i+.5)/k; lathe([(0,0),(.0032,0),(.0032,.0022),(.0022,.0030),(0,.0030)] if side>0 else [(0,0),(.0032,0),(.0032,-.0022),(.0022,-.0030),(0,-.0030)],(x,r*math.sin(a),z+r*math.cos(a)),'X',6,mat)
def feet_(xs,z,r):
    """two bent plates it lies on"""
    for x in xs: box((x,0,.004),(.012,.058,.008),'Grey',bevel=.0015); [box((x,s*.022,(z-r)*.5+.006),(.010,.006,max(.006,z-r+.008)),'Grey',bevel=.001,rot=(s*.35,0,0)) for s in (-1,1)]
def coil(name):
    fresh(101); z=.046
    lathe([(0,-.060),(.0095,-.060),(.0115,-.04),(.0115,.04),(.0095,.060),(0,.060)],(0,0,z),'X',20,'Lamp',AMBER)
    helix(-.055,.055,z,.0135,.0011,19,'Lamp',(1.,.72,.34)); helix(-.053,.053,z,.0245,.0030,12,'Brass',COPPER); helix(-.050,.050,z,.0245,.0030,12,'Brass',COPPER,pi)
    for s in (-1,1):
        ring(s*.0625,z,.034,.009,'Brass'); ring(s*.0700,z,.0285,.006,'Black'); grip(s*.0770,z,.030,.009,34); ring(s*.0845,z,.021,.006,'Brass'); ring(s*.0885,z,.012,.003,'Plated'); bolts(s*.067,z,.0300,8,s)
    for i in range(4): a=pi/4+i*pi/2; y,q=.0300*math.sin(a),.0300*math.cos(a); rod((-.058,y,z+q),(.058,y,z+q),.0026,'Plated'); [lathe([(0,-.005),(.0045,-.005),(.0050,-.003),(.0050,.003),(.0045,.005),(0,.005)],(x,y,z+q),'X',14,'Porcelain') for x in (-.034,0,.034)]
    # two insulators on top, the ends of the winding run up to them
    for s in (-1,1):
        x=s*.040; lathe([(0,.031),(.0095,.031),(.0095,.036),(.0060,.038),(.0100,.041),(.0060,.044),(.0090,.047),(.0055,.050),(.0055,.053),(0,.053)],(x,0,z),'Z',20,'Porcelain'); lathe([(0,.052),(.0042,.052),(.0042,.057),(.0018,.058),(.0018,.062),(0,.062)],(x,0,z),'Z',6,'Brass')
        tube(soft([(s*.053,.004,z+.0245),(s*.056,.010,z+.030),(s*.052,.009,z+.050),(x,.002,z+.0555)],5),.0018,'Brass',COPPER,8)
    feet_((-.0625,.0625),z,.034); finish(name)
def cell(name):
    fresh(102); z=.044; r=random.Random(7)
    lathe([(0,-.052),(.0090,-.052),(.0130,-.03),(.0145,0),(.0130,.03),(.0090,.052),(0,.052)],(0,0,z),'X',22,'Lamp',COLD)
    for k in range(3): n=46; tube([(-.052+.104*i/n,(.0195+.003*math.sin(i*.7+k))*math.sin(i*.27+k*2.1),z+(.0195+.003*math.sin(i*.7+k))*math.cos(i*.27+k*2.1)) for i in range(n+1)],.0012,'Lamp',(.60,.92,1.),6)
    for i in range(3): a=i*2*pi/3; y,q=.0315*math.sin(a),.0315*math.cos(a); box((0,y,z+q),(.120,.0075,.0055),'Black',bevel=.0014,rot=(-a,0,0)); [lathe([(0,0),(.0021,0),(.0018,.0014),(0,.0014)],(x,(.0315+.0027)*math.sin(a),z+(.0315+.0027)*math.cos(a)),'Z',6,'Plated') for x in (-.045,.045) if i==0]
    for x in (-.026,.026): lathe([(.0285,-.003),(.0345,-.003),(.0345,.003),(.0285,.003),(.0285,-.003)],(x,0,z),'X',40,'Steel')
    for s in (-1,1):
        ring(s*.0560,z,.0350,.010,'Steel'); [ring(s*(.0635+.0045*k),z,.0325-.0012*k,.0022,'Steel') for k in range(3)]; ring(s*.068,z,.022,.014,'Black'); bolts(s*.0608,z,.0290,6,s)
    # contacts in front, a folding ring behind to pull it out by
    ring(.0790,z,.0240,.006,'Black'); [rod((.080,.0135*math.sin(2*pi*i/3),z+.0135*math.cos(2*pi*i/3)),(.0905,.0135*math.sin(2*pi*i/3),z+.0135*math.cos(2*pi*i/3)),.0036,'Brass') for i in range(3)]
    ring(-.0785,z,.0190,.005,'Steel'); tube([(-.0835-.0035*abs(math.sin(i*pi/12)),.0150*math.cos(i*pi/12),z+.0150*math.sin(i*pi/12)) for i in range(24)],.0022,'Plated',n=8,closed=True)
    # a small gauge and a warning plate
    lathe([(0,.030),(.0125,.030),(.0125,.0400),(.0112,.0412),(.0112,.0402),(0,.0402)],(0,0,z),'Z',26,'Brass'); lathe([(0,.0398),(.0110,.0398),(.0110,.0404),(0,.0404)],(0,0,z),'Z',24,'Enamel'); box((.002,.002,z+.0410),(.0010,.0125,.0006),'Paint',RED,0,rot=(0,0,-.7)); [box((.0088*math.sin(a),.0088*math.cos(a),z+.0408),(.0007,.0026,.0005),'Black',bevel=0,rot=(0,0,-a)) for a in [-2.1+.6*i for i in range(8)]]
    feet_((-.0560,.0560),z,.035); finish(name)
def lens(name):
    fresh(103); z=.046
    # the barrel, from the thread behind to the bell in front
    lathe([(0,-.088),(.0150,-.088),(.0150,-.066),(.0205,-.064),(.0205,-.058),(.0180,-.056),(.0180,-.044),(.0260,-.036),(.0260,-.006),(.0290,-.004),(.0290,.004),(.0262,.006),(.0262,.022),(.0330,.036),(.0400,.052),(.0412,.056),(.0412,.064),(.0390,.066),(.0370,.066),(.0370,.056),(.0300,.044),(.0300,.030),(0,.030)],(0,0,z),'X',52,'Brass')
    [ring(-.085+.0032*k,z,.0166,.0015,'Brass',n=28) for k in range(6)]; grip(-.021,z,.0300,.020,44); [ring(x,z,.0274,.0018,'Plated') for x in (-.034,-.008)]
    # the light behind the glass, the iris before it, half closed
    lathe([(0,0),(.0290,0),(.0290,.0025),(0,.0025)],(.030,0,z),'X',32,'Lamp',GREEN)
    for i in range(9): a=2*pi*i/9; box((.0365+.0003*(i%3),.0205*math.sin(a),z+.0205*math.cos(a)),(.0009,.0200,.0125),'Steel',bevel=0,rot=(-a-.38,0,0))
    lathe([(0,.0465),(.0365,.0465),(.0365,.0560),(.0330,.0610),(.0250,.0665),(.0150,.0698),(.0060,.0712),(0,.0714)],(0,0,z),'X',44,'Glass',(.62,.86,.72))
    for i in range(3):
        a=2*pi*i/3; y,q=math.sin(a),math.cos(a)
        tube(soft([(-.050,.021*y,z+.021*q),(-.040,.0345*y,z+.0345*q),(.010,.0355*y,z+.0355*q),(.040,.0385*y,z+.0385*q)],5),.0026,'Plated',n=8); lathe([(0,-.004),(.0052,-.004),(.0052,.004),(0,.004)],(.050,.0400*y,z+.0400*q),'X',12,'Black')
    # a scale engraved round the bell and the lock screw
    [box((.0600,.0413*math.sin(a),z+.0413*math.cos(a)),(.0050 if i%5 else .0072,.0006,.0006),'Black',bevel=0,rot=(-a,0,0)) for i,a in enumerate([2*pi*k/50 for k in range(50)])]
    rod((.014,-.026,z),(.014,-.0345,z),.0028,'Plated'); box((.014,-.0375,z),(.011,.006,.011),'Black',bevel=.002)
    box((-.050,0,.0085),(.012,.050,.017),'Grey',bevel=.0015); box((-.050,0,.0205),(.008,.018,.018),'Grey',bevel=.001); finish(name)
if __name__=='__main__': run(dict(piece_coil=coil,piece_cell=cell,piece_lens=lens))
