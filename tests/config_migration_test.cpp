#include "config/config_migrations.h"
#include "core/toml.h"

#include <algorithm>
#include <cstdint>
#include <format>
#include <limits>
#include <print>
#include <string>
#include <string_view>

namespace {

  int g_failures = 0;
  int g_syntheticMigrationApplications = 0;

  void countSyntheticMigration(toml::table&, okaru::config::schema::Diagnostics&) {
    ++g_syntheticMigrationApplications;
  }

  void expect(bool condition, std::string_view message) {
    if (!condition) {
      std::println(stderr, "config_migration_test: FAIL: {}", message);
      ++g_failures;
    }
  }

  bool hasIssuePath(const okaru::config::LegacyConfigIssues& issues, std::string_view path) {
    return std::ranges::any_of(issues, [path](const auto& issue) { return issue.path == path; });
  }

  void checkNegativeRadiusMigration() {
    toml::table root = toml::parse(R"(
[bar.main]
radius = -12
radius_top_left = -20
radius_top_right = 8

[bar.main.monitor.dp1]
match = "DP-1"
radius = -16

[dock]
radius = -7
)");

    okaru::config::LegacyConfigIssues issues;
    okaru::config::normalizeLegacyConfig(root, issues);

    expect(root["bar"]["main"]["radius"].value<std::int64_t>() == 12, "base radius was not made positive");
    expect(
        root["bar"]["main"]["radius_top_left"].value<std::int64_t>() == 20, "per-corner radius was not made positive"
    );
    expect(root["bar"]["main"]["radius_top_right"].value<std::int64_t>() == 8, "positive radius was changed");
    expect(root["bar"]["main"]["concave_edge_corners"].value<bool>() == true, "base concave flag was not set");
    expect(
        root["bar"]["main"]["monitor"]["dp1"]["radius"].value<std::int64_t>() == 16, "monitor radius was not migrated"
    );
    expect(
        root["bar"]["main"]["monitor"]["dp1"]["concave_edge_corners"].value<bool>() == true,
        "monitor concave flag was not set"
    );
    expect(root["dock"]["radius"].value<std::int64_t>() == -7, "dock radius was incorrectly migrated");
    expect(issues.size() == 3, "expected one migration issue per negative radius");
    expect(hasIssuePath(issues, "bar.main.radius"), "base radius issue did not identify its source key");
    expect(hasIssuePath(issues, "bar.main.radius_top_left"), "corner radius issue did not identify its source key");
    expect(hasIssuePath(issues, "bar.main.monitor.dp1.radius"), "monitor radius issue did not identify its source key");

    okaru::config::LegacyConfigIssues secondPassIssues;
    okaru::config::normalizeLegacyConfig(root, secondPassIssues);
    expect(secondPassIssues.empty(), "normalization was not idempotent");
  }

  void checkExtremeNegativeRadius() {
    toml::table root;
    toml::table bar;
    bar.insert_or_assign("radius", std::numeric_limits<std::int64_t>::min());
    toml::table bars;
    bars.insert_or_assign("main", std::move(bar));
    root.insert_or_assign("bar", std::move(bars));

    okaru::config::LegacyConfigIssues issues;
    okaru::config::normalizeLegacyConfig(root, issues);
    expect(
        root["bar"]["main"]["radius"].value<std::int64_t>() == 500, "extreme negative radius did not normalize safely"
    );
  }

  void checkCustomScheduleMigration() {
    toml::table legacy = toml::parse(R"(
[location]
sunset = "20:30"
sunrise = "07:30"
)");
    okaru::config::LegacyConfigIssues issues;
    okaru::config::normalizeLegacyConfig(legacy, issues);
    expect(
        legacy["location"]["custom_schedule"].value<bool>() == true,
        "a times-only location did not opt into custom scheduling"
    );
    expect(issues.size() == 1, "times-only location did not report a legacy issue");
    expect(issues.front().path == "location.sunset", "custom schedule issue did not identify a source key");

    okaru::config::LegacyConfigIssues secondPassIssues;
    okaru::config::normalizeLegacyConfig(legacy, secondPassIssues);
    expect(secondPassIssues.empty(), "custom scheduling normalization was not idempotent");

    // Coordinates won under the old rules, so these configs must keep using them.
    for (const std::string_view source :
         {"auto_locate = true", "address = \"Toronto, ON\"", "latitude = 52.52\nlongitude = 13.405"}) {
      toml::table coords =
          toml::parse(std::format("[location]\nsunset = \"20:30\"\nsunrise = \"07:30\"\n{}\n", source));
      okaru::config::LegacyConfigIssues coordIssues;
      okaru::config::normalizeLegacyConfig(coords, coordIssues);
      expect(
          !coords["location"]["custom_schedule"].value<bool>().has_value(),
          "a location with coordinates was switched to custom scheduling"
      );
      expect(coordIssues.empty(), "a location with coordinates reported a legacy issue");
    }

    toml::table explicitOff = toml::parse(R"(
[location]
custom_schedule = false
sunset = "20:30"
sunrise = "07:30"
)");
    okaru::config::LegacyConfigIssues offIssues;
    okaru::config::normalizeLegacyConfig(explicitOff, offIssues);
    expect(
        explicitOff["location"]["custom_schedule"].value<bool>() == false,
        "an explicit custom_schedule = false was overwritten"
    );
  }

  void checkWidgetActionsMigration() {
    // The setting is now the built-in `middle` binding, so an enabled config just drops the key.
    toml::table enabled = toml::parse(R"(
[shell]
middle_click_opens_widget_settings = true
)");
    okaru::config::LegacyConfigIssues enabledIssues;
    okaru::config::normalizeLegacyConfig(enabled, enabledIssues);
    expect(
        !enabled["shell"]["middle_click_opens_widget_settings"].value<bool>().has_value(),
        "an enabled middle_click_opens_widget_settings was not dropped"
    );
    expect(enabled["bar"].as_table() == nullptr, "an enabled config gained a spurious bar actions table");
    expect(
        enabledIssues.size() == 1 && enabledIssues.front().path == "shell.middle_click_opens_widget_settings",
        "enabled widget action issue did not identify the removed source key"
    );

    // A disabled config has to keep behaving the same, which now means unbinding the gesture.
    toml::table disabled = toml::parse(R"(
[shell]
middle_click_opens_widget_settings = false

[bar.default]
position = "top"

[bar.secondary]
position = "bottom"
)");
    okaru::config::LegacyConfigIssues disabledIssues;
    okaru::config::normalizeLegacyConfig(disabled, disabledIssues);
    expect(
        !disabled["shell"]["middle_click_opens_widget_settings"].value<bool>().has_value(),
        "a disabled middle_click_opens_widget_settings was not dropped"
    );
    for (const std::string_view barName : {"default", "secondary"}) {
      expect(
          disabled["bar"][barName]["actions"]["middle"].value<std::string>() == std::optional<std::string>{"none"},
          "a disabled config did not unbind middle on every bar"
      );
    }
    expect(
        disabledIssues.size() == 1 && disabledIssues.front().path == "shell.middle_click_opens_widget_settings",
        "disabled widget action reported generated bar actions instead of the source key"
    );

    // With no [bar] table the built-in default bar is still in play, so it must be seeded.
    toml::table noBars = toml::parse(R"(
[shell]
middle_click_opens_widget_settings = false
)");
    okaru::config::LegacyConfigIssues noBarIssues;
    okaru::config::normalizeLegacyConfig(noBars, noBarIssues);
    expect(
        noBars["bar"]["default"]["actions"]["middle"].value<std::string>() == std::optional<std::string>{"none"},
        "a disabled config without a [bar] table did not seed the default bar"
    );

    // An existing explicit binding wins over the migration.
    toml::table explicitBinding = toml::parse(R"(
[shell]
middle_click_opens_widget_settings = false

[bar.default.actions]
middle = "media toggle"
)");
    okaru::config::LegacyConfigIssues explicitIssues;
    okaru::config::normalizeLegacyConfig(explicitBinding, explicitIssues);
    expect(
        explicitBinding["bar"]["default"]["actions"]["middle"].value<std::string>()
            == std::optional<std::string>{"media toggle"},
        "the migration overwrote an explicit middle binding"
    );

    okaru::config::LegacyConfigIssues secondPassIssues;
    okaru::config::normalizeLegacyConfig(disabled, secondPassIssues);
    expect(secondPassIssues.empty(), "widget action normalization was not idempotent");
  }

