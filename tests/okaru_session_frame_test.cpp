// OKARU: cuadro de paso de la sesión (tono medio, fondo.lua y escritura a un framebuffer falso).
#include "shell/wallpaper/okaru_session_frame.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <print>
#include <string>
#include <vector>

using namespace okaru::session_frame;

namespace {

  bool expect(bool condition, const char* message) {
    if (!condition) {
      std::println(stderr, "okaru_session_frame_test: {}", message);
    }
    return condition;
  }

  void writeText(const std::filesystem::path& p, const char* text) { std::ofstream(p) << text; }

} // namespace

int main() {
  bool ok = true;

  // 2×1: rojo puro y negro → tono medio (0,5; 0; 0).
  LoadedImageFile image;
  image.width = 2;
  image.height = 1;
  image.rgba = {255, 0, 0, 255, 0, 0, 0, 255};
  const Color mean = averageColor(image);
  ok &= expect(mean.r > 0.49F && mean.r < 0.51F && mean.g == 0.0F && mean.a == 1.0F, "tono medio");
  ok &= expect(hyprBackgroundLua(mean).find("background_color = \"rgb(800000)\"") != std::string::npos, "fondo.lua");

  // Framebuffer 4×2 (stride 20): la imagen 2×1 se escala para cubrir; izquierda roja, derecha negra.
  const auto dir = std::filesystem::temp_directory_path() / "okaru-session-frame-test";
  std::filesystem::create_directories(dir);
  writeText(dir / "virtual_size", "4,2\n");
  writeText(dir / "bits_per_pixel", "32\n");
  writeText(dir / "stride", "20\n");
  writeText(dir / "fb", "");
  ok &= expect(writeFramebuffer(image, dir.string(), (dir / "fb").string()), "escribir fb");
  std::ifstream in(dir / "fb", std::ios::binary);
  const std::vector<unsigned char> fb{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  ok &= expect(fb.size() == 40, "tamaño con stride");
  ok &= expect(fb.size() == 40 && fb[2] == 255 && fb[0] == 0, "píxel (0,0) rojo en BGRX");
  ok &= expect(fb.size() == 40 && fb[3 * 4 + 2] == 0, "píxel (3,0) negro");
  writeText(dir / "bits_per_pixel", "16\n");
  ok &= expect(!writeFramebuffer(image, dir.string(), (dir / "fb").string()), "rechaza 16 bpp");
  std::filesystem::remove_all(dir);

  return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
