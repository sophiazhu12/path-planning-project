cmake_minimum_required(VERSION 3.16)
project(grid_path_planning_bench LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 默认开启基础编译警告
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra)
endif()

# 单图调试/演示入口（同学 A）
# 等同学 B / C 实现 dijkstra.cpp 和 astar.cpp 后，取消对应注释并同步修改 src/main.cpp
add_executable(path_planning_main
    src/main.cpp
    src/bfs.cpp
    # src/dijkstra.cpp
    # src/astar.cpp
)
target_include_directories(path_planning_main PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

# 批量基准实验入口（等同学 B / C 实现对应源文件后取消注释）
# add_executable(benchmark
#     src/benchmark.cpp
#     src/bfs.cpp
#     src/dijkstra.cpp
#     src/astar.cpp
#     src/path_validator.cpp
# )
# target_include_directories(benchmark PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

# 正确性测试（等同学 B / C 实现对应源文件后取消注释）
# enable_testing()
# add_executable(test_algorithms
#     tests/test_algorithms.cpp
#     src/bfs.cpp
#     src/dijkstra.cpp
#     src/astar.cpp
#     src/path_validator.cpp
# )
# target_include_directories(test_algorithms PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
# add_test(NAME test_algorithms COMMAND test_algorithms)
