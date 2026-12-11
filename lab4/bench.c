#include "graph.h"
#include "dijkstra.h"

#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define VERTICES 900
#define GRID_SIDE 30
#define SEED UINT32_C(123456789)

typedef struct {
    int from;
    int to;
    int weight;
} Edge;

typedef struct {
    const char *name;
    int complete;
    int random_weights;
} GraphCase;

static uint32_t next_random(uint32_t *state)
{
    *state = *state * UINT32_C(1664525) + UINT32_C(1013904223);
    return *state;
}

static int make_edges(const GraphCase *test, Edge *edges)
{
    uint32_t state = SEED;
    int count = 0;
    int u;
    int v;

    for (u = 0; u < VERTICES; ++u) {
        for (v = u + 1; v < VERTICES; ++v) {
            int horizontal = v == u + 1 && u / GRID_SIDE == v / GRID_SIDE;
            int vertical = v == u + GRID_SIDE;
            if (!test->complete && !horizontal && !vertical) {
                continue;
            }
            edges[count].from = u;
            edges[count].to = v;
            edges[count].weight = test->random_weights
                ? 20 + (int)(next_random(&state) % 81) : 1;
            ++count;
        }
    }
    return count;
}

static Graph *build_graph(GraphKind kind, const Edge *edges, int edge_count)
{
    Graph *graph = graph_create(VERTICES, kind);
    int i;
    if (graph == NULL) {
        return NULL;
    }
    for (i = 0; i < edge_count; ++i) {
        if (!graph_add_edge(graph, edges[i].from, edges[i].to, edges[i].weight)) {
            graph_free(graph);
            return NULL;
        }
    }
    return graph;
}

static int measure(const Graph *graph, long long *distance, int *parent,
                   double *seconds, int *runs)
{
    clock_t start = clock();
    clock_t elapsed;
    int count = 0;
    if (start == (clock_t)-1) {
        return 0;
    }
    do {
        if (!dijkstra(graph, 0, distance, parent)) {
            return 0;
        }
        ++count;
        elapsed = clock() - start;
    } while ((double)elapsed / CLOCKS_PER_SEC < 0.2 && count < 10000);
    *runs = count;
    *seconds = (double)elapsed / CLOCKS_PER_SEC / count;
    return 1;
}

static int write_edges(const char *name, const Edge *edges, int count)
{
    char filename[128];
    FILE *file;
    int i;
    snprintf(filename, sizeof(filename), "%s_edges.csv", name);
    file = fopen(filename, "w");
    if (file == NULL) return 0;
    fprintf(file, "from,to,weight\n");
    for (i = 0; i < count; ++i) {
        fprintf(file, "%d,%d,%d\n", edges[i].from + 1, edges[i].to + 1, edges[i].weight);
    }
    return fclose(file) == 0;
}

static int write_paths(const char *name, const long long *distance, const int *parent,
                       int report)
{
    char filename[128];
    FILE *file = stdout;
    int vertex;
    if (report) {
        snprintf(filename, sizeof(filename), "%s_paths.csv", name);
        file = fopen(filename, "w");
        if (file == NULL) return 0;
        fprintf(file, "vertex,distance,path\n");
    } else {
        printf("\n%s: shortest paths from vertex 1\n", name);
    }
    for (vertex = 0; vertex < VERTICES; ++vertex) {
        int path[VERTICES];
        int length = 0;
        int current = vertex;
        if (distance[vertex] == LLONG_MAX) {
            if (report) fprintf(file, "%d,unreachable,\n", vertex + 1);
            else fprintf(file, "%d: unreachable\n", vertex + 1);
            continue;
        }
        while (current != -1 && length < VERTICES) {
            path[length++] = current;
            current = parent[current];
        }
        if (current != -1 || length == 0 || path[length - 1] != 0) {
            if (report) fclose(file);
            return 0;
        }
        if (report) fprintf(file, "%d,%lld,", vertex + 1, distance[vertex]);
        else fprintf(file, "%d: distance %lld, path ", vertex + 1, distance[vertex]);
        while (length > 0) {
            fprintf(file, "%d", path[--length] + 1);
            if (length > 0) fprintf(file, "->");
        }
        fputc('\n', file);
    }
    return !report || fclose(file) == 0;
}

int main(int argc, char **argv)
{
    const GraphCase cases[] = {
        {"complete", 1, 1}, {"grid_unit", 0, 0}, {"grid_random", 0, 1}
    };
    const char *kind_names[] = {"matrix", "list"};
    Edge *edges;
    FILE *summary = stdout;
    int report = 0;
    size_t c;
    if (argc == 2 && strcmp(argv[1], "--report") == 0) report = 1;
    else if (argc != 1) {
        fprintf(stderr, "Usage: %s [--report]\n", argv[0]);
        return 1;
    }
    edges = malloc((size_t)VERTICES * (VERTICES - 1) / 2 * sizeof(*edges));
    if (edges == NULL) {
        fprintf(stderr, "Cannot allocate edges\n");
        return 1;
    }
    if (report) {
        summary = fopen("summary.csv", "w");
        if (summary == NULL) {
            fprintf(stderr, "Cannot open summary.csv\n");
            free(edges);
            return 1;
        }
    }
    fprintf(summary, "graph,representation,vertices,edges,bytes,seconds_per_run,runs\n");
    for (c = 0; c < sizeof(cases) / sizeof(cases[0]); ++c) {
        long long distances[2][VERTICES];
        int parents[2][VERTICES];
        size_t bytes[2];
        double seconds[2];
        int runs[2];
        int edge_count = make_edges(&cases[c], edges);
        int k;
        for (k = 0; k < 2; ++k) {
            Graph *graph = build_graph((GraphKind)k, edges, edge_count);
            if (graph == NULL) {
                fprintf(stderr, "Cannot build %s %s graph\n", cases[c].name, kind_names[k]);
                goto fail;
            }
            bytes[k] = graph_bytes(graph);
            if (!measure(graph, distances[k], parents[k], &seconds[k], &runs[k])) {
                fprintf(stderr, "Dijkstra or timing failed\n");
                graph_free(graph);
                goto fail;
            }
            graph_free(graph);
        }
        for (k = 0; k < VERTICES; ++k) {
            if (distances[0][k] != distances[1][k]) {
                fprintf(stderr, "Distance mismatch in %s at vertex %d\n", cases[c].name, k + 1);
                goto fail;
            }
        }
        if ((report && !write_edges(cases[c].name, edges, edge_count)) ||
            !write_paths(cases[c].name, distances[0], parents[0], report)) {
            fprintf(stderr, "Cannot write results for %s\n", cases[c].name);
            goto fail;
        }
        for (k = 0; k < 2; ++k) {
            fprintf(summary, "%s,%s,%d,%d,%zu,%.9f,%d\n", cases[c].name,
                    kind_names[k], VERTICES, edge_count, bytes[k], seconds[k], runs[k]);
        }
    }
    free(edges);
    if (report && fclose(summary) != 0) {
        fprintf(stderr, "Cannot finish summary.csv\n");
        return 1;
    }
    return 0;
fail:
    free(edges);
    if (report) fclose(summary);
    return 1;
}