  void checkWidgetGestureSettingsMigration() {
    toml::table config = toml::parse(R"(
[widget.workspaces]
enable_scroll = false

[widget.taskbar]
enable_scroll = true

[widget.my_profile]
type = "power_profile"
enable_scroll = false

[widget.keyboard_layout]
cycle_command = "hyprctl switchxkblayout all next"

[widget.plugin_thing]
type = "someone/plugin:entry"
enable_scroll = false
)");
    okaru::config::LegacyConfigIssues issues;
    okaru::config::normalizeLegacyConfig(config, issues);

    // Disabled scroll becomes an explicit unbind on both scroll gestures.
    for (const std::string_view gesture : {"scroll_up", "scroll_down"}) {
      expect(
          config["widget"]["workspaces"]["actions"][gesture].value<std::string>() == std::optional<std::string>{"none"},
          "enable_scroll = false did not unbind a workspaces scroll gesture"
      );
    }
    expect(
        !config["widget"]["workspaces"]["enable_scroll"].value<bool>().has_value(),
        "enable_scroll was not dropped from workspaces"
    );

    // Enabled scroll is the default, so the key just goes away.
    expect(
        !config["widget"]["taskbar"]["enable_scroll"].value<bool>().has_value(),
        "enable_scroll = true was not dropped from taskbar"
    );
    expect(
        config["widget"]["taskbar"]["actions"].as_table() == nullptr,
        "enable_scroll = true seeded a spurious taskbar actions table"
    );

    // The type comes from `type` when the widget is named something else.
    expect(
        config["widget"]["my_profile"]["actions"]["scroll_up"].value<std::string>()
            == std::optional<std::string>{"none"},
        "a renamed power_profile widget was not migrated"
    );

    expect(
        config["widget"]["keyboard_layout"]["actions"]["left"].value<std::string>()
            == std::optional<std::string>{"exec hyprctl switchxkblayout all next"},
        "cycle_command did not become an exec binding"
    );
    expect(
        !config["widget"]["keyboard_layout"]["cycle_command"].value<std::string>().has_value(),
        "cycle_command was not dropped"
    );

    // Plugin widgets still gate their own onScroll handler, so the key survives for them.
    expect(
        config["widget"]["plugin_thing"]["enable_scroll"].value<bool>() == std::optional<bool>{false},
        "enable_scroll was dropped from a widget that still uses it"
    );

    okaru::config::LegacyConfigIssues secondPassIssues;
    okaru::config::normalizeLegacyConfig(config, secondPassIssues);
    expect(secondPassIssues.empty(), "widget gesture setting normalization was not idempotent");
  }

  void checkRemainingWidgetGesturesMigration() {
    toml::table config = toml::parse(R"(
[widget.media]
enable_scroll = false

[widget.volume]
scroll_step = 10

[widget.mic]
type = "volume"
device = "input"
scroll_step = 2

[widget.brightness]
enable_scroll = true
scroll_step = 5

[widget.screenshot]
primary_click = "fullscreen"

[widget.shot2]
type = "screenshot"
primary_click = "region"
)");
    okaru::config::LegacyConfigIssues issues;
    okaru::config::normalizeLegacyConfig(config, issues);

    for (const std::string_view gesture : {"scroll_up", "scroll_down"}) {
      expect(
          config["widget"]["media"]["actions"][gesture].value<std::string>() == std::optional<std::string>{"none"},
          "media enable_scroll = false did not unbind a scroll gesture"
      );
    }

    // A non-default step survives as the verb's argument, picking the verbs the device implies.
    expect(
        config["widget"]["volume"]["actions"]["scroll_up"].value<std::string>()
            == std::optional<std::string>{"volume-up 10%"},
        "volume scroll_step did not become a step argument"
    );
    expect(
        config["widget"]["mic"]["actions"]["scroll_down"].value<std::string>()
            == std::optional<std::string>{"mic-volume-down 2%"},
        "a microphone volume widget did not migrate to the mic verbs"
    );

    // The default step matches the verbs' own default, so it leaves nothing behind.
    expect(
        !config["widget"]["brightness"]["scroll_step"].value<std::int64_t>().has_value(),
        "a default scroll_step was not dropped"
    );
    expect(
        config["widget"]["brightness"]["actions"].as_table() == nullptr,
        "a default scroll_step seeded a spurious actions table"
    );

    expect(
        config["widget"]["screenshot"]["actions"]["left"].value<std::string>()
            == std::optional<std::string>{"screenshot-fullscreen"},
        "primary_click = fullscreen did not become a left binding"
    );
    // `region` is already the declared default, so it needs no binding.
    expect(
        config["widget"]["shot2"]["actions"].as_table() == nullptr, "primary_click = region wrote a redundant binding"
    );
    expect(
        !config["widget"]["screenshot"]["primary_click"].value<std::string>().has_value(),
        "primary_click was not dropped"
    );

    okaru::config::LegacyConfigIssues secondPassIssues;
    okaru::config::normalizeLegacyConfig(config, secondPassIssues);
    expect(secondPassIssues.empty(), "remaining widget gesture normalization was not idempotent");
  }

  void checkCustomButtonCommandsMigration() {
    toml::table config = toml::parse(R"(
[widget.custom_button]
command = "notify-send 'hello world'"
right_command = "playerctl next"
scroll_up_command = "brightnessctl set +5%"

[widget.dead_scroll]
type = "custom_button"
enable_scroll = false
scroll_up_command = "echo up"

[widget.explicit]
type = "custom_button"
command = "echo old"

[widget.explicit.actions]
left = "media toggle"
)");
    okaru::config::LegacyConfigIssues issues;
    okaru::config::normalizeLegacyConfig(config, issues);

    // Quoting survives verbatim: the widget ran these through the same call `exec` uses.
    expect(
        config["widget"]["custom_button"]["actions"]["left"].value<std::string>()
            == std::optional<std::string>{"exec notify-send 'hello world'"},
        "command did not become a left exec binding"
    );
    expect(
        config["widget"]["custom_button"]["actions"]["right"].value<std::string>()
            == std::optional<std::string>{"exec playerctl next"},
        "right_command did not become a right exec binding"
    );
    expect(
        config["widget"]["custom_button"]["actions"]["scroll_up"].value<std::string>()
            == std::optional<std::string>{"exec brightnessctl set +5%"},
        "scroll_up_command did not become a scroll_up exec binding"
    );
    for (const std::string_view key : {"command", "right_command", "scroll_up_command"}) {
      expect(
          !config["widget"]["custom_button"][key].value<std::string>().has_value(),
          "a custom_button command key was not dropped"
      );
    }

    // enable_scroll = false used to beat the scroll commands, and still does.
    expect(
        config["widget"]["dead_scroll"]["actions"]["scroll_up"].value<std::string>()
            == std::optional<std::string>{"none"},
        "a disabled scroll command was migrated as if it were live"
    );

    // An explicit binding always wins over a migrated key.
    expect(
        config["widget"]["explicit"]["actions"]["left"].value<std::string>()
            == std::optional<std::string>{"media toggle"},
        "the migration overwrote an explicit left binding"
    );

    okaru::config::LegacyConfigIssues secondPassIssues;
    okaru::config::normalizeLegacyConfig(config, secondPassIssues);
    expect(secondPassIssues.empty(), "custom_button command normalization was not idempotent");
  }

