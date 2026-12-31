#include "render/core/color.h"

namespace {
  constexpr Color kClear = rgba(0.0F, 0.0F, 0.0F, 0.0F);
  constexpr Color kLight = rgba(0.9F, 0.8F, 0.7F, 1.0F);
  constexpr Color kDark = rgba(0.1F, 0.2F, 0.3F, 1.0F);

  // Entrar o salir de "transparente" solo cambia la opacidad: el tono no pasa por negro.
  static_assert(lerpColor(kClear, kLight, 0.5F) == rgba(0.9F, 0.8F, 0.7F, 0.5F));
  static_assert(lerpColor(kLight, kClear, 0.5F) == rgba(0.9F, 0.8F, 0.7F, 0.5F));
  static_assert(lerpColor(kClear, kClear, 0.5F) == kClear);
  // Entre colores opacos sigue siendo la mezcla lineal, y los extremos son exactos.
  static_assert(lerpColor(kDark, kLight, 0.5F).r == 0.1F + (0.9F - 0.1F) * 0.5F);
  static_assert(lerpColor(kDark, kLight, 0.0F) == kDark);
} // namespace

int main() { return 0; }
