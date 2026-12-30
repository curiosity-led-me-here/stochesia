#include "game_data.h"
#include "integration.h"
#include "entity_data.h"
#include "entity_animation.h"
#include <cstdlib>
using namespace std;

struct PieceContainer
{
    Entity entity;
    vector<ItemID> weapons;
};

int get_dur(int id);
void setup(Entity& unit, vector<ItemID> id, Environment::ConfigureEnv& config, fe_tiles::AnimationRenderer& render, fe_tiles::UnitVisual visual);
void setup(Entity& unit, vector<ItemID> id, Environment::ConfigureEnv& config, fe_tiles::UnitVisual visual);
void set_unit_inventory(Entity& unit, vector<ItemID> id, Environment::ConfigureEnv& config);
void set_board(Environment& env, Environment::ConfigureEnv &config, vector<string> names, vector<PieceContainer> all_pieces);

namespace PieceSet
{
    vector<PieceContainer> set1();
}
