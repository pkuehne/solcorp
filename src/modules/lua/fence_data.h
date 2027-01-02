#pragma once

#include "modules/lua/mod_value.h"
#include "modules/site/fence.h"
#include <array>
#include <optional>
#include <string>
#include <vector>

/// @brief The fences.lua key of each piece, in FencePiece order
inline constexpr std::array<const char *, FENCE_PIECE_COUNT> FENCE_PIECE_KEYS{
    "horizontal", "vertical",    "top_left",
    "top_right",  "bottom_left", "bottom_right"};

/// @brief A fence type a mod declares in fences.lua
struct FenceDef {
  std::string id;
  std::string tileset;
  /// Tile index of each piece, in FencePiece order; empty if not given
  std::array<std::optional<long long>, FENCE_PIECE_COUNT> tiles;
};

/// @brief Missing fields stay empty and are rejected at apply time
std::vector<FenceDef> parseFenceData(const ModValue &root);
