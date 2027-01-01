"""Write Source/StayLit/HotelTable.inl from props.txt, so the server can place colliders without loading a mesh. python table.py"""
import os
here=os.path.dirname(os.path.abspath(__file__)); rows=[l.strip().split(";") for l in open(here+"/props.txt") if l.strip() and l[0]!="#"]
with open(here+"/../../Source/StayLit/HotelTable.inl","w",newline="\n") as o:
    o.write("// Written by Pipeline/Hotel/table.py. Width, depth and height of the hotel's own furniture in centimetres.\nstatic const TMap<FString,FVector>& HotelSizes(){\n static const TMap<FString,FVector> Sizes={\n")
    for n,w,d,h in rows: o.write('  {TEXT("%s"),FVector(%s,%s,%s)},\n'%(n,w,d,h))
    o.write(" };\n return Sizes;\n}\n")
print(len(rows),"props")
