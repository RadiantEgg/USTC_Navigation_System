#ifndef CAMPUS_NAVIGATION_CAMPUS_CSV_H
#define CAMPUS_NAVIGATION_CAMPUS_CSV_H

#include "graph.h"

typedef struct {
    InputArcEdge *edges;
    size_t edge_count;
} CampusCsvData;

NavStatus campus_csv_load(const char *road_path, CampusCsvData *out);
void campus_csv_free(CampusCsvData *data);

#endif
