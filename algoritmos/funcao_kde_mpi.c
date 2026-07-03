/*
 * funcao_kde_mpi.c - Kernel Density Estimation com MPI (modelo distribuído)
 * 
 * Adaptado do modelo em OpenMP para usar MPI com leitura de dados de arquivo
 * 
 * Compile: mpicc -O2 -o funcao_kde_mpi funcao_kde_mpi.c -lm
 * 
 * Uso: mpirun -np <nprocs> ./funcao_kde_mpi <arquivo_dados>
 *      Exemplo: mpirun -np 4 ./funcao_kde_mpi dados_exponencial.csv
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <sys/stat.h>
#include <mpi.h>

#define var_pi 3.14159265358979323846

/* Kernel gaussiano: K(u) = (1/sqrt(2pi)) * exp(-0.5 * u^2) */
double gaussian_kernel(double u) {
    return (1.0 / sqrt(2.0 * var_pi)) * exp(-0.5 * u * u);
}

/*
 * kde_estimar_parcial - Estima a densidade para um subconjunto de pontos
 *
 * dados       : vetor de amostras
 * n           : número de amostras
 * grid        : pontos onde a densidade será avaliada
 * count       : número de pontos a avaliar
 * h           : largura de banda (bandwidth)
 * densidade   : vetor de saída com as densidades estimadas
 */
void kde_estimar_parcial(const double *dados, int n,
                         const double *grid, int count,
                         double h, double *densidade)
{
    for (int i = 0; i < count; i++) {
        double soma = 0.0;
        for (int j = 0; j < n; j++) {
            double u = (grid[i] - dados[j]) / h;
            soma += gaussian_kernel(u);
        }
        densidade[i] = soma / (n * h);
    }
}

/* Regra de Silverman para bandwidth ótimo */
double silverman_bandwidth(const double *dados, int n) {
    double media = 0.0;
    for (int i = 0; i < n; i++) media += dados[i];
    media /= n;

    double variancia = 0.0;
    for (int i = 0; i < n; i++) {
        double d = dados[i] - media;
        variancia += d * d;
    }
    variancia /= (n - 1);
    double desvio = sqrt(variancia);

    return 1.06 * desvio * pow((double)n, -0.2);
}

