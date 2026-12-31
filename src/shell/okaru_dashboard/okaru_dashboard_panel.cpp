#include "shell/okaru_dashboard/okaru_dashboard_panel.h"

#include "config/config_service.h"
#include "core/input/key_modifiers.h"
#include "core/input/keybind_matcher.h"
#include "i18n/i18n.h"
#include "render/animation/animation_manager.h"
#include "render/core/renderer.h"
#include "render/scene/input_area.h"
#include "scripting/plugin_id.h"
#include "shell/control_center/shortcut_registry.h"
#include "shell/control_center/tab.h"
#include "shell/panel/panel_button_style.h"
#include "shell/panel/panel_manager.h"
#include "ui/builders.h"
#include "ui/controls/button.h"
#include "ui/controls/drag_source.h"
#include "ui/controls/drop_zone.h"
#include "ui/controls/scroll_view.h"
#include "ui/controls/segmented.h"
#include "ui/drag_drop_controller.h"
#include "ui/palette.h"
#include "ui/style.h"

#include <algorithm>
#include <linux/input-event-codes.h>

using namespace okaru::dashboard;

namespace {

    constexpr std::string_view kCardDragType = "okaru-dashboard-card";

  constexpr const char* kPanelId = "control-center";
  constexpr float kCell = 112.0F;      // ancho de una columna (sin escalar)
  constexpr float kCardHeight = 104.0F; // todas las filas miden lo mismo
  constexpr float kEditHeight = 64.0F;  // en edición, más bajas: se ve el conjunto sin desplazar

  std::string tr(const std::string& key) { return i18n::tr("okaru.dashboard." + key); }

  std::unique_ptr<Button>
  smallButton(float scale, std::string text, std::string glyph, ButtonVariant variant, std::function<void()> onClick) {
    return ui::button({
        .text = text.empty() ? std::nullopt : std::optional<std::string>(std::move(text)),
        .glyph = glyph.empty() ? std::nullopt : std::optional<std::string>(std::move(glyph)),
        .fontSize = Style::fontSizeCaption * scale,
        .glyphSize = glyph.empty() ? std::nullopt : std::optional<float>(Style::fontSizeBody * scale),
        .variant = variant,
        .minWidth = Style::controlHeightSm * scale,
        .minHeight = Style::controlHeightSm * scale,
        .padding = Style::spaceXs * scale,
        .onClick = std::move(onClick),
    });
  }

} // namespace

OkaruDashboardPanel::OkaruDashboardPanel(CardDeps deps) : m_deps(deps) {
  setHostedDetailOpener([this](std::string_view id) {
    auto* manager = PanelManager::current();
    if (manager == nullptr || !manager->isOpenPanel(kPanelId) || !m_details.contains(std::string(id))) {
      return false;
    }
    requestDetail(std::string(id));
    return true;
  });
}

OkaruDashboardPanel::~OkaruDashboardPanel() { setHostedDetailOpener(nullptr); }

void OkaruDashboardPanel::addDetail(
    std::string id, std::string titleKey, std::string glyph, std::unique_ptr<Tab> tab, float height
) {
  m_details[std::move(id)] = Detail{std::move(titleKey), std::move(glyph), std::move(tab), height};
}

OkaruDashboardPanel::Detail* OkaruDashboardPanel::activeDetail() {
  const auto it = m_details.find(m_activeDetail);
  return it == m_details.end() ? nullptr : &it->second;
}

