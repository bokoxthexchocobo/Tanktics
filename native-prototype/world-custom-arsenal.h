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

// Custom Powerup Item subtypes (entityType == 20, subtypes 12..15; original subtypes occupy 0..11).
inline constexpr int ItemPartDuplicator   = 12;
inline constexpr int ItemTurboSheepSnack  = 13;
inline constexpr int ItemEmpBeacon        = 14;
inline constexpr int ItemAoeRepairKit     = 15;

inline bool isCustomWeapon(int variant) {
    return variant >= WeaponSheepapult && variant <= WeaponTarLobber;
}

inline bool isCustomItem(int subtype) {
    return subtype >= ItemPartDuplicator && subtype <= ItemAoeRepairKit;
}

inline int customItemSlot(int subtype) {
    return isCustomItem(subtype) ? (subtype - ItemPartDuplicator) : -1;
}

// Map Custom Arsenal powerup subtypes (12..15) to clean, non-corrupted base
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

// HUD description shown above the clock when the bird with the magnet hovers over a Custom Arsenal drop.
inline const char* hoverDescription(int entityType, int kind, int variant, bool isCustomPart = false) {
    if (entityType == 20) {
        switch (variant) {
            case ItemPartDuplicator:  return "PART DUPLICATOR (CLONES PART)";
            case ItemTurboSheepSnack: return "TURBO SNACK (BOOSTS PARTO)";
            case ItemEmpBeacon:       return "EMP BEACON (STUNS ENEMIES)";
            case ItemAoeRepairKit:    return "AIR-DROP REPAIR (HEALS ALLIES)";
            default:                  return "";
        }
    }
    if (entityType == 0) {
        if (kind == 2) {
            switch (variant) {
                case WeaponSheepapult:     return "SHEEP-APULT (DETACHES PART)";
                case WeaponTeslaCoil:      return "TESLA ARC COIL (CHAIN SHOCK)";
                case WeaponRepulsorCannon: return "REPULSOR CANNON (KNOCKBACK)";
                case WeaponTarLobber:      return "STICKY TAR LOBBER (SLOWS)";
                default:                   return "";
            }
        }
        if (kind == 0 && variant == TrackHoverSkirt && isCustomPart) {
            return "HOVER-SKIRT (AMPHIBIOUS)";
        }
        if (kind == 1) {
            if (variant == EngineOverdrive && isCustomPart) {
                return "OVERDRIVE TURBINE (+12 POWER)";
            }
            if (variant == EngineReactiveShield) {
                return "REACTIVE SHIELD (BLOCKS HIT)";
            }
            if (variant == ModuleScrapMagnet) {
                return "SCRAP-MAGNET (PULLS ITEMS)";
            }
        }
    }
    return "";
}

