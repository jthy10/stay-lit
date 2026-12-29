"""Card pictures of the carried guns: right side, muzzle to the right, clear background.
    blender -b --factory-startup -P icons.py -- SOURCE_FOLDER OUTPUT_FOLDER [slots]
"""
import bpy, os, sys
from mathutils import Vector
argv = sys.argv[sys.argv.index('--') + 1:]; here = os.path.dirname(os.path.abspath(__file__)); lib = {'__name__': 'lib'}
sys.argv = sys.argv[:sys.argv.index('--') + 1] + argv[:2]
exec(compile(open(os.path.join(here, 'viewmodels.py')).read(), 'viewmodels.py', 'exec'), lib)
for slot in (argv[2].split(',') if len(argv) > 2 else ('2', '3', '4', '5')):
    lib['build'](slot); sc = bpy.context.scene; gun = bpy.data.objects['SM_Carry' + slot]
    for o in sc.objects: o.hide_render = o is not gun
    P = [v.co for v in gun.data.vertices]; lo, hi = (Vector([f(p[k] for p in P) for k in range(3)]) for f in (min, max)); c = (lo + hi) / 2
    cam = bpy.data.cameras.new('c'); cam.type = 'ORTHO'; cam.ortho_scale = max((hi.x - lo.x) / .92, (hi.z - lo.z) / .92 * 640 / 260); cam.clip_end = 1000
    co = bpy.data.objects.new('c', cam); sc.collection.objects.link(co); sc.camera = co; co.location = (c.x, -300, c.z); co.rotation_euler = (1.5707963, 0, 0)
    w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.62, .66, .72, 1); w.node_tree.nodes['Background'].inputs[1].default_value = 1.5
    for v, power in (((-.35, -1, 1.1), 9), ((.9, -.5, -.1), 5), ((0, .3, 1), 8)):
        l = bpy.data.lights.new('s', 'SUN'); l.energy = power; l.angle = .15; o = bpy.data.objects.new('s', l); sc.collection.objects.link(o); o.rotation_euler = Vector(v).to_track_quat('Z', 'Y').to_euler()
    sc.render.engine = 'BLENDER_EEVEE_NEXT'; sc.eevee.taa_render_samples = 48; sc.render.film_transparent = True; sc.render.resolution_x, sc.render.resolution_y = 640, 260
    sc.view_settings.view_transform = 'Standard'; sc.render.image_settings.color_mode = 'RGBA'; sc.render.filepath = os.path.join(argv[1], 'gun%s.png' % slot); bpy.ops.render.render(write_still=True)
sys.stdout.flush(); os._exit(0)
