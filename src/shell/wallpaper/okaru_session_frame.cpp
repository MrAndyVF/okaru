#include "shell/wallpaper/okaru_session_frame.h"

#include "compositors/hyprland/okaru_hypr_options.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fcntl.h>
#include <format>
#include <fstream>
#include <sstream>
#include <stb/stb_image_resize2.h>
#include <unistd.h>
#include <vector>

namespace okaru::session_frame {

  namespace {

    constexpr float kVeilAlpha = 0.55F; // velo negro de okaru_lock_view y del greeter

    // Igual que boxBlurPass del greeter (okaru_greeter_view.cpp): mismo resultado en los dos lados del hueco.
    void boxBlurPass(
        const std::vector<std::uint8_t>& src, std::vector<std::uint8_t>& dst, int w, int h, int r, bool horizontal
    ) {
      const int lines = horizontal ? h : w;
      const int length = horizontal ? w : h;
      const auto at = [&](int line, int pos, int channel) {
        const int x = horizontal ? pos : line;
        const int y = horizontal ? line : pos;
        return (static_cast<std::size_t>(y) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)) * 4U
            + static_cast<std::size_t>(channel);
      };
      const auto diameter = static_cast<std::uint32_t>(r * 2 + 1);
      for (int line = 0; line < lines; ++line) {
        for (int channel = 0; channel < 4; ++channel) {
          std::uint32_t sum = 0;
          for (int offset = -r; offset <= r; ++offset) {
            sum += src[at(line, std::clamp(offset, 0, length - 1), channel)];
          }
          for (int pos = 0; pos < length; ++pos) {
            dst[at(line, pos, channel)] = static_cast<std::uint8_t>((sum + diameter / 2U) / diameter);
            sum = sum
                - src[at(line, std::clamp(pos - r, 0, length - 1), channel)]
                + src[at(line, std::clamp(pos + r + 1, 0, length - 1), channel)];
          }
        }
      }
    }

