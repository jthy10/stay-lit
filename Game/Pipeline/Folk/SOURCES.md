# Where the movements of the families, and the bare hands, come from
| Clip in Mocap.bin | Source | Licence |
|---|---|---|
| Civil_Walk | 100STYLE dataset, Ian Mason, Neutral_FW, https://www.ianxmason.com/100style/ (Zenodo 8127870) | CC BY 4.0, changed: cut to a loop, moved to our skeleton |
| Civil_Stand | CMU Graphics Lab Motion Capture Database, 77_02, http://mocap.cs.cmu.edu | free for any use; the database asks to be named |
| Civil_Sit | CMU Graphics Lab Motion Capture Database, 19_12 | same |
| Civil_Cower, Civil_Heels | posed for this game in clips.py | ours |

`clips.py` adds the five clips to Game/Content/Ward/Mocap.bin (WRITE=1) or only draws a sheet of them.

`arms.py` makes the bare hands and jacket sleeves seen in first person (`arms_import.py` brings them in). Models: Microsoft Rocketbox avatars
Male_Adult_07 and Male_Adult_12, https://github.com/microsoft/Microsoft-Rocketbox, MIT, changed: cut to the arms, bent to the pose of our weapons, cuffs shortened.