// Detalle emergente: una capa que atenúa el centro de control (clic en ella = cerrar) y encima la pestaña en
// una tarjeta. Pulsar la misma tarjeta otra vez lo cierra.
void OkaruDashboardPanel::applyDetail(const std::string& id) {
  const bool same = id == m_activeDetail;
  closeDetail();
  if (same || m_root == nullptr) {
    markDirty();
    return;
  }
  Detail& detail = m_details.at(id);
  m_activeDetail = id;
  const float scale = contentScale();
  detail.tab->setContentScale(scale);
  detail.tab->setPanelCardOpacity(panelCardOpacity());

  auto scrim = std::make_unique<ClickFlex>();
  scrim->setParticipatesInLayout(false);
  scrim->setFill(colorSpecFromRole(ColorRole::Surface, 0.7F));
  scrim->setActivation([this] { requestDetail({}); });
  m_scrim = static_cast<Flex*>(m_root->addChild(std::move(scrim)));

  auto card = ui::column({
      .out = &m_detailCard,
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
      .padding = Style::spaceLg * scale,
      .participatesInLayout = false,
      .configure = [scale](Flex& f) {
        f.setCardStyle(scale, 1.0F, true);
        f.setFill(colorSpecFromRole(ColorRole::SurfaceContainer));
        f.setBorder(colorSpecFromRole(ColorRole::Primary), Style::borderWidth);
      },
  });
  // Fondo de la tarjeta: absorbe los clics para que no lleguen a la capa de atrás.
  auto blocker = ui::inputArea({});
  blocker->setParticipatesInLayout(false);
  blocker->setAcceptedButtons(InputArea::buttonMask({BTN_LEFT, BTN_RIGHT, BTN_MIDDLE}));
  card->addChild(std::move(blocker));

  auto header = ui::row({.align = FlexAlign::Center, .gap = Style::spaceSm * scale});
  header->addChild(ui::glyph({
      .glyph = detail.glyph,
      .glyphSize = Style::fontSizeTitle * scale,
      .color = colorSpecFromRole(ColorRole::Primary),
  }));
  header->addChild(ui::label({
      .text = i18n::tr(detail.titleKey),
      .fontSize = Style::fontSizeTitle * scale,
      .fontWeight = FontWeight::Bold,
      .color = colorSpecFromRole(ColorRole::Primary),
      .flexGrow = 1.0F,
  }));
  if (auto actions = detail.tab->createHeaderActions(); actions != nullptr) {
    header->addChild(std::move(actions));
  }
  header->addChild(ui::button({
      .glyph = "x",
      .variant = ButtonVariant::Ghost,
      .tooltip = tr("close"),
      .onClick = [this] { requestDetail({}); },
  }));
  card->addChild(std::move(header));
  auto body = ui::column({.out = &m_detailBody, .align = FlexAlign::Stretch, .clipChildren = true, .flexGrow = 1.0F});
  auto container = detail.tab->create();
  container->setParticipatesInLayout(false); // se ubica a mano en doLayout, como en OkaruTabPanel
  m_detailContainer = container.get();
  body->addChild(std::move(container));
  card->addChild(std::move(body));
  m_root->addChild(std::move(card));
  detail.tab->setActive(true);
  // Entrada con la curva y la velocidad del estilo de animación elegido (MotionService).
  if (m_animations != nullptr) {
    m_scrim->setOpacity(0.0F);
    m_detailCard->setOpacity(0.0F);
    m_animations->animate(0.0F, 1.0F, static_cast<float>(Style::animNormal), Easing::EaseOutCubic, [this](float v) {
      if (m_scrim != nullptr && m_detailCard != nullptr) {
        m_scrim->setOpacity(v);
        m_detailCard->setOpacity(v);
        PanelManager::instance().requestRedraw();
      }
    }, {}, m_detailCard);
  }
  markDirty();
}

// Abrir/cerrar se aplica en la siguiente actualización: los clics que lo piden vienen de nodos que se quitan.
void OkaruDashboardPanel::requestDetail(std::string id) {
  m_pendingDetail = std::move(id);
  m_detailPending = true;
  markDirty();
}

void OkaruDashboardPanel::closeDetail() {
  if (m_animations != nullptr && m_detailCard != nullptr) {
    m_animations->cancelForOwner(m_detailCard);
  }
  Detail* detail = activeDetail();
  m_activeDetail.clear();
  if (detail != nullptr) {
    detail->tab->setActive(false);
    detail->tab->onClose();
  }
  if (m_root != nullptr) {
    if (m_detailCard != nullptr) {
      (void)m_root->removeChild(m_detailCard);
    }
    if (m_scrim != nullptr) {
      (void)m_root->removeChild(m_scrim);
    }
  }
  m_scrim = nullptr;
  m_detailCard = nullptr;
  m_detailBody = nullptr;
  m_detailContainer = nullptr;
}

void OkaruDashboardPanel::onFrameTick(float deltaMs) {
  if (Detail* detail = activeDetail(); detail != nullptr) {
    detail->tab->onFrameTick(deltaMs);
  }
}

bool OkaruDashboardPanel::dismissTransientUi() {
  Detail* detail = activeDetail();
  return detail != nullptr && detail->tab->dismissTransientUi();
}

bool OkaruDashboardPanel::handleGlobalKey(std::uint32_t sym, std::uint32_t modifiers, bool pressed, bool preedit) {
  Detail* detail = activeDetail();
  if (detail == nullptr) {
    return pressed && handleEditKey(sym, modifiers);
  }
  if (detail->tab->handleKey(sym, modifiers, pressed, preedit)) {
    return true;
  }
  // Esc cierra primero el detalle; el siguiente Esc, el centro de control.
  if (pressed && KeybindMatcher::matches(KeybindAction::Cancel, sym, modifiers)) {
    requestDetail({});
    return true;
  }
  return false;
}

