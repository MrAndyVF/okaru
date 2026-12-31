#include "system/okaru_rule_defaults.h"

#include "compositors/hyprland/hyprland_runtime.h"
#include "compositors/hyprland/okaru_hypr_options.h"
#include "compositors/hyprland/okaru_hypr_rules.h"
#include "compositors/niri/okaru_niri_config.h"
#include "core/files/resource_paths.h"
#include "core/log.h"
#include "i18n/i18n_service.h"
#include "util/file_utils.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace okaru::rule_defaults {
  namespace {

    namespace fs = std::filesystem;
    constexpr Logger kLog("rule-defaults");

    struct Entry {
      std::string key;   // a qué ventanas se aplica
      std::string value; // la regla completa, sin formato
      std::size_t commentStart = 0;
      std::size_t start = 0;
      std::size_t end = 0;
    };

    std::string_view trim(std::string_view line) {
      const auto first = line.find_first_not_of(" \t\r");
      return first == std::string_view::npos ? std::string_view{}
                                             : line.substr(first, line.find_last_not_of(" \t\r") - first + 1);
    }

    std::vector<Entry> luaEntries(std::string_view text) {
      std::vector<Entry> out;
      for (const auto& rule : hypr::parseRulesFile(text)) {
        const nlohmann::json table = rule.table; // sin orden: { a, b } y { b, a } son la misma regla
        if (table.contains("match")) {
          out.push_back({
              .key = (rule.kind == hypr::RuleKind::Window ? "w" : "l") + table["match"].dump(),
              .value = table.dump(),
              .commentStart = rule.commentStart,
              .start = rule.start,
              .end = rule.end,
          });
        }
      }
      return out;
    }

    // Bloques `window-rule {` … `}` de primer nivel, con la llave de cierre al inicio de su línea.
    std::vector<Entry> kdlEntries(std::string_view text) {
      std::vector<Entry> out;
      std::optional<Entry> open;
      std::optional<std::size_t> comment;
      for (std::size_t pos = 0; pos < text.size();) {
        const auto next = std::min(text.find('\n', pos), text.size());
        const auto raw = text.substr(pos, next - pos);
        const auto line = trim(raw);
        if (open) {
          if (raw.starts_with('}')) {
            open->end = pos + 1;
            if (!open->key.empty()) { // las que valen para todas las ventanas no se distinguen entre sí
              out.push_back(std::move(*open));
            }
            open.reset();
          } else if (!line.empty() && !line.starts_with("//")) {
            open->value += std::string(line) + "\n";
            if (line.starts_with("match ") || line.starts_with("exclude ")) {
              open->key += std::string(line) + "\n";
            }
          }
          comment.reset();
        } else if (raw.starts_with("window-rule") && line.ends_with('{')) {
          open = Entry{.commentStart = comment.value_or(pos), .start = pos};
        } else if (raw.starts_with("//")) {
          comment = comment.value_or(pos);
        } else {
          comment.reset();
        }
        pos = next + 1;
      }
      return out;
    }

    // Por clave. Niri reparte a veces una ventana en dos bloques (tamaño y opacidad): el segundo lleva su número.
    std::vector<Entry> entries(Syntax syntax, std::string_view text) {
      auto out = syntax == Syntax::HyprLua ? luaEntries(text) : kdlEntries(text);
      std::map<std::string, int> seen;
      for (auto& entry : out) {
        if (const int n = seen[entry.key]++; n > 0) {
          entry.key += "#" + std::to_string(n);
        }
      }
      return out;
    }

    std::optional<std::string> readFile(const fs::path& path) {
      std::ifstream in(path, std::ios::binary);
      if (!in) {
        return std::nullopt;
      }
      return std::string(std::istreambuf_iterator<char>(in), {});
    }

    // Escribe y aplica; devuelve el error, si lo hay.
    using Write = std::function<
        std::optional<std::string>(const fs::path& path, const std::string& before, const std::string& after)>;

    fs::path factoryDir() { return paths::assetsRoot().parent_path() / "defaults"; }

    bool save(const fs::path& path, const std::string& before, const std::string& after, const Write& write) {
      if (before == after) {
        return true;
      }
      std::error_code ec; // con dotfiles enlazados se escribe en el destino, sin reemplazar el enlace
      const auto target = fs::canonical(path, ec);
      if (const auto error = write(ec ? path : target, before, after)) {
        kLog.warn("{}: {}", path.string(), *error);
        return false;
      }
      kLog.info("new defaults added to {}", path.string());
      return true;
    }

    // Lo ya aplicado. Si `save` falla no se anota, y se reintenta en el próximo arranque.
    void remember(const fs::path& path, const std::string& text) {
      std::error_code ec;
      fs::create_directories(path.parent_path(), ec);
      if (const auto error = hypr::writeFileAtomic(path, text)) {
        kLog.warn("{}", *error);
      }
    }

    void updateRules(
        Syntax syntax, const fs::path& factoryPath, const fs::path& userPath, bool appsOnly, const Write& write
    ) {
      const std::string state = FileUtils::stateDir();
      const auto factory = readFile(factoryPath);
      const auto user = readFile(userPath);
      if (!factory || !user || state.empty()) {
        return; // sin instalar (desarrollo) o con una configuración que no es la de OKARU
      }
      const fs::path basePath =
          fs::path(state) / "defaults" / (syntax == Syntax::HyprLua ? "windowrules.lua" : "niri.kdl");
      const std::string base = readFile(basePath).value_or("");
      if (base == *factory) {
        return;
      }
      const auto localized = localize(*factory, i18n::Service::instance().language().starts_with("es"));
      if (save(userPath, *user, merge(syntax, *user, localized, base, appsOnly), write)) {
        remember(basePath, *factory);
      }
    }

    // Una sola vez: si después el usuario vuelve a poner btop, se queda.
    void updateBinds(Syntax syntax, const fs::path& path, const Write& write) {
      const std::string state = FileUtils::stateDir();
      const fs::path done = fs::path(state) / "defaults/monitor-binds";
      const auto text = readFile(path);
      std::error_code ec;
      if (!text || state.empty() || fs::exists(done, ec) || !fs::exists(factoryDir(), ec)) {
        return;
      }
      if (save(path, *text, monitorBinds(syntax, *text), write)) {
        remember(done, "");
      }
    }

  } // namespace

  std::string monitorBinds(Syntax syntax, std::string_view text) {
    using Swap = std::pair<std::string_view, std::string_view>;
    const std::vector<Swap> swaps = syntax == Syntax::HyprLua
        ? std::vector<Swap>{{
              R"(hl.dsp.exec_cmd("foot --app-id foot-floating btop"), { description = "btop++" })",
              R"(hl.dsp.exec_cmd("okaru-monitor"), { description = "System Monitor" })",
          }}
        : std::vector<Swap>{
              {R"(hotkey-overlay-title="btop++" { spawn "foot" "--app-id" "foot-floating" "btop"; })",
               R"(hotkey-overlay-title="System Monitor" { spawn "okaru-monitor"; })"},
              {R"({ spawn "foot" "--app-id" "foot-floating" "btop"; })", R"({ spawn "okaru-monitor"; })"},
          };
    std::string out(text);
    for (const auto& [from, to] : swaps) {
      for (auto at = out.find(from); at != std::string::npos; at = out.find(from, at + to.size())) {
        out.replace(at, from.size(), to);
      }
    }
    return out;
  }

  std::string localize(std::string_view text, bool spanish) {
    const std::string_view keep = spanish ? "[es]" : "[en]";
    const std::string_view drop = spanish ? "[en]" : "[es]";
    std::string out;
    while (!text.empty()) {
      const auto nl = text.find('\n');
      std::string line(text.substr(0, nl == std::string_view::npos ? nl : nl + 1));
      text.remove_prefix(line.size());
      const auto mark = line.find_first_not_of(" \t");
      if (mark != std::string::npos && (line.compare(mark, 2, "--") == 0 || line.compare(mark, 2, "//") == 0)) {
        if (line.compare(mark + 2, drop.size(), drop) == 0) {
          continue;
        }
        if (line.compare(mark + 2, keep.size(), keep) == 0) {
          line.erase(mark + 2, keep.size());
        }
      }
      out += line;
    }
    return out;
  }

  std::string
  merge(Syntax syntax, std::string_view user, std::string_view factory, std::string_view base, bool appsOnly) {
    const auto mine = entries(syntax, user);
    const auto old = entries(syntax, base);
    const auto wanted = entries(syntax, factory);

    struct Edit {
      std::size_t pos;
      std::size_t length;
      std::string text;
    };
    std::vector<Edit> edits;
    // Antes de la primera regla de fábrica que quede: en los dos compositores manda la última, y al final taparían las
    // que el usuario haya puesto después.
    std::size_t anchor = user.size();
    for (const auto& entry : wanted) {
      if (const auto it = std::ranges::find(mine, entry.key, &Entry::key); it != mine.end()) {
        anchor = std::min(anchor, it->commentStart);
      }
    }
    for (const auto& entry : wanted) {
      if (appsOnly && !entry.key.contains("okaru")) {
        continue;
      }
      const auto it = std::ranges::find(mine, entry.key, &Entry::key);
      const auto before = std::ranges::find(old, entry.key, &Entry::key);
      if (it != mine.end()) {
        if (before != old.end() && it->value == before->value && it->value != entry.value) {
          edits.push_back(
              {it->start, it->end - it->start, std::string(factory.substr(entry.start, entry.end - entry.start))}
          );
        }
        const auto nl = user.find('\n', it->end);
        anchor = nl == std::string_view::npos ? user.size() : nl + 1;
      } else if (before == old.end()) {
        const bool spaced = syntax == Syntax::NiriKdl || entry.commentStart < entry.start;
        std::string text(factory.substr(entry.commentStart, entry.end - entry.commentStart));
        edits.push_back({anchor, 0, (spaced ? "\n" : "") + text + "\n"});
      }
    }
    std::ranges::stable_sort(edits, {}, &Edit::pos);

    std::string out;
    std::size_t pos = 0;
    for (const auto& edit : edits) {
      out += user.substr(pos, edit.pos - pos);
      if (edit.length == 0 && !out.empty() && !out.ends_with('\n')) {
        out += '\n';
      }
      out += edit.text;
      pos = edit.pos + edit.length;
    }
    return out.append(user.substr(pos));
  }

  void updateHyprland(compositors::hyprland::HyprlandRuntime& runtime) {
    if (!runtime.configIsLua()) {
      return;
    }
    const auto rules = hypr::rulesFilePath();
    const auto apps = rules.parent_path().parent_path() / "okaru-apps.lua"; // configuración propia (install.sh)
    std::error_code ec;
    const bool appsOnly = !fs::exists(rules, ec);
    const auto path = appsOnly ? apps : rules;
    const Write write = [&](const fs::path& target, const std::string& before, const std::string& after) {
      return hypr::writeRulesText(runtime, before, after, target);
    };
    updateRules(Syntax::HyprLua, factoryDir() / "hypr/oka/windowrules.lua", path, appsOnly, write);
    updateBinds(Syntax::HyprLua, hypr::okaFilePath("binds"), write);
  }

  void updateNiri() {
    const auto apps = niri::configPath().parent_path() / "okaru/apps.kdl"; // configuración propia (install.sh)
    std::error_code ec;
    const bool appsOnly = fs::exists(apps, ec);
    const auto path = appsOnly ? apps : niri::configPath();
    if (!appsOnly && !readFile(path).value_or("").contains("dev\\\\.okaru")) {
      return; // un config.kdl ajeno a OKARU
    }
    const Write write = [](const fs::path& target, const std::string&, const std::string& after) {
      return niri::writeValidated(target, after);
    };
    updateRules(Syntax::NiriKdl, factoryDir() / "niri/config.kdl", path, appsOnly, write);
    if (!appsOnly) {
      updateBinds(Syntax::NiriKdl, path, write);
    }
  }

} // namespace okaru::rule_defaults