    std::string readSmall(const std::string& path) {
      std::ifstream in(path);
      std::stringstream text;
      text << in.rdbuf();
      return text.str();
    }

  } // namespace

  std::optional<LoadedImageFile> blurredVeiled(const std::string& path) {
    auto loaded = loadImageFile(path, 384);
    if (!loaded.has_value() || loaded->width <= 0 || loaded->height <= 0) {
      return std::nullopt;
    }
    std::vector<std::uint8_t> scratch(loaded->rgba.size());
    for (int pass = 0; pass < 3; ++pass) {
      boxBlurPass(loaded->rgba, scratch, loaded->width, loaded->height, 6, true);
      boxBlurPass(scratch, loaded->rgba, loaded->width, loaded->height, 6, false);
    }
    // El velo sobre un fondo opaco: color · (1 − 0,55); la transparencia del fondo deja ver negro.
    for (std::size_t i = 0; i < loaded->rgba.size(); i += 4) {
      const float a = static_cast<float>(loaded->rgba[i + 3]) / 255.0F;
      for (std::size_t c = 0; c < 3; ++c) {
        loaded->rgba[i + c] =
            static_cast<std::uint8_t>(std::lround(static_cast<float>(loaded->rgba[i + c]) * a * (1.0F - kVeilAlpha)));
      }
      loaded->rgba[i + 3] = 255;
    }
    return std::move(*loaded);
  }

  Color averageColor(const LoadedImageFile& image) {
    double sum[3] = {0.0, 0.0, 0.0};
    const std::size_t pixels = image.rgba.size() / 4;
    for (std::size_t i = 0; i < pixels * 4; i += 4) {
      for (std::size_t c = 0; c < 3; ++c) {
        sum[c] += image.rgba[i + c];
      }
    }
    if (pixels == 0) {
      return rgba(0.0F, 0.0F, 0.0F, 1.0F);
    }
    const auto ch = [&](int c) { return static_cast<float>(sum[c] / static_cast<double>(pixels) / 255.0); };
    return rgba(ch(0), ch(1), ch(2), 1.0F);
  }

  bool writeFramebuffer(const LoadedImageFile& image, const std::string& fbDir, const std::string& device) {
    int fbW = 0;
    int fbH = 0;
    char comma = 0;
    std::istringstream(readSmall(fbDir + "/virtual_size")) >> fbW >> comma >> fbH;
    const int bpp = std::atoi(readSmall(fbDir + "/bits_per_pixel").c_str());
    const int stride = std::atoi(readSmall(fbDir + "/stride").c_str());
    if (fbW <= 0 || fbH <= 0 || bpp != 32 || stride < fbW * 4 || image.width <= 0 || image.height <= 0) {
      return false;
    }

    // Cubrir (cover): escalar al lado que llena y recortar el centro, como el fondo con fill_mode crop.
    const double scale = std::max(static_cast<double>(fbW) / image.width, static_cast<double>(fbH) / image.height);
    const int coverW = std::max(fbW, static_cast<int>(std::ceil(image.width * scale)));
    const int coverH = std::max(fbH, static_cast<int>(std::ceil(image.height * scale)));
    std::vector<std::uint8_t> cover(static_cast<std::size_t>(coverW) * static_cast<std::size_t>(coverH) * 4);
    if (stbir_resize_uint8_linear(
            image.rgba.data(), image.width, image.height, 0, cover.data(), coverW, coverH, 0, STBIR_RGBA
        )
        == nullptr) {
      return false;
    }
    const int offX = (coverW - fbW) / 2;
    const int offY = (coverH - fbH) / 2;
    std::vector<std::uint8_t> out(static_cast<std::size_t>(stride) * static_cast<std::size_t>(fbH), 0);
    for (int y = 0; y < fbH; ++y) {
      const std::uint8_t* src = cover.data()
          + (static_cast<std::size_t>(y + offY) * static_cast<std::size_t>(coverW) + static_cast<std::size_t>(offX))
              * 4;
      std::uint8_t* dst = out.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(stride);
      for (int x = 0; x < fbW; ++x) {
        dst[x * 4 + 0] = src[x * 4 + 2]; // XRGB8888 en little endian: B, G, R, X
        dst[x * 4 + 1] = src[x * 4 + 1];
        dst[x * 4 + 2] = src[x * 4 + 0];
        dst[x * 4 + 3] = 0;
      }
    }

    const int fd = ::open(device.c_str(), O_WRONLY | O_CLOEXEC);
    if (fd < 0) {
      return false;
    }
    std::size_t done = 0;
    while (done < out.size()) {
      const ssize_t n = ::write(fd, out.data() + done, out.size() - done);
      if (n <= 0) {
        break;
      }
      done += static_cast<std::size_t>(n);
    }
    ::close(fd);
    return done == out.size();
  }

  std::string hyprBackgroundLua(const Color& color) {
    const auto ch = [](float v) { return static_cast<int>(std::lround(std::clamp(v, 0.0F, 1.0F) * 255.0F)); };
    return std::format(
        "-- Generado por OKARU: tono medio del fondo desenfocado, el color de la pantalla hasta que la shell pinta el\n"
        "-- fondo al iniciar sesión. Lo aplica hypr/okaru.lua (plantilla de colores).\n"
        "return {{ background_color = \"rgb({:02x}{:02x}{:02x})\" }}\n",
        ch(color.r), ch(color.g), ch(color.b)
    );
  }

  void writeHyprBackground(const Color& color) {
    const auto path = okaru::hypr::okaFilePath("fondo");
    const std::string text = hyprBackgroundLua(color);
    if (!std::filesystem::exists(path.parent_path()) || okaru::hypr::readOkaFile(path) == text) {
      return; // sin hypr/oka no es la config de OKARU; igual no se reescribe (cada escritura recarga Hyprland)
    }
    (void)okaru::hypr::writeFileAtomic(path, text);
  }

} // namespace okaru::session_frame
