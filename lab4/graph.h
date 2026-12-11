#ifndef GRAPH_H
#define GRAPH_H

#include <stddef.h>

typedef struct Graph Graph;
typedef enum { GRAPH_MATRIX, GRAPH_LIST } GraphKind;

typedef struct {
    int vertex;
    int cursor;
} GraphIterator;

Graph *graph_create(int vertices, GraphKind kind);
int graph_add_edge(Graph *graph, int u, int v, int weight);
void graph_free(Graph *graph);
size_t graph_bytes(const Graph *graph);
int graph_vertex_count(const Graph *graph);
GraphIterator graph_neighbors(const Graph *graph, int vertex);
int graph_next_neighbor(const Graph *graph, GraphIterator *iterator,
                        int *vertex, int *weight);

#endif
