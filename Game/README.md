# Stay Lit • After Dark v0.11.0

Open **Editor.cmd** on the development PC to use the copy of Unreal 5.9 on D. Use this project folder for development. The source archive includes the project files without build caches. The first editor launch from source compiles the native module. For a game session use **Play → Standalone Game** or the distributed Windows build.

The level asset DriveIn is intentionally empty in the viewport. AField loads one of the seven districts after selection. The project uses a custom binary mesh reader and procedural components. Look in Source/StayLit/Ward.cpp for map construction, wave rules, player controls, enemy movement and HUD. Content/Night holds the Unreal materials, sound waves and textures. Content/Ward contains meshes, collision shapes, lights, equipment and joint data. Editing the binary meshes requires regenerating them or changing the loader.

## Building

Use the UE 5.9 installed engine, Visual Studio 2022 Build Tools with MSVC 14.44 and Windows SDK 10.0.26100. Close the editor before running Package.cmd. It targets Windows Development and copies the relay tools beside the inner executable. The script uses a project-local DDC and in-process shader compilation because the default shader-worker cook stalled on this machine with the new ray-tracing permutations. On another machine edit the engine path in both scripts. Keep the packaged game folder intact.

The supplied Tools directory already contains the relay. To rebuild it in Relay with Go installed run `go build -trimpath -ldflags="-s -w -H windowsgui" -o ../Tools/StayRelay.exe .`. The join helper uses authenticated WebSockets and preserves datagram boundaries. If Windows cannot resolve a new trycloudflare.com hostname, the helper asks Cloudflare DNS over HTTPS for its public address and verifies the original hostname in TLS. The public tunnel ends when the host leaves or the game exits. Test co-op using packaged games on separate PCs. Editor play sessions share engine process state and do not have the packaged helper path.

## Art sources

Pipeline/convert.gd is an offline exporter for the backed-up Godot source. It expects a working copy of that project with imported assets and writes to D:/StayLitUE/Content/Ward. Pipeline/prepare.py is an Unreal Python import script for the source Art folder. It skips existing material assets. Pipeline/responder.cjs generates the teammate mesh with Node and an output filename argument. These are reference tools for regenerating content. Normal builds use the included converted files directly.

## Motion art pass

The additional source maps in Pipeline/Ultra were created using OpenAI image generation for this project. They provide two adult infected faces and work clothing, four building fronts, and material samples for metal, canvas and masonry. The game uses them on three-dimensional geometry. These characters have a procedural joint rig, two face textures across five infected types and animated falls. Motion adds geometry adapted from the MetaHuman Character plugin and retargeted body motion. Falls are procedural. Rain uses a GPU material and pavement ripple geometry. The rain volume is shared across the level and can pass through roofs. The observatory utility deck is visual scenery under the fall hazards. Perimeter buildings are scenery.

To regenerate the underlying Ultra geometry use Node with the previous UE5 source archive's unmodified Content/Ward directory as the first path and a fresh destination as the second. The responder file is reused unchanged. Keep it in the destination. Avoid running the generator on its own output.

    node Pipeline/Ultra/detail.cjs ORIGINAL_WARD_DIRECTORY Content/Ward

The Python material generators surfaces.py and drizzle.py run through UE PythonScriptPlugin in an editor project with EditorScriptingUtilities. Keep the source PNG files beside surfaces.py. The original district texture must already exist at /Game/Night/district. The packaged binary and editable project already include the cooked or imported content as appropriate. No generation step is needed to play.

The included Windows scripts target this computer's UE 5.9 installation. Package.cmd builds to Builds/Windows. For distribution use the packaged game ZIP, which includes the support tools and excludes test logs and symbols. See PLAY.txt for gameplay and multiplayer instructions.


## Motion assets

This project includes the converted meshes, Gait.bin and imported materials. No asset generation is required for a normal build. Keep the project and Epic-derived source content private. Share the packaged Windows build for play. See CREDITS.txt for licenses and source links.

Pipeline/Field holds the conversion scripts. They require the external inputs listed in the scripts. Use head.py in the Unreal editor with MetaHuman Character and Python enabled, then anatomy.py in Blender with those exports and the Poly Haven models. Run motion.py using NumPy with the three CMU BVH sequences. Copy Gait.bin to Content/Ward and regenerate the meshes with the Ultra version as input.

    node Pipeline/Field/dress.cjs ../UltraSource/Content/Ward Content/Ward

scans.py imports the surface maps in an Unreal editor project. Preserve the material order in Ward.cpp if replacing the surfaces. The weapon geometry is authored in the original game and Ultra generators. New surface maps are applied in dress.cjs.