// Edición con teclado: flechas eligen, Mayús+flechas mueven, Supr quita, Esc retrocede un paso.
bool OkaruDashboardPanel::handleEditKey(std::uint32_t sym, std::uint32_t modifiers) {
  if (m_mode == Mode::View) {
    return false;
  }
  if (KeybindMatcher::matches(KeybindAction::Cancel, sym, modifiers)) {
    if (m_mode == Mode::Add) {
      m_mode = Mode::Edit;
    } else if (m_selected.has_value()) {
      m_selected.reset();
    } else {
      m_mode = Mode::View;
    }
    markDirty();
    return true;
  }
  const std::size_t count = currentCards().size();
  if (m_mode != Mode::Edit || count == 0) {
    return false;
  }
  if (KeybindMatcher::matches(KeybindAction::Delete, sym, modifiers) && m_selected.has_value()) {
    removeSelected();
    return true;
  }
  const bool shift = (modifiers & KeyMod::Shift) != 0;
  const std::uint32_t rest = modifiers & ~KeyMod::Shift;
  const bool back =
      KeybindMatcher::matches(KeybindAction::Left, sym, rest) || KeybindMatcher::matches(KeybindAction::Up, sym, rest);
  if (!back
      && !KeybindMatcher::matches(KeybindAction::Right, sym, rest)
      && !KeybindMatcher::matches(KeybindAction::Down, sym, rest)) {
    return false;
  }
  if (shift) {
    moveSelected(back ? -1 : 1);
    return true;
  }
  if (!m_selected.has_value()) {
    m_selected = back ? count - 1 : 0;
  } else {
    m_selected = (*m_selected + (back ? count - 1 : 1)) % count;
  }
  markDirty();
  return true;
}

float OkaruDashboardPanel::cellWidth() const { return scaled(kCell); }

float OkaruDashboardPanel::preferredWidth() const {
  const float gap = Style::spaceSm * contentScale();
  // Cuadrícula + margen propio + margen de la decoración del panel (PanelManager lo resta del ancho).
  return cellWidth() * kColumns + gap * (kColumns - 1)
      + (Style::spaceLg + Style::panelPadding) * contentScale() * 2.0F;
}

std::vector<ControlCenterCardConfig> OkaruDashboardPanel::currentCards() const {
  return m_deps.services.config != nullptr ? m_deps.services.config->config().controlCenter.cards
                                           : defaultControlCenterCards();
}

void OkaruDashboardPanel::moveCard(std::size_t from, std::size_t to) {
  auto cards = currentCards();
  if (from >= cards.size() || to >= cards.size() || from == to) {
    return;
  }
  auto card = std::move(cards[from]);
  cards.erase(cards.begin() + static_cast<std::ptrdiff_t>(from));
  cards.insert(cards.begin() + static_cast<std::ptrdiff_t>(to), std::move(card));
  if (m_selected.has_value()) {
    m_selected = to; // la que se acaba de mover sigue elegida
  }
  save(std::move(cards));
}

void OkaruDashboardPanel::save(std::vector<ControlCenterCardConfig> cards) {
  if (m_deps.services.config != nullptr) {
    (void)m_deps.services.config->setOverride({"control_center", "cards"}, std::move(cards));
  }
  markDirty();
}

Shortcut* OkaruDashboardPanel::shortcutFor(std::string_view type) {
  const std::string id(shortcutId(type));
  if (id.empty()) {
    return nullptr;
  }
  auto it = m_shortcuts.find(id);
  if (it == m_shortcuts.end()) {
    auto created = ShortcutRegistry::create(id, m_deps.services.shortcutServices());
    if (created == nullptr) {
      return nullptr;
    }
    it = m_shortcuts.emplace(id, std::move(created)).first;
  }
  return it->second.get();
}

