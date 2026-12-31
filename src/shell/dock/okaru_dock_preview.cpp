#include "shell/dock/okaru_dock_preview.h"

#include "capture/toplevel_thumbnail_capture.h"
#include "compositors/compositor_platform.h"
#include "config/config_service.h"
#include "core/deferred_call.h"
#include "core/log.h"
#include "core/ui_phase.h"
#include "render/core/texture_manager.h"
#include "render/render_context.h"
#include "render/scene/input_area.h"
#include "render/scene/node.h"
#include "shell/dock/dock_context_menu.h"
#include "ui/builders.h"
#include "ui/popup_chrome.h"
#include "ui/style.h"
#include "wayland/popup_surface.h"
#include "wayland/wayland_connection.h"
#include "wayland/wayland_seat.h"
#include "xdg-shell-client-protocol.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace shell::dock {
  namespace {

    constexpr Logger kLog("dock-preview");

    constexpr auto kShowDelay = std::chrono::milliseconds(350);
    constexpr auto kHideDelay = std::chrono::milliseconds(250);
    constexpr float kCardMaxWidth = 224.0F;
    constexpr float kCardMinWidth = 120.0F;
    constexpr float kCardPad = Style::spaceSm;
    constexpr float kTitleHeight = Style::controlHeightSm;
    constexpr float kThumbRatio = 0.625F; // 16:10
    constexpr float kIconSize = 48.0F;

    float cardHeight(float width) {
      return kTitleHeight + std::round((width - 2.0F * kCardPad) * kThumbRatio) + kCardPad;
    }

  } // namespace

  struct DockPreview::Card {
    ToplevelInfo window;
    std::optional<ScreencopyImage> pending; // capturada, aún sin subir a la GPU
    Box* background = nullptr;
    Image* thumbnail = nullptr;
    Image* icon = nullptr;
  };

  DockPreview::DockPreview(
      CompositorPlatform& platform, ConfigService& config, RenderContext& renderContext, DockPreviewCallbacks callbacks
  )
      : m_platform(platform), m_config(config), m_renderContext(renderContext), m_callbacks(std::move(callbacks)),
        m_capture(std::make_unique<ToplevelThumbnailCapture>(platform.wayland())) {}

  DockPreview::~DockPreview() { closePopup(); }

  void DockPreview::show(const DockPreviewAnchor& anchor, std::vector<ToplevelInfo> windows, std::string iconPath) {
    m_hideTimer.stop();
    m_anchor = anchor;
    m_windows = std::move(windows);
    m_iconPath = std::move(iconPath);
    // Aplazado siempre: viene del despacho del puntero y abrir la superficie reentra en Wayland.
    m_showTimer.start(visible() ? std::chrono::milliseconds(0) : kShowDelay, [this] { open(); });
  }

  void DockPreview::updateWindows(std::vector<ToplevelInfo> windows) {
    const auto same = [](const ToplevelInfo& a, const ToplevelInfo& b) {
      return a.handle == b.handle && a.extHandle == b.extHandle && a.title == b.title;
    };
    if (std::ranges::equal(windows, m_windows, same)) {
      return;
    }
    m_windows = std::move(windows);
    if (m_windows.empty()) {
      hide();
    } else if (visible()) {
      open();
    }
  }

  void DockPreview::release() {
    m_showTimer.stop();
    if (visible()) {
      m_hideTimer.start(kHideDelay, [this] { hide(); });
    }
  }

  void DockPreview::hide() {
    m_showTimer.stop();
    m_hideTimer.stop();
    if (visible()) {
      closePopup();
      m_callbacks.hidden();
    }
  }

  void DockPreview::closePopup() {
    m_capture->cancelInFlight();
    m_cards.clear();
    m_popup.reset();
  }

  void DockPreview::open() {
    const bool wasInside = m_popup != nullptr && m_popup->pointerInside;
    closePopup();
    const WaylandOutput* output = m_platform.wayland().findOutputByWl(m_anchor.output);
    if (m_anchor.parent == nullptr || output == nullptr || m_windows.empty() || !m_platform.hasXdgShell()) {
      return;
    }

    const bool vertical = m_anchor.edge == DockEdge::Left || m_anchor.edge == DockEdge::Right;
    constexpr float gap = Style::spaceSm;
    const auto total = static_cast<float>(vertical ? output->effectiveLogicalHeight() : output->effectiveLogicalWidth())
        - 6.0F * Style::spaceLg;
    m_cardWidth = kCardMaxWidth;
    const auto extent = [&] { return (vertical ? cardHeight(m_cardWidth) : m_cardWidth) + gap; };
    while (m_cardWidth > kCardMinWidth && extent() * static_cast<float>(m_windows.size()) > total) {
      m_cardWidth -= Style::spaceSm;
    }
    const auto fits = static_cast<std::size_t>(std::max(1.0F, std::floor(total / extent())));
    const std::size_t count = std::min(m_windows.size(), fits);
    for (std::size_t i = 0; i < count; ++i) {
      m_cards.push_back({.window = m_windows[i]});
    }

    const float along = extent() * static_cast<float>(count) - gap + 2.0F * kCardPad;
    const float across = (vertical ? m_cardWidth : cardHeight(m_cardWidth)) + 2.0F * kCardPad;
    m_popup = std::make_unique<DockPopup>();
    m_popup->chrome = popup_chrome::computeGeometry(
        vertical ? across : along, vertical ? along : across, m_config.config().shell.shadow,
        Style::popupShadowsEnabled()
    );

    PopupSurfaceConfig config{
        .anchorX = static_cast<std::int32_t>(std::round(m_anchor.x)),
        .anchorY = static_cast<std::int32_t>(std::round(m_anchor.y)),
        .anchorWidth = std::max(1, static_cast<std::int32_t>(std::round(m_anchor.width))),
        .anchorHeight = std::max(1, static_cast<std::int32_t>(std::round(m_anchor.height))),
        .width = m_popup->chrome.surfaceWidth,
        .height = m_popup->chrome.surfaceHeight,
        .constraintAdjustment =
            XDG_POSITIONER_CONSTRAINT_ADJUSTMENT_SLIDE_X | XDG_POSITIONER_CONSTRAINT_ADJUSTMENT_SLIDE_Y,
        .grab = false,
    };
    constexpr auto kGap = static_cast<std::int32_t>(Style::spaceMd);
    popup_chrome::Attachment attachment;
    switch (m_anchor.edge) {
    case DockEdge::Bottom:
      config.anchor = XDG_POSITIONER_ANCHOR_TOP;
      config.gravity = XDG_POSITIONER_GRAVITY_TOP;
      config.offsetY = -kGap;
      attachment = {popup_chrome::HorizontalAttachment::Center, popup_chrome::VerticalAttachment::Bottom};
      break;
    case DockEdge::Top:
      config.anchor = XDG_POSITIONER_ANCHOR_BOTTOM;
      config.gravity = XDG_POSITIONER_GRAVITY_BOTTOM;
      config.offsetY = kGap;
      attachment = {popup_chrome::HorizontalAttachment::Center, popup_chrome::VerticalAttachment::Top};
      break;
    case DockEdge::Right:
      config.anchor = XDG_POSITIONER_ANCHOR_LEFT;
      config.gravity = XDG_POSITIONER_GRAVITY_LEFT;
      config.offsetX = -kGap;
      attachment = {popup_chrome::HorizontalAttachment::Right, popup_chrome::VerticalAttachment::Center};
      break;
    case DockEdge::Left:
      config.anchor = XDG_POSITIONER_ANCHOR_RIGHT;
      config.gravity = XDG_POSITIONER_GRAVITY_RIGHT;
      config.offsetX = kGap;
      attachment = {popup_chrome::HorizontalAttachment::Left, popup_chrome::VerticalAttachment::Center};
      break;
    }
    popup_chrome::applyToConfig(config, m_popup->chrome, attachment);

    m_popup->surface = std::make_unique<PopupSurface>(m_platform.wayland());
    auto& surface = *m_popup->surface;
    surface.setRenderContext(&m_renderContext);
    surface.setConfigureCallback([this](std::uint32_t, std::uint32_t) {
      if (m_popup != nullptr) {
        m_popup->surface->requestLayout();
      }
    });
    surface.setPrepareFrameCallback([this](bool, bool needsLayout) { prepareFrame(needsLayout); });
    surface.setDismissedCallback([this] { DeferredCall::callLater([this] { hide(); }); });
    if (!surface.initialize(m_anchor.parent, m_anchor.output, config)) {
      kLog.warn("failed to create the window previews popup");
      closePopup();
      return;
    }
    popup_chrome::setContentInputRegion(surface, m_popup->chrome);
    m_popup->wlSurface = surface.wlSurface();
    if (wasInside) {
      release(); // al cerrar una ventana la tira se rehace: si el puntero no cae en la nueva, se va sola
    }
    m_nextCapture = 0;
    captureNext();
  }

  void DockPreview::buildScene() {
    auto& popup = *m_popup;
    Renderer& renderer = popup.surface->renderTarget().renderer();
    popup.sceneRoot = ui::node({});
    popup.sceneRoot->setSize(static_cast<float>(popup.surface->width()), static_cast<float>(popup.surface->height()));
    if (Style::popupShadowsEnabled()) {
      (void)popup_chrome::addShadow(
          *popup.sceneRoot, popup.chrome, m_config.config().shell.shadow, Style::scaledRadiusLg()
      );
    }
    (void)popup_chrome::addCardBackground(*popup.sceneRoot, popup.chrome, 1.0F);

    const bool vertical = m_anchor.edge == DockEdge::Left || m_anchor.edge == DockEdge::Right;
    const float height = cardHeight(m_cardWidth);
    const float thumbWidth = m_cardWidth - 2.0F * kCardPad;
    const float thumbHeight = height - kTitleHeight - kCardPad;
    for (std::size_t i = 0; i < m_cards.size(); ++i) {
      auto& card = m_cards[i];
      const float offset = static_cast<float>(i) * ((vertical ? height : m_cardWidth) + Style::spaceSm);
      const auto highlight = [this, i](bool on) {
        if (i < m_cards.size()) {
          m_cards[i].background->setFill(on ? colorSpecFromRole(ColorRole::SurfaceContainerHigh) : clearColorSpec());
        }
      };
      // Aplazado: ambas acciones pueden cerrar esta misma superficie mientras despacha el clic.
      const auto later = [this, window = card.window](std::function<void(const ToplevelInfo&)> action) {
        return [window, action = std::move(action)] { DeferredCall::callLater([window, action] { action(window); }); };
      };
      auto area = ui::inputArea({
          .x = popup.chrome.contentX() + kCardPad + (vertical ? 0.0F : offset),
          .y = popup.chrome.contentY() + kCardPad + (vertical ? offset : 0.0F),
          .width = m_cardWidth,
          .height = height,
          .onEnter = [highlight](const InputArea::PointerData&) { highlight(true); },
          .onLeave = [highlight] { highlight(false); },
          .onClick = [run = later(m_callbacks.activate)](const InputArea::PointerData&) { run(); },
      });
      area->addChild(
          ui::box({
              .out = &card.background,
              .fill = clearColorSpec(),
              .radius = 0.0F,
              .width = m_cardWidth,
              .height = height,
          })
      );
      constexpr float kClose = Style::controlHeightSm - Style::spaceSm;
      auto title = ui::label({
          .text = card.window.title.empty() ? card.window.appId : card.window.title,
          .fontSize = Style::fontSizeCaption,
          .color = colorSpecFromRole(ColorRole::OnSurface),
          .maxWidth = thumbWidth - kClose - Style::spaceXs,
          .maxLines = 1,
          .ellipsize = TextEllipsize::End,
      });
      title->layout(renderer);
      title->setPosition(kCardPad, std::round((kTitleHeight - title->height()) * 0.5F));
      area->addChild(std::move(title));
      auto close = ui::button({
          .glyph = "close",
          .glyphSize = Style::fontSizeCaption,
          .controlHeight = kClose,
          .variant = ButtonVariant::Ghost,
          .padding = 0.0F,
          .width = kClose,
          .height = kClose,
          .onClick = later(m_callbacks.close),
          .onEnter = [highlight] { highlight(true); },
          .onLeave = [highlight] { highlight(false); },
      });
      close->setPosition(m_cardWidth - kCardPad - kClose, std::round((kTitleHeight - kClose) * 0.5F));
      close->layout(renderer);
      area->addChild(std::move(close));

      area->addChild(
          ui::image({
              .out = &card.thumbnail,
              .fit = ImageFit::Contain,
              .radius = 0.0F,
              .width = thumbWidth,
              .height = thumbHeight,
              .visible = false,
              .configure = [](Image& image) { image.setPosition(kCardPad, kTitleHeight); },
          })
      );
      // Mientras llega la captura, o si el compositor no la permite, el icono de la app.
      area->addChild(
          ui::image({
              .out = &card.icon,
              .fit = ImageFit::Contain,
              .width = kIconSize,
              .height = kIconSize,
              .configure = [&](Image& image) {
                if (!m_iconPath.empty()) {
                  (void)image.setSourceFile(renderer, m_iconPath, static_cast<int>(kIconSize) * 2, true);
                }
                image.setPosition(
                    std::round((m_cardWidth - kIconSize) * 0.5F),
                    kTitleHeight + std::round((thumbHeight - kIconSize) * 0.5F)
                );
              },
          })
      );
      popup.sceneRoot->addChild(std::move(area));
    }
    popup.inputDispatcher.setSceneRoot(popup.sceneRoot.get());
    popup.inputDispatcher.setCursorShapeCallback([this](std::uint32_t serial, std::uint32_t shape) {
      m_platform.setCursorShape(serial, shape);
    });
    popup.surface->setSceneRoot(popup.sceneRoot.get());
  }

  void DockPreview::prepareFrame(bool needsLayout) {
    if (m_popup == nullptr || m_popup->surface->width() == 0 || m_popup->surface->height() == 0) {
      return;
    }
    m_renderContext.makeCurrent(m_popup->surface->renderTarget());
    if (m_popup->sceneRoot == nullptr) {
      if (!needsLayout) {
        return;
      }
      UiPhaseScope layoutPhase(UiPhase::Layout);
      buildScene();
    }
    UiPhaseScope layoutPhase(UiPhase::Layout);
    for (auto& card : m_cards) {
      if (!card.pending) {
        continue;
      }
      const auto& image = *card.pending;
      const bool loaded = card.thumbnail->setSourceRaw(
          m_popup->surface->renderTarget().renderer(), image.rgba.data(), image.rgba.size(), image.width, image.height,
          image.width * 4, PixmapFormat::RGBA, true
      );
      card.thumbnail->setVisible(loaded);
      card.icon->setVisible(!loaded);
      card.pending.reset();
    }
  }

  void DockPreview::captureNext() {
    while (m_popup != nullptr && m_nextCapture < m_cards.size() && m_capture->available()) {
      const std::size_t index = m_nextCapture++;
      auto* handle = m_cards[index].window.extHandle;
      bool live = false;
      m_platform.wayland().visitExtToplevelHandles([&](ext_foreign_toplevel_handle_v1* each) {
        live |= each == handle;
      });
      if (handle == nullptr || !live) {
        continue;
      }
      // Al doble del tamaño en pantalla: nítida también con escala.
      const int width = static_cast<int>(m_cardWidth) * 2;
      m_capture->capture(
          handle, width, static_cast<int>(static_cast<float>(width) * kThumbRatio),
          [this, index](std::optional<ScreencopyImage> image, const std::string& error) {
            if (!error.empty()) {
              kLog.debug("window preview skipped: {}", error);
            } else if (image && m_popup != nullptr && index < m_cards.size()) {
              m_cards[index].pending = std::move(image);
              m_popup->surface->requestLayout();
            }
            captureNext();
          }
      );
      return;
    }
  }

  bool DockPreview::onPointerEvent(const PointerEvent& event) {
    if (m_popup == nullptr || event.surface == nullptr || event.surface != m_popup->wlSurface) {
      return false;
    }
    (void)routePopupEvent(*m_popup, event);
    if (event.type == PointerEvent::Type::Leave) {
      release();
    } else {
      m_hideTimer.stop();
    }
    return true;
  }

} // namespace shell::dock