Cinder Lane is district five. Regenerate Map4.bin from this directory with node Pipeline/Field/lane.cjs ../MotionSource/Content/Ward Content/Ward after placing the five processed Poly Haven .dat models beside lane.cjs. Deaths use 11 rigid bodies and 10 Chaos constraints. The server replicates the hit and each client simulates the fall locally.
The Colin capture file from Filmic Worlds feeds curve.py. Run express.py on Face.fbx to export the vertex weights. Both scripts run in Blender. Copy Act.bin and Expression.bin into Content/Ward. AnimateFace uses a subset of the recorded channels blended with combat cues.

For the scan assets run weapon.py with Blender and then node Pipeline/Field/steel.cjs . Content/Ward from the project root. The textures are already imported. To reimport, extract the embedded JPEGs as cz0.jpg, cz1.jpg and long0.jpg beside steel.py and run in an Unreal Python editor project. See CREDITS.txt for attribution.


## Pine Ridge

The sixth map is a separate district. After the earlier generation passes run the following commands from the project folder. Keep the converted .dat inputs beside both generators. palm.py can regenerate the hand input files in Blender from the Epic template export Body.fbx. Keep Epic-derived sources private.

    node Pipeline/Field/pine.cjs ../MotionSource/Content/Ward Content/Ward
    node Pipeline/Field/rigged.cjs . Content/Ward

The CZ and Marksman reloads use separate support hand, magazine and action sections with the server reload timer driving playback. Other weapons retain their original animation. The rifle uses a rebuilt center section, rail and optic alongside the remaining scan. The six interiors share a modular layout with different furnishings. The local two-instance test selects Pine Ridge.


## Updates at the splash v0.33.0

StayLit.exe in the root (Launcher/launcher.cpp) shows the splash and lets Tools/StayUpdate.exe (Update/main.go) look for a newer release before the game starts: four seconds at the most, then, without net or answer, the game that is there starts. Stay-Lit-Update.json in a release is signed like everything else and names the parts to load (each under 2 GB) and every file with size and hash; parts whose files are all there already are not loaded. The download goes to .update in the game's folder and continues where it was cut off. It is checked, unpacked and flushed there, then the files change places by renaming, from a list (journal.json) that the next start finishes or undoes after a power cut. StayLit/Saved is never part of it. Two failed tries for a version, then only UPDATE GAME tries it again; .update/note.txt is the line the menu shows, .update/update.log the story.
It does nothing with any -Lit argument, -Arena, -userdir, -abslog, -unattended, -NullRHI, -RenderOffscreen, -LobbyServer or -nosplash, nor in a copy without StayUpdate.exe. Never leave StayUpdate.exe in a test copy. updates.json in the root of this repository may name other places to load from, {"sources":["https://..."]} with the same paths as GitHub's releases; GitHub stays the fallback, and the signature decides whoever sends it.
The installer lays the new version down in .update/new and lets the same program swap it in, so the UPDATE GAME button of v0.32.2 and older cannot leave half a game behind either. go test in Update cuts the power at every step of the swap. -LitLaunchLog=<file> writes what the launcher does.

## Windows releases
Keep access to this Windows user profile. Update/sign.ps1 uses its persistent non-exportable StayLit-Release-v1 key. Bump the version in Update/main.go, both PLAY.txt, Config/DefaultGame.ini and Update/blackwood-cinema.nsi together. From Update, run go build -trimpath -ldflags="-s -w -H windowsgui" -o ../Tools/StayUpdate.exe main.go before Package.cmd. Compile blackwood-cinema.nsi with NSIS and sign the resulting installer and the ZIP with sign.ps1 using their absolute paths and the matching v-prefixed release tag (build-release.ps1 does all of this, including building the updater again, and stops if the package holds an old helper or the version numbers disagree). Publish both with their .sig files: players update from the installer, and the lobby server only installs a signed ZIP. build-release.ps1 also makes and signs Stay-Lit-Update.json: without it no game finds the release at the splash. Keep the source and raw assets private.

Blackwood Map6 is generated using Pipeline/Field/blackwood.cjs with the source
Ward directory containing Map5.bin. The packaged Windows build also supports
Map6.bin as a loose file under StayLit/Content/Ward. The pre-match lobby
uses the same two-player Cloudflare relay protocol as Nightfall.

## Blackridge v0.13.0

Playable district IDs are 3 (Skybreak Relay), 4 (Harrow Street), 5 (Pinewood) and 6 (Blackridge).
The original IDs are retained for map geometry, replication and test tooling.
The other four map binaries are removed from the active project. Runtime
architecture and collision are authored in Source/StayLit/DistrictDetail.inl.

To regenerate the 17 combat WAVs from the locally licensed source recordings:

    node Pipeline/Blackwood/combat-audio.cjs

The runtime reads these fixed-format mono PCM WAVs from Content/Ward/CombatAudio.
The existing cooked Ambience and Rain sound assets remain the Blackridge audio bed.

## Menus

The menus are Slate widgets in Source/StayLit/UI. The HUD canvas only draws what you see during a match.

