#include "shell/settings/settings_content_common.h"

#include "config/config_service.h"
#include "config/config_types.h"
#include "i18n/i18n.h"
#include "render/scene/rect_node.h"
#include "shell/settings/settings_content.h"
#include "ui/builders.h"
#include "ui/controls/scroll_view.h"
#include "ui/palette.h"
#include "ui/style.h"
#include "util/string_utils.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <unordered_set>
#include <utility>

namespace settings {

  namespace {
    // Filas de un grupo: una línea fina entre cada dos filas visibles. Las líneas se colocan al maquetar, así una
    // fila que se oculta (filtros) se lleva la suya. Los recuadros con relleno propio no llevan línea.
    class SettingsRows final : public Flex {
    public:
      Node* addChild(std::unique_ptr<Node> child) override {
        auto* row = dynamic_cast<Flex*>(child.get());
        Node* raw = Flex::addChild(std::move(child));
        if (row != nullptr && row->paddingLeft() <= 0.0F) {
          auto line = std::make_unique<RectNode>();
          line->setParticipatesInLayout(false);
          line->setHitTestVisible(false);
          m_lines.emplace_back(raw, static_cast<RectNode*>(Flex::addChild(std::move(line))));
        }
        return raw;
      }

      std::unique_ptr<Node> removeChild(Node* child) override {
        const auto it = std::ranges::find(m_lines, child, &std::pair<Node*, RectNode*>::first);
        if (it != m_lines.end()) {
          RectNode* line = it->second;
          m_lines.erase(it);
          (void)Flex::removeChild(line);
        }
        return Flex::removeChild(child);
      }

    protected:
      void doLayout(Renderer& renderer) override {
        Flex::doLayout(renderer);
        placeLines();
      }
      void doArrange(Renderer& renderer, const LayoutRect& rect) override {
        Flex::doArrange(renderer, rect);
        placeLines();
      }

    private:
      void placeLines() {
        const Color color = colorForRole(ColorRole::OutlineVariant);
        bool first = true;
        for (const auto& [row, line] : m_lines) {
          const bool shown = row->visible() && row->participatesInLayout();
          line->setStyle(RoundedRectStyle{.fill = color, .border = color});
          line->setPosition(0.0F, std::round(row->y() - gap() * 0.5F));
          line->setFrameSize(shown && !first ? width() : 0.0F, Style::hairlineWidth);
          first = first && !shown;
        }
      }

      std::vector<std::pair<Node*, RectNode*>> m_lines;
    };
  } // namespace

  bool settingEntryHasEffectiveOverride(const SettingEntry& entry, const ConfigService& configService) {
    if (configService.hasEffectiveOverride(entry.path)) {
      return true;
    }
    if (const auto* range = std::get_if<RangeSliderSetting>(&entry.control)) {
      return configService.hasEffectiveOverride(range->highPath);
    }
    if (const auto* select = std::get_if<SelectSetting>(&entry.control)) {
      return !select->linkedPath.empty() && configService.hasEffectiveOverride(select->linkedPath);
    }
    return false;
  }

  std::unique_ptr<Label>
  makeLabel(std::string_view text, float fontSize, const ColorSpec& color, FontWeight fontWeight) {
    return ui::label({
        .text = std::string(text),
        .fontSize = fontSize,
        .fontWeight = fontWeight,
        .color = color,
    });
  }

  std::unique_ptr<Flex> makeGroupTitle(std::string_view title, float scale) {
    return ui::row(
        {.align = FlexAlign::Center, .gap = Style::spaceSm * scale},
        ui::box({
            .fill = colorSpecFromRole(ColorRole::Primary),
            .width = Style::accentMarkWidth * scale,
            .height = Style::fontSizeTitle * scale,
        }),
        makeLabel(title, Style::fontSizeTitle * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold)
    );
  }

