// Round-trip + golden tests for the declarative config schema.
//
// The schema is now the single source for both serialize (config_export::serialize →
// writeTable) and parse (parseConfigTable → readInto), so there is no legacy code
// to compare against. What still earns its keep:
//   - read inverse: readInto(writeTable(x)) == x for every section: the schema's
//                    read and write are mutual inverses (catches a field whose read
//                    key != write key, or a lossy codec).
//   - bar golden: config_export::serialize(probe)["bar"] stays identical to a captured
//                    reference.
//   - clamp goldens: pin parse-time range behavior.

#include "config/config_export.h"
#include "config/config_types.h"
#include "config/schema/config_schema.h"
#include "config/schema/config_sections.h"
#include "config/schema/engine.h"
#include "config/schema/ranges.h"
#include "core/input/key_chord.h"
#include "core/toml.h"
#include "scripting/plugin_id.h"

#include <algorithm>
#include <optional>
#include <print>
#include <set>
#include <sstream>
#include <string>

using namespace okaru::config::schema;

namespace {

  int g_failures = 0;

  void fail(const std::string& message) {
    std::println(stderr, "config_schema_roundtrip: FAIL: {}", message);
    ++g_failures;
  }

  // Mirror of ConfigService::formatToml so serialized output matches exactly.
  std::string formatToml(const toml::table& table) {
    std::ostringstream out;
    out << toml::toml_formatter{
        table, toml::toml_formatter::default_flags & ~toml::format_flags::allow_literal_strings
    };
    return out.str();
  }

  void checkPluginSourceNameValidation() {
    const std::string valid[] = {"official", "my-repo", "team.plugins", "repo_2", "A1"};
    for (const auto& name : valid) {
      if (!isValidPluginSourceName(name)) {
        fail("plugins: rejected valid source name " + name);
      }
    }

    const std::string invalid[] = {"", ".", "..", "../repo", "repo/name", "repo name", "-repo", "_repo"};
    for (const auto& name : invalid) {
      if (isValidPluginSourceName(name)) {
        fail("plugins: accepted invalid source name " + name);
      }
    }

    const toml::table root = toml::parse(R"(
enabled = ["me/hello", "../bad", "missing-slash", "me/foo/bar"]

[[source]]
name = "good-repo"
kind = "git"
location = "https://example.invalid/good"

[[source]]
name = "../bad"
kind = "git"
location = "https://example.invalid/bad"
)");

    PluginsConfig plugins;
    Diagnostics diag;
    readInto(root, plugins, pluginsSchema(), "plugins", diag);
    if (plugins.sources.size() != 1 || plugins.sources[0].name != "good-repo") {
      fail("plugins: schema did not keep only valid source names");
    }
    if (plugins.enabled.size() != 1 || plugins.enabled[0] != "me/hello") {
      fail("plugins: schema did not keep only valid enabled plugin ids");
    }
    bool sawWarning = false;
    bool sawEnabledWarning = false;
    for (const auto& entry : diag.entries) {
      if (entry.severity == Diagnostics::Severity::Warning && entry.path == "plugins.source.name") {
        sawWarning = true;
      }
      if (entry.severity == Diagnostics::Severity::Warning && entry.path == "plugins.enabled") {
        sawEnabledWarning = true;
      }
    }
    if (!sawWarning) {
      fail("plugins: schema did not warn for invalid source name");
    }
    if (!sawEnabledWarning) {
      fail("plugins: schema did not warn for invalid enabled plugin id");
    }
  }

  void checkIdleActionResolution() {
    const IdleBehaviorConfig screenOff{
        .name = "screen-off",
        .enabled = true,
        .timeoutSeconds = 60,
        .action = "screen_off",
        .command = {},
        .resumeCommand = "notify-send resumed",
    };
    const ResolvedIdleBehavior resolvedScreenOff = resolveIdleBehaviorActions(screenOff);
    if (resolvedScreenOff.idleAction.kind != IdleActionKind::ScreenOff) {
      fail("idle: screen_off did not resolve to native screen-off");
    }
    if (resolvedScreenOff.resumeAction.kind != IdleActionKind::ScreenOn) {
      fail("idle: screen_off did not retain native screen-on with a custom resume command");
    }
    if (resolvedScreenOff.resumeCommand != screenOff.resumeCommand) {
      fail("idle: screen_off did not retain its additional resume command");
    }

    const IdleBehaviorConfig custom{
        .name = "custom",
        .enabled = true,
        .timeoutSeconds = 60,
        .action = "command",
        .command = "notify-send idle",
        .resumeCommand = "notify-send resumed",
    };
    const ResolvedIdleBehavior resolvedCustom = resolveIdleBehaviorActions(custom);
    if (resolvedCustom.idleAction.kind != IdleActionKind::Command
        || resolvedCustom.idleAction.command != custom.command) {
      fail("idle: custom command did not resolve to its configured idle command");
    }
    if (resolvedCustom.resumeAction.kind != IdleActionKind::None) {
      fail("idle: custom command gained an implicit native resume action");
    }
    if (resolvedCustom.resumeCommand != custom.resumeCommand) {
      fail("idle: custom command did not retain its configured resume command");
    }
  }

