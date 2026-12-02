#ifndef CAMPUS_NAVIGATION_CAMPUS_CSV_H
#define CAMPUS_NAVIGATION_CAMPUS_CSV_H

#include "graph.h"

typedef struct {
    InputArcEdge *edges;
    size_t edge_count;
} CampusCsvData;

typedef struct {
    char by_id[MAX_ADJ_GRAPH_VERTEX_COUNT][64];
} CampusVertexNames;

NavStatus campus_csv_load(const char *road_path, CampusCsvData *out);
void campus_csv_free(CampusCsvData *data);
NavStatus campus_csv_load_vertex_names(const char *vertex_path, CampusVertexNames *out);

#endif
