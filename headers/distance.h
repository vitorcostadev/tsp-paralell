#ifndef DISTANCE_H
#define DISTANCE_H

#include <stdbool.h>
#include <stddef.h>

#define INITIAL_CAPACITY 13

typedef struct coordinate
{
    float x;
    float y;
} Coordinate;

/**
 * A dynamic vector that contains the coordinates and the distance matrix.
 */
typedef struct city_data
{
    Coordinate *coordinates; // The coordinates of the cities.
    float *distances; // The distances between all cities.

    size_t size;
    size_t capacity;
} CityData;

/**
 * Initializes an empty CityData structure.
 * @return A pointer to the allocated CityData structure.
 * @note Returns NULL if memory allocation fails.
 */
CityData *create(void);

/**
 * Adds a new coordinate to the city data.
 * @param data The city data that receives the coordinate.
 * @param coordinate The coordinate to add.
 * @return true if the coordinate was added; false if an error occurred.
 */
bool add(CityData *data, Coordinate *coordinate);

/**
 * Removes a coordinate from the city data.
 * @param data The city data from which to remove the coordinate.
 * @param index The index of the coordinate to remove.
 * @return true if the coordinate was removed; false if an error occurred.
 */
bool rm(CityData *data, size_t index);

/**
 * Generates the Euclidean distance matrix for the stored coordinates.
 * @param data The city data for which to generate distances.
 * @return true if the distances were generated; false if an error occurred.
 */
bool generateEuclidianDistances(CityData *data);

/**
 * Calculates the total cost of a route, including the return to its starting city.
 * @param data The city data containing the distance matrix.
 * @param route An array of city indices in visit order.
 * @return The total route cost, or 0.0 if the data is invalid or empty.
 */
double calculateCost(CityData *data, int route[]);

/**
 * Evaluates all permutations of the cities and updates the best route found.
 * @param data The city data containing the distance matrix.
 * @param position The position currently being filled in the route.
 * @param route The route currently being generated.
 * @param visited An array indicating which cities are already in the route.
 * @param bestCost A pointer to the lowest route cost found so far.
 * @param bestRoute An array that receives the best route found.
 * @return The number of routes evaluated.
 */
size_t generatePermutations(CityData *data, int position, int route[], bool visited[], double *bestCost, int bestRoute[]);

/**
 * Releases all memory associated with a CityData structure.
 * @param data The city data to destroy.
 */
void destroy(CityData *data);

#endif
