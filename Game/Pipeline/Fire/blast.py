"""First half of the explosion: a fuel drum goes up in Blender's gas solver, and the voxels stay on disk. ball.py makes Blast.bin of them.

    blender.exe -b --factory-startup -t 6 -P blast.py -- <work folder> <open|low> <seed> [voxels along the longest side]

open: out of doors, a ball that rolls up into a black column. low: under a ceiling three metres up, where it flattens and runs outwards.
How large and how long follows from the usual rule for fireballs of burning vapour, 5.8 m and 0.45 s times the cube root of the kilograms:
two or three kilograms of a drum's fumes give seven to eight metres and a little over half a second. After that it is soot.
"""
import os, sys, random, math
import bpy
A = sys.argv[sys.argv.index("--") + 1:]; OUT, KIND, SEED = A[0], A[1], int(A[2]); RES = int(A[3]) if len(A) > 3 else 200; random.seed(SEED * 131 + len(KIND))
LOOK = {"open": dict(box=(8.6, 8.6, 9.6), lumps=46, far=(1.5, 3.0), up=(.05, 1.0), size=(.34, .62), fuel=2.4, lift=14.0),
        "low":  dict(box=(10.4, 10.4, 3.1), lumps=46, far=(1.5, 3.6), up=(-.02, .85), size=(.30, .52), fuel=2.2, lift=6.0)}[KIND]
FRAMES = 84; W, B, H = LOOK["box"]; NAME = "%s%d" % (KIND, SEED); CACHE = os.path.join(OUT, NAME); os.makedirs(CACHE, exist_ok=True)
for o in list(bpy.data.objects): bpy.data.objects.remove(o)
S = bpy.context.scene; S.frame_start, S.frame_end = 1, FRAMES; S.render.fps = 30
bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 0, H / 2)); box = bpy.context.object; box.scale = (W, B, H); bpy.ops.object.transform_apply(scale=True)
box.modifiers.new("gas", "FLUID").fluid_type = "DOMAIN"; d = box.modifiers["gas"].domain_settings
d.domain_type = "GAS"; d.resolution_max = RES; d.use_adaptive_domain = False; d.use_adaptive_timesteps = True; d.cfl_condition = 3; d.timesteps_max = 5; d.timesteps_min = 1
for side in ("front", "back", "left", "right"): setattr(d, "use_collision_border_" + side, False)
d.use_collision_border_bottom = True; d.use_collision_border_top = KIND == "low"
d.alpha, d.beta, d.vorticity = -.12, LOOK["lift"], .30 # soot weighs a little, heat lifts
d.burning_rate = .58; d.flame_smoke = 4.0; d.flame_vorticity = .95; d.flame_ignition, d.flame_max_temp = 1.5, 3.2
d.use_dissolve_smoke = True; d.dissolve_speed = 400; d.use_dissolve_smoke_log = True; d.use_noise = False
d.cache_type = "ALL"; d.cache_directory = CACHE; d.cache_frame_start, d.cache_frame_end = 1, FRAMES; d.cache_data_format = "OPENVDB"
if "ZIP" in d.bl_rna.properties["openvdb_cache_compress_type"].enum_items.keys(): d.openvdb_cache_compress_type = "ZIP"
# The solver knows no gas that expands, so the ball is thrown: lumps of fuel fly out from the drum, slowed by the air within a tenth of a second,
# and feed the fire on their way. Small ones go farthest, which makes the fingers at the edge.
for k in range(LOOK["lumps"]):
    turn = random.uniform(0, 2 * math.pi); up = LOOK["up"][0] + (LOOK["up"][1] - LOOK["up"][0]) * random.random() ** .75; flat = math.sqrt(max(0, 1 - up * up)); way = (math.cos(turn) * flat, math.sin(turn) * flat, up)
    small = random.random(); far = LOOK["far"][0] + (LOOK["far"][1] - LOOK["far"][0]) * small ** 1.4; r = LOOK["size"][1] + (LOOK["size"][0] - LOOK["size"][1]) * small; tau = random.uniform(.075, .13); stop = random.randint(5, 9)
    bpy.ops.mesh.primitive_ico_sphere_add(radius=1, subdivisions=2, location=(0, 0, .5)); o = bpy.context.object
    for v in o.data.vertices: v.co *= random.uniform(.72, 1.2)
    o.modifiers.new("gas", "FLUID").fluid_type = "FLOW"; f = o.modifiers["gas"].flow_settings; f.flow_type = "BOTH"; f.flow_behavior = "INFLOW"; f.surface_distance = .5
    f.density = .6; f.fuel_amount = LOOK["fuel"] * random.uniform(.7, 1.3); f.temperature = 2.2; f.use_initial_velocity = True; f.velocity_factor = .55
    for t in range(1, stop + 3):
        s = (t - 1) / 30; go = far * (1 + .35 * up) * (1 - math.exp(-s / tau)); o.location = (way[0] * go, way[1] * go, max(.25, .55 + way[2] * go)); g = r * (.55 + .45 * min(1, s / .12)) * (1 - .45 * max(0, (t - 3) / stop)); o.scale = (g, g, g)
        o.rotation_euler = (t * .3 * k % 3, t * .2, k); o.keyframe_insert("location", frame=t); o.keyframe_insert("scale", frame=t); o.keyframe_insert("rotation_euler", frame=t)
    f.use_inflow = True; f.keyframe_insert("use_inflow", frame=1); f.use_inflow = False; f.keyframe_insert("use_inflow", frame=stop)
# what is left in the drum goes on burning below, and feeds the stem of the column
bpy.ops.mesh.primitive_uv_sphere_add(radius=1, location=(0, 0, .3), segments=16, ring_count=8); o = bpy.context.object; o.scale = (.34, .34, .24); o.modifiers.new("gas", "FLUID").fluid_type = "FLOW"; f = o.modifiers["gas"].flow_settings
f.flow_type = "FIRE"; f.flow_behavior = "INFLOW"; f.temperature = 1.6
for t, v in ((1, 1.4), (9, 1.0), (18, .35), (30, 0), (31, 0)): f.fuel_amount = v; f.keyframe_insert("fuel_amount", frame=t)
bpy.ops.object.effector_add(type="TURBULENCE", location=(0, 0, 1)); t = bpy.context.object.field; t.strength, t.size, t.flow, t.seed = 5, 1.1, .3, SEED * 11 + 3
bpy.context.view_layer.objects.active = box; box.select_set(True)
print("BLAST begins", NAME, RES, flush=True); bpy.ops.fluid.bake_all(); print("BLAST done", NAME, flush=True)
