#include <cassert>
#include <cmath>

#include "occupancy_overlay.h"

int main()
{
    fe_tiles::OccupancyGrid occupancy(4, std::vector<int>(6, 0));
    occupancy[1][1] = 7;

    fe_tiles::SpriteLayer sprites(occupancy);
    sprites.register_unit(7, fe_tiles::UnitVisual::Eirika);
    assert(!sprites.moving_pose().has_value());

    const std::vector<fe_tiles::Cell> route = {
        {1, 1}, {2, 1}, {3, 1},
    };
    assert(sprites.begin_move(7, route));

    const auto starting_pose = sprites.moving_pose();
    assert(starting_pose.has_value());
    assert(starting_pose->entity_id == 7);
    assert(starting_pose->x == 1.0);
    assert(starting_pose->y == 1.0);

    sprites.tick_fe_frame();
    const auto interpolated_pose = sprites.moving_pose();
    assert(interpolated_pose.has_value());
    assert(interpolated_pose->x > 1.0 && interpolated_pose->x < 2.0);
    assert(interpolated_pose->y == 1.0);

    while (sprites.is_animating())
    {
        sprites.tick_fe_frame();
    }
    assert(!sprites.moving_pose().has_value());

    const auto completed = sprites.take_completed_move();
    assert(completed.has_value());
    assert(completed->entity_id == 7);
    assert(completed->from.x == 1 && completed->from.y == 1);
    assert(completed->to.x == 3 && completed->to.y == 1);
}
