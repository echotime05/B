#ifndef GAME_STATE_H
#define GAME_STATE_H

#include "../common/weather.h"

#define MAX_PLAYERS 3
#define MAX_TARGET_NODES 4

typedef enum {
    GAME_ACTION_STAY = 0,
    GAME_ACTION_MOVE = 1,
    GAME_ACTION_MINE = 2
} GameAction;

typedef enum {
    BUY_NONE = 0,
    BUY_BEFORE = 1,
    BUY_AFTER = 2
} BuyTiming;

typedef struct {
    int player_id;
    int node;
    int water;
    int food;
    double money;
    int alive;
    int finished;
    int finish_day;
} MultiPlayerState;

typedef struct {
    int max_days;
    int max_weight;
    double start_money;
    int start_node;
    int end_node;
    int mine_nodes[MAX_TARGET_NODES];
    int mine_count;
    int village_nodes[MAX_TARGET_NODES];
    int village_count;
    double base_revenue;
} MultiGameConfig;

typedef struct {
    GameAction action;
    int target_node;
    int buy_water;
    int buy_food;
    BuyTiming buy_timing;
} PlayerAction;

typedef struct {
    int day;
    Weather weather;
    MultiPlayerState states[MAX_PLAYERS];
    PlayerAction actions[MAX_PLAYERS];
} DaySimulationInput;

typedef struct {
    MultiPlayerState new_states[MAX_PLAYERS];
    int k_move[MAX_PLAYERS];
    int k_mine[MAX_PLAYERS];
    int k_buy_before[MAX_PLAYERS];
    int k_buy_after[MAX_PLAYERS];
} DaySimulationOutput;

typedef struct {
    int success;
    double final_assets[MAX_PLAYERS];
    int survival[MAX_PLAYERS];
    int finished[MAX_PLAYERS];
    int finish_day[MAX_PLAYERS];
    double total_congestion;
} GameResult;

void init_multiplayer_states(MultiPlayerState states[], int num_players, const MultiGameConfig *cfg);

double compute_assets_from_state(const MultiPlayerState *s);

#endif