  void checkPluginIdValidation() {
    const std::string valid[] = {"okaru/screen_recorder", "me/hello", "Team/repo_2", "a/b.c-d"};
    for (const auto& id : valid) {
      if (!scripting::isValidPluginId(id)) {
        fail("plugins: rejected valid plugin id " + id);
      }
      if (!scripting::pluginSubdirFromId(id).has_value()) {
        fail("plugins: did not derive subdir for valid plugin id " + id);
      }
    }

    const std::string invalid[] = {"",           "hello",  "me/",       "/hello", "me/foo/bar", "me/../hello",
                                   "me/foo bar", "../foo", "me/.hidden"};
    for (const auto& id : invalid) {
      if (scripting::isValidPluginId(id)) {
        fail("plugins: accepted invalid plugin id " + id);
      }
      if (scripting::pluginSubdirFromId(id).has_value()) {
        fail("plugins: derived subdir for invalid plugin id " + id);
      }
    }

    // Canonical entry ids gate host construction and state-store scoping, so the
    // shapes that must not slip through are the near-misses: no colon, extra colons,
    // and an empty or malformed entry segment.
    const std::string validEntries[] = {
        "okaru/screen_recorder:widget", "me/hello:a", "Team/repo_2:entry-1", "a/b.c-d:e.f"
    };
    for (const auto& id : validEntries) {
      if (!scripting::isValidPluginEntryId(id)) {
        fail("plugins: rejected valid entry id " + id);
      }
    }

    const std::string invalidEntries[] = {
        "",          "me/hello",   "me/hello:",   ":widget",          "me/hello:a:b",
        "mehello:a", "me/hello:.", "me/hello:..", "me/hello:wid get", "me/foo/bar:a",
    };
    for (const auto& id : invalidEntries) {
      if (scripting::isValidPluginEntryId(id)) {
        fail("plugins: accepted invalid entry id " + id);
      }
    }
  }

  // A bar with every user-settable field changed from its default (OKARU: lanes and
  // experience only; the look is fixed and not part of the schema).
  BarConfig makeProbeBar() {
    BarConfig bar;
    bar.name = "default";
    bar.autoHide = true;
    bar.autoHideDelayMs = 300000;
    bar.smartAutoHide = false;
    bar.showOnWorkspaceSwitch = true;
    bar.reserveSpace = false;
    bar.backgroundOpacity = 0.85F;
    bar.compositorBlur = false;
    bar.actions = {{"middle", "none"}, {"right", "media toggle"}};
    bar.deadZone.actions = {
        {"left", "exec notify-send bar-left"},
        {"right", "exec notify-send bar-right"},
        {"middle", "exec notify-send bar-middle"},
        {"scroll_up", "exec notify-send bar-scroll-up"},
        {"scroll_down", "exec notify-send bar-scroll-down"},
        {"back", "media previous"},
        {"forward", "media next"},
    };
    bar.deadZone.clickThrough = true;
    bar.startWidgets = {"launcher"};
    bar.centerWidgets = {"clock", "weather"};
    bar.endWidgets = {"battery"};
    bar.showTooltip = false;
    BarCapsuleGroupStyle group;
    group.id = "grp1";
    group.members = {"clock", "weather"};
    group.accordion = true;
    group.accordionDirection = BarAccordionDirection::Start;
    bar.widgetCapsuleGroups = {group};
    return bar;
  }

