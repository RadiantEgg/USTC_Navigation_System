#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "campus_csv.h"
#include "route.h"
#include "route_json.h"

typedef struct {
    size_t vertices[MAX_ADJ_GRAPH_VERTEX_COUNT];
    int count;
    int distance_m;
} RouteResult;

static bool parse_vertex_id(const char *argument, size_t *id)
{
    char *end;
    errno = 0;
    long value = strtol(argument, &end, 10);
    if (end == argument || *end != '\0' || errno == ERANGE || value < 0 || value > INT_MAX) {
        return false;
    }
    *id = (size_t)value;
    return true;
}

static void print_path(const size_t *vertices, int count, int distance, const CampusVertexNames *names)
{
    printf("路径：");
    for (int i = 0; i < count; i++) {
        size_t id = vertices[i];
        if (i > 0) {
            printf(" -> ");
        }
        printf("%zu", id);
        if (names->by_id[id][0] != '\0') {
            printf("（%s）", names->by_id[id]);
        }
    }
    printf("\n总距离：%d 米\n", distance);
}

static NavStatus find_route(AdjGrpah *graph, size_t source, size_t target, RouteResult *result)
{
    if (source >= graph->vertex_count || graph->vertices[source].first == NULL ||
        target >= graph->vertex_count || graph->vertices[target].first == NULL) {
        return NAV_UNKNOWN_VERTEX;
    }
    if (source == target) {
        result->vertices[0] = source;
        result->count = 1;
        result->distance_m = 0;
        return NAV_OK;
    }

    ShortestPaths paths;
    NavStatus status = adj_graph_dijsktra(graph, &paths, source);
    if (status != NAV_OK) {
        return status;
    }

    status = shortest_path_to(&paths, source, target, &result->count, result->vertices);
    if (status != NAV_OK) {
        return status;
    }

    result->distance_m = paths.distance[target];
    return NAV_OK;
}

int main(int argc, char *argv[])
{
    bool json = argc > 1 && strcmp(argv[1], "--json") == 0;
    int first_id = json ? 2 : 1;
    size_t source;
    size_t target;
    if (argc != first_id + 2 || !parse_vertex_id(argv[first_id], &source) ||
        !parse_vertex_id(argv[first_id + 1], &target)) {
        if (json) {
            route_json_write_error(stdout, NAV_INVALID_ARGUMENT);
        } else {
            fprintf(stderr, "用法：%s [--json] 起点ID 终点ID\n", argv[0]);
        }
        return EXIT_FAILURE;
    }

    const char *road_path = "data/路段表.csv";
    CampusCsvData roads;
    NavStatus status = campus_csv_load(road_path, &roads);
    if (status != NAV_OK) {
        if (json) {
            route_json_write_error(stdout, status);
        } else {
            fprintf(stderr, "读取 %s 失败：%s\n", road_path, nav_status_message(status));
        }
        return EXIT_FAILURE;
    }

    AdjGrpah graph = {0};
    status = adj_graph_create(&graph, roads.edges, roads.edge_count);
    campus_csv_free(&roads);
    if (status != NAV_OK) {
        if (json) {
            route_json_write_error(stdout, status);
        } else {
            fprintf(stderr, "建图失败：%s\n", nav_status_message(status));
        }
        return EXIT_FAILURE;
    }

    CampusVertexNames names = {0};
    if (!json) {
        status = campus_csv_load_vertex_names("data/顶点表.csv", &names);
        if (status != NAV_OK) {
            fprintf(stderr, "读取顶点名称失败，将仅显示 ID：%s\n", nav_status_message(status));
        }
    }

    RouteResult route;
    status = find_route(&graph, source, target, &route);
    adj_graph_destroy(&graph);
    if (status != NAV_OK) {
        if (json) {
            route_json_write_error(stdout, status);
        } else {
            fprintf(stderr, "查询 %zu -> %zu 失败：%s\n", source, target, nav_status_message(status));
        }
        return EXIT_FAILURE;
    }
    if (json) {
        route_json_write_success(stdout, route.vertices, route.count, route.distance_m);
    } else {
        print_path(route.vertices, route.count, route.distance_m, &names);
    }
    return EXIT_SUCCESS;
}
