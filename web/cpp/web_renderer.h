#pragma once

namespace fe_tiles { class AnimationRenderer; }

namespace web {
// Use a game-owned renderer for the board. The host advances it once before
// each game::tick(). Keep it alive until detached with nullptr.
void attach_renderer(fe_tiles::AnimationRenderer* renderer);
}