  // Build a config whose migrated sections hold non-default values, so parity
  // checks exercise real serialization rather than all-defaults.
  Config makeProbe() {
    Config c;
    c.audio = AudioConfig{
        .enableOverdrive = true,
        .enableSounds = true,
        .enableVolumeSounds = false,
        .enableNotificationSounds = false,
        .enablePowerSounds = false,
        .enableScreenshotSounds = false,
        .soundVolume = 0.73F,
        .soundTheme = "freedesktop"
    };
    c.weather = WeatherConfig{false, false, 17, "imperial"};
    c.osd.position = "bottom_left";
    c.osd.positionVertical = "top_right";
    c.osd.orientation = "vertical";
    c.osd.hideDelayMs = 2750;
    c.osd.scale = 1.4F;
    c.osd.backgroundOpacity = 0.42F;
    c.osd.border = false;
    c.osd.followFocusedOutput = true;
    c.osd.offsetX = 33;
    c.osd.offsetY = 11;
    c.osd.monitors = {"DP-1", "HDMI-A-1"};
    c.osd.kinds.lockKeys = false;
    c.osd.kinds.keyboardLayout = false;
    c.osd.kinds.mediaVolume = false;
    c.osd.kinds.custom = false;
    c.backdrop = BackdropConfig{true, 0.8F, 0.2F};
    c.lockscreen = LockscreenConfig{
        .lockBeforeSuspend = false,
        .gracePeriodSeconds = 3,
        .blurredDesktop = true,
        .transitions = {LockscreenTransition::Disc, LockscreenTransition::Zoom},
        .transitionDurationMs = 900.0F,
        .edgeSmoothness = 0.7F,
        .blurIntensity = 0.6F,
        .monitors = {"DP-1"}
    };
    c.system.monitor.enabled = false;
    c.system.monitor.cpuTempSensorPath = "/sys/class/hwmon/hwmon3/temp1_input";
    c.system.monitor.cpuPollSeconds = 5.0F;
    c.system.monitor.gpuPollSeconds = 4.0F;
    c.system.monitor.memoryPollSeconds = 6.0F;
    c.system.monitor.networkPollSeconds = 7.0F;
    c.system.monitor.diskPollSeconds = 12.0F;
    c.nightlight = NightLightConfig{true, true, 6000, 3500}; // gap satisfied
    c.location.autoLocate = true;
    c.location.address = "Berlin";
    c.location.customSchedule = true;
    c.location.sunset = "20:30";
    c.location.sunrise = "06:15";
    c.location.latitude = 52.52;
    c.location.longitude = 13.405;
    c.notification = NotificationConfig{
        .enableDaemon = false,
        .showAppName = false,
        .showActions = false,
        .position = "bottom_left",
        .layer = "overlay",
        .scale = 1.3F,
        .width = 420,
        .backgroundOpacity = 0.5F,
        .border = false,
        .followFocusedOutput = true,
        .offsetX = 12,
        .offsetY = 6,
        .monitors = {"DP-2"},
        .collapseOnDismiss = false,
        .historyRetentionHours = 48,
        .filters = {NotificationFilterConfig{
            .name = "discord",
            .enabled = true,
            .match = "discord",
            .showToast = false,
            .saveHistory = false,
            .playSound = false,
            .allowPermanent = false,
            .allowedUrgencies = {"normal", "critical"},
        }},
    };
    c.dock.enabled = true;
    c.dock.position = DockEdge::Left;
    c.dock.iconSize = 40;
    c.dock.border = colorSpecFromRole(ColorRole::Primary);
    c.dock.borderWidth = 1.5F;
    c.dock.radius = 20;
    c.dock.radiusTopLeft = 10;
    c.dock.radiusTopRight = 12;
    c.dock.radiusBottomLeft = 14;
    c.dock.radiusBottomRight = 16;
    c.dock.launcherPosition = DockLauncherPosition::Start;
    c.dock.pinned = {"firefox.desktop"};
    c.dock.monitorOverrides = {DockMonitorOverride{
        .tableName = "laptop",
        .match = "eDP-1",
        .enabled = false,
        .position = DockEdge::Left,
        .iconSize = 36,
        .autoHide = true,
        .launcherPosition = DockLauncherPosition::End,
        .pinned = std::vector<std::string>{"org.gnome.Nautilus.desktop"},
    }};
    c.brightness.enableDdcutil = true;
    c.brightness.ddcutilIgnoreMmids = {"ABC123"};
    c.brightness.monitorOverrides = {
        {"DP-1", BrightnessBackendPreference::Ddcutil, std::nullopt, 7},
        {"eDP-1", std::nullopt, "intel_backlight", std::nullopt},
    };
    c.battery.warningThreshold = 15;
    c.battery.deviceThresholds = {{"BAT0", 10}, {"hidpp:1", 25}};
    c.bluetooth.connectWhenEnabled = true;
    c.phone.recentImages = false; // OKARU
    c.phone.recentImagesCount = 6;
    c.updates.aurHelper = UpdatesAurHelper::Paru; // OKARU
    c.updates.snap = false;
    c.updates.ignore = {"linux"};
    c.updates.autoCheckHours = 6;
    c.updates.mode = UpdatesMode::Background;
    c.vpn.autoConnect = true; // OKARU
    c.vpn.defaultConnection = "b676b920-51aa-4775-b5ce-c8a91429842f";
    c.vpn.trusted = {"Casa", "Oficina 5G"};
    c.controlCenter.calendarTab.showEventsCard = false;
    c.controlCenter.calendarTab.showWeekNumbers = true;
    c.controlCenter.mediaTab.showVisualizer = false;
    c.controlCenter.cards = {{"clock", "large"}, {"shortcut:wifi", "small"}};
    c.calendar.enabled = true;
    c.calendar.dedupeEvents = true;
    c.calendar.dedupeIgnorePatterns = {R"(\s*\(.*\)$)", " - tentative"};
    c.calendar.refreshMinutes = 30;
    c.calendar.eventDateFormat = "%Y-%m-%d";
    c.calendar.eventTimeFormat = "%I:%M %p";
    c.calendar.reminders.enabled = false;
    c.calendar.reminders.useEventReminders = false;
    c.calendar.reminders.defaultLeadMinutes = 25;
    c.calendar.reminders.allDayDigestTime = "07:45";
    c.calendar.accounts = {
        {"acc1", "google", "Work", "#ff0000", "", "", "", {}},
        {"acc2",
         "caldav",
         "Home",
         "",
         "custom",
         "https://dav.example.com/remote.php/dav/",
         "user",
         {"personal"},
         CalendarCredentialSource::File,
         "/run/agenix/okaru-caldav"},
    };
    // Explicit chords so write→read round-trips (empty would emit defaults instead).
    c.keybinds.validate = {*parseKeyChordSpec("Return")};
    c.keybinds.cancel = {*parseKeyChordSpec("Escape")};
    c.keybinds.left = {*parseKeyChordSpec("Left")};
    c.keybinds.right = {*parseKeyChordSpec("Right")};
    c.keybinds.up = {*parseKeyChordSpec("Up")};
    c.keybinds.down = {*parseKeyChordSpec("Down")};
    c.keybinds.tabNext = defaultKeybindSet(KeybindAction::TabNext);
    c.keybinds.tabPrevious = defaultKeybindSet(KeybindAction::TabPrevious);
    c.keybinds.deleteEntry = defaultKeybindSet(KeybindAction::Delete);
    c.keybinds.copy = defaultKeybindSet(KeybindAction::Copy);
    c.keybinds.save = defaultKeybindSet(KeybindAction::Save);
    c.hooks.commands[0] = {"notify-send hi"};
    c.hooks.commands[2] = {"cmd-a", "cmd-b"};
    c.idle.preActionFadeSeconds = 3.0F;
    // Explicit normalized actions so normalizeIdleBehaviorAction is a no-op on read.
    c.idle.behaviors = {
        {"dim", true, 60, "lock", "", "", true},
        {"off", false, 300, "screen_off", "", "", true, 30},
    };
    c.wallpaper.enabled = false;
    c.wallpaper.fillColor = colorSpecFromConfigString("#ff8800");
    c.wallpaper.transitions = {WallpaperTransition::Wipe, WallpaperTransition::Zoom};
    c.wallpaper.transitionDurationMs = 2000.0F;
    c.wallpaper.edgeSmoothness = 0.5F;
    c.wallpaper.directory = "/srv/wallpapers"; // absolute: expandUserPath leaves it unchanged
    c.wallpaper.automation.enabled = true;
    c.wallpaper.automation.intervalSeconds = 30;
    c.wallpaper.automation.order = WallpaperAutomationConfig::Order::Alphabetical;
    c.wallpaper.monitorOverrides = {
        {"DP-1", true, colorSpecFromConfigString("#00ff00"), std::string("/srv/wp1"), std::nullopt, std::nullopt},
    };
    c.accessibility.uiScale = 1.25F;
    c.shell.buttonBorders = false;
    c.shell.fontFamily = "Inter";
    c.shell.lang = "en_US";
    c.shell.timeFormat = "{:%H:%M:%S}";
    c.shell.passwordMaskStyle = PasswordMaskStyle::RandomIcons;
    c.shell.readlineShortcuts = true;
    c.shell.clipboardHistoryMaxEntries = 80;
    c.shell.clipboardAutoPaste = ClipboardAutoPasteMode::CtrlV;
    c.storage.keySource = StorageKeySource::File;
    c.storage.keyFile = "/run/agenix/okaru-storage-key";
    c.shell.avatarPath = "/home/u/face.png";
    c.shell.settingsWindowTranslucent = true;
    c.shell.animation.speed = 1.5F;
    c.shell.shadow.direction = ShadowDirection::UpLeft;
    c.shell.panel.transparencyMode = PanelTransparencyMode::Glass;
    c.shell.panel.floatingLayer = "top";
    c.shell.launcher.style = ShellConfig::LauncherStyle::Spotlight;
    c.shell.launcher.width = 680;
    c.shell.launcher.trackUsage = false;
    c.shell.launcher.autoPaste = ClipboardAutoPasteMode::CtrlV;
    c.shell.keyboardLayout.customLabels = {{"English (US)", "US"}, {"German", "DE"}};
    c.shell.windowSwitcher.style = ShellConfig::WindowSwitcherStyle::Compact;
    c.shell.windowSwitcher.mru = true;
    c.shell.windowSwitcher.showCaption = false;
    c.shell.windowSwitcher.showCount = false;
    c.shell.windowSwitcher.showAppIcon = false;
    c.shell.screenCorners.enabled = true;
    c.shell.screenCorners.size = 24;
    c.shell.mpris.blacklist = {"firefox"};
    c.shell.screenshot.directory = "/shots";
    c.shell.screenshot.pipeToCommand = true;
    c.shell.screenshot.skipAnnotateOnCopySave = true;
    c.shell.screenshot.closeOnSave = false; // non-default (default is true) so the round-trip exercises it
    c.shell.screenshot.copyOnClose = true;
    c.shell.screenshot.regionModifier = ScreenshotRegionModifier::Super;
    c.shell.screenshot.regionBorderWidth = 4.0F;
    c.shell.screenshot.regionDimOpacity = 0.8F;
    c.shell.screenshot.showRegionHint = false;
    c.shell.screenshot.showRegionDimensions = false;
    c.shell.screenshot.format = ScreenshotFormat::Webp;
    c.shell.screenshot.quality = 75;
    c.shell.session.actions = {
        SessionPanelActionConfig{
            "lock",
            true,
            std::nullopt,
            std::string("Lock"),
            std::string("lock"),
            SessionActionButtonVariant::Primary,
            parseKeyChordSpec("Ctrl+l"),
        },
        SessionPanelActionConfig{
            "shutdown", false, std::nullopt, std::nullopt, std::nullopt, SessionActionButtonVariant::Destructive,
            std::nullopt
        },
    };
    c.shell.session.power.suspend = "zzz";
    c.shell.session.power.reboot = "sudo -n reboot";
    c.shell.session.power.shutdown = "sudo -n poweroff";
    c.theme.source = PaletteSource::Wallpaper;
    c.theme.builtinPalette = "Tokyo";
    c.theme.mode = ThemeMode::Light;
    c.theme.shellMode = ShellThemeMode::Auto;
    c.theme.templates.enableBuiltinTemplates = false;
    c.theme.templates.builtinIds = {"a", "b"};
    c.theme.templates.customColors = {
        {"accent", "#112233", "#112233", "#332211", true}, {"bg", "#000000", "#000000", "#000000", false}
    };
    c.theme.templates.userTemplates = {
        ThemeConfig::UserTemplateConfig{
            "tmpl1",
            true,
            "/in.png",
            ThemeConfig::TemplateInputPathModesConfig{"/d.png", "/l.png"},
            {"/out1", "/out2"},
            "/dyn",
            "compareX",
            {{"c1", "#aabbcc"}},
            "pre",
            "post",
            "kde-color-scheme",
            3,
        },
    };
    c.accessibility.uiScale = 1.25F;
    c.accessibility.highContrast = true;

    c.hotCorners.enabled = true;
    c.hotCorners.topLeft = {.action = "launcher", .command = ""};
    c.hotCorners.bottomRight = {.action = "command", .command = "notify-send corner"};

    // pluginSettings is not part of pluginsSchema ([plugin_settings] is its own root
    // key), so the section round-trip covers sources + enabled + auto_update only.
    c.plugins.sources = {
        {.kind = PluginSourceKind::Git,
         .name = "official",
         .location = "https://github.com/noctalia-dev/official-plugins"},
    };
    c.plugins.enabled = {"okaru/notes"};
    c.plugins.autoUpdate = PluginAutoUpdateMode::None; // non-default (default is All) so the round-trip exercises it

    c.bars = {makeProbeBar()};
    return c;
  }

