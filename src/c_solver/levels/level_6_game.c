#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

#include "game/game_sim.h"
#include "common/graph.h"
#include "common/weather.h"

#define MAX_DAYS_L6 30
#define SAND_BUDGET_L6 6

#define WATER_WEIGHT 3
#define FOOD_WEIGHT 2

static const double ALPHA_GRID[] = {0.0, 0.25, 0.5, 0.75, 1.0};
static const double BETA_GRID[] = {0.4, 0.55, 0.7, 0.85, 1.0};
static const double GAMMA_GRID[] = {0.0, 0.25, 0.5, 0.75, 1.0};

static const int CONSUMPTION[3][2] = {
    {3, 4},
    {9, 9},
    {10, 10}
};

typedef struct
{
    double alpha;
    double beta;
    double gamma;
} StrategyParams;

typedef struct
{
    double avg_survival_rate;
    double avg_assets;
    double std_assets;
    double avg_congestion;
    double success_rate;
    double avg_assets_player[MAX_PLAYERS];
} StrategyEvaluation;

static int total_weight(int water, int food)
{
    return water * WATER_WEIGHT + food * FOOD_WEIGHT;
}

static int is_mine_node(const MultiGameConfig *cfg, int node)
{
    return is_node_in_list_mp(node, cfg->mine_nodes, cfg->mine_count);
}

static int is_village_node(const MultiGameConfig *cfg, int node)
{
    return is_node_in_list_mp(node, cfg->village_nodes, cfg->village_count);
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

    int candidates[MAX_GRAPH_NODES];
    int cand_count = 0;

    int deg = g->neighbors[current_node][0];
    for (int i = 1; i <= deg; i++)
    {
        int v = g->neighbors[current_node][i];
        if (dist[v] >= 0 && dist[v] < best_dist)
        {
            best_dist = dist[v];
            best_neighbor = v;
            cand_count = 0;
            candidates[cand_count++] = v;
        }
        else if (dist[v] >= 0 && dist[v] == best_dist)
        {
            candidates[cand_count++] = v;
        }
    }
    if (cand_count <= 0)
        return best_neighbor;
    int pick = rand() % cand_count;
    return candidates[pick];
}

static void compute_safety_stock(const Graph *g, int current_node, int target_node, int sand_budget,
                                 int *min_water, int *min_food)
{
    int dist = shortest_distance(g, current_node, target_node);
    if (dist < 0)
    {
        *min_water = 1 << 30;
        *min_food = 1 << 30;
        return;
    }

    int base_water = 2 * dist * CONSUMPTION[WEATHER_HOT][0];
    int base_food = 2 * dist * CONSUMPTION[WEATHER_HOT][1];
    base_water += sand_budget * CONSUMPTION[WEATHER_SANDSTORM][0];
    base_food += sand_budget * CONSUMPTION[WEATHER_SANDSTORM][1];

    *min_water = base_water;
    *min_food = base_food;
}

static int count_others_at_node(const MultiPlayerState others[], int num_others, int node)
{
    int count = 0;
    for (int i = 0; i < num_others; i++)
    {
        if (others[i].alive && !others[i].finished && others[i].node == node)
            count++;
    }
    return count;
}