  void checkDeadZoneActionsMigration() {
    toml::table config = toml::parse(R"(
[bar.default.dead_zone]
command = "notify-send left"
right_command = "notify-send right"

[bar.default.monitor.DP-1.dead_zone]
scroll_up_command = "notify-send up"

[bar.other.dead_zone]
middle_command = ""
)");
    okaru::config::LegacyConfigIssues issues;
    okaru::config::normalizeLegacyConfig(config, issues);

    expect(
        config["bar"]["default"]["dead_zone"]["actions"]["left"].value<std::string>()
            == std::optional<std::string>{"exec notify-send left"},
        "a dead zone command did not become a left exec binding"
    );
    expect(
        config["bar"]["default"]["dead_zone"]["actions"]["right"].value<std::string>()
            == std::optional<std::string>{"exec notify-send right"},
        "a dead zone right_command did not migrate"
    );
    expect(
        !config["bar"]["default"]["dead_zone"]["command"].value<std::string>().has_value(),
        "the old dead zone key was not dropped"
    );

    // Monitor overrides carry their own dead zone table.
    expect(
        config["bar"]["default"]["monitor"]["DP-1"]["dead_zone"]["actions"]["scroll_up"].value<std::string>()
            == std::optional<std::string>{"exec notify-send up"},
        "a monitor override dead zone command did not migrate"
    );

    // An empty command bound nothing before and binds nothing now.
    expect(
        config["bar"]["other"]["dead_zone"]["actions"].as_table() == nullptr,
        "an empty dead zone command seeded a binding"
    );

    okaru::config::LegacyConfigIssues secondPassIssues;
    okaru::config::normalizeLegacyConfig(config, secondPassIssues);
    expect(secondPassIssues.empty(), "dead zone normalization was not idempotent");
  }

  void checkSysmonPresentationMigration() {
    toml::table config = toml::parse(R"(
[widget.gauge]
type = "sysmon"
display = "gauge"
show_label = false
show_icon = false
label_show_units = false
label_min_width = 42

[widget.text]
type = "sysmon"
display = "text"
show_label = false

[widget.none]
type = "sysmon"
display = "none"
show_label = true

[widget.sysmon]
display = "graph"

[widget.canonical]
type = "sysmon"
display = "text"
visualization = "graph"
show_label = true
show_value = false
show_icon = false
show_glyph = true

[widget.clock]
display = "text"
show_label = false
)");
    okaru::config::LegacyConfigIssues issues;
    okaru::config::normalizeLegacyConfig(config, issues);

    expect(
        config["widget"]["gauge"]["visualization"].value<std::string>() == std::optional<std::string>{"gauge"},
        "gauge display was not migrated"
    );
    expect(
        config["widget"]["gauge"]["show_value"].value<bool>() == std::optional<bool>{false},
        "gauge show_label was not migrated"
    );
    expect(
        config["widget"]["gauge"]["show_glyph"].value<bool>() == std::optional<bool>{false},
        "show_icon was not migrated"
    );
    expect(
        config["widget"]["gauge"]["label_show_units"].value<bool>() == std::optional<bool>{false}
            && config["widget"]["gauge"]["label_min_width"].value<std::int64_t>() == std::optional<std::int64_t>{42},
        "unchanged label detail settings were not preserved"
    );
    expect(
        config["widget"]["text"]["visualization"].value<std::string>() == std::optional<std::string>{"none"}
            && config["widget"]["text"]["show_value"].value<bool>() == std::optional<bool>{true},
        "text display did not preserve its always-visible value"
    );
    expect(
        config["widget"]["none"]["visualization"].value<std::string>() == std::optional<std::string>{"none"}
            && config["widget"]["none"]["show_value"].value<bool>() == std::optional<bool>{false},
        "none display did not preserve its hidden value"
    );
    expect(
        config["widget"]["sysmon"]["visualization"].value<std::string>() == std::optional<std::string>{"graph"}
            && config["widget"]["sysmon"]["show_value"].value<bool>() == std::optional<bool>{true},
        "implicit sysmon defaults were not preserved"
    );
    expect(
        config["widget"]["canonical"]["visualization"].value<std::string>() == std::optional<std::string>{"graph"}
            && config["widget"]["canonical"]["show_value"].value<bool>() == std::optional<bool>{false}
            && config["widget"]["canonical"]["show_glyph"].value<bool>() == std::optional<bool>{true},
        "legacy sysmon settings overwrote canonical settings"
    );
    expect(
        !config["widget"]["canonical"].as_table()->contains("display")
            && !config["widget"]["canonical"].as_table()->contains("show_label")
            && !config["widget"]["canonical"].as_table()->contains("show_icon"),
        "legacy sysmon keys were retained"
    );
    expect(
        config["widget"]["clock"]["display"].value<std::string>() == std::optional<std::string>{"text"},
        "another widget type was migrated as sysmon"
    );
    expect(issues.size() == 11, "expected one migration issue per legacy sysmon key");
    expect(hasIssuePath(issues, "widget.gauge.display"), "sysmon display issue did not identify its source key");
    expect(hasIssuePath(issues, "widget.gauge.show_label"), "sysmon label issue did not identify its source key");
    expect(hasIssuePath(issues, "widget.gauge.show_icon"), "sysmon glyph issue did not identify its source key");

    okaru::config::LegacyConfigIssues secondPassIssues;
    okaru::config::normalizeLegacyConfig(config, secondPassIssues);
    expect(secondPassIssues.empty(), "sysmon presentation normalization was not idempotent");
  }

  void checkWorkspacesDisplayMigration() {
    toml::table config = toml::parse(R"(
[widget.none]
type = "workspaces"
display = "none"
labels_only_when_occupied = true
max_label_chars = 8

[widget.named]
type = "workspaces"
display = "name"

[widget.numbered]
type = "workspaces"
display = "id"

[widget.canonical-labels]
type = "workspaces"
display = "none"
show_labels = true

[widget.canonical-source]
type = "workspaces"
display = "name"
label_source = "id"

[widget.lock_keys]
type = "lock_keys"
display = "short"

[widget.invalid]
type = "workspaces"
display = "icon"

# A bare [widget.workspaces] has no `type`; the widget name is the type.
[widget.workspaces]
display = "id"
)");
    okaru::config::LegacyConfigIssues issues;
    okaru::config::normalizeLegacyConfig(config, issues);

    expect(
        config["widget"]["none"]["show_labels"].value<bool>() == std::optional<bool>{false}
            && !config["widget"]["none"].as_table()->contains("display"),
        "none display was not migrated to show_labels"
    );
    expect(
        config["widget"]["none"]["labels_only_when_occupied"].value<bool>() == std::optional<bool>{true}
            && config["widget"]["none"]["max_label_chars"].value<std::int64_t>() == std::optional<std::int64_t>{8},
        "unchanged workspaces label settings were not preserved"
    );
    expect(
        config["widget"]["named"]["label_source"].value<std::string>() == std::optional<std::string>{"name"}
            && !config["widget"]["named"].as_table()->contains("display"),
        "name display was not migrated to label_source"
    );
    expect(
        config["widget"]["numbered"]["label_source"].value<std::string>() == std::optional<std::string>{"id"}
            && !config["widget"]["numbered"].as_table()->contains("display"),
        "id display was not migrated to label_source"
    );
    expect(
        config["widget"]["canonical-labels"]["show_labels"].value<bool>() == std::optional<bool>{true}
            && !config["widget"]["canonical-labels"].as_table()->contains("display"),
        "legacy workspaces display overwrote canonical show_labels"
    );
    expect(
        config["widget"]["canonical-source"]["label_source"].value<std::string>() == std::optional<std::string>{"id"}
            && !config["widget"]["canonical-source"].as_table()->contains("display"),
        "legacy workspaces display overwrote canonical label_source"
    );
    expect(
        config["widget"]["lock_keys"]["display"].value<std::string>() == std::optional<std::string>{"short"},
        "another widget type was migrated as workspaces"
    );
    expect(
        config["widget"]["invalid"]["display"].value<std::string>() == std::optional<std::string>{"icon"},
        "unknown workspaces display was migrated"
    );
    expect(
        config["widget"]["workspaces"]["label_source"].value<std::string>() == std::optional<std::string>{"id"}
            && !config["widget"]["workspaces"].as_table()->contains("display"),
        "untyped [widget.workspaces] was not migrated"
    );
    expect(issues.size() == 6, "expected one migration issue per workspaces widget");

    okaru::config::LegacyConfigIssues secondPassIssues;
    okaru::config::normalizeLegacyConfig(config, secondPassIssues);
    expect(secondPassIssues.empty(), "workspaces display normalization was not idempotent");
  }

