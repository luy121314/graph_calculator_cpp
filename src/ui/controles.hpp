#pragma once

#include <raylib.h>

#include <algorithm>

namespace grafica::ui {

inline constexpr Color texto{28, 38, 55, 255};
inline constexpr Color secundario{83, 96, 115, 255};
inline constexpr Color borda{215, 223, 234, 255};
inline constexpr Color destaque{38, 89, 204, 255};
inline constexpr Color selecao{221, 232, 255, 255};

inline void escrever(Font fonte, const char* valor, Vector2 posicao, float tamanho, Color cor) {
    DrawTextEx(fonte, valor, posicao, tamanho, 0.6f, cor);
}

inline float medir(Font fonte, const char* valor, float tamanho) {
    return MeasureTextEx(fonte, valor, tamanho, 0.6f).x;
}

inline bool apontado(Rectangle area) { return CheckCollisionPointRec(GetMousePosition(), area); }

inline void caixa(Rectangle area, Color cor) {
    DrawRectangleRounded(area, 12.0f / std::min(area.width, area.height), 8, cor);
}

enum class EstiloBotao { Neutro, Suave, Principal };

inline bool botao(Font fonte, Rectangle area, const char* rotulo,
                  EstiloBotao estilo = EstiloBotao::Neutro, float tamanho = 16) {
    const bool sobre = apontado(area);
    const bool principal = estilo == EstiloBotao::Principal;
    Color cor = sobre ? Color{239, 244, 253, 255} : WHITE;
    if (principal) {
        cor = sobre ? Color{30, 72, 175, 255} : destaque;
    } else if (estilo == EstiloBotao::Suave) {
        cor = sobre ? Color{208, 224, 254, 255} : selecao;
    }

    caixa(area, principal ? cor : borda);
    caixa({area.x + 1, area.y + 1, area.width - 2, area.height - 2}, cor);
    escrever(fonte, rotulo,
             {area.x + (area.width - medir(fonte, rotulo, tamanho)) / 2,
              area.y + (area.height - tamanho) / 2},
             tamanho, principal ? WHITE : texto);
    return sobre;
}

} // namespace grafica::ui
