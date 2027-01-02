#include "modules/lua/border_data.h"

std::vector<BorderDef> parseBorderData(const ModValue &root) {
  std::vector<BorderDef> borders;
  root.forEachEntry([&](const std::string &id, const ModValue &value) {
    if (value.isTable()) {
      BorderDef def;
      def.id = id;
      def.tileset = value.getString("tileset").value_or("");
      for (size_t piece = 0; piece < BORDER_PIECE_COUNT; ++piece) {
        def.tiles.at(piece) = value.getInt(BORDER_PIECE_KEYS.at(piece));
      }
      value.withTable("entrance", [&](const ModValue &entrance) {
        def.entrance = EntranceDef{
            .connector = entrance.getString("connector").value_or(""),
            .tileset = entrance.getString("tileset").value_or("")};
      });
      borders.push_back(def);
    }
  });
  return borders;
}
