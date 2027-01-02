#include "modules/base/base.h"
#include "modules/engine/engine.h"
#include "modules/lua/mod_content.h"
#include <catch2/catch_test_macros.hpp>
#include <flecs.h>

SCENARIO("clip_sprite_from_texture", "[helpers][lua]") {
  flecs::world world;
  world.import <BaseModule>();
  registerEngineComponents(world);
  auto entity = world.entity();

  GIVEN("a texture name that does not exist") {
    WHEN("clip_sprite_from_texture is called") {
      clip_sprite_from_texture(
          entity, "missing",
          SpriteClipRect{.x = 0, .y = 0, .width = 32, .height = 32});
      THEN("the entity is left unchanged") {
        CHECK_FALSE(entity.has<Sprite>());
        CHECK_FALSE(entity.target<SpriteTexture>().is_valid());
      }
    }
  }

  GIVEN("texture entities exist in the Textures hierarchy") {
    auto textures = world.entity("Textures");
    auto sheet = world.entity("sheet").child_of(textures);
    auto other = world.entity("other").child_of(textures);

    WHEN("clip_sprite_from_texture is called with a clipping region") {
      clip_sprite_from_texture(
          entity, "sheet",
          SpriteClipRect{.x = 10, .y = 20, .width = 64, .height = 48});
      THEN("the entity is related to the texture") {
        CHECK(entity.target<SpriteTexture>() == sheet);
      }
      THEN("the clip coordinates are set correctly") {
        const auto &sprite = entity.get<Sprite>();
        CHECK(sprite.x == 10);
        CHECK(sprite.y == 20);
        CHECK(sprite.width == 64);
        CHECK(sprite.height == 48);
      }

      AND_WHEN("it is called again with another texture") {
        clip_sprite_from_texture(
            entity, "other",
            SpriteClipRect{.x = 0, .y = 0, .width = 32, .height = 32});
        THEN("the new texture replaces the old one") {
          CHECK(entity.target<SpriteTexture>() == other);
          CHECK_FALSE(entity.has<SpriteTexture>(sheet));
        }
      }

      AND_WHEN("the texture is deleted") {
        sheet.destruct();
        THEN("the entity no longer refers to a texture") {
          CHECK_FALSE(entity.target<SpriteTexture>().is_valid());
        }
      }
    }
  }
}
