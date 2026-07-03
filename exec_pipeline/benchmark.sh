#!/bin/bash

# Script para executar funcao_kde_paralela N vezes e coletar estatísticas
# Compila dinamicamente com ou sem OpenMP baseado no parâmetro
# Salva os resultados em um arquivo CSV com timestamp
# 
# Uso: ./benchmark.sh <arquivo_dados> <numero_execucoes> <sequencial|paralelo>
#      Exemplo: ./benchmark.sh dados_exponencial.csv 10 paralelo
#      Exemplo: ./benchmark.sh dados_weibull.csv 5 sequencial

# Verificar se os parâmetros foram fornecidos
if [ $# -lt 3 ]; then
    echo "Uso: $0 <arquivo_dados> <numero_execucoes> <sequencial|paralelo>"
    echo "Exemplo: $0 dados_exponencial.csv 10 paralelo"
    exit 1
fi

ARQUIVO="$1"
NUM_EXEC="$2"
MODO="$3"

# Validar modo (sequencial ou paralelo)
if [ "$MODO" != "sequencial" ] && [ "$MODO" != "paralelo" ]; then
    echo "Erro: modo deve ser 'sequencial' ou 'paralelo'"
    exit 1
fi

# Extrair nome do arquivo sem extensão .csv
NOME_ARQUIVO=$(basename "$ARQUIVO" .csv)

# Criar nome do arquivo de saída: execucao_kde_ + modo + nome_arquivo + data
DATA=$(date +"%Y%m%d")
ARQUIVO_SAIDA="exec_evaluate/kde_${MODO}_${NOME_ARQUIVO}_${DATA}.csv"

# Validar se o arquivo de dados existe
if [ ! -f "$ARQUIVO" ]; then
    echo "Erro: arquivo '$ARQUIVO' não encontrado"
    exit 1
fi

# Validar se o número de execuções é válido
if ! [[ "$NUM_EXEC" =~ ^[0-9]+$ ]] || [ "$NUM_EXEC" -le 0 ]; then
    echo "Erro: número de execuções deve ser um inteiro maior que 0"
    exit 1
fi

# ====== COMPILAR PROGRAMA ======
echo "=== COMPILAÇÃO ==="
echo "Modo: $MODO"

if [ "$MODO" = "paralelo" ]; then
    echo "Compilando com OpenMP..."
    gcc -O2 -fopenmp -o algoritmos/funcao_kde_paralela algoritmos/funcao_kde_paralela.c -lm 2>&1
else
    echo "Compilando sem OpenMP (modo sequencial)..."
    gcc -O2 -o algoritmos/funcao_kde_paralela algoritmos/funcao_kde_paralela.c -lm 2>&1
fi

if [ ! -f "./algoritmos/funcao_kde_paralela" ]; then
    echo "Erro: falha na compilação do programa 'funcao_kde_paralela'"
    exit 1
fi

echo "Compilação concluída com sucesso!"
echo ""

# ====== EXECUTAR E COLETAR TEMPOS ======
echo "=== BENCHMARK: $NUM_EXEC Execuções ==="
echo "Arquivo de dados: $ARQUIVO"
echo "Modo: $MODO"
echo "Arquivo de saída: $ARQUIVO_SAIDA"
echo "Executando..."
echo ""

# Array para armazenar os tempos
declare -a TEMPOS

# Inicializar arquivo de saída com cabeçalho
echo "Execução,Tempo (segundos)" > "$ARQUIVO_SAIDA"

# Executar o programa N vezes
for ((i=1; i<=NUM_EXEC; i++)); do
    # Executar e capturar o output
    OUTPUT=$(./algoritmos/funcao_kde_paralela "$ARQUIVO" 2>&1)
    
    # Extrair o tempo de execução do output
    # Procura por "Tempo de execução: X.XXXXXX segundos"
    TEMPO=$(echo "$OUTPUT" | grep "Tempo de execução:" | grep -o "[0-9.]*" | head -1)
    
    if [ -z "$TEMPO" ]; then
        echo "Erro: não foi possível extrair o tempo da execução $i"
        exit 1
    fi
    
    # Armazenar tempo no array
    TEMPOS[$((i-1))]=$TEMPO
    
    # Salvar tempo no arquivo CSV
    echo "$i,$TEMPO" >> "$ARQUIVO_SAIDA"
    
    # Exibir tempo da execução atual
    printf "Execução %2d: %.6f segundos\n" "$i" "$TEMPO"
done

echo ""
echo "=== ESTATÍSTICAS ==="

# ====== CALCULAR ESTATÍSTICAS ======

# Calcular soma (para média)
SOMA=0
for tempo in "${TEMPOS[@]}"; do
    SOMA=$(echo "$SOMA + $tempo" | bc -l)
done

# Calcular média
MEDIA=$(echo "scale=6; $SOMA / $NUM_EXEC" | bc -l)

# Encontrar mínimo
MINIMO=${TEMPOS[0]}
for tempo in "${TEMPOS[@]}"; do
    if (( $(echo "$tempo < $MINIMO" | bc -l) )); then
        MINIMO=$tempo
    fi
done

# Encontrar máximo
MAXIMO=${TEMPOS[0]}
for tempo in "${TEMPOS[@]}"; do
    if (( $(echo "$tempo > $MAXIMO" | bc -l) )); then
        MAXIMO=$tempo
    fi
done

# Calcular diferença (máximo - mínimo)
DIFERENCA=$(echo "scale=6; $MAXIMO - $MINIMO" | bc -l)

# Calcular desvio padrão
SOMA_DESVIOS=0
for tempo in "${TEMPOS[@]}"; do
    DESVIO=$(echo "$tempo - $MEDIA" | bc -l)
    DESVIO_QUAD=$(echo "$DESVIO * $DESVIO" | bc -l)
    SOMA_DESVIOS=$(echo "$SOMA_DESVIOS + $DESVIO_QUAD" | bc -l)
done
VARIANCIA=$(echo "scale=6; $SOMA_DESVIOS / $NUM_EXEC" | bc -l)
DESVIO_PADRAO=$(echo "scale=6; sqrt($VARIANCIA)" | bc -l)

# ====== EXIBIR RESULTADOS ======
echo "Número de execuções: $NUM_EXEC"
printf "Tempo médio:         %.6f segundos\n" "$MEDIA"
printf "Tempo mínimo:        %.6f segundos\n" "$MINIMO"
printf "Tempo máximo:        %.6f segundos\n" "$MAXIMO"
printf "Desvio padrão:       %.6f segundos\n" "$DESVIO_PADRAO"
printf "Diferença (max-min): %.6f segundos\n" "$DIFERENCA"

# ====== SALVAR ESTATÍSTICAS NO ARQUIVO ======
echo "" >> "$ARQUIVO_SAIDA"
echo "=== ESTATÍSTICAS ===" >> "$ARQUIVO_SAIDA"
echo "Arquivo de dados,$ARQUIVO" >> "$ARQUIVO_SAIDA"
echo "Modo,$MODO" >> "$ARQUIVO_SAIDA"
echo "Número de execuções,$NUM_EXEC" >> "$ARQUIVO_SAIDA"
echo "Tempo médio (s),$MEDIA" >> "$ARQUIVO_SAIDA"
echo "Tempo mínimo (s),$MINIMO" >> "$ARQUIVO_SAIDA"
echo "Tempo máximo (s),$MAXIMO" >> "$ARQUIVO_SAIDA"
echo "Desvio padrão (s),$DESVIO_PADRAO" >> "$ARQUIVO_SAIDA"
echo "Diferença max-min (s),$DIFERENCA" >> "$ARQUIVO_SAIDA"
echo "Data,$DATA" >> "$ARQUIVO_SAIDA"

echo ""
echo "Benchmark concluído!"
echo "Resultados salvos em: $ARQUIVO_SAIDA"