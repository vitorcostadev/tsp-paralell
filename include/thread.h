#ifndef THREAD_H
#define THREAD_H

#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>

#include "distance.h"

struct sequential_result;
struct parallel_result;

/** @file thread.h
 *  @brief Workers POSIX e execução paralela da busca TSP.
 *
 *  Cada worker mantém buffers privados e lê o `CityData` compartilhado apenas
 *  durante a busca. A criação e a sincronização seguem o contrato POSIX de
 *  `pthread_create` e `pthread_join`.
 */

/** Resultado privado e buffers de trabalho de um worker. */
typedef struct thread_info
{
    /** Melhor custo encontrado por este worker. */
    double bestCost;
    /** Rota privada com o melhor ciclo deste worker. */
    int *bestRoute;
    /** Rota usada durante a recursão. */
    int *route;
    /** Marcações privadas de cidades visitadas. */
    bool *visited;
    /** Quantidade de ciclos aceitos pelo worker. */
    size_t routesEvaluated;
    /** Faixa legada; o escalonamento atual usa a fila atômica compartilhada. */
    size_t firstCity, finalCity;
} ThreadInfo;

/**
 * Argumento e estado de execução de um worker.
 *
 * `cityData` e `shared` são referências não proprietárias. Os buffers em
 * `info` pertencem ao objeto e são liberados por `td_destroy`.
 */
typedef struct thread_data
{
    ThreadInfo info;
    CityData *cityData;
    struct parallel_result *shared;
    bool completed;
} ThreadData;

/**
 * Inicializa buffers ausentes para uso standalone.
 * @param arg `ThreadData` com `cityData` válido.
 * @return O mesmo ponteiro, ou `NULL` para argumento inválido/falha.
 * @note `runParallel` pré-aloca os buffers antes de iniciar a cronometragem.
 */
ThreadData *thread_create(void *arg);

/**
 * Rotina compatível com `pthread_create` que processa subproblemas.
 * @param arg `ThreadData` totalmente inicializado, incluindo `shared`.
 * @return Sempre `NULL`, `runParallel` verifica `completed` após o join.
 */
void *threadTsp(void *arg);

/**
 * Executa a busca sequencial e registra tempo monotônico.
 * @param data Dados completos, não modificados durante a busca.
 * @param sequential Resultado a reinicializar e preencher.
 * @return Ciclos avaliados, ou `0` para entrada inválida.
 * @threadsafe Não reutilize o mesmo resultado concorrentemente.
 */
size_t runSequential(
    CityData *data,
    struct sequential_result *sequential);

/**
 * Executa a busca concorrente e registra tempo monotônico.
 * @param data Dados completos, somente leitura durante a busca.
 * @param parallel Resultado e fila de workers a reutilizar.
 * @return Total de ciclos, `0` para entrada inválida ou `SIZE_MAX` se criação
 *         ou sincronização de thread falhar.
 * @threadsafe Não reutilize o mesmo resultado concorrentemente.
 */
size_t runParallel(
    CityData *data,
    struct parallel_result *parallel);

/**
 * Libera buffers pertencentes ao worker.
 * @param data Worker a limpar; aceita `NULL`.
 * @note Não libera `cityData`, `shared` nem o próprio `ThreadData`.
 */
void td_destroy(ThreadData *data);

#endif
