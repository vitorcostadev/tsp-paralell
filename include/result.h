#ifndef RESULT_H
#define RESULT_H

#include <stdbool.h>
#include <stdatomic.h>
#include <time.h>

#include "thread.h"

/** @file result.h
 *  @brief Estado, buffers e resultados das buscas sequencial e paralela.
 *
 *  As estruturas deste arquivo são proprietárias dos buffers apontados por
 *  elas. Os timestamps são preenchidos pelas funções de execução e medem
 *  somente a busca correspondente.
 */

/**
 * Estado reutilizável de uma busca sequencial.
 *
 * `route` e `visited` são buffers de trabalho, `bestRoute` contém a melhor
 * solução encontrada. Uma nova chamada a `runSequential` reinicializa esses
 * buffers.
 */
typedef struct sequential_result
{
    struct timespec start, end;

    /** Menor custo encontrado na execução atual. */
    double bestCost;
    /** Melhor ciclo encontrado, sem repetir a cidade inicial no buffer. */
    int *bestRoute, *route;
    /** Marca cidades já presentes em `route`. */
    bool *visited;

} TSPSequentialResult;

/**
 * Estado compartilhado e resultados de uma busca paralela.
 *
 * `threadsData` contém um resultado privado por worker. `nextCity` é a fila
 * atômica de subproblemas: cada execução de `runParallel` a reinicializa para
 * a primeira cidade após a origem. Não deve ser alterada pelo chamador durante
 * a execução.
 */
typedef struct parallel_result
{
    struct timespec start, end;
    pthread_t *threads;
    ThreadData *threadsData;

    double bestCost;
    int *bestRoute;
    size_t threadsCount;
    _Atomic size_t nextCity;

} TSPParallelResult;

/**
 * Aloca e inicializa um resultado sequencial.
 * @param cityCount Quantidade de cidades, deve ser maior que zero.
 * @return Resultado alocado, ou `NULL` em caso de falha de alocação.
 * @ownership O chamador deve liberar o retorno com `tsps_destroy`.
 */
TSPSequentialResult *tsps_init(size_t cityCount);

/**
 * Aloca e inicializa um resultado paralelo.
 * @param cityCount Quantidade de cidades, deve ser pelo menos 2.
 * @param threadCount Quantidade solicitada de workers, zero é inválido e
 *                    valores acima de `cityCount - 1` são limitados.
 * @return Resultado alocado, ou `NULL` para argumentos inválidos/falha.
 * @ownership O chamador deve liberar o retorno com `tspp_destroy`.
 */
TSPParallelResult *tspp_init(size_t cityCount, size_t threadCount);

/**
 * Libera um resultado sequencial e seus buffers.
 * @param result Resultado a liberar; aceita `NULL`.
 */
void tsps_destroy(TSPSequentialResult *result);

/**
 * Libera um resultado paralelo, workers e buffers privados.
 * @param result Resultado a liberar, todas as threads devem estar finalizadas.
 */
void tspp_destroy(TSPParallelResult *result);

/**
 * Libera os dois tipos de resultado.
 * @param seq Resultado sequencial.
 * @param par Resultado paralelo, deve estar sem workers ativos.
 */
void rdestroy(TSPSequentialResult *seq, TSPParallelResult *par);

#endif
