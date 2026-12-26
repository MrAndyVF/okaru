#include "shell/lockscreen/okaru_lock_view.h"

#include "core/files/resource_paths.h"
#include "render/core/color.h"
#include "render/core/renderer.h"
#include "render/scene/input_area.h"
#include "render/scene/node.h"
#include "ui/builders.h"
#include "ui/controls/box.h"
#include "ui/controls/glyph.h"
#include "ui/controls/image.h"
#include "ui/controls/input.h"
#include "ui/controls/label.h"
#include "ui/palette.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <sstream>

namespace lockscreen {

  namespace {

    // Texto claro sobre el velo oscuro, en modo claro y oscuro (como Omarchy).
    constexpr Color kText = rgba(1.0F, 1.0F, 1.0F, 0.94F);
    constexpr Color kMuted = rgba(1.0F, 1.0F, 1.0F, 0.62F);
    constexpr Color kFaint = rgba(1.0F, 1.0F, 1.0F, 0.38F);
    constexpr Color kVeil = rgba(0.0F, 0.0F, 0.0F, 0.55F);
    constexpr Color kFieldFill = rgba(0.0F, 0.0F, 0.0F, 0.35F);
    constexpr std::size_t kMaxDots = 24;
    constexpr float kLogoAspect = kOkaruLogoAspect;
    // La fuente de OKARU (paquete ttf-jetbrains-mono-nerd), igual que el nombre del logo.
    constexpr const char* kFont = "JetBrainsMono Nerd Font";

    std::string hexOf(const Color& c) {
      const auto ch = [](float v) { return static_cast<int>(std::lround(std::clamp(v, 0.0F, 1.0F) * 255.0F)); };
      return std::format("#{:02x}{:02x}{:02x}", ch(c.r), ch(c.g), ch(c.b));
    }

    // Copia de assets/<stem>.svg con las paradas del degradado cambiadas; una ruta por par de colores, así las
    // cachés de texturas (por ruta) no muestran la anterior.
    std::string recoloredSvgPath(std::string_view stem, const Color& from, const Color& to) {
      std::ifstream in(paths::assetPath(std::format("{}.svg", stem)));
      std::stringstream buffer;
      buffer << in.rdbuf();
      std::string svg = buffer.str();
      if (svg.empty()) {
        return {};
      }
      const std::string fromHex = hexOf(from);
      const std::string toHex = hexOf(to);
      const auto recolor = [&svg](std::string_view stop, const std::string& hex) {
        if (const auto at = svg.find(stop); at != std::string::npos) {
          svg.replace(at + stop.size() - 8, 7, hex); // stop-color="#rrggbb": el color son los 7 antes de la comilla
        }
      };
      recolor("stop-color=\"#7095c8\"", fromHex);
      recolor("stop-color=\"#c89570\"", toHex);
      const char* runtime = std::getenv("XDG_RUNTIME_DIR");
      const std::filesystem::path dir = runtime != nullptr && runtime[0] != '\0' ? std::filesystem::path(runtime)
                                                                                 : std::filesystem::temp_directory_path();
      const auto path = dir / std::format("{}-{}-{}.svg", stem, fromHex.substr(1), toHex.substr(1));
      std::ofstream(path, std::ios::trunc) << svg;
      return path.string();
    }

    Label* addLabel(Node& root, std::int32_t zIndex) {
      Label* out = nullptr;
      auto label = ui::label({.out = &out, .fontFamily = std::string(kFont), .maxLines = 1});
      label->setZIndex(zIndex);
      root.addChild(std::move(label));
      return out;
    }

    float placeCentered(Renderer& renderer, Node& node, float width, float y) {
      const LayoutSize size = node.measure(renderer, LayoutConstraints::available(width, 0.0F));
      node.arrange(
          renderer, LayoutRect{std::round((width - size.width) * 0.5F), std::round(y), size.width, size.height}
      );
      return size.height;
    }

  } // namespace

  std::string okaruLogoPath(const Color& from, const Color& to) { return recoloredSvgPath("okaru-logo", from, to); }

  std::string okaruIconPath(const Color& from, const Color& to) { return recoloredSvgPath("okaru", from, to); }

