#!/usr/bin/env bash
set -euo pipefail

BIN="${BIN:-./tsp}"
MAX_N=""
RUNS="${RUNS:-5}"
OUT_FILE="resultados_benchmark.txt"
EXTRA_ARGS=()

uso() {
    echo "Uso: $0 <N_MAX>=2 [RUNS] [ARQUIVO_SAIDA] [OPCOES_EXTRAS...]"
    echo "  ou: $0 <N_MAX>=2 [--runs <QTD>] [--out <ARQUIVO>] [OPCOES_EXTRAS...]"
    echo ""
    echo "Exemplos:"
    echo "  $0 8 5"
    echo "  $0 8 10 resultados.txt"
    echo "  $0 13 --runs 5 --out resultados.txt"
    exit 1
}

if [[ $# -lt 1 ]]; then
    uso
fi

if ! [[ "$1" =~ ^[0-9]+$ ]] || [[ "$1" -lt 2 ]]; then
    echo "Erro: <N_MAX> deve ser um número inteiro maior ou igual a 2." >&2
    uso
fi
MAX_N="$1"
shift

POSITIONAL=()
while [[ $# -gt 0 ]]; do
    case "$1" in
        -r|--runs)
            if [[ $# -lt 2 ]] || ! [[ "$2" =~ ^[1-9][0-9]*$ ]]; then
                echo "Erro: --runs exige um número inteiro positivo (>= 1)." >&2
                exit 1
            fi
            RUNS="$2"
            shift 2
            ;;
        --runs=*)
            VAL="${1#*=}"
            if ! [[ "$VAL" =~ ^[1-9][0-9]*$ ]]; then
                echo "Erro: --runs exige um número inteiro positivo (>= 1)." >&2
                exit 1
            fi
            RUNS="$VAL"
            shift
            ;;
        -o|--out)
            if [[ $# -lt 2 ]]; then
                echo "Erro: --out exige o nome do arquivo de saída." >&2
                exit 1
            fi
            OUT_FILE="$2"
            shift 2
            ;;
        --out=*)
            OUT_FILE="${1#*=}"
            shift
            ;;
        -h|--help)
            uso
            ;;
        *)
            POSITIONAL+=("$1")
            shift
            ;;
    esac
done

idx=0
if [[ ${#POSITIONAL[@]} -gt $idx ]]; then
    if [[ "${POSITIONAL[$idx]}" =~ ^[1-9][0-9]*$ ]]; then
        RUNS="${POSITIONAL[$idx]}"
        idx=$((idx + 1))
    fi
fi

if [[ ${#POSITIONAL[@]} -gt $idx ]] && [[ "${POSITIONAL[$idx]}" != -* ]]; then
    OUT_FILE="${POSITIONAL[$idx]}"
    idx=$((idx + 1))
fi

while [[ ${#POSITIONAL[@]} -gt $idx ]]; do
    EXTRA_ARGS+=("${POSITIONAL[$idx]}")
    idx=$((idx + 1))
done

if [[ ! -x "$BIN" ]]; then
    echo "Erro: executável '$BIN' não encontrado ou sem permissão de execução." >&2
    echo "Compile o projeto antes de executar o benchmark." >&2
    exit 1
fi

: > "$OUT_FILE"

for ((n = 2; n <= MAX_N; n++)); do
    echo "Executando N = ${n}/${MAX_N} (runs = ${RUNS})..."
    {
        echo "=================================================="
        echo "## N = ${n} (runs = ${RUNS})"
        echo "=================================================="
        "$BIN" --N "$n" --runs "$RUNS" "${EXTRA_ARGS[@]}"
        echo ""
    } >> "$OUT_FILE"
done

echo "Concluído! Resultados salvos em: ${OUT_FILE}"