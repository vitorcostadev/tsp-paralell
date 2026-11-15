#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

#include "../headers/distance.h"

/**
 * Initialize the struct and return the pointer.
 * @return The created pointer or NULL, if the allocation has failed.
 */
CityData *create(void)
{
    CityData *city = malloc(sizeof(CityData));

    if (city == NULL) return NULL;

    city->size = 0;
    city->capacity = INITIAL_CAPACITY;
    city->coordinates = NULL;
    city->distances = NULL;

    city->coordinates =
        malloc(city->capacity * sizeof(Coordinate));

    city->distances =
        malloc(city->capacity * city->capacity * sizeof(float));

    if (city->coordinates == NULL || city->distances == NULL)
    {
        free(city->coordinates);
        free(city->distances);
        free(city);
        return NULL;
    }

    return city;
}

bool resize(CityData *data, size_t new_capacity)
{
    if (data == NULL) return false;
    if (new_capacity <= data->capacity) return true;

    Coordinate *new_coordinates =
        malloc(new_capacity * sizeof(Coordinate));

    if (new_coordinates == NULL) return false;

    float *new_distances =
        malloc(new_capacity * new_capacity * sizeof(float));

    if (new_distances == NULL)
    {
        free(new_coordinates);
        return false;
    }

    memcpy(new_coordinates,
           data->coordinates,
           data->size * sizeof(Coordinate));

    for (size_t i = 0; i < data->size; i++)
    {
        memcpy(
            new_distances + i * new_capacity,
            data->distances + i * data->capacity,
            data->size * sizeof(float)
        );
    }

    free(data->coordinates);
    free(data->distances);

    data->coordinates = new_coordinates;
    data->distances = new_distances;
    data->capacity = new_capacity;

    return true;
}

bool add(CityData *data, Coordinate *coordinate)
{
    if (data == NULL || coordinate == NULL) return false;
    if (data->coordinates == NULL || data->distances == NULL) return false;

    if (data->size == data->capacity){
        if(!resize(data, data->capacity * 2)) return false;
    }

    data->coordinates[data->size] = *coordinate;

    data->size++;

    return true;
}

bool rm(CityData *data, size_t index)
{
    if (data == NULL) return false;
    if (data->coordinates == NULL || data->distances == NULL) return false;
    if (data->size == 0 || index >= data->size) return false;

    size_t old_size = data->size;

    for (size_t i = index; i < old_size - 1; i++)
    {
        data->coordinates[i] = data->coordinates[i + 1];
    }

    for (size_t i = index; i < old_size - 1; i++)
    {
        for (size_t j = 0; j < old_size; j++)
        {
            data->distances[i * data->capacity + j] =
                data->distances[(i + 1) * data->capacity + j];
        }
    }

    for (size_t i = 0; i < old_size - 1; i++)
    {
        for (size_t j = index; j < old_size - 1; j++)
        {
            data->distances[i * data->capacity + j] =
                data->distances[i * data->capacity + j + 1];
        }
    }

    data->size--;

    return true;
}

bool generateEuclidianDistances(CityData *data)
{
    if (data == NULL) return false;
    if (data->coordinates == NULL || data->distances == NULL) return false;

    for (size_t i = 0; i < data->size; i++)
    {
        for (size_t j = 0; j < data->size; j++)
        {
            if (i == j)
            {
                data->distances[i * data->capacity + j] = 0.0f;
                continue;
            }

            float diffX = data->coordinates[i].x - data->coordinates[j].x;
            float diffY = data->coordinates[i].y - data->coordinates[j].y;

            data->distances[i * data->capacity + j] =
                sqrtf(diffX * diffX + diffY * diffY);
        }
    }

    return true;
}

double calculateCost(CityData *data, int route[])
{
    if(data == NULL) return 0.0;
    if(data->distances == NULL) return 0.0;
    if(data->size == 0) return 0.0;

    double cost = 0.0;

    for(size_t i = 0; i + 1 < data->size; i++)
    {
        cost += data->distances[route[i] * data->capacity + route[i + 1]];
    }
    cost += data->distances[route[data->size - 1] * data->capacity + route[0]];
    return cost;
}

size_t generatePermutations(
    CityData *data, 
    int position, 
    int route[], 
    bool visited[],
    double *bestCost, 
    int bestRoute[])
{
    if(position == (int) data->size)
    {
        double actuallyCost = calculateCost(data, route);

        if(actuallyCost < *bestCost)
        {
            *bestCost = actuallyCost;

            for(size_t i = 0; i < data->size; i++)
            {
                bestRoute[i] = route[i];
            }
        }

        return 1;
    }

    size_t routesEvaluated = 0;

    for(size_t ci = 0; ci < data->size; ci++)
    {
        if(!visited[ci])
        {
            route[position] = ci;
            visited[ci] = true;

            routesEvaluated += generatePermutations(
                data,
                position + 1,
                route,
                visited,
                bestCost,
                bestRoute
            );

            visited[ci] = false;
        }
    }

    return routesEvaluated;
}

void destroy(CityData *data)
{
    if(data == NULL) return;

    free(data->coordinates);
    free(data->distances);
    free(data);
}
