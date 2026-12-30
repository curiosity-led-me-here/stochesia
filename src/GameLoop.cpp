#include "game_data.h"
#include "integration.h"
#include <cstdlib>
#include "piece_config.h"

int main()
{
    maps::MapRecipe recipe = maps::chapter_11_ephraim();
    Environment env(recipe);
    Environment::ConfigureEnv config(env);
}
