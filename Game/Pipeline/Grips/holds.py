"""Where hands belong on each gun. Gun space: x to the muzzle, y right, z up, cm; the trigger is near the origin. Measured from guns/*.npz (out/g*_side.png)."""
import numpy as np
V=lambda *a:np.array(a,float)
# P: middle of the surface the palm lies on. F: fingers. N: out of the palm into the gun. arm: where the forearm points.
GUNS={
 '5':dict(trigger=V(-.1,0,-.9),line=V(0,0,11.3),stock=V(-32.8,0,1.5),muzzle=V(49,0,5.6),
   right=dict(guard=(V(-3.6,-1.1,-2.6),V(4.5,1.1,.6)),over=(V(0,-1,0),1.3),along=.84,P=V(-7.4,1.0,-5.0),F=V(.90,-.42,.0),N=V(.42,-.90,-.03),web=(V(-8.6,.2,.6),(.2,.4,.3)),arm=V(.84,-.30,.38),cover=.5,free=18,tips={1:(V(3.2,1.7,.8),1.2)},thumb=(V(-2.6,-2.1,-1.6),.9)),
   left=dict(over=(V(0,0,1),5.6),stay=(4,2,2),P=V(21.5,-.6,2.6),F=V(.48,.78,.34),N=V(-.10,.28,.96),arm=V(.72,.25,.62),cover=.5,slip=(1.5,1,1),thumb=(V(25.5,-3.2,6.5),.10))),
 '3':dict(trigger=V(-1.5,0,-1.1),line=V(0,0,8.6),stock=V(-33,0,-1.5),muzzle=V(67,0,4.7),
   right=dict(guard=(V(-4.5,-1.1,-2.9),V(4,1.1,0)),over=(V(0,-1,0),1.3),along=.84,P=V(-7.7,1.0,-4.9),F=V(.90,-.42,.0),N=V(.42,-.90,-.03),web=(V(-9.0,.2,-.6),(.2,.4,.3)),arm=V(.84,-.30,.38),cover=.5,free=18,tips={1:(V(2.2,1.6,.5),1.2)},thumb=(V(-4.0,-2.1,-2.9),.9)),
   left=dict(over=(V(0,0,1),2.4),stay=(4,2,2),P=V(34,-.5,-.3),F=V(.48,.78,.34),N=V(-.10,.28,.96),arm=V(.72,.25,.62),cover=.5,slip=(1.5,1,1),thumb=(V(36.5,-2.6,3.0),.10))),
 '2':dict(trigger=V(.3,0,-1.0),line=V(0,0,6.4),stock=None,muzzle=V(10,0,4.2),
   right=dict(guard=(V(-2.6,-1.1,-2.7),V(3,1.1,.4)),over=(V(0,-1,0),1.3),along=.84,P=V(-6.3,1.1,-4.2),F=V(.90,-.42,.03),N=V(.42,-.90,-.02),web=(V(-7.4,.1,-.5),(.3,.5,.5)),arm=V(.93,-.28,.20),cover=.5,free=18,tips={1:(V(3.4,1.6,1.1),1.2)},thumb=(V(-1.2,-2.0,1.0),.9)),
   left=dict(round=True,guard=(V(-2.6,-1.1,-2.7),V(3,1.1,.4)),over=(V(0,1,0),.6),stay=(2,2,2),along=.80,P=V(-3.6,-2.0,-4.6),F=V(.82,.50,-.22),N=V(.42,-.02,0)+V(0,.9,0),arm=V(.86,.42,.22),cover=.35,free=18,thumb=(V(2.2,-2.1,1.0),.9))),
}
def _like(a,d,grip=0,**k):
    import copy;g=copy.deepcopy(GUNS[a]);d=np.asarray(d,float)
    for s in ('right','left'):
        for n in ('P',):g[s][n]=g[s][n]+d
        g[s]['guard']=tuple(x+d for x in g[s]['guard'])
        if 'web' in g[s]:g[s]['web']=(g[s]['web'][0]+d,g[s]['web'][1])
        g[s]['thumb']=(g[s]['thumb'][0]+d,g[s]['thumb'][1])
        if 'tips' in g[s]:g[s]['tips']={1:(g[s]['tips'][1][0]+d,g[s]['tips'][1][1])}
    g['trigger']=g['trigger']+d;g.update(k);return g
GUNS['21']=_like('2',(.2,0,-.2),line=V(0,0,6.6));GUNS['22']=_like('2',(.2,0,.7),line=V(0,0,6.1));GUNS['23']=_like('2',(-.9,0,.2),line=V(0,0,6.6))
GUNS['4']=dict(trigger=V(.4,0,-.4),line=V(0,0,11),stock=None,muzzle=V(23,0,4.7),
   right=dict(guard=(V(-3,-1.1,-2.5),V(3.6,1.1,1.0)),over=(V(0,-1,0),1.8),along=.86,P=V(-7.4,2.2,-4.4),F=V(.90,-.40,-.16),N=V(.40,-.92,.05),web=(V(-7.6,.2,-.2),(.3,.4,.4)),arm=V(.90,-.28,.28),cover=.5,free=18,tips={1:(V(3.0,2.2,.9),1.)},thumb=(V(-2.2,-2.7,-.9),.9)),
   left=dict(round=True,guard=(V(-3,-1.1,-2.5),V(3.6,1.1,1.0)),over=(V(0,1,0),.6),stay=(2,2,2),along=.80,P=V(-4.6,-2.8,-4.8),F=V(.80,.50,-.30),N=V(.42,.9,0),arm=V(.86,.42,.22),cover=.35,free=18,thumb=(V(-.2,-2.6,-1.2),.7)))
# The pickaxe: a handle along z, head up. The right hand on the cloth, the left above it.
GUNS['0']=dict(line=V(0,0,0),stock=None,
   right=dict(over=(V(0,-1,0),.2),along=.80,P=V(0,2.3,-5.5),F=V(.96,-.05,.28),N=V(.05,-1,0),arm=V(.90,-.10,.35),cover=.5,free=22,stay=(3,3,1),thumb=(V(-.5,-2.2,-1.8),.3)),
   left=dict(over=(V(0,1,0),.2),along=.80,P=V(0,-1.8,11),F=V(.96,.05,.28),N=V(.05,1,0),arm=V(.90,.10,.35),cover=.5,free=22,stay=(3,3,1),thumb=(V(-.5,1.8,14.5),.3)))
