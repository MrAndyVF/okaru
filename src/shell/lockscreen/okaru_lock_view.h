#pragma once

// OKARU: pantalla de bloqueo propia, al estilo de Omarchy y con la marca del instalador. Mismo diseño que el
// greeter: fondo = wallpaper con mucho blur bajo un velo oscuro; al centro el logo
// (郁 + OKARU con un degradado de la paleta, assets/okaru-logo.svg); debajo el usuario y un campo de contraseña
// rectangular con candado; abajo las acciones de sesión como iconos. Texto siempre claro sobre el velo, en
// modo claro y oscuro.
//
// La edición de la contraseña sigue en el Input de LockSurface (teclado, IME, foco): la vista lo coloca dentro
// de su campo con opacidad 0 y dibuja encima los puntos o el texto de ayuda.

#include <functional>
#include <string>
#include <vector>

class Box;
class Glyph;
class Image;
class InputArea;
class Input;
class Label;
class Node;
class Renderer;

struct Color;

namespace lockscreen {

  // Proporción de assets/okaru-logo.svg (ancho / alto); se regenera con tools/okaru-logo-svg.py.
  inline constexpr float kOkaruLogoAspect = 647.3F / 200.0F;

  // Copia del logo (en $XDG_RUNTIME_DIR) con el degradado de `from` a `to`. La usan el bloqueo (colores aclarados
  // para el velo oscuro) y Ajustes → Inicio (primario → terciario del tema).
  [[nodiscard]] std::string okaruLogoPath(const Color& from, const Color& to);

  // Lo mismo con el icono de la app (assets/okaru.svg): el que se ve en el dock, el lanzador y la barra.
  [[nodiscard]] std::string okaruIconPath(const Color& from, const Color& to);

  // El color con la luminosidad subida hasta leerse sobre un fondo oscuro, sin perder el tono ni la saturación.
  [[nodiscard]] Color readableOnDark(const Color& color);

  struct OkaruLockAction {
    std::string label;
    std::string icon; // glifo Tabler
    std::function<void()> onClick;
  };

  struct OkaruLockState {
    std::string user;
    std::size_t passwordLength = 0;
    std::string placeholder;
    std::string status; // "Verificando…", error de autenticación…
    bool statusError = false;
    bool authenticating = false;
  };

  class OkaruLockView {
  public:
    // Crea sus nodos como hijos de `root`; el velo va sobre el fondo y debajo de todo lo demás.
    void build(Node& root);
    // Mueve el Input de contraseña a la vista. Se llama una vez.
    void adoptPasswordField(Input* field);
    void setActions(std::vector<OkaruLockAction> actions);
    void setVisible(bool visible);
    void layout(Renderer& renderer, float width, float height, const OkaruLockState& state);
    // 0 = oculto, 1 = visible. Sigue el progreso de la transición del bloqueo: al entrar aparecen en cascada
    // (logo, usuario, campo, acciones) con un leve ascenso; al desbloquear se van en orden inverso.
    void setReveal(float reveal);

  private:
    struct RevealItem {
      Node* node = nullptr;
      float x = 0.0F;
      float y = 0.0F;
      int step = 0;
    };

    void applyReveal();

    struct ActionButton {
      Box* box = nullptr;
      Glyph* icon = nullptr;
      InputArea* area = nullptr;
    };

    void syncLogo(Renderer& renderer, int heightPx);

    Box* m_veil = nullptr;
    Image* m_logo = nullptr;
    Label* m_user = nullptr;
    Glyph* m_lockIcon = nullptr;
    Box* m_field = nullptr;
    Label* m_fieldText = nullptr;
    Label* m_status = nullptr;
    Node* m_actions = nullptr; // posiciones a mano: un Flex las recolocaría
    Label* m_actionHint = nullptr;
    Input* m_input = nullptr;
    std::vector<ActionButton> m_buttons;
    std::string m_hovered;
    std::vector<std::string> m_actionKeys;
    std::string m_logoKey;
    std::vector<RevealItem> m_revealItems;
    float m_reveal = 1.0F;
    float m_revealShift = 0.0F;
  };

} // namespace lockscreen