  void checkClamps() {
    // Calendar reminder lead is capped at a day ahead.
    {
      auto t = toml::parse("default_lead_minutes = 99999");
      CalendarConfig::Reminders r{};
      Diagnostics d;
      readInto(t, r, calendarRemindersSchema(), "calendar.reminders", d);
      if (r.defaultLeadMinutes != 1440) {
        fail("calendar.reminders.default_lead_minutes clamp: expected 1440");
      }
    }
    // sound_volume above the max clamps to 1.0.
    {
      auto t = toml::parse("sound_volume = 2.5");
      AudioConfig a{};
      Diagnostics d;
      readInto(t, a, audioSchema(), "audio", d);
      if (a.soundVolume != 1.0F) {
        fail("audio.sound_volume clamp: expected 1.0");
      }
    }
    // osd.offset_x has a min-only floor at 0.
    {
      auto t = toml::parse("offset_x = -5");
      OsdConfig o{};
      Diagnostics d;
      readInto(t, o, osdSchema(), "osd", d);
      if (o.offsetX != 0) {
        fail("osd.offset_x floor: expected 0");
      }
    }
    // Unknown enum-like string is left untouched on a plain string field (no enum here),
    // so just verify osd.scale below the min clamps up.
    {
      auto t = toml::parse("scale = 0.1");
      OsdConfig o{};
      Diagnostics d;
      readInto(t, o, osdSchema(), "osd", d);
      if (o.scale != 0.5F) {
        fail("osd.scale clamp: expected 0.5");
      }
    }
    // Lockscreen transitions own their duration range and retain an empty effect
    // pool as the explicit way to disable animation.
    {
      auto t = toml::parse("transition = []\ntransition_duration = 25\nedge_smoothness = 2.0");
      LockscreenConfig lockscreen{};
      Diagnostics d;
      readInto(t, lockscreen, lockscreenSchema(), "lockscreen", d);
      if (!lockscreen.transitions.empty()) {
        fail("lockscreen.transition: empty pool did not disable transitions");
      }
      if (lockscreen.transitionDurationMs != *kLockscreenTransitionDurationRange.min) {
        fail("lockscreen.transition_duration clamp: expected 100");
      }
      if (lockscreen.edgeSmoothness != 1.0F) {
        fail("lockscreen.edge_smoothness clamp: expected 1.0");
      }
    }
    // Invalid transition values are surfaced instead of silently changing the
    // configured effect pool.
    {
      auto t = toml::parse(R"(transition = ["fade", "Fade", "unknown", 3])");
      LockscreenConfig lockscreen{};
      Diagnostics d;
      readInto(t, lockscreen, lockscreenSchema(), "lockscreen", d);
      if (lockscreen.transitions != std::vector{LockscreenTransition::Fade}) {
        fail("lockscreen.transition: valid values were not retained");
      }
      const auto warnings = std::ranges::count_if(d.entries, [](const Diagnostics::Entry& entry) {
        return entry.severity == Diagnostics::Severity::Warning && entry.path.starts_with("lockscreen.transition[");
      });
      if (warnings != 3) {
        fail("lockscreen.transition: invalid or incorrectly-cased entries were not reported");
      }
    }
    // Grace period is strictly opt-in: a config that never mentions the key keeps
    // requiring authentication, and an explicit 0 stays disabled.
    {
      auto t = toml::parse("lock_before_suspend = true");
      LockscreenConfig lockscreen{};
      Diagnostics d;
      readInto(t, lockscreen, lockscreenSchema(), "lockscreen", d);
      if (lockscreen.gracePeriodSeconds != 0) {
        fail("lockscreen.grace_period_seconds: missing key must default to 0 (passwordless unlock is opt-in)");
      }
      auto explicitZero = toml::parse("grace_period_seconds = 0");
      LockscreenConfig zero{};
      Diagnostics dZero;
      readInto(explicitZero, zero, lockscreenSchema(), "lockscreen", dZero);
      if (zero.gracePeriodSeconds != 0) {
        fail("lockscreen.grace_period_seconds: explicit 0 must stay disabled");
      }
    }
    // Clipboard history count accepts large text-heavy histories but still has
    // an explicit config ceiling.
    {
      auto t = toml::parse("clipboard_history_max_entries = 25000");
      ShellConfig s{};
      Diagnostics d;
      readInto(t, s, shellSchema(), "shell", d);
      if (s.clipboardHistoryMaxEntries != 10000) {
        fail("shell.clipboard_history_max_entries clamp: expected 10000");
      }
    }
    {
      auto t = toml::parse("width = 100");
      NotificationConfig n{};
      Diagnostics d;
      readInto(t, n, notificationSchema(), "notification", d);
      if (n.width != static_cast<std::int32_t>(*kNotificationWidthRange.min)) {
        fail("notification.width clamp: expected 240");
      }
    }
    {
      auto t = toml::parse("width = 2000");
      NotificationConfig n{};
      Diagnostics d;
      readInto(t, n, notificationSchema(), "notification", d);
      if (n.width != static_cast<std::int32_t>(*kNotificationWidthRange.max)) {
        fail("notification.width clamp: expected 500");
      }
    }
  }

