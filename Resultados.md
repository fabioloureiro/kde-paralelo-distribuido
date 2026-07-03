# Relatório de Desempenho: Análise Comparativa do Algoritmo KDE

Este documento apresenta os resultados obtidos a partir das rodadas de testes do algoritmo nas versões **Serial**, **Paralela** e **Distribuída**, avaliando a eficiência, escalabilidade e o comportamento estatístico dos tempos de execução.

---

## 1. Metodologia de Comparação

Para avaliar o impacto das otimizações e da arquitetura de execução, foram utilizados os seguintes métodos e métricas de desempenho:

* **Tempo de Execução (Wall Time):** Medição do tempo real decorrido desde o início até o fim do processamento do algoritmo principal, desconsiderando (ou isolando) o tempo de leitura/escrita de arquivos quando apropriado.

* **Speedup ($S_n$):** Razão entre o tempo de execução da versão serial ($T_1$) e o tempo da versão paralela/distribuída com $n$ processos/threads ($T_n$).
    $$\text{Speedup} = \frac{T_1}{T_n}$$

* **Consistência Estatística:** Execução de múltiplas rodadas ($N=1000$) sob as mesmas condições para mitigar variações causadas pelo sistema operacional e calcular o Desvio Padrão.

---

## 2. Ambiente de Testes e Dados

* **Conjunto de Dados:** Sintético, gerado a partir de distribuições estatísticas.
* **Arquivos Utilizados:** `./dados_sinteticos/dados_exponencial.csv` e `./dados_sinteticos/dados_weibull.csv`
* **Configuração de Hardware:** 13th Gen Intel(R) Core(TM) i7-1360P (2.20 GHz); 16,0 GB; Windows 64 bits com Emulação de Linux para processamentos via WSL Ubuntu. 

---

## 3. Resultados Estatísticos

Abaixo estão as estatísticas calculadas após **1000 execuções** de cada variante do algoritmo, utilizando os dados sintéticos de **20k** observações geradas a partir de distribuições exponencial e Weibull.

### 3.1. Tabela Comparativa de Desempenho - Dados Exponencial

Resultados após 1000 processamentos.

| Métrica / Cenário | Versão Serial | Versão Paralela (Threads) | Versão Distribuída (4 Proc. MPI) |
| :--- | :---: | :---: | :---: |
| **Nº de Processos/Threads** | 1 | 4 | 4 |
| **Tempo Médio (s)** | 0.257 | 0.113 | 0.094 |
| **Tempo Mínimo (s)** | 0.132 | 0.067 | 0.066 |
| **Tempo Máximo (s)** | 0.464 | 0.195 | 0.452 |
| **Desvio Padrão (s)** | 0.063 | 0.013 | 0.034 |
| **Diferença Max-Min (s)** | 0.331 | 0.128 | 0.386 |
| **Speedup ($S_n$)** | 1.00 (Base) | 2.274 | 2.734 |


O que vemos aqui é um ganho superior a 2x quando comparamos os tempos médios de execução, seja na utilização de uma progamação em paralela quanto distribuída. 

Vale ressalta que apesar do maior Speedup do modelo distribuído, sabe-se que o fato de ter realizado o teste localmente, sem um cluster, confere um comportamento muito similar (computacinalmente) que o comportamento do algoritmo em paralelo.

## 4. Observações

Fiz o código primeiramente sem nenhum paralelismo e depois avancei para o modelo em paralelo, incluindo posteriormente em todos os loops que utilizei, porém não parecia razoável e reduzi para apenas a função core do cálculo do Kernel.

A codificação do modelo distribuído foi feita depois de algum tempo, entretanto, achei bastante mais complexo e, inclusive, apesar de tentar manter a mesma lógica para ser justo no momento da comparação dos desempenhos, acredito que possa ter sofrido alguma influência do próprio código que foi feito, visto que precisamos modificar e tomar algumas decisões que no modelo em paralelo foram mais simples.

A utilização da função Kernel pareceu bastante interessante visto que o método de estimativas possui uma sequencia que é muita bem definida no início do processo, de modo que conseguimos definir os pontos que serão avaliados e as larguras (gordura ao redor de cada ponto) que serão consideras. Assim, se torna muito natural a utilização de formatos de programação não serial.