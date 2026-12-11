#include "dijkstra.h"
#include "graph.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_VERTICES 16

static void require(int condition, const char *message) {
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        exit(EXIT_FAILURE);
    }
}

static Graph *make_graph(int vertices, GraphKind kind) {
    Graph *graph = graph_create(vertices, kind);
    require(graph != NULL, "graph creation");
    return graph;
}

static void add_edge(Graph *graph, int from, int to, int weight) {
    require(graph_add_edge(graph, from, to, weight), "edge insertion");
}

static void check_distances(Graph *graph, int source, const long long *expected) {
    long long distance[MAX_VERTICES];
    int parent[MAX_VERTICES];
    int vertices = graph_vertex_count(graph);

    require(vertices <= MAX_VERTICES, "test graph size");
    require(dijkstra(graph, source, distance, parent), "dijkstra execution");
    for (int vertex = 0; vertex < vertices; vertex++) {
        if (distance[vertex] != expected[vertex]) {
            fprintf(stderr, "FAIL: source %d, vertex %d: got %lld, expected %lld\n",
                    source, vertex, distance[vertex], expected[vertex]);
            exit(EXIT_FAILURE);
        }
        if (vertex == source || distance[vertex] == LLONG_MAX) {
            require(parent[vertex] == -1, "source or unreachable parent");
        }
    }
}

static void test_known_path(GraphKind kind) {
    Graph *graph = make_graph(5, kind);
    long long expected[] = {0, 2, 1, 3, LLONG_MAX};
    long long distance[5];
    int parent[5];

    add_edge(graph, 0, 1, 10);
    add_edge(graph, 0, 2, 1);
    add_edge(graph, 2, 1, 1);
    add_edge(graph, 1, 3, 1);
    add_edge(graph, 2, 3, 8);
    check_distances(graph, 0, expected);
    require(dijkstra(graph, 0, distance, parent), "known path execution");
    require(parent[1] == 2 && parent[2] == 0 && parent[3] == 1,
            "known shortest path parents");
    graph_free(graph);
}

static void test_zero_and_wide_weights(GraphKind kind) {
    Graph *graph = make_graph(4, kind);
    long long expected[] = {(long long)INT_MAX + 7, INT_MAX, 0, 0};

    add_edge(graph, 0, 1, 7);
    add_edge(graph, 1, 2, INT_MAX);
    add_edge(graph, 2, 3, 0);
    check_distances(graph, 3, expected);
    graph_free(graph);
}

static void test_singleton(GraphKind kind) {
    Graph *graph = make_graph(1, kind);
    long long expected[] = {0};
    check_distances(graph, 0, expected);
    graph_free(graph);
}

static void test_grid(GraphKind kind) {
    Graph *graph = make_graph(9, kind);
    long long expected[] = {4, 3, 2, 3, 2, 1, 2, 1, 0};

    for (int row = 0; row < 3; row++) {
        for (int column = 0; column < 3; column++) {
            int vertex = row * 3 + column;
            if (column < 2) add_edge(graph, vertex, vertex + 1, 1);
            if (row < 2) add_edge(graph, vertex, vertex + 3, 1);
        }
    }
    check_distances(graph, 8, expected);
    graph_free(graph);
}

/* Fixed seed makes failures reproducible across runs and C libraries. */
static unsigned int random_state = 123456789u;
static unsigned int next_random(void) {
    random_state = random_state * 1664525u + 1013904223u;
    return random_state;
}

static void test_random_graphs(GraphKind kind) {
    for (int trial = 0; trial < 100; trial++) {
        int vertices = 2 + (int)(next_random() % 7);
        long long reference[MAX_VERTICES][MAX_VERTICES];
        Graph *graph = make_graph(vertices, kind);

        for (int i = 0; i < vertices; i++) {
            for (int j = 0; j < vertices; j++) {
                reference[i][j] = (i == j) ? 0 : LLONG_MAX;
            }
        }
        for (int i = 0; i < vertices; i++) {
            for (int j = i + 1; j < vertices; j++) {
                if (next_random() % 3 == 0) continue;
                int weight = (int)(next_random() % 21);
                add_edge(graph, i, j, weight);
                reference[i][j] = weight;
                reference[j][i] = weight;
            }
        }
        for (int via = 0; via < vertices; via++) {
            for (int from = 0; from < vertices; from++) {
                for (int to = 0; to < vertices; to++) {
                    if (reference[from][via] == LLONG_MAX ||
                        reference[via][to] == LLONG_MAX) continue;
                    long long candidate = reference[from][via] + reference[via][to];
                    if (candidate < reference[from][to]) reference[from][to] = candidate;
                }
            }
        }
        for (int source = 0; source < vertices; source++) {
            check_distances(graph, source, reference[source]);
        }
        graph_free(graph);
    }
}

int main(void) {
    GraphKind kinds[] = {GRAPH_MATRIX, GRAPH_LIST};
    for (size_t i = 0; i < sizeof(kinds) / sizeof(kinds[0]); i++) {
        test_known_path(kinds[i]);
        test_zero_and_wide_weights(kinds[i]);
        test_singleton(kinds[i]);
        test_grid(kinds[i]);
        test_random_graphs(kinds[i]);
    }
    puts("All graph and Dijkstra tests passed.");
    return EXIT_SUCCESS;
}
