#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_DAYS 31
#define MAX_NODES 65
#define MAX_W 401
#define MAX_F 601
#define MAX_WEIGHT 1200
#define START_MONEY 10000
#define START_NODE 1
#define END_NODE 64

// --- 精度调参宏 (可以通过修改这两个值来平衡时间与精度) ---
#define STEP_VILLAGE 1 // 村庄购买步长。建议值：1(最高精度), 5(均衡), 20(快速验证)
#define STEP_START 1   // 初始购买步长。建议值：1, 2, 5

// 状态结构体
typedef struct
{
    int money; // 改为 int，防止挖矿收益累计超过 32767 导致溢出
    unsigned int prev_idx;
} StateCell;

// (W, F) 压缩映射
#define WF_COMBINATIONS 120701
int wf_offsets[MAX_W];

void init_wf_mapping()
{
    int current_offset = 0;
    for (int w = 0; w < MAX_W; w++)
    {
        wf_offsets[w] = current_offset;
        int max_f = (MAX_WEIGHT - 3 * w) / 2;
        current_offset += (max_f + 1);
    }
}

static inline int get_wf_idx(int w, int f)
{
    if (w < 0 || f < 0 || w >= MAX_W)
        return -1;
    int max_f = (MAX_WEIGHT - 3 * w) / 2;
    if (f > max_f)
        return -1;
    return wf_offsets[w] + f;
}

void rev_wf_idx(int idx, int *w, int *f)
{
    for (int i = MAX_W - 1; i >= 0; i--)
    {
        if (idx >= wf_offsets[i])
        {
            *w = i;
            *f = idx - wf_offsets[i];
            return;
        }
    }
}

#define STATE_PER_DAY (MAX_NODES * WF_COMBINATIONS * 2)
#define GET_STATE_IDX(n, wf, s) ((unsigned int)(n) * WF_COMBINATIONS * 2 + (unsigned int)(wf) * 2 + (s))

StateCell (*memo)[STATE_PER_DAY] = NULL;

int consumption[4][2] = {{0, 0}, {5, 7}, {8, 6}, {10, 10}};
int weather_seq[] = {0, 2, 2, 1, 3, 1, 2, 3, 1, 2, 2, 3, 2, 1, 2, 2, 2, 3, 3, 2, 2, 1, 1, 2, 1, 3, 2, 1, 1, 2, 2};

int graph[MAX_NODES][10] = {
    [1] = {2, 2, 9},
    [2] = {4, 1, 3, 9, 10},
    [3] = {4, 2, 4, 10, 11},
    [4] = {4, 3, 5, 11, 12},
    [5] = {4, 4, 6, 12, 13},
    [6] = {4, 5, 7, 13, 14},
    [7] = {4, 6, 8, 14, 15},
    [8] = {3, 7, 15, 16},
    [9] = {5, 1, 2, 10, 17, 18},
    [10] = {6, 2, 3, 9, 11, 18, 19},
    [11] = {6, 3, 4, 10, 12, 19, 20},
    [12] = {6, 4, 5, 11, 13, 20, 21},
    [13] = {6, 5, 6, 12, 14, 21, 22},
    [14] = {6, 6, 7, 13, 15, 22, 23},
    [15] = {6, 7, 8, 14, 16, 23, 24},
    [16] = {3, 8, 15, 24},
    [17] = {3, 9, 18, 25},
    [18] = {6, 9, 10, 17, 19, 25, 26},
    [19] = {6, 10, 11, 18, 20, 26, 27},
    [20] = {6, 11, 12, 19, 21, 27, 28},
    [21] = {6, 12, 13, 20, 22, 28, 29},
    [22] = {6, 13, 14, 21, 23, 29, 30},
    [23] = {6, 14, 15, 22, 24, 30, 31},
    [24] = {5, 15, 16, 23, 31, 32},
    [25] = {5, 17, 18, 26, 33, 34},
    [26] = {6, 18, 19, 25, 27, 34, 35},
    [27] = {6, 19, 20, 26, 28, 35, 36},
    [28] = {6, 20, 21, 27, 29, 36, 37},
    [29] = {6, 21, 22, 28, 30, 37, 38},
    [30] = {6, 22, 23, 29, 31, 38, 39},
    [31] = {6, 23, 24, 30, 32, 39, 40},
    [32] = {3, 24, 31, 40},
    [33] = {3, 25, 34, 41},
    [34] = {6, 25, 26, 33, 35, 41, 42},
    [35] = {6, 26, 27, 34, 36, 42, 43},
    [36] = {6, 27, 28, 35, 37, 43, 44},
    [37] = {6, 28, 29, 36, 38, 44, 45},
    [38] = {6, 29, 30, 37, 39, 45, 46},
    [39] = {6, 30, 31, 38, 40, 46, 47},
    [40] = {5, 31, 32, 39, 47, 48},
    [41] = {5, 33, 34, 42, 49, 50},
    [42] = {6, 34, 35, 41, 43, 50, 51},
    [43] = {6, 35, 36, 42, 44, 51, 52},
    [44] = {6, 36, 37, 43, 45, 52, 53},
    [45] = {6, 37, 38, 44, 46, 53, 54},
    [46] = {6, 38, 39, 45, 47, 54, 55},
    [47] = {6, 39, 40, 46, 48, 55, 56},
    [48] = {3, 40, 47, 56},
    [49] = {3, 41, 50, 57},
    [50] = {6, 41, 42, 49, 51, 57, 58},
    [51] = {6, 42, 43, 50, 52, 58, 59},
    [52] = {6, 43, 44, 51, 53, 59, 60},
    [53] = {6, 44, 45, 52, 54, 60, 61},
    [54] = {6, 45, 46, 53, 55, 61, 62},
    [55] = {6, 46, 47, 54, 56, 62, 63},
    [56] = {5, 47, 48, 55, 63, 64},
    [57] = {3, 49, 50, 58},
    [58] = {4, 50, 51, 57, 59},
    [59] = {4, 51, 52, 58, 60},
    [60] = {4, 52, 53, 59, 61},
    [61] = {4, 53, 54, 60, 62},
    [62] = {4, 54, 55, 61, 63},
    [63] = {4, 55, 56, 62, 64},
    [64] = {2, 56, 63}};

