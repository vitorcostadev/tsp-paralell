#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "../../headers/utils.h"

#define CITY_COUNT 3
#define EPSILON 0.000001

static CityData *create_sample_data(void)
{
    CityData *data = create();
    assert(data != NULL);

    Coordinate coordinates[CITY_COUNT] = {
        {0.0f, 0.0f},
        {3.0f, 4.0f},
        {6.0f, 4.0f}
    };

    for (size_t city = 0; city < CITY_COUNT; city++) {
        assert(add(data, &coordinates[city]));
    }
    assert(generateEuclidianDistances(data));
    return data;
}

static void test_time_and_metrics(void)
{
    struct timespec start = {.tv_sec = 10, .tv_nsec = 250000000};
    struct timespec end = {.tv_sec = 12, .tv_nsec = 750000000};

    assert(fabs(get_elapsed_time(start, end) - 2.5) < EPSILON);
    assert(fabs(calculate_speedup(12.0, 3.0) - 4.0) < EPSILON);
    assert(fabs(calculate_efficiency(4.0, 2) - 2.0) < EPSILON);

    assert(calculate_speedup(0.0, 3.0) == 0.0);
    assert(calculate_speedup(3.0, 0.0) == 0.0);
    assert(calculate_speedup(NAN, 1.0) == 0.0);
    assert(calculate_efficiency(4.0, 0) == 0.0);
    assert(calculate_efficiency(-1.0, 2) == 0.0);
    assert(calculate_efficiency(INFINITY, 2) == 0.0);
    printf("[PASS] time and metrics\n");
}

static void test_console_output(void)
{
    CityData *data = create_sample_data();
    int route[CITY_COUNT] = {0, 1, 2};

    print_matrix(data, CITY_COUNT);
    print_matrix(NULL, CITY_COUNT);
    print_result("Integration test", 10.0, route, 0.25, CITY_COUNT);
    print_result(NULL, 10.0, route, 0.25, CITY_COUNT);
    print_result("Integration test", 10.0, NULL, 0.25, CITY_COUNT);

    destroy(data);
    printf("[PASS] console output\n");
}

static void assert_first_line(const char *filename, const char *expected)
{
    FILE *file = fopen(filename, "r");
    char line[128];

    assert(file != NULL);
    assert(fgets(line, sizeof(line), file) != NULL);
    assert(strcmp(line, expected) == 0);
    assert(fclose(file) == 0);
}

static void test_csv_exports(void)
{
    const char *route_filename = "/tmp/tsp-integration-route.csv";
    CityData *data = create_sample_data();
    int route[CITY_COUNT] = {0, 2, 1};

    export_route(route, route_filename, CITY_COUNT);
    assert_first_line(route_filename, "order,city\n");
    export_route(NULL, route_filename, CITY_COUNT);
    export_route(route, NULL, CITY_COUNT);

    export_coordinates(data, CITY_COUNT);
    export_cityDatas(data, CITY_COUNT);
    assert_first_line("output/cities.csv", "city,x,y\n");
    assert_first_line("output/distances.csv", "city_a,city_b,distance\n");

    export_coordinates(NULL, CITY_COUNT);
    export_cityDatas(NULL, CITY_COUNT);

    assert(remove(route_filename) == 0);
    assert(remove("output/cities.csv") == 0);
    assert(remove("output/distances.csv") == 0);
    assert(rmdir("output") == 0);
    destroy(data);
    printf("[PASS] CSV exports\n");
}

int main(void)
{
    test_time_and_metrics();
    test_console_output();
    test_csv_exports();
    printf("\nAll utility tests passed!\n");
    return 0;
}
