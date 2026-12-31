#include "shell/bar/widgets/okaru_separator_widget.h"

#include "ui/builders.h"
#include "ui/style.h"

#include <algorithm>
#include <cmath>

void SeparatorWidget::create() {
  // La línea es la raíz, sin hijos: así la barra no la enmarca en una cápsula.
  setRoot(ui::box({.out = &m_line, .fill = widgetForegroundOr(colorSpecFromRole(ColorRole::OnSurface))}));
}

void SeparatorWidget::doLayout(Renderer& /*renderer*/, float /*containerWidth*/, float /*containerHeight*/) {
  if (m_line == nullptr) {
    return;
  }
  m_line->setFill(widgetForegroundOr(colorSpecFromRole(ColorRole::OnSurface)));
  const float length = std::round(static_cast<float>(m_length) * m_contentScale);
  const float thickness = std::max(1.0F, std::round(Style::borderWidth * m_contentScale));
  m_line->setSize(m_verticalBar ? length : thickness, m_verticalBar ? thickness : length);
}