void OkaruDashboardPanel::create() {
  const float scale = contentScale();
  auto root = ui::column({
      .out = &m_root,
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
      .padding = Style::spaceLg * scale,
  });
  root->addChild(ui::row({.out = &m_header, .align = FlexAlign::Center, .gap = Style::spaceSm * scale}));
  root->addChild(
      ui::row({
          .out = &m_toolbar,
          .align = FlexAlign::Center,
          .gap = Style::spaceXs * scale,
          .minHeight = Style::controlHeight * scale,
          .visible = false,
      })
  );
  // La cuadrícula va en un scroll que llena lo que deja la cabecera: con muchas tarjetas el panel llega al alto
  // de la pantalla y el resto se desplaza. Sin barra visible: su canal le quitaría ancho a la cuarta columna.
  auto scroll = ui::scrollView({
      .out = &m_scroll,
      .contentScale = scale,
      .scrollbarVisible = false,
      .viewportPaddingH = 0.0F,
      .viewportPaddingV = 0.0F,
      .participatesInLayout = false,
      .configure = [](ScrollView& view) {
        view.clearFill();
        view.clearBorder();
      },
  });
  m_body = scroll->content();
  m_body->setDirection(FlexDirection::Vertical);
  m_body->setAlign(FlexAlign::Stretch);
  m_body->setGap(Style::spaceSm * scale);
  root->addChild(std::move(scroll));
  root->addChild(ui::node({
      .out = &m_dragOverlay,
      .participatesInLayout = false,
      .configure = [](Node& overlay) {
        overlay.setHitTestVisible(false);
        overlay.setZIndex(std::numeric_limits<std::int32_t>::max());
      },
  }));
  if (m_drag == nullptr) {
    m_drag = std::make_unique<DragDropController>();
    m_drag->setDropCallback([this](const std::string& /*callback*/, const std::string& payload, const std::string& target) {
      moveCard(std::stoul(payload), std::stoul(target));
    });
  }
  m_drag->setScale(scale);
  m_drag->setOverlayRoot(m_dragOverlay);
  setRoot(std::move(root));
  m_dirty = true;
}

void OkaruDashboardPanel::onOpen(std::string_view context) {
  // "panel-toggle control-center edit" abre directo en modo edición.
  m_mode = context == "edit" ? Mode::Edit : Mode::View;
  // "panel-toggle control-center okaru-network" abre con ese detalle encima.
  m_detailPending = m_details.contains(std::string(context));
  m_pendingDetail = m_detailPending ? std::string(context) : std::string();
  m_confirmReset = false;
  m_selected.reset();
  // Un plugin con ajustes cambiados necesita un acceso directo nuevo (siembra su runtime al crearse).
  if (m_deps.services.config != nullptr && !(m_deps.services.config->config().plugins == m_lastPlugins)) {
    m_lastPlugins = m_deps.services.config->config().plugins;
    std::erase_if(m_shortcuts, [](const auto& entry) { return scripting::isValidPluginEntryId(entry.first); });
  }
  for (auto& [id, shortcut] : m_shortcuts) {
    shortcut->onPanelOpen();
  }
  // Reloj, sistema, tiempo de pantalla…: una actualización por segundo mientras está abierto.
  m_tick.startRepeating(std::chrono::seconds(1), [] {
    if (auto* manager = PanelManager::current(); manager != nullptr && manager->isOpenPanel(kPanelId)) {
      manager->refresh();
    }
  });
  m_dirty = true;
}

void OkaruDashboardPanel::onClose() {
  closeDetail();
  m_tick.stop();
  for (auto& [id, shortcut] : m_shortcuts) {
    shortcut->onPanelClose();
  }
  m_cards.clear();
  if (m_drag != nullptr) {
    m_drag->cancel();
    m_drag->setOverlayRoot(nullptr);
  }
  m_dragOverlay = nullptr;
  clearReleasedRoot();
  m_root = nullptr;
  m_header = nullptr;
  m_toolbar = nullptr;
  m_body = nullptr;
  m_scroll = nullptr;
}

void OkaruDashboardPanel::markDirty() {
  m_dirty = true;
  if (auto* manager = PanelManager::current(); manager != nullptr && manager->isOpenPanel(kPanelId)) {
    manager->refresh();
  }
}

float OkaruDashboardPanel::measureContentHeight(Renderer& renderer, float contentWidth) {
  if (m_root == nullptr) {
    return 0.0F;
  }
  if (m_dirty) {
    rebuild();
  }
  m_root->setSize(contentWidth, 0.0F);
  LayoutConstraints constraints;
  constraints.setExactWidth(contentWidth);
  // m_root solo mide la cabecera y la barra de edición (el scroll no participa); se suma la altura natural de la
  // cuadrícula.
  const float pad = Style::spaceLg * contentScale();
  LayoutConstraints bodyConstraints;
  bodyConstraints.setExactWidth(std::max(0.0F, contentWidth - pad * 2.0F));
  const float grid = m_root->measure(renderer, constraints).height + Style::spaceMd * contentScale()
      + m_body->measure(renderer, bodyConstraints).height;
  // Con un detalle abierto el panel crece lo necesario para que quepa encima.
  const Detail* detail = activeDetail();
  return detail != nullptr ? std::max(grid, scaled(detail->height)) : grid;
}

