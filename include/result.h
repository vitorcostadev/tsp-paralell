#ifndef RESULT_H
#define RESULT_H

#include <stdbool.h>
#include <time.h>

#include "thread.h"

/**
 * @file result.h
 * @brief Estruturas, buffers e ciclo de vida das buscas sequencial e paralela.
 *
 * Gerencia a memória dos resultados e dos vetores auxiliares de cada execução.
 * Os campos `start` e `end` registram apenas o tempo de processamento da busca,
 * desconsiderando etapas de alocação e liberação de memória.
 */

/**
 * @brief Estado e buffers reutilizáveis da busca sequencial.
 *
 * Armazena o menor custo (`bestCost`), a melhor rota (`bestRoute`) e os
 * vetores de trabalho (`route` e `visited`). A estrutura é proprietária dos
 * buffers alocados e pode ser reutilizada em múltiplas chamadas a
 * `runSequential`, que reinicializa os dados automaticamente.
 */
typedef struct sequential_result
{
    /** Instantes de início e término da execução sequencial. */
    struct timespec start, end;

    /** Menor custo total encontrado na execução atual. */
    double bestCost;
    /** Melhor ciclo encontrado (`bestRoute`) e buffer temporário da recursão (`route`), sem repetir a origem. */
    int *bestRoute, *route;
    /** Vetor de controle que indica quais cidades já foram visitadas na rota atual. */
    bool *visited;

} TSPSequentialResult;

/**
 * @brief Estado compartilhado e resultados da busca paralela.
 *
 * Centraliza os descritores de threads (`threads`), os buffers privados de cada
 * worker (`threadsData`) e o resultado global consolidado após a sincronização.
 * O campo `nextCity` funciona como índice compartilhado dos subproblemas
 * (primeira cidade após a origem `0`), sendo reinicializado por `runParallel`
 * e não devendo ser alterado externamente durante a execução.
 */
typedef struct parallel_result
{
    /** Instantes de início e término da execução paralela. */
    struct timespec start, end;
    /** Vetor de identificadores das threads POSIX criadas. */
    pthread_t *threads;
    /** Vetor com o estado e os buffers privados de cada worker. */
    ThreadData *threadsData;

    /** Menor custo global encontrado após consolidar todos os workers. */
    double bestCost;
    /** Melhor ciclo global encontrado (índices de `0` a `N - 1`, sem repetir a origem). */
    int *bestRoute;
    /** Quantidade efetiva de workers utilizados na execução. */
    size_t threadsCount;
    /** Índice compartilhado da próxima cidade inicial a ser distribuída entre os workers. */
    size_t nextCity;

} TSPParallelResult;

/**
 * @brief Aloca e inicializa a estrutura de resultado sequencial.
 *
 * @param cityCount Quantidade de cidades do problema (deve ser maior que zero).
 * @return Ponteiro para a estrutura inicializada, ou `NULL` se `cityCount == 0`
 *         ou houver falha de alocação.
 * @note O chamador torna-se proprietário do retorno e deve liberá-lo com `tsps_destroy`.
 */
TSPSequentialResult *tsps_init(size_t cityCount);

/**
 * @brief Aloca e inicializa a estrutura de resultado paralela e seus workers.
 *
 * @param cityCount Quantidade de cidades do problema (deve ser pelo menos 2).
 * @param threadCount Quantidade solicitada de workers (zero é inválido; valores
 *                    acima de `cityCount - 1` são limitados a esse máximo).
 * @return Ponteiro para a estrutura inicializada, ou `NULL` para argumentos
 *         inválidos ou falha de alocação.
 * @note O chamador torna-se proprietário do retorno e deve liberá-lo com `tspp_destroy`.
 */
TSPParallelResult *tspp_init(size_t cityCount, size_t threadCount);

/**
 * @brief Libera a estrutura de resultado sequencial e seus buffers internos.
 *
 * @param result Resultado a liberar (aceita `NULL` com segurança).
 */
void tsps_destroy(TSPSequentialResult *result);

/**
 * @brief Libera a estrutura de resultado paralela, os workers e seus buffers privados.
 *
 * @param result Resultado a liberar (aceita `NULL`; todas as threads devem ter
 *               sido encerradas antes desta chamada).
 */
void tspp_destroy(TSPParallelResult *result);

/**
 * @brief Libera simultaneamente os resultados sequencial e paralelo.
 *
 * @param seq Resultado sequencial a liberar (aceita `NULL`).
 * @param par Resultado paralelo a liberar (aceita `NULL`; não deve haver workers ativos).
 */
void rdestroy(TSPSequentialResult *seq, TSPParallelResult *par);

#endif
