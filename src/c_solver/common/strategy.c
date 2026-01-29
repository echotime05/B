#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "strategy.h"

#define WATER_WEIGHT 3
#define FOOD_WEIGHT 2
#define WATER_PRICE 5
#define FOOD_PRICE 10
#define VILLAGE_MULTIPLIER 2
#define SELL_RATIO_NUM 1
#define SELL_RATIO_DEN 2

static const int CONSUMPTION[3][2] = {
    {3, 4},   // SUNNY
    {9, 9},   // HOT
    {10, 10}  // SANDSTORM
};

void init_state(GameState *state, const GameConfig *cfg)
{
    state->day = 0;
    state->node = cfg->start_node;
    state->water = 0;
    state->food = 0;
    state->money = cfg->start_money;
    state->sand_budget = cfg->sand_budget_default;
    state->visited_mine = 0;
    state->phase = 0;
}

static int total_weight(int water, int food)
{
    return water * WATER_WEIGHT + food * FOOD_WEIGHT;
}

static int is_mine(const GameConfig *cfg, int node)
{
    return is_node_in_list(node, cfg->mine_nodes, cfg->mine_count);
}

static int is_village(const GameConfig *cfg, int node)
{
    return is_node_in_list(node, cfg->village_nodes, cfg->village_count);
}

static void compute_safety_stock(const GameConfig *cfg, const Graph *g, int current_node,
                                 int target_node, int sand_budget, int *min_water, int *min_food)
{
    int dist = shortest_distance(g, current_node, target_node);
    if (dist < 0)
    {
        *min_water = cfg->max_weight;
        *min_food = cfg->max_weight;
        return;
    }

    int base_water = 2 * dist * CONSUMPTION[WEATHER_HOT][0];
    int base_food = 2 * dist * CONSUMPTION[WEATHER_HOT][1];

    if (cfg->level == 4 && sand_budget > 0)
    {
        base_water += sand_budget * CONSUMPTION[WEATHER_SANDSTORM][0];
        base_food += sand_budget * CONSUMPTION[WEATHER_SANDSTORM][1];
    }

    *min_water = base_water;
    *min_food = base_food;
}

static int find_nearest_target(const Graph *g, int current_node, const int *targets, int count)
{
    int best = -1;
    int best_dist = 1 << 30;
    for (int i = 0; i < count; i++)
    {
        int t = targets[i];
        int dist = shortest_distance(g, current_node, t);
        if (dist >= 0 && dist < best_dist)
        {
            best_dist = dist;
            best = t;
        }
    }
    return best;
}

static int move_toward(const Graph *g, int current_node, int target_node)
{
    if (current_node == target_node)
        return current_node;

    int dist[MAX_GRAPH_NODES];
    compute_distances_from(g, target_node, dist);

    int best_neighbor = current_node;
    int best_dist = dist[current_node];
    if (best_dist < 0)
        return current_node;
    int deg = g->neighbors[current_node][0];
    for (int i = 1; i <= deg; i++)
    {
        int v = g->neighbors[current_node][i];
        if (dist[v] >= 0 && dist[v] < best_dist)
        {
            best_dist = dist[v];
            best_neighbor = v;
        }
    }
    return best_neighbor;
}

static void buy_to_min(GameState *state, const GameConfig *cfg, int min_water, int min_food, int multiplier)
{
    int water_price = WATER_PRICE * multiplier;
    int food_price = FOOD_PRICE * multiplier;

    while (state->water < min_water || state->food < min_food)
    {
        int bought = 0;
        if (state->water < min_water &&
            state->money >= water_price &&
            total_weight(state->water + 1, state->food) <= cfg->max_weight)
        {
            state->water += 1;
            state->money -= water_price;
            bought = 1;
        }
        if (state->food < min_food &&
            state->money >= food_price &&
            total_weight(state->water, state->food + 1) <= cfg->max_weight)
        {
            state->food += 1;
            state->money -= food_price;
            bought = 1;
        }
        if (!bought)
            break;
    }
}

static int should_detour_mine(const GameConfig *cfg, const Graph *g, const GameState *state)
{
    if (cfg->level == 3 && state->visited_mine)
        return 0;
    if (cfg->mine_count == 0)
        return 0;

    int mine = cfg->mine_nodes[0];
    int dist_to_mine = shortest_distance(g, state->node, mine);
    int dist_mine_to_end = shortest_distance(g, mine, cfg->end_node);
    if (dist_to_mine < 0 || dist_mine_to_end < 0)
        return 0;

    int days_left = cfg->max_days - state->day;
    int detour_days = dist_to_mine + dist_mine_to_end + 1;

    return (days_left > detour_days);
}