int is_mine(int n) { return (n == 30 || n == 55); }
int is_village(int n) { return (n == 39 || n == 62); }

void update_state(int d, int n, int w, int f, int s, int m, unsigned int prev)
{
    int wf = get_wf_idx(w, f);
    if (wf < 0)
        return;
    unsigned int idx = GET_STATE_IDX(n, wf, s);
    if (m > memo[d][idx].money)
    {
        memo[d][idx].money = m;
        memo[d][idx].prev_idx = prev;
    }
}

int main()
{
    init_wf_mapping();
    printf("--- Desert Optimization Solver (Level 2 - High Precision) ---\n");
    printf("Nodes: 64 | Mines: 30, 55 | Villages: 39, 62\n");
    printf("Allocating memory (~3.9GB)...\n");

    memo = calloc(MAX_DAYS, sizeof(*memo));
    if (!memo)
    {
        printf("Memory Allocation Failed! This program needs ~4GB RAM.\n");
        return 1;
    }

    for (int d = 0; d < MAX_DAYS; d++)
    {
        for (unsigned int i = 0; i < STATE_PER_DAY; i++)
            memo[d][i].money = -1;
    }

    printf("[Day 0] Initializing purchases (Step: %d)...\n", STEP_START);
    for (int w = 0; w < MAX_W; w += STEP_START)
    {
        for (int f = 0; f < MAX_F; f += STEP_START)
        {
            int wt = w * 3 + f * 2;
            int cost = w * 5 + f * 10;
            if (wt <= MAX_WEIGHT && cost <= START_MONEY)
            {
                update_state(0, START_NODE, w, f, 0, START_MONEY - cost, 0xFFFFFFFF);
            }
        }
    }

    clock_t start_time = clock();
    for (int d = 0; d < 30; d++)
    {
        int active = 0, best_a = -1;
        int weather = weather_seq[d + 1];
        printf("[Day %d] Weather %d... ", d, weather);
        fflush(stdout);

        for (unsigned int idx = 0; idx < STATE_PER_DAY; idx++)
        {
            if (memo[d][idx].money < 0)
                continue;
            active++;
            int m = memo[d][idx].money;
            int s = idx % 2;
            int wf_idx = (idx / 2) % WF_COMBINATIONS;
            int n = (idx / (2 * WF_COMBINATIONS));
            int w, f;
            rev_wf_idx(wf_idx, &w, &f);

            int assets = m + (w * 5 + f * 10) / 2;
            if (assets > best_a)
                best_a = assets;

            // 1. 停留
            int nw = w - consumption[weather][0], nf = f - consumption[weather][1];
            if (nw >= 0 && nf >= 0)
            {
                update_state(d + 1, n, nw, nf, 1, m, idx);
            }

            // 2. 行走
            if (weather != 3)
            {
                int n_move_w = w - consumption[weather][0] * 2, n_move_f = f - consumption[weather][1] * 2;
                if (n_move_w >= 0 && n_move_f >= 0)
                {
                    for (int i = 1; i <= graph[n][0]; i++)
                        update_state(d + 1, graph[n][i], n_move_w, n_move_f, 0, m, idx);
                }
            }

            // 3. 挖矿
            if (is_mine(n))
            {
                int n_mine_w = w - consumption[weather][0] * 3, n_mine_f = f - consumption[weather][1] * 3;
                if (n_mine_w >= 0 && n_mine_f >= 0)
                    update_state(d + 1, n, n_mine_w, n_mine_f, 1, m + 1000, idx);
            }
        }

        // --- 村庄即时补给 Pass ---
        for (int n = 1; n < MAX_NODES; n++)
        {
            if (!is_village(n))
                continue;
            for (int w = 0; w < MAX_W; w++)
            {
                for (int f = 0; f < MAX_F; f++)
                {
                    int wf_idx = get_wf_idx(w, f);
                    if (wf_idx < 0)
                        continue;
                    for (int s = 0; s < 2; s++)
                    {
                        unsigned int curr_idx = GET_STATE_IDX(n, wf_idx, s);
                        if (memo[d + 1][curr_idx].money < 0)
                            continue;

                        int m = memo[d + 1][curr_idx].money;
                        unsigned int p = memo[d + 1][curr_idx].prev_idx;

                        // 买水
                        if (w + 1 < MAX_W && (w + 1) * 3 + f * 2 <= MAX_WEIGHT && m >= 10)
                        {
                            int nwf = get_wf_idx(w + 1, f);
                            unsigned int next_idx = GET_STATE_IDX(n, nwf, s);
                            if (m - 10 > memo[d + 1][next_idx].money)
                            {
                                memo[d + 1][next_idx].money = m - 10;
                                memo[d + 1][next_idx].prev_idx = p;
                            }
                        }
                        // 买食物
                        if (f + 1 < MAX_F && w * 3 + (f + 1) * 2 <= MAX_WEIGHT && m >= 20)
                        {
                            int nwf = get_wf_idx(w, f + 1);
                            unsigned int next_idx = GET_STATE_IDX(n, nwf, s);
                            if (m - 20 > memo[d + 1][next_idx].money)
                            {
                                memo[d + 1][next_idx].money = m - 20;
                                memo[d + 1][next_idx].prev_idx = p;
                            }
                        }
                    }
                }
            }
        }

        printf("Done. Active: %d, Max: %d\n", active, best_a);
    }

    int final_best = -1;
    unsigned int final_idx = 0;
    int final_day = 0;
    for (int d = 1; d <= 30; d++)
    {
        for (int wf = 0; wf < WF_COMBINATIONS; wf++)
        {
            for (int s = 0; s < 2; s++)
            {
                unsigned int idx = GET_STATE_IDX(END_NODE, wf, s);
                if (memo[d][idx].money >= 0)
                {
                    int w, f;
                    rev_wf_idx(wf, &w, &f);
                    int assets = memo[d][idx].money + (w * 5 + f * 10) / 2;
                    if (assets > final_best)
                    {
                        final_best = assets;
                        final_idx = idx;
                        final_day = d;
                    }
                }
            }
        }
    }

    if (final_best > 0)
    {
        printf("\n--- OPTIMAL STRATEGY FOUND ---\nGlobal Assets: %d (Day %d)\n", final_best, final_day);
        unsigned int path[MAX_DAYS];
        unsigned int curr = final_idx;
        for (int d = final_day; d >= 0; d--)
        {
            path[d] = curr;
            curr = memo[d][curr].prev_idx;
        }
        printf("%-6s | %-4s | %-5s | %-5s | %-6s | %-6s\n", "Day", "Node", "Water", "Food", "Money", "Assets");
        for (int d = 0; d <= final_day; d++)
        {
            unsigned int idx = path[d];
            int wf_idx = (idx / 2) % WF_COMBINATIONS, n = (idx / (2 * WF_COMBINATIONS)), w, f;
            rev_wf_idx(wf_idx, &w, &f);
            int m = memo[d][idx].money;
            printf("Day %-2d | %-4d | %-5d | %-5d | %-6d | %-6d\n", d, n, w, f, m, m + (w * 5 + f * 10) / 2);
        }
    }
    free(memo);
    return 0;
}