- LitTheme: colors, fonts and the generated brushes (smoke, grime, glow). LitParts: button, tab, card, slider, toggle, picker, key binding, player card, prompt and pop-up.
- LitUI: decides which screen shows from ARunner::Menu, the match phase and the lobby link, and handles focus, gamepad, dialogs, the loading screen and the update check. LitScreens: every screen.
- LitBridge: names, prices and gun figures, read from the same tables the match uses. LitPrefs: display, sound, key and accessibility settings.
- MenuStage: the live 3D scene. It builds a cut-down corner of the selected map with the map's own code, so changes to a map show up in the menu too.

Buttons send the same action numbers that -LitRun uses. -LitNewest=9.9.9 shows the update badge. Fonts and icons are loose files in Content/Ward/UI; Pipeline/Menus/gun-art.py redraws the weapon icons.

The map cards and loading screens use captured PNGs from Content/Ward/MenuPreviews.
Use the packaged game with -Arena=3, 5 or 6, -LitTest -Vista and
-ExecCmds="ShowHUD" to capture HUD-free map images. Display names are saved
locally in Saved/StayLitProfile.ini and replicated by the authoritative host.

## Blackridge Town v0.14.0

Source/StayLit/BlackridgeTown.inl plans and builds the town. TownPlan() lays out streets and lots from fixed seeds, so host and guests always match; FTownBuilder makes the geometry and collision; FTownNav rasterises the collision and routes the infected. Surfaces are generated by Pipeline/Town/make-textures.py and imported with import-town.py. The menu theme is composed by Pipeline/Town/make-theme.py and imported with Pipeline/Blackwood/import-combat-menu-audio.py.

Tests on a packaged build: -Arena=6 -LitTest -Vista with -TownTour visits every quarter, saves screenshots and logs FPS; -TownChase measures how well the infected reach the player. Update/build-release.ps1 turns Builds/Windows into the signed installer, ZIP and checksums.

## Body camera v0.15.0

Pipeline/Bodycam/materials.py builds the lens, flashlight beam, glove, asphalt and infected skin materials. The lens formula is repeated in Ward.cpp as LensPoint() so the crosshair and markers line up; change both together. Run Pipeline/Town/make-textures.py with Blender, then import-town.py in the editor, to rebuild the town surfaces.

Tests on a packaged build: -Arena=6 -BodycamTest walks, sprints, aims and shoots, saving nine screenshots. -TourFrom= and -TourTo= limit -TownTour to some stops. -LitMenuTest -LitMenuPage=7 captures the graphics settings page. Editor runs write a SecurityToken into Config/DefaultEngine.ini; never commit it.

## Cinematic lighting v0.16.0

Pipeline/Render/make-maps.py (run in Blender) expands Art/ridge.png into the night HDRI and derives normal and occlusion/roughness/metal maps for the older atlases, faces and guns. Pipeline/Render/materials.py (Unreal Python commandlet) imports them to /Game/Night/Render and rebuilds the legacy materials in place. Sky() in Ward.cpp feeds the HDRI to the sky dome, sky light and height fog with one shared angle; change the moon direction and that angle together.

Test runs with -LitTest accept -SkyLevel=, -SkyFill=, -FogLevel= and -MistLevel= to try lighting levels. -PostEffects= overrides the effect bits (1 bloom, 2 depth of field, 4 motion blur, 8 grading, 16 noise, 32 lens).

## Infected, gunplay and supply runs v0.17.0

Source/StayLit is split further: Infected.cpp (behaviour, damage and ragdolls), Mocap.cpp (animation sampling and foot planting), GunFX.cpp (pooled shots, flashes, smoke, casings, impacts and blood), TownNav.h (routing) and Director.inl (spawning and pacing). Unseen() decides where infected may appear and never falls back to a visible point; an "exposed spawn" warning in the log means that broke.

| Asset | Source | License | Pipeline |
| --- | --- | --- | --- |
| Ten infected bodies | Microsoft Rocketbox | MIT | Pipeline/Infected/textures.py, Pipeline/Guns/import.py |
| 43 motion clips | 100STYLE, CMU sequences, ACCAD | CC BY 4.0, CMU, CC BY 3.0 | Pipeline/Infected/mocap.py to Content/Ward/Mocap.bin |
| 92 weapon, impact and voice sounds | Sonniss GameAudioGDC | Sonniss GDC license | Pipeline/Guns/audio.cjs, audio-sources.txt |
| Smoke, blood and bullet holes | Original | | Pipeline/Guns/fx-textures.py |
| First-person arms, rifle, shotgun, ray gun, pistol magazine | Sketchfab, authors in CREDITS.txt | CC BY 4.0 | Pipeline/Guns/viewmodels.py, arsenal.py, icons.py |
| Ray gun sounds | Original | | Pipeline/Guns/raygun-audio.py |
| Older gun meshes, kept as a fallback | Existing game mesh | | Pipeline/Guns/shotgun.cjs |

Keep the raw Sonniss recordings out of the repository.