static void decide_action(const MultiGameConfig *cfg,
                          const Graph *g,
                          const MultiPlayerState *me,
                          const MultiPlayerState others[],
                          int num_others,
                          Weather today,
                          int day,
                          int total_days,
                          const StrategyParams *params,
                          PlayerAction *out)
{
    out->action = GAME_ACTION_STAY;
    out->target_node = me->node;
    out->buy_timing = BUY_NONE;
    out->buy_water = 0;
    out->buy_food = 0;

    if (!me->alive || me->finished)
        return;

    int at_village = is_village_node(cfg, me->node);
    int at_start_day0 = (day == 0 && me->node == cfg->start_node);
    int at_mine = is_mine_node(cfg, me->node);

    int min_w = 0, min_f = 0;
    compute_safety_stock(g, me->node, cfg->end_node, SAND_BUDGET_L6, &min_w, &min_f);
    int need_buy = (me->water < min_w || me->food < min_f);

    if ((at_village || at_start_day0) && need_buy)
    {
        int crowd = count_others_at_node(others, num_others, me->node);
        double r = (double)rand() / (double)RAND_MAX;
        int force_buy = (day == 0) || (me->water == 0 && me->food == 0);
        if (force_buy || !(crowd >= 1 && r < params->gamma))
        {
            int buy_w = min_w - me->water;
            int buy_f = min_f - me->food;
            if (buy_w < 0)
                buy_w = 0;
            if (buy_f < 0)
                buy_f = 0;
            out->buy_timing = BUY_BEFORE;
            out->buy_water = buy_w;
            out->buy_food = buy_f;
        }
    }

    double weight_ratio = total_weight(me->water, me->food) / (double)cfg->max_weight;
    if (at_mine && weight_ratio > params->beta && today != WEATHER_SANDSTORM)
    {
        out->action = GAME_ACTION_MINE;
        return;
    }

    int days_left = total_days - day;
    int dist_to_end = shortest_distance(g, me->node, cfg->end_node);
    int urgent = (dist_to_end >= 0 && days_left <= dist_to_end + 1);

    int target = cfg->end_node;
    if (!urgent && need_buy && cfg->village_count > 0)
    {
        int nearest = find_nearest_target(g, me->node, cfg->village_nodes, cfg->village_count);
        if (nearest > 0)
            target = nearest;
    }
    else if (!urgent && cfg->mine_count > 0)
    {
        int mine = cfg->mine_nodes[0];
        int dist_to_mine = shortest_distance(g, me->node, mine);
        int dist_mine_to_end = shortest_distance(g, mine, cfg->end_node);
        if (dist_to_mine >= 0 && dist_mine_to_end >= 0 && days_left > dist_to_mine + dist_mine_to_end + 1)
        {
            target = mine;
        }
    }

    if (target == me->node)
    {
        out->action = GAME_ACTION_STAY;
        return;
    }

    if (params->alpha > 0.0 && !urgent)
    {
        int crowd_here = count_others_at_node(others, num_others, me->node);
        if (crowd_here >= 1)
        {
            double r = (double)rand() / (double)RAND_MAX;
            if (r < params->alpha)
            {
                out->action = GAME_ACTION_STAY;
                out->target_node = me->node;
                return;
            }
        }
    }

    int next = move_toward(g, me->node, target);
    out->action = GAME_ACTION_MOVE;
    out->target_node = next;

    if (params->alpha > 0.0 && !urgent)
    {
        int occupied = count_others_at_node(others, num_others, next);
        if (occupied >= 1)
        {
            double r = (double)rand() / (double)RAND_MAX;
            if (r < params->alpha)
            {
                out->action = GAME_ACTION_STAY;
                out->target_node = me->node;
            }
        }
    }
}

static StrategyEvaluation evaluate_mixed_strategy(const MultiGameConfig *cfg,
                                                  const Graph *g,
                                                  const StrategyParams params[],
                                                  int num_players,
                                                  int num_simulations)
{
    StrategyEvaluation eval;
    memset(&eval, 0, sizeof(eval));

    double assets_sum[MAX_PLAYERS] = {0};
    double assets_sq_sum[MAX_PLAYERS] = {0};
    int survival_count[MAX_PLAYERS] = {0};
    int success_count = 0;
    double congestion_sum = 0;

    Weather weather_seq[MAX_DAYS_L6];

    for (int sim = 0; sim < num_simulations; sim++)
    {
        generate_weather((int *)weather_seq, cfg->max_days, WEATHER_MODE_CONSTRAINED, SAND_BUDGET_L6, 6);

        MultiPlayerState states[MAX_PLAYERS];
        init_multiplayer_states(states, num_players, cfg);

        for (int day = 0; day < cfg->max_days; day++)
        {
            PlayerAction actions[MAX_PLAYERS];
            for (int i = 0; i < num_players; i++)
            {
                MultiPlayerState others[MAX_PLAYERS];
                int idx = 0;
                for (int j = 0; j < num_players; j++)
                {
                    if (j != i)
                        others[idx++] = states[j];
                }
                decide_action(cfg, g, &states[i], others, num_players - 1, weather_seq[day], day, cfg->max_days, &params[i], &actions[i]);
            }

            DaySimulationInput input;
            input.day = day;
            input.weather = weather_seq[day];
            for (int i = 0; i < num_players; i++)
            {
                input.states[i] = states[i];
                input.actions[i] = actions[i];
            }

            DaySimulationOutput output = simulate_day(cfg, g, &input, num_players);
            for (int i = 0; i < num_players; i++)
            {
                states[i] = output.new_states[i];
                congestion_sum += output.k_move[i] + output.k_mine[i] +
                                  output.k_buy_before[i] + output.k_buy_after[i];
            }
        }

        int any_finish = 0;
        for (int i = 0; i < num_players; i++)
        {
            double assets = 0.0;
            if (states[i].alive && states[i].finished)
            {
                assets = compute_assets_from_state(&states[i]);
            }
            else if (!states[i].alive)
            {
                assets = -10000.0;
            }

            assets_sum[i] += assets;
            assets_sq_sum[i] += assets * assets;
            if (states[i].alive)
                survival_count[i]++;
            if (states[i].finished)
                any_finish = 1;
        }

        if (any_finish)
            success_count++;
    }

    double total_assets = 0;
    for (int i = 0; i < num_players; i++)
    {
        eval.avg_assets_player[i] = assets_sum[i] / (double)num_simulations;
        total_assets += eval.avg_assets_player[i];
    }
    eval.avg_assets = total_assets / (double)num_players;

    double variance_sum = 0.0;
    for (int i = 0; i < num_players; i++)
    {
        double mean = eval.avg_assets_player[i];
        double var = assets_sq_sum[i] / (double)num_simulations - mean * mean;
        variance_sum += var;
    }
    eval.std_assets = sqrt(fmax(0.0, variance_sum / (double)num_players));

    int total_survivors = 0;
    for (int i = 0; i < num_players; i++)
        total_survivors += survival_count[i];

    eval.avg_survival_rate = total_survivors / (double)(num_players * num_simulations);
    eval.avg_congestion = congestion_sum / (double)(num_players * num_simulations * cfg->max_days);
    eval.success_rate = success_count / (double)num_simulations;

    return eval;
}

