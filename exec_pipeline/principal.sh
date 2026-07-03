#!/bin/bash

###############################################################################
# principal.sh - Script Principal para Benchmarking de KDE
# 
# Este script executa a bateria completa de testes:
# 1. Gera dados sintéticos (20.000 amostras, semente 123)
# 2. Compila as três versões (serial, paralela, MPI)
# 3. Executa benchmarks em todos os modos para ambos os conjuntos de dados
#
# Uso: ./principal.sh
###############################################################################

set -e  # Parar em caso de erro

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Configurações
NUM_SAMPLES=20000
SEED=123
NUM_EXECUCOES_BENCHMARK=1000  # número de iterações para cada benchmark
NUM_PROCESSOS_MPI=4

echo -e "${BLUE}═══════════════════════════════════════════════════════════════${NC}"
echo -e "${BLUE}  Script Principal - Benchmarking de KDE (Serial/Paralelo/MPI)${NC}"
echo -e "${BLUE}═══════════════════════════════════════════════════════════════${NC}"
echo ""

###############################################################################
# Fase 1: Geração de Dados
###############################################################################
echo -e "${YELLOW}[FASE 1] Gerando dados sintéticos...${NC}"
echo "  • Amostras: $NUM_SAMPLES"
echo "  • Semente: $SEED"
echo ""

if [ ! -f ./algoritmos/gerar_dados ]; then
    echo -e "${YELLOW}  Compilando gerar_dados...${NC}"
    gcc -O2 -o ./algoritmos/gerar_dados ./algoritmos/gerar_dados.c -lm
    echo -e "${GREEN}  ✓ gerar_dados compilado com sucesso${NC}"
fi

./algoritmos/gerar_dados $NUM_SAMPLES $SEED
echo -e "${GREEN}  ✓ Dados gerados: dados_exponencial.csv e dados_weibull.csv${NC}"
echo ""

###############################################################################
# Fase 2: Compilação das Versões
###############################################################################
echo -e "${YELLOW}[FASE 2] Compilando versões...${NC}"
echo ""

# Versão Serial
echo -e "${YELLOW}  Compilando versão SERIAL...${NC}"
gcc -O2 -o ./algoritmos/funcao_kde_sequencial ./algoritmos/funcao_kde_paralela.c -lm
echo -e "${GREEN}  ✓ Versão SERIAL compilada (sem -fopenmp)${NC}"
echo ""

# Versão Paralela
echo -e "${YELLOW}  Compilando versão PARALELA (OpenMP)...${NC}"
gcc -O2 -fopenmp -o ./algoritmos/funcao_kde_paralela ./algoritmos/funcao_kde_paralela.c -lm
echo -e "${GREEN}  ✓ Versão PARALELA compilada (com -fopenmp)${NC}"
echo ""

# Versão MPI
echo -e "${YELLOW}  Compilando versão DISTRIBUÍDA (MPI)...${NC}"
mpicc -O2 -o ./algoritmos/funcao_kde_mpi ./algoritmos/funcao_kde_mpi.c -lm
echo -e "${GREEN}  ✓ Versão DISTRIBUÍDA compilada (mpicc)${NC}"
echo ""

# Dar permissão de execução aos scripts de benchmark
chmod +x ./exec_pipeline/benchmark.sh ./exec_pipeline/benchmark_mpi.sh

###############################################################################
# Fase 3: Benchmarks
###############################################################################
echo -e "${YELLOW}[FASE 3] Executando benchmarks...${NC}"
echo "  • Execuções por benchmark: $NUM_EXECUCOES_BENCHMARK"
echo "  • Processos MPI: $NUM_PROCESSOS_MPI"
echo ""

# ============================================================================
# 3.1 - Benchmarks com dados_exponencial.csv
# ============================================================================
echo -e "${BLUE}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
echo -e "${BLUE}Benchmarks com: dados_exponencial.csv${NC}"
echo -e "${BLUE}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
echo ""

