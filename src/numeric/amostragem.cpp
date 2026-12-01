#include "amostragem.hpp"

#include "core/expressao.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

namespace grafica {

double amostrar(const No& raiz, double x) {
    if (std::isfinite(x)) {
        try {
            const double y = calcula(&raiz, x);
            if (std::isfinite(y)) {
                return y;
            }
        } catch (const std::domain_error&) {
            // A lacuna afeta somente esta abscissa.
        }
    }
    return std::numeric_limits<double>::quiet_NaN();
}

} // namespace grafica
