# Graph Calculator C++

![Calculadora gráfica exibindo sin(x) no plano cartesiano branco, com o teclado na aba Funções](docs/calculadora.png)

Calculadora gráfica em C++17 com raylib. Digite uma função de `x` ou monte a
expressão pelo teclado na tela. Use **Plotar** ou **Enter** para exibir a curva.
O mesmo motor imprime a AST e gera listas de pontos no terminal.

## Compilação e execução no Linux

Instale um compilador com suporte a C++17, GNU Make, `pkg-config` e a raylib
(5.5 ou superior) com seus cabeçalhos e o arquivo `raylib.pc`. Confira a
instalação e compile na raiz do repositório.

```sh
pkg-config --modversion raylib
make -j
./bin/graph_calculator
```

Quando a raylib está disponível em um diretório personalizado, configure
`PKG_CONFIG_PATH` ou passe `RAYLIB_CFLAGS` e `RAYLIB_LIBS` ao Make. O workflow
do GitHub usa a distribuição estática oficial da raylib 5.5 e verifica a
geração de pontos e a avaliação trigonométrica. [raylib no Linux](https://github.com/raysan5/raylib/wiki/Working-on-GNU-Linux)

A ferramenta de terminal compila separadamente com `make bin/calculo_dots`
e requer apenas o compilador e o Make. Ela lê a expressão, o primeiro `x`,
a quantidade de pontos e o incremento, nessa ordem. Use `--ast` para ler
somente a expressão e imprimir sua árvore.

```sh
printf 'f(x)=1/x\n-2\n4\n1\n' | ./bin/calculo_dots
printf '2(x+1)^2\n' | ./bin/calculo_dots --ast
```

## Expressões

- Use a variável `x`, as constantes `pi` e `e` e literais com ponto decimal.
- As operações são `+`, `-`, `*`, `/` e `^`. A potência é associativa à direita,
  como em `2^3^2 = 2^(3^2)`. A multiplicação implícita aceita `3x` e `2(x+1)`.
- As funções são `sen`/`sin`, `cos`, `tan`/`tg`, `sqrt`/`raiz`, `ln`, `log`,
  `abs` e `exp`. Use parênteses e ângulos em radianos. `ln` usa base natural
  e `log` usa base 10.
- O prefixo `f(x)=` é opcional. O parser ignora espaços em branco e indica
  a posição de erros a partir de zero na expressão após a normalização.

## Controles

| Controle | Ação |
| --- | --- |
| `Enter` ou **Plotar** | Aplica a expressão. Se houver erro, a curva anterior permanece visível. |
| **Teclado** ou `F2` | Mostra ou recolhe o teclado na tela. |
| Abas **123** e **Funções** | Inserem números, operadores, constantes e todas as funções do avaliador. |
| **Limpar** | Apaga a expressão e a curva. |
| `Tab` | Entra no campo com o texto selecionado ou devolve o foco ao gráfico. |
| `Ctrl+A`, `Ctrl+C`, `Ctrl+X`, `Ctrl+V` | Seleciona, copia, recorta e cola no campo de expressão. |
| Arrastar o plano, setas ou `W` `A` `S` `D` | Desloca a câmera. Com o foco no gráfico, `Shift` acelera as teclas de movimento. |
| Roda do mouse ou **+** e **−** | Ajusta o zoom usando o cursor ou o centro do plano como âncora. |
| `R` com foco no gráfico ou botão de mira | Restaura posição e zoom iniciais. |
| `Esc` | Fecha a janela. |

## Arquitetura

| Arquivo | Responsabilidade |
| --- | --- |
| `src/core/expressao.hpp` | Define os nós e a API compartilhada. Os filhos pertencem a cada nó por meio de `std::unique_ptr`. |
| `src/core/expressao.cpp` | Tokeniza a entrada, monta a AST por descida recursiva e imprime sua estrutura para inspeção. |
| `src/core/avaliador.cpp` | Percorre a AST em pós-ordem para calcular `f(x)`. |
| `src/numeric/amostragem.cpp` | Avalia uma abscissa e representa pontos fora do domínio real e resultados não finitos como lacunas. |
| `src/numeric/calculo_dots.cpp` | Expõe a inspeção da AST e a coleta de pontos no terminal. |
| `src/plot/matrix_image.cpp` | Mantém a câmera, desenha a grade visível e conecta as amostras válidas. |
| `src/ui/teclado.cpp` | Organiza as teclas virtuais e envia comandos ao campo de expressão. |
| `src/ui/calculadora.cpp` e `src/main.cpp` | Gerenciam a entrada, os eventos e o ciclo de vida da janela. |

Os protótipos já usavam C++. A interface e a ferramenta de terminal agora
compartilham o mesmo parser e a mesma árvore. Cada expressão é analisada
uma vez por submissão, e o avaliador reutiliza a raiz para todos os valores de
`x`. Os cálculos de seno e cosseno mantêm as sequências originais das séries
de Taylor, com os termos iniciais, a recorrência e o limite de iterações.
A tangente continua sendo calculada como o quociente dessas duas séries.

A interface calcula as amostras de acordo com a resolução da área visível e
reutiliza os segmentos até que a função, a câmera ou o tamanho da janela
mude. Antes de traçar um segmento, o renderizador avalia o ponto médio
para ajudar a detectar saltos próximos a assíntotas. O traçado depende da
resolução e do zoom, especialmente em funções com oscilações rápidas.