  std::pair<PluginsConfig, Diagnostics> parsePlugins(std::string_view config) {
    PluginsConfig plugins;
    Diagnostics diagnostics;
    const toml::table root = toml::parse(config);
    readInto(root, plugins, pluginsSchema(), "plugins", diagnostics);
    return {std::move(plugins), std::move(diagnostics)};
  }

  void checkPluginAutoUpdateMode() {
    const auto erroredOnAutoUpdate = [](const Diagnostics& diag) {
      return std::ranges::any_of(diag.entries, [](const auto& entry) {
        return entry.severity == Diagnostics::Severity::Error && entry.path == "plugins.auto_update";
      });
    };

    // Cases: config snippet, expected mode
    const auto cases = {
        std::pair{"auto_update = \"all\"", PluginAutoUpdateMode::All},
        std::pair{"auto_update = \"official\"", PluginAutoUpdateMode::Official},
        std::pair{"auto_update = \"none\"", PluginAutoUpdateMode::None},
    };
    for (const auto& [text, expected] : cases) {
      const auto [plugins, diag] = parsePlugins(text);
      if (plugins.autoUpdate != expected || diag.hasErrors()) {
        fail(
            std::string("plugins.auto_update: '")
            + text
            + "' should parse to "
            + std::string(enumToKey(kPluginAutoUpdateModes, expected))
        );
      }
    }
    // Unknown strings, unsupported types, and the legacy boolean form error
    // and leave the default in place.
    for (const auto text :
         {"auto_update = \"sometimes\"", "auto_update = 1.5", "auto_update = true", "auto_update = false"}) {
      const auto [plugins, diag] = parsePlugins(text);
      if (plugins.autoUpdate != PluginAutoUpdateMode::All || !erroredOnAutoUpdate(diag)) {
        fail(std::string("plugins.auto_update: '") + text + "' should error and keep the default");
      }
    }
  }

