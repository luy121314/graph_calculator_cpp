# Graph Calculator C++

Projeto de calculadora gráfica em C++17 com raylib. Atualmente, exibe uma malha
quadriculada com eixos e movimentação de câmera.

## Organização

```text
.
├── .github/
│   └── workflows/
│       └── build.yml       # Compilação automática no GitHub
├── src/
│   ├── main.cpp            # Entrada do programa
│   ├── core/               # Reservado para a lógica principal
│   ├── numeric/            # Reservado para cálculos numéricos
│   ├── plot/
│   │   └── matrix_image.hpp # Desenho da malha e controle da câmera
│   ├── ui/                 # Reservado para a interface
│   └── utils/              # Reservado para utilitários
├── .gitignore
├── Makefile
└── README.md
```

As pastas reservadas contêm `.gitkeep` para serem mantidas pelo Git.
Os executáveis ficam em `bin/`, que é gerada localmente e ignorada pelo Git.

## Compilar e executar no Linux

Requisitos: GCC com suporte a C++17, GNU Make, `pkg-config` e raylib instalada
com seus cabeçalhos e arquivo `raylib.pc` disponíveis para `pkg-config`.

Confira a instalação da biblioteca:

```sh
pkg-config --modversion raylib
```

Na raiz do projeto:

```sh
make
make run
```

O executável gerado é `bin/graph_calculator`. Para removê-lo:

```sh
make clean
```

Para uma instalação da raylib sem `pkg-config`, informe as opções de compilação
e de link pelas variáveis `RAYLIB_CFLAGS` e `RAYLIB_LIBS` do Makefile. O workflow
em `.github/workflows/build.yml` contém um exemplo com a biblioteca estática.

## Controles

- `W`, `A`, `S`, `D`: movimentam a câmera.
- `Shift` junto de uma tecla de movimento: aumenta a velocidade.
- `Esc`: fecha a janela.

## GitHub

O workflow `Compilação` compila o projeto em Ubuntu 24.04 em cada push e pull
request para `main`; também pode ser executado manualmente pela aba Actions.
A raylib 5.5 é compilada com GNU Make em uma pasta temporária do runner.
As dependências e os executáveis não são versionados.

Referências: [raylib no Linux](https://github.com/raysan5/raylib/wiki/Working-on-GNU-Linux)
e [actions/checkout](https://github.com/actions/checkout).
