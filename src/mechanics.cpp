#include "game_data.h"
#include <vector>
#include <cmath>
#include <iostream>
#include <string>
#include <stdexcept>
#include <random>
#include "mechanics_ascii.h"
#include "pathfinder.h"
using namespace std;

long seed = 1289428362;
mt19937 generator(seed);
bool random_binary(double probability, int seed)
{
    bernoulli_distribution distribution(probability);
    return distribution(generator);
}

template <typename T>
extern bool if_in_(vector<T> in, T lookup)
{
    for (T i : in) { if (i == lookup) { return true; } }
    return false;
}

vector<vector<int>> WeaponTriangle
{
    // S   L   Ax  B   An  Li  D   St
    { 0,  1, -1,  0,  0,  0,  0,  0 }, // SWORD
    {-1,  0,  1,  0,  0,  0,  0,  0 }, // LANCE
    { 1, -1,  0,  0,  0,  0,  0,  0 }, // AXE
    { 0,  0,  0,  0,  0,  0,  0,  0 }, // BOW
    { 0,  0,  0,  0,  0, -1,  1,  0 }, // ANIMA
    { 0,  0,  0,  0,  1,  0, -1,  0 }, // LIGHT
    { 0,  0,  0,  0, -1,  1,  0,  0 }, // DARK
    { 0,  0,  0,  0,  0,  0,  0,  0 }, // STAFF
};


vector<vector<int>> Ench_Triangle
{
// An  Li  Da, None
    {0, -1,  1, 0}, // ANIMA
    {1,  0, -1, 0}, // LIGHT
    {1,  1,  0, 0}, // DARK
    {1, 1, 1, 0} // NONE
};

vector<vector<int>> Effectiveness
{
  //  Q  Pa  AK  Pi  Sn  Th  Pe  So  Do  Ki   
    { 0,  0,  0,  0,  0,  0,  0,  0,  1,  1 }, // QUEEN,       
    { 0,  0,  0,  0,  0,  0,  0,  0,  1,  1 }, // PALADIN,     
    {-1, -1,  0, -1, -1, -1, -1, -1,  0,  0 }, // ARMOURKNIGHT,
    { 0,  0,  0,  0,  0,  0,  0,  0,  0,  0 }, // PIRATE,      
    { 0,  0,  0,  0,  0,  0, -1,  0,  0,  0 }, // SNIPER,      
    { 0,  0,  0,  0,  0,  0,  0,  0,  0,  0 }, // THIEF,       
    { 0,  0,  0,  0,  1,  0,  0,  0,  0,  0 }, // PEGASUS,     
    { 0,  0,  0,  0,  0,  0,  0,  0,  0,  0 }, // SOLDIER,     
    {-1, -1,  0,  0,  0,  0,  0,  0,  0,  0 }, // DOC,         
    {-1, -1,  0,  0,  0,  0,  0,  0,  0,  0 }, // KING         
};

vector<Enchantment> convert_res(WeaponAffinity X)
{
    vector<Enchantment> out;
    for (WeaponCategory type : X.UsableWeapons)
    {
        if (!if_in_(out, ench_ANIMA) && type == ANIMA)
            out.push_back(ench_ANIMA);
        if (!if_in_(out, ench_LIGHT) && type == LIGHT)
            out.push_back(ench_LIGHT);
        if (!if_in_(out, ench_DARK) && type == DARK)
            out.push_back(ench_DARK);
    }
    return out;
}

vector<int> WeaponTriangleAdv(const Weapon& A, const Weapon& B)
{
    if (A.CAT == -1 ||  B.CAT == -1)
    {
	return {0, 0};
    }
    int BONUS_MT=1; int BONUS_HIT=15;
    int Bonus =  WeaponTriangle[A.CAT][B.CAT];
    return {Bonus*BONUS_MT, Bonus*BONUS_HIT};
}

int get_ATK_SPD(const Stats& As, const Weapon& Aw)
{
    int ATK_SPD = 0;
    if (Aw.WT > As.CON)
    {
	ATK_SPD += As.SPD + (As.CON - Aw.WT);
    }
    else if (Aw.WT <= As.CON)
    {
	ATK_SPD += As.SPD;
    }
    return ATK_SPD;
}

