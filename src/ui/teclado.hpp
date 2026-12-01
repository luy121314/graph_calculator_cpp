#pragma once

#include <raylib.h>

namespace grafica {

enum class AcaoTecla { Inserir, Funcao, Esquerda, Direita, Apagar, Limpar, Plotar };

struct Tecla {
    const char* rotulo;
    const char* entrada;
    AcaoTecla acao = AcaoTecla::Inserir;
    const char* rotuloAlternativo = nullptr;
};

class TecladoVirtual {
  public:
    // As teclas retornam comandos do editor. As abas só alteram o painel.
    const Tecla* clicar(Rectangle area);
    void desenhar(Rectangle area, Font fonte) const;

  private:
    bool abaFuncoes_ = false;
};

} // namespace grafica