void OkaruDashboardPanel::doLayout(Renderer& renderer, float width, float height) {
  if (m_root == nullptr) {
    return;
  }
  m_root->setSize(width, height);
  m_root->layout(renderer);
  if (m_dragOverlay != nullptr) {
    m_dragOverlay->setPosition(0.0F, 0.0F);
    m_dragOverlay->setFrameSize(width, height);
  }
  if (m_scroll != nullptr && m_header != nullptr) {
    const float pad = Style::spaceLg * contentScale();
    const Flex* above = m_toolbar->visible() ? m_toolbar : m_header;
    const float top = above->y() + above->height() + Style::spaceMd * contentScale();
    m_scroll->setPosition(pad, top);
    m_scroll->setSize(std::max(0.0F, width - pad * 2.0F), std::max(0.0F, height - top - pad));
    m_scroll->layout(renderer);
  }
  Detail* detail = activeDetail();
  if (detail == nullptr || m_scrim == nullptr || m_detailCard == nullptr) {
    return;
  }
  m_scrim->setPosition(0.0F, 0.0F);
  m_scrim->setSize(width, height);
  m_scrim->layout(renderer);
  const float inset = Style::spaceSm * contentScale();
  m_detailCard->setPosition(inset, inset);
  m_detailCard->setSize(width - inset * 2.0F, height - inset * 2.0F);
  m_detailCard->layout(renderer);
  if (!m_detailCard->children().empty()) {
    Node* blocker = m_detailCard->children().front().get();
    blocker->setPosition(0.0F, 0.0F);
    blocker->setSize(m_detailCard->width(), m_detailCard->height());
  }
  if (m_detailBody != nullptr && m_detailContainer != nullptr) {
    m_detailContainer->setPosition(0.0F, 0.0F);
    m_detailContainer->setSize(m_detailBody->width(), m_detailBody->height());
    detail->tab->layout(renderer, m_detailBody->width(), m_detailBody->height());
  }
}

void OkaruDashboardPanel::doUpdate(Renderer& renderer) {
  if (m_detailPending) {
    m_detailPending = false;
    if (m_pendingDetail.empty()) {
      closeDetail();
    } else {
      applyDetail(m_pendingDetail);
    }
  }
  if (m_dirty) {
    rebuild();
  }
  for (DashboardCard* card : m_cards) {
    card->sync(renderer);
  }
  if (Detail* detail = activeDetail(); detail != nullptr) {
    detail->tab->update(renderer);
  }
}

void OkaruDashboardPanel::rebuild() {
  if (m_body == nullptr || m_header == nullptr) {
    return;
  }
  m_dirty = false;
  m_cards.clear();
  while (!m_body->children().empty()) {
    (void)m_body->removeChild(m_body->children().back().get());
  }
  rebuildHeader();
  rebuildToolbar();
  const float scale = contentScale();
  if (m_mode == Mode::Add) {
    buildAddList(scale);
  } else {
    buildGrid(scale);
  }
}

void OkaruDashboardPanel::rebuildHeader() {
  while (!m_header->children().empty()) {
    (void)m_header->removeChild(m_header->children().back().get());
  }
  const float scale = contentScale();
  m_header->addChild(
      ui::label({
          .text = tr(m_mode == Mode::View ? "title" : (m_mode == Mode::Add ? "add-title" : "editing")),
          .fontSize = Style::fontSizeTitle * scale,
          .fontWeight = FontWeight::Bold,
          .color = colorSpecFromRole(ColorRole::Primary),
          .flexGrow = 1.0F,
      })
  );
  const auto headerButton = [&](std::string glyph, std::string tooltip, std::function<void()> onClick) {
    auto button = ui::button({
        .glyph = std::move(glyph),
        .tooltip = std::move(tooltip),
        .onClick = std::move(onClick),
        .configure = [scale](Button& b) { panel_button_style::configureHeaderIconButton(b, scale); },
    });
    m_header->addChild(std::move(button));
  };
  if (m_mode == Mode::View) {
    headerButton("pencil", tr("edit"), [this] {
      m_mode = Mode::Edit;
      markDirty();
    });
    headerButton("settings", tr("settings"), [] { PanelManager::instance().openSettingsWindow(); });
    if (!openedFromBar()) {
      m_header->addChild(ui::button({
          .glyph = "x",
          .variant = ButtonVariant::Ghost,
          .tooltip = i18n::tr("common.actions.close"),
          .onClick = [] { PanelManager::instance().close(); },
      }));
    }
    return;
  }
  if (m_mode == Mode::Add) {
    m_header->addChild(smallButton(scale, tr("back"), "chevron-left", ButtonVariant::Ghost, [this] {
      m_mode = Mode::Edit;
      markDirty();
    }));
    return;
  }
  // Restablecer el diseño por defecto: doble confirmación.
  m_header->addChild(smallButton(
      scale, m_confirmReset ? tr("reset-confirm") : tr("reset"), "restore",
      m_confirmReset ? ButtonVariant::Destructive : ButtonVariant::Ghost,
      [this] {
        if (!m_confirmReset) {
          m_confirmReset = true;
          markDirty();
          return;
        }
        m_confirmReset = false;
        m_selected.reset();
        if (m_deps.services.config != nullptr) {
          (void)m_deps.services.config->clearOverride({"control_center", "cards"});
        }
        markDirty();
      }
  ));
  m_header->addChild(smallButton(scale, tr("done"), "check", ButtonVariant::Primary, [this] {
    m_mode = Mode::View;
    m_confirmReset = false;
    m_selected.reset();
    markDirty();
  }));
}

