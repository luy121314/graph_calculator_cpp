#pragma once

#include <iosfwd>
#include <memory>
#include <string>

namespace grafica {

enum class TipoNo { Numero, Variavel, Constante, Binario, Unario, Funcao };

// Cada nó possui seus filhos. Operadores binários usam os dois ramos.
// Sinais e funções usam a esquerda. Folhas guardam um literal ou um nome.
struct No {
    TipoNo tipo;
    std::string texto;
    double valor = 0.0;
    std::unique_ptr<No> esquerda;
    std::unique_ptr<No> direita;
};

using Arvore = std::unique_ptr<No>;

Arvore analisarExpressao(const std::string& entrada);
void imprimirAST(const No* no, std::ostream& saida, int nivel = 0);

// Percorre a árvore em pós-ordem e substitui x pelo valor da amostra.
// Operações fora do domínio real podem lançar std::domain_error.
double calcula(const No* no, double x);

} // namespace grafica
