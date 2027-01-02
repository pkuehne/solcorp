#include "border.h"
#include "connector.h"
#include "modules/engine/render.h"
#include <algorithm>

namespace {
constexpr double NORTH_SOUTH_DEG = 90.0;
constexpr double EAST_WEST_DEG = 0.0;

void buildBorder(flecs::entity site_e, const Site &site) {
  site_e.children([](flecs::entity child) {
    if (child.has<Border>()) {
      child.destruct();
    }
  });

  auto world = site_e.world();
  auto border = site_e.target<SiteBorder>();
  auto tileset = border.target<BorderTiles>();
  const auto *tiles = border.try_get<BorderTiles>(tileset);
  if (tiles == nullptr) {
    return;
  }
  auto connector = border.target<EntranceConnector>();
  const auto openings = borderOpenings(site_e);
  for (const auto &cell : borderAround(site)) {
    Transform transform;
    transform.relativePosition = {
        .x = static_cast<float>(cell.x * SITE_CELL_SIZE),
        .y = static_cast<float>(cell.y * SITE_CELL_SIZE)};
    auto piece =
        world.entity().child_of(site_e).add<Border>().set<Transform>(transform);
    if (std::ranges::find(openings, cell) != openings.end()) {
      piece.is_a(connector)
          .add<TilesetEmbellishments>(border.target<EntranceTileset>())
          .set<ConnectorTile>(
              {.variant = ConnectorVariant::Straight,
               .rotation_deg = cell.piece == BorderPiece::Horizontal
                                   ? NORTH_SOUTH_DEG
                                   : EAST_WEST_DEG});
    } else {
      piece.set<Tile>(
          tileset, {.index = tiles->index.at(static_cast<size_t>(cell.piece))});
    }
  }
}
} // namespace

std::vector<BorderCell> borderAround(const Site &site) {
  const int right = site.width;
  const int bottom = site.height;

  std::vector<BorderCell> cells;
  cells.push_back({.x = -1, .y = -1, .piece = BorderPiece::TopLeft});
  for (int x = 0; x < right; ++x) {
    cells.push_back({.x = x, .y = -1, .piece = BorderPiece::Horizontal});
  }
  cells.push_back({.x = right, .y = -1, .piece = BorderPiece::TopRight});

  for (int y = 0; y < bottom; ++y) {
    cells.push_back({.x = -1, .y = y, .piece = BorderPiece::Vertical});
    cells.push_back({.x = right, .y = y, .piece = BorderPiece::Vertical});
  }

  cells.push_back({.x = -1, .y = bottom, .piece = BorderPiece::BottomLeft});
  for (int x = 0; x < right; ++x) {
    cells.push_back({.x = x, .y = bottom, .piece = BorderPiece::Horizontal});
  }
  cells.push_back({.x = right, .y = bottom, .piece = BorderPiece::BottomRight});
  return cells;
}

BorderCell entranceCell(const Site &site, const Entrance &entrance) {
  switch (entrance.side) {
  case BorderSide::Top:
    return {.x = entrance.offset, .y = -1, .piece = BorderPiece::Horizontal};
  case BorderSide::Right:
    return {
        .x = site.width, .y = entrance.offset, .piece = BorderPiece::Vertical};
  case BorderSide::Bottom:
    return {.x = entrance.offset,
            .y = site.height,
            .piece = BorderPiece::Horizontal};
  case BorderSide::Left:
    break;
  }
  return {.x = -1, .y = entrance.offset, .piece = BorderPiece::Vertical};
}

std::vector<BorderCell> borderOpenings(flecs::entity site) {
  const auto *size = site.try_get<Site>();
  const auto *entrances = site.try_get<SiteEntrances>();
  auto border = site.target<SiteBorder>();
  if (size == nullptr || entrances == nullptr || !border.is_valid() ||
      !border.has<EntranceConnector>(flecs::Wildcard)) {
    return {};
  }

  std::vector<BorderCell> cells;
  cells.reserve(entrances->entrances.size());
  for (const auto &entrance : entrances->entrances) {
    cells.push_back(entranceCell(*size, entrance));
  }
  return cells;
}

void registerBorder(flecs::world &world) {
  world.component<Border>();
  world.component<SiteBorder>().add(flecs::Exclusive);
  world.component<SiteEntrances>();
  world.component<BorderTiles>().add(flecs::Exclusive);
  world.component<EntranceConnector>().add(flecs::Exclusive);
  world.component<EntranceTileset>().add(flecs::Exclusive);

  world.observer<const Site>("Build Site Border")
      .with<SiteBorder>(flecs::Wildcard)
      .event(flecs::OnSet)
      .each(buildBorder);
}
