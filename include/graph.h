#ifndef CAMPUS_NAVIGATION_GRAPH_H
#define CAMPUS_NAVIGATION_GRAPH_H

#include <stdio.h>
#include <stdbool.h>
#include "status.h"
#define MAX_ADJ_GRAPH_VERTEX_COUNT 200

typedef int VertexKey;

typedef struct {
    size_t tail;
    size_t head;
    int weight;
} InputArcEdge;

typedef struct AdjArc{
    size_t head;
    int weight;
    struct AdjArc *next;
} AdjArc;

typedef struct {
    VertexKey key;
    AdjArc *first;
} AdjVertex;

typedef struct {
    size_t vertex_count;
    size_t edge_count;
    AdjVertex vertices[MAX_ADJ_GRAPH_VERTEX_COUNT];
} AdjGrpah;

typedef struct {
    size_t vertex;
    int distance;
} HeapEntry;

typedef struct {
    HeapEntry entries[MAX_ADJ_GRAPH_VERTEX_COUNT * MAX_ADJ_GRAPH_VERTEX_COUNT];
    size_t size;
} DijkstraHeap;

typedef struct {
    int distance[MAX_ADJ_GRAPH_VERTEX_COUNT];
    size_t parent[MAX_ADJ_GRAPH_VERTEX_COUNT];
    bool reacheable[MAX_ADJ_GRAPH_VERTEX_COUNT];
    size_t vertex_count;
    size_t source;
} ShortestPaths;

/* Creates a bidirectional graph using vertex IDs as indices.
 * Destroy an existing graph before creating another in the same object.
 */
NavStatus adj_graph_create(AdjGrpah *graph, const InputArcEdge *edges, size_t edge_count);
void adj_graph_destroy(AdjGrpah *graph);

NavStatus heap_push(DijkstraHeap *heap, HeapEntry entry);
NavStatus heap_pop(DijkstraHeap *heap, HeapEntry *out);
NavStatus adj_graph_dijsktra(AdjGrpah *graph, ShortestPaths *paths, size_t source);

#endif