int main(int argc, char *argv[]) {
    MPI_Init(&argc, &argv);

    int rank, nprocs;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &nprocs);

    // Parâmetros
    int m = 1000;          // Resolução da grade (pontos de densidade)
    int n = 0;             // Tamanho da amostra
    double h = 0.0;        // Bandwidth

    // Caminho do arquivo com os dados
    const char *input_path = (argc > 1) ? argv[1] : NULL;

    double *dados = NULL;
    double *grid = NULL;

    /* ====== PROCESSO 0: LEITURA E PREPARAÇÃO DOS DADOS ====== */
    if (rank == 0) {
        if (input_path == NULL) {
            fprintf(stderr, "Uso: mpirun -np <nprocs> %s <arquivo_dados>\n", argv[0]);
            fflush(stderr);
            MPI_Abort(MPI_COMM_WORLD, 1);
        }

        // Ler arquivo de dados
        FILE *input = fopen(input_path, "r");
        if (input == NULL) {
            perror("Erro ao abrir arquivo de entrada");
            MPI_Abort(MPI_COMM_WORLD, 1);
        }

        // Detectar tamanho do arquivo
        struct stat st;
        int capacity;
        if (fstat(fileno(input), &st) == 0) {
            capacity = (int)(st.st_size / 10) + 2048;
        } else {
            capacity = 100000;
        }

        dados = (double*)malloc(capacity * sizeof(double));
        if (dados == NULL) {
            perror("Erro ao alocar memória para dados");
            MPI_Abort(MPI_COMM_WORLD, 1);
        }

        // Ler dados
        char line[1024];
        n = 0;
        while (fgets(line, sizeof(line), input)) {
            double value;
            if (sscanf(line, "%lf", &value) == 1) {
                if (n >= capacity) {
                    capacity += 10000;
                    dados = (double*)realloc(dados, capacity * sizeof(double));
                    if (dados == NULL) {
                        perror("Erro ao realocar memória");
                        MPI_Abort(MPI_COMM_WORLD, 1);
                    }
                }
                dados[n++] = value;
            }
        }
        fclose(input);

        if (n == 0) {
            fprintf(stderr, "Erro: nenhum dado encontrado em %s\n", input_path);
            MPI_Abort(MPI_COMM_WORLD, 1);
        }

        printf("Dados lidos de %s: %d amostras\n", input_path, n);

        // Calcular bandwidth
        h = silverman_bandwidth(dados, n);

        // Encontrar min e max para criar a grade
        double min_val = dados[0];
        double max_val = dados[0];
        for (int i = 1; i < n; i++) {
            if (dados[i] < min_val) min_val = dados[i];
            if (dados[i] > max_val) max_val = dados[i];
        }
        
        min_val -= 3 * h;
        max_val += 3 * h;

        // Criar grade
        grid = (double*)malloc(m * sizeof(double));
        double range = max_val - min_val;
        for (int i = 0; i < m; i++) {
            grid[i] = min_val + (i * range) / (m - 1);
        }

        printf("Bandwidth (Silverman): %.6f\n", h);
        printf("Pontos de avaliação: %d\n", m);
        printf("Processos MPI: %d\n", nprocs);
    }

    /* ====== BROADCAST: DISTRIBUIR DADOS A TODOS OS PROCESSOS ====== */
    MPI_Bcast(&n, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&h, 1, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    // Processos 1...nprocs-1 alocam espaço para dados
    if (rank != 0) {
        dados = (double*)malloc(n * sizeof(double));
        grid = (double*)malloc(m * sizeof(double));
    }

    MPI_Bcast(dados, n, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    MPI_Bcast(grid,  m, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    /* ====== DIVIDIR PONTOS ENTRE PROCESSOS ====== */
    int base = m / nprocs;
    int resto = m % nprocs;

    // sendcounts e deslocamentos para MPI_Gatherv
    int *sendcounts = (int*)malloc(nprocs * sizeof(int));
    int *displs = (int*)malloc(nprocs * sizeof(int));
    int offset = 0;

    for (int i = 0; i < nprocs; i++) {
        sendcounts[i] = base + (i < resto ? 1 : 0);
        displs[i] = offset;
        offset += sendcounts[i];
    }

    int meu_count = sendcounts[rank];
    int meu_offset = displs[rank];

    double *densidade_local = (double*)malloc(meu_count * sizeof(double));
    double *densidade_total = NULL;
    if (rank == 0) {
        densidade_total = (double*)malloc(m * sizeof(double));
    }

    /* ====== MEDIÇÃO DE TEMPO E EXECUÇÃO DO KDE ====== */
    struct timespec t_inicio, t_fim;
    clock_gettime(CLOCK_MONOTONIC, &t_inicio);

    // Cada processo calcula seu subconjunto de pontos
    kde_estimar_parcial(dados, n, grid + meu_offset, meu_count, h, densidade_local);

    // Reunir resultados no processo 0
    MPI_Gatherv(densidade_local, meu_count, MPI_DOUBLE,
                 densidade_total, sendcounts, displs, MPI_DOUBLE,
                 0, MPI_COMM_WORLD);

    clock_gettime(CLOCK_MONOTONIC, &t_fim);
    double tempo_execucao_local = (t_fim.tv_sec - t_inicio.tv_sec) + 
                                   (t_fim.tv_nsec - t_inicio.tv_nsec) * 1e-9;

    // Obter tempo máximo entre todos os processos
    double tempo_execucao;
    MPI_Reduce(&tempo_execucao_local, &tempo_execucao, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

    /* ====== PROCESSO 0: EXIBIR RESULTADOS E SALVAR ====== */
    if (rank == 0) {
        printf("Tempo de execução: %.6f segundos\n", tempo_execucao);

        // Checksum
        double soma = 0.0;
        for (int i = 0; i < m; i++) soma += densidade_total[i];
        printf("Soma das densidades: %.6f\n", soma);

        // Construir nome do arquivo de saída
        char nome_arquivo[512];
        strcpy(nome_arquivo, input_path);
        
        // Remover extensão .csv
        char *dot = strrchr(nome_arquivo, '.');
        if (dot) *dot = '\0';
        
        // Remover path
        char *slash = strrchr(nome_arquivo, '/');
        if (slash) {
            memmove(nome_arquivo, slash + 1, strlen(slash + 1) + 1);
        }
        
        // Nome final: kde_output_<nome>_mpi.txt
        char arquivo_saida[512];
        snprintf(arquivo_saida, sizeof(arquivo_saida), "./kde_outputs/kde_output_%s_mpi.txt", nome_arquivo);

        // Salvar resultados
        FILE *f = fopen(arquivo_saida, "w");
        if (f == NULL) {
            perror("Erro ao criar arquivo de saída");
        } else {
            for (int i = 0; i < m; i++) {
                fprintf(f, "%f %f\n", grid[i], densidade_total[i]);
            }
            fclose(f);
            printf("Saída salva em %s\n", arquivo_saida);
        }

        free(densidade_total);
    }

    /* ====== LIMPEZA ====== */
    free(dados);
    free(grid);
    free(densidade_local);
    free(sendcounts);
    free(displs);

    MPI_Finalize();
    return 0;
}