#include "occupancy_overlay.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace fe_tiles;
int main()
{
    UnitPose a{1, UnitVisual::Soldier, GuildColor::player(), 2, 3, 0, true};
    UnitPose b{2, UnitVisual::Soldier, GuildColor::enemy(), 3, 3, 0, false};
    CombatPresentation animation;
    BattleWindow strike;
    animation.begin(strike, a, b);
    assert(animation.attack_effect()->pose.x == 2.0625);
    for (int i = 1; i <= 6; ++i) animation.tick_fe_frame();
    assert(animation.hit_effect()->tick == 0);
    assert(animation.hit_effect()->white_amount() == 1);
    assert(animation.hit_effect()->pose.sheet_cell == b.sheet_cell);
    assert(animation.attack_effect()->pose.x == 2.25);
    for (int i = 7; i < 30; ++i) animation.tick_fe_frame(true);
    assert(animation.attack_effect()->pose.x == 2.25); // hold for HP
    animation.tick_fe_frame(false);
    assert(animation.attack_effect()->pose.x == 2.1875);
    for (int i = 0; i < 23; ++i) animation.tick_fe_frame();
    assert(!animation.is_presenting());

    animation.begin_death(b);
    assert(animation.death_effects().front().opacity() == 1);
    for (int i = 0; i < 16; ++i) animation.tick_fe_frame();
    assert(animation.death_effects().front().opacity() == .5);
    animation.tick_fe_frame();
    assert(animation.death_effects().front().white_amount() == 0);
    for (int i = 17; i < 32; ++i) animation.tick_fe_frame();
    assert(animation.death_effects().front().opacity() == 0);
    assert(animation.is_presenting()); // script's post-fade hold
    for (int i = 32; i < 47; ++i) animation.tick_fe_frame();
    assert(!animation.is_presenting());

    HitEffect critical{b, 1, true};
    assert(critical.white_amount() == 1);
    critical.tick = 3; assert(critical.white_amount() == 0);
    critical.tick = 12; assert(critical.shake_x() == 2);
    critical.tick = 13; assert(critical.shake_x() == -2);
    critical.tick = 32; assert(critical.white_amount() == 0);
    strike.strike_outcome = StrikeOutcome::Miss;
    animation.begin(strike, a, b);
    for (int i = 0; i < 6; ++i) animation.tick_fe_frame();
    assert(animation.miss_effect()->tick == 0);
    for (int i = 0; i < 27; ++i) animation.tick_fe_frame();
    assert(animation.miss_effect()->tick == 27);
    animation.tick_fe_frame();
    assert(!animation.miss_effect());
    std::cout << "combat animation timelines passed\n";
}
