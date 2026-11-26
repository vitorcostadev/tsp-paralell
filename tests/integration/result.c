#include <assert.h>
#include <float.h>
#include <stdio.h>

#include "../../include/result.h"

#define CITY_COUNT 4

static void test_sequential_initialization(void)
{
    TSPSequentialResult *result = tsps_init(CITY_COUNT);

    assert(result != NULL);
    assert(result->bestCost == DBL_MAX);
    assert(result->bestRoute != NULL);
    assert(result->route != NULL);
    assert(result->visited != NULL);
    assert(result->route[0] == 0);
    assert(result->visited[0]);

    for (size_t city = 1; city < CITY_COUNT; city++) {
        assert(result->route[city] == 0);
        assert(!result->visited[city]);
    }

    tsps_destroy(result);
    tsps_destroy(NULL);
    printf("[PASS] sequential result initialization\n");
}

static void test_parallel_initialization(void)
{
    TSPParallelResult *result = tspp_init(CITY_COUNT, 2);

    assert(result != NULL);
    assert(result->bestCost == DBL_MAX);
    assert(result->bestRoute != NULL);
    assert(result->threads != NULL);
    assert(result->threadsData != NULL);
    assert(result->threadsCount == 2);

    for (size_t i = 0; i < result->threadsCount; i++) {
        assert(result->threadsData[i].workerId == i);
        assert(result->threadsData[i].cityData == NULL);
        assert(result->threadsData[i].shared == result);
        assert(result->threadsData[i].info.bestCost == DBL_MAX);
        assert(result->threadsData[i].info.bestRoute != NULL);
        assert(result->threadsData[i].info.route != NULL);
        assert(result->threadsData[i].info.visited != NULL);
        assert(!result->threadsData[i].completed);
    }

    assert(tspp_init(CITY_COUNT, 0) == NULL);
    assert(tspp_init(1, 2) == NULL);

    tspp_destroy(result);
    tspp_destroy(NULL);
    printf("[PASS] parallel result initialization\n");
}

static void test_destroy_both_results(void)
{
    TSPSequentialResult *sequential = tsps_init(CITY_COUNT);
    TSPParallelResult *parallel = tspp_init(CITY_COUNT, 2);

    assert(sequential != NULL);
    assert(parallel != NULL);

    rdestroy(sequential, parallel);
    rdestroy(NULL, NULL);
    printf("[PASS] result destruction\n");
}

int main(void)
{
    test_sequential_initialization();
    test_parallel_initialization();
    test_destroy_both_results();
    printf("\nAll result tests passed!\n");
    return 0;
}