  void checkKeyboardLayoutShowGlyphMigration() {
    toml::table config = toml::parse(R"(
[widget.keyboard_layout]
show_icon = false

[widget.named-layout]
type = "keyboard_layout"
show_icon = true
show_glyph = false

[widget.clock]
show_icon = false
)");
    okaru::config::LegacyConfigIssues issues;
    okaru::config::normalizeLegacyConfig(config, issues);

    expect(
        config["widget"]["keyboard_layout"]["show_glyph"].value<bool>() == std::optional<bool>{false}
            && !config["widget"]["keyboard_layout"].as_table()->contains("show_icon"),
        "implicit keyboard layout show_icon was not migrated"
    );
    expect(
        config["widget"]["named-layout"]["show_glyph"].value<bool>() == std::optional<bool>{false}
            && !config["widget"]["named-layout"].as_table()->contains("show_icon"),
        "legacy keyboard layout setting overwrote canonical show_glyph"
    );
    expect(
        config["widget"]["clock"]["show_icon"].value<bool>() == std::optional<bool>{false},
        "another widget type was migrated as keyboard layout"
    );
    expect(issues.size() == 2, "expected one migration issue per keyboard layout widget");

    okaru::config::LegacyConfigIssues secondPassIssues;
    okaru::config::normalizeLegacyConfig(config, secondPassIssues);
    expect(secondPassIssues.empty(), "keyboard layout show_glyph normalization was not idempotent");
  }

  void checkKeyboardLayoutCustomLabelsMigration() {
    toml::table config = toml::parse(R"toml(
[shell.keyboard_layout.custom_labels]
German = "Global"

[widget.keyboard_layout]

[widget.keyboard_layout.custom_labels]
"English (US)" = "US"
German = "Legacy"

[widget.named-layout]
type = "keyboard_layout"

[widget.named-layout.custom_labels]
French = "FR"

[widget.clock]
type = "clock"

[widget.clock.custom_labels]
German = "Clock"
)toml");
    okaru::config::LegacyConfigIssues issues;
    okaru::config::normalizeLegacyConfig(config, issues);

    expect(
        config["shell"]["keyboard_layout"]["custom_labels"]["English (US)"].value<std::string>()
                == std::optional<std::string>{"US"}
            && config["shell"]["keyboard_layout"]["custom_labels"]["German"].value<std::string>()
                == std::optional<std::string>{"Global"}
            && config["shell"]["keyboard_layout"]["custom_labels"]["French"].value<std::string>()
                == std::optional<std::string>{"FR"},
        "keyboard layout custom labels were not merged into shell configuration"
    );
    expect(
        !config["widget"]["keyboard_layout"].as_table()->contains("custom_labels")
            && !config["widget"]["named-layout"].as_table()->contains("custom_labels"),
        "legacy keyboard layout custom_labels were not removed"
    );
    expect(
        config["widget"]["clock"]["custom_labels"]["German"].value<std::string>()
            == std::optional<std::string>{"Clock"},
        "another widget type's custom_labels were migrated"
    );
    expect(issues.size() == 2, "expected one migration issue per keyboard layout widget");
    expect(
        std::ranges::any_of(issues, [](const auto& issue) { return issue.message.contains("conflicting canonical"); }),
        "conflicting canonical keyboard layout label was not reported"
    );

    okaru::config::LegacyConfigIssues secondPassIssues;
    okaru::config::normalizeLegacyConfig(config, secondPassIssues);
    expect(secondPassIssues.empty(), "keyboard layout custom_labels normalization was not idempotent");
  }

  void checkPluginAutoUpdateModeMigration() {
    for (const bool enabled : {true, false}) {
      toml::table config = toml::parse(std::format("[plugins]\nauto_update = {}", enabled));
      okaru::config::LegacyConfigIssues issues;
      okaru::config::normalizeLegacyConfig(config, issues);

      const std::string_view expected = enabled ? "all" : "none";
      expect(
          config["plugins"]["auto_update"].value<std::string_view>() == expected,
          "legacy plugin auto-update boolean was not converted to its matching scope"
      );
      expect(
          issues.size() == 1 && hasIssuePath(issues, "plugins.auto_update"),
          "plugin auto-update migration did not identify its source key"
      );
    }

    toml::table sidecar = toml::parse("config_version = 12\n[plugins]\nauto_update = false");
    okaru::config::schema::Diagnostics diagnostics;
    const int applied = okaru::config::applyPendingConfigMigrations(sidecar, 12, diagnostics);
    expect(applied == okaru::config::currentConfigVersion(), "plugin auto-update sidecar migration was not applied");
    expect(
        sidecar["plugins"]["auto_update"].value<std::string_view>() == std::optional<std::string_view>{"none"},
        "plugin auto-update sidecar migration did not preserve false as none"
    );
  }

  void checkCalendarEventFormatsMigration() {
    toml::table sidecar = toml::parse(R"(
config_version = 13
[control_center.calendar]
event_date_format = "%Y-%m-%d"
event_time_format = "%I:%M %p"
)");
    okaru::config::schema::Diagnostics diagnostics;
    const int applied = okaru::config::applyPendingConfigMigrations(sidecar, 13, diagnostics);
    expect(applied == okaru::config::currentConfigVersion(), "calendar event format migration was not applied");
    expect(
        sidecar["calendar"]["event_date_format"].value<std::string_view>()
            == std::optional<std::string_view>{"%Y-%m-%d"},
        "calendar event date format was not moved"
    );
    expect(
        sidecar["calendar"]["event_time_format"].value<std::string_view>()
            == std::optional<std::string_view>{"%I:%M %p"},
        "calendar event time format was not moved"
    );
    const auto* legacyCalendar = sidecar["control_center"]["calendar"].as_table();
    expect(
        legacyCalendar != nullptr
            && legacyCalendar->get("event_date_format") == nullptr
            && legacyCalendar->get("event_time_format") == nullptr,
        "legacy calendar event formats were not removed"
    );

    toml::table legacyConfig = toml::parse(R"(
[control_center.calendar]
event_date_format = "%d.%m.%Y"
event_time_format = "%H:%M"
)");
    okaru::config::LegacyConfigIssues issues;
    okaru::config::normalizeLegacyConfig(legacyConfig, issues);
    expect(
        legacyConfig["calendar"]["event_date_format"].value<std::string_view>()
            == std::optional<std::string_view>{"%d.%m.%Y"},
        "hand-written calendar event date format was not normalized"
    );
    expect(
        issues.size() == 2
            && hasIssuePath(issues, "control_center.calendar.event_date_format")
            && hasIssuePath(issues, "control_center.calendar.event_time_format"),
        "hand-written calendar event formats did not produce migration issues"
    );

    toml::table conflict = toml::parse(R"(
config_version = 13
[calendar]
event_date_format = "%d"
[control_center.calendar]
event_date_format = "%A"
event_time_format = "%H:%M"
)");
    okaru::config::schema::Diagnostics conflictDiagnostics;
    (void)okaru::config::applyPendingConfigMigrations(conflict, 13, conflictDiagnostics);
    expect(
        conflict["calendar"]["event_date_format"].value<std::string_view>() == std::optional<std::string_view>{"%d"},
        "calendar event format migration overwrote the canonical date format"
    );
    expect(
        conflict["calendar"]["event_time_format"].value<std::string_view>() == std::optional<std::string_view>{"%H:%M"},
        "calendar event format migration did not move a non-conflicting value"
    );
  }

