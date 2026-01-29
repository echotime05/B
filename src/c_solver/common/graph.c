#include <stddef.h>
#include "graph.h"

static const Graph GRAPH_LEVEL_3 = {
    .node_count = 13,
    .neighbors = {
        [1] = {3, 2, 4, 5},
        [2] = {3, 1, 3, 4},
        [3] = {4, 2, 4, 8, 9},
        [4] = {6, 1, 2, 3, 5, 6, 7},
        [5] = {3, 1, 4, 6},
        [6] = {5, 4, 5, 7, 12, 13},
        [7] = {4, 4, 6, 11, 12},
        [8] = {2, 3, 9},
        [9] = {4, 3, 8, 10, 11},
        [10] = {3, 9, 11, 13},
        [11] = {5, 7, 9, 10, 12, 13},
        [12] = {4, 6, 7, 11, 13},
        [13] = {4, 6, 10, 11, 12},
    },
};

static const Graph GRAPH_LEVEL_4 = {
    .node_count = 25,
    .neighbors = {
        [1] = {2, 2, 6},
        [2] = {3, 1, 3, 7},
        [3] = {3, 2, 4, 8},
        [4] = {3, 3, 5, 9},
        [5] = {2, 4, 10},
        [6] = {3, 1, 7, 11},
        [7] = {4, 2, 6, 8, 12},
        [8] = {4, 3, 7, 9, 13},
        [9] = {4, 4, 8, 10, 14},
        [10] = {3, 5, 9, 15},
        [11] = {3, 6, 12, 16},
        [12] = {4, 7, 11, 13, 17},
        [13] = {4, 8, 12, 14, 18},
        [14] = {4, 9, 13, 15, 19},
        [15] = {3, 10, 14, 20},
        [16] = {3, 11, 17, 21},
        [17] = {4, 12, 16, 18, 22},
        [18] = {4, 13, 17, 19, 23},
        [19] = {4, 14, 18, 20, 24},
        [20] = {3, 15, 19, 25},
        [21] = {2, 16, 22},
        [22] = {3, 17, 21, 23},
        [23] = {3, 18, 22, 24},
        [24] = {3, 19, 23, 25},
        [25] = {2, 20, 24},
    },
};

const Graph *get_graph_level(int level)
{
    if (level == 3 || level == 5)
        return &GRAPH_LEVEL_3;
    if (level == 4 || level == 6)
        return &GRAPH_LEVEL_4;
    return NULL;
}

void compute_distances_from(const Graph *g, int src, int dist[MAX_GRAPH_NODES])
{
    int queue[MAX_GRAPH_NODES];
    int head = 0;
    int tail = 0;

    for (int i = 0; i < MAX_GRAPH_NODES; i++)
        dist[i] = -1;

    dist[src] = 0;
    queue[tail++] = src;

    while (head < tail)
    {
        int u = queue[head++];
        int deg = g->neighbors[u][0];
        for (int i = 1; i <= deg; i++)
        {
            int v = g->neighbors[u][i];
            if (dist[v] < 0)
            {
                dist[v] = dist[u] + 1;
                queue[tail++] = v;
            }
        }
    }
}

int shortest_distance(const Graph *g, int src, int dst)
{
    int dist[MAX_GRAPH_NODES];
    compute_distances_from(g, src, dist);
    return dist[dst];
}

int is_node_in_list(int node, const int *list, int count)
{
    for (int i = 0; i < count; i++)
    {
        if (list[i] == node)
            return 1;
    }
    return 0;
}
