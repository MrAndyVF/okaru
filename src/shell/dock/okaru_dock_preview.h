#pragma once

// OKARU: miniaturas de las ventanas de una app al pasar el puntero por su icono del dock.

#include "config/config_types.h"
#include "core/timer_manager.h"
#include "wayland/wayland_toplevels.h"

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>

class CompositorPlatform;
class ConfigService;
class RenderContext;
class ToplevelThumbnailCapture;
struct PointerEvent;
struct wl_output;
struct zwlr_layer_surface_v1;

namespace shell::dock {

  struct DockPopup;

  // De dónde cuelga: el icono, en coordenadas de la superficie del dock.
  struct DockPreviewAnchor {
    zwlr_layer_surface_v1* parent = nullptr;
    wl_output* output = nullptr;
    DockEdge edge = DockEdge::Bottom;
    float x = 0.0F;
    float y = 0.0F;
    float width = 1.0F;
    float height = 1.0F;
  };

  struct DockPreviewCallbacks {
    std::function<void(const ToplevelInfo&)> activate;
    std::function<void(const ToplevelInfo&)> close;
    std::function<void()> hidden;
  };

  class DockPreview {
  public:
    DockPreview(
        CompositorPlatform& platform, ConfigService& config, RenderContext& renderContext,
        DockPreviewCallbacks callbacks
    );
    ~DockPreview();

    // Con otra ya a la vista cambia al momento; si no, espera a que el puntero se quede en el icono.
    void show(const DockPreviewAnchor& anchor, std::vector<ToplevelInfo> windows, std::string iconPath);
    // La app abrió o cerró ventanas; sin ninguna, se cierra.
    void updateWindows(std::vector<ToplevelInfo> windows);
    // El puntero salió del icono: deja tiempo para llegar a las miniaturas.
    void release();
    void hide();
    [[nodiscard]] bool visible() const noexcept { return m_popup != nullptr; }
    bool onPointerEvent(const PointerEvent& event);

  private:
    struct Card;

    void open();
    void closePopup();
    void prepareFrame(bool needsLayout);
    void buildScene();
    void captureNext();

    CompositorPlatform& m_platform;
    ConfigService& m_config;
    RenderContext& m_renderContext;
    DockPreviewCallbacks m_callbacks;
    std::unique_ptr<ToplevelThumbnailCapture> m_capture;
    DockPreviewAnchor m_anchor;
    std::vector<ToplevelInfo> m_windows;
    std::string m_iconPath;
    std::vector<Card> m_cards;
    std::size_t m_nextCapture = 0;
    float m_cardWidth = 0.0F;
    std::unique_ptr<DockPopup> m_popup;
    Timer m_showTimer;
    Timer m_hideTimer;
  };

} // namespace shell::dock
