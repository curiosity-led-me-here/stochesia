#include "logic_render_control.h"
#include <cassert>
#include <iostream>
using namespace fe_tiles;
int main()
{
    Entity target{}; target.entity_id = 1; target.location = {2,3}; target.stats.HP = 12;
    Entity carrier{}; carrier.entity_id = 2; carrier.location = {3,3};
    LogicRenderControl renderer(8,10);
    renderer.bind(target, UnitVisual::Eirika);
    renderer.bind(carrier, UnitVisual::Soldier);
    renderer.sync_units({&target, &carrier});
    const auto occupancy = renderer.occupancy();
    renderer.begin_effect_route(target, MapEffectKind::Rescue, {{2,3},{3,3}});
    for (int tick = 0; tick < 8; ++tick)
    {
        assert(renderer.visible_unit_poses().size() == 2);
        renderer.tick_60hz();
    }
    assert(renderer.visible_unit_poses().size() == 1);
    assert(renderer.occupancy() == occupancy && target.location == std::vector<int>({2,3}));
    assert(renderer.take_completed_effect()->kind == MapEffectKind::Rescue);
    renderer.begin_effect_route(target, MapEffectKind::Drop, {{3,3},{4,3}});
    for (int i = 0; i < 8; ++i) renderer.tick_60hz();
    assert(renderer.visible_unit_poses().size() == 2);
    assert(renderer.visible_unit_poses().back().x == 4);
    // Only the caller commits the actual move.
    target.location = {4,3};
    renderer.sync_units({&target, &carrier});
    renderer.begin_warp(target, {4,3}, {7,6});
    for (int i = 0; i < 64; ++i) renderer.tick_60hz();
    assert(renderer.visible_unit_poses().size() == 1);
    for (int i = 64; i < 212; ++i) renderer.tick_60hz();
    assert(renderer.visible_unit_poses().size() == 2);
    assert(renderer.visible_unit_poses().back().x == 7);
    assert(target.location == std::vector<int>({4,3}) && target.stats.HP == 12);
    target.location = {7,6};
    renderer.sync_units({&target,&carrier});
    renderer.begin_recruitment(target, GuildColor::npc());
    assert(renderer.visible_unit_poses().back().color.scheme == GuildColor::Scheme::Npc);
    assert(target.group == nullptr);
    renderer.sync_units({&target,&carrier});
    renderer.begin_heal(target);
    renderer.tick_60hz(false);
    assert(renderer.map_effect()->tick == 0);
    bool rejected = false;
    try { renderer.sync_units({&target,&carrier}); } catch (const std::logic_error&) { rejected = true; }
    assert(rejected);
    for (int i = 0; i < 133; ++i) renderer.tick_60hz();
    renderer.begin_strike(carrier, target, StrikeOutcome::Hit);
    for (int i = 0; i < 38; ++i) renderer.tick_60hz();
    assert(!renderer.is_busy());
    renderer.begin_death(target);
    for (int i = 0; i < 47; ++i) renderer.tick_60hz();
    assert(renderer.visible_unit_poses().size() == 1 && target.alive);
    std::cout << "presentation integration, deduplication and gameplay immutability passed\n";
}
