"""Write the sizes in Source/StayLit/StorySetsTable.inl from the models built last. python table.py <out folder>. Rows of models that are not built yet stay as they are."""
import glob, os, re, sys
here=os.path.dirname(os.path.abspath(__file__)); f=here+"/../../Source/StayLit/StorySetsTable.inl"; t=open(f,encoding="utf8").read(); n=0
for p in sorted(glob.glob(sys.argv[1]+"/*.txt")):
    a,w,d,h=open(p).read().strip().split(";"); row='{TEXT("%s"),FVector(%s,%s,%s)}'%(a,w,d,h); new,k=re.subn(r'\{TEXT\("%s"\),FVector\([^)]*\)\}'%a,row,t); t=new if k else t.replace(" };return Sizes;","  %s,\n };return Sizes;"%row); n+=1
open(f,"w",encoding="utf8",newline="\n").write(t); print(n,"sizes")