Tests on a packaged build: -Arena=6 -LitSoak plays the loop by itself and logs moods, cash, purchases, frame rate and any exposed spawn; add -SoakTime=seconds, -SoakRush for an immediate horde, -SoakQuiet to avoid fights or -SoakLook for screenshots.

## Layered districts v0.19.0

Source/StayLit/MapKit.inl is the shared construction kit (FMapBuilder): walls with real openings, slabs with holes, stairs, ladders, catwalks, tunnels, furniture, grime, litter and cliffs. BlackridgeTown.inl, PinewoodCamp.inl and SkybreakStation.inl each describe one district with it, from fixed seeds so that every machine builds the same place. Boxes tagged Floor are walkable; FTownNav keeps one node for each floor in a cell and links ladders, windows and drops. Atmosphere.inl runs weather, failing lights, swinging objects and the soundscape. The lobby server builds colliders only.

Pipeline/Maps holds the original artwork and sound generators (marks.ps1, sounds.py) and import.py, which creates /Game/Night/Maps.

Checks, each printed to the log:

- -LitTest or -LitSoak prints ROUTE CHECK: places that are cut off or have no way in, and cells an infected could never leave.
- -LitTest -LitSoak -FloorChase sends infected to every marked floor in turn. -ChasePart=0/4 runs one share, -ChaseAt=x,y,z repeats one place and names whatever blocks them.
- -RouteMap=x,y,z prints a floor plan around a point.
- -TownTour -TourFile=stops.txt visits "name x y z yaw pitch" lines and logs the frame rate.

The uncooked project runs these with UnrealEditor-Cmd -game -NullRHI in seconds.

## Surface pass v0.21.0

Pipeline/Surface builds the look that lies on top of every material. Run it with any Python that has numpy, then in the editor:

    python make-surface.py detail
    python make-surface.py sky night      (also: smoke, polar)
    UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path>/surfaces.py -nullrhi

make-surface.py writes wrapping noise maps (slope, height and roughness) and one 4096 HDR sky per district from the painted night in Pipeline/Render/Maps. Its output folder is not tracked. surfaces.py wraps what each material already outputs with projected relief, roughness, cavity occlusion and tone; it can be run again after any older material script. It also sets up the subsurface materials (snow, cloth, needles, skin), rain on roads and bare ground, and the particle and fog-bank materials in Content/Night/Surface.

Source/StayLit/Particles.inl holds the airborne dust, mist, embers and smoke, which move in the vertex shader. Puddles and water reflect through Lumen: with Lumen lighting the engine skips planar reflections, so a mirror plane only costs frames. The grade of each district and the shadow rays are set in ARunner::ApplyPresentation.

## Waves and baked districts v0.20.0

Offer() and ARunner::Buy() in Ward.cpp hold the whole economy: payouts, prices and what the crate sells; wave timing is in AField there too. HordeTarget() in Ward.h sets wave sizes. Add -Loadout to a -LitTest run to start with every gun.

Source/StayLit/Baked.inl bakes the geometry of each district to Nanite meshes in Content/Night/Baked. Drawn at run time, the same pieces overflowed the engine's non-Nanite shadow queue. The map code stays the source of truth: a baked mesh is used only while it matches the piece the code describes, checked against Content/Ward/Baked<N>.txt. Pipeline/Maps/clear_fronts.py cut the leftovers of the original street out of the first Blackridge meshes; run it again only if those meshes are ever restored. After changing a district or the kit, the log says "baked piece ... is out of date" and that piece is drawn the old way until you bake again. Delete Content/Night/Baked/District<N>_* first, then run one district at a time:

    UnrealEditor-Cmd StayLit.uproject /Game/Night/DriveIn -game -NullRHI -Arena=6 -BakeTown

Revive test: host with "/Game/Night/DriveIn?listen?arena=5" -LitTest -LitLocalHost -TestAid -Vista, join with 127.0.0.1 -LitTest -TestWalk -Vista, and look for REVIVED WALK PASS in the host log.

## Finished districts v0.21.0

Props.inl (included by MapKit.inl) places the models: Model() draws one, Prop() adds a collider of its own size, Item() is a piece of furniture. The sizes are in PropTable.inl, so the server never loads a mesh. Models are instanced and are not part of the bake.

Pipeline/Props rebuilds /Game/Night/Props. Every source is listed in CREDITS.txt.

| Step | Script | Runs in |
| --- | --- | --- |
| Build the original models | model.py | Blender |
| Split, scale and reduce the Poly Haven models listed in props.txt | prepare.py | Blender |
| Write PropTable.inl | table.py | Python |
| Prop, sign and glass materials | materials.py | Unreal Python commandlet |
| Ground, rock, bark, smoke, rain and sky | surfaces.py (STAYLIT_TEX, STAYLIT_SKY) | Unreal Python commandlet |
| Import the models | import.py (STAYLIT_PROPS, STAYLIT_PROPS_RAW) | Unreal Python commandlet |