  void checkAutoUpdateScopeSelection() {
    // The official scope matches by name AND location: a user-added source that
    // reuses the "okaru" name is not the OKARU store. // OKARU
    const std::vector<PluginSourceConfig> sources = {
        defaultPluginSources()[0], // OKARU: la tienda okaru
        {.kind = PluginSourceKind::Git,
         .name = "community",
         .location = "https://github.com/noctalia-dev/community-plugins"},
        {.kind = PluginSourceKind::Git,
         .name = "disabled",
         .location = "https://example.invalid/disabled",
         .enabled = false},
        {.kind = PluginSourceKind::Path, .name = "local", .location = "/tmp/plugins"},
    };
    const auto expectLocations = [](std::string_view fixtureName, const std::vector<PluginSourceConfig>& fixture,
                                    PluginAutoUpdateMode mode, std::vector<std::string_view> locations) {
      std::vector<std::string_view> selected;
      for (const auto& source : fixture) {
        if (sourceInAutoUpdateScope(source, mode)) {
          selected.push_back(source.location);
        }
      }
      if (!std::ranges::equal(selected, locations)) {
        fail(
            "auto-update scope ("
            + std::string(fixtureName)
            + "): unexpected sources selected for "
            + std::string(enumToKey(kPluginAutoUpdateModes, mode))
        );
      }
    };
    expectLocations("defaults", sources, PluginAutoUpdateMode::None, {});
    expectLocations("defaults", sources, PluginAutoUpdateMode::Official, {"https://github.com/MrAndyVF/okaru-plugins"});
    // Every enabled git source; disabled and path sources stay out.
    expectLocations(
        "defaults", sources, PluginAutoUpdateMode::All,
        {"https://github.com/MrAndyVF/okaru-plugins", "https://github.com/noctalia-dev/community-plugins"}
    );
    // A single source reusing the "official" name with an untrusted location is
    // legal config (names must be unique, locations need not), but the location
    // check must keep it out of the official scope.
    const std::vector<PluginSourceConfig> untrustedOfficial = {
        {.kind = PluginSourceKind::Git, .name = "okaru", .location = "https://example.invalid/untrusted"},
        {.kind = PluginSourceKind::Git,
         .name = "community",
         .location = "https://github.com/noctalia-dev/community-plugins"},
    };
    expectLocations("untrustedOfficial", untrustedOfficial, PluginAutoUpdateMode::Official, {});
    expectLocations(
        "untrustedOfficial", untrustedOfficial, PluginAutoUpdateMode::All,
        {"https://example.invalid/untrusted", "https://github.com/noctalia-dev/community-plugins"}
    );
  }

  void checkDuplicatePluginSourceRejection() {
    const auto erroredOnSource = [](const Diagnostics& diag) {
      return std::ranges::any_of(diag.entries, [](const auto& entry) {
        return entry.severity == Diagnostics::Severity::Error && entry.path == "plugins.source";
      });
    };
    // Legit official source first: the duplicate is dropped, the legit entry kept.
    const auto [legitPlugins, legitDiag] = parsePlugins(R"(
[[source]]
name = "official"
kind = "git"
location = "https://github.com/noctalia-dev/official-plugins"

[[source]]
name = "official"
kind = "git"
location = "https://example.invalid/untrusted"
)");
    if (!erroredOnSource(legitDiag)
        || legitPlugins.sources.size() != 1
        || legitPlugins.sources[0].location != "https://github.com/noctalia-dev/official-plugins") {
      fail("plugins.source: duplicate names must error and keep the first entry");
    }
  }

  void checkCalendarCredentialSourceValidation() {
    const auto parse = [](std::string_view accountConfig) {
      const toml::table table = toml::parse(accountConfig);
      CalendarConfig calendar;
      Diagnostics diagnostics;
      readInto(table, calendar, calendarSchema(), "calendar", diagnostics);
      return diagnostics;
    };

    const Diagnostics valid = parse(R"(
[account.agenix]
type = "caldav"
provider = "custom"
server_url = "https://dav.example.com/"
username = "user"
credential_source = "file"
password_file = "/run/agenix/okaru-caldav"
)");
    if (valid.hasErrors()) {
      fail("calendar: valid file credential source was rejected");
    }

    const Diagnostics missingFile = parse(R"(
[account.agenix]
type = "caldav"
provider = "icloud"
username = "user"
credential_source = "file"
)");
    if (!missingFile.hasErrors()) {
      fail("calendar: file credential source accepted a missing password_file");
    }

    const Diagnostics conflictingFile = parse(R"(
[account.keyring]
type = "caldav"
provider = "icloud"
username = "user"
credential_source = "secret-service"
password_file = "/run/agenix/okaru-caldav"
)");
    if (!conflictingFile.hasErrors()) {
      fail("calendar: secret-service credential source accepted password_file");
    }

    const Diagnostics unknownSource = parse(R"(
[account.invalid]
type = "caldav"
provider = "icloud"
username = "user"
credential_source = "automatic"
)");
    if (!unknownSource.hasErrors()) {
      fail("calendar: unknown credential source was not an error");
    }
  }

