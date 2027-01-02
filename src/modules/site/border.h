#pragma once

#include "modules/site/site.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

/// @brief Tag on each piece of a site's border
struct Border {};

/// @brief site --SiteBorder--> Borders::<id>, the border type around the site
struct SiteBorder {};

enum class BorderPiece : uint8_t {
  Horizontal,
  Vertical,
  TopLeft,
  TopRight,
  BottomLeft,
  BottomRight,
};
constexpr size_t BORDER_PIECE_COUNT = 6;

/// @brief Tile index of each BorderPiece, as a pair with the tileset.
/// border type --BorderTiles--> tileset entity
struct BorderTiles {
  std::array<uint32_t, BORDER_PIECE_COUNT> index{};
};

/// @brief border type --EntranceConnector--> connector prefab running through
/// the entrance. A border type without one has no entrance.
struct EntranceConnector {};

/// @brief border type --EntranceTileset--> tileset drawn over that connector
struct EntranceTileset {};

enum class BorderSide : uint8_t { Top, Right, Bottom, Left };

/// @brief Where a site's border opens. @p offset counts cells along the side,
/// from the left or the top.
struct Entrance {
  BorderSide side;
  int offset;
};

/// @brief Every opening in a site's border. They only show if its border type
/// has an EntranceConnector.
struct SiteEntrances {
  std::vector<Entrance> entrances;
};

/// @brief One border cell, in site cells relative to the site origin. The
/// border stands outside the site, so x and y start at -1.
struct BorderCell {
  int x;
  int y;
  BorderPiece piece;

  bool operator==(const BorderCell &) const = default;
};

/// @brief The ring of cells just outside @p site, row by row
std::vector<BorderCell> borderAround(const Site &site);

/// @brief The cell of @p site's border that @p entrance replaces
BorderCell entranceCell(const Site &site, const Entrance &entrance);

/// @brief The border cells of @p site that a connector runs through
std::vector<BorderCell> borderOpenings(flecs::entity site);

void registerBorder(flecs::world &world);
