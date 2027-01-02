#include "modules/lua/fence_data.h"

std::vector<FenceDef> parseFenceData(const ModValue &root) {
  std::vector<FenceDef> fences;
  root.forEachEntry([&](const std::string &id, const ModValue &value) {
    if (value.isTable()) {
      FenceDef def;
      def.id = id;
      def.tileset = value.getString("tileset").value_or("");
      for (size_t piece = 0; piece < FENCE_PIECE_COUNT; ++piece) {
        def.tiles.at(piece) = value.getInt(FENCE_PIECE_KEYS.at(piece));
      }
      fences.push_back(def);
    }
  });
  return fences;
}
