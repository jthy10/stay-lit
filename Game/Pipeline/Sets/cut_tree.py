"""Take one tree of the first Rockledge out of its baked meshes: it stands where the story has the pub, and since the rebuilt town dropped its
collider everybody walked through it anyway. Same method as Pipeline/Maps/clear_fronts.py. Safe to run again: it finds nothing the second time.
    UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path to this file> -nullrhi
Without the editor (python -I cut_tree.py) it only says what it would take out of the map file."""
import os, struct
TRUNK = (-1472, 3671); LEAF = ("121a0f", "091309", "0d1c15", "111e18", "100e09"); BARK = "49392a"
PATHS = {"/Game/Night/Blackwood/Meshes/SM_Layer00": 0, "/Game/Night/NextIteration/Meshes/SM_Original": 11, "/Game/Night/NextIteration/Meshes/SM_pine_bark": 11}

def pieces(file):
    """(layer, colour, box, triangles as three points each) of everything of the two layers near the tree"""
    b = open(file, "rb").read(); o = 0; out = []; num = lambda at: struct.unpack_from("<i", b, at)[0]
    while o < len(b):
        op = num(o); o += 4
        if op == 1:
            layer = num(o); tint = b[o + 8:o + 11].hex(); n = num(o + 12); o += 16; v = None
            if layer in (0, 11):
                f = struct.unpack_from("<%df" % (8 * n), b, o); v = list(zip(f[0::8], f[1::8], f[2::8]))
            o += 32 * n; m = num(o); o += 4
            if v:
                box = [(min(p[a] for p in v), max(p[a] for p in v)) for a in range(3)]
                if all(abs((box[a][0] + box[a][1]) / 2 - TRUNK[a]) < 1200 for a in (0, 1)):
                    k = struct.unpack_from("<%di" % m, b, o); out.append((layer, tint, box, [tuple(v[i] for i in k[j:j + 3]) for j in range(0, m, 3)]))
            o += 4 * m
        elif op == 2: o += 32
        elif op == 3: o += 24
        elif op == 4: o += 20; o += 4 + num(o)
        elif op == 5: o += 16
        else: break
    return out

def ours(p): # a piece of the tree
    layer, tint, box, _ = p; x, y = [(box[a][0] + box[a][1]) / 2 - TRUNK[a] for a in (0, 1)]
    return (layer == 0 and tint in LEAF and x * x + y * y < 700 ** 2 and box[2][0] > 150) or (layer == 11 and tint == BARK and abs(x) < 40 and abs(y) < 40)

def close(ps, grid): # rounding may fall to either side, so look at the middle of the triangle with a little room
    m = [sum(p[a] for p in ps) / 3 for a in range(3)]
    for x in (0, 1, -1):
        for y in (0, 1, -1):
            for z in (0, 1, -1):
                for t in grid.get((int(m[0] // 4) + x, int(m[1] // 4) + y, int(m[2] // 4) + z), ()):
                    if all(min(sum((p[a] - q[a]) ** 2 for a in range(3)) for q in t) < 1 for p in ps): return True
    return False
def grid_of(all_, layer):
    g = {}
    for p in all_:
        if p[0] == layer and ours(p):
            for t in p[3]: g.setdefault(tuple(int(sum(q[a] for q in t) / 3 // 4) for a in range(3)), []).append(t)
    return g

try: import unreal as ue
except ImportError: ue = None
if not ue:
    A = pieces(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../Content/Ward/Map6.bin"))
    for layer in (0, 11):
        mine = [p for p in A if p[0] == layer and ours(p)]; rest = [p for p in A if p[0] == layer and not ours(p)]; g = grid_of(A, layer)
        lo = [min(p[2][a][0] for p in mine) for a in range(3)]; hi = [max(p[2][a][1] for p in mine) for a in range(3)]
        print("layer", layer, len(mine), "pieces", sum(len(p[3]) for p in mine), "triangles", [round(v) for v in lo], [round(v) for v in hi], "| of others near it that would go:", sum(close(t, g) for p in rest for t in p[3]), "of", sum(len(p[3]) for p in rest))
        print("   others:", sorted({(p[1], len(p[3])) for p in rest})[:12])
else:
    LIB = ue.EditorAssetLibrary; A = pieces(os.path.join(ue.Paths.convert_relative_path_to_full(ue.Paths.project_content_dir()), "Ward/Map6.bin")); total = 0
    for path, layer in PATHS.items():
        if not LIB.does_asset_exist(path): continue
        g = grid_of(A, layer); mesh = LIB.load_asset(path); d = mesh.get_static_mesh_description(0); n = d.get_triangle_count(); gone = []
        for i in range(n):
            t = ue.TriangleID(); t.set_editor_property("id_value", i)
            if not d.is_triangle_valid(t): continue
            ps = [(p.x, p.y, p.z) for p in (d.get_vertex_position(v) for v in list(d.get_triangle_vertices(t))[-3:])] # three unset ids come in front of the real ones
            if close(ps, g): gone.append(t)
        ue.log("TREE %s %d of %d triangles, nanite %s" % (path.split("/")[-1], len(gone), n, mesh.get_editor_property("nanite_settings").enabled)); total += len(gone)
        if not gone: continue
        for t in gone: d.delete_triangle(t)
        mesh.build_from_static_mesh_descriptions([d], False, False); LIB.save_loaded_asset(mesh)
    ue.log("TREE COMPLETE %d triangles gone" % total)
