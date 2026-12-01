#include "expressao.hpp"

#include <cmath>
#include <stdexcept>

namespace grafica {
namespace {

// As séries de Taylor dos protótipos preservam os termos iniciais e o limite
// de iterações. Cada termo multiplica o anterior por -x² e divide pelo
// produto dos dois próximos fatores do fatorial.
double my_cos(double x) {
    static const double pi2 = 2 * std::acos(-1.0L);
    x = std::fmod(x, pi2);
    double ans = 1, t = 1;
    x *= x;
    for (int i = 1; i < 60; i += 2) {
        t *= -x / (i * (i + 1));
        ans += t;
    }
    return ans;
}

double my_sin(double x) {
    static const double pi2 = 2 * std::acos(-1.0L);
    x = std::fmod(x, pi2);
    double ans = x, t = x;
    x *= x;
    for (int i = 2; i < 60; i += 2) {
        t *= -x / (i * (i + 1));
        ans += t;
    }
    return ans;
}

double my_tan(double x) { return my_sin(x) / my_cos(x); }

} // namespace

double calcula(const No* no, double x) {
    if (!no)
        throw std::logic_error("Nó inválido na AST");
    switch (no->tipo) {
    case TipoNo::Numero:
        return no->valor;
    case TipoNo::Variavel:
        return x;
    case TipoNo::Constante: {
        if (no->texto == "pi")
            return std::acos(-1.0L);
        if (no->texto == "e")
            return std::exp(1.0);
        throw std::logic_error("Constante desconhecida: " + no->texto);
    }
    case TipoNo::Unario: {
        double valor = calcula(no->esquerda.get(), x);
        if (no->texto == "neg")
            return -valor;
        throw std::logic_error("Operador unário desconhecido");
    }
    case TipoNo::Binario: {
        double a = calcula(no->esquerda.get(), x);
        double b = calcula(no->direita.get(), x);
        if (no->texto == "+")
            return a + b;
        if (no->texto == "-")
            return a - b;
        if (no->texto == "*")
            return a * b;
        if (no->texto == "/") {
            if (b == 0.0)
                throw std::domain_error("Divisão por zero");
            return a / b;
        }
        if (no->texto == "^")
            return std::pow(a, b);
        throw std::logic_error("Operador desconhecido: " + no->texto);
    }
    case TipoNo::Funcao: {
        double a = calcula(no->esquerda.get(), x);
        if (no->texto == "sen" || no->texto == "sin")
            return my_sin(a);
        if (no->texto == "cos")
            return my_cos(a);
        if (no->texto == "tan" || no->texto == "tg")
            return my_tan(a);
        if (no->texto == "sqrt" || no->texto == "raiz") {
            if (a < 0)
                throw std::domain_error("Raiz quadrada de número negativo");
            return std::sqrt(a);
        }
        if (no->texto == "ln") {
            if (a <= 0)
                throw std::domain_error("Logaritmo natural inválido");
            return std::log(a);
        }
        if (no->texto == "log") {
            if (a <= 0)
                throw std::domain_error("Logaritmo decimal inválido");
            return std::log10(a);
        }
        if (no->texto == "abs")
            return a < 0 ? -a : a;
        if (no->texto == "exp")
            return std::exp(a);
        throw std::logic_error("Função desconhecida: " + no->texto);
    }
    }
    throw std::logic_error("Tipo de nó desconhecido");
}
} // namespace grafica
