#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

#include "game/game_sim.h"
#include "common/graph.h"
#include "common/weather.h"

#define MAX_DAYS_L5 10
#define MAX_STRATEGIES 300
#define WATER_WEIGHT 3
#define FOOD_WEIGHT 2
#define WATER_PRICE 5
#define FOOD_PRICE 10
#define MOVE_MULTIPLIER 1
#define MINE_MULTIPLIER 1

static const int CONSUMPTION[3][2] = {
    {3, 4},   /* SUNNY */
    {9, 9},   /* HOT */
    {10, 10}  /* SANDSTORM */
};

static const int L5_WEATHER[MAX_DAYS_L5] = {WEATHER_SUNNY, WEATHER_HOT, WEATHER_SUNNY, WEATHER_SUNNY, WEATHER_SUNNY,
                                            WEATHER_SUNNY, WEATHER_HOT, WEATHER_HOT, WEATHER_HOT, WEATHER_HOT};

typedef enum
{
    STRATEGY_VIA_MINE = 0,
    STRATEGY_DIRECT = 1,
    STRATEGY_VIA_MINE_DELAY = 2,
    STRATEGY_DIRECT_FAST = 3
} Level5StrategyType;

typedef struct
{
    Level5StrategyType type;
    int mine_days;
    int resource_level;
    int delay_days;
} CompactStrategy;

typedef struct
{
    int s1;
    int s2;
    double payoff1;
    double payoff2;
    double dev1;
    double dev2;
    int is_nash;
} NashResult;

static int build_path(const Graph *g, int start, int goal, int *path, int max_len)
{
    int dist[MAX_GRAPH_NODES];
    compute_distances_from(g, goal, dist);
    if (start <= 0 || goal <= 0 || dist[start] < 0)
        return 0;

    int len = 0;
    int cur = start;
    path[len++] = cur;
    while (cur != goal && len < max_len)
    {
        int best = cur;
        int best_dist = dist[cur];
        int deg = g->neighbors[cur][0];
        for (int i = 1; i <= deg; i++)
        {
            int v = g->neighbors[cur][i];
            if (dist[v] >= 0 && dist[v] < best_dist)
            {
                best = v;
                best_dist = dist[v];
            }
        }
        if (best == cur)
            break;
        cur = best;
        path[len++] = cur;
    }
    return (cur == goal) ? len : 0;
}

static void init_actions(PlayerAction *actions, int days)
{
    for (int d = 0; d < days; d++)
    {
        actions[d].action = GAME_ACTION_STAY;
        actions[d].target_node = -1;
        actions[d].buy_water = 0;
        actions[d].buy_food = 0;
        actions[d].buy_timing = BUY_NONE;
    }
}

static void compute_initial_purchase(const CompactStrategy *cs,
                                     const PlayerAction *actions,
                                     const MultiGameConfig *cfg,
                                     int *buy_w,
                                     int *buy_f)
{
    int base_w = 0;
    int base_f = 0;

    for (int d = 0; d < cfg->max_days; d++)
    {
        int mult = 1;
        if (actions[d].action == GAME_ACTION_MOVE)
            mult = MOVE_MULTIPLIER;
        else if (actions[d].action == GAME_ACTION_MINE)
            mult = MINE_MULTIPLIER;

        base_w += CONSUMPTION[L5_WEATHER[d]][0] * mult;
        base_f += CONSUMPTION[L5_WEATHER[d]][1] * mult;
    }

    double factor = 1.0;
    if (cs->resource_level == 2)
        factor = 1.15;
    else if (cs->resource_level >= 3)
        factor = 1.30;

    double w = ceil(base_w * factor);
    double f = ceil(base_f * factor);

    double weight = w * WATER_WEIGHT + f * FOOD_WEIGHT;
    double cost = w * WATER_PRICE + f * FOOD_PRICE;

    double scale = 1.0;
    if (weight > cfg->max_weight)
        scale = fmin(scale, cfg->max_weight / weight);
    if (cost > cfg->start_money)
        scale = fmin(scale, cfg->start_money / cost);

    w = floor(w * scale);
    f = floor(f * scale);

    if (w < 0)
        w = 0;
    if (f < 0)
        f = 0;

    *buy_w = (int)w;
    *buy_f = (int)f;
}

