#pragma once
#include "entity_animation.h"

namespace browser {
void register_unit_art();
void draw_idle_unit(const fe_tiles::UnitPose& pose, int frame);
void draw(const fe_tiles::AnimationRenderer& view, int frame, int cursor_x, int cursor_y);
}
