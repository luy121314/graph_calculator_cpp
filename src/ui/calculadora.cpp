#include "calculadora.hpp"

#include "controles.hpp"
#include "core/expressao.hpp"
#include "plot/matrix_image.hpp"
#include "teclado.hpp"

#include <raylib.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <sstream>
#include <string>

namespace grafica {
namespace {

using namespace ui;

constexpr Color erro{171, 37, 44, 255};
constexpr const char* limiteExpressao = "Até 4096 caracteres.";

// O campo edita a sintaxe ASCII do parser, incluindo seleção e área de transferência.
class CampoExpressao {
  public:
    std::string valor;
    bool focado = true;

    void selecionarTudo() {
        focado = true;
        cursor_ = valor.size();
        ancora_ = 0;
    }

    void clicar(Rectangle area, Font fonte) {
        focado = apontado(area);
        if (!focado) {
            return;
        }

        const float x = GetMouseX() - area.x - margem + rolagem_;
        cursor_ = 0;
        std::size_t limite = valor.size();
        while (cursor_ < limite) {
            const std::size_t meio = cursor_ + (limite - cursor_) / 2;
            if (x > (posicao(fonte, meio) + posicao(fonte, meio + 1)) / 2) {
                cursor_ = meio + 1;
            } else {
                limite = meio;
            }
        }
        ancora_ = cursor_;
    }

    std::string editar() {
        const bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
        const bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
        if (ctrl && IsKeyPressed(KEY_A)) {
            selecionarTudo();
        }
        if (ctrl && (IsKeyPressed(KEY_C) || IsKeyPressed(KEY_X)) && cursor_ != ancora_) {
            SetClipboardText(valor.substr(inicio(), fim() - inicio()).c_str());
            if (IsKeyPressed(KEY_X)) {
                substituir("");
            }
        }
        if (ctrl && IsKeyPressed(KEY_V)) {
            if (const char* dados = GetClipboardText()) {
                std::string copia(dados);
                for (char& c : copia) {
                    if (c == '\t' || c == '\n' || c == '\r') {
                        c = ' ';
                    }
                }
                if (!std::all_of(copia.begin(), copia.end(), ascii)) {
                    return "Use * e ^, ou o teclado na tela.";
                }
                if (!substituir(copia)) {
                    return limiteExpressao;
                }
            }
        }

        atualizarCursor(shift);
        if (repetir(KEY_BACKSPACE)) {
            apagar();
        }
        if (repetir(KEY_DELETE)) {
            if (cursor_ == ancora_ && cursor_ < valor.size()) {
                ++ancora_;
            }
            substituir("");
        }

        for (int c = GetCharPressed(); c > 0; c = GetCharPressed()) {
            if (ctrl) {
                continue;
            }
            if (!ascii(c)) {
                return "Use * e ^, ou o teclado na tela.";
            }
            if (!substituir(std::string(1, static_cast<char>(c)))) {
                return limiteExpressao;
            }
        }
        return {};
    }

    bool aplicar(const Tecla& tecla) {
        focado = true;
        switch (tecla.acao) {
        case AcaoTecla::Inserir:
            return substituir(tecla.entrada);
        case AcaoTecla::Funcao: {
            const std::string argumento = valor.substr(inicio(), fim() - inicio());
            if (!substituir(std::string(tecla.entrada) + "(" + argumento + ")")) {
                return false;
            }
            if (argumento.empty()) {
                ancora_ = --cursor_;
            }
            return true;
        }
        case AcaoTecla::Esquerda:
            moverCursor(false, false);
            break;
        case AcaoTecla::Direita:
            moverCursor(true, false);
            break;
        case AcaoTecla::Apagar:
            apagar();
            break;
        case AcaoTecla::Limpar:
            selecionarTudo();
            substituir("");
            break;
        case AcaoTecla::Plotar:
            break;
        }
        return true;
    }

