#pragma once

// OKARU: transición continua entre el greeter y la sesión. El cuadro de paso es el fondo como lo dibujan el bloqueo y
// el greeter (reducido, desenfocado y bajo un velo negro del 55 %):
// - se deja en /dev/fb0, que es lo que el kernel muestra al cerrar sesión hasta que el greeter toma la pantalla;
// - su tono medio va a misc.background_color de Hyprland (hypr/oka/fondo.lua, que aplica la plantilla de colores),
//   el color de la pantalla al iniciar sesión hasta que la shell pinta el fondo;
// - la shell lo usa como primer cuadro del fondo al arrancar y funde de él al fondo nítido.

#include "render/core/color.h"
#include "render/core/image_file_loader.h"

#include <optional>
#include <string>

namespace okaru::session_frame {

  // El fondo reducido a 384 px, con el mismo desenfoque de caja que el greeter y el velo ya aplicado (opaco).
  [[nodiscard]] std::optional<LoadedImageFile> blurredVeiled(const std::string& path);

  [[nodiscard]] Color averageColor(const LoadedImageFile& image);

  // RGBA de arriba hacia abajo, recortado y escalado (lineal) al tamaño de fb0. Solo framebuffers de 32 bpp.
  bool writeFramebuffer(
      const LoadedImageFile& image, const std::string& fbDir = "/sys/class/graphics/fb0",
      const std::string& device = "/dev/fb0"
  );

  // Contenido de hypr/oka/fondo.lua.
  [[nodiscard]] std::string hyprBackgroundLua(const Color& color);

  // Escribe hypr/oka/fondo.lua si cambió (Hyprland recarga la config con cada escritura).
  void writeHyprBackground(const Color& color);

} // namespace okaru::session_frame
