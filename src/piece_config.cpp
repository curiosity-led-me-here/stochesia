#include "game_data.h"
#include "integration.h"
#include "entity_data.h"
#include "entity_animation.h"
#include "piece_config.h"
#include "placement_algo.h"
#include <cstdlib>
using namespace std;

int get_dur(int id)
{
    return get_weapon(Armory, id).DUR;
}

void setup(Entity& unit, vector<ItemID> id, Environment::ConfigureEnv& config, fe_tiles::AnimationRenderer& render, fe_tiles::UnitVisual visual)
{
    if (id.size() > 4)
    {
	throw invalid_argument("Too many weapons!");
    }
    for (int i=0; i < id.size(); i++)
    {
	unit.inventory.slot[i] = {id[i], get_dur(id[i])};
    }
    unit.inventory.slot[4] = {VULNERARY, 3};
    unit.inventory.EquippedSlot = 0;
    config.configure_render(unit, render, visual);
}

void setup(Entity& unit, vector<ItemID> id, Environment::ConfigureEnv& config, fe_tiles::UnitVisual visual)
{
    if (id.size() > 4)
    {
	throw invalid_argument("Too many weapons!");
    }
    for (int i=0; i < id.size(); i++)
    {
	unit.inventory.slot[i] = {id[i], get_dur(id[i])};
    }
    unit.inventory.slot[4] = {VULNERARY, 3};
    unit.inventory.EquippedSlot = 0;
}

void set_unit_inventory(Entity& unit, vector<ItemID> id, Environment::ConfigureEnv& config)
{
    if (id.size() > 4)
    {
	throw invalid_argument("Too many weapons!");
    }
    if (!id.empty())
    {
        for (int i=0; i < id.size(); i++)
        {
            unit.inventory.slot[i] = {id[i], get_dur(id[i])};
        }
    }
    unit.inventory.slot[4] = {VULNERARY, 3};
    unit.inventory.EquippedSlot = 0;
}


void set_board(Environment& env, Environment::ConfigureEnv &config, vector<string> names, vector<PieceContainer> all_pieces)
{
    // Guild setup
    for (int i=0; i < names.size(); i++) { config.add_guild(names[i], i+1); }

    // Piece set
    int guild_count = env.guilds.size();
    int next_entity_id = 1;
    for (int i=0; i < guild_count; i++)
    {
        for (PieceContainer unit : all_pieces)
        {
            Entity& P = config.configure_entity(unit.entity, next_entity_id++, env.guilds[i]);
            set_unit_inventory(P, unit.weapons, config);
        }
    }

    // Setup the board
    int unit_count = env.guilds[0].members.size();
    vector<vector<vector<int>>> output_coord = run_piece_placement_algorithm(env, unit_count, 5);
    for (int team=0; team < env.guilds.size(); team++)
    {
	for (int i=0; i < unit_count; i++)
	{
	    Entity& unit = *env.guilds[team].members[i];
	    vector<int> loc = output_coord[team][i];
	    config.configure_entity_location(unit, loc);
	}
    }
}

vector<PieceContainer> PieceSet::set1()
{
    return {
        {entities::King(), {}},
        
    };
}
