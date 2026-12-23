# Stay Lit — Next high-end graphics iteration

## Goal

After Dark establishes hardware Lumen, temporal adaptive resolution and a Nanite asset path. The next iteration must improve geometry, silhouettes, materials, character deformation and authored environmental details enough that the visual quality is apparent in full light.

The Blackwood generator block is the acceptance area. Keep the original player capsule, weapon behavior, collision proxies, map coordinates, spawns, wave rules, interactions and network state.

## 1. Build the new environment asset pipeline

- Split Ward mesh sections into individually authored, spatially partitioned Unreal static mesh assets; preserve the original collision boxes and interaction actors.
- Replace visible cabin exteriors and one complete interior with modeled siding, physically sized planks, roof edges, windows, gutters, trim and weathered seams.
- Build several realistic pine variants with actual branch silhouettes, needle geometry or layered opaque meshes, and appropriate distant LODs. Profile standard Nanite with Preserve Area before evaluating experimental Nanite Foliage.
- Apply real PBR textures with consistent texel density and macro variation. Blend wetness, damp soil, rust, grime, flaking paint and puddles. Add authored blood, tire-track and wear decals.
- Replace the current uniform roadside clutter with photogrammetry props placed inside existing scenery boundaries. Reuse collision-free visual instances judiciously.

### First asset downloads

| Asset | Application | License / cost |
| --- | --- | --- |
| [Weathered Planks](https://polyhaven.com/a/weathered_planks) | Cabin siding | CC0, free |
| [Weathered Peeling Timber](https://polyhaven.com/a/weathered_peeling_timber) | Painted trim and ruined walls | CC0, free |
| [Wood Planks](https://polyhaven.com/a/wood_planks) | Interior floors | CC0, free |
| [Pine Bark](https://polyhaven.com/a/pine_bark) | Trees and trunks | CC0, free |
| [Forest Ground 03](https://polyhaven.com/a/forrest_ground_03) | Needle litter, dirt and woodland ground | CC0, free |
| [Worn Asphalt](https://polyhaven.com/a/worn_asphalt) | Road shoulder, cracks and debris | CC0, free |
| [Poly Haven models](https://polyhaven.com/models) | Authentic scanned clutter | CC0, free |

Use 4K maps on close-up surfaces, 2K for ordinary modular pieces, and 1K for distant/repeated props. Obtain displacement maps where actual silhouette or relief needs them. The RTX 3060 Ti has an 8 GB VRAM ceiling, so avoid unbounded 8K textures.

## 2. Replace the segmented infected mesh and animation system

- Prototype one full-body skinned infected character with a continuous mesh, detailed head geometry, real skin shading, eyeball/cornea geometry, hair or scalp, and damaged clothing.
- Keep the original AHollow actor, hit capsule, health, hit logic, navigation and replicated gameplay state. Drive a visual skeletal mesh from those states.
- Retarget motion capture using Unreal IK Rig. Build motion-matched locomotion, turns, starts and stops, then author zombie-specific shambles, staggered sprint, attack and recoil reactions. Retain existing strike timing.
- Use ground contact IK, animation blending and additive hit reactions. Replace the eleven-part death mesh arrangement with a full skeletal Physics Asset and controlled blend into Chaos ragdoll. Add localized cloth motion after stress testing.

[Unreal Game Animation Sample](https://dev.epicgames.com/documentation/unreal-engine/game-animation-sample-project-in-unreal-engine) supplies a mocap and motion-matching foundation. [MetaHuman](https://www.metahuman.com/license) is available under the Unreal Engine licensing terms. These are the first candidates for full-body and head rigs. [Mixamo](https://www.mixamo.com/) remains an option for retargetable motion clips, subject to its asset distribution terms.

A commercial rigged infected pack or scanned pine forest pack may be worth buying only if the free prototypes cannot meet the close-up quality target. Evaluate actual mesh topology, skin weights, animation coverage, texture maps and redistribution rights before purchasing.

## 3. Finish cinematic effects and sound

- Add Niagara fire, smoke, airborne particles, rain hitting surfaces, sparks and debris with scalable simulation budgets.
- Implement physically consistent emissive lighting and volumetric beams that remain legible against deep shadow.
- Add wet eye highlights and appropriate subsurface masking on the complete skeletal character; avoid applying skin shading to clothing.
- Refine material-aware acoustics using actual surface identifiers and room volumes. Rework the rain layer and threat score transitions using licensed recorded assets.

## 4. Quality gates

Capture the same views in daylight or flashlight illumination and in the normal horror lighting, plus a continuous 30-second gameplay clip. Compare against v0.11.0. Test close-up geometry and animation without relying on motion blur or darkness.

Benchmark at 1920×1080 on the RTX 3060 Ti with Low, High and Melt My GPU. Use at least one warm run and profiles with 1, 30 and 120 enemies, indoor and outdoor combat, flashlight on and off, and the co-op host and guest. Record average FPS, p99 frame time, peak GPU memory, startup hitches and any animation or audio errors. Target a 16.67 ms frame budget and no sustained performance drops below 60 FPS on High.

Use hardware Lumen for the top preset, adaptive TSR, Nanite, and tested shadow budgets. Evaluate the newest compatible DLSS plugin when one is available for UE 5.9. Treat experimental features as isolated trials before shipping them.

After the block and the first complete infected character pass the quality gate, apply the approved assets and pipeline to the remaining districts.

## Reference

- [UE 5.9 Nanite virtualized geometry](https://dev.epicgames.com/documentation/en-us/unreal-engine/nanite-virtualized-geometry-in-unreal-engine)
- [UE 5.9 Nanite Foliage experimental pipeline](https://dev.epicgames.com/documentation/unreal-engine/nanite-foliage)
- [UE 5.9 procedural vegetation editor](https://dev.epicgames.com/documentation/unreal-engine/procedural-vegetation-editor-in-unreal-engine)
- [Poly Haven CC0 license](https://polyhaven.com/license)
- [ambientCG CC0 license](https://docs.ambientcg.com/license/)

### Blackwood Cinema implementation

The source rig remains staged for the future full-body character conversion. The runtime continues to use the existing captured gait, facial performance, foot planting and Chaos death bodies, with additional time-based pose blending. The character source folder is excluded from the cooked package.

The three Pine Tree 01 CC0 LOD2 variants are generated with `export-pines.py` (Blender), `compose-needle-alpha.ps1`, and `prepare-pines.cjs`. This uses the Pine Tree 01 original textures including the twig alpha. The generated `BlackwoodPines.inl` lists the original 115 trunk positions. `export-surfaces.cjs` partitions visual triangles into six material-specific groups. `import-pines.py` imports the pines and calls `import-surfaces.py`. Set `STAYLIT_NEXT_MESH_CACHE` to the generated GLB directory. The `export-pines.py` Blender script reads `STAYLIT_PINE_EXPORT` for its output directory. The input source assets are available free from Poly Haven. The original Ward binary remains authoritative for all map collision and interaction data.
