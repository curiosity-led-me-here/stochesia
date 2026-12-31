# Stochesia unified browser build

Start the local asset server.

```sh
cd web
STOCHESIA_PORT=8042 node serve.mjs
```

Open [the board](http://127.0.0.1:8042/#board). The website loads `stochesia-binary.js`, which embeds one WebAssembly module containing the game loop, input bridge, and C++ animation renderer. The server reads sprite sheets, palettes, and map tiles from the existing local library.

## Game loop

The browser calls `game::on_tile_pressed(int x, int y)` with absolute, zero-based board coordinates. Keep using `grid[y][x]`. The callbacks in `web_game.h` are the same as in the previous build. The supplied `game_loop.cpp` is the original site fixture. The normal board shows whatever units it publishes via `web::unit()`.

Animation previews have their own presentation state in the same module. **Back to game view** shows the current game board again.

## Connect an existing renderer

In the code that sets up your game, load the map in your `AnimationRenderer`, bind your units, sync the renderer, and attach it to the browser host.

```cpp
#include "web_renderer.h"

// After the game has loaded and bound its animation renderer
web::attach_renderer(&renderer);
```

Keep the renderer alive while attached. Call `web::attach_renderer(nullptr)` before replacing or destroying it. The browser ticks the attached renderer immediately before each `game::tick()`. That callback can check for completion. The browser draws the resulting poses directly from the attached renderer, including fractional positions during movement, hit and death frames, and map effects. Keep using `web::terrain()` for terrain and `web::unit()` for coordinate labels. The browser draws those submitted units as idle sprites when no renderer is attached.

## Build with your own loop

With Emscripten active, keep your game loop in your own folder and pass its path to the build. List any extra C++ source files after the repository path.

```sh
GAME_LOOP_CPP=/absolute/path/to/your_web_loop.cpp \
  bash build.sh .. /absolute/path/to/any_extra.cpp
```

The bundled build already runs without Emscripten installed. Emscripten is needed only to rebuild the C++ module. That build compiles the portable C++ sources and uses Canvas 2D for drawing.

The existing `src/GameLoop.cpp` currently defines a native `main()`. It does not yet implement the browser callbacks declared in `web_game.h`, so passing it as `GAME_LOOP_CPP` by itself will not connect the game.

## Verification

`test-browser.mjs` checks the bundled site, single Wasm module, coordinate input, and animation previews. A second build can set `GAME_LOOP_CPP=cpp/test_connected_loop.cpp` and `STOCHESIA_WEB_OUTPUT` to an independent bundle path. Start a separate server using that path as `STOCHESIA_WEB_BUNDLE` and run the browser test with `STOCHESIA_TEST_CONNECTED=1` and `STOCHESIA_TEST_URL` set to that server. The test clicks a tile and checks that the game-owned renderer animates the same unit to that coordinate.