static StrategyEvaluation evaluate_params(const MultiGameConfig *cfg,
                                          const Graph *g,
                                          const StrategyParams *params,
                                          int num_simulations)
{
    StrategyParams params_all[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; i++)
        params_all[i] = *params;
    return evaluate_mixed_strategy(cfg, g, params_all, 3, num_simulations);
}

static StrategyParams find_best_response(const MultiGameConfig *cfg,
                                         const Graph *g,
                                         const StrategyParams others[],
                                         int num_simulations)
{
    StrategyParams best = {0};
    double best_payoff = -1e18;

    for (int ai = 0; ai < (int)(sizeof(ALPHA_GRID) / sizeof(ALPHA_GRID[0])); ai++)
    {
        for (int bi = 0; bi < (int)(sizeof(BETA_GRID) / sizeof(BETA_GRID[0])); bi++)
        {
            for (int gi = 0; gi < (int)(sizeof(GAMMA_GRID) / sizeof(GAMMA_GRID[0])); gi++)
            {
                StrategyParams cand = {ALPHA_GRID[ai], BETA_GRID[bi], GAMMA_GRID[gi]};

                StrategyParams all_params[MAX_PLAYERS];
                all_params[0] = cand;
                all_params[1] = others[0];
                all_params[2] = others[1];

                StrategyEvaluation eval = evaluate_mixed_strategy(cfg, g, all_params, 3, num_simulations);
                double payoff = eval.avg_assets_player[0];
                if (payoff > best_payoff)
                {
                    best_payoff = payoff;
                    best = cand;
                }
            }
        }
    }

    return best;
}

