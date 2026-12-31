#include "shell/bar/widgets/okaru_separator_widget_definition.h"

const okaru::bar::WidgetDefinition<SeparatorWidget::Options>& separatorWidgetDefinition() {
  using okaru::bar::field;
  using Options = SeparatorWidget::Options;

  static const okaru::bar::WidgetDefinition<SeparatorWidget::Options> definition{
      .type = "separator",
      .fields = {field<&Options::length>({.key = "length", .minValue = 4.0, .maxValue = 64.0, .step = 1.0})},
      // Como el espaciador: los clics pasan a la barra salvo que se active.
      .commonOverrides = {{.key = "interactive", .defaultValue = false}},
  };
  return definition;
}
