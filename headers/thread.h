#ifndef THREAD_H
#define THREAD_H

#include <pthread.h>

#include "distance.h"

struct sequential_result;
struct parallel_result;

/**
 * Stores the portion of the route search assigned to a thread and its result.
 */
typedef struct thread_info
{
    double bestCost;
    int *bestRoute;
    size_t routesEvaluated;
    size_t firstCity, finalCity;
} ThreadInfo;

/**
 * Holds the input data and execution state for a TSP worker thread.
 */
typedef struct thread_data
{
    ThreadInfo info;
    CityData *cityData;
    bool completed;
} ThreadData;

/**
 * Initializes a thread's best-route buffer.
 * @param arg A pointer to the ThreadData structure to initialize.
 * @return The initialized ThreadData pointer, or NULL if the argument or
 *         city data is invalid or allocation fails.
 */
ThreadData *thread_create(void *arg);

/**
 * Evaluates the routes assigned to a worker thread.
 * @param arg A pointer to the ThreadData structure for the worker.
 * @return NULL when the worker finishes or cannot initialize its data.
 */
void *threadTsp(void *arg);

/**
 * Evaluates all routes sequentially and records the elapsed time.
 * @param data The city data containing coordinates and distances.
 * @param sequential The result structure to update.
 * @return The number of routes evaluated, or 0 if the input is invalid.
 */
size_t runSequential(
    CityData *data,
    struct sequential_result *sequential);

/**
 * Evaluates routes concurrently using the configured worker threads.
 * @param data The city data to evaluate.
 * @param parallel The parallel result structure to update.
 * @return The total number of routes evaluated, 0 for invalid input, or
 *         SIZE_MAX if thread creation or joining fails.
 */
size_t runParallel(
    CityData *data,
    struct parallel_result *parallel);

/**
 * Releases a thread data structure and its owned resources.
 * @param data The thread data to destroy.
 */
void td_destroy(ThreadData *data);

#endif
