#pragma once

#include <raylib.h>

#include <vector>

namespace grafica {

struct No;

class PlanoCartesiano {
  public:
    void moverCamera(Rectangle area, bool atalhos, bool mouseNoPlano);
    void centralizar();
    void ajustarZoom(Vector2 ancora, float passos);
    void renderizar(Rectangle area, const No* raiz, bool novaExpressao, Font fonte);

  private:
    struct Segmento {
        Vector2 inicio;
        Vector2 fim;
    };

    Camera2D camera_{{0, 0}, {0, 0}, 0, 1};
    Rectangle ultimaArea_{};
    Vector2 ultimoAlvo_{};
    float ultimoZoom_ = 0;
    bool arrastando_ = false;
    bool temPontosReais_ = false;
    std::vector<Vector2> pontosVisiveis_;
    std::vector<Segmento> segmentos_;

    void atualizarCurva(Rectangle area, const No& raiz);
};

} // namespace grafica
