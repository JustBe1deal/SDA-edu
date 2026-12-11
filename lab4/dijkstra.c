#include "dijkstra.h"

#include <limits.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct {
    int *vertices;
    int *positions;
    int size;
    long long *distance;
} MinHeap;

static void swap_vertices(MinHeap *heap, int a, int b)
{
    int first = heap->vertices[a];
    int second = heap->vertices[b];
    heap->vertices[a] = second;
    heap->vertices[b] = first;
    heap->positions[first] = b;
    heap->positions[second] = a;
}

static void sift_up(MinHeap *heap, int index)
{
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (heap->distance[heap->vertices[parent]] <=
            heap->distance[heap->vertices[index]]) break;
        swap_vertices(heap, parent, index);
        index = parent;
    }
}

static int extract_min(MinHeap *heap)
{
    int result = heap->vertices[0];
    --heap->size;
    heap->positions[result] = -2;
    if (heap->size == 0) return result;
    heap->vertices[0] = heap->vertices[heap->size];
    heap->positions[heap->vertices[0]] = 0;
    int index = 0;
    while (index < heap->size / 2) {
        int left = index * 2 + 1;
        int right = left + 1;
        int smallest = left;
        if (right < heap->size && heap->distance[heap->vertices[right]] <
                                  heap->distance[heap->vertices[left]]) {
            smallest = right;
        }
        if (heap->distance[heap->vertices[index]] <=
            heap->distance[heap->vertices[smallest]]) break;
        swap_vertices(heap, index, smallest);
        index = smallest;
    }
    return result;
}

int dijkstra(const Graph *graph, int source, long long *distance, int *parent)
{
    int count = graph_vertex_count(graph);
    if (source < 0 || source >= count || distance == NULL || parent == NULL ||
        (size_t) count > SIZE_MAX / sizeof(int)) return 0;
    MinHeap heap = {0};
    heap.vertices = malloc((size_t) count * sizeof(int));
    heap.positions = malloc((size_t) count * sizeof(int));
    heap.distance = distance;
    if (heap.vertices == NULL || heap.positions == NULL) {
        free(heap.vertices);
        free(heap.positions);
        return 0;
    }
    for (int i = 0; i < count; ++i) {
        distance[i] = LLONG_MAX;
        parent[i] = -1;
        heap.positions[i] = -1;
    }
    distance[source] = 0;
    heap.vertices[0] = source;
    heap.positions[source] = 0;
    heap.size = 1;
    while (heap.size > 0) {
        int current = extract_min(&heap);
        GraphIterator iterator = graph_neighbors(graph, current);
        int next, weight;
        while (graph_next_neighbor(graph, &iterator, &next, &weight)) {
            if (heap.positions[next] == -2 ||
                distance[current] > LLONG_MAX - weight) continue;
            long long candidate = distance[current] + weight;
            if (candidate >= distance[next]) continue;
            distance[next] = candidate;
            parent[next] = current;
            if (heap.positions[next] == -1) {
                heap.positions[next] = heap.size;
                heap.vertices[heap.size++] = next;
            }
            sift_up(&heap, heap.positions[next]);
        }
    }
    free(heap.vertices);
    free(heap.positions);
    return 1;
}
