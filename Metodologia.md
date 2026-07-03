## 1. O que é o Método KDE

A estimativa de densidade por kernel (KDE) é uma técnica não paramétrica usada para estimar a função densidade de probabilidade (fdp) de uma variável aleatória a partir de uma amostra de dados. 

Diferente da abordagem paramétrica tradicional, que assume uma distribuição fixa de antemão (como uma Normal ou Exponencial) e tenta estimar seus parâmetros (média e variância, por exemplo), o KDE constrói uma densidade suave baseada puramente nos dados observados. Isso permite que a própria estrutura dos dados dite a forma final do modelo, tornando-o ideal para distribuições complexas, assimétricas ou multimodais.

---

## 2. Metodologia Estatística

O KDE é amplamente utilizado na análise exploratória de dados para:
* Explorar a forma real e o comportamento de uma distribuição de dados.
* Identificar visualmente picos (modos) na densidade histórica.
* Detectar assimetrias, múltiplos picos e padrões multimodais camuflados por resumos estatísticos simples (como apenas a média).
* Comparar diferentes distribuições empiricamente sem impor restrições de um modelo teórico rígido.

### 2.1. Processo de Construção Teórica

1. **Função Kernel ($K$)**: Funciona como um "bloco de construção" ou uma curva de peso colocada individualmente sobre cada observação da amostra. O formato mais comum e utilizado neste projeto é o Gaussiano (formato de curva em sino).
2. **Sobreposição**: O algoritmo calcula a influência de cada ponto da amostra em relação à distância do ponto avaliado e realiza o somatório de todas essas curvas individuais. A agregação resulta em uma curva contínua e suave.
3. **Suavização (Largura de Banda / *Bandwidth* - $h$)**: Controla o raio de influência de cada kernel individual. É o parâmetro mais crítico: um valor muito pequeno gera picos irregulares e captura ruído (*overfitting*), enquanto um valor muito alto achata excessivamente a curva, ocultando características fundamentais dos dados (*oversmoothing*).

---

## 3. Definição Matemática e Computacional

Seja $(x_1, x_2, \dots, x_n)$ uma amostra de uma variável aleatória independente e identicamente distribuída (i.i.d.) obtida de uma densidade $f$ desconhecida. A estimativa da forma desta função, denotada por $\hat{f}_h(x)$, é definida matematicamente por:

$$\hat{f}_h(x) = \frac{1}{nh} \sum_{i=1}^{n} K\left(\frac{x - x_i}{h}\right)$$

Onde os elementos que compõem o modelo dividem-se entre definições estatísticas e estruturais da computação:

* **$K$ (Função Kernel)**: Função de ponderação local. Utilizamos o **Kernel Gaussiano**, correspondente à fdp da Distribuição Normal Padrão (média 0 e variância 1):
  $$K(u) = \frac{1}{\sqrt{2\pi}} e^{-\frac{1}{2}u^2}$$
* **$u$ (Distância Normalizada)**: Medida de afastamento entre o ponto fixo de avaliação e a observação real:
  $$u = \frac{x - x_i}{h}$$
* **$n$ (*Tamanho da Amostra*)**: Número total de registros originais da amostra ($x_1, x_2, \dots, x_n$). Na computação, define o limite superior do **loop interno**.
* **$h$ (*Bandwidth*)**: Escalar real positivo que dita a largura do Kernel e o nível de suavização.
* **$x$ (*Ponto de Avaliação*)**: A coordenada exata na reta real onde deseja-se mensurar a densidade acumulada.
* **$m$ (*Resolução da Grade / Grid*)**: Este parâmetro não pertence à formulação matemática pura, mas é o **pilar da implementação computacional**. Representa a quantidade total de pontos discretos $x$ criados sequencialmente para mapear a curva. Na computação, determina a quantidade de iterações do **loop externo**.

A complexidade algorítmica total para computar a grade completa é de **$O(m \times n)$**, tornando o problema intensivo em CPU à medida que a base de dados ou a resolução da grade aumentam.

### 3.1 Regra de Silverman

A Regra de Silverman (especificamente a Silverman's Rule of Thumb) é uma fórmula matemática prática utilizada para encontrar de forma automática o valor ideal do bandwidth ($h$) no KDE.

A Fórmula Clássica (Para dados Unidimensionais)Quando utilizamos o Kernel Gaussiano (que é o caso do seu projeto), a fórmula padrão de Silverman é:$$h_{otimo} = 0.9 \times \min\left(\sigma, \frac{IQR}{1.34}\right) \times n^{-\frac{1}{5}}$$Onde:$n$: É o número total de elementos na sua amostra (no seu caso, 50.000).$\sigma$: É o desvio padrão amostral dos seus dados.$IQR$: É a Amplitude Interquartílica (Interquartile Range), que mede a diferença entre o terceiro quartil ($Q_3$) e o primeiro quartil ($Q_1$).

Contudo, é comum utilizarmos uma versão simplificada da fórmula, resultando em: :$$h_{otimo} = 1.06 \times \sigma \times n^{-\frac{1}{5}}$$.

Como no nosso caso estamos utilizando uma Gaussiana padrão, teremos então: $$h_{otimo} = 1.06 \times 1 \times n^{-\frac{1}{5}}$$.

---

## 4. Arquitetura do Projeto e Uso de HPC

O projeto foi desenhado especificamente para evitar operações algébricas matriciais pesadas, concentrando a validação de performance em estruturas de dados lineares (vetores unidimensionais) onde o ganho é medido pelo fatiamento paralelo de laços independentes.