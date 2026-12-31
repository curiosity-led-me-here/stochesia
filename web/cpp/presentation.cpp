#include "presentation.h"
#include "map_effect_pixels.h"
#include <emscripten.h>

EM_JS(void, emit_sheet, (int id, const char* key, const char* move, const char* wait), {
    Module.sink.sheet(id, UTF8ToString(key), UTF8ToString(move), UTF8ToString(wait));
});
EM_JS(void, emit_pose, (int id, int visual, int palette, unsigned rgb, double x, double y,
                        int cell, int flip, int idle, double white, double opacity, int grey, int additive), {
    Module.sink.pose(id, visual, palette, rgb, x, y, cell, flip, idle, white, opacity, grey, additive);
});
EM_JS(void, emit_stamp, (double x, double y, int w, int h, int eva, int evb, const uint8_t* data), {
    Module.sink.stamp(x, y, w, h, eva, evb, HEAPU8.subarray(data, data + w * h * 4));
});
EM_JS(void, emit_health, (int id, double x, double y, double hp, int maximum), {
    Module.sink.health(id, x, y, hp, maximum);
});
EM_JS(void, emit_overlay, (int x, int y, int blue, int red), {
    Module.sink.overlay(x, y, blue, red);
});
EM_JS(void, emit_shake, (int x), { Module.sink.shake(x); });

namespace browser {
using namespace fe_tiles;

void register_unit_art()
{
    for (const UnitVisualInfo& art : all_unit_visuals())
        emit_sheet(static_cast<int>(art.visual), art.key.data(), art.move_png.data(), art.wait_png.data());
}

static void draw_sprite(const UnitPose& pose, int idle, double white, double opacity,
                        bool grey, bool additive)
{
    emit_pose(pose.entity_id, static_cast<int>(pose.visual), static_cast<int>(pose.color.scheme),
              pose.color.rgb, pose.x, pose.y, pose.sheet_cell, pose.flip_x, idle,
              white, opacity, grey, additive);
}

void draw_idle_unit(const UnitPose& pose, int frame)
{
    const int tick = frame % 72;
    const int idle = tick < 32 ? 0 : tick < 36 ? 1 : tick < 68 ? 2 : 1;
    draw_sprite(pose, idle, 0, 1, false, false);
}

static void draw_stamp(const EffectStamp& stamp)
{
    emit_stamp(stamp.x, stamp.y, stamp.width, stamp.height, stamp.eva, stamp.evb, stamp.rgba.data());
}

void draw(const AnimationRenderer& view, int frame, int cursor_x, int cursor_y)
{
    const auto& hit = view.hit_effect();
    const auto& effect = view.map_effect();
    emit_shake(hit ? hit->shake_x() : 0);
    const auto& blue = view.blue_tiles();
    const auto& red = view.red_tiles();
    for (size_t y = 0; y < blue.size(); ++y)
        for (size_t x = 0; x < blue[y].size(); ++x)
            if (blue[y][x] >= 0 || red[y][x] != 0)
                emit_overlay(x, y, blue[y][x] >= 0, red[y][x] != 0);

    for (auto pose : view.unit_poses()) {
        const bool hovering = pose.x == cursor_x && pose.y == cursor_y;
        int idle = -1;
        if (!view.is_busy() && pose.sheet_cell >= 12) {
            if (hovering) {
                const auto* program = map_unit_motion_program(pose.visual, 4);
                if (program && !program->steps.empty()) {
                    int period = 0;
                    for (const auto& step : program->steps) period += step.ticks;
                    if (period > 0) {
                        int tick = frame % period;
                        for (const auto& step : program->steps) {
                            if (tick < step.ticks) {
                                if (step.frame >= 16 && step.frame <= 18)
                                    pose.sheet_cell = 12 + step.frame - 16;
                                break;
                            }
                            tick -= step.ticks;
                        }
                    }
                }
            } else {
                const int tick = frame % 72;
                idle = tick < 32 ? 0 : tick < 36 ? 1 : tick < 68 ? 2 : 1;
            }
        }

        const double white = effect && effect->pose.entity_id == pose.entity_id ? effect->white
            : hit && hit->pose.entity_id == pose.entity_id ? hit->white_amount() : 0;
        draw_sprite(pose, idle, white, 1, view.turn_greyscale_enabled(pose.entity_id), false);
    }
    if (effect)
        for (const EffectStamp& stamp : map_effect_stamps(*effect))
            draw_stamp(stamp);
    for (const HealthBar& health : view.health_bars())
        emit_health(health.entity_id, health.x, health.y, health.displayed_hp, health.maximum_hp);
    for (const DeathEffect& death : view.death_effects())
        if (death.opacity() > 0)
            draw_sprite(death.pose, -1, death.white_amount(), death.opacity(), false, true);
    if (const auto& miss = view.miss_effect())
        if (const auto stamp = miss_effect_stamp(*miss))
            draw_stamp(*stamp);
}
}
