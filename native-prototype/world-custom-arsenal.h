#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

// Optional "New Stuff -> Custom Arsenal" expansion:
// Synthesizes 4 new guns, 4 new tank parts, and 4 new powerup items by
// cloning/recoloring existing decoded meshes & sprites at load time.
namespace CustomArsenal {

// Custom Weapon variants (kind == 2, variants 76..79; original weapons occupy 0..70).
inline constexpr int WeaponSheepapult     = 76;
inline constexpr int WeaponTeslaCoil      = 77;
inline constexpr int WeaponRepulsorCannon = 78;
inline constexpr int WeaponTarLobber      = 79;

// Custom Tank Part variants (unused slots in original catalogs).
inline constexpr int TrackHoverSkirt      = 24; // kind == 0 (index 24 in 25-entry DriveData::tracks)
inline constexpr int EngineOverdrive      = 12; // kind == 1 (index 12 in 14-entry DriveData::engines)
inline constexpr int EngineReactiveShield = 13; // kind == 1 (index 13 in 14-entry DriveData::engines)
inline constexpr int ModuleScrapMagnet    = 14; // kind == 1 (auxiliary scrap-magnet module; kind==3 is reserved for faction owner 0..3)

// Custom Powerup Item subtypes (entityType == 20, subtypes 10..13; original subtypes 0..9).
inline constexpr int ItemPartDuplicator   = 10;
inline constexpr int ItemTurboSheepSnack  = 11;
inline constexpr int ItemEmpBeacon        = 12;
inline constexpr int ItemAoeRepairKit     = 13;

inline bool isCustomWeapon(int variant) {
    return variant >= WeaponSheepapult && variant <= WeaponTarLobber;
}

inline bool isCustomItem(int subtype) {
    return subtype >= ItemPartDuplicator && subtype <= ItemAoeRepairKit;
}

// Map Custom Arsenal powerup subtypes (10..13) to clean, non-corrupted base
// powerup artwork slots (0=Gear, 4=Bolt, 8=Star, 5=Cross) instead of unused
// placeholder slices 10..11 in shared-powerup-art.bin.
inline int basePowerupArtworkSlot(int subtype) {
    switch (subtype) {
        case ItemPartDuplicator:  return 0; // Gear icon
        case ItemTurboSheepSnack: return 4; // Speed bolt icon
        case ItemEmpBeacon:       return 8; // Star/EMP icon
        case ItemAoeRepairKit:    return 5; // Cross/Repair icon
        default:                  return subtype;
    }
}

// Per-piece runtime state for custom part cooldowns and tar slow debuffs.
struct PieceExtension {
    int reactiveCooldown = 0; // Ticks remaining until Reactive Shield Cap recharges
    int tarSlowTicks = 0;     // Ticks remaining for Sticky Tar slow debuff
};

// Palette-shift a cloned PartMesh so custom parts/guns are visually distinct
// from their base meshes without requiring external asset files.
inline int cloneTintedMesh(PartMeshes& meshes, int sourceMeshIndex, int colorShift) {
    if (sourceMeshIndex < 0 || static_cast<size_t>(sourceMeshIndex) >= meshes.parts.size()) {
        return sourceMeshIndex;
    }
    PartMesh copy = meshes.parts[static_cast<size_t>(sourceMeshIndex)];
    for (auto& face : copy.faces) {
        if (face.color > 0) {
            face.color = static_cast<uint8_t>((int(face.color) + colorShift) & 255);
            if (face.color == 0) {
                face.color = 1;
            }
        }
    }
    const int nextIndex = static_cast<int>(meshes.parts.size());
    meshes.parts.push_back(std::move(copy));
    return nextIndex;
}

// Map custom weapon variants to an existing base projectile recipe so they
// reuse the engine's projectile pool, physics, and rendering cleanly.
inline int baseWeaponTemplateFor(int customWeapon) {
    switch (customWeapon) {
        case WeaponSheepapult:     return 2;  // Arcing catapult lob
        case WeaponTeslaCoil:      return 64; // Energy discharge bolt
        case WeaponRepulsorCannon: return 16; // Kinetic cannon pulse
        case WeaponTarLobber:      return 3;  // Lobbed viscous splash
        default:                   return -1;
    }
}

// Compute extra engine power bonus from custom parts in a tank stack.
template <typename ComponentsT>
inline int extraEnginePower(const ComponentsT& c, int group) {
    if (group < 0 || static_cast<size_t>(group) >= c.stacks.size()) {
        return 0;
    }
    int bonus = 0;
    for (int id : c.stacks[static_cast<size_t>(group)]) {
        if (id < 0 || static_cast<size_t>(id) >= c.pieces.size()) {
            continue;
        }
        const auto& p = c.pieces[static_cast<size_t>(id)];
        if (p.active && p.kind == 1 && p.variant == EngineOverdrive) {
            bonus += 6;
        }
    }
    return bonus;
}

// Check if a tank stack has Hover-Skirt Tracks (amphibious / quicksand-immune).
template <typename ComponentsT>
inline bool hasHoverSkirt(const ComponentsT& c, int group) {
    if (group < 0 || static_cast<size_t>(group) >= c.stacks.size()) {
        return false;
    }
    for (int id : c.stacks[static_cast<size_t>(group)]) {
        if (id < 0 || static_cast<size_t>(id) >= c.pieces.size()) {
            continue;
        }
        const auto& p = c.pieces[static_cast<size_t>(id)];
        if (p.active && p.kind == 0 && p.variant == TrackHoverSkirt) {
            return true;
        }
    }
    return false;
}

// Check if a tank stack has an Overdrive Twin-Turbine Engine.
template <typename ComponentsT>
inline bool hasOverdriveEngine(const ComponentsT& c, int group) {
    if (group < 0 || static_cast<size_t>(group) >= c.stacks.size()) {
        return false;
    }
    for (int id : c.stacks[static_cast<size_t>(group)]) {
        if (id < 0 || static_cast<size_t>(id) >= c.pieces.size()) {
            continue;
        }
        const auto& p = c.pieces[static_cast<size_t>(id)];
        if (p.active && p.kind == 1 && p.variant == EngineOverdrive) {
            return true;
        }
    }
    return false;
}

// Check if a tank stack has a Scrap-Magnet module.
template <typename ComponentsT>
inline bool hasScrapMagnetRadar(const ComponentsT& c, int group) {
    if (group < 0 || static_cast<size_t>(group) >= c.stacks.size()) {
        return false;
    }
    for (int id : c.stacks[static_cast<size_t>(group)]) {
        if (id < 0 || static_cast<size_t>(id) >= c.pieces.size()) {
            continue;
        }
        const auto& p = c.pieces[static_cast<size_t>(id)];
        if (p.active && p.kind == 1 && p.variant == ModuleScrapMagnet) {
            return true;
        }
    }
    return false;
}

} // namespace CustomArsenal
