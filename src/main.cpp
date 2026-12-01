#include "ui/calculadora.hpp"

#include <raylib.h>

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1120, 680, "Calculadora gráfica");
    if (!IsWindowReady()) {
        return 1;
    }
    SetWindowMinSize(750, 560);
    SetTargetFPS(60);

    grafica::executarCalculadora();

    CloseWindow();
    return 0;
}
