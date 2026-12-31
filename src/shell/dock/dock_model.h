#pragma once

#include "system/desktop_entry.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

class CompositorPlatform;
struct DockConfig;
struct ToplevelInfo;
struct wl_output;

namespace shell::dock {

  struct DockItemModel {
    DesktopEntry entry;
    std::string idLower;
    std::string startupWmClassLower;
    // Compositor app id + WM class used to find windows (matches taskbar policy).
    std::string windowLookupIdLower;
    std::string windowLookupWmClassLower;
    bool running = false;
    bool active = false;
    std::size_t instanceCount = 0;
    std::size_t minimizedCount = 0;
    bool allMinimized = false;
    bool trash = false; // OKARU: la papelera, no una app
  };

  // OKARU: app sin fijar que se usó hace poco. Las abiertas conservan su sitio; al cerrarse pasan al final.
  struct DockRecentApp {
    std::string idLower;
    bool running = false;
    bool operator==(const DockRecentApp&) const = default;
  };
  inline constexpr std::size_t kDockMaxClosedRecents = 3;

  struct DockSnapshot {
    wl_output* output = nullptr;
    wl_output* filterOutput = nullptr;
    std::string activeAppIdLower;
    std::vector<DockItemModel> items;
    std::size_t pinnedCount = 0; // OKARU: los primeros `pinnedCount` van antes del separador
    std::uint64_t sourceSerial = 0;
  };

  struct DockModelDependencies {
    CompositorPlatform& platform;
    const DockConfig& config;
    wl_output* output = nullptr;
    const std::string& globalActiveIdLower;
    const std::vector<DesktopEntry>& pinnedEntries;
    const std::vector<DockRecentApp>& recents; // OKARU
    std::uint64_t sourceSerial = 0;
  };

  [[nodiscard]] wl_output* dockFilterOutput(const DockConfig& cfg, wl_output* instanceOutput);
  [[nodiscard]] std::string currentActiveEntryIdLower(const CompositorPlatform& platform);
  [[nodiscard]] bool refreshPinnedAppsIfNeeded(
      const DockConfig& cfg, std::vector<std::string>& lastPinnedConfig, std::vector<DesktopEntry>& pinnedEntries,
      std::uint64_t& modelSerial, std::uint64_t& entriesVersion
  );
  // OKARU: devuelve true si cambió la lista. Los ids van en minúsculas.
  bool updateDockRecents(
      std::vector<DockRecentApp>& recents, const std::vector<std::string>& runningIds,
      const std::vector<std::string>& pinnedIds
  );
  [[nodiscard]] std::filesystem::path trashFilesDir();
  [[nodiscard]] DesktopEntry trashDesktopEntry(); // con las acciones "open" y, si hay algo, "empty"
  [[nodiscard]] DockSnapshot buildDockSnapshot(DockModelDependencies deps);
  [[nodiscard]] bool sameDockItemSet(const DockSnapshot& a, const DockSnapshot& b);
  [[nodiscard]] std::vector<ToplevelInfo>
  windowsForDockItem(CompositorPlatform& platform, const DockItemModel& item, wl_output* outputFilter);
  [[nodiscard]] std::vector<ToplevelInfo> windowsForDockItem(
      CompositorPlatform& platform, std::string_view idLower, std::string_view wmClassLower, wl_output* outputFilter
  );

} // namespace shell::dock
