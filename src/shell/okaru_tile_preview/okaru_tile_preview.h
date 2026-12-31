#pragma once

// OKARU: hueco que ocupará una ventana al soltarla contra un borde de la pantalla (layout "Escritorio").

#include <cstdint>
#include <memory>
#include <optional>

class LayerSurface;
class Node;
class RenderContext;
class WaylandConnection;

struct TilePreviewRect { // coordenadas lógicas globales
  std::int32_t x = 0;
  std::int32_t y = 0;
  std::int32_t width = 0;
  std::int32_t height = 0;
};

class OkaruTilePreview {
public:
  OkaruTilePreview();
  ~OkaruTilePreview();

  void initialize(WaylandConnection& wayland, RenderContext* renderContext);
  void show(const std::optional<TilePreviewRect>& rect); // vacío = quitar

private:
  void prepareFrame();

  WaylandConnection* m_wayland = nullptr;
  RenderContext* m_renderContext = nullptr;
  std::unique_ptr<LayerSurface> m_surface;
  std::unique_ptr<Node> m_root;
};
