#ifndef GRAPH_H
#define GRAPH_H

#define MAX_GRAPH_NODES 26
#define MAX_GRAPH_DEGREE 6

typedef struct {
    int node_count;
    int neighbors[MAX_GRAPH_NODES][MAX_GRAPH_DEGREE + 1]; // [node][0] = degree
} Graph;

const Graph *get_graph_level(int level);
int shortest_distance(const Graph *g, int src, int dst);
void compute_distances_from(const Graph *g, int src, int dist[MAX_GRAPH_NODES]);
int is_node_in_list(int node, const int *list, int count);

#endif
