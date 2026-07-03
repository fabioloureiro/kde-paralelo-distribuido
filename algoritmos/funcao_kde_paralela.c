/*
 * funcao_kde_paralela_final.c - Kernel Density Estimation com suporte a OpenMP
 * 
 * O tipo de execução (paralelo vs serial) é definido em TEMPO DE COMPILAÇÃO
 * 
 * Compile com OpenMP (modo PARALELO):  gcc -fopenmp -o funcao_kde_paralela funcao_kde_paralela.c -lm
 * Compile sem OpenMP (modo SERIAL):    gcc -o funcao_kde_paralela funcao_kde_paralela.c -lm
 *
 * Uso: ./funcao_kde_paralela_final <arquivo_dados>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <sys/stat.h>
#include <stdbool.h>

#ifdef _OPENMP
  #include <omp.h>
#endif

#define var_pi 3.14159265358979323846

/* Kernel gaussiano: K(u) = (1/sqrt(2pi)) * exp(-0.5 * u^2) */
double gaussian_kernel(double u) {
    return (1.0 / sqrt(2.0 * var_pi)) * exp(-0.5 * u * u);
}

/*
 * kde_estimar - Estima a densidade em cada ponto de avaliação
 *
 * dados       : vetor de amostras
 * n           : número de amostras
 * grid        : pontos onde a densidade será avaliada
 * m           : número de pontos de avaliação
 * h           : largura de banda (bandwidth)
 * densidade   : vetor de saída com as densidades estimadas
 * usar_paralelo : 1 para paralelo (OpenMP), 0 para serial
 */
void kde_estimar(const double *dados, int n,
                 const double *grid, int m,
                 double h, double *densidade,
                 int usar_paralelo)
{
    if (usar_paralelo) {
        #pragma omp parallel for
        for (int i = 0; i < m; i++) {
            double soma = 0.0;
            for (int j = 0; j < n; j++) {
                double u = (grid[i] - dados[j]) / h;
                soma += gaussian_kernel(u);
            }
            densidade[i] = soma / (n * h);
        }
    } else {
        /* Versão serial (sem OpenMP) */
        for (int i = 0; i < m; i++) {
            double soma = 0.0;
            for (int j = 0; j < n; j++) {
                double u = (grid[i] - dados[j]) / h;
                soma += gaussian_kernel(u);
            }
            densidade[i] = soma / (n * h);
        }
    }
}