void OkaruDashboardPanel::buildGrid(float scale) {
  const auto cards = currentCards();
  const bool editing = m_mode == Mode::Edit;
  std::vector<CardSize> sizes;
  sizes.reserve(cards.size());
  for (const auto& card : cards) {
    sizes.push_back(normalizeSize(card.type, card.size));
  }
  const float gap = Style::spaceSm * scale;
  // El perfil es más alto; la fila toma la altura de su tarjeta más alta para quedar pareja.
  const auto heightFor = [&](std::size_t index) {
    if (editing) {
      return scaled(kEditHeight);
    }
    const bool tall = cards[index].type == "profile";
    return scaled(kCardHeight * (tall ? 1.5F : 1.0F));
  };
  const auto widthFor = [&](CardSize size) {
    const int columns = span(size);
    return cellWidth() * static_cast<float>(columns) + gap * static_cast<float>(columns - 1);
  };
  const auto fix = [&](Flex& node, CardSize size, float height) {
    const float w = widthFor(size);
    node.setMinWidth(w);
    node.setMaxWidth(w);
    node.setMinHeight(height);
    node.setMaxHeight(height);
  };

  if (cards.empty() && !editing) {
    m_body->addChild(control_center::makeEmptyState("layout-grid", tr("empty"), {}, scale));
  }

  for (const auto& row : packRows(sizes)) {
    float rowHeight = 0.0F;
    for (const std::size_t index : row) {
      rowHeight = std::max(rowHeight, heightFor(index));
    }
    auto line = ui::row({.align = FlexAlign::Start, .gap = gap});
    for (const std::size_t index : row) {
      std::unique_ptr<Flex> node;
      if (editing) {
        node = makeEditTile(index, sizes[index], scale);
      } else {
        auto card = createCard(
            cards[index].type, sizes[index], m_deps, scale, panelCardOpacity(), shortcutFor(cards[index].type)
        );
        if (card == nullptr) {
          continue; // tipo desconocido o acceso directo de un plugin que ya no está
        }
        m_cards.push_back(card.get());
        node = std::move(card);
      }
      fix(*node, sizes[index], rowHeight);
      line->addChild(std::move(node));
    }
    m_body->addChild(std::move(line));
  }
  if (editing) {
    m_body->addChild(
        ui::button({
            .text = tr("add-title"),
            .glyph = "plus",
            .variant = ButtonVariant::Outline,
            .minHeight = Style::controlHeightLg * scale,
            .onClick = [this] {
              m_mode = Mode::Add;
              markDirty();
            },
        })
    );
  }
}

