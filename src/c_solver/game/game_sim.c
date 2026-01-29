#include <string.h>
#include <math.h>
#include "game_sim.h"

#define WATER_WEIGHT 3
#define FOOD_WEIGHT 2
#define WATER_PRICE 5
#define FOOD_PRICE 10
#define VILLAGE_MULTIPLIER 2
#define MOVE_MULTIPLIER 1
#define MINE_MULTIPLIER 1

static const int CONSUMPTION[3][2] = {
    {3, 4},   /* SUNNY */
    {9, 9},   /* HOT */
    {10, 10}  /* SANDSTORM */
};

int is_node_in_list_mp(int node, const int *list, int count)
{
    for (int i = 0; i < count; i++)
    {
        if (list[i] == node)
            return 1;
    }
    return 0;
}

static int total_weight(int water, int food)
{
    return water * WATER_WEIGHT + food * FOOD_WEIGHT;
}

static int is_valid_move(const Graph *g, int from, int to)
{
    if (!g || from <= 0 || to <= 0 || from >= MAX_GRAPH_NODES)
        return 0;
    int deg = g->neighbors[from][0];
    for (int i = 1; i <= deg; i++)
    {
        if (g->neighbors[from][i] == to)
            return 1;
    }
    return 0;
}

static void apply_buy(MultiPlayerState *s, int buy_w, int buy_f, int price_factor, int max_weight)
{
    if (buy_w <= 0 && buy_f <= 0)
        return;

    int water_price = WATER_PRICE * price_factor;
    int food_price = FOOD_PRICE * price_factor;

    for (int i = 0; i < buy_w; i++)
    {
        if (s->money < water_price)
            break;
        if (total_weight(s->water + 1, s->food) > max_weight)
            break;
        s->water += 1;
        s->money -= water_price;
    }

    for (int i = 0; i < buy_f; i++)
    {
        if (s->money < food_price)
            break;
        if (total_weight(s->water, s->food + 1) > max_weight)
            break;
        s->food += 1;
        s->money -= food_price;
    }
}

DaySimulationOutput simulate_day(const MultiGameConfig *cfg,
                                 const Graph *g,
                                 const DaySimulationInput *input,
                                 int num_players)
{
    DaySimulationOutput output;
    memset(&output, 0, sizeof(output));

    MultiPlayerState cur[MAX_PLAYERS];
    PlayerAction act[MAX_PLAYERS];
    int next_node[MAX_PLAYERS];

    for (int i = 0; i < num_players; i++)
    {
        cur[i] = input->states[i];
        act[i] = input->actions[i];

        if (!cur[i].alive || cur[i].finished)
        {
            act[i].action = GAME_ACTION_STAY;
            act[i].buy_timing = BUY_NONE;
        }

        if (act[i].action == GAME_ACTION_MOVE)
        {
            if (input->weather == WEATHER_SANDSTORM || !is_valid_move(g, cur[i].node, act[i].target_node))
            {
                act[i].action = GAME_ACTION_STAY;
            }
        }
        else if (act[i].action == GAME_ACTION_MINE)
        {
            if (!is_node_in_list_mp(cur[i].node, cfg->mine_nodes, cfg->mine_count))
            {
                act[i].action = GAME_ACTION_STAY;
            }
        }

        next_node[i] = (act[i].action == GAME_ACTION_MOVE) ? act[i].target_node : cur[i].node;

        if (act[i].buy_timing == BUY_BEFORE)
        {
            int at_start_day0 = (input->day == 0 && cur[i].node == cfg->start_node);
            if (!at_start_day0 &&
                !is_node_in_list_mp(cur[i].node, cfg->village_nodes, cfg->village_count))
            {
                act[i].buy_timing = BUY_NONE;
            }
        }
        else if (act[i].buy_timing == BUY_AFTER)
        {
            if (!is_node_in_list_mp(next_node[i], cfg->village_nodes, cfg->village_count))
            {
                act[i].buy_timing = BUY_NONE;
            }
        }
    }

    for (int i = 0; i < num_players; i++)
    {
        if (act[i].action == GAME_ACTION_MOVE)
        {
            int k = 1;
            for (int j = 0; j < num_players; j++)
            {
                if (i == j)
                    continue;
                if (act[j].action == GAME_ACTION_MOVE &&
                    cur[j].node == cur[i].node &&
                    act[j].target_node == act[i].target_node)
                {
                    k++;
                }
            }
            output.k_move[i] = k;
        }
        if (act[i].action == GAME_ACTION_MINE)
        {
            int k = 1;
            for (int j = 0; j < num_players; j++)
            {
                if (i == j)
                    continue;
                if (act[j].action == GAME_ACTION_MINE && cur[j].node == cur[i].node)
                {
                    k++;
                }
            }
            output.k_mine[i] = k;
        }
        if (act[i].buy_timing == BUY_BEFORE)
        {
            int k = 1;
            for (int j = 0; j < num_players; j++)
            {
                if (i == j)
                    continue;
                if (act[j].buy_timing == BUY_BEFORE && cur[j].node == cur[i].node)
                {
                    k++;
                }
            }
            output.k_buy_before[i] = k;
        }
        if (act[i].buy_timing == BUY_AFTER)
        {
            int k = 1;
            for (int j = 0; j < num_players; j++)
            {
                if (i == j)
                    continue;
                if (act[j].buy_timing == BUY_AFTER && next_node[j] == next_node[i])
                {
                    k++;
                }
            }
            output.k_buy_after[i] = k;
        }
    }

    for (int i = 0; i < num_players; i++)
    {
        MultiPlayerState s = cur[i];
        if (!s.alive || s.finished)
        {
            output.new_states[i] = s;
            continue;
        }

        if (act[i].buy_timing == BUY_BEFORE && act[i].buy_water + act[i].buy_food > 0)
        {
            int price_factor = VILLAGE_MULTIPLIER * output.k_buy_before[i];
            if (input->day == 0 && s.node == cfg->start_node)
                price_factor = 1;
            apply_buy(&s, act[i].buy_water, act[i].buy_food, price_factor, cfg->max_weight);
        }

        int base_w = CONSUMPTION[input->weather][0];
        int base_f = CONSUMPTION[input->weather][1];
        int mult = 1;
        if (act[i].action == GAME_ACTION_MOVE)
            mult = MOVE_MULTIPLIER * output.k_move[i];
        else if (act[i].action == GAME_ACTION_MINE)
            mult = MINE_MULTIPLIER * output.k_mine[i];

        int w_cost = base_w * mult;
        int f_cost = base_f * mult;

        s.water -= w_cost;
        s.food -= f_cost;

        if (s.water < 0 || s.food < 0)
        {
            s.alive = 0;
            output.new_states[i] = s;
            continue;
        }

        if (act[i].action == GAME_ACTION_MINE)
        {
            s.money += cfg->base_revenue / (double)output.k_mine[i];
        }

        s.node = next_node[i];
        if (s.node == cfg->end_node)
        {
            if (!s.finished)
                s.finish_day = input->day;
            s.finished = 1;
        }

        if (s.alive && !s.finished && act[i].buy_timing == BUY_AFTER && act[i].buy_water + act[i].buy_food > 0)
        {
            int price_factor = VILLAGE_MULTIPLIER * output.k_buy_after[i];
            apply_buy(&s, act[i].buy_water, act[i].buy_food, price_factor, cfg->max_weight);
        }

        output.new_states[i] = s;
    }

    return output;
}

