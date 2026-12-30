#include "game_data.h"
#include "integration.h"
#include <cstdlib>
#include "pathfinder.h"

enum Action
{
    Move,
    Attack,
    EndTurn,
};

class GameActions
{
private:
    Environment env;
    int active_guild_index = 0;
    bool done = false;
    int winner_guild_index = -1;

public:
    GameActions(maps::MapRecipe recipe);
    int get_active_guild_index();
    bool get_done();
    
    // -------------------Update Rules-------------------
    vector<vector<int>> Move(const int player_id, const vector<int>& coords);
    vector<sequence> Battle(int attacker_id, int defender_id);
    void EndTurn(int unit_id);
    void StaffHeal(const int healer_id, const int unit_id, const int invslot);
    void UseItem(const int unit_id, const int invslot);


    // -------------------Helpers-------------------
    bool phase_done();
    bool is_guild_defeated(int idx);
    bool is_guild_defeated(Guild& guild);
    vector<Guild*> guilds_undefeated();
    bool whether_in_range(vector<vector<int>> standing_attack_range, int query_entity_id);
    vector<vector<int>> threaten_range(int unit);
    vector<vector<int>> standing_attack_range(int unit, int weapon_id);
    int eligible_weapon(int selected_id);
    void finish_action(int unit_id);
    
};

