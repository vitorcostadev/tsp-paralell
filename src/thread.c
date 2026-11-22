#define _POSIX_C_SOURCE 200809L

#include "thread.h" 

#include <float.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "result.h"

ThreadData *thread_create(void *arg)
{
    if (arg == NULL) return NULL;

    ThreadData *data = arg;
    if (data->cityData == NULL) return NULL;

    const size_t city_count = data->cityData->size;
    if (data->info.bestRoute == NULL) {
        data->info.bestRoute = malloc(city_count * sizeof(*data->info.bestRoute));
    }
    if (data->info.route == NULL) {
        data->info.route = malloc(city_count * sizeof(*data->info.route));
    }
    if (data->info.visited == NULL) {
        data->info.visited = calloc(city_count, sizeof(*data->info.visited));
    }

    if (data->info.bestRoute == NULL || data->info.route == NULL ||
        data->info.visited == NULL) {
        free(data->info.bestRoute);
        free(data->info.route);
        free(data->info.visited);
        data->info.bestRoute = NULL;
        data->info.route = NULL;
        data->info.visited = NULL;
        return NULL;
    }

    return data;
}

void *threadTsp(void *arg)
{
    ThreadData *data = arg;
    if (data == NULL || data->cityData == NULL || data->shared == NULL ||
        data->info.bestRoute == NULL || data->info.route == NULL ||
        data->info.visited == NULL) {
        return NULL;
    }

    const size_t city_count = data->cityData->size;
    double local_best_cost = DBL_MAX;
    size_t local_routes = 0;
    data->completed = false;
    memset(data->info.bestRoute, 0, city_count * sizeof(*data->info.bestRoute));

    size_t first_city;
    while ((first_city = atomic_fetch_add(&data->shared->nextCity, 1)) <
           city_count) {
        memset(data->info.visited, 0,
               city_count * sizeof(*data->info.visited));
        data->info.route[0] = 0;
        data->info.visited[0] = true;
        data->info.route[1] = (int)first_city;
        data->info.visited[first_city] = true;

        local_routes += generatePermutations(
            data->cityData,
            2,
            data->info.route,
            data->info.visited,
            &local_best_cost,
            data->info.bestRoute
        );
    }

    data->info.routesEvaluated = local_routes;
    data->info.bestCost = local_best_cost;
    data->completed = true;
    return NULL;
}

size_t runSequential(CityData *data, TSPSequentialResult *sequential)
{
    if (data == NULL || sequential == NULL || data->coordinates == NULL ||
        data->distances == NULL) return 0;

    sequential->bestCost = DBL_MAX;
    memset(sequential->route, 0, data->size * sizeof(*sequential->route));
    memset(sequential->visited, 0, data->size * sizeof(*sequential->visited));
    sequential->route[0] = 0;
    sequential->visited[0] = true;

    clock_gettime(CLOCK_MONOTONIC, &sequential->start);
    size_t result = generatePermutations(
        data, 1, sequential->route, sequential->visited,
        &sequential->bestCost, sequential->bestRoute
    );
    clock_gettime(CLOCK_MONOTONIC, &sequential->end);
    return result;
}

size_t runParallel(CityData *data, TSPParallelResult *parallel)
{
    if (data == NULL || parallel == NULL || data->coordinates == NULL ||
        data->distances == NULL || parallel->threadsCount == 0) return 0;

    atomic_store(&parallel->nextCity, 1);
    parallel->bestCost = DBL_MAX;
    size_t created_threads = 0;
    size_t total_routes = 0;
    for (size_t i = 0; i < parallel->threadsCount; i++) {
        ThreadData *thread = &parallel->threadsData[i];
        thread->cityData = data;
        thread->shared = parallel;
        thread->info.bestCost = DBL_MAX;
        thread->info.routesEvaluated = 0;
        thread->completed = false;
    }

    clock_gettime(CLOCK_MONOTONIC, &parallel->start);
    for (size_t i = 0; i < parallel->threadsCount; i++) {
        int result = pthread_create(&parallel->threads[i], NULL, threadTsp,
                                    &parallel->threadsData[i]);
        if (result != 0) {
            fprintf(stderr, "Error while trying to create thread %d\n", result);
            for (size_t j = 0; j < created_threads; j++) {
                pthread_join(parallel->threads[j], NULL);
            }
            clock_gettime(CLOCK_MONOTONIC, &parallel->end);
            return SIZE_MAX;
        }
        created_threads++;
    }

    for (size_t i = 0; i < parallel->threadsCount; i++) {
        int result = pthread_join(parallel->threads[i], NULL);
        if (result != 0 || !parallel->threadsData[i].completed) {
            fprintf(stderr, "Error while awaiting thread %zu\n", i);
            clock_gettime(CLOCK_MONOTONIC, &parallel->end);
            return SIZE_MAX;
        }

        ThreadData *thread = &parallel->threadsData[i];
        total_routes += thread->info.routesEvaluated;
        if (thread->info.bestCost < parallel->bestCost) {
            parallel->bestCost = thread->info.bestCost;
            memcpy(parallel->bestRoute, thread->info.bestRoute,
                   data->size * sizeof(*parallel->bestRoute));
        }
    }

    clock_gettime(CLOCK_MONOTONIC, &parallel->end);
    return total_routes;
}

void td_destroy(ThreadData *data)
{
    if (data == NULL) return;

    free(data->info.bestRoute);
    free(data->info.route);
    free(data->info.visited);
}
