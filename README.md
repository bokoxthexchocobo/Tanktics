# Tanktics

<p align="center">
  <strong>A native C++17 / SDL3 port of <em>Tanktics</em> for modern Windows and Android.</strong><br>
  Build tanks from interchangeable parts, command them with a flying magnet, and put sheep to work.
</p>

<p align="center">
  <a href="https://github.com/bokoxthexchocobo/Tanktics/releases/tag/v0.3">
    <img src="https://img.shields.io/badge/Windows%20Release-v0.3-blue?style=for-the-badge" alt="Windows Release v0.3">
  </a>
  <a href="https://github.com/MikuruSaori/Tanktics/releases/tag/release-v0.6.0">
    <img src="https://img.shields.io/badge/Android%20APK-v0.6.0-green?style=for-the-badge" alt="Android Release">
  </a>
</p>

---

**Tanktics** is fully playable from start to finish on Windows and Android, preserving the original game's art, sound, missions, FMVs, and CD soundtrack while adding modern quality-of-life improvements, smarter tank AI, and the **Custom Arsenal**.

## Download & Play

- **Windows (Self-Contained):** Download **[Tanktics-Windows-v0.3.zip](https://github.com/bokoxthexchocobo/Tanktics/releases/tag/v0.3)**, extract the entire ZIP into a writable folder, and launch **`Tanktics.exe`**.
  - Includes the compiled Windows runtime, all 40 prepared levels, tank templates, enhanced H.264 `.mp4` intro/cutscene FMVs, full CD soundtrack (`track02.wav`–`track12.wav`), outcome audio, and high-score seed.
  - Requires **64-bit Windows 10 or 11**. No extra downloads or setup needed.
- **Android:** Download **[Tanktics-To-Go.apk](https://github.com/MikuruSaori/Tanktics/releases/download/release-v0.6.0/Tanktics-To-Go.apk)** on your device and follow Android's installation prompts. Requires **Android 9+** and a 64-bit ARM device.
- **Experimental Co-op:** Supports campaign play on Windows and Android, including split-screen on Windows. See the [upstream release notes](https://github.com/MikuruSaori/Tanktics/releases/tag/release-v0.6.0) for controls and setup.

---

## What's New in v0.3

- **Custom Arsenal Factory Bonus Drops:** Every 3rd Part-o-matic production cycle on a player factory now dispenses a random **Custom Arsenal** gun, tank part, or powerup item onto the drop pad alongside normal production (when **Options > New Stuff > Custom Arsenal** is enabled).
- **Full FMVs & CD Soundtrack Included:** Packaged with the enhanced H.264 `.mp4` startup/cutscene FMVs and full CD audio tracks (`track02.wav`–`track12.wav`) so intro movies and music start up cleanly out of the box.
- **Smart Tanks v2:**
  - **All-Tank Return Fire:** Idle armed tanks (both player and non-patrol enemy tanks) automatically retaliate when hit instead of sitting idle under fire.
  - **Smart Target Prioritization:** Automatic acquisition scores in-range enemy tanks to focus armed threats and wounded targets while keeping distance dominant.
  - **Multi-Attempt Anti-Stuck & Congestion Rerouting:** Smart Tanks can recover from stalled waypoints up to 3 times per route and automatically re-plan around persistent peer traffic jams instead of failing the route.

<details>
<summary>Previous Releases (v0.2 – v0.2-hf3)</summary>

- **Smart Tanks Spawn & Base-Attack Fix (`v0.2`):** Preserved start-neighborhood clearance on shared drop pads, added moving same-owner peer waiting, and added native-grid fallback so enemy reinforcement waves no longer stall at spawn.
- **Custom Arsenal (`v0.2`):** Added 4 new guns, 4 new tank parts, and 4 new powerup items under **Options > New Stuff > Custom Arsenal**.
- **Hotfixes (`v0.2-hf1` – `v0.2-hf3`):** Added graceful missing-movie skipping, fixed the `New Stuff` pause-menu Back button hit-test, and hardened the Windows launcher, ZIP packager, and bounds checks.

</details>

---

## Custom Arsenal

Enabled by default and toggleable under **Options > New Stuff > Custom Arsenal** (also accessible from the pause menu).

| Category | Item | Effect |
| --- | --- | --- |
| **Guns** | **Sheep-apult** | Detaches the target tank's top component upward on hit so your magnet can steal it |
| | **Tesla Arc Coil** | Scrambles the target's steering/targeting and chains shock to up to 2 nearby enemy tanks |
| | **Magnet Repulsor Cannon** | Pushes hit tanks backward with a strong horizontal knockback impulse |
| | **Sticky Tar Lobber** | Applies a 150-tick movement and weapon slow debuff on hit |
| **Tank Parts** | **Hover-Skirt Tracks** | Immune to quicksand sinking and quicksand damage |
| | **Overdrive Twin-Turbine** | High power output (`+12`) to carry heavier weapons, at the cost of `+50%` damage taken while moving |
| | **Reactive Shield Cap** | Absorbs the first heavy hit (`>= 15` damage) with a 200-tick recharge cooldown |
| | **Scrap-Magnet Radar** | Automatically pulls nearby loose parts and powerups toward the tank |
| **Items** | **Part Duplicator Crate** | Restores/clones the target tank's top part state |
| | **Turbo Sheep Snack** | Boosts live Part-o-matic factories |
| | **EMP / Scramble Beacon** | Temporarily stuns nearby enemy tanks |
| | **Emergency Air-Drop Repair Kit** | Repairs all friendly tanks within radius at once |

---

## Optional Modernizations

Open **Options > New Stuff** from the main menu, or **New Stuff** while paused. All options below are enabled by default except **Thunderstorms**, and settings are saved between sessions.

| Option | Description |
| --- | --- |
| **Hovered Part Highlight** | Adds a pickup glow so loose parts and powerups are easier to spot |
| **Smooth Motion** | 60 FPS movement interpolation over the original ~20 FPS cadence |
| **Skyboxes** | Replaces the black void beyond map edges with themed skies |
| **Camera Zoom** | Zoom out for a wider battlefield view (`Scroll wheel` on PC · `Pinch` on mobile) |
| **Tanks Push Parts** | Lets tanks push loose parts and powerups aside to reduce blockages |
| **Group Selection** | Drag-box multi-tank selection (`Shift + left-drag` on PC · `Long-press + drag` on mobile) |
| **Smart Tanks** | Improved route planning, congestion rerouting, return fire, and target prioritization |
| **Live Menu Backdrop** | Live roaming tanks and battles behind the menus; turn off for the classic black backdrop |
| **Thunderstorms** | Occasional rain, thunder, lightning, shifting skies, and water dripping from tanks |
| **Custom Arsenal** | Enables the 12 new guns, tank parts, items, and Part-o-matic factory bonus drops |

---

## Building from Source

See the **[build guide](docs/BUILD.md)** and **[project map](docs/PROJECT-MAP.md)** for original game data, dependencies, and layout details.

Once your original game files (`game/data/tankdata.bin`, `game/data/hstable`, `game/tanktics.exe`) and media pack are in place, you can install local build dependencies, compile, run self-tests, and package a Windows build with:

```powershell
.\scripts\build-release.ps1 -Version 0.3 -InstallDeps
```

| Platform | Source |
| --- | --- |
| Windows | [main](https://github.com/bokoxthexchocobo/Tanktics/tree/main) |
| Android | [Tanktics (android-release-v0.6.0)](https://github.com/MikuruSaori/Tanktics/tree/android-release-v0.6.0) |

---

## Reporting Issues

Please include your **platform**, **mission**, **build version**, **what you did**, and **what went wrong** (a screenshot or short clip helps).

*This is an independent community port, not an official Tanktics release. The Windows ZIP and Android APK are self-contained; building from source requires your own original game files.*
