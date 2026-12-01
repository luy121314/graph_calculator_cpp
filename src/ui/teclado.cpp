#include "teclado.hpp"

#include "controles.hpp"

#include <array>

namespace grafica {
namespace {

using namespace ui;

constexpr std::array<Tecla, 5> edicao{{
    {"←", "", AcaoTecla::Esquerda, "<"},
    {"→", "", AcaoTecla::Direita, ">"},
    {"Apagar", "", AcaoTecla::Apagar},
    {"Limpar", "", AcaoTecla::Limpar},
    {"Plotar", "", AcaoTecla::Plotar},
}};

constexpr Tecla funcao(const char* nome) { return {nome, nome, AcaoTecla::Funcao}; }

constexpr std::array<Tecla, 16> numeros{{
    {"7", "7"},
    {"8", "8"},
    {"9", "9"},
    {"÷", "/"},
    {"4", "4"},
    {"5", "5"},
    {"6", "6"},
    {"×", "*"},
    {"1", "1"},
    {"2", "2"},
    {"3", "3"},
    {"−", "-", AcaoTecla::Inserir, "-"},
    {"0", "0"},
    {".", "."},
    {"Espaço", " "},
    {"+", "+"},
}};

constexpr std::array<Tecla, 16> matematica{{
    {"x", "x"},
    {"(", "("},
    {")", ")"},
    {"^", "^"},
    {"π", "pi", AcaoTecla::Inserir, "pi"},
    {"e", "e"},
    {"²", "^2"},
    {"³", "^3"},
    {"√", "raiz", AcaoTecla::Funcao, "raiz"},
    funcao("sen"),
    funcao("cos"),
    funcao("tan"),
    funcao("abs"),
    funcao("ln"),
    funcao("log"),
    funcao("exp"),
}};

constexpr std::array<Tecla, 16> funcoes{{
    funcao("sen"),
    funcao("cos"),
    funcao("tan"),
    funcao("abs"),
    funcao("sin"),
    funcao("tg"),
    funcao("raiz"),
    funcao("sqrt"),
    funcao("ln"),
    funcao("log"),
    funcao("exp"),
    {"f(x)=", "f(x)="},
    {"x", "x"},
    {"π", "pi", AcaoTecla::Inserir, "pi"},
    {"(", "("},
    {")", ")"},
}};

struct LayoutTeclado {
    Rectangle area;
    float largura = std::min(920.0f, area.width - 36);
    float x = area.x + (area.width - largura) / 2;
    float topo = area.y + 13;
    float larguraTecla = (largura - 52) / 8;
    std::array<Rectangle, 2> abas{{{x, topo, 60, 32}, {x + 68, topo, 100, 32}}};
    std::array<Rectangle, 5> controles{{
        {x + largura - 300, topo, 34, 32},
        {x + largura - 260, topo, 34, 32},
        {x + largura - 220, topo, 70, 32},
        {x + largura - 144, topo, 65, 32},
        {x + largura - 73, topo, 73, 32},
    }};

    Rectangle tecla(std::size_t indice, bool segundoGrupo) const {
        const float coluna = static_cast<float>(indice % 4);
        const float linha = static_cast<float>(indice / 4);
        const float grupo = segundoGrupo ? 4 * larguraTecla + 34 : 0;
        return {x + grupo + coluna * (larguraTecla + 6), topo + 46 + linha * 39, larguraTecla, 33};
    }
};

const char* rotulo(const Tecla& tecla, Font fonte) {
    return tecla.rotuloAlternativo && fonte.texture.id == GetFontDefault().texture.id
               ? tecla.rotuloAlternativo
               : tecla.rotulo;
}

} // namespace

const Tecla* TecladoVirtual::clicar(Rectangle area) {
    const LayoutTeclado layout{area};
    for (std::size_t i = 0; i < layout.abas.size(); ++i) {
        if (apontado(layout.abas[i])) {
            abaFuncoes_ = i == 1;
            return nullptr;
        }
    }
    for (std::size_t i = 0; i < edicao.size(); ++i) {
        if (apontado(layout.controles[i])) {
            return &edicao[i];
        }
    }
    const auto& grupo = abaFuncoes_ ? funcoes : matematica;
    for (std::size_t i = 0; i < numeros.size(); ++i) {
        if (apontado(layout.tecla(i, false))) {
            return &numeros[i];
        }
        if (apontado(layout.tecla(i, true))) {
            return &grupo[i];
        }
    }
    return nullptr;
}

void TecladoVirtual::desenhar(Rectangle area, Font fonte) const {
    const LayoutTeclado layout{area};
    DrawRectangleRec(area, {244, 247, 251, 255});
    DrawLineV({area.x, area.y}, {area.x + area.width, area.y}, borda);
    bool sobre =
        botao(fonte, layout.abas[0], "123", abaFuncoes_ ? EstiloBotao::Neutro : EstiloBotao::Suave);
    sobre |= botao(fonte, layout.abas[1], "Funções",
                   abaFuncoes_ ? EstiloBotao::Suave : EstiloBotao::Neutro);
    for (std::size_t i = 0; i < edicao.size(); ++i) {
        const Tecla& tecla = edicao[i];
        const auto estilo =
            tecla.acao == AcaoTecla::Plotar ? EstiloBotao::Principal : EstiloBotao::Neutro;
        sobre |= botao(fonte, layout.controles[i], rotulo(tecla, fonte), estilo, i < 2 ? 19 : 15);
    }

    const auto& grupo = abaFuncoes_ ? funcoes : matematica;
    for (std::size_t i = 0; i < numeros.size(); ++i) {
        const bool operador = i % 4 == 3;
        sobre |= botao(fonte, layout.tecla(i, false), rotulo(numeros[i], fonte),
                       operador ? EstiloBotao::Suave : EstiloBotao::Neutro, i == 14 ? 15 : 19);
        sobre |=
            botao(fonte, layout.tecla(i, true), rotulo(grupo[i], fonte), EstiloBotao::Neutro, 18);
    }

    if (sobre) {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    }
}

} // namespace grafica
