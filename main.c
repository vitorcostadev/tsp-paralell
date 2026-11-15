#define _POSIX_C_SOURCE 200809L

#include <getopt.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

#include "headers/distance.h"
#include "headers/result.h"
#include "headers/thread.h"
#include "headers/utils.h"

static int generate_random_cities(CityData *data, unsigned city_count)
{
    for (unsigned city = 0; city < city_count; city++) {
        Coordinate coordinate = {
            (float)rand() / (float)RAND_MAX * 100.0f,
            (float)rand() / (float)RAND_MAX * 100.0f
        };
        if (!add(data, &coordinate)) {
            fprintf(stderr, "Failed to generate city %u.\n", city + 1);
            return 0;
        }

    }
    return generateEuclidianDistances(data);
}

static void print_usage(const char *program)
{
    fprintf(stderr,
            "Usage: %s --N <number> [--threads <number>] "
            "[--seed <number>]\n",
            program);
}

int main(int argc, char **argv)
{
    unsigned city_count = 0;
    unsigned thread_count = 0;
    unsigned seed = (unsigned)time(NULL);

    const struct option options[] = {
        {"N", required_argument, NULL, 'n'},
        {"threads", required_argument, NULL, 't'},
        {"seed", required_argument, NULL, 's'},
        {0, 0, 0, 0}
    };

    int option;
    while ((option = getopt_long(argc, argv, "n:t:s:", options, NULL)) != -1) {
        char *end = NULL;
        unsigned long value;

        switch (option) {
        case 'n':
        case 't':
        case 's':
            value = strtoul(optarg, &end, 10);
            if (*optarg == '\0' || *end != '\0' || value > UINT_MAX) {
                print_usage(argv[0]);
                return EXIT_FAILURE;
            }
            if (option == 'n') city_count = (unsigned)value;
            if (option == 't') thread_count = (unsigned)value;
            if (option == 's') seed = (unsigned)value;
            break;
        default:
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }
    }

    if (city_count < 2) {
        fprintf(stderr, "N must be at least 2.\n");
        return EXIT_FAILURE;
    }
    if (thread_count == 0) thread_count = city_count / 2;
    if (thread_count == 0) {
        fprintf(stderr, "Thread count must be greater than zero.\n");
        return EXIT_FAILURE;
    }

    srand(seed);
    CityData *data = create();
    TSPSequentialResult *sequential = tsps_init(city_count);
    TSPParallelResult *parallel = tspp_init(city_count, thread_count);
    if (data == NULL || sequential == NULL || parallel == NULL) {
        fprintf(stderr, "Failed to allocate TSP data.\n");
        destroy(data);
        tsps_destroy(sequential);
        tspp_destroy(parallel);
        return EXIT_FAILURE;
    }

    if (!generate_random_cities(data, city_count)) {
        destroy(data);
        tsps_destroy(sequential);
        tspp_destroy(parallel);
        return EXIT_FAILURE;
    }

    print_matrix(data, city_count);
    size_t sequential_routes = runSequential(data, sequential);
    size_t parallel_routes = runParallel(data, parallel);
    if (parallel_routes == SIZE_MAX) {
        fprintf(stderr, "Parallel execution failed.\n");
        destroy(data);
        tsps_destroy(sequential);
        tspp_destroy(parallel);
        return EXIT_FAILURE;
    }

    printf("\nSequential routes evaluated: %zu\n", sequential_routes);
    printf("Parallel routes evaluated: %zu\n", parallel_routes);
    export_coordinates(data, city_count);
    export_cityDatas(data, city_count);
    export_route(sequential->bestRoute, "output/sequential_route.csv",
                 city_count);
    export_route(parallel->bestRoute, "output/parallel_route.csv",
                 city_count);

    double sequential_time =
        get_elapsed_time(sequential->start, sequential->end);
    double parallel_time =
        get_elapsed_time(parallel->start, parallel->end);
    print_result("Sequential Execution", sequential->bestCost,
                 sequential->bestRoute, sequential_time, city_count);
    print_result("Parallel Execution", parallel->bestCost,
                 parallel->bestRoute, parallel_time, city_count);

    double speedup = calculate_speedup(sequential_time, parallel_time);
    double efficiency =
        calculate_efficiency(speedup, (int)parallel->threadsCount);
    printf("\n========== COMPARISON ==========\n");
    printf("Sequential time: %.9f seconds\n", sequential_time);
    printf("Parallel time:   %.9f seconds\n", parallel_time);
    printf("Speedup: %.4f\n", speedup);
    printf("Efficiency: %.2f%%\n", efficiency * 100.0);

    int valid = sequential_routes == parallel_routes &&
        fabs(sequential->bestCost - parallel->bestCost) < 1e-6;
    printf("\n========== VALIDATION ==========\n");
    printf("%s\n", valid
        ? "Both executions found the same optimal cost."
        : "Sequential and parallel results differ.");

    destroy(data);
    tsps_destroy(sequential);
    tspp_destroy(parallel);
    return valid ? EXIT_SUCCESS : EXIT_FAILURE;
}
