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
 *  Os subproblemas são divididos de forma cíclica entre os workers a partir
 *  do índice fixo (`workerId`) e do total de threads (`threadsCount`),
 *  eliminando contadores compartilhados ou travas durante a busca. Cada worker
 *  opera exclusivamente em buffers privados e lê `CityData` apenas como
 *  consulta. A visibilidade de memória segue o contrato POSIX de
 *  `pthread_create` e `pthread_join`.
 */

/** Resultado privado e buffers de trabalho de um worker. */
typedef struct thread_info
{
    /** Melhor custo encontrado por este worker. */
    double bestCost;
    /** Rota privada com o melhor ciclo deste worker. */
    int *bestRoute;
    /** Buffer de rota utilizado durante a recursão. */
    int *route;
    /** Marcações privadas de cidades já visitadas no caminho atual. */
    bool *visited;
    /** Quantidade total de ciclos válidos avaliados pelo worker. */
    size_t routesEvaluated;
} ThreadInfo;

/**
 * Estado de execução e argumentos de um worker.
 *
 * `workerId` identifica o worker (`0` a `threadsCount - 1`) e define o ponto
 * de partida do escalonamento cíclico. `cityData` e `shared` são referências
 * não proprietárias (somente leitura na busca). Os buffers internos de `info`
 * pertencem à estrutura e são liberados por `td_destroy`.
 */
typedef struct thread_data
{
    ThreadInfo info;
    CityData *cityData;
    struct parallel_result *shared;
    /** Índice único do worker usado no particionamento cíclico de tarefas. */
    size_t workerId;
    /** Indica se o worker concluiu todo o seu conjunto de subproblemas. */
    bool completed;
} ThreadData;

/**
 * Inicializa buffers privados ausentes para execução isolada de um worker.
 * @param arg Ponteiro para `ThreadData` com `cityData` válido.
 * @return O próprio ponteiro `arg`, ou `NULL` se a entrada ou alocação falhar.
 * @note `runParallel` utiliza buffers pré-alocados antes de iniciar o cronômetro.
 */
ThreadData *thread_create(void *arg);

/**
 * Rotina de entrada compatível com `pthread_create` para busca paralela.
 *
 * Percorre os subproblemas atribuídos ciclicamente (`workerId + k * stride`),
 * atualizando apenas o estado privado em `ThreadInfo`.
 *
 * @param arg Ponteiro para `ThreadData` inicializado, incluindo `workerId` e `shared`.
 * @return Sempre `NULL`; `runParallel` valida `completed` após `pthread_join`.
 */
void *threadTsp(void *arg);

/**
 * Executa a busca exaustiva sequencial e mede o tempo monotônico gasto.
 * @param data Grafo de cidades válido (não modificado durante a busca).
 * @param sequential Estrutura pré-alocada que receberá o melhor resultado.
 * @return Total de ciclos avaliados, ou `0` em caso de entrada inválida.
 * @threadsafe Não reutilize a mesma estrutura `sequential` simultaneamente.
 */
size_t runSequential(
    CityData *data,
    struct sequential_result *sequential);

/**
 * Executa a busca exaustiva paralela com particionamento cíclico e mede o tempo.
 *
 * Cria os workers POSIX, aguarda a conclusão via `pthread_join` e consolida
 * o menor custo global a partir dos resultados privados de cada thread.
 *
 * @param data Grafo de cidades válido (acessado apenas para leitura).
 * @param parallel Estrutura reutilizável com os workers e buffers pré-alocados.
 * @return Total de ciclos avaliados, `0` para entrada inválida ou `SIZE_MAX`
 *         se ocorrer falha na criação ou sincronização de alguma thread.
 * @threadsafe Não reutilize a mesma estrutura `parallel` simultaneamente.
 */
size_t runParallel(
    CityData *data,
    struct parallel_result *parallel);

/**
 * Libera os buffers privados alocados dentro de `info`.
 * @param data Worker a limpar; aceita `NULL` com segurança.
 * @note Não libera `cityData`, `shared` nem a própria estrutura `ThreadData`.
 */
void td_destroy(ThreadData *data);

#endif