bool is_magic_weapon(WeaponCategory cat) { return (cat == ANIMA || cat == LIGHT || cat == DARK); }

bool usability(const Weapon& Aw, const Entity& A, const Entity& B, Mapmaker& map) // Weapon rank <-> Entity rank
{
    vector<vector<int>> attack_path = map.standing_attack_range(A, Aw.MINRG, Aw.MAXRG);
    if(attack_path[B.location[1]][B.location[0]] == 1)
    {
        return true;
    }
    return false;
}


CombatInfo info(const Entity& A,const Entity& B, Mapmaker& map)
{
    Stats As = A.stats;
    Stats Bs = B.stats;
    bool b_can_counter = B.inventory.EquippedSlot >= 0 && B.inventory.EquippedSlot < 5 &&
    B.inventory.slot[B.inventory.EquippedSlot].usesRemaining > 0 && is_weapon(B.inventory.slot[B.inventory.EquippedSlot].ID);

    if (b_can_counter)
    {
	Weapon Bw = get_weapon(Armory, B.inventory.slot[B.inventory.EquippedSlot].ID);
	if (!usability(Bw, B, A, map))
	{
	    b_can_counter = false;
	}
    }
    
    if (A.inventory.EquippedSlot < 0 || A.inventory.EquippedSlot >= 5 || !is_weapon(A.inventory.slot[A.inventory.EquippedSlot].ID))
    {
	return {As.HP, 0, 0, false, 0, 0, b_can_counter};
    }
    
    Weapon Aw = get_weapon(Armory, A.inventory.slot[A.inventory.EquippedSlot].ID);

    if (!usability(Aw, A, B, map))
    {
	return {As.HP, 0, 0, false, 0, 0, b_can_counter};
    }
    
    vector<int> WTA;
    Weapon Bw;

    if (B.inventory.EquippedSlot < 0 || B.inventory.EquippedSlot >= 5 || !is_weapon(B.inventory.slot[B.inventory.EquippedSlot].ID))
    {
	Bw.DUR = 0; Bw.MT = 0; Bw.HIT = 0; Bw.WT = 0; Bw.CRIT = 0; Bw.MINRG = 0; Bw.MAXRG = 0;
	WTA = {0, 0};
    }

    else
    {
	Bw = get_weapon(Armory, B.inventory.slot[B.inventory.EquippedSlot].ID);
	WTA = WeaponTriangleAdv(Aw, Bw);
    }

    const bool magical =
    Aw.CAT == ANIMA || Aw.CAT == LIGHT || Aw.CAT == DARK;

    const int STR = magical ? As.MAG : As.STR;
    const int DEF = magical ? Bs.RES : Bs.DEF;
    vector<Enchantment> B_res = convert_res(B.type);
    int ENCH_RES_WTA = 0;
    for (const Enchantment en : B_res) { ENCH_RES_WTA += Ench_Triangle[en][Aw.enchantment]; }
    double alpha = 0.5;
    const double MULT = alpha * static_cast<double>(WTA[0] + ENCH_RES_WTA + Effectiveness[B.unitclass][A.unitclass]);
    const double AFF = (if_in_(A.type.UsableWeapons, Aw.CAT)) ? 1.0 : 0.5;
    
    // CALCULATIONS:
    
    int AVD = (Bs.SPD * 2) + Bs.LUC + terrain::get(B.terrain_id).avoid_bonus; // Bonus to add later
    int HIT = (As.SKL * 2) + (0.5 * As.LUC) - AVD + Aw.HIT + WTA[1]; // Bonus to add later
    int EFF_W_MT = (Aw.MT + WTA[0])*(1 + MULT)*AFF; // effectiveness (*2) pending
    int MT = STR + EFF_W_MT - (DEF + terrain::get(B.terrain_id).defense_bonus); // Bonus pending
    int CRIT_EVADE_B = Bs.LUC + 0; // Bonus pending
    int CRIT = Aw.CRIT + (0.5 * As.SKL) - CRIT_EVADE_B + 0; // Bonus pending
    int ATK_SPD_A = get_ATK_SPD(As, Aw);
    int ATK_SPD_B = get_ATK_SPD(Bs, Bw);
    bool DB = (ATK_SPD_A - ATK_SPD_B) > 3 ? true : false;
    MT = (MT < 0)? 0 : MT;
    HIT = clamp(HIT, 0, 100);
    CRIT = clamp(CRIT, 0, 100);
    return {As.HP, MT, HIT, DB, CRIT, WTA[0], b_can_counter};
}

