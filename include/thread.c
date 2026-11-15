#define _POSIX_C_SOURCE 200809L

#include <float.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

#include "../headers/thread.h"
#include "../headers/result.h"

ThreadData *thread_create(void *arg)
{
    if(arg == NULL) return NULL;

    ThreadData *data = (ThreadData *) arg;
    if(data->cityData == NULL) return NULL;

    data->info.bestRoute = malloc(data->cityData->size * sizeof(int));

    if(data->info.bestRoute == NULL) return NULL;

    return data;
}

void *threadTsp(void *arg)
{
    if(arg == NULL) return NULL;

    ThreadData *data = (ThreadData *) arg;
    data->completed = false;
    data->info.routesEvaluated = 0;
    data = thread_create(data);

    if(data == NULL) return NULL;
    
    int route[data->cityData->size];
    bool *visited = calloc(data->cityData->size, sizeof(*visited));

    if(visited == NULL){
        free(data->info.bestRoute);
        return NULL;
    }
    
    for(size_t i = data->info.firstCity;
        i < data->info.finalCity;
        i++)
    {
        memset(visited, 0, data->cityData->size * sizeof(*visited));
        route[0] = 0;
        visited[0] = true;

        route[1] = i;
        visited[i] = true;

        data->info.routesEvaluated += generatePermutations(
            data->cityData,
            2,
            route,
            visited,
            &data->info.bestCost,
            data->info.bestRoute
        );
    }

    free(visited);
    data->completed = true;
    return NULL;
}

size_t runSequential(CityData *data, TSPSequentialResult *sequential)
{
    if(data == NULL || sequential == NULL) return 0;
    if(data->coordinates == NULL || data->distances == NULL) return 0;

    clock_gettime(CLOCK_MONOTONIC, &sequential->start);

    size_t result = generatePermutations(
        data,
        1,
        sequential->route, 
        sequential->visited, 
        &sequential->bestCost, 
        sequential->bestRoute 
    );

    clock_gettime(CLOCK_MONOTONIC, &sequential->end); 
    return result;
}

size_t runParallel(CityData *data, TSPParallelResult *parallel)
{
    if(data == NULL || parallel == NULL) return 0;

    for(size_t i = 0; i < parallel->threadsCount; i++) 
    {
        parallel->threadsData[i].cityData = data;
    }

    clock_gettime(CLOCK_MONOTONIC, &parallel->start);
    size_t createdThreads = 0;
    size_t totalRoutes = 0;

    for(size_t i = 0; i < parallel->threadsCount; i++) 
    {
        int result = pthread_create(
            &parallel->threads[i], 
            NULL,
            threadTsp,
            &parallel->threadsData[i]
        );

        if(result != 0)
        {
            fprintf(stderr, "Error while trying to create thread %d\n", result);

            for(size_t j = 0; j < createdThreads; j++)
            {
                pthread_join(parallel->threads[j], NULL); 
            }

            clock_gettime(CLOCK_MONOTONIC, &parallel->end); 
            return SIZE_MAX;
        }

        createdThreads++;

    }

    double bestCost = DBL_MAX;
    int bestRoute[data->size];

    for(size_t i = 0; i < parallel->threadsCount; i++)
    {
        int result = pthread_join(parallel->threads[i], NULL);

        if(result != 0)
        {
            fprintf(stderr, "Error while awaiting the thread %d\n", result);
            clock_gettime(CLOCK_MONOTONIC, &parallel->end);
            return SIZE_MAX;
        }

        if(!parallel->threadsData[i].completed)
        {
            fprintf(stderr, "Thread %zu did not complete its process.\n", i);
            clock_gettime(CLOCK_MONOTONIC, &parallel->end);

            return SIZE_MAX;
        }

        totalRoutes += parallel->threadsData[i].info.routesEvaluated;

        if (parallel->threadsData[i].info.bestCost < bestCost) {
            bestCost = parallel->threadsData[i].info.bestCost;

            for (size_t j = 0; j < data->size; j++) {
                bestRoute[j] =
                    parallel->threadsData[i].info.bestRoute[j];
            }
        }
    }

    parallel->bestCost = bestCost;
    for (size_t j = 0; j < data->size; j++) {
        parallel->bestRoute[j] = bestRoute[j];
    }

    clock_gettime(CLOCK_MONOTONIC, &parallel->end);

    return totalRoutes;
}

void td_destroy(ThreadData *data)
{
    if(data == NULL) return;

    destroy(data->cityData);
    free(data->info.bestRoute);
    free(data);
}
