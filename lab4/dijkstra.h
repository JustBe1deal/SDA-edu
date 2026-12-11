#ifndef DIJKSTRA_H
#define DIJKSTRA_H

#include "graph.h"

/* Unreachable vertices receive LLONG_MAX and parent -1. */
int dijkstra(const Graph *graph, int source, long long *distance, int *parent);

#endif