  Color readableOnDark(const Color& color) {
    const auto luminance = [](const Color& c) {
      const auto lin = [](float v) { return v <= 0.03928F ? v / 12.92F : std::pow((v + 0.055F) / 1.055F, 2.4F); };
      return 0.2126F * lin(c.r) + 0.7152F * lin(c.g) + 0.0722F * lin(c.b);
    };
    float h = 0.0F;
    float s = 0.0F;
    float l = 0.0F;
    rgbToHsl(color, h, s, l);
    s = std::max(s, 0.45F); // un tono apagado se vuelve gris al aclararlo
    Color out = hsl(h, s, l, color.a);
    while (luminance(out) < 0.40F && l < 0.95F) {
      l += 0.02F;
      out = hsl(h, s, l, color.a);
    }
    return out;
  }

  void OkaruLockView::build(Node& root) {
    root.addChild(ui::box({.out = &m_veil, .configure = [](Box& box) { box.setZIndex(1); }}));
    root.addChild(ui::image({.out = &m_logo, .fit = ImageFit::Contain}));
    m_logo->setZIndex(3);
    m_user = addLabel(root, 3);
    root.addChild(ui::glyph({.out = &m_lockIcon, .glyph = "lock-filled"}));
    m_lockIcon->setZIndex(3);
    root.addChild(ui::box({.out = &m_field, .configure = [](Box& box) { box.setZIndex(3); }}));
    m_fieldText = addLabel(root, 5);
    m_status = addLabel(root, 3);
    auto actions = ui::node({});
    actions->setZIndex(3);
    m_actions = root.addChild(std::move(actions));
    m_actionHint = addLabel(root, 3);
  }

  void OkaruLockView::adoptPasswordField(Input* field) {
    if (field == nullptr || m_input == field || m_field == nullptr) {
      return;
    }
    Node* parent = field->parent();
    if (parent == nullptr) {
      return;
    }
    auto owned = parent->removeChild(field);
    owned->setZIndex(4);
    m_input = static_cast<Input*>(m_field->parent()->addChild(std::move(owned)));
    // Invisible pero con foco: edita el texto (teclado, IME); los puntos los dibuja la vista.
    // Sin placeholder propio: al enviar la contraseña el valor se vacía y lo mostraba a la izquierda.
    m_input->setPlaceholder("");
    m_input->setOpacity(0.0F);
    m_input->setFrameVisible(false);
  }

  void OkaruLockView::setActions(std::vector<OkaruLockAction> actions) {
    std::vector<std::string> keys;
    for (const auto& action : actions) {
      keys.push_back(action.icon + "|" + action.label);
    }
    if (keys == m_actionKeys) {
      return;
    }
    m_actionKeys = std::move(keys);
    while (!m_actions->children().empty()) {
      m_actions->removeChild(m_actions->children().front().get());
    }
    m_buttons.clear();
    for (auto& action : actions) {
      ActionButton button{};
      auto box = ui::box({.out = &button.box});
      box->addChild(ui::glyph({.out = &button.icon, .glyph = action.icon}));
      auto area = ui::inputArea({.out = &button.area});
      area->setOnEnter([this, box = button.box, label = action.label](const InputArea::PointerData&) {
        box->setFill(rgba(1.0F, 1.0F, 1.0F, 0.14F));
        box->setBorder(kMuted, 1.0F);
        m_hovered = label;
        m_actionHint->setText(label);
        m_actionHint->setVisible(true);
      });
      area->setOnLeave([this, box = button.box, label = action.label] {
        box->setFill(rgba(1.0F, 1.0F, 1.0F, 0.0F));
        box->setBorder(kFaint, 1.0F);
        if (m_hovered == label) {
          m_hovered.clear();
          m_actionHint->setVisible(false);
        }
      });
      area->setOnClick([onClick = std::move(action.onClick)](const InputArea::PointerData&) {
        if (onClick) {
          onClick();
        }
      });
      box->addChild(std::move(area));
      m_buttons.push_back(button);
      m_actions->addChild(std::move(box));
    }
  }

  void OkaruLockView::setVisible(bool visible) {
    for (Node* node : std::initializer_list<Node*>{
             m_veil, m_logo, m_user, m_lockIcon, m_field, m_fieldText, m_status, m_actions, m_actionHint
         }) {
      if (node != nullptr) {
        node->setVisible(visible);
      }
    }
    if (m_input != nullptr) {
      m_input->setVisible(visible);
    }
    if (!visible || m_hovered.empty()) {
      m_actionHint->setVisible(false);
    }
  }

