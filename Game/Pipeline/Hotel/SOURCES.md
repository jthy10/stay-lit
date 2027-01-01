# The hotel's furniture and surfaces: where they come from

Raw files are not in the repository. Everything below is free of conditions (CC0 or public domain); credit is given anyway.

## Models: Poly Haven, CC0 (https://polyhaven.com/license)
| Model | Asset |
| --- | --- |
| h_easychair | modern_arm_chair_01 |
| h_sofa | sofa_02 |
| h_coffeetable | modern_coffee_table_01 |
| h_sidetable | side_table_01 |
| h_dining_chair | dining_chair_02 |
| h_picture_a, h_picture_b, h_picture_c | fancy_picture_frame_01, hanging_picture_frame_02 (glass taken out), fancy_picture_frame_02 |
| h_vase, h_vase_tall | antique_ceramic_vase_01, brass_vase_01 |
| h_plant_a, h_plant_b | potted_plant_01, potted_plant_02 (thinned) |

Fitted to the sizes in props.txt by scans.py.

## Surfaces of the furniture
- Poly Haven, CC0, dyed by textures.py: american_walnut_veneer (Walnut), rosewood_veneer1 (Burl), oak_veneer_01 (Oak, Timber), stretch_poplin (Linen), terry_cloth (Terry), rough_linen (Taupe), velour_velvet (Velvet, Burgundy), floral_jacquard (Runner), brown_leather (Leather), hessian_380 (Canvas), weathered_planks (Stave)
- ambientCG, CC0 (https://ambientcg.com): Marble014 (Marble), Marble016 (MarbleBlack), Metal007 (Brass), Metal009 (Steel), Metal012 (Plated)
- Gilt, Porcelain, Enamel, Lacquer, Black, Grey, Rubber, Mirror, Shade: plain colours made by textures.py

## Surfaces of the building: floors, walls, ceilings
Packed by surfaces_maps.py, used by the M_ materials of surfaces.py.
| Map | Scan | Used for |
| --- | --- | --- |
| T_Pile | ambientCG Carpet012, CC0 | both carpets |
| T_Stone | ambientCG Marble012, CC0 | marble, its inlay, lino |
| T_Brushed | ambientCG Metal009, CC0 | brushed steel, brass |
| T_Glaze | ambientCG GlazedTerracotta001, CC0 | the glazed front of the hotel |
| T_Plaster | ambientCG PaintedPlaster017, CC0 | ceilings, the wall under the paper |
| T_Walnut | Poly Haven walnut_veneer_02 by Jenelle van Heerden, CC0, https://polyhaven.com/a/walnut_veneer_02 | panelling |
| T_Fibre, T_Pattern, T_Wear | original work, drawn by surfaces_maps.py | ceiling tiles, carpet and wallpaper figures, wear |

## Pictures: The Metropolitan Museum of Art, Open Access, public domain (CC0)
- h_picture_large: Canaletto, Piazza San Marco, late 1720s (object 435839)
- h_picture_d: Vincent van Gogh, Cypresses, 1889 (object 437980)
- PrintWide, a spare: Camille Pissarro, The Boulevard Montmartre on a Winter Morning, 1897 (object 437310)

The studio light of the contact sheets is studio_small_09, Poly Haven, CC0; it is not in the game.

## Everything else
Original work, modelled in Blender from code: rooms.py, lobby.py, service.py, plant.py, street.py with the tools in kit.py and cloth.py.

## Making it again
    python -I textures.py <ffmpeg> <folder>            # <folder> holds raw/, tex/ and art/
    blender -b --factory-startup -P rooms.py -- <folder>/out [names]      # and lobby, scans, service, plant, street
    blender -b --factory-startup -P sheet.py -- <folder>/out <pictures> <folder>/set <hdr> names
    STAYLIT_HOTEL=<folder> UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=import.py -nullrhi -unattended