static void expand_strategy(const CompactStrategy *cs,
                            const Graph *g,
                            const MultiGameConfig *cfg,
                            PlayerAction *actions)
{
    init_actions(actions, cfg->max_days);

    int path_to_mine[MAX_GRAPH_NODES];
    int path_to_end[MAX_GRAPH_NODES];
    int len_to_mine = 0;
    int len_to_end = 0;

    if (cs->type == STRATEGY_VIA_MINE || cs->type == STRATEGY_VIA_MINE_DELAY)
    {
        len_to_mine = build_path(g, cfg->start_node, cfg->mine_nodes[0], path_to_mine, MAX_GRAPH_NODES);
        len_to_end = build_path(g, cfg->mine_nodes[0], cfg->end_node, path_to_end, MAX_GRAPH_NODES);
    }
    else
    {
        len_to_end = build_path(g, cfg->start_node, cfg->end_node, path_to_end, MAX_GRAPH_NODES);
    }

    int day = 0;
    for (; day < cs->delay_days && day < cfg->max_days; day++)
    {
        actions[day].action = GAME_ACTION_STAY;
    }

    if (len_to_mine > 0)
    {
        for (int i = 1; i < len_to_mine && day < cfg->max_days; i++)
        {
            actions[day].action = GAME_ACTION_MOVE;
            actions[day].target_node = path_to_mine[i];
            day++;
        }

        for (int i = 0; i < cs->mine_days && day < cfg->max_days; i++)
        {
            actions[day].action = GAME_ACTION_MINE;
            day++;
        }

        for (int i = 1; i < len_to_end && day < cfg->max_days; i++)
        {
            actions[day].action = GAME_ACTION_MOVE;
            actions[day].target_node = path_to_end[i];
            day++;
        }
    }
    else if (len_to_end > 0)
    {
        for (int i = 1; i < len_to_end && day < cfg->max_days; i++)
        {
            actions[day].action = GAME_ACTION_MOVE;
            actions[day].target_node = path_to_end[i];
            day++;
        }
    }

    int buy_w = 0, buy_f = 0;
    compute_initial_purchase(cs, actions, cfg, &buy_w, &buy_f);
    actions[0].buy_timing = BUY_BEFORE;
    actions[0].buy_water = buy_w;
    actions[0].buy_food = buy_f;
}

static void generate_all_strategies(CompactStrategy *strategies, int *count, const Graph *g, const MultiGameConfig *cfg)
{
    *count = 0;
    for (int type = 0; type < 4; type++)
    {
        for (int mine = 0; mine <= 4; mine++)
        {
            for (int res = 1; res <= 3; res++)
            {
                for (int delay = 0; delay <= 2; delay++)
                {
                    if ((type == STRATEGY_DIRECT || type == STRATEGY_DIRECT_FAST) && mine > 0)
                        continue;

                    CompactStrategy cs = {(Level5StrategyType)type, mine, res, delay};
                    PlayerAction tmp[MAX_DAYS_L5];
                    expand_strategy(&cs, g, cfg, tmp);

                    int valid = 0;
                    for (int d = 0; d < cfg->max_days; d++)
                    {
                        if (tmp[d].action == GAME_ACTION_MOVE || tmp[d].action == GAME_ACTION_MINE)
                        {
                            valid = 1;
                            break;
                        }
                    }
                    if (!valid)
                        continue;

                    strategies[*count] = cs;
                    (*count)++;
                    if (*count >= MAX_STRATEGIES)
                        return;
                }
            }
        }
    }
}

static void strategy_name(const CompactStrategy *cs, char *buf, size_t buflen)
{
    const char *type_str = "direct";
    if (cs->type == STRATEGY_VIA_MINE)
        type_str = "via_mine";
    else if (cs->type == STRATEGY_VIA_MINE_DELAY)
        type_str = "via_mine_delay";
    else if (cs->type == STRATEGY_DIRECT_FAST)
        type_str = "direct_fast";

    snprintf(buf, buflen, "%s_m%d_r%d_d%d", type_str, cs->mine_days, cs->resource_level, cs->delay_days);
}

