import os
import runpy
root=os.path.dirname(os.path.abspath(__file__))
for script in ("materials.py","refine-skin.py","import-audio.py","import-meshes.py","fix-nanite-materials.py"):
    runpy.run_path(os.path.join(root,script),run_name="__main__")
