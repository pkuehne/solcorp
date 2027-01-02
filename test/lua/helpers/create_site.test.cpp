#include "modules/lua/helpers.h"
#include "modules/site/border.h"
#include "modules/site/placement.h"
#include "modules/site/site.h"
#include <catch2/catch_test_macros.hpp>
#include <flecs.h>

SCENARIO("create_site", "[helpers][lua]") {
  flecs::world world;
  world.import <SiteModule>();
  world.entity("Earth").child_of(world.entity("Sun"));

  GIVEN("a name and dimensions") {
    WHEN("created without make_current") {
      auto site = create_site(world, "Alpha", 10, 20);
      THEN("entity is valid with correct dimensions") {
        REQUIRE(site.is_valid());
        auto &s = site.get<Site>();
        CHECK(s.width == 10);
        CHECK(s.height == 20);
      }
      THEN("entity has SiteNeedsRelayout") {
        CHECK(site.has<SiteNeedsRelayout>());
      }
      THEN("entity does not have CurrentSite") {
        CHECK(!site.has<CurrentSite>());
      }
    }

    WHEN("created with make_current = true") {
      auto site = create_site(world, "Beta", 5, 5, true);
      THEN("entity has CurrentSite") { CHECK(site.has<CurrentSite>()); }
    }
  }

  GIVEN("buildable categories, one of which does not exist") {
    auto prefabs = world.entity("Prefabs");
    auto buildings = world.entity("Buildings").child_of(prefabs);
    auto modules = world.entity("Modules").child_of(prefabs);

    WHEN("the site is created with them") {
      auto site = create_site(world, "Gamma", 5, 5, false,
                              {"Buildings", "NoSuchCategory", "Modules"});

      THEN("the site is buildable for the categories that exist") {
        CHECK(site.has<Buildable>(buildings));
        CHECK(site.has<Buildable>(modules));
        int links = 0;
        site.each<Buildable>([&](flecs::entity) { ++links; });
        CHECK(links == 2);
      }
    }

    WHEN("the site is created without them") {
      auto site = create_site(world, "Delta", 5, 5);

      THEN("nothing is buildable on it") {
        CHECK_FALSE(site.has<Buildable>(flecs::Wildcard));
      }
    }
  }

  GIVEN("a border type") {
    auto tileset = world.entity();
    auto picket = world.entity("Borders::picket")
                      .set<BorderTiles>(tileset, {.index = {}});

    WHEN("a site is created with it") {
      auto site = create_site(world, "Epsilon", 1, 1, false, {}, "picket");

      THEN("the site has that border") {
        CHECK(site.target<SiteBorder>() == picket);
        CHECK(world.count<Border>() == 8);
      }
    }

    WHEN("a site is created with an unknown border") {
      auto site = create_site(world, "Zeta", 1, 1, false, {}, "hedge");

      THEN("the site is created without one") {
        REQUIRE(site.is_valid());
        CHECK_FALSE(site.has<SiteBorder>(flecs::Wildcard));
        CHECK(world.count<Border>() == 0);
      }
    }
  }

  GIVEN("entrances, some past the end of their side") {
    WHEN("a 4x2 site is created with them") {
      auto site = create_site(world, "Eta", 4, 2, false, {}, "",
                              {{BorderSide::Top, 3},
                               {BorderSide::Top, 4},
                               {BorderSide::Left, 1},
                               {BorderSide::Left, 2},
                               {BorderSide::Bottom, -1}});

      THEN("only those on the border are kept") {
        const auto &entrances = site.get<SiteEntrances>().entrances;
        REQUIRE(entrances.size() == 2);
        CHECK(entrances[0].side == BorderSide::Top);
        CHECK(entrances[0].offset == 3);
        CHECK(entrances[1].side == BorderSide::Left);
        CHECK(entrances[1].offset == 1);
      }
    }
  }
}
