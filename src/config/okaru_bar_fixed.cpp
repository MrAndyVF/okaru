#include "config/okaru_bar_fixed.h"

#include "config/config_types.h"

#include <algorithm>
#include <array>
#include <string_view>

namespace okaru::bar {

  namespace {

    constexpr std::string_view kWorkspaces = "workspaces";
    bool g_enabled = true;

    // Aspecto propio de cada widget: en OKARU lo define la barra, no el widget.
    constexpr std::array<std::string_view, 14> kWidgetLookKeys{
        "capsule",
        "capsule_radius",
        "capsule_fill",
        "capsule_border",
        "capsule_border_width",
        "capsule_foreground",
        "capsule_padding",
        "capsule_opacity",
        "color",
        "icon_color",
        "scale",
        "font_scale",
        "font_family",
        "font_weight",
    };

    void workspacesFirst(BarConfig& bar) {
      const auto drop = [](std::vector<std::string>& list) { std::erase(list, std::string(kWorkspaces)); };
      drop(bar.startWidgets);
      drop(bar.centerWidgets);
      drop(bar.endWidgets);
      for (auto& group : bar.widgetCapsuleGroups) {
        drop(group.members);
      }
      bar.startWidgets.insert(bar.startWidgets.begin(), std::string(kWorkspaces));
    }

  } // namespace

  void setFixedBarEnabled(bool enabled) { g_enabled = enabled; }

  void applyFixedBar(Config& config) {
    if (!g_enabled) {
      return;
    }
    if (config.bars.empty()) {
      config.bars.emplace_back();
    }
    // Una sola barra: la "default" si existe, si no la primera.
    const auto it = std::ranges::find(config.bars, std::string("default"), &BarConfig::name);
    BarConfig bar = it != config.bars.end() ? *it : config.bars.front();
    config.bars.clear();
    // El aspecto no se lee de la config: los valores por defecto de BarConfig son los de OKARU.
    bar.name = "default";
    workspacesFirst(bar);
    config.bars.push_back(std::move(bar));

    // Dock en un solo apartado: de los overrides por monitor solo queda si se muestra o no.
    for (auto& ovr : config.dock.monitorOverrides) {
      ovr = DockMonitorOverride{.tableName = ovr.tableName, .match = ovr.match, .enabled = ovr.enabled};
    }

    for (auto& [name, widget] : config.widgets) {
      for (const auto key : kWidgetLookKeys) {
        widget.settings.erase(std::string(key));
      }
    }
    // Recuadros de workspaces más pequeños que los de upstream.
    auto& workspaces = config.widgets[std::string(kWorkspaces)];
    if (workspaces.type.empty()) {
      workspaces.type = std::string(kWorkspaces);
    }
    workspaces.settings.insert_or_assign("pill_scale", 1.0);
    workspaces.settings.insert_or_assign("active_pill_size", 1.75);
    workspaces.settings.insert_or_assign("inactive_pill_size", 1.75);
    workspaces.settings.insert_or_assign("capsule_radius", 0.0);
  }

} // namespace okaru::bar