int main(void)
{
#ifdef _WIN32
    _mkdir("results");
    _mkdir("results\\runs");
#else
    mkdir("results", 0755);
    mkdir("results/runs", 0755);
#endif
    MultiGameConfig cfg = {
        .max_days = MAX_DAYS_L5,
        .max_weight = 1200,
        .start_money = 10000,
        .start_node = 1,
        .end_node = 13,
        .mine_nodes = {9},
        .mine_count = 1,
        .village_count = 0,
        .base_revenue = 200
    };

    const Graph *g = get_graph_level(3);
    if (!g)
    {
        printf("Graph for level 5 not found.\n");
        return 1;
    }

    CompactStrategy strategies[MAX_STRATEGIES];
    int num_strategies = 0;
    generate_all_strategies(strategies, &num_strategies, g, &cfg);

    printf("Level 5 strategy count: %d\n", num_strategies);
    if (num_strategies <= 0)
        return 1;

    double payoff1[MAX_STRATEGIES][MAX_STRATEGIES];
    double payoff2[MAX_STRATEGIES][MAX_STRATEGIES];

    for (int i = 0; i < num_strategies; i++)
    {
        for (int j = 0; j < num_strategies; j++)
        {
            PlayerAction p1[MAX_DAYS_L5];
            PlayerAction p2[MAX_DAYS_L5];
            expand_strategy(&strategies[i], g, &cfg, p1);
            expand_strategy(&strategies[j], g, &cfg, p2);

            MultiPlayerState init_states[MAX_PLAYERS];
            init_multiplayer_states(init_states, 2, &cfg);

            PlayerAction *acts[MAX_PLAYERS] = {p1, p2};
            Weather weather_seq[MAX_DAYS_L5];
            for (int d = 0; d < MAX_DAYS_L5; d++)
                weather_seq[d] = (Weather)L5_WEATHER[d];

            GameResult r = simulate_full_game(&cfg, g, init_states, acts, weather_seq, 2, MAX_DAYS_L5);
            payoff1[i][j] = r.final_assets[0];
            payoff2[i][j] = r.final_assets[1];
        }
    }

    double best_response_1[MAX_STRATEGIES];
    double best_response_2[MAX_STRATEGIES];
    for (int j = 0; j < num_strategies; j++)
    {
        double best = -1e9;
        for (int i = 0; i < num_strategies; i++)
        {
            if (payoff1[i][j] > best)
                best = payoff1[i][j];
        }
        best_response_1[j] = best;
    }
    for (int i = 0; i < num_strategies; i++)
    {
        double best = -1e9;
        for (int j = 0; j < num_strategies; j++)
        {
            if (payoff2[i][j] > best)
                best = payoff2[i][j];
        }
        best_response_2[i] = best;
    }

    FILE *csv = fopen("results/runs/level5_nash_results.csv", "w");
    if (!csv)
    {
        printf("Failed to open results/runs/level5_nash_results.csv\n");
        return 1;
    }
    fprintf(csv, "s1,s2,p1_payoff,p2_payoff,dev1,dev2,is_nash\n");

    FILE *eq = fopen("results/runs/level5_equilibrium.csv", "w");
    if (!eq)
    {
        fclose(csv);
        printf("Failed to open results/runs/level5_equilibrium.csv\n");
        return 1;
    }
    fprintf(eq, "s1,s2,p1_payoff,p2_payoff\n");

    double eps = 1e-6;
    int nash_count = 0;
    for (int i = 0; i < num_strategies; i++)
    {
        for (int j = 0; j < num_strategies; j++)
        {
            double dev1 = best_response_1[j] - payoff1[i][j];
            double dev2 = best_response_2[i] - payoff2[i][j];
            int is_nash = (dev1 <= eps && dev2 <= eps);

            char name1[64], name2[64];
            strategy_name(&strategies[i], name1, sizeof(name1));
            strategy_name(&strategies[j], name2, sizeof(name2));

            fprintf(csv, "%s,%s,%.2f,%.2f,%.2f,%.2f,%d\n",
                    name1, name2, payoff1[i][j], payoff2[i][j], dev1, dev2, is_nash);

            if (is_nash)
            {
                fprintf(eq, "%s,%s,%.2f,%.2f\n", name1, name2, payoff1[i][j], payoff2[i][j]);
                nash_count++;
            }
        }
    }

    fclose(csv);
    fclose(eq);

    printf("Nash equilibria found: %d\n", nash_count);
    printf("Results saved to results/runs/level5_nash_results.csv and results/runs/level5_equilibrium.csv\n");

    return 0;
}