/* Regra de Silverman para bandwidth ótimo  h = 1.06 * sigma * n^{-1/5} */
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
    // Parâmetros de simulação
    int n = 0;             // Tamanho da amostra; será definido pela quantidade de valores lidos do arquivo
    int m = 1000;          // Resolução da grade (pontos de densidade)
    double h = 0.0;        // Bandwidth (suavização) - será calculado pela regra de Silverman

    // Caminho do arquivo com os dados. Se não for fornecido, parar a execução.
    const char *input_path = (argc > 1) ? argv[1] : NULL;
    
    // Define se usa paralelo ou serial em tempo de compilação
    #ifdef _OPENMP
        bool usar_paralelo = true;
    #else
        bool usar_paralelo = false;
    #endif

    // Alocação de memória
    double *dados = NULL;
    double *grid = (double*)malloc(m * sizeof(double));
    double *densidade = (double*)malloc(m * sizeof(double));

    if (grid == NULL || densidade == NULL) {
        perror("Erro ao alocar memória para a grade");
        free(grid);
        free(densidade);
        return 1;
    }

    if (input_path != NULL) {
        // Leitura dos dados a partir do arquivo informado.
        FILE *input = fopen(input_path, "r");
        if (input == NULL) {
            perror("Erro ao abrir arquivo de entrada");
            free(grid);
            free(densidade);
            return 1;
        }

        // Detectar tamanho do arquivo para alocar memória mais eficientemente
        struct stat st;
        int capacity;
        if (fstat(fileno(input), &st) == 0) {
            // Estima quantidade de números baseado no tamanho do arquivo
            // (~10 bytes por número em média) e adiciona 2K como buffer extra
            capacity = (int)(st.st_size / 10) + 2048;
            fprintf(stderr, "Estimativa de capacidade baseada no tamanho do arquivo: %d\n", capacity);
        } else {
            capacity = 100000; // fallback em caso de erro ao obter tamanho
            fprintf(stderr, "Erro ao obter tamanho do arquivo, usando capacidade padrão: %d\n", capacity);
        }
        
        dados = (double*)malloc(capacity * sizeof(double));

        if (dados == NULL) {
            perror("Erro ao alocar memória para dados");
            fclose(input);
            free(grid);
            free(densidade);
            return 1;
        }

        /* Codigo que gerei via IA para estimar o tamanho dados */
        char line[1024];
        n = 0;
        while (fgets(line, sizeof(line), input)) {
            double value;
            if (sscanf(line, "%lf", &value) == 1) {
                if (n >= capacity) {
                    capacity += 10000;
                    dados = (double*)realloc(dados, capacity * sizeof(double));
                    if (dados == NULL) {
                        perror("Erro ao realocar memória para dados");
                        fclose(input);
                        free(grid);
                        free(densidade);
                        return 1;
                    }
                }
                dados[n++] = value;
            }
        }
        fclose(input);

        if (n == 0) {
            fprintf(stderr, "Nenhum dado numérico encontrado em %s\n", input_path);
            free(dados);
            free(grid);
            free(densidade);
            return 1;
        }

        printf("Dados lidos de %s: %d amostras\n", input_path, n);
    } else {
        fprintf(stderr, "Uso: %s <arquivo_dados>\n", argv[0]);
        free(grid);
        free(densidade);
        return 1;
    }

    // Calcular bandwidth usando a regra de Silverman
    h = silverman_bandwidth(dados, n);

    // Encontrar min e max para tornar a grade dinâmica com base nos dados
    double min_val = dados[0];
    double max_val = dados[0];
    for (int i = 1; i < n; i++) {
        if (dados[i] < min_val) min_val = dados[i];
        if (dados[i] > max_val) max_val = dados[i];
    }
    
    // Adiciona uma pequena folga nas bordas do kernel
    min_val -= 3 * h;
    max_val += 3 * h;

    // Definir a grade de pontos para KDE 
    double range = max_val - min_val;
    for (int i = 0; i < m; i++) {
        grid[i] = min_val + (i * range) / (m - 1);
    }

    printf("Bandwidth (Silverman): %.6f\n", h);
    printf("Modo: %s\n", usar_paralelo ? "PARALELO (OpenMP)" : "SERIAL");

    /* --- MEDIÇÃO DE TEMPO E EXECUÇÃO DO KDE: Nao usei omp_get_wtime porque queria manter o mesmo nas situacoes em paralelo ou nao */
    struct timespec t_inicio, t_fim;
    clock_gettime(CLOCK_MONOTONIC, &t_inicio);
    
    kde_estimar(dados, n, grid, m, h, densidade, usar_paralelo);
    
    clock_gettime(CLOCK_MONOTONIC, &t_fim);
    // diferenca considerando segundos e nanossegundos
    double tempo_execucao = (t_fim.tv_sec - t_inicio.tv_sec) + (t_fim.tv_nsec - t_inicio.tv_nsec) * 1e-9;

    #ifdef _OPENMP
        if (usar_paralelo) {
            printf("Threads OpenMP: %d\n", omp_get_max_threads());
        }
    #endif

    printf("Tempo de execução: %.6f segundos\n", tempo_execucao);

    /* Checksum simples para verificar corretude */
    double soma = 0.0;
    for (int i = 0; i < m; i++) soma += densidade[i];
    printf("Soma das densidades: %.6f\n", soma);

    /* Construir nome do arquivo de saída dinamicamente */
    // Extrair nome do arquivo sem extensão e sem path
    char nome_arquivo[256];
    strcpy(nome_arquivo, input_path);
    
    // Remover extensão .csv
    char *dot = strrchr(nome_arquivo, '.');
    if (dot) *dot = '\0';
    
    // Remover path (deixar só o nome do arquivo)
    char *slash = strrchr(nome_arquivo, '/');
    if (slash) {
        memmove(nome_arquivo, slash + 1, strlen(slash + 1) + 1);
    }
    
    // Construir nome do arquivo de saída
    char arquivo_saida[256];
    snprintf(arquivo_saida, sizeof(arquivo_saida), "./kde_outputs/kde_output_%s_%s.txt", 
             nome_arquivo, usar_paralelo ? "paralelo" : "sequencial");

    /* Salvar saída */
    FILE *f = fopen(arquivo_saida, "w");
    if (f == NULL) {
        perror("Erro ao criar arquivo de saída");
        free(dados);
        free(grid);
        free(densidade);
        return 1;
    }

    for (int i = 0; i < m; i++) {
        /* Salva: ponto_da_grade densidade */
        fprintf(f, "%f %f\n", grid[i], densidade[i]);
    }
    fclose(f);

    printf("Saída salva em %s\n", arquivo_saida);

    /* Limpeza de memória */
    free(dados);
    free(grid);
    free(densidade);
    return 0;
}