    void desenhar(Rectangle area, Font fonte) {
        caixa(area, focado ? destaque : borda);
        caixa({area.x + 1, area.y + 1, area.width - 2, area.height - 2}, WHITE);

        const float largura = area.width - 2 * margem;
        const float caret = posicao(fonte, cursor_);
        rolagem_ = std::clamp(rolagem_, std::max(0.0f, caret - largura + 2), caret);
        const float x = area.x + margem - rolagem_;
        const float y = area.y + (area.height - tamanho) / 2;

        BeginScissorMode(static_cast<int>(area.x + margem), static_cast<int>(area.y),
                         static_cast<int>(largura), static_cast<int>(area.height));
        if (focado && cursor_ != ancora_) {
            const float esquerda = posicao(fonte, inicio());
            const float direita = posicao(fonte, fim());
            DrawRectangleRec({x + esquerda, y - 3, direita - esquerda, tamanho + 6}, selecao);
        }
        if (valor.empty()) {
            escrever(fonte, "f(x)", {x + 3, y}, tamanho, secundario);
        } else {
            escrever(fonte, valor.c_str(), {x, y}, tamanho, texto);
        }
        if (focado && cursor_ == ancora_ && std::fmod(GetTime(), 1.0) < 0.62) {
            DrawLineV({x + caret, y - 2}, {x + caret, y + tamanho + 2}, destaque);
        }
        EndScissorMode();
    }

  private:
    static constexpr float margem = 12.0f;
    static constexpr float tamanho = 19.0f;
    std::size_t cursor_ = 0;
    std::size_t ancora_ = 0;
    float rolagem_ = 0;

    std::size_t inicio() const { return std::min(cursor_, ancora_); }
    std::size_t fim() const { return std::max(cursor_, ancora_); }

    static bool ascii(int c) { return c >= 32 && c <= 126; }
    static bool repetir(int tecla) { return IsKeyPressed(tecla) || IsKeyPressedRepeat(tecla); }

    void apagar() {
        if (cursor_ == ancora_ && cursor_ > 0) {
            --ancora_;
        }
        substituir("");
    }

    bool substituir(const std::string& conteudo) {
        if (valor.size() - (fim() - inicio()) + conteudo.size() > 4096) {
            return false;
        }
        const std::size_t inicioEdicao = inicio();
        valor.replace(inicioEdicao, fim() - inicioEdicao, conteudo);
        cursor_ = ancora_ = inicioEdicao + conteudo.size();
        return true;
    }

    float posicao(Font fonte, std::size_t indice) const {
        return medir(fonte, valor.substr(0, indice).c_str(), tamanho);
    }

    void moverCursor(bool direita, bool selecionar) {
        if (!selecionar && cursor_ != ancora_) {
            cursor_ = direita ? fim() : inicio();
        } else if (direita) {
            cursor_ = std::min(cursor_ + 1, valor.size());
        } else if (cursor_ > 0) {
            --cursor_;
        }
        if (!selecionar) {
            ancora_ = cursor_;
        }
    }

    void atualizarCursor(bool selecionar) {
        if (repetir(KEY_LEFT)) {
            moverCursor(false, selecionar);
            return;
        } else if (repetir(KEY_RIGHT)) {
            moverCursor(true, selecionar);
            return;
        } else if (IsKeyPressed(KEY_HOME)) {
            cursor_ = 0;
        } else if (IsKeyPressed(KEY_END)) {
            cursor_ = valor.size();
        } else {
            return;
        }
        if (!selecionar) {
            ancora_ = cursor_;
        }
    }
};

class FonteInterface {
  public:
    FonteInterface() {
        constexpr const char* caminhos[] = {
            "/usr/share/fonts/liberation/LiberationSans-Regular.ttf",
            "/usr/share/fonts/TTF/LiberationSans-Regular.ttf",
            "/usr/share/fonts/truetype/liberation2/LiberationSans-Regular.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        };
        std::array<int, 196> codepoints;
        std::iota(codepoints.begin(), codepoints.begin() + 95, 32);
        std::iota(codepoints.begin() + 95, codepoints.begin() + 191, 160);
        constexpr std::array<int, 5> simbolos{0x03C0, 0x2190, 0x2192, 0x2212, 0x221A};
        std::copy(simbolos.begin(), simbolos.end(), codepoints.begin() + 191);
        for (const char* caminho : caminhos) {
            if (FileExists(caminho)) {
                fonte_ =
                    LoadFontEx(caminho, 38, codepoints.data(), static_cast<int>(codepoints.size()));
                if (fonte_.texture.id != GetFontDefault().texture.id && fonte_.texture.id != 0) {
                    SetTextureFilter(fonte_.texture, TEXTURE_FILTER_BILINEAR);
                    return;
                }
            }
        }
        fonte_ = GetFontDefault();
    }

    ~FonteInterface() {
        if (fonte_.texture.id != GetFontDefault().texture.id) {
            UnloadFont(fonte_);
        }
    }

    FonteInterface(const FonteInterface&) = delete;
    FonteInterface& operator=(const FonteInterface&) = delete;

    Font fonte() const { return fonte_; }

  private:
    Font fonte_{};
};

struct Layout {
    static constexpr float alturaTopo = 56;
    static constexpr float alturaTeclado = 230;

