#include "shell/settings/settings_sidebar.h"

#include "i18n/i18n.h"
#include "shell/settings/okaru_settings_categories.h"
#include "shell/settings/settings_registry.h"
#include "ui/builders.h"
#include "ui/controls/roving_list_nav.h"
#include "ui/palette.h"
#include "ui/style.h"
#include "util/string_utils.h"

#include <algorithm>
#include <functional>
#include <string_view>
#include <utility>
#include <vector>

namespace settings {

  namespace {

    constexpr float kSidebarWidth = 232.0F;
    constexpr float kRailWidth = 60.0F;
    constexpr float kSidebarPadding = 8.0F;
    constexpr float kSidebarGap = 2.0F;
    constexpr float kNavHeight = 36.0F;
    constexpr float kNavGlyphSize = 18.0F;

    // Módulo: marca de acento a la izquierda (solo el activo), icono y nombre. Su frase va en el tooltip y como
    // subtítulo de la página.
    void addModuleNav(
        RovingListNavHost& nav, std::string_view glyph, std::string title, std::string hint, float scale, bool rail,
        bool selected, std::function<void()> onClick
    ) {
      auto button = ui::button({
          .text = rail ? std::optional<std::string>{} : std::optional<std::string>{title},
          .glyph = std::string(glyph),
          .fontSize = Style::fontSizeBody * scale,
          .glyphSize = kNavGlyphSize * scale,
          .contentAlign = rail ? ButtonContentAlign::Center : ButtonContentAlign::Start,
          .variant = selected ? ButtonVariant::TabActive : ButtonVariant::Tab,
          .tooltip = rail ? title + " · " + hint : std::move(hint),
          .minHeight = kNavHeight * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = (rail ? Style::spaceXs : Style::spaceMd) * scale,
          .gap = Style::spaceMd * scale,
          .radius = Style::scaledRadiusMd(scale),
          .flexGrow = 1.0F,
          .onClick = onClick,
          .configure = [](Button& b) { b.setTabStop(false); },
      });
      nav.registerItem(button.get(), std::move(onClick));
      nav.addChild(
          ui::row(
              {.align = FlexAlign::Stretch},
              ui::box({
                  .fill = selected ? colorSpecFromRole(ColorRole::Primary) : clearColorSpec(),
                  .width = Style::accentMarkWidth * scale,
              }),
              std::move(button)
          )
      );
    }

  } // namespace

  float settingsSidebarWidth(bool rail, float scale) { return (rail ? kRailWidth : kSidebarWidth) * scale; }

  std::unique_ptr<Flex> buildSettingsSidebar(SettingsSidebarContext ctx) {

    auto* scroll = &ctx.contentScrollState;
    auto* selectedSection = &ctx.selectedSection;
    auto* selectedBarName = &ctx.selectedBarName;

    const auto clearTransientState = std::move(ctx.clearTransientState);
    const auto clearSearchQuery = std::move(ctx.clearSearchQuery);
    const auto requestRebuild = std::move(ctx.requestRebuild);
    const float scale = ctx.scale;
    const bool searchActive = ctx.globalSearchActive;
    const bool showActiveTab = !searchActive;

    const float sidebarWidth = settingsSidebarWidth(ctx.rail, scale);

    auto sidebarScroll = ui::scrollView({
        .state = &ctx.sidebarScrollState,
        .contentScale = scale,
        .scrollbarVisible = !ctx.rail,
        .viewportPaddingH = 0.0F,
        .viewportPaddingV = 0.0F,
        .fill = clearColorSpec(),
        .radius = Style::scaledRadiusXl(scale),
        .minWidth = sidebarWidth,
        .fillHeight = true,
        .width = sidebarWidth,
        .height = 0.0F,
        .configure = [](ScrollView& scrollView) {
          scrollView.clearBorder();
          scrollView.setFillViewport(true);
        },
    });

    auto sidebarNav = std::make_unique<RovingListNavHost>(RovingListNavController::Options{
        .axis = RovingListNavAxis::Vertical,
        .mode = RovingListNavMode::FollowFocus,
        .keepItemsInTabOrder = false,
        .scrollIntoView = std::move(ctx.scrollSidebarNodeIntoView),
        .syncIndexFromSelection = {},
    });
    sidebarNav->setTabFocusKey("settings.sidebar");
    sidebarNav->setGap(kSidebarGap * scale);
    sidebarNav->setPadding(kSidebarPadding * scale);
    sidebarNav->setFlexGrow(1.0F);
    RovingListNavHost* nav = sidebarNav.get();

    // OKARU: un botón por módulo y separadores entre bloques.
    // Las secciones de cada módulo se eligen con el selector horizontal de la página.
    int lastBlock = -1;
    for (const auto& group : groupSettingsModules(ctx.sections)) {
      const auto& module = *group.module;
      if (lastBlock >= 0 && module.block != lastBlock) {
        sidebarNav->addChild(ui::separator({.thickness = Style::hairlineWidth, .spacing = Style::spaceXs * scale}));
      }
      lastBlock = module.block;
      bool selected = false;
      for (const auto section : group.sections) {
        selected = selected || settingsSectionId(section) == *selectedSection;
      }
      selected = showActiveTab && selected;
      std::string target = lastModuleSection(module.key);
      const bool targetVisible =
          std::ranges::any_of(group.sections, [&](SettingsSection s) { return settingsSectionId(s) == target; });
      if (!targetVisible) {
        target = std::string(settingsSectionId(group.sections.front()));
      }
      const std::string barName = !ctx.availableBars.empty() ? ctx.availableBars.front() : std::string("default");
      const auto onClick = [selectedSection, selectedBarName, scroll, target, barName, searchActive,
                            clearTransientState, clearSearchQuery, requestRebuild] {
        if (searchActive || *selectedSection != target) {
          scroll->offset = 0.0F;
        }
        *selectedSection = target;
        if (target == "bar") {
          *selectedBarName = barName;
        }
        clearSearchQuery();
        clearTransientState();
        requestRebuild();
      };
      addModuleNav(
          *nav, module.glyph, i18n::tr(settingsModuleLabelKey(module)), i18n::tr(settingsModuleHintKey(module)), scale,
          ctx.rail, selected, onClick
      );
    }

    auto* sidebar = sidebarScroll->content();
    sidebar->setDirection(FlexDirection::Vertical);
    sidebar->setAlign(FlexAlign::Stretch);
    sidebar->addChild(std::move(sidebarNav));

    if (ctx.outNav != nullptr) {
      *ctx.outNav = nav;
    }

    return sidebarScroll;
  }

} // namespace settings
