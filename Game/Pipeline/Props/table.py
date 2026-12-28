"""Write Source/StayLit/PropTable.inl: how big each prepared prop is, so the server can place colliders without loading a mesh.
python table.py <prepared folder>"""
import glob, os, re, sys
rows={}
for f in sorted(glob.glob(sys.argv[1]+"/sizes_*.txt"))+sorted(glob.glob(sys.argv[1]+"/own_*.txt")):
    for l in open(f):
        v=re.split(r"[|;]",l.strip())
        if len(v)>=5: rows[v[0]]=[float(x) for x in v[-3:]]
out=os.path.join(os.path.dirname(os.path.abspath(__file__)),"../../Source/StayLit/PropTable.inl")
with open(out,"w",newline="\n") as o:
    o.write("// Written by Pipeline/Props/table.py. Width, depth and height of every prop in centimetres.\nstatic const TMap<FString,FVector>& PropSizes(){\n static const TMap<FString,FVector> Sizes={\n")
    for k in sorted(rows): o.write('  {TEXT("%s"),FVector(%.1f,%.1f,%.1f)},\n'%(k,*rows[k]))
    o.write(" };\n return Sizes;\n}\n")
print(len(rows),"props")
