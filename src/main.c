#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#include "campus_csv.h"
#include "route.h"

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

static NavStatus print_route(AdjGrpah *graph, size_t source, size_t target, const CampusVertexNames *names)
{
    if (source >= graph->vertex_count || graph->vertices[source].first == NULL ||
        target >= graph->vertex_count || graph->vertices[target].first == NULL) {
        return NAV_UNKNOWN_VERTEX;
    }
    if (source == target) {
        print_path(&source, 1, 0, names);
        return NAV_OK;
    }

    ShortestPaths paths;
    NavStatus status = adj_graph_dijsktra(graph, &paths, source);
    if (status != NAV_OK) {
        return status;
    }

    int count;
    size_t vertices[MAX_ADJ_GRAPH_VERTEX_COUNT];
    status = shortest_path_to(&paths, source, target, &count, vertices);
    if (status != NAV_OK) {
        return status;
    }

    print_path(vertices, count, paths.distance[target], names);
    return NAV_OK;
}

int main(int argc, char *argv[])
{
    size_t source;
    size_t target;
    if (argc != 3 || !parse_vertex_id(argv[1], &source) || !parse_vertex_id(argv[2], &target)) {
        fprintf(stderr, "用法：%s 起点ID 终点ID\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *road_path = "data/路段表.csv";
    CampusCsvData roads;
    NavStatus status = campus_csv_load(road_path, &roads);
    if (status != NAV_OK) {
        fprintf(stderr, "读取 %s 失败：%s\n", road_path, nav_status_message(status));
        return EXIT_FAILURE;
    }

    AdjGrpah graph = {0};
    status = adj_graph_create(&graph, roads.edges, roads.edge_count);
    campus_csv_free(&roads);
    if (status != NAV_OK) {
        fprintf(stderr, "建图失败：%s\n", nav_status_message(status));
        return EXIT_FAILURE;
    }

    CampusVertexNames names = {0};
    status = campus_csv_load_vertex_names("data/顶点表.csv", &names);
    if (status != NAV_OK) {
        fprintf(stderr, "读取顶点名称失败，将仅显示 ID：%s\n", nav_status_message(status));
    }

    status = print_route(&graph, source, target, &names);
    adj_graph_destroy(&graph);
    if (status != NAV_OK) {
        fprintf(stderr, "查询 %zu -> %zu 失败：%s\n", source, target, nav_status_message(status));
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
