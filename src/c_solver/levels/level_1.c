#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_DAYS 31
#define MAX_NODES 28
#define MAX_W 401
#define MAX_F 601
#define MAX_WEIGHT 1200
#define START_MONEY 10000
#define START_NODE 1
#define END_NODE 27
#define MINE_NODE 12
#define VILLAGE_NODE 15

// --- 精度调参宏 ---
#define STEP_VILLAGE 1 // 村庄购买步长
#define STEP_START 1   // 初始购买步长

// 状态结构体
typedef struct
{
    int money; // 改为 int，防止溢出
    unsigned int prev_idx;
} StateCell;

// 索引宏：将 4 维空间映射到 1 维
// (node: 28) * (water: 401) * (food: 601) * (stay: 2)
#define STATE_COUNT (MAX_NODES * MAX_W * MAX_F * 2)
#define GET_IDX(n, w, f, s) ((unsigned int)(n) * MAX_W * MAX_F * 2 + (unsigned int)(w) * MAX_F * 2 + (unsigned int)(f) * 2 + (s))

// 全局内存分配 (约 31 * 2.5GB 可能超限，我们只保留当前天和下一天，路径回溯使用磁盘或压缩存储)
// 为了保证严谨性，我们先尝试分配全量内存，如果系统内存不足，再降级为 2 层滚动数组
StateCell (*memo)[STATE_COUNT] = NULL;

int consumption[4][2] = {{0, 0}, {5, 7}, {8, 6}, {10, 10}};
int weather_seq[] = {0, 2, 2, 1, 3, 1, 2, 3, 1, 2, 2, 3, 2, 1, 2, 2, 2, 3, 3, 2, 2, 1, 1, 2, 1, 3, 2, 1, 1, 2, 2};

int graph[MAX_NODES][10] = {
    [1] = {2, 2, 25},
    [2] = {2, 1, 3},
    [3] = {3, 2, 4, 25},
    [4] = {4, 3, 5, 24, 25},
    [5] = {3, 4, 6, 24},
    [6] = {4, 5, 7, 23, 24},
    [7] = {3, 6, 8, 22},
    [8] = {3, 7, 9, 22},
    [9] = {7, 8, 10, 15, 16, 17, 21, 22},
    [10] = {4, 9, 11, 13, 15},
    [11] = {3, 10, 12, 13},
    [12] = {3, 11, 13, 14},
    [13] = {5, 10, 11, 12, 14, 15},
    [14] = {4, 12, 13, 15, 16},
    [15] = {5, 9, 10, 13, 14, 16},
    [16] = {5, 9, 14, 15, 17, 18},
    [17] = {4, 9, 16, 18, 21},
    [18] = {4, 16, 17, 19, 20},
    [19] = {2, 18, 20},
    [20] = {3, 18, 19, 21},
    [21] = {6, 9, 17, 20, 22, 23, 27},
    [22] = {5, 7, 8, 9, 21, 23},
    [23] = {5, 6, 21, 22, 24, 26},
    [24] = {6, 4, 5, 6, 23, 25, 26},
    [25] = {5, 1, 3, 4, 24, 26},
    [26] = {4, 23, 24, 25, 27},
    [27] = {2, 21, 26}};

void update_state(int d, int n, int w, int f, int s, int m, unsigned int prev)
{
    if (w < 0 || f < 0 || w >= MAX_W || f >= MAX_F)
        return;
    unsigned int idx = GET_IDX(n, w, f, s);
    if (m > memo[d][idx].money)
    {
        memo[d][idx].money = m;
        memo[d][idx].prev_idx = prev;
    }
}

