#include "web_game.h"
#include "web_renderer.h"
#include "presentation.h"
#include <emscripten.h>
#include <cmath>

EM_JS(void, emit_terrain, (int x, int y, int kind), {
    Module.sink.terrainTile(x, y, kind);
});
EM_JS(void, emit_unit_location, (int id, double x, double y, int team), {
    Module.sink.unitLocation(id, x, y, team);
});
EM_JS(void, emit_input_receipt, (int x, int y, unsigned number), {
    Module.sink.confirmInput(x, y, number);
});

namespace {
unsigned input_count = 0;
unsigned frame = 0;
fe_tiles::AnimationRenderer* game_renderer = nullptr;
std::vector<fe_tiles::UnitPose> submitted_units;

fe_tiles::GuildColor color_for_team(int team)
{
    switch (team) {
        case 1: return fe_tiles::GuildColor::enemy();
        case 2: return fe_tiles::GuildColor::npc();
        case 3: return fe_tiles::GuildColor::fourth();
        default: return fe_tiles::GuildColor::player();
    }
}
}

namespace web {
void attach_renderer(fe_tiles::AnimationRenderer* renderer)
{
    game_renderer = renderer;
}

void terrain(int x, int y, Terrain kind)
{
    emit_terrain(x, y, static_cast<int>(kind));
}

void unit(int id, double x, double y, int team)
{
    if (!std::isfinite(x) || !std::isfinite(y)) return;
    emit_unit_location(id, x, y, team);
    if (game_renderer) return;

    fe_tiles::UnitPose pose;
    pose.entity_id = id;
    pose.visual = team == 1 ? fe_tiles::UnitVisual::ArmorKnight : fe_tiles::UnitVisual::Soldier;
    pose.color = color_for_team(team);
    pose.x = x;
    pose.y = y;
    submitted_units.push_back(pose);
}
}

extern "C" {
EMSCRIPTEN_KEEPALIVE int board_width() { return game::width(); }
EMSCRIPTEN_KEEPALIVE int board_height() { return game::height(); }

EMSCRIPTEN_KEEPALIVE void render_board()
{
    submitted_units.clear();
    game::render();
}

EMSCRIPTEN_KEEPALIVE void render_game_units(int cursor_x, int cursor_y)
{
    if (game_renderer) {
        browser::draw(*game_renderer, frame % 7200, cursor_x, cursor_y);
        return;
    }
    for (const auto& pose : submitted_units)
        browser::draw_idle_unit(pose, frame % 72);
}

EMSCRIPTEN_KEEPALIVE int advance_frame()
{
    ++frame;
    if (game_renderer) game_renderer->tick_60hz();
    return game::tick() ? 1 : 0;
}

EMSCRIPTEN_KEEPALIVE void reset_input() { input_count = 0; }

EMSCRIPTEN_KEEPALIVE void receive_tile_click(int x, int y)
{
    if (x < 0 || x >= game::width() || y < 0 || y >= game::height()) return;
    game::on_tile_pressed(x, y);
    emit_input_receipt(x, y, ++input_count);
}
}