  void OkaruLockView::syncLogo(Renderer& renderer, int heightPx) {
    const Color from = readableOnDark(colorForRole(ColorRole::Primary));
    const Color to = readableOnDark(colorForRole(ColorRole::Tertiary));
    const std::string key = std::format("{}{}@{}", hexOf(from), hexOf(to), heightPx);
    if (key == m_logoKey) {
      return;
    }
    const std::string path = okaruLogoPath(from, to);
    // Se rasteriza con el lado mayor al ancho que va a ocupar.
    const int targetSize = static_cast<int>(std::lround(static_cast<float>(heightPx) * kLogoAspect));
    if (!path.empty() && m_logo->setSourceFile(renderer, path, targetSize, false)) {
      m_logoKey = key;
    }
  }

  void OkaruLockView::layout(Renderer& renderer, float width, float height, const OkaruLockState& state) {
    setVisible(true);
    const float s = std::clamp(height / 1080.0F, 0.7F, 2.0F); // todo escala con la altura (1080 p = 1)
    const Color accent = colorForRole(ColorRole::Primary);
    const Color accentOnDark = readableOnDark(accent);
    const Color error = colorForRole(ColorRole::Error);

    m_veil->setStyle(RoundedRectStyle{.fill = kVeil, .fillMode = FillMode::Solid});
    m_veil->setPosition(0.0F, 0.0F);
    m_veil->setSize(width, height);

    // Logo: 郁 + OKARU con el degradado de la paleta, centrado un poco por encima de la mitad.
    const float logoHeight = std::round(150.0F * s);
    const float logoWidth = std::round(logoHeight * kLogoAspect);
    syncLogo(renderer, static_cast<int>(logoHeight));
    const float logoY = std::round(height * 0.47F - logoHeight);
    // Centrado óptico: la sombra de OKARU carga el lado derecho; se corre un 2 % del ancho a la izquierda.
    m_logo->setPosition(std::round((width - logoWidth) * 0.5F - logoWidth * 0.02F), logoY);
    m_logo->setSize(logoWidth, logoHeight);

    // Usuario.
    float y = logoY + logoHeight + 48.0F * s;
    m_user->setVisible(!state.user.empty());
    if (!state.user.empty()) {
      m_user->setFontSize(22.0F * s);
      m_user->setColor(kMuted);
      m_user->setText(state.user);
      y += placeCentered(renderer, *m_user, width, y) + 14.0F * s;
    }

    // Campo: rectángulo con borde de acento (rojo si falló) y el candado a la izquierda, fuera del campo.
    const float fieldW = std::round(420.0F * s);
    const float fieldH = std::round(58.0F * s);
    const float fieldX = std::round((width - fieldW) * 0.5F);
    const float fieldY = std::round(y);
    m_field->setStyle(
        RoundedRectStyle{
            .fill = kFieldFill,
            .border = state.statusError ? error : accentOnDark,
            .fillMode = FillMode::Solid,
            .borderWidth = std::max(2.0F, std::round(2.0F * s)),
        }
    );
    m_field->setPosition(fieldX, fieldY);
    m_field->setSize(fieldW, fieldH);
    const float lockSize = std::round(26.0F * s);
    m_lockIcon->setGlyphSize(lockSize);
    m_lockIcon->setColor(state.statusError ? error : accentOnDark);
    m_lockIcon->setPosition(fieldX - lockSize - 18.0F * s, std::round(fieldY + (fieldH - lockSize) * 0.5F));
    m_lockIcon->setSize(lockSize, lockSize);
    m_lockIcon->measure(renderer); // centra la tinta del glifo en su caja
    if (m_input != nullptr) {
      m_input->setOpacity(0.0F);
      m_input->setControlHeight(fieldH);
      m_input->arrange(renderer, LayoutRect{fieldX, fieldY, fieldW, fieldH});
    }
    if (state.passwordLength > 0) {
      std::string dots;
      for (std::size_t i = 0; i < std::min(state.passwordLength, kMaxDots); ++i) {
        dots += i == 0 ? "●" : " ●";
      }
      m_fieldText->setFontSize(22.0F * s);
      m_fieldText->setColor(kText);
      m_fieldText->setText(dots);
    } else {
      // Mismo tamaño y tono que el usuario.
      m_fieldText->setFontSize(22.0F * s);
      m_fieldText->setColor(kMuted);
      m_fieldText->setText(state.placeholder);
    }
    m_fieldText->setMaxWidth(fieldW - 32.0F * s);
    const LayoutSize textSize =
        static_cast<Node*>(m_fieldText)->measure(renderer, LayoutConstraints::available(fieldW, fieldH));
    m_fieldText->arrange(
        renderer,
        LayoutRect{
            std::round(fieldX + (fieldW - textSize.width) * 0.5F),
            std::round(fieldY + (fieldH - textSize.height) * 0.5F), textSize.width, textSize.height
        }
    );

    // Estado debajo del campo.
    m_status->setVisible(!state.status.empty());
    if (!state.status.empty()) {
      m_status->setFontSize(15.0F * s);
      m_status->setColor(state.statusError ? error : kMuted);
      m_status->setText(state.status);
      placeCentered(renderer, *m_status, width, fieldY + fieldH + 16.0F * s);
    }

    // Acciones abajo al centro: cuadrados con borde tenue; el nombre aparece encima al pasar el puntero.
    const float buttonSize = std::round(56.0F * s);
    const float iconSize = lockSize;
    for (const auto& button : m_buttons) {
      button.box->setFill(rgba(1.0F, 1.0F, 1.0F, 0.0F));
      button.box->setBorder(kFaint, 1.0F);
      button.box->setSize(buttonSize, buttonSize);
      button.icon->setGlyphSize(iconSize);
      button.icon->setColor(kText);
      button.icon->setPosition(std::round((buttonSize - iconSize) * 0.5F), std::round((buttonSize - iconSize) * 0.5F));
      button.icon->setSize(iconSize, iconSize);
      button.icon->measure(renderer);
      button.area->setPosition(0.0F, 0.0F);
      button.area->setSize(buttonSize, buttonSize);
    }
    const float gap = std::round(18.0F * s);
    const float rowW = buttonSize * static_cast<float>(m_buttons.size())
        + gap * static_cast<float>(std::max<std::size_t>(1, m_buttons.size()) - 1);
    const float rowX = std::round((width - rowW) * 0.5F);
    const float rowY = std::round(height - 56.0F * s - buttonSize);
    m_actions->setPosition(rowX, rowY);
    m_actions->setSize(rowW, buttonSize);
    for (std::size_t i = 0; i < m_buttons.size(); ++i) {
      m_buttons[i].box->setPosition(static_cast<float>(i) * (buttonSize + gap), 0.0F);
    }
    m_actionHint->setFontSize(14.0F * s);
    m_actionHint->setColor(kMuted);
    if (!m_hovered.empty()) {
      placeCentered(renderer, *m_actionHint, width, rowY - 30.0F * s);
    }

    // Posiciones finales para la entrada en cascada (applyReveal las desplaza desde aquí).
    m_revealShift = 18.0F * s;
    m_revealItems.clear();
    const auto add = [this](Node* node, int step) {
      if (node != nullptr) {
        m_revealItems.push_back({.node = node, .x = node->x(), .y = node->y(), .step = step});
      }
    };
    add(m_logo, 0);
    add(m_user, 1);
    for (Node* node : std::initializer_list<Node*>{m_lockIcon, m_field, m_fieldText, m_status}) {
      add(node, 2);
    }
    add(m_actions, 3);
    add(m_actionHint, 3);
    applyReveal();
  }

  void OkaruLockView::setReveal(float reveal) {
    reveal = std::clamp(reveal, 0.0F, 1.0F);
    if (reveal == m_reveal) {
      return;
    }
    m_reveal = reveal;
    applyReveal();
  }

  void OkaruLockView::applyReveal() {
    // Cada paso ocupa el 40 % del recorrido y empieza un 12 % después del anterior; el primero, al 30 %, cuando
    // la transición ya dejó ver el centro.
    for (const auto& item : m_revealItems) {
      const float t = std::clamp((m_reveal - 0.30F - 0.12F * static_cast<float>(item.step)) / 0.40F, 0.0F, 1.0F);
      const float eased = 1.0F - (1.0F - t) * (1.0F - t) * (1.0F - t);
      item.node->setOpacity(eased);
      item.node->setPosition(item.x, std::round(item.y + (1.0F - eased) * m_revealShift));
    }
  }

} // namespace lockscreen
