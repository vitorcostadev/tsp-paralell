#include <assert.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "../../headers/distance.h"
#include "../../headers/result.h"
#include "../../headers/thread.h"

#define CITY_COUNT 4
#define EPSILON 0.0001

static CityData *create_square(void)
{
    CityData *data = create();
    assert(data != NULL);

    Coordinate coordinates[CITY_COUNT] = {
        {0.0f, 0.0f},
        {1.0f, 0.0f},
        {1.0f, 1.0f},
        {0.0f, 1.0f}
    };

    for (size_t city = 0; city < CITY_COUNT; city++) {
        assert(add(data, &coordinates[city]));
    }
    assert(generateEuclidianDistances(data));
    return data;
}

static void test_thread_create(void)
{
    CityData *city_data = create_square();
    ThreadData data = {0};
    data.cityData = city_data;

    assert(thread_create(NULL) == NULL);
    assert(thread_create(&data) == &data);
    assert(data.info.bestRoute != NULL);

    free(data.info.bestRoute);
    destroy(city_data);
    printf("[PASS] thread creation\n");
}

static void test_thread_search(void)
{
    CityData *city_data = create_square();
    ThreadData data = {0};
    data.cityData = city_data;
    data.info.firstCity = 1;
    data.info.finalCity = CITY_COUNT;
    data.info.bestCost = DBL_MAX;

    assert(threadTsp(NULL) == NULL);
    assert(threadTsp(&data) == NULL);
    assert(data.completed);
    assert(data.info.routesEvaluated == 6);
    assert(fabs(data.info.bestCost - 4.0) < EPSILON);
    assert(data.info.bestRoute != NULL);

    free(data.info.bestRoute);
    destroy(city_data);
    printf("[PASS] thread TSP search\n");
}

static void test_sequential_and_parallel_search(void)
{
    CityData *city_data = create_square();
    TSPSequentialResult *sequential = tsps_init(CITY_COUNT);
    TSPParallelResult *parallel = tspp_init(CITY_COUNT, 2);

    assert(runSequential(NULL, sequential) == 0);
    assert(runSequential(city_data, NULL) == 0);
    assert(runSequential(city_data, sequential) == 6);
    assert(fabs(sequential->bestCost - 4.0) < EPSILON);

    assert(runParallel(NULL, parallel) == 0);
    assert(runParallel(city_data, NULL) == 0);
    assert(runParallel(city_data, parallel) == 6);
    assert(fabs(parallel->bestCost - 4.0) < EPSILON);

    for (size_t thread = 0; thread < parallel->threadsCount; thread++) {
        free(parallel->threadsData[thread].info.bestRoute);
        parallel->threadsData[thread].info.bestRoute = NULL;
    }
    tsps_destroy(sequential);
    tspp_destroy(parallel);
    destroy(city_data);
    printf("[PASS] sequential and parallel searches\n");
}

static void test_thread_data_destroy(void)
{
    ThreadData *data = calloc(1, sizeof(*data));
    assert(data != NULL);
    td_destroy(data);
    td_destroy(NULL);
    printf("[PASS] thread data destruction\n");
}

int main(void)
{
    test_thread_create();
    test_thread_search();
    test_sequential_and_parallel_search();
    test_thread_data_destroy();
    printf("\nAll thread tests passed!\n");
    return 0;
}
