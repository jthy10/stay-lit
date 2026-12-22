<div align="center">

# STAY LIT

**BLACKWOOD CINEMA &nbsp; / &nbsp; LIGHT IS PRECIOUS**

[![Download for Windows](https://img.shields.io/badge/DOWNLOAD_FOR_WINDOWS-FF963E?style=for-the-badge&logo=github&logoColor=181818)](https://github.com/jthy10/stay-lit/releases/latest/download/Stay-Lit-Pine-Setup.exe)
[![Release notes](https://img.shields.io/badge/RELEASE_NOTES-213A43?style=for-the-badge)](https://github.com/jthy10/stay-lit/releases/latest)

![Two infected closing in at the Last Showing drive-in](media/infected.png)

**First-person survival horror** &nbsp; · &nbsp; **Solo or 2-player online co-op** &nbsp; · &nbsp; **Windows PC**

</div>

You have enough scrap to patch the generator or buy a shotgun. Your partner is down the street with the last torch. The next wave starts in eight seconds.

**Who gets the scrap?**

STAY LIT is a co-op survival shooter where the lights are part of your arsenal. Barricade a street, wire a path through the infected, and keep the generator alive until the evacuation clock starts. You each have a health bar. You share supplies and the consequences of every bad call.

## Blackwood Cinema · v0.12.1

This maintenance update adds a video-memory fallback. If the GPU approaches its allocated memory budget, Blackwood County temporarily reduces the active graphics preset to leave space for new rendering resources. The Graphics menu shows when a preset has been reduced.

The update also restores the adaptive score when starting another match and carries forward the Blackwood Cinema presentation improvements.

### Blackwood Cinema · v0.12.0

![Blackwood County with scanned vegetation and weathered cabin siding](media/blackwood-cinema.png)

Blackwood now uses 115 detailed, masked, instanced Nanite pine models in three variants and physically scanned wood and forest ground surfaces. A fourth Cinematic graphics preset enables full-resolution hardware Lumen, finer virtual shadows and denser volumetric fog. High and Melt My GPU retain adaptive temporal resolution. Existing captured infected gait animations receive additional pose smoothing.

At 1920×1080 on the RTX 3060 Ti, the tested opening encounter averaged 77.9 FPS on High and 69.9 FPS on Melt. Cinematic averaged 59.1 FPS in the outdoor outpost flashlight test. Performance varies according to the scene and enemy count.

## After Dark · v0.11.0

![Blackwood County after the updated lighting and material pass](media/after-dark.png)

Blackwood County receives the first major presentation upgrade. Its existing terrain, objectives, weapons, wave rules and controls remain intact. The district uses hardware Lumen on supported GPUs in the Melt My GPU preset, photogrammetry-derived 4K asphalt, rain puddles, and Nanite static geometry. New flashlight and torch lighting, spatial infected voices, recorded weapon reports, surface footsteps, and interior acoustics reinforce the survival horror atmosphere.

Open Settings → Graphics to select Low, High, or Melt My GPU, enable the FPS display, and toggle individual post-processing effects. High and Melt use adaptive temporal resolution to budget for 60 FPS. Other districts retain their existing presentation.
## Nightmare · v0.10.0

![Staged infected encounter showing the new round countdown and ranking HUD](media/nightmare.png)

**Lobby rules.** The host cycles Recruit, Normal, Hardened or Nightmare and toggles Friendly fire before selecting a district. The guest sees the host settings. Difficulty scales enemy health, movement, damage, round size and spawn pressure. Friendly fire defaults off.

**Match ranking.** Track personal score, hits, weapon accuracy, eliminations and headshots. Rating equals personal points plus 20 per headshot and an accuracy bonus of 10 per percentage point after five shots. A shotgun blast counts as one shot and at most one hit. Attacks against teammates do not count as accuracy hits. The live HUD shows each player position by rating.

**Combat.** Faster infected have a more pronounced running gait, forward body lean and stronger arm swing. Their attack sounds change with attack timing. Nightmare rounds can reach 120 infected. Facial animation updates only near players, ragdolls expire sooner and network updates and horde polling use less frequent intervals.

## Outbreak gameplay

Start with a pistol, shotgun and automatic rifle. Swap with **3**, **4** and **6** respectively. The rifle carries 30 rounds, the shotgun carries six and the pistol carries twelve.

Rounds begin automatically after a 15-second opening countdown. Clear the entire horde in Endless mode, then receive an 18-second break before the next round. Watch the remaining enemy count. Fast infected strike more quickly, heavy infected hit harder, and tougher forms join as rounds progress. Nearby infected make distinct growls.

When a match ends, the host can select **Play another match together**. Your companion stays connected and both players receive fresh health, equipment and scores in the same district.

## Blackwood County

Explore a roughly 240 × 240 metre county with the Pine Ridge neighborhood at its center, four roadside shelters and woodland trails. **Blackwood County** is the seventh district and uses Endless survival. Normal starts with 18 infected and grows by six per round. Nightmare starts with 32 and grows by ten. Endless waves cap at 120 infected. Clear the entire horde to earn preparation time. Infected pursue living players across the county.

**Private online lobbies.** Create a lobby from the title screen, copy its code and send it privately. Your friend copies the full code and clicks Join lobby. The host can choose the map and begin once both players are ready. The lobby supports two players.

**Soundscape.** An original adaptive low-frequency score builds with combat, layered with wind and quiet rain. Footsteps respond to movement. Adjust music and ambience independently of rain in Settings.

## Nightfall gameplay

![A co-op responder holding a CZ P-07 on Pine Ridge](media/partner.png)

**One more wave?** Click **Mode** on the home screen for solo or in the online lobby as host. Extraction gives you five waves and a minute to escape. In Endless, a heavy arrives every fifth wave. After wave five, the infected get tougher each round. The host chooses for both players.

**Get your partner up.** You each start with 100 HP and recover after six seconds without damage. When your partner falls, get within 2.2 metres and hold **V** for 2.5 seconds. You have 25 seconds before they bleed out. If everyone goes down, the run ends.

**Chase the score.** Hits earn 10 points, or 40 for a headshot. Chain kills within four seconds for up to **5×** kill points. Every twelfth kill triggers 15 seconds of double combat points. A revive earns 250. Clearing a wave adds 500 to the team score and extraction adds 1,500. Scores reset each run.

**Spend scrap at Supply.** Press **E**, then **7** to improve direct weapon damage. Each rank adds 25% of base damage. The three ranks cost 8, 12 and 16 shared scrap.

## Pine Ridge

![A scoped rifle outside a house on Pine Ridge](media/ridge.png)

Six houses. Two stretches of dark woods. A straight run down the middle that looks a lot safer from the porch.

**Pine Ridge** doubles the width and depth of Cinder Lane. Cut through a kitchen to break line of sight, watch the street from a window, or take the long route through the trees. The generator and the supply station are still in the middle of town. Sooner or later, you have to come back.

| Inside the houses | Beyond the streetlights |
| --- | --- |
| ![Kitchen under a hanging lamp](media/kitchen.png) | ![The tree line in the rain](media/grove.png) |

*Captured in the Windows build. The close encounter at the drive-in was staged in-game.*

## How to make it through the night

**01 &nbsp; Build a live grid.** Run a line of torches from the generator to the receiver. Keep each gap under six metres and leave a clear path between torches. Every 25 seconds, a working grid hits nearby infected. Put the line where the horde will cross it.

**02 &nbsp; Give the wrench to someone you trust.** Kills earn shared scrap. Spend it on repairs, healing, defenses, or a new weapon. A teammate buying the Arc Reel can leave you short on repairs.

**03 &nbsp; In Extraction, know when to leave.** Survive wave five and the clock starts counting down from 60. More infected are coming. Follow the exit marker southwest. One player reaching extraction gets both of you out.

## Pick your district

| # | District | # | District |
| --- | --- | --- | --- |
| 01 | Last Showing | 04 | Skybreak Relay |
| 02 | Cul-de-Shock | 05 | Cinder Lane |
| 03 | The Thirteenth Bell | 06 | **Pine Ridge** |
| 07 | **Blackwood County** | | |

## Install and play

1. **[Download the Windows installer](https://github.com/jthy10/stay-lit/releases/latest/download/Stay-Lit-Pine-Setup.exe)** and run **Stay-Lit-Pine-Setup.exe**.
2. Click **Install**. Allow 4 GB of free space. Setup creates Desktop and Start menu shortcuts for your Windows account.
3. Click **Finish** to play or open **STAY LIT - Pine Ridge** from either shortcut. Choose **Solo survival → Blackwood County** or create an online lobby.

**Already on v0.7.0 or newer?** Click **Update game** on the title screen. Coming from an earlier version? Close the game and run this installer once. Clicking it checks GitHub, downloads a newer release if available, verifies the developer signature, closes the game, installs and relaunches. Portable players get an installed copy. Keep only one instance open during updates.

The Windows installer is unsigned, so Windows may display a publisher warning. [Verify the SHA-256 checksum](https://github.com/jthy10/stay-lit/releases/latest/download/SHA256SUMS.txt) before running it. Uninstall from Windows Settings → Apps → Installed apps.

Prefer a portable copy? [Download the ZIP](https://github.com/jthy10/stay-lit/releases/latest/download/Stay-Lit-Blackwood-Cinema-Windows.zip), extract everything, and run **StayLit.exe**. GitHub’s automatic source archives contain documentation only.

You'll need 64-bit Windows and a DirectX 12 GPU with Shader Model 6 support. No editor is required. Give the first launch time to prepare shaders. For missing Visual C++ runtime DLLs, use [Microsoft's x64 runtime](https://aka.ms/vs/17/release/vc_redist.x64.exe).

### Bring a friend

Both players need the **same release** on separate PCs.

| Host | Guest |
| --- | --- |
| Choose **Create online lobby**. Click **Copy lobby code** once the code is ready. Send the whole code privately, including the part after `#`. When both players join, click **Select map and start** and choose a district. | Copy the whole invitation as text. Launch the game and click **Join lobby (paste code)**. Allow up to a minute for the lobby to connect. Wait for the host to start. |

Hosting starts a temporary public Cloudflare Quick Tunnel to the game relay. Keep the host game running and the invitation private. Anyone with the complete invitation can claim the guest slot. Open **Esc → Leave session** to close the room. If a connection fails, host a fresh room and send the new invite.

### Controls

| Input | Action | Input | Action |
| --- | --- | --- | --- |
| WASD / Mouse | Move / Look | Shift / Ctrl / Space | Sprint / Crouch / Jump |
| Left click | Attack, repair or recover | Right click | Aim or place |
| R / F | Reload / Flashlight | E | Supply station |
| 1 / 2 | Pick / Wrench | 3 / 4 | CZ P-07 / Shotgun |
| 5 / 6 | Arc Reel / Assault rifle | 7 / 8 / 9 | Boards / Torch / Barricade |
| N | Start wave early as host | Esc / F11 | Menu / Fullscreen |

Adjust look speed, aim sensitivity, and vertical inversion in **Settings**. Rain starts at 15% of its previous volume. Set it to zero to mute rain separately. The clock keeps running while the menu is open.

## About this build

**v0.12.1 · Blackwood Cinema · Windows development build** built in Unreal Engine 5.9. Sessions are temporary. Rain may pass through roofs, and fallen bodies can land differently on each PC. The online experience depends on the host connection and tunnel availability.

Contains horror, gunfire, and flashing light effects. This repository hosts the playable release and documentation. The editable Unreal project and raw assets are excluded.

[Full credits and asset licenses](CREDITS.txt) · [Player guide](PLAY.txt) · [Report a bug](https://github.com/jthy10/stay-lit/issues/new)

When reporting a bug, include your district, wave, and whether you were host, guest, or solo. Keep invitations and private logs out of public issues.