static int select_target(const GameConfig *cfg, const Graph *g, const GameState *state)
{
    if (cfg->level == 4)
    {
        if (state->phase == 0 && cfg->village_count > 0)
            return cfg->village_nodes[0];
        if (state->phase == 1 && cfg->mine_count > 0)
            return cfg->mine_nodes[0];
        return cfg->end_node;
    }

    if (should_detour_mine(cfg, g, state))
        return cfg->mine_nodes[0];
    return cfg->end_node;
}

static void compute_target_stock(const GameConfig *cfg, const Graph *g, const GameState *state,
                                 int target, int *min_water, int *min_food)
{
    if (cfg->level == 4 && state->phase == 1 && cfg->village_count > 0 && target == cfg->mine_nodes[0])
    {
        int dist_to_mine = shortest_distance(g, state->node, target);
        int dist_mine_to_village = shortest_distance(g, target, cfg->village_nodes[0]);
        int total_dist = dist_to_mine + dist_mine_to_village;
        int base_water = 2 * total_dist * CONSUMPTION[WEATHER_HOT][0];
        int base_food = 2 * total_dist * CONSUMPTION[WEATHER_HOT][1];
        base_water += state->sand_budget * CONSUMPTION[WEATHER_SANDSTORM][0];
        base_food += state->sand_budget * CONSUMPTION[WEATHER_SANDSTORM][1];
        *min_water = base_water;
        *min_food = base_food;
        return;
    }

    compute_safety_stock(cfg, g, state->node, target, state->sand_budget, min_water, min_food);
}

static Decision make_decision(const GameConfig *cfg, const Graph *g, const GameState *state, Weather today)
{
    Decision dec = {ACTION_STAY, state->node};

    int target = select_target(cfg, g, state);

    int min_target_w = 0;
    int min_target_f = 0;
    compute_target_stock(cfg, g, state, target, &min_target_w, &min_target_f);

    if (state->water < min_target_w || state->food < min_target_f)
    {
        if (cfg->village_count > 0)
        {
            int nearest_village = find_nearest_target(g, state->node, cfg->village_nodes, cfg->village_count);
            if (nearest_village > 0 && state->node != nearest_village)
            {
                dec.action = ACTION_MOVE;
                dec.target_node = nearest_village;
                return dec;
            }
        }
        if (state->node != target)
        {
            dec.action = ACTION_MOVE;
            dec.target_node = target;
            return dec;
        }
        return dec;
    }

    if (is_mine(cfg, state->node))
    {
        int min_end_w = 0;
        int min_end_f = 0;
        compute_safety_stock(cfg, g, state->node, cfg->end_node, state->sand_budget, &min_end_w, &min_end_f);

        int buffer_w = CONSUMPTION[today][0] * 3;
        int buffer_f = CONSUMPTION[today][1] * 3;
        int mining_allowed = (cfg->level == 4) || (cfg->level == 3 && today == WEATHER_SUNNY);
        if (mining_allowed &&
            state->water > min_end_w + buffer_w &&
            state->food > min_end_f + buffer_f)
        {
            dec.action = ACTION_MINE;
            return dec;
        }

        if (cfg->level == 4 && state->phase == 1 && cfg->village_count > 0)
        {
            dec.action = ACTION_MOVE;
            dec.target_node = cfg->village_nodes[0];
            return dec;
        }

        if (state->node != cfg->end_node)
        {
            dec.action = ACTION_MOVE;
            dec.target_node = cfg->end_node;
        }
        return dec;
    }

    if (state->node == target)
    {
        dec.action = ACTION_STAY;
        dec.target_node = state->node;
    }
    else
    {
        dec.action = ACTION_MOVE;
        dec.target_node = target;
    }

    return dec;
}

static void initial_purchase(GameState *state, const GameConfig *cfg, const Graph *g)
{
    int target = select_target(cfg, g, state);

    int min_w = 0, min_f = 0;
    if (target == cfg->mine_nodes[0] && cfg->village_count == 0)
    {
        int dist_to_mine = shortest_distance(g, state->node, target);
        int dist_mine_to_end = shortest_distance(g, target, cfg->end_node);
        int total_dist = dist_to_mine + dist_mine_to_end;
        min_w = 2 * total_dist * CONSUMPTION[WEATHER_HOT][0];
        min_f = 2 * total_dist * CONSUMPTION[WEATHER_HOT][1];
    }
    else
    {
        compute_target_stock(cfg, g, state, target, &min_w, &min_f);
    }
    buy_to_min(state, cfg, min_w, min_f, 1);
}

