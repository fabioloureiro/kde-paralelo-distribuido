# Trabalho - Programação Paralela e Distribuída

## Kernel Density Estimation (KDE) - Implementações Serial, Paralela e Distribuída

Este projeto implementa três versões de um algoritmo de Estimativa de Densidade por Kernel (KDE) com kernel gaussiano:

1. **Serial** - Execução sequencial (sem paralelização)
2. **Paralela** - OpenMP para compartilhamento de memória
3. **Distribuída** - MPI para computação distribuída

---

## Arquivos do Projeto

### Código Principal
- **`funcao_kde_paralela.c`** - Implementação base com suporte a compilação serial/paralela
  - Lê dados de arquivo CSV
  - Calcula bandwidth automaticamente (regra de Silverman)
  - Modo determinado em **tempo de compilação** (com/sem `-fopenmp`)
  - Salva resultados em `kde_output_<dados>_<modo>.txt`

- **`funcao_kde_mpi.c`** - Implementação com MPI para computação distribuída
  - Distribui dados entre N processos
  - Cada processo calcula um subconjunto dos pontos de avaliação
  - Usa `MPI_Bcast` para distribuir dados e `MPI_Gatherv` para reunir resultados
  - Salva resultados em `kde_output_<dados>_mpi.txt`

### Utilitários
- **`gerar_dados.c`** - Gera arquivo CSV com dados sintéticos
- **`benchmark.sh`** - Script para benchmark sequencial/paralelo
- **`benchmark_mpi.sh`** - Script para benchmark distribuído
- **`principal.sh`** - Script principal que executa toda a bateria de testes

### Dados
- **`dados_exponencial.csv`** - Dados com distribuição exponencial (50.000 amostras)
- **`dados_weibull.csv`** - Dados com distribuição Weibull (50.000 amostras)

---

## Compilação

### 1. Gerar Dados Sintéticos

```bash
gcc gerar_dados gerar_dados.c -lm
./algoritmos/gerar_dados 50000 123
```

Gera dois arquivos CSV: `dados_exponencial.csv` e `dados_weibull.csv`

### 2. Compilar Versão Serial (sem OpenMP)

```bash
gcc algoritmos/funcao_kde_paralela algoritmos/funcao_kde_paralela.c -lm
```

Verifica a versão compilada:
```bash
./algoritmos/funcao_kde_paralela algoritmos/dados_exponencial.csv
# Saída: Modo: SERIAL
```

### 3. Compilar Versão Paralela (com OpenMP)

```bash
gcc -fopenmp -o algoritmos/funcao_kde_paralela algoritmos/funcao_kde_paralela.c -lm
```

Verifica a versão compilada:
```bash
./algoritmos/funcao_kde_paralela algoritmos/dados_exponencial.csv
# Saída: Modo: PARALELO (OpenMP)
#        Threads OpenMP: 8 (ou número de cores da máquina)
```

### 4. Compilar Versão Distribuída (MPI)

```bash
mpicc -O2 -o algoritmos/funcao_kde_mpi algoritmos/funcao_kde_mpi.c -lm
```

Verifica a versão compilada:
```bash
mpirun -np 2 ./algoritmos/funcao_kde_mpi algoritmos/dados_exponencial.csv
# Saída: Processos MPI: 2
```

---

## Execução

### Versão Serial/Paralela

```bash
# Executar uma vez
./algoritmos/funcao_kde_paralela algoritmos/dados_exponencial.csv

# Saída:
# Dados lidos de dados_exponencial.csv: 50000 amostras
# Bandwidth (Silverman): 0.123456
# Modo: PARALELO (OpenMP)
# Threads OpenMP: 8
# Tempo de execução: 0.045623 segundos
# Soma das densidades: 0.999456
# Saída salva em kde_output_dados_exponencial_paralelo.txt
```

### Versão Distribuída (MPI)

```bash
# Executar com 4 processos
mpirun -np 4 ./algoritmos/funcao_kde_mpi algoritmos/dados_exponencial.csv

# Saída:
# Dados lidos de dados_exponencial.csv: 50000 amostras
# Bandwidth (Silverman): 0.123456
# Processos MPI: 4
# Tempo de execução: 0.045623 segundos
# Saída salva em kde_output_dados_exponencial_mpi.txt
```

---

## Benchmarks

### `benchmark.sh` - Paralelo/Serial

Script que executa o programa várias vezes e coleta estatísticas.

**Uso:**
```bash
./exec_pipeline/benchmark.sh <arquivo_dados> <num_execucoes> <sequencial|paralelo>
```

**Exemplos:**
```bash
# 10 execuções em modo PARALELO
./exec_pipeline/benchmark.sh dados_exponencial.csv 10 paralelo

# 5 execuções em modo SEQUENCIAL
./exec_pipeline/benchmark.sh dados_weibull.csv 5 sequencial
```

