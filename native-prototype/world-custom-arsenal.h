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

// Find the nearest non-transparent color index (1..255) in an RGBA32 palette.
inline uint8_t nearestPaletteColor(const std::vector<uint32_t>& palette, int r, int g, int b) {
    if (palette.size() < 2) {
        return 1;
    }
    r = std::clamp(r, 0, 255);
    g = std::clamp(g, 0, 255);
    b = std::clamp(b, 0, 255);
    uint8_t best = 1;
    int bestDist = 0x7fffffff;
    const size_t limit = std::min<size_t>(palette.size(), 256);
    for (size_t i = 1; i < limit; ++i) {
        const uint32_t c = palette[i];
        const int pr = int(c & 0xffu);
        const int pg = int((c >> 8) & 0xffu);
        const int pb = int((c >> 16) & 0xffu);
        const int dr = pr - r, dg = pg - g, db = pb - b;
        const int dist = dr * dr + dg * dg + db * db;
        if (dist < bestDist) {
            bestDist = dist;
            best = static_cast<uint8_t>(i);
        }
    }
    return best;
}

// Palette-remap a cloned PartMesh in RGB space so custom parts/guns are visually
// distinct and cleanly shaded without hitting unrelated/corrupted palette rows.
inline int cloneRecoloredMesh(
    PartMeshes& meshes,
    int sourceMeshIndex,
    const std::vector<uint32_t>& palette,
    float rMul, float gMul, float bMul,
    float rAdd = 0.f, float gAdd = 0.f, float bAdd = 0.f) {
    if (sourceMeshIndex < 0 || static_cast<size_t>(sourceMeshIndex) >= meshes.parts.size()) {
        return sourceMeshIndex;
    }
    PartMesh copy = meshes.parts[static_cast<size_t>(sourceMeshIndex)];
    for (auto& face : copy.faces) {
        if (face.color > 0 && static_cast<size_t>(face.color) < palette.size()) {
            const uint32_t c = palette[face.color];
            const int nr = int(std::lround(float(c & 0xffu) * rMul + rAdd));
            const int ng = int(std::lround(float((c >> 8) & 0xffu) * gMul + gAdd));
            const int nb = int(std::lround(float((c >> 16) & 0xffu) * bMul + bAdd));
            face.color = nearestPaletteColor(palette, nr, ng, nb);
        }
    }
    const int nextIndex = static_cast<int>(meshes.parts.size());
    meshes.parts.push_back(std::move(copy));
    return nextIndex;
}

// Generate 4 crisp 24x24 10-frame animated 2D sprites for Custom Arsenal powerup
// items (10=Part Duplicator, 11=Turbo Sheep Snack, 12=EMP Beacon, 13=AoE Repair).
template <typename SpriteVecT>
inline void buildCustomPowerupSprites(
    const std::vector<uint32_t>& palette,
    SpriteVecT& sceneSprites,
    SpriteVecT& componentSprites,
    std::array<std::vector<int>, 4>& outSceneIndices) {
    if (!outSceneIndices[0].empty() || palette.size() < 2) {
        return;
    }
    const uint8_t outline   = nearestPaletteColor(palette, 20, 20, 24);
    const uint8_t gold      = nearestPaletteColor(palette, 245, 195, 45);
    const uint8_t bronze    = nearestPaletteColor(palette, 155, 100, 25);
    const uint8_t lime      = nearestPaletteColor(palette, 80, 235, 70);
    const uint8_t yellow    = nearestPaletteColor(palette, 250, 245, 95);
    const uint8_t cyan      = nearestPaletteColor(palette, 45, 225, 255);
    const uint8_t deepBlue  = nearestPaletteColor(palette, 25, 95, 210);
    const uint8_t emerald   = nearestPaletteColor(palette, 30, 170, 75);
    const uint8_t white     = nearestPaletteColor(palette, 245, 250, 255);

    constexpr int W = 24, H = 24, Frames = 10;
    for (int kind = 0; kind < 4; ++kind) {
        outSceneIndices[kind].clear();
        for (int f = 0; f < Frames; ++f) {
            const int bob = (f < 5) ? (f / 2) : ((9 - f) / 2);
            const bool pulse = (f % 4) < 2;
            std::vector<uint8_t> px(W * H, 0), cov(W * H, 0);
            auto put = [&](int x, int y, uint8_t col) {
                const int yy = y + bob - 1;
                if (x >= 0 && x < W && yy >= 0 && yy < H) {
                    px[size_t(yy) * W + x] = col;
                    cov[size_t(yy) * W + x] = 1;
                }
            };
            if (kind == 0) {
                // ItemPartDuplicator: Golden Crate with '+' emblem
                for (int y = 5; y <= 18; ++y) for (int x = 5; x <= 18; ++x) {
                    const bool edge = (x == 5 || x == 18 || y == 5 || y == 18);
                    const bool rim  = (x == 6 || x == 17 || y == 6 || y == 17);
                    put(x, y, edge ? outline : rim ? bronze : (pulse ? gold : bronze));
                }
                for (int d = -3; d <= 3; ++d) { put(12 + d, 12, white); put(12, 12 + d, white); }
            } else if (kind == 1) {
                // ItemTurboSheepSnack: Lime-Green Turbo Bolt badge
                for (int y = 4; y <= 19; ++y) for (int x = 4; x <= 19; ++x) {
                    const int dx = x - 12, dy = y - 12;
                    if (dx * dx + dy * dy <= 56) put(x, y, dx * dx + dy * dy >= 42 ? outline : lime);
                }
                for (int y = 7; y <= 16; ++y) {
                    const int cx = (y < 12) ? (14 - (y - 7) / 2) : (10 + (16 - y) / 2);
                    put(cx, y, pulse ? yellow : white);
                    put(cx + 1, y, pulse ? yellow : white);
                }
            } else if (kind == 2) {
                // ItemEmpBeacon: Electric-Cyan EMP Ring
                for (int y = 4; y <= 19; ++y) for (int x = 4; x <= 19; ++x) {
                    const int d2 = (x - 12) * (x - 12) + (y - 12) * (y - 12);
                    if (d2 <= 60 && d2 >= 24) put(x, y, d2 >= 46 ? outline : (pulse ? cyan : deepBlue));
                    else if (d2 <= 10) put(x, y, pulse ? white : cyan);
                }
            } else {
                // ItemAoeRepairKit: Emerald & White Medkit Cross
                for (int y = 5; y <= 18; ++y) for (int x = 5; x <= 18; ++x) {
                    const bool edge = (x == 5 || x == 18 || y == 5 || y == 18);
                    put(x, y, edge ? outline : emerald);
                }
                for (int y = 8; y <= 15; ++y) for (int x = 10; x <= 13; ++x) put(x, y, pulse ? white : lime);
                for (int y = 10; y <= 13; ++y) for (int x = 8; x <= 15; ++x) put(x, y, pulse ? white : lime);
            }
            const int idx = static_cast<int>(sceneSprites.size());
            sceneSprites.push_back({W, H, px, cov});
            if (componentSprites.size() < sceneSprites.size()) {
                componentSprites.resize(sceneSprites.size(), {1, 1, {0}, {0}});
            }
            componentSprites[size_t(idx)] = {W, H, std::move(px), std::move(cov)};
            outSceneIndices[kind].push_back(idx);
        }
    }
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
