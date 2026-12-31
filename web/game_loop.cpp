#include "web_game.h"

// Fixture for the website. Replace these functions with your game loop.
namespace game {
namespace {
constexpr char map[8][13] = {
    "^FF..~~~.^FF",
    "FF.V..~~.FFF",
    "F.....~~..F.",
    "...~~+~.....",
    ".~~~...F.V..",
    "~~....FF....",
    "~....F...^^.",
    "....FF..^^..",
};

web::Terrain terrain_kind(char c)
{
    switch (c) {
        case 'F': return web::Terrain::forest;
        case '~': return web::Terrain::river;
        case '+': return web::Terrain::bridge;
        case 'V': return web::Terrain::village;
        case '^': return web::Terrain::rock;
        default: return web::Terrain::plains;
    }
}
}

int width() { return sizeof(map[0]) - 1; }
int height() { return sizeof(map) / sizeof(map[0]); }

void on_tile_pressed(int x, int y)
{
    // Pass {x, y} to your controller or read tile[y][x].
    (void)x;
    (void)y;
}

bool tick() { return false; }

void render()
{
    for (int y = 0; y < height(); ++y) {
        for (int x = 0; x < width(); ++x) {
            web::terrain(x, y, terrain_kind(map[y][x]));
        }
    }
    web::unit(101, 2, 3, 0);
    web::unit(102, 3, 5, 0);
    web::unit(201, 9, 2, 1);
    web::unit(202, 9, 5, 1);
}
}
