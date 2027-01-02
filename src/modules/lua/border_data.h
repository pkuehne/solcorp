#pragma once

#include "modules/lua/mod_value.h"
#include "modules/site/border.h"
#include <array>
#include <optional>
#include <string>
#include <vector>

/// @brief The borders.lua key of each piece, in BorderPiece order
inline constexpr std::array<const char *, BORDER_PIECE_COUNT> BORDER_PIECE_KEYS{
    "horizontal", "vertical",    "top_left",
    "top_right",  "bottom_left", "bottom_right"};

/// @brief The way through a border, as written in borders.lua
struct EntranceDef {
  std::string connector; ///< Connector type running through it
  std::string tileset;   ///< Drawn over the connector, tile for tile

  bool operator==(const EntranceDef &) const = default;
};

/// @brief A border type a mod declares in borders.lua
struct BorderDef {
  std::string id;
  std::string tileset;
  /// Tile index of each piece, in BorderPiece order; empty if not given
  std::array<std::optional<long long>, BORDER_PIECE_COUNT> tiles;
  std::optional<EntranceDef> entrance;
};

/// @brief Missing fields stay empty and are rejected at apply time
std::vector<BorderDef> parseBorderData(const ModValue &root);
