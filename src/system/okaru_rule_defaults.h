#pragma once

// OKARU: el instalador copia las reglas de ventana de fábrica una sola vez; esto lleva las nuevas a quien ya tiene
// OKARU y solo actualiza. Al arrancar compara las de fábrica (/usr/share/okaru/defaults) con las del usuario.

#include <cstdint>
#include <string>
#include <string_view>

namespace compositors::hyprland {
  class HyprlandRuntime;
}

namespace okaru::rule_defaults {

  enum class Syntax : std::uint8_t { HyprLua, NiriKdl };

  // `user` con las reglas de `factory` que le faltan, cada una tras la que la precede en fábrica. Una regla se reconoce
  // por la ventana a la que se aplica (match). `base` es la fábrica aplicada la última vez (vacía si nunca): con ella
  // se sabe cuáles borró el usuario, que no vuelven, y cuáles no tocó, que toman el valor nuevo.
  // `appsOnly`: solo las de las apps de OKARU, para quien conserva su propia configuración.
  [[nodiscard]] std::string
  merge(Syntax syntax, std::string_view user, std::string_view factory, std::string_view base, bool appsOnly);

  // Deja solo los comentarios del idioma elegido (--[es] / --[en], también con //), como el instalador.
  [[nodiscard]] std::string localize(std::string_view text, bool spanish);

  // Los atajos de fábrica que abrían btop pasan a abrir el Monitor del sistema; los que el usuario cambió no coinciden.
  [[nodiscard]] std::string monitorBinds(Syntax syntax, std::string_view text);

  void updateHyprland(compositors::hyprland::HyprlandRuntime& runtime);
  void updateNiri();

} // namespace okaru::rule_defaults
