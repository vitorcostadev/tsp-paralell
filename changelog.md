# Changelog

## 2026-11-21 - Updated the scripts

- Alinhado [build.sh](build.sh) ao perfil otimizado do CMake com `-O3`.
- Alinhado [run.sh](run.sh) ao mesmo perfil de compilação e mantidos os
  `assert` ativos nos testes com `-UNDEBUG`.
- Mantidos os caminhos da estrutura atual: fontes em `src/` e headers em
  `include/`.

## 2026-11-21

- Corrigida a posse de memória dos dados das threads:
  - buffers de rota, melhor rota e cidades visitadas são preparados antes da
    janela cronometrada;
  - `td_destroy` libera somente buffers pertencentes à thread e não libera o
    `CityData` compartilhado;
  - removidos os VLAs da execução paralela.
- Alterado o particionamento paralelo para usar um contador atômico de próxima
  cidade, reduzindo o desbalanceamento entre threads e as atualizações
  frequentes de resultados compartilhados.
- Mantida somente uma orientação de cada ciclo TSP simétrico, reduzindo as
  rotas avaliadas pela metade tanto na execução sequencial quanto na paralela.
- Limitado o número de threads a `N - 1` e adicionada validação de `N`,
  quantidade de execuções e falhas de alocação.
- Adicionado o benchmark com `--runs`, execução de aquecimento, média e
  desvio padrão dos tempos; a matriz agora só é impressa com `--verbose`.
- Padronizados os diretórios atuais `src/` e `include/` em `main.c`, CMake,
  scripts de build e testes.
- Configurado o perfil CMake padrão como `Release`, com `-O3`; os testes
  mantêm `assert` ativo com `-UNDEBUG`.
- Atualizada a documentação de compilação, execução e estrutura do projeto.
- Atualizados os testes para a nova contagem de rotas e para a limpeza segura
  de recursos.

### Verificação

- `./run.sh`: todos os testes de integração passaram.
- `cmake -S . -B /tmp/tsp-build-validated && cmake --build /tmp/tsp-build-validated`
- `ctest --test-dir /tmp/tsp-build-validated --output-on-failure`: 4/4 testes
  passaram.
- Executável validado com `--N 5 --threads 99 --runs 3`, incluindo limitação
  automática para `N - 1` threads e equivalência dos resultados.
