#ifndef STRATEGY_H
#define STRATEGY_H

#include "graph.h"
#include "weather.h"

#define MAX_TARGET_NODES 4

typedef struct
{
    int level;
    int max_days;
    int start_money;
    int max_weight;
    int start_node;
    int end_node;
    int base_revenue;
    int mine_nodes[MAX_TARGET_NODES];
    int mine_count;
    int village_nodes[MAX_TARGET_NODES];
    int village_count;
    int sand_budget_default;
} GameConfig;

typedef struct
{
    int day;
    int node;
    int water;
    int food;
    int money;
    int sand_budget;
    int visited_mine;
    int phase;
} GameState;

typedef enum
{
    ACTION_STAY = 0,
    ACTION_MOVE = 1,
    ACTION_MINE = 2
} Action;

typedef struct
{
    Action action;
    int target_node;
} Decision;

typedef struct
{
    int success;
    int days_used;
    int final_assets;
    int final_money;
    int final_water;
    int final_food;
} SimResult;

void init_state(GameState *state, const GameConfig *cfg);
SimResult run_simulation(const GameConfig *cfg, const Graph *g, const int *weather_seq,
                         int weather_len, int verbose);

#endif