Pipeline/Maps/weather.py builds the rain, wind, blizzard and thunder from the recordings in weather-sources.txt, which stay outside the repository; weather_only.py imports them. FAtmosphere::Tick mixes the layers.

Pipeline/Maps/steps.py makes the footsteps and machine sounds and sounds_only.py imports them. An import waits for any running Build.bat; give it a TMP folder of its own to avoid that.

- Cache(P, Kind, Tier) marks a stash. Stashes() keeps at most 48, picks the hand-set ones first and spreads out the rest. AField::Looted holds one bit for each and is cleared after every wave.
- Depot() is the second crate; AField::DepotOpen() decides when it trades.
- AField::Lever and Exit describe the Extraction run and Primed says the lever has been thrown.
- Atmosphere.inl runs the Skybreak blizzard on server time. Add -Whiteout to hold it at its worst.
- Decoration that needs random numbers goes inside FOwn, so it never changes the layout. The collision hash in the MAP kit log line must match on server and client.
- -MapPlan writes every collider and stash to Saved/Plan<N>.txt.

The generator and its receiver from earlier versions are still in the Map*.bin files; Read() in Ward.cpp skips them. -Arena=6 -TrimMachines is the one-off editor step that cut them out of the older Blackridge meshes.

## Recoil and experience v0.22.0

KickOf() in Ward.cpp holds the recoil of each gun: climb, drift, how long it waits before settling and how much of the climb stays. The rifle follows a fixed drift pattern. Pulling the mouse against the climb uses it up.

Arsenal.inl holds the first-person weapons. Each gun is one skinned mesh with both arms and a single animation (SK_View<slot> in Content/Night/Guns/View); PoseArms() picks the moment to show from the reload clock, the pump and the last shot. ArmSet() has the hip and aimed positions, the lens the gun is drawn with, the muzzle and the ejection port. To rebuild: viewmodels.py in Blender, raygun-audio.py, then arsenal.py in Unreal. Ray gun heat is kept by the server (HeatStep, AddHeat).

## Tablet, minimap and weather v0.23.0

MiniMap.inl draws one sheet for each floor from the walkable boxes on a worker thread; +Y is north and +X is west. Places.inl names the areas: the first box that holds a point wins, so small and underground places come first. The minimap, the tablet and the area name all read from there.

Esc opens the tablet, drawn by Tablet() in LitScreens.cpp around UI/tablet.png. Pipeline/Menus/tablet.py renders that picture in Blender (scale 1.5); its Glass numbers must match GlassAt and GlassSize. With nobody else in the match (Lit::Solo) the world is really paused, and only the player still ticks, for the menu.

## Harrow Street v0.26.0

MetroTerminal.inl puts district 4 together and holds the sizes its parts share: X runs along the tracks, platform floors are at 0, track beds at -120 and the mezzanine at 500. Each part has a file of its own, a layer on top of the one before: MetroShell.inl (platforms, walls, columns, slabs, stairs), MetroTrain.inl, MetroTunnels.inl (tunnels, junction, service rooms), MetroVault.inl (the City Loop platform and staff rooms), MetroHalls.inl (mezzanine, ticket hall and buried street exits) and MetroDress.inl (signs, lights and stashes at platform level).

The kit has three more surfaces for it: TSubway (glazed brick tile), TSteel (ribbed train steel) and TBallast (track bed), from Content/Night/Metro. Without those materials it uses TTile, TMetal and TYard. `Pipeline/Props/metro.py` makes its models and `Pipeline/Props/metro-surfaces.py` those materials.

Every wave starts with TrainRumble, a rail screech and one of three horns (TrainHorn0-2, real recordings put down a tunnel by `Pipeline/Maps/metro_horn.py`), from AField::Tick on each player's PC.

Nothing stands on the rails. The way up from a track bed is a ladder (Rungs) or a jump at the edge, and Scramble() in MetroShell.inl marks where the infected climb. Pilasters stand every 500 along the platform walls from X 100, so keep signs, posters and names between them.

The whole map is under the ground, so it has no moon and no weather. Bake it with -Arena=4 -BakeTown like the others. The lobby server needs a lobby with ID 4: update its software before publishing a release with this map.

## Bosses, specials, perks and career v0.25.0

Specials.inl has the screamer and bloater, Hazards.inl acid, blasts and calls for more infected. Bosses.inl moves the three bosses (one kind, Titan, whose Variation is its district) and BossWave.inl decides when one comes and what it pays. Upgrades.inl has perks, gun upgrades and what drops do; Drops.cpp is the drop itself. Career.inl counts XP on the player's own PC (Saved/Career.txt) and tells the server only the level, title, finish and pistol; the server checks each against the level.

Self-tests, alone in a district with -NullRHI: -SpecialTest, -BossTest, -UpgradeTest and -CareerTest with a -userdir of its own. -TestNew runs on a host (with -LitLocalHost) and a guest together. In -LitRun, "open", "pose kind distance [move]", "give perks mods cash", "gun slot" and "drop kind distance" set up a scene for a picture; see StageCue() in UpgradeTest.inl. None of them write to a real save.

