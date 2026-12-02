cmake_minimum_required(VERSION 3.16)

project(CampusNavigation LANGUAGES C)

add_executable(campus-nav
    src/main.c
    src/campus_csv.c
    src/graph.c
    src/route.c
    src/route_json.c
    src/status.c
)

target_include_directories(campus-nav PRIVATE include)

set_target_properties(campus-nav PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
