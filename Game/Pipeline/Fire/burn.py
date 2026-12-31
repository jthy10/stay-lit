"""First half of the fire: burns real fuel in Blender's gas solver and leaves the voxels on disk. flames.py makes Fire.bin of them.

    blender.exe -b --factory-startup -t 4 -P burn.py -- <work folder> <strip|islands|tall|lick> <seed>
"""
import os, sys, random
import bpy
OUT, KIND, SEED = sys.argv[sys.argv.index("--") + 1:][:3]; SEED = int(SEED); random.seed(SEED * 101 + len(KIND))
# size of the box in metres, voxels along its longest side, spots of fuel, how strongly they burn, how hard they rise, how fast they burn out
LOOK = {"strip":   dict(box=(1.5, .55, .95), res=162, spots=19, wide=.76, fuel=1.05, high=.04, size=(.035, .085), lift=1.9, burn=.58, swirl=.26),
        "islands": dict(box=(1.5, .55, .70), res=162, spots=8,  wide=.70, fuel=.85, high=.035, size=(.03, .055), lift=1.7, burn=.80, swirl=.26),
        "tall":    dict(box=(1.1, .60, 1.9), res=190, spots=14, wide=.58, fuel=1.6, high=.07, size=(.05, .12), lift=2.2, burn=.36, swirl=.28),
        "lick":    dict(box=(.62, .42, 1.1), res=128, spots=6,  wide=.30, fuel=1.05, high=.04, size=(.032, .06), lift=1.9, burn=.50, swirl=.26)}[KIND]
WARM, LOOP, OVER = 26, 48, 16 # frames until it burns steadily, frames kept, frames that lead the end back into the beginning
W, B, H = LOOK["box"]; NAME = "%s%d" % (KIND, SEED); CACHE = os.path.join(OUT, NAME); os.makedirs(CACHE, exist_ok=True)
for o in list(bpy.data.objects): bpy.data.objects.remove(o)
S = bpy.context.scene; S.frame_start, S.frame_end = 1, WARM + LOOP + OVER; S.render.fps = 30
bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 0, H / 2)); box = bpy.context.object; box.scale = (W, B, H); bpy.ops.object.transform_apply(scale=True)
box.modifiers.new("gas", "FLUID").fluid_type = "DOMAIN"; d = box.modifiers["gas"].domain_settings
d.domain_type = "GAS"; d.resolution_max = LOOK["res"]; d.use_adaptive_domain = False; d.use_adaptive_timesteps = True; d.cfl_condition = 2; d.timesteps_max = 4; d.timesteps_min = 1
for side in ("front", "back", "left", "right", "top"): setattr(d, "use_collision_border_" + side, False)
d.use_collision_border_bottom = True
# Low flames want the buoyancy of a small fire: quick, thin, and out before they reach the top.
d.alpha, d.beta, d.vorticity = .25, LOOK["lift"], LOOK["swirl"]; d.burning_rate = LOOK["burn"]; d.flame_smoke = .5; d.flame_vorticity = .65; d.flame_ignition, d.flame_max_temp = 1.4, 2.6
d.use_dissolve_smoke = True; d.dissolve_speed = 18; d.use_dissolve_smoke_log = True
d.use_noise = False; d.cache_type = "ALL"; d.cache_directory = CACHE; d.cache_frame_start, d.cache_frame_end = S.frame_start, S.frame_end; d.cache_data_format = "OPENVDB"; d.openvdb_cache_compress_type = "ZIP" if "ZIP" in d.bl_rna.properties["openvdb_cache_compress_type"].enum_items.keys() else "NONE"
def drive(o, k, base, depth):  # fuel comes in gusts, each spot in its own time
    f = o.modifiers["gas"].flow_settings; t = 1
    while t < S.frame_end + 8:
        f.fuel_amount = max(0, base * (1 + depth * random.uniform(-1, 1))); f.keyframe_insert("fuel_amount", frame=t); t += random.randint(3, 9)
for k in range(LOOK["spots"]):
    r = random.uniform(*LOOK["size"]); x = (random.uniform(-1, 1)) * W * LOOK["wide"] / 2; y = random.uniform(-1, 1) * B * .24
    bpy.ops.mesh.primitive_uv_sphere_add(radius=1, location=(x, y, LOOK["high"] * .5), segments=20, ring_count=10); o = bpy.context.object
    o.scale = (r * random.uniform(.7, 1.5), r * random.uniform(.6, 1.1), LOOK["high"] * random.uniform(.6, 1.1)); o.rotation_euler[2] = random.uniform(0, 3)
    o.modifiers.new("gas", "FLUID").fluid_type = "FLOW"; f = o.modifiers["gas"].flow_settings; f.flow_type = "FIRE"; f.flow_behavior = "INFLOW"; f.surface_distance = .6; f.temperature = 1.5
    drive(o, k, LOOK["fuel"] * random.uniform(.6, 1.35), .95)
    for t in range(1, S.frame_end + 12, 9): o.location = (x + random.uniform(-.03, .03), y + random.uniform(-.02, .02), LOOK["high"] * .5); o.keyframe_insert("location", frame=t)
# a wandering draught, so that no two tongues lean the same way
bpy.ops.object.effector_add(type="TURBULENCE", location=(0, 0, .3)); t = bpy.context.object.field; t.strength, t.size, t.flow, t.seed = 2.2, .35, .4, SEED * 7 + 1
bpy.context.view_layer.objects.active = box; box.select_set(True)
print("BURN begins", NAME, flush=True); bpy.ops.fluid.bake_all(); print("BURN done", NAME, flush=True)
