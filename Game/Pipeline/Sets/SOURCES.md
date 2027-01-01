# The places of the story: where they come from

Everything is original work, made from code: booth.py, pub.py, mountain.py and heli.py model in Blender with the tools of setkit.py and ../Hotel/kit.py; print_*.mjs draw every sign, map, note, label and dial. The beers, the radio makes, the airline and its number are invented. The helicopter copies no real type.

## Surfaces
The wood, cloth, leather, stone and metal are the hotel's, all CC0 from Poly Haven and ambientCG: see ../Hotel/SOURCES.md.

## Lettering
Barlow and Barlow Condensed, SIL Open Font License, already in the game (Content/Ward/UI). Handwriting and typing on the notes are Segoe Print and Courier New, drawn into the pictures; the fonts themselves are not shipped.

The studio light of the contact sheets is studio_small_09, Poly Haven, CC0; it is not in the game.

## Making it again
    bash print.sh                                                          # the printed sheets
    blender -b --factory-startup -P pub.py -- <folder>/out [names]         # and booth, mountain, heli
    blender -b --factory-startup -P sheet.py -- <folder>/out <pictures> <folder>/tex <hdr> names
    python -I table.py <folder>/out                                        # sizes for StorySetsTable.inl
    cut_tree.py (in the editor, -nullrhi)                                 # takes one old tree out of the first Rockledge meshes; it stood in the pub
    STAYLIT_SETS=<folder> STAYLIT_SETS_TEX=<folder>/set UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=materials.py    # then import.py
