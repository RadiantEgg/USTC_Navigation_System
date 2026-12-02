#include "route_json.h"

void route_json_write_success(FILE *output, const size_t *vertices, int count, int distance_m)
{
    fputs("{\"path\":[", output);
    for (int i = 0; i < count; i++) {
        if (i > 0) {
            fputc(',', output);
        }
        fprintf(output, "%zu", vertices[i]);
    }
    fprintf(output, "],\"distance_m\":%d}\n", distance_m);
}

void route_json_write_error(FILE *output, NavStatus status)
{
    struct Error {
        const char *code;
        const char *message;
    };
    /* These fixed JSON string values contain no quotes, backslashes, or control characters. */
    static const struct Error errors[] = {
        [NAV_INVALID_ARGUMENT] = {"invalid_argument", "请提供有效的起点和终点 ID。"},
        [NAV_OUT_OF_MEMORY] = {"out_of_memory", "算路程序内存不足。"},
        [NAV_IO_ERROR] = {"io_error", "无法读取路段数据。"},
        [NAV_INVALID_DATA] = {"invalid_data", "路段数据或算路结果有误。"},
        [NAV_UNKNOWN_VERTEX] = {"unknown_vertex", "起点或终点不存在，或尚未接入路网。"},
        [NAV_NO_ROUTE] = {"no_route", "起点和终点之间没有可走的路线。"},
    };
    const struct Error fallback = {"internal_error", "算路程序出现未知错误。"};
    size_t index = (size_t)status;
    const struct Error *error = &fallback;
    if (index < sizeof errors / sizeof errors[0] && errors[index].code != NULL) {
        error = &errors[index];
    }
    fprintf(output, "{\"error\":\"%s\",\"message\":\"%s\"}\n", error->code, error->message);
}
