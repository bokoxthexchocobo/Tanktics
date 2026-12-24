# Tanktics

A native port of **Tanktics** for modern **Windows**, with a fully featured **Android mobile port**, built in C++ and SDL3.

Build tanks from interchangeable parts, command them with a flying magnet, and put sheep to work. This project preserves the original game's art, sound, missions, and unusual mechanics while bringing it to modern PCs and phones.

Tanktics is fully playable from start to finish on Windows and Android. Ongoing updates focus on bug fixes and quality-of-life improvements.

## Download

**Windows:** [Download Tanktics-Windows-v0.2-hf3.zip](https://github.com/bokoxthexchocobo/Tanktics/releases/tag/v0.2-hf3), extract the entire ZIP into a writable folder, and open **Tanktics.exe**. Includes the compiled Windows runtime, all 40 prepared levels, tank templates, audio/outcomes, original `.avi` FMVs, and high-score seed; no building or separate download is needed. Missing optional soundtrack WAVs or unsupported legacy `.avi` codecs are skipped gracefully. Requires 64-bit Windows 10 or 11.

**Android:** [Download Tanktics-To-Go.apk](https://github.com/MikuruSaori/Tanktics/releases/download/release-v0.6.0/Tanktics-To-Go.apk) on your phone, open it and follow Android’s installation prompts. The APK includes all game data, movies and music. Requires Android 9 or newer and a 64-bit ARM device.

**Experimental co-op** supports campaign play on Windows and Android, with split-screen on Windows. See the [release notes](https://github.com/MikuruSaori/Tanktics/releases/tag/release-v0.6.0) for controls and setup.

On mobile, **Controls > Help** is available from the main and pause menus.

## What's New in v0.2 / v0.2-hf1

- **Smart Tanks Spawn & Base-Attack Fix** — Fixed an issue where enemy reinforcement tanks spawned on shared drop pads could get walled in by promoted `C->D` neighbor footprints, stall at spawn, and get squished by subsequent waves. Enemy tanks now preserve start-neighborhood clearance, wait for moving same-owner peers, and fall back to the native navigation grid if Smart planning fails to find a route.
- **Custom Arsenal** — Added 4 new guns, 4 new tank parts, and 4 new powerup items under **Options > New Stuff > Custom Arsenal** (enabled by default).
- **Graceful Missing-Movie Handling (`v0.2-hf1`)** — `playStartup()` now skips missing optional startup `.mp4` clips instead of failing with `Open supplied movie (0x80070003)`.
- **Pause Menu & Packaging Fixes** — Fixed the `New Stuff` pause-menu Back button hit-test, added C++20 build support, and hardened the Windows launcher, ZIP packager, and runtime/audio/simulation bounds checks.

## Building from Source

See the **[build guide](docs/BUILD.md)** for original game data, CD/ISO instructions, and developer builds. Once `game/data/tankdata.bin`, `game/data/hstable`, and `game/tanktics.exe` are in place, you can install dependencies, compile, self-test, and package a single Windows release ZIP with:

```powershell
.\scripts\build-release.ps1 -Version 0.2-hf3 -InstallDeps
```

## Source code

Source for this release:

| Platform | Source |
| --- | --- |
| Windows | [main](https://github.com/bokoxthexchocobo/Tanktics/tree/main) |
| Android | [Tanktics](https://github.com/MikuruSaori/Tanktics/tree/android-release-v0.6.0) |

For the source layout and developer references, see the [project map](docs/PROJECT-MAP.md).

## Optional modernizations

Open **Options > New Stuff** from the main menu, or **New Stuff** while paused. These settings apply to PC and Android and are saved between sessions.

- **Hovered Part Highlight** - Adds a pickup glow so loose parts and powerups are easier to spot
- **Smooth Motion** - Adds 60 FPS movement interpolation over the original roughly 20 FPS
- **Skyboxes** - Replaces the original game’s black void beyond the map edges with themed skies
- **Camera Zoom** - Lets you zoom out for a wider battlefield view<br>
  **Mouse:** scroll wheel · **Mobile:** pinch
- **Tanks Push Parts** - Lets tanks push loose parts and powerups aside to reduce navigation blockages
- **Group Selection** - Selects multiple tanks with a drag box for easier group commands<br>
  **Mouse/keyboard:** Shift + left-drag · **Mobile:** long-press and drag
- **Smart Tanks** - Improves route planning, bottleneck waiting, and enemy patrol retaliation
- **Live Menu Backdrop** - Shows roaming tanks and battles across the first two levels of each era behind the menus; turn it off for the original black background
- **Thunderstorms** - Adds occasional rain, thunder and lightning, with changing skies and water dripping from tanks
- **Custom Arsenal** - Adds new guns, tank parts, and items (enabled by default; toggleable in **New Stuff**):
  - **Guns:**
    - *Sheep-apult* — Detaches the target tank's top component upward on hit so your magnet can steal it
    - *Tesla Arc Coil* — Scrambles the target's steering/targeting and chains shock to up to 2 nearby enemy tanks
    - *Magnet Repulsor Cannon* — Pushes hit tanks backward with a strong horizontal knockback impulse
    - *Sticky Tar Lobber* — Applies a 150-tick movement/weapon slow debuff on hit
  - **Tank Parts:**
    - *Hover-Skirt Tracks* — Immune to quicksand sinking and damage
    - *Overdrive Twin-Turbine Engine* — High power output (`+12`) to carry heavier weapons, at the cost of `+50%` damage taken while moving
    - *Reactive Shield Cap* — Absorbs the first heavy hit (`>= 15` damage) with a 200-tick recharge cooldown
    - *Scrap-Magnet Radar* — Automatically pulls nearby loose parts and powerups toward the tank
  - **Items:**
    - *Part Duplicator Crate* — Restores/clones the target tank's top part state
    - *Turbo Sheep Snack* — Boosts live Part-o-matic factories
    - *EMP / Scramble Beacon* — Temporarily stuns nearby enemy tanks (`requestTankRecovery`)
    - *Emergency Air-Drop Repair Kit* — Repairs all friendly tanks within radius at once

All are enabled by default except **Thunderstorms**.

## Report a problem

Please include the platform, mission, what you did, and what went wrong. Include the build version if available. A screenshot or short recording helps with visual problems.

This is an independent project, not an official Tanktics release. **The Windows ZIP and Android APK are self-contained. Setup and source builds require your own original game files.** Original assets are kept out of the source-code repository.
