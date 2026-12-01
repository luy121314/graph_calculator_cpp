#pragma once

namespace grafica {

struct No;

// NaN indica uma amostra fora do domínio ou com resultado não finito.
double amostrar(const No& raiz, double x);

} // namespace grafica
