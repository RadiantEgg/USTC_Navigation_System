#ifndef CAMPUS_NAVIGATION_ROUTE_JSON_H
#define CAMPUS_NAVIGATION_ROUTE_JSON_H

#include <stdio.h>

#include "status.h"

void route_json_write_success(FILE *output, const size_t *vertices, int count, int distance_m);
void route_json_write_error(FILE *output, NavStatus status);

#endif
