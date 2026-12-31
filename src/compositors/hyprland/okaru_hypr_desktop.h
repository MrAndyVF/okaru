#pragma once

// OKARU: layout "Escritorio": con el dock activo las ventanas flotan, se apilan y nunca quedan sobre ni bajo la barra o
// el dock. Es un layout de Lua que la shell registra en vivo (no toca los archivos del usuario) y que solo existe
// mientras algún monitor tenga dock.

#include "compositors/hyprland/hyprland_event_handler.h"

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>

struct DockConfig;

namespace okaru::hypr {

  // Nombre con el que Hyprland informa del layout registrado.
  inline constexpr std::string_view kDesktopLayout = "lua:okaru-desktop";

  struct DesktopMode {
    bool available = false; // hay dock en algún monitor
    bool byDefault = false; // lo usan todos los workspaces que no tengan un layout propio
    bool operator==(const DesktopMode&) const = default;
  };

  [[nodiscard]] DesktopMode desktopMode(const DockConfig& dock);

  // Lua que deja Hyprland en `mode`. `layouts` = workspaces con layout propio; `general` = general:layout.
  [[nodiscard]] std::string
  desktopLua(const DesktopMode& mode, const std::map<std::string, std::string>& layouts, std::string_view general);

  // Vuelve a aplicar el modo cada vez que Hyprland relee su configuración, que borra todo lo registrado en vivo.
  class DesktopLayout final : public compositors::hyprland::HyprlandEventHandler {
  public:
    explicit DesktopLayout(compositors::hyprland::HyprlandRuntime& runtime) : HyprlandEventHandler(runtime) {}

    void setMode(const DesktopMode& mode);
    // Vista previa del encaje mientras se arrastra: "x y ancho alto" en coordenadas globales, o vacío para quitarla.
    void setPreviewCallback(std::function<void(std::string_view)> callback) { m_onPreview = std::move(callback); }
    void handleEvent(std::string_view event, std::string_view data) override;

  private:
    void apply();

    std::optional<DesktopMode> m_mode;
    std::function<void(std::string_view)> m_onPreview;
  };

} // namespace okaru::hypr
