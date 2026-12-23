# Blackwood presentation preview

The original Nightmare district file remains the gameplay and collision source.
New visual assets are under `Content/Night/Blackwood`. They are selected in
Blackwood County only. The baseline source is available on the main branch.

## Rebuild the imported assets

All imported assets are checked in to the private project. A normal build does
not require regenerating them. To regenerate, install the existing UE 5.9 editor
and Node.js. The 4K Asphalt 01 files are provided under CC0 by Poly Haven.

Run `node Pipeline/Blackwood/export-meshes.cjs Content/Ward/Map6.bin CACHE_DIR`.
Set `STAYLIT_BLACKWOOD_MESH_CACHE` to the absolute CACHE_DIR path and run the
UE Python Script commandlet with `Pipeline/Blackwood/import-all.py`.
The mesh importer validates each mesh's centimeter bounds against the original
geometry before saving. The incoming GLB files are scratch files.

The edited source WAV files are included in `AudioCooked`. Original recordings
can be reacquired using `Audio/sources.json`, resolved relative to
`https://ftpmirror.your.org/pub/misc/`. The same bundles are available from
https://sonniss.com/gameaudiogdc/. Place the files in `Audio` and run
`node Pipeline/Blackwood/prepare-audio.cjs` before importing them.
The provided Sonniss license permits use in the finished game. Keep the raw
recordings and development source private.

## Test harness

In a packaged Development build, use `-Arena=6 -LitTest -Vista -Lens=0` to
recreate the original Blackwood test encounter and capture a screenshot.
Optional `-BlackwoodPreset=0`, `1`, or `2` selects Low, High, or Melt My GPU
for this run. The settings menu exposes the preset, effect toggles, and FPS
counter for normal play.