vector<CombatInfo> interact(const Entity& A,const Entity& B, Mapmaker& map)
{
    vector<CombatInfo> out;
    CombatInfo info_A = info(A, B, map);
    CombatInfo info_B = info(B, A, map);
    out.push_back(info_A);
    out.push_back(info_B);
    return out;
}

int attack_sequence(Entity& A, Entity& B, CombatInfo& A_perf, CombatInfo& B_perf)
{
    int out;
    if (A.inventory.EquippedSlot >= 0 && A.inventory.EquippedSlot < 5)
    {
	if (random_binary(A_perf.HIT / 100.0, seed))
	{
	    if (random_binary(A_perf.CRIT / 100.0, seed))
	    {
		cout << A.name << "'s turn.....";
		cout << "Critical hit! ";
		// (1) B Hp reduced (2) A weapon dur -1
		int temp = B.stats.HP;
		B.stats.HP -= (A_perf.MT*3);
		if (B.stats.HP < 0)
		{
		    B.stats.HP = 0;
		}
		if (B.stats.HP != temp)
		{
		    cout << "HP reduced from " << temp << " to " << B.stats.HP << "\n";
		}
		else
		{
		    cout << "No damage!" << "\n";
		}
		A.inventory.slot[A.inventory.EquippedSlot].usesRemaining --;
		if (A.inventory.slot[A.inventory.EquippedSlot].usesRemaining <= 0)
		{
		    A.inventory.EquippedSlot = -1;
		    cout << "Item broke!" << "\n";
		}
		out = 2;
		// exp calculation pending.
	    }
	    else
	    {
		// normal hit
		cout << A.name << "'s turn.....";
		cout << "Attack hit! ";
		// (1) B Hp reduced (2) A weapon dur -1
		int temp = B.stats.HP;
		B.stats.HP -= (A_perf.MT);
		if (B.stats.HP < 0)
		{
		    B.stats.HP = 0;
		}
		if (B.stats.HP != temp)
		{
		    cout << "HP reduced from " << temp << " to " << B.stats.HP << "\n";
		}
		else
		{
		    cout << "No damage!" << "\n";
		}
		A.inventory.slot[A.inventory.EquippedSlot].usesRemaining --;
		if (A.inventory.slot[A.inventory.EquippedSlot].usesRemaining <= 0)
		{
		    A.inventory.EquippedSlot = -1;
		    cout << "Item broke!" << "\n";
		}
		out = 1;
	    }
	}
	else
	{
	    // miss
	    cout << A.name << "'s turn.....";
	    cout << "Attack miss!" << "\n";
	    A.inventory.slot[A.inventory.EquippedSlot].usesRemaining --;
	    if (A.inventory.slot[A.inventory.EquippedSlot].usesRemaining <= 0)
	    {
		A.inventory.slot[A.inventory.EquippedSlot].ID = NO_ITEM;
		A.inventory.slot[A.inventory.EquippedSlot].usesRemaining = 0;
		A.inventory.EquippedSlot = -1;
		cout << "Item broke! Nothing selected" << "\n";
	    }
	    out = -1;
	}
    }
    else
    {
	out = -2;
    }
    return out;
    // 1 - Normal hit | 2 - crit | -1 - Miss | -2 - Nothing (unarmed) 
}

Entity* follow_up_attack(Entity& A, Entity& B, CombatInfo& A_perf,  CombatInfo& B_perf)
{
    if (A_perf.DB && B_perf.counter)
    {
	return &A;
    }
    else if (B_perf.DB && A_perf.counter)
    {
	return &B;
    }
    throw invalid_argument("Wrong filteration! follow_up_attack(Entity& A, Entity& B, CombatInfo& A_perf,  CombatInfo& B_perf) yet no one doubles!");
}