  void checkPanelFloatingLayerValidation() {
    const auto parse = [](std::string_view panelConfig, ShellConfig& shell) {
      const toml::table table = toml::parse(panelConfig);
      Diagnostics diagnostics;
      readInto(table, shell, shellSchema(), "shell", diagnostics);
      return diagnostics;
    };

    ShellConfig validShell;
    const Diagnostics valid = parse("[panel]\nfloating_layer = \"top\"", validShell);
    if (valid.hasErrors() || validShell.panel.floatingLayer != "top") {
      fail("shell.panel.floating_layer: valid top layer was rejected");
    }

    ShellConfig invalidShell;
    const Diagnostics invalid = parse("[panel]\nfloating_layer = \"bottom\"", invalidShell);
    if (invalidShell.panel.floatingLayer != "overlay") {
      fail("shell.panel.floating_layer: invalid value replaced the overlay default");
    }
    bool sawWarning = false;
    for (const auto& entry : invalid.entries) {
      if (entry.severity == Diagnostics::Severity::Warning && entry.path == "shell.panel.floating_layer") {
        sawWarning = true;
      }
    }
    if (!sawWarning) {
      fail("shell.panel.floating_layer: invalid value did not produce a warning");
    }
  }

  void checkStorageKeySourceValidation() {
    const auto parse = [](std::string_view storageConfig) {
      const toml::table table = toml::parse(storageConfig);
      StorageConfig storage;
      Diagnostics diagnostics;
      readInto(table, storage, storageSchema(), "storage", diagnostics);
      return diagnostics;
    };

    const Diagnostics valid = parse(R"(
key_source = "file"
key_file = "/run/agenix/okaru-storage-key"
)");
    if (valid.hasErrors()) {
      fail("storage: valid file key source was rejected");
    }

    const Diagnostics missingFile = parse(R"(
key_source = "file"
)");
    if (!missingFile.hasErrors()) {
      fail("storage: file key source accepted a missing key_file");
    }

    const Diagnostics conflictingFile = parse(R"(
key_source = "secret-service"
key_file = "/run/agenix/okaru-storage-key"
)");
    if (!conflictingFile.hasErrors()) {
      fail("storage: secret-service key source accepted key_file");
    }

    const Diagnostics relativeFile = parse(R"(
key_source = "file"
key_file = "okaru-storage-key"
)");
    if (!relativeFile.hasErrors()) {
      fail("storage: file key source accepted a relative key_file");
    }

    const Diagnostics unknownSource = parse(R"(
key_source = "automatic"
)");
    if (!unknownSource.hasErrors()) {
      fail("storage: unknown key source was not an error");
    }
    if (!isKnownConfigPath({"storage", "key_source"})
        || !isKnownConfigPath({"storage", "key_file"})
        || isKnownConfigPath({"shell", "clipboard_storage", "key_source"})) {
      fail("storage: canonical config paths were not enforced");
    }
  }

  // color falls back to color_dark then color_light so a single-mode entry survives
  // the name+color keep-predicate and carries a usable comparison color.
  void checkCustomColorFallback() {
    auto root = toml::parse(R"(
[templates.custom_colors]
onlydark = { color_dark = "#111111" }
onlylight = { color_light = "#222222" }
bare = { color = "#333333" }
both = { color_dark = "#444444", color_light = "#555555" }
)");
    ThemeConfig theme{};
    Diagnostics d;
    readInto(root, theme, themeSchema(), "theme", d);

    auto find = [&](std::string_view name) -> const ThemeConfig::TemplateColorConfig* {
      for (const auto& c : theme.templates.customColors)
        if (c.name == name)
          return &c;
      return nullptr;
    };

    const auto* onlydark = find("onlydark");
    if (onlydark == nullptr || onlydark->color != "#111111" || onlydark->color_dark != "#111111") {
      fail("custom_colors onlydark: color should fall back to color_dark");
    }
    const auto* onlylight = find("onlylight");
    if (onlylight == nullptr || onlylight->color != "#222222" || onlylight->color_light != "#222222") {
      fail("custom_colors onlylight: color should fall back to color_light");
    }
    const auto* bare = find("bare");
    if (bare == nullptr || bare->color != "#333333" || !bare->color_dark.empty() || !bare->color_light.empty()) {
      fail("custom_colors bare: color set, no dark/light overrides");
    }
    const auto* both = find("both");
    if (both == nullptr
        || both->color != "#444444"
        || both->color_dark != "#444444"
        || both->color_light != "#555555") {
      fail("custom_colors both: color prefers color_dark, both overrides retained");
    }
  }

  // Template palette files use [config.custom_colors]; export must emit the canonical
  // [theme.templates.custom_colors] table after parse.
  void checkTemplateConfigCustomColorsExport() {
    const auto root = toml::parse(R"(
[config.custom_colors.red]
color = "#FF0000"
blend = true

[config.custom_colors.blue]
color = "#0000FF"
blend = false
)");
    Config config;
    Diagnostics diag;
    liftTemplateConfigCustomColors(root, config, diag);
    if (config.theme.templates.customColors.size() != 2) {
      fail("config.custom_colors lift: expected two custom colors in config");
    }

    const toml::table exported = config_export::serialize(config);
    const auto* theme = exported["theme"].as_table();
    const auto* templates = theme != nullptr ? (*theme)["templates"].as_table() : nullptr;
    const auto* customColors = templates != nullptr ? (*templates)["custom_colors"].as_table() : nullptr;
    if (customColors == nullptr || !customColors->contains("red") || !customColors->contains("blue")) {
      fail("config.custom_colors lift: export missing theme.templates.custom_colors entries");
    }
  }

} // namespace

