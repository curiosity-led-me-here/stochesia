#include <vector>
#include "game_data.h"
using namespace std;

vector<vector<int>> helper({{0, 1}, {0, -1}, {1, 0}, {-1, 0}});

const vector<Weapon> Armory=
{
    // NAME, CAT_NAME, MIN_RNK, RNKEXP, ID, CAT, DUR, MT, WT, HIT, CRIT, MINRG, MAXRG

    {"Iron Sword", "Sword", "E",  1, IRON_SWORD, SWORD, 46, 5,  5, 90, 0, 1, 1},
    {"Iron Lance", "Lance", "E",  1, IRON_LANCE, LANCE, 45, 7,  8, 80, 0, 1, 1},
    {"Iron Axe",   "Axe",   "E",  1, IRON_AXE, AXE,   45, 8, 10, 75, 0, 1, 1},
    {"Iron Bow",   "Bow",   "E",  1, IRON_BOW, BOW,   45, 6,  5, 85, 0, 2, 2},

    {"Fire",       "Anima", "E",  1, FIRE, ANIMA, 40, 5,  4, 90, 0, 1, 2},
    {"Lightning",  "Light", "E",  1, LIGHTNING, LIGHT, 35, 4,  6, 95, 5, 1, 2},
    {"Flux",       "Dark",  "D", 31, FLUX, DARK,  45, 7,  8, 80, 0, 1, 2},

    {"Thunder",    "Anima", "D", 31, THUNDER, ANIMA, 35, 8,  6, 80, 5, 1, 2},
};

const vector<Rank> TierInfo=
{
    // ID, minexp, maxexp

    {E,   1,  30},
    {D,  31,  70},
    {C,  71, 120},
    {B, 121, 180},
    {A, 181, 250},
    {S, 251, 251},
};

// HEALHP = -1 means restore to full HP.
const vector<Healer> HealingData =
{
    // Name,         ID,          CAT,      RNKEXP, HEALHP, DUR, MINRNG, MAXRNG
    {"Vulnerary",    VULNERARY,   NONETYPE, 0,      0.2,     5,   0,     0},
    {"Elixir",       ELIXIR,      NONETYPE, 0,      0.8,     5,   0,     0},
    {"Restore",      RESTORE,     NONETYPE, 0,      1.0,     3,   0,     0},

    {"Heal Staff",   HEAL,        STAFF,    1,      0.2,     20,  1,     1},
    {"Mend Staff",   MEND,        STAFF,    31,     0.5,     10,  1,     1},
    {"Relay Staff",  RELAY,       STAFF,    31,     0.3,     20,  1,     2},
    
};

Weapon get_weapon(const vector<Weapon>& Armory, int id)
{
    return findbyid(Armory, id);
}

Healer get_heal(const vector<Healer> HealingData, int id)
{
    return findbyid(HealingData, id);
}

void get_next_rank(WeaponLevelExp& x)
{
    if (x.rank.ID != S)
    {
	if (x.current >= x.rank.maxexp)
	{
	    x.rank.ID = static_cast<alpharank>(x.rank.ID+1);
	    x.current = x.current - x.rank.maxexp;
	    Rank new_rank_stats = findbyid(TierInfo, x.rank.ID);
	    x.rank = new_rank_stats;
	    if (x.current >= x.rank.maxexp)
	    {
		get_next_rank(x);
	    }
	}
    }
}

bool is_weapon(ItemID item)
{
    return any_of(
        Armory.begin(), Armory.end(),
        [item](const Weapon& weapon)
        {
            return weapon.ID == item;
        }
    );
}

void print_matrix(const string& name, const vector<vector<int>>& matrix)
{
    cout << '\n' << name << '\n';

    for (const vector<int>& row : matrix)
    {
        for (const int& cell : row)
        {
            cout << '[' << cell
                 << "] ";
        }
        cout << '\n';
    }
}