## Stuck infected v0.24.0

AHollow::Watch() in Infected.cpp checks each hunting infected twice a second on the server. No ground covered, or ten seconds without getting nearer along the route, starts a timer: at 2.5 s a nudge, 5 s a hop to clear floor nearby, 9 s a move out of sight, 16 s a move even while seen. If none of that works it is withdrawn and the wave sends the same kind again with the same health. Time runs at a quarter speed while it queues behind others.

Every step is logged as STUCK or UNSTUCK and added to Saved/Stuck/<district>.csv (time, wave, map, position, kind, mood, event, stage; up to 1 MB per district). STUCK SUMMARY lists the worst spots when the match closes or restarts.

## Achievements v0.23.0

Feats.inl holds the list and the rules, UI/LitFeats.h what the screens may read, and UI/FeatScreens.inl and UI/FeatHud.inl the page, the pop-up and the callouts. The server tells each player what happened; the player's own game counts it and saves to Saved/Achievements.txt. Never rename an Id: it is the key in that file.

## Accounts v0.33.0

Account.h is all the pages need: who is logged in, create, log in, play offline, and the leaderboards. Account.cpp talks to the lobby server on a thread of its own (WinHTTP, encrypted only) and never keeps the game waiting. AccountBooks.inl reads and replaces the career, lifetime numbers, achievements and campaign as one set of plain numbers.

Without an account the files in Saved count, as before. The first log in takes them over once: every save file is copied to Saved/BeforeAccount-<date> first, then sent, and only when the server has confirmed at least the same XP, kills and achievements do its numbers count. After that the files in Saved are only a copy, and what is earned goes to the server as increases. Without net they wait and are sent later. An empty, broken or lower answer never replaces anything.

Everything that waits is one list in order, and every piece has a number the server counts only once. When the files in a folder hold more than the account knows (a second copy of the game, an older version played in between, a crash), they are copied aside first and then the server takes the higher of both, never the sum. Saved/Account.mark says whose numbers a folder holds. Numbers that do not fit together are not added, and the account page says so.

%LOCALAPPDATA%\StayLit holds account.dat (who is logged in; updates leave it alone, the uninstaller deletes it) and progress.dat (the confirmed numbers and what is still to be sent), and more-*.dat when the game was open twice (the next start takes it in; a second copy never does the first takeover), all sealed for this Windows user. The password is never stored on the PC.

Tests, bots, hosted matches and copies without the updater have no account. To test: -LitAccount=<empty folder> -LitServer=ws://127.0.0.1:<port> -LitAccountDo="2:create Name Password|9:play 30 900|12:send|15:dump|20:quit". Only a server on the same PC is taken. All lines in the log begin with ACCOUNT.

## Experience

ARunner::Use() awards experience: 10 for each infected hit, 30 instead for a head shot, and 50 more when one bullet kills two or more. Pistol, shotgun and rifle bullets pass through bodies and lose force in each; a brute stops them. ARunner::Award() sends the result to the shooter, which shows the hit marker and the numbers.

Test: -Arena=5 -LitTest -Vista -GunTest checks all three awards and that the player and the team score the same for a kill, saves screenshots, measures the climb of a full magazine and quits. Look for GUN TEST PASS lines in the log.

## Survivors

The body other players see is one of four survivors in /Game/Night/Survivors, chosen on the SURVIVOR page. Source/StayLit/Survivor.inl moves it: the legs follow the way the player moves, the chest and gun follow the way they look, and both hands are placed on the gun. Pipeline/Soldiers holds the scripts. soldiers.py runs in Blender and makes the game model and its textures from a dressed Grab3D model, clips.py adds the walk, run and still poses to Content/Ward/Mocap.bin, and import.py brings everything into Unreal.

The walk, run, sprint, backward run and crouched steps are one stride each, cut from motion capture and fitted to the speeds of the game by Pipeline/Soldiers/stride.py, so a step covers exactly the ground it should. In between, longer steps and quicker steps share the difference. The hips turn 60% of the way to a sidestep and the legs do the rest (FInfectedPose::Veer). The body hangs under ACharacter's mesh, which is what the engine smooths over the network.

## Sliding

Sprint and press the slide key (Alt). URunnerMove in Climb.cpp is the whole of the movement: a small push, a quarter of a second of glide, then friction. Height at the soles becomes speed and speed becomes height, so stairs count as a slope. It is predicted and replayed like any other move (one flag and the pace in the saved move), and jump carries the speed on. Slide.inl is the view, sound and dust, Survivor.inl the pose. With -LitTest each slide logs its length, drop and speeds.

To see every pose on any map, run the packaged game with `-Arena=4 -LitTest -Vista -SurvivorStudy -Side=40`. It saves a picture of each one and closes. `-Film=7 -benchmark -fps=60` takes one of them (here the sprint) in 14 pictures a twentieth of a second apart. `-Look=0` to `-Look=3` picks a survivor for a test run.

