# Tanktics

<p align="center">
  <strong>A native C++17 / SDL3 port of <em>Tanktics</em> for modern Windows and Android.</strong><br>
  Build tanks from interchangeable parts, command them with a flying magnet, and put sheep to work.
</p>

<p align="center">
  <a href="https://github.com/bokoxthexchocobo/Tanktics/releases/tag/v0.5">
    <img src="https://img.shields.io/badge/Windows%20Release-v0.5-blue?style=for-the-badge" alt="Windows Release v0.5">
  </a>
  <a href="https://github.com/MikuruSaori/Tanktics/releases/tag/release-v0.6.0">
    <img src="https://img.shields.io/badge/Android%20APK-v0.6.0-green?style=for-the-badge" alt="Android Release">
  </a>
</p>

---

**Tanktics** is fully playable from start to finish on Windows and Android, preserving the original game's art, sound, missions, FMVs, and CD soundtrack while adding modern quality-of-life improvements, smarter tank AI, and the **Custom Arsenal**.

## Download & Play

- **Windows (Self-Contained):** Download **[Tanktics-Windows-v0.5.zip](https://github.com/bokoxthexchocobo/Tanktics/releases/tag/v0.5)**, extract the entire ZIP into a writable folder, and launch **`Tanktics.exe`**.
  - Includes the compiled Windows runtime, all 40 prepared levels, tank templates, enhanced H.264 `.mp4` intro/cutscene FMVs, full CD soundtrack (`track02.wav`–`track12.wav`), outcome audio, and high-score seed.
  - Requires **64-bit Windows 10 or 11**. No extra downloads or setup needed.
- **Android:** Download **[Tanktics-To-Go.apk](https://github.com/MikuruSaori/Tanktics/releases/download/release-v0.6.0/Tanktics-To-Go.apk)** on your device and follow Android's installation prompts. Requires **Android 9+** and a 64-bit ARM device.
- **Experimental Co-op:** Supports campaign play on Windows and Android, including split-screen on Windows. See the [upstream release notes](https://github.com/MikuruSaori/Tanktics/releases/tag/release-v0.6.0) for controls and setup.

---

## What's New in v0.5

- **Custom Arsenal Factory Bonus Drops & 3D Isometric Artwork:**
  - Every 3rd Part-o-matic production cycle on a player factory dispenses a random **Custom Arsenal** gun, tank part, or item onto the drop pad alongside normal production (when **Options > New Stuff > Custom Arsenal** is enabled).
  - **True 3D Spinning Item Models:** All 4 new powerups are rendered as 10-frame spinning 3D isometric models through Tanktics's own shaded polygon rasterizer (`rasterPartMeshGeometry`) so they match the original game's pre-rendered 3D theme.
  - **3D Custom Gun & Part Attachments:** Each custom gun and tank part features distinct 3D geometry attachments on top of the base Tanktics part silhouette.
- **Full FMVs & CD Soundtrack Included:** Packaged with the enhanced H.264 `.mp4` startup/cutscene FMVs and full CD audio tracks (`track02.wav`–`track12.wav`) so intro movies and music start up cleanly out of the box.
- **Smart Tanks v2:**
  - **All-Tank Return Fire:** Idle armed tanks (both player and non-patrol enemy tanks) automatically retaliate when hit instead of sitting idle under fire.
  - **Smart Target Prioritization:** Automatic acquisition scores in-range enemy tanks to focus armed threats and wounded targets while keeping distance dominant.
  - **Multi-Attempt Anti-Stuck & Congestion Rerouting:** Smart Tanks can recover from stalled waypoints up to 3 times per route and automatically re-plan around persistent peer traffic jams instead of failing the route.
- **Stability & Gameplay Fixes (`v0.3-hf1` – `v0.5`):**
  - Fixed custom powerup sprite/artwork bounds (`array::at` and `Runtime powerup graphic constructor unavailable`), native item drop activation routing (`respondNativePowerupTank`), custom weapon firing batch/class routing (`76–79`), and Scrap-Magnet faction-ownership compatibility (`ModuleScrapMagnet`).
  - Fixed `Unbound native face lighting identity` when spawning Custom Arsenal 3D parts under native lighting, preserved Shield chrome compatibility on custom meshes, cached styled `PartMesh` instances, clamped `ItemPartDuplicator` map-edge spawn coordinates, fixed `WeaponTarLobber` full-tank slowing and `ModuleScrapMagnet` native-body safety, and wired `smartTanksEnabled` into the main loop.
  - Fixed Custom Arsenal 3D item rendering (`10–13`) in the live native world renderer (`renderNativeWorldObjectPixels`), aligning `custom.model` with `basePowerupArtworkSlot`, cloning/caching matching `PartMesh` models when falling back (`Invalid runtime body mesh`), and blitting the 10-frame spinning 3D item sprites directly.
  - Fixed **Part Duplicator Crate** (`ItemPartDuplicator`) skipping duplication on normal tanks whose top component is a Radar (`kind == 3`), selecting the topmost functional Weapon/Engine/Tracks part instead and adding sound + sidebar feedback.
  - Fixed Custom Arsenal item sprite screen-alignment (`+48, +36` double surface offset in `renderNativeWorldObjectPixels`) so all 4 custom items render centered on their true world/magnet pickup hitbox instead of requiring edge-only pickup.
  - Fixed **Sheep-apult** (`WeaponSheepapult`) detaching a target tank's top component cleanly through `nativeComponentRemoval` and `publishNativeIndependentPhysicalViews` in native mode instead of leaving a stale parented actor link.
  - Prevented live gameplay `polygon face prefix/cuts` crashes in `prepareNativeGraphicObjects` (`normalRedraw == true`) by logging detailed sub-stage diagnostics (`pf-meta`/`pf-prep`/`pf-mat`/`pf-tri`/`pf-quad`) and skipping only the single unresolved graphic instead of aborting the level.
  - Added crane/magnet HUD hover descriptions (`HoverIdentity`) for all 12 Custom Arsenal guns, tank parts, and items, moving custom items to disjoint subtypes (`12–15`) and tracking custom-part provenance (`isCustomPart`) so original `DEMOTION`, `CURE-ALL`, `HOVER BASE`, and `OMNIGEN ENGINE` labels and `DriveData` defaults remain untouched.
  - Fixed `Unresolved native component actor visit ... stage=class` crashes during enemy/player combat in Medieval, Industrial, and Future eras by selecting era-mounted weapon templates (`activeModelBankEra`), stripping unmounted `Clock::Model` mesh-swap flags from custom weapon definitions, and queuing native projectile on-hit effects (`pendingCustomWeaponHits`) for **Sheep-apult**, **Tesla Coil**, **Repulsor Cannon**, and **Tar Lobber**.

<details>
<summary>Previous Releases (v0.2 – v0.2-hf3)</summary>

- **Smart Tanks Spawn & Base-Attack Fix (`v0.2`):** Preserved start-neighborhood clearance on shared drop pads, added moving same-owner peer waiting, and added native-grid fallback so enemy reinforcement waves no longer stall at spawn.
- **Custom Arsenal (`v0.2`):** Added 4 new guns, 4 new tank parts, and 4 new powerup items under **Options > New Stuff > Custom Arsenal**.
- **Hotfixes (`v0.2-hf1` – `v0.2-hf3`):** Added graceful missing-movie skipping, fixed the `New Stuff` pause-menu Back button hit-test, and hardened the Windows launcher, ZIP packager, and bounds checks.

</details>

---

## Custom Arsenal

Enabled by default and toggleable under **Options > New Stuff > Custom Arsenal** (also accessible from the pause menu).

| Category | Item | Icon / Model | Effect |
| --- | --- | :---: | --- |
| **Guns** | **Sheep-apult** | <img src="docs/images/arsenal/weapon_sheepapult.png" width="72" alt="Sheep-apult"><br><sub>Golden-wood catapult cradle</sub> | Detaches the target tank's top component upward on hit so your magnet can steal it |
| | **Tesla Arc Coil** | <img src="docs/images/arsenal/weapon_tesla_coil.png" width="72" alt="Tesla Arc Coil"><br><sub>Electric-cyan spire & rings</sub> | Scrambles the target's steering/targeting and chains shock to up to 2 nearby enemy tanks |
| | **Magnet Repulsor Cannon** | <img src="docs/images/arsenal/weapon_repulsor.png" width="72" alt="Magnet Repulsor Cannon"><br><sub>Flared magenta barrel</sub> | Pushes hit tanks backward with a strong horizontal knockback impulse |
| | **Sticky Tar Lobber** | <img src="docs/images/arsenal/weapon_tar_lobber.png" width="72" alt="Sticky Tar Lobber"><br><sub>Dark purple tar drum</sub> | Applies a 150-tick movement and weapon slow debuff on hit |
| **Tank Parts** | **Hover-Skirt Tracks** | <img src="docs/images/arsenal/part_hover_skirt.png" width="56" alt="Hover-Skirt Tracks"><br><sub>Teal hover-skirt pods</sub> | Amphibious and immune to quicksand sinking and quicksand damage |
| | **Overdrive Twin-Turbine** | <img src="docs/images/arsenal/part_overdrive.png" width="48" alt="Overdrive Twin-Turbine"><br><sub>Dual orange exhausts</sub> | High power output (`+12`) to carry heavier weapons, at the cost of `+50%` damage taken while moving |
| | **Reactive Shield Cap** | <img src="docs/images/arsenal/part_reactive_shield.png" width="48" alt="Reactive Shield Cap"><br><sub>Cyan-blue armor cap</sub> | Absorbs the first heavy hit (`>= 15` damage) with a 200-tick recharge cooldown |
| | **Scrap-Magnet Module** | <img src="docs/images/arsenal/part_scrap_magnet.png" width="48" alt="Scrap-Magnet Module"><br><sub>Red & silver U-magnet</sub> | Automatically pulls nearby loose parts and powerups toward the tank |
| **Items** | **Part Duplicator Crate** | <img src="docs/images/arsenal/item_part_duplicator.png" width="42" alt="Part Duplicator Crate"><br><sub>Spinning golden crate</sub> | Restores the target tank's top part and spawns a fresh clone beside the tank |
| | **Turbo Sheep Snack** | <img src="docs/images/arsenal/item_turbo_sheep_snack.png" width="42" alt="Turbo Sheep Snack"><br><sub>Spinning lime/gold prism</sub> | Boosts live player Part-o-matic factories and advances production |
| | **EMP / Scramble Beacon** | <img src="docs/images/arsenal/item_emp_beacon.png" width="42" alt="EMP Beacon"><br><sub>Spinning cyan crystal</sub> | Stuns nearby **enemy** tanks within `10.0` units |
| | **Emergency Air-Drop Repair Kit** | <img src="docs/images/arsenal/item_aoe_repair_kit.png" width="42" alt="AoE Repair Kit"><br><sub>Spinning emerald cross</sub> | Repairs all **friendly** tanks within `9.0` units at once |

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
.\scripts\build-release.ps1 -Version 0.5 -InstallDeps
```

| Platform | Source |
| --- | --- |
| Windows | [main](https://github.com/bokoxthexchocobo/Tanktics/tree/main) |
| Android | [Tanktics (android-release-v0.6.0)](https://github.com/MikuruSaori/Tanktics/tree/android-release-v0.6.0) |

---

*This is an independent community port, not an official Tanktics release. The Windows ZIP and Android APK are self-contained; building from source requires your own original game files.*
