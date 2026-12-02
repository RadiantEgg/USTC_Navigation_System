#include <stdio.h>
#include "route.h"

NavStatus shortest_path_to(const ShortestPaths *paths, size_t source, size_t target, int *count, size_t *path_vertices)
{
    if (paths == NULL || count == NULL || path_vertices == NULL) {
        return NAV_INVALID_ARGUMENT;
    }
    if (paths->vertex_count > MAX_ADJ_GRAPH_VERTEX_COUNT ||
        source >= paths->vertex_count || target >= paths->vertex_count ||
        source != paths->source || source == target) {
        return NAV_INVALID_ARGUMENT;
    }

    if (!paths->reacheable[target]) {
        return NAV_NO_ROUTE;
    }

    *count = 0;
    size_t cursor = target;
    while (cursor != source) {
        path_vertices[(*count)++] = cursor;
        cursor = paths->parent[cursor];
    }
    path_vertices[(*count)++] = cursor;

    for (size_t left = 0, right = *count; left + 1 < right; left++) {
        right--;
        size_t tmp = path_vertices[left];
        path_vertices[left] = path_vertices[right];
        path_vertices[right] = tmp;
    }
    return NAV_OK;
}
