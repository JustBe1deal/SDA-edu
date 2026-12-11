#include "graph.h"

#include <limits.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct {
    int vertex;
    int weight;
    int next;
} Edge;

struct Graph {
    int vertices;
    GraphKind kind;
    int *matrix;
    int *heads;
    Edge *edges;
    int edge_count;
    int edge_capacity;
};

Graph *graph_create(int vertices, GraphKind kind)
{
    if (vertices <= 0 || (kind != GRAPH_MATRIX && kind != GRAPH_LIST)) {
        return NULL;
    }
    Graph *graph = calloc(1, sizeof(*graph));
    if (graph == NULL) return NULL;
    graph->vertices = vertices;
    graph->kind = kind;
    if (kind == GRAPH_MATRIX) {
        size_t n = (size_t) vertices;
        if (n > SIZE_MAX / n || n * n > SIZE_MAX / sizeof(int)) {
            free(graph);
            return NULL;
        }
        graph->matrix = malloc(n * n * sizeof(int));
        if (graph->matrix == NULL) {
            free(graph);
            return NULL;
        }
        for (size_t i = 0; i < n * n; ++i) graph->matrix[i] = -1;
    } else {
        if ((size_t) vertices > SIZE_MAX / sizeof(int)) {
            free(graph);
            return NULL;
        }
        graph->heads = malloc((size_t) vertices * sizeof(int));
        if (graph->heads == NULL) {
            free(graph);
            return NULL;
        }
        for (int i = 0; i < vertices; ++i) graph->heads[i] = -1;
    }
    return graph;
}

int graph_add_edge(Graph *graph, int u, int v, int weight)
{
    if (graph == NULL || u < 0 || v < 0 || u >= graph->vertices ||
        v >= graph->vertices || u == v || weight < 0) return 0;
    if (graph->kind == GRAPH_MATRIX) {
        size_t n = (size_t) graph->vertices;
        graph->matrix[(size_t) u * n + (size_t) v] = weight;
        graph->matrix[(size_t) v * n + (size_t) u] = weight;
        return 1;
    }
    if (graph->edge_count > INT_MAX - 2) return 0;
    if (graph->edge_count + 2 > graph->edge_capacity) {
        int capacity = graph->edge_capacity;
        if (capacity == 0) capacity = 16;
        else if (capacity > INT_MAX / 2) capacity = INT_MAX;
        else capacity *= 2;
        if ((size_t) capacity > SIZE_MAX / sizeof(Edge)) return 0;
        Edge *edges = realloc(graph->edges, (size_t) capacity * sizeof(Edge));
        if (edges == NULL) return 0;
        graph->edges = edges;
        graph->edge_capacity = capacity;
    }
    int index = graph->edge_count;
    graph->edges[index] = (Edge) {v, weight, graph->heads[u]};
    graph->heads[u] = index;
    graph->edges[index + 1] = (Edge) {u, weight, graph->heads[v]};
    graph->heads[v] = index + 1;
    graph->edge_count += 2;
    return 1;
}

void graph_free(Graph *graph)
{
    if (graph == NULL) return;
    free(graph->matrix);
    free(graph->heads);
    free(graph->edges);
    free(graph);
}

size_t graph_bytes(const Graph *graph)
{
    if (graph == NULL) return 0;
    if (graph->kind == GRAPH_MATRIX) {
        size_t n = (size_t) graph->vertices;
        return sizeof(*graph) + n * n * sizeof(int);
    }
    return sizeof(*graph) + (size_t) graph->vertices * sizeof(int) +
           (size_t) graph->edge_capacity * sizeof(Edge);
}

int graph_vertex_count(const Graph *graph)
{
    return graph == NULL ? 0 : graph->vertices;
}

GraphIterator graph_neighbors(const Graph *graph, int vertex)
{
    GraphIterator iterator = {vertex, -1};
    if (graph == NULL || vertex < 0 || vertex >= graph->vertices) return iterator;
    iterator.cursor = graph->kind == GRAPH_MATRIX ? 0 : graph->heads[vertex];
    return iterator;
}

int graph_next_neighbor(const Graph *graph, GraphIterator *iterator,
                        int *vertex, int *weight)
{
    if (graph == NULL || iterator == NULL || vertex == NULL || weight == NULL ||
        iterator->vertex < 0 || iterator->vertex >= graph->vertices ||
        iterator->cursor < 0) return 0;
    if (graph->kind == GRAPH_LIST) {
        int index = iterator->cursor;
        if (index >= graph->edge_count) return 0;
        *vertex = graph->edges[index].vertex;
        *weight = graph->edges[index].weight;
        iterator->cursor = graph->edges[index].next;
        return 1;
    }
    while (iterator->cursor < graph->vertices) {
        int next = iterator->cursor++;
        int value = graph->matrix[(size_t) iterator->vertex *
                                  (size_t) graph->vertices + (size_t) next];
        if (value >= 0) {
            *vertex = next;
            *weight = value;
            return 1;
        }
    }
    return 0;
}
