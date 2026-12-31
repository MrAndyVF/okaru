// OKARU: apps recientes del dock.
#include "shell/dock/dock_model.h"

#include <algorithm>

namespace shell::dock {

  bool updateDockRecents(
      std::vector<DockRecentApp>& recents, const std::vector<std::string>& runningIds,
      const std::vector<std::string>& pinnedIds
  ) {
    const auto previous = recents;
    std::erase_if(recents, [&](const auto& app) { return std::ranges::contains(pinnedIds, app.idLower); });
    for (auto& app : recents) {
      app.running = std::ranges::contains(runningIds, app.idLower);
    }
    // Recién cerradas al final: las primeras son las que llevan más tiempo cerradas.
    std::ranges::stable_partition(recents, [&](const auto& app) {
      const auto old = std::ranges::find(previous, app.idLower, &DockRecentApp::idLower);
      return app.running || !old->running;
    });
    for (const auto& id : runningIds) {
      if (!std::ranges::contains(recents, id, &DockRecentApp::idLower) && !std::ranges::contains(pinnedIds, id)) {
        recents.push_back({.idLower = id, .running = true});
      }
    }
    auto closed = std::ranges::count(recents, false, &DockRecentApp::running);
    std::erase_if(recents, [&](const auto& app) {
      return !app.running && closed > static_cast<std::ptrdiff_t>(kDockMaxClosedRecents) && closed-- > 0;
    });
    return recents != previous;
  }

} // namespace shell::dock
