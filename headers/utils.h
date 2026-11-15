#ifndef UTILS_H
#define UTILS_H

#include <time.h>

#include "distance.h"

/**
 * @brief Calculates elapsed time between two monotonic timestamps.
 * @param start Start timestamp.
 * @param end End timestamp.
 * @return Elapsed time in seconds.
 */
double get_elapsed_time(struct timespec start, struct timespec end);

/**
 * @brief Calculates the parallel speedup.
 * @param sequential_time Sequential execution time in seconds.
 * @param parallel_time Parallel execution time in seconds.
 * @return Sequential time divided by parallel time, or zero for invalid input.
 */
double calculate_speedup(double sequential_time, double parallel_time);

/**
 * @brief Calculates parallel efficiency.
 * @param speedup Speedup achieved by the parallel execution.
 * @param processor_count Number of worker threads.
 * @return Speedup divided by processor count, or zero for invalid input.
 */
double calculate_efficiency(double speedup, int processor_count);

/**
 * @brief Prints city coordinates and the Euclidean CityData matrix.
 * @param CityData CityData data containing coordinates and matrix.
 * @param cityCount Number of cities.
 */
void print_matrix(CityData *cityData, unsigned cityCount);

/**
 * @brief Prints the cost, route, and execution time of a TSP result.
 * @param title Result section title.
 * @param best_cost Cost of the best route.
 * @param best_route Best route found.
 * @param execution_time Execution time in seconds.
 * @param cityCount Number of cities.
 */
void print_result(
    const char *title,
    double best_cost,
    int best_route[],
    double execution_time,
    unsigned cityCount);

/**
 * @brief Exports a route to a CSV file.
 * @param route Route to export.
 * @param filename Destination CSV path.
 * @param cityCount Number of cities.
 */
void export_route(const int route[], const char *filename, unsigned cityCount);

/**
 * @brief Exports city coordinates to the output CSV file.
 * @param CityData CityData data containing the coordinates.
 * @param cityCount Number of cities.
 */
void export_coordinates(CityData *cityData, unsigned cityCount);

/**
 * @brief Exports the Euclidean CityData matrix to a CSV file.
 * @param CityData CityData data containing the CityData matrix.
 * @param cityCount Number of cities.
 */
void export_cityDatas(CityData *cityData, unsigned cityCount);

#endif