  Flex* addSettingsCard(Flex& parent, std::string_view title, float scale) {
    auto rows = std::make_unique<SettingsRows>();
    rows->setDirection(FlexDirection::Vertical);
    rows->setAlign(FlexAlign::Stretch);
    rows->setGap(Style::spaceLg * scale);
    Flex* rowsRaw = rows.get();
    parent.addChild(
        ui::column(
            {
                .align = FlexAlign::Stretch,
                .gap = Style::spaceMd * scale,
                .configure = [scale](
                                 Flex& group
                             ) { group.setPadding(Style::spaceMd * scale, 0.0F, Style::spaceLg * scale, 0.0F); },
            },
            makeGroupTitle(title, scale), ui::separator({.thickness = Style::hairlineWidth}), std::move(rows)
        )
    );
    return rowsRaw;
  }

  std::unique_ptr<Flex> makePageHeading(std::string_view title, std::string_view hint, float scale) {
    auto heading = ui::column(
        {.align = FlexAlign::Start, .gap = Style::spaceXs * scale},
        makeLabel(title, Style::fontSizeDisplay * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold)
    );
    if (!hint.empty()) {
      heading->addChild(makeLabel(hint, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)));
    }
    return heading;
  }

  void updateSettingsStatusBanner(Flex& banner, Label& message, std::string_view text, bool error) {
    message.setText(text);
    message.setColor(colorSpecFromRole(error ? ColorRole::Error : ColorRole::Secondary));
    banner.setFill(colorSpecFromRole(error ? ColorRole::Error : ColorRole::Secondary, 0.14F));
    banner.setBorder(colorSpecFromRole(error ? ColorRole::Error : ColorRole::Secondary, 0.45F), Style::borderWidth);
    banner.setVisible(!text.empty());
  }

  std::unique_ptr<Flex> makeSettingsStatusBanner(SettingsStatusBannerProps props) {
    const float scale = props.scale;
    const bool error = props.error;
    auto banner = ui::row({
        .out = props.out,
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
        .visible = !props.message.empty(),
        .configure = [scale, error](Flex& row) {
          row.setPadding(Style::spaceXs * scale, Style::spaceSm * scale);
          row.setRadius(Style::scaledRadiusMd(scale));
          row.setFill(colorSpecFromRole(error ? ColorRole::Error : ColorRole::Secondary, 0.14F));
          row.setBorder(colorSpecFromRole(error ? ColorRole::Error : ColorRole::Secondary, 0.45F), Style::borderWidth);
        },
    });
    auto message = ui::label({
        .out = props.messageOut,
        .text = std::move(props.message),
        .fontSize = Style::fontSizeCaption * scale,
        .fontWeight = FontWeight::Bold,
        .color = colorSpecFromRole(error ? ColorRole::Error : ColorRole::Secondary),
        .maxLines = props.scrollable ? 0 : 3,
        .flexGrow = props.scrollable ? 0.0F : 1.0F,
    });
    if (props.scrollable) {
      auto messageColumn = ui::column({
          .align = FlexAlign::Stretch,
          .maxHeight = 160.0F * scale,
          .flexGrow = 1.0F,
      });
      auto messageScroll = ui::scrollView({
          .contentScale = scale,
          .scrollbarVisible = true,
          .viewportPaddingH = 0.0F,
          .viewportPaddingV = 0.0F,
          .flexGrow = 1.0F,
          .configure = [](ScrollView& scroll) {
            scroll.clearFill();
            scroll.clearBorder();
            scroll.content()->setAlign(FlexAlign::Stretch);
          },
      });
      messageScroll->content()->addChild(std::move(message));
      messageColumn->addChild(std::move(messageScroll));
      banner->addChild(std::move(messageColumn));
    } else {
      banner->addChild(std::move(message));
    }
    if (props.onDismiss) {
      banner->addChild(
          ui::button({
              .glyph = "close",
              .glyphSize = Style::fontSizeCaption * scale,
              .variant = ButtonVariant::Ghost,
              .minWidth = Style::controlHeightSm * scale,
              .minHeight = Style::controlHeightSm * scale,
              .padding = Style::spaceXs * scale,
              .radius = Style::scaledRadiusSm(scale),
              .onClick = std::move(props.onDismiss),
          })
      );
    }
    return banner;
  }

  bool settingsSectionNeedsOfflineModeNotice(SettingsSection section) {
    switch (section) {
    case SettingsSection::Appearance:
    case SettingsSection::Templates:
    case SettingsSection::Launcher:
    case SettingsSection::Security:
    case SettingsSection::Location:
    case SettingsSection::Calendar:
      return true;
    case SettingsSection::Services:
    case SettingsSection::Wallpaper:
    case SettingsSection::Desktop:
    case SettingsSection::Dock:
    case SettingsSection::Panels:
    case SettingsSection::Notifications:
    case SettingsSection::Osd:
    case SettingsSection::Screenshot:
    case SettingsSection::Shell:
    case SettingsSection::Keybinds:
    case SettingsSection::System:
    case SettingsSection::Power:
    case SettingsSection::Hooks:
    case SettingsSection::Niri:
    case SettingsSection::Bar:
    case SettingsSection::Plugins:
    case SettingsSection::Displays:
    case SettingsSection::WindowLayout:
    case SettingsSection::WindowDecoration:
    case SettingsSection::WindowAnimations:
    case SettingsSection::WindowRules:
    case SettingsSection::InputDevices:
    case SettingsSection::InputBinds:
    case SettingsSection::HyprPlugins:
    case SettingsSection::SystemStartup:
    case SettingsSection::SystemEnvironment:
    case SettingsSection::HyprDiagnostics:
    case SettingsSection::HyprWorkspaces:
    case SettingsSection::Home:
    case SettingsSection::SoundDevices:
    case SettingsSection::Sound:
    case SettingsSection::AppsDefaults:
    case SettingsSection::AppsFileTypes:
    case SettingsSection::AppsInstalled:
      return false;
    }
    return false;
  }

  std::string offlineModeNoticeMessage(SettingsSection section) {
    switch (section) {
    case SettingsSection::Appearance:
      return i18n::tr("settings.window.offline-mode-notice.appearance");
    case SettingsSection::Templates:
      return i18n::tr("settings.window.offline-mode-notice.templates");
    case SettingsSection::Launcher:
      return i18n::tr("settings.window.offline-mode-notice.launcher");
    case SettingsSection::Security:
      return i18n::tr("settings.window.offline-mode-notice.security");
    case SettingsSection::Calendar:
      return i18n::tr("settings.window.offline-mode-notice.calendar");
    case SettingsSection::Location:
      return i18n::tr("settings.window.offline-mode-notice.location");
    case SettingsSection::Services:
    case SettingsSection::Wallpaper:
    case SettingsSection::Desktop:
    case SettingsSection::Dock:
    case SettingsSection::Panels:
    case SettingsSection::Notifications:
    case SettingsSection::Osd:
    case SettingsSection::Screenshot:
    case SettingsSection::Shell:
    case SettingsSection::Keybinds:
    case SettingsSection::System:
    case SettingsSection::Power:
    case SettingsSection::Hooks:
    case SettingsSection::Niri:
    case SettingsSection::Bar:
    case SettingsSection::Plugins:
    case SettingsSection::Displays:
    case SettingsSection::WindowLayout:
    case SettingsSection::WindowDecoration:
    case SettingsSection::WindowAnimations:
    case SettingsSection::WindowRules:
    case SettingsSection::InputDevices:
    case SettingsSection::InputBinds:
    case SettingsSection::HyprPlugins:
    case SettingsSection::SystemStartup:
    case SettingsSection::SystemEnvironment:
    case SettingsSection::HyprDiagnostics:
    case SettingsSection::HyprWorkspaces:
    case SettingsSection::Home:
    case SettingsSection::SoundDevices:
    case SettingsSection::Sound:
    case SettingsSection::AppsDefaults:
    case SettingsSection::AppsFileTypes:
    case SettingsSection::AppsInstalled:
      return {};
    }
    return {};
  }

  std::unique_ptr<Flex> makeOfflineModeNotice(float scale, std::string message, bool showDisableHint) {
    if (showDisableHint) {
      message += ' ';
      message += i18n::tr("settings.window.offline-mode-notice.disable-hint");
    }
    auto panel = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceXs * scale,
        .padding = Style::spaceSm * scale,
        .configure = [scale](Flex& column) {
          column.setRadius(Style::scaledRadiusMd(scale));
          column.setFill(colorSpecFromRole(ColorRole::ErrorContainer));
          column.setBorder(colorSpecFromRole(ColorRole::Error), Style::borderWidth);
        },
    });
    panel->addChild(
        ui::label({
            .text = i18n::tr("settings.window.offline-mode-notice.title"),
            .fontSize = Style::fontSizeBody * scale,
            .fontWeight = FontWeight::Bold,
            .color = colorSpecFromRole(ColorRole::OnErrorContainer),
        })
    );
    panel->addChild(
        ui::label({
            .text = std::move(message),
            .fontSize = Style::fontSizeCaption * scale,
            .color = colorSpecFromRole(ColorRole::OnErrorContainer),
            .maxLines = 4,
        })
    );
    return panel;
  }

  std::unique_ptr<Label> makeSettingSubtitleLabel(std::string_view text, float scale) {
    return ui::label({
        .text = std::string(text),
        .fontSize = Style::fontSizeCaption * scale,
        .color = colorSpecFromRole(ColorRole::OnSurfaceVariant),
        .maxLines = kSettingDescriptionMaxLines,
    });
  }

  std::optional<std::size_t> optionIndex(const std::vector<SelectOption>& options, std::string_view value) {
    for (std::size_t i = 0; i < options.size(); ++i) {
      if (options[i].value == value) {
        return i;
      }
    }
    return std::nullopt;
  }

  std::string optionLabel(const std::vector<SelectOption>& options, std::string_view value) {
    for (const auto& opt : options) {
      if (opt.value == value) {
        return opt.label;
      }
    }
    return std::string(value);
  }

  std::vector<std::string> optionLabels(const std::vector<SelectOption>& options) {
    std::vector<std::string> labels;
    labels.reserve(options.size());
    for (const auto& opt : options) {
      labels.push_back(opt.label);
    }
    return labels;
  }

  std::vector<ColorSwatchPreview> optionSwatchPreviews(const std::vector<SelectOption>& options) {
    std::vector<ColorSwatchPreview> previews;
    previews.reserve(options.size());
    for (const auto& opt : options) {
      previews.push_back(opt.preview);
    }
    return previews;
  }

  bool isBlankInput(std::string_view text) { return StringUtils::trim(text).empty(); }

  std::string formatSliderValue(double value, bool integerValue) {
    if (integerValue) {
      return std::format("{}", static_cast<int>(std::llround(value)));
    }
    return StringUtils::formatFixedDotDecimal(value, 2);
  }

  std::optional<double> parseDoubleInput(std::string_view text) { return StringUtils::parseDotDecimal<double>(text); }

  std::vector<SelectOption> sessionActionKindOptions() {
    return {
        {"lock", i18n::tr("session.actions.lock"), {}},
        {"logout", i18n::tr("session.actions.logout"), {}},
        {"suspend", i18n::tr("session.actions.suspend"), {}},
        {"lock_and_suspend", i18n::tr("session.actions.lock-and-suspend"), {}},
        {"reboot", i18n::tr("session.actions.reboot"), {}},
        {"reboot_uefi", i18n::tr("session.actions.reboot-uefi"), {}},
        {"shutdown", i18n::tr("session.actions.shutdown"), {}},
        {"command", i18n::tr("session.actions.custom"), {}},
    };
  }

  std::string
  sessionActionRowSummary(const std::vector<SelectOption>& kindOptions, const SessionPanelActionConfig& row) {
    if (row.label.has_value() && !row.label->empty()) {
      return *row.label;
    }
    return optionLabel(kindOptions, row.action);
  }

  std::string sessionActionDisplayTitle(const SessionPanelActionConfig& row) {
    return sessionActionRowSummary(sessionActionKindOptions(), row);
  }

  std::string sanitizedIdleBehaviorName(std::string_view text) {
    std::string out = StringUtils::trim(text);
    for (char& ch : out) {
      if (ch == '.' || ch == '[' || ch == ']') {
        ch = '-';
      }
    }
    return out;
  }

  std::string uniqueIdleBehaviorName(
      std::string base, const std::vector<IdleBehaviorConfig>& rows, std::optional<std::size_t> ignoreIndex
  ) {
    base = sanitizedIdleBehaviorName(base);
    if (base.empty()) {
      base = "idle-behavior";
    }

    std::unordered_set<std::string> names;
    for (std::size_t i = 0; i < rows.size(); ++i) {
      if (ignoreIndex.has_value() && i == *ignoreIndex) {
        continue;
      }
      if (!rows[i].name.empty()) {
        names.insert(rows[i].name);
      }
    }

    if (!names.contains(base)) {
      return base;
    }
    for (int suffix = 2; suffix < 10000; ++suffix) {
      std::string candidate = std::format("{}-{}", base, suffix);
      if (!names.contains(candidate)) {
        return candidate;
      }
    }
    return base;
  }

  void normalizeIdleBehaviorNames(std::vector<IdleBehaviorConfig>& rows) {
    std::vector<IdleBehaviorConfig> normalized;
    normalized.reserve(rows.size());
    for (auto& row : rows) {
      row.name = uniqueIdleBehaviorName(row.name, normalized);
      normalized.push_back(row);
    }
    rows = std::move(normalized);
  }

  std::string idleBehaviorRowSummary(const IdleBehaviorConfig& row) {
    IdleBehaviorConfig norm = row;
    normalizeIdleBehaviorAction(norm);

    const auto displayName = [&] -> std::string {
      if (norm.action == "lock") {
        return i18n::tr("settings.idle.behavior.kind.lock");
      }
      if (norm.action == "screen_off") {
        return i18n::tr("settings.idle.behavior.kind.screen-off");
      }
      if (norm.action == "suspend") {
        return i18n::tr("settings.idle.behavior.kind.suspend");
      }
      if (norm.action == "lock_and_suspend") {
        return i18n::tr("settings.idle.behavior.kind.lock-and-suspend");
      }
      if (row.name.empty()) {
        return i18n::tr("settings.idle.behavior.unnamed");
      }
      return row.name;
    };

    const std::string name = displayName();
    if (name.empty()) {
      return i18n::tr("settings.idle.behavior.unnamed");
    }
    if (row.timeoutSeconds <= 0) {
      return i18n::tr("settings.idle.behavior.summary-disabled-timeout", "name", name);
    }
    return i18n::tr(
        "settings.idle.behavior.summary", "name", name, "seconds", StringUtils::formatDotDecimal(row.timeoutSeconds)
    );
  }

  std::string notificationFilterRowSummary(const NotificationFilterConfig& filter) {
    if (!filter.enabled) {
      if (!filter.match.empty()) {
        return i18n::tr("settings.notifications.filter.summary-disabled", "match", filter.match);
      }
      return i18n::tr("settings.notifications.filter.unnamed");
    }

    const std::string matchLabel =
        filter.match.empty() ? i18n::tr("settings.notifications.filter.unnamed") : filter.match;
    std::vector<std::string> parts;
    if (filter.showToast) {
      parts.emplace_back(i18n::tr("settings.notifications.filter.flag.toast"));
    }
    if (filter.saveHistory) {
      parts.emplace_back(i18n::tr("settings.notifications.filter.flag.history"));
    }
    if (filter.playSound) {
      parts.emplace_back(i18n::tr("settings.notifications.filter.flag.sound"));
    }
    if (filter.bypassDnd) {
      parts.emplace_back(i18n::tr("settings.notifications.filter.flag.dnd-bypass"));
    }
    if (filter.allowPermanent) {
      parts.emplace_back(i18n::tr("settings.notifications.filter.flag.permanent"));
    }
    if (!filter.allowedUrgencies.empty()) {
      std::vector<std::string> urgencyLabels;
      urgencyLabels.reserve(filter.allowedUrgencies.size());
      for (const auto& urgency : filter.allowedUrgencies) {
        urgencyLabels.emplace_back(i18n::tr("settings.options.notification-urgency." + urgency));
      }
      parts.emplace_back(StringUtils::join(urgencyLabels, ", "));
    }
    if (parts.empty()) {
      return i18n::tr("settings.notifications.filter.summary-blocked", "match", matchLabel);
    }
    return i18n::tr(
        "settings.notifications.filter.summary", "match", matchLabel, "flags", StringUtils::join(parts, ", ")
    );
  }

} // namespace settings