  void checkDockMonitorAllowListMigration() {
    toml::table sidecar = toml::parse(R"(
config_version = 14
[dock]
enabled = true
monitors = ["DP-1", "Dell Inc."]
)");
    okaru::config::schema::Diagnostics diagnostics;
    const int applied = okaru::config::applyPendingConfigMigrations(sidecar, 14, diagnostics);
    expect(applied == okaru::config::currentConfigVersion(), "dock monitor allow-list migration was not applied");
    expect(sidecar["dock"]["monitors"].node() == nullptr, "legacy dock monitors key was not removed");
    expect(sidecar["dock"]["enabled"].value<bool>() == false, "migrated dock was not disabled globally");
    expect(
        sidecar["dock"]["monitor"]["DP-1"]["enabled"].value<bool>() == true,
        "connector selector was not converted to an enabled monitor override"
    );
    expect(
        sidecar["dock"]["monitor"]["Dell Inc."]["enabled"].value<bool>() == true,
        "description selector was not converted to an enabled monitor override"
    );

    toml::table legacyConfig = toml::parse(R"(
[dock]
enabled = true
monitors = ["eDP-1"]
)");
    okaru::config::LegacyConfigIssues issues;
    okaru::config::normalizeLegacyConfig(legacyConfig, issues);
    expect(
        legacyConfig["dock"]["enabled"].value<bool>() == false
            && legacyConfig["dock"]["monitor"]["eDP-1"]["enabled"].value<bool>() == true,
        "hand-written dock monitor allow-list was not normalized"
    );
    expect(
        issues.size() == 1 && hasIssuePath(issues, "dock.monitors"),
        "hand-written dock monitor allow-list did not produce a migration issue"
    );

    okaru::config::LegacyConfigIssues secondPassIssues;
    okaru::config::normalizeLegacyConfig(legacyConfig, secondPassIssues);
    expect(secondPassIssues.empty(), "dock monitor allow-list normalization was not idempotent");

    toml::table emptyList = toml::parse("[dock]\nenabled = true\nmonitors = []");
    okaru::config::LegacyConfigIssues emptyIssues;
    okaru::config::normalizeLegacyConfig(emptyList, emptyIssues);
    expect(emptyList["dock"]["enabled"].value<bool>() == true, "empty dock monitor list changed global enablement");
    expect(emptyList["dock"]["monitors"].node() == nullptr, "empty dock monitor list was not removed");
    expect(emptyList["dock"]["monitor"].node() == nullptr, "empty dock monitor list created overrides");

    toml::table disabled = toml::parse("[dock]\nenabled = false\nmonitors = [\"DP-1\"]");
    okaru::config::LegacyConfigIssues disabledIssues;
    okaru::config::normalizeLegacyConfig(disabled, disabledIssues);
    expect(disabled["dock"]["enabled"].value<bool>() == false, "disabled dock was enabled by migration");
    expect(disabled["dock"]["monitor"].node() == nullptr, "disabled dock gained enabled monitor overrides");
  }

  // OKARU: los accesos directos pasan a tarjetas detrás del diseño anterior y se borran las claves viejas.
  void checkControlCenterCardsMigration() {
    toml::table sidecar = toml::parse(R"(
config_version = 16
[control_center]
sidebar = "none"
hidden_tabs = ["media"]
[[control_center.shortcuts]]
type = "wifi"
[[control_center.shortcuts]]
type = "icefish/phone-connect:tile"
)");
    okaru::config::schema::Diagnostics diagnostics;
    const int applied = okaru::config::applyPendingConfigMigrations(sidecar, 16, diagnostics);
    expect(applied == okaru::config::currentConfigVersion(), "control center cards migration was not applied");
    const auto* cards = sidecar["control_center"]["cards"].as_array();
    expect(cards != nullptr && cards->size() == 5, "cards were not built from the shortcuts");
    expect(
        sidecar["control_center"]["cards"][0]["type"].value<std::string>() == std::optional<std::string>{"profile"}
            && sidecar["control_center"]["cards"][4]["type"].value<std::string>()
                == std::optional<std::string>{"phone"} // v19 lo renombra y v21 lo vuelve tarjeta nativa
            && sidecar["control_center"]["cards"][3]["size"].value<std::string>() == std::optional<std::string>{"small"},
        "card order or size is wrong"
    );
    expect(
        sidecar["control_center"]["shortcuts"].node() == nullptr && sidecar["control_center"]["sidebar"].node() == nullptr
            && sidecar["control_center"]["hidden_tabs"].node() == nullptr,
        "old control center keys were kept"
    );
  }

  void checkRemovedKeysMigration() {
    toml::table sidecar = toml::parse(R"(
config_version = 17
[shell]
telemetry_enabled = true
umbriel_audio_provider_enabled = true
lang = "es"
)");
    okaru::config::schema::Diagnostics diagnostics;
    const int applied = okaru::config::applyPendingConfigMigrations(sidecar, 17, diagnostics);
    expect(applied == okaru::config::currentConfigVersion(), "removed keys migration was not applied");
    expect(
        sidecar["shell"]["telemetry_enabled"].node() == nullptr
            && sidecar["shell"]["umbriel_audio_provider_enabled"].node() == nullptr
            && sidecar["shell"]["lang"].value<std::string>() == std::optional<std::string>{"es"},
        "removed keys were kept or other keys were lost"
    );
  }

  void checkPaletteRenameMigration() {
    toml::table sidecar = toml::parse(R"(
config_version = 19
[theme]
builtin = "Noctalia"
[[theme.favorites]]
builtin_palette = "Noctalia"
[[theme.favorites]]
builtin_palette = "Nord"
)");
    okaru::config::schema::Diagnostics diagnostics;
    const int applied = okaru::config::applyPendingConfigMigrations(sidecar, 19, diagnostics);
    expect(applied == okaru::config::currentConfigVersion(), "palette rename migration was not applied");
    const auto* favorites = sidecar["theme"]["favorites"].as_array();
    expect(
        sidecar["theme"]["builtin"].value<std::string>() == std::optional<std::string>{"OKARU"} && favorites != nullptr
            && favorites->size() == 2
            && (*favorites)[0].as_table()->get("builtin_palette")->value<std::string>() == std::optional<std::string>{"OKARU"}
            && (*favorites)[1].as_table()->get("community_palette")->value<std::string>() == std::optional<std::string>{"Nord"},
        "builtin palette Noctalia was not renamed to OKARU"
    );
  }

  void checkIntegratedModulesMigration() {
    toml::table sidecar = toml::parse(R"(
config_version = 18
[plugins]
enabled = ["icefish/phone-connect", "dotnetrob/cat", "vn1k/cursor", "mahmoudomiesh/network-monitor"]
[plugin_settings."jrohland/claudecode"]
x = 1
[plugin_settings."mahmoudomiesh/network-monitor"]
panel_placement = "floating"
[widget.cat]
type = "dotnetrob/cat:cat"
show_cpu_percent = true
[widget.indicator]
type = "mahmoudomiesh/network-monitor:indicator"
[widget.phone]
type = "icefish/phone-connect:bar"
[widget.clock.actions]
left = "panel-toggle jrohland/claudecode:popout"
[[control_center.cards]]
type = "shortcut:icefish/phone-connect:tile"
size = "small"
)");
    okaru::config::schema::Diagnostics diagnostics;
    const int applied = okaru::config::applyPendingConfigMigrations(sidecar, 18, diagnostics);
    expect(applied == okaru::config::currentConfigVersion(), "integrated modules migration was not applied");
    const auto* enabled = sidecar["plugins"]["enabled"].as_array();
    expect(
        enabled != nullptr && enabled->size() == 1
            && (*enabled)[0].value<std::string>() == std::optional<std::string>{"okaru/cursor"},
        "enabled ids were not renamed or native plugins were not removed"
    );
    expect(
        sidecar["widget"]["cat"]["type"].value<std::string>() == std::optional<std::string>{"cat"}
            && sidecar["widget"]["cat"]["show_cpu_percent"].value<bool>() == std::optional<bool>{true}
            && sidecar["widget"]["indicator"]["type"].value<std::string>() == std::optional<std::string>{"ports"}
            && sidecar["plugin_settings"]["mahmoudomiesh/network-monitor"].node() == nullptr,
        "native widgets were not migrated"
    );
    expect(
        sidecar["plugin_settings"]["okaru/claudecode"]["x"].value<int64_t>() == std::optional<int64_t>{1}
            && sidecar["plugin_settings"]["jrohland/claudecode"].node() == nullptr,
        "plugin_settings table was not renamed"
    );
    expect(
        sidecar["widget"]["phone"]["type"].value<std::string>() == std::optional<std::string>{"phone"}
            && sidecar["widget"]["clock"]["actions"]["left"].value<std::string>()
                == std::optional<std::string>{"panel-toggle okaru/claudecode:popout"}
            && sidecar["control_center"]["cards"][0]["type"].value<std::string>()
                == std::optional<std::string>{"phone"},
        "widget, action or card ids were not renamed"
    );
  }

