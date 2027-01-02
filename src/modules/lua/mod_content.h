/**
 * @file mod_content.h
 * @brief Loads each mod's data-driven content (textures, buildings, rockets,
 *        effects) into the ECS.
 *
 * @details
 * Mods describe their textures, building prefabs, rocket prefabs and effect
 * templates as plain data in `textures.lua` / `buildings.lua` / `rockets.lua` /
 * `effects.lua` (parsed by texture_data.h / building_data.h / rocket_data.h /
 * effect_data.h). loadModContent walks every loaded mod in dependency order,
 * reads those files, and applies them to the flecs world using the existing
 * prefab/texture helpers. Textures are applied before buildings so building
 * sprites resolve against already-loaded textures.
 */
#pragma once

#include "modules/engine/render.h" // Sprite
#include "modules/lua/border_data.h"
#include "modules/lua/building_data.h"
#include "modules/lua/connector_data.h"
#include "modules/lua/effect_data.h"
#include "modules/lua/rocket_data.h"
#include "modules/lua/texture_data.h"
#include "modules/lua/tile_data.h"
#include "modules/lua/tileset_data.h"
#include <flecs.h>
#include <string>
#include <vector>

/**
 * @brief Singleton tag requesting a reload of mod prefab content.
 *
 * Set it from any context, including a GUI handler running while the world is
 * in readonly mode (`world.add<ReloadPrefabsRequest>()`). A dedicated immediate
 * system consumes the tag and runs loadModContent outside of readonly mode,
 * where the structural changes it performs are legal.
 */
struct ReloadPrefabsRequest {};

/**
 * @brief The mod load-order chain that produced a prefab's current definition,
 * e.g. "core > dev" (ADR 011 §6 provenance).
 *
 * Set on each building and rocket prefab by loadModContent from the merge
 * registry's provenance, so the developer UI can show where a prefab (and any
 * overrides applied on top of it) came from. Empty chain means unknown.
 */
struct PrefabProvenance {
  std::string chain;
};

/**
 * @brief Add the facility-type component named by `type` to `facility`.
 *
 * Maps a buildings.lua facility `type` string onto its ECS component
 * (Launchpad/Office/Storage/Manufacturing). Returns false (and logs) for an
 * unrecognised type, leaving the facility untouched.
 */
bool addFacilityComponent(flecs::entity facility, const std::string &type);

// Strong typedefs so the three string arguments to create_texture cannot be
// transposed at a call site (enforced by clang-tidy's swappable-parameters
// check).
struct TextureName {
  std::string value;
};
struct TextureFilename {
  std::string value;
};
struct TextureModName {
  std::string value;
};

/**
 * @brief Load `mods/<mod_name>/<filename>` as an SDL texture under Textures::.
 *
 * Rejects filenames containing "..". Idempotent: a repeat call reuses the
 * existing `Textures::<name>` entity and overwrites its Texture, so reloading
 * mod content does not create conflicting root entities.
 */
flecs::entity create_texture(flecs::world world, const TextureName &name,
                             const TextureFilename &filename,
                             const TextureModName &mod_name);

/// @brief Create (or reuse) an empty building prefab under Prefabs::Buildings.
flecs::entity create_building_prefab(const flecs::world &world,
                                     const std::string &name);

/// @brief Create (or reuse) a facility prefab child of `building`.
flecs::entity add_facility_to_building(const flecs::world &world,
                                       flecs::entity building,
                                       const std::string &name);

/// @brief Create (or reuse) a rocket prefab under Prefabs::Rockets.
flecs::entity create_rocket_prefab(const flecs::world &world,
                                   const std::string &name);

/**
 * @brief Build a Sprite that clips `rect` out of the named
 * `Textures::<texture>`.
 *
 * Returns an empty Sprite (and logs) if the texture does not exist.
 */
Sprite clip_sprite_from_texture(const flecs::world &world,
                                const std::string &texture,
                                SpriteClipRect rect);

/// @brief Load each parsed texture into the world. Each TextureDef carries the
/// owning `mod` its `file` is relative to (see loadModContent).
void applyTextureData(flecs::world &world,
                      const std::vector<TextureDef> &textures);

/// @brief Create Tilesets::<name> for each definition, cutting up its
/// Textures::<texture>. A definition whose texture is missing or whose tile
/// size does not fit the texture is logged and skipped (ADR 011 §5, ADR 013).
void applyTilesetData(flecs::world &world,
                      const std::vector<TilesetDef> &tilesets);

/// @brief Create Prefabs::Connectors::<id> for each definition, linked to its
/// base and markings tilesets. A definition whose base tileset is missing is
/// logged and skipped; a missing markings tileset is logged and left out.
void applyConnectorData(flecs::world &world,
                        const std::vector<ConnectorDef> &connectors);

/// @brief Create Borders::<id> for each definition, linked to its tileset. A
/// definition whose tileset is missing, or that lacks a valid tile for any
/// piece, is logged and skipped; one whose entrance names a missing connector
/// or tileset is logged and left without an entrance.
void applyBorderData(flecs::world &world,
                     const std::vector<BorderDef> &borders);

/// @brief Create a building prefab (sprite + facilities) for each definition.
void applyBuildingData(flecs::world &world,
                       const std::vector<BuildingDef> &buildings);

/// @brief Attach each definition's tiles to its building prefab as a
/// BuildingTiles pair targeting the tileset. Tiles outside the tileset are
/// dropped; a building that is missing, names a missing tileset, or (unless
/// FixedSize) cannot always fill every 9-slice role is logged and left without
/// tiles (ADR 011 §5, ADR 012).
void applyTileData(flecs::world &world,
                   const std::vector<BuildingTilesDef> &buildings);

/// @brief Create a rocket prefab for each definition.
void applyRocketData(flecs::world &world,
                     const std::vector<RocketDef> &rockets);

/// @brief Create each effect once as a singleton entity under Effects (label +
/// modifier children). Sources attach to it later via HasEffect.
void applyEffectData(flecs::world &world,
                     const std::vector<EffectDef> &effects);

/**
 * @brief Read and apply every mod's textures.lua, tilesets.lua,
 *        buildings.lua, connectors.lua, tiles.lua, rockets.lua and
 *        effects.lua, in dependency load order.
 * Each file is optional per mod.
 */
void loadModContent(flecs::world &world);
