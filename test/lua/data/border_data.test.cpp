#include "modules/lua/border_data.h"
#include "lua/data/temp_lua_file.h"
#include "modules/lua/lua_data.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <string>

using solcorp::test::TempLuaFile;

SCENARIO("parseBorderData reads border types", "[border][lua]") {
  struct Case {
    std::string entry;
    BorderDef expected;
  };

  GIVEN("a borders.lua with one entry") {
    auto [entry, expected] = GENERATE(values<Case>({
        {R"({ tileset = "wood", horizontal = 7, vertical = 6, top_left = 5,
              top_right = 4, bottom_left = 3, bottom_right = 2 })",
         {.id = "picket",
          .tileset = "wood",
          .tiles = {7, 6, 5, 4, 3, 2},
          .entrance = {}}},
        {R"({ tileset = "wood", vertical = 1 })",
         {.id = "picket",
          .tileset = "wood",
          .tiles = {std::nullopt, 1, std::nullopt, std::nullopt, std::nullopt,
                    std::nullopt},
          .entrance = {}}},
        {R"({ entrance = { connector = "path", tileset = "arch" } })",
         {.id = "picket",
          .tileset = "",
          .tiles = {},
          .entrance = EntranceDef{.connector = "path", .tileset = "arch"}}},
        {R"({})", {.id = "picket", .tileset = "", .tiles = {}, .entrance = {}}},
    }));
    CAPTURE(entry);
    TempLuaFile file("return { picket = " + entry + " }");
    LuaDataFile lua(file.path());
    REQUIRE(lua.ok());

    WHEN("the data is parsed") {
      auto borders = parseBorderData(lua.materialize());

      THEN("missing fields are left empty") {
        REQUIRE(borders.size() == 1);
        CHECK(borders[0].id == expected.id);
        CHECK(borders[0].tileset == expected.tileset);
        CHECK(borders[0].tiles == expected.tiles);
        CHECK(borders[0].entrance == expected.entrance);
      }
    }
  }

  GIVEN("an entry that is not a table") {
    TempLuaFile file(R"(return { picket = "wood" })");
    LuaDataFile lua(file.path());
    REQUIRE(lua.ok());

    THEN("it is skipped") { CHECK(parseBorderData(lua.materialize()).empty()); }
  }
}