int main()
{
    printf("--- Desert Optimization Solver (Day-by-Day DP) ---\n");
    printf("Allocating memory (this may take a moment)...\n");

    // 分配 31 天的全量状态空间
    memo = calloc(MAX_DAYS, sizeof(*memo));
    if (!memo)
    {
        printf("Error: Could not allocate 2.5GB memory. Please ensure you have enough RAM.\n");
        return 1;
    }

    // 初始化全量状态空间为 -1 (不可达)
    printf("Initializing state space... ");
    fflush(stdout);
    for (int d = 0; d < MAX_DAYS; d++)
    {
        for (unsigned int i = 0; i < STATE_COUNT; i++)
        {
            memo[d][i].money = -1;
        }
    }
    printf("Done.\n");

    // 初始化第一天 (Day 0) 的购买状态
    printf("[Day 0] Initializing purchases (Step: %d)...\n", STEP_START);
    for (int w = 0; w < MAX_W; w += STEP_START)
    {
        for (int f = 0; f < MAX_F; f += STEP_START)
        {
            int weight = w * 3 + f * 2;
            int cost = w * 5 + f * 10;
            if (weight <= MAX_WEIGHT && cost <= START_MONEY)
            {
                update_state(0, START_NODE, w, f, 0, START_MONEY - cost, 0xFFFFFFFF);
            }
        }
    }

    clock_t start_time = clock();

    // 开始逐天推演
    for (int d = 0; d < 30; d++)
    {
        int active_states = 0;
        int current_best = -1;
        int weather = weather_seq[d + 1];

        printf("[Day %d] Processing weather %d... ", d, weather);
        fflush(stdout);

        for (unsigned int idx = 0; idx < STATE_COUNT; idx++)
        {
            if (memo[d][idx].money < 0)
                continue;

            active_states++;
            int m = memo[d][idx].money;
            int s = idx % 2;
            int f = (idx / 2) % MAX_F;
            int w = (idx / (2 * MAX_F)) % MAX_W;
            int n = (idx / (2 * MAX_F * MAX_W));

            // 计算当前总资产 (用于监控输出)
            int assets = m + (w * 5 + f * 10) / 2;
            if (assets > current_best)
                current_best = assets;

            // --- 决策 1: 停留 ---
            int nw = w - consumption[weather][0];
            int nf = f - consumption[weather][1];
            if (nw >= 0 && nf >= 0)
            {
                update_state(d + 1, n, nw, nf, 1, m, idx);
            }

            // --- 决策 2: 行走 (沙暴天不能行走) ---
            if (weather != 3)
            {
                int n_move_w = w - consumption[weather][0] * 2;
                int n_move_f = f - consumption[weather][1] * 2;
                if (n_move_w >= 0 && n_move_f >= 0)
                {
                    for (int i = 1; i <= graph[n][0]; i++)
                    {
                        update_state(d + 1, graph[n][i], n_move_w, n_move_f, 0, m, idx);
                    }
                }
            }

            // --- 决策 3: 挖矿 (只要在矿山即可挖矿，到达当天规则由行动互斥保证) ---
            if (n == MINE_NODE)
            {
                int n_mine_w = w - consumption[weather][0] * 3;
                int n_mine_f = f - consumption[weather][1] * 3;
                if (n_mine_w >= 0 && n_mine_f >= 0)
                {
                    update_state(d + 1, n, n_mine_w, n_mine_f, 1, m + 1000, idx);
                }
            }
        }

        // --- 村庄即时补给 Pass (不消耗天数) ---
        // 这一步在每一天所有基础行动转移完成后执行，确保玩家可以在到达村庄当天补给
        for (int w = 0; w < MAX_W; w++)
        {
            for (int f = 0; f < MAX_F; f++)
            {
                for (int s = 0; s < 2; s++)
                {
                    unsigned int curr_idx = GET_IDX(VILLAGE_NODE, w, f, s);
                    if (memo[d + 1][curr_idx].money < 0)
                        continue;

                    int m = memo[d + 1][curr_idx].money;
                    unsigned int p = memo[d + 1][curr_idx].prev_idx;

                    // 尝试买水 (基准价格 5 -> 村庄 10)
                    if (w + 1 < MAX_W && (w + 1) * 3 + f * 2 <= MAX_WEIGHT && m >= 10)
                    {
                        unsigned int next_idx = GET_IDX(VILLAGE_NODE, w + 1, f, s);
                        if (m - 10 > memo[d + 1][next_idx].money)
                        {
                            memo[d + 1][next_idx].money = m - 10;
                            memo[d + 1][next_idx].prev_idx = p; // 继承前一天的来源，简化路径
                        }
                    }
                    // 尝试买食物 (基准价格 10 -> 村庄 20)
                    if (f + 1 < MAX_F && w * 3 + (f + 1) * 2 <= MAX_WEIGHT && m >= 20)
                    {
                        unsigned int next_idx = GET_IDX(VILLAGE_NODE, w, f + 1, s);
                        if (m - 20 > memo[d + 1][next_idx].money)
                        {
                            memo[d + 1][next_idx].money = m - 20;
                            memo[d + 1][next_idx].prev_idx = p; // 继承前一天的来源，简化路径
                        }
                    }
                }
            }
        }

        printf("Done. Active States: %d, Max Assets: %d\n", active_states, current_best);
    }

    // 寻找最终最优解
    int final_best = -1;
    unsigned int final_idx = 0;
    int final_day = 0;

    for (int d = 1; d <= 30; d++)
    {
        for (int w = 0; w < MAX_W; w++)
        {
            for (int f = 0; f < MAX_F; f++)
            {
                unsigned int idx = GET_IDX(END_NODE, w, f, 0);
                if (memo[d][idx].money >= 0)
                {
                    int assets = memo[d][idx].money + (w * 5 + f * 10) / 2;
                    if (assets > final_best)
                    {
                        final_best = assets;
                        final_idx = idx;
                        final_day = d;
                    }
                }
                idx = GET_IDX(END_NODE, w, f, 1);
                if (memo[d][idx].money >= 0)
                {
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
        printf("\n--- OPTIMAL STRATEGY FOUND ---\n");
        printf("Global Optimal Assets: %d\n", final_best);

        // 路径回溯
        unsigned int path[MAX_DAYS];
        unsigned int curr = final_idx;
        for (int d = final_day; d >= 0; d--)
        {
            path[d] = curr;
            curr = memo[d][curr].prev_idx;
        }

        printf("%-6s | %-4s | %-5s | %-5s | %-6s | %-6s\n", "Day", "Node", "Water", "Food", "Money", "Assets");
        printf("----------------------------------------------------------\n");
        for (int d = 0; d <= final_day; d++)
        {
            unsigned int idx = path[d];
            int s = idx % 2;
            int f = (idx / 2) % MAX_F;
            int w = (idx / (2 * MAX_F)) % MAX_W;
            int n = (idx / (2 * MAX_F * MAX_W));
            int m = memo[d][idx].money;
            int assets = m + (w * 5 + f * 10) / 2;
            printf("Day %-2d | %-4d | %-5d | %-5d | %-6d | %-6d\n", d, n, w, f, m, assets);
        }
    }
    else
    {
        printf("\nNo solution found. Check constraints.\n");
    }

    free(memo);
    return 0;
}
