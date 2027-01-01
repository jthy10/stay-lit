"""Draws solved hands: show.py name gun,who ..."""
import sys,pickle;sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from hand import *;from views import *
COLS={'Fields':(.80,.56,.46),'Tompkins':(.42,.27,.19)}
rows=[]
for a in sys.argv[2:]:
    g,w=a.split(',');P,T,M=gun(g);o=pickle.load(open(__import__('os').environ['GRIPS']+'/out/%s_%s.pkl'%(g,w),'rb'));R,L=o['right'],o['left'];S=[]
    for i,e in enumerate(((0,-60,8),(0,60,8),(0,0,-60),(45,-35,20),(-45,-35,25))):
        for r,two in ((R,1),(L,0)) if g in ('3','5','0') else ((R,1),):
            c=r['X'].mean(0);near=np.abs(P[T].mean(1)-c).max(1)<15;it=[(P,T[near],COL[M[near]%4]),(R['X'],R['T'],COLS[w])]
            it.append((L['X'],L['T'],tuple(x*.82 for x in COLS[w])));S.append(picture(it,c+np.array(e,float),c,20,(330,330),up=(0,0,1) if abs(e[2])<50 else (0,1,0)))
    if len(S)>5:rows+=[np.concatenate(S[0::2],1),np.concatenate(S[1::2],1)]
    else:rows.append(np.concatenate(S,1))
save(__import__('os').environ['GRIPS']+'/out/%s.png'%sys.argv[1],np.concatenate(rows))
