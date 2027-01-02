#pragma once

#include "modules/site/site.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

/// @brief Tag on each piece of a site's fence
struct Fence {};

/// @brief site --SiteFence--> Fences::<id>, the fence type around the site
struct SiteFence {};

enum class FencePiece : uint8_t {
  Horizontal,
  Vertical,
  TopLeft,
  TopRight,
  BottomLeft,
  BottomRight,
};
constexpr size_t FENCE_PIECE_COUNT = 6;

/// @brief Tile index of each FencePiece, as a pair with the tileset.
/// fence type --FenceTiles--> tileset entity
struct FenceTiles {
  std::array<uint32_t, FENCE_PIECE_COUNT> index{};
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
