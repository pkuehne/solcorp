#include "modules/site/fence.h"
#include "modules/engine/render.h"
#include "modules/site/site.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <flecs.h>
#include <vector>

SCENARIO("fenceAround", "[site][fence]") {
  using enum FencePiece;
  struct Case {
    Site site;
    std::vector<FenceCell> expected;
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

    THEN("the fence encloses it without covering any of its cells") {
      CHECK(fenceAround(site) == expected);
    }
  }
}

namespace {
struct FencePart {
  uint32_t index;
  Point position;
};

std::vector<FencePart> fenceParts(flecs::entity site) {
  std::vector<FencePart> parts;
  site.children([&](flecs::entity child) {
    if (child.has<Fence>()) {
      parts.push_back({.index = child.get<Tile>(flecs::Wildcard).index,
                       .position = child.get<Transform>().relativePosition});
    }
  });
  return parts;
}
} // namespace

SCENARIO("A site's fence is built when its size is set", "[site][fence]") {
  flecs::world world;
  world.import <SiteModule>();

  GIVEN("a fence type") {
    auto tileset = world.entity().set<Tileset>({});
    auto fence = world.entity().set<FenceTiles>(
        tileset, {.index = {10, 11, 12, 13, 14, 15}});

    WHEN("a 1x1 site with that fence is created") {
      auto site = world.entity().add<SiteFence>(fence).set<Site>(
          {.width = 1, .height = 1});

      THEN("each piece is its tile, placed outside the site") {
        const auto parts = fenceParts(site);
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

        THEN("the old fence is replaced") {
          CHECK(fenceParts(site).size() == 14);
        }
      }

      AND_WHEN("the site is destroyed") {
        site.destruct();

        THEN("its fence goes with it") { CHECK(world.count<Fence>() == 0); }
      }
    }

    WHEN("a site without a fence type is created") {
      auto site = world.entity().set<Site>({.width = 1, .height = 1});

      THEN("it has no fence") { CHECK(fenceParts(site).empty()); }
    }
  }
}
