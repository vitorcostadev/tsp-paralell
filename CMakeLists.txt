cmake_minimum_required(VERSION 3.16)

project(tsp C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

find_package(Threads REQUIRED)

set(TSP_SOURCES
    src/distance.c
    src/result.c
    src/thread.c
    src/utils.c
)

add_executable(tsp main.c ${TSP_SOURCES})
target_include_directories(tsp PRIVATE include)
target_compile_options(tsp PRIVATE -Wall -Wextra -Wpedantic -O3)
target_link_libraries(tsp PRIVATE Threads::Threads m)

enable_testing()

function(add_tsp_test target source)
    add_executable(${target} ${source} ${TSP_SOURCES})
    target_include_directories(${target} PRIVATE include)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -O3 -UNDEBUG)
    target_link_libraries(${target} PRIVATE Threads::Threads m)
    add_test(NAME ${target} COMMAND ${target})
endfunction()

add_tsp_test(tsp_test_distance tests/integration/distance.c)
add_tsp_test(tsp_test_result tests/integration/result.c)
add_tsp_test(tsp_test_thread tests/integration/thread.c)
add_tsp_test(tsp_test_utils tests/integration/utils.c)
