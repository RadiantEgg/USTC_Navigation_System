#ifndef CAMPUS_NAVIGATION_ROUTE_H
#define CAMPUS_NAVIGATION_ROUTE_H

#include "status.h"
#include "graph.h"

/* path_vertices must have room for paths->vertex_count entries. */
NavStatus shortest_path_to(const ShortestPaths *paths, size_t source, size_t target, int *count, size_t *path_vertices);

#endif
