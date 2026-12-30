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
