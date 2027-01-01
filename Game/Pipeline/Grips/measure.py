"""Numbers for every pose of a dump: elbows, wrists, butt to the shoulder pocket, eye to the sight line, hand to its hold."""
import sys,json;sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
import numpy as np;from figure import mat,plain;from holds import GUNS
D=json.load(open(sys.argv[1]));nm=['aim','low','run','easy','high','down','up'];ang=lambda a,b:np.degrees(np.arccos(np.clip(a@b/np.linalg.norm(a)/np.linalg.norm(b),-1,1)))
BUTT={5:(-32.8,0,1.5),3:(-33,0,-1.5)}
for e in D:
    a=np.radians(-e['face']);F=np.array([[np.cos(a),-np.sin(a),0],[np.sin(a),np.cos(a),0],[0,0,1]]);B={plain(b[0]).replace('bip01',''):b for b in e['bones']};p=lambda n:F@np.array(B[n][2][:3]);rot=lambda n:F@mat(B[n][2][3:])@mat(B[n][3][3:]).T@F.T
    g=e['gun'];G=F@mat(g[3:]);O=F@np.array(g[:3]);s=[]
    for k in 'lr':
        u,f,h=p(k+'upperarm'),p(k+'forearm'),p(k+'hand');m=p(k+'finger2')-h;bend=ang(f-u,h-f);rest=F@(np.array(B[k+'hand'][3][:3])-np.array(B[k+'forearm'][3][:3]));d=rot(k+'hand')@rot(k+'forearm').T
        side=(f-u)/np.linalg.norm(f-u);s.append('%s elbow %3.0f wrist %3.0f out %3.0f'%(k.upper(),bend,ang(h-f,m),np.degrees(np.arcsin(side[1]*(1 if k=='r' else -1)))))
    t='%-9s %2d %-4s '%(e['who'][3:],e['look'],nm[e['pose']])+' | '.join(s)
    if e['look'] in BUTT:
        b=O+G@np.array(BUTT[e['look']],float);r=b-p('rupperarm');t+=' | butt from shoulder %s'%r.round(0)
    H=rot('head');eye=p('head')+H@np.array([9.5,3.2,9.9]);z=GUNS.get(str(e['look']),{}).get('line',(0,0,8))[2];q=G.T@(eye-O);t+=' | eye off line side %.0f up %.0f'%(q[1],q[2]-z);print(t)
