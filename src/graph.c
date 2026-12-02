#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include "graph.h"

static NavStatus adj_arc_push(AdjVertex *vertex, size_t head, int weight)
{
    AdjArc *arc = malloc(sizeof *arc);
    if (arc == NULL) {
        return NAV_OUT_OF_MEMORY;
    }

    arc->head = head;
    arc->weight = weight;
    arc->next = vertex->first;
    vertex->first = arc;
    return NAV_OK;
}

NavStatus adj_graph_create(AdjGrpah *graph, const InputArcEdge *edges, size_t edge_count)
{
    if (graph == NULL || (edges == NULL && edge_count > 0)) {
        return NAV_INVALID_ARGUMENT;
    }

    *graph = (AdjGrpah){0};
    for (size_t i = 0; i < edge_count; i++) {
        InputArcEdge edge = edges[i];
        if (edge.tail >= MAX_ADJ_GRAPH_VERTEX_COUNT || edge.head >= MAX_ADJ_GRAPH_VERTEX_COUNT ||
            edge.weight < 0) {
            adj_graph_destroy(graph);
            return NAV_INVALID_DATA;
        }

        size_t max_vertex = edge.tail > edge.head ? edge.tail : edge.head;
        if (max_vertex >= graph->vertex_count) {
            graph->vertex_count = max_vertex + 1;
        }

        AdjVertex *tail = &graph->vertices[edge.tail];
        AdjVertex *head = &graph->vertices[edge.head];
        tail->key = (VertexKey)edge.tail;
        head->key = (VertexKey)edge.head;

        NavStatus status = adj_arc_push(tail, edge.head, edge.weight);
        if (status == NAV_OK) {
            status = adj_arc_push(head, edge.tail, edge.weight);
        }
        if (status != NAV_OK) {
            adj_graph_destroy(graph);
            return status;
        }
    }
    graph->edge_count = edge_count;
    return NAV_OK;
}

void adj_graph_destroy(AdjGrpah *graph)
{
    if (graph == NULL) {
        return;
    }

    for (size_t i = 0; i < graph->vertex_count; i++) {
        AdjArc *current = graph->vertices[i].first;
        while (current != NULL) {
            AdjArc *next = current->next;
            free(current);
            current = next;
        }
        graph->vertices[i].first = NULL;
    }
    graph->vertex_count = 0;
    graph->edge_count = 0;
}

NavStatus heap_push(DijkstraHeap *heap, HeapEntry entry)
{
    if (heap == NULL) {
        return NAV_INVALID_ARGUMENT;
    }
    if (heap->size >= sizeof heap->entries / sizeof heap->entries[0]) {
        return NAV_OUT_OF_MEMORY;
    }

    size_t index = heap->size++;
    while (index > 0) {
        size_t parent = (index - 1) / 2;
        if (heap->entries[parent].distance <= entry.distance) {
            break;
        }
        heap->entries[index] = heap->entries[parent];
        index = parent;
    }
    heap->entries[index] = entry;
    return NAV_OK;
}

NavStatus heap_pop(DijkstraHeap *heap, HeapEntry *out)
{
    if (heap == NULL || out == NULL || heap->size == 0) {
        return NAV_INVALID_ARGUMENT;
    }

    if (heap->size == 1) {
        *out = heap->entries[--heap->size];
        return NAV_OK;
    }

    HeapEntry top = heap->entries[0];
    HeapEntry last = heap->entries[--heap->size];
    size_t index = 0;

    while (1) {
        size_t left = 2 * index + 1;
        if (left >= heap->size) {
            break;
        }
        size_t right = left + 1;
        size_t smaller = (left == heap->size - 1 || heap->entries[left].distance < heap->entries[right].distance) ? left : right;

        if (heap->entries[smaller].distance >= last.distance) {
            break;
        }
        heap->entries[index] = heap->entries[smaller];
        index = smaller;
    }
    heap->entries[index] = last;
    *out = top;
    return NAV_OK;
}

NavStatus adj_graph_dijsktra(AdjGrpah *graph, ShortestPaths *paths, size_t source)
{
    if (graph == NULL || paths == NULL) {
        return NAV_INVALID_ARGUMENT;
    }
    paths->vertex_count = 0;
    if (graph->vertex_count > MAX_ADJ_GRAPH_VERTEX_COUNT || source >= graph->vertex_count) {
        return NAV_INVALID_ARGUMENT;
    }

    for (size_t vertex = 0; vertex < graph->vertex_count; vertex++) {
        paths->reacheable[vertex] = false;
    }

    paths->distance[source] = 0;
    paths->parent[source] = source;
    paths->reacheable[source] = true;

    DijkstraHeap heap = {0};
    NavStatus status = heap_push(&heap, (HeapEntry){source, 0});
    if (status != NAV_OK) {
        return status;
    }

    while (heap.size > 0) {
        HeapEntry nearest;
        status = heap_pop(&heap, &nearest);
        if (status != NAV_OK) {
            return status;
        }

        if (nearest.distance > paths->distance[nearest.vertex]) {
            continue;
        }

        for (const AdjArc *arc = graph->vertices[nearest.vertex].first; arc != NULL; arc = arc->next) {
            if (arc->head >= graph->vertex_count || arc->weight < 0 ||
                arc->weight > INT_MAX - nearest.distance) {
                return NAV_INVALID_DATA;
            }
            int candidate = nearest.distance + arc->weight;
            if (paths->reacheable[arc->head] && paths->distance[arc->head] <= candidate) {
                continue;
            }
            paths->distance[arc->head] = candidate;
            paths->parent[arc->head] = nearest.vertex;
            paths->reacheable[arc->head] = true;

            status = heap_push(&heap, (HeapEntry){arc->head, candidate});
            if (status != NAV_OK) {
                return status;
            }
        }
    }

    paths->source = source;
    paths->vertex_count = graph->vertex_count;
    return NAV_OK;
}
