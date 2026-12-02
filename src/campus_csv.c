#include "campus_csv.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static NavStatus load_roads(FILE *file, CampusCsvData *data)
{
    size_t capacity = 0;
    char row[128];
    while (fgets(row, sizeof row, file) != NULL) {
        const char *values = row;
        if (data->edge_count == 0 && strncmp(values, "\xEF\xBB\xBF", 3) == 0) {
            values += 3;
        }

        int tail_id;
        int head_id;
        int weight;
        char extra;
        if (sscanf(values, "%d,%d,%d %c", &tail_id, &head_id, &weight, &extra) != 3 ||
            tail_id < 0 || head_id < 0 || weight < 0) {
            return NAV_INVALID_DATA;
        }

        if (data->edge_count == capacity) {
            if (capacity > SIZE_MAX / sizeof *data->edges / 2) {
                return NAV_OUT_OF_MEMORY;
            }
            size_t new_capacity = capacity == 0 ? 32 : capacity * 2;
            InputArcEdge *edges = realloc(data->edges, new_capacity * sizeof *edges);
            if (edges == NULL) {
                return NAV_OUT_OF_MEMORY;
            }
            data->edges = edges;
            capacity = new_capacity;
        }
        data->edges[data->edge_count++] = (InputArcEdge){
            .tail = (size_t)tail_id,
            .head = (size_t)head_id,
            .weight = weight,
        };
    }
    return ferror(file) ? NAV_IO_ERROR : NAV_OK;
}

NavStatus campus_csv_load(const char *road_path, CampusCsvData *out)
{
    if (road_path == NULL || out == NULL) {
        return NAV_INVALID_ARGUMENT;
    }

    FILE *roads = fopen(road_path, "rb");
    if (roads == NULL) {
        return NAV_IO_ERROR;
    }
    CampusCsvData data = {0};
    NavStatus status = load_roads(roads, &data);
    fclose(roads);
    if (status != NAV_OK) {
        campus_csv_free(&data);
        return status;
    }

    *out = data;
    return NAV_OK;
}

void campus_csv_free(CampusCsvData *data)
{
    if (data != NULL) {
        free(data->edges);
        *data = (CampusCsvData){0};
    }
}

static NavStatus load_vertex_names(FILE *file, CampusVertexNames *names)
{
    char row[256];
    if (fgets(row, sizeof row, file) == NULL) {
        return ferror(file) ? NAV_IO_ERROR : NAV_INVALID_DATA;
    }
    const char *header = row;
    if (strncmp(header, "\xEF\xBB\xBF", 3) == 0) {
        header += 3;
    }
    const char expected[] = "ID,校区,类型,名称,";
    if (strncmp(header, expected, sizeof expected - 1) != 0) {
        return NAV_INVALID_DATA;
    }

    while (fgets(row, sizeof row, file) != NULL) {
        char *id_end;
        long id = strtol(row, &id_end, 10);
        if (id_end == row || *id_end != ',' || id < 0 || id >= MAX_ADJ_GRAPH_VERTEX_COUNT) {
            return NAV_INVALID_DATA;
        }

        const char *campus_end = strchr(id_end + 1, ',');
        const char *type_end = campus_end == NULL ? NULL : strchr(campus_end + 1, ',');
        const char *name_end = type_end == NULL ? NULL : strchr(type_end + 1, ',');
        if (name_end == NULL) {
            return NAV_INVALID_DATA;
        }
        const char *name = type_end + 1;
        size_t length = (size_t)(name_end - name);
        if (length >= sizeof names->by_id[id]) {
            return NAV_INVALID_DATA;
        }
        memcpy(names->by_id[id], name, length);
        names->by_id[id][length] = '\0';
    }
    return ferror(file) ? NAV_IO_ERROR : NAV_OK;
}

NavStatus campus_csv_load_vertex_names(const char *vertex_path, CampusVertexNames *out)
{
    if (vertex_path == NULL || out == NULL) {
        return NAV_INVALID_ARGUMENT;
    }
    FILE *file = fopen(vertex_path, "rb");
    if (file == NULL) {
        return NAV_IO_ERROR;
    }

    CampusVertexNames names = {0};
    NavStatus status = load_vertex_names(file, &names);
    fclose(file);
    if (status == NAV_OK) {
        *out = names;
    }
    return status;
}
