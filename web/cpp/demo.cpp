#include "presentation.h"
#include "terrain_transition.h"
#include "pathfinder.h"
#include <emscripten.h>

EM_JS(void, emit_tile_change, (int x, int y, int visual, double opacity), {
    Module.sink.tileChange(x, y, visual, opacity);
});

namespace {
using namespace fe_tiles;

enum class Demo {
    Move, Hit, Critical, Miss, Wait, Death, Heal, Mend, Recover, Warp,
    Rescue, Drop, Transfer, Trade, EdgeEntrance, BuildingEntrance, Recruit,
    Village, Battle, Greyscale
};

struct Scene {
    Mapmaker map{maps::TerrainMap(8, vector<int>(12, TERRAIN_PLAINS))};
    Entity soldier{}, knight{};
    AnimationRenderer view;
    optional<EntityAnimation> first, second;
    browser::TerrainTransition terrain_transition;
    int frame = 0, battle_round = -1, gap = 0;

    explicit Scene(UnitVisual visual)
    {
        soldier.entity_id = 101;
        knight.entity_id = 201;
        soldier.location = {3, 3};
        knight.location = {4, 3};
        soldier.ogstats.HP = knight.ogstats.HP = 30;
        soldier.stats.HP = 12;
        knight.stats.HP = 30;
        view.load_map(map);
        first = view.entity(soldier, visual, GuildColor::player());
        second = view.entity(knight, UnitVisual::ArmorKnight, GuildColor::enemy());
        view.sync_units({&soldier, &knight});
    }

    void start(Demo action)
    {
        switch (action) {
            case Demo::Move:
                soldier.location = {3, 6};
                view.sync_units({&soldier, &knight});
                first->play_committed_move({{3,3}, {3,4}, {3,5}, {3,6}});
                break;
            case Demo::Hit: first->dash(knight, 19); break;
            case Demo::Critical: first->critical(knight, 4); break;
            case Demo::Miss: first->miss(knight); break;
            case Demo::Wait: first->wait(knight); break;
            case Demo::Death: second->death(); break;
            case Demo::Heal: first->heal(28); break;
            case Demo::Mend: first->heal(28, HealStyle::Mend); break;
            case Demo::Recover: first->heal(30, HealStyle::Recover); break;
            case Demo::Warp: first->warp({3,3}, {8,5}); break;
            case Demo::Rescue: first->rescue_into({4,3}); break;
            case Demo::Drop: first->drop_from({4,3}, {4,4}); break;
            case Demo::Transfer: first->transfer({4,3}, {5,3}); break;
            case Demo::Trade: first->trade_with(knight); break;
            case Demo::EdgeEntrance: first->enter({{-1,3},{0,3},{1,3},{2,3},{3,3}}); break;
            case Demo::BuildingEntrance: first->enter({{3,1},{3,2},{3,3}}); break;
            case Demo::Recruit: second->recruit(GuildColor::player()); break;
            case Demo::Village: terrain_transition.begin({{3,1,6}}); break;
            case Demo::Battle: first->dash(knight, 18); battle_round = 0; gap = 20; break;
            case Demo::Greyscale: first->turn_greyscale(); break;
        }
    }

    void tick()
    {
        ++frame;
        view.tick_60hz();
        terrain_transition.tick();
        if (battle_round < 0 || view.is_busy()) return;
        if (battle_round == 3) { battle_round = -1; return; }
        if (gap-- > 0) return;
        gap = 20;
        switch (++battle_round) {
            case 1: second->miss(soldier); break;
            case 2: first->critical(knight, 0); break;
            case 3: second->death(); break;
        }
    }

    bool busy() const { return view.is_busy() || battle_round >= 0 || terrain_transition.busy(); }
};

unique_ptr<Scene> demo;
UnitVisual selected_visual = UnitVisual::Soldier;
}

extern "C" {
EMSCRIPTEN_KEEPALIVE void animation_init()
{
    browser::register_unit_art();
    demo = make_unique<Scene>(selected_visual);
}

EMSCRIPTEN_KEEPALIVE int animation_choose_visual(int id)
{
    for (const auto& visual : all_unit_visuals()) {
        if (static_cast<int>(visual.visual) != id) continue;
        selected_visual = visual.visual;
        demo = make_unique<Scene>(selected_visual);
        return 1;
    }
    return 0;
}

EMSCRIPTEN_KEEPALIVE int animation_start(int action)
{
    if (action < 0 || action > static_cast<int>(Demo::Greyscale)) return 0;
    demo = make_unique<Scene>(selected_visual);
    demo->start(static_cast<Demo>(action));
    return 1;
}

EMSCRIPTEN_KEEPALIVE void animation_tick() { demo->tick(); }
EMSCRIPTEN_KEEPALIVE int animation_busy() { return demo->busy(); }
EMSCRIPTEN_KEEPALIVE int animation_village_frame() { return demo->terrain_transition.frame(); }
EMSCRIPTEN_KEEPALIVE void animation_draw(int x, int y)
{
    for (const auto& tile : demo->terrain_transition.changes())
        emit_tile_change(tile.x, tile.y, tile.visual_id, demo->terrain_transition.opacity());
    browser::draw(demo->view, demo->frame, x, y);
}
}