# Benchmark Serial - dados_exponencial.csv
echo -e "${YELLOW}  [1/6] Benchmark SERIAL - dados_exponencial.csv...${NC}"
./exec_pipeline/benchmark.sh ./dados_sinteticos/dados_exponencial.csv $NUM_EXECUCOES_BENCHMARK sequencial
echo -e "${GREEN}  ✓ Concluído${NC}"
echo ""

# Benchmark Paralelo - dados_exponencial.csv
echo -e "${YELLOW}  [2/6] Benchmark PARALELO - dados_exponencial.csv...${NC}"
./exec_pipeline/benchmark.sh ./dados_sinteticos/dados_exponencial.csv $NUM_EXECUCOES_BENCHMARK paralelo
echo -e "${GREEN}  ✓ Concluído${NC}"
echo ""

# Benchmark MPI - dados_exponencial.csv
echo -e "${YELLOW}  [3/6] Benchmark MPI (${NUM_PROCESSOS_MPI} processos) - dados_exponencial.csv...${NC}"
./exec_pipeline/benchmark_mpi.sh ./dados_sinteticos/dados_exponencial.csv $NUM_EXECUCOES_BENCHMARK $NUM_PROCESSOS_MPI
echo -e "${GREEN}  ✓ Concluído${NC}"
echo ""

# ============================================================================
# 3.2 - Benchmarks com dados_weibull.csv
# ============================================================================
echo -e "${BLUE}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
echo -e "${BLUE}Benchmarks com: dados_weibull.csv${NC}"
echo -e "${BLUE}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
echo ""

# Benchmark Serial - dados_weibull.csv
echo -e "${YELLOW}  [4/6] Benchmark SERIAL - dados_weibull.csv...${NC}"
./exec_pipeline/benchmark.sh ./dados_sinteticos/dados_weibull.csv $NUM_EXECUCOES_BENCHMARK sequencial
echo -e "${GREEN}  ✓ Concluído${NC}"
echo ""

# Benchmark Paralelo - dados_weibull.csv
echo -e "${YELLOW}  [5/6] Benchmark PARALELO - dados_weibull.csv...${NC}"
./exec_pipeline/benchmark.sh ./dados_sinteticos/dados_weibull.csv $NUM_EXECUCOES_BENCHMARK paralelo
echo -e "${GREEN}  ✓ Concluído${NC}"
echo ""

# Benchmark MPI - dados_weibull.csv
echo -e "${YELLOW}  [6/6] Benchmark MPI (${NUM_PROCESSOS_MPI} processos) - dados_weibull.csv...${NC}"
./exec_pipeline/benchmark_mpi.sh ./dados_sinteticos/dados_weibull.csv $NUM_EXECUCOES_BENCHMARK $NUM_PROCESSOS_MPI
echo -e "${GREEN}  ✓ Concluído${NC}"
echo ""

###############################################################################
# Fase 4: Relatório Final
###############################################################################
echo -e "${BLUE}═══════════════════════════════════════════════════════════════${NC}"
echo -e "${BLUE}  EXECUÇÃO CONCLUÍDA COM SUCESSO${NC}"
echo -e "${BLUE}═══════════════════════════════════════════════════════════════${NC}"
echo ""

echo -e "${GREEN}Resultados salvos nos seguintes arquivos CSV:${NC}"
echo ""

# Lista todos os arquivos CSV gerados
echo "  Exponencial:"
ls -1 execucao_kde_*dados_exponencial*.csv 2>/dev/null | while read f; do
    echo "    • $f"
done
echo ""

echo "  Weibull:"
ls -1 execucao_kde_*dados_weibull*.csv 2>/dev/null | while read f; do
    echo "    • $f"
done
echo ""

echo -e "${GREEN}Arquivos de saída da estimativa de densidade:${NC}"
ls -1 kde_output*.txt 2>/dev/null | while read f; do
    echo "    • $f"
done
echo ""


echo -e "${GREEN}✓ Script finalizado em $(date)${NC}"