  // OKARU: phone-connect (Luau) -> teléfono nativo, desde una config ya en v20.
  void checkNativePhoneMigration() {
    toml::table sidecar = toml::parse(R"(
config_version = 20
[plugins]
enabled = ["okaru/phone-connect", "okaru/cursor"]
[plugin_settings."okaru/phone-connect"]
details_placement = "floating"
[widget.bar]
type = "okaru/phone-connect:bar"
[widget.clock.actions]
left = "panel-toggle okaru/phone-connect:details_floating"
right = "panel-toggle okaru/phone-connect:details"
[[control_center.cards]]
type = "shortcut:okaru/phone-connect:tile"
size = "small"
)");
    okaru::config::schema::Diagnostics diagnostics;
    const int applied = okaru::config::applyPendingConfigMigrations(sidecar, 20, diagnostics);
    expect(applied == okaru::config::currentConfigVersion(), "native phone migration was not applied");
    const auto* enabled = sidecar["plugins"]["enabled"].as_array();
    expect(
        enabled != nullptr && enabled->size() == 1
            && sidecar["plugin_settings"]["okaru/phone-connect"].node() == nullptr,
        "phone-connect plugin was not removed"
    );
    expect(
        sidecar["widget"]["bar"]["type"].value<std::string>() == std::optional<std::string>{"phone"}
            && sidecar["widget"]["clock"]["actions"]["left"].value<std::string>()
                == std::optional<std::string>{"panel-toggle okaru-phone"}
            && sidecar["widget"]["clock"]["actions"]["right"].value<std::string>()
                == std::optional<std::string>{"panel-toggle okaru-phone"}
            && sidecar["control_center"]["cards"][0]["type"].value<std::string>() == std::optional<std::string>{"phone"},
        "phone widget, panels or card were not migrated"
    );
  }

  // OKARU: el bloqueo propio deja sin uso [lockscreen_widgets] y lockscreen.tint_intensity.
  void checkLockscreenCleanupMigration() {
    toml::table sidecar = toml::parse(R"(
config_version = 21
[lockscreen]
blur_intensity = 0.8
tint_intensity = 0.45
[lockscreen_widgets]
enabled = true
[lockscreen_widgets.widget."lockscreen-login-box@DP-1"]
type = "login_box"
)");
    okaru::config::schema::Diagnostics diagnostics;
    const int applied = okaru::config::applyPendingConfigMigrations(sidecar, 21, diagnostics);
    expect(applied == okaru::config::currentConfigVersion(), "lockscreen cleanup migration was not applied");
    expect(sidecar["lockscreen_widgets"].node() == nullptr, "lockscreen_widgets was not removed");
    expect(
        sidecar["lockscreen"]["tint_intensity"].node() == nullptr
            && sidecar["lockscreen"]["blur_intensity"].value<double>() == std::optional<double>{0.8},
        "lockscreen tint_intensity was not removed or blur_intensity was lost"
    );
  }

  // OKARU: la cuenta regresiva por acción del menú de sesión se reemplazó por mantener presionado.
  void checkSessionHoldMigration() {
    toml::table sidecar = toml::parse(R"(
config_version = 22
[[shell.session.actions]]
action = "shutdown"
countdown_seconds = 5.0
variant = "destructive"
)");
    okaru::config::schema::Diagnostics diagnostics;
    const int applied = okaru::config::applyPendingConfigMigrations(sidecar, 22, diagnostics);
    expect(applied == okaru::config::currentConfigVersion(), "session hold migration was not applied");
    const auto* row = sidecar["shell"]["session"]["actions"][0].as_table();
    expect(
        row != nullptr && !row->contains("countdown_seconds")
            && (*row)["variant"].value<std::string>() == std::optional<std::string>{"destructive"},
        "countdown_seconds was not removed or the row lost other keys"
    );
  }

  void checkRedundantOptionsMigration() {
    toml::table sidecar = toml::parse(R"(
config_version = 28
[shell]
show_close_buttons = false
settings_show_advanced = true
corner_radius_scale = 1.5
panel_anchor_bar = "default"
ui_scale = 1.1
[shell.session]
grid = true
grid_columns = 4
[shell.panel]
session_placement = "floating"
open_near_click_clipboard = true
floating_offset = 8
[widget.tray]
detached_panel = true
drawer = true
[bar.default]
panel_overlap = 2
thickness = 25
position = "left"
auto_hide = true
start = ["clock"]
[[bar.default.capsule_group]]
id = "g1"
padding = 12.0
accordion = true
[bar.default.monitor.dp1]
panel_overlap = -1
[plugin_settings."me/plugin"]
popout_placement = "floating"
popout_open_near_click = false
popout_position = "center"
label_placement = "left"
)");
    okaru::config::schema::Diagnostics diagnostics;
    const int applied = okaru::config::applyPendingConfigMigrations(sidecar, 28, diagnostics);
    expect(applied == okaru::config::currentConfigVersion(), "redundant options migration was not applied");
    const auto& shell = *sidecar["shell"].as_table();
    for (const char* key :
         {"show_close_buttons", "settings_show_advanced", "corner_radius_scale", "panel_anchor_bar"}) {
      expect(!shell.contains(key), "a fixed shell option was not removed");
    }
    expect(sidecar["shell"]["ui_scale"].value<double>() == 1.1, "other shell keys were lost");
    expect(!sidecar["shell"]["session"].as_table()->contains("grid"), "session grid was not removed");
    expect(sidecar["shell"]["session"]["grid_columns"].value<std::int64_t>() == 4, "grid_columns was lost");
    const auto& panel = *sidecar["shell"]["panel"].as_table();
    expect(
        !panel.contains("session_placement") && !panel.contains("open_near_click_clipboard"), "panel placement kept"
    );
    expect(panel["floating_offset"].value<std::int64_t>() == 8, "other panel keys were lost");
    const auto& tray = *sidecar["widget"]["tray"].as_table();
    expect(!tray.contains("detached_panel") && tray.contains("drawer"), "tray detached_panel not removed cleanly");
    const auto& bar = *sidecar["bar"]["default"].as_table();
    for (const char* key : {"panel_overlap", "thickness", "position", "monitor"}) {
      expect(!bar.contains(key), "a fixed bar option was not removed");
    }
    expect(bar["auto_hide"].value<bool>() == true && bar.contains("start"), "bar experience keys were lost");
    const auto& group = *bar["capsule_group"][0].as_table();
    expect(!group.contains("padding") && group["accordion"].value<bool>() == true, "capsule group look kept");
    const auto& plugin = *sidecar["plugin_settings"]["me/plugin"].as_table();
    expect(
        !plugin.contains("popout_placement") && !plugin.contains("popout_open_near_click"),
        "plugin panel placement kept"
    );
    expect(plugin.contains("popout_position") && plugin.contains("label_placement"), "other plugin settings were lost");
  }

