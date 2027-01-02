#include "modules/site/border.h"
#include "modules/engine/render.h"
#include "modules/site/connector.h"
#include "modules/site/placement.h"
#include "modules/site/site.h"
#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <flecs.h>
#include <vector>

SCENARIO("borderAround", "[site][border]") {
  using enum BorderPiece;
  struct Case {
    Site site;
    std::vector<BorderCell> expected;
  };

  GIVEN("a site") {
    auto [site, expected] = GENERATE(values<Case>({
        {{.width = 1, .height = 1},
         {{-1, -1, TopLeft},
          {0, -1, Horizontal},
          {1, -1, TopRight},
          {-1, 0, Vertical},
          {1, 0, Vertical},
          {-1, 1, BottomLeft},
          {0, 1, Horizontal},
          {1, 1, BottomRight}}},
        {{.width = 3, .height = 2},
         {{-1, -1, TopLeft},
          {0, -1, Horizontal},
          {1, -1, Horizontal},
          {2, -1, Horizontal},
          {3, -1, TopRight},
          {-1, 0, Vertical},
          {3, 0, Vertical},
          {-1, 1, Vertical},
          {3, 1, Vertical},
          {-1, 2, BottomLeft},
          {0, 2, Horizontal},
          {1, 2, Horizontal},
          {2, 2, Horizontal},
          {3, 2, BottomRight}}},
    }));
    CAPTURE(site.width, site.height);

    THEN("the border encloses it without covering any of its cells") {
      CHECK(borderAround(site) == expected);
    }
  }
}

namespace {
struct BorderPart {
  uint32_t index;
  Point position;
};

std::vector<BorderPart> borderParts(flecs::entity site) {
  std::vector<BorderPart> parts;
  site.children([&](flecs::entity child) {
    if (child.has<Border>()) {
      parts.push_back({.index = child.get<Tile>(flecs::Wildcard).index,
                       .position = child.get<Transform>().relativePosition});
    }
  });
  return parts;
}
} // namespace

SCENARIO("A site's border is built when its size is set", "[site][border]") {
  flecs::world world;
  world.import <SiteModule>();

  GIVEN("a border type") {
    auto tileset = world.entity().set<Tileset>({});
    auto border = world.entity().set<BorderTiles>(
        tileset, {.index = {10, 11, 12, 13, 14, 15}});

    WHEN("a 1x1 site with that border is created") {
      auto site = world.entity().add<SiteBorder>(border).set<Site>(
          {.width = 1, .height = 1});

      THEN("each piece is its tile, placed outside the site") {
        const auto parts = borderParts(site);
        REQUIRE(parts.size() == 8);
        CHECK(parts.front().index == 12);
        CHECK(parts.front().position.x == -32);
        CHECK(parts.front().position.y == -32);
        CHECK(parts.back().index == 15);
        CHECK(parts.back().position.x == 32);
        CHECK(parts.back().position.y == 32);
      }

      AND_WHEN("the site is resized") {
        site.set<Site>({.width = 3, .height = 2});

        THEN("the old border is replaced") {
          CHECK(borderParts(site).size() == 14);
        }
      }

      AND_WHEN("the site is destroyed") {
        site.destruct();

        THEN("its border goes with it") { CHECK(world.count<Border>() == 0); }
      }
    }

    AND_GIVEN("it has an entrance") {
      auto road_tileset = world.entity();
      auto gate_tileset = world.entity();
      auto road =
          world.prefab().set<ConnectorTile>({}).add<TilesetBase>(road_tileset);
      border.add<EntranceConnector>(road).add<EntranceTileset>(gate_tileset);

      auto entrancesOf = [](flecs::entity site) {
        std::vector<flecs::entity> entrances;
        site.children([&](flecs::entity child) {
          if (child.has<ConnectorTile>()) {
            entrances.push_back(child);
          }
        });
        return entrances;
      };

      WHEN("a site opens it once") {
        struct Case {
          Entrance entrance;
          Point position;
          double rotation_deg;
        };
        auto [opening, position, rotation_deg] = GENERATE(values<Case>({
            {{BorderSide::Top, 3}, {.x = 96, .y = -32}, 90.0},
            {{BorderSide::Right, 1}, {.x = 128, .y = 32}, 0.0},
            {{BorderSide::Bottom, 0}, {.x = 0, .y = 64}, 90.0},
            {{BorderSide::Left, 0}, {.x = -32, .y = 0}, 0.0},
        }));
        CAPTURE(opening.side, opening.offset);
        auto site = world.entity()
                        .add<SiteBorder>(border)
                        .set<SiteEntrances>({{opening}})
                        .set<Site>({.width = 4, .height = 2});

        THEN("a gated road replaces that piece of the border") {
          const auto entrances = entrancesOf(site);
          REQUIRE(entrances.size() == 1);
          auto entrance = entrances.front();
          CHECK(entrance.get<Transform>().relativePosition.x == position.x);
          CHECK(entrance.get<Transform>().relativePosition.y == position.y);
          CHECK(entrance.get<ConnectorTile>().variant ==
                ConnectorVariant::Straight);
          CHECK(entrance.get<ConnectorTile>().rotation_deg == rotation_deg);
          CHECK(entrance.target<TilesetBase>() == road_tileset);
          CHECK(entrance.target<TilesetEmbellishments>() == gate_tileset);
          CHECK_FALSE(entrance.has<Tile>(flecs::Wildcard));
          CHECK(world.count<Border>() == 16);
        }

        THEN("every cell of the site is still free to build on") {
          const auto grid = buildOccupancyGrid(site);
          CHECK(std::ranges::all_of(grid.cells, [](CellContent content) {
            return content == CellContent::Empty;
          }));
        }
      }

      WHEN("a site opens it several times") {
        auto site = world.entity()
                        .add<SiteBorder>(border)
                        .set<SiteEntrances>({{{BorderSide::Top, 0},
                                              {BorderSide::Top, 3},
                                              {BorderSide::Left, 1}}})
                        .set<Site>({.width = 4, .height = 2});

        THEN("it has that many entrances") {
          CHECK(entrancesOf(site).size() == 3);
          CHECK(world.count<Border>() == 16);
        }
      }

      WHEN("a site does not open it") {
        auto site = world.entity().add<SiteBorder>(border).set<Site>(
            {.width = 4, .height = 2});

        THEN("the border is closed") { CHECK(entrancesOf(site).empty()); }
      }
    }

    WHEN("a site without a border type is created") {
      auto site = world.entity().set<Site>({.width = 1, .height = 1});

      THEN("it has no border") { CHECK(borderParts(site).empty()); }
    }
  }
}
