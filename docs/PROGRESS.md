# Tanktics Version 0.5

This release improves rendering and frame pacing on Windows and Android, smooths Android crane/cargo presentation while panning, and fixes Smart Tanks patrol departure in Stone Age 5. Further frame-rate optimizations are active.

The public Android build has no FPS counter. Game data, simulation speed and existing saves/settings remain compatible. See the README for downloads and update instructions.

---

## 2026-12-28 — Custom Arsenal crane/magnet hover descriptions and multi-era combat crash fix

- **Delivery state:** Implemented and tested in repository source (`native-prototype/world-custom-arsenal.h`, `native-prototype/world-command-markers.h`, `native-prototype/world-scene-powerups.h`, `native-prototype/world-source-combat.h`, `native-prototype/world-source-mission.h`, `native-prototype/world-level.h`); awaiting user approval to commit/push for Windows PC sync/rebuild.
- **Playable levels & normal player actions:**
  - Any campaign/training level with **Options > New Stuff > Custom Arsenal** enabled (`L:0` Stone Age 1, `L:6` Medieval 1, `L:12` Industrial 1, `L:18` Future 1):
    1. Hovering the bird/crane with the magnet over any loose Custom Arsenal item, weapon, or tank part for the standard 40-tick `HoverIdentity` dwell now displays its uppercase HUD description above the timer at `(hoverLeft, 420)` within the 4:3 (`640x480`, sidebar open) HUD width budget (`<= 449px`). Custom items moved from subtypes `10..13` to disjoint subtypes `12..15` and custom parts carry runtime `isCustomPart` provenance (preserved across `ItemPartDuplicator`), leaving original `DEMOTION` (`10`), `CURE-ALL` (`11`), `HOVER BASE` (`24`), and `OMNIGEN ENGINE` (`12`) hover names and disabled-mode `DriveData` defaults untouched.
    2. Entering enemy/player combat with Custom Arsenal weapons (`WeaponSheepapult`, `WeaponTeslaCoil`, `WeaponRepulsorCannon`, `WeaponTarLobber`) attached across Medieval (`L:6`), Industrial (`L:12`), and Future (`L:18`) levels no longer aborts with `Unresolved native component actor visit ... stage=class`. Custom weapons now resolve era-mounted templates (`activeModelBankEra`), strip unmounted `Clock::Model` (`2u | 4u`) firing-animation flags so custom 3D weapon meshes are retained without unmounted bank refusals, and flush native projectile on-hit effects (`pendingCustomWeaponHits` -> `applyCustomArsenalWeaponHit`) after `actors.visit(...)`.
- **Checks actually run (headless SDL3 Linux verification against `v0.4-hf2` world assets):**
  - `16 / 16` live crane/magnet 41-tick hover dwell + `GameplayHud::textWidth` checks in `L:0` (all 12 Custom Arsenal weapons, tank parts, and items `357px–449px`, plus unmodified original `DEMOTION`, `CURE-ALL`, `HOVER BASE`, and `OMNIGEN ENGINE`).
  - `32 / 32` live 4-era combat, return-fire, `32768` slow-performance, software 3D world render (`renderNativeWorldObjectPixels`), and lethal-damage destruction scenarios (`8` attachable Custom Arsenal weapons/parts x `4` eras `L:0`, `L:6`, `L:12`, `L:18`) with zero exceptions and verified `friendlyShotTicks > 0` for every custom weapon in every era.

