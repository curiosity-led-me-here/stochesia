// Browser integration fixture. This file is only built by the integration test.
#include "web_game.h"
#include "web_renderer.h"
#include "entity_animation.h"
#include "pathfinder.h"

namespace {
struct World {
    Mapmaker map{maps::TerrainMap(3, std::vector<int>(5, TERRAIN_PLAINS))};
    Entity soldier{};
    fe_tiles::AnimationRenderer renderer;
    std::optional<fe_tiles::EntityAnimation> animation;

    World()
    {
        soldier.entity_id = 703;
        soldier.location = {0, 0};
        soldier.stats.HP = soldier.ogstats.HP = 21;
        renderer.load_map(map);
        animation = renderer.entity(soldier, fe_tiles::UnitVisual::Soldier);
        renderer.sync_units({&soldier});
        web::attach_renderer(&renderer);
    }
};
World& world()
{
    static World instance;
    return instance;
}
}

namespace game {
int width() { return 5; }
int height() { return 3; }
bool tick() { return false; }

void on_tile_pressed(int x, int y)
{
    auto& w = world();
    if (w.renderer.is_busy()) return;
    int col = w.soldier.location[0];
    int row = w.soldier.location[1];
    std::vector<std::vector<int>> route{{col,row}};
    while (col != x) {
        col += col < x ? 1 : -1;
        route.push_back({col,row});
    }
    while (row != y) {
        row += row < y ? 1 : -1;
        route.push_back({col,row});
    }
    if (route.size() < 2) return;
    w.soldier.location = {x,y};
    w.renderer.sync_units({&w.soldier});
    w.animation->play_committed_move(route);
}

void render()
{
    const auto& w = world();
    for (int y = 0; y < height(); ++y)
        for (int x = 0; x < width(); ++x)
            web::terrain(x, y, web::Terrain::plains);

    web::unit(w.soldier.entity_id, w.soldier.location[0], w.soldier.location[1], 0);
}
}