static void village_resupply(GameState *state, const GameConfig *cfg, const Graph *g)
{
    int target = select_target(cfg, g, state);

    int min_w = 0, min_f = 0;
    compute_target_stock(cfg, g, state, target, &min_w, &min_f);
    buy_to_min(state, cfg, min_w, min_f, VILLAGE_MULTIPLIER);
}

static int execute_action(GameState *state, const GameConfig *cfg, const Graph *g, Decision *dec, Weather today)
{
    if (today == WEATHER_SANDSTORM && dec->action == ACTION_MOVE)
        dec->action = ACTION_STAY;

    int water_cost = 0;
    int food_cost = 0;

    if (dec->action == ACTION_STAY)
    {
        water_cost = CONSUMPTION[today][0];
        food_cost = CONSUMPTION[today][1];
    }
    else if (dec->action == ACTION_MOVE)
    {
        int next = move_toward(g, state->node, dec->target_node);
        state->node = next;
        water_cost = CONSUMPTION[today][0] * 2;
        food_cost = CONSUMPTION[today][1] * 2;
    }
    else if (dec->action == ACTION_MINE)
    {
        water_cost = CONSUMPTION[today][0] * 3;
        food_cost = CONSUMPTION[today][1] * 3;
        state->money += cfg->base_revenue;
    }

    state->water -= water_cost;
    state->food -= food_cost;

    if (state->water < 0 || state->food < 0)
        return 0;

    if (is_mine(cfg, state->node))
        state->visited_mine = 1;

    return 1;
}

static int compute_assets(const GameState *state)
{
    int remaining_value = state->water * WATER_PRICE + state->food * FOOD_PRICE;
    return state->money + (remaining_value * SELL_RATIO_NUM) / SELL_RATIO_DEN;
}

SimResult run_simulation(const GameConfig *cfg, const Graph *g, const int *weather_seq,
                         int weather_len, int verbose)
{
    GameState state;
    init_state(&state, cfg);
    initial_purchase(&state, cfg, g);

    SimResult result = {0, 0, 0, 0, 0, 0};

    if (verbose)
    {
        printf("Day | Node | W | F | Money | Weather | Action\n");
        printf("-------------------------------------------------\n");
        printf(" 0  | %4d | %2d | %2d | %5d |   --    | BUY\n",
               state.node, state.water, state.food, state.money);
    }

    for (int day = 0; day < cfg->max_days && day < weather_len; day++)
    {
        state.day = day;
        Weather today = (Weather)weather_seq[day];

        if (today == WEATHER_SANDSTORM && state.sand_budget > 0)
            state.sand_budget--;

        if (cfg->level == 4)
        {
            if (state.phase == 0 && is_village(cfg, state.node))
                state.phase = 1;

            if (state.phase == 1)
            {
                int dist_to_end = shortest_distance(g, state.node, cfg->end_node);
                int days_left = cfg->max_days - state.day;
                if (dist_to_end >= 0 && days_left <= dist_to_end + state.sand_budget)
                    state.phase = 2;
            }
        }

        int at_village_start = is_village(cfg, state.node);
        if (at_village_start)
            village_resupply(&state, cfg, g);

        Decision dec = make_decision(cfg, g, &state, today);
        int ok = execute_action(&state, cfg, g, &dec, today);

        if (!ok)
        {
            if (verbose)
            {
                printf("%2d | %4d | %2d | %2d | %5d | %7s | FAIL\n",
                       day + 1, state.node, state.water, state.food, state.money, weather_name(today));
            }
            result.success = 0;
            result.days_used = day + 1;
            result.final_money = state.money;
            result.final_water = state.water;
            result.final_food = state.food;
            result.final_assets = 0;
            return result;
        }

        if (!at_village_start && is_village(cfg, state.node))
            village_resupply(&state, cfg, g);

        if (verbose)
        {
            const char *act = (dec.action == ACTION_MOVE) ? "MOVE" : (dec.action == ACTION_MINE) ? "MINE" : "STAY";
            printf("%2d | %4d | %2d | %2d | %5d | %7s | %s\n",
                   day + 1, state.node, state.water, state.food, state.money, weather_name(today), act);
        }

        if (state.node == cfg->end_node)
        {
            result.success = 1;
            result.days_used = day + 1;
            result.final_money = state.money;
            result.final_water = state.water;
            result.final_food = state.food;
            result.final_assets = compute_assets(&state);
            return result;
        }
    }

    result.success = (state.node == cfg->end_node);
    result.days_used = cfg->max_days;
    result.final_money = state.money;
    result.final_water = state.water;
    result.final_food = state.food;
    result.final_assets = result.success ? compute_assets(&state) : 0;
    return result;
}
