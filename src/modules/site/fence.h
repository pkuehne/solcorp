#pragma once

#include "modules/site/site.h"
#include <cstdint>
#include <vector>

/// @brief Tag on each piece of a site's fence
struct Fence {};

/// @brief Tile order of the fence tileset
enum class FencePiece : uint8_t {
  Horizontal = 0,
  Vertical = 1,
  TopLeft = 2,
  TopRight = 3,
  BottomLeft = 4,
  BottomRight = 5,
};

/// @brief One fence cell, in site cells relative to the site origin. The fence
/// stands outside the site, so x and y start at -1.
struct FenceCell {
  int x;
  int y;
  FencePiece piece;

  bool operator==(const FenceCell &) const = default;
};

/// @brief The ring of cells just outside @p site, row by row
std::vector<FenceCell> fenceAround(const Site &site);

void registerFence(flecs::world &world);
