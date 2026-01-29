#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

#include "common/graph.h"
#include "common/weather.h"
#include "common/strategy.h"

typedef struct
{
    int runs;
    int success;
    double mean_assets;
    double m2_assets;
    int min_assets;
    int max_assets;
} Stats;

static void stats_init(Stats *s)
{
    s->runs = 0;
    s->success = 0;
    s->mean_assets = 0.0;
    s->m2_assets = 0.0;
    s->min_assets = 1 << 30;
    s->max_assets = 0;
}

static void stats_add(Stats *s, int assets, int success)
{
    s->runs++;
    if (success)
        s->success++;
    if (assets < s->min_assets)
        s->min_assets = assets;
    if (assets > s->max_assets)
        s->max_assets = assets;

    double delta = assets - s->mean_assets;
    s->mean_assets += delta / s->runs;
    double delta2 = assets - s->mean_assets;
    s->m2_assets += delta * delta2;
}

static WeatherMode parse_mode(const char *value)
{
    if (strcmp(value, "stat") == 0)
        return WEATHER_MODE_STATISTIC;
    if (strcmp(value, "adv") == 0)
        return WEATHER_MODE_ADVERSARIAL;
    if (strcmp(value, "constrained") == 0)
        return WEATHER_MODE_CONSTRAINED;
    return WEATHER_MODE_UNIFORM;
}

static void print_usage(void)
{
    printf("Usage: level_4_robust [--runs N] [--seed S] [--mode uniform|stat|adv|constrained] [--gamma G] [--csv FILE] [--verbose]\n");
}

int main(int argc, char **argv)
{
    int runs = 1;
    int verbose = 0;
    int gamma = 6;
    unsigned int seed = (unsigned int)time(NULL);
    WeatherMode mode = WEATHER_MODE_CONSTRAINED;
    const char *csv_path = NULL;
    FILE *csv = NULL;

    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--runs") == 0 && i + 1 < argc)
        {
            runs = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc)
        {
            seed = (unsigned int)atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc)
        {
            mode = parse_mode(argv[++i]);
        }
        else if (strcmp(argv[i], "--gamma") == 0 && i + 1 < argc)
        {
            gamma = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--csv") == 0 && i + 1 < argc)
        {
            csv_path = argv[++i];
        }
        else if (strcmp(argv[i], "--verbose") == 0)
        {
            verbose = 1;
        }
        else if (strcmp(argv[i], "--help") == 0)
        {
            print_usage();
            return 0;
        }
    }

    srand(seed);

    if (csv_path)
    {
        csv = fopen(csv_path, "w");
        if (!csv)
        {
            printf("Failed to open csv output: %s\n", csv_path);
            return 1;
        }
        fprintf(csv, "run,success,assets\n");
    }

    GameConfig cfg = {
        .level = 4,
        .max_days = 30,
        .start_money = 10000,
        .max_weight = 1200,
        .start_node = 1,
        .end_node = 25,
        .base_revenue = 1000,
        .mine_nodes = {18},
        .mine_count = 1,
        .village_nodes = {14},
        .village_count = 1,
        .sand_budget_default = gamma};

    const Graph *g = get_graph_level(4);
    if (!g)
    {
        printf("Graph for level 4 not found.\n");
        return 1;
    }

    int weather[30];
    Stats stats;
    stats_init(&stats);

    for (int run = 0; run < runs; run++)
    {
        generate_weather(weather, cfg.max_days, mode, gamma, cfg.level);
        SimResult r = run_simulation(&cfg, g, weather, cfg.max_days, verbose && runs == 1);
        stats_add(&stats, r.final_assets, r.success);
        if (csv)
            fprintf(csv, "%d,%d,%d\n", run + 1, r.success, r.final_assets);
    }

    if (csv)
        fclose(csv);

    if (runs > 1 || !verbose)
    {
        double variance = (stats.runs > 1) ? (stats.m2_assets / (stats.runs - 1)) : 0.0;
        double std = sqrt(variance);
        printf("Level 4 Summary (gamma=%d, mode=%s)\n", gamma,
               mode == WEATHER_MODE_CONSTRAINED ? "constrained" :
               mode == WEATHER_MODE_ADVERSARIAL ? "adv" :
               mode == WEATHER_MODE_STATISTIC ? "stat" : "uniform");
        printf("Runs: %d | Success: %d (%.2f%%)\n",
               stats.runs, stats.success, stats.runs > 0 ? 100.0 * stats.success / stats.runs : 0.0);
        printf("Assets: mean %.2f | std %.2f | min %d | max %d\n",
               stats.mean_assets, std, stats.min_assets, stats.max_assets);
    }

    return 0;
}
