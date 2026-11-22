#ifndef UTILS_H
#define UTILS_H

#include <time.h>

#include "distance.h"

/** @file utils.h
 *  @brief Medição, apresentação e exportação dos resultados do TSP.
 */

/**
 * Calcula o intervalo entre dois timestamps monotônicos.
 * @param start Instante inicial.
 * @param end Instante final.
 * @return Diferença em segundos; pode ser negativa se os argumentos forem
 *         invertidos.
 */
double get_elapsed_time(struct timespec start, struct timespec end);

/**
 * Calcula speedup como tempo sequencial dividido pelo paralelo.
 * @param sequential_time Tempo sequencial positivo, em segundos.
 * @param parallel_time Tempo paralelo positivo, em segundos.
 * @return Razão dos tempos, ou `0.0` se algum valor for inválido.
 */
double calculate_speedup(double sequential_time, double parallel_time);

/**
 * Calcula eficiência como speedup dividido pelo número de workers.
 * @param speedup Speedup não negativo.
 * @param processor_count Quantidade positiva de workers.
 * @return Eficiência, ou `0.0` para entrada inválida.
 */
double calculate_efficiency(double speedup, int processor_count);

/**
 * Imprime coordenadas e a matriz euclidiana em stdout.
 * @param cityData Dados com coordenadas e distâncias válidos.
 * @param cityCount Limite de cidades a imprimir.
 * @note Erros de entrada são reportados em stderr e não encerram o processo.
 */
void print_matrix(CityData *cityData, unsigned cityCount);

/**
 * Imprime custo, rota e tempo de um resultado.
 * @param title Título da seção.
 * @param best_cost Custo da melhor rota.
 * @param best_route Rota com índices baseados em zero.
 * @param execution_time Tempo em segundos.
 * @param cityCount Quantidade de cidades na rota.
 */
void print_result(
    const char *title,
    double best_cost,
    int best_route[],
    double execution_time,
    unsigned cityCount);

/**
 * Exporta uma rota para CSV com as colunas `order,city`.
 * @param route Rota com índices baseados em zero.
 * @param filename Caminho de destino; o diretório pai deve existir.
 * @param cityCount Quantidade de posições a exportar.
 */
void export_route(const int route[], const char *filename, unsigned cityCount);

/**
 * Exporta coordenadas para `output/cities.csv`, criando `output/` quando
 * necessário.
 * @param cityData Dados com coordenadas válidas.
 * @param cityCount Limite de cidades a exportar.
 */
void export_coordinates(CityData *cityData, unsigned cityCount);

/**
 * Exporta a matriz para `output/distances.csv`, criando `output/` quando
 * necessário.
 * @param cityData Dados com matriz válida.
 * @param cityCount Limite de cidades e linhas a exportar.
 */
void export_cityDatas(CityData *cityData, unsigned cityCount);

#endif
