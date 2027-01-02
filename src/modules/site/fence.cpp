#include "fence.h"
#include "modules/engine/render.h"

namespace {
constexpr const char *FENCE_TILESET = "Tilesets::site_fence";

void buildFence(flecs::entity site_e, const Site &site) {
  site_e.children([](flecs::entity child) {
    if (child.has<Fence>()) {
      child.destruct();
    }
  });

  auto world = site_e.world();
  auto tileset = world.lookup(FENCE_TILESET);
  if (!tileset.is_valid()) {
    return;
  }
  for (const auto &cell : fenceAround(site)) {
    Transform transform;
    transform.relativePosition = {
        .x = static_cast<float>(cell.x * SITE_CELL_SIZE),
        .y = static_cast<float>(cell.y * SITE_CELL_SIZE)};
    world.entity()
        .child_of(site_e)
        .add<Fence>()
        .set<Tile>(tileset, {.index = static_cast<uint32_t>(cell.piece)})
        .set<Transform>(transform);
  }
}
} // namespace

std::vector<FenceCell> fenceAround(const Site &site) {
  const int right = site.width;
  const int bottom = site.height;

  std::vector<FenceCell> cells;
  cells.push_back({.x = -1, .y = -1, .piece = FencePiece::TopLeft});
  for (int x = 0; x < right; ++x) {
    cells.push_back({.x = x, .y = -1, .piece = FencePiece::Horizontal});
  }
  cells.push_back({.x = right, .y = -1, .piece = FencePiece::TopRight});

  for (int y = 0; y < bottom; ++y) {
    cells.push_back({.x = -1, .y = y, .piece = FencePiece::Vertical});
    cells.push_back({.x = right, .y = y, .piece = FencePiece::Vertical});
  }

  cells.push_back({.x = -1, .y = bottom, .piece = FencePiece::BottomLeft});
  for (int x = 0; x < right; ++x) {
    cells.push_back({.x = x, .y = bottom, .piece = FencePiece::Horizontal});
  }
  cells.push_back({.x = right, .y = bottom, .piece = FencePiece::BottomRight});
  return cells;
}

void registerFence(flecs::world &world) {
  world.component<Fence>();

  world.observer<const Site>("Build Site Fence")
      .event(flecs::OnSet)
      .each(buildFence);
}
