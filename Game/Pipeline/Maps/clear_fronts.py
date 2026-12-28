"""Cut two leftovers from the first Blackridge meshes: the flat house fronts that closed the east end of the
original street, which now stand in the middle of town, and the low stones that a later material turned into
shiny black domes on the roads. Safe to run again: it finds nothing the second time.
    UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path to this file> -nullrhi
"""
import collections, os, struct
import unreal as ue
LIB = ue.EditorAssetLibrary
PATHS = ["/Game/Night/Blackwood/Meshes/SM_Layer08", "/Game/Night/NextIteration/Meshes/SM_Original"]
CELL = 200

def stones():
    """Boxes around every stone in the original map file, by grid cell."""
    b = open(os.path.join(ue.Paths.convert_relative_path_to_full(ue.Paths.project_content_dir()), "Ward/Map6.bin"), "rb").read(); o = 0; out = collections.defaultdict(list)
    num = lambda at: struct.unpack_from("<i", b, at)[0]
    while o < len(b):
        op = num(o); o += 4
        if op == 1:
            layer = num(o); tint = b[o + 8:o + 11].hex(); n = num(o + 12); o += 16
            if layer == 8 and n == 204 and tint == "fff9d8":
                v = struct.unpack_from("<%df" % (8 * n), b, o); s = [(min(v[a::8]) - 1, max(v[a::8]) + 1) for a in range(3)]
                for x in range(int(s[0][0] // CELL), int(s[0][1] // CELL) + 1):
                    for y in range(int(s[1][0] // CELL), int(s[1][1] // CELL) + 1): out[x, y].append(s)
            o += 32 * n; o += 4 + 4 * num(o)
        elif op == 2: o += 32
        elif op == 3: o += 24
        elif op == 4: o += 20; o += 4 + num(o)
        elif op == 5: o += 16
        else: break
    return out

STONES = stones()
def front(p): return 3640 < p[0] < 3710 and p[2] < 620 and abs(p[1]) < 5000
def stone(ps): return any(all(s[a][0] <= p[a] <= s[a][1] for p in ps for a in range(3)) for s in STONES.get((int(ps[0][0] // CELL), int(ps[0][1] // CELL)), ()))
for path in PATHS:
    mesh = LIB.load_asset(path); d = mesh.get_static_mesh_description(0); n = d.get_triangle_count(); gone = []; fronts = 0
    for i in range(n):
        t = ue.TriangleID(); t.set_editor_property("id_value", i)
        if not d.is_triangle_valid(t): continue
        # The call puts three unset ids in front of the real ones.
        ps = [(p.x, p.y, p.z) for p in (d.get_vertex_position(v) for v in list(d.get_triangle_vertices(t))[-3:])]
        if all(front(p) for p in ps): gone.append(t); fronts += 1
        elif path.endswith("Layer08") and stone(ps): gone.append(t)
    ue.log("FRONTS %s %d of %d triangles, %d fronts, nanite %s" % (path.split("/")[-1], len(gone), n, fronts, mesh.get_editor_property("nanite_settings").enabled))
    if not gone: continue
    for t in gone: d.delete_triangle(t)
    mesh.build_from_static_mesh_descriptions([d], False, False)
    LIB.save_loaded_asset(mesh)
ue.log("FRONTS COMPLETE")
