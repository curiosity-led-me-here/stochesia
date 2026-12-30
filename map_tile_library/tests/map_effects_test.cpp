#include "map_effects.h"
#include "map_effect_pixels.h"
#include <cassert>
#include <iostream>
using namespace fe_tiles;
int main()
{
    UnitPose unit{1, UnitVisual::Eirika, GuildColor::enemy(), 2, 3};
    MapEffectPresentation effects;
    effects.heal(unit, HealStyle::Heal);
    assert(map_effect_stamps(*effects.frame()).empty());
    for (int i = 0; i < 33; ++i) effects.tick();
    auto stamps = map_effect_stamps(*effects.frame());
    assert(stamps.size() == 1 && stamps[0].width == 48 && stamps[0].eva == 1);
    assert(stamps[0].rgba.size() == 48*48*4);
    for (int i = 33; i < 92; ++i) effects.tick();
    effects.tick(true);
    assert(effects.frame()->tick == 93 && effects.busy()); // HP gate, art still advances
    for (int i = 0; i < 41; ++i) effects.tick();
    assert(!effects.busy() && effects.take_completed());
    assert(!effects.take_completed());

    effects.heal(unit, HealStyle::Recover);
    for (int i = 0; i < 150; ++i) effects.tick(true);
    assert(effects.busy() && map_effect_stamps(*effects.frame()).empty());
    for (int i = 0; i < 41; ++i) effects.tick(false);
    assert(!effects.busy());

    effects.warp(unit, {2,3}, {7,6});
    for (int i = 0; i < 42; ++i) effects.tick();
    assert(effects.frame()->visible && effects.frame()->white == 0);
    for (int i = 42; i < 50; ++i) effects.tick();
    assert(effects.frame()->white == 1);
    for (int i = 50; i < 64; ++i) effects.tick();
    assert(!effects.frame()->visible);
    for (int i = 64; i < 72; ++i) effects.tick();
    assert(!effects.frame()->visible && effects.frame()->pose.x == 7);
    for (int i = 72; i < 154; ++i) effects.tick();
    assert(effects.frame()->visible && effects.frame()->white == 1);
    for (int i = 154; i < 212; ++i) effects.tick();
    assert(!effects.busy() && effects.frame()->pose.x == 7 && effects.frame()->white == 0);

    for (auto kind : {MapEffectKind::Rescue, MapEffectKind::Drop, MapEffectKind::Transfer})
    {
        effects.route(kind, unit, {{2,3},{3,3}});
        effects.tick();
        assert(effects.frame()->pose.x == 2.125);
        for (int i = 1; i < 8; ++i) effects.tick();
        assert(!effects.busy());
        assert(effects.frame()->visible == (kind == MapEffectKind::Drop));
        assert(effects.take_completed()->destination.x == 3);
    }
    effects.route(MapEffectKind::Reinforcement, unit, {{-1,3},{0,3},{1,3},{2,3}});
    for (int i = 0; i < 24; ++i) effects.tick();
    assert(!effects.busy() && effects.frame()->visible && effects.frame()->pose.x == 2);
    effects.recruit(unit, GuildColor::player());
    assert(!effects.busy() && effects.frame()->pose.color.scheme == GuildColor::Scheme::Player);
    assert(effects.take_completed()->kind == MapEffectKind::Recruitment);
    effects.trade(unit);
    assert(!effects.busy() && !effects.frame());
    assert(effects.take_completed()->kind == MapEffectKind::Trade);
    bool rejected = false;
    try { effects.route(MapEffectKind::Rescue, unit, {{2,3},{4,3}}); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected && !effects.busy());
    for (int t = 0; t < 28; ++t)
    {
        const auto stamp = miss_effect_stamp({2, 3, t});
        assert(stamp && stamp->rgba.size() == 80*32*4);
    }
    assert(!miss_effect_stamp({2, 3, 28}));
    // Exercise every raster frame under ASan/UBSan, including palette wrap
    // and both warp TSA banks. Transient art vanishes after its last frame.
    for (auto kind : {MapEffectKind::Heal, MapEffectKind::Warp})
        for (int style = 0; style < 3; ++style)
            for (int t = 0; t < 220; ++t)
            {
                MapEffectFrame f{kind, unit, {2,3}, {7,6}, t};
                f.heal_style = static_cast<HealStyle>(style);
                for (const auto& stamp : map_effect_stamps(f))
                {
                    assert(stamp.eva >= 0 && stamp.eva <= 16 && stamp.evb >= 0 && stamp.evb <= 16);
                    assert(stamp.rgba.size() == static_cast<size_t>(stamp.width*stamp.height*4));
                }
            }
    std::cout << "heal, warp, rescue/drop/transfer, entrance, recruitment and trade checks passed\n";
}
