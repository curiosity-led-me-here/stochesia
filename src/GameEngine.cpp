#include "GameEngine.h"
using namespace std;

GameActions::GameActions(Environment& env) : env(env) {};

//---------------------- OVERLOAD BLOCK ----------------------

bool GameActions::is_guild_defeated(int idx)
{
    Guild& guild = env.guilds[idx];
    for (const Entity* mem : guild.members)
        if (mem != nullptr && mem->alive)
            return false;
    return true;
}

bool GameActions::is_guild_defeated(Guild& guild)
{
    for (const Entity* mem : guild.members)
        if (mem != nullptr && mem->alive)
            return false;
    return true;
}


// ----------------- HELPERS ----------------------

int GameActions::get_active_guild_index()
{ return active_guild_index; }

bool GameActions::get_done()
{ return done; }

bool GameActions::phase_done()
{
    Guild& team = env.guilds[active_guild_index];
    for (Entity* unit : team.members)
    {
        if (unit->alive && unit->turn)
            return false;
    }
    return true;
}

vector<Guild*> GameActions::guilds_undefeated()
{
    vector<Guild*> out;
    for (Guild& team : env.guilds)
        if (!is_guild_defeated(team)) {out.push_back(&team);}
    return out;
}
    
void GameActions::finish_action(int unit_id)
{
    Entity& player = env.units().get_unit(unit_id);
    player.turn = false;
    if (::game_over(env.guilds))
    {
        done = true;
        return;
    }
    if (phase_done())
    {
        int prev_guild_idx = active_guild_index;
        for (int offset=0; offset < env.guilds.size(); offset++)
        {
            active_guild_index = (active_guild_index + 1) % env.guilds.size();
            if (!is_guild_defeated(active_guild_index))
                break;
        }
        if (prev_guild_idx == active_guild_index)
            throw invalid_argument("Logic error: finish_move shouldve already filtered out Game Over scenario!");
        
        Guild& team = env.guilds[prev_guild_idx];
        for (Entity* unit : team.members)
            unit->turn = true;

// unit turns are by default true which means if guild index gets mutated somehow, even non-phase guilds could then move. Might need to change unit->turn = false globally and then grant moves to the current guild.   
    }
}

bool GameActions::whether_in_range(vector<vector<int>> standing_attack_range, int query_entity_id)
{
    bool out = false;
    Entity& selected_unit = env.units().get_unit(query_entity_id);
    for (Entity* candidate : env.units().live_units())
    {
        if (candidate == &selected_unit || candidate->group == selected_unit.group)
            continue;
        const int x = candidate->location[0];
        const int y = candidate->location[1];

        if (standing_attack_range[y][x] == 1)
            return true;
    }
    return out;
}

vector<vector<int>> GameActions::threaten_range(int unit_id)
// 0: attackable -1: not attackable
{
    Entity& unit = env.units().get_unit(unit_id);
    env.map().attack_range(unit);
    return unit.attack_range;
}

vector<vector<int>> GameActions::standing_attack_range(int unit_id, int weapon_id)
{
    vector<vector<int>> final_range;
    Entity unit = env.units().get_unit(unit_id);
    Weapon weapon = get_weapon(Armory, weapon_id);
    return env.map().standing_attack_range(unit, weapon.MINRG, weapon.MAXRG);
}

int GameActions::eligible_weapon(int unit_id)
{
    Entity& selected_unit = env.units().get_unit(unit_id);
    int new_slot = selected_unit.inventory.EquippedSlot;
    for (int offset=1; offset < 6; offset++)
    {
        new_slot = (selected_unit.inventory.EquippedSlot+offset) % 5;
        if (is_weapon(selected_unit.inventory.slot[new_slot].ID) &&
            weapon_affinity(selected_unit, get_weapon(Armory, selected_unit.inventory.slot[new_slot].ID)) &&
            whether_in_range(env.map().standing_attack_range(selected_unit, get_weapon(Armory, selected_unit.inventory.slot[new_slot].ID).MINRG, get_weapon(Armory, selected_unit.inventory.slot[new_slot].ID).MAXRG), unit_id))
            return new_slot;
    }
    return new_slot;
}

//---------------------- EVOLUTION RULES ----------------------

vector<vector<int>> GameActions::Move(const int player_id, const vector<int>& coords)
{
    Entity& unit = env.units().get_unit(player_id);
    if (unit.group->guild_id != env.guilds[active_guild_index].guild_id || !unit.turn) { return {}; }
    
    vector<int> offset = {
        coords[0] - unit.location[0],
        coords[1] - unit.location[1]
    };

    // Render move updates the board by calling 
    vector<vector<int>> route = env.map().render_move(unit, offset);
    finish_action(player_id);
    return route;
}

vector<sequence> GameActions::Battle(int attacker_id, int defender_id)
{
    Entity& atker = env.units().get_unit(attacker_id);
    Entity& dfender = env.units().get_unit(defender_id);
    
    // Friendly fire off:
    if (atker.group->guild_id == dfender.group->guild_id) { return {}; }
    // Attacker should have turn and his guild phase:
    if (atker.group->guild_id != env.guilds[active_guild_index].guild_id || !atker.turn) { return {}; }
    vector<sequence> out = battle(atker, dfender, env.map());
    finish_action(attacker_id);
    return out;
}

void GameActions::EndTurn(int unit_id) { finish_action(unit_id); }

void GameActions::StaffHeal(const int healer_id, const int unit_id, const int invslot)
{
    Entity& healer = env.units().get_unit(healer_id);
    Entity& unit = env.units().get_unit(unit_id);
    ItemID& staff_id = healer.inventory.slot[invslot].ID;
    Healer staff = get_heal(HealingData, staff_id);
    if (staff_id <= -5 || staff_id >= -1) { return; }
    vector<vector<int>> range = env.map().standing_attack_range(unit, staff.MINRNG, staff.MAXRNG);
    if (range[unit.location[1]][unit.location[0]] != 1) return;
    if (Heal(healer, unit, invslot))
        finish_action(healer_id);
}

void GameActions::UseItem(const int unit_id, const int invslot)
{
    Entity& unit = env.units().get_unit(unit_id);
    ItemID& item = unit.inventory.slot[invslot].ID;
    if (item >= -4) { return; }
    if (item <= -6)
        if (Heal(unit, invslot))
            finish_action(unit_id);
}

