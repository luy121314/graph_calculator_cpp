#include "expressao.hpp"

#include <cctype>
#include <locale>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

namespace grafica {
namespace {

using std::make_unique;
using std::move;
using std::runtime_error;
using std::string;
using std::to_string;
using std::vector;

// Tipos de tokens encontrados na entrada.
enum class TipoToken {
    Numero,
    Nome,
    Soma,
    Subtracao,
    Multiplicacao,
    Divisao,
    Potencia,
    AbrePar,
    FechaPar,
    Fim
};
struct Token {
    TipoToken tipo;
    string texto;
    size_t posicao;
};
// O lexer preserva a posição de cada token na expressão normalizada.
vector<Token> tokenizar(const string& s) {
    vector<Token> tokens;
    for (std::size_t i = 0; i < s.size();) {
        const std::size_t inicio = i;
        const auto c = static_cast<unsigned char>(s[i]);
        if (std::isdigit(c) || s[i] == '.') {
            bool temDigito = false, temPonto = false;
            while (i < s.size()) {
                unsigned char atual = static_cast<unsigned char>(s[i]);
                if (std::isdigit(atual)) {
                    temDigito = true;
                } else if (s[i] != '.') {
                    break;
                } else if (temPonto) {
                    throw runtime_error("Número com dois pontos decimais na posição " +
                                        to_string(i));
                } else {
                    temPonto = true;
                }
                ++i;
            }
            if (!temDigito)
                throw runtime_error("Número inválido na posição " + to_string(inicio));
            tokens.push_back({TipoToken::Numero, s.substr(inicio, i - inicio), inicio});
            continue;
        }
        if (std::isalpha(c)) {
            while (i < s.size() && std::isalpha(static_cast<unsigned char>(s[i])))
                ++i;
            tokens.push_back({TipoToken::Nome, s.substr(inicio, i - inicio), inicio});
            continue;
        }
        TipoToken tipo;
        switch (s[i]) {
        case '+':
            tipo = TipoToken::Soma;
            break;
        case '-':
            tipo = TipoToken::Subtracao;
            break;
        case '*':
            tipo = TipoToken::Multiplicacao;
            break;
        case '/':
            tipo = TipoToken::Divisao;
            break;
        case '^':
            tipo = TipoToken::Potencia;
            break;
        case '(':
            tipo = TipoToken::AbrePar;
            break;
        case ')':
            tipo = TipoToken::FechaPar;
            break;
        default:
            throw runtime_error("Caractere inválido na posição " + to_string(i));
        }
        tokens.push_back({tipo, s.substr(i, 1), i});
        ++i;
    }
    tokens.push_back({TipoToken::Fim, "", s.size()});
    return tokens;
}
Arvore criarNo(TipoNo tipo, string texto, Arvore esquerda = nullptr, Arvore direita = nullptr) {
    auto no = make_unique<No>();
    no->tipo = tipo;
    no->texto = move(texto);
    no->esquerda = move(esquerda);
    no->direita = move(direita);
    if (tipo == TipoNo::Numero) {
        // A sintaxe do lexer usa ponto decimal, independentemente do locale.
        std::istringstream numero(no->texto);
        numero.imbue(std::locale::classic());
        if (!(numero >> no->valor)) {
            throw runtime_error("Número fora do intervalo: " + no->texto);
        }
    }
    return no;
}
// Cada nível do parser constrói o ramo correspondente à sua precedência.
class Parser {
    vector<Token> tokens;
    size_t pos = 0;
    const Token& atual() const { return tokens[pos]; }
    bool aceitar(TipoToken tipo) {
        if (atual().tipo != tipo)
            return false;
        ++pos;
        return true;
    }
    void exigir(TipoToken tipo, const string& mensagem) {
        if (!aceitar(tipo))
            throw runtime_error(mensagem + " na posição " + to_string(atual().posicao));
    }
    // + e - possuem menor prioridade.
    Arvore expressao() {
        Arvore esquerda = termo();
        while (true) {
            if (aceitar(TipoToken::Soma)) {
                esquerda = criarNo(TipoNo::Binario, "+", move(esquerda), termo());
            } else if (aceitar(TipoToken::Subtracao)) {
                esquerda = criarNo(TipoNo::Binario, "-", move(esquerda), termo());
            } else {
                break;
            }
        }
        return esquerda;
    }
    // * e /, incluindo multiplicação implícita: 3x, 2(x+1).
    Arvore termo() {
        Arvore esquerda = unario();
        while (true) {
            if (aceitar(TipoToken::Multiplicacao)) {
                esquerda = criarNo(TipoNo::Binario, "*", move(esquerda), unario());
            } else if (aceitar(TipoToken::Divisao)) {
                esquerda = criarNo(TipoNo::Binario, "/", move(esquerda), unario());
            } else if (atual().tipo == TipoToken::Numero || atual().tipo == TipoToken::Nome ||
                       atual().tipo == TipoToken::AbrePar) {
                esquerda = criarNo(TipoNo::Binario, "*", move(esquerda), unario());
            } else {
                break;
            }
        }
        return esquerda;
    }
    // Sinais unários: -x, +x, -(x+1).
    Arvore unario() {
        if (aceitar(TipoToken::Soma))
            return unario();
        if (aceitar(TipoToken::Subtracao))
            return criarNo(TipoNo::Unario, "neg", unario());
        return potencia();
    }
    // Potência: associativa à direita, 2^3^2 = 2^(3^2).
    Arvore potencia() {
        Arvore base = primario();
        if (aceitar(TipoToken::Potencia))
            base = criarNo(TipoNo::Binario, "^", move(base), unario());
        return base;
    }
    // Números, nomes, funções e expressões entre parênteses.
    Arvore primario() {
        if (atual().tipo == TipoToken::Numero) {
            string numero = atual().texto;
            ++pos;
            return criarNo(TipoNo::Numero, numero);
        }
        if (atual().tipo == TipoToken::Nome) {
            string nome = atual().texto;
            ++pos;
            if (nome == "x")
                return criarNo(TipoNo::Variavel, nome);
            if (nome == "pi" || nome == "e")
                return criarNo(TipoNo::Constante, nome);
            if (nome == "sen" || nome == "sin" || nome == "cos" || nome == "tan" || nome == "tg" ||
                nome == "sqrt" || nome == "raiz" || nome == "ln" || nome == "log" ||
                nome == "abs" || nome == "exp") {
                exigir(TipoToken::AbrePar, "Esperado '(' após a função " + nome);
                Arvore argumento = expressao();
                exigir(TipoToken::FechaPar, "Esperado ')' após o argumento");
                return criarNo(TipoNo::Funcao, nome, move(argumento));
            }
            throw runtime_error("Nome desconhecido: " + nome);
        }
        if (aceitar(TipoToken::AbrePar)) {
            Arvore dentro = expressao();
            exigir(TipoToken::FechaPar, "Esperado ')'");
            return dentro;
        }
        throw runtime_error("Expressão inesperada na posição " + to_string(atual().posicao));
    }

  public:
    explicit Parser(vector<Token> t) : tokens(move(t)) {}
    Arvore analisar() {
        Arvore raiz = expressao();
        exigir(TipoToken::Fim, "Token inesperado após a expressão");
        return raiz;
    }
};

} // namespace

Arvore analisarExpressao(const std::string& entrada) {
    if (entrada.size() > 4096) {
        throw std::length_error("A expressão pode ter até 4096 caracteres.");
    }

    // Preserva a normalização dos protótipos e o prefixo opcional f(x)=.
    std::string expressao;
    expressao.reserve(entrada.size());
    for (unsigned char caractere : entrada) {
        if (!std::isspace(caractere)) {
            expressao += static_cast<char>(caractere);
        }
    }
    if (expressao.rfind("f(x)=", 0) == 0) {
        expressao.erase(0, 5);
    }
    return Parser(tokenizar(expressao)).analisar();
}

void imprimirAST(const No* no, std::ostream& saida, int nivel) {
    if (!no) {
        return;
    }
    saida << std::string(nivel * 2, ' ') << no->texto << '\n';
    imprimirAST(no->esquerda.get(), saida, nivel + 1);
    imprimirAST(no->direita.get(), saida, nivel + 1);
}

} // namespace grafica
