#include "graph.h"
#include <stdlib.h>
#include <stdio.h>
#include <float.h>
#include <stdarg.h>

static void graph_add_trace(DijkstraResult *res, const char *fmt, ...) {
    if (!res) return;
    if (res->trace_count >= res->trace_capacity) {
        int new_cap = res->trace_capacity == 0 ? 64 : res->trace_capacity * 2;
        GraphTraceStep *next = (GraphTraceStep *)realloc(res->trace, (size_t)new_cap * sizeof(GraphTraceStep));
        if (!next) return;
        res->trace = next;
        res->trace_capacity = new_cap;
    }
    va_list args;
    va_start(args, fmt);
    vsnprintf(res->trace[res->trace_count].message, DSA_MAX_TRACE, fmt, args);
    va_end(args);
    res->trace_count++;
}

DsaStatus graph_init(WeightedGraph *g, int num_nodes) {
    if (!g || num_nodes <= 0 || num_nodes > GRAPH_MAX_NODES) return DSA_ERR_INVALID_INPUT;
    g->num_nodes = num_nodes;
    for (int i = 0; i < GRAPH_MAX_NODES; i++) {
        g->names[i][0] = '\0';
        for (int j = 0; j < GRAPH_MAX_NODES; j++) {
            g->adj[i][j] = (i == j) ? 0.0 : -1.0;
        }
    }
    return DSA_OK;
}

DsaStatus graph_add_edge(WeightedGraph *g, int u, int v, double weight) {
    if (!g || u < 0 || v < 0 || u >= g->num_nodes || v >= g->num_nodes || weight < 0.0) {
        return DSA_ERR_INVALID_INPUT;
    }
    g->adj[u][v] = weight;
    g->adj[v][u] = weight;
    return DSA_OK;
}

DsaStatus dijkstra_result_init(DijkstraResult *res) {
    if (!res) return DSA_ERR_INVALID_INPUT;
    res->trace = (GraphTraceStep *)malloc(64 * sizeof(GraphTraceStep));
    if (!res->trace) return DSA_ERR_ALLOC;
    res->found = 0;
    res->total_distance = 0.0;
    res->path_length = 0;
    res->relaxed_edges = 0;
    res->trace_count = 0;
    res->trace_capacity = 64;
    return DSA_OK;
}

void dijkstra_result_free(DijkstraResult *res) {
    if (!res) return;
    free(res->trace);
    res->trace = NULL;
    res->trace_count = 0;
    res->trace_capacity = 0;
}

DsaStatus graph_dijkstra(const WeightedGraph *g, int src, int dst, DijkstraResult *res) {
    if (!g || !res || src < 0 || dst < 0 || src >= g->num_nodes || dst >= g->num_nodes) {
        return DSA_ERR_INVALID_INPUT;
    }

    int n = g->num_nodes;
    double dist[GRAPH_MAX_NODES];
    int visited[GRAPH_MAX_NODES];
    int prev[GRAPH_MAX_NODES];

    for (int i = 0; i < n; i++) {
        dist[i] = DBL_MAX;
        visited[i] = 0;
        prev[i] = -1;
    }

    dist[src] = 0.0;
    graph_add_trace(res, "INIT source=%s (dist=0.00 km), target=%s", g->names[src], g->names[dst]);

    for (int count = 0; count < n; count++) {
        int u = -1;
        double min_dist = DBL_MAX;
        for (int i = 0; i < n; i++) {
            if (!visited[i] && dist[i] < min_dist) {
                min_dist = dist[i];
                u = i;
            }
        }

        if (u == -1) break;
        visited[u] = 1;
        graph_add_trace(res, "VISIT node[%d] %s (dist=%.2f km)", u, g->names[u], dist[u]);

        if (u == dst) {
            graph_add_trace(res, "REACHED target %s -> shortest=%.2f km", g->names[dst], dist[dst]);
            break;
        }

        for (int v = 0; v < n; v++) {
            if (!visited[v] && g->adj[u][v] >= 0.0 && dist[u] < DBL_MAX) {
                double alt = dist[u] + g->adj[u][v];
                if (alt < dist[v]) {
                    dist[v] = alt;
                    prev[v] = u;
                    res->relaxed_edges++;
                    graph_add_trace(res, "RELAX edge (%s -> %s, w=%.2f) => dist[%s]=%.2f km",
                                    g->names[u], g->names[v], g->adj[u][v], g->names[v], alt);
                }
            }
        }
    }

    if (dist[dst] >= DBL_MAX) {
        res->found = 0;
        graph_add_trace(res, "UNREACHABLE target %s from %s", g->names[dst], g->names[src]);
        return DSA_ERR_NOT_FOUND;
    }

    /* Reconstruct path in reverse then flip */
    int rev[GRAPH_MAX_NODES];
    int len = 0;
    int curr = dst;
    while (curr != -1 && len < GRAPH_MAX_NODES) {
        rev[len++] = curr;
        curr = prev[curr];
    }
    res->path_length = len;
    for (int i = 0; i < len; i++) {
        res->path[i] = rev[len - 1 - i];
    }
    res->found = 1;
    res->total_distance = dist[dst];
    return DSA_OK;
}
