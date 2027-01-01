"""Gives Pinewood's burnt ground the close-up detail every other ground already has from ../Surface/surfaces.py; it was left out there
and lay flat and soft at one's feet. Touches only Props/M_AshGround, needs no files, and can be run again. Run after Props/surfaces.py."""
import os
import unreal as ue
here = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Surface', 'surfaces.py')
src = open(here, encoding='utf-8').read()
def part(a, b): return a + src.split(a, 1)[1].split(b, 1)[0]
code = src.split('# ---- maps, skies')[0] + 'MAP = {"Soil": must(LIB.load_asset(BASE + "/T_Soil"), "T_Soil")}\n' + part('path = BASE + "/Weather"', '# The sky takes its picture') + part('# ---- detail ---', '# Bare town ground')
exec(compile(code.replace('__file__', repr(here)), here, 'exec'))
# Crumbs of earth and char: relief first, a little colour, so that the drifts of ash stay soft and dark.
save(dress("Props/M_AshGround", "Soil", 104, .62, .12, .70, .42, .16))
print('ASH DONE')