vector<sequence> battle(Entity& actor, Entity& defender, Mapmaker& map)
{
    vector<sequence> outcomes;
    vector<CombatInfo> out = interact(actor, defender, map);
    CombatInfo A_perf = out[0]; CombatInfo B_perf = out[1];
    if (!B_perf.counter)
    {
	return {};
    }
    outcomes.push_back({actor, attack_sequence(actor, defender, A_perf, B_perf), defender});
    if (defender.stats.HP <= 0)
    {
	map.death(defender);
	outcomes.push_back({defender, 0, actor});
    }
    if (actor.alive && defender.alive && A_perf.counter)
    {
	outcomes.push_back({defender, attack_sequence(defender, actor, B_perf, A_perf), actor});
	if (actor.stats.HP <= 0)
	{
	    map.death(actor);
	    outcomes.push_back({actor, 0, defender});
	}
    }
    if ((actor.alive && defender.alive) && (A_perf.DB || B_perf.DB))
    {
	Entity* follow_up = follow_up_attack(actor, defender, A_perf, B_perf);
	Entity& new_defender = (follow_up == &actor ? defender : actor);
	int outcome = attack_sequence(*follow_up, new_defender, (follow_up == &actor ? A_perf : B_perf), (follow_up == &actor ? B_perf : A_perf));
	outcomes.push_back({*follow_up, outcome, (follow_up == &actor ? defender : actor)});
	if (new_defender.stats.HP <= 0)
	{
	    map.death(new_defender);
	    outcomes.push_back({new_defender, 0, *follow_up});
	}
    }
    
    return outcomes;
    // if(doubles) --> if(hits) --> if(crits) --> (B.Hp - (A.MT*(1 || 3)*(1 || 2))) && (Aw.DUR - (1 || 2)) && (A.Hp - (B.MT*(1 || 3)*(1 || 2))) && (Bw.DUR - (1 || 2))
}


bool Heal(Entity& A, const int invslot)
{
    int id = A.inventory.slot[invslot].ID;
    Healer elixir = get_heal(HealingData, id);
    if (A.inventory.slot[invslot].usesRemaining == 0) { return false; }
    if (elixir.CAT == STAFF)
    {
	throw invalid_argument("Use Heal(Entity& Caster, Entity& A, const int id) instead");
    }

    A.stats.HP += ceil(elixir.HEALHP * A.ogstats.HP);
    if (A.stats.HP > A.ogstats.HP)
    {
        A.stats.HP = A.ogstats.HP;
    }
    
    A.inventory.slot[invslot].usesRemaining --;
    if (A.inventory.slot[invslot].usesRemaining == 0)
    {
        A.inventory.slot[invslot].ID = NO_ITEM;
        A.inventory.slot[invslot].usesRemaining = 0;
    }
    return true;
}

bool Heal(Entity& Caster, Entity& A, const int invslot)
{
    int id = Caster.inventory.slot[invslot].ID;
    Healer staff = get_heal(HealingData, id);
    if (Caster.inventory.slot[invslot].usesRemaining == 0) { return false; }
    if (staff.CAT == NONETYPE)
    {
	Heal(A, id);
    }
    A.stats.HP += ceil(staff.HEALHP * A.ogstats.HP);
    if (A.stats.HP > A.ogstats.HP)
    {
	A.stats.HP = A.ogstats.HP;
    }
    Caster.inventory.slot[invslot].usesRemaining --;
    if (Caster.inventory.slot[invslot].usesRemaining == 0)
    {
	Caster.inventory.slot[invslot].ID = NO_ITEM;
	Caster.inventory.slot[invslot].usesRemaining = 0;
    }
    return true;
}

/*
bool weapon_affinity(Entity& selected_unit, Weapon weapon)
{
    bool out = false;
    for (WeaponCategory cat : selected_unit.type.UsableWeapons)
    {
        if (cat == weapon.CAT)
        {
            out = true;
            return out;
        }
    }
    return out;
}
*/
