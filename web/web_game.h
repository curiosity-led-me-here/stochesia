#pragma once

namespace web {
enum class Terrain : int { plains, forest, river, bridge, village, rock };

// Call these from render(). Tile positions are integer board coordinates.
// Unit positions may be fractional for animation.
void terrain(int x, int y, Terrain kind);
void unit(int entity_id, double x, double y, int team);
}

namespace game {
int width();
int height();
void on_tile_pressed(int x, int y);
void render();

// Called at 60 Hz when the board is visible. Return true to redraw.
bool tick();
}
