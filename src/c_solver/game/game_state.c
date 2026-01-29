#include "game_state.h"

#define WATER_PRICE 5
#define FOOD_PRICE 10
#define SELL_RATIO_NUM 1
#define SELL_RATIO_DEN 2

void init_multiplayer_states(MultiPlayerState states[], int num_players, const MultiGameConfig *cfg)
{
    for (int i = 0; i < num_players; i++)
    {
        states[i].player_id = i;
        states[i].node = cfg->start_node;
        states[i].water = 0;
        states[i].food = 0;
        states[i].money = cfg->start_money;
        states[i].alive = 1;
        states[i].finished = 0;
        states[i].finish_day = -1;
    }
}

double compute_assets_from_state(const MultiPlayerState *s)
{
    if (!s->alive)
        return -10000.0;
    double remaining_value = s->water * WATER_PRICE + s->food * FOOD_PRICE;
    return s->money + remaining_value * ((double)SELL_RATIO_NUM / (double)SELL_RATIO_DEN);
}