  void checkNativeUpdatesMigration() {
    toml::table sidecar = toml::parse(R"(
config_version = 23
[plugins]
enabled = ["okaru/arch-updater", "okaru/cursor"]
[plugin_settings."okaru/arch-updater"]
flatpak_enabled = false
aur_helper = "custom"
ignore_packages = ["linux"]
check_arch_news = true
[widget.updates_bar]
type = "okaru/arch-updater:widget"
glyph = "package"
hide_on_empty = true
[widget.clock.actions]
left = "panel-toggle okaru/arch-updater:panel"
)");
    okaru::config::schema::Diagnostics diagnostics;
    const int applied = okaru::config::applyPendingConfigMigrations(sidecar, 23, diagnostics);
    expect(applied == okaru::config::currentConfigVersion(), "native updates migration was not applied");
    const auto* enabled = sidecar["plugins"]["enabled"].as_array();
    expect(enabled != nullptr && enabled->size() == 1, "okaru/arch-updater was not removed from enabled plugins");
    expect(!sidecar["plugin_settings"].as_table()->contains("okaru/arch-updater"), "plugin settings were not removed");
    expect(
        sidecar["updates"]["flatpak"].value<bool>() == std::optional<bool>{false}
            && sidecar["updates"]["aur_helper"].value<std::string>() == std::optional<std::string>{"auto"}
            && sidecar["updates"]["ignore"][0].value<std::string>() == std::optional<std::string>{"linux"}
            && !sidecar["updates"].as_table()->contains("check_arch_news"),
        "plugin settings were not moved to [updates]"
    );
    const auto* widget = sidecar["widget"]["updates_bar"].as_table();
    expect(
        widget != nullptr && (*widget)["type"].value<std::string>() == std::optional<std::string>{"updates"}
            && !widget->contains("glyph") && (*widget)["hide_when_empty"].value<bool>() == std::optional<bool>{true},
        "the bar widget was not replaced by the native one"
    );
    expect(
        sidecar["widget"]["clock"]["actions"]["left"].value<std::string>()
            == std::optional<std::string>{"panel-toggle okaru-updates"},
        "panel references were not replaced"
    );
  }

  void checkStorePalettesMigration() {
    toml::table sidecar = toml::parse(R"(
config_version = 25
[theme]
source = "builtin"
builtin = "Tokyo-Night"
[[theme.favorites]]
palette_source = "builtin"
builtin_palette = "Catppuccin"
[[theme.favorites]]
palette_source = "builtin"
builtin_palette = "OKARU"
[[theme.favorites]]
palette_source = "wallpaper"
builtin_palette = "Nord"
community_palette = "Dracula"
)");
    okaru::config::schema::Diagnostics diagnostics;
    const int applied = okaru::config::applyPendingConfigMigrations(sidecar, 25, diagnostics);
    expect(applied == okaru::config::currentConfigVersion(), "store palettes migration was not applied");
    const auto str = [](const toml::node* n) { return n != nullptr ? n->value<std::string>() : std::nullopt; };
    const auto* fav = sidecar["theme"]["favorites"].as_array();
    const auto* f0 = (*fav)[0].as_table();
    const auto* f1 = (*fav)[1].as_table();
    const auto* f2 = (*fav)[2].as_table();
    expect(sidecar["theme"]["source"].value<std::string>() == std::optional<std::string>{"community"}
               && sidecar["theme"]["community_palette"].value<std::string>() == std::optional<std::string>{"Tokyo Night"}
               && sidecar["theme"]["builtin"].node() == nullptr,
           "theme builtin palette was not moved to the store");
    expect(str(f0->get("palette_source")) == std::optional<std::string>{"community"}
               && str(f0->get("community_palette")) == std::optional<std::string>{"Catppuccin"}
               && f0->get("builtin_palette") == nullptr,
           "favorite builtin palette was not moved to the store");
    expect(str(f1->get("builtin_palette")) == std::optional<std::string>{"OKARU"}
               && str(f1->get("palette_source")) == std::optional<std::string>{"builtin"},
           "OKARU favorite must stay builtin");
    expect(str(f2->get("palette_source")) == std::optional<std::string>{"wallpaper"}
               && str(f2->get("community_palette")) == std::optional<std::string>{"Dracula"}
               && f2->get("builtin_palette") == nullptr,
           "a non-builtin favorite must keep its community palette");
  }

  void checkNativeVpnMigration() {
    toml::table sidecar = toml::parse(R"(
config_version = 24
[plugins]
enabled = ["okaru/claudecode", "okaru/vpn-manager", "okaru/cursor"]
[plugin_settings."okaru/vpn-manager"]
panel_placement = "floating"
auto_connect_enabled = true
notify_on_autoswitch = false
[widget.bar]
type = "okaru/vpn-manager:bar"
[bar.main]
end = ["tray", "bar", "control-center"]
[control_center]
cards = [{type = "shortcut:okaru/vpn-manager:toggle", size = "small"}]
)");
    okaru::config::schema::Diagnostics diagnostics;
    const int applied = okaru::config::applyPendingConfigMigrations(sidecar, 24, diagnostics);
    expect(applied == okaru::config::currentConfigVersion(), "native vpn migration was not applied");
    const auto* enabled = sidecar["plugins"]["enabled"].as_array();
    expect(enabled != nullptr && enabled->size() == 2, "okaru/vpn-manager was not removed from enabled plugins");
    expect(!sidecar["plugin_settings"].as_table()->contains("okaru/vpn-manager"), "vpn plugin settings were not removed");
    expect(
        sidecar["vpn"]["auto_connect"].value<bool>() == std::optional<bool>{true}
            && sidecar["vpn"]["notify"].value<bool>() == std::optional<bool>{false}
            && !sidecar["vpn"].as_table()->contains("panel_placement"),
        "vpn plugin settings were not moved to [vpn]"
    );
    expect(sidecar["widget"]["bar"]["type"].value<std::string>() == std::optional<std::string>{"vpn"},
           "the vpn bar widget was not replaced by the native one");
    expect(sidecar["control_center"]["cards"][0]["type"].value<std::string>() == std::optional<std::string>{"shortcut:vpn"},
           "the vpn shortcut was not replaced by the native one");
  }

  void checkPaletteRoleNamesMigration() {
    toml::table sidecar = toml::parse(R"(
config_version = 15
[[session.actions]]
variant = "outline"
[desktop_widgets.widget.login]
settings = { background_color = "surface_variant", track_color = "on_surface_variant", border_color = " Outline " }
[theme.templates.custom_colors]
accent = "outline"
)");
    okaru::config::schema::Diagnostics diagnostics;
    const int applied = okaru::config::applyPendingConfigMigrations(sidecar, 15, diagnostics);
    expect(applied == okaru::config::currentConfigVersion(), "palette role migration was not applied");
    expect(
        sidecar["desktop_widgets"]["widget"]["login"]["settings"]["border_color"].value<std::string>()
            == std::optional<std::string>{"outline_variant"},
        "outline was not renamed with the role token normalization"
    );
    expect(
        sidecar["session"]["actions"][0]["variant"].value<std::string>() == std::optional<std::string>{"outline"},
        "button variant outline was treated as a color"
    );
    expect(
        sidecar["desktop_widgets"]["widget"]["login"]["settings"]["background_color"].value<std::string>()
                == std::optional<std::string>{"surface_container"}
            && sidecar["desktop_widgets"]["widget"]["login"]["settings"]["track_color"].value<std::string>()
                == std::optional<std::string>{"on_surface_variant"},
        "nested widget colors were not migrated precisely"
    );
    expect(
        sidecar["theme"]["templates"]["custom_colors"]["accent"].value<std::string>()
            == std::optional<std::string>{"outline"},
        "template token under theme was rewritten"
    );

    toml::table legacyConfig = toml::parse("[bar.main]\ncapsule_fill = \"surface_variant\"\n");
    okaru::config::LegacyConfigIssues issues;
    okaru::config::normalizeLegacyConfig(legacyConfig, issues);
    expect(
        issues.size() == 1 && hasIssuePath(issues, "bar.main.capsule_fill"),
        "hand-written palette role did not produce a migration issue"
    );
    okaru::config::LegacyConfigIssues secondPassIssues;
    okaru::config::normalizeLegacyConfig(legacyConfig, secondPassIssues);
    expect(secondPassIssues.empty(), "palette role normalization was not idempotent");
  }