// Per-piece runtime state for custom part cooldowns, tar slow debuffs, and custom-drop provenance.
struct PieceExtension {
    int reactiveCooldown = 0;  // Ticks remaining until Reactive Shield Cap recharges
    int tarSlowTicks = 0;      // Ticks remaining for Sticky Tar slow debuff
    bool isCustomPart = false; // True for Custom Arsenal drops (disambiguates Track 24 / Engine 12 from Future templates)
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

// Append an axis-aligned 3D box to a PartMesh with directional shading colors.
inline void addShadedBox(
    PartMesh& mesh,
    double x0, double y0, double z0,
    double x1, double y1, double z1,
    uint8_t topCol, uint8_t frontCol, uint8_t sideCol, uint8_t botCol) {
    const int base = static_cast<int>(mesh.vertices.size());
    mesh.vertices.push_back({x0, y0, z0}); // 0: L B B
    mesh.vertices.push_back({x1, y0, z0}); // 1: R B B
    mesh.vertices.push_back({x1, y1, z0}); // 2: R T B
    mesh.vertices.push_back({x0, y1, z0}); // 3: L T B
    mesh.vertices.push_back({x0, y0, z1}); // 4: L B F
    mesh.vertices.push_back({x1, y0, z1}); // 5: R B F
    mesh.vertices.push_back({x1, y1, z1}); // 6: R T F
    mesh.vertices.push_back({x0, y1, z1}); // 7: L T F
    auto quad = [&](int a, int b, int c, int d, uint8_t col) {
        PartMeshFace f{};
        f.flags = 0;
        f.color = col;
        f.texture = -1;
        f.count = 4;
        f.indices = {base + a, base + b, base + c, base + d};
        mesh.faces.push_back(f);
    };
    quad(3, 2, 6, 7, topCol);   // +Y Top
    quad(0, 4, 5, 1, botCol);   // -Y Bottom
    quad(4, 7, 6, 5, frontCol); // +Z Front
    quad(0, 1, 2, 3, sideCol);  // -Z Back
    quad(1, 5, 6, 2, sideCol);  // +X Right
    quad(0, 3, 7, 4, frontCol); // -X Left
}

// Append a 3D octahedron crystal/beacon to a PartMesh.
inline void addShadedOctahedron(
    PartMesh& mesh,
    double cx, double cy, double cz,
    double rx, double ry, double rz,
    uint8_t hiCol, uint8_t midCol, uint8_t darkCol) {
    const int base = static_cast<int>(mesh.vertices.size());
    mesh.vertices.push_back({cx, cy + ry, cz}); // 0: Top
    mesh.vertices.push_back({cx, cy - ry, cz}); // 1: Bottom
    mesh.vertices.push_back({cx + rx, cy, cz}); // 2: +X
    mesh.vertices.push_back({cx, cy, cz + rz}); // 3: +Z
    mesh.vertices.push_back({cx - rx, cy, cz}); // 4: -X
    mesh.vertices.push_back({cx, cy, cz - rz}); // 5: -Z
    auto tri = [&](int a, int b, int c, uint8_t col) {
        PartMeshFace f{};
        f.flags = 0;
        f.color = col;
        f.texture = -1;
        f.count = 3;
        f.indices = {base + a, base + b, base + c, 0};
        mesh.faces.push_back(f);
    };
    tri(0, 2, 3, hiCol);  tri(0, 3, 4, hiCol);  tri(0, 4, 5, midCol); tri(0, 5, 2, midCol);
    tri(1, 3, 2, midCol); tri(1, 4, 3, darkCol);tri(1, 5, 4, darkCol);tri(1, 2, 5, midCol);
}

// Compute a 16-bit fixed-point outward face normal (magnitude 32767) matching
// NativeMeshShading's winding convention for runtime-added 3D faces.
inline std::array<int16_t, 3> computeFaceNormal16(const PartMesh& mesh, const PartMeshFace& f) {
    if (f.count < 3) {
        return {0, 32767, 0};
    }
    const int i0 = f.indices[0], i1 = f.indices[1], i2 = f.indices[2];
    const int vCount = static_cast<int>(mesh.vertices.size());
    if (i0 < 0 || i1 < 0 || i2 < 0 || i0 >= vCount || i1 >= vCount || i2 >= vCount) {
        return {0, 32767, 0};
    }
    const auto& v0 = mesh.vertices[size_t(i0)];
    const auto& v1 = mesh.vertices[size_t(i1)];
    const auto& v2 = mesh.vertices[size_t(i2)];
    const double e1x = v1.x - v0.x, e1y = v1.y - v0.y, e1z = v1.z - v0.z;
    const double e2x = v2.x - v0.x, e2y = v2.y - v0.y, e2z = v2.z - v0.z;
    // Outward winding for addShadedBox / addShadedOctahedron is (v2 - v0) x (v1 - v0).
    const double nx = e2y * e1z - e2z * e1y;
    const double ny = e2z * e1x - e2x * e1z;
    const double nz = e2x * e1y - e2y * e1x;
    const double len = std::sqrt(nx * nx + ny * ny + nz * nz);
    if (!std::isfinite(len) || len <= 1e-9) {
        return {0, 32767, 0};
    }
    auto quantize = [&](double c) -> int16_t {
        return static_cast<int16_t>(std::clamp(std::lround((c / len) * 32767.0), -32767L, 32767L));
    };
    return {quantize(nx), quantize(ny), quantize(nz)};
}

// Clone a base PartMesh, apply RGB-matched face recoloring, and attach
// distinctive 3D Tanktics-style geometry for each Custom Arsenal gun or part.
// Populates copy.customNormals so nativeLitPartMesh lights both the original
// base faces and all newly appended 3D faces without tripping the 980-model check.
inline int cloneAndStyleCustomPartMesh(
    PartMeshes& meshes,
    int sourceMeshIndex,
    int variant,
    const std::vector<uint32_t>& palette,
    const std::array<std::vector<std::array<int16_t, 3>>, 980>* nativeNormals = nullptr) {
    if (sourceMeshIndex < 0 || static_cast<size_t>(sourceMeshIndex) >= meshes.parts.size()) {
        return sourceMeshIndex;
    }
    PartMesh copy = meshes.parts[static_cast<size_t>(sourceMeshIndex)];
    const size_t baseFaceCount = copy.faces.size();
    if (copy.customNormals.empty() && nativeNormals &&
        copy.model >= 0 && copy.model < 980 &&
        (*nativeNormals)[size_t(copy.model)].size() == baseFaceCount) {
        copy.customNormals = (*nativeNormals)[size_t(copy.model)];
    }
    auto col = [&](int r, int g, int b) { return nearestPaletteColor(palette, r, g, b); };
    switch (variant) {
        case WeaponSheepapult:
            addShadedBox(copy, -0.22, 0.25, -0.18, 0.22, 0.42, 0.28, col(235, 185, 70), col(185, 130, 40), col(130, 85, 25), col(85, 55, 18));
            addShadedBox(copy, -0.16, 0.42, 0.05, 0.16, 0.56, 0.34, col(250, 235, 190), col(210, 190, 140), col(165, 145, 105), col(120, 100, 70));
            break;
        case WeaponTeslaCoil:
            addShadedBox(copy, -0.10, 0.22, -0.10, 0.10, 0.72, 0.10, col(120, 245, 255), col(50, 200, 240), col(30, 135, 195), col(20, 80, 130));
            addShadedBox(copy, -0.24, 0.45, -0.24, 0.24, 0.52, 0.24, col(220, 250, 255), col(70, 215, 255), col(35, 150, 210), col(25, 95, 150));
            break;
        case WeaponRepulsorCannon:
            addShadedBox(copy, -0.22, 0.05, 0.18, 0.22, 0.38, 0.52, col(235, 90, 180), col(185, 55, 135), col(130, 35, 95), col(80, 20, 60));
            break;
        case WeaponTarLobber:
            addShadedBox(copy, -0.20, 0.18, -0.20, 0.20, 0.48, 0.25, col(145, 95, 205), col(95, 55, 145), col(65, 35, 105), col(40, 20, 65));
            break;
        case TrackHoverSkirt:
            addShadedBox(copy, -0.52, -0.12, -0.45, -0.36, 0.06, 0.45, col(80, 225, 205), col(45, 175, 160), col(30, 125, 115), col(20, 80, 75));
            addShadedBox(copy,  0.36, -0.12, -0.45,  0.52, 0.06, 0.45, col(80, 225, 205), col(45, 175, 160), col(30, 125, 115), col(20, 80, 75));
            break;
        case EngineOverdrive:
            addShadedBox(copy, -0.34, 0.18, -0.28, -0.18, 0.54, -0.12, col(255, 150, 50), col(215, 95, 30), col(155, 60, 20), col(95, 35, 15));
            addShadedBox(copy,  0.18, 0.18, -0.28,  0.34, 0.54, -0.12, col(255, 150, 50), col(215, 95, 30), col(155, 60, 20), col(95, 35, 15));
            break;
        case EngineReactiveShield:
            addShadedBox(copy, -0.32, 0.24, -0.32, 0.32, 0.38, 0.32, col(110, 205, 255), col(60, 145, 225), col(35, 95, 170), col(20, 60, 115));
            break;
        case ModuleScrapMagnet:
            addShadedBox(copy, -0.26, 0.22, -0.08, -0.12, 0.52, 0.08, col(230, 70, 70), col(175, 40, 40), col(125, 25, 25), col(80, 15, 15));
            addShadedBox(copy,  0.12, 0.22, -0.08,  0.26, 0.52, 0.08, col(230, 70, 70), col(175, 40, 40), col(125, 25, 25), col(80, 15, 15));
            addShadedBox(copy, -0.26, 0.16, -0.08,  0.26, 0.24, 0.08, col(225, 230, 240), col(165, 175, 190), col(115, 125, 140), col(80, 85, 95));
            break;
        default:
            break;
    }
    // Synthesize outward 16-bit normals for every newly added face so
    // copy.customNormals.size() == copy.faces.size() holds as an invariant.
    if (copy.faces.size() > baseFaceCount) {
        if (copy.customNormals.size() != baseFaceCount) {
            copy.customNormals.resize(baseFaceCount);
            for (size_t i = 0; i < baseFaceCount; ++i) {
                copy.customNormals[i] = computeFaceNormal16(copy, copy.faces[i]);
            }
        }
        for (size_t i = baseFaceCount; i < copy.faces.size(); ++i) {
            copy.customNormals.push_back(computeFaceNormal16(copy, copy.faces[i]));
        }
    }
    const int nextIndex = static_cast<int>(meshes.parts.size());
    meshes.parts.push_back(std::move(copy));
    return nextIndex;
}

// Build 3D isometric meshes for Custom Arsenal powerup items (10..13) and
// rasterize 10 spinning 3D frames via rasterPartMeshGeometry so they match
// the pre-rendered 3D shaded look of Tanktics's original items.
template <typename SpriteVecT, typename RasterFn>
inline void buildCustomPowerup3DSprites(
    const std::vector<uint32_t>& palette,
    SpriteVecT& sceneSprites,
    SpriteVecT& componentSprites,
    std::array<std::vector<int>, 4>& outSceneIndices,
    RasterFn&& rasterize) {
    if (!outSceneIndices[0].empty() || palette.size() < 2) {
        return;
    }
    auto col = [&](int r, int g, int b) { return nearestPaletteColor(palette, r, g, b); };
    std::array<PartMesh, 4> itemMeshes{};

    // 0: ItemPartDuplicator — 3D Golden Gear-Crate
    itemMeshes[0].model = 889;
    addShadedBox(itemMeshes[0], -0.26, -0.26, -0.26, 0.26, 0.26, 0.26, col(250, 205, 65), col(205, 150, 35), col(145, 95, 20), col(90, 55, 12));
    addShadedBox(itemMeshes[0], -0.30, -0.07, -0.07, 0.30, 0.07, 0.07, col(255, 245, 160), col(245, 210, 95), col(190, 145, 45), col(125, 85, 25));
    addShadedBox(itemMeshes[0], -0.07, -0.30, -0.07, 0.07, 0.30, 0.07, col(255, 245, 160), col(245, 210, 95), col(190, 145, 45), col(125, 85, 25));

    // 1: ItemTurboSheepSnack — 3D Lime/Gold Turbo Star Prism
    itemMeshes[1].model = 890;
    addShadedOctahedron(itemMeshes[1], 0, 0, 0, 0.34, 0.36, 0.34, col(145, 250, 90), col(70, 205, 55), col(35, 130, 30));
    addShadedBox(itemMeshes[1], -0.36, -0.08, -0.08, 0.36, 0.08, 0.08, col(255, 245, 110), col(225, 200, 55), col(165, 140, 30), col(105, 85, 18));

    // 2: ItemEmpBeacon — 3D Electric-Cyan EMP Crystal & Ring
    itemMeshes[2].model = 887;
    addShadedOctahedron(itemMeshes[2], 0, 0, 0, 0.24, 0.38, 0.24, col(220, 252, 255), col(55, 215, 255), col(25, 115, 205));
    addShadedBox(itemMeshes[2], -0.34, -0.06, -0.34, 0.34, 0.06, 0.34, col(90, 225, 255), col(35, 145, 225), col(20, 90, 165), col(12, 55, 110));

    // 3: ItemAoeRepairKit — 3D Extruded Emerald & White Medkit Cross
    itemMeshes[3].model = 885;
    addShadedBox(itemMeshes[3], -0.34, -0.11, -0.12, 0.34, 0.11, 0.12, col(250, 255, 250), col(205, 235, 215), col(145, 185, 160), col(90, 125, 105));
    addShadedBox(itemMeshes[3], -0.11, -0.34, -0.12, 0.11, 0.34, 0.12, col(250, 255, 250), col(205, 235, 215), col(145, 185, 160), col(90, 125, 105));
    addShadedBox(itemMeshes[3], -0.15, -0.15, -0.16, 0.15, 0.15, 0.16, col(70, 230, 120), col(40, 180, 85), col(25, 125, 55), col(15, 80, 35));

    constexpr int Frames = 10;
    for (int kind = 0; kind < 4; ++kind) {
        outSceneIndices[kind].clear();
        for (int f = 0; f < Frames; ++f) {
            const int yaw = (f * 410) & 4095;
            auto img = rasterize(itemMeshes[kind], 160, yaw, 0);
            const int idx = static_cast<int>(sceneSprites.size());
            sceneSprites.push_back(img.sprite);
            if (componentSprites.size() < sceneSprites.size()) {
                componentSprites.resize(sceneSprites.size(), {1, 1, {0}, {0}});
            }
            componentSprites[size_t(idx)] = std::move(img.sprite);
            outSceneIndices[kind].push_back(idx);
        }
    }
}

// Map custom weapon variants to an era-compatible base projectile recipe whose
// projectile model, muzzle transient, and native dispatch callback are loaded in
// the active scenario's enabledModelBanks (0=Stone Age, 1=Medieval, 2=Industrial, 3=Future).
inline int baseWeaponTemplateFor(int customWeapon, int era = 0) {
    switch (customWeapon) {
        case WeaponSheepapult:
            return era == 1 ? 22 : era == 2 ? 38 : era == 3 ? 51 : 2;  // Arcing ballistic/blast lob
        case WeaponTeslaCoil:
            return 64;                                                  // Shared-bank energy discharge bolt
        case WeaponRepulsorCannon:
            return era == 2 ? 37 : era == 3 ? 54 : 16;                  // Kinetic cannon pulse
        case WeaponTarLobber:
            return era == 1 ? 18 : era == 2 ? 39 : era == 3 ? 50 : 3;   // Viscous heavy splash
        default:
            return -1;
    }
}

// Compute extra engine power bonus from custom parts in a tank stack.
template <typename ComponentsT>
inline int extraEnginePower(const ComponentsT& c, int group, const std::vector<PieceExtension>* ext = nullptr) {
    if (group < 0 || static_cast<size_t>(group) >= c.stacks.size()) {
        return 0;
    }
    int bonus = 0;
    for (int id : c.stacks[static_cast<size_t>(group)]) {
        if (id < 0 || static_cast<size_t>(id) >= c.pieces.size()) {
            continue;
        }
        const auto& p = c.pieces[static_cast<size_t>(id)];
        const bool allowed = !ext || (static_cast<size_t>(id) < ext->size() && (*ext)[static_cast<size_t>(id)].isCustomPart);
        if (allowed && p.active && p.kind == 1 && p.variant == EngineOverdrive) {
            bonus += 6;
        }
    }
    return bonus;
}

// Check if a tank stack has Hover-Skirt Tracks (amphibious / quicksand-immune).
template <typename ComponentsT>
inline bool hasHoverSkirt(const ComponentsT& c, int group, const std::vector<PieceExtension>* ext = nullptr) {
    if (group < 0 || static_cast<size_t>(group) >= c.stacks.size()) {
        return false;
    }
    for (int id : c.stacks[static_cast<size_t>(group)]) {
        if (id < 0 || static_cast<size_t>(id) >= c.pieces.size()) {
            continue;
        }
        const auto& p = c.pieces[static_cast<size_t>(id)];
        const bool allowed = !ext || (static_cast<size_t>(id) < ext->size() && (*ext)[static_cast<size_t>(id)].isCustomPart);
        if (allowed && p.active && p.kind == 0 && p.variant == TrackHoverSkirt) {
            return true;
        }
    }
    return false;
}

// Check if a tank stack has an Overdrive Twin-Turbine Engine.
template <typename ComponentsT>
inline bool hasOverdriveEngine(const ComponentsT& c, int group, const std::vector<PieceExtension>* ext = nullptr) {
    if (group < 0 || static_cast<size_t>(group) >= c.stacks.size()) {
        return false;
    }
    for (int id : c.stacks[static_cast<size_t>(group)]) {
        if (id < 0 || static_cast<size_t>(id) >= c.pieces.size()) {
            continue;
        }
        const auto& p = c.pieces[static_cast<size_t>(id)];
        const bool allowed = !ext || (static_cast<size_t>(id) < ext->size() && (*ext)[static_cast<size_t>(id)].isCustomPart);
        if (allowed && p.active && p.kind == 1 && p.variant == EngineOverdrive) {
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
