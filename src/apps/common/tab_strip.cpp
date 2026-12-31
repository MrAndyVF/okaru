#include "apps/common/tab_strip.h"

#include "render/core/renderer.h"
#include "render/scene/input_area.h"
#include "ui/builders.h"
#include "ui/palette.h"
#include "ui/style.h"

#include <algorithm>
#include <cmath>
#include <linux/input-event-codes.h>

namespace okaru::apps {

  namespace {

    // El ancho lo da la fila (y cambia mientras se desliza una barra lateral): aquí se recoloca lo de dentro.
    class TabNode final : public Node {
    public:
      Box* background = nullptr;
      InputArea* area = nullptr;
      Label* label = nullptr;
      Node* closeBox = nullptr;
      Node* closeIcon = nullptr;
      Node* closeArea = nullptr;
      float side = 0.0F;
      float scale = 1.0F;

    private:
      LayoutSize doMeasure(Renderer& /*renderer*/, const LayoutConstraints& constraints) override {
        return constraints.constrain({.width = 0.0F, .height = height()});
      }

      void doLayout(Renderer& renderer) override {
        background->setSize(width(), height());
        area->setSize(width(), height());
        // El nombre se acorta si no cabe sin tapar la X.
        label->setMaxWidth(std::max(1.0F, width() - 2.0F * (side + 8.0F * scale)));
        label->layout(renderer);
        label->setPosition(
            std::round((width() - label->width()) * 0.5F), std::round((height() - label->height()) * 0.5F)
        );
        const float x = std::round(width() - side - 6.0F * scale);
        const float y = std::round((height() - side) * 0.5F);
        closeBox->setPosition(x, y);
        closeArea->setPosition(x, y);
        closeIcon->setPosition(
            std::round(x + (side - closeIcon->width()) * 0.5F), std::round(y + (side - closeIcon->height()) * 0.5F)
        );
        closeIcon->layout(renderer);
      }
    };

  } // namespace

  // `renderer` y `width` ya no hacen falta; siguen en la firma para no romper las apps ya instaladas.
  std::unique_ptr<Node> tabStrip(Renderer* /*renderer*/, float /*width*/, float scale, TabStripProps props) {
    const float height = Style::controlHeightSm * scale;
    const float side = 22.0F * scale;
    const float radius = Style::radiusMd * scale;

    auto tabs = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceXs * scale,
        .paddingV = 3.0F * scale,
        .paddingH = Style::spaceMd * scale,
        .fill = colorSpecFromRole(ColorRole::SurfaceContainerLow),
    });
    for (std::size_t i = 0; i < props.tabs.size(); ++i) {
      const bool active = i == props.active;
      auto tab = std::make_unique<TabNode>();
      tab->side = side;
      tab->scale = scale;
      tab->setSize(0.0F, height);
      tab->setFlexGrow(1.0F);

      // Fondo: la activa en el contenedor primario; las demás se marcan apenas al pasar el puntero.
      Box* background = nullptr;
      const ColorSpec restFill = active ? colorSpecFromRole(ColorRole::PrimaryContainer) : clearColorSpec();
      const ColorSpec hoverFill = active ? restFill : colorSpecFromRole(ColorRole::OnSurface, 0.06F);
      tab->addChild(ui::box({.out = &background, .fill = restFill, .radius = radius}));
      tab->background = background;
      auto area = ui::inputArea({
          .out = &tab->area,
          .acceptedButtons = InputArea::buttonMask({BTN_LEFT, BTN_MIDDLE}),
          .tooltip = props.tabs[i].tooltip,
          .onClick = [onActivate = props.onActivate, onClose = props.onClose, i](const InputArea::PointerData& data) {
            data.button == BTN_MIDDLE ? onClose(i) : onActivate(i);
          },
      });
      area->setOnEnter([background, hoverFill](const InputArea::PointerData&) { background->setFill(hoverFill); });
      area->setOnLeave([background, restFill] { background->setFill(restFill); });
      tab->addChild(std::move(area));

      const ColorRole text = active ? ColorRole::OnPrimaryContainer : ColorRole::OnSurface;
      auto label = ui::label({
          .out = &tab->label,
          .text = props.tabs[i].title,
          .fontSize = Style::fontSizeCaption * scale,
          .fontWeight = active ? FontWeight::SemiBold : FontWeight::Normal,
          .color = colorSpecFromRole(text),
          .maxLines = 1,
          .ellipsize = TextEllipsize::Middle,
      });
      label->setHitTestVisible(false);
      tab->addChild(std::move(label));

      // X a la derecha: su recuadro se oscurece al pasar el puntero (en la activa, un tono más oscuro del primario).
      Box* closeBox = nullptr;
      const ColorSpec closeHover =
          active ? colorSpecFromRole(ColorRole::Shadow, 0.22F) : colorSpecFromRole(ColorRole::OnSurface, 0.12F);
      auto closeBackground =
          ui::box({.out = &closeBox, .fill = clearColorSpec(), .radius = radius, .width = side, .height = side});
      tab->closeBox = tab->addChild(std::move(closeBackground));
      const float glyphSize = 14.0F * scale;
      auto icon = ui::glyph({
          .glyph = "x",
          .glyphSize = glyphSize,
          .color = colorSpecFromRole(text, 0.85F),
          .width = glyphSize,
          .height = glyphSize,
      });
      icon->setHitTestVisible(false);
      tab->closeIcon = tab->addChild(std::move(icon));
      auto close = ui::inputArea({
          .tooltip = props.closeTooltip,
          .width = side,
          .height = side,
          .onClick = [onClose = props.onClose, i](const InputArea::PointerData&) { onClose(i); },
      });
      close->setZIndex(1);
      close->setOnEnter([closeBox, closeHover](const InputArea::PointerData&) { closeBox->setFill(closeHover); });
      close->setOnLeave([closeBox] { closeBox->setFill(clearColorSpec()); });
      tab->closeArea = tab->addChild(std::move(close));
      tabs->addChild(std::move(tab));
    }
    return tabs;
  }

} // namespace okaru::apps