// Ficha compacta: toda ella se arrastra y se pulsa para elegirla. Las acciones están en la barra de edición, así el
// nombre cabe entero y los botones no se repiten en cada tarjeta.
std::unique_ptr<Flex> OkaruDashboardPanel::makeEditTile(std::size_t index, CardSize size, float scale) {
  const auto cards = currentCards();
  const std::string type = cards[index].type;
  const CardKind* kind = findKind(type);
  const bool selected = m_selected == index;
  const bool small = size == CardSize::Small;
  Shortcut* shortcut = isShortcutType(type) ? shortcutFor(type) : nullptr;

  auto tile = std::make_unique<DragSource>(m_drag.get());
  tile->setDirection(small ? FlexDirection::Vertical : FlexDirection::Horizontal);
  tile->setAlign(FlexAlign::Center);
  tile->setJustify(small ? FlexJustify::Center : FlexJustify::Start);
  tile->setGap((small ? Style::spaceXs : Style::spaceSm) * scale);
  tile->setCardStyle(scale, panelCardOpacity(), true);
  tile->setPadding(Style::spaceSm * scale, (small ? Style::spaceXs : Style::spaceMd) * scale);
  if (selected) {
    tile->setFill(colorSpecFromRole(ColorRole::PrimaryContainer));
    tile->setBorder(colorSpecFromRole(ColorRole::Primary), Style::borderWidth);
  }
  tile->setDragType(std::string(kCardDragType));
  tile->setPayload(std::to_string(index));
  tile->setOnClick([this, index] {
    m_selected = m_selected == index ? std::nullopt : std::optional<std::size_t>(index);
    markDirty();
  });
  const auto content = colorSpecFromRole(selected ? ColorRole::OnPrimaryContainer : ColorRole::OnSurface);
  tile->addChild(
      ui::glyph({
          .glyph = shortcut != nullptr ? shortcut->displayIcon() : std::string(kind != nullptr ? kind->glyph : "help"),
          .glyphSize = Style::fontSizeTitle * scale,
          .color = selected ? content : colorSpecFromRole(ColorRole::Primary),
      })
  );
  tile->addChild(
      ui::label({
          .text = cardLabel(type, shortcut),
          .fontSize = (small ? Style::fontSizeCaption : Style::fontSizeBody) * scale,
          .fontWeight = FontWeight::Bold,
          .color = content,
          .maxLines = 1,
          .ellipsize = TextEllipsize::End,
          .flexGrow = small ? 0.0F : 1.0F,
      })
  );
  if (!small) {
    tile->addChild(
        ui::glyph({
            .glyph = "grip-vertical",
            .glyphSize = Style::fontSizeBody * scale,
            .color = selected ? content : colorSpecFromRole(ColorRole::OnSurfaceVariant),
        })
    );
  }
  tile->setFlexGrow(1.0F);

  // Soltar otra tarjeta encima la pone en este lugar.
  auto zone = std::make_unique<DropZone>(m_drag.get());
  zone->setDirection(FlexDirection::Vertical);
  zone->setAlign(FlexAlign::Stretch);
  zone->setAccepts({std::string(kCardDragType)});
  zone->setValue(std::to_string(index));
  zone->setOnDrop("move");
  zone->setZoneBorder(colorSpecFromRole(ColorRole::Primary), Style::emphasizedBorderWidth * scale);
  zone->addChild(std::move(tile));
  return zone;
}

void OkaruDashboardPanel::moveSelected(int delta) {
  const auto target = static_cast<std::ptrdiff_t>(m_selected.value_or(0)) + delta;
  if (m_selected.has_value() && target >= 0 && target < static_cast<std::ptrdiff_t>(currentCards().size())) {
    moveCard(*m_selected, static_cast<std::size_t>(target));
  }
}

void OkaruDashboardPanel::removeSelected() {
  auto cards = currentCards();
  if (!m_selected.has_value() || *m_selected >= cards.size()) {
    return;
  }
  cards.erase(cards.begin() + static_cast<std::ptrdiff_t>(*m_selected));
  m_selected.reset();
  save(std::move(cards));
}

// Barra de edición, fija bajo la cabecera: actúa sobre la tarjeta elegida.
void OkaruDashboardPanel::rebuildToolbar() {
  while (!m_toolbar->children().empty()) {
    (void)m_toolbar->removeChild(m_toolbar->children().back().get());
  }
  m_toolbar->setVisible(m_mode == Mode::Edit);
  if (m_mode != Mode::Edit) {
    return;
  }
  const float scale = contentScale();
  const auto cards = currentCards();
  if (!m_selected.has_value() || *m_selected >= cards.size()) {
    m_selected.reset();
    m_toolbar->addChild(
        ui::label({
            .text = tr("edit-hint"),
            .fontSize = Style::fontSizeCaption * scale,
            .color = colorSpecFromRole(ColorRole::OnSurfaceVariant),
            .maxLines = 2,
            .flexGrow = 1.0F,
        })
    );
    return;
  }
  const std::size_t index = *m_selected;
  const std::string& type = cards[index].type;
  const auto action = [&](std::string glyph, const std::string& tooltip, bool enabled, std::function<void()> onClick) {
    auto button = smallButton(scale, {}, std::move(glyph), ButtonVariant::Ghost, std::move(onClick));
    button->setTooltip(tooltip);
    button->setEnabled(enabled);
    m_toolbar->addChild(std::move(button));
  };
  action("chevron-left", tr("move-back"), index > 0, [this] { moveSelected(-1); });
  action("chevron-right", tr("move-forward"), index + 1 < cards.size(), [this] { moveSelected(1); });
  if (const CardKind* kind = findKind(type); kind != nullptr && kind->sizes.size() > 1) {
    std::vector<ui::SegmentedOption> options;
    for (const CardSize size : kind->sizes) {
      options.push_back({.label = tr("size-" + std::string(sizeName(size)))});
    }
    const auto current = std::ranges::find(kind->sizes, normalizeSize(type, cards[index].size));
    m_toolbar->addChild(
        ui::segmented({
            .options = std::move(options),
            .selectedIndex = static_cast<std::size_t>(current - kind->sizes.begin()),
            .fontSize = Style::fontSizeCaption,
            .scale = scale,
            .compact = true,
            .onChange = [this, index, sizes = kind->sizes](std::size_t choice) {
              auto list = currentCards();
              if (index < list.size() && choice < sizes.size()) {
                list[index].size = std::string(sizeName(sizes[choice]));
                save(std::move(list));
              }
            },
        })
    );
  }
  m_toolbar->addChild(ui::column({.flexGrow = 1.0F}));
  m_toolbar->addChild(smallButton(scale, tr("remove"), "trash", ButtonVariant::Ghost, [this] { removeSelected(); }));
}