    bool tecladoVisivel;
    float largura = static_cast<float>(GetScreenWidth());
    float altura = static_cast<float>(GetScreenHeight());
    float larguraLateral = std::clamp(largura * 0.27f, 260.0f, 340.0f);
    float fimPlano = tecladoVisivel ? altura - alturaTeclado : altura;
    Rectangle areaTeclado{0, fimPlano, largura, alturaTeclado};
    Rectangle botaoTeclado{largura - 118, 11, 101, 34};
    Rectangle campo{18, 107, larguraLateral - 112, 41};
    Rectangle plotar{larguraLateral - 86, 107, 68, 41};
    Rectangle grade{larguraLateral + 1, alturaTopo + 1, largura - larguraLateral - 1,
                    fimPlano - alturaTopo - 1};
    Rectangle ampliar{largura - 56, fimPlano - 130, 38, 34};
    Rectangle reduzir{largura - 56, fimPlano - 92, 38, 34};
    Rectangle centralizar{largura - 56, fimPlano - 54, 38, 34};

    bool sobreFerramentas() const {
        return apontado(ampliar) || apontado(reduzir) || apontado(centralizar);
    }
};

void desenharMira(Rectangle area) {
    const float x = area.x + area.width / 2;
    const float y = area.y + area.height / 2;
    DrawCircleLinesV({x, y}, 6, texto);
    DrawLineV({x - 9, y}, {x - 3, y}, texto);
    DrawLineV({x + 3, y}, {x + 9, y}, texto);
    DrawLineV({x, y - 9}, {x, y - 3}, texto);
    DrawLineV({x, y + 3}, {x, y + 9}, texto);
}

class Calculadora {
  public:
    Layout layout() const { return {tecladoVisivel_}; }

    void atualizar(Layout& tela, Font fonte) {
        const bool clique = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        const bool alternarTeclado = clique && apontado(tela.botaoTeclado);
        if (alternarTeclado || IsKeyPressed(KEY_F2)) {
            tecladoVisivel_ = !tecladoVisivel_;
            tela = layout();
        }

        const Tecla* tecla = nullptr;
        if (clique && !alternarTeclado) {
            if (tecladoVisivel_ && apontado(tela.areaTeclado)) {
                tecla = teclado_.clicar(tela.areaTeclado);
            } else {
                campo_.clicar(tela.campo, fonte);
            }
        }
        if (IsKeyPressed(KEY_TAB)) {
            if (campo_.focado) {
                campo_.focado = false;
            } else {
                campo_.selecionarTudo();
            }
        }

        if (campo_.focado) {
            const std::string aviso = campo_.editar();
            if (!aviso.empty()) {
                status_ = aviso;
            }
        }

        bool plotar = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) ||
                      (clique && apontado(tela.plotar));
        if (tecla) {
            if (tecla->acao == AcaoTecla::Plotar) {
                plotar = true;
            } else if (!campo_.aplicar(*tecla)) {
                status_ = limiteExpressao;
            } else if (tecla->acao == AcaoTecla::Limpar) {
                limparGrafico();
                plotar = false;
            } else {
                status_.clear();
            }
        }
        if (plotar) {
            plotarExpressao();
        }

        plano_.moverCamera(tela.grade, !campo_.focado,
                           apontado(tela.grade) && !tela.sobreFerramentas());
        if ((clique && apontado(tela.centralizar)) || (!campo_.focado && IsKeyPressed(KEY_R))) {
            plano_.centralizar();
        }
        const Vector2 centro{tela.grade.x + tela.grade.width / 2,
                             tela.grade.y + tela.grade.height / 2};
        if (clique && apontado(tela.ampliar)) {
            plano_.ajustarZoom(centro, 1);
        }
        if (clique && apontado(tela.reduzir)) {
            plano_.ajustarZoom(centro, -1);
        }
    }

