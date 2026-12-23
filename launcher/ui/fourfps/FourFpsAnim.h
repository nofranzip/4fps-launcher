#pragma once
// 4fps - animaciones ligeras de la interfaz. Solo gastan mientras duran (menos de medio segundo):
// en reposo no hay timers ni efectos activos. En PCs de poca RAM (modo ligero) no se instalan.
#include <functional>

class QColor;
class QWidget;

namespace fps {
// Brillo al pasar el mouse y onda al hacer clic en los botones principales y del menú.
void installButtonAnimations(QWidget* root, std::function<QColor()> accent);
// La página entra deslizándose unos píxeles.
void slideIn(QWidget* page);
}  // namespace fps
