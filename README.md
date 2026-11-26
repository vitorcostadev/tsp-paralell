# Problema do Caixeiro Viajante (PSV)

Implementação em C do problema do caixeiro viajante utilizando threads para
otimizar a busca pela melhor rota, utilizando a busca exaustiva.

Trabalho para o seminário da disciplina de Organização de Computadores da
UNIVALI, que visa avaliar as acelerações e eficiências da implementação do
paralelismo.

## Funcionalidades

Definir a melhor rota possível dentre todas as cidades geradas, uma "melhor
rota" possível é aquela que:

- Começa na cidade inicial.
- Percorre todas as outras cidades apenas uma vez.
- Retorna para a cidade inicial.

A rota final será a que percorreu a menor distância dentre todas as candidatas.
O programa executa a busca de forma sequencial e paralela e compara os
resultados encontrados.

## Requisitos

- Clang.
- Python, (opcional, consulte os `requirements.txt`).
- Doxygen (opcional, para gerar a documentação)

O projeto utiliza C11 e pthreads. O Clang é o compilador padrão, mas pode ser
substituído pela variável de ambiente `CC`.

## Compilação

No diretório do projeto, execute:

```bash
./build.sh
```

O executável será criado como `tsp`. Para escolher outro caminho:

```bash
./build.sh /tmp/tsp
```

Para utilizar outro compilador:

```bash
CC=gcc ./build.sh
```

Também é possível compilar com CMake:

```bash
cmake -S . -B build
cmake --build build
```

## Execução

O número de cidades é obrigatório. A quantidade de threads e a seed são
opcionais:

```bash
./tsp --N 5
./tsp --N 5 --threads 2 --seed 10 --runs 5
```

Também é possível utilizar as opções curtas:

```bash
./tsp -n 5 -t 2 -s 10
```

Quando a quantidade de threads não é informada, o programa utiliza `N / 2`.
O número de threads é limitado a `N - 1`. `--runs` repete o benchmark após
uma execução de aquecimento e informa média e desvio padrão; seu padrão é 1.
Use `--verbose` para imprimir coordenadas e a matriz de distâncias.
As cidades são geradas aleatoriamente em uma área de `100 x 100`. A seed
permite repetir a mesma geração de cidades.

Ao final da execução, são exibidos:

- A matriz de distâncias (somente com `--verbose`).
- A melhor rota.
- O tempo de cada execução.
- O speedup e a eficiência.
- A validação entre os resultados sequencial e paralelo.

## Testes

Para compilar e executar todos os testes:

```bash
./run.sh
```

O compilador pode ser substituído pela variável `CC`:

```bash
CC=gcc ./run.sh
```

Para executar os testes registrados no CTest:

```bash
ctest --test-dir build --output-on-failure
```

Os testes verificam a criação das estruturas, a geração da matriz de
distâncias, a busca exaustiva, a execução com threads, os cálculos de speedup
e eficiência e a exportação dos arquivos CSV.

## Gráficos

Após executar o programa, os arquivos CSV serão criados na pasta `output/`:

```text
output/
├── cities.csv
├── distances.csv
├── sequential_route.csv
└── parallel_route.csv
```

Instale as dependências Python:

```bash
python3 -m pip install -r requirements.txt
```

Para gerar os gráficos das duas rotas:

```bash
python3 scripts/plot.py
```

Para mostrar somente as rotas, sem as arestas das distâncias:

```bash
python3 scripts/plot.py --route-only
```

Para indicar a unidade dos eixos:

```bash
python3 scripts/plot.py --route-only --axis-unit km
```

## Estrutura do projeto

```text
.
├── include/       # Declarações das estruturas e funções
├── src/           # Implementações em C
├── scripts/       # Ferramentas para gerar os gráficos
├── tests/         # Testes
├── build.sh       # Compilação da aplicação
├── run.sh         # Execução dos testes
└── main.c         # Ponto de entrada da aplicação
```

## Licença

Este projeto está disponível sob a licença [MIT](LICENSE).
