#ifndef GRAPH_H
#define GRAPH_H

#include "dsa_types.h"

#define GRAPH_MAX_NODES 32

typedef struct {
    char message[DSA_MAX_TRACE];
} GraphTraceStep;

typedef struct {
    int num_nodes;
    char names[GRAPH_MAX_NODES][DSA_MAX_STR];
    double adj[GRAPH_MAX_NODES][GRAPH_MAX_NODES]; /* -1.0 means no edge */
} WeightedGraph;

typedef struct {
    int found;
    double total_distance;
    int path[GRAPH_MAX_NODES];
    int path_length;
    int relaxed_edges;
    GraphTraceStep *trace;
    int trace_count;
    int trace_capacity;
} DijkstraResult;

/* Initialize graph with num_nodes vertices */
DsaStatus graph_init(WeightedGraph *g, int num_nodes);

/* Add undirected weighted edge (requires weight >= 0) */
DsaStatus graph_add_edge(WeightedGraph *g, int u, int v, double weight);

/* Initialize and free DijkstraResult */
DsaStatus dijkstra_result_init(DijkstraResult *res);
void dijkstra_result_free(DijkstraResult *res);

/* Run Dijkstra's shortest path from src to dst */
DsaStatus graph_dijkstra(const WeightedGraph *g, int src, int dst, DijkstraResult *res);

#endif /* GRAPH_H */
