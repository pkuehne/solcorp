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

/// @brief Whether @p cell is the entrance: column 3 of the top edge, or the
/// last column of a narrower site
bool isEntrance(const Site &site, const BorderCell &cell);

void registerBorder(flecs::world &world);
