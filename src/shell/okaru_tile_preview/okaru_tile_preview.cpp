#include "shell/okaru_tile_preview/okaru_tile_preview.h"

#include "core/ui_phase.h"
#include "render/render_context.h"
#include "render/scene/node.h"
#include "ui/builders.h"
#include "ui/palette.h"
#include "ui/style.h"
#include "wayland/layer_surface.h"
#include "wayland/wayland_connection.h"

#include <algorithm>

OkaruTilePreview::OkaruTilePreview() = default;
OkaruTilePreview::~OkaruTilePreview() { show(std::nullopt); }

void OkaruTilePreview::initialize(WaylandConnection& wayland, RenderContext* renderContext) {
  m_wayland = &wayland;
  m_renderContext = renderContext;
}

void OkaruTilePreview::show(const std::optional<TilePreviewRect>& rect) {
  if (m_surface != nullptr) {
    m_surface->setSceneRoot(nullptr);
    m_surface.reset();
  }
  m_root.reset();
  if (!rect || m_wayland == nullptr || rect->width <= 0 || rect->height <= 0) {
    return;
  }
  const auto& outputs = m_wayland->outputs();
  const auto out = std::ranges::find_if(outputs, [&](const auto& output) {
    return output.done
        && rect->x >= output.logicalX
        && rect->x < output.logicalX + output.effectiveLogicalWidth()
        && rect->y >= output.logicalY
        && rect->y < output.logicalY + output.effectiveLogicalHeight();
  });
  if (out == outputs.end()) {
    return;
  }
  m_surface = std::make_unique<LayerSurface>(
      *m_wayland,
      LayerSurfaceConfig{
          .nameSpace = "okaru-tile-preview",
          .layer = LayerShellLayer::Top,
          .anchor = LayerShellAnchor::Top | LayerShellAnchor::Left,
          .width = static_cast<std::uint32_t>(rect->width),
          .height = static_cast<std::uint32_t>(rect->height),
          .exclusiveZone = -1,
          .marginTop = rect->y - out->logicalY,
          .marginLeft = rect->x - out->logicalX,
          .keyboard = LayerShellKeyboard::None,
      }
  );
  m_surface->setRenderContext(m_renderContext);
  m_surface->setConfigureCallback([this](std::uint32_t, std::uint32_t) { m_surface->requestLayout(); });
  m_surface->setPrepareFrameCallback([this](bool, bool) { prepareFrame(); });
  if (!m_surface->initialize(out->output)) {
    m_surface.reset();
    return;
  }
  m_surface->setClickThrough(true);
}

void OkaruTilePreview::prepareFrame() {
  if (m_renderContext == nullptr || m_surface->width() == 0 || m_surface->height() == 0) {
    return;
  }
  m_renderContext->makeCurrent(m_surface->renderTarget());
  UiPhaseScope layoutPhase(UiPhase::Layout);
  const auto width = static_cast<float>(m_surface->width());
  const auto height = static_cast<float>(m_surface->height());
  if (m_root == nullptr) {
    m_root = ui::node({.width = width, .height = height});
    m_root->addChild(
        ui::box({
            .fill = colorSpecFromRole(ColorRole::Primary, 0.22F),
            .border = colorSpecFromRole(ColorRole::Primary),
            .borderWidth = 2.0F,
            .radius = 0.0F,
            .width = width,
            .height = height,
        })
    );
    m_surface->setSceneRoot(m_root.get());
  }
  m_root->layout(m_surface->renderTarget().renderer());
}
