#include "result.h"

#include <float.h>
#include <stdlib.h>

TSPSequentialResult *tsps_init(size_t cityCount)
{
    TSPSequentialResult *seq = malloc(sizeof(TSPSequentialResult));

    if(seq == NULL) return NULL;

    seq->bestCost = DBL_MAX;
    seq->bestRoute = malloc(cityCount * sizeof(int));
    if(seq->bestRoute == NULL) {
        free(seq);
        return NULL;
    }


    seq->route = calloc(cityCount, sizeof(int));
    if(seq->route == NULL) {
        free(seq->bestRoute);
        free(seq);
        return NULL;
    }

    seq->visited = calloc(cityCount, sizeof(bool));
    if(seq->visited == NULL) {
        free(seq->route);
        free(seq->bestRoute);
        free(seq);
        return NULL;
    }

    seq->route[0] = 0;
    seq->visited[0] = true;

    return seq;
}

TSPParallelResult *tspp_init(size_t cityCount, size_t threadCount)
{
    if(threadCount == 0 || cityCount < 2) return NULL;

    TSPParallelResult *par = malloc(sizeof(TSPParallelResult));

    if(par == NULL) return NULL;

    par->bestCost = DBL_MAX;
    par->threadsCount = threadCount < (cityCount > 0 ? cityCount - 1 : 0)
        ? threadCount
        : (cityCount > 0 ? cityCount - 1 : 0);
        
    par->bestRoute = malloc(cityCount * sizeof(int));
    if(par->bestRoute == NULL) {
        free(par);
        return NULL; 
    }
    par->threads = malloc(par->threadsCount * sizeof(pthread_t));
    if(par->threads == NULL) {
        free(par->bestRoute);
        free(par);
        return NULL;
    }

    par->threadsData = calloc(par->threadsCount, sizeof(ThreadData));
    if(par->threadsData == NULL) {
        free(par->threads);
        free(par->bestRoute);
        free(par);
        return NULL;
    }

    atomic_init(&par->nextCity, 1);
    for(size_t i = 0; i < par->threadsCount; i++)
    {
        par->threadsData[i].info.firstCity =
            1 + (i * (cityCount > 0 ? cityCount - 1 : 0)) / par->threadsCount;
        par->threadsData[i].info.finalCity =
            1 + ((i + 1) * (cityCount > 0 ? cityCount - 1 : 0)) / par->threadsCount;
        par->threadsData[i].cityData = NULL;
        par->threadsData[i].shared = par;
        par->threadsData[i].info.bestCost = DBL_MAX;
        par->threadsData[i].info.bestRoute =
            malloc(cityCount * sizeof(*par->threadsData[i].info.bestRoute));
        par->threadsData[i].info.route =
            malloc(cityCount * sizeof(*par->threadsData[i].info.route));
        par->threadsData[i].info.visited =
            calloc(cityCount, sizeof(*par->threadsData[i].info.visited));
        if (par->threadsData[i].info.bestRoute == NULL ||
            par->threadsData[i].info.route == NULL ||
            par->threadsData[i].info.visited == NULL) {
            tspp_destroy(par);
            return NULL;
        }
        par->threadsData[i].completed = false;
    }

    return par;
}

void tsps_destroy(TSPSequentialResult *result)
{
    if(result != NULL){
        free(result->bestRoute);
        free(result->route);
        free(result->visited);
        free(result);
    }
}

void tspp_destroy(TSPParallelResult *result)
{
    if(result != NULL){
        for(size_t i = 0; i < result->threadsCount; i++) {
            free(result->threadsData[i].info.bestRoute);
            free(result->threadsData[i].info.route);
            free(result->threadsData[i].info.visited);
        }
        free(result->bestRoute);
        free(result->threads);
        free(result->threadsData);
        free(result);
    }
}

void rdestroy(TSPSequentialResult *seq, TSPParallelResult *par)
{
    tsps_destroy(seq);
    tspp_destroy(par);
}
