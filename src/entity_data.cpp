#include "entity_data.h"
using namespace std;

namespace
{
Entity make_entity(
    const string& name,
    int level,
    const Stats& stats,
    const Growth& growth,
    vector<WeaponCategory> weapon_types,
    terrain::MovementType movement,
    UnitClass unitclass
)
{
    Entity unit{};
    unit.name = name;
    unit.Lvl = level;
    unit.Exp = {0, 100};
    unit.stats = stats;
    unit.ogstats = stats;
    unit.growth = growth;
    unit.type.UsableWeapons = weapon_types;
    unit.movement = movement;
    unit.inventory.EquippedSlot = -1;
    unit.unitclass = unitclass;
    

    // Deliberately not set: entity_id, location, inventory, and group.
    return unit;
}
}

namespace entities
{
    Entity Paladin()
    {
        return make_entity("Paladin", 1,
                           {1, 1, 1, 1, 1, 1, 1, 1, 6, 1},
                           {0.90, 0.50, 0.00, 0.45, 0.45, 0.25, 0.40, 0.30, 0.00, 0.00},
                           {SWORD, LANCE}, terrain::MovementType::HorseT2, CAVALIER);
    }

    Entity King()
    {
        return make_entity("Eirika", 1,
                           {1, 1, 1, 1, 1, 1, 1, 1, 3, 1},
                           {0.70, 0.40, 0.00, 0.60, 0.60, 0.60, 0.30, 0.30, 0.00, 0.00},
                           {SWORD}, terrain::MovementType::CommonT1, FOOT);
    }

    Entity Queen()
    {
        return make_entity("Dragon_Knight", 1,
                           {1, 1, 1, 1, 1, 1, 1, 1, 7, 1},
                           {0.80, 0.40, 0.00, 0.40, 0.50, 0.40, 0.25, 0.20, 0.00, 0.00},
                           {SWORD, LANCE}, terrain::MovementType::HorseT1, CAVALIER);
    }

    Entity Armour_Knight()
    {
        return make_entity("Gilliam", 4,
                           {1, 1, 1, 1, 1, 1, 1, 1, 5, 1},
                           {0.90, 0.45, 0.00, 0.35, 0.30, 0.30, 0.55, 0.20, 0.00, 0.00},
                           {LANCE}, terrain::MovementType::Armor, ARMOURED);
    }

    Entity Pegasus()
    {
        return make_entity("Vanessa", 1,
                           {1, 1, 1, 1, 1, 1, 1, 1, 8, 1},
                           {0.50, 0.35, 0.00, 0.55, 0.60, 0.50, 0.20, 0.30, 0.00, 0.00},
                           {LANCE}, terrain::MovementType::Fly, FLIER);
    }

    Entity Sniper()
    {
        return make_entity("Neimi", 1,
                           {1, 1, 1, 1, 1, 1, 1, 1, 5, 1},
                           {0.55, 0.45, 0.00, 0.50, 0.60, 0.50, 0.15, 0.35, 0.00, 0.00},
                           {BOW}, terrain::MovementType::CommonT1, FOOT);
    }

    Entity Thief()
    {
        return make_entity("Colm", 2,
                           {1, 1, 1, 1, 1, 1, 1, 1, 5, 1},
                           {0.75, 0.40, 0.00, 0.40, 0.65, 0.45, 0.25, 0.20, 0.00, 0.00},
                           {SWORD}, terrain::MovementType::Thief, FOOT);
    }

    Entity Pirate()
    {
        return make_entity("Garcia", 4,
                           {1, 1, 1, 1, 1, 1, 1, 1, 5, 1},
                           {0.80, 0.65, 0.00, 0.40, 0.20, 0.40, 0.25, 0.15, 0.00, 0.00},
                           {AXE}, terrain::MovementType::Fighter, FOOT);
    }

    Entity anima_Sage()
    {
        return make_entity("Lute", 1,
                           {1, 1, 1, 1, 1, 1, 1, 1, 5, 1},
                           {0.45, 0.00, 0.65, 0.30, 0.45, 0.45, 0.15, 0.40, 0.00, 0.00},
                           {ANIMA}, terrain::MovementType::Magic, MAGIC);
    }

    Entity light_Sage()
    {
        return make_entity("Artur", 2,
                           {1, 1, 1, 1, 1, 1, 1, 1, 5, 1},
                           {0.55, 0.00, 0.50, 0.50, 0.40, 0.25, 0.15, 0.55, 0.00, 0.00},
                           {LIGHT}, terrain::MovementType::Magic, MAGIC);
    }
    
    Entity dark_Sage()
    {
        return make_entity("dark_Sage", 2,
                           {1, 1, 1, 1, 1, 1, 1, 1, 5, 1},
                           {0.55, 0.00, 0.50, 0.50, 0.40, 0.25, 0.15, 0.55, 0.00, 0.00},
                           {DARK}, terrain::MovementType::Magic, MAGIC);
    }

    Entity Doc()
    {
        return make_entity("Natasha", 1,
                           {1, 1, 1, 1, 1, 1, 1, 1, 5, 1},
                           {0.50, 0.00, 0.60, 0.25, 0.40, 0.60, 0.15, 0.55, 0.00, 0.00},
                           {STAFF}, terrain::MovementType::Magic, MAGIC);
    }
    
    Entity Swordsmaster()
    {
        return make_entity("Joshua", 5,
                           {1, 1, 1, 1, 1, 1, 1, 1, 5, 1},
                           {0.80, 0.35, 0.00, 0.55, 0.55, 0.30, 0.20, 0.20, 0.00, 0.00},
                           {SWORD}, terrain::MovementType::CommonT1, FOOT);
    }

    Entity Soldier()
    {
        return make_entity("Soldier", 1,
                           {1, 1, 1, 1, 1, 1, 1, 1, 4, 1},
                           {0.80, 0.50, 0.00, 0.30, 0.20, 0.25, 0.12, 0.15, 0.00, 0.00},
                           {LANCE}, terrain::MovementType::CommonT1, FOOT);
    }
}