int main(int argc, char **argv)
{
#ifdef _WIN32
    _mkdir("results");
    _mkdir("results\\runs");
#else
    mkdir("results", 0755);
    mkdir("results/runs", 0755);
#endif

    int num_simulations = 200;
    int iterations = 3;
    unsigned int seed = (unsigned int)time(NULL);

    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--sims") == 0 && i + 1 < argc)
            num_simulations = atoi(argv[++i]);
        else if (strcmp(argv[i], "--iters") == 0 && i + 1 < argc)
            iterations = atoi(argv[++i]);
        else if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc)
            seed = (unsigned int)atoi(argv[++i]);
    }

    srand(seed);

    MultiGameConfig cfg = {
        .max_days = MAX_DAYS_L6,
        .max_weight = 1200,
        .start_money = 10000,
        .start_node = 1,
        .end_node = 25,
        .mine_nodes = {18},
        .mine_count = 1,
        .village_nodes = {14},
        .village_count = 1,
        .base_revenue = 1000
    };

    const Graph *g = get_graph_level(4);
    if (!g)
    {
        printf("Graph for level 6 not found.\n");
        return 1;
    }

    FILE *csv = fopen("results/runs/level6_mc_results.csv", "w");
    if (!csv)
    {
        printf("Failed to open results/runs/level6_mc_results.csv\n");
        return 1;
    }
    fprintf(csv, "alpha,beta,gamma,survival_rate,avg_assets,std_assets,avg_congestion,success_rate\n");

    StrategyParams best = {0};
    StrategyEvaluation best_eval;
    double best_score = -1e18;

    int alpha_n = (int)(sizeof(ALPHA_GRID) / sizeof(ALPHA_GRID[0]));
    int beta_n = (int)(sizeof(BETA_GRID) / sizeof(BETA_GRID[0]));
    int gamma_n = (int)(sizeof(GAMMA_GRID) / sizeof(GAMMA_GRID[0]));

    for (int ai = 0; ai < alpha_n; ai++)
    {
        for (int bi = 0; bi < beta_n; bi++)
        {
            for (int gi = 0; gi < gamma_n; gi++)
            {
                StrategyParams params = {ALPHA_GRID[ai], BETA_GRID[bi], GAMMA_GRID[gi]};
                StrategyEvaluation eval = evaluate_params(&cfg, g, &params, num_simulations);
                fprintf(csv, "%.2f,%.2f,%.2f,%.4f,%.2f,%.2f,%.4f,%.4f\n",
                        params.alpha, params.beta, params.gamma,
                        eval.avg_survival_rate, eval.avg_assets, eval.std_assets,
                        eval.avg_congestion, eval.success_rate);

                double score = eval.avg_survival_rate * 10000.0 + eval.avg_assets * 0.1;
                if (score > best_score)
                {
                    best_score = score;
                    best = params;
                    best_eval = eval;
                }
            }
        }
    }
    fclose(csv);

    StrategyParams current_params[MAX_PLAYERS] = {best, best, best};
    for (int iter = 0; iter < iterations; iter++)
    {
        for (int i = 0; i < MAX_PLAYERS; i++)
        {
            StrategyParams others[2];
            int idx = 0;
            for (int j = 0; j < MAX_PLAYERS; j++)
            {
                if (j != i)
                    others[idx++] = current_params[j];
            }
            StrategyParams br = find_best_response(&cfg, g, others, num_simulations / 2 + 1);
            current_params[i] = br;
        }
    }

    StrategyEvaluation final_eval = evaluate_mixed_strategy(&cfg, g, current_params, MAX_PLAYERS, num_simulations);

    FILE *stats = fopen("results/runs/level6_mc_stats.csv", "w");
    if (stats)
    {
        fprintf(stats, "alpha,beta,gamma,survival_rate,avg_assets,std_assets,avg_congestion,success_rate\n");
        fprintf(stats, "%.2f,%.2f,%.2f,%.4f,%.2f,%.2f,%.4f,%.4f\n",
                current_params[0].alpha, current_params[0].beta, current_params[0].gamma,
                final_eval.avg_survival_rate, final_eval.avg_assets, final_eval.std_assets,
                final_eval.avg_congestion, final_eval.success_rate);
        fclose(stats);
    }

    FILE *best_txt = fopen("results/runs/level6_best_params.txt", "w");
    if (best_txt)
    {
        fprintf(best_txt, "Best symmetric params (grid search):\n");
        fprintf(best_txt, "alpha=%.2f beta=%.2f gamma=%.2f\n", best.alpha, best.beta, best.gamma);
        fprintf(best_txt, "survival=%.2f%% avg_assets=%.2f std_assets=%.2f congestion=%.4f\n",
                best_eval.avg_survival_rate * 100.0, best_eval.avg_assets, best_eval.std_assets, best_eval.avg_congestion);
        fprintf(best_txt, "\nApproximate equilibrium params (best response):\n");
        fprintf(best_txt, "alpha=%.2f beta=%.2f gamma=%.2f\n",
                current_params[0].alpha, current_params[0].beta, current_params[0].gamma);
        fprintf(best_txt, "survival=%.2f%% avg_assets=%.2f std_assets=%.2f congestion=%.4f\n",
                final_eval.avg_survival_rate * 100.0, final_eval.avg_assets, final_eval.std_assets, final_eval.avg_congestion);
        fclose(best_txt);
    }

    printf("Level 6 grid results saved to results/runs/level6_mc_results.csv\n");
    printf("Level 6 summary saved to results/runs/level6_mc_stats.csv\n");
    return 0;
}
