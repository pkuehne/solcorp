#pragma once

#include "modules/base/base.h"
#include "modules/stats/stats.h"
#include <cstdint>
#include <flecs.h>
#include <optional>
#include <string>
#include <vector>

struct Rocket;
struct Point;

/// @brief Tag which the currently displayed Site we're looking at
struct CurrentSite {};

struct Site {
  uint8_t width = 10;
  uint8_t height = 10;
};

/// @brief Indicates that entity is a building
struct Building {};

struct SiteLocation {
  uint8_t x = 0;
  uint8_t y = 0;
};

/// @brief Marker component for facilities within a building
struct Facility {};

/// @brief Facility for constructing rockets
struct Manufacturing {
  uint32_t max_weight = 1000;
  uint32_t available_effort = 50;
  bool auto_build_next = false;
  bool auto_store = false;
};

/// @brief Which rocket prefab is being built here, if any
struct ManufacturingLineTemplate {};
/// @brief Which storage completed rockets are being stored in, if any
struct ManufacturingLineStorage {};
/// @brief Set when auto_build_next fails validation; cleared when a build
/// starts again
struct AutoBuildBlocked {};
/// @brief Set when auto_store fails validation; cleared when the validation
/// later succeeds
struct AutoStoreBlocked {};

/// @brief For rockets and payloads
struct Storage {
  uint32_t max_storage = 1000;
};

struct Office {
  Stat max_desks = Stat({.id = "max-desks", .base = 100});
};

/// @brief Can launch rockets
struct Launchpad {
  Stat max_weight = Stat({.id = "max-weight", .base = 1000});
  Stat prep_days = Stat({.id = "prep-days", .base = 5});
};

/// @brief Tag on a Site meaning its layout changed and its connectors must be
/// retiled. Cleared by the retile system in ValidatePhase.
struct SiteNeedsRelayout {};

/// @brief Edge length of one site cell, in pixels
constexpr int SITE_CELL_SIZE = 32;

/// @brief Top-left corner that centres @p site in a window of the given size
Point centredSiteOrigin(int window_width, int window_height, const Site &site);

/// @brief Absent when the mouse is off the current site or over the UI
struct HoverCell {
  SiteLocation location;
};

std::optional<SiteLocation> cellAt(const Point &site_origin, const Site &site,
                                   const Point &point);

/// @brief An entity's own ids as display text, each list sorted
struct EntityIds {
  std::vector<std::string> components;
  /// "Relationship: target"
  std::vector<std::string> relationships;
};

/// @brief Unnamed entities show as "#id"; name and symbol pairs are left out
EntityIds describeEntityIds(flecs::entity entity);

void systemCreateSitePrefabs(flecs::iter &);
void systemCreateSiteWindows(flecs::iter &it);
void systemBuildingUpdateManufacuringProgress(flecs::entity, EffortRequired &,
                                              const Manufacturing &);
void systemAutoStartNextBuild(flecs::entity manufacturingE,
                              const Manufacturing &);
void systemAutoStoreBuiltRocket(flecs::entity rocketE, Rocket &,
                                const Manufacturing &);

struct SiteModule {
public:
  SiteModule(flecs::world &);
};
