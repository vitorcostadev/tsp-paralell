#ifndef RESULT_H
#define RESULT_H

#include <stdbool.h>
#include <time.h>
#include "thread.h"

/**
 * Stores the state and result of a sequential TSP search.
 */
typedef struct sequential_result
{
    struct timespec start, end;

    double bestCost;
    int *bestRoute, *route;
    bool *visited;

} TSPSequentialResult;

/**
 * Stores the state and result of a parallel TSP search.
 */
typedef struct parallel_result
{
    struct timespec start, end;
    pthread_t *threads;
    ThreadData *threadsData;

    double bestCost;
    int *bestRoute;
    size_t threadsCount;

} TSPParallelResult;

/**
 * Allocates and initializes a sequential search result.
 * @param cityCount The number of cities in the route.
 * @return A pointer to the initialized result, or NULL if allocation fails.
 */
TSPSequentialResult *tsps_init(size_t cityCount);

/**
 * Allocates and initializes a parallel search result.
 * @param cityCount The number of cities in the route.
 * @param threadCount The requested number of worker threads.
 * @return A pointer to the initialized result, or NULL if threadCount is zero
 *         or allocation fails.
 */
TSPParallelResult *tspp_init(size_t cityCount, size_t threadCount);

/**
 * Releases a sequential search result and its owned memory.
 * @param result The sequential result to destroy.
 */
void tsps_destroy(TSPSequentialResult *result);

/**
 * Releases a parallel search result, its worker data, and owned memory.
 * @param result The parallel result to destroy.
 */
void tspp_destroy(TSPParallelResult *result);

/**
 * Releases both sequential and parallel search results.
 * @param seq The sequential result to destroy.
 * @param par The parallel result to destroy.
 */
void rdestroy(TSPSequentialResult *seq, TSPParallelResult *par);

#endif
