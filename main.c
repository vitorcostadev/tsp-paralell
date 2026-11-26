#define _POSIX_C_SOURCE 200809L

#include <getopt.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

#include "distance.h"
#include "result.h"
#include "thread.h"
#include "utils.h"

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
            "[--seed <number>] [--runs <number>] [--verbose]\n",
            program);
}

static double average(const double values[], size_t count)
{
    double total = 0.0;
    for (size_t i = 0; i < count; i++) total += values[i];
    return total / (double)count;
}

static double standard_deviation(const double values[], size_t count,
                                 double mean)
{
    double total = 0.0;
    for (size_t i = 0; i < count; i++) {
        const double difference = values[i] - mean;
        total += difference * difference;
    }
    return sqrt(total / (double)count);
}

int main(int argc, char **argv)
{
    unsigned city_count = 0;
    unsigned thread_count = 0;
    unsigned seed = (unsigned)time(NULL);
    unsigned runs = 1;
    int verbose = 0;

    const struct option options[] = {
        {"N", required_argument, NULL, 'n'},
        {"threads", required_argument, NULL, 't'},
        {"seed", required_argument, NULL, 's'},
        {"runs", required_argument, NULL, 'r'},
        {"verbose", no_argument, NULL, 'v'},
        {0, 0, 0, 0}
    };

    int option;
    while ((option = getopt_long(argc, argv, "n:t:s:r:v", options, NULL)) != -1) {
        char *end = NULL;
        unsigned long value;

        switch (option) {
        case 'n':
        case 't':
        case 's':
        case 'r':
            value = strtoul(optarg, &end, 10);
            if (*optarg == '\0' || *end != '\0' || value > UINT_MAX) {
                print_usage(argv[0]);
                return EXIT_FAILURE;
            }
            if (option == 'n') city_count = (unsigned)value;
            if (option == 't') thread_count = (unsigned)value;
            if (option == 's') seed = (unsigned)value;
            if (option == 'r') runs = (unsigned)value;
            break;
        case 'v':
            verbose = 1;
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
    if (runs == 0) {
        fprintf(stderr, "Runs must be greater than zero.\n");
        return EXIT_FAILURE;
    }
    if (thread_count == 0) thread_count = city_count / 2;
    if (thread_count == 0) thread_count = 1;
    if (thread_count > city_count - 1) thread_count = city_count - 1;

    /*
    Inicializa a seed, aloca e inicializa
    as estruturas necessárias.
    */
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

        /*
        Em caso de falha na alocação de alguma das estruturas, o programa
        libera a memória caso alguma das estruturas tenha sido alocada com sucesso.
        */
    }

    if (!generate_random_cities(data, city_count)) {
        destroy(data);
        tsps_destroy(sequential);
        tspp_destroy(parallel);
        return EXIT_FAILURE;

        /*
        Se a geração das cidades falhar,
        o programa libera a memória alocada para as 
        estruturas e encerra a execução.
        */
    }

    if (verbose) print_matrix(data, city_count); 

    double *sequential_times = calloc(runs, sizeof(*sequential_times));
    double *parallel_times = calloc(runs, sizeof(*parallel_times));

    if (sequential_times == NULL || parallel_times == NULL) {
        fprintf(stderr, "Failed to allocate benchmark data.\n");
        destroy(data);
        tsps_destroy(sequential);
        tspp_destroy(parallel);
        return EXIT_FAILURE;

        /*
        Se a alocação de memória para os vetores de tempos falhar,
        o programa libera a memória alocada para as estruturas e encerra a execução.
        */
    }

    (void)runSequential(data, sequential); 

    if (runParallel(data, parallel) == SIZE_MAX) {
        fprintf(stderr, "Parallel warm-up failed.\n");
        free(sequential_times);
        free(parallel_times);
        destroy(data);
        tsps_destroy(sequential);
        tspp_destroy(parallel);
        return EXIT_FAILURE;

        /*
        Verifica se a execução paralela
        de aquecimento falhou. Se sim, libera a memória alocada
        para os vetores de tempos e as estruturas, e encerra a execução.
        */
    }

    size_t sequential_routes = 0;
    size_t parallel_routes = 0;
    int valid = 1;

    for (unsigned run = 0; run < runs; run++) {
        sequential_routes = runSequential(data, sequential);
        parallel_routes = runParallel(data, parallel);
        if (parallel_routes == SIZE_MAX) { // As rotas não podem ser maior que SIZE_MAX
            fprintf(stderr, "Parallel execution failed on run %u.\n", run + 1);
            free(sequential_times);
            free(parallel_times);
            destroy(data);
            tsps_destroy(sequential);
            tspp_destroy(parallel);
            return EXIT_FAILURE;
        }
        sequential_times[run] = get_elapsed_time(sequential->start,
                                                  sequential->end);
        parallel_times[run] = get_elapsed_time(parallel->start,
                                                parallel->end);
        if (sequential_routes != parallel_routes ||
            fabs(sequential->bestCost - parallel->bestCost) >= 1e-6) {
            valid = 0;
        }
    }

    printf("\nSequential routes evaluated: %zu\n", sequential_routes);
    printf("Parallel routes evaluated: %zu\n", parallel_routes);
    export_coordinates(data, city_count);
    export_cityDatas(data, city_count);
    export_route(sequential->bestRoute, "output/sequential_route.csv",
                 city_count);
    export_route(parallel->bestRoute, "output/parallel_route.csv",
                 city_count);

    double sequential_time = average(sequential_times, runs);
    double parallel_time = average(parallel_times, runs);
    double sequential_std = standard_deviation(sequential_times, runs,
                                               sequential_time);
    double parallel_std = standard_deviation(parallel_times, runs,
                                             parallel_time);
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
    printf("Sequential std. deviation: %.9f seconds\n", sequential_std);
    printf("Parallel std. deviation:   %.9f seconds\n", parallel_std);
    printf("Speedup: %.4f\n", speedup);
    printf("Efficiency: %.2f%%\n", efficiency * 100.0);

    printf("\n========== VALIDATION ==========\n");
    printf("%s\n", valid
        ? "Both executions found the same optimal cost."
        : "Sequential and parallel results differ.");

    free(sequential_times);
    free(parallel_times);
    destroy(data);
    rdestroy(sequential, parallel);
    return valid ? EXIT_SUCCESS : EXIT_FAILURE;
}
