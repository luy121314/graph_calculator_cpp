#include "matrix_image.hpp"

#include "numeric/amostragem.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>

namespace grafica {
namespace {

constexpr float unidade = 75.0f;
constexpr Color linhaMalha{225, 231, 239, 255};
constexpr Color linhaEixo{126, 137, 154, 255};
constexpr Color rotulo{76, 88, 106, 255};
constexpr Color curva{38, 89, 204, 255};

Vector2 centro(Rectangle area) { return {area.x + area.width / 2, area.y + area.height / 2}; }

void escrever(Font fonte, const char* texto, float x, float y, float tamanho, Color cor) {
    DrawTextEx(fonte, texto, {x, y}, tamanho, 0.75f, cor);
}

float passoMalha(float zoom) {
    const float desejado = 52.0f / (unidade * zoom);
    const float base = std::pow(10.0f, std::floor(std::log10(desejado)));
    for (float fator : {1.0f, 2.0f, 5.0f}) {
        if (base * fator >= desejado) {
            return base * fator;
        }
    }
    return base * 10.0f;
}

void matrix_calc(Rectangle area, Camera2D camera, Font fonte) {
    const Vector2 inicio = GetScreenToWorld2D({area.x, area.y}, camera);
    const Vector2 fim = GetScreenToWorld2D({area.x + area.width, area.y + area.height}, camera);
    const Vector2 origem = GetWorldToScreen2D({0, 0}, camera);
    const float passo = passoMalha(camera.zoom);
    const float celula = passo * unidade;

    // Os índices limitam o desenho às linhas e colunas da região visível.
    const int colInicial = static_cast<int>(std::ceil(inicio.x / celula));
    const int colFinal = static_cast<int>(std::floor(fim.x / celula));
    const int linhaInicial = static_cast<int>(std::ceil(inicio.y / celula));
    const int linhaFinal = static_cast<int>(std::floor(fim.y / celula));
    const float yRotulo = std::clamp(origem.y + 6, area.y + 5, area.y + area.height - 19);
    const float xRotulo = std::clamp(origem.x + 7, area.x + 6, area.x + area.width - 48);
    const bool eixoXVisivel = linhaInicial <= 0 && linhaFinal >= 0;
    const bool eixoYVisivel = colInicial <= 0 && colFinal >= 0;

    for (int i = colInicial; i <= colFinal; ++i) {
        const float x = GetWorldToScreen2D({i * celula, 0}, camera).x;
        DrawLineV({x, area.y}, {x, area.y + area.height}, i == 0 ? linhaEixo : linhaMalha);
        if (i != 0 && x > area.x + 10 && x < area.x + area.width - 22) {
            char valor[24];
            std::snprintf(valor, sizeof(valor), "%.5g", static_cast<double>(i) * passo);
            escrever(fonte, valor, x + 4, yRotulo, 12, rotulo);
        }
    }
    for (int i = linhaInicial; i <= linhaFinal; ++i) {
        const float y = GetWorldToScreen2D({0, i * celula}, camera).y;
        DrawLineV({area.x, y}, {area.x + area.width, y}, i == 0 ? linhaEixo : linhaMalha);
        if (i != 0 && y > area.y + 18 && y < area.y + area.height - 5) {
            char valor[24];
            std::snprintf(valor, sizeof(valor), "%.5g", -static_cast<double>(i) * passo);
            escrever(fonte, valor, xRotulo, y - 16, 12, rotulo);
        }
    }

    if (eixoXVisivel) {
        escrever(fonte, "x", area.x + area.width - 17, origem.y - 19, 15, rotulo);
    }
    if (eixoYVisivel) {
        escrever(fonte, "y", origem.x + 7, area.y + 6, 15, rotulo);
    }
    if (eixoXVisivel && eixoYVisivel) {
        escrever(fonte, "0", xRotulo, yRotulo, 12, rotulo);
    }
}

} // namespace

void PlanoCartesiano::centralizar() {
    camera_.target = {0, 0};
    camera_.zoom = 1;
}

void PlanoCartesiano::ajustarZoom(Vector2 ancora, float passos) {
    const Vector2 antes = GetScreenToWorld2D(ancora, camera_);
    camera_.zoom = std::clamp(camera_.zoom * std::pow(1.2f, passos), 0.025f, 40.0f);
    const Vector2 depois = GetScreenToWorld2D(ancora, camera_);
    camera_.target.x += antes.x - depois.x;
    camera_.target.y += antes.y - depois.y;
}

void PlanoCartesiano::moverCamera(Rectangle area, bool atalhos, bool mouseNoPlano) {
    camera_.offset = centro(area);
    const Vector2 mouse = GetMousePosition();
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        arrastando_ = mouseNoPlano;
    }
    arrastando_ = arrastando_ && IsMouseButtonDown(MOUSE_BUTTON_LEFT) && IsWindowFocused();
    if (arrastando_) {
        const Vector2 delta = GetMouseDelta();
        camera_.target.x -= delta.x / camera_.zoom;
        camera_.target.y -= delta.y / camera_.zoom;
    }
    if (mouseNoPlano) {
        const float roda = GetMouseWheelMove();
        if (roda != 0.0f) {
            ajustarZoom(mouse, roda);
        }
    }

