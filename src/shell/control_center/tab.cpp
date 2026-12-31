#include "shell/control_center/tab.h"

#include "core/deferred_call.h"
#include "shell/panel/panel_manager.h"
#include "ui/builders.h"

#include <memory>

namespace control_center {

  void applySectionCardStyle(Flex& card, float scale, float fillOpacity) {
    card.setCardStyle(scale, fillOpacity);
    card.setDirection(FlexDirection::Vertical);
    card.setAlign(FlexAlign::Stretch);
    card.setGap(Style::spaceSm * scale);
    card.setPadding(Style::spaceMd * scale);
  }

  Label* addTitle(Flex& parent, const std::string& text, float scale) {
    Label* ptr = nullptr;
    auto label = ui::label({
        .out = &ptr,
        .text = text,
        .fontSize = Style::fontSizeTitle * scale,
        .fontWeight = FontWeight::Bold,
        .color = colorSpecFromRole(ColorRole::OnSurface),
    });
    parent.addChild(std::move(label));
    return ptr;
  }

  void addBody(Flex& parent, const std::string& text, float scale) {
    parent.addChild(
        ui::label({
            .text = text,
            .fontSize = Style::fontSizeBody * scale,
            .color = colorSpecFromRole(ColorRole::OnSurfaceVariant),
        })
    );
  }

  std::unique_ptr<Flex> makeEmptyState(
      const std::string& glyph, const std::string& title, const std::string& body, float scale,
      const std::string& actionLabel, std::function<void()> onAction
  ) {
    auto state = ui::column(
        {.align = FlexAlign::Center,
         .justify = FlexJustify::Center,
         .gap = Style::spaceSm * scale,
         .paddingV = Style::spaceLg * scale,
         .paddingH = Style::spaceMd * scale},
        ui::glyph({
            .glyph = glyph,
            .glyphSize = Style::controlHeightLg * scale,
            .color = colorSpecFromRole(ColorRole::OnSurfaceVariant),
        }),
        ui::label({
            .text = title,
            .fontSize = Style::fontSizeBody * scale,
            .fontWeight = FontWeight::Bold,
            .color = colorSpecFromRole(ColorRole::OnSurface),
            .textAlign = TextAlign::Center,
        })
    );
    if (!body.empty()) {
      state->addChild(
          ui::label({
              .text = body,
              .fontSize = Style::fontSizeCaption * scale,
              .color = colorSpecFromRole(ColorRole::OnSurfaceVariant),
              .textAlign = TextAlign::Center,
          })
      );
    }
    if (onAction) {
      state->addChild(
          ui::button({
              .text = actionLabel,
              .variant = ButtonVariant::Outline,
              .onClick = std::move(onAction),
          })
      );
    }
    return state;
  }

  void setConfirmedClick(Button& button, std::string question, std::function<void()> action) {
    auto armed = std::make_shared<bool>(false);
    const auto arm = [&button, armed, question = std::move(question)](bool on) {
      *armed = on;
      button.setText(on ? question : std::string{});
      button.setVariant(on ? ButtonVariant::Destructive : ButtonVariant::Ghost);
      PanelManager::instance().requestLayout();
    };
    button.setOnLeave([arm, armed] {
      if (*armed) {
        arm(false);
      }
    });
    button.setOnClick([arm, armed, action = std::move(action)] {
      if (!*armed) {
        arm(true);
        return;
      }
      arm(false);
      DeferredCall::callLater(action); // puede reconstruir la fila y destruir este botón
    });
  }

  std::unique_ptr<Flex> makeCardHeaderRow(const std::string& title, float scale) {
    return ui::row(
        {.align = FlexAlign::Center, .gap = Style::spaceSm * scale, .minHeight = Style::controlHeightSm * scale},
        ui::label({
            .text = title,
            .fontSize = Style::fontSizeBody * scale,
            .fontWeight = FontWeight::Bold,
            .color = colorSpecFromRole(ColorRole::OnSurface),
            .flexGrow = 1.0F,
        })
    );
  }

} // namespace control_center

std::unique_ptr<Flex> Tab::createHeaderActions() { return nullptr; }
