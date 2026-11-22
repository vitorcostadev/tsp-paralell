#ifndef DISTANCE_H
#define DISTANCE_H

#include <stdbool.h>
#include <stddef.h>

/** @file distance.h
 *  @brief Modelagem das cidades e avaliação de rotas TSP euclidianas.
 *
 *  Os índices de cidade são baseados em zero. A matriz de distâncias é
 *  armazenada em ordem de linhas, usando `capacity` como stride. Para os
 *  dados gerados por `generateEuclidianDistances`, a matriz é simétrica e
 *  representa um TSP completo não direcionado.
 */

/** Número inicial de linhas e colunas reservadas na matriz de distâncias. */
#define INITIAL_CAPACITY 13

/** Coordenada cartesiana de uma cidade. */
typedef struct coordinate
{
    float x;
    float y;
} Coordinate;

/**
 * Vetor dinâmico de coordenadas e matriz de custos.
 *
 * `coordinates` e `distances` pertencem à estrutura e são liberados por
 * `destroy`. A matriz usa `distances[i * capacity + j]`, mesmo quando
 * `size` é menor que `capacity`.
 */
typedef struct city_data
{
    Coordinate *coordinates;
    float *distances;

    /** Quantidade atual de cidades válidas. */
    size_t size;
    /** Quantidade de cidades que cabe sem redimensionamento. */
    size_t capacity;
} CityData;

/**
 * Cria um conjunto de cidades vazio.
 *
 * @return Estrutura alocada, ou `NULL` quando uma alocação falhar.
 * @ownership O chamador passa a ser proprietário do retorno e deve usar
 *            `destroy`, inclusive quando não adicionar cidades.
 */
CityData *create(void);

/**
 * Adiciona uma cópia de uma coordenada ao final do conjunto.
 *
 * Se necessário, a capacidade é ampliada. A matriz de distâncias não é
 * recalculada automaticamente; chame `generateEuclidianDistances` depois de
 * concluir as inserções.
 *
 * @param data Conjunto que receberá a cidade.
 * @param coordinate Coordenada de entrada, não é retida pela função.
 * @return `true` em caso de sucesso, `false` para entrada inválida ou falha
 *         de alocação.
 */
bool add(CityData *data, Coordinate *coordinate);

/**
 * Remove uma cidade e desloca as posteriores para preencher o índice.
 *
 * A operação invalida índices anteriores e exige uma nova geração da matriz
 * de distâncias antes de calcular rotas.
 *
 * @param data Conjunto do qual a cidade será removida.
 * @param index Índice baseado em zero da cidade.
 * @return `true` em caso de sucesso, `false` se a entrada for inválida.
 */
bool rm(CityData *data, size_t index);

/**
 * Gera a matriz completa de distâncias euclidianas.
 *
 * O resultado é simétrico, tem diagonal zero e usa a capacidade atual como
 * stride. A função deve ser chamada após inserir ou remover cidades.
 *
 * @param data Conjunto cujas coordenadas serão usadas.
 * @return `true` em caso de sucesso, `false` para entrada inválida.
 */
bool generateEuclidianDistances(CityData *data);

/**
 * Calcula o custo de um ciclo, incluindo o retorno à cidade inicial.
 *
 * @param data Conjunto com uma matriz válida para as cidades usadas.
 * @param route Permutação de `0` a `data->size - 1`.
 * @return Custo total, ou `0.0` para conjunto/matriz inválidos.
 * @pre `route` deve apontar para pelo menos `data->size` índices válidos.
 */
double calculateCost(CityData *data, int route[]);

/**
 * Explora recursivamente as permutações e atualiza a melhor rota.
 *
 * A chamada normal fixa `route[0] = 0` e começa com `position = 1`.
 * Quando `data->size > 2`, ciclos reversos são descartados pela restrição
 * `route[1] < route[data->size - 1]`, válida para a matriz simétrica gerada
 * por `generateEuclidianDistances`.
 *
 * @param data Conjunto com matriz de distâncias válida.
 * @param position Próxima posição de `route` a preencher.
 * @param route Buffer de trabalho com pelo menos `data->size` elementos.
 * @param visited Buffer booleano com pelo menos `data->size` elementos.
 * @param bestCost Entrada/saída do menor custo encontrado.
 * @param bestRoute Saída com a melhor rota, deve ter `data->size` elementos.
 * @return Quantidade de ciclos aceitos e avaliados.
 * @pre Os buffers, ponteiros e `position` devem ser compatíveis com `data`.
 */
size_t generatePermutations(
    CityData *data,
    int position,
    int route[],
    bool visited[],
    double *bestCost,
    int bestRoute[]);

/**
 * Libera toda a memória pertencente a um conjunto de cidades.
 * @param data Estrutura criada por `create`, aceita `NULL`.
 */
void destroy(CityData *data);

#endif