    if (atalhos) {
        const bool rapido = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
        const float velocidade = (rapido ? 1200.0f : 420.0f) * GetFrameTime() / camera_.zoom;
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) {
            camera_.target.y -= velocidade;
        }
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) {
            camera_.target.x -= velocidade;
        }
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) {
            camera_.target.y += velocidade;
        }
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) {
            camera_.target.x += velocidade;
        }
    }

    // Mantém a conversão dos índices da grade dentro da precisão da Camera2D.
    constexpr float limite = 1000000.0f;
    camera_.target.x = std::clamp(camera_.target.x, -limite, limite);
    camera_.target.y = std::clamp(camera_.target.y, -limite, limite);
}

void PlanoCartesiano::atualizarCurva(Rectangle area, const No& raiz) {
    pontosVisiveis_.clear();
    segmentos_.clear();
    temPontosReais_ = false;

    const Vector2 origem = GetWorldToScreen2D({0, 0}, camera_);
    const double escala = static_cast<double>(unidade) * camera_.zoom;
    const auto avaliar = [&](double pixel) { return amostrar(raiz, (pixel - origem.x) / escala); };
    const auto projetar = [&](double y) { return origem.y - y * escala; };
    const double topo = area.y;
    const double base = area.y + area.height;
    const double direita = area.x + area.width;

    double pixelAnterior = area.x;
    double valorAnterior = std::numeric_limits<double>::quiet_NaN();
    // A amostragem acompanha a resolução da janela. O ponto médio ajuda
    // a identificar lacunas de domínio e saltos através de assíntotas.
    for (double pixel = area.x; pixel <= direita; pixel += 1.0) {
        const double valor = avaliar(pixel);
        if (std::isfinite(valor)) {
            temPontosReais_ = true;
            const double y = projetar(valor);
            if (y >= topo && y <= base) {
                pontosVisiveis_.push_back({static_cast<float>(pixel), static_cast<float>(y)});
            }
            if (std::isfinite(valorAnterior)) {
                const double yAnterior = projetar(valorAnterior);
                const bool fora = (y < topo && yAnterior < topo) || (y > base && yAnterior > base);
                if (!fora) {
                    const double meio = avaliar((pixelAnterior + pixel) / 2);
                    const auto [menor, maior] = std::minmax(valor, valorAnterior);
                    const double margem = 3.0 / escala;
                    if (std::isfinite(meio) && meio >= menor - margem && meio <= maior + margem) {
                        const auto limitar = [&](double coordenada) {
                            return static_cast<float>(
                                std::clamp(coordenada, topo - 10000, base + 10000));
                        };
                        segmentos_.push_back(
                            {{static_cast<float>(pixelAnterior), limitar(yAnterior)},
                             {static_cast<float>(pixel), limitar(y)}});
                    }
                }
            }
        }
        pixelAnterior = pixel;
        valorAnterior = valor;
    }
}

void PlanoCartesiano::renderizar(Rectangle area, const No* raiz, bool novaExpressao, Font fonte) {
    camera_.offset = centro(area);
    if (novaExpressao || ultimoZoom_ != camera_.zoom || ultimoAlvo_.x != camera_.target.x ||
        ultimoAlvo_.y != camera_.target.y || ultimaArea_.x != area.x || ultimaArea_.y != area.y ||
        ultimaArea_.width != area.width || ultimaArea_.height != area.height) {
        if (raiz) {
            atualizarCurva(area, *raiz);
        } else {
            pontosVisiveis_.clear();
            segmentos_.clear();
            temPontosReais_ = false;
        }
        ultimoZoom_ = camera_.zoom;
        ultimoAlvo_ = camera_.target;
        ultimaArea_ = area;
    }

    DrawRectangleRec(area, WHITE);
    BeginScissorMode(static_cast<int>(area.x), static_cast<int>(area.y),
                     static_cast<int>(area.width), static_cast<int>(area.height));
    matrix_calc(area, camera_, fonte);
    for (Vector2 ponto : pontosVisiveis_) {
        DrawPixelV(ponto, curva);
    }
    for (const Segmento& segmento : segmentos_) {
        DrawLineEx(segmento.inicio, segmento.fim, 2.5f, curva);
    }
    if (raiz && !temPontosReais_) {
        const char* aviso = "Sem pontos reais";
        const auto medida = MeasureTextEx(fonte, aviso, 17, 0.75f);
        const Vector2 meio = centro(area);
        DrawRectangleRec({meio.x - medida.x / 2 - 14, meio.y - 20, medida.x + 28, 40},
                         {243, 246, 250, 255});
        escrever(fonte, aviso, meio.x - medida.x / 2, meio.y - medida.y / 2, 17, rotulo);
    }
    EndScissorMode();
}

} // namespace grafica
