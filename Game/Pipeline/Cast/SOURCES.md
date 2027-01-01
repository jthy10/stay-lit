# The people of the campaign: where they come from

**Heads, eyes, teeth, lashes and how the face moves**: adapted from the MetaHuman Character plugin that comes with Unreal Engine 5.9 (head archetype and its rig, the
statistical head model). Epic Games, https://www.metahuman.com/license. The source files are not in this repository, and neither are the scripts' inputs made from them.
Shaped anew for every person; no MetaHuman preset, no facial driver, nothing that runs in the game: only finished meshes with 23 shapes.

**Faces' skin, bodies and clothes**: Microsoft Rocketbox Avatar Library, MIT License, Copyright (c) 2020 Microsoft, https://github.com/microsoft/Microsoft-Rocketbox.
Changed: skin photographs moved to other heads, evened out and retouched; clothes recoloured; hands closed round a grip; necks fitted.

| Person | Face | Body and clothes |
|---|---|---|
| Fields | Male_Adult_13, hair colour from Male_Adult_07 | Male_Adult_07 |
| Tompkins | Male_Adult_12 | Male_Adult_12 |
| Claire | Female_Adult_14 | Female_Adult_14 |
| Mia | Female_Child_01 | Female_Child_01 |
| Ruth | Female_Party_02 | Female_Adult_09 |
| Danny | Male_Child_02 | Male_Child_01 |
| The pilot, older | Male_Adult_03 | Gardener_Male_01 |
| The pilot | modelled for this game; skin from Male_Adult_01 | Male_Adult_04 |
| Barman | Male_Adult_05 | Male_Adult_11 |
| PatronA | Male_Adult_11 | Male_Adult_13 |
| PatronB | Female_Adult_04 | Female_Adult_04 |
| PatronC | Male_Adult_20 | Male_Adult_20 |

**Hair, beards, brows' colour, eyes' colour, the inside of the mouth, dirt and wet**: original work, made from code. Barbers' guides were read for the cuts; no picture was used.

## Bringing them in
    STAYLIT_CAST=<folder> STAYLIT_WHO=Fields,Tompkins UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=import.py -nullrhi
Ends with CAST COMPLETE <made> <failed>.