GameResult simulate_full_game(const MultiGameConfig *cfg,
                              const Graph *g,
                              MultiPlayerState initial_states[],
                              PlayerAction *strategies[MAX_PLAYERS],
                              const Weather *weather_seq,
                              int num_players,
                              int max_days)
{
    GameResult result;
    memset(&result, 0, sizeof(result));

    MultiPlayerState current_states[MAX_PLAYERS];
    for (int i = 0; i < num_players; i++)
    {
        current_states[i] = initial_states[i];
        result.survival[i] = 1;
        result.finished[i] = 0;
        result.finish_day[i] = -1;
    }

    for (int day = 0; day < max_days; day++)
    {
        DaySimulationInput input;
        input.day = day;
        input.weather = weather_seq[day];
        for (int i = 0; i < num_players; i++)
        {
            input.states[i] = current_states[i];
            input.actions[i] = strategies[i][day];
        }

        DaySimulationOutput output = simulate_day(cfg, g, &input, num_players);

        for (int i = 0; i < num_players; i++)
        {
            current_states[i] = output.new_states[i];
            result.total_congestion += output.k_move[i] + output.k_mine[i] +
                                       output.k_buy_before[i] + output.k_buy_after[i];
        }

        int all_done = 1;
        for (int i = 0; i < num_players; i++)
        {
            if (current_states[i].alive && !current_states[i].finished)
            {
                all_done = 0;
                break;
            }
        }
        if (all_done)
            break;
    }

    for (int i = 0; i < num_players; i++)
    {
        result.survival[i] = current_states[i].alive;
        result.finished[i] = current_states[i].finished;
        result.finish_day[i] = current_states[i].finish_day;
        if (!current_states[i].alive)
        {
            result.final_assets[i] = -10000.0;
        }
        else if (current_states[i].finished)
        {
            result.final_assets[i] = compute_assets_from_state(&current_states[i]);
        }
        else
        {
            result.final_assets[i] = 0.0;
        }
    }

    for (int i = 0; i < num_players; i++)
    {
        if (result.finished[i])
        {
            result.success = 1;
            break;
        }
    }

    return result;
}