  void checkVersionGating() {
    // Migration 2 turns on custom_schedule for a bare sunset/sunrise pair.
    toml::table legacy = toml::parse(R"(
[location]
sunset = "19:00"
sunrise = "07:00"
)");
    okaru::config::schema::Diagnostics diag;
    const auto stored = okaru::config::storedConfigVersion(legacy, diag);
    expect(stored == 0, "missing config_version was not treated as legacy version 0");
    const int applied = okaru::config::applyPendingConfigMigrations(legacy, stored.value_or(0), diag);
    expect(applied == okaru::config::currentConfigVersion(), "pending migration did not reach current version");
    expect(legacy["location"]["custom_schedule"].value<bool>() == true, "sidecar migration did not run");

    toml::table current = toml::parse(R"(
config_version = 2
[location]
sunset = "19:00"
sunrise = "07:00"
)");
    okaru::config::schema::Diagnostics currentDiag;
    const auto currentStored = okaru::config::storedConfigVersion(current, currentDiag);
    expect(currentStored == 2, "current config_version was not read");
    (void)okaru::config::applyPendingConfigMigrations(current, currentStored.value_or(0), currentDiag);
    expect(
        !current["location"].as_table()->contains("custom_schedule"), "current sidecar replayed a historical migration"
    );

    toml::table invalid = toml::parse("config_version = \"one\"");
    okaru::config::schema::Diagnostics invalidDiag;
    expect(
        !okaru::config::storedConfigVersion(invalid, invalidDiag).has_value(), "invalid config_version was accepted"
    );
    expect(invalidDiag.hasErrors(), "invalid config_version did not produce an error");
    expect(invalidDiag.hasFatalErrors(), "invalid config_version was not document-fatal");

    toml::table future = toml::parse("config_version = 999");
    okaru::config::schema::Diagnostics futureDiag;
    expect(
        !okaru::config::storedConfigVersion(future, futureDiag).has_value(), "future config_version was accepted"
    );
    expect(futureDiag.hasErrors(), "future config_version did not produce an error");
    expect(futureDiag.hasFatalErrors(), "future config_version was not document-fatal");

    okaru::config::schema::Diagnostics baseline;
    baseline.componentError("widget.clock.timezone", "widget.clock", "unknown timezone", "clock.timezone.unknown");
    okaru::config::schema::Diagnostics candidate = baseline;
    candidate.error("accessibility.ui_scale", "expected a number", "config.type.number");
    const auto introduced = candidate.introducedErrorsComparedTo(baseline);
    expect(introduced.entries.size() == 1, "diagnostic comparison did not isolate the new error");
    expect(
        introduced.entries.front().path == "accessibility.ui_scale", "diagnostic comparison returned the wrong error"
    );
  }

  void checkReminderFingerprint() {
    const okaru::config::LegacyConfigIssues first = {{1, "bar.main", "message"}};
    const okaru::config::LegacyConfigIssues reordered = {
        {1, "bar.second", "message"},
        {1, "bar.main", "different display message"},
    };
    const okaru::config::LegacyConfigIssues sameReordered = {
        {1, "bar.main", "message"},
        {1, "bar.second", "message"},
    };

    const std::string firstFingerprint = okaru::config::legacyConfigIssueFingerprint(first);
    const std::string expandedFingerprint = okaru::config::legacyConfigIssueFingerprint(reordered);
    expect(
        expandedFingerprint == okaru::config::legacyConfigIssueFingerprint(sameReordered),
        "fingerprint depends on issue ordering or display message"
    );
    expect(
        okaru::config::legacyConfigFingerprintHasNewIssues(expandedFingerprint, firstFingerprint),
        "new issue was not detected"
    );
    expect(
        !okaru::config::legacyConfigFingerprintHasNewIssues(firstFingerprint, expandedFingerprint),
        "removing an issue was treated as introducing one"
    );

    constexpr std::int64_t kStart = 1'000'000;
    expect(
        !okaru::config::legacyConfigReminderIntervalElapsed(
            kStart + okaru::config::kLegacyConfigReminderIntervalSeconds - 1, kStart
        ),
        "reminder became due before three days"
    );
    expect(
        okaru::config::legacyConfigReminderIntervalElapsed(
            kStart + okaru::config::kLegacyConfigReminderIntervalSeconds, kStart
        ),
        "reminder was not due at three days"
    );
    expect(
        okaru::config::legacyConfigReminderIntervalElapsed(kStart - 1, kStart),
        "backward clock change did not make the reminder due"
    );
  }

  void checkRegistryOrdering() {
    int expectedVersion = 1;
    for (const auto& migration : okaru::config::configMigrations()) {
      expect(migration.toVersion == expectedVersion, "migration registry has a gap or is out of order");
      expect(!migration.summary.empty(), "migration registry entry has no summary");
      expect(migration.apply != nullptr, "migration registry entry has no apply function");
      ++expectedVersion;
    }
    expect(
        expectedVersion - 1 == okaru::config::currentConfigVersion(),
        "current config version does not match the registry"
    );
  }

  void checkLargeCurrentRegistrySkipsBodies() {
    std::vector<okaru::config::ConfigMigration> migrations;
    migrations.reserve(100);
    for (int version = 1; version <= 100; ++version) {
      migrations.push_back({
          .toVersion = version,
          .summary = "synthetic migration",
          .apply = countSyntheticMigration,
      });
    }

    toml::table root;
    okaru::config::schema::Diagnostics diag;
    g_syntheticMigrationApplications = 0;
    const int current = okaru::config::applyPendingConfigMigrations(root, 100, diag, migrations);
    expect(current == 100, "synthetic current version changed");
    expect(g_syntheticMigrationApplications == 0, "current sidecar executed historical migration bodies");

    const int upgraded = okaru::config::applyPendingConfigMigrations(root, 99, diag, migrations);
    expect(upgraded == 100, "synthetic upgrade did not reach the current version");
    expect(g_syntheticMigrationApplications == 1, "synthetic upgrade did not execute exactly one pending body");
  }

} // namespace

int main() {
  checkNegativeRadiusMigration();
  checkExtremeNegativeRadius();
  checkCustomScheduleMigration();
  checkWidgetActionsMigration();
  checkWidgetGestureSettingsMigration();
  checkRemainingWidgetGesturesMigration();
  checkCustomButtonCommandsMigration();
  checkDeadZoneActionsMigration();
  checkCalendarEventFormatsMigration();
  checkDockMonitorAllowListMigration();
  checkSysmonPresentationMigration();
  checkKeyboardLayoutShowGlyphMigration();
  checkKeyboardLayoutCustomLabelsMigration();
  checkWorkspacesDisplayMigration();
  checkPaletteRoleNamesMigration();
  checkControlCenterCardsMigration();
  checkRemovedKeysMigration();
  checkIntegratedModulesMigration();
  checkNativePhoneMigration();
  checkLockscreenCleanupMigration();
  checkSessionHoldMigration();
  checkRedundantOptionsMigration();
  checkNativeUpdatesMigration();
  checkNativeVpnMigration();
  checkStorePalettesMigration();
  checkPaletteRenameMigration();
  checkPluginAutoUpdateModeMigration();
  checkVersionGating();
  checkReminderFingerprint();
  checkRegistryOrdering();
  checkLargeCurrentRegistrySkipsBodies();

  if (g_failures == 0) {
    std::println("config_migration_test: all checks passed");
  }
  return g_failures == 0 ? 0 : 1;
}