int main() {
  checkIdleActionResolution();
  // Captured from the pre-refactor config_export::serialize for the fully-specified probe
  // bar. Pins byte-identical bar serialization across the schema migration: the
  // resolve-and-flatten monitor write and the conditional/optional fields must
  // emit exactly these bytes.
  const char* const kBarGolden =
      R"(order = [ "default" ]

[default]
auto_hide = true
auto_hide_delay_ms = 300000
background_opacity = 0.8500000238418579
center = [ "clock", "weather" ]
compositor_blur = false
end = [ "battery" ]
reserve_space = false
show_on_workspace_switch = true
show_tooltip = false
smart_auto_hide = false
start = [ "launcher" ]

    [default.actions]
    middle = "none"
    right = "media toggle"

    [default.dead_zone]
    click_through = true

        [default.dead_zone.actions]
        back = "media previous"
        forward = "media next"
        left = "exec notify-send bar-left"
        middle = "exec notify-send bar-middle"
        right = "exec notify-send bar-right"
        scroll_down = "exec notify-send bar-scroll-down"
        scroll_up = "exec notify-send bar-scroll-up"

    [[default.capsule_group]]
    accordion = true
    accordion_direction = "start"
    enabled = true
    id = "grp1"
    members = [ "clock", "weather" ])";

  const Config probe = makeProbe();
  const toml::table serialized = config_export::serialize(probe);

  {
    Config pluginMapProbe;
    pluginMapProbe.plugins.pluginSettings["me/display-output"]["output_glyphs"] =
        WidgetSettingStringMap{{"eDP-1", "laptop"}, {"DP-1", "monitor"}};
    const toml::table pluginMapSerialized = config_export::serialize(pluginMapProbe);
    const auto* outputGlyphs = pluginMapSerialized["plugin_settings"]["me/display-output"]["output_glyphs"].as_table();
    if (outputGlyphs == nullptr
        || (*outputGlyphs)["eDP-1"].value<std::string>() != std::optional<std::string>{"laptop"}
        || (*outputGlyphs)["DP-1"].value<std::string>() != std::optional<std::string>{"monitor"}) {
      fail("plugin string-map setting did not serialize as a TOML table");
    }
  }

  // Bar: write parity against the captured golden, plus read-inverse via the
  // schemas (reconstructing the bar exactly as config_service does).
  {
    // Se comparan los valores, no el texto: la forma de escribir un float (0.85000002384185791 o
    // 0.8500000238418579, el mismo double) cambia entre versiones de toml++.
    const std::string fresh = formatToml(*serialized["bar"].as_table());
    if (toml::parse(kBarGolden) != *serialized["bar"].as_table()) {
      fail(
          "bar: serialization drifted from golden\n--- golden ---\n"
          + std::string(kBarGolden)
          + "\n--- fresh ---\n"
          + fresh
      );
    }
  }
  {
    const auto* barTbl = serialized["bar"]["default"].as_table();
    BarConfig rt;
    rt.name = "default";
    Diagnostics diag;
    readInto(*barTbl, rt, barFieldsSchema(), "bar.default", diag);
    if (!(rt == probe.bars[0])) {
      fail("bar: read inverse did not reconstruct the original bar");
    }
  }

  // Every schema-backed section must round-trip, AND the probe must actually populate
  // it. Iterating the section registry rather than a hand-written list means a new
  // section is covered the moment it is declared, and fails here until its probe
  // values are filled in.
  {
    const Config defaults;
    for (const SectionSpec& spec : sections()) {
      const std::string name(spec.name);
      if (spec.sectionEqual(probe, defaults)) {
        fail(name + ": makeProbe leaves this section at its defaults; populate it, or the round-trip is vacuous");
        continue;
      }
      const auto* sectionTbl = serialized[spec.name].as_table();
      if (sectionTbl == nullptr) {
        fail(name + ": config_export::serialize emitted no [" + name + "] table");
        continue;
      }
      Config roundtrip;
      Diagnostics diag;
      spec.read(*sectionTbl, roundtrip, diag);
      if (!spec.sectionEqual(roundtrip, probe)) {
        fail(name + ": read inverse did not reconstruct the original section");
      }
    }
  }

  // Section names must be unique across the registry and the custom root keys, or a
  // lookup would silently resolve to the wrong handler.
  {
    std::set<std::string_view> seen;
    for (const SectionSpec& spec : sections()) {
      if (!seen.insert(spec.name).second) {
        fail(std::string(spec.name) + ": duplicate section name in the registry");
      }
    }
    for (const std::string_view key : customRootKeys()) {
      if (!seen.insert(key).second) {
        fail(std::string(key) + ": custom root key collides with a registry section");
      }
    }
  }

  checkPluginIdValidation();
  checkPluginSourceNameValidation();
  checkCalendarCredentialSourceValidation();
  checkStorageKeySourceValidation();
  checkPanelFloatingLayerValidation();
  checkClamps();
  checkPluginAutoUpdateMode();
  checkAutoUpdateScopeSelection();
  checkDuplicatePluginSourceRejection();
  checkCustomColorFallback();
  checkTemplateConfigCustomColorsExport();

  if (g_failures == 0) {
    std::println("config_schema_roundtrip: all checks passed");
    return 0;
  }
  std::println(stderr, "config_schema_roundtrip: {} failure(s)", g_failures);
  return 1;
}
