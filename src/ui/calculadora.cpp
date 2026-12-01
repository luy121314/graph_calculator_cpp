#include "calculadora.hpp"

#include "core/expressao.hpp"
#include "plot/matrix_image.hpp"

#include <raylib.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <sstream>
#include <string>

namespace grafica {
namespace {

constexpr Color fundo{11, 19, 27, 255};
constexpr Color painel{19, 32, 43, 255};
constexpr Color borda{46, 66, 81, 255};
constexpr Color texto{235, 244, 247, 255};
constexpr Color secundario{161, 183, 198, 255};
constexpr Color destaque{103, 237, 192, 255};
constexpr Color erro{255, 166, 152, 255};
constexpr Color escuro{13, 37, 36, 255};
constexpr float espacamento = 0.6f;

void escrever(Font fonte, const char* valor, Vector2 posicao, float tamanho, Color cor) {
    DrawTextEx(fonte, valor, posicao, tamanho, espacamento, cor);
}

float medir(Font fonte, const char* valor, float tamanho) {
    return MeasureTextEx(fonte, valor, tamanho, espacamento).x;
}

bool apontado(Rectangle area) { return CheckCollisionPointRec(GetMousePosition(), area); }

void caixa(Rectangle area, Color cor) {
    DrawRectangleRounded(area, 12.0f / std::min(area.width, area.height), 8, cor);
}

bool botao(Font fonte, Rectangle area, const char* rotulo, bool principal = false) {
    const bool sobre = apontado(area);
    const Color superficie = principal ? (sobre ? Color{142, 249, 212, 255} : destaque)
                                       : (sobre ? Color{54, 78, 92, 255} : borda);
    caixa(area, superficie);
    const float tamanho = principal ? 17.0f : 15.0f;
    escrever(fonte, rotulo,
             {area.x + (area.width - medir(fonte, rotulo, tamanho)) / 2,
              area.y + (area.height - tamanho) / 2},
             tamanho, principal ? escuro : texto);
    return sobre;
}

// O campo edita a sintaxe ASCII do parser, incluindo seleção e área de transferência.
class CampoExpressao {
  public:
    std::string valor = "sen(x) + x/4";
    bool focado = false;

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
                    return "Use caracteres ASCII e operadores como * e ^.";
                }
                if (!substituir(copia)) {
                    return "A expressão pode ter até 4096 caracteres.";
                }
            }
        }

        atualizarCursor(shift);
        if (repetir(KEY_BACKSPACE)) {
            if (cursor_ == ancora_ && cursor_ > 0) {
                --ancora_;
            }
            substituir("");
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
                return "Use caracteres ASCII e operadores como * e ^.";
            }
            if (!substituir(std::string(1, static_cast<char>(c)))) {
                return "A expressão pode ter até 4096 caracteres.";
            }
        }
        return {};
    }

    void definir(const char* expr) {
        valor = expr;
        cursor_ = ancora_ = valor.size();
        rolagem_ = 0;
    }

    void desenhar(Rectangle area, Font fonte) {
        caixa(area, focado ? destaque : borda);
        caixa({area.x + 1, area.y + 1, area.width - 2, area.height - 2}, fundo);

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
            DrawRectangleRec({x + esquerda, y - 3, direita - esquerda, tamanho + 6},
                             {41, 85, 91, 255});
        }
        escrever(fonte, valor.c_str(), {x, y}, tamanho, texto);
        if (focado && cursor_ == ancora_ && std::fmod(GetTime(), 1.0) < 0.62) {
            DrawLineV({x + caret, y - 2}, {x + caret, y + tamanho + 2}, destaque);
        }
        EndScissorMode();
    }

  private:
    static constexpr float margem = 12.0f;
    static constexpr float tamanho = 19.0f;
    std::size_t cursor_ = valor.size();
    std::size_t ancora_ = cursor_;
    float rolagem_ = 0;

    std::size_t inicio() const { return std::min(cursor_, ancora_); }
    std::size_t fim() const { return std::max(cursor_, ancora_); }

    static bool ascii(int c) { return c >= 32 && c <= 126; }
    static bool repetir(int tecla) { return IsKeyPressed(tecla) || IsKeyPressedRepeat(tecla); }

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

    void atualizarCursor(bool selecionar) {
        if (repetir(KEY_LEFT)) {
            cursor_ = !selecionar && cursor_ != ancora_ ? inicio()
                                                        : std::max(cursor_, std::size_t{1}) - 1;
        } else if (repetir(KEY_RIGHT)) {
            cursor_ =
                !selecionar && cursor_ != ancora_ ? fim() : std::min(cursor_ + 1, valor.size());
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
        std::array<int, 191> codepoints;
        std::iota(codepoints.begin(), codepoints.begin() + 95, 32);
        std::iota(codepoints.begin() + 95, codepoints.end(), 160);
        for (const char* caminho : caminhos) {
            if (FileExists(caminho)) {
                fonte_ = LoadFontEx(caminho, 38, codepoints.data(),
                                   static_cast<int>(codepoints.size()));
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

constexpr std::array<const char*, 4> exemplos{"x^2", "sen(x)", "1/x", "raiz(x)"};

struct Layout {
    float largura = static_cast<float>(GetScreenWidth());
    float altura = static_cast<float>(GetScreenHeight());
    Rectangle lateral{20, 82, 294, altura - 102};
    Rectangle fundoGrafico{330, 82, largura - 350, altura - 102};
    Rectangle campo{38, 143, 258, 43};
    Rectangle plotar{38, 196, 258, 40};
    Rectangle centralizar{largura - 144, 93, 112, 32};
    Rectangle ampliar{largura - 224, 93, 32, 32};
    Rectangle reduzir{largura - 184, 93, 32, 32};
    Rectangle grade{331, 136, largura - 352, altura - 157};

    Rectangle exemplo(std::size_t indice) const {
        return {38.0f + 132.0f * (indice % 2), 289.0f + 37.0f * (indice / 2), 126, 30};
    }
};

class Calculadora {
  public:
    void atualizar(const Layout& layout, Font fonte) {
        const bool clique = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        if (clique) {
            campo_.clicar(layout.campo, fonte);
        }
        if (IsKeyPressed(KEY_TAB)) {
            if (campo_.focado) {
                campo_.focado = false;
            } else {
                campo_.selecionarTudo();
            }
        }
        SetMouseCursor(apontado(layout.campo) ? MOUSE_CURSOR_IBEAM : MOUSE_CURSOR_DEFAULT);
        if (campo_.focado) {
            const std::string aviso = campo_.editar();
            if (!aviso.empty()) {
                status_ = aviso;
            }
        }

        bool plotar = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) ||
                      (clique && apontado(layout.plotar));
        for (std::size_t i = 0; i < exemplos.size(); ++i) {
            if (clique && apontado(layout.exemplo(i))) {
                campo_.definir(exemplos[i]);
                plotar = true;
            }
        }
        if (plotar) {
            plotarExpressao();
        }

        plano_.moverCamera(layout.grade, !campo_.focado);
        if ((clique && apontado(layout.centralizar)) || (!campo_.focado && IsKeyPressed(KEY_R))) {
            plano_.centralizar();
        }
        const Vector2 centro{layout.grade.x + layout.grade.width / 2,
                             layout.grade.y + layout.grade.height / 2};
        if (clique && apontado(layout.ampliar)) {
            plano_.ajustarZoom(centro, 1);
        }
        if (clique && apontado(layout.reduzir)) {
            plano_.ajustarZoom(centro, -1);
        }
    }

    void desenhar(const Layout& layout, Font fonte) {
        ClearBackground(fundo);
        escrever(fonte, "Calculadora gráfica", {20, 24}, 33, texto);

        caixa(layout.lateral, painel);
        escrever(fonte, "Expressão", {38, 106}, 21, texto);
        campo_.desenhar(layout.campo, fonte);
        bool sobreBotao = botao(fonte, layout.plotar, "Plotar função", true);
        escrever(fonte, "Exemplos", {38, 256}, 17, secundario);
        for (std::size_t i = 0; i < exemplos.size(); ++i) {
            sobreBotao = botao(fonte, layout.exemplo(i), exemplos[i]) || sobreBotao;
        }

        if (!status_.empty()) {
            desenharStatus(fonte, layout);
        }
        const float rodape = layout.altura - 83;
        DrawLineV({38, rodape - 12}, {296, rodape - 12}, borda);
        escrever(fonte, "Arraste o plano para mover", {38, rodape}, 15, secundario);
        escrever(fonte, "Use a roda do mouse para o zoom", {38, rodape + 23}, 15, secundario);

        caixa(layout.fundoGrafico, painel);
        escrever(fonte, "Plano cartesiano", {348, 100}, 20, texto);
        sobreBotao = botao(fonte, layout.ampliar, "+") || sobreBotao;
        sobreBotao = botao(fonte, layout.reduzir, "-") || sobreBotao;
        sobreBotao = botao(fonte, layout.centralizar, "Centralizar") || sobreBotao;
        if (sobreBotao) {
            SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
        }
        plano_.renderizar(layout.grade, *raiz_, novaExpressao_, fonte);
        novaExpressao_ = false;
    }

  private:
    CampoExpressao campo_;
    Arvore raiz_ = analisarExpressao(campo_.valor);
    PlanoCartesiano plano_;
    bool novaExpressao_ = true;
    std::string status_;

    void plotarExpressao() {
        try {
            raiz_ = analisarExpressao(campo_.valor);
            novaExpressao_ = true;
            campo_.focado = false;
            status_.clear();
        } catch (const std::exception& falha) {
            status_ = falha.what();
            status_ += ". Gráfico anterior mantido.";
        }
    }

    void desenharStatus(Font fonte, const Layout& layout) const {
        constexpr float tamanho = 15;
        constexpr float largura = 258;
        std::istringstream palavras(status_);
        std::string linha;
        std::string palavra;
        float y = 367;
        BeginScissorMode(38, static_cast<int>(y), static_cast<int>(largura),
                         static_cast<int>(layout.altura - 100 - y));
        while (palavras >> palavra) {
            const std::string candidata = linha.empty() ? palavra : linha + " " + palavra;
            if (!linha.empty() && medir(fonte, candidata.c_str(), tamanho) > largura) {
                escrever(fonte, linha.c_str(), {38, y}, tamanho, erro);
                linha = palavra;
                y += 20;
            } else {
                linha = candidata;
            }
        }
        escrever(fonte, linha.c_str(), {38, y}, tamanho, erro);
        EndScissorMode();
    }
};

} // namespace

void executarCalculadora() {
    const FonteInterface fontes;
    Calculadora calculadora;
    while (!WindowShouldClose()) {
        const Layout layout;
        if (layout.largura < 750 || layout.altura < 560) {
            BeginDrawing();
            ClearBackground(fundo);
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
