#pragma once

// OKARU: línea fina entre widgets de la barra (como un "|", pero dibujada: no depende de la fuente).

#include "shell/bar/widget.h"

class SeparatorWidget : public Widget {
public:
  struct Options {
    int length = 14; // como un "|" en el texto de al lado
  };

  SeparatorWidget(bool verticalBar, Options options) : m_length(options.length), m_verticalBar(verticalBar) {}

  void create() override;

  bool isBarClickThrough() const noexcept override { return nonInteractive(); }

private:
  void doLayout(Renderer& renderer, float containerWidth, float containerHeight) override;

  Box* m_line = nullptr;
  int m_length;
  bool m_verticalBar;
};
