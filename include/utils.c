#include "../headers/utils.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

static unsigned valid_city_count(
    const CityData *cityData,
    unsigned cityCount
)
{
    if (cityData == NULL || cityData->coordinates == NULL ||
        cityData->distances == NULL) {
        return 0;
    }

    return cityCount < cityData->size ? cityCount : (unsigned)cityData->size;
}

static int ensure_output_directory(void)
{
    if (mkdir("output", 0775) == 0 || errno == EEXIST) {
        return 1;
    }

    fprintf(stderr, "Failed to create output directory: %s\n", strerror(errno));
    return 0;
}

double get_elapsed_time(struct timespec start, struct timespec end)
{
    return (double)(end.tv_sec - start.tv_sec) +
           (double)(end.tv_nsec - start.tv_nsec) / 1e9;
}

double calculate_speedup(double sequential_time, double parallel_time)
{
    if (!isfinite(sequential_time) || !isfinite(parallel_time) ||
        sequential_time <= 0.0 || parallel_time <= 0.0) {
        return 0.0;
    }

    return sequential_time / parallel_time;
}

double calculate_efficiency(double speedup, int processor_count)
{
    if (!isfinite(speedup) || speedup < 0.0 || processor_count <= 0) {
        return 0.0;
    }

    return speedup / processor_count;
}

void print_matrix(CityData *cityData, unsigned cityCount)
{
    const unsigned count = valid_city_count(cityData, cityCount);

    if (count == 0) {
        fprintf(stderr, "Cannot print an empty or invalid city dataset.\n");
        return;
    }

    printf("========== CITY COORDINATES ==========\n");
    for (unsigned city = 0; city < count; city++) {
        printf("City %u: (%.6f, %.6f)\n",
               city,
               cityData->coordinates[city].x,
               cityData->coordinates[city].y);
    }

    printf("\n========== EUCLIDEAN DISTANCE MATRIX ==========\n");
    for (unsigned from = 0; from < count; from++) {
        for (unsigned to = 0; to < count; to++) {
            printf("%10.4f%s",
                   cityData->distances[from * cityData->capacity + to],
                   to + 1 == count ? "\n" : " ");
        }
    }
}

void print_result(
    const char *title,
    double best_cost,
    int best_route[],
    double execution_time,
    unsigned cityCount
)
{
    if (title == NULL || best_route == NULL || cityCount == 0) {
        fprintf(stderr, "Cannot print an invalid TSP result.\n");
        return;
    }

    printf("\n========== %s ==========\n", title);
    printf("Best cost: %.9f\n", best_cost);
    printf("Best route: ");
    for (unsigned city = 0; city < cityCount; city++) {
        printf("%d -> ", best_route[city]);
    }
    printf("%d\n", best_route[0]);
    printf("Execution time: %.9f seconds\n", execution_time);
}

void export_route(
    const int route[],
    const char *filename,
    unsigned cityCount
)
{
    if (route == NULL || filename == NULL) {
        fprintf(stderr, "Cannot export an invalid route.\n");
        return;
    }

    FILE *file = fopen(filename, "w");
    if (file == NULL) {
        fprintf(stderr, "Failed to open route file '%s'.\n", filename);
        return;
    }

    if (fprintf(file, "order,city\n") < 0) {
        fprintf(stderr, "Failed to write route file '%s'.\n", filename);
        fclose(file);
        return;
    }

    for (unsigned position = 0; position < cityCount; position++) {
        if (fprintf(file, "%u,%d\n", position, route[position] + 1) < 0) {
            fprintf(stderr, "Failed to write route file '%s'.\n", filename);
            fclose(file);
            return;
        }
    }

    if (fclose(file) != 0) {
        fprintf(stderr, "Failed to close route file '%s'.\n", filename);
    }
}

void export_coordinates(CityData *cityData, unsigned cityCount)
{
    if (!ensure_output_directory() || cityData == NULL ||
        cityData->coordinates == NULL) {
        fprintf(stderr, "Cannot export invalid city coordinates.\n");
        return;
    }

    FILE *file = fopen("output/cities.csv", "w");
    if (file == NULL) {
        fprintf(stderr, "Failed to open output/cities.csv.\n");
        return;
    }

    const unsigned count = cityCount < cityData->size
        ? cityCount
        : (unsigned)cityData->size;
    fprintf(file, "city,x,y\n");
    for (unsigned city = 0; city < count; city++) {
        fprintf(file, "%u,%.9f,%.9f\n",
                city + 1,
                cityData->coordinates[city].x,
                cityData->coordinates[city].y);
    }

    if (fclose(file) != 0) {
        fprintf(stderr, "Failed to close output/cities.csv.\n");
    }
}

void export_cityDatas(CityData *cityData, unsigned cityCount)
{
    if (!ensure_output_directory() || cityData == NULL ||
        cityData->distances == NULL) {
        fprintf(stderr, "Cannot export an invalid distance matrix.\n");
        return;
    }

    FILE *file = fopen("output/distances.csv", "w");
    if (file == NULL) {
        fprintf(stderr, "Failed to open output/distances.csv.\n");
        return;
    }

    const unsigned count = cityCount < cityData->size
        ? cityCount
        : (unsigned)cityData->size;
    fprintf(file, "city_a,city_b,distance\n");
    for (unsigned from = 0; from < count; from++) {
        for (unsigned to = 0; to < count; to++) {
            fprintf(file, "%u,%u,%.9f\n",
                    from + 1,
                    to + 1,
                    cityData->distances[from * cityData->capacity + to]);
        }
    }

    if (fclose(file) != 0) {
        fprintf(stderr, "Failed to close output/distances.csv.\n");
    }
}