    void desenhar(const Layout& tela, Font fonte) {
        ClearBackground(WHITE);
        SetMouseCursor(apontado(tela.campo) ? MOUSE_CURSOR_IBEAM : MOUSE_CURSOR_DEFAULT);

        escrever(fonte, "Calculadora gráfica", {20, 15}, 26, texto);
        bool sobreBotao = botao(fonte, tela.botaoTeclado, "Teclado",
                                tecladoVisivel_ ? EstiloBotao::Suave : EstiloBotao::Neutro);
        DrawLineV({0, Layout::alturaTopo}, {tela.largura, Layout::alturaTopo}, borda);
        DrawLineV({tela.larguraLateral, Layout::alturaTopo + 1},
                  {tela.larguraLateral, tela.fimPlano}, borda);

        if (raiz_) {
            DrawCircleV({25, 82}, 5, destaque);
        } else {
            DrawCircleLinesV({25, 82}, 5, secundario);
        }
        escrever(fonte, "Expressão", {39, 73}, 18, texto);
        campo_.desenhar(tela.campo, fonte);
        sobreBotao |= botao(fonte, tela.plotar, "Plotar", EstiloBotao::Principal, 15);
        if (!status_.empty()) {
            desenharStatus(fonte, tela);
        }

        plano_.renderizar(tela.grade, raiz_.get(), novaExpressao_, fonte);
        novaExpressao_ = false;
        sobreBotao |= botao(fonte, tela.ampliar, "+", EstiloBotao::Neutro, 22);
        sobreBotao |= botao(fonte, tela.reduzir, "-", EstiloBotao::Neutro, 22);
        sobreBotao |= botao(fonte, tela.centralizar, "");
        desenharMira(tela.centralizar);
        if (sobreBotao) {
            SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
        }
        if (tecladoVisivel_) {
            teclado_.desenhar(tela.areaTeclado, fonte);
        }
    }

  private:
    CampoExpressao campo_;
    Arvore raiz_;
    PlanoCartesiano plano_;
    TecladoVirtual teclado_;
    bool tecladoVisivel_ = true;
    bool novaExpressao_ = false;
    std::string status_;

    void limparGrafico() {
        raiz_.reset();
        novaExpressao_ = true;
        status_.clear();
    }

    void plotarExpressao() {
        if (campo_.valor.find_first_not_of(' ') == std::string::npos) {
            limparGrafico();
            return;
        }
        try {
            raiz_ = analisarExpressao(campo_.valor);
            novaExpressao_ = true;
            campo_.focado = false;
            status_.clear();
        } catch (const std::exception& falha) {
            status_ = falha.what();
        }
    }

    void desenharStatus(Font fonte, const Layout& tela) const {
        constexpr float tamanho = 15;
        const float largura = tela.larguraLateral - 36;
        std::istringstream palavras(status_);
        std::string linha;
        std::string palavra;
        float y = 161;
        BeginScissorMode(18, static_cast<int>(y), static_cast<int>(largura),
                         static_cast<int>(tela.fimPlano - y - 12));
        while (palavras >> palavra) {
            const std::string candidata = linha.empty() ? palavra : linha + " " + palavra;
            if (!linha.empty() && medir(fonte, candidata.c_str(), tamanho) > largura) {
                escrever(fonte, linha.c_str(), {18, y}, tamanho, erro);
                linha = palavra;
                y += 20;
            } else {
                linha = candidata;
            }
        }
        escrever(fonte, linha.c_str(), {18, y}, tamanho, erro);
        EndScissorMode();
    }
};

} // namespace

void executarCalculadora() {
    const FonteInterface fontes;
    Calculadora calculadora;
    while (!WindowShouldClose()) {
        Layout layout = calculadora.layout();
        if (layout.largura < 750 || layout.altura < 560) {
            BeginDrawing();
            ClearBackground(WHITE);
            escrever(fontes.fonte(), "Aumente a janela", {20, 24}, 20, texto);
            EndDrawing();
            continue;
        }
        calculadora.atualizar(layout, fontes.fonte());
        BeginDrawing();
        calculadora.desenhar(layout, fontes.fonte());
        EndDrawing();
    }
}

} // namespace grafica
