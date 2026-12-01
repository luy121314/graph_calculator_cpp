#include "amostragem.hpp"
#include "core/expressao.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace {

void imprimirPontos(const grafica::No& raiz) {
    double x = 0.0;
    double incremento = 0.0;
    int quantidade = 0;
    std::cout << "\nDigite o começo do intervalo de pontos: ";
    std::cin >> x;
    std::cout << "Digite o número de pontos: ";
    std::cin >> quantidade;
    std::cout << "Digite o incremento dos pontos: ";
    if (!(std::cin >> incremento) || !std::isfinite(x) || !std::isfinite(incremento) ||
        incremento == 0.0 || quantidade <= 0) {
        throw std::invalid_argument("Informe um começo finito, uma quantidade positiva e um "
                                    "incremento finito diferente de zero.");
    }

    // O protótipo avança até a primeira amostra válida e limita as tentativas.
    double y = grafica::amostrar(raiz, x);
    for (int tentativa = 0; !std::isfinite(y) && tentativa < 1000; ++tentativa) {
        x += incremento;
        y = grafica::amostrar(raiz, x);
    }
    if (!std::isfinite(y)) {
        throw std::runtime_error("Nenhum ponto inicial encontrado no domínio da função.");
    }

    std::set<std::pair<double, double>> pontos;
    const long long limite = std::max(1000LL, 2LL * quantidade);
    for (long long tentativa = 0; quantidade > 0 && tentativa < limite;
         ++tentativa, x += incremento, y = grafica::amostrar(raiz, x)) {
        if (std::isfinite(y)) {
            pontos.emplace(x, y);
            --quantidade;
        }
    }

    std::cout << "Aqui estão todos os seus pontos:\n";
    for (const auto& [abscissa, ordenada] : pontos) {
        std::cout << '(' << abscissa << ',' << ordenada << ")\n";
    }
}

} // namespace

int main(int argc, char* argv[]) {
    const bool mostrarAST = argc == 2 && std::string_view(argv[1]) == "--ast";
    if (argc != 1 && !mostrarAST) {
        std::cerr << "Uso: " << argv[0] << " [--ast]\n";
        return 1;
    }

    std::cout << "Digite a função (ex.: f(x)=3x^2+sen(x)):\n";
    try {
        std::string entrada;
        std::getline(std::cin, entrada);
        auto raiz = grafica::analisarExpressao(entrada);
        if (mostrarAST) {
            std::cout << "\nAST construída:\n";
            grafica::imprimirAST(raiz.get(), std::cout);
        } else {
            imprimirPontos(*raiz);
        }
    } catch (const std::exception& erro) {
        std::cerr << "Erro: " << erro.what() << '\n';
        return 1;
    }
    return 0;
}
