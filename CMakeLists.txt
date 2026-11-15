cmake_minimum_required(VERSION 3.16)

project(tsp C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

set(TSP_SOURCES
    include/distance.c
    include/result.c
    include/thread.c
    include/utils.c
)

add_executable(tsp main.c ${TSP_SOURCES})
target_include_directories(tsp PRIVATE headers)
target_compile_options(tsp PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(tsp PRIVATE Threads::Threads m)

enable_testing()

function(add_tsp_test target source)
    add_executable(${target} ${source} ${TSP_SOURCES})
    target_include_directories(${target} PRIVATE headers)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(${target} PRIVATE Threads::Threads m)
    add_test(NAME ${target} COMMAND ${target})
endfunction()

add_tsp_test(tsp_test_distance tests/integration/distance.c)
add_tsp_test(tsp_test_result tests/integration/result.c)
add_tsp_test(tsp_test_thread tests/integration/thread.c)
add_tsp_test(tsp_test_utils tests/integration/utils.c)
