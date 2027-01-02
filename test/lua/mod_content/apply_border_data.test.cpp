#include "../helpers/setup_helpers.h"
#include "modules/engine/render.h"
#include "modules/lua/mod_content.h"
#include "modules/site/border.h"
#include "modules/site/connector.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <flecs.h>

#include <array>
#include <string>

SCENARIO("applyBorderData creates border types", "[border][mod_content][lua]") {
  flecs::world world;
  run_site_prefab_setup(world);
  auto texture = world.entity().set<Texture>({.width = 64, .height = 32});
  auto addTileset = [&](const char *name) {
    return world.entity(name)
        .set<Tileset>({.tile_width = 32, .tile_height = 32, .columns = 2})
        .add<TilesetTexture>(texture);
  };
  auto wood = addTileset("Tilesets::wood");
  auto brick = addTileset("Tilesets::brick");

  GIVEN("a border that reuses tiles between pieces") {
    BorderDef picket{.id = "picket",
                     .tileset = "wood",
                     .tiles = {0, 1, 1, 1, 1, 1},
                     .entrance = {}};

    WHEN("it is applied") {
      applyBorderData(world, {picket});
      auto border = world.lookup("Borders::picket");

      THEN("it holds its tile indices against the tileset") {
        REQUIRE(border.is_valid());
        CHECK(border.target<BorderTiles>() == wood);
        CHECK(border.get<BorderTiles>(wood).index ==
              std::array<uint32_t, 6>{0, 1, 1, 1, 1, 1});
      }

      AND_WHEN("it is reapplied with another tileset") {
        picket.tileset = "brick";
        applyBorderData(world, {picket});

        THEN("the new tileset replaces the old one") {
          CHECK(border.target<BorderTiles>() == brick);
          CHECK_FALSE(border.has<BorderTiles>(wood));
        }
      }
    }
  }

  GIVEN("a border with an entrance") {
    auto path =
        world.prefab("Prefabs::Connectors::path").set<ConnectorTile>({});
    BorderDef picket{.id = "picket",
                     .tileset = "wood",
                     .tiles = {0, 0, 0, 0, 0, 0},
                     .entrance =
                         EntranceDef{.connector = "path", .tileset = "brick"}};

    WHEN("it is applied") {
      applyBorderData(world, {picket});
      auto border = world.lookup("Borders::picket");
      REQUIRE(border.is_valid());

      THEN("it points at the entrance's connector and tileset") {
        CHECK(border.target<EntranceConnector>() == path);
        CHECK(border.target<EntranceTileset>() == brick);
      }

      AND_WHEN("it is reapplied without an entrance") {
        picket.entrance.reset();
        applyBorderData(world, {picket});

        THEN("the entrance is removed") {
          CHECK_FALSE(border.has<EntranceConnector>(flecs::Wildcard));
          CHECK_FALSE(border.has<EntranceTileset>(flecs::Wildcard));
        }
      }
    }

    WHEN("its connector or tileset does not exist") {
      picket.entrance =
          GENERATE(EntranceDef{.connector = "canal", .tileset = "brick"},
                   EntranceDef{.connector = "path", .tileset = "gold"});
      applyBorderData(world, {picket});

      THEN("the border is created without an entrance") {
        auto border = world.lookup("Borders::picket");
        REQUIRE(border.is_valid());
        CHECK_FALSE(border.has<EntranceConnector>(flecs::Wildcard));
        CHECK_FALSE(border.has<EntranceTileset>(flecs::Wildcard));
      }
    }
  }

  GIVEN("an invalid border") {
    struct Case {
      std::string problem;
      BorderDef def;
    };
    auto [problem, def] = GENERATE(values<Case>({
        {"unknown tileset",
         {.id = "bad",
          .tileset = "gold",
          .tiles = {0, 0, 0, 0, 0, 0},
          .entrance = {}}},
        {"missing piece",
         {.id = "bad",
          .tileset = "wood",
          .tiles = {0, 0, 0, 0, 0},
          .entrance = {}}},
        {"index past the tileset",
         {.id = "bad",
          .tileset = "wood",
          .tiles = {0, 0, 2, 0, 0, 0},
          .entrance = {}}},
        {"negative index",
         {.id = "bad",
          .tileset = "wood",
          .tiles = {-1, 0, 0, 0, 0, 0},
          .entrance = {}}},
    }));
    CAPTURE(problem);

    WHEN("it is applied") {
      applyBorderData(world, {def});

      THEN("it is skipped") {
        CHECK_FALSE(world.lookup("Borders::bad").is_valid());
      }
    }
  }
}
