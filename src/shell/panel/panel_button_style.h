#pragma once

#include "ui/controls/button.h"
#include "ui/style.h"

namespace panel_button_style {

  // Acciones de icono en cabeceras: fantasma, igual que la ✕ de cerrar. Los botones con recuadro quedan para las
  // acciones principales.
  inline void configureHeaderIconButton(Button& button, float /*scale*/) { button.setVariant(ButtonVariant::Ghost); }

} // namespace panel_button_style