void OkaruDashboardPanel::buildAddList(float scale) {
  const auto cards = currentCards();
  const auto present = [&cards](std::string_view type) {
    return std::ranges::any_of(cards, [type](const ControlCenterCardConfig& c) { return c.type == type; });
  };
  struct Entry {
    std::string type;
    std::string label;
    std::string glyph;
  };
  std::vector<Entry> entries;
  for (const auto& kind : builtinCardKinds()) {
    if (!present(kind.type)) {
      entries.push_back({std::string(kind.type), cardLabel(kind.type, nullptr), std::string(kind.glyph)});
    }
  }
  if (m_deps.services.config != nullptr) {
    for (auto& item : ShortcutRegistry::catalog()) {
      const std::string type = std::string(kShortcutPrefix) + item.type;
      if (present(type) || !ShortcutRegistry::isAvailable(item.type, m_deps.services.config->config())) {
        continue;
      }
      Shortcut* shortcut = shortcutFor(type);
      entries.push_back({
          type,
          item.literalLabel ? item.labelKey : i18n::tr(item.labelKey),
          shortcut != nullptr ? shortcut->displayIcon() : std::string("click"),
      });
    }
  }

  if (entries.empty()) {
    m_body->addChild(ui::label({
        .text = tr("all-added"),
        .fontSize = Style::fontSizeBody * scale,
        .color = colorSpecFromRole(ColorRole::OnSurfaceVariant),
    }));
    return;
  }
  // Dos columnas por grupo: hay tarjetas y accesos directos con el mismo nombre (Bluetooth, Micrófono…).
  const auto addGroup = [&](bool shortcuts, const std::string& title) {
    std::vector<const Entry*> group;
    for (const auto& entry : entries) {
      if (isShortcutType(entry.type) == shortcuts) {
        group.push_back(&entry);
      }
    }
    if (group.empty()) {
      return;
    }
    m_body->addChild(
        ui::label({
            .text = title,
            .fontSize = Style::fontSizeCaption * scale,
            .fontWeight = FontWeight::Bold,
            .color = colorSpecFromRole(ColorRole::OnSurfaceVariant),
        })
    );
    const float gap = Style::spaceSm * scale;
    const float width = cellWidth() * 2.0F + gap;
    Flex* line = nullptr;
    for (std::size_t i = 0; i < group.size(); ++i) {
      if (i % 2 == 0) {
        line = static_cast<Flex*>(m_body->addChild(ui::row({.gap = gap})));
      }
      line->addChild(
          ui::button({
              .text = group[i]->label,
              .glyph = group[i]->glyph,
              .fontSize = Style::fontSizeBody * scale,
              .glyphSize = Style::fontSizeTitle * scale,
              .contentAlign = ButtonContentAlign::Start,
              .minWidth = width,
              .minHeight = Style::controlHeightLg * scale,
              .maxWidth = width,
              .paddingH = Style::spaceMd * scale,
              .gap = Style::spaceMd * scale,
              .onClick = [this, type = group[i]->type] {
                auto next = currentCards();
                next.push_back({type, std::string(sizeName(defaultSize(type)))});
                m_mode = Mode::Edit;
                m_selected = next.size() - 1; // queda elegida, lista para moverla o cambiarle el tamaño
                save(std::move(next));
              },
          })
      );
    }
  };
  addGroup(false, tr("group-cards"));
  addGroup(true, tr("group-shortcuts"));
}
