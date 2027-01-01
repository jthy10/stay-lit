# Grips

How hands lie on guns. Solved here on the real gun models and the real hand skin, written to `Source/StayLit/GripPoints.inl`, only looked up by the game (`Grip.cpp`, `JointRules.inl`).

Needs Python with numpy (the one inside Blender will do) and two folders in the environment: `GRIPS` (working files: `guns`, `out`) and `PEOPLE` (`<name>_1.npz`, one body each).

1. `blender -b -P fbx2npz.py` turns the gun models into `guns/g<gun>.npz`.
2. `views.py` draws each gun with a grid in centimetres; the places for the hands go into `holds.py`.
3. `bake.py 5,Fields 3,Tompkins` solves both hands for a gun and a person; `show.py name 5,Fields` draws them.
4. `export.py` writes the table for the game.
5. `sim.py` holds the pose code of the game once more, to tune how a gun is carried without a build. Change `Grip.cpp` and `JointRules.inl` with it.
6. The game with `-GripDump=<file>` writes its own poses; `measure.py <file>` and `figure.py` check and draw them.

Things in the cutscenes (phone, glass, mug, flashlight, key, note) are solved the same way, into the form `CinemaHold.inl` uses: `ph0.py`, `phone.py` and `ph2.py` for the receiver, `held.py glass`, `pinch.py key`. They need `SETS`, the folder with the models of the things, and `GRIPS/scene` for the phone.
