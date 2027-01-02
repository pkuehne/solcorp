#include "modules/lua/fence_data.h"
#include "lua/data/temp_lua_file.h"
#include "modules/lua/lua_data.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <string>

using solcorp::test::TempLuaFile;

SCENARIO("parseFenceData reads fence types", "[fence][lua]") {
  struct Case {
    std::string entry;
    FenceDef expected;
  };

  GIVEN("a fences.lua with one entry") {
    auto [entry, expected] = GENERATE(values<Case>({
        {R"({ tileset = "wood", horizontal = 7, vertical = 6, top_left = 5,
              top_right = 4, bottom_left = 3, bottom_right = 2 })",
         {.id = "picket", .tileset = "wood", .tiles = {7, 6, 5, 4, 3, 2}}},
        {R"({ tileset = "wood", vertical = 1 })",
         {.id = "picket",
          .tileset = "wood",
          .tiles = {std::nullopt, 1, std::nullopt, std::nullopt, std::nullopt,
                    std::nullopt}}},
        {R"({})", {.id = "picket", .tileset = "", .tiles = {}}},
    }));
    CAPTURE(entry);
    TempLuaFile file("return { picket = " + entry + " }");
    LuaDataFile lua(file.path());
    REQUIRE(lua.ok());

    WHEN("the data is parsed") {
      auto fences = parseFenceData(lua.materialize());

      THEN("missing fields are left empty") {
        REQUIRE(fences.size() == 1);
        CHECK(fences[0].id == expected.id);
        CHECK(fences[0].tileset == expected.tileset);
        CHECK(fences[0].tiles == expected.tiles);
      }
    }
  }

  GIVEN("an entry that is not a table") {
    TempLuaFile file(R"(return { picket = "wood" })");
    LuaDataFile lua(file.path());
    REQUIRE(lua.ok());

    THEN("it is skipped") { CHECK(parseFenceData(lua.materialize()).empty()); }
  }
}