**Saída:**
- Arquivo CSV: `execucao_kde_<modo>_<dados>_<YYYYMMDD>.csv`
- Conteúdo:
  - Lista de todos os tempos de execução
  - Estatísticas: média, mínimo, máximo, desvio padrão, diferença

**Exemplo de arquivo gerado:**
```
Execução,Tempo (segundos)
1,0.045623
2,0.044521
3,0.046234
...
=== ESTATÍSTICAS ===
Número de execuções,10
Tempo médio (s),0.045412
Tempo mínimo (s),0.043000
Tempo máximo (s),0.048000
Desvio padrão (s),0.001500
Diferença max-min (s),0.005000
```

### `benchmark_mpi.sh` - Distribuído

Script para benchmark com MPI.

**Uso:**
```bash
./exec_pipeline/benchmark_mpi.sh <arquivo_dados> <num_execucoes> <num_processos>
```

**Exemplos:**
```bash
# 10 execuções com 4 processos MPI
./exec_pipeline/benchmark_mpi.sh dados_exponencial.csv 10 4

# 5 execuções com 2 processos MPI
./exec_pipeline/benchmark_mpi.sh dados_weibull.csv 5 2
```

**Saída:**
- Arquivo CSV: `execucao_kde_mpi_<dados>_<YYYYMMDD>.csv`
- Mesmo formato do `benchmark.sh`, com informação adicional de processos MPI

---

## Script Principal

### `principal.sh`

Script automatizado que executa toda a bateria de testes:

1. **Geração de dados** (20.000 amostras, semente 123)
2. **Benchmark Serial** - dados_exponencial.csv
3. **Benchmark Paralelo** - dados_exponencial.csv
4. **Benchmark MPI (4 processos)** - dados_exponencial.csv
5. **Benchmark Serial** - dados_weibull.csv
6. **Benchmark Paralelo** - dados_weibull.csv
7. **Benchmark MPI (4 processos)** - dados_weibull.csv

**Uso:**
```bash
chmod +x exec_pipeline/principal.sh && ./exec_pipeline/principal.sh
```

**O que faz:**
```bash
# Gera 50.000 amostras com semente 123
./algoritmos/gerar_dados 50000 123

# Compila versões (serial, paralela, MPI)
gcc algoritmos/funcao_kde_sequencial algoritmos/funcao_kde_paralela.c -lm
gcc -fopenmp algoritmos/funcao_kde_paralela algoritmos/funcao_kde_paralela.c -lm
mpicc algoritmos/funcao_kde_mpi algoritmos/funcao_kde_mpi.c -lm

# Executa benchmarks
./exec_pipeline/benchmark.sh dados_sinteticos/dados_exponencial.csv 1000 sequencial
./exec_pipeline/benchmark.sh dados_sinteticos/dados_exponencial.csv 1000 paralelo
./exec_pipeline/benchmark_mpi.sh dados_sinteticos/dados_exponencial.csv 1000 4

./exec_pipeline/benchmark.sh dados_sinteticos/dados_weibull.csv 1000 sequencial
./exec_pipeline/benchmark.sh dados_sinteticos/dados_weibull.csv 1000 paralelo
./exec_pipeline/benchmark_mpi.sh dados_sinteticos/dados_weibull.csv 1000 4

# Gera relatório final
```

**Saída esperada:**
- Vários arquivos CSV com resultados
- Relatório consolidado com comparação de performance
- Análise de speedup entre versões

---

## Interpretação dos Resultados

### Tempo Médio
Média aritmética de todos os tempos coletados. Representa o desempenho típico.

### Tempo Mínimo/Máximo
Melhor e pior caso observado. Diferença grande indica instabilidade.

### Desvio Padrão
Medida de variabilidade. Menor = mais consistente.

### Diferença (max-min)
Amplitude de variação. Importante para avaliar consistência.

### Speedup
Relação entre tempo serial e tempo paralelo:
```
Speedup = Tempo_Serial / Tempo_Paralelo
```

Idealmente próximo ao número de processadores/processos.

---

##  Notas Importantes

1. **Bandwidth Silverman**: Calculado automaticamente em tempo de execução
   - Fórmula: `h = 1.06 * σ * n^(-0.2)`
   - Otimiza a suavização dos dados

2. **Grade de Pontos**: 1000 pontos de avaliação por padrão
   - Distribuída uniformemente entre min e max dos dados
   - Com margem de 3h nas bordas

3. **Kernel Gaussiano**: `K(u) = (1/√(2π)) * exp(-0.5 * u²)`
   - Aplicado em cada ponto de avaliação
   - Calcula distância para todas as amostras

4. **Nomenclatura de Arquivos de Saída:**
   - Serial: `kde_output_<dados>_sequencial.txt`
   - Paralelo: `kde_output_<dados>_paralelo.txt`
   - MPI: `kde_output_<dados>_mpi.txt`


---

## Referências

- OpenMP: https://www.openmp.org/
- MPI: https://www.open-mpi.org/
- KDE: https://en.wikipedia.org/wiki/Kernel_density_estimation