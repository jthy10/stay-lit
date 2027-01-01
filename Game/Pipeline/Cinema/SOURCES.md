# Where the cutscene motion comes from

`acting.py` bakes these takes into `Content/Ward/Acting.bin`. Only motion data was used, no models and no programs.

- **CMU Graphics Lab Motion Capture Database** (mocap.cs.cmu.edu), as BVH files from github.com/una-dinosauria/cmu-mocap. Free for any use, also commercial. They ask for this sentence: *The data used in this project was obtained from mocap.cs.cmu.edu. The database was created with funding from NSF EIA-0196217.*
  Takes: 13_04, 13_09, 13_27, 14_27, 18_08, 18_11, 18_12, 19_08, 19_10, 19_12, 22_03, 22_05, 22_18, 23_03, 26_09, 40_10, 40_11, 77_02, 77_03, 77_04, 77_05, 77_08, 77_09, 77_18, 79_36, 79_70, 79_72, 80_25, 82_06, 82_08, 90_18, 113_21, 139_02, 140_07, 141_16, 141_21, 141_23.
- **100STYLE** by Ian Mason, Sebastian Starke and Taku Komura (zenodo.org/records/8127870), CC BY 4.0. Takes: Neutral_FW, Neutral_FR.

Changed: cut to length, turned to face forward, made to loop, fitted to one skeleton of 20 joints at 30 frames a second.