## Feel v0.27.0

Red dot: reflex() in Pipeline/Guns/viewmodels.py builds the sight on the old scope and lens bones; DOT there must match Aim.Z of tool 5 in ArmSet (Arsenal.inl). STAYLIT_MESHES_ONLY=1 makes arsenal.py import only the meshes in its folder.

Rewards: Pipeline/Guns/Stings/RewardRiff.wav is the one reward sound, and cuts.mjs cuts RewardLong.wav out of it for the moments that happen often. Import both with STAYLIT_SOUNDS_ONLY=1 and arsenal.py. HitTime() in UI/FeatScreens.inl must match the last chord, 1.20 s into the riff. stings.py makes Pocket, Wreck and Hinge from scratch (numpy; Blender's Python has it).

View: ARunner::ViewFov() turns the setting into the camera's angle for hip and aim. The gun is scaled by the same amount, so it keeps its size on the screen. LightHands() looks at the lamps near the player five times a second and sets the two lights that only touch the gun; -GunGlow= sets the most they give.

Bullets: colliders built while FMapBuilder::Seethrough is on carry the tag Thin, and Use_Implementation traces on through them. It costs no penetration and leaves no mark. Server and players need the same build.

Knock.inl moves what is shot, for show only and separately on each machine. LooseKind() in Ward.cpp lists the props that can be knocked away; a model named <something>_door becomes a hinged door. The wrecked tablet (P_tablet) is thrown by AField::Fling().

Tablet: ARunner::FetchTablet() lowers the gun and moves the left arm with a poseable copy of the first-person mesh, also while the match is paused; ULitUI::Wait holds the tablet back until then.

## Starting pistols v0.27.0

Pipeline/Guns/sidearms.py fits the models of Marksman, Snap and Night watch (slots 21 to 23) to the hands and motions of slot 2, and paints out the marks. ARunner::GunLook() says which model is in hand. quiet-shot.py makes the silenced shot.

## Pistols v0.27.1

Pipeline/Guns/pistol-audio.py makes the Marksman and Snap sounds; AGunFX::Fire() takes the starting pistol and picks them. Slot 2 is built by sidearms.py too. Read() in Ward.cpp tries the SM_Carry model before the old .bin, because the starting pistols have no .bin. The loadout reads name and numbers from SidearmList in Career.inl.

## Storm and polish v0.28.0

Storm: Storm.inl owns the weather over Blackridge. Downpour() draws two depths of rain with M_Downpour, a lit translucent material, so lamps, torches and lightning show it; Thunderstorm() runs the strikes. Each has several strokes that drive the moon, the sky, the fog and the rain together, and a channel drawn by Channel() with M_Bolt over the fog. Pipeline/Ultra/storm.py makes both materials and imports the sky, which Pipeline/Surface/storm-sky.cjs paints (run it with Node first). The sky has no moon in it, and MoonHaze keeps the fog from showing where the moonlight comes from. FAtmosphere::Shelter holds what the old town houses cover, since their roofs are drawn but not solid. With reduced motion a strike is one soft flash. Sky() holds the darkness and fog; -SkyLevel=, -MoonLevel=, -SoftLevel=, -SkyFill=, -FogThick=, -FogSoak=, -FogLevel=, -BankLevel=, -RainNear=, -RainFar=, -BoltMoon=, -BoltSky=, -BoltFog= and -StormEvery= try others with -LitTest, and -HoldBolt freezes a strike for a picture.

Flashlight: off when a night starts. The hint under the gun's name shows the key it is bound to and glows where there is hardly any light (Murk and Gloom, set by LightHands). -Lamp starts test runs with it on.

Sprint and shoot: firing stops the sprint, Brought raises the gun, Ready holds the shot until it is up, and the sprint resumes .16 s after the last one. Wish remembers a single click for .3 s.

Pipes: FMapBuilder::Pipe() draws a pipe along points with elbows, couplings, hangers and a flange at each end. DuckUnder() puts a solid one at head height: its collider is tagged Low and is a WorldDynamic body, so it stops players and bullets while the infected, whose route finding skips it, bend beneath it (AField::Ducks, Stoop in Infected.cpp).

Joints: where a tunnel meets a cellar with a higher roof, Structure() closes the step in roof and floor for every rectangle in Mouths. Hoist() in Props.inl is the crane with only its machine and feet solid. Stand() in MetroDress.inl is the row of desks people climb on Harrow Street. Heaps() are the drifts on Skybreak that replaced the straight snow walls.

Stats: Stats.inl counts and saves lifetime numbers in Saved/Stats.txt; UI/StatsScreen.inl shows them. Totals from before v0.28.0 come from the achievements and stay out of the averages. The gun in Career is a scene capture (UI/Showcase.inl) far above the map; -CaseBias= sets its exposure.

Volume: the engine resets the master volume to full on every map load, so ULitUI::KeepVolume() puts the setting back. Only the audio thread may read the current volume. Tests with -nosound never reach that code, so run at least one with sound.

## The long night v0.31.0

LongNight.h has every number that decides how hard a match is: HordeSize, HordeCap, Toughness, CrewScale and LapOf. LongNight.inl has the twists, jobs, boons, luggage, the last stand and the vote, and Elites.inl the four elites. -EconomyTest prints what comes, what it pays and what is left to buy, wave by wave for one to four players.

Bosses: BossKit.inl has what they share, BossOperator.inl and BossPatient.inl the two new fights. -BossTest runs every move and each way out of it, -Lap=1 as they are the second time, -EliteTest the elites.

Shops: Shops.inl builds the armory and the clinic. The map calls ShopCounter() and the two looks, and sets AField::ShopSpot. -Shop=1 is always the armory and -Shop=2 always the clinic. These parts are drawn as the map loads and are not in the bake.

One big title at a time: whoever draws in the middle of the screen asks MiddleFree() with its rank first.

Bullet marks: Pipeline/Marks makes the sheets and materials, and GunFX.cpp picks the mark from the surface that was hit. -MarkTour shows them.

-NightPair runs a host and a guest through a twist, a job, a boon, luggage and the vote.

## Transit v0.30.0

The line: TransitLine.h holds what the stations, the train and the rules agree on: the order of the towns, where each stop's track lies (StopOf) and how much room to keep clear. District 7 stands for the whole line in the menus and on the lobby server; the match itself always runs on one of the four real towns.

The train: Train.inl and Train.h. ATrain runs on the clock (Go, Call, TrainPlace), so every player works out the same position from the same start time. Seat, Dress and the look of the ride are local. In the tunnel the train is moved to an empty place far from the map while AField::ChangeTown takes one town down and builds the next. The next town's baked packages are loaded ahead of time.

The rules: Transit.inl. StepLine() is the cycle of three rounds, call, board, ride and arrive. LineOffer() and LineBuy() are the crate per town, Forged() is what a rebuilt gun gains. AField::Chasers() sends the ones that belong to no round, and AHollow::RideStep() moves them: running after the train, hanging on, or coming at it.

Stations: TransitStop.inl has the shared parts, StopBlackridge.inl, StopPinewood.inl and StopSkybreak.inl the three new ones. Sounds and their sources are in Pipeline/Transit.

Tests: -LineTest clears the waves and calls the train, -LineAuto rides it, and -LineYaw=90 looks out of the side windows. The log lines start with TRAIN and LINE. A full round of the line takes about ten minutes of game time; with -NullRHI -UseFixedTimeStep -FPS=20 -BENCHMARK it takes far less.

Starting up: Launcher/launcher.cpp is the StayLit.exe in the package. It shows the loading picture at once, starts the game, and brings the running game forward if it is clicked again. Launcher/build.ps1 builds it and build-release.ps1 puts it in place of Unreal's own starter.

## Current and dread v0.29.0

Fire: Source/StayLit/Fire.inl draws all flames on the ground and on bodies from Content/Ward/Fire.bin, which is staged as it is and needs no import. Pipeline/Fire/burn.py runs in Blender and simulates the gas, one clip at a time (kinds and seeds are named at the top), and flames.py turns the clips into the file. Pipeline/Fire/heat.py makes M_Heat, the shimmer on High and Ultra; without it there is none. -OldFire burns the sprites from before. In a test, "blaze trail 6 430 5" lays a trail across the view and "blaze time name" writes down frame times.

Foreman: his three moves are in Bosses.inl. The furnace burns whoever FireSees() finds, and StokeShare (Infected.h) of his health breaks it. Following fire is held in AHollow::Burnt (who, until when) and Embers (where, when), and shown with FxMark at a negative size, then FxFire. The fire line is told by AHollow::Grip, so the damage on the server and the picture in ForemanLook() come from the same numbers. -BossTest with -Arena=5 runs each move and each way out of it.

Motorman: Bosses.inl has his five moves. BossMove() gives the order, and ArcTime() and RingTime() are the clocks that the damage on the server and the picture on each client share. Strikes from above are held in AHollow::Embers with the time each one lands; AField::Effect sends FxMark first and FxStrike when it hits. -BossTest with -Arena=4 runs every move and checks that each way out works.

Low ceilings: AHollow::Duck() looks up a few times a second and sets Crouch for anything Heavy: the torso bends, the hips come down over planted feet and the head comes up. AField::Lows lists ceilings that are drawn but not solid, such as the one over the train roofs. Route finding is unchanged.

Dread: Tension.inl works out how much trouble the local player is in and runs the beds, heartbeat, breath and stings from it. Pipeline/Maps/dread_sounds.py builds the sounds from recordings, sounds_only.py imports them. -DreadLog writes its numbers once a second, and the test cue "fear 1" holds it at the top.
