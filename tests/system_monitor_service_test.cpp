#include "config/config_types.h"
#include "system/system_monitor_service.h"

#include <chrono>
#include <filesystem>
#include <print>
#include <string>
#include <thread>

namespace {

  int g_failures = 0;

  void expect(bool condition, const std::string& message) {
    if (!condition) {
      std::println(stderr, "system_monitor_service_test: FAIL: {}", message);
      ++g_failures;
    }
  }

  void testDiskSnapshot(SystemMonitorService& monitor) {
    const std::string path = std::filesystem::temp_directory_path().string();
    monitor.retainDiskPath(path);

    const auto disk = monitor.diskStats(path);
    expect(disk.has_value(), "a valid path should produce a disk snapshot");
    if (disk.has_value()) {
      expect(disk->totalBytes > 0, "disk total should be populated");
      expect(disk->freeBytes <= disk->totalBytes, "disk free bytes should not exceed the total");
      expect(disk->availableBytes <= disk->freeBytes, "available bytes should not exceed free bytes");
      expect(disk->usagePercent >= 0.0F && disk->usagePercent <= 100.0F, "disk usage should be a percentage");
    }
    monitor.releaseDiskPath(path);

    const std::string missingPath = path + "/definitely-not-a-okaru-filesystem";
    monitor.retainDiskPath(missingPath);
    expect(!monitor.diskStats(missingPath).has_value(), "an unavailable path should not produce a zero snapshot");
    monitor.releaseDiskPath(missingPath);
  }

  void testSampleTimestamp(SystemMonitorService& monitor) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    SystemStats stats;
    do {
      stats = monitor.latest();
      if (stats.sampledAtWall != std::chrono::system_clock::time_point{}) {
        break;
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(20));
    } while (std::chrono::steady_clock::now() < deadline);

    expect(stats.sampledAtWall != std::chrono::system_clock::time_point{}, "a completed sample should carry wall time");
    expect(stats.sampledAtWall <= std::chrono::system_clock::now(), "sample wall time should not be in the future");
  }

  // OKARU: el monitor del sistema dibuja cada núcleo con lo guardado en el historial.
  void testCoreHistory() {
    SystemConfig::MonitorConfig config;
    config.cpuPollSeconds = 0.5F;
    config.gpuPollSeconds = config.memoryPollSeconds = config.networkPollSeconds = config.diskPollSeconds = 0.0F;
    SystemMonitorService monitor(config);
    monitor.retainCpuCores();
    std::this_thread::sleep_for(std::chrono::milliseconds(1400));
    const auto history = monitor.history(2);
    expect(
        !history.front().cpuCoreUsagePercent.empty() && !history.back().cpuCoreUsagePercent.empty(),
        "with a fast CPU poll every history sample should carry per-core usage"
    );
  }

  void testReadableGpu() {
    namespace fs = std::filesystem;
    const fs::path root = fs::temp_directory_path() / "okaru-gpu-test";
    fs::remove_all(root);
    const auto card = [&root](const char* name, const char* driver) {
      fs::create_directories(root / name / "device");
      fs::create_symlink(fs::path("/drivers") / driver, root / name / "device" / "driver");
    };
    expect(!SystemMonitorService::hasReadableGpu(root), "a missing drm folder has no GPU");
    card("card0", "virtio-pci");
    card("card1-DP-1", "nvidia");
    expect(!SystemMonitorService::hasReadableGpu(root), "a virtual card or a connector is not a readable GPU");
    fs::create_directories(root / "card1"); // sin driver
    card("card2", "nvidia");
    expect(SystemMonitorService::hasReadableGpu(root), "a card with a known driver is a readable GPU");
    fs::remove_all(root);
  }

} // namespace

int main() {
  testReadableGpu();
  testCoreHistory();
  SystemConfig::MonitorConfig config;
  config.cpuPollSeconds = 1.0F;
  config.gpuPollSeconds = 0.0F;
  config.memoryPollSeconds = 0.0F;
  config.networkPollSeconds = 0.0F;
  config.diskPollSeconds = 1.0F;

  SystemMonitorService monitor(config);
  testDiskSnapshot(monitor);
  testSampleTimestamp(monitor);
  return g_failures == 0 ? 0 : 1;
}
