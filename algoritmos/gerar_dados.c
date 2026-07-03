#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

/**
 * Gera um número aleatório uniforme entre 0 e 1
 */
double uniform_random(void) {
    return (double)rand() / RAND_MAX;
}

/**
 * Gera um número com distribuição exponencial
 * lambda: parâmetro de taxa (média = 1/lambda)
 */
double exponential_random(double lambda) {
    double u = uniform_random();
    return -log(1.0 - u) / lambda;
}

/**
 * Gera um número com distribuição Weibull
 * k: parâmetro de forma (shape)
 * lambda: parâmetro de escala (scale)
 */
double weibull_random(double k, double lambda) {
    double u = uniform_random();
    return lambda * pow(-log(1.0 - u), 1.0 / k);
}

/**
 * Salva dados em arquivo CSV
 */
void save_csv(const char *filename, double *data, int n_samples, int n_dimensions) {
    FILE *file = fopen(filename, "w");
    if (file == NULL) {
        perror("Erro ao abrir arquivo");
        return;
    }
    
    // Escrever cabeçalho
    for (int d = 0; d < n_dimensions; d++) {
        fprintf(file, "dim_%d", d);
        if (d < n_dimensions - 1) fprintf(file, ",");
    }
    fprintf(file, "\n");
    
    // Escrever dados
    for (int i = 0; i < n_samples; i++) {
        for (int d = 0; d < n_dimensions; d++) {
            fprintf(file, "%.6f", data[i * n_dimensions + d]);
            if (d < n_dimensions - 1) fprintf(file, ",");
        }
        fprintf(file, "\n");
    }
    
    fclose(file);
}



/**
 * Imprime estatísticas dos dados
 */
void print_statistics(double *data, int n_samples, int n_dimensions) {
    printf("\nEstatísticas dos dados:\n");
    for (int d = 0; d < n_dimensions; d++) {
        double min = data[d];
        double max = data[d];
        double sum = 0;
        
        for (int i = 0; i < n_samples; i++) {
            double val = data[i * n_dimensions + d];
            if (val < min) min = val;
            if (val > max) max = val;
            sum += val;
        }
        
        double mean = sum / n_samples;
        printf("  Dimensão %d: min=%.2f, max=%.2f, média=%.2f\n", d, min, max, mean);
    }
}

/**
 * Gera conjunto de dados com distribuição exponencial e Weibull e salva em arquivos CSV.
 */
int main(int argc, char *argv[]) {
    int n_samples = 1000;      // Número de amostras
    unsigned int seed = time(NULL);  // Semente aleatória (padrão: tempo atual)
    
    // Parse argumentos da linha de comando
    if (argc > 1) n_samples = atoi(argv[1]);
    if (argc > 2) seed = (unsigned int)atoi(argv[2]);
    
    printf("Gerando dados sintéticos:\n");
    printf("  Amostras: %d\n", n_samples);
    printf("  Semente: %u\n\n", seed);
    
    srand(seed);
    
    // Alocação de memória para dados 1D
    double *data_exp = (double*)malloc(n_samples * sizeof(double));
    double *data_weibull = (double*)malloc(n_samples * sizeof(double));
    
    if (data_exp == NULL || data_weibull == NULL) {
        perror("Erro ao alocar memória");
        return 1;
    }
    
    // ===== GERAR DISTRIBUIÇÃO EXPONENCIAL =====
    printf("Gerando distribuição exponencial (lambda=3)...\n");
    double lambda_exp = 3.0;  // Parâmetro de taxa
    
    for (int i = 0; i < n_samples; i++) {
        data_exp[i] = exponential_random(lambda_exp);
    }
    
    // Salvar distribuição exponencial
    save_csv("dados_sinteticos/dados_exponencial.csv", data_exp, n_samples, 1);
    printf("Distribuição exponencial salva em:\n");
    printf("  - dados_exponencial.csv\n");
    print_statistics(data_exp, n_samples, 1);
    
    // ===== GERAR DISTRIBUIÇÃO WEIBULL =====
    printf("\n\nGerando distribuição Weibull (k=2.0, lambda=5.0)...\n");
    double k_weibull = 2.0;       // Parâmetro de forma
    double lambda_weibull = 5.0;  // Parâmetro de escala
    
    for (int i = 0; i < n_samples; i++) {
        data_weibull[i] = weibull_random(k_weibull, lambda_weibull);
    }
    
    // Salvar distribuição Weibull
    save_csv("dados_sinteticos/dados_weibull.csv", data_weibull, n_samples, 1);
    printf("Distribuição Weibull salva em:\n");
    printf("  - dados_weibull.csv\n");
    print_statistics(data_weibull, n_samples, 1);
    
    // Liberar memória
    free(data_exp);
    free(data_weibull);
    
    printf("\n\nDados sintéticos gerados com sucesso!\n");
    
    return 0;
}